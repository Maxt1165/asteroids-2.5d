#include "render/rasterizer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "render/primitives.hpp"

namespace ast {

namespace {

[[nodiscard]] constexpr float edgeFunction(
    float ax,
    float ay,
    float bx,
    float by,
    float px,
    float py) noexcept
{
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}


[[nodiscard]] constexpr bool isTopLeftEdge(
    float x0,
    float y0,
    float x1,
    float y1) noexcept
{
    const float dy = y1 - y0;
    const float dx = x1 - x0;
    return (dy > 0.0f) || (dy == 0.0f && dx < 0.0f);
}

[[nodiscard]] inline Vec3 safeLightDirection(const Vec3& lightDir) noexcept {
    if (magnitudeSq(lightDir) < 1e-8f) {
        return normalize(Vec3{0.0f, -1.0f, 1.0f});
    }
    return normalize(lightDir);
}

[[nodiscard]] inline float computeLambertIntensity(
    const Vec3& normal,
    const Vec3& unitLightDir,
    float ambient,
    float diffuse) noexcept
{
    const float ndotl = std::max(0.0f, dot(normal, unitLightDir));
    return std::clamp(ambient + diffuse * ndotl, 0.0f, 1.0f);
}

[[nodiscard]] inline Color shadeColor(Color c, float intensity) noexcept {
    const float k = std::clamp(intensity, 0.0f, 1.0f);
    return Color{
        static_cast<std::uint8_t>(std::clamp(std::lround(static_cast<float>(c.r) * k), 0L, 255L)),
        static_cast<std::uint8_t>(std::clamp(std::lround(static_cast<float>(c.g) * k), 0L, 255L)),
        static_cast<std::uint8_t>(std::clamp(std::lround(static_cast<float>(c.b) * k), 0L, 255L)),
        c.a,
    };
}


struct NormalMatrix3 {
    float m[3][3] = {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
    };

    [[nodiscard]] Vec3 transform(const Vec3& n) const noexcept {
        return normalize(Vec3{
            m[0][0] * n.x + m[0][1] * n.y + m[0][2] * n.z,
            m[1][0] * n.x + m[1][1] * n.y + m[1][2] * n.z,
            m[2][0] * n.x + m[2][1] * n.y + m[2][2] * n.z,
        });
    }
};

[[nodiscard]] inline NormalMatrix3 buildNormalMatrix(const Mat4& model) noexcept {
    const float a00 = model[0][0], a01 = model[0][1], a02 = model[0][2];
    const float a10 = model[1][0], a11 = model[1][1], a12 = model[1][2];
    const float a20 = model[2][0], a21 = model[2][1], a22 = model[2][2];

    const float c00 =  (a11 * a22 - a12 * a21);
    const float c01 = -(a10 * a22 - a12 * a20);
    const float c02 =  (a10 * a21 - a11 * a20);
    const float c10 = -(a01 * a22 - a02 * a21);
    const float c11 =  (a00 * a22 - a02 * a20);
    const float c12 = -(a00 * a21 - a01 * a20);
    const float c20 =  (a01 * a12 - a02 * a11);
    const float c21 = -(a00 * a12 - a02 * a10);
    const float c22 =  (a00 * a11 - a01 * a10);

    const float det = a00 * c00 + a01 * c01 + a02 * c02;
    NormalMatrix3 nm{};
    if (std::fabs(det) < 1e-8f) {
        nm.m[0][0] = a00; nm.m[0][1] = a01; nm.m[0][2] = a02;
        nm.m[1][0] = a10; nm.m[1][1] = a11; nm.m[1][2] = a12;
        nm.m[2][0] = a20; nm.m[2][1] = a21; nm.m[2][2] = a22;
        return nm;
    }

    const float sign = (det < 0.0f) ? -1.0f : 1.0f;
    nm.m[0][0] = c00 * sign; nm.m[0][1] = c01 * sign; nm.m[0][2] = c02 * sign;
    nm.m[1][0] = c10 * sign; nm.m[1][1] = c11 * sign; nm.m[1][2] = c12 * sign;
    nm.m[2][0] = c20 * sign; nm.m[2][1] = c21 * sign; nm.m[2][2] = c22 * sign;
    return nm;
}

}  // namespace

Texture Texture::createCheckerboard(
    int texWidth,
    int texHeight,
    int cellSize,
    Color colorA,
    Color colorB)
{
    Texture tex{};
    tex.width = std::max(1, texWidth);
    tex.height = std::max(1, texHeight);
    const int step = std::max(1, cellSize);
    tex.pixels.resize(static_cast<std::size_t>(tex.width) * static_cast<std::size_t>(tex.height));

    for (int y = 0; y < tex.height; ++y) {
        for (int x = 0; x < tex.width; ++x) {
            const bool even = (((x / step) + (y / step)) % 2) == 0;
            // Marca asimetrica en la esquina superior izquierda (u ~ 0, v ~ 0) para verificar orientacion UV.
            if (x < step && y < step) {
                tex.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(tex.width) +
                           static_cast<std::size_t>(x)] = Color{240, 80, 60, 255};
            } else {
                tex.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(tex.width) +
                           static_cast<std::size_t>(x)] = even ? colorA : colorB;
            }
        }
    }
    return tex;
}

