# Despensa v2 · criterios DV2–DV5 (22-12-2026)

Medido por Antía con `./build/release/sim/galsim_economy_criteria --despensa2 --comprobar` (rama `claude/despensa-v2`, con P1389 y P1390 de Roi ya en el núcleo: la raya C cerca de la siega sin el suelo de 14 días de J, y el ganado sin «menos de una cabeza entera»). Tandas: corta 100 partidas × 2 años, larga 20 × 20 y malos 50 × 3 (el segundo año, malo a la fuerza); la partida es la del texto (mando, conflictos de dentro, monte, trueque y despensa; sin órdenes). Cada día va a una de tres tandas de días (P1389): **castro asentado** (del día 730 de la partida en adelante, años normales), **fundación** (días 0–729, años normales) y **años malos o escasos** (el año agrícola no es normal). 62 s en release.

## En pocas palabras

| Criterio | Resultado | Objetivo | ¿Cumple? |
|---|---|---|---|
| DV2 · no parpadea | 0,10 cambios por casa, cosa y mes (comida 0,23); **máximo 10** (comida 10, simiente 9, ganado 4) | media ≤ 2; ninguna > 6 | **No** (la media sí) |
| DV3 · reparto sano | asentado: escasez 3,5 %, justo 7,3 %; fundación: 4,4 % y 25,2 %; peor mes (julio) 10,2 %; «sobra» algún otoño en 20 de 20 partidas largas | 5 / 20; 8 / 35; ≤ 20; ≥ 30 % | **Sí** |
| DV4 · la palabra y el trueque | quien da, en «para un año malo» o «sobra»: 81,5 %; quien pide, en escasez/justo/suficiente en lo que recibe: 97,6 % | 100 %; ≥ 90 % | **No** (ver abajo) |
| DV5 · el orden del riesgo | escasez → raciona, hambre o ayuda en 30 días 98,2 %; antes de la siega: justo 88,2 %, suficiente 27,2 %, año malo 3,2 %, sobra 0,2 % | ≥ 75; ≥ 60; ≤ 35; ≤ 5 | **Sí** |
| «Sobra» (sin juzgar, P1389) | 63 % de los casa-días del castro asentado; junio 80 %, julio 82 % | — | informe |

## Por qué no cumplen DV2 y DV4

- **DV2, los picos (máximo 10 en un mes):** la media está muy lejos del tope (0,10 frente a 2). Los picos son casas que **racionan (80 %) en el último mes antes de la siega**, cuando C = J (de 30 a 14 días de la siega no hay franja «justo por ahora»): la comida ronda J y salta de escasez a suficiente y vuelta. Hay dos causas de cuenta, no de la economía: (1) el suelo de lo sembrado, la leche y la carne se recalcula **cada 7 días** (caché de E1c, P1213), así que J baja día a día por la necesidad y sube de golpe al recalcular (diente de sierra); (2) las devoluciones semanales de deudas restan 20–40 kg de golpe a una casa que ya raciona. Con `histeresis` 0,10 (el arreglo del orden de §7.1) apenas mejora: máximo 9 (comida 8). Propuesta técnica (mía, sin cambiar diseño): recalcular el suelo cada día en los últimos 30 días antes de la siega, o descontar a diario la parte de leche ya pasada; coste por medir. **A Roi:** ¿vale con la media, o hay que cerrar los picos?
- **DV4, quien da:** la casa a la que se pide da desde «para un año malo» o «sobra» el 97,5 % (2,5 % desde suficiente: la cuenta del trueque usa su propia foto del nivel del ganado). Lo que baja la cifra es **quien pide**: en un trueque por falta de comida da cabezas por encima de `ganado_rojo` (50 %), y con hambre hasta la última (§17.2, P1139); o sea, da desde «suficiente» (33 %) a propósito. DV4 no tiene en cuenta esa excepción del trueque. **A Roi:** ¿DV4 se mide solo en la casa a la que se pide, o con el suelo de §17.2 de quien pide?
- **DV8 (adelanto, D2):** la despensa ya costaba unos 130 ns por persona-día antes de D2 (por encima de los 80 de P1213: lo añadieron D1 —la raya C con otro suelo— y E3b); la historia de D2 suma unos 20–25 ns. El banco va muy ruidoso en la nube; se mide bien en el PC.

## D2, la historia (DV7 y DV8)

