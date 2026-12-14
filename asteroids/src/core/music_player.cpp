#include "core/music_player.hpp"

#include <algorithm>
#include <array>
#include <iostream>

#include <raylib.h>

namespace ast {

EntradaExtra leerEntradaExtra() noexcept {
    EntradaExtra e{};
    if (!IsWindowReady()) {
        return e;
    }
    e.clicIzquierdoPulsado = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    e.enterPulsado = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    e.shiftPulsado = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT);
    return e;
}

struct ReproductorOST::Implementacion {
    enum Canal : int {
        CanalMenu = 0,
        CanalSectorLoop = 1,
        CanalSectorOutro = 2,
        CanalBossLoop = 3,
        CanalBossOutro = 4,
        TotalCanales = 5,
    };

    std::array<Music, TotalCanales> pistas{};
    std::array<bool, TotalCanales> cargada{};
    std::array<float, TotalCanales> volumenCanal{};
    std::array<float, TotalCanales> volumenObjetivo{};

    float velocidadFade = 1.25f;
    float volumenBase = 0.62f;
    float factorAtenuacion = 1.0f;

    PistaOST pistaLogica = PistaOST::Ninguna;
    bool enOutroSector = false;
    bool reiniciarSectorTrasOutro = false;
    bool enOutroBoss = false;

    ~Implementacion() {
        liberar();
    }

    void liberar() noexcept {
        for (int i = 0; i < TotalCanales; ++i) {
            if (cargada[i]) {
                StopMusicStream(pistas[i]);
                UnloadMusicStream(pistas[i]);
                cargada[i] = false;
                volumenCanal[i] = 0.0f;
                volumenObjetivo[i] = 0.0f;
            }
        }
    }

    bool cargarCanal(int canal, const std::string& ruta, bool looping) {
        if (ruta.empty() || !IsAudioDeviceReady()) {
            return false;
        }
        Music m = LoadMusicStream(ruta.c_str());
        if (m.frameCount == 0) {
            std::cerr << "[core/ost] No se pudo cargar pista OST: " << ruta << "\n";
            return false;
        }
        m.looping = looping;
        pistas[canal] = m;
        cargada[canal] = true;
        volumenCanal[canal] = 0.0f;
        volumenObjetivo[canal] = 0.0f;
        return true;
    }

    void iniciarCanal(int canal, float posicionSegundos, float objetivo) noexcept {
        if (!cargada[canal]) {
            return;
        }
        StopMusicStream(pistas[canal]);
        PlayMusicStream(pistas[canal]);
        if (posicionSegundos > 0.0f) {
            SeekMusicStream(pistas[canal], posicionSegundos);
        }
        volumenCanal[canal] = 0.0f;
        volumenObjetivo[canal] = objetivo;
        SetMusicVolume(pistas[canal], 0.0f);
    }

    void apagarTodosLosObjetivos() noexcept {
        for (int i = 0; i < TotalCanales; ++i) {
            volumenObjetivo[i] = 0.0f;
        }
    }
};

ReproductorOST::ReproductorOST()
    : impl_(std::make_unique<Implementacion>()) {}

ReproductorOST::~ReproductorOST() = default;

bool ReproductorOST::cargar(
    const std::string& rutaMenu,
    const std::string& rutaSectorCero,
    const std::string& rutaBossFight)
{
    impl_->liberar();
    if (!IsAudioDeviceReady()) {
        return false;
    }

    const bool okMenu      = impl_->cargarCanal(Implementacion::CanalMenu, rutaMenu, true);
    const bool okLoop      = impl_->cargarCanal(Implementacion::CanalSectorLoop, rutaSectorCero, true);
    const bool okOutro     = impl_->cargarCanal(Implementacion::CanalSectorOutro, rutaSectorCero, false);
    const bool okBossLoop  = impl_->cargarCanal(Implementacion::CanalBossLoop, rutaBossFight, true);
    const bool okBossOutro = impl_->cargarCanal(Implementacion::CanalBossOutro, rutaBossFight, false);
    return okMenu || okLoop || okOutro || okBossLoop || okBossOutro;
}

