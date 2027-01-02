# Dominar el castro por dentro · plan de jugabilidad

_Roi (jugabilidad), 28-12-2026, rama `claude/roi-castro`. Encargo de Breogán tras las decisiones [0098](../decisiones/0098-preguntas-64-67-decidir-con-tarjetas.md), [0100](../decisiones/0100-preguntas-68-72-influir-ver-y-ritmo.md) y [0101](../decisiones/0101-dominar-el-castro-antes-de-lo-macro.md). Parte de lo medido en `diseno/jugable.md` (Roi), `qa/qa-jugable.md` (Uxía, el texto contra un control), `qa/unreal-sincronia.md` (Antía, el código de Unreal) y `qa/unreal-jugar.md` (el portátil, del día 0 al 28). Para los pleitos, `diseno/conflictos.md` §4–§6, §11 y §12, y la ronda [0060](../decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md) (29c). No he jugado ni compilado nada nuevo: todo lo que no cita una medida está **sin medir**._

_Cómo leerlo: **Decidido** = lo aprobó el director. **Provisional (Pnnn)** = recomendación del estudio que se aplica y se enseña en la demo (0020 §2), desde **P1830**. **Pregunta** = de rumbo, desde la **75**, en `pendientes.md`._

---

## 0. En una frase (para el director)

De las **19 mecánicas de dentro del castro**, **ninguna cumple aún los cuatro puntos de «dominar»** de 0101. **Tres están a un paso**: el sitio de las cabañas, el ganado del invierno y la leña con su zona. Les falta una pieza de la cadena a la vista y que Uxía las pruebe en Unreal contra un control. **Seis están a medias y diez lejos**: a estas les falta un punto entero, que exista el botón, que el resultado mueva algo o que alguien lo haya probado. El plan:
1. una primavera de El común en Unreal, paso a paso (§2);
2. mediar y zanjar los pleitos entre casas, especificado para que Antía lo programe (§3);
3. el ritmo de 72, medido en minutos de reloj, con «Lo que toca» rellenando los huecos (§4);
4. cuatro hitos con vídeo en unas cinco semanas, solo de dentro (§5).

Hay tres preguntas nuevas (75–77). La que más pesa es la 75: al empezar casi ninguna casa es pariente de otra, así que prestar comida, que es el mejor bucle corto, casi nunca se puede.

---

## 1. Las mecánicas de dentro del castro y su estado

**Los cuatro puntos de «dominar»** (0101 §2):
- **①** el jugador sabe qué puede hacer y lo hace **sin escribir** (0098);
- **②** tiene un **resultado en el núcleo** y **se ve en la escena** (69 a);
- **③** la **cadena** con las demás mecánicas es coherente: lo que hace mueve lo que debe y se entiende por qué;
- **④** **Uxía lo ha comprobado** jugando, con la misma semilla y sin la acción, en el texto **y** en Unreal.

**Marcas:**
- ✓ cumple;
- ½ a medias;
- ✗ no;
- — no aplica: lo hace el castro solo, y entonces ① se juzga sobre si se entiende lo que pasa.

En ④, «½» quiere decir **probado en el texto contra un control, todavía no en Unreal**.

| # | Mecánica | ① sin escribir | ② núcleo y escena | ③ cadena | ④ probado | Lo que le falta |
|---|---|---|---|---|---|---|
| 1 | **Las cabañas y su sitio** (404, la obra de casa) | ✓ tarjeta y estacas | ✓ sube por franjas | ½ el sitio cambia el agua y la leña de invierno (medido en CL4), pero ni la ficha ni la escena lo dicen | ½ Uxía: «poco, sin medir la leña ni el agua» | La tarjeta dice lo que gana cada sitio con la cifra del núcleo; QA en Unreal |
| 2 | **El ganado de las casas** (109, la matanza, el pasto) | ✓ tarjeta | ✓ animales (cambian al alba) | ✓ la matanza cambia los rebaños (Uxía n.º 32) | ½ la tarjeta de Ganado de la despensa miente (18·36·24·12, P1827) | P1827; QA en Unreal |
| 3 | **Zonas de leña y piedra** | ✓ clic en el suelo (portátil) | ✓ calcas, ida y vuelta, el montón crece en la velada | ½ leña → fuego: el humo ya sigue al fuego; el frío no se ve ni se dice; la piedra no adelanta la obra | ½ la zona de leña con la meta, contra un control (Uxía n.º 2 y 5) | El frío a la vista (P1833); la cifra con zona y sin ella (P1822); QA en Unreal |
| 4 | **Campos** (zona de campo, ofrecer un campo) | ✓ | ½ franjas y siembra por franjas; el cultivo va por calendario, igual en todas las casas | ½ el «no» va a Novedades; una mala cosecha no se ve | ✗ | El cultivo de cada casa en la escena; QA |
| 5 | **La obra** (prisa, calma, parar, seguir, sugerir obra, quién dirige, reparar) | ½ sugerir obra y quién dirige, solo escribiendo | ✓ sube mientras trabajan; ½ la reparación no se dibuja | ✗ dice «falta barro» y traerlo no adelanta nada (Uxía n.º 21) | ½ texto; `dirige` dice «Hecho» y se rechaza | P1824, P1825 y P1828; botones de sugerir y de dirigir |
| 6 | **Encargos** (cazar, pescar, recoger, piedra, vigilar, explorar, mandar tras un «no», hacer volver) | ✓ clic en la persona o en el sitio; mandar en T5.2; ½ hacer volver | ½ va y vuelve; lo que trae no se ve llegar | ✗ diez días de caza dan un día de comida; explorar trae una frase | ½ texto: «poco» o «roto» | P1847, P1848; QA |
| 7 | **El monte del término** (quemar, rozar, sendas, campos que se cierran) | ½ botón; `quemar` responde «a la asamblea» contra su ayuda | ½ núcleo sí; escena no: vegetación fija, sin fuego | ✗ la quema no mueve ni la leche ni la comida en cinco meses (Uxía n.º 36) | ½ texto | Medir por qué la quema no mueve el pasto; P1828; escena (5–8 días) |
| 8 | **La asamblea** (proponer, sondear, insistir) | ✓ tarjetas | ½ 4 de 15 propuestas no hacen nada; no se ve reunida salvo en primavera | ½ el efecto llega meses después sin recordatorio; el sondeo dice «dudan 8» en todo | ½ texto | P1819, P1830, P1821 y P1828; la 74 |
| 9 | **El mando** (metas, mandar, imponer, prestigio) | ✓ meta en tarjeta, mandar en T5.2, imponer en T2.20 | ½ núcleo sí; nada en la escena | ✗ la meta del techo se cumple sola; `imponer` no se alcanza; el prestigio llega solo a su techo | ½ texto | La 74; en la escena, el gesto de cada casa en la asamblea (P1830) |
| 10 | **La confianza de las casas** | — (no es un verbo: es lo que deja lo que haces) | ½ núcleo sí; escena no | ✗ sube sola e insistir la baja | ½ texto | La 74; que se vea en la asamblea y en la ficha de la casa |
| 11 | **Los pleitos entre casas** | ✗ sin verbo (820–825 sin sistema) | ½ corren solos y cumplen CF3 A; no se ven | ½ nacen del ganado, las lindes, la fiesta, la herencia y las deudas, y llevan a la escalera de «se va»; el jugador no puede tocarlos | ✗ | §3 entero |
| 12 | **La comida de las casas** (despensa, ración, siembra, siega, reserva y abrir la reserva) | ✓ tarjetas y panel | ½ campos y siega sí; la ración y el hambre no | ½ la reserva de verano con `abrir-reserva` es un bucle entero, pero nada puede salir mal (la 73) | ½ texto | La 73; el hambre a la vista (Xoán, en su postura de la 73) |
| 13 | **La ayuda entre casas** (prestar, perdonar, cambiar, la mesa de Una vida) | ½ prestar en T3.1; perdonar y cambiar, solo escribiendo | ½ núcleo sí; escena no (nadie lleva cestos) | ✗ al empezar, prestar casi nunca se puede (0–2 pares parientes en cinco semillas); el trueque dice «no se pusieron de acuerdo» sin porqué | ½ texto | **Pregunta 75**; P1832; botones |
| 14 | **El frío, la lluvia y la salud** (mojarse, catarro, mal de pecho, cama, cuidar, heridas) | ½ indirecto (leña, techo); secarse en Una vida, con la rueda | ½ la cama sí; el frío, la fiebre y las heridas no | ½ los catarros llegan sin causa dicha; con la leñera a 2–6 días no se ve frío en ningún parte | ½ texto | P1833 y P1834; la 73 |
| 15 | **Nacimientos y crianza** (embarazo, parto, parida, criaturas nunca solas) | — | ½ la criatura aparece de golpe | ✓ la parida descansa; P505 | ½ texto (EP1, `se_ve/parto`) | La criatura en brazos (Xoán); QA en Unreal |
| 16 | **Muertes y duelo** | — · la parada no pide nada ni dice la causa | ½ el gesto de duelo y la velada a la puerta; desaparece al alba, sin cuerpo ni entierro | ✓ el duelo, D1–D8 medidos | ½ texto (QA del duelo) | La causa y un botón en la parada (`jugable.md` §6.9); el entierro, cuando Iria fije el rito |
| 17 | **Las habilidades y los oficios** | ✗ las ventajas de cada nivel (0017) no existen | ½ núcleo sí; solo en la ficha | ½ el nivel cambia el rendimiento (M1–M10), pero las herramientas de la visión no existen | ✗ | En la tarjeta del encargo, quién lo hace mejor; las ventajas, después (§5) |
| 18 | **Una vida dentro del castro** (seguir, hacer, ir, hablar, responder, comer, dormir, rutina, la mesa, pedir y devolver) | ½ 13 con botón, la rueda «otra cosa» y la línea de órdenes; rutina, la mesa, pedir y devolver, solo escribiendo | ✓ primera persona | ✗ ayudar retrasa tu cabaña y nadie lo agradece; cuatro días sin comer y amanece descansado; la mayoría de las charlas no pesan | ½ texto | Botones; que el cuerpo pase factura; las gracias (§5, semana 6) |
| 19 | **El robo de noche, lo de dentro** (tarjeta, la partida que sale y vuelve, lo que queda en las casas; 0101 §3) | ✓ T4.1–T4.3; el reloj espera | ½ la partida sale y hay huellas; ni el cercado, ni la vuelta | ½ en el caso medido, «dejar» gana siempre; 4 de 9 papeles no hacen nada | ½ texto (QA del robo 1–6) | P1849; P1852 |

