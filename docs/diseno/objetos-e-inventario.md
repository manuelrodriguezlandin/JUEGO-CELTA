# Objetos e inventario · Documento de diseño (cosas con sitio, interacción física e inventario)

_Roi (jugabilidad), 16-12-2026. Encargo de [0042](../decisiones/0042-interfaz-calida-inventario-interaccion-y-capas.md) §4 y §5. Viabilidad del núcleo: Antía (§11). Cómo se ve: Xoán (§8.4, maqueta v3). Base histórica: Iria. Su documento `docs/historia/04-hierro-castreno/decoracion-y-objetos-personales.md` aún no ha llegado: las cifras que dependen de él van marcadas **«pendiente de Iria»**, y mientras tanto uso `indumentaria-y-aspecto.md` (ropa, zurrón, cesto, odre) y `trabajo-tiempos-y-rendimientos.md` §7.1 bis (cargas de 20–25 kg, postes de unos 60 kg)._

**Cómo leerlo.**
- **Decidido:** visión (herramientas cuya calidad depende de quien las hace; simulación por niveles de detalle) y 0042 §4–§5 (todo ocupa un espacio real; para hacer algo hay que acercarse a la cosa; dos formas de enseñar el inventario para elegir en la demo).
- **Provisional (P330–P344):** detalle que aplica el estudio sin esperar (0020 §2); tabla en §14 y en `decisiones/provisionales.md`.
- **Propuesta:** el resto, de Roi. **Ninguna cifra de equilibrio está medida**: no hay sistema todavía.

---

## 0. En una frase

Las cosas dejan de ser números de una despensa: **cada herramienta, recipiente, prenda o montón está en algún sitio**, alguien lo hizo, se gasta, pesa y ocupa; quien quiere usarlo tiene que ir a por él. Y el realismo no puede convertirse en recados: **lo rutinario lo resuelve la persona sola**, y el jugador solo decide lo que tiene precio (qué llevar, qué dejar, a quién prestar).

## 1. Objetivo y sensación de juego

**Lo que pide el director (0042):** un inventario que funcione de forma realista, en el que todo ocupe un espacio real, y una interacción física con todo: para usar una herramienta, vas a donde está, la coges y la usas.

**Sensación que buscamos:**
- **El peso se siente en las piernas, no en una hoja.** Volver del monte con un cesto de brezo a la espalda es lento; la cámara se mueve un poco con cada paso, la respiración se oye (Uxía). No hace falta mirar ninguna cifra para saber que se va cargada.
- **Las cosas tienen historia.** «El hacha buena es la que hizo Burnus; la otra se mella.» Si alguien la presta y no vuelve, se nota en la obra.
- **Decisiones, no recados.** ¿Llevo la hoz y el cesto, o el hacha y la cuerda? ¿Vuelvo dos veces o cargo más y llego reventada? ¿Le dejo el hacha a la casa de Boutius aunque mañana la necesite yo?
- **Lo que no se mira no se gestiona.** El organizador no cuenta cuchillos; la persona no ordena cucharas.

**Contra la microgestión (reglas de diseño, P336):**
1. **«Seguir con la tarea» va sola a por lo que hace falta** (la herramienta de su casa, si está libre) y la devuelve al acabar. El jugador solo va a por algo a mano si quiere (otra herramienta, una que no es suya).
2. **Coger mete la cosa donde quepa**, sin abrir el inventario. El inventario se abre para decidir, no para guardar.
3. **Nada se pierde por un descuido del jugador** salvo que lo deje a propósito fuera de casa; lo que se queda en el campo al cerrar la franja lo recoge la persona al volver, como haría cualquiera.

**Referencias de mecánica** (sin copiar contenido): el peso que frena y la mochila de *Kingdom Come: Deliverance*; las cosas en el suelo y los montones de *RimWorld*; los almacenes con sitio de *Manor Lords*; el inventario de cuadrícula de *Escape from Tarkov* (como ejemplo de lo que puede aburrir si se lleva a todo).

## 2. Qué ve y qué hace el jugador

**Llevando a una persona:**
- Al mirar una cosa a menos de unos 2 m, la palabra de la acción (P52): «E · Coger la hoz», «E · Abrir la vasija». Manteniendo E, la rueda con las demás (6 como mucho).
- **I** abre «Lo que llevas»: lo puesto, las manos y los recipientes, con el peso total en palabras («vas cargada») y, en la forma B, en kilos (§8.4).
- **G** deja lo que tiene en la mano (propuesta; `menus.md` §20.8).
- Las cosas de su casa están donde se guardan (§5): el hacha colgada junto a la puerta, el grano en las vasijas, la leña junto al hogar. Con la vista por capas (Z, `menus.md` §20.4) se ve el interior de su propia casa.

**Como organizador:**
- No hay inventario de nadie. En **Castro (C) → Herramientas y almacén** (pestaña nueva), por casa: qué herramientas tiene y en qué estado, **en palabras** («un hacha buena, una laya gastada, sin hoz»), y lo que falta para su obra.
- Avisos con causa: «La obra de Vecius está parada: no tienen hacha y nadie se la presta.»
- Con la vista por capas, el interior de cualquier casa, con sus cosas en su sitio.

## 3. Las cosas

### 3.1 Dos clases (P330)

