# Paleoambiente del Noroeste · Clima, vegetación, fauna, costa y ríos

> **Ámbito:** Galicia y su entorno inmediato, del Mesolítico final a la época romana inicial. Épocas usadas en este documento: **Mesolítico final y Neolítico** (c. 5500–2850 a. C.; sin cultivos antes de c. 4500), **Calcolítico** (c. 2850–2200 a. C.), **Bronce** (c. 2200–800 a. C., con el Bronce Final atlántico c. 1200–800 a. C.), **Hierro**, con su fase final (c. 800 a. C. – conquista efectiva, c. 19 a. C.) y **época romana inicial** (desde c. 19 a. C. hasta c. 100 d. C.). Las fronteras son orientativas; ver `cronologia.md`.
>
> **Conversión de fechas:** los estudios paleoambientales dan las fechas en años "cal BP" (calibrados antes de 1950). Para pasarlas a a. C. se resta 1950: 4,2 ka cal BP ≈ 2250 a. C.; 2,8 ka ≈ 850 a. C.
>
> **Nota de verificación (9-12-2026):** en esta sesión la lectura directa de páginas (WebFetch) fallaba para todos los dominios, incluidos digital.csic.es, core.ac.uk y es.wikipedia.org. Las fuentes se comprobaron con el buscador (registros bibliográficos, resúmenes y extractos de tablas). Lo no cotejado lleva **[SIN VERIFICAR]** y no debe pasar al juego hasta comprobarse (`README.md`).

## Resumen

- **Clima:** el Noroeste tiene hoy un clima oceánico templado y lluvioso: unos 15 °C de media anual y 1000 mm de lluvia en la costa coruñesa, 12 °C y unos 50 días de helada en la meseta de Lugo, unos 1800 mm en Santiago y un valle del Miño más seco y cálido (Ourense, unos 810 mm). Las variaciones holocenas reconstruidas en la región son **pequeñas** (del orden de 1 °C) y los grandes "eventos" climáticos del Holoceno (8,2, 4,2 y 2,8 ka) se ven **débiles o difusos** en las turberas gallegas.
- **Vegetación:** tras una fase inicial de pino y abedul, el Holoceno medio es el tiempo del **robledal atlántico** con abedul en la montaña. La huella humana aparece pronto (desde hace unos 7600 años) y el bosque retrocede **por fases**, con el **fuego** como herramienta: claros pastorales neolíticos, presión ganadera e incendios en el Bronce, **deforestación agrícola desde la Edad del Hierro** y máxima destrucción en época romana y altomedieval. Los **brezales** (*Ericaceae*) y tojales (*Fabaceae*) que hoy cubren el monte gallego son en buena parte herencia de ese fuego.
- **Castaño:** **debate abierto** entre quienes lo consideran autóctono en refugios del norte peninsular y quienes ven en Roma su gran expansión. Lo prudente es: presencia rara y dispersa antes de Roma, cultivo extendido después.
- **Fauna:** ciervo, corzo y jabalí son la caza de todas las épocas; el **uro** está documentado en el Mesolítico gallego, pero su pervivencia posterior es incierta; el **oso** está en las sierras orientales. El ganado vacuno, ovino, caprino y porcino es el de los castros; el **caballo doméstico** llega a la península hacia el 1850 a. C.; la **gallina** llega a Europa en el I milenio a. C. y no hay datos gallegos; el **gato doméstico** es romano.
- **Costa:** el mar subió muy deprisa en el Holoceno inicial e inundó los valles fluviales, formando las **rías**. Hacia el 5000 a. C. estaba unos **5–7 m por debajo** del actual y alcanzó un nivel cercano al de hoy hacia el **II milenio a. C.** Desde el Bronce, la costa del juego es casi la actual **sin rellenos ni puertos modernos**, con estuarios menos colmatados y sistemas de barrera, laguna y duna en evolución.
- **Viento (§1.3):** en la estación más cercana con rosa de vientos (Santiago), la lluvia y los temporales de invierno llegan con el **sur-suroeste** (S a OSO, cerca de un tercio del tiempo en enero); el oeste puro es escaso. El nordés es del verano; en pleno invierno, el tiempo seco trae viento flojo del ESE. En Castrolandín, el borde oeste, sin parapeto, es el más expuesto. Que los castreños eligieran el sitio de sus casas por el abrigo es [RECONSTRUCCIÓN].
- **Ríos:** régimen pluvial, con crecidas de octubre a enero y estiaje en julio–agosto. Hay que quitar todos los **embalses** del s. XX. El Limia es el "río del olvido" de las fuentes romanas.
- **El monte que vuelve (§2.5, directriz 0057):** un campo que se deja sobre suelo ácido se cierra de tojo, retama y brezo en unos 5–8 años; con bosque cerca, el abedul y el roble asoman a los 8–20 años y forman bosquete a los 15–40. Sin semilla cerca, o con fuego o ganado, se queda en tojal y brezal. Anclas leídas: el fuego como freno de la sucesión (Izco et al. 2006), los 21–41 años de descanso de las estivadas modernas (Cabana 2009) y las 3–5 t de matorral por hectárea y año (Rigueiro et al. 2002). Los años de cada etapa y el cierre de los senderos (2–5 años sin paso) son **[RECONSTRUCCIÓN]**.

## Parámetros para la simulación

### Clima de referencia actual (para calibrar el calendario)

Valores normales de AEMET. "v" = valor comprobado en la tabla de la estación; "r" = **[RECONSTRUCCIÓN]** por interpolación suave entre los valores comprobados y ajustada a la media anual comprobada. Los valores "r" deben sustituirse por los de la tabla completa (CSV de AEMET en datos.gob.es, ver `zonas-y-geologia.md`) antes de fijar el equilibrio.

| Mes | A Coruña (costa, 57 m, 1981–2010) T media °C | Lugo Aeropuerto (interior, 442 m, 1985–2010) T media °C | Lugo, días de helada | Ourense (valle, 146 m, 1981–2010) lluvia mm |
|---|---|---|---|---|
| Enero | 10,8 v | 6,2 v | 11,5 v | 88,9 v |
| Febrero | 11,1 v | 7,3 r | 10,7 v | 65,6 v |
| Marzo | 12,3 r | 9,0 r | 6,5 r | 59,0 v |
| Abril | 13,0 r | 10,2 r | 2,5 r | 71,7 v |
| Mayo | 15,0 r | 12,8 r | 0,5 r | 63,5 v |
| Junio | 17,3 r | 16,0 r | 0 v | 35,7 v |
| Julio | 19,0 v | 18,2 v | 0 v | 19,9 v |
| Agosto | 19,6 v | 18,4 r | 0 v | 21,5 v |
| Septiembre | 18,7 r | 16,5 r | 0 v | 56,8 v |
| Octubre | 16,4 r | 13,0 r | 1,5 r | 111,9 v |
| Noviembre | 13,4 r | 9,2 r | 6,2 r | 103,0 v |
| Diciembre | 11,6 r | 6,8 r | 10,2 v | 111,5 v |
| **Año** | **14,8 v** | **12,0 v** | **49,6 v** | **811,3 v** |

Otros valores comprobados (AEMET):

| Estación | Dato | Valor | Certeza |
|---|---|---|---|
| A Coruña (1387) | Lluvia: enero / febrero / agosto / año | 112 / 88 / 35 / 1014 mm | [CONSENSO] (dato instrumental) |
| A Coruña (1387) | Días de lluvia ≥ 1 mm: enero / agosto / año | 14,0 / 5,7 / c. 130 | [CONSENSO] |
| A Coruña (1387) | Días de helada en enero | 0,1 (lectura de columna deducida del orden estándar de la tabla) | [SIN VERIFICAR] (lectura de columna) |
| Santiago Aeropuerto (1428, 370 m) | T media enero / julio / año | 7,7 / 18,6 / 13,0 °C | [CONSENSO] |
| Santiago Aeropuerto (1428) | Lluvia enero / julio / año; días de lluvia al año; días de helada (enero / año) | 210 / 43 / 1787 mm; 139,5; 4,1 o 4,5 / 13,3 | [CONSENSO], salvo las heladas de enero [SIN VERIFICAR]: la lectura del 19-12-2026 (`../informes/pc-fuentes-2026-12-19.md`, con la tabla mensual completa) da 4,5, pero entonces los meses suman 13,8 y no los 13,3 del año; 4,1 coincide con la mínima media de enero. Volver a mirar la columna en el PC |
| Lugo Aeropuerto (1505) | Lluvia enero / julio / año; días de lluvia enero / julio / año | 114 / 34 / 1052 mm; 14,0 / 4,6 / 126,3 | [CONSENSO] |
| Lugo Aeropuerto (1505) | Días de niebla al año | c. 94 | [SIN VERIFICAR] (lectura de columna) |
| Ourense (1690A) | T media / máx. media / mín. media en enero | 8,0 / 12,7 / 3,4 °C | [CONSENSO] |
| Ourense (1690A) | T media de julio | — | [SIN VERIFICAR] (no se obtuvo la fila) |

### Clima por época (anomalía respecto a 1981–2010)

