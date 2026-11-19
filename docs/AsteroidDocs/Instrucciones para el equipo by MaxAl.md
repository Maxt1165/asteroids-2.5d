# Instrucciones para el equipo

## Disposiciones generales

- Tarea hecha no significa completada; todo aporte queda sujeto a observaciones, pruebas y revisión.
- Mantener la misma terminología en el código, la bóveda y los documentos de diseño.
- No modificar texto, código o archivos ajenos sin autorización de la persona dueña del mismo (ni para corregir ortografía).
- Respetar los límites técnicos de [[GDD]]: los algoritmos de transformaciones, proyección, rasterización, Z-Buffer, iluminación y geometría son propios en C++20; Raylib se usa únicamente en `asteroids/src/core/` para ventana, entrada y volcado del *framebuffer*.

## Repartición y seguimiento de tareas

- Consultar las tareas asignadas y los entregables por integrante en [[Tablón de tareas by MaxAl|Tablón de tareas]].
- Antes de implementar código de un módulo (`asteroids/src/core/`, `math/`, `render/`, `geometry/`, `systems/`), revisar las convenciones y estructuras compartidas en [[diseño/Decisiones de diseño|Decisiones de diseño]] y [[diseño/Contratos|Contratos]].
- No acumular pendientes ni asumir convenciones no acordadas; resolver dudas con el equipo antes de avanzar en puntos compartidos.

## Revisión y finalización

- Validar cada cambio con pruebas acordes al módulo (transformaciones conocidas, geometría degenerada, profundidad, compilación en Linux y Windows).
- Marcar un ítem del tablón como completado (`[x]`) únicamente tras verificar su funcionamiento y revisión.

## Git

Flujo de trabajo diario recomendado (si aún no tienes una rama, parte desde el paso 7):

1. Verificar el estado del repositorio con `git status`.
2. Confirmar tus cambios en tu rama local:
```sh
git add .
git commit -m "prefijo: descripción breve del cambio"
```
3. Cambiar a la rama `main`:
```sh
git checkout main
```
4. Traer los cambios del repositorio remoto y fusionar tu rama:
```sh
git pull
git merge nombreDeTuRama
```
5. Subir los cambios integrados a `main`:
```sh
git push
```
6. Si deseas seguir trabajando en la misma rama, actualiza tu rama con `main`:
```sh
git checkout nombreDeTuRama
git merge main
```
7. Si deseas crear una rama nueva:
```sh
git checkout -b nombreDeTuNuevaRama
```

### Para recordar
- Trabajar siempre en una rama propia (salvo autorización explícita para trabajar en `main`).
- Ante conflictos, priorizar los cambios de `main` y reintegrar el trabajo local sin descartarlo silenciosamente.
- **No** publicar ramas locales en el remoto; `origin` mantiene únicamente `main`.
- Para consultar en qué rama estás, usar `git status` o `git branch`.
- Mantener un equilibrio en los commits: ni un solo commit por rama, ni un commit por línea; confirmar al completar una unidad lógica de trabajo.
- Todo commit debe iniciar con un prefijo según el tipo de cambio:

| Prefijo | Significado | Ejemplo |
| :--- | :--- | :--- |
| `obsidian:` | Cambios en la bóveda de Obsidian | `git commit -m "obsidian: enlazar notas de matemáticas"` |
| `docs:` | Añadido o modificado un archivo de documentación | `git commit -m "docs: actualizar contratos de Framebuffer"` |
| `fix:` | Arreglo de errores o *bugs* | `git commit -m "fix: corregir normal invertida en malla"` |
| `feat:` | Añadida una funcionalidad | `git commit -m "feat: implementar matriz de vista"` |
| `act:` | Actualización general sin ser un error (estructura, config) | `git commit -m "act: ajustar CMake para compilación Windows"` |
| `rm:` | Eliminación de archivos | `git commit -m "rm: quitar archivo temporal de prueba"` |
| `mv:` | Movimiento o renombrado de archivos | `git commit -m "mv: reubicar notas de diseño"` |

- Los prefijos pueden combinarse cuando un commit abarca más de un tipo, por ejemplo: `git commit -m "obsidian docs: reorganizar notas de diseño"`.

### Enlaces de interés
- [Git: documentación oficial en español](https://git-scm.com/book/es/v2)
- [Git: referencia de comandos](https://git-scm.com/docs)
- [GitHub: resolver conflictos de fusión](https://docs.github.com/es/pull-requests/collaborating-with-pull-requests/addressing-merge-conflicts)
- [Learn Git Branching](https://learngitbranching.js.org/?locale=es_ES): herramienta interactiva para practicar ramas y fusiones.
- [Git: guía visual](https://ndpsoftware.com/git-cheatsheet.html): visualización del efecto de los comandos en ramas y repositorio.

## Obsidian

La bóveda de Obsidian (`docs/AsteroidDocs/`) forma parte del repositorio Git y centraliza la bitácora y documentación técnica del proyecto.

### Documentación de las tareas

1. Verificar la tarea asignada en [[Tablón de tareas by MaxAl|Tablón de tareas]].
2. Documentar el avance o investigación en una nota propia dentro de `docs/AsteroidDocs/`, con un nombre descriptivo de la tarea (evitar nombres genéricos como `Notas1.md`, `Intento3.md` o `Documentacion.md`).
3. Si una nota crece demasiado, dividirla enlazando notas nuevas dentro de la bóveda:
```markdown
[[Nombre del archivo]]
[[Nombre del archivo|Texto que deseas mostrar]]
```
   Si creas un enlace antes de crear el archivo y lo abres desde Obsidian, la nota se creará en la raíz de la bóveda y deberá moverse a la carpeta correspondiente.
4. Guardar todas las imágenes en `docs/AsteroidDocs/assets/`.

### Autoría y enlaces

- Firmar al final de cada archivo o aporte con el nombre del integrante (en comentarios `<!-- ... -->` si se desea mantener oculto en vista de lectura).
- Evitar editar archivos creados por otra persona sin permiso; si se autoriza un aporte en una nota ajena, añadirlo al final con firma propia.
- Reservar los enlaces internos `[[...]]` para notas existentes dentro de la bóveda. Para referenciar código o archivos fuera de la bóveda (por ejemplo `asteroids/src/math/vec.hpp`), escribir su ruta relativa a la raíz del repositorio entre backticks.

### Enlaces de interés
- [Obsidian: documentación oficial en español](https://obsidian.md/es/help)
- [Sintaxis Markdown de Obsidian](https://help.obsidian.md/syntax)
- [Enlaces internos](https://help.obsidian.md/links)
- [Propiedades de notas](https://help.obsidian.md/properties)
- [Organización de archivos y carpetas](https://help.obsidian.md/files-and-folders)

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-19 15:24:00 -05:00 -->
