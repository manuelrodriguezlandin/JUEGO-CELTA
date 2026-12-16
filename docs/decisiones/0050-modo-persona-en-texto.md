# 0050 · El modo persona en `galsim_texto` (B1)

- **Tipo:** técnica (aplica la parte B del contrato `docs/diseno/necesidades-y-persona-contrato.md`, §11–§16 y §31, P384–P392, P406 y P414)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/necesidades` hasta que Breogán la integre tras la QA)
- **Relacionadas:** 0046 (decisión del director: la persona que llevas tiene necesidades como cualquiera), 0047 y 0049 (necesidades A1 y A2a), 0022 (órdenes), 0027 y 0033 (texto, guardar)

## Contexto

El director quiere probar a llevar a una persona del castro (0046). Cuando el jugador ve la mañana del día D, ese día ya está calculado, y lo que la persona hace (comer, dormir) tiene que contar ese mismo día (P384).

## Decisión

1. **El día se vive por delante en una copia (§11 c).** El mundo real se queda al final de D−1. Cada vista carga el mundo real en un segundo mundo con los mismos sistemas (`setup_castro` una sola vez y `World::load` de los bytes de `World::save`, guardados mientras no cambia el día), mete las decisiones del día como órdenes de D y vive el día. Un observador lee, justo antes de las necesidades, el nivel de la persona al empezar cada franja y su exposición. Al dormir, las mismas órdenes van a la cola real (enviadas en D−1) y el mundo real vive D. Lo que se ve es exactamente lo que pasa. **V10:** mediana de 0,40 ms por vista y la peor, 0,51 ms (`galsim_bench --fundacion --texto`, tope 2 ms, también en la CI).
2. **Órdenes 600–604** (`order_kind::kPersonSlot…kPersonWet`, `is_person`), del día que se vive:
   - **600 y 603: la agenda.** Se guardan al aplicarse y se ponen **encima** del plan después de planear a todos, también tras la lluvia, los cuidados y los niños (P385). Nadie más se mueve y la tarea que tenía se queda sin hacer.
   - **`check_slot`** comprueba lo mismo que para cualquiera: franja, edad, lugar y mes, embarazo, parto y bebé; el texto lo cuenta en palabras (V9). `expected(id, franja)` dice lo que se esperaba antes de las decisiones (derivado).
   - **Suceso 29 `kSlotNeglected`** (P389) si deja una tarea que no era descansar; con 3 en 7 días, la noche lo dice.
   - **603:** «cómo está» deja el suceso 30 (`kConversation`) con un código de reacción. «Ayuda» y «cuídame» dejan el 31 (`kHelpAsked`): no, si no está con ella o tiene tarea fija, está agotada o en cama, o es menor de 12; si no, sí con 0,9 · 0,6 · 0,3 (casa, pariente, otro), con el flujo `AGND` de propósito 5 por persona y día. Si acepta, su franja siguiente va encima de su plan.
   - **P414:** quien deja `cuidar` o lo toma rehace quién cuida en su casa, y la necesidad lo lee como siempre.
   - **601: la comida.** Lo que come de cada comida (0, 50 o 100 %). Sin órdenes, la cuenta es idéntica bit a bit.
   - **602 y 604: las necesidades.** 602: dónde pasa la noche; al raso, sitio `al_raso` y sin almuerzo al día siguiente; en vela, sin recuperar nada. 604: secarse primero o aguantar en una franja. Secarse en una tarea que no espera deja la franja desatendida.
   - **Salir con calentura** (§31): rinde la mitad, la calentura dura un día más y ese día la complicación va × `complicacion_salir` (1,5), que se sortea cada día de calentura (P419).
   - **Sin estado guardado:** las listas del día se toman en `on_order`, se usan ese día y se vacían al cargar; un mundo se guarda entre días.
3. **El texto** (`person_mode.cpp`) tiene sus propias órdenes, como pide §13: `llevar <quién>` desde el organizador, y en el modo persona `seguir`, `hacer <tarea> [en <lugar>]`, `ir`, `descansar`, `hablar <persona> como-esta|ayuda|cuidame`, `no-comer`, `comer-poco`, `secarse`, `aguantar`, `dormir`, `dormir-aqui`, `velar`, `casa`, `yo`, `dias N` y `soltar`. `guardar`, `cargar` y `huella` siguen valiendo. Seguir la agenda no da órdenes (V1).
4. **Sobre del texto versión 2** (P390): la persona llevada, la franja y las decisiones del día. La versión 1 sigue cargando. Un sobre con una persona que no encaja o una franja imposible se rechaza como dañado.

## Criterios (§16; `test_person_mode.cpp`)

| | Resultado |
|---|---|
| V1 | 20 días con `seguir` y `dormir` más `dias 10`: la misma huella que el organizador, sin órdenes |
| V2 | Una partida con desvíos, comidas, noches y conversaciones se repite igual desde sus órdenes |
| V3 | Cortada en la tarde, guardada y cargada: la misma huella y las mismas órdenes |
| V4 | 40 días con decisiones al azar: tras cada una, las franjas ya vividas de todos y los niveles son iguales |
| V5 | El vago: 7 o más franjas desatendidas, la noche lo dice y acaba con 90 o más |
| V6 | El ayuno: hambre 21 a los 21 días, factor `trabajo_hambre_media`, y baja de uno en uno |
| V7 | Con P418 (`coste_velar` 12), las mañanas quedan en 57,7 · 21,4 · 9,8: muy cansada tras la 2.ª noche y agotada al empezar el 4.º día (factor 0,5). Ese día la agenda la hace descansar más (P380) y dos noches buenas la dejan en 63 |
| V8 | Al raso en el bosque en enero: sitio `al_raso`, «mucho frío», calidad ≤ 0,6 y `noches_frio` sube |
| V9 | Segar en marzo: «En esta época no toca…», y la orden no se da |
| V10 | 0,40 ms por vista (tope 2 ms) |

## Consecuencias

- **Pendiente:**
  - el guion `llevar_un_ano.txt` del contrato: V1 se prueba con 30 días en una prueba, no con el año entero;
  - el guion `empapada.txt` (V11);
  - la complicación × 1,5 al salir con calentura;
  - las frases, que revisa Iria.
- **N12** queda en 150–153 ns por persona con necesidades (objetivo ≤ 150 pendiente, 0041). No había nada barato que ganar: el tiempo del día ya es una caché por día, no se recalcula por persona.
