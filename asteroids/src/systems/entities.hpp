#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

#include "systems/collision.hpp"

namespace ast {

namespace detalle_vec {

inline float longitudSq(const Vec3& v) {
    return (v.x * v.x) + (v.y * v.y) + (v.z * v.z);
}

inline float longitud(const Vec3& v) {
    return std::sqrt(longitudSq(v));
}

inline Vec3 normalizar(const Vec3& v) {
    const float len = longitud(v);
    if (len <= 0.00001f) return Vec3{0.0f, 0.0f, 0.0f};
    return Vec3{v.x / len, v.y / len, v.z / len};
}

inline Vec3 productoCruz(const Vec3& a, const Vec3& b) {
    return Vec3{
        (a.y * b.z) - (a.z * b.y),
        (a.z * b.x) - (a.x * b.z),
        (a.x * b.y) - (a.y * b.x)
    };
}

} // namespace detalle_vec

enum class TamanoAsteroide {
    Grande,
    Mediano,
    Pequeno
};

enum class TipoPowerUp {
    Reparacion,
    Escudo,
    CadenciaRapida
};

struct NaveJugador {
    Vec3 posicion{0.0f, 0.0f, 1.5f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};

    // Orientacion de cabina en radianes (yaw alrededor de +Z, pitch inclinacion)
    float yaw{0.0f};
    float pitch{0.0f};

    // Parametros de fisica e inercia residual
    float aceleracionEmpuje{26.0f};
    float velocidadMaxima{18.0f};
    float amortiguacionInercia{1.35f}; // Menor valor = mas deslizamiento espacial
    float radioColision{1.15f};

    // Integridad y proteccion
    float vida{100.0f};
    float vidaMaxima{100.0f};
    float escudo{50.0f};
    float escudoMaximo{100.0f};
    float tiempoInvulnerable{0.0f};

    // Sistema de dos torretas superiores en cabina (+X derecha, +Y adelante, +Z arriba)
    Vec3 offsetTorretaIzq{-0.55f, 0.85f, 0.35f};
    Vec3 offsetTorretaDer{0.55f, 0.85f, 0.35f};
    float cooldownDisparo{0.18f};
    float temporizadorDisparo{0.0f};
    float tiempoCadenciaRapida{0.0f};
    bool siguienteTorretaDerecha{false};
    bool disparoSimultaneo{false};

    BoundingSphere esferaColision() const {
        return BoundingSphere{posicion, radioColision};
    }

    // Ejes ortonormales de cabina: adelante = +Y cuando yaw=0, pitch=0; arriba = +Z
    void calcularEjesCabina(Vec3& adelante, Vec3& derecha, Vec3& arriba) const {
        const float cosPitch = std::cos(pitch);
        adelante = detalle_vec::normalizar(Vec3{
            std::sin(yaw) * cosPitch,
            std::cos(yaw) * cosPitch,
            std::sin(pitch)
        });

        const Vec3 mundoArriba{0.0f, 0.0f, 1.0f};
        derecha = detalle_vec::normalizar(detalle_vec::productoCruz(adelante, mundoArriba));
        arriba = detalle_vec::normalizar(detalle_vec::productoCruz(derecha, adelante));
    }

    Vec3 obtenerPosicionTorreta(bool derechaSeleccionada) const {
        Vec3 adelante, derecha, arriba;
        calcularEjesCabina(adelante, derecha, arriba);
        const Vec3 offset = derechaSeleccionada ? offsetTorretaDer : offsetTorretaIzq;
        return posicion + (derecha * offset.x) + (adelante * offset.y) + (arriba * offset.z);
    }

    void recibirDano(float cantidad) {
        if (tiempoInvulnerable > 0.0f || cantidad <= 0.0f) return;

        if (escudo > 0.0f) {
            const float absorbido = std::min(escudo, cantidad);
            escudo -= absorbido;
            cantidad -= absorbido;
        }
        vida = std::max(0.0f, vida - cantidad);
        tiempoInvulnerable = 0.75f;
    }

    bool estaViva() const {
        return vida > 0.0f;
    }
};

struct Proyectil {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    float radio{0.18f};
    float dano{25.0f};
    float tiempoVidaRestante{2.2f};
    bool activo{true};

