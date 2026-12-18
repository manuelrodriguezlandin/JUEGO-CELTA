# 0067 · Reposición estacionaria del ganado de la comida (H1.5)

- **Estado:** aceptado (17-12-2026). Arreglo de código: la regla ya estaba decidida (P123, «reposición estacionaria por partos»; nota de `comida.json`: «el rebaño se repone cada año con lo que se sacrifica por defecto»).
- **Base:** ADR 0031 (comida mínima), P123, criterio H1.5 de ESTADO.md («el rebaño no se dispara ni se extingue sin causa en 50 años»).

## 1. El fallo

La comida (`FoodSystem`) lleva el ganado como cabezas esperadas por casa. El 1 de marzo los partos sumaban `sacrificio_anual` (s) del rebaño y en otoño la selección (y el 20 de noviembre la matanza del cerdo) quitaba s del rebaño que encontraba, **partos incluidos**. Cada año quedaba (1 + s)(1 − s) = 1 − s²:

| Especie | s | Factor al año | A 20 años | A 50 años |
|---|---|---|---|---|
| Vacas | 0,15 | 0,9775 | 63 % | 32 % |
| Ovejas y cabras | 0,30 | 0,91 | 15 % | 1 % |
| Cerdos | 0,60 | 0,64 | 0 % | 0 % |

Medido con `galsim_herd_criteria` (100 partidas): ×0,9775, ×0,91 y ×0,64 exactos en los días de partos y selección. No depende de las necesidades, las zonas ni las obras (igual con las tres apagadas): viene de 0031.

## 2. El arreglo

Los partos suman s / (1 − s) del rebaño, de modo que la selección por defecto (s del rebaño de otoño) lo deja como estaba: (1 + s / (1 − s)) (1 − s) = 1. Se mantiene el sentido de `sacrificio_anual` («parte del rebaño que se sacrifica al año») y de la norma 109 (±10 puntos sobre ese sacrificio). Con s = 1 no hay reposición (el rebaño entero se sacrifica). El primer año, la carne de la selección cambia poco (vacas +2 %, ovejas y cabras +10 %) y la del cerdo sube (+56 %: un cerdo deja 1,5 crías al año, en vez de 0,6).

## 3. Cifras (100 partidas de la fundación, peso: vacas ×3, ovejas, cabras y cerdos ×1)

| | A 20 años | A 50 años | La peor partida a 50 |
|---|---|---|---|
| Antes | 31 % | 10 % | 6 % |
| Después | 90 % | 72 % | 33 % |

Lo que aún baja tiene causa y queda contado: lo que se llevan los que mueren **sin heredero** en el castro (−19,8 % a 50 años; el 95 % son personas que vivían solas en su casa) y los que **se van** sin pariente que herede (−5,5 %). Quién hereda el ganado de quien vive solo, y si quien llega casándose trae animales, son reglas nuevas: van a Roi (tablón).

## 4. Criterio nuevo

`galsim_herd_criteria --semillas 100 --anios 50 --comprobar` (3,5 min): **G1** reposición sin causa (cada especie ×1 ± 0,5 % al año en los días de partos y selección sin muertes ni mudanzas; nada cambia los demás días), **G2** sin extinción (ninguna partida por debajo del 25 % de su rebaño de partida y media ≥ 50 %), **G3** sin explosión (ninguna por encima del 200 %). Antes: G1 y G2 fallaban; después, cumplen los tres.

## 5. Huellas de oro

Cambian todas las fundaciones con comida: la de oro (0x5CB7326155FAAA33 → 0x241475C8A87710B4), la de sin zonas, la de sin construcción, la de sin necesidades y la de sin habilidades (`test_golden`, `test_construction`, `test_needs`, `test_skills`). La de sin agenda ni comida no cambia.

## 6. El rebaño de la casa: P692–P694 programadas (17-12, noche)

Las tres reglas de Roi (`diseno/economia.md` §7.4), tal cual, en la comida:

