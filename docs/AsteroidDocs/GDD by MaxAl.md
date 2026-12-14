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

El MVP contempla un único modo de juego estructurado en **3 sectores** con enfrentamiento contra un **jefe final** al cierre del tercero:

1. **Sectores 1 y 2:** El jugador sobrevive **3 minutos**, destruye asteroides/enemigos, recolecta XP y sube de nivel eligiendo **tarjetas aleatorias de mejora**. Cumplido el tiempo, se abre un **agujero de gusano** de acceso manual; si el jugador permanece en el sector sin entrar, el ratio de aparición y el daño de enemigos y asteroides aumentan linealmente.
2. **Sector 3 y Jefe Final:** Tras sobrevivir **3 minutos** se abre el agujero de gusano, pero al intentar ingresar aparece el **jefe final**. Derrotar al jefe habilita el acceso definitivo al agujero de gusano para escapar y completar el nivel (victoria).

| Prioridad                   | Elementos incluidos                                                                                                                                                                                                                                                                              |
| :-------------------------- | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Must Have (MVP)**         | Movimiento 3D con inercia residual, cámara libre (`WASD + mouse`), disparo láser automático desde torretas, asteroides procedurales con empuje al destruirse, enemigos 2D (*billboarding* esférico), barreras visibles del mapa, sistema de mejoras por nivel, 3 sectores + jefe, HUD 2D básico. |
| **Should Have**             | Entidades interactivas / tienda en el mapa (estilo Meowth en PokéBonk), habilidades *Ultimate*, variedad de patrones de ataque desbloqueables.                                                                                                                                                   |
| **Out of Scope (Post-MVP)** | Mecánica de embestida/*dash*, segundo modo de juego, colisiones físicas entre fragmentos de asteroides destruidos.                                                                                                                                                                               |
|                             |                                                                                                                                                                                                                                                                                                  |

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
- **Estadísticas base del jugador:** `100` HP, `2` proyectiles cada `1 s` con `10` de daño por proyectil, daño crítico base `×1.5`.
- **Regeneración base:** Activa por tramos según el HP actual respecto al HP máximo (cada `1 s` base):
  - `> 70%` HP: `5%` del HP máximo por intervalo.
  - `50% – 69%` HP: `10%` del HP máximo por intervalo.
  - `< 50%` HP (`≤ 49%`): `15%` del HP máximo por intervalo.
- **Mejoras:** Al subir de nivel se presentan tarjetas aleatorias que mejoran estadísticas o desbloquean nuevas formas de ataque. Adicionalmente, los *power-ups* del entorno se obtienen recogiendo una **baliza de mejora** que otorga una mejora aleatoria, la cual se muestra en pantalla después de recogerla.
- **Escalado de dificultad:** La vida de asteroides y enemigos escala progresivamente, pero a un ritmo menor que la curva de poder del jugador (pudiendo alcanzarlo si el jugador progresa lento o llega a su tope).
- **Experiencia y curva de niveles:**
  - **XP base inicial:** Asteroide `5 XP`; enemigo `3 XP`. El XP otorgado por los enemigos escala al mismo ritmo que su vida, ratio de aparición y daño.
  - **Progresión de nivel:** Nivel `1 → 2` requiere `20 XP`. La curva de XP requerida por nivel sigue un crecimiento **exponencial** (niveles iniciales rápidos y requisito creciente conforme avanza, con factor de crecimiento por calibrar en pruebas).

#### Sectores y condición de avance

| Sector | Objetivo | Transición y condición especial |
| :--- | :--- | :--- |
| **Sector 1** | Sobrevivir `3 min` | Abre agujero de gusano de entrada manual. Si el jugador no entra, el ratio de aparición y el daño de enemigos y asteroides crecen linealmente (ecuación pendiente de calibrar con los ratios base tras pruebas de *gameplay*). |
| **Sector 2** | Sobrevivir `3 min` | Misma premisa que el Sector 1: apertura manual del agujero de gusano y escalado lineal de aparición y daño al permanecer en el sector. |
| **Sector 3** | Sobrevivir `3 min` + derrotar al jefe | Abre agujero de gusano tras `3 min`; al intentar entrar aparece el **jefe final**. Al derrotarlo se habilita el acceso al agujero de gusano para finalizar el nivel. |

#### Tarjetas de mejora

Los incrementos porcentuales se aplican de forma **estática sobre el valor vigente** en el momento de tomar la tarjeta (por ejemplo, `+15%` de HP sobre `100` pasa permanentemente a `115`), salvo que una tarjeta indique explícitamente acumulación porcentual compuesta. Las estadísticas que pueden romper el balance (como **Evasión**, **Defensa** o **Probabilidad de crítico**) tendrán un **tope máximo razonable** por definir mediante pruebas de *gameplay*; las estadísticas escalables base (HP, daño, regeneración) no comparten ese límite restrictivo.

| Tarjeta | Efecto | Notas |
| :--- | :--- | :--- |
| **Daño** | `×1.5` al daño | Multiplicador directo sobre el daño actual. |
| **Proyectiles** | `+1` proyectil | Aumenta el número de proyectiles por disparo. |
| **Evasión** | Invulnerabilidad `0.75 s` al chocar | Se activa tras recibir una colisión. Sujeta a tope máximo por calibrar. |
| **Alcance** | `+15%` al alcance de proyectiles | Aplicado sobre el alcance vigente. |
| **HP máximo** | `+15%` de HP | Aplicado sobre el HP vigente al elegir la mejora. |
| **Probabilidad de crítico** | `+5%` | Suma directa de probabilidad crítica. Sujeta a tope máximo por calibrar. |
| **Daño crítico** | `+15%` | Suma `+0.15` al multiplicador crítico (`1.5` → `1.65` → `1.80`, etc.). |
| **Regeneración** | `+10%` a la cantidad curada | Suma el `10%` del porcentaje vigente de curación (ej. `5%` → `5.5%` cada `1 s`). |
| **Velocidad de regeneración** | `-15%` al intervalo de curación | Multiplica el intervalo vigente por `0.85` (`1 s` → `0.85 s` → `0.7225 s`…) hasta un tope mínimo de `0.3205 s`. |
| **Velocidad de ataque** | `+15%` | Reduce el intervalo entre disparos según cadencia vigente. |
| **Ataque teledirigido** | Desbloquea nuevo ataque teledirigido | `1.5×` velocidad de ataque y `1.5×` daño respecto al proyectil base. |
| **Defensa** | `+2.5%` (`+0.025` interno) | Reducción de daño: `daño_recibido = daño * (1 - defensa)` con `defensa` en formato decimal (`[0, 1)`). Sujeta a tope máximo por calibrar. |

#### Jefe final (estadísticas de referencia)

Dimensionado para ofrecer un combate de al menos **`1 min`** frente al jugador esperado al cierre del Sector 3 (sujeto a calibración según DPS real en pruebas):
- **HP:** `6000`
- **Ataque a distancia:** Proyectiles de `40` de daño.
- **Ataque de embestida:** `70` de daño por impacto.

### 3.4. Asteroides Procedurales
- **Física al destruirse:** Emiten un **vector de fuerza radial** que empuja a otros asteroides cercanos.
- **Fragmentación (Optimización MVP):** Los trozos resultantes son puramente visuales (**sin colisión**) y desaparecen tras pocos segundos para ahorrar CPU.

#### Algoritmo de generación procedural (Icosfera deformada)

1. **Malla base (icosfera de 1 subdivisión):** Se parte de un icosaedro regular inscrito en la esfera unitaria (12 vértices, 20 triángulos CCW) y se subdivide cada triángulo en 4 usando los puntos medios de sus aristas normalizados a $\|\hat{v}_k\| = 1$. El resultado es una icosfera de **42 vértices** y **80 triángulos**.
2. **Parámetros de entrada:**
   - $r \in [2, 9]$: radio base del asteroide.
   - $n \in [4, 16]$: cantidad de puntos de deformidad.
   - $w \in [1, 8]$: peso o intensidad de deformación.
   - $p \in [1.5, 4]$: exponente de caída angular (controla qué tan localizado es cada cráter o protuberancia; por defecto $p = 2$).
3. **Puntos de deformidad relativos al centro:** Se generan $n$ vectores $\vec{c}_i = (x_i, y_i, z_i)$ relativos al centro del asteroide con componentes positivas y negativas (cubriendo los 8 octantes, descartando el origen $(0,0,0)$) y se normalizan a direcciones unitarias $\hat{c}_i = \vec{c}_i / \|\vec{c}_i\|$. Cada punto recibe una intensidad con signo $s_i = \pm m_i$ ($m_i \in [0.45, 1.0]$; negativo hunde/forma cráter, positivo sobresale).
4. **Deformación radial:** Para cada vértice unitario $\hat{v}_k$ ($k = 0 \dots 41$), se calcula la influencia de los $n$ puntos y el desplazamiento máximo escalado $\Delta_{\max} = 0.65 \cdot \frac{w}{5} \cdot r$:
   $$f_i(\hat{v}_k) = \max(0,\ \hat{v}_k \cdot \hat{c}_i)^p$$
   $$R_k = \max\left(0.2\,r,\ r + \sum_{i=1}^{n} s_i \cdot \Delta_{\max} \cdot f_i(\hat{v}_k)\right), \qquad \vec{P}_k = R_k\,\hat{v}_k$$
   El desplazamiento puramente radial garantiza que la malla no se auto-intersecte y el piso $0.2\,r$ evita que el radio se invierta.
5. **Generación de caras y normales (*low-poly*):** Cada uno de los 80 triángulos $(A, B, C)$ en orden **CCW** se emite con 3 vértices propios y normal plana recalculada mediante $\vec{n} = \frac{(B - A) \times (C - A)}{\|(B - A) \times (C - A)\|}$ (240 vértices e índices en `ast::Mesh`).

**Ejemplos de configuración:**
- **Asteroide pequeño y anguloso ($r = 2.5,\ n = 5,\ w = 6.0$):** $\Delta_{\max} = 1.95$, radio efectivo mínimo $0.50$. Pocos focos marcados generan facetas abruptas y cráteres profundos.
- **Asteroide mediano estándar ($r = 5.0,\ n = 10,\ w = 4.5$):** $\Delta_{\max} = 2.92$, radio efectivo mínimo $1.00$. Diez puntos distribuidos equilibran protuberancias y hundimientos en toda la superficie.
- **Asteroide grande irregular ($r = 8.5,\ n = 15,\ w = 7.0$):** $\Delta_{\max} = 7.74$, radio efectivo mínimo $1.70$. Alta densidad de focos produce una silueta rocosa muy irregular manteniendo 80 triángulos en CPU.

Implementado en `asteroids/src/geometry/AsteroidGenerator.hpp` y `asteroids/src/geometry/AsteroidGenerator.cpp` (`ast::GenerateProceduralAsteroid`), con exportación de prueba mediante `asteroids/src/geometry/ObjExporter.hpp`.
![[Pasted image 20261122182741.png]]
### 3.5. Enemigos y Spawning
- **Tipos y rol de combate (animados en *pixel art* 2D):**
  - **Alien y Nave alien:** enemigos de ataque **a distancia** (se aproximan al rango efectivo y disparan proyectiles).
  - **Monstruo espacial:** enemigo **cuerpo a cuerpo** con el **doble de daño** respecto al enemigo base; aparece a partir de la **segunda mitad del sector/nivel**.
- **IA simplificada:** Todos comparten un objetivo directo según su rol (acercarse al jugador para disparar a distancia o embestir cuerpo a cuerpo), sin máquinas de estado complejas.
- **Generación aleatoria:** Controlada por un director de dificultad que evalúa:
  1. Posición relativa al jugador (evitar *spawns* encima de la nave).
  2. Cantidad total activa.
  3. Proporciones entre tipos de enemigos (incorporando al monstruo en la segunda mitad del sector).

## 4. Dirección Artística y Mapeo al Pipeline

| Elemento | Tipo de Activo | Técnica de Renderizado |
| :--- | :--- | :--- |
| **Nave principal** | Modelo 3D *low-poly* (bocetos propios) | Malla poligonal + normales + iluminación básica |
| **Asteroides** | Modelo 3D *low-poly* procedural | Generación por parámetros + sombreado plano/básico |
| **Enemigos (Aliens, naves, monstruos)** | *Sprites* 2D *pixel art* animados | *Billboarding* esférico + *alpha testing* |
| **Proyectiles, Baliza de mejora, XP, Agujero de gusano** | *Sprites* 2D | *Billboarding* esférico + *alpha testing* |
| **Barreras del sector** | Geometría / Planos límite | Renderizado de malla/rejilla translúcida o líneas 3D |
| **HUD** | Capa 2D (layout final por definir) | Dibujado 2D al final del frame sobre el *framebuffer* |

**Elementos requeridos en el HUD:** Ataques activos y nivel de mejora, indicador de *Ultimate*, vida, nivel/XP, objetos/mejoras pasivas y radar 3D/2D.

### 4.1. Catálogo de *sprites* y *spritesheets* 2D (versión base)

Activos exportados en PNG RGBA de 8 bits (archivos fuente `.ase` y `.png` en `asteroids/assets/`, con copia histórica en `docs/AsteroidDocs/assets/sprites/`). Los *sprites* actuales de 1 frame no descartan migrar a *spritesheet* animado en iteraciones posteriores; el arte del **jefe final** se pospone temporalmente para priorizar una versión jugable mínima.

| Entidad | Activo en `asteroids/assets/` | Dimensiones PNG | Frame × Cantidad | Registro visual |
| :--- | :--- | :---: | :---: | :--- |
| **Alien (distancia)** | `asteroids/assets/alien1SpriteSheetIdle.png` | `128 × 32` | `32 × 32` × `4` | ![[assets/sprites/alien1SpriteSheetIdle.png]] |
| **Nave alien (distancia)** | `asteroids/assets/naveSpriteSheetAlienIdle.png` | `128 × 32` | `32 × 32` × `4` | ![[assets/sprites/naveSpriteSheetAlienIdle.png]] |
| **Monstruo (cuerpo a cuerpo, ×2 daño)** | `asteroids/assets/monstruoSpriteSheetIdle.png` | `128 × 32` | `32 × 32` × `4` | ![[assets/sprites/monstruoSpriteSheetIdle.png]] |
| **Agujero de gusano** | `asteroids/assets/agujeroSpriteSheet.png` | `192 × 48` | `48 × 48` × `4` | ![[assets/sprites/agujeroSpriteSheet.png]] |
| **Baliza de mejora (aleatoria)** | `asteroids/assets/balizaMejora.png` | `32 × 32` | `32 × 32` × `1` | ![[assets/sprites/balizaMejora.png]] |
| **Explosión** | `asteroids/assets/explosion.png` | `48 × 48` | `48 × 48` × `1` | ![[assets/sprites/explosion.png]] |
| **Proyectil** | `asteroids/assets/proyectil.png` | `16 × 16` | `16 × 16` × `1` | ![[assets/sprites/proyectil.png]] |
| **Orbe de XP** | `asteroids/assets/xp.png` | `16 × 16` | `16 × 16` × `1` | ![[assets/sprites/xp.png]] |

#### Iconos de tarjetas de mejora (`iconos.ase`)

| Categoría | Activo en `asteroids/assets/` | Dimensiones PNG | Frame × Cantidad | Registro visual |
| :--- | :--- | :---: | :---: | :--- |
| **Daño y Crítico (Rojo)** | `asteroids/assets/diana.png` | `32 × 32` | `32 × 32` × `1` | ![[assets/sprites/diana.png]] |
| **Teledirigidos y Alcance (Verde)** | `asteroids/assets/dirigido.png` | `32 × 32` | `32 × 32` × `1` | ![[assets/sprites/dirigido.png]] |
| **HP y Regeneración (Rosa)** | `asteroids/assets/hp.png` | `32 × 32` | `32 × 32` × `1` | ![[assets/sprites/hp.png]] |
| **Cadencia y Proyectiles (Amarillo)** | `asteroids/assets/proyectiles.png` | `32 × 32` | `32 × 32` × `1` | ![[assets/sprites/proyectiles.png]] |
| **Velocidad, Evasión, Sprint y Defensa (Celeste)** | `asteroids/assets/mejorasNave.png` | `32 × 32` | `32 × 32` × `1` | ![[assets/sprites/mejorasNave.png]] |

Referencia de creación de *pixel art* (`alien1.ase` en LibreSprite):

![[SpriteAlienLibreSprite.png|500]]

## 5. Pipeline del Motor Gráfico

```mermaid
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
```

## 6. Contratos Técnicos entre Módulos

> [!warning] Regla de integración
> 
> Ningún módulo debe depender de la implementación interna de otro. Todos se comunican mediante estructuras de datos compartidas (`Math`, `Mesh`, `Framebuffer`, `Entity`). Todo esto se puede consultar en [[diseño/Contratos by MaxAl|Contratos]] y [[diseño/Decisiones de diseño by MaxAl|Decisiones de diseño]].

1. **Matemáticas (`Christian`) $\rightarrow$ Todos:** Provee `Vec2`, `Vec3`, `Vec4`, `Mat4`, operaciones vectoriales/matriciales, matriz de vista (cámara libre), matriz de proyección y _clipping_.
2. **Geometría (`Max`) $\rightarrow$ Renderizado (`Daniel`):** Entrega estructuras `Mesh` estandarizadas (`std::vector<Vec3> vertices`, `std::vector<Face> faces`, `normales`, `UVs`) tanto desde `.obj` como desde el generador procedural de asteroides
3. **Sistemas/Sprites (`Gabo`) $\rightarrow$ Renderizado (`Daniel`):** Entrega entidades _billboard_ (posición 3D, escala, referencia a textura/frame de animación) para que el rasterizador las proyecte como _quads_ orientados a la cámara respetando el _Z-Buffer_.
4. **Arquitectura (`Lesly`) $\rightarrow$ Todos:** Provee el `GameLoop` con `deltaTime`, el `InputState` abstraído de Raylib y el `Framebuffer` (array de píxeles + ancho/alto) donde `Daniel` y `Gabo` (HUD) escriben antes del volcado a pantalla.
## 7. Seguimiento y Tareas

La delegación de responsabilidades, los entregables por integrante y el checklist de arranque se gestionan en [[Tablón de tareas by MaxAl|Tablón de tareas]].

## 8. Correcciones al primer testeo

Ajustes de jugabilidad, balance y presentación visual aplicados tras las primeras pruebas interactivas de la versión jugable mínima (`asteroids/main.cpp` y `asteroids/src/systems/progression.hpp`):

- **Proyectiles del jugador y enemigos:**
  - Velocidad de los proyectiles del jugador aumentada un **`+20%`** (`~57.6` u/s).
  - Tiempo de recarga base reducido de `0.50 s` a **`0.35 s`** (`~2.85` proyectiles/s) para agilizar el combate inicial.
  - Representación de los láseres del jugador mediante malla **cilíndrica 3D más ancha** (6 caras CCW, radio `0.28`, largo `5.4`; `0.34 × 6.2` en teledirigido) en lugar de líneas finas.
  - Aumento visual del *billboard* de proyectiles enemigos (`3.6 × 3.6`) y del jefe (`5.4 × 5.4`).
- **Escalonamiento progresivo de oleadas por sector (`3 min`):**
  - `0 – 30 s`: únicamente asteroides.
  - `30 – 60 s`: incorporación de **aliens** (ataque a distancia).
  - `60 – 90 s`: incorporación de **naves alien** (ataque a distancia).
  - `90 – 180 s` (segunda mitad) y sobretiempo: incorporación de **monstruos** cuerpo a cuerpo con doble daño.
- **Calibración de vida y dificultad temporal:**
  - Reducción de **`-35%`** en la vida base de todas las entidades (asteroides: `25.0` grande / `16.0` mediano / `9.1` pequeño; enemigos: `20.8` alien / `27.3` nave alien / `35.75` monstruo; jefe final: `3900 HP`).
  - Escalado continuo de vida de **`+10%` cada `25 s`** transcurridos (`factorVidaTiempo`), acumulable con el sobretiempo al permanecer en el sector tras abrirse el agujero de gusano.
- **Recolección de objetos (orbes de XP y balizas):**
  - **Orbes de XP:** atracción continua hacia la nave del jugador con velocidad creciente al acercarse (`2.2` u/s a larga distancia hasta `~17.3` u/s de cerca, siempre inferior a la velocidad máxima de la nave de `24.0` u/s) y radio de recogida ampliado (`2.2`).
  - **Baliza de mejora:** incremento del *hitbox* (`radio = 5.2`) para facilitar su recolección en movimiento 3D.
- **Ambientación visual:**
  - Fondo espacial oscurecido a un azul noche más profundo (`RGB(2, 4, 10)`) y rejilla de referencia más sutil (`RGB(16, 42, 78)`) para mejorar el contraste de la nave, los proyectiles y los *sprites* 2D.

## 9. Audio (OST y SFX) y Correcciones al segundo testeo

Ajustes incorporados tras la integración de audio y las pruebas sucesivas de jugabilidad (`asteroids/main.cpp`, `asteroids/src/systems/progression.hpp`, `asteroids/src/core/music_player.hpp/.cpp`):

### 9.1. Sistema de Audio (OST y SFX)
- **Efectos de sonido (`asteroids/assets/audio/SFX/`):** 10 efectos `.wav` cargados mediante `ast::SistemaAudio` (`sfx_disparo`, `sfx_disparo_enemigo`, `sfx_explosion`, `sfx_dano`, `sfx_xp`, `sfx_nivel`, `sfx_mejora`, `sfx_portal`, `sfx_victoria`, `sfx_derrota`).
- **Música en streaming (`ast::ReproductorOST` en `asteroids/src/core/music_player.hpp/.cpp`):**
  - `Main Menu Version.wav`: bucle continuo en el menú principal.
  - `Default_Sector Cero (16-Bit).wav`: bucle personalizado durante los sectores; al llegar a `2:28` (`148 s`) regresa a `0:13` (`13 s`). Al cruzar un **agujero de gusano** (o escapar en Victoria), transiciona suavemente (*crossfade* de `0.85 s`) hacia `2:28` para reproducir el cierre natural de la pista.
  - `BossFight_Cinturon de Asteroides.wav`: entra con *crossfade* al invocar al jefe final y retorna suavemente a `Sector Cero` al derrotarlo.
  - Atenuación automática (`35%`) durante `Pausa` y `SeleccionMejora`.

### 9.2. Correcciones de balance y mecánicas (segundo testeo)
- **Patrón progresivo de `+1 PROYECTIL` normal:** progresión exacta de `2 → 3 → 4 → 5 → 6 → 7` proyectiles (niveles `0..5`), alternando la adición al centro (`0.0` lateral) y a los flancos hasta un tope de 5 mejoras.
- **Torreta teledirigida independiente y mejora de Alcance:**
  - `AtaqueTeledirigido` desbloquea una torreta adicional aparte de los láseres normales (`34` u/s de velocidad base, cadencia `>= cooldownDisparo × 1.25` para mantenerse por debajo del disparo base).
  - La mejora **`Alcance (+15%)`** amplía exclusivamente el **rango de detección de objetivos** de los teledirigidos (`52` u base × `1.15`) y se acumula incluso si aparece antes de desbloquear la torreta.
  - Cada misil teledirigido fija un único objetivo; si este muere o desaparece, **no re-engancha** a otro y sigue recto con su última trayectoria.
  - Nueva tarjeta **`+1 PROY. TELEDIR`** (hasta 5 misiles por ráfaga), restringida para **no aparecer** hasta haber desbloqueado la torreta teledirigida.
  - La baliza de **Cadencia Rápida (`×2`)** afecta tanto al disparo normal como al teledirigido.
- **Balizas de XP y cola de mejoras:**
  - Las balizas de mejora pueden otorgar **`+100 XP`** o **`+200 XP`** (raro), además de reparación, cadencia rápida y sobrecarga de daño.
  - Las subidas de nivel acumuladas se gestionan en **cola (`mejorasEnCola`)**, permitiendo elegir cada tarjeta de mejora una por una.
- **Orbes de XP, cámara, proyectiles y escalado por sectores:**
  - Velocidad de atracción de los **orbes de XP** reducida un **`-40%`** (`1.32` u/s lejos hasta `~10.37` u/s cerca) y escalado de XP otorgado de **`×1.25` en Sector 2** y **`×1.50` en Sector 3**.
  - **Cámara** elevada (`pivotOffset.z = 5.6`, distancia `20.5`, `-11°`) para despejar la mira central sobre la nave.
  - **Proyectiles enemigos** reducidos a `2.5 × 2.5` (`4.4 × 4.4` en el jefe).
  - **Monstruo cuerpo a cuerpo:** calibrado con daño base `18` (`9.0 × 2`), retroceso tras impacto y gracia base de `0.45 s` para evitar *instakill*.
  - **Sectores 2 y 3:** intervalos de oleadas reducidos a la mitad (`15 s` aliens / `30 s` naves / `45 s` monstruos) y mayor ratio de *spawn* (`8 / 14 / 18` enemigos máx.).
  - **Jefe Final:** vida duplicada a **`7800 HP`**.

## 10. Pulido de Interfaz, Sprint, Balance Incremental y Fondo Espacial

Actualizaciones de presentación, jugabilidad, audio y ambientación implementadas sobre `asteroids/main.cpp`, `asteroids/src/systems/progression.hpp`, `asteroids/src/systems/space_backdrop.hpp` y `asteroids/src/core/music_player.hpp/.cpp`:

- **Interfaz, menús y rendimiento:**
  - Navegación completa en menú principal (`JUGAR`, `CONFIGURACION`, `CONTROLES`, `SALIR`), pausa y selector de mejoras mediante **clic izquierdo**, **`Enter`** y **`Espacio`** (eliminando el clic derecho y textos guía redundantes).
  - Menú de configuración en vivo para volumen maestro, OST, SFX, sensibilidad de ratón e inversión de eje Y.
  - Tarjetas de mejora con esquinas redondeadas, paleta por categoría e iconos `32×32` (`diana.png`, `dirigido.png`, `hp.png`, `proyectiles.png`, `mejorasNave.png`) y botón de **Shuffle** (`-10 XP` acumulativo para el siguiente nivel).
  - Barreras del sector visibles únicamente por proximidad al borde del `AABB`.
  - Optimización de CPU en `Pausa` y `SeleccionMejora` (captura única de fondo oscurecido) y en el túnel psicodélico de fin de sector mediante tablas precalculadas (`160×90` en bloques `4×4`).
  - **Pantallas de estadísticas:** fin de sector con viaje por agujero de gusano (fondo psicodélico, nave 3D y panel izquierdo); pantalla final (`Victoria` / `Derrota`) con panel de estadísticas totales ubicado a la **derecha** para despejar la nave 3D a la izquierda sobre el espacio normal.
- **OST del Jefe Final:**
  - Al derrotar al jefe, `BossFight_Cinturon de Asteroides.wav` transiciona suavemente a su cierre (`2:44` → silencio en `2:54`) y posteriormente inicia `Default_Sector Cero (16-Bit).wav` desde **`0:13`** (`13.0 s`).
- **Mecánica de Sprint (`Shift`) y balance incremental:**
  - Pulsar **`Shift`** impulsa la nave hacia su dirección de apuntado (`25.0` u base en `0.24 s`, recarga base `3.0 s`) con indicador `SPRINT` en el HUD y dos mejoras celestes dedicadas: **Sprint Recarga** (`-0.5 s`, mínimo `0.5 s`) y **Sprint Alcance** (`+25%`, tope `70.0` u), además de **Velocidad +15%**.
  - Ratio de aparición incremental a lo largo de cada sector (`1.0× → 1.75×`, más escalado por sector y aparición en parejas en la segunda mitad de Sector 2+), daño base calibrado a `10.5` (`21` en monstruos) y escalado temporal de vida de **`+12%` cada `25 s`**.
- **Fondo espacial 3D procedural por sector (`ast::FondoEspacial`):**
  - **Común en los 3 escenarios:** nebulosas aditivas suaves con paleta diferenciada por fase, ~`280` estrellas lejanas parpadeantes con tintes astronómicos y 2 **agujeros negros** por sector con disco de acreción inclinado y horizonte de sucesos.
  - **Sector 1:** dos planetas grandes cercanos — uno con cinturón de asteroides 3D (`~210` rocas orbitales) y otro oceánico-celeste con **dos lunas** orbitantes.
  - **Sector 2:** el mismo planeta con cinturón de asteroides visto desde el lado opuesto (contraluz e inclinación especular) frente a otros **dos planetas grandes** (carmesí y esmeralda).
  - **Sector 3:** planeta con cinturón de asteroides pequeño en la lejanía y una **galaxia espiral 3D** de 4 brazos al frente del jugador.

<!-- Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-11-22 18:38:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-09 19:57:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-09 20:56:50 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-13 18:46:30 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (High) | Fecha: 2026-12-13 19:13:30 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-13 20:19:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-14 01:32:00 -05:00 -->
<!-- Aporte: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-14 13:22:56 -05:00 -->