# Conversación · Banco de frases de M2 (temas de charla de Una vida)

**Estado:** primera versión de Iria (17-12-2026), escrita para `conversacion.md` §5 (Roi, P530–P538) y P457 (al menos 6 textos por plantilla). Las frases siguen la guía de habla (`historia/guia-de-habla.md`) y no salen de lo que el núcleo registra. Las doy por revisadas como autora; conviene una pasada en modo revisión (otra instancia) antes de marcar `revisado_iria: true` en `data/charla.json`.
**M2b (Iria, 18-12-2026, P793–P794):** 1k, 1l, la coletilla `con_dote` de 3b, 7h–7l, 8g y el tema 10 (§13), con sus huecos (§0) y condiciones nuevas (§12). Sin revisar en modo revisión.
**No toca `data/`:** el esquema lo hace Antía al programar M2 (P537). Las plantillas llevan un `id` propuesto y su `fuente` (los nombres de §8.1 o, si no existen, uno descriptivo que Antía puede renombrar).

## 0. Cómo leer este archivo

**Huecos** (los rellena el texto con lo que diga la simulación; ninguno lleva cifras):

| Hueco | Qué es | Ejemplo |
|---|---|---|
| `{persona}` | La persona de la que se habla (tercera persona), con su nombre de `nombres.json` | «Medama» |
| `{otra_persona}` | Una segunda persona (el contagiado de 8b) | «Reburrus» |
| `{madre}`, `{pareja}` | La madre de un recién nacido; la pareja en una unión | «Camala» |
| `{o\|a}`, `{el\|ella}`, `{lo\|la}`, `{el\|la}` | Concordancia con el sexo de `{persona}` (o de `{nino}` en 9a) | «cansad{o\|a}» → «cansada» |
| `{casa}` | La casa, por su cabeza | «la casa de Camalus» |
| `{los_de}` | La misma casa como gente | «los de Camalus» |
| `{fuera}` | Otro castro, con las formas de la guía §4.5 | «los de abajo», «los del otro lado del río» |
| `{fuera2}` | M2b (10h): el segundo castro de un robo entre vecinos, el que pierde el ganado; mismas formas que `{fuera}` y nunca el mismo que él (Iria, 19-12-2026; hueco nuevo, → Antía) | «los del paso» |
| `{pariente}` | Parentesco con tu persona | «tu madre», «tu primo» |
| `{pariente_suyo}` | Parentesco con `{persona}`, sin posesivo | «madre», «hija» |
| `{criatura}` | Sexo del recién nacido | «un niño», «una niña» |
| `{nino}` | El niño o la niña que hay que cuidar, con artículo o por su nombre | «la pequeña», «Albura» |
| `{cultivo}` | Cultivo con artículo (los que cosecha el núcleo) | «la escanda», «la cebada», «el mijo», «el panizo», «las habas» |
| `{como}` | Cómo ha dado la cosecha propia | «bien», «justo», «poco» |
| `{faena}` | Faena del año que se acerca, con artículo | «la siega», «la siembra del mijo», «la trilla», «la bellota», «la matanza» |
| `{fiesta}` | La fiesta, con su nombre reconstruido (guía §3.1) | «la fiesta de la siega», «los días más cortos» |
| `{lugar}` | Sitio de `zonas.json`, tal cual | «el robledal del valle», «el barrero del cerro» |
| `{visto}` | Texto de una línea vista de `zonas.json` (ya es una frase entera) | «Tierra hozada por los jabalíes bajo los robles.» |
| `{a_zona}`, `{a_encargo}` | A dónde se va, con preposición | «a por leña», «al pasto», «a cazar», «a explorar el monte» |
| `{parte}`, `{falta}` | Una tarea de la obra, hecha o por hacer | «los postes», «el armazón», «las paredes», «el barro de las paredes», «la cubierta», «el suelo y el hogar», «la puerta» |
| `{material}` | Material del montón o de la cubierta | «barro», «piedra», «varas», «brezo», «junco», «retama», «paja» |
| `{cuanto_techo}` | Lo perdido de la cubierta (de la milésima de `kWorkDamage`) | «un trozo de techo», «medio techo», «casi todo el techo» |
| `{propuesta}` | Lo que se propone cuando se juntan las casas, en corto | «lo del muro», «lo de guardar grano para todos» |
| `{razon}` | Una razón de la casa de `asamblea.json` (P504), tal cual | «Somos pocos brazos, y esto nos los quita.» |
| `{motivo}` | El «no» de una casa a la obra (`work_decline`), tal cual | «Nuestra cubierta aguanta» |
| `{tarea}` | La faena de una franja, con artículo | «el campo», «la leña», «el ganado», «la obra» |
| `{compromiso}` | Un compromiso de §7.3, en infinitivo | «echarnos una mano en la obra», «quedarte con la pequeña», «ir a ver a Medama» |
| `{cuando}` | Día y franja que vienen | «mañana por la mañana», «esta tarde» |
| `{cuando_dia}`, `{franja_pasada}` | Día o franja pasados | «hoy», «ayer»; «ayer por la tarde» |
| `{dias}` | Duración en palabras, nunca en cifras | «dos días», «tres días», «unos días», «muchos días» |
| `{los_de_ofendida}` | En 7h–7l, la casa ofendida como gente (la dice un pariente que no vive en ella) | «los de Medamus» |
| `{los_de2}` | En el tema 10, la segunda casa (la señalada; en 10f, la que se va) | «los de Burnus» |
| `{sitio}` | Sitio de `zonas.json` del suceso 67, con artículo (contraer «de el» → «del») | «las tierras de abajo» |
| `{pastor}` | Quien llevaba el ganado (7h); `{o\|a}` concuerda con él o ella en esa plantilla | «Albura» |
| `{muerto}` | El muerto cuyo ganado se reclama o se reparte (7k, 8g, 10) | «Camalus» |
| `{por_que}` | Causa del tema 10, en corto: «por el ganado que se les metió en el sembrado», «por la linde de {sitio}», «por los días de trabajo», «por lo que pasó en {fiesta}», «por el ganado de {muerto}», «por la leña», «por la pelea»; el fuego (52 causa 7, P994–P999): «por el fuego que se escapó de la quema» (Iria, 19-12-2026: no dice de quién era la quema, como el parte de P994) | — |
| `{lado}` | La casa con la que está la de quien habla, como gente (réplica del tema 10) | «los de Camalus» |
| `{especie}` | Las especies del suceso 75 o 76, con artículo y en palabras | «las vacas», «las ovejas y las cabras», «los cerdos» |
| `{ganado_dote}` | Lo que se lleva en la dote (suceso 74), sin cifras | «una vaca», «unas cabras», «unas ovejas», «unos cerdos», «una vaca y unas cabras» |

**Reglas para Antía al montar las frases:**
- Si una frase empieza por un hueco, se pone en mayúscula la primera letra («{cultivo}, dentro» → «La escanda, dentro»).
- Las comillas dentro de una frase van con “ ” (8e).
- Nada de cifras: `{dias}` pasa de «cinco días» a «unos días» y de diez a «muchos días».
- Las notas entre paréntesis después de una frase (*callada*, *audaz*, *solo si…*) son condiciones, no texto.
- **`si: primera_vez`** (Iria, P925): el texto da la noticia como nueva («¿Te has enterado…?», «Entre tú y yo…»); solo sale si tu persona no lo sabía. En la segunda voz (§12.7 de `conversacion.md`) no sale. Cada plantilla de los temas 2, 3, 4, 6 y 7 conserva frases sin esta marca.
- **Tema 10 y «los nuestros»:** si una de las dos casas es la de quien habla, `{los_de}` o `{los_de2}` se dice «los nuestros»; si es la de tu persona y quien habla no vive en ella, «los tuyos». Todas las frases del tema 10 van en plural para que eso concuerde.
- **7h–7l dichas a la cara (P1153; Iria, 19-12-2026):** si la casa señalada es la de tu persona, `{los_de}` es «los de tu casa» y **`{casa}` es «tu casa»** («Hemos ido a tu casa a quejarnos»). Las frases marcadas `no_a_tu_casa` no salen en ese caso: es una marca como `primera_vez` (`"no_a_tu_casa": true`), no una condición, porque esas frases ya llevan la suya. Si Antía no puede cambiar `{casa}`, marcar también 7h-5, 7j-4, 7j-8, 7k-4, 7l-2 y 7l-6.

**Carácter** (§3 de `conversacion.md`): las frases marcadas *callada* van a quien tiene `habladora` baja, las *habladora*, a la alta; *audaz* y *tímida* siguen a `boldness_of`. Las demás valen para cualquiera. Ninguna plantilla depende de esas marcas para llegar a 6.

**Marcas.** Todas las frases son **licencia** (el castellano, 0020 §5) y, por lo que dicen, **[RECONSTRUCCIÓN]** de lo que diría alguien del castro (guía §6). Esa es la marca por defecto y no se repite. Solo se marca aparte una frase que lleva un dato o un saber de época: **[C]** consenso, **[R: analogía]** reconstrucción con su analogía. Las que no llevan marca no afirman nada que no venga del núcleo.

**Lo que no dice nadie** (comprobado en todas):
- palabras de la lista de la guía §3.8 (ni de error ni de aviso: no sale «hora», «semana», «votar», «cielo», «jefe», «vale»…);
- nada sobre cómo se entierra o se llora a un muerto: el ritual funerario castreño **no se conoce** (biblia, `guerra-creencias-y-comercio.md` §3.4, [CONSENSO]);
- ninguna fase de la luna como fecha: el núcleo no la tiene (§11, punto 2).

---

## 1. La cosecha y el tiempo (tema 1)

### 1a `tiempo_lluvia` · lluvia del día, fuera de la siega (`weather_today`)
1. «No para de llover. Hoy no se seca nada.»
2. «Con esta agua, los caminos estarán hechos barro.»
3. «Por poniente viene más agua.» [R: el tiempo atlántico de Galicia entra por el oeste; observación física, sin fuente de época]
4. «Otra vez mojados hasta los huesos.»
5. «Si sigue así, los regatos se saldrán.»
6. «Con esta lluvia no hay quien encienda la leña.»
7. «Agua otra vez.» (*callada*)
8. «Llueve y llueve. Cuando la niebla no se levanta del valle por la mañana, ya no escampa en todo el día.» (*habladora*) [R: observación local de tipo etnográfico; no tengo fuente de época ni de refranero leída]

### 1b `siega_lluvia` · lluvia en la siega (`weather_today` en la siega, o `kWeather` E)
1. «Si sigue así, no se secan los haces.»
2. «Con esta agua, el grano se nos va a echar a perder en la espiga.» [R: el grano mojado en la espiga germina o se pudre; agronomía general]
3. «Hay que meter lo segado antes de que caiga más.»
4. «Tanto trabajo para que ahora se moje.»
5. «Cada día que llueve en la siega es grano que se pierde.»
6. «Mañana, si escampa, todos al campo. Hasta los pequeños.» [R: en la siega trabajan todos los brazos, biblia `economia-dieta-y-calendario.md`, calendario]
7. «Mal año para segar.» (*callada*)

### 1c `helada` · helada del día (`weather_today`), `kWeather` B o C
1. «Esta noche hiela. Mañana el campo estará duro como piedra.»
2. «Noche clara y sin viento: mañana, escarcha.» [R: las noches despejadas y en calma hielan más; observación física]
3. «Con esta helada, las terneras y los corderos dentro.» (Iria, 23-12-2026, P1464: tras un robo, «esta noche» se leía como del ganado robado)
4. «Con este frío, la leña se va el doble.»
5. «La helada ha quemado lo tierno del campo.» (*solo `kWeather` C, helada tardía*)
6. «No siento los dedos. Que no falte fuego esta noche.»
7. «Hoy la escarcha no se ha ido hasta media mañana.» (*contada más tarde: «Ayer la escarcha no se fue hasta media mañana.»*)

### 1d `cosecha_otra` · `kHarvest` de otra casa
1. «{los_de} ya han metido {cultivo}.»
2. «He visto a {los_de} recogiendo {cultivo} desde el alba.»
3. «{los_de} ya tienen {cultivo} en casa.»
4. «Hoy {los_de} han acabado con {cultivo}.» (*contada más tarde: «Ayer {los_de} acabaron con {cultivo}.»*)
5. «Las tierras de {los_de} ya están limpias de {cultivo}.»
6. «Pasé junto a las tierras de {los_de}: estaban acabando con {cultivo}.»
7. «{los_de} ya tienen la escanda dentro, en espiga, como se guarda siempre.» (*solo escanda*) [C: en Crastoeiro la escanda se guardaba en espiguillas, Seabra et al. 2018, biblia `economia-dieta-y-calendario.md` §1.1 y §5; «como siempre», R]
- Coletilla si la cosecha de esa casa fue buena (frente a lo que esperaba por su campo): «Dicen que les ha dado bien.» · «Vienen bien cargados.» · «Buen año para ellos.»
- Coletilla si fue mala: «Dicen que ha dado poco.» · «Poco grano para tanto trabajo.» · «Lo suyo ha venido flojo.»

### 1e `cosecha_propia` · `kHarvest` de la casa de quien habla
1. «Ya tenemos {cultivo} en casa.»
2. «Hemos acabado con {cultivo}. Me duele toda la espalda.»
3. «{cultivo}, dentro. Una cosa menos.»
4. «Hoy hemos recogido lo último de {cultivo}.» (*contada más tarde: «Ayer recogimos lo último de {cultivo}.»*)
5. «Con {cultivo} dentro se duerme más tranquilo.»
6. «Este año {cultivo} nos ha dado {como}.»
7. «La escanda la guardamos en espiga, que así aguanta.» (*solo escanda*) [C: almacenaje en espiguillas, Seabra et al. 2018; «aguanta», R]

### 1f `verano_seco` · `kWeather` F
1. «No cae una gota desde hace días. El mijo lo nota.» (*solo en verano, con mijo sembrado*)
2. «La fuente baja cada día más.»
3. «El pasto está amarillo. Las vacas tienen que subir más arriba.»
4. «La tierra se abre de seca.»
5. «Si no llueve pronto, el panizo se queda en nada.» (*solo con panizo sembrado*)
6. «Polvo en todo el camino. Hace años que no veía un verano así.»
7. «Seco. Muy seco.» (*callada*)
8. «A ver si llueve antes de que se agoste todo.»

### 1g `lluvias_largas` · `kWeather` A, D o G
1. «Tanta agua pudre la simiente en la tierra.» (*solo tras la siembra*)
2. «Llevamos días sin ver el sol.»
3. «Con el campo así no hay quien siembre.» (*solo en la siembra*)
4. «El río viene crecido y turbio.»
5. «Se nos moja todo: la leña, la ropa, el grano.»
6. «Este año el agua no da respiro.»
7. «No hay manera de secar nada junto al fuego.»
8. «Los caminos están hechos un barrizal.»

### 1h `temporal` · `kWeather` T (local)
1. «Qué noche. Pensé que el viento se llevaba la casa.»
2. «El temporal ha tumbado ramas por todo el monte.»
3. «¿Cómo ha aguantado vuestra cubierta?»
4. «No he pegado ojo con el viento.»
5. «Así entra el invierno: a golpes.» (*solo en otoño e invierno*)
6. «Menos mal que ya ha pasado.»
7. «Hoy toca recoger lo que tiró el viento.»

### 1i `faena` · la faena que se acerca (estación de la agenda, sin suceso; peso bajo)
1. «Ya se acerca {faena}. Habrá que estar todos.»
2. «Con {faena} encima, no hay día que llegue.»
3. «Después de {faena} se descansará algo.»
4. «Con {faena} no se puede esperar.»
5. «Pronto, {faena}. Hay que tenerlo todo a punto.»
6. «Cada año {faena} llega antes.»

### 1j `anio_bellota` · `kAcornYear` (P700; del 1 de septiembre al final de la recogida)
El factor del año (`kAcornYear`, en centésimas) decide la variante: `bellota_buena` o `bellota_mala` (§12). Con un año normal la plantilla no sale. El umbral es equilibrio y lo fija Roi. No dicen nada de que la bellota venga en ciclos (un año sí y otro no): la vecería está [SIN VERIFICAR] en la biblia (`zonas.json`, P512).
Marca común: [C] que se guardaba bellota (As Laias, Álvarez González et al. 2020; Crastoeiro, Seabra et al. 2018, p. 370; nota de P512 en `zonas.json`).

Año bueno (`bellota_buena`):
1. «Este año los robles vienen cargados de bellota.»
2. «Mira las ramas: no caben más bellotas.»
3. «Con tanta bellota, el invierno será menos duro.»
4. «Bajo los robles no se va a poder pisar sin aplastar bellota.»
5. «Este año habrá pan de bellota para rato.» [C sobre el texto / DEBATIDO su peso: Estrabón III 3, 7]
6. «Buen año para los cerdos.» [R: los cerdos comen bellota en el robledal; analogía general, sin fuente del Noroeste antiguo]
7. «Habrá que tener cestos para tanta bellota.»

Año malo (`bellota_mala`):
1. «Este año los robles no dan casi nada.»
2. «Poca bellota este año. Mal asunto para el invierno.»
3. «He mirado los robles: apenas hay bellota.»
4. «Sin bellota, el grano tendrá que durar más.» [R: la bellota como complemento del cereal, biblia `economia-dieta-y-calendario.md`]
5. «Este año, pan de bellota para pocos días.» [C sobre el texto / DEBATIDO su peso: Estrabón III 3, 7]
6. «Los cerdos lo van a notar: no hay bellota.» [R, como la 6 del año bueno]
7. «Mal año de bellota.» (*callada*)

### 1k `matanza_corta` · `kHerdRebuild` (75) del castro (P694, P741; 7 días desde la selección o la matanza)
`{especie}`, del valor del suceso. Las casas que pasan hambre matan como siempre: ninguna frase dice «todas las casas».
Marca común: [R] la revisión de otoño como modelo (Columela VI 22, 1; `ganado-rebanos-y-manejo.md`, reproducción); el mes de la matanza, [SIN VERIFICAR] (calendario).
1. «Este otoño se mata poco. Hay que rehacer el rebaño.»
2. «Este año {especie} se quedan para criar.»
3. «Quedan pocas cabezas. Mejor guardarlas y que críen.»
4. «Este invierno habrá menos carne, pero en primavera habrá más crías.»
5. «Si matamos como siempre, nos quedamos sin rebaño.»
6. «Este año hay que dejar vivo todo lo que se pueda.»
7. «Este año, poca matanza.» (*callada*)

### 1l `matanza_larga` · `kHerdSurplus` (76) del castro (P704, P741; 7 días)
Marca común: [R] el rebaño lo limita el forraje del invierno y el excedente se sacrifica en otoño (`ganado-rebanos-y-manejo.md`, modelo de crecimiento).
1. «Hay más cabezas de las que el pasto da en invierno. Habrá que matar más.»
2. «Sobran animales. Este año {especie} van a dar mucha carne.»
3. «Mejor matar ahora que verlos flacos al final del invierno.»
4. «Este invierno habrá carne para rato.»
5. «El rebaño ha crecido mucho. Hay que aligerarlo.»
6. «Este año se mata más que otros años. Hay de sobra.»
7. «Mucha matanza este año.» (*callada*)

### Respuestas del jugador (tema 1)
1. «¿Y la vuestra cómo viene?» → réplica según las reservas de su casa (`FoodSystem`):
   - va bien: «Bien. Este año llegamos.» · «No nos podemos quejar.» · «Va bien, si no se tuerce.»
   - va justa: «Justa. Habrá que mirar cada puñado.» · «Llegaremos, pero apretados.» · «Ni bien ni mal.»
   - no llega a la siega: «No llegamos a la siega.» · «Mal. Ya miramos los cestos con miedo.» · «Antes de la siega nos vamos a ver apurados.»
2. En la siega con lluvia: «Mañana os ayudo a meterla.» Fuera de la siega: «Habrá que darse prisa.»
3. «Ya veremos.» (por defecto)

Con alguien de tu propia casa (Iria, 19-12-2026, Q2-3; `conversacion.md` §12.13): la respuesta 1 pregunta por lo vuestro, no por «la vuestra». La réplica, con las mismas tres condiciones de siempre (son las reservas de la casa de quien habla, que aquí es la tuya); ninguna promete nada.
1. «¿Y nosotros? ¿Llegaremos a la siega?» → réplica:
   - va bien (`comida_va_bien`): «Llegamos, y con algo de sobra.» · «Si no se tuerce, sí.» · «No nos podemos quejar.»
   - va justa (`comida_va_justa`): «Llegaremos, pero apretados.» · «Por poco.» · «Justos. Habrá que mirar cada puñado.»
   - no llega (`comida_no_llega`): «Me temo que no.» · «No. Antes de la siega nos vamos a ver apurados.» · «No llegamos. Ya miro los cestos con miedo.»
- «La siega» es la próxima (`fecha_cosecha_invierno`, la misma S del semáforo de §13.1): vale en cualquier mes, también recién segado.

---

## 2. Hambre o un enfermo (tema 2)

### 2a `fiebre` · `kCatarro` con fiebre
1. «{persona} no para de toser. Esta noche le ardía el cuerpo.»
2. «{persona} tiene fiebre. Está en un rincón, tapad{o|a} hasta arriba.»
3. «A {persona} le arde la frente desde ayer.»
4. «{persona} tose y tiembla, y eso que está junto al fuego.»
5. «Anoche {persona} no dejó dormir a nadie con la tos.»
6. «{persona} está con fiebre y no {lo|la} dejan levantarse.»
7. «{persona}, con fiebre.» (*callada*)

Sin detalle de quien lo vio (Iria, 19-12-2026, Q2-12): para que la velada de oídas tenga más de dos textos de 2a (§15.1).
8. «{persona} ha caído con fiebre.»
9. «{persona} está mal: tos y fiebre.»

### 2b `en_cama` · `kChestIllness` o alguien en cama
1. «{persona} tiene el mal del pecho. Le cuesta respirar.» (*solo `kChestIllness`*)
2. «{persona} no se levanta. Van {dias}.»
3. «A {persona} le silba el pecho al respirar. No me gusta nada.» (*solo `kChestIllness`*)
4. «{persona} sigue en cama. Tiene la cara del color de la ceniza.»
5. «En {casa} alguien se queda siempre con {persona}. No mejora.» (*solo si la agenda pone a alguien a cuidar*)
6. «{persona} está muy mal. Los suyos no se separan de {el|ella}.»
7. «{persona} tiene el mal del pecho. Que no {lo|la} coja el frío.» (*solo `kChestIllness`*)
- Sin `kChestIllness` quedan 4 (2, 4, 5, 6): con el catarro en cama solo, la plantilla no llega a 6. Lo dejo así a propósito: el núcleo no distingue más (ver §11, punto 7).

### 2c `hambre_casa_otra` · `kFoodShortage` de otra casa (habla alguien de fuera de ella)
1. «En {casa} ya casi no les queda grano. Comen una vez al día.» (*la segunda frase solo si allí se saltan comidas, `ate_pct`*)
2. «{los_de} andan escasos. Ya se les nota en la cara.»
3. «A {los_de} no les llega hasta la siega. Lo dicen ellos mismos.» (*si: `casa_no_llega`*; Iria, QA 4 de la comida: la casa del hecho, con la cuenta del núcleo)
4. «He visto a {los_de} rascando el fondo de los cestos.»
5. «{los_de} ya tiran de la bellota todo el día.» (*solo si esa casa tiene bellota*) [C sobre el texto / DEBATIDO su peso: Estrabón III 3, 7, pan de bellota dos tercios del año; la arqueobotánica la da como complemento constante, biblia `economia-dieta-y-calendario.md`]
6. «En {casa} ya no les queda ni manteca.» [C sobre el texto: Estrabón III 3, 7, manteca en lugar de aceite]
7. «A {los_de} se les acaba lo que tenían guardado.»
8. «Lo peor es antes de la siega, y {los_de} ya están sin nada.» (*solo en primavera*) [R: hambre estacional antes de la siega, biblia `economia-dieta-y-calendario.md` §4]

