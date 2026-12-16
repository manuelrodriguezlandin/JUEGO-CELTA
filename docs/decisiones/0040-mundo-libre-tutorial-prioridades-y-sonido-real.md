# 0040 · Mundo libre tras la campaña, tutorial opcional, campaña aparcada, nuevas prioridades y sonido real

- **Fecha:** 16-12-2026, primera tarde.
- **Estado:** decidido por el director. El menú dentro del juego queda pendiente de sus notas (§6).
- **Relacionado:** 0036 (encargo de menús y campañas), 0038 y 0039 (campañas), `diseno/campanas.md`, `diseno/campanas-contrato.md`, `diseno/menus.md`, `diseno/sonido.md`.

## Mensaje del director (literal)

> cuando acabe la campaña se puede seguir jugando eh en mundo libre y hay eventos que siempre ocurren llegados ciertos años, como por ejemplo la llegada de los romanos. Luego, el menú dentro del juego no me convence pero cuando llegue a casa lo veo mas detenidamente, es importante que sea completo e intuitivo. En la campaña tutorial, esta bien q actúe como tutorial, el juego tiene que preguntar si quieres tutorial, incluiremos mas cosas en la campaña cuando el juego sea mas completo por ahora esta bien. La campaña la desarrollaremos mas próximamente, vamos a centrarnos en otras cosas, me preocupa gráficos, decoración, ambientación, mecánicas y fluidez. Todos los sonidos necesitan sonido real, hay sonidos que alejando la cámara no se escuchan y otros q al acercarte o jugar en primera persona si, entiendes?

## Decisiones

1. **Mundo libre al acabar la campaña.**
   - Al terminar una campaña, con cualquiera de sus finales, se puede seguir jugando la misma partida en mundo libre.
   - Hay sucesos que ocurren siempre al llegar ciertos años, como la llegada de Roma. Los activa el director de sucesos de la visión («cuando la partida llega a un punto coherente con el año y la situación»), con variantes según cómo vaya la partida.
   - En Castrolandín, el tutorial acaba hacia el 280 a. C. Si sigues, el mundo continúa y Roma llegará en su momento (fase 7; base histórica en `historia/05-roma/`).
   - La pantalla final de la campaña ofrece «Seguir en mundo libre» (Roi, en `menus.md` y `campanas.md`).
2. **El tutorial se elige.**
   - El juego pregunta si quieres tutorial.
   - La campaña de Castrolandín vale como tutorial tal como está en el boceto. Se ampliará cuando el juego esté más completo.
   - Detalle de dónde y cómo se pregunta: provisional de Roi.
3. **La campaña se aparca.**
   - Se desarrollará más adelante.
   - El contrato técnico (`campanas-contrato.md`) queda listo para entonces.
   - La etapa 1 que Antía acababa de empezar se archiva en su rama `claude/campana-etapa1`, sin ir a main.
4. **Prioridades ahora:** gráficos, decoración, ambientación, mecánicas y fluidez. Reparto del estudio:
   - **Gráficos y decoración (Xoán):**
     - la vista del año 1 sin recinto, en curso;
     - objetos e interiores con humo;
     - la vida del castro (gente trabajando, animales);
     - en cuanto haya acceso al PC, la porción vertical en Unreal (`tareas-pc.md` §1–3, ADR 0014).
   - **Ambientación (Xoán, Uxía e Iria):** el castro, el paisaje y el sonido de cada estación, con la biblia visual y la de sonido.
   - **Mecánicas (Roi y Antía):**
     - sigue la construcción (fase 2), que es lo siguiente en el orden aprobado (0024 §3): Roi prepara el contrato técnico de su primera etapa en el núcleo y Antía la construye;
     - las habilidades, etapa 2 (quien aprende a curar, ventajas), en cuanto haya hueco.
   - **Fluidez (Antía):**
     - medir lo que cuesta cada sistema por día de juego y fijar un presupuesto por sistema;
     - meter la prueba de rendimiento en la CI.

     **Interpretación provisional:** que el juego vaya suave (sin tirones, fotogramas estables) y que se juegue con soltura (pocos pasos para lo habitual, sin esperas). Se le confirma al director en la siguiente demo.
5. **Sonido real.**
   - Todos los sonidos del juego serán grabaciones reales: propias, CC0 o CC BY, con su licencia leída (`sonido.md` §9). La síntesis solo vale como marcador provisional.
   - Los sonidos de la interfaz que Uxía sintetizó el 16-12 se sustituyen por grabaciones.
   - **Lo que se oye depende de dónde esté la cámara:**
     - de lejos, solo los lechos de ambiente y lo que se oye a mucha distancia (el cuerno, un perro, el hacha);
     - al acercarte, cada fuente por separado;
     - en primera persona, además, lo de la propia persona: pasos, respiración, ropa, sus herramientas y las conversaciones de al lado.
   - `sonido.md` §7.1–7.2 ya tienen la atenuación física y la agrupación de la capa C. Uxía lo formaliza como niveles de detalle del sonido según la distancia de la cámara, con alcances por tipo de sonido. Se probará de verdad en Unreal.
6. **Menú dentro del juego (gestor y persona).**
   - No le convence. Lo mirará con calma en casa.
   - Debe ser **completo e intuitivo**.
   - El estudio no lo rehace hasta tener sus notas.

## Añadido (16-12, tarde) · El PC de trabajo

> mi pc no da la talla pero el de mi hermano si asi que trabajaremos en base a ese pc. Sigue trabajando en el juego mientras tanto

7. **El PC de referencia es el del hermano del director, no el suyo.**
   - Es el que se mide (H0.6, `tareas-pc.md` §1) y en el que se instalan Unreal y las herramientas (§2–3).
   - Los objetivos de fotogramas por segundo y de calidad se fijan con sus cifras.
   - Las cuentas (Epic Games y otras) las crean ellos; el estudio no crea cuentas.
   - Falta saber **cuándo** se podrá usar (pregunta 14 de `pendientes.md`). Mientras tanto se sigue en la nube.
