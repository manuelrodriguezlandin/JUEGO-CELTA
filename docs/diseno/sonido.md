# Diseño de sonido · Castrolandín, hacia el 300 a. C.

- **Autora:** Uxía (sonido). Primera versión: 2026-12-16.
- **Estado:** propuesta. La prioridad es la que fijó el director en [0023 §2](../decisiones/0023-instrucciones-del-director-16-12.md): **los sonidos ambientales, lo más completos y realistas posible**. La música en dos capas es provisional y va al final (§8).
- **Se apoya en:** 0020 §4–§5 (música «arqueológica» y castellano como licencia creativa), `docs/historia/guia-de-habla.md` §8, la agenda de Roi (`un-ano-en-castrolandin.md` §3.5), `castros/castrolandin.md`, `ganado-rebanos-y-manejo.md`, `caza-pesca-recoleccion-y-fauna.md`, `oficios-y-artesania.md`, `tiempo-anual-y-cosechas.md` y `paleoambiente.md`.
- **Muestra para escuchar:** [`docs/audio/castrolandin-otono-llovizna.ogg`](../audio/castrolandin-otono-llovizna.ogg) (80 s) y su [README](../audio/README.md).
- **Fuentes de audio con su licencia:** [`docs/audio/fuentes.md`](../audio/fuentes.md).

Marcas: igual que la biblia. **[CONSENSO]**, **[DEBATIDO]**, **[RECONSTRUCCIÓN]**, **[SIN VERIFICAR]**. Lo que necesita el visto bueno de Iria lleva **(→ Iria)**. Las distancias de audición y los niveles son **criterio de ingeniería de sonido**, no datos históricos.

---

## 1. Principio

Un mundo «vivo y persistente» se oye antes de verse. En Castrolandín lo que manda es:
1. **El tiempo atmosférico:** lluvia casi siempre presente en la mitad fría del año, viento atlántico, el río Gallo.
2. **El trabajo:** cada actividad de la agenda que hace ruido suena **donde está la persona que la hace y mientras la hace**. Nada de pistas de «pueblo genérico»: si nadie muele, no suena el molino.
3. **Los animales:** el ganado del castro (vaca, oveja, cabra, cerdo, algún caballo y el perro) y la fauna salvaje de la biblia, cada uno en su estación.
4. **Las voces:** muchas, casi siempre lejanas y sin palabras.
5. **La música,** rara: dentro del mundo solo en fiestas y señales.

Lo que **no** suena nunca, aunque sea «típico» de los juegos medievales: gallinas y gallos, gatos domésticos, campanas, cencerros, ruedas de molino de agua, sierras de metal, herraduras, gaitas dentro del mundo (0020 §4; 0023 §2 a), perros que ladran sin parar, y aves de otros continentes (los bancos de sonido están llenos de ellas).

---

## 2. Capas

| Capa | Qué es | Cómo se decide | Voces del presupuesto (§7) |
|---|---|---|---|
| **A. Ambiente de fondo** | Lecho continuo: tiempo (lluvia, viento, niebla), lugar (robledal, monte, río, croa) y hora (coro del alba, noche) | Estado del tiempo del núcleo + lugar del oyente + hora. Fundidos lentos (5–20 s) | 6 |
| **B. Sucesos del tiempo** | Truenos, rachas, goteo de los aleros, granizo, una rama que cae | Generador del tiempo (`tiempo-anual-y-cosechas.md`) y azar | 4 |
| **C. Actividad** | Ruidos ligados a la agenda: moler, golpear piedra, hacha, azada, trilla, telar, fuego, acarreo | `actividad × lugar` de cada persona cercana (§5) | 16 |
| **D. Voces** | Cercanas (castellano, de momento en texto), lejanas sin palabras, niños, llamadas, risas, discusiones, canto de trabajo | Personas cercanas, su actividad, su ánimo y sus relaciones (§6) | 8 |
| **E. Animales** | Ganado y perro (donde está el rebaño) y fauna salvaje por estación y hora | Rebaños de cada casa + tabla de fauna (§4) | 8 |
| **F. Música** | Dentro del mundo (arqueológica) y banda sonora (dos capas, provisional) | Fiestas, banquetes, señales; menús y momentos clave (§8) | 4 |
| **G. Interfaz y primera persona** | Pasos, respiración y ropa de la persona que lleva el jugador; avisos de interfaz | Control del jugador | 2 |

---

## 3. Catálogo de ambientes

### 3.1 Los estados del tiempo

El núcleo ya genera el tipo de año y sus sucesos (`tiempo-anual-y-cosechas.md`). Para el sonido hace falta además el **tiempo de cada día** (ver petición a Roi y Antía, §10). Propuesta de estados sonoros:

| Estado | Cómo suena | Detalles que lo hacen creíble | Cuándo |
|---|---|---|---|
| **Despejado** | Silencio de fondo bajo; se oye lejos (el río, el hacha a 1 km) | Por la mañana, aves; en verano, insectos al mediodía | Todo el año, más en verano |
| **Llovizna atlántica** (*orballo*) | Siseo muy fino y continuo; más goteo de hojas y aleros que lluvia | La lluvia apenas tapa nada; el goteo de los aleros de paja es irregular y grave | Otoño–primavera, días seguidos |
| **Lluvia** | Lecho de lluvia media; charcos | Tapa los sonidos lejanos (sube el ruido de fondo, §7.2) | Otoño–invierno |
| **Chubasco** | Llega en 5–15 s: racha de viento, gotas gruesas, luego lluvia fuerte 2–10 min y se va | Las aves callan antes; la gente corre (pasos en barro), llamadas para recoger | Todo el año; tormenta en verano |
| **Temporal** | Viento fuerte y racheado en los árboles y la paja, lluvia en ráfagas, crujidos de madera | El viento entra por la puerta; el fuego del hogar ruge con cada racha | Invierno |
| **Tormenta con granizo** | Truenos, granizo en paja y hojas (sordo) y en piedra (seco) | Suceso T del generador: 0,03 por castro y año, mayo–julio | Verano |
| **Niebla** | Silencio húmedo, sin viento; los sonidos se oyen raros: cercanos pero sin agudos | Goteo de la niebla en las ramas; voces que no se ven | Otoño e invierno, mañanas en el valle |
| **Helada** | Silencio seco y claro; cada sonido se oye lejos y nítido | Pasos que crujen en la hierba helada, el aliento, el hielo en el agua del cubo que se rompe | 15 días al año (8–30), noches de invierno; helada tardía en abril–mayo |
| **Calor** | Mediodía casi mudo: insectos, aves calladas, viento seco en el monte | El ganado busca sombra y calla; voces lentas | Julio–agosto, en la siega |

**Clima de fondo:** valle a 245 m, con heladas pocas (unos 15 días) y mucha lluvia (`tiempo-anual-y-cosechas.md` §1.2). En el mapa grande, la costa tendrá viento y mar y las sierras más helada.

### 3.2 La hora del día

| Hora | Qué cambia |
|---|---|
| **Alba** | Coro de aves (de febrero a junio fuerte; en otoño, solo el petirrojo y el mirlo con su reclamo). Primeros fuegos: leña que se parte, el hogar que se aviva. El ganado reclama |
| **Mañana** (franja de la agenda) | Trabajo: piedra, molino, hacha, voces de trabajo. Niños |
| **Mediodía** | Menos trabajo en verano; comida en casa (voces cercanas, cuencos de barro, el fuego) |
| **Tarde** (franja) | Trabajo; regreso del ganado al atardecer (balidos, el perro, llamadas) |
| **Anochecer y velada** | Croa en calma: fuego de cada casa, molino y telar dentro, voces bajas, risas, algún canto sin palabras. Cárabo |
| **Noche** | Casi silencio: río, viento, cárabo, el ganado que se mueve en la cuadra, un perro, el lobo en invierno |

### 3.3 Lugares (los 6 de la agenda)

Cada lugar tiene un lecho propio que se mezcla con el tiempo y la hora. Las capas C, D y E se añaden encima según quién esté allí.

| Lugar | Lecho base | Lo propio del lugar | Cómo cambia con la lluvia |
|---|---|---|---|
| `croa` (recinto oval de 100 × 60 m) | Aire abierto, el valle por debajo | Era, acarreo de piedra, cercados, la entrada; se oyen todas las casas a la vez, amortiguadas | Lluvia en tierra pisada y barro, goteo de todos los aleros |
| `casa` (cabaña de postes, entramado y barro, tejado cónico vegetal; `castrolandin.md` §3.3) | Interior pequeño y apagado: paredes y paja se comen los agudos | El hogar (crepitar, brasas, ollas), molino de vaivén, telar de pesas, bebé, animales si hay cuadra al lado | Lluvia en la paja: sorda y envolvente, casi un ruido rosa grave; goteras si el tejado está mal (estado de la casa) |
| `campos` (ladera y valle) | Viento en el cereal o en el rastrojo según el mes | Azada, arado con bueyes, voces al buey, espantar pájaros, siega | Lluvia en surcos y hojas anchas |
| `pasto_monte` (brezal, xestas, toxos) | Viento seco en arbustos bajos, más abierto | Ganado, perro, silbidos y gritos del pastor; vainas de xesta que crujen en verano (hay carbón de xestas y toxos en Castrolandín: confirmado por Iria, §12) | Lluvia en matorral, más fina |
| `bosque` (robledal en manchas, ribera) | Hojas de roble: verdes en verano, secas y crujientes en otoño e invierno | Aves del bosque, hacha, leña que cae, vareo de la bellota, jabalí | Lluvia en el dosel (alta y lejana) + goteo grueso del suelo |
| `rio_fuente` (río Gallo y arroyos) | Agua corriendo: pequeña cascada o tabla según el tramo | Llenar recipientes de barro, chapoteo, pesca; ranas en primavera | El río crece y suena más grave días después de las lluvias |
| `cantera o roquedo` (no es lugar de la agenda; va con `construir`) | Aire abierto y eco en la piedra | Golpes de piedra, cuñas, piedras que ruedan; eco corto del afloramiento | La piedra mojada suena más sorda |

