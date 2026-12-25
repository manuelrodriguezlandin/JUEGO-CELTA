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

- **Todo sonido del juego es una grabación real** (decisión 0040 §5): propia, CC0 o CC BY (con autor y licencia en `docs/licencias.md`). **No** valen NC, ND ni Sampling+. La **síntesis propia solo vale como marcador provisional** y se marca como tal; lo sintetizado de las muestras (molino de vaivén, golpes de cantería de otoño, grillos, busardo, crujidos e interfaz antigua) queda pendiente de grabación (`docs/audio/fuentes.md` §3–4 y §6).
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
- **Desarrollado en §20** (U4a, 25-12-2026).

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

Encargo de `menus.md` §13. **Regrabado el 16-12 (decisión 0040 §5):** cada sonido sale de una **grabación real CC0** de Freesound, recortada, limpia de silencio y de componente continua, filtrada y normalizada (`docs/audio/interfaz_grabada.py`; fuentes en `docs/audio/fuentes.md` §6 y `docs/licencias.md`). La primera versión, de síntesis propia, queda **archivada** como marcador en `docs/audio/archivo-sintesis/` (no se usa). Los archivos, en `docs/audio/interfaz/` (Ogg Vorbis mono, 44,1 kHz; 86 KB en total).

### 13.1 El juego de sonidos

| Sonido | Cuándo | Qué es (grabación) | Duración · pico | ¿Final? |
|---|---|---|---|---|
| `ui_madera_elegir` | Elegir una opción (clic, no al pasar por encima) | Dos palos de madera dura que chocan (claves, Freesound 788998), con los agudos rebajados para que suene a roble; tres golpes distintos que se alternan | 0,20 s · −12 dBFS | Grabación; vale hasta tener originales sin comprimir |
| `ui_pano_abrir` | Abrir un panel o la pausa | Un abrigo de lana gruesa que se mueve (188208) | 0,45 s · −16 dBFS | Grabación; vale |
| `ui_piedra_confirmar` | Confirmar (Empezar, votar, aceptar) | Una losa que se asienta sobre otras, con su roce (700537) | 0,36 s · −12,5 dBFS | **Pendiente de una mejor:** es losa contra losa; queremos un canto pequeño sobre losa de granito (grabación propia) |
| `ui_rueda_roce` | La rueda del modo persona | Cuero viejo frotado (399540) | 0,30 s · −17 dBFS | **Pendiente:** es cuero contra cuero; no hay CC0 de cuero sobre un aro de madera |
| `ui_guardado` | Guardar | Lana que se dobla (188208) y la tapa de una caja pequeña de madera que se cierra (676420, de corredera: golpe seco, sin bisagra de metal). La caja con tapa es [RECONSTRUCCIÓN] (Iria, 16-12) | 0,76 s · −12 dBFS | **Pendiente:** tapa con bisagra de madera o cuero (grabación propia) |
| `mundo_cuerno_asamblea` | Aviso de asamblea, **dentro del mundo** | Cuerno grande de vacuno, unos 70 cm (835316): dos llamadas largas y una corta, recortadas de toques reales con su caída; nota de ~220 Hz | 7 s · −3 dBFS (antes de la distancia) | Grabación; **pendiente del visto bueno de Iria** y de un cuerno más corto tocado al aire libre |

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
- **Grabación (16-12):** Freesound 835316, «a big cattle-horn (approx. 70 cm)», CC0. Es **cuerno de vacuno**, pero la ficha no dice si de buey o de vaca ni la raza. No he encontrado en Freesound otro cuerno de buey o vaca utilizable: el «Prillarhorn» (179064) tiene agujeros de flauta (es un instrumento, no una señal) y el 479998 puede ser una caracola. Grabado en una sala: la distancia y el eco del valle se los pone la mezcla.
- **Límite:** 70 cm es un cuerno grande para el ganado pequeño del Hierro (§4.1); uno más corto daría una nota algo más aguda. Para el juego: un cuerno corto tocado al aire libre (grabación propia). **Visto bueno de Iria (16-12):** la grabación vale como marcador provisional, no como sonido final. El vacuno del Hierro del noroeste era de talla pequeña (§4.1), y un cuerno de 70 cm sería raro en él [RECONSTRUCCIÓN, por la talla del ganado; no hay medidas de clavijas óseas de castros a mano: SIN VERIFICAR]. Para la grabación propia, un cuerno de vaca o buey de raza rústica pequeña, de unos 30–45 cm por la curva, sin agujeros ni boquilla de metal (la boquilla, tallada en el propio cuerno). En el códice: «cuerno de buey: reconstrucción; el toque, convención del juego» (Iria, 16-12).

### 13.3 La muestra: `docs/audio/menus-recorrido-interfaz.ogg`

**Rehecha el 16-12 con las grabaciones de §13.1** (mismo guion). 42 s, Ogg Vorbis estéreo, −22,7 LUFS integrados (más baja que las de ambiente **a propósito**: el menú y la pausa son tranquilos), pico −5,3 dBFS, sin saturación ni valores no numéricos (`ebur128` y `astats` de ffmpeg). El fondo es la muestra de otoño. **Aún no hay banda sonora** (fase de pulido): donde irá, se oye solo el mundo.

| Segundos | Pantalla | Qué suena |
|---|---|---|
| 0–15 | **Inicio** (S1), el castro visto desde Alto do Castro | El mundo lejos y oscuro (llovizna, el río, la croa apenas), que entra en 4 s |
| 6,0 | Elegir «Campaña» | Madera |
| 8,5 | Elegir «Los fundadores» | Madera (otra variante) |
| 10,0 | Se abre la ficha de campaña | Paño |
| 13,0 | «Empezar» | Piedra |
| 15–17,5 | Carga y vista de gestión | El mundo se acerca: entra todo el ancho de banda (molino, cantería, voces sin palabras) |
| 20–27 | **Aviso de asamblea** | El cuerno (grabado) desde la croa, a unos 150 m, un poco a la izquierda, con el eco del valle |
| 28,0 | Abrir el panel de la Asamblea | Paño; el mundo baja 4 dB mientras el panel está abierto |
| 30,0 · 31,5 | Elegir una propuesta · votar | Madera · piedra |
| 33,5 | La rueda del modo persona | Roce |
| 35,5 | **Pausa** | Paño; el mundo cae a −22 dB y se apaga (sin agudos) en 1,5 s: queda congelado, muy bajo |
| 37,3 · 38,5 | Elegir «Guardar» · guardado | Madera · paño y tapa de la caja (Iria, 16-12) |
| 40–42 | — | Fundido final |

**Crítica propia:** el paño se pierde algo cuando la croa está ruidosa (28 s); el cuerno grabado ya suena a cuerno (soplo y labios de verdad), pero la sala donde se grabó se nota algo bajo el eco del valle; el fondo de otoño aún lleva molino y golpes sintetizados; en la pausa, el mundo «congelado» debería ser un lazo del último segundo, no el ambiente que sigue (aquí sigue, muy bajo).

---

## 14. Niveles de detalle del sonido según la cámara (decisión 0040 §5; Uxía, 16-12)

El director: «hay sonidos que alejando la cámara no se escuchan y otros que al acercarte o jugar en primera persona sí». Esto formaliza §7.1 (distancia) y §7.2 (agrupación) en **cuatro franjas**. Todo es provisional (P290–P296) y se probará de verdad en Unreal. Lo marcado **[ingeniería]** es criterio de ingeniería de sonido, no física ni historia.

### 14.1 Las franjas

| Franja | Cámara (altura sobre el foco, H) | Dónde está el oyente | Qué se oye |
|---|---|---|---|
| **0 · Comarca** | más de 600 m | A media distancia entre la cámara y el foco: D = √((0,5·H)² + r²), con r la distancia en el suelo de la fuente al foco **[ingeniería]** | Solo lechos (viento de altura, río ancho, lluvia) y lo que se oye muy lejos: cuerno, perro, hacha, lobos, trueno, piedra que cae. La croa entera, como un lecho bajo y oscuro |
| **1 · Castro** | 80–600 m | Igual | Lechos del lugar, más el **lecho de la croa por actividades** (cantería, molino, voces sin palabras, ganado), con su nivel según cuánta gente hace cada cosa. Los gritos y los sucesos (§7.4) salen sueltos |
| **2 · Calle** | 3–80 m | Igual (casi en el foco) | Cada fuente por separado: las 16 de la capa C más fuertes en el oyente; las demás, en el lecho. Desde 30 m, además, lo de corto alcance (fuego de una puerta, aves pequeñas, goteo) |
| **3 · Primera persona** | Modo persona (no es una altura) | En la cabeza de la persona | Todo lo de Calle, más lo de la propia persona: pasos según el suelo, respiración (más fuerte con cansancio o frío), ropa de lana, sus herramientas y las conversaciones de al lado (sin palabras inteligibles, 0020). §11 |

**Umbrales con histéresis [ingeniería]:** se entra en una franja más cercana con un umbral y se sale con otro más alejado, para que la cámara quieta en el borde no haga saltar el sonido.

| Paso | Al bajar, entra con | Al subir, sale con |
|---|---|---|
| Comarca → Castro | H < 500 m | H > 700 m |
| Castro → Calle | H < 80 m | H > 120 m |
| Corto alcance (fuego, aves pequeñas) | H < 30 m | H > 45 m |
| Primera persona | al entrar en el modo | al salir |

### 14.2 Alcance de cada tipo de sonido (en calma)

Alcances de §7.1, ampliados. Son **criterio de sonido** (orden de magnitud, sin medir en Galicia); el viento, la lluvia y los obstáculos de §7.1 los acortan o alargan.

| Tipo | Ejemplos | Alcance | Comarca | Castro | Calle | 1.ª persona |
|---|---|---|---|---|---|---|
| Lechos (A) | viento, lluvia, río, robledal | todo el lugar | lecho «de altura» (más viento, río ancho, sin detalle) | lecho del lugar | lecho del lugar | lecho del lugar |
| Tiempo (B) | trueno, chubasco, granizo | trueno, más de 10 km | sí | sí | sí | sí |
| **Señales lejanas** | cuerno de señal | más de 1 km (hasta 2 km en el juego) | **suelto** | suelto | suelto | suelto |
| | perro; mugido; aullido del lobo; berrea | 1 km; 0,5–1 km; 2–3 km; 1–2 km | suelto | suelto | suelto | suelto |
| | hacha; piedra que cae, derrumbe | 0,5–1 km; 300–500 m | suelto | suelto | suelto | suelto |
| Trabajo (C) | cantería, mazo | 300–500 m | en el lecho de la croa | en su lecho por actividad | suelto (16 más fuertes) | suelto |
| | azada, hoz, arado | 30–50 m | — | en su lecho | suelto | suelto |
| | molino de vaivén; telar; huso | 20 m; 10 m; 3 m | — | en su lecho | suelto | suelto |
| Voces (D) | grito, llamada, llanto de bebé | 300 m; 100 m | grito, suelto | suelto | suelto | suelto |
| | conversación, risas, niños jugando | 30 m; 50–100 m | — | murmullo en el lecho | suelto | suelto; **de al lado**, en primer plano |
| Animales (E) | rebaño (balidos, cencerro no: §4.1), cerdos | 200 m; 50 m | — | lecho del ganado | suelto | suelto |
| | aves grandes (corneja, cárabo) | 0,5–1 km | suelto | suelto | suelto | suelto |
| | aves pequeñas (petirrojo, chochín), insectos | 50–100 m; 5–10 m | — | en el lecho del robledal | desde 30 m | suelto |
| Corto alcance | fuego del hogar, goteo, puerta | 10–30 m | — | — | desde 30 m | suelto |
| **Solo de la persona** | pasos, respiración, ropa, sus herramientas | — | — | — | — | **solo aquí** |
| Música (F) e interfaz (G) | | no espacial | sí | sí | sí | sí (solo rueda y guardar, §13) |

### 14.3 Cuándo se juntan y cuándo se separan

- **Suelta** una fuente si estamos en Calle o más cerca, está dentro de su alcance y entra en las 16 de la capa C (o en las 8 de D o de E) por **prioridad × nivel en el oyente** (prioridades de §7.2).
- **En el lecho** si no: cada actividad tiene su lecho (cantería, molino, voces, ganado) con un nivel de **10·log10(n)** según las n personas o animales que la hacen ese momento (la agenda lo sabe), colocado en el centro del grupo y abierto en estéreo según lo que ocupa **[ingeniería]**.
- **Sin saltos de volumen:** lo suelto y su lecho se cruzan **a potencia constante** (peso del lecho = √(1 − peso de lo suelto²)).
- **Al volver a sonar suelta,** una fuente en bucle sigue por donde iba (no vuelve a empezar). En Unreal, virtualizar sin parar (*Play when Silent*) los bucles y reiniciar los golpes sueltos **[ingeniería]**.
- **Desde arriba todo se cierra hacia el centro:** el panorama se estrecha con la altura (a 500 m o más, un 15 % del ancho), porque la imagen también es pequeña **[ingeniería]**.

### 14.4 Transiciones al mover la cámara

- **Continuo:** la distancia, la pérdida de agudos por el aire (banda completa → 4 kHz → 1,2 kHz entre 30, 150 y 700 m) y la reverberación (más con la distancia) cambian a cada fotograma, sin escalones.
- **Por franjas:** lo que entra o sale de una franja se funde: **1,5 s** lo suelto, **3 s** los lechos, **1 s** lo de corto alcance, **0,8 s** lo de la persona. Con los umbrales de 14.1, un zum de ida y vuelta no hace parpadear nada.
- **Zum:** la altura de la cámara se mueve en escala logarítmica (igual de suave a 1 km que a 10 m).
- **Entrar o salir de una casa** (§11): el mundo de fuera se apaga en 1–2 s, en cualquier franja.

### 14.5 Presupuesto de voces por franja (sobre las 48 de §7.2)

| Franja | A | B | C | D | E | F | G y persona | Total |
|---|---|---|---|---|---|---|---|---|
| Comarca | 6 | 4 | 2 (lecho de la croa y una señal) | 1 | 4 (señales) | 4 | 2 | 23 |
| Castro | 6 | 4 | 6 (lechos por actividad) | 3 | 6 | 4 | 2 | 31 |
| Calle | 6 | 4 | 16 | 8 | 8 | 4 | 2 | 48 |
| 1.ª persona | 6 | 4 | **14** | 8 | 8 | 4 | **4** (pasos, respiración o ropa, herramienta, interfaz) | 48 |

En primera persona, la capa C cede 2 voces a la persona (P293). De lejos sobran voces: no se gastan en detalle que no se oiría.

### 14.6 Cómo llevarlo a Unreal (para Antía y la sesión del PC)

| Pieza | Qué | Valores de partida |
|---|---|---|
| **Oyente** | En Comarca, Castro y Calle, entre la cámara y el foco (`SetAudioListenerOverride` del *PlayerController*, o el *attenuation override* del oyente); en modo persona, en la cabeza | D = √((0,5·H)² + r²) **[ingeniería]** |
| **Franja** | Un componente en C++ calcula la franja con la histéresis de 14.1 y la publica en un bus de control (*Audio Modulation*: `AlturaCamara` continuo y `FranjaSonido` 0–3) | Umbrales de 14.1; fundidos de 14.4 |
| **Sound Classes** | `Mundo` (hijos: `Fondo`, `Tiempo`, `Actividad`, `Voces`, `Animales`, `Senales`), `CortoAlcance`, `Persona`, `Musica`, `Interfaz` | `Persona` solo suena en modo persona (volumen por modulación) |
| **Sound Mixes** | `Pausa` (mundo −22 dB y paso bajo a 900 Hz en 1,5 s, P254), `PanelGestion` (mundo −4 dB, P252), `Interior` (paso bajo y −6 a −12 dB por encima de 1 kHz, §7.1) | |
| **Atenuación** (un *preset* por tipo) | Radio interior pequeño y distancia de caída = alcance de 14.2; función logarítmica (−6 dB al doblar la distancia, como en §7.1); absorción del aire activada (paso bajo por distancia); envío a reverberación según distancia; oclusión para parapeto y paredes | Señales: caída hasta 2 km; trabajo: 300–500 m; voces normales: 30 m; corto alcance: 10–30 m |
| **Concurrency** | Un grupo por capa con los máximos de 14.5; resolución «parar el más bajo» y virtualizar en vez de parar; prioridad de §7.2 | Actividad 16 (14 en persona), Voces 8, Animales 8, Persona 4 |
| **MetaSounds** | Un lecho por actividad (cantería, molino, voces, ganado) con entradas de la simulación: cuántos lo hacen, intensidad (§10) y ánimo del castro (§7.4); elige variantes al azar sin repetir; peso del lecho = √(1 − peso de lo suelto²) | ≥ 5 variantes por sonido (§7.2) |
| **Lechos de altura** | Un MetaSound de lecho que cruza «suelo» y «altura» según `AlturaCamara` (más viento y río ancho arriba) | Cruce entre 60 y 1500 m |

### 14.7 La muestra: `docs/audio/castrolandin-camara-niveles.ogg`

Una mañana de otoño seca en Castrolandín, con la cámara que baja desde la comarca hasta la primera persona y vuelve a subir. **Solo grabaciones** (CC0, `docs/licencias.md`), sin síntesis; hecha con `docs/audio/camara_lod.py` (numpy, semilla fija), que aplica el modelo de 14.1–14.4: el oyente a media altura, la caída con la distancia, el aire, la reverberación, las franjas con histéresis y el cruce a potencia constante entre lecho y fuentes. 56 s, Ogg Vorbis estéreo, **−20,2 LUFS** integrados, pico −1,3 dBFS, rango de sonoridad 13 LU (**a propósito**: la comarca suena a −27 LUFS a corto plazo y la primera persona a −15), sin saturación ni NaN (`ebur128`, `astats`).

| Segundos | Cámara | Qué suena |
|---|---|---|
| 0–7 | **Comarca**, 1500 m | Viento de altura y el río ancho; el hacha en el robledal, lejos a la izquierda; la croa, apenas un rumor |
| 2,5–14 | (bajando desde el 7) | **El cuerno** desde la croa, dos toques: el segundo llega más claro porque la cámara ya baja |
| 9 | 900 m | Un perro, a unos 200 m del castro |
| 7–17 | bajada a 250 m | El viento de altura se retira y la croa sube como un solo lecho; **13,1:** pasa a la franja Castro (500 m) |
| 15 | | Cornejas, lejos a la derecha |
| 17–21 | **Castro**, 250 → 120 m | El lecho de la croa en el centro: voces sin palabras, cantería y mazo juntos |
| 22,6 | 80 m | **Pasa a Calle:** el lecho se abre en fuentes sueltas: cantería a la izquierda, mazo a la derecha, niños, ovejas |
| 23,5 | | Una vaca (pequeña, §4.1), a la derecha |
| 26,3 | 30 m | Entran **el fuego** de una puerta y **el petirrojo** (corto alcance) |
| 30–41,5 | **Primera persona** | Pasos en barro (31–37), respiración, roces de la ropa de lana (31,4; 33,2; 35; 37,2); 33, la vaca; **35,5:** una conversación al lado, a la derecha, sin palabras; **37,4:** tu mazo |
| 41,5 | sale del modo persona | Se apagan los sonidos propios en menos de 1 s |
| 44,8 | 45 m | **Se van** el fuego y el petirrojo (sale a 45 m, entró a 30: histéresis) |
| 46,8 | 120 m | Las fuentes sueltas vuelven al lecho (sale a 120 m, entró a 80) |
| 47 · 49,5 | | Perro; cornejas a la izquierda |
| 50,4 | 700 m | **Vuelve la Comarca** (sale a 700 m, entró a 500) |
| 52–56 | 1500 m | Viento de altura, un perro a lo lejos (53) y fundido final |

**Cómo rehacerla:** decodificar las vistas previas a `<id>.raw` (float32 estéreo, 44,1 kHz), `python3 -I camara_lod.py <dir> lod.raw` (imprime el nivel de cada fuente por segundo y los momentos de cambio de franja), y codificar con +18,1 dB, el limitador sobremuestreado (`aresample=176400,alimiter=limit=0.79:level=false,aresample=44100`) y Vorbis `-q:a 4`.

**Crítica propia:**
- La comarca suena **muy sola** (viento y pocas señales). Es lo que pide el director («alejando la cámara no se escuchan»), pero en el juego, con la música, habrá que comprobar que no parezca un fallo.
- El murmullo de la croa y la conversación de al lado salen de una grabación **de interior** filtrada (465699): sin palabras, pero se nota que no es al aire libre. Falta grabar voces al aire libre.
- Los pasos, la respiración y la ropa vienen de **tres grabaciones distintas**: se nota que no son la misma persona. Para el juego, grabarlos juntos.
- El cuerno se grabó **en una sala**: bajo el eco del valle se adivina la reverberación de la sala.
- La reverberación es ruido con caída (no un valle de verdad): en Unreal se usarán reverberaciones de convolución de exteriores.

---

## 15. El robo, la partida, el choque, las heridas y el duelo (etapa 4 de C1; Uxía, 18-12)

Encargo de Breogán sobre [0063 §16](../decisiones/0063-conflictos-c1-g1.md) (revisión de Iria en §16.7) y las pantallas 78–88 de la maqueta (`docs/capturas/maqueta-menus/`). Todo el robo, la persecución y el choque son **[RECONSTRUCCIÓN]** (Iria, §16.7): el sonido no añade certezas que el texto no tiene. Provisionales de sonido **P840–P848** (`provisionales.md`; eran S1–S9). Revisión de Iria (18-12): §15.10. Los niveles, distancias y tiempos son **[ingeniería]**.

