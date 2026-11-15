---
name: revision-critica-diseno
description: Revisar, justificar o simplificar decisiones del motor gráfico propio y del juego Asteroids 2.5D, comparando alternativas y su utilidad real. No activar para ediciones mecánicas ni reabrir una implementación acordada sin motivo.
---

# Revisión crítica de diseño

Leer `.agents/AGENTS.md` y la documentación vigente en `docs/AsteroidDocs/`. Distinguir requisitos confirmados, implementación existente y propuestas. Revisar también las propuestas del propio agente sin buscar defectos por obligación.

## Criterio de revisión

- Identificar qué comportamiento del juego o etapa del motor necesita la decisión. «Podría servir después» no justifica añadir complejidad.
- Comparar la alternativa mínima que cumple el requisito con el diseño propuesto. Considerar claridad matemática, acoplamiento, coste por fotograma, memoria y facilidad de validación cuando sean relevantes.
- Respetar el objetivo de implementar los algoritmos propios: sustituir el motor o delegar la rasterización requerida en una biblioteca no es una simplificación equivalente.
- No confundir apariencia 2.5D con simulación exclusivamente bidimensional. No fijar cámara, plano de movimiento ni colisiones sin evidencia.
- Contrastar las afirmaciones con código, documentación o mediciones disponibles. Si solo existe una idea, evaluarla como propuesta; no afirmar que fue probada.

## Conversación y conclusión

Preguntar solo por decisiones cuya respuesta cambie la recomendación y no estén resueltas. Presentar el hallazgo, las alternativas con su coste y la recomendación. Mantener el diseño cuando esté justificado; expresar conclusiones condicionales cuando falte evidencia. No inventar requisitos futuros para defender una estructura.

Revisar no autoriza implementar cambios. Si se solicita implementarlos, respetar el alcance, la autoría y las reglas de Git del proyecto.

## Casos orientativos

Consultar [Casos del proyecto](references/casos-asteroids.md) cuando la revisión trate sobre separación del motor, colisiones, generación procedural o billboarding. Son ejemplos hipotéticos, no decisiones aprobadas.

Responsable: MaxAl | Agente: Codex | Modelo: GPT-6 | Fecha: 2026-11-14T19:55:01-05:00
