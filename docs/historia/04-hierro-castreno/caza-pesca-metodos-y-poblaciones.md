# Edad del Hierro del Noroeste · Caza y pesca: métodos, maestría y poblaciones de la fauna salvaje

> **Ámbito:** comunidad castreña del Hierro II hacia el **300 a. C.**, con el foco en **Castrolandín** (Cuntis, valle del Umia; `../castros/castrolandin.md`).
>
> **Complementa, sin repetirlo,** a `caza-pesca-recoleccion-y-fauna.md`, que se da por leído: especies, peso de la caza en la dieta, La Campa Torres, Cellagú, Santa Trega, Cantodorxo, el salto de Segade, recolección y conservación. Aquí se tratan cuatro cosas que pide el ADR 0009:
> - los **métodos** de caza y pesca;
> - la **maestría** de cazadores y pescadores;
> - la **dinámica de las poblaciones** salvajes bajo la caza;
> - **cómo se estima** un recurso.
>
> **Nota de verificación (11-12-2026).**
> - En la primera redacción **no se pudo leer ningún texto completo.** La descarga directa falló porque la nube no resuelve `www.unm.edu`, `www.gurven.anth.ucsb.edu` ni `pmc.ncbi.nlm.nih.gov`, y, siguiendo las normas del entorno, no se probaron más sitios. Todo lo nuevo salió de **extractos del buscador** (resúmenes y frases de las fuentes).
> - En la **revisión del mismo día** (sección final) se cotejó en texto completo el latín de **Plinio XIX 10** (Perseus). Lo demás que se añadió sigue saliendo de extractos: Viveen et al. (2014) y Sanjurjo-Sánchez et al. (2020) sobre las pesqueiras, Hames (2007) y los datos bibliográficos de Harley et al. (2001), Bieber y Ruf (2005), *Raptor and Human* y Günther et al. (2025). No resolvieron en la nube `research.utwente.nl` ni `doi.org`; `ruc.udc.es` se abre, pero sin contenido legible.
> - Cada dato nuevo lleva la marca **(extracto)**. Regla de uso:
>   - lo histórico o arqueológico visto solo en extracto es **[SIN VERIFICAR]** y no pasa al códice hasta cotejarlo;
>   - las cifras de ecología actual (densidades, crecimiento, cupos de caza) solo valen como **orden de magnitud** para proponer valores de equilibrio marcados como [RECONSTRUCCIÓN]. Antes de pasar a `data/` hay que cotejarlas en el PDF (lista en «Lagunas»).
> - Lo ya comprobado en texto completo en otros documentos de la biblia se cita remitiendo a ellos.

## Resumen

- **Caza: casi todo es reconstrucción.**
  - Solo dos cosas tienen algo de base en el Noroeste del Hierro: la **lanza o jabalina**, que llevan las estatuas de guerreros (de cronología discutida) y que Estrabón (III 3, 6) describe entre los **lusitanos**, y los **perros** (La Campa Torres, Cellagú).
  - Las batidas con perros, los lazos, los hoyos, las redes y la caza menor son analogía etnográfica. La única mención antigua de **redes de caza** en el Noroeste que conocemos es de época romana: el lino «zoélico» de Gallaecia que cita Plinio (XIX 10).
  - No hemos encontrado **puntas de flecha** prerromanas en castros. Las documentadas en Galicia son las de sílex de las mámoas neolíticas, y en el mundo ibérico el arco es casi inexistente (Quesada Sanz 1989, extracto).
  - La **honda** sigue sin verificar.
  - La **cetrería** es anacrónica: llega a Europa occidental en la Antigüedad tardía.
- **Pesca: pocas pruebas y casi todas de la costa o de época romana.**
  - Los anzuelos de Santa Trega son de la fase romanizada; para el 300 a. C. son reconstrucción.
  - En la cuenca del Miño hay anzuelos y pesas entre el s. IV a. C. y el IV d. C. (Casal Fernández 2023, extracto); las pesas de plomo son de época romana.
  - Los únicos restos de peces de río estudiados en Galicia salen de **Lucus Augusti**, ya romana (extracto).
  - Nasas, redes, fisgas y pesca a mano son reconstrucción. Las **pesqueiras** del Miño bajo se fechan por luminiscencia desde poco después del 700 d. C.: no llegan a época romana (Viveen et al. 2014, resumen).
- **Maestría.** En los cazadores actuales estudiados, el rendimiento sube hasta muy tarde, mucho después del máximo de fuerza:
  - de media, el máximo llega hacia los **33 años** (Koster et al. 2020: más de 1800 cazadores de 40 lugares; el resumen da entre 30 y 35 años);
  - la habilidad se mantiene alta casi toda la vida adulta.

  Hay base para que la experiencia pese más en las presas difíciles. Que dé «piezas mayores» es una reconstrucción razonable, no un dato.
- **Poblaciones.** Se propone un modelo **θ-logístico** por especie y zona: la población crece deprisa cuando hay pocos animales y frena sobre todo cerca de la capacidad de carga (K), donde nacimientos y muertes se igualan (§4.1).
  - Partos en su estación; K según el monte de la zona y, en el jabalí, la bellota del año; el lobo, dentro del crecimiento y de K.
  - Capturas según el esfuerzo y la abundancia, con hiperestabilidad: las capturas bajan menos que la población.

  Densidades de partida, por km² de monte: **ciervo 1,5, corzo 2 y jabalí 2,5**, por debajo de K porque el valle ya se caza. El ciervo es el más frágil (crece despacio) y el jabalí el más resistente. Cupo prudente: el **11 %** de la población al año en el ciervo, el **15 %** en el corzo y el **20 %** en el jabalí.
- **Presión de caza.** Con unas 40 personas y la caza entre el 3 y el 10 % de la carne, Castrolandín necesitaría **de 1 a 3,5 ciervos al año**, o su equivalente en corzos y jabalíes (§4.8).
  - Es menos que el rendimiento prudente de los ~11 km² a 45 minutos a pie: unas 300 000–440 000 kcal al año.
  - El ciervo, sin embargo, se agota cerca del castro en una década si se le piden más de 3 piezas al año.
- **Estimación.** Los cazadores juzgan la abundancia por rastros, avistamientos y capturas por esfuerzo (CPUE).
  - Los rastros revelan especies cazadas que los avistamientos no ven, y al revés con las poco cazadas.
  - La CPUE puede seguir alta mientras la población baja (**hiperestabilidad**).

  Es la base de la «estimación» que ve el jugador.

## Parámetros para la simulación

Todo valor de esta sección es **[RECONSTRUCCIÓN]** o **equilibrio**, salvo que se diga otra cosa. Las fuentes dan el orden de magnitud. «Cálculo propio» es aritmética del estudio sobre esas fuentes, hecha a mano.

