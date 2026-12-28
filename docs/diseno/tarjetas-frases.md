# Las frases de las tarjetas · las cinco primeras paradas

_Iria (historia y realismo), 28-12-2026. Rama `claude/iria-tarjetas`. Estado: **propuesta para integrar** (decisión 0098; P1806)._

**Relacionado:** `interfaz-decidir.md` (Roi: partes, topes y tipos), `qa/qa-decidir.md` (Uxía: cada parada con su texto de hoy), las maquetas `capturas/maqueta/decidir-*.png` (Xoán) y la decisión 0098.

---

## 0. Cómo leer este documento

### 0.1 Las reglas que he seguido

1. **La tarjeta nunca afirma más que el texto entero.** Cada consecuencia resume una frase que el texto ya dice (la cito en «De dónde sale»); si el texto no lo dice, la tarjeta tampoco. Lo que la gente no sabe no sale: la tarjeta habla como «Lo que arriesga cada opción» de hoy, nunca con la cifra del núcleo (D3).
2. **Lo [DEBATIDO] y lo [RECONSTRUCCIÓN] no se presentan como hechos.** En estas cinco paradas solo rozan la historia la yunta, el banquete de fin de siega, el del solsticio, el convite y el regalo (§2). Ahí la tarjeta propone, nunca explica la costumbre como dato, y el «¿por qué?» lleva al códice.
3. **Una sola voz.** Uso las palabras del texto: «la casa de Vecius», «lo reclamará», «la lluvia borra las huellas», «te escuchan», «lo justo». Si una tarjeta dice una cosa con otra palabra, el jugador cree que son dos (Uxía, «un nombre por cosa»).
4. **Sin «semanas».** Es un criterio que ya aplico desde la 4b: ni la voz del juego ni la gente cuentan por semanas de siete días. Donde el texto de hoy dice «4 semanas de comida», la tarjeta dice «28 días» (el núcleo puede seguir contando en semanas). Tampoco «tribu», «hórreo», «croa» ni refranes.
5. **Castellano sobrio:** frases enteras y cortas, sin abreviaturas ni signos de fórmula, y los números pequeños en letra cuando el texto los da así («juntar a cinco»).

### 0.2 Los huecos

Entre llaves, lo que pone el núcleo. Cuentan como las palabras con que se llenan; la herramienta mira el caso normal y el más largo.

| Hueco | Qué es | Ejemplo | Palabras (normal / más largo) |
|---|---|---|---|
| `{casa}` | La casa por quien la encabeza, como `conflict_house` | «la casa de Vecius» | 3 / 3 |
| `{cabeza}` | Quien encabeza la casa | «Vecius» | 1 |
| `{persona}`, `{otra}` | Una persona, con el nombre de `unique_name` sin número | «Alluquius» | 1 |
| `{n}`, `{m}` | Un número (en letra si el texto lo dice en letra) | «cinco», «13» | 1 |
| `{vecino}` | La gente de fuera como la nombra el castro (`told_speech`) | «los de abajo» … «los de más allá del monte» | 3 / 6 |
| `{lo}` | El ganado robado (`the_heads`) | «la vaca» … «dos ovejas y una cabra» | 2 / 5 |
| `{sitio}` | El nombre del solar en la tarjeta (`card_site_names`) | «el llano», «el de junto al agua» | 2 / 5 |
| `{campo}` | El campo por su sitio, sin número | «el campo de la vega del río» | 5 / 7 |
| `{fecha}` | Cuándo, como lo dice la despensa (`days_left`) | «a finales de julio» | 3 / 4 |
| `{cultivo}` | El cultivo | «habas» | 1 |
| `{tarea}` | El encargo con su sitio | «explorar en el monte» | 4 / 6 |
| `{razon}` | La respuesta de quien dice que no (`zone_reason_words`) | «No lo veo» … «Si me voy, en casa no queda quien trabaje» | 3 / 9 |
| `{palabra}` | Una palabra de estado o de confianza | «bastante», «escasez» | 1 |
| `{resultado}` | El «Resultado probable» del sondeo | «saldría», «va justo», «no sale» | 1 / 2 |
| `{alcance}`, `{fuerza}` | La versión corta de «Lo que arriesga cada opción» (§4.0) | «probablemente tarde» · «seguramente igualados» | 3 / 4 · 2 / 3 |
| `{cuando}` | Cuándo salen | «al alba», «esta noche», «por la tarde» | 2 / 4 |
| `{propuesta}` | El título de una propuesta | «¿Techo o campo primero?» | 3 / 5 |
| `{kg}` | Los kilos, como los dice el texto | «unos 80» | 2 |
| `{cosa}` | Lo que se da | «cebada», «dos ovejas» | 1 / 3 |

### 0.3 La cuenta

Cada tarjeta lleva su línea **Cuenta**, escrita por `docs/diseno/tarjetas-frases/cuenta.py --escribir`. Cuenta como el `decidir.py` de Xoán: título, situación, fichas, verbos, consecuencias, «Si no decides:», su línea y «¿Por qué?». Una variante (T1.1b) hereda de su tarjeta lo que no cambia y se cuenta entera. La herramienta falla si el título, la situación, un verbo, una consecuencia o «si no decides» pasan del tope con el hueco más largo, o si las palabras visibles pasan de 60 con los huecos normales; si solo pasan de 60 con todos los huecos en su caso más largo a la vez, da un aviso.

### 0.4 Las marcas

- `·harán`: el botón marcado como «lo que harán» (D4). En pantalla, el sello «· lo que harán» de la maqueta; no cuenta como palabra.
- `(gris)`: el botón que hoy no se puede; su consecuencia es el porqué (D7).
- **De dónde sale:** la frase del texto de hoy que resume la tarjeta (archivo del texto o salida de `galsim_texto`, compilado hoy en esta rama). Es lo que tiene que seguir diciendo el «¿por qué?».
- **[→ Roi]**, **[→ Antía]**: lo que tiene que decidir o hacer otro.

---

## 1. El día 0

Orden de la cola (Roi §7.2): las cabañas (caducan mañana), la asamblea de mañana y la meta (aguanta hasta el 20 de junio).

#### T1.1 · Las cabañas
- **Tipo:** elegir en el mapa · ‖ parado
- **Título:** Dónde va cada cabaña
- **Situación:** Cada casa levanta la suya. {n} quieren {sitio}; solo una puede tenerlo.
- **Fichas:** [ic_castro] {n} sitios libres · [ic_tarea] {n} empezadas
- **Botones:**
  - **Dejarles elegir** → cada una, al mejor que quede ·harán
  - **Elegir yo** → casa por casa, en el terreno
