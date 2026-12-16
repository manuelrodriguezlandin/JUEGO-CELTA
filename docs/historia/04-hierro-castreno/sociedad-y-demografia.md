# Edad del Hierro del Noroeste · Sociedad y demografía

> **Ámbito:** cultura castreña del Noroeste ibérico, c. s. IX a. C. – s. I d. C. Fases internas usadas en este documento: **Hierro I** (c. s. IX–V a. C.), **Hierro II** (c. s. IV–II a. C.) y **fase final o galaico-romana** (finales del s. II a. C. – s. I d. C.). Son fronteras convencionales y varían según el autor y la zona.
>
> **Nota de verificación (8-12-2026):** en esta sesión la red del entorno bloqueaba la lectura directa de páginas web; las fuentes se comprobaron con el buscador (registros bibliográficos, resúmenes y extractos). Por eso casi no se citan páginas. Lo que no pudo cotejarse lleva **[SIN VERIFICAR]** y, según el método de la biblia (`../README.md`), no debe pasar al juego hasta comprobarse.

## Resumen

- La unidad básica de residencia es el **castro**, un poblado fortificado de tamaño casi siempre pequeño; dentro de él, la célula social visible es la **unidad doméstica** (una casa o un grupo de construcciones), y en la fase final del sur aparecen **recintos familiares** y "barrios" en los grandes poblados (*oppida*).
- El grado de desigualdad es uno de los grandes debates: unos autores ven sociedades **segmentarias e igualitarias** que frenan activamente la concentración de poder (Currás y Sastre); otros, un camino hacia la **jerarquía**, sobre todo en el sur desde el s. IV a. C. y con más fuerza en los ss. II–I a. C. (González-Ruibal).
- Las inscripciones de época romana nombran comunidades locales con el signo **Ↄ**, que hoy la mayoría lee como *castellum*, y unidades mayores (*populi*, *civitates*) que Roma organizó en *conventus*.
- Las fuentes clásicas atribuyen a las mujeres el trabajo agrícola y hablan de una "**ginecocracia**" entre los cántabros; son miradas romanas de la "barbarie" y no se pueden trasladar sin más a los castros gallegos.
- **Demografía:** casi no hay esqueletos de la Edad del Hierro (suelos ácidos y ritos funerarios que no dejan huella), así que los parámetros vitales se reconstruyen por analogía con la demografía antigua: esperanza de vida al nacer de unos 25 años, alrededor de un 30 % de muertes en el primer año y unos 6 hijos por mujer, con crisis periódicas (hambre, epidemias, violencia) que frenan el crecimiento a largo plazo.
- Un castro pequeño o medio albergaría de unas decenas a unos pocos centenares de personas; los *oppida* meridionales de 10–25 ha, de mil a varios miles según estimaciones que aún no tienen base académica firme.

## Parámetros para la simulación

