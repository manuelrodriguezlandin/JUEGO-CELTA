# 0027 · Prototipo en texto v0, etapa 1: el armazón jugable

- **Tipo:** técnica
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/texto-v0` hasta que Breogán la integre)

## Contexto

La fila 7 de `ESTADO.md` pide el prototipo en texto v0 de «Un año en Castrolandín» (`docs/diseno/un-ano-en-castrolandin.md`): «se juega un año completo desde la línea de comandos; misma semilla y mismas órdenes ⇒ mismo resultado; demo con pasos para el director». Faltan casi todos los sistemas de H1.5 (casas, trabajo en horas, campos, tiempo, comida, asamblea), que son diseño de Roi y llegan por etapas. Esta primera etapa monta el armazón: un juego en texto que ya corre un año entero con las órdenes del jugador, y que las etapas siguientes solo tienen que llenar.

## Decisión

**Qué entra en la etapa 1** (y nada más):
1. **Un ejecutable aparte, `galsim_texto`** (`sim/apps/galsim_texto/`), no un modo de `galsim`: `galsim` es la herramienta por lotes de los informes y no debe cargar con un bucle de juego. La lógica está en una biblioteca pequeña (`galsim_text`, `text_game.hpp`) para que las pruebas la jueguen sin teclado.
   - Parte de la fundación de Castrolandín (`create_founding`, con la agenda encendida). Solo usa la API pública: `World::step_days` y `World::submit_order`; no monta sistemas.
   - Comandos en castellano y ASCII: `dia [N]`, `semana [N]`, `estacion` (hasta la víspera de la siguiente estación, porque las asambleas son el primer día de cada una), `parte`, `agenda [quién]`, `gente`, `ordenes`, `orden <tipo> [p0 p1 p2 p3] [sujeto=N] [en=N]`, `mis-ordenes`, `huella`, `fin`. Las líneas con `#` son comentarios.
   - Cada parte dice la fecha y la estación, la población de los dos castros (con las casas provisionales de la agenda), qué hace hoy la gente de Castrolandín por franja (resumen de la agenda) y los sucesos desde el parte anterior: nacimientos, muertes, parejas, mudanzas, la fundación y las órdenes aplicadas o rechazadas con su motivo.
2. **Los 17 tipos del contrato §4.1 en el núcleo** (`order_kind`): propuestas 100–112 y dilemas 200–203, con el significado de sujeto y parámetros del contrato. Más los motivos de rechazo del contrato (`kPostponed` 6, `kNoRoom` 7, `kClosed` 8) y uno nuevo, **`kNoSystemYet` (9)**: el mundo lo usa cuando nadie reclama una orden de un tipo diseñado (`order_kind::is_designed`). Así el jugador ve «todavía no se puede tratar: el sistema que la lleva aún no existe», distinto de un tipo desconocido (`kUnknownKind`). No se inventa ninguna mecánica: hoy solo `marca` (1) se aplica.
3. **Reproducible de verdad.** El día en que se da una orden (`submitted_day`) forma parte de la orden y de la huella, así que una partida jugada día a día solo se repite si cada orden se envía el mismo día. El guion de órdenes (ADR 0022) gana una clave opcional, **`"enviada"`** (día de envío, contado como `"dia"`; por defecto 0, el inicio, que es lo que hacían los guiones de antes), y el núcleo ofrece `play_order_script` (juega N días enviando cada orden en su día) y `format_order_script` (escribe un guion). `galsim --ordenes` usa ya `play_order_script`. `galsim_texto` graba sus órdenes tras cada una (`--grabar`, por defecto `ordenes-partida.json`) y `galsim_texto --repetir archivo --dias N` la repite.
4. **Entrada por guion:** `galsim_texto --guion archivo` (o `--guion -`, la entrada estándar) lee los mismos comandos que se teclean y los repite en pantalla, para que se lea como una partida jugada a mano.
5. **Pruebas:** `test_text_game.cpp` (una partida por comandos se repite desde sus órdenes con la misma huella, y no se repite si se envían todas al principio; el juego es determinista; los comandos erróneos se explican y no cambian nada), `test_orders.cpp` (motivos `kNoSystemYet` y `kUnknownKind`, `"enviada"`, ida y vuelta del guion, `play_order_script` igual que a mano) y la prueba de ctest **`texto_repeticion`** (`sim/tests/texto_repeticion.cmake`): juega un año con `sim/tests/guiones/un_ano.txt` y comprueba que `galsim_texto --repetir` y `galsim --agenda --ordenes` dan la misma huella. La prueba de robustez de guiones corruptos los juega con `play_order_script`.

**Sin cambio de huellas ni de formato:** no hay estado nuevo en el núcleo; las huellas de oro no cambian (una partida sin órdenes no toca nada nuevo), el formato de partida guardada sigue en 6 y la interfaz C no cambia (`GALSIM_API_VERSION` sigue en 1; los tipos son enteros).

## Motivo

- Un ejecutable aparte mantiene `galsim` como herramienta por lotes y deja al juego crecer (asambleas, dilemas, balance, primera persona) sin tocar los informes.
- `kNoSystemYet` separa «esto aún no está hecho» de «esto no existe», que es lo que el director necesita ver en la demo.
- Guardar el día de envío en el guion es más barato y más honesto que sacarlo de la huella: el guion es la entrada completa del jugador, y repetirla así sirve igual para Unreal y, un día, para el multijugador.

## Límites de la etapa 1

- No hay asambleas, dilemas, balance, casas de 0012, comida ni tiempo: el año pasa y la gente vive, pero las propuestas se rechazan todas con `kNoSystemYet`.
- No se pueden anular órdenes desde el juego: el guion no sabe representar una anulación (se añadirá con su día, `"anulada"`, si hace falta).
- No hay guardar y cargar desde el juego (el núcleo ya lo tiene; el criterio 7.1.2 de guardar en una parada pendiente es de la etapa en que haya paradas).
- La entrada de Windows está sin probar (la CI está parada): la consola se pone en UTF-8 al arrancar (`SetConsoleOutputCP`/`SetConsoleCP`) y los comandos son ASCII para no depender de ello.

## Alternativas descartadas

- **Un modo `--jugar` de `galsim`:** mezcla el bucle interactivo con la herramienta de los informes.
- **Quitar `submitted_day` de la huella:** las repeticiones cuadrarían, pero la huella dejaría de cubrir una parte de la entrada del jugador que sí se guarda en la partida.
- **Rechazar las órdenes de la asamblea en la interfaz, sin enviarlas:** el jugador no vería el camino completo (cola → día → motivo), y la etapa 2 tendría que rehacerlo.
