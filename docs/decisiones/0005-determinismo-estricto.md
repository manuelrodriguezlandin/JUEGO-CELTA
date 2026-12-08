# 0005 · Determinismo estricto entre plataformas (preparación para cooperativo)

- **Fecha:** 2026-12-08
- **Estado:** aceptada
- **Tipo:** técnica (consecuencia de la decisión de diseño 0004 §5)

## Contexto

El director quiere dejar abierta la puerta a un multijugador cooperativo. La forma habitual de hacerlo en juegos de simulación con miles de agentes es el **"lockstep"**: los ordenadores no se envían el estado del mundo (demasiado grande), sino solo las órdenes de los jugadores, y cada uno simula lo mismo. Eso exige que la simulación dé **exactamente el mismo resultado, bit a bit, en cualquier PC**. El mismo requisito sirve para reproducir partidas, depurar fallos y comprobar partidas guardadas.

Los números con decimales del procesador (coma flotante) no lo garantizan: funciones como `log`, `cos` o `pow` dan resultados ligeramente distintos según el compilador y el sistema, y los compiladores pueden reordenar operaciones.

## Decisión

1. **La lógica de simulación usa aritmética entera y de coma fija** (`galsim::Fixed`, formato Q32.32: 32 bits de parte entera y 32 de fracción; precisión ≈ 2·10⁻¹⁰, suficiente para probabilidades diarias de muerte del orden de 10⁻⁵). Las cantidades contables (personas, granos, gramos, días) son enteros.
2. **La coma flotante (`double`) solo se permite fuera de la lógica**: informes, presentación en Unreal y herramientas. Las funciones `Rng` que devuelven `double` quedan documentadas como "no aptas para la lógica" cuando no son exactas (p. ej. `normal`).
3. **Azar exacto:** `Rng::chance(Fixed)`, `Rng::uniform_fixed()` y `Rng::normal_fixed()` (aproximación de Irwin–Hall: suma de 12 uniformes, solo enteros).
4. **Datos:** los decimales de `data/` se convierten a coma fija con un analizador de texto propio, sin pasar por `double`.
5. **Arquitectura de órdenes:** toda acción del jugador (y de Unreal) entra en el núcleo como una **orden** con el día en que se aplica; nada modifica el estado por otra vía. (Se implementará cuando haya acciones de jugador.)
6. **Prueba de oro entre plataformas:** la CI ejecuta en Linux y en Windows una simulación fija y compara su huella con un valor guardado; si una plataforma da otra huella, la CI falla.

## Alternativas consideradas

- **Coma flotante con opciones estrictas del compilador y funciones matemáticas propias:** funciona en teoría, pero es frágil (un cambio de compilador o de opciones de Unreal puede romperlo sin aviso). Descartada para la lógica.
- **No preparar nada y decidir más adelante:** convertir después toda la lógica a coma fija sería muy caro.

## Consecuencias

- Algo más de cuidado al programar fórmulas (se usan `Fixed` y enteros). Se compensa con la reproducibilidad total.
- Las partidas guardadas y las repeticiones valen en cualquier PC.
