# QA de M2b de Una vida: lo que se habla de las otras casas (ADR 0070, `conversacion.md` §13.5 y §12.20)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 20-12-2026 · **Versión:** `main` en 972502e · Solo en la nube; compilado en `build/uxia2` (debug) y `build/uxia2-rel` (release).

**Fuera de esta QA, porque ya está en arreglo:** la QA 4 de las visitas, el rango de CB4 (60–95 %), las respuestas de 10h, `herencia_castro` y P1163.

## Qué he jugado

- El guion `sim/tests/guiones/pleito.txt` (semilla 9, Adronus), de corrido y con `--pruebas`. También lo he cortado justo antes de `responder 2 1` (22-VI-300, con la charla abierta), con guardar, salir y `--cargar`, y después he respondido y mirado `sabes`.
- Seis vidas de 2 años en `--modo vida`, como juega el texto (con vecinos y conflictos), con `seguir` y `dormir` y respuestas 1-2-3 en rueda, y `sabes` al final:
  - semilla 3, `elegir 1` (Clutamus);
  - semilla 7, `elegir 2`;
  - semilla 9, `elegir 3` (Adronus);
  - semilla 11, `elegir 3`;
  - semilla 13, `elegir 2`;
  - semilla 42, `elegir 1` (Alluquius).

  Cuatro de ellas las he repetido con `--pruebas`: dan la misma huella.
- En total, 135 líneas de las plantillas de M2b (10a–10d, 10h, 7a, 7h–7j, 2g). Las he cotejado con la noche, con `sabes` y con el reparto de casas del primer día.

## Criterios (release)

| Criterio | `--charla --comprobar` (20 × 2) | `--charla --m2b-largo --comprobar` (20 × 6) |
|---|---|---|
| CB1 | 0 sin salir: cumple | 3 sin salir (10f, 10i, `herencia_castro`): no cumple, ya sabido (P1240) |
| CB2 | 0: cumple | 0: cumple |
| CB3 | 0 en todos: cumple | 0 en todos: cumple |
| CB4 | 92 % de 126 (40–80): no cumple, ya en arreglo | 88 % de 386: no cumple, ya en arreglo |
| CB5 | 7,0 % (2–8): cumple | 7,5 %: cumple |
| CB6 | una de las dos casas 13 · con lado 30 · sin lado 41 | 35 · 94 · 132 |
| CH2 | 2,96 temas por semana; p90 35,2 %, peor 40,0 %: cumple | 2,89; p90 41,8 %, peor 47,8 %: cumple |
| CH4 | 1,905: cumple | 1,879: cumple |
| CH12 | media 2,01; verano 2,61, invierno 2,39: cumple | 2,10; verano 2,71, invierno 2,39: cumple |

**Otros fallos de las tandas:**
- En la tanda corta, CT12 no cumple: `herido_pariente` no llega a ser verdadera ninguna vez. En la larga sí sale.
- En la larga, VV2 no cumple: 2 visitas «sin hecho vigente». Puede ser de lo que arregla la otra Antía; hay que mirarlo cuando entre.
- CB4b (P1238) todavía no se imprime.

**Las pruebas de ctest** `texto_pleito` y `texto_vida` pasan en debug.

## Lo que funciona

- **La noche cumple P1151.** De las otras casas ya no cuenta ni las quejas ni los arreglos. Sí cuenta lo público (las peleas), lo de tu casa, las partidas y las heridas. No he visto nada que desaparezca de la noche y que tampoco llegue charlando, salvo lo que mide CB4.
- **Sin huecos `{…}` ni `{lo|la}`** en 6 vidas. Tampoco he encontrado a nadie de M2b que hable de su propia casa en tercera persona: lo he comprobado con el reparto de casas.
- **Las partes se nombran bien.** La parte dice «los nuestros» («Hubo empujones y golpes entre los nuestros y los de Vecius»), y quien habla contigo dice «los de tu casa» en la queja a la cara (P1153).
- **2g llega a tiempo.** La herida de Deocena sale en la noche del 21-VI, y Mantia lo cuenta el 22-VI.
- **Guardar y cargar en mitad del pleito, con la charla sin responder:** la charla sigue abierta tras cargar, la respuesta da lo mismo y `sabes` guarda el lado igual.

## Hallazgos

