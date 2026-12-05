#include "core/engine.hpp"

#include <algorithm>
#include <cmath>

#include <raylib.h>

namespace ast {

struct Motor::Implementacion {
    ConfiguracionMotor configuracion{};
    Framebuffer framebuffer{};
    Texture2D texturaPantalla{};
    double tiempoAcumulado = 0.0;
    bool ventanaLista = false;

    explicit Implementacion(const ConfiguracionMotor& cfg) : configuracion(cfg) {
        SetTraceLogLevel(LOG_WARNING);

        if (configuracion.redimensionable) {
            SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        }

        InitWindow(configuracion.anchoVentana, configuracion.altoVentana, configuracion.titulo);
        ventanaLista = IsWindowReady();

        if (ventanaLista) {
            SetTargetFPS(configuracion.fpsObjetivo);

            framebuffer.resize(configuracion.anchoFramebuffer, configuracion.altoFramebuffer);
            framebuffer.clear(Color{0, 0, 0, 255}, 1.0f);

            Image imagen{};
            imagen.data = framebuffer.color.data();
            imagen.width = framebuffer.width;
            imagen.height = framebuffer.height;
            imagen.mipmaps = 1;
            imagen.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

            texturaPantalla = LoadTextureFromImage(imagen);
            SetTextureFilter(texturaPantalla, TEXTURE_FILTER_POINT);
        }
    }

    ~Implementacion() {
        if (texturaPantalla.id != 0) {
            UnloadTexture(texturaPantalla);
            texturaPantalla = Texture2D{};
        }
        if (ventanaLista) {
            CloseWindow();
            ventanaLista = false;
        }
    }
};

Motor::Motor(const ConfiguracionMotor& configuracion)
    : impl_(std::make_unique<Implementacion>(configuracion)) {}

Motor::~Motor() = default;

bool Motor::estaActivo() const noexcept {
    return impl_->ventanaLista && !WindowShouldClose();
}

void Motor::procesarFotograma(EstadoEntrada& salidaEntrada, EstadoTiempo& salidaTiempo) noexcept {
    const float dtCrudo = GetFrameTime();
    const float dtLimitado = std::clamp(dtCrudo, 0.0f, impl_->configuracion.deltaMaximo);
    impl_->tiempoAcumulado += static_cast<double>(dtLimitado);

    salidaTiempo.deltaCrudo = dtCrudo;
    salidaTiempo.deltaSegundos = dtLimitado;
    salidaTiempo.tiempoAcumulado = impl_->tiempoAcumulado;
    salidaTiempo.fps = GetFPS();

    EstadoEntrada entrada{};
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) entrada.mover.x += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) entrada.mover.x -= 1.0f;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) entrada.mover.y += 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) entrada.mover.y -= 1.0f;

    const float longitudSq = magnitudeSq(entrada.mover);
    if (longitudSq > 1.0f) {
        const float longitud = std::sqrt(longitudSq);
        entrada.mover.x /= longitud;
        entrada.mover.y /= longitud;
    }

    entrada.miradaActiva = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    if (entrada.miradaActiva) {
        const Vector2 delta = GetMouseDelta();
        entrada.deltaMirada = Vec2{delta.x, delta.y};
    }

    entrada.interactuarPulsado = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    entrada.pausaPulsada = IsKeyPressed(KEY_P);
    entrada.salirSolicitado = WindowShouldClose();

    salidaEntrada = entrada;
}

void Motor::presentar() noexcept {
    if (!impl_->ventanaLista || impl_->texturaPantalla.id == 0) {
        return;
    }

    UpdateTexture(impl_->texturaPantalla, impl_->framebuffer.color.data());

    const float anchoPantalla = static_cast<float>(GetScreenWidth());
    const float altoPantalla = static_cast<float>(GetScreenHeight());
    const float anchoFb = static_cast<float>(impl_->framebuffer.width);
    const float altoFb = static_cast<float>(impl_->framebuffer.height);

    const float escala = std::min(anchoPantalla / anchoFb, altoPantalla / altoFb);
    const float anchoDestino = anchoFb * escala;
    const float altoDestino = altoFb * escala;
    const float destinoX = (anchoPantalla - anchoDestino) * 0.5f;
    const float destinoY = (altoPantalla - altoDestino) * 0.5f;

    const Rectangle origen{0.0f, 0.0f, anchoFb, altoFb};
    const Rectangle destino{destinoX, destinoY, anchoDestino, altoDestino};

    BeginDrawing();
    ClearBackground(::Color{0, 0, 0, 255});
    DrawTexturePro(impl_->texturaPantalla, origen, destino, ::Vector2{0.0f, 0.0f}, 0.0f, ::Color{255, 255, 255, 255});
    EndDrawing();
}

Framebuffer& Motor::framebuffer() noexcept {
    return impl_->framebuffer;
}

const Framebuffer& Motor::framebuffer() const noexcept {
    return impl_->framebuffer;
}

const ConfiguracionMotor& Motor::configuracion() const noexcept {
    return impl_->configuracion;
}

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Carbon (Medium) | Fecha: 2026-12-05 03:00:00 -05:00