| Época | Temperatura media anual | Precipitación | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Base preindustrial (corrección previa a todo lo demás) | −0,5 °C (−0,3 a −1,0 °C) | — | [SIN VERIFICAR] | Las normales 1981–2010 ya incluyen parte del calentamiento reciente; falta una cifra regional comprobada. |
| Mesolítico final y Neolítico (5500–2850 a. C.) | 0 °C (−0,5 a +1,0) | +5 % (0 a +15 %) | [DEBATIDO] | Óptimo térmico en la ría de Vigo (8,0–6,0 ka BP); el polen apunta a veranos más frescos y húmedos en la zona atlántica entre 8 y 4 ka (Liu et al. 2023), los quironómidos no coinciden. |
| Calcolítico y Bronce Antiguo (2850–1800 a. C.) | −0,2 °C (−1,0 a +0,5) | −5 % (−15 a +5 %) [RECONSTRUCCIÓN sin base regional] | [DEBATIDO] | Schirrmacher et al. describen en el **sur** peninsular un evento 4,2 ka sobre todo estival, con lluvia invernal probablemente constante, y un declive del suroeste posterior al 2850 a. C. ligado a la bajada de la lluvia invernal a largo plazo; no es trasladable a Galicia, donde el evento apenas se ve (Mighall et al. 2023). |
| Bronce Medio y Final (1800–850 a. C.) | −0,3 °C (−1,0 a +0,3) | — | [RECONSTRUCCIÓN] | Alternancia de fases frías y cálidas en la turbera de mercurio (Martínez Cortizas et al. 1999), sin cifras comprobadas. |
| Transición Bronce–Hierro y evento 2,8 ka (c. 850–700 a. C.) | −0,5 °C (−1,0 a 0) | ±10 % (variante fría y húmeda o seca) | [DEBATIDO] | Frío y húmedo en Irlanda hacia 750 a. C.; seco en el lago de Ocelo (Trevinca) 800–200 a. C.; difuso en el Xistral. |
| Hierro I (c. 700–400 a. C.) | 0 °C (−0,5 a +0,5) | — | [RECONSTRUCCIÓN] | Sin registro regional con cifras; vuelta gradual a valores medios tras el evento 2,8 ka. |
| Hierro II (c. 400–250 a. C.) | +0,3 °C (−0,3 a +1,0) | — | [RECONSTRUCCIÓN] | Transición al Período Cálido Romano. |
| Período Cálido Romano (250 a. C. – 450 d. C.) | +0,5 °C (0 a +1,0) | — | [CONSENSO] en su existencia / [RECONSTRUCCIÓN] en la cifra | Flujo polínico alto en la ría de Vigo, 250 a. C. – 450 d. C.; variaciones de baja amplitud, del orden de 1 °C (Desprat et al. 2003). |
| Variabilidad interanual | desviación típica de la T anual ≈ 0,6 °C; de la lluvia anual ≈ 20 % | — | [RECONSTRUCCIÓN] / [SIN VERIFICAR] | Para generar años buenos y malos; sin cifra regional comprobada. |

### Paisaje, costa y especies por época

| Parámetro | Mesolítico final y Neolítico (5500–2850; cultivos desde c. 4500) | Calcolítico (2850–2200) | Bronce (2200–800) | Hierro y fase final (800 a. C. – c. 19 a. C.) | Romana inicial (desde c. 19 a. C.) | Certeza |
|---|---|---|---|---|---|---|
| Cobertura forestal en tierras bajas y medias | 80 % (65–95) | 65 % (50–80) | 55 % (40–70) | 40 % (25–55) | 35 % (20–50) | [RECONSTRUCCIÓN]: la **tendencia** es [CONSENSO]; las cifras son una propuesta de equilibrio |
| Brezal y tojal (monte abierto) | 5 % | 15 % | 20 % | 30 % | 30 % | [RECONSTRUCCIÓN] |
| Cultivos y prados | <2 % | 3 % | 5 % | 10–15 % | 15 % | [RECONSTRUCCIÓN] |
| Nivel relativo del mar respecto al actual | −7 m o más hasta c. 3750 a. C. (−9 a −5; Bao et al. 2007, laguna de Traba) | −3 m (−5 a −1) [RECONSTRUCCIÓN por interpolación; revisar con Leorri et al. 2013] | −0,5 m (−1,5 a 0) | 0 m (−1 a 0) | 0 m | [DEBATIDO] (ver apartado 4) |
| Castaño | ausente o testimonial | testimonial | testimonial | raro | en expansión | [DEBATIDO] |
| Uro | probable | posible, como rareza | incierto | muy incierto | no | [RECONSTRUCCIÓN] sobre un dato mesolítico [CONSENSO] |
| Caballo doméstico | no | no | en la península al menos desde c. 1850 a. C.; en Galicia, seguro solo en el Bronce Final | sí | sí | [CONSENSO] en la península (Lira Garrido et al. 2025) / [RECONSTRUCCIÓN] en Galicia antes del Bronce Final |
| Gallina | no | no | no | solo al final y como rareza | posible | [RECONSTRUCCIÓN] / [SIN VERIFICAR] en Galicia |
| Gato doméstico | no | no | no | no | desde época romana | [RECONSTRUCCIÓN] sobre un estudio genómico de 2025 (De Martino et al.) |

## 1. Clima

### 1.1 El clima actual como referencia

- **[CONSENSO]** Los valores normales de AEMET (tablas arriba) dibujan tres climas útiles para el juego:
  - **Costa atlántica norte** (A Coruña): inviernos suaves (enero 10,8 °C), heladas casi inexistentes, verano templado (agosto 19,6 °C), unos 1000 mm y unos 130 días de lluvia al año.
  - **Interior norte y montaña media** (Lugo, 442 m; Santiago, 370 m): inviernos frescos (6–8 °C en enero), **heladas** frecuentes en Lugo (unos 50 días al año, más de 10 en cada mes de diciembre a febrero), mucha **niebla** (unos 94 días al año en Lugo) y lluvias abundantes; Santiago es de lo más lluvioso (unos 1800 mm).
  - **Valle del Miño** (Ourense, 146 m): más seco (unos 810 mm) y con un **verano muy seco** (unos 20 mm en julio y agosto).
- **[CONSENSO]** En todas las estaciones el máximo de lluvia va de **octubre a enero** y el mínimo, de **junio a agosto**. Esto encaja con el calendario agrícola de `04-hierro-castreno/economia-dieta-y-calendario.md` (siega en julio con tiempo seco; siembra de otoño con las primeras lluvias).
- **[RECONSTRUCCIÓN]** La montaña oriental y la dorsal (por encima de 800–1000 m) serían más frías y nivosas que Lugo; no se han comprobado cifras de estaciones de montaña en esta sesión.

### 1.2 Tendencias holocenas

- **Holoceno inicial y evento 8,2 ka** (c. 6250 a. C.):
  - **[CONSENSO]** En la turbera de **Pena da Cadela** (sierra del Xistral, 970 m), el clima y el fuego fueron los principales motores del cambio de vegetación en el Holoceno inicial y medio, con un **retroceso breve del bosque hacia 8,2 ka cal BP** (Mighall et al. 2023).
- **Óptimo climático del Holoceno medio:**
  - **[DEBATIDO]** Un sondeo multiproxy de la **ría de Vigo** sitúa un **óptimo térmico entre 8,0 y 6,0 ka BP**, cuando el nivel del mar se estabilizaba (estudio citado en la bibliografía de nivel del mar; autoría [SIN VERIFICAR]).
  - **[DEBATIDO]** La reconstrucción polínica de 117 sitios ibéricos de Liu et al. (2023) encuentra que entre 8 y 4 ka la **zona atlántica tenía veranos más frescos y más humedad**, y advierte de que las temperaturas de verano reconstruidas con **quironómidos** (larvas de mosquito en lagos; Muñoz Sobrino et al. 2013; Tarrats et al. 2018) **no coinciden** con las del polen en los mismos sitios. Para el juego: un Neolítico templado y húmedo, sin una anomalía térmica clara.
- **Evento 4,2 ka** (c. 2250 a. C.):
  - **[DEBATIDO]** A escala ibérica se describe una **aridificación de largo plazo** con el evento 4,2 ka superpuesto, y un descenso de la lluvia invernal que pudo influir en una crisis demográfica del suroeste (Schirrmacher et al. [referencia completa SIN VERIFICAR]); sus autores reconocen que su manifestación en la península es poco clara por falta de archivos bien fechados. Ojo: su registro es del sur peninsular; el evento 4,2 ka fue allí sobre todo estival y el declive del suroeste es posterior al 2850 a. C. (versión aceptada de la Universidad de Berna, 2020).
  - **[CONSENSO]** En el Xistral, los eventos **4,2 y 2,8 ka están "menos definidos"** (Mighall et al. 2023). En Galicia no se ha encontrado un estudio que ligue una sequía de 4,2 ka con cambios sociales del Calcolítico o el Bronce.
- **Neoglacial y Bronce:**
  - **[CONSENSO]** La turbera estudiada por Martínez Cortizas et al. (1999) registra unos 4000 años radiocarbónicos de depósito de mercurio; los periodos **fríos** acumulan más mercurio y los **cálidos**, menos, lo que permite identificar fases frías y cálidas.
  - **[SIN VERIFICAR]** Las cifras de temperatura de esa curva y la cronología exacta de sus fases frías en el Bronce no se han podido cotejar.
- **Evento 2,8 ka y transición Bronce–Hierro** (c. 850–700 a. C.):
  - **[DEBATIDO]** Hay señales contradictorias:
    - en las turberas irlandesas, el 2,8 ka es un cambio **frío y húmedo** hacia el 750 a. C.;
    - en el lago de **Ocelo** (Pena Trevinca, Galicia), un resumen de congreso (EGU 2025) liga el intervalo 800–200 a. C. al final del evento con condiciones **secas**;
    - en el Xistral, el evento apenas se distingue (Mighall et al. 2023).
  - **[DEBATIDO]** En la ría de Vigo, Desprat et al. (2003) describen una **reducción del bosque en dos pasos desde el 975 a. C.** y la atribuyen sobre todo al **clima**, aunque en su discusión ligan a la acción humana que el bosque no se recuperase desde c. 950 a. C.; otros registros atribuyen la deforestación de esa época a la **actividad humana** (apartado 2.3).
- **Período Cálido Romano:**
  - **[CONSENSO]** En la ría de Vigo, el flujo de polen es alto entre **250 a. C. y 450 d. C.**, interpretado como el Período Cálido Romano; el método detecta variaciones de **baja amplitud (en torno a 1 °C)** (Desprat et al. 2003). El mismo estudio sitúa el Período Cálido Medieval en 950–1400 d. C. y la Pequeña Edad de Hielo en 1400–1860 d. C.

### 1.3 El viento de lluvia, el viento frío y el abrigo de las casas (Castrolandín; Iria, 24-12-2026)

Lo pide el criterio «abrigo» de los solares (`../diseno/construccion.md` §5.8), que tenía el viento [SIN VERIFICAR]. **Nota de verificación:** desde la nube no abren `aemetblog.es`, `repositorio.aemet.es`, `meteo-estaticos.xunta.gal` ni `www.redalyc.org` (no resuelven). Lo de AEMET y de las rías se ha visto **solo en los extractos del buscador**; queda en `../tareas-pc.md` §4, punto 26. Sí se leyó entero Carballo Arceo (1990), en la web de *Trabajos de Prehistoria*.

**Parámetros para la simulación:**

