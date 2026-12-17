# 0056 · Las pruebas de rendimiento repiten una vez antes de fallar

- **Tipo:** técnica
- **Fecha:** 2026-12-17
- **Estado:** aceptada (rama `claude/vida-qa2`)
- **Relacionadas:** 0029 (rendimiento), 0041 (fluidez)

## Contexto

La prueba lenta `rendimiento_sistemas_6000` (castro de 6 000 con agenda, comida, habilidades y necesidades durante un año; tope 20 s) falló dos veces la noche del 16 al 17-12 en el ejecutor Windows de GitHub, con 21,4 y 22,4 s, y pasó con el mismo código en 7,7–14,4 s. Es ruido de la máquina compartida cuando corren varias tandas a la vez: el mismo trabajo tarda hasta el triple.

Opciones:

- **a) Medir tiempo de CPU del proceso.** Quita parte del ruido (las esperas), pero no el de una máquina virtual con la CPU repartida, y en Windows `std::clock()` da tiempo de reloj, así que habría que llamar a `GetProcessTimes` (código propio de cada sistema). Además cambia lo que mide la prueba: el tope de 0029 y 0041 es de tiempo real, el que nota el jugador.
- **b) Repetir una vez antes de fallar.** Si la primera pasada supera el tope, se repite entera; solo falla si la segunda también lo supera. Portable, sin cambiar lo que se mide.
- c) Subir el tope. Esconde regresiones de verdad.

## Decisión

**b).** `galsim_bench` repite la pasada completa (preparación incluida, con la misma semilla) cuando el único fallo es el tiempo, y lo dice en la salida («Por encima del tope: repito una vez…»). Si el castro se extingue o los datos no se leen, falla a la primera. Vale para las tres pruebas lentas (`rendimiento_castro_15000`, `rendimiento_sistemas_6000` y `rendimiento_texto`, también el tope de 2 ms de la vista de una franja).

## Consecuencias

- Una regresión real (el doble de lento) sigue fallando: es lenta las dos veces. El ruido rara vez coincide dos veces seguidas.
- Una prueba lenta que repite tarda el doble; con los topes actuales, como mucho unos 40 s más en el peor caso.
- Si la CI vuelve a fallar por tiempo con dos pasadas seguidas, hay que mirarlo como regresión antes de tocar el tope.

## Revisión del 17-12 (mediodía): tope de `rendimiento_sistemas_6000` a 25 s

- **Qué pasó:** tras integrar la 28b (leña, piedra y bellota), la prueba falló en el ejecutor Linux GCC de GitHub con dos pasadas seguidas, de 20,12 y 20,15 s. Otra ejecución del mismo código en Linux GCC y la de Windows pasaron.
- **Primero se miró como posible regresión, como pide esta ADR.** En la nube, compilado en Release, el mismo castro de 6 000 tarda lo mismo antes y después de la 28b:
  - antes (`bf3b5c2`): 14,84 y 14,42 s;
  - después (`1556949`): 14,58 y 14,34 s.
  - No hay regresión.
- **Decisión (Breogán, técnica):** el tope de esta prueba pasa de 20 a **25 s**.
  - **Por qué no se hizo antes:** al principio se descartó subir el tope (opción c) porque podía esconder regresiones reales.
  - **Por qué ahora sí:** el tope de 20 s estaba a solo 1,35 veces de los ~14,5 s que tarda la prueba en la nube (medidos con otra compilación en marcha), más cerca que las otras dos pruebas lentas (15 000 personas: 2,1 s con tope 8; texto: 0,05 s con tope 1). Con 25 s hay 1,7 veces de margen sobre esa cifra, y una regresión de verdad (el doble de lento, ~29 s) sigue fallando dos veces seguidas.
  - Las otras dos pruebas no cambian.
