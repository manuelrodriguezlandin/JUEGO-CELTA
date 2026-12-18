# QA 1 de las charlas con tema de Una vida (M2; ADR 0070, `conversacion.md` §12.7–§12.8)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 18-12-2026 · **Versión:** `main` en 05fa06b.

## Qué he jugado

- `galsim_texto --modo vida`, semillas **7** (Camalus [22], tarjeta 1), **11** (Medama, tarjeta 2), **42** (Reburra [89], tarjeta 3) y **3** (Clutamus, tarjeta 1).
- En cada una, **dos semanas de verano** (`dias 105` y luego 14 días, del 4 al 17-VII-300) y **dos de invierno** (`dias 290` y 14 días, del 5 al 18-I-299). Solo `seguir` hasta la noche y `dormir`: en Una vida, `seguir hasta aviso` es lo mismo que `seguir` (no cruza la noche).
- Tres tandas con las mismas semillas: respondiendo siempre **2**, respondiendo **1, 2, 3 por turno** y con `--pruebas` para ver el tema y la plantilla de cada charla. Además, pruebas sueltas de compromisos (cumplir y no cumplir), `sabes`, `guardar` y `--cargar`.
- **Cuenta un día «con algo que decidir»** si trae una charla con respuestas (corte o «al pasar… responder»), una petición de ayuda, «cómo estás», el cuerpo, un temporal, la casa o la asamblea. El fin de una tarea, la compañía («se queda un rato contigo») y las noticias de la noche no cuentan.

## Días sin nada que decidir (P929)

| Semilla y persona | Verano (14 días) | Invierno (14 días) |
|---|---|---|
| 7 · Camalus, 45 años, cabeza de casa | 8 | 7 |
| 11 · Medama, 35 años | 4 | 6 |
| 42 · Reburra, 20 años, con un recién nacido | 9 | 10 |
| 3 · Clutamus, 42 años | 2 | 6 |
| **Total** | **23 de 56 → 2,9 por semana** | **29 de 56 → 3,6 por semana** |

Respondiendo 1-2-3 por turno sale casi igual (verano 3,0, invierno 3,25). **Pasa de 2 por semana en 6 de las 8 quincenas**: según §12.8, toca revisarlo antes de M2b.

- Charlas con tema: **62 en 112 días (0,55 al día)**; Antía midió 0,66. Ningún día con dos cortes por charla, así que el segundo corte «inesperado» de P930 no ha salido ni una vez.
- Reparto: pedir que cuides a un niño (9a) **17 (27 %)**; el tiempo (1a, 1b, 1c, 1g, 1i) **23 (37 %)**; chisme de oficio (8a) 9; tarea dejada (7e) 6; enfermos y hambre (2) 6; nacimiento 1. Unos 5 temas distintos por quincena.
- Lo peor es **el invierno de quien se queda en casa** (Reburra, con un bebé: 5 días sin nada por semana, y las charlas que tiene son de su propia casa y sin corte) y **la siega de un cabeza de casa** (Camalus: 4 por semana; mucha compañía y pocas preguntas).

