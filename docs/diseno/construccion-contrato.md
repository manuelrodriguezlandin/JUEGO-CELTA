# Construcción · Contrato técnico de la etapa 1 (para Antía)

_Roi (jugabilidad), 16-12-2026. Encargo de Breogán tras [0040](../decisiones/0040-mundo-libre-tutorial-prioridades-y-sonido-real.md) §4: la construcción (fase 2) es lo siguiente en mecánicas (0024 §3). Es la parte de [`construccion.md`](construccion.md) que se programa primero en el núcleo. El diseño completo (libro de planos, ayuda inteligente, bloque a bloque, primera persona) sigue en aquel documento; aquí solo va **qué hace la etapa 1, qué lee del mundo y qué le da**._

**Cómo leerlo.**
- **Decidido:** lo que lleva su decisión (0014 §5, 0015, 0018 §4–§6, 0024 §1, 0032 §4, 0034: 4.1a, 4.2a, 4.3a y 15a) y las provisionales ya aplicadas de `construccion.md` (P57–P68, P141–P147, P153–P155).
- **Provisional:** el detalle nuevo de este documento, **P306–P320** (tabla en §12 y en `decisiones/provisionales.md`).
- **La forma es de Antía:** nombres de clases, estructuras, empaquetado de parámetros y cómo se guarda. Donde propongo un nombre en inglés es solo para entendernos.
- **Revisado contra `sim/include/galsim/`** del 16-12 (main, `5d5fa91`): agenda, habilidades, comida, asamblea, órdenes y sucesos. Lo que pone «no existe» no existe hoy.

---

## 0. En una frase

Un **sistema nuevo del mundo** (`ConstructionSystem`), encendido solo en el castro del jugador como la comida y las habilidades, que cada día **lee de la agenda quién está construyendo**, lo convierte en **horas de obra** según su habilidad y su hambre, las reparte entre las **tareas** de las obras abiertas y lleva el **estado de cada vivienda**: en obra, habitable, acabada, gotea, en ruina. Da al resto del núcleo el dato que hoy falta: **qué casa tiene techo** (P267 de la campaña, indicador `sin_techo` de la asamblea).

## 1. Qué entra en la etapa 1 y qué no (provisional, P306)

**Lo mínimo con sentido** es lo que vive Castrolandín el primer año: cada casa termina su **cabaña de postes, entramado y barro con cubierta vegetal**, y mientras tanto duerme donde puede. Con eso ya hay decisiones de verdad («¿techo o campo primero?», quién dirige, qué casa va antes) y consecuencias visibles (quién duerme bajo techo en octubre, una cubierta mal atada que gotea a los seis años).

| Entra (etapa 1) | Queda para después (§11) |
|---|---|
| **Cabaña perecedera** (catálogo §4.4 de `construccion.md`): 13 tareas, sus materiales y fuentes, quién las hace | Casa circular de piedra, cantera, celdas del muro (etapa 3) |
| **Abrigo provisional** (P64): una obra de 3 jornadas | Efectos del abrigo y del castro viejo en el descanso y el ánimo (cuando existan) |
| **Reparar la cubierta** y envejecer los postes; daño de los temporales | Fosas, granero y pérdidas del almacén por sitio (etapa 2) |
| **Estado de vivienda** de cada casa y **dónde duerme** (P64), como estado y suceso | Paciencia del castro viejo, apretura (sin sistema de ánimo todavía) |
| **Norma 100** («¿Techo o campo primero?») ejecutada, con su coste en la siembra | Obra común de la norma 110 (parapeto, fosas, cercado): **etapa 1b** si da tiempo; si no, etapa 2 |
| Ayuda entre parientes en la obra (sin cuenta de *roga* todavía) | Cuenta de jornadas entre casas (0018 §6) y dilema 202 (etapa 2) |
| Órdenes 400–403 (sugerir obra, prioridad, quién dirige, pausar) | Libro de planos completo, ayuda inteligente con terreno (etapa 5, necesita el mapa) |
| Herramientas **listadas** por tarea y dadas por presentes | Herramientas que se fabrican y se gastan (etapa 4) |

## 2. Piezas

| Pieza | Qué es | Ejemplo |
|---|---|---|
| **Tipo de obra** | Entrada del catálogo en `data/construccion.json`: sus tareas, medidas, materiales y vida | `cabana_perecedera`, `abrigo`, `reparar_cubierta` |
| **Obra** | Una obra concreta en el mundo: tipo, dueña, sitio, medidas, materiales elegidos, estado de cada tarea, quién dirige, prioridad | «La cabaña de la casa de Clutamus», obra n.º 7 |
| **Tarea** | Un trozo de la cadena de `construccion.md` §7.2 con sus jornadas, su habilidad, sus requisitos y su lugar | `levantar_armazon`: 16 jornadas, Madera 6, tras `cortar_postes` y `agujeros` |
| **Material** | Lo que pide una tarea y de dónde sale (fuente, distancia, estación) | Brezo del monte, 40–80 cargas |
| **Vivienda** | Una obra de casa ya habitable: tiene dueña y **componentes** que envejecen (cubierta, postes, barro) | Cubierta al 62 % («buena»), postes al 90 % |
| **Estado de vivienda de una casa** | Dónde duerme cada casa: castro viejo, abrigo, con parientes, propia habitable, propia acabada | «En el castro viejo; sube cada día» |

**Registro de obras** (forma de Antía): ids densos que no se reutilizan, las acabadas y arruinadas se conservan (como `People` y `Settlements`), para que la crónica y Unreal puedan citar «la cabaña n.º 7» años después.

## 3. Datos: `data/construccion.json`

### 3.1 Forma

Convención de `data/README.md`: `esquema: "construccion"`, `version`, `registros` con `id`, `tipo`, `certeza` y `fuentes` (no hacen falta con `certeza: "equilibrio"`). Códigos fijos que solo se añaden (Unreal asocia cada código a un modelo, una animación y un sonido).

