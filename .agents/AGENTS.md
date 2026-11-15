# Instrucciones para agentes — Asteroids 2.5D

Aplicar a todo el proyecto.

## Proyecto y límites técnicos

Videojuego de acción espacial inspirado en Asteroids, desarrollado con un motor gráfico propio en C++. El entorno es tridimensional con estética 2.5D: combina naves y asteroides 3D generados proceduralmente con sprites 2D mediante billboarding para determinados objetos y efectos.

- Implementar algoritmos propios de transformaciones geométricas, proyección, rasterización, renderizado, iluminación y gestión de modelos 3D, además de movimiento, colisiones y mecánicas del juego.
- No sustituir el motor por Godot, Unreal Engine u otro motor preexistente. Una biblioteca auxiliar no queda aprobada por defecto: comprobar que su función no reemplace los algoritmos propios requeridos. No imponer todavía una biblioteca de ventana, entrada o presentación, ni un backend gráfico.
- La estética 2.5D no fija por sí sola el plano de movimiento, la cámara ni el modelo de colisión. Consultar las decisiones vigentes antes de asumir esas restricciones.
- Antes de conectar etapas gráficas, mantener explícitas las convenciones relevantes: ejes y orientación, unidades y ángulos, orden de matrices, espacios local/mundo/vista/proyección y tratamiento de profundidad y normales.
- Validar lo implementado con casos acordes al cambio: transformaciones conocidas, geometría degenerada, recorte y profundidad, o movimiento y colisiones según corresponda. No atribuir rendimiento sin mediciones ni afirmar validación visual solo porque compila.
- El punto de partida es C++20 con CMake: `asteroids/main.cpp` imprime «Hola mundo» y `asteroids/pruebaMallas/` conserva la creación y exportación de mallas previa. Esta descripción es inicial; verificar el código actual antes de actuar. No presentar los sistemas previstos como ya implementados.

## Trabajo en equipo

- **Contexto:** leer `docs/AsteroidDocs/Instrucciones para el equipo by MaxAl.md`, el tablón de tareas y la documentación vigente del tema. Seguir las instrucciones de la bóveda; recordar y sugerir su aplicación cuando se omitan.
- **Alcance:** respetar la tarea y el modo solicitado: explicar, proponer, estructurar o editar. «Solo este apartado» limita la edición; «por acá» no autoriza cambios. No adelantar implementación durante definiciones conceptuales.
- **Autoría:** identificar al usuario responsable; preguntarlo si falta. No modificar archivos o secciones firmados por otra persona sin permiso explícito del usuario, ni para corregir ortografía. Conservar firmas y restricciones del documento.
- **Firmas:** todo archivo creado identifica al usuario responsable. Cerrar el contenido generado con `Responsable: <nombre> | Agente: <agente> | Modelo: <modelo real> | Fecha: <AAAA-MM-DD HH:mm:ss ±HH:mm>`. Usar `America/Lima`, salvo indicación distinta; no inventar el modelo. Firmar también aportes a archivos existentes. Usar comentarios válidos en código; metadatos o nota asociada si el formato no admite firmas.
- **Dudas:** revisar respuestas existentes y preguntar lo necesario para cerrar decisiones. Evitar acumular pendientes o propuestas; avanzar con lo independiente sin inventar respuestas.
- **Evidencia:** distinguir hechos, propuestas y dudas. Incorporar las aclaraciones del usuario sobre el juego y el motor; consultar contradicciones. No inventar requisitos, fuentes ni contenido de entregables, ni restaurar decisiones descartadas desde documentación antigua.
- **Redacción:** usar tercera persona, impersonal o pasiva refleja, orientada al equipo; evitar segunda persona salvo para ampliar, detallar o explicar contenido del usuario. Conservar su estilo. Eliminar relleno, obviedades y redundancias. Ejemplo: `id: Identificador único`.
- **Consistencia:** mantener terminología, formatos y plantillas; comprobar coherencia entre requisitos del juego, convenciones matemáticas, código, diagramas e informes dentro del alcance. Ajustar el detalle a la etapa actual; comparar alternativas equivalentes.
- **Organización:** crear pocos archivos, sin duplicar contenido. Mantener el código en `asteroids/` y la documentación en `docs/AsteroidDocs/`. Conservar `asteroids/pruebaMallas/` como prueba independiente del programa principal. Las notas de la bóveda son Markdown y sus imágenes van en `assets/`; compilaciones y exportaciones temporales quedan fuera de la bóveda y excluidas de Git. No mover archivos existentes fuera del alcance solicitado. Enlazar solo notas existentes, salvo que se soliciten plantillas vacías.
- **Referencias en Obsidian:** evitar enlaces a archivos fuera de la bóveda; escribir su ruta relativa a la raíz del repositorio entre backticks, por ejemplo: `docs/requisitos.yml`. Reservar los enlaces internos para archivos existentes dentro de la bóveda.
- **Herramientas:** documentar en la bóveda; redactar informes en Typst y verificar su renderizado. Reportar errores de plantillas compartidas sin modificar su configuración fuera del alcance autorizado.
- **Git — rama:** no crear ramas ni cambiar de rama automáticamente. Si se está en `main` y no existe permiso explícito para trabajar allí, preguntar antes de ejecutar cualquier comando. Con ese permiso, trabajar en `main`; sin él, esperar confirmación del usuario de que ya está en una rama creada. Si la rama actual no consta en el contexto, preguntar antes de ejecutar comandos. Esta regla prevalece sobre la indicación de la bóveda de trabajar siempre en una rama distinta de `main`.
- **Git — cambios:** una vez resuelta la rama, revisar el estado, conservar cambios ajenos y usar commits por tarea con prefijos de la bóveda. No publicar ramas locales; el remoto mantiene `main`. Aplicar su prioridad en conflictos sin descartar silenciosamente trabajo local.
- **Cierre:** verificar los cambios e indicar resultado y limitaciones reales. Incentivar revisión, validación y corrección por el usuario. Trabajo realizado no equivale a aprobado.

Responsable: MaxAl | Agente: Codex | Modelo: GPT-6 | Fecha: 2026-11-14T19:55:01-05:00
