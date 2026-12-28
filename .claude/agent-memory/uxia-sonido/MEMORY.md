# Memoria de uxia-sonido

Notas propias entre sesiones: lo que el director me dice directamente y lo que me sirve recordar. Lo que ya está en docs/ no se copia aquí.

## Aprendido (16-12)
- Freesound: el buscador HTML (`/search/?q=…&f=license:"Creative Commons 0"`) va sin cuenta; da 403 si se pide rápido (esperar 3 s entre peticiones). La licencia está en la página del sonido («Go to the full license text»). Vistas previas `…-hq.mp3` (128 kb/s) en cdn.freesound.org sin cuenta; originales, con cuenta (tareas-pc §6).
- xeno-canto: el cárabo en España, 30/30 NC. No contar con xeno-canto para aves.
- No hay grabación libre de molino de vaivén (las de «quern» de neilg son rotatorias): síntesis o grabación propia.
- Sin scipy en la nube; numpy sí. Filtros por FFT, limitador de ffmpeg sobremuestreado a 176,4 kHz para no pasar de −1 dBTP tras Vorbis.
- Muestra y guion: `docs/audio/` (mezcla_muestra.py, semilla fija).
- Fondos de aves de Freesound: si la ficha no lista especies, no se pueden verificar desde la nube; usar grabaciones de una sola especie (decidido tras revisión de Iria, 521360 retirado).
- Espectrogramas: `ffmpeg -lavfi showspectrumpic` + Read de la imagen; con estéreo sale en espejo (una banda falsa en el centro). Para tonos, mejor FFT media con numpy.
- Freesound: 403 a ratos aunque se espere 5 s; reintentar con 15 s. Guion de render (ganancia a −18 LUFS + limitador sobremuestreado + Vorbis q4) descrito en docs/audio/README.md.
- Muestras hechas: otoño (mezcla_muestra.py), invierno con temporal (mezcla_invierno.py) y siega de verano (mezcla_verano.py). Pendiente: lobos ibéricos CC0 más largos, canto de trabajo y siega real (grabación propia).
- Verano (16-12): sin trilla hasta que Iria confirme varas o mallo. Fichas de Freesound: `twitter:description`, `data-duration` y `title="Geotag:` dan descripción, duración y lugar. Ojo: grabaciones de «swallows» del sur de Francia pueden ser vencejos; mirar espectrograma. Aves de fondo en un viento: medir picos tonales en 1,5–6 kHz (<6 dB sobre el ruido = inaudibles).
- Para no saturar el limitador, el lecho (viento, grillos) debe ir alto; los cortes de hoz son transitorios con PLR ~19 dB.

## Música (16-12)
- Director (vía Breogán): 0032 §2 gaita y folk también dentro del mundo; matiz: «la banda sonora no tiene por qué ser solo gaita», gama gallega entera; acordeón fuera salvo que lo pida. Diseño en sonido.md §8.
- Freesound: no hay gaita gallega (ninguna licencia). «gaita» en Freesound = armónica/furruco. CC0 de prueba: 260864 (ronco medieval), 527278 (punteiro escocés).
- Bloqueadas en la nube: gl.wikipedia.org, cervantesvirtual.com, blog.turismo.gal. es.wikipedia sí va.

## Interfaz (16-12)
- Capa G hecha por síntesis (`docs/audio/interfaz.py`): modal (senos con decaimiento) para madera/piedra, ruido filtrado con envolvente para paño/cuero. Cuerno: serie armónica con formante ~900 Hz + tanh suave + paso bajo 1,6 kHz; sin el paso bajo sonaba a sintetizador (armónicos hasta 5 kHz).
- Provisionales míos P250–P254. Pendiente: visto bueno de Iria al cuerno como llamada a asamblea; cuerno real grabado.

