# Diseño de sistemas

Un documento por sistema. Cada sistema sigue el ciclo: **investigación → entrevista con el director → documento aquí → implementación → pruebas → demo → ajustes**. Nada de lo que el jugador notaría al jugar se integra sin el visto bueno del director.

## Plantilla de documento de sistema

1. **Objetivo** (qué experiencia busca, en dos o tres frases).
2. **Base histórica** (enlaces a `docs/historia/` y grado de certeza de lo que se usa).
3. **Decisiones del director** (con fecha y enlace al registro de `docs/decisiones/`).
4. **Reglas** (cómo funciona, con valores en `data/`).
5. **Interacción con otros sistemas.**
6. **Qué ve y qué hace el jugador** (vista de organizador y vista de persona).
7. **Pruebas y criterios de aceptación** (medibles).
8. **Preguntas abiertas.**

## Borradores

- [`modos-de-juego.md`](modos-de-juego.md): **los dos modos que se eligen al empezar** (0052; 16-12-2026, noche): **El común** (gestión, referencia *Manor Lords*: comida, defensa y concordia; zonas y encargos) y **Una vida** (persona, referencia *Kingdom Come: Deliverance II*: ambiciones, combate, conversación); tiempo comprimido, lo que corta el tiempo, mapa con niebla y encaje con el núcleo. Provisionales P420–P442; ronda de rumbo 18–22. **17-12 (0054):** el mando (ordenar, encargar, proponer y mandar con prestigio y rangos, §4.10), la conversación cotidiana, lo inesperado y los rumores (§10) y las historias en cinco capas (§10 bis); P443–P457; ronda 27.
- [`guerra.md`](guerra.md): **lo militar desde cero** (0054 §3; 17-12-2026): del robo de ganado a Roma en cinco escalas; posturas del castro, plan de defensa por papeles, jefatura de guerra, órdenes de grupo y ánimo, combate de la persona y bajar a luchar, heridas, agravios, botín y cautivos; qué va al núcleo y qué a Unreal; fases G0–G5 (propuesta de Roi; P458–P472; ronda 23–26).
- [`demo-unreal.md`](demo-unreal.md): **plan de la primera demo jugable y bonita en Unreal** (19-12-2026): alcance (un año en El común con bajar a una persona y Una vida ligera), hitos U1–U5 hasta el 2-4-2027 con criterios de FPS (0074), estrategia de arte con licencias y costes, pantallas, interfaz C y qué acelera; P1028–P1040, ronda 6 y 40–43.
- [`interfaz-decidir.md`](interfaz-decidir.md): **decidir en Unreal con tarjetas** (27-12-2026, propuesta de Roi): título corto, situación en 1–2 líneas, 2–4 botones con verbo y consecuencia, «¿por qué?» plegado y nada que escribir; topes TJ/DJ, la tarjeta como vista del texto (una sola voz), el primer año guiado y el orden de trabajo; preguntas 64–67, P1801–P1813.
- [`economia.md`](economia.md): **la economía a la vista y el trueque** (0064, ronda 33–36; 17-12-2026, noche): lo justo y el margen de cada cosa por casa (semáforo), producción diaria, qué se sabe de cada casa, dónde se ve en El común y en Una vida; trueque por aprecio sin medida única, equivalencias que se mueven, la mesa de negociar, el comercio con otro castro por la asamblea (propuesta 114) y la ayuda y la deuda dentro del castro; huecos para Iria (oro, sal, equivalencias, lugares). P672–P680; pregunta 37.
- [`conflictos.md`](conflictos.md): **conflictos en los que intervienes** (0057, 0058; 17-12-2026): entre vecinos, entre castros y entre pueblos; causas trazables, curso solo por momentos con las proporciones de Iria, y cómo cambias el desenlace en El común y en Una vida; P560–P573, preguntas 29–31.
- [`monte.md`](monte.md): **el monte que vuelve** (0057 §4; 17-12-2026): campos que se cierran de toxo y vuelven a bosque, sendas sin paso, rebrote de la leña, frenos y coste de reabrir; P574–P581, pregunta 32.
- [`monumentos.md`](monumentos.md): **los monumentos de los antiguos** (0068; 18-12-2026): mámoas, peñas grabadas y piedras hincadas como «señales» del mapa en el 300 a. C. (lo que se ve, lo que dice la gente con su certeza, el «no» de sacar piedra de un montículo) y esbozo de levantar una mámoa en el Neolítico; P880–P894, sin pregunta nueva.
- [`un-ano-en-castrolandin.md`](un-ano-en-castrolandin.md): **«Un año en Castrolandín»**, el prototipo de texto de 0020 §1 (15-12-2026). Contiene:
  - el bucle por estaciones, con asambleas y dilemas;
  - la agenda (franjas, lugares y actividades);
  - las órdenes y los datos que necesita del núcleo;
  - lo mínimo de comida y trabajo de H1.5;
  - los criterios de aceptación y la demo.

  Los detalles van como provisionales P34–P40 (P37, revisada el 16-12). Desde el 16-12, §4.1 es el contrato con la cola de órdenes: 13 propuestas y 4 dilemas en 4 enteros cada uno.
