# QA 1 del ganado de la casa (ADR 0067 §6, P692–P708)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 18-12-2026 · **Versión:** `main` en 8a67dbb.

## Qué he jugado

- `galsim_texto` en El común, solo con `seguir` (60 paradas = 15 años) y `gente` al final, semillas **42, 7, 1234, 10, 11 y 2**. Sin órdenes, para ver lo que el castro hace solo.
- Semilla 42 con la norma «Ganado que pasa el invierno: c) Sacrificar más» llevada e insistida en la asamblea de otoño del 294 a. C. (26 `seguir`, `sondear ganado_invierno c`, `proponer ganado_invierno c insistir`, `seguir`).
- `--pruebas` con la semilla 7 (30 paradas, `parte`, `gente`).
- Como el texto no enseña cabezas en ningún sitio (hallazgo 1), he medido las cifras con una sonda propia en el scratchpad, sin tocar el repositorio: `create_founding` como el texto (con prestigio) y, en cada día de partos, selección y matanza, las cabezas del castro por especie y su porcentaje sobre el nivel por boca, más los sucesos 73–76. Las paradas y las líneas del texto coinciden con la sonda (semilla 42: «pocos cerdos» el 20-XI-295 con los cerdos al 88 %; «pocas vacas, ovejas y cabras» el 15-X-294 con 88 % las tres). Semillas 1–12 a 15 años y 8, 9 y 10 a 40 años.
- No he visto los robos: el texto juega sin vecinos.

Ningún cuelgue ni error en ninguna partida. Las líneas salen el día que toca y el umbral del 90 % cuadra con lo medido.

## Hallazgos

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| G1 | **Alta** | No se ve cuánto ganado hay | @Antía, @Roi |
| G2 | **Alta** | «Sacrificar más» aprobado y el parte dice «el castro guarda las terneras» | @Roi, @Antía |
| G3 | Media | Las herencias de siempre no se cuentan | @Roi |
| G4 | Media | Los nombres de las líneas del ganado van sin número | @Antía |
| G5 | Media | Tres o cuatro líneas iguales cada otoño, años seguidos | @Roi, @Antía |
| G6 | Media | La asamblea de otoño no dice que hay pocas vacas | @Roi |
| G7 | Baja | La dote pequeña no se ve («lo que no se lleva» sin que se lleve nada) | @Roi |
| G8 | Baja | «Se va con Louessa» sin decir adónde | @Antía |
| G9 | Baja | Un niño de 7 años «no se lleva» su ganado; medio hermana dicha «hermana» | @Roi, @Iria |
| G10 | Info | «Sobran» no sale en 15 años en ninguna de 12 semillas | @Roi |

### G1 · Alta · No se ve cuánto ganado tiene una casa ni el castro

- **Reproducir:** cualquier semilla; `parte`, `gente`, `hoy`, `asamblea` y también con `--pruebas`. Ninguna orden ni vista da cabezas por especie, ni de una casa ni del castro, ni el nivel.
- **Por qué importa:** el parte dice «hay pocas vacas para tanta gente» y quien juega no puede comprobarlo ni saber si es poco o muchísimo. Tampoco la marca «rehaciéndose» de la ficha de casa (P704, `economia.md` §7.4): `HouseFood::rebuilding` existe pero el texto no la usa (0067 §6 ya lo dice: «el texto aún no tiene ficha de ganado»). En `--pruebas` debería estar al menos la cifra exacta: es la vista para comprobar.
- **Propuesta:** mínimo, una línea en el parte de cada estación («Ganado del castro: 16 vacas (77 % de lo que toca por boca), 27 ovejas…») y las cabezas por casa en `gente`; la Despensa de `economia.md` §4 cuando llegue.

### G2 · Alta · La norma 109 «Sacrificar más» y la línea «guarda las terneras» se contradicen

- **Reproducir:** semilla 42, 26 `seguir`, `proponer ganado_invierno c insistir`, `seguir`. Sale adelante el 22-IX-294 («Sacrificar más (carne y banquete de matanza)»); el 15-X-294 el parte dice «este otoño el castro guarda las terneras: hay pocas vacas para tanta gente» (y corderas y cabritas).
- **Por qué importa:** acabo de votar sacrificar más y el castro «guarda». Por P704 se suman las dos tasas, pero eso no se dice, ni qué ha ganado la norma (¿más carne que sin ella?, ¿menos rehacerse?). Quien juega cree que la asamblea no sirvió.
- **Propuesta:** con la norma 109 en vigor, otra frase: «este otoño se sacrifica más, como acordó la asamblea, aunque hay pocas vacas para tanta gente: el rebaño tardará en rehacerse».

### G3 · Media · La herencia de siempre (pareja, padres, hijos, hermanos) no sale

- **Reproducir:** semilla 42, 15 años: muere Burnus [43], 54 años, cabeza de casa (27-V-294), y Andergus [109], de 19 (5-II-293)… Ninguna línea de ganado. En 12 semillas × 15 años solo hay 0–4 líneas de herencia (las de P692, sin cadena). El suceso 73 solo existe sin cadena (es lo diseñado).
- **Por qué importa:** se pidió que se entienda adónde va el ganado; la herencia corriente, la que más pasa, es invisible, y la rara (al pariente lejano o a la más pobre) sí sale. Parece que solo se hereda en casos raros.
- **Propuesta:** al morir un cabeza de casa o alguien con ganado propio, añadir a la línea de la muerte «su ganado queda a Deocena, su mujer». Si se teme ruido, solo para cabezas de casa.

