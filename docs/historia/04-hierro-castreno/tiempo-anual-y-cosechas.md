# Edad del Hierro del Noroeste · El tiempo de cada año y las cosechas

> **Ámbito:** cómo varía el tiempo de un año a otro en la Galicia atlántica interior y cómo responde cada cultivo del Hierro II, para generar en la simulación años buenos y malos que den, por sí solos, la frecuencia de crisis de la biblia. Foco: **Castrolandín** (Cuntis, valle del Umia, unos 245 m) hacia el **300 a. C.** Responde a la ronda 5, pregunta 2, de `../../decisiones/pendientes.md` (de dónde salen las malas cosechas). Remite a otros documentos en vez de repetirlos:
> - `../paleoambiente.md`: clima actual de referencia (§1.1 y tabla de AEMET), tendencias holocenas (§1.2) y anomalías por época (tabla «Clima por época»);
> - `crisis-demograficas.md`: frecuencias objetivo (escasez 1 de cada 5 años, mala cosecha grave 1 de cada 15), encadenamientos (§2.2–§2.4) y paleoclima (§5);
> - `economia-dieta-y-calendario.md`: cultivos (§1.1), calendario de trabajo, rendimientos (§1.3) y almacenamiento (§5); datos en `data/cultivos.json`, `data/calendario.json` y `data/economia.json`;
> - `../castros/castrolandin.md`: emplazamiento y suelos (§1.3).
>
> **Nota de verificación (11-12-2026).**
> - **Leídos en PDF, página a página:** Fernández Cortizo (2016), pp. 9–34 (todo el texto y el comienzo de la bibliografía); Vilatte y Ruiz Nogueira (2008), pp. 13–18 (entero); Rodríguez Guitián y Ramil-Rego (2007), pp. 31–34 y 36–40; Seabra et al. (2018), pp. 371–375.
> - **Solo resumen:** Campbell y Ó Gráda (2011), en Cambridge Core.
> - **Vistos en la Wikipedia** (fuente secundaria; se nombra la obra a la que remite, sin haberla leído): «Clima de Galicia» (es), «Proso millet», «Spelt», «Vicia faba», «Pea», «Barley», «Lodging (agriculture)», «Okmok Caldera» y «Mike Baillie».
> - **Revisado por el revisor histórico el 12-12-2026** (comprobó en los PDF las cifras de heladas de Lugo, las rogativas y la tabla 6 de Fernández Cortizo, Rodríguez Guitián y Seabra) **y corregido**: la siembra que impedían las lluvias de mayo era la del **maíz** y el lino, no la del mijo; el resto de las correcciones va en cada apartado. La aritmética del §5 se comprobó con un guion de 2 millones de años sorteados.
> - **Solo en resultados del buscador** (**[SIN VERIFICAR]**; se dice en cada cita): García et al. (2005), los resúmenes de Taboada y Lorenzo, Gómez-Gesteira et al. (2011), el SPI de Santiago (documento GAIA de la Xunta), la entrada del blog de AEMET, el estudio de la serie de Ourense (*Minius*), las notas de prensa de la Xunta, deCastro et al. (2025), Bernárdez et al. (2008), Olsen et al. (2012), Sigl et al. (2015), Marston (2011), Setter y Waters (2003) y las cifras de encamado y de germinación en la espiga.
> - **Bloqueados desde la nube:** MeteoGalicia (meteo-estaticos.xunta.gal), el repositorio y el blog de AEMET, scielo.org.mx, int-res.com, nhess y cp.copernicus.org, minerva.usc.gal, www.usc.gal y estudiosgeograficos.revistas.csic.es (sin resolución de nombre); core.ac.uk y sciencedirect.com (error 403); digital.csic.es (página antibots). Ver «Lagunas».

## Resumen

- **No hay ningún registro año a año del tiempo en el Noroeste del I milenio a. C.** La variabilidad interanual del juego tiene que tomarse del clima actual y de la época moderna, con la Pequeña Edad de Hielo como caso duro. **[RECONSTRUCCIÓN]**
- **Lo que estropea una cosecha en la Galicia atlántica es sobre todo el exceso de lluvia**, no la sequía. En Santiago, entre 1675 y 1715, tres de cada cuatro rogativas por el tiempo pedían que parase de llover (en Pontevedra, el 65 %), y en los años de mala cosecha o carestía con rogativas dominaron las lluvias de **mayo** (final del ciclo del cereal; en la época moderna, también la siembra del maíz y del lino) y de **agosto** (siega). Una sequía de seis meses en 1685 no mermó la cosecha, aunque secó ríos y fuentes y mató ganado y pastos (Fernández Cortizo 2016). **[CONSENSO sobre lo que dice la fuente]** para Santiago en 1675–1715; generalizarlo a la Galicia atlántica del Hierro es **[RECONSTRUCCIÓN]** (un solo estudio, en una fase fría y con rogativas que respondían también a «temores»).
- **Los años malos se agrupan:** 1708–1711, el año agrícola lluvioso de junio de 1768 a mayo de 1769 y las rachas de heladas de Lugo (1985–1993). El modelo propuesto sortea cada año un **tipo de año** (normal o lluvioso) con persistencia y, dentro de él, siete sucesos por ventana del calendario.
- **Cada cultivo falla por cosas distintas:** la escanda aguanta el frío, la humedad y los suelos pobres, pero teme la lluvia en la siega; el mijo aguanta la sequía (sin verificar), y se supone, por analogía con el maíz de la época moderna, que teme la lluvia que impide sembrarlo en mayo–junio y la de septiembre; las habas sufren con la humedad de la primavera. Mezclar cultivos de invierno, mijos y leguminosas **reparte el riesgo**.
- **Cuenta a mano (§5), comprobada con un guion:** con los valores por defecto sale una cosecha del 60–80 % en **1 de cada 6 años** y por debajo del 60 % en **1 de cada 16**, cerca de los objetivos de la biblia (1 de cada 5 y 1 de cada 15) si la mala cosecha grave se define como «por debajo del 60 %»; con la definición de `crisis-demograficas.md` sale algo más alta (≈ 0,09), y elegir una es una pregunta para el director. Una mala cosecha grave tiene **el doble de probabilidad** de repetirse al año siguiente, como pide `crisis-demograficas.md`. Con solo cereal de invierno, los años graves pasan a **1 de cada 10**; con menos mijo en la mezcla (10 %), a 1 de cada 14.
- **Los análogos modernos son más duros que el objetivo:** en el entorno de Santiago, entre 1675 y 1715, el índice de diezmos bajó del 60 en al menos 9 de 41 años (recuento sobre los años que el autor selecciona). Era una de las fases más frías de la Pequeña Edad de Hielo; el Castrolandín del 300 a. C. está en la transición al Período Cálido Romano, que empieza hacia el 250 a. C.

## Parámetros para la simulación

**Cómo leer las tablas.** El sorteo se hace por **año agrícola** (1 de octubre – 30 de septiembre), una vez para toda la comarca (pregunta 2 para el director). Cada **suceso** se define por un percentil de la serie local en su ventana (por ejemplo, «siega lluviosa» = lluvia de julio–agosto por encima del percentil 85), así que su frecuencia no depende de los milímetros, que solo sirven para pintar el tiempo. «Equilibrio» es un valor de partida sin base histórica que se ajusta para que la media de muchas partidas cuadre con la biblia.

