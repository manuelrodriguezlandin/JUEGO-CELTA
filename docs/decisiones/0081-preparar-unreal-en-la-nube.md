# 0081 · Preparar Unreal en la nube sin esperar al portátil

- **Fecha:** 2026-12-20, noche (hora de Madrid).
- **Quién decide:** el director, en la conversación.
- **Pregunta:** «¿Empezamos ya en la nube a preparar Unreal, sin parar el resto?». Breogán la propuso después de que el director preguntara si había un plan para acelerar Unreal. Al proponerla no se consultó a los departamentos: la recomendación era solo de Breogán.
- **Respuesta literal:** «Sí, empezad ya».
- **Contexto:**
  - El 19-12 el director aparcó Unreal («luego vemos lo del unreal»).
  - Ahora trabaja en su portátil: un i7 con una gráfica que él mismo llama floja, y aún sin comprobar (`tareas-pc.md` §1).
  - El plan de la demo (`diseno/demo-unreal.md`, U1–U5) se hizo para el PC de su hermano.

## Decisión

1. Se adelanta ya, en la nube, todo lo de la demo de Unreal que no necesita el editor:
   - **Antía:** la interfaz C de la demo (§5.1, bloques 1 y 2 primero, con pruebas en la nube como `c_frontend_sequence`), la lectura en `GalSimRuntime` (sin compilar hasta el PC; la comprueba `validar_unreal.py`) y un **instalador en un solo paso** para el portátil, con lo aprendido en el PC del hermano.
   - **Xoán:** las cabañas del núcleo listas para juego, con sus 4 pasos de obra; la tabla de lugares sobre el terreno (P1035, con Iria); y las reglas de las capas de suelo y de la vegetación como datos, para que en el PC solo haya que importar y colocar.
2. **No se para el resto:** el núcleo sigue con su cola (la E2, M3, la roga, el trueque), como en 0077.
3. **Primera vez que se conecte el portátil:** se comprueba el hardware (`tareas-pc.md` §1). Si la gráfica no da para calidad alta, la demo se hace en calidad baja (`primera.ps1 -Calidad baja`, U1a) y la alta queda para otro equipo.

## Consecuencias

- Cuando el director retome Unreal, el trabajo en el portátil será sobre todo importar, probar y ajustar, y no programar desde cero. El calendario de U1–U5 se recalcula entonces con lo que haya adelantado la nube.
- Mientras no se compile en el PC, lo de Unreal escrito en la nube queda sin probar. Se anota en `tareas-pc.md` como «por compilar».
- Mientras dure, puede haber más de dos departamentos trabajando a la vez («a tope», 19-12).
