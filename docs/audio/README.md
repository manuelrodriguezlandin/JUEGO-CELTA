# Audio de muestra

## `castrolandin-otono-llovizna.ogg`

**Una mañana de otoño en Castrolandín, hacia el 300 a. C.** Llovizna atlántica, la croa trabajando, un chubasco que llega y la entrada en una casa con el hogar encendido. Es una maqueta de cómo debe sonar el ambiente (diseño en `docs/diseno/sonido.md`), no audio final: está hecha con vistas previas comprimidas de Freesound y síntesis propia.

- **Duración:** 80 s · **Formato:** Ogg Vorbis, 44,1 kHz, estéreo, unos 120 kb/s (1,2 MB).
- **Nivel:** −18,1 LUFS integrados, pico real −2,7 dBFS, rango de sonoridad 11,6 LU (medido con el filtro `ebur128` de ffmpeg). Sin muestras saturadas ni silencios por cortes; los únicos transitorios bruscos son los chasquidos del fuego (a partir del segundo 65), que son del sonido.
- **Cómo escucharla:** con auriculares; el estéreo sitúa a cada cosa (molino a la izquierda, cantería a la derecha, el bosque a la izquierda lejos).
- **Cómo rehacerla:** `docs/audio/mezcla_muestra.py` (Python con numpy; semilla fija). Necesita los sonidos de la tabla decodificados a `<id>.raw` (float32 estéreo, 44,1 kHz).

### Qué suena y cuándo

| Segundos | Qué | Origen | Licencia |
|---|---|---|---|
| 0–51 | Llovizna sobre los robles y bajo ellos, trueno muy lejano | Freesound 28136, «Regen_inhet_Bos_kort.wav», **HerbertBoland** (grabado en el norte de España) | **CC BY 4.0** |
| 0–60 | Aves pequeñas bajo la lluvia, al fondo | Freesound 521360, BurghRecords (Escocia) | CC0 |
| 0–55 | El río Gallo, abajo en el valle | Freesound 446019, BurghRecords | CC0 |
| 2 y 45 | Cornejas lejos | Freesound 56234, Q.K. | CC0 |
| 3–58 | Gente hablando en la croa, **sin palabras inteligibles** (filtrado a 150–650 Hz) | Freesound 465699, Breviceps | CC0 |
| 4–12 y 21–26 | Petirrojo (canta en otoño) | Freesound 418425, naturenotesuk | CC0 |
| 7–41 | **Molino de vaivén** en la puerta de una casa (izquierda) | Síntesis propia | — |
| 11 | Vaca en el cercado | Freesound 163727, felix.blume | CC0 |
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
