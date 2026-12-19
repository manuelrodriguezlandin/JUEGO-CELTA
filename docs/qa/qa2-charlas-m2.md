# QA 2 de las charlas con tema de Una vida (M2; ADR 0070, `conversacion.md` §12.9–§12.12)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 19-12-2026 · **Versión:** `main` en 52f5306 (con P969).

## Qué he jugado

- `galsim_texto --modo vida`, las mismas semillas y personas que en la QA 1: **7** (Camalus, `elegir 1`), **11** (Medama, `elegir 2`), **42** (Reburra, con un bebé, `elegir 3`) y **3** (Clutamus, `elegir 1`).
- En cada una, **dos semanas de verano** (`dias 105` y 14 días, del 4 al 17-VII-300) y **dos de invierno** (`dias 290` y 14 días, del 5 al 18-I-299), solo `seguir` y `dormir`.
- Dos tandas: **respondiendo siempre 1** (decir «sí» a las ofertas y peticiones, para ver el aviso, la línea del alba, el cumplir y el reproche) y **respondiendo siempre 2** (la de la QA 1).
- **Guardar y cargar:** en las 4 semillas, `guardar` tras 7 días de invierno, `--cargar` y 7 días más, frente a los 14 de corrido. Y los dos casos de la QA 1: semilla 7 guardando la mañana del compromiso de cuidar a Vecius (Q1) y semilla 42 tras `dias 102` + 1 (Q2).
- Pruebas sueltas: `sabes` antes y después de prometer, `hacer` con una charla esperando respuesta (Q15), `--pruebas`.

## Días sin nada que decidir (P929, CH12)

Mi definición, la de la QA 1, ampliada a lo que §12.9 añadió: cuenta un día con algo que decidir si trae una charla con respuestas (corte, «al pasar…» o la velada), una petición de ayuda, «¿cómo estás?», la línea del alba de un compromiso («Hoy te toca…»), un corte del cuerpo, la casa, el temporal o la asamblea. No cuentan la compañía, las gracias, el fin de tarea ni las noticias de la noche.

| Semilla y persona | Verano, sí a todo | Invierno, sí a todo | Verano, siempre 2 | Invierno, siempre 2 |
|---|---|---|---|---|
| 7 · Camalus | 7 | 6 | 9 | 6 |
| 11 · Medama | 5 | 7 | 6 | 8 |
| 42 · Reburra (bebé) | 9 | 10 | 9 | 10 |
| 3 · Clutamus | 2 | 5 | 2 | 6 |
| **Por semana** | **2,9** | **3,5** | **3,25** | **3,75** |

- **Frente a la QA 1** (2,9 y 3,6, respondiendo 2): **no ha mejorado** con estas cuatro personas. Frente a CH12 (2,09; verano 2,68, invierno 2,56), mis cifras salen entre 0,2 y 1,2 por encima.
- **Por qué no cuadran:** 1) CH12 cuenta como «algo que decidir» la petición de comida (`approach_code::kFood`, «Nos queda poca comida. ¿Podéis darnos algo?»), que no tiene respuesta posible (Q2-4); contándola como CH12, mis cifras bajan a **2,75 en verano y 3,1 en invierno**: el verano coincide con CH12 y el invierno no. 2) Reburra pesa: con un bebé y en casa, 5 días vacíos por semana en invierno, igual que en la QA 1. CH12 mezcla personas al azar; estas cuatro tienen una madre de lactante.
- **La velada del día vacío (P949, P958) casi no sale:** **2 veces en 51 días vacíos (4 %)** respondiendo 1, y 2 en 56 respondiendo 2; Antía mide el 20 %. Según §12.11, el 20 % lo llena la obra; en estas cuatro quincenas solo una velada habló de obra (semilla 11, «Los de Adronus ya han terminado el barro de las paredes»).
- Lo que más se decide hoy: pedir que cuides a un niño (9a), que con «sí» trae el aviso, la línea del alba, el «Has cumplido» y a veces el reproche: un buen arco de tres días. El tiempo sigue siendo el tema más frecuente con respuesta.

