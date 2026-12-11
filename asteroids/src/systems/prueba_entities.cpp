#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

#include "core/engine.hpp"
#include "math/vec.hpp"
#include "systems/billboard.hpp"
#include "systems/entities.hpp"

namespace {

const char* nombrePowerUp(ast::TipoPowerUp tipo) {
    switch (tipo) {
        case ast::TipoPowerUp::Reparacion:     return "Reparacion (+35 HP)";
        case ast::TipoPowerUp::CadenciaRapida: return "Cadencia Rapida (8s x2)";
        case ast::TipoPowerUp::SobrecargaDano: return "Sobrecarga Dano (8s x1.5)";
    }
    return "Desconocido";
}

void ejecutarPruebasUnitarias() {
    ast::SistemaEntidades sim;
    sim.probabilidadDropPowerUp = 0.0f; // Determinismo en pruebas unitarias

    // 1. Verificar aceleracion e inercia residual > 0.0f al soltar propulsores (GDD 3.1)
    sim.actualizarNave(ast::Vec3{0.0f, 1.0f, 0.0f}, 0.0f, 0.0f, 0.5f);
    const float velConEmpuje = ast::magnitude(sim.nave.velocidad);
    assert(velConEmpuje > 5.0f && "La nave debe acelerar con empuje activo");

    sim.actualizarNave(ast::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 5.0f);
    const float velTrasInercia = ast::magnitude(sim.nave.velocidad);
    assert(std::fabs(velTrasInercia - sim.nave.velocidadMinimaResidual) < 0.01f &&
           "La nave debe mantener velocidad minima residual > 0.0 y nunca detenerse en 0.0");

    // 2. Verificar contencion/rebote contra limites cerrados AABB (GDD 3.2)
    sim.nave.posicion = ast::Vec3{sim.limiteArena - 0.5f, 0.0f, 1.5f};
    sim.nave.velocidad = ast::Vec3{10.0f, 0.0f, 0.0f};
    sim.actualizarNave(ast::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.2f);
    assert(sim.nave.posicion.x <= sim.limiteArena - sim.nave.radioColision + 0.001f &&
           "La nave debe contenerse dentro del AABB del sector");
    assert(sim.nave.velocidad.x < 0.0f && "La velocidad debe rebotar al chocar con la barrera AABB");

    // 3. Verificar torretas alineadas a nave.obj, disparo automatico y stats base (2 proy/s, 10 dano)
    sim.nave.posicion = ast::Vec3{0.0f, 0.0f, 1.5f};
    sim.nave.velocidad = ast::Vec3{0.0f, 0.35f, 0.0f};
    sim.nave.temporizadorDisparo = 0.0f;
    sim.proyectiles.clear();

    assert(std::fabs(sim.nave.offsetTorretaDer.x - 2.50f) < 0.001f);
    assert(std::fabs(sim.nave.danoBaseProyectil - 10.0f) < 0.001f);

    sim.actualizarNave(ast::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.016f);
    assert(sim.proyectiles.size() == 1 && "Debe disparar automaticamente desde la torreta izquierda");
    assert(sim.proyectiles[0].posicion.x < 0.0f);

    sim.actualizarNave(ast::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.51f);
    assert(sim.proyectiles.size() == 2 && "Debe emitir el segundo proyectil dentro de 1s desde la torreta derecha");
    assert(sim.proyectiles[1].posicion.x > 0.0f);

    // 4. Verificar destruccion de asteroide: empuje radial + fragmentos visuales sin colision + 5 XP (GDD 3.4)
    sim.proyectiles.clear();
    ast::Asteroide objetivo = ast::Asteroide::crear(
        ast::TamanoAsteroide::Grande, ast::Vec3{0.0f, 15.0f, 1.5f}, ast::Vec3{0.0f, 0.0f, 0.0f});
    objetivo.vida = 10.0f;
    sim.asteroides.push_back(objetivo);

    ast::Asteroide vecino = ast::Asteroide::crear(
        ast::TamanoAsteroide::Mediano, ast::Vec3{4.5f, 15.0f, 1.5f}, ast::Vec3{0.0f, 0.0f, 0.0f});
    sim.asteroides.push_back(vecino);

    ast::Proyectil impacto;
    impacto.posicion = ast::Vec3{0.0f, 15.0f, 1.5f};
    impacto.dano = 10.0f;
    impacto.esDeJugador = true;
    sim.proyectiles.push_back(impacto);

    sim.actualizarMundo(0.016f);
    assert(sim.asteroides.size() == 1 && "No debe subdividirse en asteroides colisionables");
    assert(sim.asteroides[0].velocidad.x > 0.5f && "La explosion radial debe empujar al asteroide vecino");
    assert(!sim.fragmentosVisuales.empty() && "Debe generar fragmentos visuales sin colision");
    assert(sim.orbesXP.size() == 1 && std::fabs(sim.orbesXP[0].valorXP - 5.0f) < 0.01f &&
           "Destruir un asteroide debe soltar 5 XP");

    // 5. Verificar enemigo con IA, su drop de 3 XP y subida de nivel en 20 XP (GDD 3.3 y 3.5)
    ast::Enemigo enemigo;
    enemigo.posicion = ast::Vec3{0.0f, 22.0f, 1.5f};
    enemigo.vida = 10.0f;
    sim.enemigos.push_back(enemigo);

    ast::Proyectil impactoEnemigo;
    impactoEnemigo.posicion = ast::Vec3{0.0f, 22.0f, 1.5f};
    impactoEnemigo.dano = 10.0f;
    impactoEnemigo.esDeJugador = true;
    sim.proyectiles.push_back(impactoEnemigo);

    sim.actualizarMundo(0.016f);
    assert(sim.enemigos.empty() && "El enemigo derrotado debe eliminarse");
    assert(sim.orbesXP.size() == 2 && std::fabs(sim.orbesXP[1].valorXP - 3.0f) < 0.01f &&
           "Destruir un enemigo debe soltar 3 XP");

    // Mover orbes al jugador y completar 20 XP para subir de nivel 1 -> 2
    for (auto& orb : sim.orbesXP) {
        orb.posicion = sim.nave.posicion;
    }
    ast::OrbeXP orbExtra;
    orbExtra.posicion = sim.nave.posicion;
    orbExtra.valorXP = 12.0f;
    sim.orbesXP.push_back(orbExtra);

    sim.actualizarMundo(0.016f);
    assert(sim.nivel == 2 && sim.pendienteSeleccionMejora && "Al llegar a 20 XP debe subir a nivel 2");
    assert(sim.aplicarTarjetaMejora(1) && !sim.pendienteSeleccionMejora);

    // 6. Verificar recogida y efecto de los 3 power-ups actuales
    sim.nave.vida = 50.0f;

    ast::PowerUp puVida{};
    puVida.posicion = sim.nave.posicion;
    puVida.tipo = ast::TipoPowerUp::Reparacion;
    sim.powerUps.push_back(puVida);

    ast::PowerUp puCadencia{};
    puCadencia.posicion = sim.nave.posicion;
    puCadencia.tipo = ast::TipoPowerUp::CadenciaRapida;
    sim.powerUps.push_back(puCadencia);

    ast::PowerUp puDano{};
    puDano.posicion = sim.nave.posicion;
    puDano.tipo = ast::TipoPowerUp::SobrecargaDano;
    sim.powerUps.push_back(puDano);

    sim.actualizarMundo(0.016f);
    assert(sim.powerUps.empty() && "Los 3 power-ups recogidos deben consumirse");
    assert(std::fabs(sim.nave.vida - 85.0f) < 0.01f && "Reparacion debe sumar +35 HP");
    assert(sim.nave.tiempoCadenciaRapida > 7.5f && "CadenciaRapida debe activar 8s de bonificacion");
    assert(sim.nave.tiempoSobrecargaDano > 7.5f && "SobrecargaDano debe activar 8s de bonificacion");

    std::cout << "[OK] Aserciones de AABB, inercia residual, disparo auto, radial/visuales, enemigos, XP y power-ups superadas.\n";
}

} // namespace

