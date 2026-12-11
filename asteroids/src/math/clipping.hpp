#pragma once

#include <cmath>
#include <vector>
#include "math/mat4.hpp"
#include "math/vec.hpp"

namespace ast {

// ============================================================================
// Clipping — Proyeccion Clip Space -> Pantalla y Recorte de Triangulos
// ============================================================================
// Implementa la parte 4 del pipeline del motor (GDD seccion 5):
//   Clip Space -> NDC (division / w) -> Coordenadas de Pantalla
//   + Recorte contra el plano near para evitar artefactos de proyeccion.

// Vertice en Espacio Clip: resultado de multiplicar P * V * M * vertice.
// 'position' esta en coordenadas homogeneas; NO se ha dividido por w todavia.
struct ClipVertex {
    Vec4 position{};  // coordenadas homogeneas (x, y, z, w)
    Vec3 normal{};    // normal en espacio mundo para iluminacion de Daniel
    Vec2 uv{};        // coordenadas de textura para mapeo UV de Daniel
};

// Vertice en Coordenadas de Pantalla: listo para el rasterizador de Daniel.
//   x, y: posicion en pixeles [0, width) y [0, height).
//   z:    profundidad normalizada en [0.0f, 1.0f] para el Z-Buffer (0=near, 1=far).
//   invW: 1/w guardado para correccion de perspectiva en interpolacion de UV y normales.
struct ScreenVertex {
    float x    = 0.0f;
    float y    = 0.0f;
    float z    = 0.0f;
    float invW = 0.0f;
    Vec3  normal{};
    Vec2  uv{};
};

// Convierte un ClipVertex a coordenadas reales de Framebuffer.
// Realiza la division de perspectiva (NDC) y la transformacion de viewport.
// El eje Y de pantalla crece hacia abajo: y_px = (1 - ndcY) / 2 * height.
[[nodiscard]] inline ScreenVertex clipToScreen(
    const ClipVertex& v,
    int screenWidth,
    int screenHeight) noexcept
{
    const float invW = (v.position.w != 0.0f) ? (1.0f / v.position.w) : 1.0f;
    const float ndcX =  v.position.x * invW;
    const float ndcY =  v.position.y * invW;
    const float ndcZ =  v.position.z * invW;

    ScreenVertex s;
    s.x    = (ndcX + 1.0f) * 0.5f * static_cast<float>(screenWidth);
    s.y    = (1.0f - ndcY) * 0.5f * static_cast<float>(screenHeight);
    s.z    = ndcZ;   // ya en [0.0f, 1.0f] por como esta construida perspective()
    s.invW = invW;
    s.normal = v.normal;
    s.uv     = v.uv;
    return s;
}

// ----------------------------------------------------------------------------
// Recorte de Triangulos contra el Plano Near (Near-Plane Clipping)
// ----------------------------------------------------------------------------
// Este es el recorte mas critico: sin el, un vertice con w <= 0 causa division
// por cero o triangulos invertidos en pantalla, rompiendo el Z-buffer.
//
// Criterio: un vertice esta "dentro" (delante de la camara) si w >= nearPlane.
//
// Resultados posibles segun cuantos vertices esten dentro:
//   0 dentro -> descarta el triangulo              -> retorna 0
//   3 dentro -> pasa sin cambios                   -> retorna 1 (en outTriangles[0..2])
//   1 dentro -> genera 1 triangulo recortado       -> retorna 1 (en outTriangles[0..2])
//   2 dentro -> genera 2 triangulos (cuadrilatero) -> retorna 2 (en outTriangles[0..5])
//
// outTriangles debe tener capacidad para al menos 6 ClipVertex.
// Los atributos (normal, uv) se interpolan linealmente en los vertices nuevos.
[[nodiscard]] inline int clipTriangleNear(
    const ClipVertex& v0,
    const ClipVertex& v1,
    const ClipVertex& v2,
    ClipVertex outTriangles[6],
    float nearPlane = 0.1f) noexcept
{
    const auto inside = [nearPlane](const ClipVertex& v) noexcept {
        return v.position.w >= nearPlane;
    };

    const bool in0 = inside(v0);
    const bool in1 = inside(v1);
    const bool in2 = inside(v2);
    const int  cnt = (in0 ? 1 : 0) + (in1 ? 1 : 0) + (in2 ? 1 : 0);

    if (cnt == 0) return 0;

    if (cnt == 3) {
        outTriangles[0] = v0;
        outTriangles[1] = v1;
        outTriangles[2] = v2;
        return 1;
    }

    // Interpola los atributos del vertice que cruza el plano near.
    const auto interp = [nearPlane](const ClipVertex& a, const ClipVertex& b) noexcept -> ClipVertex {
        const float denom = b.position.w - a.position.w;
        const float t = (std::fabs(denom) > 1e-8f) ? (nearPlane - a.position.w) / denom : 0.0f;
        return ClipVertex{
            lerp(a.position, b.position, t),
            normalize(lerp(a.normal, b.normal, t)),
            lerp(a.uv, b.uv, t)
        };
    };

    if (cnt == 1) {
        // 1 adentro, 2 afuera -> rotacion ciclica para conservar orden CCW
        ClipVertex a, b, c;
        if (in0)      { a = v0; b = v1; c = v2; }
        else if (in1) { a = v1; b = v2; c = v0; }
        else          { a = v2; b = v0; c = v1; }

        outTriangles[0] = a;
        outTriangles[1] = interp(a, b);
        outTriangles[2] = interp(a, c);
        return 1;
    }

    // cnt == 2: 2 adentro, 1 afuera -> rotacion ciclica hasta que 'c' sea el vertice fuera
    ClipVertex a, b, c;
    if (!in2)      { a = v0; b = v1; c = v2; }
    else if (!in0) { a = v1; b = v2; c = v0; }
    else           { a = v2; b = v0; c = v1; }

    const ClipVertex ac = interp(a, c);
    const ClipVertex bc = interp(b, c);

    outTriangles[0] = a;
    outTriangles[1] = b;
    outTriangles[2] = bc;

    outTriangles[3] = a;
    outTriangles[4] = bc;
    outTriangles[5] = ac;
    return 2;
}

}  // namespace ast

// Responsable: Christian | Agente: Antigravity | Fecha: 2026-11-30