| Clase | Qué es | Cómo se cuenta | Ejemplos |
|---|---|---|---|
| **Pieza** | Una cosa que se distingue de las demás: alguien la hizo, tiene calidad y estado | Una a una, con su número (id) | Hacha, hoz, laya, cuchillo, huso, cesto, zurrón, odre, vasija, sayo, fíbula, molino de vaivén |
| **Granel** | Lo que se mide por cantidad y no se distingue | Cantidad dentro de un recipiente o en un montón con sitio | Grano, harina, agua, leche, bellotas, leña, brezo, paja, barro, piedra, lana sin hilar |

- Un recipiente es una pieza que **contiene** granel o piezas pequeñas (la vasija con grano, el zurrón con el cuchillo y una torta).
- Un **montón** es granel sin recipiente en un sitio (la leña junto al hogar, el brezo cortado en el monte, la piedra al pie de la obra). No se mueve solo: se lleva en cargas.

### 3.2 Lo que tiene cada cosa

| Atributo | Para qué | Quién lo da |
|---|---|---|
| **Tipo** | Qué es y qué se puede hacer con ella | Catálogo `data/objetos.json` (§11) |
| **Volumen** (litros) | Si cabe en un recipiente | Catálogo; el granel, por cantidad |
| **Peso** (gramos, entero) | Cuánto carga quien la lleva | Catálogo; el granel, por densidad |
| **Largo** (cm) | Lo largo no cabe en lo pequeño: una laya no entra en un zurrón | Catálogo |
| **Forma** (celdas) | Solo para la forma A del inventario (§8.4) | Catálogo |
| **Calidad** (0–100 %) | Rendimiento, duración y lo que aporta a lo que se hace con ella (P132: la herramienta pesa el 15 %) | Quien la hizo (§4) |
| **Estado** (0–100 %) | Cuánto le queda; se gasta con el uso | Uso y tiempo (§4) |
| **Hecha por** | La historia de la cosa | Núcleo |
| **Dueña** | La casa o la persona (lo puesto es de quien lo lleva) | Núcleo |
| **Sitio** | Dónde está (§5) | Núcleo (lógico) y Unreal (exacto, §6) |

### 3.3 Catálogo de partida (cifras: estimación de Roi, **pendiente de Iria**; ninguna medida)

| Cosa | Clase | Volumen | Peso | Largo | Forma (A) | La hace | Base |
|---|---|---|---|---|---|---|---|
| Hoz de hierro con mango | Pieza | 1 L | 0,3–0,5 kg | 40–50 cm | 1×3 | Herrero; mango, la familia | Hoces de hierro: `economia-dieta-y-calendario.md` (tabla de herramientas), [RECONSTRUCCIÓN] |
| Hacha de hierro con mango | Pieza | 2 L | 1–1,8 kg | 50–70 cm | 2×4 | Herrero; mango, la familia | Ídem; `construccion.md` §7.4 |
| Laya o azada de madera | Pieza | 3 L | 1–2 kg | 100–130 cm | 1×6 | La familia (Madera) | `indumentaria-y-aspecto.md` §3.4 |
| Cuchillo de hierro | Pieza | 0,2 L | 0,1–0,2 kg | 15–25 cm | 1×2 | Herrero | Ídem |
| Huso con fusayola | Pieza | 0,1 L | 0,05 kg | 25–30 cm | 1×2 | La familia | Fusayolas en los castros, pendiente de Iria |
| Cesto de carga (a la espalda) | Recipiente | 40–60 L | 1–2 kg | — | 4×5 | Cestería | Cestos: `indumentaria-y-aspecto.md` §3.1; capacidad, pendiente de Iria |
| Zurrón de piel | Recipiente | 5–10 L | 0,3–0,6 kg | — | 3×3 | Piel | `indumentaria-y-aspecto.md` §3.5, §3.8 |
| Saco de lana o lino | Recipiente | 20–40 L | 0,5–1 kg | — | 3×4 (blando) | Hilar y tejer | Pendiente de Iria (¿saco o solo cesto y odre?) |
| Odre de piel | Recipiente (líquidos) | 5–15 L | 0,5–1 kg vacío | — | 2×3 | Piel | `indumentaria-y-aspecto.md` §1 (odres) |
| Olla o vasija a mano | Recipiente | 5–40 L | 2–10 kg | — | No se lleva en el inventario | Alfarería | `oficios-y-artesania.md` §6 |
| Sayo de lana | Puesto | — | 1,5–3 kg | 1,5–2,5 m de lado | — | Hilar y tejer | `indumentaria-y-aspecto.md` §2.2 |
| Fíbula de bronce | Puesto | — | 10–30 g | — | — | Metal | Ídem §2.8 |
| Grano (cebada, escanda, mijo) | Granel | por litro | 0,6–0,75 kg/L (densidad aparente, física general) | — | — | Campo | Comida (ADR 0031) |
| Agua | Granel | por litro | 1 kg/L | — | — | — | — |
| Brezo, retama, junco, paja (una carga) | Granel | una carga | 20–25 kg | — | — | Recolección | `trabajo-tiempos-y-rendimientos.md` §7.1 bis (Iria, 16-12) |
| Leña (un haz) | Granel | un haz | 15–25 kg | 1 m | — | Recolección | Pendiente de Iria |
| Poste de roble verde | Pieza | — | ≈ 60 kg | 2,3–2,6 m | No cabe: entre dos o a rastras | Madera | Ídem (Iria) |
| Barro (una carga) | Granel | una carga | 20–30 kg | — | — | Construcción | Ídem; 1,6–2,4 m³ por cabaña |

