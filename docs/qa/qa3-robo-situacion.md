# QA 3 · El robo según la situación (Uxía, 24-12-2026)

Jugado sobre `main` en `bf0626c`, que ya lleva los arreglos de la QA 2 (ADR 0063 §21.13, decisiones de Roi en §21.11, §21.14 y §21.16, frases de Iria en §21.12 y §21.15). Compilado en `build/uxia` (debug).

**Qué he jugado:**
- **Los 15 puntos de la QA 2**, con mis órdenes de entonces (no las de los guiones «se ve», salvo en el 13, donde la ruta de la semilla 42 ya no llega a acusar porque P1463 da el caso por sabido antes).
- **El común:**
  - semilla 42, el robo natural del 13-IV: con `juntar 4` y `preguntar`; y 450 días con «dejar»;
  - semillas 5, 8, 11 y 12 con `robo-forzado` (normal, `fuera` y `cercado`);
  - `ver-ganado` al culpable y a un inocente en 12 semillas (1–21);
  - `robo-forzado` en 20 semillas más (30–49) para ver si alguno falla en silencio: ninguno.
- **Una vida, semilla 9:** llevando a Veroblius (los dos robos de su casa, `preguntar` yendo yo, `dormir`) y a Caturo, de otra casa (unos 15 días con dos robos a los de Veroblius, para la charla 10g).

Gravedad: **crítico**, rompe la promesa del sistema o bloquea; **medio**, se nota y confunde; **bajo**, pulido.

## Los 15 puntos de la QA 2

| # | Qué era | Estado | Nota |
|---|---|---|---|
| 1 | La persecución nombra al ladrón | **arreglado** | Semilla 42: «Llegaron tarde: con la lluvia no quedaba rastro que seguir»; semilla 11: «con lo que tardaron en salir». «Les sacan más ventaja», sin nombre. En Una vida, «Llegasteis tarde…». |
| 2 | `dormir` atascado tras «dejar» | **arreglado** | Avisa una vez de lo que dejas y te echas. |
| 3 | No se sabe investigar en Una vida | **arreglado** | `robos` con las órdenes y los vecinos; `preguntar Veroblius 2 1` explica la forma buena; `ayuda` lo nombra. |
| 4 | Cercado: «huyeron» y luego «devolvieron» | **arreglado** | No abre caso; «intento: no se llevaron nada del cercado». Ver el punto 8 de abajo (el título del bloque). |
| 5 | Ver el ganado no cuenta | **casi** | La regla funciona: en 9 robos el culpable se negó 6 veces y aceptó 3 (y entonces «Esa vaca es nuestra»); el inocente se negó 2 de 7. Pero si se niegan los dos, la marca se lee como de uno solo (punto 4 de abajo). |
| 6 | Al alcanzarlos nunca sueltan | **casi** | `robo-forzado … fuera` deja jugar la rama de soltar, y `dejarlos-ir` / `ir-tras-ellos` dan textos distintos. Pero luego `robos` dice «devolvieron la vaca» (punto 3 de abajo). |
| 7 | La pista que señala a uno no para | **arreglado** | Semilla 42: corta a los 7 días con «LO QUE SE SABE DEL ROBO» y «ya no dudan». Ver el punto 6 de abajo (dos frases casi iguales). |
| 8 | El caso abandonado desaparece | **arreglado** | Un solo «Lo damos por perdido» y queda en «Sabidos y acabados». Ver el punto 7 de abajo. |
| 9 | `robo-forzado` falla en silencio | **arreglado** | Dice «no vive en Castrolandín», «no hay nadie que se llame…», «hay varias…: di su número». En 20 semillas más, el robo siempre ocurre. |
| 10 | Las consecuencias antes que la causa | **casi** | En El común está bien. En la noche de Una vida, desde otra casa, sigue al revés (punto 2 de abajo). |
| 11 | Título contradictorio en Una vida | **arreglado** | «nadie lo oyó; al alba: la lluvia borra las huellas», como en El común. |
| 12 | «Sabidos y acabados» con un caso vivo | **arreglado** | Bloque propio «ROBOS SABIDOS · la reclamación sigue». |
| 13 | Tras las paces, «os miran mal» | **arreglado** | «Quedasteis en paz con los de abajo, pero no olvidan que los acusasteis.» (semilla 11). |
| 14 | El día de preguntar no se vive | **arreglado** | Franja «preguntar donde viven los de Alto do Castro» y «Vuelves de donde viven…». Queda un resto bajo (punto 9 de abajo). |
| 15 | El robo de otra casa no se charla | **arreglado** | 10g sale en cada paso (al alba, sabido, devuelto) y la réplica dice lo que se sabe. «Con esta helada, las terneras…» ya casa. Ver el punto 5 de abajo. |

