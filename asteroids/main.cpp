#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "core/asset_loader.hpp"
#include "core/audio.hpp"
#include "core/engine.hpp"
#include "core/game_state.hpp"
#include "core/music_player.hpp"
#include "geometry/AsteroidGenerator.hpp"
#include "geometry/ObjLoader.hpp"
#include "geometry/mesh.hpp"
#include "math/camera.hpp"
#include "math/frustum.hpp"
#include "math/mat4.hpp"
#include "math/ship_orientation.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"
#include "render/primitives.hpp"
#include "render/rasterizer.hpp"
#include "systems/billboard.hpp"
#include "systems/entities.hpp"
#include "systems/hud.hpp"
#include "systems/progression.hpp"
#include "systems/sprite_anim.hpp"

namespace {

[[nodiscard]] std::string resolverRutaAsset(const std::string& nombreArchivo) {
    namespace fs = std::filesystem;
    const std::array<std::string, 4> candidatos{{
        "asteroids/assets/" + nombreArchivo,
        "assets/" + nombreArchivo,
        "../asteroids/assets/" + nombreArchivo,
        "../../asteroids/assets/" + nombreArchivo,
    }};
    for (const auto& ruta : candidatos) {
        if (fs::exists(ruta)) {
            return ruta;
        }
    }
    return candidatos[0];
}

[[nodiscard]] ast::SpriteTexture cargarTexturaOFallback(
    const std::string& nombreArchivo,
    ast::Color coreFallback,
    ast::Color rimFallback)
{
    ast::SpriteTexture tex = ast::cargarSpritePNG(resolverRutaAsset(nombreArchivo));
    if (tex.width > 0 && tex.height > 0 && !tex.pixels.empty()) {
        return tex;
    }
    return ast::SpriteTexture::createTestOrbSprite(coreFallback, rimFallback);
}

[[nodiscard]] ast::SpriteAnimation cargarAnimacionOFallback(
    const std::string& nombreArchivo,
    int frameW,
    int frameH,
    int numFrames,
    float fps,
    bool loop)
{
    const ast::SpriteTexture sheet = ast::cargarSpritePNG(resolverRutaAsset(nombreArchivo));
    if (sheet.width >= frameW && sheet.height >= frameH && !sheet.pixels.empty()) {
        ast::SpriteAnimation anim =
            ast::SpriteAnimation::fromSpriteSheet(sheet, frameW, frameH, numFrames, fps, loop);
        if (!anim.empty()) {
            return anim;
        }
    }
    return ast::SpriteAnimation::createAlienEnemyAnimation();
}

[[nodiscard]] float envolverAnguloPi(float rad) noexcept {
    while (rad > ast::kPi) rad -= 2.0f * ast::kPi;
    while (rad < -ast::kPi) rad += 2.0f * ast::kPi;
    return rad;
}

[[nodiscard]] float interpolarAngulo(float actual, float objetivo, float factor) noexcept {
    const float diff = envolverAnguloPi(objetivo - actual);
    return actual + diff * std::clamp(factor, 0.0f, 1.0f);
}

void ejecutarAsercionesArranque() {
    ast::MaquinaEstados estados;
    assert(estados.actual() == ast::EstadoJuego::Menu);
    assert(estados.cambiarA(ast::EstadoJuego::Jugando));
    assert(estados.cambiarA(ast::EstadoJuego::SeleccionMejora));
    assert(estados.cambiarA(ast::EstadoJuego::Jugando));
    assert(estados.cambiarA(ast::EstadoJuego::Victoria));

    ast::SistemaEntidades sim;
    ast::DirectorProgresion dir;
    dir.reiniciar(sim, 77u);
    assert(dir.sectorActual == 1 && !sim.asteroides.empty() && sim.enemigos.empty());
}

// Genera una malla cilindrica unitaria alineada al eje +Y (radio = 1, largo = 1 en [-0.5, +0.5]).
[[nodiscard]] ast::Mesh crearMallaCilindroLaser(int segmentos = 6) {
    ast::Mesh mesh;
    const float halfL = 0.5f;
    for (int i = 0; i < segmentos; ++i) {
        const float a0 = (2.0f * ast::kPi * static_cast<float>(i)) / static_cast<float>(segmentos);
        const float a1 = (2.0f * ast::kPi * static_cast<float>(i + 1)) / static_cast<float>(segmentos);
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);

        const ast::Vec3 p00{c0, -halfL, s0};
        const ast::Vec3 p01{c0,  halfL, s0};
        const ast::Vec3 p11{c1,  halfL, s1};
        const ast::Vec3 p10{c1, -halfL, s1};

        // Cara lateral en orden CCW vista desde el exterior: normal = (B - A) x (C - A)
        const ast::Vec3 n = ast::normalize(ast::cross(p01 - p00, p11 - p00));
        const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back(ast::Vertex{p00, n, ast::Vec2{0.0f, 0.0f}});
        mesh.vertices.push_back(ast::Vertex{p01, n, ast::Vec2{0.0f, 1.0f}});
        mesh.vertices.push_back(ast::Vertex{p11, n, ast::Vec2{1.0f, 1.0f}});
        mesh.vertices.push_back(ast::Vertex{p10, n, ast::Vec2{1.0f, 0.0f}});

        mesh.indices.push_back(base + 0);
        mesh.indices.push_back(base + 1);
        mesh.indices.push_back(base + 2);
        mesh.indices.push_back(base + 0);
        mesh.indices.push_back(base + 2);
        mesh.indices.push_back(base + 3);
    }
    return mesh;
}

struct RecursosJuego {
    ast::Mesh naveMesh;
    ast::Mesh laserCilindroMesh;
    std::array<ast::Mesh, 6> mallasAsteroides; // 0-1 Grande, 2-3 Mediano, 4-5 Pequeno
    std::array<float, 6> radiosBaseAsteroides{6.0f, 6.0f, 4.0f, 4.0f, 2.4f, 2.4f};

    ast::SpriteAnimation animAlien;
    ast::SpriteAnimation animNaveAlien;
    ast::SpriteAnimation animMonstruo;
    ast::SpriteAnimation animAgujero;

    ast::SpriteTexture texBaliza;
    ast::SpriteTexture texExplosion;
    ast::SpriteTexture texProyectil;
    ast::SpriteTexture texXP;

    // Iconos 32x32 para tarjetas de mejora (codigo de colores por categoria)
    ast::SpriteTexture texIconoDiana;       // Rojo: Dano y Critico
    ast::SpriteTexture texIconoDirigido;    // Verde: Teledirigidos y Alcance
    ast::SpriteTexture texIconoHP;          // Rosa: HP y Regeneracion
    ast::SpriteTexture texIconoProyectiles; // Amarillo: Cadencia y Proyectiles
    ast::SpriteTexture texIconoNave;        // Celeste: Velocidad, Evasion y Defensa

    std::vector<ast::Vec3> estrellasFondo;

    // Tablas precalculadas para el fondo psicodelico (160x90 -> bloques 4x4, 0 sin/cos/sqrt por frame)
    static constexpr int kTunelW = 160;
    static constexpr int kTunelH = 90;
    std::array<std::uint8_t, 256> sinLUT{};
    std::vector<std::uint8_t> tunelInvDist;
    std::vector<std::uint8_t> tunelAng;
    std::vector<std::uint8_t> tunelBrillo;

    void cargar() {
        std::string errorObj;
        const std::string rutaNave = resolverRutaAsset("nave.obj");
        if (!ast::LoadObj(rutaNave, naveMesh, &errorObj)) {
            std::cerr << "[main] No se pudo cargar nave.obj (" << errorObj
                      << "). Usando malla procedural de respaldo.\n";
            naveMesh = ast::GenerateProceduralAsteroid(ast::AsteroidParams{3.0f, 6, 3.0f, 2.0f, 1u});
        }

        laserCilindroMesh = crearMallaCilindroLaser(6);

        // Pool de asteroides procedurales (radios acordes a escala 1:1 con nave.obj)
        mallasAsteroides[0] = ast::GenerateProceduralAsteroid(ast::AsteroidParams{6.0f, 12, 5.5f, 2.0f, 101u});
        mallasAsteroides[1] = ast::GenerateProceduralAsteroid(ast::AsteroidParams{6.0f, 10, 6.2f, 2.2f, 102u});
        mallasAsteroides[2] = ast::GenerateProceduralAsteroid(ast::AsteroidParams{4.0f, 9,  5.0f, 2.0f, 201u});
        mallasAsteroides[3] = ast::GenerateProceduralAsteroid(ast::AsteroidParams{4.0f, 8,  4.5f, 2.1f, 202u});
        mallasAsteroides[4] = ast::GenerateProceduralAsteroid(ast::AsteroidParams{2.4f, 6,  5.2f, 2.0f, 301u});
        mallasAsteroides[5] = ast::GenerateProceduralAsteroid(ast::AsteroidParams{2.4f, 7,  4.8f, 2.0f, 302u});

        // Spritesheets animados (tiras horizontales PNG en asteroids/assets/)
        animAlien     = cargarAnimacionOFallback("alien1SpriteSheetIdle.png",    32, 32, 4, 8.0f,  true);
        animNaveAlien = cargarAnimacionOFallback("naveSpriteSheetAlienIdle.png", 32, 32, 4, 8.0f,  true);
        animMonstruo  = cargarAnimacionOFallback("monstruoSpriteSheetIdle.png",  32, 32, 4, 9.0f,  true);
        animAgujero   = cargarAnimacionOFallback("agujeroSpriteSheet.png",       48, 48, 4, 10.0f, true);

        // Sprites de 1 frame (preparados para migrar a spritesheet luego)
        texBaliza    = cargarTexturaOFallback("balizaMejora.png", ast::Color{90, 255, 190, 255}, ast::Color{30, 140, 120, 255});
        texExplosion = cargarTexturaOFallback("explosion.png",    ast::Color{255, 220, 90, 255}, ast::Color{220, 75, 30, 255});
        texProyectil = cargarTexturaOFallback("proyectil.png",    ast::Color{255, 95, 95, 255},  ast::Color{180, 30, 30, 255});
        texXP        = cargarTexturaOFallback("xp.png",           ast::Color{255, 240, 110, 255}, ast::Color{210, 155, 25, 255});

        // Iconos 32x32 de tarjetas de mejora
        texIconoDiana       = cargarTexturaOFallback("diana.png",       ast::Color{245, 75, 80, 255},  ast::Color{150, 30, 35, 255});
        texIconoDirigido    = cargarTexturaOFallback("dirigido.png",    ast::Color{75, 235, 115, 255}, ast::Color{30, 130, 60, 255});
        texIconoHP          = cargarTexturaOFallback("hp.png",          ast::Color{250, 115, 185, 255}, ast::Color{150, 45, 100, 255});
        texIconoProyectiles = cargarTexturaOFallback("proyectiles.png", ast::Color{250, 215, 65, 255}, ast::Color{160, 130, 25, 255});
        texIconoNave        = cargarTexturaOFallback("mejorasNave.png", ast::Color{85, 220, 255, 255}, ast::Color{35, 120, 165, 255});

        // Campo estelar 3D determinista para referencia espacial
        estrellasFondo.reserve(140);
        std::uint32_t s = 987654321u;
        const auto nextRand = [&s]() noexcept -> float {
            s = s * 1664525u + 1013904223u;
            return static_cast<float>((s >> 8) & 0xFFFFu) / 65535.0f;
        };
        for (int i = 0; i < 140; ++i) {
            const float theta = nextRand() * 2.0f * ast::kPi;
            const float z = nextRand() * 2.0f - 1.0f;
            const float rXY = std::sqrt(std::max(0.0f, 1.0f - z * z));
            const float dist = 260.0f + nextRand() * 140.0f;
            estrellasFondo.push_back(ast::Vec3{
                rXY * std::cos(theta) * dist,
                rXY * std::sin(theta) * dist,
                z * dist
            });
        }

        // Precalcular LUT de seno [0..255] y coordenadas polares del tunel psicodelico
        for (int i = 0; i < 256; ++i) {
            const float v = 0.5f + 0.5f * std::sin(static_cast<float>(i) * (2.0f * ast::kPi / 256.0f));
            sinLUT[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(std::clamp(v * 255.0f, 0.0f, 255.0f));
        }
        tunelInvDist.resize(static_cast<std::size_t>(kTunelW * kTunelH));
        tunelAng.resize(static_cast<std::size_t>(kTunelW * kTunelH));
        tunelBrillo.resize(static_cast<std::size_t>(kTunelW * kTunelH));
        const float cxT = static_cast<float>(kTunelW) * 0.64f;
        const float cyT = static_cast<float>(kTunelH) * 0.56f;
        const float invH = 1.0f / static_cast<float>(kTunelH);
        for (int y = 0; y < kTunelH; ++y) {
            const float dy = (static_cast<float>(y) - cyT) * invH;
            for (int x = 0; x < kTunelW; ++x) {
                const float dx = (static_cast<float>(x) - cxT) * invH;
                const float dist = std::sqrt(dx * dx + dy * dy) + 0.045f;
                const float ang = std::atan2(dy, dx);
                const std::size_t idx = static_cast<std::size_t>(y * kTunelW + x);
                tunelInvDist[idx] = static_cast<std::uint8_t>(static_cast<int>((1.35f / dist) * 44.0f) & 255);
                tunelAng[idx] = static_cast<std::uint8_t>(static_cast<int>(((ang + ast::kPi) / (2.0f * ast::kPi)) * 256.0f) & 255);
                const float b = std::clamp(0.32f + 0.62f * std::clamp(0.45f + 0.55f * (0.35f / dist), 0.25f, 1.0f), 0.0f, 1.0f);
                tunelBrillo[idx] = static_cast<std::uint8_t>(b * 255.0f);
            }
        }
    }
};

struct SonidosJuego {
    int disparo = -1;
    int disparoEnemigo = -1;
    int explosion = -1;
    int dano = -1;
    int xp = -1;
    int nivel = -1;
    int mejora = -1;
    int portal = -1;
    int victoria = -1;
    int derrota = -1;

