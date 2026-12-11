#include <cassert>
#include <cmath>
#include <iostream>

#include "core/engine.hpp"
#include "systems/billboard.hpp"
#include "systems/entities.hpp"

namespace {

const char* nombrePowerUp(ast::TipoPowerUp tipo) {
    switch (tipo) {
        case ast::TipoPowerUp::Reparacion:     return "Reparacion (+35 Vida)";
        case ast::TipoPowerUp::Escudo:         return "Escudo (+40 Escudo)";
        case ast::TipoPowerUp::CadenciaRapida: return "Cadencia Rapida (8s x2 disparo)";
    }
    return "Desconocido";
}

void ejecutarPruebasUnitarias() {
    ast::SistemaEntidades sim;
    sim.probabilidadDropPowerUp = 0.0f; // Determinismo en pruebas unitarias

    // 1. Verificar aceleracion e inercia residual al soltar propulsores (+Y = adelante)
    sim.actualizarNave(ast::Vec3{0.0f, 1.0f, 0.0f}, 0.0f, 0.0f, false, 0.5f);
    const float velConEmpuje = ast::detalle_vec::longitud(sim.nave.velocidad);
    assert(velConEmpuje > 5.0f && "La nave debe acelerar con empuje activo");

    sim.actualizarNave(ast::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, false, 0.25f);
    const float velTrasInercia = ast::detalle_vec::longitud(sim.nave.velocidad);
    assert(velTrasInercia > 0.5f && velTrasInercia < velConEmpuje && "Debe conservar inercia residual y desacelerar suavemente");

    // 2. Verificar disparo desde las dos torretas superiores
    sim.actualizarNave(ast::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, true, 0.016f);
    assert(sim.proyectiles.size() == 1 && "Debe emitir un proyectil desde la torreta izquierda");
    sim.actualizarNave(ast::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, true, 0.25f);
    assert(sim.proyectiles.size() == 2 && "Debe alternar a la torreta derecha");

    // 3. Verificar fragmentacion de asteroide grande en dos medianos
    sim.proyectiles.clear();
    ast::Asteroide grande = ast::Asteroide::crear(ast::TamanoAsteroide::Grande, ast::Vec3{0.0f, 15.0f, 1.5f}, ast::Vec3{0.0f, 0.0f, 0.0f});
    grande.vida = 20.0f;
    sim.asteroides.push_back(grande);

    ast::Proyectil impacto;
    impacto.posicion = ast::Vec3{0.0f, 15.0f, 1.5f};
    impacto.dano = 25.0f;
    sim.proyectiles.push_back(impacto);

    sim.actualizarMundo(0.016f);
    assert(sim.asteroides.size() == 2 && "Un asteroide grande destruido debe fragmentarse en 2 medianos");
    assert(sim.asteroides[0].tamano == ast::TamanoAsteroide::Mediano);
    assert(sim.puntaje == 100);

    // 4. Verificar recogida y efecto de los 3 power-ups
    sim.nave.vida = 50.0f;
    sim.nave.escudo = 20.0f;

    ast::PowerUp puVida{};
    puVida.posicion = sim.nave.posicion;
    puVida.tipo = ast::TipoPowerUp::Reparacion;
    sim.powerUps.push_back(puVida);

    ast::PowerUp puEscudo{};
    puEscudo.posicion = sim.nave.posicion;
    puEscudo.tipo = ast::TipoPowerUp::Escudo;
    sim.powerUps.push_back(puEscudo);

    ast::PowerUp puCadencia{};
    puCadencia.posicion = sim.nave.posicion;
    puCadencia.tipo = ast::TipoPowerUp::CadenciaRapida;
    sim.powerUps.push_back(puCadencia);

    sim.actualizarMundo(0.016f);
    assert(sim.powerUps.empty() && "Los 3 power-ups recogidos deben consumirse");
    assert(std::fabs(sim.nave.vida - 85.0f) < 0.01f && "Reparacion debe sumar +35 de vida");
    assert(std::fabs(sim.nave.escudo - 60.0f) < 0.01f && "Escudo debe sumar +40 de escudo");
    assert(sim.nave.tiempoCadenciaRapida > 7.5f && "CadenciaRapida debe activar 8s de bonificacion");

    std::cout << "[OK] Aserciones de fisica, torretas, fragmentacion y 3 power-ups superadas.\n";
}

} // namespace

