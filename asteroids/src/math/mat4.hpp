#pragma once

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

// --- Transpuesta ---
// Intercambia filas por columnas: m[i][j] pasa a ser m[j][i].
// Util para invertir matrices ortogonales (como las de rotacion pura).
[[nodiscard]] constexpr Mat4 transpose(const Mat4& a) noexcept {
    Mat4 r{};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            r.m[i][j] = a.m[j][i];
        }
    }
    return r;
}

}  // namespace ast

// Responsable: Christian | Base: MaxAl
