# Renderizado y rasterización por software

Investigación técnica del módulo `asteroids/src/render/` para el motor gráfico propio de **Asteroids 2.5D** en C++20. El diseño y las propuestas de este documento se alinean con [[GDD by MaxAl]], [[Decisiones de diseño by MaxAl|Decisiones de diseño]], [[Contratos by MaxAl|Contratos]] y las tareas asignadas en [[Tablón de tareas by MaxAl|Tablón de tareas]].

## Resumen del módulo

El módulo de renderizado convierte geometría proyectada (mallas 3D `ast::Mesh`, líneas 3D de barreras y *billboards* 2D en espacio 3D) en píxeles dentro de `ast::Framebuffer`, ejecutándose completamente en CPU sin depender de Raylib ni de un *backend* gráfico externo.

| Subsistema | Problema que resuelve | Salida principal |
| :--- | :--- | :--- |
| Trazado de líneas (DDA / Bresenham) | Dibujar segmentos discretos entre dos píxeles | Píxeles escritos en `Framebuffer::color` |
| Rasterización de triángulos | Determinar qué píxeles cubre cada cara proyectada | Fragmentos candidatos con pesos baricéntricos |
| Z-Buffer | Resolver visibilidad y oclusión entre superficies | Actualización condicional de `color` y `depth` |
| Mapeo UV e iluminación | Aplicar texturas sin distorsión y sombreado básico | Color RGBA8888 final por píxel visible |
| *Pipeline* de dibujo | Coordinar transformación, descarte, recorte y dibujo | Fotograma completo listo para volcado en `core/` |

---

# 1. Algoritmos de trazado de líneas: DDA y Bresenham

## Fundamento

Una línea continua definida por dos extremos en espacio de pantalla $(x_0, y_0)$ y $(x_1, y_1)$ debe aproximarse sobre una rejilla discreta de píxeles con origen $(0, 0)$ en la esquina superior izquierda. En el juego, estos algoritmos sirven para depuración en modo alámbrico (*wireframe*), visualización de ejes/normales y trazado de rejillas o barreras de sector.

## Algoritmos y matemáticas

### Algoritmo DDA (*Digital Differential Analyzer*)

Calcula las diferencias $\Delta x = x_1 - x_0$ y $\Delta y = y_1 - y_0$, toma como cantidad de pasos $N = \max(\vert{}\Delta x\vert{}, \vert{}\Delta y\vert{})$ y avanza con incrementos constantes en punto flotante:

$$\delta_x = \frac{\Delta x}{N}, \qquad \delta_y = \frac{\Delta y}{N}$$

En cada iteración $k = 0 \dots N$:

$$x_{k+1} = x_k + \delta_x, \qquad y_{k+1} = y_k + \delta_y$$

Cada muestra se redondea al entero más cercano (`std::lround`) y se valida con `Framebuffer::inBounds(x, y)` antes de escribir en `Framebuffer::color`. Si $N = 0$, se dibuja únicamente el píxel inicial.

### Algoritmo de Bresenham

Evita aritmética de punto flotante y redondeos por píxel utilizando únicamente sumas, restas y comparaciones enteras sobre una variable de decisión (error acumulado). En su forma general válida para los 8 octantes:

- $dx = \vert{}x_1 - x_0\vert{}$, $dy = -\vert{}y_1 - y_0\vert{}$
- $s_x = 1$ si $x_0 < x_1$ (o $-1$ en caso contrario); $s_y = 1$ si $y_0 < y_1$ (o $-1$ en caso contrario)
- Error inicial: $e = dx + dy$
- En cada paso se evalúa $e_2 = 2e$:
  - Si $e_2 \ge dy$: $e \leftarrow e + dy$, $x \leftarrow x + s_x$
  - Si $e_2 \le dx$: $e \leftarrow e + dx$, $y \leftarrow y + s_y$

### Comparación práctica

