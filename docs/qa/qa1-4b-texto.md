# QA 1 de la 4b en el prototipo de texto (ADR 0063 §16–§19)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 19-12-2026 · **Versión:** `main` en d308787 (la 4b del texto entró en c49b83e). Compilado en la nube (`build/uxia`, debug).

## Qué he jugado

- `robo.txt` tal cual (semilla 42) y variantes con `--pruebas` (`cuentas` cada semana, `plan` antes y después de la parada).
- El común con vecinos, solo `seguir` ×30 (unos 5 años), semillas **1–10**: 43 paradas de robo. Y `seguir` ×200 (unos 38 años), semillas **11–18**: 240 paradas, para ver secuelas y lo que se repite.
- Todos los comandos nuevos: `postura` (las tres y sin nada), `perseguir ya|juntar <n>|dejar [persona]` con límites (1, 9, sin número, palabra mala), `encuentro` (las cuatro, «hablar» con los de lejos), `plan`, `papel` con todos los papeles y los «no» (mujer, niña, bebé, de otro castro, número que no existe, nombre repetido, papel que no existe, `defecto`).
- `llevar 39` (Vecius, la casa robada) en El común el día de la persecución, con y sin `perseguir ya`.
- Una vida con vecinos: semilla 42, Vecius [39] (sale con la partida; robo no oído) y semilla 9, Veroblius (encabeza; robo oído la primera noche). `hacer descansar` durante la partida.
- Guardar y cargar: en la parada del robo (semillas 42, 9 y 1) y en la noche del robo en Una vida (semilla 42). **Las huellas salen iguales** de corrido y cargando en las cinco.

Ningún cuelgue ni error. Ningún hueco `{…}`. Las frases de Iria de §19.4 están puestas («sin que nadie lo oiga», «el castro se pondrá atento», «hacia donde viven», «tiene una de pecho», «salió tras ellos» en pasado, «se han llevado»). El «no» de `hacer` en Una vida es la frase de P1081. Las secuelas salen en el parte y en `gente` («cojea», «mano torpe»; 9 en 8 × 38 años), sin «pecho flojo» en lo que jugué.

## Hallazgos

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| Q1 | **Crítica** | Con `llevar` la noche del robo, el día vivido cuenta otra persecución y otro desenlace que el parte | @Antía |
| Q2 | **Importante** | «Quien encabeza» del plan no cuenta: la partida la encabeza otro, a veces el que tiene otro papel | @Antía, @Roi |
| Q3 | **Importante** | Robo oído: «salen ya de noche» y «están fuera», pero salen a media mañana, o nadie, o lo que digas mañana | @Antía, @Roi |
| Q4 | **Importante** | Una vida: tu propio robo y tu persecución en tercera persona, «quien encabeza» literal y horas que no cuadran | @Antía, @Iria |
| Q5 | **Importante** | La confianza que cuesta velar no se ve: las quejas quedan en «… y N más» y el cierre dice «−6» sin motivo | @Antía, @Roi |
| Q6 | **Importante** | En la propia parada del robo, el parte puede esconder la línea del robo y la de «Atentos» | @Antía |
| Q7 | Menor | «dieron uno cerdo por la ofensa» | @Antía |
| Q8 | Menor | «salió tras ellos con los suyos» donde la parada sí daba los nombres | @Antía |
| Q9 | Menor | Tras cargar en la parada: falta «Si no dices nada: …» y el día sale «Sin novedades» | @Antía |
| Q10 | Menor | Cargar cambia la línea de la despensa (fuera de la 4b) | @Antía |
| Q11 | Menor | `mis-ordenes` dice «tipo 800/801/802/803» | @Antía |
| Q12 | Menor | Dos papeles a la misma persona: los dos «dijo que sí» y solo queda uno, sin decirlo | @Antía |
| Q13 | Menor | El «no» de `papel … salen` a una mujer mezcla la razón de la cojera | @Antía, @Iria |
| Q14 | Menor | `postura` tras cambiarla dice la de hoy, sin «(desde mañana: …)» | @Antía |
| Q15 | Menor | Lo reclamado y recuperado en la persecución: la cuenta se cierra sin línea, o la cuenta dos veces | @Antía |
| Q16 | Menor | «No se dan por pagados de los golpes: vendrán a por ganado» con heridas ese día y sin contar la pelea | @Antía, @Iria |
| Q17 | Menor · diseño | Una madre con criatura de pecho, aceptada como vigía de noche | @Roi |
| Q18 | Menor · ritmo | Dos de cada tres persecuciones acaban en «Llegaron tarde» | @Roi |

