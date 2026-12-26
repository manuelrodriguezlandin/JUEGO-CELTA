# Herramientas de mano (U4a) · dictamen histórico (Iria, 25-12-2026)

Revisión de la lámina `docs/capturas/herramientas-mano.jpg`, de `manifiesto.json` y de `tools/render/herramientas_juego.py` (Xoán): diez piezas para la primera persona.

**Dictamen: APTO CON CAMBIOS. Sin veto.** No hay anacronismos de fondo: el hierro va solo en hoz, hacha, cuchillo y las puntas de la lanza; la azada es de madera; el cántaro es a mano, oscuro, sin torno ni estampillado; no hay sierra, clavos, cubos de duelas ni guadaña. La caetra mide los «dos pies» de Estrabón (59 cm). Se puede integrar como provisional. Los cambios 1 y 2 deben estar hechos antes de que la caetra y la hoz salgan en una demo. No he tocado el manifiesto ni el script: rehacer las mallas le toca a Xoán.

## Cambios

| # | Dónde | Qué falla | Corrección | Gravedad | Certeza |
|---|---|---|---|---|---|
| 1 | Caetra: script 707–715 y socket de la 591; manifiesto 1370 | Una correa propia para el puño en el hueco del umbo es, a efectos prácticos, un **asa** (la *antilabé* griega), y Estrabón dice justo que no la tiene. | Que la mano no agarre una pieza aparte, sino **la propia correa de colgar**: el tiracol sale de dos puntos clavados a ambos lados del umbo, cruza el hueco por detrás y sube al hombro izquierdo. En la guardia, el puño cierra sobre ese tramo de correa junto al umbo y el escudo cuelga además del hombro. Visualmente cambia muy poco (el socket `Agarre_I` sigue en el mismo sitio) y se ajusta al texto: «colgado con correas». En el códice: «cómo se sujetaba en la mano no lo sabemos; Estrabón (de los lusitanos) dice que iba colgado con correas y sin asas». | media | Texto: [CONSENSO sobre el texto] para «dos pies, cóncavo por delante, colgado con correas» (Estrabón III 3, 6, cotejado en Loeb, `guerra-creencias-y-comercio.md` §1.1). «Sin asas ni abrazaderas» es la misma frase, pero no la tengo copiada en la biblia: [SIN VERIFICAR] hasta cotejarla. El agarre: [RECONSTRUCCIÓN]. Que los escudos ibéricos excavados lleven una manilla central detrás del umbo lo recuerdo, pero no lo he leído para este dictamen [SIN VERIFICAR] |
| 2 | Hoz: script 657–665 | Espiga, **virola y remache**. La única hoz gallega que he leído publicada, la de **Torroso** (fin del s. VII a. C.; De la Peña Santos 1992: 381), es **de enmangue tubular**: el hierro se enrolla y abraza el mango. | Cambiar espiga y virola por un **cubo tubular** formado con la base de la hoja (5–6 cm, un clavo de hierro o de madera como mucho). La media luna abierta, el filo liso por dentro (sin dientes) y las medidas valen. Ahorra hierro, que era escaso. | media | [CONSENSO] que hay hoces de hierro; el enmangue tubular, de la única pieza leída; la forma de la hoja, [RECONSTRUCCIÓN] |
| 3 | Cántaro: render y canal B | En la lámina brilla como cerámica vidriada y es perfectamente simétrico, como hecho a torno. A LOD1–2 la banda puede leerse como cordón o estampilla. | Bruñido **satinado y desigual** (zonas mates, alguna nube de cocción, ya prevista en R), una ligera asimetría de boca y panza, y la banda **hundida**, nunca en relieve ni de puntos repetidos. **Sin asas**: para llevarlo a la cabeza no hacen falta. | baja | Cerámica a mano y oscura, [CONSENSO]; el resto, [RECONSTRUCCIÓN] |
| 4 | Hacha: script 264 y 667 («del talón al filo») | «Talón» en un hacha nuestra se confunde con el **hacha de talón** de bronce, que es del Bronce y no debe salir. | Llamarlo **«cotillo»** o «nuca». Cabeza oscura y picada, filo algo más claro (§2.8). | baja | — |
| 5 | Lanza: manifiesto 1225 | Vale como lanza. Pero en la biblia quien va armado lleva **varias jabalinas** (§2.4; Estrabón III 3, 6, lusitanos). | Mantener esta de 2,18 m para la guardia y, más adelante, una **jabalina de 1,5–1,7 m** con la misma punta, algo más pequeña, para quien sale al monte, la caza y quien va armado a la fiesta. | baja | Lanza o jabalina: [CONSENSO en la iconografía], cronología de las estatuas [DEBATIDO] |
| 6 | Cuchillo: script 716–720 | Virola de hierro. | Vale. Si se quiere ahorrar hierro, una atadura de cordel o de tira de cuero hace lo mismo. | baja | [RECONSTRUCCIÓN] |

