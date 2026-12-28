# Decidir en Unreal: la tarjeta · diseño

_Roi (jugabilidad), 27-12-2026. Rama `claude/roi-decidir`. Estado: **propuesta**. Las preguntas de rumbo son la 64–67 (`decisiones/pendientes.md`); lo de detalle, P1801–P1813 (`decisiones/provisionales.md`)._

**Relacionado:** `menus.md` (§4 gestor, §3.8 tutorial, §20.7 pasos, §21.1 principios), `demo-unreal.md` (§5.4 pantallas, §16 «¿por qué?»), decisión 0040 §2 y §6 (tutorial que se elige; menú «completo e intuitivo»), ADR 0045 (la regla de «ninguna frase en Unreal»), la QA de Uxía `docs/qa/qa-decidir.md` (en su rama, en marcha).

---

## 0. En una frase (para el director)

Cada vez que el juego te pide algo, sale **una tarjeta**: un título de pocas palabras, lo que pasa en una o dos líneas, **de 2 a 4 botones con un verbo** y lo que traerá cada uno, y qué pasa si no haces nada. El texto largo de hoy no desaparece: queda detrás de «¿por qué?», a un clic. **Nunca se escribe una orden.**

---

## 1. El problema, medido

El director lo dijo así: «tomas una decisión o quieres hacer algo y ves textos larguísimos y parece imposible tomar una decisión; […] ves que se pueden hacer cosas pero luego hacerlas no es posible o no es intuitivo». Lo he medido en el texto, que es lo que Unreal pinta tal cual (semilla 42, el día 0, `galsim_texto` sin opciones):

| Qué | Cifra |
|---|---|
| Palabras en pantalla antes de poder hacer nada | **1 050** |
| Decisiones abiertas a la vez el día 0 | **3** (la meta del año, 5 propuestas de la asamblea de mañana, el sitio de 9 cabañas) |
| Instrucciones «Escribe…» o «"sitio <casa> <n.º>"» en esa pantalla | **11** |
| La tarjeta de las cabañas | ~320 palabras; para elegir, **2 órdenes escritas por casa** (`sitios <casa>`, `sitio <casa> <n.º>`) |
| La asamblea de primavera | ~310 palabras; sondear y proponer, **escritos** con el nombre de código de la propuesta (`siembra_primavera`, `para_fuera`) |

**Tres causas:**
1. **El texto se escribió para leerlo en una consola**, sin prisa y con el teclado: explica todo, en frases, y dice al final qué teclear.
2. **Todo sale a la vez.** El parte junta la barra, el día, las novedades, la víspera y las paradas en un solo bloque.
3. **El verbo no es un botón.** La pantalla dice «puedes hacer X», pero hacerlo es escribir una orden que en Unreal no hay dónde escribir (o se escribe a ciegas).

**Lo que sí funciona y se queda:** las decisiones tienen fondo (cada casa con su razón, el «no» con su porqué, la información imperfecta), y las palabras están revisadas por Iria. No hay que tirar nada: hay que **ordenarlo en capas**.

---

## 2. Objetivo y sensación de juego

- **En 5 segundos sabes qué te piden y qué puedes hacer.** En 30, ya has decidido. El detalle está para quien lo quiera, no para todos.
- **Cada botón cumple lo que promete.** Si algo no se puede, se ve en gris y dice por qué antes de pulsarlo.
- **Decidir sigue costando:** la tarjeta no da la respuesta buena; enseña el dilema con su coste (lo que das a una casa se lo quitas a otra). Breve no es fácil.
- **Referencias de mecánica** (no de aspecto): los sucesos de *Crusader Kings* (situación corta + botones con su efecto al pasar el ratón), las cartas de *Frostpunk* y *Banished* para las leyes, el aviso que lleva la cámara al sitio de *Manor Lords* y *RimWorld*.

---

## 3. Principios (D1–D8)

