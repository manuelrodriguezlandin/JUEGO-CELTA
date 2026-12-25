# ¿Se podía ir a recuperar el ganado robado al castro del ladrón?

> Entrada del códice, v0 (25-12-2026), decisión 0085 §3 y ADR 0063 §21.22–§21.24 (orden «ir a por lo robado»). Revisada por Iria en otra instancia (25-12-2026).

## En pocas palabras

- En el juego, cuando ya se sabe quién robó, la casa robada puede ir con los suyos **al castro del ladrón a recuperar su ganado**, durante un mes desde el robo. La otra vía es esperar a que la reclamación siga sola, con un mediador.
- **No hay ningún texto que cuente esto en Galicia.** Es una **reconstrucción**.
- Se apoya en dos comparaciones: lo que Estrabón, desde Roma, dice de los montañeses del oeste de la península que robaban a sus vecinos, y las leyes medievales de otros pueblos, como el irlandés, que permitían **llevarse ganado de quien debía**, con pasos fijos y testigos.
- Ir es lo más rápido, pero lo toman como un ataque: a menudo hay golpes, y no se olvida.

## Lo que se sabe

- **Estrabón** (griego, hacia el cambio de era, III 3, 5), hablando de las tierras entre el Tajo y el extremo noroeste, dice que los montañeses, con tierras pobres y poco que tener, «codiciaban lo de los otros», y que los demás, por defenderse, dejaron sus campos y acabaron también viviendo de la guerra. En III 3, 8 añade que los cántabros aún tenían sus bandas de ladrones y que otros pueblos habían dejado de saquear a los aliados de Roma. Escribe para justificar la conquista y pinta a los de fuera como salvajes: sirve como indicio de que el robo de ganado era corriente, **no como descripción de cómo se respondía**.
- **De Galicia** no hay ninguna fuente sobre qué hacía una comunidad robada para recuperar lo suyo.

## Lo que se discute

- **Si el robo de ganado era la guerra de todos los días** en los castros, o si es una lectura que se apoya demasiado en los autores romanos. Lo contamos en «El robo de ganado».

## Lo que hemos reconstruido

- **Ir con los suyos a buscarlo.** Sin rey ni juez por encima del castro, lo más verosímil es que quien sabe quién le ha robado fuera a reclamarlo en persona. Suponemos que lo que separaba recuperar lo propio de atacar era **el tiempo y la forma**: ir pronto, a cara descubierta y solo a por lo que es tuyo. Es un razonamiento nuestro, no algo que diga una fuente. Por eso el juego solo lo deja hacer durante un mes y solo cuando se sabe quién fue; pasado ese plazo, ir por la fuerza ya no es recuperar, es atacar.
- **El derecho irlandés como comparación.** Las leyes de la Irlanda temprana (escritas en los siglos VII y VIII d. C., mil años después y lejos de aquí) regulaban el *athgabál*, el embargo: llevarse ganado de quien debía y no respondía, con un aviso previo, un plazo para pagar y testigos. No es lo mismo que recuperar ganado robado, y es muy posterior: lo usamos solo para mostrar que **llevarse ganado de otro podía ser una vía aceptada, con reglas**, y no siempre un acto de guerra.
- **Quién va.** La casa robada, sus parientes y quien quiera sumarse, como en una persecución; el ganado es suyo y la decisión de ir también («Es su ganado: dirá sí o no»).
- **Quién defiende.** En el castro del ladrón no sale todo el mundo: la partida llega de día y sin avisar, mucha gente está en el campo o con el ganado, y el robo es asunto de la casa que robó y de sus parientes. A veces devuelven el ganado al ver que se va en serio; otras, hay golpes.
- **Lo que deja.** Pase lo que pase, el otro castro lo recuerda, y si hay heridos puede querer devolverlo.

## Fuentes

- Estrabón III 3, 5 y III 3, 8. Traducción de Jones (Loeb), en LacusCurtius. Cotejado (otra vez el 25-12-2026).
- *Athgabál*: Wikipedia en inglés, «Cethairṡlicht Athgabálae», y la bibliografía sobre el embargo del proyecto CODECS, que remiten a Kelly, F. (1988), *A Guide to Early Irish Law*, pp. 177–186, y a Binchy, D. A. (1973), «Distraint in Irish Law», *Celtica*. **No hemos leído ni a Kelly ni a Binchy**: solo esas fichas.

## Para el estudio

- Dictamen: ADR `docs/decisiones/0063-conflictos-c1-g1.md` §21.23 («De fondo»); reglas en §21.22 y §21.24 (P1490–P1496).
- Biblia: `docs/historia/04-hierro-castreno/robo-de-ganado-pelea-investigacion-y-aportes.md`, `cooperacion-y-conflicto.md` §9.9 («perseguir el ganado robado»).
- Diseño: `docs/diseno/conflictos.md` §17.3.3 y §17.13.
- [SIN VERIFICAR]: Kelly (1988), las páginas sobre el embargo y si trata el ganado robado aparte; pendiente en `docs/tareas-pc.md` §4, punto 24. El punto (c) de §21.23 (las sociedades pastoriles que distinguen recuperar de atacar por el plazo) no tiene aún una fuente leída: aquí va como razonamiento, no como dato.

### Estado de la revisión (dentro de «Para el estudio»)

Apta con cambios (hechos). Iria, en otra instancia, 25-12-2026: cotejado Estrabón en LacusCurtius. III 3, 5 explica el bandidaje de los lusitanos y de las tierras entre el Tajo y los ártabros, no «el norte de la península»: corregido. III 3, 8 (los cántabros, que «aún hoy más que los demás» mantienen sus bandas, y los pueblos de las fuentes del Ebro que dejaron de saquear a los aliados de Roma) está bien citado. Lo de «en muchos pueblos sin rey ni juez…» se presentaba como dato general sin fuente leída (el punto c de ADR 0063 §21.23): ahora es razonamiento declarado. «Nadie obliga a otra casa» no casaba con el juego: la partida de la 804 es la de la persecución (`pick_party`: la casa, sus parientes y los demás). Las leyes irlandesas se escriben en los ss. VII–VIII d. C.: «medievales», no «antiguas». El plazo de un mes, «solo cuando se sabe», la otra vía con mediador y quién defiende (P1490) casan con ADR 0063 §21.22 y §21.24.
