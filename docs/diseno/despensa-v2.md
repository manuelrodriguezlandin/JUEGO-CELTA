# La despensa por estados, categorías y gráficas (despensa v2)

_Roi (jugabilidad), 22-12-2026. Diseño de la decisión [0084](../decisiones/0084-despensa-por-estados-categorias-y-graficas.md). Sustituye la parte de la vista de `economia.md` §15 (el semáforo de tres colores, E1) y amplía §3.4, §16.5 y §17.6; las cuentas de E1, E2 y E3 no cambian. Incluye la ampliación de 0084 del mismo día (la gráfica del estado general del castro, §4.3 bis, y el hueco del almacén común, §2.8). Provisionales de detalle P1361–P1387 (0020 §2, 0084 «Cómo se aplica»); **sin medir**: cada regla dice con qué criterio se mide. Una pregunta de rumbo, la 51 (§9). Lo marcado **[→ IRIA]** lo revisa Iria antes de integrar._

---

## Resumen en una página (para el director)

- **La despensa dice cómo vais en palabras y con un color**, en cinco escalones: **escasez · justo por ahora · suficiente · para un año malo · sobra** (las palabras finales, de Iria). Cada escalón sale de cifras que el juego ya calcula: lo que una casa necesita hasta la siega («lo justo»), su colchón para un año malo («el margen») y el punto en el que a una casa le sobra tanto que lo cambia sin pensarlo (el mismo del trueque).
- **Arriba, una tarjeta por cosa:** Comida, Simiente, Ganado, Leña y Obra (piedra y barro). Cada tarjeta dice su estado, una cifra («llega a la siega», «para 12 días») y cuántas casas hay en cada escalón. Las de herramientas, sal, tejidos u oro salen cuando existan en el juego, no antes.
- **Al pulsar una tarjeta,** se ve qué hay exactamente (en comida: escanda, cebada, mijo, panizo, habas, carne, leche, lo del monte, bellota y reserva) y una barra por casa. **Al pulsar una casa**, sus cosas; **al pulsar una cosa**, cómo ha ido.
- **Cuatro gráficas:** cómo van las existencias en el tiempo (con los cinco escalones de fondo y la siega marcada), lo que tiene cada casa (barras, para ver de un vistazo quién va mal), **el estado general del castro** (todas las casas juntas: cuántas hay en cada escalón a lo largo del tiempo y qué casa tira del total hacia abajo o hacia arriba, para bajar a ella) y el comercio (cambios, préstamos, deudas y lo que se suele dar por una oveja a lo largo del año).
- **Filtros en todas:** último mes, último año y **el mes que viene**. Lo que viene se dibuja como una franja, no como una línea: «si el tiempo acompaña» arriba, «si viene mal» abajo, y avisa de que no cuenta robos ni fuegos. Además: casa, cosa, unidad (kilos, por persona o días de comida) y escalón.
- **«Sobra» lleva al trueque:** al pulsar una casa a la que le sobra cebada, se ve a quién le falta y cuánto se suele dar, y se puede proponer el cambio.
- **Lo que hay que construir:** que la despensa recuerde dos años (hoy recuerda ocho semanas y lo olvida al cargar) y que lo dé a Unreal. Primero en el juego de texto, con barras sencillas; luego una maqueta de Xoán con datos de verdad para que la veas antes de programarla en Unreal.
- **El almacén común del castro** (tu ampliación): no entra todavía. Queda un hueco reservado hasta que Iria diga qué base hay; entonces te preparo las opciones.
- **Te pregunto una cosa (la 51):** qué parte entra en la demo de Unreal, porque cuesta unas 3–4 semanas de más.

---

## 1. Objetivo y sensación de juego

- **Lo que pide el director:** leer de un vistazo cómo va el castro, en palabras, y poder bajar hasta lo que busca. Hoy la despensa es una tabla de casas por cosas con un semáforo de tres colores (kit de Xoán, `docs/capturas/interfaz/kit-gestor.jpg`): cuadra (QA de calidad, segunda tanda, punto 4), pero obliga a leer 40 celdas para saber si hay un problema y no dice si lo que hay es mucho.
- **La sensación buscada:** la del intendente que entra en el granero. Un golpe de vista («la comida va bien, la leña justa»), y si algo va mal, dos clics hasta la casa y la cosa. Como el panel de existencias de *Manor Lords* o los «ledgers» de *Victoria*, pero con la información imperfecta de 37a: lo de cada casa se ve como te lo cuenta la casa.
- **La decisión que tiene que provocar** (lo que justifica cada escalón):
  - **escasez** → actuar ya: abrir la reserva (901), pedir que le presten (900) o proponer un cambio (910);
  - **justo por ahora** → vigilar y preparar: proponer ración o reserva en la asamblea, buscar quién le preste antes de que sea tarde;
  - **suficiente** → nada urgente;
  - **para un año malo** → la casa aguanta un golpe;
  - **sobra** → oportunidad: esa casa puede ayudar o cambiar, y es la que vas a buscar cuando otra esté en escasez.
- **Lo que hay que evitar:** que el rojo sea lo normal (lección de E1, P1014–P1015), que los estados parpadeen y que las gráficas digan más de lo que se sabe (37a). Y que haya dos medidas sin rotular (P1292).

## 2. Los cinco estados

### 2.1 Una sola regla para todas las cosas (P1361)

Cada cosa que tiene «lo justo» lleva **cuatro rayas**, todas calculadas con lo que el núcleo ya mide:

| Raya | Qué es | De dónde sale |
|---|---|---|
| **C** · corto plazo | lo que hace falta para las próximas semanas | lo justo con un horizonte corto (por cosa, abajo) |
| **J** · lo justo | lo que hace falta hasta la próxima entrada grande (la siega, la siembra, la obra) | `economia.md` §15.3, con E1c (P1015) y E2b (P1064–P1065), sin cambios |
| **M** · el margen | lo justo más el colchón para un golpe | §15.3 (`margen_comida`, `margen_simiente`, `ganado_ambar`) |
| **S** · sobra | dos veces el margen | **el mismo tramo «le sobra» del trueque** (§17.2, P1123: necesidad × 0,5) |

| Estado | Cantidad | Antes (E1) | En el trueque (§17.2) |
|---|---|---|---|
| 1 · **Escasez** | < C | rojo | necesidad × 3 |
| 2 · **Justo por ahora** | C – J | rojo | × 3 |
| 3 · **Suficiente** | J – M | ámbar | × 1,5 |
| 4 · **Para un año malo** | M – S | verde | × 1 |
| 5 · **Sobra** | ≥ S | verde | × 0,5 («le sobra») |

- **Por qué así:** el rojo de E1 decía dos cosas distintas, «muy justa» y «se acaba antes de la siega» (QA de calidad, segunda tanda, C5). Partirlo en dos con la raya C lo arregla. El verde de E1 también eran dos cosas: la casa que aguanta un año malo y la que cambia lo que le sobra. Partirlo con la raya S usa **la misma definición que el trueque**, así que la palabra y lo que hace la gente coinciden: una casa en «sobra» es la que cambia con más facilidad, y una casa nunca da por debajo de su margen (suelo de §17.2), o sea, nunca da desde los estados 1–3.
- **Una sola definición en el núcleo:** `larder_rules::state(cantidad, rayas, estado_de_ayer)` y las rayas de `trade_rules` (S = 2 × M) son la misma cuenta; ni el texto ni Unreal calculan estados.
- **Una cosa sin lo justo** (nadie la pide, o no se come: el oro) no tiene estado: se ve en gris con su cantidad (P1367).

### 2.2 Las rayas de cada cosa (P1362–P1366)

Todo en `data/despensa.json`, con `certeza: "equilibrio"`; nada tiene fuente antigua (como §3.1 de `economia.md`).

