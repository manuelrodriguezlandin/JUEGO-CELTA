# 0020 · Ronda 8: rumbo del estudio

- **Fecha:** 2026-12-15
- **Tipo:** diseño y rumbo (respuestas del director)
- **Estado:** aceptada
- **Origen:** primera reunión del estudio (`docs/tablon.md`, acta en `docs/diario.md`). Preguntas en `pendientes.md`, ronda 8.
- **Respuesta del director:** «1a, 2b, 3a, 4b, 5c».

## 1. Lo primero en la nube: «Un año en Castrolandín» (1a)

Es un prototipo jugable en texto, con estas piezas:
- se detiene en cada estación para que el gestor influya en la asamblea (0018 §10): qué sembrar, cuánto guardar, qué obra hacer, si se pide un esfuerzo extra;
- entre medias aparecen 2 o 3 dilemas que salen de la propia simulación;
- se apoya en una agenda por franjas (qué hace cada persona y dónde) y en una cola de órdenes reproducible, que se guarda en la partida y que Unreal usará también.

**Cómo se hace:**
- Lo hacen Roi (diseño y catálogo de actividades y lugares) y Antía (agenda, cola de órdenes y prototipo).
- Va en una rama aparte, `claude/un-ano-en-castrolandin`, y se le enseña al director antes de integrarlo. Calculamos unas 4–6 sesiones.
- Xoán sigue con los gráficos en paralelo (0014: mecánicas y gráficos a la vez).
- Lo que ya estaba en curso (reglas de pareja y nombres, 0018 §1–3 y 0015 §1) se termina antes.

## 2. Preguntas de detalle: provisionales (2b)

**Al director solo va lo que bloquea o cambia el rumbo,** con 5 preguntas por ronda como máximo.

**En lo de detalle, el estudio aplica su recomendación como provisional:**
- La anota en `docs/decisiones/provisionales.md`, con qué se eligió, qué otras opciones había, dónde se nota y cómo se cambia.
- La marca donde vive: en los datos de `data/`, con `"provisional": true` junto a la certeza; en el diseño, con «(provisional, 0020)».
- Se enseña en la siguiente demo, y el director la cambia cuando la vea en juego.
- Lo que cueste mucho rehacer (modelos, animaciones, grabaciones) espera a una respuesta firme.

**Cómo distinguir rumbo de detalle.** Es de rumbo si se cumple alguna de estas condiciones:
- cambia el alcance, las épocas, el tipo de juego o la forma de jugar;
- es una interpretación histórica que se nota mucho;
- cuesta mucho deshacer;
- toca la visión.

Todo lo demás es de detalle.

**Al aplicarlo:**
- En caso de duda, la pregunta va al director.
- Roi clasifica las preguntas anotadas en `pendientes.md` con este criterio.
- `CLAUDE.md` (`<autonomia>`) remite a esta decisión.

## 3. Más webs en la red de la nube (3a)

Añadidas al entorno el 15-12-2026:
- `freesound.org` y `cdn.freesound.org` (su servidor de descargas);
- `xeno-canto.org`;
- `sonniss.com`;
- `fab.com` y `www.fab.com` (la web real a la que lleva fab.com);
- `dev.epicgames.com`.

Sirven para leer las licencias de sonidos y de recursos gráficos (Megascans en Fab, MetaHuman) y para bajar sonidos con licencia libre (CC0 o CC BY, anotados en `docs/licencias.md`).

Para descargar de Freesound hace falta una cuenta. El estudio no crea cuentas: si el director la quiere, la crea él y nos da la clave con el formulario seguro del entorno, nunca en el chat ni en el repositorio. Mientras tanto se leen las fichas y las licencias, y se usan xeno-canto (grabaciones de aves) y Sonniss (paquetes libres).

## 4. Música «arqueológica» (4b)

> **Modificado por [0023](0023-instrucciones-del-director-16-12.md) §2 (16-12):** el director quiere mezclar esta música con folk gallego acústico (gaita incluida). Se aplica de forma provisional en dos capas: la música dentro del mundo sigue siendo arqueológica y la banda sonora mezcla las dos. Queda pendiente de que lo confirme.

- Solo suena lo que tiene base o una analogía clara:
  - flauta;
  - trompeta o cuerno;
  - golpes en escudos, pisadas y, como [RECONSTRUCCIÓN] sin fuente, palmas;
  - voces sin palabras.
- Fuentes (cotejadas por Iria en el original, 15-12):
  - Estrabón III 3, 7: *aulós* («flauta») y *sálpinx* (trompeta) en los banquetes, y danzas;
  - Silio Itálico III 344–353: golpes en los escudos, pisadas y cantos «en su lengua».
  - Las palmas no las cita nadie.
  - No se conoce ningún instrumento hallado en un castro del Noroeste; lo demás son analogías (`docs/historia/guia-de-habla.md` §8 y `docs/codice/lengua-y-habla.md`).
- Suena sobre todo en las fiestas y los banquetes, y el resto del tiempo manda el ambiente sonoro.
- El códice la explica como reconstrucción.
- Las canciones van sin letra inteligible (provisional, 0020 §2), para no chocar con el habla en castellano (§5).

## 5. Las personas hablan en castellano: licencia creativa (5c)

**El choque con la historia,** tal como se le explicó al director en la pregunta:
- de la lengua de los galaicos solo quedan nombres, teónimos y algunas palabras en inscripciones;
- se discute si era celta, lusitana o una mezcla [DEBATIDO];
- el castellano nace más de un milenio después, del latín.

**El director elige el castellano hablado como licencia creativa,** para que el jugador entienda a las personas. Se aplica así:
- **Códice:** una entrada lo explica como licencia creativa y cuenta lo que se sabe de la lengua, con fuentes (onomástica, inscripciones, el debate).
- **Nombres propios:** los de personas, pueblos, lugares y dioses se dicen tal como están documentados (`data/nombres.json`), sin traducir ni castellanizar.
- **Registro (provisional, 0020 §2):**
  - castellano sobrio, sin modernismos ni giros que delaten otra época o cultura (por ejemplo, «ojalá», «adiós», «gracias a Dios», nombres de días y meses romanos, medidas modernas);
  - Iria redacta la guía de habla con la lista de palabras y giros a evitar.
- **Voces de fondo (provisional):** las multitudes, las voces lejanas y los cantos siguen sin palabras inteligibles, como en la opción 5a. Las conversaciones cercanas y la persona que lleva el jugador hablan castellano.
- **Coste:** grabar voces exige actores (de pago) o voces sintéticas con licencia válida. Se decide con el director en la fase de pulido, con presupuesto y alternativas. Hasta entonces, el habla va en texto.
- **Coherencia:** encaja con 0004 §4 (textos del juego en castellano; los demás idiomas, en la fase de localización).

## Consecuencias

- `ESTADO.md`: «Un año en Castrolandín» pasa a ser el objetivo 1, después de las reglas de pareja y los nombres.
- `CLAUDE.md`: una línea en `<autonomia>` remite a §2.
- Se crea `docs/decisiones/provisionales.md`.
- Las fichas de Uxía e Iria recogen §4 y §5. `docs/estudio.md` recoge el criterio de §2.
- Tareas que salen de aquí:
  - Iria: la guía de habla y la entrada del códice;
  - Uxía: la música y las voces;
  - Roi: clasificar las preguntas anotadas en rumbo y detalle.
