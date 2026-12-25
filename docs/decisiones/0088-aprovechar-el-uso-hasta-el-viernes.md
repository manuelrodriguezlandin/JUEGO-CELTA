# 0088 · Aprovechar el uso de la semana hasta el viernes

- **Fecha:** 25-12-2026
- **Quién decide:** el director.
- **Estado:** en vigor.

## Contexto

El 25-12 el uso semanal se renovó sin haberse gastado entero. El estudio llevaba como mucho dos departamentos a la vez (CLAUDE.md, «Estudio») y una parada por uso que guardaba en torno al 2 % (`docs/estudio.md`, 15-12).

## Decisión

Literal del director: «dale a tope, tenemos q aprovechar mas los créditos hoy llegamos al restablecimiento sin aprovecharlo, calculad para llegar al viernes sin créditos».

- El estudio reparte el trabajo para gastar el uso de la semana **hasta el viernes siguiente** (1-1-2027), no para que sobre.
- Se trabaja con **hasta 4–5 encargos a la vez** (dos Antías en ramas que no se pisan, más Xoán, Uxía, Roi o Iria), en lugar de 2.
- La ventana de cinco horas marca el ritmo: cuando se acerca el límite, se cierra en un punto que compile y la tarea programada retoma al renovarse.
- **Sigue igual:** nada de créditos de pago (0065, 0069). Si la sesión empieza a usar créditos extra (`isUsingOverage`), se para.

## Consecuencias

- `docs/estudio.md` («Parada por uso») y el reparto de cada vuelta siguen esta decisión hasta el 1-1-2027; después, el director dirá si sigue.
- Más trabajo en paralelo significa más integraciones: Breogán junta y pasa las pruebas completas por tandas, sin saltarse la CI.
