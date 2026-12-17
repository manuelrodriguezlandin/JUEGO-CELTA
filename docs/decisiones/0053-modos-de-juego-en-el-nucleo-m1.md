# 0053 · Los dos modos en el núcleo y en el texto (etapa M1)

- **Tipo:** técnica (aplica 0052 y la 18b de 0054; diseño `docs/diseno/modos-de-juego.md` §3, §7.1–§7.3, §11.1, §12)
- **Fecha:** 2026-12-17
- **Estado:** aceptada en la rama `claude/modos-m1`, hasta que Breogán la integre
- **Relacionadas:** 0022 (órdenes), 0026 (sistemas opcionales sin estado), 0033 (guardar en el texto), 0041 (fluidez), 0050 (modo persona en el texto)
- **Fuera de esta etapa (esperan a Roi tras 0054):** zonas, encargos, ambiciones, niebla y temas nuevos de conversación.

## Decisión

1. **El modo es de la partida y vive en el núcleo.** `FoundingOptions::mode` (`play_mode::kCommon`, «El común», por defecto; `kLife`, «Una vida»). Lo guarda un sistema nuevo, `LifeSystem` (`life.hpp`, nombre `life`), registrado **el último** en todo castro. En El común no tiene estado: no entra en la huella ni escribe nada en su bloque, así que **ninguna huella de oro cambia** y las partidas guardadas de antes siguen cargando (su bloque falta y no tiene estado). En Una vida guarda el modo, el castro, la persona, sus rutinas y un resumen del amanecer (abajo), con la huella de `vida.json`.
2. **En Una vida el organizador no tiene voz (0054, 18b).** Nuevo `System::veto` (lo pregunta el mundo antes de repartir cada orden): `LifeSystem` rechaza en Una vida las propuestas (100–112), los dilemas (200–203), las órdenes de obra (400–403) y cualquier orden de persona (600–605) que no sea de la persona llevada, con la razón nueva `order_reason::kNotInMode` (10). Así lo cumple también Unreal sin repetir la regla.
3. **Órdenes nuevas** (dentro de 600–619, como pidió Breogán): **606 `kPersonLead`**, quién eres desde ese día (solo en Una vida; alguien vivo del castro de 12 años o más, `edad_minima_llevar`); **605 `kPersonRoutine`**, «mis tardes» (P427): franja, tarea, lugar y quitar. La rutina vale **desde el día siguiente** a la orden, para que nunca cambie una franja ya vivida (V4), y la agenda la pone encima del plan como una 600 de ese día cuando cabe (mismas comprobaciones que para cualquiera); si choca con lo que esperaba la casa, cuenta como desvío (suceso 29, P389). En El común, 605 y 606 se rechazan con `kNotInMode`.
4. **La gente que se acerca (P474, provisional).** Cada día de Una vida, `LifeSystem` decide quién se acerca a la persona, en qué franja y por qué, con lo que el núcleo ya sabe: alguien de su casa en cama («cuídame»), la víspera de la asamblea, «¿cómo estás?» si está o estuvo enferma o muy cansada, una casa escasa de comida que pide a la suya si le sobra, alguien de su casa con otra tarea que ella puede hacer («ayuda») y una charla con quien trabaja en el mismo sitio (en casa, solo los suyos). Un motivo por franja, tres al día como mucho, cada motivo con su probabilidad en `data/vida.json`. Queda en el registro como **suceso 32 `kApproach`** (motivo y franja).
   - **No depende de las decisiones del día:** se decide con el resumen del amanecer (tomado al acabar el día anterior y guardado) y con los planes que la agenda esperaba antes de las decisiones (`expected`). Lo comprueba una prueba: 60 días con decisiones al azar, los mismos abordajes.
   - **No toca el azar de nadie:** flujo propio (etiqueta `LIFE`, un propósito por motivo y por franja de charla). Lo comprueba otra prueba: 150 días de Una vida y de El común con la misma semilla dan la misma gente, los mismos castros y la misma huella en la demografía, la agenda, la comida, las habilidades, la obra y las necesidades.
   - **Por qué en el núcleo y no en el texto:** Unreal necesitará lo mismo, y lo que se ve en la copia del día (0050) es exactamente lo que pasará.
5. **Lo que corta el tiempo (P475, provisional).** Dos funciones puras del día vivido, para el texto y para Unreal:
   - `life_cuts` (Una vida): quien se acerca; el cuerpo (amanece con calentura, el primer día de hambre y el día que empieza a restar trabajo, pasa a muy cansada o agotada, se empapa por encima del aguante); empieza a llover fuerte; en su casa nace, muere o alguien cae con calentura o mal de pecho (este, a la mañana siguiente, porque se sabe al acabar el día); hoy hay asamblea; se acaba una tarea de la obra de su casa en la que trabajó.
   - `common_cuts` (El común, «solo lo grave»): una muerte, un mal de pecho y la víspera de la asamblea. Los dilemas y los robos aún no existen.
