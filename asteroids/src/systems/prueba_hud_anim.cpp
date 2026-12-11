#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "core/engine.hpp"
#include "systems/billboard.hpp"
#include "systems/entities.hpp"
#include "systems/hud.hpp"
#include "systems/sprite_anim.hpp"

namespace {

void generarSetPowerUpsDemo(ast::SistemaEntidades& sistema) {
    ast::PowerUp puRep{};
    puRep.posicion = ast::Vec3{-3.0f, 7.5f, 1.5f};
    puRep.tipo = ast::TipoPowerUp::Reparacion;
    puRep.tiempoVidaRestante = 60.0f;
    sistema.powerUps.push_back(puRep);

    ast::PowerUp puCad{};
    puCad.posicion = ast::Vec3{0.0f, 7.5f, 1.5f};
    puCad.tipo = ast::TipoPowerUp::CadenciaRapida;
    puCad.tiempoVidaRestante = 60.0f;
    sistema.powerUps.push_back(puCad);

    ast::PowerUp puDmg{};
    puDmg.posicion = ast::Vec3{3.0f, 7.5f, 1.5f};
    puDmg.tipo = ast::TipoPowerUp::SobrecargaDano;
    puDmg.tiempoVidaRestante = 60.0f;
    sistema.powerUps.push_back(puDmg);
}

void ejecutarPruebasUnitarias() {
    // 1. Verificar spritesheet unico horizontal y mapeo UV [u0, u1] (enemigo alienigena de 4 frames)
    const ast::SpriteAnimation animAlien = ast::SpriteAnimation::createAlienEnemyAnimation();
    assert(animAlien.frameCount() == 4);
    assert(animAlien.spriteSheet.width == 64 && animAlien.spriteSheet.height == 16);

    ast::SpriteAnimator ctrlAlien;
    ctrlAlien.play(&animAlien);
    assert(ctrlAlien.currentFrame == 0);
    assert(std::fabs(ctrlAlien.currentUVRect().u0 - 0.0f) < 0.001f);
    assert(std::fabs(ctrlAlien.currentUVRect().u1 - 0.25f) < 0.001f);

    ctrlAlien.update(0.13f); // a 8 fps (0.125s/frame) avanza al frame 1 -> UV [0.25, 0.50]
    assert(ctrlAlien.currentFrame == 1);
    assert(std::fabs(ctrlAlien.currentUVRect().u0 - 0.25f) < 0.001f);
    assert(std::fabs(ctrlAlien.currentUVRect().u1 - 0.50f) < 0.001f);

    ctrlAlien.update(0.38f); // completa el ciclo y vuelve a frame 0
    assert(ctrlAlien.currentFrame == 0 && !ctrlAlien.finished);

    // 2. Verificar animacion one-shot (explosion de 5 frames en spritesheet 80x16)
    const ast::SpriteAnimation animExp = ast::SpriteAnimation::createExplosionAnimation();
    assert(animExp.frameCount() == 5);
    assert(animExp.spriteSheet.width == 80 && animExp.spriteSheet.height == 16);
    ast::SpriteAnimator ctrlExp;
    ctrlExp.play(&animExp);
    ctrlExp.update(1.0f);
    assert(ctrlExp.finished && "La animacion de explosion debe finalizar en modo one-shot");

    // 3. Verificar recogida y efecto de los 3 tipos de Power-Ups
    {
        ast::SistemaEntidades simPu;
        simPu.nave.posicion = ast::Vec3{0.0f, 0.0f, 1.5f};
        simPu.nave.vida = 50.0f;

        ast::PowerUp p1{};
        p1.posicion = simPu.nave.posicion;
        p1.tipo = ast::TipoPowerUp::Reparacion;
        simPu.powerUps.push_back(p1);
        simPu.actualizarMundo(0.016f);
        assert(std::fabs(simPu.nave.vida - 85.0f) < 0.01f && simPu.totalPowerUpsRecogidos == 1);

        ast::PowerUp p2{};
        p2.posicion = simPu.nave.posicion;
        p2.tipo = ast::TipoPowerUp::CadenciaRapida;
        simPu.powerUps.push_back(p2);
        simPu.actualizarMundo(0.016f);
        assert(simPu.nave.tiempoCadenciaRapida > 0.0f && simPu.totalPowerUpsRecogidos == 2);

        ast::PowerUp p3{};
        p3.posicion = simPu.nave.posicion;
        p3.tipo = ast::TipoPowerUp::SobrecargaDano;
        simPu.powerUps.push_back(p3);
        simPu.actualizarMundo(0.016f);
        assert(simPu.nave.tiempoSobrecargaDano > 0.0f && simPu.totalPowerUpsRecogidos == 3);
    }

    // 4. Verificar renderizado HUD (sin barra de escudo, XP base 20 y selector de 3 tarjetas)
    ast::Framebuffer fb;
    fb.resize(320, 200);
    fb.clear(ast::Color{0, 0, 0, 255}, 1.0f);

    ast::SistemaEntidades sim;
    assert(std::fabs(sim.xpSiguienteNivel - 20.0f) < 0.001f && "Nivel 1 -> 2 debe requerir 20 XP");
    sim.nivel = 2;
    sim.xpActual = 10.0f;

    ast::Camera cam(ast::degToRad(60.0f), 320.0f / 200.0f, 0.1f, 500.0f);
    ast::EstadoHUD estadoHud{};
    estadoHud.cargaUltimate = 75.0f;

    ast::RenderizadorHUD::renderizarHUD(fb, sim, cam, estadoHud);
    assert(fb.color[fb.pixelIndex(160, 100)] == (ast::Color{255, 255, 255, 255}) && "La mira central debe dibujarse");

    // Verificar renderizado del selector de 3 tarjetas de mejora sin desbordar
    sim.generarOpcionesMejora();
    sim.pendienteSeleccionMejora = true;
    estadoHud.enSeleccionMejora = true;
    estadoHud.tarjetaResaltada = 2;
    ast::RenderizadorHUD::renderizarHUD(fb, sim, cam, estadoHud);

    std::cout << "[OK] Pruebas unitarias de spritesheet UV, power-ups y HUD 2D con selector de tarjetas superadas.\n";
}

} // namespace