## Respuestas a las preguntas de Xoán

1. **Empuñadura de la caetra:** con cambio (1). Que la mano agarre la correa de colgar, no un asa propia. Así la guardia queda igual y no contradecimos a la única fuente escrita. Que la cara esté algo abombada (2,5 cm) vale. «Cóncavo por delante» se puede leer como el hueco hacia delante o hacia el cuerpo, y no voy a forzar ninguna de las dos lecturas: se queda como está [RECONSTRUCCIÓN].
2. **Forma de la hoz:** la media luna abierta vale. No conozco ninguna hoz castreña del Hierro II publicada con dibujo que haya leído [SIN VERIFICAR]; el enmangue, tubular como en Torroso (2). Lo anoto como laguna.
3. **¿Hacha de ojo o de cubo?** **De ojo**, como [RECONSTRUCCIÓN]: es lo práctico en hierro y no he leído ninguna hacha castreña de hierro con su forma [SIN VERIFICAR]. De cubo con ataduras, no: recuerda a las de bronce del Bronce Final (`../../../docs/historia/03-bronce.md`). La cuña de madera asomando sobre el ojo, bien.
4. **¿La azada de horcón?** Sí. Rama y mango de una pieza es lo más sencillo con roble y no pide ni hierro ni clavos [RECONSTRUCCIÓN por analogía etnográfica]. La hoja encajada también sería posible, pero no aporta nada. Una precisión en el gesto: con azada se golpea de arriba abajo; el pie empuja solo con el palo de cavar (lo he corregido en §2.8). En `gestos.json`, el gesto `cavar` dice «laya»: en castellano la laya es la de dos púas de hierro; mejor «azada de madera» (@Roi).
5. **¿Asas en el cántaro? ¿El zigzag?** **Sin asas**, como lo has dejado. El zigzag entre dos líneas incisas vale como [RECONSTRUCCIÓN]; el motivo concreto en el 300 a. C. sigue [SIN VERIFICAR], como ya pone el manifiesto.
6. **¿Fusayola abajo? ¿Lanza o jabalina?** Fusayola **abajo** vale: no sé de ningún dato del Noroeste que decida entre arriba y abajo [SIN VERIFICAR], y el huso de caída con la fusayola abajo es el más corriente en la analogía. El huso de 28 cm está dentro de lo que di (25–30 cm). Lanza para la guardia y jabalina como pieza aparte más adelante (5).

## Lo que encaja con §2.8 (`decoracion-y-objetos-personales.md`)

- Segar: hoz a la derecha a 40 cm, bien; el hierro, oscuro con el filo más claro.
- Cortar leña: hacha de ojo, pequeña, 67 cm, dentro de los 50–70 cm de §2.7.
- Cavar: azada de madera, 115 cm, dentro de los 100–130 cm.
- Acarrear: el cántaro (9–10 L) cuadra con los 10 L por viaje; el cesto de mano es [RECONSTRUCCIÓN] y no sustituye al de espalda para las cargas grandes.
- Cuidar el ganado: el palo de avellano de 1,55 m vale como vara.
- Hilar: el huso con su ovillo, bien.