- **Herencia (P692).** Sin la cadena de siempre (pareja, madre, padre, hijo o hermano en el castro), la parte va al pariente vivo del castro más cercano por `kinship` (suma de generaciones ≤ 4; si empatan, la casa con menos cabezas por boca, vacas ×3, y luego el id menor); sin pariente, a la casa con menos cabezas por boca (empate: el id de la casa, su miembro menor). Vale para muertes y para quien se va: lo que no se lleva se queda en el castro. Solo se pierde si el castro queda vacío.
- **Dote (P693).** Quien se va con pareja (`kUnion`) lleva `dote_ganado` (0,15) del rebaño de la casa que deja, especie a especie, sin pasar de su parte; la casa que deja es la del último día (`Share::house`, estado nuevo). Quien llega casándose desde un castro sin comida trae 0,15 del rebaño de la casa media (cabezas del castro entre las casas del día anterior). Si el destino tuviera comida, la dote viaja con la persona.
- **Rehacerse (P694).** Nivel del castro = cabezas de cada especie por unidad de consumo el día de la fundación (`CastroFood::level`; la fundación es en primavera, con los partos hechos, y la selección compara el rebaño de antes de sacrificar, así que las dos medidas son del mismo momento del ciclo). En la selección de otoño y la matanza del cerdo, una casa por debajo de `umbral_rehacer_rebano` (0,9) sacrifica 1 − (1 + g)(1 − s), con `crecimiento_maximo` g por especie (0,033 · 0,056 · 0,20 · 0,50) y la norma 109 sumada, nunca por debajo de 0. Si comió menos de su necesidad algún día de los últimos `dias_falta_rebano` (30), sacrifica como siempre (`Share::last_short_meal`, estado nuevo).
- **Lo que se ve:** sucesos 73 `kHerdInherited`, 74 `kHerdDowry` y 75 `kHerdRebuild` (76–79 reservados) y sus líneas del parte con los textos de Iria. `HouseFood::rebuilding` marca las especies «rehaciéndose» para la ficha de casa (el texto aún no tiene ficha de ganado).
- **Guardar:** sección 2 al final del bloque de la comida (cuentas silvestres, nivel, libro `HerdLedger` y, por persona, `last_short_meal` y `house`). Un bloque de antes carga; sin nivel, nadie se rehace.
- **Coste:** comida 166–168 ns por persona-día antes, 171–184 después (`galsim_bench --fundacion --perfil`, con otras tareas en la máquina); tope 600.

### 6.1 Cifras (`galsim_herd_criteria --semillas 100 --anios 50 --comprobar`, 10 min)

| | Cifra | |
|---|---|---|
| G1 reposición en las casas en su nivel | ×1,0000 las cuatro especies; otros días 0,00 % | cumple |
| G2 sin extinción | media 182 % del rebaño de partida; la peor 110 % | cumple |
| G3 sin explosión (por boca) | la mayor 218 % del nivel (en cabezas, la mayor 288 %) | **no cumple** |
| G4 ninguna cabeza sale con un muerto | 0 cabezas; los días con muertes cambian 0,00 % | cumple |
| G5 bodas | neto medio −1,9 % (salen 15,6 %, entran 13,4 %); la partida que más pierde, −26,4 % | **no cumple** (la peor) |
| G6 rehacerse tras quitar un tercio | al 90 %: vacas nunca en 15 años (66 → 80 %), ovejas 11 años, cabras 2, cerdos 1; ninguna casa por encima de g | **no cumple** (vacas y ovejas) |
| G7 con vecinos | media 92 %, la peor 33 % (por boca, 67 %) | cumple |
| G8 sin vecinos, por boca | 134 % del nivel | **no cumple** (pide 80–130 %) |
| W1 y W2 a 50 años (`galsim_conflict_criteria --anios 50`) | cercanos juntos 0,358, pero Castroloureiro 0,078 (< 0,08); fuera 0,414; W2 ×0,40 | W1 comarca **no cumple**, como antes (ADR 0067 §3) |

Herencias a 50 años: 12,3 % del rebaño de partida a parientes y 18,2 % a la casa más pobre. La excepción del hambre **no salta nunca** (0 % de las decisiones): en septiembre–noviembre ninguna casa come menos de lo que necesita.

**Por qué G3 y G8 no cumplen: el trinquete.** Una casa por debajo del 90 % crece, pero una por encima nunca baja. Las casas recibieron el ganado de partida **por casa** (`ganado_inicial`), no por boca, así que desde el primer día las grandes están por debajo del nivel del castro y las pequeñas por encima. Después, cada muerte deja las cabezas y se lleva la boca (la casa sube), y cada nacimiento añade una boca sin cabezas (la casa baja y se rehace). El castro sube solo: 134 % por boca a 50 años. G6 tampoco cabe en las vacas por aritmética: con g = 3,3 % y un castro joven que crece ≈ 1 % al año, ir del 66 % al 90 % pide unos 12 años en el mejor caso, y las casas ricas, que no se rehacen, frenan la media.

