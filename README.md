# Asteroids 2.5D

Proyecto en C++20. El programa principal imprime `Hola mundo` y sirve como punto de partida para el juego.

## Estructura

- `asteroids/main.cpp`: programa principal.
- `asteroids/pruebaMallas/`: código previo de creación y exportación de mallas, con sus estructuras en `src/` y modelos de referencia en `obj/`.
- `asteroids/cmake/windows.cmake`: toolchain para compilación cruzada con MinGW.
- `docs/AsteroidDocs/`: investigación y documentación, incluidas sus imágenes.

## Compilar y ejecutar

Requisitos: CMake 3.20 o superior y un compilador compatible con C++20.
Ejecuta estos comandos desde la raíz del repositorio:

```sh
cmake -S asteroids -B build
cmake --build build
./build/asteroids
```

## Prueba de mallas

La compilación anterior también crea `pruebaMallas`. Actualmente exporta una pirámide con 18 vértices y 6 triángulos. Indica una ruta de salida para conservar los modelos de referencia:

```sh
./build/pruebaMallas/pruebaMallas build/Piramide.obj
```

También puedes compilar la prueba de forma independiente:

```sh
cmake -S asteroids/pruebaMallas -B build/prueba-mallas
cmake --build build/prueba-mallas
./build/prueba-mallas/pruebaMallas build/prueba-mallas/Piramide.obj
```

Los comandos de ejecución corresponden a una compilación de configuración única en Linux. En Windows, los ejecutables tienen extensión `.exe`; algunos generadores los colocan en `Debug/` o `Release/`.


Las compilaciones, los temporales y la configuración local de Obsidian se excluyen mediante `.gitignore`. Los archivos `.obj` de `pruebaMallas/obj/` son modelos 3D y sí forman parte del proyecto.
