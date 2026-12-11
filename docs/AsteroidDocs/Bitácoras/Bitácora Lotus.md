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
- **Entrada:** `WASD` y flechas direccionales mapeados a `mover` con normalización diagonal; `P` para pausa (`pausaPulsada`); clic derecho para interacción (`interactuarPulsado`); botón izquierdo sostenido para transmitir `deltaMirada` del ratón (`miradaActiva`).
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

## 2026-12-09 — Guardas de robustez, compilación en Windows y validación visual

### 1. Guardas de seguridad en `ast::Motor`
- **Archivos:** `asteroids/src/core/engine.hpp`, `asteroids/src/core/engine.cpp`.
- **Inicialización segura:** Se verifica `anchoFramebuffer > 0` y `altoFramebuffer > 0` antes de crear el lienzo (`ast::Framebuffer`) y la `Texture2D` de Raylib en `Motor::Implementacion`.
- **Ventana minimizada y contrato de tamaño:** En `Motor::presentar()`, se retorna temprano cuando `GetScreenWidth() <= 0`, `GetScreenHeight() <= 0` o el *framebuffer* no tiene dimensiones positivas (evitando divisiones entre cero). Además, se documentó en `Motor::framebuffer()` que la resolución queda fijada por `ast::ConfiguracionMotor` y no debe redimensionarse externamente.

### 2. Compilación y ejecución en Windows (PowerShell)
- **Entorno verificado:** **CMake 4.5.1** (`E:\bin\cmake.exe`) prepara `build/`; **MSVC 19.51** (Visual Studio Build Tools 2026 con el módulo *Desarrollo para el escritorio con C++*) compila el código C++20 y enlaza estáticamente **Raylib 5.5** desde `build/_deps/` (`build\src\core\Debug\ast_core.lib` y `build\Debug\asteroids.exe`).
- **Configuración de `PATH`:** Añadir `E:\bin` a la variable de entorno `Path` de usuario en Windows (o ejecutar `$env:PATH = "E:\bin;$env:PATH"` al abrir PowerShell).
- **Configuración inicial** *(solo la primera vez, tras borrar `build/` o al añadir archivos a `CMakeLists.txt`)*, desde la raíz del repositorio:
  ```powershell
  cmake -S asteroids -B build
  ```
- **Compilación y ejecución diaria** *(compila solo los cambios)*, desde la raíz del repositorio:
  ```powershell
  cmake --build build --target asteroids
  .\build\Debug\asteroids.exe
  ```
  *(Si `build/` queda corrupta, eliminarla con `Remove-Item -Recurse -Force build` y repetir la configuración inicial).*

### 3. Validación visual (Fase 1)
- **Resultado:** `.\build\Debug\asteroids.exe` ejecutado en Windows; apertura de ventana, movimiento del cuadro (`WASD`/flechas y clic izquierdo), pausa (`P`), redimensionado y minimizado verificados sin errores.

## 2026-12-10 — Fase 2: Controles del MVP, carga de sprites PNG, máquina de estados e integración CMake

### 1. Controles del MVP y captura de cursor
- **Archivos:** `asteroids/src/core/input.hpp`, `asteroids/src/core/engine.hpp`, `asteroids/src/core/engine.cpp`.
- **Cambios:**
  - `vertical` en `ast::EstadoEntrada`: `+1.0f` con `Espacio` (subir/cabeceo arriba) y `-1.0f` con `B` (bajar/cabeceo abajo).
  - `opcionMejora` en `ast::EstadoEntrada`: `1`, `2` o `3` al pulsar `1`/`2`/`3` (o teclado numérico); `0` si no se pulsa ninguna.
  - `pausaPulsada`: responde a `P` y `Esc` (desactivando el cierre automático de Raylib mediante `SetExitKey(KEY_NULL)`).
  - Ratón: botón izquierdo sostenido para `miradaActiva` (`deltaMirada`) y clic derecho para `interactuarPulsado`.
  - Captura de cursor: `cursorCapturado` en `ast::EstadoEntrada` junto con `Motor::establecerCursorCapturado(bool)` y `Motor::cursorCapturado()` (`DisableCursor` / `EnableCursor`, con liberación automática en el destructor).
  - Guarda de ventana inactiva: `Motor::procesarFotograma` retorna temprano con entrada y tiempo limpios cuando `!impl_->ventanaLista`.