### 3.4 El año en sonido (resumen por estación)

| Estación | Fondo | Trabajo que suena (agenda) | Animales |
|---|---|---|---|
| **Invierno** (dic–feb) | Lluvia y temporales; noches largas; helada algún día | Cantería y obra común (temporada baja), leña y hacha (corta en enero–febrero), molino y telar en las veladas, ganado al abrigo | Lobo de noche, cárabo, cuervo y corneja, ganado en la cuadra; pájaro carpintero tamborilea desde enero |
| **Primavera** (mar–may) | Chubascos y claros; coro del alba fuerte | Arado y abonado (feb), siembra (mar), reparación de casas (mar), escarda (may) | Partos: corderos y cabritos que balan (cría estacional), cuco desde abril, ranas en el río (especies en §4.2) |
| **Verano** (jun–ago) | Calor al mediodía; tormenta rara | Siega con hoz, acarreo de haces, trilla con varas en la era (golpes rítmicos), fiesta de fin de siega | Insectos, golondrinas (de marzo–abril a septiembre, §12), ganado en pastos altos (más lejos), chotacabras de noche en brezales y claros (§12) |
| **Otoño** (sep–nov) | Llovizna, niebla en el valle, hojas secas | Siembra de invierno, vareo y recogida de bellota, procesado de bellota en casa, matanza (nov) y su fiesta | Berrea del ciervo (sep–oct) de noche y al alba, jabalí en el robledal, ánades de paso (las grullas, fuera: hoy apenas cruzan el occidente gallego; revisión de Iria, §12), petirrojo cantando |

---

## 4. Animales

### 4.1 Ganado y perro (`data/ganado.json`, `ganado-rebanos-y-manejo.md`)

| Animal | Qué suena | Cuándo y dónde | Base |
|---|---|---|---|
| Vaca y buey (pequeños: 108,5 cm a la cruz) | Mugidos, resoplidos, rumia en la cuadra, pisadas en barro; el buey al arar con las voces del gañán | Cuadra en invierno, pastos; arado en febrero y otoño | Especie: [CONSENSO]. **Ojo:** las vacas eran mucho más pequeñas que las actuales: mugido algo más agudo y menos potente. Se procesan las grabaciones (tono +1–2 semitonos, menos graves) [RECONSTRUCCIÓN] |
| Oveja | Balidos; lana que roza el matorral; el rebaño en movimiento | Todo el año; corderos en primavera | [CONSENSO] |
| Cabra | Balido más áspero; pezuñas en la piedra | Todo el año | [CONSENSO] |
| Cerdo | Gruñidos al hozar, chillidos en la matanza (fuera de plano, sin recrearse) | Robledal en otoño (bellota), matanza en noviembre | [CONSENSO] (escaso) |
| Caballo | Relincho, resoplido, cascos sin herrar | Raro: 0–1 por castro | [CONSENSO] (escaso); número [RECONSTRUCCIÓN] |
| Perro | Ladridos de aviso (lobo, extraños), gemidos, carreras con el rebaño | 1–2 por rebaño | Presencia [CONSENSO]; número [RECONSTRUCCIÓN] |

Sin **gallinas** (solo en fase romanizada), sin **gatos domésticos**, sin **cencerros ni esquilas** (no hay prueba de campanillas en el Noroeste; guía de habla §8.3 descarta los crótalos de Dowris).

### 4.2 Fauna salvaje (tabla de `caza-pesca-recoleccion-y-fauna.md`)

