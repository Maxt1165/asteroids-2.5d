#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

#include "math/ship_orientation.hpp"
#include "math/vec.hpp"
#include "systems/collision.hpp"
#include "systems/entities.hpp"

namespace ast {

// Roles de enemigos segun GDD seccion 3.5:
// - Alien y NaveAlien: ataque a distancia.
// - Monstruo: cuerpo a cuerpo con doble dano, aparece desde la segunda mitad del sector.
enum class TipoEnemigo {
    Alien,
    NaveAlien,
    Monstruo
};

[[nodiscard]] inline TipoEnemigo clasificarEnemigo(const Enemigo& e) noexcept {
    if (e.danoProyectil <= 0.0f) {
        return TipoEnemigo::Monstruo;
    }
    if (e.puntos >= 200) {
        return TipoEnemigo::NaveAlien;
    }
    return TipoEnemigo::Alien;
}

// Catalogo extendido de mejoras (12 del GDD + proy. teledirigido + velocidad + sprint).
enum class TipoMejoraExt {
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
    ProyectilTeledirigido,
    Defensa,
    VelocidadNave,
    RecargaSprint,
    DistanciaSprint
};

// Categorias visuales y codigo de colores de tarjetas de mejora:
// - Dano (Roja, diana.png)
// - Teledirigido (Verde, dirigido.png)
// - HP (Rosa, hp.png)
// - Proyectiles (Amarilla, proyectiles.png)
// - Nave (Celeste, mejorasNave.png)
enum class CategoriaMejora {
    Dano,
    Teledirigido,
    HP,
    Proyectiles,
    Nave
};

[[nodiscard]] constexpr CategoriaMejora categoriaDeMejora(TipoMejoraExt tipo) noexcept {
    switch (tipo) {
        case TipoMejoraExt::Dano:
        case TipoMejoraExt::ProbCritico:
        case TipoMejoraExt::DanoCritico:
            return CategoriaMejora::Dano;
        case TipoMejoraExt::AtaqueTeledirigido:
        case TipoMejoraExt::ProyectilTeledirigido:
        case TipoMejoraExt::Alcance:
            return CategoriaMejora::Teledirigido;
        case TipoMejoraExt::HpMaximo:
        case TipoMejoraExt::Regeneracion:
        case TipoMejoraExt::VelocidadRegeneracion:
            return CategoriaMejora::HP;
        case TipoMejoraExt::VelocidadAtaque:
        case TipoMejoraExt::Proyectiles:
            return CategoriaMejora::Proyectiles;
        case TipoMejoraExt::Evasion:
        case TipoMejoraExt::Defensa:
        case TipoMejoraExt::VelocidadNave:
        case TipoMejoraExt::RecargaSprint:
        case TipoMejoraExt::DistanciaSprint:
            return CategoriaMejora::Nave;
    }
    return CategoriaMejora::Nave;
}

struct BalizaMejora {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    float radio{5.2f};
    float tiempoVidaRestante{40.0f};
    float faseFlotacion{0.0f};
    bool activo{true};

    [[nodiscard]] BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

enum class ObjetivoTeledirigido {
    Ninguno,
    Asteroide,
    Enemigo,
    Jefe
};

// Misil teledirigido independiente: fija un objetivo dentro del rango de deteccion;
// si ese objetivo se destruye/pierde, continua recto con su ultima trayectoria al infinito.
struct ProyectilTeledirigido {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    float radio{0.48f};
    float dano{15.0f};
    float tiempoVidaRestante{7.0f};
    ObjetivoTeledirigido tipoObjetivo{ObjetivoTeledirigido::Ninguno};
    Vec3 ultimaPosObjetivo{0.0f, 0.0f, 0.0f};
    bool objetivoBloqueado{false};
    bool objetivoPerdido{false};
    bool activo{true};

    [[nodiscard]] BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

struct AgujeroGusano {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    float radio{6.5f};
    bool activo{false};
    bool bloqueadoPorJefe{false};

    [[nodiscard]] BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

// Jefe final al cierre del Sector 3 (calibrado tras segundo testeo: 7800 HP):
// 7800 HP, proyectiles de 40 dano y ataque de embestida de 70 dano.
struct JefeFinal {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    Vec3 velocidad{0.0f, 0.0f, 0.0f};
    float radio{5.0f};
    float vida{7800.0f};
    float vidaMaxima{7800.0f};
    float danoProyectil{40.0f};
    float danoEmbestida{70.0f};
    float velocidadBase{11.0f};
    float velocidadEmbestida{32.0f};
    float cooldownDisparo{1.6f};
    float temporizadorDisparo{1.2f};
    float cooldownEmbestida{6.5f};
    float temporizadorEmbestida{4.0f};
    float duracionEmbestidaRestante{0.0f};
    Vec3 direccionEmbestida{0.0f, -1.0f, 0.0f};
    float cooldownContacto{0.0f};
    bool activo{false};
    bool invocado{false};
    bool derrotado{false};

    [[nodiscard]] BoundingSphere esferaColision() const noexcept {
        return BoundingSphere{posicion, radio};
    }
};

// Explosion visual corta en 3D (renderizada con explosion.png).
struct EfectoExplosion {
    Vec3 posicion{0.0f, 0.0f, 0.0f};
    float escala{4.0f};
    float tiempoRestante{0.45f};
};

// Estadisticas acumuladas por sector y en toda la partida.
struct EstadisticasSector {
    int asteroidesDestruidos{0};
    int aliensDestruidos{0};
    int navesDestruidas{0};
    int monstruosDestruidos{0};
    float danoTotalInfligido{0.0f};

    void reiniciar() noexcept {
        asteroidesDestruidos = 0;
        aliensDestruidos = 0;
        navesDestruidas = 0;
        monstruosDestruidos = 0;
        danoTotalInfligido = 0.0f;
    }

    void acumularDesde(const EstadisticasSector& otro) noexcept {
        asteroidesDestruidos += otro.asteroidesDestruidos;
        aliensDestruidos += otro.aliensDestruidos;
        navesDestruidas += otro.navesDestruidas;
        monstruosDestruidos += otro.monstruosDestruidos;
        danoTotalInfligido += otro.danoTotalInfligido;
    }
};

// Snapshot previo a SistemaEntidades::actualizarMundo para medir bajas y dano exacto.
struct SnapshotMundo {
    std::vector<Vec3> posAsteroides;
    std::vector<Vec3> posEnemigos;
    int aliens{0};
    int naves{0};
    int monstruos{0};
    float sumaVidaAsteroides{0.0f};
    float sumaVidaEnemigos{0.0f};
};

// Configuracion de progresion por sectores y director de dificultad.
struct ConfiguracionProgresion {
    int totalSectores{3};
    float duracionSectorSegundos{180.0f}; // GDD: 3 minutos por sector
    float tasaSobretiempoPorSeg{0.015f};  // Escalado lineal si no entra al agujero de gusano
    int maxAsteroidesBase{14};
    int maxEnemigosBase{7};
    float distanciaMinSpawnNave{28.0f};
    float distanciaMaxSpawnNave{82.0f};
};

// Orquesta los 3 sectores, agujero de gusano, sobretiempo, director de spawn,
// disparo normal con patron progresivo, torreta teledirigida independiente,
// balizas (incluyendo +100/+200 XP), cola de mejoras por nivel y jefe final.
class DirectorProgresion {
public:
    static constexpr int kMaxNivelProyectilesNormales = 5; // 0..5 => 2, 3, 4, 5, 6, 7 proyectiles
    static constexpr int kMaxProyectilesTeledirigidos = 5;

    ConfiguracionProgresion config{};
    int sectorActual{1};
    float tiempoEnSector{0.0f};
    float tiempoSobretiempo{0.0f};
    float tiempoTotalPartida{0.0f};

    AgujeroGusano agujero{};
    JefeFinal jefe{};
    std::vector<EfectoExplosion> explosiones;
    std::vector<BalizaMejora> balizas;
    std::vector<ProyectilTeledirigido> proyectilesTeledirigidos;

    // Disparo normal controlado por patron progresivo (2 -> 3 -> 4 -> 5 -> 6 -> 7)
    int nivelProyectilesNormales{0}; // 0: 2 lados | 1: +centro | 2: 2/lado | 3: +centro | 4: 3/lado | 5: +centro
    float velocidadLaserNormal{57.6f}; // +20% sobre 48 u/s
    float temporizadorDisparoNormal{0.0f};
    bool disparoNormalEsteFrame{false};

    // Torreta teledirigida independiente:
    // - Cadencia siempre <= cadencia del disparo base (cooldown >= cooldownDisparo * 1.25).
    // - Rango de deteccion ampliado por la mejora Alcance (+15%), incluso acumulada antes de desbloquear.
    bool torretaTeledirigidaActiva{false};
    int proyectilesTeledirigidosPorRafaga{1};
    float rangoDeteccionTeledirigido{52.0f};
    float velocidadTeledirigido{34.0f};
    float multDanoTeledirigido{1.5f};
    float temporizadorTeledirigido{0.0f};
    bool disparoTeledirigidoEsteFrame{false};

