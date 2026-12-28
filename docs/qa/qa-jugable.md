# QA · ¿Se puede jugar? Cada acción, con su resultado

_Uxía (QA), 28-12-2026, rama `claude/uxia-jugable`, sobre `claude/vigilant-euler-9wrezh` (10777bf). Encargo de Breogán tras lo que dijo el director: «no se puede hacer nada como tal, el ecosistema no se sincroniza, no hay acciones»._

## Cómo lo he medido

He jugado `galsim_texto` (debug, `build/uxia-jugable`) como una jugadora que quiere conseguir cosas. Para no fiarme de las frases, cada acción va **contra un control**: la misma semilla, las mismas órdenes de avance y la acción como única diferencia. Comparo las cifras del parte día a día (gente, comida, leña, prestigio, confianza) y las Novedades que cambian.

- **Semilla 23** para casi todo: un año y dos meses con `dia 10` ×45. El control no da ninguna orden.
- **Partidas largas sin jugar** con las semillas 23, 42 y 7: `seguir` ×60, unos 11–12 años.
- **Una vida**, semilla 23, Clutosus: cuatro semanas respondiendo siempre «sí» y otras cuatro respondiendo siempre «no».
- Los guiones y los ayudantes están en `docs/qa/qa-jugable/`:
  - `ab.sh` corre una partida contra el control;
  - `met.py` compara dos partidas;
  - `vida.py` conduce Una vida;
  - cada `<caso>.txt` es un guion que se repite tal cual con `galsim_texto --seed 23 --guion <caso>.txt < /dev/null`.

Clave de la última columna:
- **Sí**: mueve otros sistemas.
- **Poco**: solo cambia su propia cifra.
- **No**: no cambia nada.
- **Roto**: se puede hacer, pero no pasa lo que promete.

## Tabla de acciones