### 6.2 Dos propuestas medidas para Roi (no son reglas; ganchos de prueba de la herramienta)

| (100 partidas, 50 años) | G3 | G5 peor | G6 vacas · ovejas | G7 media · peor | G8 |
|---|---|---|---|---|---|
| Reglas de Roi | 218 % ✗ | −26,4 % ✗ | nunca · 11 ✗ | 92 % · 33 % ✓ | 134 % ✗ |
| `--por-castro`: decide el nivel **del castro** (todas las casas se rehacen mientras el castro está por debajo del 90 %) | 194 % ✓ | −20,1 % ✗ | nunca (85 % a 15 años) · 10 ✗ | 94 % · 33 % ✓ | 108 % ✓ |
| `--techo 110`: además, por encima del 110 % la casa se come el excedente en la selección (biblia §7.1: «las casas sacrifican el excedente») | 107 % ✓ | −19,9 % ✗ | — | 68 % · 16 % ✗ | 95 % ✓ |

G5 y G6 piden además ajustar el criterio: el neto de bodas se mide sobre el rebaño de partida, que en 50 años casi se dobla, y G6 de las vacas no cabe con g = 3,3 % y la población creciendo.

**Decisión de Roi (17-12, provisionales P704 y P705).** Ni (a) sola ni (b): **(a) con un techo del castro**. El nivel se mira en todo el castro; por debajo del 90 % se rehacen todas las casas (salvo la que pasó hambre); por encima del 120 % (`umbral_excedente_rebano`) todas sacrifican la misma tasa, la que deja al castro en el 120 % tras la selección; entre medias, como siempre. Medido con 30 partidas y 50 años: (a) sola da G1 ×1,0000, G3 194 % la mayor, G7 media 94 % y la peor 38 %, G8 113 %; el techo **por casa** sobre (a) se descarta (`--techo 130`: G7 la peor 23 %, G1 ×0,98; `--techo 150`: G7 la peor 18 %). El techo del castro está sin medir: con vecinos el castro no pasa del 89 % por boca, así que no debería tocar G7. Criterios nuevos (P705): **G5** mide cada dote sobre el rebaño del castro ese día (media entre −5 % y +5 %; ninguna pierde más del 20 % en 50 años); **G6** con 25 años de partida: medio camino al 90 % en ≤ 11/6/2/1 años (vacas, ovejas, cabras y cerdos), el 90 % en ≤ 20/12/3/2 y ninguna casa por encima de g + 0,5 puntos. **G1** se mide en los años en que el castro está entre el 90 % y el 120 %.

### 6.3 Huellas de oro

Cambian todas las fundaciones con comida (estado nuevo de la comida y, desde el primer otoño, las casas que se rehacen comen menos carne): la de oro 0x241475C8A87710B4 → 0x1A5620B325932EBB; sin zonas 0xBEED1CE678C399A8 → 0xD7E0A0E22FCC5C82; sin construcción 0x06BAEB463B469BA7 → 0x5301D865E33046F3; sin necesidades 0x0F18D0AE11323182 → 0xE2B512D1A881634A; sin habilidades 0x7BA6DEBE57506372 → 0x7F3950D0F2DE2CFE. La de sin agenda ni comida no cambia.

**P704 (17-12).** Vuelven a cambiar todas las fundaciones con comida: ahora decide el castro (todas sus casas se rehacen a la vez, o sacrifican la sobra por encima del 120 %), así que cambian la carne y los rebaños desde el primer otoño, y el parte lleva una línea por castro y especie (sucesos 75 con sujeto 0 y 76 nuevo). La de oro 0x1A5620B325932EBB → 0xB93807FB362F36D5; sin zonas 0xD7E0A0E22FCC5C82 → 0x058583772C68FBE4; sin construcción 0x5301D865E33046F3 → 0x98DA564D590617B8; sin necesidades 0xE2B512D1A881634A → 0x26E09CCDF74F1560; sin habilidades 0x7F3950D0F2DE2CFE → 0xB2438BF7F90B26AB. La de sin agenda ni comida no cambia.

### 6.4 P704 y P705 programadas (18-12)

