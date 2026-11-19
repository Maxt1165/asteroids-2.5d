# Documento Técnico de Especificación y Diseño
# Módulo: Sprites, Billboards y Sistemas del Juego
**Proyecto:** Motor Gráfico 3D — Videojuego *Asteroids*  
**Responsable:** Rivas Silupu Cristhian Gabriel 
**Área Asignada:** Entidades, Cinemática, Billboarding y Colisiones  

---

## 1. Fundamento Teórico del Área

El módulo de **Sprites, Billboards y Sistemas del Juego** constituye el nexo interactivo fundamental entre el pipeline de renderizado gráfico de bajo nivel y la experiencia de simulación del usuario. En un simulador espacial como *Asteroids*, la arquitectura técnica debe maximizar el rendimiento visual sin sobrecargar la GPU ni saturar la CPU con cálculos geométricos redundantes.

### 1.1. Representación de Sprites 2D en Espacios Tridimensionales

En computación gráfica, modelar cada elemento menor de la escena mediante mallas poligonales volumétricas tridimensionales completas genera un cuello de botella severo. Cada modelo 3D denso exige almacenar cientos o miles de vértices, procesar transformaciones matriciales $4 \times 4$ (Model-View-Projection), calcular vectores normales e interpolar iluminación por fragmento.

Para elementos volumétricamente simétricos, amorfos o de alta frecuencia de aparición (partículas de propulsión de la nave, proyectiles de energía, explosiones cinéticas, restos de impacto o asteroides lejanos), la técnica estándar de la industria consiste en utilizar **Sprites 2D embebidos en el espacio tridimensional**:
* Un sprite es una textura matricial bidimensional con canales de color y canal alfa para transparencias (RGBA).
* En lugar de mallas densas, la imagen se mapea sobre una superficie elemental denominada **Quad**: un plano compuesto por dos triángulos rectángulos unidos por la hipotenusa, definido por únicamente cuatro vértices en coordenadas de mundo $(X, Y, Z)$ y mapeado mediante coordenadas de textura normalizadas $(U, V) \in [0, 1]^2$.
* Esta formulación reduce el coste de procesamiento en varios órdenes de magnitud: renderizar 100 fragmentos de explosión mediante mallas low-poly implicaría más de 20,000 polígonos; mediante sprites se resuelve con solo 200 triángulos, permitiendo altas tasas de refresco constantes (Ayúcar et al., 2003).

### 1.2. Teoría Óptica y Geométrica del Billboarding

La limitación intrínseca de un quad bidimensional plano reside en su carencia de volumen: al ser observado desde ángulos oblicuos o de perfil, su proyección sobre el plano de visión colapsa en una línea de grosor nulo, destruyendo la ilusión de espacialidad.

La técnica de **Billboarding** (o cartelera dinámica) solventa esta deficiencia recalculando activamente la orientación angular del quad en cada cuadro, forzando a que el vector normal de su superficie apunte en todo instante hacia el punto focal o plano de visión de la cámara virtual (Ayúcar et al., 2003). Se implementan dos variantes formales:

1. **Billboarding Esférico (Viewpoint-Oriented):** El plano rota con total libertad en los tres ejes cartesianos (Pitch, Yaw, Roll), orientándose directamente hacia la posición exacta del observador. Es la técnica indispensable para proyectiles esféricos, destellos y partículas de polvo espacial, pues la textura siempre se exhibe perpendicular a la línea de visión del jugador.
2. **Billboarding Cilíndrico (Axial):** La rotación queda bloqueada a un único eje de giro (habitualmente el eje vertical global $Y$), impidiendo que el objeto sufra inclinaciones verticales anómalas cuando la cámara realiza movimientos pronunciados de cabeceo.

### 1.3. Heads-Up Display (HUD) y Desacoplamiento del Espacio de Pantalla

El piloto de combate espacial requiere supervisar permanentemente parámetros tácticos esenciales (integridad de escudos, munición, puntuación acumulada, retícula de colimación y radar de proximidad). A diferencia de los objetos inmersos en el mundo tridimensional, estos elementos visuales deben mantenerse fijos e inmóviles sobre la pantalla sin verse afectados por la perspectiva de la cámara.