### Q1 · Crítica · `llevar` cuenta una persecución que no es la que pasa

- **Reproducir:** `galsim_texto --vecinos` (semilla 42): `seguir hasta aviso` (parada del 13-IV), `perseguir ya`, `llevar 39`, `seguir` ×3 hasta la noche, `soltar`, `seguir`.
  - En la noche de Vecius: «Reburrus [7] **juntó gente y salieron por la tarde**. Los alcanzaron; al ver que eran tantos, los del norte huyeron y **dejaron la vaca**.»
  - En el parte de El común, ese mismo 14-IV: «Reburrus [7] **salió tras ellos** con los suyos. Los alcanzaron, pero Reburrus [7] no quiso arriesgar a los suyos y **mandó volver**.» (La vaca no vuelve.)
- Sin `perseguir`, la copia y el mundo cuentan lo mismo. **Parece que la copia del día vivido no lleva la 802 dada en la parada:** juega lo de por defecto («juntar») y sortea otro encuentro. La jugadora vive que recuperan la vaca y el parte le dice lo contrario.
- **Por qué crítica:** es justo el día que la parada te invita a vivir, y te cuenta un hecho falso. Para @Antía: que `rebuild_copy` lleve las órdenes de mañana ya en cola (y una prueba: `robo.txt` con `llevar 39` antes del `dia` debe dar la misma línea en la noche y en el parte).

### Q2 · Importante · «Quien encabeza» del plan no cuenta

- **Reproducir:** semilla 42, `papel 72 encabeza`, `seguir hasta aviso`. Al día siguiente: «Camalus [72] será quien encabece: … dijo que sí». `plan` enseña «Quien encabeza: Camalus [72]» y abajo «**Hoy solo cuentan quien encabeza**, los que salen, los vigías y quien cura». La parada y la persecución: «Reburrus [7] junta gente…», «Reburrus [7] juntó gente y salieron».
- **Peor:** con `papel 7 cura` (el guion `robo.txt`), `plan` pasa a decir «Quien encabeza: Vecius (por defecto)», pero la partida la encabeza **Reburrus [7], el que cura**, y sale. §16.2 dice que quien tiene otro papel sale después; `pick_party` (`conflicts_defence.cpp`, hacia la línea 228) elige al jefe por caza entre los primeros 8 sin mirar `other_role` ni el papel 7, y luego lo mete a la fuerza en la partida.
- **Propuesta:** @Roi decide si «encabeza» cuenta ya (§16.2.2 dice que solo cuentan salen, vigías y cura; entonces la línea de `plan` miente y `papel … encabeza` debería decir «aún no cuenta»). En los dos casos, @Antía: el jefe por defecto del plan y el de la partida, la misma cuenta; y quien cura no encabeza mientras haya otro.

### Q3 · Importante · El robo oído: «salen ya de noche», pero no

- **Reproducir:** `--vecinos --seed 9`, `dia` (robo oído la primera noche, el 21-III). Parte: «Mientras Veroblius y los suyos **están fuera**, el ganado se queda dentro…». Parada: «(se oyó: **salen ya de noche**)» y «Si no dices nada: Veroblius sale tras ellos con Triteus».
  - Con `perseguir dejar`, al día siguiente: «Nadie sale tras ellos: la casa de Veroblius lo reclamará.» (¿Y los que estaban fuera?)
  - Con `perseguir juntar 6`: «Veroblius juntó gente y salieron a media mañana.»
  - Semillas 11–18: la misma parada dice «(se oyó: salen ya de noche)» y, debajo, «Si no dices nada: Viriatus [64] junta gente para salir **a media mañana**», o «Si no dices nada: **nadie sale** tras ellos».
- **Por qué importa:** la parada se contradice a sí misma. Para @Roi: o la partida del robo oído sale de verdad esa noche (y la parada solo ofrece el encuentro), o la frase dice «se oyó: pueden salir al alba». Para @Antía: «Mientras … están fuera» solo cuando salen de verdad.

