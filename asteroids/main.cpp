#include <cassert>
#include <cmath>
#include <iostream>

#include <raylib.h>

#include "geometry/mesh.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

int main() {
    SetTraceLogLevel(LOG_WARNING);

    // Validacion basica de contratos y ausencia de colisiones con Raylib.
    constexpr float kEps = 1e-5f;
    const auto nearVec4 = [](const ast::Vec4& a, const ast::Vec4& b) {
        return std::fabs(a.x - b.x) < kEps &&
               std::fabs(a.y - b.y) < kEps &&
               std::fabs(a.z - b.z) < kEps &&
               std::fabs(a.w - b.w) < kEps;
    };

    const ast::Vec4 moved =
        ast::T(ast::Vec3{2.0f, 3.0f, 4.0f}) * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f};
    assert(moved == (ast::Vec4{3.0f, 3.0f, 4.0f, 1.0f}));

    const ast::Vec4 scaled =
        ast::S(ast::Vec3{2.0f, 3.0f, 4.0f}) * ast::Vec4{1.0f, 2.0f, -1.0f, 1.0f};
    assert(scaled == (ast::Vec4{2.0f, 6.0f, -4.0f, 1.0f}));
    assert((ast::S(5.0f) * ast::Vec4{1.0f, -2.0f, 3.0f, 1.0f}) ==
           (ast::Vec4{5.0f, -10.0f, 15.0f, 1.0f}));

    const float halfPi = ast::kPi * 0.5f;
    assert(nearVec4(ast::Rx(halfPi) * ast::Vec4{0.0f, 1.0f, 0.0f, 1.0f},
                    ast::Vec4{0.0f, 0.0f, 1.0f, 1.0f}));
    assert(nearVec4(ast::Ry(halfPi) * ast::Vec4{0.0f, 0.0f, 1.0f, 1.0f},
                    ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f}));
    assert(nearVec4(ast::Rz(halfPi) * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f},
                    ast::Vec4{0.0f, 1.0f, 0.0f, 1.0f}));

    // Composicion derecha a izquierda: escala (x2), rota +90 deg en Z y traslada (+10, 0, 0).
    const ast::Mat4 model =
        ast::T(10.0f, 0.0f, 0.0f) * ast::Rz(halfPi) * ast::S(2.0f);
    assert(nearVec4(model * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f},
                    ast::Vec4{10.0f, 2.0f, 0.0f, 1.0f}));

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
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-23 11:39:00 -05:00
