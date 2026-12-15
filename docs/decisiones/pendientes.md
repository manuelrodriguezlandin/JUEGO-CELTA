# Decisiones pendientes del director

Preguntas de diseño abiertas. Cada una tiene contexto, opciones con pros y contras y la recomendación del estudio (★). El director puede responder rápido, por ejemplo: "1a, 2a, 3a, 4a, 5a". Cuando responda, la decisión pasa a `docs/decisiones/` y se borra de aquí.

_Ronda 1 respondida el 2026-12-08 → [0004](0004-ronda-1-pilares-realismo-idiomas-multijugador.md). Ronda 2 y directrices, el 2026-12-09 → [0008](0008-ronda-2-prototipo-y-directrices.md). Rondas 3 y 4, el 2026-12-10 → [0009](0009-rondas-3-y-4-personas-castrolandin-y-alimentos.md). Residencia y herencia, el 2026-12-14 → [0012](0012-residencia-casa-herencia-y-viudez.md). Las 33 de `docs/informes/preguntas.html` (rondas 5, 6 y 7, nombres, roca, trabajo diario, parejas, cooperación y huérfanos), respondidas a la vez → [0014](0014-ronda-7-produccion-graficos-y-ampliacion-de-la-vision.md), [0015](0015-nombres-roca-y-trabajo-diario.md), [0016](0016-ronda-5-alto-do-castro-y-crisis.md), [0017](0017-ronda-6-caza-y-maestria.md) y [0018](0018-relaciones-parejas-cooperacion-y-huerfanos.md); la página `preguntas.html` enseña ahora cómo se ha entendido cada respuesta. Ronda 8 (rumbo del estudio), el 2026-12-15 → [0020](0020-ronda-8-rumbo-del-estudio.md)._

**Desde 0020 §2:** aquí solo quedan las preguntas que bloquean o cambian el rumbo, como mucho 5 por ronda. Las de detalle se aplican con la recomendación del estudio y se anotan en [`provisionales.md`](provisionales.md).

_Clasificación del 15-12-2026 (Roi, con el criterio de 0020 §2):_
- _De la cola anterior, pasaron a provisionales (P4–P33):_
  - _las cinco del tiempo de cada año;_
  - _las cinco del ganado y los dos ajustes del calendario;_
  - _seis de las siete de caza y pesca;_
  - _las de crisis;_
  - _el destino de Alto do Castro;_
  - _los ritos violentos;_
  - _el calendario de la escanda y la doble cosecha;_
  - _las cuatro de salud;_
  - _los oficios del prototipo._
- _Las de «Un año en Castrolandín» de detalle son P34–P40._
- _Abajo quedan solo las de rumbo, por prioridad: primero las que bloquean trabajo._

---

## Para rondas siguientes (solo rumbo, por prioridad)

Cada ronda lleva 5 como máximo. Las tres primeras bloquean trabajo en curso.

### 1. Construcción libre e «influir, no decretar» (nueva, 15-12; bloquea)

- **Por qué es de rumbo:** decide la forma de jugar del gestor y si el juego se parece a *Age of Empires* en lo más visible, que es construir.
- **Qué bloquea:** las obras de la porción vertical en Unreal y la forma de las órdenes de construcción de la cola que usará Unreal (Antía).
- **Contexto:**
  - El director pidió construcción libre, «donde y como quiera», más allá de la planta excavada (0014 §5).
  - También pidió que el gestor influya y no decrete (0018 §10), y que las obras comunes las acuerde la asamblea y las hagan las casas según sus adultos (0018 §5).
  - Las dos cosas se pueden combinar de varias maneras.
- **Opciones:**
  - **a) ★ El jugador traza libremente qué se construye y dónde, con las reglas de materiales y trabajo de cada época; levantarlo lo deciden quienes lo hacen.**
    - La obra común, la asamblea; la casa de una familia, esa familia.
    - En modo persona, el jugador construye lo suyo con sus manos y con quien quiera ayudarle.
    - A favor: es coherente con 0018 y con la planta excavada como patrón de lo que la comunidad hace sola.
    - En contra: el castro crece más despacio de lo que el jugador dibuja.
  - b) Construcción directa, como en *Age of Empires*: el gestor coloca la obra y la gente la hace, con coste de opinión si la comunidad no la quiere.
    - A favor: inmediato y reconocible.
    - En contra: choca con «no decreta».
  - c) Solo en modo persona: el gestor propone y construye la persona que lleva el jugador.
    - A favor: muy inmersivo.
    - En contra: el gestor pierde su herramienta más visible.
- **Base:** `docs/diseno/un-ano-en-castrolandin.md` §9.

### 2. Cómo llama el juego a la cultura del Hierro y cómo trata el debate «celta» (bloquea)

- **Por qué es de rumbo:** es una interpretación histórica que se ve en todas partes (textos, códice, presentación del juego).
- **Qué bloquea:** los textos del códice v0 (Iria) y los del prototipo.
- **Contexto:**
  - El carácter «celta» de la cultura castreña es un debate abierto (`CLAUDE.md`).
  - *Callaeci*, de donde viene «galaicos», es el nombre que dio Roma; aparece con la expedición de Bruto (137 a. C.).
  - El título provisional ya dice *Terra Castrexa*.
