#pragma once

#include <cstdint>

#include "geometry/mesh.hpp"

namespace ast {

struct AsteroidParams {
    float radius = 5.0f;       // r en [2, 9]
    int deformPoints = 8;      // n en [4, 16]
    float weight = 4.0f;       // w en [1, 8]
    float falloffPower = 2.0f; // p en [1.5, 4]
    std::uint32_t seed = 0;    // 0 = semilla aleatoria con std::random_device
};

// Genera un asteroide procedural low-poly (icosfera de 42 vertices / 80 triangulos)
// deformado radialmente a partir de n puntos relativos al centro (8 octantes).
[[nodiscard]] Mesh GenerateProceduralAsteroid(const AsteroidParams& params);

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:38:00 -05:00