## Hallazgos

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| Q2-1 | Media | La mañana del compromiso, `sabes` dice «Lo que has prometido: (nada)» | @Antía |
| Q2-2 | Media | La velada la cuenta alguien de tu casa sobre otra, y las respuestas le hablan a él como si fuera de esa otra casa («Mañana os echo una mano»); además «Iré a verla» no promete nada | @Roi, @Antía, @Iria |
| Q2-3 | Media | «¿Y la vuestra cómo viene?» a la cabeza de tu propia casa | @Antía, @Iria |
| Q2-4 | Media | La petición de comida sin respuesta, 7 veces en 14 días de la misma persona, y CH12 la cuenta como algo que decidir | @Roi, @Antía |
| Q2-5 | Media | «Has cumplido lo que le dijiste a Toutonus» sin haber ido a ninguna parte (o te cuentan lo de tu casa: hay dos Comeas) | @Antía |
| Q2-6 | Media | CH12 jugado sigue por encima: 2,9 y 3,5; la velada sale en el 4 % de los días vacíos | @Roi |
| Q2-7 | Baja | Punto doble tras las comillas en la compañía: «Bien hiciste en venir.». (Q11 sigue) | @Antía |
| Q2-8 | Baja | El aviso va dentro de lo que dices: «Sí, cuenta conmigo (dejarás la molienda)» | @Antía |
| Q2-9 | Baja | «Hoy te toca el acarreo: lo dejas si vas con Arquius» parece que hay que ir; en realidad vas solo, y para quedarte hay que hacer `hacer acarrear` | @Roi |
| Q2-10 | Baja | Nombres repetidos sin número en las charlas (dos Comea, dos Adronus, dos Pintamus): no se sabe de quién hablan | @Antía, @Roi |
| Q2-11 | Baja | Lo que cuenta la velada no queda en `sabes`; y «Iré a verla» se apunta como «ir a verlos» | @Antía |
| Q2-12 | Baja | «Por ahí andan diciendo que… Condisa tose y tiembla, y eso que está junto al fuego»: de oídas, pero con un detalle de quien lo vio | @Iria |

No he encontrado ningún fallo crítico ni alto.

### Q2-1 · Media · `sabes` olvida el compromiso el día que toca

- **Reproducir:** `--modo vida --seed 7`, `elegir 1`, `dias 105`, `seguir`, `dormir`; el 5-VII por la mañana Arquius pide «¿le echas un ojo a Vecius?»: `responder 1 1`. Esa noche `sabes` da «quedarte con su niño, con Arquius, mañana por la tarde» (bien). `dormir`: la mañana del 6-VII dice «Hoy te toca el acarreo: lo dejas si vas con Arquius», y `sabes` da **«Lo que has prometido: (nada)»**. Por la noche sale «Has cumplido lo que le dijiste a Arquius».
- **Propuesta:** que `show_known` liste también los compromisos de hoy cuya franja no ha acabado («hoy por la tarde»).

### Q2-2 · Media · La velada le responde a quien no es

- **Semilla 11, 4-VII (velada):** Mantia, de la casa de Medama, cuenta: «Hoy me han contado que… Los de Adronus ya han terminado el barro de las paredes.» Respuestas: «1 Mañana os echo una mano. 2 ¿Cuánto os falta? 3 Bien va.». Mantia es de tu casa: «os» y «¿cuánto os falta?» se dicen a los de Adronus. Con «1» no se crea compromiso (no hay «Has cumplido» al día siguiente ni aviso «dejarás»), así que el jugador promete en palabras y no pasa nada.
- **Semilla 42, 5-I (velada):** Veroblius cuenta que Condisa tose; «Iré a verla» → `sabes`: «(nada)» prometido. En la semilla 3 la misma respuesta, dicha a alguien de fuera, sí crea compromiso («ir a verlos, con Toutonus»).
- **Propuesta (@Roi decide, @Iria las palabras):** en la velada, respuestas para alguien de tu casa sobre un tercero: «Mañana les echo una mano» / «¿Cuánto les falta?» / «Bien les va», y que la oferta cree el compromiso con **la otra casa** (no con quien habla), con su aviso «(dejarás…)». Si no se quiere compromiso en la velada, que la respuesta 1 no lo prometa («Habrá que echarles una mano»).

### Q2-3 · Media · «¿Y la vuestra cómo viene?» a tu propia casa

