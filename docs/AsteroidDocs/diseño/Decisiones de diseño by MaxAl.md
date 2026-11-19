# Decisiones de diseño

Registro de las decisiones arquitectónicas y convenciones técnicas aprobadas para el motor gráfico propio de **Asteroids 2.5D**. Los tipos y reglas concretas derivadas de estas decisiones se especifican en [[Contratos by MaxAl|Contratos]] y complementan el [[GDD by MaxAl]].

## 1. Estructura del repositorio

- El código fuente del juego y del motor reside en `asteroids/src/`, dividido por módulo: `core/`, `math/`, `render/`, `geometry/` y `systems/`.
- Los activos del juego (modelos 3D, *sprites*, audio) se ubican en `asteroids/assets/`.
- `asteroids/pruebaMallas/` se conserva como proyecto independiente para pruebas y exportación `.obj`, sin dependencia de Raylib.
- La documentación del equipo reside en `docs/AsteroidDocs/`.

**Motivo:** Mantiene todo el proyecto C++ autocontenido bajo `asteroids/` (coherente con `asteroids/CMakeLists.txt`), separa los activos del juego de las imágenes de la bóveda (`docs/AsteroidDocs/assets/`) y evita romper las pruebas previas de mallas.

## 2. Namespace `ast` y aislamiento de Raylib

- Todos los tipos del motor propio se encapsulan en `namespace ast`.
- La inclusión `#include <raylib.h>` queda restringida a la capa de sistema (`asteroids/src/core/`). Ninguna cabecera compartida de `math/`, `geometry/`, `render/` o `systems/` puede depender de Raylib.

**Motivo:** `raylib.h` declara `Mesh` y `Color` en el ámbito global. Sin un espacio de nombres propio se producen colisiones de símbolos al compilar. Además, aislar Raylib garantiza que los algoritmos del motor permanezcan independientes de la capa de ventana y entrada.

## 3. Sistema de coordenadas, orientación y normales

- **Sistema de mano derecha:**
  - `+X`: derecha.
  - `+Y`: adelante.
  - `+Z`: arriba.
- **Enrollado (*winding*) y normales:** Las caras frontales se definen en sentido **antihorario (CCW)** vistas desde el exterior, de modo que la normal exterior se obtiene mediante $(B - A) \times (C - A)$.

**Motivo:** Coincide con la convención de mano derecha ya empleada en `asteroids/pruebaMallas/src/geometria.hpp` (`(B - A) x (C - A)`), con el flujo de modelado en Blender (`+Z` arriba, `+Y` adelante) y con la orientación de `crearPiramideParcial()` en `asteroids/pruebaMallas/main.cpp`. Se corrigieron los comentarios del cubo en `asteroids/pruebaMallas/main.cpp` para alinearlos con esta misma convención.

## 4. Tipos escalares y unidades angulares

- **Almacenamiento:** `float` de 32 bits en `Vec2`, `Vec3`, `Vec4`, `Mat4` y `Vertex`.
- **Cálculos intermedios:** Se admite `double` en operaciones sensibles a pérdida de precisión o desbordamiento (por ejemplo, cálculo de normales), convirtiendo a `float` al almacenar.
- **Ángulos:** Toda función matemática recibe y devuelve **radianes**. Para valores en grados existen `ast::degToRad` y `ast::radToDeg`.

**Motivo:** Mantiene compatibilidad directa con `asteroids/pruebaMallas/`, reduce el consumo de memoria y mejora la localidad de caché durante la rasterización por software en CPU. Usar radianes de forma uniforme evita errores de conversión en funciones trigonométricas.

## 5. Orden de almacenamiento y multiplicación en `Mat4`

- **Almacenamiento:** *row-major* (`m[fila][columna]`).
- **Multiplicación:** Vectores columna ($v' = M \cdot v$), con composición de derecha a izquierda ($P \cdot V \cdot M \cdot v$).

**Alternativa descartada:** *column-major* (estilo OpenGL/GLM).

**Motivo:** Como todas las transformaciones se ejecutan en CPU sin subir matrices a *shaders*, `m[fila][columna]` coincide directamente con la notación algebraica estándar (por ejemplo, traslación en la columna 3: `m[0][3]`, `m[1][3]`, `m[2][3]`), facilitando la implementación y depuración entre los cinco integrantes sin penalización de rendimiento.

## 6. Representación de `Mesh`

- Se adopta un formato de **vértice intercalado** (`ast::Vertex` con `position`, `normal`, `uv`) e **índices de triángulos** (`std::vector<std::uint32_t>`, en múltiplos de 3).

**Alternativa descartada:** Arreglos separados de posiciones, normales, UVs y estructura `Face` con múltiples índices por vértice (formato crudo de `.obj`).

**Motivo:** Continúa el diseño validado en `asteroids/pruebaMallas/src/structs.hpp`, utiliza `std::uint32_t` para tamaño fijo en Linux y Windows, y evita indirecciones múltiples dentro del bucle de rasterización. La resolución de índices múltiples de `.obj` queda encapsulada en el cargador de archivos.

## 7. Diseño de `Framebuffer` y Z-Buffer

- `ast::Color` se define como 4 bytes contiguos **RGBA8888** (`uint8_t r, g, b, a`, verificado con `static_assert(sizeof(Color) == 4)`).
- `ast::Framebuffer` agrupa `width`, `height`, `std::vector<Color> color` y `std::vector<float> depth`.
- **Origen de coordenadas de pantalla:** `(0, 0)` en la esquina superior izquierda, con indexación lineal `y * width + x`.
- **Profundidad (Z-Buffer):** Valores normalizados en `[0.0f, 1.0f]` inicializados en `1.0f`; un fragmento pasa la prueba si `z < depth[idx]` (menor profundidad equivale a mayor cercanía).

**Motivo:** El formato RGBA8888 coincide exactamente con `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` de Raylib, permitiendo volcar `color.data()` mediante `UpdateTexture` sin conversión de píxeles por fotograma. Mantener `color` y `depth` en la misma estructura impide desincronizaciones de tamaño entre el rasterizador 3D, el *billboarding* y el HUD.

## 8. Compilación multiplataforma con Raylib

- `asteroids/CMakeLists.txt` intenta primero `find_package(raylib 5.0 QUIET)` y, si no está instalado en el sistema, descarga y compila estáticamente Raylib 5.5 mediante `FetchContent`.
- En compilación con MinGW (nativa o cruzada con `asteroids/cmake/windows.cmake`), el ejecutable `asteroids.exe` enlaza el *runtime* de forma estática (`-static`) para depender únicamente de DLLs nativas de Windows.
- `.gitignore` excluye `.vscode/` y artefactos de compilación de Linux y Windows, preservando los archivos `*.obj` usados como modelos 3D.

**Motivo:** Permite compilar en Linux y Windows con los mismos comandos CMake sin exigir instalación manual previa de Raylib ni distribuir DLLs de MinGW junto al ejecutable.

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 15:10:00 -05:00 -->
