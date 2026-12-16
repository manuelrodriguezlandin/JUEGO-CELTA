# Campañas · Contrato técnico del sistema (para Antía)

_Roi (jugabilidad), 16-12-2026. Encargo de Breogán para el hito «1 bis» de `ESTADO.md`. Es la parte de [`campanas.md`](campanas.md) que **no depende del boceto** que aún tiene que opinar el director: capítulos que se cierran por objetivos, objetivos obligatorios y de influencia, sucesos y finales ([0038](../decisiones/0038-campanas-alcance-derrota-e-historia.md), [0039](../decisiones/0039-campana-tutorial-dinastia-y-diplomacia.md)). Si el director cambia capítulos, plazos o textos del boceto, cambia el JSON, no este contrato._

**Cómo leerlo.**
- **Decidido:** lo que lleva su decisión (0022, 0027, 0033, 0038, 0039 y las provisionales de `campanas.md`, P200–P218, P240–P243).
- **Provisional:** el detalle nuevo de este documento, P260–P274 (tabla en §9 y en `decisiones/provisionales.md`).
- **La forma es de Antía:** nombres de clases, estructuras y cómo se guarda. Este documento dice **qué** tiene que hacer el sistema y **qué lee** del mundo, no cómo se programa. Donde propongo un nombre en inglés es solo para entendernos.
- **Revisado contra el código** de `sim/include/galsim/` del 16-12 (rama principal). Lo que pone «no existe» no existe hoy.

---

## 0. En una frase

Una campaña es **un archivo de datos** (`data/campanas/<id>.json`) que un **sistema más del mundo** (`CampaignSystem`) lee y evalúa cada día, **al final del día y sin tocar a nadie salvo con las opciones que elige el jugador**, que le llegan como **órdenes** (0022). Todo lo que la campaña puede preguntar al mundo es una lista cerrada de **medidores** programados en C++; el JSON solo los combina. No hay lenguaje de guiones.

**Por qué una lista cerrada y no guiones** (P260): cada medidor se prueba una vez y sirve a todas las campañas; Iria y yo podemos escribir y cambiar capítulos sin tocar código; y el validador sabe de antemano si un objetivo mide algo que existe. El precio es que un objetivo nuevo raro pide un medidor nuevo en C++, que es lo correcto: si el jugador lo va a ver como objetivo, tiene que medirlo la simulación (P207).

## 1. Piezas

| Pieza | Qué es | Ejemplo (capítulo 1) |
|---|---|---|
| **Campaña** | Situación de partida, marcas, capítulos y finales | Castrolandín |
| **Marca** | Un dato que la campaña apunta una vez y usa después (personas, cifras) | Quienes encabezan las casas que suben; la gente al fundar |
| **Capítulo** | Estampa, objetivos y sucesos; se abre y se cierra por condiciones | El cerro nuevo |
| **Objetivo** | `obligatorio` (cierra el capítulo y elige rama) o `influencia` (cambia lo que viene) | «Que el cerro sea casa» · «Que te escuchen» |
| **Condición** | Un medidor, una comparación y cuándo se mira | «Superficie de invierno ≥ la de llegada, al acabar la siembra de invierno» |
| **Suceso** | `hito` (se cuenta) o `decision` (pide respuesta); con disparador, protagonista, textos y opciones | S1.1 El primer fuego · S1.2 Lo que pide |
| **Opción** | Lo que dice la gente, lo que pasa (efectos) y si es la que se aplica sin respuesta | «Llevarlo a la asamblea de verano» |
| **Efecto** | Lo que la campaña cambia: en sí misma (banderas, objetivos) o en el mundo con la API de otro sistema | Abrir el objetivo «que salga una norma de ración» |
| **Bandera** | Un sí/no o un número de la campaña que leen capítulos y sucesos posteriores | `rama_una_casa_menos` |
| **Final** | Victoria, final a medias o castro perdido (P218), con su texto y el epílogo del códice | «El castro está hecho» |

## 2. Datos: `data/campanas/<id>.json`

### 2.1 Forma general

Sigue la convención de `data/README.md`: `esquema`, `version` y una lista de `registros`, cada uno con `id`, `tipo`, `certeza` y `fuentes` (las fuentes, ids de `data/fuentes.json`; no hacen falta con `certeza: "equilibrio"`). Los textos van en el mismo archivo (P261): mientras el juego solo esté en castellano (0004 §4), separarlos solo dificulta la revisión de Iria; cuando llegue la localización, se sacan a tablas de cadenas sin cambiar los ids.

| `tipo` | Campos propios |
|---|---|
| `campana` | `titulo`, `subtitulo`, `situacion` (§2.2), `capitulos` (ids en orden), `finales` (ids), `codice` (tema del epílogo) |
| `marca` | `medidor` (§3) y `cuando` (`inicio_campana`, `inicio_capitulo:<id>` o un `suceso:<id>`) |
| `capitulo` | `titulo`, `anios` (texto), `estampa` (§2.4), `objetivos`, `sucesos`, `guia` (`completa`, `poca`, `ninguna`, P213), `siguiente` (por rama, §2.3) |
| `objetivo` | `clase` (`obligatorio`/`influencia`), `titulo`, `condiciones` (todas deben cumplirse), `cierre` (`al_cumplirse`, `al_cerrar_capitulo`, un punto del calendario), `sigue` (pasa al siguiente capítulo si sigue abierto, P211), `al_cumplir`/`al_fallar` (efectos), `oculto_hasta` (lo abre un efecto) |
| `suceso` | `clase` (`hito`/`decision`), `titulo`, `disparador` (condiciones), `una_vez` (sí por defecto), `protagonista` (§3.3), `texto`, `opciones`, `plazo_dias`, `codice`, `llevar` (a quién ofrece bajar) |
| `final` | `clase` (`victoria`, `a_medias`, `perdido`), `condiciones`, `texto`, `partida_libre` (sí/no) |