**La cuenta:**
- **dominadas, 0 de 19;**
- **a un paso (① y ② enteros y ningún ✗), 3:** las cabañas (1), el ganado (2) y la zona de leña (3);
- **a medias (ningún ✗), 6:** la asamblea (8), la comida (12), la salud (14), los nacimientos (15), las muertes y el duelo (16) y el robo de dentro (19);
- **lejos (algún ✗), 10:** los campos (4, sin probar), la obra (5), los encargos (6), el monte (7), el mando (9), la confianza (10), los pleitos (11), la ayuda entre casas (13), las habilidades (17) y Una vida (18).

**Lo que más se repite en la columna ④:** nada se ha probado aún en Unreal contra un control. La primera tarea de Uxía en el PC (§5, semana 1) es esa prueba para las tres que están a un paso: es lo más barato que hay para tener las primeras dominadas.

---

## 2. El bucle de 70 a: una primavera de El común en Unreal

**Qué estación:** la primera, desde la fundación (20-III) hasta la asamblea de verano (unos 93 días).
- Lleva todo lo que pide 70 a (decisión 0101 §1): marcar la leña y los campos, pedir encargos y la asamblea.
- Es la más apretada: cabañas sin techo, siembra y el hueco hasta la siega.
- **A ×2 (15 s por día) dura unos 23 minutos de reloj**, sin contar las pausas de las tarjetas, y la cierra una asamblea: «lo importante cada unos 20 minutos» sale solo (§4).

**El orden de la tabla:** el reloj es el de ×2; «Falta» es lo que no está hoy; **Quién**: A = Antía (núcleo y capa), P = el portátil (escena), X = Xoán (arte), I = Iria (frases y base histórica).

| Paso | Reloj (×2) | Qué hace el jugador | Qué ve cambiar | Falta | Quién |
|---|---|---|---|---|---|
| **1. La llegada** | 0:00 | Día 0. La tarjeta de llegada y la de las cabañas: «Que elija cada casa» o elegir en el mapa | Las estacas; la gente en la croa por la tarde; el sol quieto hasta decidir | Medir TJ7 (≤ 150 palabras); P1831 (la tarjeta, por la tarde) | A |
| **2. La primera asamblea** | 0:15–0:30 | Velada del día 0: tarjetas de la meta, techo o campo y la ración. Día 1: la asamblea | **La gente reunida en la croa** la velada del día 1; cada cabeza de casa con el gesto de su voto; «Lo que salió», casa por casa | **P1830** (la reunión en las cuatro estaciones); los gestos de acuerdo, duda y rechazo; el eco del día siguiente (P1821) | A, P, X |
| **3. Las zonas** | 0:30–2:00 | Días 2–8. Un clic en el bosque: leña. Un clic en el llano: campo para cada casa. «Lo que toca: leña para el invierno · Cómo» | Las calcas; al día siguiente van con el gesto; el montón crece en la velada; las franjas sembradas | P1822 (lo que trae la zona frente a «donde caiga», con la cifra); que el «Cómo» de la leña abra la ficha del sitio (P1845) | A, Roi mide |
| **4. Las cabañas** | 1:00–10:00 | Mira subir las cabañas; da prisa a la más atrasada. «Lo que toca: techo: 3 de 8 casas» | Postes, entramado, barro y cubierta por franjas | **P1824–P1825**: la ficha de la obra dice lo que de verdad la frena y, si es el material, traerlo se nota en ≤ 2 días; la reparación se dibuja | A |
| **5. Los encargos** | 2:00–15:00 | Clic en alguien → «Pedirle algo…»: caza, piedra | Sale, vuelve a los días | **Que lo que trae se vea llegar** (P1848): la pieza a su casa, la carga al montón; explorar fuera del menú (P1847) | A, P |
| **6. Un «no»** | cuando toca | La tarjeta T5.2 o T5.3: mandar, pedírselo a otra persona o dejarlo | Va (y baja el prestigio) o no va | Ya está; el eco (P1821) | — |
| **7. Un pleito entre casas** | 5:00–20:00 (≈ 0,75 por estación) | La tarjeta «La vaca en el mijo»: mediar, zanjar o dejarlo | La velada siguiente, **las dos casas reunidas ante la puerta de quien media**; si hay arreglo, **la oveja que pasa de un redil a otro** | **§3 entero** | A, P, X, I |
| **8. La lluvia y el frío** | primavera | (Nada que decidir, salvo la leña) | **El frío junto al fuego** (P1833); quien se mojó, con el manto oscuro; alguien en cama, y quien lo cuida al lado | P1833 (la escena) y P1834 (la causa dicha en el parte, con su verbo) | P, X, A, I |
| **9. Una casa no llega** | abril–junio (el hueco hasta la siega) | Tarjeta T3.1: «Que les preste X», «Abrir la reserva» o dejarlo | La casa sale del rojo; **alguien de la otra casa le lleva el cesto** en la velada | **Pregunta 75** (sin parientes, casi nunca se puede prestar); P1832 (el cesto) | A, P |
| **10. El robo de noche** | ≈ 1 de cada 4 estaciones | Las tarjetas T4.1–T4.3 de noche, con el reloj parado | **De noche:** voces y gente que corre al cercado, o al alba, el hueco del redil. **Al día siguiente:** la partida sale por la puerta del castro y vuelve por el mismo camino, con la res o con un herido apoyado | P1849 | A, P, X |
| **11. Una muerte o un nacimiento** | si toca | La parada dice la causa y lo que se puede hacer ahora, o «Seguir» | El duelo a la puerta; la criatura en brazos de su madre | La causa y el botón (`jugable.md` §6.9); la criatura en brazos; el entierro, cuando Iria fije el rito | A, X, I |
| **12. La asamblea de verano** | ≈ 23:00 | Víspera: tarjetas (el esfuerzo de la siega 104, la reserva 106) y la meta en riesgo. Día de la asamblea, la reunión | La reunión y los gestos (P1830); el **cierre de la estación**: prestigio y confianza, con lo que los movió | El cierre a la vista, con su porqué (P1821); quitar las cuatro propuestas que no hacen nada (P1819) | A |

### 2.1 Las decisiones de detalle del bucle (provisionales)

**P1830 · La asamblea reunida, en las cuatro estaciones.**
- **Cuándo:** la **velada** del día de la asamblea, después del trabajo, así que no quita jornadas. Las tarjetas salen la velada de la víspera, y el resultado, al acabar la reunión: «se juntan al caer la tarde y al acabar el día sabes lo que salió».
- **Quién:** todos los adultos del castro que esa franja no tengan una tarea fija (la vigía, cuidar a alguien en cama o a una criatura que no puede ir), y las criaturas con quien las cuida (P505).
- **Dónde:** en la croa, con las cabezas de casa delante.
- **Gestos:** al final de la franja, cada cabeza hace el de su voto, de acuerdo, de duda o de rechazo, leído de `HouseVote`.
- La primavera conserva además su tarde de los primeros pastos.
- **Base:** [RECONSTRUCCIÓN] de Iria: al aire libre o en la casa más grande, sin edificio del consejo (`almacen-comun-y-comercio-entre-castros.md`).
- **Núcleo:** una regla de la agenda, que cambia sus huellas a propósito (lo avisó Antía).
- **Criterio AS-R1:** el día de asamblea, en la velada, hay alguien de cada casa en la croa en el 100 % de los casos, y ninguna criatura queda sola.

**P1831 · Las tarjetas, a su hora en la escena.**
- Doy por bueno lo que hizo Antía: la tarjeta de las cabañas espera a la tarde del día 0 y las de la asamblea a la velada de la víspera.
- **Lo que pasa de noche se enseña de noche:** ni la tarjeta ni el aviso de un robo salen antes de que la escena llegue a esa noche. Es la nota del portátil: hoy salen desde el alba.

**P1832 · Lo que pasa de una casa a otra se ve.**
- **Qué:** el préstamo y su devolución, la compensación de un pleito, el trueque y la simiente prestada.
- **Cómo:** alguien de la casa que da lo lleva a la otra **en la velada del día en que el núcleo lo mueve**, a pie, de puerta a puerta:
  - la comida, en **cestos**, uno por cada 20 kg y hasta tres porteadores;
  - el ganado, **una res de una cuerda** por persona; las cabezas cambian de redil en esa franja.
- **Quién lo lleva:** un adulto de esa casa que esté libre en la velada; si no hay ninguno, la cabeza de la casa.
- La devolución es la misma escena al revés.
- **Núcleo:** nada nuevo en las reglas. Una lectura del día con lo que pasó de casa a casa (de los sucesos que ya existen), solo añadida a la interfaz C (§3.6).

**P1833 · El frío junto al fuego.** Solo presentación: el núcleo ya calcula el frío de anoche de cada persona, el fuego entero o no de cada casa, quién está mojado y quién en cama (`unreal-sincronia.md` 14, 25 y 26).
- Quien pasó frío anoche va encogido y con el manto ceñido en la primera franja.
- En la velada de los días fríos, cada casa se junta **junto a su hogar**: dentro, si la cámara está dentro, o sentada a la puerta, con el fuego a la vista.
- **La casa sin fuego entero:** sin llama y con poco humo (lo del humo ya está), y su gente apretada y tiritando.
- Quien está mojado lleva el manto oscuro y se pone junto al fuego.
- Escarcha y aliento en las mañanas de helada (Xoán, en su postura de la 73).

