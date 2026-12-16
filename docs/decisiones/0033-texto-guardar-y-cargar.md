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
