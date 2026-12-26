# Fuentes leídas desde el PC · 26-12-2026 (tanda b, Iria)

Puntos de `docs/tareas-pc.md` §4: 6, 7 (los dos), 8 (los dos), 9 (siega), 10, 11, 12, 13, 15, 16, 20, 21, 22 y 28. El resto lo lleva otra tanda. No se repite lo del 19-12.

**Cómo leer este informe**

- **Leído entero**: texto completo del trabajo, recorrido entero.
- **Leído por pasajes**: tengo el texto completo, pero solo he leído las partes que tocan al punto.
- **Página abierta**: web leída a través del lector automático, que resume; las cifras se le pidieron literales.
- **Resumen** / **extracto**: solo el resumen del trabajo / solo lo que enseña el buscador. No valen como fuente comprobada.
- «Cálculo mío» marca lo que no está en la fuente.
- Las webs que rechazan accesos automáticos no se han rodeado. Nada de lo propuesto está aplicado: este archivo es lo único que he creado.

## Lo que cambia algo

| # | Qué | Dónde | Propuesta | Certeza |
|---|---|---|---|---|
| 1 | Mijo | `data/despensa.json` `kcal_por_kg_mijo` | 3780 → **3400** (rango 3380–3780) | [RECONSTRUCCIÓN] |
| 2 | Cebada | `data/despensa.json` `kcal_por_kg_cebada` | 3540 vale; ampliar el rango por abajo a 3320 | [RECONSTRUCCIÓN] |
| 3 | Panizo | `data/despensa.json` `kcal_por_kg_panizo` | 3310 se queda; quitar [SIN VERIFICAR] y corregir la cita | [RECONSTRUCCIÓN] |
| 4 | Bellota | `data/silvestres.json`, bellota, `kcal_100g` | 387 → **330**; `kcal_por_kg_bellota` 3300 se queda (rango 3200–3800) | [RECONSTRUCCIÓN] |
| 5 | Leche de cabra | `data/comida.json`, `caprino.kcal_por_litro` | 650 → **730** (710–750) | [RECONSTRUCCIÓN] |
| 6 | Carne por especie | `data/comida.json`, `kcal_por_kg_carne` | hoy 2000 para todas: cerdo **3000**, cabra **1650**, vaca 2100, oveja 2000 | [RECONSTRUCCIÓN] |
| 7 | Durezas | `data/necesidades.json` y `trabajo-tiempos-y-rendimientos.md` §10.3 | acarrear 0,9 → **0,7**; moler 0,8 → **0,9**; pastorear 0,4 → 0,5 | [RECONSTRUCCIÓN] |
| 8 | Monte bajo de roble | `paleoambiente.md` §2.5.3 | corta de leña a 10–20 años, no 15–30 | [RECONSTRUCCIÓN] |
| 9 | Dientes | `indumentaria-y-aspecto.md` §2.12 | 25–39 años: 0–1 piezas perdidas; las grandes pérdidas, desde los 50 | [RECONSTRUCCIÓN] |
| 10 | Puerperio | `conversacion-frases.md` §19.1 | los 40 días son norma cristiana; los 10 en cama, con apoyo gallego | [RECONSTRUCCIÓN] |
| 11 | Cileni | `pueblos-y-onomastica.md` §2.6 | millas del Itinerario comprobadas; *Aquae Calidae* = Cuntis tiene defensora publicada | ver punto 8 |
| 12 | Piedra decorada | `decoracion-y-objetos-personales.md` línea 11 | inicio en el s. II a. C. según dos autores; esvásticas en niveles prerromanos de Castromao | [DEBATIDO] |

Los cambios 1, 4, 5, 6 y 7 mueven cuentas del juego o lo que ve el jugador: son de Roi y Antía, y conviene medirlos antes. El 6 es el de más efecto.

## 6 y 20. Comida: panizo, mijo, bellota, leche y carne

**Panizo y mijo**

- Leído entero: Hariprasanna, K. (2023), «Foxtail millet: Nutritional importance and cultivation aspects», *Indian Farming* 73(01): 47–49. <https://epubs.icar.org.in/index.php/IndFarm/article/download/132571/49100/348412>. Tabla 1, panizo por 100 g: **331 kcal**, hidratos 60,9 g, proteína 12,3, grasa 4,3, fibra bruta 8. Remite a *Nutritive value of Indian foods* (NIN, 2007), **no** a la IFCT 2017.
- Página abierta: FAO, *Food composition tables for international use* (1949). <https://www.fao.org/4/x5557e/x5557e04.htm>. kcal por 100 g: panizo **343**, mijo común (*Panicum miliaceum*) **338**, cebada 332, trigo 334. La FAO avisa de que son datos históricos; dependen de cuánto salvado se quita.
- Consecuencia: el panizo (3310) queda respaldado. El mijo del juego (3780) sale de otra tabla y está un 12 % por encima de la FAO; en la misma tabla, mijo y panizo son casi iguales. Hoy el juego hace creer que el mijo alimenta bastante más.
- `nin_icmr_ifct`: la cita mezcla dos obras. Dejarla en «NIN (2007), citada por Hariprasanna 2023» y seguir en `false`: no he visto la tabla original.
- Densidad del panizo: solo extractos (0,85 g/cm³; 746,7–626,3 kg/m³ según humedad). Densidad de la escanda en espiguilla: nada.
- No abierto: `apeda.gov.in` (404).

