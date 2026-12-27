# Necesidades por persona y llevar a una persona en texto · Contrato técnico (para Antía)

_Roi (jugabilidad), 16-12-2026. Encargo de Breogán tras [0046](../decisiones/0046-primera-persona-en-texto-y-necesidades-del-jugador.md): la persona que llevas come, duerme, se cansa y pasa frío con las mismas reglas que cualquiera, y la primera persona se adelanta en texto. Dos partes: **A**, las necesidades de la etapa 1 por persona (`personas.md` §3, 0009 §1); **B**, la demo v0 de la primera persona en `galsim_texto` (`primera-persona.md` §12, P56)._

**Cómo leerlo.**
- **Decidido:** 0009 §1 (necesidades ampliables, definidas en `data/`), 0025 (primera persona), 0046 (necesidades de la persona llevada, condición de la demo v0) y las provisionales ya aplicadas: P47–P56 (`primera-persona.md`), P64 y P314 (dónde se duerme), P106 y P112 (hambre y reparto), P330–P344 (objetos).
- **Provisional:** lo nuevo de este documento, **P370–P392** (tabla en §18 y en `decisiones/provisionales.md`).
- **Rumbo:** la pregunta **16** (enfermar en la demo v0, §19) la respondió el director el 16-12 por la tarde, ampliada: [0048](../decisiones/0048-mojarse-enfermedad-jugable-y-clima-con-efectos.md). Se concreta en la **parte C** (§22–§35, P393–P407): mojarse, catarro y mal de pecho, clima con efectos en salud, rendimiento y ánimo.
- **La forma es de Antía:** nombres de clases, estructuras, cómo se guarda y cómo se clona un mundo. Los nombres en inglés que propongo son solo para entendernos.
- **Revisado contra `sim/include/galsim/`** de main del 16-12 (`df745c1`, ya con la construcción): `food.hpp`, `agenda.hpp`, `skills.hpp`, `construction.hpp`, `orders.hpp`, `event_kinds.hpp`, `world.hpp` y `scenario.hpp`. Lo que pone «no existe» no existe hoy.

---

## 0. En una frase

**A.** Un sistema nuevo (`NeedsSystem`), encendido en el castro del jugador como la comida y las habilidades, lleva para **cada persona** su **descanso** (0–100) y el **frío de su noche**. La comida pasa a contar **qué come cada uno**: el hambre de la casa ya existe y no cambia para quien cena con los suyos. Las tres necesidades bajan el **rendimiento** (las horas de obra y la siega con lluvia) y cambian un poco la **agenda** de quien está agotado.
**B.** En `galsim_texto`, «llevar» a una persona y vivir su día **franja a franja**: dónde está, con quién, qué hace, qué ve y oye y cómo está, con seguir, cambiar de tarea, ir a otro sitio, comer o no, dormir o velar, descansar y hablar. **Lo que hace cuenta el mismo día**: el día se vive por delante sobre una copia del mundo y, al dormir, sus decisiones entran en la cola de órdenes (§11).

## 1. Qué entra y qué no (provisional, P370)

| Etapa | Qué entra | Va con | Criterio |
|---|---|---|---|
| **A1 · Necesidades por persona** | Descanso y frío de la noche (`NeedsSystem`); comida por persona dentro de `FoodSystem` (comidas del día y hambre de cada uno); efectos en el rendimiento y en la agenda; palabras; `data/necesidades.json`; `galsim_needs_criteria` | Antes de B1 o a la vez (0046 §2) | N1–N12 (§10) |
| **B1 · Llevar a una persona en texto** | Modo persona de `galsim_texto`; órdenes 600–603; el día por delante en una copia; hablar mínimo («cómo está» y «pedir ayuda»); guardar y cargar a mitad del día | Detrás de A1 | V1–V10 (§16) |
| **B2 · Cosas y más conversación** | Coger, dejar, dar y comer de lo que se lleva (O1, órdenes 500–504 de `objetos-e-inventario.md` §11.1); temas «buscar apoyo» y «contar»; postura en la asamblea; cenar y dormir en casa de un pariente | Con O1 (Antía lo pone detrás de la construcción 1b, §17 de objetos) | Los de O1 y la métrica «bajar sirve» |
| **A2a · Mojarse, salud y clima** | Parte C (0048): tiempo del día, mojarse y secarse, catarro y mal de pecho, cuidar, clima en rendimiento y ánimo | Detrás de A1; con B1 para la persona llevada | S1–S14 (§32) |
| **A2 · El cuerpo, completo** | Lo que queda de la salud (otras dolencias, remedios, epidemias); carga por peso (O4, P338); fuego que gasta leña (O3); ánimo | Salud, O3, O4 | Su contrato |
| **B3 · Unreal** | Las mismas órdenes con minutos (p3), el mismo día por delante y la cámara de `primera-persona.md` §5–§6 | La porción vertical | `primera-persona.md` §12.1 |

**Fuera de A1 y B1:** enfermar (pregunta 16), ánimo (no existe todavía), opinión entre personas (no existe: van los sucesos para cuando llegue), objetos (B2), carga (A2), lluvia del día (el tiempo de hoy es por año y suceso, `YearWeather`).

## 2. Piezas

**Núcleo (A1):**
- `data/necesidades.json` (esquema `necesidades`) con su cargador (`load_needs(ruta, agenda)`, que comprueba los códigos de actividad) y su gemelo en `tools/validar_datos.py`.
- `NeedsSystem`, registrado en todo castro **detrás de la construcción** y apagado. La fundación lo enciende en el castro del jugador (`FoundingOptions::needs`; en `galsim`, con `--agenda`). Sin estado hasta encenderse (patrón ADR 0026).
- En `FoodSystem`: las comidas de cada persona (§4) y una consulta derivada `ate_pct(id)` del día procesado.
- Lectores nuevos: la construcción multiplica las horas por `NeedsSystem::work_factor(id, slot)` (como ya hace con `FoodSystem::work_factor`, `construction.cpp`); la comida, en la siega con lluvia; la agenda, sus pesos (§7.2). Todos leen el estado **del día anterior** (patrón P318): nadie lee lo que el sistema escribe hoy.

**Órdenes y sucesos (B1):** 600–603 al final de `order_kind` (§12); sucesos nuevos al final de `event_kinds.hpp` (hoy, desde el 26; §12.2).

**Texto (B1):** modo persona en `galsim_texto` (§13), copia del mundo para el día por delante (§11), sobre de guardado versión 2 (§15) y guiones de prueba nuevos.

---

# Parte A · Necesidades, etapa 1

## 3. Datos: `data/necesidades.json`

Registros con `id`, `tipo`, `certeza` y `fuentes` (o `documento`), como el resto de `data/`. Tipos:

| Tipo | Qué lleva | Certeza hoy |
|---|---|---|
| `parametro` | Los de §5.4 y §6.3, con unidad y rango | `equilibrio` salvo los marcados |
| `dureza` | Una por actividad de `actividades.json` (por `id`): dureza 0–1,5 (§5.2) | `equilibrio`; Iria la ancla (→ Iria 3) |
| `dormir` | Uno por sitio de dormir (§5.3): calidad 0–1, abrigo en °C, lecho (sí o no), minutos de camino | P64 (equilibrio); Iria (→ Iria 5) |
| `temperatura` | 12 meses: media del mes en °C (y opcional la mínima) | `consenso` en enero y julio (AEMET, Santiago); `reconstruccion` el resto (interpolado, `paleoambiente.md`) |
| `palabra` | No va aquí: las palabras son del texto (§8) | — |

Ejemplo recortado (cifras de §5–§6):

```json
{"id": "coste_hora", "tipo": "parametro", "unidad": "puntos", "valor": 3, "rango": [1, 6], "certeza": "equilibrio", "documento": "docs/diseno/necesidades-y-persona-contrato.md"},
{"id": "segar_trillar", "tipo": "dureza", "valor": 1.0, "certeza": "equilibrio", "documento": "docs/historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md"},
{"id": "abrigo", "tipo": "dormir", "calidad": 0.8, "abrigo_c": 4, "lecho": true, "camino_min": 0, "certeza": "equilibrio", "documento": "docs/diseno/construccion.md", "nota": "P64: el descanso recupera un 25 % menos (10–40 %)"},
{"id": "enero", "tipo": "temperatura", "mes": 1, "media_c": 7.7, "certeza": "consenso", "fuentes": ["aemet_normales_santiago"], "documento": "docs/historia/paleoambiente.md"}
```

## 4. Comida por persona

**Hoy** (`food.hpp`): cada persona guarda su parte de la casa (`Share`), la casa come junta y cada miembro come **la misma parte de su necesidad** (P112). El contador de hambre (`Share::hunger`, P106) ya es por persona, pero se decide por casa: un día es «de hambre» si la casa come menos del `umbral_hambre` (0,8) de su necesidad (`food.cpp`, en `process`). Sus efectos ya existen: el factor de trabajo (0,9 a los 7 días, 0,75 a los 21) y, desde los 42, la mortalidad añadida de menores de 5 y mayores de 60.

**Etapa 1 (provisional, P372–P374):**
1. **Dos comidas:** **al salir**, por la mañana (1/3 de lo del día), y **la cena junto al hogar**, en la velada (2/3). Es una reconstrucción pendiente de Iria: Estrabón (III 3, 6) dice de unos pueblos del Duero que «comen una sola vez al día», y lo presenta como algo que «se dice» (`salud-medicina-y-curacion.md` §2.2). Si Iria prefiere una sola comida, basta con poner `parte_almuerzo` a 0. _Iria (16-12): dos comidas, [RECONSTRUCCIÓN] sin fuente del Noroeste; la de Estrabón es de oídas, de pueblos del Duero y dentro de un tópico laconio; en el códice, las dos posturas (`historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md` §10.1)._
2. **Quién come cada comida:**
   - **el almuerzo**, quien durmió donde duerme su casa (P314);
   - **la cena**, quien pasa la velada en un lugar `near_home` (casa o croa).
   - La agenda nunca deja a nadie lejos en la velada (solo actividades cerca de casa) y todos duermen donde su casa: **para quien no llevas, nada cambia**.
   - Solo la persona llevada puede faltar: si se queda en el monte en la velada o duerme fuera, o si da la orden de no comer (601, §12).
3. **La ración de cada uno:**
   - parte comida `e` = suma de las partes de las comidas que hizo, de 0 a 1 (601 permite media comida);
   - ración propia = ración de la casa × `e`;
   - el día es de hambre **para esa persona** si su ración propia queda por debajo del `umbral_hambre`. Es la misma regla P106, con la ración de cada uno, así que **la persona que no come se debilita como cualquier otra**.
4. **Lo que no come se queda en la casa:**
   - no sale de las reservas, y la cuenta (`FoodLedger::eaten`) baja en lo mismo;
   - la cuenta sigue cuadrando al entero;
   - no hay «comer de más» en la etapa 1.
5. **Qué come** (solo palabras, §8): sale de la temporada y de la casa (leche de abril a agosto, carne tras la selección y la matanza, bellota si la casa la está comiendo, gachas de lo que haya), con plantillas que revisa Iria.

**Lo que no puede cambiar:** con la necesidad de nadie tocada (sin órdenes 601 ni velada fuera), la huella de la comida es **idéntica** a la de hoy. Eso incluye los contadores, la cuenta y las muertes por hambre (N4).

## 5. Descanso

### 5.1 Nivel, cómo baja y cómo sube (P375)

- **Nivel** 0–100 por persona (100, del todo descansada), en `Fixed`. Al encender: `nivel_inicial` (85).
- **Baja con el trabajo del día:** para cada franja, minutos de la franja (`AgendaSystem::slot_minutes`) / 60 × dureza de la actividad (§5.2) × `coste_hora`. La actividad secundaria no suma en la etapa 1. Los menores de 12 años pagan la mitad.
- **La noche lo sube:** nivel de la mañana = nivel al acabar el día + `recuperacion_noche` (0,5) × calidad del sueño (§5.3 y §6) × (100 − nivel al acabar el día).
  - Recupera la mitad de lo que falta: una noche buena no lo arregla todo, y dos o tres sí.
  - El equilibrio de una semana normal sale solo: el nivel de la tarde se queda en 100 − coste del día / (0,5 × calidad).
- **Descansar de día** (actividad `descansar` en una franja de trabajo): sube `recuperacion_descanso_hora` (0,04) × horas × (100 − nivel). Una mañana de descanso recupera en torno a un 15 % de lo que falta.
- **Velar** (la persona llevada no duerme, orden 602): esa noche no recupera nada.
- **El esfuerzo de la siega** (norma 104 `kHarvestEffort`, p0 horas de más): esas horas cuentan con dureza 1, para quien siega (P383). Así se cansa el castro cuando el organizador aprieta.

