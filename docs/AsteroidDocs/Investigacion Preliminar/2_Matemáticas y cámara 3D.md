## Matemáticas y cámaras 3D

## 1. Fundamento: cómo funciona esta área

## 1.1 Idea general

Un objeto 3D es una lista de vértices (puntos con coordenadas x, y, z) conectados formando triángulos. Para mostrarlo en una pantalla de píxeles hay que responder tres preguntas: dónde está el objeto en el mundo del juego, desde dónde y hacia dónde se mira, y cómo se ve en perspectiva (más pequeño cuanto más lejos).

## 1.2 Los espacios de coordenadas

Cada vértice atraviesa una cadena de sistemas de coordenadas. Pasar de uno a otro equivale a multiplicar por una matriz 4×4:

| Local modelo | Mundo global | Cámara vista | Clip x,y,z,w | NDC ÷ w | Pantalla píxeles |
| --- | --- | --- | --- | --- | --- |
|   | ↑ Model | ↑ View | ↑ Projection | ↑ Div. w | ↑ Viewport |

- Espacio local (modelo): coordenadas del vértice tal como las guarda el modelo, con el origen en el centro del objeto. Un asteroide siempre se define alrededor de (0,0,0), sin importar dónde esté en el juego.

- Espacio mundo (global): posición real en la escena. Se obtiene aplicando al modelo su escala, rotación y traslación (matriz Model).

- Espacio cámara (vista): el mundo visto desde la cámara, que queda en el origen mirando hacia un eje fijo (matriz View).

- Espacio clip: resultado de aplicar la matriz de proyección en perspectiva. Aquí se decide qué está dentro o fuera del campo de visión y se hace el recorte.

- NDC y pantalla: tras dividir entre w se obtienen coordenadas normalizadas (-1 a 1) y finalmente píxeles (matriz/función Viewport).

## 1.3 Coordenadas homogéneas

Para poder representar la traslación como una multiplicación de matrices, cada punto se escribe con cuatro componentes (x, y, z, w). Los puntos llevan w = 1 y las direcciones (vectores) llevan w = 0, de modo que las direcciones no se ven afectadas por la traslación. Con esto, todas las transformaciones (mover, rotar, escalar, ver y proyectar) se pueden combinar en una sola matriz.

## 1.4 Proyección en perspectiva

La perspectiva se basa en semejanza de triángulos: un punto situado a distancia z de la cámara aparece en la pantalla a una distancia proporcional a 1/z del centro. Si d es la distancia entre el ojo y el plano de proyección:


En la práctica se usa una matriz de proyección definida por el campo de visión (FOV), la relación de aspecto y los planos cercano (near) y lejano (far). La matriz deja z en w, y la división posterior entre w produce el efecto de que lo lejano se ve pequeño.

## 1.5 Clipping

El clipping consiste en descartar o recortar la geometría que queda fuera del volumen visible (frustum). Es indispensable para los triángulos que cruzan el plano cercano o están detrás de la cámara: si w ≤ 0, la división de perspectiva produce valores invertidos o infinitos y el dibujo se rompe. Un vértice está dentro del volumen visible en espacio clip cuando se cumple -w ≤ x ≤ w, -w ≤ y ≤ w y 0 ≤ z ≤ w (o -w ≤ z ≤ w, según la convención).

## 2. Algoritmos a implementar

| Algoritmo | Descripción y matemática necesaria |
| --- | --- |
|   | Operaciones con vectores Suma, resta, producto por escalar, longitud, normalización, producto punto (ángulos, proyecciones, iluminación) y producto cruz (normales, ejes de cámara). Interpolación lineal (lerp). |
| Matrices 4×4 | Identidad, multiplicación, transpuesta, aplicación a vectores homogéneos e inversa de matrices afines (necesaria para la vista). |
| Matrices de transformación | Traslación, escala y rotaciones en X, Y, Z. Composición M = T · R · S (el orden importa: no es conmutativa). |
| Cambio local → mundo | Construir la matriz Model de cada entidad (asteroide, nave, proyectiles) desde posición, rotación y escala. |
| Cámara y LookAt | Calcular los ejes forward, right y up con productos cruz normalizados y armar la matriz View. Control de yaw y pitch. |
|   | Proyección en perspectiva Construir la matriz a partir de FOV, aspecto, near y far. División por w y transformación de viewport a píxeles. |
|   | Clipping contra plano near Recortar triángulos que cruzan el plano cercano, interpolando los vértices nuevos (posición, normal, UV). |
| Clipping contra el frustum (Sutherland–Hodgman) | Recorte polígono contra los 6 planos del volumen visible. Puede generar hasta 2 triángulos por cada triángulo recortado. |


