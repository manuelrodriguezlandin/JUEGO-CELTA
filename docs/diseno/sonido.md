# Diseño de sonido · Castrolandín, hacia el 300 a. C.

- **Autora:** Uxía (sonido). Primera versión: 2026-12-16.
- **Estado:** propuesta. La prioridad es la que fijó el director en [0023 §2](../decisiones/0023-instrucciones-del-director-16-12.md): **los sonidos ambientales, lo más completos y realistas posible**. La música va al final (§8): desde [0032 §2](../decisiones/0032-respuestas-informe-16-12.md) la gaita y el folk gallego suenan también dentro del mundo, como licencia creativa (§8.2).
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
5. **La música,** rara: dentro del mundo, en fiestas, banquetes, al acabar los trabajos en común y alguna velada, y el cuerno como señal (§8.2).

Lo que **no** suena nunca, aunque sea «típico» de los juegos medievales: gallinas y gallos, gatos domésticos, campanas, cencerros, ruedas de molino de agua, sierras de metal, herraduras, la gaita fuera de los momentos de música de §8.2 (es licencia creativa, 0032 §2, no ambiente de fondo), perros que ladran sin parar, y aves de otros continentes (los bancos de sonido están llenos de ellas).

---

## 2. Capas

| Capa | Qué es | Cómo se decide | Voces del presupuesto (§7) |
|---|---|---|---|
| **A. Ambiente de fondo** | Lecho continuo: tiempo (lluvia, viento, niebla), lugar (robledal, monte, río, croa) y hora (coro del alba, noche) | Estado del tiempo del núcleo + lugar del oyente + hora. Fundidos lentos (5–20 s) | 6 |
| **B. Sucesos del tiempo** | Truenos, rachas, goteo de los aleros, granizo, una rama que cae | Generador del tiempo (`tiempo-anual-y-cosechas.md`) y azar | 4 |
| **C. Actividad** | Ruidos ligados a la agenda: moler, golpear piedra, hacha, azada, trilla, telar, fuego, acarreo | `actividad × lugar` de cada persona cercana (§5) | 16 |
| **D. Voces** | Cercanas (castellano, de momento en texto), lejanas sin palabras, niños, llamadas, risas, discusiones, canto de trabajo | Personas cercanas, su actividad, su ánimo y sus relaciones (§6) | 8 |
| **E. Animales** | Ganado y perro (donde está el rebaño) y fauna salvaje por estación y hora | Rebaños de cada casa + tabla de fauna (§4) | 8 |
| **F. Música** | Dentro del mundo (arqueológica y, por licencia, gaita y folk) y banda sonora | Fiestas, banquetes, fin de los trabajos en común, velada, señales; menús y momentos clave (§8) | 4 |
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

## 8. Música

Dos capas que **nunca suenan a la vez** (provisional P174): cuando se oye música dentro del mundo, la banda sonora se calla (fundido de 3–5 s) y no vuelve hasta 30 s después de que acabe. Dos músicas encima son ruido y rompen la ilusión de estar allí.

- **Banda sonora** (menús, mapa, transiciones, momentos clave): lo arqueológico mezclado con folk gallego acústico, **no solo gaita**: toda la gama de §8.1 b) salvo el acordeón, como **licencia creativa** (0023 §2; matiz del director del 16-12). Se compone en la fase de pulido; no se usan grabaciones de discos.
- **Dentro del mundo:** §8.2. Desde [0032 §2](../decisiones/0032-respuestas-informe-16-12.md), la gaita y el folk también suenan aquí, como **licencia creativa** que explica el códice (§8.3).
- **Sin letra inteligible** (P1; 0020 §4 y §5): ni las canciones de la banda sonora ni las del mundo llevan palabras de ninguna lengua real. Se canta con vocales y sílabas sin sentido, o solo se tararea.
- **Prioridad:** sigue siendo el ambiente (0023 §2). Lo de §8.2 es diseño para que Roi, Antía y Xoán sepan qué viene; no se produce música hasta la fase de pulido, salvo un prototipo corto si Breogán lo pide.

### 8.1 De dónde sale cada sonido: base o licencia

Matiz del director (16-12, por Breogán): «la banda sonora no tiene por qué ser solo gaita, incluye otros instrumentos gallegos». Entra la gama tradicional gallega, en la banda sonora y dentro del mundo, como licencia creativa (0032 §2). La tabla dice, para cada uno, **desde cuándo se documenta** y con qué fuente, para que el códice separe lo que tiene alguna base de lo que es licencia.

