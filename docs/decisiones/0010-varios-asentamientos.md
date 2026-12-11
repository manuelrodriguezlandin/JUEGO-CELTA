# 0010 · Varios asentamientos en el núcleo

- **Tipo:** técnica (con dos reglas provisionales de equilibrio que se sustituirán por el diseño de H1.1)
- **Fecha:** 2026-12-11
- **Estado:** aceptada

## Contexto

El director decidió ([0009](0009-rondas-3-y-4-personas-castrolandin-y-alimentos.md)) que la partida empieza con la llegada a Castrolandín de un grupo de Alto do Castro, y que Alto do Castro se simula **entero y en paralelo**, con las mismas reglas. Hasta ahora el núcleo solo conocía una comunidad sin nombre: todas las personas vivían «en ninguna parte» y cualquier hombre libre del mundo podía ser pareja de cualquier mujer.

## Decisión

1. **Registro de asentamientos** (`sim/include/galsim/settlements.hpp`), con las mismas garantías que el de personas:
   - identificadores densos que no se reutilizan (0 = ninguno);
   - los abandonados se conservan;
   - cada registro se valida al añadirlo y al cargarlo.
   
   Cada asentamiento guarda solo hechos: nombre, día de fundación y asentamiento de origen de sus fundadores. Tierras, casas, reservas y relaciones serán sistemas aparte.
2. **Residencia de cada persona:** `Person::home`. Se nace en el asentamiento de la madre. Los muertos conservan el último. Cualquier cambio pasa por el mundo, que lo valida y lo anota:
   - `World::add_settlement`: asentamientos que ya existen al empezar, sin suceso;
   - `World::found_settlement`: suceso `kSettlementFounded`;
   - `World::move_person(persona, destino, motivo)`: suceso `kMove`, con el origen y el motivo (unión, hijo que sigue a su padre o madre, fundación).
3. **Sucesos nuevos** (`event_kinds.hpp`, solo añadidos):
   - `kUnion`: se forma una pareja, con el asentamiento donde vive;
   - `kSettlementFounded`;
   - `kMove`.
   
   Toda unión queda en el registro, lo que sirve para las biografías y para explicar cada mudanza (criterio de H1.6).
4. **Demografía de fondo con varios asentamientos** (sustituye en parte la regla mínima de 0007):
   - **A quién elige.** La mujer elige al hombre de edad más cercana a la preferida, pero uno de otro asentamiento cuenta como si estuviera `penalizacion_pareja_otro_asentamiento` años más lejos (2, equilibrio). Así las uniones con el castro vecino son frecuentes sin ser la norma, como propone `docs/diseno/personas.md` §8. Con 42 y 28 personas, en 40 años, 16 de 50 uniones fueron entre los dos castros.
   - **Dónde viven.** La pareja de dos asentamientos vive en el de ella con probabilidad `residencia_con_la_mujer` (0,5) o en el de él en otro caso. Es un valor neutro porque no se sabe dónde vivían las parejas (`sociedad-y-demografia.md` §3). La tendencia que el códice explicará se decide con el diseño de personas (0009 §3).
   - **Quién se muda.** Quien se muda lleva consigo a sus hijos menores de `edad_dependencia` (14 años, el comienzo de la juventud en la propuesta de etapas).
   
   Sin asentamientos (pruebas antiguas) el comportamiento es idéntico al de antes.
5. **Partida guardada versión 4:**
   - lleva el registro de asentamientos y la residencia de cada persona;
   - rechaza residencias que no existen y asentamientos fundados en el futuro.
   
   La huella del mundo incluye ambos.
6. **Fronteras:**
   - `setup_castro` registra el castro como un asentamiento («Castro» por defecto);
   - la interfaz C gana tres funciones aditivas (`galsim_world_settlement_count`, `galsim_world_settlement_name`, `galsim_world_person_home`); la versión sigue en 1;
   - la exportación JSON añade `asentamientos` y el campo `asentamiento` de cada persona.

## Alternativas descartadas

