#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

#include "math/vec.hpp"
#include "systems/collision.hpp"

namespace ast {

enum class TamanoAsteroide {
    Grande,
    Mediano,
    Pequeno
};

enum class TipoPowerUp {
    Reparacion,
    CadenciaRapida,
    SobrecargaDano
};

enum class TipoMejora {
    Dano,
    Proyectiles,
    Evasion,
    Alcance,
    HpMaximo,
    ProbCritico,
    DanoCritico,
    Regeneracion,
    VelocidadRegeneracion,
    VelocidadAtaque,
    AtaqueTeledirigido,
    Defensa
};

struct TarjetaMejora {
    TipoMejora tipo{TipoMejora::Dano};
    const char* titulo{"DANO X1.5"};
    const char* descripcion{"+50% DANO BASE"};
};

struct NaveJugador {
    Vec3 posicion{0.0f, 0.0f, 1.5f};
    Vec3 velocidad{0.0f, 0.35f, 0.0f};
    Vec3 ultimaDireccionEmpuje{0.0f, 1.0f, 0.0f};

    // Orientacion de cabina en radianes (yaw alrededor de +Z, pitch inclinacion)
    float yaw{0.0f};
    float pitch{0.0f};

    // Parametros de fisica e inercia residual (GDD seccion 3.1: nunca se detiene en 0.0)
    float aceleracionEmpuje{26.0f};
    float velocidadMaxima{18.0f};
    float velocidadMinimaResidual{0.35f};
    float amortiguacionInercia{1.35f};
    float radioColision{1.15f};

    // Integridad, defensa y regeneracion por tramos (GDD seccion 3.3)
    float vida{100.0f};
    float vidaMaxima{100.0f};
    float defensa{0.0f};              // [0.0f, 0.75f] reduccion porcentual de dano
    float duracionEvasion{0.0f};     // Invulnerabilidad tras recibir impacto (0.75s al activar tarjeta Evasion)
    float tiempoInvulnerable{0.0f};
    float factorRegeneracion{1.0f};   // Escalado por tarjeta Regeneracion
    float intervaloRegeneracion{1.0f}; // Minimo 0.3205f segun GDD
    float temporizadorRegeneracion{0.0f};

    // Torretas alineadas con puntas de canones en asteroids/assets/nave.obj
    Vec3 offsetTorretaIzq{-2.50f, 2.09f, 0.43f};
    Vec3 offsetTorretaDer{2.50f, 2.09f, 0.43f};

    // Estadisticas base de combate (GDD seccion 3.3: 2 proyectiles cada 1 s, 10 dano, crit x1.5)
    bool disparoAutomatico{true};
    int proyectilesPorDisparo{1};     // Con cooldown 0.5s => 2 proyectiles cada 1 s
    float cooldownDisparo{0.50f};
    float temporizadorDisparo{0.0f};
    float danoBaseProyectil{10.0f};
    float alcanceBaseProyectil{2.20f}; // Duracion de vida del proyectil en segundos
    float probCritico{0.05f};
    float multiplicadorCritico{1.50f};
    bool teledirigidoDesbloqueado{false};

    float tiempoCadenciaRapida{0.0f};
    float tiempoSobrecargaDano{0.0f};
    bool siguienteTorretaDerecha{false};

    BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radioColision};
    }

    // Ejes ortonormales de cabina: adelante = +Y cuando yaw=0, pitch=0; arriba = +Z
    void calcularEjesCabina(Vec3& adelante, Vec3& derecha, Vec3& arriba) const noexcept {
        const float cosPitch = std::cos(pitch);
        adelante = normalize(Vec3{
            std::sin(yaw) * cosPitch,
            std::cos(yaw) * cosPitch,
            std::sin(pitch)
        });

        const Vec3 mundoArriba{0.0f, 0.0f, 1.0f};
        Vec3 crossDerecha = cross(adelante, mundoArriba);
        if (magnitudeSq(crossDerecha) < 1e-6f) {
            crossDerecha = Vec3{1.0f, 0.0f, 0.0f};
        }
        derecha = normalize(crossDerecha);
        arriba = normalize(cross(derecha, adelante));
    }

    Vec3 obtenerPosicionTorreta(bool derechaSeleccionada) const noexcept {
        Vec3 adelante, derecha, arriba;
        calcularEjesCabina(adelante, derecha, arriba);
        const Vec3 offset = derechaSeleccionada ? offsetTorretaDer : offsetTorretaIzq;
        return posicion + (derecha * offset.x) + (adelante * offset.y) + (arriba * offset.z);
    }

    void recibirDano(float cantidad) noexcept {
        if (tiempoInvulnerable > 0.0f || cantidad <= 0.0f) return;

        const float factorMitigacion = std::clamp(1.0f - defensa, 0.15f, 1.0f);
        const float danoFinal = cantidad * factorMitigacion;
        vida = std::max(0.0f, vida - danoFinal);
        tiempoInvulnerable = duracionEvasion;
    }

    bool estaViva() const noexcept {
        return vida > 0.0f;
    }
};

