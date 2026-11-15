## Fundamentos de representación de mallas 3D

### Representación de geometría tridimensional
Una malla poligonal (_Mesh_) representa la superficie de un objeto tridimensional mediante vértices conectados para formar caras. En nuestro motor se utilizarán principalmente triángulos, por ser la unidad básica de rasterización. Se definieron las siguientes estructuras en C++:
```cpp
struct Vec3 {
    float x, y, z;
};

struct Vertex {
    Vec3 position;
    Vec3 normal;
    float u, v;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
};
```
Cada vértice completo almacena su posición espacial, un vector normal y coordenadas UV. Los índices determinan qué vértices conforman cada triángulo.
### Formato Wavefront OBJ
Se investigó la estructura básica de los archivos `.obj`, identificando sus principales instrucciones:
- `v`: posición tridimensional.
- `vn`: vector normal.
- `vt`: coordenadas de textura.
- `f`: definición de caras mediante referencias a los atributos.
Se implementó una función `exportObj()` que convierte una estructura `Mesh` en un archivo OBJ, verificando previamente la validez de los índices. Como primera prueba se construyó manualmente un cubo de 12 triángulos, exportado e importado correctamente en Blender.
### Comparación de representaciones
Se comparó el OBJ generado con el cubo predeterminado de Blender.