| Parámetro | Valor propuesto | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Personas por unidad doméstica | 5 | 4–7 | [RECONSTRUCCIÓN] | Cálculo con la mortalidad y fecundidad de esta tabla (pareja + 2–3 hijos vivos + 0–1 pariente). Sin dato local. |
| Construcciones por unidad doméstica (fase final, sur) | 3 | 1–5 | [RECONSTRUCCIÓN] sobre base [CONSENSO] | Recintos con vivienda, almacén y anexos en los *oppida* del sur (Ayán, Pope y Alberro; Ayán-Vila 2012). Número exacto sin verificar; mismo valor que en `arquitectura-y-yacimientos.md`. |
| Población de un castro pequeño (< 1 ha) | 60 | 30–120 | [RECONSTRUCCIÓN] | Castrolandín, unas 100 personas según prensa basada en sus excavadores (fuente divulgativa); su ficha propone unas 40 (25–60) hacia el 300 a. C. y 50–100 en el apogeo, con sus debilidades (`../castros/castrolandin.md`, §6). |
| Población de un castro medio (1–3 ha) | 150 | 100–400 | [RECONSTRUCCIÓN] | Borneiro, 300–400 personas según fuente divulgativa [SIN VERIFICAR, como su superficie]; "de unas cincuenta a varios cientos" según síntesis divulgativas. |
| Población de un *oppidum* del sur (10–25 ha, ss. II a. C.–I d. C.) | 1500 | 1000–5000 | [DEBATIDO] / [SIN VERIFICAR] | Santa Trega: 3000–5000 según guía didáctica de la Xunta y prensa; sin estimación académica comprobada. |
| **Prototipo recomendado** | 120–150 personas, 25–30 unidades domésticas | — | [RECONSTRUCCIÓN] | Castro de Hierro II, costa o interior del centro-norte de Galicia. El castro elegido, Castrolandín, sería bastante menor hacia el 300 a. C.; ver `../castros/castrolandin.md`, §6 e *Implicaciones*, 2. |
| Esperanza de vida al nacer (e0) | 25 años | 20–30 | [RECONSTRUCCIÓN] | Demografía romana: modelo Coale-Demeny "Oeste", nivel 3 (Frier 2000); Egipto romano 22–25 (Bagnall y Frier 1994); rango convencional 20–30 (Scheidel 2001). |
| Esperanza de vida a los 15 años (e15) | 33 años más (muerte media hacia los 48) | 30–36 | [RECONSTRUCCIÓN] | Cálculo propio con la tabla de mortalidad simplificada de abajo, coherente con el nivel 3 del modelo Oeste. |
| Mortalidad en el primer año | 300 ‰ | 250–330 ‰ | [RECONSTRUCCIÓN] | Se estima que sobrevivía al primer año entre dos tercios y tres cuartos de los nacidos (síntesis sobre Frier y Scheidel). |
| Muertos antes de los 5 años | 45 % | 40–50 % | [RECONSTRUCCIÓN] | Cálculo propio coherente con e0 ≈ 25. |
| Edad al primer matrimonio, mujeres | 18 (en el juego, 19: entre 18 y 20) | 15–21 | [RECONSTRUCCIÓN] | Analogía romana: "modelo mediterráneo" de unos 18 años (Shaw 1987; Saller 1987). Sin dato local. Antes 17; ajustado por coherencia (ver *Comprobación de coherencia*). **Licencia creativa** (ADR 0011): por la regla de contenido del proyecto, en el juego nadie forma pareja ni tiene hijos antes de los 18 años, así que la edad se sortea entre 18 y 20; históricamente muchas mujeres se emparejarían antes. Con 19 años de media salen 6,1 hijos y +0,26 % anual (tabla de sensibilidad), en la dirección que pide la calibración con crisis. El códice lo explicará. |
| Edad al primer matrimonio, hombres | 22 | 18–28 | [RECONSTRUCCIÓN] | Modelo romano, unos 28 años (Saller 1987), probablemente más alto que en una sociedad campesina sin servicio militar; dejar como parámetro. |
| Edad media al primer hijo | 19,5 | 17–23 | [RECONSTRUCCIÓN] | Se deriva de lo anterior. |
| Intervalo entre nacimientos (si el hijo anterior sobrevive) | 42 meses | 32–48 | [RECONSTRUCCIÓN] | Fecundidad natural con lactancia prolongada de 2–3 años (Bongaarts y Potter; base de unos 18,5 meses + infertilidad posparto, UNU). Antes 30; con 30 meses salían unos 9 hijos por mujer (ver *Comprobación de coherencia*). |
| Intervalo si el hijo anterior muere lactante | 30 meses | 22–36 | [RECONSTRUCCIÓN] | Al cortarse la lactancia se acorta la infertilidad posparto (mismo principio). |
| Hijos nacidos vivos por mujer que vive hasta los 50 | 6,3 | 5,5–7 | [RECONSTRUCCIÓN] | Con e0 ≈ 25 el reemplazo exacto está en unos 5,3; el valor propuesto (6,3) deja un crecimiento de fondo de ≈ +0,4 % anual que compensan las crisis (ver *Comprobación de coherencia*). Antes 5,2. Rango observado en poblaciones de fecundidad natural: desde 4,3 (gainj de Nueva Guinea) hacia arriba. |
| Fin de la fecundidad | caída desde los 35, casi nula a los 45 | 40–49 | [RECONSTRUCCIÓN] | Biología humana general. |
| Muerte materna por parto | 1 % | 0,5–1,5 % | [RECONSTRUCCIÓN] / [SIN VERIFICAR] | Analogía preindustrial europea; cifra no comprobada en esta sesión. |
| Razón de sexos al nacer | 105 niños por 100 niñas | — | [CONSENSO] | Biología humana. |
| Crecimiento a largo plazo | ≈ 0 % anual, con crisis y recuperaciones | −1 % a +0,5 % en décadas concretas | [RECONSTRUCCIÓN] | Población preindustrial; la multiplicación de castros en Hierro II sugiere fases de crecimiento. |
| Densidad regional (s. I d. C.) | del orden de 5–10 hab./km² | — | [RECONSTRUCCIÓN] | Censo de libres que da Plinio (NH 3.28) para los *conventus*; la superficie de cada *conventus* no se ha comprobado. |

### Tabla de mortalidad simplificada (propuesta para el motor)

Probabilidad anual de morir por edad, calibrada por nosotros para dar e0 ≈ 25 y e15 ≈ 33 **[RECONSTRUCCIÓN]**. Supervivientes de cada 100 nacidos entre paréntesis.

| Edad | Probabilidad anual de muerte | Supervivientes al final del tramo |
|---|---|---|
| 0 | 0,30 | 70 a 1 año |
| 1–4 | 0,06 | 55 a 5 años |
| 5–14 | 0,01 | 49 a 15 años |
| 15–49 | 0,018 (más el riesgo de parto en mujeres) | 26 a 50 años |
| 50–64 | 0,05 | 12 a 65 años |
| 65 + | 0,12–0,15 | muy pocos pasan de 80 |

Antes de usarla en el juego conviene recalcularla con las tablas originales de Coale-Demeny (nivel 3–5 del modelo Oeste) y añadir mortalidad de crisis (hambre, epidemias, guerra) aparte de la de fondo **[RECONSTRUCCIÓN]**. Ojo: las e0 de referencia (Frier, Scheidel) y las tablas modelo **ya incluyen** los años de crisis, así que la tabla de fondo, sin crisis, debe tener una e0 algo mayor que 25 (ver *Comprobación de coherencia*).

### Comprobación de coherencia (8-12-2026)

Cálculo reproducible con `python3 tools/demografia.py` (tabla de vida, fecundidad por simulación de 20 000 historias reproductivas con viudedad, esterilidad que aumenta con la edad y 1 % de muerte por parto, y tasa de crecimiento de Lotka).

