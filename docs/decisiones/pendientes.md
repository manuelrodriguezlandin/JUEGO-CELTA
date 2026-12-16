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

Cada ronda lleva 5 como máximo. La ronda 18–22 (los dos modos, 0052) bloquea la etapa M1 de `diseno/modos-de-juego.md`; las demás no bloquean trabajo en curso. La 10 (orden del encargo de menús, campañas y Roma) se respondió el 16-12: 10a, en [0036](0036-menus-campanas-mapa-faccion-roma.md) §4.

_Las preguntas 1–3 (construcción, nombre de la cultura y orden de las fases) las respondió el director el 16-12: [0024](0024-construccion-nombre-y-orden-de-fases.md). Las demás conservan su número._

_Las preguntas 11–13 (campañas) se respondieron el 16-12: 11 con una d cambiada (capítulos que se cierran por objetivos, primer tramo de unos 20 años y una rama si gana Roma), 12b y 13c → [0038](0038-campanas-alcance-derrota-e-historia.md)._

La pregunta 16 (¿enferma ya en la v0?) se respondió el 16-12 por la tarde, ampliada: enfermedad realista y jugable, mojarse con aguante de 3 horas y clima con efectos en salud, rendimiento y humor: [0048](0048-mojarse-enfermedad-jugable-y-clima-con-efectos.md).

_Las preguntas 14 (primera sesión de Unreal: b, el fin de semana) y 15 (marcos: a, motivos castreños) se respondieron el 16-12 por la tarde: [0044](0044-menu-mas-visual-marcos-castrenos-y-unreal-el-fin-de-semana.md)._

_La 17 (dirección visual de los menús) se respondió el 2026-12-16 por la noche con «1d» → [0051](0051-direccion-visual-de-los-menus.md)._

_Ronda 18–22 (Roi, 16-12, noche), sobre [0052](0052-dos-modos-de-juego-referencias-y-ritmo.md): los dos modos de juego. Propuesta completa en [`../diseno/modos-de-juego.md`](../diseno/modos-de-juego.md) (nombres provisionales: **El común** y **Una vida**, P420). Postura de Iria: en cada pregunta (revisión en [`../diseno/modos-de-juego-revision-iria.md`](../diseno/modos-de-juego-revision-iria.md)); Antía y Xoán: pendientes._

### 18. ¿Se puede pasar de un modo al otro dentro de una campaña, y con qué límites?

- **Por qué es de rumbo:** la visión dice que el jugador «puede alternar en cualquier momento entre organizador externo y una persona concreta», y tu mensaje de 0052 dice que el modo se elige al empezar y cambia objetivos, mecánicas y ritmo.
- **Contexto:** hoy, con Tab se baja del gestor a una persona y se vuelve (`menus.md` §11; `llevar` en el texto). Si se cambia libremente, los dos modos se confunden; si no se puede cambiar nada, se pierde lo que dice la visión.
- **Opciones:**
  - **a) Cerrado.**
    - **Qué es:** el modo elegido dura toda la campaña.
    - **Qué verías:** en El común no bajas a nadie (como mucho, miras de cerca en tercera persona sin manejar a nadie, como el paseo de *Manor Lords*); en Una vida no hay vista de gestión.
    - **Qué supone:** dos experiencias muy distintas y fáciles de equilibrar; hay que cambiar la visión; el gestor pierde el «saber de primera mano» de bajar a una persona.
  - **b) ★ Un modo principal con una ventana al otro.**
    - **Qué es:** el modo elegido fija los objetivos, el ritmo, la interfaz y cómo se pierde. Desde El común bajas a una persona como ahora: vives su día y lo que haces cuenta, pero sin los objetivos ni las ambiciones de Una vida. En Una vida, el castro y el mapa se miran con los ojos de tu persona (lo que ella sabe), sin poder de organizador. Cambiar de modo principal se puede desde la pausa, con un aviso: cambian los objetivos y la crónica lo anota.
    - **Qué verías:** Tab funciona en los dos modos, pero lo que encuentras al otro lado es distinto según desde dónde vengas.
    - **Qué supone:** la visión se cumple dentro de El común; en Una vida no hay organizador, así que la comunidad tiene que gobernarse sola (pieza nueva y grande del núcleo, `modos-de-juego.md` §11.1).
  - **c) Libre, como hoy.**
    - **Qué es:** el modo solo es la puerta de entrada; Tab cambia en cualquier momento y los objetivos de los dos están siempre.
    - **Qué verías:** lo de hoy, con objetivos de los dos tipos a la vez.
    - **Qué supone:** lo más fiel a la letra de la visión, pero la diferencia de ritmo y de mecánicas que pides no se notaría.