**Condición** (dentro de objetivos, sucesos, finales y marcas):
```json
{"medidor": "superficie_invierno", "comparar": ">=", "con": {"marca": "superficie_llegada"},
 "cuando": {"tarea": "siembra_invierno", "momento": "fin"}, "falla_si_no": true}
```
- `medidor`: uno de la tabla de §3 (con sus parámetros: `castro`, `causa`, `tipo`, `habilidad`…).
- `comparar` y `con`: un número, una marca o una bandera. Sin comparación, el medidor es un suceso del registro y la condición se cumple el día en que aparece.
- `cuando`: `diario` (por defecto), `al_cerrar_capitulo`, un punto del calendario de la gente (`{"tarea": <id de calendario.json>, "momento": "inicio"|"fin"}`, `{"astro": "solsticio_invierno"}`) o `{"anio_de_campana": N}` combinado con los anteriores. **Nunca una fecha del calendario del jugador** (P211).
- `falla_si_no`: si al llegar el `cuando` no se cumple, la condición queda **fallada** (si no, sigue abierta).
- `negar`: para las condiciones «que no pase» («ninguna casa se ha vuelto»): fallan el día en que el medidor aparece y se cumplen al llegar el `cuando`.

**Efecto** (en `al_cumplir`, `al_fallar` y en cada opción): `{"efecto": <tipo>, …}` con los tipos de §4.

**Texto:** cadenas con huecos entre llaves que rellena el texto o Unreal, nunca el núcleo (P262): `{protagonista}`, `{casa}` (el nombre de quien la encabeza), `{otra_casa}`, `{casas_n}` (en palabras, P215), `{criatura}`, `{estacion}`, `{anio}`, `{proxima_asamblea}` (su estación), `{semanas}` (en horquilla). Las variantes por sexo van como objeto `{"f": "…", "m": "…"}` según el de la persona protagonista (P242). Cada texto con contenido histórico lleva `revisado_iria` (fecha o `false`); el validador avisa de los que no lo tienen y `--comprobar` falla si alguno llega a una versión de demo sin revisar (P263).

### 2.2 Situación de partida

```json
"situacion": {"escenario": "fundacion", "anio_aec": 300, "alto": 70, "grupo": 28,
              "sistemas": ["agenda", "asamblea", "comida", "habilidades"]}
```
La campaña no monta sistemas: llama a `create_founding` con estas opciones y le añade `CampaignSystem` (regla de `tecnico.md`: un front-end nuevo no monta sistemas a mano). La semilla la pone el jugador.

### 2.3 Ramas

Cada capítulo dice a qué capítulo se pasa y con qué banderas, según cómo acabe su obligatorio:
```json
"siguiente": {"cumplido": {"capitulo": "c2"},
              "fallado":  {"capitulo": "c2", "efectos": [{"efecto": "bandera", "id": "una_casa_menos", "valor": 1}]}}
```
La rama no es un capítulo distinto: es el mismo con banderas, y sus sucesos y textos las leen (`{"medidor": "bandera", "id": "una_casa_menos"}`). Así una rama no duplica capítulos (P264).

### 2.4 Estampa

`{"texto": "…", "lamina": "<id de imagen>", "certeza": "reconstruccion", "fuentes": […], "codice": "<tema>"}`. Textos con variantes por bandera: `{"si": "una_casa_menos", "texto": "…"}`.

### 2.5 Ejemplo: el capítulo 1 de Castrolandín

Recortado (sin S1.4 ni S1.7, que son hitos como S1.3). Textos tal como están en `campanas.md` §4.1, ya revisados por Iria. Ids de fuentes comprobados contra `data/fuentes.json` (Iria, 16-12): `ficha_castrolandin` y `residencia_y_herencia` no existían; cambiados por `ayan_coord_2002`, `cobas_parcero_2006` y `decision_residencia`. La fecha del 300 a. C. es licencia de la ronda 4: falta una entrada `decision_ronda_4_fundacion` (0009, la pregunta de la fecha), porque `decision_ronda_4` solo cubre las especies.