    // Cola de selecciones de mejora por niveles subidos (ej. baliza +100/+200 XP)
    // y penalizacion acumulativa de -10 XP por cada shuffle/reroll de tarjetas.
    int mejorasEnCola{0};
    int rollsEnSeleccionActual{0};
    float penalizacionXPShuffleAcumulada{0.0f};
    std::array<TipoMejoraExt, 3> tiposOpcionesActuales{
        TipoMejoraExt::Dano, TipoMejoraExt::HpMaximo, TipoMejoraExt::VelocidadAtaque};
    bool recogioBalizaEsteFrame{false};
    bool subioNivelEsteFrame{false};

    // Sistema de Sprint (tecla Shift):
    // Impulsa la nave hacia donde apunta una distancia base de ~2.5x el largo de la nave (25 u).
    // Recarga base de 3.0 s reducible con mejoras hasta 0.5 s.
    static constexpr float kCooldownSprintMinimo = 0.50f;
    static constexpr float kDistanciaSprintMaxima = 70.0f;
    float distanciaSprint{25.0f};        // ~2.5x largo de nave.obj (10 u)
    float duracionSprint{0.24f};
    float cooldownSprint{3.00f};         // Base 3.0 s hasta 0.5 s
    float temporizadorCooldownSprint{0.0f};
    float tiempoSprintRestante{0.0f};
    Vec3 direccionSprint{0.0f, 1.0f, 0.0f};
    bool sprintActivoEsteFrame{false};

    // Aviso en pantalla (baliza de mejora, apertura de agujero, llegada de jefe, etc.).
    const char* textoAviso{nullptr};
    float tiempoAvisoRestante{0.0f};

    // Transicion entre sectores (pantalla de fin de escenario con estadisticas)
    bool transicionSectorPendiente{false};
    int sectorCompletado{0};
    EstadisticasSector statsSectorActual{};
    EstadisticasSector statsUltimoSector{};
    EstadisticasSector statsPartida{};

    bool victoriaAlcanzada{false};

    void reiniciar(SistemaEntidades& sim, std::uint32_t seed = 1337u) {
        rng_.seed(seed);
        sectorActual = 1;
        tiempoEnSector = 0.0f;
        tiempoSobretiempo = 0.0f;
        tiempoTotalPartida = 0.0f;
        agujero = AgujeroGusano{};
        jefe = JefeFinal{};
        explosiones.clear();
        balizas.clear();
        proyectilesTeledirigidos.clear();

        nivelProyectilesNormales = 0;
        velocidadLaserNormal = 57.6f;
        temporizadorDisparoNormal = 0.0f;
        disparoNormalEsteFrame = false;

        torretaTeledirigidaActiva = false;
        proyectilesTeledirigidosPorRafaga = 1;
        rangoDeteccionTeledirigido = 52.0f;
        velocidadTeledirigido = 34.0f;
        multDanoTeledirigido = 1.5f;
        temporizadorTeledirigido = 0.0f;
        disparoTeledirigidoEsteFrame = false;

        mejorasEnCola = 0;
        rollsEnSeleccionActual = 0;
        penalizacionXPShuffleAcumulada = 0.0f;
        recogioBalizaEsteFrame = false;
        subioNivelEsteFrame = false;

        distanciaSprint = 25.0f;
        duracionSprint = 0.24f;
        cooldownSprint = 3.00f;
        temporizadorCooldownSprint = 0.0f;
        tiempoSprintRestante = 0.0f;
        direccionSprint = Vec3{0.0f, 1.0f, 0.0f};
        sprintActivoEsteFrame = false;

        textoAviso = nullptr;
        tiempoAvisoRestante = 0.0f;
        transicionSectorPendiente = false;
        sectorCompletado = 0;
        statsSectorActual.reiniciar();
        statsUltimoSector.reiniciar();
        statsPartida.reiniciar();
        victoriaAlcanzada = false;
        temporizadorSpawnAsteroide_ = 0.5f;
        temporizadorSpawnEnemigo_ = 2.0f;
        temporizadorSpawnBaliza_ = 14.0f;
        faseOleadaAnunciada_ = 0;

        // Reiniciar estado de la partida respetando escala 1:1 con nave.obj
        sim = SistemaEntidades{};
        sim.limiteArena = 120.0f;
        sim.probabilidadDropPowerUp = 0.0f; // Balizas gestionadas por DirectorProgresion (+100/+200 XP)
        sim.nave.posicion = Vec3{0.0f, 0.0f, 0.0f};
        sim.nave.velocidad = Vec3{0.0f, 0.35f, 0.0f};
        sim.nave.radioColision = 3.2f;
        sim.nave.velocidadMaxima = 24.0f;
        sim.nave.aceleracionEmpuje = 34.0f;
        sim.nave.disparoAutomatico = false; // Patron progresivo y cadencia manejados aqui
        sim.nave.cooldownDisparo = 0.35f;   // Recarga base agil (~2.85 rafagas/s)
        sim.nave.alcanceBaseProyectil = 2.6f;
        sim.nave.duracionEvasion = 0.45f;   // Gracia base anti-instakill ante colisiones continuas

        nivelRastreado_ = sim.nivel;
        poblarSectorInicial(sim);
        mostrarAviso("SECTOR 1 - CAMPO DE ASTEROIDES", 4.0f);
    }

    [[nodiscard]] int cantidadProyectilesNormales() const noexcept {
        return 2 + std::clamp(nivelProyectilesNormales, 0, kMaxNivelProyectilesNormales);
    }

    // Offsets laterales (eje X local de la nave) para cada nivel de suma de proyectiles:
    // Nivel 0 (base): 2 -> izq, der
    // Nivel 1: 3 -> izq, centro, der
    // Nivel 2: 4 -> 2 izq, 2 der
    // Nivel 3: 5 -> 2 izq, centro, 2 der
    // Nivel 4: 6 -> 3 izq, 3 der
    // Nivel 5: 7 -> 3 izq, centro, 3 der
    [[nodiscard]] std::vector<float> offsetsLateralesNormales() const {
        switch (std::clamp(nivelProyectilesNormales, 0, kMaxNivelProyectilesNormales)) {
            case 0: return {-2.50f, 2.50f};
            case 1: return {-2.50f, 0.0f, 2.50f};
            case 2: return {-3.10f, -1.90f, 1.90f, 3.10f};
            case 3: return {-3.10f, -1.90f, 0.0f, 1.90f, 3.10f};
            case 4: return {-3.50f, -2.50f, -1.50f, 1.50f, 2.50f, 3.50f};
            default: return {-3.50f, -2.50f, -1.50f, 0.0f, 1.50f, 2.50f, 3.50f};
        }
    }

    [[nodiscard]] float factorEscaladoSector() const noexcept {
        const float baseSector = (sectorActual == 1) ? 1.0f
                               : (sectorActual == 2) ? 1.50f
                                                     : 2.05f;
        const float sobretiempo = 1.0f + (tiempoSobretiempo * config.tasaSobretiempoPorSeg);
        return baseSector * sobretiempo;
    }

    // Escalado progresivo de vida: +16% cada 25 segundos transcurridos (+ sobretiempo).
    [[nodiscard]] float factorVidaTiempo() const noexcept {
        const int pasos25s = static_cast<int>(tiempoTotalPartida / 25.0f);
        const float escalaTiempo = 1.0f + (0.16f * static_cast<float>(pasos25s));
        const float sobretiempo = 1.0f + (tiempoSobretiempo * config.tasaSobretiempoPorSeg);
        return escalaTiempo * sobretiempo;
    }

    [[nodiscard]] float factorXPSector() const noexcept {
        if (sectorActual == 2) return 1.25f;
        if (sectorActual >= 3) return 1.50f;
        return 1.0f;
    }

    [[nodiscard]] float tiempoRestanteSector() const noexcept {
        return std::max(0.0f, config.duracionSectorSegundos - tiempoEnSector);
    }

    // Umbrales de oleada: en Sector 1 son 30s / 60s / 90s; desde Sector 2 se reducen a la mitad (15s / 30s / 45s).
    [[nodiscard]] float umbralAliensSector() const noexcept {
        return (sectorActual >= 2) ? 15.0f : 30.0f;
    }

    [[nodiscard]] float umbralNavesSector() const noexcept {
        return (sectorActual >= 2) ? 30.0f : 60.0f;
    }

    [[nodiscard]] float umbralMonstruosSector() const noexcept {
        return (sectorActual >= 2) ? 45.0f : (config.duracionSectorSegundos * 0.5f);
    }

    [[nodiscard]] bool enSegundaMitadSector() const noexcept {
        return tiempoEnSector >= umbralMonstruosSector();
    }

    [[nodiscard]] bool tieneMejoraPendiente() const noexcept {
        return mejorasEnCola > 0;
    }

    [[nodiscard]] bool sprintListo() const noexcept {
        return temporizadorCooldownSprint <= 0.0f && tiempoSprintRestante <= 0.0f;
    }

    [[nodiscard]] float progresoRecargaSprint() const noexcept {
        if (cooldownSprint <= 0.0f || temporizadorCooldownSprint <= 0.0f) {
            return 1.0f;
        }
        return std::clamp(1.0f - (temporizadorCooldownSprint / cooldownSprint), 0.0f, 1.0f);
    }