**Cómo leer la columna «Desde cuándo».** Las fechas de los instrumentos gallegos están cotejadas por Iria en Carpintero Arias, *Os instrumentos musicais na tradición galega* (CCG, leído el 16-12; tabla en `guia-de-habla.md` §8.4). Siguen [SIN VERIFICAR] solo la gaita de Campañó, las cunchas, el violín y el acordeón. Que no tenga fecha **no** quiere decir que sea antiguo.

**a) Lo que tiene base o paralelo antiguo**

| Sonido | Base | Marca | Uso |
|---|---|---|---|
| Caramillo o «frauta» de caña o de hueso, de lengüeta (cercano al *aulós*) o de bisel | Estrabón III 3, 7: *aulós* en los banquetes. El instrumento concreto es una analogía; no se ha publicado ningún instrumento de un castro (guía de habla §8.2 y §9) | Texto [CONSENSO]; instrumento [RECONSTRUCCIÓN] | Mundo y banda sonora |
| Cuerno de buey | Estrabón III 3, 7: *sálpinx*. Analogías peninsulares y europeas; etnografía del cuerno de señal (Jiménez Pasalodos et al., pp. 11–12, 16–17 y 21; guía §8.2) | Texto [CONSENSO]; cuerno [RECONSTRUCCIÓN] | Señal y arranque de fiesta |
| Golpes en escudos (*caetrae*) y pisadas al compás | Silio Itálico, *Punica* III 347–348 | Texto [CONSENSO]; valor [DEBATIDO] | Danza |
| **Voz sin letra inteligible**: cantos, tarareos, gritos agudos (*ululantem*) | Silio III 346; sin palabras por P1 (0020 §4–§5) | Ídem | Mundo y banda sonora; el grito, solo en la danza (§12) |
| Palmas | Ninguna fuente | [RECONSTRUCCIÓN] (gesto universal) | Poco y de fondo |
| Idiófonos sencillos de madera: palo contra palo, tablillas que se golpean (lo que hoy serían **tarrañolas**), madera hueca | Ninguna fuente del Noroeste. Es lo más sencillo que existe y la madera la había | [RECONSTRUCCIÓN] por analogía universal; la tarrañola gallega aparece en las *Cantigas*, s. XIII, y hoy es sobre todo de niños (Carpintero Arias, CCG; cotejado, guía §8.4). Que sean más antiguas es hipótesis suya [DEBATIDO] | Mundo: fiestas y velada |
| Conchas frotadas o entrechocadas (lo que hoy son las **cunchas**, de vieira) | Ninguna fuente. Hay concheros en los castros de la costa (`arquitectura-y-yacimientos.md`, [CONSENSO]), pero ningún indicio de uso musical. **Castrolandín está en el interior** (Cuntis): conchas, pocas y de intercambio | [RECONSTRUCCIÓN] débil; en Castrolandín, mejor no | Solo en castros de la costa, si algún día los hay; si no, banda sonora |

**b) Lo que entra por licencia (tradición gallega documentada desde la Edad Media o después)**