### Q4 · Importante · Una vida: tu robo y tu persecución, como si fueran de otro

- **Reproducir 1:** `--vecinos --modo vida --seed 9`, `llevar Veroblius`, `seguir` ×2. Noche del 21-III:
  - «De noche se oyó al ganado de **la casa de Veroblius**…» y «Después de lo de **la casa de Veroblius**…» (es tu casa).
  - «Mientras **quien encabeza** y los suyos están fuera…»: «quien encabeza» sale literal, y eres tú.
  - Noche del 22-III, en este orden: «Los de abajo devolvieron a tu casa la vaca…», «Tu casa reclama…», «**Veroblius** salió tras ellos con Triteus y Vecius. Los alcanzaron; **Veroblius** habló con ellos…» (tú). Primero se devuelve y luego se reclama.
- **Reproducir 2:** semilla 42, `llevar 39` (Vecius), `dias 23`, `seguir` ×2, `dormir`. Al alba: «Estás fuera, con Reburrus [7] (Perseguir)… Haces: perseguir» y la mañana y la tarde son «perseguir». Por la noche: «Reburrus [7] juntó gente y **salieron por la tarde**».
- De paso, en esa misma persecución: «Tarde: perseguir fuera; se te acerca Boutius [59] a charlar un rato», y Vecius te pide que cuides de Aetura mientras persigues (semilla 9). Las charlas no deberían salir durante una persecución.
- **Propuesta (@Antía, frases a @Iria):** con tu casa, «tu casa» también en el robo y en «Atentos»; contigo en la partida, «Saliste tras ellos con …» / «hablaste con ellos»; nunca «quien encabeza» suelto; y las líneas del día en orden (reclamar, salir, devolver). Si la partida junta gente y sale por la tarde, la mañana no es «perseguir».

### Q5 · Importante · Velar cuesta confianza y no se ve

- **Reproducir:** `robo.txt` (semilla 42). Tras `postura atentos` (14-IV), el `seguir` hasta el 20-VI esconde las quejas en «… y 3 más». Con `--pruebas` y `dia 7` cada semana, salen «Las casas se quejan: llevan 34, 41, 48… días velando sin que pase nada» y el coste sube 1 cada semana hasta 6. El cierre de primavera dice «Confianza media 48 (**−6** desde la estación pasada)» junto a «7 casas bien: +14», **sin decir por qué** baja.
- **Propuesta:** @Antía, el cierre de estación con su línea («velar sin motivo: −6») y la queja como aviso que no se recorta. @Roi, ¿la queja semanal repetida vale, o una al empezar y otra en el cierre?

### Q6 · Importante · La propia parada puede esconder su robo

- **Reproducir:** `--vecinos --seed 1`, `seguir` ×2: parada del 17-XII-300. El parte acaba en «… y 12 más.» y la línea del robo («Esta noche, sin que nadie lo oiga, se llevan la vaca de la casa de Adronus [62]…») y la de «el castro se pondrá atento» son de las escondidas. Después ya no salen en ningún parte. Queda el bloque «ROBO DE ESTA NOCHE», que lo salva a medias.
- **Propuesta:** las líneas de la guerra (robo, postura, heridas y muertes) no se recortan nunca, como las muertes.

### Menores