    void cargar(ast::SistemaAudio& audio) {
        if (!audio.estaListo()) {
            return;
        }
        audio.establecerVolumenMaestro(0.85f);
        disparo        = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_disparo.wav"));
        disparoEnemigo = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_disparo_enemigo.wav"));
        explosion      = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_explosion.wav"));
        dano           = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_dano.wav"));
        xp             = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_xp.wav"));
        nivel          = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_nivel.wav"));
        mejora         = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_mejora.wav"));
        portal         = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_portal.wav"));
        victoria       = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_victoria.wav"));
        derrota        = audio.cargarSonido(resolverRutaAsset("audio/SFX/sfx_derrota.wav"));
    }
};

void dibujarTextoCentrado(
    ast::Framebuffer& fb,
    int y,
    const char* texto,
    ast::Color color,
    int escala = 1) noexcept
{
    const std::string_view sv(texto);
    const int ancho = static_cast<int>(sv.size()) * 6 * escala;
    const int x = std::max(6, (fb.width - ancho) / 2);
    ast::RenderizadorHUD::dibujarTexto(fb, x, y, sv, color, escala);
}

void dibujarEstrellasFondo(
    ast::Framebuffer& fb,
    const std::vector<ast::Vec3>& estrellas,
    const ast::Camera& camara) noexcept
{
    const ast::Mat4 vp = camara.viewProjectionMatrix();
    const ast::Vec3 camPos = camara.position();
    for (std::size_t i = 0; i < estrellas.size(); ++i) {
        const ast::Vec3 mundo = camPos + estrellas[i];
        const ast::Vec4 clip = vp * ast::toVec4(mundo, 1.0f);
        if (clip.w <= 0.1f) continue;
        const ast::ScreenVertex s = ast::clipToScreen(ast::ClipVertex{clip, {}, {}}, fb.width, fb.height);
        const int px = static_cast<int>(s.x);
        const int py = static_cast<int>(s.y);
        if (fb.inBounds(px, py)) {
            const std::uint8_t brillo = static_cast<std::uint8_t>(120 + (i % 4) * 35);
            fb.color[fb.pixelIndex(px, py)] = ast::Color{brillo, brillo, static_cast<std::uint8_t>(std::min(255, brillo + 20)), 255};
        }
    }
}

// Configuraciones ajustables en vivo desde el menu de Configuracion (Menu Principal y Pausa).
struct ConfiguracionJuego {
    float volumenMaestro{0.85f};      // [0.0f, 1.0f]
    float volumenOST{0.62f};          // [0.0f, 1.0f]
    float volumenSFX{1.00f};          // [0.0f, 1.0f]
    float escalaSensibilidad{1.00f};  // [0.20f, 3.00f], multiplica 0.0032f
    bool invertirEjeY{false};

    [[nodiscard]] float sensibilidadRad() const noexcept {
        return 0.0032f * escalaSensibilidad;
    }

    void aplicarAudio(ast::SistemaAudio& audio, ast::ReproductorOST& ost) const noexcept {
        audio.establecerVolumenMaestro(volumenMaestro);
        ost.establecerVolumenBase(volumenOST);
    }
};

void reproducirSFX(
    ast::SistemaAudio& audio,
    int idSonido,
    float volumenBase,
    const ConfiguracionJuego& cfg) noexcept
{
    audio.reproducir(idSonido, std::clamp(volumenBase * cfg.volumenSFX, 0.0f, 1.0f));
}

// Detector de flancos (edge-triggered) para navegar menus limpiamente.
// Interaccion/confirmacion mediante Clic Izquierdo, Enter o Espacio (sin clic derecho).
struct NavegacionMenu {
    bool prevArriba{false};
    bool prevAbajo{false};
    bool prevIzq{false};
    bool prevDer{false};
    bool prevEspacio{false};
    bool prevTeclaB{false};

    bool arriba{false};
    bool abajo{false};
    bool izq{false};
    bool der{false};
    bool confirmar{false};
    bool teclaB{false};
    bool volver{false};