| `tipo` | Campos propios |
|---|---|
| `obra` | `codigo`, `nombre`, `clase` (`casa`, `abrigo`, `reparacion`, `comun`), `epocas`, `medidas` (`diametro_interior_m`: mín., máx. y por defecto), `cubiertas` (materiales posibles), `tareas` (ids en orden), `habitable_tras` y `techo_tras` (ids), `componentes` (vida en años, mín.–máx.), `capacidad_m2_persona` |
| `tarea` | `codigo`, `nombre`, `jornadas` (para el diámetro por defecto), `escala` (`fija`, `perimetro`, `superficie`: cómo cambia con el diámetro), `requiere` (ids), `habilidad` y `tarea_habilidad` (de `habilidades.json`, que da la dificultad), `esfuerzo`, `edad_min`, `max_personas`, `lugar` (código de lugar de la agenda), `herramientas`, `materiales` (id y cantidad), `parte_acarreo` |
| `material` | `codigo`, `nombre`, `fuente`, `unidad`, `carga_kg` (lo que lleva una persona por viaje), `meses` (cuándo se puede sacar) |
| `fuente` | `codigo`, `nombre`, `lugar` (de la agenda), `distancia_m` por castro (Castrolandín, de momento) |
| `herramienta` | `codigo`, `nombre`, `habilidad` (quién la hace, para la etapa 4) |
| `solar` | Castro, `x_dm`, `y_dm`, `diametro_max_dm`: los sitios que una casa elige sola si el jugador no le da uno (P319) |
| `parametro` | Los de §4.7, con su gemelo en `tools/validar_datos.py` (`kParameters`) |

### 3.2 Ejemplo (recortado; cifras de equilibrio, revisión de Iria pendiente en §13)

```json
{"esquema": "construccion", "version": 1, "registros": [
 {"id": "cabana_perecedera", "tipo": "obra", "codigo": 1, "nombre": "Cabaña de postes y barro", "clase": "casa",
  "epocas": ["hierro_ii"], "medidas": {"diametro_interior_m": {"minimo": 3, "maximo": 5.5, "defecto": 4}},
  "cubiertas": ["paja_trigo_cebada", "brezo", "retama", "junco"],
  "tareas": ["replanteo", "desbroce", "agujeros_zanja", "cortar_postes", "levantar_armazon", "recoger_cubierta",
             "atar_cubierta", "cortar_varas", "tejer_paredes", "sacar_barro", "mantear", "suelo_hogar", "puerta"],
  "techo_tras": ["levantar_armazon", "atar_cubierta"],
  "habitable_tras": ["levantar_armazon", "atar_cubierta", "tejer_paredes"],
  "componentes": {"cubierta": {"anios": 12, "minimo": 8, "maximo": 20}, "postes": {"anios": 15, "minimo": 10, "maximo": 25}},
  "capacidad_m2_persona": 2.5,
  "certeza": "reconstruccion", "fuentes": ["parcero_garcia_armada_2009"],
  "documento": "docs/historia/castros/castrolandin.md",
  "nota": "Cabaña perecedera hacia el 300 a. C. [RECONSTRUCCIÓN] (§3.3); 90 jornadas (40–150) de equilibrio (trabajo-tiempos-y-rendimientos.md §7.1). Cubierta: postes con viga perimetral (condición de Iria, construccion.md §10.1, 2)."},

 {"id": "atar_cubierta", "tipo": "tarea", "codigo": 7, "nombre": "Atar la cubierta", "jornadas": 12, "escala": "superficie",
  "requiere": ["levantar_armazon", "recoger_cubierta"], "habilidad": "construccion", "tarea_habilidad": "cubierta",
  "esfuerzo": "destreza", "edad_min": 12, "max_personas": 4, "lugar": "croa",
  "herramientas": ["cuerda", "escalera"], "materiales": [], "parte_acarreo": 0,
  "certeza": "equilibrio", "documento": "docs/diseno/construccion.md",
  "nota": "Tarea 10 de §7.2 (la parte de colocar y atar). Cubierta cónica vegetal [DEBATIDO, la más aceptada]."},

 {"id": "recoger_cubierta", "tipo": "tarea", "codigo": 6, "nombre": "Cortar y acarrear la cubierta", "jornadas": 13, "escala": "superficie",
  "requiere": ["replanteo"], "habilidad": "construccion", "tarea_habilidad": "mover_tierra",
  "esfuerzo": "fuerza", "edad_min": 12, "max_personas": 6, "lugar": "pasto_monte",
  "herramientas": ["hoz", "cuerda"], "materiales": [{"material": "@cubierta", "cantidad": 60}], "parte_acarreo": 0.5,
  "certeza": "equilibrio", "documento": "docs/diseno/construccion.md"},

 {"id": "brezo", "tipo": "material", "codigo": 3, "nombre": "Brezo", "fuente": "monte_bajo", "unidad": "carga",
  "carga_kg": 25, "meses": [1,2,3,4,5,6,7,8,9,10,11,12],
  "certeza": "reconstruccion", "fuentes": ["izco_brezales_2006"],
  "documento": "docs/historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md",
  "nota": "Brezales y roza del monte en Galicia (Izco et al. 2006). Cubierta del primer año (§7.1 bis, 3). Dura algo menos que la paja (§7.1 bis, 5). Iria, 16-12."},

 {"id": "paja_trigo_cebada", "tipo": "material", "codigo": 2, "nombre": "Paja de trigo o cebada", "fuente": "campos",
  "unidad": "carga", "carga_kg": 20, "meses": [7,8,9,10],
  "certeza": "reconstruccion", "fuentes": ["martin_seijo_2015"],
  "documento": "docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md",
  "nota": "Solo tras la siega; en el resto del año, lo que quede guardado (etapa 2). Paja guardada al empezar la fundación: 0 (trabajo-tiempos-y-rendimientos.md §7.1 bis, 3). Sin colmo de centeno. Iria, 16-12."},

 {"id": "monte_bajo", "tipo": "fuente", "codigo": 2, "nombre": "Monte de brezo y retama", "lugar": "pasto_monte",
  "distancia_m": {"castrolandin": 300}, "certeza": "reconstruccion", "fuentes": ["martin_seijo_2008"],
  "documento": "docs/historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md",
  "nota": "300 m (100–800), reconstrucción sin medida (§7.1 bis, 4). Barrero 100 m (0–300), robledal 500 m (150–1000), juncal 300 m (250–900). Iria, 16-12."},

 {"id": "horas_jornada", "tipo": "parametro", "valor": 9, "minimo": 8, "maximo": 10, "unidad": "horas",
  "certeza": "equilibrio", "documento": "docs/historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md",
  "nota": "Una jornada de las tablas son 9 horas de trabajo (P309)."}
]}
```

- `"@cubierta"` es el material que eligió el plano (P319); el validador comprueba que todo material citado exista y que cada `@` sea una elección del tipo de obra.
- `"escala"`: `perimetro` multiplica las jornadas por diámetro / diámetro por defecto; `superficie`, por su cuadrado. Una cabaña de 5,5 m cuesta así casi el doble de cubierta que una de 4 m.

### 3.3 La cabaña, tarea por tarea (provisional, P307)