- **La tabla de mortalidad es coherente** con lo que dice: e0 = 24,8 años, e15 = 33,1 años más, y 70 / 55 / 49 / 26 supervivientes de cada 100 a 1, 5, 15 y 50 años.
- **Los parámetros de fecundidad de la primera versión no lo eran.** Emparejamiento a los 17 e intervalos de 30 meses (20 si muere el lactante) no dan 5,2 hijos por mujer, sino **unos 9**: la población crecería un 1,75 % anual y se duplicaría cada 40 años, frente al crecimiento casi nulo que se propone. Cada cifra era defendible por separado; lo incompatible era su combinación.
- **Referencias de fecundidad natural:** los cazadores-recolectores !Kung tienen solo unos 4,7 hijos por mujer (Howell 1979, *Demography of the Dobe !Kung*; cifra comprobada en literatura secundaria) **[CONSENSO]**; con la agricultura la fecundidad sube, en unos 2 nacimientos por mujer según la estimación de Bocquet-Appel (2011, *Science* 333: 560–561) a partir del aumento de esqueletos infantiles en las necrópolis **[DEBATIDO]** (el método depende de cómo se fecha el inicio local del Neolítico). Una comunidad agrícola castreña encaja mejor con 6–7 hijos que con 5 **[RECONSTRUCCIÓN]**.
- **Porcentaje de mujeres estériles por edad** usado en el cálculo (3 % a los 20, 6 % a los 25, 10 % a los 30, 16 % a los 35, 31 % a los 40, 62 % a los 45): se atribuye a Menken, Trussell y Larsen (1986, *Science* 233: 1389–1394), que lo dan como cota superior a partir de poblaciones históricas; las cifras exactas están **[SIN VERIFICAR]**. Afinarlas cambia poco el resultado: lo que más pesa es el intervalo entre nacimientos.

**Sensibilidad** (sin crisis; hijos por mujer que llega a los 50 y crecimiento anual; si el lactante muere, el intervalo es 12 meses más corto; `python3 tools/demografia.py`, 20 000 mujeres simuladas):

| Emparejamiento \ intervalo | 30 meses | 36 meses | 42 meses | 48 meses |
|---|---|---|---|---|
| 17 años | 9,3 · +1,82 % | 7,7 · +1,16 % | 6,6 · +0,61 % | 5,7 · +0,17 % |
| 18 años | 9,0 · +1,61 % | 7,4 · +0,97 % | **6,3 · +0,44 %** | 5,5 · −0,01 % |
| 19 años | 8,6 · +1,39 % | 7,1 · +0,77 % | 6,1 · +0,26 % | 5,3 · −0,17 % |
| 21 años | 7,9 · +0,99 % | 6,5 · +0,40 % | 5,6 · −0,09 % | 4,9 · −0,50 % |

Informe legible con gráficas: `docs/informes/demografia.html` (se regenera con `python3 tools/demografia.py --html docs/informes/demografia.html`).

**Conjunto coherente adoptado** **[RECONSTRUCCIÓN]**: emparejamiento de la mujer hacia los 18 años (15–21), intervalos de 42 meses si el hijo sobrevive y 30 si muere lactante (lactancia de 2–3 años), lo que da **6,3 hijos por mujer** y un crecimiento de fondo de **+0,44 % anual** (se duplicaría en unos 160 años). Como en las poblaciones preindustriales, ese excedente lo absorben las **crisis** (malas cosechas, epidemias, violencia), de modo que a largo plazo el crecimiento medio queda cerca de cero. Consecuencia para el motor: la mortalidad de crisis no es un adorno, sino parte necesaria del equilibrio demográfico; su frecuencia y gravedad se documentarán aparte y su tratamiento en el juego se consultará con el director.

**Ojo al doble recuento** **[RECONSTRUCCIÓN]** (revisión del 9-12-2026): la e0 ≈ 25 de las analogías ya es una media **con** crisis. Si se suman crisis a una tabla de fondo de e0 = 25 y se mantienen 6,3 hijos, la mortalidad se cuenta dos veces: para absorber el +0,44 % anual, la e0 real bajaría a unos 22, en el límite inferior de la prueba (22–30). Con e0 ≈ 25 de media, el crecimiento nulo pide unos **5,5 hijos** por mujer (por ejemplo, emparejamiento a los 18 e intervalos de 48 meses: −0,01 % en la tabla de sensibilidad). Hay dos salidas para la calibración del motor (H1.4): (a) mantener 6,3 hijos y aceptar una e0 media de unos 22 años; (b) bajar algo la fecundidad de fondo hacia 5,5 hijos y calibrar la tabla de fondo en e0 ≈ 27–28, para que las crisis la dejen en ≈ 25. El estudio recomienda (b), que encaja mejor con las analogías; se plantea al director junto con la pregunta de las crisis.

## 1. Escalas de la organización social

### 1.1 La unidad doméstica

- **[CONSENSO]** La casa o el grupo de construcciones de una familia es la unidad social más visible en el registro: allí se cocina, se almacena y se trabaja (Ayán, Pope y Alberro; Ayán-Vila y Parcero-Oubiña 2009; Ayán-Vila 2012).
- **[DEBATIDO]** Qué es exactamente esa unidad:
  - Para Currás y Sastre (2020), las unidades domésticas son células autónomas de una sociedad **segmentaria**, que no tienen por qué definirse por parentesco, y el castro es la unidad de población básica.
  - González-Ruibal (2006) aplica el concepto de "**sociedad de casas**" de Lévi-Strauss: la "casa" sería una persona moral que posee bienes, nombre y prestigio y se transmite, lo que ayuda a entender la desigualdad entre linajes.
  - En la fase final del sur, las viviendas se agrupan en **recintos cercados con patio** (varias construcciones circulares de una misma familia extensa), que se suelen leer como unidades familiares ampliadas **[CONSENSO]** sobre su existencia; **[DEBATIDO]** sobre si eran linajes, familias extensas o grupos de producción.
- **[RECONSTRUCCIÓN]** Tamaño: una familia nuclear con hijos y algún pariente (4–7 personas). En los recintos del sur, una familia extensa de 8–15 personas repartida en varias construcciones.

### 1.2 El castro y el *castellum*