### Modelo de poblaciones

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Ecuación anual por especie y zona | N' = N + r·N·(1 − (N/K)^θ) − capturas ± migración | — | [RECONSTRUCCIÓN] (modelo θ-logístico) | §4.1. El crecimiento neto se aplica una vez al año, en la estación de partos; las capturas y la migración, a lo largo del año. |
| r (crecimiento con muy poca densidad) | r = ln λmax: ciervo 0,22; corzo 0,30; jabalí 0,41 | según λmax | Cálculo | λmax de cada especie, en la tabla siguiente. |
| θ (cuándo se nota la falta de sitio) | 2 | 1,5–3 | Equilibrio, con base cualitativa | Con θ = 2 el rendimiento máximo se da con la población al 58 % de K, cerca del 60 % de Robinson y Redford (§4.1). El modelo es estable si r·θ < 2. |
| Unidad de las densidades y de K | animales por km² de **monte** (bosque, matorral y pasto sin cultivar); campos y castro cuentan 0 | — | Equilibrio | Castrolandín: unos **10,5 km² de monte** en los 11 km² a 45 minutos. Cálculo propio: 0,7–1 ha de labor por persona (`economia-dieta-y-calendario.md`) × 40 personas ≈ 0,3–0,4 km² de campos. |
| Caída natural máxima en un año | 40 % (N' ≥ 0,6·N) | 30–50 % | Equilibrio | Salvaguarda: si N supera mucho a K (tras un incendio que reduce el monte o varios años de bellota), la ecuación sola puede dar cifras negativas. |
| Nacimientos por animal de la población (b), solo para mostrar los partos | ciervo 0,28; corzo 0,6; jabalí 1,2 | ±30 % | Cálculo propio | Ciervo: un 40 % de ciervas adultas × 0,7 crías a baja densidad. Corzo: 40 % × 1,5. Jabalí: 50 % de hembras × 0,6 que crían × 4 crías. Las muertes naturales salen de restar (§4.1). |
| Migración entre zonas vecinas | 5 % de la población al año, hacia donde hay menos animales respecto a K | 0–15 % | Equilibrio | Necesaria para que la caza vacíe primero el entorno del castro y la fauna vuelva desde fuera (§4.1). |

### Presas de caza mayor

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Densidad de partida del **ciervo** | 1,5 /km² de monte (0,5 K) | 0,5–2,3 | [RECONSTRUCCIÓN] | Reserva de Riaño (montaña cantábrica): de 0,15 a 2,3 ciervos/100 ha en las últimas décadas (*Ecología* 17, 2003: 199–206; extracto). A comienzos del s. XX, menos de 1/km² en la península (extracto). Se toma un valor de la mitad alta de ese rango, no su techo, y por debajo de K porque Alto do Castro y otros castros ya cazan en el valle. Las fincas cercadas del centro-sur, con más de 30/km² (Carpio et al. 2021, extracto), no sirven de analogía. |
| Capacidad de carga (K) del **ciervo** | 3 /km² de monte | 1,5–6 | Equilibrio | Sin base directa. Algo por encima del techo de Riaño, que es montaña con inviernos duros y caza; no más alta porque el fuego y el pastoreo abren el monte (`../paleoambiente.md` §2). |
| Partos del **ciervo** cerca de K | 0,55 crías por cierva y año | 0,45–0,65 | [RECONSTRUCCIÓN] con datos actuales | 0,48–0,63 crías por hembra en dos poblaciones cazadas del centro-sur peninsular (Carpio et al. 2021, extracto). Las ciervas más jóvenes son mucho menos fértiles (17 % en ciervas de granja; extracto). Son valores de poblaciones **cercanas a K**: sirven para comprobar que el modelo da un crecimiento ≈ ×1 cerca de K, no para calcular λmax. |
| Crías del **ciervo** que llegan al año, cerca de K | 0,25 por cierva | 0,15–0,35 | [RECONSTRUCCIÓN] con datos actuales | Reclutamiento de 0,16 y 0,34 (Carpio et al. 2021, extracto). Con un 40 % de ciervas adultas y un 8 % de mortalidad adulta dan ×0,98–1,06: coherente con λ ≈ 1 en K (cálculo propio). |
| Crecimiento anual máximo del **ciervo** (λmax, sin caza y con poca densidad) | ×1,25 (r = 0,22) | ×1,1–1,35 | [RECONSTRUCCIÓN] (cálculo propio) | Con densidad baja: 0,6–0,8 crías por cierva, entre el 80 y el 90 % de ellas vivas al año (supuesto sin cifra comprobada) y un 5 % de mortalidad adulta dan ×1,2–1,3. Forsyth et al. (2010) recopilan siete estimaciones publicadas de rm de ciervo, pero no se han podido leer. |
| Densidad de partida del **corzo** | 2 /km² de monte (0,5 K) | 0,7–4 | [RECONSTRUCCIÓN] | Riaño: de 0,7 a 2,3/100 ha (*Ecología* 17, 2003; extracto), la única referencia atlántico-cantábrica vista; se toma un valor dentro de ese rango. Bosques europeos: unos 2–20/km² en los estudios que se citan, con extremos de 4,5–73,5 en una revisión de 14 países (*Mammal Research*, 2017, doi:10.1007/s13364-017-0348-7; extracto, autores sin comprobar). Hoy abunda más en el este de Galicia que en el oeste (informe sobre el lobo del MITECO; extracto); Cuntis está en el oeste. |
| Capacidad de carga del **corzo** | 4 /km² de monte | 2–8 | Equilibrio | Por encima de Riaño porque el corzo aprovecha los bordes del bosque y los claros de un paisaje con campos (`caza-pesca-recoleccion-y-fauna.md` §6); muy por debajo de los máximos europeos. |
| Crías por hembra de **corzo** | 1,5 | 1,0–2,0 | [RECONSTRUCCIÓN] con datos actuales | En Europa, de 1,0 a 2,4 embriones por hembra; las poblaciones del sur (Italia, España) tienen camadas más pequeñas (extracto). |
| λmax del **corzo** | ×1,35 (r = 0,30) | ×1,2–1,5 | [RECONSTRUCCIÓN] (cálculo propio) | Partos de la fila anterior, madurez a los 1–2 años y mortalidad de crías alta (sin cifra comprobada). |
| Densidad de partida del **jabalí** | 2,5 /km² de monte (0,6 K) | 0,5–5 | [RECONSTRUCCIÓN] | Galicia hoy: 2,77/km² (estimación de la Xunta de 2026 citada por una fuente secundaria; la nota oficial solo da unas 19 000 capturas en 2024–2025; extracto, [SIN VERIFICAR]). Hoy hay más jabalíes que nunca en Europa (Massei et al. 2015, extracto), así que para el 300 a. C. se baja algo. |
| Capacidad de carga del **jabalí** | 4 /km² de monte en años normales; ×1,5 en años de mucha bellota | 1–8 | Equilibrio | El crecimiento del jabalí depende de la cosecha de bellota (Bieber y Ruf 2005, citados por otros trabajos; extracto). |
| Crías por camada del **jabalí** | 4 | 3–6 | [RECONSTRUCCIÓN] con datos actuales | Península: 3,58 en Extremadura y 5,01 en humedales y cultivos (máximo ibérico conocido); unas 3 en el sur (extracto). En Europa, 4–6 (Wikipedia en inglés, en `caza-pesca-recoleccion-y-fauna.md`). Valor unificado con ese documento. |
| Hembras de **jabalí** que crían cada año | 0,6 de las hembras de más de un año | 0,3–0,9; más en años de bellota | Equilibrio, con base cualitativa | Es lo que más varía de un año a otro, más que en otros ungulados de su tamaño, y lo que más mueve su población (Servanty et al. 2011, extracto). Con mucha bellota crían más jóvenes y primalas (Servanty et al. 2009, citados por otros trabajos; extracto). **Sin cifra comprobada.** |
| λmax del **jabalí** | ×1,5 (r = 0,41) | ×1,24–2,0 | [RECONSTRUCCIÓN] con datos actuales | λ asintótica de 1,242 con caza ligera y de 1,115 con caza intensa (Servanty et al. 2011, Francia; extracto). Modelo de matrices sueco: 1,48 (tesis de la SLU; extracto). Con λ = 1,24 (r = 0,22), los cupos bajan casi a la mitad (§4.4). |
| **Cupo prudente** (fracción de la población que se caza al año) | ciervo 11 %, corzo 15 %, jabalí 20 % (11 % con λ = 1,24) | — | [RECONSTRUCCIÓN] (cálculo con el modelo) | h = r/2. La población se estabiliza en 0,71 K y rinde el 92 % del máximo, con margen para los errores de estimación y los malos años (§4.1). |
| Rendimiento máximo sostenible (RMS) | ciervo 15 %, corzo 20 %, jabalí 27 % (14 %) de la población, con esta en 0,58 K | — | Cálculo | h = r·θ/(θ+1). Techo teórico: cazar más da menos carne a la larga. |
| Caza que agota la población | ciervo ≥ 22 %, corzo ≥ 30 %, jabalí ≥ 41 % (≥ 22 %) al año | — | Cálculo | Si h ≥ r durante años, la especie desaparece de la zona salvo que llegue fauna de fuera. |
| Cupos de la gestión cinegética actual (solo como referencia) | ciervo: 20 % (guía británica) y 30–34 % (fincas del centro-sur). Corzo: 30 % (guía británica) o 15–25 % (Forestry Commission). Jabalí: la caza recreativa no frena su aumento | — | Referencia; **no son sostenibles** con los λ propuestos aquí | The Deer Initiative 2023; Carpio et al. 2021 (que solo funciona con densidades cercanas a K); Forestry Commission, Bulletin 105, 1992; Massei et al. 2015 (extractos). Mantienen poblaciones actuales que crecen más deprisa (sin lobo, con cultivos y a veces con alimento suplementario) o buscan reducirlas [RECONSTRUCCIÓN]. Con el λ del ciervo de esta tabla, cazar el 20 % cada año lo deja en un tercio de K. |
| Muertes naturales (incluido el lobo) | no es un parámetro: nacimientos − crecimiento neto | — | Cálculo | El lobo está dentro de r y de K (§4.6). Sustituye a las mortalidades fijas de la versión anterior. |
| Partos y celo | Corzo: partos en mayo–junio. Jabalí: partos en marzo–mayo. Ciervo: celo a finales del verano y en otoño; partos a finales de la primavera | — | [RECONSTRUCCIÓN] con biología actual | `caza-pesca-recoleccion-y-fauna.md` (celo y partos). Los partos del ciervo, por cotejar. |

### Peces del río de casa (Gallo y Umia) y del curso bajo

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Densidad de **trucha común** (todas las edades) | 20 por 100 m² de agua | 10–40 | [RECONSTRUCCIÓN] con datos actuales | Asturias: 0,19 por m² de media en verano en 20 estaciones (Martín Ventura 1988, citado en una monografía del MITECO; extracto). En una cuenca gallega, 3847 peces/ha, con un 68 % de trucha (estudio sin identificar; extracto). |
| Biomasa de trucha | 100 kg/ha | 50–150 | [RECONSTRUCCIÓN] | 127 kg/ha de toda la comunidad de peces en la cuenca gallega citada (extracto). En los ríos silíceos gallegos, la biomasa y la producción son mayores en los tramos sin pesca (Sánchez-Hernández et al. 2012, extracto). |
| Pesca sostenible de trucha | 15 % de la biomasa al año | 10–25 % | Equilibrio | Sin base comprobada. |
| Freza de la **trucha común** | noviembre–febrero (centro, noviembre–enero; febrero, la cola: ficha de *Salmo trutta* del inventario nacional, MITECO, leída entera desde el PC el 26-12-2026, un solo periodo de freza con agua a 5–10 °C, [CONSENSO]) | octubre–febrero (subida a los frezaderos desde octubre) | [RECONSTRUCCIÓN] con biología actual | Alonso, Gortázar y García de Jalón (2017), ficha de la Enciclopedia Virtual de los Vertebrados Españoles (MNCN-CSIC), p. 14, leída: se reproduce en otoño o invierno, antes cuanto más al norte y más alto; la fecha media en Asturias es febrero (García y Braña 1988, río Aller); en el Dulce, de mediados de noviembre a finales de diciembre. P. 24: en el Porma (León) sube a frezar de octubre a diciembre (García-Vega et al. 2017). La ficha del MITECO («noviembre a enero») solo se ha visto en el buscador. |
| Densidad de **anguila** en el Gallo, en Cuntis | 1 por 100 m² | 0,2–3 | [RECONSTRUCCIÓN]; fuente [SIN VERIFICAR] | Un informe de AZTI da 10,3 anguilas amarillas por 100 m², con un ámbito que parece vasco y de tramos cercanos al mar (extracto; la cifra no se ha encontrado en el informe). La densidad de la anguila baja con la distancia al mar y con los obstáculos. Cuntis está lejos del mar siguiendo el río (distancia por medir) y aguas arriba de la fervenza de Segade, que quizá frenaba la subida (`caza-pesca-recoleccion-y-fauna.md` §2.1): se baja un orden de magnitud, y más aún si Segade era difícil de pasar. |
| Temporada de la **lamprea** | enero–abril | diciembre–mayo | [RECONSTRUCCIÓN] con normativa actual | En el Ulla, pesqueira de Areas (Herbón) abierta del 16 de enero al 8 de abril de 2023; una orden de 1996 fijaba del 1 de enero al 15 de abril (normativa de la Xunta; extractos). |
| Temporada del **salmón** | remonte de febrero a julio; freza en invierno | — | [RECONSTRUCCIÓN] | En Asturias, las primeras entradas se ven a finales del invierno, en febrero y marzo (Principado de Asturias, ficha del salmón; extracto). Los meses de la freza en Galicia, [SIN VERIFICAR]. |
| Temporada del **reo** (trucha de mar) | la del salmón, mientras no se verifique | — | [SIN VERIFICAR] | Migradora del curso bajo, como el salmón (`caza-pesca-recoleccion-y-fauna.md` §2.1). El ADR 0009 no la nombra; se propone tratarla como el salmón. |
| Temporada del **sábalo** | abril–junio | — | [RECONSTRUCCIÓN] | `caza-pesca-recoleccion-y-fauna.md` §2.3. |
| Abundancia del salmón en el 300 a. C. frente a hoy | mucho mayor | — | [RECONSTRUCCIÓN] | Las poblaciones gallegas han caído más de un 80 % desde los años setenta (ADEGA; extracto). La Xunta propone cerrar su pesca en 2026 por la baja abundancia (extracto). No hay cifras antiguas. |
| Superficie del Gallo al alcance del castro | 1,5–2,5 ha de agua | por medir | Equilibrio | Unos 3–5 km de río a menos de 45 minutos × 5 m de anchura = 15 000–25 000 m², que se medirán en el MDT. El Gallo tiene unos 15 km de curso (`../castros/castrolandin.md`). |
| Energía del pescado de río por kg de pez entero | 800–1200 kcal | — | [SIN VERIFICAR] | Cálculo propio sin cotejar (parte comestible y valor energético). Solo para el orden de magnitud de §4.8. |

### Métodos de caza

El **rendimiento relativo** mide las capturas por persona y jornada, con el rececho con lanza = 1. Es una cifra de **equilibrio**, sin base cuantitativa. Las capturas de cada método siguen la fórmula de §4.1 (C = q·E·N^β). La lista de métodos del prototipo está pendiente del director (pregunta 1).

| Método | Presas | Estación | Personas | Rendimiento relativo | Riesgo de herida | Certeza | Base |
|---|---|---|---|---|---|---|---|
| Rececho o espera con lanza o jabalina | ciervo, corzo, jabalí | octubre–febrero; ocasional todo el año | 1–2 | 1,0 | medio (alto con jabalí herido) | Arma: [CONSENSO] en la iconografía, cronología [DEBATIDO]. Uso para cazar: [RECONSTRUCCIÓN] | §1.1 |
| Batida u ojeo con perros hacia una línea de lanzas | ciervo, jabalí; corzo | octubre–febrero, tras la cosecha | 6–15 y 2–6 perros | 1,3 de media, con más piezas grandes y más irregular | alto | Perros: [CONSENSO]. Batida: [RECONSTRUCCIÓN] | §1.2 |
| Redes tendidas con ojeo | corzo, liebre; ciervo joven | otoño–invierno | 4–10 | 1,2 | bajo | [RECONSTRUCCIÓN] por analogía clásica | §1.2. Exige mucha fibra. Plinio (XIX 10) cita en época romana el lino zoélico de Gallaecia, muy útil para redes de caza; el lino del Hierro está [SIN VERIFICAR] (`oficios-y-artesania.md`). |
| Hoyos en los pasos | jabalí, ciervo | todo el año | 3–6 para cavarlos; 1 para revisarlos | caro de hacer; luego, pasivo: 0,02 piezas por hoyo y mes con la presa en K (≈ 0,25 al año), × (N/K)^β | riesgo para el ganado y las personas | [RECONSTRUCCIÓN] | §1.2. **Topes:** un hoyo con pieza queda inútil hasta rehacerlo, y no más de 2 hoyos útiles por zona de 1 km² (los buenos pasos son pocos). Así, 10 hoyos dan unas 1,5–2,5 piezas al año entre jabalí y ciervo, del orden del cupo prudente del ciervo. |
| Lazos y cepos de cuerda | liebre, aves, corzo; crías de jabalí | todo el año, mejor en invierno | 1, también adolescentes | 0,4 en carne, con poco trabajo y pasivo | muy bajo | [RECONSTRUCCIÓN] | §1.2 |
| Honda | aves, liebre | todo el año, mientras se pastorea | 1 | 0,2 | muy bajo | [SIN VERIFICAR] | §1.1; pregunta 3 |
| Arco | — | — | — | — | — | [SIN VERIFICAR] en el Hierro del Noroeste; puntas de flecha en mámoas neolíticas, [CONSENSO] | §1.1; pregunta 2 |
| Cetrería | — | — | — | — | — | Anacrónica: [CONSENSO] | §1.3 |
| Recogida de astas mudadas (no es caza) | ciervo | final del invierno y primavera | 1 | — | ninguno | [RECONSTRUCCIÓN] | `caza-pesca-recoleccion-y-fauna.md` (astas en La Campa Torres) |

### Métodos de pesca

| Arte | Especies | Estación | Personas | Rendimiento relativo (anzuelo = 1) | Riesgo | Certeza | Base |
|---|---|---|---|---|---|---|---|
| Anzuelo y sedal (bronce o hueso) | trucha, anguila | primavera–otoño | 1, también niños | 1,0 | muy bajo | Santa Trega, fase romanizada: [CONSENSO]. Hacia el 300 a. C., en la costa y en el interior: [RECONSTRUCCIÓN] | §2.1 |
| Nasa de mimbre | anguila, lamprea, trucha | todo el año; lamprea en enero–abril | 1–2 | 1,5, pasiva y con revisión diaria | muy bajo | [RECONSTRUCCIÓN] | §2.2 |
| Red con pesas (de mano o de arrastre) | trucha, salmón, reo, sábalo, lamprea | según la especie | 2–4 | 2,0 | bajo-medio (crecidas, frío) | Pesas de piedra: [DEBATIDO]. Pesas de plomo: solo de época romana | §2.1 |
| Fisga o arpón | salmón, reo, lamprea, anguila | temporadas de remonte | 1–2 | 0,8 | medio (agua fría, resbalones) | [RECONSTRUCCIÓN] | §2.2 |
| Pesca a mano bajo las piedras | trucha | verano, con el río bajo | 1, también niños | 0,5 | bajo | [RECONSTRUCCIÓN] | §2.2 |
| Pesqueira (muro fijo de piedra con nasa o red) | lamprea, salmón, sábalo | temporadas de remonte | unas 10 para construirla; luego 1–2 | 3,0 en temporada | medio | Sin pruebas antes de c. 700 d. C. en el Miño bajo: [SIN VERIFICAR] (resumen de dos estudios que coinciden) | §2.2; pregunta 11 |

### Maestría

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Edad en que se empieza a acompañar a los cazadores | 12 años | 10–14 | Equilibrio | Sin base para el Noroeste. Aprendizaje general en `oficios-y-artesania.md` (Tabla 2). |
| Edad del máximo rendimiento de caza | 33 años | 25–45 | [RECONSTRUCCIÓN] por analogía etnográfica | Koster et al. (2020): unos 23 000 registros de más de 1800 cazadores en 40 lugares (resumen). Media de 33 años (el resumen dice «entre 30 y 35»), con un máximo poco marcado; por sociedades, de unos 24 (matsigenka, wola) a 45 (valley bisa); los ache, 37 (extracto). La forma de la curva está pendiente del director (pregunta 5). |
| Declive con la edad | lento: al menos el 89 % del máximo hasta pasados los 56 años | — | [RECONSTRUCCIÓN] por analogía etnográfica | En el modelo de Koster et al. (2020), el «cazador medio» no baja del 89 % de su habilidad máxima hasta pasados los 56 años (cifra que cotejó el revisor histórico). Que tenga ya ese 89 % a los 18 años está [SIN VERIFICAR]. Entre personas del mismo lugar varía más el ritmo de declive que el de subida (extracto). |
| Edad de la fuerza máxima | unos 24 años | — | [RECONSTRUCCIÓN] por analogía | Ache: los más fuertes rondan los 24 años, y el rendimiento de caza llega a su máximo mucho después (Walker et al. 2002; extracto). |
| Encuentros con presas (rastreo, conocer el terreno) | ×1 de novato a ×2 de maestro | ×1,5–3 | Equilibrio, con base cualitativa | Walker et al. (2002) separan la habilidad en encontrar la presa y matarla al encontrarla (extracto). |
| Probabilidad de cobrar la pieza al encontrarla | caza mayor: del 0,15 al 0,45; caza menor con lazo: del 0,4 al 0,6 | — | Equilibrio, con base cualitativa | Se esperaba que las tareas más difíciles alcanzaran su máximo más tarde (Gurven et al. 2006; extracto). Por eso la maestría pesa más en la caza mayor. |
| Sesgo hacia presas grandes | el maestro elige y logra más caza mayor | — | [RECONSTRUCCIÓN] | §3. Decidido por el director: más caza y piezas mayores (ADR 0009). |
| Irregularidad de la caza mayor | muchas salidas sin pieza | — | [RECONSTRUCCIÓN] por analogía débil | Los hadza cobran piezas grandes solo en el 1–3 % de los días de caza (Hawkes et al. 1991; Wood y Marlowe 2013; citados por Stibbard-Hawkes et al. 2018; extracto). Es otra ecología: sabana y arco con veneno. |
| Prestigio de cazador | sale de lo que se ve (piezas grandes, batidas dirigidas, carne regalada), no de la habilidad real | — | [RECONSTRUCCIÓN] por analogía débil | Stibbard-Hawkes et al. 2018 (extracto). Propuesta pendiente (pregunta 6). |
| Heridas **leves** por salida de caza mayor (cortes, torceduras, golpes; curan en días) | 1 % de novato a 0,3 % de maestro; ×3 con jabalí acorralado o herido | — | Equilibrio, sin base | Con unas 50 salidas por temporada: un novato tiene un 40 % de probabilidad de sufrir al menos una; un maestro, un 14 %. Pregunta 10. |
| Heridas **graves** por salida de caza mayor (cornada de jabalí, caída, fractura) | 0,1 % de novato a 0,03 % de maestro; ×3 con jabalí acorralado o herido | — | Equilibrio, sin base | Con unas 50 salidas por temporada: un 5 % para un novato y un 1,5 % para un maestro. Se curan o matan según el sistema de salud (`salud-medicina-y-curacion.md`). Pregunta 10. |
| Calidad del arma | según la maestría de quien la forja (lanza) o la trenza (red, nasa) | — | Diseño ya decidido | Visión y `oficios-y-artesania.md`. |

### Conocimiento estimado de un recurso

| Parámetro | Valor | Certeza | Base |
|---|---|---|---|
| Fuentes de información | avistamientos, rastros y capturas por esfuerzo (CPUE); además, lo que cuentan otros, si el director lo aprueba (pregunta 8) | [RECONSTRUCCIÓN] por analogía etnográfica | §5. La exploración, la experiencia y las capturas son decisión del director (ADR 0009). |
| Error de partida sin explorar | la cifra real puede ser la mitad o el doble | Equilibrio | — |
| Cómo baja el error | en proporción a 1/√(observaciones ponderadas); cada observación pesa más cuanto más experto es quien la hace | Equilibrio | Estadística elemental de muestreo |
| Rastros frente a avistamientos | los rastros detectan especies muy cazadas que no se dejan ver; a la inversa, detectan peor especies poco o nada cazadas | [RECONSTRUCCIÓN] | Fragoso et al. 2016 (extracto): 12 especies en cada sentido. |
| Capturas e hiperestabilidad | C = q·E·N^β por zona, con β = 0,6 (0,4–1): la CPUE baja menos que la población | Equilibrio, con base cualitativa | Harley et al. 2001 (extracto): la CPUE a menudo no es proporcional a la abundancia. Es la misma fórmula de §4.1. |
| Cambio detectable con los registros de los cazadores | una caída del 20 % de la CPUE | [RECONSTRUCCIÓN] por analogía | Rist et al. 2010 (extracto). Sale de un análisis de potencia (80 %, α = 0,05), no de algo observado en una temporada; cuántas temporadas hacen falta, sin comprobar. |

## 1. Métodos de caza

### 1.1 Lo que dice el registro del Noroeste

- **Lanza y jabalina.**
  - **[CONSENSO en la iconografía] / [DEBATIDO en la cronología]** Las estatuas de guerreros galaicos llevan lanza o jabalina, puñal y escudo pequeño (*caetra*). Su fecha se discute: de los ss. V–IV a. C. al cambio de era según los autores (`guerra-creencias-y-comercio.md` §1.2).
  - **[CONSENSO sobre el texto]** Estrabón (III 3, 6) da varias jabalinas a los **lusitanos**, y a algunos lanza con punta de bronce (cotejado en Loeb). **[DEBATIDO]** Se suele extender a los pueblos del norte, pero el texto habla de los lusitanos (`guerra-creencias-y-comercio.md` §1.1).
  - **[RECONSTRUCCIÓN]** Servirían también para cazar. No hay ningún contexto que lo pruebe en el Noroeste.
- **Perros. [CONSENSO]** Hay perros en La Campa Torres y en Cellagú, donde Adán Álvarez (2003, p. 106) cree probable que se usaran para cazar (`caza-pesca-recoleccion-y-fauna.md` §1.4).
- **Arco.** Se trata aquí de la caza indígena; los arqueros auxiliares del ejército romano son otra cosa y van con la guerra.
  - **[SIN VERIFICAR]** No hemos encontrado ninguna punta de flecha prerromana publicada en castros del Noroeste. Ni la biblia ni las búsquedas de esta sesión dan con ninguna; es ausencia de hallazgos, no una afirmación publicada.
  - **[DEBATIDO]** En el mundo ibérico, Quesada Sanz (1989) estudia las puntas, las imágenes y los textos desde las colonias fenicias hasta la conquista. Busca explicar la **«casi total ausencia del arco y las flechas en época ibérica»**, y su hipótesis es que se despreciaba como arma poco digna de guerreros aristócratas (resumen; extracto). Es una interpretación suya, y vale para el área ibérica, no para el Noroeste.
  - **[SIN VERIFICAR]** Las puntas de flecha que aparecen en castros cantábricos son de contextos de las guerras cántabras, es decir, romanas (extracto).
  - **Las puntas de flecha documentadas en Galicia son de otras épocas:**
    - **[CONSENSO]** puntas de flecha de sílex en los ajuares de las mámoas neolíticas (`../01-neolitico.md`);
    - **[DEBATIDO]** las puntas de Palmela del Calcolítico y el Bronce Inicial: Delibes las considera demasiado pesadas para flechas y las lee como puntas de jabalina o lanza ligera (`../02-calcolitico.md`);
    - **[SIN VERIFICAR]** puntas de flecha del Bronce del Noroeste: `../03-bronce.md` no las menciona.
  - **[RECONSTRUCCIÓN]** Su ausencia en el Hierro castreño no significa que nadie supiera hacer un arco, pero no hay base para darle un papel en la caza.
- **Honda. [SIN VERIFICAR]** Sigue sin referencia comprobada (`guerra-creencias-y-comercio.md`). Los glandes de plomo del Noroeste son sobre todo romanos. Los cantos rodados no se distinguen de los proyectiles sin un contexto claro.
  - **Por qué la falta de pruebas no pesa igual que en el arco [RECONSTRUCCIÓN].** La honda es de cuerda o de cuero, que no se conservan, y sus proyectiles serían cantos que no se reconocen fuera de un contexto claro: aunque se usara, lo esperable es no encontrarla. Las puntas de flecha de metal o de hueso, en cambio, sí se conservan y se reconocen (las hay en las mámoas y en los contextos romanos), y en los castros prerromanos no aparecen.
- **Iconografía de caza: sobre todo del Calcolítico y el Bronce.**
  - **[CONSENSO en los motivos] / [DEBATIDO en la cronología]** Los ciervos y las escenas de caza son motivos frecuentes en los petroglifos (`../03-bronce.md` §7.3), cuya fecha se discute (`../02-calcolitico.md` §9). Campo Lameiro, con la Laxe dos Carballos, es el municipio vecino de Cuntis.
  - **[SIN VERIFICAR]** Vilar Pedreira (2014) estudia las escenas de caza de los petroglifos gallegos y portugueses y concluye que se trata, «con moi poucas dúbidas», de la caza del ciervo (extracto).
  - **[SIN VERIFICAR]** Otro autor lee los trazos rectos clavados en el cuerpo de los animales como **azagayas, lanzas o flechas**, y en la Pedra das Cabras (Ribeira) se describe una figura humana con cánidos (extractos; obra sin identificar con seguridad).
  - **[RECONSTRUCCIÓN]** Muestran la caza del ciervo con armas arrojadizas y quizá con perros **más de mil años antes** de Castrolandín. **[DEBATIDO]** Hacia el Bronce Final y el Hierro los grabados al aire libre parecen perder su sentido (`../03-bronce.md` §7.3).
  - **[SIN VERIFICAR] La orfebrería castreña no se ha revisado.** Hay fragmentos figurados de diadema-cinturón de oro de la II Edad del Hierro en **Moñes** (Piloña, Asturias), con una iconografía discutida (Marco 1994; Schattner 2012; Alonso 2018, citados en extractos). El revisor histórico señala un estudio de Schattner de 2020 (*Madrider Mitteilungen* 56: 139–167) que no hemos localizado; el volumen 61 de esa revista es de 2020, así que el año o el volumen pueden estar mal. Hasta revisarlo, **no puede afirmarse que el Hierro carezca de iconografía de caza.**
- **Textos clásicos.**
  - **[CONSENSO sobre el texto]** Estrabón III 4, 15 habla de los «muchos ciervos» de Iberia (`caza-pesca-recoleccion-y-fauna.md` §6).
  - **[CONSENSO sobre el texto]** Plinio, *Historia natural* XIX 10 (libro XIX, cap. 2 en la edición latina de Perseus), cotejado: *«non dudum ex eadem Hispania zoelicum venit in Italiam plagis utilissimum. civitas ea Gallaeciae et oceano propinqua»*. Es decir: hace poco llegó a Italia, de la misma Hispania, el lino zoélico, muy útil para las *plagae*, las **redes de caza** («hunting-nets» en la traducción de Bostock y Riley, citada en `oficios-y-artesania.md` §7); Zoela es una ciudad de Gallaecia cercana al océano.
    - **Lectura.** Es un dato del s. I d. C., de época romana, sobre un lino que se exporta a Italia; no dice cómo cazaban los castreños ni prueba el lino del 300 a. C. Es la única referencia antigua a redes de caza en el Noroeste que conocemos.
    - **[SIN VERIFICAR]** Dónde estaban los zoelas: el propio Plinio (III 28) los cuenta entre los astures, y una fuente secundaria los sitúa entre Zamora y Trás-os-Montes, lejos del mar (extractos). Ver `oficios-y-artesania.md` §7 y `../pueblos-y-onomastica.md` §2.3.
  - **[SIN VERIFICAR]** En la descripción de la dieta de los montañeses (III 3, 7), tal como la resume la biblia, no aparece la caza. Hay que confirmarlo al releer el pasaje entero.
  - **[SIN VERIFICAR]** Estrabón cuenta que contra la plaga de conejos se usaban **hurones** de Libia, a los que se ponía bozal y se metía en las madrigueras (extracto de una traducción inglesa, sin número de pasaje). Si es III 2, 6, como parece, habla del sur y de las Baleares, no del Noroeste.

### 1.2 Método por método

- **Rececho y espera [RECONSTRUCCIÓN].** Una o dos personas siguen el rastro o esperan en pasos, bañas y comederos, y lanzan desde cerca.
  - Depende mucho del conocimiento del terreno y de las costumbres de cada especie, así que es el método donde más se nota la maestría.
  - El jabalí herido o acorralado es peligroso: no hay datos históricos de heridas, pero sus colmillos y su reacción al verse acorralado son bien conocidos.
- **Batidas con perros [RECONSTRUCCIÓN].**
  - Un grupo con perros espanta la caza hacia una línea de lanzas o hacia redes. Rinde más piezas grandes, pero exige mucha gente.
  - Encaja con la caza como actividad colectiva y de prestigio, sin pruebas para el Hierro (`caza-pesca-recoleccion-y-fauna.md` §1.4).
  - Arriano, en su *Cinegético* (h. 150 d. C.), describe a los celtas de la Galia cazando la liebre con lebreles que persiguen a la vista, a caballo y **sin redes**, más como competición que para matar (traducción inglesa de 1831 y resúmenes; extracto) [SIN VERIFICAR]. Es otra región y otra época, y en los castros el caballo es pequeño y raro, así que solo sirve como analogía lejana.
- **Redes y cercados [RECONSTRUCCIÓN].**
  - La caza con redes en las que los perros meten la presa es la de los tratados griegos, que Arriano contrapone a la celta (extracto).
  - En el Noroeste, la única mención es el lino zoélico de Plinio, de época romana (§1.1). Una red grande exige mucha fibra y mucho trabajo de cordelería.
- **Hoyos [RECONSTRUCCIÓN].**
  - Los **foxos do lobo** gallegos (pozos de 3–4 m según Xaquín Lorenzo, citado en una web; extracto) muestran que la trampa de hoyo es una técnica tradicional del país.
  - Su fecha es medieval o moderna y no está verificada [SIN VERIFICAR]. Solo sirven como analogía de técnica.
  - Para el juego necesitan topes (tabla de métodos): si no, unos pocos hoyos vacían el ciervo de la zona.
- **Lazos y cepos [RECONSTRUCCIÓN].** Es la técnica más barata y la que menos habilidad exige. Etnográficamente es la caza menor típica de jóvenes y de quien sale al monte por otros motivos.
- **Caza menor de aves y liebre [RECONSTRUCCIÓN].**
  - La liebre de Galicia es la **liebre ibérica** (*Lepus granatensis*), con una subespecie propia (*gallaecius*) (inventario del MITECO y fichas universitarias; extracto) [SIN VERIFICAR].
  - El **conejo** sigue fuera mientras no se verifique en el Noroeste (`caza-pesca-recoleccion-y-fauna.md`).

### 1.3 Cetrería: anacrónica

- **[CONSENSO]** La cetrería no está documentada en la Europa occidental del Hierro:
  - según las síntesis vistas, su origen se supone en la **estepa euroasiática**;
  - en época romana estaba extendida por Asia y había llegado al sur de los Balcanes;
  - las imágenes romanas de cetrería son del **s. IV d. C.**

  Fuentes: *Raptor and Human* (Gersmann y Grimm, eds., 2018), obra del ZBSA con un mapa del origen supuesto, y Prummel (1997) sobre cómo detectarla en los huesos (extractos).
- **Para el juego:** fuera en todas las épocas del juego.

## 2. Métodos de pesca

### 2.1 Lo que dice el registro

- **[CONSENSO]** Hay anzuelos en Santa Trega: cinco, analizados por Vázquez Varela et al., de la **fase romanizada** (s. I a. C. – mediados del s. I d. C.; `caza-pesca-recoleccion-y-fauna.md` §2.2 y §3). **[RECONSTRUCCIÓN]** Su uso hacia el 300 a. C., en la costa o en el interior.
- **[SIN VERIFICAR] Interior.** Casal Fernández (2023) estudia los anzuelos y las pesas de los castros y de los asentamientos romanos de la **cuenca del Miño** entre el s. IV a. C. y el IV d. C., y los relaciona con las artes a las que irían unidos (resumen; extracto). Según el revisor histórico, cita pesas de plomo en castros del Miño alto. En una nota de 2025 para el Museo Arqueolóxico de Ourense, la misma autora señala, según los extractos:
  - que en Galicia **solo se conocen dos conjuntos de peces asociados a la pesca de río**, los dos de **Lucus Augusti**, ya romana;
  - que en el castro de **Formigueiros** (Samos) hay **tres peces grabados** en un pavimento de pizarra, identificados como **salmónidos** y fechados en la primera mitad del s. I d. C.;
  - que en el castro de **Coto do Mosteiro** (O Carballiño, en la cuenca del Arenteiro–Avia, afluentes del Miño; no en el Miño alto) aparecieron pesas de plomo cilíndricas en un contexto de los ss. I a. C. – I d. C.;
  - que el plomo en la pesca se generaliza **tras la conquista** (según el revisor);
  - pero otro extracto de la misma nota dice que esas pesas faltan en el interior y aparecen en la costa, y que los únicos anzuelos del interior serían tres de bronce de Lucus Augusti.

  Los extractos se contradicen y hay que leer la nota y el artículo. **Para el juego:** pesas de plomo solo en época romana.
- **[DEBATIDO]** Los cantos con muescas que se interpretaban como pesas de red pueden ser de telar (`caza-pesca-recoleccion-y-fauna.md` §2.2).
- **[RECONSTRUCCIÓN] Conclusión.** La pesca de río en un castro de interior del 300 a. C. es verosímil, pero sus pruebas directas son tardías y casi todas romanas.

### 2.2 Las artes

- **Anzuelo [RECONSTRUCCIÓN para Castrolandín].** Es la técnica mejor documentada en la costa, aunque en época romanizada. El bronce es caro, así que el anzuelo de hueso es la alternativa barata (hay uno romano en Cellagú).
- **Nasa [RECONSTRUCCIÓN].** Trampa de mimbre que no se conserva. Es el arte etnográfico típico de la anguila y la lamprea, y apenas necesita vigilancia. Encaja con la cestería del castro.
- **Red [RECONSTRUCCIÓN].** Pide fibra, cordelería y pesas. Sirve para las especies de temporada (sábalo, salmón, reo, lamprea) en el curso bajo.
- **Fisga y arpón [RECONSTRUCCIÓN].** No hay restos. Lo plausible es una fisga de madera con puntas de hueso o de hierro.
- **Pesca a mano [RECONSTRUCCIÓN].** Truchas bajo las piedras con el río bajo; es cosa de niños y adolescentes.
- **Pesqueiras.** Son muros de piedra en el río que llevan los peces a una red o una nasa.
  - **[SIN VERIFICAR]** Las del Miño en Arbo se atribuyen a época romana en folletos turísticos; quedarían unas 200–400 (extractos).
  - **[SIN VERIFICAR] (resumen de dos estudios que coinciden) Datación por luminiscencia.** Viveen et al. (2014) fechan por luminiscencia ópticamente estimulada (OSL) unos 15 m de sedimentos del Miño bajo que se acumularon detrás de pesqueiras: un registro de unos **1300 años** cuyas fases más antiguas empiezan **poco después del 700 d. C.** Concluyen que las pesqueiras son varios siglos más antiguas que los documentos que las citan, pero **no llegan a la ocupación romana** (resumen). Sanjurjo-Sánchez et al. (2020) dan la misma cronología para ese depósito, de 814 ± 134 a 1837 ± 11 d. C. (resumen y registro).
  - **[SIN VERIFICAR]** Carrillo Boutureira (1999) documenta la pesca de río en Galicia en los ss. IX–XIII a través de los diplomas monásticos (resumen; extracto).
  - **[RECONSTRUCCIÓN] Conclusión.** No hay ninguna prueba prerromana ni romana. La única fecha física, en el Miño bajo, es altomedieval. No excluye presas pequeñas de piedra o de estacas en ríos menores, que no se han estudiado, pero no da base para ponerlas en el 300 a. C.

### 2.3 Temporadas y abundancias

- **Lamprea:** de enero a abril (tabla). La normativa actual solo la permite en unos pocos ríos porque las presas la han hecho desaparecer de la mayoría (ficha del MITECO; extracto). En el 300 a. C., sin presas, sería mucho más abundante [RECONSTRUCCIÓN].
- **Salmón y reo:** remonte desde finales del invierno (Asturias; extracto); los meses del reo, [SIN VERIFICAR]. La abundancia actual del salmón no sirve de referencia (tabla).
- **Trucha:** todo el año. La pesca baja la biomasa de los tramos explotados (Sánchez-Hernández et al. 2012, extracto), lo que justifica que su población reaccione a la pesca en el juego.
- **Anguila:** todo el año; en el Ulla se ha seguido durante 13 años su bajada al mar con una trampa fija (extracto). Los meses de esa bajada están [SIN VERIFICAR]. En Cuntis será escasa (tabla).
- **Umia y Segade:** sin novedades; ver `caza-pesca-recoleccion-y-fauna.md` §2.1. La decisión del director (ADR 0009) ya resuelve el diseño: trucha y anguila en casa; salmón, lamprea y sábalo con salidas al curso bajo. **Propuesta:** el reo, que el ADR no nombra, como el salmón.

## 3. Maestría

- **[RECONSTRUCCIÓN] por analogía etnográfica.**
  - En los ache de Paraguay, la fuerza llega a su máximo hacia los 24 años, pero el rendimiento de la caza lo alcanza **sorprendentemente tarde**, mucho después (Walker et al. 2002; resumen; extracto). En la síntesis de Koster et al. (2020), el máximo de los ache se sitúa hacia los 37 años (extracto).
  - Walker et al. separan dos componentes: **encontrar la presa** (rastreo, conocimiento del monte) y **matarla al encontrarla** (puntería, acercamiento, arma). Los analizan por especies.
- **[RECONSTRUCCIÓN]** Gurven et al. (2006) contrastan esa idea en los tsimane de Bolivia. El tamaño del cuerpo no basta para explicar la larga espera hasta el máximo rendimiento, y esperaban que las tareas más difíciles llegaran a su máximo más tarde (extractos).
- **[RECONSTRUCCIÓN]** La síntesis más amplia es la de Koster et al. (2020): unos 23 000 registros de caza de más de 1800 personas en 40 lugares.
  - De media, el máximo llega a los **33 años** (entre 30 y 35, según el resumen), con un pico poco marcado; la habilidad se mantiene alta casi toda la vida adulta.
  - Hay mucha variación entre sociedades y entre personas. Dentro de cada lugar, las personas se diferencian más por lo rápido que pierden la habilidad que por lo rápido que la ganan (extractos).
  - Ninguna de esas sociedades vive solo de la caza, lo que las acerca algo a un castro, que es agrícola.
- **[RECONSTRUCCIÓN] por analogía débil.**
  - En los hadza, las piezas grandes se cobran en muy pocos días de caza, del 1 al 3 %.
  - La fama de buen cazador refleja solo en parte la habilidad real: es «una señal con ruido» (Stibbard-Hawkes et al. 2018; extracto).
  - **Propuesta (pregunta 6):** que el prestigio de cazador no sea igual a su habilidad real.
- **«Más caza y piezas mayores»** (decidido, ADR 0009). Tiene apoyo parcial:
  - **[RECONSTRUCCIÓN con base]** la experiencia aumenta los encuentros y el éxito, y pesa más en las tareas difíciles;
  - **[RECONSTRUCCIÓN]** que lleve a presas mayores no es un dato medido, pero encaja: la caza mayor es la que más depende del rastreo, del acercamiento y de organizar a otros;
  - el tamaño de la pieza también depende de la suerte, del método (las batidas rinden más piezas grandes) y de lo que haya en el monte.

  La propuesta para el juego es que la maestría multiplique los encuentros y la probabilidad de cobrar la pieza, con más efecto en la caza mayor, y que el cazador experto **prefiera** presas grandes cuando las encuentra (tabla de maestría). La forma de la curva con la edad está pendiente (pregunta 5).
- **[RECONSTRUCCIÓN] Qué hace mejor un maestro:**
  - leer rastros y saber la edad de una huella;
  - conocer los pasos, las bañas y los comederos según la estación;
  - acercarse sin espantar;
  - elegir la pieza (no gastar esfuerzo en presas que no se pueden cobrar);
  - fabricar o encargar mejores armas y nasas;
  - organizar una batida y enseñar a los jóvenes.

## 4. Dinámica de poblaciones

### 4.1 Modelo propuesto

- **[RECONSTRUCCIÓN] Ecuación.** Por zona y especie, una vez al año, en la estación de partos:

  N' = N + r·N·(1 − (N/K)^θ) − capturas ± migración

  - **N** es la población de la zona y **K** su capacidad de carga, en animales por km² de monte (bosque, matorral y pasto sin cultivar) multiplicados por el monte de la zona; en el jabalí, K sube ×1,5 en los años de mucha bellota.
  - **r = ln λmax** es el crecimiento con muy poca densidad: ciervo 0,22, corzo 0,30 y jabalí 0,41. Con esta fórmula, el crecimiento a densidad muy baja es ×(1 + r), un poco por debajo de λmax (×1,22 en el ciervo frente a ×1,25): queda del lado prudente.
  - **θ = 2** hace que la falta de sitio frene poco hasta acercarse a K y mucho cerca de K («dependencia tardía»). Con θ = 1 sería la logística clásica, que frena desde el principio.
  - Sin caza, N tiende a K, donde nacimientos y muertes se igualan (crecimiento ×1). El lobo y las demás muertes naturales están dentro de r y de K (§4.6).
  - **Salvaguarda:** la caída natural de un año no pasa del 40 % (N' ≥ 0,6·N), porque, si N supera mucho a K (tras un incendio que reduce el monte o varios años seguidos de bellota), la ecuación sola puede dar cifras negativas.
  - **Estabilidad:** el modelo es estable si r·θ < 2. Con θ = 2 se cumple en las tres especies, incluso con el λmax más alto del rango del jabalí (×2,0: r·θ = 1,39).
- **Por qué cambia respecto a la primera versión [cálculo propio].** La primera versión frenaba solo los nacimientos con (1 − N/K) y dejaba fija la mortalidad. Así, sin caza, la población no iba a K sino a una fracción de ella (unos 0,2 K el ciervo y 0,4 K el corzo, según el revisor), y habría bajado sola desde la densidad de partida.
- **Partos y muertes en el juego (propuesta técnica).** Para mostrarlos por separado sin cambiar la cuenta:
  - nacimientos = b·N en la estación de partos (b en la tabla del modelo: ciervo 0,28, corzo 0,6, jabalí 1,2);
  - muertes naturales del año = nacimientos − crecimiento neto, repartidas a lo largo del año;
  - como b ≥ r en las tres especies, las muertes nunca salen negativas.
- **Comprobación sin caza [cálculo propio, hecho a mano].** Fracción de K al final de cada año, desde la densidad de partida:

  | Año | Ciervo (desde 0,50 K) | Corzo (desde 0,50 K) | Jabalí (desde 0,63 K) |
  |---|---|---|---|
  | 0 | 0,50 | 0,50 | 0,63 |
  | 1 | 0,58 | 0,61 | 0,78 |
  | 2 | 0,67 | 0,73 | 0,90 |
  | 3 | 0,75 | 0,83 | 0,97 |
  | 5 | 0,88 | 0,96 | 1,00 |
  | 10 | 0,99 | 1,00 | 1,00 |

  - La población sube sin pasarse y se queda en K. Lo que la hace oscilar alrededor de K es que K cambia de un año a otro (bellota, fuego, clima).
  - **Jabalí con bellota.** Desde K, un año de mucha bellota la sube a 1,23 veces el K normal; al año siguiente baja a 0,98 K y luego vuelve a 1,0 K. Con dos años seguidos de bellota llega a 1,39 K y luego cae a 0,86 K.
- **Capturas.** Por zona, especie y método:

  C = q·E·N^β

  - **E** es el esfuerzo (personas × jornadas); **q**, la capturabilidad, que depende del método y de la maestría; **β = 0,6** por defecto (0,4–1).
  - Con β < 1 las capturas bajan menos que la población: es la **hiperestabilidad**. Harley et al. (2001) contrastan en 297 series si la captura por esfuerzo es proporcional a la abundancia y, según los extractos, lo más probable es que no lo sea y siga alta mientras la abundancia baja. Se citan como base de β < 1, no de la proporcionalidad.
  - **Alternativa** si se simula por zonas (pregunta 4b): β más cerca de 1 dentro de cada zona, y que la hiperestabilidad del conjunto salga de que los cazadores eligen las zonas con más caza, como los piro (§5). Se decidirá en las pruebas.
  - Es la misma fórmula que usa la estimación (§5).
- **Migración:** una fracción se mueve hacia las zonas vecinas con menos animales respecto a su K.
- **Caza proporcional y cupos [cálculo propio].**
  - Si cada año se caza una fracción h de la población, esta se estabiliza en N = K·(1 − h/r)^(1/θ) y rinde h·N piezas al año.
  - **Rendimiento máximo sostenible (RMS):** h = r·θ/(θ + 1), es decir, 2r/3 con θ = 2. La población queda en 0,58 K. Es el techo teórico.
  - **Cupo prudente:** h = r/2. La población queda en 0,71 K y rinde el 92 % del RMS. Deja margen para los errores de estimación (el jugador no ve la cifra real) y para los malos años.
  - Si h ≥ r durante años, la especie desaparece de la zona salvo que llegue fauna de fuera.
- **[RECONSTRUCCIÓN] Comparación con Robinson y Redford (1991)**, un modelo muy usado en la caza de subsistencia tropical. Según los extractos:
  - toma la producción máxima con la población al 60 % de K;
  - de ella, solo una fracción cazable: el 60, el 40 o el 20 % según la **edad de la última reproducción** de la especie (menos de 5 años, de 5 a 10 o más de 10). Las edades de corzo y jabalí no se han comprobado; aquí se usa el 20 % en el ciervo y el 40 % en el corzo y el jabalí.

  Con θ = 2, nuestro modelo pone el RMS en 0,58 K, cerca de su 0,6 K. Se le critica que ignora la dependencia de la densidad y que puede **sobrestimar** lo sostenible (extractos); sus propios autores lo presentan como una guía aproximada. Aquí se usa solo como comparación prudente.
- **[SIN VERIFICAR]** Para el ciervo, la gestión ibérica con datos de 25 años sitúa el rendimiento máximo sostenible hacia la **mitad de K**, y la población crece menos con densidades altas (Carpio et al. 2021, extracto). θ = 2 pone ese máximo algo por encima (0,58 K).

### 4.2 Ciervo

- **[RECONSTRUCCIÓN]** Es la presa grande, la preferida de los expertos y la más lenta en recuperarse:
  - crías tardías y pocas (una por año, y no todas las hembras crían);
  - vida larga.

  Es la especie que primero se agotará alrededor del castro si se caza mucho.
- **[RECONSTRUCCIÓN] Cuentas para los 10,5 km² de monte de Castrolandín** (cálculo propio):
  - con 1,5/km² habría unos **16 ciervos** al alcance, y K serían unos 32;
  - **cupo prudente** (11 %): unos 1,8 ciervos el primer año; a la larga, con la población en 0,71 K (unos 22), unos **2,5 al año**;
  - **RMS:** unos 2,7 al año;
  - **Robinson y Redford:** (0,25 × 0,6 × 32) × 20 % ≈ **1 al año**.
- **[RECONSTRUCCIÓN] Agotamiento (cálculo a mano).** Si se le piden 3,4 ciervos al año fijos y no llega ninguno de fuera, la población baja cada vez más deprisa y desaparece de la zona en unos 12 años (comprobado con un guion el 11-12-2026; la cuenta a mano daba 10–11). Con 2 al año, se estabiliza hacia 0,8 K.

### 4.3 Corzo

- **[RECONSTRUCCIÓN]** Es más prolífico y más tolerante a los claros y a los bordes de los campos.
  - Con 2/km² habría unos **21 corzos** en 10,5 km² de monte, y K serían unos 42.
  - Cupo prudente (15 %): unos 3,2 el primer año y unos **4,5 al año** a la larga (con unos 30 corzos); RMS, unos 4,9; Robinson y Redford, (0,35 × 0,6 × 42) × 40 % ≈ 3,5.
  - Hoy es menos abundante en el oeste de Galicia que en el este (extracto).

### 4.4 Jabalí

- **[RECONSTRUCCIÓN]** Es muy prolífico y depende de la bellota: los años de mucha bellota disparan la cría (Bieber y Ruf 2005; Servanty et al. 2011; extractos).
  - Con 2,5/km², unos **26 jabalíes** en 10,5 km² de monte, y K serían unos 42 (63 en años de bellota).
  - Cupo prudente (20 %): unos 5,3 el primer año y unos **6 al año** a la larga; RMS, unos 6,6; Robinson y Redford, (0,5 × 0,6 × 42) × 40 % ≈ 5.
  - Con el λ de Servanty et al. (1,24), todo baja casi a la mitad: cupo prudente de 2,8 el primer año y 3,2 a la larga; RMS, 3,5.
  - Además daña los sembrados, lo que da a su caza un segundo motivo (`caza-pesca-recoleccion-y-fauna.md` §1.4).
  - Con caza intensa, las hembras crían antes y la población responde acelerando su ciclo de vida (Servanty et al. 2011; extracto). En el modelo ya está implícito: el crecimiento por animal es mayor cuanto más baja la densidad.
  - La proporción de hembras que crían cada año (tabla) es lo que más mueve su población; en el modelo se refleja en K × 1,5 en los años de bellota y, para mostrar los partos, en b.

### 4.5 Liebre, conejo y uro

- **Liebre [RECONSTRUCCIÓN]:** decisión del director (ADR 0009). No se han encontrado densidades gallegas; se propone una población alta que se recupera deprisa (equilibrio).
- **Conejo [SIN VERIFICAR]:** sigue fuera.
- **Uro [SIN VERIFICAR].**
  - Günther et al. (versión definitiva en *eLife*, 2025) dicen que el **testimonio más reciente de uro en la península** procede de un yacimiento de **época romana del País Vasco**, pero el dato no es suyo: lo toman de Altuna (2002) (Altuna 2002, citado por Günther et al.; extracto). No se ha visto la fecha exacta ni el nombre del yacimiento.
  - No hay restos gallegos de la Edad del Hierro (`../paleoambiente.md`).
  - **Propuesta:** sin uros en el valle del Umia hacia el 300 a. C., como mucho una rareza en las sierras del este, si el director lo quiere.

### 4.6 Depredadores

- **[SIN VERIFICAR] Lobo, datos actuales (extractos):**
  - de 2,97 a 4,38 lobos/100 km² en la provincia de Pontevedra (*Ecología* 18, 2004: 227–238);
  - unas **93 manadas reproductoras** en Galicia (censo de la Xunta de 2021–2022 y censo estatal de 2021–2024).
- **[SIN VERIFICAR] Dieta:** donde abundan los ungulados salvajes (este de Galicia), son el **70 %** de la dieta del lobo, y el corzo es una presa preferida. En el resto pesan más los caballos que viven en semilibertad en el monte (las **bestas**, que tienen dueño) y el vacuno (Lagos y Bárcena 2018; extracto). Donde no hay esos caballos, la dieta la domina el ganado (Janeiro-Otero et al. 2022; extracto).
- **[RECONSTRUCCIÓN] Para el juego:**
  - el lobo va dentro del crecimiento (r) y de la capacidad de carga (K) de ciervo, corzo y jabalí;
  - cuando la caza salvaje escasea, aumenta su presión sobre el ganado (ver el riesgo para el ganado en `caza-pesca-recoleccion-y-fauna.md`).

### 4.7 Peces

- **[RECONSTRUCCIÓN] Trucha.** Población logística por tramo de río, con un λ alto y una cría en invierno (meses [SIN VERIFICAR]).
  - En 1,5–2,5 ha de agua al alcance habría unas **3000–5000 truchas** de todas las edades y **150–250 kg** de biomasa. A un 15 % al año daría **unos 22–38 kg de pescado vivo al año**.
- **[RECONSTRUCCIÓN] Anguila.** Población que entra desde el mar (no cría en el río). Se repone sola si el curso bajo no se agota. En Cuntis, con 1 anguila por 100 m², habría unas 150–250 en el Gallo cercano: unos pocos kilos de pesca al año.
- **[RECONSTRUCCIÓN] Lamprea, salmón, reo y sábalo.** Carrera anual que llega del mar y no depende de la pesca del castro. La abundancia varía al azar cada año, y solo se pesca en el curso bajo y en su temporada.

### 4.8 Comprobación: demanda frente a rendimiento

Cálculo propio, todo **[RECONSTRUCCIÓN]**:

- **Demanda.**
  - Castrolandín, con 40 personas a 2200 kcal/día (`economia-dieta-y-calendario.md`), consume unos **32 millones de kcal al año**.
  - La carne es un 6,2 % (ganado y caza), unos 2 millones de kcal. La caza, entre el 3 y el 10 % de la carne, supone de **60 000 a 200 000 kcal al año**.
- **Oferta por pieza.** Con 0,5 kg de carne por kg de peso vivo y unas 1300 kcal por kg de carne magra (cifras [SIN VERIFICAR]):
  - una cierva de 90 kg rinde unas 58 000 kcal;
  - un corzo de 22 kg, unas 14 000;
  - un jabalí de 60 kg, unas 39 000.
- **Necesidad:** de **1 a 3,5 ciervos al año**, o de 4 a 14 corzos, o de 1,5 a 5 jabalíes.
- **Rendimiento de los 10,5 km² de monte a 45 minutos**, sumando las tres especies (§4.2–4.4):

  | Criterio | Piezas al año | kcal al año | Parte de la carne |
  |---|---|---|---|
  | Robinson y Redford | unas 9–10 | unas 300 000 | 15 % |
  | Cupo prudente del modelo (r/2), a la larga | unas 10–13 | unas 330 000–440 000 | 17–22 % |
  | RMS del modelo (techo) | unas 11–14 | unas 360 000–480 000 | 18–24 % |

  En cada fila, la cifra baja usa el λ de Servanty et al. para el jabalí (1,24) y la alta, el λ de la tabla (1,5). Sustituye al techo anterior de 630 000 kcal, que salía de cupos por encima del crecimiento del propio modelo.
- **Conclusión.**
  - La caza del ADR 0009 (3–10 % de la carne, 60 000–200 000 kcal) queda por debajo de la cifra más prudente, unas 300 000 kcal. Es sostenible en conjunto, sobre todo si el territorio no se comparte. Pero Alto do Castro caza en el mismo valle: hay un castro cada 13 km² en el Lérez (`../castros/castrolandin.md`).
  - Si la caza se centra en el **ciervo**, la parte alta de la demanda (3–3,5 ciervos al año) supera su RMS (2,7) y lo agota en una década alrededor del castro (§4.2). Es lo esperable: los cazadores amazónicos agotan primero las presas grandes y de cría lenta alrededor de la aldea (Alvard et al. 1997, primates grandes; extracto).
- **Aviso de calibración para la pesca.**
  - La biblia da a la pesca de río un **1 %** de la energía: unas 320 000 kcal, unos 270–400 kg de pez entero al año con 800–1200 kcal/kg ([SIN VERIFICAR]).
  - **Solo el Gallo cercano:** 22–38 kg de trucha, unas 18 000–45 000 kcal: el **0,06–0,14 %**. (Con la superficie de la primera versión, 2–3 ha y 30–45 kg, salía el 0,08–0,18 %.)
  - **Gallo, anguila y Umia:** la anguila añade muy poco. Si hubiera unos 3 km de Umia al alcance con unos 15 m de anchura (supuesto, por medir en el MDT), serían 4,5 ha y unos 65 kg de trucha al año, otro 0,15–0,25 %. En total, **0,2–0,4 %**.
  - **Con salidas de temporada al curso bajo:** unos 50–100 kg de lamprea, salmón, reo y sábalo por temporada (supuesto sin base) serían otro 0,15–0,4 %. En total, **0,4–0,8 %**.
  - El 1 % pide salidas frecuentes y abundantes (pregunta 12).

## 5. Cómo se conoce un recurso

- **[RECONSTRUCCIÓN] por analogía etnográfica. Qué miran los cazadores:**
  - **huellas, sendas, arañazos, bañas, nidos y excrementos:** muchas huellas indican abundancia y su ausencia, escasez (síntesis sobre el conocimiento cinegético, citada con Fragoso et al. 2016; extracto);
  - en el Noroeste serían, además, las hozaduras del jabalí, las escodaduras del corzo en los arbolillos, el descortezado y la berrea del ciervo en celo [RECONSTRUCCIÓN].
- **[RECONSTRUCCIÓN] Rastros frente a avistamientos.** En un territorio indígena de 48 000 km² en Guyana, con 32 especies analizadas (Fragoso et al. 2016; extracto):
  - los recorridos con avistamientos **no detectaron una** especie y **subestimaron otras 12 de las más cazadas** frente a los rastros. La causa es que los animales cazados se esconden: sin ver tapires junto a dos aldeas se habría concluido que estaban extinguidos, y sin embargo había rastros abundantes;
  - a la inversa, los rastros **subestimaron 12 especies poco o nada cazadas**.
  - **Para el juego:** quien sabe leer rastros estima mejor las especies muy cazadas; quien solo cuenta lo que ve las infravalora. Cada método tiene su sesgo.
- **[RECONSTRUCCIÓN] Captura por esfuerzo (CPUE).** Rist et al. (2010) compararon dos métodos locales (diarios de campamento y entrevistas semanales a los cazadores) con un método profesional durante 15 meses en Guinea Ecuatorial:
  - los resultados estaban **muy correlacionados**;
  - según un análisis de potencia (80 %, α = 0,05), los métodos locales podrían detectar una **caída del 20 %** en la CPUE (extracto). Es una estimación estadística, no algo observado en una temporada.

  En el juego, unos registros de caza suficientes bastan para notar una caída clara; cuántas temporadas hacen falta se fijará en el equilibrio.
- **[CONSENSO en la ecología de pesquerías] Hiperestabilidad.** La CPUE no siempre es proporcional a la abundancia. Puede seguir alta mientras la población baja, porque los cazadores se concentran en lo que queda (Harley et al. 2001, 297 series; extracto). En el modelo, C = q·E·N^β con β < 1 (§4.1).
  - **Para el juego:** la estimación basada solo en capturas **llega tarde** al agotamiento. Explorar y leer rastros corrige ese sesgo.
- **[RECONSTRUCCIÓN] Agotamiento alrededor de la aldea.**
  - Los piro (Perú) tenían el entorno de su aldea agotado y pasaban más tiempo en zonas más rentables. No evitaban las presas que encontraban por azar en las zonas agotadas, lo que contradice la idea de una conservación consciente (Alvard 1993 y 1994; extractos).
  - **[DEBATIDO]** Que los pueblos cazadores conserven a propósito la fauna (el «buen salvaje ecológico») es un debate abierto: Alvard no encuentra esa conservación en los piro; la revisión de Hames (2007) recoge el debate, en el que Redford (1991) llamó «mito» a esa conservación deliberada, y otros autores la discuten caso por caso (resumen; extracto). Ver pregunta 9.
- **Propuesta para el diseño (equilibrio):**
  - cada persona guarda su **creencia** sobre cada especie y zona: una cifra y su incertidumbre;
  - la creencia se actualiza con avistamientos, rastros y capturas, y cada observación pesa más cuanto más experto es quien la hace (decidido en lo esencial, ADR 0009);
  - se comparte al hablar en el castro, con la incertidumbre de quien la cuenta (pendiente, pregunta 8);
  - el organizador ve la **estimación común** y su fiabilidad, nunca la cifra real (forma pendiente, pregunta 7).

## Implicaciones para el juego

### Decidido por el director (ADR 0009 y `CLAUDE.md`)

1. **La caza está dentro**, con **varios métodos y varias presas**, aunque no haya restos de fauna en los yacimientos de la zona; el códice explica la certeza de cada detalle.
2. **Maestría:** quien más experiencia tiene caza más y piezas mayores.
3. **Poblaciones dinámicas:** nacimientos, muertes, migración y presión de caza, que se pueden estudiar en el juego.
4. **Estimación, no cifras reales:** depende de lo que han explorado las personas, de su experiencia y de lo que cazan (capturas, rastros, avistamientos). Lo mismo con los demás recursos.
5. **Peso de la caza:** normalmente poca (≈ 3 % de la carne), con un máximo moderado (≈ 10 %).
6. **Pesca:** trucha y anguila en el río de casa; salmón, lamprea y sábalo con salidas al curso bajo en su temporada.
7. **Contenido:** heridas de caza y muertes de animales, con realismo y sin recrearse (`CLAUDE.md`).

### Propuesta pendiente de visto bueno

1. **Métodos** (pregunta 1): lanza o jabalina en rececho, espera y batida con perros; lazos y hoyos (con topes) como reconstrucción marcada; en la pesca, anzuelo, nasa, red, fisga y pesca a mano. El códice explica que la mayoría son reconstrucción. Arco (pregunta 2) y honda (pregunta 3), aparte.
2. **Sin cetrería** en ninguna época (§1.3), por anacrónica.
3. **Estaciones:**
   - caza mayor en otoño e invierno;
   - lamprea de enero a abril, sábalo de abril a junio y salmón (y reo) desde finales del invierno, solo en el curso bajo;
   - trucha y anguila todo el año.
4. **Maestría:** curva con un máximo hacia los 30–40 años y declive lento (pregunta 5); más encuentros y más éxito, con más efecto en la caza mayor; prestigio de cazador distinto de la habilidad real (pregunta 6).
5. **Poblaciones** con el modelo θ-logístico de §4.1, por zonas (pregunta 4):
   - el ciervo es lento y se agota;
   - el corzo, intermedio;
   - el jabalí se recupera deprisa, sigue a la bellota y daña los sembrados;
   - el lobo, dentro del crecimiento y de K, y como amenaza para el ganado cuando escasea la caza.
6. **Estimación:** rastros, avistamientos y capturas, con más precisión cuanto más experto es el observador y con el sesgo de la CPUE (§5); cómo se ve (pregunta 7) y si se comparte al hablar (pregunta 8).
7. **Sin normas de veda al empezar;** el organizador podría proponer una costumbre que el castro acepta o rechaza (pregunta 9).
8. **Heridas** leves y graves por separado (pregunta 10).
9. **Pesqueiras** fuera (pregunta 11) y peso de la pesca calibrado por la simulación (pregunta 12).

### Preguntas para el director

Las centraliza el estudio en `docs/decisiones/pendientes.md`, en rondas de 3–5. Propuesta de reparto:
- **Ronda A** (bloquea los datos de caza de H1.2 y H1.3): 1, 4, 5, 7 y 9. Planteada como ronda 6 en `pendientes.md` el 11-12-2026.
- **Ronda B:** 2, 3, 6, 8 y 10.
- **Ronda C** (con el diseño de la pesca): 11 y 12.

#### 1. ¿Qué métodos de caza hay en el prototipo?

El director ya decidió que haya varios métodos (ADR 0009). Lo único con algo de base en el Noroeste es la lanza o jabalina y los perros; lo demás es analogía etnográfica.

- a) Solo rececho, espera y batida con lanza y perros. A favor: lo más defendible. En contra: poca variedad y nada de caza pasiva ni de papel para los jóvenes.
- **b) Además, lazos, cepos y hoyos, marcados como reconstrucción en el códice; los hoyos, con topes para que no vacíen el monte. A favor: variedad, caza pasiva y tareas para jóvenes; son técnicas casi universales y la trampa de hoyo es tradicional en Galicia (foxos do lobo, como analogía de técnica). En contra: ninguna prueba para el Hierro ★.**
- c) Todo lo anterior y, además, redes de caza grandes desde el principio. A favor: Plinio cita el lino de Gallaecia para redes de caza. En contra: es un dato de época romana, el lino del Hierro está sin verificar y una red grande pide mucha fibra.