Reparto de las 90 jornadas de `construccion.md` §7.3 (postes y armazón 30, cubierta 25, entramado y manteado 22, lo demás 13), separando **preparar** (en el bosque, el monte o el barrero, puede ir por delante) de **montar** (en la croa, en orden). Los números de la columna «§7.2» son los de la cadena del diseño.

| Cód. | Tarea | §7.2 | Jornadas (4 m) | Escala | Requiere | Habilidad (dificultad) | Lugar | Herramientas | Materiales (equilibrio, → Iria) |
|---|---|---|---|---|---|---|---|---|---|
| 1 | Replanteo | 1 | 0,5 | fija | — | Construcción, replanteo (4) | croa | estacas, cuerda | — |
| 2 | Desbroce | 2 | 2 | superficie | 1 | Madera, leña (2) | croa | hacha de hierro, palanca | — |
| 3 | Agujeros de poste y zanja | 3 | 4 | perímetro | 2 | Construcción, mover tierra (2) | croa | palo de cavar, laya, cestos | — |
| 4 | Cortar y acarrear postes y varas del armazón | 9 | 14 | perímetro | 1 | Madera, labrar (5) | bosque | hacha, azuela, cuñas | 12–16 postes de roble (15–20 cm × 2,3–2,6 m, ≈ 60 kg: dos personas o arrastre), viga perimetral en 5–7 piezas, 12–16 cabrios de 3,7–4,1 m y 2–3 haces de varas para los anillos de la cubierta |
| 5 | Levantar el armazón | 9 | 16 | perímetro | 3, 4 | Madera, vigas y ensambles (6) | croa | azuela, cuerda | — |
| 6 | Cortar y acarrear la cubierta | 10 | 13 | superficie | 1 | Construcción, mover tierra (2) | pasto_monte o campos | hoz, cuerda | 35–65 cargas (0,8–1,4 t) para 30–40 m² |
| 7 | Atar la cubierta | 10 | 12 | superficie | 5, 6 | Construcción, cubierta (5) | croa | cuerda, escalera de tronco con muescas | vencejos (varas retorcidas) o cuerda vegetal; sin clavos |
| 8 | Cortar varas para las paredes | 8 | 4 | perímetro | 1 | Madera, leña (2) | bosque | hacha, hoz | 15–25 haces de avellano (≈ 45–50 estacas y ≈ 300 varas) |
| 9 | Tejer las paredes | 8 | 6 | perímetro | 5, 8 | Construcción, barro y entramado (3) | croa | — | — |
| 10 | Sacar y pisar el barro | 6 | 5 | perímetro | 1 | Construcción, barro y entramado (3) | barrero (lugar nuevo, al final de la lista) | laya, cestos | 1,6–2,4 m³ para las paredes (3–4,5 t húmedo), tierra del cerro (xabre) y de los agujeros; paja picada, heno o estiércol, y agua |
| 11 | Mantear el barro | 8 | 7 | perímetro | 7, 9, 10 | Construcción, barro y entramado (3) | croa | — | — |
| 12 | Suelo y hogar | 12 | 4 | superficie | 7 | Construcción, suelo y revoco (3) | croa | pisón | arcilla, 3–5 losas |
| 13 | Puerta y umbral | 13 | 2,5 | fija | 9 | Madera, labrar (5) | croa | azuela, cuñas | tablas rajadas con cuñas (sin sierra) o varas tejidas, losa de umbral |
| | **Total** | | **90** | | | | | | |

- **Materiales y herramientas (Iria, 16-12):** cifras de la columna de materiales pasadas a reconstrucción con su cálculo en [`trabajo-tiempos-y-rendimientos.md` §7.1 bis](../historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md). Lo que más pesa es el **barro** (3–5 t con el suelo), no la cubierta. Herramientas de hierro verosímiles hacia el 300 a. C.: hacha, azuela, hoz o podón y escoplo; de madera: palo de cavar, laya, pala, pisón, cuñas, mazo y palanca. **Sin sierra ni clavos.** La cubierta de 4 m es de **30–40 m²** (no 40–55, que era de la casa de piedra).
- **Techo** = armazón y cubierta (5 y 7). **Habitable** = techo y paredes tejidas (5, 7 y 9): el barro y el hogar se hacen viviendo dentro. Son 71,5 de 90 jornadas, **un 79 %** (P308). Sustituye al 55 % de P65, que era una cifra; ahora lo dice la secuencia de tareas. El manteado va tras la cubierta, como pidió Iria (el barro se seca mejor bajo techo; `construccion.md` §10.1, 2).
- **Abrigo** (obra 2, P64): tres tareas, 3 jornadas en total (cortar ramas y varas 1, armar 1, cubrir con brezo, helecho o tepes 1); habitable al acabar; vida 120–200 días.
- **Reparar la cubierta** (obra 3): tareas 6 y 7 con las jornadas multiplicadas por lo que falte de la cubierta (de 0 a 1).

## 4. Cómo funciona un día (provisional, P309–P315)

El sistema va **detrás de las habilidades** en el orden del mundo (agenda → asamblea → comida → habilidades → construcción), así que lee la agenda y las habilidades de hoy.

### 4.1 Quién trabaja y cuánto rinde (P309)

- **Quién:** cada persona del castro del jugador cuya franja de mañana o tarde dice `construir` (actividad 10). La agenda sigue siendo salida pura: la construcción solo la lee.
- **Horas:** `slot_minutes(franja, mes)` / 60.
- **Rendimiento:** horas × `work_factor` de la comida (hambre y ración) × rendimiento de su nivel en la habilidad de la tarea (P132, con `peso_maestria`), **dividido por el de un nivel 4**. Las jornadas de las tablas son, por tanto, jornadas de 9 horas de alguien corriente (nivel 4). Un maestro (7) rinde un 25 % más; una aprendiza (1), un 35 % menos (con el peso 0,8 de Construcción).
- **Práctica:** la da ya `SkillsSystem` con la regla `practica_construir` (P175). **No se duplica.** En la etapa 2, la práctica podrá salir de la tarea real (para que el que ata la cubierta aprenda cubierta); hoy la mezcla fija de `habilidades.json` basta.

### 4.2 A qué obra va cada uno (P310)

Cada persona que construye, en orden de id:
1. **La obra de su casa** que tenga una tarea disponible (requisitos hechos, trabajo pendiente, material de temporada y menos de `max_personas` en ella hoy). Si su casa tiene varias, la de más prioridad.
2. Si no hay: **la obra de una casa pariente sin techo**, la del parentesco más cercano (`kinship`, como mucho primos, generaciones ≤ 4), y si empatan, la más atrasada. Es la ayuda que pide §6.4 de `construccion.md`; la cuenta de jornadas llega en la etapa 2.
3. Si tampoco: **la obra común** abierta (etapa 1b).
4. Si nada: la franja se pierde (se anota en el contador de horas perdidas; ver K5). La agenda debería evitarlo (§5.1).

