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
> - En esta sesión **no se ha podido leer ningún texto completo.** La descarga directa falló porque la nube no resuelve `www.unm.edu`, `www.gurven.anth.ucsb.edu` ni `pmc.ncbi.nlm.nih.gov`, y, siguiendo las normas del entorno, no se probaron más sitios. Todo lo nuevo sale de **extractos del buscador** (resúmenes y frases de las fuentes).
> - Cada dato nuevo lleva la marca **(extracto)**. Regla de uso:
>   - lo histórico o arqueológico visto solo en extracto es **[SIN VERIFICAR]** y no pasa al códice hasta cotejarlo;
>   - las cifras de ecología actual (densidades, crecimiento, cupos de caza) solo valen como **orden de magnitud** para proponer valores de equilibrio marcados como [RECONSTRUCCIÓN]. Antes de pasar a `data/` hay que cotejarlas en el PDF (lista en «Lagunas»).
> - Lo ya comprobado en texto completo en otros documentos de la biblia se cita remitiendo a ellos.

## Resumen

- **Caza: casi todo es reconstrucción.**
  - Solo la **lanza o jabalina** (iconografía; Estrabón III 3, 6) y los **perros** (La Campa Torres, Cellagú) tienen base en el Noroeste del Hierro.
  - Las batidas con perros, los lazos, los hoyos, las redes y la caza menor son analogía etnográfica.
  - No hemos encontrado **puntas de flecha** prerromanas en castros, y en el mundo ibérico el arco es casi inexistente (Quesada Sanz 1989, extracto).
  - La **honda** sigue sin verificar.
  - La **cetrería** es anacrónica: llega a Europa occidental en la Antigüedad tardía.
- **Pesca: pocas pruebas y casi todas de la costa o de época romana.**
  - Hay anzuelos en castros costeros.
  - En la cuenca del Miño hay anzuelos y pesas entre el s. IV a. C. y el IV d. C. (Casal Fernández 2023, extracto).
  - Los únicos restos de peces de río estudiados en Galicia salen de **Lucus Augusti**, ya romana (extracto).
  - Nasas, fisgas, pesca a mano y **pesqueiras** son reconstrucción; la antigüedad de las pesqueiras no está probada.
- **Maestría.** En los cazadores actuales estudiados, el rendimiento sube hasta muy tarde, mucho después del máximo de fuerza:
  - de media, el máximo llega hacia los **33 años** (Koster et al. 2020, 40 sociedades; extracto);
  - la habilidad se mantiene alta casi toda la vida adulta.

  Hay base para que la experiencia pese más en las presas difíciles. Que dé «piezas mayores» es una reconstrucción razonable, no un dato.
- **Poblaciones.** Se propone un modelo logístico por especie y zona:
  - partos en su estación;
  - capacidad de carga según el bosque y la bellota;
  - el lobo dentro de la mortalidad natural;
  - capturas proporcionales al esfuerzo y a la abundancia.

  Densidades de partida: **ciervo 2/km², corzo 4/km², jabalí 2,5/km²**. El ciervo es el más frágil (crece despacio) y el jabalí el más resistente.
- **Presión de caza.** Con unas 40 personas y la caza entre el 3 y el 10 % de la carne, Castrolandín necesitaría **de 1 a 3,5 ciervos al año**, o su equivalente en corzos y jabalíes (§4.8).
  - Es menos que el rendimiento sostenible de los ~11 km² a 45 minutos a pie.
  - El ciervo, sin embargo, puede agotarse cerca del castro si la caza se centra en él.
- **Estimación.** Los cazadores juzgan la abundancia por rastros, avistamientos y capturas por esfuerzo (CPUE).
  - Los rastros revelan especies que los avistamientos no ven.
  - La CPUE puede seguir alta mientras la población baja (**hiperestabilidad**).

  Es la base de la «estimación» que ve el jugador.

## Parámetros para la simulación

Todo valor de esta sección es **[RECONSTRUCCIÓN]** o **equilibrio**, salvo que se diga otra cosa. Las fuentes dan el orden de magnitud. «Cálculo propio» es aritmética del estudio sobre esas fuentes.

