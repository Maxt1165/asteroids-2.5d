#pragma once

#include <string>

#include "geometry/mesh.hpp"

namespace ast {

// Carga una malla poligonal desde un archivo Wavefront OBJ.
// Soporta v, vt, vn, f (v, v/vt, v//vn, v/vt/vn), indices negativos y triangulacion en abanico.
// Devuelve true si la carga es valida y outMesh cumple las invariantes de ast::Mesh.
[[nodiscard]] bool LoadObj(
    const std::string& filePath,
    Mesh& outMesh,
    std::string* outError = nullptr);

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:44:00 -05:00
