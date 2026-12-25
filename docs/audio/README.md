# Audio de muestra

## `castrolandin-otono-llovizna.ogg`

**Una mañana de otoño en Castrolandín, hacia el 300 a. C.** Llovizna atlántica, la croa trabajando, un chubasco que llega y la entrada en una casa con el hogar encendido. Es una maqueta de cómo debe sonar el ambiente (diseño en `docs/diseno/sonido.md`), no audio final: está hecha con vistas previas comprimidas de Freesound y síntesis propia.

- **Duración:** 80 s · **Formato:** Ogg Vorbis, 44,1 kHz, estéreo, unos 120 kb/s (1,2 MB).
- **Nivel:** −18,2 LUFS integrados, pico −1,5 dBFS, rango de sonoridad 12,0 LU (rehecha el 16-12 tras la revisión de Iria) (medido con el filtro `ebur128` de ffmpeg). Sin muestras saturadas ni silencios por cortes; los únicos transitorios bruscos son los chasquidos del fuego (a partir del segundo 65), que son del sonido.
- **Cómo escucharla:** con auriculares; el estéreo sitúa a cada cosa (molino a la izquierda, cantería a la derecha, el bosque a la izquierda lejos).
- **Cómo rehacerla:** `docs/audio/mezcla_muestra.py` (Python con numpy; semilla fija). Necesita los sonidos de la tabla decodificados a `<id>.raw` (float32 estéreo, 44,1 kHz). Después: ganancia hasta −18 LUFS (`ebur128` de ffmpeg), limitador a −2 dB con remuestreo a 176,4 kHz y Vorbis `-q:a 4`.

### Revisión de Iria (16-12)

- **Aves de fondo (Freesound 521360), retiradas.** Se grabaron en Escocia y la ficha del autor no dice qué especies suenan («bird sounds in light rain in Scotland»). Desde la nube no puedo identificar con seguridad cada ave de un coro de fondo, y en el campo escocés son comunes especies que aquí no valen (el faisán, introducido). Regla nueva (`sonido.md` §4.3): fondo de aves solo con especies conocidas. Lo sustituye un **chochín** (*Troglodytes troglodytes*, autóctono, canta también en otoño), grabación de una sola especie en Isère (Francia); en su espectrograma solo hay sus estrofas, con el fondo 40 dB por debajo. Con el petirrojo, que ya estaba, son las dos aves que más cantan en un robledal atlántico en otoño. La llovizna de 28136 (norte de España) conserva su propio fondo.
- **Vaca (Freesound 163727):** antes no estaba procesada; ahora sí, como pide §4.1.

### Qué suena y cuándo

| Segundos | Qué | Origen | Licencia |
|---|---|---|---|
| 0–51 | Llovizna sobre los robles y bajo ellos, trueno muy lejano | Freesound 28136, «Regen_inhet_Bos_kort.wav», **HerbertBoland** (grabado en el norte de España) | **CC BY 4.0** |
| 9–16, 30–36 y 41–48 | Chochín cantando en el robledal (izquierda, lejos) | Freesound 734533, Sacha.Julien | CC0 |
| 0–55 | El río Gallo, abajo en el valle | Freesound 446019, BurghRecords | CC0 |
| 2 y 45 | Cornejas lejos | Freesound 56234, Q.K. | CC0 |
| 3–58 | Gente hablando en la croa, **sin palabras inteligibles** (filtrado a 150–650 Hz) | Freesound 465699, Breviceps | CC0 |
| 4–12 y 21–26 | Petirrojo (canta en otoño) | Freesound 418425, naturenotesuk | CC0 |
| 7–41 | **Molino de vaivén** en la puerta de una casa (izquierda) | Síntesis propia | — |
| 11 | Vaca en el cercado, **procesada como vaca pequeña** (+1,5 semitonos, sin graves; §4.1) | Freesound 163727, felix.blume; proceso propio | CC0 |
| 12–38 | **Cantería** en el parapeto (derecha): golpes y lascas | Síntesis propia + Freesound 179365, lolamadeus | CC0 |
| 18–41 | **Hacha** en el robledal, lejos (izquierda) | Freesound 753925, xkeril | CC0 |
| 19 y 22 | Ovejas | Freesound 210511, Yuval | CC0 |
| 23–45 | Niños jugando en la croa; risas en el 33 | Freesound 371377, goldkelchen; 342838, tuhinpaul | CC0 |
| 26 y 39 | **Piedras que ruedan** del montón y caída de una más grande | Freesound 567251 y 567249, iwanPlays | CC0 |
| 29–38 | Perro lejano que avisa | Freesound 440865, v23 | CC0 |
| 35 | Cabra | Freesound 581240, Kinoton | CC0 |
| 42–52 | Mazo de madera clavando estacas del cercado | Freesound 535629, leo153 | CC0 |
| 44 | Cerdo | Freesound 257858, tompallant | CC0 |
| 20–80 | Viento en las hojas; la racha fuerte en el 45–55 anuncia el chubasco | Freesound 276294, Sandermotions | CC0 |
| 47–80 | **Chubasco** | Freesound 26220, Walter_Odington | CC0 |
| 50–71 | Truenos que ruedan | Freesound 778374, BlondPanda | CC0 |
| 58–64 | Alguien corre por el barro a refugiarse | Freesound 231317, jonccox | CC0 |
| 66 | **Entramos en la casa:** lo de fuera se vuelve sordo (la lluvia, ahora en la paja) | Proceso propio | — |
| 66–80 | El hogar encendido; el molino sigue dentro | Freesound 414767, samarobryn; síntesis propia | CC0 |

**Atribución obligatoria (CC BY 4.0):** «Regen_inhet_Bos_kort.wav» de HerbertBoland, https://freesound.org/people/HerbertBoland/sounds/28136/, licencia https://creativecommons.org/licenses/by/4.0/. Recortado, mezclado y procesado.

### Lo que hay que mejorar (crítica propia)

- Las vistas previas a 128 kb/s pierden detalle en los agudos de la lluvia; con los originales sonará más limpio.
- El murmullo viene de una sala grande: aunque está filtrado, suena a interior. Hace falta grabar *walla* exterior sin palabras.
- El molino sintético es creíble de lejos, pero de cerca necesita una grabación real de piedra sobre piedra.
- Falta el goteo de los aleros de paja y la lluvia sobre paja de verdad (dentro de casa es lluvia exterior filtrada).

## `castrolandin-invierno-temporal.ogg`

**Una noche de enero en Castrolandín, hacia el 300 a. C., con temporal atlántico.** Contrasta con la de otoño: nadie trabaja, casi nadie habla. Se oye desde dentro de una casa: el temporal sordo tras las paredes de postes y barro y la paja, el hogar cubierto para la noche, un viejo que tose dormido. Caen piedras del montón de las defensas a medio hacer, avisa el perro, alguien abre la puerta (el temporal entero entra 13 s) y la cierra. Luego pasa el frente: goteo del alero, el cárabo y, muy lejos, los lobos. El silencio también suena.

- **Duración:** 75 s · **Formato:** Ogg Vorbis, 44,1 kHz, estéreo, unos 115 kb/s (1,1 MB).
- **Nivel:** −18,2 LUFS integrados, pico −1,7 dBFS (sin muestras saturadas ni valores no numéricos; `astats` de ffmpeg), rango de sonoridad 17,1 LU **a propósito**: la puerta abierta llega a −12 LUFS a corto plazo y la calma final baja a −30. En el juego, esa calma iría sobre el resto de la mezcla; aquí se deja tal cual para que se note el contraste.
- **Cómo rehacerla:** `docs/audio/mezcla_invierno.py`, igual que la de otoño (semilla fija). Con auriculares: el perro y los lobos a la derecha, el cárabo a la izquierda, la puerta a la derecha.

### Qué suena y cuándo

| Segundos | Qué | Origen | Licencia |
|---|---|---|---|
| 0–62 | Temporal: rachas en el monte y los matorrales, sordas tras las paredes de postes y barro; se calma entre 47 y 62 | Freesound 656680, Kinoton | CC0 |
| 0–62 | Lluvia fuerte fuera y, dentro, **lluvia en la paja** (filtrada, apagada) | Freesound 26220, Walter_Odington; filtro propio | CC0 |
| 0–62 | La casa «respira» con el viento (golpes graves de las rachas en la cubierta) | Síntesis propia | — |
| 0–75 | El hogar cubierto: brasas y algún chasquido | Freesound 414767, samarobryn | CC0 |
| 3 | Trueno lejano | Freesound 778374, BlondPanda | CC0 |
| 8, 19, 31 y 44 | Crujidos de la madera del tejado en las rachas | Síntesis propia (fricción por pulsos sobre resonancias de madera) | — |
| 12 | Un viejo tose dormido | Freesound 743360, qubodup | CC0 |
| 25 | **Piedras que caen** del montón de piedra de las defensas a medio hacer (en el año 1 la casa es de postes y barro, no de piedra; revisión de Iria, 16-12) | Freesound 567249, iwanPlays | CC0 |
| 27–35 y 37–45 | El perro avisa desde el cercado | Freesound 440865, v23 | CC0 |
| 33 | Se abre la puerta (de madera, sobre quicio) [RECONSTRUCCIÓN] y entra el temporal sin filtro | Síntesis propia | — |
| 37–58 | Truenos que ruedan | Freesound 778374, BlondPanda | CC0 |
| 41 | La vaca, inquieta en la cuadra (procesada como vaca pequeña) | Freesound 163727, felix.blume; proceso propio | CC0 |
| 46 | Se cierra la puerta | Síntesis propia | — |
| 52–75 | Goteo del alero junto a la puerta | Freesound 459983, florianreichelt | CC0 |
| 57 y 66 | Cárabo (*Strix aluco*), en el robledal | Freesound 688869, Elanor1995 | CC0 |
| 62 | Lobos, adultos y jóvenes, muy lejos en el monte | Freesound 753896, Sacha.Julien | CC0 |

Todas son CC0: esta muestra no exige atribución. Licencias leídas en la página de cada sonido el 16-12.

**Base para la época:** cárabo, lobo y perro en §4.2 y §4.1 de `sonido.md`; ganado en la cuadra en invierno (§4.1); sin gallos ni campanas. La puerta de madera girando sobre un quicio es [RECONSTRUCCIÓN] (→ Iria: confirmar umbrales con agujero de quicio en castros).

### Lo que hay que mejorar (crítica propia)

- Los lobos son solo 3,3 s y de un aullido inducido; para el juego hacen falta coros más largos (Iberia, CC0) o grabación propia.
- El viento es de matorral, no de robledal: falta un temporal en robles grandes y el silbido en las piedras.
- La lluvia en la paja es lluvia filtrada; hay que grabar lluvia sobre una cubierta vegetal de verdad (lo mismo que en otoño).
- Muchos graves (viento y golpes de racha): en altavoces pequeños se pierden y en auriculares pesan; se ajustará en la mezcla dinámica de Unreal.
- Falta la respiración de los que duermen y algún movimiento en las camas: hace falta grabarlo.