### Presas de caza mayor

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Densidad de partida del **ciervo** | 2 /km² | 0,5–5 | [RECONSTRUCCIÓN] | Reserva de Riaño (montaña cantábrica): de 0,15 a 2,3 ciervos/100 ha en las últimas décadas (*Ecología* 17, 2003: 199–206; extracto). A comienzos del s. XX, menos de 1/km² en la península (extracto). Las fincas cercadas del centro-sur, con más de 30/km² (Carpio et al. 2021, extracto), no sirven de analogía. Para un monte atlántico con campos, lobos y caza se elige un valor bajo. |
| Capacidad de carga (K) del **ciervo** en robledal | 3,5 /km² | 2–8 | Equilibrio | Sin base directa; K baja en monte abierto por el fuego y el pastoreo (`../paleoambiente.md` §2). |
| Partos del **ciervo** | 0,55 crías por cierva y año | 0,45–0,65 | [RECONSTRUCCIÓN] con datos actuales | 0,48–0,63 crías por hembra en dos poblaciones cazadas del centro-sur peninsular (Carpio et al. 2021, extracto). Las ciervas más jóvenes son mucho menos fértiles (17 % en ciervas de granja; extracto). |
| Crías del **ciervo** que llegan al año | 0,25 por cierva | 0,15–0,35 | [RECONSTRUCCIÓN] con datos actuales | Reclutamiento de 0,16 y 0,34 (Carpio et al. 2021, extracto). |
| Crecimiento anual máximo del **ciervo** (λmax, sin caza y con poca densidad) | ×1,25 | ×1,1–1,35 | [RECONSTRUCCIÓN] (cálculo propio) | Cálculo propio con densidad baja: 0,6–0,8 crías por cierva, entre el 80 y el 90 % de ellas vivas al año (supuesto sin cifra comprobada) y un 5 % de mortalidad adulta dan ×1,2–1,3. Con el reclutamiento de las poblaciones cazadas cercanas a K (0,16–0,34) sale ×1,05–1,10, que sería el crecimiento real con mucha densidad. Forsyth et al. (2010) recopilan siete estimaciones publicadas de rm de ciervo, pero no se han podido leer. |
| Densidad de partida del **corzo** | 4 /km² | 1–10 | [RECONSTRUCCIÓN] | Riaño: de 0,7 a 2,3/100 ha (*Ecología* 17, 2003; extracto). Bosques europeos: unos 2–20/km² en los estudios que se citan, con extremos de 4,5–73,5 en una revisión de 14 países (*Mammal Research*, 2017, doi:10.1007/s13364-017-0348-7; extracto, autores sin comprobar). Hoy abunda más en el este de Galicia que en el oeste (informe sobre el lobo del MITECO; extracto); Cuntis está en el oeste. |
| Capacidad de carga del **corzo** | 7 /km² | 4–15 | Equilibrio | Favorecido por los bordes del bosque y los claros (`caza-pesca-recoleccion-y-fauna.md` §6). |
| Crías por hembra de **corzo** | 1,5 | 1,0–2,0 | [RECONSTRUCCIÓN] con datos actuales | En Europa, de 1,0 a 2,4 embriones por hembra; las poblaciones del sur (Italia, España) tienen camadas más pequeñas (extracto). |
| λmax del **corzo** | ×1,35 | ×1,2–1,5 | [RECONSTRUCCIÓN] (cálculo propio) | Partos de la fila anterior, madurez a los 1–2 años y mortalidad de crías alta (sin cifra comprobada). |
| Densidad de partida del **jabalí** | 2,5 /km² | 0,5–5 | [RECONSTRUCCIÓN] | Galicia hoy: 2,77/km² (estimación de la Xunta de 2026 citada por una fuente secundaria; la nota oficial solo da unas 19 000 capturas en 2024–2025; extracto, [SIN VERIFICAR]). Hoy hay más jabalíes que nunca en Europa (Massei et al. 2015, extracto), así que para el 300 a. C. se baja algo. |
| Capacidad de carga del **jabalí** | 4 /km² en años normales; ×1,5 en años de mucha bellota | 1–8 | Equilibrio | El crecimiento del jabalí depende de la cosecha de bellota (Bieber y Ruf 2005, citados por otros trabajos; extracto). |
| Crías por camada del **jabalí** | 4 | 3–5 | [RECONSTRUCCIÓN] con datos actuales | Península: 3,58 en Extremadura y 5,01 en humedales y cultivos (máximo ibérico conocido); unas 3 en el sur (extracto). |
| λ del **jabalí** | ×1,5 sin caza | ×1,1–2,0 | [RECONSTRUCCIÓN] con datos actuales | λ asintótica de 1,242 con caza ligera y de 1,115 con caza intensa (Servanty et al. 2011, Francia; extracto). Modelo de matrices sueco: 1,48 (tesis de la SLU; extracto). Las hembras que crían cada año varían mucho (Servanty et al. 2011). |
| Captura anual sostenible del **ciervo** | 10 % de la población | 5–20 % | [RECONSTRUCCIÓN] | Por debajo del 20 % de mantenimiento que propone la guía británica (The Deer Initiative 2023, extracto) y del 30–34 % de las fincas del centro-sur, que solo funciona con densidades cercanas a K (Carpio et al. 2021, extracto). El modelo de Robinson y Redford da un 3–5 % al año (§4.1 y §4.2). |
| Captura anual sostenible del **corzo** | 20 % | 10–30 % | [RECONSTRUCCIÓN] | Guía británica: un 30 % de mantenimiento; en muchas poblaciones británicas basta con un 15–25 % para que no crezcan (Forestry Commission, Bulletin 105, 1992; extractos). |
| Captura anual sostenible del **jabalí** | 35 % | 25–50 % | [RECONSTRUCCIÓN] | Muy resistente: en la Europa actual la caza recreativa no frena su aumento (Massei et al. 2015, extracto). |
| Mortalidad natural adulta (incluido el lobo) | ciervo 8 %, corzo 15 %, jabalí 20 % al año | ±50 % | Equilibrio | Sin base comprobada; ajustar para que, sin caza humana, la población oscile cerca de K. |
| Mortalidad de crías en el primer año | ciervo 50 %, corzo 50 %, jabalí 50 % | 30–70 % | Equilibrio | Coherente con las crías y el reclutamiento del ciervo (0,55 → 0,25). |
| Partos y celo | Corzo: partos en mayo–junio. Jabalí: partos en marzo–mayo. Ciervo: celo a finales del verano y en otoño; partos a finales de la primavera | — | [RECONSTRUCCIÓN] con biología actual | `caza-pesca-recoleccion-y-fauna.md` (celo y partos). Los partos del ciervo, por cotejar. |
| Migración entre zonas vecinas | 5 % de la población al año, hacia donde hay menos animales respecto a K | 0–15 % | Equilibrio | Necesaria para que la caza vacíe primero el entorno del castro y la fauna vuelva desde fuera (§4.1). |

### Peces del río de casa (Gallo y Umia) y del curso bajo

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Densidad de **trucha común** (todas las edades) | 20 por 100 m² de agua | 10–40 | [RECONSTRUCCIÓN] con datos actuales | Asturias: 0,19 por m² de media en verano en 20 estaciones (Martín Ventura 1988, citado en una monografía del MITECO; extracto). En una cuenca gallega, 3847 peces/ha, con un 68 % de trucha (estudio sin identificar; extracto). |
| Biomasa de trucha | 100 kg/ha | 50–150 | [RECONSTRUCCIÓN] | 127 kg/ha de toda la comunidad de peces en la cuenca gallega citada (extracto). En los ríos silíceos gallegos, la biomasa y la producción son mayores en los tramos sin pesca (Sánchez-Hernández et al. 2012, extracto). |
| Pesca sostenible de trucha | 15 % de la biomasa al año | 10–25 % | Equilibrio | Sin base comprobada. |
| Densidad de **anguila** | 5 por 100 m² | 1–10 | [SIN VERIFICAR] | 10,3 anguilas amarillas por 100 m² en un informe de AZTI cuyo ámbito no queda claro (extracto). |
| Temporada de la **lamprea** | enero–abril | diciembre–mayo | [RECONSTRUCCIÓN] con normativa actual | En el Ulla, pesqueira de Areas (Herbón) abierta del 16 de enero al 8 de abril de 2023; una orden de 1996 fijaba del 1 de enero al 15 de abril (normativa de la Xunta; extractos). |
| Temporada del **salmón** | remonte de febrero a julio; freza en invierno | — | [RECONSTRUCCIÓN] | En Asturias, las primeras entradas se ven a finales del invierno, en febrero y marzo (Principado de Asturias, ficha del salmón; extracto). Los meses de la freza en Galicia, [SIN VERIFICAR]. |
| Temporada del **sábalo** | abril–junio | — | [RECONSTRUCCIÓN] | `caza-pesca-recoleccion-y-fauna.md` §2.3. |
| Abundancia del salmón en el 300 a. C. frente a hoy | mucho mayor | — | [RECONSTRUCCIÓN] | Las poblaciones gallegas han caído más de un 80 % desde los años setenta (ADEGA; extracto). La Xunta propone cerrar su pesca en 2026 por la baja abundancia (extracto). No hay cifras antiguas. |
| Superficie del Gallo al alcance del castro | 2–3 ha de agua | por medir | Equilibrio | Unos 3–5 km de río a menos de 45 minutos × 5 m de anchura, que se medirán en el MDT. El Gallo tiene unos 15 km de curso (`../castros/castrolandin.md`). |

### Métodos de caza

El **rendimiento relativo** mide las capturas por persona y jornada, con el rececho con lanza = 1. Es una cifra de **equilibrio**, sin base cuantitativa.

| Método | Presas | Estación | Personas | Rendimiento relativo | Riesgo de herida | Certeza | Base |
|---|---|---|---|---|---|---|---|
| Rececho o espera con lanza o jabalina | ciervo, corzo, jabalí | octubre–febrero; ocasional todo el año | 1–2 | 1,0 | medio (alto con jabalí herido) | Arma: [CONSENSO]. Uso para cazar: [RECONSTRUCCIÓN] | §1.1 |
| Batida u ojeo con perros hacia una línea de lanzas | ciervo, jabalí; corzo | octubre–febrero, tras la cosecha | 6–15 y 2–6 perros | 1,3 de media, con más piezas grandes y más irregular | alto | Perros: [CONSENSO]. Batida: [RECONSTRUCCIÓN] | §1.2 |
| Redes tendidas con ojeo | corzo, liebre; ciervo joven | otoño–invierno | 4–10 | 1,2 | bajo | [RECONSTRUCCIÓN] por analogía clásica | §1.2. Exige mucha fibra (el lino está [SIN VERIFICAR]; ver `oficios-y-artesania.md`). |
| Hoyos en los pasos | jabalí, ciervo | todo el año | 3–6 para cavarlos; 1 para revisarlos | caro de hacer; luego, pasivo (0,05 piezas por hoyo y mes) | riesgo para el ganado y las personas | [RECONSTRUCCIÓN] | §1.2 |
| Lazos y cepos de cuerda | liebre, aves, corzo; crías de jabalí | todo el año, mejor en invierno | 1, también adolescentes | 0,4 en carne, con poco trabajo y pasivo | muy bajo | [RECONSTRUCCIÓN] | §1.2 |
| Honda | aves, liebre | todo el año, mientras se pastorea | 1 | 0,2 | muy bajo | [SIN VERIFICAR] | §1.1 |
| Arco | — | — | — | — | — | [SIN VERIFICAR] en el Hierro del Noroeste | §1.1; pregunta 1 |
| Cetrería | — | — | — | — | — | Anacrónica: [CONSENSO] | §1.3 |
| Recogida de astas mudadas (no es caza) | ciervo | final del invierno y primavera | 1 | — | ninguno | [RECONSTRUCCIÓN] | `caza-pesca-recoleccion-y-fauna.md` (astas en La Campa Torres) |