| Cosa | C (escasez por debajo) | J | M | S | Notas |
|---|---|---|---|---|---|
| **Comida** de la casa (P1362) | Lo justo con horizonte de **`corto_plazo_dias` = 30 días** (o hasta la siega, si llega antes), con la misma función que J (lo sembrado por lo bajo, la leche y la carne previstas). **Cerca de la siega (P1389): C no hereda el suelo de 14 días de J** (`dias_minimos_comida`): C = lo que falta hasta la siega, con suelo de `min(14, días a la siega)` días; nunca por encima de J. **Además, escasez siempre que la casa ya come a menos del 80 %** esa semana (la misma ración que usan la ayuda y el trueque) | §15.3 (lo guardado + bellota frente a lo que se come hasta la siega, con lo sembrado, la leche y la carne descontadas) | §15.3 (+25 % o la norma 106) | 2 × M | Una casa que «vive al día» con la leche (P1293) está en 3 o más mientras la leche cubra lo justo; si no, en 1 |
| **Simiente** de cada cultivo (P1363) | La falta que **su comida no cubre** (el rojo de P1017) | §15.3 | × 1,10 | — | **Cuatro estados, sin «sobra»:** lo que pasa del margen vuelve a ser comida (§17.2) y se ve allí. «Justo por ahora» = falta algo, pero sale de su comida (el ámbar de P1017). Solo de su siega a su siembra; el resto del año, «sembrada», sin estado |
| **Ganado** de cada especie (P1364) | **25 %** del nivel del castro por unidad de consumo (`ganado_escasez`). **Sin la regla de «ninguna hembra de cría»** (P1390): el núcleo no lleva el sexo de los animales y su rebaño crece en proporción a las cabezas, también con menos de una; «menos de una cabeza entera» no es un buen sustituto (abajo) | 50 % (`ganado_rojo`) | 90 % (`ganado_ambar`, el umbral de rehacer el rebaño) | 180 % (el tramo de §17.2) | La especie que la casa nunca tuvo, «—», sin estado. El estado de la casa en Ganado es el de su especie peor de las que tiene, y el texto dice cuál |
| **Leña** (lo común) (P1365) | **3 días** (`lena_escasez_dias`) | 7 días (`lena_aviso_dias`, P510) | 14 días de noviembre a marzo, 10 el resto (P905) | 2 × M | La leña no se cambia (aún): en su tarjeta «sobra» dice **«sobra: nadie tiene que ir a por leña»** y no lleva al trueque |
| **Obra: piedra y barro** (el montón) (P1366) | **Una obra parada hoy por falta de material** (`ConstructionSystem::pile_short()`, la causa de P1351) | `pile_demand`: lo que piden las obras en curso | + lo de la siguiente obra aprobada | 2 × M | Sin obras que la pidan: **sin estado**, «nadie la pide» (como hoy). Cargas de 10 en 10 |

- **Medido (Roi, 22-12; 100 partidas × 4 años, sin órdenes, años normales y malos aparte; el estado de D1):** los estados ordenan bien lo que pasa. De las casas en «escasez», el 87 % raciona (come a menos del 100 %) en los 30 días siguientes; de las de «justo por ahora», el 86 % raciona antes de la siega; «suficiente», el 22 %; «para un año malo», el 1 %; «sobra», el 0 %. Nadie baja del 80 % (la ración del núcleo no pasa de ahí sin quedarse sin nada), así que la escasez por ración de D1 es solo una red.
  - **El «justo por ahora» de agosto a diciembre es real, no de la cuenta:** está en los dos primeros años (29–36 % al mes; un castro recién fundado no tiene el año entero) y en el año de una siega mala (55–58 % en agosto y septiembre). En un castro asentado (del tercer año en adelante, años normales) baja al 7–13 %. No se toca el umbral.
  - **La escasez de mayo a julio también es real:** sube del 8 % a 60 días de la siega al 12–18 % en los últimos 30 días, y el 99 % de esas casas raciona. Es el hambre de antes de la siega de toda economía de grano sin mercado **[RECONSTRUCCIÓN por analogía; pendiente de que Iria lo confirme para el NO]**. Lo único de la cuenta era el suelo de 14 días de J, que hacía «escasez» a una casa que sí llega a la siega en sus últimos 14 días; P1389 lo quita (−0,4 puntos).
  - **Bajar C a 21 días no hace falta** (y apenas mueve, 7,7 %): el fallo de DV3 venía de medir 2 años que son los de la fundación. `corto_plazo_dias` se queda en 30.
  - **Ganado, «menos de una cabeza entera»:** con el cerdo, el 32 % de los días de cada casa (tras la matanza y antes de los partos, la parte de la casa es menos de un cerdo). Es el ciclo normal, no un rebaño que no se rehace. Solo con el 25 %: vacas 0 %, ovejas 1,5 %, cabras 1,1 %, cerdo 5,4 % de escasez.
- **La bellota** cuenta dentro de la comida (se come, §15.3) y sigue con su línea y la norma 108 en el detalle; **la reserva apartada** también va en el detalle (no se come sin norma ni emergencia, así que **no** suma para el estado: es lo que ya hace E1).
- **Lo que se ve y lo que se calcula:** la cantidad se enseña en kilos de verdad (P1200) y las rayas con el factor de la casa (P1211). El estado sale de las kcal, como hoy.

### 2.3 Histéresis: que no parpadee (P1368)

- **Para subir** de estado hay que pasar la raya × 1,05 (`histeresis` 0,05, la de E1); **para bajar** basta con cruzarla. Lo mismo con las cinco rayas y en todas las cosas.
- **Escasez por ración** (la casa come a menos del 80 %): sale de escasez cuando come a ración entera **7 días seguidos**, aunque su cantidad ya pase de C (si no, una casa que racionó para guardar saltaría de 1 a 3 en un día).
- **Criterio DV2** (§8): cambios de estado por casa y cosa ≤ 2 al mes de media y ninguna casa-cosa con más de 6 en un mes. Si no cumple: `histeresis` 0,10 (como en E1).

### 2.4 El estado del castro (P1369)

- **Comida, simiente y ganado del castro:** el estado de **la suma** (lo de todas las casas frente a la suma de sus rayas) **y, al lado, cuántas casas hay en cada estado** (la barra de cinco tramos de la tarjeta, §5). Así un castro «suficiente» con una casa en escasez no la esconde: la tarjeta dice «Suficiente · 1 casa en escasez».
- **Leña y obra** son comunes: su estado es el del castro.
- **La barra de arriba** (P1294, ampliado): el estado de la comida del castro en su palabra y, si las hay, las casas en escasez o justo por ahora de comida o simiente; la leña solo si baja de suficiente. Ejemplos: «Comida: suficiente · llega a la siega» · «Comida: suficiente · 1 casa en escasez (Burnus) · la leñera, para 5 días». La cuenta de casas sale de la misma columna que se ve (DS1 de P1294 sigue).

### 2.5 Con lo que sabes (37a) (P1370)

- El estado de una casa se calcula **con lo que te cuenta** (§15.4 de `economia.md`): con dos cifras o una, el estado de la cifra redondeada; con horquilla (confianza < 30), **el estado del centro con «?»**, y al pasar el ratón, «entre suficiente y para un año malo». En Unreal, el «?» es la forma del estado con un borde discontinuo (Xoán).
- **El redondeo y las rayas (P1440, Roi 23-12; cambia la primera frase de este apartado):** **sí, el redondeo puede cruzar una raya que la cifra exacta no cruza.** El caso de Antía: una casa con justo su simiente, 74 kg frente a una raya de 74, dicha como «unos 70 kg», salía ESCASEZ. Es una falsa alarma: la casa sabe que le llega, y el jugador le prestaría simiente sin hacer falta. Con lo que cuenta la casa, **manda la palabra, y la palabra es la del estado exacto**; las cifras dichas se ajustan para no contradecirla:
  1. **Con dos cifras o una** (confianza ≥ 30): el estado es el **exacto** (con su histéresis y las permanencias de P1402 y P1404), el mismo que usan los avisos, el trueque y la ayuda. La cantidad se dice redondeada como hoy. La palabra es lo que la casa dice de sí misma («nos llega»); la cifra, lo que te cuenta por encima.
  2. **Las rayas dichas junto a la cantidad guardan el orden de las exactas.** Redondear a la misma precisión nunca invierte el orden: si la cantidad pasa la raya, la raya dicha no queda por encima de la cantidad dicha (pueden salir iguales: «unos 70 kg, lo justo unos 70» se lee como «llega»). Si la cantidad no pasa la raya y salen iguales, la raya se dice una unidad por encima, con la regla que ya existe (`line_above`, Iria D1).
  3. **La histéresis:** si las cifras dichas ya pasan una raya pero el estado aún no ha subido, la palabra lleva la nota «(aún justo por ahora)», «(aún suficiente)»…, como la de E1 (P1228), con la palabra del estado.
  4. **La holgura y lo que falta** se dicen con el signo del estado: en «suficiente» o más, «unos N kg por encima de lo justo» (o «justo en lo justo» si redondea a 0); por debajo, «faltan unos N kg». En el volcado, `holgura_kg` (la exacta) es solo para `--pruebas` y Xoán; la maqueta enseña `holgura_visto` (nuevo, en palabras y con esta regla). `necesidad_semana_kg` se dice redondeada, sin regla de raya.
  5. **Con horquilla** (confianza < 30) no cambia: el estado del centro con «?». Ahí el jugador no sabe la cifra y el «?» ya dice que puede equivocarse.
  6. **La gráfica:** el último punto lleva el color del estado de la tarjeta (el mismo de 1), y la línea dibuja las cantidades dichas.
  - **DV1 sube a DV1b:** además de «una sola voz» entre pantallas, **0 casos en que la palabra contradiga la cantidad y las rayas dichas** a su lado (cantidad dicha bajo la raya dicha con el estado por encima, o al revés salvo con la nota de 3). Se informa sin juzgar cuántos casa-días el estado visto con la regla antigua (de la cifra redondeada) difería del exacto, para saber cuánto arregla.
