# El códice

El códice es la parte del juego que se puede consultar en cualquier momento para saber qué hay de cierto en lo que ves. Cada entrada le cuenta al jugador:
- **qué se sabe** del pasado,
- **qué se discute**,
- **qué hemos reconstruido** para poder jugar,
- **qué licencias** se toma el juego a sabiendas.

Todo va con sus fuentes. Es la cara visible del rigor histórico del proyecto (`CLAUDE.md`, `<rigor_historico>`).

Por ahora vive aquí, en Markdown. Cómo entra en el juego (formato de datos, pantalla, enlaces desde la interfaz) lo deciden Antía y Roi.

## Quién lo escribe

- **Iria (historia)** escribe y mantiene las entradas, a partir de la biblia histórica (`docs/historia/`).
- **Antes de entrar en el juego,** cada entrada pasa una revisión de Iria en una instancia distinta de la que la escribió, como el resto de la biblia (`docs/historia/README.md`).
- **Las licencias creativas** solo entran si el director las ha aprobado, con la decisión enlazada. Las convenciones del juego van aparte, en su propio apartado.

## Formato de cada entrada

Un archivo por tema, con este orden:

1. **Título,** en forma de pregunta o de tema claro («¿Qué lengua hablaban?»).
2. **En pocas palabras:** de 3 a 5 frases para quien no quiera leer más.
3. **Lo que se sabe** ([CONSENSO]): acuerdo entre especialistas o un dato directo (un hallazgo, una inscripción, un texto antiguo). De un texto antiguo, se dice quién lo escribe y desde dónde.
4. **Lo que se discute** ([DEBATIDO]): las posturas, cada una con quién la defiende.
5. **Lo que hemos reconstruido** ([RECONSTRUCCIÓN]): qué hueco rellena el juego y con qué analogía.
6. **Licencias creativas:** en qué se aparta el juego de lo que se sabe, por qué y qué decisión del director lo respalda. Se omite si no hay ninguna.
7. **Convenciones del juego:** lo que la interfaz usa para hacerse entender sin fingir que es historia (los remates de las estacas, cómo se dibujan las huellas, los iconos…). No se aparta de lo que se sabe ni lo sustituye, así que no necesita decisión del director; si es de detalle, se dice que es provisional (0020 §2). Se omite si no hay ninguna.
8. **Fuentes:** autor, año, título y enlace. Se dice si el estudio la leyó entera, en parte o solo citada por otros.
9. **Para el estudio** (no se enseña al jugador): los documentos de la biblia, los datos y las decisiones relacionadas.

**Lo que está [SIN VERIFICAR] no entra en el códice.** Si hace falta nombrarlo, se dice que no se ha podido comprobar.

## Cómo se escribe

- **Para el jugador:** frases cortas, sin jerga. Los términos técnicos se explican la primera vez («una inscripción: un texto grabado en piedra»).
- **El estudio habla en primera persona del plural** («hemos reconstruido»; provisional).
- **Tono serio,** como pide `CLAUDE.md` (`<contenido>`): los temas duros se cuentan con su grado de certeza y sin recrearse en ellos.
- **Las fechas,** en años antes o después de Cristo («hacia el 300 a. C.»). Las medidas, en el sistema métrico: el códice es la voz del juego, no la de sus personas (`docs/historia/guia-de-habla.md` §1).
- **Los autores antiguos** se citan con su obra y su pasaje (Estrabón III 3, 7), y se recuerda que escriben desde Roma o desde Grecia.

## Entradas

