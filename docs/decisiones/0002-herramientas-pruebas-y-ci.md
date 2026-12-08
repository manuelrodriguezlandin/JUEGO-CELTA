# 0002 · Herramientas: C++20, CMake, doctest, generador aleatorio propio e integración continua

- **Fecha:** 2026-12-08
- **Estado:** aceptada
- **Tipo:** técnica

## Decisión

- **C++20** (es el estándar que usa Unreal 5.x por defecto) y **CMake ≥ 3.24** con *presets* (`CMakePresets.json`): `debug`, `release`, `sanitize` (detectores de errores de memoria y de comportamiento indefinido) y `windows` (Visual Studio).
- **Pruebas:** [doctest](https://github.com/doctest/doctest) 2.4.11, una sola cabecera incluida en `third_party/doctest/` (licencia MIT, anotada en `docs/licencias.md`). Se incluye en el repositorio para no depender de la red al compilar.
- **Avisos del compilador como errores** (`-Wall -Wextra -Wpedantic -Wconversion…` / `/W4 /WX`): los fallos sutiles se cazan pronto.
- **Generador aleatorio propio** (`sim/include/galsim/random.hpp`): xoshiro256** con siembra SplitMix64 y distribuciones implementadas por nosotros. Motivo: las distribuciones de `<random>` dan resultados diferentes en cada compilador, y queremos que una partida o una prueba se reproduzca igual en la nube (Linux) y en el PC (Windows). Las pruebas comprueban los valores de referencia de ambos algoritmos.
- **Integración continua (CI)** con GitHub Actions (`.github/workflows/ci.yml`): en cada *push* compila y prueba en Linux con GCC, en Linux con Clang + detectores, y en **Windows con MSVC** (el compilador de Unreal), y valida los datos del juego.
- **Informes legibles:** scripts de Python en `tools/` que leen la salida del núcleo y generan páginas HTML con gráficas para el director. Se priorizará la biblioteca estándar; si hace falta una dependencia (p. ej. para gráficas) se documentará aquí.

## Consecuencias

- Cualquier sesión puede comprobar el estado con `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`.
- Si la CI de Windows falla y la de Linux no, el problema es de portabilidad y se arregla antes de integrar en `main`.