### Generador del tiempo

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Tipo de año: probabilidad de pasar de normal a lluvioso | 0,15 | 0,08–0,20 | Equilibrio | Calibrado con la cuenta del §5 |
| Probabilidad de que un año lluvioso siga a otro | 0,43 | 0,30–0,55 | [RECONSTRUCCIÓN] | Rachas de 1708–1711 y 1768–69 (§1.3, §4) |
| Proporción de años lluviosos resultante | 0,21 (rachas de 1,75 años de media) | 0,12–0,27 | Cálculo | 0,15 / (1 − 0,43 + 0,15) |
| Lluvia anual de un año lluvioso | +25 % sobre la media | +15 a +35 % | [RECONSTRUCCIÓN] | Media del 21 % de años más lluviosos con un coeficiente de variación de 0,20 (cálculo propio) |
| Probabilidad de cada **suceso húmedo** (A, D, E, G; tabla siguiente) en año lluvioso / normal | 0,55 / 0,05 | 0,40–0,70 / 0,03–0,08 | Equilibrio | Marginal ≈ 0,15, es decir, «por encima del percentil 85 de su ventana» |
| C · Helada tardía (de finales de abril a mayo, con el cereal espigando) | 0,06 | 0,02–0,10 | [RECONSTRUCCIÓN] | Lugo: última helada media el 19 de abril (± 16,7 días), la más tardía el 19 de mayo (Vilatte y Ruiz Nogueira 2008: 16); Castrolandín está más bajo y más cerca del mar (§1.2) |
| B · Ola de frío (diciembre–febrero) | 0,03 | 0,01–0,06 | [RECONSTRUCCIÓN] | «Gran Invierno» de 1709 (Fernández Cortizo 2016: 30); frío de los años 1740 (Dubert, fragmento, en `crisis-demograficas.md` §2.2) |
| F · Verano muy seco (lluvia de junio–agosto bajo el percentil 10) | 0,10 en año normal; 0,02 en lluvioso | — | [RECONSTRUCCIÓN] | Las rogativas por sequía fueron el 24,6 % en Santiago, 1675–1715 (Fernández Cortizo 2016: 24). Afecta también a los pastos, al ganado y al agua (1685, §4) |
| T · Tormenta con granizo o viento (mayo–julio, local) | 0,03 por castro y año; toca el 20–50 % de las parcelas | — | Equilibrio | Sin cifra; «granizadas relativamente frecuentes» en 1677 (Fernández Cortizo 2016: 28, que lo toma de Rodrigo 2007; procedencia por comprobar) |
| Ruido no meteorológico de la cosecha conjunta (plagas, suelos, trabajo) | desviación típica 0,08 (≈ 0,10 en cada cultivo) | 0,05–0,12 | Equilibrio | Sin fuente |
| Lluvia anual: coeficiente de variación | 0,20 | 0,15–0,25 | [RECONSTRUCCIÓN] / [SIN VERIFICAR] | Valor de `../paleoambiente.md`; la serie de Ourense daría ≈ 0,21 (§1.1, cálculo propio sobre un extracto) |
| Reparto de la lluvia por estaciones | otoño 35 %, invierno 28 %, primavera 24 %, verano 13 % | — | [SIN VERIFICAR] (fuente secundaria; es de toda Galicia) | Wikipedia, «Clima de Galicia», que cita a MeteoGalicia; cambiar por las normales mensuales de Santiago (AEMET) cuando se lean |
| Días de helada al año en Castrolandín | 15 | 8–30 | [RECONSTRUCCIÓN] | Santiago (370 m), 13,3; Lugo, 41 de media en la estación de la Escuela Politécnica y unas 50 en la del aeropuerto (§1.2) |
| Temperatura media anual: desviación típica | 0,6 °C | — | [RECONSTRUCCIÓN] / [SIN VERIFICAR] | `../paleoambiente.md`, tabla «Clima por época» |
| Multiplicador de época sobre la probabilidad de año lluvioso | Hierro II: 1,0; transición Bronce–Hierro (evento de 2,8 ka): 1,3 en la variante húmeda | 0,8–1,6 | [DEBATIDO] | El evento de 2,8 ka se ve frío y húmedo en Irlanda y seco en Trevinca (`../paleoambiente.md` §1.2); la variante seca bajaría este multiplicador y subiría el suceso F |

### Respuesta de los cultivos (multiplicador de la cosecha)

Se multiplican los sucesos que caen mientras el cultivo está en el campo: si el jugador siembra el mijo más tarde, un mayo lluvioso le afecta menos y un septiembre lluvioso, más. «—» = no le afecta.

| Suceso (ventana) | Escanda | Trigo desnudo | Cebada | Mijo | Panizo | Haba | Guisante | Certeza | Base |
|---|---|---|---|---|---|---|---|---|---|
| A · Otoño de siembra muy lluvioso (octubre–noviembre) | 0,88 | 0,85 | 0,80 | — | — | 0,85 si es de otoño | — | [RECONSTRUCCIÓN] | Encharcamiento y siembra tardía; escanda adaptada a la humedad (Seabra et al. 2018: 373); cebada sensible al encharcamiento (Setter y Waters 2003, extracto) |
| B · Ola de frío (diciembre–febrero) | 0,95 | 0,92 | 0,80 | — | — | 0,70 si es de otoño | — | [RECONSTRUCCIÓN] | Cebada menos resistente al invierno que el trigo (Wikipedia, «Barley»); escanda adaptada al frío (Seabra et al. 2018: 373) |
| C · Helada tardía (fin de abril–mayo) | 0,82 | 0,78 | 0,78 | — (0,8 si ya ha nacido) | ídem | 0,70 | 0,70 | [RECONSTRUCCIÓN] | El trigo en floración aguanta de −1 a −2 °C y el polen pierde viabilidad ya a +1–3 °C (Vilatte y Ruiz Nogueira 2008: 15) |
| D · Final de primavera muy lluvioso (mayo–junio) | 0,88 | 0,85 | 0,80 | 0,75 | 0,75 | 0,70 | 0,80 | [RECONSTRUCCIÓN] | En la época moderna, las lluvias de mayo–junio impedían labrar y sembrar el **maíz** y el lino, y las de finales de mayo y junio mermaban el trigo y el centeno (Fernández Cortizo 2016: 25). Para el mijo y el panizo, que se siembran en esas fechas, es analogía: el «no sse podían sembrar los mijos» de 1677 puede ser maíz («millo») o mijo menudo (§4). Mancha de chocolate del haba con humedad (Wikipedia, «Vicia faba») |
| E · Siega lluviosa (julio–agosto) | 0,68 | 0,60 | 0,60 | — | — | 0,90 | 0,90 | [RECONSTRUCCIÓN] con apoyo histórico | Mies sin segar ni trillar en 1679 y frutos que «se perdían del ttodo» en 1682 y 1684 (Fernández Cortizo 2016: 28). Que la escanda pierda algo menos que el trigo desnudo (0,68 frente a 0,60) es **equilibrio** sin fuente: las espiguillas protegen el grano en el almacén (Seabra et al. 2018: 372), no se sabe si en el campo |
| F · Verano muy seco (junio–agosto) | — | — | — | 0,85 | 0,75 | 0,90 | 0,90 | [RECONSTRUCCIÓN] | Sequía de 1685 sin merma de la cosecha (Fernández Cortizo 2016: 28); mijo muy resistente a la sequía (Wikipedia, «Proso millet»); la sequía impedía que el maíz, cultivo de verano, «crien grano» (p. 26) |
| G · Fin de verano lluvioso (finales de agosto–septiembre) | — | — | — | 0,65 | 0,65 | — | — | [RECONSTRUCCIÓN] | La panoja madura de forma escalonada (Wikipedia, «Proso millet»); apoyo débil: en 1768 «faltó» el mijo menudo de las limosnas del monasterio de Monfero, lo que no prueba una pérdida por lluvia de septiembre (Saavedra 2018: 71, en `crisis-demograficas.md` §2.2) |
| T · Tormenta local | 0,6 en las parcelas tocadas | 0,6 | 0,6 | 0,7 | 0,7 | 0,8 | 0,8 | Equilibrio | Encamado (§3.1) |