| Parámetro | Valor | Rango | Certeza | Fuente |
|---|---|---|---|---|
| Viento de la lluvia y de los temporales (otoño–invierno) | del **SSO** | S–OSO (enero: S 10,2 %, SSO 14,5 %, OSO 9,6 % del tiempo; O 4,9 %) | [CONSENSO] para el clima actual de Santiago; llevarlo a Castrolandín y al 300 a. C., [RECONSTRUCCIÓN] (no hay rosa de vientos de Cuntis y el relieve cambia mucho el viento local) | AEMET, *Climatología aeronáutica de Santiago* (LEST, 370 m, 1998–2011), tablas mensuales de viento leídas desde el PC el 26-12-2026 (`../informes/pc-fuentes-2026-12-26-a.md`, punto 26). AEMET Galicia (2017), *leído*: los vientos más húmedos son los del suroeste y mandan el relieve y la exposición; **no contiene** la frase «SW en las Rías Baixas y NW en las Altas» que se le atribuía por un extracto |
| Viento seco del verano | del **N–NNE** (nordés) | N–NE (julio–agosto: N y NNE algo más del 31 % del tiempo) | [CONSENSO] para Santiago hoy | AEMET, *Climatología aeronáutica de Santiago* (LEST, 370 m, 1998–2011), tablas mensuales de viento leídas desde el PC el 26-12-2026 (`../informes/pc-fuentes-2026-12-26-a.md`, punto 26) |
| Viento seco de pleno invierno | del **ESE**, flojo | E–SE (diciembre: ESE 14,3 %) | [CONSENSO] para Santiago hoy; para Castrolandín, [RECONSTRUCCIÓN]. Sustituye al «NE frío de invierno», que era conocimiento general sin rosa de vientos | AEMET, *Climatología aeronáutica de Santiago* (LEST, 370 m, 1998–2011), tablas mensuales de viento leídas desde el PC el 26-12-2026 (`../informes/pc-fuentes-2026-12-26-a.md`, punto 26) |
| En Castrolandín, el lado abierto al viento de lluvia | **el oeste**: sin parapeto y en fuerte pendiente hacia el Gallo y Cuntis | — | [CONSENSO] el parapeto; [RECONSTRUCCIÓN] el viento | Parapeto de unos 7 m «salvo al oeste» (Ayán coord. 2002: 51, *leído*; `castros/castrolandin.md` §4). El Umia baja hacia el SO, a la ría de Arousa: el valle abre el paso al SO [RECONSTRUCCIÓN geográfica] |
| Sombra del parapeto sur a mediodía en pleno invierno | unas **2,2 veces su altura por dentro** | — | [CONSENSO] (geometría) | A 42,6° N el sol del solsticio de invierno sube unos 24° a mediodía (90 − 42,6 − 23,4); 1 / tan 24° ≈ 2,2. La altura del parapeto **por dentro** de la croa no está medida: los 7 m serían por fuera [SIN VERIFICAR] |

**Desarrollo:**
- **[CONSENSO] para Santiago (corregido el 26-12-2026).** En el Noroeste las lluvias de otoño e invierno llegan con los frentes atlánticos. En Santiago, la estación con rosa de vientos más cercana a Cuntis (unos 30 km), en enero sopla del S al OSO cerca del 34 % del tiempo, con el **SSO** al frente, y de ahí vienen los vientos más fuertes; el oeste puro no pasa del 5 %. En verano mandan el N y el NNE (**nordés**). En diciembre, con tiempo seco, es frecuente un viento flojo del ESE. Antes decía «SO, rango O–S» por extractos; la frase atribuida a AEMET sobre las Rías Altas no está en su texto y se retira. *Ciencias Marinas* sigue sin leer.
- **[RECONSTRUCCIÓN] El clima de hace 2300 años:** se supone el mismo régimen de vientos que hoy. Los cambios del Período Cálido Romano (§1.2) son de poca amplitud y no hay ningún dato de que la dirección dominante fuera otra.
- **[CONSENSO] Lo que dicen los castros sobre su orientación:** en la cuenca media del Ulla, vecina de la de Cuntis, Carballo Arceo (1990: 185–186, *leído*) define la orientación de un castro por los intereses económicos y estratégicos: en al menos el 92 % de los castros la puerta coincide con las tierras de cultivo, y en el 82 % además con la zona de más visibilidad. **No menciona el viento ni el sol** como factor de emplazamiento. No he encontrado ningún estudio del Noroeste que mida que los castros busquen la solana o el abrigo del viento; en la biblia, Alberro ve un predominio de puertas al S y SE y González Ruibal lo lee como cosmológico (`04-hierro-castreno/arquitectura-y-yacimientos.md` §2, [DEBATIDO]).
- **[RECONSTRUCCIÓN] Dentro de la croa, por sentido común y por la analogía de toda casa con hogar abierto:** al elegir sitio para una casa sí pesan el viento y el sol, aunque el castro como conjunto se eligiera por la tierra, la vista y la defensa. Para Castrolandín:
  - **Contra el viento de lluvia (S–SO, sobre todo SSO; corregido el 26-12-2026):** el lado expuesto es el **sur-suroeste y suroeste** antes que el oeste. El borde oeste, sin parapeto y abierto al valle, sigue recibiendo el SO y el OSO; el parapeto sur frena el SSO. Lo mejor, el lado norte y noreste, por dentro. Cómo se reparte en cada solar depende del relieve de la croa: [RECONSTRUCCIÓN].
  - **Contra el viento seco (N–NNE en verano, ESE flojo en invierno):** pesa poco para la casa; abriga el parapeto norte y el este, por dentro.
  - **El sol de invierno:** pega en lo que mira al sur. Una casa **pegada al parapeto norte** tiene el abrigo del norte y el sol de cara; una **pegada al parapeto sur** queda a su sombra en pleno invierno, hasta unas 2,2 veces la altura de ese parapeto por dentro.
  - Que el grupo norte de cabañas esté donde está (§5.1 bis de la ficha) **no prueba** nada de esto: no conocemos el orden en que se hicieron ni por qué.
- **Para el juego** (criterio «abrigo», `construccion.md` §5.8): a favor, cerca del parapeto norte o este y lejos del borde oeste; en contra, el borde oeste y la franja de sombra del parapeto sur. El códice lo dice como [RECONSTRUCCIÓN]: no hay ningún dato de que los castreños eligieran así el sitio de sus casas.

## 2. Vegetación

### 2.1 Bosque del Holoceno inicial y medio

- **[CONSENSO]** En las sierras gallegas, el Holoceno muestra una **fase breve de abedul** seguida de la gran **expansión del robledal**, mientras el **pino** declina poco a poco (Santos Fidalgo et al. 1997, citado por el buscador [título SIN VERIFICAR]).
- **[CONSENSO]** En el humedal costero de **Ponzos** (Gómez-Orellana, Ramil-Rego et al., *Boreas*), aparecen en el Holoceno inicial y medio árboles que hoy ya no crecen allí de forma natural: **pino, tilo y carpe** (*Pinus*, *Tilia*, *Carpinus*). No se ha comprobado la fecha de su desaparición local.
- **[RECONSTRUCCIÓN]** Para el Neolítico del juego: **robledal atlántico** (*Quercus robur*) dominante en tierras bajas y medias, con avellano, abedul en la montaña y en suelos pobres, alisos y sauces en los ríos, y pinos y tilos ya escasos. Sin datos comprobados sobre el haya (*Fagus*) en Galicia: en el Cantábrico oriental se extiende desde unos 3300 cal BP (turbera de Zalama), pero su presencia en Galicia por épocas queda **[SIN VERIFICAR]**.

### 2.2 Primeras huellas humanas y uso del fuego (Neolítico–Bronce)

- **[CONSENSO]** Una síntesis del Noroeste citada junto al registro del Xistral sitúa los primeros **indicadores de impacto humano hacia 7600 cal BP** (c. 5650 a. C.), su **aumento hacia 4500 cal BP** (c. 2550 a. C.) y fases de deforestación generalizadas **desde época romana** [atribución exacta SIN VERIFICAR].
- **[CONSENSO]** En **Campo Lameiro** (Pontevedra, parque de petroglifos), los suelos coluviales con carbón, polen y microfósiles muestran:
  - un **descenso brusco del bosque desde unos 6500 cal BP** (c. 4550 a. C.) y fases de **matorral de brezo y leguminosas** (*Ericaceae*, *Fabaceae*) que avanzan y retroceden (c. 6000–5500, 4000–3500 cal BP) y solo se hacen **permanentes en época romana**, hacia 1700 cal BP (Carrión Marco, Kaal, López-Sáez, López-Merino y Martínez Cortizas 2010, *The Holocene* 20(1));
  - **incendios frecuentes**, con fases intensas que coinciden con mayor presión humana en el **Neolítico, el Bronce, la época romana y la Edad Media**;
  - quemas **anteriores a la agricultura** para abrir pequeños pastos, quizá para un pastoreo incipiente o para atraer la caza;
  - una señal pastoral más intensa entre **5,9 y 4,8 ka cal BP** (c. 3950–2850 a. C.);
  - entre **4,8 y 3,4 ka cal BP** (c. 2850–1450 a. C.), fuegos ligados a convertir pastos en terreno abierto en relación con el **arte rupestre**;
  - en el **Bronce Medio y Final y el Hierro I** (3,4–2,5 ka cal BP, c. 1450–550 a. C.), **presión ganadera e intensidad del fuego altas**.
  (Kaal et al. 2013; estudio de *The Holocene* 20(1), 2010, sobre el mismo sitio [autoría SIN VERIFICAR].)
- **[CONSENSO]** Kaal et al. (2011) relacionan a largo plazo la historia del fuego, el cambio de vegetación y la actividad humana en el Noroeste (*Quaternary Science Reviews* 30); en esta sesión solo se ha comprobado su registro bibliográfico.
- **[DEBATIDO]** Campo Lameiro es un "punto caliente" arqueológico; su deforestación temprana **no debe extenderse a toda Galicia**. Los registros de montaña (Xistral) muestran un bosque más persistente hasta el Bronce Final.

### 2.3 Deforestación del Bronce Final, el Hierro y Roma

- **[CONSENSO]** **Xistral** (Pena da Cadela): perturbación importante del bosque **desde unos 3,1 ka cal BP** (c. 1150 a. C.); la deforestación se intensifica al final de la Edad de los Metales y en época romana, y el bosque caducifolio **retrocede de forma permanente después de Roma**, con la expansión de la agricultura y la metalurgia (Mighall et al. 2023).
- **[CONSENSO]** **Cruz do Bocelo** (Silva-Sánchez et al. 2014):
  - la tala para cultivar es un motor principal del cambio ambiental **al menos desde el Hierro local, hacia 2685 cal BP** (c. 735 a. C.);
  - los cambios bruscos solo aparecen con la **tala intensa hacia 2190 cal BP** (c. 240 a. C., en pleno Hierro II gallego), un "punto de inflexión" de la capacidad de la cuenca para amortiguar impactos (erosión del suelo, hidrología de la turbera);
  - la fase de deforestación **más intensa** es la romana y germánica, y la bajomedieval;
  - la lluvia pudo acelerar la erosión en los periodos más húmedos.
