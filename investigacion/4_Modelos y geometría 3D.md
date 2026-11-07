# 4. Modelos y geometría 3D

> Investigación para el motor propio de **Asteroids 2.5D** en C++.

## Objetivo

Representar mallas de forma sencilla, cargarlas y exportarlas en OBJ, y generar
asteroides low-poly de forma procedural.

## Representación de mallas

Una malla se compone de vértices y caras. La forma más práctica es usar índices:

```cpp
struct Vertex {
    Vec3 position;
    Vec3 normal;
    float u, v;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices; // 3 índices por triángulo
};
```

- **Vértice:** posición, normal y UV. Opcionalmente color o tangente.
- **Índice:** referencia a un vértice; evita duplicar datos.
- **Triángulos:** toda cara con más de tres lados se triangula antes de dibujar.
- **Buffer de índices:** permite compartir vértices y mejorar la caché.

## Caras y orientación

- El orden de los vértices define el **winding** (horario o antihorario).
- Convención habitual: antihorario = cara frontal.
- La normal de la cara se obtiene con el producto cruz:

```text
n = normalize(cross(b - a, c - a))
```

- Para ver ambas caras se puede desactivar el *culling* o dibujar dos veces.

## Normales

- **Normal de cara:** constante en todo el triángulo; ideal para low-poly.
- **Normal de vértice:** promedio de las normales de las caras que comparten el
  vértice; produce sombreado suave.
- Normalizar siempre después de interpolar.
- Al aplicar una transformación con escala no uniforme, transformar las normales
  con la inversa traspuesta de la matriz del modelo.

## Formato OBJ

Formato de texto, sencillo y muy extendido.

```text
# comentario
o Nombre
v  x y z          # posición
vn x y z          # normal
vt u v            # coordenada de textura
f  i/j/k ...      # cara: vértice/UV/normal
```

- Los índices empiezan en **1**, no en 0.
- Una cara puede tener 3 o más vértices; hay que triangularla.
- `f 1//1` indica que no hay UV para ese vértice.
- Al exportar, escribir `v`, `vn` y `vt` antes de las caras.
- Al importar, tolerar comentarios, líneas vacías y caras con distinto formato.

## Generación procedural de asteroides

Enfoque recomendado: partir de una esfera low-poly y deformarla.

1. Crear un **icosaedro** (12 vértices, 20 caras) o subdividir una esfera.
2. Para cada vértice, desplazarlo a lo largo de su normal una cantidad aleatoria.
3. Usar una función de ruido coherente (Perlin/Simplex) para que las
   irregularidades sean continuas y no puro ruido blanco.
4. Recalcular normales por cara para obtener el aspecto facetado.
5. Escalar el resultado con un radio y una elongación aleatoria.
6. Variar semilla, amplitud y frecuencia por asteroide.

```text
posicion_final = normal * radio * (1 + amplitud * ruido(posicion * frecuencia))
```

Consejos:

- Usar la misma semilla para poder reproducir un asteroide.
- Generar 3–4 variantes y reutilizarlas con rotaciones y escalas distintas.
- Evitar demasiados triángulos: 20–200 por asteroide es suficiente.

## Geometría low-poly

- Menos vértices y caras, pero siluetas claras.
- Normales por cara (flat shading) para acentuar los planos.
- Mezclar tamaños grandes y pequeños para dar variedad visual.
- La rotación del asteroide aporta mucho más que el detalle geométrico.
- Cuidar el *silhouette*: es lo que el jugador reconoce en movimiento.

## Aplicación al proyecto

- [ ] Definir `Vertex` y `Mesh` estables.
- [ ] Exportar una malla manual a `.obj` (ya implementado en `ejemplo_obj`).
- [ ] Cargar un `.obj` simple con `v`, `vn`, `vt` y `f`.
- [ ] Triangular caras al importar.
- [ ] Generar asteroides con icosaedro + ruido + flat shading.

## Referencias

- Especificación informal del formato OBJ.
- *Polygonal Mesh Processing* — Botsch et al.
- Documentación de ruido Perlin/Simplex.