- **Los avisos** salen del estado exacto, con la frase de rumor si la casa confía poco (P1021), como hoy.
- **En `--pruebas`:** las cinco rayas en kcal y en kg, la cantidad exacta, el estado con y sin histéresis y con y sin lo que sabes.

### 2.6 Avisos (P1370, segunda parte)

- **Se quedan los de hoy** (cruzar J hacia abajo: «no llega a la siega»; simiente; castro), con su texto y sus reglas (P913, P1018, P1021, P1295; E-M13).
- **Uno nuevo, al entrar en escasez de comida:** «A la casa de {casa} se le acaba la comida en unas semanas.» (rumor: «Se dice que a la casa de {casa} …»; Una vida: «En casa la comida no dura ni una luna.», porque la voz de la gente no dice «semana», guía de habla) **[Iria, 22-12]**. No sale si esa casa ya tuvo un aviso de comida en los últimos 14 días; cuenta en E-M13.
- **«Sobra» no avisa** (es una oportunidad, no un peligro: se ve en el panel). Ningún aviso corta el tiempo.
- **Cambiado por P1536 (QA 4, 25-12):** un aviso sí corta: la casa entra en escasez y no llega a la siega (sustituye a los cortes de P522 por semanas de lo guardado). Los demás siguen sin cortar. Ver `calidad-0082.md` §17.4.

### 2.7 «Sobra» y el trueque (P1371)

- **«Sobra» es el estado en que una casa cambia con más facilidad** (§17.2: lo que le sobra le vale la mitad). La ficha de una casa en «para un año malo» o «sobra» dice **cuánto podría dar sin bajar de su margen**: «podría dar unos 300 kg de cebada» (cantidad − M, con el redondeo de la confianza), que es exactamente el suelo de §17.2.
- **Pulsar «sobra»** (una casa, o la tarjeta del castro) abre **Comercio** filtrado por esa cosa: las casas a las que les falta (estados 1–2), lo que se suele dar por ella (§17.6, P1129) y el botón **«Proponer un cambio»** (orden 910) con las dos casas ya puestas. Así la pregunta del jugador («¿quién puede ayudar a Burnus?») se contesta en dos clics, sin mover sacos (§7.3 de `economia.md`).
- **El ganado** igual, por especie. **La simiente** no tiene «sobra» (se ve como comida). **La leña y la obra** no llevan al trueque (no se cambian dentro del castro en E3).
- **Con otros castros** (E4, cuando exista): «sobra» del castro (la suma) es lo que el castro podría ofrecer, y llevará a la mesa con el vecino. Hasta entonces, no se enseña nada de fuera.

### 2.8 El almacén común del castro: hueco reservado (P1387)

**Pendiente de la investigación de Iria y de la pregunta al director** (ampliación de 0084, punto 7). Nada de este apartado entra en la v2.

- **Qué pidió el director:** un almacén común en manos de quien encabeza el castro (o del gestor en El común), para el comercio y las relaciones con otros castros, que decida cómo y por qué se comercia.
- **Dónde encajaría, si se aprueba:** como **una «casa» más en la despensa** (la del castro), con sus categorías, sus cuatro rayas y sus cinco estados, su barra en la gráfica B, su parte en la D y sus movimientos en Comercio (lo que entra de las casas, lo que sale hacia otro castro). La vista no necesitaría reglas nuevas; lo nuevo sería de dónde sale lo que guarda, quién decide y qué cuesta (asamblea, confianza, prestigio).
- **Lo que hoy choca o hay que mirar:** el estudio trata el almacén común como [DEBATIDO]: el grano se guarda en cada casa, y por eso la 901 dice «lo apartado» (reserva de cada casa, no un granero). La «sobra» del castro de §2.7 (la suma de lo que sobra a las casas) es lo que hoy podría ofrecer el castro a otro (E4, §6.2 de `economia.md`); un almacén común cambiaría eso.
- **Lo que haré cuando llegue lo de Iria:** preparar la pregunta al director con opciones (por ejemplo: sin almacén, el castro reúne de las casas trato a trato; un almacén pequeño para el comercio y los regalos; un almacén grande como licencia creativa en el códice), con las posturas de cada departamento.

## 3. Las categorías

### 3.1 Las de hoy y las que vendrán (P1367, P1373)

| Categoría (rótulo) **[→ IRIA]** | Qué cosas tiene | En qué se cuenta | De quién | Existe hoy |
|---|---|---|---|---|
| **Comida** | escanda, cebada, mijo, panizo, habas, carne, leche, del monte, bellota; aparte, la reserva apartada | kg (leche y del monte, en días de la casa; bellota, en semanas) | casa | Sí (E2a) |
| **Simiente** | una por cultivo que la casa siembra este año | kg | casa | Sí |
| **Ganado** | vacas, ovejas, cabras, cerdos (y en la ficha, cuántas hembras de cría) | cabezas | casa | Sí |
| **Leña** | la leñera | días de lumbre | castro | Sí |
| **Obra** (materiales de construcción) | piedra y barro del montón; más adelante, madera, varas y cubierta, si se guardan | cargas | castro | Sí (piedra y barro) |
| **Herramientas** | por tipo, con su estado | piezas | casa | No (`objetos-e-inventario.md` O1–O2) |
| **Sal** | — | kg | casa | No |
| **Tejidos y lana** | lana, hilo, telas | kg o piezas | casa | No |
| **Cerámica** | vasijas por uso | piezas | casa | No |
| **Metal** | bronce, hierro | g o piezas | casa | No |
| **Oro y adornos** (la orfebrería) | oro en bruto, piezas | g y piezas | casa o persona | No (E5; 35a, 38b, 39b) |

- **Regla para una categoría nueva** (0084, punto 2: «aparece cuando exista»): entra en la despensa el día que el núcleo la lleve, con sus cuatro rayas si tiene «lo justo» (las de §3.1 de `economia.md`: herramientas, una por tarea y una de repuesto; sal, la de la matanza y una más) o **sin estado** si no se gasta (oro y adornos: cantidad y, con E4, «lo que se podría cambiar»). Una categoría nueva es un registro de `despensa.json` (código fijo, solo se añade), no código nuevo en la vista.
- **Deudas, préstamos y tratos no son una categoría:** son lo que se mueve entre casas y van en **Comercio** (§4.4).
- **Orden de las tarjetas:** Comida, Simiente, Ganado, Leña, Obra, y las nuevas al final. La simiente justo detrás de la comida (P1020).

### 3.2 Cómo se baja (P1374)

Cuatro niveles y dos caminos, con una **miga de pan** arriba («Castro › Comida › Casa de Burnus › Escanda») para volver:

1. **Castro:** las tarjetas de las categorías y la gráfica D del castro en conjunto (con la comida por defecto).
2. **Categoría** (pulsar una tarjeta): arriba, **qué hay** (cada cosa con su cantidad del castro, su flecha y su estado); abajo, **por casa** (la gráfica de barras de §4.3); a un lado, la gráfica en el tiempo de la categoría (§4.2) y la del castro en conjunto (§4.3 bis).
3. **Casa** (pulsar una barra o un nombre): su ficha de despensa (la de §15.6 de `economia.md`, con el estado en palabra en vez del color): cada categoría con su estado y sus cosas, sus deudas y sus cambios.
4. **Cosa** (pulsar una línea): la gráfica en el tiempo de esa cosa en esa casa, con lo que entró y salió y la proyección.

- **El otro camino:** desde la categoría, pulsar una cosa (escanda) da **quién la tiene**: las casas ordenadas por cuánta tienen, con su estado. Es la pregunta «¿quién tiene escanda?».
- **La tabla de hoy** (casas × cosas) se queda como **vista «tabla»** en la categoría y en el castro, para quien quiera verlo todo: no se pierde nada de lo que ya funciona.
- **En Una vida** (P1383): solo existe tu casa (exacta) con sus categorías, sus gráficas y la proyección; lo común, a ojo («la leñera, para una semana, más o menos», §3.3); las demás casas, en palabras y como charla («la casa de Burnus anda justa»), nunca en gráfica.

## 4. Las gráficas

### 4.1 Qué gráfica va en cada sitio (P1375–P1377)

| Gráfica | Dónde | Qué enseña | Pregunta que contesta |
|---|---|---|---|
| **A · Existencias en el tiempo** | Castro (por categoría), categoría, casa, cosa | La cantidad en el tiempo sobre **cinco franjas de fondo** (las rayas C, J, M y S, que se mueven con los días: lo justo baja según se acerca la siega) y la proyección | ¿Vamos a mejor o a peor? ¿Cuándo entramos en escasez? |
| **B · Lo que tiene cada casa** | Categoría, castro | Una barra por casa, apilada por cosas (escanda, cebada…), con las marcas de **su** lo justo y **su** margen; el color o la forma de su estado al lado del nombre | ¿Quién va mal? ¿Quién tiene de sobra? |
| **D · El estado general del castro** | Castro (junto a las tarjetas), categoría | Todas las casas juntas: cuántas hay en cada estado a lo largo del tiempo, y **qué casa tira del total** hacia abajo o hacia arriba en el periodo elegido | ¿Cómo va el castro en conjunto? ¿Quién lo está hundiendo o sosteniendo? |
| **C · Comercio** | Pestaña **Comercio** de la despensa | Lo que se mueve por semana, lo que se suele dar por una cosa a lo largo del tiempo y quién debe a quién | ¿Se ayudan las casas? ¿Cuándo vale más el grano? |