**Muestra:** [`docs/audio/castrolandin-atentos-robo-alba.ogg`](../audio/castrolandin-atentos-robo-alba.ogg) (82 s): la noche en «Atentos» junto al encierro, el robo con aviso, la partida que sale «ya» y el alba con el encierro medio vacío. Guion en `docs/audio/README.md`; crítica en §15.9.

### 15.1 Reglas de esta línea

1. **El sonido no sabe más que el castro (P840).** Solo suena lo que el núcleo dice que pasó y que la gente pudo oír: con aviso (los oyeron, suceso 65 con motivo «aviso»), la noche se rompe; **sin aviso, la noche suena como cualquier otra** y el robo se descubre al alba. Para que un ladrido no sea un chivatazo, las noches normales llevan sus propios sobresaltos sueltos (perro que ladra a un zorro o al lobo, una vaca que muge, el cárabo) con la frecuencia de siempre (§4), estén o no en Atentos.
2. **Hora del robo dentro de la noche:** el núcleo va por días; la presentación elige la hora (entre la medianoche y dos horas antes del alba) con la semilla y el día, sin tocar la simulación (como P173).
3. **Nada de gore sonoro (P841).** Ningún sonido de carne, hueso, sangre ni metal que entra en un cuerpo; ningún grito de dolor largo. Un herido se oye por la respiración, un quejido corto y el silencio de los demás. Ni el choque ni la muerte se muestran a cámara en El común (lo cuenta la tarjeta, captura 84); en Una vida, si tu persona va en la partida, se oye el choque (§15.5) con esas mismas reglas.
4. **Las armas son las de la biblia:** lanza o jabalina, puñal y *caetra* (`guerra-creencias-y-comercio.md` §1), más palos y piedras (§16.7, 1a). **Nada de espadas** que chocan ni de metal contra metal sostenido: es el sonido de los juegos medievales, no de esto. La honda, **no suena** (Iria, 18-12): sigue [SIN VERIFICAR] para el Noroeste y la biblia la deja solo para pastores; en la defensa, piedras a mano (`guerra-creencias-y-comercio.md`, tabla de dudas, fila 7). Tampoco hay arco.
5. **Sin música en toda la línea (P842).** El aviso de noche calla la banda sonora (fundido de 1 s) y no vuelve hasta que la tarjeta «Lo que pasó» se cierra; con un muerto, no vuelve en todo el día. Dentro del mundo no hay música: ni lamento ni canto (§12; Iria). La fiesta que caiga en esos días se acorta (§8.2).
6. **El cuerno como aviso de robo: vale (Iria, 18-12), [RECONSTRUCCIÓN].** Es una extensión del uso como señal que da la etnografía («avisar entre lugares cercanos», se oye a más de 1 km; Jiménez Pasalodos et al., p. 21), igual que la llamada a la asamblea (§13.2). No hay ninguna fuente antigua ni hallazgo que lo diga para el Noroeste. Los dos toques cortos son **convención del juego** y así se cuenta en el códice. Detrás del cuerno, siempre los gritos sin palabras y los perros (§6): si el vigía no lleva cuerno, el aviso es solo eso.

### 15.2 La noche en «Atentos» (capturas 78 y 79)

El oyente, cerca del encierro (vista de Calle o modo persona); de lejos, se aplica §14.

| Capa | Qué suena | Notas |
|---|---|---|
| A | El lecho de la noche de esa estación y ese tiempo (§3.1–3.2): viento en el robledal, el río abajo | Igual que cualquier noche: Atentos no cambia el mundo, cambia quién está despierto |
| E | **El ganado en el encierro:** pezuñas que se mueven, resoplidos, rumia, algún mugido bajo | Más ganado y más rato junto a las casas en Atentos: se recoge antes y sale más tarde (pasto 0,9, §16.1 punto 1; Iria 3c). Que se oiga al anochecer y al alba es la forma sonora de ese −10 % de leche |
| E | El perro (1–2 por rebaño, §4.1), echado junto al encierro: algún gemido, se sacude | Ladra solo con motivo (regla 1) |
| D/G | **El vigía:** pasos lentos alrededor del encierro, se sienta, se arrebuja en la lana, tose; si es un mayor, tos y respiración de viejo; si es de 12–15, bostezos y cambiar de postura más a menudo | Quién vela lo dice la agenda (`vigilar_noche`, P778). Sin palabras. Nunca canta ni silba melodías (§6) |
| C | Los fuegos de las casas, tapados para la noche, a través de las paredes | Muy bajo (§7.1, obstáculos) |
| E | Fauna de la noche: cárabo, y en su estación ranas, chotacabras, lobos lejos (§4) | La de siempre |

**El silencio que se rompe (con aviso, P843).** En este orden, en 5–10 s: (1) el perro levanta la cabeza: un gruñido y un ladrido seco, desde el lado por donde vienen; (2) el ganado se alborota: un mugido alto y cerca, pezuñas que se mueven a la vez; (3) **pezuñas que se alejan** a medio paso (Iria 2c), hacia el lado del vecino (panorámica con la dirección real del castro de `vecinos.json`), perdiendo agudos; alguna vaca robada que muge desde lejos; (4) el vigía corre (pasos en barro) y da el aviso: **el cuerno** (regla 6), dos toques cortos, distintos de la llamada a asamblea (dos largas y una corta; convención del juego, §13.2); (5) el castro despierta: puertas (madera sobre madera, §12), voces sin palabras que suben, gente que corre, los perros de las otras casas. El número que dice la tarjeta («serían unos cuatro») **no se oye**: de noche no se cuentan pasos.

### 15.3 La partida y «En peligro» (capturas 80–82)

- **«Salir ya» (de noche):** 2–3 hombres que salen corriendo hacia el lado de las huellas y se pierden; un perro va con ellos (presentación). Detrás, el castro **no vuelve a dormir**: voces bajas en las puertas, algún niño que llora y lo callan, fuegos que se reavivan.
- **«Juntar» (al alba):** voces de llamada entre casas (gritos con vocales abiertas, §6), pasos que se juntan en la croa y salen juntos, más ordenados.
- **«En peligro» (las franjas de la partida fuera, §16.1 punto 4):** el castro suena **encogido**: sin pastoreo ni trabajos lejos (la capa C se queda en las tareas de casa: molino, fuego, telar), **el ganado encerrado** y más inquieto que en un día normal (mugidos más seguidos), los niños pequeños dentro (§6, sin juegos en la croa). Menos voces y más bajas. Que se note la espera.
- **«Nadie sale tras ellos»:** el alba normal, pero con la casa robada en silencio (sin voces ni trabajo durante la mañana).

### 15.4 El alba con el encierro medio vacío (sin aviso, o tras la noche)

El coro del alba de siempre (§3.2), y en el encierro: **menos pezuñas** (el lecho del ganado se escala con las cabezas que quedan, igual que los lechos de §14.6) y **una vaca que llama** a las que faltan cada pocos minutos, sin respuesta, durante la mañana. Voces bajas en la puerta de la casa robada; nadie ríe. Sin aviso, el descubrimiento es **un grito sin palabras** de quien abre el encierro y voces que se acercan. Las huellas no suenan.

### 15.5 El encuentro y el choque (capturas 83 y 84)

**En El común no se oye el choque (P844).** Pasa lejos del castro y lo cuenta la tarjeta con sus asaltos (captura 84). La tarjeta no lleva efectos de lucha: sería poner encima del texto lo que el jugador no presenció. Lo que sí suena es **la vuelta** (§15.6).

**En Una vida, con tu persona en la partida** (y en Unreal; hoy el texto no tiene audio):
- **El rastro:** pasos rápidos en el monte o el robledal (§3.3), respiración de esfuerzo, el perro que tira; de noche, sin voces; el ganado arreado se oye antes de verse (mugidos, pezuñas, varas en la maleza).
- **El encuentro:** todo se para un momento: respiraciones, el ganado. Luego, según la opción: *asustar*, voces fuertes sin palabras, golpes de las lanzas en las *caetrae* o en el suelo ([RECONSTRUCCIÓN], Iria 18-12: Silio solo lo da en la danza, III 347–348; como amenaza, por analogía con los galos del Ródano que agitan los escudos sobre la cabeza entre alaridos, Livio XXI 28, 1, cotejado en latín. Ninguna fuente lo dice de los galaicos. El golpe, **sordo**: madera forrada de cuero, sin umbo de metal; §15.10) y pasos que huyen; *hablar*, voces de dos grupos, bajas y sin palabras, y un mugido; *dejarlo*, pasos que se van y el ganado que se aleja.
- **El choque, por asaltos (§16.1 punto 7):** cada asalto es una ráfaga de 3–6 s: carreras cortas, **madera contra madera** (astas de lanza, palos), golpes sordos en la *caetra*, una piedra que cae, respiraciones y gritos cortos sin palabras. **Entre asaltos, una pausa** de jadeos y voces que se llaman: así se oye el ánimo de §16.1 (cuando un lado cede, sus voces se alejan corriendo). Cada herido es **un quejido corto y un cuerpo que cae en la hierba**, sin más; el sonido del arma que hiere no existe.
- **Mezcla del choque:** capa D a 8 voces (gritos y respiraciones), C a 8 (golpes, pasos), E 2 (ganado), A 2, G 2 (tu respiración y tus pasos, encima de todo). El fondo baja 6 dB; la banda sonora, callada (regla 5).

### 15.6 Heridas, quien cura y las secuelas (capturas 85 y 86)

- **La vuelta:** pasos que llegan **más lentos** que los que salieron; si vuelve el ganado, mugidos y pezuñas por delante; si hay heridos, uno que se apoya en otro (pasos desiguales) o al que llevan entre dos (pasos pesados y acompasados). Voces que salen a recibirlos.
- **Herida en el castro** (solo de cerca: Calle o modo persona; §14): **golpe**, respiración algo más pesada al trabajar y algún resoplido al agacharse; **corte**, lo mismo y el trabajo más lento (el ritmo de la capa C de esa persona baja con su `work_factor`); **pinchazo**, en cama: respiración lenta y algún quejido bajo y corto.
- **«Se le ha puesto mala la herida: le arde el cuerpo»:** respiración rápida y superficial, quejidos bajos de noche, alguien que le moja la frente. Sin delirios ni gritos.
- **Quien cura** (la que cuida, `cuidar` de la agenda): agua que se vierte en un cuenco de **cerámica** (no vidrio ni metal), un paño de **lino** que se escurre y se rasga para vendar (el lino, Plinio, ya en la biblia; la venda del icono, Iria 18-12), el fuego cerca, la voz baja de quien cura. Lavar, comprimir y vendar es lo que da la biblia (`salud-…` §5.2); las plantas (milenrama, hipérico, ombligo de Venus) están en la biblia como [RECONSTRUCCIÓN] débil, por analogía etnográfica gallega y sin restos (`salud-…` §2, tabla de plantas; §5): pueden sonar, como hojas que se majan en un cuenco con una piedra, pero no son obligatorias.
- **Secuelas (4b), para siempre en esa persona:** **cojea**, sus pasos llevan un ritmo desigual (largo y corto) toda la vida, en todas las capas donde suenen sus pasos; **la mano**, sin sonido propio; **el pecho flojo**, tos y respiración corta al cargar o subir (la tos de §4 de invierno). Es barato (un parámetro del sonido de pasos) y hace que el castro recuerde.

### 15.7 «Murió de camino», la noticia y el duelo (capturas 86–88)

- **«Murió de camino» (P783), sobria (P845):** no se oye la muerte. Se oye **cómo vuelven:** pasos lentos de varios que cargan, sin voces; el castro que se calla a su paso (la capa C baja en un radio de unos 40 m, de cerca hacia fuera, durante 20–30 s); alguien de la casa que llora, contenido y breve; los perros callados. La banda sonora no vuelve en todo el día (regla 5).
- **«Murió de la herida que le hicieron ayer»:** en la casa, de madrugada o de mañana: se para el trabajo de la casa, llanto contenido y voces bajas (§6, §12).
- **Noticias del otro lado** («Uno de los de abajo quedó malherido», «Llega la noticia de que uno de… murió»): **sin sonido propio**. Una noticia no se oye: si acaso, la croa baja un poco de voz esa tarde (el ánimo del castro, §7.4).
- **El duelo** (lo que dijo Iria en §12, sin añadir nada): en la casa, el trabajo se para; llanto contenido, voces bajas y el fuego; las visitas de los parientes (pasos y voces que llegan a la puerta). **Sin plañideras, lamentos cantados, música, cuerno ni golpes rituales.** El rito, fuera del castro y sin mostrar el cuerpo. La misma sobriedad para un ladrón muerto que para uno de los nuestros (Iria §16.7, contenido). Cuánto dura el silencio de la casa lo marca la agenda (**→ Roi/Antía:** ¿cuántos días deja de trabajar la casa de un muerto?); el sonido lo sigue, no lo inventa.

### 15.8 Interfaz (capa G) y qué corta qué

- **Sin sonidos nuevos de interfaz (P846).** La tarjeta del robo se abre con el paño (`ui_pano_abrir`), las opciones con la madera y «Salir ya» o la postura con la piedra (§13.1). **El aviso lo da el mundo, no la interfaz:** nada de campanas ni tonos de alarma (P250). Si el tiempo se para porque un suceso pide respuesta (captura 80), el mundo **no se congela** como en la pausa (P254): sigue sonando la noche del aviso, con el mundo −4 dB del panel (P252), porque esa noche es la información.
- **Cambiar la postura** (78, 79): piedra al confirmar; «El castro se pone atento» sola, sin sonido de interfaz (la línea del parte basta).
- **La tarjeta del choque, las heridas y «murió de camino»:** sin sonido de interfaz al abrirse más que el paño; la de la muerte, **sin ningún sonido de interfaz**: ni el paño (P847).
- **Prioridades (sobre §7.2):** aviso de robo (cuerno, perros, ganado alborotado) = suceso, por encima de todo, y **corta** la banda sonora y la música del mundo; vuelta con un muerto = suceso, baja la capa C del entorno y corta la banda sonora del día; heridos y quien cura = capa D normal, solo de cerca; la noche en Atentos = capas de siempre (no compite).
- **Con el tiempo acelerado:** el aviso de noche corta la aceleración (P776); el sonido vuelve a tiempo real y el aviso suena entero.
- **Presupuesto (P848):** noche en Atentos, ~8 voces; aviso y despertar, ~22 (E 6, D 8, C 2, F 1, A 3, G 2); choque en Una vida, 22 (§15.5). Todo dentro de las 48. **Memoria:** unos 25 sonidos nuevos con 3–5 variantes, unos 6–8 MB comprimidos (cortos en memoria; la vaca que llama y el lecho del encierro, de los ya previstos).

### 15.9 Qué hay y qué falta (fuentes en `docs/audio/fuentes.md` §7)

| Sonido | Estado |
|---|---|
| Perro, cárabo, viento, río, fuego, pasos en barro, murmullo sin palabras, vaca (pequeña, +1,5 semitonos) | Ya en la biblioteca (CC0) |
| Pezuñas de vacuno arreado | 438152 (CC0), solo 47–56 s (sin tonos, por análisis); **escucharla entera antes del juego**: la ficha dice «whistling and calls» |
| Carrera en barro | 770097 (CC0, nuevo) |
| Cuerno de aviso | 835316 (CC0), marcador, como el de la asamblea (§13.2) |
| Golpe de vara (madera contra madera) | 574444 (CC0, candidato, sin usar) |
| Respiración de esfuerzo | 321669 (CC0, candidato) y 512741 (ya en §6 de fuentes) |
| Ganado de noche en el encierro (rumia, resoplidos), vaca que llama sola, gritos sin palabras al aire libre, cuenco de cerámica con agua, lino que se rasga, golpes en una *caetra*, quejido corto, llanto contenido | **Faltan**: grabación propia (`tareas-pc.md` §6). No he encontrado CC0 de llanto contenido que no suene a actuación |

**Crítica de la muestra (v1):** las pezuñas salen de un solo trozo de 9 s y se nota en el arreo; el murmullo es de interior; el cuerno, de sala; el castro que despierta suena a pocas personas (dos carreras repetidas con otro corte). El paso de la noche al alba es un corte a negro de 3 s, que en el juego será el avance del tiempo. Rango de sonoridad 21 LU, **a propósito** (la noche casi muda frente al aviso), pero habrá que comprobar en Unreal que la noche no queda por debajo del ruido de una habitación normal.

### 15.10 Revisión de Iria (18-12): apto con cambios menores, sin veto

- **Cuerno como aviso de robo:** [RECONSTRUCCIÓN], vale (regla 6). La grabación sigue siendo marcador (§13.2).
- ***Caetra*:** su forma y tamaño son de Estrabón (III 3, 6, para los lusitanos: escudo pequeño de dos pies, cóncavo, colgado con correas) y de las estatuas de guerreros, [CONSENSO] en la iconografía y [DEBATIDO] en la fecha. **El material no lo da ninguna fuente que haya leído:** madera forrada de cuero, sin umbo ni refuerzo de metal, es [RECONSTRUCCIÓN] de la biblia (`indumentaria-y-aspecto.md`, punto 3 de las preguntas). Para el sonido da igual elegir: golpe sordo de madera y cuero, sin resonancia metálica. Golpearla como amenaza: [RECONSTRUCCIÓN] (§15.5).
- **Sin espadas, honda ni arco:** correcto (regla 4). El puñal casi no se oye: sin roce de vaina metálica ni choques.
- **Quien cura:** el cuenco de cerámica hecha a mano es [CONSENSO] (`oficios-y-artesania.md`); el lino, Plinio ([CONSENSO] sobre el texto, ya en la biblia); lavar, comprimir y vendar con lino o lana, [RECONSTRUCCIÓN] (`salud-…` §5). Rasgar el paño vale: mejor un paño viejo que una pieza nueva, porque el tejido costaba mucho trabajo.
- **Duelo:** coincide con §12. Un solo cambio: «una mujer de la casa que llora» pasa a «alguien de la casa», porque asignar el llanto a las mujeres es justo el gesto de las plañideras que dejamos fuera y no tiene fuente aquí.
- **Para Uxía (mezcla):** la muestra no necesita cambios. Cuando haya grabación propia de los golpes en la *caetra*, que sea madera con cuero (nada de escudos de metal de bancos de sonidos medievales).

## 16. El monte y la quema (M1; Uxía, 18-12)

Encargo de Breogán sobre [`monte.md`](monte.md) §10 (en main 93ee442, con la revisión de Iria en §10.11). No toco el §10: el sonido **lee** lo que el núcleo ya da (etapa de cada trozo, sendas, sucesos 80–85, `DayWeather::wind`) y no pide nada nuevo. Provisionales de sonido **P870–P878** (`provisionales.md`). Niveles, distancias y tiempos son **[ingeniería]**. Plantas y aves, las de la biblia: tojo, brezo, retama, zarza y helecho (`paleoambiente.md` §2.5.5; en castellano, nunca «toxo» ni «xesta»), y las aves de §4.3.

**Muestra:** [`docs/audio/castrolandin-monte-quema.ogg`](../audio/castrolandin-monte-quema.ogg) (84 s): la mañana del cortafuegos con hoz, la quema de la tarde que se lleva bien, el viento que cambia y el fuego que salta al trozo de al lado, y el monte quemado al día siguiente. Guion en `docs/audio/README.md`; crítica en §16.9. **No la he escuchado**: la he medido.

### 16.1 Reglas de esta línea

1. **El sonido no sabe más que el castro (P870).** Una quema que se va a escapar suena igual que una que no, hasta el momento del escape: nada de rachas, crujidos ni silencios que lo anuncien. El núcleo decide el escape al final del día (§10.6). La presentación elige el momento en el último tercio de la tarde con la semilla y el día, sin tocar la simulación (como P173 y la hora del robo, §15.1).
2. **El viento suena solo si el día lo tiene (P871).** Con `DayWeather::wind`, el lecho es de viento toda la jornada, y el escape llega con una racha. Sin viento, el escape es **una lengua de fuego que salta la faja**: el fuego crece de golpe y cambian las voces, pero no hay rachas inventadas. La víspera con viento la dice el parte; si acaso, se levanta algo de aire al anochecer de ese día, porque es lo que la gente lee en el cielo («Mañana viene viento»).
3. **Nada de música dramática (P873).** Quemar es una faena del año, no una batalla: la banda sonora sigue con su nivel de día de trabajo y sin tema propio. El escape y el tejado la **callan** (fundido de 1 s) hasta que se cierra la tarjeta. Si no hay muerte, no se calla todo el día (§15.1 regla 5). Dentro del mundo no hay música ni cantos en la quema: es trabajo de vigilar.
4. **Herramientas de la época (P872).** Para rozar, **hoz o podadera de hierro**, [RECONSTRUCCIÓN] (`trabajo-tiempos-y-rendimientos.md` §6: «hacha, azuela, hoz o podón y escoplo de hierro son verosímiles en el Hierro II»; la senda «se reabre con una hoz o una podadera», `paleoambiente.md` §2.5.2). El hacha, solo para un tocón o una mata vieja de tronco grueso. **Nada de guadaña, sierra ni rastrillo de metal**: el tojo pincha, así que lo cortado se sujeta y se aparta con un palo ahorquillado o con la mano protegida, nunca a mano desnuda [RECONSTRUCCIÓN]. Para apagar los bordes, **ramas verdes** con las que se golpea la llama, y tierra echada con una pala de madera (§16.4) [RECONSTRUCCIÓN], porque no hay otra herramienta con base (Iria, §16.10).
5. **Sin gore sonoro** (P841): en el tejado que arde nadie muere (§10.6, P826), así que no hay gritos de dolor; solo prisa, llamadas y un niño que llora.

### 16.2 El monte que se cierra con los años (P874)