- **[CONSENSO]** Durante la Edad del Hierro el castro es prácticamente la única forma conocida de asentamiento en el Noroeste; sin embargo, investigaciones recientes recopilan indicios de asentamientos abiertos y lugares productivos, funerarios y ceremoniales fuera de las murallas (Parcero-Oubiña, Nión-Álvarez y González-Álvarez 2025).
- **[CONSENSO]** En la epigrafía de época romana (ss. I–II d. C.) muchas personas indican su origen con el signo **Ↄ** seguido de un nombre de lugar, a menudo terminado en *-bri* o *-briga* (por ejemplo, *Letiobri*, *Ercoriobri*).
- **[DEBATIDO]** La lectura del signo:
  - Schulten lo leyó como *centuria*; otras propuestas fueron *gens/gentilitas*, *census* o *conventus* (recopiladas por Brañas Abad).
  - Albertos (1975) y Pereira Menaut (1982) propusieron *castellum*, idea relacionada con el elemento céltico *-brig-* ("altura, fortaleza"), y es hoy la lectura mayoritaria. Equiparar cada *castellum* epigráfico con un castro arqueológico concreto sigue siendo una hipótesis.
- **[CONSENSO]** También se documentan ***castellani***, los habitantes de un *castellum*, por la epigrafía de época romana (inscripción de Astorga; ver `../pueblos-y-onomastica.md`). **[DEBATIDO]** El ejemplo concreto de los *castellani Aiiobrigiaecini* del pueblo de los gigurros, que estudia Pereira Menaut (2005), sale del llamado Edicto del Bierzo (15 a. C.), cuya autenticidad se discute.

### 1.3 *Populi*, *civitates* y *conventus*

- **[CONSENSO]** Plinio (NH 3.28) enumera para el s. I d. C. **16 *populi*** en el *conventus Lucensis* (Lugo) y **24 *civitates*** en el *Bracarensis* (Braga), con unos **166 000** y **285 000 "cabezas libres"**, y **240 000** en el *Asturum*. Las cifras se han comprobado solo en literatura secundaria; hay discrepancias menores (15/25 frente a 16/24) según el autor que las recoge.
- **[DEBATIDO]** Si esos *populi* existían como unidades políticas antes de Roma o si Roma los creó o reforzó al organizar el territorio. Sastre (2001, 2002) y el grupo del CSIC subrayan la reorganización romana; otros autores ven identidades supralocales previas.
- Los nombres de pueblos y la onomástica se tratan en `../pueblos-y-onomastica.md`.

## 2. ¿Igualitarismo o jerarquía?

- **[DEBATIDO]** Es el debate central de la arqueología castreña actual:
  - **Sociedades segmentarias e igualitarias:** Currás y Sastre (2020) proponen un **igualitarismo activo**: las comunidades se resisten a que alguien acumule poder, y cuando aparecen tensiones la solución es la **fisión** (un grupo se separa y funda otro castro). Recogen también la idea de **heterarquía** (poder repartido y cambiante, según Crumley).
  - **Camino hacia la desigualdad:** González-Ruibal (2006–2007) titula el capítulo sobre los ss. IV a. C.–I d. C. "los caminos de la desigualdad" y ve élites emergentes, sobre todo en el sur, con *oppida*, orfebrería de prestigio y estatuas de guerreros.
  - **Síntesis intermedias:** varios autores aceptan una larga fase de resistencia a la jerarquía que se rompe tras un periodo de inestabilidad (ss. V–IV a. C.) y que en la fase final varía mucho de una zona a otra.
- **[CONSENSO]** La epigrafía romana menciona ***principes*** de algunos pueblos del Noroeste, estudiados por Fernández Calo (2020); **[DEBATIDO]** si eran jefes prerromanos o una figura creada o realzada por Roma para negociar con las comunidades.
- **[RECONSTRUCCIÓN]** Para el juego: en un castro de Hierro II del centro-norte, autoridad repartida entre cabezas de familia y una asamblea, con prestigio individual (guerreros, ancianos, artesanos del metal) pero sin un jefe hereditario fuerte; en el sur de la fase final, linajes destacados y posibles "príncipes".

## 3. Mujeres, matrimonio y herencia

### 3.1 Lo que dicen las fuentes

- **[CONSENSO sobre el texto]** Estrabón (III 4, 17) cuenta que entre los pueblos del norte las mujeres **trabajan la tierra**, dan a luz durante las faenas y luego atienden al marido, que guarda cama (la llamada **covada**); y que en las guerras cántabras algunas mataron a sus hijos antes que verlos cautivos.
- **[CONSENSO sobre el texto]** Estrabón (III 4, 18) dice que entre los **cántabros** el marido da la dote a la mujer, las **hijas heredan** y son ellas quienes casan a sus hermanos, y lo llama "una especie de **ginecocracia**".
- **[CONSENSO sobre el texto]** Justino (44, 3, 7), que resume a Pompeyo Trogo, dice que en **Gallaecia** las mujeres se ocupan de la casa y del cultivo de los campos, mientras los hombres se dedican a las armas y a la rapiña.
- **[CONSENSO sobre el texto] / [DEBATIDO sobre su valor]** Silio Itálico (*Punica* III 344–353, aprox.; poema épico del s. I d. C. sobre la segunda guerra púnica), al describir el contingente de la "rica Callaecia" en el ejército de Aníbal, dice que sus jóvenes saben adivinar por las entrañas, el vuelo de las aves y las llamas, cantan en su lengua y bailan golpeando el suelo y haciendo resonar las *caetrae*; y que todo lo demás es trabajo de la mujer: sembrar y arar le parece poca cosa al varón, y lo que se hace sin guerra lo lleva la esposa del galaico. Es poesía épica, escrita siglos después y con los mismos tópicos que Estrabón y Justino: se lee con espíritu crítico (Loeb, trad. Duff; recogido en los materiales de *Gynaikes/Mulieres*, UB; texto latino cotejado el 15-12-2026 en The Latin Library: cantos *patriis… linguis* en el v. 346, pisadas y *caetrae* en los vv. 347–348, trabajo de la mujer en los vv. 350–353).