**Mezcla de partida de la cuenta** (parte de la energía de una cosecha normal; **[RECONSTRUCCIÓN]**, ninguna fuente da proporciones para un castro): cereal de invierno 0,60 (escanda 0,40, cebada 0,15, trigo desnudo 0,05), mijos 0,25 (mijo 0,15, panizo 0,10) y leguminosas 0,15 (haba y guisante a partes iguales). Se apoya en el predominio de la escanda en Crastoeiro y en las leguminosas de As Laias (`economia-dieta-y-calendario.md` §1.1), pero **el 0,25 de mijos no tiene base**: en Crastoeiro, por número de granos, la escanda es el 68 % y los mijos rondan el 13 %, y el grano de mijo pesa mucho menos (Seabra et al. 2018, fig. 5 y tabla 3), con la advertencia de que las fosas pueden no representar toda la agricultura (p. 373). Además, Crastoeiro (Tâmega) y As Laias (Ourense) son del interior, no de la costa atlántica. Con mijos al 0,10 (cereal de invierno 0,75), los años por debajo del 60 % suben de 1 de cada 16 a **1 de cada 14** (comprobado con el guion, §5). Con esa mezcla, los multiplicadores por grupo son: cereal de invierno ×0,85 (A y D), ×0,80 (C) y ×0,65 (E); mijos ×0,75 (D), ×0,80 (F) y ×0,65 (G); leguminosas ×0,70 (C), ×0,75 (D) y ×0,90 (E y F).

### Resultado de la cuenta (§5) y criterios para las pruebas

| Medida (proporción de años agrícolas) | Objetivo de la biblia | Mezcla de partida | Solo cereal de invierno |
|---|---|---|---|
| Cosecha conjunta por debajo del 80 % | 0,27 (0,20 + 0,067) | 0,23 | 0,24 |
| Escasez: 60–80 % | 0,20 (0,10–0,30; 0,14 igual de defendible) | 0,17 (1 de cada 6) | 0,14 |
| Mala cosecha grave: por debajo del 60 % | 0,067 (0,04–0,10) | 0,064 (1 de cada 16) | 0,10 (1 de cada 10) |
| Mala cosecha grave con la definición de `crisis-demograficas.md` (menos de la mitad, o dos años seguidos por debajo del 80 %) | 0,067 | ≈ 0,09 | — |
| Por debajo del 60 % con mijos al 0,10 (cereal de invierno 0,75) | 0,067 | 0,073 (1 de cada 14) | — |
| Probabilidad de mala cosecha grave el año siguiente a otra | doble de la de base (×1,5 a ×3) | ×1,9 | — |

## 1. La variabilidad actual cerca de Cuntis

### 1.1 Lluvia

- **[CONSENSO]** (dato instrumental). Santiago Aeropuerto (370 m) recoge unos 1787 mm al año, con 210 mm en enero, 43 en julio y 139,5 días de lluvia de 1 mm o más (AEMET, valores normales 1981–2010, estación 1428; tabla mensual confirmada el 19-12-2026 en `docs/informes/pc-fuentes-2026-12-19.md`). **[SIN VERIFICAR]** En el conjunto de Galicia, el 35 % de la lluvia cae en otoño, el 28 % en invierno, el 24 % en primavera y el 13 % en verano (Wikipedia, «Clima de Galicia», que cita un documento de MeteoGalicia); es un reparto de toda Galicia, no de Santiago ni de Cuntis.
- **[CONSENSO]** En muchas estaciones gallegas de clima templado hay un **período corto de sequía en verano** (la «variante submediterránea»), y en la mayor parte de las clasificaciones climáticas «una parte de las Rías Baixas y del interior de Ourense» salen como de clima mediterráneo; para Rodríguez Guitián y Ramil-Rego, el mediterráneo verdadero se limita al extremo sureste (Sil, Quiroga, Valdeorras) (2007: 34 y 40). El verano seco es lo normal; el suceso F es un verano mucho más seco de lo normal.
- **[SIN VERIFICAR] Dispersión de un año a otro.** No se ha podido leer ninguna serie con su desviación típica (MeteoGalicia y AEMET estaban bloqueados).
  - En la serie de Ourense de 1952–1991, el año más lluvioso recogió 2,65 veces lo que el más seco (estudio de *Minius*, solo un extracto del buscador). **[RECONSTRUCCIÓN]** Si los totales anuales siguen una distribución normal, en 40 años el rango cubre unas 4,3 desviaciones típicas, y una razón de 2,65 corresponde a un **coeficiente de variación de ≈ 0,21** (cálculo propio). Coincide con el 0,20 de `../paleoambiente.md`.
  - **[CONSENSO sobre lo que dice la fuente]** Las reconstrucciones a partir de anillos de árboles dan para A Coruña, antes de 1900, valores de entre 300 y 1300 mm (media de 825), y para Santiago una media de 1548 mm (Saz Sánchez 2003 y otros trabajos, citados por Fernández Cortizo 2016: 14). Son curvas suavizadas (media móvil de quince años), así que no está claro que sean totales de un solo año.
  - Años recientes: 2024 fue húmedo, con 1469 l/m² (un 14 % por encima de lo normal), y 2021 seco, un 6 % por debajo (notas de prensa de la Xunta, extractos). El índice de precipitación estandarizado (SPI) de Santiago para 1906–2007 marca una sequía extrema en 1953 y una severa en 2007, con septiembre–octubre de 2007 como los dos meses más secos de la serie (documento GAIA de la Xunta, extracto). Una entrada del blog de AEMET cita como años secos 1953, 2004, 2005, 2007, 2011, 2012 y 2015, todos «de escasa duración» (extracto).
- **[SIN VERIFICAR] Qué la mueve.** La Oscilación del Atlántico Norte (NAO) es el patrón más ligado a la lluvia gallega, pero solo en invierno; en las demás estaciones pesa más el patrón del Atlántico Este. Galicia está cerca de la zona donde la NAO cambia de signo, así que saber su estado no garantiza prever la lluvia del invierno (resúmenes de Taboada y Lorenzo, EGU 2006 y 2007). Los años más secos coinciden con un patrón polar (POL) y los húmedos con la NAO y el escandinavo (estudio de la USC, extracto). La lluvia anual no muestra tendencia desde 1974 (Gómez-Gesteira et al. 2011, resumen).

### 1.2 Heladas

- **[CONSENSO]** Lugo (480 m, estación de la Escuela Politécnica, 1975–2005; la del aeropuerto, en `../paleoambiente.md`, da unas 50): unas **41 heladas al año** de media; la **última helada** cae de media el **19 de abril** (± 16,7 días) y la más tardía registrada, el 19 de mayo; la primera, el 11 de noviembre (± 14,5 días). Período libre de heladas: 206 días (± 20). Hay más heladas en primavera (marzo–mayo) que en otoño, y la última helada tiene una intensidad media de −1,1 °C (± 1,1). La probabilidad de helada «negra» (sin escarcha, más dañina) es baja en abril, del 10,4 % (Vilatte y Ruiz Nogueira 2008: 14–17).
- **[CONSENSO]** Los autores citan que el trigo y la avena en floración toleran enfriamientos de −1 a −2 °C (Ventskevich 1961) y que la viabilidad del polen del trigo baja ya entre +1 y +3 °C (Qien et al. 1986). Las espigas están más bajas que el termómetro de la garita, así que pasan más frío (2008: 15). En Lugo, por la helada, recomiendan que la floración del cereal de invierno no ocurra antes de principios de mayo (p. 15).
- **[CONSENSO]** Santiago Aeropuerto tiene 13,3 días de helada al año, 4,1 de ellos en enero (AEMET, en `../paleoambiente.md`).
- **[RECONSTRUCCIÓN]** Castrolandín (245 m) está más bajo y más cerca del mar que Santiago y Lugo, lo que reduce las heladas, pero en un valle, donde el aire frío se estanca de noche. Se propone un régimen entre los dos (15 días; 8–30) y una helada dañina con el cereal espigado en 1 de cada 15–20 años. Hay que medirlo con estaciones del valle del Umia.

### 1.3 Rachas y persistencia