| Criterio | DDA | Bresenham |
| :--- | :--- | :--- |
| Aritmética | Punto flotante (`float`) y redondeo | Entera (`int`) exclusivamente |
| Simplicidad | Implementación directa en pocas líneas | Requiere manejo de signo y error |
| Precisión acumulada | Puede derivar en líneas muy largas | Exacto en coordenadas enteras |
| Uso sugerido en el motor | Referencia de validación y líneas con interpolación de atributos | Trazado rápido de alámbrico, rejillas y barreras |

## Propuesta de implementación en C++20

```cpp
namespace ast {

void drawLineDDA(Framebuffer& fb, int x0, int y0, int x1, int y1, Color color) {
    int dx = x1 - x0;
    int dy = y1 - y0;
    int steps = std::max(std::abs(dx), std::abs(dy));

    if (steps == 0) {
        if (fb.inBounds(x0, y0)) fb.color[fb.pixelIndex(x0, y0)] = color;
        return;
    }

    float xInc = static_cast<float>(dx) / static_cast<float>(steps);
    float yInc = static_cast<float>(dy) / static_cast<float>(steps);
    float x = static_cast<float>(x0);
    float y = static_cast<float>(y0);

    for (int i = 0; i <= steps; ++i) {
        int px = static_cast<int>(std::lround(x));
        int py = static_cast<int>(std::lround(y));
        if (fb.inBounds(px, py)) {
            fb.color[fb.pixelIndex(px, py)] = color;
        }
        x += xInc;
        y += yInc;
    }
}

void drawLineBresenham(Framebuffer& fb, int x0, int y0, int x1, int y1, Color color) {
    int dx = std::abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (true) {
        if (fb.inBounds(x0, y0)) {
            fb.color[fb.pixelIndex(x0, y0)] = color;
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

} // namespace ast
```

---

# 2. Rasterización de triángulos y polígonos

## Fundamento

Toda malla del motor (`ast::Mesh` en `asteroids/src/geometry/mesh.hpp`) y todo *quad* de *billboard* (dividido en 2 triángulos) se reduce a triángulos. Cualquier polígono convexo de $n$ vértices se triangula previamente en $n - 2$ triángulos (*triangle fan*). Rasterizar un triángulo consiste en recorrer los píxeles dentro de su región y generar los valores interpolados de profundidad, coordenadas UV e iluminación.

Existen dos enfoques principales: **barrido por líneas (*scanline*)** y **funciones de arista con coordenadas baricéntricas** dentro de la caja delimitadora (*bounding box*). Se propone el método baricéntrico porque simplifica el manejo de casos degenerados, facilita el recorte contra los límites del *framebuffer* y proporciona directamente los pesos necesarios para interpolar profundidad, normales y UV.

## Algoritmos y matemáticas

Dado un triángulo proyectado con vértices en pantalla $V_0(x_0, y_0)$, $V_1(x_1, y_1)$ y $V_2(x_2, y_2)$, la función de arista (*edge function*, Pineda) para un punto $P(x, y)$ es el producto cruz 2D:

$$E(A, B, P) = (P_x - A_x)(B_y - A_y) - (P_y - A_y)(B_x - A_x)$$

El doble del área con signo del triángulo es:

$$A_{2} = E(V_0, V_1, V_2)$$

- **Triángulo degenerado:** Si $\vert{}A_2\vert{} < \varepsilon$, el triángulo tiene área nula (vértices colineales o coincidentes) y se descarta para evitar divisiones por cero.
- **Descarte de caras traseras (*back-face culling*):** Según [[Contratos by MaxAl|Contratos]], las caras frontales son antihorarias (CCW) en espacio 3D. Al proyectar sobre pantalla donde `+Y` crece hacia abajo, la orientación aparente se invierte en el signo de $A_2$; este signo debe verificarse junto a la transformación *viewport* de `asteroids/src/math/` para descartar caras traseras sin invertir las visibles.
- **Caja delimitadora acotada (*clamped bounding box*):**