- **[CONSENSO]** **Serra da Queixa** (Ourense; Santos 2004): un bosque montano de **roble y abedul** fue destruido **hacia 2700 BP**, seguido de un aumento brusco de gramíneas y brezo; hubo fases temporales de abedul antes de la desaparición total del bosque natural y su sustitución, mucho después, por pinares plantados.
- **[CONSENSO]** En un paisaje minero romano de **Asturias** (La Molina) estudiado por López-Merino y colaboradores (2014), válido solo como analogía para Galicia, el paisaje ya era **abierto en el Hierro final**, y los cambios se producen antes, durante y después de Roma [título y lugar SIN VERIFICAR].
- **[DEBATIDO]** Clima o sociedad: Desprat et al. (2003) atribuyen la reducción del bosque desde el 975 a. C. sobre todo al clima (aunque ligan a la acción humana que no se recuperase); Silva-Sánchez et al. (2014) y Mighall et al. (2023) dan más peso a la acción humana en el Holoceno final, con el clima como acelerador. Para el juego, ambos factores.

### 2.4 El castaño

- **[DEBATIDO]**:
  - **Postura tradicional:** el castaño (*Castanea sativa*) habría sido **difundido por Roma** en la península. La teoría sigue muy repetida.
  - **Postura autóctona:** Krebs et al. (2004) sitúan uno de los principales **refugios glaciares** del castaño en la **costa cantábrica**; Galicia y el noroeste de Portugal salen como zona de probabilidad media de refugio. Guillén Oterino (2009, *Zephyrus*) sostiene que el polen y los carbones prueban su presencia **muy anterior** a la expansión romana. Un estudio genético del centro de Lourizán detecta dos poblaciones genéticamente distintas en el norte y el noroeste de Galicia.
  - **Matiz de método:** Conedera et al. (2004) recuerdan que el castaño debe tratarse como **indicador antrópico** en los diagramas polínicos, y Krebs, Ulmke, Tinner y Conedera (2022, "The Roman Legacy on European Chestnut and Walnut Arboriculture", *Environmental Archaeology*) concluyen que antes de la Antigüedad clásica el castaño aparece solo de forma **esporádica** en los registros europeos y que recibe un **gran impulso tras la conquista romana**. El mismo estudio documenta una expansión **prerromana** del **nogal** en el occidente europeo (su presencia en Galicia antes de Roma, [SIN VERIFICAR]).
- **[SIN VERIFICAR]** No se ha encontrado una curva de castaño de una turbera gallega con fechas por época.
- **[RECONSTRUCCIÓN]** Para el juego: castaños **raros y silvestres** en valles abrigados antes de Roma (sin aprovechamiento sistemático de la castaña), y **soutos** (castañares cultivados) solo desde la época romana. Coherente con `04-hierro-castreno/economia-dieta-y-calendario.md`, que deja la bellota como fruto silvestre principal.

### 2.5 El monte que vuelve cuando se deja de trabajar (directriz 0057; 17-12-2026)

Encargo de la directriz 0057: si no se desbroza ni se recoge, el monte crece. Esta sección da los ritmos para los campos, los caminos y el monte de leña. **Aviso general:** no he podido abrir ningún estudio que mida, año a año, la sucesión en un campo abandonado de Galicia (los que hay están en `www.mdpi.com`, `core.ac.uk`, `revistas.uma.es` y `minerva.usc.gal`, bloqueados: `../tareas-pc.md` §4, punto 16). Las cifras salen de tres anclas leídas y de botánica general, y van marcadas.

**Anclas leídas**
- **El fuego frena la vuelta al bosque.** «El fuego es a la vez el freno cíclico para la sucesión hacia bosques incipientes»; lleva el brezal «a etapas incipientes de la sucesión», elimina la masa leñosa y da rebrotes tiernos para el pasto. Los brezos con cepa leñosa (*Erica australis*, *E. arborea*) rebrotan igual tras el fuego que tras el pastoreo y las rozas (Izco et al. 2006: 17–18, `izco_brezales_2006`). **[CONSENSO]** para el monte gallego actual.
- **El monte se rehace en dos o tres decenios.** En las estivadas de la Galicia moderna se arrancaban y quemaban los terrones con su vegetación para abonar con la ceniza, se cosechaba **solo dos años** y luego se dejaba descansar el monte. En la antigua provincia de Lugo, en el Antiguo Régimen, el descanso medio era de **21, 28 y 34 años** en el monte cerrado (de mejor a peor calidad) y de **27,4, 36,5 y 41 años** en el monte abierto (Rey 1995, citado por Cabana 2009: 103, `cabana_2009`). En la **costa norte**, 12–20 años; en Ourense y la costa occidental el monte se cultivaba poco (Agra Sánchez, trabajo de fin de grado, USC, 2020–2021, leído por pasajes desde el PC, `../informes/pc-fuentes-2026-12-26-b.md`, punto 16). Lage Picos (2003, *RIPS* 2: 109–123) da un descanso medio de unos 20 años (12–30 y hasta 40, en nota), y Marey Pérez (2006), un ritmo de 10–34 años con 6–8 de cultivo alterno antes del descanso largo (citando a Rey 1995 y a Bouhier 1984); los dos, leídos por pasajes desde el PC. Ese descanso es lo que tardaba el monte en rehacer suelo y matorral suficientes para volver a quemarlo con provecho. **[CONSENSO]** sobre el dato de época moderna; como ritmo para el Hierro, **[RECONSTRUCCIÓN]**. El centeno de las estivadas es anacrónico en el 300 a. C. (`04-hierro-castreno/economia-dieta-y-calendario.md`).
- **Cuánto matorral crece al año.** En el monte gallego actual, bajo pinar y eucalipto, el combustible vivo del sotobosque (sobre todo tojo) llega a unas **40–50 t de materia seca por hectárea** al cabo de varios años, a razón de **3–5 t por hectárea y año**. El caballo y la cabra lo frenan comiendo tojo, con cargas de una cabra cada 1–2 ha o una yegua cada 2–4 ha (Rigueiro et al. 2002: 115–116, `rigueiro_2002`). **[CONSENSO]** sobre el dato actual; bajo bosque aclarado y sin abonos modernos, **[RECONSTRUCCIÓN]**.
- **En la escala de los siglos, el matorral avanzaba y retrocedía.** En Campo Lameiro, el brezal y el tojal avanzan y retroceden durante milenios y solo se hacen permanentes en época romana; en Serra da Queixa hubo «fases temporales de abedul» antes de que desapareciera el bosque (§2.2 y §2.3). **[CONSENSO]**. Donde la presión humana bajaba, el bosque volvía.

**Apoyos más débiles**
- **Unos 8 años para tener un matorral bien desarrollado** tras el fuego, en el Macizo Central Ourensano. Para pasar a bosque hacen falta bosques cerca que den semilla. Lo he visto solo en el resumen del buscador. **[SIN VERIFICAR]** La parte 1 del proyecto de P. Agustín García (UAB, 2012), leída por pasajes desde el PC el 26-12-2026 (`../informes/pc-fuentes-2026-12-26-b.md`, punto 16), da hacia 1330 m matorral bajo con 3 años sin fuego y brezal alto con 8, pero la frase exacta no está en esa parte; y es alta montaña, no el Umia.
- **Tojales y brezales altos maduros a los 10–15 años**, de 1–2 m o más y cubriendo casi todo; el tojo rebrota con fuerza tras el fuego (Díaz Vizcaíno 2005, *Recursos Rurais*, Serie Cursos 2: 103–108, leído por pasajes desde el PC, `../informes/pc-fuentes-2026-12-26-b.md`, punto 16). **[CONSENSO]** para el monte gallego actual.
- **Un campo abandonado** se cubre de hierba densa en 3–5 años y, en clima húmedo, llega a bosque joven en **30–40 años** (Lasanta et al. 2021, *Cuadernos de Investigación Geográfica* 47(2): 477–521, leído por pasajes desde el PC, `../informes/pc-fuentes-2026-12-26-b.md`, punto 16). **[CONSENSO]** en el orden de magnitud; es una síntesis peninsular, no gallega.
- El tojo (*Ulex europaeus*) vive unos 30 años, rebrota del tallo tras el fuego y su semilla dura décadas en el suelo (Wikipedia, «Ulex europaeus», que cita al Servicio Forestal de EE. UU.). **[SIN VERIFICAR]** en una fuente académica. El banco de semillas explica por qué un campo que fue monte vuelve a llenarse de tojo tan deprisa.
- **Monte bajo para leña en Galicia, hoy:** los modelos silvícolas de la Xunta (norma actual, leída por pasajes desde el PC, `../informes/pc-fuentes-2026-12-26-b.md`, punto 16) cortan el monte bajo de **cerquiño** (*Q. pyrenaica*) para leña cada **10–20 años**. Es otra especie que el carballo y una norma de hoy: **[RECONSTRUCCIÓN]** como analogía.
- **Monte bajo para leña:** en Inglaterra, el turno del monte bajo va de 7 a 20 años según la especie y el uso. El abedul se corta cada 3–4 años para haces, y el roble, hasta cada 50 años para postes (Wikipedia, «Coppicing», con Rackham). Hay cortas de este tipo desde el Neolítico (tilo del Sweet Track, 3807–3806 a. C.; Coles 1978, citado allí). Es una **analogía** de otra región y **[SIN VERIFICAR]** en Rackham. No he leído el turno tradicional del carballo para leña en Galicia.

#### 2.5.1 Un campo que se deja (suelo ácido, tierras bajas y medias, sin fuego ni ganado)

