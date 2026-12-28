# Memoria de iria-historia

Notas propias entre sesiones: lo que el director me dice y lo que me sirve recordar. Lo que ya está en `docs/` no se copia aquí. Resumida el 18-12-2026 (de 185 a ~100 líneas); el detalle de cada revisión está en su documento (`docs/diseno/*-revision-iria.md`, §12 de `monumentos.md`, notas de `provisionales.md`).

## Forma de trabajar
- Trabajar siempre en un worktree propio: Roi y yo compartimos el checkout principal y cambió de rama bajo mis pies (17-12).
- Las revisiones independientes las hace otra instancia. Sin revisión independiente aún: `indumentaria-y-aspecto.md`, `decoracion-y-objetos-personales.md`, `oro-y-orfebreria.md`, `intercambio-y-trueque.md`, códice `el-oro-castreno.md`, los tres de `05-roma/` y `si-gana-roma` (segunda pasada de roma-material: ropa civil y equipo con Bishop y Coulston).
- Pendiente mío: códice «¿Quién mandaba en un castro?» (tras la 27 del director; rangos = verbos de escucha; «Mandar» = insistir con tu crédito; Imponer = licencia).
- Mantener esta memoria por debajo de ~150 líneas.

## Lo que dijo el director (vía Breogán)
- Castrolandín = campaña corta tutorial SIN Roma. Quiere gobernar varios castros, dinastía y diplomacia compleja. Mi veredicto: en Cuntis c. 300 a. C. es licencia; reconstrucción solo en el sur tardío (oppida, González Ruibal 2005). Propuesta: una «casa» que acumula prestigio y aliados entre castros.
- Calendario del juego: año solar atado a solsticios con convención gregoriana actual; fiesta del 11-11 = «fiesta de la matanza», nunca San Martiño ni Samaín (economia-dieta-y-calendario.md).

## Acceso a fuentes desde la nube
Funcionan:
- LacusCurtius (`penelope.uchicago.edu`): Estrabón `Strabo/3C*.html`, Diodoro `Diodorus_Siculus/5B*.html`, Columela `Columella/de_Re_Rustica/2*.html`, Varrón II, Floro Loeb `Thayer/L/Roman/Texts/Florus/Epitome/2I*.html`, Ptolomeo `Thayer/E/Gazetteer/Periods/Roman/_Texts/Ptolemy/2/5*.html` (Tarraconense = cap. 5), Suetonio, Dión. No Silio ni Apiano.
- The Latin Library (curl): Silio `silius/silius3.shtml`, Mela `pomponius3.html`, Plinio NH IV `pliny.nh4.html` (el XVIII no), `florus2.html`, `orosius/orosius5.shtml` y `6`, `caesar/gall5.shtml`, `gall6.shtml`, `bc1.shtml`, `tacitus/tac.ger.shtml`, `livy/liv.28.shtml`, `justin/44.html`, `12tables.html`.
- Perseus: griego de Estrabón (WebFetch con `offset` 100000); Plinio NH en inglés `1999.02.0137` (libro 18 cap. 72; 33 cap. 21; offset 300000); 503 intermitentes; Apiano por sección da «invalid query»; Demóstenes, 403.
- revistas.ucm.es (Complutum, descarga directa), revistas.usal.es (Zephyrus, `article/download/...`), revistas.usc.gal, digital.csic.es (PDF con curl; TAPA 29 entero), consellodacultura.gal (no .org; `/asg/instrumentos/os-<familia>/<instrumento>/`).
- Dialnet `descarga/articulo/N.pdf` y tp.revistas.csic.es: curl falla o corta; WebFetch guarda el PDF y pdftotext lo lee. La búsqueda de Dialnet no va.
- EDH API: `edh.ub.uni-heidelberg.de/data/api/inschrift/suche?provinz=HIC&limit=5000` (y `fo_modern=`); la búsqueda por texto se ignora.
- WFS del Nomenclátor del IGN `https://www.ign.es/wfs-inspire/ngbe` (GetFeature, `typeNames=GN:NamedPlace`, bbox lat,lon + `urn:ogc:def:crs:EPSG::4258`; parsear `<gn:text>` y `<gml:pos>`). Sustituye a nominatim.
- repositorium.uminho.pt (permitido desde el 19-12; `bitstreams/<id>/download` con curl, PDF legible con pdftotext). Tereso et al. 2016 leído así.
- en.wikipedia (`?action=raw`), archive.org `stream/joanco-2/<archivo>_djvu.txt` para el DCECH (lento; el C–F llega cortado).