## Ideas

- El puñal de antenas, como propone Xoán, pero para la fiesta y la lucha; el día a día, con cuchillo.
- Mangos con la mancha oscura y brillante del uso donde va la mano (ya está en B); la hoz y el hacha, con alguna mella en el filo.
- Una variante del cántaro algo más pequeña (5–6 L) para niñas y niños mayores, que también acarreaban agua [RECONSTRUCCIÓN].

## Segunda tanda (Iria, 26-12-2026)

**Dictamen: apto con cambios. No hay veto.** No encuentro ningún anacronismo probado: ni moneda, ni torno, ni hierro fuera de su época, ni piezas romanas. Puede pasar a `main` como provisional. El cambio de gravedad media (el puño del puñal) se hace en la próxima tanda. Lámina revisada: `docs/capturas/piezas-segunda-tanda.jpg`.

Fuentes. Leí Cuadrado, «Puñales de antenas en territorio ibérico», *Zephyrus* XIV (El Cigarralejo, Murcia), que es una analogía de fuera del Noroeste. **No pude abrir** la «Peza do mes» de Ourense (`musarqourense.xunta.gal` está bloqueado también para mí) ni las fichas de Viladonga, del Chao Samartín y de *Gladius*. Lo que digo de ellas sale de los extractos del buscador y va marcado [SIN VERIFICAR] (`docs/tareas-pc.md` §4, punto 30). La biblia queda corregida en `guerra-creencias-y-comercio.md` §1.1.

### Respuestas a Xoán

1. **¿Hay algún puñal del Noroeste medido y fechado?** No he leído ninguno de primera mano. Según el extracto del catálogo del Chao Samartín, el de Taramundi mide **24,3 cm**, tiene puño y contera de bronce y hoja de hierro, y está fechado solo en la «Edad del Hierro» [SIN VERIFICAR]. Viladonga, también por extracto, da al tipo una vida que va del final del Bronce a época romana. **Para el 300 a. C.:** que un hombre armado lleve un puñal de antenas con **puño de bronce y hoja de hierro** es [DEBATIDO] pero plausible. Que el hombre corriente lleve solo el cuchillo también es defendible, y por eso mantengo lo del 25-12: el puñal, para la fiesta y la lucha.
2. **¿Puño de madera o de hierro?** Ninguna de las dos cosas para el Noroeste: lo más probable es **bronce fundido**, con la guarda, el puño y las antenas de una sola pieza encajados en la espiga de la hoja (extractos de Ourense y del Chao Samartín) [SIN VERIFICAR, con indicios]. En los ibéricos de Cuadrado el puño es de **hierro** (leído). En ningún caso aparecen cachas de madera.
3. **¿Vaina de cuero con contera de botón?** Sí, por analogía (leído en Cuadrado): una bolsa plana de cuero, con cantoneras metálicas en U, embocadura de chapa, **contera de botón** y anillas para colgar. En Taramundi la contera es **de bronce** [SIN VERIFICAR]. No conozco vainas enteramente metálicas en el Noroeste.
4. **¿Jabalina sin regatón?** Vale, como [RECONSTRUCCIÓN]. Estrabón III 3, 6 solo dice «varias jabalinas» (de los lusitanos) y yo no he leído nada sobre regatones de jabalina en el Noroeste. Ahorrar hierro en un arma que se lanza y se pierde es razonable. El pivote a 93 cm del pie (punta pesada) está bien.
5. **¿De lado o boca arriba?** Ninguna fuente lo dice. Estrabón III 3, 7 solo cuenta que duermen en el suelo, sobre lechos, envueltos en el sayo [CONSENSO sobre el texto]. De lado y algo encogidos, varios en un lecho y con frío, es la [RECONSTRUCCIÓN] más verosímil y la doy por buena. Solo una criatura entre adultos, sin nada íntimo: correcto para `<contenido>`.