    void actualizar(const ast::EstadoEntrada& e, const ast::EntradaExtra& extra) noexcept {
        const bool curArriba  = (e.mover.y > 0.45f);
        const bool curAbajo   = (e.mover.y < -0.45f);
        const bool curIzq     = (e.mover.x < -0.45f);
        const bool curDer     = (e.mover.x > 0.45f);
        const bool curEspacio = (e.vertical > 0.45f);
        const bool curTeclaB  = (e.vertical < -0.45f);

        arriba    = curArriba  && !prevArriba;
        abajo     = curAbajo   && !prevAbajo;
        izq       = curIzq     && !prevIzq;
        der       = curDer     && !prevDer;
        teclaB    = curTeclaB  && !prevTeclaB;
        confirmar = (curEspacio && !prevEspacio) || extra.enterPulsado || extra.clicIzquierdoPulsado;
        volver    = e.pausaPulsada;

        prevArriba  = curArriba;
        prevAbajo   = curAbajo;
        prevIzq     = curIzq;
        prevDer     = curDer;
        prevEspacio = curEspacio;
        prevTeclaB  = curTeclaB;
    }
};

enum class SubmenuPrincipal {
    Principal,
    Configuracion,
    Controles
};

// Dibuja la malla de una cara del AABB solo cuando el jugador o la camara se acercan.
void dibujarParcheCaraBarrera(
    ast::Framebuffer& fb,
    int ejeFijo,        // 0 = X, 1 = Y, 2 = Z
    float coordFija,
    const ast::AABB& arena,
    const ast::Vec3& centroRef,
    const ast::Camera& camara,
    float intensidad) noexcept
{
    const float t = std::clamp(intensidad, 0.0f, 1.0f);
    // De azul tenue al empezar a verse -> cian brillante -> aviso calido muy cerca
    ast::Color colorLinea{};
    if (t > 0.72f) {
        const float alerta = (t - 0.72f) / 0.28f;
        colorLinea = ast::Color{
            static_cast<std::uint8_t>(ast::lerp(65.0f, 245.0f, alerta)),
            static_cast<std::uint8_t>(ast::lerp(185.0f, 110.0f, alerta)),
            static_cast<std::uint8_t>(ast::lerp(245.0f, 75.0f, alerta)),
            255
        };
    } else {
        const float k = t / 0.72f;
        colorLinea = ast::Color{
            static_cast<std::uint8_t>(ast::lerp(12.0f, 65.0f, k)),
            static_cast<std::uint8_t>(ast::lerp(36.0f, 185.0f, k)),
            static_cast<std::uint8_t>(ast::lerp(72.0f, 245.0f, k)),
            255
        };
    }

    const int ejeU = (ejeFijo + 1) % 3;
    const int ejeV = (ejeFijo + 2) % 3;

    const auto getComp = [](const ast::Vec3& v, int idx) noexcept -> float {
        return (idx == 0) ? v.x : (idx == 1 ? v.y : v.z);
    };
    const auto makeVec = [&](float u, float v) noexcept -> ast::Vec3 {
        ast::Vec3 r{};
        if (ejeFijo == 0) { r.x = coordFija; r.y = u; r.z = v; }
        else if (ejeFijo == 1) { r.y = coordFija; r.z = u; r.x = v; }
        else { r.z = coordFija; r.x = u; r.y = v; }
        return r;
    };

    constexpr float kRadioParche = 32.0f;
    constexpr float kPaso = 8.0f;

    const float uMinLim = getComp(arena.min, ejeU);
    const float uMaxLim = getComp(arena.max, ejeU);
    const float vMinLim = getComp(arena.min, ejeV);
    const float vMaxLim = getComp(arena.max, ejeV);

    const float cu = std::clamp(getComp(centroRef, ejeU), uMinLim, uMaxLim);
    const float cv = std::clamp(getComp(centroRef, ejeV), vMinLim, vMaxLim);

    const float u0 = std::max(uMinLim, std::floor((cu - kRadioParche) / kPaso) * kPaso);
    const float u1 = std::min(uMaxLim, std::ceil((cu + kRadioParche) / kPaso) * kPaso);
    const float v0 = std::max(vMinLim, std::floor((cv - kRadioParche) / kPaso) * kPaso);
    const float v1 = std::min(vMaxLim, std::ceil((cv + kRadioParche) / kPaso) * kPaso);

    for (float u = u0; u <= u1 + 0.01f; u += kPaso) {
        ast::renderLine3D(fb, makeVec(u, v0), makeVec(u, v1), camara, colorLinea);
    }
    for (float v = v0; v <= v1 + 0.01f; v += kPaso) {
        ast::renderLine3D(fb, makeVec(u0, v), makeVec(u1, v), camara, colorLinea);
    }
}

void dibujarBarrerasSector(
    ast::Framebuffer& fb,
    const ast::AABB& arena,
    const ast::Vec3& posNave,
    const ast::Camera& camara) noexcept
{
    constexpr float kDistanciaVisible = 36.0f;
    const ast::Vec3 posCam = camara.position();

    struct CaraAABB {
        int eje;
        float coord;
        float distNave;
        float distCam;
    };

    const std::array<CaraAABB, 6> caras{{
        {0, arena.min.x, std::fabs(posNave.x - arena.min.x), std::fabs(posCam.x - arena.min.x)},
        {0, arena.max.x, std::fabs(arena.max.x - posNave.x), std::fabs(arena.max.x - posCam.x)},
        {1, arena.min.y, std::fabs(posNave.y - arena.min.y), std::fabs(posCam.y - arena.min.y)},
        {1, arena.max.y, std::fabs(arena.max.y - posNave.y), std::fabs(arena.max.y - posCam.y)},
        {2, arena.min.z, std::fabs(posNave.z - arena.min.z), std::fabs(posCam.z - arena.min.z)},
        {2, arena.max.z, std::fabs(arena.max.z - posNave.z), std::fabs(arena.max.z - posCam.z)},
    }};

    for (const auto& cara : caras) {
        const float d = std::min(cara.distNave, cara.distCam);
        if (d < kDistanciaVisible) {
            const float intensidad = 1.0f - (d / kDistanciaVisible);
            dibujarParcheCaraBarrera(fb, cara.eje, cara.coord, arena, posNave, camara, intensidad);
        }
    }
}

void renderizarEscenaJuego(
    ast::Framebuffer& fb,
    const ast::SistemaEntidades& sim,
    const ast::DirectorProgresion& progresion,
    const RecursosJuego& recursos,
    const ast::Camera& camara,
    const ast::SpriteAnimator& ctrlAlien,
    const ast::SpriteAnimator& ctrlNaveAlien,
    const ast::SpriteAnimator& ctrlMonstruo,
    const ast::SpriteAnimator& ctrlAgujero) noexcept
{
    fb.clear(ast::Color{2, 4, 10, 255}, 1.0f);
    dibujarEstrellasFondo(fb, recursos.estrellasFondo, camara);
    dibujarBarrerasSector(fb, sim.limitesArena(), sim.nave.posicion, camara);

    const ast::Vec3 dirLuz = ast::normalize(ast::Vec3{0.45f, -0.60f, 0.70f});
    const ast::Frustum frustum = ast::Frustum::fromCamera(camara);

    // 1. Nave del jugador (nave.obj a escala 1:1 con torretas en +-2.50, 2.09, 0.43)
    if (sim.nave.estaViva()) {
        const ast::ShipOrientation orient =
            ast::ShipOrientation::fromYawPitch(sim.nave.yaw, sim.nave.pitch);
        const ast::Mat4 modeloNave = orient.toModelMatrix(sim.nave.posicion, ast::Vec3{1.0f, 1.0f, 1.0f});

        ast::RenderMaterial matNave{};
        matNave.baseColor = progresion.sprintActivoEsteFrame
                                ? ast::Color{135, 240, 255, 255}
                          : (sim.nave.tiempoInvulnerable > 0.0f)
                                ? ast::Color{255, 195, 165, 255}
                                : ast::Color{175, 210, 240, 255};
        matNave.ambient = 0.28f;
        matNave.diffuse = 0.72f;
        ast::renderMesh(fb, recursos.naveMesh, modeloNave, camara, dirLuz, matNave);

        // Estelas luminosas de los 4 propulsores durante el Sprint
        if (progresion.sprintActivoEsteFrame) {
            const std::array<ast::Vec3, 4> toberas{{
                {-1.8f, -4.9f, -0.4f},
                { 1.8f, -4.9f, -0.4f},
                {-0.8f, -4.9f, -1.2f},
                { 0.8f, -4.9f, -1.2f},
            }};
            for (const auto& tob : toberas) {
                const ast::Vec3 p0 = orient.localToWorldPoint(sim.nave.posicion, tob);
                const ast::Vec3 p1 = orient.localToWorldPoint(sim.nave.posicion, ast::Vec3{tob.x, tob.y - 8.5f, tob.z});
                ast::renderLine3D(fb, p0, p1, camara, ast::Color{95, 240, 255, 255});
            }
        }
    }

    // 2. Asteroides procedurales (con Frustum Culling)
    ast::RenderMaterial matAsteroide{};
    matAsteroide.baseColor = ast::Color{150, 138, 126, 255};
    matAsteroide.ambient = 0.24f;
    matAsteroide.diffuse = 0.76f;

    for (std::size_t i = 0; i < sim.asteroides.size(); ++i) {
        const auto& a = sim.asteroides[i];
        if (!a.activo || !frustum.isSphereInFrustum(a.posicion, a.radio * 1.35f)) {
            continue;
        }
        const std::size_t baseIdx = (a.tamano == ast::TamanoAsteroide::Grande)  ? 0u
                                  : (a.tamano == ast::TamanoAsteroide::Mediano) ? 2u
                                                                                : 4u;
        const std::size_t meshIdx = baseIdx + (i & 1u);
        const float escala = a.radio / recursos.radiosBaseAsteroides[meshIdx];

        const ast::Mat4 modelo =
            ast::T(a.posicion) *
            ast::Reuler(a.rotacion.x, a.rotacion.z, a.rotacion.y) *
            ast::S(escala);
        ast::renderMesh(fb, recursos.mallasAsteroides[meshIdx], modelo, camara, dirLuz, matAsteroide);
    }

    // 3. Fragmentos visuales de asteroides destruidos (sin colision)
    ast::RenderMaterial matFrag{};
    matFrag.baseColor = ast::Color{185, 150, 110, 255};
    for (const auto& frag : sim.fragmentosVisuales) {
        if (!frag.activo || !frustum.isSphereInFrustum(frag.posicion, frag.escala * 2.0f)) {
            continue;
        }
        const float escala = std::max(0.2f, frag.escala / recursos.radiosBaseAsteroides[4]);
        const ast::Mat4 modelo =
            ast::T(frag.posicion) *
            ast::Reuler(frag.rotacion.x, frag.rotacion.z, frag.rotacion.y) *
            ast::S(escala);
        ast::renderMesh(fb, recursos.mallasAsteroides[4], modelo, camara, dirLuz, matFrag);
    }

    // 4. Proyectiles: cilindro laser 3D amarillo para disparo normal; billboard para enemigos/jefe
    ast::RenderMaterial matLaser{};
    matLaser.ambient = 0.72f;
    matLaser.diffuse = 0.28f;
    for (const auto& p : sim.proyectiles) {
        if (!p.activo) continue;
        if (p.esDeJugador) {
            if (!frustum.isSphereInFrustum(p.posicion, 4.0f)) continue;
            const ast::ShipOrientation orientLaser = ast::ShipOrientation::fromDirection(p.velocidad);
            matLaser.baseColor = ast::Color{255, 222, 75, 255};
            const ast::Mat4 modeloLaser = orientLaser.toModelMatrix(
                p.posicion, ast::Vec3{0.28f, 5.4f, 0.28f});
            ast::renderMesh(fb, recursos.laserCilindroMesh, modeloLaser, camara, dirLuz, matLaser);
        } else if (frustum.isSphereInFrustum(p.posicion, 4.0f)) {
            ast::Billboard bb{};
            bb.position = p.posicion;
            bb.size = (p.dano >= 35.0f) ? ast::Vec2{4.4f, 4.4f} : ast::Vec2{2.5f, 2.5f};
            bb.texture = &recursos.texProyectil;
            bb.tint = (p.dano >= 35.0f) ? ast::Color{255, 110, 110, 255} : ast::Color{255, 255, 255, 255};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }
    }

    // 4b. Proyectiles teledirigidos independientes (cilindro verde 3D alineado con dirigido.png)
    matLaser.baseColor = ast::Color{70, 255, 105, 255};
    for (const auto& m : progresion.proyectilesTeledirigidos) {
        if (!m.activo || !frustum.isSphereInFrustum(m.posicion, 4.5f)) continue;
        const ast::ShipOrientation orientMisil = ast::ShipOrientation::fromDirection(m.velocidad);
        const ast::Mat4 modeloMisil = orientMisil.toModelMatrix(
            m.posicion, ast::Vec3{0.34f, 6.2f, 0.34f});
        ast::renderMesh(fb, recursos.laserCilindroMesh, modeloMisil, camara, dirLuz, matLaser);
    }

    // 5. Enemigos 2D animados (Alien, NaveAlien y Monstruo)
    for (const auto& e : sim.enemigos) {
        if (!e.activo || !frustum.isSphereInFrustum(e.posicion, e.radio * 2.0f)) {
            continue;
        }
        const ast::TipoEnemigo tipo = ast::clasificarEnemigo(e);
        const ast::SpriteAnimator& anim =
            (tipo == ast::TipoEnemigo::Monstruo)  ? ctrlMonstruo
          : (tipo == ast::TipoEnemigo::NaveAlien) ? ctrlNaveAlien
                                                  : ctrlAlien;
        const float tam = e.radio * 2.6f;
        ast::renderAnimatedBillboardToFramebuffer(fb, e.posicion, ast::Vec2{tam, tam}, anim, camara);
    }

    // 6. Jefe Final (sprite temporal hasta incorporar arte dedicado del boss)
    if (progresion.jefe.activo && frustum.isSphereInFrustum(progresion.jefe.posicion, progresion.jefe.radio * 2.0f)) {
        const float tam = progresion.jefe.radio * 2.8f;
        const ast::Color tinteJefe = (progresion.jefe.duracionEmbestidaRestante > 0.0f)
                                         ? ast::Color{255, 210, 90, 255}
                                         : ast::Color{255, 95, 95, 255};
        ast::renderAnimatedBillboardToFramebuffer(
            fb, progresion.jefe.posicion, ast::Vec2{tam, tam}, ctrlMonstruo, camara, tinteJefe);
    }

    // 7. Agujero de gusano (transicion manual de sector / escape final)
    if (progresion.agujero.activo &&
        frustum.isSphereInFrustum(progresion.agujero.posicion, progresion.agujero.radio * 2.2f))
    {
        const float tam = progresion.agujero.radio * 2.4f;
        const ast::Color tinte = progresion.agujero.bloqueadoPorJefe
                                     ? ast::Color{170, 80, 120, 255}
                                     : ast::Color{255, 255, 255, 255};
        ast::renderAnimatedBillboardToFramebuffer(
            fb, progresion.agujero.posicion, ast::Vec2{tam, tam}, ctrlAgujero, camara, tinte);
    }

    // 8. Balizas de mejora (mejora aleatoria revelada al recogerla, incluye +100/+200 XP)
    for (const auto& b : progresion.balizas) {
        if (!b.activo || !frustum.isSphereInFrustum(b.posicion, b.radio * 2.2f)) {
            continue;
        }
        ast::Billboard bb{};
        bb.position = b.posicion;
        bb.size = ast::Vec2{4.6f, 4.6f};
        bb.texture = &recursos.texBaliza;
        ast::renderBillboardToFramebuffer(fb, bb, camara);
    }

    // 9. Orbes de XP
    for (const auto& orb : sim.orbesXP) {
        if (!orb.activo || !frustum.isSphereInFrustum(orb.posicion, orb.radio * 2.0f)) {
            continue;
        }
        ast::Billboard bb{};
        bb.position = orb.posicion;
        bb.size = ast::Vec2{2.2f, 2.2f};
        bb.texture = &recursos.texXP;
        ast::renderBillboardToFramebuffer(fb, bb, camara);
    }

    // 10. Explosiones visuales
    for (const auto& ex : progresion.explosiones) {
        if (!frustum.isSphereInFrustum(ex.posicion, ex.escala)) {
            continue;
        }
        ast::Billboard bb{};
        bb.position = ex.posicion;
        bb.size = ast::Vec2{ex.escala, ex.escala};
        bb.texture = &recursos.texExplosion;
        ast::renderBillboardToFramebuffer(fb, bb, camara);
    }
}

void dibujarHUDProgresion(
    ast::Framebuffer& fb,
    const ast::DirectorProgresion& progresion) noexcept
{
    char buf[64];

    // Barra de Sprint (debajo del indicador ULT en la esquina superior izquierda)
    const int margin = 12;
    const int ySprint = margin + 72;
    const float progSprint = progresion.progresoRecargaSprint();
    const bool listo = progresion.sprintListo();
    std::snprintf(buf, sizeof(buf), listo ? "SPRINT [LISTO]" : "SPRINT %.0f%%", progSprint * 100.0f);
    ast::RenderizadorHUD::dibujarTexto(
        fb, margin, ySprint, buf,
        listo ? ast::Color{110, 245, 255, 255} : ast::Color{155, 200, 225, 255}, 1);
    ast::RenderizadorHUD::dibujarBarraProgreso(
        fb, margin, ySprint + 10, 150, 8, progSprint, 1.0f, ast::Color{70, 215, 250, 255});

    // Temporizador del sector (o sobretiempo) en la parte superior central
    if (!progresion.agujero.activo) {
        const int rest = static_cast<int>(std::ceil(progresion.tiempoRestanteSector()));
        std::snprintf(buf, sizeof(buf), "TIEMPO %02d:%02d", rest / 60, rest % 60);
        dibujarTextoCentrado(fb, 12, buf, ast::Color{200, 235, 255, 255}, 1);
    } else if (progresion.jefe.activo) {
        std::snprintf(buf, sizeof(buf), "JEFE FINAL  HP %.0f/%.0f", progresion.jefe.vida, progresion.jefe.vidaMaxima);
        dibujarTextoCentrado(fb, 10, buf, ast::Color{255, 115, 115, 255}, 1);
        const int barW = 220;
        ast::RenderizadorHUD::dibujarBarraProgreso(
            fb, (fb.width - barW) / 2, 22, barW, 10,
            progresion.jefe.vida, progresion.jefe.vidaMaxima,
            ast::Color{230, 55, 65, 255});
    } else {
        const int extra = static_cast<int>(progresion.tiempoSobretiempo);
        std::snprintf(buf, sizeof(buf), "AGUJERO ABIERTO  +%02d:%02d", extra / 60, extra % 60);
        dibujarTextoCentrado(fb, 12, buf, ast::Color{255, 220, 95, 255}, 1);
    }

    // Banner de aviso temporal (baliza de mejora, sector nuevo, jefe, agujero)
    if (progresion.textoAviso != nullptr && progresion.tiempoAvisoRestante > 0.0f) {
        const int yBanner = fb.height - 48;
        ast::RenderizadorHUD::dibujarRectanguloRelleno(
            fb, (fb.width - 360) / 2, yBanner - 4, 360, 16, ast::Color{10, 18, 32, 210});
        ast::RenderizadorHUD::dibujarRectanguloBorde(
            fb, (fb.width - 360) / 2, yBanner - 4, 360, 16, ast::Color{110, 215, 255, 255});
        dibujarTextoCentrado(fb, yBanner, progresion.textoAviso, ast::Color{255, 240, 130, 255}, 1);
    }
}

inline void escribirPixelRapido(
    ast::Framebuffer& fb,
    int x,
    int y,
    ast::Color col) noexcept
{
    if (x < 0 || x >= fb.width || y < 0 || y >= fb.height || col.a == 0) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(y) * static_cast<std::size_t>(fb.width) +
                            static_cast<std::size_t>(x);
    if (col.a == 255) {
        fb.color[idx] = col;
        return;
    }
    const ast::Color dst = fb.color[idx];
    const std::uint32_t a = col.a;
    const std::uint32_t invA = 255u - a;
    fb.color[idx] = ast::Color{
        static_cast<std::uint8_t>((col.r * a + dst.r * invA) >> 8),
        static_cast<std::uint8_t>((col.g * a + dst.g * invA) >> 8),
        static_cast<std::uint8_t>((col.b * a + dst.b * invA) >> 8),
        255
    };
}

// Captura el framebuffer actual oscurecido al ~25% usando desplazamientos de bits (sin punto flotante)
// para reutilizarlo como fondo congelado en Pausa y SeleccionMejora sin re-renderizar el mundo 3D.
void capturarFondoOscurecido(
    const ast::Framebuffer& fb,
    std::vector<ast::Color>& salida)
{
    salida.resize(fb.color.size());
    const std::size_t n = fb.color.size();
    for (std::size_t i = 0; i < n; ++i) {
        const ast::Color c = fb.color[i];
        salida[i] = ast::Color{
            static_cast<std::uint8_t>(c.r >> 2),
            static_cast<std::uint8_t>(c.g >> 2),
            static_cast<std::uint8_t>(c.b >> 2),
            255
        };
    }
}

void dibujarSprite2D(
    ast::Framebuffer& fb,
    const ast::SpriteTexture& tex,
    int x0,
    int y0,
    int escala = 2) noexcept
{
    if (tex.width <= 0 || tex.height <= 0 || tex.pixels.empty() || escala <= 0) {
        return;
    }
    for (int ty = 0; ty < tex.height; ++ty) {
        const int pyBase = y0 + ty * escala;
        if (pyBase + escala <= 0 || pyBase >= fb.height) continue;
        const std::size_t rowOff = static_cast<std::size_t>(ty) * static_cast<std::size_t>(tex.width);
        for (int tx = 0; tx < tex.width; ++tx) {
            const ast::Color col = tex.pixels[rowOff + static_cast<std::size_t>(tx)];
            if (col.a < 16) continue;
            const int pxBase = x0 + tx * escala;
            if (pxBase + escala <= 0 || pxBase >= fb.width) continue;
            for (int sy = 0; sy < escala; ++sy) {
                const int py = pyBase + sy;
                if (py < 0 || py >= fb.height) continue;
                for (int sx = 0; sx < escala; ++sx) {
                    escribirPixelRapido(fb, pxBase + sx, py, col);
                }
            }
        }
    }
}

void dibujarRectanguloRedondeado(
    ast::Framebuffer& fb,
    int x,
    int y,
    int w,
    int h,
    int radio,
    ast::Color relleno,
    ast::Color borde,
    int grosorBorde = 3) noexcept
{
    if (w <= 0 || h <= 0) return;
    const int r = std::clamp(radio, 0, std::min(w, h) / 2);
    const int rInner = std::max(0, r - grosorBorde);
    const int rSq = r * r;
    const int rInnerSq = rInner * rInner;

    const int x0 = std::max(0, x);
    const int y0 = std::max(0, y);
    const int x1 = std::min(fb.width - 1, x + w - 1);
    const int y1 = std::min(fb.height - 1, y + h - 1);

    const int leftCx = x + r;
    const int rightCx = x + w - 1 - r;
    const int topCy = y + r;
    const int botCy = y + h - 1 - r;
    const int bLeft = x + grosorBorde;
    const int bRight = x + w - 1 - grosorBorde;
    const int bTop = y + grosorBorde;
    const int bBot = y + h - 1 - grosorBorde;
    const bool opaco = (relleno.a == 255 && borde.a == 255);

    for (int py = y0; py <= y1; ++py) {
        int dy = 0;
        if (py < topCy) dy = topCy - py;
        else if (py > botCy) dy = py - botCy;
        const bool bordeVert = (py < bTop) || (py > bBot);
        const std::size_t filaIdx = static_cast<std::size_t>(py) * static_cast<std::size_t>(fb.width);

        if (dy == 0 && opaco) {
            if (bordeVert) {
                for (int px = x0; px <= x1; ++px) {
                    fb.color[filaIdx + static_cast<std::size_t>(px)] = borde;
                }
            } else {
                const int midStart = std::max(x0, bLeft);
                const int midEnd = std::min(x1, bRight);
                for (int px = x0; px < midStart; ++px) {
                    fb.color[filaIdx + static_cast<std::size_t>(px)] = borde;
                }
                for (int px = midStart; px <= midEnd; ++px) {
                    fb.color[filaIdx + static_cast<std::size_t>(px)] = relleno;
                }
                for (int px = midEnd + 1; px <= x1; ++px) {
                    fb.color[filaIdx + static_cast<std::size_t>(px)] = borde;
                }
            }
            continue;
        }

        const int dySq = dy * dy;
        for (int px = x0; px <= x1; ++px) {
            int dx = 0;
            if (px < leftCx) dx = leftCx - px;
            else if (px > rightCx) dx = px - rightCx;

            const int distSq = dx * dx + dySq;
            if (distSq > rSq) {
                continue;
            }

            const bool enBordeRecto = bordeVert || (px < bLeft) || (px > bRight);
            const bool enBordeEsquina = (dx > 0 && dy > 0 && distSq >= rInnerSq);
            const ast::Color col = (enBordeRecto || enBordeEsquina) ? borde : relleno;
            if (opaco) {
                fb.color[filaIdx + static_cast<std::size_t>(px)] = col;
            } else {
                escribirPixelRapido(fb, px, py, col);
            }
        }
    }
}

void dibujarTextoEnvueltoEnCaja(
    ast::Framebuffer& fb,
    int x,
    int y,
    int anchoCaja,
    int altoMax,
    std::string_view texto,
    ast::Color color) noexcept
{
    const std::size_t maxChars = static_cast<std::size_t>(std::max(8, anchoCaja / 6));
    std::size_t pos = 0;
    int lineaY = y;

    while (pos < texto.size() && (lineaY - y + 7) <= altoMax) {
        while (pos < texto.size() && texto[pos] == ' ') ++pos;
        if (pos >= texto.size()) break;

        std::size_t len = std::min(maxChars, texto.size() - pos);
        if (pos + len < texto.size() && texto[pos + len] != ' ') {
            const std::size_t ultimoEspacio = texto.substr(pos, len).rfind(' ');
            if (ultimoEspacio != std::string_view::npos && ultimoEspacio > 0) {
                len = ultimoEspacio;
            }
        }
        const std::string_view linea = texto.substr(pos, len);
        const int anchoLinea = static_cast<int>(linea.size()) * 6;
        const int lx = x + std::max(0, (anchoCaja - anchoLinea) / 2);
        ast::RenderizadorHUD::dibujarTexto(fb, lx, lineaY, linea, color, 1);
        pos += len;
        lineaY += 11;
    }
}

struct PaletaTarjeta {
    ast::Color borde;
    ast::Color fondo;
    ast::Color titulo;
    ast::Color descripcion;
    const ast::SpriteTexture* icono;
};

[[nodiscard]] PaletaTarjeta paletaParaCategoria(
    ast::CategoriaMejora cat,
    const RecursosJuego& recursos) noexcept
{
    switch (cat) {
        case ast::CategoriaMejora::Dano:
            return PaletaTarjeta{
                ast::Color{238, 64, 72, 255},
                ast::Color{92, 30, 38, 255},
                ast::Color{255, 228, 228, 255},
                ast::Color{255, 195, 198, 255},
                &recursos.texIconoDiana
            };
        case ast::CategoriaMejora::Teledirigido:
            return PaletaTarjeta{
                ast::Color{66, 230, 112, 255},
                ast::Color{24, 78, 44, 255},
                ast::Color{225, 255, 234, 255},
                ast::Color{188, 245, 205, 255},
                &recursos.texIconoDirigido
            };
        case ast::CategoriaMejora::HP:
            return PaletaTarjeta{
                ast::Color{245, 108, 178, 255},
                ast::Color{92, 34, 68, 255},
                ast::Color{255, 230, 244, 255},
                ast::Color{255, 198, 228, 255},
                &recursos.texIconoHP
            };
        case ast::CategoriaMejora::Proyectiles:
            return PaletaTarjeta{
                ast::Color{248, 210, 60, 255},
                ast::Color{94, 78, 24, 255},
                ast::Color{255, 250, 210, 255},
                ast::Color{252, 236, 168, 255},
                &recursos.texIconoProyectiles
            };
        case ast::CategoriaMejora::Nave:
            return PaletaTarjeta{
                ast::Color{76, 218, 252, 255},
                ast::Color{24, 74, 96, 255},
                ast::Color{226, 250, 255, 255},
                ast::Color{186, 236, 250, 255},
                &recursos.texIconoNave
            };
    }
    return PaletaTarjeta{
        ast::Color{76, 218, 252, 255},
        ast::Color{24, 74, 96, 255},
        ast::Color{226, 250, 255, 255},
        ast::Color{186, 236, 250, 255},
        &recursos.texIconoNave
    };
}

// Selector de mejoras con codigo de colores, esquinas redondeadas con borde grueso,
// icono 32x32 (escalado 2x) arriba centrado y boton de Shuffle (-10 XP acumulativo).
// foco: 0, 1, 2 = tarjetas 1..3 | 3 = boton Shuffle
void dibujarSelectorMejorasEstilizado(
    ast::Framebuffer& fb,
    const ast::SistemaEntidades& sim,
    const ast::DirectorProgresion& progresion,
    const RecursosJuego& recursos,
    int foco) noexcept
{
    dibujarTextoCentrado(fb, 14, "SUBIDA DE NIVEL - ELIGE UNA MEJORA", ast::Color{255, 240, 130, 255}, 1);
    if (progresion.mejorasEnCola > 1) {
        char colaBuf[48];
        std::snprintf(colaBuf, sizeof(colaBuf), "MEJORAS PENDIENTES EN COLA: %d", progresion.mejorasEnCola);
        dibujarTextoCentrado(fb, 26, colaBuf, ast::Color{120, 240, 255, 255}, 1);
    }

    const int gap = 14;
    const int cardW = 184;
    const int cardH = 216;
    const int totalW = cardW * 3 + gap * 2;
    const int startX = (fb.width - totalW) / 2;
    const int startY = 44;

    for (int i = 0; i < 3; ++i) {
        const int cx = startX + i * (cardW + gap);
        const bool sel = (foco == i);
        const ast::TipoMejoraExt tipo = progresion.tiposOpcionesActuales[static_cast<std::size_t>(i)];
        const PaletaTarjeta pal = paletaParaCategoria(ast::categoriaDeMejora(tipo), recursos);

        const ast::Color colBorde = sel ? ast::Color{255, 255, 255, 255} : pal.borde;
        const int grosor = sel ? 4 : 3;
        const int yCard = sel ? (startY - 4) : startY;

        if (sel) {
            dibujarRectanguloRedondeado(fb, cx - 2, yCard - 2, cardW + 4, cardH + 4, 14, pal.borde, pal.borde, 2);
        }
        dibujarRectanguloRedondeado(fb, cx, yCard, cardW, cardH, 12, pal.fondo, colBorde, grosor);

        // Badge de numero de tarjeta
        char teclaBuf[8];
        std::snprintf(teclaBuf, sizeof(teclaBuf), "[%d]", i + 1);
        dibujarRectanguloRedondeado(fb, cx + 10, yCard + 10, 28, 16, 4, ast::Color{12, 18, 30, 255}, pal.borde, 1);
        ast::RenderizadorHUD::dibujarTexto(fb, cx + 15, yCard + 15, teclaBuf, ast::Color{255, 245, 165, 255}, 1);

        // Icono 32x32 escalado 2x (64x64) centrado en la parte superior
        const int iconSize = 64;
        const int iconX = cx + (cardW - iconSize) / 2;
        const int iconY = yCard + 22;
        if (pal.icono != nullptr) {
            dibujarSprite2D(fb, *pal.icono, iconX, iconY, 2);
        }

        // Nombre de la mejora centrado debajo del icono
        const auto& card = sim.opcionesMejoraActuales[static_cast<std::size_t>(i)];
        const std::string_view tituloSv(card.titulo);
        const int anchoTit = static_cast<int>(tituloSv.size()) * 6;
        ast::RenderizadorHUD::dibujarTexto(
            fb, cx + std::max(8, (cardW - anchoTit) / 2), yCard + 102, tituloSv, pal.titulo, 1);

        // Separador del tono de la categoria
        ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, cx + 16, yCard + 116, cardW - 32, 2, pal.borde);

        // Descripcion breve envuelta por palabras
        dibujarTextoEnvueltoEnCaja(fb, cx + 12, yCard + 128, cardW - 24, 72, card.descripcion, pal.descripcion);
    }

