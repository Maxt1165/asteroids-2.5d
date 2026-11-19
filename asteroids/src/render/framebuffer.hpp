#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ast {

// Formato RGBA8888 (4 bytes contiguos), compatible directamente con
// PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 de Raylib sin conversion por fotograma.
struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;

    constexpr bool operator==(const Color&) const = default;
};

static_assert(sizeof(Color) == 4, "ast::Color debe ocupar exactamente 4 bytes (RGBA8888).");

// Framebuffer por software con buffer de color y Z-Buffer sincronizados.
// Origen (0, 0) en la esquina superior izquierda; indice = y * width + x.
// Profundidad normalizada en [0.0f, 1.0f]: menor valor indica mayor cercania.
struct Framebuffer {
    int width = 0;
    int height = 0;
    std::vector<Color> color;
    std::vector<float> depth;

    void resize(int newWidth, int newHeight) {
        if (newWidth <= 0 || newHeight <= 0) {
            width = 0;
            height = 0;
            color.clear();
            depth.clear();
            return;
        }
        width = newWidth;
        height = newHeight;
        const std::size_t count =
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
        color.assign(count, Color{0, 0, 0, 255});
        depth.assign(count, 1.0f);
    }

    void clear(Color clearColor = Color{0, 0, 0, 255}, float clearDepth = 1.0f) {
        std::fill(color.begin(), color.end(), clearColor);
        std::fill(depth.begin(), depth.end(), clearDepth);
    }

    [[nodiscard]] constexpr bool inBounds(int x, int y) const noexcept {
        return x >= 0 && x < width && y >= 0 && y < height;
    }

    [[nodiscard]] constexpr std::size_t pixelIndex(int x, int y) const noexcept {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
               static_cast<std::size_t>(x);
    }
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