$$x_{\min} = \max\left(0,\ \lfloor \min(x_0, x_1, x_2) \rfloor\right), \quad x_{\max} = \min\left(W - 1,\ \lceil \max(x_0, x_1, x_2) \rceil\right)$$
$$y_{\min} = \max\left(0,\ \lfloor \min(y_0, y_1, y_2) \rfloor\right), \quad y_{\max} = \min\left(H - 1,\ \lceil \max(y_0, y_1, y_2) \rceil\right)$$

- **Prueba de pertenencia y coordenadas baricéntricas:** Para el centro de cada píxel $P = (x + 0.5,\ y + 0.5)$ dentro de la caja delimitadora:

$$w_0 = E(V_1, V_2, P), \qquad w_1 = E(V_2, V_0, P), \qquad w_2 = E(V_0, V_1, P)$$

Si $w_0, w_1, w_2$ tienen el mismo signo que $A_2$ (o son cero respetando la regla *top-left* para no pintar dos veces aristas compartidas ni dejar grietas), el píxel pertenece al triángulo con pesos normalizados:

$$\alpha = \frac{w_0}{A_2}, \qquad \beta = \frac{w_1}{A_2}, \qquad \gamma = \frac{w_2}{A_2}, \qquad \alpha + \beta + \gamma = 1$$

---

# 3. Z-Buffer sobre `ast::Framebuffer`

## Fundamento

En una escena 3D con asteroides, la nave y *billboards* a distintas distancias, dibujar los objetos en un orden fijo produce solapamientos incorrectos. El *Z-Buffer* (búfer de profundidad) resuelve la oclusión a nivel de píxel almacenando la profundidad del fragmento más cercano dibujado hasta el momento.

De acuerdo con `asteroids/src/render/framebuffer.hpp` y [[Contratos by MaxAl|Contratos]]:

- `Framebuffer::depth` es un `std::vector<float>` con exactamente `width * height` elementos.
- Al iniciar cada fotograma, `Framebuffer::clear()` inicializa todos los valores de profundidad en `1.0f` (plano lejano).
- El rango válido de profundidad normalizada es `[0.0f, 1.0f]`, donde valores menores indican mayor cercanía a la cámara.

## Algoritmos y matemáticas

Para cada píxel cubierto por un triángulo con pesos baricéntricos $(\alpha, \beta, \gamma)$, la profundidad en espacio de pantalla se interpola a partir de las profundidades proyectadas $z_0, z_1, z_2 \in [0, 1]$:

$$z(x, y) = \alpha z_0 + \beta z_1 + \gamma z_2$$

Dado que la matriz de proyección perspectiva transforma $1/z_{\text{vista}}$ en una función afín en espacio de pantalla, la profundidad proyectada $z_{\text{NDC}}$ mapeada a `[0, 1]` puede interpolarse linealmente en pantalla para la prueba de profundidad.

Regla de aceptación en el índice `idx = fb.pixelIndex(x, y)`:

1. Verificar rango: $0.0 \le z \le 1.0$.
2. Comparar contra el búfer actual: si `z < fb.depth[idx]`, el fragmento es visible.
3. Escribir `fb.depth[idx] = z` y `fb.color[idx] = colorFinal`.

### Convivencia con *billboards* y transparencia

Los *sprites* 2D (*billboards*) definidos en [[GDD by MaxAl]] utilizan *alpha testing* (píxeles totalmente transparentes u opacos). Para evitar que el fondo transparente de un *sprite* sobrescriba el *Z-Buffer* y oculte objetos detrás:

- Se evalúa el canal alfa de la textura **antes** de actualizar `fb.depth[idx]`.
- Si `texel.a < umbral` (por ejemplo, `texel.a == 0`), el fragmento se descarta sin escribir ni en `color` ni en `depth`.

---

# 4. Mapeo UV de texturas, iluminación básica y *pipeline* de dibujo

## 4.1. Mapeo UV con corrección de perspectiva

