# Decisiones pendientes del director

Preguntas de diseño abiertas. Cada una tiene contexto, opciones con pros y contras y la recomendación del estudio (★). El director puede responder rápido, por ejemplo: "1a, 2a, 3b, 4a, 5a". Cuando responda, la decisión pasa a `docs/decisiones/` y se borra de aquí.

---

## Ronda 1 · Pilares, nombre e idiomas (planteada el 2026-12-08)

### 1. ¿Qué pilar es el corazón del juego, el que manda cuando hay que elegir o recortar?

Contexto: la visión tiene cuatro grandes pilares: **personas vivas** (cada una con vida propia), **rigor histórico**, **Galicia real** (territorio 1:1 y entorno de cada época) y **estrategia de supervivencia** (economía, política y guerra frente a vecinos y Roma). Todos se mantienen; la pregunta es cuál gana cuando el tiempo de desarrollo, el rendimiento o la jugabilidad obliguen a priorizar. El rigor histórico se garantiza en cualquier caso como regla (etiquetas de certeza, códice): lo que se decide aquí es dónde se invierte primero y qué no se recorta nunca.

- **a) Personas vivas ★** — Pros: es lo que distingue al juego de Age of Empires o Total War y es justo lo que construye la Fase 1; si las personas son creíbles, la estrategia y la historia salen de ellas. Contras: es lo más caro en cálculo; obliga a ser exigentes con el rendimiento.
- **b) Rigor histórico** — Pros: identidad muy clara ("el juego más fiel a la Galicia prerromana"). Contras: lo que no está documentado (que es mucho) quedaría pobre o fuera, y la jugabilidad podría resentirse.
- **c) Estrategia de supervivencia** — Pros: más cercano al género clásico, más fácil de equilibrar y de entender para el público. Contras: las personas tienden a convertirse en "unidades" y se pierde lo diferencial.

### 2. Cuando el realismo vuelva el juego lento o pesado, ¿qué hacemos?

Ejemplos: caminar dos días hasta otro castro, esperar meses a la cosecha, que una herida se infecte y alguien importante muera.

- **a) Reglas del mundo siempre realistas; la comodidad va en la interfaz ★** — acelerar el tiempo, delegar órdenes, automatizar rutinas, avisos y resúmenes. La dificultad cambia las ayudas al jugador (información, avisos, margen), no las leyes del mundo. Pros: coherente con el "hiperrealismo" de la visión; el mundo siempre es creíble. Contras: exige una interfaz muy trabajada.
- **b) Realismo por defecto, pero la dificultad puede suavizar el mundo** (menos mortalidad, mejores cosechas en "fácil"). Pros: más accesible. Contras: en fácil la demografía y la economía dejan de ser históricas.
- **c) Abstraer lo tedioso** (viajes instantáneos, cosechas más rápidas). Pros: ritmo ágil. Contras: rompe la simulación y la coherencia del mundo vivo.

### 3. Nombre provisional del proyecto

Solo para hablar del proyecto y nombrar carpetas; el definitivo se decidirá más adelante.

- **a) *Gallaecia* ★** — Pros: reconocible dentro y fuera de España; abarca todo el territorio. Contras: es el nombre que dio Roma (a partir del pueblo de los *callaeci*), así que es un nombre "del final" de la historia; se explicaría en el códice.
- **b) *Castrexo*** — Pros: evoca la cultura castreña y suena propio. Contras: solo encaja con la Edad del Hierro, no con el Neolítico ni el Bronce.
- **c) *Lethes*** — el "río del olvido" (el Limia) que cruzó Décimo Junio Bruto. Pros: evocador y con historia (memoria, olvido, Roma). Contras: críptico sin contexto.

### 4. Idiomas del juego (textos, interfaz y códice)

Sea cual sea la respuesta, el código se prepara desde el principio para traducirse; la pregunta es qué idiomas mantenemos vivos desde ya.

- **a) Castellano, gallego e inglés desde el principio ★** — Pros: el gallego es coherente con el territorio y el público natural; el inglés abre el mercado internacional; mantener tres idiomas desde el inicio es barato y rehacerlo al final es caro. Contras: cada texto nuevo hay que escribirlo tres veces (se puede automatizar el borrador y revisar).
- **b) Solo castellano ahora; el resto en la fase de localización.** Pros: más rápido al principio. Contras: al final suele aflorar texto "incrustado" difícil de traducir.
- **c) Castellano e inglés.** Pros: cubre el mercado grande. Contras: deja fuera el gallego.

### 5. ¿Un jugador o también multijugador?

- **a) Solo un jugador ★** — Pros: encaja con la visión (dirigir una comunidad y saltar a una persona, controlar la velocidad del tiempo); permite simular más personas y con más detalle. Contras: renuncia a partidas compartidas.
- **b) Un jugador ahora, con multijugador cooperativo como objetivo futuro** — Pros: deja la puerta abierta. Contras: condiciona la técnica desde ya (cálculos idénticos al bit en todos los PC, sin decimales en la lógica) y el control del tiempo se complica.
- **c) Multijugador desde el principio** — Pros: atractivo comercial. Contras: multiplica el trabajo y choca con la velocidad del tiempo y el cambio a individuo.

---

## Ronda 2 · Primer prototipo "vida en el castro" (en preparación)

Se plantea cuando la investigación inicial de la Edad del Hierro esté en `docs/historia/04-hierro-castreno/`.