#### 2. ¿Hay arco en la caza indígena del Hierro?

Se pregunta por la caza de los castreños; los arqueros auxiliares romanos van aparte, con la guerra. No hemos encontrado puntas de flecha prerromanas en castros; las documentadas en Galicia son las de sílex de las mámoas neolíticas.

- **a) Fuera en el Hierro, con nota en el códice; disponible en el Neolítico y el Calcolítico, y en el Bronce cuando se verifique. A favor: coherente con el registro y con la rareza del arco en el mundo ibérico (Quesada). En contra: la ausencia de hallazgos no prueba que no existiera ★.**
- b) Arma rara de caza menor, marcada como reconstrucción débil. A favor: no descarta lo posible. En contra: sin base, y las puntas de metal o de hueso deberían aparecer si se usara.
- c) Método normal de caza. En contra: contradice el registro.

#### 3. ¿Hay honda?

Tampoco tiene pruebas, pero por otra razón: la honda no se conserva y sus cantos no se distinguen de cualquier piedra fuera de un contexto claro, así que no encontrarla es lo esperable aunque se usara. Con el arco no pasa lo mismo: sus puntas sí aparecerían. Por eso se recomienda la honda y no el arco.

- a) Fuera. A favor: lo más estricto. En contra: quita una herramienta barata y plausible a los pastores.
- **b) Solo para pastores y caza menor (aves, liebre), como reconstrucción marcada. A favor: plausible, barata y de poco peso en la dieta. En contra: sin referencia comprobada en el Noroeste ★.**
- c) Arma general de caza y de guerra. En contra: le da un peso que nada respalda.