```json
{
  "esquema": "campana",
  "version": 1,
  "registros": [
    {"id": "castrolandin", "tipo": "campana", "titulo": "Castrolandín", "subtitulo": "Los del cerro nuevo",
     "situacion": {"escenario": "fundacion", "anio_aec": 300, "alto": 70, "grupo": 28,
                   "sistemas": ["agenda", "asamblea", "comida", "habilidades"]},
     "capitulos": ["c1", "c2", "c3", "c4"], "finales": ["victoria", "a_medias", "perdido"],
     "codice": "castrolandin", "certeza": "reconstruccion", "fuentes": ["ayan_coord_2002", "cobas_parcero_2006"],
     "nota": "Fundación hacia el 300 a. C.: reconstrucción (ronda 4, b). Lo más antiguo publicado, probablemente s. II a. C."},

    {"id": "fundadores", "tipo": "marca", "medidor": "cabezas_de_casa", "cuando": "inicio_campana", "certeza": "equilibrio"},
    {"id": "gente_al_fundar", "tipo": "marca", "medidor": "poblacion", "cuando": "inicio_campana", "certeza": "equilibrio"},
    {"id": "superficie_llegada", "tipo": "marca", "medidor": "superficie_invierno", "cuando": "inicio_campana", "certeza": "equilibrio",
     "nota": "Los 5,1 ha de un-ano-en-castrolandin.md §3.8 con la semilla 42 (Antía: confirmar que es esto)."},

    {"id": "c1", "tipo": "capitulo", "titulo": "El cerro nuevo", "anios": "el primer año", "guia": "completa",
     "estampa": {"texto": "Primavera del 300 a. C., valle del Umia. En el castro que hoy llamamos Alto do Castro no caben todos. {casas_n} casas se van al cerro de enfrente, a menos de un kilómetro, con su ganado, la simiente y el grano que les queda del invierno. No sabemos cuándo se fundó de verdad Castrolandín; aquí lo fundan ellas.",
                 "lamina": "estampa_c1", "codice": "castrolandin", "certeza": "reconstruccion",
                 "fuentes": ["ayan_coord_2002", "cobas_parcero_2006"], "revisado_iria": "2026-12-16"},
     "objetivos": ["c1_casa", "c1_hambre", "c1_escuchan", "c1_simiente"],
     "sucesos": ["s1_1", "s1_2", "s1_3", "s1_5"],
     "siguiente": {"cumplido": {"capitulo": "c2"},
                   "fallado": {"capitulo": "c2", "efectos": [{"efecto": "bandera", "id": "una_casa_menos", "valor": 1}]}},
     "certeza": "reconstruccion", "fuentes": ["ayan_coord_2002"]},

    {"id": "c1_casa", "tipo": "objetivo", "clase": "obligatorio", "titulo": "Que el cerro sea casa",
     "plazo_texto": "antes del invierno", "cierre": {"astro": "solsticio_invierno"},
     "condiciones": [
       {"id": "techo", "texto": "todas bajo techo propio", "medidor": "casas_sin_techo", "comparar": "==", "con": 0,
        "cuando": {"astro": "solsticio_invierno"}, "falla_si_no": true},
       {"id": "siembra", "texto": "la siembra de invierno", "medidor": "superficie_invierno", "comparar": ">=",
        "con": {"marca": "superficie_llegada"}, "cuando": {"tarea": "siembra_invierno", "momento": "fin"}, "falla_si_no": true},
       {"id": "nadie_vuelve", "texto": "las {casas_n} casas siguen aquí", "medidor": "mudanza", "motivo": "vuelve",
        "desde": "castro_jugador", "negar": true, "cuando": {"astro": "solsticio_invierno"}}],
     "certeza": "equilibrio"},

    {"id": "c1_hambre", "tipo": "objetivo", "clase": "influencia", "titulo": "Nadie pasa hambre hasta la siega",
     "condiciones": [{"medidor": "suceso", "tipo": "falta_comida", "castro": "castro_jugador", "negar": true,
                      "cuando": {"tarea": "trilla_y_almacenado", "momento": "fin"}}],
     "al_cumplir": [{"efecto": "confianza", "casas": "todas", "grados": 1, "causa": "campana"}],
     "certeza": "equilibrio", "nota": "Medido: 23,5 % sin órdenes, 69 % ración prudente, 94 % corta (P207)."},

    {"id": "c1_escuchan", "tipo": "objetivo", "clase": "influencia", "titulo": "Que te escuchen",
     "cierre": "al_cerrar_capitulo",
     "condiciones": [{"medidor": "casas_con_confianza", "minimo": "bastante", "comparar": ">=", "con": {"fraccion": [2, 3]},
                      "cuando": "al_cerrar_capitulo", "falla_si_no": true}],
     "al_cumplir": [{"efecto": "bandera", "id": "aprendiz_sin_asamblea", "valor": 1}],
     "certeza": "equilibrio"},

    {"id": "c1_simiente", "tipo": "objetivo", "clase": "influencia", "titulo": "Simiente para crecer",
     "condiciones": [
       {"medidor": "superficie_invierno", "comparar": ">=", "con": 73000, "cuando": {"tarea": "siembra_invierno", "momento": "fin"}, "falla_si_no": true},
       {"medidor": "suceso", "tipo": "simiente_comida", "castro": "castro_jugador", "negar": true, "cuando": {"tarea": "siembra_invierno", "momento": "fin"}}],
     "certeza": "equilibrio", "nota": "Unas 7,3 ha con la semilla 42; Antía: si depende del número de casas, pasar a m² por casa."},

    {"id": "c1_racion", "tipo": "objetivo", "clase": "influencia", "titulo": "Que salga una norma de ración",
     "oculto_hasta": "abierto",
     "condiciones": [{"medidor": "suceso", "tipo": "propuesta", "propuesta": "racion", "resultado": "aprobada",
                      "castro": "castro_jugador", "cuando": {"tarea": "trilla_y_almacenado", "momento": "inicio"}, "falla_si_no": true}],
     "al_cumplir": [{"efecto": "confianza", "casas": "protagonista_del_encargo", "grados": 1, "causa": "campana"}],
     "certeza": "equilibrio"},

    {"id": "s1_1", "tipo": "suceso", "clase": "hito", "titulo": "El primer fuego",
     "disparador": [{"medidor": "dia_de_capitulo", "comparar": "==", "con": 0}],
     "protagonista": {"regla": "primera_en_el_hogar"}, "llevar": "protagonista",
     "texto": {"f": "{protagonista} enciende el primer fuego del cerro.", "m": "{protagonista} enciende el primer fuego del cerro."},
     "codice": "el_hogar", "certeza": "reconstruccion", "fuentes": ["ayan_coord_2002"], "revisado_iria": "2026-12-16",
     "nota": "Una faena, no un rito de fundación: no hay base para uno."},

    {"id": "s1_2", "tipo": "suceso", "clase": "decision", "titulo": "Lo que pide {casa}",
     "disparador": [{"medidor": "semanas_casa_minima", "castro": "castro_jugador", "comparar": "<", "con": 60},
                    {"medidor": "antes_de", "tarea": "siega_invierno"},
                    {"medidor": "norma_vigente", "propuesta": "racion", "negar": true}],
     "protagonista": {"regla": "cabeza_casa_mas_corta"}, "plazo_dias": 7,
     "texto": "{protagonista} viene a verte. «En mi casa queda grano para {semanas}, poco más, y hasta la siega falta. No quiero que los míos pasen hambre. Cuando se junten las casas, que se diga que todos comamos menos.»",
     "opciones": [
       {"id": "a", "texto": "Llevarlo a la asamblea de {proxima_asamblea}",
        "consecuencia": "Objetivo nuevo: que salga una norma de ración",
        "efectos": [{"efecto": "abrir_objetivo", "id": "c1_racion"}]},
       {"id": "b", "texto": "Pedir a la casa de {otra_casa}, que va más holgada, que le preste grano",
        "consecuencia": "{otra_casa} decide cuánto presta",
        "efectos": [{"efecto": "prestar_comida", "de": "casa_mas_holgada", "a": "protagonista", "semanas": 4}]},
       {"id": "c", "texto": "No decir nada", "consecuencia": "su casa irá a menos y lo pasará mal antes de la siega",
        "por_defecto": true, "efectos": []}],
     "codice": "almacenamiento", "certeza": "equilibrio", "nota": "Sin contenido histórico; la ayuda entre casas es la roga de 0018 §6."},

    {"id": "s1_3", "tipo": "suceso", "clase": "hito", "titulo": "El primer nacido en el cerro",
     "disparador": [{"medidor": "suceso", "tipo": "nacimiento", "castro": "castro_jugador"}],
     "protagonista": {"regla": "madre_del_suceso"}, "llevar": ["protagonista", "padre_del_suceso"],
     "efectos": [{"efecto": "marca", "id": "primer_nacido", "valor": "sujeto_del_suceso"}],
     "texto": "Nace {criatura}, hija o hijo de {protagonista}: la primera persona nacida en el cerro.",
     "certeza": "equilibrio"},

    {"id": "s1_5", "tipo": "suceso", "clase": "decision", "titulo": "Los que se quieren volver",
     "disparador": [{"medidor": "vispera_de_asamblea", "estacion": "otono"},
                    {"medidor": "casa_que_duda", "semanas_menos_de": 80, "confianza_maxima": "poco"}],
     "protagonista": {"regla": "cabeza_casa_que_duda"}, "plazo_dias": 1,
     "opciones": [
       {"id": "a", "texto": "Que la obra común sea su cabaña antes del invierno",
        "efectos": [{"efecto": "pendiente", "sistema": "construccion"}]},
       {"id": "b", "texto": "Que pase el invierno en el castro viejo y vuelva en primavera",
        "efectos": [{"efecto": "mudar_casa", "a": "castro_madre", "motivo": "invierna", "vuelve": {"tarea": "siembra_primavera", "momento": "inicio"}}]},
       {"id": "c", "texto": "Dejarla ir", "consecuencia": "se falla «Que el cerro sea casa»", "por_defecto": true,
        "efectos": [{"efecto": "mudar_casa", "a": "castro_madre", "motivo": "vuelve"}]}],
     "certeza": "reconstruccion", "fuentes": ["decision_residencia"], "revisado_iria": "2026-12-16"}
  ]
}
```