- **Si no decides:** cada casa va al mejor sitio libre.
- **De dónde sale:** «El sitio 5, el llano, lo quieren ocho casas: solo una puede tenerlo.» · «Si no eliges, mañana cada casa irá al mejor sitio que le quede libre.» (`sites_text.cpp`; día 0, semilla 42).
- **Cuenta:** título 4 · situación 13 · 2 botones · si no decides 7 · **visibles 50** (peor caso 53)

##### T1.1b · Nadie se disputa un sitio
- **Situación:** Cada casa levanta la suya. Hay sitio para todas, pero no todos son iguales.
- **De dónde sale:** «Hay sitio para todas, pero no todos los sitios son iguales».
- **Cuenta:** título 4 · situación 14 · 2 botones · si no decides 7 · **visibles 51**

#### T1.2 · La cabaña de una casa (tras «Elegir yo» y pulsar una casa)
- **Tipo:** elegir en el mapa · ‖ parado. Se encienden en el terreno sus tres mejores sitios; se elige pulsando uno.
- **Título:** Cabaña de {casa}
- **Situación:** Prefiere {sitio}; si no, {sitio}. Pulsa un sitio encendido.
- **Fichas:** [ic_gente] {n} en casa · [ic_gente] {n} criaturas
- **Botones:**
  - **Dejarle elegir** → al mejor que le quede ·harán
  - **Otra casa** → vuelve a las casas
- **Si no decides:** va al mejor sitio libre.
- **De dónde sale:** «Casa de Vecius · cuatro en casa, una criatura · prefiere el llano (5); si no, el de junto al agua (11)».
- **Ficha de cada sitio encendido (al pasar por encima, no cuenta en la tarjeta):** su nombre (`{sitio}`, el mismo en todas las pantallas), su nota y su marca como en `sitios <casa>` («bueno · llano», «sirve · abrigo», «malo · lo que queda»), y una línea solo si la hay: «Lo quieren {n} casas más.» o «Aquí empezó su cabaña {casa}.» (`site_begun_by`).
- **Cuenta:** título 5 · situación 11 · 2 botones · si no decides 5 · **visibles 44** (peor caso 50)

#### T1.3 · Mover una cabaña empezada (solo si el sitio elegido desplaza otra)
- **Tipo:** elegir · ‖ parado
- **Título:** Ahí ya hay una cabaña
- **Situación:** En {sitio} empezó su cabaña {casa}. Tendría que empezar en otro sitio y aprovecharía la mitad de lo juntado.
- **Fichas:** —
- **Botones:**
  - **Dárselo igual** → {casa} empieza en otro sitio
  - **Mirar otro** → nadie se mueve ·harán
- **Si no decides:** nadie se mueve.
- **De dónde sale:** «Aquí tiene empezada su cabaña la casa de Reburrus: tendrá que volver a empezarla en otro sitio.» · «la que cambies de sitio vuelve a empezar, y de la madera y el barro juntados solo se aprovecha la mitad».
- **Cuenta:** título 5 · situación 22 · 2 botones · si no decides 3 · **visibles 49** (peor caso 52)

#### T1.4 · La asamblea de mañana (cabecera de las tarjetas seguidas)
- **Tipo:** elegir · ▶ corre (hasta la víspera)
- **Título:** Asamblea de mañana
- **Situación:** Mañana votan las casas. Puedes llevar hasta tres propuestas, o ninguna.
- **Fichas:** [ic_asamblea] {n} propuestas · [ic_castro] concordia: {palabra}
- **Botones:**
  - **Ver propuestas** → una tarjeta por propuesta
  - **No llevar nada** → sigue lo de siempre ·harán
- **Si no decides:** la asamblea sigue con lo de siempre.
- **De dónde sale:** «puedes llevar hasta 3 propuestas, o ninguna. «·» = lo que harían sin ti.» · «No llevaste ninguna propuesta: la asamblea sigue con lo de siempre.»
- **Cuenta:** título 3 · situación 11 · 2 botones · si no decides 7 · **visibles 43**

#### T1.5 · La meta del año
- **Tipo:** elegir · ▶ corre (hasta el 20 de junio)
- **Título:** Meta del año
- **Situación:** Si el castro la cumple, las casas te escuchan más.
- **Fichas:** [ic_prestigio] +6 de prestigio · [ic_confianza] +3 de confianza
- **Botones:**
  - **Techar todas** → todas bajo techo antes de noviembre
  - **Juntar leña** → leña para 120 días, antes de noviembre
  - **Sin meta** → ninguna este año ·harán
- **Si no decides:** puedes elegirla hasta el 20 de junio.
- **De dónde sale:** «META DEL AÑO · elige una, o ninguna (cumplida: +6 de prestigio y +3 de confianza en cada casa…)» · «1) techo para todas las casas · 0 de 9 casas bajo techo, hasta el 1 de noviembre» · «2) leña para el invierno · 10 de 120 días de leña…» · «Escribe «meta <n.º>» o «meta ninguna» (hasta el 20 de junio).»
- **Cuenta:** título 3 · situación 10 · 3 botones · si no decides 7 · **visibles 53**

**Las siete metas** (`goal_name`), por si salen otras: cada una con su verbo y su consecuencia; la cifra de hoy (`goal_measure`) va en la ficha de su botón al pasar por encima.

| Meta | Verbo | Consecuencia (≤ 8) | Ficha |
|---|---|---|---|
| techo para todas las casas | Techar todas | todas bajo techo antes de {fecha} | techo: {n} de {m} |
| llegar a la siega | Llegar a la siega | ninguna casa por debajo de lo justo | por debajo: {n} |
| leña para el invierno | Juntar leña | leña para {n} días, antes de {fecha} | leña: {n} de {m} días |
| paz entre las casas | Paz entre casas | sin cuentas pendientes al cerrar el año | cuentas: {n} |
| apartar para un año malo | Apartar para después | {n} días apartados al cerrar el otoño | apartado: {n} de {m} días |
| más ganado | Criar más ganado | más cabezas por boca tras la matanza | se cuenta tras la matanza |
| que alguien joven aprenda | Enseñar a alguien | un joven que sepa curar o construir | lo mejor: «{palabra}» |

---

## 2. La asamblea: una tarjeta por propuesta

**Forma común** (tipo «varias seguidas», ‖ parado en la víspera; Roi §4.2):