El motor gestiona esta dualidad mediante una separación rigurosa de espacios de coordenadas:
* **Mundo 3D:** Entorno tridimensional gobernado por la cámara sintética mediante transformaciones perspectuales con profundidad variable $Z$.
* **Espacio de Pantalla (Screen Space):** Los elementos del HUD se renderizan directamente sobre las coordenadas discretas de píxeles $(X, Y)$ de la ventana o a través de una matriz de **proyección ortográfica bidimensional**. Al eludir las deformaciones angulares de la perspectiva, los marcadores conservan legibilidad y escala absoluta.
* **Radar Táctico (Mapeo Mundo a Pantalla):** Modernizando la función `dibujarRadar` del bosquejo original, se formula un algoritmo de transformación que proyecta las coordenadas relativas 3D de los asteroides del mundo en un círculo 2D dentro del HUD, rotando los puntos en función del vector frontal de la nave para alertar sobre amenazas fuera del cono de visión directo del piloto.

### 1.4. Lógica de Entidades, Cinemática Discreta y Gestión de Memoria

Siguiendo las pautas de ingeniería de software para motores de juegos formalizadas por Hernández Paez et al. (2018), la gestión dinámica de los actores del juego implementa:
* **Ciclo de Vida Formal:** Cada objeto dinámico transita por fases estandarizadas: Instanciación (Spawn) $\rightarrow$ Actualización Cinemática y Lógica (Update) $\rightarrow$ Evaluación de Colisiones (OnCollision) $\rightarrow$ Renderizado (Draw) $\rightarrow$ Desactivación (Despawn).
* **Cinemática Temporal mediante Integración de Euler:** La traslación de cuerpos en el espacio se calcula en función del tiempo transcurrido exacto entre cuadros ($\Delta t$), garantizando una física determinista e independiente de si el procesador corre a 30 o 144 FPS.
* **Gestión por Object Pooling:** En lugar de asignar y liberar memoria dinámicamente de forma continua (`new` y `delete`) al disparar ráfagas láser o dispersar partículas de explosiones, se reserva un bloque fijo de entidades reutilizables, previniendo la fragmentación del montón (heap) y pausas por recolección de memoria.

---

## 2. Algoritmos y Requisitos Matemáticos

El desarrollo del módulo descansa sobre tres pilares de matemática aplicada: **álgebra lineal ortonormal, geometría analítica de intersección y cinemática diferencial discreta**.

### 2.1. Algoritmo de Billboarding Esférico: Construcción de Base Ortonormal

Para que un quad centrado en el punto espacial $P_{\text{sprite}} = (x_s, y_s, z_s) \in \mathbb{R}^3$ mire de forma continua a la cámara ubicada en $P_{\text{cam}} = (x_c, y_c, z_c) \in \mathbb{R}^3$, se debe deducir una base ortonormal local formada por tres vectores directores unitarios perpendiculares entre sí: $\{\vec{V}_{\text{right}}, \vec{V}_{\text{up}}, \vec{V}_{\text{look}}\}$.

**Deducción Matemática Paso a Paso:**

1. **Vector director de visión normalizado:**
   $$\vec{D} = P_{\text{cam}} - P_{\text{sprite}} = (x_c - x_s, \quad y_c - y_s, \quad z_c - z_s)$$
   $$\|\vec{D}\| = \sqrt{(x_c - x_s)^2 + (y_c - y_s)^2 + (z_c - z_s)^2}$$
   $$\vec{V}_{\text{look}} = \frac{\vec{D}}{\|\vec{D}\|}$$

2. **Vector lateral local mediante Producto Cruz con la vertical global:**
   Tomando el vector de elevación del mundo como $\vec{U}_{\text{mundo}} = (0, 1, 0)$, el vector que define la horizontal del quad se obtiene calculando el producto vectorial entre la vertical global y el vector de visión:
   $$\vec{R}_{\text{raw}} = \vec{U}_{\text{mundo}} \times \vec{V}_{\text{look}} = \det \begin{pmatrix} \mathbf{i} & \mathbf{j} & \mathbf{k} \\ 0 & 1 & 0 \\ V_{\text{look}, x} & V_{\text{look}, y} & V_{\text{look}, z} \end{pmatrix} = (V_{\text{look}, z}, \quad 0, \quad -V_{\text{look}, x})$$
   Normalizando el resultado:
   $$\vec{V}_{\text{right}} = \frac{\vec{R}_{\text{raw}}}{\|\vec{R}_{\text{raw}}\|}$$

