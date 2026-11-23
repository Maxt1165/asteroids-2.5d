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

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:45:00 -05:00 -->