- **Título:** el nombre de la propuesta, acortado donde pasaba de 5 palabras.
- **Situación:** el dilema en una línea: lo que se gana y lo que se pierde.
- **Fichas:** las dos mismas en todas: `[ic_asamblea] {resultado}` (el «Resultado probable» del sondeo de la opción marcada) y `[ic_gente] a favor {n} de {m}`. «Te escuchan» ya está en la barra. El sondeo se hace solo (P1804); al pulsar otra opción, las fichas pasan a su sondeo.
- **Botones:** las opciones, con un verbo. La marcada «·harán» es la «·» de hoy (lo que harían sin ti).
- **Dentro de cada botón, un enlace pequeño «Insistir»** (sale al pasar por encima; no cuenta): «más peso; los que se oponen te escucharán menos». De dónde: `asamblea.md`, «Insistir: cada casa en contra pierde … puntos».
- **Si no decides:** la opción «·», corta.
- **«¿Por qué?»:** el sondeo de hoy, casa por casa, con su frase («Me fío de tu juicio; pero mi casa sigue sin techo…»).

Las consecuencias salen de los textos de las opciones y de su rebaja en `data/asamblea.json`, y de las necesidades que mueven el voto (`sin_techo`, `ninos`, `poca_comida`, `pocos_brazos`, `ganado`), que son lo que dicen las casas en el sondeo.

### 2.1 Primavera

#### T2.1 · ¿Techo o campo primero? (100)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** ¿Techo o campo primero?
- **Situación:** Sin techo, frío para los pequeños; sin campo a tiempo, poca cosecha.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Cabañas primero** → todos a las cabañas ·harán
  - **Mitad y mitad** → la mitad a las cabañas
  - **Campo primero** → cabañas tras sembrar el mijo
- **Si no decides:** cabañas primero.
- **De dónde sale:** opciones a–c de la 100; razones del sondeo «con niños pequeños en casa, no» y «mi casa sigue sin techo».
- **Cuenta:** título 4 · situación 12 · 3 botones · si no decides 2 · **visibles 50** (peor caso 51)

#### T2.2 · Siembra de primavera (101)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Siembra de primavera
- **Situación:** Qué se siembra, o si se siembra menos por las cabañas.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Lo de siempre** → la mezcla de siempre ·harán
  - **Más mijo** → más mijo y panizo
  - **Más habas** → menos mijo y panizo
  - **Menos campo** → más tiempo para las cabañas
- **Si no decides:** la mezcla de siempre.
- **De dónde sale:** opciones a–d de la 101 (d: tres cuartos de la superficie; quien tiene poca comida la rechaza).
- **Cuenta:** título 3 · situación 11 · 4 botones · si no decides 4 · **visibles 55** (peor caso 56)

#### T2.3 · ¿Se raciona hasta la siega? (102; primavera, verano e invierno)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** ¿Se raciona hasta la siega?
- **Situación:** Comer menos ahora para llegar a la siega. Con pequeños en casa, cuesta más.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Ración plena** → lo de siempre ·harán
  - **Ración prudente** → algo menos
  - **Ración corta** → menos, y la bellota guardada
- **Si no decides:** ración plena.
- **De dónde sale:** opciones a–c de la 102 (b, 90 %; c, 80 % y la bellota guardada); `ninos` en contra.
- **Cuenta:** título 5 · situación 14 · 3 botones · si no decides 2 · **visibles 48** (peor caso 49)

#### T2.4 · Pedir una yunta prestada (103)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** ¿Pedir una yunta prestada?
- **Situación:** Alto do Castro os presta una yunta {n} días por {m} jornadas en su siega.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Pedirla** → más campo labrado; jornadas fuera
  - **No pedirla** → se labra con lo que hay ·harán
- **Si no decides:** no se pide.
- **De dónde sale:** opciones de la 103 (21 días por 10 jornadas; rebaja, 14 por 7).
- **Certeza:** labrar con yunta de bueyes es [RECONSTRUCCIÓN] aplicada al castro (`trabajo-tiempos-y-rendimientos.md`, con Columela). La tarjeta lo propone; no lo explica como costumbre.
- **Cuenta:** título 4 · situación 15 · 2 botones · si no decides 3 · **visibles 47** (peor caso 48)

#### T2.5 · Lo que se pone para fuera (115; todas las estaciones)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Algo para unos vecinos
- **Situación:** Un regalo o un convite pueden acercaros a unos vecinos. Sale de las casas.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Hacer un regalo** → puede bajar su recelo; no obliga
  - **Convidarlos** → tras la siega, para acercarlos
  - **No dar nada** → nada sale fuera ·harán
- **Si no decides:** no se da nada fuera.
- **De dónde sale:** opciones a–c de la 115 («Convidar a un vecino después de la siega, para atarnos con ellos»); el regalo baja el recelo y mueve la fama (ADR 0092, sucesos 104–107).
- **Certeza:** que un regalo o un banquete acerquen a dos comunidades es [RECONSTRUCCIÓN] por analogía (Estrabón III 3, 7, banquetes con los parientes; Tácito, *Germ.* 21–22). Tácito dice además que el regalo **no obliga** a quien lo recibe: por eso «no obliga», y por eso el convite dice «para acercarlos» y no «para atarnos». Propongo cambiar también el texto de la opción b a «Convidar a un vecino después de la siega, para acercarnos a ellos» [→ Antía, en `asamblea.json`].
- **Cuenta:** título 4 · situación 14 · 3 botones · si no decides 5 · **visibles 55** (peor caso 56)

##### T2.5b · ¿A quién? (tras «Hacer un regalo» o «Convidarlos»)
- **Título:** ¿A qué vecinos?
- **Situación:** Pulsa en el mapa a quién va. Cada vecino dice cómo andáis con ellos.
- **Fichas:** [ic_castro] {n} vecinos
- **Botones:**
  - **Elegir vecinos** → se encienden en el mapa ·harán
  - **Volver** → a la propuesta, sin vecino
- **Si no decides:** no se lleva la propuesta.
- **[→ Roi]:** son cinco vecinos y no caben en cuatro botones; propongo elegirlos en el mapa, como los sitios, con la relación de `relation_words` en su ficha.
- **Cuenta:** título 3 · situación 14 · 2 botones · si no decides 5 · **visibles 42**

##### T2.5c · ¿Cuánto? (solo el regalo)
- **Título:** ¿Cuánto se da?
- **Situación:** Lo pone cada casa de lo que le sobra. Más se nota fuera, y también en casa.
- **Fichas:** [ic_comida] sobra: {palabra}
- **Botones:**
  - **Dar poco** → {kg} kilos de {cosa} ·harán
  - **Dar algo más** → {kg} kilos de {cosa}
  - **Dar mucho** → {kg} kilos; pesa en las casas
- **Si no decides:** se lleva el regalo pequeño.
- **[→ Roi, Antía]:** tres tamaños con los kilos que ya calcula `give_out_plan` (AS1 habla de regalo pequeño y grande).
- **Cuenta:** título 3 · situación 17 · 3 botones · si no decides 5 · **visibles 56** (peor caso 60)

### 2.2 Verano

La ración de verano es la misma T2.3.

