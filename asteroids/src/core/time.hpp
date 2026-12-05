#pragma once

namespace ast {

// Informacion temporal de cada fotograma.
struct EstadoTiempo {
    float deltaSegundos = 0.0f;  // Tiempo transcurrido limitado (segundos).
    float deltaCrudo = 0.0f;     // Tiempo real reportado sin limite (segundos).
    double tiempoAcumulado = 0.0; // Tiempo acumulado desde el inicio (segundos).
    int fps = 0;                 // Fotogramas por segundo actuales.
};

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