No hay ninguno crítico: nada se cuelga ni se rompe la partida.

### M1 · Medio · El pleito de tu propia casa te lo vuelven a contar como noticia, varias veces y por gente de tu casa (Antía, Roi)

**Cómo reproducirlo:** `galsim_texto --modo vida --seed 3 --guion docs/qa/qa-m2b/s3-pleito-de-tu-casa.txt` (Clutamus).

**Lo que sale:**
- **Noche del 24-VI-300:** «Lo de tu casa y la casa de Triteus acabó a golpes…» y «La casa de Triteus no deja pasar lo que le dijeron los de tu casa.»
- **Ese mismo día, dos personas de tu casa:**
  - Caturo: «Los de Triteus no quieren dejar pasar lo de los nuestros.»
  - Comea: «Los nuestros y los de Triteus llegaron a las manos. Mala cosa.»
- **Noche del 30-VI:** «Tu casa dio una oveja a la casa de Triteus, y quedaron en paz.»
- **Y después, dos veces más el mismo arreglo:**
  - 1-VII, Toutonus: «Los de Triteus y los tuyos lo han arreglado. Mejor así.»
  - 8-VII, Aucalus: «Lo de los de Triteus y los tuyos ya está hablado y arreglado.»
- **En la semilla 9** (`pleito.txt`), lo mismo: la noche del 23-VI cuenta el arreglo con Burnus, y el 25-VI Arquius: «Lo de los tuyos y los de Burnus ya está hablado y arreglado.»

**Lo que esperaba:**
- P1151: de tu casa, la noticia la da la noche (QC7). La charla trae la opinión, como 3c con las muertes, y nunca la noticia.
- Que el tema 10 corte cuando tu casa es una de las dos partes (P1153) tiene sentido para lo que no sabías. Para un hecho de tu casa, en cambio, es repetir el parte.
- Lo que propongo: con tu casa como parte, solo los textos de opinión (10d n.º 4 y 5, por ejemplo), o nada; y nunca de boca de alguien de tu casa.

### M2 · Medio · Las respuestas del tema 10 no casan si quien habla es parte, si la parte es tu casa o si el pleito es con los de fuera (Roi, frases de Iria)

Las tres respuestas son siempre las mismas: «¿Y vosotros de parte de quién estáis?», «Que lo arreglen entre parientes» y «No me meto». Fallan en estos casos:

- **Le preguntas el lado a una de las partes.**
  - Semilla 9, `pleito.txt`, 24-VI-300: Veroblius dice «Hubo empujones y golpes entre los nuestros y los de Vecius», y la respuesta 1 le pregunta de parte de quién está.
  - Semilla 7: Clutosus contesta «¿Tú qué crees? Con los nuestros.» Se sostiene como réplica, pero la pregunta sobra.
- **La parte es tu casa (M1).**
  - «Que lo arreglen entre parientes» o «No me meto», sobre un pleito de tu propia casa.
  - La réplica de un tercero es «Con ninguno. Que lo arreglen ellos.», y «ellos» incluye a tu casa (semilla 3, Aucalus, 8-VII-300).
- **10a–10c `con_fuera`, una casa nuestra con otro castro.** Es el mismo problema que P1239 arregla para 10h, pero 10a–10c no entran en ese arreglo.
  - Semilla 9 (la vida de 2 años, con respuestas en rueda), 15-VI-300: Burnus dice «Con los del castro viejo hay malas caras… Y lo de los de Vecius nos toca a todos.», y a la respuesta 1 contesta «Con ninguno. Que lo arreglen ellos.» Se contradice en la misma charla.
  - En la misma partida, 29-XI-299: Mantia dice «Los del otro lado del río no se han quedado contentos», y contesta lo mismo.
- **Pleito ya cerrado (10b).** «Que lo arreglen entre parientes», cuando acaba de decirte que ya está arreglado.

**Lo que esperaba:** respuestas propias para 10b/10c (cerrado), para «quien habla es parte» y para `con_fuera`, como P1239 hace con 10h. Y que la respuesta 1 no se ofrezca a quien ya es parte.

### M3 · Medio · El mismo hecho, con la misma frase, en boca de dos personas (Antía)

El número de texto parece salir del hecho y no de quien habla. En 6 vidas de 2 años hay 6 casos:

| Semilla | Fechas | Quién | Frase |
|---|---|---|---|
| 7 | 3-VII y 5-VII-300 | Corollea y Apana | «En la fiesta del verano, Boutius dijo cosas que no se dicen.» (7j, texto 1 las dos) |
| 7 | 26-XII-299 y 2-I-298 | Apana y Aucalus [54] | «Los de Boutius y los de Aucalus [88] han hecho las paces.» (10b, texto 6 las dos) |
| 9 | 8-VI y 15-VI-300 | Camalus y Burnus | «Con los del castro viejo hay malas caras por el ganado que se les metió en el sembrado. Y lo de los de Vecius nos toca a todos.» (10a, texto 10) |
| 42 | 8-VI y 16-VI-299 | Andergus y Reburrus | «Lo de los del castro viejo con los de Veroblius ya está arreglado.» |
| 11 | 21-VI y 28-VI-299 | Tridia y Pintamus | «¿Te has enterado de lo de los de abajo? Dicen que los del castro viejo les han robado ganado.» (10h, texto 3) |
| 3 | 15-VII y 22-VII-300 | Comea y Acca | «Si los del castro viejo se atreven con los del paso…» |

**Para reproducirlo:**
- `docs/qa/qa-m2b/s7-misma-frase.txt` (`--seed 7`);
- `docs/qa/qa-m2b/s11-te-has-enterado-dos-veces.txt` (`--seed 11`);
- `pleito.txt` (semilla 9).

**Lo que esperaba:**
- P1152: la segunda vez pesa por `mult_ya_sabido`, va sin `primera_vez` y con otro texto. La de la semilla 11 repite justo un texto «¿Te has enterado…?», que debería ser de primera vez.
- CT9 solo mira la misma persona en 10 días. Propongo un CT9b, la misma frase del mismo hecho dicha por otra persona en 14 días, con 0 como objetivo.

### M4 · Medio · Ids entre comillas: «los de Camalus [14]» (Antía; frases, Iria)

En 6 vidas hay 28 líneas dichas en voz alta con un número dentro. Todas salen de `{los_de}` y `{persona}` de M2b:
- «Los del castro viejo les piden cuentas a los de Camalus [14] por la linde del collado.» (semilla 3)
- «Hemos ido a la casa de Camalus [88]: lo que nos dijo Camalus [88] en la fiesta de la matanza no se queda así.» (semilla 9)
- «Lo de los de Camalus [72] y los de Deocena [66] se queda así, sin arreglar.» (semilla 42, `docs/qa/qa-m2b/s42-sabes-con-fuera.txt`)

**Lo que esperaba:** M2 ya distingue a los homónimos de palabra («Camalus, el mayor», «la hija de Mearus»). Si nadie del castro dice números, las charlas tampoco.

### M5 · Medio · `sabes` no dice de qué pleito habla (Antía, Roi)

Ejemplos:
- `pleito.txt`, tras responder: «Que dos casas andan a malas; te lo dijo Camalus» y «Los de Camalus no están con ninguna de las dos casas». ¿Qué dos casas?
- Semilla 7: «Los de Aucalus no están con ninguna de las dos casas», dos veces, sin forma de distinguirlas.
- Semilla 42: el lado de un pleito `con_fuera` (Veroblius con los del castro viejo) también dice «las dos casas».
- Cuando el hecho caduca, el lado se queda solo en la lista, sin el pleito al que se refiere.

**Lo que esperaba:** «Los de Camalus no están ni con los de Vecius ni con los de Veroblius», y que el hecho nombre a las dos casas. Es lo que leerá la 831 (P1156); tal como está, el jugador no puede usarlo.

### M6 · Medio · La línea de `--pruebas` no trae el suceso de origen (Antía; P1241)

**Lo que sale:**
- Para el tema 10: `[pruebas: tema 10, plantilla 10b pleito_arreglado, texto 2, se dice]`, sin el conflicto, sin el día y sin las casas.
- Para 7h, 2g y el resto: «de X, casa de Y», pero sin el suceso ni el día.

**Por qué importa:** P1241 la pedía antes de esta QA. Sin ella no he podido confirmar que los casos de M3 sean el mismo conflicto (por la fecha, el texto y las casas, casi seguro que sí), ni medir CB4b a mano.

### Bajos

