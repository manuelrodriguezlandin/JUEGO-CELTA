# 0031 · Comida mínima del primer año (H1.5)

- **Tipo:** técnica (aplica el diseño de `docs/diseno/un-ano-en-castrolandin.md` §3.7 y §3.7.1 y las provisionales de Roi P105–P113; los huecos de detalle, como provisionales P115–P124)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/comida-minima` hasta que Breogán la integre)

## Contexto

La asamblea ya votaba normas de comida (ADR 0028) que no hacían nada (P92), y sus razones usaban un sustituto fijo de «poca comida» (P91). El diseño pide una comida mínima: reserva por casa en kilocalorías y simiente por cultivo, consumo por unidades de consumo, cosecha al final de la trilla según el tiempo del año, pérdidas de almacén, ración, contador de hambre con efecto en el trabajo y en la mortalidad de los más frágiles, normas de la asamblea con efecto y el estado de la comida en el parte en semanas, nunca en kilos.

## Decisión

1. **Sistema `FoodSystem`** (`sim/include/galsim/food.hpp`, `sim/src/food.cpp`), registrado en todo castro detrás de la asamblea y **encendido solo en el castro del jugador** (la fundación lo enciende el día de la salida; `FoundingOptions::food`, por defecto sí; `CastroOptions::food`, por defecto no). Sin castro con comida no tiene estado: las huellas de los castros sin comida no cambian.
2. **Datos** en `data/comida.json` (esquema `comida`: unidades de consumo por edad y sexo, embarazo y lactancia, existencias iniciales, superficies, fechas del año agrícola, escalones del hambre, ración, banquetes, leche y carne por especie) y `data/clima.json` (esquema `clima`: cadena de otoños húmedos, probabilidades de los ocho sucesos del tiempo, respuesta de cada cultivo a cada suceso, umbrales del tipo de año). Cargador `load_food(dir)` (lee también `economia.json`) con tablas de parámetros gemelas de `validar_datos.py` (`FOOD_PARAMETERS`, `CLIMATE_PARAMETERS`). Fuentes nuevas: `fernandez_cortizo_2016`, `vilatte_ruiz_2008`.
3. **Tenencias por persona, casa por día.** Cada persona lleva su parte de comida, bellota, reserva, simiente, campo sembrado y cabezas de ganado. Cada día se juntan las de la casa provisional (las de `provisional_households`, la misma definición que agenda y asamblea), la casa come, pierde y cosecha, y el total se reparte de nuevo por unidades de consumo con división entera exacta (el resto, al primero). Así una boda o una mudanza se llevan su parte sin que haga falta un registro de casas estable (P120). Muerte o mudanza: la parte pasa al heredero vivo en el castro (última pareja, madre, padre, un hijo, un hermano); si no hay, sale de la cuenta (`departed`).
4. **Cuenta del castro** (`FoodLedger`): todo lo que entra y sale en kcal enteras; la herramienta comprueba cada día que cuadra exactamente con la suma de las casas (C9). Kilocalorías y gramos en `int64`; multiplicar por un `Fixed` con `mul()`, que parte entero y fracción para no desbordar.
5. **Tiempo del año** (1 de octubre): otoño húmedo o normal por cadena de Markov (primer año, distribución estacionaria), sucesos por probabilidad, cosecha conjunta ponderada por la mezcla de siembra por defecto y tipo de año según P105. Los sucesos se anotan en el registro el día que pasan (`kWeather`). Opción de pruebas para forzar el tipo de año (`FoundingOptions::forced_first_year`, muestreo por rechazo con su flujo) y los sucesos.
6. **Hambre** (P106 revisada por Iria, P107): contador por persona, +1 si come menos del 80 % de su necesidad y −1 si no; trabajo ×0,9, ×0,75 y hambre larga a los 7, 21 y 42 días. Con hambre larga, la mortalidad de fondo de cada persona se multiplica por 1 + k × el peso de su edad (registros `peso_hambre` de `comida.json`: 0 años 0,66; 1–4 1,52; 5–14 0,76; 15–49 0,76; 50–64 1,14; 65+ 1,42, `crisis-demograficas.md` §2.4), como probabilidad diaria extra = riesgo anual × k × peso / 365, y se muere con `DemographySystem::kill(world, id, death_cause::kHunger)` (causa nueva 3). **k = 1,6**, ajustado con 500 pares: año malo +35,9 % de muertes (C3a, 30–150), escasez +13,1 % (C3c, 0–15), 75 % del exceso en menores de 5 y mayores de 60 (C3b). La ventana de k es estrecha (≈ 1,5–1,8): el exceso de la escasez es siempre ≈ 0,37 del del año malo, así que +30 % en el malo y +15 % en la escasez casi se tocan. La ración corta (80 %) no es hambre pero rinde ×0,9.
7. **Normas de la asamblea con efecto:** 101 (siembra de primavera), 102 (ración), 104 (esfuerzo en la siega), 106 (qué se guarda), 107 (siembra de invierno), 108 (bellota), 109 (ganado), 112 (banquete del solsticio). Una norma rige un año desde su día; sin norma, lo que harían sin ti (la opción por defecto del catálogo). `FoodSystem::executes(kind)` lo dice al texto, que ya no les pone la marca de P92. Orden de pruebas `kTestFoodNorm` (solo con `submit_test_order`) para forzar una norma sin votarla.
8. **La asamblea lee la comida real** (cierra P91 en lo de comida y ganado): `poca_comida = clamp((16 − semanas) / 8)` y `ganado = clamp(0,5 × cabezas / media)`, con los tres valores en `asamblea.json`.
9. **Texto:** el parte dice el tiempo, la cosecha por grupos de cultivo, la ración, la escasez, la simiente comida, la ayuda entre casas y los banquetes; la vista de casas da la comida en horquillas de semanas («para unas 6–8 semanas»), nunca en kilos.
10. **Rendimiento (ADR 0029):** el sistema recorre solo a los vivos del castro del jugador una vez al día (casas provisionales); la mortalidad de hambre solo mira a las personas con hambre larga. Las muertes y mudanzas se leen del registro del día (`between(hoy, hoy)`), no recorriendo a todos.
11. **Partidas guardadas:** bloque propio con cuenta, tiempo, partes por persona y normas forzadas; la carga acota cada cifra (cuentas < 2^58, cantidades < 10^15, cabezas < 2^52, ración 0–100) para que un archivo corrupto no desborde. El formato sigue en 6.
12. **Variedad de la asamblea (C8, P111):** `galsim_assembly_criteria` la cuenta ya en `--comprobar` con el umbral de cierre (la mitad de las opciones como mucho) y dice si se llega al objetivo de P97 (1 de cada 3). Con la comida real salen **15 de 28** fijas: no cumple por una. Las fijas son casi todas ajenas a la comida (obra ×3, techo ×2, roturar, siembras ×6, esfuerzo c, yunta); mover la escala de «poca comida» no las baja (16/16: 18; 20/16: 16; 24/20: 15). Es equilibrio de la asamblea, de Roi.
13. **Herramienta `galsim_food_criteria`** (`sim/apps/food_criteria/`): mide C1–C7 y C9 de §3.7.1 con `--semillas`, `--pares`, `--solo`, `--tipo`, `--detalle` y `--comprobar`. C8 lo mide `galsim_assembly_criteria`.

## Arreglo de paso

`NamingSystem::load` no reiniciaba sus índices derivados (hermanos y cohorte): cargar una partida en un mundo que ya había corrido conservaba los del mundo anterior y los nombres (y la huella) se separaban a los ~250 días. Se reinician al cargar; prueba nueva en `test_food.cpp`.

## Fuera de esta etapa

Horas de trabajo que dependan del hambre (C4 se mide hoy con el factor de trabajo), ánimo (C5c), dilema 2 y lote de grano húmedo (C6b, P108), caza, pesca y marisqueo por horas, cansancio. Leche y carne entran de forma agregada por especie.

## Huellas

- Castro de oro (sin comida): no cambia.
- Fundación de oro: cambia (ahora con comida y su tiempo); `test_golden.cpp` actualizado a propósito.