### 4.2 A · Existencias en el tiempo (P1375)

- **Eje horizontal:** días; **eje vertical:** la unidad elegida (§4.5). La línea es lo que hay; detrás, las cinco franjas de color de los estados, que se estrechan o ensanchan con el año (en julio, lo justo es poco: la franja «suficiente» baja). Así se ve **por qué** una casa cambia de estado sin que cambie lo que tiene: se acerca la siega.
- **Marcas** (líneas verticales con un icono): la siega de cada cultivo («Siega de la escanda: +1 450 kg»), la siembra, la matanza, la fundación, y los cambios de la casa (una boda que se lleva gente, una muerte; P1380).
- **Comida apilada por clase** (filtro «por cosas»): escanda, cebada, mijo, panizo, habas, carne y bellota apiladas, para ver qué se come primero (P1062, P1197).
- **Con horquilla** (casa con confianza < 30): la línea es una franja (de lo bajo a lo alto que te cuentan). Con una cifra, la línea va a saltos de la cifra (no se dibuja más precisión de la que hay).

### 4.3 B · Lo que tiene cada casa (P1376)

- **Barras horizontales, una por casa**, ordenadas por estado (escasez arriba) y, dentro, por cantidad. Cada barra apilada por cosas, con **dos marcas propias** (lo justo `|` y el margen `:`), porque una casa de 7 necesita más que una de 2.
- **Unidad** (§4.5): por defecto **kilos** (lo que pidió el director: «qué tiene cada casa»); con «por persona» o «en días», se comparan casas de distinto tamaño. En «días», las marcas caen en el mismo sitio para todas (los días hasta la siega), y la gráfica se lee como un ranking.
- **Con un filtro de tiempo** (mes o año), cada barra lleva detrás una **sombra con lo que tenía al principio del periodo** y una flecha: se ve quién ha bajado.
- **Pulsar una barra** baja a la casa; pulsar un trozo de la barra (la escanda de Burnus) baja a la cosa.

### 4.3 bis D · El estado general del castro (P1386; ampliación de 0084, punto 6)

Dos partes, una al lado de la otra, con los mismos filtros que las demás (§4.5: tiempo con el mes que viene, categoría y cosa, unidad):

1. **Cómo va el castro:** un área apilada en el tiempo con **cuántas casas hay en cada uno de los cinco estados** (de abajo arriba: escasez, justo por ahora, suficiente, para un año malo, sobra), con la siega y la matanza marcadas. Con «por persona», cuenta **personas** en vez de casas (una casa de 7 en escasez pesa más que una de 2). Encima, fina, la línea del estado del castro (el de la suma, §2.4). Con el mes que viene, la parte proyectada se dibuja tenue: cada casa en el estado del centro de su franja, y las que podrían cambiar de estado, rayadas.
2. **Quién tira del total:** barras a dos lados, una por casa, con **cuánto ha cambiado su holgura en el periodo** (lo que tiene menos su lo justo, al final frente al principio, en la unidad elegida). A la izquierda, las que han tirado hacia abajo; a la derecha, las que lo han sostenido; ordenadas de más a menos. Se mide la holgura y no la cantidad, para que una casa que solo baja porque se acerca la siega (y su lo justo baja con ella) no salga como culpable.
- **Pulsar una franja del área** (por ejemplo, la escasez de la segunda semana de marzo) da la lista de esas casas; **pulsar una barra** baja a la casa (gráfica A de esa casa en el mismo periodo). Es el camino del director: del castro entero a la casa que lo mueve, y de ahí a la cosa.
- **Con lo que sabes:** una casa con horquilla cuenta en el estado del centro y su barra lleva «?»; el área no pretende más precisión que las casas.
- **En el texto:** `grafica castro [categoría] [mes|estacion|anio]`: una línea por semana (o por mes) con la cuenta de casas por estado en barras de letras (`E` escasez, `J` justo por ahora, `S` suficiente, `A` para un año malo, `O` sobra; las letras, provisionales), y debajo «Quién tira del total» con las casas y su cambio de holgura.

```
EL CASTRO EN CONJUNTO · comida · el último mes · casas por estado
 7-III    JSSSSSAAA      suficiente
 14-III   JJSSSSAAA      suficiente
 4-IV     EJSSSSAAA      suficiente   ← hoy
 Quién tira del total (holgura del mes):
   Burnus     −120 kg  ##########
   Vecius      −40 kg  ###
   Reburrus    +30 kg            ##
   Camalus     +60 kg            #####
```

### 4.4 C · Comercio (P1377)

Tres gráficas y la lista de «lo que se mueve» (§17.6 de `economia.md`, que ya existe en el texto con la E3b):

1. **Lo que se mueve, por semana:** columnas apiladas por tipo (cambios, préstamos, devoluciones, préstamos que nadie dio), en **número**; con «en días de comida» (la ayuda de lectura de P679), en días de comida de la casa que recibe. Pulsar una columna da la lista de esa semana.
2. **Lo que se suele dar:** una línea por cosa («por una oveja, en kilos de cebada») a lo largo del tiempo, con la siega marcada: el jugador **ve** que el grano vale más en primavera (E-M6, P1359). Solo las cosas que tengan precio esa semana (§17.6: con menos de 2 casas, «no se sabe» y la línea se corta).
3. **Quién debe a quién:** barras a dos lados por casa (a la izquierda lo que debe, a la derecha lo que le deben), con lo vencido en otro tono; pulsar una abre sus deudas (`deudas`, E2d).

- **Con otros castros** (E4, cuando exista): una cuarta, lo que entra y sale del castro por vecino, y en el mapa, las rutas. No antes.
- **Filtros propios:** tipo de movimiento, casa (la que da o la que recibe) y cosa.

### 4.5 Los filtros (P1378)

| Filtro | Opciones | Por defecto | Dónde |
|---|---|---|---|
| **Tiempo** | último mes (30 días) · última estación (91) · último año (365) · desde el principio (deseable) | último mes | todas (en D, también el periodo de «quién tira») |
| **El mes que viene** | encendido o apagado (añade 30 días a la derecha) | encendido en A y D, apagado en C | A, B (como sombra), D |
| **Casa** | todas · una · las de un estado | todas | A, B, C, D (en D, marca la casa) |
| **Categoría y cosa** | las de §3.1 · una cosa | la abierta | A, B, C, D |
| **Unidad** | kilos (o cabezas, días, cargas) · por persona · días de comida | la de la cosa (P1200) | A, B, D («por persona» cuenta personas en el área); C usa número o días |
| **Estado** | los cinco | todos | B, D (resalta ese estado) |
| **Tipo de movimiento** | cambios · préstamos · devoluciones · deudas | todos | C |

- **Los filtros se recuerdan** mientras dura la partida (al volver a la despensa, está como la dejaste) y no se guardan con ella.
- **Último mes**, día a día; **estación y año**, semana a semana (P1380); **desde el principio**, mes a mes.

### 4.6 El mes que viene: la proyección (P1379)

- **Una sola función, pura, sin azar ni estado:** `larder_projection(casa o castro, cosa, día, 30)`, en el núcleo (Antía). Usa solo lo que ya se calcula para lo justo: lo que hay, **lo que se come a ración entera**, la leche y la carne previstas (P1065, con su lo bajo `prevision_ganado_bajo` y su lo normal), la simiente que se apartará o volverá (P1202), la siega si cae dentro (la previsión de cada cultivo, percentiles 10 y 90, P1063) y, en el ganado, los partos del 1-III y los días de sacrificio de `plan_castro_herd`.
- **Se dibuja como una franja** que se abre con los días: abajo, «si viene mal» (percentil 10 de la siega, leche y carne por lo bajo); arriba, «si el tiempo acompaña» (percentil 90). Con el estado de los dos bordes a los 30 días: «en un mes: entre justo por ahora y suficiente».
- **Lo que no cuenta, y lo dice** en una línea bajo la gráfica **[→ IRIA]**: «Sin contar robos, fuegos, tratos ni lo que decida la asamblea.» No se intenta prever lo que depende del jugador ni del azar de los vecinos: así la franja no promete lo que no sabe.
- **Con lo que sabes:** la franja de una casa con poca confianza se abre como la horquilla (+35 % por lado, §16.3 de `economia.md`) y lleva «?».
- **Criterio DV6** (§8): lo que de verdad hay a los 30 días cae dentro de la franja en ≥ 80 % de los casos sin robo, fuego ni trato de por medio, y en ≥ 65 % contándolo todo; anchura media de la franja de la comida del castro ≤ 25 % de la cantidad.

