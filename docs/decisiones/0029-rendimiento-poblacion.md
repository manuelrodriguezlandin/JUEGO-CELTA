# 0029 · Rendimiento: fuera el coste al cuadrado de la demografía y los nombres

- **Tipo:** técnica
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/rendimiento` hasta que Breogán la integre)

## Contexto

En la primera reunión del estudio (diario, 15-12) Antía midió que el coste del núcleo crecía con el cuadrado de la población: **15 000 personas, 42 s**. La cifra sale de `galsim --seed 42 --years 100 --castro 15000` en release (medida de nuevo hoy: 42,5 s de reloj y 88 838 personas registradas, 19 463 vivas al final). El listón (fila 10 de `ESTADO.md`) pide «15 000 personas en mucho menos de 42 s» y una prueba de rendimiento. La CI de GitHub está parada, así que la prueba se lanza en local.

## Qué era cuadrático (perfil con gprof, castro de 5 000 y de 15 000)

| Sitio | Coste | Peso en el perfil |
|---|---|---|
| `NamingSystem::name_newcomers` | en cada nacimiento recorría todos los ids anteriores dos veces: hermanos vivos (desde el id del padre) y cohorte (mismo castro y sexo, ±15 años) | 62 % |
| `DemographySystem::on_day` | tres recorridos de todos los vivos cada día (muertes, partos, búsqueda de pareja) | 20–38 % |
| `DemographySystem::seek_partner` | por cada mujer que busca pareja, todos los vivos, con `Ancestry`, parentesco y regla de parientes políticos para cada varón | 10–64 % (según lo anterior) |
| `People::kill` (`can_die_on`) | en cada muerte recorría todos los ids posteriores buscando hijos nacidos después | 15–45 % al final |

## Decisión

Índices **derivados**: no se guardan, no entran en la huella y se reconstruyen tras cargar. El resultado es **idéntico** al de antes (mismo orden, mismos desempates, mismo azar); en las compilaciones de depuración el código compara el atajo con el recorrido completo antiguo (`assert`), así que las pruebas de debug y sanitize vigilan la equivalencia en cada día simulado.

1. **Nombres** (`naming.cpp`): `children_of_` (hijos por padre o madre, ordenados) para los hermanos, y `by_birth_` (pares fecha de nacimiento e id, ordenados) para consultar solo la ventana de ±15 años. Además, la cohorte deja de recorrerse en cuanto todos los nombres de la lista están tomados, porque entonces el sorteo solo evita a los hermanos (regla de siempre: «mientras quede algún nombre libre»).
2. **Agenda de vencimientos** de la demografía: tres colas de prioridad (muerte, parto, pareja) de pares (día, id). Cada escritura de un día la apunta; las entradas viejas se descartan al sacarlas aplicando la misma condición que el recorrido (vivo, día ≤ hoy y, para la pareja, sin pareja). Los que siguen pendientes tras actuar se vuelven a apuntar. Los vencidos se tratan en orden de id, como antes.
3. **Búsqueda de pareja:** índice `single_men_` de varones vivos sin pareja ordenado por (fecha de nacimiento, id); se consulta solo la ventana del límite de edad más ancho. Los candidatos se ordenan por (diferencia, id) y el parentesco y la regla de parientes políticos se calculan en ese orden hasta el primer candidato normal. Lo de «un hombre normal fuera del límite de edad hace que ella espere» solo se calcula cuando hace falta (no hay candidato normal y sí uno de último recurso). Es la misma elección que recorrer a todos los vivos en orden de id.
4. **Muertes** (`people.cpp`): `latest_birth_` guarda el último día de nacimiento registrado; una muerte en ese día o después no puede preceder al nacimiento de un hijo, así que no se recorren los ids posteriores. La carga de una partida reconstruye la lista de vivos de una pasada en vez de borrar uno a uno.
5. **Prueba de rendimiento:** `galsim_bench` (`sim/apps/galsim_bench/`), castro de 15 000 fundadores durante 100 años con los datos reales, medido con reloj (montaje incluido) y comparado con un tope generoso de **20 s**. Prueba de ctest `rendimiento_castro_15000` con etiqueta `lento`, registrada solo en compilaciones optimizadas (Release, RelWithDebInfo; en Visual Studio, con `CONFIGURATIONS`), porque en debug se mediría la comprobación de equivalencia:

   ```bash
   cmake --preset release && cmake --build --preset release && ctest --preset release -L lento
   ```

## Medidas (release, GCC, contenedor de la nube de 4 núcleos; «Tiempo real» de `galsim`, sin el montaje)

| `--castro` (100 años, semilla 42) | Personas (vivas) | Antes | Después | Huella (igual antes y después) |
|---|---|---|---|---|
| 150 | 981 (204) | 19,5 ms | 3,4 ms | `9a4fbb9e5059369c` |
| 1 000 | 5 881 (1 267) | 193 ms | 23 ms | `bf7d10ecc230bdbc` |
| 3 000 | 18 639 (3 950) | 1 441 ms | 98 ms | `d4f4575dac7788a0` |
| 5 000 | 29 775 (6 222) | 3 776 ms | 229 ms | `cfca753f54e79de2` |
| 15 000 | 88 838 (19 463) | 39 065 ms (42,5 s de reloj) | 1 374 ms (1,4 s de reloj) | `9c29ec91ddc6051c` |

La partida de la fundación (`--alto 70 --grupo 28`, 50 años; y `--alto 150 --grupo 40`, 80 años, semillas 1–3) da la misma huella antes y después. Las huellas de oro (`test_golden.cpp`) no cambian.

## Consecuencias

- 15 000 personas: de 42,5 s a 1,4 s (unas 30 veces menos). Sigue habiendo algo de crecimiento por encima de lo lineal (de 3 000 a 15 000, ×14): la ventana de solteros de la búsqueda de pareja crece con el castro y `People::mark_dead` borra de un vector ordenado. Con castros del tamaño documentado (cientos de personas) es irrelevante; si el mundo vivo llega a cientos de miles de personas detalladas, lo siguiente es partir los índices por asentamiento.
- Las compilaciones de depuración son algo más lentas que antes en castros grandes por las comprobaciones de equivalencia; no afecta a la versión optimizada ni al PC.
- Un sistema nuevo que escriba los días de `Track` tiene que llamar a `schedule` (el `assert` de debug lo detecta si se olvida).