## `castrolandin-verano-siega.ogg`

**Una tarde de julio en Castrolandín, hacia el 300 a. C.: la siega del cereal de invierno.** Se oye desde el borde del campo, en la ladera bajo la croa. Hace calor y casi no hay viento: tres segadores cortan a hoz (uno cerca a la derecha, otro a la izquierda y otro lejos), paran a enderezarse y a atar los haces, y hablan poco y sin palabras que se entiendan. Encima, la alondra; por el rastrojo pasan las golondrinas cazando; los grillos no paran. El ganado está arriba, en el monte (julio: «ganado en el monte», calendario), y solo se oye muy lejos. Contrasta con las otras dos: es la estación del trabajo de todos y del aire seco, sin lluvia.

- **Duración:** 80 s · **Formato:** Ogg Vorbis, 44,1 kHz, estéreo, unos 129 kb/s (1,3 MB).
- **Nivel:** −18,0 LUFS integrados, pico −2,1 dBFS (verdadero −2,0 dBTP), rango de sonoridad 4,2 LU (es un ambiente estable: el calor no tiene sobresaltos). Sin muestras saturadas ni valores no numéricos (`ebur128` y `astats` de ffmpeg). Los saltos bruscos de muestra a muestra son los chasquidos de la paja al cortarla, que vienen así en la grabación original.
- **Cómo rehacerla:** `docs/audio/mezcla_verano.py`, igual que las otras (semilla fija): ganancia +12,4 dB hasta −18 LUFS, limitador a 0,75 (−2,5 dB) sobremuestreado a 176,4 kHz y Vorbis `-q:a 4`. Con auriculares: el segador cercano y las abejas a la derecha, el robledal y la paloma a la izquierda, las golondrinas cruzan de un lado a otro.

### Qué suena y cuándo

| Segundos | Qué | Origen | Licencia |
|---|---|---|---|
| 0–80 | Viento flojo en el cereal maduro (sin graves de micrófono) | Freesound 38976, Uganda | CC0 |
| 0–80 | El robledal del borde del campo, lejos a la izquierda | Freesound 276294, Sandermotions | CC0 |
| 0–80 | El río Gallo, muy bajo (en julio lleva poca agua) | Freesound 446019, BurghRecords | CC0 |
| 0–80 | **Grillos de campo**, cinco machos a 6–60 m | Síntesis propia [RECONSTRUCCIÓN] | — |
| 3–31 | Abejas en el brezo del linde (derecha) | Freesound 407172, Spyboticer | CC0 |
| 4–48 | **Alondra** cantando alta sobre el campo | Freesound 387426, Kinoton | CC0 |
| 3–74 | **Siega con hoz de hierro**: tres segadores con su propio ritmo (cerca 1,45 s, medio 1,7 s, lejos 1,6 s entre cortes), con pausas a 21–25, 29–34, 36–41, 44–49, 55–58 y 64–67 | Freesound 81721, silencyo; 705228, hadescolossus; reordenados | CC0 |
| 22, 30, 37 y 64 | Se recoge un haz y se ata con unas pajas retorcidas | Freesound 776155, soundandmelodies | CC0 |
| 6–33 y 40–67 | Los segadores hablan, **sin palabras inteligibles** (150–650 Hz) | Freesound 465699, Breviceps | CC0 |
| 8 y 61 | Paloma torcaz en el robledal | Freesound 607224, D4XX | CC0 |
| 13–22 y 51–60 | **Golondrinas** que cruzan el rastrojo cazando insectos | Freesound 640200, bruno.auzet | CC0 |
| 18, 20 y 57 | **Busardo ratonero** muy alto | Síntesis propia [RECONSTRUCCIÓN] | — |
| 27–39 | Gorriones en el borde de la croa | Freesound 404663, straget | CC0 |
| 35 | Vaca en el monte, muy lejos (procesada como vaca pequeña) | Freesound 163727, felix.blume; proceso propio | CC0 |
| 41 | Cornejas | Freesound 56234, Q.K. | CC0 |
| 46 | Niñas que espigan y se ríen, lejos | Freesound 342838, tuhinpaul | CC0 |
| 52 | Ovejas en el monte | Freesound 210511, Yuval | CC0 |
| 70 | El perro del pastor, muy lejos | Freesound 440865, v23 | CC0 |

Todas son CC0 o síntesis propia: esta muestra no exige atribución. Licencias leídas en la página de cada sonido el 16-12.

