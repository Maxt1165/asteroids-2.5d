
## Conocimientos previos

### Librería de Raylib para C++

Biblioteca *open source* para la creación de aplicaciones 2D y 3D en C y C++. En teoría, simplifica las operaciones graficas en comparación con el uso directo de OpenGL (la usa internamente).

Herramientas:
- Crear ventanas y gestionar eventos.
- Dibujar figuras 2D y objetos 3D.
- Trabajar con cámaras y transformaciones.
- Cargar modelos, mallas y texturas
- Procesar entradas de teclado, ratón y controles.
- Utilizar shaders, iluminación personalizada y audio.

\* Una cámara puede entenderse como una estructura de datos que define qué parte del mundo del juego se ve en pantalla, desde qué posición, con qué ángulo y con qué nivel de acercamiento o proyección

Es el equivalente a graphics.h y WinBGIm, empleado para trabajar en clase, entre sus diferencias destaca:
1. Dibujo directo en WinBGIm; dibujo dentro del ciclo BeginDrawing() y EndDrawing() en raylib.
2. WinBGIm mantiene un color de dibujo mediante setcolor(), mientras raylib normalmente recibe el color en cada función.
3. Raylib dispone de un ciclo de actualización pensado para videojuegos, animaciones e interactividad

Por lo antes expuesto, es más adecuada para la creación de videojuegos, a diferencia de WinBGIm orientada al aprendizaje de algoritmos de rasterización.

- Compilador C++: GCC o MinGW, y
- IDE conocido: Code::Blocks.

## Equivalencias de comandos de raylib.h vs graphics.h

| WinBGIm (graphics.h) | raylib (raylib.h) |
| --- | --- |
| initwindow() | InitWindow() |
| closegraph() | CloseWindow() |
| cleardevice() | ClearBackground() |
| putpixel() | DrawPixel() |
| line() | DrawLine() |
| rectangle() | DrawRectangleLines() |
| bar() | DrawRectangle() |
| circle() | DrawCircleLines() |
| fillellipse() | DrawEllipse() |
| setcolor() | Color como argumento de cada función |
| setfillstyle() | Color de relleno como argumento |
| getch() | Bucle con IsKeyPressed() o GetKeyPressed() |
| delay() | WaitTime() (aunque normalmente se utiliza el ciclo de fotogramas) |

Obs.: En algunos casos usaremos nuestros propios métodos

Datos extra sobre los archivos que nos hizo instalar el profesor:

| Extensión | Función |
| --- | --- |
| .h | Declara funciones, tipos y estructuras disponibles |
| .lib | Biblioteca utilizada por el enlazador, habitual en Windows |
| .a | Archivo de biblioteca estática o de importación, habitual con GCC/MinGW |
| .dll | Biblioteca dinámica de Windows |
| .so | Biblioteca compartida de Linux |

## Resúmen

Se adjuntan preguntas para la comprensión general de los conceptos del tema asignado.

| Tema | Pregunta que responde | Responsabilidad principal |
| --- | --- | --- |
| Game Loop | ¿Cómo se ejecuta continuamente el programa? | Coordinar lectura, actualización y dibujo |
| Delta Time | ¿Cómo influye el tiempo transcurrido en la simulación? | Medir el paso del tiempo y adecuar movimientos |
| Framebuffer | ¿Dónde se almacenan los píxeles renderizados antes de mostrarse? | Gestionar destinos de renderizado |
| Gestión de memoria | ¿Quién crea, conserva y libera los recursos? | Ciclo de vida y propiedad de datos y recursos |
| Entrada de usuario | ¿Cómo llegan las acciones del jugador a la aplicación? | Captura y traducción de dispositivos a acciones |
| Organización de módulos | ¿Cómo se separan responsabilidades? | Delimitar interfaces y dependencias entre "subsistemas" |
| Dependencias | ¿Qué bibliotecas, herramientas y versiones requiere el proyecto? | Compilación, enlace, distribución y reproducibilidad |

\* Un subsistema es una parte del motor que cumple una responsabilidad específica y se comunica con otras partes mediante datos o funciones definidos.

---

# Game Loop

## Fundamento

En español, *bucle principal*, es el algoritmo central de un videojuego ejecutado de forma continua mientras este continúe abierto. Su función es leer la entrada del usuario (teclado, ratón, mando), actualizar el estado lógico del mundo virtual y renderizar los gráficos en pantalla sin bloquear el sistema. Termina cuando se solicita cerrar el programa o cambiar a un estado de salida.

### Fases

1. Procesar la entrada: Lee comandos del jugador.
2. Actualizar estado: Calcula posiciones, fisicas y hasta IA.
3. Renderizar: Dibuja los elementos actualizados en el monitor
4. Sincronizar tiempo: Regular fotogramas por segundo (FPS)

En raylib, el ciclo de dibujo suele delimitarse con `BeginDrawing()` y `EndDrawing()` (Santamaría, s. f.).

## Algoritmos y matemáticas

- **Bucle condicional:** controla el ciclo de vida del programa. Resulta lógico pensar que se trabaje con un `WHILE`. Vale señalar que se podría emplear la función `WindowShouldClose()`, que devuelve `true` cuando se solicita cerrar la ventana, por ejemplo, mediante el botón de cierre o la tecla Esc, si esta mantiene su comportamiento predeterminado.
- **Máquina de estados:** En inglés, Finite State Machine (FSM), se aprendió en Estructura discretas. En este contexto, servirá para representar el sistema mediante un conjunto de estados y las reglas que permiten pasar de uno a otro. Permitirá representar el menú, juego, pausa y finalización ya que estos en si mismos se pueden considerar estados. Se recomienda representarlas con un `ENUM` y controlarlo con un Switch.
- **Conocimientos necesarios:** estructuras de control, estados finitos, noción de tiempo y secuenciación de procesos. No requiere matemáticas avanzadas.

## Implementación general en C++

```cpp
#include "raylib.h"

struct EstadoJuego {
    bool activo = true;
    // Estado de los objetos y del juego.
};

void procesarEntrada(EstadoJuego& estado) {
    // Leer las acciones del jugador y las solicitudes de salida.
}

void actualizar(EstadoJuego& estado, float dt) {
    // Actualizar el estado usando el tiempo transcurrido.
}

void renderizar(const EstadoJuego& estado) {
    BeginDrawing();
    ClearBackground(BLACK);
    // Dibujar el estado actualizado.
    EndDrawing();
}

int main() {
    InitWindow(800, 600, "Bucle principal");
    SetTargetFPS(60);
    EstadoJuego juego;

    while (juego.activo && !WindowShouldClose()) {
        float dt = GetFrameTime();
        procesarEntrada(juego);
        actualizar(juego, dt);
        renderizar(juego);
    }

    CloseWindow();
    return 0;
}
```

Con base a lo antes expuesto, se observa lo siguiente

- Recibe: Eventos de entrada, mediciones de tiempo y solicitudes de cambio de estado.
- Entrega: llamadas ordenadas a lógica, física/colisiones, interfaz y renderizado.

Básicamente se encarga de coordinar la ejecución de los diferentes procedimientos.

