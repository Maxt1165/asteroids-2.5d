#pragma once

#include <memory>
#include <string>

namespace ast {

enum class PistaOST {
    Ninguna,
    Menu,
    SectorCero,
    BossFight,
};

// Reproductor de musica en streaming (OST) aislado de Raylib mediante PIMPL y RAII.
// Implementa el loop personalizado de Sector Cero (al llegar a 2:28 vuelve a 0:13)
// y la transicion suave (crossfade) hacia el final en 2:28 al cruzar el agujero de gusano.
class ReproductorOST {
public:
    static constexpr float kInicioLoopSectorCero = 13.0f;  // 0:13
    static constexpr float kFinLoopSectorCero    = 148.0f; // 2:28

    ReproductorOST();
    ~ReproductorOST();

    ReproductorOST(const ReproductorOST&) = delete;
    ReproductorOST& operator=(const ReproductorOST&) = delete;
    ReproductorOST(ReproductorOST&&) = delete;
    ReproductorOST& operator=(ReproductorOST&&) = delete;

    // Carga las 3 pistas OST (.wav/.ogg/.mp3). Requiere dispositivo de audio inicializado.
    bool cargar(
        const std::string& rutaMenu,
        const std::string& rutaSectorCero,
        const std::string& rutaBossFight);

    void cambiarA(PistaOST pista, float duracionCrossfade = 0.8f) noexcept;

    // Transiciona suavemente Sector Cero a 2:28 (148s) y deja reproducir hasta el final.
    // Si reiniciarTrasOutro es true, vuelve a reproducir Sector Cero desde 0:00 al concluir el outro.
    void activarOutroSectorCero(bool reiniciarTrasOutro, float duracionTransicion = 0.85f) noexcept;

    void detenerSuave(float duracionFadeOut = 0.8f) noexcept;
    void establecerVolumenBase(float volumen) noexcept;

    // Debe llamarse una vez por fotograma.
    void actualizar(float dt, bool atenuado = false) noexcept;

    [[nodiscard]] PistaOST pistaActual() const noexcept;
    [[nodiscard]] bool enOutroSectorCero() const noexcept;
    [[nodiscard]] float tiempoSectorCero() const noexcept;

private:
    struct Implementacion;
    std::unique_ptr<Implementacion> impl_;
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 19:29:00 -05:00