int main() {
    ejecutarPruebasUnitarias();

    ast::ConfiguracionMotor cfg{};
    cfg.titulo = "Prototipo Gabo - Fisica Nave, Torretas y Power-Ups";
    ast::Motor motor(cfg);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana.\n";
        return 1;
    }

    // Texturas procedurales diferenciadas por entidad y tipo de power-up
    const ast::SpriteTexture texAsteroide = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{210, 175, 130, 255}, ast::Color{110, 80, 50, 255});
    const ast::SpriteTexture texLaser = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 255, 255}, ast::Color{20, 180, 255, 255});

    const ast::SpriteTexture texPowerUpReparacion = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 140, 255}, ast::Color{25, 170, 55, 255});   // Verde
    const ast::SpriteTexture texPowerUpEscudo = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{110, 230, 255, 255}, ast::Color{25, 120, 230, 255});  // Cian
    const ast::SpriteTexture texPowerUpCadencia = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 240, 110, 255}, ast::Color{220, 155, 20, 255});  // Amarillo

    ast::Camera camara(
        ast::degToRad(60.0f),
        static_cast<float>(cfg.anchoFramebuffer) / static_cast<float>(cfg.altoFramebuffer),
        0.1f,
        500.0f);

    ast::SistemaEntidades sistema;
    sistema.nave.posicion = ast::Vec3{0.0f, 0.0f, 1.5f};
    sistema.nave.vida = 60.0f; // Vida inicial parcial para probar curacion
    sistema.probabilidadDropPowerUp = 0.45f;

    // Asteroides iniciales
    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Grande, ast::Vec3{-4.5f, 18.0f, 2.0f}, ast::Vec3{1.1f, -0.3f, 0.0f}));
    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Grande, ast::Vec3{5.0f, 22.0f, 1.0f}, ast::Vec3{-0.9f, -0.2f, 0.1f}));
    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Mediano, ast::Vec3{0.0f, 16.0f, 2.5f}, ast::Vec3{0.5f, 0.1f, -0.1f}));

    // Colocar los 3 tipos de power-ups frente a la cabina para prueba visual e interactiva
    ast::PowerUp pu1{};
    pu1.posicion = ast::Vec3{-2.2f, 9.0f, 1.5f};
    pu1.tipo = ast::TipoPowerUp::Reparacion;
    sistema.powerUps.push_back(pu1);

    ast::PowerUp pu2{};
    pu2.posicion = ast::Vec3{0.0f, 9.0f, 1.5f};
    pu2.tipo = ast::TipoPowerUp::Escudo;
    sistema.powerUps.push_back(pu2);

    ast::PowerUp pu3{};
    pu3.posicion = ast::Vec3{2.2f, 9.0f, 1.5f};
    pu3.tipo = ast::TipoPowerUp::CadenciaRapida;
    sistema.powerUps.push_back(pu3);

    ast::EstadoEntrada entrada{};
    ast::EstadoTiempo tiempo{};

    float yaw = 0.0f;
    float pitch = 0.0f;
    constexpr float kSensibilidadMouse = 0.004f;
    int puntajePrevio = 0;
    int powerUpsPrevios = 0;

    std::cout << "Controles:\n"
              << "  WASD / Flechas: Empuje con inercia residual (avanza con W para recoger power-ups)\n"
              << "  Clic derecho + Mouse: Rotar cabina\n"
              << "  Clic izquierdo: Disparar alternando entre las dos torretas superiores\n"
              << "Power-Ups en escena: Verde = Reparacion | Cian = Escudo | Amarillo = Cadencia Rapida\n";

    while (motor.estaActivo()) {
        motor.procesarFotograma(entrada, tiempo);
        const float dt = static_cast<float>(tiempo.deltaSegundos);

        if (entrada.miradaActiva) {
            const float deltaYaw = -entrada.deltaMirada.x * kSensibilidadMouse;
            const float nuevoPitch = std::clamp(
                pitch - entrada.deltaMirada.y * kSensibilidadMouse,
                -1.45f,
                1.45f
            );
            const float deltaPitch = nuevoPitch - pitch;

            yaw += deltaYaw;
            pitch = nuevoPitch;

            // Rotar la camara exactamente los mismos radianes que la cabina
            camara.rotate(deltaYaw, deltaPitch);
        }

        // A = izquierda (-X), D = derecha (+X), W = adelante (+Y), S = atras (-Y)
        const ast::Vec3 empuje{
            entrada.mover.x,
            entrada.mover.y,
            0.0f
        };
        const bool disparar = entrada.interactuarPulsado;

        sistema.actualizarNave(empuje, yaw, pitch, disparar, dt);
        sistema.actualizarMundo(dt);

        if (sistema.puntaje != puntajePrevio) {
            std::cout << "[systems] Puntaje: " << sistema.puntaje
                      << " | Asteroides activos: " << sistema.asteroides.size() << "\n";
            puntajePrevio = sistema.puntaje;
        }

        if (sistema.totalPowerUpsRecogidos != powerUpsPrevios) {
            std::cout << "[power-up] Recogido: " << nombrePowerUp(sistema.ultimoPowerUpRecogido)
                      << " -> Vida: " << sistema.nave.vida
                      << " | Escudo: " << sistema.nave.escudo
                      << " | Cadencia extra: " << sistema.nave.tiempoCadenciaRapida << "s\n";
            powerUpsPrevios = sistema.totalPowerUpsRecogidos;
        }

        camara.setPosition(sistema.nave.posicion);

        ast::Framebuffer& fb = motor.framebuffer();
        fb.clear(ast::Color{10, 14, 24, 255}, 1.0f);

        for (const auto& a : sistema.asteroides) {
            ast::Billboard bb{};
            bb.position = a.posicion;
            bb.size = ast::Vec2{a.radio * 2.0f, a.radio * 2.0f};
            bb.texture = &texAsteroide;
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        for (const auto& p : sistema.proyectiles) {
            ast::Billboard bb{};
            bb.position = p.posicion;
            bb.size = ast::Vec2{0.45f, 0.45f};
            bb.texture = &texLaser;
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        for (const auto& pu : sistema.powerUps) {
            ast::Billboard bb{};
            bb.position = pu.posicion;
            bb.size = ast::Vec2{pu.radio * 2.0f, pu.radio * 2.0f};
            switch (pu.tipo) {
                case ast::TipoPowerUp::Reparacion:
                    bb.texture = &texPowerUpReparacion;
                    break;
                case ast::TipoPowerUp::Escudo:
                    bb.texture = &texPowerUpEscudo;
                    break;
                case ast::TipoPowerUp::CadenciaRapida:
                    bb.texture = &texPowerUpCadencia;
                    break;
            }
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        motor.presentar();
    }
}

// Responsable: Gabo | Agente: Gemini | Modelo: Gemini | Fecha: 2026-12-06 04:00:00 -05:00