#### T2.6 · Esfuerzo extra en la siega (104)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Esfuerzo extra en la siega
- **Situación:** Jornadas largas acaban antes la siega, pero cansan.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Todos, hasta acabar** → jornadas largas hasta acabar
  - **Si amenaza lluvia** → jornadas largas solo entonces ·harán
  - **No** → la jornada de siempre
- **Si no decides:** jornadas largas si amenaza lluvia.
- **De dónde sale:** opciones a–c de la 104 (12 horas; b, solo con amenaza de lluvia).
- **Cuenta:** título 5 · situación 8 · 3 botones · si no decides 5 · **visibles 48** (peor caso 49)

#### T2.7 · Ayuda con Alto do Castro en la siega (105)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Jornadas con Alto do Castro
- **Situación:** Ayudáis en la siega del castro viejo y ellos en la vuestra.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Cambiar jornadas** → tantas dais como os dan
  - **Solo pedir** → pedís sin ofrecer ·harán
  - **Nada** → cada castro siega lo suyo
- **Si no decides:** solo pedir.
- **De dónde sale:** opciones a–c de la 105 (20 por 20; rebaja, 10 por 10). «El castro viejo» es Alto do Castro, como ya lo nombra el texto (P1316).
- **Cuenta:** título 5 · situación 12 · 3 botones · si no decides 2 · **visibles 48** (peor caso 49)

#### T2.8 · ¿Cuánto se guarda tras la siega? (106)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** ¿Cuánto se guarda?
- **Situación:** Tras la siega: banquete, simiente para más campo o reserva para un año malo.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Ampliar campos** → simiente de más, sin banquete
  - **Hacer banquete** → lo justo, y banquete de siega ·harán
  - **Apartar reserva** → banquete y reserva de año malo
- **Si no decides:** lo justo y un banquete.
- **De dónde sale:** opciones a–c de la 106.
- **Certeza:** el banquete de fin de siega es [RECONSTRUCCIÓN] (`trabajo-tiempos-y-rendimientos.md`: fiestas ligadas al ciclo agrario, sin calendario castreño conocido). La tarjeta lo propone; no lo explica.
- **Cuenta:** título 3 · situación 14 · 3 botones · si no decides 5 · **visibles 56** (peor caso 57)

### 2.3 Otoño

#### T2.10 · Siembra de invierno (107)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Siembra de invierno
- **Situación:** Más campo, más trabajo y más simiente que no se come.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Como este año** → lo mismo, y se come el resto
  - **Ampliar** → lo que pide cada casa ·harán
  - **Más escanda** → ampliar, con más escanda
  - **Más cebada** → ampliar, con más cebada
- **Si no decides:** lo que pide cada casa.
- **De dónde sale:** opciones a–d de la 107.
- **Cuenta:** título 3 · situación 11 · 4 botones · si no decides 5 · **visibles 58** (peor caso 59)

#### T2.11 · Bellota (108)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Bellota para el invierno
- **Situación:** Mucha bellota es reserva para un año malo, y más días en el robledal.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Lo normal** → la de cada otoño ·harán
  - **Mucha** → reserva para un año malo
- **Si no decides:** lo normal.
- **De dónde sale:** opciones de la 108 (3 y 8 semanas de su comida).
- **Cuenta:** título 4 · situación 14 · 2 botones · si no decides 2 · **visibles 43** (peor caso 44)

#### T2.12 · Ganado que pasa el invierno (109)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Ganado que pasa el invierno
- **Situación:** Guardar más hace crecer los rebaños; sacrificar más da carne ahora.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Guardar más** → más rebaño, menos carne
  - **Cada casa decide** → lo suyo, como siempre ·harán
  - **Sacrificar más** → carne y banquete de matanza
- **Si no decides:** cada casa decide.
- **De dónde sale:** opciones a–c de la 109 (±10 puntos de lo que se sacrifica). La «fiesta de la matanza» del 11-11 es el nombre del juego, nunca San Martiño (`economia-dieta-y-calendario.md`).
- **Cuenta:** título 5 · situación 11 · 3 botones · si no decides 3 · **visibles 50** (peor caso 51)

### 2.4 Invierno

La ración de invierno es la misma T2.3.

#### T2.13 · La obra común del invierno (110)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** La obra común del invierno
- **Situación:** Una obra para todos mientras el campo descansa.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Alzar parapeto** → protege el recinto
  - **Cavar fosas** → donde guardar el grano
  - **Hacer cercado** → el ganado guardado de noche
  - **Ninguna** → cada casa a lo suyo ·harán
- **Si no decides:** cada casa a lo suyo.
- **De dónde sale:** opciones a1–d de la 110 («parapeto o cerca del recinto», «fosas para grano», «cercado para el ganado de noche»).
- **[→ Roi]:** son siete opciones (cada obra, uno o dos tramos). Propongo cuatro botones y, dentro de cada obra, «un tramo · dos tramos» como el enlace de «Insistir».
- **Cuenta:** título 5 · situación 8 · 4 botones · si no decides 5 · **visibles 53** (peor caso 54)

#### T2.14 · Roturar monte en enero (111)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Roturar monte en enero
- **Situación:** Un campo nuevo en el monte para el año que viene. Quita pasto.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Roturar** → un campo nuevo, menos pasto
  - **No roturar** → el monte sigue igual ·harán
- **Si no decides:** no se rotura.
- **De dónde sale:** opciones de la 111 (una hectárea; `ganado` en contra, `poca_comida` a favor).
- **Cuenta:** título 4 · situación 13 · 2 botones · si no decides 3 · **visibles 43** (peor caso 44)

#### T2.15 · Banquete del solsticio (112)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Banquete del solsticio
- **Situación:** Un banquete de todo el castro en lo más oscuro del invierno.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Celebrarlo** → cada casa pone dos días de comida
  - **No celebrarlo** → no se gasta nada ·harán
- **Si no decides:** no hay banquete.
- **De dónde sale:** opciones de la 112 (2 días; rebaja, 1).
- **Certeza:** una fiesta en el solsticio es [RECONSTRUCCIÓN]: no hay calendario festivo castreño (`trabajo-tiempos-y-rendimientos.md`, «Fiestas»; `guerra-creencias-y-comercio.md`). Por eso la situación no dice «como es costumbre» ni le da nombre de fiesta; el «¿por qué?» lleva al códice.
- **Cuenta:** título 3 · situación 12 · 2 botones · si no decides 3 · **visibles 43** (peor caso 44)

#### T2.16 · Quemar el monte compartido (114)
- **Tipo:** varias seguidas · ‖ parado
- **Título:** Quemar el monte compartido
- **Situación:** El monte compartido con el castro viejo se cierra si no se quema.
- **Fichas:** [ic_asamblea] {resultado} · [ic_gente] a favor {n} de {m}
- **Botones:**
  - **Quemar** → el primer día bueno
  - **No quemar** → este año no; se cierra
  - **La costumbre** → el año que os toca ·harán
