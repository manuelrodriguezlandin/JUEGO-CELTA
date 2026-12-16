# 0035 · Cierre de la comida: C8, la reserva de año malo y la fiesta de los primeros pastos

- **Tipo:** técnica (aplica el cierre de Roi, `un-ano-en-castrolandin.md` §3.7.1 y §3.6 bis, P148–P152; los huecos de detalle, como provisionales P164–P167)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/comida-cierre` hasta que Breogán la integre)

## Decisión

1. **C8 (P150):** las 14 filas de la tabla de §3.7.1 (15 opciones: siembra_invierno c y d van juntas) en `data/asamblea.json`, con las cifras de Roi. Nada más cambia.
2. **P151:** la casa no cuenta la reserva de año malo al decidir si se raciona sola (P115) ni para declarar la escasez del dilema 1; la sigue comiendo la última. El parte la enseña aparte: «De eso, apartado para un año malo: casa (unas 6–8 semanas)».
3. **P152:** con 106 b («lo justo») lo que sobra se queda en la comida de la casa, con sus pérdidas; una reserva ya apartada no se deshace. Era ya lo que hacía el código; queda escrito en el comentario.
4. **Fiesta de los primeros pastos (P148–P149):**
   - `data/actividades.json`: fiesta `primeros_pastos` el 20-3 (`reunirse` en la croa) con un campo nuevo y opcional, **`franjas`**, que da a una franja su propia actividad y lugar: la mañana es `pastorear` en `pasto_monte` para todos los que trabajan. No mantiene el turno de pastoreo (la mañana lo sustituye). Cargador (`Feast::slot_mask`, `slot_activity`, `slot_place`) y `validar_datos.py`: la actividad debe caber en esa franja y no pedir fuerza.
   - `data/comida.json`: `fecha_primeros_pastos` (03-20) y `comida_primeros_pastos_dias` (0,5). Se come solo si la casa come a ración plena ese día y no está en el dilema 1; si no, la fiesta se hace «con lo de cada día» (suceso `kFeast` con código nuevo `kFirstPasturesFeast` = 3 y valor 0, y el parte lo dice). La cuenta del castro lo apunta en `feasts`, así que C9 sigue exacto.
   - **El año 1 no gasta:** el día de la llegada es el de la salida (la comida se enciende ese día y su primer día procesado es el siguiente); además, la regla exige que la comida haya corrido algún día antes.
   - **Calendario sin tocar:** `calendario.json` va por meses, sin días; mover `pastos_bajos` al 20-3 no cabe sin cambiar el esquema. Como dice §3.6 bis, la salida del ganado la marca la fiesta (agenda y parte: «se saca el ganado a los pastos bajos; por la noche, comida juntos en la croa»).
5. **Matanza en una sola fecha, el 20-11:** la fiesta de la agenda pasa del 11-11 al 20-11, el día de `fecha_matanza` de la comida. Es coherencia de datos, no un dato histórico (Iria); se elige el 20 porque la comida ya está medida con él (C1–C9) y porque el 11-11 es San Martín, que la nota de la fiesta pide no evocar.
6. `galsim_assembly_criteria` ya no dice «sin comida (P91)» en la cabecera, y tiene `--desde N` (primera semilla) para medir otra tanda.

## Medidas (release, nube)

- `galsim_assembly_criteria --semillas 200 --comprobar` (código 0), tres tandas: semillas 1000–1199, **6 de 28 fijas**; sale tal cual 46,3 %, de alguna forma 88,2 %, se aplaza o no sale 11,8 %. Semillas 2000–2199: 8 de 28; 43,8 / 88,0 / 12,0 %. Semillas 3000–3199: 7 de 28; 44,6 / 88,1 / 11,9 %. Las tres cumplen el cierre (≤ 14) y el objetivo de P97 (≤ 9); «se aplaza o no sale» se queda en 11,8–12,0 %, unos 4 puntos por encima del suelo del 8 %. Las fijas que se repiten: guardar a y c, roturar a, siembra_invierno a, siembra_primavera d y techo b (las explicadas por Roi); según la tanda se suman ayuda_siega a y racion c.
- `galsim_food_criteria --comprobar` (código 0, 2 min 29 s): todo dentro. C1b 16,4 semanas; C2b 76,5 %; C3a +35,9 %, C3c +13,6 %; C7 entre la opción más prudente y la más gastadora, 9,1 semanas.
- **C7 de la reserva de año malo sigue casi plana (+0,01 semanas)**, aunque P151 está aplicada: la reserva se aparta en la trilla (31-7), cuando ya pasó el hueco de primavera (abril–julio), y C7 mide a los 365 días, antes del hueco del año 2. El efecto de P151 cae entero en el segundo hueco, fuera de la ventana de C7. Para verlo habría que medir la 106 c a la trilla del año 2 (como C3); se deja para Roi.

## Huellas

La huella de oro de la fundación cambia a propósito (`test_golden.cpp`: `0x8D44877F655D023D`): la agenda cambia el 20-3 (fiesta nueva) y el 11/20-11 (matanza), y la comida, por la fiesta y por P151. Sin agenda ni comida la huella no cambia (`test_agenda.cpp`). La prueba nueva de `test_food.cpp` comprueba que el año 1 no hay fiesta con gasto, que la del año 2 sí, que por la mañana todos los que trabajan pastorean y que la cuenta cuadra.