- **Q7:** «Los del norte devolvieron la vaca a la casa de Viriatus y dieron **uno cerdo** por la ofensa» (semilla 9, 11-V-297; 10 veces en las semillas 11–18). `some_heads` en la compensación de robo (`conflicts_text.cpp`, hacia la línea 208). Ya estaba en la 3a, pero ahora sale en el texto normal.
- **Q8:** con el robo oído, y en El común tras `llevar`, la persecución dice «salió tras ellos **con los suyos**», aunque la parada nombraba a Triteus (semilla 9, 22-III-300; semilla 42 con `llevar 39`). `party_seen(e.day - 1, …)` no la encuentra.
- **Q9:** `--cargar` de una partida guardada en la parada (semilla 42): el bloque sale **sin** «Si no dices nada: Reburrus [7] junta gente…», y el parte dice «Sin novedades.» (se pierde la línea del robo). Lo que pasa después y la huella son iguales.
- **Q10 (fuera de la 4b):** cargando en la parada, la línea de la despensa cambia («la comida se acaba a mediados de enero» frente a «juntándolo todo, la comida llega a la siega») y sale un aviso que de corrido no sale (semilla 9, 8-VIII-300). Es la memoria de E1, que no se guarda.
- **Q11:** `mis-ordenes` dice «tipo 801 … aplicada», «tipo 802 … pendiente». Debería decir «papel: Corollea, vigía», «perseguir: ya».
- **Q12:** `papel 67 vigia` y `papel 67 cura` el mismo día: el parte da las dos como «dijo que sí» y `plan` solo la enseña como quien cura, sin ningún aviso.
- **Q13:** `papel 67 salen` (Corollea): «no puede ser de los que salen: a una mujer o a alguien de 14 o 15 años solo si lo pide, **y quien cojea no sale**». Corollea no cojea: hay que dar solo la razón que toca.
- **Q14:** `postura peligro` y luego `postura`: «Postura: Tranquilos.» Falta «(desde mañana: En peligro)». Dos `postura peligro` seguidas dan dos órdenes.
- **Q15:** cuando la persecución recupera el ganado, la reclamación de esa mañana («La casa de Vecius reclama a los del norte la vaca…») se cierra sin ninguna línea. Con «hablar» sale dos veces: «habló con ellos y la devolvieron» y «Los de abajo devolvieron a la casa de Veroblius la vaca; lo hablaron los parientes» (semilla 9, 22-III-300).
- **Q16:** semilla 1, 16-V-299: «Los de abajo no se dan por pagados de los golpes: vendrán a por ganado.» Ese mismo día salen tres heridas propias y «uno de los de abajo quedó malherido», sin que se cuente ninguna pelea. Se lee como si los golpes vinieran de la nada, o como si ya hubieran venido.
- **Q17 (diseño, @Roi):** Corollea, con Mantia de 0 años, acepta ser **vigía** (de noche) y quien cura. El «no» de la criatura de pecho solo vale para los papeles de fuera (salen, avisa). ¿Una madre de pecho vela de noche?
- **Q18 (ritmo, @Roi):** en las semillas 11–18 hay 153 «Llegaron tarde» frente a 83 «Los alcanzaron» (31 de ellos «volverse sin el ganado»), con unas 0,8 paradas al año. La mayoría de las paradas acaban en lo mismo. Con lo de por defecto («juntar», por la tarde) casi siempre se llega tarde, y el bloque no dice que «ya» da más opciones. Idea: que la parada diga la probabilidad en palabras («juntando, lo más fácil es llegar tarde»).

## Lo que funciona

- La parada del robo es clara: qué pasa si no dices nada, qué puedes decir y por qué no se habla con los de lejos. Corta una vez por noche, también con `dia` y `semana`.
- Guardar en la parada y seguir con `--cargar` da la misma partida (huella igual en 5 pruebas, también en Una vida de noche).
- Los «no» de `papel` son buenos: edad, «no vive en Castrolandín», número que no existe, nombre repetido («di su número»).
- En Una vida, «Esta noche los del norte se han llevado la vaca de tu casa: sales tras ellos con Reburrus [7]» y el «no» de `hacer` están muy bien: sabes a qué atenerte.
- Las heridas y las secuelas son sobrias y se entienden; `gente` marca «cojea» y «mano torpe» donde toca.

## Tres impresiones como jugadora

1. **El robo engancha, la persecución todavía no.** La parada me hace sentir que algo depende de mí, pero casi siempre acaba en «Llegaron tarde» y no sé qué habría cambiado. Echo de menos que la parada me dé una pista de lo que arriesgo con cada opción.
2. **El plan da sensación de control que no hay.** Puse a Camalus a encabezar y a Reburrus a curar; los dos «dijeron que sí» y en el robo encabezó Reburrus. Es lo primero que haría quien juega, y lo primero que le quita la confianza en el menú.
3. **En Una vida, mi robo me lo cuentan como a una vecina.** Que me lleven la vaca y salga tras ellos debería ser el día más intenso de la vida de Vecius o de Veroblius, y lo leo en tercera persona, con horas que no cuadran y hasta charlas en mitad de la persecución. Con «tú» y el orden de los hechos bien, esta sería la mejor escena del prototipo.