- **Si no decides:** la costumbre.
- **De dónde sale:** opciones a–c de la 114 («Lo que diga la costumbre (el año que os toca, quemar el trozo más cerrado)»). El mes de quemar no tiene fuente: «la costumbre» es la de este castro con el viejo, no una costumbre antigua documentada.
- **Cuenta:** título 4 · situación 13 · 3 botones · si no decides 2 · **visibles 49** (peor caso 50)

### 2.5 Después de votar

#### T2.20 · No salió (solo si se puede imponer)
- **Tipo:** elegir · ▶ corre. Sale solo con el rango «Mandas» y si la propuesta se puede imponer (`impose_hint`); si no, la línea va a Novedades.
- **Título:** No salió la propuesta
- **Situación:** «{propuesta}» no salió. Con «Mandas» puedes imponerla.
- **Fichas:** [ic_gente] en contra {n} de {m}
- **Botones:**
  - **Imponerla** → {n} de prestigio; te escucharán menos
  - **Dejarlo** → sigue lo de siempre ·harán
- **Si no decides:** sigue lo de siempre.
- **De dónde sale:** «Con «Mandas» puedes imponerla: Imponer · N («imponer N»); las casas que se opusieron te escucharán menos.» (`command_text.cpp`).
- **Cuenta:** título 4 · situación 9 · 2 botones · si no decides 4 · **visibles 39** (peor caso 41)

---

## 3. La comida

#### T3.1 · Una casa no llega a la siega
- **Tipo:** elegir · ‖ parado (`food_cuts`: escasez y no llega)
- **Título:** {casa} no llega
- **Situación:** Está en escasez y se acaba {fecha}, antes de la siega.
- **Fichas:** [ic_comida] escasez · [ic_gente] {n} en casa
- **Botones:**
  - **Pedir a {cabeza}** → {n} días de comida; puede negarse
  - **Abrir la reserva** → cuesta {n} de prestigio
  - **Esperar** → racionan y piden a sus parientes ·harán
- **Si no decides:** racionan y piden a sus parientes.
- **De dónde sale:** «la casa de Medamus está en escasez y no le llega la comida hasta la siega: «prestar Camalus Medamus»» · «Mañana se lo pides a la casa de Camalus: que preste a la de Medamus hasta 4 semanas de comida. Puede decir que no.» · «Mañana se abre lo apartado… Cuesta N de prestigio; lo devolverá a la reserva.» · «racionan y tiran de la bellota, por si no llegan a la siega» (`se_ve/comida_corte`, semilla 5; `debts_text.cpp`). Las casas en rojo piden solas a sus parientes cada semana (`lend_week`).
- **[→ Antía]:** «Pedir a {cabeza}» lleva el nombre de quien encabeza la casa que propone `lend_suggestion`. Los días son las semanas de la orden × 7 (28 con las 4 de siempre).
- **Cuenta:** título 5 · situación 13 · 3 botones · si no decides 6 · **visibles 56** (peor caso 57)

##### T3.1b · Ya pasan hambre
- **Situación:** Ya pasan hambre, y la siega es {fecha}.
- **De dónde sale:** «1 casa en escasez (Medamus, se acaba ya)» · «Pasan hambre en la casa de Vecius».
- **Cuenta:** título 5 · situación 10 · 3 botones · si no decides 6 · **visibles 53** (peor caso 54)

##### T3.1c · Nadie tiene de sobra
- **Cambia botón:** **Pedir a {cabeza}** → (gris) ninguna tiene por encima de lo justo
- **De dónde sale:** «La casa de X no tiene nada por encima de lo justo: te dirá que no.» Sin nadie en `lend_suggestion`, el verbo es «Pedir prestado».
- **Cuenta:** título 5 · situación 13 · 3 botones · si no decides 6 · **visibles 57** (peor caso 58)

##### T3.1d · No se puede abrir la reserva
- **Cambia botón:** **Abrir la reserva** → (gris) las demás no tienen nada apartado
- **De dónde sale:** «Las demás casas no tienen nada apartado.» Con algo apartado y sin prestigio: «(gris) cuesta {n} de prestigio y no llega».
- **Cuenta:** título 5 · situación 13 · 3 botones · si no decides 6 · **visibles 58** (peor caso 59)

##### T3.1e · Sin parientes en el castro
- **Cambia botón:** **Esperar** → racionan y tiran de la bellota ·harán
- **Si no decides:** racionan y tiran de la bellota.
- **Cuenta:** título 5 · situación 13 · 3 botones · si no decides 6 · **visibles 56** (peor caso 57)

#### T3.2 · Falta simiente
- **Tipo:** elegir · ‖ parado (el día del repaso, dentro de `pedir_simiente_dias`)
- **Título:** Falta simiente de {cultivo}
- **Situación:** A {casa} no le llega para sembrar. La de {cabeza} tiene de sobra.
- **Fichas:** [ic_estacion] siembra: {fecha}
- **Botones:**
  - **Pedir a {cabeza}** → simiente de {cultivo}; puede negarse
  - **Esperar** → piden a parientes; si no, siembran menos ·harán
- **Si no decides:** piden a sus parientes; si no, siembran menos.
- **De dónde sale:** «no le llega la simiente de habas. La de Burnus tiene de sobra: «prestar Burnus 74 simiente habas».» · «Mañana se lo pides a la casa de X: que preste simiente de habas a la de Y. Puede decir que no.» · suceso 95 «siembra menos»; la simiente prestada entre parientes (P1067).
- **Cuenta:** título 4 · situación 15 · 2 botones · si no decides 8 · **visibles 52** (peor caso 53)

##### T3.2b · Saldrá de su grano
- **Tipo:** saber · ▶ corre. Con `seed_covered` no hay nada que decidir y hoy va a Novedades. La dejo escrita por si Roi la quiere como aviso.
- **Situación:** Lo apartado no le llega, pero la simiente de {cultivo} saldrá de su grano.
- **Fichas:** —
- **Botones:**
  - **Entendido** → la siembra sigue
- **Si no decides:** —
- **Cuenta:** título 4 · situación 14 · 1 botón · si no decides — · **visibles 24**

#### T3.3 · Os piden comida (Una vida, cuando lleguen sus tarjetas)
- **Tipo:** elegir · ‖ parado (abordaje `kLend`)
- **Título:** Os piden comida
- **Situación:** {persona}, de {casa}: no llegan a la siega. Lo que deis, os lo deberán.
- **Fichas:** [ic_comida] vosotros: {palabra}
- **Botones:**
  - **Dárselo todo** → os lo deben; tenéis menos
  - **Dar la mitad** → os deben menos ·harán
  - **No darle** → se va sin nada
