#include "geometry/ObjLoader.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace ast {
namespace {

struct FaceCorner {
    int vIndex = -1;
    int vtIndex = -1;
    int vnIndex = -1;
};

[[nodiscard]] bool ResolveObjIndex(int rawIndex, std::size_t count, int& outZeroBased) noexcept {
    if (rawIndex > 0) {
        const std::size_t idx = static_cast<std::size_t>(rawIndex - 1);
        if (idx >= count) {
            return false;
        }
        outZeroBased = static_cast<int>(idx);
        return true;
    }
    if (rawIndex < 0) {
        const std::ptrdiff_t idx = static_cast<std::ptrdiff_t>(count) + rawIndex;
        if (idx < 0 || static_cast<std::size_t>(idx) >= count) {
            return false;
        }
        outZeroBased = static_cast<int>(idx);
        return true;
    }
    return false;
}

[[nodiscard]] bool ParseIntToken(const std::string& text, int& outValue) noexcept {
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        const int value = std::stoi(text, &pos);
        if (pos != text.size()) {
            return false;
        }
        outValue = value;
        return true;
    } catch (...) {
        return false;
    }
}

[[nodiscard]] bool ParseFaceCorner(
    const std::string& token,
    std::size_t vCount,
    std::size_t vtCount,
    std::size_t vnCount,
    FaceCorner& outCorner) noexcept {
    const std::size_t firstSlash = token.find('/');
    if (firstSlash == std::string::npos) {
        int rawV = 0;
        if (!ParseIntToken(token, rawV) || !ResolveObjIndex(rawV, vCount, outCorner.vIndex)) {
            return false;
        }
        return true;
    }

    const std::string vPart = token.substr(0, firstSlash);
    int rawV = 0;
    if (!ParseIntToken(vPart, rawV) || !ResolveObjIndex(rawV, vCount, outCorner.vIndex)) {
        return false;
    }

    const std::size_t secondSlash = token.find('/', firstSlash + 1);
    if (secondSlash == std::string::npos) {
        const std::string vtPart = token.substr(firstSlash + 1);
        if (!vtPart.empty()) {
            int rawVt = 0;
            if (!ParseIntToken(vtPart, rawVt) || !ResolveObjIndex(rawVt, vtCount, outCorner.vtIndex)) {
                return false;
            }
        }
        return true;
    }

    const std::string vtPart = token.substr(firstSlash + 1, secondSlash - firstSlash - 1);
    if (!vtPart.empty()) {
        int rawVt = 0;
        if (!ParseIntToken(vtPart, rawVt) || !ResolveObjIndex(rawVt, vtCount, outCorner.vtIndex)) {
            return false;
        }
    }

    const std::string vnPart = token.substr(secondSlash + 1);
    if (!vnPart.empty()) {
        int rawVn = 0;
        if (!ParseIntToken(vnPart, rawVn) || !ResolveObjIndex(rawVn, vnCount, outCorner.vnIndex)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] Vec3 ComputeFlatNormal(const Vec3& a, const Vec3& b, const Vec3& c) noexcept {
    const double abX = static_cast<double>(b.x) - a.x;
    const double abY = static_cast<double>(b.y) - a.y;
    const double abZ = static_cast<double>(b.z) - a.z;
    const double acX = static_cast<double>(c.x) - a.x;
    const double acY = static_cast<double>(c.y) - a.y;
    const double acZ = static_cast<double>(c.z) - a.z;

    const double nx = abY * acZ - abZ * acY;
    const double ny = abZ * acX - abX * acZ;
    const double nz = abX * acY - abY * acX;
    const double len = std::hypot(nx, ny, nz);
    if (!std::isfinite(len) || len == 0.0) {
        return Vec3{0.0f, 0.0f, 1.0f};
    }
    return Vec3{
        static_cast<float>(nx / len),
        static_cast<float>(ny / len),
        static_cast<float>(nz / len),
    };
}

[[nodiscard]] Vec3 NormalizeSafe(const Vec3& v) noexcept {
    const double len = std::hypot(
        static_cast<double>(v.x),
        static_cast<double>(v.y),
        static_cast<double>(v.z));
    if (!std::isfinite(len) || len == 0.0) {
        return Vec3{0.0f, 0.0f, 1.0f};
    }
    return Vec3{
        static_cast<float>(v.x / len),
        static_cast<float>(v.y / len),
        static_cast<float>(v.z / len),
    };
}

void SetError(std::string* outError, const std::string& message) {
    if (outError != nullptr) {
        *outError = message;
    }
}

}  // namespace

bool LoadObj(const std::string& filePath, Mesh& outMesh, std::string* outError) {
    outMesh.vertices.clear();
    outMesh.indices.clear();

    std::ifstream file(filePath);
    if (!file) {
        SetError(outError, "No se pudo abrir el archivo OBJ: " + filePath);
        return false;
    }

    std::vector<Vec3> positions;
    std::vector<Vec2> texCoords;
    std::vector<Vec3> normals;
    std::map<std::tuple<int, int, int>, std::uint32_t> vertexCache;

    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        std::istringstream iss(line);
        std::string prefix;
        if (!(iss >> prefix) || prefix[0] == '#') {
            continue;
        }

        if (prefix == "v") {
            Vec3 p{};
            if (!(iss >> p.x >> p.y >> p.z)) {
                outMesh.vertices.clear();
                outMesh.indices.clear();
                SetError(outError, "Vertice 'v' invalido en linea " + std::to_string(lineNumber));
                return false;
            }
            positions.push_back(p);
        } else if (prefix == "vt") {
            Vec2 uv{};
            if (!(iss >> uv.x >> uv.y)) {
                outMesh.vertices.clear();
                outMesh.indices.clear();
                SetError(outError, "Coordenada UV 'vt' invalida en linea " + std::to_string(lineNumber));
                return false;
            }
            texCoords.push_back(uv);
        } else if (prefix == "vn") {
            Vec3 n{};
            if (!(iss >> n.x >> n.y >> n.z)) {
                outMesh.vertices.clear();
                outMesh.indices.clear();
                SetError(outError, "Normal 'vn' invalida en linea " + std::to_string(lineNumber));
                return false;
            }
            normals.push_back(NormalizeSafe(n));
        } else if (prefix == "f") {
            std::vector<FaceCorner> polygon;
            std::string token;
            while (iss >> token) {
                FaceCorner corner;
                if (!ParseFaceCorner(token, positions.size(), texCoords.size(), normals.size(), corner)) {
                    outMesh.vertices.clear();
                    outMesh.indices.clear();
                    SetError(outError, "Indice de cara 'f' invalido en linea " + std::to_string(lineNumber));
                    return false;
                }
                polygon.push_back(corner);
            }

            if (polygon.size() < 3) {
                outMesh.vertices.clear();
                outMesh.indices.clear();
                SetError(outError, "Cara con menos de 3 vertices en linea " + std::to_string(lineNumber));
                return false;
            }

            for (std::size_t i = 1; i + 1 < polygon.size(); ++i) {
                const FaceCorner tri[3] = {polygon[0], polygon[i], polygon[i + 1]};
                const bool allHaveNormals =
                    tri[0].vnIndex >= 0 && tri[1].vnIndex >= 0 && tri[2].vnIndex >= 0;
                const Vec3 flatNormal = allHaveNormals
                    ? Vec3{}
                    : ComputeFlatNormal(
                          positions[static_cast<std::size_t>(tri[0].vIndex)],
                          positions[static_cast<std::size_t>(tri[1].vIndex)],
                          positions[static_cast<std::size_t>(tri[2].vIndex)]);

                for (const FaceCorner& c : tri) {
                    const Vec3 pos = positions[static_cast<std::size_t>(c.vIndex)];
                    const Vec2 uv = (c.vtIndex >= 0)
                        ? texCoords[static_cast<std::size_t>(c.vtIndex)]
                        : Vec2{0.0f, 0.0f};
                    const Vec3 norm = (c.vnIndex >= 0)
                        ? normals[static_cast<std::size_t>(c.vnIndex)]
                        : flatNormal;

                    if (allHaveNormals) {
                        const auto key = std::make_tuple(c.vIndex, c.vtIndex, c.vnIndex);
                        const auto it = vertexCache.find(key);
                        if (it != vertexCache.end()) {
                            outMesh.indices.push_back(it->second);
                            continue;
                        }
                        const auto newIndex = static_cast<std::uint32_t>(outMesh.vertices.size());
                        outMesh.vertices.push_back(Vertex{pos, norm, uv});
                        vertexCache.emplace(key, newIndex);
                        outMesh.indices.push_back(newIndex);
                    } else {
                        const auto newIndex = static_cast<std::uint32_t>(outMesh.vertices.size());
                        outMesh.vertices.push_back(Vertex{pos, norm, uv});
                        outMesh.indices.push_back(newIndex);
                    }
                }
            }
        }
    }

    if (outMesh.vertices.empty() || outMesh.indices.empty() || (outMesh.indices.size() % 3) != 0) {
        outMesh.vertices.clear();
        outMesh.indices.clear();
        SetError(outError, "El archivo OBJ no contiene triangulos validos: " + filePath);
        return false;
    }

    return true;
}

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:44:00 -05:00