### 4.7 Qué historia hay que guardar (P1380)

Hoy la despensa recuerda **56 días** de comida por casa, la flecha y los avisos, **y lo pierde al cargar** (ADR 0076; P1022; P1184, que era «con la E2» y aún no está). «Último año» necesita mucho más. Lo que pide el diseño (la forma, Antía):

| Qué | Resolución | Cuánto | De quién |
|---|---|---|---|
| Cantidad de cada cosa (las 8 clases de comida en kg reales, bellota, reserva, simiente por cultivo, cabezas por especie) y el estado de cada categoría | **diaria** | **35 días** | cada casa y el castro |
| Lo mismo | **semanal** (foto del día % 7 == 0, P1212: los kilos que se vieron) | **104 semanas** (dos años: «el año pasado» para comparar) | cada casa y el castro |
| Las rayas C, J, M y S de la comida y de la simiente | semanal | 104 semanas | cada casa (las franjas de §4.2 no se pueden rehacer después) |
| Leñera y montón (con su demanda) | diaria y semanal | 35 días y 104 semanas | castro |
| Lo que se suele dar (cada cosa frente a su referencia) | semanal | 104 semanas | castro |
| Entradas y salidas del castro (`FoodLedger`) | semanal | 104 semanas | castro |
| Tratos, préstamos, devoluciones y deudas | — | **no se guardan aparte:** salen del registro de sucesos (90–94, 100–102), que ya se guarda entero | — |

- **Que sobreviva a guardar y cargar** (cierra P1184 y P1212): tras cargar, las gráficas y la flecha son **las mismas, byte a byte**, que sin cortar (criterio DV7). Sin cambiar ninguna huella: la despensa sigue sin estado de partida (`has_state() == false`); dónde va (el sobre del texto, que Unreal también usa por el bloque 3, u otro bloque fuera de la huella) lo decide Antía.
- **Una casa no empieza de cero porque alguien se case fuera o muera** (hoy sí, §15.2 de `economia.md`): su línea sigue mientras sigue el hogar, con una marca en la gráfica («se casa Medama y se va»). Solo se corta si la casa deja de existir o se parte en dos (la nueva empieza su línea ese día, con la marca). Qué es «seguir el mismo hogar» (quien encabeza, la mayoría de la gente, el fuego) lo decide Antía con la definición de casa que ya usan la comida y la asamblea.
- **Presupuesto** (criterio DV8): la despensa sigue ≤ 80 ns por persona-día (P1213); lo semanal, ≤ +5 ns; lo que añade al archivo de la partida, ≤ 64 KB en un castro de 30 a los 20 años.

## 5. Cómo se ve

### 5.1 En el texto (`galsim_texto`) (P1381)

**Comandos:** `despensa` (las tarjetas del castro), `despensa <categoría>` (la categoría: qué hay y por casa), `despensa <casa>` (la ficha), `despensa <casa> <cosa>` (la cosa en esa casa), `despensa tabla` (la tabla de hoy), y **`grafica <categoría|cosa|comercio|equivalencias|deudas> [casa] [mes|estacion|anio] [sin-prevision] [por-persona|dias]`**. Los nombres exactos, Antía (como en `gente`, sin tildes obligatorias). `trueque` y `deudas` siguen igual.

**`despensa`** (los números son de ejemplo; semilla 42, 4-IV-300):

```
DESPENSA DE CASTROLANDÍN · primavera, 4 de abril de 300 a. C.          la siega: a finales de julio
 Comida     SUFICIENTE        llega a la siega · unos 1 770 kg · baja unos 14 kg al día
            casas: escasez 0 · justo por ahora 1 · suficiente 5 · para un año malo 3 · sobra 0
 Simiente   SUFICIENTE        mijo: 2 casas sacarán lo que falta de su comida
 Ganado     PARA UN AÑO MALO  14 vacas · 34 ovejas · 21 cabras · 11 cerdos
 Leña       SUFICIENTE        para 12 días
 Obra       ESCASEZ           piedra y barro: 0 cargas · la obra 5 está parada por falta de piedra
 «despensa comida» para abrirla · «despensa Burnus» para una casa · «grafica comida» para ver cómo va
```

**`despensa comida`:**

```
COMIDA · CASTROLANDÍN · 4 de abril                                     la siega: a finales de julio
 Qué hay            Cantidad        Va
 escanda            unos 620 kg     baja unos 6 kg al día
 cebada             unos 410 kg     baja unos 4 kg al día
 habas              unos 120 kg     baja
 carne              unos 60 kg      baja
 mijo · panizo      unos 90 kg · unos 40 kg
 leche · del monte  unos 3 días · unos 2 días
 bellota            unas 5 semanas  (la norma pide 4)
 reserva apartada   31 días         (solo con la asamblea)
 Por casa, en kg            | lo justo   : el margen
 Burnus (4)     JUSTO POR AHORA  unos 300 kg   ###############       |   :
 Vecius (4)     SUFICIENTE       unos 300 kg   ###############  |  :
 Reburrus (3)   PARA UN AÑO MALO unos 200 kg   ##########  | :
 ...
 Clutamus (4)   ¿SUFICIENTE?     entre 400 y 800 kg (no te lo cuentan todo)
```

- Las palabras de estado en mayúsculas en el texto (el color lo pone Unreal); «?» con horquilla. En las barras, todas las casas a la misma escala de kilos, con sus marcas.

**`grafica comida`** (último mes, semana a semana, y el que viene):

```
COMIDA DEL CASTRO · el último mes y el que viene · en kg
                0         500        1000       1500       2000
 7-III    ##################################### 1 900          suficiente
 14-III   ####################################  1 860          suficiente
 ...
 4-IV     ##################################    1 770  ← hoy   suficiente
 · el mes que viene (sin contar robos, fuegos, tratos ni lo que decida la asamblea) ·
 11-IV    ################################~~    1 640–1 700
 2-V      ############################~~~~~~    1 400–1 560    entre justo por ahora y suficiente
 lo justo hoy: unos 1 300 kg · el margen: unos 1 620 kg · sobra desde unos 3 240 kg
```

- **Último año:** una línea por mes con la siega marcada («← siega: +1 450 kg»). **`grafica comida Burnus anio por-persona`**, lo mismo de una casa. **`grafica comercio`**: una línea por semana con «#» por movimiento y su tipo en letras, y debajo la lista de §17.6. **`grafica equivalencias oveja`**: una línea por mes con los kilos de cebada.
- **`--pruebas`:** las rayas exactas de cada punto y los bordes de la proyección en kcal.

### 5.2 En Unreal (P1382; con el kit de Xoán)

- **Pestaña «Despensa» del botón Castro** (demo §5.4): arriba, **las tarjetas** de las categorías en fila: icono, nombre, palabra del estado con su color **y su forma** (el kit ya usa forma por color: «cada color con su forma»; con cinco estados hacen falta cinco formas), la cifra clave y una **barrita de cinco tramos** con cuántas casas hay en cada estado. Sin categoría abierta, debajo de las tarjetas, la gráfica D (área de estados y «quién tira»). Con una categoría abierta: «qué hay» a la izquierda, la gráfica B a la derecha y la A y la D debajo, en pestañas, con los filtros en una fila de pestañas pequeñas encima de cada gráfica. Miga de pan arriba.
- **Pestaña «Comercio»** junto a Despensa (o dentro de ella): las tres gráficas de §4.4 y la lista.
- **La barra de arriba:** el indicador de despensa del kit («6 casas en ámbar») pasa a la palabra del estado de la comida con su forma y, si las hay, las casas en escasez (§2.4).
- **Lo que Unreal no hace:** calcular estados, rayas, proyecciones ni frases. Todo llega por la interfaz C (puntos, rayas, estado, palabras del texto); Unreal solo dibuja (regla del bloque 3: «Unreal no compone frases»).
- **Lo que tiene que comunicar cada pieza** (para Xoán; el aspecto es suyo): los cinco estados distinguibles **sin color** (forma) y con buen contraste sobre el panel oscuro (≥ 4,5:1, la regla de la maqueta); «sobra» que se lea como **oportunidad** (no como un verde más); el «?» de lo que no te cuentan; la proyección que se lea como **incierta** (franja que se abre, trazo discontinuo, nunca una línea firme); las marcas de siega, siembra, matanza y cambios de casa con icono; las franjas de estado detrás, tenues, para no tapar la línea.

## 6. Interacción con otros sistemas