**Pendiente:** estados necesarios del programa; orden de subsistemas; política de pausa; responsable de coordinar el bucle.

---

# Delta Time

## Fundamento

Delta Time (`dt`, o intervalo de tiempo) representa el tiempo transcurrido entre dos actualizaciones. En un bucle que se actualiza una vez por fotograma puede expresarse como:

`dt = tiempoActual - tiempoAnterior`

Normalmente se expresa en segundos. Es útil para relacionar las magnitudes de la simulación con el tiempo transcurrido, de modo que los movimientos se expresen mediante tasas por segundo y no dependan directamente del número de fotogramas. Así, se reduce la influencia del rendimiento del equipo sobre la velocidad del movimiento.

Para ilustrarlo, considere que si se estableciera que un auto avanza 10 metros por fotograma, en una PC potente (100 fotogramas por segundo), el auto avanzará 1,000 metros en un segundo, mientras que en una lenta (10 fotogramas por segundo), el auto solo avanzará 100 metros en ese mismo segundo. De ahí la utilidad de `dt`, sin este, la velocidad del juego dependería de la potencia del equipo; para solucionarlo, en lugar de establecer una relación entre avanzar por fotograma, se establece una de cuanto se debe avanzar por segundo.

No obstante, delta time por si solo no garantiza por sí solo que toda simulación produzca resultados idénticos a diferentes FPS, los sistemas con aceleración, colisiones o aproximaciones numéricas pueden comportarse de forma distinta cuando varía el tamaño de `dt` (Fiedler, 2004).

En raylib `GetTime()` devuelve el tiempo transcurrido desde la inicialización de la ventana. Vale señalar que entre las magnitudes que se actualizan con el tiempo se encuentra la posición, el ángulo de rotación, la escala o la duración de una animación.

## Algoritmos y matemáticas

En primer lugar, es importante comprender que la forma general de calcularlo consiste en registrar dos instantes sucesivos:

$$\Delta t = t_n - t_{n-1}$$

En raylib normalmente se utiliza `GetFrameTime()`, sin tener que programar manualmente esta medición (Santamaría, s. f.). Para ello, solo se necesitan conocimientos básicos de magnitudes y unidades de tiempo.

En segundo lugar:

$$\Delta q = r \Delta t$$

En esta ecuación `q` es la magnitud que cambia a una tasa constante `r` por segundo. Esto significa que, por cada segundo transcurrido, su valor aumenta o disminuye en una cantidad `r`. Sin embargo, como el videojuego se actualiza varias veces por segundo, no corresponde aplicar la tasa completa en cada fotograma. En su lugar, se calcula el cambio proporcional al tiempo transcurrido ($\Delta t$). Ahora bien, no resulta difícil entender que el nuevo valor de se representa de la siguiente forma:

$$q_{n+1} = q_n + r \Delta t$$

Esta relación se puede aplicar a transformaciones geométricas animadas, sin que Delta Time implemente por sí mismo dichas transformaciones:

| Aplicación | Relación básica | Conocimiento matemático |
| --- | --- | --- |
| Traslación a velocidad constante | $\mathbf{p}_{n+1} = \mathbf{p}_n + \mathbf{v} \Delta t$ | Vectores, suma y multiplicación por escalar |
| Rotación a velocidad angular constante alrededor de un eje | $\theta_{n+1} = \theta_n + \omega \Delta t$ | Ángulos, velocidad angular y matrices de rotación |
| Escalamiento animado con tasa constante | $s_{n+1} = s_n + r_s \Delta t$ | Escalares o vectores de escala; tasas de cambio |
| Contador de duración | $T_{n+1} = T_n + \Delta t$ | Suma acumulativa y comparación |

Dato: Cuando la velocidad no es constante debido a la aceleración, la actualización de la posición requiere considerar cómo varía dicha velocidad con el tiempo. En estos casos, la relación entre desplazamiento, velocidad y $\Delta t$ puede utilizarse como una aproximación numérica. Entre los métodos disponibles se encuentran Euler explícito y Euler semiimplícito, que se diferencian principalmente por el orden en que actualizan la posición y la velocidad. También existen métodos como Verlet y Runge-Kutta, cuya investigación dependerá de los requerimientos del proyecto.

## Implementación general en C++

Estructura general, independiente de raylib:

```cpp
struct InformacionTiempo {
    float deltaSegundos = 0.0f;
    double tiempoAcumulado = 0.0;
};

void actualizarSimulacion(float deltaSegundos);
void dibujarEscena();
```

La estructura solamente transporta información temporal; no obliga a que todos los módulos compartan el mismo diseño interno. En el caso del uso de Raylib, si se contempla una traslación 2D:

```cpp
#include "raylib.h"

struct Objeto {
    Vector2 posicion = {100.0f, 200.0f};
    float velocidadHorizontal = 120.0f; // Píxeles por segundo.
};

void actualizarObjeto(Objeto& objeto, float deltaSegundos) {
    objeto.posicion.x += objeto.velocidadHorizontal * deltaSegundos;
}

// Dentro del bucle principal, con la ventana inicializada:
// float dt = GetFrameTime();
// actualizarObjeto(objeto, dt);
// Dibujar después el objeto en su nueva posición.
```

\*La posición se expresa aquí en píxeles y no en metros físicos, a menos que se defina una conversión de unidades.

Ejemplo general de rotación temporal (sin imponer un sistema de renderizado):

```cpp
struct Rotacion {
    float anguloGrados = 0.0f;
    float velocidadAngular = 90.0f; // grados por segundo
};

void actualizarRotacion(Rotacion& rotacion, float deltaSegundos) {
    rotacion.anguloGrados += rotacion.velocidadAngular * deltaSegundos;
}
```

## Integración

La responsabilidad básica del componente temporal sería proporcionar intervalos de tiempo coherentes. Los módulos consumidores deciden qué cálculos realizar con ellos.

| Módulo | Información recibida de Delta t | Uso posible |
| --- | --- | --- |
| Game Loop | `deltaSegundos` | Coordinar las actualizaciones |
| Transformaciones | Intervalo temporal | Actualizar posición, orientación o escala |
| Física y colisiones | Paso temporal de simulación | Integrar velocidades y comprobar interacciones |
| Animaciones | Tiempo transcurrido | Avanzar una secuencia de animación |
| Temporizadores | Intervalo temporal | Controlar duraciones y tiempos de espera |
| Renderizado | Estado actualizado y, si corresponde, factor de interpolación | Representar la escena |

## Dificultades y alternativas

| Dificultad | Alternativa general |
| --- | --- |
| Diferencias en comportamiento físico por FPS | Considerar paso fijo para simulaciones sensibles |
| Acumulación de error numérico | Elegir método de integración y escala temporal adecuados |

---

# Framebuffer

## Fundamento

El framebuffer reúne los destinos de almacenamiento utilizados durante el renderizado, como los búferes de color, profundidad y plantilla (Universidad de Huelva, s. f.).