- **Regla.** En la selección de otoño y la matanza del cerdo, la comida suma las cabezas y las unidades de consumo de todas las casas del castro. Por debajo de `umbral_rehacer_rebano` (0,9) del nivel, todas las casas sacrifican 1 − (1 + g)(1 − s), salvo la que pasó hambre en los últimos 30 días. Por encima de `umbral_excedente_rebano` (1,20, parámetro nuevo en `comida.json` y en el validador), todas sacrifican 1 − (1,20 · nivel · unidades / cabezas)(1 − s): el castro queda en el 120 % × (1 − s) tras la selección y vuelve al 120 % con los partos de la primavera, porque el nivel se mide después de ellos. Entre medias, como siempre. La norma 109 se suma en los tres casos. Las pruebas `--techo` y `--por-castro` desaparecen de la herramienta.
- **Lo que se ve.** Suceso 75 con sujeto 0 (el castro; las especies que guarda) y 76 `kHerdSurplus` nuevo (sujeto 0; las especies que sobran); la casa con hambre sigue con su propia línea 75. El parte: «este otoño el castro guarda las terneras: hay pocas vacas para tanta gente» y «sobran cerdos: este otoño se sacrifica más, habrá más carne», una por especie. `HouseFood::rebuilding` y `surplus` son del castro (iguales en todas sus casas) para la ficha.
- **Coste.** La comida mide 180–188 ns por persona-día (171–184 antes; tope 600). La suma del castro solo se hace los dos días de sacrificio del año.

| (`galsim_herd_criteria --semillas 100 --anios 50`) | Cifra | |
|---|---|---|
| G1, en los otoños con el castro entre el 90 y el 120 % | ×1,0000 las cuatro especies | cumple |
| G2 | media 142 % del de partida; la peor 56 % | cumple |
| G3, por boca | la mayor 122 % (218 % con las reglas de la casa) | cumple |
| G4 | 0 cabezas | cumple |
| G5, cada dote sobre el rebaño del castro ese día | media +0,5 %; la partida que más pierde +24,7 % | **no cumple** (la peor; igual sin techo) |
| G6, 25 años | medio camino: vacas 8, ovejas 2, cabras 1, cerdos 0 años; al 90 %: 19, 10, 2 y 1; ninguna casa por encima de g | cumple (vacas con un año de margen) |
| G7, con vecinos | media 92 %; la peor 24 % | **no cumple** (la peor; sin techo, 33 %) |
| G8, por boca | 102 % del nivel | cumple |
| W1 y W2 a 50 años | cercanos juntos 0,358, Castroloureiro 0,078; W2 ×0,40 | W1 comarca no cumple, como antes (las mismas cifras) |

Otoños del castro (sin vecinos): se rehace en el 21 % de las vacas, el 13 % de las ovejas, el 5 % de las cabras y el 3 % de los cerdos; sobra en el 2 %, 2 %, 4 % y 12 %. Con vecinos, se rehace en el 94 % de las vacas y el 47 % de las ovejas. La excepción del hambre sigue sin saltar casi nunca (0,2 % de las decisiones, solo con vecinos).

**Lo que queda para Roi.** (1) G7: el techo baja la peor partida con vecinos del 33 % al 24 % (con `umbral_excedente_rebano` 3, que lo apaga, vuelve al 33 % y cumple). Lo más probable, sin medir por especie, es que el techo corte los cerdos y las cabras que compensaban en el peso las vacas robadas. (2) G5: la peor partida pierde el 24,7 % con techo y sin él; es la regla de la dote, no el techo. (3) Los cerdos rebotan: con g = 0,5, un castro que se rehace con el 85 % pasa al 128 % al año siguiente, y el parte dice «pocos cerdos» un otoño y «sobran cerdos» el siguiente (visto en las semillas 1, 2 y 3 del texto). Arreglarlo sería limitar el rehacerse al 120 %: es diseño.

### 6.5 Decisión de Roi sobre lo que quedaba (18-12, provisionales P706–P708)

Medido con la herramienta copiada al scratchpad (detalle por partida y especie; 100 partidas de 50 años, con y sin `umbral_excedente_rebano` 3), sin tocar el código de la rama.