- **[CONSENSO]** En Lugo, de 1985 a 1993 hubo nueve años seguidos con más heladas que la media (51 frente a 41); las décadas anterior y posterior se quedaron en 35 y 39 (Vilatte y Ruiz Nogueira 2008: 16). Los autores advierten que esa alternancia «no permite establecer una tendencia». **[RECONSTRUCCIÓN]** Que el tiempo tenga «memoria» de varios años es una deducción propia (y de heladas, no de lluvia).
- **[SIN VERIFICAR]** La lluvia de Santiago muestra un ciclo de unos 8,4 años, y la relación entre la NAO y la lluvia gallega aparece a esa escala (García et al. 2005, solo extractos del buscador).
- **[CONSENSO]** Rachas históricas: alternancia de años lluviosos y secos en 1675–1679, malas cosechas en 1708–1711 y la crisis de 1768–69 (§4).
- **[SIN VERIFICAR]** Entre junio de 1768 y mayo de 1769, la lluvia en Galicia y el norte de Portugal superó lo normal en 11 de los 12 meses, con presiones bajas sobre el Atlántico nororiental (deCastro et al. 2025, solo resumen y extractos de la versión previa). Un año entero lluvioso, de cosecha a cosecha: lo que el modelo llama «año lluvioso».

### 1.4 Tormentas y granizo

- **[SIN VERIFICAR]** No se ha encontrado una frecuencia de granizadas o vendavales en el valle del Umia. Las fuentes modernas hablan de «temporales», «tempestades» y «granizadas» junto a las lluvias (Fernández Cortizo 2016: 24, 28), sin separarlos. La tormenta queda como suceso local de equilibrio.

## 2. ¿Vale esa variabilidad para la Edad del Hierro?

- **[CONSENSO]** (ya en `../paleoambiente.md` §1.2). En la ría de Vigo, el Período Cálido Romano empieza hacia el 250 a. C. y los cambios son de baja amplitud, en torno a 1 °C (Desprat et al. 2003). Castrolandín hacia el 300 a. C. está en la transición.
- **[CONSENSO sobre lo que dicen las fuentes] La Pequeña Edad de Hielo, de donde salen casi todos los análogos, fue más fría y más variable** (aunque las reconstrucciones discrepan en cuándo fue su fase más fría: en A Coruña, 1450–1625; Fernández Cortizo 2016: 13 y 27). Según la reconstrucción dendroclimática de Santiago, la temperatura media bajó 0,6 °C entre 1690 y 1714; en las series de la turbera de Penido Vello (Lugo) y de los sedimentos de la ría de Vigo, el descenso del final del Mínimo de Maunder habría sido de −1 a −2,5 °C, con una media de −1,7 °C. La variabilidad de la temperatura (coeficiente de variación móvil de 31 años) fue máxima en los siglos XV y XVI, con más extremos, y repuntó en 1670–1725 y 1780–1820 (Fernández Cortizo 2016: 13–16, que cita a Saz Sánchez 2003 y 2004 y a Martínez Cortizas et al. 1999). Conclusión: **la propia variabilidad cambia de un siglo a otro**, y la época moderna gallega es un caso duro.
- **[DEBATIDO] Más o menos años lluviosos que en la época moderna.**
  - Un registro lacustre de Groenlandia indica que la NAO fue en general positiva entre hace unos 4500 y 650 años y pasó a «variable, intermitentemente negativa» con la Pequeña Edad de Hielo (Olsen et al. 2012, solo resumen) **[SIN VERIFICAR]**. Como la NAO positiva suele traer inviernos más secos a la península, el Hierro tendría **menos inviernos muy lluviosos** que la época moderna **[RECONSTRUCCIÓN]**.
  - En contra o con matices: es un solo registro y lejano; un sondeo de la plataforma gallega atribuye la lluvia de los últimos 4700 años a fases de tipo NAO positivas y negativas y a la actividad solar, y ve más aportes de los ríos hacia 2000–1800 cal BP (c. 50 a. C. – 150 d. C.), con un Período Cálido Romano cálido y húmedo y más erosión por la deforestación (Bernárdez et al. 2008, resumen visto en índices bibliográficos) **[SIN VERIFICAR]**.
  - Para el juego: probabilidad de año lluvioso de la época moderna rural, no la del Mínimo de Maunder; el multiplicador de época permite variantes.
- **[RECONSTRUCCIÓN]** **No se ha encontrado ningún registro del Noroeste con resolución anual para el I milenio a. C.**, tampoco en esta búsqueda específica. La varianza interanual se toma del clima actual, y la Pequeña Edad de Hielo sirve de techo.
- **[SIN VERIFICAR] Años extremos con fecha en la fachada atlántica y el hemisferio.**
  - Los robles irlandeses, con cronología anual, tienen un episodio de anillos muy estrechos hacia el **208–207 a. C.** que Baillie interpretó como un deterioro ambiental de gran escala (Wikipedia, «Mike Baillie»; la causa es discutida).
  - Quince de los dieciséis veranos más fríos entre el 500 a. C. y el 1000 d. C. siguieron a grandes erupciones volcánicas (Sigl et al. 2015, extracto).   - **[CONSENSO]** sobre el dato; **leído** McConnell et al. (2020, *PNAS* 117: 15443–15449, texto completo, 19-12-2026): la erupción Okmok II (Alaska) es de comienzos del **43 a. C.**; en los anillos de árboles, el **43 y el 42 a. C. son el 2.º y el 8.º año más fríos** del hemisferio norte en 2500 años, y la década 43–34 a. C. la 4.ª más fría; en Escandinavia y Austria, más de 3 °C y 2,5 °C menos en verano. Las **simulaciones** del clima dan en regiones del Mediterráneo temperaturas de estación de **«as much as 7 °C below normal»** en los dos años siguientes, con condiciones muy húmedas. Corrige el «1–4 °C menos en el Mediterráneo» que venía de la Wikipedia.
  - **[RECONSTRUCCIÓN]** Ojo al leerlo: los 7 °C son el **máximo** de un modelo, por estación y en las regiones más afectadas del Mediterráneo, no una medida ni una media; Galicia es atlántica y su efecto aquí **no está documentado**. Para un suceso fechado del director de eventos (pregunta 4), dos años fríos y muy húmedos con 7 °C como cota alta, no como valor central; nunca como base del generador.

## 3. Sensibilidad de cada cultivo

### 3.1 Qué daña a cada uno

| Cultivo | Lo que más le daña (ventana) | Lo que aguanta | Certeza | Fuente |
|---|---|---|---|---|
| **Escanda** (*Triticum spelta*) | Lluvia en la siega (julio–agosto): granos que germinan en la espiga, mohos y mies que no se puede segar ni trillar; encamado por tormentas | Frío, humedad, suelos pobres y altitud; más productiva que la escaña (*T. dicoccum*) con inviernos fríos. Guardada en espiguillas, que la protegen de hongos e insectos en el almacén | [CONSENSO] en lo que aguanta (Seabra et al. 2018: 373); la protección en el almacén, p. 372, que cita a Buxó y Piqué 2008 y a Gracia Alonso 2009; [RECONSTRUCCIÓN] en lo que la daña | Fernández Cortizo 2016: 28 (siegas perdidas, con centeno y trigo modernos) |
| **Trigo desnudo** | Igual que la escanda, sin la protección de las glumas; helada en la floración | Menos que la escanda: es el trigo del interior seco (`economia-dieta-y-calendario.md` §1.1) | [RECONSTRUCCIÓN] | Vilatte y Ruiz Nogueira 2008: 15 (helada) |
| **Cebada** | Encharcamiento (sobre todo durante el llenado del grano), helada tardía, frío fuerte si es de invierno | Ciclo corto y sequía relativa | [SIN VERIFICAR] (fuente secundaria y extractos) | Wikipedia, «Barley» (ciclo corto, sequía, menos resistente al invierno que el trigo); en estudios con cebada encharcada, pérdidas del 40–79 % según la variedad, la fase y la duración (artículo que cita a Setter y Waters 2003, extracto) |
| **Mijo** (*Panicum miliaceum*) | Lluvia en mayo–junio que impide sembrarlo; suelo encharcado; lluvia en la cosecha (finales de agosto–septiembre), porque la panoja madura de forma escalonada | Sequía (aprovecha el agua mejor que cualquier otro cereal ensayado); ciclo de 60–90 días que cabe en una rotación | [CONSENSO] en el ciclo y la rotación (Seabra et al. 2018: 374, que solo dice que está «well adapted to different climatic conditions»); [SIN VERIFICAR] la sequía (Wikipedia); [RECONSTRUCCIÓN] en la pérdida | Seabra et al. 2018: 374; Wikipedia, «Proso millet» (que cita a Hanna et al. 2004); 1677, ambiguo entre maíz y mijo (§4) |
| **Panizo** (*Setaria italica*) | Como el mijo | Como el mijo; su tolerancia a la sequía, sin comprobar | [RECONSTRUCCIÓN] | Analogía con el mijo; en Asturias se cortaba verde como forraje (`economia-dieta-y-calendario.md` §1.1) |
| **Haba** (*Vicia faba*) | Humedad y calor a finales de primavera (mancha de chocolate, *Botrytis fabae*); helada fuerte si se siembra en otoño | Frío moderado; puede pasar el invierno | [SIN VERIFICAR] (fuente secundaria) | Wikipedia, «Vicia faba», que cita a Etemadi et al. 2019 |
| **Guisante** (*Pisum sativum*) | Calor y sequía al final del ciclo; helada tardía | Fresco: crece mejor a 13–18 °C | [SIN VERIFICAR] (fuente secundaria) | Wikipedia, «Pea» |

