#pragma once

#include "structs.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

// El orden A, B, C determina la normal mediante (B - A) x (C - A).
// Devuelve false para triangulos degenerados o no finitos, sin alterar la malla.
inline bool agregarTriangulo(Mesh& malla, Vec3 A, Vec3 B, Vec3 C) {
    // Usa double para evitar desbordamientos al operar con coordenadas float.
    const double abX = double(B.x) - A.x;
    const double abY = double(B.y) - A.y;
    const double abZ = double(B.z) - A.z;
    const double acX = double(C.x) - A.x;
    const double acY = double(C.y) - A.y;
    const double acZ = double(C.z) - A.z;
    const double nx = abY * acZ - abZ * acY;
    const double ny = abZ * acX - abX * acZ;
    const double nz = abX * acY - abY * acX;
    const double longitud = std::hypot(nx, ny, nz);
    if (!std::isfinite(longitud) || longitud == 0.0) {
        return false;
    }

    if (malla.vertices.size() > std::numeric_limits<unsigned int>::max() - 2) {
        throw std::length_error("Demasiados vertices para los indices de Mesh");
    }
    const auto inicio = static_cast<unsigned int>(malla.vertices.size());
    const Vec3 normal{float(nx / longitud), float(ny / longitud), float(nz / longitud)};

    // Tres vertices propios permiten normales planas y UV locales por triangulo.
    malla.vertices.reserve(malla.vertices.size() + 3);
    malla.indices.reserve(malla.indices.size() + 3);
    malla.vertices.insert(malla.vertices.end(), {
        {A, normal, 0.0f, 0.0f},
        {B, normal, 1.0f, 0.0f},
        {C, normal, 0.5f, 1.0f},
    });
    malla.indices.insert(malla.indices.end(), {inicio, inicio + 1, inicio + 2});
    return true;
}