**Lo que comprueba el validador** (`tools/validar_datos.py` y el cargador, con su prueba de robustez):
- ids únicos; toda referencia (capítulo, objetivo, suceso, marca, bandera, tarea de `calendario.json`, propuesta de `asamblea.json`, habilidad de `habilidades.json`) existe;
- cada capítulo tiene **al menos un obligatorio** y cada obligatorio puede fallar o cerrarse en un plazo (si no, el capítulo podría no acabar nunca, P211);
- cada suceso `decision` tiene 2–4 opciones y **exactamente una** `por_defecto` (lo que pasa si no dices nada);
- medidores y efectos, de las listas de §3 y §4, con sus parámetros;
- `certeza` y `fuentes` como en el resto de `data/`.

## 3. Medidores: qué lee cada uno del mundo

**Reglas para todos** (P265):
- solo leen; el resultado depende del mundo de ese día y de la campaña, nunca del orden de `unordered_*` ni del azar;
- se evalúan **al final del día**, después de todos los sistemas (la campaña es el último sistema registrado);
- los que leen sucesos miran **solo los del día** (`EventLog::between(hoy, hoy)`); nada recorre a todos los vivos cada día (ADR 0029). Los que calculan casas o comida se miran solo cuando llega su `cuando`, o una vez por semana si son disparadores diarios (P266).
- «el castro del jugador» es el de `AssemblySystem::player_settlement()`; «el castro madre», el `object` del `kSettlementFounded` de ese castro.

### 3.1 Los que ya se pueden medir

| Medidor (JSON) | Lee | Detalle |
|---|---|---|
| `dia_de_capitulo`, `anio_de_campana` | El día de apertura que guarda la campaña | — |
| `calendario` (`tarea`, `momento`; `astro`) / `antes_de` | `FarmingData` (calendario) y la fecha del mundo | El solsticio: la fecha astronómica de la época (ya la usa la fiesta del solsticio de la comida) |
| `dia_de_asamblea`, `vispera_de_asamblea` (`estacion`) | `AssemblySystem::is_assembly_day` (hoy o mañana) | — |
| `suceso` `nacimiento` | `kBirth`; el castro, por `home` de la criatura | Se nace en el de la madre |
| `suceso` `muerte` (`causa`) | `kDeath` (`value` = causa, p. ej. `death_cause::kHunger`); castro por `home` | — |
| `suceso` `union` (`persona`: marca o filtro «nacida en el castro») | `kUnion` (`value` = castro de la pareja) | El plazo del capítulo 4 (P212) |
| `suceso` `falta_comida` | `kFoodShortage` (`object` = castro) | Disparador del dilema 1 |
| `suceso` `simiente_comida` | `kSeedEaten` (`object` = castro) | — |
| `suceso` `ayuda_comida` | `kFoodHelp` | — |
| `suceso` `cosecha` | `kHarvest` (`object` = cultivo) | — |
| `suceso` `propuesta` (`propuesta`, `resultado`) | `kProposalResult` (`proposal_kind_of`, `proposal_outcome_of`; `object` = castro) | — |
| `suceso` `confianza` | `kTrustChange` | — |
| `suceso` `nivel` (`habilidad`, `minimo`) | `kSkillLevel` (`object` = habilidad; nivel en la mitad baja) | — |
| `suceso` `mudanza` (`motivo`, `desde`, `a`) | `kMove` (`move_origin`, `move_reason_of`; `object` = destino) | Motivos de hoy: unión, sigue a su madre o padre, fundación |
| `norma_vigente` (`propuesta`) | `AssemblySystem::norms()` | — |
| `poblacion` (`castro`) | Vivos con `home` = castro | **Contador** de la campaña: se calcula al empezar y se corrige solo con los `kBirth`, `kDeath` y `kMove` del día (P266) |
| `cabezas_de_casa` (para marcas) | `AssemblySystem::houses(world, hoy)` → `head` | Lista de personas; la marca la guarda |
| `casas_con_confianza` (`minimo`: palabra) | `AssemblySystem::houses(…)` → `trust`; la palabra, por la tabla de `asamblea.json` | Fracción de casas, en entero (num/den) |
| `semanas_casa_minima` / `casa_mas_holgada` / `casa_que_duda` | `FoodSystem::houses(world, castro)` → `weeks_x10()`, más la confianza de la asamblea para `casa_que_duda` | Empates: el id más bajo |
| `superficie_invierno` | `FoodSystem::houses(…)` → `area_m2` de escanda y cebada | m² enteros |
| `nivel_maximo` (`habilidad`) | `SkillsSystem::state(id, habilidad)` de los vivos del castro | Solo en su `cuando` (recorre el castro, no el mundo) |
| `muertos_de_marca` (`marca`, `fraccion`) | `People::find(id)->is_dead()` de la lista guardada | «Los fundadores» (P240) |
| `castro_perdido` | `poblacion` = 0 | Derrota (12b) |
| `bandera` / `marca` | Estado de la campaña | — |

