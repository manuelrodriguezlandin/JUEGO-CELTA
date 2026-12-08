# 0001 · Arquitectura: núcleo de simulación propio + Unreal Engine 5.8 como presentación

- **Fecha:** 2026-12-08
- **Estado:** aceptada (decisión técnica; no requiere aprobación del director)
- **Tipo:** técnica

## Contexto

El juego necesita simular a cientos o miles de personas con vida propia durante siglos, economía, política y sucesos históricos, y a la vez tener gráficos del nivel de Total War: Attila o Manor Lords. Además, buena parte del desarrollo se hace en la nube (unos 4 núcleos, 16 GB de RAM, sin tarjeta gráfica ni Unreal), y solo una parte en el PC del director (previsto Windows).

## Decisión

1. **Núcleo de simulación independiente del motor** (`sim/`, biblioteca `galsim`), en **C++20** con **CMake**:
   - sin dependencias de gráficos, de Unreal ni del sistema operativo;
   - ejecutable sin ventana (`galsim`) para simular décadas o siglos en minutos y sacar informes;
   - pruebas automáticas en cada cambio (ver 0002);
   - determinista: misma semilla y mismas órdenes ⇒ mismo resultado (para reproducir fallos y equilibrar).
2. **Unreal Engine 5.8** como capa de presentación e interacción (terreno, personajes, cámara, interfaz, sonido). Es la versión estable más reciente: salió el 23-06-2026 y Epic la declara la última versión mayor de UE5 (se reserva una 5.9 si hiciera falta).
3. **Frontera entre ambos:** una interfaz C estable (`sim/include/galsim/c_api.h`) con tipos simples. Unreal envía órdenes y lee el estado; nunca toca la lógica por dentro.
   - Integración prevista en el PC: el núcleo se compila con MSVC mediante CMake como biblioteca estática y se enlaza desde un módulo *ThirdParty* de Unreal. Alternativa si diera problemas: DLL con la misma interfaz C. Se decidirá y medirá en el PC (anotado en `docs/tareas-pc.md`).
   - El mismo límite sirve para herramientas externas (Python para informes y equilibrado).
4. **Simulación por niveles de detalle** (se diseñará en su fase): persona a persona donde mira el jugador y agregada lejos, con flujos aleatorios por entidad (`Rng::for_stream`) para que el resultado no dependa del orden en que se procesan las entidades ni del nivel de detalle con que se calculan.

## Alternativas consideradas

| Alternativa | Por qué no |
|---|---|
| Toda la lógica dentro de Unreal (Blueprints / clases `UObject`) | No se puede compilar ni probar en la nube, simular siglos sería lento y la lógica quedaría atada al motor. |
| Núcleo en Rust o C# | Interoperar con Unreal es más costoso; el C++ de Unreal es el camino más corto y mejor documentado. |
| Esperar a Unreal Engine 6 | Epic anunció UE6 el 17-06-2026 con acceso anticipado previsto para finales de 2027; no hay versión estable. Con el núcleo separado, migrar la presentación a UE6 más adelante es acotado. Se reevaluará cuando salga el acceso anticipado. |
| Otro motor (Unity, Godot) | La visión fija Unreal y el listón gráfico (Nanite, Lumen, mundos grandes) lo justifica. |

## Consecuencias

- Casi todo el trabajo de sistemas (personas, economía, política, historia) avanza y se prueba en la nube.
- Hay que mantener la interfaz C y su versión (`GALSIM_API_VERSION`); cada cambio incompatible sube la versión.
- El determinismo exige no usar las distribuciones de `<random>` (dan resultados distintos en MSVC y en GCC) ni depender del orden de contenedores no ordenados en la lógica.
- Herramientas de automatización de Unreal a evaluar en el PC: scripts de Python del editor, *commandlets* y el **plugin MCP experimental de UE 5.8** (permite conectar asistentes de IA al editor); se usará solo si resulta fiable.

## Fuentes

- Epic Games, «Unreal Engine 5.8 is now available» (23-06-2026): https://www.unrealengine.com/news/unreal-engine-5-8-is-now-available
- Epic Games, «Unreal Fest Chicago: the road to Unreal Engine 6»: https://www.epicgames.com/site/en-US/news/unreal-fest-chicago-the-road-to-unreal-engine-6
- Epic Games, «Hardware and software specifications for Unreal Engine»: https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine
