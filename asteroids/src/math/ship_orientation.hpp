#pragma once

#include <algorithm>
#include <cmath>

#include "math/mat4.hpp"
#include "math/vec.hpp"

namespace ast {

// ============================================================================
// ShipOrientation — Utilidad de Orientacion 3D por Yaw / Pitch
// ============================================================================
// Convencion del motor (mano derecha):
//   +X: derecha | +Y: adelante | +Z: arriba
// Cuando yaw = 0 y pitch = 0:
//   forward = (0, 1, 0), right = (1, 0, 0), up = (0, 0, 1).
// Compatible con la orientacion de cabina de la nave y con Camera.

struct ShipOrientation {
    Vec3  forward{0.0f, 1.0f, 0.0f};
    Vec3  right  {1.0f, 0.0f, 0.0f};
    Vec3  up     {0.0f, 0.0f, 1.0f};
    float yaw   = 0.0f;  // giro horizontal en radianes (+yaw gira hacia +X)
    float pitch = 0.0f;  // cabeceo en radianes (+pitch eleva la proa hacia +Z)

    // Construye una base ortonormal completa a partir de yaw y pitch en radianes.
    [[nodiscard]] static inline ShipOrientation fromYawPitch(float yawRad, float pitchRad) noexcept {
        ShipOrientation o;
        o.yaw   = yawRad;
        o.pitch = pitchRad;

        const float cp = std::cos(pitchRad);
        const float sp = std::sin(pitchRad);
        const float sy = std::sin(yawRad);
        const float cy = std::cos(yawRad);

        o.forward = normalize(Vec3{sy * cp, cy * cp, sp});

        const Vec3 worldUp{0.0f, 0.0f, 1.0f};
        const Vec3 rawRight = cross(o.forward, worldUp);
        if (magnitudeSq(rawRight) > 1e-8f) {
            o.right = normalize(rawRight);
        } else {
            // Respaldo continuo en los polos (pitch = +-90 deg) sin singularidad.
            o.right = normalize(Vec3{cy, -sy, 0.0f});
        }

        o.up = normalize(cross(o.right, o.forward));
        return o;
    }

    // Construye la orientacion a partir de un vector director cualquiera.
    [[nodiscard]] static inline ShipOrientation fromDirection(const Vec3& dir) noexcept {
        if (magnitudeSq(dir) <= 1e-10f) {
            return ShipOrientation{};
        }
        const Vec3 d = normalize(dir);
        const float y = std::atan2(d.x, d.y);
        const float p = std::asin(std::clamp(d.z, -1.0f, 1.0f));
        return fromYawPitch(y, p);
    }

    // Matriz de rotacion 4x4 (row-major) que lleva ejes locales (+X,+Y,+Z)
    // a los ejes mundiales (right, forward, up).
    [[nodiscard]] constexpr Mat4 toRotationMatrix() const noexcept {
        Mat4 r = Mat4::identity();
        // Columna 0: right (+X local) | Columna 1: forward (+Y local) | Columna 2: up (+Z local)
        r.m[0][0] = right.x;    r.m[0][1] = forward.x;    r.m[0][2] = up.x;
        r.m[1][0] = right.y;    r.m[1][1] = forward.y;    r.m[1][2] = up.y;
        r.m[2][0] = right.z;    r.m[2][1] = forward.z;    r.m[2][2] = up.z;
        return r;
    }

    // Matriz Model completa: T(position) * R * S(scale).
    [[nodiscard]] constexpr Mat4 toModelMatrix(
        const Vec3& position,
        const Vec3& scale = Vec3{1.0f, 1.0f, 1.0f}) const noexcept
    {
        return T(position) * toRotationMatrix() * S(scale);
    }

    // Transforma un desplazamiento local (ej. offset de torreta) a direccion mundial.
    [[nodiscard]] constexpr Vec3 localToWorldOffset(const Vec3& localOffset) const noexcept {
        return (right * localOffset.x) + (forward * localOffset.y) + (up * localOffset.z);
    }

    // Transforma un punto local (ej. posicion de torreta) a coordenadas del mundo.
    [[nodiscard]] constexpr Vec3 localToWorldPoint(
        const Vec3& worldOrigin,
        const Vec3& localOffset) const noexcept
    {
        return worldOrigin + localToWorldOffset(localOffset);
    }
};

// Atajo directo para obtener solo la matriz de rotacion 4x4 desde yaw y pitch.
[[nodiscard]] inline Mat4 rotationFromYawPitch(float yawRad, float pitchRad) noexcept {
    return ShipOrientation::fromYawPitch(yawRad, pitchRad).toRotationMatrix();
}

}  // namespace ast

// Responsable: Christian | Agente: Antigravity | Fecha: 2026-12-10