int main() {
    ejecutarPruebasUnitarias();

    ast::ConfiguracionMotor cfg{};
    cfg.titulo = "Prototipo Gabo - Fisica AABB, Disparo Auto, Enemigos y XP";
    ast::Motor motor(cfg);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana.\n";
        return 1;
    }

    const ast::SpriteTexture texAsteroide = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{210, 175, 130, 255}, ast::Color{110, 80, 50, 255});
    const ast::SpriteTexture texFragmento = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{170, 140, 105, 255}, ast::Color{90, 65, 45, 255});
    const ast::SpriteTexture texEnemigo = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 95, 135, 255}, ast::Color{175, 35, 95, 255});
    const ast::SpriteTexture texLaser = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 255, 255}, ast::Color{20, 180, 255, 255});
    const ast::SpriteTexture texLaserEnemigo = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 110, 90, 255}, ast::Color{210, 30, 30, 255});
    const ast::SpriteTexture texOrbeXP = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 240, 90, 255}, ast::Color{220, 170, 20, 255});

    const ast::SpriteTexture texPowerUpReparacion = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 140, 255}, ast::Color{25, 170, 55, 255});
    const ast::SpriteTexture texPowerUpCadencia = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{110, 230, 255, 255}, ast::Color{25, 120, 230, 255});
    const ast::SpriteTexture texPowerUpDano = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 145, 245, 255}, ast::Color{185, 45, 195, 255});

    ast::Camera camara(
        ast::degToRad(60.0f),
        static_cast<float>(cfg.anchoFramebuffer) / static_cast<float>(cfg.altoFramebuffer),
        0.1f,
        500.0f);

    ast::SistemaEntidades sistema;
    sistema.nave.posicion = ast::Vec3{0.0f, 0.0f, 1.5f};
    sistema.nave.vida = 65.0f;
    sistema.probabilidadDropPowerUp = 0.45f;

    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Grande, ast::Vec3{-4.5f, 18.0f, 2.0f}, ast::Vec3{1.1f, -0.3f, 0.0f}));
    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Grande, ast::Vec3{5.0f, 22.0f, 1.0f}, ast::Vec3{-0.9f, -0.2f, 0.1f}));
    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Mediano, ast::Vec3{0.0f, 16.0f, 2.5f}, ast::Vec3{0.5f, 0.1f, -0.1f}));

    ast::Enemigo e1{};
    e1.posicion = ast::Vec3{-6.0f, 24.0f, 2.0f};
    sistema.enemigos.push_back(e1);

    ast::PowerUp pu1{};
    pu1.posicion = ast::Vec3{-2.2f, 9.0f, 1.5f};
    pu1.tipo = ast::TipoPowerUp::Reparacion;
    sistema.powerUps.push_back(pu1);

    ast::PowerUp pu2{};
    pu2.posicion = ast::Vec3{0.0f, 9.0f, 1.5f};
    pu2.tipo = ast::TipoPowerUp::CadenciaRapida;
    sistema.powerUps.push_back(pu2);

    ast::PowerUp pu3{};
    pu3.posicion = ast::Vec3{2.2f, 9.0f, 1.5f};
    pu3.tipo = ast::TipoPowerUp::SobrecargaDano;
    sistema.powerUps.push_back(pu3);

    ast::EstadoEntrada entrada{};
    ast::EstadoTiempo tiempo{};

    float yaw = 0.0f;
    float pitch = 0.0f;
    constexpr float kSensibilidadMouse = 0.004f;
    int puntajePrevio = 0;
    int powerUpsPrevios = 0;
    int nivelPrevio = 1;

    std::cout << "Controles:\n"
              << "  WASD / Flechas: Empuje con inercia residual minima > 0\n"
              << "  Clic derecho + Mouse: Rotar cabina (disparo laser automatico activo)\n"
              << "  Teclas 1/2/3: Elegir tarjeta de mejora al subir de nivel (20 XP)\n";

    while (motor.estaActivo()) {
        motor.procesarFotograma(entrada, tiempo);
        const float dt = static_cast<float>(tiempo.deltaSegundos);

        if (sistema.pendienteSeleccionMejora) {
            if (entrada.opcionMejora >= 1 && entrada.opcionMejora <= 3) {
                sistema.aplicarTarjetaMejora(entrada.opcionMejora);
            }
        } else {
            if (entrada.miradaActiva) {
                const float deltaYaw = -entrada.deltaMirada.x * kSensibilidadMouse;
                const float nuevoPitch = std::clamp(
                    pitch - entrada.deltaMirada.y * kSensibilidadMouse,
                    -1.45f,
                    1.45f);
                const float deltaPitch = nuevoPitch - pitch;

                yaw += deltaYaw;
                pitch = nuevoPitch;
                camara.rotate(deltaYaw, deltaPitch);
            }

            const ast::Vec3 empuje{entrada.mover.x, entrada.mover.y, entrada.vertical};
            sistema.actualizarNave(empuje, yaw, pitch, dt);
            sistema.actualizarMundo(dt);
        }

        if (sistema.puntaje != puntajePrevio) {
            std::cout << "[systems] Puntaje: " << sistema.puntaje
                      << " | XP: " << sistema.xpActual << "/" << sistema.xpSiguienteNivel << "\n";
            puntajePrevio = sistema.puntaje;
        }

        if (sistema.nivel != nivelPrevio) {
            std::cout << "[nivel] Subiste a Nivel " << sistema.nivel << "! Pulsa 1, 2 o 3 para elegir mejora.\n";
            nivelPrevio = sistema.nivel;
        }

        if (sistema.totalPowerUpsRecogidos != powerUpsPrevios) {
            std::cout << "[power-up] Recogido: " << nombrePowerUp(sistema.ultimoPowerUpRecogido)
                      << " -> Vida: " << sistema.nave.vida << "\n";
            powerUpsPrevios = sistema.totalPowerUpsRecogidos;
        }

        camara.setPosition(sistema.nave.posicion);

        ast::Framebuffer& fb = motor.framebuffer();
        fb.clear(ast::Color{10, 14, 24, 255}, 1.0f);

        for (const auto& a : sistema.asteroides) {
            ast::Billboard bb{a.posicion, ast::Vec2{a.radio * 2.0f, a.radio * 2.0f}, &texAsteroide};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        for (const auto& frag : sistema.fragmentosVisuales) {
            ast::Billboard bb{frag.posicion, ast::Vec2{frag.escala * 2.0f, frag.escala * 2.0f}, &texFragmento};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        for (const auto& e : sistema.enemigos) {
            ast::Billboard bb{e.posicion, ast::Vec2{e.radio * 2.0f, e.radio * 2.0f}, &texEnemigo};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        for (const auto& p : sistema.proyectiles) {
            const ast::SpriteTexture* tex = p.esDeJugador ? &texLaser : &texLaserEnemigo;
            ast::Billboard bb{p.posicion, ast::Vec2{0.45f, 0.45f}, tex};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        for (const auto& xp : sistema.orbesXP) {
            ast::Billboard bb{xp.posicion, ast::Vec2{0.9f, 0.9f}, &texOrbeXP};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        for (const auto& pu : sistema.powerUps) {
            const ast::SpriteTexture* tex = &texPowerUpReparacion;
            if (pu.tipo == ast::TipoPowerUp::CadenciaRapida) tex = &texPowerUpCadencia;
            else if (pu.tipo == ast::TipoPowerUp::SobrecargaDano) tex = &texPowerUpDano;

            ast::Billboard bb{pu.posicion, ast::Vec2{pu.radio * 2.0f, pu.radio * 2.0f}, tex};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        motor.presentar();
    }
}

// Responsable: Gabo | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-11 00:54:12 -05:00