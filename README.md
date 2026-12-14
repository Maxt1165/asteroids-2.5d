# Asteroids 2.5D

Videojuego de acción espacial *roguelite* / supervivencia en C++20 construido sobre un **motor gráfico por software propio** (renderizado 3D en CPU, asteroides procedurales, *sprites* 2D animados con *billboarding* esférico y audio mediante Raylib).

![Asteroids 2.5D — Sector 1](docs/AsteroidDocs/assets/Fase1.png)

## Características principales

- **Motor gráfico propio en C++20:** transformaciones geométricas, proyección perspectiva, *clipping*, rasterización de triángulos y líneas, *Z-Buffer*, iluminación y *billboarding* implementados desde cero en CPU. Raylib se utiliza únicamente para ventana, entrada, audio y volcado del *framebuffer*.
- **Estética híbrida 2.5D:** nave 3D y asteroides *low-poly* generados proceduralmente combinados con enemigos, proyectiles, explosiones, orbes de XP, balizas y agujeros de gusano en *pixel art* 2D.
- **Progresión por sectores:** 3 sectores con fondos espaciales 3D procedurales, oleadas crecientes, agujeros de gusano de transición y enfrentamiento contra un jefe final.
- **Sistema *roguelite*:** disparo láser automático, tarjetas de mejora por nivel con categorías visuales y opción de *Shuffle*, torreta teledirigida desbloqueable, mecánica de *Sprint* (`Shift`), balizas de mejora y música dinámica (OST y SFX).

## Capturas

| Menú principal | Combate en Sector 2 |
| :---: | :---: |
| ![Menú principal](docs/AsteroidDocs/assets/menuPrincipal.png) | ![Combate en Sector 2](docs/AsteroidDocs/assets/Fase2.png) |
| **Selección de mejoras** | **Jefe final (Sector 3)** |
| ![Selección de mejoras](docs/AsteroidDocs/assets/SeleccionMejoras.png) | ![Jefe final](docs/AsteroidDocs/assets/FinalBoss.png) |
| **Viaje por agujero de gusano** | **Pantalla de victoria** |
| ![Viaje por agujero de gusano](docs/AsteroidDocs/assets/Estadisticas1.png) | ![Pantalla de victoria](docs/AsteroidDocs/assets/Victoria.png) |

## Controles básicos

| Entrada | Acción |
| :--- | :--- |
| `W` `A` `S` `D` / Flechas | Empuje 3D de la nave (con inercia residual) |
| `Espacio` / `B` | Subir / bajar en el eje vertical |
| `Shift` | *Sprint* hacia la dirección de apuntado |
| Ratón | Cámara libre 360° |
| `1` / `2` / `3` | Elegir tarjeta de mejora al subir de nivel |
| `Enter` / `Espacio` / Clic izquierdo | Confirmar en menús |
| `P` / `Esc` | Pausa y configuración |

## Estructura

- `asteroids/main.cpp`: bucle principal, escenas, menús y lógica integrada del juego.
- `asteroids/src/`: módulos del motor y del juego (`core/`, `math/`, `render/`, `geometry/`, `systems/`).
- `asteroids/assets/`: activos del juego (modelo 3D `nave.obj`, *spritesheets*, iconos y audio `OST`/`SFX`).
- `asteroids/pruebaMallas/`: prueba independiente de creación y exportación de mallas, con sus estructuras en `src/` y modelos de referencia en `obj/`.
- `asteroids/cmake/windows.cmake`: *toolchain* para compilación cruzada con MinGW.
- `docs/AsteroidDocs/`: GDD, diseño técnico, bitácoras y capturas en bóveda de Obsidian.

## Documentación interna (bóveda de Obsidian)

Toda la documentación de diseño y desarrollo se encuentra en la bóveda de Obsidian ubicada en `docs/AsteroidDocs/` (puede abrirse directamente como bóveda en **Obsidian** o consultarse en Markdown):

- **GDD:** `docs/AsteroidDocs/GDD by MaxAl.md`
- **Bitácoras de desarrollo:** `docs/AsteroidDocs/Bitácoras/`
- **Diseño técnico, contratos y decisiones:** `docs/AsteroidDocs/diseño/` e `docs/AsteroidDocs/Investigacion Preliminar/`
- **Índice y seguimiento:** `docs/AsteroidDocs/Índice Principal.md`, `docs/AsteroidDocs/Tablón de tareas by MaxAl.md` e `docs/AsteroidDocs/Instrucciones para el equipo by MaxAl.md`

## Compilar y ejecutar

### Requisitos