| Instrumento | Desde cuándo se documenta | Fuente y estado | Dentro del mundo | Banda sonora |
|---|---|---|---|---|
| **Gaita de fol** | Palabra, desde mediados del s. XII; posible gaiteiro en un canecillo de San Miguel de Eiré (Pantón), 2.ª mitad del s. XII; dos gaitas de un solo bordón en Santa Mariña de Esposende (Ribadavia), ss. XII–XIII; *Cantigas*, s. XIII (taller de Alfonso X, no Galicia); el de punteiro y un ronco, el más antiguo documentado en Galicia. Gaita y tambor juntos, probablemente desde el s. XVIII. Madera del punteiro de la gaita de Xan de Campañó datada en 1420–1450 (la gaita, de finales del s. XIX) | DCECH (leído por Iria); Carpintero Arias (CCG), cotejado (guía §8.4); Campañó, solo Wikipedia en español [SIN VERIFICAR] (§8.3) | Sí, por decisión del director (0032 §2): un punteiro y un solo ronco | Sí |
| **Zanfona** | El *organistrum*, su antecedente, aparece en un tratado del s. X atribuido a Odón de Cluny; primera representación datada en España, «probablemente» el Pórtico da Gloria (1188); la de San Juan de Portomarín, «quizá anterior», de fecha desconocida [DEBATIDO] | Le Barbier Ramos (2006), *Liño* 12: 142–143, Dialnet 2106678 (leído por Iria) | Poco: es un instrumento de juglar y de iglesia, de un mundo muy distinto; propongo **solo en la banda sonora** | Sí |
| **Pandeiro** redondo y cuadrado (*adufe*), de piel, sin sonajas | Redondo: San Xuan de Amandi (Asturias), ss. XII–XIII; *tímpanos* en la *Historia Compostelana* y el *Códice Calixtino* (s. XII); antecedente, el *tympanum* grecorromano. Cuadrado: tímpano de San Miguel do Monte (Chantada), **s. XIII**; cantiga de amigo de Martín de Ginzo, s. XIII. Según la mayoría de los autores, el cuadrado llega con los árabes (después del s. VIII) [DEBATIDO] | Carpintero Arias (CCG), cotejado (guía §8.4). Ninguno está documentado en el Noroeste prerromano (guía §8.3) | **Solo el redondo sin sonajas**, en fiestas (menos anacrónico); el cuadrado, no | Los dos |
| **Pandeireta** (redonda, con sonajas de metal) | En los diccionarios gallegos, desde Valladares (1884); primer texto en gallego, 1826 (Mondoñedo); «considerablemente máis moderno» que pandeiras y pandeiros | Carpintero Arias (CCG), cotejado | No: lleva metal | Sí |
| **Tamboril y bombo** | Tambor con flauta: retablo de Meiraos (Courel), 1614; gaita con tambor: pinturas de Rosende (Sober), 1816. Bombo: primera imagen con la gaita en 1883; en diccionarios gallegos, desde 1913–1928 (finales del s. XIX) | Carpintero Arias (CCG), cotejado. El tambor tradicional es de madera, pieles y cuerdas | El tamboril sí, con la gaita; el bombo, no | Sí |
| **Ferreñas** (aro de madera con discos de metal, «unha pandeireta sen pel»; **no** son un hierro golpeado, que es el *ferriño*) | Instrumento ritual de hombres, ss. XVI–XVII: coro de la catedral de Lugo (1624), San Martiño Pinario (1647) y Tui | Carpintero Arias (CCG), cotejado | No: lleva metal | Sí |
| **Charrasco** (mástil con sonajas que se golpea contra el suelo) | Sin fecha antigua: objeto ritual (Ulla); fotografía de Boqueixón, c. 1960; lleva ferreñas de lata o de cinc; fuera del Ulla, en las bandas de gaitas desde los años 70 | Carpintero Arias (CCG), cotejado | No | Sí, con moderación |
| **Requinta** (flauta traveseira) | La palabra, en 1884 (Valladares); flauta de modelo francés, de boj, con una llave; probablemente un desarrollo propio del valle del Ulla a mediados del s. XIX, en el taller de García de Riobó (A Estrada) (hipótesis del autor) | Carpintero Arias (CCG), cotejado | No (en el mundo ya está el caramillo) | Sí |
| **Trompa o birimbao** (arpa de boca, de metal forjado) | «No hay datos» del comienzo; primera descripción, Pintos (1865); Carpintero no la supone castreña | Carpintero Arias (CCG), cotejado | No: es de metal forjado | Sí |
| **Violín** | Tardío: el violín europeo es de la Edad Moderna (s. XVI) | Conocimiento general [SIN VERIFICAR] | No | Sí, poco |
| **Acordeón** | El más moderno: s. XIX | Conocimiento general [SIN VERIFICAR] | **No** | **No, salvo que lo pida el director** |

**Fuera también con la licencia** (provisional P171): acordeón (arriba), guitarra, arpa «celta», *bodhrán*, *tin whistle* y gaita escocesa. El director pidió instrumentos **gallegos**, y la guía de habla (§8.3) ya avisa de que la «música celta» de hoy no tiene relación demostrada con el Hierro. La gaita, además, en su forma **más sencilla** dentro del mundo: un ronco, sin roncón ni ronquillo, porque los bordones de más llegan tarde incluso en la Edad Media.

**Regla dentro del mundo** (provisional P172, corregida por Iria el 16-12): **la gaita entra por decisión del director (0032 §2)**, en su forma más sencilla. El resto, solo si la gente del castro podría hacerlo con piel, madera, caña o hueso: tamboril, **pandeiro redondo** sin sonajas y tarrañolas (el cuadrado, o *adufe*, probablemente llega con los árabes: solo banda sonora). Lo que lleva metal o pide taller (zanfona, violín, requinta, ferreñas, charrasco, pandeireta, birimbao) y el bombo se quedan en la banda sonora. Así la licencia se nota menos donde más pesa la ilusión, que es el mundo.

