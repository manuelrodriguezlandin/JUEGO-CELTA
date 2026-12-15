# Llevar a una persona · Documento de diseño de la primera persona

_Estado: **borrador de Roi (jugabilidad), 16-12-2026**. Lo pidió el director en [0023](../decisiones/0023-instrucciones-del-director-16-12.md) §4: que se empiece a desarrollar la opción de jugar en primera persona. En la nube no hay Unreal, así que se empieza por el diseño y por la versión en texto._

_Cómo leerlo:_
- **Decidido:** lo que ya aprobó el director, con su decisión (visión, 0004, 0014, 0015, 0018, 0023).
- **(provisional, P45–P56):** detalle que el estudio aplica con su recomendación sin esperar al director (0020 §2). Cada uno tiene su fila en [`../decisiones/provisionales.md`](../decisiones/provisionales.md) y se enseña en la demo.
- **Propuesta:** regla de Roi que concreta lo decidido.
- **Preguntas de rumbo:** tres, en §14.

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
- **Mandar a otros:** pide y propone, y le dicen que sí o que no (0018 §10).
- **Saber lo que la persona no sabe:** ni cifras de otras casas, ni el tiempo que hará.
- **Hacer lo que su cuerpo no puede:** una embarazada en el último tramo no ara, y un viejo no carga lo que un mozo (0015 §5 y §7).

## 3. Entrar y salir

**Quién se puede llevar (provisional, P47):** cualquier persona viva del castro del jugador desde los 12 años, cuando ya trabaja (`trabajo-tiempos-y-rendimientos.md` §8.2). Los niños pequeños, los bebés y la gente de otros castros, más adelante. Si existe «personaje propio» se pregunta al director (§14, pregunta 1).

**Entrar (provisional, P48):**
- desde el organizador: se elige a la persona en la vista o en su ficha, o desde un suceso de la crónica, y se pulsa «Llevar a Boutia»;
- la cámara baja en un vuelo continuo de 2–3 segundos, que se puede saltar, hasta sus ojos, donde esté y haciendo lo que hacía;
- de una persona a otra se pasa por su ficha, sin subir al organizador: dos pasos, para que no sea un zapping.

**Salir:**
- con una tecla, la cámara sube al organizador;
- la persona sigue su agenda desde donde está; si estaba a media tarea, la termina sola.

**Si la persona muere mientras la llevas:** fundido a negro, su línea en la crónica y vuelta al organizador. No hay fin de partida: el castro sigue (0008 §3).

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
  - Los ojos, a la altura real de la persona: un hombre de 1,65 m, una muchacha de 12 años más bajos. Iria da la estatura y la complexión (0014 §4).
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
| **Herramientas** (hoz, hacha, azada, huso, molino) | Coger, dejar, usar, dar | Si la tiene su casa y su estado (más adelante, desgaste y calidad según quien la hizo, como dice la visión) |
| **Materiales** (leña, piedra, haces, agua) | Coger, cargar, dejar, apilar | Peso, lo que se puede cargar según la fuerza (0015 §7) |
| **Comida y reservas** | Comer, dar; **mirar cuánto queda** | Mirar el grano de **su** casa da la cifra exacta, frente a la horquilla del organizador (P39). Es la recompensa de bajar (provisional, P55) |
| **Lugares de trabajo** (molino, telar, hogar, era) | Trabajar ahí, avivar el fuego, cocinar | Rendimiento según la persona |
| **Personas** | Hablar, ayudar en su tarea (trabajáis juntos), seguir, dar o pedir algo, cuidar (a un niño, a un enfermo) | Respuesta según la relación, la personalidad, el ánimo y el parentesco (`personas.md` §4 y §7) |
| **Animales** | Arrear, ordeñar, dar de comer, atar, encerrar, acariciar al perro | Docilidad y estado del animal; la caza llega con su fase (0017) |

**Nombres y parentescos:** al mirar un momento a alguien que la persona conoce, aparece su nombre y su relación, tenue y breve («Camalus, tu tío»). A un desconocido no se le pone nombre: «una mujer del castro viejo». Es la información imperfecta de 0009, vista de cerca.

## 8. Trabajo con herramientas

**El principio (propuesta; la forma concreta es la pregunta de rumbo 2):** el resultado del trabajo sale de la **persona**, no de los reflejos del jugador.
- **Lo que pone la persona:** fuerza, destreza, maestría y estado (cansancio, hambre, salud, embarazo), con las reglas de 0015 §5 y §7 y 0017.
- **Lo que pone el jugador son decisiones:**
  - qué hacer, dónde y con qué herramienta;
  - a qué ritmo: «a buen paso» rinde más y cansa más;
  - con quién: trabajar juntos rinde y une;
  - cuándo parar.