- **CMake 3.20 o superior.**
- **Compilador compatible con C++20 y C** (GCC, Clang, MinGW-w64 o MSVC) y un generador de compilación (`make`, `ninja` o Visual Studio/MSBuild).
- **Conexión a internet** en la primera configuración si Raylib 5.5 no está instalado en el sistema (se descarga y compila automáticamente mediante `FetchContent`).
- **Solo Linux (si Raylib se compila por `FetchContent`):** cabeceras de desarrollo de ventana, OpenGL y audio (en Debian/Ubuntu: `libx11-dev`, `libxrandr-dev`, `libxi-dev`, `libxcursor-dev`, `libxinerama-dev`, `libgl1-dev` y `libasound2-dev`; o los paquetes equivalentes en otras distribuciones).

Todos los comandos siguientes se ejecutan desde la **raíz del repositorio**.

### Linux

```sh
cmake -S asteroids -B build
cmake --build build
./build/asteroids
```

### Windows (nativo)

Elegir una de las dos opciones según el compilador instalado:

#### Opción A — Visual Studio / MSVC (PowerShell o *Developer Command Prompt*)

Requiere Visual Studio (con la carga de trabajo **Desarrollo para el escritorio con C++**) o *Visual Studio Build Tools* y `cmake` en el `PATH`.

```powershell
cmake -S asteroids -B build
cmake --build build --config Release
.\build\Release\asteroids.exe
```

> Si se omite `--config Release` en `cmake --build build`, MSVC compila en configuración `Debug` y el ejecutable se genera en `.\build\Debug\asteroids.exe`.

#### Opción B — MinGW-w64 (MSYS2 / w64devkit en PowerShell o terminal MinGW64)

Requiere `gcc`/`g++` (MinGW-w64), `cmake` y `mingw32-make` (o `ninja`) en el `PATH`. Conviene indicar el generador explícitamente para evitar que CMake seleccione Visual Studio por defecto:

```powershell
cmake -S asteroids -B build -G "MinGW Makefiles"
cmake --build build
.\build\asteroids.exe
```

Si se utiliza Ninja en lugar de `mingw32-make`, reemplazar `-G "MinGW Makefiles"` por `-G Ninja`. Con MinGW el proyecto enlaza estáticamente (`-static`), por lo que `asteroids.exe` no requiere DLLs externas del *runtime* de MinGW.

### Compilación cruzada para Windows desde Linux (`mingw-w64`)

```sh
cmake -S asteroids -B build-win -DCMAKE_TOOLCHAIN_FILE=asteroids/cmake/windows.cmake
cmake --build build-win
```

El binario generado queda en `build-win/asteroids.exe`. `asteroids/cmake/windows.cmake` define `CMAKE_FIND_ROOT_PATH` en `/usr/x86_64-w64-mingw32/sys-root/mingw` (convención de Fedora/RHEL); en otras distribuciones puede requerir ajustar esa ruta.

### Ejecución y ubicación de `assets/`

El juego busca sus recursos (modelo 3D, *sprites* y audio) en `asteroids/assets/`, `assets/`, `../asteroids/assets/` y `../../asteroids/assets/` respecto al directorio de trabajo actual:

- Al ejecutar desde la raíz del repositorio (`./build/asteroids`, `.\build\asteroids.exe` o `.\build\Release\asteroids.exe`), los activos se detectan automáticamente.
- Si se copia o mueve `asteroids.exe` (o `asteroids`) fuera del repositorio —por ejemplo, al llevar un binario compilado a otro equipo con Windows—, debe copiarse también la carpeta `asteroids/assets/` renombrada como `assets/` en el mismo directorio que el ejecutable:

```text
carpeta-juego/
├── asteroids.exe
└── assets/
    ├── nave.obj
    ├── *.png
    └── audio/
```

## Prueba de mallas

La compilación anterior también crea `pruebaMallas`, que exporta una pirámide de 18 vértices y 6 triángulos. Indicar una ruta de salida para conservar los modelos de referencia:

```sh
./build/pruebaMallas/pruebaMallas build/Piramide.obj
```

También puede compilarse de forma independiente:

```sh
cmake -S asteroids/pruebaMallas -B build/prueba-mallas
cmake --build build/prueba-mallas
./build/prueba-mallas/pruebaMallas build/prueba-mallas/Piramide.obj
```

En Windows, el ejecutable tiene extensión `.exe` (`.\build\pruebaMallas\pruebaMallas.exe` con MinGW/Ninja o `.\build\pruebaMallas\Release\pruebaMallas.exe` con MSVC).

---

Las compilaciones, los temporales y la configuración local de Obsidian se excluyen mediante `.gitignore`. Los archivos `.obj` de `pruebaMallas/obj/` son modelos 3D y sí forman parte del proyecto.

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 14:52:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-14 12:40:11 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-14 13:22:56 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-14 15:13:58 -05:00 -->