#### 4. ¿A qué escala se simulan las poblaciones salvajes?

El ADR 0009 pide que el efecto de la caza se pueda estudiar en el juego.

- a) Una población por especie para todo el territorio del castro. A favor: muy barato y fácil de equilibrar. En contra: no se ve el agotamiento alrededor del castro ni hace falta explorar.
- **b) Zonas de en torno a 1 km² con migración entre ellas, para que la caza vacíe primero el entorno del castro y haya que ir más lejos. A favor: muestra lo que describe la etnografía (§5) y da sentido a explorar. En contra: más trabajo de equilibrio; el coste de cálculo es pequeño (una cuenta al año por zona y especie: decenas de zonas en el prototipo y unas 30 000 en toda Galicia) ★.**
- c) Animal a animal. A favor: máximo detalle (rastros y manadas concretos). En contra: coste alto, de unos mil animales en el prototipo a cientos de miles en toda Galicia, cada uno con decisiones diarias, sin mejorar la demografía de b; podría usarse solo cerca del jugador, en Unreal.

#### 5. ¿Cómo cambia con la edad la maestría del cazador?

- **a) Máximo hacia los 30–40 años y declive lento (al menos el 89 % del máximo hasta pasados los 56), con más efecto en la caza mayor. A favor: es lo que muestra la mayor síntesis etnográfica (Koster et al. 2020). En contra: son cazadores actuales de otras ecologías ★.**
- b) Máximo con la fuerza, hacia los 25 años, y declive más rápido. A favor: intuitivo. En contra: contradice los datos etnográficos.
- c) Solo cuenta la experiencia acumulada, sin efecto de la edad. A favor: sencillo. En contra: un anciano cazaría como nunca, sin pérdida física.