- **★ b, porque** cada modo tiene su identidad (lo que pides en 0052) sin perder lo que da la visión: bajar a ver de cerca es lo que hace útil al gestor, y mirar el mundo con los ojos de tu persona es lo que hace única a Una vida.
  - **Roi:** b.
  - **Iria:** b. Sin problema histórico en ninguna; en b, que en Una vida el mapa y el castro se vean con lo que sabe tu persona es lo más fiel.
  - **Antía:** b. «Llevar a una persona» ya existe en el núcleo y en el texto (0050): cuesta poco. Con la a, el castro tendría que gobernarse solo sin que nadie lo lleve, que es la pieza más grande y arriesgada (§11.1). **Xoán:** b. Cada modo necesita su propia interfaz (franja fina y paneles translúcidos en El común; casi nada, como en *Kingdom Come*, en Una vida), y la transición al papel ya da a la «ventana al otro modo» una costura visual.
- **Para el chat:** a) cerrado; **b) ★ un modo principal con ventana al otro**; c) libre, como hoy.

### 19. ¿Cuánto manda el jugador en El común?

- **Por qué es de rumbo:** cambia 0018 §10 («el gestor influye, no decreta») y define la gestión al estilo *Manor Lords* que pides: zonas que se trabajan solas y mandar gente a explorar.
- **Contexto:** en *Manor Lords* eres un señor: asignas familias a cada trabajo y obedecen. En un castro no hay señor (`territorio-del-castro.md` §7: cabezas de casa sin nadie por encima), y hoy todo pasa por la asamblea.
- **Opciones:**
  - **a) Como un señor.**
    - **Qué es:** asignas casas y personas a zonas y trabajos, y obedecen.
    - **Qué verías:** pintas un campo o un coto y eliges qué casa lo trabaja; mandas a Boutius a explorar y va.
    - **Qué supone:** rápido y claro; contradice 0018 §10 y la sociedad castreña (Iria lo tendría que tratar como licencia creativa); la asamblea queda para casi nada.
  - **b) ★ Encargos que se aceptan o no, y la asamblea para lo grande.**
    - **Qué es:** lo de cada día (zonas de campo, pasto, leña, caza y pesca; mandar a alguien a explorar o a empezar algo) son encargos. Casi siempre dicen que sí; a veces «no, que nos toca la siega», con su razón, y puedes insistir pagando confianza. Cargar siempre a la misma casa baja la concordia. Las normas, las obras comunes, las incursiones y los castigos siguen yendo a la asamblea.
    - **Qué verías:** el ritmo de *Manor Lords* (pintas la zona y la gente va), con un «no» de vez en cuando que tiene sentido.
    - **Qué supone:** hay que programar zonas, encargos y la respuesta de cada casa (la misma lógica que la ayuda del modo persona, ya hecha).
  - **c) Solo influencia, como hoy.**
    - **Qué es:** cada zona y cada salida se proponen en la asamblea de la estación.
    - **Qué verías:** hasta que la aprueban, nadie va.
    - **Qué supone:** lo más fiel a lo castreño, pero lento: lo de cada día espera a la estación y no llega el «medianamente automatizado» que pides.
- **★ b, porque** da la fluidez que pides sin inventar un señor, y el «no» con su razón es lo que hace que la gente parezca gente.
  - **Roi:** b.
  - **Iria:** b. La a es licencia creativa (no hay señor: modelo segmentario, Sastre 2004: 102; habría que anotarla en el códice). Ojo con la c: la asamblea de cabezas de casa también es [RECONSTRUCCIÓN] (Fernández-Götz y Liceras-Garrido 2019: 184–185, con ejemplos de la Galia y la Celtiberia), no un dato; b, «pedir y que te digan que no», es la lectura más prudente.
  - **Antía:** b. Los encargos reutilizan la ayuda de la orden 603 con la aceptación sorteada por su flujo (coste medio); las zonas son una pieza nueva de coste moderado que la agenda lee como lugares. **Xoán:** b. Pintar una zona y ver el sí o el no de cada casa como subtítulo con retrato encaja con el cine limpio; la a pediría una interfaz de señor que miente sobre el castro.
- **Para el chat:** a) como un señor; **b) ★ encargos que se aceptan o no, y la asamblea para lo grande**; c) solo influencia.

### 20. El combate y la guerra en cada modo

