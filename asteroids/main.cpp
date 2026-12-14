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

    std::vector<ast::Vec3> estrellasFondo;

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

void dibujarBarrerasSector(
    ast::Framebuffer& fb,
    const ast::AABB& arena,
    const ast::Camera& camara) noexcept
{
    const ast::Color colorBorde{40, 115, 195, 255};
    const ast::Color colorRejilla{16, 42, 78, 255};

    ast::renderAABBWireframe(fb, arena.min, arena.max, camara, colorBorde);

    // Lineas guia espaciadas sobre el plano inferior y superior para sensacion de volumen
    constexpr int kDivisiones = 4;
    for (int i = 1; i < kDivisiones; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kDivisiones);
        const float x = ast::lerp(arena.min.x, arena.max.x, t);
        const float y = ast::lerp(arena.min.y, arena.max.y, t);
        ast::renderLine3D(fb, {x, arena.min.y, arena.min.z}, {x, arena.max.y, arena.min.z}, camara, colorRejilla);
        ast::renderLine3D(fb, {arena.min.x, y, arena.min.z}, {arena.max.x, y, arena.min.z}, camara, colorRejilla);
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
    dibujarBarrerasSector(fb, sim.limitesArena(), camara);

    const ast::Vec3 dirLuz = ast::normalize(ast::Vec3{0.45f, -0.60f, 0.70f});
    const ast::Frustum frustum = ast::Frustum::fromCamera(camara);

    // 1. Nave del jugador (nave.obj a escala 1:1 con torretas en +-2.50, 2.09, 0.43)
    if (sim.nave.estaViva()) {
        const ast::ShipOrientation orient =
            ast::ShipOrientation::fromYawPitch(sim.nave.yaw, sim.nave.pitch);
        const ast::Mat4 modeloNave = orient.toModelMatrix(sim.nave.posicion, ast::Vec3{1.0f, 1.0f, 1.0f});

        ast::RenderMaterial matNave{};
        matNave.baseColor = (sim.nave.tiempoInvulnerable > 0.0f)
                                ? ast::Color{255, 195, 165, 255}
                                : ast::Color{175, 210, 240, 255};
        matNave.ambient = 0.28f;
        matNave.diffuse = 0.72f;
        ast::renderMesh(fb, recursos.naveMesh, modeloNave, camara, dirLuz, matNave);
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

    // 4. Proyectiles: cilindro laser 3D ancho para el jugador; billboard para enemigos/jefe
    ast::RenderMaterial matLaser{};
    matLaser.ambient = 0.72f;
    matLaser.diffuse = 0.28f;
    for (const auto& p : sim.proyectiles) {
        if (!p.activo) continue;
        if (p.esDeJugador) {
            if (!frustum.isSphereInFrustum(p.posicion, 4.0f)) continue;
            const ast::ShipOrientation orientLaser = ast::ShipOrientation::fromDirection(p.velocidad);
            matLaser.baseColor = ast::Color{90, 255, 185, 255};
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

    // 4b. Proyectiles teledirigidos independientes (cilindro dorado 3D)
    matLaser.baseColor = ast::Color{255, 225, 80, 255};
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

void dibujarPantallaMenu(
    ast::Framebuffer& fb,
    const RecursosJuego& recursos,
    float tiempoAcumulado) noexcept
{
    fb.clear(ast::Color{2, 4, 10, 255}, 1.0f);

    ast::Camera camMenu(
        ast::degToRad(55.0f),
        static_cast<float>(fb.width) / static_cast<float>(fb.height),
        0.1f,
        400.0f);
    camMenu.setPosition(ast::Vec3{0.0f, -18.0f, 5.5f});
    camMenu.lookAtTarget(ast::Vec3{0.0f, 0.0f, 0.0f});

    dibujarEstrellasFondo(fb, recursos.estrellasFondo, camMenu);

    ast::RenderMaterial matNave{};
    matNave.baseColor = ast::Color{170, 210, 245, 255};
    const ast::Mat4 modelo =
        ast::Rz(tiempoAcumulado * 0.65f) * ast::Rx(std::sin(tiempoAcumulado * 0.9f) * 0.15f);
    ast::renderMesh(fb, recursos.naveMesh, modelo, camMenu, ast::normalize(ast::Vec3{0.5f, -0.6f, 0.7f}), matNave);

    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, 0, 0, fb.width, 64, ast::Color{8, 14, 28, 175});
    dibujarTextoCentrado(fb, 18, "ASTEROIDS 2.5D", ast::Color{120, 240, 255, 255}, 3);

    const int yPie = fb.height - 96;
    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, 40, yPie - 8, fb.width - 80, 84, ast::Color{8, 14, 28, 200});
    ast::RenderizadorHUD::dibujarRectanguloBorde(fb, 40, yPie - 8, fb.width - 80, 84, ast::Color{85, 175, 235, 255});
    dibujarTextoCentrado(fb, yPie + 4,  "CLIC DERECHO PARA INICIAR PARTIDA", ast::Color{255, 235, 110, 255}, 2);
    dibujarTextoCentrado(fb, yPie + 28, "WASD / FLECHAS: MOVER   ESPACIO / B: SUBIR / BAJAR", ast::Color{210, 230, 250, 255}, 1);
    dibujarTextoCentrado(fb, yPie + 42, "RATON: CAMARA LIBRE   P / ESC: PAUSA   1 / 2 / 3: MEJORAS", ast::Color{210, 230, 250, 255}, 1);
    dibujarTextoCentrado(fb, yPie + 56, "SOBREVIVE 3 SECTORES, DERROTA AL JEFE Y CRUZA EL AGUJERO", ast::Color{140, 215, 190, 255}, 1);
}

void dibujarOverlayFinPartida(
    ast::Framebuffer& fb,
    bool victoria,
    const ast::SistemaEntidades& sim,
    const ast::DirectorProgresion& progresion) noexcept
{
    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, 0, 0, fb.width, fb.height, ast::Color{6, 10, 20, 195});

    const int boxW = 380;
    const int boxH = 156;
    const int bx = (fb.width - boxW) / 2;
    const int by = (fb.height - boxH) / 2;
    const ast::Color colBorde = victoria ? ast::Color{90, 240, 150, 255} : ast::Color{245, 85, 85, 255};
    ast::RenderizadorHUD::dibujarRectanguloRelleno(fb, bx, by, boxW, boxH, ast::Color{14, 22, 38, 235});
    ast::RenderizadorHUD::dibujarRectanguloBorde(fb, bx, by, boxW, boxH, colBorde);

    dibujarTextoCentrado(fb, by + 18, victoria ? "VICTORIA - ESCAPE COMPLETADO" : "DERROTA - NAVE DESTRUIDA", colBorde, 2);

    char buf[96];
    std::snprintf(buf, sizeof(buf), "SECTOR ALCANZADO: %d / %d", progresion.sectorActual, progresion.config.totalSectores);
    dibujarTextoCentrado(fb, by + 56, buf, ast::Color{230, 240, 255, 255}, 1);

    std::snprintf(buf, sizeof(buf), "NIVEL: %d   PUNTAJE: %06d", sim.nivel, sim.puntaje);
    dibujarTextoCentrado(fb, by + 74, buf, ast::Color{255, 235, 120, 255}, 1);

    const int segs = static_cast<int>(progresion.tiempoTotalPartida);
    std::snprintf(buf, sizeof(buf), "TIEMPO TOTAL: %02d:%02d", segs / 60, segs % 60);
    dibujarTextoCentrado(fb, by + 92, buf, ast::Color{185, 225, 250, 255}, 1);

    dibujarTextoCentrado(fb, by + 124, "CLIC DERECHO PARA VOLVER AL MENU", ast::Color{255, 255, 255, 255}, 1);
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

    ast::SistemaAudio audio;
    SonidosJuego sonidos;
    sonidos.cargar(audio);

    ast::ReproductorOST ost;
    ost.cargar(
        resolverRutaAsset("audio/OST/Main Menu Version.wav"),
        resolverRutaAsset("audio/OST/Default_Sector Cero (16-Bit).wav"),
        resolverRutaAsset("audio/OST/BossFight_Cinturón de Asteroides.wav"));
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

    constexpr float kSensibilidadMouse = 0.0032f;
    float naveYaw = 0.0f;
    float navePitch = 0.0f;

    while (motor.estaActivo()) {
        motor.procesarFotograma(entrada, tiempo);
        const float dt = tiempo.deltaSegundos;

        const ast::EstadoJuego estadoPrevio = estados.actual();

        // Aplicar tarjeta seleccionada y respetar la cola de mejoras por niveles acumulados
        ast::EstadoEntrada entradaEstado = entrada;
        if (estadoPrevio == ast::EstadoJuego::SeleccionMejora &&
            entrada.opcionMejora >= 1 && entrada.opcionMejora <= 3)
        {
            if (progresion.aplicarTarjetaMejoraDesacoplada(sim, entrada.opcionMejora)) {
                audio.reproducir(sonidos.mejora, 0.65f);
            }
            // Si aun quedan mejoras en cola, mantener SeleccionMejora abierto con el siguiente trio
            if (progresion.tieneMejoraPendiente()) {
                entradaEstado.opcionMejora = 0;
            }
        }

        estados.procesarEntrada(entradaEstado, motor);

        // Si acabamos de entrar desde Menu a Jugando, iniciar nueva partida limpia
        if (estadoPrevio == ast::EstadoJuego::Menu && estados.actual() == ast::EstadoJuego::Jugando) {
            progresion.reiniciar(sim, static_cast<std::uint32_t>(tiempo.tiempoAcumulado * 1000.0) + 17u);
            naveYaw = 0.0f;
            navePitch = 0.0f;
            camara.setOrientation(0.0f, ast::degToRad(-11.0f));
            camara.followTarget(sim.nave.posicion, 20.5f, ast::Vec3{0.0f, 0.0f, 5.6f}, 0.0f, 0.0f);
            audio.reproducir(sonidos.mejora, 0.55f);
            ost.cambiarA(ast::PistaOST::SectorCero, 0.8f);
        } else if ((estadoPrevio == ast::EstadoJuego::Victoria || estadoPrevio == ast::EstadoJuego::Derrota) &&
                   estados.actual() == ast::EstadoJuego::Menu)
        {
            ost.cambiarA(ast::PistaOST::Menu, 0.8f);
        }

        ast::Framebuffer& fb = motor.framebuffer();
        const ast::EstadoJuego estadoActual = estados.actual();

        // Actualizar streaming, loop 2:28 -> 0:13 y crossfades de OST en todos los estados
        ost.actualizar(
            dt,
            estadoActual == ast::EstadoJuego::Pausa ||
                estadoActual == ast::EstadoJuego::SeleccionMejora);

        if (estadoActual == ast::EstadoJuego::Menu) {
            dibujarPantallaMenu(fb, recursos, static_cast<float>(tiempo.tiempoAcumulado));
            motor.presentar();
            continue;
        }

        if (estadoActual == ast::EstadoJuego::Jugando) {
            // 1. Camara libre controlada por raton (independiente de la velocidad de la nave)
            if (entrada.miradaActiva) {
                camara.rotate(
                    entrada.deltaMirada.x * kSensibilidadMouse,
                    -entrada.deltaMirada.y * kSensibilidadMouse);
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

            // 3. Guardar posiciones previas para disparar explosiones visuales al morir entidades
            std::vector<ast::Vec3> posAstAntes;
            posAstAntes.reserve(sim.asteroides.size());
            for (const auto& a : sim.asteroides) posAstAntes.push_back(a.posicion);

            std::vector<ast::Vec3> posEneAntes;
            posEneAntes.reserve(sim.enemigos.size());
            for (const auto& e : sim.enemigos) posEneAntes.push_back(e.posicion);

            // 4. Simulacion de nave, mundo y progresion por sectores
            const float vidaAntes = sim.nave.vida;
            const float xpAntes = sim.xpActual;
            const int nivelAntes = sim.nivel;
            const int powerUpsAntes = sim.totalPowerUpsRecogidos;
            const std::size_t explosionesAntes = progresion.explosiones.size();
            const bool agujeroAntes = progresion.agujero.activo;
            const int sectorAntes = progresion.sectorActual;
            const bool jefeAntes = progresion.jefe.activo;

            sim.actualizarNave(empuje, naveYaw, navePitch, dt);

            std::size_t proyEnemigosAntes = 0;
            for (const auto& p : sim.proyectiles) {
                if (p.activo && !p.esDeJugador) ++proyEnemigosAntes;
            }

            sim.actualizarMundo(dt);
            progresion.registrarExplosionesDesdeDiff(
                posAstAntes, sim.asteroides.size(),
                posEneAntes, sim.enemigos.size());
            progresion.actualizar(sim, dt);

            if (progresion.disparoNormalEsteFrame || progresion.disparoTeledirigidoEsteFrame) {
                audio.reproducir(sonidos.disparo, 0.35f);
            }

            std::size_t proyEnemigosDespues = 0;
            for (const auto& p : sim.proyectiles) {
                if (p.activo && !p.esDeJugador) ++proyEnemigosDespues;
            }

            if (proyEnemigosDespues > proyEnemigosAntes) {
                audio.reproducir(sonidos.disparoEnemigo, 0.32f);
            }
            if (progresion.explosiones.size() > explosionesAntes) {
                audio.reproducir(sonidos.explosion, 0.55f);
            }
            if (sim.nave.vida < vidaAntes && sim.nave.estaViva()) {
                audio.reproducir(sonidos.dano, 0.65f);
            }
            if (progresion.subioNivelEsteFrame || sim.nivel > nivelAntes) {
                audio.reproducir(sonidos.nivel, 0.65f);
            } else if (sim.xpActual > xpAntes) {
                audio.reproducir(sonidos.xp, 0.40f);
            }
            if (progresion.recogioBalizaEsteFrame || sim.totalPowerUpsRecogidos > powerUpsAntes) {
                audio.reproducir(sonidos.mejora, 0.55f);
            }
            if (!agujeroAntes && progresion.agujero.activo) {
                audio.reproducir(sonidos.portal, 0.70f);
            }
            // Cruce del agujero de gusano a siguiente sector: transicion suave del OST a 2:28 hasta el final
            if (progresion.sectorActual > sectorAntes) {
                audio.reproducir(sonidos.portal, 0.75f);
                ost.activarOutroSectorCero(true, 0.85f);
            }
            // Invocacion y derrota del Jefe Final
            if (!jefeAntes && progresion.jefe.activo) {
                audio.reproducir(sonidos.portal, 0.75f);
                ost.cambiarA(ast::PistaOST::BossFight, 0.9f);
            } else if (jefeAntes && !progresion.jefe.activo && progresion.jefe.derrotado) {
                audio.reproducir(sonidos.explosion, 0.85f);
                ost.cambiarA(ast::PistaOST::SectorCero, 1.0f);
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
                    audio.reproducir(sonidos.derrota, 0.75f);
                    ost.detenerSuave(0.9f);
                }
            } else if (progresion.victoriaAlcanzada) {
                if (estados.cambiarA(ast::EstadoJuego::Victoria)) {
                    estados.sincronizarCursor(motor);
                    audio.reproducir(sonidos.portal, 0.75f);
                    audio.reproducir(sonidos.victoria, 0.75f);
                    ost.activarOutroSectorCero(false, 0.85f);
                }
            } else if (progresion.tieneMejoraPendiente()) {
                if (estados.cambiarA(ast::EstadoJuego::SeleccionMejora)) {
                    estados.sincronizarCursor(motor);
                }
            }
        }

        // Renderizado de la escena 3D + billboards + HUD (tambien visible detras de Pausa / Mejora)
        renderizarEscenaJuego(
            fb, sim, progresion, recursos, camara,
            ctrlAlien, ctrlNaveAlien, ctrlMonstruo, ctrlAgujero);

        ast::EstadoHUD estadoHud{};
        estadoHud.sectorActual = progresion.sectorActual;
        estadoHud.totalSectores = progresion.config.totalSectores;
        estadoHud.rangoRadar = 95.0f;
        estadoHud.enSeleccionMejora = (estados.actual() == ast::EstadoJuego::SeleccionMejora);
        estadoHud.tarjetaResaltada = entrada.opcionMejora;

        ast::RenderizadorHUD::renderizarHUD(fb, sim, camara, estadoHud);
        dibujarHUDProgresion(fb, progresion);

        if (estados.actual() == ast::EstadoJuego::SeleccionMejora && progresion.mejorasEnCola > 1) {
            char colaBuf[48];
            std::snprintf(colaBuf, sizeof(colaBuf), "MEJORAS PENDIENTES EN COLA: %d", progresion.mejorasEnCola);
            dibujarTextoCentrado(fb, 46, colaBuf, ast::Color{120, 240, 255, 255}, 1);
        }

        if (estados.actual() == ast::EstadoJuego::Pausa) {
            ast::RenderizadorHUD::dibujarRectanguloRelleno(
                fb, 0, 0, fb.width, fb.height, ast::Color{6, 10, 20, 170});
            dibujarTextoCentrado(fb, fb.height / 2 - 14, "PAUSA", ast::Color{255, 235, 115, 255}, 3);
            dibujarTextoCentrado(fb, fb.height / 2 + 20, "PULSA P O ESC PARA CONTINUAR", ast::Color{210, 230, 255, 255}, 1);
        } else if (estados.actual() == ast::EstadoJuego::Victoria) {
            dibujarOverlayFinPartida(fb, true, sim, progresion);
        } else if (estados.actual() == ast::EstadoJuego::Derrota) {
            dibujarOverlayFinPartida(fb, false, sim, progresion);
        }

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