- **Separación de responsabilidades:** `Motor::procesarFotograma` únicamente lee entrada (sin alternar el cursor por su cuenta) para no entrar en conflicto con `ast::MaquinaEstados` al usar clic derecho.

### 2. Cargador de sprites PNG (`asset_loader`)
- **Archivos:** `asteroids/src/core/asset_loader.hpp`, `asteroids/src/core/asset_loader.cpp`, `asteroids/src/core/CMakeLists.txt`.
- **Capacidades:** Expone `ast::cargarSpritePNG(const std::string& ruta) -> ast::SpriteTexture` sin incluir `<raylib.h>` en la cabecera pública. Encapsula `LoadImage`, conversión a `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` y `UnloadImage` en `asset_loader.cpp`, reutilizando `ast::SpriteTexture` de `asteroids/src/systems/billboard.hpp`. Ante rutas vacías o inexistentes devuelve un `SpriteTexture` vacío con aviso en consola, y valida en compilación `sizeof(Color) == 4` y `std::is_trivially_copyable_v<Color>` para la copia por `std::memcpy`.

### 3. Máquina de estados (`game_state.hpp`)
- **Archivos:** `asteroids/src/core/game_state.hpp`.
- **Especificación:** Define `ast::EstadoJuego` (`Menu`, `Jugando`, `Pausa`, `SeleccionMejora`, `Victoria`, `Derrota`), `ast::nombreEstado(EstadoJuego)` y `ast::MaquinaEstados` con validación de transiciones (`esTransicionValida`, `cambiarA`), lectura de flujo básico (`procesarEntrada`) y sincronización de cursor (`sincronizarCursor`, capturado solo en `Jugando`).

### 4. Integración en CMake y validación
- **Archivos:** `asteroids/CMakeLists.txt`, `asteroids/main.cpp`.
- **Módulos enlazados al ejecutable `asteroids`:** `ast_core`, `ast_geometry` (`STATIC` con `AsteroidGenerator.cpp`, `ObjExporter.cpp` y `ObjLoader.cpp` en C++20), `ast_render` (`STATIC` con `src/render/rasterizer.cpp` en C++20 sin extensiones) y `ast_systems` (`INTERFACE`, sin mezclar `prueba_*.cpp` independientes).
- **Validación:**
  - `ejecutarAsercionesCore()` en `asteroids/main.cpp` verifica transiciones válidas/rechazadas en `MaquinaEstados` y retorno vacío seguro de `ast::cargarSpritePNG` ante rutas inválidas; el prototipo alterna la captura del cursor usando `interactuarPulsado`.
  - Compilación completa con `cmake --build build` tras integrar el módulo de renderizado (`CMake 4.5.1` + `MSVC 19.51`): generó sin errores `ast_core.lib`, `ast_geometry.lib`, `ast_render.lib`, `asteroids.exe`, `pruebaMallas.exe`, `prueba_billboard.exe`, `prueba_entities.exe`, `prueba_hud_anim.exe` y `prueba_render.exe`. Pendiente ejecución manual final de `.\build\Debug\asteroids.exe` y `.\build\Debug\prueba_render.exe` para validar en ventana.

### 5. Audio básico aislado (`audio.hpp` / `audio.cpp`)
- **Archivos:** `asteroids/src/core/audio.hpp`, `asteroids/src/core/audio.cpp`, `asteroids/src/core/CMakeLists.txt`, `asteroids/main.cpp`.
- **Capacidades:** `ast::SistemaAudio` encapsula el dispositivo de audio de Raylib mediante PIMPL y RAII (`InitAudioDevice` / `CloseAudioDevice` y `UnloadSound` automático), sin exponer `<raylib.h>` en la cabecera pública. Expone `cargarSonido(ruta)` (`.wav`, `.ogg`, `.mp3`; retorna `-1` si falla), `reproducir(id, volumen)` y `establecerVolumenMaestro(volumen)`.
- **Validación:** `ejecutarAsercionesCore()` en `asteroids/main.cpp` verifica arranque/cierre seguro, rechazo de rutas vacías o inexistentes (`-1`) y llamadas seguras con `id` inválido.

<!-- Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Carbon (Medium) | Fecha: 2026-12-05 03:00:00 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:02:55 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:09:43 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 00:28:07 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 00:36:08 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 16:18:17 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:04:06 -05:00 -->
<!-- Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:39:01 -05:00 -->
