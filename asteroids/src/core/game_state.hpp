#pragma once

#include "core/engine.hpp"
#include "core/input.hpp"

namespace ast {

// Estados principales del flujo del juego sobre ast::Motor.
enum class EstadoJuego {
    Menu,
    Jugando,
    Pausa,
    SeleccionMejora,
    Victoria,
    Derrota,
};

[[nodiscard]] constexpr const char* nombreEstado(EstadoJuego estado) noexcept {
    switch (estado) {
        case EstadoJuego::Menu:
            return "Menu";
        case EstadoJuego::Jugando:
            return "Jugando";
        case EstadoJuego::Pausa:
            return "Pausa";
        case EstadoJuego::SeleccionMejora:
            return "SeleccionMejora";
        case EstadoJuego::Victoria:
            return "Victoria";
        case EstadoJuego::Derrota:
            return "Derrota";
    }
    return "Desconocido";
}

// Administra el estado actual del juego, valida transiciones y sincroniza
// la captura del cursor segun el estado activo.
class MaquinaEstados {
public:
    explicit MaquinaEstados(EstadoJuego inicial = EstadoJuego::Menu) noexcept
        : actual_(inicial), anterior_(inicial) {}

    [[nodiscard]] EstadoJuego actual() const noexcept { return actual_; }
    [[nodiscard]] EstadoJuego anterior() const noexcept { return anterior_; }

    [[nodiscard]] static constexpr bool esTransicionValida(EstadoJuego desde,
                                                           EstadoJuego hacia) noexcept {
        if (desde == hacia) {
            return false;
        }
        switch (desde) {
            case EstadoJuego::Menu:
                return hacia == EstadoJuego::Jugando;
            case EstadoJuego::Jugando:
                return hacia == EstadoJuego::Pausa ||
                       hacia == EstadoJuego::SeleccionMejora ||
                       hacia == EstadoJuego::Victoria ||
                       hacia == EstadoJuego::Derrota ||
                       hacia == EstadoJuego::Menu;
            case EstadoJuego::Pausa:
                return hacia == EstadoJuego::Jugando ||
                       hacia == EstadoJuego::Menu;
            case EstadoJuego::SeleccionMejora:
                return hacia == EstadoJuego::Jugando ||
                       hacia == EstadoJuego::Pausa ||
                       hacia == EstadoJuego::Menu;
            case EstadoJuego::Victoria:
            case EstadoJuego::Derrota:
                return hacia == EstadoJuego::Menu ||
                       hacia == EstadoJuego::Jugando;
        }
        return false;
    }

    bool cambiarA(EstadoJuego nuevoEstado) noexcept {
        if (!esTransicionValida(actual_, nuevoEstado)) {
            return false;
        }
        anterior_ = actual_;
        actual_ = nuevoEstado;
        return true;
    }

    // Sincroniza la captura del cursor en Motor: capturado solo en Jugando.
    void sincronizarCursor(Motor& motor) const noexcept {
        motor.establecerCursorCapturado(actual_ == EstadoJuego::Jugando);
    }

    // Aplica transiciones basicas desde EstadoEntrada (pausa, inicio, mejora)
    // y actualiza la captura del cursor en Motor cuando hay cambio de estado.
    bool procesarEntrada(const EstadoEntrada& entrada, Motor& motor) noexcept {
        bool cambio = false;
        switch (actual_) {
            case EstadoJuego::Menu:
                if (entrada.interactuarPulsado) {
                    cambio = cambiarA(EstadoJuego::Jugando);
                }
                break;
            case EstadoJuego::Jugando:
                if (entrada.pausaPulsada) {
                    cambio = cambiarA(EstadoJuego::Pausa);
                }
                break;
            case EstadoJuego::Pausa:
                if (entrada.pausaPulsada) {
                    cambio = cambiarA(EstadoJuego::Jugando);
                }
                break;
            case EstadoJuego::SeleccionMejora:
                if (entrada.opcionMejora >= 1 && entrada.opcionMejora <= 3) {
                    cambio = cambiarA(EstadoJuego::Jugando);
                }
                break;
            case EstadoJuego::Victoria:
            case EstadoJuego::Derrota:
                if (entrada.interactuarPulsado) {
                    cambio = cambiarA(EstadoJuego::Menu);
                }
                break;
        }

        if (cambio) {
            sincronizarCursor(motor);
        }
        return cambio;
    }

private:
    EstadoJuego actual_;
    EstadoJuego anterior_;
};

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:20:22 -05:00
