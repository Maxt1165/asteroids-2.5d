# Tablón de tareas

## Aclaraciones generales

La planificación técnica y las convenciones compartidas se rigen por [[GDD by MaxAl]], [[diseño/Decisiones de diseño by MaxAl|Decisiones de diseño]] y [[diseño/Contratos by MaxAl|Contratos]].

### Checklist de arranque

- [x] Definir en GitHub la estructura de carpetas del repositorio (`asteroids/src/core`, `asteroids/src/math`, `asteroids/src/render`, `asteroids/src/geometry`, `asteroids/src/systems`, `asteroids/assets/`, `docs/`).
- [x] Acordar las cabeceras base (`Vec3`, `Mat4`, `Mesh`, `Framebuffer`) para que los 5 prototipos compilen con los mismos tipos.
- [x] Completar la sección **3.4 (Algoritmo de asteroides)** de [[GDD by MaxAl]] con los apuntes pendientes.

## Tareas por integrante — Fase 1 (Prototipos base)

### Lesly — Arquitectura del Motor
- [x] Implementar *game loop* y cálculo de `deltaTime`.
- [x] Definir gestión de memoria, estructura de módulos y dependencias (`ast_core`, PIMPL/RAII).
- [x] Integrar **Raylib** en `asteroids/src/core/` (ventana, entrada `WASD + mouse` y volcado de `Framebuffer`).

### Christian — Matemáticas y Cámara 3D
- [x] Completar operaciones de vectores (`Vec2`, `Vec3`, `Vec4`) y matrices (`Mat4`).
- [x] Implementar transformaciones locales/globales (`T`, `S`, `Rx`/`Ry`/`Rz`, `Reuler`, `Transform`).
- [x] Implementar cámara libre (`ast::Camera`, ratón independiente del movimiento).
- [x] Implementar proyección perspectiva y *clipping* (`perspective`, `clipTriangleNear`, `clipToScreen`).

### Daniel — Renderizado y Rasterización
- [x] Implementar algoritmos DDA y Bresenham.
- [x] Implementar rasterización de triángulos/polígonos.
- [x] Implementar *Z-Buffer* sobre `Framebuffer`.
- [x] Implementar mapeo UV de texturas, iluminación básica y *pipeline* de dibujo.

### Max — Modelos, Geometría 3D + Gestión y Gameplay
- [ ] Gestión del proyecto, diseño, *gameplay*, testeo, apoyo en arquitectura y resolución de vacíos. *(continua)*
- [x] Implementar cargador `.obj` que genere `ast::Mesh` válida (mallas, vértices, caras, normales).
- [x] [[diseño/Nave byMaxAl|Modelar la nave low-poly.]]
- [x] Implementar generador procedural de asteroides.

### Gabo — Sprites, Billboards y Sistemas
- [x] Implementar *sprites* 2D en espacio 3D y *billboarding* esférico.
- [x] Integrar animaciones *pixel art* y HUD 2D.
- [x] Implementar física de movimiento (inercia residual), colisiones y lógica base de entidades. *(base completada; requiere alinear reglas con el GDD en Fase 2)*

## Nueva repartición — Fase 2 (Integración y Núcleo Jugable MVP)

> [!note] Condición de partida
> Esta fase asume que **Daniel** completa su entregable de Fase 1 (rasterizador de triángulos con *Z-Buffer* sobre `ast::Framebuffer`) y que todos los módulos se integran en el ejecutable principal `asteroids`. El modelo de la nave (`asteroids/assets/nave.obj`, 674 vértices / 738 triángulos) ya se encuentra definido y validado con `ast::LoadObj`.