| Por boca, sobre el nivel, a 50 años con vecinos | Vacas | Ovejas | Cabras | Cerdos |
|---|---|---|---|---|
| Con techo: media · la peor · partidas < 25 % | 31 % · 12 % · 34 | 81 % · 18 % · 4 | 98 % · 33 % · 0 | 108 % · 88 % · 0 |
| Sin techo | 31 % · 12 % · 33 | 82 % · 17 % · 4 | 98 % · 33 % · 0 | 127 % · 93 % · 0 |

- **G7 (P706).** El techo no hace daño: solo quita la sobra de cerdos que tapaba en el peso a las vacas robadas (semilla 8, sin techo: cerdos al 261 % por boca, vacas al 13 %). El techo se queda y **G7 pasa a medirse por especie y por boca** (media ≥ 50 %, ninguna < 25 %). Así medido **no cumple en las vacas** (y en la peor de las ovejas), con techo o sin él: con los robos de hoy y sin nadie que defienda, el vacuno de 93 partidas de 100 acaba por debajo de la mitad de su nivel. No es de la regla del rebaño (g = 3,3 % es la biblia): es la frecuencia o el botín de los robos, o lo que podrá hacer quien juega (guardar el ganado, devolver el golpe). Queda para C1 con W1 y W2.
- **G5 (P707).** La dote se queda en el 15 %. Las 5 partidas que más pierden por bodas (24,7 · 17,2 · 16,5 · 14,9 · 14,4 %) acaban por boca al 115 · 110 · 118 · 118 · 105 % del nivel: se van cabezas y también bocas, y el castro se rehace. G5 pasa a ser: media entre −5 % y +5 % y **esas 5 partidas acaban con ≥ 90 % del nivel por boca**.
- **Rebote (P708).** Rehacerse llega **hasta el nivel (100 %)** y no más: se sacrifica la mayor de las dos tasas, la de crecer g y la que deja al castro en el 100 % tras los partos. Sin medir. Criterio nuevo **G9**: ningún castro pasa en una especie de «se rehace» a «sobra» en el otoño siguiente.

### 6.6 P706–P708 programadas (Antía, 18-12)

- **Regla (P708).** El castro por debajo del 90 % sacrifica, en cada casa, la mayor de 1 − (1 + g)(1 − s) y 1 − (nivel · unidades / cabezas)(1 − s) (la cuenta del techo con 1,00, que tras los partos lo deja en el 100 %); la 109 se suma y la tasa se acota en [0, 1]. Sin parámetro nuevo en `comida.json`. La casa que pasó hambre sigue sacrificando s.
- **Criterios.** G7 por especie y por boca (P706), G5 con las 5 partidas que más pierden juzgadas por cómo acaban (P707) y G9 nuevo: casos de «se rehace» → «sobra» en el otoño siguiente, por castro y especie, en los tres juegos de partidas.
- **Medido** (`galsim_herd_criteria --semillas 100 --anios 50 --comprobar`): G1 ×1,0000 las cuatro especies; G2 (la peor 56 %); G3 (la mayor 122 %); G4 0; G5 media +0,6 %, las 5 que más pierden (24,7 · 17,2 · 16,5 · 14,9 · 14,4 %) acaban al 115 · 110 · 118 · 118 · 105 %; G6 vacas 8 y 19 años (≤ 11 y ≤ 20), ovejas 2 y 10, cabras 1 y 2, cerdos 0 y 1; G8 101 %; **G9 0 casos** en los tres juegos (los cerdos pasan de «sobra» en el 12 % de los otoños al 3 %). **G7 no cumple, como se esperaba:** con vecinos, por boca al final, vacas media 30 %, la peor 9 % (38 partidas < 25 %); ovejas 79 %, la peor 20 % (3); cabras 95 % y 57 %; cerdos 103 % y 91 %. La herramienta sale con código 1 solo por G7 (vacas y ovejas): queda para C1.
- **Huellas.** Cambian las de las fundaciones con comida en las que un castro se rehace y su g lo pasaría del nivel: `test_construction.cpp` 0x98DA564D590617B8 → 0xF0488C9BCC548222, `test_needs.cpp` 0x26E09CCDF74F1560 → 0xFE8BB42E59B606F8, `test_skills.cpp` 0xB2438BF7F90B26AB → 0xD0C9F38F8AB02E5C. `test_golden.cpp` y las del texto no cambian.

## 7. Tras la QA 1 (Uxía, `qa/ganado-qa1.md`; decisión de Roi, 18-12, provisionales P740–P747)