| Años desde el último trabajo | Qué se ve | Certeza |
|---|---|---|
| 0–1 | Hierba y malas hierbas; helecho y zarza entran por los bordes | [RECONSTRUCCIÓN] (botánica general) |
| 2–4 | Brotes de tojo, retama (*xesta*) y brezo, por semilla y por rebrote de las cepas de antes; cubren de un cuarto a la mitad | [RECONSTRUCCIÓN] |
| 5–8 | **Matorral cerrado** de 1–2 m; ya no se pasa sin abrir camino ni se ara sin rozar primero | [RECONSTRUCCIÓN], con el «8 años» [SIN VERIFICAR] |
| 8–15 | Matorral alto (2–3 m) y viejo; abedules (y algún roble, si hay robles cerca que den bellota) asoman por encima | [RECONSTRUCCIÓN] |
| 15–30 | Bosquete joven de abedul con roble debajo, si hay bosque cerca. Sin semilla cerca, sigue el tojal viejo | [RECONSTRUCCIÓN]; el orden de magnitud lo da el descanso de 21–41 años de las estivadas (12–20 en la costa norte, Agra Sánchez 2020–2021) y el bosque joven general a los **30–40 años** (Lasanta et al. 2021), [CONSENSO en el orden de magnitud] |
| 30–60 y más | Robledal joven, todavía claro, con abedules que van muriendo | [RECONSTRUCCIÓN] |

- **Lo que lo frena:** el **pastoreo** (vacas y ovejas comen la hierba y los brotes tiernos; cabras y caballos, también el tojo; Rigueiro et al. 2002), las **rozas** para cama del ganado y abono (Izco et al. 2006: 19; ya en `04-hierro-castreno/economia-dieta-y-calendario.md`), las **quemas** (Izco et al. 2006: 17) y volver a **cultivarlo**. Un campo que se pastorea o se roza de vez en cuando se queda en matorral bajo o en pasto. Uno que se quema cada pocos años, en brezal y tojal (el paisaje del Hierro, §2.3).
- **Lo que lo acelera:** los bordes que ya son monte, un bosque cerca que dé semilla y los suelos más húmedos y profundos de las vegas.
- **Lo que no vuelve:** el suelo que se ha ido. En las laderas quemadas y aradas, la erosión empobrece el suelo (Cruz do Bocelo, §2.3), y ahí el brezal se queda mucho más que en la vega. **[CONSENSO]** sobre el registro; el ritmo, [RECONSTRUCCIÓN].

#### 2.5.2 Un sendero por el que nadie pasa

- **[RECONSTRUCCIÓN]** sin fuente leída: no he encontrado ningún estudio de cuánto tarda en cerrarse un sendero en Galicia.
  - **Con paso casi diario,** el sendero se mantiene solo.
  - **Con paso de vez en cuando** (una o dos veces al mes), se estrecha pero sigue abierto.
  - **Sin paso,** la hierba lo tapa en la primera primavera, aunque se sigue viendo y se puede andar. En terreno de monte, la zarza y el tojo de los bordes lo **cierran a la marcha en 2–5 años**. El surco, en cambio, se distingue durante décadas, y se reabre en poco tiempo con una hoz o una podadera.
  - **Dentro de un bosque cerrado** se cierra más despacio, porque a la sombra crece menos matorral.
- Encaja con lo que la biblia ya dice: lo que una comunidad prerromana «construye» en su zona es sobre todo **desbrozar y mantener sendas** (`04-hierro-castreno/territorio-del-castro.md` §5).

#### 2.5.3 El monte cortado para leña

- **Cómo está en los datos:** `data/zonas.json` tiene 100 cargas por hectárea (de unos 25 kg) que rebrotan un 25 % del máximo al año, de forma lineal (`ZonesSystem::grow`). Un monte vaciado del todo se rehace en **4 años**.
- **Cómo lo veo:**
  - **en masa, es prudente:** 25 cargas de 25 kg son unas 0,6 t por hectárea y año, por debajo de las 3–5 t por hectárea y año que crece hoy el matorral del sotobosque gallego (Rigueiro et al. 2002);
  - **en años, vale para la leña menuda** (ramas, rebrotes de cepa, tojo y brezo): de 3 a 5 años, como el abedul inglés (3–4 años) y el «8 años» de un matorral bien desarrollado;
  - **para la leña gruesa** (troncos de roble), en cambio, sería demasiado rápido: el monte bajo de roble para leña se corta cada **10–20 años** en la norma gallega de hoy para el cerquiño (Xunta, leída por pasajes) y cada 15–30 en la analogía inglesa ([SIN VERIFICAR]). Turno de **10–30 años**, [RECONSTRUCCIÓN] por analogía (corregido el 26-12-2026; antes, 15–30).
- **Propuesta para Roi y Antía,** sin tocar los datos: mantener el 25 % para la leña menuda. Si un día hay leña gruesa como recurso aparte, que rebrote un 3–10 % al año (un turno de 10–30 años). Un robledal **talado a matarrasa sin cuidar las cepas** y con ganado dentro no se rehace como robledal: pasa a matorral (§2.5.1).

#### 2.5.4 Parámetros propuestos para el monte que vuelve

| Parámetro | Valor propuesto | Rango | Certeza | Fuente o analogía |
|---|---|---|---|---|
| Años hasta que un campo dejado es matorral cerrado (no se ara sin rozar) | 6 | 4–8 | [RECONSTRUCCIÓN] | «8 años» del Macizo Central Ourensano [SIN VERIFICAR]; botánica general |
| Años hasta que asoman abedul o roble sobre el matorral (con bosque a menos de 100–200 m) | 12 | 8–20 | [RECONSTRUCCIÓN] | Fases de abedul de Serra da Queixa (§2.3); equilibrio |
| Años hasta un bosquete joven de abedul y roble (con semilla cerca) | 25 | 15–40 | [RECONSTRUCCIÓN] | Descanso de las estivadas: 21–41 años (Cabana 2009: 103) |
| Años hasta un robledal joven | 50 | 30–80 | [RECONSTRUCCIÓN] | Equilibrio |
| Sin semilla de árbol cerca, o con fuego o pastoreo | Se queda en tojal y brezal | — | [CONSENSO] (el fuego como freno de la sucesión) | Izco et al. 2006: 17 |
| Crecimiento del matorral, en masa | 3 t de materia seca por ha y año | 1–5 | [CONSENSO] sobre el dato actual; para el Hierro, [RECONSTRUCCIÓN] | Rigueiro et al. 2002: 115 |
| Pastoreo que frena el matorral sin quemar | 1 cabra cada 1–2 ha o 1 caballo cada 2–4 ha | — | [CONSENSO] actual; para el Hierro, [RECONSTRUCCIÓN] (caballos raros: `04-hierro-castreno/ganado-rebanos-y-manejo.md`) | Rigueiro et al. 2002: 115 |
| Cultivo temporal del monte quemado | 2 años de cosecha y luego descanso | Descanso de 20–40 años | [CONSENSO] en la época moderna; en el Hierro, [RECONSTRUCCIÓN] | Cabana 2009: 103 |
| Sendero sin paso: tapado (se ve y se anda) | 1 año | 0,5–1 | [RECONSTRUCCIÓN] | Sin fuente |
| Sendero sin paso: cerrado a la marcha (en monte) | 3 años | 2–5 | [RECONSTRUCCIÓN] | Sin fuente |
| Paso que mantiene abierto un sendero | Una o dos veces al mes | Semanal a mensual | [RECONSTRUCCIÓN] | Sin fuente |
| Carga de combustible del tojal y del brezal alto a los 10 años (índice de sitio) | tojal 3,8 kg/m² de media; brezal alto 3,7 | tojal 0,84–8,23; brezal alto 1,01–8,25 | [CONSENSO] sobre el dato actual; para el Hierro, [RECONSTRUCCIÓN] | Vega et al. 2024 (*Fire* 7(4): 126, leído el 19-12-2026). Equivale a unas 3,8 t/ha y año de media en la primera década, coherente con las 3 t de Rigueiro et al. 2002 |
| Matorral que rebrota tras el fuego: cobertura y carga | 100 % de cobertura a los 3 años, pero solo un 33 % de la carga de antes; carga alta a los **6 años** | biomasa en pie de 2,5 a 10 años: 3,1 kg/m² (1,1–5,9) | [CONSENSO] sobre el dato actual; para el Hierro, [RECONSTRUCCIÓN] | *Remote Sensing* 14(23): 6063 (2022), leído el 19-12-2026. Es **rebrote tras quema** (cepas vivas), más rápido que un campo dejado que se cierra por semilla (§2.5.1): no se mezclan |
| Rebrote de la leña menuda (`zonas.json`) | 25 % del máximo al año (rehecho en 4 años) | 15–35 % | Equilibrio razonable | §2.5.3 |
| Rebrote de la leña gruesa (si se separa) | 5 % al año | 3–7 % | [RECONSTRUCCIÓN] por analogía | Monte bajo inglés (Wikipedia, «Coppicing») [SIN VERIFICAR] |

#### 2.5.5 Respuestas a Roi sobre `diseno/monte.md` §9 (17-12-2026, tarde)

- **Jornadas de rozar por hectárea:** sigo sin cifra leída (Sobrado Correa 2023 está bloqueado). Las de `monte.md` §3.5 son equilibrio y así las marca. La única comprobación posible es la del orden de magnitud: el matorral cerrado tiene decenas de toneladas por hectárea (Rigueiro et al. 2002), así que rozarlo debe costar semanas de trabajo por hectárea, no días. Las 30 jornadas no lo contradicen.
- **Cultivo temporal del monte quemado en el Hierro:** hay quemas en el registro (carbones y polen de Campo Lameiro y Cruz do Bocelo, §2.3) y campos en laderas que se erosionan. Que se sembrara el monte quemado dos años y luego se dejara descansar es una analogía con las estivadas modernas, sin prueba directa para el Hierro: **[RECONSTRUCCIÓN]**. Además, sin centeno: con los cereales de la época (`04-hierro-castreno/economia-dieta-y-calendario.md`).
- **Nombres de las plantas** (guía de habla §4.5): el juego habla en castellano (0020 §5), así que **tojo** y **tojal** (voz del Noroeste, «seguramente prerromana», DCECH), **brezo**, **retama**, **zarza** y **helecho**. Ni «toxo», «xesta», «uz» ni «carqueixa» en los textos al jugador: son gallego de hoy y mezclarían registros. La carqueixa (*Pterospartum*), si hace falta, es «retama» también. Corregido en `monte.md`, `modos-de-juego.md` §7.5.2 y P574, P575 y P578.

## 3. Fauna

### 3.1 Fauna salvaje