### 5.2 Dureza de cada actividad (P376; equilibrio, → Iria 3)

| Actividad (código) | Dureza | Por qué (propuesta) |
|---|---|---|
| descansar (0) | 0 | — |
| labrar (1) | 1,0 | Laya o arado, de fuerza |
| sembrar_escardar (2) | 0,7 | Agachada, pero menos fuerza |
| segar_trillar (3) | 1,0 | La jornada más dura del año, con más horas de luz |
| pastorear (4) | 0,4 | Andar y vigilar |
| moler (5) | 0,8 | Molino de vaivén: de rodillas, horas seguidas (el rotatorio es raro hacia el 300 a. C., [DEBATIDO]) |
| hilar_tejer (6) | 0,2 | Hilar, sentada o andando; tejer, de pie ante el telar de pesas |
| acarrear (7) | 0,9 | Carga a la espalda (hasta que exista la carga por peso, O4) |
| recolectar (8) | 0,5 | Andar y agacharse |
| cazar_pescar (9) | 0,6 | Andar mucho, a ratos |
| construir (10) | 1,0 | Cortar, cavar y levantar |
| cuidar (11) | 0,3 | En casa |
| reunirse (12) | 0,1 | De pie o sentada |

Una base posible para Iria: los costes energéticos de actividades de las tablas de FAO/OMS/ONU (2004) [SIN VERIFICAR: no las he leído para este contrato]. _Iria (16-12): el orden es [RECONSTRUCCIÓN] razonable; las cifras, equilibrio. FAO 2004 sigue sin leer (fao.org bloqueado, `tareas-pc.md` §4) (`trabajo-tiempos-y-rendimientos.md` §10.3)._

### 5.3 Dónde se duerme (P377, sobre P64 y P314)

La construcción ya da dónde duerme cada casa (`ConstructionSystem::person(id)->housing`: `kOldCastro`, `kInShelter`, `kWithKin`, `kOwnHabitable`, `kOwnFinished`). La persona llevada puede dormir **al raso** (602).

| Sitio | Calidad | Abrigo (°C sobre la noche) | Lecho | Camino | Base |
|---|---|---|---|---|---|
| Cabaña acabada (`kOwnFinished`) | 1,0 | +9 | sí | — | Equilibrio |
| Cabaña habitable (`kOwnHabitable`) | 0,95 | +8 | sí | — | P64: «más frío y viento mientras no estén las paredes barradas» |
| Con parientes (`kWithKin`) | 0,95 | +9 | sí | — | P64: la apretura baja el ánimo, no el sueño (ánimo, A2) |
| Castro viejo (`kOldCastro`) | 1,0 | +9 | sí | 30 min al día, dureza 0,8 | P64: «unos 30 min por persona y día» |
| Abrigo (`kInShelter`) | 0,8 | +4 (fuego delante) | sí | — | P64: «recupera un 25 % menos (10–40 %)»; un fuego por abrigo (Iria) |
| Al raso (solo la persona llevada) | 0,6 | 0 | no | — | Equilibrio |
| Sin vivienda aún (`kNoHousing`) | Como el abrigo | | | | Para no inventar otro caso |

_Iria (16-12): el orden de la tabla es [RECONSTRUCCIÓN] razonable y los grados, equilibrio (sin mediciones de casas experimentales leídas). El lecho: Estrabón (III 3, 7) dice que duermen en el suelo, sobre paja, envueltos en el sayo; el primer año no hay paja guardada (`trabajo-tiempos-y-rendimientos.md` §7.1 bis), así que en Castrolandín el lecho es de helecho, brezo u hoja seca, y así debe decirlo el texto (§10.4)._

### 5.4 Parámetros (equilibrio salvo lo marcado)

| Parámetro | Valor | Rango | Qué hace |
|---|---|---|---|
| `nivel_inicial` | 85 | 50–100 | Al encender |
| `coste_hora` | 3 | 1–6 | Puntos por hora de dureza 1 |
| `recuperacion_noche` | 0,5 | 0,2–0,9 | Parte de lo que falta que recupera una noche de calidad 1 |
| `recuperacion_descanso_hora` | 0,04 | 0–0,1 | Lo mismo por hora de descanso de día |
| `coste_menores` | 0,5 | 0–1 | Factor del coste para quien no ha cumplido `edad_coste_completo` |
| `edad_coste_completo` | 12 | 6–16 | Años |
| `umbral_algo`, `umbral_cansada`, `umbral_muy`, `umbral_agotada` | 75, 55, 35, 15 | 0–100, en orden | Palabras (§8) y efectos (§7) |

## 6. Frío y abrigo

### 6.1 La noche (P378)

- **Temperatura de la noche** = media del mes (`temperatura`) − `noche_bajo_media` (4,5 °C) + `correccion_epoca` (−0,2 °C en el Hierro II: +0,3 de la época y −0,5 de la base preindustrial, que `paleoambiente.md` pone «previa a todo lo demás»; [RECONSTRUCCIÓN] / [SIN VERIFICAR]; corregido por Iria, antes +0,3). Sin corrección por altitud: los +0,8 °C de bajar de 370 a 245 m se los come de noche el aire frío del valle (`tiempo-anual-y-cosechas.md` §1.2).
  - **Ola de frío** (suceso B, `food_code::kColdSpell` en `YearWeather::has`): − `ola_frio_c` (4 °C) durante `ola_frio_dias` (10) desde su fecha de `clima.json` (1 de diciembre). Es una propuesta: → Iria 4.
  - **Meses de partida (°C de media), Santiago a 370 m:** enero 7,7 y julio 18,6 están comprobados (AEMET, `paleoambiente.md`); el resto, interpolado y [RECONSTRUCCIÓN] (8,5 · 10,3 · 11,3 · 13,6 · 16,6 · 18,6 · 16,8 · 13,9 · 10,4 · 8,5). Iria afina para Castrolandín (→ Iria 4).
- **Temperatura que siente** = noche + abrigo del sitio (§5.3) + `ropa_c` (3: el sayo de lana, en el que duermen según Estrabón III 3, 7; igual para todos hasta O4) + `lecho_c` (2, si hay lecho).
- **Frío de la noche** = máx(0, `confort_c` (16) − lo que siente), en grados.
- **Efecto en el sueño:** la calidad del sitio × (1 − `frio_calidad_k` (0,05) × frío), nunca menos de `frio_calidad_min` (0,4).
- **Fuego:** en la etapa 1, toda casa y todo abrigo tienen su fuego por la noche. _Iria: en la cabaña, brasas cubiertas con ceniza (poco calor, poca leña; un fuego vivo bajo la paja es riesgo de incendio); en el abrigo, fuego vivo con alguien que lo atiende. [RECONSTRUCCIÓN], `trabajo-tiempos-y-rendimientos.md` §10.4._ Desde O3, el fuego gasta leña, y sin leña el abrigo del sitio baja (gancho, A2).

### 6.2 Lo que se guarda

- **Frío de anoche:** en grados enteros; es para las palabras.
- **`noches_frio`:** noches seguidas con frío ≥ `umbral_noche_fria` (4). Baja de una en una, como el hambre.
- Es el gancho de la salud: cuando exista, sube el riesgo de enfermedad respiratoria (`personas.md` §3). Hoy no hace nada más.
- **Lo que vale en la práctica:**
  - en una cabaña, el frío de la noche es 0 todo el año;
  - en un abrigo, enero da unos 4 grados («frío») y la ola de frío unos 8;
  - al raso en enero, sin lecho, unos 10 grados sin ola («mucho frío»).
  - _Iria (16-12): cifras rehechas con `correccion_epoca` −0,2; el «al raso» de antes (7,5) contaba un lecho que la tabla de §5.3 no le da. N6 hay que volver a medirlo._

### 6.3 Parámetros

`noche_bajo_media` 4,5 (2–8; Ourense, enero: media 8,0 y mínima media 3,4, `paleoambiente.md`) · `correccion_epoca` −0,2 (−1,5 a +0,5, [RECONSTRUCCIÓN] / [SIN VERIFICAR]) · `ola_frio_c` 4 (0–10) · `ola_frio_dias` 10 (1–30) · `ropa_c` 3 (0–8) · `lecho_c` 2 (0–5) · `confort_c` 16 (10–20) · `frio_calidad_k` 0,05 (0–0,2) · `frio_calidad_min` 0,4 (0–1) · `umbral_noche_fria` 4 (1–15). Todos de equilibrio salvo los marcados.

## 7. Efectos

### 7.1 En el rendimiento (P379)

**Factor de trabajo por descanso**, según el nivel al **empezar la franja**: el de la mañana menos el coste de las franjas anteriores del día. Es una función pura del estado del día anterior y de la agenda de hoy, `NeedsSystem::work_factor(id, slot)`.

| Nivel | Factor | Calidad («se equivoca más») |
|---|---|---|
| ≥ 50 | 1 | Su nivel |
| 35–50 | 0,9 | Su nivel |
| 15–35 | 0,75 | Un nivel menos al calcular la calidad de lo que hace (P132) |
| < 15 | 0,5 | Dos niveles menos |

- **Dónde se aplica en la etapa 1:**
  - en las **horas de obra**: `effective × work_factor(comida) × work_factor(descanso)`;
  - en la **calidad de la tarea de obra**: el nivel efectivo de `task_quality`;
  - en la **siega con lluvia**: el factor de cada adulto, junto al de la habilidad.
- **El hambre** sigue con su factor de hoy (`FoodSystem::work_factor`), sin tocarlo. Los dos se multiplican.
- **Lo que se aprende no cambia** en la etapa 1: quien está cansado practica las mismas horas.
- **Medido** (§10): en un año normal la gente que no llevas no baja nunca de 50 al empezar el día (factor medio 1,000), así que **las cifras de la construcción y de la comida no se mueven**, salvo con la norma 104 o con la persona llevada.

### 7.2 En la agenda (P380)

- **Para quien no llevas:**
  - con nivel < 35 al empezar el día, el peso de `descansar` en la elección libre se multiplica por `descanso_peso_cansada` (3);
  - con nivel < 15, solo hace las tareas fijas de su casa y descansa.
  - La agenda lee el nivel del día anterior y sigue sin escribir en nadie. Con los niveles medidos, esto casi nunca pasa, pero evita el absurdo de alguien agotado que sigue arando.
- **La persona llevada** puede hacer lo que quiera, con aviso («Estás agotada: rendirás la mitad»).
- **Embarazo, edad y lugar:** las mismas restricciones que la agenda ya aplica (`near_home_only`, edades mínimas).

### 7.3 Accidentes y salud: solo ganchos (P381)

- **Riesgo de accidente** por franja de fuerza: ×1 con nivel ≥ 35, ×1,5 entre 15 y 35 y ×3 por debajo de 15; ×1,5 más con 21 días de hambre o más. Lo da una consulta (`accident_risk(id, slot)`) y lo cuenta la herramienta de criterios. **No pasa nada** hasta que exista la salud.
- **Contadores para la salud:** el de hambre (ya existe), `noches_frio` (§6.2) y `dias_agotada` (días seguidos que acaban por debajo de 15).
- **Ánimo:** cuando exista (`personas.md` §4), las tres necesidades le restan; hoy, nada.

## 8. Lo que lee el jugador: palabras (P382)

Siempre en palabras; las cifras, solo en la vista de pruebas (`--pruebas`). Las frases las revisa Iria con la guía de habla.

| Necesidad | Palabras (de mejor a peor) |
|---|---|
| **Descanso** | descansada (≥ 75) · algo cansada (55–75) · cansada (35–55) · muy cansada, rinde menos (15–35) · agotada, rinde la mitad y se equivoca (< 15) |
| **Hambre** | Hoy, por comidas: «has comido bien» · «has comido poco» · «no has comido». Por días (contador P106): sin hambre (0) · con hambre (1–6) · hambrienta, rinde menos (7–20) · débil (21–41) · muy débil (≥ 42) |
| **Frío** (anoche) | bien abrigada (0) · algo de frío (hasta 3) · frío (hasta 6) · mucho frío (hasta 10) · aterida (más de 10) |

