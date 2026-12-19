# Datos del juego

Todo lo que es contenido o equilibrio (épocas, edificios, herramientas, recetas, cultivos, animales, valores de simulación, sucesos históricos…) vive aquí, **fuera del código**, en archivos JSON en UTF-8. El núcleo de simulación los lee; así se pueden revisar y ajustar sin programar.

## Formato

```json
{
  "esquema": "epoca",
  "version": 1,
  "registros": [
    {
      "id": "hierro_ii",
      "certeza": "consenso",
      "fuentes": ["gonzalez_ruibal_2007"],
      "nota": "Explicación breve para el códice o para quien revise el dato."
    }
  ]
}
```

- `id`: identificador único dentro del archivo, en minúsculas y sin espacios.
- `certeza`: una de
  - `consenso` — hay acuerdo académico;
  - `debatido` — hay posturas enfrentadas (el registro debe explicar cuáles en `nota` o en el documento de historia correspondiente);
  - `reconstruccion` — hueco rellenado con analogías justificadas;
  - `equilibrio` — valor de diseño de juego sin pretensión histórica (no necesita fuente).
- `fuentes`: lista de identificadores de `data/fuentes.json`. Obligatoria salvo en `equilibrio`.

`data/fuentes.json` es el registro de fuentes: `id`, `cita` (referencia completa), `url` (si la hay) y `verificada` (`true` solo si alguien del estudio la ha consultado de verdad).

## Archivos

