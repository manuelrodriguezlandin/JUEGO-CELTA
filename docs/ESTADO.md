# Estado del proyecto

_Lo primero que lee cada sesión. Breve y al día._

**Fase actual:** 0 · Cimientos (en curso)
**Última actualización:** 2026-12-08

## Resumen de la última sesión (2026-12-08, sesión 1)

- Estructura del repositorio y memoria del proyecto creadas (`docs/`, `.claude/`).
- Núcleo `galsim` (C++20): azar reproducible, calendario, mundo por sistemas, **coma fija Q32.32** para que la simulación dé idéntico resultado en Linux y Windows (ADR 0005), **guardar/cargar** partidas e interfaz C para Unreal. CI en verde (GCC, Clang + detectores, MSVC) con prueba de oro entre plataformas.
- Biblia histórica: Hierro castreño (4 documentos), conquista romana, fuentes clásicas, pueblos y onomástica. En curso: Neolítico, Calcolítico, Bronce, paleoambiente y geología.
- Ronda 1 respondida y registrada (ADR 0004): nombre provisional *Lethes: Terra Castrexa*, solo castellano, pilares al mismo nivel, la dificultad puede suavizar el mundo y habrá aceleración del tiempo.
- Ronda 2 (prototipo) preguntada: `docs/decisiones/pendientes.md`.
- Entorno de nube **JUEGO-CELTA** con acceso a repositorios académicos (Dialnet, CSIC, Persée, Perseus, archive.org…).
- **Tarea programada "Continuar proyecto Lethes"**: cada 2 h (minuto 5) reanuda esta sesión y sigue con el siguiente objetivo sin pedir permiso para lo técnico.

## Siguientes objetivos (en orden)

1. **H0.2 Biblia histórica inicial**: integrar los documentos en curso (01–03, paleoambiente, zonas y geología), escribir `cronologia.md`, pasar el `revisor-historico` y cerrar marcas [SIN VERIFICAR] con las fuentes ya accesibles.
2. **Infraestructura sin dependencias de diseño**: `data/fuentes.json` y `data/epocas.json`; registro de sucesos y generador de informes HTML (base de H1.7).
3. **H0.4 Ronda 2** → registrar respuestas en `docs/decisiones/` cuando lleguen.
4. **H1.1 Documento de diseño de personas y ciclo de vida** (tras la ronda 2).

## Bloqueos

- Ronda 2 del director (castro base, año de inicio, vecinos, tareas por sexo y edad, nombre): `docs/decisiones/pendientes.md`. No bloquea 1 y 2.
- H0.6: especificaciones del PC del director (`docs/tareas-pc.md` §1).

---

## Hoja de ruta

El orden de las fases posteriores a la 1 se confirma con el director. Cada hito termina con una demo: qué ha cambiado, cómo probarlo y en qué fijarse.

### Fase 0 · Cimientos

| Hito | Criterio de aceptación (medible) | Estado |
|---|---|---|
| H0.1 Estructura y memoria | Existen todos los archivos de `<memoria>` de `CLAUDE.md`; `vision.md` es copia literal | ✅ |
| H0.2 Biblia histórica inicial | 10 documentos de `docs/historia/README.md` escritos; cada afirmación con etiqueta de certeza; cada fuente citada consultada; revisión del subagente `revisor-historico` sin hallazgos de gravedad alta | 🔄 |
| H0.3 Decisión técnica y núcleo | ADR registrados; núcleo compila sin avisos y pasa las pruebas en Linux y Windows (CI verde) | ✅ |
| H0.4 Entrevistas con el director | Rondas 1 (pilares, nombre, idiomas) y 2 (prototipo) respondidas y en `docs/decisiones/` | 🔄 ronda 1 ✅ |
| H0.5 Hoja de ruta aprobada | El director da el visto bueno a esta hoja de ruta (o la ajusta) | ⏳ |
| H0.6 Hardware del PC | Especificaciones del PC anotadas y valoradas frente a UE 5.8 (`docs/tareas-pc.md` §1) | ⏳ |

### Fase 1 · Prototipo jugable "vida en el castro"

**1A · Simulación sin gráficos (en la nube)**