- **[SIN VERIFICAR] Cifras agronómicas generales** (cultivos modernos, solo extractos): el **encharcamiento** reduce la cosecha de trigo entre un 20 y un 50 % en las zonas afectadas; el **encamado** (la mies tumbada por el viento, la lluvia o el granizo) puede costar hasta un 40 % si ocurre poco después del espigado (Alberta Agriculture) y hasta un 75–80 % en revisiones que citan a Berry et al. (2004); la **germinación en la espiga** depende de la dormición del grano y de la lluvia al madurar (guías de extensión agraria de Virginia Tech y Montana State), sin cifra comprobada. **[RECONSTRUCCIÓN]** Las variedades del Hierro eran más altas que las actuales (más encamado) y, si se segaban a hoz y se secaban en gavillas en el campo (la recogida de la escanda arrancando las espigas con *mesorias* sigue abierta en `economia-dieta-y-calendario.md`), quedaban más expuestas a la lluvia: las pérdidas de la tabla de respuesta, cercanas a esos rangos, son **[RECONSTRUCCIÓN]**.
- **[CONSENSO]** para la época moderna. Las lluvias de mayo–junio impedían labrar y sembrar el maíz y el lino, y las de finales de mayo y junio podían mermar el trigo y el centeno, «sobre todo si coincidían con la fase final de su ciclo vegetativo» (Fernández Cortizo 2016: 25).

### 3.2 Por qué mezclar cultivos reparte el riesgo

- **[CONSENSO]** (propiedad estadística elemental). La variación de una suma es menor que la suma de las variaciones si sus partes no se mueven a la vez. Cultivos que fallan por sucesos distintos (la escanda por la siega lluviosa; el mijo por el mayo o el septiembre lluviosos; las leguminosas por la humedad de la primavera) se compensan en parte. No del todo: un año lluvioso los golpea a todos (sucesos D y E), y por eso la persistencia del tiempo importa.
- **[CONSENSO]** En Crastoeiro, la combinación de cultivos de invierno y de mijo, de primavera, sugiere **dos cosechas al año**; los cultivos del Hierro del Noroeste son poco exigentes en suelos y están adaptados a climas duros, lo que se ha leído como adaptación al frío del comienzo de la Edad del Hierro y como estrategia para aprovechar también los suelos pobres (Seabra et al. 2018: 374–375, que citan a Tereso 2012). Guardar la escanda en espiguillas sería «part of a strategy to build resilience» (p. 372).
- **[SIN VERIFICAR]** Marston (2011, resumen) distingue la **diversificación** de la **intensificación** como dos formas de gestionar el riesgo agrícola y propone reconocerlas en los restos de plantas y animales. Halstead y O'Shea (1989), sobre las respuestas a los años malos, sigue sin consultar (`crisis-demograficas.md`, «Lagunas»).
- **[CONSENSO sobre lo que dice el resumen]** En Inglaterra (cosechas de 1268–1480 y 1750–1850), las grandes caídas de la cosecha están detrás de la mayoría de las crisis de subsistencia, y las peores hambres vinieron de **malas cosechas seguidas** (Campbell y Ó Gráda 2011, resumen).
- **[RECONSTRUCCIÓN]** (cuenta del §5). Con el mismo tiempo, la mezcla de partida reduce los años por debajo del 60 % de 1 de cada 10 (solo cereal de invierno) a **1 de cada 16**, pero no reduce los años por debajo del 80 %, porque añade los riesgos propios del mijo. **La mezcla protege de la catástrofe, no de la escasez**; contra la escasez sirven las reservas. La protección depende de la parte de mijo, que no tiene base: con mijos al 0,10, los años graves son 1 de cada 14.

## 4. Análogos históricos: los años malos de la Galicia moderna

**Santiago y su entorno rural, 1675–1715** (final del Mínimo de Maunder; Fernández Cortizo 2016: 22–32, tabla 6). El índice de diezmos son los remates de los diezmos de seis parroquias rurales; su base no se explica en las páginas leídas y mide el valor esperado de la cosecha, no su volumen.

| Año | Índice de diezmos | Índice de precios del centeno | Tiempo según las fuentes | Mortalidad (índice; magnitud de Dupâquier) | Certeza |
|---|---|---|---|---|---|
| 1677 | — | 174,6 | Cuatro meses de lluvias, temporales y granizo; en mayo «no sse podían sembrar los mijos» (maíz o mijo menudo: ambiguo; la cita viene de Rodrigo 2007 según el autor, p. 28, y su procedencia está por comprobar) | 126 (1) | [CONSENSO] en lluvias y falta de granos (tabla 6) |
| 1679 | — | — | Lluvia continua en agosto–septiembre: la mies sin segar ni trillar | — | [CONSENSO] |
| 1685 | — | — | Casi seis meses sin llover, ríos y fuentes secos, molinos parados, «muertto muchos ganados y quemado los pastos y montes»; la cosecha «no acusó merma de importancia» | — | [CONSENSO] |
| 1694 | 52,3 | — | Sin rogativas | 185 (3) | [CONSENSO] |
| 1695 | — | 166,6 | Lluvias y temporales en mayo; «gran necesidad» por falta de granos; fiebres, quizá tifus | 149 (2) | [CONSENSO] |
| 1708 | 52,7 | — | Malos temporales desde enero; lluvias de mayo y de agosto | 89 | [CONSENSO] |
| 1709 | 45,9 | — | «Gran Invierno»; lluvias en mayo–junio y septiembre–octubre; motín en Santiago por el pan | 109 | [CONSENSO] |
| 1710 | 68,6 | 253,7 | Agosto lluvioso; cosecha «mediocre» tras varias malas; epidemia infecciosa | 574 (5) | [CONSENSO] |
| 1711 | 59,9 | 147,7 | Lluvioso | 158 (1) | [CONSENSO] |

Lecciones de ese período **[CONSENSO sobre lo que dice la fuente]** para Santiago en la época moderna, salvo donde se indica:

1. **La lluvia, no la sequía.** De las 69 rogativas de 1675–1715, el 75,4 % pedían buen tiempo y el 24,6 %, lluvia, una proporción de rogativas por sequía «de baja frecuencia» comparada con otras regiones españolas (pp. 24–25). En Pontevedra, más cerca de Cuntis, las rogativas por lluvias fueron el 65,3 % en 1675–1699 (p. 24). En los diez años de mala cosecha o carestía con rogativas, las anomalías dominantes fueron lluvias en mayo (1677, 1695, 1697, 1708, 1709 y 1711; el texto de la p. 31 dice «1675», pero la tabla 6 da 1677) y en agosto (1708 y 1710); las rogativas por sequía solo coinciden con 1700, 1704 y 1712, sobre todo en agosto–septiembre (p. 31).
2. **Dos ventanas críticas.** Las rogativas se concentran en mayo–junio (33,3 %), final del ciclo del cereal y, en la época moderna, siembra del maíz y del lino, y en julio–septiembre (46,3 %), casi a partes iguales por exceso de lluvia (unos 25 puntos) y por sequía o calor (unos 22): el 88,2 % de las que piden lluvia caen en verano, sobre todo en septiembre (pp. 25–26). En Pontevedra, en 1675–1724, mayo–junio pesa más: el 46,8 % de las rogativas, frente al 29,1 % del verano (p. 25).
3. **Frecuencia en el peor caso.** **[RECONSTRUCCIÓN]** De 41 años, al menos 14 tuvieron un índice de diezmos por debajo de 70 (1 de cada 3) y al menos 9 por debajo de 60 (1 de cada 4,5) (tabla 6; recuento propio). Son mínimos: la tabla solo recoge los años de malas cosechas, carestía o crisis que el autor selecciona, sin decir con qué umbral. Es una fase fría de la Pequeña Edad de Hielo y un índice de valor, no de grano: es el **techo** de las analogías, no el objetivo.
4. **Escasez no es mortandad.** Según el autor, la carestía coincidió con crisis demográfica solo en cinco años (1689, 1694, 1695, 1710 y 1711), cuando se juntaron malas cosechas y epidemias (p. 31); su tabla 6 da también sobremortalidad leve en 1677 (magnitud 1) y en 1681 (2). Es el «escasez frecuente, hambre mortal rara» de `crisis-demograficas.md` §2.1.
5. **Las crisis llegan en racha.** 1708–1711 fueron cuatro años malos seguidos con el Gran Invierno en medio, y la mortalidad estalló en el tercero (pp. 30–31).
6. **La gente no siempre lo veía venir.** **[RECONSTRUCCIÓN]** La mitad de los años de mala cosecha (1676, 1680, 1688, 1689, 1694, 1702 y 1703) no tuvieron rogativas, y muchos años con rogativas no tuvieron mala cosecha: respondían «más a prevenciones y a temores que a riesgos y peligros reales» (p. 32). Pero el autor atribuye los huecos de 1675–1695 a «defectos de registro» (p. 24) y dice que hasta 1690 dejaron de celebrarse (p. 29), y cinco de esos siete años caen ahí. No sirve como base de la pregunta 1.

**Otras crisis** (detalle en `crisis-demograficas.md` §2.2):

- **[CONSENSO] 1768–69.** «Pésimas cosechas de 1768, provocadas por las incesantes lluvias» (Martín García 2001: 260). En Monfero faltó el mijo menudo de las limosnas del monasterio (la granería anota mijo y maíz por separado; Saavedra 2018: 71). **[SIN VERIFICAR]** Junio de 1768 tuvo la mayor anomalía de lluvia del siglo y septiembre la segunda, al menos en el norte de Portugal (deCastro et al. 2025, versión previa, extracto). Encaja con la tabla de respuesta: lluvia en la siembra del mijo (D) y en su cosecha (G), y un año lluvioso que se alarga hasta la primavera siguiente.
- **[CONSENSO] 1853.** El hambre precedió al cólera de 1854–55 (Martín García 2001: 261).
- **[SIN VERIFICAR] Años 1740.** Crisis ligadas a una ola de frío del norte (Dubert 1996, fragmento).

## 5. Cuenta de comprobación

**[RECONSTRUCCIÓN]** (cálculo propio, a mano; la simulación debe repetirlo con miles de años sorteados). Comprobado el 12-12-2026 con un guion de 2 millones de años sorteados con las mismas reglas: por debajo del 80 %, 0,235; 60–80 %, 0,171; por debajo del 60 %, 0,064; por debajo de la mitad, 0,021; repetir año grave, ×1,90; dos años seguidos por debajo del 80 %, 0,075; solo cereal de invierno, 0,100 por debajo del 60 %. Se omiten la ola de frío (B) y la tormenta local (T), que suben la escasez en menos de un punto.

1. **Tipos de año.** Con P(normal → lluvioso) = 0,15 y P(lluvioso → lluvioso) = 0,43, el 20,8 % de los años son lluviosos. Cada suceso húmedo ocurre en 0,208 × 0,55 + 0,792 × 0,05 = **0,154** de los años, lo que corresponde al percentil 85 de su ventana.
2. **Cosecha conjunta por combinación** (mezcla de partida, sin ruido). Un solo suceso: A, 0,91; C, 0,84; D, 0,81; E, 0,78; F, 0,94; G, 0,91. Dos: D+E, 0,62; C+E, 0,66; E+G, 0,69; A+E, 0,72; A+D, 0,73; D+G, 0,74. Tres: D+E+G, 0,55; A+D+E, 0,57; A+E+G, 0,63. Los cuatro sucesos húmedos: 0,51. Ningún suceso aislado baja del 80 %: la escasez pide dos sucesos o uno grande con mala suerte, y la mala cosecha grave, tres.
3. **Con el ruido** (desviación típica 0,08):
   - **Año normal** (79,2 %): el 69 % de estos años no tiene ningún suceso. Cosecha por debajo del 80 % en el **9,9 %** (sobre todo un suceso grande, E o D, con mala suerte, o dos sucesos) y por debajo del 60 % en el **0,5 %**.
   - **Año lluvioso** (20,8 %): el número de sucesos húmedos sigue una binomial (4; 0,55): ninguno en el 4 % de los años, uno en el 20 %, dos en el 37 %, tres en el 30 % y cuatro en el 9 %. Sumada la helada tardía, la cosecha baja del 80 % en el **75 %** de estos años y del 60 % en el **28,5 %**.
4. **Total.** Por debajo del 80 %: 0,792 × 0,099 + 0,208 × 0,75 = **0,234**. Por debajo del 60 %: 0,792 × 0,005 + 0,208 × 0,285 = **0,064** (1 de cada 16). Escasez (60–80 %): 0,234 − 0,064 = **0,17** (1 de cada 6). Por debajo de la mitad: ≈ 0,02 (1 de cada 50).
5. **Encadenamiento.** Probabilidad de dos años seguidos por debajo del 60 %: 0,0896 × 0,285² + 0,2375 × 0,285 × 0,005 ≈ 0,0077 (la primera cifra es la de dos años lluviosos seguidos, 0,208 × 0,43; la segunda, la de un cambio de tipo en cualquier sentido). Condicionada a un año grave: 0,0077 / 0,064 = **0,12, 1,9 veces la probabilidad media**. Lo pide `crisis-demograficas.md` (×2) y sale solo, sin regla aparte. Dos años seguidos por debajo del 80 % ocurren en el 7,4 % de los años.
6. **Solo cereal de invierno** (mismo tiempo): el año lluvioso baja del 60 % en el 41 % de los casos (frente al 28,5 %), porque nada compensa la siega lluviosa. Total por debajo del 60 %: **0,10**; por debajo del 80 %: 0,24.

**Comparación con los objetivos.** La escasez (0,17) queda algo por debajo de 0,20, dentro del rango de la biblia y por encima del 0,14 «igual de defendible»; la mala cosecha grave (0,064) clava 1 de cada 15. Si se aplica la definición de `crisis-demograficas.md` («menos de la mitad, o dos malas seguidas»), sale ≈ 0,09 (0,02 + 0,074 − 0,008 de solapamiento), también dentro del rango (0,04–0,10) pero por encima del centro. **Hay que fijar una sola definición para la prueba automática**: se recomienda la de umbrales sobre la cosecha conjunta (80 % y 60 %), porque el encadenamiento ya sale del tiempo, y llevar «dos malas seguidas» al efecto sobre el hambre (reservas agotadas), no a la clase de cosecha.

**Mandos de ajuste**, por orden: P(normal → lluvioso) (cada +0,05 en la proporción de años lluviosos suma ≈ +0,03 a los años por debajo del 80 % y +0,014 a los graves), la pérdida por siega lluviosa del cereal (×0,68 de la escanda) y el ruido (de 0,08 a 0,10 suma ≈ +0,02 a la escasez).