### 3.2 Lo que falta y qué propongo

| Falta | Lo usan | Propuesta | Etapa |
|---|---|---|---|
| **Motivo de mudanza «vuelve»** (y «pasa el invierno fuera») | Obligatorios de los capítulos 1–3, S1.5, ramas | **Suceso que ya existe con motivo nuevo:** añadir `move_reason::kReturns = 4` y `kWinters = 5` al final. En la etapa 1 solo los produce **la campaña** (opción c de S1.5, con `world.move_person`). La regla de que una casa decida volverse sola (P64, `construccion.md` §6.1) es diseño pendiente: se deja para la construcción | 1 (motivo y efecto) · 4 (regla) |
| **Estado de vivienda** (techo propio, cabaña acabada) | Capítulos 1, 3 y 4 | **Se deja para la construcción.** Hasta entonces, el medidor `casas_sin_techo` existe en el esquema pero responde «sin medir»: la condición no se cumple ni se falla y no frena el cierre; el texto dice «aún no se mide (llegará con la construcción)» (P267) | 4 |
| **Una casa con identidad estable** | Protagonistas y efectos sobre «su casa» | Hoy la casa provisional se identifica por su miembro de id más bajo, que cambia si muere. La campaña **apunta a personas, no a casas**: «su casa» es la casa provisional que contiene a la protagonista **el día en que se aplica el efecto**; si ha muerto, la de su heredera según la comida (P268). Cuando lleguen las casas de 0012 al núcleo, se cambia por su id | 1 |
| **Ajustar la confianza** desde fuera de la asamblea | Premios de influencia | **API nueva de la asamblea** (`adjust_trust(world, casa, grados, causa)`) que escribe `kTrustChange` con una causa nueva `trust_cause::kCampaign = 2`. La campaña nunca escribe la confianza ella misma | 2 |
| **Prestar comida a petición** | S1.2 b | **API nueva de la comida** (`lend(world, de, a, kcal)`) que mueve tenencias con la cuenta cuadrada y anota `kFoodHelp`. La casa que presta decide cuánto según su carácter (`generosity` de la asamblea) — regla de detalle, provisional (P269) | 2 |
| **Aprendizajes decididos** | «Aprender de quien cura», capítulo 3 | Llegará con la siguiente etapa de habilidades (`habilidades.md` §13 bis.6): **suceso nuevo** `kApprenticeship` | 3 |
| **Cuenta de ayuda mutua y relación entre castros** | «Devolver lo que se debe», «El monte compartido», capítulo 4 | **Contador** de jornadas debidas por castro en la comida (las propuestas 103 y 105) y, más adelante, la relación de la Fase 5. Se deja para después: hasta entonces el objetivo se enseña como «aún no se mide» o no se abre | 3 |
| **Obras terminadas** (el recinto) | Capítulo 4 | Construcción (Fase 2) | 4 |
| **Los dilemas** (200–203) | Ritmo (P203) | Hoy el mundo los rechaza (`kNoSystemYet`). La campaña solo necesita saber **qué días hay dilema abierto** para no coincidir con él; mientras no existan, esa regla no actúa | — |

### 3.3 Protagonistas (P270)

Una lista cerrada de reglas, cada una con su respaldo si no hay nadie que cumpla:

| Regla | A quién elige | Si no hay nadie |
|---|---|---|
| `primera_en_el_hogar` | La primera adulta de la casa de id más bajo con la actividad de hogar en la primera franja del día (agenda) | La mujer adulta de más edad del castro |
| `cabeza_casa_mas_corta` | Quien encabeza la casa con menos semanas de comida | El suceso no salta |
| `cabeza_casa_que_duda` | Quien encabeza la casa que cumple `casa_que_duda` | El suceso no salta |
| `madre_del_suceso` / `padre_del_suceso` / `sujeto_del_suceso` | Del registro (`kBirth`: `object` y `value`) | Sin padre conocido: no se ofrece |
| `familia_del_muerto` | Su pareja viva; si no, la hija o el hijo vivo mayor; si no, quien encabeza su casa | El hito sale sin protagonista |
| `marca` | La persona apuntada en una marca | La siguiente de la lista |

Nunca hace falta azar; si alguna regla futura lo necesita, flujo propio `CAMP`. **Filtro común:** nadie muerto, nadie menor de la edad de cabeza en un suceso en que alguien habla (la métrica «el protagonista tiene sentido», `campanas.md` §8).

## 4. Efectos

