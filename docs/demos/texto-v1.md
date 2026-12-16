# Demo · Prototipo en texto v0 de «Un año en Castrolandín», etapas 2 a 4: la asamblea, la comida y guardar la partida

_Antía, 16-12-2026. Etapa 3 en la rama `claude/texto-v0-etapa3`. Decisiones técnicas: [0028](../decisiones/0028-asamblea-etapa-2.md) (etapa 2) y [0030](../decisiones/0030-texto-etapa-3.md) (etapa 3). Etapa anterior: [texto-v0.md](texto-v0.md)._

## Lo nuevo de la etapa 4: guardar y cargar

_ADR [0033](../decisiones/0033-texto-guardar-y-cargar.md), rama `claude/texto-v0-etapa4`; provisionales P160–P163._

- **`guardar otono`** guarda la partida en `otono.partida`, en la carpeta desde la que juegas (sin nombre, en `castrolandin.partida`). Si ya existe, la sobrescribe.
- **`cargar otono`** vuelve a ella desde dentro del juego (lo que no hayas guardado se pierde), y **`galsim_texto --cargar otono.partida`** la abre al arrancar, sin volver a simular la fundación. La semilla y los tamaños salen del archivo.
- Tras cargar, el parte sigue desde el día guardado, con la tabla de lo que se hace hoy entera, y tus órdenes siguen en `ordenes-partida.json`, así que la partida se puede repetir como siempre.
- Si el archivo no existe, no es una partida, es de otra versión o está dañado, el juego lo dice y no carga nada (dentro del juego, sigues en la partida de antes).

**Cómo probarlo:**

```bash
./build/debug/sim/galsim_texto
> seguir
> seguir          # víspera del otoño
> proponer bellota b
> guardar otono
> seguir
> huella          # apunta la huella
> fin
./build/debug/sim/galsim_texto --cargar otono.partida
> seguir
> huella          # la misma que antes
```

**En qué fijarse:** la huella sale igual jugando de corrido que guardando, saliendo y cargando (lo comprueba la prueba `texto_guardar` con el año entero de `un_ano.txt`), y la propuesta que dejaste en cola antes de guardar se vota igual.

## Lo nuevo de la etapa 3

- **Menos frases repetidas.** Si tres casas o más dicen lo mismo, se dice una vez: «Las nueve casas: «Mi casa sigue sin techo…»». Ya no sale la línea de cifras (apoyo y umbrales); está en la vista de pruebas (`--pruebas`).
- **Sondear ya no es leer la mente.** Las casas que te escuchan «bastante» o «mucho» te dicen su postura y sus razones; las que te escuchan «poco», solo su postura; las que menos, «no te lo dice». El resultado probable se da en tres palabras: **Saldrá**, **Va justo** o **Pinta mal**. Lo que vota la asamblea sigue siendo exacto.
- **La rebaja en palabras:** «SALE, PERO A MEDIAS: la mitad de los brazos a las cabañas y la otra mitad al campo.»
- **Quién encabeza cada casa** sigue la decisión 0012: el hombre de la generación mayor; si muere, su viuda mientras pueda trabajar; después, el hijo o la hija casados. En 200 partidas, el **12,4 %** de las casas las encabeza una mujer (objetivo, 10–30 %). Quien pasa a encabezar una casa hereda la confianza de la casa, pero tiene su propio carácter.
- **La muerte de un niño dice su causa como la diría la gente** («de unas fiebres», «de unas diarreas», «de un mal de pecho»), según la edad y la estación, con la tabla de Iria. No es un diagnóstico y no cambia nada de la simulación.
- **Nadie se llama como su madre o su padre** («Albura, hija de Albura» se leía como una errata; Iria). Por eso cambian los nombres de las partidas y la huella final.
- «Me fío de tu juicio» en vez de «Hasta ahora nos has aconsejado bien»; «(y 1 hila mientras tanto)»; cada asamblea sale en el parte aunque no lleves nada («la asamblea sigue con lo de siempre»), y desde el segundo parte, en vez de la tabla del día entera, una línea con **lo que cambió** («ahora sí: Segar y trillar; ya no: Sembrar y escardar»). La tabla entera, con `hoy`.

## Qué es

**Asamblea, primera versión: se vota de verdad, pero todavía no se cumple.** La víspera de cada asamblea (el día de la llegada y la víspera del primer día de cada estación) el juego se para y te enseña las casas que votan y el menú de propuestas de la estación. Puedes **sondear** una propuesta (ver qué piensa cada casa, con sus razones, y qué saldría) y **proponerla**, con o sin insistir. Al día siguiente la asamblea vota: cada casa toma postura según sus brazos, sus niños, su carácter y lo que se fía de ti, y la propuesta sale, sale con rebaja, se aplaza o no sale. **Insistir** da más peso a tu voz, pero las casas que estaban en contra te escuchan menos desde ese momento, también en las propuestas siguientes.

**Lo que aún no hay:** las normas aprobadas no cambian todavía nada en el castro (el juego lo dice: «esta versión todavía no la aplica: llegará con la comida»). Tampoco hay comida, cabañas ni ganado por casa: mientras no existan, todas las casas «no tienen techo» el primer año, ninguna «va corta de comida» y todas tienen el mismo ganado (provisional P91). Por eso las asambleas se parecen bastante de un año a otro; la comida las hará más variadas.

## Cómo jugarlo

```bash
cmake --preset debug && cmake --build --preset debug
./build/debug/sim/galsim_texto                                        # jugar con el teclado
./build/debug/sim/galsim_texto --guion sim/tests/guiones/un_ano.txt   # ver un año ya jugado, con cuatro asambleas
```