    // Activa el impulso Sprint hacia la direccion en que apunta la nave (tecla Shift).
    bool activarSprint(SistemaEntidades& sim) noexcept {
        if (!sim.nave.estaViva() || !sprintListo()) {
            return false;
        }
        const ShipOrientation orient = ShipOrientation::fromYawPitch(sim.nave.yaw, sim.nave.pitch);
        direccionSprint = orient.forward;
        tiempoSprintRestante = duracionSprint;
        temporizadorCooldownSprint = cooldownSprint;
        sim.nave.ultimaDireccionEmpuje = direccionSprint;
        sim.nave.velocidad = direccionSprint * sim.nave.velocidadMaxima;
        sim.nave.tiempoInvulnerable = std::max(sim.nave.tiempoInvulnerable, duracionSprint);
        sprintActivoEsteFrame = true;
        return true;
    }

    void mostrarAviso(const char* mensaje, float duracion = 3.5f) noexcept {
        textoAviso = mensaje;
        tiempoAvisoRestante = duracion;
    }

    // Otorga XP directamente (por ejemplo desde balizas +100/+200 XP) y encola todas las
    // subidas de nivel para que el jugador elija cada tarjeta una por una.
    void otorgarXPConCola(SistemaEntidades& sim, float cantidad) {
        if (cantidad <= 0.0f) return;
        sim.xpActual += cantidad;
        int subidos = 0;
        while (sim.xpActual >= sim.xpSiguienteNivel) {
            sim.xpActual -= sim.xpSiguienteNivel;
            sim.nivel += 1;
            sim.xpSiguienteNivel = std::round(sim.xpSiguienteNivel * sim.factorCrecimientoXP);
            ++subidos;
        }
        if (subidos > 0) {
            nivelRastreado_ = sim.nivel;
            encolarMejoras(sim, subidos);
        }
    }

    // Genera 3 tarjetas aleatorias coherentes con el estado actual (tope de 5 mejoras en proyectiles
    // normales, texto logico para Alcance y tarjeta dedicada para +1 Proyectil Teledirigido).
    void generarOpcionesMejoraPropias(SistemaEntidades& sim) {
        struct EntradaCatalogo {
            TipoMejoraExt tipo;
            const char* titulo;
            const char* descripcion;
        };

        std::vector<EntradaCatalogo> pool;
        pool.reserve(13);
        pool.push_back({TipoMejoraExt::Dano, "DANO X1.5", "MULTIPLICA DANO ACTUAL"});
        if (nivelProyectilesNormales < kMaxNivelProyectilesNormales) {
            pool.push_back({TipoMejoraExt::Proyectiles, "+1 PROYECTIL", "ANADE PROYECTIL A RAFAGA"});
        }
        pool.push_back({TipoMejoraExt::Evasion, "EVASION", "+0.30S INVULNERABILIDAD"});
        pool.push_back({TipoMejoraExt::Alcance, "ALCANCE +15%", "+15% RANGO DETECCION TELEDIR."});
        pool.push_back({TipoMejoraExt::HpMaximo, "HP MAX +15%", "+15% INTEGRIDAD MAXIMA"});
        pool.push_back({TipoMejoraExt::ProbCritico, "CRITICO +5%", "+5% PROB. GOLPE CRITICO"});
        pool.push_back({TipoMejoraExt::DanoCritico, "DANO CRIT +15%", "+0.15X MULT. CRITICO"});
        pool.push_back({TipoMejoraExt::Regeneracion, "REGEN +10%", "+10% CURACION POR TRAMO"});
        pool.push_back({TipoMejoraExt::VelocidadRegeneracion, "VEL REGEN -15%", "-15% INTERVALO CURACION"});
        pool.push_back({TipoMejoraExt::VelocidadAtaque, "CADENCIA +15%", "-15% TIEMPO ENTRE DISPAROS"});
        pool.push_back({
            TipoMejoraExt::AtaqueTeledirigido,
            torretaTeledirigidaActiva ? "TELEDIRIGIDO +" : "TORRETA TELEDIR.",
            torretaTeledirigidaActiva ? "+25% DANO MISIL TELEDIRIGIDO" : "DESBLOQUEA TORRETA TELEDIR."
        });
        if (torretaTeledirigidaActiva && proyectilesTeledirigidosPorRafaga < kMaxProyectilesTeledirigidos) {
            pool.push_back({
                TipoMejoraExt::ProyectilTeledirigido,
                "+1 PROY. TELEDIR",
                "+1 MISIL EN TORRETA TELEDIR."
            });
        }
        pool.push_back({TipoMejoraExt::Defensa, "DEFENSA +2.5%", "-2.5% DANO RECIBIDO"});
        pool.push_back({TipoMejoraExt::VelocidadNave, "VELOCIDAD +15%", "+15% VELOCIDAD Y EMPUJE"});
        if (cooldownSprint > kCooldownSprintMinimo + 0.01f) {
            pool.push_back({TipoMejoraExt::RecargaSprint, "SPRINT RECARGA", "-0.5S RECARGA DE SPRINT"});
        }
        if (distanciaSprint < kDistanciaSprintMaxima - 0.5f) {
            pool.push_back({TipoMejoraExt::DistanciaSprint, "SPRINT ALCANCE", "+25% DISTANCIA DE SPRINT"});
        }

        const auto prevTipos = tiposOpcionesActuales;
        for (int intento = 0; intento < 6; ++intento) {
            std::shuffle(pool.begin(), pool.end(), rng_);
            if (pool.size() < 3 ||
                pool[0].tipo != prevTipos[0] ||
                pool[1].tipo != prevTipos[1] ||
                pool[2].tipo != prevTipos[2])
            {
                break;
            }
        }
        for (std::size_t i = 0; i < 3 && i < pool.size(); ++i) {
            tiposOpcionesActuales[i] = pool[i].tipo;
            sim.opcionesMejoraActuales[i] = TarjetaMejora{TipoMejora::Dano, pool[i].titulo, pool[i].descripcion};
        }
    }

    // Cambia las 3 tarjetas actuales por unas nuevas aplicando una penalizacion acumulativa
    // de -10 XP para el inicio del siguiente nivel.
    void hacerShuffleTarjetas(SistemaEntidades& sim) {
        rollsEnSeleccionActual += 1;
        penalizacionXPShuffleAcumulada += 10.0f;
        generarOpcionesMejoraPropias(sim);
    }

    // Aplica la tarjeta seleccionada en [1..3], descuenta 1 de la cola y prepara la siguiente
    // si aun quedan mejoras en cola. Devuelve true si se aplico correctamente.
    bool aplicarTarjetaMejoraDesacoplada(SistemaEntidades& sim, int opcion1a3) {
        if (opcion1a3 < 1 || opcion1a3 > 3) {
            return false;
        }

        const TipoMejoraExt tipo = tiposOpcionesActuales[static_cast<std::size_t>(opcion1a3 - 1)];
        switch (tipo) {
            case TipoMejoraExt::Dano:
                sim.nave.danoBaseProyectil *= 1.50f;
                break;
            case TipoMejoraExt::Proyectiles:
                nivelProyectilesNormales =
                    std::min(kMaxNivelProyectilesNormales, nivelProyectilesNormales + 1);
                break;
            case TipoMejoraExt::Evasion:
                sim.nave.duracionEvasion = std::min(2.25f, sim.nave.duracionEvasion + 0.30f);
                break;
            case TipoMejoraExt::Alcance:
                // Solo aumenta el rango de deteccion de teledirigidos (se guarda si aun no se desbloquea)
                rangoDeteccionTeledirigido *= 1.15f;
                break;
            case TipoMejoraExt::HpMaximo:
                sim.nave.vidaMaxima *= 1.15f;
                sim.nave.vida = std::min(sim.nave.vidaMaxima, sim.nave.vida * 1.15f);
                break;
            case TipoMejoraExt::ProbCritico:
                sim.nave.probCritico = std::min(0.75f, sim.nave.probCritico + 0.05f);
                break;
            case TipoMejoraExt::DanoCritico:
                sim.nave.multiplicadorCritico += 0.15f;
                break;
            case TipoMejoraExt::Regeneracion:
                sim.nave.factorRegeneracion *= 1.10f;
                break;
            case TipoMejoraExt::VelocidadRegeneracion:
                sim.nave.intervaloRegeneracion = std::max(0.3205f, sim.nave.intervaloRegeneracion * 0.85f);
                break;
            case TipoMejoraExt::VelocidadAtaque:
                sim.nave.cooldownDisparo = std::max(0.10f, sim.nave.cooldownDisparo * 0.85f);
                break;
            case TipoMejoraExt::AtaqueTeledirigido:
                if (!torretaTeledirigidaActiva) {
                    torretaTeledirigidaActiva = true;
                    temporizadorTeledirigido = 0.0f;
                } else {
                    multDanoTeledirigido *= 1.25f;
                }
                break;
            case TipoMejoraExt::ProyectilTeledirigido:
                proyectilesTeledirigidosPorRafaga =
                    std::min(kMaxProyectilesTeledirigidos, proyectilesTeledirigidosPorRafaga + 1);
                break;
            case TipoMejoraExt::Defensa:
                sim.nave.defensa = std::min(0.75f, sim.nave.defensa + 0.025f);
                break;
            case TipoMejoraExt::VelocidadNave:
                sim.nave.velocidadMaxima = std::min(48.0f, sim.nave.velocidadMaxima * 1.15f);
                sim.nave.aceleracionEmpuje = std::min(75.0f, sim.nave.aceleracionEmpuje * 1.15f);
                break;
            case TipoMejoraExt::RecargaSprint:
                cooldownSprint = std::max(kCooldownSprintMinimo, cooldownSprint - 0.50f);
                break;
            case TipoMejoraExt::DistanciaSprint:
                distanciaSprint = std::min(kDistanciaSprintMaxima, distanciaSprint * 1.25f);
                break;
        }

        // Aplicar penalizacion acumulativa de shuffles (-10 XP por roll) al comenzar el nivel siguiente
        if (penalizacionXPShuffleAcumulada > 0.0f) {
            sim.xpActual -= penalizacionXPShuffleAcumulada;
            penalizacionXPShuffleAcumulada = 0.0f;
        }
        rollsEnSeleccionActual = 0;

        if (mejorasEnCola > 0) {
            mejorasEnCola -= 1;
        }
        if (mejorasEnCola > 0) {
            generarOpcionesMejoraPropias(sim);
            sim.pendienteSeleccionMejora = true;
        } else {
            sim.pendienteSeleccionMejora = false;
        }
        return true;
    }

