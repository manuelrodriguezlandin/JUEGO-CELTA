# Necesidades por persona y llevar a una persona en texto · Contrato técnico (para Antía)

_Roi (jugabilidad), 16-12-2026. Encargo de Breogán tras [0046](../decisiones/0046-primera-persona-en-texto-y-necesidades-del-jugador.md): la persona que llevas come, duerme, se cansa y pasa frío con las mismas reglas que cualquiera, y la primera persona se adelanta en texto. Dos partes: **A**, las necesidades de la etapa 1 por persona (`personas.md` §3, 0009 §1); **B**, la demo v0 de la primera persona en `galsim_texto` (`primera-persona.md` §12, P56)._

**Cómo leerlo.**
- **Decidido:** 0009 §1 (necesidades ampliables, definidas en `data/`), 0025 (primera persona), 0046 (necesidades de la persona llevada, condición de la demo v0) y las provisionales ya aplicadas: P47–P56 (`primera-persona.md`), P64 y P314 (dónde se duerme), P106 y P112 (hambre y reparto), P330–P344 (objetos).
- **Provisional:** lo nuevo de este documento, **P370–P392** (tabla en §18 y en `decisiones/provisionales.md`).
- **Rumbo:** una pregunta para el director, la **16** (enfermar en la demo v0), en §19 y en `pendientes.md`. No se aplica nada de ella.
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
| **A2 · El cuerpo, completo** | Lo que diga la pregunta 16 (enfermar); lluvia del día cuando el tiempo la tenga; carga por peso (O4, P338); fuego que gasta leña (O3); ánimo | Salud, O3, O4 | Su contrato |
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

## 19. Pregunta para el director (rumbo)

**16. ¿Enferma ya la persona que llevas en la demo v0?** Va también en `pendientes.md`.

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