Recuento: 11 arreglados, 3 casi y ninguno igual.

## Fallos nuevos

### 1 · Dos robos la misma noche: la orden va al robo equivocado sin avisar (medio)
- **Reproducir:** `--seed 41 --pruebas`: `robo-forzado 10` (casa de Caturo), `dia`. Esa noche hay además un robo natural a la casa de Veroblius. Luego `perseguir ya`, `perseguir dejar Caturo`, `dia`.
- **Qué sale:**
  - Salen dos paradas iguales, una debajo de otra, las dos con `perseguir ya | perseguir juntar <n> | perseguir dejar`. Ninguna dice cómo elegir el robo.
  - `perseguir dejar Caturo` contesta «Nadie saldrá tras ellos: **la casa de Veroblius** lo reclamará». El nombre no se resuelve (hay más de un Caturo) y la orden cae en el primer robo sin decirlo.
  - El parte del día siguiente dice «Nicer salió tras ellos con Veroblius…», sin decir de qué robo.
  - Con el número (`perseguir dejar 10`) sí va al robo bueno, pero eso solo se sabe leyendo el código (`conflicts_text.cpp`, «An optional person names the house robbed»).
- **Esperaba:**
  - con dos robos, que cada parada diga su forma («perseguir ya Caturo»);
  - que un nombre que no se resuelve dé error en vez de caer en el otro robo;
  - y que la línea de la persecución diga la casa («salió tras los que robaron a la casa de Caturo»).
- **Para:** Antía.

### 2 · En la noche de Una vida, desde otra casa, la reclamación sigue antes que la persecución (bajo; resto del punto 10)
- **Reproducir:** `--seed 9 --modo vida`, `llevar Caturo`, `seguir` ×5 (noche del 22).
- **Qué sale:** «La casa de Veroblius reclama a los de abajo las dos vacas…» y, debajo, «Veroblius salió tras ellos con Triteus. Salieron de noche, pero no dieron con ellos…».
- **Esperaba:** el mismo orden que ya tiene El común (`NewsLine::step`): primero la persecución y luego la reclamación.
- **Para:** Antía.

### 3 · Si sueltan la vaca y huyen, `robos` dice «devolvieron la vaca» (bajo)
- **Reproducir:** `--seed 5 --pruebas`: `robo-forzado Mearus fuera`, `dia`, `perseguir ya`, `encuentro dejarlos-ir` (o `ir-tras-ellos`), `dia`, `robos`.
- **Qué sale:** el parte, bien: «al verlos, soltaron la vaca y echaron a correr monte arriba». Pero `robos`: «acabó: **devolvieron** la vaca».
- **Esperaba:** «acabó: la soltaron y volvió a casa» (nadie devolvió nada, y «devolvieron» hace pensar que se supo quién era).
- **Para:** Antía. La frase, a Iria.

### 4 · Si se niegan los dos a sacar el ganado, la marca parece de uno solo (bajo)
- **Reproducir:** `--seed 11 --pruebas`: `robo-forzado Mearus`, `dia`, `perseguir dejar`, `dia`, `ver-ganado 1 1`, `dia`, `ver-ganado 1 3`, `dia`, `robos`.
- **Qué sale:** «se sospecha de los de Alto do Castro y de los de más allá de Alto do Castro (se negaron a sacar su ganado)». Parece que solo se negaron los segundos, aunque las dos líneas de abajo dicen que se negaron los dos.
- **Esperaba:** la marca detrás de cada uno, como propuso Iria (§21.12.4): «de los de Alto do Castro (se negaron…), y de los de más allá… (se negaron…)». O una sola al final: «(se negaron los dos)».
- **Para:** Antía.

