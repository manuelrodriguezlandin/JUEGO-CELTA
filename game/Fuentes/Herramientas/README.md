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