**Melodías:** **composiciones nuevas** en formas tradicionales (muiñeira en 6/8, pasarrúas, alboradas). No se copian melodías tradicionales reconocibles: son de su tiempo (ss. XVIII–XX), igual que las de los cantos de trabajo (§12). Nada de alalás con letra: si se usan, son vocalizaciones.

**Paleta por momento** (provisional P170; «arq.» es lo del apartado a)

| Momento | Dentro del mundo | Proporción | Banda sonora |
|---|---|---|---|
| **Fiesta** (cinco, con los primeros pastos) | Cuerno para abrir. Piezas arq. (caramillo, escudos, pisadas, palmas, cantos y gritos) y piezas con gaita, tamboril, pandeiro redondo y tarrañolas | Mitad y mitad: lo que tiene base no desaparece | Callada (§8) |
| **Banquete** | Caramillo y voces al principio; más tarde, gaita con pandeiro, o caramillo y tarrañolas si es pequeño | Dos tercios arq. | Callada |
| **Trabajo en común** | Durante: solo la voz al compás (§6). En los descansos y al acabar: una o dos piezas de gaita y pandeiro | Durante, todo arq. | Callada mientras suena la gaita; si no, la de la estación, baja |
| **Velada** | Caramillo, tarareo y nanas sin palabras; tarrañolas de los niños. Gaita, solo fuera y en noches templadas | Casi todo arq.; tarrañolas y gaita por licencia | Callada si hay música; si no, nada: manda el fuego |
| **Banda sonora** (menús, mapa, transiciones, momentos clave) | — | — | Toda la gama de b) menos el acordeón, mezclada con lo arq.: zanfona y voz sin letra para lo solemne (muerte, invierno, Roma), gaita, requinta y percusión para la fiesta y el avance, cuerno y caramillo como firma del juego |

### 8.2 La música dentro del mundo: dónde, cuándo y quién

**Quién toca.** Gente del castro, nunca músicos que «aparecen». Para el sonido basta con que cada castro tenga **una o dos personas que tocan** (gaita o caramillo), y otras que llevan el ritmo. Mientras Roi no decida si tocar es una habilidad (es mecánica: **→ Roi**), el sonido elige a quien toca entre los adultos presentes en `reunirse`, con la semilla de la partida y sin tocar la simulación (solo presentación, como la agenda; provisional P173). Si en el castro no hay quien toque, **no hay gaita**: suenan las pisadas, las palmas y los cantos. Que un castro pequeño suene más pobre que uno grande es realismo.

**Cuándo.**

| Momento | Actividad de la agenda | Qué suena | Cuánto |
|---|---|---|---|
| **Fiestas** (fin de la siega, matanza, solsticios y **primeros pastos**, 0015 §6 y 0032 §3) | `reunirse` en la croa o `fuera` | El cuerno abre. Después, por turnos: piezas arqueológicas (caramillo, pisadas, escudos, cantos y gritos en la danza) y piezas con gaita y percusión gallega (§8.1). Alrededor: voces, risas y el fuego | La tarde y la velada; tramos de 2–4 min con pausas de voces. Proporción en la paleta de §8.1 |
| **Banquetes** (de la asamblea o de una casa, 0018 §8) | `reunirse` | Caramillo y, más avanzado el banquete, la gaita; voces, cuencos | Base en Estrabón III 3, 7 («entre copa y copa»); la gaita, por licencia |
| **Trabajos en común** (siega de un campo, obra de la muralla, acarreo de piedra) | La tarea común | **Mientras se trabaja:** el ritmo lo lleva la voz (§6, canto de trabajo). **En los descansos y al acabar la jornada:** la gaita | Al acabar, una o dos piezas. Durante el trabajo no hay gaita: quien toca también trabaja, y con la hoz en la mano no se toca |
| **Velada junto al fuego** | Velada en casa o en la croa | Caramillo suave, tarareo, nanas (§6), tarrañolas. La gaita **solo fuera**, en la croa y en las noches templadas | Rara: una de cada varias veladas. Una gaita dentro de una cabaña es insoportable (más de 100 dB a un metro, criterio de sonido [SIN VERIFICAR]) |
| **Pastoreo** | `pastorear` | Caramillo de quien guarda el ganado, lejos | Ocasional; es [RECONSTRUCCIÓN] por analogía |
| **Señales** | Cualquiera | Cuerno: llamada al ganado, aviso de peligro, llegada de gente | No es música: siempre que la simulación lo pida |

