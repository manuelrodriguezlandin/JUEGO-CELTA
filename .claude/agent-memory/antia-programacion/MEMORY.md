# Memoria de antia-programacion

Notas propias entre sesiones: lo que el director me dice directamente y lo que me sirve recordar. Lo que ya está en docs/ no se copia aquí.

## Aprendido
- Hay pruebas que leen la partida guardada por posición fija (test_settlements: home del último fundador = `size-12`; test_robustness busca el blob de demografía por su nombre). Al añadir secciones al formato, revisarlas.
- Para no tocar las huellas de oro al añadir estado nuevo al mundo: que solo entre en la huella cuando no está vacío (así se hizo con la cola de órdenes, ADR 0022).
- Sistemas opcionales (patrón de la agenda, ADR 0026): registrarlos siempre, apagados; `has_state()` false los saca de la huella y `World::load` acepta partidas sin ellos. Así no cambian huellas ni se rompen partidas.
- Coste: medir siempre con `galsim --castro 150 --years 50` en release; `People::children_of` recorre a todos los que vivieron (evitarlo en bucles diarios: construir listas de hijos vivos una vez por día).
- El sanitize de GCC avisa (-Wsign-conversion) de `(uint8 >> size_t) & 1U` que el debug no ve: castear a unsigned. El clang local no trae el runtime de ASan: sanitize local con GCC, la CI lo hace con clang.