### 2d `hambre_casa_propia` · `kFoodShortage` de la casa de quien habla
1. «En casa ya casi no nos queda grano.»
2. «No llegamos a la siega. Lo veo en los cestos.»
3. «Comemos una vez al día, y aun así no llega.» (*solo si se saltan comidas*)
4. «Los pequeños piden y no hay qué darles.» (*solo si hay menores en la casa*)
5. «Ya estamos tirando de la bellota.» (*solo con bellota*) [C/DEBATIDO, como 2c-5]
6. «Hemos tenido que echar mano de lo que guardábamos para sembrar.» (*solo tras `kSeedEaten`*)
7. «No sé cómo vamos a llegar al verano.»
8. «Este año no nos llega.»
9. «Hay días que no sé qué poner en la olla.»
10. «Cada puñado que sacamos lo miramos dos veces.»

### 2e `hambre_persona` · hambre de días (`NeedsSystem`, P473)
1. «{persona} lleva {dias} comiendo casi nada.»
2. «{persona} está en los huesos.»
3. «{persona} apenas se tiene en pie de hambre.»
4. «A {persona} se le va la fuerza de no comer.»
5. «{persona} apenas ha comido en {dias}.»
6. «Hay que hacer algo por {persona}. Así no aguanta.»

### 2f `agotamiento` · `kExhaustion`
1. «{persona} no puede más. Se ha quedado dormid{o|a} con la comida en la mano.»
2. «A {persona} le tiemblan las piernas de tanto trabajo.»
3. «{persona} no para en todo el día. Un día se va a caer.»
4. «{persona} está rendid{o|a}. Necesita un día sin cargar nada.»
5. «Mira la cara que trae {persona}. Está agotad{o|a}.»
6. «{persona} ya no da más de sí.»

### 2g `herido` · 57 en fase herida de alguien del castro que no es tu persona (M2b, P1158; Iria, 19-12-2026)
Vale mientras está en cama y los 3 días siguientes (P1158), así que ninguna frase dice que siga en cama ni que ya esté bien. Sin la herida, sangre, quién la hizo ni dónde fue: «lo de {persona}» lo dice todo (la noche ya contó la partida o la pelea). Ninguna dice que vaya a curarse ni que vaya a morir. [R: cuidar al herido en casa con los medios de la época, biblia `salud-medicina-y-curacion.md` §5.2]
1. «Lo de {persona} ha sido un buen susto.»
2. «En {casa} andan preocupados por {persona}.» (*ajena: quien habla no es de su casa*)
3. «Habría que pasar a ver a {persona}.» (*ajena: quien habla no es de su casa*)
4. «A ver si {persona} se recupera del todo.»
5. «{persona} es fuerte, pero lo ha pasado mal.»
6. «Por lo de {persona}, en {casa} tienen un brazo menos estos días.» (*ajena: quien habla no es de su casa*)
7. «{persona} no se queja, pero se le nota.»
8. «En casa estamos pendientes de {persona}.» (*quien habla es de la casa*)
9. «Con lo de {persona}, en casa vamos cortos de brazos.» (*quien habla es de la casa*)
10. «{pariente} se alegrará si vas a ver{lo|la}.» (*herido_pariente*: `{persona}` es pariente de tu persona; `{pariente}`, su parentesco con ella: «Tu primo…»; se suma a las demás)
- Quedan 7 si quien habla es de otra casa (1–7) y 6 si es de la del herido (1, 4, 5, 7, 8, 9). `herido_pariente` es condición nueva (§12); `ajena` y `de_la_casa` ya existen.
- Para Roi: que 2g no salga si la herida es mortal (`mortal()`), como 10d: «lo ha pasado mal» o «a ver si se recupera» no casan con alguien que va a morir, y su muerte ya va por 3c.

### Respuestas del jugador (tema 2)
1. Enfermo o agotado: «Iré a ver{lo|la}.» Hambre de una casa: «Pasaré por su casa.»
2. Solo con hambre. Si tu persona encabeza su casa: «Veré qué podemos hacer.» (P1145, Roi, 19-12-2026: antes «Algo podemos dar», que prometía grano que el núcleo no mueve). Si no: «Lo hablaré en casa.» (mismo efecto que en §5.2: **sabes** y la noticia va a tu casa).
3. Por defecto. Enfermo: «Que se cuide.» Hambre: «Que haya suerte.» (no «que se cuide», que no pega con una casa sin grano).

Cuando quien habla **no es de la casa del hecho** (P971, Iria 19-12-2026). El compromiso de la 1 es con la casa del hecho (la persona enferma o la casa con hambre), no con quien habla.
1. Enfermo o agotado: «Mañana iré a ver{lo|la}.» Hambre de una casa: «Mañana pasaré por su casa.»
2. Solo con hambre (efecto el de siempre: **sabes** y la noticia va a tu casa; nada se promete):
   - si quien habla es la cabeza de tu casa: «¿Y nosotros qué podemos hacer?» (sin réplica);
   - si tu persona encabeza su casa: «Veré qué podemos hacer.»;
   - si no: «Habrá que decirlo en casa.»
3. Por defecto: igual que arriba («Que se cuide.» / «Que haya suerte.»).
- **«Algo podemos dar» ya no se usa** (P1145, Roi, 19-12-2026): prometía grano que el núcleo no mueve. Con `tu_casa_encabezas` es «Veré qué podemos hacer.» en los dos casos, sea o no de la casa del hecho quien habla, hasta que haya reparto entre casas. El texto lo escribe `tools/charla_desde_frases.py` (`R("algo_podemos_dar", …)`), no lo lee de aquí: cambiarlo allí y regenerar (Antía).

---

## 3. Una unión, un nacimiento o una muerte (tema 3)

### 3a `nacimiento` · `kBirth` (la madre vive)
1. «Hoy ha parido {madre}. {criatura}, y los dos bien.» (*contada más tarde: «Ayer parió {madre}. {criatura}, y los dos bien.»*)
2. «En {casa} hay una boca más: {madre} ha tenido {criatura}.»
3. «¿Te has enterado? {madre} ha tenido {criatura}.» (*si: primera_vez*)
4. «{madre} ya ha dado a luz. Ahora descansa.»
5. «Ya ha nacido la criatura de {madre}: {criatura}.»
6. «{madre} ha tenido {criatura}. Habrá que llevarles algo.» [R: el regalo a la casa del recién nacido, analogía general; sin fuente del Noroeste]
7. «En casa de {madre} ya se oye llorar a {criatura}.»
- «los dos bien» (1) solo si la criatura vive a la mañana siguiente.

### 3b `union` · `kUnion` con la `kMove` que la sigue
1. «{persona} se va con {los_de}. Ya está hablado entre las dos casas.» [R: la unión acordada entre casas, biblia `sociedad-y-demografia.md` y 0012]
2. «{persona} y {pareja} ya viven juntos, en {casa}.»
3. «{persona} se ha ido a vivir a {casa}, con {pareja}.»
4. «Ya es cosa hecha: {persona} y {pareja}.»
5. «{persona} ha dejado la casa de los suyos. Ahora vive con {pareja}.»
6. «{persona} y {pareja} se han juntado. Que les vaya bien.»
7. «{persona} se va a vivir con {fuera}. Allí tendrá su casa.» (*solo si la unión es con otro castro, `kNeighbourMarriage`*)
- Las dos personas son siempre adultas (la edad mínima de unión es 18; regla de contenido). Nada del cortejo: el núcleo no lo tiene (§5.3).
- **Coletilla `con_dote`** (suceso 74 de la unión, P693; se añade detrás de la frase, una al azar). [R: el ganado como dote, Parcero 1995: 133, en `cooperacion-y-conflicto.md` §6; el hijo lleva su parte al unirse, `residencia-y-herencia.md` §4.5 y §4.6, analogía de la Galicia moderna]
  - «{Él|Ella} se lleva {ganado_dote} de los suyos.» (concuerda con quien se muda, el sujeto del 74)
  - «Y no va con las manos vacías: lleva {ganado_dote}.»
  - «Los suyos le dan {ganado_dote} al irse.»
  - «Viene de {fuera} y trae {ganado_dote}.» (*solo si llega de otro castro, 74 `kIn`*)

### 3c `muerte` · `kDeath` de alguien de 14 años o más
1. «Se nos ha ido {persona}. Su {pariente_suyo} no ha dicho palabra en todo el día.» (*solo si tiene ese pariente vivo en el castro*)
2. «Hoy ha muerto {persona}.» (*contada más tarde: «Ayer murió {persona}.»*)
3. «Ya no está {persona}. En {casa} nadie habla.»
4. «{persona} ha muerto. Todavía no me lo creo.»
5. «Han perdido a {persona} en {casa}. Hay que estar con ellos.»
6. «Ha muerto {persona}. {casa} está de luto.»
7. «{persona} ha muerto. Ya era muy mayor.» (*solo con 60 años o más*)
8. «Hoy ha muerto {persona}. Era de los nuestros.» (*contada más tarde: «Ayer murió {persona}. Era de los nuestros.»*)

### 3d `muerte_criatura` · `kDeath` de un menor de 14
Sobrias, sin causa ni detalle (contenido: hecho demográfico, con respeto).
1. «{madre} ha perdido a su criatura.»
2. «La criatura de {casa} no ha salido adelante.» (*solo menores de un año*)
3. «{persona}, {el|la} pequeñ{o|a} de {madre}, ha muerto.»
4. «En {casa} están rotos. Han perdido a {persona}.»
5. «Ha muerto {persona}. Tan pequeñ{o|a}.»
6. «{madre} no habla con nadie. Ha perdido a {persona}.»
7. «Ha muerto {persona}. En {casa} no hay consuelo.»

### Respuestas del jugador (tema 3)
1. Nacimiento: «Que crezca fuerte.» Unión: «Que les vaya bien.» (y si hablas con uno de los dos: «Que os vaya bien juntos.») Muerte: «Lo siento mucho.»
2. «Iré a verlos.»
3. Por defecto. Unión: «¿Y dónde vivirán?» Muerte: «¿Qué ha pasado?» Nacimiento (§5.3 no lo trae): «¿Y {madre}, cómo está?» → réplica «Cansada, pero bien.» · «Bien. Ya le ha dado el pecho.» · «Bien, gracias a la que la ayudó.»
- Réplicas a «¿Qué ha pasado?» por `death_cause`:
  - fondo, 55 años o más: «Era mayor. Se le acabó la vida.» · «Se fue apagando poco a poco.» · «Ya no tenía fuerzas.»
  - fondo, menos de 55: «No se sabe. Le dio un mal y no salió de él.» · «Enfermó y en pocos días se fue.» · «Nadie lo esperaba.»
  - parto: «Murió al parir. La criatura vive.» · «Murió al parir, y la criatura con ella.» (según viva o no)
  - hambre: «El hambre. No había con qué.» · «No aguantó el hambre.»
  - mal de pecho: «El mal del pecho se {lo|la} llevó.» · «El pecho. No pudo con él.»
  - violencia (reservada, 0063): «Una herida que no se cerró.» · «La herida se puso mala.» (guía §3.6)
  - criatura: el texto de `causas_muerte.json` (ADR 0030), sin añadir nada.

Cuando quien habla **no es de la casa del hecho** (P971, Iria 19-12-2026; compromiso de la 2 con la casa del hecho):
1. Nacimiento: «Que crezca fuerte.» Unión: «Que les vaya bien.» Muerte: «Lo siento por los suyos.»
2. «Mañana iré a verlos.»
3. Por defecto: las de arriba (ya van en tercera persona).
- Cuando quien habla **sí** es de la casa del hecho, la 2 de arriba («Iré a verlos») habla de ellos delante de uno de ellos: debe ser «Mañana iré a veros.» (Iria; el compromiso, como ahora). @Antía.

---

## 4. La obra de la cabaña (tema 4)

Marca de todo el tema: [R] la cabaña de postes, paredes de varas con barro y cubierta vegetal (biblia `arquitectura-y-yacimientos.md`: postes y entramado con barro [C]; manteado de barro [C], De la Peña Santos 1992: 379; cubierta cónica vegetal [R, la más aceptada]).

### 4a `obra_tarea_hecha` · `kWorkTaskDone`
1. «Ya hemos terminado {parte}. Si el tiempo deja, en unos días ponemos {falta}.» (*solo si quien habla es de la casa*)
2. «Hemos acabado {parte}. Ahora vamos con {falta}.» (*solo si quien habla es de la casa*)
3. «Acabamos {parte}. Va saliendo.» (*solo si quien habla es de la casa*)
4. «Eso de {parte} ya está. Lo siguiente, {falta}.»
5. «Hoy hemos dejado listo lo de {parte}.» (*solo si quien habla es de la casa; contada más tarde: «Ayer dejamos listo lo de {parte}.»*)
6. «Poco a poco. Ya tenemos {parte}; ahora vamos con {falta}.» (*solo si quien habla es de la casa*)

Dicho por quien echó una mano en la obra de otra casa (Iria, 18-12-2026, P957; `conversacion.md` §12.10). Quien habla no es de la casa: nada de «hemos»; si lo cuenta un día después, el texto cambia «Hoy» por «Ayer» o «El otro día».
7. «He estado echando una mano a {los_de}: ya tienen {parte}.» (*solo si quien habla no es de la casa y echó una mano ese día en esa obra*)
8. «{los_de} ya tienen {parte}. Ahora van con {falta}.» (*solo si quien habla no es de la casa y echó una mano ese día en esa obra*)
9. «La obra de {los_de} va saliendo. Hoy se acabó con {parte}.» (*solo si quien habla no es de la casa y echó una mano ese día en esa obra*)

De otra casa, contado por quien no es de ella y no echó una mano (Iria, 18-12-2026, tablón; `conversacion.md` §12.11; marca «ajena»). Las 1, 2, 3, 5 y 6 hablan en primera persona y solo las dice alguien de la casa; la 4 vale para todos. `{los_de}` en vez de «los de {casa}», que daría «los de la casa de…».
10. «{los_de} ya han terminado {parte}.» (*ajena: solo si quien habla no es de la casa de la obra*)
11. «En {casa} han acabado {parte}; ahora van con {falta}.» (*ajena: solo si quien habla no es de la casa de la obra*)
12. «Dicen que {los_de} ya tienen {parte}.» (*ajena, de oídas: solo si quien habla no es de la casa de la obra y lo sabe de oídas*)

### 4b `obra_dano` · `kWorkDamage` (temporal)
1. «Con el temporal se nos ha ido {cuanto_techo}. Nos llueve dentro.» (*solo si quien habla es de la casa*)
2. «El viento nos ha arrancado {cuanto_techo}.» (*solo si quien habla es de la casa*)
3. «Dormimos mojados desde que el temporal se llevó {cuanto_techo}.» (*solo si quien habla es de la casa*)
4. «Hay que volver a atar la cubierta. El viento se ha llevado {cuanto_techo}.»
5. «Tanto trabajo, y una noche de viento se lo lleva.»
6. «Habrá que ir a por {material} otra vez para la cubierta.»

De otra casa (Iria, 18-12-2026, §12.11; marca «ajena», como 4a.10–12): las 1–3 hablan en primera persona y solo las dice alguien de la casa.
7. «Con el temporal, {los_de} se han quedado sin {cuanto_techo}.» (*ajena: solo si quien habla no es de la casa de la obra*)
8. «A {los_de} les llueve dentro. El viento les ha arrancado {cuanto_techo}.» (*ajena: solo si quien habla no es de la casa de la obra*)
9. «Dicen que el temporal ha dejado a {los_de} sin {cuanto_techo}.» (*ajena, de oídas: solo si quien habla no es de la casa de la obra y lo sabe de oídas*)

### 4c `obra_gotea` · `kWorkCondition` 1
1. «La cubierta gotea. Por las noches ponemos un cuenco debajo.» (*solo si quien habla es de la casa*)
2. «Nos cae agua donde dormimos.» (*solo si quien habla es de la casa*)
3. «Por un lado de la cubierta entra el agua.»
4. «Hay que arreglar la cubierta antes de que vaya a más.»
5. «Gotea. Poco, pero gotea.»
6. «Con cada lluvia gotea un poco más.»

De otra casa (Iria, 18-12-2026, §12.11; marca «ajena»): las 1 y 2 solo las dice alguien de la casa.
7. «A {los_de} les gotea la cubierta.» (*ajena: solo si quien habla no es de la casa de la obra*)
8. «En {casa} les cae agua donde duermen.» (*ajena: solo si quien habla no es de la casa de la obra*)
9. «Dicen que a {los_de} les entra el agua por la cubierta.» (*ajena, de oídas: solo si quien habla no es de la casa de la obra y lo sabe de oídas*)

### 4d `obra_sin_techo` · `kWorkCondition` 2
1. «Nos hemos quedado sin techo.» (*solo si quien habla es de la casa*)
2. «Sin cubierta no se puede vivir ahí. Hay que hacerla de nuevo.»
3. «Lo que queda es el armazón y poco más.»
4. «Dormimos donde podemos hasta tener cubierta otra vez.» (*solo si quien habla es de la casa*)
5. «La casa está abierta por arriba. Con el frío que viene…» (*solo en otoño*)
6. «Hay que juntar {material} para la cubierta, y deprisa.»
7. «Ahora toca empezar otra vez por arriba.»

De otra casa (Iria, 19-12-2026, P971 y P973; marca «ajena», como 4b–4c): la velada ya cuenta 4d–4f de otras casas, y la 1 y la 4 hablaban en primera persona sin marca.
8. «{los_de} se han quedado sin techo.» (*ajena: solo si quien habla no es de la casa de la obra*)
9. «A {los_de} no les queda cubierta. Duermen donde pueden.» (*ajena: solo si quien habla no es de la casa de la obra*)
10. «Dicen que {los_de} tienen la casa abierta por arriba.» (*ajena, de oídas: solo si quien habla no es de la casa de la obra y lo sabe de oídas*)

### 4e `obra_postes` · `kWorkCondition` 3 (postes torcidos; §5.4 no lo cita, pero el núcleo lo registra)
1. «Los postes se han torcido. La casa se nos viene abajo.» (*solo si quien habla es de la casa*)
2. «Un poste se ha movido; todo el armazón cruje.»
3. «Hay que cambiar los postes antes de que ceda todo.»
4. «La casa está ladeada. No me fío de dormir dentro.» (*solo si quien habla es de la casa*)
5. «Los postes se han podrido por abajo.» [R: la madera hincada en tierra se pudre por la base]
6. «O cambiamos los postes o nos quedamos sin casa.» (*solo si quien habla es de la casa*)

De otra casa (Iria, 19-12-2026; marca «ajena»): la 1, la 4 y la 6 solo las dice alguien de la casa.
7. «A {los_de} se les han torcido los postes.» (*ajena: solo si quien habla no es de la casa de la obra*)
8. «La casa de {los_de} está ladeada. Yo no dormiría dentro.» (*ajena: solo si quien habla no es de la casa de la obra*)
9. «{los_de} tienen que cambiar los postes, o se quedan sin casa.» (*ajena: solo si quien habla no es de la casa de la obra*)
10. «Dicen que a {los_de} se les viene la casa abajo.» (*ajena, de oídas: solo si quien habla no es de la casa de la obra y lo sabe de oídas*)

### 4f `casa_bajo_techo` · `kHousing` 4 o 5
1. «Ya dormimos en la casa nueva.» (*solo si quien habla es de la casa*)
2. «Por fin bajo nuestro techo.» (*solo si quien habla es de la casa*)
3. «Esta noche, por primera vez, en casa propia.» (*solo si quien habla es de la casa*)
4. «Aún hay que hacer {falta}, pero ya se duerme dentro.» (*solo `kHousing` 4*)
5. «La casa ya está acabada del todo.» (*solo `kHousing` 5*)
6. «Se duerme de otra manera bajo techo propio.»
7. «Ya tenemos casa.» (*solo si quien habla es de la casa*)
8. «Ahora sí: casa propia.» (*solo si quien habla es de la casa*)
- La 4 y la 5 (Iria, 19-12-2026) dejan la primera persona («dormimos», «ven a verla»): ya llevan la condición de `kHousing` y no cabe otra.

De otra casa (Iria, 19-12-2026; marca «ajena»).
9. «{los_de} ya duermen en su casa nueva.» (*ajena: solo si quien habla no es de la casa de la obra*)
10. «{los_de} ya tienen casa.» (*ajena: solo si quien habla no es de la casa de la obra*)
11. «En {casa} ya duermen bajo techo propio.» (*ajena: solo si quien habla no es de la casa de la obra*)
12. «Dicen que {los_de} ya duermen en su casa.» (*ajena, de oídas: solo si quien habla no es de la casa de la obra y lo sabe de oídas*)

### 4g `obra_falta_material` · el montón (P511)
1. «No hay {material}. Alguien tendrá que ir a {lugar}.»
2. «No tenemos {material}. Así no se puede seguir.» (*solo si quien habla es de la casa*)
3. «Sin {material} la obra está parada.»
4. «Mañana hay que traer {material} de {lugar}, o no avanzamos.» (*solo si quien habla es de la casa*)
5. «El montón de {material} se ha quedado en nada.»
6. «Quien vaya a {lugar}, que traiga {material}.»

Dicho por quien estuvo allí (Iria, 18-12-2026, P957). `{material}` va siempre tras «no había», que no concuerda en número.
7. «Fui a echar una mano a {los_de}, pero no se pudo hacer nada: no había {material}.» (*solo si quien habla no es de la casa y echó una mano ese día en esa obra*)
8. «Hoy en la obra de {los_de} no había {material}. Así no avanzan.» (*solo si quien habla no es de la casa y echó una mano ese día en esa obra*)

De otra casa, sin haber echado una mano (Iria, 18-12-2026, §12.11; marca «ajena»): las 2 y 4 solo las dice alguien de la casa. `{material}` va tras «sin» o «no hay», que no concuerdan en número (con «falta» o «se ha acabado», «varas» no concuerda).
9. «{los_de} se han quedado sin {material}, y la obra no avanza.» (*ajena: solo si quien habla no es de la casa de la obra*)

### Respuestas del jugador (tema 4)
1. «Mañana os echo una mano.»
2. «¿Cuánto os falta?» → réplica según la obra: casi acabada: «Poco: {falta}.» · «Lo último.» · a medias: «A medias.» · «Estamos con {falta}, y aún hay más.» · recién empezada: «Casi todo. Acabamos de empezar.» · «Mucho todavía.»
3. Por defecto. Si la obra avanza (4a, 4f): «Bien va.» Si es un daño o falta algo (4b–4e, 4g): «Mala suerte.»

Cuando quien habla **no es de la casa de la obra** (P971, Iria 19-12-2026; la velada siempre, y de día la «ajena» y lo que cuenta un tercero). El compromiso de la 1 es una franja en esa obra.
1. «Mañana iré a echarles una mano.»
2. «¿Cuánto les falta?» → réplica (`obra_*`, como arriba): casi acabada: «Poco: {falta}.» · «Lo último.» · a medias: «A medias.» · «Están con {falta}, y aún hay más.» · recién empezada: «Casi todo. Acaban de empezar.» · «Mucho todavía.»
3. Por defecto. Avanza: «Bien les va.» Daño o falta algo: «Mala suerte.»

Lo de **tu propia casa**, contado en la velada por quien estuvo (P973, Iria 19-12-2026). Sin compromiso (P951): ninguna dice «iré».
1. «A ver si mañana puedo ir yo.» (no «Mañana voy yo también»: sonaría a promesa y la agenda decide; es lo que Q2-2 critica)
2. «¿Cuánto nos falta?» → réplica: las de arriba («Poco: {falta}.», «Casi todo. Acabamos de empezar.»…), que ya hablan como casa.
3. Por defecto. Avanza: «Bien va.» Daño o falta algo: «Mala suerte.»

---

## 5. Lo que viene cuando se juntan las casas (tema 5)

`{razon}` es una razón de `asamblea.json` de quien habla. **Ojo:** las dos razones de confianza en quien propone («Me fío de tu juicio», «No sé si fiarme de ti») van dirigidas a quien propone: solo valen aquí si la propuesta es de tu persona; si no, se elige otra razón o la frase sin `{razon}`.