**Lo que una cosecha del 60 % significa en la mesa** **[RECONSTRUCCIÓN]**. Con un rendimiento de 1:5 (`economia-dieta-y-calendario.md` §1.3), la simiente del año siguiente se lleva el 20 % de una cosecha normal. Con un 80 % de cosecha queda para comer un 60 % (−25 %); con un 60 %, un 40 % (−50 %). Un 60 % equivale además a un rendimiento de 1:3, el «año malo» de la biblia. Por eso la escasez se aguanta con reservas y la mala cosecha grave obliga a elegir entre comer la simiente o pasar hambre.

## Implicaciones para el juego

Lo que sigue son **propuestas**: lo que el jugador notaría se consulta con el director antes de implementarse (`CLAUDE.md`, autonomía).

**Se puede decidir con base, sin consultar** (técnico o de calibración):
1. **Datos:** el generador y la tabla de respuesta van a archivos de `data/` (por ejemplo, `data/clima.json` y una columna de sensibilidad en `data/cultivos.json`), con la certeza y las fuentes de este documento; los sucesos se definen por percentiles para poder calibrar los milímetros cuando se descarguen las series en el PC.
2. **Prueba automática** (en `tools/informe_simulacion.py`, juntando unos 5000 años-castro, como propone `crisis-demograficas.md` §1.3): proporción de años con cosecha conjunta por debajo del 80 % entre 0,18 y 0,30; por debajo del 60 %, entre 0,045 y 0,09; probabilidad de repetir año grave entre 1,5 y 3 veces la media; y la mezcla por defecto con menos años graves que el monocultivo. Qué cuenta como «mala cosecha grave» (por debajo del 60 %, o la definición de `crisis-demograficas.md`) cambia cuándo sube la mortalidad, así que se decide con el director (pregunta 5).
3. **Coherencia:** el multiplicador de época permite que una partida en la transición Bronce–Hierro tenga más años lluviosos, como variante plausible y explicada en el códice (`../paleoambiente.md`, implicación 3).

**Afectan al jugador** (con la decisión del director en la ronda 5, pregunta 2, y en las preguntas de abajo):
4. **Palancas del jugador:** la mezcla de cultivos, las fechas de siembra (sembrar el mijo tarde esquiva un mayo lluvioso pero arriesga septiembre), la mano de obra en la siega (más brazos acortan la exposición a la lluvia), resembrar en primavera con cebada, mijo o habas si falla la siembra de otoño, guardar en espiguillas y en fosas, reservar simiente, la bellota y el ganado como reserva.
5. **«Escasez frecuente, hambre mortal rara» debe salir sola**: la escasez se absorbe con reservas y ayuda; la mortandad, solo cuando se juntan varios años malos o una epidemia (`crisis-demograficas.md`).
6. **Sequía:** el verano muy seco (F) apenas toca la cosecha, pero sí los pastos, el ganado y el agua (1685), así que debe enlazar con el ganado (`ganado-rebanos-y-manejo.md`).
7. **Códice:** «¿Qué estropeaba una cosecha en Galicia?» (lluvia antes que sequía, con las rogativas de Santiago y 1768), «Por qué sembraban de todo» (Crastoeiro, diversificación) y «El tiempo del pasado» (qué se sabe y qué no del clima del Hierro, y que la Pequeña Edad de Hielo fue más dura).

## Preguntas para el director

Para la ronda de trabajo y alimentación (H1.5) o junto a la ronda 5, pregunta 2. Pasadas a `../../decisiones/pendientes.md` el 12-12-2026.

### 1. ¿Cuánto sabe el jugador del tiempo que viene?

En el modelo, un mayo muy lluvioso anuncia un año lluvioso y aumenta el riesgo de una siega lluviosa; en la época moderna, las rogativas respondían a menudo «más a prevenciones y a temores que a riesgos y peligros reales» (§4).

- a) Nada hasta que ocurre. Lo más simple, pero el jugador no puede anticiparse.
- **b) Señales con fiabilidad limitada: lo que ya ha pasado este año y el saber de los mayores (marcado como reconstrucción), en palabras en la vista de persona y como horquilla de riesgo en la de organizador, como en la caza. Premia observar sin dar certezas ★.**
- c) Una previsión numérica explícita. Útil, pero anacrónica y poco creíble para una persona del Hierro.

### 2. ¿Comparten el tiempo los castros vecinos?

La crisis de 1768 golpeó a casi toda Galicia; la de 1709–10, de forma desigual. Castrolandín y Alto do Castro están a pocos kilómetros.

- a) Tiempo independiente en cada castro. Más variedad y ayuda mutua fácil, pero poco realista a esa distancia.
- **b) El mismo tiempo para toda la comarca y diferencias locales: suelos, hondonadas donde hiela más, granizo en unas parcelas y no en otras, y distinta mezcla de cultivos. La ayuda entre castros vale menos en un año malo general, como en la realidad ★.**
- c) Idéntico en todo, sin diferencias locales. Simple, pero los vecinos nunca podrían ayudarse en un año malo.

### 3. ¿Puede haber rachas de años malos?

- a) Años independientes. Más fácil de equilibrar, pero contradice 1708–1711 y 1768–69.
- **b) Persistencia moderada: un año lluvioso se repite en un 43 % de los casos y salen rachas de 2 a 4 años malos de vez en cuando. Es lo que reproduce el encadenamiento de la biblia y da valor a las reservas de varios años ★.**
- c) Ciclos marcados (por ejemplo, de unos 8 años). Fáciles de leer, pero el ciclo de la lluvia gallega es débil y está sin verificar.

### 4. ¿Años fríos de origen volcánico con fecha?

En el 43–42 a. C., tras la erupción del Okmok, hubo veranos muy fríos en buena parte del hemisferio; su efecto en Galicia no está documentado.

- a) No: solo el tiempo sorteado.
- **b) Solo los años con base fechada, como suceso del director de eventos con efecto moderado y la incertidumbre explicada en el códice ★.**
- c) Además, «años terribles» al azar (la opción c de la ronda 5, pregunta 2).

### 5. ¿Qué es una «mala cosecha grave»?

De esa definición depende cuándo sube la mortalidad por hambre (`crisis-demograficas.md`). Con este modelo, «por debajo del 60 %» sale 1 de cada 16 años; «menos de la mitad o dos malas seguidas», 1 de cada 11.

- **a) Por debajo del 60 % de una cosecha normal. «Dos malas seguidas» no cambia la clase de cosecha: actúa a través de las reservas agotadas, que es lo que de verdad mata ★.**
- b) La de `crisis-demograficas.md`: menos de la mitad, o dos años seguidos por debajo del 80 %.
- c) Sin clases: el hambre sale solo de la comida que queda en cada casa (opción b de la ronda 5, pregunta 3).

## Lagunas y preguntas abiertas

