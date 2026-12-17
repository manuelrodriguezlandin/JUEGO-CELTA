# QA 2 · El mando de El común, tras los arreglos de la QA 1 (P685–P691)

- **Quién:** Uxía (QA), 2026-12-17, sobre `origin/main` en `abcbf38`, compilado en debug en mi worktree.
- **Qué jugué (semilla 42, El común):**
  1. la demo `sim/tests/guiones/mando.txt`;
  2. el **tirano corto** de la QA 1 (8 vueltas de cuatro encargos de caza y `mandar` a los cuatro, y luego un año);
  3. el **tirano que descuida** de tres años (160 semanas de cuatro encargos de explorar y `mandar` a los cuatro);
  4. **cuidar y proponer** durante doce años (48 asambleas con `racion c`, `yunta a`, `guardar a` y `esfuerzo_siega a`);
  5. **`--pruebas`** con el tirano corto, `gente`, `asamblea`, `mandar Burnus`, `mandar 999` e `imponer 1`;
  6. `sondear` sin `--pruebas`;
  7. una partida nueva, el **arrepentido**: 56 semanas de tirano y después `zona sugerir` y cuatro años cuidando, para ver si la voz rival se apaga.
- **Cómo reproducirlo:** los guiones salen de los bucles de la QA 1. El del arrepentido:
  ```bash
  { for w in $(seq 1 56); do for p in 43 91 18 72; do echo "encargo $p explorar monte 2"; done; echo dia;
    for p in 43 91 18 72; do echo "mandar $p"; done; echo "dia 6"; done; echo gente; echo "zona sugerir";
    for i in $(seq 1 16); do echo seguir; echo dia; done; echo gente; echo fin; } > arrep.txt
  ./build/debug/sim/galsim_texto --guion arrep.txt
  ```
- Sin cuelgues ni salidas con error. `ctest -R texto` pasa (7 de 7).

## Los 11 puntos de la QA 1

| # | Qué era | Estado | Lo que vi |
|---|---|---|---|
| 1 | `mandar` sin prestigio se aceptaba y fallaba al día siguiente | **Arreglado** | «Te falta prestigio: cuesta 10 y tienes 0.» al escribirlo. Con el tirano de tres años no sale ni un «hoy no es posible» (263 negativas al escribir). |
| 2 | Se podía mandar a quien ya había dicho que sí | **Arreglado** | El 29-3, con los cuatro ya de encargo: «Vecius ya está de encargo: no hay «no» que mandar.» No sale ningún «no» falso. |
| 3 | En 100, el cierre sumaba prestigio que no se ganaba | **Arreglado** | «+18 (sube 16: llegas a 100)» y después «+18, pero ya estás en lo más alto (100)». |
| 4 | No se sabía qué casas estaban mal ni por qué | **Arreglado** | Una línea por casa: «Casa de Medamus: 4 encargos esta estación, más que las otras · la mandaste dos veces: −2 de prestigio.» |
| 5 | La casa neutra no aparecía | **Arreglado** | «Ni suman ni restan: Burnus (la mandaste), Deocena (aún sin techo).» |
| 6 | El texto de «casa mal» estaba desfasado («la más cargada») | **A medias** | Ya no dice «la más cargada», pero ahora pone «más que las otras» aunque dos casas empaten o una tenga menos: el 21-6-300, Alluquius y Vecius con 5 y Burnus y Medamus con 4 salen todas «más que las otras». La regla es «por encima de la media» y así debería decirse. |
| 7 | `imponer` sin «Mandas» explicaba mal por qué no | **Arreglado** | «Imponer solo con «Mandas» (estás en «Te escuchan»).» |
| 8 | `mandar` con un nombre repetido o un número que no existe | **Arreglado** | «Hay varias personas llamadas «Burnus»; usa su número (lo ves en «gente»).» y «No hay nadie con el número 999.» |
| 9 | `mandar` citaba otra frase que la del parte | **Arreglado** | Es la misma frase: «Eso no se manda: «De abril a agosto no se sale a cazar…»». |
| 10 | `--pruebas` no daba cifras del mando | **Arreglado** | `gente` y `asamblea` dan el prestigio gastable, la confianza media de hoy y la del último cierre, los umbrales y, por casa, la confianza (la propia y la del mando), los encargos, los mandatos y el veredicto «si la estación cerrara hoy». Cuadra con el cierre real del 21-6. |
| 11 | El sondeo ponía a la misma casa en bandos contrarios | **Arreglado** | No lo he vuelto a ver. El código agrupa solo con las casas del mismo bando y pone «aunque» a las del otro. El día 0 casi todas «no se deciden», así que en mis partidas no salió ningún grupo: lo compruebo en el código y en la prueba de `test_text_game.cpp`, no jugando. |

**Resumen: 10 arreglados, 1 a medias (el 6) y ninguno igual.**

## Fallos nuevos

