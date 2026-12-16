# Llevar a una persona · Documento de diseño de la primera persona

_Estado: **borrador de Roi (jugabilidad), 16-12-2026**. Lo pidió el director en [0023](../decisiones/0023-instrucciones-del-director-16-12.md) §4: que se empiece a desarrollar la opción de jugar en primera persona. En la nube no hay Unreal, así que se empieza por el diseño y por la versión en texto._

_Puesta al día del 16-12 (Roi): el director respondió las tres preguntas de rumbo de §14 en [0025](../decisiones/0025-primera-persona-respuestas.md) (10a con personaje propio personalizable, 11 mezcla de gesto y destreza, 12a con diálogo de opciones más adelante) y añadió que en primera persona no se manda en la construcción ([0024](../decisiones/0024-construccion-nombre-y-orden-de-fases.md) §1, añadido 3). Cambian §2, §3, §8, §9, §11–§15 y se añade §9 bis (construir: favores, deudas y reciprocidad). Provisionales nuevas P67 (reciprocidad) y P69–P71; ajustadas P47, P48 y P54._

_Cómo leerlo:_
- **Decidido:** lo que ya aprobó el director, con su decisión (visión, 0004, 0014, 0015, 0018, 0023).
- **(provisional, P45–P56, P67 y P69–P71):** detalle que el estudio aplica con su recomendación sin esperar al director (0020 §2). Cada uno tiene su fila en [`../decisiones/provisionales.md`](../decisiones/provisionales.md) y se enseña en la demo.
- **Propuesta:** regla de Roi que concreta lo decidido.
- **Preguntas de rumbo:** las tres de §14, respondidas en 0025.

---

## 0. En una frase

En cualquier momento, el jugador baja del organizador a los ojos de una persona del castro y vive su día: trabaja con sus manos, habla con los suyos y decide lo que haría ella. El mundo sigue igual, y la persona sigue siendo ella, con su cuerpo, su habilidad y su gente. Lo que hace cuenta en la simulación como lo que haría cualquiera.

## 1. Objetivo y sensación de juego

**Lo decidido en que se apoya:**
- **Visión:** «el jugador empieza dirigiendo un grupo y puede alternar en cualquier momento entre organizador externo y una persona concreta del mundo».
- **0014 §2:** más adelante, el personaje propio, en primera o tercera persona, además de la vista de gestor. Gráficos al nivel de *Kingdom Come: Deliverance* y un mundo en el que «nada está por estar».
- **0023 §3 y §4:** el objetivo visual final es *Kingdom Come: Deliverance II*, y la primera persona se empieza ya.
- **`personas.md` §12:** la persona que lleva el jugador sigue sujeta a las mismas reglas que el resto.
- **0018 §10:** el organizador influye, no decreta.

**Para qué sirve en el juego.** No es un modo de paseo. Tiene tres funciones que el organizador no tiene:
1. **Saber de primera mano.** El organizador ve horquillas («unas 11–13 semanas»). La persona ve la cara de sus hijos, el grano que queda en su casa y lo que le cuentan. Sabe más de lo suyo y nada de lo que no ha visto ni le han contado (0009; `personas.md` §11).
2. **Influir de otra manera.** No con la voz del organizador, sino con lo que puede esa persona: su trabajo, su ejemplo, su peso en su casa y en la asamblea, y lo que consiga hablando.
3. **Disfrutar la vida diaria bien hecha.** Moler al amanecer, la lluvia en la paja, la siega con los vecinos. Es el pilar de las personas vivas (0004 §1), visto de cerca.

**Sensación que buscamos:**
- **Ser uno más.** Tu cuerpo pesa y tu habilidad es la suya. Los demás te tratan según quién eres: hija de, viuda de, el que debe dos jornadas. Sin superpoderes.
- **Vivir, no administrar.** Sin barras ni minimapa: se entiende mirando y escuchando.
- **Sin trámite.** Lo repetitivo se deja en manos de la persona («seguir con la tarea») y el tiempo corre deprisa hasta que pase algo.
- **Las dos vistas se necesitan.** Lo que descubres abajo te sirve arriba, y al revés.