### 5 · La charla 10g: «se ha arreglado» cuando a esa casa aún le falta ganado, y la misma línea dos veces (medio)
- **Reproducir:** `--seed 9 --modo vida --pruebas`: `llevar Caturo`, `seguir` ×3, `robo-forzado Veroblius` (segundo robo a la misma casa: dos cabras, con lluvia), y `seguir` ×40.
- **Qué sale:**
  - El 25-III, Burnus: «Lo de los de Veroblius se ha arreglado. Mejor para todos.» Y el 3-IV, Ammia: «Los de Veroblius ya no reclaman nada: se ha arreglado.»
  - Las dos hablan de las vacas devueltas (el mismo hecho, «origen robo_casa del 24 de marzo»). Pero a esa casa le siguen faltando las cabras, robadas la noche del 22 y sin averiguar.
  - Son dos líneas del mismo paso y del mismo caso, y P1464 pedía una por paso y caso.
  - Además, la respuesta 1 es «¿Se supo quién fue?» cuando ya te lo habían dicho en la velada del 22 («ya no les queda duda: fueron los de abajo»). La réplica «Sí: los de abajo» está bien, pero la pregunta sobra.
- **Esperaba:**
  - que, si la casa tiene otro robo abierto, la línea diga qué se arregló («Lo de las vacas de los de Veroblius se ha arreglado»), o que no diga «ya no reclaman nada»;
  - una sola línea por paso y caso;
  - y, si ya se sabe quién fue, otra respuesta en lugar de «¿Se supo quién fue?».
- **Para:** Antía (una por paso y el hueco `{lo}`) e Iria (la frase y la respuesta).

### 6 · La pista fuerte y la débil se leen como la misma frase (bajo)
- **Reproducir:** `--seed 42`: `seguir hasta aviso`, `perseguir juntar 4`, `encuentro ir-tras-ellos`, `dia`, `preguntar Vecius 1 4`, `seguir hasta aviso`.
- **Qué sale:** en Novedades, «17 de abril: Alguien vio pasar ganado al alba… iba hacia los del otro lado del río o hacia los del norte». Justo debajo, en la parada: «Alguien vio pasar ganado al alba… iba con los del norte». Son dos personas distintas en dos días distintos, pero parece la misma frase corregida. Además, la parada no lleva fecha.
- **Esperaba:** «21 de abril: **Otro** vio pasar…», o la fecha delante, para que se entienda que es una pista nueva.
- **Para:** Antía. La palabra, a Iria.

### 7 · «Sabidos y acabados» guarda casos de los que nunca se supo nada (bajo)
- **Reproducir:**
  - `--seed 12 --pruebas`: `robo-forzado Reburrus cercado`, `dia`, `robos` (un intento);
  - `--seed 42`: «dejar» siempre hasta el 17-IV-299 y `robos` (dado por perdido sin saber quién fue);
  - `--seed 42`, la ruta del punto 6, y `robos` el 12-VI: «acabó: se quedó así».
- **Qué sale:**
  - Un intento y un caso perdido sin saber nada van bajo «ROBOS **SABIDOS** Y ACABADOS».
  - El perdido sale como «lo dan por perdido» desde el 12-VII-300 y cambia solo a «acabó: se dio por perdido» al año del robo, sin que pase nada nuevo.
  - «acabó: se quedó así» (los del norte no devolvieron la vaca y se rompió el trato) se queda corto.
- **Esperaba:**
  - el título «ROBOS ACABADOS · del último año», o «Sabidos o acabados»;
  - «acabó: se dio por perdido» desde el día en que se deja;
  - y «acabó: no la devolvieron; con los del norte ya no hay trato».
- **Para:** Antía. Las frases, a Iria.

### 8 · `robo-forzado` sin cercado nunca se oye, ni con vigía (bajo, herramienta de QA)
- **Reproducir:** `--seed 9 --modo vida --pruebas`, llevando a Veroblius, con el robo forzado del 22. Esa noche Veroblius «vigila de noche», y el robo sale «nadie lo oyó».
- **Por qué pasa:** `NeighbourSystem::forced_theft` pone `heard = to_pen`, sin sortear la detección ni la postura.
- **Qué pido:** solo que la ayuda de `robo-forzado` lo diga («sin cercado, nadie lo oye»), para que quien pruebe no lo tome por un fallo de la vigía. En el juego no pasa: el robo natural sí sortea.
- **Para:** Antía.

