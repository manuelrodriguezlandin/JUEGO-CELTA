# QA 1 · El mando de El común (ADR 0062)

- **Quién:** Uxía (QA), 2026-12-17, sobre `origin/main` en `7d1c286`.
- **Qué jugué:** la demo guiada (`sim/tests/guiones/mando.txt`) y cuatro partidas propias por guion, todas con semilla 42 en El común:
  1. **Tirano corto:** `zona sugerir` y, durante 16 días, cuatro encargos de caza al día (Burnus 43, Medamus 91, Alluquius 18, Vecius 39), seguidos de `mandar` a los cuatro; después, un año de `seguir`/`dia`.
  2. **Tirano que descuida, tres años:** sin zonas; cada semana, cuatro encargos de explorar (43, 91, 18, 72) y `mandar` a los cuatro (160 semanas).
  3. **Cuidar y proponer, doce años:** `zona sugerir` y, en cada asamblea, `proponer racion c`, `yunta a`, `guardar a` y `esfuerzo_siega a`, con `mis-ordenes` después.
  4. **`--pruebas`** con el tirano corto, más `gente`, `sondear` y `mis-ordenes`.
- **Cómo reproducirlo:** los guiones se generan con un bucle de shell. Por ejemplo, el del tirano que descuida:
  ```bash
  { for w in $(seq 1 160); do for p in 43 91 18 72; do echo "encargo $p explorar monte 2"; done; echo dia;
    for p in 43 91 18 72; do echo "mandar $p"; done; echo "dia 6"; done; echo fin; } > desc.txt
  ./build/debug/sim/galsim_texto --guion desc.txt
  ```
  En el **tirano corto** (punto 1 de arriba), el bucle hace 8 vueltas: `encargo ×4; dia; mandar ×4; dia`.

## Fallos

| # | Gravedad | Qué pasa | Cómo reproducirlo | A quién |
|---|---|---|---|---|
| 1 | **media** | **`mandar` acepta la orden sin prestigio y al día siguiente la rechaza con una razón genérica.** El parte, bajo el «no», dice bien «Mandar · 10: te falta prestigio (tienes 0)», pero si escribes `mandar 39` contesta «Orden 33 enviada… Mañana irá porque lo mandas: 10 de prestigio (tienes 0)». Al día siguiente sale «orden 33 (…): rechazada; hoy no es posible». En el tirano de tres años pasa **262 veces** de 267 órdenes enviadas. Debería negarse al escribirla, como hace con «Ya tengo un encargo»: «Te falta prestigio: cuesta 10 y tienes 0». | Tirano corto, 27 de marzo de 300 a. C. (día 7): `mandar 39` | Antía |
| 2 | **media** | **Se puede mandar a quien ya dijo que sí a un encargo posterior.** Vecius dijo «no» el 27-3 y «sí» el 29-3, y `mandar 39` el 29-3 se acepta (vale el «no» de hace dos días). El 30-3 el parte no da la orden 38 por rechazada: enseña un «no» nuevo, «Vecius [39] no va a cazar…: «Ya tengo un encargo»», con «Dejarlo · Pedírselo a otra casa», como si le hubieras pedido otro encargo. Si después de su «no» ya ha dicho que sí, `mandar` debería negarse al escribirlo («Ya está de encargo»). | Tirano corto, día 9: `mandar 39` | Antía |
| 3 | **media** | **El cierre de estación suma prestigio que no se gana cuando estás en 100.** En la demo, con «Prestigio: 100», el parte dice «9 casas están bien…: +18 de prestigio» y te quedas en 100, y así **diez estaciones seguidas** (de junio de 299 a. C. en adelante). Hay que decir «(ya estás en lo más alto)» o no dar la cifra. | `galsim_texto --guion sim/tests/guiones/mando.txt`, 22 de septiembre de 299 a. C. y siguientes | Antía |
| 4 | **media** | **No se sabe qué casas están mal ni por qué.** El cierre dice «4 casas lo pasan mal (hambre, sin techo en invierno o la más cargada de encargos): −8», sin nombres ni causa. Tampoco se ve en `gente`, en la tabla de las casas ni en `--pruebas`. Al jugador no le queda más remedio que adivinar a qué casa tiene que cuidar. Pido una línea por casa mal con su motivo, o al menos los nombres. | Tirano que descuida: cualquier cierre | Antía (texto), Roi (qué se enseña) |
| 5 | baja | **La casa que no está ni bien ni mal no aparece.** En la demo, al cerrar la primavera, «8 casas están bien» de 9. La novena (Reburrus, que dormía en un abrigo) no se menciona. Lo entendí leyendo `prestige.cpp`: sin techo fuera del invierno, o con encargos por encima de la media sin llegar a «cargada», la casa no suma ni resta. Pido una línea: «1 casa ni suma ni resta (Reburrus: aún sin techo)». | Demo, 21 de junio de 300 a. C. | Antía |
| 6 | baja | **El texto de «casa mal» está desfasado.** Dice «la más cargada de encargos», pero desde P657 la regla es «2 o más encargos aceptados y por encima de la media», y pueden ser varias casas. | Cualquier cierre con casas mal | Antía |
| 7 | baja | **`imponer` sin «Mandas» explica mal por qué no.** Con «Te escuchan», `imponer 1` contesta «solo una propuesta que perdió en la asamblea de esta estación, y una vez». La razón de verdad es el rango, y debería decir «Imponer solo con «Mandas» (estás en «Te escuchan»)». | Día 0: `imponer 1` | Antía |
| 8 | baja | **`mandar` con un nombre repetido no lo dice.** `mandar Burnus` contesta «Di a quién mandas (nombre o número)…», cuando el nombre sí se ha dado. `encargo Burnus …` contesta bien: «Hay varias personas llamadas «Burnus»; usa su número». `mandar 999` da el mismo mensaje que `mandar Burnus`. | Día 0: `mandar Burnus`, `mandar 999` | Antía |
| 9 | baja | **La razón que cita `mandar` no es la que dijo la persona.** El parte dice «no va a cazar…: «De abril a agosto no se sale a cazar: hay crías…»», y `mandar 43` responde «Eso no se manda: «En esta época no hay nada que traer de allí»». Es la misma idea, pero no es su frase. | Tirano corto, 2 de abril de 300 a. C.: `mandar 43` | Antía |
| 10 | baja | **`--pruebas` no da ninguna cifra del mando.** No salen la confianza de cada casa (solo «poco», «bastante», «mucho»), la confianza media frente a 65 y 85, ni qué casas cuentan como bien o mal. Por eso no pude comprobar con cifras lo que dice el parte. Para QA y equilibrio hace falta, al menos en `gente` o en `asamblea` con `--pruebas`. | `galsim_texto --pruebas`, `gente` y `asamblea` | Antía |
| 11 | baja (fuera del mando) | **El sondeo pone a la misma casa en dos grupos de opinión contrarios.** Con `sondear racion b`, Vecius y Camalus salen a la vez en «Más vale ir con cuidado» y en «Con niños pequeños en casa, no», y Alluquius, que está en contra, sale en un grupo del «sí». Puede ser intencionado (razones a favor y en contra que pesan en la misma casa), pero se lee como un error. | `zona sugerir`, `sondear racion b` (día 0) | Roi (decidir si se agrupa así) |

