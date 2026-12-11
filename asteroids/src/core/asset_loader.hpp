#pragma once

#include <string>

#include "systems/billboard.hpp"

namespace ast {

// Carga un archivo PNG (por ejemplo, un spritesheet horizontal) usando Raylib
// aislado en core/ y lo devuelve como SpriteTexture RGBA8888 en CPU.
// Si el archivo no existe o no puede leerse, devuelve un SpriteTexture vacio.
[[nodiscard]] SpriteTexture cargarSpritePNG(const std::string& ruta);

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:17:52 -05:00