**P1834 · La causa, dicha.**
- **El frío:** cuando una casa pasa frío, el parte lo dice en una línea con su causa y su verbo («Frío en la casa de Burnus: la leñera da para 2 días · Marcar leña»).
- **La enfermedad:** cuando un catarro o un mal de pecho viene de mojarse o de dormir con frío, también se dice.
- Va en el bloque 2 de Novedades, una vez por casa y semana. Las frases, de Iria.

**P1849 · El robo de noche en la escena** (lo de dentro, 0101 §3).
- **Si los oyeron:**
  - la vigía da voces, y la gente de la casa robada y sus parientes corren al cercado: son los que el núcleo pone a defenderlo (`pen_defenders`);
  - con teas, si Iria lo da por bueno;
  - de los ladrones, solo siluetas lejos y con la res, nunca de cerca, para que la escena no diga quién fue.
- **Si nadie los oyó:** al alba, el hueco en el redil y la casa robada mirando las huellas, que ya existen.
- **La partida:** sale por la puerta del castro y vuelve por el mismo camino, con la res si la recupera y con el herido apoyado en otro si lo hay.
- **El encuentro en el camino**, fuera del castro, va al final de lo de dentro (§6).

**El criterio de la estación (hito 3, §5):**
- una persona que no conoce el juego juega esta primavera en Unreal **sin escribir nada** (TJ5 = 0);
- cada paso que hace tiene su eco **en ≤ 1 día** (JG1);
- **RT1–RT3** de §4 se cumplen a ×2;
- Uxía la juega con la misma semilla **con y sin** las acciones de los pasos 3, 4, 5, 7 y 9, y en la de con hay una diferencia que se ve en la escena.

---

## 3. Mediar y zanjar los pleitos entre casas (71 a): especificación para Antía

**Base:**
- **Decidido:** 0018 §10 (el gestor influye, no decreta); 0057; 0058 24c (por momentos, en tarjetas); **0060 29c** («influir siempre en un conflicto, zanjarlo desde "Te siguen" pagando 10–25 de prestigio, salvo que una casa que casi no confía en ti se niegue; la tarjeta enseña lo más probable y el precio»); 0100 71 a (primero esto); 0098 (tarjetas, nada escrito).
- **Provisionales que se mantienen:** P566 (las intervenciones), P568 (qué corta), P569 (palabras, nunca porcentajes), P597 y P598 (zanjar y su tarjeta).
- **Historia:** `cooperacion-y-conflicto.md` §9 de Iria, todo [RECONSTRUCCIÓN] por analogía (Tácito, *Germ.* 12, 21 y 22; César VI 13 y 23; Dias 1948): quien media convence, no castiga; se paga con ganado; lo que no se acata acaba en apartar, en ruptura o en que alguien se vaya.

**Lo que ya existe en el núcleo** (no se rehace):
- los conflictos de escala A, con sus causas de dentro y sus momentos M0–M3 (ADR 0063 §15; CF1 A, 3,0 al año con vecinos y 4,0 sin ellos);
- los pesos de cada paso (`step_weights`) y el desenlace «zanjado» (`conflict_code::kSettled` = 9);
- las compensaciones que mueven ganado y comida de verdad (`transfers()`);
- el recelo entre casas (`Grudge`) y la escalera de «se va»;
- en `conflictos.json`, todos los parámetros: `mediar_*`, `razon_*`, `zanjar_*` y `convidar_*`;
- las órdenes 820–827 reservadas en `orders.hpp`;
- las causas de prestigio 5 (zanjar), 6 (mediar), 8 (convidar) y 10 (dar la razón a quien no la tenía).

Falta el sistema que reclame las órdenes, la tarjeta, el texto, la lectura de la interfaz C y la escena.

### 3.1 Por entregas (P1843)

| Entrega | Qué lleva | Por qué en ese orden |
|---|---|---|
| **1** | **Mediar** (con «dar la razón»), **Zanjar** y **Dejarlo**. **Escuchar** no es botón: es el «¿por qué?» de la tarjeta (P1835) | Es lo que pide 71 a. Con tres botones, la tarjeta cabe en TJ1–TJ2 |
| **2** | Un cuarto botón, **«Otra cosa…»**, que abre un segundo paso: **pagar** la compensación (821), **convidar** a las dos casas (822), **mandar** que se acate (825) y **llevarlo a la asamblea** (propuesta 113, donde vive `imponer`, P659) | Usan la reserva, la comida y la asamblea, que ya existen. La 113 da por fin uso a `imponer` (R9e, CF22) |
| **3** | En Una vida: testificar o callar, ponerse de parte, pedir perdón y ofrecer pagar (830–833), como quien se acerca a tu persona (§7 de `conflictos.md`) | Una vida va después de El común (0101 §1) |

**Fuera de esta especificación** (lo de fuera, 0101 §3): pedir a un vecino que medie (826), plantarse (823) y los pleitos de escala B y C. Siguen corriendo solos, como hoy.

### 3.2 La tarjeta (P1836)

**Cuándo sale:**
- al abrirse un conflicto de escala A cuya casa se queja (M0), y otra vez cada vez que pasa de momento;
- solo una tarjeta por conflicto y momento, y nunca de un conflicto cerrado.

**Si para el tiempo** (P568, sin cambios):
- **sí**, con peso 3 o más o si va a M3 (golpes, ruptura, una casa que se va);
- **no** en los demás casos: va a la cola con su plazo (el día en que vence el momento) y sale también en «Lo que toca» (§4).

**Partes** (las de 0098 y `interfaz-decidir.md` §4.1; ≤ 60 palabras):
- **título** de 5 palabras como mucho: lo que pasó («La vaca en el mijo», «La linde del llano», «Palabras en la fiesta», «El ganado de Camalus»);
- **situación** en 1–2 líneas: quién contra quién y qué pide la que se queja;
- **fichas:** el peso (leve, medio, grave o una vida), si hubo testigos, si son parientes y el momento («hablan las casas», «ante los mayores», «si no se acata»);
- **«Si no decides»:** Dejarlo, con lo más probable en una palabra (§3.5);
- **«¿por qué?»** (Escuchar): las dos versiones, quién lo vio, quién es pariente de quién, los pleitos anteriores entre las dos casas y, con `--pruebas`, los pesos exactos.

**Botones (entrega 1):**

```
LA VACA EN EL MIJO · no para
Una vaca de Clutamus entró anoche en el mijo de Burnus. Burnus pide una oveja.
 [medio] [lo vio Meiduena] [no son parientes] [hablan las casas]
  1) Mediar: lo más probable, Clutamus da una oveja
  2) Zanjar · 15: Clutamus da una oveja a Burnus · Clutamus acata · Burnus puede negarse
  3) Dejarlo: lo más probable, se arreglan entre ellos (lo que harán)
```

- **Mediar** abre un segundo paso (como las propuestas en pasos, P1816): **«¿Das la razón a alguna?»**, con tres botones:
  - «A ninguna», que es lo que harán;
  - «A Burnus», con lo que trae;
  - «A Clutamus», con lo que trae y con su coste («Burnus te escuchará menos»).
- **Zanjar** abre un segundo paso con **el arreglo** (P1839). Cada casa va con su palabra: «acata», «puede negarse» o «difícil».
- **Sin rango para zanjar:** el botón va **en gris con su porqué**, en una línea: «Zanjar: hace falta que te sigan (confianza 65; las casas te dan 55)». Así lo pide P1807, que es posterior y manda sobre P598 («no sale»). Con rango y sin prestigio: «te falta prestigio (tienes 12)». Para no llenar la tarjeta, el gris solo sale con peso 2 o más.

### 3.3 Mediar (orden 820; P1837, P1838)

**Cuándo:**
- en M1 o en M2, con cualquier rango (desde «Te oyen»);
- **una vez por conflicto y momento**.

**Qué hace:**
- La orden se da hoy y se aplica mañana (ADR 0022). **El día en que se aplica, el paso que vence se adelanta a esa velada** y se sortea con los pesos de mediar:
  - arreglo y compensación ×`mediar_<rango>` (×1,3 «Te oyen», ×1,6 «Te escuchan», ×2 «Te siguen», ×2,5 «Mandas»);
  - pelea y ruptura ×`mediar_pelea` (0,5).
- Así el resultado llega esa misma noche (JG1), sin decidirlo por decreto: el azar sigue mandando.
- Es un cambio de cuándo, no de cómo: los pesos son los de §6 de `conflictos.md`.

**Éxito o fallo:**
- **Sale bien** si el conflicto se cierra en ese paso por apagarse, arreglo, compensación o juramento: **+4 de prestigio** (causa 6, `mediar_prestigio_bien`).
- **Sale mal** si sigue al momento siguiente o acaba en pelea, ruptura, apartar o «se va»: **−3** (`mediar_prestigio_mal`).

**Dar la razón** (desde «Te escuchan», 30; dentro de mediar):
- **A la casa que se queja:** compensación a su favor ×2. La otra casa baja su confianza en ti entre 3 y 6 (`razon_confianza_min`–`_max`), o solo 1 si hubo testigos (`razon_confianza_testigos`).
- **A la casa señalada:** apagarse y arreglo ×2 y compensación ×0,5. La que se queja baja su confianza igual.
- **Equivocarse** (P1838): en el núcleo, la causa de un conflicto de dentro es siempre un suceso real, así que no hay acusaciones falsas dentro del castro. Por eso equivocarse es **dar la razón a la señalada cuando hubo testigos**: todos saben lo que pasó. Cuesta **−5 de prestigio** (causa 10, `razon_error_prestigio`), y la tarjeta lo avisa en el botón («lo vio Meiduena: te tendrán por parcial»). Sin testigos, nadie lo sabe y no cuesta nada más.
- **Por qué se haría:** para proteger a una casa que necesitas (la que más brazos da, la pariente), pagándolo con la otra. Es un dilema con coste, que es lo que pide `conflictos.md` §2.
- **CF10** («se equivoca en el 25–40 %») se cambia por PZ2 (§3.7).