| Entrada | Tema | Estado |
|---|---|---|
| [`lengua-y-habla.md`](lengua-y-habla.md) | La lengua de los galaicos, por qué en el juego hablan castellano (licencia creativa, decisión 0020 §5) y la música (0020 §4) | v0, revisada por Iria (16-12-2026) |
| [`castrenos-galaicos-y-celtas.md`](castrenos-galaicos-y-celtas.md) | Cómo llamamos a la gente del juego (castreños, galaicos y los pueblos, decisión 0024 §2), el debate «celta» y si Castrolandín era de los *Cileni* | v0, pendiente de revisión de Iria en otra instancia |
| [`la-gaita-y-los-instrumentos-gallegos.md`](la-gaita-y-los-instrumentos-gallegos.md) | Qué se sabe de la música del Hierro, desde cuándo hay noticia de la gaita y de los demás instrumentos gallegos, y la licencia creativa que los hace sonar (0032 §2) | v0, pendiente de revisión de Iria en otra instancia; fechas de Carpintero Arias pendientes |
| [`fiesta-de-los-primeros-pastos.md`](fiesta-de-los-primeros-pastos.md) | La quinta fiesta, hacia el 20-3: salida del ganado, asamblea y comida (0032 §3), toda [RECONSTRUCCIÓN] | v0, pendiente de revisión de Iria en otra instancia |
| [`quien-iba-a-una-incursion.md`](quien-iba-a-una-incursion.md) | Quién iba a una incursión y quién defendía el castro; la mujer que pide ir (licencia menor) y los 14–15 años ([RECONSTRUCCIÓN]) (0060 §1) | v0, pendiente de revisión de Iria en otra instancia |
| [`el-robo-de-ganado.md`](el-robo-de-ganado.md) | Cuándo había pelea en un robo, quién acudía al cercado y cómo se sabía quién había robado; esperar pistas, preguntar, pedir ver el ganado, acusar o dejarlo; todo [RECONSTRUCCIÓN] por analogía (0085 §3) | v0 (puesta al día 25-12-2026), revisada por Iria en otra instancia (25-12-2026): apta con cambios (hechos) |
| [`zanjar-y-dar-la-razon.md`](zanjar-y-dar-la-razon.md) | Quién resolvía las disputas: «dar la razón» y «zanjar» como peso de la opinión de todos, no como ley (César VI 23 y Tácito, *Germ.* 11, analogías) (0060 §2) | v0, pendiente de revisión de Iria en otra instancia |
| [`muerte-entre-vecinos.md`](muerte-entre-vecinos.md) | La muerte violenta entre vecinos: compensación en ganado y venganza (Tácito, *Germ.* 21–22, analogía), margen de 0,4 ‰ (0060 §3) | v0, pendiente de revisión de Iria en otra instancia |
| [`los-vecinos-de-castrolandin.md`](los-vecinos-de-castrolandin.md) | Los castros vecinos del juego: qué se sabe de Alto do Castro y Castrovite, y qué se reconstruye de Meira, Xinzo, Montesandeu, Castroloureiro y Sebil (0060 §4) | v0, pendiente de revisión de Iria en otra instancia |
| [`quemar-el-monte.md`](quemar-el-monte.md) | El fuego en el monte: [CONSENSO] como freno del matorral y en el registro desde el Neolítico; el mes y sembrar dos años, [RECONSTRUCCIÓN] por analogía con las estivadas, sin centeno (0060 §5) | v0, pendiente de revisión de Iria en otra instancia |
| [`los-monumentos-de-los-antiguos.md`](los-monumentos-de-los-antiguos.md) | Mámoas, petroglifos y piedras hincadas alrededor de Castrolandín: ya viejos en el 300 a. C.; la reutilización de lugares funerarios antiguos en el Hierro, [DEBATIDO] (Nión-Álvarez 2023); sin mouros (0068) | v0, pendiente de revisión de Iria en otra instancia |
| [`quien-mandaba-en-un-castro.md`](quien-mandaba-en-un-castro.md) | Quién mandaba en un castro: asamblea de cabezas de casa y prestigio que se gana ([DEBATIDO]/[RECONSTRUCCIÓN], Sastre 2004; Tácito, *Germ.* 7 y 11, analogía); rangos de escucha, «Mandar» como insistir, zanjar como arreglo, voz rival; «Mandas» e Imponer, licencia creativa (0058 §4, 0062) | v0, pendiente de revisión de Iria en otra instancia |
| [`los-adornos-de-la-interfaz.md`](los-adornos-de-la-interfaz.md) | De dónde salen los adornos de los menús (sogueado, rosácea, trisquel, torques, granulado): castreños, casi todos de los ss. II a. C.–I d. C. y del sur; el nudo celta es medieval; por qué no hay esvásticas (0072) | v0, pendiente de revisión de Iria en otra instancia |
| [`el-regalo-a-otro-castro.md`](el-regalo-a-otro-castro.md) | El regalo y el convite a un castro vecino y el lazo que crea (menos robos mientras dura; se rompe si no corresponden): [RECONSTRUCCIÓN] por analogía (Tácito, *Germ.* 15; Mauss), cifras del juego (ADR 0092) | v0 (26-12-2026), texto de Iria; pendiente de revisión de Iria en otra instancia |
| [`roma-y-el-final-libre.md`](roma-y-el-final-libre.md) | Lo que pasó con Roma (Bruto, César, las guerras de Augusto con las revueltas del 24 y el 22 a. C., el Medulio [DEBATIDO], la organización augustea) y el final en que se echa a Roma, licencia creativa sin aviso en pantalla (0073 §2) | v0, pendiente de revisión de Iria en otra instancia; Apiano y Livio sin cotejar |
| [`ayudarse-entre-vecinos.md`](ayudarse-entre-vecinos.md) | La ayuda entre casas: la *roga* de 1909 (cuenta de personas, comida a cargo de quien recibe, acarreo para las casas) y su uso en la obra del juego, [RECONSTRUCCIÓN]; sin jornaleros (`construccion.md` §14) | v0, pendiente de revisión de Iria en otra instancia; Sahlins cap. 5 sin cotejar |
| [`cambiar-dentro-del-castro.md`](cambiar-dentro-del-castro.md) | Cómo se cambiaban las cosas dentro del castro: sin moneda ni ferias conocidas, sin equivalencias documentadas; vaca y oveja con Plutarco (*Solón* 23) y Gelio (XI 1) como contraste; entre parientes cercanos se presta y con las demás casas se cambia, el cesto y la carga ([RECONSTRUCCIÓN]; `economia.md` §17, 0064) | v0, pendiente de revisión de Iria en otra instancia; Corbett 1988 y Sahlins 1972 sin cotejar |
| [`como-se-trazaban-las-casas.md`](como-se-trazaban-las-casas.md) | Cómo se trazaba una casa redonda: no se sabe; estaca, cordel y surco como [RECONSTRUCCIÓN]; ramo, madeja y estaca atravesada, convención de la interfaz (46a) | v0, revisada por Iria en otra instancia (25-12-2026): apta con cambios (hechos); Moura y Ayán, Pope y Alberro sin leer |
| [`donde-ponia-cada-casa-su-sitio.md`](donde-ponia-cada-casa-su-sitio.md) | Dónde ponía cada casa su sitio: el castro se elige por la tierra y la vista (Carballo Arceo 1990); abrigo del viento de lluvia del SO, borde oeste sin muralla y sombra de la muralla sur, [RECONSTRUCCIÓN]; las puertas al S y SE, [DEBATIDO] (`construccion.md` §5.8) | v0, revisada por Iria en otra instancia (25-12-2026): apta con cambios (hechos), Carballo Arceo cotejado; cita de AEMET sin leer entera |
| [`ir-a-por-el-ganado.md`](ir-a-por-el-ganado.md) | Ir con los suyos al castro del ladrón a recuperar el ganado durante un mes: [RECONSTRUCCIÓN] con Estrabón III 3, 5 y 3, 8 y el *athgabál* irlandés como analogías (0063 §21.23) | v0, revisada por Iria en otra instancia (25-12-2026): apta con cambios (hechos), Estrabón cotejado; Kelly 1988 sin leer |
| [`huellas-y-rastro.md`](huellas-y-rastro.md) | Qué se lee en las huellas de un robo (dirección, reses, gente, frescura; nunca quiénes), calzados en otoño e invierno y el zapato reconstruido a partir de Dürrnberg | v0, revisada por Iria en otra instancia (25-12-2026): apta con cambios (hechos); Dürrnberg solo por la prensa |
| [`la-gente-de-fuera.md`](la-gente-de-fuera.md) | Por qué llegaría alguien de fuera a un castro (hambre, pleito, casa arruinada, orfandad, parentesco) y quién lo acogía: la asamblea y una casa que responde por él (0087, 49 b) | v1, **llega más adelante** (después de la demo); revisada por Iria en otra instancia (25-12-2026): apta con cambios (hechos); puesta al día y revisada otra vez con el diseño de Roi (`diseno/gente-de-fuera.md` §14, 25-12-2026): apta |
| [`como-se-molia-y-se-guardaba-el-grano.md`](como-se-molia-y-se-guardaba-el-grano.md) | El molino de vaivén y el que gira (en algunas zonas desde el s. IV a. C., frecuente desde el cambio de era, [DEBATIDO]); graneros de familia, grano en la espiga con mijo y paja (Laias); graneros en alto; por qué no hay hórreos (0103) | v0 (28-12-2026), texto de Iria; pendiente de revisión de Iria en otra instancia |

## Entradas previstas

Ya están prometidas en las decisiones y en la biblia. El orden es orientativo.

- **Licencias creativas:**
  - nadie forma pareja antes de los 18 años (0011);
  - la regla de los primos frente al ADN antiguo (0018).
- **Nombres:**
  - nombres de inscripciones romanas usados en el Hierro, que en el Hierro I son una reconstrucción más débil (0008 §9);
  - los cuatro femeninos reconstruidos y el nombre del padre antes de Roma (0015).
- **Sociedad:**
  - dónde vive la pareja, la casa y la herencia (0012);
  - la ayuda mutua y los banquetes (0018);
  - la asamblea de las casas.
- **Salud:** qué enfermedades había y cuáles no (0016).
- **El castro:**
  - la planta excavada de Castrolandín como «lo que se sabe que se construyó» (0014);
  - la imagen del castro hacia el 50 a. C.
- **Las fuentes antiguas:** quién escribe sobre el Noroeste y desde dónde (`fuentes-clasicas.md`).