### 5a `postura_si`
1. «Cuando se junten las casas, nosotros diremos que sí a {propuesta}. {razon}»
2. «Lo de {propuesta} me parece bien. {razon}»
3. «En casa lo tenemos claro: a {propuesta}, que sí.»
4. «A nosotros {propuesta} nos viene bien. {razon}»
5. «Cuando se junten las casas, ya sabes lo que diremos: que sí.»
6. «Que nadie lo dude: {propuesta} es lo que hace falta.» (*audaz*)
7. «Creo que diremos que sí a {propuesta}. Aún lo hablaremos en casa.» (*tímida*)

### 5b `postura_no`
1. «Cuando se junten las casas, nosotros diremos que no a {propuesta}. {razon}»
2. «Lo de {propuesta}, no. {razon}»
3. «A nosotros {propuesta} no nos conviene. {razon}»
4. «En casa nadie quiere {propuesta}.»
5. «Diremos que no a {propuesta}, y bien alto.» (*audaz*)
6. «No sé… a nosotros {propuesta} no nos acaba de gustar.» (*tímida*)
7. «¿{propuesta}? Nosotros, no. {razon}»

### 5c `postura_indecisa`
1. «¿Tú qué piensas de {propuesta}? Nosotros aún no lo tenemos claro.»
2. «Con {propuesta} no sabemos qué decir.»
3. «En casa unos dicen que sí y otros que no a {propuesta}.»
4. «Lo de {propuesta} tiene su parte buena y su parte mala.»
5. «Todavía no sabemos qué diremos de {propuesta}. Hay que pensarlo.»
6. «Lo de {propuesta}… ya veremos cuando se junten las casas.»

### Respuestas del jugador (tema 5)
1. «Yo también lo veo así.»
2. «Yo lo veo de otra manera.»
3. «Ya veremos.» (por defecto)
- Con la casa indecisa (5c), la 1 y la 2 no tienen sentido tal cual: «Yo diría que sí.» · «Yo diría que no.» (el efecto, el de §5.5).

---

## 6. Lo que vio alguien en un encargo (tema 6)

### 6a `encargo_visto` · `kErrandBack` con línea vista (`{visto}`)
1. «Mira lo que vi: {visto}» (*si: primera_vez*)
2. «Te cuento lo que he visto hoy. {visto}» (*si: primera_vez; contada más tarde: «Ayer vi algo que te tengo que contar. {visto}»*)
3. «{visto} Lo vi con mis propios ojos.»
4. «{visto} Por si te sirve.»
5. «Antes de que se me olvide: {visto}» (*si: primera_vez*)
6. «Vengo de {lugar}. {visto}»
7. «{visto}» (*callada*)
8. «No te lo vas a creer. {visto}» (*si: primera_vez*; *habladora*)
- Las frases de muestra de §5.6 (el jabalí del regato, el vado río abajo) no son marcos sino **líneas vistas**: si se quieren, van a `zonas.json` como líneas de su sitio (ver §11, punto 5).

### 6b `zona_resiente` · `kZoneChanged` (P515)
Generales (valen para cualquier zona):
1. «{lugar} ya no da como antes. Cada vez hay que ir más lejos.»
2. «A {lugar} vamos demasiado. Se nota.»
3. «{lugar} habría que dejarlo descansar un tiempo.»
4. «En {lugar} ya no se encuentra lo de antes.»
5. «{lugar} está cansado de tanto ir.»
6. «Lo de {lugar} se acaba si seguimos así.»
Según el tipo de zona (se suman a las generales):
- leña: «En {lugar} ya no queda leña buena a mano.»
- pasto: «{lugar} está muy pisado. El ganado no encuentra qué comer.»
- caza: «En {lugar} ya no se ve caza. La hemos espantado.»
- pesca: «En {lugar} se pesca menos que antes.»
- recolección: «En {lugar} ya está todo cogido.»
- piedra y barro: «En {lugar} cada vez cuesta más sacar barro bueno.»

### Respuestas del jugador (tema 6)
1. «¿Dónde exactamente?» → réplica: «En {lugar}. Te puedo llevar.» · «En {lugar}, no tiene pérdida.» · «En {lugar}, por la parte de abajo.»
2. «Hay que decírselo a los mayores.»
3. «Bien visto.» (por defecto). En 6b: «Habrá que mirarlo.»

---

## 7. Una queja o un agravio (tema 7)

### Entre casas

#### 7a `turnos_zona` · turnos de las zonas comunes (P478)
1. «A por leña siempre vamos los mismos. {los_de} no han ido ni una vez.» (*solo leña; con otra zona, 7a-2 a 7a-6*)
2. «{los_de} se quedan en casa mientras los demás vamos {a_zona}.»
3. «¿Has visto a alguien de {los_de} ir {a_zona} esta estación? Yo tampoco.»
4. «Nosotros no paramos de ir {a_zona}. {los_de}, casi nunca.»
5. «Ir {a_zona} es cosa de todos, pero unos van y otros no.»
6. «Esto con {los_de} no puede seguir así.» (*audaz*)
7. «No quiero hablar mal de nadie, pero {los_de} casi no van {a_zona}.» (*tímida*)

Sin `{a_zona}` (Iria, 19-12-2026, P1157): la queja es de los días que puso cada casa esa estación, no de una zona. Son las únicas que salen cuando la casa ofendida no dio turnos en ninguna zona común; 7a-2 a 7a-7 necesitan `{a_zona}` (→ Antía: filtrarlas por el hueco o con una condición). Quien habla es de la casa ofendida.
8. «Esta estación hemos puesto nosotros más días que nadie. {los_de}, pocos.»
9. «Unos ponemos los días y otros no. {los_de}, casi ninguno.»
10. «Para lo de todos, {los_de} siempre tienen algo mejor que hacer.»

#### 7b `no_comida` · un «no» al pedir comida, o una casa con sobra que no ayudó
1. «Les pedimos un poco de grano a {los_de} y nos dijeron que no. Con lo que tienen.» (*solo tras un «no»*)
2. «{los_de} tienen los cestos llenos y no sueltan nada.»
3. «Pasamos hambre al lado de {los_de}, y ellos como si nada.»
4. «Cuando les vaya mal a {los_de}, ya se acordarán.»
5. «Fuimos a {casa} con las manos vacías y volvimos igual.» (*solo tras un «no»*)
6. «Nadie en {casa} se acordó de nosotros cuando no teníamos nada.»
7. «{los_de} no nos dieron nada.» (*callada*)
8. «{los_de} sabían cómo estábamos y no movieron un dedo.»

#### 7c `no_ayuda` · `kHelpAsked` con «no»
1. «Le pedí a {persona} que me echara una mano y me dijo que no.»
2. «{persona} no quiso ayudarnos. Tenía cosas mejores que hacer, dice.»
3. «Para pedir, {persona} es {el|la} primer{o|a}; para ayudar, nunca está.»
4. «Ya me acordaré de {persona} cuando me pida algo.»
5. «Le pedimos ayuda a {persona} y pasó de largo.»
6. «Con {persona} no se puede contar.»

#### 7d `poco_fiesta` · `kFeast` por debajo de su parte
1. «En {fiesta}, {los_de} trajeron menos que nadie.»
2. «{los_de} comieron en {fiesta} como todos, pero trajeron poco.»
3. «Para {fiesta}, {los_de} se quedaron cortos. Y no les falta.» (*solo si esa casa no tiene escasez*)
4. «Todos pusimos lo nuestro en {fiesta}. {los_de}, casi nada.»
5. «Que {los_de} den tan poco en {fiesta} dice mucho de ellos.»
6. «Se notó lo que trajeron {los_de} a {fiesta}: poco.»
7. «Si todos dieran como {los_de}, no habría habido {fiesta}.»
- [C sobre el texto] Estrabón III 3, 7 habla de banquetes con los parientes; que cada casa ponga su parte es [R] (biblia `cooperacion-y-conflicto.md`, ocasiones de banquete).

#### 7h–7l · «Lo que ha pasado» (67) de los conflictos de dentro (P792–P794; vigencia 14 días)
**Quién habla y qué texto toma** (regla de plantilla, como 2b): sin queja, solo alguien de la casa ofendida, en confianza → textos sin condición y `sin_queja`. Con queja y quien habla vive en la casa ofendida → sin condición y `con_queja`. Con queja y quien habla es pariente que no vive en ella → sin condición y `pariente_ofendida`. Así cada caso tiene 6. `{los_de}` y `{casa}` son la casa señalada, como en 7a–7d. Ninguna frase dice «pleito», «juicio», «multa», «herencia» ni «legítima» (biblia `cooperacion-y-conflicto.md` §9.11).
Marca común: [RECONSTRUCCIÓN] causas y quejas (biblia §5.1, §9.3, §9.11); las lindes y la herencia como motivo de disputa, por César VI 13 (*de hereditate, de finibus*), que habla de la Galia: analogía.

##### 7h `ganado_en_sembrado` · causa ganado en lo ajeno
1. «El ganado de {los_de} se metió en lo sembrado en {sitio}. Lo dejó pisado.»
2. «Quien lleva el ganado tiene que mirar dónde lo mete. {los_de} no miran.»
3. «Lo que pisó el ganado de {los_de} en {sitio} ya no se levanta.»
4. «Ya se lo hemos dicho a {los_de}: su ganado se nos metió en el sembrado.» (*con_queja*)
5. «Hemos ido a {casa} a quejarnos. Lo sembrado en {sitio} es lo que comemos.» (*con_queja*)
6. «Quien llevaba el ganado de {los_de} lo dejó entrar en lo nuestro. Que respondan ellos.» (*con_queja*; *no_a_tu_casa*) [R: responde la casa del pastor, biblia §9.5]
7. «El ganado de {los_de} entró en nuestro sembrado. En casa dicen que lo dejemos estar.» (*sin_queja*)
8. «No vamos a decir nada, por no reñir. Pero lo sembrado en {sitio} lo han dejado mal.» (*sin_queja*)
9. «Que quede entre nosotros: el ganado de {los_de} nos pisó el sembrado.» (*si: primera_vez*; *sin_queja*; *no_a_tu_casa*)
10. «El ganado de {los_de} se metió en el sembrado de {los_de_ofendida}. Con razón se quejan.» (*pariente_ofendida*)
11. «{los_de_ofendida} se han quejado a {los_de}, y hacen bien: les pisaron el sembrado.» (*pariente_ofendida*)
12. «Si fuera mi sembrado, yo también me quejaría.» (*pariente_ofendida*)
13. «{pastor} aún es pequeñ{o|a}. La culpa es de {los_de}, que le dan tanto ganado.» (*pastor_nino*; se suma a las demás, no cuenta para las 6)
- **A la cara (P1153; Iria, 19-12-2026):** con `{los_de}` = «los de tu casa» y `{casa}` = «tu casa» se leen bien todas salvo las marcadas `no_a_tu_casa` en 7h–7l: «que respondan ellos» y «donde ellos dicen» (a la cara sería «vosotros»), y las 9 con secreto («que quede entre nosotros», «no lo vayas contando», «entre tú y yo»), que no se le piden a alguien de la casa de la que se habla. Quedan, a la cara y contando las tres comunes: con queja 5 en 7h y 7i, 6 en 7j–7l; sin queja 5 en las cinco; pariente 6 en todas. P457 pide 6 por plantilla, no por caso: si Roi quiere 6 también a la cara, escribo una más por caso.
- Nada de «vezeira»: es palabra moderna y en el códice va como analogía (biblia §9.11).

##### 7i `lindes` · causa lindes
1. «{los_de} labran más allá de su linde en {sitio}.»
2. «La linde de {sitio} siempre ha estado donde está. {los_de} la quieren mover.»
3. «Por un palmo de tierra en {sitio}, ya hay malas caras con {los_de}.»
4. «Les hemos dicho a {los_de} que la linde de {sitio} no va donde ellos dicen.» (*con_queja*; *no_a_tu_casa*)
5. «Que vengan los mayores y digan dónde va la linde de {sitio}.» (*con_queja*) [R: los mayores como memoria y mediadores, biblia §9.5; sin fuente del Hierro]
6. «Nos hemos quejado a {los_de}: nos comen la tierra de {sitio} poco a poco.» (*con_queja*)
7. «{los_de} se han metido en lo nuestro en {sitio}. En casa dicen que lo dejemos estar.» (*sin_queja*)
8. «No queremos reñir por la linde, pero {los_de} se pasan.» (*sin_queja*)
9. «No lo vayas contando: la linde de {sitio} la han movido {los_de}.» (*si: primera_vez*; *sin_queja*; *no_a_tu_casa*)
10. «{los_de_ofendida} y {los_de} andan mal por la linde de {sitio}.» (*pariente_ofendida*)
11. «{los_de_ofendida} dicen que {los_de} les quitan tierra en {sitio}. Yo los creo.» (*pariente_ofendida*)
12. «Lo de la linde de {sitio} lo sabe todo el castro. {los_de_ofendida} tienen razón.» (*pariente_ofendida*)
- Sin mojones con letras (*termini*, romanos) ni «deslinde» (biblia §9.11).

##### 7j `rina_fiesta` · causa injurias, honra y peleas
`{persona}` es quien ofendió, de la casa señalada. [R: las riñas en los banquetes, Tácito, *Germ.* 22, analogía lejana, biblia §9.10]
1. «En {fiesta}, {persona} dijo cosas que no se dicen.»
2. «Una cosa es beber en {fiesta} y otra faltar a la gente. {persona} faltó.»
3. «Lo que dijo {persona} en {fiesta} no se olvida tan pronto.»
4. «Hemos ido a {casa}: lo que nos dijo {persona} en {fiesta} no se queda así.» (*con_queja*)
5. «{persona} nos ofendió delante de todos. Que {los_de} lo arreglen.» (*con_queja*)
6. «Ya les hemos dicho a {los_de} que lo de {fiesta} no lo dejamos pasar.» (*con_queja*)
7. «Lo que dijo {persona} en {fiesta}… En casa dicen que fue la cerveza y que lo dejemos.» (*sin_queja*) [C sobre el texto: Estrabón III 3, 7, la cerveza (*zythos*) / DEBATIDO su alcance]
8. «No vamos a ir a {casa} por unas palabras. Pero dolieron.» (*sin_queja*)
9. «Entre tú y yo: {persona} se pasó en {fiesta}.» (*si: primera_vez*; *sin_queja*; *no_a_tu_casa*)
10. «En {fiesta}, {persona} les faltó a {los_de_ofendida}. Hacen bien en no dejarlo pasar.» (*pariente_ofendida*)
11. «{los_de_ofendida} están dolidos con {los_de} por lo de {fiesta}.» (*pariente_ofendida*)
12. «En {fiesta} lo oyó medio castro. {los_de_ofendida} tienen razón.» (*pariente_ofendida*)
- El núcleo solo pone hombres de 16 a 45 en esta causa (equilibrio); las frases no dicen que solo ellos se ofendan (biblia §9.11).

##### 7k `herencia_reclamada` · causa herencia
`{muerto}` es el muerto; `{los_de}`, la casa que se quedó su ganado. Tono contenido: hay un muerto reciente. [R: la reclamación de lo que se espera a la muerte, analogía de la Galicia moderna (Fernández Cortizo 2015: 220; Sobrado Correa 2001: 301), biblia §9.11]
1. «El ganado de {muerto} se lo han quedado {los_de}. Todo.»
2. «{muerto} no tenía solo a {los_de}. Había más familia.»
3. «Con el ganado de {muerto} se ha visto quién es quién.»
4. «Hemos ido a {casa}: del ganado de {muerto} también nos toca una parte.» (*con_queja*)
5. «{muerto} era de los nuestros. Algo de lo suyo tiene que venir a esta casa.» (*con_queja*)
6. «Se lo hemos dicho a {los_de}: no es justo quedarse con todo lo de {muerto}.» (*con_queja*)
7. «Del ganado de {muerto} no hemos visto nada. En casa dicen que lo dejemos, que bastante pena hay.» (*sin_queja*)
8. «No es momento de reñir con {los_de}. Pero algo de lo de {muerto} nos tocaba.» (*sin_queja*)
9. «No lo vayas contando: {los_de} se han quedado con todo el ganado de {muerto}.» (*si: primera_vez*; *sin_queja*; *no_a_tu_casa*)
10. «{los_de_ofendida} esperaban algo del ganado de {muerto}, y {los_de} no les han dado nada.» (*pariente_ofendida*)
11. «{los_de_ofendida} tienen razón: {muerto} también era de los suyos.» (*pariente_ofendida*)
12. «Lo del ganado de {muerto} va a traer cola entre {los_de_ofendida} y {los_de}.» (*pariente_ofendida*)

##### 7l `lena_de_mas` · causa leña (no aportar a lo común; en el códice, «trabajo y deudas», biblia §9.11)
1. «{los_de} queman más leña de la que traen.»
2. «En {casa} el fuego no se apaga nunca, y a por leña van otros.»
3. «La leña es de quien la trae. {los_de} se calientan con la de los demás.»
4. «Se lo hemos dicho a {los_de}: si queman tanta leña, que vayan a por ella.» (*con_queja*)
5. «Nosotros vamos al monte y {los_de} se calientan. Ya nos hemos quejado.» (*con_queja*)
6. «Hemos ido a {casa} por lo de la leña. A ver si cambian.» (*con_queja*)
7. «{los_de} gastan mucha leña y traen poca. En casa dicen que por leña no se riñe.» (*sin_queja*)
8. «No lo vamos a decir en voz alta, pero la leña que traemos nosotros la queman {los_de}.» (*sin_queja*)
9. «Entre tú y yo: {los_de} no cargan ni un haz y tienen el mejor fuego.» (*si: primera_vez*; *sin_queja*; *no_a_tu_casa*)
10. «{los_de_ofendida} no paran de ir a por leña, y {los_de} la queman.» (*pariente_ofendida*)
11. «Con razón se quejan {los_de_ofendida}: {los_de} queman lo que traen otros.» (*pariente_ofendida*)
12. «Lo de la leña de {los_de} lo sabe todo el castro. {los_de_ofendida} se han cansado.» (*pariente_ofendida*)

#### Respuestas del jugador (entre casas)
1. «Tienes razón.»
2. «No es para tanto.»
3. «Eso dilo cuando se junten las casas.» (por defecto)

### Contigo

#### 7e `tarea_dejada` · `kSlotNeglected` (P389)
1. «{franja_pasada} te esperamos con {tarea} y no viniste.»
2. «{franja_pasada} faltabas con {tarea}. Lo tuvimos que hacer entre menos.»
3. «¿Dónde estabas {franja_pasada}? Con {tarea} contábamos contigo.»
4. «Si no vas a venir, dilo. {franja_pasada} te estuvimos esperando.»
5. «Nos dejaste solos con {tarea}.»
6. «Que no vuelva a pasar lo de {franja_pasada}.»

#### 7f `compromiso_roto` · compromiso incumplido (§7.3)
1. «Quedamos en que ibas a {compromiso}. No apareciste.»
2. «Dijiste que ibas a {compromiso}. Te esperamos.»
3. «¿No ibas a {compromiso}? Pues no te vimos.»
4. «Contábamos contigo para {compromiso}.»
5. «Si no puedes, se dice. Pero no digas que sí y luego no vengas.»
6. «Diste tu palabra de {compromiso}.»

#### 7g `no_a_peticion` · un «no» tuyo a una petición (no el «no» suave de no contestar)
1. «Te pedí una cosa pequeña y me dijiste que no.»
2. «Cuando tú necesites algo, ya veremos.»
3. «No pensé que me dirías que no.»
4. «Me dijiste que no. Lo tendré en cuenta.»
5. «Para una vez que te pido algo.»
6. «Pensé que podía contar contigo.»

#### Respuestas del jugador (contigo)
1. «Tienes razón. No volverá a pasar.»
2. «Tenía otra cosa.» (por defecto)
3. «No es asunto tuyo.»

---

## 8. Un chisme (tema 8)

Reglas de §5.8 que cumplen todas: `{persona}` tiene 14 años o más; nada de intimidad, embarazos, niños, muertes, enfermedades graves (mal de pecho, hambre de días) ni quién es hijo de quién. Lo incierto va con «dicen» o «por lo visto».

### 8a `chisme_habilidad` · `kSkillLevel` que sube
`{oficio}` = la habilidad en tercera persona: «teje», «hila», «trabaja el barro», «hace cestos», «trabaja la madera», «trabaja el bronce», «cura», «caza», «pesca», «sabe de ganado», «habla delante de todos» (Palabra; sin «bien», que ya dicen los textos: Iria, 20-12-2026).
1. «Dicen que {persona} ya {oficio} mejor que su {pariente_suyo}.» (*solo si ese pariente tiene un nivel menor en la misma habilidad*)
2. «{persona} {oficio} cada vez mejor. Da gusto ver{lo|la}.»
3. «{persona} ya {oficio} como pocos en el castro.»
4. «Quien quiera aprender, que mire cómo {oficio} {persona}.»
5. «{persona} ha aprendido mucho. Ahora {oficio} muy bien.»
6. «Dicen que {persona} tiene buenas manos.» (*no con Palabra*)
7. «A {persona} le sale cada vez mejor. Ya {oficio} como los mayores.»
8. «Mucho ha mejorado {persona}. Ahora {oficio} de otra manera.»

### 8b `chisme_contagio` · `kCatarro` con quien lo pegó (solo catarro)
1. «Dicen que fue {persona} quien les pegó la tos a los de su casa.»
2. «Dicen que la tos de {casa} la trajo {persona}.»
3. «Dicen que {persona} anduvo tosiendo por ahí, y ahora tose más gente.»
4. «{persona} no se quedó en casa con la tos, y mira.»
5. «Dicen que a {otra_persona} se la pegó {persona}.»
6. «Por lo visto, la tos de {otra_persona} viene de {persona}.»
7. «{persona} tose y no se cuida. Así pasa.»
8. «Dicen que {persona} no paraba de toser junto a los demás.»
- `{otra_persona}` también con 14 años o más; si es menor, solo 1–4, 7 y 8.

### 8c `chisme_simiente` · `kSeedEaten`
1. «{los_de} ya se están comiendo la simiente. Ya verás en la siembra.»
2. «Dicen que en {casa} ya echan mano de la simiente.»
3. «{los_de} se comen lo de sembrar. Mal asunto.»
4. «Si {los_de} se comen la simiente, ¿qué van a sembrar?»
5. «En {casa} ya no guardan nada para sembrar, dicen.»
6. «Dicen que {los_de} han abierto el cesto de la simiente.»
- Tono de preocupación, no de burla: es una casa que pasa hambre.

### 8d `chisme_agotamiento` · `kExhaustion` repetido
1. «{persona} trabaja como dos. Un día se nos rompe.»
2. «Dicen que {persona} no descansa ni de noche.»
3. «En {casa} cargan a {persona} con todo, dicen.»
4. «{persona} siempre está agotad{o|a}. Algo no va bien en esa casa.»
5. «{persona} no sabe decir que no a nada.»
6. «Cada vez que veo a {persona}, va más cansad{o|a}.»

### 8e `chisme_no_obra` · `kWorkDeclined`
1. «{los_de} no van a la obra de todos. Dicen: “{motivo}”.»
2. «A la obra de todos, {los_de} no van. Ellos sabrán.»
3. «{los_de} se han quedado fuera de la obra de todos.»
4. «¿Sabías que {los_de} no quieren ir a la obra? Pues así es.»
5. «Mientras los demás trabajamos en la obra, {los_de} a lo suyo.»
6. «Dicen que {los_de} no ven la obra con buenos ojos.»

### 8f `chisme_no_encargo` · `kErrandAnswer` con «no»
1. «Dicen que a {persona} le pidieron ir {a_encargo} y dijo que no.»
2. «{persona} no quiso ir {a_encargo}.»
3. «A {persona} no hay quien {lo|la} saque del castro.»
4. «{persona} dijo que no a ir {a_encargo}. Algo tendría.»
5. «Por lo visto, {persona} no quiere ir {a_encargo}.»
6. «Si le pides a {persona} que vaya {a_encargo}, ya sabes lo que te dirá.»

