#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "geometry/mesh.hpp"
#include "math/camera.hpp"
#include "math/clipping.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

namespace ast {

// Textura 2D pixel art en CPU (formato RGBA8888 compatible con Framebuffer).
struct SpriteTexture {
    int width = 0;
    int height = 0;
    std::vector<Color> pixels;

    [[nodiscard]] Color sampleNearest(float u, float v) const noexcept {
        if (width <= 0 || height <= 0 || pixels.empty()) {
            return Color{255, 0, 255, 255};
        }
        const float uc = std::clamp(u, 0.0f, 0.9999f);
        const float vc = std::clamp(v, 0.0f, 0.9999f);
        const int tx = static_cast<int>(uc * static_cast<float>(width));
        const int ty = static_cast<int>(vc * static_cast<float>(height));
        return pixels[static_cast<std::size_t>(ty) * static_cast<std::size_t>(width) +
                      static_cast<std::size_t>(tx)];
    }

    // Genera un sprite pixel art procedural 16x16 (orbe de energia/alien) para pruebas sin assets externos.
    [[nodiscard]] static SpriteTexture createTestOrbSprite(
        Color coreColor = Color{110, 245, 255, 255},
        Color rimColor  = Color{35, 110, 220, 255})
    {
        SpriteTexture tex;
        tex.width = 16;
        tex.height = 16;
        tex.pixels.resize(16 * 16, Color{0, 0, 0, 0});

        constexpr float cx = 7.5f;
        constexpr float cy = 7.5f;
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) {
                const float dx = static_cast<float>(x) - cx;
                const float dy = static_cast<float>(y) - cy;
                const float dist = std::sqrt(dx * dx + dy * dy);

                if (dist <= 3.5f) {
                    tex.pixels[y * 16 + x] = coreColor;
                } else if (dist <= 6.2f) {
                    tex.pixels[y * 16 + x] = rimColor;
                } else if (dist <= 7.2f && ((x + y) % 2 == 0)) {
                    tex.pixels[y * 16 + x] = Color{255, 255, 255, 255};
                }
            }
        }
        return tex;
    }
};

// Entidad 2D embebida en espacio 3D (+X derecha, +Y adelante, +Z arriba).
struct Billboard {
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec2 size{2.0f, 2.0f};  // {ancho, alto} en unidades del mundo
    const SpriteTexture* texture = nullptr;
    Color tint{255, 255, 255, 255};
    bool active = true;
};

struct BillboardQuad {
    std::array<Vertex, 4> vertices{};
    static constexpr std::array<std::uint32_t, 6> kIndices{0, 1, 2, 0, 2, 3};
};

// Construye los 4 vertices CCW del quad usando los ejes ortonormales de ast::Camera.
// Garantiza orientacion esferica perfecta sin bloqueo gimbal.
[[nodiscard]] inline BillboardQuad buildSphericalBillboardQuad(
    const Billboard& bb,
    const Camera& camera) noexcept
{
    const Vec3 right = camera.right();
    const Vec3 up    = camera.up();
    const Vec3 normal = -camera.forward();

    const float halfW = bb.size.x * 0.5f;
    const float halfH = bb.size.y * 0.5f;

    BillboardQuad quad{};
    // Orden CCW visto desde la camara:
    // 0: abajo-izq | 1: abajo-der | 2: arriba-der | 3: arriba-izq
    quad.vertices[0] = Vertex{bb.position - right * halfW - up * halfH, normal, Vec2{0.0f, 1.0f}};
    quad.vertices[1] = Vertex{bb.position + right * halfW - up * halfH, normal, Vec2{1.0f, 1.0f}};
    quad.vertices[2] = Vertex{bb.position + right * halfW + up * halfH, normal, Vec2{1.0f, 0.0f}};
    quad.vertices[3] = Vertex{bb.position - right * halfW + up * halfH, normal, Vec2{0.0f, 0.0f}};
    return quad;
}

// Variante alternativa usando unicamente la posicion de la camara (con +Z arriba).
[[nodiscard]] inline BillboardQuad buildSphericalBillboardQuadFromPos(
    const Billboard& bb,
    const Vec3& cameraPos) noexcept
{
    Vec3 look = cameraPos - bb.position;
    if (magnitudeSq(look) < 1e-8f) {
        look = Vec3{0.0f, -1.0f, 0.0f};
    } else {
        look = normalize(look);
    }

    // Eje vertical del motor: +Z arriba (con respaldo +Y si mira verticalmente)
    Vec3 worldUp{0.0f, 0.0f, 1.0f};
    Vec3 right = cross(worldUp, look);
    if (magnitudeSq(right) < 1e-6f) {
        right = cross(Vec3{0.0f, 1.0f, 0.0f}, look);
    }
    right = normalize(right);
    const Vec3 up = cross(look, right);

    const float halfW = bb.size.x * 0.5f;
    const float halfH = bb.size.y * 0.5f;

    BillboardQuad quad{};
    quad.vertices[0] = Vertex{bb.position - right * halfW - up * halfH, look, Vec2{0.0f, 1.0f}};
    quad.vertices[1] = Vertex{bb.position + right * halfW - up * halfH, look, Vec2{1.0f, 1.0f}};
    quad.vertices[2] = Vertex{bb.position + right * halfW + up * halfH, look, Vec2{1.0f, 0.0f}};
    quad.vertices[3] = Vertex{bb.position - right * halfW + up * halfH, look, Vec2{0.0f, 0.0f}};
    return quad;
}

