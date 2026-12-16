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
