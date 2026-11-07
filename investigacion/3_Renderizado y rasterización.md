# 3. Renderizado y rasterización

> Investigación para el motor propio de **Asteroids 2.5D** en C++.

## Objetivo

Entender cómo convertir primitivas geométricas en píxeles: líneas, triángulos,
profundidad, texturas e iluminación básica.

## DDA

El algoritmo DDA (*Digital Differential Analyzer*) interpola con números reales:

```text
dx = x1 - x0
dy = y1 - y0
steps = max(abs(dx), abs(dy))
xInc = dx / steps
yInc = dy / steps
```

En cada paso se redondea la posición a un píxel. Es sencillo y simétrico, pero
usa punto flotante. Útil para líneas de depuración y wireframe.

## Bresenham

Algoritmo incremental con enteros, sin divisiones ni redondeo por paso:

```text
dx = abs(x1 - x0)
dy = -abs(y1 - y0)
sx = x0 < x1 ? 1 : -1
sy = y0 < y1 ? 1 : -1
err = dx + dy

while (true) {
    plot(x0, y0);
    if (x0 == x1 && y0 == y1) break;
    e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
}
```

Funciona en los ocho octantes y es el algoritmo base para líneas.

## Triángulos y rasterización

Un triángulo se rasteriza recorriendo su caja envolvente y comprobando qué
píxeles caen dentro.

### Funciones de borde

Para cada arista `A -> B`, la función de borde de un punto `P` es:

```text
E(P) = (B.x - A.x)·(P.y - A.y) - (B.y - A.y)·(P.x - A.x)
```

Un punto está dentro si las tres funciones tienen el mismo signo (positivo si
el triángulo está en orden antihorario). El área es `E / 2`.

### Coordenadas baricéntricas

A partir de las funciones de borde se obtienen los pesos `w0`, `w1`, `w2`.
Permiten interpolar cualquier atributo (color, UV, profundidad, normal) de
forma lineal sobre el triángulo.

### Regla top-left

Dos triángulos que comparten una arista podrían dibujar el mismo píxel dos
veces. La regla *top-left* decide qué arista es "propietaria" del borde y evita
huecos o solapamientos.

## Z-buffer

Para cada píxel se guarda la profundidad del fragmento más cercano.

```cpp
if (depth <= depthBuffer[index]) {
    depthBuffer[index] = depth;
    colorBuffer[index] = color;
}
```

- Inicializar el buffer a `+infinito` o al valor del plano lejano.
- Interpolar `1/w` de forma lineal (la profundidad en pantalla no es lineal).
- El test de profundidad se hace después de rasterizar el fragmento.
- Un triángulo con profundidad inválida (detrás de la cámara) no debe llegar al
  Z-buffer.

## Texturizado

- Interpolar coordenadas UV con baricéntricas.
- Usar interpolación **corregida por perspectiva**: interpolar `u/w` y `1/w`,
  luego dividir.
- Elegir modo de muestreo: nearest (estilo retro) o bilinear (suave).
- Gestionar UV fuera de `[0, 1]`: repetir (`wrap`) o recortar (`clamp`).
- Para píxeles 2.5D, las texturas pequeñas y el muestreo nearest encajan bien.

## Iluminación básica

Modelo de Lambert con ambiente:

```text
color = ambient * baseColor
      + max(dot(normal, lightDir), 0) * lightColor * baseColor
```

- `normal` debe estar normalizada y en el espacio correcto (mundo o vista).
- Añadir especular opcional: `pow(max(dot(reflectDir, viewDir), 0), shininess)`.
- **Flat shading:** una normal por cara; refuerza el aspecto low-poly.
- **Smooth shading:** normales interpoladas por vértice; aspecto redondeado.

## Pipeline de renderizado

```text
1. Modelo:      modelo -> mundo
2. Vista:       mundo -> espacio de cámara
3. Proyección:  cámara -> clip
4. Clipping:    recortar contra el frustum
5. NDC:         dividir por w
6. Viewport:    NDC -> píxeles
7. Triángulos:  caja envolvente y funciones de borde
8. Profundidad: test contra Z-buffer
9. Sombreado:   textura + iluminación
10. Salida:     escribir color en el framebuffer
```

## Aplicación al proyecto

- [ ] Dibujar líneas con Bresenham y comparar con DDA.
- [ ] Rasterizar triángulos con funciones de borde.
- [ ] Añadir Z-buffer y probar solapamiento.
- [ ] Implementar texturizado con interpolación correcta.
- [ ] Aplicar Lambert con normales por cara para los asteroides.

## Referencias

- Scratchapixel — Rasterization.
- *Real-Time Rendering* — Akenine-Möller et al.
- Algoritmo de Bresenham original (1965).