**Referencias de mecánica** (sin copiar contenido):
- ***Kingdom Come: Deliverance II*:** primera persona inmersiva y un modo difícil con la interfaz reducida al mínimo y una brújula sin marcadores ([itc.ua, 2025](https://itc.ua/en/news/kingdom-come-deliverance-2-will-get-a-hardcore-mode-without-interface-compass-and-autosave)). La escala de tiempo del primer juego ronda las 15 horas de juego por hora real, según un foro de jugadores, no una fuente oficial: [SIN VERIFICAR] ([foro de KCD](https://forum.kingdomcomerpg.com/t/console-command-to-adjust-time-passage/62974/2)).
- ***Manor Lords*:** el «modo visita» deja pasear con el señor en tercera persona, pero sin interactuar ([Destructoid](https://www.destructoid.com/how-to-walk-around-your-town-in-third-person-in-manor-lords/); [Escapist](https://www.escapistmagazine.com/how-to-enter-third-person-in-manor-lords-using-visit-mode/)). Nosotros queremos lo contrario: que bajar sirva para algo.
- ***Mount & Blade*:** mapa de estrategia y escenas a pie, con primera y tercera persona ([blog de TaleWorlds](https://taleworlds.com/en/Games/Bannerlord/Blog/67)).
- ***RimWorld* y *Crusader Kings*:** interacciones sociales calculadas por la simulación, no escritas a mano. Es el modelo de nuestra conversación (§8).
- ***Dwarf Fortress*:** su modo aventura usa el mismo mundo que la fortaleza. Es lo que queremos: una sola simulación con dos maneras de jugarla.

## 2. Qué hace el jugador cuando lleva a una persona

| Verbo | Qué es | v0 en texto | v0 en Unreal | Más adelante |
|---|---|---|---|---|
| **Moverse** | Andar, correr (cansa), cargar (más peso, más lento) | Ir a uno de los 7 lugares de P38 | Andar y correr por Castrolandín y su entorno | Caminos, otros castros, el monte lejano |
| **Mirar** | Ver quién es quién y cómo está, si la persona lo conoce | Lo que hay en su lugar, en 2–3 líneas | Sí | — |
| **Trabajar** | Cualquiera de las 12 actividades de P38 que la persona pueda hacer, con lo que tenga a mano | Seguir la agenda o cambiar de actividad | 3 tareas a mano: moler, leña y segar | Las 12, oficios y herramientas con desgaste |
| **Hablar** | Conversación por temas (§8) | 4 temas | 2 temas | Todos, con voces |
| **Cuidar** | Hijos, enfermos y mayores; dar de comer | Como actividad (`cuidar`) | — | Gestos propios |
| **Tratar con animales** | Arrear, ordeñar, dar de comer, encerrar, atar | Como actividad (`pastorear`) | Arrear | Todo; la caza con la fase de caza (0017) |
| **Llevar y dar cosas** | Herramientas, comida, leña, agua | — | Coger y dejar la herramienta | Lo que cabe en las manos, un cesto, un saco o a la espalda |
| **Ir a la asamblea** | Hablar y votar con su voz (§10) | Sí, si es cabeza de casa | — | Sí |
| **Comer, descansar y dormir** | Sus necesidades corren igual que las de los demás | Sí | Sí | — |

**Lo que no hace:**
- **Mandar a otros:** pide y propone, y le dicen que sí o que no (0018 §10, 0025 §3).
- **Decidir obras:** no tiene la herramienta de construcción del organizador; para lo suyo pide ayuda, ofrece algo a cambio o le ayuda su familia (0024 §1, añadido 3; §9 bis).
- **Saber lo que la persona no sabe:** ni cifras de otras casas, ni el tiempo que hará.
- **Hacer lo que su cuerpo no puede:** una embarazada en el último tramo no ara, y un viejo no carga lo que un mozo (0015 §5 y §7).

## 3. Entrar y salir

**Quién se puede llevar (decidido, 0025 §1; detalle provisional, P47):** cualquier persona viva del castro del jugador desde los 12 años, cuando ya trabaja (`trabajo-tiempos-y-rendimientos.md` §8.2), en cualquier momento. Los niños pequeños, los bebés y la gente de otros castros, más adelante.

**El personaje propio (decidido, 0025 §1; límites provisionales, P69):**
- Al empezar, el jugador elige a una persona del grupo fundador como «la suya». Vive con las mismas reglas que las demás: no es más fuerte, no sabe más y no se libra de enfermar.
- **Qué se personaliza, dentro de lo plausible para la época y la zona:**
  - **nombre:** de la lista documentada de `data/nombres.json` para su sexo y época (los reconstruidos, marcados), o el que ya tiene;
  - **aspecto:** cara, pelo, ojos y complexión dentro de los rangos de la biblia visual (Iria y Xoán; 0014 §4); peinado, adornos y ropa de diario de lo documentado;
  - **rasgos:** hasta 2 rasgos de personalidad, de los del sistema de personas (`personas.md`), a cambio de que el resto los sortee la partida;
  - **un oficio en el que destaca**, de los del prototipo (P33), con la maestría que corresponda a su edad.
- **Qué no se elige:** el sexo y la edad son los de la persona elegida (se elige a otra si se quiere otra cosa), el parentesco, la salud, la fuerza y la posición de su casa. Es una persona del grupo, no una creada aparte, para que su familia y su historia sean reales.
- **Si muere:** el jugador sigue con un hijo o una hija vivos (que pasa a ser «la suya», sin volver a personalizar salvo el aspecto que aún pueda cambiar, como el peinado) o como organizador.

**Entrar (provisional, P48):**
- desde el organizador: se elige a la persona en la vista o en su ficha, o desde un suceso de la crónica, y se pulsa «Llevar a Boutia»;
- la cámara baja en un vuelo continuo de 2–3 segundos, que se puede saltar, hasta sus ojos, donde esté y haciendo lo que hacía;
- de una persona a otra se pasa por su ficha, sin subir al organizador: dos pasos, para que no sea un zapping.

**Salir:**
- con una tecla, la cámara sube al organizador;
- la persona sigue su agenda desde donde está; si estaba a media tarea, la termina sola.

**Si la persona muere mientras la llevas:** fundido a negro, su línea en la crónica y vuelta al organizador. Si era «la suya», se ofrece seguir con un hijo o una hija (0025 §1). No hay fin de partida: el castro sigue (0008 §3).

## 4. La agenda mientras la llevas

**La regla clave (propuesta, P49):** el núcleo sigue calculando la agenda de la persona (P38) como si nadie la llevara. Mientras la llevas, la agenda pasa a ser **«lo que se espera de ti»**: tu casa contaba contigo para esa franja.

- **Hacer lo esperado:**
  - a mano: el gesto de la tarea, unos minutos;
  - o con «seguir con la tarea»: la persona trabaja sola y el tiempo corre deprisa hasta el final de la franja o hasta que pase algo (alguien te habla, llueve, llaman a la asamblea).
- **Hacer otra cosa:**
  - si es trabajo útil, cuenta como tal, pero la tarea que tenía asignada se queda sin hacer;
  - un margen de **1 hora al día** no cuesta nada: la gente también se para a hablar (equilibrio);
  - más allá, la casa pierde esas horas;
  - si se repite (3 días de cada 7), baja la opinión de los suyos («se escaquea»), igual que con cualquier persona que no cumple (0018 §5).
  - Al día siguiente, la casa reparte el trabajo contando con lo que ha pasado (Chayanov, 0015 §8).
- **El cuerpo no espera:**
  - el hambre, el cansancio y el frío corren como en cualquiera;
  - comer y dormir son automáticos si la persona está en casa en la velada y por la noche; si no está, no come con los suyos o duerme mal (provisional, P51);
  - por la noche, «dormir» salta hasta el alba, como en *Kingdom Come*.
- **Por qué así:**
  - el jugador no estropea la simulación;
  - sus desvíos tienen un coste comprensible y humano;
  - si la persona sigue su agenda, llevarla no cambia nada. Esto se puede comprobar con una prueba automática (§12).

## 5. El tiempo en modo persona

**Propuesta (provisional, P50):**
- **Escala:** 1 hora de juego = 4 minutos reales (15 a 1). Con ella, una mañana de 4–5 horas dura de 16 a 20 minutos, una velada unos 10 y un día entero, a mano, unos 50.
- **Para que no pese:** «seguir con la tarea» y «dormir» aceleran el tiempo hasta que pasa algo. Las velocidades del organizador (0004 §2) no se usan en modo persona; la pausa, sí.
- **Por qué esa escala:** es cercana a la que los jugadores atribuyen a *Kingdom Come* [SIN VERIFICAR, §1]. Permite cruzar el castro de un extremo a otro (unos 100 m) en un minuto de juego, sin que el sol se mueva a ojos vista. Está sin medir: se ajusta en la demo.
- **Cómo encaja con el núcleo** (para Antía, §13): el núcleo avanza de día en día y calcula la agenda por franjas. La vista en primera persona reparte ese día en el tiempo, como si fuera una película del día ya calculado, y lo que haga diferente la persona llevada entra por la cola de órdenes.

## 6. Cámara

**Propuesta (provisional, P46):**
- **Primera persona por defecto,** con el cuerpo visible:
  - al mirar abajo se ven los pies y el sayo;
  - las manos sostienen la herramienta.
  - Los ojos, a la altura real de la persona: de media, unos 1,63 m un hombre y 1,55 m una mujer (± 6 cm), y una muchacha de 12 años más baja (`indumentaria-y-aspecto.md`, tabla de parámetros, [RECONSTRUCCIÓN]; 0014 §4).
  - Campo de visión ajustable (75–90°), con un balanceo al andar suave y que se puede quitar, contra el mareo.
- **Tercera persona opcional,** con una tecla: cámara al hombro, a 3–5 m (alturas propuestas a Xoán el 15-12).
  - Sirve para ver la ropa, el trabajo y el paisaje.
  - *Kingdom Come* solo tiene primera persona; *Mount & Blade* tiene las dos; *Manor Lords*, la tercera.
- **Transición** organizador ↔ persona: un vuelo continuo, sin corte, para que el jugador no pierda el sitio. Por ejemplo, de 80 m sobre la croa a 1,6 m en 2–3 segundos.
- **Conversación:** sin cortes de cine en la v0. La cámara mira la cara del otro y deja ver sus gestos.

## 7. Interacción con objetos, personas y animales

**Mirar y actuar (provisional, P52):**
- en el centro de la pantalla, un punto pequeño;
- al mirar algo con lo que se puede hacer algo, aparece junto al punto una sola palabra: «Hablar», «Coger la hoz», «Ordeñar»;
- la tecla de acción hace la principal; manteniéndola, se abre una rueda con las demás, 6 como mucho;
- nada más en pantalla.

| Con qué | Acciones | Lo que la simulación decide |
|---|---|---|
| **Herramientas** (hoz, hacha, azada, huso, molino de vaivén) | Coger, dejar, usar, dar | Si la tiene su casa y su estado (más adelante, desgaste y calidad según quien la hizo, como dice la visión) |
| **Materiales** (leña, piedra, haces, agua) | Coger, cargar, dejar, apilar | Peso, lo que se puede cargar según la fuerza (0015 §7) |
| **Comida y reservas** | Comer, dar; **mirar cuánto queda** | Mirar el grano de **su** casa da la cifra exacta, frente a la horquilla del organizador (P39). Es la recompensa de bajar (provisional, P55) |
| **Lugares de trabajo** (molino, telar, hogar, era) | Trabajar ahí, avivar el fuego, cocinar | Rendimiento según la persona |
| **Personas** | Hablar, ayudar en su tarea (trabajáis juntos), seguir, dar o pedir algo, cuidar (a un niño, a un enfermo) | Respuesta según la relación, la personalidad, el ánimo y el parentesco (`personas.md` §4 y §7) |
| **Animales** | Arrear, ordeñar, dar de comer, atar, encerrar, acariciar al perro | Docilidad y estado del animal; la caza llega con su fase (0017) |

**Nombres y parentescos:** al mirar un momento a alguien que la persona conoce, aparece su nombre y su relación, tenue y breve («Camalus, tu tío»). A un desconocido no se le pone nombre: «una mujer del castro viejo». Es la información imperfecta de 0009, vista de cerca.

## 8. Trabajo con herramientas

**El principio (decidido, 0025 §2: «una mezcla entre la a y la b»):** el resultado del trabajo sale ante todo de la **persona**; la destreza del jugador lo **modula dentro de lo que permite su habilidad**, y siempre se puede elegir «seguir con la tarea».
- **Lo que pone la persona:** fuerza, destreza, maestría y estado (cansancio, hambre, salud, embarazo), con las reglas de 0015 §5 y §7 y 0017. Eso fija su rendimiento normal y su techo.
- **Lo que pone el jugador:**
  - decisiones: qué hacer, dónde y con qué herramienta; a qué ritmo («a buen paso» rinde más y cansa más); con quién (trabajar juntos rinde y une); cuándo parar;
  - y, en unas pocas tareas, **el gesto con destreza** (abajo).
- **Combinar tareas (0015 §4):** hilar mientras se guarda el ganado se ve: el huso en la mano y el rebaño delante. El coste es el de las reglas de la simulación.
- **Aprender:** la persona mejora con la práctica igual que si la llevara la simulación. Jugar bien el gesto no la hace aprender más deprisa.
- **Herramientas:** en la v0 son atrezo fijo de cada actividad. El sistema de herramientas (fabricación, calidad y desgaste) es una fase propia de la hoja de ruta.

**La destreza del jugador (provisional, P70):**
- **Cuánto pesa:** «seguir con la tarea» da **el rendimiento normal de la persona**, el mismo que si nadie la llevara (así la prueba de «llevar sin desviarse no cambia nada» sigue valiendo). Jugar el gesto mueve ese rendimiento dentro de un margen que **crece con la maestría**: ±5 % con maestría 1 y un punto más por nivel, hasta ±14 % con maestría 10 (0017 §3; equilibrio). Una aprendiza torpe apenas gana jugando bien; una maestra que juega mal pierde parte de lo suyo. Nunca se pasa del techo de la persona.
- **Por qué con signo y no solo a favor:** si jugar solo sumara, «seguir con la tarea» sería siempre peor y el gesto se volvería obligatorio. Con margen a los dos lados, quien no quiere jugar el gesto no pierde nada frente a la simulación.
- **Qué mide el gesto:** el ritmo y el punto justo, no los reflejos de un juego de acción. Ventana generosa, sin fallos que corten la tarea, y una sola tecla o un movimiento del ratón.
- **En qué tareas, empezando por pocas:**

| Tarea (actividad de P38) | Gesto de destreza | Qué cambia | Cuándo |
|---|---|---|---|
| **Segar** (`segar_trillar`) | Agarrar el puñado y cortar al compás: el corte en el momento justo | Superficie segada y espiga perdida en el suelo | v0 en Unreal |
| **Cortar leña** (`acarrear`, en el bosque) | Dónde y con qué ángulo cae el hacha | Leña por hora y cansancio | v0 en Unreal |
| **Hilar** (`hilar_tejer`) | Mantener el huso girando y estirar la hebra al ritmo | Hilo por hora y su regularidad | Después de la v0 |
| **Toda la obra** (`construir`): replanteo, desbroce, cavar, cantera, acarreo, barro, hiladas, postes, cubierta, revoco, suelo y hogar, puerta, reparaciones | Cinco gestos comunes (golpe al compás, punto justo, elegir la pieza, llevar el paso, sin gesto); asentar piedra es «elegir la pieza» entre 2–3 a mano | Calidad de cada celda o fase y horas de la obra (`construccion.md` §7) | Con la construcción |
| **Moler** (`moler`) | Sin destreza: es aguante y ritmo; solo gesto sencillo y «seguir» | — | — |

- **En la v0 en texto no hay destreza:** solo decisiones y «seguir con la tarea».
- **Cómo entra en la simulación (para Antía, §13):** al acabar la franja, la interfaz manda el modificador medio de la destreza de esa franja con una orden propia; el núcleo lo recorta al margen de la persona.

## 9. Conversación

**Sistémica y por temas, no árboles escritos a mano** (propuesta; la forma, provisional P54). Al hablar con alguien, se elige un tema:

| Tema | Ejemplo | v0 en texto |
|---|---|---|
| **Preguntar cómo está** | Su casa, su comida, sus hijos, su salud | Sí |
| **Preguntar por** | El ganado, el tiempo, un sitio, otra persona: lo que sabe (`personas.md` §11) | — |
| **Pedir** | Ayuda en una tarea, un préstamo de grano, una herramienta | Sí |
| **Buscar apoyo** | Para una propuesta de la próxima asamblea | Sí |
| **Contar** | Una noticia, algo que se ha visto | Sí |
| **Reprochar** | Una deuda, una falta | — |
| **Consolar** | Un duelo, un miedo | — |

**Reglas:**
- **La respuesta sale de la simulación:** relación, personalidad, ánimo, necesidades, parentesco y lo que sabe la otra persona. No hay tiradas de dados a la vista; se ve la reacción.
- **Las frases** son cortas y salen de plantillas escritas por el estudio con la guía de habla de Iria (P2, P41–P43). Por ejemplo:
  - «en la siega», no «en julio»;
  - «el castro viejo», no «Alto do Castro».
- **Cada conversación deja huella:** memoria y opinión (0012 §6) y una línea en el registro de sucesos.
- **El puente con el organizador:** buscar apoyo antes de la asamblea cambia la postura de esa casa (§3.2 de `un-ano-en-castrolandin.md`). Lo que se consigue abajo sirve arriba.
- **Voces:**
  - en la v0, sin voz, con subtítulos;
  - más adelante, las conversaciones cercanas en castellano y el murmullo lejano sin palabras (P3), con Uxía.

**Diálogo con opciones de respuesta (decidido, 0025 §3; más adelante, no en la v0):** queda previsto así (provisional, P71):
- **Sobre los mismos temas:** cuando el otro responde, el jugador puede contestar con 2–4 opciones en vez de cerrar el tema. Las opciones también salen de plantillas, no de árboles escritos a mano.
- **Las opciones cambian la respuesta, no la arreglan:** cada una tiene un tono (conciliador, firme, evasivo, con humor) y la otra persona reacciona según su personalidad, la relación y lo que ya se dijo. Insistir, prometer o mentir dejan memoria.
- **La persona limita lo que puede decir:** solo aparece lo que ella sabe (0009) y lo que su posición le permite (una muchacha de 13 años no reprocha una deuda al cabeza de otra casa como lo haría su padre).
- **Habla:** con la guía de habla de Iria (P2, P41–P43): castellano sobrio, sin meses ni «Alto do Castro» en boca de nadie.
- **Lo que hay que dejar preparado desde la v0:** que cada respuesta del núcleo lleve un código de reacción (no solo la frase), para que más adelante se le puedan colgar opciones; y que la orden «Hablar» tenga sitio para el tono (p3, hoy 0).

## 9 bis. Construir en primera persona: pedir, ofrecer y la familia

**Decidido (0024 §1, añadido 3; 0025 §3; [0032](../decisiones/0032-respuestas-informe-16-12.md) §4):** «Cuando juegas en primera persona no tienes control de las decisiones de construcción, puedes pedir ayuda, ofrecer un favor o intercambio de algo por la ayuda o tu familia te ayudará…». Y el matiz del 16-12: «el jugador diseña pero también participa en la construcción», que tiene que ser «realista y completa», no solo poner piedras.

**Trabajar en la obra (0032 §4; provisional, P141–P147).** La persona llevada puede hacer **toda la cadena de la obra**, cada tarea con su herramienta, la costumbre de quién la suele hacer, su habilidad y su tiempo; la tabla completa está en `construccion.md` §7.2. En resumen:
- **Tareas:** marcar el sitio que decidió la casa o la asamblea, desbrozar y arrancar tocones, cavar zanjas, foso y terraplén, sacar y desbastar piedra, acarrear (a hombros, en parihuelas, con la yunta), pisar el barro, levantar las hiladas y rellenar el muro, tejer el entramado y mantearlo, cortar, labrar y levantar postes, cubrir y atar la paja, revocar, apisonar el suelo y hacer el hogar, poner la puerta y el umbral, y reparar.
- **Controles:** cinco gestos que sirven para todo (golpe al compás, punto justo, elegir la pieza, llevar el paso, o ninguno) más «seguir con la tarea», con el margen de P70 (`construccion.md` §7.1).
- **Calidad y habilidad:** cada parte guarda quién la hizo; cuenta como práctica de su habilidad, y las partes difíciles (esquinas, caras de la muralla, puerta) se piden a quien dirige la obra (§7.5).
- **Mérito:** en su casa, sin cuenta; en la obra común, cuenta para la parte de su casa y lo que pase es servicio con prestigio; en la de otra casa, *roga* (§7.6 y P67 abajo).
- **Si no participa:** la obra sigue; si saca a su persona de la obra cuando le toca a su casa, pasa lo mismo que con cualquiera (§7.7).

**Lo que puede y lo que no** (propuesta):
- **No puede:** trazar planos, elegir sitios con la ayuda inteligente ni proponer obras con la voz del organizador (`construccion.md` §5.7).
- **Puede:**
  - trabajar con sus manos en la obra de su casa y en su parte de la obra común, en cualquier tarea de la cadena (arriba), con el gesto o con «seguir con la tarea»;
  - trabajar en la obra de otra casa, como jornada de *roga*;
  - hablar con los suyos para que su casa haga una obra o la haga antes (tema «buscar apoyo»), como cualquiera de la casa; quién decide la obra de la casa sigue siendo la casa (`construccion.md` §4.3);
  - **pedir ayuda** para la obra de su casa, **ofrecer algo a cambio** y **devolver** lo que debe.
- **La familia ayuda sin que se lo pidan:** cuando su casa levanta su cabaña, los de la casa trabajan en ella según la agenda. Los parientes cercanos de otras casas (padres, hijos, hermanos) pueden venir solos si ven que la obra va atrasada, según su relación y lo que tengan que hacer.

**Favores, deudas y reciprocidad (provisional, P67).** Quién ayuda y con qué cuenta depende de lo cerca que esté (base: *roga* con «estricta reciprocidad de número», *emparzar*, y comida a cargo de quien recibe, García Ramos 1909, analogía [RECONSTRUCCIÓN]; 0018 §6; como marco general, el espectro de reciprocidad de Sahlins 1972, *Stone Age Economics*: generalizada entre parientes, equilibrada entre vecinos y negativa con los de fuera, analogía [RECONSTRUCCIÓN]; revisado por Iria, 16-12, `construccion.md` §10.1, punto 10):

| Círculo | Cómo ayuda | Cómo se lleva la cuenta | Si no se devuelve |
|---|---|---|---|
| **Su casa** | Es la obra de todos: no hay favor | Sin cuenta | — |
| **Parientes cercanos** de otras casas | Ayudan por ser quien es, dentro de lo que pueden | Sin cuenta exacta, pero se recuerda el saldo del año | Si el saldo se descompensa mucho (más de 15 jornadas en un año, equilibrio), baja la opinión poco a poco: «siempre venís a pedir» |
| **Vecinos y parientes lejanos** del castro | Jornada por jornada (*roga*) | Cuenta exacta, guardada en la memoria de las dos casas | Baja la opinión; se comenta; a la próxima, «no»; si es grande, entra en la escala de disputas (0018 §7) |
| **Gente de otro castro** | Con algo a cambio y con fiador o parentesco | Cuenta exacta; un bien o una prenda | Afecta a la relación entre castros |

- **Quien recibe ayuda da de comer** a quien viene a trabajar ese día: sale de la comida de su casa, siempre (0018 §6).
- **Qué se puede ofrecer:** jornadas a devolver («en tu siega»), grano, lana, un animal joven, prestar la yunta o una herramienta, o un **favor abierto** («lo que necesites»). El favor abierto convence más, pero deja una deuda sin medida que el otro puede cobrar cuando quiera, y negarse entonces cuesta caro.
- **Qué pesa en la respuesta:** lo que tiene que hacer el otro esa temporada (en la siega nadie presta jornadas), la relación y el parentesco, su carácter (generosa o celosa de lo suyo, P40), lo que ya se deben, el prestigio de quien pide y lo que se ofrece. La respuesta es una de cuatro: sí; sí, pero menos; ahora no, más adelante; no, con su razón en una frase.
- **Las deudas se ven** en «Lo que sabes»: «Debes 4 jornadas a la casa de Medamus, desde la siembra». Cuando el otro cobra, aparece en «lo que se espera de ti hoy».
- **La misma cuenta para todos:** es la cuenta de la *roga* de 0018 §6, la que usa la asamblea y la que usan las personas que nadie lleva. Pedir desde una persona no crea deudas de otra clase.
- **En la v0 en texto:** tema «Pedir» → «ayuda para nuestra obra», con cuántas jornadas y qué se ofrece, elegido de una lista corta. La respuesta se ve al momento (consulta de solo lectura) y entra en la simulación al día siguiente con la orden «Trato» (§13).

**Métricas** (sin medir):
- sin el jugador, el 80 % o más de las jornadas prestadas entre casas se devuelven en 12 meses, y ninguna casa acumula más de 30 jornadas de deuda;
- pedir sin ofrecer nada funciona con los parientes cercanos y casi nunca con los vecinos; pedir lo mismo varias veces seguidas a la misma persona funciona cada vez menos (contra el abuso).


## 10. La información sin interfaz invasiva

Objetivo: inmersión al nivel de *Kingdom Come: Deliverance II* (0023 §3). Todo se comunica primero dentro del mundo; la interfaz solo respalda, y el jugador elige cuánta quiere (provisional, P53).

| Qué tiene que saber el jugador | Cómo se comunica dentro del mundo | Respaldo, si lo pide |
|---|---|---|
| **La hora** | La luz, las sombras y lo que hace la gente | En la pausa: «media mañana» |
| **El hambre** | Ruido de tripas, la mano al vientre; con hambre larga, gestos más lentos y colores algo apagados | Ficha «Lo que sientes», en palabras |
| **El cansancio** | La respiración, pasos más pesados, el gesto de la tarea más lento | Ídem |
| **El frío y la lluvia** | La ropa oscura de agua, el vaho, tiritar | Ídem |
| **El dolor y la enfermedad** | Cojera, tos | Ídem |
| **Qué toca hacer** | Alguien te llama o te lo dice («¿No ibas a la leña?»). Al empezar la franja, una línea breve en la voz de la persona, que se desvanece: «Hoy toca escardar con mi madre» | «Lo que se espera de ti hoy», en la pausa |
| **Dónde está algo** | La persona conoce su tierra: «ir a…» el río, el bosque o los campos, y anda sola hasta allí | Ninguno por defecto. Con las ayudas completas, brújula y marcadores |
| **Quién es quién** | El nombre y el parentesco al mirar a alguien conocido (§7) | La ficha «Lo que sabes» |
| **Lo que sabe la persona** | Lo que le cuentan y lo que ve | «Lo que sabes»: familia, deudas, lo que vio y lo que le contaron. Solo lo suyo |
| **Que hay asamblea o dilema** | El cuerno que llama a la asamblea (idea de Iria; `un-ano-en-castrolandin.md` §5); alguien viene a contarlo | Aviso discreto: «Subir al organizador» |

**Tres niveles de ayudas:**
- inmersión total, sin nada;
- **discretas, por defecto:** las palabras de la interacción, los nombres al mirar y la línea de la franja;
- completas: brújula, marcadores y estados con iconos.

## 11. Cómo convive con el organizador

- **El mundo no se para al cambiar de vista:** solo con la pausa.
- **La asamblea:**
  - si la persona llevada va a la asamblea (es cabeza de casa o acompaña a la suya), se juega desde dentro: oye las razones y vota o habla con su voz;
  - si no va, se avisa y el jugador puede ir o subir al organizador.
- **Una sola voz a la vez (decidido, 0025 §3):** mientras llevas a alguien no hay voz del organizador en la asamblea; cuenta la de la persona, con su peso. Al subir, la voz del organizador vuelve.
- **La construcción, igual:** el libro de planos y la herramienta de construir son del organizador; abajo se construye con las manos y con tratos (§9 bis).
- **Las propuestas del organizador siguen en pie** aunque bajes.
- **La confianza de las casas en el organizador** (§3.2 del prototipo) no cambia por lo que haga la persona. Su opinión sobre la persona es otra cosa.
- **Los dilemas** llegan como en el organizador, pero, si afectan a la persona, se viven: es su casa la que pasa hambre.

## 12. Demo v0 y lo que viene después

**v0 en texto, en la nube, sobre «Un año en Castrolandín»** (provisional, P56). Es lo que pide 0023 §4: «la versión en texto del prototipo permite llevar a una persona concreta». Lo que el jugador ve y hace:
- elegir a la persona al empezar cualquier franja;
- por franja:
  - dónde está, qué hace y con quién;
  - lo que ve y oye, en 2–3 líneas sacadas del estado y de la agenda;
  - lo que se espera de ella;
- acciones:
  - seguir la agenda;
  - cambiar de actividad, entre las que puede hacer;
  - ir a otro lugar;
  - hablar con alguien presente, con 4 temas;
  - mirar la reserva de su casa;
  - descansar;
- todo entra en la simulación por la cola de órdenes;
- al terminar, se vuelve al organizador.

**v0 en Unreal** (PC del director, con la porción vertical de 0014 §2):
- andar en primera y tercera persona por el Castrolandín real;
- entrar y salir del organizador con el vuelo de cámara;
- la gente, con su agenda: posturas por código de actividad;
- «mirar y actuar»: hablar, con 2 temas, y coger una herramienta;
- 3 tareas a mano (moler, leña y segar), con «seguir con la tarea»;
- hambre y cansancio dentro del mundo;
- sonido cercano básico.

**Después, por orden:**
1. la conversación completa y la asamblea desde dentro;
2. los animales;
3. las herramientas con calidad y desgaste;
4. los cuidados;
5. el editor del personaje propio (§3; 0025 §1), con Xoán e Iria;
6. el diálogo con opciones de respuesta (§9; 0025 §3);
7. la destreza en hilar y en asentar piedra (§8);
8. la caza;
9. otros castros y caminos;
10. el combate, con la fase de guerra;
11. los niños pequeños.

### 12.1 Métricas para comprobarlo

| Métrica | Objetivo | Cómo |
|---|---|---|
| **Llevar sin desviarse no cambia nada** | Misma huella del estado que sin llevar a nadie | Prueba automática con un guion que lleva a una persona un año siguiendo su agenda |
| **Desviarse cuesta, sin hundir** | Un día entero fuera de la agenda baja las horas de su casa; una semana entera, baja la opinión de los suyos y no mata a nadie de hambre | Guion «el vago» en el informe del año |
| **Ningún absurdo** | La persona llevada pasa las mismas comprobaciones de la agenda (§6 del prototipo): embarazo, lluvia, edad | Las mismas comprobaciones automáticas |
| **Bajar sirve** | En la demo, el jugador usa algo que supo abajo (la reserva exacta, un apoyo, un aviso) en una decisión de arriba | Observación en la demo |
| **Ritmo** | Un día llevado dura 10–15 minutos reales usando «seguir con la tarea»; menos de la mitad del tiempo se va en andar | Sin medir: con la v0 en Unreal |
| **Coste** | Un parte de franja cuesta menos de 1 ms en el núcleo | Medición en `debug` |

## 13. Qué necesita de cada departamento

### Antía (núcleo e interfaz C)

**Órdenes de persona** (caben en los 4 enteros de la cola, ADR 0022):

| Orden | Sujeto | Parámetros | Día |
|---|---|---|---|
| **Parte de la franja** («lo que hizo») | La persona | p0: franja (0 mañana, 1 tarde, 2 velada). p1: actividad (código de P38). p2: lugar (código de P38). p3: minutos dedicados (0–360) | El día siguiente al que se cuenta, porque la cola solo admite días futuros. Se corrige el día anterior al empezar el nuevo |
| **Hablar** | La persona que habla | p0: con quién (persona). p1: tema (código, §9). p2: de qué (una persona, una propuesta o una cantidad, según el tema). p3: 0 | Ídem |
| **Postura en la asamblea** | La persona (cabeza de casa) | p0: tipo de propuesta (el código del contrato de `un-ano-en-castrolandin.md` §4.1). p1: postura (−2 a +2). p2 y p3: 0 | El de la asamblea |
| **Trato** (pedir ayuda para la obra de su casa, §9 bis) | La persona que pide | p0: a quién (persona). p1: jornadas que pide (1–20). p2: qué ofrece (0 nada, por parentesco; 1 jornadas iguales; 2 grano; 3 lana; 4 un animal joven; 5 favor abierto; solo se añaden códigos). p3: cuánto ofrece (jornadas, kg, unidades; 0 con el favor abierto o sin oferta) | El siguiente al de la conversación, como «Hablar». La obra es la que tiene en marcha su casa; si no tiene ninguna, se rechaza: «Vuestra casa no está levantando nada.» |
| **Destreza de la franja** (§8) | La persona llevada | p0: franja. p1: actividad (código de P38). p2: modificador medio en milésimas (−140 a +140); el núcleo lo recorta al margen de su maestría. p3: 0 | Ídem |

- **Hablar,** previsto para el diálogo con opciones: p3 llevará el tono de la respuesta elegida (hoy 0).
- **Las deudas** entre personas y casas son las mismas de la *roga* de 0018 §6: el núcleo las guarda en la partida y las enseña en «Lo que sabes».

**No caben:** dar u ofrecer un objeto concreto con su estado, o una tarea con su sitio exacto (qué árbol, qué tramo del campo). Llegarán con los objetos del mundo, que tendrán su número, y la orden lo citará.

**El problema que hay que resolver:**
- la respuesta de una conversación tiene que verse **en el momento**, pero entra en la simulación al día siguiente;
- **propuesta:**
  - una **consulta de solo lectura** («¿qué contestaría?»), con un flujo de azar propio por persona, día y número de conversación;
  - la orden del día siguiente aplica exactamente esa respuesta;
- la solución técnica es de Antía. Es el mismo mecanismo que el sondeo de la asamblea (§4.1 del prototipo).

**Consultas que hacen falta:**
- la ficha de la persona: necesidades, ánimo, rasgos, salud y conocidos con su relación;
- «lo que sabes»: memoria y deudas;
- la reserva exacta de su casa;
- la agenda de las personas cercanas, que ya está prevista.

**Llevar a alguien no tiene por qué marcarse en el núcleo:**
- basta con los partes de franja;
- si Antía prefiere marcarlo, sería otra orden;
- en cualquier caso, la partida guardada debe recordar a quién se llevaba, para volver a ella al cargar.

### Xoán (arte y animación)

- **Cuerpo completo en primera persona:**
  - brazos y manos de primer plano, porque las manos son lo que más se ve, curtidas y sucias según el trabajo, con la herramienta agarrada;
  - piernas y calzado visibles.
- **Animaciones por código de actividad de P38,** en dos versiones: de cerca (primera persona, con manos) y de lejos (los demás y la tercera persona).
  - Prioridad v0: moler en el molino de vaivén, leña (hacha y haz a la espalda), segar (hoz y puñado) e hilar (huso);
  - y además andar, correr, cargar, hablar con gestos y sentarse al hogar.
- **Lo que se ve de cerca:**
  - ropa: el sayo de lana, las fíbulas y el cinturón, con Iria;
  - herramientas: hoz, hacha, azada, muela, huso y telar;
  - cerámica y comida;
  - el interior de la cabaña con la luz del hogar y el humo.
- **Estados visibles:** mojado, barro, cansancio en la postura, enfermedad, embarazo y edad.
- **Caras de cerca:** con las expresiones básicas (alegría, enfado, pena, miedo) para la conversación (MetaHuman o similar, 0014 §4).
- **El vuelo de cámara** del organizador a la persona.
- **El editor del personaje propio** (0025 §1): cara, pelo, ojos y complexión dentro de los rangos de la biblia visual; peinado, adornos y ropa de diario documentados (§3).
- **Los gestos con destreza** de segar y cortar leña (§8): una ventana de tiempo clara de ver en la propia animación, sin barras.

### Uxía (sonido)

- **La propia persona:**
  - respiración: normal, cansada, de frío;
  - pasos según el suelo: barro, hierba, piedra, paja y el suelo de la cabaña;
  - roce de la lana, lo que lleva encima (herramienta, saco), comer y beber, toser;
  - las tripas cuando hay hambre;
  - todo sutil y nada de efectos de película.
- **La tarea en primer plano:** la hoz cortando, el hacha, la muela al ritmo del gesto, el huso y el telar.
- **Voces cercanas:** en castellano para la conversación (P3); a distancia, murmullo sin palabras; el sonido cambia con la distancia y con las paredes (dentro o fuera de la cabaña).
- **Dentro de la cabaña:** la lluvia en la paja, encima de la cabeza.
- **Señales:** el cuerno que llama a la asamblea y las llamadas por el nombre («¡Boutia!»).
- **La transición:** el ambiente amplio del organizador se funde con el cercano al bajar.

### Iria (historia)

Lo que hace una persona de la época:
- gestos y posturas de trabajo;
- cómo se saluda (guía de habla);
- cómo se come: sentados en el suelo o en bancos corridos;
- estatura y complexión;
- la ropa de diario frente a la de fiesta;
- lo que lleva encima cada uno;
- **los límites del personaje propio** (§3): rangos de aspecto, peinados y adornos por época y zona, y qué rasgos de personalidad son verosímiles;
- **la reciprocidad** de §9 bis: ¿vale el espectro de Sahlins como analogía? (`construccion.md` §10, punto 10).

**Respuestas de Iria (16-12).**
- **Reciprocidad:** vale como analogía [RECONSTRUCCIÓN], con la *roga* gallega como base local (`construccion.md` §10.1, punto 10).
- **Cómo se come:** la única pista directa es Estrabón: en los banquetes se sientan en asientos construidos junto a las paredes, por edad y rango (III 3, 7; `indumentaria-y-aspecto.md` §2.10). Para el día a día no hay fuente: alrededor del hogar, en el suelo o en un banco, es [RECONSTRUCCIÓN].
- **Estatura y complexión:** mujeres 155 cm y hombres 163 cm de media, ± 6 cm; gente baja y fibrosa, con dientes gastados y artrosis desde la madurez [RECONSTRUCCIÓN] (`indumentaria-y-aspecto.md`, tabla de parámetros y §2.7). Ya puesto en §6.
- **Ropa de diario y de fiesta, y lo que lleva encima:** está en `indumentaria-y-aspecto.md` §2 y §3 (tipos de persona del 300 a. C.). La fiesta se nota en un paño más fino y con más color y en el sitio donde se sienta, no en el oro (P72).
- **Límites del personaje propio (P69).** Lo que se puede elegir, todo dentro de `indumentaria-y-aspecto.md`:
  - **pelo:** largo en hombres y mujeres [CONSENSO sobre el texto, Estrabón III 3, 7], suelto o recogido en trenza, coleta o con cinta; nada de rapados ni de peinados de otras épocas;
  - **barba:** de afeitado a barba corta y descuidada; sin barbas largas cuidadas como norma [SIN VERIFICAR] (ninguna fuente la menciona);
  - **color de pelo, ojos y piel:** la variedad de la población actual del noroeste, con mayoría de pelo castaño u oscuro, como [RECONSTRUCCIÓN] débil: no hay estudio de ADN antiguo que lo prediga;
  - **adornos:** una fíbula de bronce sencilla o un alfiler de hueso; como mucho, una cuenta de vidrio o un aro de bronce o de hueso si su casa tiene prestigio. **Nada de oro** (P72), ni tatuajes, ni pintura corporal, ni nada de la lista de tópicos de §2.11;
  - **ropa:** la de su sexo y edad del §3 de ese documento, con colores de tintes vegetales; los hombres, en tonos oscuros, como dice Estrabón;
  - **rasgos de personalidad:** cualquiera del sistema de personas, porque son humanos y no de una época. Lo que no cabe son rasgos que supongan una posición o una creencia sin base, como «noble», «druida» o «guerrero de élite»;
  - **oficio en que destaca:** de la lista del prototipo (P33). Las tendencias por sexo de la simulación (`oficios-y-artesania.md`, tabla de oficios) son [RECONSTRUCCIÓN], así que no deben prohibir nada: si el jugador elige un oficio que en la simulación hace sobre todo el otro sexo, que se pueda, y que la comunidad lo note con sus reglas.

## 14. Preguntas para el director (rumbo): respondidas

El director respondió las tres el 16-12: **[0025](../decisiones/0025-primera-persona-respuestas.md)**.
1. **¿A quién lleva el jugador?** → **10a con un añadido:** a cualquier persona de su castro, y una es «la suya», que se personaliza al empezar. Recogido en §3 (P47, P48 y P69).
2. **¿Cuánto se juega el trabajo a mano?** → **una mezcla entre la a y la b:** mandan la habilidad y el estado de la persona; la destreza del jugador modula dentro de lo que permite esa habilidad, y siempre se puede «seguir con la tarea». Recogido en §8 (P70).
3. **¿Cómo se influye desde una persona?** → **12a con un añadido:** solo con lo que puede esa persona; habrá diálogo con opciones de respuesta más adelante, no en la v0. Recogido en §9, §9 bis y §11 (P54 y P71).

**Por confirmar con el director:** dos frases suyas quedaron sin terminar («… o tu familia te ayudará pero eso…», en 0024 §1, y «Luego también.», en 0025). Breogán se lo pregunta; mientras, se aplica lo de arriba sin rellenarlas.

## 15. Riesgos

| Riesgo | Qué lo haría aburrido o falso | Cómo se evita |
|---|---|---|
| **Tedio** | Trabajar de verdad, a tiempo de juego, es repetitivo | «Seguir con la tarea» y «dormir»; la escala de P50, ajustable; la recompensa de bajar está en la información y en la influencia, no en repetir gestos |
| **La persona como superpoder** | La persona llevada no se cansa, siempre rinde o sabe todo | Las mismas reglas de cuerpo, habilidad y conocimiento; la prueba «llevar sin desviarse no cambia nada» |
| **Doble influencia** | Organizador y persona a la vez | Una sola voz a la vez (0025 §3) |
| **La destreza manda más que la persona** | El jugador hábil convierte a una aprendiza en maestra | Margen pequeño que crece con la maestría y nunca pasa del techo de la persona (§8, P70) |
| **El gesto se hace obligatorio** | Si jugarlo solo suma, «seguir con la tarea» se siente como perder | Margen a los dos lados: «seguir» da lo mismo que la simulación (§8) |
| **Pedir sin dar** | Tratos repetidos para que otros levanten la casa | Cuenta guardada, opinión y respuestas que empeoran con cada petición seguida (§9 bis) |
| **El personaje propio, superhéroe** | Personalización que da ventajas | Solo 2 rasgos y un oficio en que destaca, con la maestría de su edad; sin tocar la fuerza ni la salud (§3, P69) |
| **Diálogo repetitivo** | Las plantillas suenan a máquina | Bancos de frases grandes, variación por personalidad y relación, guía de Iria; medir cuántas frases se repiten en un día |
| **Desfase entre lo que se ve y lo que se simula** | La respuesta que se ve no es la que se aplica | Consulta de solo lectura con su propio flujo de azar y confirmación por la cola (§13) |
| **Coste de producción** | *Kingdom Come* es obra de un estudio enorme, con historias escritas a mano | Ni misiones ni historias escritas: la historia sale de la simulación. Alcance por versiones (§12). Las manos, la ropa y las 4 tareas de la v0 primero |
| **Mareo en primera persona** | Malestar | Campo de visión ajustable, sin balanceo si se quiere, y la tercera persona |
| **La primera persona se come al organizador** | El juego se vuelve un simulador de vida y se olvida la estrategia | Las dos vistas se necesitan (§1); la demo mide si bajar sirve arriba |

## 16. Guion de la demo (unos 10 minutos)

Para que Breogán la juegue con el director por chat, con la semilla 42 y la v0 en texto, en cuanto exista «Un año en Castrolandín». Es una versión guiada y corta: el año entero dura unos 20 minutos.

| Minuto | Qué ve | Qué hace el director | En qué fijarse |
|---|---|---|---|
| 0–1 | 30 segundos de la crónica en vídeo (`docs/capturas/render/cronica-fundacion.mp4`) y la pantalla de primavera: 6 casas, sus semanas en horquilla, su ánimo y cuánto le escuchan | Nada; lee | Que se entienda en un vistazo quién está peor: Boutia, viuda, con 4 bocas y 2 brazos |
| 1–3 | La asamblea de primavera, con el sondeo: postura y razón de cada casa | Elige 2 propuestas (techo o campo; ración). Insiste en una y ve cuánta confianza le cuesta antes de votar | Que las razones se entiendan a la primera y que insistir tenga precio |
| 3–6 | **Baja a Boutia** un día de abril. Mañana: «Hoy toca escardar con mi hija». La reserva de su casa: «quedan 9 semanas» (la cifra exacta, solo de su casa) | Deja la escarda y va al castro viejo a pedirle grano a su hermano (tema «pedir»). Por la tarde vuelve al campo. En la velada, busca el apoyo de Medamus para racionar | Que bajar dé algo que arriba no tiene: la cifra exacta, una respuesta humana y un apoyo |
| 6–7 | Sube al organizador. Salta el dilema 1 en la casa de Boutia | Elige con lo que sabe | Que la decisión se note informada por lo vivido abajo |
| 7–8 | Verano: lluvia sobre la mies (dilema 2) | Elige segar ya o esperar | Que la consecuencia llegue con su causa en el siguiente resumen |
| 8–9 | Otoño e invierno, deprisa: una propuesta en cada asamblea | Siembra de invierno («comer o sembrar») y la obra común | Ritmo: ninguna parada de más de 1 minuto |
| 9–10 | El balance: con él y sin él, lado a lado; la confianza de cada casa y por qué; lo que recuerda Boutia de ese año | Lee | Que se vea «lo que habría pasado sin ti» |

**Reglas para que fluya:**
- ninguna pantalla de más de 15 líneas;
- cada cifra va con una palabra («unas 9 semanas: justas»);
- cada parada se responde con una o dos letras, como las rondas de preguntas.

**Al final, tres preguntas al director:**
- ¿Bajar a Boutia te ayudó a decidir?
- ¿Las razones de las casas se entendían?
- ¿Se hizo largo algo?