- **Género:** las palabras van en masculino o femenino según la persona (descansado o descansada, abrigado o abrigada, aterido o aterida). _Iria: revisadas con la guía de habla; sirven tal cual._
- **En el organizador:** `gente` y `agenda <persona>` añaden una palabra solo si es notable: muy cansada, agotada, hambrienta o mucho frío. Así no se llena de ruido.
- **En el parte:** una línea si alguien del castro está agotado o si una casa duerme con mucho frío.

## 9. Orden en el día, guardar, huella y coste

- **Orden de los sistemas:** las órdenes del día → demografía → nombres → agenda → asamblea → comida → habilidades → construcción → **necesidades**.
  - Las necesidades leen la agenda de hoy, ya con lo de la persona llevada, y la vivienda de hoy, de la construcción.
  - Escriben el nivel de mañana.
  - Los demás leen el de ayer.
- **Lo que guarda `NeedsSystem`** (índice `id − 1`, como `Share`): el nivel de descanso, el frío de anoche, `noches_frio`, `dias_agotada` y las comidas de ayer (`ate_pct`, copiado de la comida para las palabras de la mañana). `save`/`load`, huella, determinismo y robustez, como cualquier sistema.
  - No sortea nada en la etapa 1: todo es cuenta.
  - Muertes y mudanzas: el estado se queda con la persona. Quien llega recibe el nivel inicial el primer día que vive en un castro con necesidades, como en las habilidades.
- **Coste:**
  - línea nueva en la tabla de 0041, «necesidades ≤ 100 ns por persona-día»: tres lecturas de la agenda, una de la vivienda y unas cuentas;
  - la comida por persona cabe en la comida (≤ 600) porque ya recorre a cada persona;
  - total del núcleo, en torno a 2 000 de 2 500.
  - Sin medir en el núcleo: lo mide Antía con `galsim_bench --perfil`.
- **Huella de oro:**
  - la de la fundación cambia a propósito, porque hay un sistema nuevo con estado;
  - sin necesidades encendidas, la de antes;
  - con necesidades y sin órdenes de persona, la comida da la misma huella de sistema que sin ellas (N4).

## 10. Métricas (`galsim_needs_criteria`)

**Medido fuera del núcleo**, con un programa de prueba sobre la fundación real:
- 20 semillas, 2 años, adultos de 16 años o más, sin contar los 30 primeros días;
- agenda y construcción de main;
- modelo de §5–§6 en coma flotante.

El núcleo, con `Fixed`, dará cifras muy parecidas, no iguales.

| N.º | Qué | Objetivo | Medido |
|---|---|---|---|
| **N1** | **Casi nadie agotado en una semana normal:** días de adulto que acaban por debajo de 15, fuera de la siega (días 200–240) | ≤ 0,5 % | 0,00 % |
| **N2** | Y por debajo de 30 | ≤ 2 % | 0,28 % (mayo, el mes peor: 2,3 %, obra y labranza) |
| **N3** | **La siega cansa:** nivel medio de la tarde en julio y agosto | 40–60 y ≥ 8 puntos por debajo de la media del año | 51,8, frente a 59–68 el resto del año (diciembre, 76) |
| **N4** | **Y se recupera:** media de septiembre | ≥ 60 | 62,9 |
| **N5** | **Con la norma 104 al máximo de horas:** media de la tarde en la siega | ≥ 30, y ≥ 60 a los 3 días de acabar | Sin medir |
| **N6** | **Un abrigo en noviembre descansa peor que una cabaña:** misma persona y mismos días, contrafactual | Nivel de la tarde ≥ 5 puntos más bajo en el abrigo | 57,5 frente a 67,3 (−9,8) |
| **N7** | **El hambre larga no cambia sin querer:** C1–C9 de `galsim_food_criteria` y huella de la comida sin órdenes de persona | C1–C9 pasan; huella de la comida idéntica | — |
| **N8** | **La construcción no cambia sin querer:** K1–K11 | Pasan; K1 ±2 puntos, K3 ±5 % | — |
| **N9** | Factor medio de descanso de los adultos que no llevas en un año normal, sin norma 104 | ≥ 0,99 | 1,000 |
| **N10** | **Sin absurdos:** quien no llevas no acaba dos días seguidos por debajo de 15 | 0 casos | — |
| **N11** | Determinismo; guardar → cargar → seguir idéntico; robustez de `necesidades.json` y del bloque guardado | Siempre | — |
| **N12** | Coste | ≤ 100 ns por persona-día | — |

---

# Parte B · Llevar a una persona en texto (demo v0)

## 11. El problema del día: cómo encaja con la cola de órdenes (P384, P385)

**Qué pasa hoy:**
- el núcleo avanza de día en día, y la cola solo admite órdenes para un día posterior a hoy (ADR 0022);
- cuando el jugador ve la mañana del día D, ese día ya está calculado;
- con objetos sin efectos (O1) basta con corregir la presentación (Antía, `objetos-e-inventario.md` §17);
- **con necesidades no basta:** si la persona cena o duerme, tiene que contar esa misma noche, no al día siguiente.

**Requisito de diseño (P384): lo que hace la persona llevada cuenta el mismo día.** Cómo se consigue es de Antía; estas son las tres formas que veo:

| | a) El jugador manda desde el día siguiente | b) El núcleo avanza por franjas | **c) ★ El día se vive por delante en una copia** |
|---|---|---|---|
| **Qué es** | Lo que hace en D entra como órdenes de D+1, que corrigen D o se aplican en D+1 | Tres pasos por día; cada sistema trabaja por franja | El mundo real se queda al final de D−1. El texto calcula D en una **copia** con las decisiones tomadas hasta ese momento y enseña solo la franja que se vive. Cada decisión rehace la copia. Al dormir, las decisiones van a la cola real como órdenes de D (dadas en D−1, válidas) y el mundo real avanza D |
| **Qué ve el jugador** | Lo que hace no cuenta hasta mañana: cena y sigue con hambre; duerme y sigue cansado | Lo correcto | Lo correcto, igual que b |
| **Qué supone** | Poco trabajo, pero corregir un día ya calculado (comida, obra, habilidades) es delicado, y las necesidades quedan falsas un día | Rehacer comida, habilidades, obra y necesidades por franja; huellas nuevas; más coste por día (0041) | Un mundo que se pueda **clonar en memoria** (`World::save` y `load` sobre una copia hecha con los datos ya cargados, sin leer el disco) y una regla en la agenda (P385). El núcleo no cambia de paso. Coste: un día de la copia por decisión, unas 4 por día jugado |
| **Riesgo** | Incoherencias que el jugador nota | Alcance grande antes del sábado | Que clonar salga caro con 2 000 personas en Unreal (unos 5 ms por día, 0041). En modo persona el tiempo corre a 15:1 (P50), así que cabe |

**★ c, por tres razones:**
- da lo mismo que b sin rehacer el núcleo;
- es el mismo mecanismo que el sondeo de la asamblea (calcular sin cambiar nada) y resuelve también la respuesta en el momento de la conversación (`primera-persona.md` §13: la orden aplica exactamente lo que se vio);
- sirve igual para O2 («sin herramienta no hay tarea»): coger el hacha por la mañana es otra orden del mismo día.

Si Antía mide que clonar es caro, b queda como salida para Unreal. a solo vale para lo que no tiene efectos.

**La regla que lo hace posible: lo vivido no cambia (P385).**
- Lo de la persona llevada se pone **encima** del plan de la agenda **después** de planear a todos:
  - a los demás no se les mueve nada;
  - la tarea que ella tenía se queda **sin hacer ese día** (P49), y nadie la cubre;
  - al día siguiente, la casa reparte contando con lo que ha pasado.
- Así, decidir la tarde no cambia la mañana ya vista, ni la suya ni la de nadie.
- La construcción ya reparte por franjas en orden y la comida es de día, así que la regla se cumple si la agenda aplica las decisiones de la persona llevada al final.
- La única que toca a otra persona es «pedir ayuda» (§14), y solo desde la franja siguiente.
- Lo comprueba V4.

## 12. Órdenes y sucesos (al final de su lista; provisional, P386)

Caben en los 4 enteros de la cola. Sujeto: la persona llevada (o, en 603, quien habla). Todas son para el día que se vive (D) y se dan en D−1, al cerrar el día (§11).

| Orden | Quién la reclama | p0 | p1 | p2 | p3 |
|---|---|---|---|---|---|
| **600 Franja** («lo que hizo») | Agenda | Franja (0 mañana, 1 tarde, 2 velada) | Actividad (código de `actividades.json`) | Lugar (código) | Minutos (0 = la franja entera; los usa Unreal) |
| **601 Comida** | Comida | 0 almuerzo, 1 cena | Cuánto, en % (0, 50 o 100) | — | — |
| **602 Noche** | Necesidades | 0 donde duerme su casa, 1 al raso donde está, 2 velar | — | — | — |
| **603 Hablar** | Agenda | Con quién (persona presente en la franja) | Tema (1 cómo está, 2 pedir ayuda; 3 buscar apoyo y 4 contar, en B2) | Franja | Tono (0; para el diálogo con opciones, P71) |

- **Reglas comunes:**
  - se rechazan con `kInvalidTarget` (persona muerta, de otro castro o menor de 12, P47) o con `kNotPossible`;
  - la agenda comprueba lo mismo que con cualquiera: edad mínima, franja permitida, variante activa ese mes en ese lugar, embarazo y bebé (`near_home_only`);
  - `descansar` vale en cualquier lugar.
- **Ir a otro sitio** = 600 con la actividad `descansar`, o la que elija, en ese lugar.
- **Seguir la agenda no da orden.** Por eso llevar a alguien sin desviarse no cambia nada (V1).
- **Llevar a alguien no se marca en el núcleo:** lo recuerda el sobre del texto (§15), como pide `primera-persona.md` §13.

### 12.1 «Se escaquea» (P389)

- Si 600 cambia una franja cuya tarea no era `descansar`, la agenda anota el suceso **franja desatendida** (tarea esperada y tarea hecha).
- Con 3 o más en 7 días, el parte lo dice en boca de los suyos («Tu madre no dice nada, pero hoy ha ido ella a por el agua»).
- Es la «opinión de los suyos» de P49 hasta que existan las relaciones; entonces, la opinión leerá estos mismos sucesos.

### 12.2 Sucesos nuevos (al final de `event_kinds.hpp`; hoy desde el 26)

| Suceso | Sujeto | Objeto | Valor |
|---|---|---|---|
| Franja desatendida | Persona | Franja | Actividad esperada \| hecha << 8 |
| Conversación | Quien habla | Con quién | Tema \| respuesta << 8 (código de reacción, §14) |
| Ayuda pedida | Quien pide | A quién | 1 sí / 0 no \| motivo << 8 |
| Agotamiento | Persona | — | Nivel al acabar el día (solo al cruzar por debajo de 15, para la crónica) |

## 13. Lo que ve el jugador en `galsim_texto` (P387)

**Entrar y salir:**
- `llevar <nombre o número>`, desde el organizador. Vale para cualquier vivo de Castrolandín de 12 años o más (P47).
- La primera vista es la franja en curso del día siguiente: el organizador ya ha visto el día de hoy.
- `soltar` vuelve al organizador:
  - lo decidido del día en curso entra en la cola;
  - el día no avanza hasta que el organizador lo pida, y lo que queda de él sigue la agenda.
- Si la persona muere, una línea, y de vuelta al organizador (§3 de `primera-persona.md`).

**La vista de una franja** (ejemplo; frases de muestra, pendientes de Iria):

```
— Tarde · 14 de mayo · Anderca (31 años), de la casa de Boutius —
Estás en los campos, con Boutius y Clutamus. Escardáis la escanda.
Se oye a Clutamus arrancar hierbas y, lejos, un cuco en el robledal.
Se espera de ti: escardar hasta que caiga el sol.
Cómo estás: algo cansada. Has comido al salir. Anoche no pasaste frío.
> seguir · hacer <tarea> [en <lugar>] · ir <lugar> · descansar · hablar <persona> como-esta|ayuda · casa · yo · ayuda
```

- **Dónde, con quién y qué hacen:** la agenda de la copia. Están con ella los que comparten franja y lugar, y de cada uno se dice qué hace.
- **Qué ve y oye:**
  - el ruido de las actividades de los presentes (`Noise` de `actividades.json`: suave o fuerte);
  - la obra, si está en ella (`task_of`, estado de la cabaña);
  - el campo según el mes del calendario;
  - la temporada.
  - Como mucho 2–3 líneas (P56). No hay lluvia del día (A2).
- **Lo que se espera de ti:** lo que la agenda le había puesto antes de sus decisiones. Hace falta la consulta `expected(id, slot)`, derivada y sin guardar.
- **Cómo está:** las palabras de §8, del nivel al empezar la franja.

