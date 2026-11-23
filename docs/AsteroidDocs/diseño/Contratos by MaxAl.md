# Contratos técnicos base

Estándares de datos, cabeceras compartidas e invariantes entre módulos del motor **Asteroids 2.5D**. La justificación de cada elección se detalla en [[Decisiones de diseño by MaxAl|Decisiones de diseño]].

## 1. Convenciones globales

| Parámetro | Estándar obligatorio |
| :--- | :--- |
| **Estándar C++** | C++20 sin extensiones (`CXX_EXTENSIONS OFF`) |
| **Namespace del motor** | `ast` |
| **Sistema de coordenadas** | Mano derecha: `+X` derecha, `+Y` adelante, `+Z` arriba |
| **Caras frontales** | Sentido antihorario (**CCW**) visto desde el exterior; normal = $(B - A) \times (C - A)$ |
| **Escalar en estructuras** | `float` (32 bits) |
| **Ángulos** | Radianes (`ast::degToRad`, `ast::radToDeg` para conversiones) |
| **Matrices (`Mat4`)** | *Row-major* (`m[fila][columna]`), vectores columna ($v' = M \cdot v$, composición $P \cdot V \cdot M \cdot v$) |
| **Color en `Framebuffer`** | `ast::Color` RGBA8888 (4 bytes contiguos, compatible con `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8`) |
| **Coordenadas de pantalla** | `(0, 0)` esquina superior izquierda; índice lineal `y * width + x` |
| **Z-Buffer** | `float` en `[0.0f, 1.0f]`, inicializado en `1.0f`; menor valor = más cerca |

## 2. Cabeceras compartidas

Todas las rutas se resuelven respecto a `asteroids/src/` (incluido en `target_include_directories` de `asteroids/CMakeLists.txt`).

### 2.1. Vectores y ángulos — `asteroids/src/math/vec.hpp`

- `ast::kPi`: constante $\pi$ en `float`.
- `ast::degToRad(float)` / `ast::radToDeg(float)`: conversiones `constexpr`.
- `ast::Vec2 { float x = 0.0f; float y = 0.0f; }`
- `ast::Vec3 { float x = 0.0f; float y = 0.0f; float z = 0.0f; }`
- `ast::Vec4 { float x = 0.0f; float y = 0.0f; float z = 0.0f; float w = 0.0f; }`

### 2.2. Matriz 4x4 — `asteroids/src/math/mat4.hpp`

- `ast::Mat4`: almacena `float m[4][4]` inicializada como identidad.
- `ast::Mat4::identity()`: retorna la matriz identidad.
- `operator[](int row)`: acceso por fila (`mat[fila][col]`).
- `operator*(const Mat4&, const Vec4&)`: transformación de vector columna.
- `operator*(const Mat4&, const Mat4&)`: composición matricial.

### 2.3. Mallas 3D — `asteroids/src/geometry/mesh.hpp`

- `ast::Vertex { Vec3 position; Vec3 normal; Vec2 uv; }`
- `ast::Mesh { std::vector<Vertex> vertices; std::vector<std::uint32_t> indices; }`

**Invariantes de `ast::Mesh`:**
1. `indices.size()` debe ser múltiplo de 3 (cada trío representa un triángulo).
2. Todo índice en `indices` debe cumplir `index < vertices.size()`.
3. Las normales deben tener longitud unitaria y apuntar hacia el exterior según el orden CCW.

### 2.4. Framebuffer — `asteroids/src/render/framebuffer.hpp`

- `ast::Color { std::uint8_t r = 0, g = 0, b = 0, a = 255; }` (`sizeof(Color) == 4`).
- `ast::Framebuffer`:
  - `int width`, `int height`
  - `std::vector<Color> color`
  - `std::vector<float> depth`
  - `resize(int newWidth, int newHeight)`: ajusta `color` y `depth` al mismo tamaño (`width * height`); dimensiones $\le 0$ vacían ambos buffers.
  - `clear(Color clearColor, float clearDepth)`: rellena ambos buffers antes de cada fotograma.
  - `inBounds(int x, int y)`: valida `0 <= x < width` y `0 <= y < height`.
  - `pixelIndex(int x, int y)`: calcula `y * width + x`.

## 3. Reglas de integración entre módulos

1. **Aislamiento de Raylib:** Solo `asteroids/src/core/` puede incluir `<raylib.h>`. El resto de módulos se comunica exclusivamente mediante tipos en `namespace ast`.
2. **Matemáticas (`asteroids/src/math/` — Christian):** Extiende las operaciones sobre `ast::Vec2/3/4` y `ast::Mat4` (traslación, rotación, escala, cámara libre con `+Y` adelante / `+Z` arriba, proyección perspectiva y *clipping*) respetando *row-major* y radianes.
3. **Geometría (`asteroids/src/geometry/` — Max):** El cargador `.obj` y el generador procedural de asteroides producen instancias válidas de `ast::Mesh` cumpliendo las invariantes de la sección 2.3. Por convención exclusiva de este módulo, sus archivos propios y funciones usan **UpperCamelCase** (por ejemplo, `AsteroidGenerator.hpp`, `GenerateProceduralAsteroid`, `ObjExporter.hpp`, `ExportObj`), conservando `mesh.hpp` como cabecera base compartida.
4. **Renderizado (`asteroids/src/render/` — Daniel):** Lee `ast::Mesh`, matrices `ast::Mat4` y entidades *billboard*, y escribe sobre `ast::Framebuffer` respetando `inBounds`, `pixelIndex` y la prueba de profundidad (`z < depth[idx]`).
5. **Sprites y Sistemas (`asteroids/src/systems/` — Gabo):** Provee entidades *billboard* en coordenadas del motor (`+X` derecha, `+Y` adelante, `+Z` arriba) y dibuja el HUD 2D al final del fotograma directamente sobre `Framebuffer::color`.
6. **Arquitectura (`asteroids/src/core/` — Lesly):** Administra el bucle principal (`deltaTime`), abstrae la entrada de Raylib y vuelca `Framebuffer::color.data()` a pantalla mediante textura `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8`.

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:38:00 -05:00 -->