| Animal | Qué suena | Estación y hora | Certeza para el sonido |
|---|---|---|---|
| Ciervo | Berrea (bramido del macho en celo); ladrido de alarma | Sep–oct (el celo va «de agosto a principios del invierno» en la biblia), alba y noche | Especie [CONSENSO] en el Noroeste |
| Corzo | Ladrido corto de alarma | Todo el año; celo en julio–agosto | [RECONSTRUCCIÓN] |
| Jabalí | Gruñidos, hozar, carrera entre matas; daños en los campos de noche | Otoño (bellota), noche | [CONSENSO] en el Noroeste |
| Lobo | Aullidos lejanos, en coro; nunca cerca salvo suceso | Noche, más en invierno; coros de cachorros a final del verano | [RECONSTRUCCIÓN] (especie presente hoy) |
| Zorro | Ladrido agudo y chillido nocturno | Invierno (celo), noche | [RECONSTRUCCIÓN] |
| Oso | Solo como suceso raro | — | [RECONSTRUCCIÓN], raro en el valle |
| Nutria, tejón, gato montés, marta | Muy poco: chapoteo de la nutria, el tejón hozando | Noche | [RECONSTRUCCIÓN] |
| **Aves** | Ver §4.3 | — | [RECONSTRUCCIÓN]: especies autóctonas actuales; no hay restos de aves publicados en los castros (Iria §12) |
| Ranas y sapos | Coro en charcas y el río: ranita de San Antonio (*Hyla molleri*, el coro más fuerte de las noches de primavera), rana común (*Pelophylax perezi*), rana patilarga (*Rana iberica*) en arroyos, nota aflautada del sapo partero (*Alytes obstetricans*), sapo común | Primavera, noche | [RECONSTRUCCIÓN] (fauna autóctona actual; Iria §12). Antes de elegir grabaciones, cotejar la lista con un atlas de anfibios [SIN VERIFICAR] |
| Insectos | Grillo de campo (primavera–verano), abejas en flores y brezo, moscas en la cuadra | Primavera–verano, mediodía y tarde | [RECONSTRUCCIÓN]; **sin cigarras** (el canto de cigarra es mediterráneo y delata otro paisaje) |

### 4.3 Aves (revisado por Iria, §12)

No hay restos de aves publicados en los castros. Se usan **especies autóctonas del robledal atlántico y del monte actuales**, como [RECONSTRUCCIÓN], y nada introducido:

- **Bosque:** petirrojo, mirlo, zorzal común, pinzón, carbonero y herrerillo, chochín, arrendajo, pito real y pico picapinos (tamborileo de enero a abril), paloma torcaz, cárabo de noche, cuco en primavera.
- **Monte y campos:** alondra o totovía, tarabilla, curruca rabilarga en el brezal, perdiz roja (caza menor por decisión del director), cernícalo, busardo ratonero.
- **Cerca de las casas:** corneja y cuervo grande, golondrina (en las vigas, bajo la cubierta o el alero; de marzo–abril a septiembre) y gorrión común (ligado a la agricultura desde el Neolítico según la genética; un poblado con grano es su sitio), las dos como [RECONSTRUCCIÓN] (§12).
- **Noche:** cárabo todo el año (más en otoño e invierno); **chotacabras** en verano, en brezales y claros (§12).
- **Río:** martín pescador, lavandera, ánades de paso. **Grullas, no**: hoy apenas cruzan el occidente gallego (§12).
- **Grabaciones de fondo con varias aves:** solo si se puede saber qué especies suenan (por la ficha del autor o porque se grabó en Galicia o el norte de España). Si no, el fondo de aves se monta con grabaciones de **una sola especie** identificada (así se hizo en la muestra de otoño tras retirar la de Escocia).
- **Fuera:** faisán, tórtola turca (llegó en el s. XX), cotorras y gallinas. Ninguna grabación con ellas de fondo se acepta (§9).

---

## 5. Sonidos de trabajo (capa C), ligados a la agenda

El ruido sale de **actividad × lugar** (agenda §3.5). Cada fila es un «evento sonoro» que Unreal lanza en la posición de la persona, con un ritmo que depende de su habilidad, su cansancio y su herramienta (el que trabaja bien suena regular; el cansado, más lento e irregular).