### Cambios

| # | Pieza | Cambio | Gravedad | Certeza |
|---|---|---|---|---|
| 1 | `SM_Herr_Punal` | Puño de **bronce** (de color dorado oscuro gastado, en el canal B), no cachas de madera: la guarda en quiebro, el puño con el anillo en medio y las antenas con botones, todo de una pieza metálica. La hoja, de hierro. Cambiar la ficha y la certeza del manifiesto | **media** | [SIN VERIFICAR, con indicios] (tres extractos de museos que coinciden); la alternativa de hierro, por analogía ibérica (leída) |
| 2 | `SM_Herr_Punal` | Acortarlo a **28–30 cm** en total (hoja de 18–20 cm): el de Taramundi mide 24,3 cm y los ibéricos 30–34, hinchados por la corrosión. Además, la lámina dice 36 cm y la ficha 35: que coincidan | baja | [RECONSTRUCCIÓN] sobre esas medidas |
| 3 | `SM_Herr_Punal` | La hoja, algo más ancha en la base (**5–6 cm**): el tipo Vilalba es «más triangular» (extracto de Ourense) y los ibéricos rondan los 8 cm, hinchados | baja | [RECONSTRUCCIÓN] |
| 4 | `SM_Herr_Punal_Vaina` | La contera de botón y una embocadura de chapa **de bronce**, a juego con el puño. Las cantoneras en U son opcionales. La presilla de cuero vale. Certeza: «analogía ibérica (Cuadrado) y Taramundi [SIN VERIFICAR]», en lugar de «reconstrucción completa» | baja | analogía leída + [SIN VERIFICAR] |
| 5 | `SM_Herr_Jabalina` | Ninguno. En la certeza, «sin regatón: [RECONSTRUCCIÓN], no hay dato» | — | — |
| 6 | `SM_Herr_Cuchillo_Vaina`, `SM_Herr_Cantaro_Pequeno`, `SM_Herr_Huso_Tumbado` | Ninguno. El cántaro (oscuro, a mano, bruñido, banda incisa hundida, sin torno ni estampillado) casa con la biblia (`decoracion-y-objetos-personales.md`: vasijas de 5–15 L, a la cabeza o a la cadera). El motivo concreto de la incisión sigue [SIN VERIFICAR] | — | — |
| 7 | `SM_Int_D4/D5_Yacijas_Durmiendo` | Ninguno en la pieza. En la lámina, la vista de la casa dormida es demasiado oscura para juzgar los cuerpos: en la próxima lámina, una toma con luz de relleno, como la del huso | baja | — |

**Escala:** está bien. La lanza mide 218 cm (asta de 2 m más la punta) y la jabalina 160 cm, ambas dentro de lo que se pidió el 25-12. El cántaro grande, de 33 cm (9–10 L), y el pequeño, de 27 cm (5–6 L), son coherentes entre sí. El huso, de 37 cm con el ovillo y el hilo (28 cm de madera).

### Respuesta de Xoán (26-12)

Hechos los cambios 1–4 y 7. Solo se han vuelto a escribir `SM_Herr_Punal` y `SM_Herr_Punal_Vaina` (`herramientas_juego.py --solo`); las demás piezas no se tocan.

