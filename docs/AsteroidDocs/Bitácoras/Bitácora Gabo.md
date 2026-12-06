# Bitácora Técnica — Gabo (Módulo `systems/`)

## 1. Primer Entregable: Billboarding Esférico y Colisión Esfera-Esfera

### ¿Qué se ve y hace en pantalla?
* **Orbes *pixel art* orientados a cámara:** Se muestran tres orbes generados proceduralmente que siempre miran de frente al jugador sin importar desde qué ángulo se rote la cámara (*billboarding* esférico).
* **Ordenamiento por profundidad y transparencia:** El orbe cian central está más cerca de la cámara que el orbe morado del fondo, tapándolo limpiamente mediante el *Z-Buffer* mientras las esquinas transparentes dejan ver el fondo oscuro sin recuadros.
* **Colisión en tiempo real:** Un tercer orbe oscila horizontalmente de lado a lado; al entrar en contacto con el orbe central, ambos cambian de color (a rojo y amarillo) para confirmar la detección de impacto esfera-esfera.
* **Exploración libre:** Con las teclas `WASD` la cámara se desplaza por el espacio (acercándose, alejándose o moviéndose lateralmente) y manteniendo clic derecho con el ratón se puede rotar la vista para comprobar que los *sprites* conservan su orientación.

### Archivos implementados
* `asteroids/src/systems/collision.hpp`: Estructura `EsferaColision` y detección de intersección esfera-esfera mediante distancia al cuadrado (`distanciaSq <= sumaRadios * sumaRadios`).
* `asteroids/src/systems/billboard.hpp`: Estructura `Sprite2D`, generador procedural de orbes *pixel art* y función `dibujarBillboardEsferico(...)` proyectada en espacio de vista (`Mat4::lookAt`) con *alpha testing* y escritura/lectura en el *Z-Buffer* de `ast::Framebuffer`.
* `asteroids/src/systems/prueba_billboard.cpp`: Escena interactiva de validación registrada en `asteroids/CMakeLists.txt` con aserciones unitarias al inicio y simulación visual en tiempo real.

### Ajustes y verificaciones realizadas
* **Control horizontal (`A`/`D`):** Se ajustó el signo del desplazamiento lateral (`-entrada.mover.x`) en `prueba_billboard.cpp` para alinear el movimiento con la proyección en pantalla.

### Evidencia de ejecución
![Prototipo de Billboarding Esférico y Colisión Esfera-Esfera](../assets/PrototipoBillboard.png)

<!-- Responsable: Gabo | Agente: Gemini | Modelo: Gemini | Fecha: 2026-12-06 03:00:00 -05:00 -->