| # | Acción | ¿Se pudo? | Resultado | ¿Cuándo se ve? | ¿Mueve algo? |
|---|---|---|---|---|---|
| 1 | Tarjeta de las cabañas: «2» y elegir sitio casa por casa | Sí | Cada casa va al sitio elegido; las demás, al mejor libre | Al día siguiente, en Novedades | Poco (no he medido la leña ni el agua del sitio) |
| 2 | `zona leña monte` | Sí | La leñera, el 1-XI, a 78 días en vez de 35 (control); desaparece «falta leña» | Desde el verano | Sí (permite cumplir la meta de leña) |
| 3 | `zona sugerir` | Sí | La leñera a 130–170 días; caza y pesca; comida «sobra» en primavera | Semanas | Sí |
| 4 | `meta 1` (techo) | Sí | Se cumple sola: +6 de prestigio y +3 de confianza **sin hacer nada** | 1-XI | Poco (premio regalado) |
| 5 | `meta 2` (leña) + una zona de leña | Sí | Cumplida, +6 y +3; sin la zona, no se cumple (35 de 120) | 1-XI | Sí: el mejor bucle del juego |
| 6 | `proponer techo c` | Sí | Sin insistir, **se aplaza** | Día 1 | No |
| 6b | `proponer techo c insistir` | Sí | Sale. Las cabañas se paran en la siega, una casa vuelve a dormir a Alto do Castro, la concordia pasa a mala y el prestigio baja a 42 (frente a 60) | Semanas | Sí, pero solo se ve lo malo: no sale más comida del campo |
| 7 | `proponer racion b` / `racion c` | Sí | Sale rebajada; la palabra de la comida cambia unos días; nada más | Semanas | Poco |
| 8 | `proponer siembra_primavera b` | Sí | Ningún cambio visible en un año | Nunca | No |
| 8b | `siembra_primavera c insistir` (más habas) | Sí | Dos casas racionan; −3 de confianza | Semanas | Poco |
| 9 | `proponer yunta a` | Sí, y sale | «Esta versión todavía no la aplica» | Nunca | **Roto**: la tarjeta promete «más campo labrado» |
| 10 | `proponer guardar c insistir` (reserva) | Sí | Cinco casas pasan a «justas» por lo que apartan; abre la puerta a `abrir-reserva` | Tras la siega | Sí |
| 11 | `abrir-reserva viriatus` | Sí (solo con la reserva del n.º 10) | 100 kg; la casa pasa de «se acaba en mayo» a «en junio»; −5 de prestigio | Al día siguiente | Sí |
| 12 | `prestar <casa> <casa>` | **Casi nunca** | «No son parientes»: 56 de 56 pares en la semilla 23, 70 de 72 en la 42, 72 de 72 en la 9, 40 de 42 en la 5 | — | **Falta acción** |
| 13 | `perdonar` / `deudas` | No (sin préstamos no hay deudas) | — | — | Falta acción |
| 14 | `cambiar apana vecius vaca por 100 escanda` | Sí, se da la orden | «Hablaron de un trato y no se pusieron de acuerdo», sin porqué. La casa que pasa apuros (Viriatus) no tiene nada «de sobra» que cambiar | Al día siguiente | No |
| 15 | `proponer para_fuera a meira 2 ovejas` | Sin insistir, se aplaza; con insistir, sale | «Para el regalo a los de abajo (Meira) han puesto: .» (lista vacía); en la matanza hay una oveja menos | 23-IX | **Roto** (texto vacío) |
| 16 | `proponer para_fuera b meira insistir` (convite) | Sí | Vienen unos veinte; «les costará más robaros»; se habla de bodas | Al día siguiente | Sí (lo de después no lo he medido) |
| 17 | `postura atentos` | Sí | Evita el robo del 1-XI (los oyen). La confianza cae de 54 a 32 | Meses | Sí; el coste se come el resto |
| 18 | Robo: `perseguir ya`, `juntar 6` o `dejar` | Sí | «ya»: herida honda e infectada en Nicer y la vaca vuelve. «juntar»: llegan tarde y la vaca vuelve. «dejar»: la vaca vuelve igual | 10 días | Sí, pero «dejar» gana siempre en este caso |
| 19 | `encargo Nicer cazar collado 10` | Sí | Vuelve a los 9 días con «un día de comida de una casa». El texto dice «en el monte», no «en el collado» | 9 días | Poco |
| 20 | `encargo Nicer pescar pozo 10` | Sí | «Menos de un día de comida de una casa» | 9 días | Poco |
| 21 | Siete `encargo … piedra barrero 5` | Sí (cuatro dicen «no») | 218 cargas. Las cabañas acaban **igual o 2 días más tarde** que sin ir | 6 días | **Roto**: `obras` decía «falta barro (unas 170 cargas)» |
| 22 | `zona piedra barrero` | Sí | «Ya sobra piedra» en agosto; las cabañas, iguales | Meses | No |
| 23 | `mandar Cilenus` tras su «no» | Sí | Va; −10 de prestigio; su casa te escucha menos | Al día siguiente | Sí (aunque lo que trae no sirve, n.º 21) |
| 24 | `imponer <n.º>` | **No** | Pide «Mandas» (confianza 85). En 12 años sin jugar, la confianza no pasa de 60; con las metas, +3 al año | — | Falta acción |
| 25 | `prioridad 7 urgente` | Sí | La cabaña de Reburrus, bajo techo 10 días antes (4-V frente a 14-V) | Semanas | Sí |
| 26 | `dirige 7 Nicer` | Dice «Hecho» | Al día siguiente: «rechazada; eso no se puede proponer así» | Al día siguiente | **Incoherente** |
| 27 | `pausar 6` | Sí | La cabaña se retrasa; −2 de prestigio | Semanas | Sí |
| 28 | `sugerir-obra Nicer abrigo` | Sí | Se levanta el abrigo y la casa duerme en él | Semanas | Sí |
| 29 | `proponer obra a2 insistir` (dos tramos de parapeto) | Sí, y sale | −3 a −6 de confianza en cada casa. **Ninguna obra**: «Esta versión todavía no la aplica» | Nunca | **Roto** (también las fosas y el cercado) |
| 30 | `proponer roturar a insistir` | Sí | No sale; y aunque saliera, no se aplica (`carried_out_by`) | — | Roto |
| 31 | `proponer banquete a` | Sí, sale rebajada | «Cada casa pone su parte»; nada más visible | Ese día | No |
| 32 | `proponer ganado_invierno a` / `c` | Sí | La matanza cambia (5 vacas frente a 3; o 1 frente a 3); los rebaños, «pocos» o «sobran» | 15-X | Sí |
| 33 | `proponer siembra_invierno a` | Sí | Ahora hay más comida (2700 kg frente a 2400); lo que pierde la siega siguiente no lo he medido | Semanas | Sí (a medias) |
| 34 | `proponer bellota b` | Sí | Nada visible de la bellota; solo cambian los tratos | — | No |
| 35 | `quemar braña 3` (orden directa) | **No** | «Eso se lleva a la asamblea», cuando la ayuda dice que la orden quema un trozo | — | **Incoherente** |
| 36 | `proponer quema_compartida a braña 3` | Sí | 1-II: se quema y el trozo «rebrota tierno» | Febrero | **No**: ni el ganado ni la comida cambian en 5 meses |
| 37 | `llevar Nicer` y «hacer construir» en cada franja durante 6 días | Sí | La obra 2 llega al 82 % (75 % en el control) | Al momento (`obra 2`) | Sí |
| 38 | `llevar Nicer` con `no-comer` 4 días | Sí | «Pasas hambre: llevas 4 días…», pero se levanta «descansado» cada mañana | Al día siguiente | **No** (solo texto) |
| 39 | Una vida: responder «sí, os ayudo» 4 semanas | Sí | 20 compromisos cumplidos. Tu cabaña sigue en el 56 % y acabas más cansado. Diciendo siempre «no», tu cabaña llega al 63 %. Ninguna línea de gracias | Noches | Poco, y al revés de lo que se espera |
| 40 | Una vida: `mesa`, `tantear`, `aceptar` | Sí | Trato con Nicer (una vaca por 100 kg de escanda y 30 de mijo); la mesa lo enseña al momento | Al momento | Sí. Detalle: dice «mañana os llevamos» y ya está en la mesa |
| 41 | Tarjetas de la asamblea (`1`, `2`, `porque`) | Sí | Funcionan y llevan la propuesta. Todas dicen «Va justo · sí 0 · no 0 · dudan 8» | — | No informan |

