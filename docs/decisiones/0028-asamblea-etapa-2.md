# 0028 · Prototipo en texto, etapa 2: la asamblea

- **Tipo:** técnica
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/texto-v0-etapa2` hasta que Breogán la integre)

## Contexto

La etapa 1 (ADR 0027) dejó el armazón de `galsim_texto`: las 13 propuestas de la asamblea llegaban al núcleo y se rechazaban con `kNoSystemYet`. Roi ha cerrado los datos y la cuenta exacta de la votación en `docs/diseno/asamblea-datos.md` (P89–P96), sobre §2.3, §3.2 y §4.1 de «Un año en Castrolandín». Iria revisó las frases (cuatro cambios, ya aplicados). Esta etapa hace que la asamblea vote de verdad, con su coste en confianza, aunque las normas aprobadas todavía no se cumplan (P92).

## Decisión

1. **Datos: `data/asamblea.json`** (esquema `asamblea`), el JSON de §6 de Roi con las cuatro frases de Iria y **8 parámetros más** para no dejar números sueltos en el código: las constantes de las fórmulas de los indicadores (`brazos_fuerza_minima` 0,3, `pocos_brazos_umbral` 1,5, `pocos_brazos_escala` 2, `ninos_edad` 6, `ninos_factor` 2) y los sustitutos de P91 (`sustituto_sin_techo` 1, `sustituto_poca_comida` 0, `sustituto_ganado` 0,5). Son los mismos números que Roi escribió en las notas, ahora con nombre. Fuente nueva `decision_asamblea` en `fuentes.json`. Cargador `load_assembly` / `assembly_from_json` (`sim/include/galsim/assembly.hpp`) y su gemelo `check_assembly` en `tools/validar_datos.py` (lista `ASSEMBLY_PARAMETERS` con unidad y rango, igual que `kParameters`). Reglas: cada parámetro una vez y en su rango; los cinco indicadores con sus códigos fijos; una frase para cada (razón, cuál, signo) que la votación puede enseñar (las 23); una propuesta por cada tipo 100–112, con estaciones conocidas, de 1 a 3 parámetros, una sola opción por defecto (sin rebaja ni pesos) y cantidades en rango que distingan las opciones entre sí y de la de por defecto; la rebaja, distinta de su opción.
2. **`AssemblySystem`** (`sim/src/assembly.cpp`), registrado en todo castro detrás de la agenda (`setup_castro`, `create_founding`), con el castro del jugador (`set_player_settlement`: el fundado, o el del castro de `setup_castro`).
   - **Días de asamblea:** el primer día de cada estación y el día siguiente a la fundación del castro (contrato §4.1.5), nunca el día de la fundación. `is_assembly_day`, `next_assembly_day`.
   - **Reclama los tipos 100–112** y valida, en este orden: castro del jugador (`kInvalidTarget`), «insistir» 0 o 1 (`kInvalidParams`), día de asamblea y estación de la propuesta (`kNotPossible`), castro vecino en `yunta` y `ayuda_siega` (`kInvalidTarget`: cualquier otro castro registrado), parámetros iguales a una opción del catálogo que no sea la de por defecto (`kInvalidParams`) y cupo (`kNoRoom`: tres votadas por asamblea y una por tipo; las que se rechazan antes no ocupan sitio). Los dilemas (200–203) siguen en `kNoSystemYet`.
   - **Vota** con la cuenta de §3 de Roi: peso, postura (con la inercia), las dos razones, voz, umbral, rebaja o aplazamiento, coste de insistir (calculado con la postura de antes) y la confianza perdida, que ya cuenta para la siguiente propuesta de la misma asamblea. Todo en `Fixed` y enteros.
   - **Guarda** cada votación (`AssemblyDecision`: opción, si se insistió, resultado, cantidades aprobadas, apoyo, umbral, voz y, por casa, peso, postura, confianza, confianza perdida y razones), también las aplazadas y las rechazadas por la asamblea. Las aprobadas son las normas (`norms()`); **no se ejecutan**.
   - **Sucesos nuevos** (solo se añaden): `kProposalResult` (9: orden, castro, tipo y resultado) y `kTrustChange` (10: cabeza de la casa, orden que lo causó, cambio y causa `trust_cause::kInsisted`). No hay suceso «asamblea celebrada»: sin propuestas no se anota nada, para no cambiar las huellas de las partidas sin órdenes.
   - **Sondeo** (`probe`): solo lectura; vota la propuesta en una copia, después de las propuestas que ya esperan ese día (así coincide con la votación real, también tras insistir en otra). La prueba lo comprueba: la decisión votada es igual a la sondeada la víspera.
3. **Las casas** son las provisionales de la agenda (P93). La regla de 0026 §3 pasa a una función pública, **`provisional_households(world, params, demografía, día)`**, que usan la agenda (mismo resultado: las huellas de oro no cambian), la asamblea y `gente`. El **cabeza** es el hombre de más edad con 16 años o más; si no hay, la mujer de más edad con 16 o más (0012 §3); sin cabeza, la casa no vota. El **carácter** (atrevimiento y generosidad, de −1 a +1) y la **confianza** inicial se sortean con el flujo del cabeza (etiqueta `ASMB`) la primera vez que la casa vota, y se escriben en todos sus miembros: si muere el cabeza, quien la encabece después conserva la confianza de la casa.
4. **Estado y huella:** el sistema no tiene estado hasta la primera votación (`has_state`), así que las partidas sin propuestas conservan sus huellas: **las huellas de oro no cambian**. Partida guardada: un bloque más al final («assembly»); el formato sigue en 6 y las partidas guardadas de antes cargan. Pruebas de determinismo, guardar → cargar → continuar idéntico (guardado la víspera con una propuesta pendiente), robustez de partidas corruptas y de `asamblea.json` corrupto.
5. **Interfaz C** (solo se añade, `GALSIM_API_VERSION` sigue en 1): `galsim_world_next_assembly_day`, `galsim_world_probe_order` (rellena `galsim_probe` y un vector de `galsim_vote`) y `galsim_world_assembly_phrase`. Tamaños fijados en `c_api_smoke.c` (40 y 64 bytes).
6. **`galsim_texto`:**
   - `seguir` (y su sinónimo `estacion`) avanza hasta la víspera de la siguiente asamblea; `dia N` y `semana N` se paran en la víspera si la cruzan, con el aviso «Mañana es la asamblea de verano: me paro aquí»; desde la víspera, siguen.
   - En la víspera, el parte enseña las casas que votan (cabeza, gente y brazos, peso y cuánto te escuchan), las normas aprobadas con la marca «esta versión todavía no las aplica» y el menú de la asamblea con «lo que harían sin ti» marcado con «·». También con el comando `asamblea`.
   - `sondear <propuesta> <letra> [insistir]` (solo lectura) y `proponer <propuesta> <letra> [insistir]` (P96). `proponer` sondea antes y no envía lo que el núcleo rechazaría («Eso ya lo iban a hacer las casas», «Eso no se trata en la asamblea de primavera», «Eso ya está en la asamblea»…); el castro vecino lo pone el juego.
   - El parte siguiente cuenta cada asamblea: propuesta, resultado (con las cantidades de la rebaja y la marca de P92), y cada casa con su postura, su peso, cuánto te escucha, sus dos frases y la confianza que perdió.
   - `mis-ordenes` dice qué fue de cada propuesta y lista las normas aprobadas. `gente` agrupa por casas y marca las que votan. `orden` con cifras queda para pruebas.
   - P95: fila «Los pequeños (menos de 6 años)», «Jugar» en vez de «Descansar» para los de 6 a 11 (solo en el texto), «Cuidar 7 (y 7 hilan mientras tanto)», y las muertes de bebés en días o semanas.
7. **Medición:** `galsim_assembly_criteria [--semillas N] [--comprobar]` juega el primer año de N fundaciones con jugadores tipo (cifras en «Medido» abajo).

## Lecturas de Roi que he tenido que concretar (la más simple, para que las revise)

1. **Cabeza de casa:** «hombre de la generación mayor; después, su viuda» se queda en «el hombre de más edad de 16 o más; si no, la mujer de más edad de 16 o más». No miro si la viuda «puede trabajar» ni si cedió la casa.
2. **Frase de la necesidad:** se elige el indicador que más aporta y **su** signo (no el de la suma de la necesidad), para no enseñar «esto nos alivia» cuando lo que pesa es lo contrario.
3. **Razones:** las dos de mayor valor entre las que no son cero; la inercia solo si no hay otra. Si solo hay una, se enseña una.
4. **Castro vecino:** cualquier castro registrado que no sea el del jugador. En el catálogo, el `1` de `yunta` y `ayuda_siega` no se compara: el juego pone el castro madre.
5. **Cupo:** cuentan las propuestas votadas (salgan o no); las rechazadas por estar mal formadas no ocupan sitio.
6. **Insistir** cuesta confianza salga o no la propuesta, con suelo en 0.
7. **Peso por parientes:** pareja = la pareja viva del cabeza; se cuentan solo las casas que votan.

## Medido (200 semillas, `galsim_assembly_criteria --semillas 200`, primer año, sin comida)

| Caso | Sale | Con rebaja | Se aplaza | No sale | Maqueta de Roi |
|---|---|---|---|---|---|
| Todas las opciones, sin insistir (6000 votaciones) | **48,3 %** | 40,0 % | 8,4 % | 3,2 % | 52 / 36 / 9 / 3 |
| Todas las opciones, insistiendo una vez | 83,7 % | 15,2 % | 0,4 % | 0,6 % | 86–87 / 13–14 / 0 / 0 |
| Insistiendo siempre (3 por asamblea, 12 al año) | 18,2 % | 56,8 % | 6,6 % | 18,4 % | — |

- Confianza media de las casas: 55,0 al empezar y **10,3** tras 12 propuestas insistidas (maqueta: 16); por debajo de «poco» en el **99,5 %** de las partidas (maqueta: 82 %; objetivo ≥ 80 %: cumple).
- **«Sale sin insistir» da 48,3 %, 1,7 puntos por debajo del 50 % del objetivo** de §6. Roi ya lo dejó «por abajo, a propósito» con la maqueta (52 %). No lo he tocado: es equilibrio y le toca a él. Si «sale» cuenta también «con rebaja», es el 88,3 %, por encima del 85 %: el criterio necesita decir cuál de las dos cosas mide.
- Jugadores tipo, sin insistir: prudente 38 / 48 / 14 / 0; atrevido 47 / 51 / 2 / 0; trabajador 0,2 / 99,8 / 0 / 0; festivo 50 / 50 / 0 / 0. El trabajador sale siempre rebajado: lo que Roi temía en §5 (sin comida, cada opción sale casi siempre igual).
- Coste: 0,65 s por semilla en `debug` (la fundación y 6 mundos de un año); una votación no se nota frente a un día de agenda.

## Lo que no cabe en esta etapa

- **Las normas no se cumplen** (P92): esperan a la comida, los campos, el trabajo, las obras y las relaciones entre castros. `compliance()` ya calcula la probabilidad de cumplir de §3, sin uso.
- **La causa de la muerte de un bebé:** el núcleo solo distingue la mortalidad de fondo y el parto; no hay «unas fiebres». Inventarla sería mentir al jugador: hace falta una tabla de causas por edad (Roi e Iria).
- **«Lo que cambió desde la parada anterior»** (§7.5 de Roi) en lugar de la tabla completa: queda para la etapa 3.
- **Prestigio, comida, techo y ganado por casa:** sustitutos de P91.
- **El vecino no contesta** a `yunta` y `ayuda_siega`: la asamblea vota y ahí queda.
- **Guardar y cargar desde el juego** en una parada (criterio 7.1.2): el núcleo ya lo hace (está probado guardando en la víspera), falta el comando.

## Alternativas descartadas

- **Guardar el carácter y la confianza por casa con su número:** el número de una casa provisional es su miembro de menor número, que cambia cuando muere; la confianza se perdería sin querer. Por persona sobrevive a los cambios de cabeza.
- **Sondeo sin contar las propuestas ya enviadas:** daría un resultado distinto del real justo cuando el jugador ha insistido en otra, que es cuando más importa.
- **Anotar un suceso «asamblea celebrada» en cada estación:** cambiaría las huellas de todas las partidas sin órdenes a cambio de nada que el registro no diga ya.
