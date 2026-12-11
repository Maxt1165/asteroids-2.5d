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
    bool cursorCapturado = false;

    explicit Implementacion(const ConfiguracionMotor& cfg) : configuracion(cfg) {
        SetTraceLogLevel(LOG_WARNING);

        if (configuracion.redimensionable) {
            SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        }

        InitWindow(configuracion.anchoVentana, configuracion.altoVentana, configuracion.titulo);
        ventanaLista = IsWindowReady();

        if (ventanaLista) {
            // Evita que Esc cierre la ventana automaticamente para usarlo como pausa.
            SetExitKey(KEY_NULL);
            SetTargetFPS(configuracion.fpsObjetivo);

            if (configuracion.anchoFramebuffer > 0 && configuracion.altoFramebuffer > 0) {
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
    }

    ~Implementacion() {
        if (ventanaLista && cursorCapturado) {
            EnableCursor();
            cursorCapturado = false;
        }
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
    if (!impl_->ventanaLista) {
        salidaEntrada = EstadoEntrada{};
        salidaTiempo = EstadoTiempo{};
        return;
    }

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

    if (IsKeyDown(KEY_SPACE)) entrada.vertical += 1.0f;
    if (IsKeyDown(KEY_B)) entrada.vertical -= 1.0f;

    const float longitudSq = magnitudeSq(entrada.mover);
    if (longitudSq > 1.0f) {
        const float longitud = std::sqrt(longitudSq);
        entrada.mover.x /= longitud;
        entrada.mover.y /= longitud;
    }

    entrada.interactuarPulsado = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    entrada.cursorCapturado = impl_->cursorCapturado;
    entrada.miradaActiva = impl_->cursorCapturado || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    if (entrada.miradaActiva) {
        const Vector2 delta = GetMouseDelta();
        entrada.deltaMirada = Vec2{delta.x, delta.y};
    }

    entrada.pausaPulsada = IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE);
    entrada.salirSolicitado = WindowShouldClose();

    if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) {
        entrada.opcionMejora = 1;
    } else if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) {
        entrada.opcionMejora = 2;
    } else if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) {
        entrada.opcionMejora = 3;
    }

    salidaEntrada = entrada;
}

void Motor::presentar() noexcept {
    if (!impl_->ventanaLista || impl_->texturaPantalla.id == 0) {
        return;
    }

    const int anchoPantallaInt = GetScreenWidth();
    const int altoPantallaInt = GetScreenHeight();
    if (anchoPantallaInt <= 0 || altoPantallaInt <= 0 ||
        impl_->framebuffer.width <= 0 || impl_->framebuffer.height <= 0) {
        return;
    }

    UpdateTexture(impl_->texturaPantalla, impl_->framebuffer.color.data());

    const float anchoPantalla = static_cast<float>(anchoPantallaInt);
    const float altoPantalla = static_cast<float>(altoPantallaInt);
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

void Motor::establecerCursorCapturado(bool capturado) noexcept {
    if (!impl_->ventanaLista || impl_->cursorCapturado == capturado) {
        return;
    }
    impl_->cursorCapturado = capturado;
    if (capturado) {
        DisableCursor();
    } else {
        EnableCursor();
    }
}

bool Motor::cursorCapturado() const noexcept {
    return impl_->cursorCapturado;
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
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:09:43 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:17:52 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 00:28:07 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:04:06 -05:00