Entonces, un framebuffer está compuesto por un búfer de color, uno de profundidad y uno de plantilla (*stencil*). Aun cuando, esta es una configuración habitual, no es obligatorio que todo framebuffer tenga los 3.
En palabras sencillas, el framebuffer es el destino donde se registran los valores para dibujar una escena. Puede estar asociado a la ventana (para presentar la imagen) o a recursos creados por el juego (para renderizar a una textura).

### Términos clave

| Término | Definición |
| --- | --- |
| Píxel | Elemento de una imagen rasterizada, localizado mediante coordenadas $(x,y)$ y asociado a un valor de color. |
| Búfer de color (*color buffer*) | Almacena los valores resultantes de color de la imagen. Un formato habitual es RGBA8: rojo, verde, azul y alfa, con 8 bits por componente. |
| Búfer de profundidad (*depth buffer* o *z-buffer*) | Registra un valor de profundidad por muestra o píxel para decidir qué superficie se encuentra delante de otra. |
| Búfer de plantilla (*stencil buffer*) | Almacena valores enteros usados como máscaras o condiciones para aceptar o descartar fragmentos. Es opcional. |
| Framebuffer predeterminado | Es el framebuffer que OpenGL utiliza normalmente para dibujar la imagen que terminará mostrándose en la ventana del videojuego. No se necesita crearlo manualmente, raylib gestiona la ventana y el contexto gráfico necesarios para utilizarlo. |
| FBO (*framebuffer object*) | Es un objeto de OpenGL que permite configurar un destino de renderizado distinto del framebuffer predeterminado. La diferencia más importante es que el FBO no almacena directamente los píxeles. En su lugar, mantiene referencias a recursos de almacenamiento llamados *adjuntos* (*attachments*), como texturas o renderbuffers. |
| Adjunto (*attachment*) | Recurso conectado al FBO que aporta almacenamiento para color, profundidad o plantilla. |
| Render texture | Textura utilizada como destino de dibujo, cuya imagen puede emplearse después para otras operaciones. |
| Fragmento | Resultado candidato de la rasterización: contiene información, como color y profundidad, que todavía puede superar o no diversas pruebas. |
| Rasterización | Conversión de primitivas geométricas proyectadas en fragmentos correspondientes a posiciones de la imagen. |
| Resolución | Ancho y alto del destino de renderizado, expresados habitualmente en píxeles. |

### El framebuffer contiene información organizada espacialmente.

Supongamos un destino de apenas $3 \times 2$ píxeles. Su búfer de color puede representarse así:

```text
                x=0         x=1         x=2
           +-----------+-----------+-----------+
   y=0     | (255,0,0) | (0,255,0) | (0,0,255) |
           +-----------+-----------+-----------+
   y=1     | (0,0,0)   | (25,255,0)| (20,50,25)|
           +-----------+-----------+-----------+
```

Seis posiciones, seis valores RGB. En este ejemplo no es necesario guardar un objeto `Pixel{x, y, color}` por cada posición: las coordenadas se deducen de la posición del dato en el almacenamiento y de las dimensiones conocidas. En una representación lineal contigua por filas (*row-major*), el índice conceptual sería:

$$i(x,y) = y \cdot W + x$$

Aquí $W$ es el ancho en píxeles. Por ejemplo, el píxel $(2,1)$ de una imagen con $W=3$ ocupa el índice $1 \cdot 3 + 2 = 5$, si se numeran desde cero. Para un formato de $b$ bytes por píxel:

$$\text{desplazamiento}(x,y) = (y W + x) b$$

Posición y almacenamiento real:
Esta fórmula explica cómo puede organizarse una imagen lineal en memoria de CPU. No asegura que la GPU almacene físicamente una textura con ese mismo orden: puede emplear alineación, bloques o disposiciones optimizadas. En ambos casos, el programador accede de forma lógica mediante coordenadas $(x,y)$.

- En la prueba de profundidad `LESS`, un valor menor supera a uno mayor. Estos valores corresponden a profundidad de ventana, no necesariamente a distancias en metros.
- La cantidad de framebuffers depende de las pasadas de renderizado, no del número de objetos. Pueden crearse destinos adicionales para minimapas, posprocesado o sombras.
- `BeginDrawing()` y `EndDrawing()` delimitan el dibujo en la ventana. `LoadRenderTexture()`, `BeginTextureMode()` y `EndTextureMode()` permiten dibujar fuera de pantalla y reutilizar la textura resultante.

## Algoritmos y matemáticas

| Operación o algoritmo | Para qué sirve | Conocimientos necesarios |
| --- | --- | --- |
| Mapeo de coordenadas a índices | Relacionar una posición de imagen con su elemento de almacenamiento lógico. | Matrices, índices |
| Rasterización | Determinar los píxeles o fragmentos cubiertos por una primitiva. Ya la realiza raylib/OpenGL. | Coordenadas, geometría analítica, interpolación. |
| Prueba de profundidad | Seleccionar fragmentos visibles frente a superficies superpuestas. Ya la realiza el sistema gráfico. | Comparaciones, interpolación de profundidad y proyección. |
| Limpieza de búferes | Establecer valores iniciales de color y, cuando corresponde, profundidad. | Asignación de valores |
| Renderizado a textura | Producir una imagen intermedia que luego se dibuja o procesa. | Resoluciones, texturas y coordenadas de textura. |
| Escalamiento de imagen | Mostrar un destino pequeño en una ventana más grande. | Razones y proporciones. |

Memoria aproximada de un búfer de color:

$$M_{\text{color}} = W \cdot H \cdot b$$

## Implementación general en C++

Propuesta de estructuras: `RenderTexture2D` representa el destino fuera de pantalla; una futura clase `Renderizador` podría conservarlo y controlar su creación y liberación. El ejemplo muestra la creación del destino, el dibujo fuera de pantalla y la presentación de su textura en la ventana.

```cpp
#include "raylib.h"

int main() {
    InitWindow(800, 450, "Framebuffer");
    SetTargetFPS(60);
    RenderTexture2D destino = LoadRenderTexture(400, 225);

    while (!WindowShouldClose()) {
        BeginTextureMode(destino);
        ClearBackground(BLACK);
        // Dibujar aquí la escena en la textura.
        EndTextureMode();

        // La altura negativa corrige la orientación vertical.
        Rectangle origen = {0.0f, 0.0f, 400.0f, -225.0f};
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTextureRec(destino.texture, origen, {0.0f, 0.0f}, WHITE);
        EndDrawing();
    }

    UnloadRenderTexture(destino);
    CloseWindow();
    return 0;
}
```

Interpretación: `destino` contiene identificadores y metadatos de los recursos de raylib, no un arreglo C++ con todos los colores. `destino.texture` identifica la textura de color que se puede dibujar; la implementación de raylib también prepara el soporte de profundidad necesario para este tipo de renderizado. `UnloadRenderTexture()` libera el conjunto de recursos asociado.

## Integración

