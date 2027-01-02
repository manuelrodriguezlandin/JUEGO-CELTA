# Prosperar · el bucle de hacer las cosas mejor (diseño)

_Roi (jugabilidad), 28-12-2026, rama `claude/roi-prosperar`. Encargo de Breogán tras la decisión [0103](../decisiones/0103-sobrevivir-organizar-y-prosperar-como-manor-lords.md). La base histórica es `historia/04-hierro-castreno/prosperar-en-el-castro.md` (Iria, 28-12), y **«#n» es la fila n de su «Tabla de mejoras»**. También me apoyo en [0098](../decisiones/0098-preguntas-64-67-decidir-con-tarjetas.md) (tarjetas), [0100](../decisiones/0100-preguntas-68-72-influir-ver-y-ritmo.md) (68 a: influir sin mandar; 69 a: verlo en la escena; 72: el ritmo), [0101](../decisiones/0101-dominar-el-castro-antes-de-lo-macro.md) (primero lo de dentro), `dominar-el-castro.md` (el plan de semanas), `jugable.md`, `habilidades.md`, `construccion.md`, `objetos-e-inventario.md`, `economia.md`, `despensa-v2.md` y `monte.md`._

_No he compilado ni medido nada: **todo está sin medir**. Antes de apoyarme en una regla, he comprobado en `sim/` y en `data/` si existe. Lo que he encontrado:_
- _la superficie sembrada es **personas × hectáreas por persona** (`FoodSystem::sowing_areas`: 0,28 ha de invierno y 0,16 de primavera) y no depende de quién ni con qué se labra;_
- _la merma del grano guardado es un **12 % al año igual para todos** (`perdidas_almacen_anio`);_
- _las herramientas de `construccion.json` son solo una lista por tarea, sin efecto;_
- _las ventajas de las habilidades de 0017 (la «Yunta», por ejemplo) no existen en el núcleo;_
- _el cultivo va por calendario, igual en todas las casas (`dominar-el-castro.md` §1, n.º 4)._