    // Boton de SHUFFLE abajo centrado con penalizacion acumulativa (-10 XP por roll)
    const int btnW = 340;
    const int btnH = 44;
    const int btnX = (fb.width - btnW) / 2;
    const int btnY = startY + cardH + 20;
    const bool focoShuffle = (foco == 3);
    const ast::Color fondoBtn = focoShuffle ? ast::Color{76, 44, 118, 255} : ast::Color{34, 24, 58, 255};
    const ast::Color bordeBtn = focoShuffle ? ast::Color{255, 235, 115, 255} : ast::Color{175, 115, 245, 255};

    dibujarRectanguloRedondeado(fb, btnX, btnY, btnW, btnH, 10, fondoBtn, bordeBtn, focoShuffle ? 3 : 2);
    dibujarTextoCentrado(
        fb, btnY + 8,
        focoShuffle ? "> SHUFFLE CARTAS <" : "SHUFFLE CARTAS",
        focoShuffle ? ast::Color{255, 245, 145, 255} : ast::Color{230, 210, 255, 255}, 1);

    char penBuf[80];
    if (progresion.rollsEnSeleccionActual == 0) {
        std::snprintf(penBuf, sizeof(penBuf), "COSTE: -10 XP AL INICIAR EL PROXIMO NIVEL (ACUMULATIVO)");
    } else {
        std::snprintf(
            penBuf, sizeof(penBuf),
            "ROLLS: %d  |  PROX. NIVEL INICIA CON -%.0f XP (-10 XP/ROLL)",
            progresion.rollsEnSeleccionActual,
            progresion.penalizacionXPShuffleAcumulada);
    }
    dibujarTextoCentrado(fb, btnY + 24, penBuf, ast::Color{255, 165, 145, 255}, 1);
}

void dibujarPanelConfiguracion(
    ast::Framebuffer& fb,
    const ConfiguracionJuego& cfg,
    int indiceSeleccionado) noexcept
{
    const int boxW = 420;
    const int boxH = 212;
    const int bx = (fb.width - boxW) / 2;
    const int by = (fb.height - boxH) / 2;

    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, bx, by, boxW, boxH, ast::Color{12, 20, 36, 255});
    ast::RenderizadorHUD::dibujarRectanguloBorde(fb, bx, by, boxW, boxH, ast::Color{105, 205, 255, 255});

    dibujarTextoCentrado(fb, by + 14, "CONFIGURACION", ast::Color{120, 240, 255, 255}, 2);

    const std::array<const char*, 6> etiquetas{{
        "VOLUMEN MAESTRO",
        "VOLUMEN OST",
        "VOLUMEN SFX",
        "SENSIBILIDAD RATON",
        "INVERTIR EJE Y",
        "VOLVER"
    }};

    char valBuf[32];
    for (int i = 0; i < 6; ++i) {
        const int ry = by + 48 + i * 25;
        const bool sel = (indiceSeleccionado == i);
        if (sel) {
            ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, bx + 14, ry - 4, boxW - 28, 19, ast::Color{28, 52, 86, 255});
            ast::RenderizadorHUD::dibujarRectanguloBorde(fb, bx + 14, ry - 4, boxW - 28, 19, ast::Color{255, 230, 105, 255});
        }
        const ast::Color colTxt = sel ? ast::Color{255, 240, 125, 255} : ast::Color{210, 228, 248, 255};
        ast::RenderizadorHUD::dibujarTexto(fb, bx + 24, ry + 1, sel ? ">" : " ", colTxt, 1);
        ast::RenderizadorHUD::dibujarTexto(fb, bx + 36, ry + 1, etiquetas[static_cast<std::size_t>(i)], colTxt, 1);

        const int barX = bx + 204;
        const int barW = 132;
        if (i == 0) {
            ast::RenderizadorHUD::dibujarBarraProgreso(fb, barX, ry, barW, 11, cfg.volumenMaestro, 1.0f, ast::Color{90, 220, 255, 255});
            std::snprintf(valBuf, sizeof(valBuf), "%3d%%", static_cast<int>(std::lround(cfg.volumenMaestro * 100.0f)));
            ast::RenderizadorHUD::dibujarTexto(fb, barX + barW + 10, ry + 1, valBuf, colTxt, 1);
        } else if (i == 1) {
            ast::RenderizadorHUD::dibujarBarraProgreso(fb, barX, ry, barW, 11, cfg.volumenOST, 1.0f, ast::Color{170, 130, 255, 255});
            std::snprintf(valBuf, sizeof(valBuf), "%3d%%", static_cast<int>(std::lround(cfg.volumenOST * 100.0f)));
            ast::RenderizadorHUD::dibujarTexto(fb, barX + barW + 10, ry + 1, valBuf, colTxt, 1);
        } else if (i == 2) {
            ast::RenderizadorHUD::dibujarBarraProgreso(fb, barX, ry, barW, 11, cfg.volumenSFX, 1.0f, ast::Color{95, 240, 155, 255});
            std::snprintf(valBuf, sizeof(valBuf), "%3d%%", static_cast<int>(std::lround(cfg.volumenSFX * 100.0f)));
            ast::RenderizadorHUD::dibujarTexto(fb, barX + barW + 10, ry + 1, valBuf, colTxt, 1);
        } else if (i == 3) {
            ast::RenderizadorHUD::dibujarBarraProgreso(fb, barX, ry, barW, 11, cfg.escalaSensibilidad - 0.2f, 2.8f, ast::Color{255, 200, 75, 255});
            std::snprintf(valBuf, sizeof(valBuf), "%.1fX", cfg.escalaSensibilidad);
            ast::RenderizadorHUD::dibujarTexto(fb, barX + barW + 10, ry + 1, valBuf, colTxt, 1);
        } else if (i == 4) {
            const char* estadoInv = cfg.invertirEjeY ? "[ SI ]" : "[ NO ]";
            ast::RenderizadorHUD::dibujarTexto(
                fb, barX, ry + 1, estadoInv,
                cfg.invertirEjeY ? ast::Color{110, 245, 160, 255} : ast::Color{190, 210, 235, 255}, 1);
        }
    }
}