- **Series locales** (tarea para el PC del director, porque MeteoGalicia y AEMET estaban bloqueados desde la nube): totales mensuales y anuales de Santiago Aeropuerto (AEMET 1428) y de las estaciones de MeteoGalicia más cercanas al valle del Umia, para calcular la desviación típica de la lluvia por estación, los percentiles de cada ventana, la autocorrelación entre años y las fechas de la última helada en Cuntis. Con eso se sustituyen los valores marcados como reconstrucción en la tabla del generador.
- **Leer en texto completo:** García et al. (2005, *Atmósfera* 18(1), NAO y lluvia en Galicia), Gómez-Gesteira et al. (2011, *Climate Research* 48: 109–144), deCastro et al. (2025, *Climate of the Past* 21: 593–607), Bernárdez et al. (2008, *Journal of Marine Systems* 72: 366–382), Olsen et al. (2012) y Sigl et al. (2015). También el estudio de la serie de Ourense en *Minius* y el documento GAIA del SPI de Santiago.
- **Rogativas de Pontevedra** (Fernández Cortizo 2005, citado en Fernández Cortizo 2016: 18 y 24), más cerca de Cuntis que Santiago: el artículo de 2016 ya adelanta algunas cifras (§4), pero la serie completa de 1586–1783 daría la frecuencia de años lluviosos de las Rías Baixas. No se ha localizado el texto.
- **Rodrigo (2007)**, «El clima de Andalucía a través de los registros históricos»: es de donde Fernández Cortizo toma las citas de 1677 (mijos y granizadas); hay que ver de qué archivo salen.
- **Diezmos con volumen de grano**, no solo con el valor del remate, para medir la caída real de la cosecha: Pérez García (1979, Lanzada, remates de 1568–1805, citado en Fernández Cortizo 2016: 16) y las monografías de `crisis-demograficas.md`.
- **Agronomía de los cultivos antiguos:** pérdidas por lluvia en la siega de trigos vestidos frente a desnudos (no se ha encontrado ningún estudio), tolerancia del panizo a la sequía y a la helada, y ensayos de cultivo experimental (Butser, Reynolds) con datos año a año.
- **Proporción de cada cultivo en un castro:** ninguna fuente comprobada la da; la mezcla de la cuenta es reconstrucción.
- **Tormentas y granizo:** sin frecuencia comprobada en el interior de Pontevedra.
- **Anales irlandeses y análogos atlánticos sin ciudades** (`crisis-demograficas.md`, «Lagunas»): darían frecuencias de años malos con menos sesgo moderno.

## Fuentes

**Leídas en esta sesión** (páginas vistas):
- Fernández Cortizo, C. (2016). «La pequeña edad de hielo en Galicia: estado de la cuestión y estudio histórico». *Obradoiro de Historia Moderna* 25: 9–39. doi:10.15304/ohm.25.3710. https://revistas.usc.gal/index.php/ohm/article/view/3710/3964 (pp. 9–34). Identificador propuesto: `fernandez_cortizo_2016`.
- Vilatte, C. A.; Ruiz Nogueira, B. (2008). «Régimen y riesgo agroclimático de heladas en Lugo, provincia de Lugo, Galicia, España». *Recursos Rurais* 1(4): 13–18. https://revistas.usc.gal/index.php/rr/article/view/5309/5733 (entero). `vilatte_ruiz_2008`.
- Rodríguez Guitián, M. A.; Ramil-Rego, P. (2007). «Clasificaciones climáticas aplicadas a Galicia: revisión desde una perspectiva biogeográfica». *Recursos Rurais* 1(3): 31–53. https://revistas.usc.gal/index.php/rr/article/view/5318/5730 (pp. 31–34 y 36–40). `rodriguez_guitian_ramil_2007`.
- Seabra, L.; Tereso, J. P.; Bettencourt, A. M. S.; Dinis, A. (2018). «Crop diversity and storage structures in the settlement of Crastoeiro (Northwest Iberia): new approaches». *Trabajos de Prehistoria* 75(2): 361–378. doi:10.3989/tp.2018.12221. https://tp.revistas.csic.es/index.php/tp/article/download/788/812/868 (pp. 371–375 en esta sesión; ya en la biblia como `seabra_2018`).

- McConnell, J. R. et al. (2020). «Extreme climate after massive eruption of Alaska's Okmok volcano in 43 BCE and effects on the late Roman Republic and Ptolemaic Kingdom». *PNAS* 117: 15443–15449 (texto completo, leído el 19-12-2026 desde el PC; `docs/informes/pc-fuentes-2026-12-19.md`). [Título según la revista, SIN VERIFICAR palabra por palabra.]

**Solo resumen:**
- Campbell, B. M. S.; Ó Gráda, C. (2011). «Harvest Shortfalls, Grain Prices, and Famines in Preindustrial England». *The Journal of Economic History* 71(4): 859–886. doi:10.1017/S0022050711002178 (resumen en Cambridge Core).

**Vistas a través de la Wikipedia** (consultadas el 11-12-2026; las obras citadas en ellas no se han leído):
- «Clima de Galicia» (es), que cita un documento de MeteoGalicia.
- «Proso millet» (Hanna, Baltensperger y Seetharam 2004; Graybosch y Baltensperger 2009), «Spelt», «Vicia faba» (Etemadi et al. 2019, *Horticultural Plant Journal* 5(4): 170–182), «Pea», «Barley» y «Lodging (agriculture)» (Berry 2018).
- «Okmok Caldera» (McConnell et al. 2020; su cifra de 1–4 °C queda sustituida por la del artículo) y «Mike Baillie».

**Vistas solo en resultados del buscador** **[SIN VERIFICAR]**:
- Bernárdez, P. et al. (2008). «Late Holocene history of the rainfall in the NW Iberian peninsula — Evidence from a marine record». *Journal of Marine Systems* 72: 366–382. doi:10.1016/j.jmarsys.2007.03.009 (la referencia sí está cotejada en la bibliografía de Fernández Cortizo 2016: 33).
- deCastro, M. et al. (2025). «Assessing the most severe subsistence crisis of the 18th century in the northwest of the Iberian Peninsula: a climatological perspective». *Climate of the Past* 21: 593–607. doi:10.5194/cp-21-593-2025.
- García, J. A. et al. (2005). «North Atlantic Oscillation (NAO) and precipitation in Galicia (Spain)». *Atmósfera* 18(1) [páginas y autores completos SIN VERIFICAR].
- Gómez-Gesteira, M. et al. (2011). «The state of climate in NW Iberia». *Climate Research* 48: 109–144. doi:10.3354/cr00967.
- Taboada, J. J.; Lorenzo, M. N.: resúmenes EGU 2006 (EGU06-J-00892) y EGU 2007 (EGU2007-J-02382 y J-02164); y el estudio de la USC «Estudio de la variabilidad de la precipitación en Galicia y su relación con patrones de teleconexión» (https://investigacion.usc.es/documentos/6452a286f66519730b1b44f9).
- Xunta de Galicia, documento GAIA «Resultado 3a» (SPI de Santiago 1906–2007): https://gaia.xunta.gal/sites/default/files/documentos/2025-09/Resultado_3a.pdf ; notas de prensa sobre 2021 y 2024 (xunta.gal).
- AEMET (2017). «Características de la precipitación en Galicia» (blog): https://aemetblog.es/2017/02/15/caracteristicas-de-la-precipitacion-en-galicia/
- Estudio de la serie pluviométrica de Ourense (1952–1991), *Minius*: https://revistas.uvigo.es/index.php/mns/article/download/2869/2659/5716 [autoría y título SIN VERIFICAR].
- Olsen, J.; Anderson, N. J.; Knudsen, M. F. (2012). «Variability of the North Atlantic Oscillation over the past 5,200 years». *Nature Geoscience* 5: 808–812. doi:10.1038/ngeo1589.
- Sigl, M. et al. (2015). «Timing and climate forcing of volcanic eruptions for the past 2,500 years». *Nature* 523: 543–549. doi:10.1038/nature14565.
- Marston, J. M. (2011). «Archaeological markers of agricultural risk management». *Journal of Anthropological Archaeology* 30(2): 190–205.
- Setter, T. L.; Waters, I. (2003). Revisión sobre la tolerancia al encharcamiento del trigo, la cebada y la avena. *Plant and Soil*. doi:10.1023/A:1024573305997 [título exacto, volumen y páginas SIN VERIFICAR]; cifras de cebada encharcada tomadas de un artículo que la cita.
- Encamado: Alberta Agriculture, «Lodging of Cereal Crops»; Farmers Weekly; revisiones que citan a Berry, P. M. et al. (2004), «Understanding and reducing lodging in cereals», *Advances in Agronomy*.
- Germinación en la espiga: Virginia Tech, publicación de extensión 424-060; Montana State University, MontGuide MT202403AG.

**Documentos de la biblia en los que se apoya:** `../paleoambiente.md`, `crisis-demograficas.md` (Martín García 2001, Saavedra 2018 y Dubert 1996, con su nivel de lectura), `economia-dieta-y-calendario.md` y `../castros/castrolandin.md`.