**Bellota de carballo**

- Leído entero: Ayayee y Chivandi (2018), *Pakistan Journal of Botany* 50(5): 1907–1912. <https://mail.pakbs.org/pjbot/papers/1527617852.pdf>. Es ***Quercus robur***, de diez árboles ornamentales de Johannesburgo; bellota pelada y secada a la sombra. Por kg: proteína 87,7 g, grasa **45,5 g**, ceniza 29,1, fibra neutro detergente 247,6, energía bruta 17,38 MJ. La energía bruta es de calorímetro: el cuerpo no la aprovecha toda. No dan almidón ni taninos.
- Cálculo mío con esa composición: de unas 3300 kcal/kg (descontando la fibra) a unas 3800 (sin descontarla).
- Página abierta: Acquaticci et al. (2024), *Antioxidants* 13(12): 1526. <https://www.mdpi.com/2076-3921/13/12/1526>. Harina comercial de *Q. robur*: **322 kcal/100 g**, grasa 5,1 g. Es el valor de la etiqueta del fabricante, no una medida de los autores.
- Consecuencia: 3300 queda respaldado por dos vías. El 387 kcal/100 g de `silvestres.json` corresponde a una bellota con cerca de un 24 % de grasa, que no es el carballo (≈5 %).
- No abiertos: los repositorios de la Católica de Oporto y del IPB (piden verificación), `pubblicazioni.unicam.it` (403), De Gruyter (405).

**Leche y carne**

- Página abierta: la misma obra de la FAO, leche <https://www.fao.org/4/x5557e/x5557e0p.htm> y carne <https://www.fao.org/4/x5557e/x5557e0m.htm>.

| Producto | FAO, kcal/100 g | Por litro o kg | Juego hoy |
|---|---|---|---|
| Leche de vaca | 60–68 | ≈620–700 /L | 640 ✓ |
| Leche de oveja | 99 | ≈1020 /L | 1000 ✓ |
| Leche de cabra | 73 | ≈750 /L | **650, bajo** |
| Vacuno, canal flaca / media | 207 / 273 | 2070 / 2730 | 2000 ✓ (flaca) |
| Ovino, canal flaca / media | 167 / 317 | 1670 / 3170 | 2000 ✓ |
| Cabra, canal | 165 | 1650 | **2000, alto** |
| Cerdo, canal flaca / media | 376 / 457 | 3760 / 4570 | **2000, muy bajo** |

- El paso a litros usa densidad 1,03 (cálculo mío).
- Cerdo: propongo 3000 y no 3760, porque el cerdo castreño vivía en el monte y sería más magro que el de granja. Es supuesto mío [RECONSTRUCCIÓN]. Queda por mirar si `kg_carne_por_cabeza` es canal o carne limpia: estas cifras son de canal sin despiezar.
- No leído: USDA FoodData Central. `usda_fdc_sr_legacy` y `usda_fdc_frutos_secos` siguen en `false`.

## 12. Esfuerzo de los trabajos

- Página abierta: FAO/OMS/UNU (2004), *Human energy requirements*, cap. 5 <https://www.fao.org/4/y5686e/y5686e07.htm> y anexo 5 <https://www.fao.org/4/y5686e/y5686e0e.htm>. El anexo da cuántas veces el gasto en reposo cuesta cada tarea; las filas principales se pidieron dos veces.

| Tarea del juego | FAO (hombre / mujer) | Dureza hoy | Dureza que saldría |
|---|---|---|---|
| labrar (arar con caballo) | 4,8 / — | 1,0 | 0,95 ✓ |
| cavar | 5,6 / 5,7 | — | más de 1 |
| sembrar y escardar | 4,0 / 3,7 | 0,7 | 0,7 ✓ |
| segar / trillar (arroz) | 3,5–3,8 / 5,4–5,1 | 1,0 | 0,6 y 1,05; juntas, 0,85–1 ✓ |
| moler con piedra | — / 4,6 | 0,8 | **0,9** |
| acarrear 15–30 kg en llano | 3,5 / 3,5–3,9 | 0,9 | **0,6–0,7** |
| acarrear 35–60 kg | 5,8 / — | 0,9 | más de 1 |
| agua del pozo | — / 4,5 | (acarrear) | 0,85 |
| recoger leña / partirla | 3,3 / 4,2 | — | 0,5 / 0,8 |
| construir (acarrear madera / techar) | 6,6 / 2,9 | 1,0 | según la tarea ✓ |
| rozar (talar) | 6,9 / — | 1,0 | más de 1 |
| cazar | 3,2 / — | 0,6 | 0,5 ✓ |
| pastorear (andar despacio / cuesta arriba) | 2,8–3,0 / 7,1–5,4 | 0,4 | **0,5** |
| cuidar | — / 2,5 | 0,3 | 0,3 ✓ |
| hilar y tejer (obrero textil / coser) | 3,1–1,6 / 2,2–1,5 | 0,2 | 0–0,2 ✓ |