En Windows, igual que en la etapa 1 ([texto-v0.md](texto-v0.md)), sin probar todavía.

### Qué escribir

| Comando | Qué hace |
|---|---|
| `seguir` | avanza hasta la víspera de la siguiente asamblea (`estacion` hace lo mismo) |
| `dia 5`, `semana 2` | avanzan días o semanas, pero se paran en la víspera de una asamblea si la cruzan |
| `asamblea` | las casas que votan y el menú de la próxima asamblea («·» = lo que harían sin ti) |
| `sondear racion b` | qué piensa cada casa de la opción b de la ración y qué saldría; no cambia nada |
| `sondear racion b insistir` | lo mismo si insistes, con la confianza que perdería cada casa |
| `proponer racion b` | lleva la propuesta a la próxima asamblea (`... insistir` para insistir) |
| `mis-ordenes` | qué fue de tus propuestas y las normas aprobadas |
| `gente` | quién vive en cada castro, casa por casa, y cuánto te escucha cada casa |
| `hoy` | lo que se hace hoy en Castrolandín, franja a franja (el parte solo dice lo que cambió) |
| `guardar [nombre]`, `cargar [nombre]` | guarda la partida en `nombre.partida` o vuelve a ella (etapa 4) |
| `agenda`, `parte`, `huella`, `fin` | como en la etapa 1 |

Con `galsim_texto --pruebas`, el sondeo es exacto (todas las razones, las cifras y el resultado justo).

Un año completo: `seguir` cuatro veces y `dia` una vez más.

## Una partida de ejemplo (semilla 42, el guion `un_ano.txt`)

El día de la llegada (20 de marzo), el parte enseña las 9 casas de Castrolandín y el menú de primavera. Sondeamos «el campo primero» (opción c de `techo`): todas en contra y «Pinta mal». Insistiendo, «Va justo», a cambio de entre 6 y 11 puntos de confianza por casa. Lo proponemos insistiendo, y también la ración prudente y pedir la yunta. Al día siguiente:

```
ASAMBLEA DE PRIMAVERA · 21 de marzo de 300 a. C.
  «¿Techo o campo primero?»: El campo primero; las cabañas, tras sembrar el mijo (insististe)
  → SALE, PERO A MEDIAS: la mitad de los brazos a las cabañas y la otra mitad al campo. (Esta versión todavía no la aplica: llegará con el trabajo.)
     Las nueve casas: «Mi casa sigue sin techo, y esto lo retrasa.»
     Cinco casas (Reburrus, Vecius, Deocena, Camalus y Medamus): «Más vale ir con cuidado.»
     Tres casas (Alluquius, Burnus y Veroblius): «Tanto cuidado nos hará perder el año.»
     Reburrus [7]       en contra · peso 1,0 · te escucha poco · pierde 7 de confianza
     ...
     Boutius [59]       en contra · peso 1,0 · te escucha bastante «Me fío de tu juicio.» · pierde 8 de confianza
     ...
     Tu voz             a favor · peso 3,1 (insistiendo) · te escuchan bastante de media
```

Esa insistencia se paga todo el año: en la víspera del verano casi todas las casas te escuchan «poco», y el sondeo del esfuerzo en la siega ya solo te da su postura, sin razones. En invierno la obra común (fosas para grano, un tramo) **se aplaza**. Por el camino, el parte cuenta las muertes de niños con su causa («muere Reburra, a las 8 semanas de nacer, en Castrolandín, de unas fiebres»).

## En qué fijarse

1. **¿Se lee mejor la asamblea?** Frases agrupadas, rebajas en palabras y sin cifras.
2. **¿Sondear se siente como una apuesta?** Con poca confianza sabes menos, y «Va justo» puede salir de cualquier forma.
3. **¿Insistir se siente caro?** Con 200 partidas medidas, insistir en todo deja la confianza media en 10 de 100 al final del año (en el 99,5 % por debajo de «poco»), y además te deja a ciegas.
4. **¿Las causas de muerte de los niños suenan respetuosas?** Son una frase, como la diría la gente.
5. **El parte de cada día:** solo dice lo que cambió desde el anterior; `hoy` enseña la tabla entera.
6. **Lo que aún falla, y se sabe:** de las 28 opciones del menú, 18 dan casi siempre el mismo resultado. No se arregla con números: lo arreglará la comida, que dará a cada casa su situación (Roi, `asamblea-datos.md` §10.1).

## Comprobaciones automáticas

- `ctest`: `texto_guardar` juega `un_ano.txt` de corrido y, aparte, hasta la mitad, guarda, sale, carga y sigue: misma huella y mismas órdenes (etapa 4). `texto_repeticion` juega `un_ano.txt` (cuatro asambleas) y comprueba que la repetición da la misma huella; `test_assembly.cpp` comprueba los datos, los días de asamblea, que la votación es la que dijo el sondeo de la víspera, los rechazos, el coste de insistir y que guardar y cargar en la víspera sigue igual.
- `test_text_game.cpp` comprueba las frases agrupadas, lo que dice cada casa según la confianza, las rebajas en palabras, la asamblea sin propuestas, la vista de pruebas y la línea de lo que cambió; `test_death_causes.cpp`, la tabla de Iria; `test_naming.cpp`, que nadie se llama como su progenitor del mismo sexo.
- `galsim_assembly_criteria --semillas 200 --comprobar`: las cifras de la asamblea frente a los criterios de P97 y las casas encabezadas por mujeres; la variedad por opción sale como «pendiente de la comida» (ver el ADR 0030).
