# QA 3 de las charlas de Una vida: las visitas y P971–P978 (ADR 0070, `conversacion.md` §12.13–§12.15)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 19-12-2026 · **Versión:** `main` en a68f408 (visitas en 562ec74) · Solo en la nube, compilado en `build/uxia`.

## Qué he jugado

- `galsim_texto --modo vida`, **las mismas semillas y personas que en la QA 2**: 7 (Camalus, `elegir 1`), 11 (Medama, `elegir 2`), 42 (Reburra, con su bebé Cilenus [159], nacido el 2-I, `elegir 3`) y 3 (Clutamus, `elegir 1`).
- En cada una, **dos semanas de verano** (`dias 105` + 14 días) y **dos de invierno** (`dias 290` + 14), solo `seguir` y `dormir`, en dos tandas: **respondiendo siempre 1** (aceptar visitas, obras y cuidados) y **siempre 2**.
- **Obras de otra casa:** tres semanas de primavera (`dias 60` + 21) en las cuatro semillas, respondiendo 1, con `--pruebas`.
- **Romper una visita:** semilla 42, Reburra promete ir a ver a Condisa el 5-I; el 6-I, `hacer cuidar` por la mañana (lo que dice la pista) y, en otra partida, `hacer cuidar` ya en la casa de la visitada.
- **Petición de comida:** semilla 11, invierno, `responder comida 1` y `responder comida 2`.
- **Guardar y cargar con una visita prometida:** semilla 42, `guardar` la noche del 5-I con la visita a Condisa prometida, `--cargar` y 11 días más, frente a los mismos días de corrido.
- El guion `visita.txt` (semilla 42, Comea) con `--pruebas`.

## Días sin nada que decidir (CH12 como se juega, P974)

Cuenta como día con algo que decidir: una línea con respuestas (charla, velada, petición de comida), la línea del alba de un compromiso, una petición de ayuda o un corte que no sea «se acaba una tarea». No cuentan la compañía, las gracias ni las noticias.

| Semilla y persona | Verano, sí a todo | Invierno, sí a todo | Verano, siempre 2 | Invierno, siempre 2 |
|---|---|---|---|---|
| 7 · Camalus | 7 | 5 | 10 | 6 |
| 11 · Medama | 4 | 1 | 6 | 4 |
| 42 · Reburra (bebé) | 7 | 8 | 9 | 10 |
| 3 · Clutamus | 2 | 5 | 3 | 6 |
| **Por semana** | **2,5** (QA 2: 2,9) | **2,4** (3,5) | **3,5** (3,25) | **3,25** (3,75) |

- **Diciendo que sí, mejora mucho:** 2,5 y 2,4 por semana, frente a 2,9 y 3,5. Cada «sí» trae la línea del alba, la visita o la obra y su cierre por la noche. Lo que tira de la cifra son las promesas, no las charlas.
- **Diciendo que no, casi igual que antes:** 3,5 y 3,25. Camalus en la siega sigue con 10 días vacíos de 14, y Reburra con 9 y 10. Las cifras de Antía (2,15; verano 2,75) se parecen a mi tanda del «sí».
- **La velada del día vacío sigue sin salir:** 2 veces en unos 45 días vacíos por tanda (4 %, igual que en la QA 2), las dos en la semilla 11 y las dos sobre otra casa. **La velada que cuenta lo de tu casa (P973) no ha salido ni una vez** en 16 quincenas. En las tres semanas de primavera de la semilla 11 sí sale (obra de los de Mearus, 31-V).
- **La petición de comida (P972):** una sola vez en 14 días (semilla 11, Camalus [76]), con sus tres respuestas, que funcionan («Que no se te olvide.» / «Ya.»). Bien.

## Hallazgos