## Sonido real y cámara (16-12, 0040 §5)
- Director: todo sonido, grabación real; síntesis solo marcador. Lo que se oye depende de la cámara. Hecho: sonido.md §14, P290–P296, muestra castrolandin-camara-niveles.ogg (camara_lod.py), interfaz regrabada (interfaz_grabada.py), síntesis en docs/audio/archivo-sintesis/.
- Freesound: cuerno de vacuno CC0 = 835316 (Fenodyrie, 70 cm, ~220 Hz, sala). No hay CC0 de cuero sobre madera ni caja con bisagra de madera.
- Mezcla: normalizar la IR de reverberación por energía tras un paso bajo sube los graves ~9 dB y hace saltar tonos estables (cuerno) ±5 dB: normalizar por ganancia media 100 Hz–2 kHz y mezclar seco lo tonal.
- Cachés de vistas previas decodificadas: scratchpad/wav/<id>.raw (si sobreviven).
- Pendiente: visto bueno de Iria al cuerno grabado (y si pedir uno corto).

## QA (0052 §9)
- 16-12: primera ronda QA del modo persona y un_ano.txt; informe en el tablón («QA · Uxía»). Jugar por tubería: `printf 'dia 30\nllevar 28\n...\nsalir\n' | build/uxia/sim/galsim_texto --seed 7` (ejecutar desde el scratchpad: graba ordenes-partida.json y .partida en el cwd).
- Tareas y lugares del modo persona van por id (`segar_trillar`, `rio_fuente`, `croa`); casos útiles: seed 7 día 36 (lluvia fuerte 26–28-IV), seed 13 día 60 (Comea [67] con bebé).
- 17-12: QA de «Una vida» (M1). Salir es `fin` (no `salir`). Compilar solo `--target galsim_texto` (1 min). Una vida: `--modo vida --seed 7`, `elegir N`/`llevar N`. Casos: seed 11 Tridia [63] con bebé Condisa [154]; tras `--cargar` en vida, «casa de Sin nombre [0]». P500/P501/P503/P504 estaban sin aplicar ese día.
- 17-12: QA de zonas y encargos (0055). Guiones propios con `--guion archivo` (más cómodo que tubería). En El común no existe `dias N` (es `dia N`); sí en Una vida. Casos: `zona sugerir` mete todos los campos en las tierras de abajo (seed 7 y 11); «ya está lo de este año» se repite (seed 42 guion zonas.txt; seed 7 braña).
- 17-12 (7:00): QA 2 de Una vida. Conductor interactivo `scratchpad/tools/drive.py SEMILLA PERSONA DÍAS SALIDA` (CASA=1 pide `casa` cada franja); `dormir` de día salta el día entero. Casos: seed 42 Corollea [67] (hijas 3 y 0), seed 7 Deocena [74] (hijos 5 y 1), seed 7 `elegir 2` = Apana [46]. Fallos: peticiones de ayuda desde fuera de tu sitio (todas por la mañana), «Nace Sin nombre [153]» (seed 42, 16-IV), parte de organizador tras `--cargar`.
- 17-12: QA 4 de Una vida (main c76500c): 8 de 9 arreglos bien. Scripts en `scratchpad/qa4/` (drive.py, run.py, chats.py: cuenta charlas, cortes, casa, repeticiones). Fallo nuevo: parte «Duermes en la cabaña a medias» frente a `casa` «bajo su techo» (y «bajo su techo; sin cabaña»). Mi postura a Roi: cortes ~0,5/día sin temas, bajar suelo CH5.

## Etapa 4 de C1 (18-12)
- Hecho sonido.md §15 y muestra castrolandin-atentos-robo-alba.ogg (mezcla_atentos.py). Provisionales con nombre de trabajo S1–S9 (P800–P809 ya ocupados: mirar el último P de provisionales.md antes de numerar).
- Freesound: preview = cdn.freesound.org/previews/<id//1000>/<id>_<userid>-hq.mp3; el userid sale de la página. Descripción: div `soundDescriptionSection`. Cribar sin oír: planitud espectral 200–4000 Hz por segundo (<0,05 = tono: cencerro, motor, silbido).
- Pendiente de Iria: cuerno como aviso de robo, golpes en caetra, material de la caetra.