| Código (n.º) | Lugar | Qué suena | Ritmo y variantes | Herramienta o material: base |
|---|---|---|---|---|
| `descansar` (0) | casa | Nada propio; el fuego, voces bajas, ronquidos de noche | — | — |
| `labrar` (1) | campos | Arado: madera que roza la tierra, el yugo que cruje, pisadas de los bueyes, la voz al buey. Cavar: azada que entra en tierra húmeda, piedras que suenan contra el hierro | Golpe de azada cada 1,5–2,5 s, pausas para enderezarse | Arado de madera y yugo [RECONSTRUCCIÓN] (`oficios-y-artesania.md`: arados y yugos); azada de hierro, escasa y valiosa [RECONSTRUCCIÓN]; si la reja llevaba punta de hierro está **abierto**, así que el arado suena sobre todo a **madera en la tierra** (Iria §12) |
| `sembrar_escardar` (2) | campos | Voleo (siseo de semillas), escarda con sacho, gritos y palmadas de los niños espantando pájaros | Irregular | Agenda: «No» hace ruido; propongo un ruido suave por los niños **(→ Roi)** |
| `segar_trillar` (3) | campos, era en la croa | Siega con hoz: corte seco de la paja, haces que se atan. Trilla: **golpes rítmicos de varas** en la era, a varias manos (canon), aventado con el viento | Trilla: 1 golpe/s por persona, desfasados; es el sonido del verano | Varas sueltas a pocas manos, sin mayal: Plinio XVIII 72 (Bostock; párrafo sin cotejar; no habla de Gallaecia) [RECONSTRUCCIÓN para el castro]; hoz de hierro: hay una de Torroso, s. VII a. C. (De la Peña 1992), y para el 300 a. C. es [RECONSTRUCCIÓN] coherente (Iria §12 y «Respuestas a Uxía») |
| `pastorear` (4) | pasto_monte; casa en invierno | Lo suenan los animales: balidos, perro, silbidos y gritos del pastor (a menudo un niño), ordeño (chorro en el cuenco) | — | Varrón II 10, 1 (analogía) |
| `moler` (5) | casa | **Molino de vaivén:** piedra que se arrastra sobre piedra, ida y vuelta, rítmico (0,6–0,9 golpes/s), con el grano que cruje; descascarillado en mortero | El sonido diario de cada casa; se oye desde la puerta | Vaivén [CONSENSO]; el rotatorio, raro hacia el 300 a. C. [DEBATIDO] (`oficios-y-artesania.md` §10). Las grabaciones de molino rotatorio (giratorio, continuo) **no sirven** para el año 1 |
| `hilar_tejer` (6) | casa, pasto | Telar de pesas: las pesas de barro que chocan entre sí, el golpe de la espada de tejer, la urdimbre; hilar: el huso que gira (casi mudo) | Telar: golpe cada 3–6 s y entrechocar de pesas | Telar vertical de pesas [RECONSTRUCCIÓN] (pesas de telar en Castrolandín, `castrolandin.md` §7) |
| `acarrear` (7) | bosque (leña), rio_fuente (agua) | **Hacha** en el bosque (golpes, astillas, el árbol que cruje y cae), haces de leña que se arrastran o se echan al suelo; agua: llenar vasijas en el río, pasos con carga | Hacha: 1 golpe cada 1,2–2 s, con pausas | Hachas de hierro en el Hierro II (`oficios-y-artesania.md`, carpintería) [RECONSTRUCCIÓN]; hacia el 300 a. C. el hierro ya se ha generalizado (ss. V–IV a. C., Nión-Álvarez 2022) y **no suenan hachas de bronce** (Iria §12) |
| `recolectar` (8) | bosque, pasto_monte | Vareo de la bellota (varas en las ramas, lluvia de bellotas en el suelo), cestos | Ráfagas de golpes | [RECONSTRUCCIÓN] |
| `cazar_pescar` (9) | bosque, rio_fuente | Batida: perros, voces, carreras; lo demás, casi mudo | — | 0009, 0017 |
| `construir` (10) | croa y su borde; cantera | **Piedra:** golpes para cantear (piedra contra piedra o pico), cuñas, piedras que se apilan, **piedras que ruedan o caen** del montón o del muro; **madera:** postes que se clavan con mazo, entramado de varas, barro que se aplasta con las manos; **tierra:** palas o azadas en el foso, cestos que se vacían | Cantería: golpe cada 1–1,5 s con pausas largas; caídas de piedra al azar (más con lluvia y con obreros sin experiencia) | Cantería de hombres en temporada baja (agenda). Útiles: cuñas y palancas, **percutores de piedra** para cantear (el golpe que más suena es piedra contra piedra); picos y cuñas de hierro, posibles [RECONSTRUCCIÓN] (Iria §12) |
| `cuidar` (11) | casa | Cocina (ollas de barro al fuego, cuchara de madera, el borboteo), bebé que llora y se calma, nanas sin palabras | — | — |
| `reunirse` (12) | croa, casa, fuera | Asamblea: murmullo, una voz que se alza, silencio; fiesta: música arqueológica (§8), pisadas, gritos, risas | — | 0018, 0015 §6, 0020 §4 |

**Sonidos de oficios que llegan después** (forja, alfarería, curtido; añadidos al final de la lista): martillo en el yunque y fuelle; amasado y cocción de cerámica a mano (el chasquido de una pieza que se rompe en el horno); raspado de pieles.

**Fuego** (no es actividad, pero suena siempre): hogar de cada casa encendido en la velada y en invierno; más vivo al cocinar; brasas de noche. El humo no suena; la leña verde sí (silba).

---

## 6. Voces (capa D)

Reglas de 0020 §5 y la guía de habla §8.1:
- **Cercanas** (la persona que lleva el jugador y quien habla con ella): castellano; **de momento solo en texto**. Hasta que el director decida voces en la fase de pulido, en el mundo no suena castellano grabado.
- **Lejanas, multitudes y cantos: sin palabras inteligibles de ninguna lengua real** (P3). Técnica: grabaciones de murmullo y de grupos filtradas para quitar las consonantes (paso de banda de unos 150–700 Hz), o grabaciones propias de *walla* con sílabas sin sentido. Nunca latín, gallego, euskera ni gaélico.