1. **D1 · Una tarjeta, una decisión.** Nunca dos preguntas en la misma tarjeta. Si hay varias, hacen cola (§4.4).
2. **D2 · Verbo en el botón.** Cada opción es un botón que empieza por un verbo («Ir ya», «Juntar gente», «Dejarlo»), nunca una letra («a)») ni un nombre de código.
3. **D3 · La consecuencia, al lado.** Debajo de cada verbo, en pocas palabras, lo que traerá **según lo que sabe tu gente** («los alcanzáis si van despacio», «van más, llegan tarde»). Nunca la verdad del núcleo (como el «¿por qué?», `demo-unreal.md` §16.1).
4. **D4 · Qué pasa si no haces nada.** Siempre en una línea, y es uno de los botones marcado como «lo que harán» (el `·` de la asamblea de hoy). Así, no decidir también es decidir y se sabe qué trae.
5. **D5 · Número e icono donde hoy hay frase.** «3 en casa · 1 criatura», «comida: justa», «te escuchan: bastante» pasan a fichas pequeñas con icono y una palabra o un número.
6. **D6 · El detalle, a un clic.** «¿Por qué?» abre debajo el texto de hoy (las razones de cada casa, el porqué del «no»). Es el mismo texto de siempre, no otro.
7. **D7 · Nada que escribir, nada que falle.** Ningún verbo que se vea deja de funcionar al pulsarlo. Lo que no se puede, en gris, con su porqué en una línea (como los «no» seguros de los encargos, que ya salen en gris en el texto).
8. **D8 · El mundo detrás.** Pulsar el nombre de una casa, persona o sitio en la tarjeta lleva la cámara allí. La tarjeta no tapa el centro de la pantalla.

---

## 4. Cómo es una tarjeta

### 4.1 Las partes

```
┌──────────────────────────────────────────────────────────┐
│ [icono]  ROBO EN EL CERCADO                    ‖ parado  │  ← título ≤ 5 palabras · si para el tiempo
│ Esta noche se han llevado 2 vacas de los de Burnus.      │  ← situación: 1–2 líneas, ≤ 25 palabras
│ El rastro va hacia el río.                               │
│  [vaca 2]  [huella: rastro claro]  [gente: 6 pueden ir]  │  ← fichas: ≤ 3, icono + número o palabra
│ ┌──────────────┐ ┌──────────────┐ ┌──────────────┐       │
│ │ Ir ya        │ │ Juntar gente │ │ Dejarlo      │       │  ← 2–4 botones con verbo (≤ 3 palabras)
│ │ los alcanzáis│ │ más fuertes, │ │ sin riesgo;  │       │  ← consecuencia ≤ 8 palabras
│ │ si van lentos│ │ llegáis tarde│ │ reclamar     │       │
│ └──────────────┘ └──────────────┘ └──────────────┘       │
│ Si no decides: juntan gente (lo que harán).              │  ← una línea
│ ¿Por qué? ▸                                              │  ← plegado: el texto de hoy
└──────────────────────────────────────────────────────────┘
```

(Entre corchetes, el nombre del icono; los dibuja Xoán con los motivos de P346.)

| Parte | Qué lleva | Tope |
|---|---|---|
| **Título** | Lo que pasa, en sustantivo o frase nominal | ≤ 5 palabras |
| **Situación** | Quién, qué, y la tensión del dilema | 1–2 líneas, ≤ 25 palabras |
| **Fichas** | Las cifras que deciden, con su icono (lista cerrada, P1808) | ≤ 3 |
| **Botones** | Verbo + consecuencia; uno marcado «lo que harán»; los imposibles en gris con su porqué | 2–4; verbo ≤ 3 palabras; consecuencia ≤ 8 |
| **Si no decides** | Lo que pasa sin ti y cuándo | 1 línea, ≤ 12 palabras |
| **¿Por qué?** | El texto de hoy, tal cual (las razones casa por casa, la escalera, la previsión) | Sin tope: es a demanda |
| **Tiempo** | Si la tarjeta para el tiempo o corre mientras está abierta | Un icono |

