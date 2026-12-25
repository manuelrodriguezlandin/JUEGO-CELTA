# QA 5 · El duelo y «ir a por el ganado» a su castro (Uxía, 26-12-2026)

Jugado como el director, en `galsim_texto` (rama `claude/vigilant-euler-9wrezh` sobre main), sin tocar código. Guiones en esta carpeta, fuera de ctest:

- `qa5-duelo-comun.txt`: `galsim_texto --seed 42 --guion docs/qa/qa5-duelo-comun.txt` (El común; muere Reburra, la niña de 8 semanas de la casa de Vecius, el 12 de junio).
- `qa5-duelo-vida.txt`: `galsim_texto --seed 42 --modo vida --guion docs/qa/qa5-duelo-vida.txt` (Una vida con Albura, la madre).
- `qa5-su-castro-cede.txt`: `galsim_texto --seed 32 --pruebas --sin-trueque --guion docs/qa/qa5-su-castro-cede.txt` (vamos a su castro, hay golpes, vuelve la vaca y muere uno de los nuestros).
- Además, los casos `se_ve/robo_ir_a_por`, `_va`, `_golpes`, `_cede`, `_mas` y `_vida` con sus opciones.

**Lo que funciona:** el duelo se ve en el parte, en `gente` y en la agenda. Dura lo que debe (13–15 de junio, y el 16 vuelven al trabajo, con «ya no: Duelo» en «Hoy en Castrolandín»). La gente ante la puerta sale en la agenda: «Reunirse (ante la casa de Vecius)». El «no» seguro del encargo se entiende: «Ya sabes lo que dirá: «Estamos de duelo». Se lo pides igual.». En «ir a por el ganado», la frase al dar la orden avisa bien del riesgo («Entrar en su tierra lo tomarán como un ataque…»). «Ellos son más, y defienden su casa.» coincide con el «no» de la casa («Son más que nosotros, y en su casa.»), y `robos` / `ayuda robos` explican bien los dos caminos.

## Fallos (algo roto o incoherente)

**F1 · El duelo: la madre no va al rito y sigue hilando durante el duelo** (Antía, con Roi). Para verlo: `qa5-duelo-comun.txt`, `agenda` del 13 de junio.
- «Albura, mujer de 33, Castrolandín: Moler (Casa) | Duelo (Casa) | Cuidar (Casa) + Hilar y tejer». Por la mañana del rito salen «Duelo (Fuera)» el padre y Camala, de 13 años, y la madre de la niña muerta se queda moliendo. Moler es una tarea fija, pero §3.6 ter y la escena M3 de `demo-unreal.md` §17 dicen «los de la casa con edad de trabajo salen juntos».
- Además hila los tres días («Cuidar (Casa) + Hilar y tejer», también el 14 y el 15), y hilar es de las tareas que el duelo para. En la velada del primer día hila mientras los vecinos están ante su puerta.

**F2 · Una vida: el duelo casi no se nota en la casa del muerto** (Antía y Roi; las frases, Iria). Para verlo: `qa5-duelo-vida.txt`.
- El 12 de junio por la mañana, la niña ya no está en la lista de la madre («Estás en casa, sin nadie de los tuyos. Haces: cuidar…»). El día antes salía «Reburra [153] (en tus brazos)». No hay ningún aviso de que estuviera enferma (murió «de unas fiebres»). La madre se entera por la noche: «Ha muerto Reburra [153], tu pequeña.».
- El 13 por la mañana, «Haces: moler. Se espera de ti: moler.», sin una palabra del rito ni del duelo. `casa` tampoco lo dice («Tu casa es la de Vecius. Duerme en su cabaña a medias…»). El primer aviso es por la noche: «En tu casa guardáis duelo.».
- En la velada del 13, con nueve vecinos ante la puerta, se corta el tiempo para que su hija Camala le cuente un chisme de obra: «Hoy me han contado que… en la casa de Reburrus han acabado las varas; ahora van con las paredes.», con la respuesta «Mañana iré a echarles una mano (dejarás la molienda)». La noche después de morir su hija, desentona mucho. En la casa en duelo, las charlas de chisme y de obra deberían callar.
- La lista de la velada («Reburrus [7] (Reunirse), Alluquius [18] (Reunirse)…») no dice que han venido por la niña.

**F3 · Muere uno de los nuestros por ir a su castro y `robos` no lo cuenta** (Antía). Para verlo: `qa5-su-castro-cede.txt`. Cloutius vuelve con «una herida honda» y el 25 de marzo «murió de la herida que le hicieron anteayer». En `robos`, el caso sigue diciendo «acabó: fueron a buscarla a su castro, y los de abajo devolvieron la vaca», lo mismo que cuando la devolvieron sin golpes (`se_ve/robo_ir_a_por_va`). Lo acabado debería distinguir «a golpes» y «con un muerto».