    void actualizar(SistemaEntidades& sim, float dt) {
        disparoNormalEsteFrame = false;
        disparoTeledirigidoEsteFrame = false;
        recogioBalizaEsteFrame = false;
        subioNivelEsteFrame = false;

        if (dt <= 0.0f || victoriaAlcanzada || !sim.nave.estaViva()) {
            return;
        }

        tiempoTotalPartida += dt;
        tiempoEnSector += dt;

        if (tiempoAvisoRestante > 0.0f) {
            tiempoAvisoRestante = std::max(0.0f, tiempoAvisoRestante - dt);
            if (tiempoAvisoRestante <= 0.0f) {
                textoAviso = nullptr;
            }
        }

        // 1. Sincronizar niveles subidos por orbes de XP en entities.hpp hacia la cola de mejoras
        if (sim.nivel > nivelRastreado_) {
            const int subidos = sim.nivel - nivelRastreado_;
            nivelRastreado_ = sim.nivel;
            encolarMejoras(sim, subidos);
        }

        // 2. Actualizar balizas de mejora, atraer orbes XP y aplicar impulso Sprint activo
        actualizarSprint(sim, dt);
        actualizarBalizas(sim, dt);
        actualizarAtraccionXP(sim, dt);

        // 3. Emitir disparos normales (patron 2..7) y torreta teledirigida independiente
        //    Ambos respetan sim.nave.tiempoCadenciaRapida (x2 cadencia de balizas).
        actualizarDisparoNormal(sim, dt);
        actualizarDisparoTeledirigido(sim, dt);
        actualizarProyectilesTeledirigidos(sim, dt);

        // 4. Evitar que monstruos se queden pegados en contacto continuo tras golpear
        aplicarSeparacionMonstruos(sim);

        // 5. Actualizar explosiones visuales
        for (auto& ex : explosiones) {
            ex.tiempoRestante -= dt;
        }
        explosiones.erase(
            std::remove_if(explosiones.begin(), explosiones.end(),
                           [](const EfectoExplosion& ex) { return ex.tiempoRestante <= 0.0f; }),
            explosiones.end());

        // 6. Apertura del agujero de gusano al cumplir los 3 minutos del sector
        if (!agujero.activo && tiempoEnSector >= config.duracionSectorSegundos) {
            activarAgujeroGusano(sim);
        }

        // 7. Sobretiempo si el jugador permanece en el sector sin entrar al agujero
        if (agujero.activo && !jefe.activo) {
            tiempoSobretiempo += dt;
        }

        // 8. Director de spawning (0-30s asteroides, 30-60s +aliens, 60-90s +naves, >=90s +monstruos)
        actualizarSpawning(sim, dt);

        // 9. Actualizar Jefe Final (si esta activo en el Sector 3)
        if (jefe.activo) {
            actualizarJefe(sim, dt);
        }

        // 10. Verificar interaccion manual con el agujero de gusano
        if (agujero.activo && checkSphereSphere(sim.nave.esferaColision(), agujero.esferaColision())) {
            if (sectorActual < config.totalSectores) {
                // Entrar en pantalla de fin de escenario; el avance real ocurre al pulsar Continuar
                transicionSectorPendiente = true;
                sectorCompletado = sectorActual;
                statsUltimoSector = statsSectorActual;
                agujero.activo = false;
            } else {
                if (!jefe.invocado) {
                    invocarJefeFinal(sim);
                } else if (jefe.derrotado) {
                    victoriaAlcanzada = true;
                    mostrarAviso("ESCAPE COMPLETADO - VICTORIA", 5.0f);
                }
            }
        }
    }

    // Confirmado por el jugador desde la pantalla de fin de escenario (boton Continuar).
    void confirmarSiguienteSector(SistemaEntidades& sim) {
        if (!transicionSectorPendiente) {
            return;
        }
        transicionSectorPendiente = false;
        statsSectorActual.reiniciar();
        avanzarSiguienteSector(sim);
    }

    // Captura estado antes de sim.actualizarMundo(dt) para contabilizar bajas por tipo y dano real.
    [[nodiscard]] SnapshotMundo capturarSnapshotMundo(const SistemaEntidades& sim) const {
        SnapshotMundo snap{};
        snap.posAsteroides.reserve(sim.asteroides.size());
        for (const auto& a : sim.asteroides) {
            if (!a.activo) continue;
            snap.posAsteroides.push_back(a.posicion);
            snap.sumaVidaAsteroides += std::max(0.0f, a.vida);
        }

        snap.posEnemigos.reserve(sim.enemigos.size());
        for (const auto& e : sim.enemigos) {
            if (!e.activo) continue;
            snap.posEnemigos.push_back(e.posicion);
            snap.sumaVidaEnemigos += std::max(0.0f, e.vida);
            const TipoEnemigo t = clasificarEnemigo(e);
            if (t == TipoEnemigo::Monstruo) ++snap.monstruos;
            else if (t == TipoEnemigo::NaveAlien) ++snap.naves;
            else ++snap.aliens;
        }
        return snap;
    }

    // Compara tras sim.actualizarMundo(dt) para registrar explosiones, balizas y estadisticas exactas.
    void procesarSnapshotPostMundo(const SnapshotMundo& antes, const SistemaEntidades& sim) {
        int aliensDespues = 0, navesDespues = 0, monstruosDespues = 0;
        float vidaAstDespues = 0.0f, vidaEneDespues = 0.0f;

        for (const auto& a : sim.asteroides) {
            if (!a.activo) continue;
            vidaAstDespues += std::max(0.0f, a.vida);
        }
        for (const auto& e : sim.enemigos) {
            if (!e.activo) continue;
            vidaEneDespues += std::max(0.0f, e.vida);
            const TipoEnemigo t = clasificarEnemigo(e);
            if (t == TipoEnemigo::Monstruo) ++monstruosDespues;
            else if (t == TipoEnemigo::NaveAlien) ++navesDespues;
            else ++aliensDespues;
        }

        const float danoAst = std::max(0.0f, antes.sumaVidaAsteroides - vidaAstDespues);
        const float danoEne = std::max(0.0f, antes.sumaVidaEnemigos - vidaEneDespues);
        const float danoTotal = danoAst + danoEne;
        statsSectorActual.danoTotalInfligido += danoTotal;
        statsPartida.danoTotalInfligido += danoTotal;

        const int bajaAst = std::max(0, static_cast<int>(antes.posAsteroides.size()) - static_cast<int>(sim.asteroides.size()));
        const int bajaAliens = std::max(0, antes.aliens - aliensDespues);
        const int bajaNaves = std::max(0, antes.naves - navesDespues);
        const int bajaMonstruos = std::max(0, antes.monstruos - monstruosDespues);

        statsSectorActual.asteroidesDestruidos += bajaAst;
        statsSectorActual.aliensDestruidos += bajaAliens;
        statsSectorActual.navesDestruidas += bajaNaves;
        statsSectorActual.monstruosDestruidos += bajaMonstruos;

        statsPartida.asteroidesDestruidos += bajaAst;
        statsPartida.aliensDestruidos += bajaAliens;
        statsPartida.navesDestruidas += bajaNaves;
        statsPartida.monstruosDestruidos += bajaMonstruos;

        registrarExplosionesDesdeDiff(
            antes.posAsteroides, sim.asteroides.size(),
            antes.posEnemigos, sim.enemigos.size());
    }

