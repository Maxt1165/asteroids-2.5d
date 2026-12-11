#include "core/audio.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <vector>

#include <raylib.h>

namespace ast {

struct SistemaAudio::Implementacion {
    bool listo = false;
    bool propietarioDispositivo = false;
    std::vector<Sound> sonidos;

    Implementacion() {
        if (!IsAudioDeviceReady()) {
            InitAudioDevice();
            propietarioDispositivo = IsAudioDeviceReady();
        }
        listo = IsAudioDeviceReady();
    }

    ~Implementacion() {
        for (Sound& sonido : sonidos) {
            if (sonido.frameCount > 0) {
                UnloadSound(sonido);
            }
        }
        sonidos.clear();

        if (propietarioDispositivo && IsAudioDeviceReady()) {
            CloseAudioDevice();
        }
        propietarioDispositivo = false;
        listo = false;
    }
};

SistemaAudio::SistemaAudio()
    : impl_(std::make_unique<Implementacion>()) {}

SistemaAudio::~SistemaAudio() = default;

bool SistemaAudio::estaListo() const noexcept {
    return impl_->listo;
}

int SistemaAudio::cargarSonido(const std::string& ruta) {
    if (!impl_->listo || ruta.empty()) {
        return -1;
    }

    Sound sonido = LoadSound(ruta.c_str());
    if (sonido.frameCount == 0) {
        std::cerr << "[core] No se pudo cargar el sonido: " << ruta << "\n";
        return -1;
    }

    impl_->sonidos.push_back(sonido);
    return static_cast<int>(impl_->sonidos.size() - 1);
}

void SistemaAudio::reproducir(int idSonido, float volumen) noexcept {
    if (!impl_->listo || idSonido < 0) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(idSonido);
    if (idx >= impl_->sonidos.size()) {
        return;
    }

    SetSoundVolume(impl_->sonidos[idx], std::clamp(volumen, 0.0f, 1.0f));
    PlaySound(impl_->sonidos[idx]);
}

void SistemaAudio::establecerVolumenMaestro(float volumen) noexcept {
    if (!impl_->listo) {
        return;
    }
    SetMasterVolume(std::clamp(volumen, 0.0f, 1.0f));
}

int SistemaAudio::cantidadSonidos() const noexcept {
    return static_cast<int>(impl_->sonidos.size());
}

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:39:01 -05:00
