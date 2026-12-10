#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

#include "geometry/mesh.hpp"
#include "math/camera.hpp"
#include "math/clipping.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

namespace ast {

struct Texture {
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

    [[nodiscard]] static Texture createCheckerboard(
        int texWidth = 32,
        int texHeight = 32,
        int cellSize = 4,
        Color colorA = Color{235, 235, 240, 255},
        Color colorB = Color{55, 130, 210, 255});
};

struct RenderMaterial {
    Color baseColor{210, 215, 225, 255};
    const Texture* texture = nullptr;  // nullptr = relleno solido
    float ambient = 0.22f;
    float diffuse = 0.78f;
    bool wireframe = false;
    bool backFaceCulling = true;
    bool flatShading = true;
    bool alphaTest = false;
    std::uint8_t alphaCutoff = 128;
};


void rasterizeTriangle(
    Framebuffer& fb,
    const ScreenVertex& v0,
    const ScreenVertex& v1,
    const ScreenVertex& v2,
    const RenderMaterial& material,
    const Vec3& lightDir,
    float flatIntensity = -1.0f,
    bool cullScreenBackFace = false) noexcept;

void rasterizePolygon(
    Framebuffer& fb,
    const std::vector<ScreenVertex>& polygon,
    const RenderMaterial& material,
    const Vec3& lightDir,
    bool cullScreenBackFace = false) noexcept;


void renderMesh(
    Framebuffer& fb,
    const Mesh& mesh,
    const Mat4& model,
    const Camera& camera,
    const Vec3& lightDir,
    const RenderMaterial& material = RenderMaterial{}) noexcept;

} 

