# 0096 · `galsim_tests` en trozos de ctest

**Fecha:** 2026-12-27 · **Autora:** Antía (programación) · **Estado:** aceptada

## Contexto
La tarea `linux-clang-sanitize` de la CI pasó de 1 h 33 min a 3 h 24 min (GitHub corta a las 6 h). Casi todo es `galsim_tests`, una sola prueba de ctest que no usa más de un núcleo.

## Decisión
- `galsim_tests` se corre en ctest como `GALSIM_TEST_SHARDS` = 48 trozos (`galsim_tests_0`…`_47`, `sim/CMakeLists.txt`). Cada uno lanza `sim/tests/shard.cmake`, que cuenta los casos al correr (`--count`) y pasa a doctest `--first`/`--last` sobre el orden por archivo, el de por defecto: el trozo k toma los índices ⌊kT/n⌋+1 … ⌊(k+1)T/n⌋ y el último va sin `--last`. Un caso nuevo siempre cae en un trozo y nunca en dos.
- `galsim_tests_shards` comprueba la cobertura: la suma de `--list-test-cases` de cada trozo (`--count` ignora `--first`/`--last`) debe ser `--count`.
- Todos llevan la etiqueta `unidad` (`-L unidad` / `-LE unidad`); `galsim_tests` no tenía ninguna, así que nada `lento` entra.
- Los presets de prueba llevan `execution.jobs` = 4 (los núcleos de las máquinas de GitHub).
- Por qué 48 y no 4: el reparto es por número de casos y los de robustez, lentos, van seguidos. Con los tiempos de debug (~2 500 s), 16 trozos dejaban uno de 870 s (36 %); con 48, el mayor es ~390 s (16 %) y los 4 núcleos quedan a ~600 s cada uno. El coste de lanzar 48 procesos es despreciable.

## Consecuencias
`./build/debug/sim/galsim_tests` a mano sigue corriendo todo. Si un trozo llega a un cuarto del total, se sube `GALSIM_TEST_SHARDS`.