struct Proyectil {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    float radio{0.18f};
    float dano{10.0f};
    float tiempoVidaRestante{2.2f};
    bool esDeJugador{true};
    bool teledirigido{false};
    bool activo{true};

    BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

struct Asteroide {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    Vec3 rotacion{0.0f, 0.0f, 0.0f};
    Vec3 velocidadAngular{0.4f, 0.6f, 0.3f};
    TamanoAsteroide tamano{TamanoAsteroide::Grande};
    float radio{2.4f};
    float vida{40.0f};
    float xpOtorgada{5.0f}; // GDD seccion 3.3: 5 XP base por asteroide
    int puntos{100};
    bool activo{true};

    BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }

    static Asteroide crear(TamanoAsteroide tam, const Vec3& pos, const Vec3& vel) noexcept {
        Asteroide a;
        a.posicion = pos;
        a.velocidad = vel;
        a.tamano = tam;
        a.xpOtorgada = 5.0f;
        a.activo = true;

        switch (tam) {
            case TamanoAsteroide::Grande:
                a.radio = 2.4f;
                a.vida = 50.0f;
                a.puntos = 100;
                a.velocidadAngular = Vec3{0.35f, 0.50f, 0.25f};
                break;
            case TamanoAsteroide::Mediano:
                a.radio = 1.4f;
                a.vida = 30.0f;
                a.puntos = 200;
                a.velocidadAngular = Vec3{0.65f, 0.85f, 0.45f};
                break;
            case TamanoAsteroide::Pequeno:
                a.radio = 0.75f;
                a.vida = 20.0f;
                a.puntos = 350;
                a.velocidadAngular = Vec3{1.10f, 1.35f, 0.80f};
                break;
        }
        return a;
    }
};

// Fragmentos resultantes de destruir un asteroide: puramente visuales, sin colision (GDD 3.4).
struct FragmentoVisualAsteroide {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    Vec3 rotacion{0.0f, 0.0f, 0.0f};
    Vec3 velocidadAngular{1.5f, 1.8f, 1.2f};
    float escala{0.45f};
    float tiempoVidaRestante{2.0f};
    bool activo{true};
};

// Enemigo alienigena 2D (billboard) con IA directa: acercarse y disparar/atacar (GDD 3.5).
struct Enemigo {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    float radio{1.10f};
    float vida{35.0f};
    float vidaMaxima{35.0f};
    float velocidadMovimiento{8.5f};
    float distanciaPreferida{12.0f};
    float danoContacto{15.0f};
    float danoProyectil{10.0f};
    float cooldownDisparo{2.2f};
    float temporizadorDisparo{1.1f};
    float xpOtorgada{3.0f}; // GDD seccion 3.3: 3 XP base por enemigo
    int puntos{150};
    bool activo{true};

    BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

// Pickup de experiencia generado al destruir asteroides (5 XP) y enemigos (3 XP).
struct OrbeXP {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    float valorXP{5.0f};
    float radio{0.85f};
    float tiempoVidaRestante{25.0f};
    float faseFlotacion{0.0f};
    bool activo{true};

    BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

struct PowerUp {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    TipoPowerUp tipo{TipoPowerUp::Reparacion};
    float radio{0.75f};
    float tiempoVidaRestante{15.0f};
    float faseFlotacion{0.0f};
    bool activo{true};

    BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

class SistemaEntidades {
public:
    NaveJugador nave;
    std::vector<Proyectil> proyectiles;
    std::vector<Asteroide> asteroides;
    std::vector<FragmentoVisualAsteroide> fragmentosVisuales;
    std::vector<Enemigo> enemigos;
    std::vector<OrbeXP> orbesXP;
    std::vector<PowerUp> powerUps;

    // Limites cerrados del sector (AABB visible renderizado con renderAABBWireframe)
    float limiteArena{42.0f};

