# Biblia histórica

Base documental del juego sobre la Galicia prehistórica y protohistórica, del Neolítico a la conquista romana. Todo sistema, dato o texto del juego que pretenda reflejar el pasado debe apoyarse en estos documentos.

## Método

- **Etiquetas de certeza en cada afirmación:**
  - **[CONSENSO]** — acuerdo académico.
  - **[DEBATIDO]** — posturas enfrentadas; se explican y se dice quién las sostiene.
  - **[RECONSTRUCCIÓN]** — hueco rellenado con analogías justificadas (otras regiones, etnografía, épocas cercanas). No es un hecho.
  - **[SIN VERIFICAR]** — dato que no hemos podido comprobar en una fuente. No se usa en el juego hasta verificarlo.
- **Fuentes comprobadas:** solo se cita lo que alguien del estudio ha consultado. Nada de páginas, DOI o cifras de memoria.
- **Autores clásicos** (Estrabón, Plinio, Mela, Ptolomeo, Apiano, Floro, Orosio, Dión Casio…): se leen con espíritu crítico, porque escriben desde Roma, a veces de oídas y con intereses propios.
- **Cada época es distinta:** en el Neolítico no hay castros ni "celtas"; las transiciones son graduales y desiguales según la zona.
- **Zonas:** costa/interior, norte/sur, granito/pizarra; cuando un dato solo vale para una zona, se dice.
- **Revisión:** antes de integrar contenido en `data/` o en textos del juego, pasa por Iria en modo revisión (`.claude/agents/iria-historia.md`), en una instancia distinta de la que lo escribió.

## Plantilla de documento

1. Resumen (5–10 líneas).
2. Tabla de **parámetros para la simulación**: valor, rango, certeza, fuente.
3. Desarrollo por apartados (sociedad y parentesco, demografía, economía y dieta, tecnología y herramientas, arquitectura, guerra, creencias, comercio, paleoambiente…), con etiquetas.
4. **Implicaciones para el juego.**
5. **Lagunas y preguntas abiertas.**
6. **Fuentes** (referencia completa y URL si la hay).

## Índice

