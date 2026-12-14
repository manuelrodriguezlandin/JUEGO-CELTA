# Registro de decisiones

Cada decisión importante tiene su archivo (`NNNN-titulo.md`) con contexto, decisión, alternativas y consecuencias.

- **Técnicas:** las toma el estudio y se registran aquí.
- **De diseño** (todo lo que el jugador notaría al jugar): se consultan antes al director. Mientras esperan respuesta viven en [`pendientes.md`](pendientes.md); cuando el director responde, se pasan a este registro y se quitan de pendientes.

| Nº | Decisión | Tipo | Fecha | Estado |
|---|---|---|---|---|
| [0001](0001-arquitectura-nucleo-y-motor.md) | Núcleo de simulación C++ propio + Unreal Engine 5.8 como presentación | Técnica | 2026-12-08 | Aceptada |
| [0002](0002-herramientas-pruebas-y-ci.md) | C++20, CMake, doctest, generador aleatorio propio e integración continua | Técnica | 2026-12-08 | Aceptada |
| [0003](0003-datos-y-calendario.md) | Datos en JSON con fuentes obligatorias; calendario interno | Técnica | 2026-12-08 | Aceptada |
| [0004](0004-ronda-1-pilares-realismo-idiomas-multijugador.md) | Ronda 1: pilares con igual peso, realismo con dificultad que suaviza y aceleración del tiempo, castellano primero, un jugador (cooperativo futuro) | Diseño | 2026-12-08 | Aceptada |
| [0005](0005-determinismo-estricto.md) | Determinismo estricto entre plataformas: lógica en coma fija y prueba de oro en CI | Técnica | 2026-12-08 | Aceptada |
| [0006](0006-lector-json-propio.md) | Lector de JSON propio: números como texto convertidos a coma fija, orden del archivo y entrada estricta | Técnica | 2026-12-09 | Aceptada |
| [0007](0007-demografia-de-fondo.md) | Demografía de fondo provisional en el núcleo (tabla de vida, parejas y nacimientos desde `data/demografia.json`), exportación JSON e informe de simulación | Técnica | 2026-12-09 | Aceptada |
| [0008](0008-ronda-2-prototipo-y-directrices.md) | Ronda 2 (Castrolandín, 300 a. C., vecinos simplificados, tendencias por sexo y edad, *Lethes: Terra Castrexa*) y directrices: tasas que varían por castro, segregación de grupos, oficios transmitidos, especialista en curar, animales y todas las fuentes de alimento, mijo en mayo–junio | Diseño | 2026-12-09 | Aceptada |
| [0009](0009-rondas-3-y-4-personas-castrolandin-y-alimentos.md) | Rondas 3 y 4: necesidades y emociones ampliables, parejas con peso de las familias, oficios con maestría que reparte el castro, fundación por presión; la partida empieza con la llegada a Castrolandín de 40 personas de Alto do Castro, que se simula entero en paralelo; caza con métodos, maestría y poblaciones que se estiman explorando; especies sin restos como reconstrucción; pesca de río y salidas al curso bajo | Diseño | 2026-12-10 | Aceptada |
| [0010](0010-varios-asentamientos.md) | Varios asentamientos en el núcleo: registro de asentamientos, residencia de cada persona, sucesos de unión, fundación y mudanza, parejas entre castros (provisional) y partida guardada v4 | Técnica | 2026-12-11 | Aceptada |
| [0011](0011-regla-de-contenido-solo-adultos.md) | Regla de contenido en la demografía: parejas e hijos solo entre adultos (18 años); edad de emparejamiento de la mujer 19 ± 1 como licencia creativa | Contenido y técnica | 2026-12-11 | Aceptada |
| [0012](0012-residencia-casa-herencia-y-viudez.md) | Residencia 60/40 hacia la familia del hombre; empezar con los padres y casa propia después; cabeza de casa el hombre mayor y luego su viuda; herencia variable por familia salvo costumbre del castro; la viuda conserva la casa y lo bien visto es que se vaya a la del nuevo marido; personas con memoria de lo vivido y de lo que pasa entre otros | Diseño | 2026-12-14 | Aceptada (huérfanos, provisional) |
| [0013](0013-renders-con-blender-y-datos-del-ign.md) | Renders fuera de Unreal con Blender (`bpy`) y datos del IGN (MDT05/MDT25 y PNOA, CC BY 4.0); planta de Castrolandín digitalizada de la ortofoto y comprobada con la fig. 25 de Parcero-Oubiña et al. 2009 | Técnica | 2026-12-14 | Aceptada |
