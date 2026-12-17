# Demo · El mando: el «no» de un encargo y Mandar (El común, ADR 0062)

Lo que elegiste en la 27a: el mando se gana cuidando a las casas y se gasta al imponer. Ya se juega en el prototipo de texto.

## Cómo probarlo

```bash
cmake --preset debug && cmake --build --preset debug
./build/debug/sim/galsim_texto --guion sim/tests/guiones/mando.txt   # tres años y medio con un «no» mandado, ya jugados
./build/debug/sim/galsim_texto                                       # jugarlo tú
```

Dentro del juego:

- Arriba del parte sale la barra: **«Prestigio: 30 · Te escuchan (confianza 54; «Te siguen» en 65)»**. Empiezas con 30 de prestigio; el rango sale de la confianza media de las casas. Si el último cierre la bajó, o está a 10 puntos o menos del umbral de abajo, la barra también lo dice: «por debajo de 30, «Te oyen»» (P703).
- `encargo 43 explorar monte 3` le pide a Burnus que explore. Al día siguiente, si dice que no, debajo salen las tres salidas de la tarjeta: **Dejarlo · Pedírselo a otra casa · Mandar · 10**.
- `mandar 43` lo manda: va porque lo mandas, te cuesta 10 de prestigio («te quedarán 20») y su casa te escucha menos.
- Al cerrar cada estación, el parte nombra las casas que están bien (+2 cada una), cada casa que lo pasa mal con su motivo (−2) y las que ni suman ni restan, y da la confianza media frente a los umbrales.
- Si una casa queda **resentida** (confianza por debajo de 30), cada cierre lo dice con lo que le falta; si sigue así dos cierres, su cabeza pasa a ser la **voz rival** y cada cierre dice qué falta para que se calle (P702).
- Con «Mandas», tras perder una votación, el parte ofrece **Imponer · N** (`imponer <n.º>`).

## Lo que se ve (semilla 42, de verdad)

```
Prestigio: 30 · Te escuchan (confianza 54; «Te siguen» en 65)
  - 21 de marzo de 300 a. C.: Burnus [43] no va a explorar en el monte 3 días: «No lo veo» (aún no sabe si fiarse de ti: no le has llevado nada a la asamblea; esta vez no lo ve claro).
      Dejarlo · Pedírselo a otra casa: «encargo 7 explorar monte 3» (Reburrus) · Mandar · 10: «mandar 43» (mañana va porque lo mandas; su casa te escuchará menos)
> mandar 43
Orden 16 enviada: «Mandar un encargo rechazado (con prestigio)»; se resuelve mañana, antes del trabajo.
Te dijo: «No lo veo». Mañana irá porque lo mandas: 10 de prestigio (te quedarán 20), salvo que algo se lo impida (en cama, un niño de pecho).
> encargo 7 explorar monte 3
Prestigio: 20 · Te escuchan (confianza 54; «Te siguen» en 65)
  - 22 de marzo de 300 a. C.: Burnus [43] sale a explorar en el monte 3 días porque lo mandas (−10 de prestigio; su casa te escucha menos). Ayer te dijo: «No lo veo».
  - 22 de marzo de 300 a. C.: Reburrus [7] dice que sí: sale a explorar en el monte 3 días.
  ...
Prestigio: 34 · Te escuchan (confianza 53; «Te siguen» en 65; por debajo de 30, «Te oyen»)
  - 21 de junio de 300 a. C.: al cerrar la estación:
      7 casas bien (Reburrus, Alluquius, Vecius, Boutius, Camalus, Veroblius y Medamus; comen, duermen bajo techo, sin cargar de más ni mandadas): +14.
      Ni suman ni restan: Burnus (mandaste a su casa), Deocena (aún sin techo).
      Confianza media 53 (−1 desde la estación pasada): «Te escuchan»; «Te siguen» en 65; por debajo de 30, «Te oyen».
  ...
  - 21 de junio de 297 a. C.: las casas confían más en ti (confianza media 65): «Te siguen». Tu palabra pesa más: podrás zanjar las disputas entre casas con un arreglo, salvo que una no se fíe de ti.
```