**Órdenes del modo persona** (un espacio de órdenes propio, para que `seguir` y `dejar` no choquen con las del organizador):

| Orden | Qué hace | Orden del núcleo |
|---|---|---|
| `seguir` | Hace lo esperado y pasa a la franja siguiente | Ninguna |
| `hacer <tarea> [en <lugar>]` | Cambia de tarea; si no puede, dice por qué en palabras («Con la barriga de ocho meses no vas a segar») | 600 |
| `ir <lugar>` | Va y se queda, descansando, salvo que luego diga `hacer` | 600 |
| `descansar` | Descansa en la franja | 600 (actividad 0) |
| `hablar <persona> como-esta` / `ayuda` | §14 | 603 |
| `no-comer` / `comer-poco` | Se salta la comida siguiente o come la mitad. En la velada en casa, comer es automático (P51) | 601 |
| `dormir` · `dormir-aqui` · `velar` | En la noche: donde duerme su casa (por defecto), al raso donde está, o no dormir. Cierra el día | 602 (salvo `dormir`) |
| `casa` | Lo que ella sabe de su casa: semanas de comida (en palabras, la reserva exacta si es ella quien la lleva), dónde duermen y su cabaña | — |
| `yo` | Su ficha: edad, casa, necesidades, los dos oficios en que más destaca | — |
| `dias <N>` | Vive N días siguiendo la agenda, con una línea por día (para avanzar sin soltarla) | Ninguna |
| `soltar` | Vuelve al organizador | — |

**La noche** es una vista más: dónde va a dormir, con qué frío y cómo ha ido el día. Incluye lo que hizo, lo que comió y los sucesos del castro en el día (nacimientos, muertes, obras, asamblea), que no tienen franja.

**Ritmo:** un día seguido son 4 órdenes (`seguir` ×3 y `dormir`); un día con desvíos, unas 6–8.

**Asamblea:** si cae en el día, la franja es `reunirse` y el resultado sale en la noche. La postura propia es de B2. La víspera, el texto avisa: «Mañana hay asamblea: si quieres proponer algo, `soltar`».

## 14. Hablar, lo mínimo (P388; `primera-persona.md` §9)

- **Con quién:** alguien presente en su franja y lugar.
- **«Cómo está»:**
  - la otra persona contesta con su estado en palabras: sus necesidades (§8), las semanas de comida de su casa, dónde duerme y la cabaña;
  - el tono sale de su carácter de la asamblea y del parentesco;
  - deja el suceso «conversación» con un **código de reacción** (bien, cansada, preocupada por la comida, sin techo…) para colgarle después el diálogo con opciones (P71).
  - No cambia nada más en la etapa 1.
- **«Pedir ayuda»:** que venga con ella **la franja siguiente** a lo que ella vaya a hacer.
  - **Dice que no** si tiene una tarea fija de su casa (agua y leña, moler, cuidar a los niños, el turno del ganado), si está agotada o si es menor de 12. Lo dice con su motivo («Me toca el ganado»).
  - **Si no:** dice que sí con probabilidad 0,9 si es de su misma casa, 0,6 si es pariente (parentesco ≤ 4, P83) y 0,3 si no lo es. El sorteo es del flujo de la persona, del día y del número de la conversación.
  - Si acepta, su franja siguiente se pone encima de su plan, como la de la persona llevada (P385), y su tarea se queda sin hacer.
- **La respuesta se ve en el momento:** la copia del día (§11) la calcula con la misma orden que luego entra en la cola. Se ve lo mismo que pasa.

## 15. Guardar y cargar

- `guardar` en el modo persona guarda:
  - el mundo real (al final de D−1);
  - en el sobre del texto (`TextGame::kSaveVersion` 1 → 2): la persona llevada, la franja en curso y las decisiones de D aún sin entrar en la cola, unas pocas órdenes.
- Un sobre de la versión 1 sigue cargando, sin nadie llevado.
- `cargar` rehace la copia y enseña la misma franja.
- La prueba `texto_guardar` añade un guion que corta a mitad de un día llevado (V3).

## 16. Criterios de la parte B

| N.º | Qué | Cómo |
|---|---|---|
| **V1** | **Llevar sin desviarse no cambia nada** | Guion `llevar_un_ano.txt`: el de `un_ano.txt` llevando a una persona todo el año con `seguir`. Misma huella que `un_ano.txt` |
| **V2** | Repetir da lo mismo | `--repetir` y `galsim --agenda --ordenes` de una partida con desvíos, comidas, noches y conversaciones: misma huella (como `texto_repeticion`) |
| **V3** | Guardar a mitad del día | Cortar un día llevado en la tarde, guardar, salir, `--cargar` y seguir: misma huella y mismas órdenes |
| **V4** | **Lo vivido no cambia** | 200 días al azar con decisiones al azar: tras cada decisión, las franjas ya vistas (de todos) son idénticas en la copia nueva |
| **V5** | **«El vago»** | Guion `vago.txt`: un adulto que descansa todas las franjas una semana. Su casa pierde ≥ 90 % de sus horas de obra esperadas; 7 o más franjas desatendidas; el parte lo dice desde la 3.ª; nadie de su casa muere de hambre por ello; él acaba descansado (≥ 90) |
| **V6** | **«El ayuno»: la persona que no come se debilita como cualquier otra** | Guion `ayuno.txt`: `no-comer` en todas las comidas 21 días. Su contador de hambre llega a 21 (si su casa come bien), su factor es `trabajo_hambre_media` (0,75) como el de cualquiera con 21 días, y baja de uno en uno al volver a comer |
| **V7** | **«El desvelo»** | `velar` 3 noches seguidas trabajando de día: muy cansada tras la 2.ª, agotada durante el 4.º día (factor 0,5 en la obra, calidad 2 niveles menos); dos noches buenas la devuelven por encima de 50 por la mañana |
| **V8** | **«Al raso en enero»** | `dormir-aqui` en el monte en enero: «mucho frío», calidad del sueño ≤ 0,6 y `noches_frio` sube; mismas cuentas que para quien duerme en un abrigo |
| **V9** | Ningún absurdo | La persona llevada pasa las comprobaciones de la agenda (embarazo, edad, lugar): toda orden 600 imposible se rechaza con su motivo |
| **V10** | Coste | Una vista de franja (clonar más un día de copia) ≤ 2 ms en `release` en la fundación; medido con `galsim_bench --texto` |

## 17. Etapas siguientes

- **B2 (con O1):**
  - `llevas`, `coger`, `dejar`, `dar` y `comer` de lo que lleva (500–504), con la consulta `planned_user` de Antía;
  - cenar fuera si lleva comida, y cenar o dormir en casa de un pariente (con su deuda de *roga*, P342);
  - «buscar apoyo» y «contar», con la memoria y la opinión;
  - postura en la asamblea.
- **A2:** enfermar (según la pregunta 16), lluvia del día, carga por peso (P338), leña del fuego y ánimo.
- **B3 (Unreal):** las mismas órdenes con minutos; P49 con su hora de margen; bostezos, tiritona y andar cansado para comunicar las necesidades sin cifras (Xoán: postura y gesto; Uxía: respiración y tiritona cercanas).

## 18. Provisionales de detalle (P370–P392)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P370 | Etapas: A1 (necesidades) y B1 (persona en texto) primero; B2 con O1; A2 con salud, O3 y O4 | Todo a la vez; objetos antes | Qué llega a la demo v0 |
| P371 | Tres necesidades en la etapa 1: comida (comidas del día y hambre de P106), descanso (0–100) y frío de la noche | Las siete de 0009 §1 a la vez | Ficha y parte |
| P372 | Dos comidas: almuerzo (1/3) y cena junto al hogar (2/3); pendiente de Iria (Estrabón III 3, 6, una al día) | Una sola; tres | Lo que pierde quien no está |
| P373 | Almuerzo si durmió donde su casa; cena si pasa la velada cerca de casa; lo que no come se queda en la casa | Comer siempre; comer fuera de la casa | Persona llevada |
| P374 | Hambre por persona: regla P106 con ración de la casa × parte comida; la de quien no llevas no cambia | Seguir por casa | Persona llevada |
| P375 | Descanso: coste 3 por hora de dureza 1; la noche recupera 0,5 × calidad × lo que falta; descanso de día 0,04 por hora; velar, nada | Coste fijo por día; recuperación fija | Cansancio de todos |
| P376 | Dureza de las 13 actividades (tabla de §5.2) | Por tipo de esfuerzo de la agenda | Cansancio por tarea |
| P377 | Calidad y abrigo por sitio de dormir (tabla de §5.3, sobre P64) | Igual en todos | Abrigo frente a cabaña |
| P378 | Frío: noche = media del mes − 4,5 − 0,2 (corregido por Iria); ropa +3, lecho +2; confort 16; calidad × (1 − 0,05 por grado); ola de frío −4 °C 10 días | Sin frío hasta la salud | Noches de abrigo y al raso |
| P379 | Rendimiento por nivel al empezar la franja (1 · 0,9 · 0,75 · 0,5) en horas de obra y siega con lluvia; calidad −1 y −2 niveles | Sin efecto; factor continuo | Obra y siega |
| P380 | Agenda: quien no llevas, con < 35 descansa más (×3) y con < 15 solo tareas fijas; la llevada puede, con aviso | Sin efecto en la agenda | Gente agotada |
| P381 | Accidentes y salud solo como ganchos (riesgo calculado, contadores) | Accidentes ya | Nada visible hasta la salud |
| P382 | Necesidades en palabras (§8); en el organizador, solo lo notable | Cifras | Texto |
| P383 | Las horas de más de la norma 104 cansan con dureza 1 | Sin coste | Siega apretada |
| P384 | Lo que hace la persona llevada cuenta el mismo día (★ día por delante en una copia; la técnica es de Antía) | Desde el día siguiente; núcleo por franjas | Comer y dormir |
| P385 | Lo de la persona llevada se pone encima del plan sin mover a nadie; su tarea se queda sin hacer ese día | Reasignar la tarea | Lo vivido no cambia |
| P386 | Órdenes 600–603 (franja, comida, noche, hablar) | Otros códigos | Contrato con el núcleo |
| P387 | Modo persona en `galsim_texto` con sus órdenes propias (§13) | Órdenes mezcladas con las del organizador | Texto |
| P388 | Hablar en B1: «cómo está» y «pedir ayuda» (sí o no según tarea fija, cansancio y parentesco: 0,9 · 0,6 · 0,3) | Los 4 temas de §12 de `primera-persona.md` | Conversación |
| P389 | «Se escaquea»: suceso de franja desatendida; con 3 en 7 días, lo dice el parte | Sin aviso hasta tener opiniones | Desvíos |
| P390 | Sobre del texto v2: persona llevada, franja y decisiones del día | Guardar solo al dormir | Guardar |
| P391 | En texto se puede llevar a cualquier vivo de Castrolandín de 12 años o más (P47) | Solo cabezas de casa | Elegir |
| P392 | Coger, dejar y dar, en B2 con O1 | En B1 | Demo v0 sin objetos |

### 18.1 Ajustes tras implementar A1 (P408–P410; ADR 0047 de Antía)

- **P408 · N7 se mide aislando la comida.** El factor de cansancio sigue siendo **por franja** (P379): baja a 0,9 en torno al 1 % de las tardes, y eso cambia la obra, la agenda y, por la norma 100, la siembra. Es un efecto buscado. N7 queda así: (a) la comida por persona no cambia nada sin órdenes de persona (huella de la comida idéntica con `food->set_needs(nullptr)`, 20 de 20), y (b) C1–C9 de `galsim_food_criteria` pasan con las necesidades encendidas. No se exige la huella de la comida idéntica con todo encendido. _Otra opción: factor por el nivel al empezar el día (huella idéntica, pero quien trabaja mañana y tarde no nota el cansancio hasta el día siguiente)._
- **P409 · Quien acabó ayer agotado no hace horas de más.** Con la norma 104, quien acabó el día anterior por debajo de `umbral_agotada` (15) siega solo su jornada normal ese día. Quita los 3 casos de dos días seguidos bajo 15 con 12 h diarias (N10). La persona llevada puede hacerlas igualmente, con aviso.
- **P410 · `frio_calidad_min` (0,4) es el suelo de la calidad final del sueño** (sitio × frío), no del factor de frío. En la práctica solo cuenta al raso con ola de frío (la persona llevada, B1). Es lo que pedía P378 («nunca menos de 0,4»).