### 3.4 Zanjar (orden 824; P597 sin cambios y P1839)

**Cuándo y cuánto cuesta:**
- con «Te siguen» o «Mandas», en un conflicto A abierto, de M1 a M3;
- **una vez por conflicto**;
- precio de **10, 15, 20 o 25 de prestigio** según el peso (`zanjar_precio_*`, causa 5).

**El arreglo** (segundo paso de la tarjeta; dentro de lo que se usa, `conflictos.md` §5.5):
- **«Compensación»** sale primero y marcada: la compensación típica del peso, que paga la casa señalada («Clutamus da una oveja a Burnus»). Si a esa casa no le llega, la cubren sus parientes, como en el núcleo, y la tarjeta lo dice («la pagan entre Clutamus y su hermano»).
- **«Deslinde»**, solo si la causa es una linde. No mueve nada: el campo se reparte como está y el conflicto se cierra.
- **«Perdón sin pago»**, solo con peso 1–2.
- No se puede apartar ni echar a nadie zanjando: eso va a la asamblea o a «Mandar», en la entrega 2.

**Quién acata:**
- cada casa tira con su azar, según su confianza en ti: con 35 o más, acata; con 20–34, se niega un 15 %; con menos de 20, un 50 % (`zanjar_confianza_*`, `zanjar_negativa_*`);
- la palabra de la tarjeta sale de ese mismo tramo: «acata», «puede negarse» o «difícil».

**Qué pasa:**
- **Si acatan las dos:**
  - se cierra con el desenlace «zanjado», con el recelo de una compensación (5);
  - lo que se paga se mueve de verdad esa velada (§3.6);
  - no hay +4: el arreglo lo has comprado.
- **Si una se niega:**
  - pagas la mitad (`zanjar_paga_si_niega`);
  - esa casa baja su confianza en ti en 3;
  - el conflicto **pasa al momento siguiente ese mismo día**, con sus plazos de siempre;
  - la tarjeta nueva lo dice («Burnus no aceptó tu arreglo»).

**Rechazos con su razón** (`order_reason`, como las demás órdenes):
- el conflicto ya cerrado;
- sin rango o sin prestigio;
- zanjado ya una vez;
- una de las dos casas el primer día de su duelo: se aplaza al día siguiente, y la tarjeta lo dice.

**Riesgo conocido:** con la confianza de hoy (55 de media en la fundación, y que no pasa de 60 en 12 años sin jugar, según Uxía), **«Te siguen» (65) no llega en el primer año**. Zanjar saldrá en gris casi siempre hasta que se responda la 74. No cambio el umbral: lo decidiste en 29c. Si con la 74 b sigue sin alcanzarse en 2–4 años, lo mido y te lo llevo.

### 3.5 «Lo más probable» (P1836)

La tarjeta da el desenlace más probable del paso siguiente:
- **sin hacer nada**, en «Dejarlo»;
- **mediando**, en «Mediar»;
- en «Zanjar», la palabra de cada casa.

Sale de `step_weights`, la misma función que sortea, consultada en una copia, como el sondeo de la asamblea (`probe()`). Una sola definición.

Las palabras (P569): **casi seguro** (≥ 75 %), **lo más probable** (el mayor, ≥ 45 %), **puede** (25–45 %) y **difícil** (< 25 %). Nunca porcentajes, salvo con `--pruebas`.

### 3.6 Qué se ve en la escena (P1840–P1842, P1832)

**La reunión (con mediar o zanjar):**
- **Cuándo:** la velada del día en que se aplica la orden.
- **Dónde:** **ante la puerta de quien media**. En El común la voz que guía no tiene cuerpo, así que **media en la escena la persona mayor que encabeza una casa que no es del pleito** (a igualdad, la que más confía en ti). Es la figura de «los mayores» de M2, que ya existe en el núcleo. Si todas las casas son del pleito, en la croa.
- **Quién va:** las dos cabezas de casa, frente a frente, y hasta dos adultos de cada casa detrás. La agenda los pone en `reunirse` en `casa`, con `house_at` = la casa de quien media.
- **Gestos:** «hablar» durante la franja. Al final:
  - si hay acuerdo, el de acuerdo de las dos cabezas;
  - si una casa no acata, su cabeza da la espalda y se va la primera.
- **Lo que se paga se ve pasar:**
  - la res, **llevada de una cuerda** por alguien de la casa que paga, de su redil al de la otra casa, después de la reunión y en la misma velada (las cabezas cambian de redil en esa franja);
  - la comida, **en cestos** (P1832).

**Lo que pasa sin ti también se ve** (P1841). La agenda lee los momentos de los conflictos y no escribe en ellos:
- **M1, «hablan las casas»:** la velada del día del paso, la cabeza de la casa señalada va a la puerta de la otra;
- **M2, «ante los mayores»:** la misma reunión de arriba, sin tu palabra;
- **pelea:** dos que se encaran y otros que los separan, sin golpes a la vista (CLAUDE.md, contenido). El golpe se ve después en el cuerpo del herido, cuando haya escena de heridas (`unreal-sincronia.md` 24);
- **ruptura:** nada en el momento; después, las dos casas no van juntas a los trabajos que ya comparten;
- **«se va»:** la casa sale con sus cosas por la puerta del castro hacia Alto do Castro. La mudanza ya existe: falta verla.

**Mientras está abierto** (P1842):
- un icono pequeño sobre el sitio de la causa: el campo dañado, la linde, la croa si fue en la fiesta, la casa del difunto en la herencia;
- en la ficha de las dos casas, «con quién hay recelo», con su causa y en palabras («desde lo del mijo; se pasa en un año»).

**Al cerrarse:** una línea en Novedades con su causa («Zanjaste lo de la vaca en el mijo: Clutamus dio una oveja a Burnus») y el cambio de prestigio en la barra.

**Lo que hace falta para verlo** (Antía decide la forma):
- una lectura en `c_game.h` de los pleitos abiertos: casas, causa, sitio, peso y momento, para el icono y la pestaña «Pleitos» del panel Castro;
- una lectura de **lo que pasa hoy de una casa a otra**: compensación, préstamo, devolución y trueque, para el porteador de P1832;
- las dos solo se añaden: sin subir `GALSIM_API_VERSION`.

### 3.7 Qué cuesta y qué deja en las casas: resumen

| Verbo | Rango | Coste | Lo que deja |
|---|---|---|---|
| Dejarlo | — | Nada | Sigue su curso (§5 de `conflictos.md`) |
| Mediar | Te oyen | +4 de prestigio si sale bien; −3 si sale mal | Más arreglos y compensaciones; menos peleas; el recelo del desenlace |
| Dar la razón | Te escuchan | −3 a −6 de confianza de la otra casa (−1 con testigos); −5 de prestigio si das la razón a la señalada con testigos | La compensación inclinada |
| Zanjar | Te siguen | 10, 15, 20 o 25 de prestigio; la mitad y −3 de confianza si se niega una | Cerrado y pagado esa velada; recelo 5 |
| Entrega 2 (pagar, convidar, mandar, a la asamblea) | Según `conflictos.md` §6 | De la reserva, comida, 5–15 de prestigio o confianza (insistir) | Según §6 |

### 3.8 Texto y órdenes

El texto va primero: la tarjeta sale del núcleo y `galsim_texto` la imprime (0098). La sintaxis es de Antía; propongo la de `conflictos.md` §11.3:
- `pleitos` (hoy, `cuentas` solo con `--pruebas`; con un nombre que no choque con la «cuenta» del prestigio);
- `pleito <n>`;
- `mediar <n> [<casa>]`;
- `zanjar <n> compensar|deslindar|perdon`;
- `dejar-pleito <n>`, para no chocar con `dejarlo` del robo.

Las órdenes son 820, 824 y 827 (esta sin p0 = 1, que es del robo). En Una vida, `kNotInMode`.

### 3.9 Criterios (P1844; `galsim_conflict_criteria --pleitos`, con los jugadores automáticos de `conflictos.md` §12)

**Los jugadores automáticos:**
- «no intervenir»;
- «mediar siempre»;
- «mediar solo lo grave» (peso ≥ 3);
- «zanjar lo grave» (con la confianza forzada en una copia, para que haya rango);
- «da la razón a la señalada».

| N.º | Qué | Objetivo |
|---|---|---|
| **PZ1** (CF9) | «Mediar siempre» frente a «no intervenir» | Arreglos y compensaciones, +15 a +30 puntos; el prestigio medio a 10 años **no** es mayor que con «mediar solo lo grave» |
| **PZ2** (sustituye a CF10) | Dar la razón a la señalada | Con testigos, −5 de prestigio en el 100 % de los casos; sin testigos, 0 |
| **PZ3** (CF15) | Zanjar | Se acepta en ≥ 85 % con casas de confianza ≥ 35; en el 35–65 % con alguna < 20; el prestigio a 10 años **no** es mayor que con «mediar solo lo grave» |
| **PZ4** (CF11) | Cortes del tiempo por pleitos en El común | ≤ 3 al año; R1 sigue en 8–20 |
| **PZ5** | El eco | El 100 % de las mediaciones y de las veces que zanjas tienen su línea en Novedades esa misma noche, con su causa |
| **PZ6** | No es un botón falso (como JG2) | En una copia del día, «Mediar» frente a «Dejarlo», por caso: los cierres en paz (apagarse, arreglo, compensación, juramento) suben **≥ 10 puntos** con «Te escuchan» |
| **PZ7** | La reunión en la agenda | El día de una mediación o de zanjar, las dos cabezas y quien media están en `reunirse` en su casa en la velada en el 100 % de los casos; ninguna criatura queda sola (P505) |
| **PZ8** | La tarjeta | TJ1–TJ4 de 0098 para las tarjetas de pleito y sus segundos pasos; «lo más probable» coincide con el sorteo de la copia en ≥ 95 % de los casos, igual que el sondeo con la votación |
| **PZ9** | Tarjetas de pleito al año | 2–5 por castro (con CF1 A 3–4, y una por momento) |
| **PZ10** | Sin jugador, nada cambia | CF1–CF3 A, CF12 y la escalera de «se va» igual que antes (la reunión de P1841 cambia la agenda, no los sorteos; si los testigos se mueven, se mira con Roi) |
| **ES1** (escena, en el PC) | El porteador | Cada movimiento del día entre casas tiene su porteador en la escena, en la franja en que el núcleo lo mueve; prueba de la capa |

