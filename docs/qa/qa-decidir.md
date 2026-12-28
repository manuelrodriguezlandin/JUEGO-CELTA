# QA · Decidir: ¿cuánto hay que leer para poder jugar?

**Uxía (QA), 27-12-2026.** Rama `claude/uxia-qa-decidir`, partiendo de `claude/vigilant-euler-9wrezh`. Encargo de Breogán tras lo que dijo el director: «no es intuitivo jugar, tomas una decisión o quieres hacer algo y ves textos larguísimos y parece imposible tomar una decisión; el juego se inicia y ves que se pueden hacer cosas pero luego hacerlas no es posible o no es intuitivo».

He jugado como alguien que no lo ha visto nunca. No he tocado código.

## Cómo lo he medido

- `galsim_texto` compilado en `build/uxia-decidir`, siempre con `--guion`, `< /dev/null` y `timeout`.
- **Partidas:**
  - un año de novata (`docs/qa/qa-decidir/novata_un_ano.txt`, semilla 42);
  - cinco años solo con «seguir hasta aviso», para ver qué paradas salen solas (`paradas_solas.txt`);
  - lo que escribiría alguien nuevo (`lo_que_escribiria.txt`);
  - los guiones de `sim/tests/guiones/`: robo, llegada, regalo, trueque, zonas, despensa, deudas, mando, monte, una_vida, visita, pleito, robo_vida, mesa y pide_vida;
  - ocho casos de `se_ve/`, con sus opciones: robo_investigacion, robo_ir_a_por_corta, comida_corte, prestar_simiente, sitios_elegir, zonas_rechazo, robo_acusar_pronto y robo_pista_fuerte.
- **Palabras:** las cuento con `docs/qa/qa-decidir/entre.py` (palabras entre dos marcas, desde lo que corta el tiempo hasta la primera opción) y `cuenta.py` (palabras por orden). Una palabra es lo que hay entre espacios, cifras incluidas.
- **Referencia:** a la velocidad normal de lectura en pantalla (unas 200 palabras por minuto), 1 000 palabras son **5 minutos de lectura antes de poder decidir**.
- **Unreal:** he mirado las capturas de `docs/capturas/unreal/` (robo con botones, robos, sitios, «Tú», zonas). Las frases son las mismas del texto.

## Las cifras gordas

| Medida | Cifra |
|---|---|
| Pantalla de inicio, antes de la primera orden | **1 106 palabras**, con 3 decisiones mezcladas |
| Un parte de «seguir» (mediana de 8 en un año) | **~1 050 palabras** (611–1 141) |
| `ayuda` | **1 251 palabras, 54 órdenes**. «ayuda prestar» devuelve la ayuda entera |
| Paradas en 5 años de «seguir hasta aviso» | **40**, de las que **10 no piden nada** (9 muertes y 1 mal de pecho) |
| Paradas con la orden escrita en la primera línea | **4 de 40** (las de escasez) |
| Momentos de decidir que **no** paran el tiempo | llegada de gente de fuera, «no» a un encargo o a un campo, regalo, trueque, quema (salvo el viento) |
| Una vida: palabras por franja (media de 69 bloques) | **45**: aquí sí se lee bien |
| Una vida: lista de órdenes repetida en cada franja | **43 palabras, 19 órdenes**, siempre las mismas |

**En resumen:** Una vida se juega. El común, no: cada decisión llega al final de un parte de unas mil palabras, y la mitad de lo que puedes hacer no te lo ofrece nadie; tienes que saber que existe y escribir su orden.

## Inventario de los momentos de decidir

«Palabras» son las que hay desde lo que corta (o desde el principio del parte) hasta la primera opción. Entre paréntesis, solo la tarjeta de la decisión.