## 19. Pregunta para el director (rumbo)

_Respondida el 16-12 por la tarde, ampliada ([0048](../decisiones/0048-mojarse-enfermedad-jugable-y-clima-con-efectos.md)): enfermedad realista y jugable, con contagio y muerte posibles; se concreta en la parte C. Se deja el texto de la pregunta como estaba._

**16. ¿Enferma ya la persona que llevas en la demo v0?**

- **Contexto:** dijiste que la persona «pasa frío y enferma» (0046). Hoy no existe la salud: solo hay muerte de fondo por edad y la mortalidad añadida por hambre larga. Hacer enfermedades de verdad, con contagio y causas reales (0015, epidemias), es un sistema propio que aún no está investigado del todo.
- **Opciones:**
  - **a) Sin enfermar en la v0.**
    - **Qué es:** el frío y el cansancio se cuentan y bajan el rendimiento; enfermar llega con la salud.
    - **Qué verías:** «mucho frío» y «agotada», sin enfermos.
    - **Qué supone:** nada más; la v0 llega antes.
  - **b) ★ Un catarro sencillo en la v0.**
    - **Qué es:** las noches de frío seguidas, el hambre y el agotamiento suben la probabilidad de un catarro de unos días. Con fiebre, la persona se queda en casa y rinde menos; se cura sola. No mata ni se contagia en la v0.
    - **Qué verías:** «Anderca tose y tiene fiebre: hoy no sale».
    - **Qué supone:** poco trabajo en el núcleo, más la base de Iria (frío y enfermedad respiratoria, `salud-medicina-y-curacion.md`). El contagio y la muerte, con la salud.
  - **c) Esperar a la salud completa antes de la v0.**
    - **Qué es:** retrasar la v0 hasta tener enfermedades con contagio.
    - **Qué supone:** semanas más de investigación y núcleo.
- **★ b**, porque cumple lo que pediste (el frío tiene consecuencias de verdad) sin esperar a un sistema grande. Además, deja montado el gancho para la salud completa.
- **Iria (16-12): b**, si el riesgo sube sobre todo con el invierno, el hambre y el agotamiento (que el frío por sí solo cause el catarro está discutido) y el códice dice que «sin contagio» es una simplificación (`trabajo-tiempos-y-rendimientos.md` §10.5).
- **Para el chat:**
  - **a)** sin enfermar todavía, solo frío y cansancio;
  - **b) ★** un catarro sencillo, sin contagio ni muerte;
  - **c)** esperar a la salud completa.

## 20. Lista → Iria y → Antía

**→ Iria:** _respondido el 16-12 en `historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md` §10, con las correcciones marcadas «Iria» en este documento._
1. **Comidas al día y cuándo** (P372). Estrabón III 3, 6 («una sola vez al día», de pueblos del Duero) frente a la analogía campesina. ¿Una, dos o tres comidas, y cuál es la principal?
2. **Horas de sueño y la noche de invierno.** Hoy la noche no limita (deja 11–12 h libres), pero hace falta para `velar` y, en Unreal, para dormir unas horas. ¿Hay base para el sueño en dos tramos o es una idea discutida?
3. **Dureza de las 13 actividades** (P376). ¿Tablas de coste energético (FAO/OMS/ONU 2004, [SIN VERIFICAR]) o lo que diga `trabajo-tiempos-y-rendimientos.md`? En especial, moler a mano, segar y acarrear.
4. **Temperaturas de Castrolandín** (P378): media y mínima de cada mes en la estación más parecida (altitud y distancia a la costa), la corrección del Hierro II y la ola de frío B (cuántos días y cuántos grados).
5. **Cuánto abriga cada sitio** (P377): cabaña de barro y brezo con hogar, abrigo de ramas con fuego delante, sayo de lana y lecho (Estrabón III 3, 7: duermen en el suelo, sobre lechos de paja). Analogías experimentales (Butser, Castell Henllys), marcadas [SIN VERIFICAR] si no se pueden leer.
6. **El fuego de la noche:** ¿se mantenía encendido o se cubrían las brasas? ¿Cuánta leña por noche? Es para O3.
7. **Frases** de §8, de §13 y de «cómo está», con la guía de habla.
8. **Para la pregunta 16:** qué enfermedades respiratorias y de frío se pueden suponer, y con qué certeza.

**→ Antía:**
- Viabilidad de §11 c (clonar un mundo en memoria con los datos ya cargados) y su coste. Si sale caro, dime el número y miramos b.
- Que la agenda aplique la persona llevada al final del plan (P385) y dé `expected(id, slot)` y una consulta de «qué puede hacer» por franja, con su motivo.
- La comida por persona (§4) sin mover la huella de la comida cuando no hay órdenes (N7).
- `galsim_needs_criteria` con N1–N12 y los guiones de V1–V9.
- La línea de 0041.

## 21. Riesgos

- **Microgestión:** comer y dormir no deben ser recados. Por eso son automáticos en casa (P51) y la persona solo da orden para **apartarse** de lo normal.
- **Necesidades que no se notan:**
  - con la agenda equilibrada, la gente que no llevas casi nunca baja de 50 (N9);
  - es lo que se pide («las cifras no cambian sin querer»), pero el jugador solo lo verá en la siega apretada, en los abrigos y en la persona llevada;
  - si en la demo parece que «no pasa nada», se sube `coste_hora` y se mide con N1–N3.
- **El día por delante:** si clonar sale caro o se cuela algo que no respete «lo vivido no cambia», la vista miente. V4 lo vigila.
- **Cifras inventadas:** temperaturas interpoladas, durezas y abrigos son equilibrio o reconstrucción hasta que Iria las ancle (§20). Nada entra en `data/` sin su `certeza`.
- **Alcance antes del sábado:** si no llega todo, A1 y la vista de B1 con `seguir`, `hacer`, `ir`, `descansar`, `dormir` y `velar` ya son una demo. Hablar y comer a mano pueden quedar para el día siguiente (0046 §1: «sin prisa»).

---

# Parte C · Mojarse, salud y clima (etapa A2a; decisión 0048)

_Roi, 16-12-2026, tarde. Responde a [0048](../decisiones/0048-mojarse-enfermedad-jugable-y-clima-con-efectos.md): «si llueve se mojan y van a querer secarse; tienen un cierto aguante; si están más de 3 horas mojados sufren riesgo de enfermar […] La enfermedad tiene que ser realista pero jugar; el clima tiene efectos reales con probabilidades que nosotros imponemos en la salud, rendimiento y humor». Encaja **encima de A1 tal como la ha hecho Antía** (`needs.hpp` de `claude/necesidades`, ADR 0047): no cambia nada de N1–N12; añade campos a `PersonNeeds` y lectores nuevos. Lo nuevo es provisional, **P393–P407** (§33). Sin pregunta de rumbo: 0048 deja el alcance a Roi e Iria como provisional, para enseñarlo en la demo. Pendiente de la revisión de Iria (→ Iria, §34)._

## 22. En una frase y qué entra

Cada día tiene su **tiempo** (lluvia por franjas, helada, calor), sacado del tipo de año que ya sortea la comida. Quien trabaja al raso con lluvia **se moja**; bajo techo y junto al hogar **se seca**; la agenda **aparta del agua** lo que se puede aplazar y deja lo que no (el ganado, la siega). Pasadas **3 horas mojada**, sube el riesgo de **catarro**, que también llega por la estación y por **contagio dentro de la casa**. Un catarro con calentura puede complicarse en **mal de pecho** (pulmonía), que puede matar sobre todo a niños pequeños y a viejos, más con hambre, agotamiento, frío y sin nadie que cuide. El clima deja además un **valor de ánimo** por persona y día, para las emociones cuando lleguen.

| Entra en A2a (P393) | Fuera (más adelante) |
|---|---|
| Tiempo del día (§23); mojarse y secarse (§24); la agenda con lluvia (§25); efectos del clima en el rendimiento (§26); catarro y mal de pecho con contagio en la casa (§27–§28); cuidar (§28.3); gancho de ánimo (§29); palabras y parte (§30); la persona llevada (§31); métricas S1–S14 (§32) | Las demás dolencias de `salud-medicina-y-curacion.md` §1.3 (diarreas, heridas, tuberculosis…); remedios y aprendizaje de quien cura (P140, 0008 §5) más allá del factor de §28.3; contagio entre casas y epidemias (0016); leña que se gasta (O3); el sistema de emociones; niebla y viento |

## 23. El tiempo de cada día (P394)

**Hoy** solo hay tiempo por año (`YearWeather`: tipo de año y sucesos A–G, más la tormenta local). **Lo nuevo** es el tiempo de cada día, que no cambia ninguna cosecha: es coherente con los sucesos del año, pero las cosechas siguen saliendo solo de `YearWeather` (la huella de la comida no cambia por él).

### 23.1 Qué tiene un día

| Campo | Valores | Para qué |
|---|---|---|
| Lluvia de cada tramo | por **mañana, tarde, velada y noche**: nada · orballo · lluvia · temporal | Mojarse (§24), agenda (§25), rendimiento (§26), palabras |
| Helada al amanecer | sí / no | Rendimiento de la mañana al raso, ánimo, riesgo (como noche fría) |
| Calor de tarde | sí / no | Cansancio y rendimiento de la tarde al raso, ánimo |
| Racha | días seguidos con lluvia o temporal en algún tramo | Ánimo («harta de lluvia») |

### 23.2 Cómo se sortea

- **Día de lluvia o no:** cadena de dos estados (el día de lluvia tiende a seguir a otro): probabilidad del mes `p` (días de lluvia del mes / días del mes), persistencia `p11` = máx(0,65, p) y `p01` = p × (1 − p11) / (1 − p), para que la media del mes sea la de la tabla.
- **Modificadores del año** (de `YearWeather`, ya sorteado): año lluvioso, p × 1,15; suceso húmedo en su ventana (A octubre–noviembre, D mayo–junio, E julio–agosto, G septiembre), p × 1,5; verano seco (F), junio–agosto × 0,4; p nunca pasa de 0,85.
- **Intensidad del día de lluvia:** de octubre a marzo, orballo 30 %, lluvia 45 %, temporal 25 %; de abril a septiembre, 40 %, 45 % y 15 %.
- **Qué tramos llueven:** cada uno de los cuatro con probabilidad 0,5 (orballo), 0,6 (lluvia) u 0,85 (temporal), con la intensidad del día; si no sale ninguno, uno al azar.
- **Helada y calor:** cada día, con la probabilidad del mes (tabla).
- **Azar:** flujo propio de la comarca (etiqueta nueva, p. ej. `WDAY`), por año agrícola y día. No toca el azar de nadie más.
- **Se calcula, no se guarda:** el año entero se puede generar a partir de la semilla y de `YearWeather`, así que es un índice derivado que se rehace tras cargar (patrón ADR 0029).
- **Requisito para Antía:** el tiempo del día D tiene que conocerse **antes de la agenda de D**. El 1 de octubre la comida sortea el año después de la agenda; dos salidas, a su elección: adelantar el sorteo del año a antes de los sistemas, si no mueve la huella de la comida, o que el 1 de octubre use solo la probabilidad del mes, sin modificadores.

### 23.3 Datos (en `data/clima.json`, registros nuevos `dia_mes` y parámetros)

| Mes | E | F | M | A | M | J | J | A | S | O | N | D |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Días de lluvia | 15,5 | 13 | 12 | 13 | 12 | 7 | 5 | 5,5 | 9 | 14 | 15,5 | 16,5 |
| Días de helada | 4,1 | 3 | 1,5 | 0,2 | 0 | 0 | 0 | 0 | 0 | 0,2 | 1 | 3,3 |
| Días de calor | 0 | 0 | 0 | 0 | 0,5 | 1,5 | 3 | 3 | 1 | 0 | 0 | 0 |

- **Base:** días de lluvia al año en Santiago, 139,5, y días de helada, enero 4,1 y año 13,3 (AEMET, `paleoambiente.md`, [CONSENSO]); enero de Lugo y de A Coruña, 14 días de lluvia. El reparto por meses es [RECONSTRUCCIÓN] con la forma de Lugo y el máximo de octubre a enero ([CONSENSO], `paleoambiente.md`); los días de calor son **equilibrio** sin dato. Persistencia 0,65, intensidades, tramos y modificadores: **equilibrio**. → Iria: normales mensuales de Santiago (bloqueado, `tareas-pc.md` §4.12). **Iria (16-12):** los «días de lluvia» de las normales de AEMET son días con **1 mm o más**; un día de solo orballo suele quedar por debajo y no entra en esa cuenta, así que los días con orballo del juego pueden ser algo más que 139,5 sin contradecir la fuente. La fila de la tabla suma **138**, no 139,5 (equilibrio; da igual, pero que la nota no diga otra cosa). Para el Hierro II, la corrección de `paleoambiente.md` (+0,3 °C de época y −0,5 de base preindustrial) no mueve las heladas de forma apreciable: vale la tabla actual. Persistencia 0,65: sin base leída, equilibrio.
- **Medido** (100 semillas × 3 años de la fundación): 148 días de lluvia al año (139,5 + los años lluviosos), de 5,4 en julio a 17,3 en noviembre.