#### 6. ¿El prestigio de cazador refleja su habilidad real?

- a) Sí, prestigio igual a habilidad. A favor: sencillo y fácil de leer. En contra: poco realista.
- **b) El prestigio sale de lo que ve la comunidad (piezas grandes cobradas, batidas que dirige, carne que regala) y puede no coincidir con la habilidad. A favor: es lo que se observa en los hadza (Stibbard-Hawkes et al. 2018) y da juego social (cazadores con fama inmerecida o desconocidos que cazan mucho). En contra: más difícil de explicar al jugador ★.**
- c) La caza no da prestigio. En contra: choca con la necesidad de prestigio decidida en la ronda 3.

#### 7. ¿Cómo ve el jugador la estimación de un recurso?

- a) En palabras (abundante, normal, escaso, agotado) con una marca de confianza. A favor: inmersivo. En contra: poco útil para planificar.
- b) Una cifra con su horquilla. A favor: útil para gestionar. En contra: menos verosímil para una persona del Hierro.
- **c) Palabras en la vista de la persona y horquilla en la vista de organizador. A favor: cada vista con lo que tiene sentido en ella. En contra: dos formas que mantener ★.**

#### 8. ¿La estimación se comparte al hablar en el castro?

- a) No: cada persona sabe lo suyo, y el organizador ve lo que saben sus cazadores. A favor: sencillo. En contra: la gente no habla de la caza.
- **b) Sí: se comparte en las conversaciones, con la incertidumbre y el sesgo de quien la cuenta, así que un rumor puede equivocarse. A favor: realista y con juego (fiarse de quien sabe). En contra: más cálculo y más difícil de equilibrar ★.**
- c) Todo lo que sabe uno lo saben todos al instante. A favor: muy sencillo. En contra: anula el valor de explorar y de la experiencia.