    // Registra explosiones visuales y posible drop de baliza al destruirse asteroides o enemigos.
    void registrarExplosionesDesdeDiff(
        const std::vector<Vec3>& posAsteroidesAntes,
        std::size_t numAsteroidesDespues,
        const std::vector<Vec3>& posEnemigosAntes,
        std::size_t numEnemigosDespues)
    {
        if (numAsteroidesDespues < posAsteroidesAntes.size()) {
            const std::size_t diff = posAsteroidesAntes.size() - numAsteroidesDespues;
            std::uniform_real_distribution<float> distDrop(0.0f, 1.0f);
            for (std::size_t i = 0; i < diff && i < posAsteroidesAntes.size(); ++i) {
                explosiones.push_back(EfectoExplosion{posAsteroidesAntes[i], 5.5f, 0.45f});
                if (balizas.size() < 4 && distDrop(rng_) < 0.18f) {
                    BalizaMejora b{};
                    b.posicion = posAsteroidesAntes[i];
                    balizas.push_back(b);
                }
            }
        }
        if (numEnemigosDespues < posEnemigosAntes.size()) {
            const std::size_t diff = posEnemigosAntes.size() - numEnemigosDespues;
            for (std::size_t i = 0; i < diff && i < posEnemigosAntes.size(); ++i) {
                explosiones.push_back(EfectoExplosion{posEnemigosAntes[i], 4.2f, 0.45f});
            }
        }
    }

private:
    std::mt19937 rng_{1337u};
    float temporizadorSpawnAsteroide_{0.5f};
    float temporizadorSpawnEnemigo_{2.0f};
    float temporizadorSpawnBaliza_{14.0f};
    int faseOleadaAnunciada_{0}; // 0: asteroides, 1: aliens (30s), 2: naves (60s), 3: monstruos (90s)
    int nivelRastreado_{1};

    void encolarMejoras(SistemaEntidades& sim, int cantidad) {
        if (cantidad <= 0) return;
        const bool estabaVacia = (mejorasEnCola == 0);
        mejorasEnCola += cantidad;
        subioNivelEsteFrame = true;
        if (estabaVacia) {
            generarOpcionesMejoraPropias(sim);
        }
        sim.pendienteSeleccionMejora = true;
    }

    void actualizarDisparoNormal(SistemaEntidades& sim, float dt) {
        if (!sim.nave.estaViva()) return;
        temporizadorDisparoNormal -= dt;
        if (temporizadorDisparoNormal > 0.0f) return;

        // Cadencia rapida de baliza afecta al disparo normal (x2 cadencia)
        const float cdActual = (sim.nave.tiempoCadenciaRapida > 0.0f)
                                   ? (sim.nave.cooldownDisparo * 0.5f)
                                   : sim.nave.cooldownDisparo;
        temporizadorDisparoNormal = std::max(0.05f, cdActual);

        const ShipOrientation orient = ShipOrientation::fromYawPitch(sim.nave.yaw, sim.nave.pitch);
        const Vec3 velBase = (orient.forward * velocidadLaserNormal) + (sim.nave.velocidad * 0.35f);
        const float multDano = (sim.nave.tiempoSobrecargaDano > 0.0f) ? 1.5f : 1.0f;
        std::uniform_real_distribution<float> distCrit(0.0f, 1.0f);

        const std::vector<float> offsetsX = offsetsLateralesNormales();
        for (float ox : offsetsX) {
            const float oz = (std::fabs(ox) < 0.01f) ? 0.55f : 0.43f;
            const float oy = (std::fabs(ox) < 0.01f) ? 3.20f : 2.09f;
            const Vec3 origen = orient.localToWorldPoint(sim.nave.posicion, Vec3{ox, oy, oz});

            float danoProy = sim.nave.danoBaseProyectil * multDano;
            if (distCrit(rng_) < sim.nave.probCritico) {
                danoProy *= sim.nave.multiplicadorCritico;
            }

            Proyectil p{};
            p.posicion = origen;
            p.velocidad = velBase;
            p.radio = 0.26f;
            p.dano = danoProy;
            p.tiempoVidaRestante = sim.nave.alcanceBaseProyectil;
            p.esDeJugador = true;
            p.teledirigido = false;
            p.activo = true;
            sim.proyectiles.push_back(p);
        }
        disparoNormalEsteFrame = true;
    }

    void actualizarDisparoTeledirigido(SistemaEntidades& sim, float dt) {
        if (!torretaTeledirigidaActiva || !sim.nave.estaViva()) return;
        temporizadorTeledirigido -= dt;
        if (temporizadorTeledirigido > 0.0f) return;

        // Cadencia siempre <= cadencia del disparo base (cooldown >= cooldownDisparo * 1.25).
        // Tambien se beneficia de la baliza de Cadencia Rapida (x2).
        const float cdBase = std::max(sim.nave.cooldownDisparo * 1.25f, 0.20f);
        const float cdActual = (sim.nave.tiempoCadenciaRapida > 0.0f) ? (cdBase * 0.5f) : cdBase;
        temporizadorTeledirigido = cdActual;

        const ShipOrientation orient = ShipOrientation::fromYawPitch(sim.nave.yaw, sim.nave.pitch);
        const float multSobrecarga = (sim.nave.tiempoSobrecargaDano > 0.0f) ? 1.5f : 1.0f;
        std::uniform_real_distribution<float> distCrit(0.0f, 1.0f);

        const int count = std::clamp(proyectilesTeledirigidosPorRafaga, 1, kMaxProyectilesTeledirigidos);
        for (int i = 0; i < count; ++i) {
            const float offsetLateral =
                (count == 1) ? 0.0f
                             : (static_cast<float>(i) - 0.5f * static_cast<float>(count - 1)) * 1.15f;
            const Vec3 origen = orient.localToWorldPoint(sim.nave.posicion, Vec3{offsetLateral, 1.4f, 1.7f});

            float danoProy = sim.nave.danoBaseProyectil * multDanoTeledirigido * multSobrecarga;
            if (distCrit(rng_) < sim.nave.probCritico) {
                danoProy *= sim.nave.multiplicadorCritico;
            }

            ProyectilTeledirigido m{};
            m.posicion = origen;
            m.velocidad = orient.forward * velocidadTeledirigido;
            m.dano = danoProy;
            m.tiempoVidaRestante = 7.5f;
            adquirirObjetivoInicial(sim, m);
            proyectilesTeledirigidos.push_back(m);
        }
        disparoTeledirigidoEsteFrame = true;
    }

    void adquirirObjetivoInicial(const SistemaEntidades& sim, ProyectilTeledirigido& m) const noexcept {
        const float maxDistSq = rangoDeteccionTeledirigido * rangoDeteccionTeledirigido;
        float mejorDistSq = maxDistSq;
        ObjetivoTeledirigido mejorTipo = ObjetivoTeledirigido::Ninguno;
        Vec3 mejorPos{};

        // Prioridad: Jefe -> Enemigos -> Asteroides dentro del rango de deteccion
        if (jefe.activo) {
            const float dSq = magnitudeSq(jefe.posicion - m.posicion);
            if (dSq <= mejorDistSq) {
                mejorDistSq = dSq;
                mejorTipo = ObjetivoTeledirigido::Jefe;
                mejorPos = jefe.posicion;
            }
        }
        for (const auto& e : sim.enemigos) {
            if (!e.activo) continue;
            const float dSq = magnitudeSq(e.posicion - m.posicion);
            if (dSq <= mejorDistSq) {
                mejorDistSq = dSq;
                mejorTipo = ObjetivoTeledirigido::Enemigo;
                mejorPos = e.posicion;
            }
        }
        if (mejorTipo == ObjetivoTeledirigido::Ninguno) {
            for (const auto& a : sim.asteroides) {
                if (!a.activo) continue;
                const float dSq = magnitudeSq(a.posicion - m.posicion);
                if (dSq <= mejorDistSq) {
                    mejorDistSq = dSq;
                    mejorTipo = ObjetivoTeledirigido::Asteroide;
                    mejorPos = a.posicion;
                }
            }
        }

        if (mejorTipo != ObjetivoTeledirigido::Ninguno) {
            m.tipoObjetivo = mejorTipo;
            m.ultimaPosObjetivo = mejorPos;
            m.objetivoBloqueado = true;
            m.objetivoPerdido = false;
        } else {
            m.objetivoBloqueado = false;
            m.objetivoPerdido = true; // Sin objetivo en rango: vuela recto al infinito
        }
    }

    bool localizarObjetivoFijado(const SistemaEntidades& sim, const ProyectilTeledirigido& m, Vec3& outPos) const noexcept {
        constexpr float kTolSq = 5.5f * 5.5f; // Tolerancia por desplazamiento entre frames
        if (m.tipoObjetivo == ObjetivoTeledirigido::Jefe) {
            if (!jefe.activo) return false;
            outPos = jefe.posicion;
            return true;
        }
        if (m.tipoObjetivo == ObjetivoTeledirigido::Enemigo) {
            float bestSq = kTolSq;
            bool ok = false;
            for (const auto& e : sim.enemigos) {
                if (!e.activo) continue;
                const float dSq = magnitudeSq(e.posicion - m.ultimaPosObjetivo);
                if (dSq < bestSq) {
                    bestSq = dSq;
                    outPos = e.posicion;
                    ok = true;
                }
            }
            return ok;
        }
        if (m.tipoObjetivo == ObjetivoTeledirigido::Asteroide) {
            float bestSq = kTolSq;
            bool ok = false;
            for (const auto& a : sim.asteroides) {
                if (!a.activo) continue;
                const float dSq = magnitudeSq(a.posicion - m.ultimaPosObjetivo);
                if (dSq < bestSq) {
                    bestSq = dSq;
                    outPos = a.posicion;
                    ok = true;
                }
            }
            return ok;
        }
        return false;
    }