**Base para la época y qué es reconstrucción:**
- **Siega en verano:** [RECONSTRUCCIÓN] con respaldo parcial (siega de junio a agosto; julio, provisional: `economia-dieta-y-calendario.md`, fila `siega_invierno`). **Hoz de hierro:** generalización del hierro en los ss. V–IV a. C. [CONSENSO]; hay una hoz de hierro de enmangue tubular en Torroso (Mos), de finales del s. VII a. C. (De la Peña Santos 1992, p. 381), pero ninguna comprobada del Hierro II: la del 300 a. C. es [RECONSTRUCCIÓN] coherente (`economia-dieta-y-calendario.md`, «Respuestas a Uxía»). El corte suena a paja, no a metal: no hay afilado ni golpes de hierro.
- **Sin trilla:** esta muestra no la lleva. Para otra: varas sueltas sobre suelo duro, a pocas manos, como [RECONSTRUCCIÓN]; ni mayal ni trilla con animales (respuesta de Iria, mismo documento).
- **Sin cigarras** (§4.2): grillo de campo, abejas y nada más. Grillos y busardo sintetizados con parámetros aproximados [SIN VERIFICAR].
- **Aves:** alondra, golondrina, gorrión, paloma torcaz, corneja y busardo, todas autóctonas y en la lista de §4.3 (la paloma torcaz y el busardo, en «bosque» y «monte»), como [RECONSTRUCCIÓN]. Todas de grabaciones de una sola especie o sintetizadas. Ni vencejos (543683, descartado), ni tórtolas.
- **Atar los haces con pajas retorcidas** y que las niñas espiguen detrás de los segadores: [RECONSTRUCCIÓN], sin fuente del Noroeste antiguo. Los haces se siguen de segar con hoz. Lo de espigar tiene una analogía asturiana moderna que no he podido verificar [SIN VERIFICAR]. Si la escanda se cosechaba arrancando la espiga (*mesorias*, también sin verificar), no habría haces de escanda; la hoz sigue valiendo para la cebada y el trigo desnudo.

### Lo que hay que mejorar (crítica propia)

- La siega sale de solo 15 cortes reordenados: con atención se oye la repetición. Hace falta grabar siega a hoz de verdad, larga y con varias personas.
- Falta el **canto de trabajo** sin palabras (§6): no lo he sintetizado porque una voz sintética suena falsa; grabación propia.
- Los grillos sintéticos son correctos de lejos, pero demasiado regulares de cerca; y en julio el grillo de campo ya canta menos: lo propio de la tarde serían también saltamontes del prado y, al anochecer, la chicharra verde. Falta saber qué especies, con un atlas: no se ha podido consultar ninguno (Iria, «Respuestas a Uxía», 3); la chicharra verde, si entra, al atardecer y de noche, no de día en el campo segado.
- El murmullo sigue siendo de interior filtrado (como en otoño).
- Falta el silencio del calor «de verdad» (el mediodía casi mudo de §3.1): esta es la tarde, con algo más de vida.

## `menus-recorrido-interfaz.ogg` e `interfaz/`

**La capa de sonido de la interfaz, recorriendo la maqueta de menús** (`docs/maquetas/menus/index.html`): inicio con el mundo de fondo, elegir campaña, abrir la ficha, empezar, el cuerno de la asamblea desde la croa, abrir el panel y votar, la rueda del modo persona, la pausa (el mundo baja y se apaga) y guardar. Guion segundo a segundo en `docs/diseno/sonido.md` §13.3.

- **Rehecha el 16-12 con grabaciones reales** (decisión 0040 §5): madera (claves), lana, losa, cuero, caja de madera y un cuerno de vacuno de unos 70 cm, todo CC0 de Freesound (`fuentes.md` §6). Lo que aún pide una grabación mejor está en `sonido.md` §13.1, columna «¿Final?».
- **Duración:** 42 s · Ogg Vorbis, 44,1 kHz, estéreo. **Nivel:** −22,7 LUFS integrados (a propósito más bajo que las de ambiente), pico −5,3 dBFS, sin saturación ni NaN (`ebur128`, `astats`).
- **Sonidos sueltos** (`interfaz/`, mono): `ui_madera_elegir`, `ui_pano_abrir`, `ui_piedra_confirmar`, `ui_rueda_roce`, `ui_guardado` y `mundo_cuerno_asamblea`. Sin banda sonora (fase de pulido).
- **Cómo rehacerla:** decodificar las vistas previas de `fuentes.md` §6 a `<id>.raw` y `castrolandin-otono-llovizna.ogg` a `amb.raw` (float32 estéreo, `ffmpeg -i … -f f32le -ac 2 -ar 44100`), `python3 -I interfaz_grabada.py <dir> amb.raw <salida>`, y codificar `recorrido.raw` con el limitador sobremuestreado (`aresample=176400,alimiter=limit=0.79:level=false,aresample=44100`) y Vorbis `-q:a 4`; los sueltos, `-q:a 5`.
- **Archivo:** la primera versión, de síntesis propia, está en `archivo-sintesis/` (`interfaz.py`, los `.ogg` sueltos y `menus-recorrido-interfaz-sintesis.ogg`). Es solo un marcador: no se usa.

## `castrolandin-camara-niveles.ogg`

**Lo que se oye según dónde esté la cámara** (decisión 0040 §5): la misma mañana de otoño en Castrolandín con la cámara que baja de la comarca (1500 m) al castro, a la calle y a la primera persona, y vuelve a subir. De lejos, solo lechos y señales lejanas (cuerno, perro, hacha); al acercarse, cada fuente por separado; en primera persona, además, pasos, respiración, ropa, tu mazo y la conversación de al lado. Al subir, las cosas se van más arriba de donde entraron (histéresis). Diseño y guion por segundos en `docs/diseno/sonido.md` §14.

- **Duración:** 56 s · Ogg Vorbis, 44,1 kHz, estéreo (790 KB). **Nivel:** −20,2 LUFS integrados, pico −1,3 dBFS, rango de sonoridad 13 LU a propósito (la comarca, muy baja; la primera persona, cerca). Sin saturación ni NaN.
- **Solo grabaciones** (CC0), sin síntesis: `docs/licencias.md`.
- **Cómo rehacerla:** `python3 -I camara_lod.py <dir> lod.raw` y codificar como se dice en `sonido.md` §14.7. Con auriculares: la cantería a la izquierda, el mazo a la derecha y la conversación a tu derecha en primera persona.

