#pragma once

#include <cmath>

#include "math/vec.hpp"

namespace ast {

// Matriz 4x4 almacenada en orden row-major: m[fila][columna].
// Convencion de multiplicacion con vectores columna: v' = M * v
// Composicion de transformaciones: P * V * M * v.
struct Mat4 {
    float m[4][4] = {
        {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    };

    [[nodiscard]] static constexpr Mat4 identity() noexcept {
        return Mat4{};
    }

    constexpr float* operator[](int row) noexcept {
        return m[row];
    }

    constexpr const float* operator[](int row) const noexcept {
        return m[row];
    }

    constexpr bool operator==(const Mat4&) const = default;
};

[[nodiscard]] constexpr Vec4 operator*(const Mat4& a, const Vec4& v) noexcept {
    return Vec4{
        a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z + a.m[0][3] * v.w,
        a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z + a.m[1][3] * v.w,
        a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z + a.m[2][3] * v.w,
        a.m[3][0] * v.x + a.m[3][1] * v.y + a.m[3][2] * v.z + a.m[3][3] * v.w,
    };
}

[[nodiscard]] constexpr Mat4 operator*(const Mat4& a, const Mat4& b) noexcept {
    Mat4 r{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            r.m[row][col] = a.m[row][0] * b.m[0][col] +
                            a.m[row][1] * b.m[1][col] +
                            a.m[row][2] * b.m[2][col] +
                            a.m[row][3] * b.m[3][col];
        }
    }
    return r;
}

// Matriz de traslacion 3D en coordenadas homogeneas.
[[nodiscard]] constexpr Mat4 T(const Vec3& offset) noexcept {
    Mat4 r = Mat4::identity();
    r.m[0][3] = offset.x;
    r.m[1][3] = offset.y;
    r.m[2][3] = offset.z;
    return r;
}

[[nodiscard]] constexpr Mat4 T(float tx, float ty, float tz) noexcept {
    return T(Vec3{tx, ty, tz});
}

// Matriz de escala 3D respecto al origen.
[[nodiscard]] constexpr Mat4 S(const Vec3& scale) noexcept {
    Mat4 r = Mat4::identity();
    r.m[0][0] = scale.x;
    r.m[1][1] = scale.y;
    r.m[2][2] = scale.z;
    return r;
}

[[nodiscard]] constexpr Mat4 S(float sx, float sy, float sz) noexcept {
    return S(Vec3{sx, sy, sz});
}

[[nodiscard]] constexpr Mat4 S(float uniform) noexcept {
    return S(Vec3{uniform, uniform, uniform});
}

// Rotaciones elementales en radianes (regla de la mano derecha: +X derecha, +Y adelante, +Z arriba).
[[nodiscard]] inline Mat4 Rx(float radians) noexcept {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    Mat4 r = Mat4::identity();
    r.m[1][1] = c;
    r.m[1][2] = -s;
    r.m[2][1] = s;
    r.m[2][2] = c;
    return r;
}

[[nodiscard]] inline Mat4 Ry(float radians) noexcept {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;
    r.m[0][2] = s;
    r.m[2][0] = -s;
    r.m[2][2] = c;
    return r;
}

[[nodiscard]] inline Mat4 Rz(float radians) noexcept {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;
    r.m[0][1] = -s;
    r.m[1][0] = s;
    r.m[1][1] = c;
    return r;
}

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-23 11:39:00 -05:00
