# QA 1 del monte (M1a, M1b, M1c; ADR 0075)

_Uxía (sonido, papel de QA), 19-12-2026, sobre `main` 05a60ea. Compilado en `build/uxia` (debug). Jugado como jugadora con `galsim_texto`: el guion `sim/tests/guiones/monte.txt`, partidas de El común de 3 años con las semillas 7, 11, 23 y 42 (con y sin `--pruebas`, con y sin `--vecinos`), una partida de Una vida (semilla 42, Alluquius, 400 días) y `guardar`/`--cargar` con quemas pendientes. `ctest -R monte` pasa (2 de 2)._

## Resumen

| Gravedad | Puntos |
|---|---|
| Crítico | 1 (QM1) |
| Importante | 5 (QM2–QM6) |
| Menor | 15 (QM7–QM21) |
| Observaciones y lo que no se pudo probar | QM22, QM23 |

**Lo que funciona:** ningún cuelgue ni hueco `{…}` en todas las partidas; guardar y cargar con una 720 pendiente o con las 114 ya votadas sigue igual (misma huella al día 1094, semilla 7); las frases del parte son sobrias y se entienden; la línea que junta las sendas que se tapan el mismo día (P986) funciona; «Linda con:» bajo la quema prevista es justo lo que hace falta para decidir, y con `--pruebas` (probabilidad por linde y factores) es una herramienta muy buena; la asamblea de invierno lleva sola la 114 de la costumbre en vuestro año y dice «les toca a los del castro viejo» en el suyo; el «no» del jugador a la braña sale y se respeta, y la braña queda «este año no se quema».

---

## Crítico

### QM1 · Se puede quemar una y otra vez el mismo trozo, recién quemado, y arruinar el monte en una semana
- **Reproducir:** `galsim_texto --seed 42 --pruebas`; `dia 319` (2-II-299 a. C.) y luego, cada día, `quemar monte mañana` + `dia` (7 veces).
- **Qué pasa:** cada orden se acepta («aplicada») aunque el monte del castro se quemó el día antes. Arde el 4-II, el 8-II, el 9-II y otra vez el 10-II **sin orden nueva** (las órdenes que «no prendieron» siguen pendientes y se acumulan). En 6 días: dos escapes al campo de dos casas (Alluquius y Vecius), dos al monte del castro viejo (conflicto B con `--vecinos`), −15 de prestigio y **suelo perdido para siempre dos veces** («Tanto fuego en el monte del castro: la tierra se ha quedado pobre…», `suelo perdido 2`). El trozo recién quemado sigue contando como combustible para el escape.
- **Esperaba:** que un trozo quemado este año (o en etapa 0–1, «aún negro») no se pudiera volver a quemar en la misma ventana: rechazo con una frase («Se quemó hace 4 días: no queda qué quemar») o que la orden sustituya a la anterior en vez de sumarse. Hoy un jugador que repite la orden por no ver nada (lo natural en texto) destroza el suelo, que es lo único irreversible del sistema. → @Antía (regla), @Roi (¿se puede quemar un trozo en etapa 1?).

## Importante

### QM2 · Los trozos se ven por su nombre pero las órdenes piden un número que no aparece en ningún sitio
- **Reproducir:** `monte` enseña «el trozo de arriba», «el trozo de la solana»… En la asamblea de invierno (semilla 7, `dia 1005`): `proponer quema_compartida a collado arriba` → «Lo tercero solo puede ser «insistir».»; `proponer quema_compartida a collado 9` → el mismo mensaje. `quemar monte arriba` → «el trozo va con su número (1 a 1)». Con número (`... collado 3`) funciona.
- **Esperaba:** aceptar el nombre del trozo («arriba», «solana») o, al menos, que `monte` ponga el número delante de cada trozo; un error que diga «el collado tiene 6 trozos (1 = de abajo … 6 = de arriba)». El de «insistir» es engañoso. Además nadie le explica al jugador qué es un trozo (unas 25 ha de un sitio, que se quema de una vez): una línea en `ayuda` o en la cabecera de `monte` basta. → @Antía (texto), @Roi.

