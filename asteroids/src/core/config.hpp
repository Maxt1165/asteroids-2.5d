#pragma once

namespace ast {

// Configuracion centralizada de ventana, framebuffer y bucle principal.
// Modificar estos valores aqui ajusta todo el arranque del motor.
struct ConfiguracionMotor {
    int anchoVentana = 1280;
    int altoVentana = 720;
    int anchoFramebuffer = 640;
    int altoFramebuffer = 360;
    int fpsObjetivo = 60;
    float deltaMaximo = 0.05f;
    bool redimensionable = true;
    const char* titulo = "Asteroids 2.5D";
};

}  // namespace ast

// Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:49:00 -05:00
