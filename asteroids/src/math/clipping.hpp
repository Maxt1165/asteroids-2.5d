#pragma once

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
        const float t = (nearPlane - a.position.w) / (b.position.w - a.position.w);
        return ClipVertex{
            lerp(a.position, b.position, t),
            normalize(lerp(a.normal, b.normal, t)),
            lerp(a.uv, b.uv, t)
        };
    };

    if (cnt == 1) {
        // 1 adentro, 2 afuera -> un triangulo recortado
        const ClipVertex& vIn  =  in0 ? v0 : (in1 ? v1 : v2);
        const ClipVertex& vA   = !in0 ? v0 : (!in1 ? v1 : v2);
        const ClipVertex& vB   = (in0 == in1 && in0 == false) ? v2
                                 : (!in0 ? (in1 ? v2 : v1) : (!in1 ? v2 : v0));
        // Calculo robusto de los dos vertices fuera
        const ClipVertex* out[2];
        int idx = 0;
        if (!in0) out[idx++] = &v0;
        if (!in1) out[idx++] = &v1;
        if (!in2) out[idx++] = &v2;
        (void)vA; (void)vB;  // evitar advertencia de variable no usada

        outTriangles[0] = vIn;
        outTriangles[1] = interp(vIn, *out[0]);
        outTriangles[2] = interp(vIn, *out[1]);
        return 1;
    }

    // cnt == 2: 2 adentro, 1 afuera -> cuadrilatero = 2 triangulos
    const ClipVertex* vOut = !in0 ? &v0 : (!in1 ? &v1 : &v2);
    const ClipVertex* vIn[2];
    int idx = 0;
    if (in0) vIn[idx++] = &v0;
    if (in1) vIn[idx++] = &v1;
    if (in2) vIn[idx++] = &v2;

    const ClipVertex iA = interp(*vIn[0], *vOut);
    const ClipVertex iB = interp(*vIn[1], *vOut);

    outTriangles[0] = *vIn[0];
    outTriangles[1] = *vIn[1];
    outTriangles[2] = iA;

    outTriangles[3] = *vIn[1];
    outTriangles[4] = iB;
    outTriangles[5] = iA;
    return 2;
}

}  // namespace ast

// Responsable: Christian | Agente: Antigravity | Fecha: 2026-11-30