| # | Momento | ¿Para el tiempo? | Palabras hasta la 1.ª opción | Opciones | ¿Cómo se sabe la orden? | Qué no entendí | Qué quise hacer y no pude |
|---|---|---|---|---|---|---|---|
| 1 | **Inicio** (meta, asamblea y sitios a la vez) | Sí, es el día 0 | **493** hasta la meta, **841** hasta los sitios y **1 090** hasta la orden de sitio | meta 2 + propuestas 16 + 9 casas × 13 sitios | Cada bloque acaba con su «Escribe…» | Qué urge (los sitios se pierden mañana; la meta aguanta hasta junio) | Elegir con «1» o «a»: «No entiendo» |
| 2 | **Víspera de asamblea** | Sí | **760** (952 hasta la línea que dice cómo proponer) | 4–5 propuestas, 15–17 opciones | `sondear/proponer <id_con_guion> <letra>` | Qué consecuencia tiene cada letra; «·» es lo que harían sin ti, pero no sé qué pasa si gano | Ver de un vistazo qué saldría de cada opción: un sondeo da ~200 palabras (280 con «insistir») y verlo todo son ~15 sondeos, unas **3 000 palabras** |
| 3 | **Robo de esta noche** (El común) | Sí | **496–858** (tarjeta: 169) | 3 decisiones en una: perseguir (3), encuentro (4) y si sueltan (2) | Viene escrita en la tarjeta | Que la 2.ª y la 3.ª solo valen si los alcanzan; «juntar 5»: ¿cinco qué? | — |
| 4 | **Robo de esta noche** (Una vida) | Sí | **137** | Las mismas | Viene escrita | — | — (es la versión buena del 3) |
| 5 | **Lo que se sabe del robo** (caso) | Sí | **332** | 1 («ir-a-por 2») o esperar | Escrita | — | — |
| 6 | **`robos`** (acusar, ver ganado, preguntar) | No: hay que saber escribir «robos» | 34 dentro de la pantalla | 4 caminos | `preguntar Vecius 1 4`: tres argumentos, dos de ellos números que significan cosas distintas | «(os habláis)» seis veces seguidas | — |
| 7 | **Llegada de gente de fuera** | **No.** Llega el 1 de junio y se ve el 20, en la víspera | **972** hasta «acoger 1 si» | 3 (sí, no, dejar), claras | Escrita al final de la tabla | — | Enterarme el día que llegó |
| 8 | **Sitio de la cabaña** | Sí (día 0) | **841 / 1 090** (tarjeta: ~250) | 13 sitios por casa | `sitio <casa> <n.º>` | El 11 es «el de junto al agua» en la tarjeta y «bueno · llano» en `sitios Vecius`, donde el «agua» es el 7 | «sitio vecius llano» → «No hay ningún sitio con ese número» |
| 9 | **«No» a un encargo** (mando) | No: va en Novedades | **395** | 3: dejarlo, a otra casa, mandar | Escrita: «mandar 43» | Burnus no lleva número en ninguna otra parte; «Mandar · 10» (10 de prestigio) | — |
| 10 | **«No» a un campo** (zonas) | No: va en Novedades | **219** | «Déjalo, quítalo o mándalo, si te siguen» | Solo «zona quitar 11» | Cómo se manda; además, con «Te escuchan» no se puede | Mandarlo |
| 11 | **Escasez: no llega a la siega** | Sí | **0**: la orden va en la línea del corte («prestar Camalus Burnus») | 1 | Escrita | Por qué Burnus, si la que «se acaba ya» y pasa hambre es Vecius | Saber cuánto se presta y qué pasa si no hago nada. Corta **4 veces en 5 semanas** con lo mismo |
| 12 | **Simiente prestada** | Sí (a la escasez) | Víspera entera (~1 000) | 1 | `prestar Burnus 74 simiente habas` | «Mearus, el de Vereus», «Mearus, el mayor», «Mearus [22]» y «Mearus [74]», en la misma pantalla | — |
| 13 | **Trueque** (El común, «cambiar») | No hay momento | — | — | `cambiar Deocena Burnus ovejas por 25 cebada` (6 piezas, sin pista de cantidad salvo `trueque`, 221 palabras) | La respuesta, una semana después: «no te hizo caso» o «se ofendió contigo» | Ver qué quiere cada casa |
| 14 | **Mesa del trueque** (Una vida) | No (orden `mesa`) | **142** | Ofrecer o tantear | Escrita | «De esa casa aún no se dice nada»; «más de cesto y medio» | Saber qué necesitan ellos |
| 15 | **Charla** (Una vida) | A veces | **57–66** | 3, numeradas y claras | `responder 1 2` (dos números) | Por qué dos números aquí y uno solo en el préstamo | — (90 charlas en un año en pleito; la mayoría no pesa) |
| 16 | **Préstamo que te piden** (Una vida) | Sí | **57** | 3 | `responder 2` | Cuánto piden y cuánto tenemos | — |
| 17 | **Regalo / convite** | No hay momento: va dentro de la víspera | víspera (~950) + sondeo **323** | Vecino × cantidad × cosa | Dos sintaxis: `proponer para_fuera a meira 80 cebada` (menú) y `proponer regalo meira 80 cebada` (ayuda) | Ver «cifras que no cuadran» abajo | Saber cuánto es razonable dar |
| 18 | **Quema** | Solo la víspera con viento | **239**, y **ninguna opción** | — | `quemar <sitio> [trozo] [mañana]` | `monte` (278 palabras) no dice qué conviene quemar ni por qué | Que me propusiera algo |
| 19 | **Muerte / mal de pecho** | Sí | ~150–1 000 | **0** | — | Para qué me para | — |
| 20 | **Una vida, cada franja** | Sí | 45 de media | 19 órdenes en lista | La lista de 43 palabras se repite tras cada franja | — | — |