**Qué tarea toma dentro de la obra:**
- **Quien dirige** (§4.3), la disponible de **más dificultad**.
- **Los demás**, la primera disponible, en el orden del tipo de obra, en la que su nivel llegue a la dificultad menos 2 (P144); si no llegan a ninguna, la de menos dificultad.
- **Varias a la vez:** preparar (4, 6, 8, 10) puede ir en paralelo con montar. Así se ve a unos en el bosque cortando postes y a otros cavando agujeros en la croa el mismo día.

### 4.3 Quién dirige

- **Por defecto:** el adulto de la casa dueña con más nivel de Construcción; si empatan, el de más edad. En una obra común, el del castro. Se recalcula si muere o se muda.
- **Qué hace en la etapa 1:**
  - toma las tareas difíciles (§4.2);
  - **los días que trabaja en la obra, la calidad de las tareas de dificultad 5 o más no baja de su nivel menos 2** (los demás aprenden a su lado; P129 ya da el maestro);
  - la ventaja *Dirige la obra* (+10 %, nivel 7) llega cuando las ventajas lleguen al núcleo.
- **El jugador lo cambia** con la orden 402 (§6).

### 4.4 Calidad, envejecimiento y reparación (P312)

- **Calidad de una tarea:** media de los niveles de quienes la hicieron, ponderada por sus horas, con el suelo de §4.3. Mezcla de P132: nivel 50 %, materia 20 %, herramienta 15 %, tiempo 15 %. En la etapa 1, **materia y herramienta son «corrientes»** y el tiempo baja un grado si la obra iba con prioridad urgente o con la norma 100 al 100 %, porque las prisas se notan. Se dice con las cinco palabras de P132.
- **Cada componente** (cubierta, postes) arranca al 100 % y pierde cada día 1 / (vida en días × duración de su calidad). La duración es la fila de P132 (×0,4 a ×2), con el peso de Construcción. Una cubierta «tosca» dura unos 6 años; una «fina», unos 15.
- **Temporales:** el día del suceso T del tiempo (`food_code::kStorm`, que ya sortea la comida), cada vivienda del castro tiene la probabilidad `storm_house_share` de perder entre un 15 y un 30 % de cubierta (equilibrio), con su propio flujo de azar. Las de calidad «buena» o más, la mitad.
- **Umbrales** (equilibrio):
  - por debajo del **40 %** de cubierta, **gotea** (sale en el parte; la salud lo usará);
  - por debajo del **15 %**, **ya no hay techo**: la casa vuelve a dormir como en §4.6;
  - postes por debajo del **20 %**: «la casa se tuerce»; a 0, **ruina**: la vivienda se cierra y la casa abre una cabaña nueva.
- **Reparar:** la casa abre sola `reparar_cubierta` cuando la cubierta baja del **50 %**, para hacerla en marzo (tarea `reparacion_casas` del calendario), o enseguida si baja del 25 %.

### 4.5 De quién es la vivienda (P313)

- **Dueña:** la vivienda guarda a la **persona de referencia** (quien encabezaba la casa al abrir la obra). Cada día es de la casa provisional que la contiene (`household_of`). La campaña hace lo mismo (P268).
- **Si la persona de referencia muere o se va:** pasa a su heredero en el castro con la regla que ya usa la comida (registro del día; pareja, si no el hijo o la hija mayor, si no el pariente más cercano).
- **Casa nueva sin vivienda** (una pareja que se independiza, según 0012 §2): duerme con sus padres (estado «con parientes») y abre su cabaña en la siguiente temporada de obra (de septiembre a marzo, la temporada baja de 0018 §5).
- **Vivienda libre** (sus dueños se fueron o se juntaron con otra casa): la primera casa sin vivienda de su parentela la ocupa antes de abrir obra. Es lo que lee la campaña para «Los que se volvieron preguntan si hay sitio».
- **Una casa, una vivienda habitable en uso:** si tiene dos, usa la mejor y la otra queda libre.

### 4.6 Dónde duerme cada casa (P314)

Cada día, para cada casa del castro del jugador, en este orden (P64; `construccion.md` §6.1):
1. Si su vivienda es habitable → **propia** (habitable o acabada).
2. Si no, si una casa pariente del castro tiene vivienda habitable con sitio (personas × 2,5 m² ≤ superficie × 1,5, la apretura se tolera) → **con parientes**.
3. Si no: la casa **prudente** (carácter de la asamblea, `boldness` < 0) → **castro viejo**; la **atrevida** → abre un **abrigo** (y duerme en él cuando está; mientras, en el castro viejo).
4. A las 6 semanas en el castro viejo, si no es invierno, también la prudente abre un abrigo.
5. Al acabarse la vida del abrigo, se deshace; si sigue sin techo, vuelve a 2.

**Efectos en la etapa 1: ninguno más que el estado, el suceso y lo que leen la asamblea y la campaña.** Dormir mal, el camino y la paciencia del castro viejo piden sistemas que no existen (ánimo, salud, relaciones entre castros). No es mudanza: la residencia no cambia (`construccion.md` §6.4).

### 4.7 Parámetros con nombre (todos equilibrio)

`horas_jornada` 9 (8–10) · `nivel_referencia` 4 · `cubierta_gotea` 0,40 · `cubierta_sin_techo` 0,15 · `cubierta_reparar` 0,50 · `cubierta_reparar_urgente` 0,25 · `postes_torcidos` 0,20 · `temporal_dano` 0,15–0,30 · `temporal_dano_buena` 0,5 · `abrigo_vida_dias` 120–200 · `castro_viejo_semanas` 6 · `apretura_tolerada` 1,5 · `prisa_baja_calidad` 1 grado · `ayuda_parentesco_max` 4 · `siembra_coste_norma` 0,5 (§5.3).

## 5. Lo que cambia en otros sistemas

### 5.1 Agenda: construir solo cuando hay obra (P318)