    void actualizarProyectilesTeledirigidos(SistemaEntidades& sim, float dt) {
        const AABB arena = sim.limitesArena();

        for (auto& m : proyectilesTeledirigidos) {
            if (!m.activo) continue;

            // Si tiene objetivo bloqueado, lo persigue; si se perdio/murio, sigue recto sin re-fijar
            if (m.objetivoBloqueado && !m.objetivoPerdido) {
                Vec3 posActualObj{};
                if (localizarObjetivoFijado(sim, m, posActualObj)) {
                    m.ultimaPosObjetivo = posActualObj;
                    const Vec3 dirDeseada = normalize(posActualObj - m.posicion);
                    const float rapidez = magnitude(m.velocidad);
                    const Vec3 dirActual = (rapidez > 1e-4f) ? (m.velocidad / rapidez) : dirDeseada;
                    const Vec3 dirNueva = normalize(lerp(dirActual, dirDeseada, std::clamp(dt * 4.2f, 0.0f, 1.0f)));
                    m.velocidad = dirNueva * rapidez;
                } else {
                    m.objetivoBloqueado = false;
                    m.objetivoPerdido = true;
                }
            }

            m.posicion = m.posicion + (m.velocidad * dt);
            m.tiempoVidaRestante -= dt;

            if (m.tiempoVidaRestante <= 0.0f || !checkSphereAABB(m.esferaColision(), arena)) {
                m.activo = false;
                continue;
            }

            // Colision contra Jefe Final
            if (jefe.activo && checkSphereSphere(m.esferaColision(), jefe.esferaColision())) {
                m.activo = false;
                danarJefe(sim, m.dano);
                continue;
            }

            // Colision contra Enemigos
            bool impacto = false;
            for (auto& e : sim.enemigos) {
                if (!e.activo) continue;
                if (checkSphereSphere(m.esferaColision(), e.esferaColision())) {
                    m.activo = false;
                    impacto = true;
                    const float danoEfectivo = std::min(std::max(0.0f, e.vida), m.dano);
                    statsSectorActual.danoTotalInfligido += danoEfectivo;
                    statsPartida.danoTotalInfligido += danoEfectivo;
                    e.vida -= m.dano;
                    if (e.vida <= 0.0f) {
                        const TipoEnemigo tipoE = clasificarEnemigo(e);
                        if (tipoE == TipoEnemigo::Monstruo) {
                            statsSectorActual.monstruosDestruidos += 1;
                            statsPartida.monstruosDestruidos += 1;
                        } else if (tipoE == TipoEnemigo::NaveAlien) {
                            statsSectorActual.navesDestruidas += 1;
                            statsPartida.navesDestruidas += 1;
                        } else {
                            statsSectorActual.aliensDestruidos += 1;
                            statsPartida.aliensDestruidos += 1;
                        }
                        e.activo = false;
                        sim.puntaje += e.puntos;
                        explosiones.push_back(EfectoExplosion{e.posicion, 4.2f, 0.45f});
                        OrbeXP orb{};
                        orb.posicion = e.posicion;
                        orb.velocidad = Vec3{0.0f, 0.0f, 0.4f};
                        orb.valorXP = e.xpOtorgada;
                        sim.orbesXP.push_back(orb);
                    }
                    break;
                }
            }
            if (impacto) continue;

            // Colision contra Asteroides
            for (auto& a : sim.asteroides) {
                if (!a.activo) continue;
                if (checkSphereSphere(m.esferaColision(), a.esferaColision())) {
                    m.activo = false;
                    const float danoEfectivo = std::min(std::max(0.0f, a.vida), m.dano);
                    statsSectorActual.danoTotalInfligido += danoEfectivo;
                    statsPartida.danoTotalInfligido += danoEfectivo;
                    a.vida -= m.dano;
                    if (a.vida <= 0.0f) {
                        statsSectorActual.asteroidesDestruidos += 1;
                        statsPartida.asteroidesDestruidos += 1;
                        destruirAsteroideDesdeTeledirigido(sim, a);
                    }
                    break;
                }
            }
        }

        proyectilesTeledirigidos.erase(
            std::remove_if(proyectilesTeledirigidos.begin(), proyectilesTeledirigidos.end(),
                           [](const ProyectilTeledirigido& m) { return !m.activo; }),
            proyectilesTeledirigidos.end());
    }

    void destruirAsteroideDesdeTeledirigido(SistemaEntidades& sim, Asteroide& a) {
        a.activo = false;
        sim.puntaje += a.puntos;
        explosiones.push_back(EfectoExplosion{a.posicion, 5.5f, 0.45f});

        // Empuje radial sobre asteroides cercanos (GDD 3.4)
        const float radioOnda = a.radio * 6.5f;
        for (auto& otro : sim.asteroides) {
            if (!otro.activo || &otro == &a) continue;
            otro.velocidad = otro.velocidad + computeRadialExplosionImpulse(a.posicion, otro.posicion, radioOnda, 11.0f);
        }

        // Fragmentos visuales sin colision
        std::uniform_real_distribution<float> distDir(-1.0f, 1.0f);
        for (int i = 0; i < 4; ++i) {
            Vec3 d{distDir(rng_), distDir(rng_), distDir(rng_)};
            d = (magnitudeSq(d) < 1e-4f) ? Vec3{1.0f, 0.0f, 0.0f} : normalize(d);
            FragmentoVisualAsteroide f{};
            f.posicion = a.posicion + d * (a.radio * 0.35f);
            f.velocidad = (a.velocidad * 0.4f) + (d * 5.5f);
            f.escala = a.radio * 0.28f;
            f.tiempoVidaRestante = 1.8f;
            sim.fragmentosVisuales.push_back(f);
        }

        OrbeXP orb{};
        orb.posicion = a.posicion;
        orb.velocidad = Vec3{0.0f, 0.0f, 0.4f};
        orb.valorXP = a.xpOtorgada;
        sim.orbesXP.push_back(orb);
    }

    void actualizarSprint(SistemaEntidades& sim, float dt) noexcept {
        sprintActivoEsteFrame = false;
        if (temporizadorCooldownSprint > 0.0f) {
            temporizadorCooldownSprint = std::max(0.0f, temporizadorCooldownSprint - dt);
        }
        if (tiempoSprintRestante <= 0.0f) {
            return;
        }

        const float pasoDt = std::min(dt, tiempoSprintRestante);
        tiempoSprintRestante = std::max(0.0f, tiempoSprintRestante - dt);

        // Desplazamiento adicional sobre el avance normal para recorrer exactamente distanciaSprint
        const float velocidadExtra = std::max(0.0f, (distanciaSprint / duracionSprint) - sim.nave.velocidadMaxima);
        sim.nave.posicion = sim.nave.posicion + (direccionSprint * (velocidadExtra * pasoDt));

        const float lim = std::max(1.0f, sim.limiteArena - sim.nave.radioColision);
        sim.nave.posicion.x = std::clamp(sim.nave.posicion.x, -lim, lim);
        sim.nave.posicion.y = std::clamp(sim.nave.posicion.y, -lim, lim);
        sim.nave.posicion.z = std::clamp(sim.nave.posicion.z, -lim, lim);
        sim.nave.velocidad = direccionSprint * sim.nave.velocidadMaxima;
        sprintActivoEsteFrame = true;
    }

    void actualizarBalizas(SistemaEntidades& sim, float dt) {
        const BoundingSphere esferaNave = sim.nave.esferaColision();
        for (auto& b : balizas) {
            if (!b.activo) continue;
            b.faseFlotacion += dt * 3.0f;
            b.posicion.z += std::sin(b.faseFlotacion) * 0.35f * dt;
            b.tiempoVidaRestante -= dt;
            if (b.tiempoVidaRestante <= 0.0f) {
                b.activo = false;
                continue;
            }
            if (checkSphereSphere(esferaNave, b.esferaColision())) {
                b.activo = false;
                aplicarEfectoBalizaAleatorio(sim);
            }
        }
        balizas.erase(
            std::remove_if(balizas.begin(), balizas.end(),
                           [](const BalizaMejora& b) { return !b.activo; }),
            balizas.end());
    }

    void aplicarEfectoBalizaAleatorio(SistemaEntidades& sim) {
        recogioBalizaEsteFrame = true;
        sim.totalPowerUpsRecogidos += 1;

        // Distribucion: 27% Reparacion, 25% Cadencia x2, 24% Sobrecarga Dano, 17% +100 XP, 7% +200 XP (raro)
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);
        const float r = dist(rng_);
        if (r < 0.27f) {
            sim.nave.vida = std::min(sim.nave.vidaMaxima, sim.nave.vida + 35.0f);
            mostrarAviso("BALIZA: REPARACION +35 HP", 3.5f);
        } else if (r < 0.52f) {
            sim.nave.tiempoCadenciaRapida = 8.0f;
            mostrarAviso("BALIZA: CADENCIA RAPIDA X2 (8S)", 3.5f);
        } else if (r < 0.76f) {
            sim.nave.tiempoSobrecargaDano = 8.0f;
            mostrarAviso("BALIZA: SOBRECARGA DANO X1.5 (8S)", 3.5f);
        } else if (r < 0.93f) {
            otorgarXPConCola(sim, 100.0f);
            mostrarAviso("BALIZA: +100 XP", 3.5f);
        } else {
            otorgarXPConCola(sim, 200.0f);
            mostrarAviso("BALIZA RARA: +200 XP", 4.0f);
        }
    }