## Las 10 peores, ordenadas

1. **La víspera de la asamblea: 760 palabras hasta la primera opción y 15–17 opciones sin consecuencias.** Para comparar opciones con sondeos hay que leer unas 3 000 palabras.
   *Cómo debería ser:* una tarjeta por propuesta, con sus 2–4 opciones, una línea de efecto en cada una y «saldría / va justo / no sale» al lado, sin sondear. El parte va aparte, plegado.
2. **La pantalla de inicio: 1 106 palabras con tres decisiones mezcladas** (meta, 5 propuestas y sitios) antes de dar un solo paso. Lo urgente, los sitios, va lo último.
   *Cómo debería ser:* una decisión cada vez, la que caduca antes primero, con «si no haces nada: …» y un botón de seguir.
3. **El robo en El común: entre 496 y 858 palabras desde el corte hasta la primera opción.** La tarjeta, que no está mal (169 palabras), va debajo de todo el parte y pide tres decisiones a la vez (9 órdenes posibles).
   *Cómo debería ser:* la tarjeta lo primero tras el corte, solo «¿salís?» (ya, juntar o dejar) y el encuentro por defecto, con «cambiar qué hacer si los alcanzan» como segundo paso. La de Una vida (137 palabras) ya es casi eso.
4. **El sitio de la cabaña: 841 palabras hasta la tarjeta y 1 090 hasta la orden.** Los nombres se contradicen entre pantallas (el 11 es «de junto al agua» en una y «llano» en otra) y hay que usar el número: «sitio vecius llano» no vale.
   *Cómo debería ser:* un nombre por sitio en todas las pantallas, aceptar el nombre como orden y que salga primero el día de la fundación (en Unreal, el panel con botones ya va bien encaminado).
5. **La llegada de gente de fuera no para el tiempo.** Llega el 1 de junio y te enteras el 20, en una línea de Novedades, y la decisión está a **972 palabras**.
   *Cómo debería ser:* parar el día que llega, con «Aetura, viuda, con dos hijos, pide sitio · la asamblea es el 21 · a favor | en contra | callar».