### Métodos de pesca

| Arte | Especies | Estación | Personas | Rendimiento relativo (anzuelo = 1) | Riesgo | Certeza | Base |
|---|---|---|---|---|---|---|---|
| Anzuelo y sedal (bronce o hueso) | trucha, anguila | primavera–otoño | 1, también niños | 1,0 | muy bajo | En la costa: [CONSENSO]. En el interior: [RECONSTRUCCIÓN] | §2.1 |
| Nasa de mimbre | anguila, lamprea, trucha | todo el año; lamprea en enero–abril | 1–2 | 1,5, pasiva y con revisión diaria | muy bajo | [RECONSTRUCCIÓN] | §2.2 |
| Red con pesas (de mano o de arrastre) | trucha, salmón, sábalo, lamprea | según la especie | 2–4 | 2,0 | bajo-medio (crecidas, frío) | Pesas: [DEBATIDO] / [SIN VERIFICAR] | §2.1 |
| Fisga o arpón | salmón, lamprea, anguila | temporadas de remonte | 1–2 | 0,8 | medio (agua fría, resbalones) | [RECONSTRUCCIÓN] | §2.2 |
| Pesca a mano bajo las piedras | trucha | verano, con el río bajo | 1, también niños | 0,5 | bajo | [RECONSTRUCCIÓN] | §2.2 |
| Pesqueira (muro fijo de piedra con nasa o red) | lamprea, salmón, sábalo | temporadas de remonte | unas 10 para construirla; luego 1–2 | 3,0 en temporada | medio | Antigüedad: [SIN VERIFICAR] | §2.2; pregunta 5 |

### Maestría

| Parámetro | Valor | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Edad en que se empieza a acompañar a los cazadores | 12 años | 10–14 | Equilibrio | Sin base para el Noroeste. Aprendizaje general en `oficios-y-artesania.md` (Tabla 2). |
| Edad del máximo rendimiento de caza | 33 años | 25–45 | [RECONSTRUCCIÓN] por analogía etnográfica | Koster et al. (2020): unos 23 000 registros de más de 1800 cazadores en 40 lugares. Media de 33 años, con un máximo poco marcado; por sociedades, de unos 24 (matsigenka, wola) a 45 (valley bisa); los ache, 37 (extracto). |
| Declive con la edad | lento: al menos el 89 % del máximo hasta los 56 años | — | [RECONSTRUCCIÓN] por analogía etnográfica | En el modelo de Koster et al. (2020), el «cazador medio» tiene el 89 % de la habilidad máxima a los 18 años y no baja de esa cifra hasta pasados los 56. Entre personas del mismo lugar varía más el ritmo de declive que el de subida (extracto). |
| Edad de la fuerza máxima | unos 24 años | — | [RECONSTRUCCIÓN] por analogía | Ache: los más fuertes rondan los 24 años, y el rendimiento de caza llega a su máximo mucho después (Walker et al. 2002; extracto). |
| Encuentros con presas (rastreo, conocer el terreno) | ×1 de novato a ×2 de maestro | ×1,5–3 | Equilibrio, con base cualitativa | Walker et al. (2002) separan la habilidad en encontrar la presa y matarla al encontrarla (extracto). |
| Probabilidad de cobrar la pieza al encontrarla | caza mayor: del 0,15 al 0,45; caza menor con lazo: del 0,4 al 0,6 | — | Equilibrio, con base cualitativa | Se esperaba que las tareas más difíciles alcanzaran su máximo más tarde (Gurven et al. 2006; extracto). Por eso la maestría pesa más en la caza mayor. |
| Sesgo hacia presas grandes | el maestro elige y logra más caza mayor | — | [RECONSTRUCCIÓN] | §3. Decisión del director (ADR 0009). |
| Irregularidad de la caza mayor | muchas salidas sin pieza | — | [RECONSTRUCCIÓN] por analogía débil | Los hadza cobran piezas grandes solo en el 1–3 % de los días de caza (Hawkes et al. 1991; Wood y Marlowe 2013; citados por Stibbard-Hawkes et al. 2018; extracto). Es otra ecología: sabana y arco con veneno. |
| Heridas por salida de caza mayor | 2 % de novato a 0,5 % de maestro; ×3 con jabalí acorralado o herido | — | Equilibrio, sin base | Ver pregunta 6. |
| Calidad del arma | según la maestría de quien la forja (lanza) o la trenza (red, nasa) | — | Diseño ya decidido | Visión y `oficios-y-artesania.md`. |

### Conocimiento estimado de un recurso

| Parámetro | Valor | Certeza | Base |
|---|---|---|---|
| Fuentes de información | avistamientos, rastros, capturas por esfuerzo (CPUE) y lo que cuentan otros | [RECONSTRUCCIÓN] por analogía etnográfica | §5 |
| Error de partida sin explorar | la cifra real puede ser la mitad o el doble | Equilibrio | — |
| Cómo baja el error | en proporción a 1/√(observaciones ponderadas); cada observación pesa más cuanto más experto es quien la hace | Equilibrio | Estadística elemental de muestreo |
| Rastros frente a avistamientos | los rastros detectan especies cazadas que no se dejan ver | [RECONSTRUCCIÓN] | Fragoso et al. 2016 (extracto) |
| Hiperestabilidad de la CPUE | la CPUE baja menos que la población (CPUE ∝ N^β, con β = 0,6) | Equilibrio, con base cualitativa | Harley et al. 2001 (extracto) |
| Cambio que se detecta en una temporada de registros | una caída del 20 % | [RECONSTRUCCIÓN] por analogía | Rist et al. 2010 (extracto) |

## 1. Métodos de caza

### 1.1 Lo que dice el registro del Noroeste

- **Lanza y jabalina.**
  - **[CONSENSO]** Son el arma principal del Hierro II en la iconografía y en Estrabón III 3, 6 (`guerra-creencias-y-comercio.md`, cotejado en Loeb).
  - **[RECONSTRUCCIÓN]** Servirían también para cazar. No hay ningún contexto que lo pruebe en el Noroeste.