| Atributo       | Blender | Implementación C++ |
| -------------- | ------- | ------------------ |
| Posiciones     | 8       | 24                 |
| Normales       | 6       | 24                 |
| Coordenadas UV | 14      | 24                 |
| Triángulos     | 12      | 12                 |
La diferencia se debe a la reutilización de atributos. OBJ permite referenciar posiciones, normales y UV mediante índices independientes, mientras que nuestra estructura agrupa estos atributos en vértices completos. Varios vértices pueden compartir una misma posición espacial sin representar superficies superpuestas, ya que pueden contener normales o coordenadas UV diferentes.
### Pirámide de C++ a OBJ
La IA hizo el codigo para crear la base de una piramide:
```cpp
Mesh crearPiramideParcial() {
    Mesh malla;

    malla.vertices = {
        // Cuadrado base (z = 0)
        // Posición      Normal       UV
        {{-1,-1,0},     {0,0,1},     0,0}, // 0
        {{ 1,-1,0},     {0,0,1},     1,0}, // 1
        {{ 1, 1,0},     {0,0,1},     1,1}, // 2
        {{-1, 1,0},     {0,0,1},     0,1}, // 3

        // Cara triangular inclinada
        {{-1,-1,0},     {0,-0.8944f,0.4472f}, 0,0},   // 4
        {{ 1,-1,0},     {0,-0.8944f,0.4472f}, 1,0},   // 5
        {{ 0, 0,2},     {0,-0.8944f,0.4472f}, 0.5f,1} // 6
    };

    malla.indices = {
        0, 1, 2,  // Base, triángulo 1
        0, 2, 3,  // Base, triángulo 2
        4, 5, 6   // Cara lateral de la pirámide
    };

    return malla;
}
```
Como se puede ver, tambien creo una cara, la cual se puede ver graficada aqui abajo, la norma de los vertices es la misma de la cara triangular a la que referencian. En este caso se crean los 3 vértices, y la normal se calcula:
$$\vec n=\frac{(V_1-V_0)\times(P-V_0)}{\|(V_1-V_0)\times(P-V_0)\|}$$
Donde P = (0,0,2), V1 = (1,-1,0) y V0 = (-1,-1,0)
```math-plot
{
  "type": "3d",
  "renderStyle": "points",
  "resolution": 50,
  "showIntersections": false,
  "axisMode": "ticks",
  "showAxisNumbers": true,
  "axesEnabled": {
    "x": true,
    "y": true,
    "z": true
  },
  "viewOnly": false,
  "bounds": [
    -2,
    2,
    -2,
    2
  ],
  "camera": {
    "rotX": 0.41,
    "rotZ": 0.98,
    "scale": 87,
    "panX": -40,
    "panY": 20,
    "locked": true
  },
  "items": [
    {
      "type": "piecewise",
      "branches": [
        {
          "equation": "0",
          "condition": "x >= -1 and x <= 1 and y >= -1 and y <= 1"
        }
      ],
      "latex": "\\begin{cases}\n0 & \\text{x >= -1 and x <= 1 and y >= -1 and y <= 1}\n\\end{cases}",
      "color": "#38bdf8",
      "opacity": 0.8,
      "label": "Cuadrado ABCD",
      "visible": true
    },
    {
      "type": "vector",
      "origin": "0, 0, 2",
      "dir": "0, -0.8944, 0.4472",
      "color": "#00e676",
      "label": "P",
      "visible": true
    },
    {
      "type": "vector",
      "origin": "-1, -1, 0",
      "dir": "0, -0.8944, 0.4472",
      "color": "#00e676",
      "label": "v0",
      "visible": true
    },
    {
      "type": "vector",
      "origin": "1,- 1, 0",
      "dir": "0, -0.8944, 0.4472",
      "color": "#00e676",
      "label": "v1",
      "visible": true
    },
    {
      "type": "piecewise",
      "branches": [
        {
          "equation": "z = 2*y+2",
          "condition": "-1 <= y and y <= 0 and y <= x and x <= -y"
        }
      ],
      "latex": "\\begin{cases}\nz = 2*y+2 & \\text{-1 <= y and y <= 0 and y <= x and x <= -y}\n\\end{cases}",
      "color": "#9c27b0",
      "opacity": 1,
      "label": "",
      "visible": true
    }
  ]
}
```
Generalizando, Para una cara triangular definida por tres vértices A, B y C, el vector normal unitario se calcula mediante el producto cruzado de dos aristas:
$$
\hat{\mathbf{n}} =
\frac{(\mathbf{B}-\mathbf{A})\times(\mathbf{C}-\mathbf{A})}
{\left\|(\mathbf{B}-\mathbf{A})\times(\mathbf{C}-\mathbf{A})\right\|}
$$$$
\begin{aligned}
\mathbf{u} &= \mathbf{B}-\mathbf{A}\\
\mathbf{v} &= \mathbf{C}-\mathbf{A}\\[4pt]
\mathbf{n} &= \mathbf{u}\times\mathbf{v}\\
&=
\begin{pmatrix}
u_yv_z-u_zv_y\\
u_zv_x-u_xv_z\\
u_xv_y-u_yv_x
\end{pmatrix}\\[6pt]
\hat{\mathbf{n}} &=
\frac{\mathbf{n}}{\sqrt{n_x^2+n_y^2+n_z^2}}
\end{aligned}
$$
Consideraciones:
- El orden de los vértices determina la dirección de la normal: intercambiar \(B\) y \(C\) invierte su sentido.
- La normal calculada es perpendicular al plano del triángulo.
- Si los tres puntos son colineales o coincidentes, el producto cruzado es cero y no existe una normal unitaria definida.
- Una comprobación matemática útil, si conoces un punto interior \(O\) de la pirámide, es:
$\vec n\cdot(A-O)>0$
Para reforzar el concepto, se decidió hacer las otras dos caras a mano con lo aprendido. Primero definir los vértices de la siguiente cara
```math-plot
{
  "type": "3d",
  "renderStyle": "points",
  "resolution": 50,
  "showIntersections": false,
  "axisMode": "ticks",
  "showAxisNumbers": true,
  "axesEnabled": {
    "x": true,
    "y": true,
    "z": true
  },
  "viewOnly": false,
  "bounds": [
    -2,
    2,
    -2,
    2
  ],
  "camera": {
    "rotX": 0.55,
    "rotZ": -1.02,
    "scale": 81,
    "panX": -40,
    "panY": 20,
    "locked": false
  },
  "items": [
    {
      "type": "piecewise",
      "branches": [
        {
          "equation": "0",
          "condition": "x >= -1 and x <= 1 and y >= -1 and y <= 1"
        }
      ],
      "latex": "\\begin{cases}\n0 & \\text{x >= -1 and x <= 1 and y >= -1 and y <= 1}\n\\end{cases}",
      "color": "#38bdf8",
      "opacity": 0.8,
      "label": "Cuadrado ABCD",
      "visible": true
    },
    {
      "type": "piecewise",
      "branches": [
        {
          "equation": "z = 2*y+2",
          "condition": "-1 <= y and y <= 0 and y <= x and x <= -y"
        }
      ],
      "latex": "\\begin{cases}\nz = 2*y+2 & \\text{-1 <= y and y <= 0 and y <= x and x <= -y}\n\\end{cases}",
      "color": "#9c27b0",
      "opacity": 1,
      "label": "",
      "visible": true
    },
    {
      "type": "point",
      "coords": "1,- 1, 0",
      "color": "#ffffff",
      "label": "V1",
      "visible": true
    },
    {
      "type": "point",
      "coords": "1, 1, 0",
      "color": "#ffffff",
      "label": "V2",
      "visible": true
    },
    {
      "type": "point",
      "coords": "0, 0, 2",
      "color": "#ffffff",
      "label": "P",
      "visible": true
    }
  ]
}
```
Con los vertices definidos solo resta hallar la normal, siguiendo la fórmula anterior:
$$\hat{\mathbf{n}} =
\frac{(\mathbf{B}-\mathbf{A})\times(\mathbf{C}-\mathbf{A})}
{\left\|(\mathbf{B}-\mathbf{A})\times(\mathbf{C}-\mathbf{A})\right\|}$$
$$\hat{\mathbf{n}} =
\frac{((1, 1, 0)-(1,- 1, 0))\times((0, 0, 2)-(1,- 1, 0))}
{\left\|((1, 1, 0)-(1,- 1, 0))\times((0, 0, 2)-(1,- 1, 0)\right\|}$$Operando:
$$
\hat{\mathbf{n}} =
\frac{(0, 2, 0)\times(-1, 1, 2)}
{\left\|(0, 2, 0)\times(-1, 1, 2))\right\|}\newline \newline
\hat{\mathbf{n}} = \frac{(4, 0, 2)}
{\left\|(4, 0, 2)\right\|}\newline \newline
\hat{\mathbf{n}} = (0.8944, 0, 0.4472)
$$
Comprobando:
```math-plot
{
  "type": "3d",
  "renderStyle": "points",
  "resolution": 50,
  "showIntersections": false,
  "axisMode": "ticks",
  "showAxisNumbers": true,
  "axesEnabled": {
    "x": true,
    "y": true,
    "z": true
  },
  "viewOnly": false,
  "bounds": [
    -2,
    2,
    -2,
    2
  ],
  "camera": {
    "rotX": 0.68,
    "rotZ": -1.92,
    "scale": 96,
    "panX": -40,
    "panY": 20,
    "locked": false
  },
  "items": [
    {
      "type": "piecewise",
      "branches": [
        {
          "equation": "0",
          "condition": "x >= -1 and x <= 1 and y >= -1 and y <= 1"
        }
      ],
      "latex": "\\begin{cases}\n0 & \\text{x >= -1 and x <= 1 and y >= -1 and y <= 1}\n\\end{cases}",
      "color": "#38bdf8",
      "opacity": 0.8,
      "label": "Cuadrado ABCD",
      "visible": true
    },
    {
      "type": "piecewise",
      "branches": [
        {
          "equation": "z = 2*y+2",
          "condition": "-1 <= y and y <= 0 and y <= x and x <= -y"
        }
      ],
      "latex": "\\begin{cases}\nz = 2*y+2 & \\text{-1 <= y and y <= 0 and y <= x and x <= -y}\n\\end{cases}",
      "color": "#9c27b0",
      "opacity": 1,
      "label": "",
      "visible": true
    },
    {
      "type": "vector",
      "origin": "1,- 1, 0",
      "dir": "0.8944, 0, 0.4472",
      "color": "#00e676",
      "label": "V1",
      "visible": true
    },
    {
      "type": "vector",
      "origin": "1, 1, 0",
      "dir": "0.8944, 0, 0.4472",
      "color": "#00e676",
      "label": "V2",
      "visible": true
    },
    {
      "type": "vector",
      "origin": "0, 0, 2",
      "dir": "0.8944, 0, 0.4472",
      "color": "#00e676",
      "label": "P",
      "visible": true
    },
    {
      "type": "piecewise",
      "branches": [
        {
          "equation": "z = 2 - 2*x",
          "condition": "-x <= y and y <= x and 0 <= x and x <= 1"
        }
      ],
      "latex": "\\begin{cases}\nz = 2 - 2*x & \\text{-x <= y and y <= x and 0 <= x and x <= 1}\n\\end{cases}",
      "color": "#ffeb3b",
      "opacity": 1,
      "label": "",
      "visible": true
    }
  ]
}
```
Y para hallar la ecuación de su plano se usa la fórmula de un punto y su normal. Dados un punto $A=(x_0,y_0,z_0)$ y un vector normal $\vec n=(a,b,c),$ la ecuación es:
$$\boxed{a(x-x_0)+b(y-y_0)+c(z-z_0)=0}$$
Y reemplazando: $A=(1,-1,0)$ y $\hat{\mathbf n}=(0.8944,0,0.4472)$
$0.8944(x-1)+0(y+1)+0.4472(z-0)=0$
Dividiendo entre $(0.4472)$: $2(x-1)+z=0$
Por tanto, la ecuación del plano es: $\boxed{2x+z-2=0}$
O, despejando$(z)$: $\boxed{z=2-2x}$
Por lo tanto, podemos comprobar que esta forma de trabajar es correcta, y la trasladaremos a código. Las siguientes dos caras serán generadas con IA para ahorrar trabajo.
```cpp

Mesh crearPiramideParcial() {
    Mesh malla;

    malla.vertices = {
        // BASE: z = 0
        // Posición       Normal         UV
        {{-1,-1,0},      {0,0,-1},      0,0},   // 0
        {{ 1,-1,0},      {0,0,-1},      1,0},   // 1
        {{ 1, 1,0},      {0,0,-1},      1,1},   // 2
        {{-1, 1,0},      {0,0,-1},      0,1},   // 3

        // CARA 1: Frontal (y negativo)
        // z = 2y + 2
        {{-1,-1,0}, {0,-0.8944f,0.4472f}, 0,0},   // 4
        {{ 1,-1,0}, {0,-0.8944f,0.4472f}, 1,0},   // 5
        {{ 0, 0,2}, {0,-0.8944f,0.4472f}, 0.5f,1}, // 6

        // CARA 2: Derecha (x positivo)
        // z = 2 - 2x
        {{ 1,-1,0}, {0.8944f,0,0.4472f}, 0,0},    // 7
        {{ 1, 1,0}, {0.8944f,0,0.4472f}, 1,0},    // 8
        {{ 0, 0,2}, {0.8944f,0,0.4472f}, 0.5f,1}, // 9

        // CARA 3: Posterior (y positivo)
        // z = 2 - 2y
        {{ 1, 1,0}, {0,0.8944f,0.4472f}, 0,0},    // 10
        {{-1, 1,0}, {0,0.8944f,0.4472f}, 1,0},    // 11
        {{ 0, 0,2}, {0,0.8944f,0.4472f}, 0.5f,1}, // 12

        // CARA 4: Izquierda (x negativo)
        // z = 2 + 2x
        {{-1, 1,0}, {-0.8944f,0,0.4472f}, 0,0},    // 13
        {{-1,-1,0}, {-0.8944f,0,0.4472f}, 1,0},    // 14
        {{ 0, 0,2}, {-0.8944f,0,0.4472f}, 0.5f,1}  // 15
    };

    malla.indices = {
        0, 2, 1,  // Base, triángulo 1
        0, 3, 2,  // Base, triángulo 2

        4, 5, 6,     // Frontal
        7, 8, 9,     // Derecha
        10, 11, 12,  // Posterior
        13, 14, 15   // Izquierda
    };

    return malla;
}
```
Observación de la IA:
>*Una corrección importante: cambié la normal de la base de `(0,0,1)` a `(0,0,-1)` y también invertí el orden de sus índices. Como ahora tenemos una pirámide cerrada, todas las normales deben apuntar hacia el exterior.*