| Sistema | Qué lee la despensa | Cambia |
|---|---|---|
| Comida (`FoodSystem`) | clases, bellota, reserva, simiente, cabezas, ración de la semana, previsión, leche y carne previstas, `plan_castro_herd` | Nada (solo lectura) |
| Trueque (`trade_rules`, E3) | el tramo «le sobra» (S = 2 × M) y lo que se suele dar | Una sola definición de S con la despensa |
| Ayuda y deuda (E2) | sucesos 90–94 del registro, `deudas` | Nada |
| Construcción | `pile_demand`, `pile_short` | Nada |
| Zonas | `wood_days`, leñera, montón | Nada |
| Asamblea y mando | la confianza de cada casa (solo al pedir la vista o al avisar) | Nada |
| Texto e interfaz C | todo lo de arriba, ya redondeado con lo que sabes | El sobre de la partida (la historia, P1380) |

- **Ninguna huella cambia** (la despensa sigue sin estado de partida): DV9.
- **Lo que decide el jugador no cambia** respecto a E1–E3: la despensa v2 ordena la información y lleva a las órdenes que ya existen (900, 901, 902, 910, la asamblea).

## 7. Encargos, por orden

### 7.1 Antía (núcleo, interfaz C y texto)

| Paso | Qué | Criterio | Prueba «se ve» (P1346; `sim/tests/guiones/se_ve/`) | Esfuerzo (mío; el de Antía manda) |
|---|---|---|---|---|
| **D0** | Volcado de la despensa de hoy a JSON (`despensa exportar <archivo>` o una opción de `galsim_texto`), para que Xoán empiece la maqueta con datos reales | El JSON trae casas, cosas, rayas y 56 días de historia | — | 1 día |
| **D1** | Los cinco estados (§2): rayas C y S, `larder_rules::state`, `despensa.json` (`corto_plazo_dias`, `ganado_escasez`, `lena_escasez_dias`, categorías con código fijo), S compartido con `trade_rules`, estado del castro, aviso de escasez, histéresis | DV1–DV5, DV9; E-M2, E-M2c, E-M13, E-M14, DS1–DS3 siguen | `despensa_estados.txt`: `# espera:` «JUSTO POR AHORA» de una casa con comida para menos de la siega y más de 30 días; `# no-espera:` «ROJO», «ámbar», «verde» | 1 semana |
| **D2** | La historia (§4.7): diaria 35 días y semanal 104 semanas, la casa que sigue, guardar y cargar (cierra P1184 y P1212) | DV7, DV8 | `despensa_cargar.txt`: guardar en la mitad, cargar y `grafica comida anio`: las mismas líneas | 1 semana |
| **D3** | La proyección (§4.6), función pura | DV6 | `despensa_prevision.txt`: «el mes que viene» con «sin contar robos» y dos cifras en cada línea | 3–4 días |
| **D4** | El texto (§5.1): `despensa` por categorías, `despensa <categoría>`, `grafica …` (también `grafica castro`, §4.3 bis), `despensa tabla`; `texto_despensa` al día | SV de los tres guiones; DV1 en el texto | `despensa_categoria.txt`: `despensa comida` con «escanda», «cebada», «habas», «bellota» y «reserva apartada»; `grafica castro` con «Quién tira del total» | 1 semana |
| **D5** | Interfaz C (bloque 4 ampliado): estados y tarjetas, «qué hay», barras por casa, series con sus rayas, la cuenta de casas por estado y la holgura de cada casa (gráfica D), proyección; estructuras de tamaño fijo en `c_api_smoke.c`; `texto_interfaz_despensa` idéntico | Las cifras de la interfaz = las del texto, byte a byte | la de `texto_interfaz` | 1 semana |
| **D6** | Comercio (§4.4), cuando la E3b esté en main: las tres gráficas desde el registro y la memoria de lo que se suele dar | DV10 | `comercio.txt`: `grafica comercio` con un cambio y un préstamo del año | 3–4 días |
| **D7** | Unreal: tarjetas, categoría, gráficas A, B y D, filtros; Comercio según la pregunta 51 | Captura de cada pantalla y prueba en el PC | — | 2–3 semanas (según la 51) |

- **Si algo no cumple, en este orden:** DV3 (demasiado «escasez» o «justo por ahora» en un castro asentado, P1389) → primero mirar DV5 (si los estados siguen ordenando el riesgo, el reparto es la economía, no la raya: me lo pasáis) y solo después `corto_plazo_dias` 30 → 21; DV3 («sobra» que no sale nunca en 20 años) → me lo pasáis antes de tocar S (S es la del trueque: cambiarla cambia el trueque); DV2 → `histeresis` 0,10; DV6 (la franja no acierta) → ensanchar con el ruido de la casa (`rest_sd`) antes que cambiar percentiles; DV8 → bajar la diaria a 31 días.

### 7.2 Xoán (maqueta visual con datos reales, antes de Unreal)

| Paso | Qué | Con qué datos | Para cuándo |
|---|---|---|---|
| **X1** | Cinco formas y colores de estado (también la versión «?») y su contraste sobre el panel del kit | — | con D1 |
| **X2** | Maqueta del panel: tarjetas del castro, categoría Comida abierta (qué hay, barras por casa, gráfica A con proyección), el castro en conjunto (gráfica D con «quién tira»), ficha de una casa, una cosa (escanda de Burnus) y Comercio | El JSON de D0 (y el de D2 cuando esté, para «último año»); la semilla 42 de `interfaz_kit/guion_gestor.txt` | antes de D7: **se enseña al director** |
| **X3** | Piezas del kit para Unreal: ejes, franjas de estado, franja de proyección, barras apiladas, marcadores (siega, siembra, matanza, boda, muerte), filtros en pestaña, miga de pan | — | antes de D7 |

- **Criterio de X2:** los números de la maqueta salen del JSON (ninguno inventado), las palabras son las del texto y de Iria, y la lámina dice qué es real y qué no (como el kit de hoy).

## 8. Métricas para comprobarlo en la simulación

Con `galsim_economy_criteria --despensa2 --comprobar` (nombre, Antía), 100 partidas × 2 años y 20 × 20 años, años normales y malos.

| # | Qué mide | Objetivo |
|---|---|---|
| **DV1** · una sola voz | El estado de cada casa y cosa en la barra, las tarjetas, la categoría, la ficha, la tabla y el último punto de la gráfica; **DV1b** (P1440, §2.5): la palabra frente a la cantidad y las rayas dichas a su lado | 0 diferencias; DV1b 0 contradicciones (la histéresis, con su nota) |
| **DV2** · no parpadea (P1401) | Cambios de estado por casa y cosa al mes | media ≤ 2; ninguna > 6 **fuera de los 30 días antes de la siega de invierno**; en esos 30 días, ninguna > 10 y se informa aparte (comida). Se mide tras recalcular a diario el suelo de lo sembrado en esos 30 días (sin diente de sierra en J). Si en la demo se lee como parpadeo: un estado de comida dura al menos 3 días antes de volver al anterior, salvo la escasez por ración |
| **DV3** · reparto sano (P1389) | Casa-días de comida por estado, en tres tandas: **castro asentado** (del día 730 en adelante, años normales), **fundación** (los 730 primeros días, años normales) y **años malos** (`year_class` del año agrícola en curso distinto de normal); tabla por mes en las tres | Asentado: escasez ≤ 5 %, justo por ahora ≤ 20 % (medido: 2,3 % y 8,5 %). Fundación: escasez ≤ 8 %, justo por ahora ≤ 35 % (4,0 % y 23,4 %). Cualquier mes de años normales: escasez ≤ 20 % (máximo 12 %). Años malos: se informa. «Sobra» aparece en ≥ 30 % de las partidas de 20 años algún otoño |
| **DV4** · la palabra y el trueque (P1400) | a) La casa **a la que se pide**, en lo que da; b) la casa **que pide**, en lo que da; c) quien recibe, en lo que recibe. El estado, el del mismo día y con la misma foto del nivel del ganado que el trueque (una sola definición) | a) 100 % en «para un año malo» o «sobra» (es el suelo de §17.2); b) se informa por estado, y 0 casos fuera de la excepción de §17.2 (con falta de comida, ganado por encima de `ganado_rojo`; con hambre, hasta la última cabeza); c) ≥ 90 % en escasez, justo por ahora o suficiente |
| **DV5** · el orden del riesgo (P1389) | Casas en escasez el día d: raciona (come a menos del 100 %), hambre o ayuda en los 30 días siguientes; justo por ahora y suficiente: lo mismo antes de la siega. Años normales y malos aparte | escasez ≥ 75 % (medido 87 %); justo por ahora ≥ 60 % (86 %); suficiente ≤ 35 % (22 %); para un año malo y sobra ≤ 5 % (1 % y 0 %); suficiente < justo por ahora |
| **DV6** · la proyección acierta | Lo que hay a 30 días dentro de la franja | ≥ 80 % sin robo, fuego ni trato; ≥ 65 % con todo; anchura media ≤ 25 % |
| **DV7** · sobrevive a cargar | Las gráficas, la flecha y los estados tras guardar y cargar | idénticas byte a byte |
| **DV8** · coste | ns por persona-día de la despensa; tamaño del archivo | ≤ 80 ns (+5 lo semanal); ≤ 64 KB más a los 20 años |
| **DV9** · solo lectura | Huellas de oro, de la fundación, del texto y de los criterios | sin cambios |
| **DV2b** · la simiente que va y viene (P1402) | Cambios de estado de la simiente por casa, cultivo y mes, años normales y malos | ninguna > 6 (sin excepción); media ≤ 2. **Regla:** la simiente **sube** de estado solo si se mantiene arriba (con el 1,05 de §2.3) **14 días seguidos**; **baja** al momento. Si no cumple: 21 días |
| **DV11** · el castro en conjunto cuadra | La cuenta de casas por estado de la gráfica D frente a los estados de cada casa ese día; la suma de los cambios de holgura de «quién tira» frente al cambio de la holgura del castro | 0 diferencias |
| **DV10** · comercio cuadra | Movimientos de la gráfica C frente a los sucesos 90–94 y 100–102 del registro | iguales |