**Lo que no hace la música:** sonar en el duelo (§12: nada de lamentos cantados), durante un hambre (el silencio también cuenta, §7.4) ni como fondo continuo. Si el castro está de duelo o pasa hambre, la fiesta se acorta y suena menos.

**Cómo se oye a distancia** (criterio de ingeniería, sobre §7.1):
- La gaita es lo más fuerte del mundo después del cuerno: en calma, **se oye a 0,5–1 km**; con viento a favor, más.
- De lejos llega primero el punteiro (sus notas medias y agudas) y se pierde el ronco, que el viento y el río tapan. Muy de lejos, solo un hilo agudo intermitente: así se sabe desde el monte que hay fiesta en el castro.
- El tamboril se oye lejos como un latido sordo; las pisadas, los escudos, el pandeiro, las tarrañolas y las palmas se pierden antes (200–300 m). El caramillo, unos 200 m. (El bombo y la pandeireta solo suenan en la banda sonora.) Las voces del corro, como siempre (§6).
- Con lluvia fuerte, la fiesta se refugia (agenda §3.6) y la música baja o se mete en la casa más grande: caramillo y voces, sin gaita.

**Cómo convive con el ambiente.**
- La música del mundo es **una fuente más**, colocada donde está quien toca, con su reverberación (la croa entre las casas, el campo abierto). No se mezcla como banda sonora.
- El ambiente **no se calla**: el río, el fuego y el ganado siguen debajo. Solo se atenúa la capa C (actividad), porque en fiesta se trabaja poco.
- Presupuesto (§7.2, capa F, 4 voces): melódico (gaita o caramillo), percusión grave (tamboril, o pisadas y escudos), percusión aguda (pandeiro, tarrañolas o palmas) y un corro de voces. Cada uno, una fuente con su sitio. El cuerno de señal entra con prioridad de suceso.

**La fiesta de los primeros pastos** (0032 §3; [RECONSTRUCCIÓN], como las de los solsticios). El ambiente que propongo, a falta de lo que diseñe Roi:
- **Al alba:** el cuerno llama al ganado; mugidos y balidos al abrir los corrales; perros que lo ordenan; voces y niños que corren delante del rebaño hacia los pastos bajos. **Sin cencerros** (§1).
- **El fondo de finales de marzo:** coro del alba fuerte, chubascos y claros, el río crecido, las primeras golondrinas (de marzo–abril, §4.3) y, al anochecer, la ranita de San Antonio (nombre de trabajo: no llega a ningún texto del jugador, guía §3.1) y el sapo partero (§12). El cuco todavía no: llega en abril (§3.4).
- **Por la tarde y la velada:** la fiesta en la croa, como las demás. Que se note la primavera: corderos y cabritos recién nacidos que balan cerca ([RECONSTRUCCIÓN]: la biblia no da estación de partos) y el fuego al aire libre.

### 8.3 Para el códice (borrador para Iria)

Datos para la entrada «La gaita: una licencia creativa» (quizá mejor «La gaita y los instrumentos gallegos: una licencia creativa», porque ya no entra solo la gaita). Iria la escribe y decide qué entra. Marco qué he leído yo y qué no.

**1. Qué se sabe de la música del Hierro en el Noroeste**
- **Estrabón** (III 3, 7), sobre los montañeses del norte (galaicos, astures y cántabros, hasta los vascones): en los banquetes, entre copa y copa, bailan en coro «al son de flauta y trompeta» (*aulós* y *sálpinx*), y también saltando y agachándose. [CONSENSO sobre el texto] / [DEBATIDO su valor]: escribe desde Roma y no estuvo allí. *Cotejado por Iria en el original el 15-12 (guía de habla §8.2); yo lo he leído en la guía, no en el original.*
- **Silio Itálico** (*Punica* III 344–353): los jóvenes de *Callaecia* cantan «en su lengua», ululando, golpean el suelo con un pie y otro y golpean al compás los escudos (*caetrae*). [CONSENSO sobre el texto] / [DEBATIDO su valor]: poema épico del s. I d. C. *Mismo caso: cotejado por Iria.*
- **Arqueología:** no se ha encontrado ningún instrumento publicado de un castro del Noroeste. Es una ausencia en lo buscado, no una prueba (guía §9).
- **Analogías peninsulares y europeas:** un aerófono de doble lengüeta «posiblemente similar al *aulós*» en la caja de Torredonjimeno (Jaén); trompetas de cerámica, sobre todo de Numancia; trompas de cuerno en Europa desde la Edad del Bronce (Jiménez Pasalodos et al., pp. 11–12, 16–21, según la guía §8.2).
- **Conclusión para el jugador:** se sabe que había flautas o caramillos, algo parecido a una trompeta, danza con golpes y pisadas, y cantos. No se sabe cómo sonaban: ni escalas, ni melodías, ni ritmos.