### 8g `chisme_herencia` · `kHerdInherited` (73) con `kToKin` o `kToCastro`
`{muerto}` es quien murió; `{los_de}` y `{casa}`, la casa que recibe. Nunca la parte de un menor (P747, el núcleo no la anota). **Excepción a §5.8:** hay una muerte, pero ya es pública (3c) y el chisme es del ganado, no de ella; sin una palabra de cómo murió. **Revisión (Iria, 18-12):** la excepción vale, con un plazo de respeto: 8g no sale hasta el 8.º día desde la muerte (los siete primeros días son de la 3c) y su vigencia de 10 días cuenta desde ahí; quien lo cuenta, de otra casa que la del muerto y la que recibe. [R: a quién va el ganado sin heredero de siempre es regla del estudio (P692); el rebaño es de la casa, `residencia-y-herencia.md` §4.6]
1. «Dicen que el ganado de {muerto} ha ido a parar a {los_de}.»
2. «Por lo visto, lo de {muerto} no se queda en su casa: se lo llevan {los_de}.»
3. «Ahora {los_de} tienen más ganado: les ha venido el de {muerto}.»
4. «Quién iba a decir que el ganado de {muerto} acabaría en {casa}.»
5. «A {los_de} les ha venido ganado de donde no lo esperaban.»
6. «Lo de {muerto} ya tiene dueño: {los_de}.»
7. «{los_de} eran los parientes más cercanos que le quedaban a {muerto}. Su ganado es para ellos.» (*herencia_pariente*)
8. «El ganado de {muerto} ha ido a {los_de}, que eran de los que menos tenían.» (*herencia_castro*)

### Respuestas del jugador (tema 8)
1. «¿Quién te lo ha dicho?» → réplica según el grado: lo vio: «Lo vi yo.» · «Estaba allí.» · se dice: «Se dice por ahí.» · «Me lo contaron.»
2. «No me gusta hablar de los demás.»
3. «Algo había oído.» (por defecto)

---

## 9. Una petición pequeña (tema 9)

### 9a `pedir_cuidar` · cuidar de un niño mañana (P505)
1. «¿Te quedas {cuando} con {nino}? Tengo que ir {a_zona}.»
2. «{cuando} no tengo con quién dejar a {nino}. ¿Puedes tú?»
3. «Necesito que alguien mire por {nino} {cuando}. ¿Te quedas?»
4. «Si {cuando} estás por aquí, ¿le echas un ojo a {nino}?»
5. «{cuando} me toca ir {a_zona}. ¿Te puedo dejar a {nino}?»
6. «No sé si podrás… ¿te quedarías con {nino} {cuando}?» (*tímida*)
7. «{cuando} te quedas con {nino}, que yo tengo que salir.» (*audaz*)

### 9b `pedir_obra` · obra de su casa con pocos brazos
1. «{cuando} ponemos {falta}. Nos faltan brazos. ¿Vienes?»
2. «¿Nos echas una mano {cuando} con {falta}? Solos no llegamos.»
3. «Para {falta} hace falta más gente. ¿Puedes venir {cuando}?»
4. «Si {cuando} tienes un rato, ven a la obra. Hay que hacer {falta}.»
5. «{cuando} nos ponemos con {falta}, y somos pocos.»
6. «Con uno más, acabamos antes con {falta}. ¿Te vienes {cuando}?»

### 9c `pedir_carga` · barro o piedra del montón (P511)
1. «Si {cuando} vas a {lugar}, tráeme una carga de {material}, que yo no llego.»
2. «¿Me traes una carga de {material} de {lugar}? Yo no puedo ir.»
3. «Me falta {material} para la obra. Si pasas por {lugar}…»
4. «¿Puedes traer {material} {cuando}? Con una carga me basta.»
5. «Necesito {material}. ¿Te acercas tú {cuando} a {lugar}?»
6. «Una carga de {material}, nada más. ¿Me la traes?»

### 9d `pedir_lena` · un haz de leña (P510, si entra)
1. «Se nos acaba la leña. ¿Puedes traer un haz {cuando}?»
2. «Si vas a {lugar}, tráenos un haz de leña.»
3. «Esta noche no tenemos para el fuego. ¿Nos traes algo de leña?»
4. «¿Me ayudas {cuando} a traer leña de {lugar}?»
5. «Con un haz más pasamos la noche. ¿Te encargas tú?»
6. «Alguien tiene que ir a por leña {cuando}. ¿Vas tú?»

### 9e `pedir_ayuda_ahora` · el motivo «ayuda» que ya existe
1. «Echa una mano con este haz, que pesa más que yo.»
2. «Ayúdame con esto, que no puedo.»
3. «Agarra de ahí, que lo levantamos entre los dos.»
4. «¿Me ayudas a cargar esto?»
5. «Un momento, échame una mano.»
6. «Coge del otro lado, que se me escurre.»
7. «Sujeta esto un momento.»
- La 1 solo si la actividad lleva haz (leña, matorral, cubierta); con piedra o barro, «… con esta carga…».

### Respuestas del jugador (tema 9)
1. «Sí, cuenta conmigo.» → réplica: «Te lo agradezco.» · «Bien. Así da gusto.» · «Ya sabía yo.»
2. «{cuando} no puedo: me toca {tarea}.»
3. «No.» (y, si se prefiere menos seco, «Esta vez no.»)

---

## 10. Sin tema (tema 0)

Solo frases que no afirman nada del mundo que el núcleo no sepa (§11, punto 6). Se suman a las narraciones de P588.
1. «¿Qué, cómo va el día?»
2. «Anoche soñé con el castro viejo. Qué cosas.» [R: «el castro viejo», guía §4.5]
3. «Llevo todo el día con una canción en la cabeza.»
4. «Qué bien se está aquí un rato.»
5. «Dicen que los del otro lado del río hacen las cosas de otra manera.»
6. «Los viejos dicen que antes los inviernos eran más duros.»
7. «A ver si este año viene bueno.»
8. «Me comería ahora mismo un buey entero.» (broma)
Respuesta única: «Ya ves.»

---

## 11. Lo que dejo para Roi y Antía

1. **«Parva» (§5.1, muestra):** la parva es la mies tendida en la era, y no se conoce ninguna era de la Edad del Hierro en el Noroeste [SIN VERIFICAR] (biblia, respuestas a Uxía). Va como «no se secan los haces» (1b-1).
2. **«Con la luna nueva» (§5.4, muestra):** el núcleo no tiene fase de la luna, así que la frase diría una fecha que no existe. La he cambiado por «en unos días» (4a-1). Si se quiere contar por lunas (guía §4.1), hace falta una fase lunar en función pura del día (Antía); es barato.
3. **Respuestas por defecto que no pegan** (texto mío, el efecto no cambia): en el hambre, «Que haya suerte» en vez de «Que se cuide»; en la obra dañada, «Mala suerte» en vez de «Bien va»; en la casa indecisa del tema 5, «Yo diría que sí / que no»; si tu persona no encabeza su casa, «Lo hablaré en casa» en vez de «Algo podemos dar».
4. **Nacimiento sin respuesta por defecto (§5.3):** propongo «¿Y {madre}, cómo está?» (sabes cómo está la madre). Es diseño: lo decide Roi.
5. **Tema 6:** las muestras de §5.6 son líneas vistas, no frases del tema; si se quieren, van a `zonas.json` en su sitio (regato, río).
6. **Tema 0 y «charlar de…» (§5.10):** el lobo, el salmón o «el río suena fuerte» afirmarían algo que el núcleo no tiene (no hay fauna ni caudal del día). Hasta que exista, solo frases sin hecho (§10).
7. **2b con el catarro en cama solo:** sin mal de pecho la plantilla no llega a 6 sin inventar; se usa junto con 2a o no sale.
8. **Fuentes de datos que el núcleo ya tiene y §5 no usa** (ideas, no cambios): `kAcornYear` para el tema 1 («año de bellota»); `kWorkCondition` 3, los postes torcidos (escrita, 4e); `kNeighbourMarriage` para la unión con otro castro (3b-7); `kSkillLevel` que baja (el olvido, P131) para el chisme; `kCattleTheft` y `kLifeGrievance` (0063) para el tema 7 cuando entren los conflictos.
9. **@Antía:** cada propuesta de `asamblea.json` necesita una forma corta («lo del muro») para `{propuesta}`, y las razones «Me fío de tu juicio» y «No sé si fiarme de ti» solo valen si propone tu persona (§5).
10. **@Antía, validador (guía §3.8):** si busca «sin tildes», el aviso «mas» salta en cada «más» (hay más de veinte aquí). Para esa palabra hay que comparar con la tilde: solo «mas» sin tilde es el arcaísmo.
11. **Condiciones:** las notas *(solo si…)* de cada frase son parte del dato (una condición por texto); cada plantilla tiene al menos 6 textos **sin condición** o con la condición de la propia plantilla, salvo 2b (punto 7).
12. **M2b, quién habla en 7h–7l (@Roi):** §13.3 dice que con queja también hablan los parientes. Para que las frases no mezclen «nos» y «les», separo `con_queja` (quien habla vive en la casa ofendida) de `pariente_ofendida` (pariente de fuera). Si prefieres no añadir condición, basta con que Antía elija el grupo por quién habla, como en 2b. *Roi (18-12): confirmado, P850.*
13. **M2b, tema 10 en primera persona (@Antía):** quien habla puede ser de una de las dos casas (pesa ×2); en vez de duplicar frases, `{los_de}`/`{los_de2}` dicen «los nuestros» o «los tuyos» (§0). Todas van en plural para que concuerde.
14. **M2b, 8g y la regla de §5.8 (@Roi):** el chisme de una herencia lleva una muerte, que §5.8 excluye; lo dejo como excepción porque la muerte ya es pública y la frase habla del ganado. Si no te convence, que 8g salga solo pasados unos días de la muerte (por ejemplo, desde el 8.º). *Revisión cruzada:* se aplican las dos cosas, la excepción y el plazo desde el 8.º día (ver 8g). *Roi (18-12): confirmado, P852.*
15. **M2b, el lado en el tema 10 (@Roi):** la respuesta 1 dice que «sabes de qué lado está su casa», pero el núcleo no tiene ese lado. Propongo: la casa de las dos con más parentesco con la de quien habla (`kinship`), y ninguna si empatan o no hay parentesco ≤ 4. *Roi (18-12): aceptado, con los adultos de la casa de quien habla; P851, `conversacion.md` §13.4.*
16. **M2b, C11 de 0063 §18:** en boca de la gente, Alto do Castro sigue siendo «el castro viejo» (guía §4.5): 10f lo usa así. «Los de Alto do Castro» solo en la voz del juego (el parte).

## 12. Condiciones (lista cerrada, para `"si"` en `data/charla.json`)

Una condición por texto, como mucho (`"si": "<nombre>"`); un texto sin `"si"` vale siempre que salga su plantilla. El validador rechaza un nombre que no esté aquí. Las de carácter (`callada`, `habladora`, `audaz`, `timida`) pueden ser peso en vez de filtro si Roi lo prefiere. Lo que se elige por la plantilla (por ejemplo, la respuesta por defecto del tema 4 según sea 4a o 4b) no necesita condición. Los umbrales («por encima de…») son equilibrio y los fija Roi.

| Condición | Qué comprueba | Dónde se usa |
|---|---|---|
| `callada` | `habladora` de quien habla por debajo del umbral (carácter, §3 de `conversacion.md`) | 1a-7, 1b-7, 1f-7, 1j-7 (año malo), 2a-7, 6a-7, 7b-7 |
| `habladora` | `habladora` por encima del umbral | 1a-8, 6a-8 |
| `audaz` | audacia alta (`boldness_of`) | 5a-6, 5b-5, 7a-6, 9a-7 |
| `timida` | audacia baja | 5a-7, 5b-6, 7a-7, 9a-6 |
| `en_siega` | hoy es día de siega (agenda) | respuesta 2 del tema 1 |
| `en_siembra` | hoy es día de siembra (agenda) | 1g-3 |
| `tras_siembra` | hay simiente en la tierra sin brotar: entre la siembra y unas lunas después (umbral, Roi) | 1g-1 |
| `en_primavera` | estación: primavera | 2c-8 |
| `en_otono` | estación: otoño | 4d-5 |
| `otono_invierno` | estación: otoño o invierno | 1h-5 |
| `helada_tardia` | `kWeather` C este año | 1c-5 |
| `mijo_sembrado` | la casa de quien habla tiene mijo en el campo | 1f-1 |
| `panizo_sembrado` | la casa de quien habla tiene panizo en el campo | 1f-5 |
| `cultivo_escanda` | `{cultivo}` es la escanda | 1d-7, 1e-7 |
| `cosecha_buena` | `kHarvest` de esa casa por encima de lo esperado por su campo (umbral, Roi) | coletillas de 1d |
| `cosecha_mala` | `kHarvest` por debajo de lo esperado | coletillas de 1d |
| `bellota_buena` | factor de `kAcornYear` por encima del umbral | 1j, año bueno |
| `bellota_mala` | factor de `kAcornYear` por debajo del umbral | 1j, año malo |
| `comida_va_bien` | reservas de su casa: llegan con margen (`FoodSystem`) | réplica de la respuesta 1 del tema 1 |
| `comida_va_justa` | llegan justas | ídem |
| `comida_no_llega` | no llegan a la siega | ídem |
| `mal_de_pecho` | `{persona}` tiene `kChestIllness` en curso | 2b-1, 2b-3, 2b-7 |
| `catarro_sin_mal_de_pecho` | en cama sin mal de pecho: la plantilla 2b no llega a 6 y sale solo junto con 2a (de plantilla, no de texto) | 2b |
| `alguien_cuida` | la agenda pone a alguien a `cuidar` a `{persona}` hoy | 2b-5 |
| `se_saltan_comidas` | en la casa afectada alguien no hizo las dos comidas (`ate_pct`) | 2c-1 (segunda frase: guardarla como texto aparte), 2d-3 |
| `casa_con_bellota` | la casa afectada tiene bellota guardada | 2c-5, 2d-5 |
| `casa_no_llega` | la casa del hecho no llega a la siega (`FoodSystem::reaches_harvest`, la cuenta J₀ del núcleo; no la luz de la despensa) | 2c-3 |
| `hay_menores_en_casa` | la casa de quien habla tiene menores de `work_age` | 2d-4 |
| `tras_simiente_comida` | esa casa tiene un `kSeedEaten` vigente | 2d-6 |
| `tu_casa_encabezas` | tu persona es cabeza de su casa | respuesta 2 del tema 2 («Veré qué podemos hacer» / «Lo hablaré en casa»; P1145) |
| `criatura_vive` | el recién nacido sigue vivo a la mañana siguiente | 3a-1 |
| `union_con_otro_castro` | la unión es con otro castro (`kNeighbourMarriage`) | 3b-7 |
| `hablas_con_la_pareja` | quien habla es uno de los dos que se unen | respuesta 1 del tema 3 («Que os vaya bien juntos») |
| `tiene_pariente_en_castro` | `{persona}` tiene vivo en el castro el pariente de `{pariente_suyo}` | 3c-1, 8a-1 (con `pariente_con_menos_nivel`) |
| `mayor_60` | `{persona}` tenía 60 años o más | 3c-7 |
| `menor_de_un_ano` | `{persona}` tenía menos de un año | 3d-2 |
| `causa_fondo_mayor` | `death_cause` de fondo, 55 años o más | réplica de «¿Qué ha pasado?» |
| `causa_fondo_menor` | `death_cause` de fondo, menos de 55 | ídem |
| `causa_parto_criatura_vive` | `death_cause` parto y la criatura vive | ídem |
| `causa_parto_criatura_muere` | parto y la criatura también muere | ídem |
| `causa_hambre` | `death_cause` hambre | ídem |
| `causa_mal_de_pecho` | `death_cause` mal de pecho | ídem |
| `causa_violencia` | `death_cause` violencia (reservada, 0063) | ídem |
| `casa_habitable` | `kHousing` 4 (duermen dentro, sin acabar) | 4f-4 |
| `casa_acabada` | `kHousing` 5 | 4f-5 |
| `obra_casi_acabada` | quedan pocas tareas en la obra (`plan_view`; umbral, Roi) | réplica de «¿Cuánto os falta?» |
| `obra_a_medias` | la obra va por la mitad | ídem |
| `obra_empezada` | la obra acaba de empezar | ídem |
| `propone_tu_persona` | la propuesta es de tu persona; solo así valen «Me fío de tu juicio» y «No sé si fiarme de ti» en `{razon}` | tema 5 |
| `zona_lena` | la zona es de leña (o el turno es de leña) | 6b leña, 7a-1 |
| `zona_pasto` | zona de pasto | 6b pasto |
| `zona_caza` | zona de caza | 6b caza |
| `zona_pesca` | zona de pesca | 6b pesca |
| `zona_recoleccion` | zona de recolección | 6b recolección |
| `zona_piedra_barro` | zona de piedra y barro | 6b piedra y barro |
| `tras_un_no` | la casa de quien habla recibió un «no» al pedir comida (no solo una falta de ayuda) | 7b-1, 7b-5 |
| `casa_sin_escasez` | la casa de la que se habla no tiene `kFoodShortage` vigente | 7d-3 |
| `pariente_con_menos_nivel` | `{pariente_suyo}` tiene un nivel menor en esa habilidad | 8a-1 |
| `no_palabra` | la habilidad no es Palabra | 8a-6 |
| `contagiado_adulto` | `{otra_persona}` tiene 14 años o más | 8b-5, 8b-6 |
| `lo_vio` | quien cuenta el chisme lo vio (grado) | réplica de «¿Quién te lo ha dicho?» |
| `se_dice` | se lo contaron (grado) | ídem |
| `actividad_con_haz` | la actividad de la ayuda lleva haz (leña, matorral, cubierta) | 9e-1 |
| `con_queja` | M2b: hubo queja (`grievance_complained`) **y quien habla vive en la casa ofendida** | 7h–7l, 4 a 6 |
| `sin_queja` | M2b: no hubo queja (solo habla alguien de la casa ofendida) | 7h–7l, 7 a 9 |
| `pariente_ofendida` | M2b: hubo queja y quien habla es pariente de la casa ofendida sin vivir en ella | 7h–7l, 10 a 12 |
| `pastor_nino` | M2b: `{pastor}` es menor de `pastor_nino_edad` | 7h-13 |
| `con_dote` | M2b: suceso 74 de la unión | coletilla de 3b |
| `con_pago` | M2b: desenlace compensación que no es deslinde | 10b-7 |
| `deslinde` | M2b: compensación en lindes | 10b-8 |
| `arreglo_herencia` | M2b: arreglo en la causa herencia (mueve una cabeza) | 10b-9 |
| `se_apaga` / `juramento` / `ruptura` | M2b: el desenlace del 54 | 10c-5 a 10c-10 |
| `herencia_pariente` / `herencia_castro` | M2b: el 73 con `kToKin` / `kToCastro` | 8g-7, 8g-8 |
| `apartada_con_ninos` | M2b (revisión): la casa apartada tiene algún menor de `work_age` | 10e-7 |
| `lado_propio` / `sin_lado` | M2b: quien habla es de una de las dos casas / su casa no está con ninguna | réplica 1 del tema 10 |
| `con_fuera` | M2b (19-12): el 52 o 54 es de escala B con una casa nuestra; con ella salen **solo** los textos `con_fuera` | 10a-8 a 10a-10, 10b-10 a 10b-12, 10c-11 a 10c-13 |
| `castro_viejo` | M2b (19-12): la casa iría a `old_castro()` (P729) | 10i-1, 10i-2; y 10f-1, 10f-4, que Roi ya pedía así (§13.5 §6) |
| `herido_pariente` | M2b (19-12): el herido de 2g es pariente de tu persona (`kinship` ≤ 4, la misma de P1046) | 2g-10 |

Total: **62 condiciones** de M2 y **19 de M2b** (19-12: `con_fuera`, `castro_viejo` y `herido_pariente`; `no_a_tu_casa` es una marca como `primera_vez`, no una condición) (`con_queja`, `sin_queja` y `con_dote` de Roi; las demás, mías, para que Roi les ponga regla y dato en §13 de `conversacion.md`).

**Umbrales y dato del núcleo de cada una:** `conversacion.md` §13 (Roi, 18-12, P785–P792). Condiciones nuevas para M2b: `con_queja`, `sin_queja` y `con_dote` (§13.3, P793–P794); las de la luna, `luna_nueva` y `luna_llena` (P695).

## 13. Un pleito entre casas (tema 10; M2b, P793–P794)

Sucesos 52, 54, 55 y 68 de escala A (`conversacion.md` §13.3). `{los_de}` es la casa que se queja y `{los_de2}`, la señalada, como `{casa}` y `{casa2}` en el parte (ADR 0063 §12.5); en 10f, `{los_de2}` es la que se va. «Los nuestros» y «los tuyos», en §0. El nombre de la plantilla es solo para el diseño: ninguna frase dice «pleito», «juicio», «multa», «sentencia» ni «conflicto». Nada de heridas. 10g (robo a una casa nuestra) se adelanta con P1464 y está en §23 (23-12-2026), aún sin leer por el generador; 10h y 10i, abajo (19-12-2026).
Marca común: [RECONSTRUCCIÓN] causas, desenlaces y mediación por parientes (biblia `cooperacion-y-conflicto.md` §5.3, §9.4–§9.6, §9.11).

### 10a `pleito_abierto` · `kConflictOpened` (52)
1. «{los_de} y {los_de2} andan a malas {por_que}.»
2. «Lo de {los_de} y {los_de2} {por_que} va en serio.»
3. «{los_de} les piden cuentas a {los_de2} {por_que}.»
4. «Entre {los_de} y {los_de2} hay malas caras {por_que}.»
5. «{los_de} no quieren dejar pasar lo de {los_de2}.»
6. «A ver cómo acaba lo de {los_de} y {los_de2}. Los parientes de las dos casas ya andan hablando.» [R: median los parientes, biblia §9.5]
7. «{los_de} y {los_de2}, a malas.» (*callada*)

Con los de fuera (`con_fuera`; Iria, 19-12-2026, P1150): un castro vecino se queja de una casa nuestra (52 de escala B). `{fuera}` es el castro que se queja (guía §4.5) y `{los_de2}`, la casa nuestra; **solo salen estas** (los textos de arriba piden `{los_de}`, que aquí no hay). [R: las quejas entre comunidades vecinas se llevan de casa a castro, biblia `cooperacion-y-conflicto.md` §9.2]
8. «Han venido {fuera} a quejarse de {los_de2} {por_que}.» (*con_fuera*)
9. «{fuera} les piden cuentas a {los_de2} {por_que}.» (*con_fuera*)
10. «Con {fuera} hay malas caras {por_que}. Y lo de {los_de2} nos toca a todos.» (*con_fuera*)

### 10b `pleito_arreglado` · `kConflictClosed` (54) con arreglo, compensación o deslinde
1. «{los_de} y {los_de2} lo han arreglado. Mejor así.»
2. «Lo de {los_de} y {los_de2} ya está hablado y arreglado.»
3. «Se han sentado a hablar y lo han arreglado.»
4. «{los_de} y {los_de2} han quedado en paz.»
5. «Al final, {los_de} y {los_de2} se han entendido.»
6. «{los_de} y {los_de2} han hecho las paces.»
7. «{los_de2} les han dado algo a {los_de}, y han quedado en paz.» (*con_pago*) [R: la compensación, biblia §5.3]
8. «Han puesto piedras en la linde de {sitio}, para que no haya más dudas.» (*deslinde*) [R sin fuente del Hierro; nada de *termini*, biblia §9.11]
9. «Lo del ganado de {muerto} se ha arreglado: {los_de2} les han dado un animal a {los_de}.» (*arreglo_herencia*)

Con los de fuera (`con_fuera`, como en 10a; valen para arreglo, compensación y deslinde: ninguna dice cuál):
10. «Lo de {fuera} con {los_de2} ya está arreglado.» (*con_fuera*)
11. «{los_de2} y {fuera} han quedado en paz. Mejor para todos.» (*con_fuera*)
12. «Al final, {fuera} se han dado por contentos con {los_de2}.» (*con_fuera*)