**Para Iria:** qué se llevaba encima en el día a día (zurrón, bolsa al cinto, cesto, odre; ¿saco?), con qué se cargaba (cesto a la espalda, a la cabeza, al hombro, parihuelas, yugo), capacidades y pesos con fuente, y qué se colgaba del cinturón.

**Respuesta de Iria (16-12-2026):** `decoracion-y-objetos-personales.md` §2.1–2.7. Las cifras de esta tabla valen como [RECONSTRUCCIÓN] (ninguna sale de una pieza castreña pesada y publicada). Tres matices: (1) la laya es **de madera** y en el juego se dice así; (2) el saco tiene base débil (solo la analogía de Hallstatt): que exista, sin ser lo habitual; (3) **una carga de brezo, retama, junco, paja o leña de 20–25 kg es un haz atado, no cabe en un cesto de 40–60 L** (ocupa varios cientos de litros; 40 L de brezo pesan unos 2–6 kg). El cesto es para lo denso: 40 L de grano ≈ 24–30 kg. Cómo meter el haz en las reglas de §8.2 es de Roi.

## 4. Calidad y estado (P331, P332)

**La calidad sale de quien la hace** (visión), con la misma cuenta de lo hecho de `habilidades.md` (P132): nivel de quien la hace 50 %, materia 20 %, herramienta con que se hizo 15 % y tiempo dedicado 15 %. Una hoz de Burnus (Metal 7) sale «buena»; la de un aprendiz (Metal 2), «mala».

**Lo que cambia la calidad**, con la tabla de efectos de P132 (duración ×0,4–×2) y `construccion.md` §7.4:
- **Rendimiento:** horas por tarea (una mala hacha tarda más en labrar el mismo poste).
- **Duración:** cuánto estado pierde por jornada.
- **Lo que se hace con ella:** su 15 % de la calidad de lo hecho.

**El estado** baja con cada jornada de uso, según la dureza de la tarea (la roca gasta más que la tierra) y la calidad; también con el tiempo si se guarda mal (la madera a la intemperie). Se arregla (un mango nuevo, afilar) o se rehace.

**Lo que ve el jugador, en palabras** (P53): calidad **mala · corriente · buena · muy buena · de maestro**; estado **nueva · usada · gastada · mellada (o rajada) · rota**. La cifra exacta, solo en la vista de pruebas (ADR 0030). Al mirarla: «La hoz de Burnus. Buena, algo gastada.»

## 5. Dónde se guardan (P333)

**El sitio lógico**, que guarda el núcleo, es uno de estos:
1. **En una persona:** en la mano, puesto o dentro de uno de sus recipientes.
2. **En una casa:** en su vivienda (`construccion-contrato.md` §2), con su rincón: junto a la puerta, colgado de la cubierta, en el banco, junto al hogar, en una vasija. En la etapa 1 de la construcción, la casa aún puede no tener vivienda: sus cosas están donde duerme (castro viejo, abrigo o casa de parientes).
3. **En un lugar de la agenda** (casa, croa, campos, pasto_monte, bosque, rio_fuente, fuera; códigos fijos de `actividades.json`): lo que se deja en el campo o en el monte.
4. **En una obra:** los montones de material al pie de la obra y las herramientas de la tarea en curso.
5. **Dentro de un recipiente** que está en uno de esos sitios (el grano en la vasija de la casa de Boutius).

**Costumbre de guardar (propuesta):** cada tipo tiene su rincón por defecto en la casa (las herramientas grandes junto a la puerta, el grano en las vasijas del fondo, el huso en el banco). La persona devuelve lo suyo a su rincón al acabar la franja. Así el jugador siempre sabe dónde buscar, y lo que no está en su sitio **cuenta algo** («la laya no está: la tiene Vecius»).

## 6. Niveles de detalle sin contradicciones (P334)

La visión pide persona a persona donde mira el jugador y agregado lejos, coherente al acercarse. Para las cosas, tres niveles:

| Nivel | Dónde | Qué existe |
|---|---|---|
| **N0 · Agregado** | Otros castros (hoy, Alto do Castro) | Una **dotación por casa**: cuántas de cada herramienta y su calidad media; el granel, en su cuenta de siempre. Ninguna pieza con número |
| **N1 · Pieza a pieza** | El castro del jugador, en el núcleo | Cada pieza con su número, calidad, estado y **sitio lógico** (§5); quién la tiene en cada franja; el granel, por recipiente o montón |
| **N2 · En el sitio exacto** | Lo que está cerca de la cámara (Unreal) | La posición exacta de cada pieza en su sitio lógico, **calculada de forma determinista** a partir de su número y su rincón; animaciones de quien la coge y la usa |

**Las cuatro reglas de la coherencia** (son la prueba de §12):
1. **En pantalla no aparece nada que el núcleo no tenga**, ni falta nada que tenga.
2. **Acercarse o alejarse no cambia nada.** N2 es presentación pura: no toca el núcleo ni su azar (como la agenda, que es salida pura).
3. **Quien usa una pieza la tiene en la mano en su franja.** Si la agenda pone a Clutamus a cortar leña esta tarde con el hacha de su casa, el núcleo apunta que esa tarde el hacha está con él; al acercarse, se le ve con ella. Si no hay hacha libre, no corta leña (etapa O2, «sin herramienta no hay tarea»).
4. **Lo que el jugador toca queda anclado.** Si deja la hoz en el borde del campo, el núcleo apunta su sitio lógico (campos) y, además, su posición exacta en decímetros (como los solares de P319), para que siga allí al volver. Lo que nadie toca vuelve a calcularse igual.