| Efecto | Qué hace | Toca a | Etapa |
|---|---|---|---|
| `bandera`, `marca`, `abrir_objetivo`, `cerrar_objetivo` | Cambian el estado de la campaña | Solo la campaña | 1 |
| `cronica` | Añade una línea a los sucesos vividos | Solo la campaña | 1 |
| `mudar_casa` (`a`, `motivo`, `vuelve`) | Muda a todos los de la casa con `world.move_person` (motivo nuevo) y, si dice `vuelve`, los devuelve en ese punto del calendario | Mundo (API que ya existe) | 1 |
| `confianza` (`casas`, `grados`, `causa`) | Llama a la API de la asamblea | Asamblea | 2 |
| `prestar_comida` | Llama a la API de la comida | Comida | 2 |
| `pendiente` (`sistema`) | Opción que depende de un sistema que no existe: se ve en gris con «llegará con…» y no se puede elegir | — | 1 |

Los efectos que tocan a otros sistemas **solo se aplican al tratar una orden** (§5.2) o al cerrar un objetivo, siempre dentro de `on_day`/`on_order` de la campaña y con la API pública del otro sistema (P271). La campaña no tiene puertas traseras.

## 5. Estado, órdenes y repetición

### 5.1 Un sistema más

- **`CampaignSystem`**, registrado el último (después de la comida y las habilidades), con su archivo cargado y validado al crear el mundo.
- **Sin campaña no existe:** la partida libre no lo registra, así que sus huellas no cambian. Con campaña, `has_state()` es verdadero desde el primer día.
- **Estado** (entra en la huella y en `save`/`load`):
  - id de la campaña y **huella del archivo** (como la lista de nombres: una partida guardada rechaza otro archivo distinto, P272);
  - capítulo actual y su día de apertura;
  - por objetivo: abierto, oculto, cumplido o fallado, el día y la condición que lo decidió (para el «por qué»);
  - por condición: abierta, cumplida, fallada o sin medir;
  - marcas (listas de personas y cifras) y banderas;
  - sucesos: los vistos (una vez) y las **instancias** abiertas, cada una con número (1, 2, 3…), suceso, protagonista, miembros de su casa al abrirse, día de apertura, plazo y opción elegida;
  - la cola de sucesos aplazados por el ritmo (§5.3);
  - el contador de población;
  - el final, si lo hay.
- **Índices derivados que no se guardan** (ADR 0029): el contador de población se comprueba en debug contra el recorrido completo.
- **Pruebas:** determinismo, guardar → cargar → seguir idéntico, robustez (archivo y bloque corruptos), como todo sistema.

### 5.2 Las decisiones son órdenes (0022)

Dos tipos nuevos, **al final** de `order_kind` (P273):

| Tipo | Código | `target` | Parámetros | Lo rechaza si… |
|---|---|---|---|---|
| `kCampaignAnswer` | 300 | Número de la instancia del suceso | p0 = opción (1 = a, 2 = b…) | la instancia no existe (`kInvalidTarget`), la opción no existe o está en gris (`kInvalidParams`), ya se respondió o se cerró (`kClosed`) |
| `kCampaignNext` | 301 | 0 | — | no hay capítulo cerrado esperando (`kNotPossible`) |

- Como los dilemas: el suceso se abre al final del día D; la respuesta se da ese día o después y se aplica **al empezar el día siguiente**, antes de los sistemas. Si llega el plazo sin respuesta, al final del último día se aplica la opción `por_defecto` y se anota como «sin respuesta».
- **`kCampaignNext` (pasar al siguiente capítulo)**: el capítulo cerrado deja el mundo en marcha (el día a día sigue, P211), pero el siguiente **no se abre** hasta esta orden, para que el jugador vea S16 y elija «seguir en el día a día» un rato. Si no la da, el siguiente se abre solo en el primer punto de calendario que diga el capítulo nuevo (`abre`; por defecto, a los 7 días) para que la campaña no se quede parada (P274).
- **Lo que no es orden:** la guía (consejos), abrir `historia`, el códice y «Llevar a…» no cambian el mundo ni la huella (P199). «Dejar pasar el año» (P204) es avanzar sin órdenes con paradas: lo hace el texto, no el núcleo.
- **Registro:** la campaña escribe sus propios sucesos para que la crónica y las pruebas los lean (tipos nuevos al final de `event_kinds.hpp`): `kCampaignChapter` (sujeto = capítulo, valor = abierto/cumplido/fallado), `kCampaignObjective` (sujeto = objetivo, valor = cumplido/fallado), `kCampaignEvent` (sujeto = instancia, objeto = protagonista, valor = opción aplicada o 0 si es hito). Los ids de capítulo, objetivo y suceso en el registro son su **posición en el archivo** (estable mientras se añada al final; el validador lo avisa si cambia el orden en una versión publicada).

### 5.3 Ritmo (P203, decidido como provisional)

Al final de cada día, con lo que ha disparado:
1. hitos: salen todos (no piden nada);
2. decisiones: **como mucho una por estación**, nunca el día de una asamblea ni con un dilema abierto; si coinciden, se aplaza a la primera fecha libre **y se vuelve a comprobar su disparador ese día** (si ya no se cumple, no sale);
3. prioridad: emergente grave > histórico > campaña (los dos primeros no existen aún; la regla queda escrita).

Excepción: un suceso cuyo disparador es `vispera_de_asamblea` (S1.5) sale en la víspera aunque ya haya salido otro en la estación, y su plazo acaba al empezar la asamblea: así su respuesta llega antes de la votación.

### 5.4 Repetición

- Misma semilla + mismo archivo de campaña + mismas órdenes ⇒ misma huella. Lo comprueba una prueba como `texto_repeticion` con un guion de campaña (§8).
- `galsim --campana data/campanas/castrolandin.json --ordenes …` repite una campaña sin el texto; `galsim_texto --repetir` igual.
- El texto guarda y carga con el sobre de 0033: la campaña está en el mundo, así que el sobre no lleva nada nuevo salvo la preferencia de guía (que no es del mundo; sube `TextGame::kSaveVersion`).

## 6. Lo que ve el jugador en `galsim_texto`

Encaja con `menus.md` §4.5 (cabecera del parte y órdenes) y §10 (S15–S17). Órdenes nuevas como alias (P199): `historia`, `responder <n> <letra>`, `capitulo` (= «pasar al siguiente»), `guia si|no`.