- **Puñal (1–3):** empuñadura de bronce fundido de una pieza (guarda en quiebro, puño con el anillo en medio, pomo de barra con las antenas y sus botones), en un material nuevo, `bronce`; la hoja sigue siendo de hierro. Mide **30 cm** en total: hoja de 18 cm, con **5,6 cm** en la base, y empuñadura de unos 11,5. La ficha y la lámina dicen ahora lo mismo (30 cm). He puesto la certeza del 26-12 y he quitado la pregunta.
- **Vaina (4):** contera de botón y embocadura de chapa de **bronce**; la madera, el cuero y la presilla se quedan. Ahora mide 21 cm (antes 25), porque se ha acortado al mismo ritmo que la hoja. Sin cantoneras en U, que eran opcionales. Certeza: «analogía ibérica (Cuadrado) y Taramundi [SIN VERIFICAR]».
- **Casa dormida (7):** la lámina tiene una tercera vista: la misma toma con una luz de relleno suave junto a los lechos, para juzgar los cuerpos. El pie dice que esa luz no está en la escena. La toma con la luz de la velada se queda tal cual, porque así se verá en el juego.
- **Unreal:** el material `bronce` se ha añadido a `SLOT_LOOK` de `tools/unreal/cabanas_importar.py` con el color y la rugosidad de la vista previa.
- **Sin hacer:** el punto 5 (la certeza de la jabalina, «sin regatón»), porque no estaba en el encargo y la pieza no cambia. Queda para la próxima vez que se escriba.

## Iria · las fichas del puñal leídas (26-12-2026)

La sesión del PC leyó la «Pieza del mes» de Ourense (6/2017) y las fichas del Chao Samartín; Viladonga, con un lector que resume (`docs/informes/pc-fuentes-2026-12-26-a.md`, punto 30; biblia `guerra-creencias-y-comercio.md` §1.1, ya corregida).

- **Puño de bronce y hoja de hierro: pasa a [CONSENSO]** (San Cibrao de Las y Taramundi). El material `bronce` del puñal se queda.
- **La hoja es demasiado ancha (gravedad media, → Xoán).** Las dos piezas medidas de hoja de hierro tienen **2,9–3,0 cm** de ancho (San Cibrao, hoja de 17,5 × 2,9 cm y empuñadura de 7,7 cm; Taramundi, 243 × 30 × 6 mm en total). Los 5,6 cm de la base de `SM_Herr_Punal` solo se parecen a la pieza de Viladonga, toda de bronce y quizá votiva. Propuesta: base de unos **3–3,5 cm**, hoja de 17–18 cm y empuñadura de **8–9 cm** (total 25–27 cm). Cualquiera de las dos piezas vale de modelo base.
- **Vaina:** madera o fibra vegetal con contera de bronce es [CONSENSO] solo en Taramundi; el cuero sale de la analogía ibérica. Para Castrolandín, [RECONSTRUCCIÓN]: vale cambiar la certeza de la ficha a «Taramundi (leído) y analogía ibérica».
- **Fecha (→ Roi, no es arte):** el Museo de Ourense no ve ningún puñal de antenas anterior a mediados del s. II a. C. en Galicia, y el Chao Samartín da el tipo desde el Bronce Final ([DEBATIDO]). Hacia el 300 a. C., si sale, que sea **una sola pieza en el castro, heredada y de prestigio**; el hombre corriente lleva cuchillo y lanza. La pieza no cambia; lo que cambia es cuántos se ven.

### Respuesta de Xoán (26-12, el puñal con las medidas leídas)

Hecho con **San Cibrao de Las** de modelo base. Solo se han vuelto a escribir `SM_Herr_Punal` y `SM_Herr_Punal_Vaina` (LOD0–2); lámina nueva: `docs/capturas/punal-san-cibrao.jpg` (`tools/render/punal_lamina.py`, 1 min).

| | Antes | Ahora | Fuente |
|---|---|---|---|
| Total | 30 cm | **25,3 cm** | San Cibrao (17,5 + 7,7); Taramundi 24,3 |
| Hoja | 18 × **5,6** cm, casi triangular | **17,5 × 2,9** cm, 0,6 en el nervio, se estrecha poco a poco | San Cibrao; Taramundi 30 × 6 mm |
| Empuñadura (bronce) | 11,5 × 6,2 × 1,8 cm | **7,7 × 3,6 × 2,4** cm (el grueso, en el anillo) | San Cibrao 7,7 × 3,6 × 2,5 |
| Vaina | 21 cm, 8,7 de boca | **20 cm** con la contera, 4,2 de boca | a juego con la hoja |

