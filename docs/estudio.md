# El estudio: quién hace qué

El director pidió el 14-12-2026 un producto profesional y dio vía libre para trabajar con muchos agentes. Este documento explica cómo se organiza el trabajo. Los agentes son ayudantes de IA con un papel fijo; sus instrucciones están en `.claude/agents/`.

## Papeles

| Papel | Quién | Qué hace | Qué no hace |
|---|---|---|---|
| Dirección del estudio y producción | La sesión principal | Reparte el trabajo, integra los resultados, habla con el director y decide lo técnico | Decidir el diseño sin el director |
| Investigación histórica | `investigador-historico` | Documentos de `docs/historia/` con certeza y fuentes | — |
| Revisión histórica | `revisor-historico` | Busca anacronismos, fuentes que no dicen lo que se cita y certezas mal puestas. Revisa todo antes de integrarlo | Escribir |
| Diseño de sistemas | `disenador-sistemas` | Documentos de `docs/diseno/` y preguntas al director | Decidir por el director |
| Programación del núcleo | `programador-nucleo` | Sistemas de `sim/`, con pruebas y la CI verde | Inventar mecánicas |
| Arte técnico | `arte-tecnico` | Renders con Blender y datos del IGN (`tools/render/`), y preparación para Unreal | Usar recursos sin licencia clara |
| QA | `qa-codigo` | Revisa el código y ejecuta las pruebas con detectores | Corregir el código, solo informa |

## Reglas de trabajo

- **Un hilo, una tarea:** cada tarea tiene criterios de aceptación y archivos acotados. Dos agentes no tocan los mismos archivos a la vez.
- **Paralelismo:**
  - normalmente, de 2 a 3 agentes a la vez;
  - más solo si las tareas son independientes y queda uso disponible (el límite de uso ya cortó trabajo una vez, el 12-12).
- **Controles antes de integrar:**
  - lo histórico, revisado por `revisor-historico`;
  - el código, compilado y probado (y revisado por `qa-codigo` si es un sistema nuevo);
  - lo visual, mirado imagen a imagen.
- **Preguntas al director:** solo las hace la sesión principal, en rondas numeradas y con una recomendación marcada.
- **Memoria:** `ESTADO.md` y `diario.md` se actualizan siempre. La tarea programada sigue el trabajo cada 2 horas.