| Algoritmo | Descripción y matemática necesaria |
| --- | --- |
| Frustum culling por esferas | Descartar objetos completos (asteroides) comparando su esfera envolvente contra los planos del frustum, antes de procesar sus vértices. |
| Rotación por cuaterniones (opcional) | Evitar el bloqueo de cardán y suavizar giros con interpolación esférica (slerp). |

## 2.1 Fórmulas clave

Producto punto y producto cruz: el punto da el coseno del ángulo entre dos vectores (a·b = |a||b|cos θ); el cruz da un vector perpendicular a ambos, útil para las normales y para construir los ejes de la cámara.

Rotación alrededor de Y (la más usada en un juego de nave):

Matriz de perspectiva (cámara mirando hacia -Z, sistema de mano derecha), con f = 1 / tan(FOV/2):

```
| f/aspect 0 0 0 |
| 0 f 0 0 |
| 0 0 (far+near)/(near-far) 2*far*near/(near-far) |
| 0 0 -1 0 |
```

Transformación de viewport (el eje Y de la pantalla crece hacia abajo):

## 2.2 Pseudocódigo de los algoritmos principales

Transformar un vértice de local a pantalla:

```
funcion transformarVertice(vLocal, model, view, proj, ancho, alto):
vClip = proj * view * model * Vec4(vLocal, 1)
retornar vClip // el clipping se hace ANTES de dividir
funcion clipAPantalla(vClip, ancho, alto):
invW = 1 / vClip.w
ndc = (vClip.x*invW, vClip.y*invW, vClip.z*invW)
px = (ndc.x + 1) / 2 * ancho
py = (1 - ndc.y) / 2 * alto
retornar (px, py, ndc.z, invW) // guardar 1/w para el texturizado
```


## Matriz LookAt:

```
funcion lookAt(pos, objetivo, arriba):
forward = normalizar(objetivo - pos)
right = normalizar(cruz(forward, arriba))
up = cruz(right, forward)
// Matriz View = rotacion transpuesta * traslacion negativa
V = identidad()
V.fila0 = ( right.x, right.y, right.z, -punto(right, pos) )
V.fila1 = ( up.x, up.y, up.z, -punto(up, pos) )
V.fila2 = (-forward.x, -forward.y, -forward.z, punto(forward, pos) )
retornar V
```

## Clipping de un triángulo contra el plano near (en espacio clip):

```
funcion clipTrianguloNear(v0, v1, v2) -> lista de triangulos:
// un vertice esta dentro si v.z >= -v.w (convencion OpenGL)
dentro = [], fuera = []
para cada v en (v0, v1, v2): clasificar(v)
si dentro.vacio(): retornar [] // descartar
si fuera.vacio(): retornar [(v0,v1,v2)] // sin cambios
para cada arista (a, b) que cruza el plano:
t = distancia(a) / (distancia(a) - distancia(b))
nuevo = lerp(a, b, t) // posicion, normal, uv, color
// 1 vertice dentro -> 1 triangulo nuevo
// 2 vertices dentro -> 2 triangulos (un cuadrilatero)
retornar triangulos_resultantes
```

## Cámara en tercera persona que sigue a la nave:

```
funcion actualizarCamaraSeguimiento(camara, nave, dt):
destino = nave.pos - nave.forward * distancia + nave.up * altura
camara.pos = lerp(camara.pos, destino, 1 - exp(-suavizado * dt))
camara.view = lookAt(camara.pos, nave.pos + nave.forward*adelanto,
nave.up)
```


## 3. Implementación: propuesta de clases, estructuras y funciones en C++

