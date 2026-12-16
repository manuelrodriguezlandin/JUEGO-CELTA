# Reglas técnicas (corto y siempre al día)

## Comandos

```bash
cmake --preset debug && cmake --build --preset debug && ctest --preset debug   # compilar y probar
cmake --preset sanitize && cmake --build --preset sanitize && ctest --preset sanitize  # con detectores ASan/UBSan
./build/debug/sim/galsim --seed 42 --start-bce 300 --years 50                  # simulación sin gráficos
./build/debug/sim/galsim --seed 42 --years 100 --castro 150 --exportar sim.json  # castro con demografía de fondo
./build/debug/sim/galsim --seed 42 --start-bce 300 --years 50 --alto 70 --grupo 28  # partida de la fundación (ADR 0010)
./build/debug/sim/galsim --seed 42 --start-bce 300 --days 120 --alto 70 --grupo 28 --agenda  # agenda del último día (ADR 0026)
./build/debug/sim/galsim --seed 42 --start-bce 300 --years 1 --alto 70 --grupo 28 --ordenes ordenes.json  # con órdenes (ADR 0022)
./build/debug/sim/galsim_texto                                                 # prototipo en texto v0 (ADR 0027): jugar con el teclado
./build/debug/sim/galsim_texto --guion sim/tests/guiones/un_ano.txt             # un año jugado por guion (graba ordenes-partida.json)
./build/debug/sim/galsim_texto --repetir ordenes-partida.json --dias 365        # repetir una partida desde sus órdenes
python3 tools/informe_simulacion.py --partidas 100 --anios 50 --comprobar       # informe HTML (docs/informes/simulacion.html) y criterio H1.4
python3 tools/informe_yacimientos.py                                            # mapa y cronología de los castros (docs/informes/yacimientos.html)
python3 tools/informe_ganado.py --comprobar                                     # crecimiento de los rebaños sin freno (docs/informes/ganado.html)
./build/release/sim/galsim_agenda_criteria --comprobar                          # criterios de la agenda (ADR 0026), 20 semillas
./build/debug/sim/galsim_texto --guion sim/tests/guiones/un_ano.txt            # prototipo en texto: un año con asambleas (ADR 0027, 0028)
./build/debug/sim/galsim_assembly_criteria --semillas 200 --comprobar           # criterios de la asamblea (P97) y casas de mujeres (ADR 0028, 0030)
./build/debug/sim/galsim_texto --pruebas                                         # vista de pruebas: sondeo exacto con cifras (ADR 0030)
cmake --preset release && cmake --build --preset release && ctest --preset release -L lento  # prueba de rendimiento: 15 000 personas, 100 años, tope 20 s (ADR 0029)
python3 tools/validar_datos.py                                                 # validar data/
python3 tools/demografia.py                                                    # coherencia demográfica de la biblia
python3 tools/oficina.py                                                       # validar oficina/estado.json y copiarlo en oficina/index.html (--comprobar: solo verificar)
```
Varios departamentos a la vez: cada uno compila en su carpeta (`cmake --preset debug -B build/<nombre>`, `cmake --build build/<nombre>`, `ctest --test-dir build/<nombre>`).
En Windows (PC del director): `cmake --preset windows`, `cmake --build --preset windows`, `ctest --preset windows`.

## Estructura

- `sim/` núcleo de simulación `galsim` (C++20, sin dependencias de motor): `include/galsim/` API pública, `src/`, `apps/galsim_cli/` ejecutable sin gráficos, `tests/` (doctest).
- `sim/include/galsim/c_api.h` frontera estable con Unreal y herramientas; cambio incompatible ⇒ subir `GALSIM_API_VERSION`. Debe seguir siendo C11 puro: `sim/tests/c_api_smoke.c` la usa desde C y fija el tamaño de sus estructuras (prueba `c_api_smoke` de ctest).
- `data/` contenido y equilibrio en JSON con `certeza` y `fuentes` (ver `data/README.md`).
- `tools/` scripts (Python, solo biblioteca estándar salvo decisión documentada).
- `third_party/` dependencias incluidas en el repo (anotadas en `docs/licencias.md`).
- `docs/` memoria del proyecto (castellano); `docs/tablon.md` y `docs/estudio.md` para el trabajo del estudio. `oficina/` página de la oficina (`estado.json` + `index.html` autónomo, publicada como artefacto privado; enlace en ESTADO.md).
- `.claude/agents/` fichas de los departamentos (Antía, Xoán, Uxía, Roi, Iria).
- `.github/workflows/ci.yml` CI Linux GCC/Clang+sanitize y Windows MSVC.
- Unreal (futuro): carpeta `game/` con el proyecto `.uproject`; aún no existe.

## Convenciones

