#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "math/camera.hpp"
#include "render/framebuffer.hpp"
#include "systems/entities.hpp"

namespace ast {

// Enemigo 2D animado para telemetria de radar y escena.
struct EnemigoRadarInfo {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    bool activo{true};
};

// Estado de progresion y habilidades mostrado en el HUD 2D (GDD Seccion 4).
struct EstadoHUD {
    int nivel = 1;
    float xpActual = 0.0f;
    float xpSiguienteNivel = 1000.0f;
    float cargaUltimate = 0.0f; // [0.0f, 100.0f]
    int sectorActual = 1;
    int totalSectores = 3;
    float rangoRadar = 45.0f;
};

// Renderizador HUD 2D en CPU sobre ast::Framebuffer (ignora Z-Buffer para superponerse).
class RenderizadorHUD {
public:
    static void dibujarPixel(Framebuffer& fb, int x, int y, Color col) noexcept {
        if (!fb.inBounds(x, y) || col.a == 0) return;
        const std::size_t idx = fb.pixelIndex(x, y);
        if (col.a == 255) {
            fb.color[idx] = col;
        } else {
            const float alpha = static_cast<float>(col.a) / 255.0f;
            const float inv = 1.0f - alpha;
            Color& dst = fb.color[idx];
            dst.r = static_cast<std::uint8_t>(col.r * alpha + dst.r * inv);
            dst.g = static_cast<std::uint8_t>(col.g * alpha + dst.g * inv);
            dst.b = static_cast<std::uint8_t>(col.b * alpha + dst.b * inv);
            dst.a = 255;
        }
    }

    static void dibujarRectanguloRelleno(Framebuffer& fb, int x, int y, int w, int h, Color col) noexcept {
        if (w <= 0 || h <= 0) return;
        const int x0 = std::max(0, x);
        const int y0 = std::max(0, y);
        const int x1 = std::min(fb.width, x + w);
        const int y1 = std::min(fb.height, y + h);
        for (int py = y0; py < y1; ++py) {
            for (int px = x0; px < x1; ++px) {
                dibujarPixel(fb, px, py, col);
            }
        }
    }

    static void dibujarRectanguloBorde(Framebuffer& fb, int x, int y, int w, int h, Color col) noexcept {
        if (w <= 0 || h <= 0) return;
        dibujarRectanguloRelleno(fb, x, y, w, 1, col);
        dibujarRectanguloRelleno(fb, x, y + h - 1, w, 1, col);
        dibujarRectanguloRelleno(fb, x, y, 1, h, col);
        dibujarRectanguloRelleno(fb, x + w - 1, y, 1, h, col);
    }

    static void dibujarLinea(Framebuffer& fb, int x0, int y0, int x1, int y1, Color col) noexcept {
        int dx = std::abs(x1 - x0);
        int sx = x0 < x1 ? 1 : -1;
        int dy = -std::abs(y1 - y0);
        int sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;

        while (true) {
            dibujarPixel(fb, x0, y0, col);
            if (x0 == x1 && y0 == y1) break;
            const int e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
        }
    }

    static void dibujarCirculoBorde(Framebuffer& fb, int cx, int cy, int radio, Color col) noexcept {
        int x = radio;
        int y = 0;
        int err = 1 - x;

        while (x >= y) {
            dibujarPixel(fb, cx + x, cy + y, col);
            dibujarPixel(fb, cx + y, cy + x, col);
            dibujarPixel(fb, cx - y, cy + x, col);
            dibujarPixel(fb, cx - x, cy + y, col);
            dibujarPixel(fb, cx - x, cy - y, col);
            dibujarPixel(fb, cx - y, cy - x, col);
            dibujarPixel(fb, cx + y, cy - x, col);
            dibujarPixel(fb, cx + x, cy - y, col);
            ++y;
            if (err < 0) {
                err += 2 * y + 1;
            } else {
                --x;
                err += 2 * (y - x) + 1;
            }
        }
    }

