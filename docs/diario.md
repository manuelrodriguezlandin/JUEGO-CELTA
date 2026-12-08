# Diario del estudio

Una entrada por sesión: fecha, qué se hizo, qué se decidió y qué sigue. La más reciente, arriba.

---

## 2026-12-08 · Sesión 1 · Arranque de la Fase 0

**Hecho**
- Estructura del repositorio y archivos de memoria: `docs/ESTADO.md`, `diario.md`, `vision.md` (copia literal de la visión), `diseno/`, `historia/`, `decisiones/` (registro + `pendientes.md`), `licencias.md`, `glosario.md`, `tareas-pc.md` y `.claude/rules/tecnico.md`.
- Subagentes del estudio en `.claude/agents/`: `revisor-historico` (busca anacronismos y certezas mal etiquetadas) e `investigador-historico`.
- Núcleo de simulación `galsim` (C++20/CMake): generador aleatorio reproducible, calendario (años a. C./d. C., estaciones), mundo con sistemas que avanzan día a día, interfaz C para Unreal, ejecutable sin gráficos y pruebas (doctest). CI en GitHub Actions para Linux (GCC, Clang + detectores) y Windows (MSVC).
- Validador de datos (`tools/validar_datos.py`): todo dato histórico debe llevar certeza y fuente.

**Decidido (técnico)**
- 0001 Núcleo propio + Unreal Engine 5.8 (última versión mayor de UE5; UE6 en acceso anticipado previsto para finales de 2027).
- 0002 Herramientas, pruebas y CI. 0003 Datos en JSON con fuentes; calendario interno.

**Sigue**
- Terminar la investigación histórica inicial y la ronda 2 de preguntas (prototipo "vida en el castro").
- Hoja de ruta con hitos y criterios medibles en `ESTADO.md`.