### 10c `pleito_sin_arreglo` · `kConflictClosed` (54) con se apaga, juramento o ruptura
Cuatro textos valen para los tres desenlaces; cada desenlace añade dos (6 por caso).
1. «Lo de {los_de} y {los_de2} se queda así, sin arreglar.»
2. «{los_de} y {los_de2} no se han entendido.»
3. «Lo de {los_de} y {los_de2} no ha acabado bien.»
4. «Entre {los_de} y {los_de2} queda algo sin cerrar.»
5. «Lo de {los_de} y {los_de2} se ha quedado en nada. Ya nadie habla de ello.» (*se_apaga*)
6. «Lo de {los_de} y {los_de2} se va olvidando.» (*se_apaga*)
7. «{los_de2} juraron delante de todos que no fue así. {los_de} no se lo creen.» (*juramento*) [R: el juramento como salida, biblia §5.3; sin dioses nombrados]
8. «Han jurado, sí. Pero {los_de} siguen sin creérselo.» (*juramento*)
9. «{los_de} y {los_de2} ya no se hablan.» (*ruptura*)
10. «Ya no verás juntos a {los_de} y a {los_de2}: no se hablan.» (*ruptura*)

Con los de fuera (`con_fuera`; valen para los tres desenlaces):
11. «Lo de {fuera} con {los_de2} se queda sin arreglar.» (*con_fuera*)
12. «Con {fuera}, lo de {los_de2} no ha acabado bien.» (*con_fuera*)
13. «{fuera} no se han quedado contentos. Habrá que andar con ojo.» (*con_fuera*)

### 10d `pleito_a_golpes` · desenlace pelea (P727)
Sin heridas, sangre ni quién pegó a quién. [R: peleas raras y casi nunca mortales, biblia §6 y §9.10, con Tácito, *Germ.* 22, como analogía]
1. «Lo de {los_de} y {los_de2} llegó a los golpes. Hubo que separarlos.»
2. «Hubo empujones y golpes entre {los_de} y {los_de2}.»
3. «{los_de} y {los_de2} llegaron a las manos. Mala cosa.»
4. «De las palabras pasaron a los golpes. Ahora será peor.»
5. «Por algo así no se llega a las manos. Pero {los_de} y {los_de2} llegaron.»
6. «{los_de} y {los_de2} a golpes, y los demás separándolos. Lo vio medio castro.»

### 10e `casa_apartada` · `kSetAside` (68) al empezar
Regla de 10e y 10f (revisión): quien habla **no es de `{los_de2}`** (en su boca «los nuestros se van» o «se lo han buscado» no casan); sí puede serlo de `{los_de}`.
[R: apartar a quien no acata lo acordado, César VI 13 (la Galia) y Vilarinho (Dias 1948: 92), analogías; biblia §9.1 y §9.11]
1. «Como {los_de2} no quisieron arreglarlo, las demás casas los dejan aparte.»
2. «A {los_de2} nadie les echa una mano ahora.»
3. «Las casas han dejado solos a {los_de2} una temporada.» (revisada, 19-12-2026: apartar acaba en su día, P808, no cuando cambian)
4. «Por lo de {los_de}, {los_de2} no van a contar con nadie en una temporada.» (revisada: ídem; antes «mientras no lo arreglen»)
5. «A {los_de2} les va a pesar no tener a quién pedir ayuda.»
6. «Da pena ver a {los_de2} así, pero se lo han buscado.»
7. «Con los niños de {los_de2} nadie se aparta: si hace falta, se les cuida igual.» (*apartada_con_ninos*) [R: biblia §9.11, el matiz de P505 c)]

### 10f `casa_se_va` · se va (P729)
«El castro viejo» es Alto do Castro en boca de la gente (guía §4.5; el nombre real solo en la voz del juego). [R: volver al castro de origen, la fisión, Sastre 2004: 102, 105; biblia §9.11]
1. «{los_de2} se van al castro viejo, con los suyos.»
2. «Después de lo de {los_de}, {los_de2} no quieren seguir aquí.»
3. «Se van {los_de2}, con todo su ganado.»
4. «{los_de2} recogen sus cosas. Al castro viejo, dicen.»
5. «Una casa menos. Mala cosa para todos.»
6. «Nunca pensé que {los_de2} se irían por esto.»
7. «{los_de2} se van.» (*callada*)

### 10h `robo_vecinos` · 62 entre vecinos (sujeto 0, noticia; P1159; Iria, 19-12-2026)
`{fuera}` se llevó el ganado y `{fuera2}` lo perdió (§0). Lo cuenta quien lo ha oído: «dicen que» donde se afirma quién fue. Ninguna dice cuántas cabezas, de qué especie ni cómo. [R: el robo de ganado entre comunidades, biblia `guerra-creencias-y-comercio.md` §2 y `cooperacion-y-conflicto.md` §9.7; Justino 44, 3, 7, tópico romano, DEBATIDO su valor]
1. «Dicen que {fuera} se llevaron ganado de {fuera2}.»
2. «A {fuera2} les han robado ganado. Dicen que fueron {fuera}.»
3. «¿Te has enterado de lo de {fuera2}? Dicen que {fuera} les han robado ganado.» (*si: primera_vez*)
4. «Entre {fuera} y {fuera2} anda la cosa mal, por un ganado que falta.»
5. «Si {fuera} se atreven con {fuera2}, también se pueden atrever con nosotros.»
6. «No se puede dejar el ganado solo. Mira lo de {fuera2}.»
7. «A {fuera2} les robaron ganado.» (*callada*)

### 10i `hablan_de_irse` · 69 avisado de otra casa (P942, P946, P1159; Iria, 19-12-2026)
`{los_de2}` es la casa que habla de irse y `{los_de}`, la otra del par (regla de 10e y 10f: quien habla no es de `{los_de2}`; puede serlo de `{los_de}`, y entonces «los nuestros»). Ninguna dice que se vayan a ir de verdad: el aviso puede acabar sin marcha (P943). «El castro viejo», solo si el destino es `old_castro()`, como 10f (*castro viejo*). [R: volver al castro de origen, la fisión, Sastre 2004: 102, 105; biblia `cooperacion-y-conflicto.md` §9.11]
1. «{los_de2} hablan de irse al castro viejo.» (*castro viejo*)
2. «Dicen que {los_de2} quieren volver al castro viejo, con los suyos.» (*castro viejo*)
3. «Con lo de {los_de}, {los_de2} ya no quieren seguir aquí. Hablan de irse.»
4. «Si {los_de2} se van, seremos menos para todo.»
5. «{los_de2} hablan de irse. A lo mejor se lo piensan.»
6. «Que una casa hable de irse no es poca cosa. Y {los_de2} no lo dicen por decir.»
- Sin el castro viejo quedan 4 (3 a 6): si el núcleo puede mandar a otro sitio, Roi debe decirlo y escribo dos más; hoy P729 solo va a Alto do Castro.

### Respuestas del jugador (tema 10)
Las de Roi (`conversacion.md` §13.3), revisadas: van bien y no delatan otra época.
1. «¿Y vosotros de parte de quién estáis?» → réplica según el lado de su casa (quién decide el lado es de Roi):
   - quien habla es de una de las dos (`lado_propio`): «¿Tú qué crees? Con los nuestros.» · «Con los nuestros, claro.»
   - con lado: «Con {lado}.» · «Si hay que estar con alguien, con {lado}.» · «En casa estamos con {lado}.»
   - sin lado (`sin_lado`): «Con ninguno. Que lo arreglen ellos.» · «Nosotros no nos metemos.»
2. «Que lo arreglen entre parientes.» → réplica: «Eso digo yo.» · «A ver si es verdad.»
3. «No me meto.» (por defecto)

## Revisión cruzada de M2b (Iria, otra instancia, 18-12-2026)

Revisión cruzada: **14 frases cambiadas** y 3 reglas añadidas. Las citas de la biblia (`cooperacion-y-conflicto.md` §5.1, §5.3, §9.5, §9.10, §9.11; `residencia-y-herencia.md` §4.5–§4.6; `ganado-rebanos-y-manejo.md`, Columela VI 22, 1; Parcero 1995: 133) dicen lo que se les atribuye. Ninguna palabra vetada en boca de la gente.
- **1k-6:** «casi todas las casas» contradecía la nota de la plantilla (las casas con hambre matan igual).
- **3b `con_dote`:** «{El|Ella}» sin tilde (→ «{Él|Ella}», con quién concuerda); «para la casa nueva» afirmaba una casa nueva que el núcleo no da (quien se casa suele entrar en una que ya existe).
- **7h-6:** nombraba al pastor, que puede ser un niño (`pastor_nino`): un niño en una riña. Ahora habla de la casa.
- **7k-2:** «tenía más familia que los de…» era ambiguo.
- **8g-3:** «no tenía a nadie cerca» chocaba con 8g-7 (`kToKin`: sí tenía parientes). **8g-8:** «se lo han dado» supone que alguien decidió; es la regla de siempre.
- **8g y §5.8:** la excepción vale, con plazo de respeto (desde el 8.º día) y quien lo cuenta de una tercera casa.
- **10b-3, 10d-1:** afirmaban que mediaron o separaron «los parientes», que el texto no sabe. **10b-7:** tiempos verbales. **10b-8:** «han vuelto a marcar… con los mayores delante» suponía marcas anteriores y quién medió.
- **10c-10:** «mira para otro lado» sonaba a consejo raro; reescrita.
- **10e-7:** «los mayores» se leía como «los ancianos» (§9.5) y salía aunque la casa no tuviera niños: condición nueva `apartada_con_ninos` (§12).
- **10e y 10f:** quien habla no puede ser de la casa apartada o que se va («los nuestros se van» no casa).


## Revisión de M2b lista para programar (Iria, 19-12-2026; `conversacion.md` §13.5, P1149–P1163)

**Veredicto: apta con cambios.** Nada anacrónico ni con la certeza mal puesta en §13.5; los cambios son de texto y de quién habla. **35 frases nuevas** (7a: 3; 10a–10c `con_fuera`: 9; 10h: 7 con la *callada*; 10i: 6; 2g: 10, con la de pariente y dos «nosotros»), **2 revisadas** (10e-3, 10e-4) y **9 marcadas** `no_a_tu_casa` (7h–7l). `python3 tools/charla_desde_frases.py` y `validar_datos.py` pasan; solo cambian en `data/charla.json` los tres textos nuevos de 7a (la fuente `lo_que_ha_pasado` aún no la crea nadie).
- **Para Roi:**
  1. **2g sin herida mortal** (como 10d): sus frases suponen que sale adelante; la muerte va por 3c.
  2. **P1153, `{casa}` a la cara:** «tu casa» cuando la casa señalada es la de tu persona; si no se acepta, marcar también 7h-5, 7j-4, 7j-8, 7k-4, 7l-2 y 7l-6 (§7h–7l, nota «A la cara»). Con las marcas, a la cara quedan 5 textos en algunos casos (sin queja, y con queja en 7h y 7i): dime si quieres 6.
  3. **10i** solo tiene 4 textos sin `castro_viejo`; hoy P729 solo va a Alto do Castro, así que basta. Si algún día hay otro destino, escribo más.
  4. **P1159, `mult_fuera_castro`:** bien. Que las noticias de otros castros lleguen por quien sale al pasto o de camino es la [RECONSTRUCCIÓN] razonable; no hay fuente que lo mida.
- **Para Antía:**
  1. Huecos y condiciones nuevos: `{fuera2}` (§0; nunca igual que `{fuera}`), `con_fuera` (con él salen solo esos textos), `castro_viejo`, `herido_pariente`, y la marca `no_a_tu_casa` (como `primera_vez`). `{por_que}` del fuego, en §0.
  2. 7a: los textos 2–7 llevan `{a_zona}`; sin zona (P1157) solo valen 8–10 (y 1 si es leña).
  3. En el generador solo he añadido `2g` a `M2B` (que lo salte, como 1k o 7h); al quitar `M2B`: `SOURCE` de 2g (`herido`), 10h (`robo_vecinos`) y 10i (`hablan_de_irse`), y las notas nuevas en `NOTE_TO_COND` (`con_fuera`, `castro viejo`, `herido_pariente`; `no_a_tu_casa` como `primera_vez`).
  4. Alto do Castro como `{fuera}` es «los del castro viejo», nunca su nombre (guía §4.5).
  5. 10h-3 empieza con «¿Te has enterado de lo de {fuera2}?»: el hueco no va al principio, no hace falta mayúscula.

## 14. El ritmo de Una vida (`conversacion.md` §12.9–§12.11; P949–P952, P957, P966)

Frases de Iria del 18-12-2026 (final de §12.9 de `conversacion.md`), pasadas aquí por Antía para que el generador las lleve a `charla.json` (`"ritmo"`). Son del texto: el núcleo no las lee. Mismas reglas de §0.

### `velada_entrada` · cómo empieza la noticia de oídas de la velada (P949)
1. «Hoy me han contado que…»
2. «Se dice por el castro que…»
3. «Por ahí andan diciendo que…»
4. «Me lo dijeron en la fuente:…» (*solo si quien habla tuvo `agua_y_lena` ese día*)

### `velada_obra` · cómo empieza la velada de quien trabajó ese día en la obra de otra casa (P957; lo vio, no es de oídas)
1. «Hoy he estado en la obra de {los_de}.»

### `aviso_dejaras` · lo que deja tu casa si dices que sí (P950)
1. « (dejarás {tarea})»

### `reproche_motivo` · el reproche de tu casa que nombra el compromiso (P950)
1. «Ya sé que estabas con {persona}. Pero {tarea} no se hace sola.» (*solo si `{tarea}` es femenina; Antía, §12.11: con «el acarreo» salía «no se hace sola»*)
2. «Bien está ayudar a {persona}, pero {tarea} era nuestra.» (*solo si `{tarea}` es femenina: «la siega», no «el ganado»*)
3. «{persona} tendrá su casa. Aquí {franja_pasada} faltaban manos.»

### `cumplido` · has cumplido un compromiso (P952)
1. «Has cumplido lo que le dijiste a {persona}.»

### `gracias` · quien te pidió algo te da las gracias, en los 7 días siguientes (P952)
1. «Lo del otro día te lo agradezco.»
2. «Me hiciste un favor.»
3. «Ya te lo devolveré.»
4. «Bien hiciste en venir.»

### `aviso_alba` · al alba del compromiso, la tarea de tu casa ya no es la avisada (P966, `conversacion.md` §12.11)
La 1 es de Roi; la 2 es de Antía. Revisadas por Iria (18-12-2026): en la 1, «{la}» va antes de `{persona}` para que no se lea como «deja a Camala». `{tarea}` con nombre de faena (Q12; sin nombre en la tabla, «lo tuyo»); `{la}` es el pronombre de `{tarea}` (la siega → «la», el ganado → «lo», los pequeños → «los»).
1. «Hoy te toca {tarea}: {la} dejas si vas con {persona}.»
2. «Hoy en casa cuentan contigo para {tarea}: si vas con {persona}, faltarás.»

### Pasadas aquí por Antía (19-12-2026) desde §15 y §17 para que el generador las lea

Las frases de Iria de §15.2–§15.4 (P972, P973, P976) y §17 (P1046–P1051), sin cambiar una palabra. Las listas con orden fijo lo dicen en su título: el núcleo y el texto eligen por la posición, y el generador comprueba cuántas hay. `{a_donde}` («a ver a Condisa», «a casa de los de Adronus», «a la obra de los de Adronus»), `{orden}` (lo que escribe el jugador, «hacer acarrear»), `{nino}`, `{donde}` y `{motivo_obra}` los rellena el texto.

### `velada_casa_obra` · la velada de lo de tu casa: quien estuvo en la obra y tu persona no (P973; §15.3)
1. «Hoy he estado en la obra.»
2. «Hoy he echado el día en la obra.»
3. «Vengo de la obra. Ya te cuento.»

### `cumplido_visita` · una visita cumplida (P1049; Iria, §18.1; orden fijo: 1 a ver a alguien, 2 para la casa)
1. «Has ido a ver a {persona}, como dijiste.»
2. «Has ido a casa de {los_de}, como dijiste.»

### `aviso_alba_p976` · al alba de un compromiso con tarea de tu casa (P976; §15.4; orden fijo: 1 lo demás, 2 cuidar)
1. «Hoy te toca {tarea}, pero dijiste que irías {a_donde}.»
2. «Hoy te toca {tarea}, pero dijiste que te quedarías con {nino}.»

### `aviso_alba_cambio` · al alba, la tarea de tu casa ya no es la avisada (P966 y P976; §15.4; orden fijo: 1 lo demás, 2 cuidar)
1. «Al final hoy te toca {tarea}, y dijiste que irías {a_donde}.»
2. «Al final hoy te toca {tarea}, y dijiste que te quedarías con {nino}.»

### `pista_alba` · la pista del texto, en gris, debajo de las dos anteriores (P976; §15.4; orden fijo: 1 lo demás, 2 cuidar)
1. «(Vas {a_donde}. Para quedarte: hacer {orden}.)»
2. «(Te quedas con {nino}. Para ir a lo tuyo: hacer {orden}.)»

### `comida_respuesta` · las respuestas a la petición de comida (P972; §15.2; orden fijo; la 3, callar, es del texto: «(No dices nada.)»)
1. «Lo hablaré en casa.»
2. «Nosotros también vamos justos.»

### `comida_replica_1` · réplica a «Lo hablaré en casa» (P972)
1. «Te lo agradezco.»
2. «Con eso me basta.»
3. «Que no se te olvide.»

### `comida_replica_2` · réplica a «Nosotros también vamos justos» (P972)
1. «Ya. Mal año para todos.»
2. «Ya lo sé.»
3. «Ya.»

### `comida_replica_3` · réplica al silencio (P972; una de cada tres, ninguna: se va)
1. «Ya veo.»
2. «Bueno. Lo entiendo.»

### `visita_plan` · la línea del plan del día (P1050; §17; orden fijo: 1 a ver a alguien, 2 si es la cabeza de esa casa, 3 para la casa)
1. «Velada: a casa de {los_de}, a ver a {persona}.»
2. «Velada: a casa de {persona}, a ver{lo|la}.»
3. «Velada: a casa de {los_de}.»

### `visita_llegada` · al llegar, quién hay (P1050; §17; orden fijo: 1 en cama, 2 junto al fuego, 3 para la casa)
1. «{persona} está en la cama.»
2. «{persona} está junto al fuego.»
3. «{los_de} están junto al fuego.»

### `visita_donde` · `{donde}` (P1050; §17; orden fijo: vigía, fuera del castro, fiesta, asamblea, otro sitio del castro, campos, monte, bosque, agua, barrero)
1. «está de vigía»
2. «ha salido del castro»
3. «está en {fiesta}»
4. «está donde se juntan las casas»
5. «anda por el castro»
6. «sigue en el campo»
7. «sigue en el monte»
8. «sigue en el bosque»
9. «ha bajado al agua»
10. «sigue en el barrero»

### `visita_balde` · no está (P1048, P1050; §17; orden fijo)
1. «{persona} no está: {donde}.»
2. «{persona} no está: {donde}. Te sientas con {los_de}.»
3. «En casa de {los_de} no hay nadie. Vuelves a casa.»
4. «Vuelves a casa.»

### `gracias_visita` · las gracias en la misma velada (P1049; §17; la 4, solo si la visitada está en cama; la 5, callada)
1. «Bien hiciste en venir.»
2. «Me alegra que vengas.»
3. «Se agradece la visita.»
4. «Gracias por venir a verme.»
5. «Siéntate, que hay sitio junto al fuego.»

### `gracias_luto` · las gracias en una casa de luto (P1049; §17)
1. «Gracias por venir.»
2. «Siéntate con nosotros.»
3. «Bien hiciste en venir.»

### `obra_sin_tarea` · la obra de otra casa sin nada que hacer (P1051; §17; orden fijo)
1. «En la obra de {los_de} no hay en qué ayudar: {motivo_obra}.»
2. «Vuelves a lo tuyo.»

### `motivo_obra` · `{motivo_obra}` (P1051; §17; orden fijo: material, acabada, oficio, parada)
1. «no hay {material}»
2. «ya la han acabado»
3. «lo que queda pide más oficio»
4. «hoy no se trabaja en ella»

### Pasadas desde §19 (P1164–P1175, Q3-12; Antía, 19-12-2026)

### `alba_en_balde` · P1164: al alba, lo prometido ya no se puede (orden fijo: calentura ir, calentura cuidar, en cama ir, en cama cuidar, herida ir, herida cuidar)
Sustituye al aviso y a la pista del alba (no hay «Vas…» ni «hacer»). La obra sin tarea sigue con `obra_sin_tarea` 1 (P1051).
1. «Con esta calentura no vas a ir {a_donde}.»
2. «Con esta calentura no te puedes quedar con {nino}.»
3. «No te tienes en pie: hoy no vas a ir {a_donde}.»
4. «No te tienes en pie: hoy no te puedes quedar con {nino}.»
5. «Con la herida que tienes, hoy no vas a ir {a_donde}.»
6. «Con la herida que tienes, hoy no te puedes quedar con {nino}.»

### `noche_en_balde` · P1164: se tuerce después del alba (orden fijo: ir, cuidar)
1. «No has podido ir {a_donde}: {motivo_balde}.»
2. «No has podido quedarte con {nino}: {motivo_balde}.»

### `motivo_balde` · `{motivo_balde}` (orden fijo: calentura, en cama, herida; la obra usa `motivo_obra`)
1. «te ha subido la calentura»
2. «has tenido que meterte en cama»
3. «la herida no te ha dejado»

### `corte_visita` · P1166: el corte al empezar la velada, antes de salir (orden fijo: 1 a ver a alguien, 2 a la casa)
1. «Ya es la velada: toca ir a casa de {los_de}, a ver a {persona}.»
2. «Ya es la velada: toca ir a casa de {los_de}.»

### `pista_corte_visita` · P1166: debajo del corte, en gris
1. «(Para quedarte en casa: hacer {orden}.)»

### `pista_alba_visita` · P1166: la pista del alba de una visita (sustituye a `pista_alba` 1 solo para las visitas)
1. «(Irás en la velada. Antes de salir se para el tiempo, por si prefieres quedarte.)»

### `visita_rota` · P1167: por la noche, la visita que no hiciste (orden fijo: 1 a ver a alguien, 2 a la casa)
1. «Le dijiste a {persona} que irías, y no has ido.»
2. «Les dijiste a {los_de} que irías, y no has ido.»

### `respuesta_puerperio` · P1168: lo que dice la madre en el puerperio en vez de prometer salir (sin compromiso)
1. «Cuando pueda, iré.»

### `coletilla_lactante` · P1168: tras «Estás en casa de {los_de}, con …» (P1047), cuando va con su lactante
1. «, con {nino} en brazos»

### `cumplido_obra` · P1171: has cumplido la ayuda en la obra de otra casa (sustituye a `cumplido` para la obra)
1. «Has echado una mano en la obra de {los_de}, como dijiste.»

### `viene_llegada` · P1175: llega la visita a tu casa (orden fijo: enfermo, nacimiento, luto)
`{otra_persona}` es quien está en cama; en el nacimiento no se dice el nombre ni el sexo de la criatura (lo dice la noticia del parto).
1. «Viene {persona}, de {casa}, a ver a {otra_persona}.»
2. «Viene {persona}, de {casa}, a ver a la criatura.»
3. «Viene {persona}, de {casa}, a estar con vosotros.»

### `viene_enfermo` · P1175: la línea de compañía de quien viene a ver a alguien en cama (la dice quien viene)
La 2 es de Iria (20-12-2026, Q4-14: no repite la llegada).
1. «¿Cómo sigue {otra_persona}?»
2. «Ya me han dicho que estaba mal.»
3. «Que se ponga bien pronto.»
4. «Me quedo un rato, si no molesto.»

### `viene_nacimiento` · P1175: la línea de quien viene por un nacimiento
La 1 es de Iria (20-12-2026, Q4-14: no repite la llegada). P1222: la vecina que viene por el parto usa estas mismas, sin regalos ni ritos.
1. «¿Duerme bien?»
2. «Que crezca fuerte.»
3. «Que sea para bien.»

### `viene_luto` · P1175: la línea de quien viene a una casa de luto (sin nombrar al muerto ni el rito, como P1049)
La 1 es de Iria (20-12-2026, Q4-14: no repite la llegada).
1. «Aquí estoy, para lo que haga falta.»
2. «Lo siento mucho.»
3. «No hace falta decir nada.»

