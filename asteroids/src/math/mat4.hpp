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

// ============================================================================
// Tarea 2: Matrices de Transformacion (Traslacion, Escala, Rotaciones)
// ============================================================================
// Almacenamiento row-major: m[fila][columna].
// Con vectores columna (v' = M * v), la traslacion vive en la cuarta columna:
//   m[0][3] = tx, m[1][3] = ty, m[2][3] = tz.

[[nodiscard]] static constexpr Mat4 translation(const Vec3& t) noexcept {
    Mat4 r = Mat4::identity();
    r.m[0][3] = t.x;
    r.m[1][3] = t.y;
    r.m[2][3] = t.z;
    return r;
}

[[nodiscard]] static constexpr Mat4 translation(float tx, float ty, float tz) noexcept {
    return translation(Vec3{tx, ty, tz});
}

[[nodiscard]] static constexpr Mat4 scaling(const Vec3& s) noexcept {
    Mat4 r{};
    r.m[0][0] = s.x;
    r.m[1][1] = s.y;
    r.m[2][2] = s.z;
    r.m[3][3] = 1.0f;
    return r;
}

[[nodiscard]] static constexpr Mat4 scaling(float sx, float sy, float sz) noexcept {
    return scaling(Vec3{sx, sy, sz});
}

[[nodiscard]] static constexpr Mat4 scaling(float uniformScale) noexcept {
    return scaling(Vec3{uniformScale, uniformScale, uniformScale});
}

// Rotacion alrededor del eje X (Pitch / Cabeceo)
// Afecta los ejes Y (+adelante) y Z (+arriba)
[[nodiscard]] inline Mat4 rotationX(float rad) noexcept {
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    Mat4 r = Mat4::identity();
    r.m[1][1] = c;
    r.m[1][2] = -s;
    r.m[2][1] = s;
    r.m[2][2] = c;
    return r;
}

// Rotacion alrededor del eje Y (Roll / Alabeo)
// En nuestra convencion (+Y adelante), girar sobre Y hace rodar la nave
[[nodiscard]] inline Mat4 rotationY(float rad) noexcept {
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;
    r.m[0][2] = s;
    r.m[2][0] = -s;
    r.m[2][2] = c;
    return r;
}

// Rotacion alrededor del eje Z (Yaw / Guiñada)
// En nuestra convencion (+Z arriba), girar sobre Z orienta a izquierda/derecha
[[nodiscard]] inline Mat4 rotationZ(float rad) noexcept {
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;
    r.m[0][1] = -s;
    r.m[1][0] = s;
    r.m[1][1] = c;
    return r;
}

// Rotacion combinada de Euler: orden Z * X * Y (Yaw * Pitch * Roll)
[[nodiscard]] inline Mat4 rotationEuler(float pitch, float yaw, float roll) noexcept {
    return rotationZ(yaw) * rotationX(pitch) * rotationY(roll);
}

// Rotacion alrededor de un eje arbitrario normalizado (Formula de Rodrigues)
[[nodiscard]] inline Mat4 rotationAxis(const Vec3& axis, float rad) noexcept {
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

// ============================================================================
// Tarea 3: Camara Libre / Matriz de Vista (LookAt)
// ============================================================================
// Convencion del motor: Mano derecha (+X derecha, +Y adelante, +Z arriba).
// Para una camara mirando de 'eye' hacia 'target':
//   forward = normalize(target - eye)
//   right   = normalize(cross(forward, up))
//   trueUp  = cross(right, forward)
// Matriz de vista = R^T * T(-eye)
[[nodiscard]] inline Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up = Vec3{0.0f, 0.0f, 1.0f}) noexcept {
    const Vec3 forward = normalize(target - eye);
    const Vec3 right   = normalize(cross(forward, up));
    const Vec3 trueUp  = cross(right, forward);

    Mat4 v{};
    // Fila 0: eje X de camara (derecha)
    v.m[0][0] = right.x;
    v.m[0][1] = right.y;
    v.m[0][2] = right.z;
    v.m[0][3] = -dot(right, eye);

    // Fila 1: eje Z de camara (arriba en pantalla)
    v.m[1][0] = trueUp.x;
    v.m[1][1] = trueUp.y;
    v.m[1][2] = trueUp.z;
    v.m[1][3] = -dot(trueUp, eye);

    // Fila 2: eje hacia adelante (profundidad de vista)
    v.m[2][0] = forward.x;
    v.m[2][1] = forward.y;
    v.m[2][2] = forward.z;
    v.m[2][3] = -dot(forward, eye);

    v.m[3][3] = 1.0f;
    return v;
}

// ============================================================================
// Tarea 4: Proyeccion en Perspectiva
// ============================================================================
// Mapea la piramide de vision (frustum) al espacio de recorte (Clip Space).
// Z-Buffer estandar del motor: rango [0.0f, 1.0f], donde 0 es near y 1 es far.
// Parámetros:
//   fovRad: campo de vision vertical/diagonal en radianes
//   aspect: relacion de aspecto (ancho / alto de pantalla)
//   nearPlane: distancia al plano cercano (> 0)
//   farPlane: distancia al plano lejano (> nearPlane)
[[nodiscard]] inline Mat4 perspective(float fovRad, float aspect, float nearPlane, float farPlane) noexcept {
    const float tanHalfFov = std::tan(fovRad * 0.5f);
    const float f = 1.0f / tanHalfFov;
    const float range = farPlane - nearPlane;

    Mat4 p{};
    p.m[0][0] = f / aspect;
    p.m[1][1] = f;
    // Mapeo de profundidad a [0, 1] respetando el Z-buffer
    p.m[2][2] = farPlane / range;
    p.m[2][3] = -(farPlane * nearPlane) / range;
    // Guarda la profundidad en w para la division de perspectiva posterior
    p.m[3][2] = 1.0f;
    p.m[3][3] = 0.0f;
    return p;
}

// Representa una transformacion local completa de entidad (Modelo -> Mundo)
struct Transform {
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 rotation{0.0f, 0.0f, 0.0f}; // pitch (X), yaw (Z), roll (Y) en radianes
    Vec3 scale{1.0f, 1.0f, 1.0f};

    [[nodiscard]] Mat4 toMatrix() const noexcept {
        return translation(position) *
               rotationZ(rotation.z) *
               rotationX(rotation.x) *
               rotationY(rotation.y) *
               scaling(scale);
    }
};

}  // namespace ast

// Responsable: Christian | Base: MaxAl