3. **Vector vertical local ortonormal:**
   $$\vec{V}_{\text{up}} = \vec{V}_{\text{look}} \times \vec{V}_{\text{right}}$$

4. **Posicionamiento analítico de los cuatro vértices del quad (ancho $w$, alto $h$):**
   $$V_0 = P_{\text{sprite}} - \frac{w}{2}\vec{V}_{\text{right}} - \frac{h}{2}\vec{V}_{\text{up}} \quad \text{(Vértice Inferior Izquierdo, UV: [0, 0])}$$
   $$V_1 = P_{\text{sprite}} + \frac{w}{2}\vec{V}_{\text{right}} - \frac{h}{2}\vec{V}_{\text{up}} \quad \text{(Vértice Inferior Derecho, UV: [1, 0])}$$
   $$V_2 = P_{\text{sprite}} + \frac{w}{2}\vec{V}_{\text{right}} + \frac{h}{2}\vec{V}_{\text{up}} \quad \text{(Vértice Superior Derecho, UV: [1, 1])}$$
   $$V_3 = P_{\text{sprite}} - \frac{w}{2}\vec{V}_{\text{right}} + \frac{h}{2}\vec{V}_{\text{up}} \quad \text{(Vértice Superior Izquierdo, UV: [0, 1])}$$

### 2.2. Algoritmos de Detección de Colisiones Geométricas

Siguiendo los fundamentos de computación gráfica documentados por Jiménez Delgado et al. (2003), se implementan dos algoritmos de complejidad constante $O(1)$:

#### A) Colisión Esfera vs. Esfera con Optimización Cuadrática
Para asteroides, proyectiles y núcleos de partículas:
* Dos esferas $A(C_A, r_A)$ y $B(C_B, r_B)$ colisionan si la distancia euclidiana entre sus centros es menor o igual a la suma de sus radios:
  $$\|C_A - C_B\| \le (r_A + r_B)$$
* **Optimización por omisión de raíz cuadrada:** Dado que el cálculo de $\sqrt{\cdot}$ consume múltiples ciclos de reloj en CPU, se aplica una transformación monotónica comparando las distancias al cuadrado:
  $$(C_{A x} - C_{B x})^2 + (C_{A y} - C_{B y})^2 + (C_{A z} - C_{B z})^2 \le (r_A + r_B)^2$$
  Esta prueba requiere únicamente 3 restas, 3 multiplicaciones, 2 sumas y 1 comparación binaria.

#### B) Colisión Caja vs. Caja Alineada a los Ejes (AABB)
Para la nave y los límites del sector espacial, definida por un mínimo $P_{\min}$ y un máximo $P_{\max}$:
* Se fundamenta en el Teorema del Eje Separador (SAT) en una dimensión. Existe colisión si y solo si los intervalos se traslapan en los tres ejes simultáneamente:
  $$\text{Colisión} = (A.x_{\min} \le B.x_{\max} \land A.x_{\max} \ge B.x_{\min}) \land (A.y_{\min} \le B.y_{\max} \land A.y_{\max} \ge B.y_{\min}) \land (A.z_{\min} \le B.z_{\max} \land A.z_{\max} \ge B.z_{\min})$$

### 2.3. Cinemática de Movimiento (Integración Numérica de Euler)
$$\vec{v}(t + \Delta t) = \vec{v}(t) + \vec{a}(t) \cdot \Delta t$$
$$\vec{p}(t + \Delta t) = \vec{p}(t) + \vec{v}(t + \Delta t) \cdot \Delta t$$
Donde $\vec{p}$ es posición $(X, Y, Z)$, $\vec{v}$ velocidad lineal en $\text{m/s}$, $\vec{a}$ aceleración resultante en $\text{m/s}^2$ y $\Delta t$ el intervalo infinitesimal medido entre cuadros.

---

## 3. Implementación Propuesta en C++ y Pseudocódigo