**2. Desde cuándo se documenta la gaita en Galicia**
- **La palabra** *gaita* se documenta desde mediados del s. XII; Corominas la deriva, probablemente, del gótico «cabra», por el odre de piel (DCECH, s. v. GAITA). *Leído por Iria en el DCECH (guía §8.3).*
- **Las primeras imágenes** (Carpintero Arias, CCG, cotejado por Iria, `guia-de-habla.md` §8.4): un posible gaiteiro en un canecillo de San Miguel de Eiré (Pantón), 2.ª mitad del s. XII, y dos gaitas de un solo bordón en Santa Mariña de Esposende (Ribadavia), ss. XII–XIII. Las *Cantigas* (s. XIII) son del taller de Alfonso X, **no de Galicia**, y traen varios tipos de gaita, alguno con muchos bordones. El tipo de punteiro y un ronco sería el más antiguo documentado en Galicia.
- **Gaita de Xan de Campañó:** lo datado por carbono 14 es **la madera del punteiro** (1420–1450, Wikipedia citando Culturagalega.org, 2022; «530 años», prensa de 2022). La gaita la habría hecho Manuel Villanueva, de Poio, a finales del s. XIX. No es una gaita del s. XV. [SIN VERIFICAR] (no sale en Carpintero, anterior a la datación).
- **El Pórtico da Gloria (1188)** se cita a menudo por sus instrumentos, pero lo que encontré lo relaciona con la zanfona (*organistrum*) y las fídulas, no con la gaita. **No usarlo como prueba de una gaita** (guía §8.4).
- **En Roma** hay gaiteros: Suetonio (*Nerón* 54) dice que Nerón prometió tocar como *utricularius* (guía §8.3, leído por Iria). Es la Roma del s. I d. C., no el Noroeste.
- **El origen «celta» de la gaita:** la familia de las gaitas aparece en muchas regiones de Europa, Asia occidental y el norte de África, y no hay pruebas de una continuidad entre la gaita actual y los pueblos de la Edad del Hierro (Wikipedia, citando a M. C. Novoa González, 1980, y a Carpintero Arias). Carpintero, cotejado: «Nada podemos afirmar con seguridade» sobre su origen. Concuerda con la guía §8.3.

**2 bis. Los demás instrumentos gallegos** (resumen de la tabla de §8.1; cotejado en Carpintero Arias salvo lo que se dice)
- **Con algún paralelo antiguo:** la voz y los cantos (Silio), el caramillo o la flauta (Estrabón, *aulós*), el cuerno (Estrabón, *sálpinx*), los golpes y pisadas (Silio). Los idiófonos de madera (como las tarrañolas) y las conchas (como las cunchas) son tan sencillos que pudieron existir, pero **no hay ninguna prueba** del Noroeste: [RECONSTRUCCIÓN]. El paralelo es del gesto, no del instrumento actual.
- **Medievales:** la gaita (s. XII), la zanfona (*organistrum* en un tratado del s. X atribuido a Odón de Cluny; en España, «probablemente» el Pórtico da Gloria, 1188; Portomarín, «quizá anterior», [DEBATIDO]; Le Barbier Ramos 2006, leído por Iria), el pandeiro (redondo, s. XII; cuadrado, s. XIII) y las tarrañolas (*Cantigas*, s. XIII).
- **Más tarde** (Carpintero Arias, cotejado; detalle en `guia-de-habla.md` §8.4): tambor con flauta (1614) y con gaita (1816), ferreñas (ss. XVI–XVII), pandeireta (texto de 1826; diccionarios desde 1884), requinta (mediados del s. XIX), birimbao (primera descripción, Pintos 1865), bombo (finales del s. XIX), charrasco (en bandas de gaitas desde los años 70), violín (s. XVI en Europa) y acordeón (s. XIX, fuera); estos dos últimos, [SIN VERIFICAR].
- **Fuente:** Carpintero Arias, *Os instrumentos musicais na tradición galega* (`consellodacultura.gal/asg/instrumentos/`), leída por Iria el 16-12.