### 3.2 Lectura crítica

- **[CONSENSO]** Estrabón no visitó la península, usa fuentes anteriores y describe a los pueblos del norte con los tópicos de la barbarie: la inversión de los papeles de género es uno de ellos (Ruiz Gutiérrez 2018; materiales del proyecto *Gynaikes/Mulieres*, Universidad de Barcelona). El pasaje de la "ginecocracia" se refiere a los **cántabros**, no a los galaicos.
- **[DEBATIDO]** Qué hay de real:
  - Una postura ve en estos textos un reflejo de una participación femenina importante en la agricultura y de cierta transmisión de bienes por vía femenina (en la línea de una sociedad con matrilocalidad o derechos de herencia de las hijas).
  - Otra subraya que "ginecocracia" es una etiqueta griega cargada y que el texto dice más del observador que de los observados; la "dote del marido" podría ser un precio de la novia.
  - La revisión historiográfica distingue matriarcado (sin base), matrilinealidad y matrilocalidad (posibles, no demostradas).
- **[CONSENSO sobre el texto]** Estrabón (III 3, 7) dice que los montañeses "se casan como los griegos" (cotejado en Loeb). Qué quería decir exactamente (¿un matrimonio formal y monógamo, frente a otros "bárbaros"?) es **[DEBATIDO]**.

### 3.3 Edad de casamiento y herencia

- **[CONSENSO]** No hay datos directos sobre la edad de casamiento ni sobre las reglas de herencia en los castros.
- **[RECONSTRUCCIÓN]** Rango propuesto: mujeres 15–20 años, hombres 18–28, por analogía con el "modelo mediterráneo" romano (Shaw 1987; Saller 1987) y con poblaciones campesinas de fecundidad natural.
- **[RECONSTRUCCIÓN]** Herencia: la tierra de cultivo, los rebaños y la casa probablemente se transmitían dentro de la unidad doméstica; el uso del monte y los pastos sería comunal del castro. Para el juego conviene ofrecer como opción de época/zona la herencia por hijas descrita para los cántabros, marcada en el códice como **lectura de una fuente romana**.

## 4. Demografía

### 4.1 El problema de los huesos

- **[CONSENSO]** El registro funerario de la Edad del Hierro del Noroeste es casi invisible: la **acidez de los suelos** destruye los huesos y, además, las prácticas funerarias no dejaban necrópolis reconocibles (Nión-Álvarez 2023, que cita a Fernández Marcos et al. 1994 para la acidez).
- **[CONSENSO]** Por eso **no hay series de esqueletos** con las que calcular edades de muerte, estaturas o enfermedades de la población castreña. Los únicos datos óseos cercanos son de época romana o posterior (por ejemplo, la necrópolis de A Lanzada, estudiada por López-Costas y Müldner 2016 para la dieta).
- **[RECONSTRUCCIÓN]** Todos los parámetros vitales deben venir de analogías, marcadas en el juego como reconstrucción.

### 4.2 Analogías elegidas y por qué

- **[RECONSTRUCCIÓN]** La mejor analogía disponible es la **demografía del mundo romano**, porque es la población antigua mejor estudiada, comparte nivel técnico y sanitario (sin medicina eficaz, agua sin tratar, infecciones) y la fase final castreña ya es galaico-romana:
  - Esperanza de vida al nacer convencionalmente entre 20 y 30 años (Scheidel 2001).
  - Los censos del Egipto romano encajan con 22–25 años (Bagnall y Frier 1994).
  - Frier (2000) usa el modelo "Oeste", nivel 3, de Coale-Demeny para todo el Imperio.
  - Advertencia: Scheidel avisa de que las tablas modelo, hechas con poblaciones modernas, solo dan una imagen aproximada.
- **[RECONSTRUCCIÓN]** Una población campesina dispersa en castros pequeños quizá sufría **menos epidemias** que las ciudades romanas y más **riesgo de hambre** en años malos. Por eso se propone e0 = 25 como valor central, con un rango de 20 a 30 que el juego puede variar por zona, época y dificultad.

### 4.3 Fecundidad y equilibrio de la población

- **[RECONSTRUCCIÓN]** Con la tabla de mortalidad propuesta, solo un 39 % de las niñas llega a la edad media de tener hijos (unos 28 años). Para que la población no disminuya, cada mujer que vive todo su periodo fértil debe tener unos **5,3 hijos nacidos vivos** (reemplazo exacto, sin contar crisis). Con e0 = 30 bastarían unos 4,4.
- **[RECONSTRUCCIÓN]** Los intervalos entre nacimientos de 24–48 meses son propios de la fecundidad natural con lactancia larga (el valor adoptado es 42 meses, ver *Parámetros*), que alarga la infertilidad posparto (Bongaarts y Potter: la duración de la lactancia explica gran parte de esa infertilidad; texto de la UNU: unos 18,5 meses de intervalo base más la duración del periodo posparto). Existen poblaciones de fecundidad natural con valores bajos, como los gainj de Nueva Guinea (4,3 hijos por mujer).
- **[RECONSTRUCCIÓN]** **Aviso para el diseño** (resuelto en *Comprobación de coherencia*, arriba): si la simulación usa intervalos de 30 meses, emparejamiento a los 17 años y fecundidad hasta los 45, salen unos 9 hijos por mujer y la población crece demasiado. Para cuadrar con la demografía documentada hay que modelar también la **viudedad**, la **esterilidad creciente con la edad**, los **abortos espontáneos** (de un 10 % a un 20 % de los embarazos, cifra [SIN VERIFICAR]) y la muerte materna.

