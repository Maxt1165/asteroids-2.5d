#pragma once

#include <algorithm>
#include <cmath>

#include "math/vec.hpp"

namespace ast {

// Esfera envolvente en coordenadas del motor (+X derecha, +Y adelante, +Z arriba).
struct BoundingSphere {
    Vec3 center{};
    float radius = 0.0f;
};

// Caja envolvente alineada a los ejes (AABB) para limites del sector o naves.
struct AABB {
    Vec3 min{};
    Vec3 max{};
};

// Deteccion de colision Esfera vs. Esfera sin raiz cuadrada (O(1)).
[[nodiscard]] constexpr bool checkSphereSphere(
    const BoundingSphere& a,
    const BoundingSphere& b) noexcept
{
    const float rSum = a.radius + b.radius;
    if (rSum < 0.0f) {
        return false;
    }
    return magnitudeSq(a.center - b.center) <= (rSum * rSum);
}

// Deteccion de colision Esfera vs. AABB (util para rebote o conteo contra barreras del sector).
[[nodiscard]] inline bool checkSphereAABB(
    const BoundingSphere& sphere,
    const AABB& box) noexcept
{
    const Vec3 closest{
        std::clamp(sphere.center.x, box.min.x, box.max.x),
        std::clamp(sphere.center.y, box.min.y, box.max.y),
        std::clamp(sphere.center.z, box.min.z, box.max.z)
    };
    return magnitudeSq(sphere.center - closest) <= (sphere.radius * sphere.radius);
}

// Calcula el vector de separacion minima para sacar 'movable' de 'obstacle'
// cuando dos esferas se solapan. Retorna {0,0,0} si no hay colision.
[[nodiscard]] inline Vec3 computeSpherePushOut(
    const BoundingSphere& movable,
    const BoundingSphere& obstacle) noexcept
{
    const Vec3 diff = movable.center - obstacle.center;
    const float distSq = magnitudeSq(diff);
    const float rSum = movable.radius + obstacle.radius;

    if (distSq >= rSum * rSum) {
        return Vec3{0.0f, 0.0f, 0.0f};
    }

    const float dist = std::sqrt(distSq);
    if (dist < 1e-5f) {
        // Centros coincidentes: empujar en +Y por defecto
        return Vec3{0.0f, rSum, 0.0f};
    }

    const float penetration = rSum - dist;
    return (diff / dist) * penetration;
}

// Calcula el impulso radial emitido al destruir un asteroide (GDD seccion 3.4).
[[nodiscard]] inline Vec3 computeRadialExplosionImpulse(
    const Vec3& explosionCenter,
    const Vec3& targetPos,
    float maxRadius,
    float maxImpulse) noexcept
{
    const Vec3 diff = targetPos - explosionCenter;
    const float distSq = magnitudeSq(diff);
    if (distSq <= 1e-6f || distSq >= maxRadius * maxRadius) {
        return Vec3{0.0f, 0.0f, 0.0f};
    }

    const float dist = std::sqrt(distSq);
    const float falloff = 1.0f - (dist / maxRadius);
    return (diff / dist) * (maxImpulse * falloff);
}

}  // namespace ast

// Responsable: Gabo | Agente: Gemini | Fecha: 2026-12-06 02:47:00 -05:00