- **Si no decides:** le dais la mitad.
- **De dónde sale:** la 905 de Una vida («la mitad» sin respuesta; `debts_text.cpp`, `lend_words`).
- **Cuenta:** título 3 · situación 16 · 3 botones · si no decides 4 · **visibles 49**

---

## 4. El robo de noche

### 4.0 El alcance y la fuerza, cortos

Las cinco frases de alcance de `reach_words` (P1095) y las tres de fuerza de `strength_words`, acortadas sin cambiar el grado. «Seguramente» delante de la fuerza cuando nadie lo oyó, como hoy: es lo que dice que la fuerza no se sabe bien.

| Hoy | En la tarjeta |
|---|---|
| casi seguro que los alcanzan | casi seguro, los alcanzan |
| lo más probable es que los alcancen | probablemente los alcanzan |
| tanto pueden alcanzarlos como llegar tarde | quizá los alcancen |
| lo más probable es que lleguen tarde | probablemente tarde |
| casi seguro que llegan tarde | casi seguro, tarde |
| bastante más fuertes que ellos (podrían asustarlos) | más fuertes |
| igualados | igualados |
| más débiles que ellos | más débiles |

#### T4.1 · ¿Salís tras ellos? (nadie lo oyó)
- **Tipo:** elegir · ‖ parado · «1 de 2 · esta noche»
- **Título:** Robo de esta noche
- **Situación:** Se llevan {lo} de {casa}; nadie lo oye. La lluvia borra las huellas.
- **Fichas:** [ic_defensa] encabeza {persona}
- **Botones:**
  - **Ir ya** → {alcance}; {fuerza} ·harán
  - **Juntar a {n}** → {alcance}; {fuerza}
  - **Dejarlo** → nadie sale; su casa lo reclamará
- **Si no decides:** {persona} sale {cuando} con {n} más.
- **De dónde sale:** «ROBO DE ESTA NOCHE · La casa de Vecius · la vaca · nadie lo oye; al alba: la lluvia borra las huellas» · «Si no dices nada: Alluquius sale tras ellos al alba con Vecius: es atrevido.» · «ya: lo más probable es que lleguen tarde; si los alcanzan, irían dos o tres, seguramente igualados.» · «dejar: nadie sale; la casa de Vecius lo reclamará.» (robo.txt, semilla 42). El título es el de hoy (una sola voz). «Juntar a cinco» lleva el número que el texto ya calcula (`gather.members`); quien quiera otro número lo cambia en el «¿por qué?» [→ Roi].
- **Cuenta:** título 4 · situación 16 · 3 botones · si no decides 7 · **visibles 56** (peor caso 65) · aviso: 65 en el peor caso

##### T4.1b · Con huellas que seguir
- **Situación:** Se llevan {lo} de {casa}; nadie lo oye. Las huellas van hacia {vecino}.
- **De dónde sale:** `stop_trail_words`: «se fueron hacia donde viven …». Las otras dos: «Las huellas se pierden en el río.» y «Nadie ha seguido las huellas.»
- **Cuenta:** título 4 · situación 18 · 3 botones · si no decides 7 · **visibles 58** (peor caso 70) · aviso: 70 en el peor caso

##### T4.1c · Se oyó
- **Situación:** Se oye a los ladrones: se llevan {lo} de {casa}. Aún podéis salir esta noche.
- **De dónde sale:** «(se oyó: aún se puede salir tras ellos esta noche)»; la fuerza va sin «seguramente».
- **Cuenta:** título 4 · situación 18 · 3 botones · si no decides 7 · **visibles 58** (peor caso 67) · aviso: 67 en el peor caso

##### T4.1d · Quien encabeza junta gente
- **Cambia botón:** **Ir ya** → {alcance}; {fuerza}
- **Cambia botón:** **Juntar a {n}** → {alcance}; {fuerza} ·harán
- **Si no decides:** {persona} junta a {n} y sale {cuando}.
- **De dónde sale:** «Si no dices nada: Reburrus junta gente para salir por la tarde (cinco en total): es prudente y la casa robada no es la suya.» (`se_ve/robo_lluvia`). El carácter va en el «¿por qué?».
- **Cuenta:** título 4 · situación 16 · 3 botones · si no decides 8 · **visibles 57** (peor caso 66) · aviso: 66 en el peor caso

##### T4.1e · Quien encabeza no arriesga a nadie
- **Cambia botón:** **Ir ya** → {alcance}; {fuerza}
- **Cambia botón:** **Dejarlo** → nadie sale; su casa lo reclamará ·harán
- **Si no decides:** nadie sale: {persona} no arriesga a nadie.
- **De dónde sale:** «Si no dices nada: nadie sale tras ellos. X es prudente y no arriesga a nadie por la vaca; la casa de Y lo reclamará.»
- **Cuenta:** título 4 · situación 16 · 3 botones · si no decides 7 · **visibles 56** (peor caso 63) · aviso: 63 en el peor caso

##### T4.1f · No hay dos que puedan ir
- **Tipo:** saber · ‖ parado
- **Situación:** Se llevan {lo} de {casa}, y no hay dos que puedan ir tras ellos.
- **Fichas:** —
- **Botones:**
  - **Entendido** → nadie sale; su casa lo reclamará
- **Si no decides:** —
- **De dónde sale:** «No hay dos que puedan ir tras ellos. Nadie sale; la casa de X lo reclamará.» El «Para la próxima: postura … papel … vigía» de hoy pasa al «¿por qué?».
- **Cuenta:** título 4 · situación 17 · 1 botón · si no decides — · **visibles 30** (peor caso 33)

##### T4.1g · Dos robos la misma noche
- **Tipo:** elegir · ‖ parado · «1 de 2 · otro robo esta noche»: una tarjeta por robo, cada una con su casa (D1). Si alguien pasa de una partida a otra, la línea «{persona} va ahora tras el otro robo» sale en el «¿por qué?».
- **Título:** Otro robo esta noche
- **De dónde sale:** «ESTA NOCHE, DOS ROBOS» · «X va ahora tras el robo 2, no tras el 1.» (`se_ve/robo_dos_noche`).
- **Cuenta:** título 4 · situación 16 · 3 botones · si no decides 7 · **visibles 56** (peor caso 65) · aviso: 65 en el peor caso

##### T4.1h · Quien iba a encabezar no puede
- **Fichas:** [ic_defensa] encabeza {persona}, no {otra}
- **De dónde sale:** «X no puede ir (tiene una herida): encabeza Y.» El porqué, en el «¿por qué?».
- **Cuenta:** título 4 · situación 16 · 3 botones · si no decides 7 · **visibles 58** (peor caso 67) · aviso: 67 en el peor caso