### 4.4 Enfermedad y paleopatología

- **[CONSENSO]** No hay estudios paleopatológicos de población castreña por falta de restos.
- **[RECONSTRUCCIÓN]** Enfermedades y lesiones esperables, por analogía con poblaciones agrícolas de la Edad del Hierro europea y de la Hispania romana:
  - infecciones gastrointestinales (diarreas infantiles, sobre todo al destete) y parásitos intestinales;
  - infecciones respiratorias, agravadas por el humo de hogares sin chimenea;
  - zoonosis por convivir con el ganado (por ejemplo, brucelosis o tuberculosis bovina; su presencia concreta en la Galicia prerromana está [SIN VERIFICAR]);
  - anemia y retrasos de crecimiento en años de hambre;
  - caries y desgaste dental (dieta de cereal y molienda en piedra);
  - artrosis y lesiones de espalda por trabajo agrícola y de cantería;
  - fracturas y heridas por accidentes y violencia;
  - complicaciones del parto.
- **[CONSENSO sobre el texto] / [DEBATIDO sobre su valor]** Estrabón (III 3, 7) cuenta que los montañeses exponían a los enfermos en los caminos para que quienes habían sufrido lo mismo les aconsejaran remedios, como los egipcios. Es probablemente un **tópico** literario (Heródoto atribuye una costumbre parecida a los babilonios), aunque indica medicina popular compartida.
- **[DEBATIDO]** Las "saunas" castreñas pudieron tener una función higiénica además de ritual (ver `arquitectura-y-yacimientos.md`).

#### Causa de la muerte infantil en el texto del juego (P104, 16-12-2026)

No hay restos ni proporciones del Noroeste (arriba). La tabla de Roi vale como **lo que diría la gente**, no como diagnóstico, con estas certezas:

| Edad o momento | Frase | Certeza | Base |
|---|---|---|---|
| Menos de 28 días | «a los N días de nacer» (sin causa) | [CONSENSO] que esta es la etapa de más riesgo; sin causa porque nadie la sabría | Demografía histórica general |
| Destete (edad sin fecha en el Noroeste) | «de unas diarreas» o «de unas fiebres» | [RECONSTRUCCIÓN] | §4.4 (analogía con poblaciones agrícolas preindustriales) |
| Verano | «de unas diarreas» o «de unas fiebres» | [RECONSTRUCCIÓN] | El pico de diarreas infantiles en verano es conocido en la Europa preindustrial; no tengo a mano una cita con página **[SIN VERIFICAR]** |
| Invierno | «de un mal de pecho» o «de unas fiebres» | [RECONSTRUCCIÓN] | §4.4 (humo del hogar, frío) |
| Resto | «de unas fiebres» | [RECONSTRUCCIÓN] | Expresión vaga a propósito |
| Nada encaja | «sin que se supiera de qué» | — | — |

- **Ajuste:** «de unas fiebres» siempre entra entre las posibles, para que la estación sugiera sin dictar. Los pesos iguales son **equilibrio**, no dato.
- El códice debe decir que son causas tal como las contarían, no medidas.

### 4.5 Tamaño de los asentamientos y población

- **[CONSENSO]** La gran mayoría de los castros son pequeños; los poblados de 10–25 ha (Santa Trega, San Cibrao de Las, Briteiros, Sanfins) son una excepción del sur y de la fase final (ver `arquitectura-y-yacimientos.md`).
- **[DEBATIDO]** El número total de castros en Galicia varía enormemente según el inventario y el criterio: se citan desde unos 1300 (Barros Sivelo, s. XIX) hasta 5000 (Vaamonde) e incluso 7000–8000 en divulgación reciente. No todos fueron contemporáneos. No se ha comprobado una cifra académica actual **[SIN VERIFICAR]**.
- **[RECONSTRUCCIÓN]** Estimación por unidades domésticas: en un castro de Hierro II, cada unidad ocupa unos 100–300 m² dentro del recinto, incluyendo espacios libres. Un recinto habitable de 0,5–1 ha (5000–10 000 m²) daría entre 17 y 100 unidades con esa superficie; contando calles, murallas internas y zonas sin construir, que en muchos castros ocupan más de la mitad, una cifra razonable es de **10–25 unidades** (50–125 personas), es decir, unos **400–500 m² de recinto por unidad**. En los *oppida*, la densidad es mayor en los barrios, pero hay grandes espacios sin construir, y no todas las casas estaban en uso a la vez.
- **[DEBATIDO]** Las cifras de 3000–5000 habitantes para Santa Trega circulan en guías didácticas y prensa, pero no se ha encontrado un cálculo académico que las respalde.

### 4.6 Diferencias por fase y zona

- **Hierro I (ss. IX–V a. C.)** **[RECONSTRUCCIÓN]**: poblados más pequeños y menos numerosos, con construcciones en parte de materiales perecederos. Población por castro probablemente de pocas decenas.
- **Hierro II (ss. IV–II a. C.)** **[CONSENSO]** sobre la multiplicación de castros y la construcción en piedra; **[RECONSTRUCCIÓN]** sobre su lectura como crecimiento demográfico.
- **Fase final (ss. II a. C.–I d. C.)** **[CONSENSO]**: en el sur (entre el Miño y el Duero, y Ourense) surgen grandes poblados, y en el norte siguen dominando los castros pequeños. **[DEBATIDO]**: si la concentración de población en *oppida* se debe a la presión romana tras la campaña de Bruto (c. 138–136 a. C., tradicionalmente 137) o a dinámicas internas.