| Tipo | Cuándo | Cómo |
|---|---|---|
| Murmullo de trabajo | Varias personas en la misma tarea | Filtrado, bajo |
| **Canto de trabajo** | Trilla, siega, molienda a dos, acarreo en grupo | Voces sin palabras al compás de la tarea, **sin melodías reconocibles** [RECONSTRUCCIÓN]. Vale el hecho, casi universal, de marcar el ritmo con la voz; **no valen las melodías** de los cantos de trabajo gallegos de los ss. XIX–XX. El grito agudo (*ululantem*, Silio III 346) es de la danza, no del trabajo (Iria §12) |
| Llamadas | Llamar a alguien de lejos, al ganado, avisar del chubasco | Gritos con vocales abiertas, sin palabras |
| Niños | Juegos en la croa, espantar pájaros, pastoreo | Risas, carreras, gritos; filtrados si están lejos |
| Risas | Velada, fiestas, trabajo en grupo con buen ánimo | Ligadas al ánimo |
| Discusiones | Conflictos (`personas.md`): tono que sube, golpes en la madera | Sin palabras de lejos; en texto de cerca |
| Llanto | Bebés; duelo por una muerte | Respetuoso, breve, sin recrearse (`CLAUDE.md`, contenido). Duelo: llanto contenido y voces bajas en la casa; sin plañideras ni lamentos cantados (Iria §12) |
| Nanas | Velada, `cuidar` | Tarareo sin palabras |

---

## 7. Propagación, presupuesto y mezcla

### 7.1 Distancia y viento

- **Atenuación:** −6 dB al doblar la distancia, más **pérdida de agudos con la distancia** (aire) y más reverberación. A más de 300 m solo quedan graves y medios.
- **Viento:** a favor del viento los sonidos llegan más lejos (hasta +6 dB a cientos de metros); en contra, menos. El viento propio tapa (sube el ruido de fondo).
- **Lluvia y niebla:** la lluvia sube el ruido de fondo y **enmascara** lo lejano: con lluvia fuerte, lo que esté a más de 150–200 m deja de oírse. La niebla no tapa, pero quita agudos y hace los sonidos raros.
- **Obstáculos:** el parapeto y las paredes de las cabañas quitan agudos (−6 a −12 dB por encima de 1 kHz). Dentro de casa, lo de fuera suena sordo.
- **Alcances orientativos** (criterio de sonido, en calma): cuerno de señal, más de 1 km (etnografía en Jiménez Pasalodos et al., p. 21; guía §8.2); perro, 1 km; hacha, 0,5–1 km; golpes de piedra, 300–500 m; grito, 300 m; voz normal, 30 m; molino, 20 m; telar, 10 m.

### 7.2 Presupuesto (acordado con Antía: unas 48 voces simultáneas)

| Capa | Voces máx. | Notas |
|---|---|---|
| A. Fondo | 6 | Dos lechos estéreo en fundido (tiempo + lugar) y dos de transición; en *streaming* desde disco |
| B. Sucesos del tiempo | 4 | |
| C. Actividad | 16 | Las 16 fuentes más cercanas o más fuertes; las demás se agrupan en un lecho «croa trabajando» según cuántas personas hacen cada cosa |
| D. Voces | 8 | |
| E. Animales | 8 | |
| F. Música | 4 | |
| G. Interfaz y primera persona | 2 | |
| **Total** | **48** | |

- **Memoria (propuesta para que Antía la fije):** sonidos cortos en memoria, comprimidos (unos 40–60 MB para la demo); lechos largos en *streaming*.
- **Variedad:** cada sonido de actividad, con **al menos 5 variantes** y pequeños cambios de tono y nivel al azar; ningún lecho que se repita en menos de 2–3 minutos.
- **Prioridad cuando falten voces:** sucesos de la simulación (§7.4) > voz del jugador > actividad cercana > animales > fondo detallado.

### 7.3 Mezcla

- Nivel de referencia del juego: unos **−18 LUFS** integrados en escenas de ambiente; picos reales por debajo de −1 dBTP.
- El fondo nunca tapa la actividad cercana: atenuación automática (*ducking*) suave del lecho cuando hay sucesos importantes.
- La lluvia manda: con chubasco, todo lo lejano baja y la gente se refugia (agenda §3.6, mal tiempo); que suene esa huida es parte del realismo.
- Contraste día y noche, y verano e invierno: el silencio también se diseña.

### 7.4 Sucesos de la simulación que deberían sonar (para Antía y Roi)

