# 1. Arquitectura del motor

> Investigación para el motor propio de **Asteroids 2.5D** en C++.

## Objetivo

Definir una base pequeña, clara y ampliable: un bucle principal estable, tiempo
independiente de los FPS, un framebuffer propio sobre el que dibujar y una
organización de módulos sin dependencias circulares.

## Game loop

El bucle principal ejecuta tres fases en cada iteración:

1. **Entrada:** leer teclado, ratón y eventos de ventana.
2. **Actualización:** avanzar la simulación (movimiento, colisiones, lógica).
3. **Renderizado:** limpiar el framebuffer, dibujar la escena y presentarlo.

Separar la simulación del dibujado permite que la lógica no dependa de la
velocidad de la GPU ni de la frecuencia de refresco.

### Timestep fijo con acumulador

Para física y colisiones conviene un paso fijo (por ejemplo, 1/60 s). El
acumulador guarda el tiempo real transcurrido y ejecuta `update(fixedDt)` las
veces necesarias. El render puede interpolar entre el estado anterior y el
actual para evitar tirones.

```cpp
double accumulator = 0.0;
const double fixedDt = 1.0 / 60.0;
const double frameTime = clock.tick();

accumulator += frameTime;
while (accumulator >= fixedDt) {
    update(fixedDt);
    accumulator -= fixedDt;
}
render(accumulator / fixedDt);
```

Evitar el bucle infinito si el equipo se queda atrás: limitar el número de
pasos por frame o recortar `frameTime`.

## Delta time

- Medir con `std::chrono::steady_clock` (monótono, no salta con la hora del sistema).
- Guardar el tiempo en **segundos** y multiplicar velocidades por `dt`.
- Recortar valores enormes (por ejemplo, a 0.1 s) tras una pausa o un breakpoint.
- No aplicar `dt` a la entrada por frame (`justPressed`), solo a magnitudes físicas.

## Framebuffer

Un framebuffer es simplemente un array de píxeles en memoria:

```cpp
struct Framebuffer {
    int width = 0;
    int height = 0;
    std::vector<uint32_t> color; // ARGB o RGBA según la API
};
```

Operaciones mínimas:

- `clear(color)`: rellenar todo el buffer.
- `setPixel(x, y, color)`: ignorar coordenadas fuera de rango.
- `present()`: volcar el contenido a la ventana o textura.
- `resize(w, h)`: recrear el buffer manteniendo la relación de aspecto.

Con raylib se puede subir el buffer a una `Texture2D` y dibujarla escalada. El
framebuffer propio permite entender y controlar cada etapa del pipeline.

## Gestión de memoria

- Preferir RAII: `std::vector`, `std::string`, `std::unique_ptr`.
- Evitar `new`/`delete` manuales y reservar con `reserve()` cuando se conoce el tamaño.
- No asignar memoria dentro del bucle de render; reutilizar buffers y pools.
- Pasar estructuras grandes por `const&`.
- Separar propiedad de referencias: quién crea un recurso es quién lo libera.
- Medir antes de optimizar; primero claridad, luego rendimiento.

## Entrada del usuario

- Mantener el estado actual y el anterior de las teclas.
- Derivar `isDown`, `justPressed` y `justReleased` comparando ambos estados.
- Mapear teclas a acciones (`MoveForward`, `Shoot`, `Pause`) en lugar de consultar
  teclas concretas por todo el código.
- Gestionar pérdida de foco: liberar teclas para evitar que queden "pegadas".
- Ratón: posición en pantalla, botones y delta para cámara o HUD.

## Organización de módulos y dependencias

Estructura propuesta:

```text
asteroids/
├── CMakeLists.txt
├── src/
│   ├── core/       # ventana, tiempo, entrada, framebuffer
│   ├── math/       # Vec2, Vec3, Mat4, utilidades
│   ├── render/     # líneas, triángulos, rasterizador, pipeline
│   ├── geometry/   # mallas, OBJ, generación procedural
│   ├── game/       # entidades, sistemas, colisiones, HUD
│   └── main.cpp
└── obj/            # recursos .obj
```

Regla de dependencias: las capas superiores conocen a las inferiores, nunca al
contrario.

```text
game -> render -> math
  |        |
  +------> core
```

- `core` no conoce la lógica del juego.
- `math` no depende de nada.
- `render` recibe datos ya preparados (vértices, triángulos).
- `game` decide qué dibujar, pero no cómo rasterizar.

## Aplicación al proyecto

- [ ] Implementar el bucle con timestep fijo y acumulador.
- [ ] Medir `deltaTime` con `steady_clock`.
- [ ] Crear un framebuffer de píxeles y presentarlo en pantalla.
- [ ] Abstraer la entrada en acciones.
- [ ] Definir las carpetas y dependencias antes de crecer.

## Referencias

- Game Programming Patterns — *Game Loop*.
- Fix Your Timestep! — Glenn Fiedler.
- Documentación de `std::chrono`.