Bloqueados (no insistir; lo necesario va a `tareas-pc.md` §4): dle.rae.es, docta.ucm.es, zaguan.unizar.es, uvadoc, ler/ojs.letras.up.pt, pnas.org, fao.org, mapa.gob.es, aemet.es, pmc.ncbi, link.springer.com, mdpi.com, doi.org, doaj.org, api.openalex.org, core.ac.uk (403), pleiades, livius.org, cts/fgh.perseids, museo.depo.gal, musarqourense, gl. y pt.wikipedia, commons.wikimedia, wikidata, nominatim, revistas.uvigo/udc/uned/uma/unav, um.es, ugr.es, rua.ua.es, us.es (Spal), usc.gal y minerva.usc.gal, unirioja, estudiosgallegos y graellsia (CSIC), butserancientfarm, Persée (pide verificación), y webs de concellos y deputaciones. La API de es.wikipedia limita peticiones.

## Fuentes comprobadas clave (cotejadas por mí)
- Estrabón III 3, 7 (griego): mujeres «ἐν ἐνδύμασι καὶ ἀνθίναις ἐσθήσεσι»; el «long mantles… always» es de Jones. Orden por edad y rango, no cantidades; no sirve para redistribución. III 2, 6: conejos en casi toda Iberia. III 3, 5: céltico junto al Nerio.
- Mela III §7, §9: «Totam Celtici colunt… Artabri… Celticae gentis». Varrón I 57, 3: graneros elevados en la Citerior (s. I a. C.).
- Floro II 33, 50: Loeb = 18 millas; Latin Library y Orosio = 15. «in plano» = astures; «deduxit montibus» = cántabros. Dión XXXVII 53, 4: Brigantium sin rehenes ni tributo.
- Tácito *Germ.* 12: pena en ganado «pro modo», no restitución; 21: el regalo NO obliga al huésped; 22: reconciliación y bodas en el banquete. César BG VI 23 y BC I 44. XII Tablas: ladrón de noche.
- Téseras EDH: HD002353 (1 d. C.), HD017779 (28 d. C.), HD009241 (Castromao 132 d. C., prefecto C., no Cn.).
- Vázquez Varela 1995 (TP 52(2)): aureanas 2–3 g/día con mercurio. Parcero et al. 2009: 97 (arracada de Castrolandín 0,6 g). De la Peña Santos 1992 (Complutum 2/3): hoz de Torroso p. 381, manteado p. 379, motivos p. 384.
- Peña del Castro (TP 79(1) 2022, León, no Galicia): hoz de hierro fase II (pp. 89, 91); fase III (ss. II–I a. C.): 2 rejas de hierro, legona, horca, «azuelas» = abrazaderas de azada (pie de fig. 4); molinos circulares solo desde II–III, conviven con los de vaivén (tab. 3, p. 91); centeno mezclado en el almacén (p. 95). Sin hacha ni reja de hierro comprobadas en castro gallego.
- Prosperar (28-12, `prosperar-en-el-castro.md`): Laias (Zephyrus 86) pp. 125–126 grano en espiga + mijo + paja; p. 131 trigo desnudo = menos trabajo; p. 133 Currás 400/600 kg/ha; mijo en Laias = mijo en castro gallego leído. Salido y Villa 2014 (Zephyrus 73) p. 222 n. 6: rotatorio ×10 (Dembinska) o ×2 (Gast); no vale para bellota (p. 221). Peña Santos 1992: 381 hoz de hierro de Torroso (finales VII a. C.). Hórreo: palabra en el 800 (Taranco), imagen en Cantigas s. XIII (Wikipedia «Hórreo» → Oliver). Columela II 15, 1: 18/24 cargas por yugada; II 14, 8: 10 cargas/30 días animal grande. Bloqueados: penn.museum, core.tdar.org, rap.udl.cat.
- Alto do Castro: parapeto de W a S pasando por N y E (arco abierto al SO), Cobas y Parcero 2006: 12 y croquis p. 100. Está MÁS ALTO (272 m) que Castrolandín (~245 m): nunca «bajar» al castro viejo.
- Castrovite: ~21 km ENE (Orazo), fuera de la comarca. «Castro de Beltaine» de es.wikipedia = etimología fantasiosa.
- Butser = casa de Dunch Hill (2021); 1144 h solo por buscador. Bougon 1979 solo en divulgación.
- Tereso et al. 2016: «escanda» del informe del PC = *T. dicoccum* (escanda menor en la biblia). «two crops a year» no implica el mismo campo. Nada sobre castros del Hierro.
- Okmok: McConnell et al. 2020, no Sigl 2015. P31 (enfermos en el camino) = tópico babilonio (Estrabón XVI 1, 20).