No he encontrado ningún fallo crítico: ningún cuelgue, ningún hueco `{…}`, ningún «Sin nombre», sin el punto doble de Q2-7, y guardar y cargar con una visita prometida da el mismo texto, línea a línea, que jugarlo de corrido.

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| Q3-1 | Importante | Una promesa que no se puede cumplir se anula sin decir nada, después de que el alba ha anunciado que vas | @Antía, @Iria |
| Q3-2 | Importante | La pista del alba de una visita («Para quedarte: hacer cuidar») no sirve por la mañana; para romperla hay que llegar a la casa, cuando ya te han dado las gracias | @Roi, @Antía |
| Q3-3 | Importante | Una madre deja en casa a su recién nacido de 4 días para ir de visita de noche (P1047: el lactante va con su madre) | @Antía, @Iria |
| Q3-4 | Importante | `sabes` no apunta lo que te acaban de contar (la fiebre de Condisa, la tos de Adronus, la petición de comida) y repite cosas viejas | @Antía |
| Q3-5 | Importante | CH12 jugado: con «no» sigue en 3,25–3,5; la velada del día vacío, en el 4 %, y la de tu casa (P973) no sale | @Roi |
| Q3-6 | Menor | Obra de otra casa cumplida: «Has cumplido lo que le dijiste a Pintamus», que es la cabeza de tu casa, no la casa a la que ayudaste | @Antía, @Iria |
| Q3-7 | Menor | «Comea, la de casa de Clutamus» se lo dicen a Clutamus | @Antía, @Iria |
| Q3-8 | Menor | Dos con el mismo nombre sin distinguir en el corte y en «Estás en casa de los de Comea», y en «¿Te puedo dejar a Pintamus?» | @Antía |
| Q3-9 | Menor | Visita en balde el día de asamblea: «Hoy has dejado sin hacer: reunirse.» | @Antía |
| Q3-10 | Menor | Visita rota: las gracias llegan antes de irte, y por la noche no hay ninguna línea | @Roi, @Antía |
| Q3-11 | Menor | `sabes`: «Lo que se cuenta de Ammia» para lo que se dice del tiempo, y «Cómo va la obra de los de Deocena» tres veces | @Antía |
| Q3-12 | Menor | «Reburra, la hija de Vecius, la pequeña de la madre, ha muerto.», y lo dice otra Reburra | @Iria |

### Q3-1 · Importante · La promesa que se anula en silencio

- **Visita, semilla 42:** `elegir 3`, `dias 290`, respondiendo 1. El 15-I, en la velada, Veroblius dice «Anoche Adronus no dejó dormir a nadie con la tos.» → `responder 1 1` («Mañana iré a verlo»); `sabes`: «ir a verlo, con Adronus, mañana por la noche». Esa noche coge un catarro. El 16-I el alba dice **«Velada: a casa de los de Vecius, a ver a Adronus.»** y, dos líneas más abajo, «Tienes calentura: deberías quedarte en casa.». La velada es «reunirse en casa» con Veroblius. Por la noche no sale nada: ni «Has ido…», ni en balde, ni rota. Con `--pruebas` tampoco hay línea `[pruebas: visita…]`, y en `sabes` la promesa ya no está.
- **Obra, semilla 11:** `elegir 2`, `dias 105`, respondiendo 1. El 4-VII, en la velada, Mantia: «…los de Adronus ya han terminado el barro de las paredes.» → «Mañana iré a echarles una mano.». El 5-VII el alba dice **«Hoy te toca la molienda, pero dijiste que irías a la obra de los de Adronus. (Vas a la obra de los de Adronus. Para quedarte: hacer moler.)»**, pero la cabecera dice «Haces: moler» y se queda moliendo en casa. Por la noche, nada. Es la siega: me parece que la obra no tiene tarea ese día y `work_state` da «anulada» (`kVoid`) en vez de «en balde». Para «en balde» ya existe la frase «En la obra de los de Mearus no hay en qué ayudar: hoy no se trabaja en ella.» (semilla 11, 1-VI), y aquí habría sido la buena.
- **Por qué importa:** el juego anuncia «vas» y luego no vas, sin explicarlo. Es la misma sensación de «mis palabras no cuentan» que quiso quitar P971.
- **Propuesta:**
  1. Si la promesa ya no se puede cumplir al alba (en cama o con calentura, o sin obra ese día), que el alba no diga «Vas…» y diga por qué: «Con esta calentura no vas a ver a Adronus.» / «En la obra de los de Adronus no hay en qué ayudar: …» (@Iria, las palabras).
  2. Si la obra no se trabaja ese día, que sea «en balde», no «anulada».
  3. Mejor aún, no ofrecer «Mañana iré a echarles una mano» cuando mañana no hay obra posible (la siega).

### Q3-2 · Importante · La pista del alba no sirve para la visita