Interpolar las coordenadas de textura $(u, v)$ de forma lineal en espacio de pantalla genera distorsión visible cuando un triángulo se inclina respecto a la cámara (*affine texture mapping*). Para mantener la perspectiva correcta, cada vértice proyectado conserva $q_i = 1 / w_i$ (donde $w_i$ es la componente homogénea en espacio *clip* antes de la división perspectiva).

Durante la rasterización se interpolan linealmente las cantidades divididas por $w$:

$$q = \alpha \frac{1}{w_0} + \beta \frac{1}{w_1} + \gamma \frac{1}{w_2}$$

$$u = \frac{\alpha \frac{u_0}{w_0} + \beta \frac{u_1}{w_1} + \gamma \frac{u_2}{w_2}}{q}, \qquad v = \frac{\alpha \frac{v_0}{w_0} + \beta \frac{v_1}{w_1} + \gamma \frac{v_2}{w_2}}{q}$$

### Muestreo de textura en CPU

Para mantener la estética *pixel art* / DOOM y reducir el coste por píxel en CPU, se propone muestreo por **vecino más cercano (*nearest-neighbor*)**:

$$t_x = \text{clamp}\left(\lfloor u \cdot W_{\text{tex}} \rfloor,\ 0,\ W_{\text{tex}} - 1\right), \qquad t_y = \text{clamp}\left(\lfloor (1 - v) \cdot H_{\text{tex}} \rfloor,\ 0,\ H_{\text{tex}} - 1\right)$$

*(La inversión `1 - v` depende de la convención UV de los `.obj` exportados y los *sprites* cargados; debe validarse con una textura de prueba asimétrica).*

## 4.2. Iluminación básica

El GDD establece mallas *low-poly* (nave y asteroides de 80 triángulos con normales planas). Un modelo de iluminación **ambiental + difusa (Lambert)** aporta volumen y legibilidad espacial con bajo coste en CPU:

$$I = \text{clamp}\left(k_a + k_d \cdot \max\left(0,\ \hat{n} \cdot \hat{l}\right),\ 0.0,\ 1.0\right)$$

Donde:
- $\hat{n}$ es la normal unitaria de la superficie en espacio mundo (recalculada o transformada sin deformar su perpendicularidad).
- $\hat{l}$ es la dirección unitaria hacia la fuente de luz direccional.
- $k_a$ es la intensidad ambiental mínima (evita caras completamente negras) y $k_d$ es el peso difuso.
- El color final del píxel modula el color base o *texel* por $I$: $C_{\text{final}} = (r \cdot I,\ g \cdot I,\ b \cdot I,\ a)$.

- **Sombreado plano (*flat shading*):** Se calcula una sola intensidad $I$ por triángulo usando la normal de la cara (ideal para asteroides *low-poly* de `AsteroidGenerator` y muy rápido en CPU).
- **Sombreado suave (Gouraud / Phong básico, opcional):** Interpola intensidades o normales por vértice cuando un modelo requiera superficies suavizadas.

## 4.3. *Pipeline* de dibujo completo

Flujo por fotograma dentro del motor:

1. **Limpieza:** `fb.clear(colorFondo, 1.0f)`.
2. **Transformación por objeto (`ast::Mesh`):** Calcular $MVP = P \cdot V \cdot M$ una vez por entidad (con matrices *row-major* y vectores columna).
3. **Procesamiento de vértices:** Transformar cada vértice de `mesh.vertices` a espacio *clip* ($v_{\text{clip}} = MVP \cdot (x, y, z, 1)^T$) y llevar su normal a espacio mundo.
4. **Recorte (*clipping*):** Delegar al módulo `math/` el recorte contra el plano cercano (y *frustum*) antes de dividir por $w$, evitando vértices con $w \le 0$.
5. **División perspectiva y *viewport*:** Obtener coordenadas normalizadas $(x/w, y/w, z/w)$, mapear $x, y$ a píxeles `[0, width) × [0, height)` con `(0, 0)` arriba a la izquierda, mapear $z$ a `[0, 1]` y almacenar `invW = 1 / w`.
6. **Descarte de caras traseras (*back-face culling*):** Omitir triángulos orientados de espaldas a la cámara.
7. **Rasterización + Z-Buffer + Sombreado/UV:** Recorrer el *bounding box*, evaluar baricéntricas, pasar prueba `z < fb.depth[idx]`, muestrear textura (si aplica), aplicar luz y escribir `ast::Color`.
8. **Líneas 3D y *billboards*:** Dibujar barreras/depuración y proyectar *billboards* como 2 triángulos con *alpha testing* respetando el mismo *Z-Buffer*.
9. **Salida:** `core/` dibuja el HUD 2D (capa de `systems/`) y vuelca `fb.color.data()` a pantalla con Raylib.

