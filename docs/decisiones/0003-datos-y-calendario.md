# 0003 · Datos fuera del código con fuentes obligatorias, y calendario interno

- **Fecha:** 2026-12-08
- **Estado:** aceptada
- **Tipo:** técnica

## Datos

- El contenido y el equilibrio viven en `data/` como **JSON** (legible, con soporte en Python, C++ y Unreal).
- Cada registro lleva `certeza` (`consenso`, `debatido`, `reconstruccion` o `equilibrio`) y, salvo los de equilibrio puro, una lista de `fuentes` que deben existir en `data/fuentes.json`. Así el códice del juego puede decir de dónde sale cada dato y con qué seguridad.
- `tools/validar_datos.py` lo comprueba y se ejecuta en la CI.
- Para leer JSON desde C++ se usará `nlohmann/json` (MIT) cuando el núcleo empiece a cargar datos (Fase 1); se anotará en `docs/licencias.md` al incorporarla.

## Calendario y tiempo

- **Años en numeración astronómica** dentro del código: 1 = 1 d. C., 0 = 1 a. C., −136 = 137 a. C. Evita el error del "año cero" al restar fechas. Para mostrar se usa `format_year_es` ("137 a. C.").
- **Año solar de 365 días** alineado con solsticios y equinoccios, sin bisiestos ni calendario histórico (los pueblos del Noroeste no usaban el calendario romano; los meses solo sirven para hablar de estaciones en informes y pruebas).
- **Paso base de un día** en el núcleo. Las acciones de una persona dentro del día (modo individuo) se resolverán con subpasos cuando se diseñe ese sistema; la velocidad del tiempo que vea el jugador es una decisión de diseño pendiente.

## Consecuencias

- Las fechas de sucesos históricos se guardan siempre como año astronómico en los datos; las conversiones están probadas (`sim/tests/test_calendar.cpp`).
