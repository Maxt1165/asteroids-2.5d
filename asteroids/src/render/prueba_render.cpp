#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

#include "core/engine.hpp"
#include "geometry/AsteroidGenerator.hpp"
#include "geometry/mesh.hpp"
#include "math/camera.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"
#include "render/primitives.hpp"
#include "render/rasterizer.hpp"
#include "systems/billboard.hpp"

namespace {

ast::Mesh crearCuboPrueba(float lado = 3.0f) {
    const float h = lado * 0.5f;
    ast::Mesh mesh{};

    const auto agregarCara = [&](
        const ast::Vec3& v0,
        const ast::Vec3& v1,
        const ast::Vec3& v2,
        const ast::Vec3& v3,
        const ast::Vec3& normal)
    {
        const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back(ast::Vertex{v0, normal, ast::Vec2{0.0f, 1.0f}});
        mesh.vertices.push_back(ast::Vertex{v1, normal, ast::Vec2{1.0f, 1.0f}});
        mesh.vertices.push_back(ast::Vertex{v2, normal, ast::Vec2{1.0f, 0.0f}});
        mesh.vertices.push_back(ast::Vertex{v3, normal, ast::Vec2{0.0f, 0.0f}});

        mesh.indices.push_back(base + 0);
        mesh.indices.push_back(base + 1);
        mesh.indices.push_back(base + 2);
        mesh.indices.push_back(base + 0);
        mesh.indices.push_back(base + 2);
        mesh.indices.push_back(base + 3);
    };

        agregarCara({-h, -h, -h}, { h, -h, -h}, { h, -h,  h}, {-h, -h,  h}, { 0.0f, -1.0f,  0.0f});  // Frente (-Y)
    agregarCara({ h,  h, -h}, {-h,  h, -h}, {-h,  h,  h}, { h,  h,  h}, { 0.0f,  1.0f,  0.0f});  // Atras (+Y)
    agregarCara({ h, -h, -h}, { h,  h, -h}, { h,  h,  h}, { h, -h,  h}, { 1.0f,  0.0f,  0.0f});  // Derecha (+X)
    agregarCara({-h,  h, -h}, {-h, -h, -h}, {-h, -h,  h}, {-h,  h,  h}, {-1.0f,  0.0f,  0.0f});  // Izquierda (-X)
    agregarCara({-h, -h,  h}, { h, -h,  h}, { h,  h,  h}, {-h,  h,  h}, { 0.0f,  0.0f,  1.0f});  // Arriba (+Z)
    agregarCara({-h,  h, -h}, { h,  h, -h}, { h, -h, -h}, {-h, -h, -h}, { 0.0f,  0.0f, -1.0f});  // Abajo (-Z)

    return mesh;
}

void ejecutarPruebasUnitarias() {
    ast::Framebuffer fb{};
    fb.resize(64, 64);

    const ast::Color rojo{255, 0, 0, 255};
    const ast::Color verde{0, 255, 0, 255};
    fb.clear();
    ast::drawLineDDA(fb, 4, 4, 20, 12, rojo);
    assert(fb.color[fb.pixelIndex(4, 4)] == rojo);
    assert(fb.color[fb.pixelIndex(20, 12)] == rojo);
    ast::drawLineDDA(fb, 10, 10, 10, 10, verde);
    assert(fb.color[fb.pixelIndex(10, 10)] == verde);
    ast::drawLineDDA(fb, -10, -10, 80, 80, rojo);  // No debe fallar fuera de limites

    fb.clear();
    ast::drawLineBresenham(fb, 60, 50, 10, 15, verde);
    assert(fb.color[fb.pixelIndex(60, 50)] == verde);
    assert(fb.color[fb.pixelIndex(10, 15)] == verde);

    fb.clear();
    ast::RenderMaterial matSolido{};
    matSolido.baseColor = ast::Color{200, 100, 50, 255};
    matSolido.ambient = 1.0f;
    matSolido.diffuse = 0.0f;
    const ast::ScreenVertex d0{10.0f, 10.0f, 0.5f, 1.0f, {0, -1, 0}, {0, 0}};
    const ast::ScreenVertex d1{20.0f, 20.0f, 0.5f, 1.0f, {0, -1, 0}, {0, 0}};
    const ast::ScreenVertex d2{30.0f, 30.0f, 0.5f, 1.0f, {0, -1, 0}, {0, 0}};
    ast::rasterizeTriangle(fb, d0, d1, d2, matSolido, ast::Vec3{0, -1, 1});
    assert(fb.depth[fb.pixelIndex(20, 20)] == 1.0f);

    fb.clear();
    const std::vector<ast::ScreenVertex> quad{
        {10.0f, 40.0f, 0.5f, 1.0f, {0, -1, 0}, {0, 1}},
        {40.0f, 40.0f, 0.5f, 1.0f, {0, -1, 0}, {1, 1}},
        {40.0f, 10.0f, 0.5f, 1.0f, {0, -1, 0}, {1, 0}},
        {10.0f, 10.0f, 0.5f, 1.0f, {0, -1, 0}, {0, 0}},
    };
    ast::rasterizePolygon(fb, quad, matSolido, ast::Vec3{0, -1, 1});
    assert(fb.color[fb.pixelIndex(25, 25)] == matSolido.baseColor);
    assert(std::fabs(fb.depth[fb.pixelIndex(25, 25)] - 0.5f) < 1e-4f);

    const ast::ScreenVertex near0{10.0f, 50.0f, 0.3f, 1.0f, {0, -1, 0}, {0, 1}};
    const ast::ScreenVertex near1{50.0f, 50.0f, 0.3f, 1.0f, {0, -1, 0}, {1, 1}};
    const ast::ScreenVertex near2{30.0f, 10.0f, 0.3f, 1.0f, {0, -1, 0}, {0.5f, 0}};

    const ast::ScreenVertex far0{10.0f, 50.0f, 0.7f, 1.0f, {0, -1, 0}, {0, 1}};
    const ast::ScreenVertex far1{50.0f, 50.0f, 0.7f, 1.0f, {0, -1, 0}, {1, 1}};
    const ast::ScreenVertex far2{30.0f, 10.0f, 0.7f, 1.0f, {0, -1, 0}, {0.5f, 0}};

    ast::RenderMaterial matCerca = matSolido;
    matCerca.baseColor = ast::Color{40, 220, 90, 255};
    ast::RenderMaterial matLejos = matSolido;
    matLejos.baseColor = ast::Color{220, 40, 40, 255};

    fb.clear();
    ast::rasterizeTriangle(fb, near0, near1, near2, matCerca, ast::Vec3{0, -1, 1});
    ast::rasterizeTriangle(fb, far0, far1, far2, matLejos, ast::Vec3{0, -1, 1});
    assert(fb.color[fb.pixelIndex(30, 35)] == matCerca.baseColor);
    assert(std::fabs(fb.depth[fb.pixelIndex(30, 35)] - 0.3f) < 1e-4f);

    fb.clear();
    ast::rasterizeTriangle(fb, far0, far1, far2, matLejos, ast::Vec3{0, -1, 1});
    ast::rasterizeTriangle(fb, near0, near1, near2, matCerca, ast::Vec3{0, -1, 1});
    assert(fb.color[fb.pixelIndex(30, 35)] == matCerca.baseColor);
    assert(std::fabs(fb.depth[fb.pixelIndex(30, 35)] - 0.3f) < 1e-4f);

    ast::Camera cam(ast::degToRad(60.0f), 1.0f, 0.1f, 200.0f);
    cam.setPosition(ast::Vec3{0.0f, 0.0f, 0.0f});
    fb.clear();
    ast::renderLine3D(fb, ast::Vec3{-1.0f, -5.0f, 0.0f}, ast::Vec3{1.0f, -2.0f, 0.0f}, cam, rojo);
    bool algoPintadoDetras = false;
    for (float d : fb.depth) {
        if (d < 1.0f) {
            algoPintadoDetras = true;
            break;
        }
    }
    assert(!algoPintadoDetras);

  
    const ast::Mesh cubo = crearCuboPrueba(2.0f);
    fb.clear();
    ast::renderMesh(fb, cubo, ast::T(0.0f, 8.0f, 0.0f), cam, ast::Vec3{0.4f, -0.7f, 0.6f}, matCerca);
    assert(fb.depth[fb.pixelIndex(32, 32)] < 1.0f);
}

}  