- **Perros. [CONSENSO]** Hay perros en La Campa Torres y en Cellagú, donde Adán Álvarez (2003, p. 106) cree probable que se usaran para cazar (`caza-pesca-recoleccion-y-fauna.md` §1.4).
- **Arco.**
  - **[SIN VERIFICAR]** No hemos encontrado ninguna punta de flecha prerromana publicada en castros del Noroeste. Ni la biblia ni las búsquedas de esta sesión dan con ninguna; es ausencia de hallazgos, no una afirmación publicada.
  - **[DEBATIDO]** En el mundo ibérico, Quesada Sanz (1989) estudia las puntas, las imágenes y los textos desde las colonias fenicias hasta la conquista. Busca explicar la **«casi total ausencia del arco y las flechas en época ibérica»**, y su hipótesis es que se despreciaba como arma poco digna de guerreros aristócratas (resumen; extracto). Es una interpretación suya, y vale para el área ibérica, no para el Noroeste.
  - **[SIN VERIFICAR]** Las puntas de flecha que aparecen en castros cantábricos son de contextos de las guerras cántabras, es decir, romanas (extracto).
  - **[RECONSTRUCCIÓN]** Hay puntas de flecha en el Calcolítico y en el Bronce (`../02-calcolitico.md`, `../03-bronce.md`). Su ausencia en el Hierro castreño no significa que nadie supiera hacer un arco, pero no hay base para darle un papel en la caza.
- **Honda. [SIN VERIFICAR]** Sigue sin referencia comprobada (`guerra-creencias-y-comercio.md`). Los glandes de plomo del Noroeste son sobre todo romanos. Los cantos rodados no se distinguen de los proyectiles sin un contexto claro.
- **Iconografía de caza: del Bronce, no del Hierro.**
  - **[CONSENSO]** Los ciervos y las escenas de caza son motivos frecuentes en los petroglifos del Calcolítico y el Bronce (`../03-bronce.md`). Campo Lameiro, con la Laxe dos Carballos, es el municipio vecino de Cuntis.
  - **[SIN VERIFICAR]** Vilar Pedreira (2014) estudia las escenas de caza de los petroglifos gallegos y portugueses y concluye que se trata, «con moi poucas dúbidas», de la caza del ciervo (extracto).
  - **[SIN VERIFICAR]** Otro autor lee los trazos rectos clavados en el cuerpo de los animales como **azagayas, lanzas o flechas**, y en la Pedra das Cabras (Ribeira) se describe una figura humana con cánidos (extractos; obra sin identificar con seguridad).
  - **[RECONSTRUCCIÓN]** Muestran la caza del ciervo con armas arrojadizas y quizá con perros **más de 1500 años antes** de Castrolandín. Hacia el Bronce Final y el Hierro los grabados al aire libre parecen perder su sentido (extracto).
- **Textos clásicos.**
  - **[CONSENSO sobre el texto]** Estrabón III 4, 15 habla de los «muchos ciervos» de Iberia (`caza-pesca-recoleccion-y-fauna.md` §6).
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
  - En el Noroeste no hay pruebas, y una red grande exige mucha fibra y mucho trabajo de cordelería.
- **Hoyos [RECONSTRUCCIÓN].**
  - Los **foxos do lobo** gallegos (pozos de 3–4 m según Xaquín Lorenzo, citado en una web; extracto) muestran que la trampa de hoyo es una técnica tradicional del país.
  - Su fecha es medieval o moderna y no está verificada [SIN VERIFICAR]. Solo sirven como analogía de técnica.
- **Lazos y cepos [RECONSTRUCCIÓN].** Es la técnica más barata y la que menos habilidad exige. Etnográficamente es la caza menor típica de jóvenes y de quien sale al monte por otros motivos.
- **Caza menor de aves y liebre [RECONSTRUCCIÓN].**
  - La liebre de Galicia es la **liebre ibérica** (*Lepus granatensis*), con una subespecie propia (*gallaecius*) (inventario del MITECO y fichas universitarias; extracto) [SIN VERIFICAR].
  - El **conejo** sigue fuera mientras no se verifique en el Noroeste (`caza-pesca-recoleccion-y-fauna.md`).

### 1.3 Cetrería: anacrónica

- **[CONSENSO]** La cetrería no está documentada en la Europa occidental del Hierro:
  - según las síntesis vistas, su origen se supone en la **estepa euroasiática**;
  - en época romana estaba extendida por Asia y había llegado al sur de los Balcanes;
  - las imágenes romanas de cetrería son del **s. IV d. C.**

  Fuentes: el proyecto «Raptor and Human» del ZBSA (2018), con un mapa del origen supuesto, y Prummel (1997) sobre cómo detectarla en los huesos (extractos).
- **Para el juego:** fuera en todas las épocas del juego.

## 2. Métodos de pesca

### 2.1 Lo que dice el registro

- **[CONSENSO]** Hay anzuelos en castros costeros: cinco en Santa Trega, analizados por Vázquez Varela et al. (`caza-pesca-recoleccion-y-fauna.md` §2.2).
- **[SIN VERIFICAR] Interior.** Casal Fernández (2023) estudia los anzuelos y las pesas de los castros y de los asentamientos romanos de la **cuenca del Miño** entre el s. IV a. C. y el IV d. C., y los relaciona con las artes a las que irían unidos (resumen; extracto). En una nota de 2025 para el Museo Arqueolóxico de Ourense, la misma autora señala, según los extractos:
  - que en Galicia **solo se conocen dos conjuntos de peces asociados a la pesca de río**, los dos de **Lucus Augusti**, ya romana;
  - que en el castro de **Formigueiros** (Samos) hay **tres peces grabados** en un pavimento de pizarra, identificados como **salmónidos** y fechados en la primera mitad del s. I d. C.;
  - que se citan pesas de plomo cilíndricas en castros del Miño alto, como Coto do Mosteiro (O Carballiño), de los ss. I a. C. – I d. C.;
  - pero otro extracto de la misma nota dice que esas pesas faltan en el interior y aparecen en la costa, y que los únicos anzuelos del interior serían tres de bronce de Lucus Augusti.

  Los dos extractos se contradicen y hay que leer la nota y el artículo.
- **[DEBATIDO]** Los cantos con muescas que se interpretaban como pesas de red pueden ser de telar (`caza-pesca-recoleccion-y-fauna.md` §2.2).
- **[RECONSTRUCCIÓN] Conclusión.** La pesca de río en un castro de interior del 300 a. C. es verosímil, pero sus pruebas directas son tardías y casi todas romanas.

### 2.2 Las artes

- **Anzuelo [RECONSTRUCCIÓN para Castrolandín].** Es la técnica mejor documentada en la costa. El bronce es caro, así que el anzuelo de hueso es la alternativa barata (hay uno romano en Cellagú).
- **Nasa [RECONSTRUCCIÓN].** Trampa de mimbre que no se conserva. Es el arte etnográfico típico de la anguila y la lamprea, y apenas necesita vigilancia. Encaja con la cestería del castro.
- **Red [RECONSTRUCCIÓN].** Pide fibra, cordelería y pesas. Sirve para las especies de temporada (sábalo, salmón, lamprea) en el curso bajo.
- **Fisga y arpón [RECONSTRUCCIÓN].** No hay restos. Lo plausible es una fisga de madera con puntas de hueso o de hierro.
- **Pesca a mano [RECONSTRUCCIÓN].** Truchas bajo las piedras con el río bajo; es cosa de niños y adolescentes.
- **Pesqueiras [SIN VERIFICAR].**
  - Son muros de piedra en el río que llevan los peces a una red o una nasa. Las del Miño en Arbo se atribuyen a época romana solo en folletos turísticos; quedarían unas 200–400 (extractos).
  - Carrillo Boutureira (1999) documenta la pesca de río en Galicia en los ss. IX–XIII a través de los diplomas monásticos (resumen; extracto).
  - No hay ninguna prueba prerromana.

### 2.3 Temporadas y abundancias