El lecho de cada sitio de monte se mezcla según la **etapa de sus trozos** (la media ponderada por superficie, leída de la vista del monte) y la estación. Es un cambio lento, de años: nadie debe notarlo de un día para otro, pero quien vuelva a una braña tras cinco años sin pastarla tiene que oír otro sitio.

| Etapa del trozo | Viento | Aves y bichos (§4.3) | Pasos y ganado |
|---|---|---|---|
| **0–1 · pasto o hierba** | Siseo fino y bajo sobre la hierba; en otoño, el **helecho** seco de los bordes que cascabelea | **Alondra o totovía** (canto en vuelo, de febrero a julio), tarabilla, perdiz roja; cernícalo y busardo que cazan; grillo de campo en verano | Pasos limpios en hierba (mojados de rocío al alba); el ganado pasta cerca: bocados, rumia, pezuñas |
| **2 · el tojo entra** | Igual, con un roce más seco por encima (matas de tojo y brezo hasta la rodilla) | Menos alondra; más **tarabilla** (su «tsak-tsak» desde lo alto de una mata) y **curruca rabilarga** en el brezo | Pasos que rozan matas; el ganado algo más lejos y más disperso |
| **3 · matorral cerrado** | Roce áspero y denso de 1–2 m de matorral, sin siseo de hierba; en las rachas, un crujido de tallos | Sin alondra. Curruca rabilarga, tarabilla, **chochín** dentro del matorral; perdiz que arranca a volar; abejas en el brezo florido (finales de verano) y en el tojo en flor los días templados de invierno | Pasos que se abren paso: tallos que se doblan y chascan, espinas que **arañan la lana** de la ropa; poco ganado y, si lo hay, cabras |
| **4 · asoman abedules** | Por encima del matorral, hojas de abedul (más agudo y vivo que el roble) | Entran las del bosque: petirrojo, mirlo, carbonero, pinzón | Como en la etapa 3 |

- **Las sendas** (§10.5) suenan solo de cerca (Calle o modo persona, §14): *abierta*, pasos limpios; *estrecha*, hierba que roza las piernas; *tapada de hierba*, pasos que sisean en hierba alta y mojada; *cerrada*, pasos que se paran, ramas que se apartan, el tojo que araña y, de vez en cuando, un golpe de hoz para pasar.
- **Lejos** (franjas 3–4 de §14), el monte es un lecho por sitio: la etapa cambia solo el filtro del viento (más grave y más denso cuanto más cerrado) y la proporción de aves.
- **El suelo pobre** (suceso 85): el trozo se queda en brezal bajo, así que suena como la etapa 2 sin ganado. No tiene sonido propio.

### 16.3 La roza y el cortafuegos (`rozar`, actividad 14)

| Código (n.º) | Lugar | Qué suena | Ritmo y variantes | Herramienta: base |
|---|---|---|---|---|
| `rozar` (14) | el sitio del campo, de la senda o de la faja | **Hoz o podadera** contra tallo leñoso: un golpe corto y seco, el chasquido del tallo de tojo o de brezo, el siseo de la mata que cae; lo cortado se arrastra con un palo ahorquillado y se echa al montón (roce de ramas, un golpe blando). Resoplidos de esfuerzo, alguna tos. Para un tocón, el hacha | Un golpe cada 1,2–2,6 s por persona, en rachas de 4–8 y pausa para apartar lo cortado. El ritmo baja con el `work_factor` (cansancio y hambre), como en §5. Con la helada de la mañana, los tallos chascan más | P872 · `trabajo-tiempos…` §6 |
| `quemar` (15) | el trozo | Mañana: la faja, igual que `rozar`. Tarde: §16.4 | — | — |

- **El cortafuegos** es la misma roza, a 4–8 personas en línea: los golpes se solapan sin compás (no es un canto de trabajo) y se oyen voces cortas sin palabras para alinearse. En boca de la gente, «la faja rozada» (§10.11 punto 6); el sonido no necesita nombre.
- **Acabar de rozar** (suceso 83) no tiene sonido de «hecho»: los últimos golpes, voces más sueltas y pasos que se van.

### 16.4 La quema de invierno: el fuego que se lleva bien

Por la tarde, en febrero o marzo, con el lecho de finales de invierno: viento flojo o nada (sin viento, si es un día bueno), el río abajo, petirrojo y mirlo que ya cantan en el bosque cercano, la tarabilla y alguna corneja.

- **Prender:** varias personas encienden a la vez a lo largo de la faja: un crepitar pequeño que se repite en varios puntos y luego se junta. **Con qué:** brasas del hogar traídas de casa en una vasija de barro, y con ellas se prenden haces de **brezo seco o de paja** que se llevan a lo largo del borde (Iria, §16.10) [RECONSTRUCCIÓN]. Suena: el roce del haz, un soplido sobre la brasa, el primer chisporroteo del brezo seco. El gesto puede ir en cámara.
- **El fuego que se lleva bien:** un frente que se aleja de la faja. Suena como una **fuente alargada** (3–4 emisores a lo largo del frente, que siguen al frente visual de Xoán): un rumor grave y continuo, y encima un crepitar denso y seco. El tojo **chisporrotea** más que el brezo, con estallidos cortos. Cuanto más cerrado el trozo, más fuerte y grave (combustible de §10.6: etapa 3 = 1,5).
- **El humo** no suena. Lo que sí suena son las **toses** de quien queda a sotavento y algún carraspeo.
- **La gente vigilando:** 4–8 personas en la faja (la cuadrilla de §10.6). Pasos cortos de un lado a otro, voces bajas y tranquilas sin palabras (§6), alguna llamada para señalar un punto. Cuando una lengua de fuego se acerca a la faja, **golpes de rama verde** contra la llama y el suelo: un zumbido de la rama y un golpe blando, en tandas de 2–4. Con menos de 4 personas (×2 de riesgo en §10.6), los golpes son más seguidos y las voces más altas: que se oiga que van justos.
- **Animales:** el ganado no está (se aparta antes). Busardos y cornejas acuden al borde del humo a por lo que huye (insectos, ratones): reclamos de busardo encima del frente, [RECONSTRUCCIÓN] por la ecología actual de las quemas. Algún pájaro que arranca de las matas delante del fuego.
- **«No prendió»** (suceso 80, el monte estaba mojado): el crepitar empieza, chisporrotea, humea y se apaga. Toses, soplidos, voces de fastidio y pasos que se van temprano. Es la única quema que acaba antes.
- **Al anochecer de una quema normal:** el frente ya es un borde de brasas que crepita bajo. Dos o tres personas se quedan mirando un rato, y luego vuelven a casa con pasos cansados.

### 16.5 El viento que cambia y el fuego que se escapa (suceso 81)

- **Con viento** (regla 2): sube una racha del lado del viento, el rumor del fuego **se duplica** y **gira** hacia el nodo al que salta: el trozo vecino, un campo o el lado del castro (panorámica con la dirección real del nodo). El crepitar se vuelve un rugido sostenido, y vuelan chispas: chasquidos sueltos lejos del frente. **Sin viento**, el fuego crece igual, pero sin racha.
- **La gente:** las voces suben y se aceleran (llamadas sin palabras, de un lado a otro), carreras por el borde, golpes de rama a la vez en varios puntos. Nadie se queda a pelear con el fuego que ya ha saltado: las voces se van con él.
- **Según a dónde salta** (§10.6, P826):
  - **trozo vuestro o bosque:** el fuego se aleja en esa dirección y se pierde en la distancia, perdiendo agudos, durante 1–2 minutos. En el bosque, más grave (madera gruesa) y con algún crujido de rama que cae;
  - **campo de otra casa** (cereal verde de febrero, que solo se chamusca: Iria §10.11 punto 2): un fuego **corto y bajo** que sisea en lo verde y se apaga solo, con la voz de alguien de esa casa que llega corriendo. No ruge: lo verde no arde así;
  - **vecino:** el fuego se va hacia su lado y se pierde. No suena nada del otro castro: está a más de 1 km (§7.1);
  - **tejado:** §16.6.
- **La segunda vuelta** (×0,5 desde cada nodo prendido) es el mismo sonido, más lejos y más tarde. No se repite el pico.

### 16.6 El tejado que arde (P876)

Solo si el oyente está en el castro o cerca (§14); desde la quema, se oyen voces del castro, lejanas y altas.

- **La chispa:** nada, el primer momento no se oye. Luego, un **siseo seco que crece** en la paja de cereal de la cubierta (el sonido más agudo y rápido de toda la línea, porque la paja seca arde muy deprisa) y un rugido corto, de 20–40 s, con estallidos.
- **La casa sale:** puerta, pasos rápidos, alguien que saca cosas (cuencos, una manta, una vasija que se arrastra), **un niño que llora** y alguien que lo calma, el perro que ladra. Los de las casas de al lado llegan corriendo, con voces altas sin palabras. **Nadie grita de dolor** (nadie muere, §10.6).
- **¿Se intenta apagar?** La casa que arde, no: con una cubierta de paja seca no da tiempo. Lo que se hace es **salvar lo de dentro** y **proteger las casas de al lado**: tirar abajo con palos y varas la paja que cae fuera, pisar y golpear con ramas las pavesas que caen en las otras cubiertas y, si hay agua a mano, echar alguna vasija sobre ellas (Iria, §16.10) [RECONSTRUCCIÓN] sin fuente; el agua es poca, porque las casas no tienen depósito. Suena: golpes de palo en paja, chapoteo de alguna vasija vaciada, voces que avisan de las chispas.
- **La cubierta cae:** un golpe blando y grave de paja y varas que se hunden dentro de la casa de piedra, una nube de chispas (crepitar alto un momento) y, después, un crepitar bajo dentro de las paredes durante horas. Los muros de piedra no suenan.
- **Esa noche:** la casa sin techo, vacía (la familia duerme con parientes, según la agenda); quien pase cerca oye el viento entrar por arriba y las brasas. Al día siguiente, el olor no suena: silencio y, si llueve, la lluvia cayendo **dentro** de las paredes, directa al suelo, sin el tamborileo amortiguado de la paja (§3.1).

### 16.7 El monte quemado al día siguiente y el pasto que rebrota (P875)

- **El primer día, el monte negro:** el sonido de un sitio vacío. **No hay roce de matas** (ya no están): el viento solo da un soplo grave sobre suelo desnudo y algún silbido en los tallos quemados que quedan de pie. Brasas que crepitan aquí y allá en tocones y raíces (solo el primer día). Cornejas y cuervos que bajan a buscar, y la tarabilla posada en un tallo negro. Pasos que **crujen** en ceniza y tallo quemado (más secos que en la hierba), si alguien va a mirar. Sin voces: nadie trabaja ahí.
- **Los 20 días de negro** (§10.6, `burnt_day`): igual, sin brasas. Con lluvia, la lluvia cae **sobre suelo desnudo** (golpeteo más duro y seco, sin hojas que lo frenen) y en las laderas se oye correr el agua por los surcos (escorrentía turbia; lo que acaba en el suelo pobre del suceso 85).
- **Desde el día 20, el pasto rebrota:** la hierba tierna no suena, pero se oye lo que trae: **el ganado vuelve** y se queda más rato (bocados, rumia, pezuñas, mugidos tranquilos), con el pastor y su perro cerca. En primavera vuelven las alondras o la totovía al terreno abierto y, en verano, los grillos. Es el sonido de la etapa 0 de §16.2 con más ganado, hasta el 30 de septiembre (el pasto ×1,5).
- **Los vecinos queman** (suceso 84; «se ve el humo desde aquí»): **sin sonido**. Están a más de 1 km y el humo no suena.

### 16.8 Interfaz (capa G), qué corta qué y presupuesto (P877, P878)

- **Sin sonidos nuevos de interfaz (P878).** `monte`, `quemar`, `no-quemar` y la tarjeta de la quema usan el juego de §13.1: el paño al abrir, la madera en las opciones y la piedra al confirmar «quemar». La víspera con viento y el escape cortan el tiempo (§10.8) **sin sonido propio**. Si el tiempo se para en el escape, el mundo **no se congela** (P254): sigue sonando el fuego, con el mundo a −4 dB del panel (P252), como el aviso de robo (§15.8).
- **Con el tiempo acelerado:** la quema que se lleva bien no corta (es faena); el escape corta la aceleración y suena entero.
- **Prioridades** (sobre §7.2): el escape y el tejado son **suceso** (por encima de todo; callan la banda sonora); la quema normal es capa C, con el frente como una sola fuente de prioridad alta; el monte que se cierra es capa A (lecho).
- **Presupuesto (P877):** la quema normal, unas **18 voces** (frente de fuego 4, cuadrilla D 6, golpes y roza C 4, A 2, E 2); el escape, unas **24** (frente 6, D 8, C 4, A 3, E 1, G 2); el tejado, a la vez que el escape si coinciden, **+6** (cubierta 2, casa que sale 4), lo que da 30 de las 48. **Memoria:** unos 20 sonidos nuevos con 3–5 variantes, 5–7 MB comprimidos; el frente del fuego son lazos largos de 20–30 s en streaming, no en memoria.
- **En Unreal** (para Antía y la sesión del PC): el frente es un *spline* de emisores que sigue el efecto visual de Xoán. El sonido no calcula por dónde va el fuego: lo lee de lo que pinta el visual, y este, de los sucesos 80 y 81.

### 16.9 Qué hay y qué falta (fuentes en `docs/audio/fuentes.md` §8)

| Sonido | Estado |
|---|---|
| Viento, río, cornejas, pasos, carreras en barro, murmullo sin palabras | Ya en la biblioteca (CC0) |
| Fuego de matorral, cerca y fuerte | 755366 (CC0, nuevo): «pine bows and old brush». **Pino**, no tojo: el crepitar se parece, pero hay que grabar tojo y brezo de verdad |
| Rumor grave de fuego en matas | 564621 (CC0, nuevo), lazo de 11 s con un chasquido a 8,7 s (domado en la mezcla) |
| Hoz en hierba y matas | 705228 (CC0, nuevo), 6,4 s: «knife and sickle» en **hierba**, no en tojo; marcador |
| Rama que se agita (golpes al fuego) | 254866 (CC0, nuevo): una ramita, no una rama verde contra el suelo; marcador |
| Tarabilla | 850408 (CC0, nuevo; Morbihan, Bretaña; una sola especie de cerca) |
| Alondra | 387426 (CC0, candidato, sin usar; dunas de Dinamarca) |
| Prender: roce del haz, soplido, brezo que prende (v2) | 770112 (helechos), 432170 (soplos de boca), 483309 (astillas que prenden), todos CC0: marcadores |
| Tierra echada sobre brasas (v2) | 384362 (CC0): solo las caídas de tierra en un hoyo; la pala de la grabación será de metal y su raspado no se usa |
| Tejado que arde, palos en la paja, vasija vaciada, voces de aviso (v2) | 846861 (CC0, «Hay or Straw Roof on Fire», muy baja y con retumbo: paso alto), 319208 (palo en hierba alta seca), 763461 (agua sobre césped), 454062 (críos lejos, filtrados y ralentizados: sin palabras) |
| Tojo y brezo que arden, golpes de rama verde, hoz o podadera en tojo, pasos en ceniza, paja de cubierta que arde y cae, curruca rabilarga; tierra con pala de madera sobre brasas, soplido sobre la brasa en una vasija, palo contra paja de cubierta, agua de vasija de barro sobre paja, voces de aviso adultas | **Faltan**: grabación propia (`tareas-pc.md` §6). Para la paja, una quema controlada de un haz de paja larga, y nunca un incendio de casa grabado de la tele |

**Crítica de la muestra:** el fuego es de pino y suena algo más «resinoso» y agudo que un tojal. La hoz es de hierba, así que falta el chasquido leñoso. Los golpes de rama son un zumbido de ramita sin el golpe blando contra el suelo. La gente vigilando suena a pocas personas: sale del mismo murmullo de interior filtrado que en §15. El paso de la mañana a la tarde es un fundido de 2 s y el de la tarde al día siguiente, un corte a negro: en el juego será el avance del tiempo. Rango de sonoridad 17 LU, a propósito (el monte quemado casi vacío frente al escape).

**Muestra v2 (18-12, tras §16.10):** 106 s, −19,9 LUFS, pico real −1,7 dBFS, 16 LU; **no la he escuchado**. Añade el gesto de prender (tres personas a lo largo de la faja), tierra echada sobre las brasas entre los golpes de rama (dos en la quema y una en el escape) y 20 s del tejado que arde en el castro: la paja que sisea y ruge delante a la derecha, los vecinos que golpean con palos la cubierta de al lado y le echan dos vasijas de agua, voces de aviso lejanas y carreras; nadie apaga la casa que arde. Crítica: la tierra casi se pierde bajo el fuego en el escape (es lo esperable, pero en el juego conviene darle prioridad cuando la cámara esté cerca); el soplido es de soplar polvo, más corto y seco que el de quien aviva una brasa; las voces de aviso salen de críos jugando, filtrados y más lentos: se nota que no avisan de nada si se escucha con atención. Todo marcador hasta grabar.

### 16.10 Para Iria (revisión)

1. **Hoz o podón para rozar el tojo** y el hacha solo para tocones: ¿vale (P872)? ¿Hay base para un podón con forma de gancho en el Hierro del Noroeste, o mejor solo «hoz»?
2. **Golpear la llama con ramas verdes** para apagar los bordes: [RECONSTRUCCIÓN] por sentido común, sin herramienta con base. ¿Vale?
3. **Con qué se prende:** ¿brasa del hogar en una vasija, tea de madera resinosa, haz de paja? ¿O mejor dejar el gesto fuera de cámara?
4. **El tejado que arde:** ¿se intentaba apagar (agua de las vasijas, tirar la paja abajo con palos) o se apartaba y se dejaba arder? ¿La cubierta es de paja de cereal, de retama o de las dos (`arquitectura-y-yacimientos.md` dice «cubierta cónica vegetal»)? El sonido cambia poco, pero cambia.
5. **Aves del monte por etapa** (§16.2): la alondra o totovía en lo abierto, la tarabilla y la curruca rabilarga en el matorral, el chochín dentro y los busardos en el borde del humo, todas de la lista de §4.3. ¿Alguna sobra en el Hierro?

**Respuestas de Iria (revisión, 18-12-2026). Apto con cambios, sin veto; los textos de §16.1, §16.3, §16.4 y §16.6 ya están corregidos.**

1. **Hoz o podadera, sí; «podón», no.** La biblia tiene «hoces, podaderas, hachas» de hierro forjado en el Hierro II como [RECONSTRUCCIÓN] (`economia-dieta-y-calendario.md`, tabla de herramientas; `trabajo-tiempos-y-rendimientos.md` §6) y una hoz de Torroso del s. VII a. C. (De la Peña 1992). Un podón de gancho pesado del Hierro del Noroeste no lo he visto publicado [SIN VERIFICAR]: mejor decir **hoz o podadera** y que el sonido no dependa de la forma. El hacha, solo para tocones o matas gruesas, vale. Añadido: el tojo se sujeta con un palo ahorquillado, no a mano.
2. **Ramas verdes, vale** como [RECONSTRUCCIÓN] por sentido común (es lo que se usa hoy en las quemas de monte, sin fuente antigua). Añado **tierra echada con pala de madera** (la pala de madera sí está en la lista de §6 de `trabajo-tiempos…`). **Para Uxía (mezcla):** un sonido de tierra lanzada sobre brasas, de vez en cuando, entre los golpes de rama.
3. **Con qué se prende:** brasas del hogar en una vasija y haces de **brezo seco o paja**. Base: el fuego de casa se guardaba bajo la ceniza (`trabajo-tiempos…` §10.4, [RECONSTRUCCIÓN]) y en la etnografía atlántica se enciende con brezo seco o paja (Zapata y Peña-Chocarro 2003, *Zainak* 22, citado en `trabajo-tiempos…` §5.1). No hace falta sacar fuego de nuevo en el monte. **Para Uxía:** el gesto puede salir en cámara; falta grabar el soplido sobre la brasa y el brezo seco que prende.
4. **El tejado:** no se intenta apagar la casa que arde; se salvan las cosas y se protegen las cubiertas vecinas (palos, ramas y alguna vasija de agua), [RECONSTRUCCIÓN] sin fuente. **La cubierta:** la biblia da paja de trigo o cebada, junco, retama o brezo, todo [RECONSTRUCCIÓN] (`arquitectura-y-yacimientos.md` §5). Para Castrolandín, **paja de cereal** por defecto (el sonido de la muestra), y la retama como variante posible, no segura. La paja de mijo no sirve para cubrir. **Para Uxía (mezcla):** cambiar «la gente aparta, sin agua» por golpes de palo en paja, alguna vasija vaciada y voces de aviso sobre las otras casas.
5. **Aves:** ninguna sobra; todas son de la lista de §4.3 y su reparto por etapas es coherente (alondra y totovía en lo abierto; tarabilla y curruca rabilarga en el matorral; chochín dentro; petirrojo, mirlo, carbonero y pinzón con los abedules). Como toda la lista, es [RECONSTRUCCIÓN] con la avifauna actual: no hay restos de aves publicados en los castros. Los busardos en el borde del humo valen con la misma marca. Ojo solo con las grabaciones: tarabilla de Bretaña y alondra de Dinamarca valen si son una sola especie identificada (regla de §4.3).
6. **Lo demás:** sin anacronismos. Lana en la ropa, perro, vasijas, cuencos y manta, bien. El cereal verde de febrero que solo se chamusca coincide con §10.11 punto 2. «Tojo», «brezo», «retama», sin «toxo» ni «xesta», bien.

## 17. U1a de la demo de Unreal: el primer vuelo con el tiempo del núcleo (Uxía, 19-12-2026)