    // Fuente bitmap 5x7 integrada para texto y numeros nitidos sin dependencias externas.
    static void dibujarTexto(Framebuffer& fb, int x, int y, std::string_view texto, Color col, int escala = 1) noexcept {
        int cursorX = x;
        for (char raw : texto) {
            const char c = (raw >= 'a' && raw <= 'z') ? static_cast<char>(raw - 'a' + 'A') : raw;
            if (c == ' ') {
                cursorX += 6 * escala;
                continue;
            }
            const auto glyph = obtenerGlifo5x7(c);
            for (int row = 0; row < 7; ++row) {
                const std::uint8_t bits = glyph[static_cast<std::size_t>(row)];
                for (int colBit = 0; colBit < 5; ++colBit) {
                    if ((bits & (1u << (4 - colBit))) != 0) {
                        dibujarRectanguloRelleno(
                            fb,
                            cursorX + colBit * escala,
                            y + row * escala,
                            escala,
                            escala,
                            col);
                    }
                }
            }
            cursorX += 6 * escala;
        }
    }

    static void dibujarBarraProgreso(
        Framebuffer& fb,
        int x,
        int y,
        int w,
        int h,
        float valor,
        float maximo,
        Color colorRelleno,
        Color colorFondo = Color{20, 26, 38, 210},
        Color colorBorde = Color{130, 150, 180, 255}) noexcept
    {
        dibujarRectanguloRelleno(fb, x, y, w, h, colorFondo);
        const float ratio = (maximo > 0.0f) ? std::clamp(valor / maximo, 0.0f, 1.0f) : 0.0f;
        const int anchoRelleno = static_cast<int>(static_cast<float>(w - 2) * ratio);
        if (anchoRelleno > 0) {
            dibujarRectanguloRelleno(fb, x + 1, y + 1, anchoRelleno, h - 2, colorRelleno);
        }
        dibujarRectanguloBorde(fb, x, y, w, h, colorBorde);
    }