- **B1 · La misma queja de la misma persona a los 8 días** (justo fuera de la ventana de CH3, que es de 7):
  - semilla 9, Veroblius el 19-IV y el 27-IV-300 (7h, «el ganado de los de Vecius»);
  - semilla 7, Dovaecia el 14-VIII y el 22-VIII, y Albura el 24-VIII y el 31-VIII-299.

  En una aldea se refunfuña; pero sin réplica nueva, cansa. Propongo que el mismo hecho y la misma persona tengan la vigencia entera.
- **B2 · «El sembrado del monte del castro»** (7h, `{sitio}`, semilla 9, 19-IV). Si es un campo abierto en el monte, «el sembrado del monte» o «el campo del monte» se entiende mejor (Iria).
- **B3 · Segunda voz delante de una pregunta:** «Se dice por el castro que… ¿Te has enterado de lo de los del paso? Dicen que…» (semilla 13, dos veces, 10h). El prefijo no debería ir delante de un texto `primera_vez` con pregunta.
- **B4 · «Castro viejo»:**
  - La noche dice «Alto do Castro» y las charlas, «los del castro viejo».
  - «Si los del castro viejo se atreven con los de más allá del castro viejo…» (semilla 42) se entiende mal. Para Iria: quizá otro nombre para «los de más allá del castro viejo».
- **B5 · «Acabó a golpes» en la noche** (semilla 9, 21-VI), y luego el pleito sigue abierto: 10a el 22-VI y 10c el 27-VI. «Llegaron a las manos» no daría a entender que se cerró.
- **B6 · 10b sin nombres:** «Se han sentado a hablar y lo han arreglado.» Si no sabías nada del pleito, no te dice quiénes.
- **B7 · Fuera de M2b, de M2:** Vereus [34] dice «Talavia, la de casa de Vereus, está mal: tos y fiebre». Es su propia casa en tercera persona, y además falta un «la» («la de la casa de…»). Semilla 9, `elegir 3`, 30-X-300.

## Guiones

En `docs/qa/qa-m2b/` (cada uno lleva su semilla en la primera línea; se juegan con `galsim_texto --modo vida --seed N --guion …`, y con `--pruebas` se ve la plantilla):

| Guion | Hallazgos |
|---|---|
| `s3-pleito-de-tu-casa.txt` | M1 y M2 |
| `s7-misma-frase.txt` | M3 y M4 |
| `s42-sabes-con-fuera.txt` | M4 y M5; dos años, con `sabes` al final |
| `s11-te-has-enterado-dos-veces.txt` | M3 |

## Nota para el tablón

```
### 2026-12-20 · QA · Uxía (M2b de Una vida) → @Antía, @Roi, @Iria
- **Hecho:** pleito.txt (también cortado con guardar y cargar), 6 vidas de 2 años con vecinos y conflictos y los criterios en release. Informe en docs/qa/qa-m2b.md y guiones en docs/qa/qa-m2b/.
- **Lo bueno:** cero críticos. La noche cumple P1151, no hay huecos {…}, nadie habla de su casa en tercera persona en M2b, 2g llega al día siguiente y guardar y cargar en mitad del pleito da lo mismo. CB2, CB3, CB5, CH2, CH4 y CH12 cumplen (CH12 2,01; verano 2,61).
- **Lo malo:** M1, el pleito de tu propia casa te lo cuentan otra vez como noticia, hasta 4 veces y también los tuyos (semilla 3). M3, la misma frase del mismo hecho en boca de dos personas (6 casos). M4, ids entre comillas («los de Camalus [14]», 28 líneas).
- **Críticas o peticiones:** @Antía M1, M3, M4, M5 (`sabes` no dice de qué pleito: «las dos casas») y M6 (la línea de --pruebas sin el suceso de origen; P1241 la pedía antes de esta QA). @Roi M2: las respuestas del tema 10 no casan si quien habla es parte, si la parte es tu casa, con `con_fuera` ni tras un arreglo; es lo mismo que P1239 con 10h. @Iria B2 («sembrado del monte del castro»), B4 («los de más allá del castro viejo») y B5 («acabó a golpes»).
- **Ideas:** CT9b, la misma frase del mismo hecho por otra persona en 14 días = 0. Contar las quejas de tu casa en CB2.
```