_Cómo leerlo:_
- _**Decidido:** lo aprobó el director._
- _**Base (#n):** viene de la tabla de Iria, con la certeza que ella le da._
- _**Provisional (Pnnnn):** recomendación del estudio que se aplica y se enseña en la demo (0020 §2), desde **P1864**._
- _**Propuesta:** idea mía sin base histórica propia, marcada así._
- _**Pregunta:** de rumbo, de la **78** a la **82**, en `pendientes.md`._

---

## 0. En una frase (para el director)

**Prosperar es convencer a una casa de que pruebe una manera mejor, ver en su campo y en su granero lo que gana, y que las demás la copien.** No es un árbol de mejoras que se compra con puntos: son costumbres, animales, herramientas y obras con su coste, que cada casa adopta o no. Lo histórico es que la gran mejora estaba en **la tierra, el ganado y el estiércol** (Iria): arar con bueyes, abonar, rotar con habas y guardar bien. Por eso esas cuatro van primero. La forja a tiempo parcial, la casa de piedra y el molino rotatorio van después, y el molino solo como novedad rara (pregunta 80). El choque con 68 a, que en *Manor Lords* se asigne una familia a un taller, se resuelve con el mismo verbo que ya tenemos, **ofrecer**: la casa acepta o no, y lo que se manda a la fuerza rinde menos (#23).

---

## 1. Objetivo y sensación de juego

- **La sensación:** «este año hemos labrado más, se nos ha echado a perder menos grano y la casa de Burnus ya no muele dos horas al día». El jugador mira su castro y ve que funciona mejor por algo que hizo él.
- **Las tres sensaciones de 0103 a la vez:**
  - **sobrevivir:** prosperar es lo que te da margen para el año malo (§4);
  - **organizar:** cada mejora pide trabajo, animales o material que compiten con lo de hoy;
  - **las historias:** la casa que se atrevió primero, el herrero que no tiene a quién enseñar, el buey que hubo que comerse.
- **Lo que hace interesante cada mejora:** cuesta ahora y paga después, y casi siempre tiene un lado malo:
  - más volumen en el granero;
  - una res que no se come;
  - un campo que pierde su descanso;
  - jornadas en invierno;
  - depender de una persona que puede morir.
- **Contra la microgestión:** una mejora se ofrece **una vez** a una casa. Desde entonces es **su costumbre** y la lleva sola, año tras año, mientras le vaya bien. El jugador no toca cada campo cada estación.
- **Contra la complejidad que aburre:** cada mejora se explica con **una cifra en palabras** («labra un tercio más», «se echa a perder la mitad») y se juzga con **una línea de lo que dio** (§5.3).

---

## 2. El bucle

### 2.1 Las tres llaves (P1864)

Para que una casa haga algo mejor hacen falta tres cosas. La tarjeta las enseña con ✓ o ✗:

| Llave | Qué es | Ejemplo (la yunta) | De dónde sale en el núcleo |
|---|---|---|---|
| **Saber** | Que alguien de la casa (o del castro) sepa hacerlo y que la época lo permita | Alguien con Campo suficiente para domar y arar | Habilidades (ADR 0037) y la época (`epocas.json`) |
| **Tener** | Los animales, el material, la obra o la herramienta | Dos reses de 3–5 años, un arado de madera y un yugo | Ganado, construcción, herramientas (§3.5) |
| **Querer** | Que la casa lo adopte: su carácter, su confianza en ti, sus brazos y lo que gana | «Los de Burnus: lo más probable, sí» | La respuesta de una casa (`ZonesSystem::yes_chance`, la misma definición de los encargos) |

**El ciclo de una mejora:**
1. **Se ve la falta.** «Lo que toca» o la ficha de una casa lo dicen con su causa: «Burnus cava a mano: le faltan 20 jornadas para su campo».
2. **Se ofrece.** Con un clic en la casa, «Ofrecer…», sale la tarjeta de esa mejora con las tres llaves.
3. **La casa prueba.** Lo hace a su ritmo y lo paga ella: las jornadas, la res, la simiente.
4. **Se ve lo que dio**, en la escena y en una línea («La yunta: 0,7 ha más labradas»).
5. **Las demás copian** si lo ven funcionar (P1875). Así el jugador no ofrece lo mismo ocho veces.
6. **Se vuelve costumbre.** Se mantiene o **se pierde**: el buey muere o se come, el herrero muere sin aprendiz, el granero se cae.

### 2.2 Lo que no es

- **No es un árbol de puntos.** *Manor Lords* desbloquea mejoras con puntos de desarrollo. Aquí lo que se sabe ya está en la época (el Hierro II del año 1, #1–#14 y #17–#23) o llega con la gente (habilidades, quien viene de fuera). Desbloquear con puntos sería un mecanismo sin base que además invita a optimizar el árbol en vez de mirar el castro.
- **No es una fábrica.** No hay cadenas de producción que crecen sin techo. El techo es **la tierra, el tiempo y el clima**, como dice Iria (§1).
- **No es mandar.** La gente decide (68 a). Ver §5.4.

### 2.3 La base de hoy es la costumbre (P1865)

Los números que tiene hoy el núcleo (superficie por persona, rendimientos, merma del 12 %, el reparto de 101) pasan a ser **lo que hace un castro de costumbre en el año 1**:
- 2 yuntas para 8 casas, que se prestan entre ellas (`un-ano-en-castrolandin.md`: 12 vacunos, 2 yuntas);
- algo de estiércol junto a la casa en invierno;
- un cuarto de la siembra de primavera en habas;
- grano en fosa y vasija.

**Prosperar sube por encima** de esa base. **Perder lo que se tiene baja por debajo:** comerse el buey, quedarse sin herrero, guardar en sitio encharcado. Así el equilibrio de hoy (C1–C9 y la calibración de 0016, P1853–P1863) sigue siendo el centro, y no hay que volver a medirlo todo desde cero, solo lo que cambia.

---

## 3. Las mejoras, una a una

Cada mejora dice:
- cómo se consigue: lo que cuesta, quién lo hace y el tiempo;
- qué cambia, con la cifra de Iria;
- cómo se ve en la escena y en la despensa o la ficha;
- con qué sistema del núcleo encaja;
- el dilema que deja al jugador.

Las cifras marcadas «equilibrio» son mías, sin fuente, y se ajustan al medir.

### 3.1 Arar con bueyes (#1; P1866, P1867) · la que más rinde

- **Base:** [CONSENSO] que se usaba la tracción del vacuno (La Campa Torres, s. VI a. C.; La Peña del Castro). [RECONSTRUCCIÓN] el arado de madera sin vertedera y la cifra: **28 jornadas por hectárea con bueyes frente a 40 cavando** (25–45 frente a 40–90), es decir, **de 1,4 a 2 veces más tierra por persona**. La reja de hierro (#2) **no** entra en el año 1: solo se ha leído en León, en los ss. II–I a. C.
- **Primero, la regla que falta (P1866):**
  - hoy la tierra que siembra una casa no depende de cómo la labre;
  - con esta mejora, **la superficie de una casa sale de sus jornadas de labranza en la ventana de arar** (febrero y octubre–noviembre, `calendario.json`): jornadas disponibles ÷ jornadas por hectárea (40 cavando, 28 con yunta);
  - tiene tres techos: el campo abierto (monte, `field_open_share`), la simiente y las hectáreas por persona de hoy × `labranza_techo` 1,5 (equilibrio, dentro del ×1,4–×2 de Iria);
  - se calibra para que la casa de costumbre (la yunta prestada por turno) siembre lo mismo que hoy.
- **Cómo se consigue (P1867):**
  - **Tener:** dos reses de vacuno adultas, de 3–5 años (Columela VI 2, 1, en Iria §7), bueyes o vacas. Una casa con una sola la junta con la de otra casa: **yunta compartida**, que se devuelve jornada por jornada (la *roga*, #21).
  - **Saber:** domar y arar es la tarea «arar con yunta» de Campo (`habilidades.md`, dificultad 6).
  - **El tiempo:** domar se hace en invierno, unas **20 jornadas por pareja** (equilibrio; **sin fuente**). El arado y el yugo los hace alguien con Madera: 3 jornadas (equilibrio).
  - **El coste:** un buey **no se mata** hasta viejo, y eso es carne que no se come. Las vacas de trabajo dan menos leche (×0,8; equilibrio, sin fuente).
- **Qué cambia:** la casa labra más en las mismas jornadas, o lo mismo con menos, y las jornadas que sobran van a otra cosa (§4.3). Con la roturación de la asamblea (111, ya en el plan), la yunta abre el monte más deprisa.
- **Escena:**
  - en febrero, la pareja uncida tira del arado en las parcelas y el surco se oscurece detrás;
  - en invierno, los novillos atados junto a la casa;
  - la yunta compartida va de un campo al otro.
- **Despensa y ficha:**
  - en la ficha de la casa, «Yunta: suya · compartida con Clutamus · no tiene»;
  - en el panel «Cómo rinde» (§5.3), «La yunta: 0,7 ha más labradas este año».
- **Núcleo:**
  - `FoodSystem::sowing_areas` (la regla nueva);
  - el ganado: el buey como res de trabajo de la casa, fuera de la matanza (`plan_castro_herd`);
  - la agenda: `labrar` con la parte `arar_yunta`;
  - las habilidades;
  - el monte (`field_open_share`, 111).
- **El dilema:**
  - en el año malo, **¿os coméis el buey?** Es carne para el invierno, y al año siguiente cavaréis a mano;
  - **¿a quién ofreces la primera yunta:** a la casa grande, que la aprovecha más, o a la pequeña, que no llega a su campo?

### 3.2 Guardar mejor (#13, #14; P1868) · la más barata

- **Base:** [CONSENSO] la práctica (O Castelo de Laias, s. IV a. C.; Crastoeiro):
  - grano **en la espiga**, con glumas y paja;
  - **mezclado con mijo** para que no quede aire;
  - **graneros de familia** de barro y entramado, de 0,5–1 m³: uno de 1 m³ da para 3–5 personas un año.

  [RECONSTRUCCIÓN] el efecto. **No hay cifra** de cuánto se pierde de una forma o de otra (Iria §5).
- **Cómo se consigue:**
  - **Saber:** es costumbre conocida y está desde el día 1.
  - **Tener:** un granero de familia, que ya está diseñado (`construccion.md`: 10–25 jornadas, varas, barro y cubierta), paja de la siega (material 1) y mijo propio para mezclar (§3.4).
  - **El coste:** más volumen (×2, equilibrio): sin granero no cabe. Y **descascarillar después**, al moler, en lugar de en la era. No es más trabajo, es trabajo que se mueve: sale del pico de julio y se reparte por el año.
- **Qué cambia (P1868):** la merma de `perdidas_almacen_anio` pasa a ser **por casa, según cómo guarda**, dentro del rango que ya tiene el dato (5–25 %, equilibrio):

  | Cómo guarda | Merma al año |
  |---|---|
  | Fosa o vasija, de costumbre | 12 % |
  | En la espiga, con mijo y paja, en granero | 6 % (5–8) |
  | Sitio encharcado | ×2 (`construccion.md`, humedad del solar) |

- **Escena:** el granero de barro junto a la casa; los haces atados en agosto; quien abre el granero de vez en cuando (las «aperturas controladas» de Iria).
- **Despensa:** una línea nueva en la ficha de la comida: «Se echó a perder este año: 85 kg (la casa de Burnus, la mitad: guarda en la espiga)».
- **Núcleo:**
  - `FoodSystem` (la merma diaria por casa, `daily_loss`, y la misma en `larder_projection`);
  - la construcción, con una obra nueva, el granero (hoy en `construccion.json` solo hay 3 obras);
  - el sitio del solar (P1488, agua y pendiente).
- **El dilema:** las 15 jornadas del granero, ¿ahora, en primavera, cuando falta techo, o en agosto, cuando ya hay grano que guardar?
- **No:** ni hórreo ni granero elevado con forma de hórreo (Iria §5). El granero elevado de madera sale solo como avance tardío (#15, fecha [SIN VERIFICAR]; P1883).

### 3.3 Abonar con el estiércol y la cama del monte (#8; P1869)

- **Base:**
  - [RECONSTRUCCIÓN] para el castro, porque no hay prueba directa en el Noroeste;
  - las cifras son de Columela (II 14, 8 y II 15, 1): una carga cada 30 días por animal pequeño y diez por animal grande; 18 cargas por yugada en llano y 24 en ladera;
  - el cálculo de Iria: **una vaca que pasa 3 meses de invierno junto a la casa abona 0,3–0,4 ha**, y una casa con 3 vacas abona la mitad de lo que siembra;
  - la cama de tojo y brezo es analogía con la Galicia moderna, y el «esterco frío», el matorral que se echa en los caminos del ganado, sirve para un castro sin cuadras seguras.
- **Cómo se consigue:**
  - **Tener:** el ganado de la casa recogido junto a ella de diciembre a febrero (un cercado con cama; no hace falta cuadra) y **tojo rozado** para la cama. Aquí se cierra una cadena que hoy no existe: **el monte se roza → el tojo va al cercado → el estiércol va al campo** (`monte.md` §2 ya dice que el tojo «es cama del ganado y abono», pero no está programado).
  - **El tiempo:** rozar en otoño e invierno (la actividad `rozar` ya existe) y acarrear el estiércol al campo en febrero, antes de arar: unas **6 jornadas por hectárea** (equilibrio, **sin fuente**; la «carga» de Columela no tiene peso fijo).
- **Qué cambia:** el campo abonado da **×1,25** ese año (equilibrio: la mitad del ×1,5 de Iria, que junta abonado y rotación; el otro factor, en §3.4). Juntos no pasan de ×1,5.
- **Escena:**
  - en invierno, el montón de estiércol crece junto al cercado;
  - en febrero, gente con cestos del cercado al campo y la tierra más oscura;
  - en julio, la parcela abonada, más densa (dos estados del cereal que ya propuso Xoán para el año malo).
- **Despensa y capa del campo:** «abonado este año» en la parcela; en «Cómo rinde», «El estiércol: 140 kg más de cebada».
- **Núcleo:**
  - el ganado (las cabezas de vacuno de la casa en invierno);
  - el monte y las zonas (`rozar` da cargas de tojo; reinicia la etapa del trozo, como ya hace);
  - la agenda (acarrear en febrero);
  - la comida (un factor de la cosecha por casa y campo);
  - el estado «abonado» de cada campo, que va en los campos de `MountainSystem`, donde ya vive su suelo (sucesos 85).
- **El dilema:** las vacas recogidas no pastan en el monte, y el monte que no se roza se cierra. Rozar da cama, abre pasto y frena el monte, pero cuesta jornadas en la estación en que menos apetece.

### 3.4 Rotar con habas y sembrar mijo de seguro (#9, #10, #11; P1870, P1871)

- **Base:**
  - [CONSENSO] habas y guisantes en los graneros de Laias (ss. IV–III a. C.), del 20 al 40 % de las muestras, y su papel en la rotación;
  - [CONSENSO] el mijo, en Galicia desde el final del Bronce, sembrado en primavera, con un ciclo de 50–90 días;
  - [RECONSTRUCCIÓN] de modelo: de «año y vez» (400 kg/ha) al ciclo intensivo (600 kg/ha).
- **La regla que falta (P1870):** **la tierra recuerda lo último que se sembró**, por campo y casa:
  - cereal tras habas o guisantes: **×1,2** (equilibrio, la otra mitad del ×1,5);
  - cereal tras cereal sin descanso: **×0,85** (equilibrio, **sin fuente**: el precio de la avaricia);
  - tras un año de descanso, ×1. La costumbre es año y vez.
- **Rotar se consigue:**
  - **Saber:** es costumbre del año 1.
  - **Tener:** simiente de habas (160 kg/ha, `cultivos.json`) y campo para las dos hojas.
  - **Querer:** la casa decide el cultivo de cada campo. El jugador ofrece a una casa «habas en el campo de la ladera» o propone al castro una norma de rotación (asamblea, sobre la 101 que ya reparte la primavera).
- **El mijo de seguro (P1871):**
  - en marzo–abril, si la previsión de la cosecha de invierno es mala (las miradas al campo, P1194), sale la tarjeta «La cebada viene mal: ¿sembrar mijo en el campo que descansa?»;
  - cuesta **poca simiente** (8 kg/ha, Columela, frente a 110–120 de los cereales de invierno) y unas jornadas;
  - le quita al campo su descanso, así que el año siguiente rinde ×0,85.

  El mijo además rellena los huecos del granero (§3.2). La avena hace lo mismo con más humedad y es poca (#11).
- **Escena:** cada parcela con el color de su cultivo y su estado (hoy el cultivo va igual en todas las casas); el mijo verde de primavera en el campo que estaba de descanso.
- **Despensa:** la capa del campo (§5.2) dice lo último sembrado y lo que pide («pide descanso», «buena para cereal»); en «Cómo rinde», «Las habas del año pasado: 90 kg más de espelta».
- **Núcleo:**
  - `FoodSystem::sowing_areas` y la cosecha por campo, con el cultivo de cada casa en vez del calendario común;
  - los campos del monte o de las zonas (la memoria de lo último sembrado);
  - la previsión (`harvest_forecast`) para la tarjeta.
- **El dilema:** cereal en todo, más ahora y menos el año que viene, o habas, menos kilos y mejor tierra. Y el mijo de seguro, que salva este año a costa del siguiente.

### 3.5 Herramientas de hierro y quién las arregla (#3–#6, #20; P1872, P1873)

- **Base:**
  - [CONSENSO] el hierro está generalizado en los ss. V–IV a. C.: en el año 1 ya hay hoces, hachas y azuelas de hierro;
  - [SIN VERIFICAR] que el hierro corte más que el bronce: casi igual (×0,8–×1), y frente a la piedra, ×5–×6;
  - **la ventaja del hierro es que hay más metal y que se repara** (Iria §3.2, implicación 4);
  - la duración, ×0,5 a ×2 según quien la hace, y el material perdido, del 40 % al 10 %: equilibrio (`oficios-y-artesania.md`, tabla 2).
- **Lo que esto significa para el juego:** en el año 1 la mejora **no es pasar de la piedra al hierro**, porque el hierro ya está. Es **tener quien lo forje y lo repare bien**, y que el hierro dure.
- **La regla (P1872):**
  - **cada casa tiene sus herramientas en palabras, por clase:**
    - corte (hacha, azuela);
    - siega (hoz);
    - cavar (laya y palo de madera; no hay reja).
  - cada una lleva su material, su calidad (P331: el nivel de quien la hizo 50 %, la materia 20 %, la herramienta con que se hizo 15 % y el tiempo 15 %) y su estado (P332: nueva, usada, gastada, mellada, rota);
  - el desgaste es por jornada de la agenda;
  - una herramienta **mellada rinde ×0,8**; **sin ella**, con la de madera o la prestada, ×0,6 (equilibrio, **sin fuente**: Iria solo da que una herramienta mejor puede cambiar la siega en ese orden, #3).
  - **Sin piezas sueltas** mientras la primera persona está en pausa (pregunta 82).
- **El hierro del castro es un montón que se gasta** (P1872):
  - lo trae el grupo de Alto do Castro al fundar, en las herramientas y en hierro viejo;
  - cada reparación gasta algo, y el herrero malo pierde el 40 % y el bueno el 10 %;
  - conseguir hierro nuevo es comercio con otros castros, que espera a lo macro (0101 §3), así que con un herrero malo el hierro dura menos años.

  Es un puente natural hacia lo macro, no un muro.
- **La fragua a tiempo parcial (P1873):**
  - se ofrece a **una persona** con Metal ≥ 4 (reparar);
  - dedica el **20 % de su tiempo** (10–40 %, #20) a la fragua, que es de su casa y se hereda con ella (P137), y **sigue con su campo** [CONSENSO];
  - las otras casas le pagan con jornadas en su campo (*roga*) o con comida, con el trueque que ya existe;
  - **quien aprende a su lado aprende más deprisa** (habilidades, P137);
  - si muere sin aprendiz, «murió el último herrero» y las herramientas se van gastando.
- **Escena:**
  - la fragua encendida a la puerta de una casa, con su humo y su sonido;
  - quien va a llevarle la hoz en junio;
  - la hoz mellada que se ve en la mano (cuando el portátil vuelva a la persona).
- **Ficha y panel:** «Herramientas: un hacha buena, una hoz mellada, sin azuela»; en «Lo que toca» de junio, «Dos hoces melladas antes de la siega · Llevarlas a la fragua».
- **Núcleo:**
  - un sistema agregado nuevo, herramientas por casa (lo básico de O2 de `objetos-e-inventario.md`, sin piezas);
  - el factor de trabajo de la construcción, las zonas (leña) y la siega (el esfuerzo de la siega);
  - las habilidades (Metal, Madera);
  - la agenda (la franja de fragua).
- **El dilema:** ¿quién aprende la forja, con quién y a cambio de qué? ¿Reparar ahora o esperar a que se rompa? Y pagar al herrero, ¿con jornadas en julio, cuando más faltan?

### 3.6 El molino rotatorio (#7; P1880; pregunta 80)

- **Base:**
  - [DEBATIDO] la fecha: en algunas áreas del Noroeste en la segunda mitad del s. IV a. C., y general solo en los ss. I a. C.–I d. C.;
  - [RECONSTRUCCIÓN] la cifra: **×4** (×2–×10), es decir, para una casa de cinco, **de 1,5–3 horas de moler al día a 20–45 minutos**, y **de 1 a 2 horas libres al día de una persona por casa**;
  - **no sirve para la bellota**: el de vaivén se queda;
  - dos castros vecinos de Cuntis tienen «molinos circulares en las fincas» (`yacimientos.json`), sin fecha.
- **Cómo se consigue (si la respuesta a la 80 es la a):**
  - no está al empezar;
  - aparece como posibilidad cuando alguien del castro con Construcción (cantería) suficiente **ve uno** (quien llega de fuera, que ya existe, o la noticia de un vecino);
  - lo talla en piedra apropiada: dos discos de 30–44 cm, en **8 jornadas** (equilibrio, **sin fuente**);
  - **se repica** de vez en cuando (unas 2 jornadas al año, equilibrio).
- **Qué cambia:** la `molienda_diaria` de la casa pasa de media franja larga a **un cuarto** de franja (P1880), y las horas libres van a otra tarea (§4.3).
- **Escena:** la piedra que gira a la puerta o dentro; quien antes molía, ahora en el telar o en el campo.
- **Ficha:** «Moler: media hora al día (antes, dos)».
- **Núcleo:** la agenda (la duración de `moler`), la construcción (una obra pequeña o un objeto de la casa), las habilidades y la gente de fuera (lo que trae quien llega).
- **El dilema:** las 8 jornadas de un buen cantero, ¿para el molino de una casa o para la obra común? ¿Y a qué casa se le hace el primero?

### 3.7 Construir mejor: la casa de piedra y la experiencia (#17, #18, #19; P1879)

- **Base:**
  - [CONSENSO] la técnica: la casa de piedra en el Hierro II, aunque en Castrolandín, desde el s. II a. C., y antes [SIN VERIFICAR];
  - equilibrio y [RECONSTRUCCIÓN] las cifras: **150 jornadas frente a 90** de una cabaña, 27–50 t de piedra;
  - **los postes duran unos 20 años** (15–35), y un muro de piedra no se pudre: lo que se rehace es la cubierta;
  - [CONSENSO] la experiencia mejora la obra (de Torroso a la casa «normativizada»);
  - la paja y las glumas en el barro (#19), con base en León y como reconstrucción en Galicia.
- **La regla que falta (P1879):**
  - **la cabaña de postes envejece**: desde los 15 años, cada año, es más probable que los postes cedan y pida rehacerlos (unas 40 jornadas, equilibrio);
  - la casa de piedra solo pide la cubierta.

  Hoy solo existe `reparar_cubierta`.
- **Cómo se consigue:** como cualquier obra de casa, que la elige la casa (404, colocar) y la levantan los suyos con ayuda. La casa de piedra se rehace **en su sitio** (`old_hut_on`, ya existe). La yunta con una rastra acorta el acarreo de la piedra (`construccion.md`, tarea 5) [RECONSTRUCCIÓN].
- **Escena:** las hiladas que suben bloque a bloque (la visión); la cabaña vieja con los postes vencidos antes de que se rehaga.
- **Panel:** como el ahorro llega a los 20 años, el panel lo dice como proyección: «En piedra: 60 jornadas más ahora; os ahorra unas 40 cada 20 años y no se pudre».
- **Núcleo:** la construcción (la obra nueva casa de piedra, el envejecimiento de los postes y la calidad por nivel, P331).
- **El dilema:** invertir 150 jornadas en el año en que la previsión es mala, o esperar.
- **Pendiente de Iria:** `construccion.md`, pregunta 5 («¿la casa de piedra desde el primer día?»). Mientras no responda, la casa de piedra se ofrece **desde el año 10 de la partida** (P1879, equilibrio), con la marca [RECONSTRUCCIÓN] en el códice.

### 3.8 Especializar a tiempo parcial (#20; P1873; pregunta 79)

- **Base:** [CONSENSO] el herrero y el alfarero trabajaban **a tiempo parcial** y seguían con su campo; especializarse rendía en **calidad y duración, no en cantidad**; **no hay ninguna cifra**.
- **En el juego:**
  - la fragua (§3.5) y la alfarería fina son los dos oficios que se ofrecen a una persona;
  - el tejido es de todas las casas.
  - **Lo que da:** mejor calidad (P331) y menos material perdido; nunca más cantidad a costa del campo.
- **Lo que no:** a tiempo completo, como en *Manor Lords*, sería **licencia** hacia el 300 a. C. (Iria, implicación 5). Lo pregunto (79).

### 3.9 Organizar mejor: la roga, la yunta compartida y lo mandado (#21–#23; P1874, P1884)

- **La yunta compartida y la *roga* entre casas del castro** (#21, [RECONSTRUCCIÓN] por la etnografía de 1909): es la versión de dentro de la 103. Con 0103 entra en prosperar (§3.1), y pido apuntarlo en la pregunta 76 (P1884).
  - **La roga de la siega**, para llegar antes de la lluvia, **no** entra todavía, porque la siega va por calendario y no cambiaría nada (P1119).
- **Los turnos de pastor** (#22) ya existen (la vecera).
- **Lo mandado rinde menos (P1874, #23):**
  - [RECONSTRUCCIÓN] por analogía (Navarra, 1895): trabajar lo propio va entre un 7 y un 35 % más deprisa que un turno impuesto;
  - en el juego, el trabajo de un encargo **mandado** (750) o de una decisión **impuesta** (751) rinde **×0,8** (×0,65–×0,93).

  Es la razón histórica de 68 a: mandar existe, pero es la vía cara (§5.4).

---

## 4. Cómo encaja con sobrevivir y crecer

### 4.1 Prosperar es el margen del año malo (0016)

- 0016 y su calibración (`economia.md` §20, P1853–P1863) hacen que **el año malo mate a quien no se preparó**. Prosperar es la preparación de fondo, la que se hace en los años buenos:
  - **más tierra con la yunta** y **más por hectárea con el estiércol y las habas:** en un año normal sobra más, y eso va a la reserva (106) y a la casa;
  - **guardar mejor:** la reserva dura más, porque con la mitad de merma, 100 kg guardados en otoño son 94 en primavera en vez de 88;
  - **el mijo de seguro:** cuando la cebada viene mal, salva parte del año, y es la mejora que responde *durante* el año malo;
  - **la fragua:** las hoces sanas en la siega del año malo, cuando cada día de buen tiempo cuenta.
- **Pero no lo quita.** La mala cosecha grave sigue matando, menos. PE13 (prever salva al menos la mitad) sigue valiendo, y PR3 (§8) pide que con todas las mejoras del año 1 el hambre del año malo grave baje del 30 al 70 %, **nunca a cero**.
- **Y prosperar se puede perder en el año malo:** comerse el buey, vender la simiente de habas, no rozar porque nadie tiene fuerzas. Es el dilema de verdad: sobrevivir hoy o mañana.

### 4.2 Prosperar es crecer (pregunta 81)

Con más comida mueren menos críos y viejos y se aplazan menos bodas (P1853–P1855), así que el castro crece. Crecer pide más tierra: roturar (111) con la yunta, abrir el monte, y eso cierra la cadena con el monte y la obra común. El techo lo ponen la tierra y el monte. Si prosperar solo debe dar seguridad y riqueza sin más gente, o también más gente, es de rumbo: lo pregunto (81, ★ las dos).

**Decidido (0105 §5, 81 a):** las dos cosas, medidas por persona. **P1906 · La condición de Iria:** el crecimiento natural del castro que prospera se queda **en el tercio alto de la banda de PE8, sin salirse** (hoy, con el fondo × 1,0 de P1863, la banda es −0,5 a −0,05 % al año: el tercio alto es −0,20 a −0,05 %). Se juzga contra la banda y no contra la cifra, así que si PE8 se mueve al entrar las epidemias, el criterio se mueve con ella. Lo que gana el castro se ve sobre todo **en aguantar el año malo** (PR3) y en la comida por persona (PR2), no en gente. Si «todo» se pasa del borde, la palanca no es quitar comida sino el techo de la tierra abierta y la espera de las bodas (P1855); lo de más va a recintos nuevos o a gente que se va (Iria: los castros se amplían o se segregan), que es de lo macro.

### 4.3 El tiempo que se ahorra tiene que ir a algún sitio (P1876)

Una mejora que ahorra horas (el molino, la yunta) no se nota si esas horas se van en descanso sin más. Sin regla nueva, la agenda ya llena lo libre con lo que falta: campo, obra, leña, tejer. Lo que pido es **medirlo** (PR6): al menos el 60 % de lo ahorrado debe ir a trabajo, y el panel lo dice: «La yunta os dejó 18 jornadas: 10 en la obra, 8 en leña».

---

## 5. La vista de gestor, como en *Manor Lords*

### 5.1 Qué hace el jugador con el ratón (P1877)

Cuatro verbos, todos sin escribir (0098):

| Verbo | Con qué | Ejemplos de prosperar | Ya existe |
|---|---|---|---|
| **Colocar** | Una obra en el terreno | El granero junto a la casa, el cercado de invierno, la casa de piedra en el sitio de la cabaña, la fragua, el molino | Colocar (P1480), los sitios |
| **Marcar** | Una zona en el suelo | Rozar tojo para la cama, el campo nuevo que se rotura | Zonas (ADR 0055), el monte (720–722) |
| **Ofrecer** | Clic en una casa o una persona → «Ofrecer…» | La yunta, abonar, guardar en la espiga, habas en un campo, la fragua a una persona, llevar la hoz a reparar | Encargos, «ofrecer un campo» (`house_to_offer`) |
| **Proponer** | A la asamblea, con su tarjeta | Una norma de rotación del castro, el granero común, la obra común (110), roturar (111) | Asamblea, 101 |

**No hay «asignar».** Ver §5.4.

**La tarjeta de ofrecer** (0098 §1, ≤ 60 palabras; ejemplo, frases para Iria):

> **¿Domar una yunta?**
> Los de Burnus tienen dos novillos de tres años. Con yunta labrarían un tercio más de tierra.
> Saber ✓ · Tener ✓ · Querer: lo más probable, sí.
> [Proponérselo] · [Que la compartan con Clutamus] · [Dejarlo]
> Si no decides: dejarlo. · ¿Por qué?

**P1905 · Al principio, una de cada tres ofertas acaba en «no» (condición de Uxía, 0105 §4).** Si todo el mundo dice que sí, ofrecer es un trámite. Mientras ninguna casa del castro tenga esa mejora funcionando (nadie la ha visto dar), el sí de `yes_chance` se multiplica por `querer_novedad` **0,7** (0,6–0,8, equilibrio); cuando una casa ya la tiene con «Lo que dio» ≥ 10 %, el factor desaparece para esa mejora (es la otra cara de la imitación, P1875). Las razones del «no» van en el parte, con su porqué y sin cifras (frases para Iria): «No lo hemos visto hacer nunca», «No nos sobran brazos este año», «Los novillos son para comer», «Aún no nos fiamos». Los «no» seguros (en gris) no se ofrecen y no cuentan. Que una novedad cuesta que la acepten es una **propuesta** del estudio, sin base castreña propia.

### 5.2 Qué ve: capas y flujos (P1878)

- **En la escena, siempre (69 a):** la yunta arando, el montón de estiércol creciendo y los cestos al campo, el granero, la fragua encendida, las hiladas de piedra, el mijo verde en el campo de descanso. Son las escenas de §3, que pido a Xoán y al portátil.
- **Capas que se encienden con un botón**, como en *Manor Lords* (la referencia es la idea de mirar la tierra por capas, no su aspecto):
  - **El campo:** cada parcela con lo último que se sembró, si se abonó y lo que pide («descanso», «buena para cereal», «cansada»), y lo que dio el año pasado en palabras.
  - **Los flujos:** flechas finas, solo con la capa encendida: el tojo del monte al cercado, el estiércol al campo, el grano del campo a la era y al granero, la piedra de la cantera a la obra y lo que pasa de casa a casa (P1832).
  - **Herramientas y oficios:** un icono por casa (buenas, melladas, sin hoz) y la fragua.
- **Nada de cifras flotando:** la cifra está a un clic, en la ficha o en el panel.

### 5.3 Qué paneles necesita (P1876, P1877)

1. **«Cómo rinde el castro»** (pestaña nueva del panel del castro). Una fila por mejora:
   - qué casas la tienen (iconos);
   - **lo que dio este año, en una línea con la cifra del núcleo** («La yunta: 0,7 ha más · El estiércol: 140 kg más de cebada · La espiga: 60 kg menos perdidos»);
   - qué llave falta a las que no la tienen, con el botón «Ofrecer a…».

   «Lo que dio» es una **cuenta del núcleo sin azar** que compara con lo mismo sin la mejora (la misma fórmula con el otro factor). No es una estimación de la capa: así no miente (PR13).
2. **La ficha de la casa:** su yunta, sus herramientas en palabras, cómo guarda, sus campos (lo último sembrado y abonado), su oficio y las costumbres que ha adoptado y desde cuándo.
3. **La despensa:** la línea de la merma y la cosecha por hectárea de cada casa en la tabla (despensa v2, sin estados nuevos).
4. **«Lo que toca»** (P1845) con fuentes nuevas por estación:

   | Cuándo | Lo que toca |
   |---|---|
   | Otoño | Rozar tojo para la cama; domar |
   | Febrero | Arar y abonar |
   | Marzo y abril | Mijo, si la previsión es mala |
   | Junio | Hoces a la fragua |
   | Agosto | Guardar en la espiga |

### 5.4 El choque con 68 a y cómo lo resuelvo

En *Manor Lords* el jugador **asigna** familias a un taller o a una granja, y trabajan allí. Con 68 a (la gente decide, no hay control directo) eso es **mandar**. Hay cinco puntos donde chocaría:

| Lo que haría *Manor Lords* | Por qué choca | Cómo lo resuelvo |
|---|---|---|
| Asignar una casa a la fragua o a la yunta | Es un puesto fijo impuesto | **Ofrecer:** la casa (o la persona) acepta o no, con la misma respuesta de los encargos (`yes_chance`, los «no» seguros en gris) y lo que gana. Si acepta, es suyo **mientras le vaya bien**; si le va mal, lo deja y lo dice |
| Elegir el cultivo de cada campo | El campo es de la casa | La casa decide con su costumbre. El jugador **propone** la norma al castro (asamblea) u **ofrece** el cambio en un campo concreto, como excepción |
| Mandar llevar el estiércol, mover el ganado | Son tareas de la gente | Es una **costumbre** que se ofrece una vez; el trabajo lo pone la agenda sola, cada invierno |
| Construir donde quiere | — | Ya resuelto: la casa elige su obra (404), y la comunidad, las comunes (asamblea). El jugador coloca la propuesta |
| Subir la producción a golpe de clic | El castro no es una fábrica | Las mejoras tienen techo (tierra, tiempo, clima) y coste |

**Lo que hace que no sea mandar disfrazado:**
- la casa puede decir que no, y lo dice con su porqué;
- lo lleva ella y lo deja ella;
- **las demás la copian si la ven funcionar (P1875).** Esto es lo más interesante: el jugador elige **a quién convencer primero** (la casa con más confianza, la más imitada, la que más lo necesita), no a quién dar una orden.

**Mandar sigue existiendo, pero cuesta más:** mandar tras un «no» (750) e imponer (751) cuestan prestigio, como hoy, y además **lo mandado rinde ×0,8** (P1874, #23). Es la vía cara, con base histórica, no la normal.

**La otra postura,** asignar como en *Manor Lords* (más directo y más rápido de jugar), sería licencia frente a 68 a. La llevo en la pregunta 78 para que el director la vea, con la ★ en ofrecer.

### 5.5 El ritmo (72)

Prosperar aporta sobre todo decisiones de **invierno y de los huecos**: domar, rozar, el estiércol, la rotación y el granero. Son justo los días sin nada que decidir que medimos (CH12). Calculo 1–3 tarjetas por estación a ×2 (PR7), que caben en el «algo cada 5 minutos». «Lo importante cada 20 minutos» sigue siendo la asamblea, la comida, el robo y los pleitos.

---

## 6. Interacción con otros sistemas

| Sistema | Qué lee o cambia | Mejora |
|---|---|---|
| Comida (`FoodSystem`) | La superficie por jornadas (P1866), la cosecha por campo (abonado, rotación), la merma por casa (P1868), el cultivo de cada casa | 3.1–3.4 |
| Ganado | El buey de trabajo fuera de la matanza; las vacas de invierno junto a la casa; la leche de las vacas que aran | 3.1, 3.3 |
| Monte | `rozar` da tojo; campo abierto (`field_open_share`); 111 roturar; la memoria del campo junto a su suelo | 3.1, 3.3, 3.4 |
| Zonas y encargos | Ofrecer (la respuesta de las casas); zona de rozar; P1874 en 750 | todas |
| Agenda | `labrar` con yunta, acarrear estiércol, la franja de fragua, `moler` más corto | 3.1, 3.3, 3.5, 3.6 |
| Habilidades | Las llaves de saber; la calidad (P331); aprender junto al maestro | 3.1, 3.5, 3.6, 3.8 |
| Construcción | Granero, cercado, casa de piedra, envejecimiento de los postes, molino, fragua; el factor de las herramientas | 3.2, 3.5–3.7 |
| Asamblea y mando | Norma de rotación; obra común; 751 rinde ×0,8; la confianza decide la imitación | 3.4, 3.9, P1875 |
| Despensa (v2) | La merma y la cosecha por hectárea, en palabras y en kilos (una sola cuenta) | 3.2, 3.3 |
| Trueque | Pagar al herrero; el mijo y las habas como bienes | 3.5 |
| Gente de fuera | Quien trae el molino o un oficio | 3.6 |
| Demografía (0016) | Más comida, menos muertes del hambre; crecer | §4 |

---

## 7. El orden de trabajo (P1882)

**La regla:** primero lo de más efecto y más base, y lo que ya tiene medio sistema; dentro del plan de `dominar-el-castro.md` §5 y sin adelantar los pleitos (71 a).

**Lo que cambia en ese plan:** 0103 deja en pausa Una vida, así que **los botones de Una vida de las semanas 4–5 y «Una vida por dentro» de la semana 6 salen del plan**, y ese hueco es para prosperar.

| Orden | Mejora | Por qué en este puesto | Cuándo |
|---|---|---|---|
| — | Datos y medida previa: parámetros de §3 en `data/` con su fuente (Iria y Roi); herramienta `galsim_prosper_criteria` con jugadores «nunca», «todo» y «uno a uno» (Antía, con PR1–PR13) | Sin medir no se integra | Semanas 2–3, en paralelo y sin código de reglas |
| **1** | **Arar con bueyes** y la tierra por jornadas (3.1) | La de más efecto; [CONSENSO] la tracción; abre roturar | **Semanas 4–5**, junto con 111 roturar, que ya estaba en el plan |
| **2** | **Guardar mejor** y el granero de familia (3.2) | [CONSENSO] la práctica; la más barata (un factor por casa y una obra); se ve en la despensa | Semanas 4–5 (pequeña) |
| **3** | **Abonar** con estiércol y la cama de tojo (3.3) | Cierra la cadena monte–ganado–campo; las cifras de Columela | Semana 6 |
| **Hito 5** | **Vídeo «El castro que rinde»:** la yunta en febrero, el montón de estiércol y los cestos, el granero, y el panel «Cómo rinde» de una casa frente a otra | | ≈ semana 6 |
| **4** | **Rotar con habas y el mijo de seguro** (3.4) | [CONSENSO] los cultivos; responde al año malo; pide el cultivo por casa (cambio grande en la comida, hay que medir C1–C9 otra vez) | Semanas 7–8 |
| **5** | **Herramientas por casa y la fragua a tiempo parcial** (3.5, 3.8) | Lo pide la visión; sistema nuevo (agregado); depende de la 82 y la 79 | Semanas 8–9 |
| **6** | **La casa de piedra** y los postes que envejecen (3.7) | Efecto a largo plazo; depende de la respuesta de Iria | Semana 10 |
| **7** | **El molino rotatorio** (3.6) | [DEBATIDO]; depende de la 80 | Después, si la 80 lo deja |
| Siempre | **La imitación** (P1875) y **lo mandado ×0,8** (P1874) | Son la respuesta a 68 a; la imitación va con la primera mejora | Con la 1 |

Los días los pone Antía. El arte (yunta, estiércol, granero, fragua y estados del campo) lo estima Xoán, en paralelo con 0095.

---

## 8. Métricas para comprobarlo en la simulación (P1881; todas sin medir)

Con `galsim_prosper_criteria` (propuesta para Antía): 100 partidas por tanda, la misma semilla con y sin cada mejora, y jugadores automáticos «nunca», «todo» (adopta cada mejora del año 1 en cuanto puede) y «uno a uno» (todas menos una).

| N.º | Qué | Objetivo |
|---|---|---|
| PR1 | Cada mejora mueve su variable dentro de lo de Iria | Yunta: 25–45 jornadas/ha frente a 40–90 · abonado y rotación juntos ≤ ×1,5 · merma 5–25 % · molino: moler 20–45 min por casa |
| PR2 | Las del año 1 juntas (3.1–3.4) frente a «nunca» | +25–60 % de comida por persona a los 10 años |
| PR3 | El año malo grave con ellas | Muertes de hambre −30 a −70 % frente a «nunca»; nunca 0 en todas las partidas; dos años malos seguidos siguen dejando huella |
| PR4 | Ninguna domina | Quitar una cualquiera pierde ≤ 50 % de la ganancia total; cada una tiene al menos un caso medido en que no compensa (la casa de dos sin campo, la yunta) |
| PR5 | Sin jugador, despacio | A los 20 años, 1–3 mejoras en la mitad de las casas; con «todo», 4–6 en 5 años |
| PR6 | El tiempo ahorrado se usa | ≥ 60 % de las horas liberadas va a trabajo |
| PR7 | Ritmo | 1–3 tarjetas de prosperar por estación a ×2 (≤ 5); bajan los días sin nada que decidir de invierno (CH12) |
| PR8 | Crecimiento | (81 a, P1906) «todo» crece más que «nunca»; su crecimiento natural, años 13–50, en el tercio alto de la banda de PE8 (hoy −0,20 a −0,05 %) en ≥ 80 % de las partidas, y **por encima del borde alto en 0** (AVISO hasta +0,05 sobre el borde); nunca por encima del techo de la tierra abierta |
| PR14 | El «no» de las primeras ofertas (P1905) | Jugador «todo», años 1–3: de las ofertas hechas (sin las grises), 33–55 % acaban en «no»; cada una con su porqué en el parte (0 sin razón); desde que una casa la tiene funcionando, el «no» de esa mejora baja ≥ 10 puntos |
| PR15 | Lo ganado es por persona (81 a) | Comida guardada por persona a la siega y muertes de hambre del año malo por persona, «todo» frente a «nunca»: mejor en ≥ 90 % de las partidas |
| PR9 | La imitación | Una mejora que da ≥ 10 % la copia al menos una casa en 2 años en ≥ 50 % de las partidas; una que no da, ≤ 10 % |
| PR10 | Lo mandado | El trabajo mandado rinde ×0,8 medido (×0,65–×0,93) |
| PR11 | Tarjetas | TJ de 0098: ≤ 60 palabras y 1–2 clics |
| PR12 | Coste | Todo lo nuevo, ≤ 100 ns por persona y día (ADR 0041), herramientas incluidas |
| PR13 | «Lo que dio» no miente | Frente a la misma semilla sin la mejora, error ≤ 20 % |

---

## 9. Riesgos

- **Malthus:** si todo lo ganado se convierte en gente, el jugador nunca se siente más rico, solo más grande. Por eso la 81, y por eso PR2 se mide por persona.
- **Una jugada ganadora:** si la yunta lo es (×2 de tierra sin techo), todo el juego es «yunta a todos». PR4, los techos de P1866 y el coste del buey lo vigilan.
- **Cifras débiles:** casi ninguna es castreña (Iria §1). El códice lo dice y el panel no presenta como medida lo que es analogía (la condición de Iria en 0098).
- **El cultivo por casa** (3.4) toca la comida a fondo: rehay que medir C1–C9, DV y la calibración de 0016. Por eso va cuarto y no primero.
- **El hierro sin comercio:** con lo de fuera congelado, un castro con un herrero malo se queda sin hierro sin poder hacer nada. Mientras no haya comercio, el montón de la fundación debe llegar para unos 15 años con un herrero corriente (equilibrio).
- **Más paneles:** «Cómo rinde» y las capas son interfaz nueva. Deben estar plegados y a un clic (65 a).
- **Mandar disfrazado:** si ofrecer sale «sí» casi siempre, es asignar con otro nombre. La respuesta de la casa debe poder ser «no» con su porqué (PR9 y la medida de ofrecer).
- **La pausa de 0098:** 0103 hace la excepción solo para prosperar; nada de esto debe frenar el hito 3 ni los pleitos.

---

## 10. Lo que queda fuera (P1883)

Con Iria (§2 y «Lo que no es una mejora disponible»), **no entra en ninguna época prerromana**:
- el hórreo como el de hoy (ni su nombre ni su forma);
- el molino de agua;
- la guadaña de siega;
- la sierra y los clavos en la obra hacia el 300 a. C.;
- el carro con ruedas (sin prueba);
- el centeno y el castaño como cultivos;
- maíz, patata y judía;
- las tijeras de esquilar antes de la fase final;
- el torno rápido;
- la moneda.

**Solo como avance tardío, con su marca:**
- el granero elevado de madera, sin forma de hórreo (#15);
- el almacén de piedra circular, desde finales del s. II a. C. (#16);
- la reja de hierro, de la fase final y sin hallazgo gallego leído (#2).

---

## 11. Preguntas para el director (78–82, en `pendientes.md`)

78. **¿Cómo llega una mejora a las casas?** (★ a: se ofrece a una casa, que acepta o no, y las demás la copian si la ven funcionar; lo común, por la asamblea. b: asignar casas a un puesto fijo, como en *Manor Lords*, licencia frente a 68 a. c: solo por normas de la asamblea para todo el castro.)
79. **¿Forja a tiempo completo?** (★ a: no, a tiempo parcial, 10–40 % de su tiempo, y las otras casas le pagan con jornadas o comida. b: a tiempo completo como licencia creativa, con su nota en el códice. c: sin especialistas: cada casa arregla lo suyo.)
80. **¿Molino rotatorio en la partida del 300 a. C.?** (★ a: como novedad rara que llega con alguien que lo ha visto, marcada [DEBATIDO]. b: desde el año 1 para todos, licencia. c: no hasta la fase final, ss. II–I a. C.)
81. **¿En qué se nota prosperar a largo plazo?** (★ a: en las dos cosas, se come y se guarda mejor y el castro crece algo hasta el techo de la tierra. b: solo en seguridad y riqueza, sin más gente. c: sobre todo en gente.)
82. **¿Las herramientas, cómo?** (★ a: por casa y en palabras, sin piezas sueltas mientras la primera persona está en pausa. b: piezas con sitio, como en `objetos-e-inventario.md`. c: sin herramientas, solo la habilidad.)

---

## 12. Provisionales de detalle (P1864–P1884; 0020 §2; sin medir)

En [`provisionales.md`](../decisiones/provisionales.md):

| N.º | Qué |
|---|---|
| P1864 | Las tres llaves (saber, tener, querer) y el ciclo de una mejora; sin árbol de puntos |
| P1865 | La base de hoy es la costumbre del año 1 |
| P1866 | La tierra de una casa sale de sus jornadas de labranza, con tres techos |
| P1867 | La yunta: dos reses de 3–5 años, domar en invierno, el buey fuera de la matanza, la yunta compartida |
| P1868 | La merma del grano por casa según cómo guarda |
| P1869 | Abonar con el ganado de invierno y la cama de tojo: ×1,25 |
| P1870 | La tierra recuerda lo último sembrado: ×1,2 tras habas, ×0,85 cereal sobre cereal |
| P1871 | El mijo de seguro: la tarjeta de marzo–abril |
| P1872 | Herramientas por casa en palabras; mellada ×0,8, sin ella ×0,6; el hierro, un montón que se gasta |
| P1873 | La fragua a tiempo parcial, ofrecida a una persona |
| P1874 | Lo mandado e impuesto rinde ×0,8 |
| P1875 | Las casas copian lo que ven funcionar |
| P1876 | «Lo que dio», una cuenta del núcleo sin azar; el tiempo ahorrado, medido |
| P1877 | Los cuatro verbos del ratón y los paneles |
| P1878 | Las capas: campo, flujos, herramientas |
| P1879 | La casa de piedra como inversión y los postes que envejecen; desde el año 10 mientras Iria no responda |
| P1880 | El molino rotatorio (si 80 a): cómo aparece, ×4, no para la bellota |
| P1881 | Métricas PR1–PR13 |
| P1882 | El orden de trabajo y el hito 5 |
| P1883 | Lo que queda fuera y lo tardío |
| P1884 | La yunta compartida entre casas del castro es la parte de dentro de la 76 c |
| P1905 | (0105) Al principio, una de cada tres ofertas acaba en «no»: `querer_novedad` 0,7 hasta que una casa la tenga funcionando; PR14 (§5.1) |
| P1906 | (0105) El crecimiento de quien prospera, en el tercio alto de PE8 y no fuera; PR8 y PR15 (§4.2) |

### Detalle de las que no tienen su cifra arriba

- **P1875 · La imitación.** El primer día de cada estación, cada casa que no tiene una mejora mira a las que sí:
  - si alguna sacó **≥ 10 %** con ella (la misma cuenta de «Lo que dio») y la casa tiene las llaves de saber y tener, la adopta con probabilidad `imitar_base` 0,15 (equilibrio);
  - el 0,15 se multiplica por ×2 si la casa que lo hizo es pariente o tiene su confianza alta, y por ×0,5 si su carácter es de guardar (`generosity_of`, hasta que exista la personalidad de 5 ejes);
  - sin jugador también pasa, pero solo arranca si una casa lo prueba sola: `probar_sola` 0,02 por estación (equilibrio);
  - **Propuesta** sin base histórica propia. Que las innovaciones se extienden por imitación es una idea general, y no la presento como dato del castro.
- **P1876 · «Lo que dio».** Es una función pura del último día: la misma fórmula del núcleo con el factor de costumbre. No se guarda ni entra en la huella, como `projection` de la despensa.
- **P1877 · Ofrecer.**
  - La respuesta es la de los encargos (`yes_chance` × lo que gana la casa, en palabras), con los «no» seguros en gris (sin brazos, sin la res, de duelo, en pleito).
  - Un «sí» dura **hasta que le vaya mal dos años seguidos** (equilibrio), y entonces la casa lo deja y lo dice en Novedades.
  - Ofrecer lo mismo a la misma casa tras un «no» espera una estación.