**Pasar de N0 a N1** (cuando el jugador vaya a otro castro, con el mapa grande): las piezas se crean de la dotación con un flujo de azar propio por casa, siempre las mismas para la misma partida.

### 6.1 La gente que no lleva el jugador (P341)

- **En N1**, la agenda decide la franja y el núcleo le asigna la herramienta de su casa que esté libre (la mejor para quien más sabe, propuesta). El tiempo de ir a por ella y devolverla ya está dentro de la franja (los minutos de desplazamiento de la agenda).
- **En N2**, Unreal enseña eso: va a la puerta, coge el hacha, sube al monte, la devuelve al volver.
- **Prestar:** si su casa no tiene la herramienta, la pide a un pariente (las reglas de ayuda de `construccion-contrato.md` §4.2). El préstamo es un suceso; si no vuelve en unos días, deja memoria.
- **Idea para más adelante (no en O1–O2):** el carácter cuenta: hay quien deja las cosas tiradas y quien las cuida, y eso gasta las herramientas de su casa a distinto ritmo.

## 7. La interacción física (P335)

**Acercarse:** a menos de unos 2 m de la cosa (propuesta; algo más para lo grande, como una obra o un montón). Más lejos, la palabra no aparece.

**Verbos**, en la rueda de E (6 como mucho, P52); la acción principal depende de la cosa:

| Con qué | Acción principal (E) | Rueda (mantener E) |
|---|---|---|
| Herramienta | **Coger** | Mirar · Usar aquí (si hay tarea) · Dar a… · Guardar en… |
| Recipiente con algo (vasija, cesto en el suelo) | **Abrir** (qué tiene, P55: la cifra exacta si es de su casa) | Sacar · Meter · Cargar a la espalda · Mirar |
| Montón (leña, brezo, piedra) | **Cargar** (una carga, hasta lo que pueda) | Cargar poco · Mirar cuánto queda |
| Comida | **Comer** (si es de su casa o se la dan) | Coger · Dar a… |
| Pieza muy pesada (poste, piedra grande) | **Pedir ayuda** a quien esté cerca («Ayúdame con esto») | Arrastrar (lento, cansa mucho) · Mirar |
| Persona | **Hablar** | Dar… · Pedir… · Ayudar en su tarea · Seguir |
| Lugar de trabajo (molino, telar, hogar) | **Trabajar aquí** | Mirar · Avivar el fuego… |

**Usar:** para trabajar con una herramienta, la persona la tiene en la mano. Si el jugador pulsa F (seguir con la tarea) sin ella, la persona **va sola a por ella** (P336, regla 1): sale de la franja el tiempo de ir y volver, se ve el camino y el jugador puede interrumpirlo. Solo si no hay ninguna libre en casa aparece el aviso con su razón: «No hay hoz libre: la tiene Toutona en el campo de abajo.»

**Coger lo ajeno (P343):** una herramienta de otra casa se puede coger, pero **es un préstamo sin pedir**: si la otra casa lo ve o la echa en falta, deja memoria y algo de enfado; devolverla pronto lo arregla en parte. La rueda lo dice antes: «Coger (es de la casa de Vecius)». Pedirla hablando (tema «Pedir») es el camino limpio.

**Dar (P342):** dar una pieza o comida a alguien es un regalo o un pago; queda en la memoria y, si se acuerda así, en las deudas de *roga* (0018 §6). Recibir depende de la relación (puede negarse).

**En el texto (`galsim_texto`)**, sin posición: `coger <cosa>`, `dejar <cosa>`, `dar <cosa> <persona>`, `llevas` (el inventario) y `mirar` con las cosas del lugar. Llegan con la etapa O1.

## 8. El inventario

### 8.1 Lo puesto (P337)

Ranuras de cuerpo: **cabeza** (gorro de piel en invierno), **hombros** (sayo o manto, con su fíbula), **cuerpo** (túnica o vestido), **cintura** (cinturón o faja, con **dos cuelgues**: cuchillo, bolsa, hoz), **pies** (descalzo o zapatos de cuero), **adornos** (cuentas, aro). Base: `indumentaria-y-aspecto.md` §2. Lo puesto **no cuenta en el volumen** de los recipientes, pero sí en el peso.

Lo puesto da **abrigo** (cuando la salud tenga frío; etapa O4) y dice **quién es** (P53: el paño de una cabeza de casa). En el inventario se ve sobre una silueta de la persona.

### 8.2 Las manos y lo que se carga

- **Dos manos.** Lo que se usa va en la mano. Una laya o un cesto que se lleva en brazos ocupan las dos.
- **Recipientes:** a la espalda (cesto de carga o saco, **uno**), al hombro (zurrón u odre, **dos**), al cinto (los cuelgues de §8.1). Cada recipiente tiene **volumen**, **largo máximo** y **peso máximo** que aguanta.
- **Lo que no cabe, no cabe** (0042 §4): si no hay volumen, largo o mano libre, «Coger» sale en gris con su razón («No te cabe: llevas el cesto lleno»).

