#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

#include "core/asset_loader.hpp"
#include "core/audio.hpp"
#include "core/engine.hpp"
#include "core/game_state.hpp"
#include "geometry/mesh.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

namespace {

void ejecutarAsercionesContrato() {
    constexpr float kEps = 1e-5f;
    const auto casiIgualVec4 = [](const ast::Vec4& a, const ast::Vec4& b) {
        return std::fabs(a.x - b.x) < kEps &&
               std::fabs(a.y - b.y) < kEps &&
               std::fabs(a.z - b.z) < kEps &&
               std::fabs(a.w - b.w) < kEps;
    };

    const ast::Vec4 trasladado =
        ast::T(ast::Vec3{2.0f, 3.0f, 4.0f}) * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f};
    assert(trasladado == (ast::Vec4{3.0f, 3.0f, 4.0f, 1.0f}));

    const ast::Vec4 escalado =
        ast::S(ast::Vec3{2.0f, 3.0f, 4.0f}) * ast::Vec4{1.0f, 2.0f, -1.0f, 1.0f};
    assert(escalado == (ast::Vec4{2.0f, 6.0f, -4.0f, 1.0f}));
    assert((ast::S(5.0f) * ast::Vec4{1.0f, -2.0f, 3.0f, 1.0f}) ==
           (ast::Vec4{5.0f, -10.0f, 15.0f, 1.0f}));

    const float medioPi = ast::kPi * 0.5f;
    assert(casiIgualVec4(ast::Rx(medioPi) * ast::Vec4{0.0f, 1.0f, 0.0f, 1.0f},
                         ast::Vec4{0.0f, 0.0f, 1.0f, 1.0f}));
    assert(casiIgualVec4(ast::Ry(medioPi) * ast::Vec4{0.0f, 0.0f, 1.0f, 1.0f},
                         ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f}));
    assert(casiIgualVec4(ast::Rz(medioPi) * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f},
                         ast::Vec4{0.0f, 1.0f, 0.0f, 1.0f}));

    const ast::Mat4 modelo =
        ast::T(10.0f, 0.0f, 0.0f) * ast::Rz(medioPi) * ast::S(2.0f);
    assert(casiIgualVec4(modelo * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f},
                         ast::Vec4{10.0f, 2.0f, 0.0f, 1.0f}));

    ast::Mesh malla;
    malla.vertices.push_back(ast::Vertex{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}});
    malla.indices.push_back(0);
    assert(malla.vertices.size() == 1 && malla.indices.size() == 1);

    ast::Framebuffer fb;
    fb.resize(4, 2);
    fb.clear(ast::Color{10, 20, 30, 255}, 1.0f);
    assert(fb.inBounds(3, 1) && !fb.inBounds(4, 1));
    assert(fb.color[fb.pixelIndex(3, 1)] == (ast::Color{10, 20, 30, 255}));
    assert(fb.depth[fb.pixelIndex(3, 1)] == 1.0f);
}

void ejecutarAsercionesCore() {
    // 1. Validar maquina de estados y transiciones permitidas/rechazadas.
    ast::MaquinaEstados estados;
    assert(estados.actual() == ast::EstadoJuego::Menu);
    assert(!estados.cambiarA(ast::EstadoJuego::Menu));
    assert(!estados.cambiarA(ast::EstadoJuego::Pausa));
    assert(estados.cambiarA(ast::EstadoJuego::Jugando));
    assert(estados.anterior() == ast::EstadoJuego::Menu);
    assert(estados.cambiarA(ast::EstadoJuego::SeleccionMejora));
    assert(!estados.cambiarA(ast::EstadoJuego::Victoria));
    assert(estados.cambiarA(ast::EstadoJuego::Jugando));
    assert(estados.cambiarA(ast::EstadoJuego::Pausa));
    assert(estados.cambiarA(ast::EstadoJuego::Jugando));
    assert(estados.cambiarA(ast::EstadoJuego::Victoria));
    assert(estados.cambiarA(ast::EstadoJuego::Menu));

    // 2. Validar carga segura de PNG ante rutas vacias o inexistentes.
    const ast::SpriteTexture vacia = ast::cargarSpritePNG("");
    assert(vacia.width == 0 && vacia.height == 0 && vacia.pixels.empty());
    const ast::SpriteTexture inexistente = ast::cargarSpritePNG("assets/no_existe_123.png");
    assert(inexistente.width == 0 && inexistente.height == 0 && inexistente.pixels.empty());

    // 3. Validar sistema de audio basico (arranque, rutas invalidas y control seguro).
    ast::SistemaAudio audio;
    assert(audio.cargarSonido("") == -1);
    assert(audio.cargarSonido("assets/no_existe_123.wav") == -1);
    assert(audio.cantidadSonidos() == 0);
    audio.reproducir(-1);
    audio.establecerVolumenMaestro(0.8f);
}