**Coste:** dentro de los ≤ 100 ns por persona-día de conflictos y guerra (CF14). Las tarjetas se miran solo el día en que cambia un momento.

---

## 4. El ritmo de 72: cómo se mide y qué hace «Lo que toca»

**Lo decidido (0100 §4):**
- algo que hacer o decidir **cada unos 5 minutos de reloj**, en general;
- lo importante, **cada unos 20 minutos**;
- se mide con la herramienta de las tarjetas, a ×1 y a ×2, y se ajusta con «Lo que toca».

**Las cuentas** (velocidades de `GalSimSubsystem.cpp`):

| Velocidad | Un día | 5 minutos | 20 minutos | Una estación | Un año |
|---|---|---|---|---|---|
| ×1 | 120 s (con 15 s de noche) | 2,5 días | 10 días | ≈ 3 h | ≈ 12 h |
| ×2 | 15 s | 20 días | 80 días | ≈ 23 min | ≈ 91 min |
| ×3 | 3 s | 100 días | 400 días | ≈ 4,5 min | ≈ 18 min |

- **A ×2, los 20 minutos son una estación:** la asamblea sola ya da lo importante cada 20–23 minutos, y el robo, la comida y los pleitos graves lo llenan.
- **A ×1 no puede haber una decisión de verdad cada 2,5 días:** sería un juzgado de guardia (`conflictos.md` §2: «lo que no queremos»). A ×1 se mira la vida o se baja a una persona.

Por eso, la **pregunta 77**: a qué velocidad cuentan los 5 y los 20 minutos (★ a ×2; a ×1, que siempre haya algo a mano).

### 4.1 Qué se cuenta (P1846)

**Una decisión nueva** es:
- una tarjeta que entra en la cola, pare o no el tiempo;
- **o** un elemento nuevo de «Lo que toca» con un botón «Cómo» que lleve a un verbo.

**Una importante** es una tarjeta que para el tiempo: la asamblea, el robo, la comida o la simiente, un pleito grave, una muerte con su botón, el sitio y la meta.

**No cuentan:**
- lo que el jugador hace por su cuenta sin que nadie se lo ofrezca (marcar una zona, llevar a alguien): es bueno, pero no lo garantiza el juego;
- las tarjetas que no piden nada (TJ3).

**La herramienta:** `--tarjetas --reloj`, sobre la de TJ (`interfaz-decidir.md` §6.4):
- juega 20 partidas × 1 año en El común con el jugador que elige «lo que harán»;
- apunta el día de cada decisión nueva;
- pasa los días a minutos de reloj a ×1 y a ×2, sin contar el tiempo parado de las tarjetas;
- juzga el año 1 y el año 3 por separado (la fundación está más apretada).

| N.º | Qué | Objetivo |
|---|---|---|
| **RT1** | A ×2, ventanas de 5 minutos (20 días) con al menos una decisión nueva | ≥ 90 % |
| **RT2** | A ×2, el hueco más largo entre dos importantes | ≤ 25 min (100 días) en ≥ 90 % de los años; media 10–25 min |
| **RT3** | A ×1, el tiempo de reloj con al menos un elemento de «Lo que toca» con verbo o una tarjeta abierta | ≥ 90 % |
| **RT4** | Que no agobie | ≤ 3 elementos a la vista en «Lo que toca» (ya es así); TJ8 (≤ 6 paradas por estación, p90) sigue; ningún elemento vuelve a salir en 10 días después de vencer sin que nada haya cambiado |
| **RT5** | Que no sea falso | El «Cómo» de cada elemento lleva a una orden que pasa (TJ4) y que, en una copia, cambia algo frente a no hacerla a 30 días (JG2) |

**Lo que hay hoy, a ojo** (de `jugable.md` §1; **sin medir con la herramienta**):
- unas 9 paradas al año, que a ×2 son una cada 10 minutos: lo importante ya cumple;
- entre dos asambleas pasan unos 90 días con 1 o 2 paradas, así que a ×2 hay huecos de 10–15 minutos sin nada nuevo: **RT1 no cumple**;
- «Lo que toca» tiene hoy cuatro fuentes: la casa que no llega, la asamblea, el techo y la leña. Solo la asamblea abre una tarjeta con «Cómo».

### 4.2 Qué hace «Lo que toca» (P1845)

**Las reglas:**
- cada elemento **entra** cuando hay algo que se puede hacer y tiene un plazo;
- **sale** al resolverse o al vencer;
- se ordenan por plazo, como mucho 3 a la vista;
- **todos llevan un «Cómo»** que abre una tarjeta o la ficha con el verbo;
- todo sale de lo que ya calcula el núcleo y de lo que sabe el castro, nunca de la verdad escondida (condición de Iria en 0098).

| Fuente | Entra cuando | Plazo | «Cómo» abre | ¿Nueva? |
|---|---|---|---|---|
| Una casa que no llega | `reaches_harvest()` falso | La fecha en que se le acaba | T3.1 | Ya está; falta el «Cómo» |
| La asamblea | La víspera, o la fecha si falta más | El día de la asamblea | Su tarjeta | Ya está |
| El techo antes del invierno | La meta del techo sin cumplir | Su plazo | La ficha de la obra más atrasada (prisa) | Ya está; cambia el «Cómo» |
| La leña para el invierno | La leñera corta, como en la cabecera | Lo que dure la leñera | La ficha del sitio de leña más cercano, con «marcar aquí» | Ya está; falta el «Cómo» |
| **Un pleito abierto** | Su tarjeta está en la cola | El día en que vence el momento | Su tarjeta (§3.2) | Nueva |
| **Una obra parada** | `stall_reason` dice «falta gente» o «falta material» (este, solo si traerlo la adelanta, P1824) | 10 días | La ficha de la obra (prisa) o el encargo de piedra | Nueva |
| **Una casa sin campo antes de la siembra** | Una casa sin zona de campo en los 20 días antes de su siembra | El primer día de siembra | La ficha del llano con «campo para…» | Nueva |
| **La meta del año va tarde** | `goal_progress` por debajo de lo que tocaría a esta altura | Su plazo | El verbo de la meta (zona, obra, reserva) | Nueva |
| **Un campo que se cierra** | El monte en etapa 2 en el campo de una casa | Cuando pasa a la etapa 3 | Pedir a la casa que lo roce (721) | Nueva |
| **La bellota** | Año de bellota y sin zona en el robledal (otoño) | El 1-XII | La ficha del robledal | Nueva |

**Sin medir:** cuántos elementos nuevos salen al año. Con estas fuentes calculo a ojo de 15 a 25 al año, sin contar la cola de tarjetas, lo que daría una decisión cada 15–25 días: justo lo que pide RT1. Lo mide la herramienta de RT antes de tocar nada. Si pasa de 3 a la vista durante más de un tercio del año, se recorta por plazo.

---

## 5. Orden de trabajo de las próximas semanas (solo de dentro)

**Las reglas del orden:**
- Lo que el director nota primero va primero. Lo que ya está casi, se cierra antes que lo que no existe.
- La CI en rojo y los fallos que dicen mentiras (P1824–P1828) van siempre delante.
- **Los días son a ojo**, de las auditorías de Antía (`unreal-sincronia.md` §5) y de Xoán (su postura de la 73). Antía pone los suyos.
- Cada hito se enseña con **vídeo** grabado en el portátil (`primera.ps1 … -Video`, `tools/unreal/video.py`) y con la QA de Uxía.

