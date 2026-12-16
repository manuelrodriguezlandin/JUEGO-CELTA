# 0043 · Construcción, etapa 1, en el núcleo

- **Tipo:** técnica (aplica el contrato de diseño `docs/diseno/construccion-contrato.md`, P306–P320)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/construccion-etapa1` hasta que Breogán la integre tras la QA)
- **Relacionadas:** 0026 (agenda), 0028 (asamblea), 0031 (comida), 0037 (habilidades), 0041 (presupuesto por sistema)

## Contexto

El contrato de la etapa 1 pide la cabaña perecedera de postes, varas y barro con sus 13 tareas, el abrigo provisional, la reparación de la cubierta y el envejecimiento, dónde duerme cada casa, la ayuda de los parientes y la norma 100 («¿techo o campo primero?») ejecutada con su coste en la siembra; con órdenes 400–403, sucesos nuevos, guardar y cargar, y la herramienta de criterios K1–K11.

## Decisión

1. **Datos:** `data/construccion.json` (esquema `construccion`), con su cargador `load_construction` / `construction_from_json` (`construction.hpp`, `construction_data.cpp`) y sus reglas en `tools/validar_datos.py` (`check_construction`, con la tabla gemela `CONSTRUCTION_PARAMETERS`). Códigos densos desde 1 en orden de archivo, solo se añaden. `data/fuentes.json` gana `martin_seijo_2008` (sin verificar) y `decision_ronda_4_fundacion` (decisión del director, no fuente histórica).
2. **Meses:** en los datos, **1–12** (como `actividades.json` y `calendario.json`); en el núcleo, máscaras con **0 = enero** (como `month_of()`). El contrato usaba 1–12 en el texto; el núcleo no cambia de convención.
3. **`ConstructionSystem`** (`construction.cpp`), registrado en todo castro detrás de las habilidades, **apagado**; la fundación lo enciende en el castro del jugador (`FoundingOptions::construction`, en `galsim` solo con `--agenda`; `CastroOptions::construction` apagado). Sin estado no entra en la huella y una partida guardada sin él carga (patrón de 0026). Registro de obras con ids densos que no se reutilizan (las cerradas se conservan). El día va en el orden de la cabecera de `construction.hpp`: dueños y herederos, viviendas, trabajo por franjas, calidad, envejecimiento y temporales, dónde duerme cada casa, franjas de campo antes de las siembras.
4. **Quién lee a quién (P311, P315, P318), sin que nadie escriba en otro sistema:**
   - La **agenda** lee `plan_view()` del estado al empezar el día (= el del día anterior); las variantes de `construir` llevan una `condicion` (`obra_casa`, `obra_reparacion`, `obra`, además de `castro_nuevo`). Sin construcción encendida, `obra_casa` se porta como `castro_nuevo` y las otras como siempre, así que **los mundos sin construcción conservan sus huellas**.
   - La **norma 100** la aplica la agenda: tras elegir una franja libre reasignable, con su propio flujo (propósito 3, persona, día) la manda a la cabaña con probabilidad `norm_pct`, solo si la casa tiene cabaña a la que ir; guarda de qué actividad la movió (`moved_from`, derivado, no se guarda).
   - La construcción cuenta, por persona, las franjas de campo y las movidas en los `ventana_siembra_dias` antes de cada siembra de primavera; la **comida** siembra `× (1 − siembra_coste_norma × L)` con `field_share_lost()`.
   - La **asamblea** toma `sin_techo` de `roofless()` donde la construcción está encendida.
   - `task_of(persona, franja)` da el lugar real de cada franja (P311); el plan de la agenda sigue diciendo «croa».
5. **Sin votación, la norma 100 que rige es la opción por defecto** de la propuesta (la «a», 100 %, hasta tener techo), como hace la comida con sus normas. La orden de prueba `kTestBuildNorm` la fuerza sin votar (criterios y pruebas).
6. **Ayuda de parientes:** el parentesco se mide entre **las cabezas de casa** (`kinship` ≤ `ayuda_parentesco_max`), con una caché derivada; no persona a persona.
7. **Órdenes 400–403** al final de `order_kind` (`is_build`), con las reglas de aceptación del contrato §6; la negativa de la casa va como suceso `kWorkDeclined` con su razón. **Sucesos 18–24** al final de `event_kinds.hpp` (los cinco del contrato, `kWorkDeclined` y uno nuevo, `kWorkCondition`: la cubierta gotea, se queda sin cubierta o los postes se tuercen, para la crónica).
8. **Guardar y cargar:** bloque propio con huella de los datos (`fingerprint`); valida rangos e ids al cargar; casos nuevos en `test_robustness.cpp` (bloque corrompido al azar y `construccion.json` corrompido).
9. **Herramienta `galsim_build_criteria`** (`--semillas 200 --largas 20 --anios 50 --comprobar`, `--detalle SEMILLA`) y **`galsim_bench --fundacion --sin-obras`** para medir lo que añade.
10. **Huella de oro de la fundación:** cambia a propósito a `0xFA444688D7078B11`; sin construcción sigue la de 0037 (`0x5B26BCECD43FA54E`, comprobada en `test_construction.cpp` y en K9).

## Cambios respecto al contrato

- «Labrar (5)» de la tarea de postes y puerta: no existe esa habilidad en `habilidades.json`; se usa **madera / mangos_utiles**.
- Las herramientas (13 registros) van con certeza `equilibrio` y la nota «pendiente de fuente, Iria».
- K5 se mide en dos líneas: **K5a** (abrir una segunda cabaña, menores en la obra, obra que avanza sin nadie) y **K5b** (casa con dos cabañas a medias porque **dos casas provisionales se juntaron**: una boda, un huérfano acogido). La segunda no es un fallo de la regla de abrir, sino algo que el contrato no dice; está en «Pendiente».
- K6a cuenta como «cubierta rehecha» la cubierta entera repuesta por reparaciones (media cubierta cuenta media); las cabañas nuevas por postes torcidos se dan aparte.

## Resultados (nube, release; 200 semillas el año 1 con la norma «a» y con «c»; 20 semillas × 50 años)

| N.º | Objetivo | Medido | |
|---|---|---|---|
| K1 | ≥ 90 % bajo techo a 31-X | 97,4 % (la peor partida, 71,4 %) | OK |
| K2 | día mediano 15-IV a 30-VI | 3 de mayo (0,9 % sin techo propio en el año 1) | OK |
| K3 | 600–1 100 h por cabaña | 877 h (751 cabañas empezadas en partida); las de la fundación, escaladas, 770 h | OK |
| K4 | área −5 a −20 %; hambre ≤ +1/100 | −19,9 %; +0,5 por 100 partidas | OK (al borde) |
| K5a | 0 casos | 0, 0, 0 | OK |
| K5b | 0 casos | 1 211 casas-día | **NO** |
| K5 | franjas perdidas < 2 % | 1,11 % | OK |
| K6a | 8–20 años | 10,8 años (una cabaña nueva cada 14,5 años de vivienda) | OK |
| K6b | < 5 % | 0,2 % | OK |
| K7 | ≥ 50 % feb–abr | 98,2 % | OK |
| K8 | ≥ 70 % | 96,3 % | OK |
| K9 | huellas | iguales; sin construcción, huella de 0037 | OK |
| K10 | < 10 % | 7,6 % del día (año 1); 66 ns por persona-día en 10 años, 103 ns en 50 años | OK |
| K11 | enlaces | 0 fallos en 47 488 comprobaciones; norma: 13 981 franjas movidas con «a», 0 con «c» | OK |

## Presupuesto (0041)

| Sistema | Presupuesto por persona-día | Hoy (fundación, 50 años) |
|---|---|---|
| construcción | ≤ 150 ns | 103 (66 a 10 años) |

La agenda casi no cambia (740 ns por persona-día con construcción, 730 sin ella). El coste crece con los años porque el registro guarda las obras cerradas y varios bucles las recorren todas: el siguiente paso, si hace falta, es una lista de obras vivas (derivada, sin tocar la partida guardada).

## Pendiente

- **Roi:** qué hace una casa con dos cabañas a medias tras juntarse con otra (K5b): (a) la menos avanzada pasa a la casa pariente más cercana sin cabaña, (b) se queda parada para cuando la casa se separe (hoy), (c) se deja tras N días.
- **Roi:** K4 sale al borde (−19,9 %): si se quiere más margen, `siembra_coste_norma` 0,5 → 0,45.
- **Iria:** fuente para las herramientas y para la vida de cubierta y postes.
- Los solares son 28 (los de la croa de Castrolandín); un castro grande con construcción encendida se quedaría sin sitio: la etapa del mapa tendrá que generarlos.
- Etapa 1b (obra común, norma 110) sin empezar.

## Consecuencias

- La partida de la fundación cambia (las casas construyen de verdad y la norma 100 siembra menos), así que la huella de oro cambia; los mundos sin construcción no.
- `galsim_texto` gana `obras`, `obra N`, `sugerir-obra`, `prioridad`, `dirige`, `pausar`, `seguir-obra` y `dejar`, y el parte de estación dice dónde duerme cada casa y cómo está su casa.