## Hallazgos

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| Q1 | **Crítica** | Tras aceptar cuidar a un niño (o cargar del montón), la partida no se puede preparar ni cargar | @Antía |
| Q2 | **Crítica** | Con muchas cosas sabidas, la partida tampoco carga: el día se vive a ciegas | @Antía |
| Q3 | **Alta** | `{nino}`, `{a_zona}` (y `{razon}`, `{fiesta}`, `{propuesta}`) salen sin rellenar | @Antía |
| Q4 | **Alta** | Te cuentan tus propias cosas: tu parto, tu catarro, el hambre de tu casa | @Antía |
| Q5 | **Alta** | Más de 2 días por semana sin nada que decidir (P929) | @Roi |
| Q6 | Media | El compromiso de cuidar a un niño se apunta como «llevar leña» | @Antía |
| Q7 | Media | `sabes` enseña los nombres internos (`chisme_habilidad`) | @Antía |
| Q8 | Media | «Ayer por la mañana» llega días tarde, y el mismo reproche se repite cinco veces | @Roi, @Antía |
| Q9 | Media | Prometer ayuda a otra casa te cuesta el reproche de la tuya, sin aviso; y se promete a la propia casa | @Roi |
| Q10 | Media | Cumplir un compromiso no se nota | @Roi |
| Q11 | Baja | Mayúsculas y puntos: «hace unos días. un niño», «dilo. ayer…», «…cabeza.».» | @Antía |
| Q12 | Baja | Tareas en infinitivo: «faltabas con segar y trillar», «sabe de curar» | @Antía, @Iria |
| Q13 | Baja | El mismo chisme, de la misma persona, a la semana | @Roi |
| Q14 | Baja | «Me dijiste que no» de quien no te pidió nada (que se viera) | @Roi |
| Q15 | Baja | Tras `hacer`, desaparece la charla de la mañana que esperaba respuesta | @Antía |

### Q1 · Crítica · Aceptar cuidar a un niño rompe la partida

- **Reproducir:** `--modo vida --seed 7`, `elegir 1`, `dias 105`, `seguir`, `dormir`. El 5-VII por la mañana, Arquius [92] pide «¿le echas un ojo a {nino}?». `responder 1 1`, `seguir`, `dormir` → **«No puedo preparar el día.»** El siguiente `seguir` repite la tarde del 5-VII y el 6-VII se vive sin verlo. Si guardas esa noche (`guardar p2.partida`), `--cargar p2.partida` dice «el archivo está dañado».
- **Por qué:** en `LifeSystem::load` (`sim/src/life.cpp`, hacia la línea 1023) se rechaza `pr.kind > promise_kind::kWood` (4), pero M2 añadió `kLoad` (5) y `kMind` (6). La vista del día se rehace guardando y cargando el mundo, así que también falla. Lo comprobé en una copia local: con `> kMind` carga y el día sale bien (no lo he subido).
- **Falta una prueba** de guardar → cargar con un compromiso de cada tipo (la de §12.3 no cubre los nuevos).

### Q2 · Crítica · Con muchas cosas sabidas, tampoco carga

- **Reproducir:** `--modo vida --seed 42`, `elegir 3`, `dias 102`, `guardar a.partida` (carga bien), `dias 1`, `guardar b.partida` → `--cargar b.partida` dice «dañado». En la partida, desde ese día todo `dormir` dice «No puedo preparar el día», y `seguir` repite el 21-III una y otra vez (hasta 7 veces en mi tanda).
- **Por qué:** en el mismo `load`, `count_ok` pide 51 bytes por hecho y 31 por cosa sabida, pero se guardan 47 y 27. En cuanto la lista de hechos pesa más que lo que queda detrás, se rechaza. Con 47 y 27, `b.partida` carga. Le pasó a 1 de mis 4 semillas, el 1-VII del primer año: en una partida larga le pasará a casi todas.

### Q3 · Alta · Huecos sin rellenar

- **Reproducir:** cualquier semilla; la 9a sale en el 27 % de las charlas. Ejemplos: «Mañana te quedas con {nino}, que yo tengo que salir.» (semilla 7, 7-VII, Clutosus), «¿Te quedas mañana con {nino}? Tengo que ir {a_zona}.» (semilla 7, 6-I-299, Reburrus).
- **Por qué:** `TextGame::talk_fill` (`talk_text.cpp`) no sustituye `{nino}`, `{a_zona}`, `{razon}`, `{fiesta}` ni `{propuesta}`, aunque están en `charla.json` (7, 7, 7, 7 y 19 textos). Propuesta: que el validador o una prueba busque cualquier `{` que quede tras rellenar todas las plantillas.

### Q4 · Alta · Te cuentan lo tuyo como si fuera de otra

