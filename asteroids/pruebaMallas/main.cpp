#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "geometria.hpp"

// Exporta una Mesh a formato OBJ (posiciones, normales, UVs y caras).
// Los indices de la malla se interpretan como triangulos.
static bool exportObj(const Mesh& mesh, const std::string& filePath) {
    if (mesh.vertices.empty()) {
        std::cerr << "Error: la malla no tiene vertices.\n";
        return false;
    }
    if (mesh.indices.empty() || mesh.indices.size() % 3 != 0) {
        std::cerr << "Error: los indices deben ser triangulos (multiplo de 3).\n";
        return false;
    }
    for (unsigned int index : mesh.indices) {
        if (index >= mesh.vertices.size()) {
            std::cerr << "Error: indice fuera de rango: " << index << '\n';
            return false;
        }
    }

    std::ofstream file(filePath, std::ios::out | std::ios::trunc);
    if (!file) {
        std::cerr << "Error: no se pudo abrir el archivo " << filePath << '\n';
        return false;
    }

    file << std::fixed << std::setprecision(6);
    file << "# Exportado manualmente desde C++\n";
    file << "o MallaManual\n";

    for (const Vertex& vertex : mesh.vertices) {
        file << "v " << vertex.position.x << ' ' << vertex.position.y << ' '
             << vertex.position.z << '\n';
    }
    for (const Vertex& vertex : mesh.vertices) {
        file << "vn " << vertex.normal.x << ' ' << vertex.normal.y << ' '
             << vertex.normal.z << '\n';
    }
    for (const Vertex& vertex : mesh.vertices) {
        file << "vt " << vertex.u << ' ' << vertex.v << '\n';
    }

    // En OBJ los indices empiezan en 1.
    for (std::size_t i = 0; i < mesh.indices.size(); i += 3) {
        const unsigned int a = mesh.indices[i] + 1;
        const unsigned int b = mesh.indices[i + 1] + 1;
        const unsigned int c = mesh.indices[i + 2] + 1;
        file << "f " << a << '/' << a << '/' << a << ' '
             << b << '/' << b << '/' << b << ' '
             << c << '/' << c << '/' << c << '\n';
    }

    return true;
}


Mesh crearPiramideParcial() {
    Mesh malla;

    const Vec3 A{-1, -1, 0};
    const Vec3 B{ 1, -1, 0};
    const Vec3 C{ 1,  1, 0};
    const Vec3 D{-1,  1, 0};
    const Vec3 cima{0, 0, 2};

    // Base: orden horario visto desde arriba para apuntar hacia -Z.
    agregarTriangulo(malla, A, C, B);
    agregarTriangulo(malla, A, D, C);

    // Caras laterales con normales hacia el exterior (+X derecha, +Y adelante, +Z arriba).
    agregarTriangulo(malla, A, B, cima);  // Trasera (-Y)
    agregarTriangulo(malla, B, C, cima);  // Derecha (+X)
    agregarTriangulo(malla, C, D, cima);  // Frontal (+Y)
    agregarTriangulo(malla, D, A, cima);  // Izquierda (-X)

    return malla;
}



int main(int argc, char** argv) {
    // Vertices creados a mano: posicion, normal y coordenadas UV (+X derecha, +Y adelante, +Z arriba).
    // Cara superior (+Z)
    Vertex v0{{-1.0f, -1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, 0.0f, 0.0f};
    Vertex v1{{ 1.0f, -1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, 1.0f, 0.0f};
    Vertex v2{{ 1.0f,  1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, 1.0f, 1.0f};
    Vertex v3{{-1.0f,  1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, 0.0f, 1.0f};
    // Cara inferior (-Z)
    Vertex v4{{ 1.0f, -1.0f, -1.0f}, {0.0f, 0.0f, -1.0f}, 0.0f, 0.0f};
    Vertex v5{{-1.0f, -1.0f, -1.0f}, {0.0f, 0.0f, -1.0f}, 1.0f, 0.0f};
    Vertex v6{{-1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, -1.0f}, 1.0f, 1.0f};
    Vertex v7{{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, -1.0f}, 0.0f, 1.0f};
    // Cara derecha (+X)
    Vertex v8 {{ 1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 0.0f}, 0.0f, 0.0f};
    Vertex v9 {{ 1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, 1.0f, 0.0f};
    Vertex v10{{ 1.0f,  1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, 1.0f, 1.0f};
    Vertex v11{{ 1.0f,  1.0f,  1.0f}, {1.0f, 0.0f, 0.0f}, 0.0f, 1.0f};
    // Cara izquierda (-X)
    Vertex v12{{-1.0f, -1.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, 0.0f, 0.0f};
    Vertex v13{{-1.0f, -1.0f,  1.0f}, {-1.0f, 0.0f, 0.0f}, 1.0f, 0.0f};
    Vertex v14{{-1.0f,  1.0f,  1.0f}, {-1.0f, 0.0f, 0.0f}, 1.0f, 1.0f};
    Vertex v15{{-1.0f,  1.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, 0.0f, 1.0f};
    // Cara frontal (+Y)
    Vertex v16{{-1.0f, 1.0f,  1.0f}, {0.0f, 1.0f, 0.0f}, 0.0f, 0.0f};
    Vertex v17{{ 1.0f, 1.0f,  1.0f}, {0.0f, 1.0f, 0.0f}, 1.0f, 0.0f};
    Vertex v18{{ 1.0f, 1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f};
    Vertex v19{{-1.0f, 1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 0.0f, 1.0f};
    // Cara trasera (-Y)
    Vertex v20{{-1.0f, -1.0f, -1.0f}, {0.0f, -1.0f, 0.0f}, 0.0f, 0.0f};
    Vertex v21{{ 1.0f, -1.0f, -1.0f}, {0.0f, -1.0f, 0.0f}, 1.0f, 0.0f};
    Vertex v22{{ 1.0f, -1.0f,  1.0f}, {0.0f, -1.0f, 0.0f}, 1.0f, 1.0f};
    Vertex v23{{-1.0f, -1.0f,  1.0f}, {0.0f, -1.0f, 0.0f}, 0.0f, 1.0f};

    std::vector<Vertex> vertices{
        v0,  v1,  v2,  v3,  v4,  v5,  v6,  v7,
        v8,  v9,  v10, v11, v12, v13, v14, v15,
        v16, v17, v18, v19, v20, v21, v22, v23,
    };

    // Dos triangulos por cada una de las seis caras del cubo.
    std::vector<unsigned int> indices{
        0,  1,  2,   0,  2,  3,
        4,  5,  6,   4,  6,  7,
        8,  9,  10,  8,  10, 11,
        12, 13, 14,  12, 14, 15,
        16, 17, 18,  16, 18, 19,
        20, 21, 22,  20, 22, 23,
    };

    Mesh mesh = crearPiramideParcial();
    //mesh.vertices = vertices;
    //mesh.indices = indices;

    const std::string outputPath = (argc > 1) ? argv[1] : "MallaManual.obj";

    if (!exportObj(mesh, outputPath)) {
        return 1;
    }

    std::cout << "Malla exportada a: " << outputPath << '\n'
              << "Vertices: " << mesh.vertices.size() << '\n'
              << "Triangulos: " << mesh.indices.size() / 3 << '\n';
    return 0;
}

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:10:00 -05:00