- **Por qué es de rumbo:** la visión pone la guerra «entre *Mount & Blade* y *Total War*»; ahora pides el combate de *Kingdom Come II* en Una vida y lo militar de *Manor Lords* en El común. Además, el combate cuerpo a cuerpo con animación de calidad es lo más caro de todo el proyecto en Unreal.
- **Contexto:** *Kingdom Come* es una persona en primera persona; *Manor Lords*, grupos con tarjetas vistos desde arriba; *Mount & Blade*, luchas en el campo y das órdenes. Antes de Roma, la guerra castreña es de robos de ganado e incursiones de 3 a 20 personas, no de grandes batallas ([RECONSTRUCCIÓN], `guerra-creencias-y-comercio.md` §2).
- **Opciones:**
  - **a) ★ Dos escalas del mismo combate.**
    - **Qué es:** en Una vida, cuerpo a cuerpo en primera persona al estilo *Kingdom Come* (lanza, jabalina, puñal y escudo pequeño; resistencia; heridas reales), para peleas, robos de ganado, caza peligrosa y, en una batalla, como un combatiente más (si tu persona dirige el grupo, das órdenes sencillas, como en *Mount & Blade*). En El común, grupos por casa con tarjetas, moral, cansancio y terreno, desde arriba (*Manor Lords*, *Total War*). Las heridas y las muertes salen de las mismas reglas.
    - **Qué verías:** en Una vida, cada pelea en tus manos; en El común, la batalla entera.
    - **Qué supone:** dos sistemas que comparten reglas; primero el de la persona, con la caza; las batallas, con la Fase 6.
  - **b) Un solo combate a pie en tercera persona, como *Mount & Blade*, para los dos modos.**
    - **Qué verías:** en El común, la batalla la juegas desde quien dirige el grupo, sin vista desde arriba.
    - **Qué supone:** más barato; menos *Kingdom Come*; El común sin vista táctica.
  - **c) *Kingdom Come* en Una vida y, en El común, el combate se resuelve solo hasta la Fase 6.**
    - **Qué verías:** en El común, un informe con lo que pasó y sus consecuencias.
    - **Qué supone:** lo más barato ahora; El común se queda sin «lo militar» jugable hasta la Fase 6.
- **★ a, porque** es lo que pides en cada modo y encaja con la visión: *Mount & Blade* es justo el puente entre la pelea de uno y la batalla de muchos. Por coste, conviene empezar por la persona (peleas y caza) y dejar las batallas para la Fase 6.
  - **Roi:** a.
  - **Iria:** a, con dos matices: antes de Roma no hay batallas de muchos (robos e incursiones de 3–20, [RECONSTRUCCIÓN]); las batallas grandes llegan con Roma. Armas: lanza, jabalina, puñal y escudo pequeño; sin espadas largas ni armaduras, y la honda [SIN VERIFICAR]. (coste de animación).
  - **Antía:** a, por fases. Lo caro y arriesgado es el cuerpo a cuerpo en Unreal (animación y físicas); al núcleo solo llega el resultado como orden, con heridas y muerte compartidas. Primero peleas de una persona y caza; las batallas, en la Fase 6. **Xoán:** a, empezando por la persona. La animación del cuerpo a cuerpo es el arte más caro del proyecto (captura de movimiento o animaciones compradas); las tarjetas de batalla por casa son baratas en este estilo.
- **Para el chat:** **a) ★ dos escalas: KCD en Una vida, tarjetas por casa en El común**; b) un solo combate como Mount & Blade; c) en El común se resuelve solo hasta la Fase 6.

### 21. ¿Qué mueve el juego en Una vida?

- **Por qué es de rumbo:** define el modo y el coste de contenido (escribir misiones es mucho trabajo), y toca el principio de que la simulación manda.
- **Contexto:** *Kingdom Come II* vive de misiones escritas a mano, con ramas. Nuestro mundo genera situaciones solo (deudas, hambre, enfermos, obras, parejas), pero a una persona apenas le pasa algo propio: medido, unas **0,1 cosas al día por casa** (5 partidas, 2 años). Sin más, Una vida aburriría.
- **Opciones:**
  - **a) ★ Ambiciones, encargos de la gente y pocas historias escritas.**
    - **Qué es:** el juego te propone tres ambiciones salidas de tu situación (aprender a curar, levantar tu cabaña, casarte, ser buena cazadora, que tu casa no deba nada) y eliges una o dos; la gente viene a ti con lo suyo (pedir, cobrar, reprochar, contar, invitar); y cada campaña trae 5–8 historias escritas que protagoniza tu gente (13c).
    - **Qué verías:** siempre tienes algo que perseguir y alguien que te necesita; de vez en cuando, una historia con sabor a misión.
    - **Qué supone:** rejugable y fiel a la simulación; las historias escritas, pocas y revisadas por Iria.
  - **b) Como *Kingdom Come*: una historia principal escrita y muchas misiones secundarias.**
    - **Qué verías:** un relato largo y dirigido.
    - **Qué supone:** meses de escritura por campaña (y voces); el mundo se tuerce para que encaje la historia; se rejuega poco.
  - **c) Sin objetivos: vives y ves qué pasa.**
    - **Qué verías:** libertad total, como *RimWorld* o *Dwarf Fortress*.
    - **Qué supone:** lo más barato; mucho riesgo de aburrimiento para quien no se inventa sus metas.