### `viene_ti_llegada` · P1207: llega la visita a tu casa y la que está en cama es tu persona (Iria, 20-12-2026; se sortea)
Usa los huecos de `viene_llegada` (`{persona}` es quien viene; `{casa}`, la suya). Sin remedios ni ritos (no hay dato del Hierro); [RECONSTRUCCIÓN] por analogía con P1046 y P1175.
1. «Viene {persona}, de {casa}, a ver cómo sigues.»
2. «Viene {persona}, de {casa}, a verte.»
3. «Entra {persona}, de {casa}, a saber de ti.»
4. «Se acerca {persona}, de {casa}, a estar un rato contigo.»

### `viene_ti_enfermo` · P1207: la línea de compañía de quien viene a verte en cama (Iria, 20-12-2026; se sortea)
El núcleo no sabe si se vieron ayer: «Tienes mejor cara que ayer» pasa a «Ya tienes mejor cara» (nota de Iria).
1. «¿Cómo te encuentras hoy?»
2. «Ya tienes mejor cara.»
3. «No te levantes, que no hace falta.»
4. «Me quedo un rato, si no te molesto.»

### `muerte_criatura_parte` · Q3-12: la noticia de la muerte de un menor de 14 (orden fijo: 1 menor de `work_age`, 2 mayor)
`{madre}` es la madre si vive; si no, el padre con `{o|a}` de la concordancia («el pequeño de Vecius»).
1. «Ha muerto {persona}, {el|la} pequeñ{o|a} de {madre}.»
2. «Ha muerto {persona}, {el|la} hij{o|a} de {madre}.»

### `muerte_criatura_propia` · la noticia de la muerte de un menor de 14 cuando quien la oye es su madre, su padre o un hermano (Iria, 20-12-2026; orden fijo: 1 madre o padre y menor de `work_age`, 2 madre o padre y mayor, 3 hermano y menor, 4 hermano y mayor)
Sale en lugar de `muerte_criatura_parte`. La concordancia va con la criatura. Sin causa ni detalle.
1. «Ha muerto {persona}, tu pequeñ{o|a}.»
2. «Ha muerto {persona}, tu hij{o|a}.»
3. «Ha muerto {persona}, tu herman{o|a} pequeñ{o|a}.»
4. «Ha muerto {persona}, tu herman{o|a}.»

### Pasadas desde el tablón (Iria, 20-12-2026; QA 4, `conversacion.md` §12.19, P1220–P1225; Antía, 20-12-2026)

### `pista_velada_ocupada` · P1220: debajo de «Cuando pueda, iré.» cuando esa velada (o esa franja) de mañana ya está prometida (orden fijo: 1 visita, 2 obra)
1. «(Mañana ya vas a casa de {cabeza}.)»
2. «(Mañana ya vas a la obra de {los_de}.)»

### `pista_velada_asamblea` · P1221 a: debajo de «Cuando pueda, iré.» cuando la velada de mañana es de asamblea (orden fijo)
1. «(Mañana se juntan las casas.)»

### `alba_en_balde_asamblea` · P1221 b: al alba, la visita prometida para la velada de la asamblea (orden fijo: 1 a ver a alguien, 2 a la casa)
1. «Hoy se juntan las casas: a ver a {persona} irás otro día.»
2. «Hoy se juntan las casas: a casa de {cabeza} irás otro día.»

### `muerte_criatura_cuenta_propia` · P1225 a: el padre, la madre o un hermano cuentan la muerte de su criatura, en primera persona (orden fijo: 1 padre o madre, 2 hermano)
Sin respuesta «¿Qué ha pasado?». La concordancia de `{o|a}` va con la criatura.
1. «Se nos ha ido {persona}.»
2. «Se nos ha ido {persona}, mi herman{o|a}.»

### `nacimiento_propio` · P1225 (Q4-8): la madre o el padre cuentan su parto, en primera persona (orden fijo: 1 la madre, 2 el padre)
1. «He tenido {un niño|una niña}.»
2. «Hemos tenido {un niño|una niña}.»

### `respuesta_misma_casa` · Q4-8: la respuesta 1 de 2 (hambre), dicha a alguien de la casa del hecho (se sortea)
1. «Pasaré a veros.»
2. «Iré a veros esta noche.»

### `respuesta_robo_vecinos` · P1239 (Roi, §12.20): las dos respuestas de 10h, un robo entre vecinos (orden fijo: 1 la pregunta, 2 por defecto)
Sustituyen a las tres del tema 10 («¿de parte de quién?» y «que lo arreglen entre parientes» no casan con dos castros de fuera). Ninguna deja nada.
1. «¿Y si vienen a por lo nuestro?»
2. «Allá ellos.»

### `robo_vecino_replica` · P1239: la réplica a «¿Y si vienen a por lo nuestro?» (Iria, 20-12-2026; se sortea con TALK, sin repetir la última)
1. «Por eso digo.»
2. «Habrá que mirar el ganado de noche.»
3. «Los que roban no van lejos a buscar.»
4. «Que no nos encuentren durmiendo.»

Las respuestas del tema 10 por casos (P1242, Roi, `conversacion.md` §12.21; réplicas de Iria, tablón del 20-12-2026; pasadas aquí por Antía). El caso lo calcula una sola función del núcleo (`LifeSystem::dispute_case`, P1243): A cerrado (10b y 10c), B con los de fuera abierto, C quien habla es de una de las dos casas, D tu casa es parte y habla un tercero, E el resto (las de arriba, «Respuestas del jugador (tema 10)»). La última de cada caso es la de por defecto. Ninguna dice «pleito», «juicio» ni «multa».

### `respuesta_cerrado` · P1242 A, 10b (orden fijo: 1 la pregunta, 2 por defecto)
1. «¿Y cómo quedó la cosa?»
2. «Mejor así.»

### `replica_cerrado_como` · A, 10b: la réplica a «¿Y cómo quedó la cosa?», según cómo se cerró (orden fijo: 1 compensación, 2 arreglo, 3 no se sabe: deslinde o lo que zanjó otro)
Sin moneda [CONSENSO]. El juramento no cierra con arreglo (es 10c): su réplica se quita (Iria, P1265, 20-12-2026).
1. «Dieron una res y en paz.»
2. «Hablaron los mayores y ya está.»
3. «Cada uno cedió algo.»

### `respuesta_no_cerrado` · P1242 A, 10c (orden fijo: 1 la pregunta, 2 por defecto)
1. «Eso no está cerrado.»
2. «Mejor dejarlo estar.»

### `replica_no_cerrado` · A, 10c: la réplica a «Eso no está cerrado.» (se sortea con TALK, sin repetir la última)
1. «Cerrado no. Callado, que no es lo mismo.»
2. «Ya lo sé. Pero ahora nadie quiere hablar de ello.»

### `respuesta_con_fuera` · P1242 B, un castro vecino con una casa nuestra, abierto (orden fijo: 1 la pregunta, 2 por defecto)
`{fuera}` ya lleva «los de» (§0): «¿Y qué van a hacer los de {fuera}?» de Roi se escribe así.
1. «¿Y qué van a hacer {fuera}?»
2. «Ya se calmarán.»

### `replica_con_fuera` · B: la réplica a «¿Y qué van a hacer…?» (se sortea con TALK, sin repetir la última)
1. «Ya veremos.»
2. «Si vienen, aquí estamos todos.»
3. «Que hablen los mayores con los suyos.»

### `respuesta_parte` · P1242 C, quien habla es de una de las dos casas, abierto (orden fijo: 1 la pregunta, 2 confianza +1 con su casa, 3 por defecto)
«Ojalá» viene del árabe (guía de habla): va «A ver si se arregla pronto.» (Iria, 20-12-2026).
1. «¿Y cómo lo vais a arreglar?»
2. «A ver si se arregla pronto.»
3. «No me meto.»

### `replica_parte` · C: la réplica a «¿Y cómo lo vais a arreglar?» (se sortea con TALK, sin repetir la última)
1. «Que pongan ellos lo que es justo.»
2. «Que vengan los mayores y lo digan.»
3. «Con tiempo. Ahora están todos calientes.»

### `respuesta_tu_casa` · P1242 D, tu casa es una de las dos y habla un tercero, abierto (orden fijo: 1 la pregunta, que deja su lado en `sabes`; 2 por defecto)
1. «¿Y tú de parte de quién estás?»
2. «Ya lo arreglaremos nosotros.»

### `replica_tu_lado` · D: la réplica a «¿Y tú de parte de quién estás?», según su lado (orden fijo: 1 de ninguna, 2 con tu casa, 3 con la otra)
1. «De ninguno; eso es cosa vuestra.»
2. «Con los vuestros, ya lo sabes.»
3. «Con los otros. No te lo voy a esconder.»

### Pasadas desde §23 (10g, P1464; Antía, 24-12-2026)

El texto es el de Iria en §23, sin cambios; lo de entre paréntesis son notas. La frase de los de fuera de `replica_robo_ahora` va como su 6.ª (Iria lo dejó a elegir).

### `respuesta_robo_casa` · P1464: las dos respuestas de 10g por paso (orden fijo de 6: 1–2 el paso 1, 3–4 los pasos 2 y 3, 5–6 los pasos 4 y 5; en cada par, 1 la pregunta y 2 por defecto, de compañía)
1. «¿Se sabe quién fue?»
2. «A ver cómo acaba.»
3. «¿Y ahora qué?»
4. «A ver cómo acaba.»
5. «¿Se supo quién fue?»
6. «Así son las cosas.»

### `replica_robo_sabe` · réplica a «¿Se sabe quién fue?» y «¿Se supo quién fue?» (orden fijo de 7: 1–3 si el castro lo sabe, `talk_closed`; 4–7 si no; 5 solo en el paso 1 y 7 solo en los pasos 4 y 5; se sortea con TALK, sin repetir la última)
1. «Sí: {fuera}.»
2. «Fueron {fuera}.»
3. «{fuera}. Ya nadie lo duda.»
4. «No.»
5. «Todavía no.»
6. «No se sabe.»
7. «No se supo.»

### `replica_robo_ahora` · réplica a «¿Y ahora qué?» (pasos 2 y 3; orden fijo de 6: 4 si quien habla no es de la casa, 5 si lo es, 6 con los de fuera de la comarca en lugar de la 1 y la 2; se sortea, sin repetir la última)
1. «Pedirles cuentas.»
2. «A ver qué dicen ellos.»
3. «Eso no se queda así.»
4. «Lo hablarán con los parientes.»
5. «Lo hablaremos con los parientes.»
6. «Por medio de quien trata con ellos. Y puede quedar en nada.»

### `respuesta_robo_quedado` · P1477: la respuesta 1 de los pasos 1, 4, 5 y 6 cuando el castro ya sabe quién fue (`talk_closed`); tamaño fijo 1
1. «¿Y en qué ha quedado?»

### `replica_robo_quedado` · P1477: réplica según el estado del caso, el mismo de `case_state_words` (orden fijo de 16; entre paréntesis, el estado; «casa» es la frase de quien habla siendo de la casa robada)
1. «Se lo están reclamando.» (la reclamación sigue)
2. «Se lo estamos reclamando.» (la reclamación sigue; casa)
3. «Lo reclaman por medio de quien trata con ellos. Puede quedar en nada.» (los de fuera)
4. «Lo reclamamos por medio de quien trata con ellos. Puede quedar en nada.» (los de fuera; casa)
5. «Devolvieron {lo}.» (arreglo o recuperado)
6. «Devolvieron {lo}; lo demás, se lo siguen reclamando.» (parte, y sigue)
7. «Devolvieron {lo}; lo demás, se lo seguimos reclamando.» (parte, y sigue; casa)
8. «Devolvieron {lo}, pero sin reconocer nada.» (cedido)
9. «Dieron algo a cambio.» (compensación)
10. «Hubo golpes, y el ganado no volvió.» (pelea sin nada vuelto)
11. «En nada. Se dejó estar.» (se apaga)
12. «Juraron que no fueron ellos, y ahí quedó.» (juramento)
13. «En nada. Con ellos ya no hay trato.» (ruptura o apartar)
14. «En nada: lo dan por perdido.» (dado por perdido)
15. «Soltaron el ganado y volvió a casa.» (soltaron y los cogieron)
16. «En nada: lo damos por perdido.» (dado por perdido; casa)

### Pasadas desde §20 (E2d parte 4, la ayuda entre parientes en Una vida; Antía, 22-12-2026)

El texto es el de Iria en §20, sin cambios; las notas siguen siendo notas. Huecos: `{cosa}`, `{cantidad}`, `{estacion}` y `{cabeza}` (tabla de §20).

### `pide_grano` · un pariente pide a tu casa algo de grano (charla que corta; se sortea con TALK, sin repetir la última)
Lo dice alguien de la casa que pide, a tu persona (que encabeza la casa o es pareja de quien la encabeza). La primera es la de §16.6.
1. «No nos llega hasta la siega. ¿Nos dejáis algo de {cosa}? Os lo devolvemos después de segar.»
2. «Vengo a pediros algo de {cosa}. Con {cantidad} llegaríamos a la siega, y luego os lo devolvemos.»
3. «Me cuesta pedirlo, pero no nos llega. ¿Podéis dejarnos {cantidad} de {cosa} hasta la siega?»
4. «En casa se nos acaba el {cosa}. Si nos dejáis algo, os lo devolvemos en cuanto seguemos.»
5. «¿Nos dejáis {cantidad} de {cosa}? Lo devolvemos todo después de segar.» (*callada*)
6. «¿A quién voy a pedir, si no a vosotros? No nos llega hasta la siega: ¿nos dejáis algo de {cosa}?» (*habladora*)

Nota para Antía: la 4 dice «el {cosa}» y no casa con «habas»; con habas, «se nos acaban las habas». Si es más sencillo, que la 4 no salga con habas.

### `pide_simiente` · un pariente pide simiente (la causa «simiente», P1067, P1277; se sortea)
`{cosa}` es el cultivo que va a sembrar.
1. «No nos queda {cosa} para sembrar. ¿Nos dejáis algo? Os lo devolvemos de lo que cojamos.»
2. «Nos falta simiente de {cosa}. Si nos dejáis un poco, después de la siega os lo devolvemos.»
3. «¿Tenéis {cosa} de sobra para sembrar? A nosotros no nos llega.»
4. «Para sembrar nos falta {cosa}. Lo devolvemos de la cosecha.» (*callada*)

### `respuesta_pide` · las tres respuestas a `pide_grano` y `pide_simiente` (orden 905; orden fijo: 1 lo que piden, 2 la mitad, 3 no podemos)
Las de §16.6, con un retoque en la 1 para que valga también para la simiente. Cuál es la de por defecto lo dice Roi (yo pondría la 2: no deja a nadie sin nada y no compromete lo vuestro).
1. «Sí, os dejamos lo que pedís.»
2. «Os podemos dejar la mitad.»
3. «No podemos: no nos sobra.»

### `replica_pide_si` · tras la respuesta 1 (se sortea, sin repetir la última)
1. «No lo olvidaremos.»
2. «Después de segar lo tendréis, todo.»
3. «Sabía que podía venir a vosotros.»
4. «Gracias. Nos quitáis un peso de encima.»

### `replica_pide_mitad` · tras la respuesta 2 (se sortea, sin repetir la última)
1. «Algo es algo. Gracias.»
2. «Con eso tiramos un tiempo.»
3. «Lo que sea, se agradece.»
4. «Bien. El resto lo buscaremos en otra casa.»

### `replica_pide_no` · tras la respuesta 3 (se sortea, sin repetir la última; una de cada tres, nada: se va)
La 4 deja oír la reciprocidad de §16.6 (esa casa te dirá que no durante un año) sin decir cifras ni plazos.
1. «Ya. Lo entiendo.»
2. «Probaremos en otra casa.»
3. «Ya.» (*callada*)
4. «Está bien. Ya se verá cuando seáis vosotros los que pidáis.» (*audaz*)

### `pide_no_encabezas` · la petición la oyes, pero decide {cabeza} (orden fijo: 1 dar, 2 no dar, 3 por defecto)
§16.6 tenía «Dales algo.» y «No les des.». Las cambio: dichas por una hija o un hijo a su padre suenan a orden; así valen para cualquiera de la casa y siguen siendo un consejo (×1,3 o ×0,7 en el sí de quien encabeza).
1. «{cabeza}, yo les dejaría algo.»
2. «{cabeza}, yo no les daría.»
3. «(No dices nada.)» (no es texto de tu persona, como en 15.2)

### `te_dan` · las respuestas cuando tu casa pide (orden 903; orden fijo: 1 sí, 2 menos, 3 no, 4 no porque tu casa les negó)
Lo dice alguien de la casa a la que pides. La 4 es la reciprocidad de §16.6 («se negó», guardado en la deuda).
1. «Sí. Ya nos lo devolveréis después de segar.»
2. «Todo no podemos. Os dejamos la mitad.»
3. «No podemos: no nos sobra.»
4. «Cuando os pedimos nosotros, no hubo nada. Ahora tampoco hay.»

Si tu persona no encabeza su casa, la línea de 903 es de la voz del juego, no de tu persona: «Se lo dices a {cabeza}.»

### `devuelven` · te devuelven lo prestado (suceso 92, todo; se sortea, sin repetir la última)
Lo dice alguien de la casa que debía, a tu persona. Sin cifras: «lo que nos dejasteis».
1. «Aquí tenéis lo que nos dejasteis en {estacion}. Todo.»
2. «Ya hemos segado. Os traemos lo que nos dejasteis.»
3. «Lo de {estacion}: aquí está, todo.»
4. «Os devolvemos lo que nos disteis. Sin vosotros no habríamos llegado.»
5. «Lo que os debíamos. Ya estamos en paz.» (*callada*)
6. «Os lo dijimos: después de segar. Aquí está, y gracias otra vez.» (*habladora*)

### `devuelven_parte` · devuelven una parte (suceso 92 sin «todo»; se sortea)
Solo si Antía quiere enseñar las devoluciones a trozos en Una vida (el parte no las cuenta).
1. «Os traemos una parte de lo que nos dejasteis. Lo demás, en cuanto podamos.»
2. «Todo no podemos todavía. Esto, de momento.»
3. «Aquí tenéis {cantidad}. Lo que falta, más adelante.»

### `gracias_devuelto` · las gracias al devolver (línea de compañía tras `devuelven`; se sortea; una de cada dos, nada)
1. «Cuando os haga falta a vosotros, aquí estamos.»
2. «Esto no se olvida.»
3. «Nos sacasteis de un mal paso.»
4. «Gracias otra vez.» (*callada*)

### `devolver_ya` · tu persona devuelve antes de tiempo (orden 904; una sola, la de §16.6)
1. «Os devolvemos lo de {estacion}.»

### `replica_devolver_ya` · lo que contesta la casa que dio (se sortea, sin repetir la última)
1. «No corría prisa, pero se agradece.»
2. «Habéis cumplido.»
3. «Así da gusto tratar con vosotros.»
4. «Bien.» (*callada*)

### `perdonar` · tu persona perdona lo que no pueden devolver (orden 906; una sola, la de §16.6)
1. «Lo que nos debéis, dejadlo: ya está.»

### `replica_perdonar` · lo que contesta la casa perdonada (se sortea, sin repetir la última)
1. «No sabemos cómo agradecéroslo.»
2. «Esto no se olvida.»
3. «Si algún día os falta, aquí estaremos.»
4. «…Gracias.» (*callada*)

### `te_perdonan` · a tu casa le perdonan lo que debía (suceso 94 «no pudo», 902 o 906 de otra casa; se sortea)
Lo dice alguien de la casa que dio. Nada de lástima ni de reproche.
1. «Lo que os dejamos, dejadlo estar. Bastante tenéis.»
2. «De lo de {estacion}, ya no se habla más.»
3. «No nos debéis nada. Ya está.»
4. «Lo que os dimos, dado está.» (*callada*)

### El pleito por lo prestado (P1268: el origen «deuda» de la causa 2)
Sustituyen a los textos del tema 10 (§13) cuando el conflicto viene de lo prestado y no devuelto (P1073); mientras no estén, valen los genéricos, nunca los de turnos. `{los_de}` es la casa que prestó (se queja) y `{los_de2}`, la que debe, como en §13; «los nuestros» y «los tuyos» y el plural, igual. Para `{por_que}`, el valor nuevo «por lo que les prestaron y no han devuelto». Ninguna dice «deuda», «pleito», «juicio» ni «multa». [R: la reclamación entre casas y la mediación, biblia `cooperacion-y-conflicto.md` §5.3 y §9.4–§9.6, como el resto del tema 10]

### `deuda_10a` · abierto (52 con origen «deuda»; se sortea con los genéricos 10a-1 a 10a-4, que ya llevan `{por_que}`)
1. «{los_de} les dieron de comer a {los_de2} cuando no tenían, y ahora que tienen no devuelven nada.»
2. «Lo que {los_de} les prestaron a {los_de2} no ha vuelto. Y en casa de {los_de2} hay grano.»
3. «{los_de} ya les han ido a pedir lo suyo a {los_de2}. No ha sido una visita tranquila.»

### `deuda_10b` · arreglado (54; P1267: se paga lo que se debía; orden fijo: 1 pagado todo, 2 pagado en parte y lo demás perdido, 3 perdón de quien dio)
1. «{los_de2} les han devuelto a {los_de} lo que les debían, y en paz.»
2. «{los_de2} han devuelto lo que tenían, y {los_de} han dejado estar lo demás.»
3. «Al final, {los_de} les han perdonado a {los_de2} lo que les debían.»

### `deuda_10c` · sin arreglo (54 con se apaga, juramento o ruptura; se sortea con los genéricos 10c-1 a 10c-4)
1. «Lo que {los_de2} les deben a {los_de} sigue sin volver. Y ya nadie lo pide.»
2. «{los_de2} dicen que no les queda nada. {los_de} no se lo creen.»
3. «Por un poco de grano, {los_de} y {los_de2} ya no se hablan.» (*ruptura*)

### `deuda_10d` · a golpes (P727; sin heridas, sangre ni quién pegó a quién; se sortea con los genéricos 10d-2 a 10d-4)
1. «{los_de} fueron a por lo suyo a casa de {los_de2}, y acabaron a golpes.»
2. «Por lo que les prestaron, {los_de} y {los_de2} llegaron a las manos. Por comida, entre parientes.»

### `replica_cerrado_como_deuda` · la réplica a «¿Y cómo quedó la cosa?» cuando el origen es lo prestado (sustituye a `replica_cerrado_como`; orden fijo como `deuda_10b`)
«Dieron una res y en paz» no casa: con P1267 lo que se paga es lo que se debía, no una compensación.
1. «Devolvieron lo que debían, y en paz.»
2. «Devolvieron lo que tenían. Lo demás se dejó.»
3. «Los otros lo dejaron estar. Mejor así.»

## 15. Tras la QA 2 de M2 (`conversacion.md` §12.13; Iria, 19-12-2026)

Las respuestas de P971, P973 y Q2-3 van en su tema (1, 2, 3 y 4, «Respuestas del jugador»); las plantillas 4d, 4e y 4f ganan la marca `de_la_casa` y textos «ajena», y 2a dos textos sin detalle de testigo. Aquí va lo que no es de una plantilla. **Nada de esta sección lo lee aún el generador:** cuando Antía lo programe, pasa a §14 (claves nuevas en `RHYTHM_KEYS`) o al script.

### 15.1 Q2-12 · qué textos caben tras una entrada de oídas

Dos marcas por texto (no son condiciones de la lista de §12, sino marcas como `primera_vez`; nombres propuestos para Antía):
- **`testigo`**: el texto lleva un detalle que solo tiene quien lo vio (un gesto, un sonido, «lo vi», «mira la cara que trae»), una pregunta o una llamada a quien escucha («¿Te has enterado?», «Mira lo que vi»), o habla en primera persona de la casa. **Solo con grado `lo_vio`**: nunca tras `velada_entrada` ni con grado `se_dice` de día.
- **`oidas`**: el texto ya dice que es de oídas («Dicen que…», «Por lo visto…», «…, dicen»). **Nunca tras `velada_entrada`** («Por ahí andan diciendo que… Dicen que…» repite); de día, con cualquier grado, como ahora (que alguien que lo vio diga «dicen» es raro, pero no falso; si Roi quiere, solo con `se_dice`).
- Lo que no lleva ninguna de las dos admite la entrada de oídas.