**Al abrir un capítulo (S7, la estampa):**
```
════ CAPÍTULO 1 · EL CERRO NUEVO (el primer año) ════════════════════════════════════
  Primavera del 300 a. C., valle del Umia. En el castro que hoy llamamos Alto do Castro no
  caben todos. Nueve casas se van al cerro de enfrente, a menos de un kilómetro, con su ganado,
  la simiente y el grano que les queda del invierno. No sabemos cuándo se fundó de verdad
  Castrolandín; aquí lo fundan ellas.                       ¿Qué se sabe? «codice castrolandin»
  Lo que hay que lograr: Que el cerro sea casa (antes del invierno). «historia» para verlo entero.
```

**Siempre, en la cabecera del parte** (la línea «Historia» de `menus.md` §4.5): el obligatorio y lo más urgente.
```
   Historia: «Que el cerro sea casa» (antes del invierno) · suceso abierto: Lo que pide Boutius (responde antes de 6 días)
```

**`historia` (S15):** el bloque de `campanas.md` §6, con ●/○/✕, la causa en una línea, «aún no se mide» donde falte el medidor, los sucesos vividos con su día y, en partida libre, solo los hitos.

**Un suceso con decisión:** el parte **para al final del día en que se abre** (como en la víspera de una asamblea; el texto avanza de día en día mientras haya campaña y mira si hay instancia nueva). Se ve como en `campanas.md` §6: título, fecha, contexto, opciones con su consecuencia, la que pasa si no dices nada marcada «(si no dices nada)», las opciones en gris con su motivo, `¿Qué se sabe?` y `llevar` si lo hay. La respuesta: `responder 2 a`. Respuesta rechazada: el motivo en una línea, como las órdenes de hoy.

**Un hito:** una línea en el parte del día (`· El primer nacido en el cerro: nace Ammia, de Medama.`) con `llevar` si lo ofrece. No para el tiempo.

**Al cerrar un capítulo (S16):** para el tiempo al final del día.
```
════ FIN DEL CAPÍTULO 1 · EL CERRO NUEVO ════════════════════════════════════════════
  ● Que el cerro sea casa — las nueve casas pasan el invierno aquí; la siembra, 5,4 ha
      · bajo techo propio: aún no se mide (llegará con la construcción)
  ✕ Nadie pasa hambre hasta la siega — la casa de Boutius se quedó sin comida el día 71
  ● Que te escuchen — 7 de 9 casas te escuchan «bastante» o más
  ○ Simiente para crecer → se cerró sin cumplir: 6,1 ha de 7,3
  Qué cambia: en el capítulo 2, la primera casa a la que pidas aprendiz te dirá que sí sin asamblea.
  [ seguir (en el día a día) · capitulo (pasar al capítulo 2) · historia · guardar ]
```

**Fin de la campaña (S17):** el final, la crónica entera (`cronica` sin límite), el epílogo del códice y `seguir` (partida libre, si queda gente) o `fin`.

**La guía (P213):** una línea `Consejo:` debajo del parte la primera vez que aparece cada cosa; `guia no` la apaga. Es del texto, no del mundo.

## 7. Medidas (con muchas semillas)

Una herramienta como las de criterios (`galsim_campaign_criteria --semillas 200 --comprobar`), con guiones «sin órdenes», «prudente» y «busca el objetivo»:

| Medida | Objetivo | Fuente |
|---|---|---|
| Cada obligatorio: % cumplido sin órdenes y con guion prudente | 40–70 % y ≥ 90 % | P217 |
| Cada objetivo de influencia con medidor: % sin órdenes y con su guion | 20–50 % y ≥ 70 % | P207 |
| Día en que se cierra cada capítulo | Capítulo 1 entre la siembra de invierno y el solsticio; ninguno sin cerrar | P211 |
| Sucesos de decisión por estación (campaña + asambleas + dilemas) | 3–4; nunca dos el mismo día | P203 |
| Cuántas veces sale cada suceso | Ninguno en más del 95 % ni en menos del 5 % de las partidas (si no, sobra o no se ve) | Propuesta |
| Plazo del capítulo 4: año de la primera unión de alguien nacido en el cerro | Mediana 18–22; ninguna después de 26 | P212, P241 |
| «Los fundadores»: año en que muere la mitad de quienes encabezaban las casas | Que caiga en el capítulo 4 (10.º–20.º año) en la mayoría | P240 |
| Castro perdido sin jugar (capítulos 1 y 2) | < 1 % | `campanas.md` §8 |
| Protagonistas: 50 sucesos sorteados, revisados a mano | Ningún absurdo | `campanas.md` §8 |
| Coste en tiempo | La campaña no suma más del 5 % al tiempo de un año simulado | ADR 0029 |
| Determinismo | Misma huella al repetir y al guardar, cargar y seguir | 0022, 0033 |

## 8. Etapas para Antía

**Etapa 1 · El capítulo 1 de principio a fin en el texto.**
- Cargador y validador del esquema (§2), con `castrolandin.json` solo con el capítulo 1 (lo de §2.5 más S1.4 y S1.7).
- `CampaignSystem` con marcas, objetivos, condiciones, banderas, hitos y decisiones; medidores de §3.1 que use el capítulo 1; efectos de estado, `cronica`, `mudar_casa` (con `move_reason::kReturns`/`kWinters`) y `pendiente`.
- Órdenes 300 y 301; sucesos `kCampaign…` en el registro; ritmo de §5.3.
- Texto: `--campana castrolandin`, estampa, línea de la cabecera, `historia`, sucesos, `responder`, fin de capítulo (S16) y la guía.
- **Criterios de aceptación:**
  1. con la semilla 42, un guion `sim/tests/guiones/campana_c1.txt` juega el capítulo 1 hasta S16 y el capítulo se cierra con su obligatorio cumplido o fallado y la causa escrita;
  2. la prueba de repetición (como `texto_repeticion`) y la de guardar a mitad (como `texto_guardar`) dan la misma huella;
  3. sin campaña, las huellas de oro no cambian;
  4. 200 semillas sin órdenes: el capítulo 1 se cierra siempre antes del solsticio + 1 día, ningún suceso de decisión coincide con una asamblea y ninguno sale sin protagonista válido;
  5. la condición del techo sale como «aún no se mide» y no frena el cierre;
  6. robustez: archivo y partida corruptos se rechazan sin fallos con los detectores.