---

# 5. Propuesta de estructuras y funciones en C++20

Las siguientes interfaces son una **propuesta de diseño** para `asteroids/src/render/` (no implementadas aún), construidas exclusivamente sobre `namespace ast` y las cabeceras existentes en `asteroids/src/math/`, `asteroids/src/geometry/mesh.hpp` y `asteroids/src/render/framebuffer.hpp`:

```cpp
#pragma once
#include <cstdint>
#include <vector>
#include "geometry/mesh.hpp"
#include "math/mat4.hpp"
#include "math/vec.hpp"
#include "render/framebuffer.hpp"

namespace ast {

struct Texture {
    int width = 0;
    int height = 0;
    std::vector<Color> pixels; // RGBA8888, row-major (y * width + x)

    Color sampleNearest(float u, float v) const;
};

struct ScreenVertex {
    float x = 0.0f;     // Coordenada de pantalla [0, width)
    float y = 0.0f;     // Coordenada de pantalla [0, height)
    float z = 1.0f;     // Profundidad normalizada [0, 1] para Z-Buffer
    float invW = 1.0f;  // 1 / w_clip para correccion de perspectiva
    Vec3 normal{};      // Normal en espacio mundo
    Vec2 uv{};          // Coordenadas de textura
};

struct DirectionalLight {
    Vec3 direction{0.0f, -1.0f, 1.0f}; // Hacia la fuente de luz (unitaria)
    float ambient = 0.2f;
    float diffuse = 0.8f;
};

struct RenderMaterial {
    Color baseColor{200, 200, 200, 255};
    const Texture* texture = nullptr; // nullptr = color solido
    bool wireframe = false;
    bool alphaTest = false;
    std::uint8_t alphaCutoff = 128;
};

// Primitivas de dibujo
void drawLineDDA(Framebuffer& fb, int x0, int y0, int x1, int y1, Color color);
void drawLineBresenham(Framebuffer& fb, int x0, int y0, int x1, int y1, Color color);

void rasterizeTriangle(
    Framebuffer& fb,
    const ScreenVertex& v0,
    const ScreenVertex& v1,
    const ScreenVertex& v2,
    const RenderMaterial& material,
    const DirectionalLight& light
);

// Pipeline de malla 3D
void renderMesh(
    Framebuffer& fb,
    const Mesh& mesh,
    const Mat4& model,
    const Mat4& view,
    const Mat4& projection,
    const RenderMaterial& material,
    const DirectionalLight& light
);

} // namespace ast
```

---

# 6. Integración con otros módulos

| Módulo | Qué recibe `render/` | Qué entrega `render/` |
| :--- | :--- | :--- |
| `asteroids/src/math/` | `Vec2/3/4`, `Mat4`, proyección perspectiva, cámara y resultado del *clipping* | Coordenadas de pantalla y uso consistente de `invW` y profundidad `[0, 1]` |
| `asteroids/src/geometry/` | `ast::Mesh` (`vertices`, `indices` múltiplos de 3, normales unitarias CCW y UVs) | Representación visual sólida, sombreada o texturizada en pantalla |
| `asteroids/src/systems/` | Entidades *billboard* (posición 3D, escala, textura/región UV) | Dibujo de *billboards* con *alpha testing* respetando el *Z-Buffer* |
| `asteroids/src/core/` | Instancia de `ast::Framebuffer` ya redimensionada y limpiada | Búfer `Framebuffer::color` listo para volcar con `UpdateTexture` en Raylib |