### Lesly — Arquitectura, Build, Estados y Carga de Activos (`core/` — C++ / CMake)
- [x] **CMake (`asteroids/CMakeLists.txt`):** Registrar `src/geometry/`, `src/render/` y `src/systems/` para enlazar todos los módulos en el ejecutable `asteroids`.
- [x] **C++ (`asteroids/src/core/input.hpp`, `engine.cpp`):** Ampliar `ast::EstadoEntrada` con controles del MVP (teclas `1`/`2`/`3` para tarjetas de mejora, control vertical/cabeceo y captura opcional del cursor para cámara libre).
- [x] **C++ (`asteroids/src/core/asset_loader.hpp/.cpp`):** Exponer `ast::cargarSpritePNG(ruta) -> ast::SpriteTexture` usando `LoadImage` de Raylib aislado dentro de `core/` para cargar *spritesheets* horizontales sin exponer `<raylib.h>`.
- [x] **C++ (`asteroids/src/core/game_state.hpp`):** Implementar máquina de estados del juego (`Menu`, `Jugando`, `Pausa`, `SeleccionMejora`, `Victoria`, `Derrota`) sobre `ast::Motor` *(y soporte opcional de audio básico en `core/`, completado en `audio.hpp/.cpp`)*.

### Christian — Matemáticas de Nave, Cámara Acoplada y *Frustum Culling* (`math/` — C++)
- [x] **C++ (`asteroids/src/math/camera.hpp`):** Implementar modo de cámara libre acoplada a la nave (`followTarget`), siguiendo la posición mientras el ratón mantiene rotación libre independiente.
- [x] **C++ (`asteroids/src/math/mat4.hpp` o `ship_orientation.hpp`):** Proveer utilidad de orientación 3D por `pitch`/`yaw` (`forward`/`right`/`up` y `Mat4` de rotación) para movimiento de nave y posición mundial de torretas.
- [x] **C++ (`asteroids/src/math/frustum.hpp`):** Implementar extracción de los 6 planos del frustum y prueba `isSphereInFrustum` para descartar asteroides y enemigos fuera de cámara antes de rasterizar.
- [x] **C++ (pruebas unitarias):** Añadir suite de aserciones para `Camera`, `Transform`, `clipTriangleNear` y `Frustum` (`prueba_math`).

### Daniel — Rasterizador 3D, Iluminación y Barreras (`render/` — C++)
- [x] **C++ (`asteroids/src/render/rasterizer.hpp/.cpp`):** Implementar `renderMesh(Framebuffer&, const Mesh&, const Mat4& model, const Camera&, const Vec3& lightDir)` con *back-face culling* (CCW), sombreado plano/difuso por normales y *Z-Buffer* compartido con *billboards*.
- [x] **C++ (`asteroids/src/render/primitives.hpp`):** Implementar `renderLine3D(...)` (DDA/Bresenham con prueba de *Z-Buffer*) para dibujar las **barreras visibles del sector** (rejilla/aristas del `AABB`) y los **rayos láser** desde las torretas.
- [x] **C++ (validación):** Verificar rendimiento y estabilidad visual de escena mixta (mallas 3D + *billboards* + líneas 3D sobre el mismo `Framebuffer`). *(Validado por software: oclusión mutua Z-Buffer correcta y ~3.86 ms/frame en CPU con `-O2` a `640×360`; pendiente inspección visual final en ventana al integrar `main.cpp`.)*