| Especie | Presencia por época | Certeza | Fuente o analogía |
|---|---|---|---|
| **Ciervo** (*Cervus elaphus*) | Todas | [CONSENSO] | Documentado desde el período Atlántico y en castros (Vázquez Varela). |
| **Jabalí** (*Sus scrofa*) | Todas | [CONSENSO] | Ídem. |
| **Corzo** (*Capreolus capreolus*) | Todas | [RECONSTRUCCIÓN] | Especie forestal actual; sin registro comprobado en esta sesión. |
| **Uro** (*Bos primigenius*) | Mesolítico seguro; Neolítico probable; después, incierto | [CONSENSO] en el Mesolítico / [RECONSTRUCCIÓN] después | Restos en **Chan do Lindeiro** (Pedrafita do Cebreiro, Lugo), en la misma sima que la mujer mesolítica "Elba", de unos 9000 años; ADN mitocondrial emparentado con uros británicos (divulgación de un estudio de 2021 en *PLoS ONE*, quizá Gurke et al. 2021 [SIN VERIFICAR]). Para el Pleistoceno gallego, la presencia de uro frente a bisonte "sigue en duda" (López González et al. 1999). |
| **Caballo salvaje** | Mesolítico–Hierro, cada vez más raro | [DEBATIDO] | Linaje ibérico salvaje (IBE) presente desde el Pleistoceno final; a escala peninsular hay cruces con caballos domésticos hasta al menos c. 350 a. C. (Lira Garrido et al. 2025). Su pervivencia en Galicia por épocas, [SIN VERIFICAR]. |
| **Oso pardo** (*Ursus arctos*) | Todas, sobre todo en sierras orientales | [CONSENSO] en el Holoceno de las sierras orientales | Faunas holocenas de las sierras con oso (García-Vázquez 2015, citado en el estudio de Cova dos Santos); estudio de paleodieta de oso y uro (García-Vázquez, Vidal-Gorosquieta, Grandal-d'Anglade). |
| **Lobo** (*Canis lupus*) | Todas | [RECONSTRUCCIÓN] | Especie presente hoy; sin restos comprobados. |
| **Zorro**, **gato montés**, **tejón**, **marta**, **garduña**, **nutria** | Todas | [RECONSTRUCCIÓN] | Fauna actual y sin barreras ecológicas en el Holoceno. |
| **Lince** (*Lynx pardinus*) | Posible en el sur | [SIN VERIFICAR] | Sin datos comprobados para Galicia. |
| **Rebeco** (*Rupicapra*) | Sierras orientales (Ancares, Courel) | [SIN VERIFICAR] | Sin datos comprobados. |
| **Cabra montés** (*Capra pyrenaica*) | Sierras del sur (Xurés) y quizá orientales | [RECONSTRUCCIÓN] | La subespecie portuguesa (*C. p. lusitanica*) se extinguió en el s. XIX; en Peneda-Gerês y el Xurés hoy hay cabras de otra subespecie (SECEM; revisión de 2019). |
| **Castor** (*Castor fiber*) | Posible en grandes ríos | [SIN VERIFICAR] para Galicia | En la península hay restos de época romana (Atapuerca, Bilbilis, Gavà) y se extinguió tradicionalmente en el s. XVII (Archaeofauna; *Galemys* 2025); ningún resto gallego comprobado. |
| **Aves** (urogallo, perdiz, ánade, aves marinas…) | Todas | [SIN VERIFICAR] | Sin estudios comprobados en esta sesión. |

### 3.2 Fauna marina, pesca y marisqueo

- **[CONSENSO]** Los castros costeros tienen **concheros** (Punta dos Prados, Cantodorxo, Santa Trega…). En las primeras fases del Hierro hay un **marisqueo de autoconsumo** del entorno inmediato; después, más zonas de captura, más especies y un **comercio incipiente** de moluscos. Los poblados costeros se especializan en **una o dos especies**, mientras que los enclaves romanos consumen varias, con la **ostra** destacada (Bejega García; ver `04-hierro-castreno/economia-dieta-y-calendario.md`).
- **[CONSENSO]** Vázquez Varela y Rodríguez López (1995) proponen un modelo de explotación del mar a partir del área de captación y de las especies seleccionadas en concheros castreños (Punta dos Prados, Ortigueira).
- **[CONSENSO]** En Santa Trega la literatura antigua cita **mejillón** (*Mytilus*) junto a restos de cabra y cerámica.
- **[SIN VERIFICAR]** Proporciones de lapa, mejillón, ostra, almeja y berberecho, y especies de peces por yacimiento.
- **[SIN VERIFICAR]** Concheros mesolíticos y neolíticos gallegos: no se han comprobado en esta sesión.
- **[RECONSTRUCCIÓN]** Fauna marina del juego: lapas y mejillones en costa rocosa; ostras, almejas y berberechos en fondos arenosos y fangosos de las rías; peces costeros (lubina, sargo, maragota, congrio, sardina); mamíferos marinos varados (ballenas, delfines) como recurso ocasional.

### 3.3 Fauna doméstica

| Especie | Llegada o primera presencia | Certeza | Fuente o analogía |
|---|---|---|---|
| **Perro** | Presente desde el Mesolítico (disponible en todas las épocas del juego) | [CONSENSO] en la península / [SIN VERIFICAR] en Galicia | Perros en los concheros mesolíticos de Muge (Portugal), c. 8000 BP (Detry y Cardoso 2010, *Journal of Archaeological Science* 37: 2762–2774). |
| **Vacuno** (*Bos taurus*) | Neolítico (con el resto del Cantábrico) | [CONSENSO] en el origen / [DEBATIDO] en la fecha gallega | Gurke et al. (2021): 18 restos de cuevas de montaña gallegas, 11 con mitogenoma; razas europeas comunes traídas por colonos; cronología paralela a Cantabria. La información genética más antigua de Galicia es **calcolítica**, porque faltan yacimientos neolíticos con fauna. |
| **Oveja** y **cabra** | Neolítico | [RECONSTRUCCIÓN] | Paquete neolítico europeo; en Galicia, documentadas con seguridad en castros (Vázquez Varela). |
| **Cerdo** | Neolítico | [RECONSTRUCCIÓN] | Ídem; *Sus domesticus* en castros. |
| **Caballo doméstico** | c. 1850 a. C. en la península | [CONSENSO] | Lira Garrido et al. (2025): los caballos domésticos DOM2, de las estepas póntico-caspias, llegan a la península hacia el 1850 a. C.; antes hubo caballos salvajes del linaje ibérico. En Galicia, los restos óseos conservados más antiguos de vaca, oveja y caballo son del Bronce Final, por la acidez del suelo, no porque antes faltaran (ver `04-hierro-castreno/economia-dieta-y-calendario.md`). |
| **Gallina** | En Europa, en el I milenio a. C.; en la península, quizá por los fenicios | [CONSENSO] en Europa / [SIN VERIFICAR] en Galicia | Best et al. (2022): llegada a Europa en el I milenio a. C. y un desfase de siglos entre su llegada y su uso como alimento (primero animal exótico). Hallazgos en factorías fenicias del sur peninsular (Archaeofauna). Sin datos de castros. |
| **Gato doméstico** | Época romana | [RECONSTRUCCIÓN] sobre un solo estudio | De Martino et al. (2025, *Science*; autor principal C. Ottoni; los propios autores plantean también un transporte fenicio o púnico): los gatos domésticos llegan a Europa hace unos 2000 años, probablemente desde el norte de África; los gatos de yacimientos prehistóricos europeos eran **monteses**; el más antiguo identificado es de Mautern (Austria), 50 a. C. – 80 d. C. |

## 4. Costa y nivel del mar

- **[CONSENSO]** La **transgresión flandriense** (subida del mar tras la última glaciación) inundó los tramos finales de los ríos atlánticos gallegos y formó las **rías** (estudio sobre las rías gallegas en *Cuadernos de Geología Ibérica*).
- **[CONSENSO]** En la costa atlántica europea, la subida fue máxima en el Holoceno inicial, con ritmos de unos **6,3–6,8 mm al año entre 10 y 7 ka**, y se frenó después (base de datos de nivel del mar de la costa atlántica europea, 2018, que reinterpreta a Leorri et al. 2012 [autoría SIN VERIFICAR]).
- **[SIN VERIFICAR]** (falta la fuente) En el Cantábrico, el mar subió de forma gradual desde unos **−50 m** al inicio del Holoceno, y no hay pruebas de un nivel **más alto que el actual**, al menos hasta el Subatlántico. Es una región vecina; vale como orientación.
- **[DEBATIDO]** Cifras para Galicia:
  - Alonso y Pagés (2010), citados por González-Villanueva et al., sitúan el mar **unos 5–7 m por debajo del actual hacia 7 ka BP** (c. 5000 a. C.), al inicio del "nivel alto" (*highstand*), y después una subida más lenta.
  - En la turbera de **Traba** (Laxe), Bao et al. (2007) estiman que hacia **5700 cal BP** (c. 3750 a. C.) el mar estaba **al menos 7 m por debajo** del actual, y niegan que Traba fuera nunca una laguna costera.
  - Un estudio de la isla de Areoso (ría de Arousa), citando a Alonso y Pagés, sitúa el mar **cerca de su nivel actual hacia 4000–3500 BP** (c. 2000–1500 a. C., según la calibración).
  - Una revisión general reconoce que el Holoceno medio y final es **mal conocido**, con discrepancias en el momento y la magnitud del máximo.
- **[CONSENSO]** La **desaceleración** de la subida en el Holoceno medio abrió una etapa de **acumulación de sedimentos** en las rías (Arousa); en las rías medias y bajas se conservan las secuencias más continuas.
- **[CONSENSO]** Los sistemas de **barrera arenosa, laguna y duna** del Noroeste ocupan pequeñas bahías y tienen lagunas de **menos de 1 km²** (González-Villanueva et al.); su secuencia es crecimiento de la barrera, formación de la laguna y avance de playas, dunas y rellenos de estuario (Alonso y Pagés 2010, vía Areoso). Hay estudios específicos de la transgresión en la **ría de Foz** y de la composición de las arenas costeras (Arribas Mocoroa et al. 2010).
- **[RECONSTRUCCIÓN]** Línea de costa del juego:
  - **Neolítico (c. 5000–3500 a. C.):** mar 3–7 m más bajo. A escala del mapa, cambia poco en los acantilados, pero **amplía playas, bajos y llanuras intermareales** y retrasa el interior de las rías; las barreras y lagunas actuales aún se estaban formando.
  - **Calcolítico y Bronce:** nivel cercano al actual (−1 a −3 m al principio).
  - **Hierro y época romana:** nivel prácticamente actual, pero con **estuarios menos colmatados** (marismas y fondos de ría algo más abiertos, sobre todo donde la deforestación posterior aumentó la erosión) y **sin ningún relleno, puerto, dique ni paseo marítimo moderno** (A Coruña, Vigo, Ferrol, Vilagarcía, Marín…).
  - **Dunas y lagunas litorales** (Corrubedo, A Frouxeira en Valdoviño, Traba, Doniños…) como paisaje dinámico; su forma exacta por época es [SIN VERIFICAR].

## 5. Ríos

- **[CONSENSO]** Régimen **pluvial oceánico**: los caudales siguen a la lluvia, con máximos de octubre a enero y estiaje en julio–agosto (ver la lluvia mensual de Ourense en la tabla de parámetros). El Miño y el Sil reciben además el agua de las montañas orientales.
- **[CONSENSO sobre el texto]** Estrabón (III 3, 5) explica el nombre de **Lethe** ("olvido") del **Limia** por una expedición de célticos y túrdulos que, tras cruzar el río, riñeron y perdieron a su jefe; en III 3, 4 dice que el Baenis (Miño) marcó el límite de la campaña de **Décimo Junio Bruto** (c. 137 a. C.). El episodio de los soldados de Bruto que temían cruzar el río del olvido está en otros autores (Livio, *Periocha* 55; Floro I 33, 12; Plutarco, *Cuestiones romanas* 34; cotejar). Ver `05-conquista-romana.md`.
- **[CONSENSO sobre el texto]** Estrabón (III 3, 4) dice que el **Miño** es el mayor río de Lusitania y que es **navegable 800 estadios** (unos 150 km); en III 3, 7 añade que hasta la época de Bruto se usaban **barcas de cuero** y que las de tronco vaciado ya eran raras (texto cotejado en la traducción de Loeb, 9-12-2026). Una vía romana posterior seguía el Miño aguas abajo por un canal navegable para **pequeñas embarcaciones** (artículo sobre vías romanas, Academia.edu).
- **[CONSENSO]** Los grandes **embalses** del Miño, el Sil y otros ríos son del s. XX y **no deben existir** en ninguna época del juego [fechas concretas SIN VERIFICAR].
- **[CONSENSO]** La **laguna de Antela** (depresión de A Limia) existió hasta su desecación en el s. XX (ver `zonas-y-geologia.md`). **[RECONSTRUCCIÓN]** que estuviera presente en todas las épocas del juego y con qué extensión.
- **[RECONSTRUCCIÓN]** Vados y navegación:
  - los vados se usan sobre todo en **verano**; en invierno, los ríos grandes (Miño, Sil, Ulla, Tambre, Eo, Navia) son barreras serias;
  - navegación con **barcas de cuero o monóxilas** (troncos vaciados) en tramos bajos y en las rías; las barcas de cuero las cita Estrabón (III 3, 7; ver arriba) (ver `04-hierro-castreno/economia-dieta-y-calendario.md`, [SIN VERIFICAR] en esa cita);
  - las riberas tendrían **alisedas** y bosques de ribera densos, y los fondos de valle, más encharcamientos que hoy (sin drenajes modernos).

## Implicaciones para el juego

1. **Calendario y tiempo meteorológico:** usar las normales de AEMET como base, con una corrección preindustrial y una **anomalía por época** pequeña (tabla de parámetros). El tiempo de cada año se genera con variabilidad interanual; los años muy húmedos o con heladas tardías dan malas cosechas.
2. **Tres climas de partida:** costa suave sin heladas; interior norte frío, con heladas y niebla; valle del Miño seco en verano. Esto afecta a cultivos, ganado y salud.
3. **Eventos climáticos como "variantes plausibles"**, no como catástrofes seguras: 4,2 ka y 2,8 ka se ven poco en Galicia. El director de eventos puede activarlos con efectos moderados y el códice explica que son debatidos.
4. **Paisaje que cambia con la gente:** el bosque retrocede por la acción de las comunidades (tala y fuego) y no por guion. El **fuego** es una herramienta del jugador (abrir pastos y campos) con consecuencias a largo plazo: brezales, erosión y suelos más pobres. El ritmo de referencia lo dan los registros (Campo Lameiro, Xistral, Cruz do Bocelo).
5. **Recursos forestales por época:** roble, abedul, aliso y avellano siempre; pino y tilo, escasos; **castaño** raro antes de Roma (sin soutos).
6. **Fauna cazable por época:** el uro en partidas del Neolítico y, como rareza, del Calcolítico; ciervo, corzo y jabalí siempre; oso y lobo como peligro; nada de gatos domésticos antes de Roma y gallinas solo como rareza tardía, si el director lo aprueba.
7. **Mapa costero:** costa actual sin obras modernas y con estuarios más abiertos desde el Bronce; mar algo más bajo en el Neolítico, con más intermareal.
8. **Ríos:** quitar embalses; ríos grandes como barreras invernales con vados estacionales; restaurar humedales desecados (Antela) tras comprobarlos.

## Lagunas y preguntas abiertas

- **Tabla climática completa** (todos los meses, todas las variables, más estaciones de montaña): descargar el CSV de AEMET 1981–2010 y sustituir los valores reconstruidos.
- **Viento (§1.3):** resuelto con Santiago (LEST) y AEMET 2017 leídos el 26-12-2026; falta una rosa de vientos de Cuntis o del valle del Umia, si existe; la altura del parapeto de Castrolandín por dentro de la croa (con el LiDAR, `tareas-pc.md` §5).
- **Corrección preindustrial** de las normales: falta una cifra regional comprobada.
- **Curvas cuantitativas** de temperatura y lluvia holocena para Galicia: no hay una reconstrucción numérica comprobada; las anomalías de este documento son reconstrucción.
- **Curva del castaño** en turberas gallegas, y presencia del **haya**, el pino y el tilo por épocas.
- **Fauna:** faltan restos neolíticos con fauna; fecha de desaparición del uro y del caballo salvaje en Galicia; castor, lince y rebeco sin datos; perro y gallina sin datos gallegos.
- **Nivel del mar:** discrepancia entre −5/−7 m a 7 ka BP y "al menos −7 m" a 5700 cal BP; hacen falta las tablas de Leorri et al. (2012) y Alonso y Pagés (2010).
- **Ríos:** cita exacta de Estrabón sobre el Miño; extensión de la laguna de Antela y de otros humedales.
- **Pregunta para el director (cuando toque el sistema de clima):** ¿eventos climáticos con fecha fija, aleatorios dentro de una ventana o desactivables?

## Fuentes

**Monte que vuelve (§2.5, 17-12-2026):**
- Cabana Iglesia, A. (2009). «A cultura do lume e os montes galegos. Aproximación a unha relación histórica». *Recursos Rurais* 5: 101–106. https://revistas.usc.gal/index.php/rr/article/view/5306/5745 (leídas las pp. 101–103; cita a Rey 1995 y Bouhier, no leídos). [`cabana_2009`]
- Rigueiro, A. et al. (2002). «Reducción del riesgo de incendios forestales mediante el pastoreo del caballo gallego de monte». *Cuadernos de la Sociedad Española de Ciencias Forestales* 14: 115–117. https://dialnet.unirioja.es/descarga/articulo/2976134.pdf (leído entero). [`rigueiro_2002`]
- Izco, J. et al. (2006). «Brezales: biodiversidad, usos y conservación». *Recursos Rurais* 2: 5–24 (pp. 17–19, releídas). [`izco_brezales_2006`]
- Wikipedia, «Ulex europaeus» y «Coppicing», consultadas el 17-12-2026 (fuente secundaria; [SIN VERIFICAR] en sus fuentes).
- Vega, J. A. et al. (2024). Modelos de carga de combustible por edad para tojales y brezales altos de Galicia. *Fire* 7(4): 126 (MDPI; texto completo leído el 19-12-2026 desde el PC, `../informes/pc-fuentes-2026-12-19.md`; título exacto y autores completos [SIN VERIFICAR]).
- Artículo de *Remote Sensing* 14(23): 6063 (2022) sobre matorrales de 2,5 a 10 años tras el fuego en Galicia (MDPI; texto completo leído el 19-12-2026; autores y título [SIN VERIFICAR]).
- Vistas solo en el buscador [SIN VERIFICAR]: estudio del Macizo Central Ourensano (core.ac.uk 322909497), «8 años»; Sobrado Correa (2023), *Historia Agraria* 89: 61–94. Pendientes en `../tareas-pc.md` §4, punto 16.

**Autores clásicos** (comprobados solo a través de fuentes secundarias):
- Estrabón, *Geografía* III 2, 9; III 3, 4–5 y III 3, 7. Traducciones: Gredos, Biblioteca Clásica Gredos 169 (libros III–IV; Meana y Piñero, 1992) y Loeb (H. L. Jones), consultada en LacusCurtius (penelope.uchicago.edu) en la revisión del 9-12-2026.

**Clima:**
- **Viento (§1.3, 24-12-2026):** Carballo Arceo, L. X. (1990). «Los castros de la cuenca media del río Ulla y sus relaciones con el medio físico». *Trabajos de Prehistoria* 47: 161–199 (pp. 185–186 leídas). https://tp.revistas.csic.es/index.php/tp/article/download/559/579/634 · AEMET, Sección de Climatología de la Delegación en Galicia (2017). «Características de la precipitación en Galicia». Blog de AEMET, 15-02-2017. https://repositorio.aemet.es/bitstream/20.500.11765/11710/1/Precipi_GAl_blog_AEMET_2017_12_16.pdf (leído entero desde el PC el 26-12-2026) · AEMET. *Climatología aeronáutica. Aeropuerto de Santiago (LEST)*, 1998–2011. https://repositorio.aemet.es/bitstream/20.500.11765/3649/1/LEST.pdf (tablas mensuales de viento leídas desde el PC el 26-12-2026; las medias anuales del informe son promedio simple de los 12 meses, cálculo de la lectura) · Artículo de *Ciencias Marinas* sobre el afloramiento y los vientos de la costa oeste gallega. https://www.redalyc.org/pdf/480/48023239002.pdf [autoría, año y página SIN VERIFICAR; solo el extracto] · «Situaciones típicas del mar en el litoral gallego». https://www.divulgameteo.es/archivos/articulos/meteoroteca/Situaciones-mar-litoral-gallego.pdf [autoría SIN VERIFICAR; solo el extracto].
- Desprat, S.; Sánchez Goñi, M. F.; Loutre, M.-F. (2003). "Revealing climatic variability of the last three millennia in northwestern Iberia using pollen influx data". *Earth and Planetary Science Letters* 213(1–2): 63–78. doi:10.1016/S0012-821X(03)00292-9
- Liu et al. (2023). Reconstrucción polínica de temperatura y humedad ibéricas a partir de 117 sitios. *Climate of the Past* 19: 803 y ss. https://cp.copernicus.org/articles/19/803/2023/ [título exacto y coautores SIN VERIFICAR].
- Martínez Cortizas, A. et al. (1999). "Mercury in a Spanish peat bog: archive of climate change and atmospheric metal deposition". *Science* 284(5416): 939–942.
- Mighall, T. M.; Martínez Cortizas, A.; Silva-Sánchez, N.; López-Costas, O.; López-Merino, L. (2023). "Climate change, fire and human activity drive vegetation change during the last eight millennia in the Xistral Mountains of NW Iberia". *Quaternary* 6(1): 5. doi:10.3390/quat6010005
- Schirrmacher, J. et al. Estudio sobre la variabilidad climática del Holoceno medio y final en el sur de Iberia. Versión aceptada: https://boris.unibe.ch/140406/1/schirrmacher_et_al_accepted_version_cut.pdf [revista y año SIN VERIFICAR].
- Lago de Ocelo (Pena Trevinca): resumen EGU25-11351 (2025). https://meetingorganizer.copernicus.org/EGU25/EGU25-11351.html [autoría SIN VERIFICAR].
- AEMET, valores climatológicos normales: A Coruña (1387), Santiago Aeropuerto (1428), Lugo Aeropuerto (1505, periodo 1985–2010) y Ourense (1690A). https://www.aemet.es/es/serviciosclimaticos/datosclimatologicos/valoresclimatologicos
- Ministerio de Agricultura, *Anuario de Estadística*, cap. 2 (precipitación mensual 1981–2010 con datos de AEMET; Ourense). https://servicio.mapa.gob.es/estadistica/pags/anuario/2021/TABLAS%20PDF/CAPITULO02/pdfc02_2.1.pdf

**Vegetación y fuego:**
- Conedera, M.; Krebs, P.; Tinner, W.; Pradella, M.; Torriani, D. (2004). "The cultivation of *Castanea sativa* (Mill.) in Europe, from its origin to its diffusion on a continental scale". *Vegetation History and Archaeobotany* 13: 161–179.
- Estudio de 2022 sobre la influencia romana en castaño y nogal a partir del polen. *Environmental Archaeology*. https://boris.unibe.ch/179968/1/2022_EnvironArchaeol_2137648.pdf [autoría SIN VERIFICAR].
- Gómez-Orellana, L.; Ramil-Rego, P. et al. (2021). Secuencia del humedal de Ponzos. *Boreas* [título exacto SIN VERIFICAR].
- Guillén Oterino, A. (2009). "Sobre la introducción del Castaño, *Castanea sativa*, en el Mediterráneo Occidental". *Zephyrus*. https://doaj.org/article/05b134eeda5e48af9712f51b9e5295b5 [volumen y páginas SIN VERIFICAR].
- Kaal, J.; Carrión Marco, Y.; Asouti, E.; Martín Seijo, M.; Martínez Cortizas, A.; Costa Casáis, M.; Criado Boado, F. (2011). "Long-term deforestation in NW Spain: linking the Holocene fire history to vegetation change and human activities". *Quaternary Science Reviews* 30(1–2): 161–175. doi:10.1016/j.quascirev.2010.10.006
- Kaal, J.; Criado-Boado, F.; Martínez Cortizas, A. et al. (2013). "Prehistoric land use at an archaeological hot-spot (the rock art park of Campo Lameiro, NW Spain)…". *Journal of Archaeological Science* 40(3).
- Estudio sobre los cambios de vegetación holocena de Campo Lameiro. *The Holocene* 20(1) (2010) [autoría y páginas SIN VERIFICAR].
- Krebs, P.; Conedera, M.; Pradella, M.; Torriani, D.; Felber, M.; Tinner, W. (2004). "Quaternary refugia of the sweet chestnut (*Castanea sativa* Mill.): an extended palynological approach". *Vegetation History and Archaeobotany* 13(3): 145–160. [Coautores tras Krebs SIN VERIFICAR.]
- Centro de Investigación Forestal de Lourizán (Xunta). Estructura genética de las poblaciones de castaño (2009–2012). https://lourizan.xunta.gal/sites/default/files/2009-2012estrutura-xenetica-das-poboacions-de-castinheiro.pdf
- López-Merino, L. et al. (2014). Estudio de un paisaje minero romano a lo largo de 2500 años (La Molina, **Asturias**). *Journal of Archaeological Science* 50: 208–218 [título exacto SIN VERIFICAR].
- Santos, L. (2004). "Late Holocene forest history and deforestation dynamics in the Queixa Sierra…". *Mountain Research and Development* 24(3): 251–257 (registro desde c. 2700 BP). doi:10.1659/0276-4741(2004)024[0251:LHFHAD]2.0.CO;2 [nombre completo del autor SIN VERIFICAR].
- Santos Fidalgo, L. et al. (1997). Secuencia holocena de las sierras gallegas [título SIN VERIFICAR].
- Silva-Sánchez, N.; Martínez Cortizas, A.; López-Merino, L. (2014). "Linking forest cover, soil erosion and mire hydrology to late-Holocene human activity and climate in NW Spain". *The Holocene* 24(6): 714–725. doi:10.1177/0959683614526934

**Fauna:**
- Best, J. et al. (2022). "Redefining the timing and circumstances of the chicken's introduction to Europe and north-west Africa". *Antiquity*. doi:10.15184/aqy.2021.90
- Gurke, M. et al. (2021). "Insight into the introduction of domestic cattle and the process of Neolithization to the Spanish region Galicia by genetic evidence". *PLoS ONE* 16(4): e0249537. [Inicial del primer autor SIN VERIFICAR.]
- Ecoticias (mayo de 2021). "Los restos de tres uros hallados en Galicia" (divulgación). https://www.ecoticias.com/naturaleza/209968_restos-tres-uros-hallados-galicia
- Lira Garrido, J. et al. (2025). "The genomic history of Iberian horses since the last Ice Age". *Nature Communications* 16. doi:10.1038/s41467-025-62266-z [inicial SIN VERIFICAR].
- López González, F.; Vila Taboada, M.; Grandal d'Anglade, A. (1999). "Sobre los grandes bóvidos pleistocenos (Bovidae, Mammalia) en el NO de la Península Ibérica". *Cadernos do Laboratorio Xeolóxico de Laxe* 24.
- De Martino, M. et al. (2025). "The dispersal of domestic cats from North Africa to Europe around 2000 years ago". *Science* (autor principal: C. Ottoni) [volumen y páginas SIN VERIFICAR].
- Vázquez Varela, J. M. Trabajo sobre los ungulados del Holoceno gallego. https://core.ac.uk/download/61898206.pdf [título y año SIN VERIFICAR].
- Vázquez Varela, J. M.; Rodríguez López, C. (1995). Nuevas aportaciones metodológicas al estudio de los concheros castreños del noroeste de la Península Ibérica: el castro de Punta dos Prados (Ortigueira, La Coruña, Galicia). *Zephyrus* XLVIII: 199–222 (`vazquez_rodriguez_1995`). El enlace que figuraba aquí (Dialnet 83852) es otro trabajo: los sondeos en el conchero de Punta de Cantodorxo (O Grove), *Gallaecia* 17 (1998): 177–198, con autoría por cotejar.
- Bejega García, V. et al. "El marisqueo en el noroeste de la Península Ibérica durante la Edad del Hierro y la Época Romana". https://dialnet.unirioja.es/descarga/articulo/6528860.pdf
- Castor: catálogo de hallazgos ibéricos en *Archaeofauna* (1995) y nota de la agencia SINC (2016); *Galemys* 37 (2025).
- Cabra montés: ficha de la SECEM (*Capra pyrenaica*) y documentación del MITECO.

**Costa y nivel del mar:**
- Alonso, A.; Pagés, J. L. (2010). Trabajo sobre la evolución holocena de la costa gallega [referencia completa SIN VERIFICAR; citado por González-Villanueva et al. y por el estudio de la isla de Areoso].
- Arribas Mocoroa, J.; Alonso Millán, A.; Pagés Valcarlos, J. L.; González Acebrón, L. (2010). Composición de arenas y transgresión holocena en la costa gallega. *The Holocene* [título exacto SIN VERIFICAR].
- Bao, R. et al. (2007). Estudio de la turbera de Traba (Laxe) [revista SIN VERIFICAR].
- Base de datos de nivel del mar holoceno de la costa atlántica europea (2018). *Quaternary Science Reviews* [autoría SIN VERIFICAR].
- "Cronología de la transgresión holocena en la Ria de Foz (Lugo, Galicia, España)". Registro: https://ariasmontano.uhu.es/entities/publication/5ca350f9-d635-42cf-8cbf-1df58aef70e8 [autoría y año SIN VERIFICAR].
- González-Villanueva, R. et al. Sistemas de barrera y laguna del noroeste ibérico. https://core.ac.uk/download/188103342.pdf [título y año SIN VERIFICAR].
- Estudio sobre la transgresión flandriense y las rías gallegas. *Cuadernos de Geología Ibérica*. https://revistas.ucm.es/index.php/CGIB/article/download/CGIB9191110037A/2616/2706 [autoría SIN VERIFICAR].
- Leorri, E.; Fatela, F.; Drago, T.; Bradley, S. L.; Moreno, J.; Cearreta, A. (2013). "Lateglacial and Holocene coastal evolution in the Minho estuary (N Portugal): implications for understanding sea-level changes in Atlantic Iberia". *The Holocene* 23(3). doi 10.1177/0959683612460786 (pendiente de usar para afinar el nivel del mar del Calcolítico).

**Ríos:**
- Artículo de la Universidade de Santiago sobre la leyenda del Limia y las tropas de Bruto, y divulgación (El Debate 2023; Xataka). Ver `05-conquista-romana.md`.
- Artículo sobre la vía romana por el Miño (Academia.edu, https://www.academia.edu/32479712) [autoría SIN VERIFICAR].