void dibujarRectanguloRelleno(ast::Framebuffer& fb, int x0, int y0, int ancho, int alto, ast::Color color) {
    for (int y = y0; y < y0 + alto; ++y) {
        for (int x = x0; x < x0 + ancho; ++x) {
            if (fb.inBounds(x, y)) {
                fb.color[fb.pixelIndex(x, y)] = color;
            }
        }
    }
}

}  // namespace

int main() {
    ejecutarAsercionesContrato();
    ejecutarAsercionesCore();

    ast::ConfiguracionMotor configuracion;
    ast::Motor motor(configuracion);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana de Raylib.\n";
        return 1;
    }

    float posX = static_cast<float>(configuracion.anchoFramebuffer / 2);
    float posY = static_cast<float>(configuracion.altoFramebuffer / 2);
    constexpr float kVelocidad = 160.0f;
    constexpr int kTamanoCuadro = 24;

    bool pausado = false;
    double temporizadorReporte = 0.0;

    ast::EstadoEntrada entrada{};
    ast::EstadoTiempo tiempo{};

    while (motor.estaActivo()) {
        motor.procesarFotograma(entrada, tiempo);

        if (entrada.pausaPulsada) {
            pausado = !pausado;
            std::cout << "[core] Pausa: " << (pausado ? "ACTIVADA" : "DESACTIVADA") << "\n";
        }
        if (entrada.opcionMejora != 0) {
            std::cout << "[core] Opcion de mejora pulsada: " << entrada.opcionMejora << "\n";
        }
        if (entrada.interactuarPulsado) {
            motor.establecerCursorCapturado(!motor.cursorCapturado());
            std::cout << "[core] Interaccion (clic derecho) | Cursor capturado: "
                      << (motor.cursorCapturado() ? "SI" : "NO") << "\n";
        }

        if (!pausado) {
            posX += entrada.mover.x * kVelocidad * tiempo.deltaSegundos;
            posY -= entrada.mover.y * kVelocidad * tiempo.deltaSegundos;

            if (entrada.miradaActiva) {
                posX += entrada.deltaMirada.x * 0.5f;
                posY += entrada.deltaMirada.y * 0.5f;
            }

            posX = std::clamp(posX, 0.0f, static_cast<float>(configuracion.anchoFramebuffer - kTamanoCuadro));
            posY = std::clamp(posY, 0.0f, static_cast<float>(configuracion.altoFramebuffer - kTamanoCuadro));
        }

        temporizadorReporte += static_cast<double>(tiempo.deltaSegundos);
        if (temporizadorReporte >= 1.0) {
            temporizadorReporte -= 1.0;
            std::cout << "[core] FPS=" << tiempo.fps
                      << " dt=" << tiempo.deltaSegundos << "s"
                      << " mover=(" << entrada.mover.x << ", " << entrada.mover.y << ")"
                      << " vertical=" << entrada.vertical
                      << " mirada=(" << entrada.deltaMirada.x << ", " << entrada.deltaMirada.y << ")\n";
        }

        ast::Framebuffer& fb = motor.framebuffer();
        fb.clear(ast::Color{12, 16, 28, 255}, 1.0f);

        const ast::Color colorCuadro = pausado
            ? ast::Color{220, 180, 60, 255}
            : ast::Color{80, 220, 140, 255};
        dibujarRectanguloRelleno(fb, static_cast<int>(posX), static_cast<int>(posY), kTamanoCuadro, kTamanoCuadro, colorCuadro);

        motor.presentar();
    }

    return 0;
}

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-23 11:39:00 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:09:43 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:20:22 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 00:28:07 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:04:06 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:39:01 -05:00