- **Semilla 42, Reburra [89]** (invierno): el 9-I, Veroblius, de su casa, le dice «Reburra ha parido hace unos días. un niño, y los dos bien.» (es su hijo, Cilenus [159], nacido el 2-I), y ella puede contestar «Iré a verlos». El 15-I: «Reburra tose y tiembla, y eso que está junto al fuego.»
- **Semilla 7, Camalus [22]** (verano, 10-VII): Triteus le cuenta «He visto a los de Camalus rascando el fondo de los cestos», y es su casa. En `sabes`, de Camalus: «chisme_contagio (Camalus): se dice».
- **Propuesta:** si el hecho es de tu persona o de tu casa, o la variante «contigo» o no sale.

### Q5 · Alta · Días sin nada (P929)

Ver la tabla. Mi lectura para @Roi:
- **El tiempo no llena:** el 37 % de las charlas habla del tiempo; responder «Habrá que darse prisa» no decide nada. Si cuentan como «decidir», el número engaña.
- **La 9a es lo que más pregunta, y hoy está rota (Q3) y rompe la partida (Q1).** Arreglada, el número no cambia, pero cambia lo que se juega.
- **Antes de tocar `p_charla`:** las noticias de la propia casa (el parto, la fiebre de Condisa, «No llegamos a la siega») no cortan nunca y van al final de la velada. Una noticia de verdad en casa es lo que más pide respuesta. Propuesta: que lo inesperado de la propia casa también pueda cortar (una vez al día), en vez de subir la compañía.

### Q6 · Media · «Llevar leña» por cuidar a un niño

- `responder 1 1` a «¿le echas un ojo a…?» y luego `sabes`: «llevar leña, con Arquius, mañana por la tarde». Al día siguiente lo que hace es «cuidar en casa (dejas acarrear)». En `talk_text.cpp`, `show_known` (línea 358) y el reproche de compromiso roto (`{compromiso}`, línea 209) solo conocen 4 tipos; `kLoad` y `kMind` caen en «leña».

### Q7 · Media · `sabes` con nombres internos

Sin `--pruebas`: «chisme_habilidad (Adronus): se dice, Mearus». Debería decir lo que sabes en palabras («Que Adronus hila mejor; te lo dijo Mearus, de oídas»). Además, de 8 cosas sabidas se van borrando las más viejas en pocos días (semilla 11).

### Q8 · Media · «Ayer» que no fue ayer, cinco veces

- **Reproducir:** `--seed 11 --pruebas`, `elegir 2`, `dias 105`, respondiendo 2 a todo. Medama deja de moler el 6, 7, 8 y 9-VII (por sus promesas de segar); el 10 y el 11 muele. El 11-VII Mantia le dice «Si no vas a venir, dilo. ayer por la mañana te estuvimos esperando», y el 14-VII y el 17-VII le vuelven a decir «ayer por la mañana… moler», cuando el día anterior sí molió.
- **Propuesta:** `{franja_pasada}` desde el día real del hecho («el otro día»), y un solo reproche de la casa por cada racha de tareas dejadas.

### Q9 · Media · Cumples con otra casa y te riñe la tuya

- Semilla 7: aceptas cuidar al niño de Arquius; al día siguiente «cuidar en casa (dejas acarrear)», y por la noche tu casa: «¿Dónde estabas ayer por la tarde? Con acarrear contábamos contigo.» Puede ser un buen dilema, pero el jugador no lo sabe al decir que sí: falta un «(dejarás acarrear)» en la respuesta 1.
- Semilla 11: «Mañana os ayudo a meterla» a Pintamus, que es la cabeza de su propia casa; luego Pintamus le reprocha «Nos dejaste solos con moler».

### Q10 · Media · Cumplir no se nota

