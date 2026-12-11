#pragma once

#include <memory>
#include <string>

namespace ast {

// Subsistema de audio basico aislado de Raylib mediante PIMPL y RAII.
// Inicializa el dispositivo de audio al crearse y libera todos los sonidos al destruirse.
class SistemaAudio {
public:
    SistemaAudio();
    ~SistemaAudio();

    SistemaAudio(const SistemaAudio&) = delete;
    SistemaAudio& operator=(const SistemaAudio&) = delete;
    SistemaAudio(SistemaAudio&&) = delete;
    SistemaAudio& operator=(SistemaAudio&&) = delete;

    [[nodiscard]] bool estaListo() const noexcept;

    // Carga un sonido (.wav, .ogg, .mp3) y devuelve su id (>= 0) o -1 si falla.
    [[nodiscard]] int cargarSonido(const std::string& ruta);

    void reproducir(int idSonido, float volumen = 1.0f) noexcept;
    void establecerVolumenMaestro(float volumen) noexcept;

    [[nodiscard]] int cantidadSonidos() const noexcept;

private:
    struct Implementacion;
    std::unique_ptr<Implementacion> impl_;
};

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:39:01 -05:00