void rasterizeTriangle(
    Framebuffer& fb,
    const ScreenVertex& v0,
    const ScreenVertex& v1,
    const ScreenVertex& v2,
    const RenderMaterial& material,
    const Vec3& lightDir,
    float flatIntensity,
    bool cullScreenBackFace) noexcept
{
    if (fb.width <= 0 || fb.height <= 0) {
        return;
    }

    if (material.wireframe) {
        drawLineDepth(fb, v0.x, v0.y, v0.z, v1.x, v1.y, v1.z, material.baseColor);
        drawLineDepth(fb, v1.x, v1.y, v1.z, v2.x, v2.y, v2.z, material.baseColor);
        drawLineDepth(fb, v2.x, v2.y, v2.z, v0.x, v0.y, v0.z, material.baseColor);
        return;
    }

    ScreenVertex a = v0;
    ScreenVertex b = v1;
    ScreenVertex c = v2;

    float area = edgeFunction(a.x, a.y, b.x, b.y, c.x, c.y);
    if (cullScreenBackFace) {
        if (area <= 1e-5f) {
            return;
        }
    } else {
        if (std::fabs(area) <= 1e-5f) {
            return;
        }
        if (area < 0.0f) {
            std::swap(b, c);
            area = -area;
        }
    }

    const int minX = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
    const int maxX = std::min(fb.width - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
    const int minY = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
    const int maxY = std::min(fb.height - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));
    if (minX > maxX || minY > maxY) {
        return;
    }

    const float invArea = 1.0f / area;
    const bool topLeft0 = isTopLeftEdge(b.x, b.y, c.x, c.y);
    const bool topLeft1 = isTopLeftEdge(c.x, c.y, a.x, a.y);
    const bool topLeft2 = isTopLeftEdge(a.x, a.y, b.x, b.y);

    const Vec3 unitLight = safeLightDirection(lightDir);
    float intensityFlat = flatIntensity;
    if (material.flatShading && intensityFlat < 0.0f) {
        const Vec3 avgNormal = normalize(a.normal + b.normal + c.normal);
        intensityFlat = computeLambertIntensity(avgNormal, unitLight, material.ambient, material.diffuse);
    }

    const float u0OverW = a.uv.x * a.invW;
    const float v0OverW = a.uv.y * a.invW;
    const float u1OverW = b.uv.x * b.invW;
    const float v1OverW = b.uv.y * b.invW;
    const float u2OverW = c.uv.x * c.invW;
    const float v2OverW = c.uv.y * c.invW;

    for (int y = minY; y <= maxY; ++y) {
        const float py = static_cast<float>(y) + 0.5f;
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;

            const float e0 = edgeFunction(b.x, b.y, c.x, c.y, px, py);
            const float e1 = edgeFunction(c.x, c.y, a.x, a.y, px, py);
            const float e2 = edgeFunction(a.x, a.y, b.x, b.y, px, py);

            const bool inside0 = topLeft0 ? (e0 >= 0.0f) : (e0 > 0.0f);
            const bool inside1 = topLeft1 ? (e1 >= 0.0f) : (e1 > 0.0f);
            const bool inside2 = topLeft2 ? (e2 >= 0.0f) : (e2 > 0.0f);
            if (!inside0 || !inside1 || !inside2) {
                continue;
            }

            const float w0 = e0 * invArea;
            const float w1 = e1 * invArea;
            const float w2 = e2 * invArea;

            const float z = w0 * a.z + w1 * b.z + w2 * c.z;
            if (z < 0.0f || z > 1.0f) {
                continue;
            }

            const std::size_t idx = fb.pixelIndex(x, y);
            if (z >= fb.depth[idx]) {
                continue;
            }

            Color sampleColor = material.baseColor;
            if (material.texture != nullptr) {
                const float invW = w0 * a.invW + w1 * b.invW + w2 * c.invW;
                const float w = (invW != 0.0f) ? (1.0f / invW) : 1.0f;
                const float u = (w0 * u0OverW + w1 * u1OverW + w2 * u2OverW) * w;
                const float v = (w0 * v0OverW + w1 * v1OverW + w2 * v2OverW) * w;

                const Color texel = material.texture->sampleNearest(u, v);
                if (material.alphaTest && texel.a < material.alphaCutoff) {
                    continue;
                }

                sampleColor.r = static_cast<std::uint8_t>((static_cast<int>(texel.r) * material.baseColor.r) / 255);
                sampleColor.g = static_cast<std::uint8_t>((static_cast<int>(texel.g) * material.baseColor.g) / 255);
                sampleColor.b = static_cast<std::uint8_t>((static_cast<int>(texel.b) * material.baseColor.b) / 255);
                sampleColor.a = texel.a;
            }

            float intensity = intensityFlat;
            if (!material.flatShading) {
                const Vec3 interpNormal = normalize(
                    a.normal * (w0 * a.invW) +
                    b.normal * (w1 * b.invW) +
                    c.normal * (w2 * c.invW));
                intensity = computeLambertIntensity(interpNormal, unitLight, material.ambient, material.diffuse);
            }

            fb.depth[idx] = z;
            fb.color[idx] = shadeColor(sampleColor, intensity);
        }
    }
}