- **Lamprea:** de enero a abril (tabla). La normativa actual solo la permite en unos pocos ríos porque las presas la han hecho desaparecer de la mayoría (ficha del MITECO; extracto). En el 300 a. C., sin presas, sería mucho más abundante [RECONSTRUCCIÓN].
- **Salmón:** remonte desde finales del invierno (Asturias; extracto). Su abundancia actual no sirve de referencia (tabla).
- **Trucha:** todo el año. La pesca baja la biomasa de los tramos explotados (Sánchez-Hernández et al. 2012, extracto), lo que justifica que su población reaccione a la pesca en el juego.
- **Anguila:** todo el año; en el Ulla se ha seguido durante 13 años su bajada al mar con una trampa fija (extracto). Los meses de esa bajada están [SIN VERIFICAR].
- **Umia y Segade:** sin novedades; ver `caza-pesca-recoleccion-y-fauna.md` §2.1. La decisión del director (ADR 0009) ya resuelve el diseño: trucha y anguila en casa; salmón, lamprea y sábalo con salidas al curso bajo.

## 3. Maestría

- **[RECONSTRUCCIÓN] por analogía etnográfica.**
  - En los ache de Paraguay, el rendimiento de la caza llega a su máximo **sorprendentemente tarde**, mucho después del máximo de fuerza, hacia los 24 años (Walker et al. 2002; resumen; extracto).
  - Los autores separan dos componentes: **encontrar la presa** (rastreo, conocimiento del monte) y **matarla al encontrarla** (puntería, acercamiento, arma). Los analizan por especies.
- **[RECONSTRUCCIÓN]** Gurven et al. (2006) contrastan esa idea en los tsimane de Bolivia. El tamaño del cuerpo no basta para explicar la larga espera hasta el máximo rendimiento, y esperaban que las tareas más difíciles llegaran a su máximo más tarde (extractos).
- **[RECONSTRUCCIÓN]** La síntesis más amplia es la de Koster et al. (2020): unos 23 000 registros de caza de más de 1800 personas en 40 lugares.
  - De media, el máximo llega a los **33 años**, con un pico poco marcado; la habilidad se mantiene alta casi toda la vida adulta.
  - Hay mucha variación entre sociedades y entre personas. Dentro de cada lugar, las personas se diferencian más por lo rápido que pierden la habilidad que por lo rápido que la ganan (extractos).
  - Ninguna de esas sociedades vive solo de la caza, lo que las acerca algo a un castro, que es agrícola.
- **[RECONSTRUCCIÓN] por analogía débil.**
  - En los hadza, las piezas grandes se cobran en muy pocos días de caza, del 1 al 3 %.
  - La fama de buen cazador refleja solo en parte la habilidad real: es «una señal con ruido» (Stibbard-Hawkes et al. 2018; extracto).
  - En el juego, el **prestigio** de cazador no debería ser igual a su habilidad real.
- **«Más caza y piezas mayores».** Lo que pidió el director tiene apoyo parcial:
  - **[RECONSTRUCCIÓN con base]** la experiencia aumenta los encuentros y el éxito, y pesa más en las tareas difíciles;
  - **[RECONSTRUCCIÓN]** que lleve a presas mayores no es un dato medido, pero encaja: la caza mayor es la que más depende del rastreo, del acercamiento y de organizar a otros;
  - el tamaño de la pieza también depende de la suerte, del método (las batidas rinden más piezas grandes) y de lo que haya en el monte.

  La propuesta para el juego es que la maestría multiplique los encuentros y la probabilidad de cobrar la pieza, con más efecto en la caza mayor, y que el cazador experto **prefiera** presas grandes cuando las encuentra (tabla de maestría).
- **[RECONSTRUCCIÓN] Qué hace mejor un maestro:**
  - leer rastros y saber la edad de una huella;
  - conocer los pasos, las bañas y los comederos según la estación;
  - acercarse sin espantar;
  - elegir la pieza (no gastar esfuerzo en presas que no se pueden cobrar);
  - fabricar o encargar mejores armas y nasas;
  - organizar una batida y enseñar a los jóvenes.

## 4. Dinámica de poblaciones

### 4.1 Modelo propuesto

- **[RECONSTRUCCIÓN] Por zona y especie, cada año simulado:**

  población siguiente = población + nacimientos − muertes naturales (incluido el lobo) − capturas ± migración

  - **Nacimientos:** en la estación de partos, hembras adultas × crías por hembra × (1 − población/K). El último factor frena la cría cuando la zona está llena (crecimiento logístico).
  - **K** depende del bosque de la zona y, en el jabalí, de la bellota de ese año.
  - **Capturas:** capturabilidad × esfuerzo × población. Es la hipótesis clásica de que la captura por esfuerzo es proporcional a la abundancia, que Harley et al. (2001) contrastan en 297 series de pesquerías (extracto). La capturabilidad depende del método y de la maestría.
  - **Migración:** una fracción se mueve hacia las zonas vecinas con menos animales respecto a su K.
- **[RECONSTRUCCIÓN] Referencia de rendimiento sostenible.** El modelo de Robinson y Redford (1991), muy usado en la caza de subsistencia tropical, toma:
  - la producción máxima con la población al 60 % de K;
  - de ella, solo una fracción cazable: el 60, el 40 o el 20 % para especies que viven menos de 5 años, de 5 a 10 o más de 10 (extractos).

  Se le critica que ignora la dependencia de la densidad y que puede **sobrestimar** lo sostenible (extractos). Aquí se usa como **límite prudente**, frente a los cupos de la gestión cinegética actual, que son más altos.
- **[CONSENSO en la ecología citada]** Para el ciervo, la gestión ibérica con datos de 25 años sitúa el rendimiento máximo sostenible hacia la **mitad de K**, y la población crece menos con densidades altas (Carpio et al. 2021, extracto).

### 4.2 Ciervo

- **[RECONSTRUCCIÓN]** Es la presa grande, la preferida de los expertos y la más lenta en recuperarse:
  - crías tardías y pocas (una por año, y no todas las hembras crían);
  - vida larga.

  Es la especie que primero se agotará alrededor del castro si se caza mucho.
- **[RECONSTRUCCIÓN]** Con 2/km² en 11 km² habría unos **22 ciervos** al alcance. El rendimiento prudente (Robinson y Redford, con K = 3,5/km² y λmax = 1,25) sería de **algo más de 1 al año**, y con el 10 % de la tabla, de unos 2.

### 4.3 Corzo

- **[RECONSTRUCCIÓN]** Es más prolífico y más tolerante a los claros y a los bordes de los campos.
  - Con 4/km² habría unos **44 corzos** en 11 km²; el rendimiento prudente sería de unos 6–7 al año, y el de la tabla (20 %), de unos 9.
  - Hoy es menos abundante en el oeste de Galicia que en el este (extracto).

### 4.4 Jabalí

- **[RECONSTRUCCIÓN]** Es muy prolífico y depende de la bellota: los años de mucha bellota disparan la cría (Bieber y Ruf 2005; Servanty et al. 2011; extractos).
  - Con 2,5/km², unos **27 jabalíes** en 11 km²; rendimiento prudente de unos 5–8 al año (según se le aplique la fracción del 40 o del 60 %), y de unos 9–10 con el 35 % de la tabla.
  - Además daña los sembrados, lo que da a su caza un segundo motivo (`caza-pesca-recoleccion-y-fauna.md` §1.4).
  - Con caza intensa, las hembras crían antes y la población responde acelerando su ciclo de vida (Servanty et al. 2011; extracto). Por eso conviene que su λ suba algo cuando baja la densidad.