- **El gesto:** cada tarea tiene un gesto sencillo y sin fallo, al ritmo de la animación: un puñado de mies, un golpe de hacha, una vuelta de la muela. Da la sensación física del trabajo sin convertirlo en un minijuego. Después, «seguir con la tarea».
- **Combinar tareas (0015 §4):** hilar mientras se guarda el ganado se ve: el huso en la mano y el rebaño delante. El coste es el de las reglas de la simulación.
- **Aprender:** la persona mejora con la práctica igual que si la llevara la simulación. El jugador no la hace aprender más deprisa.
- **Herramientas:** en la v0 son atrezo fijo de cada actividad. El sistema de herramientas (fabricación, calidad y desgaste) es una fase propia de la hoja de ruta.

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
- **Una sola voz a la vez:** mientras llevas a alguien no hay voz del organizador en la asamblea; cuenta la de la persona, con su peso. Es la pregunta de rumbo 3.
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
5. el personaje propio (según la pregunta 1);
6. la caza;
7. otros castros y caminos;
8. el combate, con la fase de guerra;
9. los niños pequeños.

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
- lo que lleva encima cada uno.

## 14. Preguntas para el director (rumbo)

**1. ¿A quién lleva el jugador?**
- **a) ★ A cualquier persona de su castro, y además una puede ser «la suya».** Al empezar, el jugador elige a una persona del grupo fundador y puede ajustarla dentro de lo plausible: aspecto, nombre de la lista documentada y algún rasgo. Es su personaje (0014 §2), pero vive en el mundo con las mismas reglas que los demás. Puede llevar a cualquier otra cuando quiera. Si la suya muere, elige a un hijo o una hija, como en *Crusader Kings*, o sigue como organizador.
- b) Solo a su personaje creado, como en *Kingdom Come* o *Mount & Blade*; las demás personas son solo de la simulación. Es más sencillo, pero pierde el «una persona concreta del mundo, en cualquier momento» de la visión.
- c) A cualquiera, sin personaje propio. Es fiel a la visión, pero deja fuera lo que pidió en 0014 §2.
- _En qué me apoyo:_ la visión («una persona concreta del mundo», «en cualquier momento») y 0014 §2 («crear su personaje»). La a junta las dos cosas.

**2. ¿Cuánto se juega el trabajo a mano?**
- **a) ★ Gestos sencillos y sin fallo, y «seguir con la tarea».** El resultado lo dan la habilidad y el estado de la persona. El jugador pone las decisiones: qué, con qué, a qué ritmo, con quién y cuándo parar.
- b) Minijuegos de destreza que cambian el resultado, como la forja o la alquimia de *Kingdom Come*. Es más jugable de cerca, pero entonces el jugador sabe más que la persona, y su maestría (0009, 0017) pesa menos.
- c) Solo automático: la persona trabaja sola y el jugador mira y decide. Es el más barato, pero el menos físico.
- _En qué me apoyo:_ la maestría de cada persona (0009, 0017), la capacidad por fuerza y destreza (0015 §5 y §7), y que el realismo pide que una hilandera torpe no hile bien por mucho que el jugador sea hábil.

**3. ¿Cómo se influye desde una persona?**
- **a) ★ Solo con lo que puede esa persona.** Su trabajo, su ejemplo, su peso en la asamblea y lo que consiga hablando, como buscar apoyos antes de votar. Mientras la llevas, la voz del organizador no está; al subir, vuelve.
- b) La persona conserva además la voz del organizador. Es más fácil, pero la convierte en «la elegida» y rompe el «uno más».
- c) Desde una persona no se influye en la asamblea; solo se vive.
- _En qué me apoyo:_ 0018 §4 (cada casa pesa según su edad, prestigio y parientes) y §10 (influir, no decretar). La a da a cada vista su manera de influir, y bajar tiene sentido estratégico.

## 15. Riesgos

| Riesgo | Qué lo haría aburrido o falso | Cómo se evita |
|---|---|---|
| **Tedio** | Trabajar de verdad, a tiempo de juego, es repetitivo | «Seguir con la tarea» y «dormir»; la escala de P50, ajustable; la recompensa de bajar está en la información y en la influencia, no en repetir gestos |
| **La persona como superpoder** | La persona llevada no se cansa, siempre rinde o sabe todo | Las mismas reglas de cuerpo, habilidad y conocimiento; la prueba «llevar sin desviarse no cambia nada» |
| **Doble influencia** | Organizador y persona a la vez | Una sola voz a la vez (pregunta 3) |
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