void dibujarPanelControles(ast::Framebuffer& fb) noexcept {
    const int boxW = 460;
    const int boxH = 240;
    const int bx = (fb.width - boxW) / 2;
    const int by = (fb.height - boxH) / 2;

    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, bx, by, boxW, boxH, ast::Color{12, 20, 36, 255});
    ast::RenderizadorHUD::dibujarRectanguloBorde(fb, bx, by, boxW, boxH, ast::Color{105, 205, 255, 255});

    dibujarTextoCentrado(fb, by + 14, "CONTROLES Y OBJETIVO", ast::Color{120, 240, 255, 255}, 2);

    const std::array<const char*, 9> lineas{{
        "WASD / FLECHAS       : EMPUJE 3D (INERCIA RESIDUAL)",
        "ESPACIO / B          : SUBIR / BAJAR EN EJE VERTICAL",
        "SHIFT                : SPRINT EN DIRECCION DE APUNTADO",
        "RATON                : CAMARA LIBRE 360 GRADOS",
        "ENTER/ESP/CLIC IZQ   : INTERACTUAR EN MENUS",
        "TECLAS 1 / 2 / 3     : ELEGIR TARJETA AL SUBIR NIVEL",
        "P / ESC              : PAUSA Y CONFIGURACION",
        "BALIZAS              : MEJORA ALEATORIA O +100/+200 XP",
        "OBJETIVO             : 3 SECTORES, JEFE FINAL Y ESCAPE"
    }};

    for (std::size_t i = 0; i < lineas.size(); ++i) {
        const ast::Color col = (i >= 7) ? ast::Color{255, 235, 130, 255} : ast::Color{215, 235, 252, 255};
        ast::RenderizadorHUD::dibujarTexto(fb, bx + 22, by + 46 + static_cast<int>(i) * 16, lineas[i], col, 1);
    }

    const int btnW = 136;
    const int btnX = (fb.width - btnW) / 2;
    const int btnY = by + boxH - 32;
    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, btnX, btnY, btnW, 20, ast::Color{32, 62, 105, 255});
    ast::RenderizadorHUD::dibujarRectanguloBorde(fb, btnX, btnY, btnW, 20, ast::Color{255, 230, 105, 255});
    dibujarTextoCentrado(fb, btnY + 6, "> VOLVER <", ast::Color{255, 242, 135, 255}, 1);
}

void dibujarPantallaMenu(
    ast::Framebuffer& fb,
    const RecursosJuego& recursos,
    float tiempoAcumulado,
    SubmenuPrincipal submenu,
    int opcionMenu,
    int opcionConfig,
    const ConfiguracionJuego& cfg) noexcept
{
    fb.clear(ast::Color{2, 4, 10, 255}, 1.0f);

    ast::Camera camMenu(
        ast::degToRad(55.0f),
        static_cast<float>(fb.width) / static_cast<float>(fb.height),
        0.1f,
        400.0f);
    camMenu.setPosition(ast::Vec3{-3.8f, -18.5f, 5.2f});
    camMenu.lookAtTarget(ast::Vec3{-2.2f, 0.0f, 0.0f});

    dibujarEstrellasFondo(fb, recursos.estrellasFondo, camMenu);

    ast::RenderMaterial matNave{};
    matNave.baseColor = ast::Color{170, 210, 245, 255};
    const ast::Mat4 modelo =
        ast::T(2.6f, 0.0f, -0.4f) *
        ast::Rz(tiempoAcumulado * 0.55f) *
        ast::Rx(std::sin(tiempoAcumulado * 0.85f) * 0.14f);
    ast::renderMesh(fb, recursos.naveMesh, modelo, camMenu, ast::normalize(ast::Vec3{0.5f, -0.6f, 0.7f}), matNave);

    // Cabecera estilizada
    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, 0, 0, fb.width, 60, ast::Color{6, 12, 24, 255});
    ast::RenderizadorHUD::dibujarLinea(fb, 0, 60, fb.width - 1, 60, ast::Color{55, 130, 200, 255});
    dibujarTextoCentrado(fb, 16, "ASTEROIDS 2.5D", ast::Color{120, 240, 255, 255}, 3);

    if (submenu == SubmenuPrincipal::Principal) {
        const int px = 34;
        const int py = 92;
        const int pw = 236;
        const int ph = 186;
        ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, px, py, pw, ph, ast::Color{10, 18, 32, 255});
        ast::RenderizadorHUD::dibujarRectanguloBorde(fb, px, py, pw, ph, ast::Color{85, 175, 235, 255});

        const std::array<const char*, 4> opciones{{"JUGAR", "CONFIGURACION", "CONTROLES", "SALIR"}};
        for (int i = 0; i < 4; ++i) {
            const int oy = py + 20 + i * 36;
            const bool sel = (opcionMenu == i);
            const ast::Color fondo = sel ? ast::Color{32, 62, 105, 255} : ast::Color{14, 24, 42, 255};
            const ast::Color borde = sel ? ast::Color{255, 230, 100, 255} : ast::Color{50, 95, 140, 255};
            const ast::Color texto = sel ? ast::Color{255, 242, 135, 255} : ast::Color{205, 225, 245, 255};

            ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, px + 14, oy, pw - 28, 26, fondo);
            ast::RenderizadorHUD::dibujarRectanguloBorde(fb, px + 14, oy, pw - 28, 26, borde);
            ast::RenderizadorHUD::dibujarTexto(fb, px + 24, oy + 6, sel ? ">" : " ", texto, 2);
            ast::RenderizadorHUD::dibujarTexto(fb, px + 44, oy + 9, opciones[static_cast<std::size_t>(i)], texto, 1);
        }
    } else if (submenu == SubmenuPrincipal::Configuracion) {
        dibujarPanelConfiguracion(fb, cfg, opcionConfig);
    } else if (submenu == SubmenuPrincipal::Controles) {
        dibujarPanelControles(fb);
    }
}

// Pantalla de fin de escenario (viaje rapido por agujero de gusano):
// - Fondo espacial psicodelico animado con LUT precalculada (160x90 -> bloques 4x4, 0 sin/cos/sqrt por pixel)
// - Nave 3D de cerca moviendose adelante/atras en un plano inclinado ligeramente hacia abajo,
//   observada desde la derecha
// - Estadisticas apareciendo progresivamente + boton CONTINUAR
void dibujarPantallaFinSector(
    ast::Framebuffer& fb,
    const RecursosJuego& recursos,
    const ast::DirectorProgresion& progresion,
    float tiempoEscena,
    bool botonContinuarActivo) noexcept
{
    // 1. Fondo espacial psicodelico por LUT entera en bloques 4x4 y limpieza de Z-Buffer
    std::fill(fb.depth.begin(), fb.depth.end(), 1.0f);

    const int tFlow = static_cast<int>(tiempoEscena * 95.0f);
    const int tSpin = static_cast<int>(tiempoEscena * 48.0f);
    const int tHue  = static_cast<int>(tiempoEscena * 34.0f);
    const auto& sinLUT = recursos.sinLUT;
    const auto& invDistArr = recursos.tunelInvDist;
    const auto& angArr = recursos.tunelAng;
    const auto& brilloArr = recursos.tunelBrillo;

    constexpr int kW = RecursosJuego::kTunelW;
    constexpr int kH = RecursosJuego::kTunelH;
    const int fbW = fb.width;
    const int fbH = fb.height;

    for (int ty = 0; ty < kH; ++ty) {
        const int py0 = ty * 4;
        if (py0 >= fbH) break;
        const int pyMax = std::min(py0 + 4, fbH);
        const std::size_t rowOff = static_cast<std::size_t>(ty * kW);
        const int tyShift = ty << 1;

        for (int tx = 0; tx < kW; ++tx) {
            const int px0 = tx * 4;
            if (px0 >= fbW) break;
            const std::size_t idx = rowOff + static_cast<std::size_t>(tx);

            const int invD = invDistArr[idx];
            const int ang  = angArr[idx];
            const int brillo = brilloArr[idx];

            const int u = (invD - tFlow) & 255;
            const int w1 = sinLUT[(u * 2 + ang * 4) & 255];
            const int w2 = sinLUT[(u - ang * 3 + tSpin) & 255];

            const int mixR = sinLUT[(w1 + (tx << 1) + tHue) & 255];
            const int mixG = sinLUT[(w2 + 85 + tyShift + (tHue >> 1)) & 255];
            const int mixB = sinLUT[(w1 - (w2 >> 1) + 170) & 255];

            const ast::Color col{
                static_cast<std::uint8_t>(((18 + ((165 * mixR) >> 8)) * brillo) >> 8),
                static_cast<std::uint8_t>(((12 + ((125 * mixG) >> 8)) * brillo) >> 8),
                static_cast<std::uint8_t>(((38 + ((195 * mixB) >> 8)) * brillo) >> 8),
                255
            };

            const int pxMax = std::min(px0 + 4, fbW);
            for (int py = py0; py < pyMax; ++py) {
                ast::Color* fila = fb.color.data() + static_cast<std::size_t>(py) * static_cast<std::size_t>(fbW);
                for (int px = px0; px < pxMax; ++px) {
                    fila[px] = col;
                }
            }
        }
    }

    // Estelas radiales de hipervelocidad saliendo del punto de fuga
    const float cx = static_cast<float>(fb.width) * 0.64f;
    const float cy = static_cast<float>(fb.height) * 0.56f;
    for (int i = 0; i < 24; ++i) {
        const float ang = static_cast<float>(i) * (2.0f * ast::kPi / 24.0f) + std::sin(tiempoEscena * 0.5f) * 0.2f;
        const float fase = std::fmod(tiempoEscena * 1.9f + static_cast<float>(i) * 0.37f, 1.0f);
        const float r0 = 18.0f + fase * 220.0f;
        const float r1 = r0 + 24.0f + fase * 55.0f;
        const int x0 = static_cast<int>(cx + std::cos(ang) * r0);
        const int y0 = static_cast<int>(cy + std::sin(ang) * r0);
        const int x1 = static_cast<int>(cx + std::cos(ang) * r1);
        const int y1 = static_cast<int>(cy + std::sin(ang) * r1);
        const ast::Color colRayo = (i % 3 == 0) ? ast::Color{120, 245, 255, 255}
                                 : (i % 3 == 1) ? ast::Color{255, 130, 240, 255}
                                                : ast::Color{255, 235, 140, 255};
        ast::drawLineBresenham(fb, x0, y0, x1, y1, colRayo);
    }

    // 2. Nave 3D de cerca observada desde la derecha, en plano inclinado ligeramente hacia abajo,
    //    moviendose de adelante hacia atras simulando viaje rapido
    ast::Camera camViaje(
        ast::degToRad(52.0f),
        static_cast<float>(fb.width) / static_cast<float>(fb.height),
        0.1f,
        300.0f);
    camViaje.setPosition(ast::Vec3{10.8f, 3.6f, 4.4f});
    camViaje.lookAtTarget(ast::Vec3{-2.4f, 0.4f, -0.6f});

    const float pitchPlano = ast::degToRad(-12.0f);
    const float avance = std::sin(tiempoEscena * 2.2f) * 2.4f + std::sin(tiempoEscena * 5.8f) * 0.22f;
    const float alabeo = ast::degToRad(14.0f) + std::sin(tiempoEscena * 1.7f) * 0.08f;
    const ast::Vec3 dirViaje{0.0f, std::cos(pitchPlano), std::sin(pitchPlano)};
    const ast::Vec3 posNave = ast::Vec3{1.4f, 0.2f, -0.3f} + dirViaje * avance;

    const ast::Mat4 modeloNave =
        ast::T(posNave) * ast::Rx(pitchPlano) * ast::Ry(alabeo);

    ast::RenderMaterial matNave{};
    matNave.baseColor = ast::Color{205, 225, 255, 255};
    matNave.ambient = 0.34f;
    matNave.diffuse = 0.66f;
    const ast::Vec3 luzPsico = ast::normalize(ast::Vec3{
        0.6f + 0.3f * std::sin(tiempoEscena * 2.3f),
        -0.4f,
        0.7f
    });
    ast::renderMesh(fb, recursos.naveMesh, modeloNave, camViaje, luzPsico, matNave);

    // Chorro luminoso detras de los 4 propulsores en popa
    const std::array<ast::Vec3, 4> toberasLocal{{
        {-1.8f, -4.9f, -0.4f},
        { 1.8f, -4.9f, -0.4f},
        {-0.8f, -4.9f, -1.2f},
        { 0.8f, -4.9f, -1.2f},
    }};
    const float largoLlama = 4.2f + 1.4f * std::sin(tiempoEscena * 24.0f);
    for (const auto& tob : toberasLocal) {
        const ast::Vec3 p0 = ast::toVec3(modeloNave * ast::toVec4(tob, 1.0f));
        const ast::Vec3 p1 = ast::toVec3(modeloNave * ast::toVec4(ast::Vec3{tob.x, tob.y - largoLlama, tob.z}, 1.0f));
        ast::renderLine3D(fb, p0, p1, camViaje, ast::Color{110, 245, 255, 255});
    }

    // 3. Panel de estadisticas opaco a la izquierda apareciendo progresivamente + boton CONTINUAR
    const int px = 18;
    const int py = 24;
    const int pw = 296;
    const int ph = fb.height - 48;
    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, px, py, pw, ph, ast::Color{10, 16, 32, 255});
    ast::RenderizadorHUD::dibujarRectanguloBorde(fb, px, py, pw, ph, ast::Color{140, 225, 255, 255});

    char titulo[48];
    std::snprintf(titulo, sizeof(titulo), "SECTOR %d COMPLETADO", progresion.sectorCompletado);
    ast::RenderizadorHUD::dibujarTexto(fb, px + 16, py + 16, titulo, ast::Color{120, 245, 255, 255}, 2);
    ast::RenderizadorHUD::dibujarTexto(fb, px + 16, py + 38, "VIAJE POR AGUJERO DE GUSANO", ast::Color{230, 155, 255, 255}, 1);
    ast::RenderizadorHUD::dibujarLinea(fb, px + 14, py + 52, px + pw - 14, py + 52, ast::Color{90, 150, 220, 255});

    const auto& st = progresion.statsUltimoSector;
    struct LineaStat {
        float tAparicion;
        const char* etiqueta;
        int valor;
        ast::Color color;
    };
    const std::array<LineaStat, 5> stats{{
        {0.55f, "ASTEROIDES DESTRUIDOS", st.asteroidesDestruidos, ast::Color{225, 210, 185, 255}},
        {1.20f, "ALIENS DESTRUIDOS",     st.aliensDestruidos,     ast::Color{130, 245, 195, 255}},
        {1.85f, "NAVES DESTRUIDAS",      st.navesDestruidas,      ast::Color{130, 210, 255, 255}},
        {2.50f, "MONSTRUOS DESTRUIDOS",  st.monstruosDestruidos,  ast::Color{255, 130, 165, 255}},
        {3.15f, "DANO TOTAL INFLIGIDO",  static_cast<int>(std::lround(st.danoTotalInfligido)), ast::Color{255, 235, 110, 255}},
    }};

    char valBuf[32];
    for (std::size_t i = 0; i < stats.size(); ++i) {
        if (tiempoEscena < stats[i].tAparicion) continue;
        const int ry = py + 68 + static_cast<int>(i) * 28;
        ast::RenderizadorHUD::dibujarTexto(fb, px + 16, ry, stats[i].etiqueta, ast::Color{215, 230, 250, 255}, 1);
        std::snprintf(valBuf, sizeof(valBuf), "%d", stats[i].valor);
        const int anchoVal = static_cast<int>(std::string_view(valBuf).size()) * 12;
        ast::RenderizadorHUD::dibujarTexto(fb, px + pw - 18 - anchoVal, ry - 3, valBuf, stats[i].color, 2);
    }

    // Boton CONTINUAR (sin textos guia ni aviso de espera de OST)
    const int btnY = py + ph - 48;
    if (botonContinuarActivo) {
        const bool pulso = (std::sin(tiempoEscena * 5.0f) > 0.0f);
        const ast::Color fondoBtn = pulso ? ast::Color{36, 78, 128, 255} : ast::Color{24, 54, 94, 255};
        ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, px + 20, btnY, pw - 40, 28, fondoBtn);
        ast::RenderizadorHUD::dibujarRectanguloBorde(fb, px + 20, btnY, pw - 40, 28, ast::Color{255, 235, 105, 255});
        char btnTxt[48];
        std::snprintf(btnTxt, sizeof(btnTxt), "> CONTINUAR A SECTOR %d <", progresion.sectorCompletado + 1);
        ast::RenderizadorHUD::dibujarTexto(fb, px + 46, btnY + 10, btnTxt, ast::Color{255, 245, 145, 255}, 1);
    } else {
        ast::RenderizadorHUD::dibujarTexto(fb, px + 42, btnY + 10, "CALCULANDO ESTADISTICAS...", ast::Color{170, 200, 235, 255}, 1);
    }
}