int main() {
    ejecutarPruebasUnitarias();

    ast::ConfiguracionMotor cfg{};
    cfg.titulo = "Prototipo Daniel - Rasterizador 3D, Z-Buffer, UV y Lineas 3D";
    ast::Motor motor(cfg);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana.\n";
        return 1;
    }

    const ast::Mesh cubo = crearCuboPrueba(3.2f);
    ast::AsteroidParams paramsAsteroide{};
    paramsAsteroide.radius = 2.6f;
    paramsAsteroide.deformPoints = 9;
    paramsAsteroide.weight = 4.5f;
    paramsAsteroide.seed = 42;
    const ast::Mesh asteroide = ast::GenerateProceduralAsteroid(paramsAsteroide);

    const ast::Texture texturaTablero = ast::Texture::createCheckerboard(32, 32, 4);
    const ast::SpriteTexture texOrbe = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 250, 255, 255}, ast::Color{30, 110, 220, 255});

    ast::Camera camara(
        ast::degToRad(60.0f),
        static_cast<float>(cfg.anchoFramebuffer) / static_cast<float>(cfg.altoFramebuffer),
        0.1f,
        500.0f);
    camara.setPosition(ast::Vec3{0.0f, -6.0f, 2.5f});
    camara.lookAtTarget(ast::Vec3{0.0f, 10.0f, 0.0f});

    ast::Billboard orbe{};
    orbe.size = ast::Vec2{2.6f, 2.6f};
    orbe.texture = &texOrbe;

    const ast::Vec3 luzMundo = ast::normalize(ast::Vec3{0.45f, -0.65f, 0.75f});

    ast::EstadoEntrada entrada{};
    ast::EstadoTiempo tiempo{};
    constexpr float kVelCamara = 12.0f;
    constexpr float kSensibilidadMouse = 0.004f;
    int modoRender = 0;  

    std::cout << "Pruebas unitarias de render OK.\n"
              << "Controles:\n"
              << "  WASD / Flechas: Mover camara\n"
              << "  Clic derecho + Mouse: Rotar camara libre\n"
              << "  Clic izquierdo: Alternar modo (Texturizado / Solido / Alambrico)\n";

    while (motor.estaActivo()) {
        motor.procesarFotograma(entrada, tiempo);

        if (entrada.miradaActiva) {
            camara.rotate(
                -entrada.deltaMirada.x * kSensibilidadMouse,
                -entrada.deltaMirada.y * kSensibilidadMouse);
        }
        camara.moveLocal(ast::Vec3{
            entrada.mover.x * kVelCamara * tiempo.deltaSegundos,
            entrada.mover.y * kVelCamara * tiempo.deltaSegundos,
            0.0f,
        });

        if (entrada.interactuarPulsado) {
            modoRender = (modoRender + 1) % 3;
        }

        const float t = static_cast<float>(tiempo.tiempoAcumulado);
        const ast::Mat4 modelCubo =
            ast::T(-3.2f, 10.0f, 0.0f) * ast::Rz(t * 0.9f) * ast::Rx(t * 0.55f);
        const ast::Mat4 modelAsteroide =
            ast::T(3.5f, 11.5f, 0.4f) * ast::Raxis(ast::Vec3{0.3f, 0.5f, 1.0f}, t * 0.7f);

        orbe.position = ast::Vec3{
            -3.2f + std::cos(t * 1.3f) * 3.8f,
            10.0f + std::sin(t * 1.3f) * 3.8f,
            0.4f,
        };

        ast::RenderMaterial matCubo{};
        matCubo.baseColor = (modoRender == 1) ? ast::Color{90, 175, 245, 255} : ast::Color{255, 255, 255, 255};
        matCubo.texture = (modoRender == 0) ? &texturaTablero : nullptr;
        matCubo.wireframe = (modoRender == 2);

        ast::RenderMaterial matAsteroide{};
        matAsteroide.baseColor = ast::Color{170, 155, 140, 255};
        matAsteroide.wireframe = (modoRender == 2);

        ast::Framebuffer& fb = motor.framebuffer();
        fb.clear(ast::Color{10, 14, 24, 255}, 1.0f);

        ast::renderMesh(fb, cubo, modelCubo, camara, luzMundo, matCubo);
        ast::renderMesh(fb, asteroide, modelAsteroide, camara, luzMundo, matAsteroide);

        ast::renderBillboardToFramebuffer(fb, orbe, camara);

        ast::renderAABBWireframe(
            fb,
            ast::Vec3{-12.0f, -2.0f, -6.0f},
            ast::Vec3{12.0f, 24.0f, 8.0f},
            camara,
            ast::Color{50, 120, 180, 255});

        ast::renderLine3D(
            fb,
            ast::Vec3{-3.2f, 10.0f, 0.0f},
            ast::Vec3{3.5f, 11.5f, 0.4f},
            camara,
            ast::Color{255, 80, 90, 255});

        motor.presentar();
    }

    return 0;
}