- **Reproducir:** semilla 42 como en Q3-1. El 5-I, `responder 1 1` («Mañana iré a verla», a Condisa). El 6-I el alba dice «(Vas a ver a Condisa. Para quedarte: hacer cuidar.)». Escribo `hacer cuidar`: cambia la mañana, la visita sigue en el plan y por la noche vas igual («Has ido a ver a Condisa, como dijiste»).
- Para romperla hay que dejar correr el tiempo hasta la velada: el corte te lleva a la casa de Camalus, Condisa ya te ha dado las gracias («Gracias por venir a verme.») y entonces `hacer cuidar` te devuelve a casa (`--pruebas`: «rota»).
- **Propuesta:** que la pista diga la franja («Para quedarte esta noche: en la velada, hacer cuidar») o que el corte de la visita salte **antes** de llegar («Te vas a casa de los de Camalus. ¿Vas?»), con las gracias ya dentro. @Roi decide cuál.

### Q3-3 · Importante · La recién parida y su bebé

- **Semilla 42, 6-I:** Reburra parió a Cilenus [159] el 2-I. El 6-I por la noche va a casa de los de Camalus («Estás en casa de los de Camalus, con Camalus, Dovaecia, Condisa»). Cilenus no va con ella: se queda en casa. Por la noche, «Hoy has dejado sin hacer: cuidar».
- P1047 dice «un lactante va con su madre, como siempre». Aquí no va, o por lo menos no sale en «Estás en casa de… con…».
- **@Iria:** aunque fuera con el bebé, ¿tiene sentido que una mujer a los 4 días del parto salga de noche, en enero, a una casa con una enferma? Si no lo tiene, que no se le ofrezca «Mañana iré a verla» (o que salga «en balde» por eso) durante el puerperio.

### Q3-4 · Importante · `sabes` no apunta lo nuevo

- **Semilla 42, 5-I:** Veroblius cuenta que Condisa tiene fiebre y Reburra promete ir. En `sabes` no aparece «Que Condisa tiene fiebre», pero sí «Que Mantia tiene fiebre» y «Que Deocena tiene fiebre», que ya estaban. El 15-I pasa lo mismo con la tos de Adronus.
- **Semilla 11, 9-I:** `responder comida 1` («Lo hablaré en casa»). P972 pide que quede en `sabes`, y no sale nada.
- **Mi lectura (sin comprobar):** `known_` descarta un hecho si ya hay otro con la misma clave (`key_of`). Si la clave de la fiebre va por casa y no por persona, la fiebre de Condisa se confunde con la de otra persona de la misma casa. Lo de la comida puede ser que `hambre_casa_otra` no exista como plantilla.

### Q3-5 · Importante · CH12 jugado

La tabla de arriba. Para @Roi:
- Lo que de verdad llena el día son las promesas (el «sí»). Quien dice que no, o quien está en casa con un bebé, sigue igual que en la QA 2.
- La velada del día vacío sale en el 4 % de esos días, y la de tu casa (P973) no ha salido ni una vez en estas 16 quincenas.
- No pido nada antes de M2b, pero la cifra de CH12 que se dé por buena (2,15) es la del jugador que dice que sí. Con «no», mis cuatro personas están en 3,25–3,5.

### Q3-6 · Menor · «Has cumplido lo que le dijiste a Pintamus»

- **Semilla 11, primavera:** `elegir 2`, `dias 60`, respondiendo 1. El 24-V, en la velada, Pintamus (cabeza de la casa de Medama) cuenta: «Hoy me han contado que… los de Adronus ya duermen en su casa nueva.», y la respuesta 1 es «Mañana iré a echarles una mano». Ofrecer ayuda para una casa ya acabada choca, aunque tengan otra obra abierta. El 25-V Medama construye allí. Por la noche: «Has cumplido lo que le dijiste a Pintamus.».
- Con P971 el compromiso es con la casa de la obra. La visita lo dice bien («Has ido a ver a Condisa, como dijiste»); la obra debería decirlo igual: «Has echado una mano en la obra de los de Adronus, como dijiste.».
- Lo mismo el 31-V con Mantia y la obra de los de Mearus. Además, esa misma tarde Mantia le riñe («Mearus tendrá su casa. Aquí anteayer por la mañana faltaban manos.»): el coste está bien, pero con el «Has cumplido» dirigido a alguien de tu casa, el mensaje se contradice.

### Q3-7 · Menor · «la de casa de» uno mismo

Semilla 3, primavera (`elegir 1`, `dias 60`): «Has cumplido lo que le dijiste a Comea, la de casa de Clutamus.». Clutamus es la persona que llevo. Hablándole a la cabeza de esa casa, sería «Comea, la de tu casa» o, mejor, el parentesco.

### Q3-8 · Menor · Nombres repetidos que quedan (P978)