| Plantilla | `testigo` | `oidas` | Admiten la entrada de oídas |
|---|---|---|---|
| 2a `fiebre` | 1, 2, 3, 4 (el caso de la QA), 5 | — | 6, 7, 8, 9 |
| 2b `en_cama` | 3, 4 | — | 1, 2, 5, 6, 7 |
| 2c `hambre_casa_otra` | 2, 4 | — | 1 (las dos partes), 3, 5, 6, 7, 8 |
| 2d `hambre_casa_propia` | todas (habla su casa: nunca es de oídas) | — | ninguna |
| 2e `hambre_persona` | 2, 3 | — | 1, 4, 5, 6 |
| 2f `agotamiento` | 1, 2, 5 | — | 3, 4, 6 |
| 3a `nacimiento` | 3, 7 | — | 1, 2, 4, 5, 6 |
| 3b `union` | — | — | todas, con la coletilla |
| 3c `muerte` | 1, 3 | — | 2, 4, 5, 6, 7, 8 |
| 3d `muerte_criatura` | 6 | — | 1, 2, 3, 4, 5, 7 |
| 4a `obra_tarea_hecha` | 1, 2, 3, 5, 6 (de la casa), 7, 8, 9 (echó una mano) | 12 | 4, 10, 11 |
| 4b `obra_dano` | 1, 2, 3 (de la casa) | 9 | 4, 5, 6, 7, 8 |
| 4c `obra_gotea` | 1, 2 (de la casa), 5 | 9 | 3, 4, 6, 7, 8 |
| 4d `obra_sin_techo` | 1, 4 (de la casa) | 10 | 2, 3, 5, 6, 7, 8, 9 |
| 4e `obra_postes` | 1, 4, 6 (de la casa), 2 | 10 | 3, 5, 7, 8, 9 |
| 4f `casa_bajo_techo` | 1, 2, 3, 7, 8 (de la casa) | 12 | 4, 5, 6, 9, 10, 11 |
| 4g `obra_falta_material` | 2, 4 (de la casa), 7, 8 (echó una mano) | — | 1, 3, 5, 6, 9 |
| 6a `encargo_visto` | 1, 2, 3, 5, 6, 8 | — | 4, 7 |
| 6b `zona_resiente` | — | — | todas, también las de tipo |
| 8a `chisme_habilidad` | 2 | 1, 6 | 3, 4, 5, 7, 8 |
| 8b `chisme_contagio` | — | 1, 2, 3, 5, 6, 8 | 4, 7 |
| 8c `chisme_simiente` | — | 2, 5, 6 | 1, 3, 4 |
| 8d `chisme_agotamiento` | 6 | 2, 3 | 1, 4, 5 |
| 8e `chisme_no_obra` | 4 («¿Sabías que…?») | 6 | 1, 2, 3, 5 |
| 8f `chisme_no_encargo` | — | 1, 5 | 2, 3, 4, 6 |
| 10g `robo_casa_nuestra` | 1, 2, 3, 5, 8, 9, 13, 14, 16, 18, 19, 21, 23, 24, 25, 29, 30, 33 | — | 4, 6, 7, 10, 11, 12, 15, 17, 20, 22, 26, 27, 28, 31, 32 |

- 6a: `{visto}` es siempre lo que alguien vio; tras «Por ahí andan diciendo que…» quedan solo la 4 y la 7, que no dicen quién lo vio. Si el tema 6 de oídas le parece poco a Roi, mejor que no entre en la velada de oídas (sí en la de tu casa, P973, que es «lo vio»).
- Lo que ya lleva condición (`de_la_casa`, `echo_una_mano`) nunca es de oídas: la marca `testigo` en ellas no cambia nada; la pongo para que la tabla se lea sola.

### 15.2 P972 · las tres respuestas a la petición de comida

Ninguna promete grano. La petición es la del núcleo («Nos queda poca comida. ¿Podéis darnos algo?»).
1. «Lo hablaré en casa.» → **sabes** y la noticia va a tu casa; confianza +1 con esa casa. Réplica: «Te lo agradezco.» · «Con eso me basta.» · «Que no se te olvide.»
2. «Nosotros también vamos justos.» → nada (confianza −1 si tu casa va bien, P972). Réplica: «Ya. Mal año para todos.» · «Ya lo sé.» · «Ya.» (*callada*)
3. Por defecto, callar. En la lista: «(No dices nada.)»; no es texto de tu persona. Réplica: «Ya veo.» · «Bueno. Lo entiendo.» · y, una de cada tres, nada (se va).
- La réplica de la 2 no delata si mientes: quien pide no sabe lo que hay en tus cestos. Si Roi quiere que se note, haría falta una condición nueva **`tu_comida_va_bien`** (el semáforo de §13.1 con la casa de tu persona, no la de quien habla) y la réplica «Pues no lo parece.»; no la pido ahora.

### 15.3 P973 · la velada de lo de tu casa

Claves nuevas de ritmo (propuestas): `velada_casa_obra`. Quien habla es de tu casa, estuvo en la obra y tu persona no; grado «lo vio». Va delante de los textos `de_la_casa` de **4a y 4g** («Ya hemos terminado {parte}…»).
1. «Hoy he estado en la obra.»
2. «Hoy he echado el día en la obra.»
3. «Vengo de la obra. Ya te cuento.»
- **Tema 6:** sin entrada. Los textos de 6a ya llevan la suya y son de quien lo vio («Vengo de {lugar}.», «Te cuento lo que he visto hoy.», «Lo vi con mis propios ojos.»); con una entrada delante se repetiría. «Arriba, en el monte» no lo pongo: `{lugar}` ya dice dónde, y no todo encargo es monte.
- **4b–4f de tu casa (@Roi):** el temporal que se lleva la cubierta, la gotera, los postes o dormir bajo techo los vive quien duerme en la casa; tu persona no puede «no haberlos visto». Propongo que P973 cuente de tu casa solo **4a y 4g** (lo que se hizo o faltó en la obra una franja en que tu persona estaba en otro sitio). Si no, hacen falta otras entradas («¿No te has dado cuenta? …»), que no recomiendo.

### 15.4 P976 · la línea del alba y su pista

`{a_donde}` es hueco nuevo (a dónde dijiste que irías, con preposición: «a ver a Condisa», «a la obra de los de Adronus», «a {lugar} a por {material}», «a por leña»); `{orden}`, la actividad que escribe el jugador («acarrear»). Uso `{a_donde}` y no «le dijiste a {persona}» porque con P971 el compromiso es con la casa del hecho, no con quien te lo contó: «le dijiste a Veroblius que irías» y «Vas con Veroblius» serían falsos si a quien vas a ver es Condisa.
Sustituyen a las dos de `aviso_alba` (§14) cuando Antía tenga los huecos (hecho el 19-12-2026: en §14 como `aviso_alba_p976`, `aviso_alba_cambio` y `pista_alba`; `aviso_alba` queda sin uso).

`aviso_alba` (P976):
1. «Hoy te toca {tarea}, pero dijiste que irías {a_donde}.»
2. «Hoy te toca {tarea}, pero dijiste que te quedarías con {nino}.» (*compromiso de 9a, cuidar*)

`aviso_alba_cambio` (P966, la tarea de tu casa ya no es la avisada):
1. «Al final hoy te toca {tarea}, y dijiste que irías {a_donde}.»
2. «Al final hoy te toca {tarea}, y dijiste que te quedarías con {nino}.» (*cuidar*)

`pista_alba` (en gris, debajo de las dos; es del texto, no de tu persona):
1. «(Vas {a_donde}. Para quedarte: hacer {orden}.)»
2. «(Te quedas con {nino}. Para ir a lo tuyo: hacer {orden}.)» (*cuidar*)
- La 1 y la 2 de cada clave se eligen por el tipo de compromiso (como `R("os_ayudo")` en el script), no con condición de §12.

### 15.5 P978 · dos vivos con el mismo nombre

**Confirmo la filiación, pero como primera forma, y corrijo la de la casa.**
- **Filiación por el padre: «Comea, la hija de Arquius»** (masculino: «Adronus, el hijo de Camalus»). [CONSENSO sobre el texto] la epigrafía del Noroeste distingue a las personas por el nombre y el **nombre del padre** (*Camali f.*), y las filiaciones maternas son raras excepciones (`pueblos-y-onomastica.md` §4.2; `parentesco-y-parejas.md` §2.4, Gallego Franco 2024: 45–47). [RECONSTRUCCIÓN] que así se dijera de palabra en el castro: la epigrafía es de época romana y formal, pero es lo único escrito y la forma más neutra. Vale con el padre vivo o muerto (la inscripción no distingue).
- **«La de Toutonus» no:** en el castellano del campo «la de Fulano» se entiende como **su mujer** (o su hija), y confundiría si Toutonus es su suegro o su cuñado. La forma por la casa es **«Comea, la de casa de Toutonus»** («el de casa de…»). [RECONSTRUCCIÓN, analogía] nombrar por la casa es costumbre del campo gallego moderno; para el Hierro, no hay dato.
- **Orden:** 1) si es pariente de tu persona, el parentesco («tu prima Comea», como `{pariente}`), que ya distingue; 2) la filiación, si el padre está en el registro y los dos padres no se llaman igual; 3) la casa, si es otra que la de la otra Comea; 4) como último recurso, la edad: «Comea, la mayor» / «Comea, la joven» (sin más dato; [RECONSTRUCCIÓN]).
- Solo cuando hay ambigüedad, como dice Roi; nunca el número en lo que se dice (el número, solo en `--pruebas` y la cabecera).

## 16. Lo que dejo para Antía (§12.13)

1. **No regenero `charla.json`:** cambian condiciones de textos que ya existían (`de_la_casa` en 4d-1, 4d-4, 4e-1, 4e-4, 4e-6, 4f-1 a 4f-3, 4f-7 y 4f-8; textos nuevos con `ajena` y `ajena_de_oidas` en 4d–4f y sin condición en 2a). Todas son condiciones que ya están en la lista; no hay ninguna nueva de §12. El script lo lee sin cambios (comprobado).
2. **Marcas nuevas** `testigo` y `oidas` (§15.1): por texto, como `primera_vez`; habría que escribirlas en el banco con una nota que el script entienda (propongo `(*testigo*)` y `(*oidas*)` junto a la condición, como «si: primera_vez») y en el validador. No las he puesto en las líneas para no romper el script.
3. **Claves de ritmo nuevas** (§15.3, §15.4): `velada_casa_obra`, `aviso_alba_cambio`, `pista_alba`; huecos nuevos `{a_donde}` y `{orden}`.
4. Respuestas nuevas por quien habla (P971), la petición de comida (P972), «¿Llegaremos a la siega?» (Q2-3) y las de tu casa (P973): en el banco, en cada tema; las respuestas las escribe el script (`TOPICS`), no las lee del banco.
5. «Mañana iré a veros» cuando quien habla es de la casa del hecho (tema 3, respuesta 2).

## 17. Las visitas y la obra de otra casa (`conversacion.md` §12.14; P1046–P1051; Iria, 19-12-2026)

Mismas reglas de §0. **Pasadas a §14 por Antía (19-12-2026)** con estas mismas claves; el generador lee las de §14 (si se cambia una, cambiarla allí). Las líneas de plan, llegada, en balde y obra son **voz del juego** (§1 de la guía): no las dice nadie del castro. Las gracias, sí. Certeza en `conversacion.md` §12.14, al final.

### `visita_plan` · la línea del plan del día (P1050)
1. «Velada: a casa de {los_de}, a ver a {persona}.»
2. «Velada: a casa de {persona}, a ver{lo|la}.» (*si `{persona}` es la cabeza de esa casa*)
3. «Velada: a casa de {los_de}.» (*si se dijo para la casa: «Iré a verlos», «Pasaré por su casa»*)

### `visita_llegada` · al llegar, quién hay (P1050)
1. «{persona} está en la cama.» (*en cama*)
2. «{persona} está junto al fuego.»
3. «{los_de} están junto al fuego.» (*si se dijo para la casa*)

### `visita_donde` · `{donde}`, dónde está la visitada (P1050; por la actividad de su plan en la velada y, si no la hay, por el lugar)
| Actividad o lugar | `{donde}` |
|---|---|
| `vigilar_noche` | «está de vigía» |
| `perseguir` o lugar `fuera` | «ha salido del castro» |
| `reunirse` en `croa`, día de fiesta | «está en {fiesta}» |
| `reunirse` en `croa`, día de asamblea | «está donde se juntan las casas» |
| lugar `croa` (lo demás) | «anda por el castro» |
| lugar `campos` | «sigue en el campo» |
| lugar `pasto_monte` | «sigue en el monte» |
| lugar `bosque` | «sigue en el bosque» |
| lugar `rio_fuente` | «ha bajado al agua» |
| lugar `barrero` | «sigue en el barrero» |

Nunca «la croa»: es palabra de arqueólogo (§12.14).

### `visita_balde` · no está (P1048, P1050)
1. «{persona} no está: {donde}.»
2. «{persona} no está: {donde}. Te sientas con {los_de}.» (*si queda alguien de su casa*)
3. «En casa de {los_de} no hay nadie. Vuelves a casa.» (*si se dijo para la casa y no hay nadie*)
4. «Vuelves a casa.» (*tras la 1, si no queda nadie*)

### `gracias_visita` · las gracias en la misma velada (P1049; sustituyen a las de `gracias` para la visita)
1. «Bien hiciste en venir.»
2. «Me alegra que vengas.»
3. «Se agradece la visita.»
4. «Gracias por venir a verme.» (*la visitada, si está en cama*)
5. «Siéntate, que hay sitio junto al fuego.» (*callada: lo agradece sin decirlo*)

### `gracias_luto` · las gracias en una casa de luto (muerte de alguien de esa casa en la vigencia de 3c o 3d)
1. «Gracias por venir.»
2. «Siéntate con nosotros.»
3. «Bien hiciste en venir.»
- Ninguna nombra al muerto ni habla del entierro, del llanto ni de ofrendas: el ritual funerario castreño no se conoce (§0). Sin «me alegra».

### `obra_sin_tarea` · «Mañana iré a echarles una mano» y no hay en qué (P1051)
1. «En la obra de {los_de} no hay en qué ayudar: {motivo_obra}.»
2. «Vuelves a lo tuyo.» (*detrás de la 1*)

`{motivo_obra}`:
| Motivo | Texto |
|---|---|
| falta material del montón | «no hay {material}» |
| obra acabada | «ya la han acabado» |
| hay tareas, ninguna a su alcance (nivel) | «lo que queda pide más oficio» |
| parada (otro motivo) | «hoy no se trabaja en ella» |

## 18. Revisión de las visitas y P971–P978 en el texto (rama `claude/vida-visitas`, 2426026; Iria, 19-12-2026)

**Veredicto: apta con cambios. Sin veto:** no hay anacronismos ni palabras de otra época; lo que falla es concordancia y algún hueco mal rellenado. Revisado leyendo `visit_text.cpp`, el diff de `talk_text.cpp` y `person_mode.cpp`, y jugando `visita.txt` (la prueba `texto_visita` pasa). Lo marcado **(banco, hecho)** ya está cambiado en este archivo y llega a `charla.json` al regenerar; el resto es para Antía (texto actual → propuesta).

### 18.1 Las cinco preguntas de Antía

1. **Variante de `cumplido` para la visita: sí.** Clave nueva `cumplido_visita` (orden fijo: 1 a ver a alguien, 2 para la casa), con `{persona}` por `said_name` de la visitada:
   1. «Has ido a ver a {persona}, como dijiste.»
   2. «Has ido a casa de {los_de}, como dijiste.»
   La de siempre («Has cumplido lo que le dijiste a {persona}.», con quien te lo contó, P971) queda para los demás compromisos. Una visita en balde no lleva ninguna (no se ha cumplido ni roto). No la pongo en §14 para no romper el generador con una clave que aún no está en `RHYTHM_KEYS`: pásala tú.
2. **`{nino}` como «la criatura de los de X»: vale.** «Criatura» no dice sexo ni edad y en castellano de España es el niño pequeño; «de los de X» es habla de pueblo. Lo ideal (si es barato) es guardar en el compromiso el id del niño de 9a y decir su nombre, como en la petición («te quedarías con Adronus»); no lo pido para esta entrega.
3. **«Te toca los pequeños» no concuerda, y `cuidar` no siempre es de niños** (en `actividades.json`, cuidar es también de enfermos y ancianos; ADR 0049 pone a alguien a `cuidar` a quien está en cama). En la tabla de faenas (`chore_words`, `talk_text.cpp`):
   - `cuidar` y `cuidado_de_los_ninos`: «los pequeños» → **«el cuidado de los pequeños»** si la casa tiene menores de `work_age`; **«el cuidado del enfermo»/«de la enferma»** si alguien de la casa está en cama (esto primero); si no, **«el cuidado de la casa»**. Todas masculinas y en singular: «Hoy te toca el cuidado de los pequeños», «(dejarás el cuidado de los pequeños)», `{la}` = «lo»; las 1 y 2 de `reproche_motivo` (solo femeninas) quedan fuera, como debe.
   - `reunirse` y `descansar`: **no son faena**, nadie cuenta contigo para ellas. Sin «(dejarás …)», sin línea del alba ni pista. Hoy sale «Al final hoy te toca lo tuyo, y dijiste que irías a casa de los de Vecius.» y «Mañana os echo una mano (dejarás lo tuyo)» el día de la asamblea (`texto_visita`, cargada). Propuesta: que `promise_leaves` dé `kNone` para las dos (así tampoco corta el tiempo con P966, «tu casa cuenta hoy contigo para otra cosa», que es falso). Eso toca al núcleo y a lo que nota el jugador: **@Roi**, decídelo; si no, que el texto al menos calle las líneas.
   - «lo tuyo» queda para las faenas sin nombre que sí son de la casa.
4. **Réplicas del tema 4 en tercera persona: la idea vale, pero «Les falta {falta}» y «Falta {falta}» no concuerdan** con `{falta}` en plural («las paredes», «los postes»). En `tools/charla_desde_frases.py` (`rep("obra_a_medias", …)`), y como textos `ajena` en lugar del reemplazo de cadenas de `talk_reply`:
   - «Falta {falta} y algo más.» → **«Estamos con {falta}, y aún hay más.»**
   - (ajena) «Les falta {falta} y algo más.» → **«Están con {falta}, y aún hay más.»**
   - (ajena) «Casi todo. Acabamos de empezar.» → «Casi todo. Acaban de empezar.» (bien).
   - Que la réplica use el mismo papel que la respuesta (`role` de `talk_answer_words`: de la casa del hecho o no), no solo `ajena`: en la velada de alguien de otra casa preguntas «¿Cuánto les falta?» y hoy la réplica puede salir en primera persona.
   - **(banco, hecho)** El mismo fallo de número en otras frases con `{falta}`: 4a-2 «Ahora toca {falta}.» → «Ahora vamos con {falta}.»; 4a-6 «nos queda {falta}» → «ahora vamos con {falta}»; 4a-8 «Les queda {falta}.» → «Ahora van con {falta}.»; 4a-11 «les queda {falta}» → «ahora van con {falta}»; 4f-4 «Aún falta {falta}, pero…» → «Aún hay que hacer {falta}, pero…»; 9b-5 «nos toca {falta}» → «nos ponemos con {falta}»; 9b-6 «{falta} sale antes» → «acabamos antes con {falta}». En el guion salía «Ahora toca lo último», que pasaba, pero con «las paredes» no.
5. **«Boutius, el mayor, está junto al fuego.»: bien.** Es una aposición explicativa y va entre comas; quitar la de cierre ante punto, dos puntos, coma o comilla (`tidy_commas`) es lo correcto. Con «y» detrás («Comea, la hija de Arquius, y Reburrus») también es correcto.

### 18.2 Las líneas nuevas de `visit_text.cpp` y el resto

| Dónde | Texto actual | Propuesta | Gravedad |
|---|---|---|---|
| `work_no_task_lines`, `{material}` | «…no hay en qué ayudar: falta barro (xabre y tierra de los agujeros).» (el nombre de `construccion.json` entero) | **(banco, hecho)** `motivo_obra` 1 «falta {material}» → «no hay {material}» (con «varas» o «postes», «falta» no concuerda). En el código, el nombre hasta el paréntesis: «no hay barro». | media |
| `where_of` | `reunirse` en la croa un día que no es de asamblea → «está en {fiesta}» | Solo si hoy hay fiesta en el calendario; si no, la 5, «anda por el castro». Hoy la croa en la velada solo sale en fiestas y asambleas (peso 0), pero si mañana entra otra reunión (P1048…) diría «fiesta» sin haberla. | baja |
| `visit_evening_lines`, `{fiesta}` | «está en la fiesta» | El nombre reconstruido del calendario, como manda el hueco (§0: «la fiesta de la siega»); «la fiesta» solo si no lo hay. | baja |
| `los_de` sin cabeza | «a casa de los de otra casa» | «a otra casa» (frase entera de reserva, no «los de» + «otra casa»). | baja |
| `food_answer_command`, réplica | «Burnus: «…»» con `plain_name` | `said_name` (P978), como en el resto de líneas nuevas. | baja |
| `dawn_lines`, `{a_donde}` | «irías a ayudar a segar a los de X», «a por una carga del montón para los de X», «a llevar leña a los de X», «donde dijiste» | **Bien**: son voz del juego y dicen a dónde, no con quién (§15.4). | — |
| `visit_thanks_words` | luto si hay un hecho `kDeath` de esa casa en los hechos vivos | **Bien**; las de `gracias_luto` no nombran al muerto (§17). | — |
| `talk_words`, velada de oídas (no es de esta rama) | «Se dice por el castro que… Los de Vecius ya han terminado la cubierta.» | Tras «que…» la frase sigue: minúscula, «que… los de Vecius». La mayúscula la pone `sentence_case`/`upper_first` del texto de detrás. | baja |
| `reproche_motivo` 3 tras una visita a un enfermo | «Vereus tendrá su casa. Aquí el otro día por la noche faltaban manos.» | Correcto y humano; solo aviso a @Roi de que suena duro con un enfermo o una casa de luto. Si quiere, sin la 3 cuando el compromiso fue una visita (quedan la 1 y la 2). | baja |

### 18.3 P978, cómo se distingue a dos vivos con el mismo nombre

`said_name` sigue §15.5 en el orden correcto (parentesco, filiación por el padre si los padres no se llaman igual, casa, edad), solo con otro vivo del mismo castro y nunca con el número. La tabla de `kin_word` está bien orientada (comprobada: (1,0) madre, (2,1) tía, (1,2) sobrina, (2,2) prima). Dos retoques:
- **Padre y madre sin nombre** (baja): «tu madre Comea» → **«tu madre»**. Solo hay una; el nombre detrás suena a presentación. Abuelos, tíos, primos y demás, con nombre («tu prima Comea»).
- **«el joven» / «la joven»** (baja): bien para el texto; «el mozo» sería más de pueblo, pero también más de una época concreta. Lo dejo como está.
- La filiación es [CONSENSO sobre el texto] en la epigrafía (nombre + padre); que se dijera así de palabra en el castro es [RECONSTRUCCIÓN] (§15.5). Nada que cambiar.

### 18.4 P1145 (Roi): «Algo podemos dar»

**(banco, hecho)** Tema 2, respuesta 2: con `tu_casa_encabezas`, «Veré qué podemos hacer.» en los dos casos, hable o no alguien de la casa del hecho. El texto está en el script (`R("algo_podemos_dar", …)`, línea 343 de `tools/charla_desde_frases.py`): Antía, cámbialo allí y regenera.

## 19. Tras la QA 3 de M2: el alba que no promete, la visita que se decide al salir y la que viene (`conversacion.md` §12.16; P1164–P1177; Iria, 19-12-2026)

Frases para Antía con el formato de §14: cuando las programe, las pasa a §14 y añade cada clave a `RHYTHM_KEYS` (y a `RHYTHM_FIXED` si dice «orden fijo»); aquí el generador no las lee, para que no falle con claves que aún no conoce. Son voz del juego salvo donde se dice quién habla. Mismas reglas de §0. Huecos ya existentes: `{a_donde}`, `{nino}`, `{orden}`, `{persona}`, `{otra_persona}`, `{los_de}`, `{casa}`, `{motivo_obra}`; nuevo: `{motivo_balde}` (abajo).

