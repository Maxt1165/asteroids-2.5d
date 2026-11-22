#include "geometry/obj_exporter.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>

namespace ast {

bool exportObj(
    const Mesh& mesh,
    const std::string& filePath,
    const std::string& objectName) {
    if (mesh.vertices.empty() || mesh.indices.empty() || (mesh.indices.size() % 3) != 0) {
        return false;
    }
    for (std::uint32_t index : mesh.indices) {
        if (index >= mesh.vertices.size()) {
            return false;
        }
    }

    std::ofstream file(filePath, std::ios::out | std::ios::trunc);
    if (!file) {
        return false;
    }

    file << std::fixed << std::setprecision(6);
    file << "# Exportado desde Asteroids 2.5D\n";
    file << "o " << objectName << '\n';

    for (const Vertex& v : mesh.vertices) {
        file << "v " << v.position.x << ' ' << v.position.y << ' ' << v.position.z << '\n';
    }
    for (const Vertex& v : mesh.vertices) {
        file << "vn " << v.normal.x << ' ' << v.normal.y << ' ' << v.normal.z << '\n';
    }
    for (const Vertex& v : mesh.vertices) {
        file << "vt " << v.uv.x << ' ' << v.uv.y << '\n';
    }

    for (std::size_t i = 0; i < mesh.indices.size(); i += 3) {
        const std::uint32_t a = mesh.indices[i] + 1;
        const std::uint32_t b = mesh.indices[i + 1] + 1;
        const std::uint32_t c = mesh.indices[i + 2] + 1;
        file << "f " << a << '/' << a << '/' << a << ' '
             << b << '/' << b << '/' << b << ' '
             << c << '/' << c << '/' << c << '\n';
    }

    return static_cast<bool>(file);
}

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:29:00 -05:00