No he vuelto a probar `acusar`, `ver-ganado`, `preguntar`, `ir-a-por`, `papel`, `acoger`, `esfuerzo_siega` ni `pedir`/`devolver` de Una vida. Los robos con su caso funcionaban en la QA 4 y en la 6. `ayuda_siega` (105) está en la misma lista de «no se aplica» que la yunta.

**Recuento:** de 41 acciones, 19 dan un resultado visible que tiene sentido, 6 lo dan pero no mueven nada, 10 no hacen nada o no se pueden hacer y 6 hacen algo distinto de lo que dicen. De las 19 que funcionan, las que mueven más de un sistema son pocas:
- la zona de leña con la meta;
- la reserva con abrir-reserva;
- techo o campo;
- la postura;
- el convite;
- el ganado del invierno;
- llevar.

## El ecosistema roto: lo que de verdad falla

1. **El castro se juega solo, y bien.**
   - En el control, sin una sola orden:
     - las 8 casas están bajo techo el 16 de junio;
     - todas llegan a la siega;
     - el prestigio llega solo a su techo de 60 en seis meses («lo que llega solo ya está en su techo»).
   - En 11–12 años sin jugar:
     - la semilla 23 pasa de 25 a 32 personas y la 7, de 26 a 35;
     - no muere nadie de hambre en ninguna de las tres; en la 7 hay casas que pasan hambre varios inviernos, y al jugador solo le cuesta −2 de prestigio cada vez;
     - la confianza sube sola (+1 por estación).
   - Al jugador no le hace falta hacer nada para que todo vaya bien. Eso es lo que nota el director: no hay riesgo, así que ninguna acción importa.
2. **Jugar castiga y no jugar paga.**
   - Sin «insistir», casi todo se aplaza: techo, regalo, convite y para_fuera.
   - Con «insistir» sale, pero cada casa que no estaba a favor pierde 3–6 de confianza.
   - Mientras tanto, la confianza del jugador pasivo sube sola.
   - El prestigio no sirve para nada salvo `mandar` (10). `imponer` pide 85 de confianza, que no se alcanza.
3. **Lo que el parte dice que falta no es lo que frena.**
   - `obras` dice «falta barro (unas 170 cargas)». Traer 218 cargas no adelanta ninguna cabaña; la zona de piedra tampoco.
   - Lo que frena es la gente que hay en la obra.
   - La jugadora hace lo que le piden y no pasa nada.
4. **Normas que se votan y no existen.** De las propuestas de la asamblea, cuatro salen adelante y no hacen nada:
   - la yunta (103);
   - la ayuda en la siega (105);
   - la obra común (110), es decir, el parapeto, las fosas y el cercado;
   - roturar (111).

   La obra común es la única forma de que el castro construya algo de todos, y la visión pide murallas y fosos. Se paga en confianza y no aparece nada.
5. **La ayuda entre casas no existe al empezar.**
   - Las casas fundadoras casi nunca son parientes, así que `prestar` no se puede usar.
   - La casa que pasa apuros no tiene nada que cambiar.
   - La única salida es haber votado la reserva en verano (n.º 10).
6. **El cuerpo no pasa factura donde se ve.**
   - Cuatro días sin comer y Nicer se levanta «descansado».
   - Con la leñera a 2–6 días no se ve frío en ningún parte del control.
   - Los catarros sí llegan (9–12 por invierno), pero nada le dice al jugador que vienen del frío o de mojarse, así que no puede hacer nada para evitarlos.