- La última columna es cálculo mío: escala recta con 1,4 → 0 y 5,0 → 1. Las filas de labrar, segar y tejer son analogías (caballo, arroz, fábrica).
- Una errata de la fuente: en trillar arroz (hombres) la media impresa, 5,4, queda fuera de su propio rango, 4,6–5,0.
- Corrige el orden de §10.3: con la carga normal del juego (22–25 kg), **moler cansa más que acarrear**. Si el acarreo es en cuesta, la diferencia se borra; por eso propongo 0,7 y no 0,6.
- Vida diaria (tabla 5.3): actividad «vigorosa», 2,00–2,40 veces el reposo; más de 2,40 cuesta mantenerlo. El ejemplo de un hombre rural de 20–25 años y 70 kg sin máquinas da 3925 kcal al día. La nota de `energia_persona_dia` en `data/economia.json` (adulto con trabajo duro, 2800–3500) debería admitir hasta ~3900 para un hombre joven y grande.
- Temperatura dentro de casas experimentales: no buscada.

## 15. Leña y trucha

**Leña**

- Leído por pasajes: Iriarte-Goñi e Infante-Amate (2019), *Historia Agraria* 77: 33–57, abierto en la revista. <https://www.historiaagraria.com/FILE/articulos/RHA77_iriarte-infante.pdf>. Tabla 1, año 1860, kg por habitante y día: **costa cantábrica 3,80**; interior norte de menos de 500 m, 4,10; interior norte 500–1000 m y montaña, 4,30; Mediterráneo 1,40; España 3,10.
- **No dan una cifra para Galicia.** Agrupan los partidos en ocho regiones y en el texto que he leído no se dice en cuál cae cada partido gallego; «Atlantic South coast» (2,00) lleva «South», así que no parece ser la nuestra. Lo prudente es ≈4 para el norte húmedo.
- La cifra es una estimación desde los montes, no un pesaje en casas, e incluye los usos no domésticos.
- Cálculo mío: una casa de 5–6 personas daría 19–23 kg al día, 7–8 t al año. La biblia (4–7 t) queda dentro del orden, por el lado bajo. Propuesta para §5.1: dejar 4–7 como valor y **subir el máximo a 8 t** [RECONSTRUCCIÓN].
- Leído por pasajes: Agra Sánchez, trabajo de fin de grado, USC (2020–2021). <https://minerva.usc.gal/bitstreams/1f579d58-2563-4696-8769-ff66770669ee/download>. La leña gallega tradicional era sobre todo **tojo maduro**, no madera. Cornide (s. XVIII) calcula 24 carros de tojo al año para leña por explotación (segunda mano, sin peso por carro). Buen detalle para el arte: el haz de tojo junto a la casa.
- Eiríksstaðir: `timarit.is` 403. Solo extracto: casa de 45 m², 2,28 kg/h, 54,72 kg/día, y los autores avisan de que no es el gasto diario normal. Sigue [SIN VERIFICAR].
- No abiertos: Zaguán y core.ac.uk (403), UJI (verificación), tesis de González Rodríguez (pasa de 10 MB).

**Trucha**

- Leída entera: ficha de *Salmo trutta* del inventario nacional (MITECO). <https://www.miteco.gob.es/es/biodiversidad/temas/inventarios-nacionales/salmo_trutta_linnaeus_1758_tcm30-98854.pdf>. Un solo periodo de freza, **de noviembre a enero**, con agua a 5–10 °C.
- `caza-pesca-metodos-y-poblaciones.md` línea 99: el rango vale; añadir que el centro es noviembre–enero y febrero, la cola [CONSENSO].

## 16. El monte que vuelve y los pleitos

- Leído por pasajes: Lasanta et al. (2021), *Cuadernos de Investigación Geográfica* 47(2): 477–521. <https://publicaciones.unirioja.es/ojs/index.php/cig/article/download/4755/3861>. Campo abandonado: hierba densa en 3–5 años; en clima húmedo, bosque joven en **30–40 años**.
- Leído por pasajes: Díaz Vizcaíno (2005), *Recursos Rurais*, Serie Cursos 2: 103–108 (Minerva, USC). Tojales y brezales altos maduros a los **10–15 años**, de 1–2 m o más y cubriendo casi todo; el tojo rebrota con fuerza tras el fuego.
- Leído por pasajes: Lage Picos (2003), *RIPS* 2(1–2): 109–123 (Minerva, USC). Estivadas: descanso medio de unos 20 años; en nota, 12–30 y hasta 40.
- Leído por pasajes: Marey Pérez (2006), *Recursos Rurais*, Serie Cursos 4: 23–35. <https://minerva.usc.gal/bitstreams/cc07a335-b7d3-4b21-8479-d48024d00e79/download>. Ritmo de cultivo del monte, 10–34 años (cita a Rey 1995); 6–8 años de cultivo alterno antes del descanso largo (cita a Bouhier 1984).
- Agra Sánchez (arriba): 21–41 años en el interior de Lugo, **12–20 en la costa** norte; en Ourense y la costa occidental, el monte se cultivaba poco.
- Leído por pasajes: Xunta, modelos silvícolas. <https://ficheiros-web.xunta.gal/transparencia/normativa-tramitacion/mediorural/MR-orde-modificacion-anexoI-orde-modelos-silvicolas.pdf>. Monte bajo de cerquiño (*Q. pyrenaica*) para leña: corta a 10–20 años. Es otra especie y una norma de hoy.
- Leído por pasajes: P. Agustín García (2012), proyecto de la UAB, parte 1. <https://ddd.uab.cat/pub/trerecpro/2012/hdl_2072_205712/PFC_PabloAgustinGarcia_part01.pdf>. Macizo Central Ourensano, hacia 1330 m: con 3 años sin fuego, matorral bajo; con 8, brezal alto. La frase de los «8 años» **no la he encontrado** en esta parte: sigue [SIN VERIFICAR], y es alta montaña, no el Umia.