- [`construccion.md`](construccion.md): **construcción libre, ayuda inteligente y dónde dormir y guardar mientras no hay castro** (0024 §1; 16-12-2026). Partes:
  - el libro de planos y quién decide (la asamblea o la familia);
  - un catálogo por época y zona;
  - el «bloque a bloque» con celdas de muro que tienen autor y calidad;
  - la ayuda, que hace la misma cuenta con la que deciden las familias y por eso predice el voto;
  - cuatro formas de dormir y tres de guardar el primer año.

  Los detalles van como provisionales P57–P68. Queda una pregunta de rumbo (`pendientes.md` 13).
- [`construccion-contrato.md`](construccion-contrato.md): **contrato técnico de la construcción, etapa 1** para el núcleo (cabaña perecedera en 13 tareas, abrigo, reparación, dónde duerme cada casa, norma 100 con su coste, órdenes 400–403, criterios K1–K11 y etapas siguientes; 0040 §4; 16-12-2026). Provisionales P306–P320.
- [`necesidades-y-persona-contrato.md`](necesidades-y-persona-contrato.md): **contrato técnico de las necesidades por persona (etapa 1) y de llevar a una persona en texto** (descanso, frío de la noche y comida por persona con sus efectos; modo persona de `galsim_texto`, órdenes 600–603, el día vivido por delante en una copia; criterios N1–N12 y V1–V10; 0046; 16-12-2026). Provisionales P370–P392; pregunta 16.
- [`primera-persona.md`](primera-persona.md): **jugar llevando a una persona** (0023 §4; 16-12-2026). Contiene:
  - qué hace el jugador y cómo entra y sale;
  - la agenda y el tiempo;
  - cámara, interacción, trabajo y conversación;
  - la información sin interfaz invasiva y la convivencia con el organizador;
  - la v0 en texto y en Unreal, con métricas, lo que necesita de cada departamento y el guion de una demo de 10 minutos.

  Los detalles van como provisionales P46–P56 y P69–P71. Las tres preguntas de rumbo ya están respondidas (0025). Construir en primera persona, con favores y reciprocidad, está en §9 bis (P67).
- [`habilidades.md`](habilidades.md): **mapa de habilidades y maestría** (0017 §3; 16-12-2026). Contiene:
  - diez niveles y su curva (horas de práctica, maestro, edad, talento y olvido);
  - quince habilidades por oficios, con una tabla común de efectos;
  - las ventajas: la caza completa y los demás oficios en primera pasada;
  - quién elige las de los PNJ, el enlace con la agenda, la comida, la herencia, la primera persona y la construcción;
  - el boceto en texto y el esquema de `data/habilidades.json`.

  Los detalles van como provisionales P125–P140. Hay tres preguntas de rumbo (`pendientes.md` §4).
