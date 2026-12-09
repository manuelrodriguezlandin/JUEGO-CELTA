# 0007 · Demografía de fondo provisional en el núcleo

- **Tipo:** técnica (con reglas provisionales que se sustituirán por las decisiones de diseño de H1.1)
- **Fecha:** 2026-12-09
- **Estado:** aceptada

## Contexto

La biblia histórica ya fija una demografía coherente para la Edad del Hierro (`docs/historia/04-hierro-castreno/sociedad-y-demografia.md`, *Comprobación de coherencia*): tabla de vida con e0 ≈ 25, emparejamiento de la mujer hacia los 18 años, intervalos entre nacimientos de 42 meses (30 si el hijo muere lactante), un 1 % de muerte materna y esterilidad creciente con la edad. `tools/demografia.py` lo comprobó con un modelo de cohortes. Faltaba comprobar que el **motor**, persona a persona, reproduce esos números, y tener una simulación real con la que construir los informes de H1.7 y la prueba de aceptación de H1.4.

## Decisión

1. **Datos:** `data/demografia.json` (esquema `demografia`) con la tabla de vida, la curva de esterilidad y los parámetros, cada uno con certeza y fuente; reglas en `tools/validar_datos.py` y cargador `galsim::load_demography`.
2. **Sistema `DemographySystem`** en el núcleo (`sim/include/galsim/demography.hpp`):
   - Al entrar en la simulación, cada persona recibe una fecha de muerte «de fondo» sacada de la tabla de vida; las mujeres, una edad de emparejamiento y una edad de esterilidad.
   - Parejas monógamas: la mujer busca, al llegar a su edad, al hombre libre de edad más parecida a la preferida; nunca padre, hijo ni (medio)hermano. Si no hay nadie, lo intenta al año siguiente.
   - Nacimientos con los intervalos de la biblia; la muerte de un lactante adelanta el siguiente; los embarazos en curso terminan aunque muera el padre (nacimiento póstumo); la mitad de las viudas busca nueva pareja a los 24 meses.
   - Población inicial con la estructura de edades estacionaria de la tabla de vida (`add_population`).
   - Todo el azar sale de flujos por (propósito, persona, día): el resultado no depende del orden de proceso y el sistema no guarda estado del generador. Guarda y carga su estado (pruebas de determinismo y de guardar → cargar → continuar idéntico).
3. **Exportación** `galsim --castro N --exportar ruta.json` (personas y sucesos) e **informe** `tools/informe_simulacion.py`, que compara cada partida con los rangos de la biblia y cuenta cuántas partidas de varias semillas caen dentro (base de H1.4 y H1.7).

## Lo que queda fuera a propósito (se decide en H1.1 con el director)

Crisis (hambre, epidemias, violencia) y el doble recuento señalado en la biblia; unidades domésticas y residencia; reglas de parentesco y exogamia; parejas con gente de otros castros; nombres; necesidades, emociones y salud. La regla de parejas de este sistema es la mínima compatible con la biblia y está pensada para sustituirse.

## Resultado (9-12-2026)

Castro de 150 personas, 100 años desde el 300 a. C., semilla 42: e0 = 25,0; e15 = 32,0; mortalidad del primer año 285 ‰; 6,3 hijos por mujer que llega a los 50; primer hijo a los 19,6 años; intervalo medio de 38,7 meses; crecimiento +0,47 % anual (la biblia prevé +0,44 % sin crisis). Con 20 semillas, **20 de 20** partidas dentro de todos los rangos. 100 años simulados en unos 0,2 s (compilación de depuración).

## Consecuencias

- H1.4 ya tiene la prueba estadística y el informe; faltan las crisis y las reglas definitivas de H1.1.
- El sistema es la base de la simulación agregada «lejos del jugador» (niveles de detalle).
