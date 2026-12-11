# Revisión del módulo `systems/` frente al GDD

Revisión técnica de los archivos `asteroids/src/systems/entities.hpp`, `asteroids/src/systems/hud.hpp` y `asteroids/src/systems/sprite_anim.hpp` respecto a [[GDD by MaxAl]], [[diseño/Contratos by MaxAl|Contratos]] y `asteroids/assets/nave.obj`, para alinear la integración de la Fase 2.

## Inconsistencias por resolver

1. **Límites del mapa (`envolverEnArena` vs. barreras visibles `AABB`):**
   - **Implementación actual (`asteroids/src/systems/entities.hpp`):** `envolverEnArena` teletransporta nave, asteroides y *power-ups* al extremo opuesto (*wrap-around*).
   - **Especificación en [[GDD by MaxAl]] (sección 3.2):** El entorno es un volumen cerrado delimitado por **barreras visibles** en los 3 ejes (renderizadas en `asteroids/src/render/primitives.hpp` con `renderAABBWireframe`). Debe contener o rebotar entidades contra el `AABB` usando `checkSphereAABB`.

2. **Inercia residual que se detiene en `0.0f`:**
   - **Implementación actual (`asteroids/src/systems/entities.hpp`):** Al bajar de `longitudSq(velocidad) < 0.0004f`, asigna `nave.velocidad = {0.0f, 0.0f, 0.0f}`.
   - **Especificación en [[GDD by MaxAl]] (sección 3.1):** Al dejar de acelerar, la velocidad decae hasta una **velocidad mínima residual fija > 0**; la nave nunca se detiene en `0.0` absoluto.

3. **Destrucción de asteroides (subdivisión colisionable vs. empuje radial + fragmentos visuales):**
   - **Implementación actual (`asteroids/src/systems/entities.hpp`):** `fragmentarAsteroide` divide asteroides `Grande` y `Mediano` en dos asteroides menores con colisión y daño, sin aplicar `computeRadialExplosionImpulse` de `asteroids/src/systems/collision.hpp`.
   - **Especificación en [[GDD by MaxAl]] (secciones 2 y 3.4):** Al destruirse, los asteroides emiten un **vector de fuerza radial** que empuja a otros asteroides cercanos, y los fragmentos resultantes son **puramente visuales sin colisión**.

4. **Torretas y estadísticas base de la nave:**
   - **Implementación actual (`asteroids/src/systems/entities.hpp`):**
     - `offsetTorretaIzq` / `offsetTorretaDer` están en `(±0.55f, 0.85f, 0.35f)`, mientras que las puntas de los cañones en `asteroids/assets/nave.obj` están en `(±2.50f, 2.09f, 0.43f)`.
     - Dispara con `cooldownDisparo = 0.18f`, `dano = 25.0f` y requiere `bool disparando`.
   - **Especificación en [[GDD by MaxAl]] (sección 3.3):** El disparo láser es **automático** (continuo sin pulsar botón) y las estadísticas base son **`2` proyectiles cada `1 s`** con **`10` de daño** por proyectil.

5. **Ausencia de enemigos con IA y *pickups* de XP:**
   - **Implementación actual (`asteroids/src/systems/entities.hpp`):** Solo gestiona nave, proyectiles, asteroides y *power-ups* (`Reparacion`, `Escudo`, `CadenciaRapida`).
   - **Especificación en [[GDD by MaxAl]] (secciones 2, 3.3 y 3.5):** Faltan entidades de **enemigos** con IA directa (acercarse y atacar/disparar) y **orbes/otorgamiento de XP** (`5 XP` por asteroide, `3 XP` por enemigo).

6. **Duplicación de utilidades vectoriales:**
   - **Implementación actual (`asteroids/src/systems/entities.hpp`):** Define `detalle_vec::longitudSq`, `longitud`, `normalizar` y `productoCruz` en lugar de reutilizar `ast::magnitudeSq`, `ast::magnitude`, `ast::normalize` y `ast::cross` de `asteroids/src/math/vec.hpp`.

7. **HUD sin selector de tarjetas de mejora y con barra de escudo:**
   - **Implementación actual (`asteroids/src/systems/hud.hpp`):** Dibuja una barra de **Escudo (`SHD`)** no contemplada en el GDD, fija `xpSiguienteNivel = 1000.0f` por defecto en `EstadoHUD` (el GDD parte en `20 XP` para nivel `1 → 2`) y no incluye una vista simple para elegir entre las **3 tarjetas aleatorias de mejora** al entrar al estado `SeleccionMejora`.

8. **Copia de frames en `SpriteAnimation::fromSpriteSheet` (optimización):**
   - **Implementación actual (`asteroids/src/systems/sprite_anim.hpp`):** Copia cada fotograma de la hoja a un `SpriteTexture` separado. Funciona, pero es más eficiente mantener un único `SpriteTexture` (*spritesheet* horizontal) e indexar el rango UV (`u0 = frame / N`, `u1 = (frame + 1) / N`) en el *quad*.

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 20:52:30 -05:00 -->