- **Un mundo por asentamiento.** Más sencillo de aislar, pero las parejas, los parientes y las epidemias entre castros necesitan personas que puedan pasar de uno a otro sin copiar ni duplicar registros.
- **La residencia como sistema aparte.** Saber dónde vive cada persona es tan básico como su madre o su fecha de nacimiento; todos los sistemas lo necesitan (comida, trabajo, crisis, epidemias por contacto).

## Pruebas

- Registro: reglas de alta, guardar y cargar, y rechazo de datos corruptos.
- Mundo:
  - residencia al nacer, mudanzas con su suceso, motivo y origen;
  - los muertos no se mudan;
  - guardar → cargar → continuar idéntico con dos asentamientos;
  - rechazo de residencias inexistentes.
- Demografía:
  - las parejas vivas comparten asentamiento;
  - los niños menores de 14 años viven con su madre viva;
  - determinismo;
  - sin asentamientos, nadie se muda.
- **Prueba de oro nueva:** dos asentamientos (42 + 28 personas, 30 años) con los datos reales, que debe dar la misma huella en GCC, Clang y MSVC. Las dos pruebas de oro anteriores cambian de huella a propósito; la población es idéntica (312 personas, 142 vivas en el castro de oro).

## Situación de partida: la fundación de Castrolandín (añadido el 11-12)

`create_founding(semilla, año, datos, opciones)` en `scenario.hpp`; en la línea de comandos `--alto N --grupo M --historia A`, y en la interfaz C `galsim_world_create_founding`.

1. **Historia previa.** Alto do Castro se simula `historia` años (30 por defecto) antes del 300 a. C. con las mismas reglas que la partida. Así hay padres, hermanos, viudas y primos reales. Empieza un poco más pequeño (≈ +0,5 % anual sin crisis) para acabar cerca del tamaño pedido.
2. **Repetición reproducible.**
   - La historia es azarosa: tras 30 años, 60 personas dan 66 ± 14.
   - Si no termina a menos de un 10 % de los tamaños pedidos (como mínimo, 2 personas), se prueba otra historia, con una semilla derivada de la de la partida y del número de intento. Misma semilla, mismo mundo.
   - Tras 64 intentos se usa la más cercana y se avisa.
   - Con 70 y 28, las 20 semillas de prueba cuadran, casi siempre en pocos intentos.
   - Escoger historias por su tamaño final condiciona un poco su demografía; con una banda del 10 % alrededor de lo esperable, el sesgo es pequeño.
3. **Salida en primavera.** El primer día de primavera del año de inicio (20 de marzo), un grupo sale de Alto do Castro y funda Castrolandín: suceso `kSettlementFounded` y una mudanza `kFounding` por persona. La partida empieza ese día.
4. **Quién se va: familias enteras.** Es una regla provisional, reconstrucción del estudio, pendiente del visto bueno de `personas.md` §10.
   - **Qué es una familia:** una pareja, o un padre o una madre sin pareja, con sus hijos menores de `edad_dependencia`; un adulto sin hijos pequeños es una familia de uno.
   - **Quién puede irse:** las familias en las que la mujer de la pareja, o el adulto solo, tiene menos de 40 años. Los adultos solos, solo desde los 18. Las segregaciones las encabezan familias jóvenes.
   - **Cómo se eligen:** al azar hasta llegar al tamaño del grupo sin pasarse.
   - **Los huérfanos** se quedan con la comunidad.
5. **Tamaños provisionales.** Por defecto, 70 personas antes de la salida (la estimación de Parcero 2000) y 28 que se van: la opción ★ c de la ronda 5. Se cambian con un parámetro cuando el director responda.
6. **Partidas guardadas.** La partida de la fundación se carga en un mundo de castro creado sin personas: los sistemas son los mismos.

**Pruebas:**
- 20 semillas: tamaños, comienzo en primavera, sucesos, familias enteras, todos con nombre y parientes entre los dos castros;
- determinismo; guardar → cargar → continuar;
- opciones inválidas; otros tamaños;
- interfaz C;
- nueva prueba de oro de la fundación más 10 años, con dos intentos, que ejercita la semilla derivada.

## Siguiente paso

- Informe de la partida de la fundación: población de los dos castros, parejas entre ellos y mudanzas.
- Cuando el director responda la ronda 5, fijar los tamaños.