    void actualizarAtraccionXP(SistemaEntidades& sim, float dt) const noexcept {
        const float velMinXP = 1.32f;                             // -40% velocidad base
        const float velMaxXP = sim.nave.velocidadMaxima * 0.432f; // ~10.37 u/s (< 24 u/s nave)
        for (auto& orb : sim.orbesXP) {
            if (!orb.activo) continue;
            orb.radio = std::max(orb.radio, 2.2f);
            const Vec3 haciaNave = sim.nave.posicion - orb.posicion;
            const float dist = magnitude(haciaNave);
            if (dist > 1e-4f) {
                const float cercania = 1.0f - std::clamp((dist - 8.0f) / 130.0f, 0.0f, 1.0f);
                const float rapidez = velMinXP + (velMaxXP - velMinXP) * (cercania * cercania);
                const Vec3 dir = haciaNave / dist;
                orb.velocidad = dir * rapidez;
                if (dist >= 8.0f) {
                    orb.posicion = orb.posicion + (orb.velocidad * dt);
                } else if (14.0f > rapidez) {
                    orb.posicion = orb.posicion - (dir * ((14.0f - rapidez) * dt));
                }
            }
        }
    }

    void aplicarSeparacionMonstruos(SistemaEntidades& sim) const noexcept {
        for (auto& e : sim.enemigos) {
            if (!e.activo || clasificarEnemigo(e) != TipoEnemigo::Monstruo) continue;
            const Vec3 diff = e.posicion - sim.nave.posicion;
            const float dist = magnitude(diff);
            const float minDist = sim.nave.radioColision + e.radio + 0.6f;
            if (dist < minDist && dist > 1e-4f) {
                // Empujar al monstruo hacia atras tras impactar para evitar dano consecutivo pegado
                e.posicion = sim.nave.posicion + (diff / dist) * (minDist + 2.8f);
            }
        }
    }

    [[nodiscard]] Vec3 elegirPosicionSpawnSegura(const SistemaEntidades& sim, float margenBorde) {
        const float lim = std::max(10.0f, sim.limiteArena - margenBorde);
        std::uniform_real_distribution<float> distCoord(-lim, lim);

        for (int intento = 0; intento < 24; ++intento) {
            const Vec3 candidato{distCoord(rng_), distCoord(rng_), distCoord(rng_) * 0.55f};
            const float d = magnitude(candidato - sim.nave.posicion);
            if (d >= config.distanciaMinSpawnNave && d <= config.distanciaMaxSpawnNave) {
                return candidato;
            }
        }

        std::uniform_real_distribution<float> distAng(0.0f, 2.0f * kPi);
        const float ang = distAng(rng_);
        Vec3 fallback{
            sim.nave.posicion.x + std::cos(ang) * (config.distanciaMinSpawnNave + 10.0f),
            sim.nave.posicion.y + std::sin(ang) * (config.distanciaMinSpawnNave + 10.0f),
            sim.nave.posicion.z * 0.5f
        };
        fallback.x = std::clamp(fallback.x, -lim, lim);
        fallback.y = std::clamp(fallback.y, -lim, lim);
        fallback.z = std::clamp(fallback.z, -lim * 0.55f, lim * 0.55f);
        return fallback;
    }

    void poblarSectorInicial(SistemaEntidades& sim) {
        const int inicialesAst = (sectorActual == 1) ? 12 : (sectorActual == 2 ? 16 : 18);
        for (int i = 0; i < inicialesAst; ++i) {
            generarAsteroide(sim);
        }
    }

    void generarAsteroide(SistemaEntidades& sim) {
        std::uniform_int_distribution<int> distTam(0, 2);
        std::uniform_real_distribution<float> distVel(-4.5f, 4.5f);

        const int t = distTam(rng_);
        const TamanoAsteroide tam = (t == 0) ? TamanoAsteroide::Grande
                                  : (t == 1) ? TamanoAsteroide::Mediano
                                             : TamanoAsteroide::Pequeno;
        const Vec3 pos = elegirPosicionSpawnSegura(sim, 10.0f);
        const Vec3 vel{distVel(rng_), distVel(rng_), distVel(rng_) * 0.6f};

        Asteroide a = Asteroide::crear(tam, pos, vel);
        const float escVida = factorVidaTiempo();
        a.xpOtorgada = 5.0f * factorXPSector();
        if (tam == TamanoAsteroide::Grande) {
            a.radio = 6.0f;
            a.vida = 25.0f * escVida;
        } else if (tam == TamanoAsteroide::Mediano) {
            a.radio = 4.0f;
            a.vida = 16.0f * escVida;
        } else {
            a.radio = 2.4f;
            a.vida = 9.1f * escVida;
        }
        sim.asteroides.push_back(a);
    }

    void generarEnemigo(SistemaEntidades& sim, TipoEnemigo tipoForzado, bool usarTipoForzado = false) {
        const float escala = factorEscaladoSector();
        const bool navesHabilitadas = tiempoEnSector >= umbralNavesSector();
        const bool monstruoHabilitado = enSegundaMitadSector();

        TipoEnemigo tipo = tipoForzado;
        if (!usarTipoForzado) {
            std::uniform_real_distribution<float> distRoll(0.0f, 1.0f);
            const float roll = distRoll(rng_);

            if (monstruoHabilitado) {
                if (roll < 0.34f) {
                    tipo = TipoEnemigo::Monstruo;
                } else if (roll < 0.67f) {
                    tipo = TipoEnemigo::NaveAlien;
                } else {
                    tipo = TipoEnemigo::Alien;
                }
            } else if (navesHabilitadas) {
                tipo = (roll < 0.50f) ? TipoEnemigo::NaveAlien : TipoEnemigo::Alien;
            } else {
                tipo = TipoEnemigo::Alien;
            }
        }

        Enemigo e{};
        e.posicion = elegirPosicionSpawnSegura(sim, 12.0f);
        e.xpOtorgada = 3.0f * factorXPSector() * factorVidaTiempo();

        const float escVida = factorVidaTiempo();
        const float danoBase = 11.5f * escala; // Dificultad creciente mas exigente (23 base en monstruo)
        if (tipo == TipoEnemigo::Monstruo) {
            e.radio = 2.4f;
            e.vida = 35.75f * escVida;
            e.vidaMaxima = e.vida;
            e.velocidadMovimiento = 16.0f;
            e.distanciaPreferida = 0.5f;
            e.danoContacto = danoBase * 2.0f;
            e.danoProyectil = 0.0f;
            e.cooldownDisparo = 9999.0f;
            e.temporizadorDisparo = 9999.0f;
            e.puntos = 250;
        } else if (tipo == TipoEnemigo::NaveAlien) {
            e.radio = 2.2f;
            e.vida = 27.3f * escVida;
            e.vidaMaxima = e.vida;
            e.velocidadMovimiento = 13.0f;
            e.distanciaPreferida = 24.0f;
            e.danoContacto = danoBase;
            e.danoProyectil = danoBase;
            e.cooldownDisparo = 1.65f;
            e.temporizadorDisparo = 0.85f;
            e.puntos = 200;
        } else {
            e.radio = 2.0f;
            e.vida = 20.8f * escVida;
            e.vidaMaxima = e.vida;
            e.velocidadMovimiento = 11.5f;
            e.distanciaPreferida = 20.0f;
            e.danoContacto = danoBase;
            e.danoProyectil = danoBase;
            e.cooldownDisparo = 1.95f;
            e.temporizadorDisparo = 0.95f;
            e.puntos = 150;
        }

        sim.enemigos.push_back(e);
    }

    void generarBalizaMejora(const SistemaEntidades& sim) {
        BalizaMejora b{};
        b.posicion = elegirPosicionSpawnSegura(sim, 16.0f);
        b.radio = 5.2f;
        b.tiempoVidaRestante = 40.0f;
        balizas.push_back(b);
    }

