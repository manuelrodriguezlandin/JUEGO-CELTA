# Demo · Prototipo en texto v0 de «Un año en Castrolandín», etapa 2: la asamblea

_Antía, 16-12-2026. Rama `claude/texto-v0-etapa2`. Decisión técnica: [0028](../decisiones/0028-asamblea-etapa-2.md). Etapa anterior: [texto-v0.md](texto-v0.md)._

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
| `agenda`, `parte`, `huella`, `fin` | como en la etapa 1 |

Un año completo: `seguir` cuatro veces y `dia` una vez más.

## Una partida de ejemplo (semilla 42, el guion `un_ano.txt`)

El día de la llegada (20 de marzo), el parte enseña las 9 casas de Castrolandín y el menú de primavera. Sondeamos «el campo primero» (opción c de `techo`): las nueve casas están en contra («Mi casa sigue sin techo, y esto lo retrasa.») y no saldría. Insistiendo, saldría con rebaja, pero cada casa perdería entre 6 y 11 puntos de confianza. Lo proponemos insistiendo, y también la ración prudente y pedir la yunta:

```
ASAMBLEA DE PRIMAVERA · 21 de marzo de 300 a. C.
  «¿Techo o campo primero?»: El campo primero; las cabañas, tras sembrar el mijo (insististe)
  → SALE ADELANTE CON REBAJA: % de los brazos de cada casa sin techo que va a su cabaña, 50. (Esta versión todavía no la aplica: llegará con el trabajo.)
     Reburrus [7]       en contra · peso 1,0 · te escucha poco «Mi casa sigue sin techo, y esto lo retrasa.» «Más vale ir con cuidado.» · pierde 7 de confianza
     Alluquius [18]     en contra · peso 1,0 · te escucha poco «Mi casa sigue sin techo, y esto lo retrasa.» «Tanto cuidado nos hará perder el año.» · pierde 11 de confianza
     Burnus [43]        en contra · peso 1,6 · te escucha bastante «Mi casa sigue sin techo, y esto lo retrasa.» «Tanto cuidado nos hará perder el año.» · pierde 8 de confianza
     ...
     Tu voz             a favor · peso 3,1 (insistiendo) · te escuchan bastante de media
```

Esa insistencia se paga todo el año: en la víspera del verano la mayoría de las casas ya te escucha «poco», y en invierno la obra común (fosas para grano, un tramo) **se aplaza** («Es mucho trabajo para los brazos que tenemos.»). Al final, `mis-ordenes` lista lo que salió y las normas aprobadas, todas con la marca de que esta versión aún no las aplica.

## En qué fijarse

1. **¿Se entiende por qué vota cada casa?** Dos frases por casa, su peso y cuánto te escucha. Las frases son de Roi, revisadas por Iria.
2. **¿Insistir se siente caro?** Con 200 partidas medidas, insistir en todo deja la confianza media en 10 de 100 al final del año (en el 99,5 % por debajo de «poco»).
3. **¿El ritmo de paradas es el bueno?** `seguir` te lleva de víspera en víspera; `dia` y `semana` ya no se saltan una asamblea sin querer.
4. **El parte de cada día** (cambios de Roi): los pequeños van aparte, los de 6 a 11 años que descansan «juegan» y la hilatura sale como «(y 7 hilan mientras tanto)».

## Comprobaciones automáticas

- `ctest`: `texto_repeticion` juega `un_ano.txt` (cuatro asambleas) y comprueba que la repetición da la misma huella; `test_assembly.cpp` comprueba los datos, los días de asamblea, que la votación es la que dijo el sondeo de la víspera, los rechazos, el coste de insistir y que guardar y cargar en la víspera sigue igual.
- `galsim_assembly_criteria --semillas 200`: las cifras de la asamblea frente a los objetivos de §6 (ver el ADR 0028).