Del registro de sucesos (`event_kinds.hpp`) y de la agenda:
- **Nacimiento** (llanto del recién nacido en la casa) y **muerte**: el trabajo de la casa se para; llanto contenido, voces bajas, el fuego y las visitas de los parientes. **Nada de plañideras ni lamentos cantados** (sin base aquí). El rito, fuera del castro, sin mostrar el cuerpo [RECONSTRUCCIÓN] (Iria §12).
- **Boda o visita** (voces de llegada desde la entrada).
- **Mudanza** (`kMove`), **llegada o salida de alguien de fuera** (perros que avisan).
- **Partos del ganado** (balidos de cría en primavera), **ataque del lobo** (perros, balidos de pánico, gritos de noche).
- **Fin de la siega, matanza, solsticios** (fiestas: §8).
- **Obra terminada** (última piedra; voces de alivio), **derrumbe o piedra que cae** (si un día hay accidentes de obra).
- **Chubasco, temporal, helada, granizo** (del generador del tiempo).
- **Hambre:** menos voces, menos risas, más silencio en la croa. El ánimo del castro debería oírse.

---

## 8. Música (secundaria, provisional: 0023 §2)

- **Dentro del mundo:** solo lo arqueológico de 0020 §4 y la guía §8.2: caramillo de caña o hueso (de lengüeta o de bisel), cuerno de buey (también como **señal** para el ganado y entre castros), golpes en escudos, pisadas, voces y gritos sin palabras; palmas, pocas y como reconstrucción. En fiestas y banquetes, y poco más.
- **Banda sonora** (menús, mapa, transiciones, momentos clave): mezcla de esos sonidos con folk gallego acústico, gaita incluida, como **licencia creativa** explicada en el códice. Se compone en la fase de pulido; no se usan grabaciones de discos.
- Mientras el director no confirme, no se produce música.

---

## 9. Origen del audio y licencias

- Solo **grabaciones propias, síntesis propia, CC0 o CC BY** (con autor y licencia en `docs/licencias.md`). **No** valen NC, ND ni Sampling+.
- En Freesound se lee la licencia en la página de cada sonido; en xeno-canto, la mayoría de las grabaciones son NC (comprobado: 30 de 30 de cárabo en España, NC), así que **las aves saldrán sobre todo de Freesound CC0** o de grabaciones propias.
- **Higiene de época:** se rechaza cualquier grabación con campanas, motores, aviones, gallos, perros urbanos, gaviotas en un lugar de interior, cigarras o aves de otro continente de fondo. Las vacas y ovejas actuales son más grandes: se procesan.
- Las vistas previas de Freesound (128 kb/s) valen para prototipos; para el juego hacen falta los originales sin comprimir, que exigen una cuenta (`docs/tareas-pc.md` §6).

## 10. Peticiones a otros departamentos

- **Roi y Antía:** el núcleo debería dar a Unreal, por día, el **estado del tiempo** (los de §3.1) y, por persona, la **intensidad** de su actividad (para el ritmo de los golpes). Y la **hora** dentro de la franja, para el coro del alba y la noche.
- **Roi:** `sembrar_escardar` está como «sin ruido», pero espantar pájaros (niños) sí suena. ¿Se añade un ruido suave?
- **Iria:** lo marcado con **→ Iria** (aves, ranas, golondrina y gorrión, útiles de hierro o bronce para azada, hoz, hacha y cantería; cantos de trabajo como analogía; el duelo).
- **Xoán:** la primera persona necesita superficies (barro, piedra, paja, hierba, hoja seca) en los materiales para los pasos.

## 11. Primera persona (0023 §4, primer esbozo)

- El oyente va en la cabeza de la persona: sus pasos según el suelo y el tiempo, su respiración (más fuerte con cansancio o frío), el roce de su ropa de lana y su propio trabajo en primer plano.
- Lo que la persona no ve se oye: guía hacia el ganado que se escapa o el perro que avisa.
- Al entrar en una casa, el mundo de fuera se apaga en 1–2 s (la muestra lo hace en el segundo 66).

## 12. Respuestas de Iria (16-12)

Lo que puedo responder con fuente o con una analogía declarada; lo demás queda **abierto**.

- **Aves (§4.3).** Vale la propuesta: especies **autóctonas actuales** del robledal atlántico y del monte, como [RECONSTRUCCIÓN], porque no hay restos de aves publicados en los castros que conocemos (`paleoambiente.md`, fauna; `caza-pesca-recoleccion-y-fauna.md`). Dos ajustes:
  - **grullas, fuera** del valle del Umia: la grulla inverna sobre todo en el interior peninsular y su paso por el occidente gallego es raro hoy [SIN VERIFICAR] para el pasado. Ánades, sí;
  - **chotacabras, sí**: es ave estival de brezales y claros, autóctona [RECONSTRUCCIÓN].