    // Progresion de experiencia y niveles (GDD seccion 3.3: nivel 1 -> 2 = 20 XP, crecimiento exponencial)
    int puntaje{0};
    int nivel{1};
    float xpActual{0.0f};
    float xpSiguienteNivel{20.0f};
    float factorCrecimientoXP{1.35f};
    bool pendienteSeleccionMejora{false};
    std::array<TarjetaMejora, 3> opcionesMejoraActuales{};

    // Configuracion y telemetria de power-ups
    float probabilidadDropPowerUp{0.25f};
    int totalPowerUpsRecogidos{0};
    TipoPowerUp ultimoPowerUpRecogido{TipoPowerUp::Reparacion};

    AABB limitesArena() const noexcept {
        return AABB{
            Vec3{-limiteArena, -limiteArena, -limiteArena},
            Vec3{ limiteArena,  limiteArena,  limiteArena}
        };
    }

    // entradaMovimiento: x = lateral (-izq/+der), y = avance (+adelante/-atras), z = vertical (-abajo/+arriba)
    void actualizarNave(const Vec3& entradaMovimiento, float yaw, float pitch, float dt, bool forzarDisparo = false) {
        if (dt <= 0.0f) return;

        nave.yaw = yaw;
        nave.pitch = pitch;

        if (nave.tiempoInvulnerable > 0.0f) {
            nave.tiempoInvulnerable = std::max(0.0f, nave.tiempoInvulnerable - dt);
        }
        if (nave.temporizadorDisparo > 0.0f) {
            nave.temporizadorDisparo = std::max(0.0f, nave.temporizadorDisparo - dt);
        }
        if (nave.tiempoCadenciaRapida > 0.0f) {
            nave.tiempoCadenciaRapida = std::max(0.0f, nave.tiempoCadenciaRapida - dt);
        }
        if (nave.tiempoSobrecargaDano > 0.0f) {
            nave.tiempoSobrecargaDano = std::max(0.0f, nave.tiempoSobrecargaDano - dt);
        }

        // Regeneracion pasiva de HP por tramos (GDD seccion 3.3)
        if (nave.estaViva() && nave.vida < nave.vidaMaxima) {
            nave.temporizadorRegeneracion += dt;
            if (nave.temporizadorRegeneracion >= nave.intervaloRegeneracion) {
                nave.temporizadorRegeneracion -= nave.intervaloRegeneracion;
                const float ratioHP = nave.vida / nave.vidaMaxima;
                float pctBase = 0.05f; // > 70% HP
                if (ratioHP < 0.50f) {
                    pctBase = 0.15f;   // < 50% HP
                } else if (ratioHP < 0.70f) {
                    pctBase = 0.10f;   // 50% - 69% HP
                }
                const float curacion = nave.vidaMaxima * (pctBase * nave.factorRegeneracion);
                nave.vida = std::min(nave.vidaMaxima, nave.vida + curacion);
            }
        }

        Vec3 adelante, derecha, arriba;
        nave.calcularEjesCabina(adelante, derecha, arriba);

        Vec3 direccionEmpuje = (derecha * entradaMovimiento.x)
                             + (adelante * entradaMovimiento.y)
                             + (arriba * entradaMovimiento.z);

        const float magEmpuje = magnitude(direccionEmpuje);
        if (magEmpuje > 0.0001f) {
            direccionEmpuje = direccionEmpuje / magEmpuje;
            nave.ultimaDireccionEmpuje = direccionEmpuje;
            nave.velocidad = nave.velocidad + (direccionEmpuje * (nave.aceleracionEmpuje * dt));
        } else {
            // Inercia residual: decae hasta velocidadMinimaResidual > 0.0f (nunca 0.0 absoluto)
            const float rapidezActual = magnitude(nave.velocidad);
            Vec3 dirResidual = (rapidezActual > 1e-5f)
                                   ? (nave.velocidad / rapidezActual)
                                   : nave.ultimaDireccionEmpuje;
            const float factorFrenado = std::exp(-nave.amortiguacionInercia * dt);
            const float nuevaRapidez = std::max(nave.velocidadMinimaResidual, rapidezActual * factorFrenado);
            nave.velocidad = dirResidual * nuevaRapidez;
        }

        const float rapidezSq = magnitudeSq(nave.velocidad);
        if (rapidezSq > nave.velocidadMaxima * nave.velocidadMaxima) {
            nave.velocidad = normalize(nave.velocidad) * nave.velocidadMaxima;
        }

        nave.posicion = nave.posicion + (nave.velocidad * dt);
        contenerEnArena(nave.posicion, nave.velocidad, nave.radioColision);

        // Disparo laser automatico desde las torretas superiores (GDD seccion 3.3)
        const bool debeDisparar = nave.disparoAutomatico || forzarDisparo;
        const float cooldownActual = (nave.tiempoCadenciaRapida > 0.0f)
                                         ? (nave.cooldownDisparo * 0.5f)
                                         : nave.cooldownDisparo;

        if (debeDisparar && nave.estaViva() && nave.temporizadorDisparo <= 0.0f) {
            const float velocidadLaser = 48.0f;
            const Vec3 velBase = (adelante * velocidadLaser) + (nave.velocidad * 0.35f);
            const float multDano = (nave.tiempoSobrecargaDano > 0.0f) ? 1.5f : 1.0f;

            for (int i = 0; i < nave.proyectilesPorDisparo; ++i) {
                const bool usarDerecha = nave.siguienteTorretaDerecha;
                nave.siguienteTorretaDerecha = !nave.siguienteTorretaDerecha;

                Vec3 origen = nave.obtenerPosicionTorreta(usarDerecha);
                if (i >= 2) {
                    const float abanico = static_cast<float>((i / 2)) * 0.28f * (usarDerecha ? 1.0f : -1.0f);
                    origen = origen + (derecha * abanico);
                }

                float danoProy = nave.danoBaseProyectil * multDano;
                std::uniform_real_distribution<float> distCrit(0.0f, 1.0f);
                if (distCrit(rng_) < nave.probCritico) {
                    danoProy *= nave.multiplicadorCritico;
                }

                emitirProyectil(origen, velBase, danoProy, nave.alcanceBaseProyectil, true, nave.teledirigidoDesbloqueado);
            }
            nave.temporizadorDisparo = cooldownActual;
        }
    }