- Código, identificadores y comentarios en inglés; documentación y mensajes al director en castellano.
- Namespace `galsim`; archivos `snake_case`; tipos `PascalCase`; funciones y variables `snake_case`; miembros privados con sufijo `_`.
- Avisos como errores (`-Werror` / `/WX`). Sin `<random>` para distribuciones: usar `galsim::Rng`. Azar por entidad con `World::stream(id)`.
- **Lógica solo con enteros y `galsim::Fixed`** (Q32.32, ADR 0005); `double` solo en informes/presentación. Azar lógico: `chance(Fixed)`, `uniform_fixed`, `normal_fixed`, `uniform_int`. Decimales de datos con `json::Value::as_fixed()` (lector propio, ADR 0006). Cada esquema de `data/` tiene su cargador en el núcleo (p. ej. `load_epochs`) y sus reglas en `tools/validar_datos.py`; las pruebas leen `data/` real mediante `GALSIM_DATA_DIR`. La prueba de oro (`test_golden.cpp`) debe dar la misma huella en Linux y Windows; incluye un castro con `data/demografia.json`, `nombres.json` y `epocas.json` reales, así que si cambian esos datos o las reglas de demografía o de nombres hay que actualizar su `kExpected` a propósito.
- Años en numeración astronómica (`from_bce(137) == -136`); paso de simulación = 1 día.
- Nada de lógica dependiente del orden de `unordered_*` ni de punteros.
- Personas: registro `People` del mundo (ids densos que no se reutilizan; los muertos se conservan). Altas y bajas solo con `world.add_founder`, `world.record_birth` y `world.record_death`, que validan y anotan el suceso.
- Asentamientos: registro `Settlements` del mundo (mismas garantías; ADR 0010) y residencia `Person::home` (se nace en el de la madre). Altas con `world.add_settlement` (ya existentes) o `world.found_settlement` (suceso); mudanzas solo con `world.move_person(id, destino, motivo)`, que anota `kMove` con origen y motivo (`event_kind::move_reason`).
- Cultivos, ganado y calendario: `FarmingData` (`load_farming(dir)` carga los tres archivos y valida sus referencias cruzadas); los meses del calendario van de 0 = enero, como `month_of()`.
- Ciclo de vida del ganado: `LifeHistoryTable` (`load_life_history(ruta, farming)`, `data/ganado_ciclo.json`), un registro por especie y parámetro; los obligatorios son `RangedValue` y los opcionales `std::optional`, que faltan donde no hay fuente (no se rellenan con valores inventados).
- Parentesco: `kinship.hpp` (`Ancestry`, `kinship(people, a, b, profundidad)`), con el antepasado común más cercano como par de generaciones (hermanos (1,1), primos (2,2)…); las reglas de pareja de la demografía lo usan con `kin_pairing` (ADR 0018): nunca línea directa, hermanos ni tíos con sobrinos (generaciones ≤ 3, también medio parientes); primos hermanos y tíos abuelos (= 4) solo como último recurso. La demografía guarda el historial de uniones (`partners_of`, en la partida guardada) para los parientes políticos (padrastro, madrastra, suegro y suegra: nunca; hermanastros: penalización en años) y aplica el límite de diferencia de edad como filtro (más ancho si ella o él ya tuvieron pareja): si hay candidatos sin parentesco pero todos fuera del límite, ella espera un año en vez de elegir a un primo.
- Yacimientos documentados: `SiteTable` (`load_sites`, `data/yacimientos.json`), con fases en años astronómicos inclusivos, certeza por fase (`Certainty`) y distancias en metros enteros (`distance_m`, sin coma flotante).
- Parámetros con nombre (demografía, economía): tabla `kParameters` de punteros a miembro en el cargador, con su lista gemela en `tools/validar_datos.py`; un parámetro nuevo se añade en los dos sitios.
- Nombres de persona: `NameTable` (`load_names`, `data/nombres.json`); sorteo con `pick(sexo, época, rng[, evitar])`, que solo usa ese flujo. `NamingSystem` (lo añade `setup_castro`) nombra a cada persona nueva con su propio flujo (etiqueta `NAME`), sin tocar el azar del resto, sin repetir el nombre de un hermano vivo ni el del progenitor del mismo sexo, vivo o muerto (ADR 0030; solo se levanta si no queda ningún nombre libre), y evitando (si quedan nombres libres) el de un vivo del mismo sexo y castro nacido a menos de 15 años; la partida guardada lleva la huella de la lista y rechaza otra distinta.
- Situaciones de partida: `scenario.hpp` (`setup_castro(world, n, datos)` y `create_founding(semilla, año, datos, opciones)`, que simula la historia previa de Alto do Castro y la salida del grupo), las usan la línea de comandos y la interfaz C (`galsim_world_create_castro`, `galsim_world_create_founding`); un front-end nuevo no monta sistemas a mano. La partida de la fundación empieza con `days_elapsed() > 0` (los años de historia).
- Demografía de fondo: `DemographySystem` (ADR 0007), datos en `data/demografia.json`. Azar por flujos (propósito, persona, día) con etiquetas `kTag…` que nunca se renumeran; causas de muerte en `death_cause`.
- Órdenes del jugador (ADR 0022, `orders.hpp`): la única entrada de un front-end. `world.submit_order` (día posterior a hoy), se aplican al empezar su día antes de los sistemas, en orden (día, número); el sistema que trata un tipo lo reclama en `System::on_order` (aplicar o rechazar con `order_reason`). Tipos en `order_kind` (solo añadir); resultados en el registro (`kOrderApplied/Rejected/Cancelled`). La cola entra en la huella solo si recibió alguna orden. Los tipos de prueba (`kTestFirst`…) solo entran con `submit_test_order`. `galsim --ordenes archivo.json` (`"dia"` 1 = el día siguiente al inicio; `"enviada"`, el día en que se dio, que entra en la huella: repetir una partida es `play_order_script`, que envía cada orden en su día, ADR 0027). Los 17 tipos del contrato de la asamblea (100–112, 200–203) ya existen en `order_kind`; sin sistema que los reclame, el mundo los rechaza con `kNoSystemYet` (un tipo no diseñado, con `kUnknownKind`).
- Prototipo en texto (ADR 0027): `galsim_texto` (`sim/apps/galsim_texto/`, lógica en la biblioteca `galsim_text` para las pruebas) solo usa `create_founding`, `step_days` y `submit_order`. La prueba `texto_repeticion` de ctest juega `sim/tests/guiones/un_ano.txt` y exige la misma huella al repetirlo con `galsim_texto --repetir` y con `galsim --agenda --ordenes`.
- Agenda diaria (ADR 0026): `AgendaSystem` (`agenda.hpp`), datos en `data/actividades.json` (`load_agenda(ruta, farming)`; códigos de actividad, lugar y franja fijos, solo se añaden al final). Se registra en todo castro **apagada** (`CastroOptions::agenda`, `galsim --agenda`) y la fundación la enciende el día de la salida (`FoundingOptions::agenda`; en la línea de comandos, solo con `--agenda`, para que los informes por lotes no paguen su coste). Un sistema sin estado (`System::has_state() == false`) queda fuera de la huella y una partida guardada puede no traerlo (`World::load`), así que un sistema opcional nuevo sigue el mismo patrón. La agenda es salida pura: no toca a otros sistemas ni su azar (etiqueta `AGND`). La huella de oro de la fundación depende de `actividades.json` y `calendario.json`. Una huella de sistema mezcla cada campo con su propio `hash_mix` (empaquetar varios en una palabra con desplazamientos pierde los primeros).
- Asamblea (ADR 0028): `AssemblySystem` (`assembly.hpp`), datos en `data/asamblea.json` (`load_assembly`; códigos de indicador y tipos 100–112 fijos). Se registra en todo castro detrás de la agenda, con el castro del jugador (`set_player_settlement`); sin estado hasta la primera votación (las huellas de las partidas sin propuestas no cambian). Días de asamblea: primer día de cada estación y el siguiente a la fundación. Las casas son las de `provisional_households` (una sola definición para agenda, asamblea y `gente`); cabeza según 0012 §3 (ADR 0030: hombre de la generación mayor, viuda mientras sea brazo, hijo o hija con pareja, el mayor); la confianza es de la casa (escrita en todos sus miembros) y el carácter de la persona que encabeza (lista al final del bloque guardado; un bloque de la etapa 2 sin ella sigue cargando). `probe()` es de solo lectura y vota tras las propuestas ya en cola de ese día: debe coincidir con la votación real (lo comprueba `test_assembly.cpp`). Las normas aprobadas se guardan sin ejecutarse (P92).
- Rendimiento (ADR 0029): nada que recorra a todos los vivos o todos los ids por persona y día. Los índices derivados (agenda de vencimientos y solteros de la demografía, hermanos y cohorte de los nombres) no se guardan ni entran en la huella, se reconstruyen tras cargar y en debug se comparan con el recorrido completo. Quien escriba un día de `DemographySystem::Track` llama a `schedule`.
- Causa contada de la muerte de un niño (ADR 0030): `DeathCauseTable` (`death_causes.hpp`, `data/causas_muerte.json`), función pura de la semilla y la persona (flujo `DTHC`), sin estado; solo la usa el texto del parte.
- Sucesos notables con `world.record_event(kind, sujeto, objeto, valor)`; tipos en `event_kinds.hpp` (solo añadir, nunca renumerar). El registro entra en la huella y en la partida guardada.
- Robustez (`test_robustness.cpp`): partidas guardadas y archivos de datos corrompidos al azar deben rechazarse o seguir funcionando, sin fallos con los detectores; un cargador o sistema nuevo se añade ahí.
- Cada sistema nuevo: prueba de determinismo (misma semilla ⇒ misma `state_hash`) e implementa `save`/`load` con prueba de guardar → cargar → continuar idéntico. Partidas guardadas: binario little-endian versionado (`World::kSaveFormatVersion`, hoy 6; carga desde `kOldestSaveFormatVersion`).
- Commit y push tras cada avance que funcione; `main` siempre compilando y con las pruebas pasando.