    // Renderiza todos los elementos del HUD requeridos por el GDD sobre el Framebuffer.
    static void renderizarHUD(
        Framebuffer& fb,
        const SistemaEntidades& sistema,
        const Camera& camara,
        const EstadoHUD& estado,
        const std::vector<EnemigoRadarInfo>& enemigos = {}) noexcept
    {
        if (fb.width <= 0 || fb.height <= 0) return;

        const int margin = 12;
        const int barW = 150;
        const int barH = 12;

        // 1. Esquina superior izquierda: Vida, Escudo, Nivel/XP y Ultimate
        char buf[64];

        // Barra de Vida
        std::snprintf(buf, sizeof(buf), "HP %.0f/%.0f", sistema.nave.vida, sistema.nave.vidaMaxima);
        dibujarTexto(fb, margin, margin, buf, Color{230, 240, 255, 255}, 1);
        const Color colVida = (sistema.nave.vida < 30.0f)
                                  ? Color{235, 65, 65, 255}
                                  : Color{65, 220, 110, 255};
        dibujarBarraProgreso(fb, margin, margin + 10, barW, barH, sistema.nave.vida, sistema.nave.vidaMaxima, colVida);

        // Barra de Escudo
        const int yEscudo = margin + 28;
        std::snprintf(buf, sizeof(buf), "SHD %.0f/%.0f", sistema.nave.escudo, sistema.nave.escudoMaximo);
        dibujarTexto(fb, margin, yEscudo, buf, Color{170, 225, 255, 255}, 1);
        dibujarBarraProgreso(fb, margin, yEscudo + 10, barW, barH, sistema.nave.escudo, sistema.nave.escudoMaximo, Color{65, 185, 255, 255});

        // Barra de Nivel y XP
        const int yXP = margin + 56;
        std::snprintf(buf, sizeof(buf), "LVL %d  XP %.0f/%.0f", estado.nivel, estado.xpActual, estado.xpSiguienteNivel);
        dibujarTexto(fb, margin, yXP, buf, Color{255, 230, 120, 255}, 1);
        dibujarBarraProgreso(fb, margin, yXP + 10, barW, 8, estado.xpActual, estado.xpSiguienteNivel, Color{245, 200, 55, 255});

        // Indicador de Ultimate
        const int yUlt = margin + 78;
        const bool ultLista = estado.cargaUltimate >= 100.0f;
        std::snprintf(buf, sizeof(buf), ultLista ? "ULT [LISTA]" : "ULT %.0f%%", estado.cargaUltimate);
        dibujarTexto(fb, margin, yUlt, buf, ultLista ? Color{255, 130, 255, 255} : Color{190, 160, 220, 255}, 1);
        dibujarBarraProgreso(fb, margin, yUlt + 10, barW, 8, estado.cargaUltimate, 100.0f, Color{205, 85, 245, 255});

        // 2. Esquina superior derecha: Sector y Puntaje
        std::snprintf(buf, sizeof(buf), "SECTOR %d/%d", estado.sectorActual, estado.totalSectores);
        dibujarTexto(fb, fb.width - margin - 72, margin, buf, Color{160, 230, 255, 255}, 1);

        std::snprintf(buf, sizeof(buf), "PTS %06d", sistema.puntaje);
        dibujarTexto(fb, fb.width - margin - 72, margin + 12, buf, Color{255, 255, 255, 255}, 1);

        // 3. Esquina inferior izquierda: Armamento activo y Power-Ups
        const int yArmas = fb.height - margin - 26;
        const char* modoTorreta = sistema.nave.disparoSimultaneo ? "TORRETAS: DOBLE SIMULTANEA" : "TORRETAS: ALTERNADA";
        dibujarTexto(fb, margin, yArmas, modoTorreta, Color{180, 245, 255, 255}, 1);

        if (sistema.nave.tiempoCadenciaRapida > 0.0f) {
            std::snprintf(buf, sizeof(buf), "OVERDRIVE X2: %.1fS", sistema.nave.tiempoCadenciaRapida);
            dibujarTexto(fb, margin, yArmas + 12, buf, Color{255, 230, 75, 255}, 1);
        } else {
            dibujarTexto(fb, margin, yArmas + 12, "MOD: LASER ESTANDAR", Color{140, 155, 175, 255}, 1);
        }

        // 4. Centro de pantalla: Mira (Crosshair)
        const int cx = fb.width / 2;
        const int cy = fb.height / 2;
        const Color colMira{120, 255, 190, 220};
        dibujarLinea(fb, cx - 8, cy, cx - 3, cy, colMira);
        dibujarLinea(fb, cx + 3, cy, cx + 8, cy, colMira);
        dibujarLinea(fb, cx, cy - 8, cx, cy - 3, colMira);
        dibujarLinea(fb, cx, cy + 3, cx, cy + 8, colMira);
        dibujarPixel(fb, cx, cy, Color{255, 255, 255, 255});

        // 5. Esquina inferior derecha: Radar 3D/2D orientado a la camara
        const int radioRadar = 44;
        const int rcx = fb.width - margin - radioRadar;
        const int rcy = fb.height - margin - radioRadar;
        dibujarRadar(fb, rcx, rcy, radioRadar, estado.rangoRadar, sistema, camara, enemigos);
    }

private:
    static void dibujarRadar(
        Framebuffer& fb,
        int cx,
        int cy,
        int radio,
        float rangoMaximo,
        const SistemaEntidades& sistema,
        const Camera& camara,
        const std::vector<EnemigoRadarInfo>& enemigos) noexcept
    {
        // Fondo circular del radar
        for (int dy = -radio; dy <= radio; ++dy) {
            for (int dx = -radio; dx <= radio; ++dx) {
                if (dx * dx + dy * dy <= radio * radio) {
                    dibujarPixel(fb, cx + dx, cy + dy, Color{10, 22, 32, 185});
                }
            }
        }
        dibujarCirculoBorde(fb, cx, cy, radio, Color{70, 185, 210, 255});
        dibujarCirculoBorde(fb, cx, cy, radio / 2, Color{35, 95, 115, 180});
        dibujarLinea(fb, cx - radio, cy, cx + radio, cy, Color{35, 95, 115, 150});
        dibujarLinea(fb, cx, cy - radio, cx, cy + radio, Color{35, 95, 115, 150});

        const Vec3 camPos = camara.position();
        const Vec3 fwd = camara.forward();
        const Vec3 rgt = camara.right();
        const Vec3 up  = camara.up();

        auto proyectarPunto = [&](const Vec3& posMundo, Color col, int tamBlip) {
            const Vec3 rel = posMundo - camPos;
            const float distFwd = rel.x * fwd.x + rel.y * fwd.y + rel.z * fwd.z;
            const float distRgt = rel.x * rgt.x + rel.y * rgt.y + rel.z * rgt.z;
            const float distUp  = rel.x * up.x  + rel.y * up.y  + rel.z * up.z;

            float nx = distRgt / rangoMaximo;
            float ny = distFwd / rangoMaximo;
            const float magSq = nx * nx + ny * ny;
            if (magSq > 1.0f) {
                const float invMag = 1.0f / std::sqrt(magSq);
                nx *= invMag;
                ny *= invMag;
            }

            const int px = cx + static_cast<int>(nx * static_cast<float>(radio - 3));
            const int py = cy - static_cast<int>(ny * static_cast<float>(radio - 3));
            dibujarRectanguloRelleno(fb, px - tamBlip / 2, py - tamBlip / 2, tamBlip, tamBlip, col);

            // Indicador vertical de elevacion 3D (linea arriba/abajo del punto)
            if (std::fabs(distUp) > 3.0f) {
                const int tick = (distUp > 0.0f) ? -3 : 3;
                dibujarLinea(fb, px, py, px, py + tick, col);
            }
        };

        // Asteroides (naranja/gris)
        for (const auto& a : sistema.asteroides) {
            if (!a.activo) continue;
            proyectarPunto(a.posicion, Color{215, 155, 95, 255}, 3);
        }

        // Power-ups (verde/cian)
        for (const auto& pu : sistema.powerUps) {
            if (!pu.activo) continue;
            proyectarPunto(pu.posicion, Color{95, 255, 155, 255}, 2);
        }

        // Enemigos (rojo brillante)
        for (const auto& e : enemigos) {
            if (!e.activo) continue;
            proyectarPunto(e.posicion, Color{255, 65, 85, 255}, 3);
        }

        // Jugador en el centro del radar
        dibujarRectanguloRelleno(fb, cx - 1, cy - 1, 3, 3, Color{255, 255, 255, 255});
    }

    static constexpr std::array<std::uint8_t, 7> obtenerGlifo5x7(char c) noexcept {
        switch (c) {
            case '0': return {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
            case '1': return {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
            case '2': return {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F};
            case '3': return {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E};
            case '4': return {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
            case '5': return {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
            case '6': return {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E};
            case '7': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
            case '8': return {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
            case '9': return {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C};
            case 'A': return {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
            case 'B': return {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
            case 'C': return {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
            case 'D': return {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C};
            case 'E': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
            case 'F': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
            case 'G': return {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F};
            case 'H': return {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
            case 'I': return {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
            case 'J': return {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C};
            case 'K': return {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
            case 'L': return {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
            case 'M': return {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
            case 'N': return {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11};
            case 'O': return {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
            case 'P': return {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
            case 'Q': return {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D};
            case 'R': return {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
            case 'S': return {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
            case 'T': return {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
            case 'U': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
            case 'V': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
            case 'W': return {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A};
            case 'X': return {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
            case 'Y': return {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
            case 'Z': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F};
            case ':': return {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00};
            case '/': return {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10};
            case '.': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C};
            case '%': return {0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13};
            case '[': return {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E};
            case ']': return {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E};
            case '-': return {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
            default:  return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        }
    }
};

} // namespace ast