    void actualizarMundo(float dt) {
        if (dt <= 0.0f) return;

        const AABB arena = limitesArena();

        // 1. Mover proyectiles (incluye guiado si teledirigido esta activo) y validar limites AABB
        for (auto& p : proyectiles) {
            if (!p.activo) continue;

            if (p.teledirigido && p.esDeJugador) {
                Vec3 objetivoPos;
                if (buscarObjetivoMasCercano(p.posicion, objetivoPos)) {
                    const Vec3 dirDeseada = normalize(objetivoPos - p.posicion);
                    const float rapidez = magnitude(p.velocidad);
                    const Vec3 dirActual = (rapidez > 1e-4f) ? (p.velocidad / rapidez) : dirDeseada;
                    const Vec3 dirNueva = normalize(lerp(dirActual, dirDeseada, std::clamp(dt * 4.5f, 0.0f, 1.0f)));
                    p.velocidad = dirNueva * rapidez;
                }
            }

            p.posicion = p.posicion + (p.velocidad * dt);
            p.tiempoVidaRestante -= dt;

            if (p.tiempoVidaRestante <= 0.0f || !checkSphereAABB(p.esferaColision(), arena)) {
                p.activo = false;
            }
        }

        // 2. Mover, rotar y contener asteroides dentro del AABB del sector
        for (auto& a : asteroides) {
            if (!a.activo) continue;
            a.posicion = a.posicion + (a.velocidad * dt);
            a.rotacion = a.rotacion + (a.velocidadAngular * dt);
            contenerEnArena(a.posicion, a.velocidad, a.radio);
        }

        // 3. Actualizar fragmentos visuales de asteroides destruidos (sin colision)
        for (auto& frag : fragmentosVisuales) {
            if (!frag.activo) continue;
            frag.posicion = frag.posicion + (frag.velocidad * dt);
            frag.rotacion = frag.rotacion + (frag.velocidadAngular * dt);
            frag.tiempoVidaRestante -= dt;
            if (frag.tiempoVidaRestante <= 0.0f) {
                frag.activo = false;
            }
        }

        // 4. IA de enemigos: acercarse al jugador y disparar (GDD seccion 3.5)
        for (auto& e : enemigos) {
            if (!e.activo) continue;

            const Vec3 haciaJugador = nave.posicion - e.posicion;
            const float dist = magnitude(haciaJugador);
            if (dist > 0.001f) {
                const Vec3 dir = haciaJugador / dist;
                const float factorAcercamiento = (dist > e.distanciaPreferida) ? 1.0f : 0.25f;
                e.velocidad = dir * (e.velocidadMovimiento * factorAcercamiento);
                e.posicion = e.posicion + (e.velocidad * dt);

                e.temporizadorDisparo -= dt;
                if (e.temporizadorDisparo <= 0.0f && dist <= 36.0f && nave.estaViva()) {
                    emitirProyectil(e.posicion + dir * (e.radio + 0.3f), dir * 24.0f, e.danoProyectil, 2.2f, false, false);
                    e.temporizadorDisparo = e.cooldownDisparo;
                }
            }
            contenerEnArena(e.posicion, e.velocidad, e.radio);
        }

        // 5. Mover power-ups y orbes de XP con atraccion magnetica cercana
        for (auto& pu : powerUps) {
            if (!pu.activo) continue;
            pu.faseFlotacion += dt * 3.0f;
            pu.posicion = pu.posicion + (pu.velocidad * dt);
            pu.posicion.z += std::sin(pu.faseFlotacion) * 0.35f * dt;
            pu.tiempoVidaRestante -= dt;
            contenerEnArena(pu.posicion, pu.velocidad, pu.radio);
            if (pu.tiempoVidaRestante <= 0.0f) {
                pu.activo = false;
            }
        }

        for (auto& xp : orbesXP) {
            if (!xp.activo) continue;
            xp.faseFlotacion += dt * 4.0f;
            const Vec3 haciaNave = nave.posicion - xp.posicion;
            const float distSq = magnitudeSq(haciaNave);
            if (distSq < 64.0f && distSq > 1e-4f) {
                xp.velocidad = normalize(haciaNave) * 14.0f;
            } else {
                xp.velocidad = xp.velocidad * std::exp(-2.0f * dt);
            }
            xp.posicion = xp.posicion + (xp.velocidad * dt);
            xp.posicion.z += std::sin(xp.faseFlotacion) * 0.25f * dt;
            xp.tiempoVidaRestante -= dt;
            contenerEnArena(xp.posicion, xp.velocidad, xp.radio);
            if (xp.tiempoVidaRestante <= 0.0f) {
                xp.activo = false;
            }
        }

        // 6. Colisiones proyectiles vs asteroides, enemigos y jugador
        for (auto& p : proyectiles) {
            if (!p.activo) continue;

            if (p.esDeJugador) {
                bool impacto = false;
                for (auto& a : asteroides) {
                    if (!a.activo) continue;
                    if (checkSphereSphere(p.esferaColision(), a.esferaColision())) {
                        p.activo = false;
                        impacto = true;
                        a.vida -= p.dano;
                        if (a.vida <= 0.0f) {
                            destruirAsteroide(a);
                        }
                        break;
                    }
                }
                if (impacto) continue;

                for (auto& e : enemigos) {
                    if (!e.activo) continue;
                    if (checkSphereSphere(p.esferaColision(), e.esferaColision())) {
                        p.activo = false;
                        e.vida -= p.dano;
                        if (e.vida <= 0.0f) {
                            e.activo = false;
                            puntaje += e.puntos;
                            generarOrbeXP(e.posicion, e.xpOtorgada);
                        }
                        break;
                    }
                }
            } else if (nave.estaViva()) {
                if (checkSphereSphere(p.esferaColision(), nave.esferaColision())) {
                    p.activo = false;
                    nave.recibirDano(p.dano);
                }
            }
        }

        // 7. Colisiones nave vs asteroides, enemigos, power-ups y orbes XP
        if (nave.estaViva()) {
            const BoundingSphere esferaNave = nave.esferaColision();

            for (auto& a : asteroides) {
                if (!a.activo) continue;
                if (checkSphereSphere(esferaNave, a.esferaColision())) {
                    const float danoImpacto = (a.tamano == TamanoAsteroide::Grande) ? 35.0f
                                            : (a.tamano == TamanoAsteroide::Mediano) ? 22.0f
                                                                                    : 12.0f;
                    nave.recibirDano(danoImpacto);

                    const Vec3 pushOut = computeSpherePushOut(esferaNave, a.esferaColision());
                    nave.posicion = nave.posicion + pushOut;
                    const Vec3 normalChoque = nave.posicion - a.posicion;
                    if (magnitudeSq(normalChoque) > 0.0001f) {
                        nave.velocidad = normalize(normalChoque) * 10.0f;
                    }
                }
            }

            for (auto& e : enemigos) {
                if (!e.activo) continue;
                if (checkSphereSphere(esferaNave, e.esferaColision())) {
                    nave.recibirDano(e.danoContacto);
                    const Vec3 pushOut = computeSpherePushOut(esferaNave, e.esferaColision());
                    nave.posicion = nave.posicion + pushOut;
                }
            }

            for (auto& pu : powerUps) {
                if (!pu.activo) continue;
                if (checkSphereSphere(esferaNave, pu.esferaColision())) {
                    aplicarPowerUp(pu.tipo);
                    pu.activo = false;
                }
            }

            for (auto& xp : orbesXP) {
                if (!xp.activo) continue;
                if (checkSphereSphere(esferaNave, xp.esferaColision())) {
                    otorgarExperiencia(xp.valorXP);
                    xp.activo = false;
                }
            }
        }

        limpiarInactivos();
    }

