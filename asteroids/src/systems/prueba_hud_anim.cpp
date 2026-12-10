#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

#include "core/engine.hpp"
#include "systems/billboard.hpp"
#include "systems/entities.hpp"
#include "systems/hud.hpp"
#include "systems/sprite_anim.hpp"

namespace {

struct EnemigoDemo {
    ast::Vec3 posicion{0.0f, 0.0f, 0.0f};
    ast::Vec3 velocidad{0.0f, 0.0f, 0.0f};
    float vida{50.0f};
    ast::SpriteAnimator animador{};
    bool activo{true};
};

void generarSetPowerUpsDemo(ast::SistemaEntidades& sistema) {
    ast::PowerUp puRep{};
    puRep.posicion = ast::Vec3{-3.0f, 7.5f, 1.5f};
    puRep.tipo = ast::TipoPowerUp::Reparacion;
    puRep.tiempoVidaRestante = 60.0f;
    sistema.powerUps.push_back(puRep);

    ast::PowerUp puEsc{};
    puEsc.posicion = ast::Vec3{0.0f, 7.5f, 1.5f};
    puEsc.tipo = ast::TipoPowerUp::Escudo;
    puEsc.tiempoVidaRestante = 60.0f;
    sistema.powerUps.push_back(puEsc);

    ast::PowerUp puCad{};
    puCad.posicion = ast::Vec3{3.0f, 7.5f, 1.5f};
    puCad.tipo = ast::TipoPowerUp::CadenciaRapida;
    puCad.tiempoVidaRestante = 60.0f;
    sistema.powerUps.push_back(puCad);
}

void ejecutarPruebasUnitarias() {
    // 1. Verificar animacion loop (enemigo alienigena de 4 frames)
    const ast::SpriteAnimation animAlien = ast::SpriteAnimation::createAlienEnemyAnimation();
    assert(animAlien.frameCount() == 4);
    ast::SpriteAnimator ctrlAlien;
    ctrlAlien.play(&animAlien);
    assert(ctrlAlien.currentFrame == 0);
    ctrlAlien.update(0.51f); // a 8 fps (0.125s/frame) avanza 4 frames -> vuelve a 0
    assert(ctrlAlien.currentFrame == 0 && !ctrlAlien.finished);

    // 2. Verificar animacion one-shot (explosion de 5 frames)
    const ast::SpriteAnimation animExp = ast::SpriteAnimation::createExplosionAnimation();
    assert(animExp.frameCount() == 5);
    ast::SpriteAnimator ctrlExp;
    ctrlExp.play(&animExp);
    ctrlExp.update(1.0f);
    assert(ctrlExp.finished && "La animacion de explosion debe finalizar en modo one-shot");

    // 3. Verificar recogida y efecto de los 3 tipos de Power-Ups
    {
        ast::SistemaEntidades simPu;
        simPu.nave.posicion = ast::Vec3{0.0f, 0.0f, 1.5f};
        simPu.nave.vida = 50.0f;
        simPu.nave.escudo = 20.0f;

        ast::PowerUp p1{};
        p1.posicion = simPu.nave.posicion;
        p1.tipo = ast::TipoPowerUp::Reparacion;
        simPu.powerUps.push_back(p1);
        simPu.actualizarMundo(0.016f);
        assert(simPu.nave.vida == 85.0f && simPu.totalPowerUpsRecogidos == 1);

        ast::PowerUp p2{};
        p2.posicion = simPu.nave.posicion;
        p2.tipo = ast::TipoPowerUp::Escudo;
        simPu.powerUps.push_back(p2);
        simPu.actualizarMundo(0.016f);
        assert(simPu.nave.escudo == 60.0f && simPu.totalPowerUpsRecogidos == 2);

        ast::PowerUp p3{};
        p3.posicion = simPu.nave.posicion;
        p3.tipo = ast::TipoPowerUp::CadenciaRapida;
        simPu.powerUps.push_back(p3);
        simPu.actualizarMundo(0.016f);
        assert(simPu.nave.tiempoCadenciaRapida > 0.0f && simPu.totalPowerUpsRecogidos == 3);
    }

    // 4. Verificar renderizado HUD sobre Framebuffer sin salir de limites
    ast::Framebuffer fb;
    fb.resize(320, 200);
    fb.clear(ast::Color{0, 0, 0, 255}, 1.0f);

    ast::SistemaEntidades sim;
    ast::Camera cam(ast::degToRad(60.0f), 320.0f / 200.0f, 0.1f, 500.0f);
    ast::EstadoHUD estadoHud{};
    estadoHud.nivel = 2;
    estadoHud.xpActual = 450.0f;
    estadoHud.cargaUltimate = 75.0f;

    ast::RenderizadorHUD::renderizarHUD(fb, sim, cam, estadoHud);
    assert(fb.color[fb.pixelIndex(160, 100)] == (ast::Color{255, 255, 255, 255}) && "La mira central debe dibujarse");

    std::cout << "[OK] Pruebas unitarias de animaciones, power-ups y HUD 2D superadas.\n";
}

} // namespace