- **Opciones:**
  - **a) ★ «Castreños» para la cultura y «galaicos» para el conjunto de pueblos del Noroeste, con los etnónimos locales donde se conozcan; «celta», nunca como nombre de la cultura, y el debate, explicado en el códice.**
  - b) «Celtas» o «celtas castreños», como en la divulgación.
  - c) Solo los etnónimos locales y «la gente del castro», sin un nombre general.
- **Base:** `docs/historia/04-hierro-castreno/guerra-creencias-y-comercio.md`, pregunta 2. Iria afina el matiz cronológico de «galaicos».

### 3. Hoja de ruta (H0.5) y orden de las fases posteriores a la 1 (bloquea H0.5 desde el 9-12)

- **Por qué es de rumbo:** cambia el alcance y el orden del proyecto.
- **Opciones:**
  - a) Aprobar el orden actual de `ESTADO.md`:
    - 2, construcción;
    - 3, mapa de Galicia;
    - 4, economía y comercio;
    - 5, política;
    - 6, guerra;
    - 7, Roma;
    - 8, épocas y dificultad;
    - 9, pulido;
    - 10, personaje propio.
  - **b) ★ (Roi) El mismo orden, pero con la economía y el comercio con los vecinos de la comarca antes que el mapa de toda Galicia.**
    - El bucle de juego gana pronto decisiones entre castros (intercambio, alianzas, robos) sobre el terreno real de Cuntis, que es el que necesita la porción vertical.
    - El mapa completo crece después, por zonas.
    - Antía y Xoán deben opinar sobre el coste.
  - c) Adelantar la guerra.
- **Antes, 9-12:** visto bueno a la hoja de ruta de `ESTADO.md`, ya ajustada con la respuesta del 9-12.

### 4. Mapa de habilidades (0017 §3; cuando esté escrito, objetivo 3 de `ESTADO.md`)

- **Por qué es de rumbo:** el director pidió comprobarlo, y define la progresión de todas las personas.
- **Qué irá en la propuesta, en `docs/diseno/`:**
  - la curva de experiencia de los diez niveles;
  - las ventajas de cada oficio, empezando por la caza;
  - quién elige las ventajas de las personas que no lleva el jugador.
- **Pregunta:** ¿vale el mismo sistema de diez niveles con ventajas a elegir para todos los oficios y habilidades?
  - **a) ★ Sí, cada oficio con su propio mapa.**
  - b) Solo la caza y los oficios con aprendizaje.
  - c) Solo la caza.
- Los oficios del prototipo (P33) se enseñan con él.

### 5. Arco en la caza indígena del Hierro

- **Por qué es de rumbo:** es una interpretación histórica muy visible en un juego con caza. Además, el director eligió «todos» los métodos en 0017 §1, incluidas las redes de base romana, así que su criterio puede ir hacia incluir.
- **Contexto:** no se han encontrado puntas de flecha prerromanas en los castros; las de Galicia son de sílex, de las mámoas neolíticas.
- **Opciones:**
  - **a) ★ Fuera en el Hierro, con nota en el códice; disponible en el Neolítico y el Calcolítico, y en el Bronce cuando se verifique.**
  - b) Arma rara de caza menor, como reconstrucción débil.
  - c) Método normal de caza.
- **Base:** `docs/historia/04-hierro-castreno/caza-pesca-metodos-y-poblaciones.md`, pregunta 2.

### 6. Ritmo del juego completo (después de la demo de «Un año en Castrolandín»)

- **Por qué es de rumbo:** decide si el juego es de tiempo continuo o por estaciones.
- **Contexto:** el prototipo se para por estaciones para probar el bucle; la visión y 0004 §2 hablan de tiempo continuo con pausa y velocidades. Se pregunta tras la demo, con los minutos por año medidos.
- **Opciones:**
  - **a) ★ (a confirmar con la demo) El tiempo corre; las asambleas y los dilemas llegan como avisos y solo paran si el jugador quiere o si son graves.**
  - b) Por estaciones, como el prototipo.
  - c) Que lo elija el jugador al empezar.

### 7. Resistencia frente a Roma (Fase 7)

- **Por qué es de rumbo:** toca la visión («se le puede plantar cara y sobrevivir»).
- **Contexto:** históricamente, ninguna comunidad del Noroeste conservó la independencia armada después del 19 a. C.
- **Opciones:**
  - **a) ★ Sobrevivir es posible (pactos, sumisión, integración, resistencia de desgaste), y una independencia armada duradera solo como licencia creativa explícita, explicada en el códice.**
  - b) Imposible: la conquista llega siempre.
  - c) Independencia posible sin avisar de que es licencia.

### 8. Fechas de inicio jugables (Fase 8)