### Max — Arte (*Spritesheets*), Diseño de Balance, Progresión e Integración (`assets/`, `GDD`, `systems/`, `main.cpp`)
- [x] **Arte (`asteroids/assets/`):** Crear *sprites* y *spritesheets* *pixel art* en PNG RGBA (tira horizontal): `alien1SpriteSheetIdle.png`, `naveSpriteSheetAlienIdle.png`, `monstruoSpriteSheetIdle.png`, `agujeroSpriteSheet.png`, `balizaMejora.png`, `explosion.png`, `proyectil.png` y `xp.png`, documentados en [[GDD by MaxAl]] con copia en `docs/AsteroidDocs/assets/sprites/`. *(Arte del jefe final pospuesto para después de la versión jugable mínima; los de 1 frame pueden pasar a spritesheet luego).*
- [x] **Diseño (`docs/AsteroidDocs/GDD by MaxAl.md`):** Cerrar una tabla concreta con objetivos de los 3 sectores, lista de 4–6 tarjetas de mejora (con valores numéricos) y estadísticas base del jefe.
- [x] **C++ (`asteroids/src/systems/progression.hpp`):** Implementar lógica de **3 sectores + sala de jefe** (objetivo de 3 min por sector, aparición de agujero de gusano, sobretiempo lineal, monstruo cuerpo a cuerpo con doble daño en la segunda mitad, balizas de mejora, jefe final y victoria) junto al director de escalado de dificultad.
- [x] **C++ (`asteroids/main.cpp`):** Orquestar la escena principal integrando los 5 módulos (`core`, `math`, `geometry`, `render`, `systems`), `nave.obj`, asteroides procedurales y los 8 sprites PNG reales. *(Compilado y validado en pruebas headless; pendiente validación visual/gameplay interactiva en ventana).*

### Gabo — Física con Inercia Residual, Combate, Animación de *Spritesheets* y HUD (`systems/` — C++)
- [x] **C++ (`asteroids/src/systems/physics.hpp` o `entities.hpp`):** Alinear la física 3D de la nave con el GDD: mantener **velocidad mínima residual > 0** y reemplazar `envolverEnArena` (*wrap-around*) por límite/rebote contra el `AABB` del sector usando `checkSphereAABB`.
- [x] **C++ (`asteroids/src/systems/entities.hpp/.cpp`):** Alinear el ciclo de entidades con el GDD: coordenadas reales de torretas de `nave.obj` (`(±2.50, 2.09, 0.43)`), disparo automático continuo, asteroides destructibles con `computeRadialExplosionImpulse` + fragmentos visuales sin colisión, enemigos con IA directa y *pickups* de XP (`5 XP` asteroide / `3 XP` enemigo).
- [x] **C++ (`asteroids/src/systems/sprite_anim.hpp`):** Implementar reproductor de animaciones sobre *spritesheets* horizontales con indexación UV sin duplicar texturas (`SpriteAnimation`, `SpriteAnimator`).
- [x] **C++ (`asteroids/src/systems/hud.hpp`):** Implementar **HUD 2D** al final del fotograma sobre `Framebuffer::color` sin barra de escudo, con barra XP base en `20 XP`, radar 2D y selector de 3 tarjetas `[1/2/3]`.

## Entregables

### Primer Entregable (Prototipos)
- [x] **Lesly:** Ventana Raylib funcional que dibuja un *framebuffer* de píxeles desde CPU a 60 FPS y reporta `deltaTime` + entrada. *(compilado en Windows y Linux; pendiente validación visual interactiva final)*
- [x] **Christian:** Librería matemática (`Vec`/`Mat`) con pruebas de transformación de vértices y proyección 3D $\rightarrow$ 2D con cámara móvil.
- [x] **Daniel:** Rasterizador capaz de dibujar un cubo/malla rotando con *Z-Buffer* y relleno sólido/texturizado sobre el *framebuffer*.
- [x] **Max:** Cargador `.obj` funcional + prototipo del algoritmo procedural de asteroides exportando `Mesh` válida.
- [x] **Gabo:** Prototipo de *billboarding* esférico (*sprite* mirando siempre a cámara respetando profundidad) + colisión esfera-esfera básica.

### Segundo Entregable (Prototipo Jugable Integrado — MVP)
- [ ] **Equipo (integrado en `asteroids`):** Escena 3D jugable con nave *low-poly* controlable con inercia residual y cámara libre, asteroides procedurales destructibles con empuje radial, enemigos *pixel art* en *billboards*, barreras visibles del sector, disparo automático, mejoras por nivel, HUD 2D y progresión de 3 sectores + jefe.

## Fechas de entrega

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:22:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-09 20:09:40 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-09 20:52:42 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 20:50:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-12 14:24:30 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 18:56:30 -05:00 -->
