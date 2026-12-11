#pragma once

#include <memory>

#include "core/config.hpp"
#include "core/input.hpp"
#include "core/time.hpp"
#include "render/framebuffer.hpp"

namespace ast {

// Capa de sistema del motor: administra la ventana, la entrada, el tiempo
// y el volcado del Framebuffer en CPU hacia la pantalla mediante RAII.
// Aisla por completo <raylib.h> dentro de engine.cpp.
class Motor {
public:
    explicit Motor(const ConfiguracionMotor& configuracion = {});
    ~Motor();

    Motor(const Motor&) = delete;
    Motor& operator=(const Motor&) = delete;
    Motor(Motor&&) = delete;
    Motor& operator=(Motor&&) = delete;

    [[nodiscard]] bool estaActivo() const noexcept;

    void procesarFotograma(EstadoEntrada& salidaEntrada, EstadoTiempo& salidaTiempo) noexcept;
    void presentar() noexcept;

    void establecerCursorCapturado(bool capturado) noexcept;
    [[nodiscard]] bool cursorCapturado() const noexcept;

    // El tamano del framebuffer queda fijado por ConfiguracionMotor; no redimensionar fuera de Motor.
    [[nodiscard]] Framebuffer& framebuffer() noexcept;
    [[nodiscard]] const Framebuffer& framebuffer() const noexcept;
    [[nodiscard]] const ConfiguracionMotor& configuracion() const noexcept;

private:
    struct Implementacion;
    std::unique_ptr<Implementacion> impl_;
};

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:09:43 -05:00