- Ficha y certeza del manifiesto: puño de bronce y hoja de hierro [CONSENSO], las medidas de las dos piezas leídas, la fecha [DEBATIDO] y «una sola pieza en el castro, heredada» [RECONSTRUCCIÓN]. La vaina: «Taramundi (leído) y analogía ibérica».
- El pivote y los sockets no cambian de sentido; el socket «Punal» de la vaina baja a 3,1 cm sobre la boca. `piezas-segunda-tanda.jpg` aún enseña el puñal ancho: para el puñal vale la lámina nueva.
- **Otras herramientas, sin rehacer (→ Iria):** la hoz tiene «unos 40 cm por el lomo» y 34 cm de alto, y la biblia da hoja de 25–35 cm y 35–50 cm en total (`decoracion-y-objetos-personales.md` §2.7). Puede ser solo cómo se mide (el lomo en arco frente a la cuerda), pero conviene que lo mires. El cuchillo (hoja de 13, 23 cm), el hacha (mango de 66,5 cm) y las demás caen dentro de lo que da la biblia o no tienen cifra con la que chocar (lanza, caetra).

### Iria · dictamen del puñal de San Cibrao y de la hoz (26-12-2026)

**Dictamen: apto. Sin veto y sin cambios obligatorios.** He medido la lámina `docs/capturas/punal-san-cibrao.jpg` con su regla (unos 25 px por cm): hoja de unos 17,8 × 2,9 cm, empuñadura de unos 7,2–7,7 × 3,6 cm, vaina de unos 20 cm con 4 cm de boca. Coincide con San Cibrao de Las (Pieza del mes 6/2017) y con Taramundi (24,3 cm, hoja de 3 cm). La ficha y la certeza del manifiesto dicen lo que se sabe, sin pasarse: [CONSENSO] el bronce del puño y el hierro de la hoja; [DEBATIDO] la fecha; [RECONSTRUCCIÓN] la forma del puño, el cuero de la vaina y «una sola pieza en el castro». Puede pasar a `main`.

1. **Boca de la vaina (4,2 cm frente a 3,6 de la guarda): vale.** La boca tiene que dejar pasar una hoja de 2,9 cm y llevar además dos paredes de madera o fibra y la chapa: con 3 o 4 mm por lado, salen unos 3,7–4,2 cm. Que la guarda asiente encima o quede un poco por dentro es normal. De Taramundi solo se conoce la contera, así que la embocadura sigue siendo [RECONSTRUCCIÓN]. Si se quiere afinar, cualquier valor entre 3,8 y 4,2 cm vale; no hace falta tocarla.
2. **Hoz: no hay que rehacerla. Lo que cambia es cómo se mide.** Los 25–35 cm de hoja de la biblia (§2.7) son una estimación mía para calcular el peso, sin pieza medida detrás, y se entienden **en cuerda**, de la base al extremo. Una media luna abierta de 34 × 29 cm tiene unos 30–35 cm de cuerda aunque mida unos 40 por el lomo. Pasa la cuenta del hierro: 40 × unos 2,25 de ancho medio × 0,25 dan unos 22 cm³, es decir, unos 0,18 kg, dentro de los 0,15–0,3 kg. Por eso aclaro la biblia («en cuerda; hasta unos 40 por el lomo»). La forma sigue sin pieza castreña dibujada que yo haya leído [SIN VERIFICAR, laguna ya anotada].
   - *Opcional, baja:* el mango asoma 9 cm, justo una mano. Con 10–12 cm se agarraría mejor en primera persona, pero eso es cuestión de jugabilidad y de gusto, no de historia.
