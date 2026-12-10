#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "math/camera.hpp"
#include "math/clipping.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

namespace ast {

inline void drawLineDDA(
    Framebuffer& fb,
    int x0,
    int y0,
    int x1,
    int y1,
    Color color) noexcept
{
    const int dx = x1 - x0;
    const int dy = y1 - y0;
    const int steps = std::max(std::abs(dx), std::abs(dy));

    if (steps == 0) {
        if (fb.inBounds(x0, y0)) {
            fb.color[fb.pixelIndex(x0, y0)] = color;
        }
        return;
    }

    const float xInc = static_cast<float>(dx) / static_cast<float>(steps);
    const float yInc = static_cast<float>(dy) / static_cast<float>(steps);
    float x = static_cast<float>(x0);
    float y = static_cast<float>(y0);

    for (int i = 0; i <= steps; ++i) {
        const int px = static_cast<int>(std::lround(x));
        const int py = static_cast<int>(std::lround(y));
        if (fb.inBounds(px, py)) {
            fb.color[fb.pixelIndex(px, py)] = color;
        }
        x += xInc;
        y += yInc;
    }
}

inline void drawLineBresenham(
    Framebuffer& fb,
    int x0,
    int y0,
    int x1,
    int y1,
    Color color) noexcept
{
    const int dx = std::abs(x1 - x0);
    const int sx = (x0 < x1) ? 1 : -1;
    const int dy = -std::abs(y1 - y0);
    const int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (true) {
        if (fb.inBounds(x0, y0)) {
            fb.color[fb.pixelIndex(x0, y0)] = color;
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}


inline void drawLineDepth(
    Framebuffer& fb,
    float x0,
    float y0,
    float z0,
    float x1,
    float y1,
    float z1,
    Color color,
    bool writeDepth = true) noexcept
{
    if (fb.width <= 0 || fb.height <= 0) {
        return;
    }

    
    float t0 = 0.0f;
    float t1 = 1.0f;
    const float dx = x1 - x0;
    const float dy = y1 - y0;

    const auto clipEdge = [&](float p, float q) noexcept -> bool {
        if (p == 0.0f) {
            return q >= 0.0f;
        }
        const float r = q / p;
        if (p < 0.0f) {
            if (r > t1) return false;
            if (r > t0) t0 = r;
        } else {
            if (r < t0) return false;
            if (r < t1) t1 = r;
        }
        return true;
    };

    const float maxX = static_cast<float>(fb.width - 1);
    const float maxY = static_cast<float>(fb.height - 1);
    if (!clipEdge(-dx, x0) || !clipEdge(dx, maxX - x0) ||
        !clipEdge(-dy, y0) || !clipEdge(dy, maxY - y0)) {
        return;
    }

    const float cx0 = x0 + t0 * dx;
    const float cy0 = y0 + t0 * dy;
    const float cz0 = z0 + t0 * (z1 - z0);
    const float cx1 = x0 + t1 * dx;
    const float cy1 = y0 + t1 * dy;
    const float cz1 = z0 + t1 * (z1 - z0);

    int ix0 = std::clamp(static_cast<int>(std::lround(cx0)), 0, fb.width - 1);
    int iy0 = std::clamp(static_cast<int>(std::lround(cy0)), 0, fb.height - 1);
    const int ix1 = std::clamp(static_cast<int>(std::lround(cx1)), 0, fb.width - 1);
    const int iy1 = std::clamp(static_cast<int>(std::lround(cy1)), 0, fb.height - 1);

    const int adx = std::abs(ix1 - ix0);
    const int sx = (ix0 < ix1) ? 1 : -1;
    const int ady = -std::abs(iy1 - iy0);
    const int sy = (iy0 < iy1) ? 1 : -1;
    int err = adx + ady;

    const int totalSteps = std::max(adx, -ady);
    int step = 0;

    while (true) {
        const float t = (totalSteps > 0)
            ? (static_cast<float>(step) / static_cast<float>(totalSteps))
            : 0.0f;
        const float z = cz0 + (cz1 - cz0) * t;

        if (fb.inBounds(ix0, iy0) && z >= 0.0f && z <= 1.0f) {
            const std::size_t idx = fb.pixelIndex(ix0, iy0);
            if (z < fb.depth[idx]) {
                if (writeDepth) {
                    fb.depth[idx] = z;
                }
                fb.color[idx] = color;
            }
        }

        if (ix0 == ix1 && iy0 == iy1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 >= ady) {
            err += ady;
            ix0 += sx;
        }
        if (e2 <= adx) {
            err += adx;
            iy0 += sy;
        }
        ++step;
    }
}


inline void renderLine3D(
    Framebuffer& fb,
    const Vec3& startWorld,
    const Vec3& endWorld,
    const Camera& camera,
    Color color,
    float nearPlane = 0.1f,
    bool writeDepth = true) noexcept
{
    if (fb.width <= 0 || fb.height <= 0) {
        return;
    }

    const Mat4 vp = camera.viewProjectionMatrix();
    Vec4 c0 = vp * toVec4(startWorld, 1.0f);
    Vec4 c1 = vp * toVec4(endWorld, 1.0f);

    const bool in0 = c0.w >= nearPlane;
    const bool in1 = c1.w >= nearPlane;
    if (!in0 && !in1) {
        return;
    }

    if (!in0) {
        const float denom = c1.w - c0.w;
        if (std::fabs(denom) < 1e-6f) return;
        const float t = (nearPlane - c0.w) / denom;
        c0 = lerp(c0, c1, t);
    } else if (!in1) {
        const float denom = c0.w - c1.w;
        if (std::fabs(denom) < 1e-6f) return;
        const float t = (nearPlane - c1.w) / denom;
        c1 = lerp(c1, c0, t);
    }

    const ScreenVertex s0 = clipToScreen(ClipVertex{c0, {}, {}}, fb.width, fb.height);
    const ScreenVertex s1 = clipToScreen(ClipVertex{c1, {}, {}}, fb.width, fb.height);
    drawLineDepth(fb, s0.x, s0.y, s0.z, s1.x, s1.y, s1.z, color, writeDepth);
}


inline void renderAABBWireframe(
    Framebuffer& fb,
    const Vec3& minCorner,
    const Vec3& maxCorner,
    const Camera& camera,
    Color color,
    float nearPlane = 0.1f) noexcept
{
    const std::array<Vec3, 8> corners{
        Vec3{minCorner.x, minCorner.y, minCorner.z},
        Vec3{maxCorner.x, minCorner.y, minCorner.z},
        Vec3{maxCorner.x, maxCorner.y, minCorner.z},
        Vec3{minCorner.x, maxCorner.y, minCorner.z},
        Vec3{minCorner.x, minCorner.y, maxCorner.z},
        Vec3{maxCorner.x, minCorner.y, maxCorner.z},
        Vec3{maxCorner.x, maxCorner.y, maxCorner.z},
        Vec3{minCorner.x, maxCorner.y, maxCorner.z},
    };

    constexpr std::array<std::array<int, 2>, 12> edges{{
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7},
    }};

    for (const auto& edge : edges) {
        renderLine3D(fb, corners[edge[0]], corners[edge[1]], camera, color, nearPlane);
    }
}

}  