// Pantalla final (Victoria / Derrota): misma composicion que la pantalla de estadisticas
// de fin de sector (panel de estadisticas a la izquierda + nave 3D de cerca a la derecha),
// pero mostrando el espacio normal con estrellas en lugar del fondo psicodelico.
void dibujarPantallaFinPartida(
    ast::Framebuffer& fb,
    bool victoria,
    const ast::SistemaEntidades& sim,
    const ast::DirectorProgresion& progresion,
    const RecursosJuego& recursos,
    float tiempoEscena,
    bool botonVolverActivo) noexcept
{
    // 1. Fondo espacial normal (azul profundo + estrellas 3D)
    fb.clear(ast::Color{2, 4, 10, 255}, 1.0f);

    ast::Camera camFin(
        ast::degToRad(52.0f),
        static_cast<float>(fb.width) / static_cast<float>(fb.height),
        0.1f,
        450.0f);
    camFin.setPosition(ast::Vec3{10.8f, 3.6f, 4.4f});
    camFin.lookAtTarget(ast::Vec3{-2.4f, 0.4f, -0.6f});

    dibujarEstrellasFondo(fb, recursos.estrellasFondo, camFin);

    // 2. Nave 3D observada desde la derecha en plano ligeramente inclinado
    const float pitchPlano = victoria ? ast::degToRad(-10.0f) : ast::degToRad(-18.0f);
    const float avance = victoria
        ? (std::sin(tiempoEscena * 1.6f) * 1.4f)
        : (std::sin(tiempoEscena * 0.7f) * 0.6f);
    const float alabeo = victoria
        ? (ast::degToRad(12.0f) + std::sin(tiempoEscena * 1.2f) * 0.06f)
        : (ast::degToRad(26.0f) + std::sin(tiempoEscena * 0.9f) * 0.16f);
    const ast::Vec3 dirViaje{0.0f, std::cos(pitchPlano), std::sin(pitchPlano)};
    const ast::Vec3 posNave = ast::Vec3{1.4f, 0.2f, -0.3f} + dirViaje * avance;
    const ast::Mat4 modeloNave = ast::T(posNave) * ast::Rx(pitchPlano) * ast::Ry(alabeo);

    ast::RenderMaterial matNave{};
    matNave.baseColor = victoria ? ast::Color{185, 225, 255, 255} : ast::Color{175, 95, 95, 255};
    matNave.ambient = 0.30f;
    matNave.diffuse = 0.70f;
    ast::renderMesh(fb, recursos.naveMesh, modeloNave, camFin, ast::normalize(ast::Vec3{0.55f, -0.45f, 0.7f}), matNave);

    if (victoria) {
        const std::array<ast::Vec3, 4> toberasLocal{{
            {-1.8f, -4.9f, -0.4f},
            { 1.8f, -4.9f, -0.4f},
            {-0.8f, -4.9f, -1.2f},
            { 0.8f, -4.9f, -1.2f},
        }};
        const float largoLlama = 2.6f + 0.8f * std::sin(tiempoEscena * 16.0f);
        for (const auto& tob : toberasLocal) {
            const ast::Vec3 p0 = ast::toVec3(modeloNave * ast::toVec4(tob, 1.0f));
            const ast::Vec3 p1 = ast::toVec3(modeloNave * ast::toVec4(ast::Vec3{tob.x, tob.y - largoLlama, tob.z}, 1.0f));
            ast::renderLine3D(fb, p0, p1, camFin, ast::Color{95, 235, 255, 255});
        }
    }

    // 3. Panel de estadisticas totales a la izquierda (mismo estilo que fin de sector)
    const int px = 18;
    const int py = 20;
    const int pw = 304;
    const int ph = fb.height - 40;
    const ast::Color colBorde = victoria ? ast::Color{90, 240, 150, 255} : ast::Color{245, 85, 85, 255};
    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, px, py, pw, ph, ast::Color{10, 16, 30, 255});
    ast::RenderizadorHUD::dibujarRectanguloBorde(fb, px, py, pw, ph, colBorde);

    ast::RenderizadorHUD::dibujarTexto(
        fb, px + 16, py + 14,
        victoria ? "VICTORIA" : "DERROTA",
        colBorde, 2);
    ast::RenderizadorHUD::dibujarTexto(
        fb, px + 16, py + 34,
        victoria ? "ESCAPE DEL SISTEMA COMPLETADO" : "INTEGRIDAD DE NAVE PERDIDA",
        victoria ? ast::Color{175, 245, 210, 255} : ast::Color{255, 165, 165, 255}, 1);

    const int segs = static_cast<int>(progresion.tiempoTotalPartida);
    char resumen[96];
    std::snprintf(
        resumen, sizeof(resumen),
        "SEC %d/%d  NV %d  PTS %06d  %02d:%02d",
        progresion.sectorActual, progresion.config.totalSectores,
        sim.nivel, sim.puntaje, segs / 60, segs % 60);
    ast::RenderizadorHUD::dibujarTexto(fb, px + 16, py + 48, resumen, ast::Color{255, 235, 120, 255}, 1);
    ast::RenderizadorHUD::dibujarLinea(fb, px + 14, py + 62, px + pw - 14, py + 62, ast::Color{70, 120, 165, 255});

    const auto& st = progresion.statsPartida;
    struct LineaStat {
        float tAparicion;
        const char* etiqueta;
        int valor;
        ast::Color color;
    };
    const std::array<LineaStat, 5> stats{{
        {0.25f, "ASTEROIDES DESTRUIDOS", st.asteroidesDestruidos, ast::Color{225, 210, 185, 255}},
        {0.55f, "ALIENS DESTRUIDOS",     st.aliensDestruidos,     ast::Color{130, 245, 195, 255}},
        {0.85f, "NAVES DESTRUIDAS",      st.navesDestruidas,      ast::Color{130, 210, 255, 255}},
        {1.15f, "MONSTRUOS DESTRUIDOS",  st.monstruosDestruidos,  ast::Color{255, 130, 165, 255}},
        {1.45f, "DANO TOTAL INFLIGIDO",  static_cast<int>(std::lround(st.danoTotalInfligido)), ast::Color{255, 235, 110, 255}},
    }};

    char valBuf[32];
    for (std::size_t i = 0; i < stats.size(); ++i) {
        if (tiempoEscena < stats[i].tAparicion) continue;
        const int ry = py + 76 + static_cast<int>(i) * 28;
        ast::RenderizadorHUD::dibujarTexto(fb, px + 16, ry, stats[i].etiqueta, ast::Color{215, 230, 250, 255}, 1);
        std::snprintf(valBuf, sizeof(valBuf), "%d", stats[i].valor);
        const int anchoVal = static_cast<int>(std::string_view(valBuf).size()) * 12;
        ast::RenderizadorHUD::dibujarTexto(fb, px + pw - 18 - anchoVal, ry - 3, valBuf, stats[i].color, 2);
    }

    const int btnY = py + ph - 44;
    if (botonVolverActivo) {
        const bool pulso = (std::sin(tiempoEscena * 5.0f) > 0.0f);
        const ast::Color fondoBtn = pulso ? ast::Color{36, 78, 128, 255} : ast::Color{24, 54, 94, 255};
        ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, px + 24, btnY, pw - 48, 28, fondoBtn);
        ast::RenderizadorHUD::dibujarRectanguloBorde(fb, px + 24, btnY, pw - 48, 28, colBorde);
        ast::RenderizadorHUD::dibujarTexto(fb, px + 76, btnY + 10, "> VOLVER AL MENU <", ast::Color{255, 245, 145, 255}, 1);
    }
}