## `castrolandin-atentos-robo-alba.ogg`

**La etapa 4 de C1 en sonido** (`sonido.md` §15): una noche de primavera en «Atentos» junto al encierro, el robo con aviso, la partida que sale «ya» y el alba con el encierro medio vacío. Oyente: el vigía.

| Segundos | Qué suena |
|---|---|
| 0–23 | La noche: viento en el robledal, el río abajo, los fuegos tapados tras una pared (derecha), el cárabo (izquierda, 3 y 16,5), el ganado que se mueve en el encierro y un mugido bajo (11), los pasos del vigía (7,5) |
| 23 | **El silencio se rompe:** el perro, lejos a la derecha, por donde vienen |
| 25,5–40 | Una vaca muge alto y cerca; pezuñas que se alejan a la derecha perdiendo agudos; el perro sigue; una vaca robada llama desde lejos (31) |
| 29 | El vigía corre al hueco del cercado |
| 32,5 | **El aviso:** el cuerno, dos toques, desde el encierro (→ Iria, `sonido.md` §15.1 regla 6) |
| 35,5–41 | El castro despierta: voces sin palabras, gente que corre |
| 42–47 | **La partida sale «ya»:** tres que corren hacia la derecha y se pierden; el perro va con ellos |
| 48,5 | Una vaca que queda en el encierro llama; nadie responde |
| 51–56 | Corte a negro (en el juego, la noche pasa) |
| 56–82 | **El alba:** mirlo y petirrojo, pocas pezuñas, la misma vaca que llama (58,5; 67; 75,5) sin respuesta, un fuego que se reaviva cerca, voces bajas sin palabras |

- **Duración:** 82 s · Ogg Vorbis, 44,1 kHz, estéreo (1 MB). **Nivel:** −19,9 LUFS integrados (la noche, a propósito más baja que las de día), pico real −4,8 dBFS, rango de sonoridad 21 LU (a propósito), sin saturación ni NaN (`ebur128`, `astats`).
- **Solo grabaciones** CC0, sin síntesis (`docs/licencias.md`, `fuentes.md` §7).
- **Cómo rehacerla:** decodificar las vistas previas a `<id>.raw` y `interfaz/mundo_cuerno_asamblea.ogg` a `cuerno.raw` (float32 estéreo, 44,1 kHz), `python3 -I mezcla_atentos.py <dir> atentos.raw` y codificar con `volume=5.3dB,aresample=176400,alimiter=limit=0.79:level=false,aresample=44100` y Vorbis `-q:a 4`. Con auriculares: el perro y el arreo a la derecha, el cárabo a la izquierda.

## `castrolandin-monte-quema.ogg`

**M1 en sonido** (`sonido.md` §16), **v2 tras la revisión de Iria** (§16.10, 18-12): la mañana del cortafuegos con hoz o podadera, la quema de invierno que se prende con brasas del hogar y haces de brezo, el viento que cambia y el fuego que salta, un tejado que arde en el castro y el monte quemado al día siguiente. Oyente: uno de la cuadrilla, en la faja; en el tejado, junto a la casa de al lado.

| Segundos | Qué suena |
|---|---|
| 0–17 | **La mañana:** viento flojo, el río lejos, dos personas rozando con hoz o podadera (una cerca a la izquierda, otra más lejos a la derecha), la tarabilla (2,5 y 9), cornejas lejos (12), voces bajas sin palabras |
| 16–19 | Fundido (en el juego, la mañana pasa a la tarde) |
| 18–24 | **Prender (nuevo):** tres personas a lo largo de la faja, una tras otra (18, 20, 21; cada vez más lejos y a la derecha): el roce del haz, dos soplidos sobre la brasa y el primer crepitar que prende |
| 22–44 | **La quema que se lleva bien:** el fuego crece delante (rumor grave y crepitar), la cuadrilla con voces tranquilas, golpes de rama en los bordes (27, 33,5, 39) y **tierra echada sobre las brasas** (30,5 y 41, nuevo), la tarabilla más lejos |
| 44–59 | **El viento cambia:** sube una racha desde la derecha, el fuego ruge y gira a la derecha (salta al trozo de al lado), voces más altas, carreras por el borde, golpes de rama a la vez y otra palada de tierra (53,5) |
| 59–62,5 | Fundido corto (la misma tarde, en el castro) |
| 61–81 | **El tejado que arde (nuevo, §16.6):** delante a la derecha, el siseo seco de la paja que crece deprisa y un rugido corto que luego baja; a la izquierda, cerca, los vecinos **golpean con palos la paja** de la cubierta de al lado, en tandas; **dos vasijas de agua** echadas sobre ella (70 y 77); **voces de aviso** lejanas sin palabras y carreras entre las casas. Nadie intenta apagar la casa que arde |
| 81–84 | Corte a negro (en el juego, la noche pasa) |
| 85–106 | **El monte quemado:** un soplo grave sin roce de matas, el río, brasas que crepitan muy bajo, cornejas que bajan (90), la tarabilla (95 y 101), pasos lentos de alguien que va a mirar (98) |