**Visible sin pedir nada: ≤ 60 palabras por tarjeta** (título + situación + fichas + botones + «si no decides»).

### 4.2 Los cuatro tipos

| Tipo | Para qué | Ejemplo | Cómo se decide |
|---|---|---|---|
| **Elegir** | Un dilema con 2–4 salidas | Robo de noche, una llegada que pide sitio, el «no» de un encargo | 1 clic en un botón |
| **Elegir en el mapa** | Muchas opciones con sitio (solares, zonas) | Las cabañas, la zona de leña | La tarjeta da 2 botones («Que cada casa elija» · «Elegir yo»); «Elegir yo» ilumina en el terreno los 3 mejores sitios de la casa con sus fichas; clic en el sitio |
| **Varias seguidas** | Una votación con varias propuestas | La asamblea | Una tarjeta por propuesta, en fila, con «Siguiente» y la previsión de votos en las fichas |
| **Saber** | Algo grave que no pide nada | Una muerte, el fuego que se escapó | 1 botón: «Ir allí» o «Entendido»; no para el tiempo salvo lo grave (0078: se para lo grave) |

### 4.3 Cinco tarjetas de ejemplo (con datos reales de la semilla 42 cuando los hay)

Las palabras son mías, para medir los topes; las definitivas las pasa Iria (P1806).

**1 · Las cabañas (día 0, elegir en el mapa).** Hoy: ~320 palabras y 18 órdenes escritas.

> **DÓNDE VA CADA CABAÑA** · ‖ parado
> Cada casa quiere un sitio. Ocho quieren el llano y solo cabe una.
> [casa 9] [sitios libres 13] [cabañas empezadas 9]
> **[Que elija cada casa]** cada una al mejor que le quede (lo que harán) · **[Elegir yo]** decides casa por casa en el terreno
> Si no decides: mañana cada casa va al mejor libre.
> ¿Por qué? ▸ (la tarjeta de hoy: quién prefiere qué, quién se quedaría sin su empezada)

_42 palabras visibles. «Elegir yo»: clic en una casa (su tejado o su retrato) → se encienden sus 3 mejores sitios con pendiente, abrigo, agua y piedra como fichas → clic en uno. **2 clics por casa**, 0 escritos._

**2 · Robo de noche (elegir).** La del dibujo de §4.1: 48 palabras.

**3 · Una propuesta de la asamblea (varias seguidas).**

> **¿TECHO O CAMPO PRIMERO?** · 1 de 3 · ‖ parado
> Sin techo antes del invierno hay frío y enfermedad; sin campo, hambre el año que viene.
> [a favor de cabañas 6 de 9] [te escuchan: bastante] [invierno en 7 meses]
> **[Cabañas primero]** techo antes, siembra justa (lo que harán) · **[Mitad y mitad]** las dos cosas, más despacio · **[Campo primero]** cabañas tras sembrar el mijo
> Si no propones nada: cabañas primero.
> ¿Por qué? ▸ (cada casa, su voto y su razón: el sondeo de hoy)

_52 palabras. **El sondeo se ve solo** en las fichas y en «¿por qué?» (P1804): hoy es un paso escrito y gratuito que nadie descubre. «Insistir» es un botón pequeño dentro de cada opción, con su coste («te escucharán menos los de Vecius»)._

**4 · Una casa no llega a la siega (elegir).**

> **LOS DE BOUTIUS NO LLEGAN** · ▶ corre
> Les queda grano para unas 3 semanas y la siega es en julio.
> [comida: escasez] [3 en casa] [parientes: Camalus]
> **[Prestarles]** de lo que sobra a otra casa · **[Abrir la reserva]** cuesta prestigio · **[Esperar]** piden a sus parientes (lo que harán)
> Si no decides: piden a sus parientes esta semana.

_43 palabras. Los botones salen de `lend_suggestion` y `reserve_possible` (P1535–P1544): si no hay de dónde, «Prestarles» va en gris con «nadie tiene de sobra»._

**5 · Alguien pide sitio (elegir).**

