#include "geometry/asteroid_generator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ast {
namespace {

[[nodiscard]] Vec3 normalizeUnit(double x, double y, double z) {
    const double len = std::hypot(x, y, z);
    if (!std::isfinite(len) || len == 0.0) {
        return Vec3{0.0f, 0.0f, 1.0f};
    }
    return Vec3{
        static_cast<float>(x / len),
        static_cast<float>(y / len),
        static_cast<float>(z / len),
    };
}

[[nodiscard]] float dotProduct(const Vec3& a, const Vec3& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

struct Icosphere42 {
    std::vector<Vec3> unitVertices;
    std::vector<std::array<std::uint32_t, 3>> triangles;
};

[[nodiscard]] const Icosphere42& getBaseIcosphere42() {
    static const Icosphere42 sphere = []() {
        const double t = (1.0 + std::sqrt(5.0)) * 0.5;

        std::vector<Vec3> verts = {
            normalizeUnit(-1.0,  t,  0.0), normalizeUnit( 1.0,  t,  0.0),
            normalizeUnit(-1.0, -t,  0.0), normalizeUnit( 1.0, -t,  0.0),
            normalizeUnit( 0.0, -1.0,  t), normalizeUnit( 0.0,  1.0,  t),
            normalizeUnit( 0.0, -1.0, -t), normalizeUnit( 0.0,  1.0, -t),
            normalizeUnit( t,  0.0, -1.0), normalizeUnit( t,  0.0,  1.0),
            normalizeUnit(-t,  0.0, -1.0), normalizeUnit(-t,  0.0,  1.0),
        };

        const std::vector<std::array<std::uint32_t, 3>> baseTris = {
            {0, 11, 5},  {0, 5, 1},   {0, 1, 7},   {0, 7, 10},  {0, 10, 11},
            {1, 5, 9},   {5, 11, 4},  {11, 10, 2}, {10, 7, 6},  {7, 1, 8},
            {3, 9, 4},   {3, 4, 2},   {3, 2, 6},   {3, 6, 8},   {3, 8, 9},
            {4, 9, 5},   {2, 4, 11},  {6, 2, 10},  {8, 6, 7},   {9, 8, 1},
        };

        std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> midpointCache;
        auto getMidpoint = [&](std::uint32_t a, std::uint32_t b) -> std::uint32_t {
            const auto key = (a < b) ? std::make_pair(a, b) : std::make_pair(b, a);
            const auto it = midpointCache.find(key);
            if (it != midpointCache.end()) {
                return it->second;
            }
            const Vec3& va = verts[a];
            const Vec3& vb = verts[b];
            const Vec3 mid = normalizeUnit(
                (static_cast<double>(va.x) + vb.x) * 0.5,
                (static_cast<double>(va.y) + vb.y) * 0.5,
                (static_cast<double>(va.z) + vb.z) * 0.5);
            const auto idx = static_cast<std::uint32_t>(verts.size());
            verts.push_back(mid);
            midpointCache.emplace(key, idx);
            return idx;
        };

        std::vector<std::array<std::uint32_t, 3>> subdivided;
        subdivided.reserve(baseTris.size() * 4);
        for (const auto& tri : baseTris) {
            const std::uint32_t m01 = getMidpoint(tri[0], tri[1]);
            const std::uint32_t m12 = getMidpoint(tri[1], tri[2]);
            const std::uint32_t m20 = getMidpoint(tri[2], tri[0]);

            subdivided.push_back({tri[0], m01, m20});
            subdivided.push_back({tri[1], m12, m01});
            subdivided.push_back({tri[2], m20, m12});
            subdivided.push_back({m01, m12, m20});
        }

        return Icosphere42{std::move(verts), std::move(subdivided)};
    }();
    return sphere;
}

void appendFlatTriangle(Mesh& mesh, const Vec3& a, const Vec3& b, const Vec3& c) {
    const double abX = static_cast<double>(b.x) - a.x;
    const double abY = static_cast<double>(b.y) - a.y;
    const double abZ = static_cast<double>(b.z) - a.z;
    const double acX = static_cast<double>(c.x) - a.x;
    const double acY = static_cast<double>(c.y) - a.y;
    const double acZ = static_cast<double>(c.z) - a.z;

    const double nx = abY * acZ - abZ * acY;
    const double ny = abZ * acX - abX * acZ;
    const double nz = abX * acY - abY * acX;
    const Vec3 normal = normalizeUnit(nx, ny, nz);

    const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    mesh.vertices.push_back(Vertex{a, normal, Vec2{0.0f, 0.0f}});
    mesh.vertices.push_back(Vertex{b, normal, Vec2{1.0f, 0.0f}});
    mesh.vertices.push_back(Vertex{c, normal, Vec2{0.5f, 1.0f}});
    mesh.indices.push_back(base);
    mesh.indices.push_back(base + 1);
    mesh.indices.push_back(base + 2);
}

}  // namespace

Mesh generateProceduralAsteroid(const AsteroidParams& params) {
    if (!std::isfinite(params.radius) || params.radius <= 0.0f) {
        throw std::invalid_argument("AsteroidParams::radius debe ser positivo y finito.");
    }
    if (params.deformPoints < 0) {
        throw std::invalid_argument("AsteroidParams::deformPoints no puede ser negativo.");
    }
    if (!std::isfinite(params.weight) || params.weight < 0.0f) {
        throw std::invalid_argument("AsteroidParams::weight no puede ser negativo.");
    }
    if (!std::isfinite(params.falloffPower) || params.falloffPower <= 0.0f) {
        throw std::invalid_argument("AsteroidParams::falloffPower debe ser positivo.");
    }

    const std::uint32_t actualSeed = (params.seed != 0) ? params.seed : std::random_device{}();
    std::mt19937 rng(actualSeed);

    const float coordLimit = std::max(1.0f, params.radius - 1.0f);
    std::uniform_real_distribution<float> coordDist(-coordLimit, coordLimit);
    std::uniform_real_distribution<float> magDist(0.45f, 1.0f);
    std::bernoulli_distribution signBit(0.5);

    struct DeformPoint {
        Vec3 dir;
        float strength;
    };

    std::vector<DeformPoint> points;
    points.reserve(static_cast<std::size_t>(params.deformPoints));
    for (int i = 0; i < params.deformPoints; ++i) {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        double len = 0.0;
        do {
            x = static_cast<double>(coordDist(rng));
            y = static_cast<double>(coordDist(rng));
            z = static_cast<double>(coordDist(rng));
            len = std::hypot(x, y, z);
        } while (len < 1e-6);

        const float signedStrength = (signBit(rng) ? 1.0f : -1.0f) * magDist(rng);
        points.push_back(DeformPoint{
            Vec3{static_cast<float>(x / len), static_cast<float>(y / len), static_cast<float>(z / len)},
            signedStrength,
        });
    }

    const auto& sphere = getBaseIcosphere42();
    const float deltaMax = 0.65f * (params.weight / 5.0f) * params.radius;
    const float minRadius = 0.2f * params.radius;

    std::vector<Vec3> deformedPositions;
    deformedPositions.reserve(sphere.unitVertices.size());

    for (const Vec3& unitV : sphere.unitVertices) {
        float offset = 0.0f;
        for (const DeformPoint& pt : points) {
            const float alignment = std::max(0.0f, dotProduct(unitV, pt.dir));
            if (alignment > 0.0f) {
                offset += pt.strength * deltaMax * std::pow(alignment, params.falloffPower);
            }
        }
        const float finalRadius = std::max(minRadius, params.radius + offset);
        deformedPositions.push_back(Vec3{
            unitV.x * finalRadius,
            unitV.y * finalRadius,
            unitV.z * finalRadius,
        });
    }

    Mesh mesh;
    mesh.vertices.reserve(sphere.triangles.size() * 3);
    mesh.indices.reserve(sphere.triangles.size() * 3);
    for (const auto& tri : sphere.triangles) {
        appendFlatTriangle(
            mesh,
            deformedPositions[tri[0]],
            deformedPositions[tri[1]],
            deformedPositions[tri[2]]);
    }
    return mesh;
}

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:29:00 -05:00