void ReproductorOST::cambiarA(PistaOST pista, float duracionCrossfade, float posicionInicial) noexcept {
    if (!IsAudioDeviceReady()) {
        return;
    }
    if (impl_->pistaLogica == pista && !impl_->enOutroSector && !impl_->enOutroBoss &&
        pista != PistaOST::Ninguna && posicionInicial <= 0.0f)
    {
        return;
    }

    impl_->velocidadFade = (duracionCrossfade > 0.05f) ? (1.0f / duracionCrossfade) : 20.0f;
    impl_->apagarTodosLosObjetivos();
    impl_->enOutroSector = false;
    impl_->reiniciarSectorTrasOutro = false;
    impl_->enOutroBoss = false;
    impl_->pistaLogica = pista;

    switch (pista) {
        case PistaOST::Menu:
            impl_->iniciarCanal(Implementacion::CanalMenu, posicionInicial, 1.0f);
            break;
        case PistaOST::SectorCero:
            impl_->iniciarCanal(Implementacion::CanalSectorLoop, posicionInicial, 1.0f);
            break;
        case PistaOST::BossFight:
            impl_->iniciarCanal(Implementacion::CanalBossLoop, posicionInicial, 1.0f);
            break;
        case PistaOST::Ninguna:
            break;
    }
}

void ReproductorOST::activarOutroSectorCero(bool reiniciarTrasOutro, float duracionTransicion) noexcept {
    if (!IsAudioDeviceReady() || !impl_->cargada[Implementacion::CanalSectorOutro]) {
        return;
    }

    impl_->velocidadFade = (duracionTransicion > 0.05f) ? (1.0f / duracionTransicion) : 20.0f;
    impl_->apagarTodosLosObjetivos();
    impl_->enOutroSector = true;
    impl_->reiniciarSectorTrasOutro = reiniciarTrasOutro;
    impl_->enOutroBoss = false;
    impl_->pistaLogica = PistaOST::SectorCero;

    // Crossfade suave desde la posicion actual hacia el punto 2:28 (148.0 s) hasta el final
    impl_->iniciarCanal(Implementacion::CanalSectorOutro, kFinLoopSectorCero, 1.0f);
}

void ReproductorOST::activarOutroBossYContinuarSectorCero(float duracionTransicion) noexcept {
    if (!IsAudioDeviceReady() || !impl_->cargada[Implementacion::CanalBossOutro]) {
        cambiarA(PistaOST::SectorCero, duracionTransicion, kInicioLoopSectorCero);
        return;
    }

    impl_->velocidadFade = (duracionTransicion > 0.05f) ? (1.0f / duracionTransicion) : 20.0f;
    impl_->apagarTodosLosObjetivos();
    impl_->enOutroSector = false;
    impl_->reiniciarSectorTrasOutro = false;
    impl_->enOutroBoss = true;
    impl_->pistaLogica = PistaOST::BossFight;

    // Crossfade suave hacia el cierre final del OST del jefe (2:44 -> 2:54)
    impl_->iniciarCanal(Implementacion::CanalBossOutro, kInicioOutroBoss, 1.0f);
}

void ReproductorOST::detenerSuave(float duracionFadeOut) noexcept {
    impl_->velocidadFade = (duracionFadeOut > 0.05f) ? (1.0f / duracionFadeOut) : 20.0f;
    impl_->apagarTodosLosObjetivos();
    impl_->enOutroSector = false;
    impl_->reiniciarSectorTrasOutro = false;
    impl_->enOutroBoss = false;
    impl_->pistaLogica = PistaOST::Ninguna;
}

void ReproductorOST::establecerVolumenBase(float volumen) noexcept {
    impl_->volumenBase = std::clamp(volumen, 0.0f, 1.0f);
}

