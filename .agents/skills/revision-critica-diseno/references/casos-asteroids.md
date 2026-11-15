# Casos de revisión — Asteroids 2.5D

Estos casos son hipotéticos; no describen funcionalidades ya implementadas ni decisiones aprobadas.

## Motor y juego

Si se propone una arquitectura de entidades y componentes, identificar qué sistemas actuales necesitan composición dinámica. Comparar con estructuras y funciones simples. No imponer una arquitectura general solo por tratarse de un motor propio.

## Colisiones y estética 2.5D

Antes de elegir círculos en un plano, esferas o mallas, confirmar los grados de libertad del movimiento y la precisión requerida. Un modelo visual 3D no obliga a usar colisión por triángulos; una cámara fija tampoco demuestra que la profundidad sea irrelevante.

## Generación procedural

Si se propone regenerar asteroides cada fotograma, comprobar si cambia su geometría o solo su transformación. Comparar generar una vez y reutilizar con regenerar cuando cambien parámetros. Una semilla reproducible puede ayudar a depurar; no asumirla como mecánica del juego.

## Billboarding y profundidad

Precisar si el sprite debe mirar a la cámara en todos los ejes o conservar un eje vertical. Verificar cómo convive con la profundidad, la transparencia y los modelos 3D; no asumir que dibujar todos los sprites al final resuelve la oclusión.

Responsable: MaxAl | Agente: Codex | Modelo: GPT-6 | Fecha: 2026-11-14T19:55:01-05:00