| Hito | Criterio de aceptación (medible) |
|---|---|
| H1.1 Diseño de personas y ciclo de vida | `docs/diseno/` con personas, ciclo de vida, trabajo y alimentación, relaciones; aprobado por el director |
| H1.2 Datos de la comunidad | `data/` con demografía, cultivos, ganado, calendario estacional y oficios, todo con certeza y fuente; `validar_datos.py` en verde |
| H1.3 Personas | Cada persona tiene edad, sexo, salud, necesidades, emociones, personalidad y habilidades que mejoran con la práctica; pruebas de cada regla y de determinismo |
| H1.4 Ciclo de vida | Parejas, nacimientos, envejecimiento, enfermedad y muerte. En 100 simulaciones de 50 años con semillas distintas: ≥ 95 % sin extinción ni crecimiento anual medio fuera del rango de la biblia; esperanza de vida al nacer y a los 15 años, mortalidad infantil, edad al primer hijo e intervalo entre nacimientos dentro de los rangos de `docs/historia/04-hierro-castreno/sociedad-y-demografia.md`; 0 casos absurdos (comprobados automáticamente: padres más jóvenes que sus hijos, parejas con menores, edades imposibles) |
| H1.5 Trabajo y alimentación por estaciones | Calendario agrícola-ganadero según la biblia; las reservas de comida siguen el ciclo anual; un año de mala cosecha causa escasez y más mortalidad pero no la extinción en ≥ 90 % de las simulaciones |
| H1.6 Relaciones, cooperación y conflicto | Parentesco, amistad, rivalidad; ayuda mutua y disputas con causas trazables (cada conflicto se puede explicar desde el registro de sucesos) |
| H1.7 Informe legible y demo | Página HTML con gráficas (pirámide de población, nacimientos y muertes por año, comida, oficios) y biografías de ejemplo; 100 años de un castro del tamaño documentado en < 60 s en la nube |

**1B · Unreal (en el PC del director)**

| Hito | Criterio de aceptación (medible) |
|---|---|
| H1.8 Integración | Proyecto UE 5.8 con el núcleo enlazado; compila en el PC; pruebas del núcleo pasan con MSVC |
| H1.9 Zona pequeña | Un terreno real de unos 2 × 2 km con el castro; las personas se mueven según la simulación; fotogramas por segundo dentro del objetivo fijado con el hardware del PC |
| H1.10 Organizador ⇄ individuo | Cambio de vista en < 1 s sin pausar la simulación; en modo individuo, la persona sigue sujeta a las mismas reglas que el resto |

### Fases siguientes (orden a confirmar con el director)

| Fase | Objetivo | Criterio orientativo |
|---|---|---|
| 2 · Construcción y herramientas | Construcción bloque a bloque con piedra irregular; herramientas cuya calidad depende de quién las hace | Reproducir en el juego una casa y un tramo de muralla de un yacimiento de referencia con sus medidas y materiales |
| 3 · Mapa real y mundo vivo | Galicia 1:1 con relieve, costa, ríos y vegetación por época; simulación por niveles de detalle | Mapa completo cargable; cambiar el foco entre comunidades sin incoherencias de población ni recursos |
| 4 · Economía, recursos y comercio | Producción, excedentes, intercambio con muchas variables | Precios/intercambios explicables por las variables; sin bucles de riqueza infinita en 200 años simulados |
| 5 · Política, alianzas y diplomacia | Relaciones entre comunidades, parentesco y prestigio | Alianzas y rupturas con causas trazables |
| 6 · Guerra | Combate entre Mount & Blade y Total War | Batalla de prueba con bajas, moral y terreno coherentes |
| 7 · Eras, transiciones y Roma | Transiciones graduales y director de eventos histórico | Los sucesos romanos se activan en ventanas coherentes y se puede sobrevivir con estrategias realistas |
| 8 · Dificultad, velocidad y época de inicio | Elección de época, dificultad y velocidad del tiempo | Cada época de inicio jugable 50 años sin anacronismos detectados por el revisor |
| 9 · Pulido | Sonido, interfaz, rendimiento, localización | Objetivos de rendimiento cumplidos en el PC de referencia |