### 3.1. Estructuras de Datos y Tipos Fundamentales

```cpp
#ifndef SISTEMAS_JUEGO_H
#define SISTEMAS_JUEGO_H

#include <cmath>

struct Vector3D {
    float x, y, z;
    Vector3D operator+(const Vector3D& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vector3D operator-(const Vector3D& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vector3D operator*(float s)           const { return {x * s, y * s, z * s}; }
    float Norma() const { return std::sqrt(x*x + y*y + z*z); }
    Vector3D Normalizado() const {
        float n = Norma();
        return (n > 0.00001f) ? (*this * (1.0f / n)) : Vector3D{0,0,0};
    }
    static Vector3D ProductoCruz(const Vector3D& a, const Vector3D& b) {
        return { a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x };
    }
};

struct EsferaBounding    { Vector3D centro; float radio; };
struct CajaAABBBounding  { Vector3D min;    Vector3D max; };

enum class TipoEntidad {
    JUGADOR, ASTEROIDE_GRANDE, ASTEROIDE_MEDIANO, PROYECTIL_LASER, PARTICULA
};

#endif
```

### 3.2. Clases Principales del Módulo

```cpp
// Clase base abstracta de entidades polimórficas
class Entidad {
protected:
    Vector3D       posicion;
    Vector3D       velocidad;
    Vector3D       aceleracion;
    EsferaBounding colisionador;
    TipoEntidad    categoria;
    float          tiempoVida;
    bool           activa;

public:
    Entidad(Vector3D pos, float rad, TipoEntidad tipo)
        : posicion(pos), velocidad{0,0,0}, aceleracion{0,0,0},
          colisionador{pos, rad}, categoria(tipo), tiempoVida(0.0f), activa(true) {}
    virtual ~Entidad() = default;

    virtual void Actualizar(float dt) {
        if (!activa) return;
        velocidad = velocidad + (aceleracion * dt);
        posicion  = posicion  + (velocidad * dt);
        colisionador.centro = posicion;
        tiempoVida += dt;
    }
    virtual void Dibujar() = 0; // Vinculado a pipeline de Daniel

    bool           EstaActiva()          const { return activa; }
    void           Desactivar()                { activa = false; }
    Vector3D       ObtenerPosicion()     const { return posicion; }
    EsferaBounding ObtenerColisionador() const { return colisionador; }
};

// Especialización para billboards con cálculo geométrico
class BillboardSpriteEntidad : public Entidad {
private:
    int   idTexturaGPU;
    float ancho, alto;

public:
    BillboardSpriteEntidad(Vector3D pos, float w, float h, int texID, float rad, TipoEntidad tipo)
        : Entidad(pos, rad, tipo), ancho(w), alto(h), idTexturaGPU(texID) {}

    void GenerarGeometriaQuad(const Vector3D& posCamara, Vector3D salida[4]) const {
        Vector3D vLook = (posCamara - posicion).Normalizado();
        Vector3D upMundo = {0.0f, 1.0f, 0.0f};
        Vector3D vRight = Vector3D::ProductoCruz(upMundo, vLook);
        if (vRight.Norma() < 0.001f) vRight = Vector3D{1.0f, 0.0f, 0.0f};
        else vRight = vRight.Normalizado();

        Vector3D vUp = Vector3D::ProductoCruz(vLook, vRight);
        float sW = ancho * 0.5f; float sH = alto * 0.5f;
        salida[0] = posicion - (vRight * sW) - (vUp * sH);
        salida[1] = posicion + (vRight * sW) - (vUp * sH);
        salida[2] = posicion + (vRight * sW) + (vUp * sH);
        salida[3] = posicion - (vRight * sW) + (vUp * sH);
    }
    void Dibujar() override;
};
```

### 3.3. Pseudocódigo de Funciones Críticas