### G4 · Media · Nombres sin número en las líneas del ganado

- **Reproducir:** semilla 10: «lo que Arquius no se lleva (1 oveja y 1 cabra) pasa a Mantia, su hermana» (hay tres Mantias: [128], [161] y [199]; tres Arquius, [55], [117] y [157]). Semilla 11: «Tridia se va con Medamus», «Camala se va con Medamus».
- **Por qué importa:** el resto del parte lleva `[id]` («muere Burnus [43]»); estas líneas usan `plain_name` y no se sabe quién es quién. Con los nombres que se repiten tanto, no se puede seguir una herencia.

### G5 · Media · Repetición de las líneas de otoño

- **Reproducir:** semilla 2, 15 años: **25** líneas «guarda las…». Semilla 42, 15-X-294: tres líneas seguidas, iguales salvo el animal. Con la sonda, semilla 8 a 40 años: «sobran vacas / ovejas / cabras» cada 15 de octubre y «sobran cerdos» cada 20 de noviembre durante 25 años seguidos (el castro menguando de 25 a 13 unidades de consumo).
- **Propuesta:** juntar en una línea por día («este otoño el castro guarda las terneras, las corderas y las cabritas: hay poco ganado para tanta gente») y, cuando se repite igual que el año anterior, una más corta («otro otoño guardando crías: el rebaño aún no se ha rehecho»).

### G6 · Media · La asamblea de otoño no da el dato que necesita

- **Reproducir:** semilla 42, asamblea de otoño de 294: `ganado_invierno` (a guardar, b lo de cada casa, c sacrificar más) y `sondear` no dicen en ningún sitio que el castro está al 88 % en vacas. Las casas responden «Mi ganado lo pagaría»: ellas saben algo que yo no.
- **Propuesta:** en el menú, una línea bajo la propuesta: «el castro tiene pocas vacas y ovejas para su gente: sin norma, guardará crías».

### G7 · Baja · La dote no se ve cuando es pequeña

- **Reproducir:** semilla 10, 24-XI-299: «Meiduena [94] deja Castrolandín… con su pareja» y luego «Meiduena no deja parientes aquí: el castro da lo que no se lleva (1 vaca, 2 ovejas y 1 cabra)…», sin ninguna línea de lo que se lleva. El 15 % de 1 vaca se redondea a 0 y la línea de dote se calla (el suceso 74 existe con 0 cabezas).
- **Por qué importa:** «lo que no se lleva» invita a preguntar «¿y qué se lleva?». Propuesta: «se va sin ganado» o «lleva poco más que lo puesto» cuando la dote redondea a 0.

### G8 · Baja · Falta el destino de quien se casa fuera

- «Vereus se va con Toutona y lleva 1 oveja» (semilla 42, 12-XI-298). La de llegada sí lo dice («llega de Alto do Castro y trae…»). Propuesta: «se va a Alto do Castro con Toutona [95]…».

### G9 · Baja · Detalles de herencia

- Semilla 10, 21-II-290: Arquius [157], de 7 años, se va «con su familia» y su oveja y su cabra «pasan a Mantia, su hermana», que por fuerza es **medio hermana** por el padre (la cadena, que solo mira los hijos de la madre, no la encontró, y la madre, Deocena, sale como «no deja parientes aquí»). Leído como jugadora: un niño con ganado propio extraña, y «hermana» esconde que no es de la madre. @Iria: ¿los niños tienen parte del rebaño o es de la casa? Si es de la casa, quizá el niño que se va con su madre no debería dejar nada aparte.

### G10 · Info · «Sobran» casi no sale en partidas normales

- 12 semillas × 15 años: 0 otoños con «sobran». A 40 años, semillas 8, 9 y 10: 20, 2 y 5 sucesos. Los castros que crecen siempre van por detrás de su gente, así que lo que el jugador ve es casi solo «pocas vacas». No es un fallo; el «otoño de carne» de P704 casi nunca se verá en las primeras décadas, y donde sale es en castros que se vacían.

## Impresiones

- **Lo que funciona:** las líneas son claras y salen cuando deben; el umbral del 90 % cuadra con las cifras al decimal; las bodas con ganado («Praenia llega de Alto do Castro y trae 1 oveja») dan vida, y el «el castro da su ganado a la casa de Triteus, la que menos tenía» cuenta una historia de comunidad que me gusta.
- **Lo que chirría:** el ganado es una voz que habla sin enseñar nada. Sin cifras (G1) y con la norma contradicha (G2), «pocas vacas» acaba siendo ruido de fondo que se repite cada otoño (G5). Arreglar G1 y G2 es lo que más cambia la experiencia; G4 es barato.
- **Desde el sonido:** los días de selección (15-X) y matanza del cerdo (20-XI) son sucesos sonoros claros (mugidos, balidos y la matanza en el castro, sin recrearse); los apunto para la lista de sucesos que suenan.