### 8.3 Lo que pesa cansa y frena (P338; equilibrio, sin medir)

La **carga** es el peso de todo lo que lleva (puesto incluido) comparado con lo que esa persona aguanta, que depende de su **fuerza** (0015 §7: cada persona la suya, media algo menor en las mujeres, con mucho solapamiento), su edad y su estado (cansancio, embarazo, enfermedad).

| Carga (adulto de fuerza media) | Palabra | Andar | Cansancio | Correr |
|---|---|---|---|---|
| Hasta ~10 kg | **Ligera** | Normal | Normal | Sí |
| ~10–25 kg (una carga de brezo, Iria) | **Cargada** | ×0,85 | ×1,5 | Poco |
| ~25–40 kg | **Muy cargada** | ×0,65 | ×2,5 | No |
| ~40–60 kg | **Al límite** | ×0,4, con paradas | ×4 | No |
| Más | **No puede** | — | — | Entre dos, a rastras o en dos viajes |

- Los umbrales se escalan con la fuerza de la persona (de ×0,6 a ×1,4, propuesta) y bajan con la edad, el cansancio y el último tramo del embarazo.
- Los kilos de la tabla son una propuesta de juego **pendiente de Iria** (lo que se cargaba a la espalda en sociedades campesinas) y de medir en la maqueta.
- **Para la gente que no lleva el jugador** (etapa O4): la misma tabla da los viajes del acarreo de la obra (idea de Iria: que el acarreo cueste por peso, para que el barrero cercano y los postes de dos personas se noten).

### 8.4 Dos formas de enseñarlo, para que el director elija en la demo (0042 §4; P339)

Las dos usan **las mismas reglas** (volumen, largo y peso de §8.2–§8.3): solo cambia cómo se ve. Xoán hace las dos en la maqueta v3 con el mismo contenido: Comea volviendo del monte con un cesto de brezo, la hoz al cinto, el zurrón con el cuchillo y una torta, y el odre.

**Forma A · Cuadrícula con la forma de cada cosa**

```
┌ LO QUE LLEVAS · Comea ──────────────────────────────────────────────── vas muy cargada ┐
│  (silueta)        MANOS            CESTO A LA ESPALDA (brezo)      ZURRÓN              │
│   gorro: —        [  vacía  ]      ┌─┬─┬─┬─┐                       ┌─┬─┬─┐             │
│   sayo ▣ fíbula   [  vacía  ]      │▓│▓│▓│▓│  brezo, una carga     │╪│◯│ │ cuchillo,   │
│   vestido ▣                        │▓│▓│▓│▓│  (lleno)              │╪│ │ │ una torta   │
│   faja ▣  ⊢hoz⊣                    │▓│▓│▓│▓│                       └─┴─┴─┘             │
│   pies: descalza                   │▓│▓│▓│▓│                       ODRE  ▒▒▒░ agua     │
│                                    │▓│▓│▓│▓│                                           │
│                                    └─┴─┴─┴─┘                                           │
│  [E Coger] [G Dejar] [Dar a…] [Comer]           Arrastra una cosa para cambiarla de sitio │
└────────────────────────────────────────────────────────────────────────────────────────┘
```
- **Lo bueno:** se ve de un golpe qué cabe; la forma explica por qué la laya no entra en el zurrón.
- **Lo malo:** invita a jugar al Tetris (microgestión); y un saco o un zurrón son **blandos**: la cuadrícula los vuelve cajas, lo que es menos realista que el volumen.

**Forma B · Lista con volumen y peso**

```
┌ LO QUE LLEVAS · Comea ──────────────────────────────────────────────── vas muy cargada ┐
│  (silueta con lo puesto)     Peso: unos 29 kg de unos 35 que llevas bien  ██████████░░ │
│                                                                                       │
│  A LA ESPALDA · Cesto de carga (bueno)               lleno ██████████  50 de 50 L    │
│     Brezo, una carga                                   24 kg                           │
│  AL HOMBRO · Zurrón de piel                           ███░░░░░░░  2 de 8 L            │
│     Cuchillo (corriente, de Burnus)                    0,2 kg                          │
│     Una torta                                          0,3 kg                          │
│  AL HOMBRO · Odre                                     ███████░░░  agua, unos 4 L      │
│  AL CINTO · Hoz (buena, algo gastada)                  0,4 kg                          │
│  EN LAS MANOS · nada                                                                    │
│  [E Coger] [G Dejar] [Dar a…] [Comer] [Pasar a…]                                       │
└────────────────────────────────────────────────────────────────────────────────────────┘
```
- **Lo bueno:** rápida, legible, sin Tetris; el volumen de un recipiente blando es lo que manda de verdad; la calidad y quién la hizo caben en la misma línea.
- **Lo malo:** se «ve» menos el espacio; hay que leer.

**Postura de Roi:** **B**, con el dibujo del recipiente llenándose a la izquierda de cada línea (para que el espacio también se vea). Razón: con recipientes blandos la cuadrícula es menos realista que el volumen, y el Tetris es la microgestión que este juego quiere evitar. Pero se elige en la demo, con las dos delante.

**Con las ayudas en «inmersión total»** (P53), la forma elegida sin cifras: solo palabras («casi lleno», «vas muy cargada»).

## 9. El organizador

