### Descripción técnica y dimensiones exactas de la nave principal (GDD - Anexo Geometría 3D)
![[Pasted image 20261122190825.png]]
La nave tiene un diseño low-poly, compuesto por caras planas y aristas pronunciadas, simétricas, ideadas para dibujarse en 3D sobre la siguiente grilla de coordenadas y proporciones:

- **Dimensiones generales:**
    
    - **Largo total ($x$):** 10 unidades base (compuesto por una cola de `2` de longitud y un fuselaje delantero de `8`). En la zona inferior se subdivide en `1` (zona de escape/cola), `6` (fuselaje central) y `3` (nariz y cono delantero de ataque).
        
    - **Ancho total ($y$):** 8 unidades base en su sección transversal trasera (vistas en `BACK VIEW` como `1` de ala/borde, `3` de cuerpo por lado y `1` de la otra ala/borde de salida).
        
    - **Alto total ($z$):** 4 unidades en el punto más alto (2 por arriba del eje medio de la nariz y 2 por debajo).
        

#### Detalle de vistas y secciones (Ortográficas):

- **Perfil lateral (`SIDE VIEW`):**
    
    - La cola tiene una ligera caída de `1` unidad en la parte baja trasera (marcada con el `x1` inferior izquierdo).
        
    - El quiebre inferior que deforma el "resbalón" se ubica en el final de las `x6` unidades, comenzando el ascenso/afilado de `x3` de largo en la nariz.
        
    - La punta delantera (nariz) converge a una altura de `x1` (alineada con la línea del eje medio natural).
        
    - Un bloque rectangular sin detalles actúa como torreta en el flanco, alineado horizontalmente con el plano de la nariz y finalizando en su punta con un único cañón recto.
        
    - El declive de la caída de la cola posterior se sitúa en la cota de la izquierda con un descenso diagonal marcado por la cota `x2`.
        
- **Vista trasera (`BACK VIEW`):**
    
    - El fuselaje sigue una forma hexagonal-diamante, con un quiebre en su parte superior central que se eleva `2` unidades sobre el eje medio y una caída en su parte inferior, con dos planos biselados que caen en diagonal (`1 + 1` unidades de altura) hacia una quilla central apuntando hacia abajo en la base de la simetría (`2` unidades de caída).
        
    - Posee un bloque de torreta montado sobre cada flanco superior en diagonal (a cada lado del lomo de la nave).
        
    - **Propulsores (Strictly 4):** Exactamente cuatro propulsores circulares acomodados y anclados de forma simétrica en la zona inferior de la popa (en diagonal siguiendo el declive bajo en "V"), conformados por dos toberas exteriores ligeramente superiores (en el espacio de `1` unidad vertical intermedia) y dos toberas interiores que se asientan casi tocando el vértice del quiebre de la quilla en la base. Sin solapamientos ni aditivos.