La QA no encontró fallos de la regla: las líneas salen el día que toca y el 90 % cuadra al decimal. El problema es que **el ganado habla sin enseñar nada**. Todo lo que sigue es cómo se cuenta; la única pieza de núcleo es una lectura sin estado y el suceso 73 en la herencia de siempre.

| Hallazgo | Decisión | Qué nota quien juega |
|---|---|---|
| G1 (alta) | **P740.** Orden `ganado` (ficha de ganado del texto, modelo de la de la maqueta), línea en `gente`, cifras exactas en `--pruebas`. Cabezas enteras, nunca kilos (37a de 0066). Estado en palabras con los umbrales de P704. Una lectura de solo lectura en la comida, `FoodSystem::herd_view(mundo, castro)`, con la misma cuenta que la selección (una sola definición para la ficha, la asamblea y el parte) | Puede comprobar «pocas vacas»: 16 vacas, pocas para tanta gente, se rehace |
| G2 (alta) | **P741.** El suceso del castro lleva la 109 en vigor y si la tasa queda por encima de la de siempre; cinco frases según el caso. La regla de P704 no cambia | Vota «Sacrificar más» y el parte le dice que se sacrifica más y que el rebaño no se rehace este año: la asamblea sirvió, y ve el coste |
| G3 (media) | **P742.** Toda muerte con alguna cabeza entera dice adónde va, pegado a su línea. Suceso 73 también en la cadena (un `how` nuevo); cambian huellas de fundaciones con comida | Ve que la viuda se queda las vacas: la herencia es lo normal, no un caso raro |
| G4 (media) | **P743.** `[id]` en todas las personas del ganado; «medio hermana» cuando lo es | Puede seguir una herencia entre tres Mantias |
| G5 (media) | **P744.** Una línea por día de sacrificio con todas las especies y las cabezas que quedan; corta si repite lo del año anterior (leído del registro, sin estado). Nunca muda | Una línea por otoño, y la segunda vez le dice «otro otoño guardando crías» |
| G6 (media) | **P745.** La propuesta `ganado_invierno` (y `sondear`) lleva el estado y lo que trae cada opción. Criterio **G10**: coincide con el 15-X en ≥ 95 % de los otoños | Vota sabiendo lo que hay, como las casas |
| G7, G8 (bajas) | **P746.** Salida y herencia del mismo día en una línea: adónde, con quién, qué lleva (o «sin llevarse ganado») y a quién queda lo demás | Ninguna pregunta sin respuesta en una boda |
| G9 (baja) | **P747.** Espera a Iria (¿los niños tienen parte o el ganado es de la casa?). Nada cambia mientras tanto; solo «medio hermana» (P743) | — |
| G10 (info) | Nada: con castros que crecen, «sobran» casi no sale en las primeras décadas y es lo esperado (P704). P744 evita que el castro que mengua repita «sobran» 25 años | — |

**Para la maqueta (@Xoán):** la ficha de ganado es la orden `ganado` con dibujo: por especie, icono, cabezas, la palabra de estado, una flecha «rehaciéndose» o «sobra» del castro, la fecha del próximo sacrificio y la norma 109 en vigor; debajo, las casas. Y Uxía apunta el 15-X y el 20-XI como sucesos que suenan.

## 8. P740–P747 programadas (Antía, 18-12)