### 9 · Restos de tercera persona y de tiempos (bajo)
- **Reproducir:**
  - Una vida, semilla 9, llevando a Veroblius, después de `preguntar 2 1`: en `robos` sale «24 de marzo: **Veroblius fue** a preguntar…», cuando eres tú («fuiste»).
  - El común, cualquier robo sin oír (semilla 11 forzado, semilla 41): el parte dice «**Esta noche**, sin que nadie lo oiga, se llevan…; al alba verán…», y justo debajo la parada titula «ROBO **DE ANOCHE**».
- **Esperaba:** «fuiste» en Una vida. Y que el parte y la parada hablen de la misma noche con el mismo tiempo verbal: «Esta noche» en los dos, o «Anoche» en los dos.
- **Para:** Antía. El tiempo verbal, a Iria.

### 10 · Los alcanzados con los que se habla no dejan dicho quiénes eran (bajo, idea)
- **Reproducir:** `--seed 5 --pruebas`: `robo-forzado Mearus`, `dia`, `perseguir ya`, `dia`, `robos`.
- **Qué sale:** «Los alcanzaron; Medamus habló con ellos y la devolvieron». En `robos`, «acabó: devolvieron la vaca», sin nombre, en «Sabidos».
- **Esperaba:** si hablaron con ellos, el castro sabe quiénes eran: «habló con los de Alto do Castro» o «eran los de Alto do Castro». Callarlo aquí no protege nada y deja «Sabidos» sin lo sabido.
- **Para:** Antía. Si debe saberse, que lo diga Roi.

## Lo que ya funciona
- **La persecución ya no delata al ladrón.** Lo que desmontaba la investigación de la QA 2 ha desaparecido en las tres semillas en que salía.
- **`ver-ganado` es una herramienta de verdad.** Avisa del coste antes de pedirlo («lo tomarán a mal, hayan sido o no»). El culpable se niega más que el inocente. Y cuando acepta, «Esa vaca es nuestra» corta el tiempo y da el caso por sabido al momento (semilla 8). Es el mejor momento del sistema.
- **La pista fuerte para el tiempo** y dice «ya no dudan». A los de fuera ya no se les acusa: se reclama «por medio de quien trata con ellos».
- **El cercado** no abre un caso sin pérdida.
- **`robos` en Una vida** enseña las órdenes y los vecinos, y avisa a quien no encabeza la casa robada.
- **La charla 10g** convierte el robo del vecino en conversación de velada, y nadie nombra a quien el castro no sabe. En ninguna partida sin `--pruebas` he visto un «[fue: …]».
- **Las paces** se dicen bien.

## Impresiones como jugadora

1. **Ahora sí es una investigación.** Sin el nombre en el parte, `robos` me deja con sospechas de verdad. Pedir ver el ganado es un riesgo que se nota: me ha salido bien una vez (la vaca vista) y mal otras (se niegan y te quedas con el recelo). Es justo el dilema que pedía el director. Lo que menos se entiende, en El común, es a quién mandar a preguntar y qué gano frente a ver el ganado. Una línea en `robos` con los tres caminos y su precio («acusar: rápido, si fallas ofendes · ver-ganado: un día, siempre ofende algo · preguntar: días fuera, no ofende») ayudaría mucho.
2. **Las paradas llegan cuando toca.** Robo, pista fuerte y res vista paran. Lo demás deja correr el tiempo. Solo chirría el caso raro de dos robos en una noche (punto 1), que además es lo que pasará con más castros alrededor.
3. **Desde otra casa, el robo ya se vive.** La velada en que alguien te dice «se han llevado ganado de los de Veroblius; si se atreven con ellos, se atreven con cualquiera» hace pueblo. Falta pulir el cierre: no puede estar «arreglado» lo de una casa a la que todavía le faltan las cabras.

## A quién le toca

- **Antía:** 1, 2, 3, 4, 5 (una línea por paso y el hueco de qué se arregló), 6, 7, 8, 9 y 10 (el texto).
- **Roi:** 10 (si con los alcanzados con los que se habla el castro sabe quiénes eran) y la idea de la línea de los tres caminos en `robos`, si le parece de diseño.
- **Iria:** nada que vetar. Pasan por ella las frases de 3, 5, 6, 7 y 9.

Recuento de los fallos nuevos: 0 críticos, 2 medios y 8 bajos.
