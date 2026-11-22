#pragma once

#include <string>

#include "geometry/mesh.hpp"

namespace ast {

// Exporta una ast::Mesh indexada por triangulos a formato Wavefront OBJ.
[[nodiscard]] bool exportObj(
    const Mesh& mesh,
    const std::string& filePath,
    const std::string& objectName = "AsteroidMesh");

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:29:00 -05:00