**3. Por qué el juego la usa**
- Lo decidió el director (0023 §2 y 0032 §2), sabiendo que es un anacronismo (0032 §2, «el choque histórico»). Para quien juega, la gaita es hoy la voz de Galicia: dice «estás aquí» antes que cualquier imagen.
- Es la misma clase de licencia que el castellano de las personas (0020 §5): una ayuda para el jugador, no una afirmación histórica.
- Está **acotada** (§8.1): instrumentos gallegos, no «celtas» en general (nada de arpas, *bodhrán* ni gaitas escocesas), y sin acordeón. Dentro del mundo, la gaita por decisión del director y, además, solo lo que la gente podría hacer con piel, madera, caña o hueso (tamboril, pandeiro redondo sin sonajas, tarrañolas); lo que lleva metal o pide taller (zanfona, violín, requinta, ferreñas, charrasco, pandeireta, birimbao) y el bombo quedan para la banda sonora. Melodías nuevas, y en las fiestas al menos la mitad de la música es lo que sí tiene base.
- **Lo que el códice debe dejar claro:** que en el Hierro nadie tocaba la gaita en un castro, que lo que suena junto a ella (caramillo, cuerno, escudos, pisadas, cantos) es lo que cuentan Estrabón y Silio, y que nadie sabe cómo era esa música.
- Queda abierto (0032 §2) un **modo estricto** sin gaita dentro del mundo si el director lo pide algún día. Con la mezcla de §8.2 sería fácil: basta con no elegir las piezas con gaita.

**Fuentes que he leído hoy (16-12-2026)**
- Wikipedia en español, «Gaita gallega»: <https://es.wikipedia.org/wiki/Gaita_gallega> (secundaria; solo para orientar).
- Wikipedia en inglés, «Galician gaita»: <https://en.wikipedia.org/wiki/Galician_gaita>. Dice «popular desde el s. IX» **sin fuente**: no se usa.
- P. Carpintero Arias, *Os instrumentos musicais na tradición galega*, Consello da Cultura Galega, <https://consellodacultura.gal/asg/instrumentos/>: leída por Iria (15 páginas, 16-12; guía §8.4). Sustituye a los resúmenes del buscador que usé antes.
- Le Barbier Ramos (2006), *Liño* 12, Dialnet 2106678: leído por Iria (zanfona).
- Lo demás sale de la guía de habla §8 y de sus fuentes cotejadas por Iria.

**Para Iria:** hecho (revisiones del 16-12: `sonido-revision-iria.md` y `obra-y-sonido-revision-iria.md`). Queda [SIN VERIFICAR] solo la datación de la gaita de Campañó y las cunchas.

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


---

## 13. Capa G: sonidos de la interfaz (menús, P198; Uxía, 16-12)

Encargo de `menus.md` §13. Todo es **síntesis propia** (`docs/audio/interfaz.py`, numpy, semilla fija): sin grabaciones de terceros, así que no hay licencias que anotar salvo el ambiente de fondo de la muestra, que es nuestra mezcla de otoño. Los archivos, en `docs/audio/interfaz/` (Ogg Vorbis mono, 44,1 kHz; 90 KB en total).

### 13.1 El juego de sonidos

| Sonido | Cuándo | Qué es | Duración · pico |
|---|---|---|---|
| `ui_madera_elegir` | Elegir una opción (clic, no al pasar por encima) | Dos trozos de roble seco que chocan: un «toc» hueco y corto | 0,18 s · −12 dBFS |
| `ui_pano_abrir` | Abrir un panel o la pausa | Un paño de lana que se aparta | 0,42 s · −16 dBFS |
| `ui_piedra_confirmar` | Confirmar (Empezar, votar, aceptar) | Un canto pequeño puesto con firmeza sobre una losa, con un leve asiento | 0,20 s · −12,5 dBFS |
| `ui_rueda_roce` | La rueda del modo persona | Cuero que resbala sobre un aro de madera gastado | 0,30 s · −17 dBFS |
| `ui_guardado` | Guardar | Un paño que se dobla y la tapa de madera de una caja que se cierra, sorda (Iria, 16-12: «caja» en vez de «arcón»; en los castros apenas se conserva madera, así que la caja con tapa es [RECONSTRUCCIÓN] verosímil por la carpintería de hierro de la época, no un hallazgo) | 0,62 s · −12 dBFS |
| `mundo_cuerno_asamblea` | Aviso de asamblea, **dentro del mundo** | Cuerno de buey: dos llamadas largas y una corta, una sola nota (≈ 233 Hz) con la subida de los labios al empezar | 7 s · −3 dBFS (antes de la distancia) |