6. **El regalo: no hay momento, hay dos sintaxis distintas y las cifras se contradicen.** Para regalar hay que leer la víspera (~950 palabras) y el sondeo (323), y saberse una orden de cuatro piezas.
   *Cómo debería ser:* una opción «regalo» dentro de la asamblea que pregunte a quién (5 botones) y cuánto (pequeño, mediano o grande, con los kilos calculados), y una sola cuenta de lo que pone cada casa.
7. **El «no» a un encargo o a un campo no para el tiempo.** Va enterrado entre unas 40 líneas de Novedades, a 219–395 palabras, con un número de persona («mandar 43») que no se ve en ninguna otra parte. En zonas, «mándalo, si te siguen» no trae la orden y, además, no se puede.
   *Cómo debería ser:* un aviso propio arriba del parte, con las tres salidas como opciones y solo las que se pueden.
8. **La quema: la única parada (239 palabras) no ofrece nada.** `monte` (278) lista trozos pero no aconseja.
   *Cómo debería ser:* «Mañana sopla. ¿Quemáis igual (riesgo de que se escape) o esperáis al primer día bueno?», con dos opciones.
9. **El trueque en El común no tiene momento.** «cambiar» pide seis piezas sin saber qué quiere cada casa, y la respuesta llega días después («no te hizo caso», «se ofendió contigo»). En la mesa de Una vida (142 palabras) no sabes qué necesitan ellos.
   *Cómo debería ser:* que el juego proponga los tratos que tienen sentido («a Medamus le sobran vacas y a Vecius le falta grano: ¿se lo propones?»), con sí y no.
10. **El préstamo: es el mejor corte (la orden va en la primera línea), pero se repite 4 veces en 5 semanas** y propone prestar a Burnus mientras la que pasa hambre es Vecius. No dice cuánto ni qué pasa si no haces nada.
    *Cómo debería ser:* «Vecius pasa hambre. Camalus puede dejarle 4 semanas · prestar | no», una sola vez, y otra solo si cambia algo.

**De propina:**
- 10 de cada 40 paradas no piden nada (muertes): pueden ir como línea destacada del parte sin parar, o parar con «seguir» como única opción.
- La lista de 19 órdenes de Una vida se repite en cada franja; con «ayuda» bastaría.
- `ayuda` son 1 251 palabras: hace falta una ayuda corta, de 10 órdenes, y que «ayuda prestar» dé solo «prestar».

## Cifras que no cuadran y textos raros (para quien toque)

Encontradas jugando. Cada una con cómo reproducirla.

- **Regalo** (`galsim_texto`, día 0, `proponer para_fuera a meira 80 cebada`):
  - dice «Con lo que sobra: llega» con 10 + <5 + <5 + 10 + 20 + 20 + 9 ≈ 70–78 kg de los 80 pedidos;
  - a la vez dice «Pinta mal»;
  - «mucho · unos 9 kg» (Medamus) frente a «algo · unos 20 kg» (Camalus).
  → @Antía / @Roi.
- **Robo** (semilla 42, `paradas_solas.txt`, 30-IV-298 a. C.): la cabecera y el caso dicen «la vaca», y el parte, «volvieron sin las dos vacas» y «quién se llevó las dos vacas». → @Antía.
- **Despensa** (`despensa.txt`, «despensa Reburrus», primera vez): «unos 200 kg · lo justo: unos 200 kg · el margen: unos 200 kg», y «últimas 3 semanas: 300 · 300 · 300 kg». Si el margen es lo que sobra sobre lo justo, 200 no puede ser 200 + 200. → @Antía.
- **Prestigio y comida** (semilla 42, 28-VI-299 a. C.): «9 casas bien (… comen …)» el mismo día en que Vecius «se acaba ya» y raciona al 80 %. → @Roi.
- **Cabecera** (semilla 42, 10-VI-299 a. C.):
  - «Comida: justo por ahora · 3 casas en escasez»;
  - y el 10-VII, «Despensa: comida escasa · llega a la siega» con «Pasan hambre en la casa de Vecius».
  Dos líneas, Comida y Despensa, dicen lo mismo de dos maneras. → @Antía.
