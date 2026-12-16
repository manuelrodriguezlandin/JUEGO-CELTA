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

### 14. Primera sesión en el PC de trabajo para empezar Unreal (bloquea los gráficos; 0040 §4 y §7)

_16-12, tarde: el director dice que su PC no da la talla; se trabajará en el **PC de su hermano** (0040 §7). Queda abierto **cuándo**; las opciones de abajo valen igual para ese PC._

**Contexto:**
- Lo que más preocupa ahora al director (gráficos, decoración, ambientación y fluidez) solo se puede ver de verdad en Unreal, y Unreal solo corre en su PC.
- En la nube tenemos renders fijos de Blender y el juego de texto.
- El núcleo ya compila y pasa las pruebas en Windows (CI), así que la integración está preparada (`tareas-pc.md` §1–3).
- Falta H0.6: medir el PC.

**Opciones:**
- **a) ★ Esta semana, cuando estés en casa: una primera sesión de unas 2–3 horas.**
  - **Qué haces tú:**
    - abres la app de Claude en el PC y activas Remote Control con una carpeta (Ajustes → Claude Code → Remote Control), o abres Claude Code allí;
    - aceptas los instaladores (Git, Visual Studio, CMake);
    - con tu cuenta de Epic instalas el Epic Games Launcher y Unreal Engine 5.8 (unos 100 GB; se puede dejar bajando de noche).
  - **Qué hace el estudio:** mide el PC, compila el núcleo y monta el proyecto.
  - **Qué verías en los días siguientes:** la primera escena en Unreal, el terreno real de Castrolandín (2 × 2 km) con el castro y la gente moviéndose según la simulación (H1.9), con sus fotogramas por segundo medidos.
  - **Para el proyecto:** empieza la fase 1B, y los gráficos dejan de ser imágenes fijas para ser el juego.
- **b) El fin de semana.** Lo mismo, unos días más tarde. Mientras tanto se sigue en la nube.
- **c) Todavía no.**
  - Se sigue en la nube con renders y con el texto.
  - **Pro:** no te quita tiempo.
  - **Contra:** los gráficos y la fluidez no se pueden juzgar en el juego; solo en imágenes fijas.

**Posturas:**
- **Xoán:** a. La luz (Lumen), la geometría de detalle (Nanite) y Megascans solo existen en Unreal.
- **Antía:** a. Hasta medir en el PC no hay presupuesto real de fotogramas.
- **Uxía:** a. El sonido según la distancia de la cámara solo se prueba en el motor.
- **Breogán:** a, cuando le venga bien al director.

### 15. Estilo de los marcos «rollo celta» de la interfaz (0042 §2)

**Contexto:**
- El director quiere una interfaz cálida, con marcos y adornos «celtas».
- Lo que hoy se reconoce como «nudo celta» (entrelazados) es arte cristiano de Irlanda y Escocia de los siglos VII–IX d. C., mil años después de Castrolandín.
- La cultura castreña tiene su propio repertorio, en piedra (las «pedras formosas», dinteles y jambas), en oro (torques y arracadas) y en cerámica (estampillas): sogueados (cordón trenzado), espirales, trisqueles, rosetas y círculos.
- Iria comprueba y fecha cada motivo antes de dibujarlo.

**Opciones:**
- **a) ★ Motivos castreños sobre materiales de la época.**
  - **Qué verías:** marcos como un dintel de granito con sogueado, paneles de cuero o lana tejida, botones de madera tallada, iconos grabados y adornos de espirales y trisqueles (que ya «suenan» a celta).
  - **Para el proyecto:** nada inventado; Xoán lo dibuja (material propio) y el códice puede explicar cada motivo con su fuente.
- **b) Nudos celtas clásicos (entrelazados irlandeses), como licencia creativa.**
  - **Qué verías:** lo que el público reconoce al instante como «celta».
  - **Para el proyecto:** un anacronismo de unos mil años que habría que explicar en el códice como licencia; choca con no llamar «celta» a esta cultura (0024 §2) y con el rigor del juego.
- **c) Mezcla.** Motivos castreños en todo el juego y entrelazados solo fuera de la partida (la portada o el logotipo), marcados como licencia.

**Posturas** (se completan cuando cada departamento la dé en el tablón):
- **Breogán:** a. Da el «rollo celta» que pide el director sin traer arte de otra época. Además, el estudio propone no usar en la interfaz las esvásticas curvas castreñas: están documentadas, pero hoy se leerían mal.
- **Iria:** a. Da el «rollo celta» con lo que de verdad es castreño, y el trenzado y el sogueado (bandas de cabos entrelazados) cubren buena parte de lo que se espera del nudo. Matiz: casi toda la decoración en piedra es de la fase final (ss. II a. C.–I d. C.) y del sur; vale para el marco de un juego que llega hasta la conquista si el códice dice de cuándo es cada motivo, pero no sale en los renders del año 1. Fuera de la interfaz: esvásticas, tetrasquel y molinete de cuatro brazos; el trisquel, solo curvilíneo. Xoán puede dibujar una muestra de la b, marcada «licencia, solo muestra», para que el director compare (`historia/04-hierro-castreno/decoracion-y-objetos-personales.md`).
- **Roi:** a. Los motivos son de la misma cultura, dos o tres siglos posteriores, no mil; en la interfaz, que está fuera del mundo como el códice, valen con una línea de explicación, y dentro del Castrolandín del 300 a. C. ninguno en 3D. Los materiales del estilo (lana en bastidor de roble, madera tallada, hueso, cuero, cordel, piel curtida) valen con cualquier respuesta, y nada de letras unciales, que son tan medievales como los nudos (`menus.md` §20).
- **Xoán:** a. El trenzado y el sogueado ya dan el aire de «cuerda tejida» con motivos de los propios castros; el nudo de la b es mil años posterior y chocaría con el códice. La c deja la portada abierta como licencia si el director la quiere. Las tres, dibujadas en la lámina de la maqueta v3 (captura 35).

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