| Documento | Contenido | Estado |
|---|---|---|
| [`cronologia.md`](cronologia.md) | Marco cronológico general y anclas | Fase 0 |
| [`01-neolitico.md`](01-neolitico.md) | Neolítico (c. V–IV milenio a. C.): primeras comunidades productoras y megalitismo | Fase 0 |
| [`02-calcolitico.md`](02-calcolitico.md) | Calcolítico: primera metalurgia, campaniforme, petroglifos | Fase 0 |
| [`03-bronce.md`](03-bronce.md) | Bronce Inicial, Medio y Final atlántico | Fase 0 |
| [`04-hierro-castreno/`](04-hierro-castreno/) | Edad del Hierro y cultura castreña (sociedad y demografía; economía, dieta y calendario; arquitectura y yacimientos; guerra, creencias y comercio; caza, pesca, recolección y fauna; salud, medicina y curación; oficios y artesanía; crisis demográficas) | Fase 0–1 |
| [`04-hierro-castreno/caza-pesca-metodos-y-poblaciones.md`](04-hierro-castreno/caza-pesca-metodos-y-poblaciones.md) | Métodos de caza y pesca (arco, honda y cetrería, con su certeza), maestría de cazadores y pescadores según la etnografía, dinámica de poblaciones de ciervo, corzo, jabalí y peces con rendimiento sostenible, y cómo se estima un recurso (rastros, avistamientos, CPUE); complementa `caza-pesca-recoleccion-y-fauna.md`. Fuentes nuevas sobre todo por extractos; revisado por el revisor histórico el 11-12-2026 y corregido | Fase 1 |
| [`04-hierro-castreno/crisis-demograficas.md`](04-hierro-castreno/crisis-demograficas.md) | Frecuencia y gravedad de hambres, epidemias y violencia para el castro del Hierro II; cómo medir las crisis; enfermedades anacrónicas; cuenta de calibración (fondo de e0 = 27,7 y 5,5 hijos → e0 = 24,6 y crecimiento ≈ 0 %) | Fase 1 |
| [`04-hierro-castreno/tiempo-anual-y-cosechas.md`](04-hierro-castreno/tiempo-anual-y-cosechas.md) | El tiempo de cada año y las cosechas: variabilidad de lluvia y heladas, análogos de la Galicia moderna (rogativas de Santiago, 1675–1715), sensibilidad de cada cultivo, generador de años normales y lluviosos con siete sucesos y cuenta de calibración (1 escasez de cada 6 años, 1 mala cosecha grave de cada 16); revisado por el revisor histórico el 12-12-2026 y corregido | Fase 1 |
| [`04-hierro-castreno/ganado-rebanos-y-manejo.md`](04-hierro-castreno/ganado-rebanos-y-manejo.md) | Ganado: especies y tamaño (vacas de unos 108 cm, ovejas de unos 50 cm), composición del rebaño y edades de sacrificio (Cantodorxo leído entero), reproducción con Varrón y Columela, alimentación, pasto y alojamiento, productos y trabajo, pérdidas, rebaño por casa y comprobación con la dieta; modelo de crecimiento de cada especie; revisado por el revisor histórico el 12-12-2026 y corregido | Fase 1 |
| [`04-hierro-castreno/parentesco-y-parejas.md`](04-hierro-castreno/parentesco-y-parejas.md) | Parejas: uniones entre parientes en el ADN antiguo (sin verificar), epigrafía de los *castella* y movilidad de las mujeres, endogamia y distancias de boda en la Galicia del s. XVIII, diferencia de edad, tabúes comparados y autores clásicos; mediciones de la simulación por tamaño del grupo de candidatos; revisado por el revisor histórico el 12-12-2026 y corregido | Fase 1 |
| [`04-hierro-castreno/cooperacion-y-conflicto.md`](04-hierro-castreno/cooperacion-y-conflicto.md) | Cooperación y conflicto: trabajo comunal y cálculo del parapeto de Castrolandín, la casa y la comunidad (modelo segmentario de Sastre frente a la «sociedad de casas»), ayuda mutua por analogía (roga, Vilarinho da Furna, monte comunal), banquetes, disputas, violencia, prestigio y autoridad, y relación entre los dos castros; revisado por el revisor histórico el 12-12-2026 y corregido | Fase 1 |
| [`04-hierro-castreno/residencia-y-herencia.md`](04-hierro-castreno/residencia-y-herencia.md) | Residencia, casa y herencia: la casa castreña en la arqueología, residencia tras el matrimonio (ADN de otras regiones, Estrabón, epigrafía), quién encabeza la casa y quién hereda, con la Galicia moderna como analogía (Cotobade, interior de Lugo) y la viudez; revisado por el revisor histórico el 12-12-2026 y corregido | Fase 1 |
| [`04-hierro-castreno/trabajo-tiempos-y-rendimientos.md`](04-hierro-castreno/trabajo-tiempos-y-rendimientos.md) | Trabajo: tiempos y rendimientos de cada tarea (molienda, labranza con bueyes o a mano, siega, trilla, hilado y tejido, leña, agua, bellota, ganado, cabaña y casa de piedra, murallas y fosos), capacidad por edad y sexo y días de trabajo al año, todo por analogía (agrónomos romanos, Navarra de 1895, Galicia de 1909, etnografía y arqueología experimental); parámetros de equilibrio para H1.5; revisado por el revisor histórico el 14-12-2026 y corregido (falta una segunda revisión antes de llevar cifras a `data/`) | Fase 1 |
| [`04-hierro-castreno/indumentaria-y-aspecto.md`](04-hierro-castreno/indumentaria-y-aspecto.md) | Base de la biblia visual (0023 §3): ropa, tejidos, tintes, calzado, peinado, adornos y aspecto físico, con lo que vale para el 300 a. C. y lo que solo para la fase final (Estrabón III 3, 6–7 y III 4, 17 y Diodoro V 33–34 cotejados en Loeb; orfebrería y fíbulas con Parcero-Oubiña et al. 2009 y Peña Santos 1992); 11 tipos de persona de Castrolandín en el trabajo y en la fiesta; entorno visual de Cuntis (árboles, cultivos, fauna, ganado antiguo frente al actual) con la lista de anacronismos y dudosos; enseres y decoración de la casa y de la croa. Pendiente de revisión independiente | Fase 1 |
| [`04-hierro-castreno/decoracion-y-objetos-personales.md`](04-hierro-castreno/decoracion-y-objetos-personales.md) | Base de 0042: repertorio decorativo castreño (piedra, oro, cerámica) con su fecha y si vale para el 300 a. C., materiales para la interfaz, el «nudo celta» (insular, ss. VII–IX d. C.) y La Tène, esvásticas curvas y recomendación; lo que lleva encima una persona hacia el 300 a. C., recipientes de carga con capacidades de equilibrio, analogías (Hallstatt, Ötzi, Galicia moderna) y dónde se guardan las cosas en la casa. Primera pasada (16-12-2026), pendiente de revisión independiente | Fase 2 |
| [`04-hierro-castreno/territorio-del-castro.md`](04-hierro-castreno/territorio-del-castro.md) | Territorio de un castro: visibilidad, área de captación (isócronas de Fábrega), distancias entre castros, límites, caminos e inseguridad (Estrabón leído con crítica); gobernar varios castros, dinastías y diplomacia (jefatura frente a asamblea, *principes* y *castella*, téseras, redes de parentesco, *oppida* del sur, rehenes, dones y banquetes) con qué tiene base y qué sería licencia; ventajas de «controlar una zona». Primera pasada (16-12-2026), pendiente de revisión independiente | Fase 5 |
| [`05-conquista-romana.md`](05-conquista-romana.md) | De Bruto a la organización augustea; ficha para el director de eventos | Fase 0 |
| [`05-roma/si-gana-roma.md`](05-roma/si-gana-roma.md) | Qué le pasaba a una comunidad del noroeste cuando ganaba Roma, como salidas jugables: *deditio*, rehenes, desarme, tributo y *munera*, levas de auxiliares, minas, esclavitud, seguir en el castro, bajar al llano, *castella* y *populi*, Edicto del Bierzo y su debate, téseras de hospitalidad y patronato, revuelta y ocultación; tabla para Castrolandín y el Umia. Completo (16-12-2026), pendiente de revisión independiente | Fase 7 |
| [`05-roma/roma-material-y-cultural.md`](05-roma/roma-material-y-cultural.md) | Roma material y cultural: campamentos, calzadas y miliarios, teja y casa cuadrada, equipo del soldado (fin de la República y Augusto), lengua, religión e *interpretatio* (epigrafía de la EDH), moneda. Primera pasada (16-12-2026): falta la ropa civil y cotejar el equipo con bibliografía especializada | Fase 7 |
| [`fuentes-clasicas.md`](fuentes-clasicas.md) | Guía crítica de los autores grecolatinos | Fase 0 |
| [`pueblos-y-onomastica.md`](pueblos-y-onomastica.md) | Etnónimos, *castella*, nombres de persona y de lugar | Fase 0 |
| [`guia-de-habla.md`](guia-de-habla.md) | Cómo hablan en castellano las personas del juego (licencia creativa, 0020 §5): palabras y giros que se evitan y por qué (etimologías comprobadas en el DCECH), cómo nombrar el tiempo, las medidas, los parientes, los cargos y los lugares, nombres propios sin castellanizar, ejemplos, y voces y música para Uxía (0020 §4, con Estrabón III 3, 7 y Silio Itálico III 344–353 cotejados). La entrada del códice para el jugador está en `../codice/lengua-y-habla.md`. Registro provisional (0020 §2); revisada por Iria en una instancia independiente el 16-12-2026 | Fase 1 |
| [`paleoambiente.md`](paleoambiente.md) | Clima, vegetación, fauna, costa y nivel del mar por época | Fase 0 |
| [`zonas-y-geologia.md`](zonas-y-geologia.md) | Zonas de Galicia, relieve, ríos, geología y materiales | Fase 0 |
| [`castros/castrolandin.md`](castros/castrolandin.md) | Ficha arqueológica de Castrolandín (Cuntis), castro base del prototipo: emplazamiento, fases, defensas, casas, población, economía y vecinos | Fase 1 |
| [`castros/alto-do-castro.md`](castros/alto-do-castro.md) | Ficha arqueológica de Alto do Castro o castro de Laxos (Cuntis), de donde sale el grupo fundador y socio principal: tres fases fechadas por C-14 (ss. V–I a. C.), defensas, cultura material, población y relación con Castrolandín. Fuentes leídas a texto completo (TAPA 37 y 29) | Fase 1 |