6. **Texto** (`galsim_texto --modo comun|vida`):
   - **Una vida:** al empezar, «¿Quién eres?» con **tres tarjetas** (P476: la cabeza de la casa más grande, una mujer de 16 a 45 que no es cabeza, de otra casa, y el o la joven de 12 a 19 de mayor edad, de una tercera), `ver-todos` por casas y `elegir N` o `llevar <quién>`, que da la orden 606. Sin órdenes de organizador ni `soltar`.
   - **Las rutinas (P477):** `seguir` deja correr el tiempo, franja a franja, hasta un corte o la noche; `hasta-que-acabe` repite la tarea en marcha hasta que no se pueda, anochezca o haya un corte; `esperar <persona|lluvia|noche>` descansa donde está hasta eso o un corte; `rutina <franja> <tarea> [en <lugar>]`, `rutina quitar <franja>` y `rutina`. Una línea «(Se corta el tiempo: …)» dice qué ha cortado.
   - **El común:** `seguir hasta aviso`, día a día hasta lo grave, como mucho un año. `llevar` y `soltar` siguen como en 0050 (bajar y subir rápido, 18b).
   - **Sobre:** no cambia (versión 2): el modo y la persona ya van en el mundo.
7. **Arreglo de paso:** `NeedsSystem::load` vacía su caché del tiempo, que se guardaba por año y no por semilla: cargar una partida sobre un mundo de otra semilla seguía con el tiempo viejo (lo destapó la prueba de guardar y cargar de este sistema). No cambia ninguna huella.

## Criterios

| | Resultado | Cómo |
|---|---|---|
| R1 | **6,0 días con corte al año** en El común (de 4,5 a 7,5; 20 semillas, 2 años): 1,4 muertes, 0,55 males de pecho y 4 vísperas de asamblea. Por debajo del suelo de 8, que espera a los dilemas (P34) y a los robos (M5). La herramienta comprueba el tope de 20 | `galsim_life_criteria --semillas 20 --anios 2 --comprobar` (código 0, 2,6 s) |
| R2 | **2,13 cosas al día** en Una vida (objetivo 2–6): 1,94 personas que se acercan (charla 1,37, ayuda 0,51, el resto 0,06) y 0,19 propias (temporal 0,09, cuerpo 0,07, su casa, asamblea y tarea acabada 0,01 cada una). Días sin nada: 3,6 %; como mucho 6 | ídem |
| Repetición | `una_vida.txt` (53 días) da la misma huella jugado, con `galsim_texto --repetir --modo vida`, con `galsim --modo vida --agenda --ordenes` y cortado en «# Mitad» con guardar y `--cargar` (mismas órdenes) | ctest `texto_vida` |
| V4 de los abordajes | 60 días con decisiones al azar: los mismos abordajes (93 comparados) | `test_life.cpp` |
| Determinismo, guardar y cargar | misma semilla, misma huella; cargada sobre un mundo de otra semilla que ya corrió, sigue idéntica 60 días; una partida de El común vuelve a El común | `test_life.cpp` |
| Robustez | bloque `life` corrompido: 62 de 200 rechazados, el resto corre 30 días; `vida.json` corrompido, rechazado o cargado | `test_robustness.cpp` |
| Coste | **37 ns por persona-día** en Una vida (mejor de 3; presupuesto ≤ 100, 0041) y 0,7 en El común. Al principio daba 96: la comida de todas las casas se calculaba cada día; ahora solo los días en que el sorteo del motivo «comida» sale (el mismo flujo), con el mismo resultado | `galsim_bench --fundacion --vida --perfil` |

## Consecuencias

- **Provisionales nuevas** (para `provisionales.md`): P473 el hambre en palabras desde el primer día (QA de Uxía); P474 quién se acerca y con qué frecuencia; P475 la lista de cortes; P476 las tres tarjetas; P477 cómo se portan `seguir`, `hasta-que-acabe` y `esperar` en el texto.
- **Para Roi:** las probabilidades de `vida.json` se ajustaron para que R2 quede en 2–6 con lo que ya hay. Casi todo son charlas: con los temas nuevos (22) y las ambiciones (21) deberían bajar. El suelo de R1 necesita los dilemas y los robos.
- **Para Unreal:** la cámara a ×3 se para con `life_cuts` del día; el corte de la franja actual ya está calculado al empezar la franja (la copia del día).
