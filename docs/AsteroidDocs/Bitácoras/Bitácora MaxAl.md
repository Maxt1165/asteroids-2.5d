# Bitácora — MaxAl

Registro de avance técnico del módulo de Geometría (`asteroids/src/geometry/`) y documentación de diseño, conforme a [[diseño/Contratos by MaxAl|Contratos]] y [[GDD by MaxAl|GDD]].

## 2026-11-22 — Generador procedural de asteroides e importador `.obj`

### 1. Generación procedural de asteroides
- **Archivos:** `asteroids/src/geometry/AsteroidGenerator.hpp`, `asteroids/src/geometry/AsteroidGenerator.cpp` (`ast::GenerateProceduralAsteroid`).
- **Especificación:** Icosfera base de 42 vértices y 80 triángulos (1 subdivisión), con $n \in [4, 16]$ puntos de deformidad relativos al centro distribuidos en los 8 octantes, radio $r \in [2, 9]$, peso $w \in [1, 8]$ ($\Delta_{\max} = 0.65 \cdot \frac{w}{5} \cdot r$, piso radial $0.2\,r$) y exponente de caída $p = 2$.
- **Validación:** Inspección visual de muestras exportadas en Blender (captura en [[GDD by MaxAl]]) y verificación de invariantes (240 vértices planos, 80 triángulos CCW, normales unitarias hacia el exterior).

### 2. Exportador e importador Wavefront `.obj`
- **Archivos:** `asteroids/src/geometry/ObjExporter.hpp`, `asteroids/src/geometry/ObjExporter.cpp` (`ast::ExportObj`), `asteroids/src/geometry/ObjLoader.hpp`, `asteroids/src/geometry/ObjLoader.cpp` (`ast::LoadObj`).
- **Capacidades del importador:** Lectura de `v`, `vt`, `vn` y `f` (`v`, `v/vt`, `v//vn`, `v/vt/vn`), índices negativos relativos, triangulación en abanico para polígonos de 4 o más vértices, cálculo automático de normal plana CCW cuando faltan `vn`, y validación de invariantes de `ast::Mesh`.

### 3. Prueba de ida y vuelta (*round-trip*: generación $\rightarrow$ `.obj` $\rightarrow$ importación $\rightarrow$ reexportación)
- Se compilaron las unidades de geometría con `g++ -std=c++20 -Wall -Wextra -Werror` sin modificar `asteroids/CMakeLists.txt` ni `asteroids/main.cpp`.
- Se generaron 10 asteroides aleatorios ($r \in [2, 9]$, $n \in [4, 16]$, $w \in [1, 8]$), se exportaron a `.obj`, se reimportaron con `ast::LoadObj` y se volvieron a exportar con `ast::ExportObj`:
  - **Integridad estructural:** Los 10 asteroides conservaron exactamente 240 vértices y 80 triángulos tras la reimportación.
  - **Precisión numérica:** La diferencia máxima observada respecto a la malla original en memoria fue `9.53674e-07` en posición y `5.96046e-07` en normal (atribuible al redondeo a 6 decimales del formato texto `.obj` y la renormalización de `vn`).
  - **Comparación de archivos:** 2 de 10 pares `.obj` fueron idénticos byte a byte; los 8 restantes difirieron únicamente en el último dígito decimal tras renormalizar las normales leídas a 6 decimales.
- **Modelos de referencia:** `ast::LoadObj` cargó sin errores `asteroids/pruebaMallas/obj/Cubo.obj` (24 vértices, 12 triángulos), `Piramide.obj` (16 vértices, 6 triángulos) y `MallaManual.obj` (24 vértices, 12 triángulos).

## 2026-11-23 — Funciones de transformación 3D en `math` (`T`, `S`, `Rx`, `Ry`, `Rz`)

- **Archivos:** `asteroids/src/math/mat4.hpp`, `asteroids/main.cpp`.
- **Implementación en `namespace ast`:**
  - `T(const Vec3&)` y `T(float, float, float)`: matriz de traslación 4x4 en coordenadas homogéneas.
  - `S(const Vec3&)`, `S(float, float, float)` y `S(float)`: matriz de escala 4x4 (por eje o uniforme).
  - `Rx(float)`, `Ry(float)`, `Rz(float)`: matrices de rotación elemental 4x4 con parámetro en radianes bajo regla de la mano derecha (`+X` derecha, `+Y` adelante, `+Z` arriba) y almacenamiento *row-major* para vectores columna ($v' = M \cdot v$).
- **Equivalentes 2D:** En `asteroids/src/math/vec.hpp` existe `ast::Vec2`, pero no hay `Mat2`/`Mat3` ni funciones de transformación 2D equivalentes implementadas.
- **Validación:** Compilación con CMake (`asteroids`) y ejecución de aserciones en `asteroids/main.cpp` verificando traslación, escala por eje/uniforme, rotaciones de $\pi/2$ rad sobre ejes canónicos y composición `T * Rz * S`.

## 2026-12-13 — Integración del MVP jugable, progresión, spritesheets y audio OST/SFX

- **Archivos creados/actualizados:**
  - `asteroids/src/systems/progression.hpp` (`ast::DirectorProgresion`, `ast::JefeFinal`, `ast::AgujeroGusano`, `ast::BalizaMejora`, `ast::ProyectilTeledirigido`).
  - `asteroids/src/core/music_player.hpp`, `asteroids/src/core/music_player.cpp` (`ast::ReproductorOST` aislado en `ast_music` mediante PIMPL/RAII).
  - `asteroids/main.cpp` y `asteroids/CMakeLists.txt`.
  - Activos en `asteroids/assets/` (8 *sprites*/*spritesheets* PNG + `.ase`, 10 SFX en `audio/SFX/` y 3 pistas OST en `audio/OST/`), con copia histórica de *sprites* en `docs/AsteroidDocs/assets/sprites/`.
- **Resumen de integración:**
  - Orquestación completa en `asteroids/main.cpp` de los 5 módulos (`core`, `math`, `geometry`, `render`, `systems`), incluyendo `nave.obj`, asteroides procedurales, malla cilíndrica 3D para láseres, *frustum culling*, barreras `AABB`, *billboards* animados, HUD 2D, cola de mejoras y estados `Menu`, `Jugando`, `Pausa`, `SeleccionMejora`, `Victoria` y `Derrota`.
  - Flujo de 3 sectores (`3 min` c/u), oleadas escalonadas, balizas aleatorias (incluyendo `+100`/`+200 XP`), torreta teledirigida independiente, jefe final (`7800 HP`) y sistema de audio con *loop* personalizado `2:28 → 0:13` y *crossfade* al *outro* en `Sector Cero`.
- **Validación:** Compilación completa con CMake en Linux y pruebas automatizadas de carga real de `nave.obj`, los 8 PNG, oleadas, teledirigidos, cola de mejoras, atracción de XP y ciclo completo hasta `Victoria`, además de pruebas interactivas en ventana (`./build/asteroids`).

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:45:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-23 11:40:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-13 20:19:00 -05:00 -->