**Qué hacer en `paleoambiente.md`**

- §2.5.1: la tabla aguanta. En «15–30 años, bosquete de abedul», añadir que el bosque joven general se da a los 30–40 [CONSENSO en el orden de magnitud].
- Estivadas: añadir 12–20 años para la costa norte junto a los 21–41 del interior.
- §2.5.3: cambiar 15–30 por 10–20 años, marcado como analogía [RECONSTRUCCIÓN]. Un rebrote del 25 % al año en `data/zonas.json` solo cuadra con leña menuda y tojo; para leña gruesa de roble saldría un 5–10 % (cálculo mío).

**Pleitos**

- Leído por pasajes: Castro Redondo (2022), *Magallánica* 8/16: 350–371. <https://fh.mdp.edu.ar/revistas/index.php/magallanica/article/download/6279/6391>. De 86 procesos de lindes conservados de la Real Audiencia, el 44,19 % (38) va contra otro grupo de vecinos y el 26,74 % (23) contra un particular. Casi todos los inicia un colectivo.
- Sirve a `cooperacion-y-conflicto.md` §9 como analogía moderna: **el lindero es pelea de comunidad contra comunidad** [RECONSTRUCCIÓN]. No dice qué parte de todos los pleitos eran de lindes o de aguas.
- Resumen solo: Sobrado Correa (2023), *Historia Agraria* 89, sobre rozas y estivadas.
- No abiertos: Balboa en UNIA (pide iniciar sesión), `usc.gal/hmoderna` (redirige a un aviso), `revistas.uma.es` (más de 10 MB).

## 28. Dientes

- Leído entero: Velasco Vázquez y Esparza Arroyo (2015), *Anales de Prehistoria y Arqueología* 31: 41–58. <https://revistas.um.es/apa/article/download/327631/228541>. Meseta, Edad del Bronce (Cogotas I), 43 personas. Caries en el 20,93 %; mujeres adultas, más del 58 %, y hombres, 16 %. Piezas perdidas en vida, 12,32 % de los alvéolos adultos, casi todas en hombres de 55–70 años. Sarro, 76,7 %. Desgaste bajo o medio, que sube con la edad: a los 17–25 casi todo es leve; pasados los 45, un tercio largo es fuerte.
- Leído entero: Veiga-Rilo, Martínez Cortizas y López-Costas (2024), *Archaeological and Anthropological Sciences* 16: 49. <https://minerva.usc.gal/bitstreams/1bfabbc3-c847-4fa1-a01d-a007127df681/download>. Pontevedra, ss. XIII–XVII. Caries en el 64 % (22 de 34); pérdidas en vida en el 62 % de los adultos; sarro, 72 %. Desgaste muy fuerte, que explican por pescado seco, arena y **harina con partículas de molino de granito**. Ciudad marinera y tardía: es techo, no valor normal.

**Qué hacer en §2.12 de `indumentaria-y-aspecto.md`** [RECONSTRUCCIÓN]

- 25–39 años: lo normal, 0–1 piezas perdidas; 3, solo como máximo.
- Desde los 50: pérdidas grandes, muy desiguales entre personas.
- Todos los adultos: sarro visible en unos tres de cada cuatro.
- El granito justifica dientes más gastados que en la Meseta.
- Más caries en mujeres: dato del Bronce de la Meseta; la causa (embarazos, dieta) es [DEBATIDO].
- Hierro del Noroeste: ningún estudio dental encontrado.

## 21. Hambre y reciprocidad

- Davies 1993 y Corbett 1988 **no abiertos** (`opendocs` 403, ScienceDirect 403, AgEcon 403, UNU 503). El orden en que una familia vende el ganado en una hambruna sigue [SIN VERIFICAR].
- Extracto que aconseja prudencia: una tesis de máster de Arizona sobre Ceará (Brasil, 2003) no encontró una secuencia fija entre las primeras medidas y la venta de bienes. No presentar la escalera como ley en el códice.
- Sahlins 1972: solo secundaria. Página abierta: <https://en.wikipedia.org/wiki/Reciprocity_(cultural_anthropology)>, que remite a *Stone Age Economics*, pp. 193–201: se da sin cuenta en la casa y entre parientes, a la par en la comunidad y a sacar ventaja con extraños. Apoya la E3; citarlo como «Sahlins, vía secundaria». Hay un PDF subido por un usuario en archive.org sin licencia clara: no usado.

## 22. Puerperio