Si no cumples, el reproche llega (semilla 11: prometes segar con Albura, haces `hacer moler en casa` y 6 días después Albura te dice «Si no puedes, se dice. Pero no digas que sí y luego no vengas.»). Si cumples, el compromiso desaparece de `sabes` sin una línea («Has ido a segar con Albura, como le dijiste») ni un gracias.

### Q11 · Baja · Mayúsculas y puntos

- «Reburra ha parido hace unos días. un niño, y los dos bien.» y «Si no vas a venir, dilo. ayer por la mañana…»: falta la mayúscula tras el punto.
- «Llevo todo el día con una canción en la cabeza.».», «Anoche soñé con el castro viejo. Qué cosas.».» (las charlas sin tema): punto doble.
- «Velada: …; Al pasar, Anderca [51] te dice:»: mayúscula tras el punto y coma.

### Q12 · Baja · Tareas en infinitivo

«Ayer por la mañana faltabas con segar y trillar», «te esperamos con moler y no viniste», «Con acarrear contábamos contigo», «sabe de curar cada vez mejor», «sabe de molienda y cocina». Mejor con el nombre de la faena («con la siega», «a la molienda», «sabe curar»). Que @Iria mire las palabras.

### Q13 · Baja · El mismo chisme a la semana

Semilla 7, invierno: Anderca le dice a Camalus «Arquius sabe de hilar y tejer cada vez mejor» (8-I) y «A Arquius le sale cada vez mejor. Ya sabe de hilar y tejer como los mayores» (15-I). Serán dos subidas de nivel, pero se lee como la misma frase. Propuesta: un chisme por persona y oficio cada 30 días.

### Q14 · Baja · «Me dijiste que no» sin petición

«Te pedí una cosa pequeña y me dijiste que no» (Andergus, semilla 11, 15-VII), «No pensé que me dirías que no» (Praenia, semilla 3, 12-VII), «Para una vez que te pido algo» (Vecius, semilla 42, 14-VII): ninguno pidió nada en lo jugado. No llevan marca de `--pruebas`, así que parecen líneas de M1 (P546), y la petición sería de los días pasados con `dias`, donde no se puede contestar. Si es así, lo pedido durante `dias` no debería contar como un «no».

### Q15 · Baja · `hacer` borra la charla de la mañana

Semilla 11, 6-VII: Adronus pide por la mañana que cuides a su niño; `hacer moler en casa` vuelve a enseñar la mañana sin la charla, y ya no se ve qué había que contestar.

## Lo que funciona

- **Guardar y cargar**, sin compromisos nuevos ni listas largas: misma huella cortando el día (semilla 3, d34e81546c7c03e2).
- **El corte:** nunca dos cortes de charla el mismo día; el tiempo solo cortó como primera charla del día. La obra no salió como tema en ninguna de las 8 quincenas, así que no he podido ver si corta.
- **El compromiso roto tiene memoria:** el reproche llega cuando vuelves a ver a esa persona, con sus tres respuestas (perdón, excusa, desplante).
- **Las frases del banco suenan bien** y son de su sitio: «Cuando la niebla no se levanta del valle por la mañana, ya no escampa en todo el día», «Noche clara y sin viento: mañana, escarcha», «Esta noche, las terneras y los corderos dentro», «Si sigue así, los regatos se saldrán».
- **La compañía** rellena el día sin pararlo y no cansa.
- **Las respuestas sirven para algo:** prometer cambia tu día siguiente, y negarte o no cumplir te lo recuerdan.

## Impresiones de jugadora

Una vida tiene ahora textura: lo que se dice en la siega con lluvia es justo lo que se oiría en un campo. Pero hoy el juego se rompe con lo más frecuente (decir que sí a cuidar a un niño) y, en cuanto pasan unos meses, con nada. Arreglados Q1–Q4, el ritmo sigue corto: unos 3 días por semana sin nada, y el invierno en casa se hace largo. No subiría la compañía: dejaría que lo inesperado de la propia casa corte, que es lo que más pesa en una vida.