#### 9. ¿Se respetan las hembras preñadas o con crías?

No hay pruebas para el Hierro. Si los pueblos cazadores conservan a propósito la fauna (el «buen salvaje ecológico») es un debate abierto: Alvard no lo encuentra en los piro, y la revisión de Hames (2007) recoge posturas y casos de los dos lados (extracto). `caza-pesca-recoleccion-y-fauna.md` §1.5 dejaba esta pregunta abierta.

- a) Ninguna norma: solo actúa la demografía. A favor: lo más prudente con las pruebas. En contra: el jugador no puede responder al agotamiento con costumbres.
- **b) Sin norma al empezar, pero el organizador puede proponer una costumbre (no matar hembras con crías o no cazar en la época de partos), que el castro acepta o rechaza con su coste de opinión, como en los oficios. El códice explica que es un debate abierto. A favor: no inventa una tradición y da una herramienta realista de gestión. En contra: más diseño ★.**
- c) Norma fija desde el principio. En contra: presenta como hecho algo sin pruebas.

#### 10. ¿Hay riesgo de heridas en la caza?

- a) Solo en la caza mayor. A favor: sencillo. En contra: ignora caídas y accidentes del resto.
- **b) En todos los métodos, según la presa, el método y la maestría, con heridas leves y graves por separado y el jabalí acorralado como el caso más peligroso (tabla de maestría: un novato tiene un 40 % de probabilidad de una herida leve y un 5 % de una grave por temporada). A favor: realista y da peso a la experiencia. En contra: cifras sin base, que habrá que equilibrar ★.**
- c) Sin heridas. En contra: quita riesgo y realismo.

