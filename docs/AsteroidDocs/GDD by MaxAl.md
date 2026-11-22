# Game Design Document: Asteroids 3D

## 1. Concepto General y Pilares
- **Género:** Arcade espacial 3D *roguelite* / supervivencia.
- **Referencias:**
  - *Gameplay:* **PokéBonk** (ritmo frenético, disparo automático, mejoras por cartas aleatorias al subir de nivel, entidades interactivas/tienda).
![[Pasted image 20261119152937.png|365]]
  - *Estética:* **DOOM (1996)** (contraste alto, estética 2.5D mediante combinación de geometría 3D y *sprites* 2D con *billboarding*).
  ![[Pasted image 20261119153034.png|399]]
- **Tecnología:** C++ con **motor gráfico por software desde cero**.
- **Capa de sistema (Raylib):** Se utiliza **exclusivamente** para crear la ventana, capturar entrada (`WASD + mouse`), gestionar audio básico (si aplica) y volcar el *framebuffer* generado por CPU a pantalla. **Prohibido** usar el renderizador 3D nativo de Raylib para la escena principal.

### Pilares de Diseño
1. **Motor propio primero:** Toda mecánica debe ser viable dentro de un rasterizador por software en C++ (colisiones simples, optimización de CPU, *low-poly*).
2. **Coherencia 3D con estética híbrida:** Nave y asteroides en 3D; enemigos, proyectiles, *power-ups* y objetos en *pixel art* 2D con *billboarding* esférico.
3. **Acción frenética de baja complejidad de estados:** Disparo automático, enemigos con IA directa (acercarse y atacar) y progresión rápida por sectores.
## 2. Alcance del MVP (Modo Supervivencia)

El MVP contempla un único modo de juego estructurado en **3 sectores + sala de jefe**:

1. **Sectores 1, 2 y 3:** El jugador sobrevive, destruye asteroides/enemigos, recolecta objetos y sube de nivel eligiendo **tarjetas aleatorias de mejora**. Al cumplir el objetivo del sector, se abre un **agujero de gusano** hacia el siguiente.
2. **Sector de Jefe Final:** El agujero de gusano del tercer sector lleva a una arena exclusiva contra el jefe final.
3. **Escape:** Al derrotar al jefe, se abre el agujero de gusano final hacia el planeta destino (victoria).