int main() {
    ejecutarPruebasUnitarias();

    ast::ConfiguracionMotor cfg{};
    cfg.titulo = "Prototipo Gabo - Spritesheet UV, Enemigos IA, XP y HUD 2D";
    ast::Motor motor(cfg);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana.\n";
        return 1;
    }

    const ast::SpriteAnimation animAlien = ast::SpriteAnimation::createAlienEnemyAnimation();
    const ast::SpriteAnimation animExplosion = ast::SpriteAnimation::createExplosionAnimation();

    const ast::SpriteTexture texAsteroide = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{210, 175, 130, 255}, ast::Color{110, 80, 50, 255});
    const ast::SpriteTexture texFragmento = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{170, 140, 105, 255}, ast::Color{90, 65, 45, 255});
    const ast::SpriteTexture texLaser = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 255, 255}, ast::Color{20, 180, 255, 255});
    const ast::SpriteTexture texLaserEnemigo = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 110, 90, 255}, ast::Color{210, 30, 30, 255});
    const ast::SpriteTexture texOrbeXP = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 240, 90, 255}, ast::Color{220, 170, 20, 255});

    const ast::SpriteTexture texPowerUpRep = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 140, 255}, ast::Color{25, 170, 55, 255});
    const ast::SpriteTexture texPowerUpCad = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{110, 225, 255, 255}, ast::Color{30, 130, 235, 255});
    const ast::SpriteTexture texPowerUpDmg = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 145, 245, 255}, ast::Color{185, 45, 195, 255});

    ast::Camera camara(
        ast::degToRad(60.0f),
        static_cast<float>(cfg.anchoFramebuffer) / static_cast<float>(cfg.altoFramebuffer),
        0.1f,
        500.0f);

    ast::SistemaEntidades sistema;
    sistema.nave.posicion = ast::Vec3{0.0f, 0.0f, 1.5f};
    sistema.nave.vida = 65.0f;
    sistema.probabilidadDropPowerUp = 1.0f;

    generarSetPowerUpsDemo(sistema);

    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Grande, ast::Vec3{-5.0f, 18.0f, 2.0f}, ast::Vec3{0.8f, -0.2f, 0.0f}));
    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Mediano, ast::Vec3{6.0f, 20.0f, 1.0f}, ast::Vec3{-0.7f, -0.1f, 0.0f}));

    ast::Enemigo e1{};
    e1.posicion = ast::Vec3{-2.5f, 15.0f, 2.0f};
    sistema.enemigos.push_back(e1);

    ast::Enemigo e2{};
    e2.posicion = ast::Vec3{3.5f, 17.0f, 1.2f};
    sistema.enemigos.push_back(e2);

    ast::SpriteAnimator animadorEnemigos;
    animadorEnemigos.play(&animAlien);

    std::vector<ast::EfectoVisual3D> explosiones;

    ast::EstadoHUD estadoHud{};
    ast::EstadoEntrada entrada{};
    ast::EstadoTiempo tiempo{};

    float yaw = 0.0f;
    float pitch = 0.0f;
    constexpr float kSensibilidadMouse = 0.004f;

    int recogidosPrevios = 0;
    float timerBannerPowerUp = 0.0f;
    std::string textoBannerPowerUp;
    ast::Color colorBannerPowerUp{120, 255, 160, 255};

    while (motor.estaActivo()) {
        motor.procesarFotograma(entrada, tiempo);
        const float dt = static_cast<float>(tiempo.deltaSegundos);

        if (sistema.pendienteSeleccionMejora) {
            estadoHud.enSeleccionMejora = true;
            if (entrada.opcionMejora >= 1 && entrada.opcionMejora <= 3) {
                sistema.aplicarTarjetaMejora(entrada.opcionMejora);
                estadoHud.enSeleccionMejora = false;
            }
        } else {
            estadoHud.enSeleccionMejora = false;

            if (entrada.miradaActiva) {
                const float deltaYaw = -entrada.deltaMirada.x * kSensibilidadMouse;
                const float nuevoPitch = std::clamp(pitch - entrada.deltaMirada.y * kSensibilidadMouse, -1.45f, 1.45f);
                const float deltaPitch = nuevoPitch - pitch;
                yaw += deltaYaw;
                pitch = nuevoPitch;
                camara.rotate(deltaYaw, deltaPitch);
            }

            // Guardar posiciones previas de enemigos para disparar explosion visual al morir
            std::vector<ast::Vec3> posEnemigosPrevias;
            posEnemigosPrevias.reserve(sistema.enemigos.size());
            for (const auto& e : sistema.enemigos) {
                posEnemigosPrevias.push_back(e.posicion);
            }
            const std::size_t cantidadEnemigosPrevia = sistema.enemigos.size();

            const ast::Vec3 empuje{entrada.mover.x, entrada.mover.y, entrada.vertical};
            sistema.actualizarNave(empuje, yaw, pitch, dt);
            sistema.actualizarMundo(dt);

            if (sistema.enemigos.size() < cantidadEnemigosPrevia && !posEnemigosPrevias.empty()) {
                ast::EfectoVisual3D exp{};
                exp.posicion = posEnemigosPrevias.back();
                exp.escala = 3.2f;
                exp.animador.play(&animExplosion);
                explosiones.push_back(exp);
            }

            animadorEnemigos.update(dt);

            for (auto& exp : explosiones) {
                exp.animador.update(dt);
                if (exp.animador.finished) {
                    exp.activo = false;
                }
            }
            explosiones.erase(
                std::remove_if(explosiones.begin(), explosiones.end(), [](const ast::EfectoVisual3D& e) { return !e.activo; }),
                explosiones.end());
        }

        if (sistema.totalPowerUpsRecogidos > recogidosPrevios) {
            recogidosPrevios = sistema.totalPowerUpsRecogidos;
            timerBannerPowerUp = 3.0f;
            switch (sistema.ultimoPowerUpRecogido) {
                case ast::TipoPowerUp::Reparacion:
                    textoBannerPowerUp = "POWER-UP: REPARACION (+35 HP)";
                    colorBannerPowerUp = ast::Color{110, 255, 140, 255};
                    break;
                case ast::TipoPowerUp::CadenciaRapida:
                    textoBannerPowerUp = "POWER-UP: OVERDRIVE X2 (8.0S)";
                    colorBannerPowerUp = ast::Color{110, 225, 255, 255};
                    break;
                case ast::TipoPowerUp::SobrecargaDano:
                    textoBannerPowerUp = "POWER-UP: SOBRECARGA DANO X1.5 (8.0S)";
                    colorBannerPowerUp = ast::Color{255, 145, 245, 255};
                    break;
            }
        }
        if (timerBannerPowerUp > 0.0f) {
            timerBannerPowerUp = std::max(0.0f, timerBannerPowerUp - dt);
        }

        estadoHud.cargaUltimate = std::min(100.0f, static_cast<float>(sistema.puntaje) * 0.1f);
        camara.setPosition(sistema.nave.posicion);

        ast::Framebuffer& fb = motor.framebuffer();
        fb.clear(ast::Color{10, 14, 24, 255}, 1.0f);

        // 1. Renderizar mundo 3D / Billboards con Z-Buffer
        for (const auto& a : sistema.asteroides) {
            ast::Billboard bb{a.posicion, ast::Vec2{a.radio * 2.0f, a.radio * 2.0f}, &texAsteroide};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }
        for (const auto& frag : sistema.fragmentosVisuales) {
            ast::Billboard bb{frag.posicion, ast::Vec2{frag.escala * 2.0f, frag.escala * 2.0f}, &texFragmento};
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
            const ast::SpriteTexture* tex = &texPowerUpRep;
            if (pu.tipo == ast::TipoPowerUp::CadenciaRapida) tex = &texPowerUpCad;
            else if (pu.tipo == ast::TipoPowerUp::SobrecargaDano) tex = &texPowerUpDmg;

            ast::Billboard bb{pu.posicion, ast::Vec2{pu.radio * 2.0f, pu.radio * 2.0f}, tex};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        // Enemigos animados mediante spritesheet UV
        for (const auto& e : sistema.enemigos) {
            if (!e.activo) continue;
            ast::renderAnimatedBillboardToFramebuffer(
                fb,
                e.posicion,
                ast::Vec2{e.radio * 2.0f, e.radio * 2.0f},
                animadorEnemigos,
                camara);
        }

        // Explosiones pixel art mediante spritesheet UV
        for (const auto& exp : explosiones) {
            ast::renderAnimatedBillboardToFramebuffer(
                fb,
                exp.posicion,
                ast::Vec2{exp.escala, exp.escala},
                exp.animador,
                camara);
        }

        // 2. Renderizar capa HUD 2D al final del frame
        ast::RenderizadorHUD::renderizarHUD(fb, sistema, camara, estadoHud);

        if (timerBannerPowerUp > 0.0f) {
            const int anchoTexto = static_cast<int>(textoBannerPowerUp.size()) * 6;
            const int bx = (fb.width - anchoTexto) / 2;
            ast::RenderizadorHUD::dibujarTexto(fb, bx, 18, textoBannerPowerUp, colorBannerPowerUp, 1);
        }

        motor.presentar();
    }
}

// Responsable: Gabo | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-11 00:54:12 -05:00