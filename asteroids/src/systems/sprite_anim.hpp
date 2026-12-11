#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "systems/billboard.hpp"

namespace ast {

// Rango UV normalizado [0, 1] del fotograma activo dentro de un spritesheet horizontal.
struct SpriteUVRect {
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 1.0f;
    float v1 = 1.0f;
};

// Animacion 2D respaldada por un unico SpriteTexture (spritesheet horizontal)
// indexando el rango UV [frame / N, (frame + 1) / N] sin duplicar texturas en memoria.
struct SpriteAnimation {
    SpriteTexture spriteSheet;
    int totalFrames = 0;
    float fps = 10.0f;
    bool loop = true;

    [[nodiscard]] bool empty() const noexcept {
        return totalFrames <= 0 || spriteSheet.width <= 0 || spriteSheet.height <= 0 || spriteSheet.pixels.empty();
    }

    [[nodiscard]] std::size_t frameCount() const noexcept {
        return (totalFrames > 0) ? static_cast<std::size_t>(totalFrames) : 0u;
    }

    [[nodiscard]] SpriteUVRect frameUVRect(std::size_t frameIndex) const noexcept {
        if (totalFrames <= 0) {
            return SpriteUVRect{0.0f, 0.0f, 1.0f, 1.0f};
        }
        const std::size_t clamped = std::min(frameIndex, static_cast<std::size_t>(totalFrames - 1));
        const float invN = 1.0f / static_cast<float>(totalFrames);
        const float u0 = static_cast<float>(clamped) * invN;
        const float u1 = static_cast<float>(clamped + 1) * invN;
        return SpriteUVRect{u0, 0.0f, u1, 1.0f};
    }

    // Construye una animacion desde un spritesheet manteniendo un unico SpriteTexture horizontal.
    [[nodiscard]] static SpriteAnimation fromSpriteSheet(
        const SpriteTexture& sheet,
        int frameWidth,
        int frameHeight,
        int numFrames,
        float fps = 10.0f,
        bool loop = true)
    {
        SpriteAnimation anim;
        anim.fps = fps;
        anim.loop = loop;

        if (sheet.width <= 0 || sheet.height <= 0 || frameWidth <= 0 || frameHeight <= 0 || numFrames <= 0) {
            return anim;
        }

        const int cols = sheet.width / frameWidth;
        const int rows = sheet.height / frameHeight;
        const int maxFrames = std::min(numFrames, cols * rows);
        if (maxFrames <= 0) {
            return anim;
        }

        anim.totalFrames = maxFrames;

        // Si ya es una tira horizontal exacta de N frames, reutilizar directamente sin reempaquetar.
        if (rows == 1 && sheet.width == frameWidth * maxFrames && sheet.height == frameHeight) {
            anim.spriteSheet = sheet;
            return anim;
        }

        // Normalizar cuadricula multi-fila a una unica tira horizontal contigua de N frames.
        anim.spriteSheet.width = frameWidth * maxFrames;
        anim.spriteSheet.height = frameHeight;
        anim.spriteSheet.pixels.resize(
            static_cast<std::size_t>(anim.spriteSheet.width) * static_cast<std::size_t>(frameHeight),
            Color{0, 0, 0, 0});

        for (int idx = 0; idx < maxFrames; ++idx) {
            const int srcCol = idx % cols;
            const int srcRow = idx / cols;
            const int srcStartX = srcCol * frameWidth;
            const int srcStartY = srcRow * frameHeight;
            const int dstStartX = idx * frameWidth;

            for (int y = 0; y < frameHeight; ++y) {
                for (int x = 0; x < frameWidth; ++x) {
                    const std::size_t srcIdx =
                        static_cast<std::size_t>(srcStartY + y) * static_cast<std::size_t>(sheet.width) +
                        static_cast<std::size_t>(srcStartX + x);
                    const std::size_t dstIdx =
                        static_cast<std::size_t>(y) * static_cast<std::size_t>(anim.spriteSheet.width) +
                        static_cast<std::size_t>(dstStartX + x);
                    anim.spriteSheet.pixels[dstIdx] = sheet.pixels[srcIdx];
                }
            }
        }
        return anim;
    }