Para la parada U1a (`demo-unreal.md` §3 y §4.7): que el vuelo sobre Castrolandín no sea mudo. Solo la capa A (lechos, §2) y los sucesos del tiempo (capa B), **sin posición**; las fuentes con sitio llegan en U2. Mezcla en `docs/audio/mezcla_u1a.py` y `render_u1a.sh`; archivos en `docs/audio/u1a/`; licencias en `docs/licencias.md`.

### 17.1 Qué hay

| Archivo | Qué es | Fuentes (Freesound) | Nivel |
|---|---|---|---|
| `lecho_calma` (120 s, bucle) | Día seco sin viento: hojas que apenas se mueven y el Gallo abajo en el valle, sin agudos | 276294, 446019 | −30 LUFS |
| `lecho_viento` (120 s, bucle) | Día de viento (`DayWeather::wind`): rachas en el matorral y los robles, el río tapado | 656680, 276294, 446019 | −23 LUFS |
| `lecho_orballo` (120 s, bucle) | Llovizna: siseo fino, goteo de las hojas, el río aún se oye | **28136 (CC BY 4.0)**, 459983, 446019, 276294 | −27 LUFS |
| `lecho_lluvia` (120 s, bucle) | Lluvia fuerte en un bosque; con `lecho_viento` encima es el temporal | 651189, 446019 (antes 26220: §17.7) | −22 LUFS |
| `trueno_1`…`3` (14–28 s) | Trueno que rueda, a tres distancias | 778374 | −24 LUFS |
| `petirrojo_1`…`3` (2–3 s) | Petirrojo de día, lejos (todo el año: §4.3); la corneja, retirada hasta tener una grabación identificada (§17.7) | 418425 | −30 LUFS |
| `carabo_1`…`2` (2 s) | Cárabo de noche, en el robledal | 688869 | −30 LUFS |

Todo grabado (CC0 salvo 28136), sin síntesis (0040 §5). Bucles sin costura (cruce de 6 s a potencia constante, comprobado: el salto de la vuelta queda por debajo del 99,9 % de los saltos normales del archivo), sin saturación ni NaN, pico real ≤ −7,8 dBTP en los lechos. Los truenos de fondo de 28136 se quitan (tramo y filtro), para que el único trueno sea el suelto. Ogg Vorbis q3, 6,8 MB en total (4 lechos y 8 sueltos).

**Provisional y dicho así:** son **vistas previas de 128 kb/s** (los originales necesitan la cuenta del director, `tareas-pc.md` §6; para U1a valen); **un solo lecho por estado**, igual en todas las estaciones (la primavera y las estaciones llegan en U5, §4.7); el río es el mismo en todos; **no hay niebla, helada ni calor** propios (suenan como calma) **no hay lluvia sobre paja** (no hay grabación libre, §4.7), y **no cruza «suelo» y «altura»** con la altura de la cámara (§14.6): el lecho está mezclado para la cámara de inicio de `Primera` (unos 40 m sobre el suelo, a 200 m de la croa, franja Castro); el cruce llega en U2 con el oyente entre cámara y foco.

### 17.2 Niveles

Los archivos ya llevan su nivel relativo, así que el juego los toca a volumen 1 y solo funde. La calma es baja a propósito (el silencio de fondo de §3.1); la lluvia y el viento tapan (§7.1). El temporal (lluvia + viento) queda hacia −19,5 LUFS.

### 17.3 Del tiempo del núcleo a los lechos (provisionales U1a-1 a U1a-4 = P1053–P1056)

- **U1a-1 · Qué lluvia manda:** la de la franja que se ve (`rain[mañana, tarde, velada, noche]` de `DayWeather`, con los minutos de cada franja de `SlotMinutes`).
- **U1a-2 · Tabla:** seco sin viento → calma; seco con viento → viento; orballo → orballo (+ viento a −6 dB si hay viento); lluvia → lluvia (+ viento a −6 dB); temporal (`kStorm`) → lluvia + viento, haya o no viento. La tabla está en `tools/unreal/sonido_primera.py` (`BED_GAINS`), la misma para la orden del PC y para el componente.
- **U1a-3 · Fundidos:** 10 s entre estados, a potencia constante; si la franja siguiente trae lluvia, el cambio empieza 30 s antes (las aves callan antes, §3.1). A ×2–×3 el lecho no se acelera (P1036).
- **U1a-4 · Sueltos:** petirrojo cada 20–60 s, de día y sin lluvia ni viento (con orballo, a la mitad; la corneja, cada 40–120 s, cuando vuelva, §17.7); cárabo cada 60–180 s en la velada y la noche, en calma; trueno cada 20–90 s solo con `kStorm`, nunca dos seguidos iguales. Cada uno con su lado al azar (−0,7 a 0,7) y ±3 dB. Son 2 voces de la capa B (§7.2), más las 2–4 de los lechos en el fundido.

### 17.4 Lo que necesita Unreal para seguir el tiempo (para Antía, U1)

Hoy la interfaz C **no da el tiempo** (ni `c_api.h` ni `c_frontend.h`): solo la fecha, las personas, la agenda y las obras. El núcleo lo tiene en `NeedsSystem::weather_today` y `weather_tomorrow` (función pura del año, sin estado). Es parte del bloque 1 de `demo-unreal.md` §5.1. Propuesta, sin programar:

```c
#define GALSIM_RAIN_DRY 0u
#define GALSIM_RAIN_DRIZZLE 1u
#define GALSIM_RAIN_RAIN 2u
#define GALSIM_RAIN_STORM 3u
#define GALSIM_PERIOD_NIGHT 3u   /* rain[0..2] = GALSIM_SLOT_..., rain[3] = night */

typedef struct galsim_weather {
    uint8_t rain[4];     /* GALSIM_RAIN_... of each period */
    uint8_t frost;       /* 1 = frost at dawn */
    uint8_t heat;        /* 1 = hot afternoon */
    uint8_t wind;        /* 1 = windy day */
    uint8_t reserved;    /* 0: no padding (memcmp in c_frontend_sequence) */
    int32_t streak;      /* days in a row with rain, this one included */
    int32_t dry_run;     /* days in a row without rain, this one included */
} galsim_weather;

/* day 0 = today, 1 = tomorrow (what the text already knows); returns 1, or 0 for worlds without
 * the castro systems or a NULL argument (out untouched). */
int galsim_world_weather(const galsim_world* world, uint32_t day, galsim_weather* out);
```

- En la foto del día (`FGalSimSnapshot`), `Weather` y `WeatherTomorrow`, leídos por el hilo `FGalSimWorker` en la secuencia de `c_frontend.h` (y su prueba `c_frontend_sequence`).
- Un componente del juego (`ULethesAmbience`, o en el `GalSimTestActor` mientras no haya otro) que, con cada foto nueva y la hora de la presentación, elige el estado con la tabla de 17.3, funde los cuatro AmbientSound del nivel (`Lethes_lecho_*`, `AdjustVolume(10 s, ganancia)`) y lanza los sueltos de `/Game/Sonido/U1a` con sus esperas. Unas 60–80 líneas; nada de esto toca el núcleo en el fotograma (0041).
- La niebla, la helada y el calor quedan en la estructura para el cielo de Xoán y para el sonido de U5.

### 17.5 Para Iria (revisión)

1. **Fauna:** petirrojo y corneja de día, cárabo de noche, todo el año. ¿Vale la corneja (*Corvus corone*) como ave de fondo del valle en el Hierro? Las tres están en §4.3 y ya pasaron tu revisión en otras muestras.
2. **Lo que no suena a propósito:** ni gente, ni ganado, ni perro, ni hogar en U1a (llegan con su sitio en U2): el castro se oye vacío. ¿Te parece aceptable para un primer vuelo o prefieres un murmullo lejano sin palabras (465699, ya revisado)?
3. **El río:** el Gallo con el caudal de una grabación de hoy (446019). ¿Algo que objetar a un río de valle con ese caudal en el 300 a. C.?

### 17.6 Revisión de Iria (19-12-2026): apto para `main`, sin veto, con dos grabaciones por verificar antes de importarlas en Unreal

1. **Corneja: la especie vale, la grabación no está identificada.** *Corvus corone* es autóctona y común en Galicia, de valle y de campo abierto; como ave de fondo cerca del castro es la misma [RECONSTRUCCIÓN] que §4.3 (fauna actual autóctona; no hay restos de aves publicados en los castros). Pero la ficha de **56234** (Q.K., «Crows_02.wav», 2008) solo dice «crow» y «background ambiance», **sin especie ni lugar** [SIN VERIFICAR, ficha leída el 19-12]. Incumple la regla de §4.3 (grabación de una sola especie identificada): si es un cuervo americano (*C. brachyrhynchos*), su reclamo es otro y sería fauna de fuera. **Gravedad media. Corrección:** sustituirla por una corneja con especie y país en la ficha (Europa occidental; mejor la península), o que Uxía confirme el origen con el autor. Hasta entonces, `corneja_1`/`corneja_2` **no se importan** en `/Game/Sonido/U1a` (el petirrojo y el cárabo bastan para U1a).
2. **Lluvia (26220): posible sonido moderno.** La ficha dice que se grabó de noche desde una **ventana de un tercer piso**, con el **goteo del canalón** [ficha leída el 19-12]. Un canalón (metal o PVC), un tercer piso y la calle debajo son de hoy; no sé si se oyen en la mezcla. **Gravedad media. Corrección:** que Uxía escuche el lecho buscando golpes metálicos o de plástico, agua sobre asfalto o coches; si hay algo, cambiar la base por una lluvia en bosque o campo (28136 ya lo es). Mismo trato: no se importa `lecho_lluvia` hasta comprobarlo.
3. **Castro vacío en U1a: aceptable.** Es una vista provisional de un vuelo, no una afirmación histórica: nadie lo va a leer como «el castro estaba deshabitado». Prefiero el silencio a un murmullo sin sitio, que sonaría a gente flotando sobre el valle. Condición: que el códice o la nota de la demo no lo presente como el sonido del castro, y que en U2 lleguen voces, ganado, perro y hogar con su posición.
4. **Río (446019, arroyo de Duns, Escocia): vale.** No hay ningún dato del caudal del Gallo en el 300 a. C. Un arroyo de valle con cauce poco profundo y agua que corre es coherente con un río pequeño en un valle atlántico con más bosque que hoy [RECONSTRUCCIÓN]; la variación con las lluvias ya está en §3.3 (`rio_fuente`). No suena ningún azud ni molino según la ficha (Uxía, confirma al oído que tampoco hay carretera). La fauna de fondo de Escocia, si la hay, es la misma del robledal atlántico.
5. **Lo demás:** sin objeción. Trueno, viento en matorral y robles, orballo en bosque (28136, Países Bajos) y cárabo (688869) ya estaban en la biblioteca revisada. Los truenos de fondo quitados, bien. La atribución CC BY de 28136 está en `licencias.md`: bien.

**Para el códice:** nada nuevo; si sale, «Los sonidos de los animales son los de las especies autóctonas actuales [RECONSTRUCCIÓN]: no hay restos de aves publicados en los castros».

### 17.7 Respuesta de Uxía a la revisión (19-12-2026)

1. **Corneja: retirada de U1a.** Busqué en Freesound una corneja CC0 con especie y país. Ninguna vale tal cual: **181088** (cfrooos, «Kraehenruf», CC0) es una llamada limpia de cuatro notas y la ficha dice «Rabenkrähe» (*Corvus corone*), pero no da país ni lugar; **718096** (St Davids, Gales, CC0) da especie y país, pero es un griterío continuo de colonia en una catedral (sitio típico de grajillas, que no se pueden separar) con un tono de 509 Hz de fondo; **565911** (Lübeck, CC0) es una bandada de más de cien aves sobre la ciudad, sin llamadas sueltas. Así que `corneja_1` y `corneja_2` salen de `docs/audio/u1a/` (archivadas en `docs/audio/u1a-retirados/`) y `sonido_primera.py` no importa nada que empiece por `corneja_` aunque alguien lo vuelva a poner (`WITHHELD`). Vuelve cuando haya una grabación con especie y país, con tu visto bueno; **181088 es la candidata si te vale el alemán de la ficha** como indicio de lugar [SIN VERIFICAR: la ficha no lo dice]. Las muestras de antes (otoño, verano, quema, cámara) siguen usando 56234: lo apunto como pendiente para cuando se rehagan.
2. **Lluvia (26220): había rastro de la ciudad; cambiada por 651189.** Qué miré, sobre la vista previa decodificada y sobre el `lecho_lluvia.ogg` que entregué:
   - *Golpes y goteo* (envolvente de 5 ms en 1,5–8 kHz, golpes 6 dB sobre la mediana del segundo): 133 por minuto, y entre ellos un **goteo con un ritmo de unos 2,3 s** (9 coincidencias en la autocorrelación del tren de golpes, frente a 2,9 si fueran al azar) y una cola más larga que la de una gota en hojas (−7 dB a los 20–60 ms). Es lo que se espera del **canalón** que dice la ficha. No suena metálico (los golpes no tienen un tono que destaque, 12,5 dB de pico frente a 13,5 del fondo), pero el ritmo regular de un goteo fijo en una lluvia de bosque no se da.
   - *Graves* (bandas de 1 s): dos subidas de 4–6 s por debajo de 120 Hz (17–20 s y 96–101 s, hasta +17 dB) y una de 60–250 Hz a los 21–23 s (+9 dB) **sin siseo de neumático** por encima de 500 Hz. No se distingue si es un trueno lejano o un camión lejos; en el lecho quedaban a −15/−20 dB del total, en una banda que casi no se oye a este nivel, pero estaban.
   - *Asfalto o coches:* ninguna subida en 500 Hz–8 kHz de más de 4 dB en todo el archivo (un coche sobre mojado sube esas bandas 6–10 dB durante 3–8 s), ni zumbido fijo. Coches, no.
   - **Conclusión:** no hay coches, pero sí un goteo regular que encaja con el canalón y unos graves sin identificar. Por la duda, la cambio. **651189** (Borgory, «Heavy Rain … Forest Wald», **CC0**, grabada con una Zoom H5 junto a la torre Kaiserturm, Harz, Alemania, en el bosque; ficha leída el 19-12): lluvia fuerte en un bosque, sin tonos fijos, 28 golpes destacados por minuto **sin ningún ritmo** (2 coincidencias), sin subidas en las bandas medias; solo golpes de viento en el micrófono por debajo de 120 Hz (41–46 s y 56–59 s) y un golpe a los 34,5 s, que se quitan (tramos 0,5–34,2 s y 35,2–58,5 s cosidos con 2 s, y paso alto de 160 Hz). No uso 28136 para la lluvia porque ya es el orballo: los dos lechos sonarían igual. El nuevo lecho: 120 s, −22,1 LUFS, pico real −11,2 dBTP, sin NaN, y el salto de la vuelta del bucle en el percentil 74 de los saltos normales del archivo (sin costura); los graves por debajo de 120 Hz quedan a −42/−50 dB del total, 20 dB menos que antes. El de 26220 queda archivado en `docs/audio/u1a-retirados/lecho_lluvia_26220.ogg`. Las muestras de invierno y otoño siguen con 26220 (allí la lluvia se oye desde dentro de una casa), y lo reviso cuando se rehagan.
3. **Río (446019): sin carretera.** Mismo análisis sobre los 63 s: sin subidas de más de 6 dB en ninguna banda (un coche o un camión las daría), sin zumbido fijo, y los graves de 30–120 Hz 22 dB por debajo de los medios (el ruido de una carretera cercana llena justo esa zona). Lo que destaca son reclamos de aves entre 1,5 y 6 kHz (16–23 s y silbidos de 3,5 kHz cada 10 s), que los lechos ya cortan con el paso bajo de 2–3,5 kHz y bajan 14–26 dB.
4. **Lo que importa ahora `sonido_primera.py`:** 4 lechos (con la nueva lluvia) y 8 sueltos (3 truenos, 3 petirrojos, 2 cárabos). Comprobado con un `unreal` de pega: 12 archivos aunque se deje un `corneja_1.ogg` en la carpeta.


---

## 18. U3b, colocar, y U3c, el robo con pelea (demo de Unreal; Uxía, 25-12-2026)

Encargo de Breogán para dos paradas de la demo que aún no tenían sonido: **U3b · colocar** (vie 28-5-2027) y **U3c · el robo** (vie 30-7-2027) (`demo-unreal.md` §15.2). Se apoya en `construccion.md` §5.8 (colocar, palabras de Iria en §5.8.2), `conflictos.md` §17.3, §17.7 y §17.12 (el robo según la situación y la revisión de Iria) y ADR 0063 §21.2 y §21.22 (el cercado de noche, suceso 126, y `galsim_theft_case`). **No cambia nada de diseño:** el sonido lee lo que el núcleo ya da y lo que Unreal ya va a dibujar. Mis provisionales van con nombre de trabajo **U3-1 a U3-8** (Breogán les da número al integrar). Niveles, distancias y tiempos son **[ingeniería]**.

**Muestras** (medidas, **no escuchadas**; guion y crítica en `docs/audio/README.md`):
- [`docs/audio/castrolandin-colocar-sitio.ogg`](../audio/castrolandin-colocar-sitio.ogg) (58 s): pasar por encima de los sitios, uno donde no cabe, elegir dos, pintar un campo y, a la mañana siguiente, la casa que estaquilla su sitio en el mundo.
- [`docs/audio/castrolandin-cercado-robo-pelea.ogg`](../audio/castrolandin-cercado-robo-pelea.ogg) (104 s): la noche de otoño en el cercado, el ganado inquieto, la casa que sale gritando, la pelea corta a oscuras, el ganado que se espanta y huyen con parte; al alba, la partida en el rastro, el encuentro (sueltan y huyen), «Dejarlos ir» y la vuelta con las vacas.

### 18.1 Reglas de esta línea

1. **Todo §15.1 sigue valiendo:** el sonido no sabe más que el castro (un robo que nadie oye suena como una noche cualquiera), la hora del robo la elige la presentación, nada de gore sonoro (P841), solo las armas de la biblia, ninguna música dentro del mundo y la banda sonora callada desde el aviso hasta que se cierra la tarjeta.
2. **En el cercado, nadie lleva lanza ni *caetra*** (Iria, `conflictos.md` §17.12): salen de dormir con palos, piedras, un tizón del hogar o una herramienta. Suena **madera contra madera, golpes sordos y piedras**; nunca el golpe de un escudo. La lanza y la *caetra* (golpe sordo de madera y cuero, sin metal, §15.10) son de la partida que sale al camino, y solo de algunos.
3. **Voces sin palabras (0020; provisional U3-1).** Los gritos del cercado y del encuentro son exclamaciones sin palabras inteligibles: ni castellano ni ninguna lengua inventada. Las frases de Iria («¡Al cercado! ¡Se llevan las vacas!», «Al veros, sueltan el ganado…») van en el texto del parte y de las tarjetas, nunca dichas. Acuden **hombres y mujeres** de la casa (Iria, §17.12): las voces del cercado deben mezclar las dos (la muestra solo tiene hombres: falta grabarlo).
4. **El cuerno, solo si hay vigía** (U3-2). Con vigía esa noche (bit 4 del suceso 126), el vigía da los dos toques cortos de §15.2 antes de los gritos; sin vigía, el aviso es solo la casa que grita y los perros (§15.1 regla 6: «si el vigía no lleva cuerno, el aviso es solo eso»).
5. **Colocar suena a la cosa, sin tonos (P250; U3-3).** La interfaz de colocar sigue en la capa G, pero con el material de lo que se ve: el cordel y la estaca de los solares de Xoán. **El sonido no dice si un sitio es bueno, sirve o malo** (eso lo dicen el remate y la ficha, que se leen sin color, §5.8): si sonara distinto, se elegiría de oído sin leer la razón. Lo único que suena distinto es **lo imposible** (el rayado).
6. **Fauna de la estación.** El robo de la demo es de otoño (`conflictos.md` §17.7): cárabo de noche; al alba, petirrojo (canta en otoño), **sin mirlo** (canta de febrero a julio). Colocar es en mayo: mirlo y petirrojo. Ninguna gallina ni ave de fuera de la biblia (§4).

### 18.2 U3b · colocar (`construccion.md` §5.8)

| Momento | Qué suena | Capa · nivel | Notas |
|---|---|---|---|
| Sale la tarjeta «¿dónde?» (corta el tiempo una vez) | El paño (`ui_pano_abrir`) | G · −14 | El mundo sigue sonando a −4 dB (P252): mañana de mayo, la croa trabajando lejos. La banda sonora no se calla: es planear, no un suceso |
| Elegir una casa en la tarjeta | Madera (`ui_madera_elegir`) | G · −20 | Igual que cualquier opción (§13.1) |
| Pasar por encima de un sitio que **se puede** (bueno, sirve o malo; marcado o no) | Un «tic» corto del cordel que se tensa | G · −28 (−32 los no marcados) | El mismo para los tres estados (regla 5). Como mucho uno cada 150 ms: al barrer con el ratón no hace ráfaga |
| Pasar por encima de uno que **no se puede** (rayado) | Nada | — | La línea «Aquí no cabe la cabaña.» basta |
| Clic en uno que **no se puede** | Una estaca sorda que no entra (golpe apagado, sin resonancia, por debajo de 400 Hz) | G · −12 | Ni zumbido ni tono de error (P250) |
| Clic en uno que se puede: **elegido** | La estaca que entra: golpe seco de madera en tierra, cerca | G · −4 | Lo más alto de colocar: cierra la decisión. Si la tarjeta pasa a la casa siguiente, el paño 1 s después |
| No hacer nada ese día | Nada | — | Cada casa va a su primer marcado (§5.8, paso 1) |
| **Pintar** campos y pastos (mejora 6) | Un roce suave al empezar cada trazo (variantes de `ui_rueda_roce`), nunca seguido mientras se arrastra | G · −31 | Borrar, el mismo roce más grave. Confirmar, la piedra (`ui_piedra_confirmar`, −10). Pintar no lleva sonido del mundo |
| **Al día siguiente, en el mundo** (la obra se abre: suceso 18) | Los de la casa en el sitio: pasos, voces bajas sin palabras, la estaca del centro con 5–8 golpes de mazo o de tronco, el cordel que se desenrolla y se tensa alrededor, otra estaca en el borde | C · −8 (golpes), −22 (cordel) | Solo de cerca (franjas 1–2 de §14); de lejos, un golpe más en la croa trabajando. Después, los sonidos de obra de siempre (§5) |