Hoy la variante de `construir` con `condicion: castro_nuevo` pesa 5 de marzo a junio y en septiembre del primer año, haya o no obra (P80). Con la construcción:
- **Condición nueva `obra_casa`:** la variante pesa solo si la casa de la persona (o una pariente que ayude, §4.2) tiene una obra con tarea disponible. Sustituye a `castro_nuevo`.
- **La reparación** (`reparacion_casas`, peso 3) solo si su casa tiene una reparación abierta.
- **El invierno** (meses 12, 1 y 2, peso 1), solo si hay obra común o de su casa.
- **Prioridad** (orden 401): urgente ×1,5, normal ×1, cuando haya tiempo ×0,5 sobre el peso de la variante.
- **Cómo:** la agenda lee la construcción como ya lee las habilidades (`set_construction`, puntero de solo lectura) y usa el estado del **día anterior**. Sigue sin escribir en nadie.
- **El lugar** de una franja de `construir` lo dice la tarea que toma la persona (bosque, `pasto_monte`, campos, barrero o croa; P311). `barrero` es un lugar nuevo de la agenda, al final de su lista. Como la agenda planifica antes, la construcción expone `task_of(persona, franja)` y el texto y Unreal leen el lugar de ahí.

### 5.2 Asamblea: el indicador `sin_techo` de verdad

`sin_techo` = 1 − avance de la cabaña hasta habitable (de 0 a 1; 0 si duerme bajo techo propio o con parientes). Es lo que ya dice la nota de `asamblea.json`. Con la construcción encendida, el sustituto `sustituto_sin_techo` (P91) deja de usarse. Así las posturas de la norma 100 y su frase «Mi casa sigue sin techo» salen de la obra real.

### 5.3 Norma 100 «¿Techo o campo primero?» ejecutada, con su coste (P315)

La asamblea ya la vota y la guarda sin efecto (P92). La construcción la ejecuta (`ConstructionSystem::executes(100)`):
- **Mientras dure** (p1 días, o hasta tener techo si p1 = 0): en las casas sin vivienda habitable, cada franja de día de una persona de 12 años o más cuya actividad sea **reasignable** (descansar, labrar, sembrar y escardar, hilar, recolectar, cazar y pescar) pasa a `construir` con probabilidad p0 %. Lo hace la agenda al planificar, con su propio flujo. Las tareas fijas (pastoreo, molienda, agua y leña, niños, cocina) no se tocan.
- **El coste en el campo:** si no, «las cabañas primero» sale gratis y es siempre lo mejor, porque hoy **la comida no depende de las horas de campo** (la siembra depende del área por persona y de las normas, no de quién labró). Propuesta mínima: en cada siembra de primavera (habas y mijos), el área que siembra una casa se multiplica por **1 − 0,5 × L**. L es la parte de sus franjas de labrar y sembrar de los 30 días anteriores que se fue a la cabaña por la norma. La construcción lleva ese contador por casa y la comida lo lee (`field_share_lost(casa)`). El 0,5 es equilibrio: se siembra más tarde y peor, no deja de sembrarse.
- **Medido fuera del núcleo** (§10): con la norma al 100 %, la cabaña se lleva unas **725 h de las de labrar y sembrar** de marzo a junio en un castro de 27 personas. Es justo el dilema que pide el diseño: techo antes del verano a cambio de un mijo más corto.

### 5.4 Campaña (cuando vuelva): el medidor del techo

`casas_sin_techo` (P267) deja de responder «sin medir». Lo da `houses_without_roof(castro)`: casas que no duermen bajo techo propio ni con parientes. El estado de vivienda de §4.6 es el medidor «estado de vivienda» de `campanas-contrato.md` §3, y la vivienda libre (§4.5), el disparador de «Los que se volvieron».

### 5.5 Habilidades y comida

- **Habilidades:** se leen (`level`), no se escriben. La práctica, como hoy (§4.1).
- **Comida:** se lee `work_factor` (§4.1) y el tiempo del año (temporales, §4.4). La comida lee `field_share_lost` (§5.3). No hay otra dependencia.

## 6. Órdenes del jugador (al final de `order_kind`; provisional, P316)

La campaña reservó 300 y 301 (`campanas-contrato.md` §5). La construcción toma desde el **400**.

| Tipo | Código | Objetivo (`target`) | Parámetros | Rechazos |
|---|---|---|---|---|
| `kSuggestWork` (sugerir una obra a una casa) | 400 | Una persona de la casa (como P268) | p0 = tipo de obra (`codigo`); p1 = sitio (x e y en decímetros locales, dos enteros de 32 bits; 0 = «donde quiera la casa»); p2 = diámetro interior en dm y rumbo de la puerta en grados; p3 = material de cubierta (`codigo`) y zócalo sí o no (zócalo, etapa 3) | Persona fuera del castro del jugador (`kInvalidTarget`); tipo, medidas o material fuera de rango o de época (`kInvalidParams`); sitio fuera de la croa o encima de otra obra (`kNotPossible`); la casa dice que no (`kDeclined`) |
| `kWorkPriority` (prioridad) | 401 | Obra | p0 = 1 urgente, 2 normal, 3 cuando haya tiempo | Obra inexistente, acabada o común (`kInvalidTarget`; la común la decide la asamblea); la casa no ve prisa (`kDeclined`) |
| `kWorkForeman` (quién dirige) | 402 | Obra | p0 = persona | No es adulta, no es de la casa dueña (o del castro, si es común) (`kInvalidParams`); su nivel de Construcción es menor que el del que dirige ahora menos 2: «no sabe lo bastante» (`kDeclined`) |
| `kWorkPause` (pausar, seguir o dejar) | 403 | Obra | p0 = 0 pausar, 1 seguir, 2 dejar (solo si no ha pasado del replanteo, o un abrigo) | La casa está sin techo entre octubre y febrero y no quiere pausar su cabaña (`kDeclined`) |

**Cuándo dice que no la casa a una obra sugerida** (400, provisional, P316): acepta si no tiene ya una obra abierta de esa clase **y la necesita**:
- cabaña: no tiene vivienda habitable, o la suya está torcida;
- reparación: cubierta por debajo del 60 %;
- abrigo: no tiene techo.

Si no, `kDeclined` con su razón en el suceso:
- «Ya tenemos casa»;
- «Ya estamos con la nuestra»;
- «Nuestra cubierta aguanta».

La casa **no cambia el sitio** en la etapa 1; con la ayuda inteligente (etapa 5) podrá decir «sí, pero allí».

**Obra común:** la norma 110 (`kCommonWork`), que ya existe, abre la obra común en la etapa 1b; su p2 (plano) sigue siendo 0 (la obra va al sitio de la planta excavada).

## 7. Sucesos nuevos (al final de `event_kinds.hpp`; P317)

Si la campaña entra antes, van detrás de los suyos. Los nombres son para entendernos.

