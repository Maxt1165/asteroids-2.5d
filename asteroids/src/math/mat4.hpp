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

// ============================================================================
// Aportes Christian: Funciones adicionales del modulo de matematicas y camara
// ============================================================================

// --- Transpuesta ---
// Intercambia filas por columnas: m[i][j] pasa a ser m[j][i].
// Util para invertir matrices de rotacion pura (la transpuesta de una rotacion
// es su inversa), lo cual es mucho mas rapido que calcular la inversa completa.
[[nodiscard]] constexpr Mat4 transpose(const Mat4& a) noexcept {
    Mat4 r{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i][j] = a.m[j][i];
    return r;
}

// --- Rotacion por eje arbitrario (Formula de Rodrigues) ---
// Permite rotar alrededor de cualquier eje normalizado, no solo X/Y/Z.
// Uso: girar asteroides con un eje de spin diagonal, animaciones de nave, etc.
[[nodiscard]] inline Mat4 Raxis(const Vec3& axis, float rad) noexcept {
    const Vec3 a = normalize(axis);
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    const float t = 1.0f - c;

    Mat4 r = Mat4::identity();
    r.m[0][0] = t * a.x * a.x + c;
    r.m[0][1] = t * a.x * a.y - s * a.z;
    r.m[0][2] = t * a.x * a.z + s * a.y;
    r.m[1][0] = t * a.x * a.y + s * a.z;
    r.m[1][1] = t * a.y * a.y + c;
    r.m[1][2] = t * a.y * a.z - s * a.x;
    r.m[2][0] = t * a.x * a.z - s * a.y;
    r.m[2][1] = t * a.y * a.z + s * a.x;
    r.m[2][2] = t * a.z * a.z + c;
    return r;
}

// --- Rotacion combinada de Euler: Yaw(Z) * Pitch(X) * Roll(Y) ---
// Envuelve Rx, Ry, Rz en un solo llamado comodo para orientar entidades.
[[nodiscard]] inline Mat4 Reuler(float pitch, float yaw, float roll) noexcept {
    return Rz(yaw) * Rx(pitch) * Ry(roll);
}

// --- LookAt: Matriz de Vista (Camara Libre) ---
// Convierte el mundo para que se vea desde 'eye' mirando hacia 'target'.
// Coordenadas del motor: +X derecha, +Y adelante, +Z arriba.
// La camara libre del GDD requiere que el mouse controle yaw/pitch de forma
// independiente del movimiento de la nave, lo cual se implementa en camera.hpp.
//
// Construccion:
//   forward = normalize(target - eye)
//   right   = normalize(cross(forward, worldUp))
//   trueUp  = cross(right, forward)
//   View = [ right   | -dot(right, eye)   ]
//          [ trueUp  | -dot(trueUp, eye)  ]
//          [ forward | -dot(forward, eye) ]
//          [ 0  0  0 |  1                 ]
[[nodiscard]] inline Mat4 lookAt(
    const Vec3& eye,
    const Vec3& target,
    const Vec3& up = Vec3{0.0f, 0.0f, 1.0f}) noexcept
{
    const Vec3 forward = normalize(target - eye);
    const Vec3 right   = normalize(cross(forward, up));
    const Vec3 trueUp  = cross(right, forward);

    Mat4 v{};
    v.m[0][0] = right.x;    v.m[0][1] = right.y;    v.m[0][2] = right.z;    v.m[0][3] = -dot(right,   eye);
    v.m[1][0] = trueUp.x;   v.m[1][1] = trueUp.y;   v.m[1][2] = trueUp.z;   v.m[1][3] = -dot(trueUp,  eye);
    v.m[2][0] = forward.x;  v.m[2][1] = forward.y;  v.m[2][2] = forward.z;  v.m[2][3] = -dot(forward, eye);
    v.m[3][3] = 1.0f;
    return v;
}

// --- Proyeccion en Perspectiva ---
// Mapea la piramide de vision (frustum) a Espacio Clip.
// Z-Buffer del motor: [0.0f, 1.0f] donde 0 = near, 1 = far (contrato Framebuffer).
// La 'w' resultante guarda la profundidad de vista para la division perspectiva.
[[nodiscard]] inline Mat4 perspective(
    float fovRad,
    float aspect,
    float nearPlane,
    float farPlane) noexcept
{
    const float f     = 1.0f / std::tan(fovRad * 0.5f);
    const float range = farPlane - nearPlane;

    Mat4 p{};
    p.m[0][0] = f / aspect;
    p.m[1][1] = f;
    p.m[2][2] = farPlane / range;                        // profundidad -> [0, 1]
    p.m[2][3] = -(farPlane * nearPlane) / range;
    p.m[3][2] = 1.0f;                                    // copia z -> w para division perspectiva
    p.m[3][3] = 0.0f;
    return p;
}

// --- Transform: Transformacion local completa de una entidad (Modelo -> Mundo) ---
// Encapsula posicion, rotacion (Euler) y escala en una sola estructura.
// La composicion es: T * Rz(yaw) * Rx(pitch) * Ry(roll) * S
// (traslacion al final = objeto se escala y rota alrededor de su propio origen)
struct Transform {
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 rotation{0.0f, 0.0f, 0.0f};  // {rotX (pitch), rotY (roll), rotZ (yaw)} en radianes
    Vec3 scale{1.0f, 1.0f, 1.0f};

    [[nodiscard]] Mat4 toMatrix() const noexcept {
        return T(position) * Reuler(rotation.x, rotation.z, rotation.y) * S(scale);
    }
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-23 11:39:00 -05:00
// Aporte: Christian | Agente: Antigravity | Fecha: 2026-11-30