| Prioridad | Elementos incluidos |
| :--- | :--- |
| **Must Have (MVP)** | Movimiento 3D con inercia residual, cámara libre (`WASD + mouse`), disparo láser automático desde torretas, asteroides procedurales con empuje al destruirse, enemigos 2D (*billboarding* esférico), barreras visibles del mapa, sistema de mejoras por nivel, 3 sectores + jefe, HUD 2D básico. |
| **Should Have** | Entidades interactivas / tienda en el mapa (estilo Meowth en PokéBonk), habilidades *Ultimate*, variedad de patrones de ataque desbloqueables. |
| **Out of Scope (Post-MVP)** | Mecánica de embestida/*dash*, segundo modo de juego, colisiones físicas entre fragmentos de asteroides destruidos. |

## 3. Núcleo de Gameplay y Mecánicas

### 3.1. Movimiento, Cámara y Controles
- **Entrada:** `WASD` + Ratón.
- **Navegación 3D:** Movimiento en los 3 ejes con rotación por **cabeceo (*pitch*)** y **guiñada (*yaw*)** (evitar desplazamiento rígido sin rotación).
- **Inercia / "Resbalón":** Al dejar de acelerar, la velocidad de la nave decae drásticamente hasta una **velocidad mínima residual fija** (casi imperceptible, valor por calibrar en prototipo). La nave nunca se detiene a `0.0` absoluto.
- **Cámara libre:** El ratón permite mirar alrededor de forma independiente; el centro de la cámara **no** está bloqueado al vector de movimiento de la nave.

### 3.2. Espacio 3D y Barreras
- **Entorno cerrado:** Volumen 3D delimitado por **barreras visibles** en los 3 ejes (referencia visual: *World Border* de Minecraft).
- **Referencia de escala:** El tamaño exacto se ajustará en gameplay, pero debe permitir recorrer de una esquina a la opuesta (con $z$ constante) en **~1 minuto** a velocidad base sin mejoras.

### 3.3. Combate y Progresión
- **Arma principal:** Láser con **disparo automático** originado desde puntos de ataque específicos (torretas) en el modelo 3D de la nave.
- **Mejoras:** Al subir de nivel se presentan tarjetas aleatorias que mejoran estadísticas o desbloquean nuevas formas de ataque.
- **Escalado de dificultad:** La vida de asteroides y enemigos escala progresivamente, pero a un ritmo menor que la curva de poder del jugador (pudiendo alcanzarlo si el jugador progresa lento o llega a su tope).

### 3.4. Asteroides Procedurales
- **Física al destruirse:** Emiten un **vector de fuerza radial** que empuja a otros asteroides cercanos.
- **Fragmentación (Optimización MVP):** Los trozos resultantes son puramente visuales (**sin colisión**) y desaparecen tras pocos segundos para ahorrar CPU.

> [!todo] Algoritmo de generación de asteroides (Por completar — Max)
> Parámetros iniciales (asumiendo unidad de medida calibrada):
> - $r \in [2, 9]$ Radio variable del asteroide promedio
> - $n \in [4, 8]$ Cantidad de puntos de deformidad
> - $w \in [1, 5]$ El peso (que tanto se deforma)
> 
> Puntos aleatorios de la malla esférica con ubicación recalculada: $([2, r-1], [2, r-1], [2, r-1])$

### 3.5. Enemigos y Spawning
- **Tipos:** Aliens en naves y monstruos espaciales (animados en *pixel art* 2D).
- **IA simplificada:** Todos comparten un objetivo directo: acercarse al jugador y disparar o atacar cuerpo a cuerpo. Sin máquinas de estado complejas.
- **Generación aleatoria:** Controlada por un director de dificultad que evalúa:
  1. Posición relativa al jugador (evitar *spawns* encima de la nave).
  2. Cantidad total activa.
  3. Proporciones entre tipos de enemigos.

## 4. Dirección Artística y Mapeo al Pipeline

| Elemento | Tipo de Activo | Técnica de Renderizado |
| :--- | :--- | :--- |
| **Nave principal** | Modelo 3D *low-poly* (bocetos propios) | Malla poligonal + normales + iluminación básica |
| **Asteroides** | Modelo 3D *low-poly* procedural | Generación por parámetros + sombreado plano/básico |
| **Enemigos (Aliens)** | *Sprites* 2D *pixel art* animados | *Billboarding* esférico + *alpha testing* |
| **Proyectiles, Power-ups, Tienda/Objetos** | *Sprites* 2D | *Billboarding* esférico |
| **Barreras del sector** | Geometría / Planos límite | Renderizado de malla/rejilla translúcida o líneas 3D |
| **HUD** | Capa 2D (layout final por definir) | Dibujado 2D al final del frame sobre el *framebuffer* |

**Elementos requeridos en el HUD:** Ataques activos y nivel de mejora, indicador de *Ultimate*, vida, nivel/XP, objetos/mejoras pasivas y radar 3D/2D.

## 5. Pipeline del Motor Gráfico

```mermaid:
flowchart TB
    subgraph F1 ["1. Geometría y Espacio"]
        direction LR
        A["Geometría 3D<br/>(OBJ / Procedural)"]
        B["Sprites 2D<br/>(Billboards)"]
        C["Transformaciones<br/>(Modelo → Mundo)"]
        D["Cámara Libre<br/>(Vista / View)"]
        A --> C
        B --> C
        C --> D
    end

    subgraph F2 ["2. Proyección y Rasterización"]
        direction RL
        E["Proyección Perspectiva<br/>(Clip)"]
        F["Clipping<br/>(Frustum / Planos)"]
        G["Rasterización<br/>(DDA, Bresenham, Triángulos)"]
        E --> F --> G
    end

    subgraph F3 ["3. Sombreado y Salida"]
        direction LR
        H["Z-Buffer / Texturas UV<br/>/ Iluminación"]
        I["Capa HUD 2D<br/>(Overlay)"]
        J["Framebuffer<br/>(CPU)"]
        K["Raylib"]
        L(["Pantalla"])
        H --> I --> J --> K --> L
    end

    F1 --> F2 --> F3
````

## 6. Contratos Técnicos entre Módulos

> [!warning] Regla de integración
> 
> Ningún módulo debe depender de la implementación interna de otro. Todos se comunican mediante estructuras de datos compartidas (`Math`, `Mesh`, `Framebuffer`, `Entity`). Todo esto se puede consultar en [[Contratos by MaxAl]]

1. **Matemáticas (`Christian`) $\rightarrow$ Todos:** Provee `Vec2`, `Vec3`, `Vec4`, `Mat4`, operaciones vectoriales/matriciales, matriz de vista (cámara libre), matriz de proyección y _clipping_.
2. **Geometría (`Max`) $\rightarrow$ Renderizado (`Daniel`):** Entrega estructuras `Mesh` estandarizadas (`std::vector<Vec3> vertices`, `std::vector<Face> faces`, `normales`, `UVs`) tanto desde `.obj` como desde el generador procedural de asteroides
3. **Sistemas/Sprites (`Gabo`) $\rightarrow$ Renderizado (`Daniel`):** Entrega entidades _billboard_ (posición 3D, escala, referencia a textura/frame de animación) para que el rasterizador las proyecte como _quads_ orientados a la cámara respetando el _Z-Buffer_.
4. **Arquitectura (`Lesly`) $\rightarrow$ Todos:** Provee el `GameLoop` con `deltaTime`, el `InputState` abstraído de Raylib y el `Framebuffer` (array de píxeles + ancho/alto) donde `Daniel` y `Gabo` (HUD) escriben antes del volcado a pantalla.
## 7. Seguimiento y Tareas

La delegación de responsabilidades, los entregables por integrante y el checklist de arranque se gestionan en [[Tablón de tareas by MaxAl|Tablón de tareas]].

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-19 15:15:00 -05:00 -->