**Algoritmo 1: Cálculo Analítico de Vértices para Billboard Esférico:**
```
ALGORITMO CalcularVerticesBillboard(P_sprite, ancho, alto, P_camara):
    V_dir = P_camara - P_sprite
    longitud = SQRT(V_dir.x^2 + V_dir.y^2 + V_dir.z^2)
    SI longitud < 0.0001 ENTONCES RETORNAR ERROR
    V_look = V_dir / longitud

    Up_global = Vector(0.0, 1.0, 0.0)
    R_temp.x = (Up_global.y * V_look.z) - (Up_global.z * V_look.y)
    R_temp.y = (Up_global.z * V_look.x) - (Up_global.x * V_look.z)
    R_temp.z = (Up_global.x * V_look.y) - (Up_global.y * V_look.x)
    normaR = SQRT(R_temp.x^2 + R_temp.y^2 + R_temp.z^2)

    SI normaR < 0.001 ENTONCES V_right = Vector(1.0, 0.0, 0.0)
    SINO V_right = R_temp / normaR

    V_up = ProductoCruz(V_look, V_right)
    semiW = ancho * 0.5 ; semiH = alto * 0.5

    V0 = P_sprite - (V_right * semiW) - (V_up * semiH)
    V1 = P_sprite + (V_right * semiW) - (V_up * semiH)
    V2 = P_sprite + (V_right * semiW) + (V_up * semiH)
    V3 = P_sprite - (V_right * semiW) + (V_up * semiH)
    RETORNAR [V0, V1, V2, V3]
FIN ALGORITMO
```

**Algoritmo 2: Verificación Cuadrática de Colisión Esférica:**
```
ALGORITMO InterseccionEsferas(EsferaA, EsferaB):
    dx = EsferaA.centro.x - EsferaB.centro.x
    dy = EsferaA.centro.y - EsferaB.centro.y
    dz = EsferaA.centro.z - EsferaB.centro.z
    distCuadrada = (dx * dx) + (dy * dy) + (dz * dz)
    sumaRadios = EsferaA.radio + EsferaB.radio
    SI distCuadrada <= (sumaRadios * sumaRadios) ENTONCES
        RETORNAR VERDADERO
    RETORNAR FALSO
FIN ALGORITMO
```

---

## 4. Matriz de Integración Intermodular

| Módulo / Integrante                      | RECIBE                                                                                                                                                      | ENTREGA                                                                                                                       |
| :--------------------------------------- | :---------------------------------------------------------------------------------------------------------------------------------------------------------- | :---------------------------------------------------------------------------------------------------------------------------- |
| **Lesly**<br>Arquitectura del Motor      | • `deltaTime` medido por el Game Loop.<br>• Estado de entradas de periféricos (`IsKeyDown`).<br>• Acceso al Framebuffer primario para el HUD.               | • Invocación periódica de `Actualizar(dt)` de la lista activa.<br>• Creación y destrucción controlada de entidades dinámicas. |
| **Christian**<br>Matemáticas y Cámara 3D | • Coordenadas del observador (`posCamara`).<br>• Vectores directores normalizados (`camRight`, `camUp`, `camForward`).<br>• Matrices de vista y proyección. | • Vector de posición 3D de la nave para gobernar el seguimiento de la cámara en 3ra o 1ra persona.                            |
| **Max**<br>Modelos y Geometría 3D        | • Posiciones $(X, Y, Z)$ y radios envolventes de los asteroides procedurales instanciados en el sector.                                                     | • Notificación de impactos para detonar fractura o eliminación de mallas de asteroides en memoria.                            |
| **Daniel**<br>Renderizado y Raster       | • Rutinas de rasterizado de triángulos texturizados.<br>• Parámetros de configuración del Z-Buffer.                                                         | • Geometría generada: los 4 vértices del quad del billboard con coordenadas UV $(U, V)$ para su dibujado.                     |

---

## 5. Dificultades Técnicas Previstas y Soluciones

