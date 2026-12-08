# Diario del estudio

Una entrada por sesión: fecha, qué se hizo, qué se decidió y qué sigue. La más reciente, arriba.

---

## 2026-12-08 · Sesión 1 (continuación) · Determinismo, ronda 1 y trabajo autónomo

**Hecho**
- Coma fija Q32.32 (`galsim::Fixed`) con multiplicación y división de 128 bits portables; toda la lógica usa enteros o coma fija. Prueba de oro: misma huella en GCC, Clang y MSVC (CI).
- Guardar/cargar partidas: binario little-endian versionado, carga transaccional (si falla, el mundo queda como estaba) y prueba de guardar → cargar → continuar idéntico.
- Biblia histórica: Hierro castreño (sociedad y demografía; economía, dieta y calendario; arquitectura y yacimientos; guerra, creencias y comercio), conquista romana, fuentes clásicas y pueblos/onomástica.
- Entorno de nube JUEGO-CELTA con hosts académicos permitidos, para poder verificar fuentes.
- Tarea programada "Continuar proyecto Lethes" (cada 2 h) a petición del director, para seguir aunque su ordenador esté apagado.

**Decidido**
- 0004 (director, ronda 1): pilares al mismo nivel; realista por defecto con dificultad que puede suavizar el mundo y aceleración del tiempo; nombre provisional *Lethes: Terra Castrexa*; solo castellano por ahora; un jugador ahora y cooperativo como objetivo futuro.
- 0005 (técnico): determinismo estricto entre plataformas, pensando en el cooperativo por pasos sincronizados.

**Incidencias**
- Dos investigaciones (Neolítico–Bronce; paleoambiente y geología) se interrumpieron sin escribir nada; relanzadas.
- El clasificador de seguridad bloqueó crear `.claude/settings.json` con permisos amplios; no hace falta porque el modo automático ya está activo.

**Sigue**
- Integrar las investigaciones en curso, cronología y revisión histórica (H0.2).
- `data/fuentes.json`, `data/epocas.json`, registro de sucesos e informe HTML.
- Esperar la ronda 2 del director.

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