#### T4.2 · Si los alcanzáis y se plantan
- **Tipo:** elegir · ‖ parado · «2 de 2 · si los alcanzáis» · sin «lo que harán»: lo decide quien encabeza al verlos
- **Título:** Si los alcanzáis
- **Situación:** Si se plantan. Si resultan ser parientes, se hablará: ni golpes ni carreras.
- **Fichas:** [ic_gente] irían {n} · [ic_defensa] {fuerza}
- **Botones:**
  - **Pelear** → a por el ganado aunque haya golpes
  - **Hablar** → devolverán al menos la mitad
  - **Asustarlos** → si sois muchos más; pueden plantarse
  - **Volverse** → sin pelear; su casa lo reclamará
- **Si no decides:** lo decide {persona} al verlos.
- **De dónde sale:** «Si los alcanzan, van a por el ganado aunque haya golpes.» · «se habla con ellos: devolverán al menos la mitad, y lo demás se reclamará.» · «Si los alcanzan y son bastantes más, intentarán asustarlos… (pueden plantarse, y entonces habrá golpes)» · «Si los alcanzan, se vuelven sin pelear.» · «si no dices nada, decide Alluquius» · `kKinNote`. «Volverse» en lugar de «dejar», para no tener dos «Dejar» en el mismo robo.
- **[→ Roi]:** aquí D4 no se cumple: el núcleo no sabe antes qué hará quien encabeza, así que ningún botón puede ser «lo que harán» sin mentir. Propongo dejarlo así (la herramienta lo acepta con «sin «lo que harán»» en el tipo). La otra salida es un quinto botón «Que decida {persona}», que pasa del tope de cuatro.
- **Cuenta:** título 3 · situación 13 · 4 botones · si no decides 5 · **visibles 58** (peor caso 59)

##### T4.2b · Son de lejos
- **Situación:** Si se plantan. Con {vecino} no se habla: son de lejos.
- **Cambia botón:** **Hablar** → (gris) son de lejos: no se habla
- **De dónde sale:** «Con los de más allá del monte no se habla: son de lejos.»
- **Cuenta:** título 3 · situación 13 · 4 botones · si no decides 5 · **visibles 59** (peor caso 63) · aviso: 63 en el peor caso

#### T4.3 · Si sueltan el ganado (plegada dentro de la tarjeta 2)
- **Tipo:** elegir · ‖ parado · se abre desde la tarjeta 2 con «Si sueltan el ganado ▸»
- **Título:** Si sueltan el ganado
- **Situación:** Si al veros sueltan el ganado y echan a correr.
- **Fichas:** —
- **Botones:**
  - **Dejarlos ir** → el ganado vuelve a casa ·harán
  - **Ir tras ellos** → para ver quiénes son; puede haber golpes
- **Si no decides:** los dejáis ir; el ganado vuelve a casa.
- **De dónde sale:** «encuentro dejarlos-ir | ir-tras-ellos (si al veros sueltan el ganado y echan a correr; si no dices nada, los dejan ir)» · «los dejarán ir: el ganado vuelve a casa» · «irán tras ellos para ver quiénes son (puede haber golpes)».
- **[→ Roi]:** Uxía y Xoán piden dos pasos, no tres. Propongo que vaya plegada dentro de la 2 (casi nadie la cambia); si Roi la prefiere como 3 de 3, las palabras valen igual.
- **Cuenta:** título 4 · situación 10 · 2 botones · si no decides 8 · **visibles 44**

---

## 5. Los encargos

#### T5.1 · A quién se pide un encargo (desde el menú de encargos)
- **Tipo:** elegir · ▶ corre
- **Título:** ¿A quién se lo pides?
- **Situación:** {tarea}, {n} días. Puede decir que no.
- **Fichas:** —
- **Botones:**
  - **Pedírselo a {persona}** → su casa te escucha {palabra}
  - **Pedírselo a {otra}** → su casa te escucha {palabra}
  - **Otra persona** → la lista, con los «no» en gris
  - **No pedirlo** → nadie va ·harán
- **Si no decides:** no se pide a nadie.
- **De dónde sale:** «Hecho: … se resuelve mañana, antes del trabajo. Mañana te dirá si va (en el parte).»; los «no» seguros salen en gris en el texto (`zone_reason_words`).
- **[→ Roi]:** las dos primeras son las personas sin «no» seguro cuya casa más te escucha (la regla de `refusal_options`). Es nueva: hoy no hay tarjeta para pedir, solo para el «no».
- **Cuenta:** título 5 · situación 10 · 4 botones · si no decides 5 · **visibles 54** (peor caso 56)

#### T5.2 · El «no» a un encargo
- **Tipo:** elegir · ▶ corre (hoy va en Novedades; Uxía pide que se vea: tarjeta que no para, P1803)
- **Título:** {persona} dice que no
- **Situación:** No va a {tarea}: «No lo veo». Aún no sabe si fiarse de ti.
- **Fichas:** [ic_prestigio] prestigio: {n}
- **Botones:**
  - **Dejarlo** → nadie va; no cuesta nada ·harán
  - **Pedírselo a {otra}** → la casa que más te escucha
  - **Mandarlo** → {n} de prestigio; su casa te escuchará menos
- **Si no decides:** nadie va.
- **De dónde sale:** «Burnus no va a explorar en el monte 3 días: «No lo veo» (aún no sabe si fiarse de ti: no le has llevado nada a la asamblea…)» · «Dejarlo · Pedírselo a otra casa: … (Reburrus) · Mandar · 10: … (mañana va porque lo mandas; su casa te escuchará menos)» (`command_text.cpp`, mando.txt). «Mandarlo» (o «Mandarla») lleva el pronombre de la persona.
- **Cuenta:** título 4 · situación 17 · 3 botones · si no decides 2 · **visibles 54** (peor caso 56)

##### T5.2b · Otra razón
- **Situación:** No va a {tarea}: «{razon}».
- **De dónde sale:** `zone_reason_words` («Ya tengo un encargo», «Con la siega encima, no», «Estamos de duelo»…).
- **Cuenta:** título 4 · situación 10 · 3 botones · si no decides 2 · **visibles 47** (peor caso 55)

##### T5.2c · Mandar no se puede: «Te oyen»
- **Cambia botón:** **Mandarlo** → (gris) con «Te oyen» no te escuchan
- **De dónde sale:** «Mandar: no, con «Te oyen» no te escuchan».
- **Cuenta:** título 4 · situación 17 · 3 botones · si no decides 2 · **visibles 52** (peor caso 54)