> **AETURA PIDE QUEDARSE** · ▶ corre
> Viene de Xinzo con su hijo. La asamblea decidirá en primavera.
> [2 bocas] [comida del castro: justa] [parientes aquí: ninguno]
> **[Hablar a favor]** más brazos, más bocas · **[Hablar en contra]** se irán antes del invierno · **[Dejarlo a las casas]** cada una vota lo suyo (lo que harán)
> Si no decides: lo deciden las casas.

_45 palabras._

### 4.4 La cola: una tarjeta a la vez

- **Solo una tarjeta abierta.** Las demás esperan como pestañas pequeñas en el borde (icono + título), **como mucho 3 a la vista**; el resto, «y 2 más».
- **Orden** (P1803): 1) lo que para el tiempo (asamblea, robo, sitios, lo grave de 0078); 2) lo que caduca hoy; 3) lo demás, el más antiguo primero.
- **Lo que caduca sin decidir** se resuelve con «lo que harán» y deja una línea en Novedades («Las casas eligieron su sitio»). Nada se pierde sin que se diga.
- **La barra de arriba y los avisos de `menus.md` §4.1 no cambian**; pulsar un aviso que pide algo abre su tarjeta.

### 4.5 Las Novedades, también cortas

El parte de hoy (barra, el día franja a franja, novedades, víspera, paradas) se parte (P1813):
- **La barra y la víspera** van a sus sitios de siempre (`menus.md` §4.1).
- **Las paradas** son tarjetas (§4.4).
- **Novedades: ≤ 5 líneas a la vista**, una por suceso, con icono y ≤ 12 palabras; lo demás, en la Crónica (R). Los bloques 1–4 de P1297 dan ya el orden.
- **El día franja a franja** («Mañana: Pastorear 17 · Reunirse 6») sale solo en la densidad completa: el mundo ya lo enseña con la gente andando.

---

## 5. Topes medibles

Se comprueban con una herramienta (TJ) y con jugadores (DJ). Los dos van en la QA de Uxía.

| Id | Qué se mide | Tope | Cómo |
|---|---|---|---|
| **TJ1** | Palabras visibles por tarjeta (sin «¿por qué?») | ≤ 60; p90 ≤ 55 (P1818; antes 50) | Volcado de todas las tarjetas de 20 partidas × 1 año (herramienta, §6.4) |
| **TJ2** | Botones por tarjeta | 2–4 (la de saber, 1) | Idem |
| **TJ3** | Cada botón lleva verbo y consecuencia; uno marcado «lo que harán» | 100 % | Idem |
| **TJ4** | Cada botón, pulsado en una copia, hace lo que dice (la orden pasa o el gris dice por qué) | 0 fallos | Como MP1 y CT-R1: cada opción se ejecuta tal cual en una copia |
| **TJ5** | Órdenes escritas necesarias en Unreal para jugar el primer año | **0** | Recorrido de Uxía; en la capa, nada pasa por `LethesUi::IsTyped` |
| **TJ6** | Clics desde que sale la tarjeta hasta actuar | 1 (elegir), 2 por casa (en el mapa), ≤ 2 por propuesta (asamblea) | Recorrido |
| **TJ7** | Palabras en pantalla al empezar la partida (antes del primer clic) | ≤ 150 (hoy 1 050) | Volcado del día 0 |
| **TJ8** | Tarjetas que paran el tiempo por estación (El común) | p90 ≤ 6 | Junto a CT-R2 (QA 4) y CH12 |
| **DJ1** | Un jugador nuevo hace su primera acción | ≤ 60 s y sin preguntar | Prueba con una persona que no conozca el juego (el director o su hermano; antes, Uxía con el texto en forma de tarjeta) |
| **DJ2** | En los primeros 15 minutos ha hecho ≥ 4 tipos de acción distintos sin ayuda | ≥ 4 | Idem |
| **DJ3** | «¿Sabías qué te pedía cada tarjeta?» | ≥ 4 de 5 tarjetas, contado con sus palabras | Idem, como DU12a |