- **Reproducir:** semilla 11 (Medama), 6-VII velada: Pintamus, cabeza de su casa, dice «Mal año para segar.» → «1 ¿Y la vuestra cómo viene?» → «No nos podemos quejar.». Lo mismo el 6-I y el 13-I («Antes de la siega nos vamos a ver apurados», «No llegamos a la siega»). Es la cosecha de su propia casa.
- **Propuesta:** con quien es de tu casa, una variante de la respuesta 1 («¿Y la nuestra cómo viene?» o «¿Llegaremos?») o quitarla. Es el mismo caso que P951, pero en el tema 1 (el tiempo).

### Q2-4 · Media · «Nos queda poca comida», siete veces

- **Reproducir:** semilla 11 (Medama), `dias 290`: Camalus [76] se acerca el 5, 6, 9, 10, 11, 16 y 19-I con la misma frase, «Nos queda poca comida. ¿Podéis darnos algo?» (dar comida de casa a casa llegará con el comercio). No se puede responder.
- **Dos problemas:** cansa (siete veces la misma línea en dos semanas, sin nada que hacer) y **CH12 la cuenta como algo que decidir** (`talk_criteria.cpp`: cuenta todo `life.today()` salvo `kChat`, también `kFood`). Así CH12 sale más bajo de lo que se juega.
- **Propuesta:** @Roi, la petición de comida como mucho una vez por casa cada 7 días (o solo si cambia su estado) mientras no haya comercio. @Antía, en CH12 que `kFood` no cuente mientras no tenga respuesta.

### Q2-5 · Media · Cumplir sin hacer nada, o te cuentan lo de tu casa

- **Reproducir:** `--modo vida --seed 3`, `elegir 1`, `dias 105`, respondiendo 1. El 15-VII Toutonus [30] (de otra casa) dice «Comea ya no da más de sí.»; `responder 1 1` («Iré a verla») → `sabes`: «ir a verlos, con Toutonus, mañana por la noche». El 16-VII Clutamus siega, pastorea y pasa la velada en casa (reunirse); por la noche, «**Has cumplido lo que le dijiste a Toutonus.**». No ha ido a ninguna parte.
- **Mi lectura:** en su casa vive Comea [10] (muele en su casa y le riñe por las tareas de casa), y hay otra Comea [83]. Si el hecho es de Comea [10], es la Q4 de la QA 1 por otro camino (alguien de fuera te cuenta lo de tu casa, y «verla» se cumple solo con dormir en casa). Si es de Comea [83], el compromiso se da por cumplido sin ir. @Antía, mira cuál de las dos es con `--pruebas` (no enseña el sujeto del hecho; estaría bien que lo hiciera).

### Q2-6 · Media · CH12 jugado y la velada

Ver la tabla. Para @Roi:
- El verano jugado coincide con CH12 si se cuenta como él (2,75 frente a 2,68); el invierno, no (3,1 frente a 2,56), y la persona en casa con un bebé sigue en 5 días vacíos por semana, igual que en la QA 1.
- La velada sale en el 4 % de los días vacíos de estas cuatro personas. Como dice §12.11, la obra de otra casa no tiene materia hasta la roga, y es lo que llena la velada en las cifras de Antía. No pido nada nuevo antes de M2b; solo que la cifra de CH12 que se dé por buena tenga en cuenta Q2-4.
- Para Reburra (en casa todo el día con el bebé), lo que más cambiaría su invierno son las visitas: que alguien de otra casa que pasa por la suya (agua, leña) pueda traer una charla con tema. Lo dejo como idea, no como fallo.

### Q2-7 · Baja · Punto doble (Q11, sigue)

En las líneas de compañía que citan una frase: «Bien hiciste en venir.».», «Lo del otro día te lo agradezco.».», «Llevo todo el día con una canción en la cabeza.».», «¿Qué, cómo va el día?».», «Qué bien se está aquí un rato.».». Sale en 7 de las 8 quincenas. Lo de «; Al pasar» y «. ayer» sí está arreglado.

### Q2-8 · Baja · El aviso, dentro de la frase

«Le dices: «Sí, cuenta conmigo (dejarás la molienda)»». El aviso es para el jugador, no lo dice la persona. Propuesta: en la lista de respuestas, sí; en «Le dices», sin el paréntesis.

### Q2-9 · Baja · «Lo dejas si vas»

