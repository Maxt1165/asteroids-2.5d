# Bitácora — Lesly Muñoz

Registro de avance técnico del módulo de Arquitectura del Motor (`asteroids/src/core/`) y documentación de diseño, conforme a [[diseño/Contratos by MaxAl|Contratos]] y [[GDD by MaxAl|GDD]].

## 2026-12-05 — Módulo `core`, *Game Loop*, Entrada y Volcado de `Framebuffer`

### 1. Estructura de módulos y gestión de memoria (`ast_core`)
- **Archivos:** `asteroids/src/core/config.hpp`, `asteroids/src/core/input.hpp`, `asteroids/src/core/time.hpp`, `asteroids/src/core/engine.hpp`, `asteroids/src/core/engine.cpp`, `asteroids/src/core/CMakeLists.txt`.
- **CMake:** Se separó el subsistema en la biblioteca estática `ast_core`, enlazada al ejecutable principal en `asteroids/CMakeLists.txt`.
- **Aislamiento de Raylib y RAII:** `<raylib.h>` se incluye únicamente en `asteroids/src/core/engine.cpp`. La clase `ast::Motor` encapsula los recursos gráficos mediante PIMPL (`std::unique_ptr<Implementacion>`) y garantiza la liberación de `Texture2D` (`UnloadTexture`) antes de cerrar la ventana (`CloseWindow()`).

### 2. Ventana, `Framebuffer` y configuración centralizada
- **`ast::ConfiguracionMotor`:** Centraliza ventana redimensionable `1280x720`, `ast::Framebuffer` interno en `640x360` (escala 2×, relación 16:9), `fpsObjetivo = 60` y `deltaMaximo = 0.05f`.
- **Volcado a pantalla:** `Motor::presentar()` actualiza la textura `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` con `ast::Framebuffer::color.data()` y la dibuja centrada manteniendo la relación de aspecto con filtro `TEXTURE_FILTER_POINT`.

### 3. Entrada (`ast::EstadoEntrada`) y *Delta Time* (`ast::EstadoTiempo`)
- **Entrada:** `WASD` y flechas direccionales mapeados a `mover` con normalización diagonal; `P` para pausa (`pausaPulsada`); clic izquierdo para interacción (`interactuarPulsado`); botón derecho sostenido para transmitir `deltaMirada` del ratón (`miradaActiva`).
- **Tiempo:** `GetFrameTime()` limitado a `deltaMaximo` (`0.05f` s) con acumulador `tiempoAcumulado` en `double` y lectura de `fps`.
- **Prototipo (`asteroids/main.cpp`):** Conserva las aserciones de contratos previos y ejecuta el bucle principal dibujando un cuadro controlable sobre `ast::Framebuffer` desde CPU, reportando `deltaSegundos`, `fps` y entrada por consola.

### 4. Estado de verificación
- **Compilación exitosa:** Configurado y compilado en Windows con **CMake 3.31.6** y **MSVC 19.44** (Visual Studio 2022 Community), descargando y enlazando estáticamente **Raylib 5.5** (`build\src\core\Debug\ast_core.lib` y `build\Debug\asteroids.exe`).
- **Corrección aplicada al compilar:** En `asteroids/src/core/engine.cpp` se calificó explícitamente `::Color` y `::Vector2` del ámbito global para evitar que las macros `BLACK` y `WHITE` de Raylib colisionaran con `ast::Color` dentro de `namespace ast`.
- **Comandos de compilación y ejecución (PowerShell, desde la raíz del repositorio):**
  ```powershell
  & "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build build --target asteroids --config Debug
  .\build\Debug\asteroids.exe
  ```
- **Prueba visual interactiva:** Pendiente de ejecución manual de `.\build\Debug\asteroids.exe` por parte de la responsable para verificar ventana, entrada y FPS en pantalla.

<!-- Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Carbon (Medium) | Fecha: 2026-12-05 03:00:00 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 03:01:30 -05:00 -->