##### T5.2d · Mandar no se puede: falta prestigio
- **Cambia botón:** **Mandarlo** → (gris) te falta prestigio: tienes {n}
- **De dónde sale:** «Mandar · 10: te falta prestigio (tienes 4)».
- **Cuenta:** título 4 · situación 17 · 3 botones · si no decides 2 · **visibles 51** (peor caso 53)

##### T5.2e · Un «no» que no se manda (joven, enfermo, con una criatura…)
- **Situación:** No va a {tarea}: «{razon}».
- **Cambia botón:** **Mandarlo** → (gris) con esa razón no se manda
- **De dónde sale:** `refusal_options` no ofrece «Mandar» cuando el «no» no se manda (P651). En el texto de hoy el botón no sale; en la tarjeta propongo verlo en gris con su porqué (D7). [→ Roi]
- **Cuenta:** título 4 · situación 10 · 3 botones · si no decides 2 · **visibles 45** (peor caso 53)

##### T5.2f · Nadie más puede ir
- **Cambia botón:** **Pedírselo a {otra}** → (gris) nadie más puede ir ahora
- **Cuenta:** título 4 · situación 17 · 3 botones · si no decides 2 · **visibles 53** (peor caso 55)

#### T5.3 · El «no» a un campo
- **Tipo:** elegir · ▶ corre
- **Título:** {cabeza} no quiere el campo
- **Situación:** No lo quiere: {razon}. Sin campo propio, su gente trabaja donde caiga, con más camino.
- **Fichas:** [ic_zona] {campo}
- **Botones:**
  - **Dejarlo** → donde caiga, con más camino ·harán
  - **Ofrecérselo a {otra}** → puede decir que no
  - **Quitar el campo** → deja de estar marcado
- **Si no decides:** el campo queda sin dueño.
- **De dónde sale:** «la casa de Veroblius no quiere el campo 13 de la vega del río: le queda lejos. Sin campo propio, su gente trabaja donde caiga, con más camino. Ofréceselo a la casa de Medamus: «zona ofrecer 13 Medamus».» (mando.txt; `se_ve/zonas_rechazo`).
- **[→ Antía, Roi]:** cuando nadie más lo quiere, el texto de hoy dice «Déjalo, quítalo … o mándalo, si te siguen», y Uxía vio que no hay orden para mandar un campo. La tarjeta no lo ofrece: o se hace la orden, o el texto deja de decirlo.
- **Cuenta:** título 5 · situación 17 · 3 botones · si no decides 5 · **visibles 57** (peor caso 65) · aviso: 65 en el peor caso

##### T5.3b · Nadie más lo quiere
- **Cambia botón:** **Ofrecérselo a {otra}** → (gris) nadie más quiere ese campo
- **De dónde sale:** «Nadie más quiere ese campo.»
- **Cuenta:** título 5 · situación 17 · 3 botones · si no decides 5 · **visibles 58** (peor caso 66) · aviso: 66 en el peor caso

---

## 6. Dudas para Roi y Antía

1. **[Roi] T4.2, sin «lo que harán».** El núcleo no sabe antes qué hará quien encabeza. Recomiendo aceptar la excepción a D4 y TJ3 solo aquí, con «lo decide {persona} al verlos».
2. **[Roi] T4.3, plegada o tarjeta 3.** Recomiendo plegada dentro de la 2.
3. **[Roi] Más opciones que botones:** la obra común (7 opciones: la obra en botones y los tramos dentro) y los cinco vecinos del regalo (en el mapa).
4. **[Roi] T5.1 y T5.2e** son nuevas: pedir un encargo con tarjeta y ver en gris el «Mandar» que no se puede.
5. **[Antía] «semanas» → días** en las tarjetas de comida (× 7); el «mándalo, si te siguen» del campo (orden nueva o texto fuera); «para atarnos con ellos» → «para acercarnos a ellos» en la opción b de la 115.
6. **[Antía] El nombre de un sitio** (`card_site_names`) tiene que ser el mismo en T1.1, T1.2, el mapa y `sitios` (lo que vio Uxía: «el de junto al agua» en una pantalla y «llano» en otra).

---

## 7. La guía del primer año (para después)

Más cortas: una línea y un botón. Van con «Sí, guíame» (decisión 0098 §3). La pregunta del principio es la de la maqueta de Xoán.

#### T7.0 · La pregunta
- **Tipo:** elegir · ‖ parado
- **Título:** ¿Te guiamos el primer año?
- **Situación:** Puedes cambiarlo cuando quieras en Opciones, Ayudas.
- **Fichas:** —
- **Botones:**
  - **Sí, guíame** → ocho pasos, uno cada vez ·harán
  - **Solo consejos** → una línea cuando salga algo nuevo
  - **No** → nada; juegas a tu aire
- **Si no decides:** te guían; puedes quitarlo.
- **Cuenta:** título 5 · situación 7 · 3 botones · si no decides 4 · **visibles 42**

| Paso | Cuándo (para Roi) | Título | Lo que dice (≤ 20 palabras) | Botón |
|---|---|---|---|---|
| 1 | Día 0 | Castrolandín | Llegáis al cerro nuevo. No mandas: propones, y cada casa puede decir que no. | Empezar |
| 2 | Día 0 | Las cabañas | Cada casa quiere un sitio. Déjales elegir, o elige tú en el terreno. | Ver las cabañas |
| 3 | Día 1 | La asamblea | Lleva una propuesta. Mira antes quién está a favor. | Ver propuestas |
| 4 | Los primeros días | La despensa | Una palabra por casa dice cómo va su comida. | Abrir la despensa |
| 5 | Abril | La leña | Nadie corta leña para el castro: marca dónde se corta. | Marcar la zona |
| 6 | Julio, siega | Vivir en alguien | Baja a una persona del castro y vive un rato con ella. Para volver, sube. | Elegir a alguien |
| 7 | Otoño | Asamblea de otoño | Ahora se decide el ganado que pasa el invierno. | Ver propuestas |
| 8 | Invierno | Sin ti | El tiempo corre solo hasta que algo te pida decidir. | Seguir hasta aviso |

**Las marcas de certeza** (una vez, la primera vez que un «¿por qué?» lleve al códice o se abra el códice; 45 palabras):

> **Lo que se sabe y lo que no.** En el códice, cada dato lleva una marca. **Se sabe**: lo acepta casi toda la investigación. **Se discute**: hay posturas distintas, y se explican. **Reconstruido**: no se sabe, y lo hemos rellenado con lo más parecido que se conoce.

En pantalla, «Se sabe», «Se discute» y «Reconstruido»; detrás están [CONSENSO], [DEBATIDO] y [RECONSTRUCCIÓN] de la biblia. Si el códice ya usa otras palabras, cambio estas a las suyas, no al revés.