- **Una sola cuenta (P740).** Lo que decide el castro el día de sacrificio sale de `plan_castro_herd` (`food.cpp`), que usan la selección, la matanza y la lectura nueva `FoodSystem::herd_view(mundo, castro)`: cabezas del castro y de cada casa, unidades, nivel, % por boca, rehaciéndose y sobra, tasa prevista con la 109 (y sin ella), fecha del próximo sacrificio y la casa que pasa falta. Solo se calcula cuando se pide (O(personas)). En el texto: orden **`ganado`** (ficha), línea «Ganado: …» arriba del castro en `gente` y las cabezas en la cabecera de cada casa, y con `--pruebas` las cifras exactas (en `ganado` y `gente`). Código del texto nuevo en `herd_text.cpp`.
- **Suceso del castro (P741, P744).** El valor de los sucesos 75 y 76 con sujeto 0 pasa a `herd_value::castro_day`: especies (bits 0–3, como antes), especies cuya tasa con la 109 queda por encima de s (4–7), marca de detalle (12), la 109 en puntos + 128 (16–23) y las cabezas enteras que quedan de cada especie (10 bits por especie desde el 24, tope 1023). Los de antes no llevan la marca y el texto los trata como sin norma. El parte junta los dos en **una línea por día** con las frases (a)–(e) de P741 y, si el castro hace lo mismo que el año anterior ese día (mismas especies, sentido, 109 y especies por encima de s, leído del registro), la corta («otro otoño guardando crías de vacas y ovejas: el rebaño aún no se ha rehecho (quedan …; más en «ganado»)»).
- **Asamblea (P745).** Bajo `ganado_invierno` en el menú y en `sondear`: el estado y lo que trae cada opción (de `herd_view`; las opciones y sus puntos salen de `asamblea.json`).
- **Herencia (P742, P747).** La comida anota el 73 también en la cadena de siempre (`herd_value::kToFamily`, más `kSameHouse` si el heredero vivía en la misma casa), desde una cabeza entera. P747 (Iria, `residencia-y-herencia.md` §4.6): la parte de un niño nunca se anota; si muere sin cadena, va a quien quede de su casa; si se va con su madre o su padre, su parte se suma a la de ese progenitor antes de aplicar su regla (dote y resto). **«Niño» = menor de `adult_age` (16), no de `work_age` (6):** el caso de la QA era un niño de 7 años, que con `work_age` seguiría saliendo, y la tabla de Iria dice «menor de la edad de unirse». Es una línea en `settle_departures` si Roi o Iria prefieren otra edad. La familia que se muda entera con su ganado (P729) llegará con la 3b.
- **Líneas (P743, P746).** Toda persona de las líneas del ganado va con su número; la cabeza de la casa que recibe es la de la asamblea. «Hermana de padre» o «de madre» si solo comparten uno (`kin_word`); «su mujer» o «su marido» si hereda la pareja. La salida y la herencia del mismo día y persona van en una línea con el destino del `kMove`.
- **Huellas.** Cambian las de las fundaciones con comida, a propósito: el suceso 73 de la herencia de siempre y el nuevo valor de los 75/76 entran en el registro, y la parte del niño que se va con su madre ahora se va con ella. La de oro 0xB93807FB362F36D5 → 0x76CE1B238171D744; sin zonas 0x058583772C68FBE4 → 0x0CAF4C0C4B15555C; sin construcción 0xF0488C9BCC548222 → 0xA952EA4D831D9F75; sin necesidades 0xFE8BB42E59B606F8 → 0x0ACC0D7D1BF839A3; sin habilidades 0xD0C9F38F8AB02E5C → 0xE595384D8CAB2ACF. Ninguna prueba del texto fija una huella (comparan repetición contra partida seguida).
- **Criterios** (`galsim_herd_criteria --semillas 100 --anios 50 --comprobar`): G1–G6 y G8 cumplen con las mismas cifras de §6.6 (G6: vacas 8 y 19 años). Tras juntar la 3a de C1 (con vecinos ahora hay reclamación): G7 por boca, vacas 58 % de media, la peor 17 % (7 partidas < 25 %; `main` sin estos arreglos da 59 %, 15 % y 6), así que G7-3 de las vacas no cumple ni en `main`; G9 da 3 casos con vecinos (cabras 1, cerdos 2; `main` da 2) y 0 en las otras tandas. Los dos fallos vienen de la 3a; lo que cambia aquí es el camino de unas pocas cabezas (P747). **G10 nuevo, 94,3 % (2830 de 3000 otoños): no cumple por poco.** La cuenta es la misma: anunciando la víspera del 15-X coincide el 100 % (450 de 450 en 30 partidas). Lo que falla son los 23 días entre la asamblea (22-IX) y la selección: cumpleaños que cambian las unidades de consumo, partos, muertes y bodas mueven al castro que está a uno o dos puntos del 90 %. Para Roi: (a) aceptar G10 ≥ 94 %; (b) ★ que la asamblea diga «está al límite» cuando el castro esté a menos de 3 puntos del umbral y contarlo como acierto; (c) decidir la tasa el día de la asamblea (cambia la regla medida).
- **Decisión de Roi (18-12, provisionales P754–P756).** G10: (b) «al límite» a menos de 3 puntos de un umbral, contado como acierto, con G10 ≥ 95 % y G10b nuevo («al límite» ≤ 20 % de los otoños-especie), sin medir (P754). G7-3 y G9 con la 3a: bastan P750 y P752; se miden de nuevo al integrar la parte 1 de la 3b y, si no, persecución de la etapa 4 (P755). «Niño» de P747: la edad de unirse; mejor `edad_minima_union_*` que `adult_age` si Iria lo confirma (P756).
- **P754 y P756 programadas (Antía, 18-12).**
  - **«Al límite» (P754).** `herd_view` da `near_rebuild` y `near_surplus`: especies a `margen_limite_rebano` (0,03, nuevo en `comida.json`, con su regla en el validador) o menos de un umbral, extremos incluidos (87–93 % o 117–123 %). La asamblea (`herd_assembly_text`, menú de otoño y `sondear`) anuncia «pocas» y «sobran» sin ellas (`said_rebuilding`, `said_surplus`) y cuenta las opciones solo para las otras. Frases, una por día de matanza (los cerdos tienen el suyo): «Las vacas y las ovejas están al límite para tanta gente: si de aquí al 15-X nace, se casa o muere alguien, puede que haya que guardar crías.» y «Las cabras están al límite de sobrar: el 15-X se verá si se sacrifica más.» `--pruebas` añade «al límite N» (bits).
  - **Cifras** (`galsim_herd_criteria --solo anuncio --comprobar`, 200 partidas de 15 años, 3000 otoños): con 3 puntos, **G10 99,8 % (2995) cumple y G10b no cumple: vacas 37,1 %, ovejas 34,0 %, cabras 20,8 %**. Con 2 puntos: G10 99,5 %, G10b 26,0 / 23,5 / 13,9 % (no cumple). **Con 1 punto: G10 97,5 % (2924), G10b 13,0 / 10,6 / 6,3 % (cumplen los dos).** El motivo: entre el 90 y el 120 % la tasa es la de siempre (reposición estacionaria) y la gente crece, así que el rebaño por boca baja despacio hasta el 90 % y se queda en el borde; el umbral de abajo es donde vive el castro. Para Roi: (a) ★ 1 punto (un número en `comida.json`); (b) 3 puntos y G10b más alto (el jugador oiría «al límite» en un tercio de los otoños). Queda en 3, como está escrito, hasta que Roi decida.
  - **«Niño» (P756).** `settle_departures` usa la menor de `edad_minima_union_mujer` y `_hombre` de la demografía (18; redondeada hacia arriba si no es entera), no `adult_age` (16); sin demografía, `adult_age`. **Huellas:** no cambia ninguna de las fijadas (oro 0x76CE1B238171D744 y las de §8 siguen pasando): en sus partidas no muere ni se va nadie de 16 o 17 años con parte. Sí puede cambiar el camino de unas cabezas en partidas largas.