- **★ a, porque** da el «siempre hay algo que hacer» de *Kingdom Come* sin escribir un mundo entero a mano, y lo que pasa sale de tu partida.
  - **Roi:** a.
  - **Iria:** a. Las historias escritas, con su certeza marcada y sin dioses con nombre ni mitos inventados (pregunta 9); la b obligaría a escribir mucho que no sabemos.
  - **Antía:** a. Ambiciones y peticiones pueden salir de sucesos de la simulación: barato y determinista. Irían en el núcleo y en la partida guardada, no solo en el texto, porque Unreal también las necesita. **Xoán:** a. Las ambiciones caben como páginas del cuaderno de «Tú», y cada historia escrita puede llevar su lámina de acuarela.
- **Para el chat:** **a) ★ ambiciones + la gente te pide cosas + pocas historias escritas**; b) historia escrita como KCD; c) sin objetivos.

### 22. ¿Cómo de libre es la conversación?

- **Por qué es de rumbo:** pides «la libertad de poder hablar de cosas más aleatorias o inesperadas». Si eso quiere decir escribir lo que quieras y que la persona conteste, cambia la técnica, el coste y el control de lo que dice la gente del juego.
- **Contexto:** hoy se habla por temas y la respuesta sale de la simulación (`hablar <persona> como-esta|ayuda|cuidame`; más temas en `primera-persona.md` §9). Iria revisa cada frase con la guía de habla.
- **Opciones:**
  - **a) ★ Temas que salen de la situación, «charlar de…» y gente que viene a hablarte.**
    - **Qué es:** al hablar, arriba salen 2–4 temas del momento (estás empapada: «¿Me dejas secarme en tu fuego?»; su hijo tose: «¿Cómo sigue el pequeño?»); debajo, los de siempre; y «charlar de…» con muchos asuntos sin prisa (el tiempo, el ganado, los antepasados, lo que se dice de otro castro, una broma). La gente también te aborda con lo suyo.
    - **Qué verías:** conversaciones que encajan con lo que pasa, y sorpresas que salen de la simulación.
    - **Qué supone:** todo sale de frases escritas con la guía de habla; partida reproducible; mucho que escribir, pero bajo control.
  - **b) Texto libre con un modelo de lenguaje (una IA) que habla por cada persona.**
    - **Qué verías:** escribes lo que quieras y te contesta.
    - **Qué supone:** lo más libre; pero respuestas que nadie revisa (anacronismos, contradicciones con lo que pasa en el juego), partidas que no se pueden repetir, coste por uso o un modelo pesado en el PC, y dependencia de terceros. **Iria:** sin revisión posible de lo que dice, choca con el rigor histórico; solo como licencia anotada en el códice.
  - **c) Mezcla: escribes a tu manera y el juego lo lleva al tema más cercano de a).**
    - **Qué verías:** preguntas como quieras; a veces no te entiende y te ofrece temas.
    - **Qué supone:** algo más de trabajo que a, sin los riesgos de b; se puede añadir después de a.
- **★ a ahora, y c más adelante si la echas en falta,** porque a da sorpresa con lo que pasa de verdad en tu partida y mantiene el rigor de lo que dice la gente; b rompe las dos cosas.
  - **Roi:** a.
  - **Iria:** a, y c más adelante si lleva siempre a frases revisadas. **La b tiene un problema histórico serio:** un modelo de lenguaje dirá cosas sin revisar (dioses con nombre, Roma, «celtas», moneda, giros de hoy) y yo no podría darle el visto bueno: solo entraría como licencia del director, anotada en el códice.
  - **Antía:** a. Frases fijas y repetibles, revisadas por Iria. Con un modelo de lenguaje (b) se pierde repetir la partida desde las órdenes y guardar y cargar idénticos, no funciona sin conexión, cuesta por partida y arriesga anacronismos; como mucho, más adelante, una capa opcional que no cuente como canon. **Xoán:** a ahora y c más adelante. La interfaz es la misma (temas como opciones en subtítulo); la c solo añade una caja de texto. La b rompe el rigor y la repetición.
- **Para el chat:** **a) ★ temas del momento + charlar de… + la gente te aborda**; b) texto libre con IA; c) escribes y el juego lo traduce a un tema.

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

_Las preguntas 10–12 (primera persona) las respondió el director el 16-12: [0025](0025-primera-persona-respuestas.md)._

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
