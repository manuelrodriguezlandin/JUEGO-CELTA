# 0084 · La despensa por estados, categorías que se abren y gráficas con filtros

- **Fecha:** 2026-12-22 (Madrid).
- **Quién decide:** el director, en la conversación.
- **Texto literal:** «No me gusta como se ve la despensa, molaría más que dijese el estado de la comida, rollo escasez, suficiente a corto plazo, suficiente, preparados para largo plazo, sobra o posibilidad de comerciar. Esta es la idea y que se vea seguida de colores, luego que al clicar en alguna de las opciones que seran ganado, leña, comida, materiales de construccion, orfebrería etc etc, bueno que al clicar puedas ver las cantidades de cada cosa, rollo en comida se tienen que ver que tienen especificamente. Luego quiero una grafica de que tiene cada casa, para que luego puedas ir llegando a lo que necesitas encontrar. Por otro lado, necesitamos graficas de comercio y en todas las graficas incluir filtros que sean conveneintes como uno de tiempo, ultimo mes, ultimo año, proyeccion para el poximo mes, lo que te parezca conveniente.»

## Decisión

1. **La despensa dice el estado de cada cosa en palabras**, con un color por cada estado. Escala de cinco: escasez; suficiente a corto plazo; suficiente; preparados para largo plazo; sobra o posibilidad de comerciar. Sustituye al semáforo de tres colores (E1, ADR 0076).
2. **Por categorías que se abren al pulsar:** comida, ganado, leña, materiales de construcción, orfebrería y las demás que haya. Cada una enseña sus cantidades y el detalle. Por ejemplo, la comida dice qué hay exactamente: escanda, cebada, mijo, habas, leche, carne, bellota… Una categoría que el núcleo aún no lleve (como la orfebrería) aparece cuando exista, no antes.
3. **Una gráfica de lo que tiene cada casa,** para bajar desde el castro hasta la casa y la cosa que buscas.
4. **Gráficas del comercio:** trueque, préstamos y, más adelante, el comercio con otros castros.
5. **Filtros en todas las gráficas,** como mínimo los de tiempo (último mes, último año y proyección para el mes que viene) y los que convengan: casa, categoría…

## Cómo se aplica

- **Roi** escribe el diseño: los umbrales de cada estado por categoría, las categorías, cómo se baja de una a otra, las gráficas, los filtros y la proyección. Usa lo que ya mide el núcleo (despensa, previsión, clases de comida, trueque y deudas) y marca lo que falte.
- **Iria** revisa las palabras de los estados y de las categorías.
- **Antía** guarda la historia que hace falta para «último año» (hoy la despensa recuerda poco y no se guarda, P1184) y la da por la interfaz C. En el juego de texto lo hace con barras sencillas; en Unreal, con gráficas de verdad.
- **Xoán** hace la maqueta visual con datos reales, para enseñársela al director antes de programar en Unreal.
- Los detalles (umbrales, colores, cifras) son provisionales de detalle (0020) y se enseñan en la demo.