| # | Problema Técnico / Causa Raíz | Solución Algorítmica Propuesta |
| :-: | :--- | :--- |
| **1** | **Artefacto de oclusión negra en Z-Buffer por transparencias.** La GPU evalúa el píxel invisible ($\alpha = 0$) y escribe su valor de profundidad $Z$, provocando que geometrías dibujadas después detrás de él sean descartadas erróneamente. | **Alpha Testing y Algoritmo del Pintor:** Descartar el fragmento en la GPU si $\alpha < 0.1$ antes de escribir en el Z-Buffer. Adicionalmente, ordenar billboards de atrás hacia adelante (*Painter's Algorithm*) renderizándolos al final con máscara de profundidad deshabilitada. |
| **2** | **Sobrecarga de CPU por colisiones masivas $O(N^2)$.** Comparar 50 láseres contra 100 asteroides requiere 5,000 comprobaciones por cuadro, degradando la tasa de refresco. | **Detección en dos fases (Broad-Phase & Narrow-Phase):** Evaluar distancias euclidianas cuadradas con esferas envolventes de gran radio para descartar rápidamente entidades fuera del rango del jugador antes de comprobar pares cercanos. |
| **3** | **Degeneración del Producto Cruz en Billboarding (Gimbal Lock local).** Si la cámara mira verticalmente hacia arriba o abajo, $\vec{V}_{\text{look}}$ y $\vec{U}_{\text{mundo}}$ son paralelos; su producto cruz es $(0,0,0)$, provocando división por cero y colapso de la geometría. | **Vector de Elevación de Contingencia:** Verificar si $\|\vec{U}_{\text{mundo}} \times \vec{V}_{\text{look}}\| < 10^{-3}$. En caso afirmativo, sustituir temporalmente $\vec{U}_{\text{mundo}}$ por el vector frontal $(0, 0, 1)$ o extraer vectores directamente de la matriz de vista inversa de Christian. |
| **4** | **Desalineación y distorsión de escala del HUD.** Coordenadas fijas en píxeles rompen la posición de los indicadores si el usuario redimensiona la ventana gráfica. | **Sistema Paramétrico de Anclajes Porcentuales:** Definir cada componente del HUD en función de ratios normalizados respecto al ancho y alto dinámicos del framebuffer (`GetScreenWidth()`, `GetScreenHeight()`). |

---

## 6. Referencias Bibliográficas y Recursos Técnicos

1. **Ayúcar, I., García-Alonso Montoya, A., & Matey Muñoz, L. M.** (2003). *Aplicaciones avanzadas del uso de texturas precomputadas en entornos de simulación en tiempo real*. Revista *Ingeniería Industrial*. Dialnet: [https://dialnet.unirioja.es/servlet/articulo?codigo=3995930](https://dialnet.unirioja.es/servlet/articulo?codigo=3995930)  
   *(Investigación académica en español que formaliza el uso de planos texturizados dinámicos, técnicas de billboarding e impostores geométricos como solución de alto rendimiento para representar entidades complejas en tiempo real.)*

2. **Jiménez Delgado, J. J., Feito Higueruela, F. R., & Segura Sánchez, R. J.** (2003). *Algoritmos para la detección de colisión*. En R. Quirós, J. Regincós, & L. Hernández (Eds.), *Actas del XIII Congreso Español de Informática Gráfica (CEIG 2003)*, pp. 73-86. Universidade da Coruña. ISBN: 84-9749-072-X. Dialnet: [https://dialnet.unirioja.es/servlet/libro?codigo=892534](https://dialnet.unirioja.es/servlet/libro?codigo=892534)  
   *(Artículo científico de congreso en español centrado en la formulación, optimización y coste computacional de algoritmos geométricos para la detección de intersección y contacto entre entidades gráficas.)*

3. **Hernández Paez, A., Domínguez Falcón, J. A., & Pi Cruz, A. A.** (2018). *Arquitectura de software para el desarrollo de videojuegos*. Revista *I+D Tecnológico*, 14(1), 54-65. DOI: [https://doi.org/10.33412/idt.v14.1.1803](https://doi.org/10.33412/idt.v14.1.1803)  
   *(Artículo de revista científica en español que establece modelos formales de arquitectura en capas y basada en componentes para motores de juegos, analizando el desacoplamiento de entidades y el ciclo de ejecución.)*

4. **Raylib Technologies.** (2024). *raylib API Reference & Cheatsheet — Architecture and Models module*. [https://www.raylib.com/cheatsheet/cheatsheet.html](https://www.raylib.com/cheatsheet/cheatsheet.html)  
   *(Documentación técnica de referencia para el módulo de modelos 3D y primitivas: especificación de funciones nativas DrawBillboard, DrawBillboardRec, CheckCollisionSpheres y renderizado de texto/figuras en Screen Space.)*