La mañana del compromiso: «Hoy te toca el acarreo: lo dejas si vas con Arquius.» (o «Hoy en casa cuentan contigo para la caza: si vas con Arquius, faltarás.»). Pero no hay que ir: la tarde ya está puesta como «cuidar en casa (dejas acarrear)». Para quedarte hay que escribir `hacer acarrear`, y la línea no lo dice. Propuesta: «Hoy te toca el acarreo, pero le dijiste a Arquius que irías («hacer acarrear» para quedarte).»

### Q2-10 · Baja · Nombres repetidos

En la semilla 3 hay dos Comea (10 y 83), dos Adronus (12 y 118) y dos Pintamus (78 y 126). Las charlas dicen «Comea ya no da más de sí», «Que Comea ha mejorado en su oficio; te lo dijo Comea». En la cabecera de cada persona va el número, pero en lo que se dice no. Propuesta: si hay dos vivos con el mismo nombre en el castro, añadir la casa («Comea, la de Toutonus») o el número.

### Q2-11 · Baja · `sabes` tras la velada

- Semilla 42, 5-I: tras la velada de Veroblius sobre Condisa, `sabes` esa misma noche no la lista (sí otras cuatro cosas).
- Semilla 3: «Iré a verla» se apunta como «ir a verlos».

### Q2-12 · Baja · «De oídas» con detalle de testigo

«Por ahí andan diciendo que… Condisa tose y tiembla, y eso que está junto al fuego.» La entrada de oídas va pegada a un texto que suena a quien lo ha visto («y eso que está junto al fuego»). @Iria: ¿solo los textos `se_dice` sin detalle de presencia tras las entradas de oídas?

## Lo que está arreglado (de la QA 1)

- **Q1 y Q2 (guardar y cargar):** cargan los dos casos. Semilla 7 guardando la mañana del compromiso de cuidar a Vecius: misma huella cargando que de corrido (f1e175dc88824650), y la línea del alba y «Has cumplido» salen tras cargar. Semilla 42 tras `dias 102` + 1: misma huella (9afca1ffb5c02c70). Las 4 semillas cortadas a mitad del invierno, misma huella que de corrido (7: 7a130fca8c4de089, 11: e053a330d09c2fa0, 42: 31eb1d6f53e914bf, 3: f712ddf0889f1fca). Ningún «No puedo preparar el día».
- **Q3:** ninguna `{…}` sin rellenar en 224 días jugados.
- **Q4:** nadie le cuenta a mi persona lo suyo con su nombre (salvo la duda de Q2-5).
- **Q6:** «quedarte con su niño, con Arquius, mañana por la tarde».
- **Q7:** `sabes` en palabras: «Que a Arquius le han pegado el catarro; te lo dijo Anderca, de oídas».
- **Q8:** semilla 11: un solo reproche de Mantia por la racha de molienda («Bien está ayudar a Albura, pero la molienda era nuestra»), aunque la dejó el 6, 8 y 9-VII. «Ayer por la tarde» y «el otro día por la tarde» bien contados en los 8 reproches que he visto (de 1 a 6 días).
- **Q9:** el aviso «(dejarás …)» sale en todas las respuestas que prometen, y la línea del alba lo corrige cuando la tarea cambia (semilla 7: «(dejarás la siega)» el 5-VII, «Hoy te toca el acarreo» el 6-VII; semilla 3, igual con la labranza y la caza). El reproche nombra la tarea corregida.
- **Q10:** «Has cumplido lo que le dijiste a Deocena.» y gracias días después («Me hiciste un favor.», «Bien hiciste en venir.»).
- **Q12:** las faenas con nombre: «la molienda», «el acarreo», «la siega», «cómo muele y cocina Corollea», «hila y teje cada vez mejor».
- **Q15:** con `hacer acarrear`, la charla de la mañana sigue a la vista y se puede contestar.
- **P969:** nunca más de un reproche por semana (semilla 7: el 7 y el 14-VII).

## Impresiones de jugadora

Ahora decir «sí» a una vecina tiene peso: te avisan de lo que dejas, al alba te recuerdan que en casa cuentan contigo, por la noche te dicen que cumpliste y a los dos días alguien de tu casa te lo echa en cara con nombre y tarea. Ese arco de tres días es lo mejor de M2. Las reprimendas se entienden y no se repiten. Lo que flojea es la velada: cuando sale, a veces no sabes a quién respondes. Y los días tranquilos siguen siendo muchos para quien se queda en casa. Las partidas guardadas, por fin, aguantan.