- Leído por pasajes: González López, T. (2020), *Investigaciones Históricas* 40: 295–314. <https://dialnet.unirioja.es/descarga/articulo/7688408.pdf>. Lugo rural, ss. XVII–XIX. A los **cuarenta días**, purificación en la iglesia; hasta entonces la madre no entraba en ella ni iba al bautizo. Cama según la encuesta del Ateneo, en dos zonas de Pontevedra: **5–12 y 15–20 días**. Dependía de cómo fue el parto y de cuántas manos había en casa.
- Página abierta: Labayru, etnografía vasca. <https://www.labayru.eus/en/basque-ethnography-at-a-glance/quarantine-and-postpartum-customs/>. Unos 40 días en Orozko, 8–10 en Goizueta.
- Resumen: Dennis et al. (2007), *Women's Health* 3(4): 487–502 (PMID 19804024, por Europe PMC). 51 estudios de más de 20 países; se repiten el descanso, la ayuda organizada a la madre y las normas de comida. El resumen no da días.

**Qué hacer**

- `dias_parida` 10 se queda, ahora con apoyo gallego (5–20).
- `dias_puerperio` 40 puede quedarse como recuperación física, pero anotando que **el número 40 como norma viene de la purificación cristiana**: ningún personaje debe hablar de «los cuarenta días» como regla. [RECONSTRUCCIÓN]
- Idea para Roi: que la cama dure más en casas con más mujeres adultas. Es diseño: se consulta.

## 6 y 7. Lengua y música

- Leído por pasajes, con las conclusiones enteras: Luján (2009). <http://www.racv.es/files/07_Lujan.pdf>. Los nombres de los pueblos y de su gente son celtas en la mayoría de los casos; excepción posible, los *Seurri*; de los *Groui* no se puede concluir. Los nombres de **dioses y ríos**, en cambio, suelen ser indoeuropeos no celtas. Lo lee como población celta sobre una capa anterior.
- **Cileni**, el pueblo de Castrolandín (Luján, apartado 5): Plinio quizá los cuente entre los celtas; sus nombres personales son compatibles con ello, pero menos claros que los de los supertamarcos; el etnónimo no tiene etimología segura. Nombres atestiguados junto al étnico: *Caeleo*, *Cadroiolo*, *Caesarus*, *Albinus* hijo de *Alburus*, *Flauina*. Todos de época romana. Añadir a §2.6 [DEBATIDO].
- *Reburrus*: Luján lo llama el nombre hispánico antiguo más frecuente y no le parece celta.
- Leído por pasajes: Luján (2019), sobre el lusitano, versión del autor. <https://docta.ucm.es/rest/api/core/bitstreams/5bcef4ad-a05e-4e0d-9d8d-1205cbabca97/content>. La mayoría cree hoy que el lusitano no es celta (conserva la *p*); Untermann defendió lo contrario [DEBATIDO].
- Portas: página abierta (casi entera), Herrera Rando. <https://una-editions.fr/writing-to-the-gods-in-north-western-roman-hispania/>. La forma indígena es el nombre del dios en dativo, «Reo Cosoesoaegoe». La base de Heidelberg lee de otro modo (extracto): lectura [DEBATIDO]. Cierra la duda de la línea 434 de `pueblos-y-onomastica.md`.
- High Pasture Cave: página abierta. <https://soundyngs.wp.st-andrews.ac.uk/2025/lyres-before-harps-recent-scottish-archaeology/>. Solo hay un trozo de puente quemado; que sea de lira es interpretación de Purser y Lawson, y el resto del instrumento, conjetura. Las fechas varían entre fuentes: dejar «Edad del Hierro».
- **La lira sigue sin prueba en el Noroeste.** Ríos González (abajo) recuerda figuras galas con lira (Paule), que son bretonas.
- No abiertos: Kobie (pide CAPTCHA), Zaguán y UHI (403), RAE (403), UVaDoc (verificación). Silbatos de asta: siguen [SIN VERIFICAR].

## 8. Cileni y agua

- Leído (pasaje de la edición crítica, texto escaneado): *Itinerarium Antonini*, Parthey y Pinder (1848), Wess. 429–430. <https://archive.org/stream/itinerariumanto00pindgoog/itinerariumanto00pindgoog_djvu.txt>. Tude 24, Burbida 16, Turoqua 16, ***Aquis Celenis* 24**, ***Pria* (Iria) 12**, Asseconia 23. El escaneo confunde alguna cifra; las dos que importan se comprobaron dos veces.
- Quitar [SIN VERIFICAR] a las millas de §2.6. Doce millas (≈18 km) cuadran con Caldas–Padrón. Veinticuatro (≈35 km) son más que Pontevedra–Caldas: o la cifra está corrompida o Turoqua no es Pontevedra [DEBATIDO; observación mía].
- Leído por pasajes: González Soutelo (2005), *ArqueoWeb* 7(2). <https://webs.ucm.es/info/arqueoweb/pdf/7-2/gonzalez.pdf>. Confirma el ara de **Caldas de Reis a *Edovius***, dedicada por *Adalus*, hijo de *Clutius*. *Aquae Celenae* = Caldas. Propone ***Aquae Calidae* = Cuntis**, con dos aras a las ninfas y unas 500 monedas (12 legibles).
- Corregir la línea 124 de `pueblos-y-onomastica.md`: sigue siendo cierto que nadie lleva *Celenae* a Cuntis, pero *Calidae* en Cuntis ya no es idea nuestra, sino propuesta publicada [DEBATIDO].
- Límites de los Cileni: sin fuente. No abiertos: Pleiades y EDH (verificación), Wikipedia gallega (404), ETF de la UNED (más de 10 MB).
- **Agua de Castrolandín: sin avance.** El IGN no se ha consultado: hace falta mirar el servicio de mapas, no un texto. El nombre «río Gallo» sigue [SIN VERIFICAR].