- **Castro (C) → Herramientas y almacén**, por casa: herramientas en palabras, lo que le falta a su obra, y el grano en horquilla (P39, sin cambios).
- **Avisos** cuando una obra o una tarea se para por una herramienta, con causa y «Ir allí».
- **Proponer a la asamblea** (más adelante): «Las herramientas grandes, de todos» (préstamo obligado entre casas), como norma con su coste. No antes de que exista O2 y se mida.
- **El organizador no mueve cosas.** No manda a nadie (0018 §10); para llevar algo de un sitio a otro, baja a una persona.

## 10. Interacción con otros sistemas

| Sistema | Qué cambia |
|---|---|
| **Comida** (ADR 0031) | El grano de cada casa **vive en sus recipientes**. Hasta la etapa O3, la cuenta de la comida sigue siendo la verdad y los recipientes la enseñan (repartida entre sus vasijas por una regla fija); desde O3, la cuenta es la suma de los recipientes y las pérdidas dependen del sitio (fosas y granero, `construccion-contrato.md` etapa 2) |
| **Construcción** | Las tareas piden **herramientas** (§7.4 de `construccion.md`, P147) y **materiales en montones** al pie de la obra, que llegan en cargas (§8.3). Etapa O2 = etapa 4 de la construcción; O3 = acarreo por peso |
| **Habilidades** (ADR 0037) | Hacer herramientas practica Metal, Madera, Cestería y cuerda, Piel y Alfarería, que hoy no se practican (P176) |
| **Agenda** (ADR 0026) | Sigue siendo salida pura. El núcleo de objetos lee el plan del día para saber quién tiene cada pieza; la agenda lee, como mucho, si hay herramienta libre (como lee las habilidades, P136) |
| **Asamblea** | Préstamo de herramientas como norma posible (más adelante) |
| **Primera persona** | §7 de `primera-persona.md` («la v0, herramientas de atrezo») pasa a ser este documento desde O1 |
| **Salud** (futura) | Abrigo de lo puesto, cansancio por la carga |
| **Comercio** (fase 4) | Lo que se cambia son estas cosas, con su calidad |

## 11. Qué toca al núcleo, por etapas (para que Antía lo valore)

**Principio:** los objetos son un sistema más (`ItemsSystem`, el nombre es de Antía), con su registro como `People` (ids densos que no se reutilizan; las piezas rotas se conservan para la crónica), su `save`/`load`, su huella y su prueba de determinismo. Se registra en todo castro **apagado**, y la fundación lo enciende en el del jugador, como la comida y las habilidades.

| Etapa | Qué entra | Criterio de aceptación | Va con |
|---|---|---|---|
| **O0 · Sin núcleo** | Maqueta v3 y primera escena en Unreal con cosas de atrezo que se cogen, se dejan y se ven en el inventario (datos fijos) | El director prueba las dos formas del inventario | Ya (Xoán) |
| **O1 · Piezas con sitio** | `data/objetos.json` (tipos con volumen, peso, largo, forma, clase, habilidad que la hace, `certeza` y `fuentes`); registro de piezas del castro del jugador; **dotación de partida** por casa (lo que el grupo sube de Alto do Castro); sitio lógico (§5) y quién la tiene en cada franja; órdenes coger, dejar, dar y guardar (§11.1); en el texto, `llevas`, `coger`, `dejar`, `dar`. **Sin desgaste ni efectos**: las herramientas siguen «dadas por presentes» (P320) | Ninguna pieza en dos sitios; misma huella con y sin mirar; guardar → cargar → continuar idéntico | Construcción etapa 1 o 1b |
| **O2 · Calidad, desgaste y fabricación** | Calidad según quién la hace (§4), desgaste por jornada y dureza, arreglar y rehacer; recetas (habilidad, materia, jornadas); **sin herramienta no hay tarea**; préstamo entre parientes; avisos | Los de la etapa 4 de `construccion-contrato.md` §11 (una casa sin hacha no levanta armazón hasta conseguirla; nivel 7 dura ×1 y nivel 2, ×0,6) | **Construcción etapa 4** |
| **O3 · Granel con sitio** | Montones y recipientes de granel; acarreo en cargas por peso y distancia; la comida pasa a ser la suma de sus recipientes, con pérdidas por sitio | La cuenta de la comida cuadra al entero con la suma de recipientes (como `FoodLedger` hoy); los criterios C1–C9 siguen pasando | Construcción etapas 2 y 3 |
| **O4 · Carga y abrigo** | Tabla de carga (§8.3) para todos (viajes de acarreo), abrigo de lo puesto con la salud | El acarreo de una cabaña sale en la horquilla de Iria | Salud y frío |
| **O5 · Lejos** | Dotación N0 en otros castros y paso de N0 a N1 al llegar; intercambio | Llegar a un castro da siempre las mismas piezas en la misma partida | Mapa grande, comercio |

### 11.1 Órdenes (al final de `order_kind`; códigos 500–504, propuesta)

Caben en los 4 enteros de la cola (ADR 0022); `primera-persona.md` §13 ya dejaba «dar u ofrecer un objeto concreto» para cuando las cosas tuvieran número:

| Orden | Sujeto | p0 | p1 | p2 | p3 |
|---|---|---|---|---|---|
| 500 Coger | La persona | Pieza o recipiente de granel | Franja | Recipiente destino (0 = la mano) | Cantidad (granel) |
| 501 Dejar | La persona | Pieza | Franja | Sitio lógico (código de lugar o recipiente) | Posición exacta en dm, empaquetada (0 = rincón por defecto) |
| 502 Dar | La persona | Pieza | Franja | A quién | Cantidad |
| 503 Guardar en | La persona | Pieza | Franja | Recipiente | Cantidad |
| 504 Comer | La persona | Recipiente o pieza de comida | Franja | — | Cantidad (g) |

**El problema del día:** como los partes de franja, estas órdenes entran al día siguiente (la cola solo admite días futuros), y mientras tanto el núcleo ya planeó el día. Propuesta, como para la conversación (`primera-persona.md` §13): una **consulta de solo lectura** «¿quién tiene previsto usar esto hoy?», para que la interfaz avise antes («Clutamus iba a usar esta hacha esta tarde»), y que el parte del día siguiente corrija ese día (Clutamus no la encontró y su franja fue otra). La solución técnica es de Antía.

**Sucesos nuevos** (al final de `event_kinds.hpp`): pieza hecha, pieza rota, préstamo, préstamo devuelto, regalo, coger lo ajeno.

**Rendimiento (ADR 0029):** en N1 hay del orden de 10–20 piezas por casa (unas 150 en Castrolandín); nada recorre todas las piezas por persona y día: índice por casa y por sitio. A 15 000 personas solo el castro del jugador está en N1.

**Partida guardada:** sube `World::kSaveFormatVersion`; la prueba de robustez añade el cargador de `objetos.json` y el bloque del sistema.

## 12. Métricas para comprobarlo

| Qué | Cómo se mide | Objetivo |
|---|---|---|
| **Una pieza, un sitio** | Prueba automática: cada día, cada pieza en exactamente un sitio; ninguna desaparece sin suceso | Siempre |
| **Mirar no cambia nada** | Huella igual jugando un guion con y sin abrir `llevas` y `mirar` | Misma huella |
| **Sin recados** | En la maqueta y en la demo: acciones de inventario que el jugador hace a mano en una franja normal de trabajo con «seguir con la tarea» | 0–1; 2 como mucho en un acarreo |
| **El peso se nota** | Maqueta: tiempo de volver del monte con un cesto de brezo frente a ir vacía | Un 15–35 % más lento (sin medir) |
| **Herramientas que importan (O2)** | `galsim` con 100 semillas: franjas de obra perdidas por falta de herramienta | 5–15 %: se nota sin parar el castro (sin medir) |
| **Cuál de las dos formas** | Demo: el director mete la hoz en el zurrón, saca la torta y deja el cesto, con A y con B | Elige él |

## 13. Riesgos

- **Microgestión.** «Todo con interacción» puede volverse una lista de recados. Mitigación: las tres reglas de §1 y la métrica «sin recados»; si la demo aburre, se amplía lo que la persona hace sola.
- **Contradicciones entre niveles.** Si Unreal decide algo que el núcleo no sabe (dónde quedó el hacha), al alejarse y volver cambia. Mitigación: las cuatro reglas de §6; N2 nunca escribe en el mundo salvo con órdenes.
- **El día de retraso de las órdenes** (§11.1) es lo más delicado del contrato; si sale caro, se puede empezar con las cosas que solo toca el jugador.
- **Cifras inventadas.** Ninguna capacidad ni peso entra en `data/` sin fuente o sin marcarse como propuesta de equilibrio. Todo lo de §3.3, pendiente de Iria.
- **Alcance.** «Todas las cosas» es mucho. O1 se limita al catálogo de §3.3; el resto entra por etapas con su sistema.

## 14. Provisionales de detalle (P330–P344)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P330 | Dos clases de cosas: piezas (una a una, con número, calidad y estado) y granel (cantidad en un recipiente o un montón con sitio) | Todo como piezas; todo como cantidades | Todo el sistema |
| P331 | Calidad de una pieza con la cuenta de P132 (nivel de quien la hace 50 %, materia 20 %, herramienta 15 %, tiempo 15 %); en palabras: mala, corriente, buena, muy buena, de maestro | Calidad solo por el nivel | Herramientas, inventario |
| P332 | Estado 0–100 % que baja por jornada según la dureza y la calidad; en palabras: nueva, usada, gastada, mellada o rajada, rota; se arregla o se rehace | Sin desgaste; desgaste por días | Herramientas |
| P333 | Sitio lógico (persona, casa con su rincón, lugar de la agenda, obra o recipiente) en el núcleo; cada tipo tiene un rincón por defecto en casa y la persona devuelve lo suyo al acabar la franja | Posición exacta siempre en el núcleo | Dónde se busca cada cosa |
| P334 | Tres niveles: N0 dotación por casa (otros castros), N1 pieza a pieza (castro del jugador), N2 posición exacta determinista en Unreal; lo que el jugador toca se ancla en decímetros | Todo pieza a pieza en todas partes | Coherencia al acercarse |
| P335 | Interacción a menos de unos 2 m, con la acción principal en E y la rueda (P52); verbos de la tabla de §7 | Interacción a distancia | Modo persona |
| P336 | Contra la microgestión: «seguir con la tarea» va sola a por la herramienta y la devuelve; coger mete la cosa donde quepa; lo que queda en el campo se recoge al volver | Todo a mano | Ritmo del modo persona |
| P337 | Lo puesto en ranuras de cuerpo (cabeza, hombros, cuerpo, cintura con dos cuelgues, pies, adornos); dos manos; un recipiente a la espalda y dos al hombro | Más ranuras; sin ranuras | Inventario |
| P338 | Carga por fuerza, edad y estado: ligera, cargada, muy cargada, al límite, no puede (de ~10 a ~60 kg para un adulto medio; ×0,85 a ×0,4 al andar). Sin medir, pendiente de Iria | Sin efecto del peso; solo un tope | Velocidad y cansancio |
| P339 | Las dos formas del inventario en la maqueta (A cuadrícula, B lista con volumen y peso) con las mismas reglas; postura de Roi, B | Solo una | Inventario (elige el director en la demo) |
| P340 | Hasta O3, la cuenta de la comida es la verdad y los recipientes la enseñan; desde O3, la comida es la suma de sus recipientes | Pasar la comida a recipientes desde O1 | Comida |
| P341 | La gente que no se lleva coge la herramienta libre de su casa para su franja (la mejor para quien más sabe) y la devuelve; si no hay, la pide a un pariente | Herramientas sin dueño | Lo que se ve al acercarse |
| P342 | Dar una pieza o comida deja memoria y, si se acuerda, deuda de *roga*; quien recibe puede negarse | Dar sin efectos | Relaciones |
| P343 | Coger lo de otra casa es un préstamo sin pedir: la rueda lo avisa; si se ve o se echa en falta, deja memoria y enfado; devolverla pronto lo arregla en parte | Prohibido; sin efectos | Modo persona |
| P344 | Órdenes 500–504 (coger, dejar, dar, guardar en, comer) con la pieza por su número; consulta «¿quién tiene previsto usar esto hoy?»; sucesos nuevos al final de su lista | Otros códigos | Contrato con el núcleo |