**Etapa 2 · El capítulo 2 y lo que toca a otros sistemas.**
- APIs de la asamblea (`adjust_trust`, causa `kCampaign`) y de la comida (`lend`); efectos `confianza` y `prestar_comida`; S1.2 b deja de estar en gris.
- Capítulo 2 con la rama «Una casa menos» (banderas en textos y sucesos) y la matanza (P243).
- `galsim_campaign_criteria` con las medidas de §7 que ya se puedan medir.
- **Criterios:** la cuenta de la comida sigue cuadrando al entero con préstamos; la confianza de la campaña se ve en `kTrustChange` con su causa; P207 y P217 medidos para los objetivos de los capítulos 1 y 2 y publicados en el informe; las dos ramas del capítulo 1 se pueden jugar hasta el cierre del 2.

**Etapa 3 · Saltos, capítulos 3 y 4 con lo que se pueda medir, y finales.**
- «Dejar pasar el año» en el texto con paradas en lo grave (P204) y las medidas «no mata en silencio».
- Marcas y plazo del capítulo 4 (P212), «Los fundadores» (P240), finales (P218) y partida libre después; aprendizajes si ya existen.
- **Criterios:** la mediana del plazo del capítulo 4 en 18–22 años (si no, se cambia la regla y se avisa a Roi); toda pérdida del castro pasa antes por una parada grave; los tres finales alcanzables con guiones.

**Etapa 4 · Con la construcción (Fase 2).** Estado de vivienda, obras, la regla de la casa que se vuelve sola (P64) y la cuenta de ayuda mutua. Se quitan los «aún no se mide».

## 9. Provisionales de detalle (P260–P274)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P260 | Condiciones y efectos de una **lista cerrada** programada en el núcleo; el JSON solo los combina | Lenguaje de guiones (Lua o propio) | Lo que puede pedir una campaña |
| P261 | Textos de la campaña en su mismo JSON hasta la localización | Tabla de cadenas aparte desde ya | Revisión de Iria |
| P262 | El núcleo no escribe frases: los huecos (`{protagonista}`, `{casas_n}`…) los rellena el texto o Unreal | Textos ya rellenos en el núcleo | Cómo se leen los sucesos |
| P263 | Cada texto con historia lleva `revisado_iria`; sin él no entra en una demo | Revisión fuera del archivo | Veto de Iria |
| P264 | Las ramas son el mismo capítulo con banderas, no capítulos duplicados | Un capítulo por rama | Capítulo siguiente a un fallo |
| P265 | Todo se evalúa al final del día, tras todos los sistemas; los sucesos, solo los del día | Evaluar al empezar el día | Día en que salta un suceso |
| P266 | Medidores caros (casas, comida) solo en su `cuando` o una vez por semana; la población, con contador | Todos cada día | Un suceso puede saltar hasta 6 días después de cumplirse su disparador |
| P267 | Un medidor que aún no existe responde «sin medir»: no cumple, no falla y no frena el cierre | Dar la condición por cumplida; no abrir el capítulo | Capítulo 1 hasta la construcción |
| P268 | La campaña apunta a personas; «su casa» es la casa provisional que la contiene el día del efecto | Apuntar a casas provisionales | Encargos a una casa |
| P269 | Al pedir un préstamo, la casa que presta decide cuánto por su generosidad, hasta lo pedido | Prestar siempre lo pedido | S1.2 b |
| P270 | Protagonistas por reglas fijas sin azar, con respaldo y filtro de edad | Sorteo | Quién protagoniza cada suceso |
| P271 | La campaña toca otros sistemas solo con su API pública y solo al aplicar una orden o cerrar un objetivo | Efectos directos sobre el estado | Ninguna (garantía técnica) |
| P272 | La partida guardada lleva la huella del archivo de la campaña y rechaza otro | Cargar con aviso | Cargar tras cambiar la campaña |
| P273 | Órdenes 300 (responder) y 301 (pasar al siguiente capítulo) al final de `order_kind`; sucesos `kCampaignChapter`, `kCampaignObjective`, `kCampaignEvent` al final de `event_kinds.hpp`; motivos `kReturns`, `kWinters` y causa de confianza `kCampaign` al final de los suyos | Otros códigos | Ninguna (contrato) |
| P274 | Tras cerrar un capítulo, el siguiente se abre con «pasar al siguiente» o solo a los 7 días | Abrirlo enseguida | Fin de capítulo |

## 10. Riesgos

- **Que el esquema crezca hasta ser un lenguaje.** Si hace falta un medidor por cada objetivo, el JSON no ahorra nada. Regla: un medidor nuevo solo si lo van a usar al menos dos objetivos o sucesos, o si mide algo que el jugador verá en otras partidas.
- **Que el capítulo 1 se cumpla solo** (sin techo ni casas que se vuelvan por sí mismas). La etapa 1 lo deja a la vista con «aún no se mide»; el % de §7 lo medirá. Si pasa del 70 % sin órdenes, el obligatorio no enseña nada y hay que hablarlo con el director antes de la demo.
- **Casas provisionales.** Un encargo a «la casa de Boutius» puede cambiar de casa si muere Boutius; P268 lo resuelve por ahora, pero la crónica puede contar algo raro. Se revisa en la métrica de los protagonistas.
- **Avanzar día a día en el texto** con campaña puede hacer más lento `seguir`. Hay que medirlo; si pesa, el núcleo puede decir de antemano «mañana puede abrirse un suceso» y el texto avanzar a saltos hasta ahí.

**Preguntas para el director:** ninguna. Todo lo de este documento es técnico o de detalle (provisional); el rumbo de la campaña sigue en el boceto de `campanas.md`.
