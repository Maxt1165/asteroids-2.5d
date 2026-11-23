#pragma once

#include <cmath>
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

// ============================================================================
// Vec2 — Vector de 2 componentes
// ============================================================================
// Se usa para coordenadas UV de texturas y posiciones 2D en pantalla.

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr bool operator==(const Vec2&) const = default;

    // --- Suma: (a.x+b.x, a.y+b.y) ---
    // Combina dos vectores componente a componente.
    [[nodiscard]] constexpr Vec2 operator+(const Vec2& b) const noexcept {
        return {x + b.x, y + b.y};
    }

    // --- Resta: (a.x-b.x, a.y-b.y) ---
    // La diferencia entre dos puntos te da la direccion de uno al otro.
    [[nodiscard]] constexpr Vec2 operator-(const Vec2& b) const noexcept {
        return {x - b.x, y - b.y};
    }

    // --- Multiplicacion por escalar: escala el vector sin cambiar su direccion ---
    // Ejemplo: Vec2{1,2} * 3 = Vec2{3,6}
    [[nodiscard]] constexpr Vec2 operator*(float s) const noexcept {
        return {x * s, y * s};
    }

    // --- Division por escalar: reduce la magnitud ---
    [[nodiscard]] constexpr Vec2 operator/(float s) const noexcept {
        return {x / s, y / s};
    }

    // --- Negacion: invierte la direccion del vector ---
    [[nodiscard]] constexpr Vec2 operator-() const noexcept {
        return {-x, -y};
    }

    // --- Asignacion compuesta: modifica el vector in-place ---
    constexpr Vec2& operator+=(const Vec2& b) noexcept { x += b.x; y += b.y; return *this; }
    constexpr Vec2& operator-=(const Vec2& b) noexcept { x -= b.x; y -= b.y; return *this; }
    constexpr Vec2& operator*=(float s) noexcept { x *= s; y *= s; return *this; }
    constexpr Vec2& operator/=(float s) noexcept { x /= s; y /= s; return *this; }
};

// --- Producto punto (dot product) ---
// Mide cuanto "apuntan en la misma direccion" dos vectores.
// Si el resultado es 0, son perpendiculares. Si es negativo, apuntan en sentidos opuestos.
// Formula: a.x*b.x + a.y*b.y
[[nodiscard]] constexpr float dot(const Vec2& a, const Vec2& b) noexcept {
    return a.x * b.x + a.y * b.y;
}

// --- Magnitud (longitud) del vector ---
// Es la distancia desde el origen hasta la punta del vector.
// Formula: sqrt(x^2 + y^2)  (teorema de Pitagoras)
[[nodiscard]] inline float magnitude(const Vec2& v) noexcept {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

// --- Magnitud al cuadrado ---
// Util para comparar distancias sin pagar el costo de sqrt.
// Si solo necesitas saber "cual es mas largo", compara magnitudes al cuadrado.
[[nodiscard]] constexpr float magnitudeSq(const Vec2& v) noexcept {
    return v.x * v.x + v.y * v.y;
}

// --- Normalizar: convierte el vector a longitud 1 (vector unitario) ---
// Mantiene la direccion pero fija la magnitud en 1.
// Un vector de magnitud 0 se devuelve sin cambios para evitar division por cero.
[[nodiscard]] inline Vec2 normalize(const Vec2& v) noexcept {
    const float len = magnitude(v);
    if (len == 0.0f) return v;
    return v / len;
}

// Permite escribir 2.0f * vec ademas de vec * 2.0f
[[nodiscard]] constexpr Vec2 operator*(float s, const Vec2& v) noexcept {
    return v * s;
}

// ============================================================================
// Vec3 — Vector de 3 componentes
// ============================================================================
// El vector mas importante del motor. Representa posiciones en el mundo 3D,
// direcciones, normales de superficies, colores RGB, etc.
// Recuerda: +X derecha, +Y adelante, +Z arriba.

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr bool operator==(const Vec3&) const = default;

    [[nodiscard]] constexpr Vec3 operator+(const Vec3& b) const noexcept {
        return {x + b.x, y + b.y, z + b.z};
    }

    [[nodiscard]] constexpr Vec3 operator-(const Vec3& b) const noexcept {
        return {x - b.x, y - b.y, z - b.z};
    }

    [[nodiscard]] constexpr Vec3 operator*(float s) const noexcept {
        return {x * s, y * s, z * s};
    }

    [[nodiscard]] constexpr Vec3 operator/(float s) const noexcept {
        return {x / s, y / s, z / s};
    }

    [[nodiscard]] constexpr Vec3 operator-() const noexcept {
        return {-x, -y, -z};
    }

    constexpr Vec3& operator+=(const Vec3& b) noexcept { x += b.x; y += b.y; z += b.z; return *this; }
    constexpr Vec3& operator-=(const Vec3& b) noexcept { x -= b.x; y -= b.y; z -= b.z; return *this; }
    constexpr Vec3& operator*=(float s) noexcept { x *= s; y *= s; z *= s; return *this; }
    constexpr Vec3& operator/=(float s) noexcept { x /= s; y /= s; z /= s; return *this; }
};