- **Duración:** 106 s · Ogg Vorbis, 44,1 kHz, estéreo (1,5 MB). **Nivel:** −19,9 LUFS integrados, pico real −1,7 dBFS, rango de sonoridad 16 LU (a propósito), sin saturación (factor plano 0) ni NaN, y sin más silencio que el corte de 83–84 (`ebur128`, `astats`, `silencedetect` de ffmpeg). **No la he escuchado**: medida y cribada por análisis.
- **Solo grabaciones** CC0, sin síntesis (`docs/licencias.md`, `fuentes.md` §8). El fuego es de pino, la hoz es de hierba, la tierra cae de una pala (probablemente de metal: solo se usa la caída), el soplido es de soplar polvo de una lente, los golpes son de palo en hierba alta y el agua cae sobre césped: todo marcadores hasta la grabación propia.
- **Cómo rehacerla:** decodificar las vistas previas a `<id>.raw` (float32 estéreo, 44,1 kHz), `python3 -I mezcla_quema.py <dir> quema.raw` y codificar con `volume=13.6dB,aresample=176400,alimiter=limit=0.79:level=false,aresample=44100` y Vorbis `-q:a 4`. Con auriculares: el fuego se va a la derecha al escaparse, y en el tejado los palos y el agua están a la izquierda.

## `u1a/`: lechos del tiempo para el primer vuelo en Unreal (19-12)

Cuatro lechos de **120 s en bucle sin costura** (calma, viento, orballo, lluvia; el temporal es lluvia + viento) y ocho sueltos (tres truenos, tres petirrojos, dos cárabos) para la parada U1a de la demo (`sonido.md` §17). No son una escena: es material para que Unreal lo funda según el tiempo del núcleo.

- **Formato:** Ogg Vorbis q3, 44,1 kHz, estéreo; 6,8 MB en total (cada lecho, 1,5–1,6 MB).
- **Cambios tras la revisión de Iria (19-12, `sonido.md` §17.7):** la lluvia es ahora 651189 (bosque del Harz) en vez de 26220 (tercer piso, con canalón), y las dos cornejas (56234, sin especie ni lugar) salen hasta tener una grabación identificada. Lo retirado, en `u1a-retirados/`.
- **Nivel:** calma −30, orballo −27, viento −23, lluvia −22 LUFS; truenos −24, aves −30. Pico real de los lechos ≤ −7,8 dBTP; sin saturación ni NaN. La vuelta del bucle, comprobada al decodificar (sin escalón de nivel en ventanas de 50 ms ni salto de muestra fuera de lo normal).
- **Cómo rehacerlo:** `python3 -I docs/audio/mezcla_u1a.py <rawdir> <tmp>` (vistas previas decodificadas a `<id>.raw`, float32 estéreo 44,1 kHz) y `sh docs/audio/render_u1a.sh <tmp> docs/audio/u1a` (ganancia a su nivel y Vorbis; sin limitador, para no romper el bucle).
- **Licencias:** `docs/licencias.md` («Lechos y sueltos de U1a»). `lecho_orballo.ogg` lleva **CC BY 4.0** (28136, HerbertBoland): atribución obligatoria.
- **Crítica propia:** un solo lecho por estado en todo el año; el río es el mismo en los cuatro; vistas previas de 128 kb/s; la calma, sin aves dentro del bucle (las ponen los sueltos, para que a los 2 minutos no se oiga repetir el mismo canto).

## `castrolandin-colocar-sitio.ogg` (U3b, 25-12)

**Colocar en sonido** (`sonido.md` §18.2): una mañana de mayo en la croa. Oyente: el organizador, con la cámara de gestión cerca del suelo.

| Segundos | Qué suena |
|---|---|
| 0–4 | El lecho: viento flojo, el río abajo, el mirlo; lejos, un mazo y piedra que se labra, voces bajas sin palabras |
| 4,5 · 6,3 · 8,2 | **Pasar por encima** de tres sitios marcados: el «tic» del cordel (se puede), muy bajo |
| 10,2 | **No se puede** (rayado): una estaca sorda que no entra, sin resonancia |
| 12,4 | **Elegir** el sitio: la estaca que entra, seca y cerca (lo más alto de la interfaz) |
| 13,6–18,2 | La casa siguiente se enciende en la tarjeta (paño); dos pasadas y elegir |
| 21–26 | **Pintar** un campo: siete trazos suaves de roce (uno por trazo, nunca seguido) |
| 27,4 | Confirmar: piedra sobre losa |
| 29,5–33,5 | Fundido (en el juego, la noche pasa) |
| 34–58 | **En el mundo, a la mañana siguiente:** pasos, dos de la casa que hablan bajo, la estaca del centro con siete golpes de tronco, el cordel que se tensa alrededor, y otra estaca en el borde, más lejos a la derecha |

- **Duración:** 58 s · Ogg Vorbis, 44,1 kHz, estéreo (0,8 MB). **Nivel:** −21,3 LUFS integrados, pico real −1,7 dBFS, rango de sonoridad 11 LU; sin saturación (factor plano 0) ni NaN; sin más silencio que el corte de 31,5–32,5 s (`ebur128`, `astats`, `silencedetect`). **No la he escuchado**: medida y cribada por análisis.
- **Solo grabaciones** CC0 y la interfaz propia (`fuentes.md` §9, `docs/licencias.md`). La estaca es un poste golpeado con un tronco en Tierra del Fuego (solo el golpe; las aves de entre golpes, fuera) y el cordel, una cuerda gruesa: marcadores.

## `castrolandin-cercado-robo-pelea.ogg` (U3c, 25-12)