    // Selecciona la tarjeta 1, 2 o 3 durante el estado SeleccionMejora (GDD seccion 3.3).
    bool aplicarTarjetaMejora(int indiceOpcion1a3) noexcept {
        if (indiceOpcion1a3 < 1 || indiceOpcion1a3 > 3) return false;

        const TipoMejora tipo = opcionesMejoraActuales[static_cast<std::size_t>(indiceOpcion1a3 - 1)].tipo;
        switch (tipo) {
            case TipoMejora::Dano:
                nave.danoBaseProyectil *= 1.50f;
                break;
            case TipoMejora::Proyectiles:
                nave.proyectilesPorDisparo += 1;
                break;
            case TipoMejora::Evasion:
                if (nave.duracionEvasion <= 0.0f) {
                    nave.duracionEvasion = 0.75f;
                } else {
                    nave.duracionEvasion = std::min(2.25f, nave.duracionEvasion + 0.25f);
                }
                break;
            case TipoMejora::Alcance:
                nave.alcanceBaseProyectil *= 1.15f;
                break;
            case TipoMejora::HpMaximo:
                nave.vidaMaxima *= 1.15f;
                nave.vida = std::min(nave.vidaMaxima, nave.vida * 1.15f);
                break;
            case TipoMejora::ProbCritico:
                nave.probCritico = std::min(0.75f, nave.probCritico + 0.05f);
                break;
            case TipoMejora::DanoCritico:
                nave.multiplicadorCritico += 0.15f;
                break;
            case TipoMejora::Regeneracion:
                nave.factorRegeneracion *= 1.10f;
                break;
            case TipoMejora::VelocidadRegeneracion:
                nave.intervaloRegeneracion = std::max(0.3205f, nave.intervaloRegeneracion * 0.85f);
                break;
            case TipoMejora::VelocidadAtaque:
                nave.cooldownDisparo *= 0.85f;
                break;
            case TipoMejora::AtaqueTeledirigido:
                if (!nave.teledirigidoDesbloqueado) {
                    nave.teledirigidoDesbloqueado = true;
                    nave.cooldownDisparo /= 1.50f;
                    nave.danoBaseProyectil *= 1.50f;
                } else {
                    nave.danoBaseProyectil *= 1.25f;
                }
                break;
            case TipoMejora::Defensa:
                nave.defensa = std::min(0.75f, nave.defensa + 0.025f);
                break;
        }

        pendienteSeleccionMejora = false;
        return true;
    }