- **Semilla 3, 16-VII** (hay dos Comea, [10] y [83]): el alba dice bien «Velada: a casa de Comea, la hija de Pintamus, a verla.», pero el corte dice «(Se corta el tiempo: vas a casa de los de Comea.)», la llegada «Estás en casa de los de Comea» y la noche «Has ido a ver a Comea, la hija de Pintamus». Faltan el corte y la línea de «Estás en…».
- **Semilla 3, invierno:** «¿Te puedo dejar a Pintamus?» (hay dos Pintamus). **Semilla 7:** «Mañana te quedas con Aucalus» (hay dos Aucalus). Cuando quien habla es el padre o la madre se entiende, pero P978 no lo distingue.
- Lo demás va bien: «Arquius, el hijo de Caturo», «Camalus, el mayor», «Acca, la hija de Mearus».

### Q3-9 · Menor · En balde el día de asamblea

`visita.txt` (semilla 42, Comea), 21-VI: «En casa de los de Vecius no hay nadie. Vuelves a casa.» (bien) y por la noche «**Hoy has dejado sin hacer: reunirse.**». Esa velada se esperaba «reunirse en el castro» (la asamblea), así que ir de visita le hace faltar a la reunión. Por P1147 no se avisó al prometer, y aquí sale como faena dejada.

### Q3-10 · Menor · La visita rota

Semilla 42, 6-I, `hacer cuidar` ya en la casa de Condisa: las gracias («Gracias por venir a verme.») salen antes de irte, y por la noche no hay ninguna línea de que no fuiste, aunque la confianza baja. Propuesta: como en Q3-2, decidir antes de llegar; y una línea de noche («Le dijiste a Condisa que irías, y no has ido.»), como hay «Has ido a ver…».

### Q3-11 · Menor · `sabes` desordenado

«Lo que se cuenta de Ammia; te lo dijo Pintamus [1a tiempo_lluvia]» (semilla 11): lo que se dice del tiempo no habla de nadie, y sale el nombre de la persona 0. «Cómo va la obra de los de Deocena» tres veces (semilla 42) y «Cómo va la obra de los de Adronus» cuatro veces (semilla 11), todas iguales.

### Q3-12 · Menor · Frase de la muerte de una criatura

`visita.txt`, 20-VI: Reburra [89] dice «Reburra, la hija de Vecius, la pequeña de la madre, ha muerto.». Son dos aposiciones seguidas, y «la pequeña de la madre» no se entiende. Además lo dice otra Reburra, lo que confunde todavía más. @Iria, ¿«La pequeña de Albura ha muerto.»?

## Lo que funciona

- **El arco de la visita** (semilla 42, 5–6-I) es lo mejor de Una vida hasta ahora: «Mañana iré a verla» → alba con la pista → corte «vas a casa de los de Camalus» → «Condisa está en la cama.» → «Gracias por venir a verme.» → «Has ido a ver a Condisa, como dijiste.». Se entiende todo sin leer nada.
- **P971:** la velada habla en tercera persona («Mañana iré a echarles una mano / ¿Cuánto les falta? / Bien les va»), y con alguien de la casa de la obra, en segunda («Mañana os echo una mano»).
- **Q2-3:** a tu propia cabeza le preguntas «¿Y nosotros? ¿Llegaremos a la siega?».
- **P975:** el «(dejarás…)» ya solo sale en la lista de respuestas.
- **La obra de otra casa en balde** se explica bien: «En la obra de los de Mearus no hay en qué ayudar: hoy no se trabaja en ella. Vuelves a lo tuyo.».
- **La petición de comida**, una vez en dos semanas, con respuestas.
- **Guardar y cargar** con una visita prometida: idéntico a jugarlo de corrido.

## Tres impresiones como jugadora

1. **Por fin prometer sirve para algo.** Ir a casa de otro, ver quién hay y que te den las gracias es la primera vez que salgo de mi casa por una decisión mía, y se nota. Cuando entra la visita, la velada deja de ser «descansar en casa, sin novedad».
2. **Cuando falla, falla en silencio, y eso duele más que antes.** Si el alba me dice «vas a casa de los de Vecius» y luego no voy, sin explicación (Q3-1), dejo de fiarme del alba. Y que la tecla de la pista no haga lo que dice (Q3-2) me hizo pensar que era yo la que lo hacía mal.
3. **Quien dice que no, o quien está en casa, sigue aburriéndose.** Con Reburra y su bebé o con Camalus en la siega, la mitad de los días pasan sin nada. Las visitas solo llenan el día de quien sale. Para M2b, lo que más cambiaría su vida es que vengan a verla a ella.