| Módulo relacionado | Información que recibe el framebuffer/renderizador | Resultado que entrega |
| --- | --- | --- |
| Game Loop | Orden de inicio y fin de las pasadas de dibujo. | Fotograma producido dentro del ciclo. |
| Cámara y transformaciones | Vista, proyección y estado espacial de los objetos. | Fragmentos transformados en resultados de imagen, mediante raylib. |
| Geometría y materiales | Mallas, colores, texturas, iluminación y parámetros de shaders. | Valores finales de color y profundidad. |
| Interfaz gráfica | Textos, indicadores y elementos 2D. | Imagen compuesta con la escena. |
| Gestión de memoria | Política de creación, conservación y liberación de destinos. | Solicitudes de carga/liberación de recursos gráficos. |
| Posprocesado (opcional) | Textura de una pasada anterior. | Textura modificada o imagen final. |

## Dificultades y alternativas

| Dificultad | Alternativa |
| --- | --- |
| La textura aparece invertida verticalmente. | Usar altura negativa en el rectángulo de origen de `DrawTexturePro`/`DrawTextureRec`. |
| Desperdiciar memoria en destinos de alta resolución. | Definir la resolución según la función de cada pasada y reutilizar destinos compatibles. |
| Objetos que se dibujan en orden incorrecto. | Comprobar cámara, configuración de profundidad y transparencia; el z-buffer no sustituye un tratamiento correcto de objetos translúcidos. |
| Usar un recurso después de liberarlo. | Establecer un responsable único de `UnloadRenderTexture` y liberarlo antes de `CloseWindow`. |

**Pendiente:**
Si el proyecto necesita renderizado a textura, minimapa o efectos de posprocesado; cantidad y resolución de destinos; formatos de color/profundidad; responsable de crear y liberar cada `RenderTexture2D`.

---

# Gestión de memoria

## Fundamento

«Un programa de C++ es responsable de devolver todos los recursos adquiridos al sistema operativo.» (Microsoft, s. f.-b, sección introductoria, párr. 1).

Para el motor a diseñar, será es el conjunto de decisiones que determina qué datos y recursos se crean, quién es su propietario, cuánto tiempo permanecen disponibles y cómo se liberan. Abarca memoria de CPU y recursos gráficos administrados por raylib, pero estos últimos no se liberan automáticamente con `delete`.

### Términos clave

| Término | Definición |
| --- | --- |
| Memoria automática | Almacenamiento asociado normalmente a variables locales cuya duración se gestiona por su ámbito. |
| Memoria dinámica (*heap*) | Memoria reservada durante la ejecución; en C++ puede ser administrada por contenedores, punteros inteligentes u otras abstracciones. |
| RAII | *Resource Acquisition Is Initialization*: técnica de C++ que asocia la vida de un recurso con la de un objeto propietario. |
| Propiedad (*ownership*) | Responsabilidad de liberar un recurso cuando deja de utilizarse. |
| Constructor y destructor | Operaciones de inicio y final de vida de un objeto C++; el destructor permite automatizar la liberación. |
| `std::vector` | Contenedor de tamaño dinámico que gestiona su almacenamiento automáticamente. |
| `std::unique_ptr` | Puntero inteligente con propiedad exclusiva de un objeto dinámico. |
| Recurso gráfico | Textura, malla, modelo, shader o destino de renderizado que puede reservar memoria y objetos internos del sistema gráfico. |
| Fuga de memoria o recursos | Pérdida del acceso a un recurso que no fue liberado cuando correspondía. |
| Puntero colgante | Puntero o referencia que apunta a memoria u objeto cuya vida ya terminó. |
| Doble liberación | Intento de destruir dos veces el mismo recurso. |
| Copia superficial de un identificador | Copiar un `Texture2D` o `Model` de raylib copia sus campos, pero no crea una segunda textura o modelo independiente. |

- Los recursos pueden durar lo que un objeto, un nivel o toda la aplicación; no deben reservarse y liberarse en cada fotograma.
- `std::vector<Vector3>` almacena posiciones en memoria de CPU; `Texture2D` contiene información de acceso a una textura del sistema gráfico, no un arreglo editable con sus píxeles.
- El destructor implícito de `Texture2D` no llama a `UnloadTexture()`: la liberación debe hacerse explícitamente o mediante una clase RAII.

## Algoritmos y matemáticas

| Operación | Finalidad | Conocimientos necesarios |
| --- | --- | --- |
| Adquisición y liberación emparejadas | Asociar cada `Load` a su `Unload`. | Ciclo de vida, invariantes, propiedad. |
| RAII | Liberar automáticamente al destruir un objeto propietario. | Clases, constructores, destructores y ámbito. |
| Carga al entrar al nivel | Mantener activos los recursos compartidos mientras se necesiten. | Estados y secuencias de ejecución. |
| Reutilización (*pooling*, opcional) | Evitar creación y destrucción repetitiva de objetos de juego. | Estructuras de datos, capacidad, listas libres. |
| Presupuesto de memoria | Estimar si el contenido cabe en los recursos disponibles. | Aritmética, unidades y tamaños de datos. |

Invariante de propiedad recomendado: cada recurso posee un solo responsable de liberación, aunque múltiples partes del programa lo consulten temporalmente.

## Implementación general en C++

Propuesta: una clase `TexturaPropia` encapsula una textura; el constructor la crea, el destructor la libera y se impide copiar el objeto propietario. La carga recibe la ruta de una textura; el uso se muestra como esquema comentado.

```cpp
#include "raylib.h"

class TexturaPropia {
    Texture2D textura_{};

public:
    explicit TexturaPropia(const char* ruta) {
        textura_ = LoadTexture(ruta);
    }

    ~TexturaPropia() {
        if (textura_.id != 0) UnloadTexture(textura_);
    }

    // Evitar que una copia libere el mismo recurso.
    TexturaPropia(const TexturaPropia&) = delete;
    TexturaPropia& operator=(const TexturaPropia&) = delete;
};

// Uso dentro de la aplicación:
// InitWindow(...);
// {
//     TexturaPropia textura("ruta/a/textura.png");
//     Ejecutar el juego mientras se necesite el recurso.
// } // El destructor libera la textura antes de CloseWindow().
// CloseWindow();
```

Decisión de diseño: no es obligatorio convertir *todos* los tipos de raylib en clases propias. Para un proyecto pequeño puede bastar una función `cargarRecursos()` y otra `liberarRecursos()`. RAII aporta más seguridad si varios estados o niveles gestionarán recursos de distinta duración.

## Integración

| Módulo relacionado | Información que recibe | Resultado que entrega |
| --- | --- | --- |
| Game Loop / estados | Inicio y cierre de aplicación, entrada y salida de niveles. | Orden para crear y liberar recursos. |
| Renderizador | Solicitudes de modelos, texturas y destinos de dibujo. | Recursos válidos durante el periodo de uso. |
| Geometría | Vértices, índices y modelos que se conservarán. | Estructuras o recursos gráficos listos para dibujar. |
| Audio | Solicitudes de carga de sonidos y música. | Recursos sonoros con liberación definida. |
| Sistema de archivos | Rutas de los elementos externos. | Datos que pueden procesarse y cargarse. |

## Dificultades y alternativas