- **DV7 · sobrevive a cargar: cumple.** Toda la memoria de la despensa (vista, colores, flecha, avisos, lo que se suele dar y la historia nueva) va en la partida guardada del texto (versión 5), fuera de la huella. Prueba `Despensa v2 D2: saved and loaded…`: tras cargar, la memoria es la misma byte a byte, las pantallas de la despensa dicen lo mismo y dos meses después también. CG1 (P1184) ya compara también la línea «Despensa: …».
- **DV8 · tamaño: no cumple.** La memoria ocupa unos 92 KB a los 20 años y 114 KB a los 50 (semilla 42, sin órdenes; objetivo ≤ 64 KB a los 20). Se guarda la historia en cientos de kcal y en 1/256 de cabeza, como diferencias con el día anterior. Lo que más ocupa son 35 días y 104 semanas de las 8 clases y las 4 rayas de cada casa, también de las casas que se acabaron en los dos últimos años. Para bajarlo, en este orden: la diaria a 31 días (lo que dice §7.1, poco efecto); la diaria solo con el total de comida, sin las clases (las clases, en la semanal); o el objetivo a 128 KB (la partida entera ocupa 1 MB a los 50 años).
- **DV8 · coste:** la historia suma unos 20–25 ns por persona-día; la despensa ya rondaba los 130 antes (objetivo 80). Hay que medirlo en el PC.

## Salida completa