## 24. Mojarse y secarse (P395, P396)

**Dónde se está en cada franja:** el lugar del plan (`task_of`, el plan de la agenda) y, de noche, donde duerme (`site`, P377).

| Lugar | Con lluvia |
|---|---|
| `casa` (cabaña, castro viejo, con parientes) | A cubierto, junto al hogar: no se moja; se seca |
| `casa` cuando la casa duerme en **abrigo** (o sin vivienda) | El abrigo **gotea solo con temporal**: se empapa tras 4 × el tiempo de empaparse; con fuego delante se seca algo más despacio |
| `bosque` | Al raso, pero bajo los árboles: tarda el doble en empaparse |
| `croa`, `campos`, `pasto_monte`, `rio_fuente`, `fuera`, `barrero` | Al raso |
| Al raso de noche (solo la persona llevada, 602) | Al raso, y duerme mojada (§24.3) |

### 24.1 Empaparse

- Al raso, con lluvia en la franja, se está **empapada** tras `empapar_min`: **150 min con orballo, 60 con lluvia y 20 con temporal**. Es el aguante del sayo de lana, en el que se envuelven (Estrabón III 3, 7; [RECONSTRUCCIÓN] que abrigue de la lluvia; cifras de **equilibrio**). **Iria:** Estrabón solo dice que visten sayos bastos y negros y duermen en ellos; no habla de lluvia ni de lana grasa o sin desengrasar. Que un paño grueso de lana resista un rato la lluvia y siga abrigando mojado es una propiedad general de la lana ([RECONSTRUCCIÓN]; sin ensayo leído con cifras).
- Desde ese momento, cuenta el **episodio mojada**: minutos seguidos mojada, hasta que se seca.

### 24.2 Secarse

- **Junto al hogar** (casa con fuego): `secar_hogar_min` **60**.
- **En el abrigo**, con fuego delante y sin temporal: **90**.
- **Al raso sin lluvia:** **240**.
- Los minutos de secarse **cuentan dentro del episodio**: quien llega empapado tras 2 h y 30 min tarda una hora más en estar seco (3 h y 30 min en total).
- Toda velada es cerca de casa; con lluvia, la de la croa pasa a casa (§25). Así, quien no llevas **se acuesta seco**, salvo en un abrigo con temporal.

### 24.3 La noche mojada

- Quien se acuesta mojado (abrigo con temporal, o la persona llevada al raso con lluvia): todo lo que falta de noche cuenta en el episodio y la noche suma `mojado_frio_c` (**4 °C**) al frío de P378. Así, una noche mojada en el abrigo es mala para el sueño (§6.1) y para la salud (§27).
- En la cabaña con techo nadie duerme mojado: el sayo se seca junto al hogar en la velada y luego **se duermen envueltos en él**, como dice Estrabón (III 3, 7) ([RECONSTRUCCIÓN] el secado). _Iria: antes decía que el sayo se colgaba junto a las brasas para la noche, lo que choca con la fuente._

### 24.4 El aguante (P396, dato del director)

- **Aguante** `aguante_mojado_min` = **180** (3 horas). Es el umbral del director, no un equilibrio.
- **Exceso del día** = la suma, en los episodios cerrados ese día, de lo que pasa de 180 min (en horas, hasta `exceso_max_h`, 6). Es lo que sube el riesgo de catarro (§27.2).
- **Lo que guarda la persona** (campos nuevos de `PersonNeeds`): `wet_min` (episodio abierto al acabar el día, casi siempre 0), `wet_excess_min` (exceso de ayer, para las palabras y el riesgo) y `wet_days` (días seguidos con exceso, para las palabras).

## 25. La agenda con lluvia: querer secarse (P397)

La agenda lee el tiempo del día (§23), **igual que lee la vivienda de ayer**, y sigue sin escribir en nadie.

### 25.1 Qué hace cada tarea con lluvia (campo `lluvia` de cada actividad en `necesidades.json`)

| Comportamiento | Actividades | Qué pasa |
|---|---|---|
| **A cubierto** (ya lo están) | descansar, moler, hilar y tejer, cuidar, reunirse en casa | Nada. Si su lugar era la croa, pasan a casa |
| **Aplaza** (con lluvia o temporal en la franja; con orballo, sigue) | labrar, sembrar y escardar, recolectar, cazar y pescar; construir **solo con temporal** (P412) | La franja se rehace entre lo de casa (moler, hilar, cuidar, descansar) con su flujo. Columela (II 12, 9: *pluviales quoque et feriarum […] quibus non aratur, dies quinque et quadraginta*) cuenta 45 días al año sin arar por lluvia y fiestas ([CONSENSO] sobre el texto; Iria: es Italia en el s. I d. C. y junta lluvia y fiestas, así que solo sirve de analogía para el principio de aplazar, no para la cifra) |
| **Vuelve** | acarrear agua y leña; construir con orballo o lluvia (P412) | Sale, y a los `vuelta_min` (**60**) de estar empapada vuelve a casa a secarse; el resto de la franja, en casa |
| **Sigue** | pastorear; segar y trillar | No se deja: el ganado come igual y la siega no espera (0048: «sin romper el trabajo que no se puede dejar») |

### 25.2 Querer secarse

- **Quien empieza una franja mojado** y no tiene una tarea que «sigue» pasa primero por casa a secarse (`secar_hogar_min`) y luego hace la suya con lo que queda de franja.
- **Relevo del ganado:** quien acaba la mañana empapado pastoreando no repite por la tarde si en su casa o en la vecera hay otra persona libre para el turno; si no la hay, sigue.
- **Sin tocar lo fijo:** el turno del ganado, el agua y la leña de la casa y la siega se hacen igual; lo que cambia es quién y cuánto rato.
- **Consultas derivadas** para el texto y la obra: `rain_moved(id, slot)` (la tarea que tenía antes de la lluvia, como `moved_from`) y `dried_min(id, slot)` (minutos que pasó secándose).

### 25.3 Medido (fuera del núcleo; §32)

- Con estas reglas: **13,9** episodios de más de 3 h por persona y año, sobre todo **pastoreando (42 %) y segando (21 %)**, de mayo a septiembre (en invierno el ganado está al abrigo).
- Sin ellas: **48,4**. Querer secarse quita **tres de cada cuatro** episodios y casi la mitad de los catarros (1,74 frente a 3,35 por persona y año).

## 26. El clima en el rendimiento (P398)

`NeedsSystem::work_factor(id, slot)` multiplica, además del cansancio (P379), por el **factor de clima** de la franja, función pura del plan de hoy, del tiempo de hoy y del estado de ayer:

| Situación (al raso) | Factor | Cansancio | Base |
|---|---|---|---|
| Orballo | 0,95 | — | Equilibrio |
| Lluvia | 0,85 | — | Equilibrio |
| Temporal (solo lo que «sigue») | 0,7 | — | Equilibrio |
| Helada, en la mañana | 0,9 | — | Equilibrio (manos frías, suelo duro) |
| Calor, en la tarde, tarea de dureza ≥ 0,8 | 0,9 | Dureza × 1,25 | Equilibrio |
| Minutos de secarse o de vuelta a casa | No se trabajan | — | §25 |

- **Dónde se nota:** en las horas de obra (como P379) y en la siega con lluvia; lo aplazado es una franja que no se trabajó.
- **Medido:** se pierde un **19 %** de los minutos de obra por la lluvia. Es a propósito (0048: «efectos reales en el rendimiento»), pero **mueve la construcción**: K1–K11 hay que volver a medirlos. Si las cabañas no llegan antes del invierno, la palanca es que construir «vuelva» con lluvia en vez de aplazar (P397), no inflar otras cifras. Idea para después: una norma «trabajar con lluvia en la obra» (dilema: techo antes del invierno frente a catarros).
- **La persona llevada** tiene los mismos factores y su aviso («Con este temporal rendirás poco»).

## 27. El catarro (P399, P400)

### 27.1 Qué es

- **Infección respiratoria leve**, la más probable por analogía (`salud-medicina-y-curacion.md` §1.3, [RECONSTRUCCIÓN]; el humo del hogar sin chimenea la agrava). En el juego, «catarro».
- **Dura** 5–9 días. Contagia los 4 primeros. Tras curarse, **30 días sin volver a cogerlo** (simplificación: hay muchos virus distintos).
- En un **35 %** de los casos, con **calentura** los 2–4 primeros días (× 1,3 si es vulnerable, × 1,3 con 65 años o más).

| Fase | Agenda | Rendimiento | Descanso |
|---|---|---|---|
| Con calentura | **En casa:** descansa; no hace tareas (las fijas pasan a otro de la casa, como con quien está agotado, P380) | — | Descansar recupera como de día (§5.1) |
| Tos, sin calentura | Hace lo suyo | × 0,9 | Normal |

### 27.2 Qué lo trae: probabilidad de empezar un catarro cada día

`p = 1 − (1 − p_estación) × (1 − p_mojado) × (1 − p_contagio)`, con:

- **Estación:** `base_mes` × vulnerabilidad × frío. Por día: **0,0035 de octubre a marzo, 0,0015 en abril, mayo y septiembre, 0,0007 de junio a agosto** ([CONSENSO] de la medicina actual: más catarros en la estación fría; cifras de **equilibrio**).
- **Mojado:** `k_mojado` (**0,03**) × horas de exceso de ayer (§24.4, máx. 6) × estación (1 en octubre–marzo, 0,6 en abril, mayo y septiembre, 0,3 en verano) × vulnerabilidad. Es el riesgo que pide el director pasadas 3 horas. Ejemplo: 2 h de más en enero, 6 %; con hambre y agotada, 13–18 %.
- **Contagio:** por cada enfermo contagioso que duerme en la misma casa, `p_contagio` (**0,03**) × vulnerabilidad; × 1,5 si duermen en abrigo o con parientes (apretados). Ver P400.
- **Vulnerabilidad** (se multiplican): hambre (contador P106) ≥ 7 días × 1,25, ≥ 21 × 1,5, ≥ 42 × 2; cansancio de la mañana < 35 × 1,5, < 15 × 2; menor de 5 años × 1,5.
- **Frío de la noche** (solo en la estación, P378): ≥ 4 grados × 1,5, ≥ 8 × 2. Moderado a propósito: que el frío cause el catarro está **[DEBATIDO]** (Iria, `trabajo-tiempos-y-rendimientos.md` §10.5); que el riesgo suba con el invierno, el hambre y el agotamiento es la condición de Iria y es lo que más pesa.
- **La causa se guarda** (estación, mojada o contagio, la mayor de las tres) para contarla en el texto (S10).

### 27.3 Contagio (P400)

- **Sí, dentro de la casa** (donde se duerme). Es [CONSENSO] que los catarros se contagian (Iria, §10.5), y el director pide realismo.
- **No entre casas** en esta etapa: simplificación que el códice dice (Iria). El contagio entre casas, las epidemias y la costumbre de sacar al enfermo al camino (Estrabón III 3, 7) van con la salud completa.
- **Medido:** el 28 % de los catarros llegan por contagio. Un catarro de vez en cuando pasa por media casa, pero no por todo el castro.

## 28. El mal de pecho (pulmonía) y cuidar (P401–P403)

### 28.1 Cuándo llega

- Solo como **complicación de un catarro con calentura**, al empezar la calentura: `p_complicacion` (**0,015**) × edad (menos de 1 año × 5; de 1 a 4 × 1,5; de 50 a 64 × 1,8; 65 o más × 2,5, P411) × hambre (≥ 21 × 2, ≥ 42 × 3) × agotada × 1,5 × (frío ≥ 4 o mojada más de 3 h durante la calentura) × 1,5 × **sin nadie que cuide** × 1,5 (§28.3).
- **Dura** 14–21 días en cama (en casa, sin trabajar, y alguien de la casa la cuida) y deja **14 días de convalecencia** (rendimiento × 0,75).

### 28.2 Puede matar

