#pragma once

#include <array>
#include <cmath>

#include "math/camera.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"

namespace ast {

// ============================================================================
// Frustum — Extraccion de 6 Planos y Frustum Culling por Esfera
// ============================================================================
// Descarta entidades (asteroides, enemigos, proyectiles) fuera del volumen
// visible de la camara antes de enviarlas al rasterizador.

// Plano en 3D definido por: dot(normal, P) + d = 0.
// Por convencion del frustum, 'normal' es unitaria y apunta hacia el INTERIOR.
struct Plane {
    Vec3  normal{0.0f, 0.0f, 0.0f};
    float d = 0.0f;

    // Construye y normaliza un plano a partir de ax + by + cz + d = 0.
    [[nodiscard]] static inline Plane fromCoefficients(float a, float b, float c, float dCoeff) noexcept {
        const float len = std::sqrt(a * a + b * b + c * c);
        if (len <= 1e-8f) {
            return Plane{};
        }
        const float invLen = 1.0f / len;
        return Plane{
            Vec3{a * invLen, b * invLen, c * invLen},
            dCoeff * invLen
        };
    }

    // Distancia con signo desde el plano hasta un punto:
    //   > 0 : del lado interior (visible)
    //   = 0 : sobre el plano
    //   < 0 : del lado exterior (fuera)
    [[nodiscard]] constexpr float signedDistance(const Vec3& point) const noexcept {
        return dot(normal, point) + d;
    }
};

// Volumen visible compuesto por 6 planos normalizados mirando hacia adentro.
struct Frustum {
    enum PlaneIndex : int {
        Left = 0,
        Right,
        Bottom,
        Top,
        Near,
        Far
    };

    std::array<Plane, 6> planes{};

    // Extrae los 6 planos desde una matriz ViewProjection (P * V) row-major.
    // Adaptado a la convencion de perspective() del motor:
    //   -w <= x_clip <= w  (Left / Right)
    //   -w <= y_clip <= w  (Bottom / Top)
    //    0 <= z_clip <= w  (Near / Far, consistente con Z-Buffer en [0.0f, 1.0f])
    [[nodiscard]] static inline Frustum fromViewProjection(const Mat4& vp) noexcept {
        const auto row = [&vp](int r) noexcept -> Vec4 {
            return Vec4{vp.m[r][0], vp.m[r][1], vp.m[r][2], vp.m[r][3]};
        };

        const Vec4 r0 = row(0);
        const Vec4 r1 = row(1);
        const Vec4 r2 = row(2);
        const Vec4 r3 = row(3);

        const auto planeFromRow = [](const Vec4& c) noexcept -> Plane {
            return Plane::fromCoefficients(c.x, c.y, c.z, c.w);
        };

        Frustum f;
        f.planes[Left]   = planeFromRow(r3 + r0);  // x_clip >= -w_clip
        f.planes[Right]  = planeFromRow(r3 - r0);  // x_clip <=  w_clip
        f.planes[Bottom] = planeFromRow(r3 + r1);  // y_clip >= -w_clip
        f.planes[Top]    = planeFromRow(r3 - r1);  // y_clip <=  w_clip
        f.planes[Near]   = planeFromRow(r2);       // z_clip >=  0
        f.planes[Far]    = planeFromRow(r3 - r2);  // z_clip <=  w_clip
        return f;
    }

    // Atajo directo desde la camara actual.
    [[nodiscard]] static inline Frustum fromCamera(const Camera& camera) noexcept {
        return fromViewProjection(camera.viewProjectionMatrix());
    }

    // Devuelve true si la esfera (center, radius) esta total o parcialmente
    // dentro del frustum. Si esta completamente detras de algun plano, retorna false.
    [[nodiscard]] constexpr bool isSphereInFrustum(const Vec3& center, float radius) const noexcept {
        if (radius < 0.0f) {
            return false;
        }
        for (const Plane& p : planes) {
            if (p.signedDistance(center) < -radius) {
                return false;
            }
        }
        return true;
    }

    // Devuelve true si el punto esta dentro de los 6 planos del frustum.
    [[nodiscard]] constexpr bool isPointInFrustum(const Vec3& point) const noexcept {
        return isSphereInFrustum(point, 0.0f);
    }
};

}  // namespace ast

// Responsable: Christian | Agente: Antigravity | Fecha: 2026-12-10