---

## 6. Una sola voz: la tarjeta es una vista del texto

### 6.1 La regla que no cambia

Hoy Unreal no compone frases: pinta los bytes del texto (ADR 0045, bloques 3–5). Eso nos ha dado algo valioso: lo que Iria revisa y lo que prueban los guiones es lo que ve el jugador. **No lo rompo.** La tarjeta **no es otro texto escrito en Unreal**, sino **otra vista del mismo núcleo del texto**, como ya se hizo con la despensa v2 (`TextGame::larder_card_views`, que el texto imprime y `c_game.cpp` copia).

### 6.2 La propuesta para Antía (decisión técnica suya)

1. **`TextGame::cards()`**: la lista de tarjetas abiertas tras el último día, cada una con sus campos: tipo, título, situación, fichas (código de icono + palabra o número), opciones (verbo, consecuencia, si es «lo que harán», si se puede y, si no, por qué) y «si no decides». El «¿por qué?» de cada tarjeta es **el texto largo de hoy** de esa parada (el que ya escriben `theft_stop`, `show_take_in_eve`, la tarjeta de los sitios…).
2. **Cada opción lleva por dentro la orden del texto** que la ejecuta (`perseguir 1 ya`, `sitio Vecius 6`, `proponer techo b`). El jugador nunca la ve: Unreal llama a `galsim_game_choose(tarjeta, opción)` y el texto la pasa por `galsim_game_execute` como hoy. **La orden la compone el núcleo, no Unreal**: no hay dos definiciones de lo que hace un botón.
3. **El texto también usa la tarjeta.** En `galsim_texto`, cada parada se imprime en forma de tarjeta (título, situación, opciones numeradas) y se responde con `1`, `2` o `3`; `porque` (o `detalle`) da el texto largo de hoy. Así el texto y Unreal siguen diciendo lo mismo y los guiones de «se ve» prueban la tarjeta. Las órdenes de siempre siguen valiendo en el texto (las pruebas y los guiones no se rompen).
4. **Interfaz C** (bloque nuevo, estructuras fijas en `c_api_smoke.c`): `galsim_game_cards` (cuántas y de qué tipo), `galsim_game_card` (los campos numéricos e iconos), `galsim_game_card_text` (título, situación, verbo y consecuencia de cada opción, «si no decides», «¿por qué?»), `galsim_game_choose`. Para «elegir en el mapa», la tarjeta da el panel que ya existe (`galsim_game_sites`).
5. **Un sitio para cada frase corta:** como `stall_words` o `site_task_words`, cada tarjeta tiene una función propia que da sus palabras cortas, para que Iria las revise en un solo sitio.

### 6.3 Lo que no hago (alternativas descartadas)

- **Escribir las tarjetas en Unreal** (en `interfaz.json`): rápido, pero dos fuentes de verdad; lo que Iria revisa y lo que prueban los guiones dejaría de ser lo que se ve. No.
- **Recortar el texto de hoy en Unreal** (las dos primeras líneas): corta frases a la mitad y no da botones. No.

### 6.4 La herramienta de los topes

Antía añade a `galsim_life_criteria` o a una herramienta propia un `--tarjetas`: juega 20 partidas × 1 año en El común (y 20 × 1 en Una vida cuando lleguen sus tarjetas), vuelca cada tarjeta y juzga TJ1–TJ4, TJ7 y TJ8. TJ4 se hace como MP1: cada opción, pulsada en una copia del día.

---

## 7. El primer año guiado

### 7.1 Lo que pasa hoy

El día 0 te caen a la vez la meta, la asamblea de mañana con cinco propuestas y el sitio de nueve cabañas, en 1 050 palabras. El jugador no sabe por dónde empezar ni qué es lo importante.

### 7.2 La propuesta

**Al empezar, la pregunta del tutorial** (0040 §2; en la demo no hay campaña, así que S20 cambia sus opciones, P1811):