- **Letalidad total del mal de pecho:** menos de 5 años 0,3; de 5 a 49, 0,15; de 50 a 64, 0,3; 65 o más, **0,35** (P411; antes 0,45). Base: neumonía sin antibióticos, [RECONSTRUCCIÓN] por analogía ([SIN VERIFICAR]: no tengo cifras de antes de los antibióticos leídas; → Iria). Equilibrio. **Iria (16-12):** sigue [SIN VERIFICAR]; las fuentes con cifras por edad (Heffron 1939, *Pneumonia*; la tabla de mortalidad histórica sin antibiótico por edades de la IDSA de 2008) no se abren desde la nube (`tareas-pc.md` §4.13). Que la letalidad tenga forma de U, más alta en los muy pequeños y en los viejos, es [CONSENSO] de la medicina actual; las cifras son del estudio.
- **Se reparte por días** (riesgo diario `h = 1 − (1 − L)^(1/D)`), así que lo que pasa cada día pesa: × 1,3 el día que nadie cuida, × 1,3 la noche con frío ≥ 4 o mojada, × (1 − 0,05 × nivel de `curar` de quien cuida / 10) (Iria: 5 % al máximo, `salud-medicina-y-curacion.md`).
- **Muerte:** `DemographySystem::kill(world, id, death_cause::kRespiratory)`, causa nueva (4) al final de `death_cause`.
- **Sale de la mortalidad de fondo, no se suma (P403; corregido tras Iria):** en un castro con salud, la mortalidad de fondo de cada tramo de edad, **primer año incluido**, se multiplica por (1 − `parte_respiratoria` del tramo), igual a lo que el mal de pecho da en ese tramo en condiciones normales:

| Tramo (`mortalidad_…` de `demografia.json`) | Mortalidad de fondo | Mal de pecho, medido | `parte_respiratoria` |
|---|---|---|---|
| Primer año (0,30) | 0,30 | 0,016 al año | **0,05** |
| 1–4 años | 0,06 | 0,005 | **0,08** |
| 5–49 años | 0,018 | 0,002 | **0,11** |
| 50–64 años | 0,05 | 0,010–0,012 | **0,21** |
| 65 años o más | 0,135 | 0,032 (estimado) | **0,24** |

  - Así la mortalidad de cada tramo, y en especial la infantil de 0,30, queda **igual que sin salud en condiciones normales** (S8 por tramos), y **el reparto depende de lo que haga el jugador**: abrigo, comida, descanso y cuidados.
  - **Cómo se midió 65 o más:** la fundación no tiene viejos (salen familias con cabezas de menos de 40), así que se aplica a cada catarro de un adulto de 16–49 lo que le pasaría a alguien de 65 o más con la misma exposición, el mismo hambre y el mismo frío (calentura × 1,3, complicación × 4, letalidad 0,45). Es una **cota alta**: los viejos salen menos al raso que los adultos. 50–64: 25 % medido con pocos casos (36 personas-año) y 21 % con el mismo método; se toma 0,21. Antía lo confirma con S8 en partidas de 30 años o con un castro de partida con viejos (`setup_castro` con la comida, la agenda y las necesidades encendidas).
  - Iria: que una cuarta parte de las muertes de los viejos sea respiratoria es [RECONSTRUCCIÓN] por analogía preindustrial (→ Iria 3).

### 28.3 Cuidar (P402)

- **Quién:** si alguien de la casa tiene calentura o mal de pecho, la agenda pone a una persona de la casa en `cuidar` en casa una franja del día como mínimo (prioridad: quien ya cuida a los niños; la madre, la pareja o la hija mayor). Con mal de pecho, las dos franjas de trabajo.
- **Qué da:** «cuidado» ese día = alguien de su casa en `cuidar` en casa en alguna franja. Sin cuidado, el mal de pecho llega más (× 1,5) y mata más (× 1,3 ese día). «Agua, comida, abrigo y compañía pesan más que cualquier remedio» (Iria, `salud-medicina-y-curacion.md`, [RECONSTRUCCIÓN]).
- **Coste:** esa franja de la casa no va a la obra ni al campo. Es el dilema de cuidar.
- **Quien cura** (habilidad `curar`, P140): solo el 5 % de §28.2 en esta etapa. Los remedios llegan con la salud completa.

## 29. El clima en el ánimo: el gancho (P404)

- **Un valor por persona y día**, `weather_mood`, entero de −10 a +5, que guarda `NeedsSystem` (estado de ayer). **Nadie lo usa todavía** salvo las palabras; el sistema de emociones lo leerá como una entrada más (`personas.md` §4).

| Causa | Valor | Palabra (cuando es la más fuerte) |
|---|---|---|
| Racha de lluvia: por cada día por encima de 3 | −1 (hasta −4) | «harta de lluvia» (racha ≥ 6) |
| Mojada hoy, sin pasar el aguante | −1 | «mojada» |
| Mojada más de 3 h | −3 | «empapada y de mal humor» |
| Noche fría (≥ 4) / mucho frío (≥ 8) | −1 / −2 | (la de §8) |
| Helada al amanecer | −1 | — |
| Calor, trabajando al raso por la tarde | −1 | «agotada del calor» |
| Primer día sin lluvia tras una racha de 5 o más | +3 | «contenta: por fin sale el sol» |
| Día seco y templado de primavera o verano, sin trabajo duro | +1 | — |
| Con calentura / mal de pecho | −2 / −4 | (las de §30) |

- **Medido:** media −0,2; unos **8 días de «harta de lluvia»** y **7 de «por fin sol»** por persona y año. Es un gancho que se nota sin pesar.
- **Equilibrio** todo; la base de que la lluvia y la luz cambian el ánimo es de sentido común, no de fuente.

## 30. Lo que lee el jugador (P405)

| Estado | Palabras (en masculino: mojado, empapado…) |
|---|---|
| **Mojarse** | seca · mojada · **empapada desde hace N horas** (desde el aguante; las horas, **solo en la interfaz y en el parte**, nunca en boca de un personaje: la gente dice «lleva toda la mañana calada») · se acostó mojada |
| **Catarro** | tose · **con calentura: hoy no sale** · ya se le pasa |
| **Mal de pecho** | **mal de pecho: grave** · empeora · mejora · convaleciente |
| **Clima** | la línea del tiempo de la franja: «Llueve fuerte», «orballo», «helada al amanecer», «aprieta el calor» |
| **Ánimo** | la palabra de §29, solo si es la más fuerte del día |

- **Con su causa siempre** (S10): «Boutius tose desde que se empapó con el ganado», «Comea ha cogido el catarro de su hijo», «Con el invierno, Anderca ha cogido un catarro» (Iria: no «con el frío», porque que el frío lo cause está [DEBATIDO] y la causa interna es la estación).
- **En el organizador:** `gente` añade solo lo notable (con calentura, mal de pecho, empapada más de 3 h); el parte da una línea por enfermo nuevo, otra por mal de pecho y una muerte con respeto («Murió Clutamus, el pequeño de Boutius, del mal de pecho. Tenía dos años.»). Una casa con dos enfermos o más, en una línea.
- **Vista de pruebas** (`--pruebas`): horas mojada, exceso, probabilidad de cada causa y factores.
- **Códice**, entrada «Mojarse y enfermar»: el catarro no lo causa el frío por sí solo ([DEBATIDO]); en el juego mojarse sube el riesgo como resumen de enfriarse; el contagio es real, pero aquí solo dentro de la casa; sin antibióticos, la pulmonía mataba sobre todo a niños pequeños y viejos ([RECONSTRUCCIÓN]); las cifras son del estudio.
- **Frases** de muestra: las revisa Iria con la guía de habla.

## 31. La persona que llevas (parte B; P406)

- **En la vista de la franja** (§13), línea nueva del tiempo y del estado: «Llueve fuerte. Estás empapada desde hace 4 horas: si sigues así, puedes caer enferma.» Es la voz de la interfaz; las horas nunca salen en boca de un personaje (§30).
- **Secarse:** si va mojada, la agenda la manda a secarse antes de la franja (§25.2), como a cualquiera, salvo que diga `aguantar`. Si está en una tarea que «sigue» (el ganado, la siega), `secarse` la deja a medias: cuenta como **franja desatendida** (P389).
- **Orden 604 Mojado** (al final de `order_kind`): p0 franja, p1 0 = secarse primero, 1 = aguantar. La reclama `NeedsSystem`.
- **Enferma:** «Tienes calentura: deberías quedarte en casa.» Puede salir igual (aviso): ese día rinde la mitad, la calentura dura un día más y la complicación × 1,5.
- **Pedir que la cuiden:** `hablar <persona> cuidame` → orden 603, tema **5** («cuídame»). Dice que sí con la regla de «pedir ayuda» (P388); si acepta, se queda en `cuidar` en casa la franja siguiente.
- **Cuidar a otro:** `hacer cuidar en casa` con un enfermo en casa cuenta como cuidado (§28.3).
- **Si muere** de mal de pecho, como cualquier muerte de la persona llevada: una línea y vuelta al organizador.
- **V11** (§32): guion `empapada.txt`: pastorear con temporal sin secarse ni relevo da exceso de más de 3 h, su riesgo sale en `--pruebas` y `secarse` lo deja a 0.

## 32. Métricas (`galsim_needs_criteria`, bloque S)

**Medido fuera del núcleo** con un programa de prueba sobre la fundación real de `claude/necesidades` (agenda, comida, construcción y necesidades de Antía), con el modelo de §23–§29 en coma flotante: 100 semillas × 3 años, regla de lluvia de la agenda simulada (aplazado = pasa a casa; relevo siempre posible). La fundación no tiene viejos (las cabezas que salen son menores de 40): lo de 65 años o más es una **estimación** con la exposición de los adultos (§28.2).

| N.º | Qué | Objetivo | Medido |
|---|---|---|---|
| **S1** | Catarros por persona y año | Adultos 1–2,5; menores de 12, 1–3 | 1,79 y 1,65 |
| **S2** | Estacionales | ≥ 55 % de octubre a marzo | 61 % (marzo 14 %: el primer mes en abrigo) |
| **S3** | Días perdidos por adulto y año | Calentura + mal de pecho, 1–4; días de tos (× 0,9) ≤ 15 | 1,94 + 0,21; 10,5 |
| **S4** | Causas | Mojada 15–40 %; contagio 15–40 % | 27 % y 28 % (estación, 45 %) |
| **S5** | **Querer secarse sirve** | Con la regla de la agenda, episodios de más de 3 h −50 % o más y catarros −30 % o más | 13,9 frente a 48,4 (−71 %); 1,74 frente a 3,35 (−48 %) |
| **S6** | **Abrigada y comida enferma claramente menos** | Todos en cabaña frente a todos en abrigo con hambre (≥ 21 días): catarros ≤ ½ y muertes ≤ ⅓ | 1,65 frente a 5,34 (31 %); 9,2 frente a 80,8 por 100 partidas-año (11 %). Solo abrigo, sin hambre: 4,33 y 29,3 |
| **S7** | **Hecho demográfico, no masacre** | Muertes por mal de pecho en condiciones normales: 5–15 por 100 partidas-año en la fundación; por tramo, ≤ 30 % de su mortalidad de fondo | 9,1; primer año 5 %, 1–4 8 %, 5–49 11 %, 50–64 21–25 %, 65 o más 24 % (estimado, cota alta) |
| **S8** | La demografía no cambia sin querer, **por tramos** | Con P403, H1.4 pasa y, en condiciones normales, la mortalidad de **cada tramo** (primer año, 1–4, 5–49, 50–64, 65 o más) queda a ±5 % (relativo) de sin salud; también la infantil, **igual con y sin salud** (la de sin salud ya es 0,320, no 0,30: el criterio es la diferencia, no la cifra de `demografia.json`). Con viejos: partidas de 30 años o un castro de partida con viejos | Sin medir en el núcleo (Antía); por construcción, las partes de P403 son lo medido |
| **S9** | Sin masacres | 100 partidas × 20 años: ningún castro con más de 3 muertes en un año por esta vía en más del 1 % de las partidas | Sin medir |
| **S10** | Se entiende la causa | Todo catarro y todo mal de pecho sale en el parte con su causa | — |
| **S11** | Quién se moja | Episodios > 3 h: 5–20 por persona y año, ≥ 50 % del ganado y la siega | 13,9; 63 % |
| **S12** | La lluvia en la obra | Minutos de obra perdidos 10–25 %; K1–K11 vueltos a medir | 19 %; K sin medir |
| **S13** | Ánimo | «Harta de lluvia» 3–20 días por persona y año | 7,7 |
| **S14** | Determinismo, guardar → cargar → seguir idéntico, robustez; coste | Siempre; mojarse + salud ≤ 60 ns por persona-día (necesidades en total ≤ 150) | — |