**P1402 · La simiente de los mijos no parpadea (provisional).** Con P1401, la simiente de los mijos llegaba a 9 cambios al mes en enero–marzo (14 casa-meses de 100 partidas, casi todos de años malos): la casa se come su último grano, la simiente deja de estar cubierta y la ayuda semanal de un pariente la vuelve a cubrir. No se acepta como excepción (a): nueve cambios al mes es justo el parpadeo que DV2 quiere evitar, y en el peor momento, cuando el jugador más mira esa casa. Tampoco basta subir la histéresis (b): la ayuda cubre lo justo, así que cualquier margen fijo se cruza igual cada semana. Se aplica una duración **asimétrica** (c, con el patrón de la escasez por ración de §2.3): **bajar es inmediato** (la mala noticia no se retrasa) y **subir exige 14 días seguidos** por encima de la raya × 1,05. Una casa que vive de la ayuda semana a semana se queda en su estado bajo, que es la verdad: su simiente depende de otros. Se mide en DV2b.

**P1404 · DV2 de la comida: se aplica ya la permanencia de 3 días (provisional).** Con P1401 y sin la leche, la comida da 7 cambios en un mes fuera de los 30 días antes de la siega (main, igual). No se sube el tope a 7: sería mover la raya para que pase. Se aplica la palanca prevista: **un estado de comida dura al menos 3 días antes de volver al anterior**; bajar a escasez por ración es inmediato (la mala noticia no se retrasa). Es de la despensa, que es de solo lectura: no cambia la simulación (DV9). **Criterio:** DV2 tal cual (media ≤ 2; ninguna > 6 fuera de los 30 días; ≤ 10 dentro). Si sigue en 7, 5 días, y si tampoco, me lo pasáis.

**P1664 · DV2 en años malos (provisional, 26-12).** Con la permanencia de 5 días, DV2 da un máximo de 6 en la tanda corta y de 4 en la larga, pero de 8 en la de años malos (comida). Con 7 días, la tanda de años malos sola da 6, pero la medida completa sigue en 8: la palanca de P1404 ya no basta. En un año malo, la casa que raciona y vive de la ayuda semanal cambia de estado de verdad. Por eso DV2 se juzga por tanda: años normales, ninguna por encima de 6; años malos, hasta 8, y se informa la casa-mes. Si en la demo se lee como parpadeo, la comida solo sube tras 7 días seguidos por encima de la raya (la regla asimétrica de P1402).

**P1405 · La anchura de DV6 se mide sobre el centro de la franja (provisional).** Lo que dice la franja al jugador es «entre X e Y»: su anchura se juzga contra lo que ella misma anuncia (centro), no contra lo que hay hoy, que antes de la siega es poco y hace parecer ancha una franja que solo recoge la cosecha que viene. **Criterio:** anchura (alto − bajo) / centro ≤ 25 % de media (hoy 7,7 %: cumple); la medida sobre lo de hoy (33 %) se informa sin juzgar, partida en «con siega en los 30 días» y «sin». Aciertos de hoy (90,2 % y 82,7 %) cumplen.

## 9. Riesgos

- **Cinco estados son más que tres:** si las palabras no se entienden solas, el jugador vuelve a mirar cifras. Por eso cada estado lleva forma, palabra y, al pasar el ratón, su frase larga («no llega a la siega, pero sí a las próximas semanas»). Se mide en la demo: ¿sabe el director qué hacer con una casa en «justo por ahora» sin preguntar?
- **«Para un año malo» puede ser lo normal** casi todo el año (como el verde de E1): está bien si «sobra» y «suficiente» se mueven alrededor; DV3 lo vigila.
- **«Sobra» crece con los años y antes de la siega (medido, P1389):** en un castro asentado es el 45 % de los casa-días y el 71–77 % en junio y julio, porque cerca de la siega J es pequeño (14 días) y S = 2,5 × J. Es coherente (lo que pasa de llegar a la siega sobra), pero si en la demo «sobra» se lee como «rica» en julio, o el trueque de julio se dispara, se mira con Breogán antes de tocar S. Lo mismo con el ganado: el estado de la casa es su especie peor, y el cerdo (5,4 % de escasez y 18,5 % de justo por ahora tras la matanza) mandaría en la tarjeta.
- **«Sobra» atado al trueque:** si un día se cambia el tramo del trueque, cambia la despensa. Es a propósito (una sola definición), pero hay que saberlo.
- **Gráficas con información imperfecta:** una casa con poca confianza se ve como una franja ancha; puede parecer un fallo. La leyenda lo dice («no te lo cuentan todo») y el códice lo explica.
- **Coste en la demo:** D0–D7 son unas 6–8 semanas de Antía y 1–2 de Xoán. Sin decidir qué entra, U3a se retrasa (pregunta 51).
- **El «año pasado»** no existe en la demo (un año de juego): el filtro «último año» enseña lo que hay desde el principio, rotulado.

## 10. Pregunta para el director

**51 · ¿Qué parte de la despensa nueva entra en la demo de Unreal?** (en `pendientes.md`)

- **a)** Toda: estados, categorías, las tres gráficas y el comercio. U3a (16-4) se retrasa unas 3 semanas. El comercio no estaba en la demo («Fuera: el comercio», `demo-unreal.md` §2.3).
- **b) ★** Estados, categorías, la gráfica de cada casa, la del castro en conjunto y la de existencias con el mes que viene; el comercio, en el texto, y en Unreal después de la demo. U3a se retrasa como mucho 1 semana, que se recupera en U5.
- **c)** En la demo, solo estados y categorías (sin gráficas); las gráficas, después. U3a no se mueve.

Posturas (las razono yo; Breogán las confirma con cada uno): **Roi, b**: lo que hace la despensa más útil es bajar de la tarjeta a la casa que va mal, y eso son la gráfica B y la D (que tú pediste); la A con el mes que viene es la que contesta «¿llegamos?». El comercio pide el trueque entero en Unreal, que no está en la demo. **Antía y Xoán: por confirmar** (D0–D4 son del texto y salen igual con cualquier opción). **Iria:** sin postura histórica. **Al día el 23-12** con la maqueta X2 de Xoán (`docs/capturas/interfaz/despensa-v2-*.jpg`): la b es la maqueta sin la pestaña Tratos; el texto de la pregunta, en `pendientes.md`, y su coste en el calendario nuevo, en `demo-unreal.md` §15.

**Más adelante, el almacén común del castro** (ampliación de 0084, punto 7; §2.8): cuando llegue la investigación de Iria, preparo yo la pregunta con sus opciones y las posturas de cada departamento. Hoy no se pregunta.

## 11. Para Iria [→ IRIA]

1. **Las palabras de los estados**, cortas para la tarjeta y largas para el ratón (son de la interfaz del organizador, no voz de la gente, como «lo justo» en E1):
   - **Escasez** — «Se acaba en unas semanas» (o «ya están racionando»).
   - **Justo por ahora** — «No llega a la siega, pero sí a las próximas semanas». (Del director: «suficiente a corto plazo»; propongo la corta porque cabe en la tarjeta.)
   - **Suficiente** — «Llega a la siega».
   - **Para un año malo** — «Llega a la siega y aguantaría una mala cosecha». (Del director: «preparados para largo plazo»; propongo nombrar el golpe, que es lo que mide el margen.)
   - **Sobra** — «Le sobra: podría dar o cambiar». (Del director: «sobra o posibilidad de comerciar»; ¿«comerciar» encaja sin mercado ni moneda, o mejor «cambiar»?)
   - Para la leña: «sobra: nadie tiene que ir a por leña»; para la simiente, «sembrada».