### QM3 · La víspera con viento de una quema pendiente no corta el tiempo: el dilema «mañana o esperar» no llega al jugador
- **Reproducir:** semilla 42, `dia 319`, `quemar monte` (el primer día bueno), `seguir hasta aviso` (y también `seguir`): el 3-II sale «Mañana viene viento: no es día de quemar», pero el tiempo corre 45 días hasta la asamblea. Se entera a la vez de que no prendió el 5-II y de que ardió el 8-II.
- **Esperaba:** §10.8 de `monte.md`: «Corta el tiempo: el escape (los dos modos) y, en El común, la víspera de una quema pendiente con viento (P821)». ADR 0075 (M1b, punto 9) lo dejó fuera y Roi (§10.15) solo mandó a M2b lo de Una vida; en El común queda sin dueño. Sin este corte, la tarjeta «Quemar mañana / esperar» no se puede jugar. → @Roi (decidir), @Antía.

### QM4 · El escape solo corta «seguir hasta aviso»; con «seguir» queda enterrado entre catarros
- **Reproducir:** semilla 42, `dia 320`, `quemar monte mañana`, `seguir` → salta al 19-III; el escape del 4-II es una línea entre 15 catarros. Con `seguir hasta aviso` sí corta («el fuego de la quema se ha escapado»). Además, la `ayuda` de «seguir hasta aviso» dice «frena solo con lo grave: una muerte, un mal de pecho, la asamblea», sin el fuego.
- **Esperaba:** que el director, que juega con `seguir`, vea el escape. O bien que `seguir` también pare en febrero y marzo con quemas pendientes, o bien que el parte saque arriba, aparte, lo del monte (como hace «al cerrar la estación»). Y añadir el fuego a la ayuda. → @Antía, @Roi.

### QM5 · «Lo van a reclamar» no pasa nunca en el texto por defecto, y con vecinos la cuenta cae en silencio sobre otra casa
- **Reproducir:** semilla 42 como en QM1. Sin `--vecinos` (lo normal en el texto): «Desde el monte del castro, el fuego pasó al monte de los del castro viejo. Lo van a reclamar.» y no hay reclamación nunca. Con `--vecinos --pruebas`, `cuentas` enseña «conflicto 7: alto_do_castro contra casa de Alluquius · fuego · escala B», pero el parte no dice nada: ni que se abre, ni que la responde la casa de Alluquius (la que más gente puso en la cuadrilla, P994), que además es **la casa cuyo campo se había chamuscado** en la quema anterior.
- **Esperaba:** sin vecinos, una frase que no prometa lo que no llega (o «Los del castro viejo no van a olvidarlo.»). Con vecinos, una línea del parte que diga quién responde. Y que quien sufrió el escape no cargue también con la cuenta del vecino por la misma quema, o al menos que se diga. → @Antía (texto), @Roi (P994).

### QM6 · Las cuadrillas de la quema no pisan la senda: la braña y el collado se cierran semanas después de quemarlos
- **Reproducir:** semilla 7, sin órdenes, 3 años (`seguir` ×14). La cuadrilla va al collado el 6-II, el 4-III y el 12-III-297 a. C. y a la braña el 5-II; el 20-III: «Se han cerrado las sendas de la braña alta, del collado…; se pasa mal». Con `--pruebas`, el 13-III: «La senda del collado: tapada de hierba [pisada hace 1088 días]».
- **Esperaba:** que ir a quemar (y a rozar) cuente como paso, como cualquier ida a un sitio (§3.3: «cada ida a un sitio pisa su senda»). Hoy el parte se contradice a la vista: se quema el collado y a la semana «nadie va por allí». → @Antía.

## Menor

### QM7 · «Quemar mañana» fuera de la ventana se convierte en «haga el día que haga» desde el 1-II y pierde una jornada al día
- **Reproducir:** semilla 42, `dia 100`, `quemar monte mañana`; el texto solo dice «se resuelve mañana». `monte` dice luego «en cuanto se pueda, haga el día que haga». El 1, 2 y 3-II van a quemar y «no prendió» cada día; el 3-II sale a la vez «Mañana viene viento: no es día de quemar», cuando la quema irá igual.
- **Esperaba:** al dar la orden fuera de febrero-marzo, decir «Queda para febrero». Que la víspera no diga «no es día de quemar» si la orden es «mañana, haga lo que haga» (mejor: «Mañana sopla, y vais a quemar igual»). → @Antía, @Iria (frase).