| Suceso | Sujeto | Objeto | Valor | Lo lee |
|---|---|---|---|---|
| `kWorkOpened` | Obra | Persona de referencia de la casa (0 si es común) | Tipo de obra | Crónica, campaña |
| `kWorkTaskDone` | Obra | Quien dirige | Código de tarea | Unreal (cambio de fase), crónica |
| `kHousing` | Persona de referencia de la casa | Obra (o 0) | Estado de vivienda (1 castro viejo, 2 abrigo, 3 con parientes, 4 propia habitable, 5 propia acabada) | Parte de estación, campaña |
| `kWorkDamage` | Obra | 0 | Puntos perdidos de cubierta (en milésimas); causa en `work_damage_cause` (temporal, vejez) | Crónica, avisos |
| `kWorkClosed` | Obra | 0 | Motivo: acabada, dejada, ruina | Crónica, Unreal |

Las respuestas a órdenes siguen como hoy (`kOrderApplied/Rejected`). La razón de un `kDeclined` va como código en un suceso `kWorkDeclined` (sujeto = orden, valor = razón), para que el texto pueda decir la frase.

## 8. Qué ve el jugador

### 8.1 En `galsim_texto` (provisional, P320)

- **`obras`** (ya prevista en `menus.md` §4.5 como «llegará con la construcción»):

```
OBRAS · Castrolandín · primavera del 300 a. C., día 23
 n.º  Obra                       Casa         Dirige        Va por                       Avance          Duerme
  1   Cabaña de postes, 4 m      Clutamus     Clutamus (6)  atando la cubierta           ███████░░░ 68 %  castro viejo
  2   Cabaña de postes, 4,5 m    Boutia       Ammia (4)     armazón (faltan postes)      ████░░░░░░ 41 %  abrigo
  3   Abrigo                     Boutia       —             acabado                      ██████████       —
  4   Cabaña de postes, 3,5 m    Reburrus     Reburrus (3)  manteando el barro           ████████░░ 84 %  bajo su techo
  Sin obra: la casa de Cloutius duerme con la de Reburrus (parientes).
  Hoy en obra: 9 personas · bosque 3 · monte 2 · castro 4.   Norma: «Las cabañas primero», hasta tener techo.
```

- **`obra N`**: sus tareas con ●/○, quién trabajó hoy en cada una, la calidad de lo hecho en palabras («la cubierta, corriente»), los materiales («brezo: unas dos terceras partes acarreadas») y, si es vivienda, el estado de la cubierta y los postes en palabras («aguanta», «gotea», «se tuerce»).
- **Órdenes nuevas:** `sugerir-obra <casa> cabana [x y] [diámetro] [paja|brezo|retama|junco]`, `sugerir-obra <casa> abrigo`, `prioridad <n.º> urgente|normal|calma`, `dirige <n.º> <persona>`, `pausar <n.º>`, `seguir-obra <n.º>`, `dejar <n.º>`. La respuesta rechazada, en una línea con la frase de la casa.
- **Parte de estación:** la columna «cómo está su cabaña» pasa a **«dónde duerme»** y **«cómo está su casa»** en palabras (`construccion.md` §6.5).
- **Crónica:** «La casa de Clutamus ya duerme bajo su techo», «Un temporal levanta media cubierta de la cabaña de Boutia», «La cubierta de Reburrus gotea».
- **Horquillas, no cifras (P39):** el avance en porcentaje solo para el organizador; la persona llevada dice «le falta la cubierta».

### 8.2 En Unreal (para Xoán: la obra por fases)

El núcleo da, por obra:
- tipo, sitio, diámetro, puerta y material de cubierta;
- el **avance de cada tarea** (de 0 a 1000) y el estado de cada componente;
- quién trabaja hoy en qué tarea y en qué lugar (`task_of`).

Lo que tiene que verse en cada tarea:

| Tarea | Qué se ve en la croa | Fuera |
|---|---|---|
| 1 Replanteo | Estaca central, cuerda y círculo de estacas | — |
| 2 Desbroce | Suelo limpio, tocones arrancados, ramas amontonadas | — |
| 3 Agujeros y zanja | Hoyos en anillo, tierra al lado | — |
| 4 Postes (preparar) | **Pila de postes** junto a la obra, que crece | Robles cortados en el bosque, gente con hacha |
| 5 Armazón | Postes hincados uno a uno, viga perimetral, cabrios: el **esqueleto** | — |
| 6 Cubierta (preparar) | **Montón de haces** que crece | Gente cortando brezo o paja |
| 7 Atar la cubierta | Anillos de haces **de abajo arriba**; la pila baja | — |
| 8–9 Paredes | Varas tejidas entre los postes | Haces de avellano |
| 10–11 Barro | Hoyo de barro pisado; paredes **oscuras y húmedas** que aclaran al secarse | Barrero |
| 12 Suelo y hogar | **El primer humo** saliendo por la cubierta | — |
| 13 Puerta | Losa de umbral y puerta de varas o tablas | — |

- **Envejecimiento:** la cubierta oscurece y le sale musgo; al gotear tiene calvas; tras un temporal, haces caídos alrededor. Los postes torcidos inclinan el cono. La ruina, cubierta hundida y postes caídos.
- **Abrigo:** varas apoyadas en una rama o en un tronco, con brezo, helecho o tepes; al deshacerse, se queda en un montón de ramas.
- **Sonido (Uxía):** hacha en el bosque (se oye lejos, P294), mazo al hincar, voces de acarreo, chapoteo del barro, el roce de los haces al atar.

## 9. Guardar, huella, rendimiento y robustez

- **Patrón de sistema opcional:** sin estado (`has_state() == false`) hasta encenderlo en un castro; los mundos sin construcción mantienen su huella. Lo enciende la fundación en el castro del jugador (`FoundingOptions::construction`; en `galsim`, con `--agenda`), como las habilidades.
- **Situación de partida (P37):** las cabañas, al 30–60 % de sus jornadas, se reparten como tareas hechas **en orden** (replanteo, desbroce, agujeros, postes…). El sorteo es por casa con su flujo y no toca el azar de los demás.
- **Guardar y cargar:** registro de obras, estado de cada tarea y componente, prioridad, quién dirige, viviendas y estado de vivienda de cada casa, y contadores de §5.3. Los índices derivados (obras por casa) no se guardan: se reconstruyen. Prueba de guardar → cargar → seguir idéntico, y prueba de determinismo.
- **La huella de oro de la fundación cambia** (agenda con `obra_casa`, P318): se actualiza `kExpected` a propósito.
- **Rendimiento (ADR 0029):** solo el castro del jugador; recorre a los que hoy construyen (ya planificados) y las obras abiertas. Nada por persona del mundo. **Presupuesto propuesto: menos del 10 % del coste de un día del castro del jugador**, medido con `galsim_bench` (la medición por sistema de 0040 §4).
- **Robustez:** el cargador de `construccion.json` y el bloque guardado entran en `test_robustness.cpp`.