| Dificultad | Alternativa |
| --- | --- |
| Liberar después de `CloseWindow()`. | Destruir recursos gráficos antes de cerrar el contexto. |
| Repetir cargas en cada fotograma. | Cargar una vez por nivel o por fase de inicialización y reutilizar. |
| Desconocer el consumo de memoria. | Estimar tamaños por textura y malla; medir posteriormente durante la ejecución. |

**Pendiente:**
Quién posee modelos y texturas compartidos; qué recursos se cargan por nivel; si se utilizarán envoltorios RAII o funciones de liberación explícita; presupuesto aproximado de memoria.

---

# Entrada de usuario

## Fundamento

Subsistema que consulta los dispositivos, interpreta sus señales y comunica al resto del videojuego las acciones solicitadas por el jugador (Microsoft, s. f.-c).

### Términos clave

| Término | Definición |
| --- | --- |
| Dispositivo de entrada | Medio físico o lógico por el que el jugador transmite información, como teclado, ratón o mando. |
| Consulta (*polling*) | Comprobación del estado de entrada en puntos concretos del ciclo. |
| Evento | Cambio detectado en una entrada, como pulsar o soltar una tecla. |
| Estado continuo | Condición mantenida, por ejemplo, una tecla que continúa presionada. |
| Acción de juego | Orden independiente del dispositivo: `Mover`, `Disparar`, `Pausar`, etc. |
| Mapeo de entrada (*input mapping*) | Relación entre teclas, botones o ejes y acciones de juego. |
| Eje digital | Valor discreto, por ejemplo, $-1$, $0$ o $1$, producido por dos teclas opuestas. |
| Eje analógico | Valor continuo aproximado, generalmente entre $-1$ y $1$, producido por un joystick. |
| Zona muerta (*dead zone*) | Intervalo próximo al reposo en el que se descartan pequeñas variaciones del mando. |
| Foco de ventana | Estado que determina si la ventana está activa para recibir normalmente entrada del sistema. |
| Coordenadas de pantalla | Posición en píxeles dentro de la ventana |

- La entrada comunica acciones; el módulo de movimiento calcula el desplazamiento y el renderizador dibuja el estado actualizado.

### Comandos

- `IsKeyDown(KEY_W)` responde si la tecla **está sostenida**: sirve para desplazamiento continuo.
- `IsKeyPressed(KEY_SPACE)` detecta una **pulsación nueva**: sirve para saltar, disparar una vez o confirmar una opción.
- `IsKeyReleased(KEY_SPACE)` detecta una **liberación**: puede servir para finalizar una carga (Santamaría, s. f.).

Si una acción de «disparar una vez» utiliza `IsKeyDown()`, podría activarse en cada fotograma mientras la tecla permanezca presionada.

Las pulsaciones individuales suelen expresarse como valores booleanos (`disparar = true` durante un fotograma), mientras que un eje de movimiento puede expresarse como un vector bidimensional. El módulo de entrada comunica los datos; la lógica del juego decide qué hacer con ellos.

## Algoritmos y matemáticas

| Operación o algoritmo | Objetivo | Conocimientos necesarios |
| --- | --- | --- |
| Consulta de estados y flancos | Diferenciar tecla sostenida, recién pulsada y liberada. | Booleanos y cambios de estado. |
| Mapeo de acciones | Convertir dispositivos en órdenes independientes. | Condicionales, enumeraciones y estructuras. |
| Composición de ejes | Obtener movimiento horizontal y longitudinal. | Vectores. |
| Normalización de diagonales | Evitar que pulsar dos direcciones aumente la velocidad. | Norma euclidiana y división vectorial. |
| Zona muerta analógica (opcional) | Ignorar ruido o desviaciones pequeñas del mando. | Valor absoluto, intervalos y comparaciones. |
| Transformación de coordenadas (si se apunta con el ratón) | Pasar de la posición 2D del cursor a una dirección o rayo 3D. | Matrices de vista/proyección, vectores y rayos. |

## Implementación general en C++

Propuesta: `AccionesJugador` es un *mensaje de entrada* separado del estado del jugador. El ejemplo consulta teclado y ratón y devuelve las acciones, sin implementar el movimiento ni el disparo.

```cpp
#include "raylib.h"
#include <cmath>

struct AccionesJugador {
    Vector2 mover = {0.0f, 0.0f};
    bool disparar = false;
    bool cambiarPausa = false;
};

AccionesJugador leerAcciones() {
    AccionesJugador acciones;
    if (IsKeyDown(KEY_D)) acciones.mover.x += 1.0f;
    if (IsKeyDown(KEY_A)) acciones.mover.x -= 1.0f;
    if (IsKeyDown(KEY_S)) acciones.mover.y += 1.0f;
    if (IsKeyDown(KEY_W)) acciones.mover.y -= 1.0f;

    // Evitar mayor velocidad al combinar dos direcciones.
    float longitud = std::sqrt(acciones.mover.x * acciones.mover.x +
                               acciones.mover.y * acciones.mover.y);
    if (longitud > 1.0f) {
        acciones.mover.x /= longitud;
        acciones.mover.y /= longitud;
    }

    acciones.disparar = IsKeyPressed(KEY_SPACE) ||
                       IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    acciones.cambiarPausa = IsKeyPressed(KEY_P);
    return acciones;
}

// Consultar una vez por actualización con la ventana inicializada.
// Los módulos de juego reciben las acciones y deciden su efecto.
```

Entrada del ratón en un mundo 3D
`GetMousePosition()` devuelve coordenadas de pantalla. Si en el futuro se desea seleccionar un asteroide u objeto 3D con el cursor, deberá construirse un rayo con `GetScreenToWorldRay()` y comprobarse su intersección con los objetos. **No debe asignarse directamente `mouse.x` a `jugador.x` en coordenadas 3D**.

## Integración

| Módulo relacionado | Información que recibe de Entrada | Uso / resultado |
| --- | --- | --- |
| Game Loop | Estructura `AccionesJugador` creada una vez por actualización. | Decide cuándo consultar y distribuir las acciones. |
| Movimiento | Ejes de dirección y órdenes continuas. | Actualiza posición u orientación usando `dt`. |
| Combate y colisiones | Órdenes como `disparar` o `interactuar`. | Crea proyectiles o solicita comprobaciones físicas. |
| Interfaz / menús | Pulsaciones discretas, confirmación y navegación. | Cambia selección o estado del menú. |
| Cámara | Movimiento del ratón o del mando, si se implementa. | Modifica orientación o seguimiento. |
| Configuración | Preferencias de controles. | Mapeos personalizables de acciones a dispositivos. |

**Pendiente:**
Esquema de controles; teclado/ratón como único soporte inicial o inclusión de mando; acciones discretas y continuas; controles de cámara; prioridad entre menús y juego; posibilidad de remapear teclas.

---

# Organización de módulos

## Fundamento

«Un subproblema se denomina módulo y es una parte del problema que se puede resolver de manera independiente» (Barber & Ferrís, s. f., p. 55).

Organizar módulos consiste en distribuir las responsabilidades del motor en partes reconocibles, con interfaces claras, y hacer que se comuniquen mediante datos o funciones bien definidos. No basta con crear carpetas: cada parte debe tener un propósito y límites comprensibles.

