# Memoria de antia-programacion

Notas propias entre sesiones: lo que el director me dice directamente y lo que me sirve recordar. Lo que ya está en docs/ no se copia aquí.

## Aprendido
- Hay pruebas que leen la partida guardada por posición fija (test_settlements: home del último fundador = `size-12`; test_robustness busca el blob de demografía por su nombre). Al añadir secciones al formato, revisarlas.
- Para no tocar las huellas de oro al añadir estado nuevo al mundo: que solo entre en la huella cuando no está vacío (así se hizo con la cola de órdenes, ADR 0022).
- Sistemas opcionales (patrón de la agenda, ADR 0026): registrarlos siempre, apagados; `has_state()` false los saca de la huella y `World::load` acepta partidas sin ellos. Así no cambian huellas ni se rompen partidas.
- Coste: medir siempre con `galsim --castro 150 --years 50` en release; `People::children_of` recorre a todos los que vivieron (evitarlo en bucles diarios: construir listas de hijos vivos una vez por día).
- El sanitize de GCC avisa (-Wsign-conversion) de `(uint8 >> size_t) & 1U` que el debug no ve: castear a unsigned. El clang local no trae el runtime de ASan: sanitize local con GCC, la CI lo hace con clang.
- Huellas: un `hash_mix` por campo; empaquetar con desplazamientos en un u64 pierde lo primero (QA H1 de la agenda).
- `std::vector<std::optional<T>>` grande por día cuesta (se pone a cero entero): reservarlo solo cuando haga falta. Un `Fixed` dividido en un bucle caliente se cambia por `uniform_int(1, n) > k`.
- Las pruebas de texto sobre `data/` deben quitar `\r` (la CI de Windows usa CRLF).
- `submitted_day` entra en la huella de las órdenes: repetir una partida jugada día a día exige enviar cada orden el mismo día (`"enviada"` del guion, `play_order_script`; ADR 0027). Cualquier front-end nuevo graba así sus órdenes.
- Prototipo en texto: `galsim_texto` (lógica en `galsim_text`, pruebas sin teclado); la prueba `texto_repeticion` (cmake -P) compara la huella de la partida, de `--repetir` y de `galsim --agenda --ordenes`.
- Asamblea (ADR 0028): sondeo = votar en una copia tras las propuestas ya en cola ese día; la prueba exige igualdad con la decisión real. Ojo con las edades: las órdenes se aplican con la fecha ya avanzada, así que el sondeo calcula casas y edades para el día de la asamblea, no para hoy.
- Las casas provisionales cambian de número cuando muere su miembro menor: el estado «por casa» se guarda por persona (en todos los miembros).
- MSVC: nada de `fopen` en pruebas (C4996 con /WX); usar ifstream.
- Etapa 3 (ADR 0030): para cambiar el formato del bloque de un sistema sin subir `kSaveFormatVersion`, añadir la sección nueva al final y aceptar el bloque viejo si termina antes (`in.at_end()`); no escribirla si está vacía, para que el bloque sin estado no cambie (test_robustness mide tamaños fijos).
- Las pruebas que guardan `provisional_households` de un día y luego avanzan deben acotar los ids nuevos (ASan lo pilló: los recién nacidos quedan fuera del vector).
- Sanitize completo tarda ~5 min de ctest en local: lanzarlo en segundo plano y esperar con un bucle sobre su salida.

- Comida (ADR 0031, 16-12): generador de `comida.json`/`clima.json` era un script de scratchpad; editar los JSON a mano (o regenerar) y volver a pasar `validar_datos.py`. `certeza: "debatido"` exige `fuentes`; las tablas de equilibrio sobre base debatida van como `equilibrio`.
- Cargar una partida en un mundo que ya corrió: todo índice derivado debe reiniciarse en `load` (bug de NamingSystem cazado así). Probar siempre cargando en un mundo con otra semilla, no en uno recién creado.
- `galsim_food_criteria` completo en release: ~2,5 min (C3 con 500 pares domina). C3a/C3c acoplados: ventana de `mortalidad_hambre_k` ≈ 1,5–1,8.
- Un sistema que lee el registro del día (`between(hoy, hoy)`) y se llama dos veces debe saltarse lo ya leído (dotación de recién llegados duplicada).
- El scratchpad lo comparten otras sesiones: nombres de archivo propios (`antia_*`). Antes de numerar un ADR o una P, mirar todas las ramas remotas (`git ls-tree` de `docs/decisiones/`): la 0034 ya estaba cogida.
- Guardar en el texto (ADR 0033): sobre `GTXT` + `World::save`; `World::load` no acota `days_elapsed` (el sobre sí, 1000 años). Fiestas con `franjas` deben respetar edad mínima, fuerza y `near_home_only` como `workable`.
- Habilidades (ADR 0037, 16-12): la caza no existe en el núcleo (solo `cazar_pescar` en la agenda); el primer efecto fue la siega con lluvia × rendimiento en Campo. La agenda da muchísimas horas a moler, cocinar e hilar (700–1800 h/año a las mujeres) y poquísimas a la caza (~100 h/año a los hombres): eso, no las fórmulas, es lo que mueve M1/M2. `galsim_skill_criteria --practica` mide las horas para calibrar `inicio`.
- `--coste` de las herramientas: medir con y sin el sistema sin la instrumentación de la herramienta (al principio salía +69 % por culpa de los mapas de la propia herramienta; real, +19 %). Ordenar con claves empaquetadas en u64, no con tuplas y lambdas.
- La huella de oro de la fundación con un sistema nuevo apagado debe seguir siendo la anterior: añadir esa comprobación en la prueba del sistema.
- Fluidez (ADR 0041, 16-12): `galsim_bench --perfil` (observador del mundo) dice qué sistema pesa; `--castro N --sistemas` destapa lo cuadrático que 28 personas esconden. Para comparar huellas y tiempos, compilar `galsim_bench` sobre `origin/main` en un worktree del scratchpad (copiando solo el bench y el observador). Xoán renderiza en paralelo: medir 3 veces y quedarse con lo mejor; gprof (build `-pg` aparte) y callgrind con `--toggle-collect` para líneas calientes.
- Ojo, patrón cuadrático típico del núcleo: «por cada persona/familia necesitada, recorrer a todos los vivos» (huérfanos, hogar de apoyo, maestros). Solución exacta: bajar desde los antepasados (`Descendants`) o índices por grupo, con `assert` del recorrido antiguo en debug.
- La campaña (etapa 1) se aparcó por la decisión 0040 del director antes de escribir código: la rama local `claude/campana-etapa1` no tiene nada. El análisis útil: los 5,1 ha «de llegada» = personas × 0,28 × 0,7 (`parte_sembrada_inicial`); los 7,3 ha = personas × 0,28, van por persona, no por casa; la siembra la hace la comida el día 297, no al final del calendario; un efecto que mude gente debe aplicarse al empezar el día (la comida lee las mudanzas del registro del día en su `on_day`).
- Construcción etapa 1 (ADR 0043, 16-12): `requires` es palabra clave de C++20 (no vale como campo). La agenda lee `plan_view()` y aplica la norma 100 con su flujo; sin construcción, `obra_casa` = `castro_nuevo` (así no cambian las huellas sin ella). `galsim_build_criteria` completo en release: ~45 s. Las casas provisionales se juntan (bodas, huérfanos) y arrastran dos cabañas: cualquier sistema con «una cosa por casa» debe decidir qué pasa al fusionarse. `docs/diseno/objetos-e-inventario.md` no existía aún el 16-12.
