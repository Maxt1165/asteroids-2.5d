#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "math/camera.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

namespace ast {

// ============================================================================
// FondoEspacial — Entorno celeste 3D procedural por sector (CPU software)
// ============================================================================
// Se renderiza detras de la escena sin escribir en el Z-Buffer:
// - Comunes en los 3 sectores: nebulosas suaves, estrellas parpadeantes en la lejania
//   y agujeros negros con disco de acrecion + horizonte de sucesos.
// - Sector 1: dos planetas grandes cercanos (uno con cinturon de asteroides 3D y
//   otro con dos lunas orbitantes).
// - Sector 2: lado opuesto del planeta con cinturon de asteroides (contraluz e
//   inclinacion invertida) con dos planetas grandes frente al mismo.
// - Sector 3: planeta con cinturon de asteroides a lo lejos y una gran galaxia
//   espiral 3D frente al jugador.
class FondoEspacial {
public:
    void inicializar() {
        // 1. LUTs precalculadas (evitan sin/sqrt por pixel en CPU)
        for (int i = 0; i < 256; ++i) {
            const float s = 0.5f + 0.5f * std::sin(static_cast<float>(i) * (2.0f * kPi / 256.0f));
            sinLUT_[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(std::clamp(s * 255.0f, 0.0f, 255.0f));
            const float u = static_cast<float>(i) / 255.0f;
            sqrtLUT_[static_cast<std::size_t>(i)] = std::sqrt(std::clamp(u, 0.0f, 1.0f));
        }

        std::uint32_t seed = 20261214u;
        const auto rand01 = [&seed]() noexcept -> float {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>((seed >> 8) & 0xFFFFu) / 65535.0f;
        };

        // 2. Estrellas lejanas parpadeantes (~280 en toda la esfera celeste)
        estrellas_.clear();
        estrellas_.reserve(280);
        for (int i = 0; i < 280; ++i) {
            const float theta = rand01() * 2.0f * kPi;
            const float z = rand01() * 2.0f - 1.0f;
            const float rXY = std::sqrt(std::max(0.0f, 1.0f - z * z));

            Estrella e{};
            e.dir = Vec3{rXY * std::cos(theta), rXY * std::sin(theta), z};
            e.brilloBase = 95.0f + rand01() * 145.0f;
            e.fase = rand01() * 256.0f;
            e.velocidadParpadeo = 16.0f + rand01() * 44.0f;
            e.destacada = (rand01() > 0.87f);

            const float tCol = rand01();
            if (tCol < 0.35f) {
                e.tinte = Color{205, 225, 255, 255}; // Azul-blanco
            } else if (tCol < 0.70f) {
                e.tinte = Color{250, 250, 255, 255}; // Blanco puro
            } else if (tCol < 0.88f) {
                e.tinte = Color{255, 232, 185, 255}; // Dorado suave
            } else {
                e.tinte = Color{255, 190, 155, 255}; // Naranja lejano
            }
            estrellas_.push_back(e);
        }

        // 3. Cinturon de asteroides del planeta anillado (~210 rocas orbitales 3D)
        rocasCinturon_.clear();
        rocasCinturon_.reserve(210);
        for (int i = 0; i < 210; ++i) {
            RocaAnillo r{};
            r.anguloBase = rand01() * 2.0f * kPi;
            // Dos bandas densas con una breve brecha tipo Cassini
            const float banda = rand01();
            if (banda < 0.48f) {
                r.radioRel = 1.38f + rand01() * 0.40f;
            } else {
                r.radioRel = 1.88f + rand01() * 0.50f;
            }
            r.offsetVertical = (rand01() * 2.0f - 1.0f) * 0.085f;
            r.velocidadAngular = 0.035f + (1.0f / r.radioRel) * 0.045f;
            r.tamanoPxBase = (rand01() > 0.72f) ? 3 : ((rand01() > 0.35f) ? 2 : 1);

            const float tono = rand01();
            if (tono < 0.50f) {
                r.color = Color{198, 174, 146, 255}; // Roca calida
            } else if (tono < 0.82f) {
                r.color = Color{162, 148, 136, 255}; // Roca gris-ocre
            } else {
                r.color = Color{215, 204, 190, 255}; // Hielo/polvo brillante
            }
            rocasCinturon_.push_back(r);
        }

        // 4. Galaxia espiral 3D para el Sector 3 (~360 estrellas y cumulos en 4 brazos)
        nodosGalaxia_.clear();
        nodosGalaxia_.reserve(360);
        for (int i = 0; i < 360; ++i) {
            NodoGalaxia g{};
            const int brazo = i % 4;
            const float u = std::pow(rand01(), 0.72f); // Mayor densidad hacia el nucleo
            const float radio = 0.04f + u * 0.96f;
            const float angBase = static_cast<float>(brazo) * (kPi * 0.5f);
            const float espiral = radio * 3.85f;
            const float dispersion = (rand01() * 2.0f - 1.0f) * (0.16f + radio * 0.38f);
            const float ang = angBase + espiral + dispersion;

            g.xLocal = std::cos(ang) * radio;
            g.yLocal = std::sin(ang) * radio;
            g.zLocal = (rand01() * 2.0f - 1.0f) * (0.06f * (1.0f - radio * 0.65f));
            g.tamano = (radio < 0.22f || rand01() > 0.82f) ? 2 : 1;

            if (radio < 0.22f) {
                g.color = Color{255, 240, 200, 255}; // Bulbo dorado brillante
            } else if (radio < 0.55f) {
                g.color = (i % 3 == 0) ? Color{220, 175, 255, 255} : Color{160, 205, 255, 255};
            } else {
                g.color = (i % 4 == 0) ? Color{245, 135, 210, 255} : Color{110, 170, 245, 255};
            }
            nodosGalaxia_.push_back(g);
        }

        inicializado_ = true;
    }

    // Dibuja solo el cielo profundo base (nebulosas suaves + estrellas parpadeantes),
    // util para el Menu Principal y la Pantalla Final con espacio normal.
    void renderizarEspacioBase(
        Framebuffer& fb,
        const Camera& cam,
        float tiempo,
        int estiloSector = 1) const noexcept
    {
        if (!inicializado_) return;
        const ProyeccionCam proj = prepararProyeccion(fb, cam);
        dibujarNebulosasSector(fb, proj, estiloSector);
        dibujarEstrellasParpadeantes(fb, proj, tiempo);
    }

    // Dibuja el fondo espacial completo correspondiente al sector activo (1, 2 o 3).
    void renderizarSector(
        Framebuffer& fb,
        const Camera& cam,
        int sector,
        float tiempo) const noexcept
    {
        if (!inicializado_) return;
        const int sec = std::clamp(sector, 1, 3);
        const ProyeccionCam proj = prepararProyeccion(fb, cam);

        // 1. Nebulosas suaves de fondo (en los 3 escenarios)
        dibujarNebulosasSector(fb, proj, sec);

        // 2. Estrellas parpadeantes en la lejania (en los 3 escenarios)
        dibujarEstrellasParpadeantes(fb, proj, tiempo);

        // 3. Agujeros negros (1 o 2 en cada escenario, con disco de acrecion)
        dibujarAgujerosNegrosSector(fb, proj, sec, tiempo);

        // 4. Cuerpos celestes protagonistas segun la narrativa del sector
        if (sec == 1) {
            renderizarSector1(fb, cam, proj, tiempo);
        } else if (sec == 2) {
            renderizarSector2(fb, cam, proj, tiempo);
        } else {
            renderizarSector3(fb, cam, proj, tiempo);
        }
    }

private:
    struct Estrella {
        Vec3 dir{};
        Color tinte{255, 255, 255, 255};
        float brilloBase{180.0f};
        float fase{0.0f};
        float velocidadParpadeo{25.0f};
        bool destacada{false};
    };

    struct RocaAnillo {
        float anguloBase{0.0f};
        float radioRel{1.6f};
        float offsetVertical{0.0f};
        float velocidadAngular{0.05f};
        int tamanoPxBase{2};
        Color color{185, 165, 140, 255};
    };

    struct NodoGalaxia {
        float xLocal{0.0f};
        float yLocal{0.0f};
        float zLocal{0.0f};
        int tamano{1};
        Color color{180, 210, 255, 255};
    };

    struct ProyeccionCam {
        Vec3 pos{};
        Vec3 forward{};
        Vec3 right{};
        Vec3 up{};
        float halfW{320.0f};
        float halfH{180.0f};
        float focalY{311.77f};
        int width{640};
        int height{360};
    };

    struct PuntoProyectado {
        float sx{0.0f};
        float sy{0.0f};
        float depth{0.0f};
        float invZ{0.0f};
        bool visible{false};
    };

    struct ConfigPlaneta {
        Vec3 posRelativa{};          // Posicion relativa al centro del cielo
        float radio{45.0f};
        Color colorPrincipal{190, 145, 95, 255};
        Color colorBanda{145, 98, 62, 255};
        Color colorAtmosfera{255, 195, 130, 255};
        Vec3 dirLuz{0.55f, -0.50f, 0.65f};
        float frecuenciaBandas{5.5f};
        float faseBandas{0.0f};
        float intensidadAtm{0.55f};
        bool conSombraAnillo{false};
    };

    bool inicializado_{false};
    std::array<std::uint8_t, 256> sinLUT_{};
    std::array<float, 256> sqrtLUT_{};
    std::vector<Estrella> estrellas_;
    std::vector<RocaAnillo> rocasCinturon_;
    std::vector<NodoGalaxia> nodosGalaxia_;

    [[nodiscard]] static ProyeccionCam prepararProyeccion(const Framebuffer& fb, const Camera& cam) noexcept {
        ProyeccionCam p{};
        p.pos = cam.position();
        p.forward = cam.forward();
        p.right = cam.right();
        p.up = cam.up();
        p.width = fb.width;
        p.height = fb.height;
        p.halfW = static_cast<float>(fb.width) * 0.5f;
        p.halfH = static_cast<float>(fb.height) * 0.5f;
        const float tanHalf = std::tan(cam.fov() * 0.5f);
        p.focalY = (tanHalf > 1e-4f) ? (p.halfH / tanHalf) : p.halfH;
        return p;
    }

    [[nodiscard]] static PuntoProyectado proyectarRelativo(
        const ProyeccionCam& p,
        const Vec3& rel) noexcept
    {
        PuntoProyectado out{};
        const float z = dot(rel, p.forward);
        if (z <= 1.0f) {
            return out;
        }
        const float invZ = p.focalY / z;
        out.sx = p.halfW + dot(rel, p.right) * invZ;
        out.sy = p.halfH - dot(rel, p.up) * invZ;
        out.depth = z;
        out.invZ = invZ;
        out.visible = true;
        return out;
    }

    static inline void sumarPixelAditivo(
        Framebuffer& fb,
        int x,
        int y,
        int addR,
        int addG,
        int addB) noexcept
    {
        if (x < 0 || x >= fb.width || y < 0 || y >= fb.height) return;
        Color& dst = fb.color[static_cast<std::size_t>(y) * static_cast<std::size_t>(fb.width) +
                              static_cast<std::size_t>(x)];
        dst.r = static_cast<std::uint8_t>(std::min(255, static_cast<int>(dst.r) + addR));
        dst.g = static_cast<std::uint8_t>(std::min(255, static_cast<int>(dst.g) + addG));
        dst.b = static_cast<std::uint8_t>(std::min(255, static_cast<int>(dst.b) + addB));
    }

    static inline void mezclarPixelAlpha(
        Framebuffer& fb,
        int x,
        int y,
        Color col,
        std::uint32_t alpha255) noexcept
    {
        if (x < 0 || x >= fb.width || y < 0 || y >= fb.height || alpha255 == 0u) return;
        Color& dst = fb.color[static_cast<std::size_t>(y) * static_cast<std::size_t>(fb.width) +
                              static_cast<std::size_t>(x)];
        if (alpha255 >= 255u) {
            dst = col;
            return;
        }
        const std::uint32_t inv = 255u - alpha255;
        dst.r = static_cast<std::uint8_t>((col.r * alpha255 + dst.r * inv) >> 8);
        dst.g = static_cast<std::uint8_t>((col.g * alpha255 + dst.g * inv) >> 8);
        dst.b = static_cast<std::uint8_t>((col.b * alpha255 + dst.b * inv) >> 8);
    }

    // Dibuja un lobulo suave de nebulosa aditiva en bloques (4x4 o 8x8 si es muy grande) para maximo rendimiento CPU.
    static void dibujarLobuloNebulosa(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        const Vec3& dirNorm,
        float radioAngular,
        Color color,
        float intensidad) noexcept
    {
        const PuntoProyectado pt = proyectarRelativo(proj, dirNorm * 300.0f);
        if (!pt.visible) return;
        const float rPxF = radioAngular * 300.0f * pt.invZ;
        const int rPx = std::clamp(static_cast<int>(rPxF), 12, 240);
        const int cx = static_cast<int>(pt.sx);
        const int cy = static_cast<int>(pt.sy);

        const int step = (rPx > 64) ? 8 : 4;
        const int mask = ~(step - 1);
        const int halfStep = step >> 1;

        const int x0 = std::max(0, (cx - rPx) & mask);
        const int y0 = std::max(0, (cy - rPx) & mask);
        const int x1 = std::min(fb.width - 1, cx + rPx);
        const int y1 = std::min(fb.height - 1, cy + rPx);
        if (x0 > x1 || y0 > y1) return;

        const float invRSq = 1.0f / static_cast<float>(rPx * rPx);
        const float baseR = static_cast<float>(color.r) * intensidad;
        const float baseG = static_cast<float>(color.g) * intensidad;
        const float baseB = static_cast<float>(color.b) * intensidad;

        for (int py = y0; py <= y1; py += step) {
            const float dy = static_cast<float>(py + halfStep - cy);
            const float dySq = dy * dy;
            const int pyMax = std::min(py + step, fb.height);
            for (int px = x0; px <= x1; px += step) {
                const float dx = static_cast<float>(px + halfStep - cx);
                const float normSq = (dx * dx + dySq) * invRSq;
                if (normSq >= 1.0f) continue;

                const float f = 1.0f - normSq;
                const float falloff = f * f;
                const int addR = static_cast<int>(baseR * falloff);
                const int addG = static_cast<int>(baseG * falloff);
                const int addB = static_cast<int>(baseB * falloff);
                if ((addR | addG | addB) == 0) continue;

                const int pxMax = std::min(px + step, fb.width);
                for (int y = py; y < pyMax; ++y) {
                    Color* fila = fb.color.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(fb.width);
                    for (int x = px; x < pxMax; ++x) {
                        const int nr = static_cast<int>(fila[x].r) + addR;
                        const int ng = static_cast<int>(fila[x].g) + addG;
                        const int nb = static_cast<int>(fila[x].b) + addB;
                        fila[x].r = static_cast<std::uint8_t>(nr > 255 ? 255 : nr);
                        fila[x].g = static_cast<std::uint8_t>(ng > 255 ? 255 : ng);
                        fila[x].b = static_cast<std::uint8_t>(nb > 255 ? 255 : nb);
                    }
                }
            }
        }
    }

    static void dibujarNebulosasSector(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        int sector) noexcept
    {
        struct LobuloDef {
            Vec3 dir;
            float radioAng;
            Color color;
            float intensidad;
        };

        if (sector == 1) {
            // Nebulosas azul-cian, violeta y un toque calido en la lejania
            const std::array<LobuloDef, 7> nubes{{
                {normalize(Vec3{ 0.15f,  0.92f,  0.34f}), 0.44f, Color{ 45,  95, 185, 255}, 0.24f},
                {normalize(Vec3{-0.18f,  0.86f,  0.42f}), 0.34f, Color{125,  60, 175, 255}, 0.20f},
                {normalize(Vec3{-0.85f,  0.15f,  0.48f}), 0.48f, Color{ 38, 125, 165, 255}, 0.22f},
                {normalize(Vec3{ 0.78f, -0.35f, -0.32f}), 0.46f, Color{155,  62, 128, 255}, 0.22f},
                {normalize(Vec3{-0.25f, -0.90f,  0.22f}), 0.50f, Color{ 50,  70, 165, 255}, 0.22f},
                {normalize(Vec3{-0.10f, -0.82f, -0.25f}), 0.36f, Color{165,  88,  72, 255}, 0.16f},
                {normalize(Vec3{ 0.22f,  0.10f,  0.96f}), 0.45f, Color{ 62,  82, 160, 255}, 0.18f},
            }};
            for (const auto& n : nubes) {
                dibujarLobuloNebulosa(fb, proj, n.dir, n.radioAng, n.color, n.intensidad);
            }
        } else if (sector == 2) {
            // Nebulosas mas densas magenta, ambar y cian profundo del otro lado del planeta
            const std::array<LobuloDef, 7> nubes{{
                {normalize(Vec3{ 0.12f,  0.94f,  0.24f}), 0.48f, Color{165,  65, 125, 255}, 0.25f},
                {normalize(Vec3{ 0.42f,  0.80f, -0.18f}), 0.38f, Color{195, 105,  58, 255}, 0.20f},
                {normalize(Vec3{-0.55f,  0.65f,  0.42f}), 0.45f, Color{ 55, 110, 190, 255}, 0.24f},
                {normalize(Vec3{-0.82f, -0.42f, -0.15f}), 0.46f, Color{120,  58, 175, 255}, 0.22f},
                {normalize(Vec3{ 0.65f, -0.68f,  0.26f}), 0.44f, Color{ 42, 135, 155, 255}, 0.20f},
                {normalize(Vec3{-0.15f, -0.88f,  0.38f}), 0.42f, Color{150,  72, 115, 255}, 0.20f},
                {normalize(Vec3{ 0.05f,  0.15f, -0.96f}), 0.46f, Color{ 58,  72, 150, 255}, 0.18f},
            }};
            for (const auto& n : nubes) {
                dibujarLobuloNebulosa(fb, proj, n.dir, n.radioAng, n.color, n.intensidad);
            }
        } else {
            // Sector 3: espacio profundo con nebulosas violeta, azul celeste y rosado galactico
            const std::array<LobuloDef, 7> nubes{{
                {normalize(Vec3{-0.35f,  0.84f,  0.35f}), 0.48f, Color{ 88,  55, 185, 255}, 0.24f},
                {normalize(Vec3{ 0.68f,  0.62f, -0.25f}), 0.44f, Color{ 42, 120, 195, 255}, 0.23f},
                {normalize(Vec3{ 0.86f, -0.25f,  0.32f}), 0.46f, Color{168,  65, 148, 255}, 0.22f},
                {normalize(Vec3{-0.75f, -0.50f,  0.28f}), 0.44f, Color{ 55,  88, 168, 255}, 0.20f},
                {normalize(Vec3{ 0.12f, -0.92f, -0.24f}), 0.48f, Color{135,  62, 165, 255}, 0.20f},
                {normalize(Vec3{-0.18f,  0.12f,  0.96f}), 0.42f, Color{ 48, 115, 175, 255}, 0.18f},
                {normalize(Vec3{ 0.20f, -0.15f, -0.94f}), 0.44f, Color{120,  55, 145, 255}, 0.18f},
            }};
            for (const auto& n : nubes) {
                dibujarLobuloNebulosa(fb, proj, n.dir, n.radioAng, n.color, n.intensidad);
            }
        }
    }

    void dibujarEstrellasParpadeantes(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        float tiempo) const noexcept
    {
        for (const auto& e : estrellas_) {
            const PuntoProyectado pt = proyectarRelativo(proj, e.dir * 340.0f);
            if (!pt.visible) continue;
            const int px = static_cast<int>(pt.sx);
            const int py = static_cast<int>(pt.sy);
            if (px < 0 || px >= fb.width || py < 0 || py >= fb.height) continue;

            const int idxSin = static_cast<int>(e.fase + tiempo * e.velocidadParpadeo) & 255;
            const float osc = static_cast<float>(sinLUT_[static_cast<std::size_t>(idxSin)]) / 255.0f;
            const float factor = (0.42f + 0.58f * osc) * (e.brilloBase / 255.0f);

            const int r = static_cast<int>(e.tinte.r * factor);
            const int g = static_cast<int>(e.tinte.g * factor);
            const int b = static_cast<int>(e.tinte.b * factor);
            sumarPixelAditivo(fb, px, py, r, g, b);

            // Destello en cruz sutil en las estrellas mas brillantes durante su pico de parpadeo
            if (e.destacada && osc > 0.62f) {
                const int br = r >> 1;
                const int bg = g >> 1;
                const int bb = b >> 1;
                sumarPixelAditivo(fb, px - 1, py, br, bg, bb);
                sumarPixelAditivo(fb, px + 1, py, br, bg, bb);
                sumarPixelAditivo(fb, px, py - 1, br, bg, bb);
                sumarPixelAditivo(fb, px, py + 1, br, bg, bb);
            }
        }
    }

    // Dibuja un agujero negro en la esfera celeste:
    // halo de lente gravitacional + disco de acrecion inclinado + horizonte de sucesos negro + anillo de fotones.
    void dibujarAgujeroNegro(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        const Vec3& dirNorm,
        float radioCoreAng,
        float inclinacionDiscoRad,
        float tiempo) const noexcept
    {
        const PuntoProyectado pt = proyectarRelativo(proj, dirNorm * 320.0f);
        if (!pt.visible) return;
        const int cx = static_cast<int>(pt.sx);
        const int cy = static_cast<int>(pt.sy);
        const int rCore = std::clamp(static_cast<int>(radioCoreAng * 320.0f * pt.invZ), 6, 28);
        if (cx + rCore * 4 < 0 || cx - rCore * 4 >= fb.width ||
            cy + rCore * 4 < 0 || cy - rCore * 4 >= fb.height)
        {
            return;
        }

        // 1. Halo gravitacional tenue detras del agujero negro
        dibujarLobuloNebulosa(fb, proj, dirNorm, radioCoreAng * 3.4f, Color{185, 115, 255, 255}, 0.22f);

        const float cosInc = std::cos(inclinacionDiscoRad);
        const float sinInc = std::sin(inclinacionDiscoRad);

        // 2. Disco de acrecion (mitad trasera + arco lente superior/inferior)
        const auto dibujarBandaDisco = [&](bool frente) noexcept {
            const int pasos = 56;
            const int rDiskMin = rCore + 2;
            const int rDiskMax = static_cast<int>(rCore * 2.85f);
            for (int i = 0; i < pasos; ++i) {
                const float ang = (static_cast<float>(i) / static_cast<float>(pasos)) * 2.0f * kPi + tiempo * 0.45f;
                const float sa = std::sin(ang);
                if (frente ? (sa < 0.0f) : (sa >= 0.0f)) continue;
                const float ca = std::cos(ang);

                for (int rad = rDiskMin; rad <= rDiskMax; rad += 2) {
                    const float t = static_cast<float>(rad - rDiskMin) / static_cast<float>(std::max(1, rDiskMax - rDiskMin));
                    const float lx = ca * static_cast<float>(rad);
                    const float ly = sa * static_cast<float>(rad) * 0.30f;
                    const int px = cx + static_cast<int>(lx * cosInc - ly * sinInc);
                    const int py = cy + static_cast<int>(lx * sinInc + ly * cosInc);

                    // Brillo Doppler (un lado del disco ligeramente mas brillante) + gradiente blanco->naranja->violeta
                    const float doppler = 0.78f + 0.28f * ca;
                    const float intensidad = (1.0f - t * 0.72f) * doppler;
                    const Color col{
                        static_cast<std::uint8_t>(std::clamp((255.0f - t * 65.0f) * intensidad, 0.0f, 255.0f)),
                        static_cast<std::uint8_t>(std::clamp((215.0f - t * 145.0f) * intensidad, 0.0f, 255.0f)),
                        static_cast<std::uint8_t>(std::clamp((145.0f - t * 85.0f + t * t * 90.0f) * intensidad, 0.0f, 255.0f)),
                        255
                    };
                    const std::uint32_t alpha = static_cast<std::uint32_t>(std::clamp((1.0f - t * 0.55f) * 215.0f, 40.0f, 235.0f));
                    mezclarPixelAlpha(fb, px, py, col, alpha);
                    mezclarPixelAlpha(fb, px + 1, py, col, alpha);
                }
            }
        };

        dibujarBandaDisco(false);

        // 3. Horizonte de sucesos negro puro + anillo de fotones fino alrededor
        const int rHalo = rCore + 3;
        const int rCoreSq = rCore * rCore;
        const int rHaloSq = rHalo * rHalo;
        const int x0 = std::max(0, cx - rHalo);
        const int x1 = std::min(fb.width - 1, cx + rHalo);
        const int y0 = std::max(0, cy - rHalo);
        const int y1 = std::min(fb.height - 1, cy + rHalo);

        for (int py = y0; py <= y1; ++py) {
            const int dy = py - cy;
            const int dySq = dy * dy;
            for (int px = x0; px <= x1; ++px) {
                const int dx = px - cx;
                const int dSq = dx * dx + dySq;
                if (dSq <= rCoreSq) {
                    fb.color[static_cast<std::size_t>(py) * static_cast<std::size_t>(fb.width) +
                             static_cast<std::size_t>(px)] = Color{1, 1, 3, 255};
                } else if (dSq <= rHaloSq) {
                    const float t = static_cast<float>(dSq - rCoreSq) / static_cast<float>(std::max(1, rHaloSq - rCoreSq));
                    const float b = 1.0f - t;
                    sumarPixelAditivo(
                        fb, px, py,
                        static_cast<int>(235.0f * b),
                        static_cast<int>(165.0f * b),
                        static_cast<int>(95.0f * b));
                }
            }
        }

        // 4. Mitad frontal del disco pasando por delante de la sombra del agujero negro
        dibujarBandaDisco(true);
    }

    void dibujarAgujerosNegrosSector(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        int sector,
        float tiempo) const noexcept
    {
        if (sector == 1) {
            dibujarAgujeroNegro(fb, proj, normalize(Vec3{-0.08f,  0.88f,  0.46f}), 0.036f, -0.32f, tiempo);
            dibujarAgujeroNegro(fb, proj, normalize(Vec3{ 0.30f, -0.88f, -0.34f}), 0.032f,  0.45f, tiempo);
        } else if (sector == 2) {
            dibujarAgujeroNegro(fb, proj, normalize(Vec3{-0.10f,  0.86f, -0.48f}), 0.038f,  0.28f, tiempo);
            dibujarAgujeroNegro(fb, proj, normalize(Vec3{ 0.72f, -0.58f,  0.38f}), 0.034f, -0.40f, tiempo);
        } else {
            dibujarAgujeroNegro(fb, proj, normalize(Vec3{-0.52f,  0.76f,  0.38f}), 0.042f, -0.25f, tiempo);
            dibujarAgujeroNegro(fb, proj, normalize(Vec3{ 0.58f, -0.74f,  0.32f}), 0.035f,  0.52f, tiempo);
        }
    }

    // Dibuja un planeta esferico sombreado (Lambert + bandas atmosfericas + limbo Fresnel)
    // sin std::sqrt por pixel (usa sqrtLUT_ y sinLUT_).
    void dibujarPlanetaEsferico(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        const ConfigPlaneta& cfg,
        float tiempo) const noexcept
    {
        const PuntoProyectado pt = proyectarRelativo(proj, cfg.posRelativa);
        if (!pt.visible) return;

        const float rPxF = cfg.radio * pt.invZ;
        if (rPxF < 1.5f) return;
        const int rPx = std::clamp(static_cast<int>(rPxF), 2, 240);
        const int cx = static_cast<int>(pt.sx);
        const int cy = static_cast<int>(pt.sy);

        // Frustum culling 2D rapido
        const int rAtm = rPx + std::max(3, rPx / 8);
        if (cx + rAtm < 0 || cx - rAtm >= fb.width || cy + rAtm < 0 || cy - rAtm >= fb.height) {
            return;
        }

        // Direccion de la luz en espacio de camara para iluminar la esfera de manera coherente al rotar 360°
        const Vec3 luzMundo = normalize(cfg.dirLuz);
        const float lx = dot(luzMundo, proj.right);
        const float ly = -dot(luzMundo, proj.up);       // +sy va hacia abajo en pantalla
        const float lz = -dot(luzMundo, proj.forward);  // +nz sale de la esfera hacia la camara

        const int x0 = std::max(0, cx - rAtm);
        const int x1 = std::min(fb.width - 1, cx + rAtm);
        const int y0 = std::max(0, cy - rAtm);
        const int y1 = std::min(fb.height - 1, cy + rAtm);

        const float invR = 1.0f / static_cast<float>(rPx);
        const int rSq = rPx * rPx;
        const int rAtmSq = rAtm * rAtm;
        const float invRSq255 = 255.0f / static_cast<float>(std::max(1, rSq));
        const float invAtmSpan = 1.0f / static_cast<float>(std::max(1, rAtmSq - rSq));
        const int faseTiempo = static_cast<int>(tiempo * 3.5f + cfg.faseBandas);
        const int step = (rPx > 24) ? 2 : 1;

        for (int py = y0; py <= y1; py += step) {
            const int dy = py - cy;
            const int dySq = dy * dy;
            const float ny = static_cast<float>(dy) * invR;
            const int pyMax = std::min(py + step, fb.height);

            for (int px = x0; px <= x1; px += step) {
                const int dx = px - cx;
                const int dSq = dx * dx + dySq;
                if (dSq > rAtmSq) continue;

                const int pxMax = std::min(px + step, fb.width);

                // Halo atmosferico fino alrededor del borde del planeta (en el lado iluminado)
                if (dSq > rSq) {
                    const float tOut = 1.0f - static_cast<float>(dSq - rSq) * invAtmSpan;
                    const float nxE = static_cast<float>(dx) * invR;
                    const float ladoLuz = std::clamp(0.30f + 0.70f * (nxE * lx + ny * ly + 0.35f), 0.08f, 1.0f);
                    const float glow = tOut * tOut * cfg.intensidadAtm * ladoLuz;
                    const int gR = static_cast<int>(cfg.colorAtmosfera.r * glow);
                    const int gG = static_cast<int>(cfg.colorAtmosfera.g * glow);
                    const int gB = static_cast<int>(cfg.colorAtmosfera.b * glow);
                    for (int y = py; y < pyMax; ++y) {
                        Color* fila = fb.color.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(fb.width);
                        for (int x = px; x < pxMax; ++x) {
                            const int nr = static_cast<int>(fila[x].r) + gR;
                            const int ng = static_cast<int>(fila[x].g) + gG;
                            const int nb = static_cast<int>(fila[x].b) + gB;
                            fila[x].r = static_cast<std::uint8_t>(nr > 255 ? 255 : nr);
                            fila[x].g = static_cast<std::uint8_t>(ng > 255 ? 255 : ng);
                            fila[x].b = static_cast<std::uint8_t>(nb > 255 ? 255 : nb);
                        }
                    }
                    continue;
                }

                const float nx = static_cast<float>(dx) * invR;
                int idxNz = 255 - static_cast<int>(static_cast<float>(dSq) * invRSq255);
                if (idxNz < 0) idxNz = 0;
                else if (idxNz > 255) idxNz = 255;
                const float nz = sqrtLUT_[static_cast<std::size_t>(idxNz)];

                // Sombreado esferico Lambert + luz ambiental espacial muy sutil en el lado nocturno
                const float ndotl = nx * lx + ny * ly + nz * lz;
                float iluminacion = 0.07f + 0.93f * (ndotl > 0.0f ? ndotl : 0.0f);

                // Bandas atmosfericas / relieve suave por latitud
                const int idxBanda =
                    (static_cast<int>((ny * cfg.frecuenciaBandas + nx * 0.85f) * 32.0f) + faseTiempo) & 255;
                const float mixBanda = static_cast<float>(sinLUT_[static_cast<std::size_t>(idxBanda)]) * (1.0f / 255.0f);

                // Sombra sutil del anillo proyectada cerca del ecuador del planeta anillado
                if (cfg.conSombraAnillo && ndotl > 0.0f) {
                    const float bandaSombra = std::fabs(ny + nx * 0.26f - 0.10f);
                    if (bandaSombra < 0.08f) {
                        iluminacion *= (0.58f + 0.42f * (bandaSombra * 12.5f));
                    }
                }

                // Efecto Fresnel en el borde (atmosfera brillante en contraluz o borde iluminado)
                const float oneMinusNz = 1.0f - nz;
                const float fresnelLuz = (ndotl + 0.25f) > 0.0f ? (ndotl + 0.25f) : 0.0f;
                const float fresnel = oneMinusNz * oneMinusNz * cfg.intensidadAtm *
                                      std::clamp(0.22f + 0.78f * fresnelLuz, 0.12f, 1.0f);

                const float baseR = cfg.colorPrincipal.r + (cfg.colorBanda.r - cfg.colorPrincipal.r) * mixBanda;
                const float baseG = cfg.colorPrincipal.g + (cfg.colorBanda.g - cfg.colorPrincipal.g) * mixBanda;
                const float baseB = cfg.colorPrincipal.b + (cfg.colorBanda.b - cfg.colorPrincipal.b) * mixBanda;

                int outR = static_cast<int>(baseR * iluminacion + cfg.colorAtmosfera.r * fresnel);
                int outG = static_cast<int>(baseG * iluminacion + cfg.colorAtmosfera.g * fresnel);
                int outB = static_cast<int>(baseB * iluminacion + cfg.colorAtmosfera.b * fresnel);
                if (outR > 255) outR = 255; else if (outR < 0) outR = 0;
                if (outG > 255) outG = 255; else if (outG < 0) outG = 0;
                if (outB > 255) outB = 255; else if (outB < 0) outB = 0;

                const Color colFinal{
                    static_cast<std::uint8_t>(outR),
                    static_cast<std::uint8_t>(outG),
                    static_cast<std::uint8_t>(outB),
                    255
                };
                for (int y = py; y < pyMax; ++y) {
                    Color* fila = fb.color.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(fb.width);
                    for (int x = px; x < pxMax; ++x) {
                        fila[x] = colFinal;
                    }
                }
            }
        }
    }

    // Dibuja un planeta con cinturon de asteroides 3D en 3 pasos para oclusion perfecta:
    // 1) mitad trasera del cinturon, 2) planeta esferico, 3) mitad delantera del cinturon.
    void dibujarPlanetaConCinturon(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        const ConfigPlaneta& planeta,
        const Vec3& ejeUAnillo,
        const Vec3& ejeVAnillo,
        float tiempo) const noexcept
    {
        const PuntoProyectado ptPlaneta = proyectarRelativo(proj, planeta.posRelativa);
        if (!ptPlaneta.visible) return;

        const Vec3 ejeWAnillo = normalize(cross(ejeUAnillo, ejeVAnillo));
        const Vec3 luzMundo = normalize(planeta.dirLuz);
        const float distPlaneta = ptPlaneta.depth;
        const float escalaPx = std::clamp(planeta.radio * ptPlaneta.invZ / 72.0f, 0.35f, 1.55f);

        const auto dibujarMitadCinturon = [&](bool delante) noexcept {
            // A. Velo tenue de polvo orbital (anillos continuos sutiles)
            constexpr int kPasosPolvo = 128;
            for (int banda = 0; banda < 2; ++banda) {
                const float rBand = (banda == 0) ? (planeta.radio * 1.58f) : (planeta.radio * 2.12f);
                const Color colPolvo = (banda == 0) ? Color{195, 165, 128, 255} : Color{155, 140, 125, 255};
                for (int i = 0; i < kPasosPolvo; ++i) {
                    const float a = static_cast<float>(i) * (2.0f * kPi / static_cast<float>(kPasosPolvo));
                    const Vec3 offset = (ejeUAnillo * std::cos(a) + ejeVAnillo * std::sin(a)) * rBand;
                    const Vec3 posRoca = planeta.posRelativa + offset;
                    const PuntoProyectado pr = proyectarRelativo(proj, posRoca);
                    if (!pr.visible) continue;
                    const bool estaDelante = (pr.depth < distPlaneta);
                    if (estaDelante != delante) continue;

                    const int px = static_cast<int>(pr.sx);
                    const int py = static_cast<int>(pr.sy);
                    if (px < -4 || px >= fb.width + 4 || py < -4 || py >= fb.height + 4) continue;

                    // Sombra del planeta sobre el anillo (cilindro detras del planeta respecto a la luz)
                    float somb = 1.0f;
                    const float projLuz = dot(offset, luzMundo);
                    if (projLuz < 0.0f) {
                        const Vec3 perp = offset - luzMundo * projLuz;
                        if (dot(perp, perp) < planeta.radio * planeta.radio) {
                            somb = 0.22f;
                        }
                    }
                    const std::uint32_t alpha = static_cast<std::uint32_t>(55.0f * somb);
                    mezclarPixelAlpha(fb, px, py, colPolvo, alpha);
                    mezclarPixelAlpha(fb, px + 1, py, colPolvo, alpha);
                    if (escalaPx > 0.75f) {
                        mezclarPixelAlpha(fb, px, py + 1, colPolvo, alpha);
                    }
                }
            }

            // B. Rocas individuales del cinturon de asteroides orbitando en 3D
            for (const auto& r : rocasCinturon_) {
                const float ang = r.anguloBase + tiempo * r.velocidadAngular;
                const float rad = planeta.radio * r.radioRel;
                const Vec3 offset =
                    ejeUAnillo * (std::cos(ang) * rad) +
                    ejeVAnillo * (std::sin(ang) * rad) +
                    ejeWAnillo * (r.offsetVertical * planeta.radio);
                const Vec3 posRoca = planeta.posRelativa + offset;
                const PuntoProyectado pr = proyectarRelativo(proj, posRoca);
                if (!pr.visible) continue;
                const bool estaDelante = (pr.depth < distPlaneta);
                if (estaDelante != delante) continue;

                const int px = static_cast<int>(pr.sx);
                const int py = static_cast<int>(pr.sy);
                if (px < -4 || px >= fb.width + 4 || py < -4 || py >= fb.height + 4) continue;

                float ilum = 0.72f + 0.28f * std::max(0.0f, dot(normalize(offset), luzMundo));
                const float projLuz = dot(offset, luzMundo);
                if (projLuz < 0.0f) {
                    const Vec3 perp = offset - luzMundo * projLuz;
                    if (dot(perp, perp) < planeta.radio * planeta.radio) {
                        ilum *= 0.22f;
                    }
                }

                const Color c{
                    static_cast<std::uint8_t>(std::clamp(r.color.r * ilum, 0.0f, 255.0f)),
                    static_cast<std::uint8_t>(std::clamp(r.color.g * ilum, 0.0f, 255.0f)),
                    static_cast<std::uint8_t>(std::clamp(r.color.b * ilum, 0.0f, 255.0f)),
                    255
                };
                const int tam = std::max(1, static_cast<int>(std::lround(r.tamanoPxBase * escalaPx)));
                for (int dy = 0; dy < tam; ++dy) {
                    const int yy = py + dy;
                    if (yy < 0 || yy >= fb.height) continue;
                    Color* fila = fb.color.data() + static_cast<std::size_t>(yy) * static_cast<std::size_t>(fb.width);
                    for (int dx = 0; dx < tam; ++dx) {
                        const int xx = px + dx;
                        if (xx >= 0 && xx < fb.width) {
                            fila[xx] = c;
                        }
                    }
                }
            }
        };

        dibujarMitadCinturon(false);
        dibujarPlanetaEsferico(fb, proj, planeta, tiempo);
        dibujarMitadCinturon(true);
    }

    // Dibuja una galaxia espiral 3D luminosa (Sector 3)
    void dibujarGalaxiaEspiral(
        Framebuffer& fb,
        const ProyeccionCam& proj,
        const Vec3& centroRel,
        const Vec3& ejeU,
        const Vec3& ejeV,
        float radioMundo,
        float tiempo) const noexcept
    {
        const PuntoProyectado ptCentro = proyectarRelativo(proj, centroRel);
        if (!ptCentro.visible) return;

        const Vec3 ejeW = normalize(cross(ejeU, ejeV));
        const Vec3 dirCentro = normalize(centroRel);

        // 1. Halo luminoso del bulbo y brazos mediante lobulos aditivos suaves
        dibujarLobuloNebulosa(fb, proj, dirCentro, 0.24f, Color{255, 228, 170, 255}, 0.42f);
        dibujarLobuloNebulosa(fb, proj, dirCentro, 0.42f, Color{135, 110, 235, 255}, 0.28f);
        dibujarLobuloNebulosa(fb, proj, normalize(centroRel + ejeU * (radioMundo * 0.45f)), 0.24f, Color{95, 165, 245, 255}, 0.24f);
        dibujarLobuloNebulosa(fb, proj, normalize(centroRel - ejeU * (radioMundo * 0.45f)), 0.24f, Color{215, 110, 210, 255}, 0.24f);
        dibujarLobuloNebulosa(fb, proj, normalize(centroRel + ejeV * (radioMundo * 0.42f)), 0.22f, Color{105, 185, 245, 255}, 0.20f);
        dibujarLobuloNebulosa(fb, proj, normalize(centroRel - ejeV * (radioMundo * 0.42f)), 0.22f, Color{185, 120, 235, 255}, 0.20f);

        // 2. Rotacion lenta de los brazos espirales y proyeccion 3D de sus 360 nodos estelares
        const float rot = tiempo * 0.04f;
        const float cr = std::cos(rot);
        const float sr = std::sin(rot);

        for (const auto& n : nodosGalaxia_) {
            const float rx = (n.xLocal * cr - n.yLocal * sr) * radioMundo;
            const float ry = (n.xLocal * sr + n.yLocal * cr) * radioMundo;
            const float rz = n.zLocal * radioMundo;
            const Vec3 pos = centroRel + ejeU * rx + ejeV * ry + ejeW * rz;
            const PuntoProyectado pr = proyectarRelativo(proj, pos);
            if (!pr.visible) continue;

            const int px = static_cast<int>(pr.sx);
            const int py = static_cast<int>(pr.sy);
            if (px < 0 || px >= fb.width || py < 0 || py >= fb.height) continue;

            sumarPixelAditivo(fb, px, py, n.color.r, n.color.g, n.color.b);
            if (n.tamano >= 2) {
                sumarPixelAditivo(fb, px + 1, py, n.color.r >> 1, n.color.g >> 1, n.color.b >> 1);
                sumarPixelAditivo(fb, px, py + 1, n.color.r >> 1, n.color.g >> 1, n.color.b >> 1);
            }
        }
    }

    // -------------------------------------------------------------------------
    // SECTOR 1:
    // - Planeta grande cercano con cinturon de asteroides (frente-derecha)
    // - Planeta grande cercano con dos lunas orbitantes (frente-izquierda)
    // -------------------------------------------------------------------------
    void renderizarSector1(
        Framebuffer& fb,
        const Camera& cam,
        const ProyeccionCam& proj,
        float tiempo) const noexcept
    {
        const Vec3 paralaje = cam.position() * 0.09f;
        const Vec3 dirSol = normalize(Vec3{0.62f, -0.35f, 0.70f});

        // A. Planeta 1: Gigante ocre-terracota con cinturon de asteroides (grande y cercano)
        ConfigPlaneta planetaAnillado{};
        planetaAnillado.posRelativa = Vec3{112.0f, 182.0f, 44.0f} - paralaje;
        planetaAnillado.radio = 56.0f;
        planetaAnillado.colorPrincipal = Color{210, 152, 98, 255};
        planetaAnillado.colorBanda = Color{148, 88, 56, 255};
        planetaAnillado.colorAtmosfera = Color{255, 205, 138, 255};
        planetaAnillado.dirLuz = dirSol;
        planetaAnillado.frecuenciaBandas = 6.5f;
        planetaAnillado.faseBandas = 20.0f;
        planetaAnillado.intensidadAtm = 0.62f;
        planetaAnillado.conSombraAnillo = true;

        const Vec3 uAnillo1 = normalize(Vec3{0.92f, -0.28f, 0.27f});
        const Vec3 vAnillo1 = normalize(cross(Vec3{-0.18f, 0.35f, 0.92f}, uAnillo1));

        // B. Planeta 2: Gigante oceanico-celeste con dos lunas (grande y cercano)
        ConfigPlaneta planetaLunas{};
        planetaLunas.posRelativa = Vec3{-142.0f, 168.0f, -26.0f} - paralaje;
        planetaLunas.radio = 46.0f;
        planetaLunas.colorPrincipal = Color{52, 132, 205, 255};
        planetaLunas.colorBanda = Color{115, 195, 232, 255};
        planetaLunas.colorAtmosfera = Color{120, 225, 255, 255};
        planetaLunas.dirLuz = dirSol;
        planetaLunas.frecuenciaBandas = 4.5f;
        planetaLunas.faseBandas = 110.0f;
        planetaLunas.intensidadAtm = 0.72f;

        // Dos lunas orbitando el Planeta 2 en planos inclinados distintos
        const float angL1 = 0.65f + tiempo * 0.14f;
        const Vec3 uL1 = normalize(Vec3{0.95f, 0.20f, 0.24f});
        const Vec3 vL1 = normalize(cross(Vec3{-0.15f, -0.35f, 0.92f}, uL1));
        ConfigPlaneta luna1{};
        luna1.posRelativa = planetaLunas.posRelativa + (uL1 * std::cos(angL1) + vL1 * std::sin(angL1)) * 74.0f;
        luna1.radio = 11.5f;
        luna1.colorPrincipal = Color{198, 194, 185, 255};
        luna1.colorBanda = Color{135, 132, 128, 255};
        luna1.colorAtmosfera = Color{220, 225, 235, 255};
        luna1.dirLuz = dirSol;
        luna1.frecuenciaBandas = 8.0f;
        luna1.intensidadAtm = 0.22f;

        const float angL2 = 2.85f + tiempo * 0.085f;
        const Vec3 uL2 = normalize(Vec3{-0.86f, 0.35f, 0.36f});
        const Vec3 vL2 = normalize(cross(Vec3{0.25f, 0.42f, 0.87f}, uL2));
        ConfigPlaneta luna2{};
        luna2.posRelativa = planetaLunas.posRelativa + (uL2 * std::cos(angL2) + vL2 * std::sin(angL2)) * 102.0f;
        luna2.radio = 8.2f;
        luna2.colorPrincipal = Color{175, 165, 210, 255};
        luna2.colorBanda = Color{122, 112, 158, 255};
        luna2.colorAtmosfera = Color{195, 185, 255, 255};
        luna2.dirLuz = dirSol;
        luna2.frecuenciaBandas = 7.0f;
        luna2.intensidadAtm = 0.28f;

        // Ordenar por profundidad respecto a la camara para oclusion correcta (sobre todo las 2 lunas)
        const float dAnillado = dot(planetaAnillado.posRelativa, proj.forward);
        const float dPlaneta2 = dot(planetaLunas.posRelativa, proj.forward);

        const auto dibujarSistemaPlaneta2 = [&]() noexcept {
            struct Cuerpo {
                const ConfigPlaneta* cfg;
                float dist;
            };
            std::array<Cuerpo, 3> cuerpos{{
                {&planetaLunas, dot(planetaLunas.posRelativa, proj.forward)},
                {&luna1,        dot(luna1.posRelativa, proj.forward)},
                {&luna2,        dot(luna2.posRelativa, proj.forward)},
            }};
            std::sort(cuerpos.begin(), cuerpos.end(), [](const Cuerpo& a, const Cuerpo& b) {
                return a.dist > b.dist; // Mas lejano primero
            });
            for (const auto& c : cuerpos) {
                dibujarPlanetaEsferico(fb, proj, *c.cfg, tiempo);
            }
        };

        if (dAnillado >= dPlaneta2) {
            dibujarPlanetaConCinturon(fb, proj, planetaAnillado, uAnillo1, vAnillo1, tiempo);
            dibujarSistemaPlaneta2();
        } else {
            dibujarSistemaPlaneta2();
            dibujarPlanetaConCinturon(fb, proj, planetaAnillado, uAnillo1, vAnillo1, tiempo);
        }
    }

    // -------------------------------------------------------------------------
    // SECTOR 2:
    // - Del otro lado del planeta con cinturon de asteroides (cara opuesta en
    //   contraluz e inclinacion invertida)
    // - Con dos planetas grandes frente al mismo
    // -------------------------------------------------------------------------
    void renderizarSector2(
        Framebuffer& fb,
        const Camera& cam,
        const ProyeccionCam& proj,
        float tiempo) const noexcept
    {
        const Vec3 paralaje = cam.position() * 0.09f;
        // La luz viene desde detras del planeta anillado (contraluz dramatico del otro lado)
        const Vec3 dirSolOpuesta = normalize(Vec3{-0.58f, 0.55f, 0.52f});

        // A. El mismo Planeta con Cinturon de Asteroides visto desde el otro lado
        ConfigPlaneta planetaAnilladoOpuesto{};
        planetaAnilladoOpuesto.posRelativa = Vec3{-148.0f, 138.0f, 34.0f} - paralaje;
        planetaAnilladoOpuesto.radio = 58.0f;
        planetaAnilladoOpuesto.colorPrincipal = Color{205, 148, 94, 255};
        planetaAnilladoOpuesto.colorBanda = Color{138, 82, 52, 255};
        planetaAnilladoOpuesto.colorAtmosfera = Color{255, 185, 118, 255};
        planetaAnilladoOpuesto.dirLuz = dirSolOpuesta;
        planetaAnilladoOpuesto.frecuenciaBandas = 6.5f;
        planetaAnilladoOpuesto.faseBandas = 148.0f; // Hemisferio opuesto
        planetaAnilladoOpuesto.intensidadAtm = 0.78f; // Limbo luminoso a contraluz
        planetaAnilladoOpuesto.conSombraAnillo = true;

        // Anillo con inclinacion especular vista desde el otro lado
        const Vec3 uAnillo2 = normalize(Vec3{0.84f, 0.44f, -0.31f});
        const Vec3 vAnillo2 = normalize(cross(Vec3{0.22f, -0.36f, 0.91f}, uAnillo2));

        // B. Dos planetas grandes situados frente al planeta con cinturon de asteroides
        ConfigPlaneta planetaFrente1{};
        planetaFrente1.posRelativa = Vec3{118.0f, 188.0f, 36.0f} - paralaje;
        planetaFrente1.radio = 44.0f;
        planetaFrente1.colorPrincipal = Color{205, 86, 72, 255};   // Mundo carmesi / volcanico
        planetaFrente1.colorBanda = Color{245, 152, 85, 255};
        planetaFrente1.colorAtmosfera = Color{255, 135, 95, 255};
        planetaFrente1.dirLuz = dirSolOpuesta;
        planetaFrente1.frecuenciaBandas = 5.0f;
        planetaFrente1.faseBandas = 45.0f;
        planetaFrente1.intensidadAtm = 0.65f;

        ConfigPlaneta planetaFrente2{};
        planetaFrente2.posRelativa = Vec3{196.0f, 92.0f, -42.0f} - paralaje;
        planetaFrente2.radio = 38.0f;
        planetaFrente2.colorPrincipal = Color{62, 178, 142, 255};  // Gigante esmeralda / jade
        planetaFrente2.colorBanda = Color{118, 224, 185, 255};
        planetaFrente2.colorAtmosfera = Color{115, 250, 205, 255};
        planetaFrente2.dirLuz = dirSolOpuesta;
        planetaFrente2.frecuenciaBandas = 7.0f;
        planetaFrente2.faseBandas = 180.0f;
        planetaFrente2.intensidadAtm = 0.68f;

        // Ordenar los 3 planetas por distancia respecto a la camara
        struct Entrada {
            int id;
            float dist;
        };
        std::array<Entrada, 3> orden{{
            {0, dot(planetaAnilladoOpuesto.posRelativa, proj.forward)},
            {1, dot(planetaFrente1.posRelativa, proj.forward)},
            {2, dot(planetaFrente2.posRelativa, proj.forward)},
        }};
        std::sort(orden.begin(), orden.end(), [](const Entrada& a, const Entrada& b) {
            return a.dist > b.dist;
        });

        for (const auto& e : orden) {
            if (e.id == 0) {
                dibujarPlanetaConCinturon(fb, proj, planetaAnilladoOpuesto, uAnillo2, vAnillo2, tiempo);
            } else if (e.id == 1) {
                dibujarPlanetaEsferico(fb, proj, planetaFrente1, tiempo);
            } else {
                dibujarPlanetaEsferico(fb, proj, planetaFrente2, tiempo);
            }
        }
    }

    // -------------------------------------------------------------------------
    // SECTOR 3:
    // - Lejos del planeta con cinturon de asteroides (pequeno y distante atras)
    // - Viendo una gran galaxia espiral 3D al frente
    // -------------------------------------------------------------------------
    void renderizarSector3(
        Framebuffer& fb,
        const Camera& cam,
        const ProyeccionCam& proj,
        float tiempo) const noexcept
    {
        const Vec3 paralajeLejano = cam.position() * 0.03f;

        // A. Gran Galaxia Espiral 3D al frente del jugador
        const Vec3 centroGalaxia = Vec3{45.0f, 255.0f, 58.0f} - paralajeLejano;
        const Vec3 uGalaxia = normalize(Vec3{0.92f, -0.18f, 0.35f});
        const Vec3 vGalaxia = normalize(cross(Vec3{-0.22f, 0.82f, 0.52f}, uGalaxia));
        dibujarGalaxiaEspiral(fb, proj, centroGalaxia, uGalaxia, vGalaxia, 138.0f, tiempo);

        // B. El planeta con cinturon de asteroides ahora pequeno y distante en la lejania
        ConfigPlaneta planetaLejano{};
        planetaLejano.posRelativa = Vec3{-270.0f, -210.0f, -42.0f} - paralajeLejano;
        planetaLejano.radio = 16.5f;
        planetaLejano.colorPrincipal = Color{198, 146, 98, 255};
        planetaLejano.colorBanda = Color{138, 86, 56, 255};
        planetaLejano.colorAtmosfera = Color{245, 195, 135, 255};
        planetaLejano.dirLuz = normalize(Vec3{0.45f, 0.65f, 0.55f});
        planetaLejano.frecuenciaBandas = 6.0f;
        planetaLejano.intensidadAtm = 0.45f;
        planetaLejano.conSombraAnillo = false;

        const Vec3 uAnillo3 = normalize(Vec3{0.82f, -0.45f, 0.35f});
        const Vec3 vAnillo3 = normalize(cross(Vec3{0.18f, 0.55f, 0.81f}, uAnillo3));
        dibujarPlanetaConCinturon(fb, proj, planetaLejano, uAnillo3, vAnillo3, tiempo);
    }
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-14 00:58:00 -05:00