Dos significados diferentes de «módulo»
En esta sección, «módulo» significa subsistema lógico del videojuego (entrada, mundo, renderizado).

### Términos clave

| Término | Definición |
| --- | --- |
| Módulo o subsistema | Parte del proyecto responsable de un conjunto delimitado de tareas. |
| Responsabilidad | Función o conjunto de funciones que corresponde mantener a un módulo. |
| Interfaz pública | Tipos y funciones que otras partes pueden utilizar sin conocer detalles internos. |
| Implementación | Código concreto que desarrolla las operaciones anunciadas por la interfaz. |
| Archivo de encabezado (`.h`) | Archivo que suele contener declaraciones compartidas por varios archivos fuente. |
| Archivo fuente (`.cpp`) | Unidad de compilación que contiene implementaciones y puede usar encabezados. |
| Cohesión | Grado en que los elementos de un módulo están relacionados por su propósito. |
| Acoplamiento | Grado de dependencia entre módulos. En general interesa evitar dependencias innecesarias. |
| Encapsulación | Ocultar los detalles internos y ofrecer únicamente las operaciones necesarias. |
| Dependencia circular | Situación en que módulos se requieren mutuamente, directa o indirectamente. |
| Contrato | Acuerdo sobre parámetros, unidades, resultados y obligaciones de una función o interfaz. |

### Cada módulo responde una pregunta concreta.

- `Entrada`: ¿qué quiere hacer el jugador?
- `Mundo`: ¿qué estado tienen los objetos y cómo cambia?
- `Renderizador`: ¿cómo se dibuja ese estado?
- `Recursos`: ¿qué modelos y texturas están disponibles?
- `Aplicacion` o `Game Loop`: ¿en qué orden se coordinan los anteriores?

Estos intercambian información, por ejemplo, Entrada entrega AccionesJugador. Mundo recibe esas acciones y dt, y actualiza una posición. Renderizador recibe un estado actualizado y lo dibuja. Así, un cambio de teclado por gamepad no obliga a reescribir el módulo de movimiento.

- `main.cpp` actúa como punto de inicio (Microsoft, s. f.-a). Un módulo puede reunir varias clases y funciones; no equivale necesariamente a una clase.

## Algoritmos y matemáticas

La organización del código es principalmente un problema de diseño de software, no de geometría 3D. Aun así, puede analizarse mediante relaciones formales:

- **Descomposición funcional:** separar el problema general en responsabilidades más pequeñas y cohesivas.
- **Definición de contratos:** especificar qué recibe y entrega cada interfaz (`AccionesJugador`, `EstadoMundo`, `float dt`).
- **Grafo de dependencias:** representar módulos como vértices y relaciones «usa» como aristas dirigidas.
- **Detección de ciclos:** buscar relaciones que fuerzan dependencias circulares innecesarias.
- **Ordenación topológica:** si el grafo de dependencias es acíclico, puede establecer un orden coherente para compilar o inicializar componentes.

Se representa formalmente como:

$$G = (V, E)$$

Donde $V$ es el conjunto de módulos y $E$ el conjunto de relaciones dirigidas. Por ejemplo, $\text{Mundo} \rightarrow \text{Entrada}$ significa que `Mundo` necesita un tipo declarado por `Entrada`. No significa que la entrada dependa de las reglas internas del mundo.

Propuesta inicial de flujo de datos:

```text
                  main.cpp / Game Loop
                          |
          +---------------+----------------+
          |               |                |
       Entrada          Mundo         Renderizador
          |               ^                ^
          +-- Acciones -->|                |
                          +-- Estado ------+
```

## Implementación general en C++

El esquema se distribuye en siete archivos de un mismo programa. Las tareas internas de cada módulo se indican mediante comentarios.

```text
ProyectoGPC/
├── include/
│   ├── Entrada.h
│   ├── Mundo.h
│   └── Renderizador.h
└── src/
    ├── Entrada.cpp
    ├── Mundo.cpp
    ├── Renderizador.cpp
    └── main.cpp
```

Archivo `include/Entrada.h`: declara qué entrega el subsistema de entrada.

```cpp
#pragma once

struct AccionesJugador {
    float ejeX = 0.0f;
    float ejeZ = 0.0f;
};

AccionesJugador leerAcciones();
```

Archivo `src/Entrada.cpp`: oculta el uso específico de raylib para consultar teclas.

```cpp
#include "Entrada.h"

AccionesJugador leerAcciones() {
    AccionesJugador acciones;
    // Consultar las teclas y traducirlas a ejeX y ejeZ.
    return acciones;
}
```

Archivo `include/Mundo.h`: define el estado del jugador y su actualización.

```cpp
#pragma once
#include "Entrada.h"

struct EstadoMundo {
    float x = 0.0f;
    float z = 0.0f;
    float velocidad = 3.0f;
};

void actualizarMundo(EstadoMundo& mundo,
                     const AccionesJugador& acciones, float dt);
```

Archivo `src/Mundo.cpp`: contiene las reglas de movimiento, sin llamar funciones de dibujo.

```cpp
#include "Mundo.h"

void actualizarMundo(EstadoMundo& mundo,
                     const AccionesJugador& acciones, float dt) {
    // Aplicar aquí las reglas de movimiento a partir de acciones y dt.
}
```

Archivo `include/Renderizador.h`: publica el contrato de dibujo.

```cpp
#pragma once
#include "Mundo.h"

void dibujarMundo(const EstadoMundo& mundo);
```

Archivo `src/Renderizador.cpp`: delimita el dibujo del estado del mundo.

```cpp
#include "Renderizador.h"
#include "raylib.h"

void dibujarMundo(const EstadoMundo& mundo) {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    // Dibujar los objetos según el estado del mundo.
    EndDrawing();
}
```

Archivo `src/main.cpp`: coordina los módulos, pero no asume sus tareas.

```cpp
#include "raylib.h"
#include "Entrada.h"
#include "Mundo.h"
#include "Renderizador.h"

int main() {
    InitWindow(800, 450, "Motor modular");
    SetTargetFPS(60);
    EstadoMundo mundo;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        AccionesJugador acciones = leerAcciones();
        actualizarMundo(mundo, acciones, dt);
        dibujarMundo(mundo);
    }

    CloseWindow();
    return 0;
}
```

Compilación ilustrativa para MinGW en Windows, suponiendo que las rutas de raylib ya están configuradas y que todos los archivos indicados existen:

```bash
g++ -std=c++17 -Iinclude -I"RUTA_RAYLIB_INCLUDE" src/main.cpp src/Entrada.cpp src/Mundo.cpp src/Renderizador.cpp -L"RUTA_RAYLIB_LIB" -lraylib -lopengl32 -lgdi32 -lwinmm -o juego.exe
```

Las cadenas `RUTA_RAYLIB_INCLUDE` y `RUTA_RAYLIB_LIB` son marcadores que deben sustituirse, no carpetas reales. En Code::Blocks se deben añadir los cuatro `.cpp` al proyecto y configurar las rutas y bibliotecas correspondientes en las opciones de construcción.

## Integración