## M1, monte y quema (18-12)
- Hecho sonido.md §16 (P870–P878) y muestra castrolandin-monte-quema.ogg (mezcla_quema.py). Fuego CC0: 755366 (pino, de cerca), 564621 (lazo con chasquido a 8,7 s). Freesound no tiene CC0 de «dartford warbler», «billhook», «gorse fire» ni «heather burning».
- Mezcla: el viento 276294 es muy bajo (−51 dB RMS, la mitad <100 Hz): en los lechos va a +8/+14 dB. Domar crestas de fuego y ramas con tanh a 10–14 dB sobre su RMS (`tame`) antes del limitador; buscar el pico con argmax si el limitador va a trabajar mucho.
- Pendiente de Iria: §16.10 (hoz/podón, ramas verdes, con qué se prende, apagar el tejado, aves por etapa).
- Monte v2 (18-12): CC0 útiles de Freesound: 846861 paja de tejado ardiendo (muy baja, paso alto 700 Hz), 319208 palo en hierba seca, 384362 caídas de tierra, 432170 soplos, 763461 agua en césped, 454062 gritos lejanos (×0,82 y <1 kHz = voces sin palabras). No hay CC0 de soplar brasa ni de pala de madera.

## QA M2 charlas (18-12)
- Informe docs/qa/qa1-charlas-m2.md (rama claude/qa-m2). Scripts en scratchpad/qam2/ (drive.py SEMILLA 'elegir N' SALTO DÍAS SALIDA, env ANSWER=1|2|cycle, NIGHT=sabes, EXTRA=--pruebas, BIN; days.py cuenta días sin decidir).
- Verano = `dias 105` (4-VII), invierno = `dias 290` (5-I). En Una vida «seguir hasta aviso» = «seguir».
- Fallos para revisar en la QA 2: load de LifeSystem (kind>kWood, count_ok 51/31), {nino} sin rellenar, te cuentan lo tuyo (seed 42 Reburra parto 9-I), sabes con ids internos.

## U1a de Unreal (19-12)
- Hecho sonido.md §17, docs/audio/u1a (4 lechos 120 s en bucle + 10 sueltos), mezcla_u1a.py + render_u1a.sh (sin limitador: tame en numpy para no romper el bucle). tools/unreal/sonido_primera.py, llamado desde primera_nivel.py; primera.ps1 -Tiempo.
- Unreal falso propio: scratchpad/uxia_mock (mock = mock2 de Antía + audio + ActorComponent; run.py; variables MOCK_NO_OGG, MOCK_NO_LOOPING, MOCK_NO_PATHS).
- La interfaz C no da el tiempo; propuesta galsim_world_weather en §17.4 para Antía. Riesgo: -nosound del editor y la importación de .ogg, solo se ve en el PC.
- Arreglos U1a (19-12, tras Iria): lluvia 651189 (Harz, CC0) por 26220 (canalón); corneja fuera (56234 sin especie). Corneja CC0 candidata: 181088 (Rabenkrähe, sin país). showspectrumpic con `stop=` pinta una banda falsa ~700 Hz: confirmar tonos con numpy. Detectar goteo regular: autocorrelación del tren de golpes (envolvente 5 ms, 1,5–8 kHz).

## QA 4b texto (19-12)
- Informe docs/qa/qa1-4b-texto.md (rama claude/qa-4b-texto). Scripts y salidas en scratchpad/qa4b/. Robo de semilla 42: 13-IV (no oído, casa de Vecius [39]); semilla 9: 21-III, oído (Veroblius). `seguir` ×200 ≈ 38 años en 1 min.
- Para revisar en la QA 2: Q1 (`llevar` tras `perseguir ya` cuenta otra persecución), Q2 (papel encabeza/cura y pick_party), Q3 (robo oído «salen ya de noche»), Q4 (Una vida en tercera persona), «uno cerdo».

## QA 3 de M2, visitas (19-12)
- Informe docs/qa/qa3-m2-visitas.md (rama claude/qa3-m2-visitas). Scripts en scratchpad/qa3/ (drive.py con FOOD=n para `responder comida n`; days.py cuenta también «responder comida» y la línea del alba; names.py busca nombres repetidos).
- Casos: 42 Reburra 5-I visita a Condisa (cumplida), 15-I a Adronus (anulada en silencio por calentura); 11 Medama 4-VII obra en la siega (anulada en silencio); primavera = `dias 60` (obras ajenas en 11 y 3). Romper la visita: `hacer cuidar` ya en la casa visitada (por la mañana no sirve).
- QA 2 de la 4b (20-12), rama claude/uxia-qa2-4b (47ccf52): `docs/qa/qa2-4b-encabezar.md`, 2 críticos (E1 guardar tras 802/803 en Una vida no carga; E2 muerte de tu persona atasca seguir/dormir), 5 medios, 10 bajos; revisar E1–E6 en la siguiente QA.