- [`menus.md`](menus.md): **menús de inicio, pausa, gestor y persona** (0036; 16-12-2026). Contiene:
  - el mapa de 20 pantallas (S0–S19) y cómo se pasa de una a otra;
  - el inicio con campañas, ajustes y dificultad;
  - la vista del gestor (mira y propone, no manda) y la de la persona (sin interfaz, con rueda y ficha);
  - la pausa, guardar y cargar, las opciones, el códice y los atajos, cada pantalla con su versión en `galsim_texto`.

  Los detalles van como provisionales P186–P199. Iria lo revisa antes de main.
- [`campanas.md`](campanas.md): **Castrolandín, la campaña tutorial (boceto)** (0036, 0038, 0039; 16-12-2026). Contiene:
  - el boceto de una página para el director;
  - «Castrolandín: los del cerro nuevo» en 4 capítulos y unos 20 años, sin Roma, cada uno con lo que enseña, sus objetivos obligatorios y de influencia y sus sucesos;
  - en el apéndice, ideas para otras campañas (la de Roma, con la rama «si gana Roma»).

  Los detalles van como provisionales P200–P218; sin preguntas de rumbo. La versión anterior (la saga de siete capítulos hasta Roma) está en [`archivo/campanas-v1-saga-hasta-roma.md`](archivo/campanas-v1-saga-hasta-roma.md).
- [`personas.md`](personas.md): **documento de diseño de personas, ciclo de vida, oficios y asentamientos (H1.1)**, borrador para el visto bueno del director. Reúne lo decidido en 0004, 0008 y 0009 y marca lo que propone el estudio; puesto al día con 0012–0018 el 15-12.
- [`personas-opciones.md`](personas-opciones.md): opciones de la ronda 3, con su justificación histórica (ya respondida, 0009).

## Sistemas

| Sistema | Fase | Estado |
|---|---|---|
| Prototipo de texto «Un año en Castrolandín» (bucle, asamblea, dilemas, agenda) | 1 | Borrador en `un-ano-en-castrolandin.md`; detalles provisionales P34–P40 |
| Personas: necesidades, emociones, personalidad | 1 | Borrador en `personas.md`, pendiente del visto bueno |
| Ciclo de vida: parejas, nacimientos, envejecimiento, enfermedad, muerte | 1 | Borrador en `personas.md`; parejas en 0018, crisis en 0016, salud en P29–P32 |
| Trabajo, oficios y habilidades | 1 | Oficios en `personas.md` (P33); maestría de diez niveles (0017 §3), con el mapa por proponer; trabajo mínimo en `un-ano-en-castrolandin.md` §3.6 |
| Alimentación, animales y calendario agrícola-ganadero | 1 | Versión mínima en `un-ano-en-castrolandin.md` §3.7; ganado y caza en P9–P21; documento completo de H1.5 pendiente |
| Relaciones, cooperación y conflicto | 1 | Borrador en `personas.md` (§7, §10) |
| Asentamientos: Castrolandín y Alto do Castro en paralelo | 1 | Borrador en `personas.md` (§10); tamaño decidido en 0016 §1 |
| Control: organizador ⇄ individuo | 1 (Unreal) | Sin empezar |
| Construcción y herramientas | posterior | Sin empezar |
| Mapa real y mundo vivo | posterior | Sin empezar |
| Economía, recursos y comercio | posterior | Sin empezar |
| Política, alianzas y diplomacia | posterior | Sin empezar |
| Guerra | posterior | Sin empezar |
| Eras, transiciones y director de eventos (Roma) | posterior | Sin empezar |
| Dificultad, velocidad del tiempo y elección de época | posterior | Sin empezar |
| Códice | transversal | Sin empezar |