## 5. Esclavitud y dependencia

- **[CONSENSO]** La conquista romana convirtió en esclavos a parte de los vencidos, y las fuentes clásicas mencionan cautivos en las guerras del norte. Ver `../05-conquista-romana.md`.
- **[CONSENSO]** No hay pruebas arqueológicas claras de esclavitud ni de dependientes no libres dentro de las comunidades castreñas antes de Roma (la ausencia de pruebas no demuestra que no existieran). **[CONSENSO sobre el texto]** Estrabón (III 3, 7) sí menciona **prisioneros de guerra** sacrificados; ver también el comercio, en el que "quizá" se intercambiaban personas (`guerra-creencias-y-comercio.md`, §5).
- **[RECONSTRUCCIÓN]** El juego puede incluir cautivos de guerra integrados como dependientes o rescatados por intercambio, siempre como hipótesis señalada en el códice y sin recrearse en ello.

## Implicaciones para el juego

1. **Simular:** unidades domésticas de 4–7 personas como base económica (almacén, campos, ganado propios); el castro como comunidad política con asamblea de cabezas de familia; el monte y los pastos como bien comunal.
2. **Prototipo:** un castro de Hierro II de 120–150 personas (25–30 unidades). Debe ser estable durante décadas, con mortalidad infantil alta (alrededor del 30 % en el primer año) y una pirámide de población joven (con la tabla propuesta y población estable, alrededor de un 34 % de menores de 15 años **[RECONSTRUCCIÓN]**, cálculo propio).
3. **Calibrar la fecundidad con la mortalidad:** ver el aviso del apartado 4.3. Conviene una prueba automática que compruebe que, tras 100 años simulados, la población se queda en ±30 % y la e0 entre 22 y 30, contando las crisis una sola vez (ver *Ojo al doble recuento*).
4. **Fisión del castro:** que un grupo de familias pueda irse a fundar otro castro cuando crecen los conflictos o la población. Es una mecánica con base en la propuesta de Currás y Sastre y aporta juego emergente.
5. **Desigualdad como variable por zona y fase:** igualitaria o heterárquica por defecto en el norte; posibilidad de linajes y "príncipes" en el sur de la fase final.
6. **Papeles de género:** mostrar a las mujeres con gran peso en la agricultura y la casa es coherente con las fuentes. La "ginecocracia" y la herencia por hijas deberían ser una **opción marcada** como lectura de Estrabón para los cántabros, no la norma galaica.
7. **Muerte infantil:** existe como hecho demográfico y se trata con respeto (duelo familiar, sin imágenes gráficas), según `CLAUDE.md`.
8. **No mostrar** necrópolis castreñas como algo conocido: el destino de los muertos es desconocido (ver `guerra-creencias-y-comercio.md`).

## Lagunas y preguntas abiertas

- Sin restos óseos no sabemos la estatura, la dieta individual ni las causas de muerte de los castreños. Habrá que seguir la bibliografía sobre hallazgos recientes de restos humanos que recoge Nión-Álvarez (2023).
- No hay una estimación académica fiable del número de habitantes de los *oppida* ni del número total de castros contemporáneos en cada fase.
- No se sabe si la herencia y la residencia eran patrilineales, matrilineales o mixtas, ni si variaban por zona.
- La tabla de mortalidad debe recalcularse con las tablas originales de Coale-Demeny (no consultadas directamente en esta sesión).
- Pendiente cotejar con texto completo: Estrabón III 3, 7 (matrimonio "como los griegos"), el Edicto del Bierzo y las cifras exactas de Plinio NH 3.28.
- **Pregunta para el director (cuando toque el diseño de la sociedad):** ¿la sociedad del prototipo debe ser igualitaria por defecto o el jugador elige entre modelos con su base historiográfica?

## Fuentes

**Autores clásicos** (pasajes comprobados a través de ediciones y comentarios secundarios):
- Estrabón, *Geografía* III 3, 7; III 4, 16–18. Traducción castellana de M. J. Meana y F. Piñero (Gredos), citada en los materiales del proyecto *Gynaikes/Mulieres* (Universitat de Barcelona): https://gynaikesmulieres.ub.edu/wp-content/uploads/2023/10/Estrabon_Barbariea.pdf y https://gynaikesmulieres.ub.edu/wp-content/uploads/2023/10/Estrabon_familia-y-matrimoniob.pdf
- Justino, *Epítome de las Historias Filípicas de Pompeyo Trogo* 44, 3, 7. Trad. J. Castro Sánchez (Gredos, 1995), citada en https://gynaikesmulieres.ub.edu/wp-content/uploads/2023/10/Justino_Mujer-fuera-del-hogar.pdf
- Plinio el Viejo, *Historia Natural* 3.28. Cifras recogidas en literatura secundaria, p. ej. el artículo de *Zephyrus* en https://revistas.usal.es/uno/index.php/0514-7336/article/download/1809/1866/4192