// --- Producto punto en 3D ---
// Misma idea que en 2D pero con 3 componentes.
// Uso critico: iluminacion (dot entre normal y direccion de luz).
[[nodiscard]] constexpr float dot(const Vec3& a, const Vec3& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// --- Producto cruz (cross product) ---
// SOLO existe en 3D. Devuelve un vector PERPENDICULAR a los dos dados.
// Se usa para calcular normales de superficies:
//   normal = cross(B - A, C - A)   (con vertices A, B, C en orden CCW)
//
// Formula:
//   result.x = a.y*b.z - a.z*b.y
//   result.y = a.z*b.x - a.x*b.z
//   result.z = a.x*b.y - a.y*b.x
//
// IMPORTANTE: el orden importa! cross(a, b) = -cross(b, a)
[[nodiscard]] constexpr Vec3 cross(const Vec3& a, const Vec3& b) noexcept {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
    };
}

[[nodiscard]] inline float magnitude(const Vec3& v) noexcept {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

[[nodiscard]] constexpr float magnitudeSq(const Vec3& v) noexcept {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

[[nodiscard]] inline Vec3 normalize(const Vec3& v) noexcept {
    const float len = magnitude(v);
    if (len == 0.0f) return v;
    return v / len;
}

[[nodiscard]] constexpr Vec3 operator*(float s, const Vec3& v) noexcept {
    return v * s;
}

// ============================================================================
// Vec4 — Vector de 4 componentes (coordenadas homogeneas)
// ============================================================================
// Se usa para multiplicar vertices por matrices 4x4.
// El componente 'w' es clave:
//   w = 1.0  → es un PUNTO en el espacio (le afecta la traslacion)
//   w = 0.0  → es una DIRECCION (no le afecta la traslacion)
// Despues de la proyeccion perspectiva, se divide x/w, y/w, z/w para obtener
// las coordenadas finales en pantalla (division perspectiva).

struct Vec4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    constexpr bool operator==(const Vec4&) const = default;

    [[nodiscard]] constexpr Vec4 operator+(const Vec4& b) const noexcept {
        return {x + b.x, y + b.y, z + b.z, w + b.w};
    }

    [[nodiscard]] constexpr Vec4 operator-(const Vec4& b) const noexcept {
        return {x - b.x, y - b.y, z - b.z, w - b.w};
    }

    [[nodiscard]] constexpr Vec4 operator*(float s) const noexcept {
        return {x * s, y * s, z * s, w * s};
    }

    [[nodiscard]] constexpr Vec4 operator/(float s) const noexcept {
        return {x / s, y / s, z / s, w / s};
    }

    [[nodiscard]] constexpr Vec4 operator-() const noexcept {
        return {-x, -y, -z, -w};
    }

    constexpr Vec4& operator+=(const Vec4& b) noexcept { x += b.x; y += b.y; z += b.z; w += b.w; return *this; }
    constexpr Vec4& operator-=(const Vec4& b) noexcept { x -= b.x; y -= b.y; z -= b.z; w -= b.w; return *this; }
    constexpr Vec4& operator*=(float s) noexcept { x *= s; y *= s; z *= s; w *= s; return *this; }
    constexpr Vec4& operator/=(float s) noexcept { x /= s; y /= s; z /= s; w /= s; return *this; }
};

[[nodiscard]] constexpr float dot(const Vec4& a, const Vec4& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

[[nodiscard]] inline float magnitude(const Vec4& v) noexcept {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
}

[[nodiscard]] constexpr float magnitudeSq(const Vec4& v) noexcept {
    return v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w;
}

[[nodiscard]] inline Vec4 normalize(const Vec4& v) noexcept {
    const float len = magnitude(v);
    if (len == 0.0f) return v;
    return v / len;
}

[[nodiscard]] constexpr Vec4 operator*(float s, const Vec4& v) noexcept {
    return v * s;
}

// --- Conversiones entre Vec3 y Vec4 ---
// Para pasar un punto 3D al sistema de matrices (w=1) y de vuelta.

[[nodiscard]] constexpr Vec4 toVec4(const Vec3& v, float w) noexcept {
    return {v.x, v.y, v.z, w};
}

[[nodiscard]] constexpr Vec3 toVec3(const Vec4& v) noexcept {
    return {v.x, v.y, v.z};
}

// --- Interpolacion lineal (lerp) ---
// Formula: a + (b - a) * t = a * (1 - t) + b * t
[[nodiscard]] constexpr float lerp(float a, float b, float t) noexcept {
    return a + (b - a) * t;
}

[[nodiscard]] constexpr Vec2 lerp(const Vec2& a, const Vec2& b, float t) noexcept {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)};
}

[[nodiscard]] constexpr Vec3 lerp(const Vec3& a, const Vec3& b, float t) noexcept {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t)};
}

[[nodiscard]] constexpr Vec4 lerp(const Vec4& a, const Vec4& b, float t) noexcept {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t), lerp(a.w, b.w, t)};
}

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