- **Con la 3b (Antía, 18-12, `claude/conflictos-e3b-main`; ADR 0063 §15).** La parte de un menor nunca se cuenta tampoco al irse una casa por un conflicto: va dentro de la de su madre o su padre (suceso 74 `kLeft`); los menores no abren conflicto de herencia. Ninguna huella fijada cambia. G1–G6, G8, G9 (0 y 0 aparte), G10 97,5 % y G10b (vacas 13,0 %, ovejas 10,6 %, cabras 6,3 %) cumplen. **G7-3 con vecinos no cumple:** vacas 61 · 15 · 6, ovejas 96 · 11 · 1; main sin la 3b ya daba vacas 58 · 17 · 7 (antes de P740–P757, 66 · 15 · 3), así que la bajada viene de los arreglos de la QA, no de la 3b. `galsim_herd_criteria --vecinos` enseña ahora las semillas bajo el 25 % y las cabezas que sacan las casas que se van.
- **Decisión de Roi tras la bisección de G7-3 (18-12, provisionales P760 y P761).** (1) **P760:** la dote del que se va con pareja se topa con **su parte propia, sin las de sus hijos menores**; esas partes no salen del castro: van al heredero con el resto de la suya (la familia entera que se va por un conflicto, P729, sigue llevándose todo). Sin medir; se espera que las bodas vuelvan a ≈ 10,6 % de las vacas. (2) **P761:** G7-3 con vecinos se juzga con **300 partidas de 50 años**: ≤ 15 bajo el 25 %, media ≥ 60 % y ninguna < 10 %, provisional hasta la etapa 4 (que lo devuelve a ≤ 9 de 300); la tanda de 100 solo avisa por encima de 8. Sustituye los números de P759.