bool actualizarNavegacionConfig(
    const NavegacionMenu& nav,
    ConfiguracionJuego& cfg,
    int& opcionConfig,
    ast::SistemaAudio& audio,
    const SonidosJuego& sonidos,
    ast::ReproductorOST& ost) noexcept
{
    if (nav.arriba) {
        opcionConfig = (opcionConfig + 5) % 6;
        reproducirSFX(audio, sonidos.xp, 0.28f, cfg);
    } else if (nav.abajo) {
        opcionConfig = (opcionConfig + 1) % 6;
        reproducirSFX(audio, sonidos.xp, 0.28f, cfg);
    }

    const int delta = nav.der ? 1 : (nav.izq ? -1 : 0);
    if (delta != 0) {
        if (opcionConfig == 0) {
            cfg.volumenMaestro = std::clamp(cfg.volumenMaestro + delta * 0.05f, 0.0f, 1.0f);
            cfg.aplicarAudio(audio, ost);
            reproducirSFX(audio, sonidos.xp, 0.35f, cfg);
        } else if (opcionConfig == 1) {
            cfg.volumenOST = std::clamp(cfg.volumenOST + delta * 0.05f, 0.0f, 1.0f);
            cfg.aplicarAudio(audio, ost);
        } else if (opcionConfig == 2) {
            cfg.volumenSFX = std::clamp(cfg.volumenSFX + delta * 0.05f, 0.0f, 1.0f);
            reproducirSFX(audio, sonidos.disparo, 0.45f, cfg);
        } else if (opcionConfig == 3) {
            cfg.escalaSensibilidad = std::clamp(cfg.escalaSensibilidad + delta * 0.10f, 0.20f, 3.00f);
            reproducirSFX(audio, sonidos.xp, 0.28f, cfg);
        } else if (opcionConfig == 4) {
            cfg.invertirEjeY = !cfg.invertirEjeY;
            reproducirSFX(audio, sonidos.xp, 0.32f, cfg);
        }
    }

    if (nav.confirmar && opcionConfig == 4) {
        cfg.invertirEjeY = !cfg.invertirEjeY;
        reproducirSFX(audio, sonidos.xp, 0.32f, cfg);
    }

    return nav.volver || (nav.confirmar && opcionConfig == 5);
}

}  // namespace