| Archivo | Esquema | Contenido | Campos propios |
|---|---|---|---|
| `fuentes.json` | `fuente` | Registro de fuentes citadas por los datos | `cita`, `url`, `verificada`, `nota` |
| `cultivos.json` | `cultivo` | Cultivos de la Edad del Hierro documentados por la arqueobotánica (`04-hierro-castreno/economia-dieta-y-calendario.md` §1.1), legumbres incluidas | `nombre`, `cientifico`, `ciclo` (`invierno`, `primavera` o `ambos`), `epocas` |
| `ganado.json` | `especie` | Ganado de la Edad del Hierro (§2.1 y `04-hierro-castreno/ganado-rebanos-y-manejo.md`), perro incluido; la certeza se refiere a la presencia de la especie | `nombre`, `cientifico`, `usos` (productos y servicios), `epocas` |
| `ganado_ciclo.json` | `ciclo_ganado` | Ciclo de vida de cada especie de ganado («Parámetros para la simulación» de `04-hierro-castreno/ganado-rebanos-y-manejo.md`), casi todo reconstrucción con Varrón, Columela y ganadería tradicional actual. Un registro por especie y parámetro | `especie` (id de `ganado.json`), `parametro`, `valor`, `minimo` y `maximo` (opcionales), `unidad` (fija para cada parámetro). El `id` es «especie.parametro». Obligatorios para cada especie que aparezca: `gestacion` (`dias`), `primer_parto` (`anios`), `partos_por_hembra_anio` (`partos`), `crias_por_parto` (`crias`) y `fin_cria` (`anios`); opcionales: `destete` (`meses`), `edad_maxima` (`anios`), `mortalidad_primer_anio` y `mortalidad_adulta_anio` (`proporcion`) |
| `asamblea.json` | `asamblea` | La asamblea de cada estación (diseño provisional P89–P96, `docs/diseno/asamblea-datos.md`; ADR 0028). Un registro por `tipo`: `parametro`, `indicador`, `frase` y `propuesta` | `parametro`: `valor` y `unidad` (lista `ASSEMBLY_PARAMETERS` del validador). `indicador`: `codigo` fijo (`sin_techo` 0, `poca_comida` 1, `pocos_brazos` 2, `ninos` 3, `ganado` 4). `frase`: `razon` (`necesidad`, `esfuerzo`, `riesgo`, `solidaridad`, `confianza`, `inercia`), `cual` (indicador, `atrevida`/`prudente` o `generosa`/`celosa`, según la razón), `signo` (1 o −1) y `texto`. `propuesta`: `codigo` (tipo de orden 100–112), `nombre`, `estaciones`, `parametros` (1 a 3: `nombre` y `minimo`/`maximo` o `"castro": "vecino"`), `opciones` (`id` de letras o cifras, `texto`, `parametros` y, salvo la de `por_defecto`, `rebaja` (con su `texto_rebaja` si no es null; ADR 0030), `esfuerzo`, `riesgo`, `reparto` y `necesidad`) y, opcionales, `rechazos` y `jornadas_por_tramo` |
| `causas_muerte.json` | `causa_muerte` | Causa de la muerte de un niño tal como la contaría la gente (P104, ADR 0030; `sociedad-y-demografia.md` §4.4). Solo texto del parte, con flujo de azar propio | `causa`: `frase` (texto, o null si no se dice causa); hace falta `desconocida`. `regla`: `edad_minima_dias`, `edad_maxima_dias` (inclusivos), `estaciones` opcional (`invierno`, `primavera`, `verano`, `otono`) y `causas`; las causas de todas las reglas que encajan se suman y se sortean con pesos iguales |
| `comida.json` | `comida` | Comida mínima del primer año (ADR 0031, `un-ano-en-castrolandin.md` §3.7): unidades de consumo, existencias iniciales, año agrícola, hambre, ración, banquetes, leche y carne | `unidad_consumo`: `desde` (años, contiguas desde 0), `mujer` y `hombre`. `parametro`: `valor` y `unidad` (lista `FOOD_PARAMETERS` del validador; las fechas, `"MM-DD"`). `especie`: `vacuno`, `ovino`, `caprino` y `porcino`, con partos, leche, sacrificio y carne |
| `clima.json` | `clima` | Tiempo de cada año y su efecto en las cosechas (ADR 0031, P105): otoños húmedos, sucesos y tipo de año | `parametro` (lista `CLIMATE_PARAMETERS`). `suceso`: los ocho con su `codigo` fijo (0–7), `letra`, `fecha` y si es `humedo`. `respuesta`: por cultivo (`espelta`, `cebada`, `mijo`, `panizo`, `haba`), ocho multiplicadores de 0 a 1 en el orden de los códigos |
| `habilidades.json` | `habilidades` | Habilidades y maestría, primera etapa (`docs/diseno/habilidades.md`, P125–P140; ADR 0037). Un registro por `tipo`: `curva`, `efectos_nivel`, `habilidad` y `practica`. Todo equilibrio | `curva` (uno): `razon_coste`, `horas_franja` (3), `parte_secundaria`, `edad_aprendizaje` (`desde`, `factor`), `rutina`, `olvido`, `maestro`, `talento`, `constancia`, `agenda` (`base`, `por_nivel`) e `inicio` (vida de partida). `efectos_nivel` (uno): 11 valores por nivel de `rendimiento` (1 en el nivel 7), `desperdicio`, `duracion`, `riesgo`, `combinar` y `margen_destreza`, `calidad_pesos` (suman 1) y `tope_ventajas`. `habilidad`: `codigo` fijo (0 `campo` … 14 `palabra`, lista `SKILL_IDS` del validador), `nombre`, `aptitud` (`manos`, `fuerza_oficio`, `monte`, `gente`), `horas_nivel_1`, `edad_inicio`, `peso_maestria`, `tareas` (`id`, `dificultad` 1–10), `inicio` (`horas_anio` por `nina`, `nino`, `mujer`, `hombre` y, opcional, `especialistas`) y, opcional, `olvida`. `practica`: `actividad` y, opcionales, `lugar` y `franjas` de `actividades.json`, `habilidad`, `parte` y `tareas` (tarea: parte, suman 1) |
| `actividades.json` | `agenda` | Agenda diaria de cada persona (diseño provisional P38, `docs/diseno/un-ano-en-castrolandin.md` §3.5–§3.6; ADR 0026). Un registro por `tipo`: `franja`, `lugar`, `actividad`, `combinacion`, `demanda`, `fiesta`, `capacidad` y `parametro` | `franja`: `codigo` 0–2 (`manana`, `tarde`, `velada`), `nombre`, `minutos_mes` (12). `lugar`: `codigo` (seguidos desde 0; el 0 es `casa`), `nombre`, `cerca_de_casa`. `actividad`: `codigo` (seguidos desde 0, fijos; el 0 es `descansar`), `nombre`, `esfuerzo` (`ninguno`, `fuerza` o `destreza`), `edad_min`, `tendencia` (`nina`, `nino`, `mujer`, `hombre`, mayores que 0), `franjas`, `peso_velada` (si va en la velada), `variantes` (`lugar`, `peso` y, opcionales, `tarea` de `calendario.json` o `meses`, y `condicion` `castro_nuevo`), `ruido` (`no`, `suave` o `si`). `combinacion`: `principal`, `secundaria`, `franjas`, `rendimiento`. `demanda`: `id`, `actividad`, `ambito` (`casa`, con `por_casa`, `condicion` `siempre` o `con_ninos` y, opcionales, `personas_por_turno`, `hogar` y `brazos` (la hace la casa de acogida si a esta le falta hogar o brazos); o `castro`, con `casas_por_persona`), `franjas`. `fiesta`: `mes` y `dia`, o `fin_de_tarea` (último día del último mes de una tarea de `calendario.json`), `actividad`, `lugar` y, opcional, `mantiene` (ids de demanda que siguen ese día). `capacidad`: `edad_desde`, `fuerza`, `destreza`. `parametro`: `valor` y `unidad` |
| `calendario.json` | `tarea_estacional` | Calendario de trabajo por meses de un castro de Hierro II («Calendario de trabajo por meses»), reconstruido | `nombre`, `meses` (1 = enero … 12 = diciembre), `ambito` (`campo`, `ganado`, `monte`, `costa` o `casa`), `cultivos` e `especies` (ids de los dos archivos anteriores, opcionales), `zona` (`costa` o `interior`, opcional) |
| `demografia.json` | `demografia` | Demografía de fondo de la Edad del Hierro, sin crisis (tabla de vida y fecundidad natural de `docs/historia/04-hierro-castreno/sociedad-y-demografia.md`) | `tipo` (`mortalidad`: `edad_desde`, `edad_hasta` y probabilidad anual en `valor`; `esterilidad`: `edad` y proporción acumulada de mujeres estériles en `valor`; `parametro`: `valor` y `unidad`) |
| `economia.json` | `economia` | Parámetros económicos de un castro de Hierro II (energía, parte del cereal y la bellota, cosecha, rendimientos, pérdidas en almacén, rebaños) de `04-hierro-castreno/economia-dieta-y-calendario.md` | `valor`, `minimo` y `maximo` (rango plausible, opcionales), `unidad` (`proporcion` para fracciones de 0 a 1) |
| `epocas.json` | `epoca` | Épocas de `docs/historia/cronologia.md` | `nombre`, `desde`, `hasta` (años en numeración astronómica: −136 = 137 a. C.; 100 = 100 d. C.), `documento` |
| `necesidades.json` | `necesidades` | Necesidades por persona (ADR 0047, 0049): descanso y frío de la noche; mojarse, catarro y mal de pecho (parámetros, `lluvia`/`orballo` de cada `dureza`: `a_cubierto`, `aplaza`, `vuelve`, `sigue`; `salud` de cada `temperatura`: `fria`, `templada`, `calida`). Casi todo es equilibrio o reconstrucción (`04-hierro-castreno/trabajo-tiempos-y-rendimientos.md` §10) | `parametro` (`unidad`, `valor`), `dureza` (por id de actividad de `actividades.json`, `valor` 0–1,5), `dormir` (ids fijos: `calidad`, `abrigo_c`, `lecho`, `camino_min`, `camino_dureza`), `temperatura` (`mes` 1–12, `media_c`) |
| `nombres.json` | `nombre` | Nombres personales indígenas atestiguados (lista A de `docs/historia/pueblos-y-onomastica.md` §4.5) y unos pocos femeninos reconstruidos de la lista C (`certeza`: `reconstruccion`; el juego los marca como tales). En los atestiguados, la certeza se refiere a que el nombre está atestiguado; usarlo en la Edad del Hierro es una extrapolación | `nombre` (forma latina), `sexo` (`hombre` o `mujer`), `peso` (frecuencia relativa: 3 muy frecuente, 1 ocasional), `zona` (texto), `epocas` (ids de `epocas.json` en que puede usarse) |
| `despensa.json` | `despensa` | La despensa a la vista, E1 de la economía (`docs/diseno/economia.md` §15, P900–P915; ADR 0076): lo justo, el margen, el semáforo y el redondeo por confianza. Todo equilibrio; solo lectura (no cambia la partida) | `parametro` (lista `LARDER_PARAMETERS` del validador), `meses` (uno: `meses_invierno_lena`, meses 1–12) y `escalon` (tres: `mas_llevadero`, `realista`, `sin_ayudas`; `dos_cifras` y `una_cifra` (confianza 0–101, de mayor a menor), `ancho`, `bajo` y `ancho_bajo`) |
| `silvestres.json` | `alimento_silvestre` | Alimentos silvestres que recoge un castro de la Edad del Hierro (`04-hierro-castreno/caza-pesca-recoleccion-y-fauna.md` §4). La certeza se refiere a que se recolectara como alimento; los que no tienen restos entran como reconstrucción (ADR 0009) | `nombre`, `cientifico` (opcional), `tipo` (`fruto_seco`, `fruto`, `verdura`, `seta` o `miel`), `meses` (1 = enero … 12 = diciembre), `restos_en_castros` (`true` o `false`; `false` solo con certeza `reconstruccion`), `kcal_100g` (opcional, solo con fuente), `epocas` |
| `yacimientos.json` | `yacimiento` | Yacimientos documentados que el juego coloca en el mapa: Castrolandín, Alto do Castro y los castros de Cuntis (`docs/historia/castros/`). La certeza del registro se refiere a la existencia y la posición; cada fase lleva la suya | `nombre`, `otros_nombres` (opcional), `municipio`, `utm` (`x` e `y` en metros, `huso` 29 o 30, `datum`: `ETRS89`, `ED50` o `sin_declarar`), `altitud_m` (opcional), `croa_m` (opcional, `[largo, ancho]`), `fases` (opcional: `desde` y `hasta` en años astronómicos, `certeza` y `nota`, en orden cronológico; sin fases, el yacimiento está sin fechar) |

Las épocas van ordenadas por `desde` y pueden solaparse a propósito (las transiciones son graduales). Cualquier registro puede llevar `documento`: la ruta del documento de `docs/historia/` que lo explica; el validador comprueba que existe. El núcleo carga las épocas con `galsim::load_epochs()`, los nombres con `galsim::load_names()`, cultivos, ganado y calendario juntos con `galsim::load_farming()`, el ciclo de vida del ganado con `galsim::load_life_history()`, la economía con `galsim::load_economy()`, la agenda con `galsim::load_agenda()` (necesita el calendario de `load_farming()`), las habilidades con `galsim::load_skills()` (necesita la agenda), los alimentos silvestres con `galsim::load_wild_foods()` y los yacimientos con `galsim::load_sites()`.

## Validación

```bash
python3 tools/validar_datos.py
```

La integración continua (CI) lo ejecuta en cada cambio y falla si algún dato no tiene certeza o cita una fuente que no existe.
