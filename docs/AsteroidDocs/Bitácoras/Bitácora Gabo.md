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


## Hito 2 — Módulo `systems/`: Física de Nave, Doble Torreta y Power-Ups
- **Fecha:** 2026-12-06
- **Responsable:** Gabriel Rivas (Gabo)
- **Rama / Commit:** `feature/gabo-prototipo-billboard` (`792eb77`)
- **Archivos agregados/modificados:**
  - `asteroids/src/systems/entities.hpp`
  - `asteroids/src/systems/prueba_entities.cpp`
  - `asteroids/CMakeLists.txt` (nuevo target `prueba_entities`)

### Implementación realizada
1. **Física de la Nave (`NaveJugador`):** Empuje 3D sincronizado con la orientación de cabina (`yaw`, `pitch`), velocidad máxima y desaceleración exponencial suave (*inercia residual*) al soltar propulsores.
2. **Doble Torreta Superior:** Disparo alternado desde las dos torretas superiores (`offsetTorretaIzq` / `offsetTorretaDer`) con soporte para modo simultáneo.
3. **Ciclo de Entidades y Colisiones:** Integración de `ast::BoundingSphere` y `ast::checkSphereSphere` para proyectiles, asteroides en 3 escalas (`Grande`, `Mediano`, `Pequeno`) con fragmentación en dos rocas menores y envoltura espacial (*wrap-around*).
4. **Sistema de Power-Ups:** Implementación de **Reparación** (`+35` vida), **Escudo** (`+40` escudo) y **Cadencia Rápida** (`8s` al doble de velocidad de disparo), con caída aleatoria al destruir asteroides.

### Validación
- Captura de referencia: `![[hito2_systems.png]]`
- Pruebas unitarias automatizadas (`ejecutarPruebasUnitarias()`) superadas mediante aserciones.
- Validación visual e interactiva en `prueba_entities.exe` usando `ast::Motor` y `ast::Framebuffer`.


## Hito 3 — Módulo `systems/`: Animaciones Pixel Art, HUD 2D y Simulación de Power-Ups
- **Fecha:** 2026-12-06
- **Responsable:** Gabriel Rivas (Gabo)
- **Rama:** `feature/gabo-prototipo-billboard`
- **Archivos agregados/modificados:**
  - `asteroids/src/systems/sprite_anim.hpp`
  - `asteroids/src/systems/hud.hpp`
  - `asteroids/src/systems/prueba_hud_anim.cpp`
  - `asteroids/CMakeLists.txt` (nuevo target `prueba_hud_anim`)

### Implementación realizada
1. **Animaciones *Pixel Art* (`SpriteAnimation` y `SpriteAnimator`):** Reproducción de hojas de *sprites* por fotogramas con soporte para ciclos continuos (*loop* en enemigos alienígenas de 4 fotogramas) y efectos de un solo disparo (*one-shot* en explosiones de 5 fotogramas), escalados sin pérdida de nitidez (*nearest-neighbor*) mediante `billboard.hpp`.
2. **HUD 2D en CPU (`RenderizadorHUD`):** Renderizado directo sobre `ast::Framebuffer` (sin dependencias externas) con tipografía *bitmap* 5x7 integrada. Incluye barras de vida (`HP`), escudo (`SHD`), nivel y experiencia (`LVL`/`XP`), carga de habilidad definitiva (`ULT`), sector, puntaje (`PTS`), modo de torretas, estado de mejora activa (`OVERDRIVE X2`), mira central y radar 3D/2D orientado a la cámara.
3. **Validación Visual de Power-Ups (`prueba_hud_anim.cpp`):** Escena interactiva con cápsulas diferenciadas por color (**Reparación**, **Escudo** y **Cadencia Rápida**), avisos temporales en pantalla al recogerlas y caída garantizada al destruir asteroides.

### Validación
- Captura de referencia: `![[prototipo-hud-anim.png]]`
- Pruebas unitarias automatizadas (`ejecutarPruebasUnitarias()`) superadas mediante aserciones para animaciones *loop*/*one-shot*, efecto de los 3 tipos de *power-ups* y renderizado del HUD.
- Validación visual e interactiva en `prueba_hud_anim.exe` sobre `ast::Motor` y `ast::Framebuffer`.

---

### Observaciones de integración (Fase 2)
- Revisión de inconsistencias pendientes frente al GDD y contratos en [[Revisión módulo systems by MaxAl]].

<!-- Responsable: Gabo | Agente: Gemini | Modelo: Gemini | Fecha: 2026-12-06 03:00:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 20:52:30 -05:00 -->