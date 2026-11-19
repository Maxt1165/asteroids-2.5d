#pragma once

#include <cstdint>
#include <vector>

#include "math/vec.hpp"

namespace ast {

struct Vertex {
    Vec3 position{};
    Vec3 normal{};
    Vec2 uv{};

    constexpr bool operator==(const Vertex&) const = default;
};

// Malla poligonal indexada por triangulos (indices.size() multiplo de 3).
// Convencion: mano derecha (+X derecha, +Y adelante, +Z arriba), caras frontales
// en sentido antihorario (CCW) visto desde el exterior: normal = (B - A) x (C - A).
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