## QA de M2b (20-12)
- Informe docs/qa/qa-m2b.md (rama claude/uxia-qa-m2b, 8f22bae). Scripts en scratchpad/m2b/ (drive.py con idle 0,04 s: 2 años en 1 min; tpl.py+scan.py reconocen las plantillas M2b en los registros; mk.py convierte un registro del driver en guion). Sin críticos; M1–M6 para revisar: tema 10 de tu propia casa, respuestas del 10, la misma frase por dos personas, ids entre comillas, «sabes» sin pleito y --pruebas sin el suceso.

## QA calidad 0082, 2.ª ronda (22-12)
- Informe docs/qa/qa-calidad-0082-2.md (rama claude/uxia-qa-calidad-2). Conductor de Una vida: scratchpad/qa5/v/drive.py (env SAVE=180:nombre, K0 = respuestas ya dadas para repetir tras cargar; el «seen» se vacía cada noche, las charlas se numeran por día).
- Casos: semilla 42 Reburra (elegir 3) pare el 2-I-299; vigías por defecto de 12–13 (constante en conflicts_plan.cpp); `--sin-trueque` cambia la huella sin línea en el texto.
- Lección: comprobar cada P «hecha» en pantalla; ESTADO dio por cerrada la calidad con P1304–P1315 a medias.

## QA 4, robo y un año de El común (25-12)
- Informe docs/qa/qa4-robo-y-un-ano.md (rama claude/uxia-qa4). Los 10 de la QA 3, arreglados. Ayudante: scratchpad/run.sh (nombre, opciones, órdenes → guion y salida).
- Casos: semilla 23 (`meta 1`, `zona sugerir`, `seguir`, `seguir hasta aviso`) para el año de El común; semilla 41 `robo-forzado 10` (dos robos); semilla 5 `robo-forzado Mearus` + `res-vista 1` + `ir-a-por 1` tras un `dia`.
- Revisar en la próxima: pareja en dos persecuciones (1), 804 sin corte (2), «lo justo» con dos cifras (6), meta techo con cabañas a medias (7), zonas circulares (8).

## U3b colocar y U3c robo con pelea (25-12)
- Hecho sonido.md §18 (provisionales U3-1…U3-8 sin número), muestras castrolandin-colocar-sitio.ogg y castrolandin-cercado-robo-pelea.ogg (docs/audio/mezcla_u3.py colocar|cercado). Rama claude/uxia-sonido-u3.
- Herramientas en scratchpad/tools: fs.sh USER ID (ficha+licencia+raw), fss.sh "consulta" (busca CC0), an.py (golpes), tone.py (tonos 1,5–6 kHz). Freesound da 403 tras ~6 peticiones: esperar 20–30 s.
- CC0 nuevos: 369816 estaca (solo el golpe: aves patagónicas entre golpes), 664929 cuerda, 574444 palos, 485279 palo en el aire, 480805 gritos (otra lengua: ×0,85 y <800 Hz). 483316 antorcha descartada (voces de rodaje).
- Mezcla: no usar tame global a 14–20 dB sobre el RMS del total (aplana todo lo puntual al mismo pico); tame a 30 y el limitador. Mirlo no canta en otoño.
- Tras Iria (§18.12–13): voces ininteligibles = al revés + ×0,85 + <600 Hz + llamadas cortas; mujer CC0 852535 (marcador); voces propias de hombres y mujeres obligatorias antes del 30-7-2027. Comprobar aves también DENTRO del tramo de cada golpe.

## Mejoras 7 y 8 y DU12 (25-12)
- sonido.md §19 y muestra castrolandin-apertura-llegada.ogg (mezcla_apertura.py, solo caché de scratchpad/wav, sin bajar nada). Provisionales S19-1..6.
- DU12a: docs/qa/du12-cinco-cosas-raras.{txt,md}, semilla 42 día 359 (14-III-299). Jugar con `cat guion - | galsim_texto`; --cargar pierde novedades, concordia y detalle de obras (fallos pasados a Antía).
- Buscar sucesos en un año: guion con `dia 3` + `gente` ×120 y awk por fecha (scan42.out). Un encargo sí/no depende del día: probar varios días en paralelo.

