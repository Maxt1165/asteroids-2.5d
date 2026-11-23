#pragma once

#include <vector>
#include "geometry/mesh.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"

namespace ast {

// ============================================================================
// Tarea 4: Proyeccion y Clipping (Espacio Clip -> NDC -> Pantalla)
// ============================================================================

// Vertice transformado en Espacio Clip (despues de P * V * M)
struct ClipVertex {
    Vec4 position{};  // Coordenadas homogeneas (x, y, z, w)
    Vec3 normal{};    // Normal en espacio mundo para iluminacion
    Vec2 uv{};        // Coordenadas de textura
};

// Vertice en Coordenadas de Pantalla (listo para el rasterizador de Daniel)
struct ScreenVertex {
    float x = 0.0f;       // Coordenada horizontal en pixeles [0, width)
    float y = 0.0f;       // Coordenada vertical en pixeles [0, height)
    float z = 0.0f;       // Profundidad normalizada [0.0f, 1.0f] para Z-Buffer
    float invW = 0.0f;    // 1 / w para correccion de perspectiva de texturas/atributos
    Vec3 normal{};
    Vec2 uv{};
};

// Convierte un vertice en Espacio Clip a coordenadas reales de Framebuffer
[[nodiscard]] inline ScreenVertex clipToScreen(const ClipVertex& v, int screenWidth, int screenHeight) noexcept {
    const float invW = (v.position.w != 0.0f) ? (1.0f / v.position.w) : 1.0f;
    // NDC: Coordenadas normalizadas [-1, 1]
    const float ndcX = v.position.x * invW;
    const float ndcY = v.position.y * invW;
    const float ndcZ = v.position.z * invW;

    ScreenVertex s;
    // Mapeo Viewport: de [-1, 1] a [0, screenWidth] y [0, screenHeight]
    // En pantallas el eje Y crece hacia abajo:
    s.x = (ndcX + 1.0f) * 0.5f * static_cast<float>(screenWidth);
    s.y = (1.0f - ndcY) * 0.5f * static_cast<float>(screenHeight);
    s.z = ndcZ;  // Profundidad en [0.0f, 1.0f] para el Z-buffer
    s.invW = invW;
    s.normal = v.normal;
    s.uv = v.uv;
    return s;
}

// ----------------------------------------------------------------------------
// Recorte de Triángulos contra el Plano Near (Clipping Near)
// ----------------------------------------------------------------------------
// Es el recorte mas critico del motor: evita que vertices detras de la camara (w <= near)
// generen division por cero o artefactos visuales invertidos en pantalla.
// Devuelve 0, 1 o 2 triangulos recortados.
inline int clipTriangleNear(
    const ClipVertex& v0,
    const ClipVertex& v1,
    const ClipVertex& v2,
    ClipVertex outTriangles[6],
    float nearPlane = 0.1f) noexcept
{
    // Criterio: un vertice esta dentro si su profundidad w >= nearPlane
    const auto isInside = [nearPlane](const ClipVertex& v) noexcept {
        return v.position.w >= nearPlane;
    };

    const bool in0 = isInside(v0);
    const bool in1 = isInside(v1);
    const bool in2 = isInside(v2);

    const int insideCount = (in0 ? 1 : 0) + (in1 ? 1 : 0) + (in2 ? 1 : 0);

    // Caso 1: Todos afuera -> Se descarta el triangulo completo
    if (insideCount == 0) {
        return 0;
    }

    // Caso 2: Todos adentro -> No hace falta recortar
    if (insideCount == 3) {
        outTriangles[0] = v0;
        outTriangles[1] = v1;
        outTriangles[2] = v2;
        return 1;
    }

    // Funcion auxiliar para interpolar atributos entre dos vertices en el plano near
    const auto intersectNear = [nearPlane](const ClipVertex& a, const ClipVertex& b) noexcept -> ClipVertex {
        const float t = (nearPlane - a.position.w) / (b.position.w - a.position.w);
        return ClipVertex{
            lerp(a.position, b.position, t),
            normalize(lerp(a.normal, b.normal, t)),
            lerp(a.uv, b.uv, t)
        };
    };

    // Caso 3: 1 adentro, 2 afuera -> Produce 1 triangulo nuevo mas pequeño
    if (insideCount == 1) {
        const ClipVertex& in  = in0 ? v0 : (in1 ? v1 : v2);
        const ClipVertex& outA = in0 ? v1 : (in1 ? v2 : v0);
        const ClipVertex& outB = in0 ? v2 : (in1 ? v0 : v1);

        outTriangles[0] = in;
        outTriangles[1] = intersectNear(in, outA);
        outTriangles[2] = intersectNear(in, outB);
        return 1;
    }

    // Caso 4: 2 adentro, 1 afuera -> Produce 2 triangulos nuevos (un cuadrilatero recortado)
    if (insideCount == 2) {
        const ClipVertex& out = !in0 ? v0 : (!in1 ? v1 : v2);
        const ClipVertex& inA = !in0 ? v1 : (!in1 ? v2 : v0);
        const ClipVertex& inB = !in0 ? v2 : (!in1 ? v0 : v1);

        const ClipVertex interA = intersectNear(inA, out);
        const ClipVertex interB = intersectNear(inB, out);

        // Primer triangulo: inA, inB, interA
        outTriangles[0] = inA;
        outTriangles[1] = inB;
        outTriangles[2] = interA;

        // Segundo triangulo: inB, interB, interA
        outTriangles[3] = inB;
        outTriangles[4] = interB;
        outTriangles[5] = interA;
        return 2;
    }

    return 0;
}

}  // namespace ast
