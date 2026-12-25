# 0090 · Unreal: desarrollar en el portátil en lo mínimo y jugar en el PC del hermano

- **Fecha:** 25-12-2026
- **Quién decide:** el director, a las preguntas 57 y 58. Sus palabras: «vale, mira vamos a diseñarlo con el minimo pero luego yo quiero jugarlo con el maximo eso es posible?» y «rollo lo jugare en el pc de mi hermano».
- **Estado:** en vigor. Sustituye a la parte de 0040 §7 que hacía del PC del hermano el único sitio de trabajo.

## Contexto

El portátil del director (`LAPTOP-EL4OODVA`) da **NO LLEGA** en `instalar_portatil.ps1 -SoloComprobar`, por la gráfica. Tiene una Intel Iris Xe integrada, con 2 GB compartidos (`tareas-pc.md` §1). El resto va bien: i7-1355U, 16 GB y un SSD NVMe con 681 GB libres. Según los foros de Epic, Nanite no funciona en Iris Xe; no está verificado en la documentación. El PC del hermano (Ryzen 7 5700X, Radeon RX 7600 de 8 GB) ya movió Unreal 5.9 con `Primera` el 18 y el 19 de diciembre.

## Decisión

1. **El trabajo de Unreal se hace en el portátil, en lo mínimo (57 d y 58 a).**
   - Se instala todo con `-Forzar`, incluidos Epic y Unreal.
   - La sesión local de Claude Code abre `Primera` en calidad baja, con DirectX 11 si hace falta y a una resolución pequeña.
   - Sirve para comprobar la lógica en Unreal (gente, interfaz, órdenes, despensa, colocar), no para juzgar el aspecto ni medir el rendimiento.
2. **El director jugará en el PC de su hermano, en calidad alta (57 a).** Ahí se afina el aspecto (luz, sombras, vegetación) y se mide la fluidez de la demo con los objetivos de 0074.
3. **Todo se hace para la calidad máxima.** El modo bajo solo apaga cosas: las piezas llevan LOD, texturas completas y están preparadas para Nanite. Nada se rebaja «porque el portátil no puede».

## Consecuencias

- **Antía.** Prepara un modo portátil en `primera.ps1`, con DirectX 11, resolución pequeña y Nanite fuera. Mantiene los dos caminos, con Nanite y con LOD.
- **Xoán.** Sigue entregando para alta. Lo visual se juzga con sus láminas de Blender hasta que haya sesiones en el PC del hermano.
- **Breogán.** Agrupa en una lista corta lo que necesita el PC del hermano: afinar la luz, medir y la primera partida en alta. Así el director no lo pide a menudo.
- **Riesgo.** Lo que se ve en el portátil no es lo que se verá en alta. Las sorpresas de aspecto y de rendimiento salen tarde; para reducirlo, una sesión en el PC del hermano por cada hito (U3, U4, U5).