- Plutarco *Solón* 23, 3 (Perrin, LacusCurtius `Plutarch/Lives/Solon*.html`): oveja = 1 dracma = una medida de grano; buey 5 (Demetrio). Gelio XI 1, 2 (Latin Library `gellius/gellius11.shtml`): lex Aternia, oveja 10 ases, buey 100. Corbett 1988 (WD 16(9)) y opendocs.ids.ac.uk, bloqueados.
- Grano en boca de la gente (E3, 19-12): medio cesto 5 kg, cesto 10, carga 30 (guía §4.2). E2 grado 1 ya incluye a la pareja de quien encabeza (P1066).

## Errores recurrentes que vigilar (en todos los departamentos)
Historia y certeza:
- Crastoeiro es Hierro, no Bronce. Estatuas de guerreros: fecha [DEBATIDO], no «fase final». [CONSENSO] puesto a un solo hallazgo o a lo que solo tiene el fuego como base.
- Isocronas de Fábrega = entorno de trabajo, no «lo que se conoce». «No hay destrucciones» = falta de prueba. *Deditio* no es trato.
- Nada de ordalías, druidas, téseras prerromanas, ferias, plata recortada en el 300 a. C., *duplum* romano como compensación, *termini*, vezeira [SIN VERIFICAR], legítima o mejora fuera del diseño.
- Megalitos: sin mouros, cráteres de saqueo ni mojones de parroquia en el 300 a. C.; cazoletas no fechan (miliario de Guizán); piedra de mámoa = coraza, no losas.
Materiales y renders:
- Sin carros, sierras ni clavos hacia el 300 a. C. (troncos con bisel de hacha); sin azadas de hierro ni hornos cerámicos (hoguera u hoyo); vasijas pardo-negras con manchas.
- Año 1: techo de brezo, sin paja ni lecho de paja; sin parapeto ni foso (son del cap. 4); la construcción oval de Castrolandín es del s. II a. C.
- Ganado de capa parda; follaje acorde a la estación; tocones fuera de plantas de casa; brezo y tojo, no césped.
- Figuras: pelo largo de mujer (no «undercut»), sin banda frontal y dos trenzas (tópico); sayo de noche puesto (duermen en él); brasas tapadas, no fuego vivo de noche.
- Molino de vaivén; tintes domésticos; «escardar el mijo» en mayo es imposible; estivadas = centeno (anacrónico).
Habla y frases:
- Sin «agra», «hórreo», «roga» y «croa» (si llegan al jugador, explicadas como términos de hoy), «toxo/xesta/uz/carqueixa» (→ tojo, retama, brezo), «tribu» (→ pueblo), «semanas» en el parte, refranes castellanos ni coloquialismos.
- Frases que no afirmen lo que el núcleo no sabe (causas, fauna, caudal, lugar de una herida, muertes del otro lado); sin fases de la luna como fecha, sin era ni ritos funerarios; chisme solo de ≥14 años y sin muertes, enfermedad grave ni paternidad; lo que el núcleo sabe y la gente no, con «dicen».
- Concordancia: `{sitio}` lleva artículo; listas mixtas en masculino; «lechona» = cría que mama; «hermana de padre/de madre»; «el rebaño se rehace», no «el castro».
- Fechas como «15 de octubre» valen en la voz del juego, no en boca de personajes.
- Instrumentos: San Miguel do Monte = s. XIII; Campañó = madera del punteiro, no gaita del s. XV; pandero/adufe probablemente de origen árabe; gaita + tambor, s. XVIII; pandeireta y birimbao llevan metal.