**El robo con pelea en el cercado y el encuentro del alba** (`sonido.md` §18.3–§18.5). Oyente: alguien de la casa robada, junto al cercado; al alba, uno de la partida.

| Segundos | Qué suena |
|---|---|
| 0–11 | **La noche de otoño:** viento, el río abajo, los fuegos tapados tras una pared (derecha), el cárabo (2,5), el ganado tranquilo en el cercado |
| 11 | El perro levanta la cabeza: un gruñido y un ladrido seco, por la derecha |
| 12,5–18 | **El ganado inquieto**; una vaca muge alto (14); estacas del cercado que se mueven (15,3, 16,1); pezuñas que salen; el perro sigue |
| 19–23 | **Salen dando voces:** llamadas cortas sin palabras de uno cerca y de dos más que acuden, y **dos mujeres** (20,1 y 21,3); carrera; un **tizón** del hogar que crepita cerca y, al agitarlo (23,2), crece con el soplo del aire |
| 24–29 | **La pelea corta y confusa** (un asalto): palos que chocan, palos que cortan el aire, dos piedras, gritos cortos (una mujer a 25,3); **alguien cae en la hierba** (28,3) y respira con esfuerzo. Ni lanza ni *caetra* (Iria, `conflictos.md` §17.12) |
| 27–36 | **El ganado se espanta** hacia la derecha; los ladrones huyen corriendo con parte del rebaño; el perro tras ellos; una vaca robada llama desde lejos (35) |
| 36–51 | Después: respiraciones, voces bajas sin palabras, el tizón, las vacas que quedan se calman |
| 51–56 | Corte a negro (en el juego, la noche pasa) |
| 56–71 | **La partida en el rastro al alba:** petirrojo lejos (en otoño el mirlo no canta), pasos rápidos en hierba mojada, respiración, el perro; el rebaño robado se oye delante (65) |
| 71–75 | **El encuentro:** todo se para; respiraciones y el ganado |
| 75–79 | **Sueltan el ganado y huyen** monte arriba: un grito lejos, carreras que se alejan a la derecha, pezuñas que se dispersan |
| 80–104 | **Dejarlos ir:** la elección de la tarjeta (madera, muy baja), pasos hasta las vacas, una vaca que llama, voces bajas, y el ganado que vuelve hacia la izquierda; el petirrojo |

- **Duración:** 104 s · Ogg Vorbis, 44,1 kHz, estéreo (1,4 MB). **Nivel:** −21,2 LUFS integrados, pico real −2,0 dBFS, rango de sonoridad 14 LU (a propósito: la noche quieta frente a la pelea); sin saturación ni NaN; sin más silencio que el corte de 52,4–56,3 s. **No la he escuchado**: medida y cribada por análisis.
- **Solo grabaciones** CC0 (`fuentes.md` §9 y anteriores). **v2 tras Iria (`sonido.md` §18.12–§18.13):** los gritos de hombres van al revés, ×0,85, por debajo de 600 Hz y en llamadas cortas; la voz de mujer es un solo grito de estudio (852535); la estaca, sin las aves (seis golpes limpios con paso bajo de 1,2 kHz). Marcadores: los gritos, la voz de mujer, la caída ( un golpe de palo en hierba seca una octava abajo) y el tizón (fuego de leña de chimenea y un palo que corta el aire).
- **Cómo rehacer las dos:** decodificar las vistas previas a `<id>.raw` y `interfaz/ui_*.ogg` a `ui_*.raw` (float32 estéreo, 44,1 kHz), `python3 -I mezcla_u3.py colocar|cercado <dir> salida.raw` y codificar con `volume=17.7dB` (colocar) o `volume=12.6dB` (cercado) `,aresample=176400,alimiter=limit=0.79:level=false,aresample=44100` y Vorbis `-q:a 4`. Con auriculares: en el cercado, el perro, el robo y la huida a la derecha; al alba, el ganado vuelve hacia la izquierda.

## La apertura de 60 s: la llegada desde Alto do Castro (`castrolandin-apertura-llegada.ogg`, 25-12)

**La apertura de la demo** (`demo-unreal.md` §17.2, `sonido.md` §19.2), un día de calma del 20 de marzo. Oyente: la cámara de Roi, plano a plano.

| Segundos | Qué suena |
|---|---|
| 0–4 | **A0:** silencio y entra el lecho de primavera (viento en robles sin hoja); un chochín lejos |
| 4–16 | **A1, el castro viejo a 300 m:** vacas y ovejas lejos, murmullo sin palabras, una llamada (10,5), un perro (13,2), el petirrojo |
| 16–34 | **A2, la senda a 15 m** (corte a 16): pezuñas delante, muchos pies en barro, lana, ovejas, una cabra (21), una voz que llama al ganado (22,3), una vaca (24), el arroyo del vado detrás, los cerdos al final (28,5) y la vara en la hierba (30,2) |
| 34–48 | **A3, el vuelo al cerro:** el grupo se queda atrás; sube el viento del alto con rachas; un chochín en el tojo (38,5) |
| 48–56 | **A4:** las cargas en el suelo (48,4–50); noche corta: el fuego de los abrigos y un cárabo (52); alba con el petirrojo (54,4) |
| 56–60 | **A5:** el paño de la tarjeta de colocar (56,6); el lecho sigue |