| Semana | Núcleo y texto (Antía) | Escena (portátil y Xoán) | Frases e historia (Iria) | QA (Uxía) y medida (Roi) |
|---|---|---|---|---|
| **1** (29-XII a 4-I) | P1819 (las cuatro propuestas fuera, 1 h); P1824–P1828 (lo que dice la verdad); **P1830** (la asamblea reunida, 1 día); P1829 (la medida de 0016); empieza la entrega 1 de los pleitos | La asamblea reunida y los gestos de voto; **el porteador** (cesto y res de una cuerda, P1832); **el frío junto al fuego** (P1833) | Frases de la tarjeta de pleito y de sus pasos; la línea de la causa del frío (P1834); si valen antorchas de noche en el robo (P1849) | **Uxía: las tres a un paso (cabañas, ganado, zona de leña), en Unreal y contra un control.** Roi: P1822 (con zona y sin ella) y los criterios RT y PZ en la herramienta, con Antía |
| **Hito 1** (≈ 4-I) | **Vídeo «La primavera en Unreal, primera pasada»:** la asamblea reunida, las zonas, la obra con su causa verdadera, el cesto prestado que se lleva y el frío junto al fuego | | | Las primeras mecánicas dominadas, si pasan la QA |
| **2** (5 a 11-I) | **Pleitos, entrega 1** acabada en el núcleo, el texto y la interfaz C; «Lo que toca» con las fuentes nuevas (P1845); la herramienta `--reloj` (RT1–RT5); lo que trae un encargo (P1848); explorar y los papeles sin efecto, fuera del menú (P1847, P1852) | La tarjeta del pleito en Unreal; **la reunión ante la puerta de quien media** y la res que pasa; el icono sobre el sitio de la causa; M1 y M2 sin jugador (P1841) | Revisión de las frases del pleito en la escena y del códice «¿Cómo se arreglaba un pleito?» (ya pedido en `conflictos.md` §16) | Roi mide PZ1–PZ10 y RT1–RT5, y ajusta |
| **Hito 2** (≈ 11-I) | **Vídeo «Un pleito mediado»:** la vaca en el mijo, la tarjeta, la reunión, la oveja que pasa; y la primavera entera a ×2 con su cuenta de ritmo | | | |
| **3** (12 a 18-I) | **Pleitos, entrega 2** (pagar, convidar, mandar, a la asamblea con `imponer`); lo que respondas a la 73, la 74 y la 75 | El robo de noche (P1849): el cercado, la partida que sale y vuelve; la casa que se va con sus cosas | Frases de la entrega 2 | **Uxía: la primavera entera en Unreal**, con una persona que no conoce el juego (TJ5 = 0) y contra un control (§2) |
| **Hito 3** (≈ 18-I) | **Vídeo «Una estación de El común entera»** (70 a) | | | El criterio de §2 |
| **4–5** (19-I a 1-II) | **La obra común (110) y roturar (111)**, lo decidido en 71 a después de los pleitos; la causa y el botón en las paradas de muerte y enfermedad (`jugable.md` §6.9); los botones de Una vida que faltan (rutina, la mesa, pedir y devolver) | **El monte en la escena** (etapas, quema, suelo negro; 5–8 días); el cuerpo: cama, fiebre, cojera y vendas, y hambre (3–5 días); la criatura en brazos; el entierro, cuando Iria fije el rito | El rito del entierro; frases de la obra común | Uxía: el año entero en el texto (las cinco paradas de 0098 y los pleitos) |
| **Hito 4** (≈ 1-II) | **Vídeo «El año de dentro»:** un año de El común en Unreal, con la obra común levantándose y el monte que cambia; la prueba de 0098 §4 (una persona nueva juega el primer año sin escribir) | | | Recuento de §1 rehecho: cuántas dominadas |
| **6 y siguientes** | Una vida por dentro: los pleitos (entrega 3), el cuerpo que pasa factura, las gracias, votar con tu persona; las ventajas de las habilidades (0017), si el director las quiere ya | Lo que falte de §1 | — | Recuento de §1 en cada cierre. **Cuando las 19 estén dominadas, o el director diga que está contento, se pasa a lo macro** (0101 §2) |

**En paralelo y sin esperar:**
- Xoán sigue con el arte de 0095 (Fab, MetaHuman, peinados), como dice 0098 §4.
- Mientras la 73, la 74 y la 75 no se respondan, la semana 3 hace solo la entrega 2 de los pleitos y la escena del robo.

---

## 6. Lo de fuera que queda congelado (0101 §3)

**Sigue funcionando como hoy y solo se arreglan fallos:**
- **los vecinos** y su registro: robos, fama, recelo, postura y noticias entre ellos (CF17, CF23);
- **el robo, en lo que pasa fuera:**
  - el encuentro en el camino (la «pelea en directo» de 54 a);
  - la investigación (826–829: acusar, ver el ganado, preguntar, dejarlo);
  - ir a por el ganado a su castro (804);
  - las venganzas de los vecinos.

  Lo de dentro del robo (la tarjeta, el cercado, la partida que sale y vuelve, lo que queda en las casas) sí sigue (§1, n.º 19). El encuentro en el camino va al final de lo de dentro, como frontera;
- **la gente de fuera** (llegadas, acoger 940). Sin 941 ni 942, sin hablar por quien llega en Una vida y sin la ampliación de GF. Que la llegada no pare el tiempo es un fallo, y su tarjeta (P1812) va como arreglo;
- **las bodas con los vecinos** (CF18-a y b). Sin CF18-c ni d;
- **el regalo y el convite a un vecino** (115, E4a). Sin E4b–d: tratar con un vecino, acoger huéspedes, el comercio entre castros;
- **los pleitos de escala B y C** y sus verbos: pedir a un vecino que medie (826), plantarse (823), el desafío;
- **la guerra:** G2 en adelante, las incursiones y la venganza propuestas (834, P506), que los vecinos ataquen el castro (G3) y luchar en primera persona;
- **Alto do Castro como castro con gente** (`unreal-sincronia.md` 4.7) y **los vecinos en la escena** (37);
- **la yunta (103) y la ayuda en la siega (105) con Alto do Castro**, fuera del menú (P1819) hasta lo macro. **Pregunta 76**, porque 71 a las nombra;
- **el oro, el bateo y el orfebre** (0066), las épocas, la elección de época, Roma y sus sucesos, el mapa grande, varios castros y la dinastía;
- **«irte» a otro castro** en Una vida (§7.1 de `conflictos.md`).

---

## 7. Riesgos

- **Más cosas que hacer sin nada en juego no cambian nada** (Uxía). El ritmo (§4) sin la 73 da botones que no importan. Por eso RT5 exige que cada «Cómo» cambie algo a 30 días, y la medida de 0016 (P1829) va en la semana 1.
- **El pleito continuo:** si los pleitos llegan a la tarjeta más de 5 veces al año, El común se vuelve un juzgado (PZ4, PZ9). Si pasa, se para en la tarjeta solo el peso ≥ 3, como ya dice P568, y el resto va solo a «Lo que toca».
- **Mediar como botón mágico:** adelantar el paso (P1837) hace que se note, pero podría hacer de mediar la jugada ganadora. Lo vigila PZ1: el prestigio de «mediar siempre» no puede superar al de «solo lo grave».
- **Zanjar inalcanzable** hasta que se responda la 74 (§3.4).
- **La escena que inventa:** quién media en la escena (P1840) y lo que pasa sin ti (P1841) son lecturas del núcleo, nunca decisiones de la capa. Si la capa reparte algo, se anota como «lo pone la capa» (`unreal-sincronia.md` 4.6).
- **Que la reunión cambie los sorteos:** la visita de M1 y la reunión de M2 mueven gente en la agenda, y los testigos se leen de la agenda. PZ10 lo vigila.
- **Cinco semanas es mucho para una Antía:** las semanas 1–3 son lo de 0100, y las 4–5 dependen de la 73 a la 75. Si se va, se recorta el monte en la escena antes que los pleitos.

---

## 8. Preguntas para el director (en `pendientes.md`)

75. **Al empezar casi ninguna casa es pariente: ¿se puede pedir comida prestada a cualquier casa?** (★ a: sí, con más «no» si no hay lazo y con la deuda que, si no se devuelve, acaba en pleito).
76. **La yunta y la ayuda en la siega se piden a Alto do Castro, que es otro castro:** ¿esperan a lo macro o se hacen ya, porque las nombraste en 71? (★ a: esperan, fuera del menú).
77. **¿A qué velocidad cuentan los 5 y los 20 minutos?** (★ a: a ×2, la velocidad de jugar El común; a ×1, que siempre haya algo a mano en «Lo que toca»).

---

## 9. Provisionales de detalle (P1830–P1852; 0020 §2; sin medir salvo lo dicho)

En [`provisionales.md`](../decisiones/provisionales.md):

| N.º | Qué |
|---|---|
| P1830 | La asamblea reunida en las cuatro estaciones |
| P1831 | Las tarjetas a su hora en la escena |
| P1832 | Lo que pasa de una casa a otra se ve |
| P1833 | El frío junto al fuego |
| P1834 | La causa del frío y de la enfermedad, dicha |
| P1835 | Escuchar es el «¿por qué?» de la tarjeta |
| P1836 | La tarjeta del pleito y «lo más probable» |
| P1837 | Mediar adelanta el paso y se juzga en esa velada |
| P1838 | Dar la razón y equivocarse |
| P1839 | Zanjar: el arreglo, el gris y el duelo |
| P1840 | Quién media en la escena y la reunión |
| P1841 | Los pleitos sin ti también se ven |
| P1842 | El icono del pleito y el recelo en la ficha |
| P1843 | Los pleitos en tres entregas |
| P1844 | Criterios PZ1–PZ10 y ES1 |
| P1845 | Las fuentes nuevas de «Lo que toca» |
| P1846 | El ritmo, RT1–RT5 |
| P1847 | Explorar sale del menú hasta que traiga algo |
| P1848 | Lo que trae un encargo se ve llegar, y la caza no se toca sin medir |
| P1849 | El robo de noche en la escena |
| P1850 | El pleito no para el tiempo salvo lo grave |
| P1851 | El orden de trabajo y los hitos de §5 |
| P1852 | Los papeles de defensa sin efecto, fuera del menú |

---

## 10. Lo que concreta la decisión 0105 (73 b, 74 b, 75 a) · para Antía

_Roi, 28-12-2026, rama `claude/roi-0105`. Provisionales **P1890–P1906** (0020 §2). **Nada está medido:** las cuentas de abajo son a mano y cada cifra lleva su horquilla para calibrar. Base: la decisión [0105](../decisiones/0105-peligro-confianza-prestar-y-prosperar.md), las posturas de Iria en la 73 y la 74 (`pendientes.md`), `economia.md` §20 (0016, P1853–P1863), ADR 0049 (salud), ADR 0062 (mando) y `economia.md` §16.4 (E2c, la ayuda entre parientes). Orden de Antía (0105): primero 74 b y 75 a; lo del frío y la dificultad, después de calibrar 0016._

### 10.1 · 73 b: el frío y el mal dormir que enferman y matan (P1890–P1892)

**Sensación:** el invierno de la casa que no llenó la leñera se nota: más catarros, alguien en cama junto a un fuego flojo y, a veces, un entierro con su causa dicha («murió del pecho; en su casa quemaban tojo desde enero»). La casa con la leñera llena pasa el mismo invierno sin nada. La palanca del jugador ya existe: la zona de leña, la meta «leñera» (`meta_lena_dias` 120) y la leñera de la despensa.