```
¿QUIERES QUE TE GUÍEN EL PRIMER AÑO?
  Sí, guíame          Ocho pasos, uno cada vez, con lo que toca en su estación.
  Solo consejos       Una línea la primera vez que aparece algo nuevo.
  No                  Nada. Se activa en Opciones → Ayudas.
```

**«Lo que toca» (siempre, también sin tutorial):** un recuadro pequeño bajo la barra con **como mucho 3 cosas** que el castro tiene pendientes ahora, sacadas de lo que ya sabe el núcleo (la meta del año, las cabañas sin techo antes del invierno, la leña para el invierno, la próxima asamblea, una casa que no llega). Cada una con una cifra («techo: 0 de 9 casas · hasta noviembre») y un botón **«Cómo»** que ilumina el botón que hay que pulsar. Es la respuesta a «se pueden hacer cosas pero no sé cómo».

**El año guiado (con «Sí, guíame»):** ocho pasos, cada uno una tarjeta con **una sola acción**, que salen cuando el calendario llega a ellos; nunca dos a la vez, nunca paran el tiempo más que la tarjeta que acompañan:

| Paso | Cuándo | Qué enseña | La acción |
|---|---|---|---|
| 1 | Día 0, llegada | Dónde estás y qué es tu papel (no mandas: propones, y las casas pueden decir que no) | «Empezar» (la cámara vuela al cerro) |
| 2 | Día 0 | Las cabañas | La tarjeta de §4.3-1, con «Que elija cada casa» resaltado |
| 3 | Día 1 | La asamblea: una propuesta, ver quién está a favor | Proponer una de tres (meta, techo, ración); las demás quedan como harían sin ti |
| 4 | Primera semana | La despensa: leer la palabra de cada casa | Abrir Castro → Comida |
| 5 | Abril | Las zonas: mandar gente a por leña | Marcar la zona de leña que sugiere la ayuda |
| 6 | Julio, siega | Bajar a una persona y volver | Doble clic en alguien, Tab para subir |
| 7 | Otoño | La asamblea de otoño y el ganado | Una propuesta |
| 8 | Invierno | Lo que pasa sin ti: «hasta el próximo aviso» | Pulsar ▶| |

- **Ninguna regla cambia con el tutorial**: misma partida, misma huella (P304).
- **El día 0 se reparte también sin tutorial** (P1811): primero la tarjeta de llegada, luego la de las cabañas; la asamblea, al día siguiente, en tres tarjetas (meta, techo, ración) y las otras propuestas plegadas en «Otras propuestas (2): como harían sin ti». La simulación no cambia: solo el orden en que se enseña.

---

## 8. Orden de trabajo: qué paradas pasan antes a tarjeta

Uxía está midiendo cada momento de decidir en `docs/qa/qa-decidir.md`; su rama aún no está subida, así que este orden es **mi criterio** y se rehace con su lista en cuanto llegue (P1812). Criterio: lo que sale antes en la partida, lo que más se repite y lo que hoy obliga a escribir.

| Orden | Parada | Por qué primero | Hoy |
|---|---|---|---|
| 1 | **El día 0 entero**: llegada, cabañas y la meta | Es lo primero que ve cualquiera; hoy 1 050 palabras y 18 órdenes escritas | Parte + tarjeta de sitios |
| 2 | **La asamblea** (cada estación) | Se repite 4 veces al año; es el corazón del gestor | Víspera + `sondear`/`proponer` escritos |
| 3 | **La comida y la simiente** (no llega, prestar, abrir la reserva) | La decisión más frecuente fuera de la asamblea | Aviso + `prestar`, `abrir-reserva` |
| 4 | **El robo de noche** (ir ya, juntar, dejarlo; el encuentro) | Para el tiempo y es la escena de U3c | `perseguir`, `encuentro` |
| 5 | **El «no» de un encargo y las zonas** | Lo que más hace el jugador con las manos | `encargo`, `mandar`, `zona` |
| 6 | **La llegada que pide sitio** | Corta y clara: buena para probar la forma | `acoger` |
| 7 | **El caso del robo** (acusar, ver el ganado, preguntar, dejarlo) | Mucho texto, decisión con fondo | `robos`, `acusar`… |
| 8 | **Una vida: las charlas** | Ya tienen 1–3 respuestas con botones; falta el verbo y la consecuencia | `responder` |

