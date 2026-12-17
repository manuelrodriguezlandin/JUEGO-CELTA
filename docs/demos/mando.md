# Demo · El mando: el «no» de un encargo y Mandar (El común, ADR 0062)

Lo que elegiste en la 27a: el mando se gana cuidando a las casas y se gasta al imponer. Ya se juega en el prototipo de texto.

## Cómo probarlo

```bash
cmake --preset debug && cmake --build --preset debug
./build/debug/sim/galsim_texto --guion sim/tests/guiones/mando.txt   # tres años y medio con un «no» mandado, ya jugados
./build/debug/sim/galsim_texto                                       # jugarlo tú
```

Dentro del juego:

- Arriba del parte sale **«Prestigio: 30 · Te escuchan»**. Empiezas con 30.
- `encargo 43 explorar monte 3` le pide a Burnus que explore. Al día siguiente, si dice que no, debajo salen las tres salidas de la tarjeta: **Dejarlo · Pedírselo a otra casa · Mandar · 10**.
- `mandar 43` lo manda: va porque lo mandas, te cuesta 10 de prestigio y su casa te escucha menos.
- Al cerrar cada estación, el parte dice cuántas casas están bien (+2 cada una) y cuántas lo pasan mal (−2), y si cambia el rango.
- Con «Mandas», tras perder una votación, el parte ofrece **Imponer · N** (`imponer <n.º>`).

## Lo que se ve (semilla 42, de verdad)

```
Prestigio: 30 · Te escuchan
  - 21 de marzo de 300 a. C.: Burnus [43] no va a explorar en el monte 3 días: «No lo veo» (aún no sabe si fiarse de ti: no le has llevado nada a la asamblea; esta vez no lo ve claro).
      Dejarlo · Pedírselo a otra casa: «encargo 7 explorar monte 3» (Reburrus) · Mandar · 10: «mandar 43» (mañana va porque lo mandas; su casa te escuchará menos)
> mandar 43
Orden 16 enviada: «Mandar un encargo rechazado (con prestigio)»; se resuelve mañana, antes del trabajo.
Mañana irá porque lo mandas: 10 de prestigio (tienes 30), salvo que algo se lo impida (en cama, un niño de pecho).
> encargo 7 explorar monte 3
Prestigio: 20 · Te escuchan
  - 22 de marzo de 300 a. C.: Burnus [43] sale a explorar en el monte 3 días porque lo mandas (−10 de prestigio; su casa te escucha menos). Ayer te dijo: «No lo veo».
  - 22 de marzo de 300 a. C.: Reburrus [7] dice que sí: sale a explorar en el monte 3 días.
  ...
Prestigio: 36 · Te escuchan
  - 21 de junio de 300 a. C.: al cerrar la estación, 8 casas están bien (comen, duermen bajo techo, sin cargar de más): +16 de prestigio.
  ...
  - 21 de junio de 297 a. C.: las casas confían más en ti (confianza media 65): «Te siguen». Tu palabra pesa más: podrás zanjar las disputas entre casas con un arreglo, salvo que una no se fíe de ti.
```

## En qué fijarte

- **El precio depende de la casa:** de 5 (una casa que confía mucho en ti) a 15 (una que no), +3 si su razón era de peso («ya dimos bastante», la siega). A quien está en cama o con un niño de pecho no se le manda.
- **Cuidar a las casas da libertad:** con las casas bien ganas unos 53 de prestigio al año, para mandar unas 5 veces (R9). Un tirano que manda cada «no» se queda sin prestigio, las casas dejan de escucharle y en 72 de cada 100 partidas de 20 años aparece una **voz rival** que habla por ellas (R11).
- **El rango no sube el primer año:** las casas llegan con la confianza de antes (unos 55); el rango se gana. Cuidándolas, «Te siguen» (65) llega hacia el 3.º–5.º año y «Mandas» (85) hacia el 7.º–11.º (P656, provisional).

## Qué es histórico y qué no

- Que la voz de alguien pese porque sirve a las casas es una **reconstrucción** (Tácito, *Germania* 11, por analogía; Estrabón solo habla de «edad y rango»). «Mandar» es insistir con tu crédito, no una orden con fuerza de ley.
- Zanjar es un arreglo que las casas aceptan por respeto, no un juicio; una casa que no se fía puede negarse.
- «Mandas» e Imponer son **licencia creativa**: no hay fuentes de un poder así en un castro hacia el 300 a. C. El códice lo explicará.

## Lo que aún no está

- Que la voz rival proponga en la asamblea o se lleve casas (Roi lo diseña).
- Las otras formas de ganar prestigio (mediar, defender, banquetes, repartos): llegan con los conflictos y la guerra. Zanjar ya tiene preparado el gasto.