- **Duración:** 60 s · Ogg Vorbis, 44,1 kHz, estéreo (865 KB). **Nivel:** −18,2 LUFS integrados, pico real −5,4 dBFS, rango de sonoridad 8,3 LU; sin saturación (factor plano 0) ni NaN (`ebur128`, `astats`). **No la he escuchado**: medida por análisis.
- **Solo grabaciones** CC0 ya anotadas (`fuentes.md` §10) y la interfaz propia; sin síntesis.
- **Cómo rehacerla:** decodificar las vistas previas a `<id>.raw` y `interfaz/ui_pano_abrir.ogg` a `ui_pano_abrir.raw` (float32 estéreo, 44,1 kHz), `python3 -I mezcla_apertura.py <dir> salida.raw`, ganancia hasta −18 LUFS (`ebur128`; +9,2 dB) y `aresample=176400,alimiter=limit=0.79:level=false,aresample=44100`, Vorbis `-q:a 4`.

## El tema de la apertura (`tema-apertura-solo.ogg` y `castrolandin-apertura-con-tema.ogg`, 26-12)

**El tema suave bajo la apertura** (decisión 0089 §2; `sonido.md` §19.7–§19.8): un caramillo de caña y, por debajo, un tarareo de mujer en una sola nota; todo síntesis propia. `castrolandin-apertura-con-tema.ogg` es la apertura de 25-12 con el tema debajo; `tema-apertura-solo.ogg`, el tema solo, con los mismos tiempos.

| Segundos | Qué suena |
|---|---|
| 0–5,5 | Nada (A0 y el principio de A1) |
| 5,5–11 | Primera frase del caramillo, baja (A1, el castro viejo) |
| 9–14 | Entra el tarareo en re, muy por debajo |
| 12,4–19 | Segunda frase, la más alta (sol); sigue sin corte tras el corte de imagen a 16 s |
| 20,3–25 | Tercera frase, la más corta, abajo (A2, la senda) |
| 28,2–35 | Cuarta frase, que acaba en re (final de A2) |
| 34–37 | Se apaga todo; desde 37 s, solo el mundo (A3, mucho antes de la croa vacía) |

- **Medida:** con tema, −18,2 LUFS, pico real −5,2 dBFS, LRA 8,2 LU; el tema solo, −18,0 LUFS, −9,0 dBFS y 10,5 LU; sin saturación ni NaN. En la mezcla, el mundo queda **al menos 8,7 LU por encima del tema** en cada ventana de 0,4 s de 5–36 s (mediana 17), medido con una ponderación K aproximada. **No lo he escuchado**: medido por análisis.
- **Cómo rehacerla:** `python3 -I tema_apertura.py tema.raw` (~10 s); decodificar `castrolandin-apertura-llegada.ogg` a `mundo.raw` (float32 estéreo, 44,1 kHz), sumar `mundo + tema × 10^(−20/20)` y codificar con `volume=0.1dB,aresample=176400,alimiter=limit=0.79:level=false,aresample=44100`, Vorbis `-q:a 4`. El tema solo, con `volume=-3dB` y la misma cadena.

## La primera persona de Una vida: de la croa a la cabaña (`castrolandin-primera-persona-cabana.ogg`, U4a, 25-12)

**Lo que oyes en el cuerpo de tu persona** (`sonido.md` §20). Un atardecer seco de principios de septiembre: vuelves descalzo de la croa con un haz de leña a la espalda, apartas la piel de la puerta, dejas el haz y te sientas junto al hogar. Oyente: la cabeza de tu persona.

| Segundos | Qué |
|---|---|
| 0–11 | Tus pasos descalzos en la tierra pisada, tu respiración de carga (sin voz), la lana del sayo; alrededor, el castro: murmullo sin palabras, vaca y ovejas lejos, el petirrojo |
| 11–13 | La piel de la puerta; lo de fuera se apaga detrás de la pared (−10 dB y sin agudos en 1,5 s) y entra la lumbre de cerca |
| 13–17 | Tres pasos sordos en el suelo de tierra, el haz que se deja junto a la pared |
| 17–20 | Sentarse: la lana, el cuerpo en el banco, un suspiro largo |
| 20–32 | Junto al fuego: crepitar a la derecha, la respiración que se calma, el castro apagado fuera; fundido final |

- **Duración y nivel:** 32,0 s, Ogg Vorbis 44,1 kHz estéreo (451 KB); −18,3 LUFS, pico real −1,4 dBFS, LRA 6,6 LU; sin saturación ni NaN. **No escuchada**, medida por análisis.
- **Cómo escucharla:** con auriculares; el fuego está a la derecha y tus pasos en el centro.
- **Fuentes:** solo CC0 (`fuentes.md` §11, `../licencias.md`): 720441 y 734248 (nuevas), 188208, 399540, 512741, 787860, 465699, 163727, 210511, 418425, 440865 y `u1a/lecho_calma.ogg`. Sin síntesis.
- **Cómo rehacerla:** decodificar las vistas previas a `<id>.raw` y `u1a/lecho_calma.ogg` a `lecho_calma.raw` (float32 estéreo, 44,1 kHz), `python3 -I mezcla_primera_persona.py <dir> salida.raw`, ganancia hasta −18 LUFS (`ebur128`; +11,7 dB) y `aresample=176400,alimiter=limit=0.79:attack=1:release=50:level=false,aresample=44100`, Vorbis `-q:a 4`.
- **Lo que falla:** dentro, los pasos son los de fuera filtrados; el hogar es una chimenea con tiro (marcador); sentarse no tiene banco de tierra; una sola respiración de hombre (`sonido.md` §20.9).