7. **El monte se mueve, pero no mueve nada.** La quema cambia la ficha del monte («rebrota tierno»), pero el ganado, la leche y la comida dan lo mismo en los cinco meses siguientes.

## Las 10 peores, por orden

1. **La obra común se vota, cuesta confianza y no se construye** (también la yunta, la ayuda en la siega y roturar). Es falta de acción, y es la que más se nota: el jugador quiere levantar algo del castro y no puede. → @Antía, @Roi
2. **No hay nada en juego.** Sin jugar, todo va bien durante 12 años y el prestigio llega solo a su techo. Es falta de resultado: si nada puede salir mal, nada de lo que haga importa. → @Roi
3. **El material no adelanta la obra, aunque el parte dice que es lo que falta.** Es una incoherencia: la jugadora obedece al juego y el juego no responde. → @Antía (o `obras` dice la causa verdadera, o el barro tiene que pesar)
4. **«Insistir» castiga y no hacer nada premia.** La confianza sube sola y baja al jugar; `imponer` no se alcanza. Es una incoherencia de incentivos. → @Roi
5. **El sondeo y la tarjeta dicen «Va justo · dudan 8» para todo.** No se puede prever nada, y sin insistir casi todo se aplaza. Es falta de información. → @Roi, @Antía
6. **`prestar` está muerto al empezar** (sin parientes) y la casa en apuros no tiene salida salvo la reserva. Es falta de acción. → @Roi
7. **El hambre, el frío y la leña no tienen consecuencias que se vean**, y los catarros llegan sin causa dicha. Es el «no se sincroniza» del director. → @Antía (texto), @Roi (dureza)
8. **Dos textos que mienten.**
   - El regalo dice «han puesto: .», con la lista vacía.
   - La tarjeta de Ganado de `despensa` dice siempre «18 vacas · 36 ovejas · 24 cabras · 12 cerdos», en las semillas 23 y 42 y en los días 1 y 101. `ganado` da 19·36·22·14 o 19·35·22·11.

   Es una incoherencia. → @Antía
9. **Órdenes que dicen «Hecho» y luego no.**
   - `dirige 7 Nicer` se rechaza al día siguiente con «eso no se puede proponer así».
   - `quemar braña 3` responde «Eso se lleva a la asamblea», contra lo que dice la ayuda.
   - La tarjeta de la yunta promete «más campo labrado».

   Es una incoherencia. → @Antía
10. **Las recompensas no compensan.**
    - Diez días cazando dan un día de comida.
    - Ayudar en Una vida retrasa tu cabaña y nadie lo agradece.
    - La meta del techo se cumple sola.

    Es falta de resultado. → @Roi

## Opinión de jugadora

**¿Hay un juego ahí?** Hay un mundo, y bastante bueno: la gente trabaja, enferma, discute por la linde, roba vacas y las devuelve. Lo que todavía no hay es un juego. Un juego necesita tres cosas, y aquí falla la primera:
1. Algo que puede salir mal si no haces nada.
2. Acciones que lo eviten y que se noten.
3. Un coste por elegirlas.

Con la semilla 23, el castro está mejor si no lo toco: cada vez que propongo algo con fuerza, pierdo confianza o retraso las cabañas. Hay tres bucles que ya funcionan de principio a fin, y son la prueba de que el núcleo sabe hacerlo:
- la meta de leña con su zona;
- la reserva en verano para abrirla en invierno;
- la postura ante los robos.

**Qué falta para que lo haya, en este orden:**
1. **Presión.** Años malos que de verdad maten si no se prepara la comida, y frío que enferme cuando la leñera está baja. La consecuencia tiene que decirse en el parte, con su causa.
2. **Que las órdenes grandes existan.** La obra común (parapeto, fosas y cercado) con su obra y sus jornadas, y roturar. Si no, que no se ofrezcan.
3. **Que el parte diga la verdad sobre lo que frena** (gente, material o estación) y que, al resolverlo, se note.
4. **Que jugar bien suba la confianza más que no jugar:**
   - quitar la subida pasiva o ponerle un techo bajo;
   - que una propuesta que sale bien devuelva lo que costó insistir;
   - que el prestigio compre algo antes de «Mandas».
5. **Un sondeo que diga algo:** quién está a favor o en contra y por qué, en lugar de «dudan 8» en todas.

Hasta que no esté el punto 1, añadir acciones no va a cambiar la sensación del director. Lo primero que se juega es el peligro, y ahora mismo no lo hay.