- **Por qué es de rumbo:** decide las épocas y el alcance (`docs/historia/cronologia.md` lo deja pendiente).
- **Van con ella tres preguntas de época que la biblia dejó «para más adelante»:**
  - si el inicio más temprano es el Neolítico antiguo o el megalítico, c. 4300 a. C. (`01-neolitico.md`);
  - si la llegada de la ascendencia esteparia es un suceso del director de eventos o un proceso de fondo (`02-calcolitico.md`);
  - si el Bronce Final es época propia o prólogo de la castreña, y si los depósitos de metal son una acción del jugador (`03-bronce.md`).
- **Opciones:**
  - **a) ★ Una o dos fechas por época, cada una con un escenario documentado que propone Iria.**
  - b) Cualquier año.
  - c) Solo el 300 a. C. hasta la fase de épocas.

### 10–12. Primera persona (nuevas, 16-12; Roi)

- **Por qué son de rumbo:** deciden cómo se juega la vista de persona, la mitad de la visión del control («alternar en cualquier momento entre organizador externo y una persona concreta»).
- **Qué bloquean:** la vista de persona en el prototipo de texto y todo lo de Unreal en primera persona. Hasta que respondas, el estudio sigue con la ★ como provisional.
- **Preguntas completas, con en qué se apoya cada ★:** `docs/diseno/primera-persona.md` §14.
- **10. ¿A quién lleva el jugador?**
  - **a) ★ A cualquier persona de su castro, y una de ellas es «la suya»:** la elige del grupo fundador y la ajusta dentro de lo plausible (0014 §2). Si muere, sigue con un hijo o una hija, o como organizador.
  - b) Solo a su personaje creado.
  - c) A cualquiera, sin personaje propio.
- **11. ¿Cuánto se juega el trabajo a mano?**
  - **a) ★ Gestos sencillos y sin fallo, y «seguir con la tarea»:** el resultado lo dan la habilidad y el estado de la persona, no la destreza del jugador.
  - b) Minijuegos de destreza que cambian el resultado, como en *Kingdom Come*.
  - c) Solo automático.
- **12. ¿Cómo se influye desde una persona?**
  - **a) ★ Solo con lo que puede esa persona:** trabajo, ejemplo, su peso en la asamblea y lo que consiga hablando. La voz del organizador vuelve al subir.
  - b) La persona conserva además la voz del organizador.
  - c) Desde una persona no se influye en la asamblea.

### 9. Mitología y especialistas religiosos (tema futuro, sin pregunta cerrada)

- El director quiere desarrollarlo más adelante, «una parte más mitológica y de chamanes» (0008 §5).
- **Aviso para entonces:** «chamán» es un término de otras culturas, y el papel de los especialistas religiosos en los castros es discutido; hay que investigarlo antes (Estrabón, teónimos, saunas, ofrendas; `guerra-creencias-y-comercio.md` §3).
- **Recomendación previa:** tratarlo como creencias y ritos de la comunidad, con su certeza en el códice, y lo mítico como capa narrativa marcada.

---

_Revisado en la clasificación del 15-12-2026:_
- _toda esta cola;_
- _`docs/diseno/personas.md`;_
- _las «Preguntas para el director» de los documentos de `docs/historia/04-hierro-castreno/` y de `castros/`, `paleoambiente.md`, `cronologia.md` y `pueblos-y-onomastica.md`._

_Ya estaban respondidas (Iria puede marcarlas así en su documento):_
- _`cooperacion-y-conflicto.md` 1–5 (0018);_
- _`residencia-y-herencia.md` 1–5 (0012 y 0018 §9);_
- _`parentesco-y-parejas.md` 1–3 (0018);_
- _`trabajo-tiempos-y-rendimientos.md` 1–6 (0015);_
- _`caza-pesca-recoleccion-y-fauna.md` 1–4 (0009);_
- _`caza-pesca-metodos-y-poblaciones.md` 1, 4, 5, 7 y 9 (0017);_
- _`crisis-demograficas.md` 1–3 y 5 (0016);_
- _`sociedad-y-demografia.md`, igualitaria o no (0018 §4);_
- _`economia-dieta-y-calendario.md`, reparto por sexo (0008, tendencias)._

_Los apodos para las épocas sin nombres (`pueblos-y-onomastica.md`, implicación 5) los dejó el director en manos del estudio (0008 §9)._

_También revisado:_
- _las «preguntas de diseño para más adelante» de `01-neolitico.md`, `02-calcolitico.md` y `03-bronce.md`, que van con la 8;_
- _la «guía de habla», nueva y cubierta por P2._

_Las implicaciones 1 y 2 de `castros/castrolandin.md` ya estaban respondidas (0009 y 0016 §1)._

_Sin revisar:_
- _los cuatro puntos interpretados de `docs/informes/preguntas.html` (los lleva Breogán);_
- _la ficha del director de eventos de `05-conquista-romana.md`;_
- _las «lagunas y preguntas abiertas» de `zonas-y-geologia.md` y `fuentes-clasicas.md`, que son lagunas de investigación y no preguntas al director._