## U4a primera persona (25-12)
- sonido.md §20 (S20-1..6), muestra castrolandin-primera-persona-cabana.ogg (mezcla_primera_persona.py), fuentes.md §11. Rama claude/uxia-primera-persona.
- CC0 nuevos: 720441 descalzo en tierra (muy limpio, el mejor), 734248 fuego binaural (chimenea: hp 150, marcador). Candidatos: 670305 hierba mojada (botas), 683520 barro, 451861 suelo de tierra calzado.
- Domar los chasquidos en su pista (tame 16 en el fuego), no en la mezcla: tame global a 30.
- Pedido a Antía: galsim_world_person_body con rest[3] y wet[3] por franja. El suelo lo pone Unreal (material físico); mojado de galsim_weather streak/dry_run.

## QA 6 colocar y robo junto (26-12)
- Informe docs/qa/qa6-colocar-y-robo-junto.md (rama claude/uxia-qa6). Casos: semilla 23 año 1 (todas quieren el 23), 1-IX-290 seis cabañas podridas (`seguir hasta aviso` ×69); robos largos con `seguir` ×100 en semillas 41 y 5 (R1–R3). du12.partida en docs/qa, carga bien; no escribir `parte` tras cargar (G1).
- Revisar en la próxima: C1, C4, C5, C7, R1–R3, G1.

## Tema de la apertura (0089 §2, 26-12)
- sonido.md §19.8 (S19-7), tema_apertura.py: caramillo por guía de ondas STK reescrita (afinar con freq×0,6555, no 0,66666: si no, sale 30 cents alto) + tarareo con pulsos de Rosenberg y formantes. Bucle Python con listas, ~10 s.
- DU14g medido con ponderación K aproximada por ventanas de 0,4 s: el tema a −20 dB da ≥ 8,7 LU de margen. Rama claude/uxia-tema-apertura.

## QA mesa y gente de fuera (26-12)
- docs/qa/qa-mesa-y-fuera.md; guiones en docs/qa/guiones-mesa-fuera/. Truco: 30 semillas × 100 «seguir» en debug, 3 en paralelo con xargs -P 3, ~2 min; contar líneas por parte con un Python que parte por «\n> ».
- Revisar en la próxima: F1 (Sin nombre en la copia del día de la llegada), M1 (aceptar tras «Lo dejamos aquí»), M2 (vaca por oveja), F2, N1.

## QA regalo y bodas (27-12)
- docs/qa/qa-regalo-y-bodas.md; guiones en docs/qa/guiones-regalo-bodas/. Revisar: R1 (lazo invisible), B3 (boda sin corte en «dias»), R2–R4, B1 (casa del que llega).
- Trucos: «bodas» solo con --pruebas y en El común (peso por vecino y recelo). Una vida franja a franja = «seguir ×3 + dormir» por día (~3 min por 10 años en debug); «dias N» no enseña nada del mundo. Bodas en semillas 8 (1-III-296), 14 (se va, 1-III-299; llevar Viriatus el 28-II) y 18 (Nicer [190]).

## QA jugable (28-12)
- docs/qa/qa-jugable.md + docs/qa/qa-jugable/ (ab.sh: A/B contra un control con la misma semilla; met.py compara los partes; vida.py conduce Una vida). Método útil: cada acción contra el control, no fiarse de las frases.
- Hallazgos que hay que volver a mirar: el castro se juega solo, normas 103/105/110/111 sin aplicar, el barro que no adelanta la obra, prestar sin parientes, la tarjeta de Ganado de la despensa fija (18·36·24·12), el regalo «han puesto: .». Postura 68b 69b 70a 71a 72a en pendientes.md.
## Vídeo del texto (28-12)
- `tools/video/terminal_video.py` + `sim/tests/guiones/video_texto.txt` (líneas `#@`: pantalla, desde/hasta/solo, resaltar, nota, juntar, en-variante). Rehacerlo: 2 min. Semilla 42 sin --pruebas: robo real el 13-IV-300 (vaca de Vecius), parto de Albura el 16-IV, temporal 29–30-XII, tarjeta de comida de Burnus el 12-VI-299.