## Criterios propios decididos
- Edad mínima de unión 18 (`edad_minima_union`); `edad_adulta` 16 aceptada como provisional para el ganado (P747). La parte de un menor no es herencia.
- Chica de 14–15 en una incursión = licencia menor. Las sucesiones que piden la muerte de todos los fundadores en 20 años son raras (e15 ≈ 33).
- Nombres reconstruidos en uso: Medama, Camala (marcados). Ojo a homónimos y a nombres de ejemplo que no estén en `nombres.json`.
- Precedente: fuente «biblia_…» en `fuentes.json` para reconstrucciones sin fuente directa.
- Wikipedia «Milk» no cita fuente: no sirve. Cifras de *éraic/cumal* no citarlas sin Kelly.
- El mes de quemar el monte no tiene fuente.
- Señales de los antiguos (monumentos §14): de oídas, una señal por zona vale; al conocerse, una por grupo. Losas a la vista solo documentadas en Zo; el S14 de la maqueta resume el códice v2 (revisar si cambia).
- «croa» no va en texto del juego (término arqueológico; en `actividades.json` es todo el recinto). Las gracias genéricas de P952 hablan de un favor pasado: no valen en el mismo momento. Banco: claves nuevas fuera de §14 (el generador para con claves desconocidas).
- Dosis de simiente: Columela II 9–10 en The Latin Library (adoreum 9–10 modios/yugada, cebada 5–6, haba 6, mijo/panizo ~4 sextarios). Yugada ≈ 0,252 ha, modio ≈ 8,7 L; densidades kg/L sin fuente.
- La *roga*/*emparzar* (García Ramos 1909) es reciprocidad de jornadas, no de comida: vigilar que no se cite para préstamos de grano.
- Wikipedia: «Vicia faba» da 340 kcal/100 g (seca, cruda); «Barley» es cebada cocida y «Proso millet», harina. apeda.gov.in no resuelve desde la nube.
- Textos del parte: vigilar que un suceso de la noche D no se cuente como ya sabido en el parte del día D (robo sin aviso, 4b).
- 4b texto (§20.11): «semana» fuera también en `postura` y quejas («siete días»). Carácter de quien encabeza = «atrevido»/«prudente» (palabras de la asamblea). Estrabón III 4, 17 comprobado (mujeres paren y acuestan al marido: tópico). Brown 1970 AA 72(5): 1073–1078, referencia comprobada, contenido no leído (escholarship.org bloqueado).
- García Ramos 1909 (*Estilos consuetudinarios…*, no el de 1912, que es otro libro): OCR por WebFetch en archive.org/stream/…/…_djvu.txt (la descarga directa está bloqueada). Para casas solo «acarreo de materiales para la edificación ó reconstrucción de viviendas»; el emparzar es del campo. Roga en obra = extensión (construccion.md §14.14).
- Banco de frases: el generador salta las claves de `M2B` y las que empiezan por «10»; una clave nueva fuera de esa lista (p. ej. 2g) rompe por `SOURCE`: añadirla a `M2B` y avisar a Antía. Una condición por texto: marcas extra (como `no_a_tu_casa`) van como `primera_vez`.
- Frases que valen «en cama y 3 días más»: sin tiempo verbal que fije el estado («lo de {persona}…»).
- E2d (21-12): banco de la ayuda entre parientes en §20 de `conversacion-frases.md` (claves fuera de §14, huecos `{cosa}`, `{cantidad}`, `{estacion}`, `{cabeza}`). Parte de préstamos: «donde no hay quien pueda trabajar» (no «no queda»: el núcleo no sabe si murió alguien); «pasado/a» de la estación solo si ya volvió esa estación o > medio año.
- Calidad 0082 (21-12): revisión y frases en `calidad-0082.md` §13 y banco §21 (rama `claude/iria-calidad`). Quickening 18–21 semanas (en.wikipedia «Quickening», Levene 2000: 8). Escala de habilidad sin «oficio» ni «maestro». «Alto do Castro» nunca en boca de nadie (lo pone la voz del juego). Pendiente: P1291, pasar el banco entero por grupos de respuesta.

## Almacén común (0084 §7, 22-12)
- Laias (Zephyrus 86, 2020) por revistas.usal.es: el PDF se corta en la p. 125. Liceras-Garrido et al. 2024 (TP 81(1)) solo por WebFetch (guarda el PDF; pdftotext). Bloqueados también: revistas.uminho.pt, csarmento.uminho.pt, estudogeral.uc.pt, castrosdeasturias.es. LacusCurtius dio 503 (Estrabón 3E); curl a penelope falla por certificado caducado.
- Criterio: «almacén común» con base = sitio común y guardado con graneros de cada casa (Laias); grano en manos del jefe = licencia hacia el 300 a. C.

## Despensa v2, D1 (22-12, rama `claude/iria-despensa-v2`)
- Voz de la gente (Una vida): nada de «semana(s)»; se cuenta por lunas («no dura ni una luna»). La interfaz del organizador sí puede decir semanas y meses.
- Estados tras «comida …» en la barra: forma concordada (`food_state_phrase`: escasa, justa por ahora, de sobra); «sembrado/a/os/as» concuerda con mijo y panizo (masculinos).
- Hambre antes de la siega: [RECONSTRUCCIÓN] para el Hierro; analogía [CONSENSO] solo para la Galicia moderna (Saavedra 2018; Martín García 2001). Ya en `economia-dieta-y-calendario.md` §4 y `crisis-demograficas.md`.
- 0085 (22-12): robo con pelea solo si hay encuentro; investigación sin fuentes del NO (todo analogía). Marín Suárez y González Álvarez 2011 (*Férvedes* 7, Digital.CSIC, pp. 199–200): castros ≤ 200–250, sin estructuras sobre el poblado, robos de ganado (cita a González García 2009, no leído); es occidente cantábrico. *Germ.* 10, 14, 15, 18 cotejados; XII Tablas VIII «lance et licio», «endoque plorato». Dote = de la casa (Germ. 18), no del castro.
- LacusCurtius: certificado caducado con curl (no saltarlo) y 503 por WebFetch el 22-12. library.wales bloqueado. Wikipedia raw: limita peticiones; espaciar 2 s.
- Despensa v2: el «nivel del castro» = cabezas por boca del día de la fundación; en pantalla, dicho así. Forma de las tarjetas: «N casa(s) va(n) justa(s) por ahora».
- Revisando diseños: Roi pone vecinos por su nombre de hoy (Meira) en frases de ejemplo; en boca de alguien, siempre el `habla` de `vecinos.json` («los de abajo»), y en el parte «los de abajo (Meira)» la primera vez. Mujeres en la defensa de la propia casa: sí (guerra-creencias §6), con lo que hay a mano, sin lanza ni caetra. Germ. 15 «ultro ac viritim» es lo que se da a los principales, no fuera.
- Banco de frases: un «Paso N» de 10g que no esté en `THEFT_STEPS`, o una clave nueva en §14 fuera de `RHYTHM_KEYS`, rompe o falsea `charla_desde_frases.py`. Frases nuevas para el generador, bajo una cabecera `###` sin clave (se ignora) y que Antía las pase a su sitio.

## Arte de colocar (46a, 24-12)
- Replanteo con estaca y cordel = [RECONSTRUCCIÓN] sin prueba (el hogar central borraría la huella). Bloqueados también: scarf.scot, 3d-repository.hs-mainz.de; el PDF de Gallaecia (revistas.usc.gal) pasa de 10 MB para WebFetch.
- En renders e iconos: nada en forma de cruz latina o «+» (se lee cristiano); aspa oblicua. Fibras del cordel: corteza, junco, lana (ortiga sin comprobar en Galicia).

## Huecos de la demo (25-12)
- Lista viva en `demo-unreal.md` §12.7. Cerrados el 25-12: antorcha (`decoracion…` §2.9, tizón del hogar), duelo (`guerra-creencias…` §3.5, sin señal visible con base; hogar encendido), llegada (`alto-do-castro.md` §8; fundación = 20 de marzo, `kSpringStart`).
- Perseus responde con `text?doc=App.+Hisp.+12.75` (abreviatura); livius, perseids y estudiosgallegos.revistas.csic.es no resuelven; core.ac.uk da 403.
- «Candil» en arqueozoología es la punta de la cuerna, no una lámpara.
- Alto do Castro: los dos filos de hierro son «de hoz o cuchillo» (Cobas y Parcero 2006: 68–71); no decir «hoz» como consenso.
- Red: pmc.ncbi.nlm.nih.gov y produccioncientifica.usal.es no resuelven; WebFetch de PDFs de revistas a veces guarda el binario: pasarlo por `pdftotext` (hay). LacusCurtius sí responde (Diodoro V 28, 3 leído).

## Gente de fuera (25-12, rama `claude/iria-gente-de-fuera`)
- Tácito *Germ.* 21 cotejado en The Latin Library (curl funciona): «arcere tecto nefas»; «monstrator hospitii» (al acabarse la comida, el anfitrión lleva al huésped a la casa de al lado). Hospitalidad ≠ admisión: quien esperó la asamblea tuvo techo; «sin techo» solo para el huésped rechazado (P1507).
- Origen del *castellum* se conserva en las lápidas (Pereira Menaut 1982: 258): el «de fuera» se borra, el origen no. Huecos `{de_donde}`/`{a_donde}` derivados del `habla`.

## Interiores (25-12, rama `claude/iria-interiores`)
- Estrabón III 3, 7 cotejado en LacusCurtius (Loeb p. 73–75): «sleep on the ground»; «coarse cloaks, in which they sleep, on their beds of litter»; «stationary seats builded around the walls» (asientos fijos y construidos: banco de tierra, no tablas).
- Pendiente en la biblia: el hacha de hierro dentro de casa de noche (§2.5 la pone bajo el alero); `trabajo…` §10.4 dice «sin paja guardada» el año 1 pero `alto-do-castro.md` §8.3 sube paja para la cubierta: aclarar «sin paja en los lechos».
- Casa nueva del año 1 = sin hollín (indumentaria §5.1): vigilarlo en todo render de interior.
- 26-12: desde la nube abre revistas.usal.es (Zephyrus en PDF, con curl -L); siguen bloqueados musarqourense, viladonga, castrosdeasturias.es y gladius.revistas.csic.es. Puñal de antenas del NO: puño de bronce según extractos (tareas-pc §4.30).
- 26-12: música de la apertura (0089 a y b). Regla: para este tema solo voz sin palabras y caramillo; la licencia de 0032 no vale aquí. Bloqueados en la nube: zaguan.unizar.es, bizkaia.eus, pure.uhi.ac.uk (no reintentar). Dialnet descarga PDF vía WebFetch y se lee con pdftotext desde el archivo guardado.
- 26-12 (tarde): aplicadas las lecturas del PC (informes pc-fuentes-2026-12-26-a/b, tabla de aplicado al final de cada uno). En esta sesión tampoco resolvían fao.org ni attalus.org. Criterio usado: «leído» quita [SIN VERIFICAR]; «con ayuda/página abierta» vale marcado; resumen/extracto no. Puñal de antenas confirmado con puño de bronce pero raro antes del s. II a. C.; viento de lluvia SSO (Santiago LEST); `kcal_por_kg_*` de despensa.json son solo para enseñar, las de comida.json mueven la simulación.
- CF18 (26-12): Castrovite se mide sobre TODAS las uniones (Terra de Montes 20–30 km ≈ 1 %), no sobre las bodas con vecinos; Tácito Germ. 22 cotejado: paces y parentescos en la misma lista, no «boda que sella la paz».
- Reparto MetaHuman (27-12, demo-arte §2.13): estatura infantil = adulto biblia × fracción OMS a la «edad de crecimiento» retrasada (tabla DELAY de reparto_personas.py); OMS [SIN VERIFICAR] (who.int bloqueado). Padres ≥ 19 años mayores que sus hijos (regla de contenido). Veto de capturas con pelo/ropa del preajuste.

## Tarjetas (0098, 28-12)
- Frases de las 5 paradas en `docs/diseno/tarjetas-frases.md`; cuenta con `docs/diseno/tarjetas-frases/cuenta.py --escribir` (huecos con palabras normal/peor). Cada tarjeta cita «De dónde sale» del texto: así se revisa que no afirme más.
- Criterios fijados ahí: «semanas» → días en tarjetas; regalo «no obliga» y convite «para acercarlos» (Tácito Germ. 21–22); banquetes y yunta = [RECONSTRUCCIÓN], se proponen, no se explican. Marcas en pantalla: «Se sabe / Se discute / Reconstruido».
- Para compilar el texto en mi worktree: `cmake --preset release -B build/iria && cmake --build build/iria --target galsim_texto` (~7 min).