    BoundingSphere esferaColision() const {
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
    float vida{75.0f};
    int puntos{100};
    bool activo{true};

    BoundingSphere esferaColision() const {
        return BoundingSphere{posicion, radio};
    }

    static Asteroide crear(TamanoAsteroide tam, const Vec3& pos, const Vec3& vel) {
        Asteroide a;
        a.posicion = pos;
        a.velocidad = vel;
        a.tamano = tam;
        a.activo = true;

        switch (tam) {
            case TamanoAsteroide::Grande:
                a.radio = 2.4f;
                a.vida = 75.0f;
                a.puntos = 100;
                a.velocidadAngular = Vec3{0.35f, 0.50f, 0.25f};
                break;
            case TamanoAsteroide::Mediano:
                a.radio = 1.4f;
                a.vida = 50.0f;
                a.puntos = 200;
                a.velocidadAngular = Vec3{0.65f, 0.85f, 0.45f};
                break;
            case TamanoAsteroide::Pequeno:
                a.radio = 0.75f;
                a.vida = 25.0f;
                a.puntos = 350;
                a.velocidadAngular = Vec3{1.10f, 1.35f, 0.80f};
                break;
        }
        return a;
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

    BoundingSphere esferaColision() const {
        return BoundingSphere{posicion, radio};
    }
};

class SistemaEntidades {
public:
    NaveJugador nave;
    std::vector<Proyectil> proyectiles;
    std::vector<Asteroide> asteroides;
    std::vector<PowerUp> powerUps;
    int puntaje{0};
    float limiteArena{42.0f};

    // Configuracion y telemetria de power-ups
    float probabilidadDropPowerUp{0.35f}; // 35% de probabilidad al destruir un asteroide
    int totalPowerUpsRecogidos{0};
    TipoPowerUp ultimoPowerUpRecogido{TipoPowerUp::Reparacion};

    // entradaMovimiento: x = lateral (-izq/+der), y = avance (+adelante/-atras), z = vertical (-abajo/+arriba)
    void actualizarNave(const Vec3& entradaMovimiento, float yaw, float pitch, bool disparando, float dt) {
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

        Vec3 adelante, derecha, arriba;
        nave.calcularEjesCabina(adelante, derecha, arriba);

        Vec3 direccionEmpuje = (derecha * entradaMovimiento.x)
                             + (adelante * entradaMovimiento.y)
                             + (arriba * entradaMovimiento.z);

        const float magEmpuje = detalle_vec::longitud(direccionEmpuje);
        if (magEmpuje > 0.0001f) {
            direccionEmpuje = direccionEmpuje * (1.0f / magEmpuje);
            nave.velocidad = nave.velocidad + (direccionEmpuje * (nave.aceleracionEmpuje * dt));
        } else {
            // Inercia residual: desaceleracion exponencial suave al soltar propulsores
            const float factorFrenado = std::exp(-nave.amortiguacionInercia * dt);
            nave.velocidad = nave.velocidad * factorFrenado;
            if (detalle_vec::longitudSq(nave.velocidad) < 0.0004f) {
                nave.velocidad = Vec3{0.0f, 0.0f, 0.0f};
            }
        }

        const float rapidezSq = detalle_vec::longitudSq(nave.velocidad);
        if (rapidezSq > nave.velocidadMaxima * nave.velocidadMaxima) {
            nave.velocidad = detalle_vec::normalizar(nave.velocidad) * nave.velocidadMaxima;
        }

        nave.posicion = nave.posicion + (nave.velocidad * dt);
        envolverEnArena(nave.posicion);

        // Disparo desde las dos torretas superiores
        const float cooldownActual = (nave.tiempoCadenciaRapida > 0.0f)
                                         ? (nave.cooldownDisparo * 0.5f)
                                         : nave.cooldownDisparo;

        if (disparando && nave.estaViva() && nave.temporizadorDisparo <= 0.0f) {
            const float velocidadLaser = 48.0f;
            const Vec3 velBase = (adelante * velocidadLaser) + (nave.velocidad * 0.35f);

            if (nave.disparoSimultaneo) {
                emitirProyectil(nave.obtenerPosicionTorreta(false), velBase);
                emitirProyectil(nave.obtenerPosicionTorreta(true), velBase);
            } else {
                emitirProyectil(nave.obtenerPosicionTorreta(nave.siguienteTorretaDerecha), velBase);
                nave.siguienteTorretaDerecha = !nave.siguienteTorretaDerecha;
            }
            nave.temporizadorDisparo = cooldownActual;
        }
    }

    void actualizarMundo(float dt) {
        if (dt <= 0.0f) return;

        // 1. Mover proyectiles
        for (auto& p : proyectiles) {
            if (!p.activo) continue;
            p.posicion = p.posicion + (p.velocidad * dt);
            p.tiempoVidaRestante -= dt;
            if (p.tiempoVidaRestante <= 0.0f) {
                p.activo = false;
            }
        }

        // 2. Mover y rotar asteroides
        for (auto& a : asteroides) {
            if (!a.activo) continue;
            a.posicion = a.posicion + (a.velocidad * dt);
            a.rotacion = a.rotacion + (a.velocidadAngular * dt);
            envolverEnArena(a.posicion);
        }

        // 3. Mover power-ups flotantes con leve oscilacion vertical en +Z
        for (auto& pu : powerUps) {
            if (!pu.activo) continue;
            pu.faseFlotacion += dt * 3.0f;
            pu.posicion = pu.posicion + (pu.velocidad * dt);
            pu.posicion.z += std::sin(pu.faseFlotacion) * 0.35f * dt;
            pu.tiempoVidaRestante -= dt;
            envolverEnArena(pu.posicion);
            if (pu.tiempoVidaRestante <= 0.0f) {
                pu.activo = false;
            }
        }

        // 4. Colisiones proyectil vs asteroide
        std::vector<Asteroide> fragmentosNuevos;
        for (auto& p : proyectiles) {
            if (!p.activo) continue;
            for (auto& a : asteroides) {
                if (!a.activo) continue;
                if (checkSphereSphere(p.esferaColision(), a.esferaColision())) {
                    p.activo = false;
                    a.vida -= p.dano;
                    if (a.vida <= 0.0f) {
                        a.activo = false;
                        puntaje += a.puntos;
                        fragmentarAsteroide(a, fragmentosNuevos);
                        intentarGenerarPowerUp(a.posicion);
                    }
                    break;
                }
            }
        }
        for (const auto& frag : fragmentosNuevos) {
            asteroides.push_back(frag);
        }

        // 5. Colisiones nave vs asteroide y nave vs power-up
        if (nave.estaViva()) {
            const BoundingSphere esferaNave = nave.esferaColision();
            for (auto& a : asteroides) {
                if (!a.activo) continue;
                if (checkSphereSphere(esferaNave, a.esferaColision())) {
                    const float danoImpacto = (a.tamano == TamanoAsteroide::Grande) ? 35.0f
                                            : (a.tamano == TamanoAsteroide::Mediano) ? 22.0f
                                                                                    : 12.0f;
                    nave.recibirDano(danoImpacto);

                    Vec3 normalChoque = nave.posicion - a.posicion;
                    if (detalle_vec::longitudSq(normalChoque) > 0.0001f) {
                        nave.velocidad = detalle_vec::normalizar(normalChoque) * 10.0f;
                    }
                }
            }

            for (auto& pu : powerUps) {
                if (!pu.activo) continue;
                if (checkSphereSphere(esferaNave, pu.esferaColision())) {
                    aplicarPowerUp(pu.tipo);
                    pu.activo = false;
                }
            }
        }

        limpiarInactivos();
    }

private:
    std::mt19937 rng_{42u};

    void emitirProyectil(const Vec3& origen, const Vec3& velocidad) {
        Proyectil p;
        p.posicion = origen;
        p.velocidad = velocidad;
        proyectiles.push_back(p);
    }

    void fragmentarAsteroide(const Asteroide& padre, std::vector<Asteroide>& salida) {
        if (padre.tamano == TamanoAsteroide::Pequeno) return;

        const TamanoAsteroide siguienteTam = (padre.tamano == TamanoAsteroide::Grande)
                                                   ? TamanoAsteroide::Mediano
                                                   : TamanoAsteroide::Pequeno;

        Vec3 perp{-padre.velocidad.y, padre.velocidad.x, padre.velocidad.z * 0.5f};
        if (detalle_vec::longitudSq(perp) < 0.01f) {
            perp = Vec3{1.0f, 0.0f, 0.3f};
        }
        perp = detalle_vec::normalizar(perp);

        const float impulso = 2.4f;
        salida.push_back(Asteroide::crear(siguienteTam, padre.posicion + perp * 0.6f, padre.velocidad + perp * impulso));
        salida.push_back(Asteroide::crear(siguienteTam, padre.posicion - perp * 0.6f, padre.velocidad - perp * impulso));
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

    void aplicarPowerUp(TipoPowerUp tipo) {
        totalPowerUpsRecogidos++;
        ultimoPowerUpRecogido = tipo;

        switch (tipo) {
            case TipoPowerUp::Reparacion:
                nave.vida = std::min(nave.vidaMaxima, nave.vida + 35.0f);
                break;
            case TipoPowerUp::Escudo:
                nave.escudo = std::min(nave.escudoMaximo, nave.escudo + 40.0f);
                break;
            case TipoPowerUp::CadenciaRapida:
                nave.tiempoCadenciaRapida = 8.0f;
                break;
        }
    }

    void envolverEnArena(Vec3& pos) const {
        if (pos.x > limiteArena) pos.x = -limiteArena;
        else if (pos.x < -limiteArena) pos.x = limiteArena;

        if (pos.y > limiteArena) pos.y = -limiteArena;
        else if (pos.y < -limiteArena) pos.y = limiteArena;

        if (pos.z > limiteArena) pos.z = -limiteArena;
        else if (pos.z < -limiteArena) pos.z = limiteArena;
    }

    void limpiarInactivos() {
        proyectiles.erase(
            std::remove_if(proyectiles.begin(), proyectiles.end(), [](const Proyectil& p) { return !p.activo; }),
            proyectiles.end());
        asteroides.erase(
            std::remove_if(asteroides.begin(), asteroides.end(), [](const Asteroide& a) { return !a.activo; }),
            asteroides.end());
        powerUps.erase(
            std::remove_if(powerUps.begin(), powerUps.end(), [](const PowerUp& pu) { return !pu.activo; }),
            powerUps.end());
    }
};

} // namespace ast

// Responsable: Gabo | Agente: Gemini | Modelo: Gemini | Fecha: 2026-12-06 04:00:00 -05:00