| # | Gravedad | Qué pasa | Cómo reproducirlo | A quién |
|---|---|---|---|---|
| N1 | **media** | **La voz rival por rencor se anuncia con la frase del rango.** El parte dice «las casas ya no te hacen caso: Alluquius [18] habla por ellas», pero la barra sigue en «Te escuchan». Las dos frases se contradicen. Para la voz que nace del rencor (P689) haría falta su propia frase, por ejemplo: «La casa de Alluquius, resentida contigo, habla contra ti en el castro («Eso que lo diga Alluquius»)». | Tirano de tres años, 20 de marzo de 299 a. C. (cierre del invierno) | Antía (texto), Roi (la frase) |
| N2 | **media** | **Con la voz rival en marcha no se sabe qué la mantiene ni qué hacer para apagarla.** El arrepentido cuida desde abril de 299. A partir de diciembre de 299, los cierres dicen «9 casas bien» seis estaciones seguidas, pero la barra sigue en «voz rival: Alluquius» hasta el 22 de septiembre de 297, dos años y medio. El aviso de casa resentida sale solo en el primer cierre (diciembre de 300). Después solo lo dice `gente` («resentida»), y el cierre no vuelve a mencionarlo. Pido que, mientras haya una casa por debajo de 30 o una voz rival, cada cierre lleve una línea así: «Alluquius sigue resentida: mientras quede una casa resentida, sigue hablando contra ti». | `arrep.txt` (arriba), cierres del 21-12-299 al 21-6-297 | Antía (texto), Roi (qué se enseña) |
| N3 | baja | **«la mandaste» con nombre de varón.** El cierre dice «Ni suman ni restan: Burnus (la mandaste)» y «Casa de Medamus: … · la mandaste dos veces». Es lo mismo que Iria corrigió en la maqueta («mandaste a su casa»). En el parte sigue igual. | Demo, 21 de junio de 300 a. C. | Antía (con Iria) |
| N4 | baja | **Si la casa ya está mal por otra causa, el mandato no sale.** Burnus, cargada y mandada una vez: «4 encargos esta estación, más que las otras». A Medamus, en cambio, se le apuntan las dos cosas. El tirano no ve en el cierre todas las casas que mandó. | Tirano corto, 21 de junio de 300 a. C. | Antía |
| N5 | baja | **La barra solo dice cuánto falta para subir, salvo en «Mandas».** El tirano ve «Te escuchan (confianza 44; «Te siguen» en 65)», pero no que en 30 cae a «Te oyen», que es lo que le importa. En «Mandas» sí sale «por debajo de 85 bajas». Propongo que, si estás más cerca del umbral de abajo que del de arriba (o tienes una voz rival), la barra dé el de abajo. | Tirano de tres años, cualquier parte de 298 a. C. | Roi (qué se enseña), Antía |
| N6 | baja (docs) | **La demo `docs/demos/mando.md` ha quedado vieja.** Dice «(tienes 30)», cuando ahora sale «(te quedarán 20)», y trae el cierre antiguo («8 casas están bien…: +16»), la barra sin la confianza, «72 de cada 100» para la voz rival (hoy R11 da 100 de 100) y nada de la casa resentida. Quien la siga verá otra cosa. | Comparar la demo con `galsim_texto --guion sim/tests/guiones/mando.txt` | Breogán o Antía |

Nota, no es un fallo: la negativa de la caza lleva un paréntesis de interfaz dentro de la frase entre comillas, «hay crías y mucho campo (vuelve en septiembre)». Lo de «vuelve en septiembre» es una pista para el jugador y estaría mejor fuera de las comillas.

## Impresiones como jugadora

1. **¿Se entiende ahora de dónde sale el rango? Sí.** La barra con «(confianza 54; «Te siguen» en 65)» y la línea «Confianza media 58 (+1 desde la estación pasada)» de cada cierre lo explican sin abrir la ayuda, y las tres líneas nuevas de `ayuda` lo completan. Lo malo es que, cuidando, la confianza sube exactamente +1 por estación durante doce años: se entiende, pero suena a reloj y no a gente. «Te siguen» llega en marzo de 297 y «Mandas» en septiembre de 292, como en la QA 1.
2. **¿El tirano lo paga y se nota? Sí, ahora sí.** El tirano de tres años recibe el aviso de casa resentida a los nueve meses (diciembre de 300) y la voz rival al año (marzo de 299). Un tirano de dos semanas pierde 4 de confianza y se le perdona en un año, que me parece justo. Lo que falta es lo que cuento en N1 y N2: la voz rival se anuncia con una frase que no cuadra con el rango y, cuando te arrepientes, tarda dos años y medio en irse sin que el parte te diga por qué. Además, de momento la voz rival es solo una etiqueta en la barra: no he visto ningún «Eso que lo diga Alluquius» en los encargos (P668 está pendiente). Se nota, pero todavía no muerde.
3. **¿Sigue aburriendo arriba? Sí, como era de esperar (C1, P690, R18).** Quien cuida llega a 100 en el primer año y ve «(a rebosar)» en 87 partes y «+18, pero ya estás en lo más alto (100)» en cada cierre durante diez años. «Imponer» no salió ni una vez en 48 asambleas. Al menos ahora el juego lo reconoce en vez de mentir con la cifra.

Lo que se oiría: la voz rival por rencor pide un murmullo que nace en una sola casa y no en toda la asamblea, y el «ya no habla por las casas» pide que ese murmullo se apague. Lo apunto para el diseño sonoro.