### 4.5 Liebre, conejo y uro

- **Liebre [RECONSTRUCCIÓN]:** decisión del director (ADR 0009). No se han encontrado densidades gallegas; se propone una población alta que se recupera deprisa (equilibrio).
- **Conejo [SIN VERIFICAR]:** sigue fuera.
- **Uro [SIN VERIFICAR].**
  - Según Günther et al. (2024), el **testimonio más reciente de uro en la península** procede de un yacimiento de **época romana del País Vasco** (resumen y revisiones; extracto). No se ha visto la fecha exacta ni el nombre del yacimiento.
  - No hay restos gallegos de la Edad del Hierro (`../paleoambiente.md`).
  - **Propuesta:** sin uros en el valle del Umia hacia el 300 a. C., como mucho una rareza en las sierras del este, si el director lo quiere.

### 4.6 Depredadores

- **[SIN VERIFICAR] Lobo, datos actuales (extractos):**
  - de 2,97 a 4,38 lobos/100 km² en la provincia de Pontevedra (*Ecología* 18, 2004: 227–238);
  - unas **93 manadas reproductoras** en Galicia (censo de la Xunta de 2021–2022 y censo estatal de 2021–2024).
- **[SIN VERIFICAR] Dieta:** donde abundan los ungulados salvajes (este de Galicia), son el **70 %** de la dieta del lobo, y el corzo es una presa preferida. En el resto pesan más los caballos salvajes y el vacuno (Lagos y Bárcena 2018; extracto). Donde no hay caballos salvajes, la dieta la domina el ganado (Janeiro-Otero et al. 2022; extracto).
- **[RECONSTRUCCIÓN] Para el juego:**
  - el lobo se modela dentro de la mortalidad natural de ciervo, corzo y jabalí;
  - cuando la caza salvaje escasea, aumenta su presión sobre el ganado (ver el riesgo para el ganado en `caza-pesca-recoleccion-y-fauna.md`).

### 4.7 Peces

- **[RECONSTRUCCIÓN] Trucha.** Población logística por tramo de río, con un λ alto y una cría en invierno (meses [SIN VERIFICAR]).
  - En 2–3 ha de agua al alcance habría unas **4000–6000 truchas** de todas las edades y **200–300 kg** de biomasa. A un 15 % al año daría **unos 30–45 kg de pescado vivo al año**.
- **[RECONSTRUCCIÓN] Anguila.** Población que entra desde el mar (no cría en el río). Se repone sola si el curso bajo no se agota.
- **[RECONSTRUCCIÓN] Lamprea, salmón y sábalo.** Carrera anual que llega del mar y no depende de la pesca del castro. La abundancia varía al azar cada año, y solo se pesca en el curso bajo y en su temporada.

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
- **Rendimiento sostenible** de los 11 km² a 45 minutos:
  - unas 13–20 piezas al año entre las tres especies, según el criterio (§4.2–4.4);
  - unas **370 000–630 000 kcal**, es decir, del 18 al 31 % de la carne.
- **Conclusión.**
  - La caza del ADR 0009 (3–10 %) es sostenible en conjunto, sobre todo si el territorio no se comparte. Pero Alto do Castro caza en el mismo valle: hay un castro cada 13 km² en el Lérez (`../castros/castrolandin.md`).
  - Si la caza se centra en el **ciervo**, se agota en pocos años alrededor del castro. Es lo esperable: los cazadores amazónicos agotan primero las presas grandes y de cría lenta alrededor de la aldea (Alvard et al. 1997, primates grandes; extracto).
- **Aviso de calibración para la pesca.**
  - La biblia da a la pesca de río un **1 %** de la energía: unas 320 000 kcal, unos 250–400 kg de pescado vivo al año, según su contenido energético ([SIN VERIFICAR]).
  - Con las densidades de trucha vistas, el Gallo cercano daría solo unos 30–45 kg.
  - Para llegar al 1 % hacen falta el Umia, la anguila y las salidas de temporada. Si no, la cifra realista está más cerca del **0,3–0,5 %** (pregunta 7).

## 5. Cómo se conoce un recurso

- **[RECONSTRUCCIÓN] por analogía etnográfica. Qué miran los cazadores:**
  - **huellas, sendas, arañazos, bañas, nidos y excrementos:** muchas huellas indican abundancia y su ausencia, escasez (síntesis sobre el conocimiento cinegético, citada con Fragoso et al. 2016; extracto);
  - en el Noroeste serían, además, las hozaduras del jabalí, las escodaduras del corzo en los arbolillos, el descortezado y la berrea del ciervo en celo [RECONSTRUCCIÓN].
- **[RECONSTRUCCIÓN] Rastros frente a avistamientos.** En un territorio indígena de 48 000 km² en Guyana, los recorridos con avistamientos **no detectaron una** de las especies más cazadas y **subestimaron otras 12** frente a los rastros (Fragoso et al. 2016; extracto).
  - La causa es que los animales cazados se esconden. Sin ver tapires junto a dos aldeas se habría concluido que estaban extinguidos, y sin embargo había rastros abundantes.
  - **Para el juego:** quien sabe leer rastros estima mejor; quien solo cuenta lo que ve infravalora las especies muy cazadas.
- **[RECONSTRUCCIÓN] Captura por esfuerzo (CPUE).** Rist et al. (2010) compararon dos métodos locales (diarios de campamento y entrevistas semanales a los cazadores) con un método profesional durante 15 meses en Guinea Ecuatorial:
  - los resultados estaban **muy correlacionados**;
  - con los métodos locales se detectaba un **cambio del 20 %** en la CPUE (extracto).

  En el juego, los registros de caza de una temporada bastan para notar una caída clara.
- **[CONSENSO en la ecología de pesquerías] Hiperestabilidad.** La CPUE no siempre es proporcional a la abundancia. Puede seguir alta mientras la población baja, porque los cazadores se concentran en lo que queda (Harley et al. 2001, 297 series; extracto).
  - **Para el juego:** la estimación basada solo en capturas **llega tarde** al agotamiento. Explorar y leer rastros corrige ese sesgo.
- **[RECONSTRUCCIÓN] Agotamiento alrededor de la aldea.**
  - Los piro (Perú) tenían el entorno de su aldea agotado y pasaban más tiempo en zonas más rentables. No evitaban las presas que encontraban por azar en las zonas agotadas, lo que contradice la idea de una conservación consciente (Alvard 1993 y 1994; extractos).
  - Estudios de África central describen un «halo» de caza alrededor de las aldeas, de unos 10 km [SIN VERIFICAR].
- **Propuesta para el diseño (equilibrio):**
  - cada persona guarda su **creencia** sobre cada especie y zona: una cifra y su incertidumbre;
  - la creencia se actualiza con avistamientos, rastros y capturas, y cada observación pesa más cuanto más experto es quien la hace;
  - se comparte al hablar en el castro, con la incertidumbre de quien la cuenta;
  - el organizador ve la **estimación común** y su fiabilidad, nunca la cifra real.

## Implicaciones para el juego

### Lo que ya tiene base o está decidido

1. **Métodos por defecto:**
   - lanza o jabalina en rececho, espera y batida con perros;
   - lazos y hoyos como reconstrucción marcada;
   - en la pesca, anzuelo, nasa, red, fisga y pesca a mano.

   El códice explica que la mayoría son reconstrucción.
2. **Sin cetrería** en ninguna época (§1.3).
3. **Estaciones:**
   - caza mayor en otoño e invierno;
   - lamprea de enero a abril, sábalo de abril a junio y salmón desde finales del invierno, solo en el curso bajo (ADR 0009);
   - trucha y anguila todo el año.