#### 11. ¿Se pueden construir pesqueiras de piedra?

La única fecha física, en el Miño bajo, las sitúa desde poco después del 700 d. C., sin llegar a época romana (Viveen et al. 2014; Sanjurjo-Sánchez et al. 2020; resúmenes).

- **a) Fuera en todas las épocas del juego, con nota en el códice. A favor: coherente con la datación. En contra: no se ha estudiado si hubo presas más pequeñas en ríos menores ★.**
- b) Construibles, marcadas como reconstrucción. En contra: la única datación va en contra.
- c) Normales. En contra: anacrónicas según lo que sabemos.

#### 12. ¿Cuánto pesa la pesca de río en la dieta?

La biblia le da un 1 % de la energía; con las densidades vistas, el Gallo solo da el 0,06–0,14 %, y el 1 % exige el Umia y muchas salidas al curso bajo (§4.8).

- a) Bajar el valor por defecto al 0,5 %. A favor: más realista. En contra: es otra cifra fija.
- b) Mantener el 1 %. En contra: obliga a mucha pesca de temporada.
- **c) Que salga de la simulación de poblaciones y del trabajo de pesca, con un objetivo de calibración del 0,3–1 %. A favor: coherente con el resto del sistema. En contra: depende de medir el Umia en el MDT ★.**

## Lagunas y preguntas abiertas

**Textos que hay que leer completos.** Fallaron en la nube o no se intentaron; hay que abrirlos desde el PC:

- **Maestría:**
  - Walker et al. 2002: https://www.unm.edu/~robwal/achehunt.pdf (cifras por especie: encuentros y éxito por edad);
  - Gurven et al. 2006: https://www.gurven.anth.ucsb.edu/sites/secure.lsit.ucsb.edu.anth.d7_gurven/files/sitefiles/papers/gurvenetal2006JHE.pdf;
  - Koster et al. 2020: https://pmc.ncbi.nlm.nih.gov/articles/PMC7314517 (curva de habilidad frente a producción; comprobar el 89 % a los 18 años).
- **Ciervo:**
  - Carpio et al. 2021: https://peerj.com/articles/10872.pdf (densidades y cuál es cada población);
  - Forsyth et al. 2010, tabla 1 con rm de ciervo: https://newzealandecology.org/nzje/2943/pdf;
  - *Ecología* 17 (2003), Riaño: https://mapa.gob.es/ministerio/pags/Biblioteca/Revistas/pdf%5FREPN%2FECO%5F2003%5F17%5F199%5F206%2Epdf (autores y título).
- **Corzo:**
  - The Deer Initiative (2023): https://thedeerinitiative.co.uk/wp-content/uploads/2024/07/RHMC0773_Cull_Planning_Guide_Oct-2023-V2.pdf;
  - Forestry Commission, Bulletin 105: https://cdn.forestresearch.gov.uk/1992/03/fcbu105.pdf;
  - Costa (1992), *Ecología* 6: 165–185: https://www.mapa.gob.es/ministerio/pags/Biblioteca/Revistas/pdf%5FREPN%2FECO%5F1992%5F6%5F165%5F185%2Epdf.
- **Jabalí:**
  - Servanty et al. 2011: https://oliviergimenez.github.io/pubs/Servantyetal-2011-JPE.pdf (y Servanty et al. 2009, para la proporción de hembras que crían);
  - Bieber y Ruf 2005 (texto completo);
  - Csányi 1995: https://pngp.it/sites/default/files/documenti/Pubblicazioni/ibex_journal_mountain_ecology/121-439-1-PB.pdf;
  - nota de la Xunta sobre el jabalí: https://www.xunta.gal/notas-de-prensa/-/nova/021852/xunta-elabora-estudo-sobre-poboacion-xabaril-para-optimizar-medidas-control-especie (comprobar los 2,77/km²).
- **Lobo:**
  - *Ecología* 18 (2004): https://mapa.gob.es/ministerio/pags/Biblioteca/Revistas/pdf%5FREPN%2FECO%5F2004%5F18%5F227%5F238%2Epdf;
  - Lagos y Bárcena 2018 (doi:10.1007/s13364-018-0352-6);
  - Janeiro-Otero et al. 2022: https://www.biometrie.uni-freiburg.de/mitarbeiter/dormann/janeiro-otero-2022-food-webs.pdf.
- **Peces:**
  - Sánchez-Hernández et al. 2012: https://ddd.uab.cat/pub/limnetica/limnetica_a2012v31n2/limnetica_a2012v31n2p273.pdf (densidades de trucha);
  - plan de gestión de la anguila de Galicia: https://servicio.mapa.gob.es/en/pesca/temas/planes-de-gestion-y-recuperacion-de-especies/plan%20de%20gesti%C3%B3n%20anguila_Galicia_tcm38-282063.pdf (densidades gallegas según la distancia al mar);
  - AZTI: https://www.azti.es/wp-content/uploads/2026/03/Informe-Tecnico-IM-25-diadromas.pdf (localizar la cifra de 10,3 y su ámbito);
  - monografía del MITECO con la cifra de Asturias: https://www.miteco.gob.es/content/dam/miteco/es/biodiversidad/temas/conservacion-de-especies-amenazadas/cap01_tcm30-99754.pdf.
- **Pesca antigua:**
  - Casal Fernández 2023: https://www.aranzadi.eus/fileadmin/docs/Munibe/maa20237401.pdf;
  - su nota del museo: https://musarqourense.xunta.gal/sites/default/files/doc/peza_mes/pm_2025_01_castelan_0.pdf (resolver la contradicción sobre las pesas del interior);
  - Carrillo Boutureira 1999: https://dialnet.unirioja.es/descarga/articulo/2507493.pdf;
  - Viveen et al. 2014 (texto completo; de pago en Cambridge) y Sanjurjo-Sánchez et al. 2020: https://ruc.udc.es/dspace/handle/2183/27854 (en abierto; desde la nube la página se abre sin contenido).
- **Arco e iconografía:**
  - Quesada Sanz 1989: https://tp.revistas.csic.es/index.php/tp/article/download/593/614/668;
  - Vilar Pedreira 2014: https://iem.gal/docs/REM/REM_12-13/06.pdf;
  - orfebrería castreña con escenas figuradas: diademas de Moñes (Marco 1994; Schattner 2012; Alonso 2018) y la referencia de Schattner 2020 que da el revisor, sin localizar.
- **Uro:** Günther et al. 2025, tabla de muestras: https://cdn.elifesciences.org/articles/93076/elife-93076-v2.pdf, y Altuna (2002) para el yacimiento y la fecha del uro más reciente.
- **Estimación:**
  - Fragoso et al. 2016 (PMC4830449);
  - Rist et al. 2010 (detalle del análisis de potencia);
  - Harley et al. 2001;
  - Robinson y Redford 1991 (páginas: 415–429 o 415–444, según la fuente; comprobar el criterio de la edad de la última reproducción);
  - Hames 2007 (texto completo).

**Datos que faltan:**

- **Honda y puntas de flecha** en castros del Noroeste: buscar en las memorias de excavación (Chao Samartín, Castromao, Elviña) y en estudios de armamento castreño. Puntas de flecha del Bronce del Noroeste.
- **Densidad del corzo y la liebre en el oeste de Galicia**, y fecha de los foxos do lobo.
- **Edad de la última reproducción** de corzo y jabalí (criterio de Robinson y Redford).
- **Valores energéticos** de la carne de caza y del pescado de río (FoodData Central o BEDCA).
- **Geometría del río:** longitud y anchura del Gallo y del Umia al alcance de Castrolandín, y distancia de Cuntis al mar siguiendo el río (MDT).
- **Pasaje de Estrabón sobre los hurones** (¿III 2, 6?) y relectura de III 3, 7 buscando la caza.
- **Zoela:** situación de los zoelas (Plinio III 28 frente a XIX 10).

## Fuentes

### Ya comprobadas en otros documentos de la biblia

- Estrabón, *Geografía* III 3, 6; III 3, 7; III 4, 15 (Loeb, LacusCurtius). Ver `caza-pesca-recoleccion-y-fauna.md` y `guerra-creencias-y-comercio.md`.
- Plinio, *Historia natural* XIX 10, en la traducción de Bostock y Riley (vol. IV, p. 134). Ver `oficios-y-artesania.md` §7.
- Adán Álvarez (2003); Liesau y García (2005); Fernández Rodríguez y Rodríguez López (1996). Ver `caza-pesca-recoleccion-y-fauna.md`.
- Parcero Oubiña (2000), territorios a 15 y 45 minutos y densidad de castros. Ver `../castros/castrolandin.md`.

### Cotejada en texto completo en la revisión del 11-12-2026

- Plinio el Viejo, *Naturalis historia* XIX 10 (libro XIX, cap. 2), texto latino de Perseus: https://www.perseus.tufts.edu/hopper/text?doc=Perseus:text:1999.02.0138:book=19:chapter=2

### Consultadas solo por extractos del buscador

Su contenido está [SIN VERIFICAR] hasta leer el texto completo.

