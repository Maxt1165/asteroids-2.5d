#include <cassert>
#include <iostream>

#include <raylib.h>

#include "geometry/mesh.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

int main() {
    SetTraceLogLevel(LOG_WARNING);

    // Validacion basica de contratos y ausencia de colisiones con Raylib.
    ast::Mat4 translate = ast::Mat4::identity();
    translate[0][3] = 2.0f;
    translate[1][3] = 3.0f;
    translate[2][3] = 4.0f;
    const ast::Vec4 moved = translate * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f};
    assert(moved == (ast::Vec4{3.0f, 3.0f, 4.0f, 1.0f}));

    ast::Mesh mesh;
    mesh.vertices.push_back(ast::Vertex{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}});
    mesh.indices.push_back(0);
    assert(mesh.vertices.size() == 1 && mesh.indices.size() == 1);

    ast::Framebuffer fb;
    fb.resize(4, 2);
    fb.clear(ast::Color{10, 20, 30, 255}, 1.0f);
    assert(fb.inBounds(3, 1) && !fb.inBounds(4, 1));
    assert(fb.color[fb.pixelIndex(3, 1)] == (ast::Color{10, 20, 30, 255}));
    assert(fb.depth[fb.pixelIndex(3, 1)] == 1.0f);

    std::cout << "Hola mundo (Raylib " << RAYLIB_VERSION << ")\n";
    return 0;
}

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:09:00 -05:00
