#pragma once

#include <memory>
#include <string>

namespace ast {

// Entradas adicionales aisladas de Raylib dentro de src/core/
// (clic izquierdo, Enter y Shift para sprint) sin modificar core/input.hpp.
struct EntradaExtra {
    bool clicIzquierdoPulsado{false};
    bool enterPulsado{false};
    bool shiftPulsado{false};
};

[[nodiscard]] EntradaExtra leerEntradaExtra() noexcept;

enum class PistaOST {
    Ninguna,
    Menu,
    SectorCero,
    BossFight,
};

// Reproductor de musica en streaming (OST) aislado de Raylib mediante PIMPL y RAII.
// - Sector Cero: al llegar a 2:28 vuelve a 0:13; al cruzar agujero hace crossfade a 2:28 hasta el final.
// - BossFight: al morir el jefe hace crossfade al cierre en 2:44 hasta el final y luego inicia
//   Sector Cero con transicion suave en 0:13.
class ReproductorOST {
public:
    static constexpr float kInicioLoopSectorCero = 13.0f;  // 0:13
    static constexpr float kFinLoopSectorCero    = 148.0f; // 2:28
    static constexpr float kInicioOutroBoss      = 164.0f; // 2:44 (cierre final del OST del jefe)
    static constexpr float kFinEfectivoBoss      = 174.0f; // 2:54 (inicio de silencio final)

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

    void cambiarA(PistaOST pista, float duracionCrossfade = 0.8f, float posicionInicial = 0.0f) noexcept;

    // Transiciona suavemente Sector Cero a 2:28 (148s) y deja reproducir hasta el final.
    // Si reiniciarTrasOutro es true, vuelve a reproducir Sector Cero al concluir el outro.
    void activarOutroSectorCero(bool reiniciarTrasOutro, float duracionTransicion = 0.85f) noexcept;

    // Transiciona suavemente el OST del jefe a su cierre final (2:44) y, al terminar,
    // inicia Sector Cero con transicion suave en 0:13.
    void activarOutroBossYContinuarSectorCero(float duracionTransicion = 0.85f) noexcept;

    void detenerSuave(float duracionFadeOut = 0.8f) noexcept;
    void establecerVolumenBase(float volumen) noexcept;

    // Debe llamarse una vez por fotograma.
    void actualizar(float dt, bool atenuado = false) noexcept;

    [[nodiscard]] PistaOST pistaActual() const noexcept;
    [[nodiscard]] bool enOutroSectorCero() const noexcept;
    [[nodiscard]] bool enOutroBoss() const noexcept;
    [[nodiscard]] float tiempoSectorCero() const noexcept;

private:
    struct Implementacion;
    std::unique_ptr<Implementacion> impl_;
};

}  // namespace ast

// Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 23:28:00 -05:00
