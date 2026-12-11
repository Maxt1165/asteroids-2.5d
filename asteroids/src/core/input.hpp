#pragma once

#include "math/vec.hpp"

namespace ast {

// Estado de entrada abstraido de Raylib para consumo del resto del motor.
// Convencion de movimiento y raton:
//   mover.x: -1 izquierda (A / Flecha Izq), +1 derecha (D / Flecha Der)
//   mover.y: +1 arriba/adelante (W / Flecha Arriba), -1 abajo/atras (S / Flecha Abajo)
//   vertical: +1 subir/cabeceo arriba (Espacio), -1 bajar/cabeceo abajo (B)
//   miradaActiva / deltaMirada: boton izquierdo sostenido o cursor capturado
//   interactuarPulsado: clic derecho
// Los ejes diagonales de mover se normalizan a longitud <= 1.0f.
struct EstadoEntrada {
    Vec2 mover{};
    float vertical = 0.0f;
    Vec2 deltaMirada{};
    bool miradaActiva = false;
    bool cursorCapturado = false;
    bool interactuarPulsado = false;
    bool pausaPulsada = false;
    bool salirSolicitado = false;
    int opcionMejora = 0;  // 1, 2 o 3 al pulsar tarjeta de mejora; 0 si ninguna.
};

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:09:43 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 00:28:07 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:04:06 -05:00