## 9. Siega

- Leído entero: Martínez Martínez, A. (2002), *Agricultura* 837: 228–230. <https://www.mapa.gob.es/ministerio/pags/biblioteca/revistas/pdf_Agri/Agri_2002_837_228_230.pdf>. En Quirós (Asturias), hasta hace unos 40 años, la escanda se cogía con **dos palos de unos 50 cm y 2–3 cm de grueso, unidos por una correa de unos 30 cm**: se pinzan las cañas, se tira hacia arriba y las espigas caen en una bolsa con aro a la cintura.
- Da a Xoán medidas para las *mesorias* (el texto no usa ese nombre en lo que describe). Que vengan de la Prehistoria es opinión del autor: [RECONSTRUCCIÓN].
- Grillos: *Graellsia* no abre (certificado no válido). No abiertos: Digibuo, Persée, Viladonga; Plinio XVIII en LacusCurtius, tampoco (certificado).

## 7 y 10. Indumentaria, decoración y objetos

- Leído por pasajes: González-Ruibal (2004), *e-Keltoi* 6. <https://minds.wisc.edu/bitstreams/5c45a2d8-a8b9-4df4-85d1-460adc9f50e1/download>. Propone los **ss. II–I a. C.** para la piedra decorada del sur, con A Forca como inicio en el s. II. En Castromao, esvásticas de niveles prerromanos de los ss. II–I a. C. (por comunicación personal de Orero Grandal). Unos 150 torques, la mayoría en el norte de Galicia. Guerreros de los ss. II–I a. C., con torques, *viriae*, cinturón y ropa decorados.
- Leído (menos las láminas): Carballo Arceo (1996), *Minius* V: 65–75. <https://revistas.uvigo.es/index.php/mns/article/download/2914/2702/5807>. La Forca: poblado del s. IV a. C. a fines del II o del I a. C.; su piedra decorada, entre inicios del II y fines del I a. C. Responde a Calo (1994) y a Peña Santos (1992), que la ven romana.
- Leído por pasajes: Ríos González (2022), *Portvgalia* 43: 53–87. <https://ojs.letras.up.pt/index.php/Port/article/download/12213/11105/42733>. En las estatuas, los brazaletes son casi generales y el torques, no (Lezenho y Sanfins). La ropa pudo ser de dos piezas cosidas y ceñidas por el cinturón. Lleva las estatuas a época julio-claudia, contra González-Ruibal: fecha [DEBATIDO].
- Leída entera: ficha del **trisquel de Castromao**, Museo de Ourense, septiembre de 2006. <https://musarqourense.xunta.gal/sites/default/files/doc/peza_mes/2006/9/pm_2006_09esp.pdf>. Granito, 44 × 46 × 11 cm; trisquel calado de 29 cm; ss. I a. C.–I d. C.; hallado en un derrumbe, sin nivel concreto. Pudo ser celosía, pero no es seguro.
- Página abierta: RAG, *goxo*: cesto grande y hondo, con asas. Sin medidas. <https://academia.gal/dicionario/-/termo/busca/goxo>. *Patela*: el diccionario no devolvió la entrada.
- Sacos de Hallstatt (30 kg de sal): siguen en extracto; las páginas del museo de Viena dan 404.

**Qué hacer en `decoracion-y-objetos-personales.md`**

- Línea 11: poner nombres a la postura prerromana (Carballo 1996, González-Ruibal 2004) frente a Peña Santos y Calo. **No cambia el juego**: hacia el 300 a. C. sigue sin haber piedra decorada.
- Línea 54: el trisquel de Castromao pasa de extracto a leído; quitar [SIN VERIFICAR].
- La recomendación de no usar esvásticas en la interfaz se mantiene.

## 11 y 13. Cubierta de la cabaña y pulmonía

- 11: sin novedad (Mytum y Meek se leyó el 19-12). Zimmermann 1998, no buscado.
- 13: sin novedad. Robles et al. (1996), *Revista Española de Salud Pública* 70(2): 221–233, no abre (403 y dominio caído). La parte respiratoria de la mortalidad antigua sigue sin fuente.

## Qué sigue sin abrirse

- Orden de venta del ganado en una hambruna (Davies, Corbett) y Sahlins de primera mano.
- Almidón y taninos de *Q. robur*; peso de la escanda en espiguilla; tablas USDA e IFCT originales.
- Leña de Eiríksstaðir; la asignación de los partidos gallegos (documento de trabajo 1702 de la SEHA).
- La frase de los «8 años» (parte 2 del proyecto de la UAB).
- Silbatos de asta (Kobie), límites de los Cileni, red de agua del IGN.
- Dientes de la Edad del Hierro del Noroeste y mortalidad respiratoria de 1900.

Kobie, EDH, Pleiades y UVaDoc piden verificación humana: alguien del estudio tendría que abrirlas a mano.

## Ids de `data/fuentes.json`

**Pueden pasar a `"verificada": true`**