**Bibliografía moderna:**
- Albertos, M. L. (1975). Propuesta de lectura del signo Ↄ como *castellum* (citada por Pereira Menaut 1982). [Referencia completa SIN VERIFICAR].
- Ayán Vila, X. M. (2012). Tesis doctoral sobre casa, familia y comunidad en la Edad del Hierro del Noroeste. [Título exacto SIN VERIFICAR].
- Ayán Vila, X. M.; Pope, R.; Alberro, M. "Una Edad del Hierro redonda: la cabaña circular…". *Kalathos* 24–25. https://3d-repository.hs-mainz.de/sites/default/files/2023-09/Una_Edad_del_Hierro_redonda_La_cabana_ci.pdf [año SIN VERIFICAR].
- Ayán-Vila, X. M.; Parcero-Oubiña, C. (2009). Trabajo sobre almacenamiento, unidades domésticas y comunidades en el Noroeste prerromano. [Título exacto SIN VERIFICAR].
- Bagnall, R. S.; Frier, B. W. (1994). *The Demography of Roman Egypt*. Cambridge University Press.
- Bongaarts, J.; Potter, R. G. Relación entre lactancia y amenorrea posparto en 48 poblaciones, citada y discutida en: https://pmc.ncbi.nlm.nih.gov/articles/PMC8307660
- Currás, B. X.; Sastre, I. (2020). "Egalitarianism and resistance: A theoretical proposal for Iron Age Northwestern Iberian archaeology". *Anthropological Theory* 20(3): 300–329 (en línea en 2019). https://digital.csic.es/handle/10261/183345
- Currás, B. X.; Sastre, I. (eds.) (2020). *Alternative Iron Ages: Social Theory from Archaeological Analysis*. Routledge.
- Fernández Calo, M. (2020). *Callaici Principes: os soberanos da Galiza castrexa*. Deputación da Coruña. https://dacoruna.gal/files/3216/8682/0307/Gallaici-Principes_WEB.pdf
- Frier, B. W. (2000). "Demography". En *The Cambridge Ancient History*, 2.ª ed., vol. XI. Cambridge University Press.
- González-Ruibal, A. (2006). "House societies vs. kinship-based societies: An archaeological case from Iron Age Europe". *Journal of Anthropological Archaeology* 25: 144–173. https://arheo.ffzg.unizg.hr/ska/tekstovi/house_vs_kinship.pdf
- González-Ruibal, A. (2006–2007). *Galaicos. Poder y comunidad en el Noroeste de la Península Ibérica (1200 a.C.–50 d.C.)*. *Brigantium* 18–19. Museo Arqueolóxico e Histórico da Coruña. Registro: https://zenon.dainst.org/Record/000728179
- Hopkins, K. (1965). Estudio sobre la edad de matrimonio de las muchachas romanas en *Population Studies*. [Título exacto SIN VERIFICAR].
- López-Costas, O.; Müldner, G. (2016). "Fringes of the empire: diet and cultural change at the Roman to post-Roman transition in NW Iberia". *American Journal of Physical Anthropology*. https://centaur.reading.ac.uk/66226/
- Nión-Álvarez, S. (2023). "An approach to the Galician Iron Age (s. IX–I BC): funerary and burial activities". *Complutum* 34(1): 107–132. https://revistas.ucm.es/index.php/CMPL/en/article/view/88945
- Parcero-Oubiña, C. (2000). "Tres para dos. Las formas de poblamiento en la Edad del Hierro del noroeste ibérico". *Trabajos de Prehistoria* 57(1): 75–95.
- Parcero-Oubiña, C.; Nión-Álvarez, S.; González-Álvarez, D. (2025). "Más allá de las murallas: recopilación de evidencias fuera de los castros de la Edad del Hierro en el Noroeste ibérico". *Spal*. https://revistascientificas.us.es/index.php/spal/article/download/27273/24273/140841
- Pereira Menaut, G. (1982). "Los castella y las comunidades de Gallaecia". *Zephyrus* 34–35.
- Pereira Menaut, G. (2005). Artículo sobre los *castellani* en *Veleia*. [Título exacto SIN VERIFICAR].
- Ruiz Gutiérrez, A. (2018). Estudio sobre las mujeres en la *Geografía* de Estrabón. Universidad de Cantabria. https://www.migra.unican.es/wp-content/uploads/2019/12/2018_Mujeres-Estrabón.pdf
- Saller, R. P. (1987). "Men's age at marriage and its consequences in the Roman family". *Classical Philology* 82.
- Sastre, I. (2001). *Las formaciones sociales rurales de la Asturia romana*. Sastre, I. (2002). *Onomástica y relaciones políticas en la epigrafía del conventus Asturum*.
- Scheidel, W. (2001). "Roman age structure: evidence and models". *Journal of Roman Studies* 91. https://www.cambridge.org/core/journals/journal-of-roman-studies/article/roman-age-structure-evidence-and-models/52EFE9D5B7405EC76C7FE1ECB33BB236
- Shaw, B. D. (1987). "The age of Roman girls at marriage: some reconsiderations". *Journal of Roman Studies* 77: 30–46.
- Universidad de las Naciones Unidas (UNU). Texto sobre lactancia e intervalos entre nacimientos: https://archive.unu.edu/unupress/food/8F174e/8F174E0d.htm
- Wood, J. W. et al. Fecundidad natural baja entre los gainj (Nueva Guinea), *Journal of Biosocial Science*: https://www.cambridge.org/core/journals/journal-of-biosocial-science/article/demographic-and-endocrinological-aspects-of-low-natural-fertility-in-highland-new-guinea/C5DABAA2B988C273FAF590CCD7D0053C [autoría y año SIN VERIFICAR].

**Fuentes divulgativas** (solo como indicio; no sirven como prueba):
- Guía didáctica de la Xunta sobre Santa Trega (3000–5000 habitantes): https://recursos.edu.xunta.gal/sites/default/files/guia-creagal/1639064848/LCL_2ESO_REA_04_LCL_2ESO_REA04_Citania_Trega.odt
- *El Correo Gallego* (2024), sobre Castrolandín (unas 100 personas): https://www.elcorreogallego.es/galicia/2024/10/12/yacimiento-historico-pudieron-convivir-castrenos-romanos-109219908.html
- Recreación Historia, sobre Borneiro (300–400 personas): https://recreacionhistoria.com/el-castro-a-cida-de-borneiro/
