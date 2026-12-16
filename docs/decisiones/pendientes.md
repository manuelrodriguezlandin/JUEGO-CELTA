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

Cada ronda lleva 5 como máximo. Ahora mismo ninguna bloquea trabajo en curso. La 10 (orden del encargo de menús, campañas y Roma) se respondió el 16-12: 10a, en [0036](0036-menus-campanas-mapa-faccion-roma.md) §4.

_Las preguntas 1–3 (construcción, nombre de la cultura y orden de las fases) las respondió el director el 16-12: [0024](0024-construccion-nombre-y-orden-de-fases.md). Las demás conservan su número._

_Las preguntas 11–13 (campañas) se respondieron el 16-12: 11 con una d cambiada (capítulos que se cierran por objetivos, primer tramo de unos 20 años y una rama si gana Roma), 12b y 13c → [0038](0038-campanas-alcance-derrota-e-historia.md)._

La pregunta 16 (¿enferma ya en la v0?) se respondió el 16-12 por la tarde, ampliada: enfermedad realista y jugable, mojarse con aguante de 3 horas y clima con efectos en salud, rendimiento y humor: [0048](0048-mojarse-enfermedad-jugable-y-clima-con-efectos.md).

_Las preguntas 14 (primera sesión de Unreal: b, el fin de semana) y 15 (marcos: a, motivos castreños) se respondieron el 16-12 por la tarde: [0044](0044-menu-mas-visual-marcos-castrenos-y-unreal-el-fin-de-semana.md)._

### 17. ¿Qué dirección visual siguen los menús?

- **Por qué es de rumbo:** fija el aspecto de toda la interfaz del juego (0044, 0048 §4: «tienen que ser mas agradables visualmente […] que sea mas creativo»).
- **Contexto:** Xoán ha hecho tres direcciones para el gestor y para «Tú» (artefacto «Lethes · Tres direcciones de los menús»; capturas en `docs/capturas/direcciones/`). Todas usan los marcos castreños (15a) como marco de la interfaz, no como objetos que vea la gente del año 1.
- **Opciones:**
  - **a) Diegética: la interfaz son objetos del mundo.**
    - **Qué vería:** avisos en tablillas de madera que se mecen, la casa en un paño tejido, lo que llevas sobre una piel con piedras para el peso.
    - **Qué supone:** la más inmersiva y la más cara (6–8 semanas de arte en Unreal); con muchos datos se lee peor. Iria: nada de dintel de granito grabado ni de cifras escritas en el año 1.
  - **b) Cuaderno pintado.**
    - **Qué vería:** el castro como lámina de acuarela sobre papel con notas a tinta; en «Tú», doble página con la persona en sepia y lo que lleva anotado.
    - **Qué supone:** la más original y la que mejor casa con el códice (4–6 semanas en Unreal).
  - **c) Cine limpio.**
    - **Qué vería:** el paisaje entero, cifras grandes sin cajas, avisos como subtítulos con retrato y paneles translúcidos que aparecen al señalar.
    - **Qué supone:** la más agradable de usar y la más barata (2–3 semanas en Unreal).
  - **d) ★ Mezcla: c para jugar (gestor) y b para «Tú», el códice y la crónica.**
    - **Qué vería:** en juego, el paisaje manda; al abrir a una persona o el códice, el cuaderno pintado.
    - **Qué supone:** coste medio; dos estilos que hay que coser bien.
- **★ d, porque:** la c da el placer de mirar el paisaje y se lee de un vistazo, y la b enseña la reconstrucción como tal, igual que el códice.
  - **Xoán:** c, o la mezcla c + b.
  - **Iria:** b para «Tú» y el códice, c para el gestor (la a abre la puerta a anacronismos con cada objeto).
  - **Roi:** d: el gestor se mira todo el rato y debe dejar ver el castro y leerse de un vistazo; «Tú» es una pausa con el inventario, y ahí las notas a tinta de la b explican cada objeto mejor que un panel.
  - **Antía:** pendiente (coste en Unreal según Xoán).
- **Para el chat:** a) objetos del mundo; b) cuaderno pintado; c) cine limpio; **d) ★ mezcla c + b**.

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