---

# 7. Dificultades técnicas, alternativas y criterios de validación

| Dificultad técnica | Causa probable | Alternativa / solución |
| :--- | :--- | :--- |
| Grietas de 1 píxel o doble pintado entre triángulos adyacentes | Evaluar bordes solo con $\ge 0$ sin regla de desempate | Aplicar la regla *top-left* en las funciones de arista para asignar cada borde compartido a un único triángulo |
| Texturas dobladas o onduladas al rotar la cámara | Interpolación afín de `(u, v)` en pantalla | Interpolar `u * invW`, `v * invW` e `invW`, y dividir por `invW` interpolado por píxel |
| *Z-fighting* (parpadeo entre superficies cercanas) | Plano `near` demasiado cercano a 0 respecto a `far` | Ajustar `near` y `far` a la escala real del sector y evitar geometría coplanar |
| Objetos desaparecen o se ven al revés | Signo incorrecto en *back-face culling* por inversión de eje `Y` en pantalla | Validar el sentido de enrollado con un cubo de caras de distinto color antes de activar *culling* |
| Fondo de *sprites* tapa asteroides detrás | Escribir en `Framebuffer::depth` antes de comprobar transparencia | Aplicar *alpha testing* antes de actualizar `depth[idx]` y `color[idx]` |
| Caída de FPS en CPU al rasterizar muchos asteroides | Cálculo redundante por píxel (normalizaciones o divisiones innecesarias) | Precalcular derivadas de arista, sombreado plano por triángulo y usar `float` contiguo; medir tiempos reales antes de microoptimizar |

### Casos de validación previstos para la implementación

1. **Líneas (DDA y Bresenham):** Segmentos horizontales, verticales, diagonales en los 8 octantes, líneas de longitud 0 y extremos fuera de los límites del *framebuffer*.
2. **Triángulos:** Triángulos degenerados (área 0), triángulos parcialmente fuera de pantalla y dos triángulos compartiendo diagonal (verificar ausencia de huecos).
3. **Z-Buffer:** Dos triángulos superpuestos dibujados en ambos órdenes (cercano primero y lejano primero) confirmando que siempre prevalece el menor valor `z`.
4. **Primer entregable:** Cubo y malla `.obj` / asteroide procedural rotando sobre el *framebuffer* con relleno sólido, iluminación básica y textura UV sin distorsión perspectiva.

---

# 8. Pendientes por acordar con el equipo

- **Rango de profundidad de `math/`:** Confirmar si la matriz de proyección de `asteroids/src/math/` produce $z_{\text{NDC}} \in [0, 1]$ directamente o $[-1, 1]$ (en cuyo caso el paso *viewport* aplicará $z = 0.5 \cdot z_{\text{NDC}} + 0.5$).
- **Carga de texturas en CPU:** Definir en qué módulo se cargan imágenes desde disco hacia `ast::Texture` (manteniendo Raylib aislado en `asteroids/src/core/`).
- **Estructura de *billboards*:** Acordar con `systems/` los campos exactos del *struct* de *billboard* (posición, ancho/alto en mundo, textura y rectángulo UV para *spritesheets*).

---

# Referencias

- Bresenham, J. E. (1965). Algorithm for computer control of a digital plotter. *IBM Systems Journal*, 4(1), 25–30.
- Foley, J. D., van Dam, A., Feiner, S. K., & Hughes, J. F. (1995). *Computer Graphics: Principles and Practice* (2.ª ed.). Addison-Wesley.
- Hearn, D., & Baker, M. P. (2006). *Gráficos por computadora con OpenGL* (3.ª ed.). Pearson Educación.
- Marschner, S., & Shirley, P. (2021). *Fundamentals of Computer Graphics* (5.ª ed.). A K Peters / CRC Press.
- Pineda, J. (1988). A parallel algorithm for polygon rasterization. *ACM SIGGRAPH Computer Graphics*, 22(4), 17–20.