    // Genera un spritesheet horizontal 64x16 (4 frames de 16x16) de enemigo alienigena.
    [[nodiscard]] static SpriteAnimation createAlienEnemyAnimation() {
        SpriteAnimation anim;
        anim.totalFrames = 4;
        anim.fps = 8.0f;
        anim.loop = true;
        anim.spriteSheet.width = 64;
        anim.spriteSheet.height = 16;
        anim.spriteSheet.pixels.resize(64 * 16, Color{0, 0, 0, 0});

        static constexpr const char* kFrames[4][16] = {
            {
                "................",
                "......CCCC......",
                ".....CCCCCC.....",
                "....CCCCCCCC....",
                "...HHHHHHHHHH...",
                "..HHEEHHHHEEHH..",
                ".HHHHHHHHHHHHHH.",
                ".HHHHHHHHHHHHHH.",
                "..HHHHHHHHHHHH..",
                "...TT..TT..TT...",
                "..TT...TT...TT..",
                "................",
                "................",
                "................",
                "................",
                "................"
            },
            {
                "................",
                "......CCCC......",
                ".....CCCCCC.....",
                "....CCCCCCCC....",
                "...HHHHHHHHHH...",
                "..HHEEHHHHEEHH..",
                ".HHHHHHHHHHHHHH.",
                ".HHHHHHHHHHHHHH.",
                "..HHHHHHHHHHHH..",
                "....TT.TT.TT....",
                "....TT.TT.TT....",
                ".....T....T.....",
                "................",
                "................",
                "................",
                "................"
            },
            {
                "................",
                "......CCCC......",
                ".....CCCCCC.....",
                "....CCCCCCCC....",
                "...HHHHHHHHHH...",
                "..HHEEHHHHEEHH..",
                ".HHHHHHHHHHHHHH.",
                ".HHHHHHHHHHHHHH.",
                "..HHHHHHHHHHHH..",
                "..TT...TT...TT..",
                ".TT....TT....TT.",
                "................",
                "................",
                "................",
                "................",
                "................"
            },
            {
                "................",
                "......CCCC......",
                ".....CCCCCC.....",
                "....CCCCCCCC....",
                "...HHHHHHHHHH...",
                "..HH..HHHH..HH..",
                ".HHHHHHHHHHHHHH.",
                ".HHHHHHHHHHHHHH.",
                "..HHHHHHHHHHHH..",
                "...TT..TT..TT...",
                "....TT.TT.TT....",
                "................",
                "................",
                "................",
                "................",
                "................"
            }
        };

        for (int f = 0; f < 4; ++f) {
            const int offsetX = f * 16;
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    const char c = kFrames[f][y][x];
                    Color col{0, 0, 0, 0};
                    if (c == 'C') col = Color{110, 245, 210, 255};
                    else if (c == 'H') col = Color{175, 55, 220, 255};
                    else if (c == 'E') col = Color{255, 235, 70, 255};
                    else if (c == 'T') col = Color{255, 90, 140, 255};
                    anim.spriteSheet.pixels[static_cast<std::size_t>(y * 64 + offsetX + x)] = col;
                }
            }
        }
        return anim;
    }

    // Genera un spritesheet horizontal 80x16 (5 frames de 16x16) de explosion pixel art (one-shot).
    [[nodiscard]] static SpriteAnimation createExplosionAnimation() {
        SpriteAnimation anim;
        anim.totalFrames = 5;
        anim.fps = 14.0f;
        anim.loop = false;
        anim.spriteSheet.width = 80;
        anim.spriteSheet.height = 16;
        anim.spriteSheet.pixels.resize(80 * 16, Color{0, 0, 0, 0});

        constexpr float radii[5]     = {2.5f, 4.5f, 6.5f, 7.2f, 7.6f};
        constexpr float innerHole[5] = {0.0f, 0.0f, 2.0f, 4.2f, 6.0f};

        for (int f = 0; f < 5; ++f) {
            const int offsetX = f * 16;
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    const float dx = static_cast<float>(x) - 7.5f;
                    const float dy = static_cast<float>(y) - 7.5f;
                    const float dist = std::sqrt(dx * dx + dy * dy);

                    if (dist <= radii[f] && dist >= innerHole[f]) {
                        if (f >= 3 && ((x + y + f) % 2 == 0)) {
                            continue;
                        }
                        Color col{210, 45, 30, 255};
                        if (dist < radii[f] * 0.45f) {
                            col = Color{255, 250, 190, 255};
                        } else if (dist < radii[f] * 0.78f) {
                            col = Color{255, 145, 35, 255};
                        }
                        anim.spriteSheet.pixels[static_cast<std::size_t>(y * 80 + offsetX + x)] = col;
                    }
                }
            }
        }
        return anim;
    }
};

// Controlador de reproduccion por instancia (indexa UV sobre el spritesheet unico).
struct SpriteAnimator {
    const SpriteAnimation* animation = nullptr;
    float elapsed = 0.0f;
    std::size_t currentFrame = 0;
    bool finished = false;

    void play(const SpriteAnimation* anim) noexcept {
        animation = anim;
        elapsed = 0.0f;
        currentFrame = 0;
        finished = (anim == nullptr || anim->empty());
    }