- **Nada más en colocar:** la ayuda (`ayuda solares`) y la ficha se abren con el paño de siempre; ningún sonido por el icono de la razón.

### 18.3 U3c · la noche del robo en el cercado (`conflictos.md` §17.3.1; suceso 126)

| Momento | Qué suena | Capa | Notas |
|---|---|---|---|
| La noche, antes | Lecho de noche de otoño (viento, río, fuegos tapados tras las paredes), el cárabo, el ganado tranquilo en el cercado (pezuñas sueltas, rumia, un mugido bajo), el perro echado | A, C, E | Como §15.2. Las noches normales tienen sus sobresaltos sueltos (regla 1 de §15.1) |
| **Robo oído** (suceso 62 con «oídos») | En 5–8 s: el perro gruñe y ladra seco desde el lado por donde vienen; **el ganado inquieto** (pezuñas que se mueven a la vez, un mugido alto y cerca); **las estacas del cercado** que se mueven o caen (madera contra madera, sordo); pezuñas que empiezan a salir | E, C | El lado, el del rastro (§18.7). Con vigía: carrera del vigía y el cuerno (regla 4) |
| La casa sale | **Gritos sin palabras** de uno cerca y luego de dos o tres que acuden (tantos como `defenders`, hasta 4 voces); puertas de madera, carreras en barro, el otro perro de la casa (uno o dos por casa, nunca una jauría); **un tizón** del hogar (leño de roble o de tojo) que crepita y, al moverlo, el soplo del aire, sin «whoosh» de antorcha | D, C | **Llamadas de alarma cortas** entre ellos, de hombres y mujeres (regla 3); ningún alarido «de guerra» ni grito agudo sostenido (Iria, §18.12) |
| **Huyen sin el ganado** (126 = huyen) | Carreras que se alejan (hacia el lado del rastro, perdiendo agudos), el perro tras ellos; el ganado se calma poco a poco; voces que bajan | C, E, D | El final más común (55 %) |
| **Huyen con parte** (126 = parte) | Lo mismo, y **pezuñas que se alejan** con ellos y una vaca robada que llama desde lejos; las que quedan llaman y nadie contesta | E | Sigue la persecución de siempre (§15.3) |
| **Pelea corta y confusa** (126 = pelea; le sigue el 64 con 1 asalto) | Una ráfaga de **3–6 s**: palos que chocan, palos que cortan el aire, una o dos piedras, gritos cortos, carreras cortas; **cada herido** (sucesos 57 del asalto) es un quejido corto y **alguien que cae en la hierba**, sin golpe de carne | C 8, D 8 | Sin lanza ni *caetra* (regla 2). Fondo −6 dB |
| Quién cede (64, `yielded`) | **Ceden ellos:** sus voces y carreras se alejan, el ganado se queda. **Cedemos:** nuestras voces retroceden y **el ganado se espanta** y se va con ellos | D, E | Lo dice el 64; la presentación lo pone al final de la ráfaga |
| **El ganado se espanta** (en la pelea o al salir) | Pezuñas a la carrera que se dispersan, mugidos altos, el perro | E 6 | Las 4 especies con su voz (vaca pequeña +1,5 semitonos, §4.1) |
| Después | Respiraciones de esfuerzo, voces bajas sin palabras, el tizón, el ganado que se calma | D, C, E | Con un herido, §15.6 (quien cura) |
| **Robo no oído** | Nada: la noche suena como cualquier otra; al alba, el cercado medio vacío (§15.4) | — | Regla 1 de §15.1 |

### 18.4 U3c · la partida al alba y el encuentro (`conflictos.md` §17.3.2; sucesos 63, 120, 64)

| Momento | Qué suena | Notas |
|---|---|---|
| La partida sale al alba (63) | Pasos rápidos en hierba mojada, respiraciones, el perro que tira; pocas voces, bajas | Con el tiempo acelerado, el aviso de la parada del robo lo corta (P776) |
| **El rastro** (`galsim_theft_case::dawn`) | Rastro claro: el perro tira y gime con ganas. **Lluvia** (`GALSIM_TRAIL_RAIN`): pasos en barro, el perro olfatea, se para y gime, sin tirar. **Río** (`GALSIM_TRAIL_RIVER`): el río crece en la mezcla y el perro pierde el olor en la orilla. **Hacia varios** (`SEVERAL`): el perro duda entre dos lados | Es el sonido de las huellas que borra la lluvia: lo que ve el director en el barro, el perro lo dice al oído |
| Se acercan | **El rebaño robado se oye antes de verse:** pezuñas, mugidos, varas en la maleza | Delante, en el lado del rastro |
| **El encuentro** (120) | Todo se para 2–3 s: respiraciones, el ganado | La tarjeta se abre con el paño; el mundo **no se congela** (P254): respiraciones y ganado en bucle bajo, −4 dB |
| **Sueltan y huyen** (`kTheyDrop`) | Un grito lejos, carreras que se alejan monte arriba, pezuñas que se dispersan y se calman | El final más común (50–75 %) |
| «Dejarlos ir» (`kLetRun`) | Madera de la tarjeta; pasos hasta las vacas, una que llama y otra que contesta, voces bajas; el ganado arreado hacia casa | Lo que recoge la muestra |
| «Ir tras ellos» (`kGoAfter`) | Carrera fuerte; **no se les alcanza:** los pasos aflojan, respiraciones, nada más. **Se les alcanza:** un asalto (abajo) con ellos ya sin ganado | Resultado en el 120 (`after`) |
| **Se plantan** (`kTheyStand`) | Silencio tenso; voces bajas de los dos grupos; luego la 803: **pelear** (asaltos), **hablar** (voces de los dos lados, bajas, y un mugido), **asustar** (voces fuertes y golpes en las *caetrae* o en el suelo, §15.5), **dejarlo** (pasos que se van, el ganado que se aleja) | Como §15.5 |
| **Se reconocen** (`kTheyRecognise`) | Voces de los dos grupos que se calman; nadie levanta el palo | «Se habla» |
| **El choque** (64; en el camino) | Por asaltos (§15.5): ráfagas de 3–6 s con **astas de lanza y palos** (madera contra madera), golpes sordos en la *caetra* (madera y cuero), piedras; entre asaltos, jadeos y voces que se llaman; cada herido, un quejido corto y una caída | En U3c la pelea se ve en directo (0086, 54 a): por eso suena en El común, no solo en Una vida (cambia §15.5 para la demo; U3-4) |

### 18.5 U3c · la vuelta y lo que se sabe

- **La vuelta con el ganado:** el arreo que entra por el camino, las estacas del cercado que se abren y se cierran, la casa que sale, voces bajas; **las vacas del cercado y las que vuelven se llaman** unas a otras. La banda sonora vuelve al cerrar la tarjeta (§15.1 regla 5). Con heridos, §15.6; con un muerto, §15.7 (la banda sonora no vuelve en todo el día).
- **La vuelta sin el ganado:** pasos lentos, sin voces; la vaca que quedó en el cercado sigue llamando (§15.4).
- **La investigación** (tarjetas, fichas, huellas en el barro): sin sonidos nuevos. Las tarjetas, con el paño; una pista nueva no suena (el aviso del caso corta el tiempo con su línea, como un aviso más). Las huellas suenan solo si alguien camina por ellas (pasos en barro de siempre).

### 18.6 Qué corta qué y niveles (sobre §7.2–§7.4 y §15.8)

| Situación | Banda sonora | Resto del mundo | Interfaz |
|---|---|---|---|
| Colocar (la tarjeta, elegir, pintar) | Sigue | −4 dB con la tarjeta abierta (P252) | Capa G, niveles de §18.2 |
| La casa estaquilla su sitio | Sigue | Normal | — |
| Robo oído hasta que se cierra «Lo que pasó» | **Callada** (fundido de 1 s) | El robo es suceso: lo de §18.3 va por encima de todo; corta la aceleración | Paño, nada más |
| Pelea (cercado o camino) | Callada | Fondo (capa A) −6 dB; el ganado (E) −3 dB bajo los gritos | — |
| Tarjeta del encuentro abierta | Callada | −4 dB, sin congelar (P254) | Paño y madera |
| Vuelta con un muerto | Callada todo el día | Capa C del entorno −6 dB (§15.8) | Ninguna, ni el paño (P847) |

**Prioridades cuando faltan voces:** golpes y caídas de la pelea > gritos > ganado que se espanta > perro > pasos > lecho. En colocar, la estaca elegida > el «tic» > el roce de pintar.

### 18.7 Lo que viene del núcleo y lo que pide a Unreal

**Del núcleo (ya existe; el sonido no pide nada nuevo para sonar):**

| Dato | Para qué |
|---|---|
| Suceso 18 `kWorkOpened` (con la obra y su sitio, `galsim_world` bloque de obras) | La escena de estaquillar al día siguiente de elegir |
| Suceso 62 `kCattleTheft` (`TheftValue`: oídos, ladrones, cabezas por especie) | Si la noche se rompe o no; cuántas pezuñas y de qué especies |
| Suceso 126 `kPenTheft` (`pen_value`: huyen, parte o pelea; vigía; `defenders`; cabezas) | El final de la noche; cuántas voces acuden; el cuerno |
| Suceso 64 `kClash` (`clash_value`: asaltos, quién cede, heridos de cada lado, cabezas que vuelven) | Cuántas ráfagas, cuántas caídas, quién se aleja |
| Sucesos 57 `kWound` | Un quejido y una caída por herido |
| Suceso 63 `kChase` (quién va, alcanzados) y 120 `kThievesChoice` (`choice_value`: sueltan, se plantan, se reconocen; nuestra respuesta; ir tras ellos) | La partida, el encuentro y su final |
| `galsim_world_theft_cases` (`dawn`, `night_rain`, `morning_rain`, `thieves`, `heads`) | El perro en el rastro (§18.4) |
| `galsim_world_weather` (lluvia y viento de la noche) | El lecho de esa noche (§17) |

**Lo que pone Unreal (presentación, sin tocar la simulación):** la hora del robo dentro de la noche (semilla y día, como §15.1); dónde está el cercado y qué casas acuden (las fuentes de voz salen de ahí); las pezuñas pegadas a los animales que corren (el «ganado que corre» de Xoán, `animales_juego.py`), no un sonido suelto; el tizón pegado a la mano de quien lo lleva; el momento de cada asalto dentro de la animación de la lucha corta (los 8 clips de Xoán: amagar, golpear, parar, empujón, caer, levantarse, retroceder, espantar el ganado), con los golpes en el fotograma del contacto; el «tic» de colocar limitado a uno cada 150 ms.

### 18.8 Presupuesto de voces y memoria (sobre las 48 de §7.2)

| Escena | Voces | Reparto |
|---|---|---|
| Colocar | ~8 | A 3 (lecho de mayo), C 2 (la croa lejos), G 2 (interfaz), E 1 (ave) |
| La casa estaquilla | ~10 | A 3, C 4 (estaca, cordel, pasos), D 2, E 1 |
| Noche en el cercado, antes | ~8 | Como §15.8 |
| **Pelea en el cercado** | **~27** | A 2, C 8 (palos, piedras, caídas, tizón, carreras), D 8 (gritos, respiraciones), E 6 (ganado que se espanta, perro), G 2, B 1 |
| Encuentro y choque en el camino | ~22 | Como §15.5 |
| Vuelta con el ganado | ~14 | A 3, C 3, D 3, E 5 |

Todo dentro de las 48. **Memoria:** unos 18 sonidos nuevos con 3–6 variantes (estaca, estaca sorda, «tic», cordel, roce de pintar; estacas del cercado, palos, palo en el aire, piedra, caída, gritos sin palabras de hombre y de mujer, tizón, ganado que se espanta, perro que olfatea y gime), unos **5–7 MB** comprimidos, cortos en memoria; ningún lecho nuevo (los de noche y alba de §15 y §17).

### 18.9 Qué hay y qué falta (fuentes en `docs/audio/fuentes.md` §9)

| Sonido | Estado |
|---|---|
| Lechos, perro, cárabo, petirrojo, mirlo, vaca, pezuñas, carreras, murmullo sin palabras, fuego, mazo, interfaz | Ya en la biblioteca (CC0 y propio) |
| Estaca clavada con un tronco | 369816 (CC0, nuevo): solo el golpe, porque entre golpes hay aves de Tierra del Fuego |
| Cordel que se tensa | 664929 (CC0, nuevo): cuerda gruesa, marcador |
| Palos que chocan, palo en el aire | 574444 y 485279 (CC0, nuevos) |
| Gritos sin palabras | 480805 (CC0, nuevo): hombres en otra lengua, ralentizado y bajo 800 Hz; marcador |
| Respiración de esfuerzo | 321669 (CC0, ya candidato en §15.9) |
| Tizón del hogar (roble o tojo) que crepita y se agita, persona que cae en la hierba, gritos de mujeres, estacas de un cercado que caen, ganado pequeño que se espanta, perro que pierde el rastro, cordel de fibra vegetal, estaca de roble en tierra de la croa | **Faltan**: grabación propia (`tareas-pc.md` §6). Nada de antorchas de resina, cera ni paja (Iria, §18.12); la antorcha de Freesound (483316), además, lleva voces de rodaje; la caída solo existe como foley de puñetazos, que P841 prohíbe |

**Crítica de las muestras:** la estaca es un poste grande golpeado con un tronco (suena más grave que una estaca de cabaña); el «tic» del cordel es un crujido de cuerda gruesa, quizá demasiado parecido al cuero de la rueda (§13); los gritos son solo de hombres y, filtrados, suenan apagados, como desde detrás de una pared; la caída es un palo en hierba una octava abajo; el tizón es fuego de leña cercano, sin el soplo de una llama que se mueve; las pezuñas siguen saliendo del mismo trozo de 9 s (como en §15.9) y el arreo de vuelta se nota repetido. La pelea dura 5 s y se entiende como pelea, pero le faltan cuerpos: empujones, ropa, pies que resbalan. Rango de sonoridad de 11 y 14 LU, a propósito.

### 18.10 Para Antía (interfaz C, cuando programe U3b y U3c)

1. **Colocar:** en la estructura por solar que ya pide `construccion.md` §5.8.1 punto 5, el **motivo de «no se puede»** (0 se puede, 1 no cabe, 2 ocupado por una obra aprobada hoy) en su propio campo: es lo único que el sonido distingue. El estado (bueno, sirve, malo) no lo usa el sonido.
2. **El lado del rastro:** un byte en `galsim_theft_case` (de los `reserved`, sin cambiar el tamaño) con el **sector del rastro al alba** (0–7, los de 45° de `sector_of`; `0xFF` si no hay rastro o va hacia varios). Con él suenan hacia el mismo lado las pezuñas que se alejan de noche y el rebaño del alba. No dice quién fue: es lo que ve cualquiera en el barro. Si dice más de lo que sabe el castro (un robo no oído con rastro borrado), que valga `0xFF`.
3. **Decodificar los sucesos en C:** Unreal no incluye las cabeceras de C++, así que necesita leer los valores empaquetados de 126 (`pen_value`), 120 (`choice_value`), 64 (`clash_value`) y 63 en C11. Propuesta: funciones `static inline` en `c_frontend.h` (`galsim_fe_read_pen`, `galsim_fe_read_choice`, `galsim_fe_read_clash`, `galsim_fe_read_chase`) con estructuras sin relleno, y una prueba que compare con los empaquetadores del núcleo (como `c_frontend_sequence`). Si el bloque 3 ya da algo equivalente para dibujar la pelea, que el sonido lea lo mismo: **una sola definición** para imagen y sonido.
4. **Nada más del núcleo:** la hora del robo, las posiciones y el momento de cada golpe son de la presentación (§18.7). Presupuesto de §18.8 pendiente de que lo confirmes con las 48 voces.

### 18.11 Para Iria (revisión)

1. **Gritos y voces** (media): exclamaciones sin palabras de hombres y mujeres en el cercado y en el encuentro. ¿Vale que las frases de §17.12 queden solo en el texto? ¿Hay algo que no deba sonar (un alarido «de guerra» que parezca de película)?
2. **El perro** (baja): en el cercado (echado junto al ganado, ladra al oír), tras los ladrones y en la partida siguiendo el rastro (tira, olfatea, pierde el olor con la lluvia o en el río). ¿Hay base para perros de guarda y de rastro en el castro, o se queda en guarda del ganado (§4.1)?
3. **El tizón o la antorcha** (baja): ¿de qué? Propongo **un tizón del hogar** (un leño encendido) y no una antorcha preparada, porque salen de dormir. Si había antorchas de resina o de paja atada, me dices de qué para grabarlas.
4. **Estacas y cordel para marcar la cabaña** (baja): estacas de madera clavadas con un mazo de madera y un cordel tenso para trazar el círculo, [RECONSTRUCCIÓN]. ¿De qué sería el cordel (lino, fibra vegetal, una tira de cuero)? Cambia el sonido al tensarlo.
5. **El cuerno** (baja): solo con vigía esa noche (regla 4); sin vigía, gritos y perros. ¿Te vale?
6. **Instrumentos:** ninguno. Ni en el cercado, ni en el encuentro, ni en la vuelta con el ganado (sin canto de vuelta ni de victoria).
7. **Fauna** (baja): petirrojo en el alba de otoño y sin mirlo (regla 6); cárabo de noche. Colocar en mayo, con mirlo y petirrojo.

**Provisionales de esta sección** (nombre de trabajo; Breogán las numera): **U3-1** voces sin palabras y frases solo en el texto · **U3-2** cuerno solo con vigía · **U3-3** colocar sin distinguir el estado del sitio por el sonido · **U3-4** la pelea del camino suena también en El común en la demo · **U3-5** la casa estaquilla el día que se abre la obra · **U3-6** el perro dice el estado del rastro · **U3-7** niveles y prioridades de §18.6 · **U3-8** presupuesto de §18.8.

### 18.12 Revisión de Iria (25-12-2026): **apto con cambios**

Revisado §18.1–§18.11, `docs/audio/mezcla_u3.py`, `docs/audio/fuentes.md` §9 y las licencias. Las muestras no las he escuchado: juzgo lo que dicen la mezcla y las fichas. **No hay veto**: ningún anacronismo de bulto (ni metal en el cercado, ni gallina, ni instrumento, ni mirlo en otoño; el mirlo de colocar es de mayo y está bien). Lo que pido cambiar:

1. **Gritos (U3-1): apto, con dos condiciones.** a) Las frases de §17.12 solo en el texto: sí, es lo coherente con 0020 §5 (el castellano es licencia del texto; dicho en voz, el castellano sonaría a doblaje). b) **Nada de alarido «de guerra»** ni grito agudo sostenido en coro: son gente que se despierta y defiende sus vacas, así que voces de alarma cortas, llamadas entre ellos, insultos sin sílabas. c) 480805 es de una lengua real y moderna: el filtro bajo 800 Hz y ×0,85 vale **solo como marcador**; si en la escucha se reconoce la lengua o una palabra, fuera. d) **Las mujeres son obligatorias** antes de la demo del 30-7 (grabación propia): con solo hombres, la escena contradice §17.12 [RECONSTRUCCIÓN: acude la casa entera]. Mientras falten, la muestra no vale como versión final.
2. **El perro: apto.** Perros en el Hierro del Cantábrico y el Noroeste [CONSENSO] (La Campa Torres, Cellagú; `caza-pesca-metodos-y-poblaciones.md` §1.4). Que guarde el ganado y siga un rastro es [RECONSTRUCCIÓN] por analogía etnográfica y con el uso de caza que propone Adán Álvarez (2003): aceptable. Que el perro «diga» el estado del rastro (U3-6) es presentación del dato que ya sabe el castro, no información de más. Uno o dos perros por casa, no una jauría.
3. **Tizón: apto, y mejor que la antorcha.** Un leño del hogar encendido es lo que tiene a mano quien sale de dormir. **No grabar antorchas de resina, de cera ni de paja atada**: no tengo base arqueológica para ellas en el castro (sería [SIN VERIFICAR]). Sonido: crepitar de leña de roble o de toxo y el soplo al moverlo; sin el «whoosh» de antorcha de película.
4. **Cordel: cambiar la descripción de la grabación.** El lino en el Hierro gallego está [SIN VERIFICAR] (`oficios-y-artesania.md`; el lino zoélico de Plinio XIX 10 es de época romana). Pido **«cordel de fibra vegetal retorcida»** (o tira de cuero) y quitar «de lino» de §18.9 y de `fuentes.md` §9. Para el oído es lo mismo: un cordel fino, que cruje poco; la cuerda gruesa de 664929 suena a maroma de barco, y queda como marcador. Estacas y mazo de madera, [RECONSTRUCCIÓN] correcta.
5. **Cuerno solo con vigía (U3-2): apto.** Coherente con §15.2 y §15.1 regla 6. Que sean los dos toques cortos de siempre, no una llamada larga.
6. **Instrumentos: apto.** Ninguno, ni canto de vuelta. Bien.
7. **Fauna: apto.** Cárabo de noche, petirrojo al alba de otoño, sin mirlo; mayo con mirlo y petirrojo. **Vigilar** las aves de Tierra del Fuego de 369816: que solo se usen los 0,3 s tras cada golpe, como dice la ficha.
8. **Pequeño:** en el choque del camino (§18.4), «astas de lanza» sí, pero **ningún choque de hierro contra hierro**: la punta de lanza no debe sonar a espada. Y «golpes en las *caetrae* para asustar» sigue §15.5: vale.