- `fao_energia_2004`: leídas en línea las partes que se usan (cap. 5 y anexo 5), no la obra entera. Citar «tabla 5.3 y anexo 5».
- `lujan_2009`: texto completo disponible; leídos los Cileni, *Reburrus* y las conclusiones, no el artículo entero.

Si el criterio exige haber leído la obra entera, ninguna de las dos lo cumple.

**No pueden pasar**

- `nin_icmr_ifct` (corregir la cita), `usda_fdc_sr_legacy`, `usda_fdc_frutos_secos`, `unu_lactancia`, `martin_seijo_2008`.

**Fuentes nuevas que se pueden añadir**

- Leídas enteras: Ayayee y Chivandi 2018; Hariprasanna 2023; Velasco y Esparza 2015; Veiga-Rilo et al. 2024; Martínez Martínez 2002; Carballo Arceo 1996 (menos las láminas); ficha de la trucha (MITECO); ficha del trisquel de Castromao.
- Leídas por pasajes: Iriarte-Goñi e Infante-Amate 2019; Lasanta et al. 2021; Díaz Vizcaíno 2005; Lage Picos 2003; Marey Pérez 2006; González López 2020; Luján 2019; González Soutelo 2005; González-Ruibal 2004; Ríos González 2022; Castro Redondo 2022; Itinerario (Parthey y Pinder 1848).
- Página abierta: FAO 1949 (tablas de alimentos); Acquaticci et al. 2024.

---

## Revisión de Iria en la nube (26-12-2026): qué se ha aplicado

Mismo criterio que en la parte A: desde la nube no abre ninguna de estas webs, así que no he podido cotejar nada; lo **leído entero** o **por pasajes** quita el [SIN VERIFICAR] del pasaje; la **página abierta** con el lector vale para el contenido, marcada; **resumen** y **extracto**, no.

| # / punto | Estado | Dónde | Notas |
|---|---|---|---|
| 8 · Monte bajo de roble | **Aplicado con cambios** | `paleoambiente.md` §2.5 (anclas), §2.5.1, §2.5.3 | No sustituyo 15–30 por 10–20: la norma de la Xunta es de hoy y del cerquiño. Queda un turno de **10–30 años** y un rebrote de leña gruesa del 3–10 % |
| 16 · Monte que vuelve, estivadas | **Aplicado** | `paleoambiente.md` §2.5 y §2.5.1 | Lasanta, Díaz Vizcaíno, Lage, Marey, Agra; el «8 años» sigue [SIN VERIFICAR] |
| 16 · Pleitos | **Aplicado** | `cooperacion-y-conflicto.md` §9.1 | Analogía moderna, [RECONSTRUCCIÓN] |
| 9 · Dientes (28) | **Aplicado** | `indumentaria-y-aspecto.md` §2.12 y línea del cuerpo | La tabla de arte cambia: 0–1 piezas a los 25–39 → Xoán |
| 10 · Puerperio (22) | **Aplicado** | `diseno/conversacion-frases.md` §19.1 | Ninguna frase del banco dice «cuarenta días»; queda escrito que no se diga |
| 11 · Cileni, *Aquae Calidae*, Itinerario | **Aplicado** | `pueblos-y-onomastica.md` §2.6 (tabla y desarrollo) | Añadido el debate de *Turoqua*. El ara de *Edovius* ya es de Caldas |
| 6–7 · Luján, Portas, lira | **Aplicado** | `pueblos-y-onomastica.md` §2.6 y línea de Portas; `musica-y-sonido-instrumental.md` | El códice `castrenos-galaicos-y-celtas.md` ya cita a Luján 2009: sin cambio |
| 12 · Piedra decorada, trisquel | **Aplicado** | `decoracion-y-objetos-personales.md` (resumen, tabla de motivos y §2.9) | La frase «símbolos solares de carácter apotropaico» sigue [SIN VERIFICAR]: la ficha se leyó, pero el informe no la recoge |
| 15 · Leña | **Aplicado** | `trabajo-tiempos-y-rendimientos.md` §5.1 y tabla | Máximo a 8 t; el haz de tojo, para el arte |
| 15 · Trucha | **Aplicado** | `caza-pesca-metodos-y-poblaciones.md` | — |
| 9 · Siega | **Aplicado** | `trabajo-tiempos-y-rendimientos.md` §3 | Las medidas, para Xoán; el nombre *mesorias* no sale en el texto |
| 12 · Durezas | **Aplicado en la biblia** (el orden); los datos, no | `trabajo-tiempos-y-rendimientos.md` §10.3 y tabla | El orden pasa a moler > acarrear |
| 6 y 20 · Mijo, panizo, bellota | **Aplicado en la biblia** (la comparación); los datos, no | `economia-dieta-y-calendario.md` §4.1; `caza-pesca-recoleccion-y-fauna.md` | Dictamen abajo |
| 21 · Hambre y Sahlins | **Aplicado** | `cooperacion-y-conflicto.md` §9.1 | Sahlins, vía secundaria; la «escalera», [SIN VERIFICAR] |
| 11 y 13 | Sin cambio | — | Sin novedad en el informe |
| `data/fuentes.json` | **No aplicado** | — | `fao_energia_2004` y `lujan_2009` pueden pasar a `true` **solo con el alcance en la nota** («tabla 5.3 y anexo 5»; «apartado 5 y conclusiones»). Que lo haga Antía con los datos |

