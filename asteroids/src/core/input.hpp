#pragma once

#include "math/vec.hpp"

namespace ast {

// Estado de entrada abstraido de Raylib para consumo del resto del motor.
// Convencion de movimiento 2D:
//   mover.x: -1 izquierda (A / Flecha Izq), +1 derecha (D / Flecha Der)
//   mover.y: +1 arriba/adelante (W / Flecha Arriba), -1 abajo/atras (S / Flecha Abajo)
// Los ejes diagonales se normalizan a longitud <= 1.0f.
struct EstadoEntrada {
    Vec2 mover{};
    Vec2 deltaMirada{};
    bool miradaActiva = false;
    bool interactuarPulsado = false;
    bool pausaPulsada = false;
    bool salirSolicitado = false;
};

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