**Pendiente de verificar en la escucha** (de Uxía o de Breogán): que no se entienda ninguna sílaba de 480805 y que no quede ningún ave de 369816. Cuando estén las voces de mujer y el cordel nuevo, me vale sin más revisión salvo que cambie otra cosa.

### 18.13 Respuesta de Uxía a la revisión (25-12-2026)

Rehechas las dos muestras con `mezcla_u3.py` (mismos nombres) y vueltas a medir:
1. **Las aves de 369816, fuera.** De los 12 golpes que usaba, 6 tenían en su tramo de 0,3 s un tono de más de 16 dB en 1,5–6 kHz (las aves se colaban dentro del golpe, no solo entre golpes): quedan los otros 6 (4,36, 11,12, 13,28, 18,4, 20,12 y 26,14 s), cortados a 0,25 s y con paso bajo de 1,2 kHz, donde vive el golpe y no las aves. Medido en cada tramo: la banda de 1,8–3,8 kHz queda 37–54 dB por debajo del pico del golpe, y el golpe va por debajo del lecho en esa banda: ninguna ave suena en la mezcla. La estaca suena algo más apagada.
2. **Ninguna sílaba de 480805.** Los gritos van ahora **al revés** (así no queda ninguna sílaba de la lengua original, ni aunque se filtre poco), ×0,85, por debajo de 600 Hz (antes 800) y **troceados en llamadas cortas** de 0,4–0,9 s con huecos: nada sostenido ni de coro. **Voces de mujer:** [852535](https://freesound.org/people/CAT-FOX_ALEX/sounds/852535/) (CAT-FOX_ALEX, CC0, «Female Yell – Single Yell – Oh»), un grito suelto sin palabras, en tres llamadas del cercado (20,1, 21,3 y 25,3 s), con el tono algo cambiado para que parezcan dos mujeres. Es una sola toma de estudio: **marcador**. Descartada 491405 («Crowd in panic», CC0): gritos de pánico sostenidos, justo lo que no se quiere. **Las voces propias de hombres y mujeres siguen obligatorias antes del 30-7** (`tareas-pc.md` §6).
3. **Sin alarido, sin antorcha, sin hierro.** Los gritos ya son llamadas cortas (punto 2). El tizón es un leño del hogar: crepitar cercano (414767, leña de chimenea sin especificar: marcador de roble o tojo) que crece cuando se agita, y el aire de un palo que se mueve con paso bajo de 2,5 kHz, sin «whoosh». En el camino, solo madera (astas y palos) y la *caetra* sorda: ningún hierro contra hierro (§18.4 ya lo decía; se mantiene).
4. **Cordel y perros.** El cordel, «de fibra vegetal retorcida o tira de cuero» en §18.9 y `fuentes.md` §9; 664929 sigue de marcador (cuerda gruesa). Perros: uno o dos por casa; en la muestra solo se oye uno.

**Medidas nuevas:** colocar 58 s, −21,3 LUFS, pico real −1,7 dBFS, LRA 11 LU; cercado 104 s, −21,2 LUFS, pico real −2,0 dBFS, LRA 14 LU; las dos sin saturación ni NaN y sin más silencio que sus cortes. **Siguen sin escuchar:** queda para Breogán o para el director confirmar de oído que no se reconoce ninguna lengua ni ningún ave.

## 19. Las muertes y los nacimientos con presencia, y la apertura de 60 s (mejoras 7 y 8 de la demo; Uxía, 25-12-2026)

Lo pide Roi en `demo-unreal.md` §17 (P1545–P1553): una línea de sonido por plano de §17.1 (M1–M6, N1–N4) y de §17.2 (A0–A5). Sus tablas no se tocan: aquí va el detalle, con la referencia a cada plano. La base histórica es la de Iria del 25-12: el duelo en `../historia/04-hierro-castreno/guerra-creencias-y-comercio.md` §3.5 (sobrio, la lumbre sigue, sin lamento de película) y la llegada en `../historia/castros/alto-do-castro.md` §8 (20 de marzo, unas 28 personas, el ganado delante, senda pisada que baja al arroyo, lo vadea y sube). Capas, alcances y presupuesto, los de §7.2 y §14. **Nada de lo de aquí es música**: ni la banda sonora de 0023 entra en estos planos, salvo donde se dice.

### 19.1 Una muerte y un nacimiento (§17.1)

**Reglas de esta parte.**
1. **Ningún sonido de interfaz para una muerte** (P847, `menus.md` §13: «un nacimiento o una muerte se oyen en el mundo, no con un tono de interfaz»). Roi pone en M1 «el sonido de aviso grave de `menus.md` §13»: ese sonido no existe y no debería existir; lo que da peso al aviso es que el mundo se calla un poco en esa casa (M1). **De `menus.md` §13 sobra también «lamento lejano»**: Iria lo descarta (§3.5, punto 5). Lo cambio aquí y se lo paso a Roi para su tabla.
2. **La lumbre sigue** (P1545, Iria §3.5 punto 3): el fuego del hogar de la casa en duelo suena igual que cualquier otro día; es lo único de la casa que no cambia.
3. **Sin música, cuerno, cantos, plañideras, golpes ni lamento con palabras**, ni para un niño (Iria §3.5, puntos 5 y 8). La banda sonora calla el día D y el D+1 en todo el castro (§15.1 regla 5) y vuelve el D+2 a la mitad de su nivel, solo si la cámara no está junto a la casa.
4. **Lo que se oye es comportamiento**, como lo que se ve: la casa quieta (menos capa C en ella), los pasos de quien llega, las voces más bajas. Ninguna firma sonora inventada.

| Plano | Suena | Capas y alcance | Lee del núcleo |
|---|---|---|---|
| **M1 · el aviso** | **Ningún tono de interfaz** (regla 1). El tiempo se para en el aviso y el mundo sigue sonando a −4 dB del panel (P252, como §15.8); si la cámara está en la Calle de la casa, la capa C de esa casa calla en 2 s (quien trabajaba deja la herramienta). La banda sonora se funde a nada en 3 s | C (la casa), A sigue | `kDeath` y su sujeto (`who`) |
| **M2 · quien falta** | **Nada.** No hay sonido de la muerte ni del cuerpo (P1547). Si murió fuera, la partida vuelve con §15.7 («murió de camino») | — | Vivos de la foto del día siguiente |
| **M3 · la mañana del rito** | Con la primera luz (Iria §3.5, punto 6): **pasos lentos y juntos** de los de la casa por la senda, sin voces, en barro o en hierba según el día, que se pierden a unos 150 m del parapeto con la distancia (§7.1), sin corte. Ni cantos ni cuerno ni nada que se lleve en la mano (Iria: las manos vacías). El castro, alrededor, con su mañana de siempre algo más baja (C −3 dB en 40 m) | C pasos (3–6 voces, una por persona hasta 4), A | `duelo` en `fuera` (P855) |
| **M4 · la casa quieta** | Dentro o a la puerta: **el fuego del hogar** (regla 2), **voces bajas sin palabras** de dos o tres (§6), un **llanto contenido y breve** de alguien de la casa, solo el D+1, como mucho una vez por franja y nunca en bucle (§6, «Llanto»; `CLAUDE.md`, contenido). Las tareas fijas suenan como siempre, porque siguen: el agua, la leña, la cocina, el ganado (P854). **Sin** martillo, hoz, molino ni nada de trabajo de fuera de esa casa | D 2–3, C solo tareas fijas, A, fuego | `duelo` en la foto (y la bandera de duelo de §17.3, 3) |
| **M5 · la gente ante la puerta** | **Pasos que llegan** de varios lados, uno o dos a la vez, en los minutos de la velada (no todos juntos: se lee como fiesta si llegan en grupo, §17.6); **murmullo bajo sin palabras**, más bajo que el de la velada de cualquier día (−6 dB) y sin risas; nada de vasijas ni comida a la vista ni al oído. Si alguien entra con la olla tapada (opción de Iria §3.5, punto 2): pasos, el roce de la tapa de barro, nada más. Los perros, callados. De noche, el fuego de dentro | D 4–8 (murmullo agrupado en 2 fuentes a partir de 6 personas, §14.3), C pasos, A | `reunirse` en `casa` y `galsim_world_slot_house` (la casa del muerto) |
| **M6 · la vuelta al trabajo** | La capa C de la casa vuelve con su agenda; la banda sonora, a su nivel normal. Nada especial | — | El plan del día |
| **N1 · quien ayuda** | Fuera, **nada distinto**: la tarde de un día cualquiera. Si la cámara entra (vista Z o plano C): el fuego, **voces bajas de mujeres** sin palabras, agua que se vierte en un cuenco de cerámica, paño de lana. **Ningún grito ni quejido del parto** (Iria en `demo-unreal.md` §15.6 y `menus-campanas-revision-iria.md` S1.4; contenido: el parto no se muestra y tampoco se oye) | D 2, C 1, fuego | `galsim_world_slot_house` (la casa de la madre) |
| **N2 · la línea** | **Nada** (el nacimiento no corta el tiempo). Si la cámara está en la Calle de la casa al anochecer del día D, **un llanto corto de recién nacido**, una vez, desde dentro | D 1 | La línea del parte |
| **N3 · los parientes** | Pasos que llegan y **voces algo más altas que en el duelo** (el murmullo de la velada normal, con alguna risa corta sin palabras); el **llanto corto de la criatura**, una o dos veces en la velada, breve (§6, «Llanto»); dentro si llueve (todo con el filtro de la pared, §14.2) | D 4–6, C pasos, A | `reunirse` en `casa` (P1548) |
| **N4 · dentro** | El fuego, voces bajas, el roce de la lana y de los lechos de helecho; la criatura que gime y calla. Nada de la madre | D 2, fuego | — |

**Si la criatura o la madre mueren:** el guion de la muerte (M1–M6) sin nada del nacimiento; el llanto de N2–N3 no suena.

**Presupuesto** (sobre las 48 de §7.2): la peor franja es M5 en Calle, con ~16 voces (D 8, C 4, A 3, fuego 1); N3, ~13. **Memoria:** nada nuevo salvo el llanto contenido de adulto (hombre y mujer, 3–4 variantes cada uno) y el del recién nacido (2–3), unos **1–1,5 MB** comprimidos; pasos, murmullo, fuego y tareas fijas ya están (§5, §6, §15).

### 19.2 La apertura de 60 s (§17.2)

**Reglas de esta parte.**
1. **El día de verdad** (P1551): el lecho es el de primavera con el tiempo de `galsim_world_weather` del día 0 (calma, orballo, lluvia o viento, los cuatro lechos de §17). Si llueve, todo lo de abajo cambia de suelo: pasos y pezuñas en barro con agua, charcos en el vado, la lluvia en las cargas de paja.
2. **Ni música ni instrumentos dentro del mundo** (Iria §8.3: «música, cuerno» en «lo que no»). La apertura es ambiente puro; sería el sitio natural de un tema de la banda sonora (0023), pero lo dejo **fuera de la demo** hasta que el director lo pida: con música, A1–A3 se leen como tráiler y no como el día 0 (pregunta abajo).
3. **Sin cencerros, sin gallinas, sin caballos, sin carros** (§1; Iria §8.3). Ganado de la Edad del Hierro, más pequeño que el de hoy: los mugidos y las pezuñas, algo más agudos (+1,5 semitonos, §4.1).
4. **Voces sin palabras** (0020 §5): a la distancia de los planos nadie habla a cámara; las llamadas al ganado, sílabas sin lengua.

| Plano | Suena | Capas | Lee del núcleo |
|---|---|---|---|
| **A0 · el rótulo** (0–4 s) | Silencio el primer segundo y medio; entra el lecho del día (de calma, el viento en robles sin hoja) y, a lo lejos, un chochín y un petirrojo. Ningún sonido de interfaz con el rótulo | A, E 2 | El tiempo del día 0 |
| **A1 · el castro viejo** (4–16 s) | Todo a unos 300 m: el ganado de la foto sin cencerros (algún mugido, ovejas), **murmullo sin palabras** del castro viejo, una o dos llamadas lejanas, un perro que ladra una vez; el viento según el día. Los que se quedan no suenan aparte (están a la puerta, callados: Iria §8.4, sin despedida solemne) | A 3, E 3, D 2 | Gente y rebaños por casa (bloques 1 y 2), tiempo del día |
| **A2 · la senda** (16–34 s; corte) | A 15 m y con el paso: **pezuñas delante** (vacas y ovejas, el perro detrás), **pies en barro y hierba** (muchos, sueltos, nunca en marcha acompasada), el **roce de la lana** de sayos y mantas, una cabra, una **voz que llama al ganado** (sílabas sin lengua); los **cerdos al final**, gruñendo, con el golpe de la vara en la hierba (Iria §8.4). Por detrás, **el arroyo del vado** (si el travelling pasa cerca, también el chapoteo de pezuñas y pies en el agua). Ningún metal: el hacha y la hoz van al cinto o en el cesto (Iria §8.3). Las yuntas con el arado: el roce de la madera arrastrada, sin chirrido de eje (no hay carro) | E 6, C 6, D 2, A 2 | Rebaños y casas de la foto; la senda de `lugar_fuera` |
| **A3 · el cerro vacío** (34–48 s) | El ganado y los pasos se quedan atrás (distancia, §7.1); **sube el viento del alto**, más grave y con rachas, en el tojo y el brezo; un chochín en el tojo. Nada en la croa: no hay casas ni trabajo | A 3, E 2 | El monte por trozos (bloque 1) |
| **A4 · la llegada y la primera noche** (48–56 s) | **Las cargas en el suelo** (haces de paja y de leña, cestos, alguna piedra del molino de vaivén que se deja con cuidado); en el fundido a la noche, **el fuego de los abrigos** (pocos: los de quienes guardan el ganado, Iria §8.4) y **un cárabo** lejos; en el fundido al alba, **el petirrojo** | C 4, fuego 1–2, E 1, A | La foto; el alba es la del día 1 |
| **A5 · la primera tarjeta** (56–60 s) | El paño de la interfaz (`ui_pano_abrir`, §13.1) al abrirse la tarjeta de colocar; el lecho del alba sigue, y desde aquí manda §18.1 (colocar) | G 1, A | La tarjeta de colocar (P1480) |

**Una vida (P1553, ≤ 45 s):** A0, A1 corto, A2 y A3 igual; al bajar la cámara a tu persona, el sonido pasa sin corte a la primera persona de `primera-persona.md`: tus pasos y tu respiración encima de todo (capa G de §14), el roce de tu carga, y el grupo alrededor a 2–10 m.

**Presupuesto:** la peor franja es A2, con ~16 voces (E 6, C 6, D 2, A 2); A4, ~8. **Memoria:** nada nuevo para la demo; todo sale de la biblioteca (§5, §6, §15, §17, §18). Para la versión final hacen falta grabaciones propias (abajo).

### 19.3 La muestra: `docs/audio/castrolandin-apertura-llegada.ogg`

- **Qué es:** los 60 s de A0–A5 en un día de calma de marzo, con los cortes de Roi (corte a 16 s, vuelo sin corte de 34 a 48, fundidos de A4). Solo grabaciones CC0 ya anotadas en `docs/audio/fuentes.md` y la interfaz propia; **ninguna nueva** ni síntesis. Mezcla: `docs/audio/mezcla_apertura.py` (semilla fija), con el mismo render de siempre (ganancia hasta −18 LUFS, limitador sobremuestreado a 176,4 kHz y Vorbis `-q:a 4`).
- **Medida:** 60,0 s, 44,1 kHz, estéreo (865 KB); −18,2 LUFS integrados, pico real −5,4 dBFS, rango de sonoridad 8,3 LU (a propósito: A0 y la noche de A4, bajos); sin saturación (factor plano 0) ni NaN (`ebur128`, `astats` de ffmpeg). Por planos, RMS: A0 −48 dBFS, A1 −21, A2 −21, A3 −23, A4 −28 a −30, A5 −26. **No la he escuchado**: medida por análisis, como las de §18.
- **Fuentes:** viento 276294 y 656680 (A3), chochín 734533, petirrojo 418425, vaca 163727 (procesada, §4.1), ovejas 210511, cabra 581240, cerdo 257858, pezuñas 438152 (solo 47–56 s), pasos en barro 231317, lana 188208, murmullo 465699 (bajo 700 Hz, sin palabras), llamadas 454062 (ralentizadas y bajo 1 kHz), perro 440865, arroyo 446019, vara en la hierba 319208, palos que caen 787860 y piedra 179365 (las cargas), fuego 414767, cárabo 688869, `ui_pano_abrir` propio.
- **Crítica:** las pezuñas salen otra vez del mismo trozo de 9 s y se nota el bucle en A2; los pasos son de calzado moderno en un pantano (231317), demasiado secos y de una sola persona multiplicada; **las cargas** son palos de leña que caen (787860), no haces de paja ni cestos; ninguna voz es de niño ni de mujer en A2; el cerdo es de una granja urbana y suena grande. Sirve para juzgar el arco (el silencio de A0, el alejamiento de A3, la noche corta de A4), no los sonidos uno a uno.

### 19.4 Qué falta (grabación propia, a `tareas-pc.md` §6)

Llanto contenido de adulto (hombre y mujer, sin palabras, breve), llanto de recién nacido, pasos lentos de varias personas juntas en barro (el cortejo de M3), pasos que llegan de uno en uno a una puerta (M5); para la apertura: un grupo de unas 30 personas con ganado por una senda de barro (o capas: pies descalzos y con zapato de cuero, niños, haces de paja y cestos de mimbre a la espalda que crujen, el roce de un arado de madera arrastrado), un vado pequeño cruzado por vacas y ovejas, haces de paja y cestos que se dejan en el suelo, la llamada al ganado sin palabras de un pastor y de una pastora, cerdos de raza rústica arreados con vara.

### 19.5 Para Roi, Antía e Iria

- **Roi:** en M1 de tu tabla, «el sonido de aviso grave de `menus.md` §13» → «ningún sonido de interfaz (P847); el mundo baja a −4 dB». Y en `menus.md` §13, «lamento lejano» → «llanto contenido» (Iria §3.5). Es tuyo; no lo toco.
- **Antía:** nada nuevo del núcleo para el sonido. Uso la bandera de casa en duelo de §17.3, 3 (para callar la capa C de la casa) y, en la apertura, el tiempo del día 0 (`galsim_world_weather`), que ya está.
- **Iria:** (1) N1: nada del parto se oye, solo las voces bajas de las mujeres que ayudan; ¿de acuerdo? (2) M4: el llanto contenido solo el D+1 y luego nada (los días 2 y 3, la casa quieta y las voces bajas). ¿Te parece bien, o mejor ninguno a la vista del jugador? (3) La muestra no tiene nada que vetar a mi juicio (sin cencerros, gallinas, caballos, metal ni instrumentos), pero mírala con §8 delante.
- **Pregunta para el director** (no bloquea; si no responde, la apertura va sin música): ¿la apertura con un tema de la banda sonora (folk acústico de 0023) por debajo, o solo con el mundo? Recomiendo **solo el mundo**: es el día 0 de su partida, no un tráiler, y el silencio de A0 ya hace de entrada.

**Provisionales de esta sección** (nombre de trabajo; Breogán las numera): **S19-1** la muerte sin ningún sonido de interfaz, el mundo −4 dB · **S19-2** la banda sonora calla D y D+1 en todo el castro · **S19-3** el llanto contenido, breve y nunca en bucle; solo el D+1 · **S19-4** el parto no se oye · **S19-5** la apertura sin música · **S19-6** presupuestos de §19.1 y §19.2.

### 19.6 Dictamen de Iria (25-12-2026)

**Visto bueno histórico a §19, sin veto.** Revisado con `../historia/04-hierro-castreno/guerra-creencias-y-comercio.md` §3.5 y `../historia/castros/alto-do-castro.md` §8 delante, y la muestra leída por `docs/audio/mezcla_apertura.py` y `docs/audio/fuentes.md` §10 (no la he escuchado).

1. **N1 (el parto): de acuerdo.** Nada del parto se oye: ni gritos ni quejidos, solo el fuego, el agua y las voces bajas de las mujeres. Es lo que pide el contenido (el acto no se muestra ni se oye) y lo que ya dije en `demo-unreal.md` §15.6. El llanto corto del recién nacido en N2–N3, bien.
2. **M4 (el llanto contenido): de acuerdo con el D+1 y nada después.** Breve, una vez por franja como mucho, nunca en bucle, y sin palabras. No pido quitarlo: un duelo sin ninguna emoción oída sería tan falso como uno de película. [RECONSTRUCCIÓN] (§3.5: sobrio, la lumbre sigue).
3. **«Lamento lejano» en `menus.md` §13:** cambiado por «llanto contenido» (lo descarté en §3.5, punto 5). Lo hago yo, como pide Breogán; Roi solo tiene que corregir su tabla M1.
4. **La muestra y §19.2: nada que vetar.** Sin cencerros, gallinas, caballos, carros, metal ni instrumentos; ganado más pequeño, chochín, petirrojo, cárabo y perro, propios de un marzo gallego. La yunta con el arado arrastrado, sin chirrido de eje, cuadra con §8.3 (arado de madera entero o arrastrado; [RECONSTRUCCIÓN]).
5. **Riesgos menores (baja, no bloquean la demo; para la grabación propia de §19.4):** los pasos de 231317 son de calzado moderno; en la final, pies descalzos y zapato de cuero blando. Las cargas suenan a palos que caen; la final, haces de paja y cestos de mimbre, como ya anota Uxía. Faltan voces de mujeres y de niños en A2: el grupo es de familias enteras (§8, unas 28 personas), no una partida de hombres.
6. **Música (pregunta 56):** a, solo el mundo. Cualquier música por debajo de A1–A3 pondría «época» donde no la sabemos; si algún día la hay, en el menú (c) y pasando por mí instrumento a instrumento.

### 19.7 La música de la apertura (Iria, 26-12-2026)

El director decidió **a y b** (0089 §2): el mundo delante y, por debajo, un tema suave que se apaga al llegar a la croa. Mi punto 6 de §19.6 queda superado; lo que sigue es el «instrumento a instrumento» que pedía. Base: `../historia/04-hierro-castreno/musica-y-sonido-instrumental.md`. **Aquí no vale la licencia de 0032 §2**: 0089 pide para este tema solo lo que tenga base en el Hierro del Noroeste.

**Instrumentos**

| | Instrumento | Por qué | Marca en el códice |
|---|---|---|---|
| **Sí** | **Voz sin palabras:** tarareo, vocales largas, una voz o dos en la misma línea; mejor de mujer o mezcla (el grupo es de familias, §19.6 punto 5) | Silio III 346 (cantos «en su lengua»); la voz es lo más seguro que hay | [RECONSTRUCCIÓN] |
| **Sí** | **Caramillo de caña o de hueso**, de lengüeta (lo más cercano al *aulós*) o de bisel, con pocas notas | Estrabón III 3, 7 (*aulós*) | [RECONSTRUCCIÓN] |
| **Sí, con cuidado** | **Nota tenida** (bordón) de la voz o de un segundo caramillo | Lo da el propio instrumento; ninguna fuente lo dice | [RECONSTRUCCIÓN] débil |
| **No** | **Cuerno** | Tiene base, pero dentro del mundo es la señal (§8.2): en la apertura se leería como un aviso o una llamada de guerra del castro viejo | — |
| **No** | **Tambor de marco, palmas, madera golpeada** | Sin base en el Noroeste (el tambor), o sin fuente; además, el pulso de la apertura ya lo dan las pezuñas y los pasos (A2) | — |
| **No** | **Lira** | Solo estelas del Suroeste del Bronce Final y un fragmento dudoso en Escocia [DEBATIDO] y [SIN VERIFICAR]; y suena a «arpa celta» | — |
| **No** | **Gaita, zanfona, pandero, pandereta, tamboril, requinta, cualquier metal**; arpa, *bodhrán*, *tin whistle* | Medievales, modernos o de otras tierras (§8.1). Para el resto de la banda sonora siguen valiendo por 0032 §2; aquí, no | — |
| **No** | **Sintetizadores, colchones de cuerda, coros de película** | No dicen nada falso del pasado, pero ponen tráiler donde 0089 pide el día 0; y la regla de 0089 es «cada instrumento con base» | — |

**Escalas y textura**
1. **Pocas notas** (3–5), por grados juntos, en un registro estrecho, como da un caramillo sencillo. **Afinación natural**: que el caramillo no suene perfectamente temperado es bueno, no un fallo.
2. **Monodia o heterofonía** (una línea, o dos que la cantan a la vez con pequeñas diferencias), con bordón como mucho. **Sin acordes ni progresiones armónicas**: la armonía funcional es medieval y moderna.
3. **Ritmo libre**, frases de la longitud de un soplo y silencios entre ellas. **Nada de compás de 6/8 ni de muiñeira, alalá o alborada**, ni giros reconocibles de melodías gallegas o irlandesas (son de los ss. XVIII–XX, §8.1), ni los adornos típicos de la gaita.
4. **Una melodía nueva**, sin letra. No sabemos cómo sonaba nada de aquello: lo que se compone se presenta como invención, no como música «recuperada».
5. **Por debajo del mundo** (0089): entra después del silencio de A0, no tapa el ganado ni el arroyo y se apaga en A3, antes de la croa vacía. En Una vida, igual, y fuera antes de bajar a tu persona.

**Cómo se marca en el códice:** el tema es **una convención del juego** (nadie oía música debajo de su camino: es la banda sonora) hecho con **instrumentos [RECONSTRUCCIÓN]** (voz y caramillo, por Estrabón y Silio) y una **melodía inventada**. No es licencia creativa, porque no usa nada sin base; si algún día se le añade gaita u otro instrumento de §8.1 b), pasaría a ser licencia de 0032 §2 y habría que decirlo así en la entrada. Entrada escrita: `../codice/la-musica-de-la-apertura.md`.

