#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "systems/billboard.hpp"

namespace ast {

// Secuencia de fotogramas pixel art para animaciones 2D sobre Billboards.
struct SpriteAnimation {
    std::vector<SpriteTexture> frames;
    float fps = 10.0f;
    bool loop = true;

    [[nodiscard]] bool empty() const noexcept {
        return frames.empty();
    }

    [[nodiscard]] std::size_t frameCount() const noexcept {
        return frames.size();
    }

    // Divide una hoja de sprites (sprite sheet) horizontal o en cuadricula en fotogramas individuales.
    [[nodiscard]] static SpriteAnimation fromSpriteSheet(
        const SpriteTexture& sheet,
        int frameWidth,
        int frameHeight,
        int totalFrames,
        float fps = 10.0f,
        bool loop = true)
    {
        SpriteAnimation anim;
        anim.fps = fps;
        anim.loop = loop;

        if (sheet.width <= 0 || sheet.height <= 0 || frameWidth <= 0 || frameHeight <= 0 || totalFrames <= 0) {
            return anim;
        }

        const int cols = sheet.width / frameWidth;
        const int rows = sheet.height / frameHeight;
        const int maxFrames = std::min(totalFrames, cols * rows);

        anim.frames.reserve(static_cast<std::size_t>(maxFrames));
        for (int idx = 0; idx < maxFrames; ++idx) {
            const int col = idx % cols;
            const int row = idx / cols;
            const int startX = col * frameWidth;
            const int startY = row * frameHeight;

            SpriteTexture frame;
            frame.width = frameWidth;
            frame.height = frameHeight;
            frame.pixels.resize(static_cast<std::size_t>(frameWidth) * static_cast<std::size_t>(frameHeight));

            for (int y = 0; y < frameHeight; ++y) {
                for (int x = 0; x < frameWidth; ++x) {
                    const std::size_t srcIdx =
                        static_cast<std::size_t>(startY + y) * static_cast<std::size_t>(sheet.width) +
                        static_cast<std::size_t>(startX + x);
                    const std::size_t dstIdx =
                        static_cast<std::size_t>(y) * static_cast<std::size_t>(frameWidth) +
                        static_cast<std::size_t>(x);
                    frame.pixels[dstIdx] = sheet.pixels[srcIdx];
                }
            }
            anim.frames.push_back(std::move(frame));
        }
        return anim;
    }

    // Genera un sprite animado pixel art 16x16 (4 frames) de enemigo alienigena.
    [[nodiscard]] static SpriteAnimation createAlienEnemyAnimation() {
        SpriteAnimation anim;
        anim.fps = 8.0f;
        anim.loop = true;

        // Mapa de 16x16 caracteres: '.' transparente, 'C' cupula, 'H' casco, 'E' ojo, 'T' tentaculo/propulsor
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
            SpriteTexture tex;
            tex.width = 16;
            tex.height = 16;
            tex.pixels.resize(16 * 16, Color{0, 0, 0, 0});

            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    const char c = kFrames[f][y][x];
                    Color col{0, 0, 0, 0};
                    if (c == 'C') col = Color{110, 245, 210, 255};
                    else if (c == 'H') col = Color{175, 55, 220, 255};
                    else if (c == 'E') col = Color{255, 235, 70, 255};
                    else if (c == 'T') col = Color{255, 90, 140, 255};
                    tex.pixels[static_cast<std::size_t>(y * 16 + x)] = col;
                }
            }
            anim.frames.push_back(std::move(tex));
        }
        return anim;
    }

    // Genera una explosion pixel art 16x16 (5 frames, one-shot).
    [[nodiscard]] static SpriteAnimation createExplosionAnimation() {
        SpriteAnimation anim;
        anim.fps = 14.0f;
        anim.loop = false;

        constexpr float radii[5]     = {2.5f, 4.5f, 6.5f, 7.2f, 7.6f};
        constexpr float innerHole[5] = {0.0f, 0.0f, 2.0f, 4.2f, 6.0f};

        for (int f = 0; f < 5; ++f) {
            SpriteTexture tex;
            tex.width = 16;
            tex.height = 16;
            tex.pixels.resize(16 * 16, Color{0, 0, 0, 0});

            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    const float dx = static_cast<float>(x) - 7.5f;
                    const float dy = static_cast<float>(y) - 7.5f;
                    const float dist = std::sqrt(dx * dx + dy * dy);

                    if (dist <= radii[f] && dist >= innerHole[f]) {
                        // Dithering pixel art en los bordes exteriores
                        if (f >= 3 && ((x + y + f) % 2 == 0)) {
                            continue;
                        }
                        if (dist < radii[f] * 0.45f) {
                            tex.pixels[static_cast<std::size_t>(y * 16 + x)] = Color{255, 250, 190, 255};
                        } else if (dist < radii[f] * 0.78f) {
                            tex.pixels[static_cast<std::size_t>(y * 16 + x)] = Color{255, 145, 35, 255};
                        } else {
                            tex.pixels[static_cast<std::size_t>(y * 16 + x)] = Color{210, 45, 30, 255};
                        }
                    }
                }
            }
            anim.frames.push_back(std::move(tex));
        }
        return anim;
    }
};

// Controlador de reproduccion por instancia (enemigo, explosion, efecto).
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

    [[nodiscard]] const SpriteTexture* currentTexture() const noexcept {
        if (animation == nullptr || animation->empty()) {
            return nullptr;
        }
        const std::size_t idx = std::min(currentFrame, animation->frameCount() - 1);
        return &animation->frames[idx];
    }
};

// Efecto visual temporal 3D (explosion pixel art al destruir asteroides o enemigos).
struct EfectoVisual3D {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    float escala{3.0f};
    SpriteAnimator animador{};
    bool activo{true};
};

} // namespace ast