### QM8 · La víspera promete buen día y diluvia todo el día; la cuadrilla sube a quemar bajo la lluvia
- **Reproducir:** semilla 42, `dia 319`, `quemar monte`, `dia` ×2: el 4-II «Mañana, sin viento; la tierra lleva días seca. Lo más seguro es que sea buen día.»; el 5-II «Llueve por la mañana, por la tarde, en la velada y de noche» y «Quemar el monte» en la agenda; «el monte estaba mojado y no prendió».
- **Esperaba:** «Lo más probable» (la frase de §10.8) en vez de «Lo más seguro», que suena a promesa. Y, si llueve por la mañana, que la cuadrilla no salga (se pierde igual la jornada, pero no se ve a 6 personas prendiendo fuego bajo la lluvia). → @Iria (frase), @Roi.

### QM9 · Normas aprobadas: la 114 sale dos veces, sin sitio, y «se aplica» meses después de quemar
- **Reproducir:** semilla 7, 3 años sin órdenes: en junio y septiembre de 297 a. C. siguen dos líneas iguales «Quemar el monte que compartís con el castro viejo: Sí, el primer día bueno (21 de diciembre de 298 a. C.; se aplica)». Igual con «No, este año no».
- **Esperaba:** el sitio y el trozo en cada línea y que caduque al acabar la ventana (o «hecho el 12 de marzo»). → @Antía.

### QM10 · El panel del monte dice «buen pasto» de un trozo negro y con la tierra pobre
- **Reproducir:** QM1: «El monte del castro: buen pasto · … / todo: buen pasto · quemado: aún negro · la tierra se ha quedado pobre».
- **Esperaba:** mientras está negro, la palabra de la quema manda («recién quemado»), sin «buen pasto». → @Antía.

### QM11 · «Este año no se quema» sale debajo de «Sendas:»
- **Reproducir:** semilla 42, `no-quemar monte` + `dia` + `monte`; o semilla 7 votando «no» a la braña: «Sendas:» y debajo «La braña alta: este año no se quema.» (si todas las sendas están abiertas no se lista ninguna y la línea queda colgando de ese título).
- **Esperaba:** su propio título («Quemas:») y, en Sendas vacías, «todas abiertas» como el día 0. → @Antía.

### QM12 · Los sitios de bosque no salen en `monte`, pero sí en «Linda con:»
- **Reproducir:** `monte` lista solo el monte del castro, la braña y el collado; la quema prevista del monte del castro «linda con el robledal de la vaguada», que el escape deja con menos leña. `quemar robledal` contesta «En el robledal del valle no hay monte que quemar» (elige uno de los dos robledales sin avisar).
- **Esperaba:** los bosques en `monte` (una línea: «robledal: bosque; da leña») y avisar si el nombre es ambiguo. → @Antía.

### QM13 · `no-quemar` se confirma como «Quemar un trozo del monte de lo común»
- **Reproducir:** `no-quemar monte` → «Orden 2 enviada: «Quemar un trozo del monte de lo común»».
- **Esperaba:** «No quemar este año el monte del castro». → @Antía.

### QM14 · La quema que pediste «el primer día bueno» aparece como «mañana (lo mandaste tú)»
- **Reproducir:** semilla 42, `quemar monte` el 2-II; el 4-II `monte`: «El monte del castro: mañana (lo mandaste tú)».
- **Esperaba:** «mañana, que es día bueno» o «el primer día bueno: mañana». Parece que el jugador haya pedido quemar con cualquier tiempo. → @Antía.

### QM15 · Línea doble de viento
- **Reproducir:** semilla 42, el 3-II con quema pendiente: «Tiempo de hoy: Helada al amanecer. Mañana viene viento.» y debajo «Mañana viene viento: no es día de quemar.»
- **Esperaba:** una sola línea (la segunda). → @Antía.

