# 0011 · Regla de contenido en la demografía: parejas e hijos solo entre adultos

- **Fecha:** 2026-12-11
- **Tipo:** contenido (aplica una regla ya fijada por el director en las instrucciones del proyecto) y técnica
- **Estado:** aceptada

## Contexto

Las instrucciones del proyecto fijan: «Las relaciones de pareja y la reproducción, solo entre personajes adultos». Al revisar el informe de la fundación se vio que la demografía de fondo (ADR 0007) sorteaba la edad de la mujer al emparejarse entre 16 y 20 años (media 18 ± 2, analogía romana), así que algunas mujeres formaban pareja y tenían hijos con 16 o 17 años. Además, las mujeres que entran en el mundo ya emparejadas (población inicial) podían dar a luz a los pocos meses de empezar, con una concepción anterior a los 18.

## Decisión

1. **Edad adulta = 18 años** (`kAdultAge` en `demography.hpp`). Es la referencia de mayoría de edad del público actual, no una afirmación histórica.
2. **Nuevo parámetro `edad_minima_union_mujer` = 18** en `data/demografia.json`, gemelo del que ya tenían los hombres. El núcleo **rechaza** un archivo de datos con cualquiera de las dos edades mínimas por debajo de 18, y `tools/validar_datos.py` también; así ni un cambio de equilibrio ni un mod pueden saltarse la regla.
3. La edad media de la mujer al emparejarse pasa de **18 ± 2 a 19 ± 1** (entre 18 y 20). Se elige desplazar la media en lugar de recortar el sorteo en 18 para que no se acumulen muchas mujeres justo en los 18. Además, el núcleo aplica el mínimo por si los datos lo permitieran.
4. **Primer hijo de las parejas iniciales:** nunca antes de que los dos lleven 18 años cumplidos más un embarazo (270 días).
5. **Prueba nueva** (`test_demography.cpp`, «content rule»): en 60 años y más de 300 nacimientos, cada hijo se concibe con los dos progenitores mayores de 18 y cada unión registrada es entre adultos. Otra prueba comprueba que el cargador rechaza edades mínimas de 17.
6. El informe de la simulación cuenta como **caso absurdo** cualquier concepción con un progenitor menor de 18 (antes solo vigilaba madres de menos de 14).

## Consecuencias

- **Historia:** es una **licencia creativa** documentada en la biblia (`sociedad-y-demografia.md`, tabla de parámetros) y que el códice explicará al jugador: según la analogía romana, muchas mujeres se emparejarían antes de los 18.
- **Demografía:** con 100 partidas de 50 años, los hijos por mujer bajan de 6,3 a 6,1 y el crecimiento sin crisis, de +0,36 % a +0,23 % de media (rango aceptado de −0,1 % a +1 %); el criterio H1.4 se sigue cumpliendo. Va en la dirección que recomendaba la revisión de crisis (algo menos de fecundidad de fondo para no contar dos veces la mortalidad).
- **Huellas de oro:** cambian a propósito las tres que usan los datos reales (castro, dos asentamientos y fundación).
