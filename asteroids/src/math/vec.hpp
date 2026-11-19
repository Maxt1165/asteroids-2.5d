#pragma once

#include <numbers>

namespace ast {

// Sistema de coordenadas del motor: mano derecha
//   +X: derecha | +Y: adelante | +Z: arriba
// Angulos en radianes en toda la API matematica.
inline constexpr float kPi = std::numbers::pi_v<float>;

[[nodiscard]] constexpr float degToRad(float degrees) noexcept {
    return degrees * (kPi / 180.0f);
}

[[nodiscard]] constexpr float radToDeg(float radians) noexcept {
    return radians * (180.0f / kPi);
}

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr bool operator==(const Vec2&) const = default;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr bool operator==(const Vec3&) const = default;
};

struct Vec4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    constexpr bool operator==(const Vec4&) const = default;
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