*(Las 15 claves de arriba se pasaron a §14 el 19-12-2026, rama `claude/vida-qa3-m2b`; Antía.)*

*(`muerte_criatura_propia`, del tablón de Iria del 20-12-2026, se pasó a §14 el 20-12-2026, rama `claude/vida-p1207-m2b`; Antía.)*

### 19.1 La consulta de P1168: el puerperio y la madre con un lactante

- **40 días de puerperio:** valen como **[RECONSTRUCCIÓN]**, sin ningún dato castreño. No conozco fuente del Hierro del Noroeste sobre el parto ni lo que viene después: lo único que hay en las fuentes clásicas es el tópico de Estrabón III 4, 17 (mujeres que paren en el campo y vuelven al trabajo), que es retórica de «pueblos duros» y no sirve (biblia `salud-medicina-y-curacion.md` §5.3). La analogía es doble:
  - **[CONSENSO] médico de hoy:** el puerperio dura unas seis semanas (lo que tarda el útero en volver a su tamaño y en cesar el sangrado). Es biología, válida para cualquier época;
  - **[RECONSTRUCCIÓN] etnográfica:** un reposo con nombre propio tras el parto, de unos cuarenta días, se encuentra en muchas sociedades campesinas, también en el norte peninsular (la *corentena* gallega, que se cierra con la purificación en la iglesia: ver abajo). Dennis et al. (2007, *Women's Health* 3(4): 487–502; 51 estudios de más de 20 países) concluyen que todas las culturas estudiadas tienen un periodo de reposo, una dieta y la ayuda de la familia [SIN VERIFICAR el texto completo, solo el resumen por buscador; la duración por cultura no la he leído]. Lo apunto para el PC (`tareas-pc.md` §4, punto 22).
  - **Revisión del 26-12-2026 con las lecturas del PC** (`../informes/pc-fuentes-2026-12-26-b.md`, punto 22):
    - **[CONSENSO] sobre el texto:** González López (2020, *Investigaciones Históricas* 40: 295–314, leído por pasajes): en el Lugo rural de los ss. XVII–XIX, a los **cuarenta días** la madre iba a la iglesia a purificarse, y hasta entonces no entraba en ella ni iba al bautizo. **El número 40 como norma viene de la purificación cristiana**, no de una costumbre que podamos llevar al Hierro. En el País Vasco, unos 40 días en Orozko y 8–10 en Goizueta (Labayru, página abierta con un lector que resume).
    - **[CONSENSO] sobre el texto; [RECONSTRUCCIÓN] para el Hierro:** la **cama** tras el parto, según la encuesta del Ateneo citada por González López, duraba **5–12 días** en una zona de Pontevedra y **15–20** en otra, según cómo fuera el parto y cuántas manos hubiera en casa. Apoya los **10 días** de `dias_parida`.
    - Dennis et al. (2007): sigue **solo el resumen** (ahora por Europe PMC): descanso, ayuda organizada a la madre y normas de comida en las culturas estudiadas; sin días.
  - **Rango razonable:** `dias_puerperio` 40 puede quedarse como **recuperación física** (las seis semanas de la medicina de hoy), [RECONSTRUCCIÓN]. Pero **ningún personaje habla de «los cuarenta días» ni de «la cuarentena» como regla**: sería trasladar al 300 a. C. una norma cristiana (guía de habla). Hoy ninguna frase del banco lo dice. Que no se le ofrezca salir de visita es coherente con lo que ya hace la agenda.
- **¿Sale de noche en invierno con un lactante de pocos meses?** Sí, dentro del castro: [RECONSTRUCCIÓN]. Ir a la casa de al lado son unos pasos, en brazos y tapado; nada lo impide y la crianza era con la criatura encima (la lactancia de 2–3 años de la biblia, `sociedad-y-demografia.md`, tabla de parámetros y §4.3: no se separa de la madre). Lo que no haría es salir lejos ni dejarlo solo, y eso ya lo cubren la agenda y P505. **No cambio el dato.**
  - **Matiz para Roi (idea, no veto):** llevar al lactante a una casa con alguien con calentura o mal de pecho es lo que una madre de cualquier época evitaría si puede. El núcleo no contagia por visitar (P1046), así que no hay error; si se quiere, «Cuando pueda, iré.» podría salir también a la madre con lactante menor de un año cuando la visita es a alguien en cama. Es diseño: tuyo.
- **La visita a la recién parida (P1175):** nada en contra. Que vengan a ver a la criatura y a la madre es [RECONSTRUCCIÓN] por la misma analogía de P1046 (ayuda a la casa con pocos brazos). No he puesto regalos ni gestos rituales (amuletos, «quitar el mal de ojo»): no hay dato del Hierro y en Galicia son costumbres documentadas siglos después.

### 19.2 Revisión de §12.16 (P1164–P1177)

**Veredicto: apta.** Nada anacrónico. La regla de fondo («lo que el texto afirma antes de que pase, o pasa, o se explica») es la que yo pedía desde ADR 0063 §20.
- **P1172 (confirmo, con un cambio):** nunca «la de tu casa» suelta: en castellano se lee como «tu mujer» («la de casa»). Sin parentesco, **el nombre y luego «{el|la} de tu casa»**: «Albura, la de tu casa». Con parentesco, como dice Roi («tu madre»).
- **P1174:** «Lo que se dice del tiempo», bien. Sin nombre y sin fecha.
- **P1166:** el corte en la voz del juego puede decir «la velada» y «toca»; he evitado «hora» (guía §3.8, aviso) aunque aquí no fuera de reloj.
- **Q3-12:** «Ha muerto Reburra, la pequeña de Albura.», con la madre por delante (Uxía tenía razón). «La hija de Vecius, la pequeña de la madre» amontonaba dos filiaciones. Para un niño de 10 o 12 años «la pequeña» suena a bebé: «la hija de».
- **Para Antía:** pasar las claves de §19 a §14 y a `RHYTHM_KEYS`/`RHYTHM_FIXED` (orden fijo en `alba_en_balde` 6, `noche_en_balde` 2, `motivo_balde` 3, `corte_visita` 2, `visita_rota` 2, `viene_llegada` 3, `muerte_criatura_parte` 2); hueco nuevo `{motivo_balde}`; `respuesta_puerperio` va con las respuestas del tema (como `algo_podemos_dar`), no en el ritmo, si así te cuadra mejor.
- **P1207, la visita a tu persona en cama (Iria, 20-12-2026; pasadas a §14 por Antía):** `viene_ti_llegada` (4) y `viene_ti_enfermo` (4), detrás de `viene_luto`; se sortean (no son de orden fijo) y `viene_llegada` no cambia. «Tienes mejor cara que ayer» queda «Ya tienes mejor cara»: el núcleo no sabe si se vieron ayer.

## 20. La ayuda entre parientes en Una vida (E2d; `economia.md` §16.6, §16.21 P1268; Iria, 21-12-2026)

Para la E2d de Antía: la petición de grano a tu casa (orden 905), lo que se devuelve (904 y el repaso semanal), el perdón (906) y el pleito cuyo origen es lo prestado (P1268). Sin revisar en modo revisión. **Las claves están ya en §14** («Pasadas desde §20», Antía, 22-12-2026) y en `RHYTHM_KEYS`/`RHYTHM_FIXED`.

**Marca común:** prestar comida entre parientes y devolver lo mismo tras la siega es **[RECONSTRUCCIÓN] de sentido común** (`economia.md` §16.4). No se cita la *roga* ni el *emparzar*: se devolvían en jornadas, no en grano (P1085). Todo en especie, sin moneda [CONSENSO] y sin nada que se parezca a un interés: se devuelve lo mismo.

**Palabras (P1090):** en boca de la gente nada de «deuda», «plazo», «interés», «cobrar», «préstamo», «despensa», «margen», «semana» ni kilos; sí «prestar», «dejar», «devolver», «deber», «lo que nos disteis», «lo de {estacion}», «no nos llega hasta la siega».

**Huecos nuevos** (→ Antía):

| Hueco | Qué es | Ejemplo |
|---|---|---|
| `{cosa}` | Lo que se pide o se prestó, sin artículo: la misma palabra que `lent_what` del parte | «grano», «habas», «escanda», «cebada», «mijo», «panizo» |
| `{cantidad}` | Lo pedido o lo devuelto en las medidas de la guía §4.2 (la tabla de `economia.md` §17.13, que manda desde el 26-12: por debajo de 3 kg, «un poco»; 3–7, «medio cesto»; 8–12, «un cesto»; 13–17, «cesto y medio»; 18–22, «dos cestos»; 23–37, «una carga»; 38–52, «carga y media»; después, «dos cargas», «tres cargas»…) | «un cesto», «cesto y medio», «una carga», «dos cargas» |
| `{estacion}` | La estación del préstamo, con artículo; «pasado/a» si ya ha vuelto esa estación o hace más de medio año | «la primavera», «el invierno pasado» |
| `{cabeza}` | Quien encabeza la casa de tu persona, por su nombre (cuando no la encabezas tú) | «Camalus» |

**Las claves de esta sección pasaron a §14** (Antía, 22-12-2026, E2d parte 4: «Pasadas desde §20»), con el mismo texto; allí las lee el generador.

**Comprobado en todas:** ninguna palabra de la guía §3.8 (ni «semana», ni kilos, ni medidas medievales; «cesto» y «carga» son las de §4.2); ninguna cifra; nadie dice que se devuelva más de lo prestado; nada que el núcleo no sepa (ni qué comieron, ni por qué no les llega: la causa no se registra). «Gracias» y «perdonar» ya estaban en el banco.

## 21. Respuestas del tema 1 por grupo (P1289–P1290; `calidad-0082.md` §2 y §13; Iria, 21-12-2026)

Para el `grupo_respuesta` de P1289. **Las claves van fuera de §14 y de §1**, como las de §19 y §20. Desde la calidad 0082c el generador (`charla_desde_frases.py`, `topic1_groups`) escribe estos grupos en `charla.json` y comprueba que sus tres frases coinciden con las de aquí; las frases «Sin respuesta» las lee de este párrafo y las marca `sin_respuesta` en el tema 1. Tres por grupo, la 3 por defecto, como pide P1289. Ninguna nueva abre un compromiso salvo «¿Necesitáis manos?» (el de P546, que ya existe). Sin revisar en modo revisión.

**Grupo cosecha** (1b, 1d, 1e, 1f): las de §1 sin cambios.

### `respuesta_tiempo` · grupo tiempo: 1a `tiempo_lluvia`, 1c `helada`, 1g `lluvias_largas`, 1h `temporal` (orden fijo: 1, 2, 3 por defecto)
1. «Habrá que tener leña a mano.» (sin compromiso; solo «sabe»)
2. «Peor sería en la siega.» (*no sale en la siega ni en la trilla*)
3. «Ya pasará.» (por defecto)

Cambio sobre la propuesta de Roi: «Ya escampará.» no casa con la helada (no llueve) y «Habrá que recoger lo de fuera» suena a compromiso sin serlo. «Ya pasará.» vale para las cuatro plantillas.

### `respuesta_faena` · grupo faena: 1i (orden fijo)
1. «¿Necesitáis manos?» (abre el compromiso de ayuda de P546)
2. «Estaremos.»
3. «Ya veremos.» (por defecto)

Con alguien de tu propia casa (como en §1, Q2-3), la 1 no pregunta por «vosotros»: «Allí estaré.» (sin compromiso nuevo: la faena ya es de tu casa).

### `respuesta_bellota` · grupo bellota: 1j, año bueno y año malo (orden fijo)
1. «¿Y vosotros, cómo andáis de grano?» → la réplica por las reservas de §1 (va bien, va justa, no llega), sin cambios
2. «Lo que dé el monte, eso habrá.»
3. «Ya veremos.» (por defecto)

Con alguien de tu propia casa, la 1 es la de §1: «¿Y nosotros? ¿Llegaremos a la siega?». No digo nada de que la bellota alterne años (la vecería está [SIN VERIFICAR], §1j).

### `respuesta_matanza` · grupo matanza: 1k y 1l (orden fijo)
1. «¿Y vosotros, cómo andáis para el invierno?» → la réplica por las reservas de §1, sin cambios
2. «Mejor así.»
3. «Ya veremos.» (por defecto)

Con alguien de tu propia casa, la 1 es la de §1.

**Sin respuesta (P1290):** de acuerdo con «Agua otra vez.» (1a-7). Añado las de una o dos palabras del tema 1: «Seco. Muy seco.» (1f-7), «Mal año para segar.» (1b-7), «Mal año de bellota.» (1j, año malo 7), «Este año, poca matanza.» (1k-7) y «Mucha matanza este año.» (1l-7). Todas son *callada*: quien habla poco no espera que le contesten.

**P1291 (el resto del banco):** no lo he pasado entero en esta tanda; queda para la siguiente, con Roi.

## 22. Grupos de P1354: elogio, siega con lluvia y cosecha propia (`calidad-0082.md` §16.4; Iria, 22-12-2026)

Fuera de §14 y de §1, como §21. Tres por grupo, la 3 por defecto. Regla de §16.4: la 1 no repite lo que dice la plantilla ni da por hecho un tono que no tiene. Las de Roi valen casi todas; cambio dos.

### `respuesta_elogio` · grupo elogio: 8a `chisme_habilidad` (orden fijo)
1. «Se lo ha ganado.»
2. «A ver si nos enseña a los demás.»
3. «Ya se le ve.» (por defecto)

Con alguien de tu casa hablando de alguien de tu casa, igual. Los chismes 8b–8g siguen con «¿Quién te lo ha dicho?».

### `respuesta_siega` · grupo siega: 1b `siega_lluvia` (orden fijo)
1. «Mañana os ayudo a meterla.» (el compromiso que ya existe)
2. «A ver si escampa.» (Antía, 22-12-2026: «Ojalá escampe.» no pasa la guía de habla, «ojalá» viene del árabe; va «a ver si…», como en §13 C)
3. «Ya veremos.» (por defecto)

Con alguien de tu casa, la 1 es «Mañana la metemos.» (sin compromiso nuevo: la siega ya es de tu casa, como «Allí estaré.» de §21).

### `respuesta_cosecha_hecha` · grupo cosecha hecha: 1e `cosecha_propia` (orden fijo)
1. «¿Ha dado bien?» → réplica, con la condición de la coletilla de 1d:
   - buena: «Mejor de lo que pensábamos.» · «No nos quejamos.»
   - mala: «Poco. Pero algo es.» · «Menos que otros años.»
   - ni buena ni mala: «No nos quejamos.» (Antía, 22-12-2026: la cosecha corriente, entre las dos rayas de 1d, también necesita réplica; tomo la segunda de la buena, sin frase nueva)
2. «Ya está dentro, que es lo que importa.» (cambio: «Bien hecho.» suena a maestro que corrige, no a vecino)
3. «Una cosa menos, sí.» (por defecto)

Con alguien de tu casa, la 1 es «¿Y cuánto ha dado?» con la misma réplica (ya sabéis que está hecha; lo que no sabe tu persona es cuánto). La 2 y la 3, iguales.

## 23. El robo de otra casa del castro: 10g `robo_casa_nuestra` (P1464; ADR 0063 §21.11.5 y §21.12.6; Iria, 23-12-2026)

**El generador lee esta sección desde la QA 2 del robo** (Antía, 24-12-2026, ADR 0063 §21.13): la cabecera es ya «### 10g `robo_casa_nuestra`», cada «Paso N» es la condición de su plantilla (como 1j: `robo_alba`, `robo_sabido`, `robo_pista`, `robo_devuelto`, `robo_perdido`) y las respuestas y réplicas están en §14, con sus claves («Pasadas desde §23»). El texto es el de Iria, sin cambios.

Fuente: los pasos del caso de un robo contra **otra casa del castro**, nunca la de tu persona (la suya va por la noche, P1449). `{los_de}` es la casa robada, como en el tema 10. `{fuera}` es quien se llevó el ganado, **solo en los pasos 2 y 3**, cuando el castro ya lo sabe (`talk_closed`). En los pasos 1, 4 y 5 ningún texto lleva `{fuera}`: sin eso, alguna frase podría nombrar a quien no se sabe. Los textos `quien habla es de la casa` (`de_la_casa`) son de la casa robada y dicen «nos»; los `ajena` son de otra casa y dicen «{los_de}». Ninguno dice cuántas cabezas, de qué especie, el rumbo ni cómo se supo (eso está en `robos` y en el parte). Sin «Hoy»: un paso vale 10 días.
[R: el robo de ganado y su reclamación entre comunidades vecinas, biblia `cooperacion-y-conflicto.md` §9.7 y `guerra-creencias-y-comercio.md` §2. La casa robada y sus parientes son quienes reclaman (Iria §2.2).]

### 10g `robo_casa_nuestra` · los pasos del caso de un robo contra otra casa (62, 121, 122, 125 y el cierre del conflicto)
Los subapartados son como «Año bueno» y «Año malo» de 1j: cada uno es la condición del paso. La numeración es seguida para que cada texto tenga número.

Paso 1, al alba (62 contra otra casa; sin `{fuera}`):
1. «Nos han robado ganado.» (*quien habla es de la casa*)
2. «Nos falta ganado, y no sabemos quién se lo llevó.» (*quien habla es de la casa*)
3. «Lo que nos han robado no lo vamos a dejar así.» (*quien habla es de la casa*)
4. «A {los_de} les han robado ganado.» (*ajena: quien habla no es de su casa*)
5. «¿Te has enterado? A {los_de} les han robado ganado.» (*ajena: quien habla no es de su casa; si: primera_vez*)
6. «Se han llevado ganado de {los_de}. Si se atreven con ellos, se atreven con cualquiera.» (*ajena: quien habla no es de su casa*)
7. «Habrá que mirar mejor el ganado de noche. Mira lo de {los_de}.» (*ajena: quien habla no es de su casa*)

Paso 2, sabido (121 con el vecino sabido, con o sin prueba):
8. «Ya sabemos quién se llevó nuestro ganado: {fuera}.» (*quien habla es de la casa*)
9. «Fueron {fuera}. Ahora toca pedirles cuentas.» (*quien habla es de la casa*)
10. «Ya se sabe quién robó a {los_de}: {fuera}.» (*ajena: quien habla no es de su casa*)
11. «Lo de {los_de} fueron {fuera}. Ya nadie lo duda.» (*ajena: quien habla no es de su casa*)
12. «Con {fuera} vamos a tener que andar con ojo, después de lo de {los_de}.» (*ajena: quien habla no es de su casa*)

Paso 3, la pista fuerte (122 fuerte de P1463, que da el caso por sabido; nunca una que puede fallar):
13. «Ya no hay duda de que fueron {fuera}.» (*quien habla es de la casa*)
14. «Ahora sí sabemos con quién hablar: fueron {fuera}.» (*quien habla es de la casa*)
15. «Lo de {los_de} se ha aclarado: fueron {fuera}.» (*ajena: quien habla no es de su casa*)
16. «¿Te has enterado? Lo de {los_de} ya se sabe: fueron {fuera}.» (*ajena: quien habla no es de su casa; si: primera_vez*)
17. «A {los_de} ya no les queda duda: fueron {fuera}.» (*ajena: quien habla no es de su casa*)

Paso 4, devuelto o cedido (125 `kEndCeded`, o el conflicto cerrado con arreglo, recuperado o compensación; valen para todo o parte, y también para «dieron algo por»):
18. «Lo de nuestro ganado ya se ha arreglado. Mejor así.» (*quien habla es de la casa*)
19. «Con lo del robo ya estamos en paz. No queremos más líos.» (*quien habla es de la casa*)
20. «Lo de {los_de} se ha arreglado. Mejor para todos.» (*ajena: quien habla no es de su casa*)
21. «¿Sabes que lo de {los_de} se ha arreglado?» (*ajena: quien habla no es de su casa; si: primera_vez*)
22. «{los_de} ya no reclaman nada: se ha arreglado.» (*ajena: quien habla no es de su casa*)

Paso 5, dejado o perdido (125 `kEndLetBe` o `kEndExpired`, o el conflicto cerrado sin que vuelva nada; sin `{fuera}`):
23. «Lo de nuestro ganado lo damos por perdido.» (*quien habla es de la casa*)
24. «Ese ganado ya no vuelve. Habrá que rehacerse.» (*quien habla es de la casa*)
25. «No vamos a sacar nada de lo del robo. Mejor dejarlo.» (*quien habla es de la casa*)
26. «{los_de} dan por perdido el ganado que les robaron.» (*ajena: quien habla no es de su casa*)
27. «Lo de {los_de} se ha quedado así. Mala cosa.» (*ajena: quien habla no es de su casa*)
28. «A {los_de} nadie les va a devolver ese ganado.» (*ajena: quien habla no es de su casa*)

Paso 6, devuelto en parte (P1477, ADR 0063 §21.19.5; Iria, 24-12-2026): un caso de la casa vuelve, pero le queda otro robo abierto (en lugar de las 18–22; `{lo}` son las reses de ese caso, sin `{fuera}`):
29. «Lo de {lo} ya está arreglado. Lo otro, todavía no.» (*quien habla es de la casa*)
30. «Por lo de {lo} ya no reclamamos, pero aún nos falta ganado.» (*quien habla es de la casa*)
31. «Lo de {lo} de {los_de} se ha arreglado.» (*ajena: quien habla no es de su casa*)
32. «A {los_de} les han arreglado lo de {lo}, pero aún les falta ganado.» (*ajena: quien habla no es de su casa*)
33. «¿Sabes que lo de {lo} de {los_de} se ha arreglado? Lo otro sigue.» (*ajena: quien habla no es de su casa; si: primera_vez*)

Cada paso queda con 2–3 textos de la casa y 3–4 de otra. Ninguna frase dice «robo» con quién lo hizo si el paso no lo sabe.

Las respuestas (`respuesta_robo_casa`) y las réplicas (`replica_robo_sabe`, `replica_robo_ahora`) están en §14, «Pasadas desde §23».

### Lo que tiene que hacer Antía
1. **Cabecera:** «### 10g `robo_casa_nuestra`», con «10g» al final de `M2B_ORDER` (los códigos solo se añaden), una entrada en `SOURCE` (la fuente nueva, por ejemplo `robo_casa`) y en `TOPIC_OF` (tema 10).
2. **Pasos:** como `sub_cond` de 1j, con «Paso 1» a «Paso 5» → condiciones nuevas de §12 (por ejemplo `robo_alba`, `robo_sabido`, `robo_pista`, `robo_devuelto`, `robo_perdido`). Los textos ya llevan `de_la_casa` o `ajena`, así que cada uno tiene una condición más el paso, como 1j (`si` + subcondición).
3. **Vigencia:** un paso vale 10 días (P1464), pero **acaba cuando llega el siguiente**. Si no, «no sabemos quién se lo llevó» (2) o «¿Se sabe quién fue?» saldrían después de saberse.
4. **Respuestas y réplicas:** van a §14 con sus claves en `RHYTHM_KEYS`. `respuesta_robo_casa` tiene tamaño fijo (6, en `RHYTHM_FIXED`). En las réplicas, la condición entre paréntesis elige el texto como en las de `replica_tu_lado`, y la frase de los de fuera va aparte (o como una séptima de `replica_robo_ahora`, como prefieras).
5. **Marcas de §15.1 (P1355):** las de la casa son todas `testigo` (habla la casa robada), y también 5, 16 y 21, que preguntan a quien escucha. Ninguna es `oidas`. Las demás admiten la entrada de oídas. La fila para la tabla: «| 10g `robo_casa_nuestra` | 1, 2, 3, 5, 8, 9, 13, 14, 16, 18, 19, 21, 23, 24, 25 | — | 4, 6, 7, 10, 11, 12, 15, 17, 20, 22, 26, 27, 28 |».

### Frases de la QA 3 del robo (P1477; ADR 0063 §21.19.5; Iria, 24-12-2026). Pasadas por Antía (24-12-2026, ADR 0063 §21.20)
El paso 6 está en 10g, arriba (textos 29–33, `devuelto_parte` en `THEFT_STEPS`), y las dos listas (`respuesta_robo_quedado`, `replica_robo_quedado`) en §14, «Pasadas desde §23». El texto es el de Iria, sin cambios. Marcas de §15.1: 29, 30 y 33 son `testigo`; 31 y 32 admiten la entrada de oídas.