## 33. Provisionales de detalle (P393–P407)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P393 | Etapa A2a: tiempo del día, mojarse, catarro y mal de pecho con contagio en la casa, cuidar, efectos del clima y gancho de ánimo; el resto de dolencias, remedios, epidemias y leña, después | Todo con la salud completa | Demo v0 |
| P394 | Tiempo del día: cadena de lluvia por mes (139,5 días al año de Santiago, reparto [RECONSTRUCCIÓN]), persistencia 0,65, intensidad (orballo, lluvia, temporal) y lluvia por tramos; helada y calor por mes; modificadores del año; flujo propio, derivado y sin guardar; no cambia cosechas | Un solo «llueve o no» por día | Todo lo demás |
| P395 | Mojarse: empapada a los 150/60/20 min (orballo, lluvia, temporal; doble en el bosque); el abrigo gotea solo con temporal; secarse en 60 (hogar), 90 (abrigo) o 240 min (al aire); la noche mojada suma 4 °C de frío | Mojarse al instante | Quién se moja |
| P396 | Aguante de 180 min (director); el exceso del día, hasta 6 h, sube el riesgo | — | Riesgo |
| P397 | Agenda con lluvia: a cubierto / aplaza / vuelve / sigue (§25.1); secarse primero; relevo del pastor | Nadie cambia de tarea | Querer secarse (S5) |
| P398 | Factor de clima al raso (orballo 0,95, lluvia 0,85, temporal 0,7, helada 0,9, calor 0,9 y dureza × 1,25); 19 % de obra perdida, K por volver a medir | Sin efecto en el rendimiento | Obra y siega |
| P399 | Catarro: base por mes (0,0035 / 0,0015 / 0,0007), 0,03 por hora de exceso × estación, vulnerabilidad (hambre, cansancio, menores de 5) y frío moderado; 5–9 días, calentura en el 35 % (en casa), tos × 0,9, 30 días sin recaer | Sin catarro por estación (solo mojarse) | S1–S4 |
| P400 | Contagio solo dentro de la casa (0,03 por día y enfermo, × 1,5 apretados); entre casas, con la salud completa | Sin contagio (Iria lo aceptaba como simplificación); también entre casas | S4 |
| P401 | Mal de pecho como complicación de la calentura (0,015 × edad × hambre × agotamiento × frío o mojada × sin cuidado); 14–21 días; letalidad 0,3 / 0,15 / 0,3 / 0,45 por edad, repartida por días | Sin muertes en la v0 | Muertes |
| P402 | Cuidar: la agenda deja a alguien de la casa en `cuidar`; sin cuidado, × 1,5 y × 1,3; `curar`, −5 % al máximo | Sin efecto del cuidado | Dilema de cuidar |
| P403 | Las muertes por mal de pecho salen de la mortalidad de fondo por tramos, primer año incluido (0,05 · 0,08 · 0,11 · 0,21 · 0,24) | Sumarlas | Demografía (S7, S8) |
| P404 | Gancho de ánimo por clima, −10 a +5 por persona y día (tabla de §29), guardado y sin efecto aún | Esperar a las emociones | Palabras |
| P405 | Palabras con causa (§30); en el organizador y el parte, solo lo notable; entrada del códice | Cifras | Texto |
| P406 | Persona llevada: orden 604 (secarse o aguantar), tema 5 «cuídame» de 603, salir con calentura con aviso y coste | Sin órdenes nuevas | Parte B |
| P407 | Criterios S1–S14 (§32) | — | Pruebas |

### 33.1 Ajustes tras implementar A2a (P411–P414; ADR 0049 de Antía)

- **P411 · Menos mal de pecho en los mayores, no más resta.** En el núcleo, el mal de pecho daba el 29 % de las muertes de 50–64 y el 51 % de las de 65 o más (S7 pide ≤ 30 %), y con salud su mortalidad subía un 13 % y un 22 %. Se mantienen las partes de P403 (0,21 y 0,24, «una cuarta parte» de Iria) y se baja el modelo: complicación × 1,8 en 50–64 (antes × 2,5) y × 2,5 en 65 o más (antes × 4); letalidad en 65 o más 0,35 (antes 0,45). Cuenta hecha a mano: debería dejar 50–64 en torno al 21 % y 65 o más en torno al 25 %; **sin medir en el núcleo**, y el tramo de 65 o más solo tiene 220 años-persona, así que es ruidoso (Antía lo vuelve a medir, mejor con un castro con viejos). Subir las partes a 0,33 y 0,6 se descarta: lo segundo diría que más de la mitad de los viejos mueren de pulmonía, contra la base de Iria. **→ Iria:** revisar la letalidad de 0,35 en 65 o más.
- **P412 · Construir «vuelve» con orballo y con lluvia; solo se aplaza con temporal.** Con «aplaza», K4a subía al 23,3 % (antes 18,0 %). Se sigue perdiendo obra por la lluvia (secarse y volver), pero menos. Antía vuelve a medir K4a y el 19 % de §26.
- **P413 · Interpretaciones de ADR 0049, confirmadas:** con orballo, lo que se aplaza con lluvia sigue; el relevo del pastoreo, solo dentro de la casa hasta que exista la vecera; la racha de lluvia empieza de cero el 1 de octubre (simplificación del año agrícola; quita algún «harta de lluvia» en octubre); S13 cuenta los días con racha de 6 o más; la muerte por mal de pecho se anota a la mañana siguiente.
- **P414 · «Sin nadie que cuide» = ese día no hubo quien cuidara de verdad.** Vale «nadie capaz en la casa» para quien no llevas, porque la agenda siempre pone a alguien en `cuidar` si puede. Pero si quien tenía que cuidar es la persona llevada y se va a otra cosa, **ese día cuenta como sin cuidado** (y como franja desatendida, P389): el dilema de cuidar tiene que existir también para el jugador.

### 33.2 Ajustes tras medir con viejos (P415–P419; ADR 0049 «Tras P411–P414» y 0050)

Medido por Antía con 40 castros con viejos (65 o más: 3 113 años-persona). S7 cumple (6, 13, 16, 22 y 20 % por tramos).

- **P415 · Las partes de P403 pasan a ser lo medido:** 0,06 (primer año), 0,13 (1–4), 0,16 (5–49), 0,22 (50–64) y 0,20 (65 o más). Es el principio de P403: se resta lo que el mal de pecho mata en condiciones normales, así que S8 queda en torno a 0 en cada tramo sin tocar el modelo. La forma de U (más en los pequeños y en los viejos) no cambia, como pide Iria. 0,20 en 65 o más queda por debajo de la «cuarta parte» de Iria. Si S8 vuelve a salirse, lo siguiente es la complicación del tramo, no la letalidad. → Iria: revisar 0,16 en 5–49 (adultos jóvenes: quizá alto).
- **P1665 (26-12) · El tramo 50–64 se recalibra con el mismo método:** con los datos de P1632–P1638, S8 daba −6,3 % en 50–64; S7 mide un 18 % de mal de pecho en ese tramo, así que `parte_respiratoria_50` pasa de 0,22 a 0,18 y S8 queda en −3,2 % (los demás tramos sin tocar: −0,4, −1,8, −3,2 y +0,7 %). Las huellas de oro no cambian.
- **P416 · K4a (siembra perdida con «techo primero») vuelve a su criterio bajando `siembra_coste_norma` de 0,45 a 0,40.** La lluvia alarga la obra y la norma 100 quita más campo; el criterio −5 a −20 % se mantiene. Si con 0,40 sigue por encima del 20 %, el criterio se abre a −25 % y se anota como efecto del clima.
- **P417 · N8 acepta la obra más larga por la lluvia.** Las horas por cabaña suben un 13 % porque volver a secarse y el rendimiento con lluvia alargan las obras: es el efecto que pide 0048. N8 pasa a medirse contra la construcción **con el tiempo del día**: ±5 % sin cambios de necesidades, y la subida por el clima, ≤ 15 % y anotada. K1–K11 tienen que seguir pasando.
- **P418 · Velar cuesta:** una noche en vela no solo no recupera, también resta `coste_velar` **12** puntos (estar despierta junto al fuego). Con lo medido (69,7 · 45,4 · 41,0), deja unos 58 y 21 tras la 1.ª y la 2.ª noche, y el 4.º día por debajo de 15, como pide V7. V7 no cambia; dos noches buenas la siguen devolviendo por encima de 50. Sin medir en el núcleo.
- **P419 · La complicación se sortea cada día de calentura, al final del día:** la probabilidad total de §28.1 se reparte entre los días de calentura (como la letalidad de §28.2) y cada día lleva sus factores (frío o mojada esa noche, sin cuidado ese día y, para la persona llevada, × 1,5 si salió con calentura). En media da lo mismo que sortearla al empezar, pero así lo que se hace cada día cuenta.


## 34. Lista → Iria y → Antía

**→ Iria:**
1. **Días de lluvia, helada y calor por mes** en Cuntis (§23.3); y si hay base para la persistencia (0,65).
2. **El sayo y la lluvia:** ¿abrigaba de la lluvia la lana sin desengrasar? ¿Hay capucha (*cucullus*) o capa de juncos o paja (como la *coroza* gallega) para el Hierro, o sería anacronismo?
3. **Catarro y pulmonía:** nombres que diría la gente (¿«catarro», «calentura», «mal de pecho»?), letalidad de la neumonía sin antibióticos por edades y qué parte de las muertes preindustriales era respiratoria (P403).
4. **Contagio solo en la casa** y lo que dice el códice; cuidados documentados o por analogía (abrigo, caldo, plantas de la etnobotánica gallega, `salud-medicina-y-curacion.md` §3.2).
5. **Columela** como base de «aplazar con lluvia» y el abrigo que gotea solo con temporal.
6. **Frases** de §30 y §31 con la guía de habla.

**→ Antía:**
- Sitio en `PersonNeeds` (§24.4, §27–§29): episodio y exceso mojada, días seguidos, enfermedad (ninguna, catarro, mal de pecho), días que quedan, de calentura, contagiosos, de inmunidad y de convalecencia, causa, cuidado de ayer y `weather_mood`. Mi recomendación: **dentro de `NeedsSystem`** (lee los mismos contadores, corre al final del día y ya tiene la noche); un `HealthSystem` aparte cuando llegue la salud completa. La forma es tuya.
- El tiempo del día antes de la agenda (§23.2) y sin guardar; `death_cause::kRespiratory` (4); la reducción de P403 en `DemographySystem` solo para castros con salud.
- La agenda: campo `lluvia` por actividad, secarse primero, relevo, cuidar y enfermos en casa; `rain_moved` y `dried_min`.
- `work_factor` con el clima (§26) y las órdenes 604 y 603 tema 5.
- S1–S14 en `galsim_needs_criteria`, con contrafactuales (todos en cabaña, todos en abrigo, hambre forzada, sin regla de lluvia) como los del programa de prueba; K1–K11 vueltos a medir; huella de oro de la fundación a propósito.

## 35. Riesgos de la parte C

- **Castigo arbitrario:** si el jugador no ve por qué enferma, frustra. Por eso la causa va siempre en el parte (S10) y el riesgo depende de cosas que puede cambiar: techo antes del invierno, comida, descanso, cuidar y relevos.
- **Ruido:** 14 episodios de más de 3 h por persona y año, si se cuentan todos, llenan el parte. Solo se cuentan los que acaban en catarro y los de la persona llevada.
- **Obra más lenta:** un 19 % menos de minutos de obra con lluvia puede dejar cabañas sin acabar antes del invierno (K). Es un efecto buscado, pero se mide antes de integrarlo.
- **Doble castigo del hambre:** el hambre ya mata (P106) y aquí multiplica. El contrafactual extremo (todos en abrigo con hambre tres años) da 81 muertes por 100 partidas-año, unas 0,8 al año en un castro de unas 28 personas; es una catástrofe creíble, pero hay que mirarla con S9.
- **Viejos estimados, no medidos:** la fundación no tiene; la cifra de 65 o más es una cota alta con la exposición de los adultos. S7, S8 y S9 se miden en partidas de 30 años o en un castro con viejos.
- **Cifras inventadas:** casi todo es equilibrio, marcado así en `data/`. Lo único que no es equilibrio es el aguante de 3 horas, dato del director.