4. **Maestría:** curva con un máximo hacia los 30–40 años y declive lento. Más encuentros y más éxito, con más efecto en la caza mayor; el prestigio de cazador no es igual a la habilidad real (§3).
5. **Poblaciones:**
   - el ciervo es lento y se agota;
   - el corzo, intermedio;
   - el jabalí se recupera deprisa, sigue a la bellota y daña los sembrados;
   - el lobo, dentro de la mortalidad natural y como amenaza para el ganado cuando escasea la caza.
6. **Estimación:** rastros, avistamientos y capturas, con más precisión cuanto más experto es el observador, y con el sesgo de la CPUE (§5).
7. **Contenido:** heridas de caza y muertes de animales, con realismo y sin recrearse (`CLAUDE.md`).

### Preguntas para el director

Las centraliza el estudio. Para una ronda de 3–5, propongo priorizar la 1, la 3, la 4, la 6 y la 7.

1. **El arco en el Hierro castreño:**
   - a) fuera en el Hierro, con nota en el códice; disponible en las épocas con puntas de flecha documentadas (Calcolítico y Bronce) (★ recomendación);
   - b) arma rara de caza menor, marcada como reconstrucción débil;
   - c) método normal de caza.
2. **La honda:**
   - a) fuera;
   - b) solo para pastores y caza menor (aves, liebre), como reconstrucción (★ recomendación);
   - c) arma general de caza y de guerra.
3. **Escala de las poblaciones salvajes:**
   - a) una población por especie para todo el territorio del castro;
   - b) zonas de en torno a 1 km² con migración entre ellas, de modo que la caza vacía primero el entorno del castro y hay que ir más lejos (★ recomendación);
   - c) animal a animal.
4. **Cómo ve el jugador la estimación:**
   - a) en palabras (abundante, normal, escaso, agotado) con una marca de confianza;
   - b) una cifra con su horquilla;
   - c) palabras en la vista de la persona y horquilla en la vista de organizador (★ recomendación).
5. **Pesqueiras de piedra:**
   - a) fuera hasta que se confirme su antigüedad (★ recomendación);
   - b) construibles, marcadas como reconstrucción;
   - c) normales.
6. **Riesgo de heridas en la caza:**
   - a) solo en la caza mayor;
   - b) en todos los métodos, según la presa, el método y la maestría, con el jabalí acorralado como el caso más peligroso (★ recomendación);
   - c) sin heridas.
7. **Peso de la pesca de río (aviso de §4.8):**
   - a) bajar el valor por defecto al 0,5 % de la energía;
   - b) mantener el 1 % contando con el Umia, la anguila y las salidas de temporada;
   - c) que salga de la simulación de poblaciones, con un objetivo de calibración del 0,3–1 % (★ recomendación).

Una pregunta que **no** se plantea: normas de caza para respetar hembras preñadas o crías. No hay pruebas para el Hierro, y la etnografía no muestra un autocontrol sistemático (Alvard). Se propone **no** poner ninguna norma y dejar que actúe solo la demografía, salvo que el director quiera otra cosa.

## Lagunas y preguntas abiertas

**Textos que hay que leer completos.** Fallaron en la nube o no se intentaron; hay que abrirlos desde el PC:

- **Maestría:**
  - Walker et al. 2002: https://www.unm.edu/~robwal/achehunt.pdf (cifras por especie: encuentros y éxito por edad);
  - Gurven et al. 2006: https://www.gurven.anth.ucsb.edu/sites/secure.lsit.ucsb.edu.anth.d7_gurven/files/sitefiles/papers/gurvenetal2006JHE.pdf;
  - Koster et al. 2020: https://pmc.ncbi.nlm.nih.gov/articles/PMC7314517 (curva de habilidad frente a producción).
- **Ciervo:**
  - Carpio et al. 2021: https://peerj.com/articles/10872.pdf (densidades y cuál es cada población);
  - Forsyth et al. 2010, tabla 1 con rm de ciervo: https://newzealandecology.org/nzje/2943/pdf;
  - *Ecología* 17 (2003), Riaño: https://mapa.gob.es/ministerio/pags/Biblioteca/Revistas/pdf%5FREPN%2FECO%5F2003%5F17%5F199%5F206%2Epdf (autores y título).
- **Corzo:**
  - The Deer Initiative (2023): https://thedeerinitiative.co.uk/wp-content/uploads/2024/07/RHMC0773_Cull_Planning_Guide_Oct-2023-V2.pdf;
  - Forestry Commission, Bulletin 105: https://cdn.forestresearch.gov.uk/1992/03/fcbu105.pdf;
  - Costa (1992), *Ecología* 6: 165–185: https://www.mapa.gob.es/ministerio/pags/Biblioteca/Revistas/pdf%5FREPN%2FECO%5F1992%5F6%5F165%5F185%2Epdf.
- **Jabalí:**
  - Servanty et al. 2011: https://oliviergimenez.github.io/pubs/Servantyetal-2011-JPE.pdf;
  - Bieber y Ruf 2005 (volumen y páginas);
  - Csányi 1995: https://pngp.it/sites/default/files/documenti/Pubblicazioni/ibex_journal_mountain_ecology/121-439-1-PB.pdf;
  - nota de la Xunta sobre el jabalí: https://www.xunta.gal/notas-de-prensa/-/nova/021852/xunta-elabora-estudo-sobre-poboacion-xabaril-para-optimizar-medidas-control-especie (comprobar los 2,77/km²).
- **Lobo:**
  - *Ecología* 18 (2004): https://mapa.gob.es/ministerio/pags/Biblioteca/Revistas/pdf%5FREPN%2FECO%5F2004%5F18%5F227%5F238%2Epdf;
  - Lagos y Bárcena 2018 (doi:10.1007/s13364-018-0352-6);
  - Janeiro-Otero et al. 2022: https://www.biometrie.uni-freiburg.de/mitarbeiter/dormann/janeiro-otero-2022-food-webs.pdf.
- **Peces:**
  - Sánchez-Hernández et al. 2012: https://ddd.uab.cat/pub/limnetica/limnetica_a2012v31n2/limnetica_a2012v31n2p273.pdf (densidades de trucha);
  - plan de gestión de la anguila de Galicia: https://servicio.mapa.gob.es/en/pesca/temas/planes-de-gestion-y-recuperacion-de-especies/plan%20de%20gesti%C3%B3n%20anguila_Galicia_tcm38-282063.pdf;
  - AZTI: https://www.azti.es/wp-content/uploads/2026/03/Informe-Tecnico-IM-25-diadromas.pdf;
  - monografía del MITECO con la cifra de Asturias: https://www.miteco.gob.es/content/dam/miteco/es/biodiversidad/temas/conservacion-de-especies-amenazadas/cap01_tcm30-99754.pdf.
- **Pesca antigua:**
  - Casal Fernández 2023: https://www.aranzadi.eus/fileadmin/docs/Munibe/maa20237401.pdf;
  - su nota del museo: https://musarqourense.xunta.gal/sites/default/files/doc/peza_mes/pm_2025_01_castelan_0.pdf (resolver la contradicción sobre las pesas del interior);
  - Carrillo Boutureira 1999: https://dialnet.unirioja.es/descarga/articulo/2507493.pdf.
- **Arco e iconografía:**
  - Quesada Sanz 1989: https://tp.revistas.csic.es/index.php/tp/article/download/593/614/668;
  - Vilar Pedreira 2014: https://iem.gal/docs/REM/REM_12-13/06.pdf.