**Licencia del archivo:** propio o CC0, anotado en `licencias.md` (0089). Si la voz es grabada, que no se entienda ninguna lengua real (0020 §5).

### 19.8 El tema de la apertura, hecho (Uxía, 26-12-2026; decisión 0089 §2)

**Qué es.** Un tema de unos 30 s, todo síntesis propia (`docs/audio/tema_apertura.py`, semilla fija), que cumple las reglas de §19.7 y los tiempos de Roi (`demo-unreal.md` §17.2):
- **Caramillo de caña, de bisel**, hecho con un modelo físico (guía de ondas de la flauta de Cook/STK, escrito de cero): soplo con ruido, vibrato lento y pequeño, ataque de lengua suave en la mitad de las notas y ligado en las demás, y cada frase acaba cuando se acaba el aire. Por encima de 5,2 kHz se suaviza, para que suene a caña y no a metal.
- **Cinco notas en afinación natural** sobre re⁵: do (8/9), re, mi (9/8), fa (6/5) y sol (4/3), cada nota desafinada al azar ±9 cents (medido: re a −2 y +2 cents, sol a +6). Grados juntos, sin acordes, **cuatro frases de un soplo** (5–7 s) con silencios de 1,5–3 s, sin compás ni adornos de gaita, y una melodía inventada.
- **Bordón:** un **tarareo de mujer** en re⁴ (pulsos glotales por los formantes de una «m/u» cerrada, sin ninguna vocal de lengua real), muy por debajo del caramillo (−10 dB). Respira en sitios distintos de los del caramillo.
- **Tiempos:** nada en A0. El caramillo entra a 5,5 s, bajo, en A1, y el tarareo a 9 s. Sigue por debajo de A2 sin cortarse con la imagen a 16 s. La última frase acaba en re a 35 s y todo se apaga de 34 a 39,5 s (el tarareo, hasta 39 s; `FADE_END`, `DRONE_END`), al empezar A3, unos 10 s antes de la croa vacía. A4 y A5, solo el mundo.

**Muestras:** `docs/audio/castrolandin-apertura-con-tema.ogg` (la apertura de §19.3 con el tema debajo, a −20 dB) y `docs/audio/tema-apertura-solo.ogg`. Detalle y cómo rehacerlas en `docs/audio/README.md`; licencia y fuentes en `licencias.md` y `docs/audio/fuentes.md` §12.

**Medidas** (`ebur128` y `astats` de ffmpeg; **no lo he escuchado**, todo por análisis):

| | Integrada | Pico real | LRA | Saturación / NaN |
|---|---|---|---|---|
| Apertura con tema (60 s) | −18,2 LUFS | −5,2 dBFS | 8,2 LU | 0 / 0 |
| Tema solo (60 s; suena de 5,5 a 39,5 s) | −18,0 LUFS | −9,0 dBFS | 10,5 LU | 0 / 0 |

**DU14g, el mundo delante:** con una ponderación K aproximada, el mundo queda **al menos 8,7 LU por encima del tema** en cada ventana de 0,4 s de 5 a 36 s (percentil 10, 10,8; mediana 17,3). A −18 dB el mínimo bajaba a 6,7, y por eso lo dejé en −20. Se oye que hay algo, pero el ganado y los pasos mandan. Falta la prueba de verdad, con el director y unos auriculares en el PC (DU14g es de sensación).

**En Unreal:** un `SoundWave` sin bucle con su clase de sonido «Música» (fuera de la mezcla del mundo, para que el jugador pueda bajarla) que se lanza a los 0 s de A0 (lleva sus 5,5 s de silencio). Como saltar la apertura (P1550) la corta entera, conviene un fundido de 1 s al saltar. En Una vida (P1553, ≤ 45 s), el mismo archivo: ya está apagado a 37 s, antes de bajar a tu persona. **Memoria:** 30 s estéreo en Vorbis, unos 0,4 MB. **Voces:** 1 (de las 16 de la peor franja, A2, pasa a 17; cabe en las unas 48 voces de §7.2).

**Lo que falta para el sonido final:**
1. **Escucharlo con el director** (DU14g). Si el caramillo sintético suena «a ordenador», cambiarlo por una grabación.
2. **Grabación propia de un caramillo de caña real** (de bisel o de lengüeta idioglota, con agujeros sin temperar) y de una voz de mujer tarareando. Lo anoto en `tareas-pc.md` §6 cuando Breogán lo integre. Hay que tocar la misma melodía: la partitura son las frases de `PHRASES` del guion.
3. **La revisión de Iria** de la melodía y del timbre (§19.7: que no suene a ninguna melodía gallega ni irlandesa, ni a *tin whistle*).
4. **Variantes por tiempo:** con lluvia, el mundo es más fuerte y el tema queda más escondido. Se podría subir 2 dB, pero lo dejo como está hasta oírlo en el PC.

**Coste:** esto ha sido **1 día**. Para el sonido final, **2–3 días más**: medio día de escucha y ajuste con el director, 1–2 días de grabación y edición del caramillo y la voz (hacen falta el instrumento y quien lo toque; la grabación no se puede hacer en la nube) y medio día de montaje en Unreal con la clase «Música» y el fundido al saltar.

**Provisional (nombre de trabajo; Breogán la numera):** **S19-7** el tema por debajo a −20 dB del mundo y apagado a 39,5 s (antes de la croa vacía). Sustituye a S19-5 («la apertura sin música»), que queda superada por 0089.

### 19.9 Dictamen de Iria sobre el tema (26-12-2026)

**Apto con un cambio menor; sin veto.** Juzgado por el guion y `PHRASES`, sin escucharlo.

- **Cumple §19.7:** solo voz sin palabras y caramillo de caña (Estrabón III 3, 7; Silio III 346), las dos cosas [RECONSTRUCCIÓN]; bordón de voz, sin acordes; cinco notas por grados juntos en una cuarta y un tono (do–sol), afinación natural con desvíos al azar; ritmo libre, frases de un soplo con silencios, sin 6/8 ni adornos de gaita. Melodía inventada, y así va en el códice. Bien hecho.
- **Giros:** no reconozco ninguna melodía gallega ni irlandesa, ni el compás de muiñeira, ni la cadencia de alalá. Un solo matiz: la caída al do grave para cerrar en re (frases 3 y 4, «re–do–re», «fa–mi–re–do–re») es la cadencia de séptima menor que se asocia a las *airs* irlandesas y al «sonido celta» de las películas. Es tan común en música modal de todas partes que no es anacronismo: **no lo veto**. Si al escucharlo con el director suena a *Celtic*, que la frase 4 cierre bajando por grados sin el do («sol–fa–mi–re», o «fa–mi–mi–re»), y que la 3 sea la única con el do.
- **Hay que arreglar (baja, coherencia):** §19.8 dice que todo se apaga «de 34 a 37 s», pero en el guion el fundido general va de 34 a 39,5 s (`FADE_END`) y el tarareo hasta 39 s (`DRONE_END`). Sigue antes de la croa, así que no es problema histórico, pero el texto y el guion deben decir lo mismo: o `FADE_END = 37` y `DRONE_END ≤ 37`, o corregir §19.8 y el docstring a «34–39,5 s».
- **Timbre:** si la grabación final usa un caramillo de verdad, que sea de agujeros hechos a ojo y no un *tin whistle* ni una flauta dulce afinada: lo que se oye de bisel metálico o de afinación temperada lo delataría.
- **Códice:** `la-musica-de-la-apertura.md` sirve tal cual (convención del juego, instrumentos reconstruidos, melodía inventada).

## 20. La primera persona de Una vida: lo que se oye en el cuerpo de tu persona (U4a; Uxía, 25-12-2026)

Para la parada U4a de `demo-unreal.md` (§3 U4 y §15.2: Tab ≤ 1 s, brazos y manos con los gestos, V a tercera persona, la rueda) y la primera persona por defecto de 0085 §4 y `modos-de-juego.md` §5.5. Desarrolla el esbozo de §11 y lo que me pide `primera-persona.md` §13 («Uxía»). La base histórica es la biblia: el calzado y la ropa mojada (`../historia/04-hierro-castreno/indumentaria-y-aspecto.md` §2.6 y §2.13), lo que se lleva en la mano en cada gesto (`decoracion-y-objetos-personales.md` §2.8) y las herramientas de Xoán con el dictamen de Iria (`game/Fuentes/Herramientas/README.md`). Capas, alcances y presupuesto, los de §7 y §14.

### 20.1 Reglas

1. **El oyente va en la cabeza** de tu persona, a la altura de sus ojos (`primera-persona.md` §6: 1,55 m ella, 1,63 m él de media). Lo suyo suena **dentro**: centrado, seco, sin distancia ni aire (§7.1), con un poco de cuerpo en los graves, como se oye uno a sí mismo.
2. **Sutil y nada de película** (`primera-persona.md` §13): ni gruñidos, ni jadeos de esfuerzo con voz, ni latidos, ni zumbidos de «poca vida», ni golpes exagerados. Lo de tu cuerpo va **por debajo del mundo**: si el jugador se fija en sus pasos más que en la lluvia, está mal mezclado.
3. **Lo que se oye dice cómo está** (`primera-persona.md` §10, sin barras): el cansancio en la respiración y en el paso, el frío en la respiración corta, la cojera en el ritmo, la ropa mojada en su peso. Solo cuando hay algo que decir; en reposo, tu cuerpo calla.
4. **Lo que lleva en la mano suena con el gesto** y con nada más: si la mano no se ve agarrándolo, no suena. Ningún metal que no sea hierro de hoz, hacha o cuchillo (Iria, `Herramientas/README.md`).
5. **Nada de voz propia con palabras** (0020): tu persona no habla sola ni comenta. Lo que dice en una charla va en subtítulo (sin voz en U4a, `primera-persona.md` §9).

### 20.2 Los pasos propios

**Qué suelo pisa: lo pone Unreal.** Cada capa del terreno y cada malla pisable lleva su material físico (*Physical Material*, el material que el motor consulta en la pisada), y el pie toca con un aviso de la animación (*anim notify*, la marca en la animación del momento en que el pie apoya), no con un temporizador: así el paso cae siempre con el pie que se ve. **Lo mojado: del núcleo.** El mismo material suena distinto según la lluvia de la franja y los días sin llover (`galsim_weather`: `rain`, `streak`, `dry_run`, que ya están).

| Suelo (material físico) | Dónde | Descalzo | Calzado (zapato de cuero blando, sin suela cosida ni clavos) | Mojado (llueve, o menos de 2 días sin lluvia) |
|---|---|---|---|---|
| **Tierra pisada** | La croa, entre casas, sendas | Planta blanda, sordo, casi sin agudos; algún grano de arena | Un poco más de roce (el cuero arrugado), sin taconazo | Pasa a **barro** si `streak` ≥ 2 o `dry_run` ≤ 1 |
| **Barro** | Croa y sendas con lluvia, el vado, los cercados | Chapoteo corto, succión al levantar el pie | Chapoteo y el cuero empapado que chasquea; más lento | Charcos: salpicadura |
| **Losa y granito** | Peñas, el umbral, la cantera, el lecho del arroyo | Casi nada: la planta en la piedra, un roce | Golpe blando del cuero en la piedra, nunca un taconazo | Resbala: más roce, algún paso corto |
| **Hierba** | Campos, prados, bordes | Roce de tallos, blando | Roce y aplastado | **Hierba mojada**: roce húmedo y agua que salpica a la pierna |
| **Monte** (tojo, brezo, xesta) | El monte que vuelve (`monte.md`), sendas del monte | Rama que cruje y raspa; tu persona va más despacio | Lo mismo con el cuero arañado | El tojo mojado suena menos y se pega |
| **Hojarasca y robledal** | El bosque, el otoño | Hoja seca que cruje, rama pequeña | Igual, más fuerte | Hoja mojada: blanda, sin crujido |
| **Suelo de la cabaña** | Dentro: tierra apisonada con helecho o brezo por encima (`decoracion…` §2.8, dormir) | Muy sordo, algo de helecho | Igual, algo más de roce | Nunca mojado; el barro que trae el pie se oye los 3–4 primeros pasos |
| **Agua** | El vado, el arroyo | Chapoteo hasta el tobillo, el agua contra la pierna | Igual, y el zapato que chapotea al salir | — |

**Descalzo o calzado** (indumentaria §2.6, [RECONSTRUCCIÓN]): **descalzo** en el trabajo de verano, cerca de casa y dentro de casa, y los niños casi siempre; **calzado** para el monte, de noche y en otoño e invierno lejos de casa. Propuesta para Unreal (S20-1, la revisa Iria): una función de la estación, el sitio de la franja (`galsim_life::site`, casa o fuera), la franja (de noche, calzado) y la edad (menores de 12, descalzos salvo en invierno en el monte), igual cada día para la misma persona. **Una sola regla para lo que se ve y lo que se oye:** los pies de tu persona se ven al mirar abajo (`primera-persona.md` §6), así que Xoán y yo leemos la misma tabla (`game/Datos/calzado.json`, por hacer; S20-1).

**Lo que cambia el paso:**
- **Andar, correr y cargar** (la carga es `acarrear`, `cuidar` con criatura en brazos, o el haz en la mano): correr acorta el paso y le da más golpe (+3 dB); cargar lo hace más lento y más pesado (+1,5 dB y algo más de graves por debajo de 300 Hz, no más volumen).
- **El cansancio** (§20.3): con el descanso bajo, el paso arrastra un poco (un roce después de cada pisada, −8 dB).
- **La cojera** (`GALSIM_SEQUEL_LAME` de `galsim_person_state::sequels`): un pie apoya más corto y el otro arrastra; el ritmo deja de ser parejo. Es la única cosa que el jugador oye siempre de su cuerpo, porque es para siempre.
- **El barro en el pie** al entrar a la cabaña: los 3–4 primeros pasos dentro llevan el barro (ver tabla).

**Variedad:** al menos **8 variantes** por suelo y por pie (descalzo o calzado), sin repetir la misma dos veces seguidas, con ±1 semitono y ±2 dB al azar (§7.2). **Nivel:** −24 dB bajo la referencia de §7.3 al andar; nunca por encima del lecho de lluvia.

### 20.3 La respiración y el esfuerzo, con mesura

**De dónde sale:** el descanso de tu persona (0–100) que deja la noche y gasta el día (`NeedsSystem`, ADR 0047), con sus dos umbrales de la agenda: por debajo de **35**, cansada; por debajo de **15**, agotada (`morning_level`). Hoy la interfaz C solo da la palabra del final del día (`galsim_person_state::tired`); para la primera persona hace falta el nivel de cada franja (Para Antía, abajo). Además: el frío (`cold_word`, la helada de `galsim_weather::frost`), la salud (`health`: catarro y mal de pecho dan **tos**, `in_bed` la deja en cama) y lo que hace la franja (`galsim_life::activity`).

| Estado | Qué se oye | Cuándo | Nivel |
|---|---|---|---|
| En reposo, descansada (≥ 35) | **Nada.** | Andando, de pie, sentada | — |
| Al cargar, cavar, cortar leña, moler o subir una cuesta | Respiración por la nariz, algo más honda, sin voz | Solo mientras dura el esfuerzo y 5–8 s después | −30 dB |
| Al correr | Respiración por la boca, rápida; al parar, se calma en 10–15 s | Correr, la persecución | −26 dB |
| Cansada (15–35) | La misma respiración, con algún suspiro largo al parar o al sentarse (sin voz) | Cualquier esfuerzo; un suspiro como mucho cada 2 minutos | −29 dB |
| Agotada (< 15) | Respiración pesada al menor esfuerzo; los gestos más lentos (la animación, no el sonido) | Siempre que se mueve | −27 dB |
| Frío (helada o frío de anoche) | Respiración corta y entrecortada por la nariz al empezar la mañana; si para, un temblor de mandíbula muy suave | La mañana, fuera de casa | −31 dB |
| Catarro o mal de pecho | **Tos** de vez en cuando (una o dos toses, nunca seguidas en bucle); con mal de pecho, más honda y con la respiración ronca al esfuerzo | Cada 1–3 minutos con catarro; cada 30–60 s con mal de pecho | −24 dB |
| Hambre (`hungry`, `hunger_days`) | Las tripas, muy rara vez (una vez cada 5–10 minutos de juego en la mañana con hambre) | Solo de mañana, en silencio | −34 dB |
| Golpe de la herramienta | **Un soplo sin voz** al soltar el golpe fuerte (hacha, azada, mazo), no en cada golpe: uno de cada 3–4 | Con el aviso de la animación | −30 dB |

**Lo que no:** nada de «¡uf!», «¡ah!», gruñidos, gemidos ni jadeos sonoros (eso es la voz, y la voz no está en U4a); nada de latido del corazón ni pitido de oídos.

**Por persona:** cuatro juegos de respiración (mujer, hombre, persona mayor, muchacho o muchacha de 12–15), elegidos por `galsim_fe_person::sex` y `age_years`. En la muestra solo hay uno de hombre (512741).

### 20.4 Las manos y las herramientas en los 12 gestos

Lo que se lleva en la mano, de `decoracion-y-objetos-personales.md` §2.8; las mallas, de `game/Fuentes/Herramientas/`. **Cada sonido va en el aviso de la animación del gesto** (el filo que entra, la piedra que va y vuelve), nunca en bucle con su propio reloj. En primera persona la herramienta está a 40 cm del oyente: se oye la madera del mango en la mano, no solo el golpe.