Se propone un espacio de nombres math para el núcleo matemático (sin dependencias de otros módulos) y un conjunto reducido de clases para la cámara y el recorte. Todo el código matemático debe ser independiente del dibujado, de modo que se pueda probar por separado.

## 3.1 Estructuras matemáticas básicas

```
namespace math {
struct Vec2 { float x, y; };
struct Vec3 {
float x, y, z;
// operadores +, -, * (escalar), longitud(), normalizado()
static float dot(const Vec3&, const Vec3&);
static Vec3 cross(const Vec3&, const Vec3&);
static Vec3 lerp(const Vec3&, const Vec3&, float t);
};
struct Vec4 {
float x, y, z, w;
Vec4(const Vec3& v, float w);
};
struct Mat4 {
float m[4][4]; // convencion documentada: fila-
mayor
static Mat4 identidad();
static Mat4 traslacion(const Vec3& t);
static Mat4 escala(const Vec3& s);
static Mat4 rotacionX(float rad);
static Mat4 rotacionY(float rad);
static Mat4 rotacionZ(float rad);
static Mat4 lookAt(Vec3 pos, Vec3 objetivo, Vec3 arriba);
static Mat4 perspectiva(float fovRad, float aspecto, float near, float
far);
Mat4 operator*(const Mat4&) const;
Vec4 operator*(const Vec4&) const;
```


```
Mat4 transpuesta() const;
Mat4 inversaAfin() const;
};
} // namespace math
```

## 3.2 Transform (de local a mundo)

```
struct Transform {
Vec3 posicion{0,0,0};
Vec3 rotacion{0,0,0}; // radianes: pitch, yaw, roll
Vec3 escala{1,1,1};
Mat4 aMatriz() const; // T * Rz * Ry * Rx * S
Vec3 forward() const; // eje local -Z llevado a mundo
Vec3 right() const;
Vec3 up() const;
};
```

## 3.3 Cámara

```
class Camera {
public:
Camera(float fovGrados, float aspecto, float near, float far);
void setPosicion(const Vec3&);
void setOrientacion(float yaw, float pitch); // limitar pitch a ±89°
void mirarA(const Vec3& objetivo);
void rotar(float dYaw, float dPitch); // entrada del mouse
void mover(const Vec3& deltaLocal); // teclado
void seguir(const Transform& objetivo, float dt);
const Mat4& view() const; // se recalcula solo si cambio (dirty
flag)
const Mat4& proyeccion() const;
Mat4 viewProj() const;
Vec3 forward() const; Vec3 right() const; Vec3 up() const;
```


```
Frustum frustum() const; // 6 planos para culling
private:
Vec3 pos_; float yaw_, pitch_;
float fov_, aspecto_, near_, far_;
mutable Mat4 view_, proy_; mutable bool sucia_;
};
```

## 3.4 Clipping y proyección

```
struct VerticeClip { // lo que sale del vertex stage
Vec4 pos; // espacio clip
Vec3 normal; // ya en espacio mundo
Vec2 uv;
};
struct VerticePantalla { // lo que recibe el rasterizador
float x, y; // pixeles
float z; // profundidad NDC (para Z-buffer)
float invW; // 1/w (texturas con correccion de
perspectiva)
Vec3 normal; Vec2 uv;
};
struct Plano { Vec3 n; float d; float distancia(const Vec3&) const; };
struct Frustum { Plano p[6]; bool contieneEsfera(Vec3 c, float r) const; };
namespace Clipper {
int recortarTriangulo(const VerticeClip in[3], VerticeClip out[], //
hasta 2+ tris
/* planos activos */);
}
VerticePantalla aPantalla(const VerticeClip&, int ancho, int alto);
bool caraTrasera(const VerticePantalla&, const VerticePantalla&, const
VerticePantalla&);
```


## 3.5 Flujo por cuadro (pseudocódigo)