### QM16 · Razones de la asamblea que no casan con quemar
- **Reproducir:** semilla 7, asamblea de invierno de 298 a. C.: en la 114 de la costumbre, todas las casas «no se decide» con «Tanto cuidado nos hará perder el año.»; en el «no» del jugador, «El que no sale al monte no trae caza.» y «Mi ganado lo pagaría.» (¿pagaría el no quemar?). Y «Tu voz · a favor · peso 0,0» en la 114 que llevó la costumbre, no tú.
- **Esperaba:** razones propias de la quema («Si sopla, se nos va a los campos», «El ganado necesita el rebrote») y que tu voz no salga si no la llevaste. → @Roi, @Iria.

### QM17 · Primer invierno: la opción «Lo que diga la costumbre» sin decir qué dice
- **Reproducir:** cualquier semilla, asamblea de invierno de 300 a. C.: ni «os toca» ni «les toca»; no se quema nada (ningún trozo cumple los 5 años).
- **Esperaba:** «Este año ningún trozo pide fuego.» para que el jugador no espere humo. → @Antía, @Iria.

### QM18 · `abrir-senda` rechazada sin razón y aceptada en una senda que no está tapada
- **Reproducir:** semilla 42, `dia 100`, `abrir-senda vado` dos veces: la primera «aplicada» (la senda estaba estrecha, no tapada), la segunda «rechazada; hoy no es posible».
- **Esperaba:** «La senda del vado está abierta: no hace falta» al escribirla (como ya hace el día 0) y la razón en el rechazo. → @Antía.

### QM19 · Una vida: «quemar», «no-quemar», «abrir-senda» y «monte» dicen «No entiendo»
- **Reproducir:** `--modo vida`, `elegir 1`, `quemar monte` → «No entiendo «quemar» en el modo persona», mientras `encargo` y `proponer` explican «En Una vida no hay organizador…». `hacer quemar el monte` el 21-III se acepta («Haces: quemar el monte») sin quema ninguna (ya sabido: M2b).
- **Esperaba:** el mismo mensaje de organizador para las órdenes del monte; `monte` como vista de lo que la persona sabe (o «Lo ves al ir»). → @Antía (M2b).

### QM20 · El prestigio baja al día siguiente del aviso
- **Reproducir:** semilla 42, `dia 320`, `quemar monte mañana`, `dia`: el parte del 4-II dice «pierdes prestigio» y la cabecera sigue en «Prestigio: 78»; pasa a 73 el 5-II.
- **Esperaba:** que la cifra y la frase coincidan el mismo día (o «perderás»). → @Antía.

### QM21 · «Los de más allá del castro viejo» en «Linda con:» sin que el jugador sepa quiénes son
- **Reproducir:** semilla 7, quema prevista de la braña: «Linda con: … el monte de los de más allá del castro viejo».
- **Esperaba:** es la voz de la gente (Iria ya lo aceptó); bastaría el nombre la primera vez («los de Xinzo, más allá del castro viejo») o una línea en el códice. → @Iria.

## Observaciones y lo que no se pudo probar

### QM22 · Observación (no fallo): lo compartido se cierra mucho más deprisa de lo que la costumbre lo quema
En las semillas 7, 11 y 23, a los 3 años están en matorral cerrado 5 de 6 trozos del collado y 3 de 4 de la braña; la costumbre quema un trozo por sitio cada dos años. El parte es una procesión de «…ya es matorral cerrado: el ganado apenas encuentra pasto» y el jugador solo tiene una palanca cada dos años (la 114). En la semilla 7 hay hambre en tres casas en marzo de 297 a. C.; no he podido aislar si el monte influye (el texto no apaga el monte). → @Roi: ¿es la sensación buscada? Si no, la 114 podría llevar dos trozos o el jugador quemar lo compartido en el año del vecino con su permiso.

### QM23 · No probado: la 721 (`encargo <persona> quemar|rozar`) con un campo cerrado
En 3 años y 4 semillas ninguna casa llega a tener su campo en etapa 2; solo he visto el rechazo correcto («La casa de Albura no tiene campo cerrado que abrir»). Tampoco he visto un tejado quemado ni el conflicto A. Haría falta un guion con un campo cerrado (o el gancho `set_field_for_test`) para la demo. → @Antía.

**El ritmo de los cortes:** no molesta; más bien se queda corto (QM3, QM4). El monte no inunda el parte salvo con QM22.
