# 0033 · Guardar y cargar la partida desde el prototipo en texto (etapa 4)

- **Tipo:** técnica (cierra la fila 7 del listón de `ESTADO.md`; los huecos de detalle, como provisionales P160–P163)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/texto-v0-etapa4` hasta que Breogán la integre)

## Contexto

El núcleo ya sabe guardar y cargar el mundo (`World::save`/`World::load`, binario versionado, formato 6), pero `galsim_texto` no lo usaba (ADR 0027, «Qué no entra»). El criterio 7.1.2 de `un-ano-en-castrolandin.md` pide que guardar → cargar → continuar dé lo mismo. Ni el diseño ni el ADR 0027 dicen cómo se llaman las órdenes ni dónde se guarda: va como provisional.

## Decisión

1. **Órdenes `guardar [nombre]` y `cargar [nombre]`** dentro del juego, y **`galsim_texto --cargar archivo`** al arrancar (se combina con `--guion`; no con `--repetir`, que siempre parte de la fundación). La semilla y los tamaños salen del archivo; las opciones de la línea de comandos que los fijan se ignoran.
2. **Archivo = la partida guardada del núcleo dentro de un sobre pequeño** (`TextGame::save`/`load`): `"GTXT"`, versión del sobre (1), lo que solo sabe el texto (semilla pedida, año de la fundación, tamaños de Alto y del grupo, años de historia, intentos, castro madre y castro del jugador, día de la llegada), los bytes de `World::save` tal cual y una suma de control FNV-1a de 64 bits al final. No hay otro formato del mundo: el sobre solo lleva lo que el núcleo no sabe.
3. **Lo que no se guarda dos veces se reconstruye:** las órdenes dadas salen de la cola de órdenes del mundo (que ya guarda el día de envío), así que el archivo de órdenes (`--grabar`) sigue completo tras cargar y la partida se puede repetir con `--repetir`. El parte se reanuda desde el día guardado (lo anterior ya se contó). La tabla «Hoy en Castrolandín» sale entera en el primer parte tras cargar.
4. **Carga en dos pasos:** mundo vacío con `setup_castro(mundo, 0, datos)` (como dice `scenario.hpp`) y `World::load`. Dentro del juego, si algo falla, la partida de antes sigue intacta.
5. **Mensajes al jugador:** «no existe el archivo», «no es una partida guardada de Castrolandín», «es de otra versión del juego» (del sobre o del mundo, con los formatos que lee esta versión), «el archivo está dañado (no cuadra su suma de control)» y «está dañado o se guardó con otros datos del juego (data/)» cuando el núcleo lo rechaza. Además se comprueba que los castros del sobre existen, que el del jugador es el de la asamblea y que la partida no pasa de 1000 años (como `--dias`).
6. **Escritura segura:** se escribe en `nombre.tmp` y se renombra; un fallo no estropea una partida guardada anterior.

## Pruebas

- `texto_guardar` (ctest): `un_ano.txt` de corrido frente a jugarlo hasta la línea «# Mitad del año» (víspera del otoño, con una propuesta en cola), `guardar mitad`, salir, `galsim_texto --cargar mitad.partida` con el resto del guion: misma huella, mismos días y el mismo archivo de órdenes. También rechaza un archivo que no es partida y uno que no existe, con código de salida distinto de 0.
- `test_text_game.cpp`: lo mismo en memoria (y guardar lo cargado da los mismos bytes), cada mensaje de error, `guardar`/`cargar` por archivo dentro del juego.
- `test_robustness.cpp`: 60 mutaciones del archivo; todas las rechaza la suma de control y, con la suma rehecha, se rechazan o la partida sigue jugando.

## Consecuencias

- Una partida guardada solo carga con los mismos sistemas y datos compatibles; si cambian los datos de forma que el núcleo no lo detecta (no lleva la huella de cada archivo, solo la de los nombres), carga y sigue con los datos nuevos. Si hace falta, se añadirá la huella de `data/` al sobre.
- El núcleo acepta en `World::load` un `days_elapsed` absurdo (un bit alto cambiado en la prueba de robustez daba 8 500 millones de días y el parte del texto se quedaba recorriendo asambleas); el sobre lo acota con los 1000 años. Gravedad baja para el núcleo (no falla, solo tarda), anotado para la revisión.

## Ampliación (DU12a, 2026-12-25): cargar enseña el día guardado como de corrido

Uxía encontró en DU12a (`docs/qa/du12-cinco-cosas-raras.md`, puntos 1–4 de lo que falla al cargar) que una partida cargada no decía lo mismo que de corrido el día en que se guardó: sin Novedades («Sin novedades.», y `novedades` vacío), la concordia «buena» en vez de «tensa (…)», `obras` sin el porqué de la obra parada («falta gente.» a secas) y `--cargar du12` sin `.partida` no lo encontraba.

- **Causa.** Lo que el texto lee entre dos días es derivado del último día procesado y el núcleo no lo guarda (no entra en la huella y el día siguiente lo rehace antes de que nadie lo lea): los grupos de la comida (`FoodSystem::processed_`, de donde salen `cover_today` y la concordia), el día de la construcción (`worked_day_`, las tareas, el montón tomado y el corto, de donde sale `stall_reason`) y la zona y el sitio de cada persona y franja (`ZonesSystem::worked_`, `slot_site_`, el «hoy:» de `zonas` y `site_of_slot`). Y el parte de la carga solo contaba el último día, con la tabla «Hoy» entera.
- **Decisión.** No se toca `World::save` ni la huella: como la memoria de la despensa (versión 5), lo derivado del día va al **sobre, versión 7** (`TextGame::kSaveVersion` = 7; la 6 es la de colocar, P1487): tres bloques con tamaño (`FoodSystem::save_day`/`load_day`, `ConstructionSystem::save_day`/`load_day`, `ZonesSystem::save_day`/`load_day`, en `sim/src/day_memory.cpp`; cada `load_day` comprueba que todo cabe en el mundo cargado y, si no, el sobre se rechaza como dañado), el primer día de las Novedades del último parte (`report_from_`) y la tabla con la que comparó «Hoy» (`report_shown_before_`). Al cargar, el parte se escribe otra vez desde ese día: el mismo parte, byte a byte. Esto sustituye a lo dicho en el punto 3 («el parte se reanuda desde el día guardado; la tabla sale entera»), que sigue valiendo para un sobre de las versiones 1–6, que cargan igual que antes.
- **El nombre.** `--cargar du12` y `cargar du12` aceptan el nombre con o sin `.partida` (`load_file`: primero el nombre tal cual y, si no existe, con `.partida`; dentro del juego, primero `du12.partida`, que es lo que escribió `guardar du12`).
- **Pruebas.** `texto_guardar_du12` (`texto_guardar_igual.cmake`, guion `sim/tests/guiones/du12_cargar.txt`): la partida de Uxía de corrido con `guardar seguida` en «# Guardar aquí» (día 359) frente a `--cargar seguida` y el resto del guion; el parte, la cabecera, `novedades`, `obras`, `zonas`, `despensa`, `gente`, `hoy` y cinco días más salen idénticos, con la misma huella final. «Se ve» `cargar_du12`. En `test_robustness.cpp`, 120 mutaciones de esa parte del sobre (se rechazan o la partida sigue). La huella de todas las partidas no cambia.
- **Lo que queda.** Los derivados del día que hoy no lee ninguna pantalla entre días (p. ej. `site_days_` de las zonas, que lee el monte dentro del mismo día) siguen sin guardarse; un dato derivado nuevo que lea una pantalla entre días va a su `save_day` (o a uno nuevo) y se comprueba con `texto_guardar_du12`.