**Lo que no cambia.** El mal de pecho, su duración y su letalidad por edad (ADR 0049, §27–§28) y **P403**, que resta de la mortalidad de fondo lo que el mal de pecho da en condiciones normales. Así, en una casa con fuego entero y bien dormida se muere **lo mismo que hoy** (S8 sigue en ±5 %): solo muere de más quien pasó frío o durmió mal, persona a persona, como pide 0016 («sin multiplicadores sin causa»). Los grados de abrigo (`fuego_pobre_c` 2, `sin_lena_c` 4) son [RECONSTRUCCIÓN] de Iria y **no los toco**.

**P1890 · Lo que se mueve (`necesidades.json`, todo «equilibrio»):**

| Parámetro | Hoy | Propuesta | Horquilla | Qué hace |
|---|---|---|---|---|
| `fuego_pobre_catarro` | 1,5 | **2** | 1,5–2,5 | × riesgo de catarro la noche de fuego pobre (el humo de la leña verde; que el humo agrava lo respiratorio, `salud-medicina-y-curacion.md`) |
| `sin_lena_catarro` (nuevo) | — | **3** | 2–4 | × riesgo de catarro la noche sin fuego (hoy solo cuenta por los grados) |
| `complicacion_fuego_pobre` (nuevo) | — | **1,5** | 1,3–2 | × `p_complicacion` si la calentura empieza tras una noche de fuego pobre |
| `complicacion_sin_lena` (nuevo) | — | **2,5** | 2–3 | Ídem, tras una noche sin fuego |
| `complicacion_mal_dormida` (nuevo) | — | **1,5** | 1,3–2 | Ídem, con el descanso del alba por debajo de `umbral_muy` (35) |
| `letal_fuego_pobre` (nuevo) | — | **1,3** | 1,2–1,5 | × riesgo del día de quien está en cama con mal de pecho, la noche de fuego pobre en su casa |
| `letal_sin_lena` (nuevo) | — | **1,6** | 1,4–2 | Ídem, la noche sin fuego |

- Se multiplican con lo que ya hay (`frio_catarro`, `vulnerable_*`, `letal_frio_mojada`, `letal_sin_cuidado`), cada uno una vez por noche y persona, sin recorrer a nadie más (0029, 0041; coste < 5 ns por persona y día, a medir).
- Cuenta a mano (sin medir): un crío de 1–4 años en una casa con 30 noches de fuego pobre en el invierno coge 1,6 catarros más; con calentura 0,35 y complicación 0,015 × 1,5 × 1,5 (menor), muere de pecho en torno a un 0,4 % más ese invierno; sin leña del todo, en torno al 1,2 %. En un castro de 30 con 2 casas así cada invierno, una muerte de más cada 4–8 años: se nota, no es una masacre.
- **P1891 · La costumbre de la leña no se toca.** La gente ya va a por leña cuando la leñera baja de `lena_aviso_dias` (7) y con temporal no puede: ahí está el peligro. Si FR1 sale bajo (casi ninguna casa pasa frío sin jugador), la palanca es `lena_aviso_dias` 7 → 4 (la costumbre reacciona más tarde), no el frío.
- **Lo que se ve:** la causa va al parte y a la Crónica como ya pide P1834 («del pecho, tras un invierno de fuego pobre»); en la escena, el humo flojo de Xoán (`hearth_of`).

**P1892 · Criterios (`galsim_needs_criteria --frio`, Realista, todo encendido, 100 × 10 años):**

| Id | Qué | Cumple |
|---|---|---|
| FR1 | Noches de fuego pobre o sin fuego por casa e invierno, sin jugador | media 3–15 (diagnóstico; < 3 → P1891) |
| FR2 | Muertes de mal de pecho por persona-invierno, con ≥ 7 noches de fuego pobre o sin fuego frente a sin ninguna (menores de 5 y de 65 o más) | × 1,5 a × 3 |
| FR3 | S8 por tramos, casas sin noches de fuego pobre | ±5 % frente a hoy |
| FR4 | El jugador que llena la leñera (meta leña cada otoño) frente a la misma semilla sin jugador: muertes de pecho de invierno | −20 a −50 %; nunca 0 en todas |
| FR5 | Catarros de quien amanece por debajo de `umbral_muy` ≥ 3 días de la semana frente a quien no | × 1,3 a × 2 |
| FR6 | Muertes de pecho tras frío o mal dormir sin su causa en el parte | 0 |

### 10.2 · 73 b: la dificultad elegida al empezar (P1893–P1895)

**P1893 · Tres niveles del mundo y «A medida», elegidos al empezar.** Cambia P188:
- el **mundo** (lo que aprieta) se elige al empezar y **no se cambia en la pausa** (0105 dice «elegida al empezar»; y así las partidas se pueden comparar y la Crónica no miente);
- **«Sin ayudas» deja de ser una dificultad** y pasa a las ayudas (P187), que sí se cambian en la pausa;
- los criterios se miden siempre con «Realista» (como P188).

**P1894 · Qué mueve cada nivel.** Solo lo que da la historia; el tope de «Duro» es el de Iria en la 73 (escasez 0,30, mala grave 0,10, × 2,5), todo [RECONSTRUCCIÓN] débil y así se dice en el códice.

| | Más llevadero | **Realista** (por defecto) | Duro |
|---|---|---|---|
| Años de escasez (PE1) | la mitad: ≈ 8 % | lo que da el tiempo (16 % medido; 10–33) | ≈ 30 %, nunca > 33 |
| Mala cosecha grave con los terribles (PE2) | la mitad: ≈ 3–4 % | ≈ 7,5 % (4–10) | ≈ 10 %, nunca más |
| Muertes de más en la mala grave (PE4) | × 0,75 del exceso de Realista | +60 a +90 % (+30 a +150) | +120 a +150 %, nunca > +150 |
| Frío y mal dormir (P1890) | × 0,75 de lo que pasa de 1 | el valor de la tabla | la parte alta de cada horquilla |
| `anio_terrible_prob` | 0,01 | 0,02 | 0,02 (0,03 solo si PE2 de Duro queda corto) |
| La línea de ayuda del menú | «Los años malos, la mitad de veces y menos dañinos. Se aparta de la historia; lo dice el códice.» | «Lo más cerca que sabemos de cómo era.» | «La parte alta de lo que se sabe: años malos más a menudo y más dañinos. Nunca más que la historia.» |

- **Cómo se hace sin tocar el tiempo:** «Más llevadero» rehace con un flujo propio (`DIFF`) la mitad de los años que el tiempo da de escasez o malos (`dificultad_rehacer` 0,5); «Duro» fuerza años por el camino del año forzado que ya existe (P1856): `dificultad_forzar_escasez` 0,12 y `dificultad_forzar_grave` 0,04 (horquillas 0,08–0,15 y 0,02–0,05, hasta caer en PE1 ≈ 30 % y PE2 ≈ 10 %). Las muertes van por los `k` de P1853: en Duro, el valor que dé PE4 +120 a +150 % sin salir de la horquilla (larga 2,5–6, Iria §20.9); en «Más llevadero», `k × 0,75`.
- **«Más llevadero» no baja la mortalidad de fondo de la infancia** (lo que decía P188): con el fondo −25 % el castro crecería sin techo. Solo baja lo que matan las crisis.
- Los vecinos no entran (0101: lo macro).
- Datos en `clima.json` y `comida.json`, por nivel; «A medida» enseña cada uno con su valor de Realista al lado.

**P1895 · Criterios (`galsim_food_criteria --peligro --dificultad llevadero|duro`, 100 × 50):**

| Id | Qué | Cumple |
|---|---|---|
| DF1 | Duro sin jugador: PE1 ≤ 33 %, PE2 ≤ 10 %, PE4 ≤ +150 %; castros bajo la mitad de su gente en 50 años | todo dentro; ≤ 5 de 100 (Iria: dura, no imposible) |
| DF2 | Duro con el jugador de PE13 (prevé) | 0 castros bajo la mitad; exceso de la mala grave ≤ 0,5 × sin jugador |
| DF3 | Más llevadero sin jugador | PE8 natural ≤ +0,35 %; PE1 y PE2 ≈ la mitad de Realista (±30 %) |

### 10.3 · 74 b: la confianza y el prestigio, solo por resultados (P1896–P1901)

**Sensación:** dejar correr no da mando; acertar, sí. Las casas recuerdan quién tenía razón: si insististe y salió bien, las que votaron que no vuelven a ti con algo más («Tenías razón con la reserva»); si salió mal, lo pagas. Iria (74): no baja a cero sin más, porque la edad y la casa dan una posición de partida, y repartir en el año malo pesa tanto como acertar.

**P1896 · La confianza no sube sola; vuelve despacio al medio.**
- `confianza_casa_bien` 1 → **0**: «casa bien» ya no sube la confianza. `techo_pasivo_confianza` (P1348) queda sin uso (se deja en `mando.json` para «A medida»).
- **Vuelta al medio:** al cerrar cada estación, la confianza de cada casa que esté a más de `confianza_banda_medio` **10** de `confianza_medio` **50** se mueve **1 punto** hacia el medio (`confianza_vuelve`, horquilla 0–2). Entre 40 y 60 no se mueve. Sube a quien se quedó abajo (Iria) y baja despacio lo ganado: 4 puntos al año, lo que da una meta.
- «Casa mal» sigue igual (−2 de confianza y de prestigio por casa y estación con hambre, sin techo o cargada): con la 73 b, el castro sin jugador baja en los años malos.

**P1897 · El prestigio que llega solo, poco.** `prestigio_casa_bien` 2 → **1** y `techo_pasivo` 60 → **40** (horquilla 30–45): da para mandar 2–3 veces y no para zanjar mucho. La reserva de costumbre (causa 11, P1329) sigue en 0 para el pasivo.

**P1898 · Lo que sube cuando sale bien algo tuyo** (`mando.json`, «equilibrio»; causas nuevas de confianza y prestigio, los números los pone Antía; todo sale de sucesos que ya existen o de su día de juicio, sin estado por persona):