**F4 · ¿Quién reclama la vida de Cloutius?** (Antía; lo de los parientes, Iria). Misma partida, 25 de marzo: «La casa de Nicer reclama a los de abajo por la vida de Cloutius.» y, en el mismo parte, «Cloutius [25] no deja parientes aquí: el castro da lo que no se lleva … a la casa de Viriatus [6]». En `gente` no se ve que Nicer [66] sea pariente suyo. O la reclamación usa otra regla de parentesco que la herencia, o se elige mal la casa. Para quien juega, las dos frases se contradicen.

**F5 · Alguien pide ir con una partida que nunca sale** (Antía). En la misma partida, en el parte del 21 de marzo, antes de la parada: «Comea pidió ir con los que salían, y Reburrus dijo que sí. La gente lo comenta.». Después elijo «perseguir dejar» («Nadie saldrá tras ellos»). La línea cuenta como hecho una salida que el jugador todavía puede cancelar.

## Cosas que se entienden mal

**E1 · El parte no dice por quién es el duelo ni cuánto dura.** «la casa de Vecius guarda duelo.» sale el 13. La muerte salió el día antes y en otro bloque («muere Reburra [153], a las 8 semanas de nacer…»), así que hay que juntar las dos cosas de memoria. Propuesta para Iria y Antía: «la casa de Vecius guarda duelo por Reburra (tres días)». Tampoco hay línea cuando acaba: solo «ya no: Duelo» en «Hoy en Castrolandín».

**E2 · «Duelo (Fuera)» no se entiende.** Sin leer el diseño no se sabe qué es «Fuera». Iria pide no decir dónde, pero algo como «Duelo (fuera del castro)» ya lo aclara sin afirmar ningún rito.

**E3 · La ficha de la casa no dice «de duelo».** `despensa Vecius` el 13 de junio («CASA DE VECIUS · 4 personas · confía en ti: bastante…») no lo menciona. Solo sale en `gente`. `demo-unreal.md` §17 (M4) y `tecnico.md` dicen «en la ficha de la casa». Si la ficha es la línea de `gente`, está bien, pero quien juega abrirá la despensa de la casa. `hoy` dice «Velada: Reunirse 9» sin decir dónde.

**E4 · «la casa … con su gente», pero va medio castro.** Con semilla 32, la casa de Reburrus es de una sola persona y la orden dice «que vaya con su gente al castro de los de abajo». El parte dice «Reburrus fue con otros siete». Nunca se dice quiénes, y las heridas son de otras casas (Medamus, Caturo, Cloutius). Luego «Las demás casas se fían algo menos de ti» tiene sentido, pero nada avisó de que irían ellos. Propuesta: al dar la orden, «irán unos ocho: …» y, en el parte, los nombres.

**E5 · «Eso no lo van a olvidar.» no tiene consecuencia visible.** Sale en todos los desenlaces y en la orden («no lo olvidarán»). En `--pruebas` se ve el recelo de los de abajo pasar de 0 a 80, pero sin `--pruebas` el jugador no ve nada. En `postura` sigue «Tranquilos». Si el recelo pesa (más robos, venganza), conviene que lo diga algún sitio que el jugador mire, por ejemplo una línea de `robos` sobre el vecino.

**E6 · El intento que sale mal se queda sin resultado.** Con `se_ve/robo_ir_a_por_golpes` (semilla 10): «Los recibieron a golpes y tuvieron que volverse sin nada.», sin ningún herido y sin cambio de confianza. En `robos` queda «El 23 de marzo fueron a buscarla a su castro: no lo olvidan.», sin decir que salió mal ni que ya no se puede repetir. «A golpes» y nadie herido extraña. Y que la casa robada no se fíe menos tras mandarla a fracasar, también.

**E7 · Las condiciones cambian entre modos.** En El común se puede ir con el robo sabido solo por las huellas (`se_ve/robo_ir_a_por_va`). En Una vida, el texto dice que la casa «va si es audaz y han visto la res». Si es la regla de cuando la casa va sola, la frase debería dejarlo claro («cuando la casa decide sola…»).

## Ideas

- **Sonido (mío, para U5):** la velada del primer día de duelo ya tiene todo lo que necesito (la casa, quién está ante la puerta), y sin chismes encaja con «voces bajas» de `sonido.md` §15.7. Si se arregla F2, el texto y el sonido dirán lo mismo.
- En Una vida, la mañana del rito podría abrir con una línea del alba («Hoy los tuyos salen fuera del castro con la primera luz.») y dejar elegir entre ir con ellos o moler.
- En `robos`, a cada caso acabado con heridos o muertos, añadir «(volvieron N heridos; murió X)».
- El aviso de muerte de un lactante, mejor sin el número cuando es tu propia hija: «Ha muerto Reburra, tu pequeña.». El número solo distingue si hay otra Reburra en el castro, y la madre no lo necesita.