```
Despensa v2 · DV2–DV5: corta 100 × 2 años, larga 20 × 20, malos 50 × 3 (el 2.º año malo) (62 s)

NO   DV2 no parpadea: cambios de estado por casa, cosa y mes 0.10 (≤ 2), máximo 10 (≤ 6); comida 0.23, máximo 10; máximo de la simiente 9 y del ganado 4
OK   DV3 reparto sano (casa-días de comida, años normales): castro asentado (desde el día 730) escasez 3.5 % (≤ 5), justo por ahora 7.3 % (≤ 20); fundación (días 0–729) escasez 4.4 % (≤ 8), justo por ahora 25.2 % (≤ 35); el peor mes, julio, escasez 10.2 % (≤ 20); «sobra» algún otoño en 20 de 20 partidas largas (100 %; ≥ 30 %)
                                           E     J     S     A     O   (% de casa-días)
    castro asentado (normales)           3.5   7.3   4.9  21.5  62.7   n = 992927
    fundación (normales)                4.4  25.2  16.8  34.4  19.1   n = 752252
    años malos o escasos (informe)      7.1  27.1  10.8  23.0  32.0   n = 666422
    «sobra» (sin juzgar, P1389): 63 % de los casa-días del castro asentado; en junio 80 % y en julio 82 %
    Ganado, castro asentado (informe; P1390, sin «sin hembra»):
    la especie peor de cada casa         6.3  24.2  43.2  22.6   3.6   n = 992927
    vacas                                0.5   6.6  49.1  33.0  10.7   n = 992927
    ovejas                               1.3  13.4  46.0  32.2   7.2   n = 992927
    cabras                               1.8  11.1  45.1  32.6   9.4   n = 992927
    cerdos                               5.6  18.5  36.8  27.9  11.2   n = 992927
    Por mes, castro asentado, años normales (E escasez · J justo por ahora · S suficiente · A para un año malo · O sobra):
    enero                                1.4   8.8   6.5  27.7  55.6   n = 85792
    febrero                              2.7   7.7   5.5  23.4  60.7   n = 77457
    marzo                                4.6   6.9   4.0  18.0  66.6   n = 85746
    abril                                7.0   5.7   3.0  13.0  71.2   n = 80235
    mayo                                 7.9   4.6   2.6   9.7  75.3   n = 82889
    junio                                8.8   2.8   2.3   6.1  80.0   n = 80232
    julio                                9.6   1.9   1.5   4.9  82.2   n = 82981
    agosto                               0.0   8.4   5.3  28.3  58.0   n = 82975
    septiembre                           0.0   7.4   5.5  25.2  61.9   n = 80248
    octubre                              0.1  12.7   7.0  34.9  45.3   n = 85682
    noviembre                            0.2  10.9   8.1  34.3  46.5   n = 82946
    diciembre                            0.5   9.5   7.6  31.5  50.8   n = 85744
    Por mes, fundación, años normales (E escasez · J justo por ahora · S suficiente · A para un año malo · O sobra):
    enero                                3.0  32.8  17.7  36.7   9.7   n = 61843
    febrero                              6.6  29.6  15.2  35.3  13.3   n = 55761
    marzo                                8.0  21.9  15.5  35.5  19.0   n = 62069
    abril                                5.4  14.5  19.8  41.7  18.6   n = 63792
    mayo                                 7.3  10.3  15.3  42.3  24.8   n = 65917
    junio                               10.0   4.5  11.3  35.1  39.2   n = 63660
    julio                               11.0   4.7   4.7  23.2  56.3   n = 65848
    agosto                               0.0  38.7  19.4  30.2  11.7   n = 65862
    septiembre                           0.1  34.6  19.6  31.1  14.7   n = 63694
    octubre                              0.1  41.4  20.5  31.9   6.1   n = 61975
    noviembre                            0.4  37.8  22.7  33.5   5.6   n = 59932
    diciembre                            1.1  34.3  20.6  37.0   7.0   n = 61899
    Por mes, años malos o escasos (E escasez · J justo por ahora · S suficiente · A para un año malo · O sobra):
    enero                                2.7  29.3  13.8  28.5  25.7   n = 57059
    febrero                              6.0  26.2  11.9  26.6  29.3   n = 51521
    marzo                                9.3  20.4  10.1  24.4  35.8   n = 56695
    abril                               11.0  16.0  10.3  24.2  38.5   n = 54437
    mayo                                14.1  12.1   8.6  22.2  43.1   n = 56263
    junio                               17.9   5.7   7.2  18.5  50.7   n = 54367
    julio                               19.2   5.4   3.8  13.1  58.5   n = 56186
    agosto                               1.1  55.8   7.5  16.2  19.4   n = 56169
    septiembre                           3.1  52.8   8.0  16.5  19.6   n = 54272
    octubre                              0.1  36.4  15.3  27.4  20.8   n = 57114
    noviembre                            0.3  33.7  17.0  28.4  20.6   n = 55246
    diciembre                            1.0  30.8  15.9  29.6  22.7   n = 57093
NO   DV4 la palabra y el trueque (2975 tratos; estados del día antes): quien da, en «para un año malo» o «sobra» 81.5 % (100 %); quien pide, en escasez, justo por ahora o suficiente en lo que recibe 97.6 % (≥ 90 %)
                                           E     J     S     A     O
    quien pide, en lo que da             0.1   1.1  33.4  57.3   8.1   n = 2974
    la otra casa, en lo que da           0.0   0.0   2.5  42.3  55.2   n = 2974
    quien pide, en lo que recibe         7.4  89.5   0.7   0.4   1.9   n = 2974
    la otra casa, en lo que recibe       0.1   0.3   8.9  27.8  62.9   n = 2974
    quien pide, lo que da (tras el trato)   4.7   7.9  54.2  28.3   4.9   n = 2974
    la otra, lo que da (tras el trato)   0.0   0.0   2.8  51.9  45.3   n = 2974
    (1 tratos sin casa el día antes)
OK   DV5 el orden del riesgo (años normales, una muestra por casa y semana; raciona, hambre o ayuda): escasez en 30 días 98.2 % (≥ 75 %); antes de la siega, justo por ahora 88.2 % (≥ 60 %), suficiente 27.2 % (≤ 35 %), para un año malo 3.2 % y sobra 0.2 % (≤ 5 %)
                                        en 30 días   a la siega
    escasez                             98.2 %  5311  98.9 %  5247
    justo por ahora                     32.7 % 27230  88.2 % 23130
    suficiente                          13.2 % 19825  27.2 % 16316
    para un año malo                    1.8 % 58374   3.2 % 47789
    sobra                                0.2 % 103251   0.2 % 96678
    años malos o escasos (informe):
    escasez                             95.6 %  6630  97.5 %  6409
    justo por ahora                     30.2 % 25495  92.9 % 21088
    suficiente                          12.8 % 10087  27.3 %  9020
    para un año malo                    1.9 % 21414   3.7 % 18807
    sobra                                0.5 % 30156   0.5 % 28591
     DV8 (informe) la despensa: 239 ns por persona-día (≤ 80; mídase en release)

No cumple todo.
```

Con `--corto 21` (raya C a 21 días): asentado 3,3 % y 7,6 %, fundación 3,9 % y 25,8 %, julio 9,8 %; DV2, DV4 y DV5 igual. No hace falta (P1389).