- **Sitios** (día 0, semilla 42): el 11 es «el de junto al agua» en la tarjeta y «bueno · llano» en `sitios Vecius`, donde el «agua» es el 7. → @Antía.
- **Meta:** `ayuda` dice «la asamblea de primavera ofrece tres» y el primer año ofrece 2. → @Antía.
- **Nombres repetidos** (semilla 35, `se_ve/prestar_simiente`): «Mearus, el de Vereus», «Mearus, el mayor», «Mearus [22]» y «Mearus [74]», en la misma pantalla. → @Antía.
- **Encargos:** «Hecho: «Mandar a alguien de encargo»» tras un simple `encargo`; suena a que lo has mandado (con prestigio). → @Antía.
- **Préstamo:** `prestar Burnus` el día 0 responde «Aún no se lleva la comida de las casas: avanza un día». → @Antía.

## Unreal

- **Lo bueno:** el robo, `robos` y los sitios ya tienen botones (capturas `robo-botones-portatil.jpg`, `robos-averiguar-portatil.jpg` y `sitios-huellas-herramientas-portatil.jpg`), y la charla de Una vida sale con sus tres respuestas como botones (`tu-y-retratos-portatil.jpg`). Eso es justo lo que pide el director.
- **Lo malo:** el texto es el mismo, así que los botones llegan **debajo de las mismas 169 palabras** de la tarjeta, en letra pequeña.
  - En El común, el robo aparece dentro del panel «Zonas», mezclado con «Nadie corta leña para el castro».
  - «Juntar» son 7 botones (2…8) más «Salir ya» y «No salir».
  - Sigue la caja de «Una orden del texto…» abajo, como si hiciera falta escribir.
  - Las zonas son una lista de botones «Quitar 10. Campo», «Ofrecer 12. Campo»…, todos iguales.
- **Lo que no está en botones:** la asamblea, la llegada, el regalo, el préstamo, la quema y el trueque de El común. Ahí, en Unreal, hay que escribir la orden igual que en el texto.
- **Mientras Unreal no componga frases** (regla de `tecnico.md`), cualquier recorte tiene que hacerse en el texto. Es una buena regla: si lo arreglamos en el texto, se arregla en los dos.

## Mi postura de jugadora: cómo debería verse una decisión

1. **Primero la pregunta, luego el contexto.** Lo que corta el tiempo enseña la decisión arriba, antes del parte; el parte se pliega («novedades» para verlo).
2. **Una pregunta por tarjeta, de 2 a 4 opciones, y menos de 80 palabras hasta la primera.** Cada opción, en una línea: qué haces y qué arriesgas. Las condicionales («si los alcanzan…») van en un segundo paso o por defecto.
3. **Siempre «si no haces nada: …».** Ya está en el robo y es lo mejor que tiene el juego; que esté en todas.
4. **Elegir con el número o la letra que se ve** («1», «b»), no con órdenes de cuatro piezas. En el texto, la orden larga puede seguir valiendo para quien la sepa; en Unreal, un botón por opción.
5. **Todo lo que se puede hacer, ofrecido en su momento.** Si hay un regalo posible, un trato que tiene sentido, una llegada o un «no» que se puede mandar, el juego lo propone. No hace falta haber leído las 1 251 palabras de la ayuda para descubrirlo.
6. **Parar solo para decidir.** Lo que no pide nada (una muerte) se destaca, pero no detiene.
7. **Un nombre por cosa en todas las pantallas** (sitios, casas con el mismo nombre) y una sola cifra por dato.

Esto no cambia ninguna mecánica: es cómo se presenta. Pero el jugador lo nota al jugar, así que el criterio («menos de 80 palabras hasta la primera opción, de 2 a 4 opciones y elegir con un número») debería decidirlo el director o, como provisional, Roi con Breogán.