    void generarOpcionesMejora() {
        static constexpr std::array<TarjetaMejora, 12> kCatalogo{{
            {TipoMejora::Dano,                  "DANO X1.5",      "MULTIPLICA DANO ACTUAL"},
            {TipoMejora::Proyectiles,           "+1 PROYECTIL",   "SUMA PROYECTIL POR RAFAGA"},
            {TipoMejora::Evasion,               "EVASION",        "+0.25S INVULNERABILIDAD"},
            {TipoMejora::Alcance,               "ALCANCE +15%",   "+15% VIDA DE PROYECTIL"},
            {TipoMejora::HpMaximo,              "HP MAX +15%",    "+15% INTEGRIDAD MAXIMA"},
            {TipoMejora::ProbCritico,           "CRITICO +5%",    "+5% PROB. GOLPE CRITICO"},
            {TipoMejora::DanoCritico,           "DANO CRIT +15%", "+0.15X MULT. CRITICO"},
            {TipoMejora::Regeneracion,          "REGEN +10%",     "+10% CURACION POR TRAMO"},
            {TipoMejora::VelocidadRegeneracion, "VEL REGEN -15%", "-15% INTERVALO CURACION"},
            {TipoMejora::VelocidadAtaque,       "CADENCIA +15%",  "-15% TIEMPO ENTRE DISPAROS"},
            {TipoMejora::AtaqueTeledirigido,    "TELEDIRIGIDO",   "MISIL GUIADO 1.5X DANO/VEL"},
            {TipoMejora::Defensa,               "DEFENSA +2.5%",  "-2.5% DANO RECIBIDO"}
        }};

        std::array<std::size_t, 12> indices{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        std::shuffle(indices.begin(), indices.end(), rng_);
        for (std::size_t i = 0; i < 3; ++i) {
            opcionesMejoraActuales[i] = kCatalogo[indices[i]];
        }
    }

private:
    std::mt19937 rng_{42u};

    void emitirProyectil(
        const Vec3& origen,
        const Vec3& velocidad,
        float dano,
        float tiempoVida,
        bool esDeJugador,
        bool teledirigido)
    {
        Proyectil p;
        p.posicion = origen;
        p.velocidad = velocidad;
        p.dano = dano;
        p.tiempoVidaRestante = tiempoVida;
        p.esDeJugador = esDeJugador;
        p.teledirigido = teledirigido;
        proyectiles.push_back(p);
    }

    bool buscarObjetivoMasCercano(const Vec3& desde, Vec3& outObjetivo) const noexcept {
        float mejorDistSq = 1e9f;
        bool encontrado = false;

        for (const auto& e : enemigos) {
            if (!e.activo) continue;
            const float dSq = magnitudeSq(e.posicion - desde);
            if (dSq < mejorDistSq) {
                mejorDistSq = dSq;
                outObjetivo = e.posicion;
                encontrado = true;
            }
        }
        for (const auto& a : asteroides) {
            if (!a.activo) continue;
            const float dSq = magnitudeSq(a.posicion - desde);
            if (dSq < mejorDistSq) {
                mejorDistSq = dSq;
                outObjetivo = a.posicion;
                encontrado = true;
            }
        }
        return encontrado;
    }

    // GDD seccion 3.4: fuerza radial sobre asteroides cercanos + fragmentos puramente visuales sin colision.
    void destruirAsteroide(Asteroide& asteroideDestruido) {
        asteroideDestruido.activo = false;
        puntaje += asteroideDestruido.puntos;

        const float radioOnda = asteroideDestruido.radio * 6.5f;
        const float impulsoMaximo = 11.0f;
        for (auto& otro : asteroides) {
            if (!otro.activo || &otro == &asteroideDestruido) continue;
            const Vec3 impulso = computeRadialExplosionImpulse(
                asteroideDestruido.posicion,
                otro.posicion,
                radioOnda,
                impulsoMaximo);
            otro.velocidad = otro.velocidad + impulso;
        }

        generarFragmentosVisuales(asteroideDestruido);
        generarOrbeXP(asteroideDestruido.posicion, asteroideDestruido.xpOtorgada);
        intentarGenerarPowerUp(asteroideDestruido.posicion);
    }

    void generarFragmentosVisuales(const Asteroide& padre) {
        std::uniform_real_distribution<float> distDir(-1.0f, 1.0f);
        std::uniform_real_distribution<float> distVida(1.4f, 2.3f);

        for (int i = 0; i < 4; ++i) {
            Vec3 dir{distDir(rng_), distDir(rng_), distDir(rng_)};
            if (magnitudeSq(dir) < 1e-4f) {
                dir = Vec3{1.0f, 0.0f, 0.0f};
            } else {
                dir = normalize(dir);
            }

            FragmentoVisualAsteroide frag;
            frag.posicion = padre.posicion + dir * (padre.radio * 0.35f);
            frag.velocidad = (padre.velocidad * 0.4f) + (dir * 5.5f);
            frag.velocidadAngular = Vec3{2.2f * dir.x, 2.5f * dir.y, 1.9f * dir.z};
            frag.escala = padre.radio * 0.28f;
            frag.tiempoVidaRestante = distVida(rng_);
            fragmentosVisuales.push_back(frag);
        }
    }

    void generarOrbeXP(const Vec3& origen, float valorXP) {
        OrbeXP orb;
        orb.posicion = origen;
        orb.velocidad = Vec3{0.0f, 0.0f, 0.4f};
        orb.valorXP = valorXP;
        orbesXP.push_back(orb);
    }

    void otorgarExperiencia(float cantidad) {
        xpActual += cantidad;
        while (xpActual >= xpSiguienteNivel) {
            xpActual -= xpSiguienteNivel;
            nivel += 1;
            xpSiguienteNivel = std::round(xpSiguienteNivel * factorCrecimientoXP);
            generarOpcionesMejora();
            pendienteSeleccionMejora = true;
        }
    }

    void intentarGenerarPowerUp(const Vec3& origen) {
        if (probabilidadDropPowerUp <= 0.0f) return;

        std::uniform_real_distribution<float> distProb(0.0f, 1.0f);
        if (distProb(rng_) > probabilidadDropPowerUp) return;

        std::uniform_int_distribution<int> distTipo(0, 2);
        PowerUp pu;
        pu.posicion = origen;
        pu.velocidad = Vec3{0.0f, -0.4f, 0.0f};
        pu.tipo = static_cast<TipoPowerUp>(distTipo(rng_));
        powerUps.push_back(pu);
    }

    void aplicarPowerUp(TipoPowerUp tipo) noexcept {
        totalPowerUpsRecogidos++;
        ultimoPowerUpRecogido = tipo;

        switch (tipo) {
            case TipoPowerUp::Reparacion:
                nave.vida = std::min(nave.vidaMaxima, nave.vida + 35.0f);
                break;
            case TipoPowerUp::CadenciaRapida:
                nave.tiempoCadenciaRapida = 8.0f;
                break;
            case TipoPowerUp::SobrecargaDano:
                nave.tiempoSobrecargaDano = 8.0f;
                break;
        }
    }

    // Contencion y rebote contra las barreras visibles AABB del sector (GDD seccion 3.2).
    void contenerEnArena(Vec3& pos, Vec3& vel, float radio) const noexcept {
        const AABB arena = limitesArena();
        const float minX = arena.min.x + radio;
        const float maxX = arena.max.x - radio;
        const float minY = arena.min.y + radio;
        const float maxY = arena.max.y - radio;
        const float minZ = arena.min.z + radio;
        const float maxZ = arena.max.z - radio;

        const AABB cajaInterior{Vec3{minX, minY, minZ}, Vec3{maxX, maxY, maxZ}};
        if (checkSphereAABB(BoundingSphere{pos, 0.0f}, cajaInterior)) {
            return;
        }

        if (pos.x < minX) {
            pos.x = minX;
            vel.x = std::fabs(vel.x);
        } else if (pos.x > maxX) {
            pos.x = maxX;
            vel.x = -std::fabs(vel.x);
        }

        if (pos.y < minY) {
            pos.y = minY;
            vel.y = std::fabs(vel.y);
        } else if (pos.y > maxY) {
            pos.y = maxY;
            vel.y = -std::fabs(vel.y);
        }

        if (pos.z < minZ) {
            pos.z = minZ;
            vel.z = std::fabs(vel.z);
        } else if (pos.z > maxZ) {
            pos.z = maxZ;
            vel.z = -std::fabs(vel.z);
        }
    }

    void limpiarInactivos() {
        proyectiles.erase(
            std::remove_if(proyectiles.begin(), proyectiles.end(), [](const Proyectil& p) { return !p.activo; }),
            proyectiles.end());
        asteroides.erase(
            std::remove_if(asteroides.begin(), asteroides.end(), [](const Asteroide& a) { return !a.activo; }),
            asteroides.end());
        fragmentosVisuales.erase(
            std::remove_if(fragmentosVisuales.begin(), fragmentosVisuales.end(), [](const FragmentoVisualAsteroide& f) { return !f.activo; }),
            fragmentosVisuales.end());
        enemigos.erase(
            std::remove_if(enemigos.begin(), enemigos.end(), [](const Enemigo& e) { return !e.activo; }),
            enemigos.end());
        orbesXP.erase(
            std::remove_if(orbesXP.begin(), orbesXP.end(), [](const OrbeXP& o) { return !o.activo; }),
            orbesXP.end());
        powerUps.erase(
            std::remove_if(powerUps.begin(), powerUps.end(), [](const PowerUp& pu) { return !pu.activo; }),
            powerUps.end());
    }
};

} // namespace ast

// Responsable: Gabo | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-11 00:54:12 -05:00