void ReproductorOST::actualizar(float dt, bool atenuado) noexcept {
    if (!IsAudioDeviceReady() || dt <= 0.0f) {
        return;
    }

    const float objetivoAten = atenuado ? 0.35f : 1.0f;
    impl_->factorAtenuacion += (objetivoAten - impl_->factorAtenuacion) * std::clamp(dt * 6.0f, 0.0f, 1.0f);

    // 1. Loop personalizado de Sector Cero: al llegar a 2:28 (148 s), regresar a 0:13 (13 s)
    if (impl_->cargada[Implementacion::CanalSectorLoop] &&
        IsMusicStreamPlaying(impl_->pistas[Implementacion::CanalSectorLoop]) &&
        !impl_->enOutroSector &&
        impl_->volumenObjetivo[Implementacion::CanalSectorLoop] > 0.0f)
    {
        const float played = GetMusicTimePlayed(impl_->pistas[Implementacion::CanalSectorLoop]);
        if (played >= kFinLoopSectorCero) {
            SeekMusicStream(impl_->pistas[Implementacion::CanalSectorLoop], kInicioLoopSectorCero);
        }
    }

    // 1b. Loop de BossFight: antes del cierre final (2:44), ciclar limpio sin reproducir el outro
    if (impl_->cargada[Implementacion::CanalBossLoop] &&
        IsMusicStreamPlaying(impl_->pistas[Implementacion::CanalBossLoop]) &&
        !impl_->enOutroBoss &&
        impl_->volumenObjetivo[Implementacion::CanalBossLoop] > 0.0f)
    {
        const float played = GetMusicTimePlayed(impl_->pistas[Implementacion::CanalBossLoop]);
        if (played >= kInicioOutroBoss) {
            SeekMusicStream(impl_->pistas[Implementacion::CanalBossLoop], 0.0f);
        }
    }

    // 2. Actualizar volumenes con crossfade y refrescar streams activos
    for (int i = 0; i < Implementacion::TotalCanales; ++i) {
        if (!impl_->cargada[i]) {
            continue;
        }
        const float target = impl_->volumenObjetivo[i];
        float& current = impl_->volumenCanal[i];
        const float paso = impl_->velocidadFade * dt;

        if (current < target) {
            current = std::min(target, current + paso);
        } else if (current > target) {
            current = std::max(target, current - paso);
        }

        if (IsMusicStreamPlaying(impl_->pistas[i])) {
            SetMusicVolume(impl_->pistas[i], current * impl_->volumenBase * impl_->factorAtenuacion);
            UpdateMusicStream(impl_->pistas[i]);

            if (target <= 0.0f && current <= 0.001f) {
                StopMusicStream(impl_->pistas[i]);
            }
        }
    }

    // 3. Al finalizar el outro de Sector Cero (2:28 -> final)
    if (impl_->enOutroSector && impl_->cargada[Implementacion::CanalSectorOutro]) {
        const Music& outro = impl_->pistas[Implementacion::CanalSectorOutro];
        const float dur = GetMusicTimeLength(outro);
        const float pos = GetMusicTimePlayed(outro);
        const bool termino = !IsMusicStreamPlaying(outro) || (dur > 0.0f && pos >= dur - 0.08f);
        if (termino) {
            StopMusicStream(impl_->pistas[Implementacion::CanalSectorOutro]);
            impl_->volumenCanal[Implementacion::CanalSectorOutro] = 0.0f;
            impl_->volumenObjetivo[Implementacion::CanalSectorOutro] = 0.0f;
            impl_->enOutroSector = false;

            if (impl_->reiniciarSectorTrasOutro) {
                impl_->reiniciarSectorTrasOutro = false;
                impl_->velocidadFade = 1.5f;
                impl_->iniciarCanal(Implementacion::CanalSectorLoop, 0.0f, 1.0f);
            } else {
                impl_->pistaLogica = PistaOST::Ninguna;
            }
        }
    }

    // 4. Al finalizar el outro del Boss (2:44 -> 2:54), iniciar Sector Cero con transicion en 0:13
    if (impl_->enOutroBoss && impl_->cargada[Implementacion::CanalBossOutro]) {
        const Music& outro = impl_->pistas[Implementacion::CanalBossOutro];
        const float dur = GetMusicTimeLength(outro);
        const float pos = GetMusicTimePlayed(outro);
        const bool termino = !IsMusicStreamPlaying(outro) ||
                             pos >= kFinEfectivoBoss ||
                             (dur > 0.0f && pos >= dur - 0.08f);
        if (termino) {
            StopMusicStream(impl_->pistas[Implementacion::CanalBossOutro]);
            impl_->volumenCanal[Implementacion::CanalBossOutro] = 0.0f;
            impl_->volumenObjetivo[Implementacion::CanalBossOutro] = 0.0f;
            impl_->enOutroBoss = false;

            impl_->pistaLogica = PistaOST::SectorCero;
            impl_->velocidadFade = 1.1f; // Fade-in suave (~0.9 s) desde 0:13
            impl_->iniciarCanal(Implementacion::CanalSectorLoop, kInicioLoopSectorCero, 1.0f);
        }
    }
}

PistaOST ReproductorOST::pistaActual() const noexcept {
    return impl_->pistaLogica;
}

bool ReproductorOST::enOutroSectorCero() const noexcept {
    return impl_->enOutroSector;
}

bool ReproductorOST::enOutroBoss() const noexcept {
    return impl_->enOutroBoss;
}

float ReproductorOST::tiempoSectorCero() const noexcept {
    if (!impl_->cargada[Implementacion::CanalSectorLoop]) {
        return 0.0f;
    }
    return GetMusicTimePlayed(impl_->pistas[Implementacion::CanalSectorLoop]);
}

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 23:28:00 -05:00
