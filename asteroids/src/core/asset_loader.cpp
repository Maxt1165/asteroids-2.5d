#include "core/asset_loader.hpp"

#include <cstddef>
#include <cstring>
#include <iostream>
#include <type_traits>

#include <raylib.h>

namespace ast {

SpriteTexture cargarSpritePNG(const std::string& ruta) {
    if (ruta.empty()) {
        return {};
    }

    Image imagen = LoadImage(ruta.c_str());
    if (imagen.data == nullptr || imagen.width <= 0 || imagen.height <= 0) {
        std::cerr << "[core] No se pudo cargar el sprite PNG: " << ruta << "\n";
        if (imagen.data != nullptr) {
            UnloadImage(imagen);
        }
        return {};
    }

    if (imagen.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
        ImageFormat(&imagen, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    }

    if (imagen.data == nullptr) {
        std::cerr << "[core] No se pudo convertir a RGBA8888 el sprite PNG: " << ruta << "\n";
        return {};
    }

    static_assert(sizeof(Color) == 4, "ast::Color debe medir exactamente 4 bytes (RGBA8888).");
    static_assert(std::is_trivially_copyable_v<Color>, "ast::Color debe ser copiable por memoria.");

    SpriteTexture textura;
    textura.width = imagen.width;
    textura.height = imagen.height;

    const std::size_t totalPixeles =
        static_cast<std::size_t>(imagen.width) * static_cast<std::size_t>(imagen.height);
    textura.pixels.resize(totalPixeles);
    std::memcpy(textura.pixels.data(), imagen.data, totalPixeles * sizeof(Color));

    UnloadImage(imagen);
    return textura;
}

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:17:52 -05:00
// Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 00:28:07 -05:00