int main() {
    ejecutarPruebasUnitarias();

    ast::ConfiguracionMotor cfg{};
    cfg.titulo = "Prototipo Gabo - Animaciones Pixel Art, Power-Ups y HUD 2D";
    ast::Motor motor(cfg);

    if (!motor.estaActivo()) {
        std::cerr << "Error: no se pudo inicializar la ventana.\n";
        return 1;
    }

    // Animaciones pixel art y texturas
    const ast::SpriteAnimation animAlien = ast::SpriteAnimation::createAlienEnemyAnimation();
    const ast::SpriteAnimation animExplosion = ast::SpriteAnimation::createExplosionAnimation();
    const ast::SpriteTexture texAsteroide = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{210, 175, 130, 255}, ast::Color{110, 80, 50, 255});
    const ast::SpriteTexture texLaser = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 255, 255}, ast::Color{20, 180, 255, 255});

    // Texturas diferenciadas por tipo de Power-Up
    const ast::SpriteTexture texPowerUpRep = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{120, 255, 140, 255}, ast::Color{25, 170, 55, 255});   // Verde: Reparacion
    const ast::SpriteTexture texPowerUpEsc = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{110, 225, 255, 255}, ast::Color{30, 130, 235, 255});  // Celeste: Escudo
    const ast::SpriteTexture texPowerUpCad = ast::SpriteTexture::createTestOrbSprite(
        ast::Color{255, 240, 110, 255}, ast::Color{225, 165, 20, 255});  // Amarillo: Cadencia

    ast::Camera camara(
        ast::degToRad(60.0f),
        static_cast<float>(cfg.anchoFramebuffer) / static_cast<float>(cfg.altoFramebuffer),
        0.1f,
        500.0f);

    ast::SistemaEntidades sistema;
    sistema.nave.posicion = ast::Vec3{0.0f, 0.0f, 1.5f};
    // Valores iniciales reducidos para apreciar visualmente la recarga de HP y Escudo
    sistema.nave.vida = 65.0f;
    sistema.nave.escudo = 30.0f;
    // 100% de probabilidad de drop al destruir asteroides en esta demo
    sistema.probabilidadDropPowerUp = 1.0f;

    // 3 Power-ups iniciales frente a la nave (izq: HP, centro: Escudo, der: Cadencia)
    generarSetPowerUpsDemo(sistema);

    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Grande, ast::Vec3{-5.0f, 18.0f, 2.0f}, ast::Vec3{0.8f, -0.2f, 0.0f}));
    sistema.asteroides.push_back(ast::Asteroide::crear(
        ast::TamanoAsteroide::Mediano, ast::Vec3{6.0f, 20.0f, 1.0f}, ast::Vec3{-0.7f, -0.1f, 0.0f}));

    // Enemigos alienigenas animados
    std::vector<EnemigoDemo> enemigos(2);
    enemigos[0].posicion = ast::Vec3{-2.5f, 14.0f, 2.0f};
    enemigos[0].velocidad = ast::Vec3{1.2f, 0.0f, 0.0f};
    enemigos[0].animador.play(&animAlien);

    enemigos[1].posicion = ast::Vec3{3.0f, 16.0f, 1.2f};
    enemigos[1].velocidad = ast::Vec3{-1.2f, 0.0f, 0.0f};
    enemigos[1].animador.play(&animAlien);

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

        if (entrada.miradaActiva) {
            const float deltaYaw = -entrada.deltaMirada.x * kSensibilidadMouse;
            const float nuevoPitch = std::clamp(pitch - entrada.deltaMirada.y * kSensibilidadMouse, -1.45f, 1.45f);
            const float deltaPitch = nuevoPitch - pitch;
            yaw += deltaYaw;
            pitch = nuevoPitch;
            camara.rotate(deltaYaw, deltaPitch);
        }

        const ast::Vec3 empuje{entrada.mover.x, entrada.mover.y, 0.0f};
        sistema.actualizarNave(empuje, yaw, pitch, entrada.interactuarPulsado, dt);
        sistema.actualizarMundo(dt);

        // Detectar si se recogio un Power-Up en este frame para mostrar aviso en pantalla
        if (sistema.totalPowerUpsRecogidos > recogidosPrevios) {
            recogidosPrevios = sistema.totalPowerUpsRecogidos;
            timerBannerPowerUp = 3.0f;
            switch (sistema.ultimoPowerUpRecogido) {
                case ast::TipoPowerUp::Reparacion:
                    textoBannerPowerUp = "POWER-UP: REPARACION (+35 HP)";
                    colorBannerPowerUp = ast::Color{110, 255, 140, 255};
                    break;
                case ast::TipoPowerUp::Escudo:
                    textoBannerPowerUp = "POWER-UP: ESCUDO (+40 SHD)";
                    colorBannerPowerUp = ast::Color{110, 225, 255, 255};
                    break;
                case ast::TipoPowerUp::CadenciaRapida:
                    textoBannerPowerUp = "POWER-UP: OVERDRIVE X2 (8.0S)";
                    colorBannerPowerUp = ast::Color{255, 235, 95, 255};
                    break;
            }
        }
        if (timerBannerPowerUp > 0.0f) {
            timerBannerPowerUp = std::max(0.0f, timerBannerPowerUp - dt);
        }

        // Actualizar enemigos animados y colision con proyectiles
        for (auto& e : enemigos) {
            if (!e.activo) continue;
            e.animador.update(dt);
            e.posicion = e.posicion + (e.velocidad * dt);
            if (e.posicion.x > 8.0f || e.posicion.x < -8.0f) {
                e.velocidad.x = -e.velocidad.x;
            }

            for (auto& p : sistema.proyectiles) {
                if (!p.activo) continue;
                if (ast::checkSphereSphere(p.esferaColision(), ast::BoundingSphere{e.posicion, 1.2f})) {
                    p.activo = false;
                    e.vida -= p.dano;
                    if (e.vida <= 0.0f) {
                        e.activo = false;
                        sistema.puntaje += 500;
                        ast::EfectoVisual3D exp{};
                        exp.posicion = e.posicion;
                        exp.escala = 3.2f;
                        exp.animador.play(&animExplosion);
                        explosiones.push_back(exp);
                    }
                    break;
                }
            }
        }

        // Actualizar explosiones pixel art
        for (auto& exp : explosiones) {
            exp.animador.update(dt);
            if (exp.animador.finished) {
                exp.activo = false;
            }
        }
        explosiones.erase(
            std::remove_if(explosiones.begin(), explosiones.end(), [](const ast::EfectoVisual3D& e) { return !e.activo; }),
            explosiones.end());

        // Sincronizar telemetria de nivel/XP y carga Ultimate en el HUD
        estadoHud.nivel = 1 + (sistema.puntaje / 1000);
        estadoHud.xpActual = static_cast<float>(sistema.puntaje % 1000);
        estadoHud.cargaUltimate = std::min(100.0f, static_cast<float>(sistema.puntaje) * 0.1f);

        camara.setPosition(sistema.nave.posicion);

        ast::Framebuffer& fb = motor.framebuffer();
        fb.clear(ast::Color{10, 14, 24, 255}, 1.0f);

        // 1. Renderizar mundo 3D / Billboards con Z-Buffer
        for (const auto& a : sistema.asteroides) {
            ast::Billboard bb{a.posicion, ast::Vec2{a.radio * 2.0f, a.radio * 2.0f}, &texAsteroide};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }
        for (const auto& p : sistema.proyectiles) {
            ast::Billboard bb{p.posicion, ast::Vec2{0.45f, 0.45f}, &texLaser};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }
        for (const auto& pu : sistema.powerUps) {
            const ast::SpriteTexture* tex = &texPowerUpRep;
            if (pu.tipo == ast::TipoPowerUp::Escudo) tex = &texPowerUpEsc;
            else if (pu.tipo == ast::TipoPowerUp::CadenciaRapida) tex = &texPowerUpCad;

            ast::Billboard bb{pu.posicion, ast::Vec2{pu.radio * 2.0f, pu.radio * 2.0f}, tex};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        std::vector<ast::EnemigoRadarInfo> radarEnemigos;
        for (const auto& e : enemigos) {
            if (!e.activo) continue;
            ast::Billboard bb{e.posicion, ast::Vec2{2.2f, 2.2f}, e.animador.currentTexture()};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
            radarEnemigos.push_back(ast::EnemigoRadarInfo{e.posicion, true});
        }

        for (const auto& exp : explosiones) {
            ast::Billboard bb{exp.posicion, ast::Vec2{exp.escala, exp.escala}, exp.animador.currentTexture()};
            ast::renderBillboardToFramebuffer(fb, bb, camara);
        }

        // 2. Renderizar capa HUD 2D al final del frame
        ast::RenderizadorHUD::renderizarHUD(fb, sistema, camara, estadoHud, radarEnemigos);

        if (timerBannerPowerUp > 0.0f) {
            const int anchoTexto = static_cast<int>(textoBannerPowerUp.size()) * 6;
            const int bx = (fb.width - anchoTexto) / 2;
            ast::RenderizadorHUD::dibujarTexto(fb, bx, 18, textoBannerPowerUp, colorBannerPowerUp, 1);
        }

        motor.presentar();
    }
}

// Responsable: Gabo | Agente: Gemini | Fecha: 2026-12-06 23:32:00 -05:00