Reglas (provisionales, P250–P254):
- **Nada de campanillas ni tonos:** solo choques y roces de materiales del mundo (madera, lana, piedra, cuero).
- **Bajos:** la interfaz queda 6–12 dB por debajo de los sucesos del mundo y nunca tapa el ambiente. Con un panel abierto en la vista de gestión, el mundo baja 4 dB (P252), para que la interfaz no tenga que subir.
- **Al pasar el ratón por encima no suena nada** (P251): solo los gestos con intención (elegir, abrir, confirmar).
- **Variedad:** cada sonido corto sale con pequeños cambios de tono (±3 %) en cada uso, para que no suene a máquina; en Unreal, de 3 a 5 variantes por sonido (§7.2).
- **Presupuesto:** 2 voces de la capa G (§7.2); como mucho, un sonido de interfaz y uno de primera persona a la vez.
- **Modo persona:** solo la rueda y el guardado (`menus.md` §13).

### 13.2 El cuerno de la asamblea (base y límites)

- **Base:** Estrabón (III 3, 7) cita la *sálpinx* (trompeta) en los banquetes de los montañeses del norte [CONSENSO sobre el texto]; que fuera un **cuerno de buey** es [RECONSTRUCCIÓN] por analogía con trompas de cuerno europeas desde el Bronce y peninsulares (Jiménez Pasalodos et al., pp. 11–12 y 16–17), y su uso **como señal** (ganado, caza, avisar entre lugares cercanos; se oye a más de 1 km) sale de la etnografía (ídem, p. 21). Todo, en `guia-de-habla.md` (tabla de instrumentos) y §8.1–8.2 de aquí.
- **Llamar a la asamblea con él** es una extensión de ese uso de señal: [RECONSTRUCCIÓN], idea de Iria en `menus.md` §13. Visto bueno de Iria (16-12): vale como [RECONSTRUCCIÓN]. El patrón de dos largas y una corta es convención del juego, no un dato: así se cuenta en el códice si sale.
- **Cómo suena:** una nota, sin melodía (es una señal, no música: no calla la banda sonora); se oye desde la croa con la distancia de §7.1 (aire, eco del valle). Si el jugador está en otro sitio, llega más lejos y más oscuro, como cualquier sonido del mundo. Si el jugador lleva a una persona lejos del castro, se oye igual: el cuerno es el aviso.
- **Límite:** el timbre es síntesis y suena algo limpio. Para el juego, grabar un cuerno de buey real (tareas-pc o grabación propia) o buscar uno CC0.

### 13.3 La muestra: `docs/audio/menus-recorrido-interfaz.ogg`

42 s, Ogg Vorbis estéreo, −22,4 LUFS integrados (más baja que las de ambiente **a propósito**: el menú y la pausa son tranquilos), pico −5,1 dBFS, sin saturación ni valores no numéricos (`ebur128` y `astats` de ffmpeg). El fondo es la muestra de otoño. **Aún no hay banda sonora** (fase de pulido): donde irá, se oye solo el mundo.

| Segundos | Pantalla | Qué suena |
|---|---|---|
| 0–15 | **Inicio** (S1), el castro visto desde Alto do Castro | El mundo lejos y oscuro (llovizna, el río, la croa apenas), que entra en 4 s |
| 6,0 | Elegir «Campaña» | Madera |
| 8,5 | Elegir «Los fundadores» | Madera (otra variante) |
| 10,0 | Se abre la ficha de campaña | Paño |
| 13,0 | «Empezar» | Piedra |
| 15–17,5 | Carga y vista de gestión | El mundo se acerca: entra todo el ancho de banda (molino, cantería, voces sin palabras) |
| 20–27 | **Aviso de asamblea** | El cuerno desde la croa, a unos 150 m, un poco a la izquierda, con el eco del valle |
| 28,0 | Abrir el panel de la Asamblea | Paño; el mundo baja 4 dB mientras el panel está abierto |
| 30,0 · 31,5 | Elegir una propuesta · votar | Madera · piedra |
| 33,5 | La rueda del modo persona | Roce |
| 35,5 | **Pausa** | Paño; el mundo cae a −22 dB y se apaga (sin agudos) en 1,5 s: queda congelado, muy bajo |
| 37,3 · 38,5 | Elegir «Guardar» · guardado | Madera · paño y tapa de la caja (Iria, 16-12) |
| 40–42 | — | Fundido final |

**Crítica propia:** el paño se pierde algo cuando la croa está ruidosa (28 s); el cuerno sintético es creíble de lejos, pero de cerca pide grabación real; en la pausa, el mundo «congelado» debería ser un lazo del último segundo, no el ambiente que sigue (aquí sigue, muy bajo).