- **Uro:** Günther et al. 2024, tabla de muestras: https://cdn.elifesciences.org/articles/93076/elife-93076-v2.pdf (yacimiento y fecha del uro más reciente).
- **Estimación:**
  - Fragoso et al. 2016 (PMC4830449);
  - Rist et al. 2010;
  - Harley et al. 2001;
  - Robinson y Redford 1991 (páginas: 415–429 o 415–444, según la fuente).

**Datos que faltan:**

- **Honda y puntas de flecha** en castros del Noroeste: buscar en las memorias de excavación (Chao Samartín, Castromao, Elviña) y en estudios de armamento castreño.
- **Densidad del corzo y la liebre en el oeste de Galicia**, y fecha de los foxos do lobo.
- **Valores energéticos** de la carne de caza y del pescado de río (FoodData Central o BEDCA).
- **Pasaje de Estrabón sobre los hurones** (¿III 2, 6?) y relectura de III 3, 7 buscando la caza.

## Fuentes

### Ya comprobadas en otros documentos de la biblia

- Estrabón, *Geografía* III 3, 6; III 3, 7; III 4, 15 (Loeb, LacusCurtius). Ver `caza-pesca-recoleccion-y-fauna.md` y `guerra-creencias-y-comercio.md`.
- Adán Álvarez (2003); Liesau y García (2005); Fernández Rodríguez y Rodríguez López (1996). Ver `caza-pesca-recoleccion-y-fauna.md`.
- Parcero Oubiña (2000), territorios a 15 y 45 minutos y densidad de castros. Ver `../castros/castrolandin.md`.

### Consultadas en esta sesión solo por extractos del buscador

Su contenido está [SIN VERIFICAR] hasta leer el texto completo.

**Maestría y etnografía de la caza**
- Koster, J. et al. (2020). «The life history of human foraging: Cross-cultural and individual variation». *Science Advances* 6(26): eaax9070. doi:10.1126/sciadv.aax9070. (El encargo lo situaba en *eLife*; está en *Science Advances*.)
- Walker, R.; Hill, K.; Kaplan, H.; McMillan, G. (2002). «Age-dependency in hunting ability among the Ache of eastern Paraguay». *Journal of Human Evolution* 42(6): 639–657. doi:10.1006/jhev.2001.0541.
- Gurven, M.; Kaplan, H.; Gutierrez, M. (2006). «How long does it take to become a proficient hunter? Implications for the evolution of extended development and long life span». *Journal of Human Evolution* 51: 454–470.
- Stibbard-Hawkes, D.; Attenborough, R. D.; Marlowe, F. W. (2018). «A noisy signal: To what extent are Hadza hunting reputations predictive of actual hunting skills?». *Evolution and Human Behavior* 39(6): 639–651. Cita a Hawkes et al. (1991) y a Wood y Marlowe (2013) para la frecuencia de piezas grandes.
- Alvard, M. S. (1993). «Testing the "ecologically noble savage" hypothesis: interspecific prey choice by Piro hunters of Amazonian Peru». *Human Ecology* 21. doi:10.1007/BF00891140. Trabajo de 1994 en *Human Nature* y Alvard et al. (1997), «The sustainability of subsistence hunting in the Neotropics», *Conservation Biology*, vistos por sus registros.

**Arqueología, iconografía y textos**
- Quesada Sanz, F. (1989). «La utilización del arco y las flechas en la cultura ibérica». *Trabajos de Prehistoria* 46: 161–201. doi:10.3989/tp.1989.v46.i0.593.
- Vilar Pedreira, X. L. (2014). «Escenas de caza nos petróglifos galegos e portugueses». *Revista de Estudos Miñoranos* 12–13: 119–134. https://iem.gal/docs/REM/REM_12-13/06.pdf
- Casal Fernández, L. (2023). «Ancient river fishing utensils in the northwest of the Iberian Peninsula: the Miño river basin between the 4th century BC and the 4th century AD». *Munibe Antropologia-Arkeologia* 74: 105–120. doi:10.21630/maa.2023.74.01.
- Casal Fernández, L. (2025). «Equipamento pesqueiro fluvial antigo». Peza do mes, xaneiro de 2025. Museo Arqueolóxico Provincial de Ourense. https://musarqourense.xunta.gal/sites/default/files/doc/peza_mes/pm_2025_01_castelan_0.pdf
- Carrillo Boutureira, F. (1999). «La actividad pesquera en la Galicia de los ss. IX-XIII, a través de la diplomática medieval y la toponimia actual». *Anuario Brigantino* 22 [páginas SIN VERIFICAR].
- Prummel, W. (1997). «Evidence of hawking (falconry) from bird and mammal bones». *International Journal of Osteoarchaeology* 7(4): 333–338.
- ZBSA (2018). *Raptor and Human* (solo el índice; título completo y editores SIN VERIFICAR). https://zbsa.eu/wp-content/uploads/2018/08/Inhaltsverzeichnis-Raptor-and-Human.pdf
- Arriano, *Cinegético* (h. 150 d. C.). Traducción inglesa: *Arrian on coursing* (1831), Project Gutenberg 78013.
- Plinio, *Historia natural* IX 68 (cap. 32): el salmón de río de Aquitania, preferido a todos los peces de mar (traducción de Rackham; extracto). Analogía atlántica de la Galia.
- Günther, T. et al. (2024). «The genomic legacy of aurochs hybridisation in ancient and modern Iberian cattle». *eLife* 13: RP93076.

**Ecología de poblaciones y gestión**
- Carpio, A. J.; Barasona, J. A.; Acevedo, P.; Fierro, Y.; Gortázar, C.; Vigal, C.; Moreno, Á.; Vicente, J. (2021). «Assessing red deer hunting management in the Iberian Peninsula: the importance of longitudinal studies». *PeerJ* 9: e10872. doi:10.7717/peerj.10872.
- Forsyth, D. M. et al. (2010). «Population dynamics and resource use of red deer after release from harvesting in New Zealand». *New Zealand Journal of Ecology* 34(3): 277–287.
- Servanty, S. et al. (2011). «Influence of harvesting pressure on demographic tactics: implications for wildlife management». *Journal of Applied Ecology* 48(4): 835–843. doi:10.1111/j.1365-2664.2011.02017.x.
- Bieber, C.; Ruf, T. (2005). «Population dynamics in wild boar *Sus scrofa*: ecology, elasticity of growth rate and implications for the management of pulsed resource consumers». *Journal of Applied Ecology* [volumen y páginas SIN VERIFICAR].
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
- AZTI (2026). Informe técnico sobre especies diádromas (densidad de anguila; ámbito sin aclarar).

**Estimación de recursos**
- Fragoso, J. M. V.; Levi, T.; Oliveira, L. F. B.; Luzar, J. B.; Overman, H.; Read, J. M.; Silvius, K. M. (2016). «Line transect surveys underdetect terrestrial mammals: implications for the sustainability of subsistence hunting». *PLoS ONE* 11(4): e0152659.
- Rist, J.; Milner-Gulland, E. J.; Cowlishaw, G.; Rowcliffe, M. (2010). «Hunter reporting of catch per unit effort as a monitoring tool in a bushmeat-harvesting system». *Conservation Biology* 24(2): 489–499.
- Harley, S. J.; Myers, R. A.; Dunn, A. (2001). «Is catch-per-unit-effort proportional to abundance?». *Canadian Journal of Fisheries and Aquatic Sciences* 58(9): 1760–1772. doi:10.1139/cjfas-58-9-1760.