void rasterizePolygon(
    Framebuffer& fb,
    const std::vector<ScreenVertex>& polygon,
    const RenderMaterial& material,
    const Vec3& lightDir,
    bool cullScreenBackFace) noexcept
{
    if (polygon.size() < 3) {
        return;
    }

    for (std::size_t i = 1; i + 1 < polygon.size(); ++i) {
        rasterizeTriangle(
            fb,
            polygon[0],
            polygon[i],
            polygon[i + 1],
            material,
            lightDir,
            -1.0f,
            cullScreenBackFace);
    }
}

void renderMesh(
    Framebuffer& fb,
    const Mesh& mesh,
    const Mat4& model,
    const Camera& camera,
    const Vec3& lightDir,
    const RenderMaterial& material) noexcept
{
    if (fb.width <= 0 || fb.height <= 0 || mesh.vertices.empty() || mesh.indices.size() < 3) {
        return;
    }

    const Mat4 vp = camera.viewProjectionMatrix();
    const NormalMatrix3 normalMat = buildNormalMatrix(model);
    const Vec3 camPos = camera.position();
    const Vec3 unitLight = safeLightDirection(lightDir);
    const std::size_t vertexCount = mesh.vertices.size();

    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const std::uint32_t i0 = mesh.indices[i + 0];
        const std::uint32_t i1 = mesh.indices[i + 1];
        const std::uint32_t i2 = mesh.indices[i + 2];
        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount) {
            continue;
        }

        const Vertex& mv0 = mesh.vertices[i0];
        const Vertex& mv1 = mesh.vertices[i1];
        const Vertex& mv2 = mesh.vertices[i2];

        const Vec3 p0 = toVec3(model * toVec4(mv0.position, 1.0f));
        const Vec3 p1 = toVec3(model * toVec4(mv1.position, 1.0f));
        const Vec3 p2 = toVec3(model * toVec4(mv2.position, 1.0f));

        const Vec3 geoNormal = cross(p1 - p0, p2 - p0);
        if (magnitudeSq(geoNormal) < 1e-12f) {
            continue;
        }

        if (material.backFaceCulling && dot(geoNormal, camPos - p0) <= 0.0f) {
            continue;
        }

        const Vec3 n0 = normalMat.transform(mv0.normal);
        const Vec3 n1 = normalMat.transform(mv1.normal);
        const Vec3 n2 = normalMat.transform(mv2.normal);

        float flatIntensity = -1.0f;
        if (material.flatShading) {
            const Vec3 faceNormal = normalize(geoNormal);
            flatIntensity = computeLambertIntensity(faceNormal, unitLight, material.ambient, material.diffuse);
        }

        const ClipVertex cv0{vp * toVec4(p0, 1.0f), n0, mv0.uv};
        const ClipVertex cv1{vp * toVec4(p1, 1.0f), n1, mv1.uv};
        const ClipVertex cv2{vp * toVec4(p2, 1.0f), n2, mv2.uv};

        ClipVertex clipped[6];
        const int numTris = clipTriangleNear(cv0, cv1, cv2, clipped, 0.1f);

        for (int t = 0; t < numTris; ++t) {
            const ScreenVertex s0 = clipToScreen(clipped[t * 3 + 0], fb.width, fb.height);
            const ScreenVertex s1 = clipToScreen(clipped[t * 3 + 1], fb.width, fb.height);
            const ScreenVertex s2 = clipToScreen(clipped[t * 3 + 2], fb.width, fb.height);

            rasterizeTriangle(fb, s0, s1, s2, material, unitLight, flatIntensity, false);
        }
    }
}

}  

