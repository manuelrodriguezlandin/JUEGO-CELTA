# ¿Se hacían regalos entre castros?

> Entrada del códice, v0 (26-12-2026), para el regalo y el convite a un vecino (E4a de la economía, `docs/diseno/economia.md` §19.4, §19.5 y §19.17; ADR 0092). Texto propuesto por Iria en la ADR 0092 («Iria, 26-12»), puesto aquí por Antía. Revisada por Iria (segunda vuelta, 26-12).

## En pocas palabras

- Un regalo de todo el castro ata a quien lo recibe: mientras dura ese lazo, roba menos a quien se lo dio, y si no corresponde, el lazo se rompe y los demás castros lo saben.
- No hay ninguna fuente sobre regalos entre castros del Noroeste: es una **reconstrucción** a partir de otros pueblos antiguos (Tácito, *Germania* 15) y de la antropología del don (Mauss).
- Cuánto dura y cuánto pesa es una cifra del juego.

## Lo que se sabe

- **Del Noroeste, nada.** Ningún hallazgo ni ningún autor antiguo cuenta si los castros se mandaban regalos, ni qué se daban, ni qué se esperaba a cambio.

## Lo que hemos reconstruido

- **El regalo y el convite.** El castro, en asamblea, puede mandar a un vecino un regalo (grano, habas o ganado) o convidarlo a comer después de la siega. Lo pone cada casa según lo que le sobra. Tácito (*Germania* 15), un romano de hacia el 100 d. C., cuenta que los germanos se alegraban sobre todo de los regalos de los pueblos vecinos, mandados no solo por particulares sino en nombre de todos. Es otro pueblo, visto desde Roma: solo sirve como comparación.
- **El lazo.** Quien recibe queda obligado a corresponder: la antropología llama a esto el don y el contradón (Marcel Mauss, 1925). En el juego, mientras dura el lazo, ese vecino os roba menos; si no devuelve el regalo a tiempo, el lazo se rompe y los demás castros le cogen recelo. Que con quien hay lazo haya menos robos es una reconstrucción nuestra.
- **El lazo no compra la paz.** Si hay una cuenta abierta con ese vecino, el regalo no le quita las ganas de robar.
- **Lo que devuelven no paga el regalo.** Corresponder mantiene la relación; no es un pago ni un precio.
- **Las cifras son del juego:** el lazo dura un año (de una siega a otra, el mismo plazo que tiene el vecino para corresponder), y los robos de ese vecino bajan a la mitad, tanto con un regalo como con un convite (si hay los dos, no se suman).

## Fuentes

- Tácito, *Germania* 15: «gaudent praecipue finitimarum gentium donis, quae non modo a singulis, sed et publice mittuntur» (texto cotejado el 2026-12-26 en The Latin Library, thelatinlibrary.com/tacitus/tac.ger.shtml, cap. 15; coincide palabra por palabra) (se alegran sobre todo de los regalos de los pueblos vecinos, mandados no solo por particulares sino en nombre de todos). Lo que cita son caballos escogidos, armas y adornos, no comida: que el regalo sea grano o ganado es nuestro.
- Marcel Mauss, *Essai sur le don* (1925). Idea general, sin página; citado por Iria.
- Para el Noroeste: la laguna (almacén §4 de la biblia económica, [CONSENSO sobre la laguna]).

## Para el estudio

- Diseño: `docs/diseno/economia.md` §19.4, §19.5, §19.15–§19.17 (P1700–P1704).
- Decisión: `docs/decisiones/0092-economia-e4a-aportes-y-regalo.md` («Iria, 26-12» y «Segunda vuelta»).
- Datos: `data/vecinos.json` (`robo_regalo` 0,5, `robo_convite` 0,5), `data/comida.json` (`regalo_vuelta_dias` 365, que es también lo que dura el lazo; `regalo_sin_vuelta_recelo` 5).
- Núcleo: `NeighbourSystem::bond_factor` (el lazo, leído del registro de sucesos 106 y 107) y `ConflictSystem::read_outside` (el recelo que se ve y el de los demás castros).