**Lo primero para enseñar:** 1 y 2 en el texto con la forma de tarjeta, para que el director lo pruebe en la consola antes de Unreal; después las maquetas de Xoán; después Unreal.

---

## 9. Interacción con otros sistemas y documentos

- **«¿Por qué?» de `demo-unreal.md` §16**: es la misma idea en las cifras; el «¿por qué?» de una tarjeta abre el texto largo de su parada, y el de una cifra, su línea de §16.
- **`menus.md` §4.1–§4.3**: la barra, los avisos y los botones de abajo se quedan; la ventana de la asamblea (§4.3) pasa a «varias seguidas»; los dilemas ya pedían «lo que pasará si no dices nada» (D4 lo generaliza).
- **0078 (el tiempo corre; se para la asamblea y lo grave)**: la columna «tiempo» de la tarjeta lo respeta; TJ8 vigila que no pare de más.
- **QA de calidad 0082**: sin ids ni números de orden en pantalla (sigue valiendo); las órdenes dejan de verse del todo.
- **Iria**: cada tarjeta trae palabras nuevas y cortas (título, verbo, consecuencia); es el paso que más le va a pedir (P1806).

---

## 10. Riesgos

- **Que lo corto mienta o simplifique de más.** Una consecuencia de 8 palabras puede prometer lo que no pasa. Mitigación: D3 (lo que sabe tu gente, nunca la verdad), «¿por qué?» siempre a mano, Iria revisa, y TJ4 comprueba que cada botón hace lo que dice.
- **Perder el fondo.** Si nadie abre «¿por qué?», las razones de cada casa no se leen. Mitigación: las fichas llevan lo que decide (votos previstos, quién dice que no); DJ3 mide si se entiende sin abrir.
- **Dos fuentes de verdad por la puerta de atrás.** La tentación de escribir las tarjetas en Unreal por ir rápido. Mitigación: §6, y la prueba de «se ve» sobre la tarjeta del texto.
- **El coste.** Pasar ocho paradas a tarjeta, con interfaz C, herramienta y maquetas, es trabajo de semanas de Antía, Xoán e Iria. Por eso la pregunta 67.
- **Demasiadas tarjetas.** Si todo es tarjeta, la cola agobia igual que el texto. Mitigación: TJ8 y la cola de §4.4; lo que no pide nada es aviso, no tarjeta.

---

## 11. Preguntas para el director (en `pendientes.md`)

64. Cómo es una decisión en Unreal.
65. Cuánto texto se ve sin pedirlo.
66. Qué guía hay en el primer año.
67. Si se paran las mecánicas nuevas hasta que esto sea jugable.

## 12. Provisionales de detalle

**Tras las frases de Iria (P1814–P1818, 28-12):** T4.2 «si los alcanzáis» es la única tarjeta sin «lo que harán» («lo decide {persona} al verlos»); T4.3 va plegada en la tarjeta 2; nunca más de 4 botones (la obra común en dos pasos, los vecinos del regalo en el mapa); T5.1 «Pedir un encargo» y T5.2e «Mandar» en gris entran con el «no» de un encargo, sin parar el tiempo; TJ1 queda en ≤ 60 y p90 ≤ 55 en el volcado real.

P1801–P1813 (en `provisionales.md`): las partes de la tarjeta (P1801), los topes (P1802), la cola (P1803), el sondeo que se ve solo (P1804), las cabañas en el mapa (P1805), verbos y consecuencias con Iria (P1806), lo que no se puede en gris (P1807), los iconos (P1808), el texto también en tarjeta (P1809), «Lo que toca» (P1810), el día 0 repartido y la pregunta del tutorial en la demo (P1811), el orden de trabajo (P1812) y las Novedades cortas (P1813).