Lo que demuestra que hay que tener cuidado con el sentido de las normales, y siempre priorizar se dibujen hacia fuera. Con ello aclarado, y con el código implementado, arroja lo siguiente:
```obj
# Exportado manualmente desde C++
o MallaManual
v -1.000000 -1.000000 0.000000
v 1.000000 -1.000000 0.000000
v 1.000000 1.000000 0.000000
v -1.000000 1.000000 0.000000
v -1.000000 -1.000000 0.000000
v 1.000000 -1.000000 0.000000
v 0.000000 0.000000 2.000000
v 1.000000 -1.000000 0.000000
v 1.000000 1.000000 0.000000
v 0.000000 0.000000 2.000000
v 1.000000 1.000000 0.000000
v -1.000000 1.000000 0.000000
v 0.000000 0.000000 2.000000
v -1.000000 1.000000 0.000000
v -1.000000 -1.000000 0.000000
v 0.000000 0.000000 2.000000
vn 0.000000 0.000000 -1.000000
vn 0.000000 0.000000 -1.000000
vn 0.000000 0.000000 -1.000000
vn 0.000000 0.000000 -1.000000
vn 0.000000 -0.894400 0.447200
vn 0.000000 -0.894400 0.447200
vn 0.000000 -0.894400 0.447200
vn 0.894400 0.000000 0.447200
vn 0.894400 0.000000 0.447200
vn 0.894400 0.000000 0.447200
vn 0.000000 0.894400 0.447200
vn 0.000000 0.894400 0.447200
vn 0.000000 0.894400 0.447200
vn -0.894400 0.000000 0.447200
vn -0.894400 0.000000 0.447200
vn -0.894400 0.000000 0.447200
vt 0.000000 0.000000
vt 1.000000 0.000000
vt 1.000000 1.000000
vt 0.000000 1.000000
vt 0.000000 0.000000
vt 1.000000 0.000000
vt 0.500000 1.000000
vt 0.000000 0.000000
vt 1.000000 0.000000
vt 0.500000 1.000000
vt 0.000000 0.000000
vt 1.000000 0.000000
vt 0.500000 1.000000
vt 0.000000 0.000000
vt 1.000000 0.000000
vt 0.500000 1.000000
f 1/1/1 3/3/3 2/2/2
f 1/1/1 4/4/4 3/3/3
f 5/5/5 6/6/6 7/7/7
f 8/8/8 9/9/9 10/10/10
f 11/11/11 12/12/12 13/13/13
f 14/14/14 15/15/15 16/16/16
```
Y se procede a importar a Blender
![[Pasted image 20261108192019.png|390]]
Con estas configuraciones, avanzando en X con eje superior en Y (por que de lo contrario la orientación sera errónea), da este resultado:
![[Pasted image 20261108192138.png|512]]
Como se puede ver, una piramide totalmente cerrada, simétrica y con sus vértices en su lugar.
## Implementación algorítmica para crear mallas a partir de triángulos
Para este paso, se plantea que a partir de 3 puntos, una función sea capaz de añadirlos a una malla por referencia y así evitar crear los objetos y añadirlos manualmente.
```cpp
void agregarTriangulo(
    Mesh& malla,
    Vec3 A,
    Vec3 B,
    Vec3 C
);
```
Esta función lo que hará será calcular los vectores $B-A$ y $C-A$, su producto cruz, normalizará el resultado, creará los 3 vértices con su normal calculada y coordenadas para su uv, y añadirá esos vértices al arreglo de la malla que se le proporciona. Para este paso, se usará un agente de IA. Y este fue el resultado:
```cpp
inline bool agregarTriangulo(Mesh& malla, Vec3 A, Vec3 B, Vec3 C) {
	// Usa double para evitar desbordamientos al operar con coordenadas float.
	const double abX = double(B.x) - A.x;
	const double abY = double(B.y) - A.y;
	const double abZ = double(B.z) - A.z;
	const double acX = double(C.x) - A.x;
	const double acY = double(C.y) - A.y;
	const double acZ = double(C.z) - A.z;
	
	const double nx = abY * acZ - abZ * acY;
	const double ny = abZ * acX - abX * acZ;
	const double nz = abX * acY - abY * acX;
	const double longitud = std::hypot(nx, ny, nz);
	
	if (!std::isfinite(longitud) || longitud == 0.0) {
		return false;
	}
	
	if (malla.vertices.size() > std::numeric_limits<unsigned int>::max() - 2) {
		throw std::length_error("Demasiados vertices para los indices de Mesh");
	}
	
	const auto inicio = static_cast<unsigned int>(malla.vertices.size());
	const Vec3 normal{float(nx / longitud), float(ny / longitud), float(nz / longitud)};
	
	// Tres vertices propios permiten normales planas y UV locales por triangulo.
	
	malla.vertices.reserve(malla.vertices.size() + 3);
	malla.indices.reserve(malla.indices.size() + 3);
	malla.vertices.insert(malla.vertices.end(), {
		{A, normal, 0.0f, 0.0f},
		{B, normal, 1.0f, 0.0f},
		{C, normal, 0.5f, 1.0f},
	});
	malla.indices.insert(malla.indices.end(), {inicio, inicio + 1, inicio + 2});
	return true;
}
```
Esta función hace que la implementación se haga mucho más cómoda, puesto que ahora se trabaría así:
```cpp
Mesh crearPiramideParcial() {
	Mesh malla;
	const Vec3 A{-1, -1, 0};
	const Vec3 B{ 1, -1, 0};
	const Vec3 C{ 1, 1, 0};
	const Vec3 D{-1, 1, 0};
	const Vec3 cima{0, 0, 2};
	
	// Base: orden horario visto desde arriba para apuntar hacia -Z.
	agregarTriangulo(malla, A, C, B);
	agregarTriangulo(malla, A, D, C);
	
	// Caras laterales con normales hacia el exterior.
	agregarTriangulo(malla, A, B, cima); // Frontal
	agregarTriangulo(malla, B, C, cima); // Derecha
	agregarTriangulo(malla, C, D, cima); // Posterior
	agregarTriangulo(malla, D, A, cima); // Izquierda
	
	return malla;
}
```
