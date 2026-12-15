# 0019 · El estudio por departamentos, el tablón y la oficina

- **Fecha:** 2026-12-15
- **Tipo:** técnica y de organización (no cambia el juego)
- **Estado:** aceptada

## Contexto

El 15-12 el director pidió organizar el trabajo como un pequeño estudio con dinámica de startup:

- departamentos especializados que trabajan, se critican y se retroalimentan;
- un productor que coordina y es el único que habla con él;
- una oficina visual en pixel art donde ve qué hace cada uno.

Lo pidió como infraestructura de trabajo, sin consulta previa. Hasta entonces había seis agentes por función (14-12), sin nombre ni canal común.

## Decisión

1. **Equipo:**
   - En la sesión principal, Claude es **Breogán**, productor y CEO.
   - Hay cinco departamentos como subagentes en `.claude/agents/`: Antía (programación), Xoán (arte y gráficos), Uxía (sonido), Roi (jugabilidad) e Iria (historia y realismo, con veto histórico).
2. **Agentes anteriores:** sus instrucciones se integran en los departamentos.
   - Programador y QA pasan a Antía; arte técnico, a Xoán; diseñador, a Roi; investigador y revisor histórico, a Iria.
   - Los archivos originales se archivan en `docs/archivo/agentes-por-funcion/`. Fuera de `.claude/agents/` no se cargan como subagentes, así que no se confunden al delegar.
   - La revisión independiente se mantiene: se convoca una instancia nueva del mismo departamento en modo revisión.
3. **Tablón** (`docs/tablon.md`): mensajes con formato fijo, los más nuevos arriba.
   - En las rondas en paralelo, los departamentos devuelven su mensaje y lo publica Breogán, para que nadie pise el archivo a la vez.
   - Pasadas unas 300 líneas, lo antiguo se archiva en `docs/tablon/`.
4. **Oficina:** `oficina/estado.json` lleva los datos y `oficina/index.html` es la página, autocontenida.
   - `tools/oficina.py` valida el estado y lo copia dentro de la página, porque una página publicada no puede leer el repositorio. Con `--comprobar`, solo comprueba que la página está al día.
   - Se publica como artefacto privado del director, siempre en el mismo enlace, que está en `ESTADO.md`.
5. **Compilaciones en paralelo:** cada departamento usa su propia carpeta (`cmake --preset debug -B build/<nombre>`). Lo pidió Antía en la primera reunión, porque dos compilaciones en `build/debug` se pisan.
6. **Desacuerdos y veto:** los técnicos los decide el productor y se registran aquí. Los de diseño o rumbo van al director con las dos posturas y una recomendación. Lo histórico, por el veto de Iria o por una licencia creativa aprobada por el director.

Funcionamiento completo en `docs/estudio.md`; resumen en `CLAUDE.md`, sección `<estudio>`.

## Alternativas descartadas

- **Mantener los seis agentes por función y añadir los cinco departamentos:** once agentes con descripciones solapadas confunden la delegación.
- **Que cada departamento escriba en el tablón a la vez:** se pisarían las ediciones.
- **Que la oficina lea `estado.json` con fetch:** una página publicada no tiene acceso al repositorio.
- **Pintar la oficina con imágenes:** se descartó para que la página no cargue nada de fuera; los sprites se dibujan con código en un canvas.

## Consecuencias

- **Coste de uso:** cada sesión decide qué departamentos convoca, normalmente de 1 a 3. La primera reunión (5 departamentos y una ronda cruzada) es la excepción.
- **Informe al director:** al final de cada sesión, con el formato de `docs/estudio.md`.
- **Tarea programada:** «Continuar proyecto Lethes» sigue `CLAUDE.md`, así que aplica este funcionamiento sin cambiar su encargo.