int main() {
    ejecutarAsercionesArranque();

    ast::ConfiguracionMotor configuracion;
    configuracion.titulo = "Asteroids 2.5D";
    ast::Motor motor(configuracion);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana de Raylib.\n";
        return 1;
    }

    ConfiguracionJuego cfgJuego{};

    ast::SistemaAudio audio;
    SonidosJuego sonidos;
    sonidos.cargar(audio);

    ast::ReproductorOST ost;
    ost.cargar(
        resolverRutaAsset("audio/OST/Main Menu Version.wav"),
        resolverRutaAsset("audio/OST/Default_Sector Cero (16-Bit).wav"),
        resolverRutaAsset("audio/OST/BossFight_Cinturon de Asteroides.wav"));
    cfgJuego.aplicarAudio(audio, ost);
    ost.cambiarA(ast::PistaOST::Menu, 0.5f);

    RecursosJuego recursos;
    recursos.cargar();

    ast::SistemaEntidades sim;
    ast::DirectorProgresion progresion;
    progresion.reiniciar(sim);

    ast::MaquinaEstados estados(ast::EstadoJuego::Menu);
    estados.sincronizarCursor(motor);

    ast::Camera camara(
        ast::degToRad(60.0f),
        static_cast<float>(configuracion.anchoFramebuffer) /
            static_cast<float>(configuracion.altoFramebuffer),
        0.1f,
        600.0f);
    camara.setOrientation(0.0f, ast::degToRad(-11.0f));
    camara.followTarget(sim.nave.posicion, 20.5f, ast::Vec3{0.0f, 0.0f, 5.6f}, 0.0f, 0.0f);

    ast::SpriteAnimator ctrlAlien;
    ast::SpriteAnimator ctrlNaveAlien;
    ast::SpriteAnimator ctrlMonstruo;
    ast::SpriteAnimator ctrlAgujero;
    ctrlAlien.play(&recursos.animAlien);
    ctrlNaveAlien.play(&recursos.animNaveAlien);
    ctrlMonstruo.play(&recursos.animMonstruo);
    ctrlAgujero.play(&recursos.animAgujero);

    ast::EstadoEntrada entrada{};
    ast::EstadoTiempo tiempo{};
    NavegacionMenu nav{};

    SubmenuPrincipal submenu = SubmenuPrincipal::Principal;
    int opcionMenu = 0;        // 0: JUGAR, 1: CONFIGURACION, 2: CONTROLES, 3: SALIR
    int opcionConfig = 0;      // 0..5 en Configuracion
    int opcionPausa = 0;       // 0: CONTINUAR, 1: CONFIGURACION, 2: MENU PRINCIPAL
    int focoMejora = 0;        // 0..2: tarjeta 1..3 | 3: boton Shuffle
    bool pausaEnConfig = false;
    bool salirJuego = false;

    bool enPantallaFinSector = false;
    float tiempoFinSector = 0.0f;
    int lineasStatsAnunciadas = 0;

    float tiempoFinPartida = 0.0f;
    int lineasFinPartidaAnunciadas = 0;

    // Cache del framebuffer oscurecido para evitar re-renderizar 3D + alpha-blend en Pausa y SeleccionMejora
    std::vector<ast::Color> fondoCongelado;
    bool fondoCongeladoValido = false;

    float naveYaw = 0.0f;
    float navePitch = 0.0f;

    while (motor.estaActivo() && !salirJuego) {
        motor.procesarFotograma(entrada, tiempo);
        const ast::EntradaExtra extra = ast::leerEntradaExtra();
        const float dt = tiempo.deltaSegundos;
        nav.actualizar(entrada, extra);

        ast::Framebuffer& fb = motor.framebuffer();
        const ast::EstadoJuego estadoPrevio = estados.actual();

        // Actualizar streaming, loop 2:28 -> 0:13 y crossfades de OST en todos los estados
        ost.actualizar(
            dt,
            (estadoPrevio == ast::EstadoJuego::Pausa ||
             estadoPrevio == ast::EstadoJuego::SeleccionMejora) && !enPantallaFinSector);

        // ---------------------------------------------------------------------
        // A. PANTALLA DE FIN DE ESCENARIO (VIAJE POR AGUJERO DE GUSANO)
        // ---------------------------------------------------------------------
        if (enPantallaFinSector) {
            tiempoFinSector += dt;

            // Sonido sutil al ir apareciendo cada una de las 5 lineas de estadisticas
            constexpr std::array<float, 5> kTiemposStats{{0.55f, 1.20f, 1.85f, 2.50f, 3.15f}};
            while (lineasStatsAnunciadas < 5 &&
                   tiempoFinSector >= kTiemposStats[static_cast<std::size_t>(lineasStatsAnunciadas)])
            {
                ++lineasStatsAnunciadas;
                reproducirSFX(audio, sonidos.xp, 0.35f, cfgJuego);
            }

            const bool botonActivo = (tiempoFinSector >= 3.55f);

            if (botonActivo && nav.confirmar) {
                progresion.confirmarSiguienteSector(sim);
                enPantallaFinSector = false;
                tiempoFinSector = 0.0f;
                lineasStatsAnunciadas = 0;
                fondoCongeladoValido = false;
                naveYaw = 0.0f;
                navePitch = 0.0f;
                camara.setOrientation(0.0f, ast::degToRad(-11.0f));
                camara.followTarget(sim.nave.posicion, 20.5f, ast::Vec3{0.0f, 0.0f, 5.6f}, 0.0f, 0.0f);
                estados.sincronizarCursor(motor);
                reproducirSFX(audio, sonidos.portal, 0.65f, cfgJuego);
                // Al pulsar Continuar, inicia la siguiente fase y el OST vuelve a arrancar
                ost.cambiarA(ast::PistaOST::SectorCero, 0.6f);
            } else {
                dibujarPantallaFinSector(fb, recursos, progresion, tiempoFinSector, botonActivo);
                motor.presentar();
                continue;
            }
        }

        // ---------------------------------------------------------------------
        // B. MENU PRINCIPAL (JUGAR, CONFIGURACION, CONTROLES, SALIR)
        // ---------------------------------------------------------------------
        if (estadoPrevio == ast::EstadoJuego::Menu) {
            if (submenu == SubmenuPrincipal::Principal) {
                if (nav.arriba) {
                    opcionMenu = (opcionMenu + 3) % 4;
                    reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
                } else if (nav.abajo) {
                    opcionMenu = (opcionMenu + 1) % 4;
                    reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
                }

                if (nav.confirmar) {
                    if (opcionMenu == 0) {
                        if (estados.cambiarA(ast::EstadoJuego::Jugando)) {
                            estados.sincronizarCursor(motor);
                            progresion.reiniciar(sim, static_cast<std::uint32_t>(tiempo.tiempoAcumulado * 1000.0) + 17u);
                            enPantallaFinSector = false;
                            pausaEnConfig = false;
                            fondoCongeladoValido = false;
                            tiempoFinPartida = 0.0f;
                            lineasFinPartidaAnunciadas = 0;
                            naveYaw = 0.0f;
                            navePitch = 0.0f;
                            camara.setOrientation(0.0f, ast::degToRad(-11.0f));
                            camara.followTarget(sim.nave.posicion, 20.5f, ast::Vec3{0.0f, 0.0f, 5.6f}, 0.0f, 0.0f);
                            reproducirSFX(audio, sonidos.mejora, 0.55f, cfgJuego);
                            ost.cambiarA(ast::PistaOST::SectorCero, 0.8f);
                        }
                    } else if (opcionMenu == 1) {
                        submenu = SubmenuPrincipal::Configuracion;
                        opcionConfig = 0;
                        reproducirSFX(audio, sonidos.xp, 0.35f, cfgJuego);
                    } else if (opcionMenu == 2) {
                        submenu = SubmenuPrincipal::Controles;
                        reproducirSFX(audio, sonidos.xp, 0.35f, cfgJuego);
                    } else if (opcionMenu == 3) {
                        salirJuego = true;
                    }
                }
            } else if (submenu == SubmenuPrincipal::Configuracion) {
                if (actualizarNavegacionConfig(nav, cfgJuego, opcionConfig, audio, sonidos, ost)) {
                    submenu = SubmenuPrincipal::Principal;
                    reproducirSFX(audio, sonidos.xp, 0.32f, cfgJuego);
                }
            } else if (submenu == SubmenuPrincipal::Controles) {
                if (nav.volver || nav.confirmar) {
                    submenu = SubmenuPrincipal::Principal;
                    reproducirSFX(audio, sonidos.xp, 0.32f, cfgJuego);
                }
            }

            if (estados.actual() == ast::EstadoJuego::Menu) {
                dibujarPantallaMenu(
                    fb, recursos, static_cast<float>(tiempo.tiempoAcumulado),
                    submenu, opcionMenu, opcionConfig, cfgJuego);
                motor.presentar();
                continue;
            }
        }

        // ---------------------------------------------------------------------
        // C. TRANSICIONES DE ESTADO (PAUSA, SELECCION DE MEJORA, FIN PARTIDA)
        // ---------------------------------------------------------------------
        if (estadoPrevio == ast::EstadoJuego::Pausa) {
            if (pausaEnConfig) {
                if (actualizarNavegacionConfig(nav, cfgJuego, opcionConfig, audio, sonidos, ost)) {
                    pausaEnConfig = false;
                    reproducirSFX(audio, sonidos.xp, 0.32f, cfgJuego);
                }
            } else {
                if (nav.volver) {
                    if (estados.cambiarA(ast::EstadoJuego::Jugando)) {
                        estados.sincronizarCursor(motor);
                        fondoCongeladoValido = false;
                    }
                } else {
                    if (nav.arriba) {
                        opcionPausa = (opcionPausa + 2) % 3;
                        reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
                    } else if (nav.abajo) {
                        opcionPausa = (opcionPausa + 1) % 3;
                        reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
                    }
                    if (nav.confirmar) {
                        if (opcionPausa == 0) {
                            if (estados.cambiarA(ast::EstadoJuego::Jugando)) {
                                estados.sincronizarCursor(motor);
                                fondoCongeladoValido = false;
                            }
                        } else if (opcionPausa == 1) {
                            pausaEnConfig = true;
                            opcionConfig = 0;
                            reproducirSFX(audio, sonidos.xp, 0.35f, cfgJuego);
                        } else if (opcionPausa == 2) {
                            if (estados.cambiarA(ast::EstadoJuego::Menu)) {
                                estados.sincronizarCursor(motor);
                                fondoCongeladoValido = false;
                                submenu = SubmenuPrincipal::Principal;
                                opcionMenu = 0;
                                ost.cambiarA(ast::PistaOST::Menu, 0.8f);
                            }
                        }
                    }
                }
            }
        } else if (estadoPrevio == ast::EstadoJuego::SeleccionMejora) {
            // Navegacion entre tarjetas (0..2) y boton Shuffle (3)
            if (nav.izq) {
                focoMejora = (focoMejora >= 3) ? 0 : ((focoMejora + 2) % 3);
                reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
            } else if (nav.der) {
                focoMejora = (focoMejora >= 3) ? 2 : ((focoMejora + 1) % 3);
                reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
            } else if (nav.abajo) {
                focoMejora = 3;
                reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
            } else if (nav.arriba && focoMejora == 3) {
                focoMejora = 1;
                reproducirSFX(audio, sonidos.xp, 0.28f, cfgJuego);
            }

            // Confirmacion unificada: Enter, Espacio o Clic Izquierdo (y tecla B directa para Shuffle)
            const bool activarShuffle = nav.teclaB || (nav.confirmar && focoMejora == 3);
            int eleccionTarjeta = entrada.opcionMejora; // 1..3 directo por teclado
            if (eleccionTarjeta == 0 && nav.confirmar && focoMejora >= 0 && focoMejora <= 2) {
                eleccionTarjeta = focoMejora + 1;
            }

            if (activarShuffle) {
                progresion.hacerShuffleTarjetas(sim);
                reproducirSFX(audio, sonidos.portal, 0.45f, cfgJuego);
            } else if (eleccionTarjeta >= 1 && eleccionTarjeta <= 3) {
                if (progresion.aplicarTarjetaMejoraDesacoplada(sim, eleccionTarjeta)) {
                    reproducirSFX(audio, sonidos.mejora, 0.65f, cfgJuego);
                    focoMejora = 0;
                }
                if (!progresion.tieneMejoraPendiente()) {
                    if (estados.cambiarA(ast::EstadoJuego::Jugando)) {
                        estados.sincronizarCursor(motor);
                        fondoCongeladoValido = false;
                    }
                }
            }
        } else if (estadoPrevio == ast::EstadoJuego::Victoria || estadoPrevio == ast::EstadoJuego::Derrota) {
            tiempoFinPartida += dt;
            constexpr std::array<float, 5> kTiemposFin{{0.25f, 0.55f, 0.85f, 1.15f, 1.45f}};
            while (lineasFinPartidaAnunciadas < 5 &&
                   tiempoFinPartida >= kTiemposFin[static_cast<std::size_t>(lineasFinPartidaAnunciadas)])
            {
                ++lineasFinPartidaAnunciadas;
                reproducirSFX(audio, sonidos.xp, 0.35f, cfgJuego);
            }

            if (tiempoFinPartida >= 1.55f && nav.confirmar) {
                if (estados.cambiarA(ast::EstadoJuego::Menu)) {
                    estados.sincronizarCursor(motor);
                    submenu = SubmenuPrincipal::Principal;
                    opcionMenu = 0;
                    ost.cambiarA(ast::PistaOST::Menu, 0.8f);
                }
            }
        } else if (estadoPrevio == ast::EstadoJuego::Jugando) {
            if (entrada.pausaPulsada) {
                if (estados.cambiarA(ast::EstadoJuego::Pausa)) {
                    estados.sincronizarCursor(motor);
                    opcionPausa = 0;
                    pausaEnConfig = false;
                    fondoCongeladoValido = false;
                }
            }
        }

        const ast::EstadoJuego estadoActual = estados.actual();

        // ---------------------------------------------------------------------
        // D. SIMULACION EN ESTADO JUGANDO
        // ---------------------------------------------------------------------
        if (estadoActual == ast::EstadoJuego::Jugando) {
            // 1. Camara libre controlada por raton (con sensibilidad e inversion Y configurables)
            if (entrada.miradaActiva) {
                const float sens = cfgJuego.sensibilidadRad();
                const float signoY = cfgJuego.invertirEjeY ? 1.0f : -1.0f;
                camara.rotate(entrada.deltaMirada.x * sens, entrada.deltaMirada.y * sens * signoY);
            }

            // 2. Orientacion 3D de la nave (yaw/pitch) convergiendo hacia la mirada al maniobrar
            const ast::Vec3 empuje{entrada.mover.x, entrada.mover.y, entrada.vertical};
            const bool estaManiobrando =
                std::fabs(empuje.x) > 0.01f || std::fabs(empuje.y) > 0.01f || std::fabs(empuje.z) > 0.01f;
            const float factorGiro = estaManiobrando ? (dt * 6.5f) : (dt * 2.5f);
            naveYaw = interpolarAngulo(naveYaw, camara.yaw(), factorGiro);
            navePitch = std::clamp(
                ast::lerp(navePitch, camara.pitch(), std::clamp(factorGiro, 0.0f, 1.0f)),
                ast::degToRad(-75.0f),
                ast::degToRad(75.0f));

            // 3. Snapshot previo para estadisticas exactas, explosiones y eventos de audio
            const ast::SnapshotMundo snapAntes = progresion.capturarSnapshotMundo(sim);

            const float vidaAntes = sim.nave.vida;
            const float xpAntes = sim.xpActual;
            const int nivelAntes = sim.nivel;
            const int powerUpsAntes = sim.totalPowerUpsRecogidos;
            const std::size_t explosionesAntes = progresion.explosiones.size();
            const bool agujeroAntes = progresion.agujero.activo;
            const bool jefeAntes = progresion.jefe.activo;

            sim.actualizarNave(empuje, naveYaw, navePitch, dt);

            // Impulso Sprint con Shift hacia la direccion a la que apunta la nave
            if (extra.shiftPulsado && progresion.activarSprint(sim)) {
                reproducirSFX(audio, sonidos.portal, 0.42f, cfgJuego);
            }

            std::size_t proyEnemigosAntes = 0;
            for (const auto& p : sim.proyectiles) {
                if (p.activo && !p.esDeJugador) ++proyEnemigosAntes;
            }

            sim.actualizarMundo(dt);
            progresion.procesarSnapshotPostMundo(snapAntes, sim);
            progresion.actualizar(sim, dt);

            if (progresion.disparoNormalEsteFrame || progresion.disparoTeledirigidoEsteFrame) {
                reproducirSFX(audio, sonidos.disparo, 0.35f, cfgJuego);
            }

            std::size_t proyEnemigosDespues = 0;
            for (const auto& p : sim.proyectiles) {
                if (p.activo && !p.esDeJugador) ++proyEnemigosDespues;
            }

            if (proyEnemigosDespues > proyEnemigosAntes) {
                reproducirSFX(audio, sonidos.disparoEnemigo, 0.32f, cfgJuego);
            }
            if (progresion.explosiones.size() > explosionesAntes) {
                reproducirSFX(audio, sonidos.explosion, 0.55f, cfgJuego);
            }
            if (sim.nave.vida < vidaAntes && sim.nave.estaViva()) {
                reproducirSFX(audio, sonidos.dano, 0.65f, cfgJuego);
            }
            if (progresion.subioNivelEsteFrame || sim.nivel > nivelAntes) {
                reproducirSFX(audio, sonidos.nivel, 0.65f, cfgJuego);
            } else if (sim.xpActual > xpAntes) {
                reproducirSFX(audio, sonidos.xp, 0.40f, cfgJuego);
            }
            if (progresion.recogioBalizaEsteFrame || sim.totalPowerUpsRecogidos > powerUpsAntes) {
                reproducirSFX(audio, sonidos.mejora, 0.55f, cfgJuego);
            }
            if (!agujeroAntes && progresion.agujero.activo) {
                reproducirSFX(audio, sonidos.portal, 0.70f, cfgJuego);
            }

            // Cruce del agujero de gusano (Sector 1 o 2): pantalla de fin de escenario + outro OST hasta silencio
            if (progresion.transicionSectorPendiente) {
                enPantallaFinSector = true;
                tiempoFinSector = 0.0f;
                lineasStatsAnunciadas = 0;
                motor.establecerCursorCapturado(false);
                reproducirSFX(audio, sonidos.portal, 0.75f, cfgJuego);
                ost.activarOutroSectorCero(false, 0.85f);
                dibujarPantallaFinSector(fb, recursos, progresion, 0.0f, false);
                motor.presentar();
                continue;
            }

            // Invocacion y derrota del Jefe Final:
            // Al morir el jefe pasa al cierre final de su OST (2:44 -> fin) y luego inicia Sector Cero en 0:13
            if (!jefeAntes && progresion.jefe.activo) {
                reproducirSFX(audio, sonidos.portal, 0.75f, cfgJuego);
                ost.cambiarA(ast::PistaOST::BossFight, 0.9f);
            } else if (jefeAntes && !progresion.jefe.activo && progresion.jefe.derrotado) {
                reproducirSFX(audio, sonidos.explosion, 0.85f, cfgJuego);
                ost.activarOutroBossYContinuarSectorCero(0.85f);
            }

            // 5. Seguir a la nave con camara libre acoplada (elevada para despejar la mira central)
            camara.followTarget(sim.nave.posicion, 20.5f, ast::Vec3{0.0f, 0.0f, 5.6f}, 11.0f, dt);

            // 6. Actualizar animaciones de spritesheets
            ctrlAlien.update(dt);
            ctrlNaveAlien.update(dt);
            ctrlMonstruo.update(dt);
            ctrlAgujero.update(dt);

            // 7. Evaluar transiciones automaticas de estado
            if (!sim.nave.estaViva()) {
                if (estados.cambiarA(ast::EstadoJuego::Derrota)) {
                    estados.sincronizarCursor(motor);
                    tiempoFinPartida = 0.0f;
                    lineasFinPartidaAnunciadas = 0;
                    reproducirSFX(audio, sonidos.derrota, 0.75f, cfgJuego);
                    ost.detenerSuave(0.9f);
                }
            } else if (progresion.victoriaAlcanzada) {
                if (estados.cambiarA(ast::EstadoJuego::Victoria)) {
                    estados.sincronizarCursor(motor);
                    tiempoFinPartida = 0.0f;
                    lineasFinPartidaAnunciadas = 0;
                    reproducirSFX(audio, sonidos.portal, 0.75f, cfgJuego);
                    reproducirSFX(audio, sonidos.victoria, 0.75f, cfgJuego);
                    // Respetar el outro del Jefe -> Sector Cero (0:13) si esta en curso
                    if (!ost.enOutroBoss() && ost.pistaActual() != ast::PistaOST::SectorCero) {
                        ost.cambiarA(ast::PistaOST::SectorCero, 0.9f, ast::ReproductorOST::kInicioLoopSectorCero);
                    }
                }
            } else if (progresion.tieneMejoraPendiente()) {
                if (estados.cambiarA(ast::EstadoJuego::SeleccionMejora)) {
                    estados.sincronizarCursor(motor);
                    focoMejora = 0;
                    fondoCongeladoValido = false;
                }
            }
        }

        // ---------------------------------------------------------------------
        // E. RENDERIZADO SEGUN ESTADO ACTUAL (OPTIMIZADO SIN RE-RENDER EN OVERLAYS)
        // ---------------------------------------------------------------------
        const ast::EstadoJuego estadoRender = estados.actual();

        if (estadoRender == ast::EstadoJuego::Victoria || estadoRender == ast::EstadoJuego::Derrota) {
            dibujarPantallaFinPartida(
                fb,
                estadoRender == ast::EstadoJuego::Victoria,
                sim,
                progresion,
                recursos,
                tiempoFinPartida,
                tiempoFinPartida >= 1.55f);
            motor.presentar();
            continue;
        }

        if (estadoRender == ast::EstadoJuego::Pausa || estadoRender == ast::EstadoJuego::SeleccionMejora) {
            if (!fondoCongeladoValido) {
                renderizarEscenaJuego(
                    fb, sim, progresion, recursos, camara,
                    ctrlAlien, ctrlNaveAlien, ctrlMonstruo, ctrlAgujero);

                ast::EstadoHUD estadoHud{};
                estadoHud.sectorActual = progresion.sectorActual;
                estadoHud.totalSectores = progresion.config.totalSectores;
                estadoHud.rangoRadar = 95.0f;
                estadoHud.enSeleccionMejora = false;
                estadoHud.tarjetaResaltada = 0;
                ast::RenderizadorHUD::renderizarHUD(fb, sim, camara, estadoHud);
                dibujarHUDProgresion(fb, progresion);

                capturarFondoOscurecido(fb, fondoCongelado);
                fondoCongeladoValido = true;
            }
            fb.color = fondoCongelado;

            if (estadoRender == ast::EstadoJuego::SeleccionMejora) {
                dibujarSelectorMejorasEstilizado(fb, sim, progresion, recursos, focoMejora);
            } else if (pausaEnConfig) {
                dibujarPanelConfiguracion(fb, cfgJuego, opcionConfig);
            } else {
                const int pw = 250;
                const int ph = 148;
                const int px = (fb.width - pw) / 2;
                const int py = (fb.height - ph) / 2;
                ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, px, py, pw, ph, ast::Color{12, 20, 36, 255});
                ast::RenderizadorHUD::dibujarRectanguloBorde(fb, px, py, pw, ph, ast::Color{255, 230, 105, 255});
                dibujarTextoCentrado(fb, py + 14, "PAUSA", ast::Color{255, 235, 115, 255}, 2);

                const std::array<const char*, 3> opsPausa{{"CONTINUAR", "CONFIGURACION", "MENU PRINCIPAL"}};
                for (int i = 0; i < 3; ++i) {
                    const int oy = py + 48 + i * 30;
                    const bool sel = (opcionPausa == i);
                    ast::RenderizadorHUD::dibujarRectanguloRelleno(
                        fb, px + 18, oy, pw - 36, 22,
                        sel ? ast::Color{32, 62, 105, 255} : ast::Color{16, 26, 44, 255});
                    ast::RenderizadorHUD::dibujarRectanguloBorde(
                        fb, px + 18, oy, pw - 36, 22,
                        sel ? ast::Color{255, 230, 100, 255} : ast::Color{55, 95, 140, 255});
                    const ast::Color colTxt = sel ? ast::Color{255, 242, 135, 255} : ast::Color{210, 230, 250, 255};
                    ast::RenderizadorHUD::dibujarTexto(fb, px + 28, oy + 7, sel ? ">" : " ", colTxt, 1);
                    ast::RenderizadorHUD::dibujarTexto(fb, px + 42, oy + 7, opsPausa[static_cast<std::size_t>(i)], colTxt, 1);
                }
            }

            motor.presentar();
            continue;
        }

        // Renderizado normal en Jugando
        renderizarEscenaJuego(
            fb, sim, progresion, recursos, camara,
            ctrlAlien, ctrlNaveAlien, ctrlMonstruo, ctrlAgujero);

        ast::EstadoHUD estadoHud{};
        estadoHud.sectorActual = progresion.sectorActual;
        estadoHud.totalSectores = progresion.config.totalSectores;
        estadoHud.rangoRadar = 95.0f;
        estadoHud.enSeleccionMejora = false;
        estadoHud.tarjetaResaltada = 0;

        ast::RenderizadorHUD::renderizarHUD(fb, sim, camara, estadoHud);
        dibujarHUDProgresion(fb, progresion);

        motor.presentar();
    }

    return 0;
}

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-23 11:39:00 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 00:28:07 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:39:01 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 18:56:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-13 19:16:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 23:35:00 -05:00