### El tirano que se arrepiente (guion de la QA 2, `docs/qa/mando-qa2.md`)

Un año mandando a cuatro personas cada semana y luego cuidando:

```
  - 20 de marzo de 299 a. C.: al cerrar la estación:
      4 casas bien (Reburrus, Vecius, Boutius y Veroblius; …): +8.
      Casa de Alluquius: 6 encargos esta estación, por encima de la media: −2 de prestigio.
      …
      Prestigio: 0 (+8 −10, pero ya estás en 0).
      Confianza media 48 (−1 desde la estación pasada): «Te escuchan»; «Te siguen» en 65; por debajo de 30, «Te oyen».
      Casa de Alluquius: resentida contigo (confianza 27; se le pasa en 30, le faltan 3): sube 1 por cada estación que acaba bien (come, duerme bajo techo, sin cargarla ni mandarla).
  - 20 de marzo de 299 a. C.: la casa de Alluquius [18], resentida contigo, habla contra ti en la asamblea («Eso que lo diga Alluquius»).
Prestigio: 0 · Te escuchan (confianza 48; «Te siguen» en 65; por debajo de 30, «Te oyen») · voz rival: Alluquius (resentida, habla contra ti en la asamblea)
  …
  - 21 de junio de 297 a. C.: Alluquius sigue siendo la voz rival (resentida, habla contra ti en la asamblea): se calla tras 2 estaciones seguidas sin ninguna casa resentida y fuera de «Te oyen»; llevas una.
  - 22 de septiembre de 297 a. C.: Alluquius ya no habla contra ti en la asamblea.
```

## En qué fijarte

- **El precio depende de la casa:** de 5 (una casa que confía mucho en ti) a 15 (una que no), +3 si su razón era de peso («ya dimos bastante», la siega). A quien está en cama o con un niño de pecho no se le manda.
- **Cuidar a las casas da libertad:** con las casas bien ganas unos 53 de prestigio al año, para mandar unas 5 veces (R9). Un tirano que manda cada «no» se queda sin prestigio, las casas dejan de escucharle y en 100 de cada 100 partidas de 20 años aparece una **voz rival** (R11). Puede nacer de dos maneras, y el parte dice cuál: porque ninguna casa te escucha ya («Te oyen»: habla por las casas) o porque una casa sigue resentida dos cierres seguidos (habla contra ti en la asamblea, aunque el rango no baje).
- **Con qué palabras:** si mandas a una casa, el cierre lo dice («mandaste a su casa», «… dos veces»), también cuando ya está mal por otro motivo; «por encima de la media» es la regla del reparto de encargos.
- **El rango no sube el primer año:** las casas llegan con la confianza de antes (unos 55); el rango se gana. Cuidándolas, «Te siguen» (65) llega hacia el 3.º–5.º año y «Mandas» (85) hacia el 7.º–11.º (P656, provisional).

## Qué es histórico y qué no

- Que la voz de alguien pese porque sirve a las casas es una **reconstrucción** (Tácito, *Germania* 11, por analogía; Estrabón solo habla de «edad y rango»). «Mandar» es insistir con tu crédito, no una orden con fuerza de ley.
- Zanjar es un arreglo que las casas aceptan por respeto, no un juicio; una casa que no se fía puede negarse.
- «Mandas» e Imponer son **licencia creativa**: no hay fuentes de un poder así en un castro hacia el 300 a. C. El códice lo explicará.

## Lo que aún no está

- Que la voz rival proponga en la asamblea o se lleve casas (Roi lo diseña).
- Las otras formas de ganar prestigio (mediar, defender, banquetes, repartos): llegan con los conflictos y la guerra. Zanjar ya tiene preparado el gasto.