    void update(float dt) noexcept {
        if (finished || animation == nullptr || animation->empty() || dt <= 0.0f) {
            return;
        }
        if (animation->fps <= 0.0f) {
            return;
        }

        elapsed += dt;
        const float frameDuration = 1.0f / animation->fps;
        while (elapsed >= frameDuration && !finished) {
            elapsed -= frameDuration;
            if (currentFrame + 1 < animation->frameCount()) {
                ++currentFrame;
            } else if (animation->loop) {
                currentFrame = 0;
            } else {
                finished = true;
            }
        }
    }

    [[nodiscard]] const SpriteTexture* sheetTexture() const noexcept {
        if (animation == nullptr || animation->empty()) {
            return nullptr;
        }
        return &animation->spriteSheet;
    }

    [[nodiscard]] SpriteUVRect currentUVRect() const noexcept {
        if (animation == nullptr || animation->empty()) {
            return SpriteUVRect{0.0f, 0.0f, 1.0f, 1.0f};
        }
        return animation->frameUVRect(currentFrame);
    }
};

// Rasteriza un Billboard animado indexando [u0, u1] sobre el spritesheet unico.
inline void renderAnimatedBillboardToFramebuffer(
    Framebuffer& fb,
    const Vec3& position,
    Vec2 size,
    const SpriteAnimator& animator,
    const Camera& camera,
    Color tint = Color{255, 255, 255, 255}) noexcept
{
    const SpriteTexture* sheet = animator.sheetTexture();
    if (sheet == nullptr) return;

    const SpriteUVRect uv = animator.currentUVRect();
    Billboard bb;
    bb.position = position;
    bb.size = size;
    bb.texture = sheet;
    bb.tint = tint;
    bb.active = true;

    BillboardQuad quad = buildSphericalBillboardQuad(bb, camera);
    quad.vertices[0].uv = Vec2{uv.u0, uv.v1};
    quad.vertices[1].uv = Vec2{uv.u1, uv.v1};
    quad.vertices[2].uv = Vec2{uv.u1, uv.v0};
    quad.vertices[3].uv = Vec2{uv.u0, uv.v0};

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
            if (std::fabs(area) < 1e-5f) continue;
            const float invArea = 1.0f / area;

            const int minX = std::max(0, static_cast<int>(std::floor(std::min({s0.x, s1.x, s2.x}))));
            const int maxX = std::min(fb.width - 1, static_cast<int>(std::ceil(std::max({s0.x, s1.x, s2.x}))));
            const int minY = std::max(0, static_cast<int>(std::floor(std::min({s0.y, s1.y, s2.y}))));
            const int maxY = std::min(fb.height - 1, static_cast<int>(std::ceil(std::max({s0.y, s1.y, s2.y}))));

            for (int y = minY; y <= maxY; ++y) {
                for (int x = minX; x <= maxX; ++x) {
                    const float px = static_cast<float>(x) + 0.5f;
                    const float py = static_cast<float>(y) + 0.5f;

                    const float w0 = edgeFunc(s1.x, s1.y, s2.x, s2.y, px, py) * invArea;
                    const float w1 = edgeFunc(s2.x, s2.y, s0.x, s0.y, px, py) * invArea;
                    const float w2 = edgeFunc(s0.x, s0.y, s1.x, s1.y, px, py) * invArea;
                    if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;

                    const float z = w0 * s0.z + w1 * s1.z + w2 * s2.z;
                    if (z < 0.0f || z > 1.0f) continue;

                    const std::size_t idx = fb.pixelIndex(x, y);
                    if (z >= fb.depth[idx]) continue;

                    const float invW = w0 * s0.invW + w1 * s1.invW + w2 * s2.invW;
                    const float w = (invW != 0.0f) ? (1.0f / invW) : 1.0f;
                    const float u = (w0 * s0.uv.x * s0.invW + w1 * s1.uv.x * s1.invW + w2 * s2.uv.x * s2.invW) * w;
                    const float v = (w0 * s0.uv.y * s0.invW + w1 * s1.uv.y * s1.invW + w2 * s2.uv.y * s2.invW) * w;

                    Color texel = sheet->sampleNearest(u, v);
                    if (texel.a < 128) continue;

                    texel.r = static_cast<std::uint8_t>((static_cast<int>(texel.r) * tint.r) / 255);
                    texel.g = static_cast<std::uint8_t>((static_cast<int>(texel.g) * tint.g) / 255);
                    texel.b = static_cast<std::uint8_t>((static_cast<int>(texel.b) * tint.b) / 255);

                    fb.depth[idx] = z;
                    fb.color[idx] = texel;
                }
            }
        }
    }
}

// Efecto visual temporal 3D (explosion pixel art al destruir asteroides o enemigos).
struct EfectoVisual3D {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    float escala{3.0f};
    SpriteAnimator animador{};
    bool activo{true};
};

} // namespace ast

// Responsable: Gabo | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-11 00:54:12 -05:00