```
// Una vez por cuadro, en la etapa de render
camara.actualizar(dt)
vp = camara.viewProj()
frustum = camara.frustum()
para cada entidad en escena:
si no frustum.contieneEsfera(entidad.centro, entidad.radio): continuar
mvp = vp * entidad.transform.aMatriz() // una vez por objeto
para cada triangulo de entidad.malla:
vc[3] = { mvp * v para cada vertice }
triangulosRecortados = Clipper.recortarTriangulo(vc)
para cada tri en triangulosRecortados:
vp3 = aPantalla(tri)
si no caraTrasera(vp3): rasterizador.dibujar(vp3) // modulo de
Daniel
```

Buenas prácticas propuestas: usar float en todo el motor, dejar los operadores como funciones en línea (inline) para facilitar la optimización, y escribir pruebas unitarias con valores conocidos (por ejemplo, rotar (1,0,0) 90° alrededor de Y debe dar (0,0,-1)).

## Posibles Dificultades

| Problema técnico | Causa y consecuencia | Alternativa de solución |
| --- | --- | --- |
| Vértices detrás de la cámara (w ≤ 0) | La división entre w invierte o rompe la imagen; aparecen triángulos gigantes o deformados. | Hacer clipping contra el plano near en espacio clip, antes de dividir entre w. Como mínimo, descartar triángulos completamente detrás de la cámara. |


| Problema técnico | Causa y consecuencia | Alternativa de solución |
| --- | --- | --- |
| Convenciones de matrices distintas | Mezclar fila-mayor con columna-mayor o mano izquierda con derecha produce imágenes espejadas o invertidas. | Documentar el contrato de convenciones (sección 4.1) y validar con pruebas unitarias y una escena de prueba con ejes de colores. |
| Bloqueo de cardán (gimbal lock) | Con ángulos de Euler, ciertas orientaciones pierden un grado de libertad y la cámara o la nave se traba. | Limitar el pitch a ±89° en la cámara; para la nave, usar cuaterniones o acumular la orientación en una matriz. |
| Deriva numérica de las rotaciones | Al acumular rotaciones cuadro a cuadro, los ejes dejan de ser perpendiculares y la imagen se deforma. | Reortonormalizar la base (Gram- Schmidt) cada cierto número de cuadros o normalizar el cuaternión. |
| Precisión del Z-buffer | Un near muy pequeño y un far muy grande hacen que objetos lejanos se “peleen” por la profundidad (z-fighting). | Usar near ≈ 0.1 y far acotado; almacenar 1/w o profundidad lineal; ajustar los planos al tamaño real de la escena. |
| Texturas deformadas por la perspectiva | Interpolar uv linealmente en pantalla genera distorsión. | Entregar 1/w por vértice y que el rasterizador interpole uv/w y 1/w (corrección de perspectiva). |
| Normales con escala no uniforme | Multiplicar la normal por la matriz Model cambia su dirección y arruina la iluminación. | Usar la matriz normal (inversa transpuesta de la parte 3×3) o limitar el juego a escalas uniformes. |
| Costo de multiplicar matrices por vértice | En un renderizador por software, miles de triángulos por cuadro pueden bajar los FPS. | Precalcular MVP una vez por objeto, hacer frustum culling por esfera, y mantener Vec3/Mat4 simples e inline. Medir con un profiler antes de optimizar. |
| Aumento de triángulos tras el clipping | Un triángulo recortado puede dar hasta dos o más triángulos; el buffer de salida se desborda. | Reservar buffers de tamaño fijo con margen (por ejemplo, 4 triángulos por triángulo de entrada). |
| Depuración difícil | Los errores matemáticos se ven como imágenes incorrectas sin pista del origen. | Crear escenas de prueba (cubo, ejes, cuadrícula), comparar con valores calculados a mano o con una librería como GLM, y registrar matrices por consola. |

## Referencias:

Hearn, D. y Baker, M. P., “Gráficos por computadora con OpenGL”, Pearson (edición en español).

Scratchapixel, secciones “Perspective and Orthographic Projection Matrix” y “Geometry”

Domingo Martín Perandrés, “Informática Gráfica con OpenGL 4.5”, https://calipso.ugr.es/dmartin/pdfs/teach_books/informatica_grafica_con_opengl45_v1.pdf [URL 🔗](https://calipso.ugr.es/dmartin/pdfs/teach_books/informatica_grafica_con_opengl45_v1.pdf)