// Rasterizador por software con Z-Buffer y Alpha Testing para billboards.
// Utiliza el pipeline oficial de Christian (ViewProjection -> clipTriangleNear -> clipToScreen).
inline void renderBillboardToFramebuffer(
    Framebuffer& fb,
    const Billboard& bb,
    const Camera& camera) noexcept
{
    if (!bb.active || bb.texture == nullptr) {
        return;
    }

    const BillboardQuad quad = buildSphericalBillboardQuad(bb, camera);
    const Mat4 vp = camera.viewProjectionMatrix();

    std::array<ClipVertex, 4> clipVerts{};
    for (int i = 0; i < 4; ++i) {
        clipVerts[i].position = vp * toVec4(quad.vertices[i].position, 1.0f);
        clipVerts[i].normal   = quad.vertices[i].normal;
        clipVerts[i].uv       = quad.vertices[i].uv;
    }

    const auto edgeFunc = [](float ax, float ay, float bx, float by, float px, float py) noexcept {
        return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
    };

    for (int t = 0; t < 2; ++t) {
        const std::uint32_t i0 = BillboardQuad::kIndices[t * 3 + 0];
        const std::uint32_t i1 = BillboardQuad::kIndices[t * 3 + 1];
        const std::uint32_t i2 = BillboardQuad::kIndices[t * 3 + 2];

        ClipVertex clipped[6];
        const int numTris = clipTriangleNear(clipVerts[i0], clipVerts[i1], clipVerts[i2], clipped, 0.1f);

        for (int c = 0; c < numTris; ++c) {
            const ScreenVertex s0 = clipToScreen(clipped[c * 3 + 0], fb.width, fb.height);
            const ScreenVertex s1 = clipToScreen(clipped[c * 3 + 1], fb.width, fb.height);
            const ScreenVertex s2 = clipToScreen(clipped[c * 3 + 2], fb.width, fb.height);

            const float area = edgeFunc(s0.x, s0.y, s1.x, s1.y, s2.x, s2.y);
            if (std::fabs(area) < 1e-5f) {
                continue;
            }
            const float invArea = 1.0f / area;

            const int minX = std::max(0, static_cast<int>(std::floor(std::min({s0.x, s1.x, s2.x}))));
            const int maxX = std::min(fb.width - 1, static_cast<int>(std::ceil(std::max({s0.x, s1.x, s2.x}))));
            const int minY = std::max(0, static_cast<int>(std::floor(std::min({s0.y, s1.y, s2.y}))));
            const int maxY = std::min(fb.height - 1, static_cast<int>(std::ceil(std::max({s0.y, s1.y, s2.y}))));

            for (int y = minY; y <= maxY; ++y) {
                for (int x = minX; x <= maxX; ++x) {
                    const float px = static_cast<float>(x) + 0.5f;
                    const float py = static_cast<float>(y) + 0.5f;

                    float w0 = edgeFunc(s1.x, s1.y, s2.x, s2.y, px, py) * invArea;
                    float w1 = edgeFunc(s2.x, s2.y, s0.x, s0.y, px, py) * invArea;
                    float w2 = edgeFunc(s0.x, s0.y, s1.x, s1.y, px, py) * invArea;

                    if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) {
                        continue;
                    }

                    // Profundidad normalizada [0, 1]
                    const float z = w0 * s0.z + w1 * s1.z + w2 * s2.z;
                    if (z < 0.0f || z > 1.0f) {
                        continue;
                    }

                    const std::size_t idx = fb.pixelIndex(x, y);
                    if (z >= fb.depth[idx]) {
                        continue;
                    }

                    // Interpolacion UV con correccion de perspectiva (1/w)
                    const float invW = w0 * s0.invW + w1 * s1.invW + w2 * s2.invW;
                    const float w = (invW != 0.0f) ? (1.0f / invW) : 1.0f;
                    const float u = (w0 * s0.uv.x * s0.invW + w1 * s1.uv.x * s1.invW + w2 * s2.uv.x * s2.invW) * w;
                    const float v = (w0 * s0.uv.y * s0.invW + w1 * s1.uv.y * s1.invW + w2 * s2.uv.y * s2.invW) * w;

                    Color texel = bb.texture->sampleNearest(u, v);
                    // Alpha testing: descartar pixeles transparentes sin ensuciar el Z-Buffer
                    if (texel.a < 128) {
                        continue;
                    }

                    texel.r = static_cast<std::uint8_t>((static_cast<int>(texel.r) * bb.tint.r) / 255);
                    texel.g = static_cast<std::uint8_t>((static_cast<int>(texel.g) * bb.tint.g) / 255);
                    texel.b = static_cast<std::uint8_t>((static_cast<int>(texel.b) * bb.tint.b) / 255);

                    fb.depth[idx] = z;
                    fb.color[idx] = texel;
                }
            }
        }
    }
}

}  // namespace ast

// Responsable: Gabo | Agente: Gemini | Fecha: 2026-12-06 02:47:00 -05:00