## Dictamen de Iria sobre los cambios de `data/` (para Roi y Antía)

No toco `data/`. Por fila: si la cifra se sostiene y con qué rango. **Ojo:** las kcal de `despensa.json` son «solo para enseñar» (kilos en pantalla); las de `comida.json` y las durezas mueven la simulación.

| Fila | Dato hoy | ¿Se sostiene la propuesta? | Valor y rango que defiendo | Certeza |
|---|---|---|---|---|
| 1 · `kcal_por_kg_mijo` (despensa) | 3780 (USDA, «Millet, raw») | **En parte.** 3780 no está mal para mijo descascarillado en la tabla del USDA; el problema es que el panizo sale de otra tabla. En una misma tabla, mijo ≈ panizo (FAO: 338 y 343) | Mijo y panizo **iguales**: 3400 si se toma la FAO, o los dos hacia 3500–3700 si se queda el USDA; rango 3300–3800 | [RECONSTRUCCIÓN] |
| 2 · `kcal_por_kg_cebada` | 3540 | **Sí.** 3540 (USDA) vale; la FAO da 3320 | 3540; rango 3320–3540 | [RECONSTRUCCIÓN] |
| 3 · `kcal_por_kg_panizo` | 3310 | **Sí**, con la cita corregida («NIN 2007, citada por Hariprasanna 2023»; `nin_icmr_ifct` sigue en `false`) | 3310–3430; ver fila 1 | [RECONSTRUCCIÓN] |
| 4 · bellota, `kcal_100g` (silvestres) | 387 (USDA, bellota con un 24 % de grasa) | **Sí.** El carballo tiene ≈ 5 % de grasa | 330; rango 300–380, bellota **seca y pelada**. `kcal_por_kg_bellota` 3300 se queda (3200–3800). La recolección de `zonas.json` va en kcal netas: no le afecta | [RECONSTRUCCIÓN] |
| 5 · leche de cabra, `kcal_por_litro` | 650 | **Sí, está baja.** FAO 73 kcal/100 g (≈ 750/L); el USDA, de memoria y sin cotejar, ronda las 69 (≈ 710/L) | 730; rango 700–750 | [RECONSTRUCCIÓN] |
| 6 · carne, `kcal_por_kg_carne` | 2000 para las cuatro | **Sí en el sentido (el cerdo da mucho más y la cabra menos), con una condición previa.** Las cifras de la FAO son de canal **sin despiezar**: hay que decidir antes si `kg_carne_por_cabeza` (vaca 120, oveja y cabra 15, cerdo 50) es canal con hueso o carne limpia. Si es canal con hueso, a todas les sobra un 15–25 %. Con 120 kg para una vaca castreña pequeña parece canal | Si se queda la base de hoy (canal): **cerdo 2600–3000** (magro de monte, con la manteca comida), **cabra 1400–1650**, oveja 1700–2000, vaca 1700–2000. Si `kg_carne` pasa a carne limpia: cerdo 3000, cabra 1650, oveja 2000, vaca 2100, como propone el informe. **Es el cambio de más efecto:** el cerdo se sacrifica al 60 % al año | [RECONSTRUCCIÓN] |
| 7 · durezas | acarrear 0,9, moler 0,8, pastorear 0,4 | **Sí el orden; las cifras siguen siendo equilibrio.** La escala 1,4 → 0 y 5,0 → 1 es una construcción del lector, no de la FAO | acarrear **0,7–0,8** (en Cuntis casi todo es cuesta), moler **0,9**, pastorear **0,5** | Orden: [RECONSTRUCCIÓN] con FAO 2004; cifras: equilibrio |
| `energia_persona_dia` (nota) | 2200 de media; nota con 2800–3500 para trabajo duro | **Sí, solo en la nota.** Los 3925 de la FAO son de un hombre de 70 kg; los castreños eran bajos (`indumentaria-y-aspecto.md`), así que es techo, no media | Nota: hasta ~3900 para un hombre joven y grande en trabajo vigoroso; la media no cambia | [CONSENSO] sobre el dato; traslado, [RECONSTRUCCIÓN] |
| Leña por casa (biblia; datos de `zonas.json`) | 4–7 t al año | **Sí, el techo** | 4–8 t; ver si el gasto de `zonas.json` queda dentro | [RECONSTRUCCIÓN] |
| `dias_parida` 10, `dias_puerperio` 40 | — | **Sí, los dos** (10 con apoyo gallego, 5–20; 40 como recuperación física) | Sin cambio en los datos; en el texto, nunca «los cuarenta días» | [RECONSTRUCCIÓN] |

**Choques con lo que ya dicen `data/` y la biblia:** (a) `silvestres.json` marca la bellota `consenso` con la fuente del USDA, que es de otra bellota: la presencia es consenso, la energía no; (b) la nota de las especies de `comida.json` dice «kcal por litro y por kg de carne, orientativas [SIN VERIFICAR] (§3.7)»: con la FAO pasa a [RECONSTRUCCIÓN] con fuente; (c) `comida.json` `kcal_por_kg` (3300 para todo el grano) no cambia: es la media de una dieta de escanda.