| Lo que sale bien | Quién y cuándo | Confianza | Prestigio |
|---|---|---|---|
| **Meta del año cumplida** (P1349) | cada casa, el día de su juicio | `meta_confianza` 3 → **5** (4–6) | `meta_prestigio` 6 (igual) |
| **Comer en el año malo gracias a la reserva** | la siega siguiente a un año de escasez o malo, cada casa que sacó de una reserva que propusiste (106 aprobada por tu propuesta, o tu 901) y en la que nadie llegó a hambre media | `confianza_reserva_salva` **6** (4–8) | `prestigio_reserva_salva` **8** (6–10), una vez |
| **Repartir en el año malo** (Iria: pesa como acertar) | tu 900 o 901 a una casa en escasez que la deja fuera de hambre media hasta la siega | `confianza_reparto_malo` **5** (= `confianza_acierto`) | causa 12 × 2 en año malo (tope `prestigio_repartir_tope` igual) |
| **Propuesta que sale bien** (`confianza_acierto` 5, hoy sin efecto) | las casas que votaron sí, el día de su juicio (abajo) | **+5** | `prestigio_acierto` **2** |
| **Mejora que funciona** (`prosperar.md`, «Lo que dio» ≥ 10 % en su primera siega) | la casa a la que se la ofreciste | `confianza_mejora` **4** (3–6) | `prestigio_mejora` **3**, tope 9 al año |
| **…y la copia otra casa** (P1875) | la que copia | **+1** | **+1**, tope 4 al año |
| **Mediar en paz** (P1837) | las dos casas, esa velada | `confianza_mediar` **3** (2–4) | +4 (ya está en §3.7) |

**El día de juicio de una propuesta** (solo de las que se pueden juzgar; las demás, ni suben ni bajan): 106 reserva, a la siega (nadie de las casas en hambre media hasta la siega); 110 obra común, a su fecha (acabada); 111 roturar, a la siega siguiente (el campo sembrado y segado); 114 quema compartida, esa tarde (prende sin escaparse); 115 regalo, a los 365 días (vuelta o recelo más bajo); la norma de rotación de prosperar, a su segunda siega («Lo que dio» ≥ 0). Sale mal si no se cumple.

**P1899 · Insistir y acertar, y fallar.**
- **Tenías razón:** de una propuesta en la que insististe (`insistir_coste_*` igual: 5–15) y que sale bien, cada casa que votó que no recupera, al cerrar la estación siguiente al juicio, **lo que perdió al insistir + `razon_extra` 2** (1–3), con la línea «Los de Burnus: tenías razón con la reserva». Tu prestigio, `prestigio_razon` **+4** (en vez de +2).
- **Fallar:** la propuesta que sale mal quita `confianza_error` **−3** (hoy −5 y a las de en contra; pasa a las que votaron sí) y `prestigio_fallo` **−2**; si además insististe, las que votaron que no pierden **−2** más (no les hiciste caso y tenían razón) y el prestigio −4. Lo perdido al insistir no vuelve.
- Así, insistir es una apuesta con premio: bien, ganas más que sin insistir; mal, pierdes el doble.

**P1900 · `imponer` al alcance en 2–4 años.** Se dejan los umbrales (30, 65, 85; P656) y el coste (20–40). Cuenta a mano, sin medir, del buen jugador (confianza media de partida 55, de 40–70), por año y casa de media:

| | Puntos al año |
|---|---|
| Una meta cumplida | +5 |
| Dos propuestas que salen bien, 60 % de sí | +6 |
| Una insistida que sale bien | +4 |
| Dos mejoras que funcionan y alguna copia (6 casas) | +1,6 |
| Un pleito mediado en paz | +1 |
| Alguna casa mal | −0,5 |
| Vuelta al medio, por encima de 60 | −4 |
| **Total** | **≈ +13** |

Llega a «Te siguen» (65) hacia el año 1 y a «Mandas» (85) hacia el año 3; con una de cada tres propuestas fallada, hacia el 3,5. El prestigio (40 + unos 20 al año de resultados, menos lo que gasta en mandar) pasa de 40 (`imponer_min` 20) a la vez. El jugador que no hace nada se queda en 40–60, «Te escuchan»; el que insiste sin acertar baja a «Te oyen» y despierta la voz rival.

**P1901 · Criterios (`galsim_prestige_criteria --resultados`; rehacer PA2, PA3, R9a, R9d y MT2 con P1896–P1899):**

| Id | Qué | Cumple |
|---|---|---|
| RS1 | Pasivo (solo `seguir`), 20 × 10 años: prestigio; confianza media de cada casa en los años 5–10; rango | ≤ 40 siempre; 35–60; nunca «Te siguen» (0 casos) |
| RS2 | Buen jugador (el de R9a: elige y trabaja la meta, propone la 106 cada verano, presta en el año malo, ofrece mejoras, media; insiste solo con 106 y obra): «Mandas» con prestigio ≥ `imponer_min` | entre el año 2 y el 4 en ≥ 14 de 20; antes del año 2 en ≤ 2 de 20 |
| RS3 | El que insiste siempre y propone al azar, 20 × 5 años | «Mandas» en 0 de 20; voz rival en ≥ 50 % |
| RS4 | Insistidas que salen bien: las casas del no, al cierre siguiente, frente a antes de insistir; insistidas que salen mal | ≥ +1 en ≥ 90 %; por debajo en el 100 % |
| RS5 | Buen jugador: parte de la subida bruta de confianza que viene de resultados (P1898) frente a la vuelta al medio | ≥ 70 %; la vuelta ≤ 15 % |
| RS6 | R9a con el techo 40 | 3–5 mandatos al año (antes 5–8, P1325) |

### 10.4 · 75 a: prestar a cualquier casa (P1902–P1904)

Cambia la decisión 34 a. Todo lo de E2c (`economia.md` §16.4, `food_lending.cpp`) sigue; cambia esto:

**P1902 · Un grado más: «sin lazo».** Una casa del castro sin parentesco hasta 4 (`parentesco_lazo2`) ni préstamo devuelto en `lazo_ayuda_anios` es de **grado 3**:
- dice sí con `si_sin_lazo` **0,3** (0,2–0,4; grado 1 0,9 y grado 2 0,6 igual), × 1,3 si su carácter es de dar y × 0,7 si es de guardar (el signo de `generosity_of`, como el trueque); `si_con_deuda_vencida` igual;
- presta menos de una vez: `prestamo_semanas_sin_lazo` **2** (1–3; los parientes, 4);
- se le pide **después** de los parientes: en `lend_week`, primero grado 1, luego 2, luego 3, con el mismo `pedir_casas` (2) y la misma espera (`espera_pedir_dias` 28);
- la 900 del jugador vale para cualquier casa: el sí es `yes_chance` de esa casa × `si_sin_lazo` / `si_grado2` (P1068 sin cambio de fórmula), con el «no» seguro en gris si la casa queda en rojo;
- un préstamo devuelto deja lazo de grado 2 durante `lazo_ayuda_anios` (ya es así): **prestar hace parientes de hecho**, que es la base para que el castro nuevo se trabe.

**P1903 · Lo que no se devuelve sin lazo acaba en pleito.**
- Vencido el plazo (`plazo_dias` 365), la deuda abre, como hoy (P1073), un conflicto de causa «trabajo»; **sin lazo, el peso sube 1** (2, o 3 por encima de `deuda_conflicto_dias`), porque no hay familia que lo ablande.
- **Sin lazo no hay perdón a los 2 años** (`perdon_anios`): la deuda sigue hasta que se pague, se perdone (902) o se cierre el pleito (dejarlo, mediar, zanjar, §3). Así se hace el pleito que se puede mediar.
- La línea del parte lo dice: «Los de Clutamus reclaman a los de Burnus el grano que les prestaron en invierno: no son parientes».

**P1904 · Criterios (`galsim_economy_criteria --e2 --sin-lazo`, 100 × 10 años, todo encendido):**

| Id | Qué | Cumple |
|---|---|---|
| LS1 | Peticiones a casas sin lazo que reciben sí, años 1–3 | 20–40 % |
| LS2 | Casas en rojo que reciben algo en los años 1–3, frente a hoy (solo parientes) | más que hoy (se enseña la cifra) |
| LS3 | Deudas sin lazo vencidas y sin pagar que abren pleito (con conflictos) | ≥ 90 % |
| LS4 | Pleitos por deuda al año por castro | ≤ 1 de media (si no, `si_sin_lazo` baja) |
| LS5 | PE13 y E-M4a siguen cumpliendo | sí |

### 10.5 · Provisionales de 0105 (P1890–P1906; sin medir)

| N.º | Qué |
|---|---|
| P1890 | El frío y el mal dormir que enferman y matan: siete multiplicadores |
| P1891 | La costumbre de la leña no se toca; la palanca, `lena_aviso_dias` |
| P1892 | Criterios FR1–FR6 |
| P1893 | La dificultad del mundo, al empezar; «Sin ayudas» pasa a las ayudas |
| P1894 | Qué mueve cada nivel, con el tope de Iria |
| P1895 | Criterios DF1–DF3 |
| P1896 | La confianza no sube sola y vuelve despacio al medio |
| P1897 | El prestigio pasivo: 1 por casa y techo 40 |
| P1898 | Lo que sube cuando sale bien algo tuyo |
| P1899 | Tenías razón, y fallar |
| P1900 | `imponer` en 2–4 años: los umbrales se quedan |
| P1901 | Criterios RS1–RS6 |
| P1902 | Prestar sin lazo: grado 3 |
| P1903 | La deuda sin lazo acaba en pleito |
| P1904 | Criterios LS1–LS5 |
| P1905 | Al principio, una de cada tres ofertas acaba en «no» (Uxía; `prosperar.md` §5.1) |
| P1906 | Prosperar crece en el tercio alto de PE8 (Iria; `prosperar.md` §4.2) |