| Módulo | Recibe | Entrega | Dependencia principal |
| --- | --- | --- | --- |
| Entrada | Estado de teclado/ratón comunicado por raylib. | `AccionesJugador`. | raylib para capturar señales. |
| Mundo | `AccionesJugador` y `dt`. | `EstadoMundo` actualizado. | Contrato de entrada; biblioteca matemática estándar. |
| Renderizador | Estado del mundo y cámara. | Dibujo de la escena. | raylib y el contrato del mundo. |
| Game Loop | Solicitud de cierre y medición temporal. | Secuencia de llamadas. | Interfaces públicas de los módulos. |
| Recursos (futuro) | Rutas o identificadores de modelos y texturas. | Recursos válidos durante su uso. | raylib y sistema de archivos. |

No se requiere que un módulo de colisiones conozca las teclas, ni que el módulo de entrada conozca cómo se dibuja el cubo. Esa es la ventaja práctica de los contratos.

**Pendiente:**
Lista final de subsistemas; responsables de cada archivo; contratos compartidos (posiciones, unidades y acciones); estructura de carpetas; reglas de inclusión; política para añadir o modificar interfaces de otros integrantes.

---

# Dependencias

## Fundamento

Las dependencias son los elementos que el software necesita para funcionar (Microsoft, s. f.-d).

En este proyecto, dependencias comprende las bibliotecas, herramientas, archivos y condiciones necesarios para compilar, enlazar, ejecutar y distribuir el videojuego. Deben identificarse tanto las dependencias externas, como raylib, como las relaciones entre módulos internos descritas en el tema anterior.

### Términos clave

| Término | Definición |
| --- | --- |
| Compilador | Traduce código fuente a código objeto o ejecutable; para este proyecto se utilizará GCC/MinGW mediante `g++`. |
| IDE | Entorno de desarrollo para editar y construir el proyecto; Code::Blocks no reemplaza al compilador. |
| Encabezado (`.h`) | Archivo de declaraciones necesarias para que el compilador reconozca funciones y tipos. |
| Biblioteca (`.a`, `.lib`) | Archivo que aporta implementaciones para el proceso de enlace. El formato depende de la plataforma y de la herramienta. |
| Enlazador (*linker*) | Combina archivos objeto con bibliotecas y resuelve referencias a funciones y símbolos. |
| Enlace estático | Incorpora a la construcción el código necesario de bibliotecas estáticas, sujeto a cómo se hayan construido. |
| Enlace dinámico | Deja dependencias de bibliotecas compartidas que deben estar disponibles durante la ejecución. |
| DLL | Biblioteca dinámica habitual en Windows; puede requerirse al ejecutar el `.exe`. |
| Cadena de herramientas (*toolchain*) | Compilador, enlazador, bibliotecas y utilidades usados conjuntamente. |
| Arquitectura objetivo | Plataforma de compilación, por ejemplo, Windows x86-64; ejecutable y bibliotecas deben ser compatibles. |
| Versión compatible | Edición de una dependencia cuya API, ABI y configuración funcionan con el proyecto. |
| Dependencia directa | Recurso que utiliza explícitamente el proyecto, como raylib. |
| Dependencia transitiva | Recurso requerido indirectamente por otra dependencia. |
| Reproducibilidad | Capacidad de construir el proyecto en otra máquina usando información suficiente sobre herramientas, versiones y configuración. |

### La construcción tiene varias etapas.

```text
 Código .cpp + encabezados .h
               |
        Preprocesamiento
               |
           Compilación
               |
       Archivos objeto (.o)
               |
 Enlace: objetos + biblioteca raylib + bibliotecas del sistema
               |
        Ejecutable (.exe)
               |
     Bibliotecas dinámicas requeridas (si las hay)
               |
            Ejecución
```

### Los errores indican etapas diferentes.

- `raylib.h: No such file or directory`: falta configurar la **búsqueda de encabezados**.
- `undefined reference to InitWindow`: el encabezado se encontró, pero falla el **enlace** con la biblioteca que implementa la función.
- `raylib.dll was not found`: la compilación pudo terminar correctamente, pero falta una biblioteca **en tiempo de ejecución**, si se usa una versión dinámica.
- `file format not recognized` u otros errores de arquitectura: puede existir incompatibilidad entre biblioteca, enlazador o plataforma.

- Registrar versión, arquitectura, modo de enlace y procedencia de las dependencias; acordar una configuración de referencia y documentar las variantes probadas (raylib-extras, s. f.).

## Algoritmos y matemáticas

La mayor parte de esta sección trata de compatibilidad de herramientas y no exige matemática avanzada. Son útiles los siguientes procedimientos:

| Procedimiento | Para qué sirve | Conocimientos necesarios |
| --- | --- | --- |
| Inventario de dependencias | Enumerar herramientas y recursos directos y transitivos. | Tablas, versiones, archivos y plataformas. |
| Verificación de compatibilidad | Comprobar arquitectura, API, modo de enlace y formatos. | Comparaciones y condiciones lógicas. |
| Construcción por etapas | Identificar si falla compilación, enlace o ejecución. | Flujo de procesos. |
| Grafo de dependencias | Representar bibliotecas y módulos requeridos. | Grafos dirigidos. |
| Orden de enlace | Proporcionar las bibliotecas necesarias para resolver símbolos; con GNU `ld` el orden puede importar, especialmente con bibliotecas estáticas. | Referencias entre objetos y bibliotecas. |
| Verificación de artefactos | Comprobar que existe el `.exe` y, si corresponde, las DLL y archivos de recursos requeridos. | Archivos y condiciones booleanas. |

Para formalizar una comprobación simple, la aplicación puede considerarse construible bajo un conjunto de condiciones:

$$C = H \land L \land A \land V$$

Donde $H$ indica encabezados disponibles, $L$ bibliotecas presentes, $A$ arquitectura/toolchain compatibles y $V$ versión de API adecuada. Esta fórmula es un modelo lógico de trabajo, no un algoritmo de detección automática de compatibilidad binaria. Para ejecutar con enlace dinámico también deben satisfacerse las dependencias de tiempo de ejecución.

Versionado
Los números de versión son datos que deben registrarse y verificar su compatibilidad. No es seguro asumir que dos versiones mayores o menores de raylib son intercambiables, ni que todas las bibliotecas siguen necesariamente la convención *SemVer*.

## Implementación general en C++

Inventario inicial del proyecto (no se fijan versiones no confirmadas):

| Elemento | Función | Información que se debe registrar |
| --- | --- | --- |
| C++ | Lenguaje del videojuego. | Estándar adoptado: se propone C++17. |
| GCC/MinGW | Compilar y enlazar en Windows. | Versión exacta, arquitectura y distribución de toolchain. |
| Code::Blocks | IDE. | Versión exacta y ruta al compilador configurado. |
| raylib | API de ventana, entrada, audio y gráficos 2D/3D. | Versión, arquitectura, biblioteca estática/dinámica y directorios. |
| Bibliotecas del sistema | Servicios que pueden ser necesarios al enlazar raylib en Windows. | Nombres y requisitos de la distribución usada; comúnmente `opengl32`, `gdi32`, `winmm`. |
| Recursos del juego | Modelos, texturas, shaders y sonidos. | Rutas relativas, formatos, licencia y responsable. |