- **Golondrina:** sí, como [RECONSTRUCCIÓN]. Hoy anida casi siempre en construcciones humanas; en una cabaña de postes y paja lo haría en las vigas, bajo la cubierta o el alero. No hay prueba arqueológica, pero tampoco nada en contra. De marzo–abril a septiembre.
- **Gorrión común:** sí, como [RECONSTRUCCIÓN]. Los estudios genéticos lo ligan a la expansión de la agricultura: la separación de su pariente no comensal hacia hace 11 000 años y la expansión por Europa con la agricultura neolítica (Sætre et al. 2012; Ravinet et al. 2018, *Proceedings of the Royal Society B*, PubMed Central PMC6111181; los dos, vistos solo en un resumen de búsqueda [SIN VERIFICAR] en el detalle). Un poblado con grano en el 300 a. C. es su sitio. No hay restos del Noroeste que lo confirmen.
- **Ranas y sapos:** la fauna autóctona actual de las tierras bajas atlánticas, como [RECONSTRUCCIÓN]: rana patilarga (*Rana iberica*) en arroyos, rana común (*Pelophylax perezi*), ranita de San Antonio (*Hyla molleri*, el coro más fuerte de las noches de primavera), sapo partero (*Alytes obstetricans*, su nota aflautada) y sapo común. La lista es de conocimiento general [SIN VERIFICAR]: hay que cotejarla con un atlas de anfibios antes de elegir grabaciones.
- **Xestas:** confirmadas. Hay carbón de xestas y toxos en Castrolandín (`castros/castrolandin.md` §1.4), así que el chasquido de las vainas en verano vale.
- **Útiles de hierro o de bronce.** El hierro se generaliza en el Noroeste en los ss. V–IV a. C. [CONSENSO] (Nión-Álvarez 2022: 493 y 496), y Castrovite, vecino de Castrolandín, ya lo tenía en fases antiguas. Hacia el 300 a. C.:
  - **hacha, hoz y azada de hierro**, escasas y valiosas [RECONSTRUCCIÓN] (`oficios-y-artesania.md` §1.1). Hoz: hay una de hierro de enmangue tubular en Torroso (Mos), de finales del s. VII a. C. (De la Peña Santos 1992, p. 381); del Hierro II no he comprobado ninguna. Azadas concretas: **abierto** (detalle en `economia-dieta-y-calendario.md`, «Respuestas a Uxía»);
  - **hachas de bronce en uso, no**: las de bronce son del Bronce Final; hacia el 300 a. C. el bronce es para fíbulas, adornos y recipientes, y una hacha vieja sería metal para refundir [RECONSTRUCCIÓN];
  - **arado:** de madera [RECONSTRUCCIÓN]; si la reja llevaba punta de hierro, **abierto**. Que suene sobre todo madera en la tierra;
  - **cantería:** cuñas y palancas, y percutores de piedra para cantear; picos y cuñas de hierro, posibles [RECONSTRUCCIÓN]. No hay estudios de canteras de la Edad del Hierro gallega (`oficios-y-artesania.md`, construcción).
- **Cantos de trabajo:** como analogía, vale **el hecho** de cantar o marcar el ritmo con la voz al trabajar en grupo, que es casi universal; **no valen las melodías** de los cantos de trabajo gallegos recogidos en los siglos XIX y XX, que son de su tiempo. Voces sin palabras, al compás de la tarea, sin melodías reconocibles: [RECONSTRUCCIÓN]. El grito agudo y prolongado (Silio Itálico, III 346: *ululantem*) es de la danza, no del trabajo.
- **El duelo:** no se conoce el rito funerario castreño; no hay tumbas en los castros (`guerra-creencias-y-comercio.md` §3.4). Lo que propongo, como [RECONSTRUCCIÓN]: en la casa, el trabajo se para; llanto contenido, voces bajas y el fuego; las visitas de los parientes. **Nada de plañideras ni de lamentos cantados**, que son tradiciones mediterráneas o muy posteriores y no tienen base aquí. El rito fuera del castro, con respeto y sin mostrar el cuerpo (`CLAUDE.md`, contenido).
- **Puerta con quicio (muestra de invierno, 16-12).** **Abierto:** no he leído ninguna publicación sobre umbrales con agujero de quicio en casas castreñas. Una búsqueda solo dio la puerta norte de Santa Trega, cuyo umbral conserva las huellas de las jambas, sin hablar del giro. Se queda en [RECONSTRUCCIÓN]. En el año 1 las casas son de postes y barro, así que el giro sería **madera sobre madera o sobre tierra o piedra suelta**, nunca bisagra de hierro. Tampoco se descarta una puerta de zarzo o un cuero colgado. Sonido: roce y golpe sordo de madera, sin chirrido metálico.
- **Gatos domésticos, fuera:** de acuerdo; no conozco restos de gato doméstico en castros prerromanos del Noroeste [SIN VERIFICAR].

