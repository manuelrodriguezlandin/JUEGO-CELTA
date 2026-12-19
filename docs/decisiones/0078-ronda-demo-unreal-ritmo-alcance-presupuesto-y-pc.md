# 0078 · Ronda de la demo de Unreal: ritmo, alcance, presupuesto y PC

- **Fecha:** 2026-12-19, tarde (hora de Madrid).
- **Quién decide:** el director, sobre la ronda «6 y 40–43» que preparó Roi (`pendientes.md`). Cada pregunta llevaba la postura de los cinco departamentos (Roi, Xoán, Iria, Antía y Uxía). La 43 ya estaba respondida en [0077](0077-demo-de-unreal-y-proyecto-completo-en-paralelo.md).
- **Respuesta literal:** «6 a 40 a 41 b 42 a».
- **Plan de referencia:** [`diseno/demo-unreal.md`](../diseno/demo-unreal.md). Lo revisaron Xoán (§4.6), Iria (§12, apto con cambios), Uxía (§4.7) y Antía, que hizo la estimación (§13).

## Decisiones

1. **Pregunta 6, el ritmo (a, la ★): el tiempo corre**, con pausa y tres velocidades. Se para la asamblea de cada estación y lo grave: un fuego que se escapa, un robo o una muerte. Lo demás llega como aviso. Es lo diseñado en `menus.md` §4.2–4.4, y los cortes del tiempo de El común ya existen en el núcleo. Con esto queda cerrada la pregunta 6 antigua, la del ritmo del juego completo.
2. **Pregunta 40, el alcance (a, la ★): el primer año en Castrolandín en El común**, con la asamblea, la despensa, las zonas y encargos y la quema, y bajando a una persona cuando se quiera. Incluye además **Una vida ligera**: tercera persona, la rueda y las charlas, sin coger objetos ni inventario.
   - **Antía prefería la b** (primero solo El común) porque llega un mes y medio antes. El director elige la a, la del resto de departamentos.
   - **Condiciones aceptadas con la a:**
     - de cerca, las personas estarán por debajo de *Kingdom Come II* (Xoán);
     - el relieve del año 1 va sin el parapeto, los fosos ni las pistas de hoy (Iria, R1).
3. **Pregunta 41, presupuesto de arte (b, la ★): hasta 300 €, compra a compra.** El estudio propone cada compra con su alternativa gratis y el director dice sí o no; el estudio no compra nada por su cuenta.
   - El orden de gasto lo propone Xoán. Primero, un pack de animación con el esqueleto de Epic; después, un mes de Marvelous Designer, solo si hace falta. Calcula 100–200 €.
   - De los packs se aprovecha solo el movimiento, sin su ropa ni sus objetos (Iria).
   - El sonido no gasta nada (Uxía).
4. **Pregunta 42, el PC (a, la ★): noches y fines de semana enchufado y conectado.** La memoria de 16 GB se mide la primera semana de enero, con el editor, MetaHuman y la compilación a la vez. Si pasa de 14 GB, se compran 16 GB más (50–100 €, por verificar) antes de U2.
   - Como el PC sigue pidiendo «Permitir una vez» para cada orden (`tareas-pc.md` §3.8), las sesiones se juntan en pocos scripts (`primera.ps1 -Jugar`) y se avisa al director antes de empezar.
   - Antía pide al menos 3 sesiones por semana de 3–4 horas.

## Consecuencias

- **Calendario:** con la estimación de Antía (unas 25 semanas de programación en Unreal, §13) y el reparto de 0077, la demo completa llega **hacia el verano de 2027** si una Antía se dedica a ella, o **hacia el final de 2027** si reparte su tiempo con el núcleo. Roi recalcula los hitos U1–U5 de `demo-unreal.md` con estas cifras. Las fechas de abril del plan eran anteriores a la estimación de Antía.
- **Primer hito (U1, el castro de verdad):**
  - la comarca hasta el horizonte (Xoán y Antía; rama `claude/unreal-comarca`, pendiente de probar en el PC);
  - el relieve del año 1 corregido (Xoán, con Iria);
  - capas de suelo y vegetación por reglas;
  - las cabañas del año 1 en sus estados de obra;
  - el ambiente sonoro por tiempo (Uxía).
- **Licencias:** antes de bajar nada de Fab, Megascans o MetaHuman, se leen en el PC sus licencias oficiales y se anotan en `licencias.md`. Megascans y MetaHuman no se suben al repositorio público, porque la licencia de Fab prohíbe redistribuir los recursos sueltos (Xoán).
- **Freesound:** Uxía necesitará la cuenta del director para bajar los originales antes de U2 (`tareas-pc.md` §6). Se le pedirá cuando toque.