Sin cuelgues ni salidas con error en las cinco partidas. Nadie dice «semana», horas ni kilos en sus frases entre comillas. «Vuelve con 773 kcal» sale en el parte, que es interfaz y se tolera.

## Lo que comprobé que funciona

- El «no» con sus tres salidas (Dejarlo · Pedírselo a otra casa · Mandar · precio) se entiende a la primera, y el «−10 de prestigio; su casa te escucha menos» del día siguiente es muy claro.
- `mandar` se niega bien, al escribirlo, con «Ya tengo un encargo», «Con un enfermo en casa no me voy» y «Estoy enfermo, en cama», y a quien no te dijo que no («pídeselo con «encargo»»).
- La confianza baja de verdad en quien mandas: Medamus pasa de «bastante» a «poco» con dos mandatos, y Alluquius llega a «nada» en el tirano de tres años.
- Cuidando: «Te siguen» llega en marzo o junio de 297 a. C. (año 3,0–3,25) y «Mandas» en septiembre de 292 a. C. (año 8,5), dentro de lo que pide P656.

## Impresiones como jugadora

1. **El prestigio y el rango van por caminos separados, y desde el parte no se entiende.** Pasé dos años con «Prestigio: 100 · Te escuchan», y tres con «Prestigio: 0 · Te escuchan» siendo un tirano. El número que se ve (prestigio) no mueve el rango; lo mueve la confianza media, que no se ve hasta el día que cambias de rango. Pido que la barra diga algo como «Prestigio: 100 · Te escuchan (confianza 58; «Te siguen» en 65)», o que el rango se explique en una línea de `ayuda`. La ayuda tampoco dice cómo se gana el prestigio.
2. **Mandar cuesta, pero el tirano no paga lo bastante pronto.** El coste en prestigio se nota: en una semana me quedé a 0 y ya no pude mandar más. Pero en tres años de tiranía no bajé a «Te oyen» ni salió la voz rival: la tiranía se frena sola por falta de prestigio, y el rango ni se inmuta. Encima, en cuanto dejas de abusar, recuperas 16–18 por estación. La voz rival, por tanto, no la vi en ninguna partida. @Roi: el R11 del 94 % es a 20 años; a escala de jugadora, en los 2–3 primeros años no hay ninguna amenaza visible.
3. **Arriba aburre.** Quien cuida llega a 100 de prestigio en un año y cinco meses y se queda ahí diez años, sin nada en qué gastarlo salvo algún «no». Con «Mandas», Imponer no apareció nunca en doce años (48 asambleas con propuestas): ninguna votación se pierde (es el R9e conocido, P658/P659). Se promete un poder que no llega. Echo de menos más gastos (zanjar, banquetes, repartos), un tope que diga «lo tienes a rebosar» y algún suceso que ponga a prueba el prestigio acumulado.

Lo que se oiría (nota de sonido para más adelante): el cambio de rango y la voz rival merecen un motivo propio, como un murmullo de la asamblea que sube o se apaga. Mandar, en cambio, debería sonar seco: pasos que se van sin una palabra.