| Gesto | En la mano | Qué suena de cerca | La destreza (P70) |
|---|---|---|---|
| **Moler** (de rodillas) | La mano de piedra del molino de vaivén, con las dos manos | La piedra que va y vuelve sobre la muela (granito sobre granito, áspero), el grano que cruje debajo, la harina que cae al paño; las rodillas en la piel o el suelo al cambiar de postura | Sin destreza: el ritmo parejo; si el jugador va muy deprisa, el roce se vuelve irregular |
| **Acarrear** | Cesto de espalda con correas, haz atado a la espalda, **cántaro** a la cabeza con la rodilla de paño, o angarillas entre dos | El cesto que cruje a cada paso (mimbre), las correas; el haz que roza la espalda y alguna rama que suena; el agua que se mueve en el cántaro (y al llenarlo en el río, el gorgoteo y el barro de la orilla); al dejar la carga, el golpe sordo en el suelo | — |
| **Cavar** | **Azada de madera** de horcón (se golpea de arriba abajo) o palo de cavar (lo empuja el pie) | La madera que entra en la tierra (golpe sordo, sin metal), terrones que caen, una raíz que se rompe; el pie en el palo | — |
| **Segar** | **Hoz de hierro** (enmangue tubular) en la derecha, el manojo en la izquierda | El puñado de mies agarrado (roce seco), el corte de la hoz (un «chas» corto y limpio), las espigas que se dejan en el cesto | **El punto justo suena limpio**: un corte entero; a destiempo, un corte en dos tiempos con los tallos que se resisten. Sin campanitas ni tonos (`primera-persona.md` §8) |
| **Cuidar el ganado** | Vara de avellano (1,55 m), a ratos la honda | La vara en la hierba o en la grupa de una vaca (golpe blando), el animal que responde (§4); llamadas sin palabras (0020) | — |
| **Cortar leña** | **Hacha de hierro** de ojo, a dos manos | El silbido corto del hacha, el golpe en el roble (seco si está seco, sordo si está verde), la astilla que salta, el mango que vibra en la mano; romper ramas con la rodilla, el chasquido | **El buen golpe abre la madera** (golpe seco y la madera que se raja); el malo resbala (golpe de lado y un roce). La diferencia está en el sonido y en la animación, no en la interfaz |
| **Amasar barro** | Las manos y los pies, el cesto, el agua en una vasija | El barro pisado (succión), las manos que lo aprietan contra el zarzo (palmada húmeda), el agua que se vierte | — |
| **Poner postes** | Postes de roble, mazo y pisón de madera, cuñas, cuerda o correa, la azuela | El mazo de madera en la cabeza del poste (golpe grave y hueco), el pisón en la tierra del hoyo, la cuerda que se tensa y cruje (664929, §18), la azuela que levanta virutas | — |
| **Cuidar a un niño** | La criatura en brazos, a la cadera o envuelta; a menudo el huso a la vez | La criatura que respira, gorjea y alguna vez llora corto (nunca en bucle, §19); el paño o la piel que la envuelve; si hila, el huso | — |
| **Comer** | Cuenco de barro a mano o escudilla de madera; los dedos, el pan o la torta de cereal (de bellota en invierno o en años malos; Iria §20.11) o la cuchara de madera | La cuchara de madera contra el barro (golpe sordo, nunca metal), el pan que se parte, el cuenco que se posa en el banco; masticar **solo si se para a escucharse**: −36 dB y sin primeros planos | — |
| **Sentarse junto al fuego** | Nada o el huso | El cuerpo en el banco de tierra o en la piel (la lana que se dobla), el fuego delante (§20.6); si hila, el huso | — |
| **Dormir** | El lecho de helecho o brezo, el sayo encima (la piel, quien la tiene) | El helecho que cruje al echarse y al darse la vuelta, la lana del sayo que se ajusta; luego la casa de noche (fuego bajo, la respiración de los demás, la lluvia en la paja si llueve) | — |

**Hilar** (no está en los 12, pero lo hace media casa a la vez que otra cosa): el huso que gira con un zumbido suave de madera y barro (la fusayola) y la hebra que se estira. **Coger y dejar** la herramienta (`primera-persona.md` §7): un roce de la madera en la mano, y al dejarla, su golpe en el suelo o en el banco.

### 20.5 La ropa

**Seca:** el roce de la lana del sayo o del vestido con cada paso y cada gesto (188208), muy bajo (−32 dB), más con el sayo puesto que con la túnica sola; el cinturón de cuero apenas. **Nada de tintineo**: la fíbula de bronce no suena.

**Mojada** (indumentaria §2.13: la lana se oscurece, pesa más y cuelga, apelmazada): el roce pierde agudos y se vuelve más grave y más lento; al parar, alguna **gota** que cae del borde del sayo o del pelo; si va calzada, el cuero empapado en cada paso (§20.2); si va descalza, nada más que los pies. **De dónde sale:** llueve en la franja (`galsim_weather::rain`) y tu persona está fuera; mientras no esté seca (bajo techo junto al fuego, una franja), la ropa sigue mojada, como en el núcleo (`wet`). Al entrar en casa: el sayo que se quita y se cuelga junto al hogar (un roce pesado y el golpe blando en la pared o en el palo); al día siguiente, aún húmeda (§2.13), un poco más grave que seca.

### 20.6 Dentro de la cabaña

- **La pared** (§7.1): al cruzar el umbral, lo de fuera pierde los agudos por encima de unos 900 Hz y 10 dB en **1,5 s**, sin corte; al salir, al revés. La puerta es una piel colgada o un zarzo (Iria §12): roce de cuero o de madera, nunca un chirrido metálico.
- **La lumbre cerca:** el hogar es una fuente en su sitio, en el suelo, en el centro de la casa: crepitar continuo, algún chasquido, la leña que se asienta; más alto al echar leña o avivarlo; de noche, solo brasas (un siseo muy bajo). Lo oyes moverse alrededor al girar la cabeza. No hay chimenea: nada de tiro ni de rugido de estufa.
- **La sala:** pequeña, de tierra, zarzo y paja: reverberación muy corta y sorda (unos 0,4–0,5 s, sin agudos). Tu voz, tus pasos y el cuenco suenan cerca y secos.
- **La lluvia en la paja, encima de la cabeza** (`primera-persona.md` §13): con lluvia, un lecho blando y grave arriba, distinto del de fuera; con chubasco, más alto y con alguna gota que cae dentro cerca del poste. Con orballo, casi nada.
- **Los de casa:** sus voces cerca y sin palabras si no hablan contigo (§6), la criatura, el que duerme; el ganado si comparte la casa (no en el año 1: está en el cercado).

### 20.7 Al cambiar de vista: Tab, V, la rueda y «seguir»

| Cambio | Qué pasa con el sonido |
|---|---|
| **Tab a la vista de gestor** (≤ 1 s de corte, más un vuelo de 2–3 s que se puede saltar) | Lo de tu persona (pasos, respiración, ropa, manos) se funde a nada en **0,8 s** (§14.4) y no vuelve aunque la cámara pase cerca de ella: ya es una persona más, con sus sonidos de capa C. El oyente sube con la cámara y los lechos se cruzan en 3 s según la altura (§14.1); si estaba dentro de casa, el filtro de la pared se abre en 1,5 s al salir la cámara. **El mundo no se para** (U4 criterio 1): nada se corta ni vuelve a empezar (§14.3, bucles virtuales) |
| **Tab de vuelta a la persona** | Al revés: el mundo se acerca con el vuelo y, al llegar a los ojos, entra la capa de tu persona en 0,8 s, con el paso que lleve en ese momento |
| **V a tercera persona** (cámara al hombro, 3–5 m) | El oyente pasa a la cámara, pero **lo de tu persona se calcula desde su cuerpo**: sus pasos y sus manos bajan 4 dB y se colocan en el espacio (ya no están dentro de la cabeza); la respiración desaparece salvo la tos y la del agotamiento, que bajan 6 dB; la ropa, fuera. Dentro o fuera de casa lo decide **dónde está el cuerpo**, no la cámara (que puede quedar al otro lado del umbral) |
| **La rueda (Q)** | El mundo baja 4 dB mientras está abierta (como el panel, §15.8); el roce de cuero al abrir (`ui_rueda_roce`, §13.1) y la madera al elegir. No se para nada |
| **«Seguir con la tarea» (F)**, el tiempo deprisa | La capa de tu persona se calla en 0,8 s y queda **el sonido del trabajo como lecho** (la azada o la hoz en bucle suave, §14.3), con los lechos del tiempo siguiendo la hora; cuando algo corta (alguien se acerca, llueve), todo vuelve a tiempo normal en 0,8 s |

### 20.8 Qué lee del núcleo, qué pone Unreal y el presupuesto

| Dato | De dónde | Ya existe |
|---|---|---|
| Quién eres, la franja, la actividad, el sitio, si visitas | `galsim_game_life` (`person`, `slot`, `activity`, `site`, `visiting`) | Sí (bloque 5) |
| En qué casa estás | `galsim_fe_person::at_house` | Sí |
| Sexo y edad (juego de respiración, pies de niño) | `galsim_fe_person::sex`, `age_years` | Sí |
| Lluvia de la franja, helada, viento, días seguidos con y sin lluvia | `galsim_weather` (`rain`, `frost`, `wind`, `streak`, `dry_run`) | Sí (U1a) |
| Cansancio, frío, mojado, salud, cama, heridas, secuelas (cojera), hambre | `galsim_person_state` | Sí, pero **el cansancio y el mojado son los del final del día** |
| **El descanso al empezar cada franja (0–100)** y **si acaba la franja mojada** | `NeedsSystem::level_today` y el mojarse de la franja | **No** (Para Antía, 1) |
| Qué suelo pisa | Material físico de Unreal (capas del terreno de Xoán) | Unreal |
| Descalzo o calzado | `game/Datos/calzado.json` (S20-1), leído por Unreal para los pies y el sonido | Por hacer (Unreal) |
| Cuándo apoya el pie, cuándo entra el filo | Avisos de la animación (*anim notify*) de cada gesto | Unreal (con Xoán) |
| Dentro o fuera, la puerta | Volúmenes de la cabaña (*Audio Volume*, el volumen que aplica el filtro de la pared) | Unreal |

**En Unreal (MetaSounds):** un MetaSound por familia (pasos, respiración, ropa, manos) con sus entradas (suelo, mojado, calzado, carga, cansancio, frío, velocidad); los pasos y las manos los lanzan los avisos de la animación; la respiración y la ropa son fuentes continuas que el MetaSound sube o calla según las entradas. Todo con fundidos de 0,8 s (§14.4).

**Presupuesto de voces.** En primera persona la capa G (interfaz y primera persona) sube de 2 a **6** voces: pasos 2 (el paso que acaba y el que empieza), respiración 1, ropa 1, manos y herramienta 2 (el golpe y el roce). Salen de la capa C (16 → 12), porque dentro de la cabeza se oyen muchas menos fuentes de trabajo sueltas que desde la Calle: **el total sigue en 48** (§7.2). Peor caso: cargar leña bajo un chubasco en la croa (G 6, A 4, B 2, C 12, D 4, E 4 = 32). **Memoria:** pasos 8 suelos × 2 (descalzo y calzado) × 8 variantes de unos 0,4 s y 3 estados mojados ≈ **1 MB**; respiración 4 juegos × 6 estados × 10–20 s ≈ **2 MB**; manos de los 12 gestos y el huso, 6 variantes de cada sonido ≈ **1 MB**; ropa seca y mojada ≈ **0,3 MB**. Unos **4–5 MB** comprimidos en memoria, todo corto; nada en *streaming* salvo los lechos de §17.

### 20.9 La muestra: `docs/audio/castrolandin-primera-persona-cabana.ogg`

- **Qué es:** 32 s de un atardecer seco de principios de septiembre. Tu persona (un hombre: la respiración es de hombre) vuelve **descalzo** de la croa con un **haz de leña a la espalda**, aparta la **piel de la puerta**, entra, deja el haz junto a la pared y se **sienta en el banco** junto al hogar. Fuera: el lecho de calma de U1a, el murmullo sin palabras de la croa a unos 30 m, una vaca pequeña y ovejas lejos, el petirrojo (que vuelve a cantar en septiembre) y un perro muy lejos. A los 11,2 s, la puerta: lo de fuera pierde agudos y 10 dB en 1,5 s y entra la lumbre de cerca a la derecha; dentro, tres pasos sordos con la sala corta, el haz, la lana al sentarse, un suspiro largo y luego solo el fuego y la respiración que se calma.
- **Cómo se hace:** `docs/audio/mezcla_primera_persona.py` (numpy, semilla fija) con las vistas previas decodificadas a `<id>.raw`; ganancia hasta −18 LUFS, limitador sobremuestreado a 176,4 kHz y Vorbis `-q:a 4`, como siempre. Solo CC0 (`docs/audio/fuentes.md` §11 y `docs/licencias.md`); nada de síntesis.
- **Medida:** 32,0 s, 44,1 kHz, estéreo (451 KB); −18,3 LUFS integrados, pico real −1,4 dBFS, rango de sonoridad 6,6 LU; sin saturación (factor plano 0) ni NaN (`ebur128` y `astats` de ffmpeg). Por tramos, RMS: fuera −21,2 dBFS, la puerta −24,5, los pasos de dentro −25,0, sentarse −23,3, junto al fuego −22,2. Los chasquidos más cercanos del fuego, domados en su pista (no en la mezcla entera). **No la he escuchado**: medida por análisis, como las de §18 y §19.
- **Fuentes:** pasos descalzos 720441 (nuevo), hogar 734248 (nuevo), lana 188208, cuero 399540 (la piel de la puerta), respiración 512741, haz 787860, murmullo 465699, vaca 163727 (+1,5 semitonos), ovejas 210511, petirrojo 418425, perro 440865, `lecho_calma`.
- **Crítica:** los pasos descalzos son buenos (tierra y hierba seca de cerca, sin fondo), pero dentro son los mismos filtrados, no un suelo de tierra con helecho; el hogar es **una chimenea con tiro** de una cabaña de troncos, no un fuego en el suelo con el humo saliendo por la paja (suena más encerrado y más grave de lo que sería); el haz que se deja es el de palos que caen (787860), como en la apertura; **sentarse** es lana y un golpe grave sacado de un paso, sin banco de tierra; la respiración es una sola voz de hombre adulto. Sirve para juzgar el arco (fuera, la puerta, la lumbre, el cuerpo que se calma) y los niveles de lo propio frente al mundo, no los sonidos uno a uno. La grabación que falta está en `fuentes.md` §11.

### 20.10 Para Antía, Iria y Xoán

**Para Antía** (interfaz C; nada del núcleo cambia de comportamiento):
1. **El cuerpo de tu persona por franja:** una lectura pura nueva, por ejemplo `galsim_world_person_body(mundo, persona, galsim_person_body*)`, con `uint8_t rest[3]` (el descanso al empezar mañana, tarde y velada: `NeedsSystem::level_today`, el mismo que ya lee la vida) y `uint8_t wet[3]` (si acaba cada franja mojada, si el núcleo lo calcula por franja; si no, me vale la lluvia de la franja y yo pongo el «bajo techo» en Unreal). Con estructura fija sin relleno en `c_api_smoke.c`, como los bloques 1 y 2; leída de `galsim_game_life_world` para la franja que se vive. Es lo único que falta: lo demás (franja, actividad, sitio, casa, sexo, edad, tiempo, salud, secuelas) ya está.
2. **El paso de «seguir» (F):** que la foto diga cuándo corre el tiempo deprisa y cuándo vuelve, para fundir la capa de la persona (§20.7). Si ya lo sabe el `FGalSimWorker` por el reloj (`GalSimClock.h`), no hace falta nada del núcleo.
3. **Presupuesto:** la capa G sube a 6 voces en primera persona, a cuenta de la C (§20.8); el total sigue en 48. Unos 4–5 MB más en memoria. Si el presupuesto que fijaste no lo permite, dímelo y recorto variantes.

**Para Iria:**
1. **La regla del calzado** (S20-1, §20.2): descalzo en verano, cerca de casa y dentro; calzado en el monte, de noche y en otoño e invierno lejos de casa; menores de 12, descalzos salvo en invierno en el monte. ¿Vale como lectura de §2.6?
2. **El zapato que suena:** cuero blando, sin suela cosida ni clavos (§2.6): un roce, nunca un taconazo. ¿De acuerdo?
3. **La muestra:** descalzo a principios de septiembre cerca de casa, el haz de leña a la espalda, una piel colgada como puerta, sentarse en un banco de tierra junto a la pared (Estrabón III 3, 7, para los banquetes; a diario, [RECONSTRUCCIÓN] de §2.8). El petirrojo cantando en septiembre. ¿Algo que vetar?
4. **Comer:** cuchara de madera contra el cuenco de barro y el pan que se parte (§2.8). ¿Y los dedos en el cuenco, sin sonido? Lo dejo así salvo que digas otra cosa.
5. **Hilar:** el zumbido del huso con fusayola de barro. ¿Algún dato del peso de las fusayolas de la zona que cambie el tono (más pesada, más grave y lenta)?

**Para Xoán:** cada capa del terreno y cada malla pisable de la cabaña con su material físico (los ocho suelos de §20.2), y los avisos de pie y de filo en las animaciones de los 12 gestos y de andar, correr y cargar. Y los pies: si van descalzos o calzados lo dice la misma tabla que el sonido (S20-1).

### 20.11 Dictamen histórico (Iria, 25-12-2026): **apto con cambios**

Sin veto. Revisado §20 entero, la mezcla y `fuentes.md` §11 (la muestra no la he escuchado).

1. **S20-1, descalzo o calzado: vale.** Es la lectura de `indumentaria-y-aspecto.md` §2.6 y su tabla (descalzos casi todos en el trabajo de verano, pocos en invierno; zapato de noche, en el monte y con frío). Que conste como [RECONSTRUCCIÓN]: no se conserva ningún zapato castreño y Estrabón (III 3, 6–7) no habla del calzado; la analogía es etnográfica y centroeuropea (Dürrnberg). Un matiz: los niños, «descalzos casi todo el año» (indumentaria, los niños), así que la excepción de menores de 12 en invierno puede ampliarse a todo desplazamiento lejos de casa con helada, no solo al monte. Detalle; queda a criterio de Uxía y Xoán.
2. **El zapato: de acuerdo.** Cuero blando de una pieza, sin suela cosida, tacón ni clavos: roce y golpe blando, nunca taconazo. Los clavos en la suela (*caligae*) serían romanos y posteriores: fuera.
3. **La muestra: sin nada que vetar** en lo que se pretende (descalzo a primeros de septiembre cerca de casa, el haz a la espalda, la piel colgada, el banco corrido junto a la pared y el petirrojo, que canta en otoño). Dos condiciones, ya señaladas por Uxía: **(a)** el hogar de 734248 es una chimenea con tiro, y en la casa castreña no hay chimenea (el humo sale por la paja): no puede pasar a un recurso final ni a una demo pública; como marcador de trabajo, sí. **(b)** El banco: Estrabón (III 3, 7) lo describe para comer sentados por edad y rango; para el uso diario es [RECONSTRUCCIÓN] (`decoracion-y-objetos-personales.md` §2.8), y así debe decirlo el códice si se cita.
4. **Comer: con un cambio.** Pan sí hubo: Estrabón habla de pan de bellota y la arqueología da molinos de vaivén y cereal (trigo, cebada, mijo) dominante, con la bellota de complemento (`economia-dieta-y-calendario.md` §1 y §3). Lo que hay que corregir es la tabla de §20.4: **«pan (de bellota buena parte del año)» exagera** a Estrabón frente a lo que da la arqueología; mejor «pan o torta de cereal, y de bellota en invierno o en años malos» (gravedad media). En septiembre, recién segado, el pan sería de cereal. La cuchara de madera y los dedos en el cuenco son [RECONSTRUCCIÓN] (no se conserva madera); lo de dejar los dedos sin sonido me parece bien. Cuenco de barro hecho a mano: correcto para el 300 a. C. Gachas y caldos en el cuenco son lo más probable [RECONSTRUCCIÓN].
5. **Fusayolas: no tengo dato zonal verificado** de su peso. La biblia solo da el huso con fusayola en 30–80 g como [RECONSTRUCCIÓN] (`decoracion…`, tabla de §2.8) y fusayolas de piedra y de barro [SIN VERIFICAR] para Castrolandín. Mantén el zumbido de madera y barro, sin cambiar el tono por ahora; si un día queréis afinarlo, me lo pides como investigación (catálogos de fusayolas de Santa Trega o San Cibrao de Las).

**Resto de §20, sin anacronismos.** Metal solo en hoz, hacha y cuchillo de hierro; fíbula sin tintineo; puerta de piel o zarzo sin chirrido metálico; sin chimenea en la descripción; ganado fuera de la casa en el año 1; sin voz ni gore. Bien hecho.

**Provisionales de esta sección** (nombre de trabajo; Breogán las numera): **S20-1** la regla de descalzo o calzado, una sola tabla para la imagen y el sonido · **S20-2** lo de tu cuerpo, por debajo del mundo (pasos −24 dB, respiración −30 dB) y callado en reposo · **S20-3** sin voz en el esfuerzo: solo un soplo sin voz en uno de cada 3–4 golpes fuertes · **S20-4** la destreza se oye en el corte y el golpe, sin tonos de interfaz · **S20-5** en tercera persona, lo tuyo desde el cuerpo, −4 dB, sin respiración salvo tos y agotamiento · **S20-6** la capa G a 6 voces en primera persona, a cuenta de la C.
