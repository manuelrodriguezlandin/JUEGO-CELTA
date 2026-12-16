# 0047 · Necesidades por persona, etapa A1, en el núcleo

- **Tipo:** técnica (aplica la parte A del contrato `docs/diseno/necesidades-y-persona-contrato.md`, P370–P383)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/necesidades` hasta que Breogán la integre tras la QA)
- **Relacionadas:** 0046 (decisión del director: la persona que llevas come, duerme, se cansa y pasa frío como cualquiera; en la rama `claude/vigilant-euler-9wrezh`), 0026 (agenda), 0031 (comida), 0041 (presupuestos), 0043 (construcción)

## Contexto

El director decidió (0046) que la persona llevada tenga necesidades como cualquier otra. Roi escribió el contrato (revisado por Iria, con sus correcciones: `correccion_epoca` −0,2 °C, lecho de helecho o brezo el primer año, brasas cubiertas en la cabaña y fuego vivo en el abrigo). Esta etapa (A1) mete en el núcleo el descanso y el frío de la noche de cada persona, la comida por persona y sus efectos; el modo persona del texto (B1) va aparte.

## Decisión

1. **Datos:** `data/necesidades.json` (esquema `necesidades`): 31 parámetros con nombre (tabla `kNeedsParameters` en `needs.cpp` y su gemela `NEEDS_PARAMETERS` en `tools/validar_datos.py`), una `dureza` por actividad de `actividades.json` (por id; `descansar` vale 0), seis sitios de `dormir` con ids fijos (los cinco de la construcción y `al_raso`) y doce `temperatura` (enero y julio de Santiago comprobados en AEMET, `consenso`; el resto interpolado, `reconstruccion`). Fuente nueva en `fuentes.json`: `aemet_normales`. Cargador `load_needs` / `needs_from_json` (`needs.hpp`).
2. **`NeedsSystem`** (`needs.cpp`), registrado en todo castro **detrás de la construcción** (el último del día) y **apagado**; la fundación lo enciende en el castro del jugador (`FoundingOptions::needs`; en `galsim`, con `--agenda`; `CastroOptions::needs` apagado). Sin estado no entra en la huella y su bloque guardado es un byte (patrón de 0026). Por persona (índice `id − 1`): descanso de la mañana siguiente y de la tarde, calidad del sueño, frío de anoche en grados enteros, `noches_frio`, `dias_agotada`, `ate_pct` de ayer y el sitio donde durmió. No sortea nada: todo es cuenta con `Fixed`.
3. **El día:** cada franja de la agenda de hoy cuesta minutos/60 × dureza × `coste_hora` (mitad a los menores de 12); `descansar` de día recupera `0,04 × horas × (100 − nivel)`; las horas de más de la norma 104 cuestan con dureza 1 a quien siega (P383) y el camino del castro viejo, sus 30 min con dureza 0,8. La noche: media del mes − 4,5 − 0,2 (− 4 °C en los 10 días de la ola de frío B del tiempo de la comida) + abrigo del sitio + ropa + lecho; frío = máx(0, 16 − lo que siente); calidad = máx(`frio_calidad_min`, calidad del sitio × (1 − 0,05 × frío)); mañana = tarde + 0,5 × calidad × (100 − tarde). El sitio sale de la vivienda de la construcción; sin construcción en el castro, todos en cabaña acabada.
4. **Quién lee a quién, sin escribir en otros (P318):** todos leen el estado que dejó la noche anterior y la agenda de hoy.
   - **Construcción:** horas × `work_factor(mundo, persona, franja)` (1 · 0,9 · 0,75 · 0,5 según el nivel al **empezar la franja**) y la calidad con 1 o 2 niveles menos (`quality_penalty`).
   - **Comida:** en la siega con lluvia, el factor de cada adulto × el de su descanso de **la mañana** (la cosecha es de un día).
   - **Agenda:** con menos de 35 al empezar el día, el peso de `descansar` en la elección libre × 3; con menos de 15, solo sus tareas fijas y descanso (P380).
   - `accident_risk` existe como gancho y no lo usa nadie (P381).
5. **Comida por persona (P372–P374), dentro de `FoodSystem`:** cada miembro come una parte `e` (almuerzo `parte_almuerzo` si durmió donde su casa; cena el resto si la velada es en un lugar `near_home`). La casa come `necesidad de los que comen × ración`; el hambre de cada uno se decide con su ración propia (`ración × e`), y lo que no come se queda en la casa (la cuenta baja sola en `eaten`). Con todos en las dos comidas, la cuenta es idéntica bit a bit a la de antes. `ate_pct(id)` es derivado y no se guarda. En A1 nadie puede faltar a una comida (no hay órdenes 601/602 todavía): queda listo para B1.
6. **Sitio para la decisión 0048 del director** (mojarse y enfermar; las reglas las cierran Roi e Iria): el bloque guardado lleva una versión (`needs_code::kBlockVersion`, 1) tras el byte de encendido, y cada persona guarda ya `wet_minutes`, `health` (sano o enfermo) y `health_days`, siempre a 0 en A1 pero en la huella y en la partida, para no cambiar el formato otra vez. Las horas mojado no se calculan aún: no hay lluvia del día (el tiempo es por año, `YearWeather`). La parte C del contrato (§22–§35, A2a, pendiente de Iria) pide más campos (`wet_excess_min`, `wet_days`, el catarro y el mal de pecho con sus días, la inmunidad, la causa y `weather_mood`): entrarán subiendo `kBlockVersion` a 2, y el cargador seguirá aceptando la versión 1 con esos campos a 0.
7. **Suceso nuevo** `kExhaustion` (26) al cruzar por debajo de 15; el parte del texto lo cuenta. En `gente` y `agenda` el texto añade solo lo notable (muy cansada, agotada, hambrienta, mucho frío) y el parte una línea si una casa duerme con mucho frío (P382).
8. **Herramienta `galsim_needs_criteria`** (`--semillas 20 --anios 2 --comprobar`, 4 s en release): mide con un `SystemObserver` justo antes y después de las necesidades (solo lee). **`galsim_bench`**: `--sin-necesidades` con `--fundacion`, y `--sistemas` con `--castro` las enciende.
9. **Huella de oro de la fundación:** cambia a propósito a `0xA92DBCF74804E1A1`; sin necesidades sigue `0x53FEBD2F79C6C133` (0043), comprobado en `test_needs.cpp` y en N11. Las pruebas que fijan huellas antiguas (agenda, habilidades, construcción, robustez) apagan también las necesidades.

## Cifras (20 semillas, 2 años, el primero normal; release)

| | Objetivo | Medido |
|---|---|---|
| N1 bajo 15 fuera de la siega | ≤ 0,5 % | 0,00 % |
| N2 bajo 30 | ≤ 2 % | 0,30 % |
| N3 julio y agosto | 40–60 y ≥ 8 bajo el año | 53,1 frente a 64,6 |
| N4 septiembre | ≥ 60 | 64,3 |
| N5 norma 104 a 12 h | ≥ 30 y ≥ 60 a los 3 días | 41,1 y 81,7 |
| N6 abrigo frente a cabaña en noviembre | ≥ 5 puntos | −9,8 (58,1 frente a 68,0) |
| N7 la comida por persona no cambia nada | huella igual | 20 de 20 |
| N8 casas bajo techo y horas de cabaña | ±2 puntos, ±5 % | 98,1 % = 98,1 %; +1,3 % |
| N9 factor medio | ≥ 0,99 | 0,9991 |
| N10 dos días seguidos bajo 15 | 0 | 0, también con la norma 104 a 12 h desde P409 (antes, 3 casos) |
| N11 determinismo, guardar y cargar, huella sin necesidades | siempre | sí |
| N12 coste | ≤ 100 ns | 84 ns por persona con necesidades; 36 por persona viva (`--perfil`) |

## Lo que no se pudo programar tal cual (para Roi)

_Roi lo decidió como provisional: P408 (N7 se mide aislando a la comida, con el factor por franja), P409 (quien acabó ayer por debajo de 15 siega su jornada normal, sin las horas de más de la norma 104; aplicado en `NeedsSystem::on_day` y probado en `test_needs.cpp`) y P410 (el suelo de calidad se queda en la calidad final)._

1. **N7 literal («huella de la comida idéntica con y sin necesidades») choca con P379.** El factor va por el nivel al empezar **la franja**: por la tarde, en torno al 1 % de las franjas de trabajo empieza por debajo de 50 (factor 0,9; factor medio 0,9991). Eso cambia unas horas de obra, la obra cambia la agenda de días después (variantes con obra) y la agenda cambia las franjas de campo que cuenta la norma 100, así que la huella de la comida acaba distinta en 13 de 20 semillas. Lo que sí se cumple, y lo que el contrato quiere proteger, es que **la comida por persona no cambia nada**: con las necesidades encendidas, la comida leyéndolas o no da la misma huella en 20 de 20 (así se mide N7). Si Roi quiere la huella idéntica de punta a punta, la salida es medir el factor al empezar el día (lo que dice el «medido» de §7.1), no por franja.
2. **N10 con la norma 104 al máximo:** quien siega 12 h todos los días puede acabar dos días seguidos bajo 15 (3 casos en 20 semillas), porque por la mañana ya ha recuperado (≈ 47) y la regla de la agenda (< 15 al empezar el día) no salta. ¿Debe la agenda o la norma respetar al agotado (por ejemplo, que no siegue horas de más quien acabó ayer bajo 15)?
3. **«Nunca menos de `frio_calidad_min`»** se aplica a la calidad final (sitio × factor del frío), no solo al factor del frío. Con las cifras de hoy solo cambia al raso con ola de frío (0,4 en vez de 0,6 × 0,3 = 0,18), que solo puede pasarle a la persona llevada (B1).

## Coste de clonar un mundo (para B1, §11 c)

Medido en la fundación (28 + 46 personas, 59 KB): `World::save` 0,19 ms, `World::load` sobre un mundo ya montado 0,30 ms (incluye su copia de seguridad) y un día 0,17 ms: **unos 0,65 ms por vista de franja**, dentro de los 2 ms de V10. Con 2 000 personas sería unas 30 veces más (≈ 20 ms por decisión): cabe en el texto y en Unreal a 15:1, en un hilo aparte. La técnica c es viable sin tocar el paso del núcleo.

## Consecuencias

- La gente que no llevas casi nunca se cansa de verdad (N9 0,9991): las cifras de la comida y de la obra apenas se mueven, como pide el contrato. Se nota en la siega (53 de media en julio y agosto), con la norma 104 y en los abrigos de invierno.
- La etapa A2a (tiempo del día, mojarse, catarro y mal de pecho) sube el bloque a la versión 2 y cambia la huella de oro: ver **0049**.
- B1 (modo persona en `galsim_texto`, órdenes 600–603, V1–V10) no está hecho; ver ESTADO.md.