2. **Los rótulos de las categorías:** Comida, Simiente, Ganado, Leña, Obra (¿o «Materiales de obra»?), Herramientas, Sal, Tejidos y lana, Cerámica, Metal, «Oro y adornos» (¿o «Orfebrería», que es el oficio y no la cosa?).
3. **Las frases nuevas:** el aviso de escasez en las tres voces (§2.6); «podría dar unos N kg de …» (§2.7); «Sin contar robos, fuegos, tratos ni lo que decida la asamblea.» (§4.6); «no te lo cuentan todo» (§4.2); las marcas de la gráfica («se casa Medama y se va»).
4. **«Comercio»** como nombre de la pestaña dentro del castro (¿«Lo que se mueve», «Cambios»?).

## 12. Provisionales de detalle (P1361–P1390)

Todas en `provisionales.md`. Resumen: P1361 una regla de cuatro rayas para todo; P1362 comida (30 días y ración < 80 %); P1363 simiente en cuatro estados; P1364 ganado (25 %, 50, 90, 180; sin «sin hembra», P1390); P1365 leña (3, 7, 14/10, 2 × M); P1366 obra (parada por material); P1367 categorías sin «lo justo», sin estado; P1368 histéresis; P1369 estado del castro y barra; P1370 con lo que sabes y avisos; P1371 «sobra» lleva al trueque; P1372 palabras y formas (Iria, Xoán); P1373 categorías y su orden; P1374 cómo se baja; P1375 gráfica A; P1376 gráfica B; P1377 gráfica C; P1378 filtros; P1379 proyección; P1380 historia guardada; P1381 texto; P1382 Unreal; P1383 Una vida; P1384 criterios DV1–DV11; P1385 orden del encargo; P1389 la raya C cerca de la siega y DV3 por tandas; P1390 ganado sin «sin hembra»; P1386 gráfica D, el castro en conjunto y quién tira del total; P1387 hueco del almacén común (pendiente de Iria y de la pregunta al director).


## 12. Revisión de Iria (22-12): lo que se aplica

Visto bueno con tres cambios, que acepta Breogán:
1. **«Sobra»** se queda en la tarjeta, y la frase larga pasa a ser «Le sobra: podría dar o cambiar». Hubo intercambio, regalo y trueque [CONSENSO]; Estrabón III 3,7 habla de trueque o de láminas de plata, y es fuente romana, a leer con cautela. «Comerciar» no es anacrónico, pero sugiere un mercado.
2. **La pestaña «Comercio» pasa a llamarse «Tratos»** (cambios, préstamos, deudas y regalos), y la gráfica C, «Tratos».
3. **Las categorías:** «Obra» (no «Materiales de obra») y «Oro y adornos» (no «Orfebrería»).

Los demás estados («Escasez», «Justo por ahora», «Suficiente», «Para un año malo») y las frases de §11.3 están bien. Iria no ha leído §2.6, §2.7 y §4.2 en su contexto: se revisan sobre la maqueta.


## 13. Tras la QA 4 de Uxía (Roi, 25-12-2026; P1535–P1537)

_Lo completo, en `calidad-0082.md` §17. Aquí, lo que cambia de este documento._
- **P1535 · Una sola palabra para la comida de una casa en todas las pantallas:** la del estado (exacto, DV1b) y «llega a la siega» o no, con `J₀` (lo justo hasta la siega sin el suelo de 14 días de `dias_minimos_comida`; fuera de los últimos 14 días, J₀ = J). Si llega, nunca fecha; si no, la fecha de P1296, nunca después de la siega. La barra (§2.4), `larder_header`, los avisos (el de «no llega a la siega» sale con J₀, no al cruzar J), la concordia (escasez o justo por ahora frente a sobra con S × 1,05) y las frases de la gente leen lo mismo. J₀ no se enseña como cifra.
- **P1536 · El corte por comida:** entrar en escasez sin llegar a la siega (cambia la última frase de §2.6).
- **P1537 · «Lo justo» es J en kilos de verdad, y a su lado siempre la cantidad del estado** (con la bellota, sin reserva ni simiente), con la misma función y el mismo redondeo en ficha, gráfica, tabla, tarjeta y volcado; «← hoy» es hoy; el rótulo de la historia dice «Comida con la bellota»; la proyección que cruza la siega (§4.6) marca la siega, dibuja lo justo como escalón y dice «Tras la siega, lo justo es lo de un año entero: hasta la siega del año que viene.» [→ IRIA].
- **Criterios:** DS1–DS3 leen también las Novedades, la concordia y las razones de la asamblea: 0 casa-días con «llega» en una pantalla y «no llega» en otra, y 0 con otra palabra de estado.

## 14. La simiente de tu casa con la misma cuenta que el trueque (Roi, 27-12-2026; P1772; provisional, 0020 §2; sin medir)

**El problema.** Con P1761, decir que a una casa le falta simiente, contestar «… tenemos» y prestar simiente usan una sola definición: `trade_rules::seed_short`, que cuenta lo apartado más el grano de ese cultivo frente a lo justo con su margen. La tarjeta de la despensa sigue con su cuenta vieja. Mira solo lo apartado, y da por cubierta la falta con **cualquier** comida que sobre (P1017) o con su grano si falta menos de 1 kg (P1204). Así pasan dos cosas que se notan al jugar:
- una casa con escanda de sobra en grano sale con su simiente de escanda en escasez, y luego contesta «Escanda tenemos.»;
- una casa con cebada de sobra y nada de mijo sale con el mijo en «justo por ahora · saldrá de su comida», pero en la siembra siembra menos (suceso 95), porque la simiente que falta solo sale de su propio cultivo (E2s). La despensa promete algo que no pasa.

**P1772 · La tarjeta de la simiente pasa a la misma definición.** Lo que se mide es **lo que tiene para sembrar**: `seed_held` (lo apartado más el grano de ese cultivo), siempre frente a las mismas cifras que usa el trueque:
| Estado | Cuándo | Qué dice |
|---|---|---|
| Escasez | lo que tiene para sembrar < lo justo de la simiente, y faltan `casi_nada_simiente_kg` o más (P1204 se queda con ese sentido) | «no llega para sembrarlo todo» |
| Justo por ahora | por encima de eso, pero por debajo de lo justo con su margen (`seed_keep_g`): es justo `seed_short` | «llega para sembrar, sin margen» |
| Suficiente | ≥ lo justo con su margen | — |
| Sembrada | fuera de su ventana, como hoy | — |

- **Rayas:** C = lo justo (menos `casi_nada_simiente_kg`), J = `seed_keep_g`, sin M ni S: la simiente se queda con tres estados en su ventana y «sembrada» fuera de ella (ya no tenía «sobra»; ahora tampoco tiene «para un año malo»). Así, «escasez o justo por ahora» es exactamente `seed_short`, y lo que se dice de la casa no contradice su tarjeta.
- **Lo que se pierde de P1017 se dice en una línea:** si lo apartado no llega a lo justo y el grano lo cubre, la ficha y la tabla añaden «(lo que falta saldrá de su grano de {cultivo})». Es un detalle de la línea, no un estado. La falta que solo cubriría **otra** comida ya no cuenta como cubierta: es escasez, y la salida es el trueque o un préstamo de simiente. Eso es una decisión para el jugador, no una promesa falsa.
- **La ventana se queda como está:** de la siega a la siembra. La tarjeta de tu casa sirve para ver venir la siembra, y fuera de los `pedir_simiente_dias` nadie dice nada de la simiente de nadie, así que no hay nada que contradecir. La cuenta, eso sí, es la misma todo el tiempo.
- **Se quedan:** P1402 (sube tras 14 días seguidos, baja al momento), los avisos y las paradas de simiente (`food_cuts`, que ya leen la escasez dentro de la ventana de pedir), la barra de arriba y la tarjeta del castro (suma y casas por estado).
- **Riesgo:** el grano de ese cultivo cuenta en la comida y en la simiente a la vez. Una casa en escasez de comida con escanda puede salir «suficiente» de simiente, y si se come el grano, la simiente baja al momento (P1402). Es lo que hace el trueque, y la comida en escasez se dice primero (barra y avisos).

**Criterio para @Antía (en `--despensa2`, sin tanda nueva):**
- **DV12a:** en cada casa, día y cultivo dentro de la ventana de la simiente, (estado ≤ justo por ahora) ⇔ `seed_short(seed_held, seed_keep_g)`. Desacuerdos que no expliquen los 14 días de P1402: **0**.
- **DV12b:** días con escasez de simiente cuando lo apartado más su grano llega a lo justo: **0**. Con esto, el criterio SIMIENTE de `--e1` sale solo.
- **DV2b**, DV1b y DS1–DS3 siguen cumpliendo.
- **TM3b**, con su parte de P1761, igual o mejor.
- **Caso «se ve» `despensa_simiente_grano`:** una casa con lo apartado corto y grano de escanda que lo cubre sale «suficiente» o «justo por ahora», con «saldrá de su grano de escanda», y nunca «escasez». Otra, sin mijo y con cebada de sobra, sale con el mijo en escasez.