## 10. Medidas: cuánto tarda una casa (medido fuera del núcleo; sin construcción todavía)

**Qué he medido.** He escrito un programa de prueba fuera del repositorio (`/tmp/claude-0/s/529206333615/scratchpad/medir.cpp`, enlazado con `libgalsim_core` de main):
- lee la agenda y las habilidades **reales** de la partida de la fundación (300 a. C., 100 semillas);
- suma por casa las horas de `construir` desde el 21 de marzo, con el rendimiento de §4.1;
- da por hecho lo de P37 (cabañas al 30–60 %);
- compara con 90 × 9 = 810 h por cabaña y su umbral de habitable (79 %).

No tiene la ayuda entre parientes ni los materiales, y la norma 100 se simula con la regla de §5.3. Es una cota para calibrar, no el resultado del sistema.

| Supuesto | Habitables a 30 de junio | Habitables a 31 de octubre | Acabadas a 31 de octubre | Día mediano de habitable |
|---|---|---|---|---|
| 90 jornadas, sin norma (la agenda de hoy) | 82 % | 84 % | 78 % | 12 de mayo |
| 90 jornadas, norma 100 al 50 % | 91 % | 94 % | 82 % | 27 de abril |
| 90 jornadas, norma 100 al 100 % | 95 % | 96 % | 83 % | 18 de abril |
| 120 jornadas, sin norma | 72 % | 82 % | 56 % | 27 de mayo |
| 120 jornadas, norma 100 al 100 % | 92 % | 95 % | 81 % | 27 de abril |

- **Gente y horas:** un castro de unas 27 personas y 9 casas da unas **4300 h de `construir` de marzo a junio** (unas 480 jornadas de 9 h) con la agenda de hoy.
- **Lo que enseña:**
  - con 90 jornadas, el objetivo de `construccion.md` §9 («el 90 % bajo techo antes del primer invierno») **no se cumple sin la norma 100 o sin ayuda entre parientes**: el 16 % de las casas no llega nunca, porque son casas de una o dos personas mayores sin brazos;
  - por eso la ayuda a parientes entra en la etapa 1 (§4.2, regla 2) y la convivencia con parientes cuenta como «bajo techo» (§4.6);
  - el coste de la norma (unas 725 h de campo) hace falta para que el dilema exista (§5.3).
- **Comparación con la arqueología experimental:**
  - la única cifra comprobada en la biblia es **Butser** (Inglaterra): una casa redonda de la Edad del Bronce, **1144 horas de voluntarios** en ocho meses, techado incluido, de tamaño no comprobado **[SIN VERIFICAR]** (`trabajo-tiempos-y-rendimientos.md` §7.1);
  - las 810 h de nuestra cabaña son **un 70 % de Butser**: gente que sabe hacerlo, en su propio monte, frente a voluntarios que aprenden;
  - la horquilla del juego (40–150 jornadas = 360–1350 h) contiene a Butser. **Pido a Iria otras reconstrucciones** (§13).
  - **Iria, 16-12:** no hay otra casa experimental con horas publicadas que haya podido encontrar (§7.1 bis, 2). La de Butser es la de **Dunch Hill** (Bronce, hacia el 1200 a. C.), 2021, hecha por veteranos de Operation Nightingale con arqueólogos; las 1144 h siguen **[SIN VERIFICAR]** (solo extractos del buscador; la prensa da unas 1200 y «más de 1000»). **Cautela para el «70 %»:** Butser compra hoy la paja de sus cubiertas, así que es posible que esas horas no incluyan cortar y acarrear la cubierta. La comparación vale como orden de magnitud, no como proporción; en el informe de K3, «Butser: unas 1100–1200 h, tamaño desconocido, quizá sin los materiales».

**Criterios de aceptación de la etapa 1** (herramienta nueva `galsim_build_criteria --semillas 200 --comprobar`, como las de la comida y las habilidades):

| N.º | Criterio | Objetivo |
|---|---|---|
| K1 | Bajo techo (propio o con parientes) a 31 de octubre del año 1, sin órdenes | ≥ 90 % de las casas |
| K2 | Día mediano en que una casa duerme bajo su techo | Entre el 15 de abril y el 30 de junio |
| K3 | Horas reales por cabaña acabada (sin contar la parte de P37) | 600–1100 h; la media, en el informe, junto a Butser |
| K4 | Coste en la comida: norma 100 «a» frente a «c» | Área de primavera un 5–20 % menor con «a»; muertes por hambre del año 1 no más de +1 por cada 100 partidas |
| K5 | Sin absurdos: casa con dos cabañas abiertas, menores de 12 años en la obra, obra que avanza sin nadie, franjas de `construir` sin obra | 0 casos (las franjas perdidas, menos del 2 %) |
| K6 | 50 años: cubierta rehecha cada | 8–20 años de media; casas sin vivienda más de un año < 5 % |
| K7 | Reparaciones en su temporada | ≥ 50 % de las horas de reparación entre febrero y abril |
| K8 | Las tareas difíciles las hace quien sabe | ≥ 70 % de las horas de tareas de dificultad 5 o más, con nivel ≥ dificultad − 2, cuando lo hay en la casa |
| K9 | Determinismo, guardar y cargar | Huella igual; mundos sin construcción, huella sin cambiar |
| K10 | Coste | < 10 % del día del castro del jugador; la prueba de 15 000 personas, igual |
| K11 | Enlaces | `sin_techo` de la asamblea y `houses_without_roof` salen de las obras; la norma 100 se ejecuta |

## 11. Etapas siguientes (cada una, con su contrato corto cuando toque)

