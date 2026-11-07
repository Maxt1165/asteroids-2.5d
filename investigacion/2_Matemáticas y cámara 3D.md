# 2. Matemáticas y cámara 3D

> Investigación para el motor propio de **Asteroids 2.5D** en C++.

## Objetivo

Manejar las operaciones necesarias para transformar vértices desde el espacio
local de un modelo hasta la pantalla, y construir una cámara en perspectiva.

## Vectores

Operaciones básicas con `Vec2` y `Vec3`:

- Suma, resta y multiplicación por un escalar.
- Producto punto: `dot(a, b) = ax·bx + ay·by + az·bz`.
  - Sirve para proyecciones, ángulos e iluminación.
- Producto cruz: `cross(a, b)`, perpendicular a ambos.
  - Sirve para calcular normales y ejes de cámara.
- Longitud y normalización: `normalize(v) = v / length(v)`.
- Distancia: `length(b - a)`.

Cuidado con dividir por cero al normalizar un vector nulo.

## Matrices y transformaciones

Usar matrices 4×4 para combinar traslación, rotación y escala en una sola
operación. Hay que decidir desde el principio:

- **Column-major** (como OpenGL) o **row-major** (como DirectX).
- Multiplicación `M * v` y orden de composición: `T * R * S` aplica primero la
  escala, luego la rotación y por último la traslación.
- Las rotaciones alrededor de X, Y y Z se pueden combinar; para orientar la
  cámara es más cómodo construir la matriz con ejes ortonormales.

## Coordenadas locales y globales

Cadena de espacios:

```text
local -> mundo -> vista (cámara) -> clip -> NDC -> pantalla
```

- **Local:** vértices tal como se definen en la malla.
- **Mundo:** modelo transformado por su matriz `model`.
- **Vista:** mundo relativo a la cámara (`view`).
- **Clip:** resultado de `projection * view * model * v`.
- **NDC:** dividir por `w`; rango aproximado `[-1, 1]` en X/Y.
- **Pantalla:** mapear NDC al framebuffer con el viewport.

## Cámara

Para una cámara en primera persona o libre se necesitan:

- `position`: dónde está.
- `forward`: hacia dónde mira.
- `up`: vector de referencia (normalmente `(0, 1, 0)`).
- `right = normalize(cross(forward, up))`.
- `trueUp = cross(right, forward)`.

La matriz `view` transforma el mundo al espacio de la cámara. Es la inversa de
la transformación de la cámara; puede construirse directamente con `lookAt`.

### lookAt

```text
zaxis = normalize(position - target)   // hacia atrás
xaxis = normalize(cross(up, zaxis))
yaxis = cross(zaxis, xaxis)
```

La cámara mira hacia `-Z` en el espacio de vista, convención habitual en OpenGL.

## Proyección perspectiva

Parámetros: campo de visión (`fov`), relación de aspecto (`aspect`), plano
cercano (`near`) y plano lejano (`far`).

```text
f = 1 / tan(fov / 2)

[ f/aspect   0    0                         0 ]
[ 0          f    0                         0 ]
[ 0          0    (far+near)/(near-far)    2·far·near/(near-far) ]
[ 0          0    -1                        0 ]
```

- Los objetos lejanos se ven más pequeños.
- Después de la proyección hay que dividir por `w` (división perspectiva).
- `near` debe ser mayor que cero; un valor demasiado pequeño destruye precisión
  del Z-buffer.

## Clipping

Antes de rasterizar hay que descartar la geometría fuera del volumen visible.

- **Frustum:** seis planos (izquierda, derecha, abajo, arriba, near, far).
- Test rápido por objeto: esferas o cajas contra los planos.
- **Clipping de triángulos:** recortar contra el plano cercano, que es el que más
  afecta en primera persona. Un triángulo puede convertirse en uno o dos.
- **Clipping de líneas:** método de Cohen–Sutherland en 2D o Liang–Barsky.
- No basta con descartar por `z`: un triángulo que cruza el plano cercano debe
  recortarse para no generar coordenadas inválidas.

## Aplicación al proyecto

- [ ] Implementar `Vec2`, `Vec3` y `Vec4`.
- [ ] Implementar `Mat4` con multiplicación y transformación de puntos.
- [ ] Añadir `lookAt` y proyección perspectiva.
- [ ] Pasar de NDC a coordenadas de pantalla.
- [ ] Descartar objetos fuera del frustum antes de dibujar.

## Referencias

- *Mathematics for 3D Game Programming and Computer Graphics* — Eric Lengyel.
- Scratchapixel — Transformations and Camera.
- Documentación de OpenGL sobre matrices de proyección.