## 15. Preguntas para el director

Ninguna de rumbo: 0042 ya decide el qué. **Lo que elige en la demo:** la forma del inventario (A o B, P339). Lo demás es detalle provisional que verá en la maqueta v3.

## 16. Lista → Iria y → Antía

- **→ Iria** (en `decoracion-y-objetos-personales.md`): qué se llevaba encima y cómo se cargaba; capacidades y pesos de cesto, zurrón, odre y saco (¿hay base para el saco?); pesos de hoz, hacha, laya y cuchillo del 300 a. C.; qué se colgaba del cinturón; dónde se guardaban las cosas dentro de la casa (rincones de §5); cargas a la espalda en sociedades campesinas para la tabla de §8.3.
- **→ Antía:** viabilidad de O1 (registro de piezas, sitio lógico, quién la tiene por franja) y del problema del día de §11.1; si prefieres otro reparto de etapas, dímelo. Nada de esto se implementa antes de que lo veas y de que el director vea la maqueta.

## 17. Viabilidad técnica de O1 y del problema del día (Antía, 2026-12-16)

**O1 cabe, y barato.** Se puede hacer con el mismo molde que las obras de la construcción (ADR 0043), sin piezas nuevas en el núcleo:
- **Registro:** ids densos que no se reutilizan y piezas rotas conservadas, con `save`/`load`, huella y robustez.
- **Tamaño:** unas 150 piezas en Castrolandín.
- **Quién tiene cada pieza en cada franja:** puede ser **derivado**, sin guardarse. Sale de la agenda del día y de las piezas de la casa, por una regla fija (la mejor para quien más sabe, P341), con una lista de piezas libres por casa y por tipo.
- **Qué se guarda:** solo el sitio lógico de cada pieza y las anclas en decímetros de lo que tocó el jugador.
- **Coste estimado:** ≤ 100 ns por persona-día (las obras cuestan 66–103). Nada recorre todas las piezas por persona.

**Un aviso que viene de la construcción.** Las casas provisionales se juntan y se separan (bodas, huérfanos acogidos): en las obras eso dejó 1 233 casas-día con dos cabañas (P367). Propongo que la dueña de una pieza sea **una persona de referencia con su heredero**, como en las obras (P313), y la casa se derive cada día. Si la dueña es «la casa», cada fusión obliga a decidir de quién es el hacha.

**El problema del día.** El núcleo da días enteros a Unreal (0041), así que cuando el jugador coge el hacha el día D ya está calculado. Lo que propongo:
1. **La cola de órdenes no cambia:** 500–504 se aplican al empezar D+1, antes que nada, y repetir la partida da la misma huella. Es lo mismo que dar la orden «al final de D».
2. **Una consulta de solo lectura**, `planned_user(pieza, franja)`, para el aviso que propone Roi («Clutamus iba a usar esta hacha esta tarde»).
3. **En O1, que no tiene efectos**, lo que queda de D se corrige solo en la presentación. Como los poseedores son derivados, el núcleo los recalcula para las franjas que faltan de D sin tocar la huella, y la consulta responde coherente todo el día.
4. **Desde O2** («sin herramienta no hay tarea») esto ya no basta: la franja de Clutamus en D ya pasó en el núcleo. Hay dos salidas: aceptar que el jugador manda desde D+1 (Unreal enseña a Clutamus buscando el hacha), o que el núcleo avance por franjas (tres pasos al día). Antes de O2 mediré cuánto cuesta avanzar por franjas; mi recomendación provisional es la primera.

**Reparto de etapas:** de acuerdo con el de §11. O1 puede ir detrás de la construcción 1b, como propone Roi.