| Etapa | Qué entra | Criterio de aceptación |
|---|---|---|
| **1b** | Obra común de la norma 110 (parapeto, fosas, cercado) por tramos, con la parte de cada casa según sus adultos (0018 §5) y el banquete al acabar | Una obra común de 1 tramo se acaba en su invierno en ≥ 80 % de las partidas; ninguna casa pone menos de la mitad de su parte sin que salte el dilema 202 |
| **2** | Cuenta de *roga* entre casas (0018 §6) y dilema 202; fosas y granero con las pérdidas del almacén por sitio (P66, enlazado a la comida); efectos del abrigo y del castro viejo cuando existan ánimo y salud; práctica por tarea real | Fosas bien selladas: pérdidas ≤ la mitad que en el abrigo (`construccion.md` §9); la cuenta de jornadas cuadra al entero |
| **3** | **Piedra:** cantera con piedras por clases según la roca y la maestría; acarreo que crece con la distancia y la yunta (P154); **muro por celdas** con quién y calidad (P60); casa circular de piedra (150 jornadas); zócalo; muralla de mampostería por tramos (13–40 jornadas por metro) | Casa de 4 m con 80–120 celdas; los tramos mal hechos caen más en los temporales; una casa de piedra, 80–300 jornadas en el 90 % de las partidas |
| **4** | **Herramientas que se fabrican:** inventario por casa, calidad según quien la hace, desgaste por jornada y por dureza, préstamo; sin herramienta no hay tarea (`construccion.md` §7.4) | Una casa sin hacha no levanta armazón hasta conseguirla; una herramienta de nivel 7 dura ×1 y una de nivel 2, ×0,6 (P132) |
| **5** | **Libro de planos y ayuda inteligente** con el terreno (MDT o LiDAR), **primera persona en la obra** (cinco gestos, P142) y Castrolandín creciendo solo por la planta excavada | Las métricas de `construccion.md` §9 (la ayuda dice la verdad, predice el voto, ignorarla se sobrevive, crecimiento creíble a 50 y 100 años) |

## 12. Provisionales de detalle (P306–P320)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P306 | Etapa 1: cabaña perecedera, abrigo, reparación, estado de vivienda y norma 100; la obra común (110), etapa 1b | Empezar por la casa de piedra; todo a la vez | Qué llega primero |
| P307 | La cabaña en 13 tareas (preparar y montar) que suman 90 jornadas, con requisitos | Fases sin tareas; 9 fases del diseño sin separar preparar | Cómo avanza una obra |
| P308 | Habitable = techo y paredes tejidas (≈ 79 % del trabajo); sustituye al 55 % de P65 | Mantener el 55 % como cifra | Cuándo se duerme dentro |
| P309 | Jornada de 9 h de alguien de nivel 4; el nivel cambia el rendimiento (P132, peso 0,8) | Jornadas de experto (nivel 7) | Cuánto tarda cada casa |
| P310 | Cada uno trabaja en lo de su casa; si no hay, ayuda a un pariente sin techo; después, lo común. Quien dirige toma lo difícil y sostiene la calidad (nivel − 2) | Reparto libre entre todas las obras | Quién trabaja dónde |
| P311 | El lugar de una franja de `construir` lo dice la tarea (bosque, monte, barrero o croa) | Siempre la croa | Dónde se ve a la gente |
| P312 | Cubierta 12 años y postes 15 por la duración de su calidad; temporales del 15–30 %; gotea < 40 %, sin techo < 15 %, se repara < 50 % (en marzo) | Sin envejecimiento en la etapa 1 | Mantenimiento, crónica |
| P313 | La vivienda es de la persona de referencia y pasa a su heredero; la casa nueva duerme con sus padres y abre obra en temporada baja; la vivienda libre la ocupa antes un pariente | Viviendas de la casa provisional (cambian de id) | Herencia de la casa |
| P314 | Dónde duerme, por las reglas de P64 y el carácter; en la etapa 1, solo estado y suceso, sin efectos | Efectos inventados sin sistema | Primer año |
| P315 | Norma 100 ejecutada: las franjas reasignables pasan a la cabaña con probabilidad p0; la siembra de primavera ×(1 − 0,5 × L) | Sin coste (la norma «a» siempre gana) | «¿Techo o campo primero?» |
| P316 | Órdenes 400–403; la casa acepta una obra sugerida si no tiene otra de esa clase y la necesita; no cambia el sitio | La casa decide por su carácter con insistencia (P36), etapa 2 | Libro de planos |
| P317 | Sucesos `kWorkOpened`, `kWorkTaskDone`, `kHousing`, `kWorkDamage`, `kWorkClosed`, `kWorkDeclined`, al final de la lista | Otros códigos | Crónica, Unreal |
| P318 | `construir` solo pesa en la agenda si la casa tiene obra (`obra_casa`), con la prioridad como factor; sustituye `castro_nuevo` (P80) | Mantener P80 | Qué hace la gente sin obra |
| P319 | Sitio en decímetros dentro de la croa, sin solaparse; sin sitio, la casa elige el primer solar libre de la lista de Castrolandín (vista del año 1 de Xoán) | Sin sitio en el núcleo | Dónde sale cada casa en Unreal |
| P320 | Texto: `obras`, `obra N` y siete órdenes nuevas; el parte, «dónde duerme» y «cómo está su casa»; herramientas listadas y dadas por presentes hasta la etapa 4 | Herramientas que ya faltan en la etapa 1 | Prototipo en texto |

## 13. Lista «→ Iria» y «→ Antía»

**→ Iria** (para pasar las cifras de equilibrio a base). **Respondido (Iria, 16-12)** en [`trabajo-tiempos-y-rendimientos.md` §7.1 bis](../historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md): 1, materiales (tabla); 2, solo Butser tiene horas; 3, paja guardada = 0, el primer año brezo, retama o junco; 4, barrero 100 m, monte 300 m, robledal 500 m, juncal 300 m (reconstrucción); 5, reparación parcial y en primavera, brezo algo menos duradero que la paja, daño del temporal sin dato.
1. **Materiales de una cabaña de 4 m:** número y grosor de postes con viga perimetral, haces de varas para 25 m² de pared, metros cúbicos de barro, peso de una cubierta de brezo o paja de 40–55 m². Lo de §3.3 es cálculo mío.
2. **Arqueología experimental de casas redondas de postes** además de Butser (otras reconstrucciones británicas, o en Galicia, Asturias o el norte de Portugal), con horas y tamaño, para K3.
3. **Paja de cubierta el primer año:** si una casa que sube en marzo podía traer paja guardada de la siega anterior (de Alto do Castro) o tenía que cubrir con brezo, retama o junco.
4. **Distancias desde la croa de Castrolandín** al robledal, al monte de brezo y retama y a un barrero (tierra arcillosa), con su certeza (`castros/castrolandin.md` §1).
5. **Daño de los temporales** en cubiertas vegetales: ¿algo etnográfico gallego (pallozas, cubiertas de colmo) que valga como analogía para la frecuencia de reparación?

**→ Antía:** la forma es tuya. Lo que más importa:
- que la agenda lea la construcción del día anterior (P318) y siga sin escribir;
- que la comida lea `field_share_lost` (P315);
- que la herramienta de criterios salga con K1–K11.

Si `task_of` y el lugar de la franja (P311) te complican la agenda, dímelo y buscamos otra forma.
