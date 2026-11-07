# 5. Sprites, billboards y sistemas del juego

> Investigación para el motor propio de **Asteroids 2.5D** en C++.

## Objetivo

Integrar elementos 2D en un mundo 3D, construir el HUD y dar vida al juego:
movimiento, colisiones y lógica de entidades.

## Sprites 2D en un espacio 3D

Un sprite es un cuadrilátero texturizado. En lugar de dibujarlo en pantalla, se
sitúa en el mundo 3D y se orienta hacia la cámara.

- Cuatro vértices con UV `(0,0)`, `(1,0)`, `(1,1)`, `(0,1)`.
- Dos triángulos por sprite.
- Textura con transparencia: descartar píxeles con alpha bajo (*alpha test*).
- Para un look retro, muestreo nearest y sin suavizado.

## Billboarding

Un billboard siempre mira a la cámara. Hay dos variantes:

- **Esférico:** el quad se orienta completamente hacia la cámara. Adecuado para
  partículas, explosiones y la nave enemiga.
- **Cilíndrico:** solo gira alrededor del eje Y. El sprite permanece vertical;
  útil para árboles, columnas o naves que no deben inclinarse.

Construcción típica con los ejes de la cámara:

```text
right = normalize(cross(cameraUp, cameraForward))
up    = normalize(cross(cameraForward, right))

v0 = center - right·w/2 - up·h/2
v1 = center + right·w/2 - up·h/2
v2 = center + right·w/2 + up·h/2
v3 = center - right·w/2 + up·h/2
```

Alternativa: usar la inversa de la matriz de vista para orientar el quad.

## HUD

El HUD (puntos, vidas, nivel) vive en espacio de pantalla.

- Dibujar después de la escena 3D, con una proyección ortográfica o directamente
  en píxeles.
- Desactivar el Z-buffer o limpiarlo para que el HUD quede siempre encima.
- Separar el render 3D del 2D en dos pasadas.
- Texto: fuente bitmap propia o una textura con glyphs.
- Escalar el HUD según la resolución para que siga siendo legible.

## Movimiento

Modelo sencillo con integración:

```text
velocidad += aceleracion * dt
velocidad *= (1 - rozamiento * dt)
posicion  += velocidad * dt
```

- La nave rota con las flechas y acelera con la tecla de impulso.
- Aplicar `dt` a aceleración y velocidad; no a la rotación por tecla.
- Limitar la velocidad máxima.
- En Asteroids clásico, salir por un borde hace aparecer la nave por el lado
  opuesto (*wrapping*). Hay que envolver también la posición de las balas.
- Los asteroides se mueven con velocidad constante y rotación lenta.

## Colisiones

Para este juego bastan las colisiones 2D en el plano de juego.

- **Círculo–círculo:** la más sencilla y adecuada para naves, asteroides y balas.

```text
distancia² = (bx - ax)² + (by - ay)²
colision   = distancia² <= (radioA + radioB)²
```

- Evitar la raíz cuadrada comparando distancias al cuadrado.
- **Broad phase:** descartar pares lejanos con una rejilla espacial o una lista
  de objetos cercanos. Con pocas entidades no es imprescindible.
- **Respuesta:** destruir la bala, dividir el asteroide, restar vida a la nave.
- **Tunneling:** una bala rápida puede atravesar un objeto en un frame. Usar
  *swept collision* (test de segmento contra círculo) o pasos fijos pequeños.

## Lógica de entidades

Empezar con un diseño simple basado en datos:

```cpp
enum class EntityType { Ship, Asteroid, Bullet, Particle };

struct Entity {
    EntityType type;
    Vec3 position;
    Vec3 velocity;
    float radius;
    float rotation;
    float life;
    bool alive;
};
```

- Un `std::vector<Entity>` central y sistemas que lo recorren.
- Marcar `alive = false` y limpiar al final del frame (evita borrar mientras se
  itera).
- Un `id` o índice estable para referencias (por ejemplo, la nave del jugador).
- Máquina de estados sencilla para el juego: `Playing`, `Paused`, `GameOver`.
- Separar `update`, `render` y `spawn` en funciones claras.

### Sistemas mínimos

1. **Entrada:** convertir teclas en intención de movimiento y disparo.
2. **Movimiento:** integrar posición y rotación.
3. **Spawn:** crear asteroides y balas con límites.
4. **Colisiones:** resolver impactos y puntuación.
5. **Render:** dibujar mallas 3D y billboards.
6. **HUD:** mostrar estado del juego.

## Aplicación al proyecto

- [ ] Implementar un quad texturizado orientado a cámara.
- [ ] Comparar billboard esférico y cilíndrico.
- [ ] Dibujar HUD en una segunda pasada.
- [ ] Integrar movimiento con `dt` y wrapping de pantalla.
- [ ] Implementar colisión círculo–círculo y división de asteroides.
- [ ] Organizar entidades en un vector con sistemas separados.

## Referencias

- *Game Programming Patterns* — Component y Update Method.
- Asteroids (Atari, 1979) como referencia de diseño.
- Scratchapixel — Billboarding.