**Maestría y etnografía de la caza**
- Koster, J. et al. (2020). «The life history of human foraging: Cross-cultural and individual variation». *Science Advances* 6(26): eaax9070. doi:10.1126/sciadv.aax9070. (El encargo lo situaba en *eLife*; está en *Science Advances*.)
- Walker, R.; Hill, K.; Kaplan, H.; McMillan, G. (2002). «Age-dependency in hunting ability among the Ache of eastern Paraguay». *Journal of Human Evolution* 42(6): 639–657. doi:10.1006/jhev.2001.0541.
- Gurven, M.; Kaplan, H.; Gutierrez, M. (2006). «How long does it take to become a proficient hunter? Implications for the evolution of extended development and long life span». *Journal of Human Evolution* 51: 454–470.
- Stibbard-Hawkes, D.; Attenborough, R. D.; Marlowe, F. W. (2018). «A noisy signal: To what extent are Hadza hunting reputations predictive of actual hunting skills?». *Evolution and Human Behavior* 39(6): 639–651. Cita a Hawkes et al. (1991) y a Wood y Marlowe (2013) para la frecuencia de piezas grandes.
- Alvard, M. S. (1993). «Testing the "ecologically noble savage" hypothesis: interspecific prey choice by Piro hunters of Amazonian Peru». *Human Ecology* 21. doi:10.1007/BF00891140. Trabajo de 1994 en *Human Nature* y Alvard et al. (1997), «The sustainability of subsistence hunting in the Neotropics», *Conservation Biology*, vistos por sus registros.
- Hames, R. (2007). «The Ecologically Noble Savage Debate». *Annual Review of Anthropology* 36: 177–190. doi:10.1146/annurev.anthro.35.081705.123321. Registro y resumen.

**Arqueología, iconografía y textos**
- Quesada Sanz, F. (1989). «La utilización del arco y las flechas en la cultura ibérica». *Trabajos de Prehistoria* 46: 161–201. doi:10.3989/tp.1989.v46.i0.593.
- Vilar Pedreira, X. L. (2014). «Escenas de caza nos petróglifos galegos e portugueses». *Revista de Estudos Miñoranos* 12–13: 119–134. https://iem.gal/docs/REM/REM_12-13/06.pdf
- Casal Fernández, L. (2023). «Ancient river fishing utensils in the northwest of the Iberian Peninsula: the Miño river basin between the 4th century BC and the 4th century AD». *Munibe Antropologia-Arkeologia* 74: 105–120. doi:10.21630/maa.2023.74.01.
- Casal Fernández, L. (2025). «Equipamento pesqueiro fluvial antigo». Peza do mes, xaneiro de 2025. Museo Arqueolóxico Provincial de Ourense. https://musarqourense.xunta.gal/sites/default/files/doc/peza_mes/pm_2025_01_castelan_0.pdf
- Carrillo Boutureira, F. (1999). «La actividad pesquera en la Galicia de los ss. IX-XIII, a través de la diplomática medieval y la toponimia actual». *Anuario Brigantino* 22 [páginas SIN VERIFICAR].
- Viveen, W.; Sanjurjo-Sánchez, J.; Goy-Diz, A.; Veldkamp, A.; Schoorl, J. M. (2014). «Palaeofloods and ancient fishing weirs in NW Iberian rivers». *Quaternary Research* 82(1): 56–65. doi:10.1016/j.yqres.2014.04.011. Resumen y registros de catálogo.
- Sanjurjo-Sánchez, J.; Arce-Chamorro, C.; Barrientos, V.; Goy-Diz, A. (2020). «Palaeoenvironmental data from fluvial deposits associated to ancient fishing weirs in the Miño river, NW Iberia». *Cadernos do Laboratorio Xeolóxico de Laxe* 42: 53–68. doi:10.17979/cadlaxe.2020.42.0.7284. https://ruc.udc.es/dspace/handle/2183/27854. Resumen y registro.
- Prummel, W. (1997). «Evidence of hawking (falconry) from bird and mammal bones». *International Journal of Osteoarchaeology* 7(4): 333–338.
- Gersmann, K.-H.; Grimm, O. (eds.) (2018). *Raptor and Human: Falconry and Bird Symbolism throughout the Millennia on a Global Scale*. Advanced Studies on the Archaeology and History of Hunting 1.1–1.4. Kiel: Wachholtz. 4 vols. Registro de catálogo e índice: https://zbsa.eu/wp-content/uploads/2018/08/Inhaltsverzeichnis-Raptor-and-Human.pdf
- Arriano, *Cinegético* (h. 150 d. C.). Traducción inglesa: *Arrian on coursing* (1831), Project Gutenberg 78013.
- Plinio, *Historia natural* IX 68 (cap. 32): el salmón de río de Aquitania, preferido a todos los peces de mar (traducción de Rackham; extracto). Analogía atlántica de la Galia. III 28: los zoelas entre los astures (extractos).
- Günther, T. et al. (2025). «The genomic legacy of aurochs hybridisation in ancient and modern Iberian cattle». *eLife* 13: RP93076 (preimpresión revisada de 2024; versión definitiva del 19-3-2025).

**Ecología de poblaciones y gestión**
- Carpio, A. J.; Barasona, J. A.; Acevedo, P.; Fierro, Y.; Gortázar, C.; Vigal, C.; Moreno, Á.; Vicente, J. (2021). «Assessing red deer hunting management in the Iberian Peninsula: the importance of longitudinal studies». *PeerJ* 9: e10872. doi:10.7717/peerj.10872.
- Forsyth, D. M. et al. (2010). «Population dynamics and resource use of red deer after release from harvesting in New Zealand». *New Zealand Journal of Ecology* 34(3): 277–287.
- Servanty, S. et al. (2011). «Influence of harvesting pressure on demographic tactics: implications for wildlife management». *Journal of Applied Ecology* 48(4): 835–843. doi:10.1111/j.1365-2664.2011.02017.x.
- Bieber, C.; Ruf, T. (2005). «Population dynamics in wild boar *Sus scrofa*: ecology, elasticity of growth rate and implications for the management of pulsed resource consumers». *Journal of Applied Ecology* 42(6): 1203–1213.
- Massei, G. et al. (2015). «Wild boar populations up, numbers of hunters down? A review of trends and implications for Europe». *Pest Management Science* 71(4): 492–500. doi:10.1002/ps.3965.
- Csányi, S. (1995). «Wild boar population dynamics and management in Hungary». *Ibex Journal of Mountain Ecology* 3.
- Robinson, J. G.; Redford, K. H. (1991). «Sustainable harvest of Neotropical forest mammals». En J. G. Robinson y K. H. Redford (eds.), *Neotropical Wildlife Use and Conservation*. Chicago: University of Chicago Press, pp. 415–429 o 415–444 (las fuentes discrepan).
- The Deer Initiative (2023). *Cull Planning* (guía RHMC0773, octubre de 2023, V2).
- Forestry Commission (1992). *Bulletin* 105, sobre la biología y la gestión del corzo [autores SIN VERIFICAR].
- *Ecología* 17 (2003): 199–206 (censos de Riaño); *Ecología* 6 (1992): 165–185 (Costa, gestión del corzo en el norte de España); *Ecología* 18 (2004): 227–238 (lobo en A Coruña y Pontevedra). Revista del Ministerio de Agricultura; autores y títulos [SIN VERIFICAR].
- Revisión europea de densidades y camadas del corzo. *Mammal Research* (2017). doi:10.1007/s13364-017-0348-7 [autores SIN VERIFICAR].
- Lagos, L.; Bárcena, F. (2018). «Spatial variability in wolf diet and prey selection in Galicia (NW Spain)». doi:10.1007/s13364-018-0352-6.
- Janeiro-Otero, A. et al. (2022). «Grey wolf feeding habits and their geographical variation in Northwest Spain» [revista SIN VERIFICAR].
- Xunta de Galicia: nota de prensa sobre la población de jabalí (2026); censo del lobo de 2021–2022 (93 manadas); normativa de pesca de la lamprea (orden de 1996 y campaña de 2023). MITECO: censo estatal del lobo de 2021–2024 (nota de junio de 2025); inventario de *Lepus granatensis*; ficha de *Petromyzon marinus*.
- Principado de Asturias, ficha del salmón atlántico; ADEGA, documento sobre el salmón en Galicia.

**Peces**
- Sánchez-Hernández, J.; Servia, M. J.; Vieira, R.; Barca Bravo, S.; Cobo, F. (2012). «References data on the growth and population parameters of brown trout in siliceous rivers of Galicia (NW Spain)». *Limnetica* 31(2): 273–288. doi:10.23818/limn.31.24.
- Martín Ventura (1988), citado en una monografía del MITECO (densidad de trucha en Asturias).
- AZTI (2026). Informe técnico sobre especies diádromas (densidad de anguila; ámbito sin aclarar y cifra no localizada en el informe).

**Estimación de recursos**
- Fragoso, J. M. V.; Levi, T.; Oliveira, L. F. B.; Luzar, J. B.; Overman, H.; Read, J. M.; Silvius, K. M. (2016). «Line transect surveys underdetect terrestrial mammals: implications for the sustainability of subsistence hunting». *PLoS ONE* 11(4): e0152659.
- Rist, J.; Milner-Gulland, E. J.; Cowlishaw, G.; Rowcliffe, M. (2010). «Hunter reporting of catch per unit effort as a monitoring tool in a bushmeat-harvesting system». *Conservation Biology* 24(2): 489–499.
- Harley, S. J.; Myers, R. A.; Dunn, A. (2001). «Is catch-per-unit-effort proportional to abundance?». *Canadian Journal of Fisheries and Aquatic Sciences* 58(9): 1760–1772. doi:10.1139/f01-112.

### Citadas a través de otras obras

No se han consultado directamente:
- Altuna (2002), citado por Günther et al. (2025): uro de época romana en el País Vasco.
- Servanty et al. (2009), citado por otros trabajos: reproducción del jabalí y bellota.
- Marco (1994), Schattner (2012) y Alonso (2018), citados en extractos: iconografía de las diademas de Moñes. Schattner (2020, *Madrider Mitteilungen* 56: 139–167), referencia del revisor histórico sin localizar.
- Redford (1991), citado por Hames (2007).

## Revisión del 11-12-2026

Correcciones del revisor histórico aplicadas el mismo día:

- **Modelo de poblaciones (§4.1 y tablas).** El primer modelo frenaba solo los nacimientos y dejaba fija la mortalidad, así que sin caza no iba a K. Se sustituye por el θ-logístico N' = N + r·N·(1 − (N/K)^θ), con r = ln λmax y θ = 2, comprobado a mano: sin caza converge a K en unos 5–10 años. Se añaden la proporción de hembras de jabalí que crían, los nacimientos por animal (b), una salvaguarda contra caídas imposibles y la unidad de K (km² de monte; unos 10,5 km² en Castrolandín).
- **Densidades.** Ciervo de 2 a 1,5/km² (2 era el techo de Riaño, no un valor bajo) y K de 3,5 a 3; corzo de 4 a 2/km² y K de 7 a 4, dentro de la única referencia atlántica.
- **Cupos y rendimiento (§4.2–4.4 y §4.8).** Los cupos salen del modelo: prudente r/2 (ciervo 11 %, corzo 15 %, jabalí 20 %) y máximo 2r/3. Los de la gestión actual quedan como referencia, no sostenibles con estos λ. El techo de 630 000 kcal pasa a unas 300 000–480 000; la conclusión se mantiene.
- **Capturas (§4.1 y §5).** Una sola fórmula, C = q·E·N^β, y Harley et al. citados como base de la hiperestabilidad, no de la proporcionalidad.
- **Pesca (§4.7 y §4.8).** Superficie del Gallo de 2–3 a 1,5–2,5 ha; trucha, 22–38 kg al año (0,06–0,14 %); desglose de lo que se suma: 0,2–0,4 % con el Gallo, la anguila y el Umia, y 0,4–0,8 % con salidas de temporada. Anguila bajada a 1/100 m² y ligada a la distancia al mar y a Segade. Se recupera el reo.
- **Camada del jabalí.** Unificada en 4 crías de media (3–6) aquí y en `caza-pesca-recoleccion-y-fauna.md`.
- **Puntas de flecha (§1.1 y pregunta 2).** Las documentadas son las de sílex de las mámoas neolíticas; las de Palmela, [DEBATIDO]; las del Bronce, sin verificar.
- **Etiquetas.** Lanza (Estrabón habla de lusitanos; estatuas de cronología debatida), petroglifos (cronología debatida), anzuelos de Santa Trega (fase romanizada) y Carpio (sin verificar).
- **Fuentes nuevas.** Plinio XIX 10, cotejado en latín (lino zoélico para redes de caza), con la duda sobre dónde estaban los zoelas (III 28, solo por extractos); Viveen et al. 2014 y Sanjurjo-Sánchez et al. 2020 (pesqueiras altomedievales); Hames 2007. Corregidos el DOI de Harley et al., Bieber y Ruf, *Raptor and Human*, Günther et al. (con Altuna 2002), Koster («40 lugares»), Walker (24 años = fuerza), Fragoso (sesgo en los dos sentidos), Rist (análisis de potencia), Robinson y Redford (edad de la última reproducción), Coto do Mosteiro (cuenca del Arenteiro–Avia; plomo solo romano), bestas, halo de 10 km (quitado) e iconografía castreña (no revisada).
- **Diseño.** «Lo que ya tiene base o está decidido» pasa a «Propuesta pendiente de visto bueno», separado de lo que fija el ADR 0009. Las preguntas, ahora 12, siguen el formato de `pendientes.md`, con la de las hembras preñadas o con crías recuperada. Heridas leves y graves por separado; topes para los hoyos.