```cpp
#include "raylib.h"

int main() {
    InitWindow(800, 450, "Prueba de dependencias");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
```

Configuración orientativa en Code::Blocks para Windows con MinGW:

1. Crear un proyecto **C++** y escoger el compilador GNU GCC/MinGW instalado.
2. En **Project → Build options**, seleccionar el proyecto y habilitar **C++17** (por ejemplo, con `-std=c++17` en las opciones del compilador si es necesario).
3. En **Search directories → Compiler**, agregar la carpeta que contiene `raylib.h`.
4. En **Search directories → Linker**, agregar la carpeta de bibliotecas compatibles con ese MinGW.
5. En **Linker settings**, enlazar raylib y, de acuerdo con la distribución de Windows utilizada, las bibliotecas necesarias del sistema. Una configuración habitual es `raylib`, `opengl32`, `gdi32`, `winmm`.
6. Si la distribución es **dinámica**, colocar las DLL requeridas en una ruta de carga válida durante la ejecución (por ejemplo, junto al `.exe`) y comprobar su procedencia.
7. Agregar todos los `.cpp` propios al proyecto, ejecutar **Build** y comprobar que se abre la ventana.

Una invocación ilustrativa fuera del IDE, reemplazando los directorios de ejemplo por rutas reales, es:

```bash
g++ -std=c++17 dependencias.cpp -I"RUTA_RAYLIB_INCLUDE" -L"RUTA_RAYLIB_LIB" -lraylib -lopengl32 -lgdi32 -lwinmm -o prueba.exe
```

Compatibilidad del enlace:
La línea anterior es una configuración frecuente de MinGW en Windows, no un comando universal para cualquier paquete de raylib. La biblioteca concreta puede requerir opciones adicionales, y deben coincidir la arquitectura y las condiciones de construcción de raylib con las del compilador. No se debe mezclar automáticamente una biblioteca preparada para MSVC con una cadena MinGW.

Registro recomendado para determinar en equipo:

```text
Sistema operativo:
Arquitectura objetivo (x86 / x86-64):
Version de Code::Blocks:?
Compilador y version (g++ --version):
Version de raylib:
Tipo de enlace (estatico / dinamico):
Ruta de headers:
Ruta de bibliotecas:
Bibliotecas enlazadas:
DLL necesarias, si corresponde:
Ruta de trabajo para assets:
Comando u opciones de compilacion:
Resultado de la prueba minima:
```

## Integración

| Elemento relacionado | Qué necesita de Dependencias | Qué entrega la gestión de dependencias |
| --- | --- | --- |
| Todos los módulos C++ | Encabezados, estándar de lenguaje, rutas y bibliotecas. | Entorno en el que pueden compilarse y enlazarse. |
| Renderizador / framebuffer | raylib y soporte gráfico del equipo. | Funciones de renderizado disponibles tras enlazar correctamente. |
| Entrada | Funciones de teclado, ratón y mando de raylib. | Acceso coherente a la API prevista. |
| Recursos | Archivos de modelos, imágenes, audio y shaders. | Convenciones de rutas y archivos requeridos al ejecutar. |
| Game Loop / aplicación | Ejecutable y entorno compatible. | Programa que puede inicializar, ejecutar y finalizar los subsistemas. |
| Equipo de desarrollo | Versiones y configuraciones de cada integrante. | Instrucciones reproducibles de compilación y prueba. |

## Dificultades y alternativas

| Dificultad | Alternativa |
| --- | --- |
| `undefined reference` a funciones de raylib. | Comprobar que la biblioteca se enlaza y que están presentes las dependencias del sistema requeridas. |
| El ejecutable no encuentra una DLL. | Confirmar si el enlace es dinámico y configurar la ubicación de las DLL auténticas y compatibles. |
| Bibliotecas de arquitectura o compilador incompatibles. | Usar una distribución de raylib compilada para la misma toolchain, arquitectura y configuración. |
| El juego funciona solo en una computadora. | Registrar versiones, rutas, opciones de compilación y archivos necesarios para ejecutarlo. |
| Fallan rutas de texturas o modelos al ejecutar desde Code::Blocks. | Definir un directorio de trabajo y usar rutas relativas consistentes; verificar los recursos con `FileExists()`. |

**Pendiente:**
Versiones y arquitectura reales de GCC/MinGW, Code::Blocks y raylib; si el enlace será estático o dinámico; opciones concretas de enlazador; carpeta común de recursos.

---

# Referencias

Barber, F., & Ferrís, R. (s. f.). *Tema 5: Subprogramas, programación modular*. Universidad de Valencia. [https://informatica.uv.es/iiguia/AED/teoria/apuntes/cuatr1/AED.Tema.05.pdf](https://informatica.uv.es/iiguia/AED/teoria/apuntes/cuatr1/AED.Tema.05.pdf)

Fiedler, G. (2004, 10 de junio). *Fix your timestep!*. Gaffer On Games. [https://gafferongames.com/post/fix_your_timestep/](https://gafferongames.com/post/fix_your_timestep/)

Microsoft. (s. f.-a). *Archivos de encabezado (C++)*. Microsoft Learn. [https://learn.microsoft.com/es-es/cpp/cpp/header-files-cpp?view=msvc-170](https://learn.microsoft.com/es-es/cpp/cpp/header-files-cpp?view=msvc-170)

Microsoft. (s. f.-b). *Duración de objetos y administración de recursos (RAII)*. Microsoft Learn. [https://learn.microsoft.com/es-es/cpp/cpp/object-lifetime-and-resource-management-modern-cpp?view=msvc-170](https://learn.microsoft.com/es-es/cpp/cpp/object-lifetime-and-resource-management-modern-cpp?view=msvc-170)

Microsoft. (s. f.-c). *Información básica de entradas*. Microsoft Learn. [https://learn.microsoft.com/es-es/windows/apps/develop/input/input-primer](https://learn.microsoft.com/es-es/windows/apps/develop/input/input-primer)

Microsoft. (s. f.-d). *Prácticas recomendadas para una cadena de suministro de software seguro*. Microsoft Learn. [https://learn.microsoft.com/es-es/nuget/concepts/security-best-practices](https://learn.microsoft.com/es-es/nuget/concepts/security-best-practices)

Raylib. (s. f.). *Raylib-quickstart [Repositorio de código]*. GitHub. [https://github.com/raylib-extras/raylib-quickstart](https://github.com/raylib-extras/raylib-quickstart)

Santamaría, R. (s. f.). *raylib quick reference card*. [https://www.raylib.com/cheatsheet/cheatsheet.html](https://www.raylib.com/cheatsheet/cheatsheet.html)

Universidad de Huelva. (s. f.). *Práctica 11: Mapas de sombras*. [https://www.uhu.es/francisco.moreno/gii_rv/practicas/practica11.htm](https://www.uhu.es/francisco.moreno/gii_rv/practicas/practica11.htm)