    void actualizarSpawning(SistemaEntidades& sim, float dt) {
        // Ratio de aparicion incremental a lo largo del sector (1.0x -> 2.10x) + escalado por sector + sobretiempo
        const float progresoSector = std::clamp(
            tiempoEnSector / std::max(1.0f, config.duracionSectorSegundos), 0.0f, 1.5f);
        const float tasaIncremental =
            1.0f + (progresoSector * 1.10f) + (static_cast<float>(sectorActual - 1) * 0.25f);
        const float factorRate =
            tasaIncremental * (1.0f + (tiempoSobretiempo * config.tasaSobretiempoPorSeg));

        const int maxAst = config.maxAsteroidesBase + (sectorActual - 1) * 4 + static_cast<int>(progresoSector * 5.0f);
        const int maxEneBase = (sectorActual == 1) ? 12
                             : (sectorActual == 2) ? 19
                                                   : 25;
        const int maxEne = maxEneBase + static_cast<int>(progresoSector * 5.0f);

        const float cdAstBase = (sectorActual == 1) ? 1.95f
                              : (sectorActual == 2) ? 1.25f
                                                    : 0.95f;
        const float cdEneBase = (sectorActual == 1) ? 2.25f
                              : (sectorActual == 2) ? 1.10f
                                                    : 0.85f;

        temporizadorSpawnAsteroide_ -= dt * factorRate;
        if (temporizadorSpawnAsteroide_ <= 0.0f) {
            if (static_cast<int>(sim.asteroides.size()) < maxAst) {
                generarAsteroide(sim);
            }
            temporizadorSpawnAsteroide_ = cdAstBase;
        }

        if (tiempoEnSector >= umbralAliensSector()) {
            if (faseOleadaAnunciada_ < 1) {
                faseOleadaAnunciada_ = 1;
                temporizadorSpawnEnemigo_ = 0.0f;
                const int oleadaInicial = (sectorActual >= 2) ? 4 : 2;
                for (int i = 0; i < oleadaInicial && static_cast<int>(sim.enemigos.size()) < maxEne; ++i) {
                    generarEnemigo(sim, TipoEnemigo::Alien, true);
                }
                mostrarAviso("ALERTA: ALIENS DETECTADOS", 3.0f);
            }
            if (tiempoEnSector >= umbralNavesSector() && faseOleadaAnunciada_ < 2) {
                faseOleadaAnunciada_ = 2;
                const int oleadaNaves = (sectorActual >= 2) ? 3 : 2;
                for (int i = 0; i < oleadaNaves && static_cast<int>(sim.enemigos.size()) < maxEne; ++i) {
                    generarEnemigo(sim, TipoEnemigo::NaveAlien, true);
                }
                mostrarAviso("ALERTA: NAVES ALIEN EN EL SECTOR", 3.0f);
            }
            if (enSegundaMitadSector() && faseOleadaAnunciada_ < 3) {
                faseOleadaAnunciada_ = 3;
                const int oleadaMonstruos = (sectorActual >= 2) ? 3 : 2;
                for (int i = 0; i < oleadaMonstruos && static_cast<int>(sim.enemigos.size()) < maxEne; ++i) {
                    generarEnemigo(sim, TipoEnemigo::Monstruo, true);
                }
                mostrarAviso("PELIGRO: MONSTRUOS CUERPO A CUERPO", 3.5f);
            }

            temporizadorSpawnEnemigo_ -= dt * factorRate;
            if (temporizadorSpawnEnemigo_ <= 0.0f) {
                if (static_cast<int>(sim.enemigos.size()) < maxEne) {
                    generarEnemigo(sim, TipoEnemigo::Alien, false);
                    // En segunda mitad de cualquier sector, probabilidad creciente de aparicion en pareja
                    if (enSegundaMitadSector() &&
                        static_cast<int>(sim.enemigos.size()) < maxEne)
                    {
                        std::uniform_real_distribution<float> distDoble(0.0f, 1.0f);
                        const float probDoble = (sectorActual >= 3) ? 0.55f
                                              : (sectorActual == 2) ? 0.40f
                                                                    : 0.22f;
                        if (distDoble(rng_) < probDoble) {
                            generarEnemigo(sim, TipoEnemigo::Alien, false);
                        }
                    }
                }
                temporizadorSpawnEnemigo_ = cdEneBase;
            }
        }

        temporizadorSpawnBaliza_ -= dt;
        if (temporizadorSpawnBaliza_ <= 0.0f) {
            if (balizas.size() < 3) {
                generarBalizaMejora(sim);
            }
            temporizadorSpawnBaliza_ = 18.0f;
        }
    }

    void activarAgujeroGusano(const SistemaEntidades& sim) {
        agujero.activo = true;
        agujero.bloqueadoPorJefe = false;
        agujero.posicion = elegirPosicionSpawnSegura(sim, 22.0f);
        if (sectorActual < config.totalSectores) {
            mostrarAviso("AGUJERO DE GUSANO ABIERTO - CRUZA PARA AVANZAR", 5.0f);
        } else {
            mostrarAviso("AGUJERO FINAL ABIERTO - ACERCATE PARA ESCAPAR", 5.0f);
        }
    }

    void avanzarSiguienteSector(SistemaEntidades& sim) {
        sectorActual += 1;
        tiempoEnSector = 0.0f;
        tiempoSobretiempo = 0.0f;
        faseOleadaAnunciada_ = 0;
        agujero = AgujeroGusano{};
        explosiones.clear();
        balizas.clear();
        proyectilesTeledirigidos.clear();

        sim.asteroides.clear();
        sim.enemigos.clear();
        sim.proyectiles.clear();
        sim.fragmentosVisuales.clear();
        sim.orbesXP.clear();
        sim.powerUps.clear();
        sim.nave.posicion = Vec3{0.0f, 0.0f, 0.0f};

        poblarSectorInicial(sim);
        if (sectorActual == 2) {
            mostrarAviso("SECTOR 2 - ENEMIGOS MAS FUERTES", 4.0f);
        } else {
            mostrarAviso("SECTOR 3 - SOBREVIVE HASTA EL JEFE FINAL", 4.0f);
        }
    }

    void invocarJefeFinal(SistemaEntidades& sim) {
        jefe = JefeFinal{};
        jefe.activo = true;
        jefe.invocado = true;
        jefe.derrotado = false;
        jefe.posicion = elegirPosicionSpawnSegura(sim, 24.0f);
        agujero.bloqueadoPorJefe = true;
        mostrarAviso("JEFE FINAL DETECTADO - DERROTALO PARA ESCAPAR", 5.0f);
    }

    void danarJefe(SistemaEntidades& sim, float cantidad) {
        if (!jefe.activo || cantidad <= 0.0f) return;
        const float danoEfectivo = std::min(std::max(0.0f, jefe.vida), cantidad);
        statsSectorActual.danoTotalInfligido += danoEfectivo;
        statsPartida.danoTotalInfligido += danoEfectivo;
        jefe.vida -= cantidad;
        if (jefe.vida <= 0.0f) {
            jefe.vida = 0.0f;
            jefe.activo = false;
            jefe.derrotado = true;
            agujero.bloqueadoPorJefe = false;
            sim.puntaje += 5000;
            explosiones.push_back(EfectoExplosion{jefe.posicion, 12.0f, 0.85f});
            mostrarAviso("JEFE DERROTADO - CRUZA EL AGUJERO DE GUSANO", 6.0f);
        }
    }

    void actualizarJefe(SistemaEntidades& sim, float dt) {
        if (jefe.cooldownContacto > 0.0f) {
            jefe.cooldownContacto = std::max(0.0f, jefe.cooldownContacto - dt);
        }

        const Vec3 haciaNave = sim.nave.posicion - jefe.posicion;
        const float dist = magnitude(haciaNave);
        const Vec3 dir = (dist > 1e-4f) ? (haciaNave / dist) : Vec3{0.0f, 1.0f, 0.0f};

        if (jefe.duracionEmbestidaRestante > 0.0f) {
            jefe.duracionEmbestidaRestante -= dt;
            jefe.velocidad = jefe.direccionEmbestida * jefe.velocidadEmbestida;
        } else {
            jefe.temporizadorEmbestida -= dt;
            if (jefe.temporizadorEmbestida <= 0.0f && dist < 85.0f) {
                jefe.direccionEmbestida = dir;
                jefe.duracionEmbestidaRestante = 1.15f;
                jefe.temporizadorEmbestida = jefe.cooldownEmbestida;
                mostrarAviso("ALERTA: EMBESTIDA DEL JEFE", 1.8f);
            } else {
                const float factor = (dist > 28.0f) ? 1.0f : 0.35f;
                jefe.velocidad = dir * (jefe.velocidadBase * factor);
            }
        }

        jefe.posicion = jefe.posicion + (jefe.velocidad * dt);
        const float lim = sim.limiteArena - jefe.radio;
        jefe.posicion.x = std::clamp(jefe.posicion.x, -lim, lim);
        jefe.posicion.y = std::clamp(jefe.posicion.y, -lim, lim);
        jefe.posicion.z = std::clamp(jefe.posicion.z, -lim, lim);

        jefe.temporizadorDisparo -= dt;
        if (jefe.temporizadorDisparo <= 0.0f && dist <= 95.0f) {
            Proyectil p{};
            p.posicion = jefe.posicion + dir * (jefe.radio + 0.8f);
            p.velocidad = dir * 32.0f;
            p.radio = 0.65f;
            p.dano = jefe.danoProyectil;
            p.tiempoVidaRestante = 3.2f;
            p.esDeJugador = false;
            p.activo = true;
            sim.proyectiles.push_back(p);
            jefe.temporizadorDisparo = jefe.cooldownDisparo;
        }

        const BoundingSphere esferaJefe = jefe.esferaColision();
        for (auto& p : sim.proyectiles) {
            if (!p.activo || !p.esDeJugador) continue;
            if (checkSphereSphere(p.esferaColision(), esferaJefe)) {
                p.activo = false;
                danarJefe(sim, p.dano);
                if (!jefe.activo) return;
            }
        }

        if (jefe.cooldownContacto <= 0.0f && checkSphereSphere(sim.nave.esferaColision(), esferaJefe)) {
            sim.nave.recibirDano(jefe.danoEmbestida);
            const Vec3 pushOut = computeSpherePushOut(sim.nave.esferaColision(), esferaJefe);
            sim.nave.posicion = sim.nave.posicion + pushOut;
            sim.nave.velocidad = dir * -16.0f;
            jefe.cooldownContacto = 0.9f;
        }
    }
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 19:50:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-14 00:41:00 -05:00
// Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-14 01:47:00 -05:00
