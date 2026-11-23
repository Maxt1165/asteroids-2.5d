# Tablón de tareas

## Aclaraciones generales

La planificación técnica y las convenciones compartidas se rigen por [[GDD by MaxAl]], [[Decisiones de diseño by MaxAl|Decisiones de diseño]] y [[Contratos by MaxAl|Contratos]].

### Checklist de arranque

- [x] Definir en GitHub la estructura de carpetas del repositorio (`asteroids/src/core`, `asteroids/src/math`, `asteroids/src/render`, `asteroids/src/geometry`, `asteroids/src/systems`, `asteroids/assets/`, `docs/`).
- [x] Acordar las cabeceras base (`Vec3`, `Mat4`, `Mesh`, `Framebuffer`) para que los 5 prototipos compilen con los mismos tipos.
- [x] Completar la sección **3.4 (Algoritmo de asteroides)** de [[GDD by MaxAl]] con los apuntes pendientes.

## Tareas por integrante

### Lesly — Arquitectura del Motor
- [ ] Implementar *game loop* y cálculo de `deltaTime`.
- [ ] Definir gestión de memoria, estructura de módulos y dependencias.
- [ ] Integrar **Raylib** en `asteroids/src/core/` (ventana, entrada `WASD + mouse` y volcado de `Framebuffer`).

### Christian — Matemáticas y Cámara 3D
- [ ] Completar operaciones de vectores (`Vec2`, `Vec3`, `Vec4`) y matrices (`Mat4`).
- [ ] Implementar transformaciones locales/globales.
- [ ] Implementar cámara libre (ratón independiente del movimiento).
- [ ] Implementar proyección perspectiva y *clipping*.

### Daniel — Renderizado y Rasterización
- [ ] Implementar algoritmos DDA y Bresenham.
- [ ] Implementar rasterización de triángulos/polígonos.
- [ ] Implementar *Z-Buffer* sobre `Framebuffer`.
- [ ] Implementar mapeo UV de texturas, iluminación básica y *pipeline* de dibujo.

### Max — Modelos, Geometría 3D + Gestión y Gameplay
- [ ] Gestión del proyecto, diseño, *gameplay*, testeo, apoyo en arquitectura y resolución de vacíos.
- [x] Implementar cargador `.obj` que genere `ast::Mesh` válida (mallas, vértices, caras, normales).
- [x] [[Nave byMaxAl|Modelar la nave low-poly.]]
- [x] Implementar generador procedural de asteroides.

### Gabo — Sprites, Billboards y Sistemas
- [ ] Implementar *sprites* 2D en espacio 3D y *billboarding* esférico.
- [ ] Integrar animaciones *pixel art* y HUD 2D.
- [ ] Implementar física de movimiento (inercia residual), colisiones y lógica base de entidades.

## Entregables

### Primer Entregable (Prototipos)
- [ ] **Lesly:** Ventana Raylib funcional que dibuja un *framebuffer* de píxeles desde CPU a 60 FPS y reporta `deltaTime` + entrada.
- [ ] **Christian:** Librería matemática (`Vec`/`Mat`) con pruebas de transformación de vértices y proyección 3D $\rightarrow$ 2D con cámara móvil.
- [ ] **Daniel:** Rasterizador capaz de dibujar un cubo/malla rotando con *Z-Buffer* y relleno sólido/texturizado sobre el *framebuffer*.
- [ ] **Max:** Cargador `.obj` funcional + prototipo del algoritmo procedural de asteroides exportando `Mesh` válida.
- [ ] **Gabo:** Prototipo de *billboarding* esférico (*sprite* mirando siempre a cámara respetando profundidad) + colisión esfera-esfera básica.

## Fechas de entrega

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:22:00 -05:00 -->
