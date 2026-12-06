#include <cassert>
#include <cmath>
#include <iostream>

#include "core/engine.hpp"
#include "math/camera.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"
#include "systems/billboard.hpp"
#include "systems/collision.hpp"

namespace {

void ejecutarPruebasUnitarias() {
    // 1. Verificar colision esfera-esfera (solapamiento y separacion)
    const ast::BoundingSphere s1{ast::Vec3{0.0f, 10.0f, 0.0f}, 2.0f};
    const ast::BoundingSphere s2{ast::Vec3{3.5f, 10.0f, 0.0f}, 2.0f};
    const ast::BoundingSphere s3{ast::Vec3{5.0f, 10.0f, 0.0f}, 2.0f};
    assert(ast::checkSphereSphere(s1, s2));
    assert(!ast::checkSphereSphere(s1, s3));

    const ast::Vec3 empuje = ast::computeSpherePushOut(s2, s1);
    assert(std::fabs(empuje.x - 0.5f) < 1e-4f);

    // 2. Verificar ortogonalidad del quad billboard respecto a la camara
    ast::Camera cam;
    cam.setPosition(ast::Vec3{5.0f, -5.0f, 4.0f});
    cam.lookAtTarget(ast::Vec3{0.0f, 10.0f, 0.0f});

    ast::Billboard bb{};
    bb.position = ast::Vec3{0.0f, 10.0f, 0.0f};
    bb.size = ast::Vec2{4.0f, 4.0f};

    const ast::BillboardQuad quad = ast::buildSphericalBillboardQuad(bb, cam);
    const ast::Vec3 bordeHorizontal = quad.vertices[1].position - quad.vertices[0].position;
    const ast::Vec3 bordeVertical   = quad.vertices[3].position - quad.vertices[0].position;
    assert(std::fabs(ast::dot(bordeHorizontal, cam.forward())) < 1e-4f);
    assert(std::fabs(ast::dot(bordeVertical, cam.forward())) < 1e-4f);
}

}  // namespace

int main() {
    ejecutarPruebasUnitarias();

    ast::ConfiguracionMotor cfg{};
    cfg.titulo = "Prototipo Gabo - Billboarding Esferico y Colision Esfera-Esfera";
    ast::Motor motor(cfg);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana.\n";
        return 1;
    }

    // Crear texturas pixel art procedurales
    const ast::SpriteTexture texCian = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 250, 255, 255}, ast::Color{30, 110, 220, 255});
    const ast::SpriteTexture texMorado = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{240, 150, 255, 255}, ast::Color{130, 40, 200, 255});

    // Camara libre mirando hacia +Y
    ast::Camera camara(
        ast::degToRad(60.0f),
        static_cast<float>(cfg.anchoFramebuffer) / static_cast<float>(cfg.altoFramebuffer),
        0.1f,
        500.0f);
    camara.setPosition(ast::Vec3{0.0f, 0.0f, 1.5f});

    // Entidades billboard de prueba
    ast::Billboard orbeCentral{};
    orbeCentral.position = ast::Vec3{0.0f, 12.0f, 0.0f};
    orbeCentral.size = ast::Vec2{3.5f, 3.5f};
    orbeCentral.texture = &texCian;

    ast::Billboard orbeFondo{};
    orbeFondo.position = ast::Vec3{1.2f, 18.0f, 0.5f};
    orbeFondo.size = ast::Vec2{4.5f, 4.5f};
    orbeFondo.texture = &texMorado;

    ast::Billboard orbeMovil{};
    orbeMovil.position = ast::Vec3{-5.0f, 12.0f, 0.0f};
    orbeMovil.size = ast::Vec2{2.2f, 2.2f};
    orbeMovil.texture = &texCian;

    ast::EstadoEntrada entrada{};
    ast::EstadoTiempo tiempo{};

    constexpr float kVelCamara = 12.0f;
    constexpr float kSensibilidadMouse = 0.004f;
    bool colisionPrevia = false;

    std::cout << "Controles:\n"
              << "  WASD / Flechas: Mover camara\n"
              << "  Clic derecho + Mouse: Rotar camara libre (verifica billboarding esferico)\n";

    while (motor.estaActivo()) {
        motor.procesarFotograma(entrada, tiempo);

        // Control de camara libre
        if (entrada.miradaActiva) {
            camara.rotate(
                -entrada.deltaMirada.x * kSensibilidadMouse,
                -entrada.deltaMirada.y * kSensibilidadMouse);
        }
        camara.moveLocal(ast::Vec3{
            -entrada.mover.x * kVelCamara * tiempo.deltaSegundos,
            entrada.mover.y * kVelCamara * tiempo.deltaSegundos,
            0.0f
        });

        // Oscilar el orbe movil en X para probar colision esfera-esfera en vivo
        const float t = static_cast<float>(tiempo.tiempoAcumulado);
        orbeMovil.position.x = std::sin(t * 1.8f) * 4.5f;

        const ast::BoundingSphere esferaCentral{orbeCentral.position, 1.5f};
        const ast::BoundingSphere esferaMovil{orbeMovil.position, 1.0f};
        const bool hayColision = ast::checkSphereSphere(esferaCentral, esferaMovil);

        if (hayColision) {
            orbeCentral.tint = ast::Color{255, 90, 90, 255};
            orbeMovil.tint   = ast::Color{255, 220, 80, 255};
            if (!colisionPrevia) {
                std::cout << "[systems] COLISION ESFERA-ESFERA detectada en t=" << t << "s\n";
            }
        } else {
            orbeCentral.tint = ast::Color{255, 255, 255, 255};
            orbeMovil.tint   = ast::Color{255, 255, 255, 255};
        }
        colisionPrevia = hayColision;

        // Renderizado por software sobre el Framebuffer
        ast::Framebuffer& fb = motor.framebuffer();
        fb.clear(ast::Color{10, 14, 24, 255}, 1.0f);

        // Dibujamos primero el mas cercano para verificar que el Z-Buffer ocluye al de atras
        ast::renderBillboardToFramebuffer(fb, orbeCentral, camara);
        ast::renderBillboardToFramebuffer(fb, orbeMovil, camara);
        ast::renderBillboardToFramebuffer(fb, orbeFondo, camara);

        motor.presentar();
    }

    return 0;
}

// Responsable: Gabo | Agente: Gemini | Fecha: 2026-12-06 02:47:00 -05:00