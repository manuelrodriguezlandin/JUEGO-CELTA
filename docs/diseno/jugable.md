# ¿Es jugable lo que hemos diseñado? · mapa de mecánicas, bucle y huecos

_Roi (jugabilidad), 28-12-2026. Encargo de Breogán tras la prueba del director: «¿todas las mecánicas que hablamos y están escritas son realmente jugables, tienen coherencia y un outcome en el juego? Según lo que he probado, no se puede hacer nada como tal, el ecosistema no se sincroniza, no hay acciones». En paralelo: Uxía juega el texto (`docs/qa/qa-jugable.md`) y Antía audita lo que llega a Unreal (`docs/qa/unreal-sincronia.md`). La auditoría de Antía (rama `claude/antia-sincronia`) llegó a tiempo y la uso en §2, §3 y §5. La de Uxía aún no: cuando llegue, rehago el §4.2 y los huecos de Una vida. Lo que queda marcado «a confirmar con Antía» es mi lectura del código._

---

## 0. En una frase (para el director)

Tienes razón, y lo he contado. Según los diseños y tus decisiones, el jugador debería poder hacer **75 cosas** (otras 4 las hace el castro solo, como debe ser):
- **33 se pueden hacer con un botón o una tarjeta y su resultado se ve**, aunque en 3 casi no se nota.
- **19 solo se pueden hacer escribiendo una orden.** En Unreal, en una caja que solo sale con el panel de Zonas abierto; en Una vida no hay caja, así que no se pueden hacer de ninguna manera (Antía).
- **5 se pueden dar y no hacen nada.**
- **18 están diseñadas, muchas decididas por ti, pero no hay forma de hacerlas.** Una de ellas son los siete verbos para intervenir en los pleitos. El núcleo calcula bien las cadenas (la leña da calor, el calor da descanso y el descanso da trabajo), pero el jugador **no ve la cadena**: cada eslabón sale en una pantalla distinta, días después, y en Unreal casi ninguno tiene escena. Propongo no añadir nada nuevo. Primero, que cada botón que ya existe **se note al día siguiente**. Después, que los verbos que ya decidiste (mediar en los pleitos, la yunta, la obra común) **existan de verdad**.

---

## 1. Cómo lo he medido

- **Diseños:** `docs/diseno/` (modos de juego y mando, asamblea, economía y despensa, conflictos y robo, guerra, monte, construcción, gente de fuera, conversación, primera persona, objetos y habilidades), `vision.md` y las decisiones 0014–0098.
- **Núcleo:** los tipos de orden de `orders.hpp`, frente a los sistemas que los reclaman. Una orden «diseñada» que nadie reclama da `kNoSystemYet`; una norma aprobada que nadie aplica sale como «esta versión todavía no la aplica».
- **Texto:** he jugado 7 años de `galsim_texto --seed 42` con las tarjetas, eligiendo siempre «1» y con «seguir hasta aviso» (copia en el borrador). Salen **unas 9 paradas por año: 4 asambleas, 1 robo y 1–2 avisos de comida; el resto son la meta y los sitios**. Entre dos asambleas pasan unos 90 días con 1 o 2 paradas. El castro sobrevive los 7 años sin que yo haga nada más que aceptar lo que harían solos.
- **Unreal:** he mirado qué órdenes manda cada botón (`SendCommand`) y qué lee la escena de la foto del núcleo. Velocidades: ×1 = 120 s por día, ×2 = 15 s y ×3 = 3 s (`GalSimSubsystem.cpp`). Antía lo ha medido entero (`qa/unreal-sincronia.md`):
  - de 43 cosas que pasan en el núcleo, 17 se dibujan y siguen al núcleo, 14 a medias y 12 nada;
  - de 67 acciones del texto, 36 se hacen sin teclear (23 de 39 en El común y 13 de 28 en Una vida);
  - la caja de órdenes solo sale con el panel de Zonas abierto, y en Una vida no existe.

**Estados de la tabla:**
- **J** (jugable): se ofrece con tarjeta o botón y su resultado se ve.
- **E** (escrita): solo escribiendo la orden; el resultado sale en el texto.
- **S** (sin resultado): se puede dar, pero no hace nada o no mueve nada que se vea.
- **N** (sin verbo): diseñado o decidido, pero sin orden ni botón.
- **A** (automático): lo hace el castro solo; el jugador solo lo ve, y es así por diseño.

---

## 2. El inventario

Columnas: el **verbo** del jugador · el **sistema** del núcleo · **cómo se da hoy** (T = texto escrito, Tj = tarjeta, U = botón de Unreal, caja = la caja de órdenes de Unreal) · el **resultado** y **dónde se ve** · lo que **mueve** después · el **estado**.

### 2.1 El arranque y la fundación

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 1 | Elegir modo y persona | `LifeSystem` (0053) | T `--modo vida`; U solo con `-Vida` al lanzar | Juegas El común o una vida | Todo | E |
| 2 | Elegir el sitio de cada cabaña | `ConstructionSystem` 404 | Tj (día 0); U estacas y tarjeta | La cabaña sube en ese solar; allanar, agua y leña de invierno. **Escena: sí** | Obra → techo → frío → descanso | J |
| 3 | Elegir la meta del año | `PrestigeSystem` 752 | Tj; U tarjeta | Prestigio y confianza **al cerrar el año**: lejos, en una línea | Prestigio → mandar | J |

### 2.2 La asamblea (cuatro veces al año)

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 4 | Sondear, proponer e insistir | `AssemblySystem` | Tj con fichas «sí · no · dudan»; U tarjeta | Sale o no, casa por casa con su razón | Confianza | J |
| 5 | 100 · Techo o campo primero | Construcción y agenda | Tj | Brazos a la cabaña o al campo; `obras`. **Escena: la cabaña sube antes** | Techo ↔ siembra | J |
| 6 | 101 · Siembra de primavera | `FoodSystem` | Tj | El campo; la cosecha llega **meses después**, en la despensa. **Escena: campos** | Comida | J |
| 7 | 102 · Racionar hasta la siega | `FoodSystem` | Tj | La ración que se ve en la despensa; en la escena, nada | Hambre ↔ llegar a la siega | J |
| 8 | **103 · Pedir la yunta a Alto do Castro** | **ninguno** | Tj | **«Esta versión todavía no la aplica»** | — | **S** |
| 9 | 104 · Esfuerzo en la siega | `FoodSystem` | Tj | Horas de siega, cansancio, lo que se salva con lluvia | Siega → comida | J |
| 10 | **105 · Ayuda con Alto do Castro en la siega** | **ninguno** | Tj | **No la aplica** | — | **S** |
| 11 | 106 · Cuánto se guarda | `FoodSystem` | Tj | La reserva en la despensa | Préstamos, reserva | J |
| 12 | 107 · Siembra de invierno | `FoodSystem` | Tj | Escanda y cebada del año que viene | Comida | J |
| 13 | 108 · Bellota | Comida y zonas | Tj | Semanas de bellota; gente al robledal | Comida de invierno | J |
| 14 | 109 · Ganado que pasa el invierno | `FoodSystem` (0067) | Tj | Cabezas en `ganado`. **Escena: animales** | Leche, carne, robo | J |
| 15 | **110 · La obra común del invierno** | **ninguno** | Tj (pregunta «¿cuántos tramos?») | **No la aplica: se vota cuántos tramos de algo que no se levanta** | — | **S** |
| 16 | **111 · Roturar monte** | **ninguno** | Tj | **No la aplica** | — | **S** |
| 17 | 112 · Banquete del solsticio | `FoodSystem` | Tj | Comida que se gasta y prestigio; en la escena, nada | Comida → prestigio | J |
| 18 | 114 · Quema compartida | `MountainSystem` | Tj; la costumbre la lleva sola | Ver §2.5 | Monte | A |
| 19 | 115 · Regalo o convite a un vecino | `FoodSystem` E4a | Tj en dos pasos | Recelo del vecino y prestigio; **la vuelta, una estación después**; en la escena, nada | Robos y bodas (lento) | J |
| 20 | 116 · Hablar a favor o en contra de quien llega | `ArrivalsSystem` 940 | T `acoger`; **no para el tiempo** (Uxía) | Se queda o se va; `llegadas` | Brazos, comida | E |
| 21 | Imponer lo que perdió | `PrestigeSystem` 751 | Tj (en gris sin «Mandas») | Sale pagando mucho prestigio | Concordia | J |
| 22 | **113 · Llevar un pleito a la asamblea** | **ninguno** (fuera de `is_proposal`) | — | — | — | **N** |

### 2.3 La comida y la economía

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 23 | Pedir a una casa que preste comida | `FoodSystem` 900 | Tj «Los de X no llegan»; T `prestar` | La casa sale del rojo en la despensa; la deuda en `deudas` | Deuda → pleito | J |
| 24 | Pedir simiente prestada | 900 con cultivo | Tj «Falta simiente» | Siembra entera | Cosecha | J |
| 25 | Abrir la reserva | 901 | Tj (en la de comida); T | Comida a una casa, a cambio de prestigio | Prestigio | J |
| 26 | Pedir que perdone una deuda | 902 | T `perdonar` | La deuda se cierra | Confianza | E |
| 27 | Proponer un trueque entre dos casas | 910 | T `cambiar` (6 piezas) | Respuesta **a la semana**: «no te hizo caso» o «se ofendió» | Confianza | E |
| 28 | Mirar la despensa y las gráficas | `LarderSystem` | T; U panel | Cinco estados por casa y cosa | (lectura) | J |
| 29 | **Resolver los dilemas 200–203** (hueco de primavera, lluvia en la siega, la casa que no cumple, la boda de fuera) | **ninguno** | — | — | — | **N** |
| 30 | **Tratar con un vecino y acoger huéspedes** (E4b–d) | — (en pausa, 0098) | — | — | — | **N** |
| 31 | **Batear oro y encargar al orfebre** (0066) | — | — | — | — | **N** |

### 2.4 El trabajo: zonas, encargos y mando

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 32 | Marcar una zona (leña, campo, pasto, caza, pesca, piedra) | `ZonesSystem` 700 | U botones del panel; T `zona` | Gente que va, horas y cargas; **escena: calcas en el suelo y montones**. Pero **sin zona, «donde caiga» trae casi lo mismo** (7 años: 1 101 cargas de leña en un invierno sin ninguna zona) | Leña → frío | J, **efecto débil** |
| 33 | Dejar que la ayuda marque las zonas | 700 «sugerir» | U botón | Lo mismo | Igual | J |
| 34 | Ofrecer un campo a una casa | 701 | U; T | Sí o no; **el «no» va a Novedades sin parar** | Siembra | J |
| 35 | Cambiar la gente de una zona o quitarla | 702–703 | U quitar; T | Gente y horas | — | J |
| 36 | Encargar a alguien cazar, pescar, recoger, piedra o vigilar | 710 | U «encargar» **pone media orden en la caja y hay que acabarla escribiendo**; T | Va o dice no; trae comida del monte | Despensa | E |
| 37 | **Mandar a explorar** | 710 explorar | U y T, como 36 | **Trae una frase** («Un sendero nuevo baja hacia el valle de al lado») **y nada más**: no hay mapa de lo que sabe tu gente | — | **S** |
| 38 | Mandar tras un «no» | 750 | T `mandar` (la tarjeta T5.2e está prevista) | Va, pagando prestigio | Confianza de la casa | E |
| 39 | Hacer volver a alguien | 711 | T | Vuelve al acabar el día | — | E |

### 2.5 El monte

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 40 | Quemar un trozo del monte | `MountainSystem` 720 | T `quemar` | El monte reabre, hay más pasto y el fuego puede escaparse; en el texto. **Escena: no hay fuego de quema** | Pasto → leche; escape → tejados | E |
| 41 | Pedir a una casa que queme o roce su campo | 721 | T `encargo … quemar` | El campo reabre | Cosecha | E |
| 42 | Abrir una senda | 722 | T | Minutos de camino: **no se ven** | Horas de trabajo | E |
| 43 | Dejar que se cierre | — | — | `monte`; en la escena, en parte (a confirmar con Antía) | Campos y pasto | A |

### 2.6 Las obras

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 44 | Sugerir una obra a una casa (cabaña, abrigo, reparar) | `ConstructionSystem` 400 | T `sugerir-obra` | Obra nueva. **Escena: sube** | Techo | E |
| 45 | Prioridad, quién dirige, pausar o dejar | 401–403 | T | Ritmo de la obra | Brazos | E |
| 46 | **Trazar en el libro de planos** (muralla, foso, granero, «bloque a bloque») | — (Parte A de `construccion.md`) | — | — | — | **N** |
| 47 | **Pedir la ayuda de otras casas en la obra (*roga*)** | — (órdenes 410–419 sin reservar) | — | — | — | **N** |
| 48 | **Fabricar herramientas** (visión: su calidad según quién las hace) | — | — | — | — | **N** |

### 2.7 La defensa y el robo

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 49 | Poner la postura: tranquilos, atentos o peligro | `NeighbourSystem` 800 | T `postura` | Menos robos y menos leche; confianza | Ganado | E |
| 50 | Dar un papel en el plan de defensa | `ConflictSystem` 801 | T `papel` | **4 de los 9 papeles no hacen nada** (avisa, puerta, ganado y refugio: «sin efecto aún», P1326) | Quién sale | E, **en parte S** |
| 51 | Perseguir: ya, juntar gente o dejarlo | 802 | Tj (rama `claude/tarjetas-robo`); U botones | Alcance, choque, heridas; en el texto. **Escena: la partida sale; huellas** | Heridas → brazos | J |
| 52 | En el encuentro: pelear, hablar, asustar o dejar | 803 | Tj; U | Igual. **Escena: la pelea no se ve** (0086 pide «verla y decidir») | Igual | J |
| 53 | Si sueltan el ganado: dejarlos ir o ir tras ellos | 803 | Tj plegada; U | Igual | Igual | J |
| 54 | Averiguar el robo: acusar, pedir ver el ganado, preguntar o dejarlo | 826–829 | U pestaña Robos; T `robos` | Se sabe o no, e injurias; en el panel. En la escena solo se ve irse a quien pregunta | Pleito con el vecino | J |
| 55 | Ir a por el ganado a su castro | 804 | U botón; T | Vuelve o no; heridos | Confianza | J |
| 56 | **Proponer una incursión o una venganza** (P506) | — (834 sin sistema) | — | — | — | **N** |

### 2.8 Los conflictos dentro del castro

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 57 | **Escuchar, mediar, dar la razón, zanjar, pagar, convidar o mandar que se cumpla** (0060 29c: «influir siempre en un conflicto, zanjarlo desde "Te siguen"») | **ninguno** (820–825 sin sistema) | — | Los pleitos siguen su curso solos y salen en Novedades | Concordia | **N** |
| 58 | **Pedir a quien se va que se quede, o ayudarle a irse** | — | — | Solo el aviso «hablan de irse» | — | **N** |
| 59 | **Proponer una boda entre dos casas enfrentadas** | — | — | — | — | **N** |

### 2.9 La gente

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 60 | Nacer, casarse, enfermar, morir, el duelo | Demografía, necesidades, agenda | — | En el texto; **en la escena, sin parto, cama, duelo ni entierro** (a confirmar con Antía) | Brazos, ánimo | A |
| 61 | Los huérfanos (0018) | Demografía | — | En el texto | — | A |
| 62 | Bajar a una persona y volver | 600–606 en El común | T `llevar`; U Tab o doble clic | Vives su día | — | J |

### 2.10 Una vida

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 63 | Seguir con la tarea, hacer otra o ir a un sitio | `AgendaSystem` 600 | U rueda; T | Tu franja cambia; **lo que dejas se nota poco** («se escaquea», P389, sin consecuencia que yo encuentre) | Obra, comida | J, **efecto débil** |
| 64 | Comer o no comer | 601 | T | Hambre propia | Ánimo | E |
| 65 | Dónde dormir o velar | 602 | T; U en parte | Descanso | Trabajo | E |
| 66 | Hablar: cómo estás, pedir ayuda, cuídame | 603 | U «hablar»; T | Responde; a veces ayuda | Confianza | J |
| 67 | Responder a una charla | 607 | U botones; T | Compromiso o confianza; **la mayoría no pesa** (Uxía: 90 charlas en un año) | Visitas, obra | J, **efecto débil** |
| 68 | Mojarse o ir a secarse | 604 | T | Frío, catarro | Salud | E |
| 69 | Fijar una rutina | 605 | T | Las franjas de después | — | E |
| 70 | Pedir, devolver o perdonar un préstamo; responder a quien pide | 903–906 | U responder; T pedir | La comida de tu casa | Deuda | J |
| 71 | La mesa del trueque: ofrecer, tantear, aceptar | 912–915 | T `mesa` | El trato | Comida, confianza | E |
| 72 | Encabezar la partida de un robo | 802–803 en Una vida | U; T | Como 51–53 | Igual | J |
| 73 | **Hablar por quien llega** | 942 sin sistema | — | — | — | **N** |
| 74 | **Votar con tu persona en la asamblea** | — | — | — | — | **N** |
| 75 | **Trabajar con tus manos** (cada golpe de hoz cuenta; destreza, P70) | — | U: andas con WASD, pero **andar no hace nada en el núcleo** | — | — | **N** |
| 76 | **Coger y dejar cosas; el inventario** | — | — | — | — | **N** |
| 77 | **Luchar en primera persona** (0054 §3, 0085 §4) | — | — | — | — | **N** |
| 78 | **Ambiciones, historietas y misiones de persona** (0054 §4) | — (las peticiones de ayuda, P546, sí) | — | — | — | **N** |

### 2.11 Las habilidades

| # | Verbo | Sistema | Hoy | Resultado y dónde se ve | Mueve | Estado |
|---|---|---|---|---|---|---|
| 79 | **Elegir las ventajas de cada nivel** (0017: maestría en diez niveles con ventajas a elegir) | — (`SkillsSystem` sube solo) | — | El nivel, en `oficios` | — | **N** |

### 2.12 La cuenta

| Estado | Cuántas | Cuáles |
|---|---|---|
| **J**, jugable con resultado visible | **33** (3 con efecto débil: 32, 63 y 67) | 2–7, 9, 11–14, 17, 19, 21, 23–25, 28, 32–35, 51–55, 62, 63, 66, 67, 70 y 72 |
| **E**, solo escribiendo | **19** | 1, 20, 26, 27, 36, 38–42, 44, 45, 49, 50 (con 4 papeles sin efecto), 64, 65, 68, 69 y 71 (las cinco de Una vida, imposibles en Unreal) |
| **S**, se da y no hace nada | **5** | 8, 10, 15, 16 (cuatro propuestas de la asamblea) y 37 (explorar) |
| **N**, sin verbo | **18** | 22, 29–31, 46–48, 56–59 (el 57 junta siete verbos de los pleitos) y 73–79 |
| **A**, automático (no es un hueco) | 4 | 18, 43, 60 y 61 |
| **Total** | **79** | 75 que debería hacer el jugador y 4 automáticas |

**En proporción: de lo que debería hacer el jugador, el 44 % se juega con botones; el 25 % se puede hacer, pero escribiendo; y el 31 % no hace nada o no existe.** De las 33 jugables, 16 son de la asamblea y de la comida: decisiones de cada estación, no de cada minuto.

---

## 3. El ecosistema: la cadena se calcula, pero no se ve

El núcleo sí está conectado: cada flecha de abajo es una regla programada y medida. El problema es que el jugador ve los eslabones sueltos, días después y en pantallas distintas. Ninguna línea le dice «esto pasó por aquello».

| Cadena (el núcleo la calcula) | Dónde se ve cada eslabón hoy | Dónde se rompe para el jugador |
|---|---|---|
| **Leña:** zona o «donde caiga» → leñera → fuego de cada casa → frío de anoche → descanso → trabajo de la obra y de la siega → comida | Leñera: la escena y `despensa lena`. Fuego pobre: `gente`. Descanso: la ficha de la persona. La obra lenta: `obras`, sin causa | Nadie dice «la obra va lenta porque durmieron con frío». Y sin zona se trae casi lo mismo: **el verbo no cambia la cadena** |
| **Techo:** sitio y norma 100 → cabaña → dónde duerme → mojarse y frío → catarro → mal de pecho → cama → alguien que cuida → menos brazos → a veces, muerte | Cabaña: escena (sube). Cama y catarro: el texto. Muerte: parada | La muerte para el tiempo, pero **no dice que venía de dormir al raso** ni qué podías haber hecho |
| **Comida:** siembra (101, 107) → campos → tiempo del año → siega (104) → despensa → ración (102) o préstamo (900) → hambre → ánimo y muerte → prestigio | Campos: escena. Despensa: panel (buena). Hambre: tarjeta | El eco llega **3–6 meses después** de votar la siembra; nadie te lo recuerda: «sembrasteis poco mijo en abril» |
| **Ganado:** 109 → rebaño → leche y carne → robo (postura) → persecución → heridas y secuelas → brazos; reclamación → pleito → concordia | Animales: escena. Robo: tarjeta. Pelea: solo texto. Secuelas: `gente` | La pelea no se ve, y el pleito que nace del robo **no tiene verbo** (§2.8) |
| **Monte:** trabajar o no un campo → etapas → campo cerrado → menos cosecha; quema → pasto → leche; escape → tejados | `monte`, en el texto | En la escena, la quema y el escape no existen; quemar solo se puede escribiendo |
| **Confianza y prestigio:** casas bien → confianza → rango → mandar e imponer; la asamblea vota por la confianza | Barra: rango y prestigio | Se ve el número, pero no qué lo movió hoy |
| **Vecinos:** regalo o convite → recelo → menos robos; bodas → parentesco | `postura`, `robos` | Una estación de retraso y ninguna escena |

**Y en Unreal, además, la escena va un día por delante** (Antía, §4.1). La foto de cada día lleva el estado del final de ese día y se enseña desde el alba:
- la leña del día ya está en el montón antes de que nadie salga a cortarla;
- la capa de barro sale antes de que lleguen quienes la ponen;
- quien muere por la tarde desaparece por la mañana.

Es literalmente «no se sincroniza»: el efecto se ve antes que la causa. Arreglarlo cuesta 1,5 días y no toca el núcleo.

**Conclusión:** «el ecosistema no se sincroniza» no es, en el núcleo, un fallo de lógica, sino de **eco**. A cada consecuencia le faltan su porqué a la vista y su momento.

---

## 4. El bucle del jugador, minuto a minuto

### 4.1 El común en Unreal, a ×3 (3 s por día; un año ≈ 18 min)

| Reloj | Qué hace | Qué ve cambiar | ¿Se rompe? |
|---|---|---|---|
| 0:00–0:30 | El día 0: la tarjeta de las cabañas (1–2 clics), la meta y la asamblea de mañana | Estacas, la gente que llega | Bien desde las tarjetas (0098) |
| 0:30–4:30 | **Corre la primavera** (90 días). Puede marcar zonas (botones), encargar (media orden escrita) o llevar a alguien | Gente que va y viene, cabañas que suben, campos sembrados | **Sin acción:** nada le propone hacer algo. Hay 1 o 2 paradas en 4 minutos. Lo que puede hacer no cambia casi nada (zonas, §3) o hay que escribirlo |
| 4:30 | La víspera de la asamblea: elige con tarjetas | El resultado, casa por casa | Bien. Pero **el efecto llega meses después** y 4 de las 15 propuestas no hacen nada |
| una vez al año | El robo de noche: tarjeta, partida | La partida sale, las huellas | **A ×1–×3 el robo no para el reloj: a ×3 hay unos 3 segundos para contestar** (Antía, §4.2). La pelea no se ve, y el pleito que deja no tiene verbo |
| 1–2 veces al año | «Los de X no llegan»: prestar | La casa sale del rojo en la despensa | Bien: es el mejor bucle corto que tenemos |
| siempre | Muertes, mal de pecho | Para el tiempo | **10 de cada 40 paradas no piden nada** (Uxía, `qa-decidir.md`) |

**A ×2 (15 s por día), una estación son unos 23 minutos, y a ×1 (120 s por día), 3 horas**, con una o dos decisiones. A ×3 el ritmo de decidir no es malo (una cada 2 minutos), pero a esa velocidad la escena pasa demasiado deprisa para mirarla. Eso es mirar, no jugar.

**Por qué vuelve hoy:** por la curiosidad de las historias (Novedades) y por la asamblea. No hay nada que perseguir a corto plazo: la meta es del año y la cuenta de prestigio, de la estación.

**Lo que hace un *Age of Empires* o un *Manor Lords* y aquí falta:**
- un verbo cada pocos segundos, con respuesta inmediata en la escena (eliges, mandas y la gente va);
- un objetivo cercano a la vista (la leña para el invierno, la casa antes de la lluvia);
- la causa pegada al efecto.

El realismo no impide nada de eso. Una casa puede decir «no» igual de rápido.

### 4.2 Una vida (unas 45 palabras por franja en el texto; se lee bien)

| Momento | Qué hace | Qué ve cambiar | ¿Se rompe? |
|---|---|---|---|
| El alba | Lo que se espera de ti hoy | Su tarea | Bien |
| Cada franja | Seguir la tarea, cambiarla, ir a un sitio | Dónde está | **Lo que dejas casi no se nota** (63); en Unreal, andar y trabajar con el cuerpo no cuentan (75) |
| Quien se acerca | Responde (1–3 botones) | A veces, un compromiso | **La mayoría de las respuestas no pesan** (67) |
| La noche | Lee el día | Novedades de su casa | Bien |

**Por qué vuelve:** su familia y lo que le pasa. Falta lo que propuso 0054 §4: ambiciones, peticiones con consecuencia y misiones (78).

---

## 5. Los huecos, por lo que más nota el jugador

### 5.1 Mecánicas sin verbo (N), ordenadas

1. **No puedes hacer nada con la gente directamente en la escena** (El común). Hay que seleccionar a alguien o un sitio y pedirle algo con dos clics. Los verbos existen (encargo 710, zona 700, llevar), pero «encargar» deja media orden en una caja. Es lo primero que intenta quien viene de *Age of Empires*. **Pregunta 68.**
2. **Los pleitos entre casas no se pueden tocar** (57–59). Salen en Novedades y siguen solos, aunque decidiste «influir siempre» (0060). Es el hueco más grande entre lo decidido y lo programado.
3. **En Una vida, en Unreal, 15 acciones no se pueden hacer de ninguna manera** (Antía, §2.2): rutina, comer poco, esperar, la mesa del trueque, pedir y devolver un préstamo… No hay botón ni caja.
4. **Trabajar con tus manos en Una vida** (75): en primera persona, andar y dar golpes no cuenta.
5. **Los dilemas** (29): estaban en el contrato del primer año y nunca se hicieron.
6. **Construir libre** (46–48): planos, murallas y herramientas, de la visión. Es grande y mecánica nueva: queda para después de la prueba del primer año (0098).

### 5.2 Verbos sin resultado visible (S, y los J con efecto débil)

1. **Cuatro propuestas de la asamblea se votan y no hacen nada** (8, 10, 15 y 16). Se votan cada año y el texto lo confiesa: «esta versión todavía no la aplica». Es una decisión falsa, la peor para la confianza del jugador.
2. **Marcar zonas casi no cambia nada** (32): «donde caiga» trae lo mismo. El verbo diario de El común no tiene peso.
3. **Explorar trae una frase** (37) y no descubre nada.
4. **Los papeles de defensa que no hacen nada** (50).
5. **Las charlas que no pesan y la tarea que dejas** (63, 67).

### 5.3 Resultados que no mueven nada más, o que no se ven

1. **La escena va un día por delante** (Antía, §4.1): se ve el resultado antes que el trabajo.
2. **Sin escena en Unreal** (Antía, §1):
   - el monte que vuelve, la quema y el fuego que se escapa;
   - las heridas, el hambre y el frío;
   - la asamblea reunida (salvo en primavera), los vecinos y los ladrones;
   - la comida, los préstamos, el trueque y el regalo;
   - el humo sale aunque la casa no tenga fuego.
3. **Ecos tardíos sin recordatorio:** la siembra (meses), el regalo (una estación), la meta (un año).
4. **La causa no acompaña al efecto:** la muerte, la obra lenta, la casa en rojo (§3).
5. **Paradas que no piden nada:** 10 de cada 40.

---

## 6. Orden de trabajo propuesto

> **28-12, tras 0100 y 0101:** este orden queda sustituido por el de [`dominar-el-castro.md`](dominar-el-castro.md) §5, que deja solo lo de dentro del castro. Se conserva como contexto: sus puntos 1–3, 5, 7–9 y 12 siguen dentro de ese plan.

**Regla:** respeta 0098. No hay mecánicas nuevas, y las tarjetas son la forma de decidir. Se trata de que **lo que ya existe se pueda hacer y se note**. Lo que pide sacar algo de la pausa va a la pregunta 71.

| Orden | Qué | Por qué primero | Quién | Criterio |
|---|---|---|---|---|
| 1 | **Arreglos rápidos de Unreal que dicen «no se sincroniza»** (Antía, §4): la escena aplica lo que cambia cuando lo hace su franja (no al alba; 1,5 días); el robo para el reloj como una tarjeta (0,5); la caja de órdenes también en Una vida mientras faltan botones (0,5); el humo según el fuego de la casa (0,25) | Son fallos, no diseño, y cuestan menos de 3 días | Antía, en el PC | La leña llega al montón en la velada; el robo espera tu respuesta; nada de Una vida es imposible |
| 2 | **Quitar de la asamblea las cuatro propuestas que no hacen nada** (103, 105, 110 y 111) hasta que se apliquen (P1819) | Es un fallo: no se ofrece lo que no hace nada. Una hora de trabajo | Antía | 0 opciones con «todavía no la aplica» |
| 3 | **Que el juego diga la verdad** (arreglos, P1824–P1828): `obras` y el parte dicen la causa verdadera de lo que frena (gente, material, estación u otra obra); si dice «falta material», traerlo adelanta la obra; los textos que no cuadran (el regalo «han puesto: .», la tarjeta del ganado fija en 18·36·24·12, `dirige` que dice «Hecho» y se rechaza, `quemar` contra su ayuda) | La jugadora obedece al juego y el juego no responde (`qa/qa-jugable.md` n.º 3, 8 y 9). Son fallos, no diseño | Antía; Roi, los criterios | Los de P1824–P1828 |
| 4 | **El peligro y lo que paga jugar** (preguntas 73 y 74; antes, P1829): primero medir si se cumple lo ya decidido en 0016 (una escasez cada 5–7 años, una mala grave cada 10–25, +30–150 % de muertes en el año malo, crecimiento ≈ 0 % a largo plazo); después, lo que diga el director | Uxía: «si nada puede salir mal, nada de lo que haga importa». Sin esto, el eco (5), los botones (7) y la frecuencia de la 72 no cambian la sensación | Roi mide con Antía; Iria, las horquillas | P1829; lo demás, según 73 y 74 |
| 5 | **El eco de cada botón** (P1820, P1821): al día siguiente de elegir, una línea arriba de las Novedades con lo que cambió y por qué («Por tu préstamo, los de Burnus comen entero»), y la cámara al sitio si es de la escena | Responde a «no pasa nada» sin tocar las reglas. Es una vista del texto (una sola voz) | Antía; Iria, las frases | **JG1**: cada botón de las cinco paradas tiene su eco en ≤ 1 día |
| 6 | **La medida de las decisiones falsas** (P1820, JG2): en una copia, cada botón frente a «si no decides», 30 días después | Saber qué botones no cambian nada antes de que lo descubra el director | Antía (como TJ4); Roi lee | **JG2**: ≤ 10 % de botones con el mismo resultado que no decidir; los que salgan iguales, revisados uno a uno |
| 7 | **Parada 5 de 0098 (encargos y zonas) con selección en la escena:** clic en una persona → la tarjeta T5.1 con sus encargos (quién, qué, dónde, días) y su «no» seguro; clic en el suelo → «marcar aquí» sin abrir antes el panel; «Mandar» en el «no». **Nada en la caja de texto** | Es «hacer algo con las manos» con verbos que ya existen. Antía lo cuenta en 4–6 días con el resto de botones de El común (obra, postura, papel, acoger, quemar) | Antía y Xoán; Roi, los menús | 0 órdenes escritas para encargar; ≤ 2 clics |
| 8 | **Que la zona pese** (P1822): en la tarjeta de la leña o del campo, lo que trae con zona y sin ella, con las cifras del núcleo; si la diferencia es pequeña, se dice. **Medir primero** si «donde caiga» debe traer menos (0059 decía que sí y lo medido no) | Es el verbo diario y hoy no se nota | Roi mide; Antía | La tarjeta dice la diferencia real; si es < 10 %, P de equilibrio aparte |
| 9 | **Las paradas que no piden nada** (muertes y mal de pecho) siguen parando, porque son «lo grave» de 0078, pero llevan su causa en una línea («dormía al raso desde la lluvia de octubre») y lo que se puede hacer ahora (la casa en duelo, quien queda solo), con un botón; si no hay nada que hacer, «Seguir» | Hoy, 10 de cada 40 paradas no ofrecen nada | Antía; Iria, las frases | 0 paradas sin botón ni causa en El común |
| 10 | **Las escenas que faltan para las cinco paradas:** la pelea del robo (0086, 54a), la partida que vuelve y los ladrones en las huellas (4–6 días); después, el monte y la quema (5–8) | Lo que se decide en tarjeta se tiene que ver | Antía y Xoán, en el PC | Prueba en el PC |
| 11 | **Prueba de juego con tareas** (P1823): en cada demo, tres encargos al jugador («que no falte leña en invierno», «que ninguna casa pase hambre hasta la siega», «recupera una vaca robada»); se mide si lo consigue y con cuántos clics | Prueba que hay bucle, no solo pantallas | Uxía, primero en el texto | 3 de 3 conseguidas sin escribir |
| 12 | Según la 71: **los verbos ya decididos sin programar**, primero mediar y zanjar los pleitos (57) y después las cuatro propuestas del punto 2 | Lo decidido que el jugador ya ve pasar | Antía | Sin `kNoSystemYet` en lo que se ofrece |

Los puntos 1–3 y 5–9 caben en la pausa de 0098: son arreglos y vistas. El 4 aplica lo decidido en 0016 (P1829) y el resto espera a las preguntas 73 y 74. **El peligro va antes que la frecuencia de decisiones (72):** más decisiones por minuto sin nada en juego no cambian nada (Uxía). El 10 es la capa de Unreal de las paradas. El 12 depende del director (71). Sin medir: los días son de Antía y salen de su auditoría.

---

## 7. Riesgos

- **Un eco de más es ruido:** una línea por botón y por día, como mucho 2 en las Novedades (0098, 65a).
- **El eco no puede chivar lo que el castro no sabe** (el ladrón, la cosecha exacta): sale de lo que se sabe, como la tarjeta (condición de Iria).
- **JG2 puede dar muchos botones «iguales»**, porque a menudo lo sensato es lo que harían solos. Si no hay diferencia a 30 días ni a la siega, se mira a un año antes de tocar nada.
- **Control directo tipo *Age of Empires*:** choca con «el gestor influye, no decreta» (0018 §10) y con el mando de 0054. Por eso va a la pregunta y no lo decido yo.

---

## 8. Preguntas para el director (en `pendientes.md`)

68. Qué acciones directas esperas en el mundo (★ b: las dos, clic en persona o sitio para encargar y ordenar).
69. Qué es para ti «el ecosistema se sincroniza» (★ b: lo que haces mueve el mundo y lo ves con su porqué).
70. Qué bucle quieres primero (★ a: una estación de El común).
71. Los verbos que ya decidiste y no existen (★ a: hacerlos antes que nada nuevo).
72. Cada cuánto quieres tener algo que hacer en El común (★ a: cada 1–2 minutos de reloj, también a ×1 y a ×2). Va después de la 73 y la 74.
73. Qué pone en juego el castro si no haces nada (★ b: lo de 0016 y el frío, la enfermedad y los vecinos con daño de verdad; la dificultad elegida al empezar decide cuánto aprieta, dentro de las horquillas de la historia).
74. Cómo se gana la confianza y el prestigio (★ b: solo por lo que sale bien; insistir y acertar devuelve lo perdido; `imponer` al alcance de quien juega bien).

---

## 9. Provisionales de detalle (P1819–P1829; 0020 §2; sin medir salvo lo dicho)

| N.º | Qué |
|---|---|
| P1819 | Las propuestas 103, 105, 110 y 111 salen del menú y de las tarjetas de la asamblea hasta que un sistema las aplique. No se ofrece un voto que no hace nada |
| P1820 | Criterios **JG1** (eco: cada botón de las cinco paradas tiene un cambio visible en ≤ 1 día de juego, con su causa) y **JG2** (≤ 10 % de botones con el mismo resultado que «si no decides» a 30 días, medido en copia como TJ4; los iguales se listan) |
| P1821 | «Lo que ha cambiado»: la primera línea de las Novedades del día siguiente a una decisión dice su efecto y su porqué (una por botón, como mucho dos al día); sale del núcleo, como la tarjeta |
| P1822 | Las tarjetas de zonas y encargos dicen lo que se gana con la zona frente a «donde caiga», con la cifra del núcleo; antes, Roi mide la diferencia de leña, comida y horas |
| P1823 | La prueba de juego con tres tareas por demo (Uxía en el texto, el director en el PC); el inventario del §2 se rehace en cada cierre, y nada nuevo entra si no es J |
| P1824 | **La causa verdadera de lo que frena:** `obras`, la ficha y la línea del parte de la obra parada dicen lo que de verdad la limita hoy (gente en la obra, material, estación, otra obra), desde `stall_reason`; «falta material» solo si traerlo la adelanta. Criterio **OB1**: en una copia, dar a la obra lo que dice que falta la acaba antes que no darlo en ≥ 80 % de los casos (`qa/qa-jugable.md` n.º 21) |
| P1825 | **Traer material adelanta la obra:** cuando el montón es lo que frena, cada carga que llega se nota en la obra en ≤ 2 días (OB2: con las 218 cargas del n.º 21, las cabañas acaban antes que en el control, no igual o más tarde). Si se mide que el material casi nunca frena, se arregla el texto (P1824) y no la regla |
| P1826 | **El regalo dice lo que pone cada casa:** nunca «han puesto: .»; si nadie ha puesto nada, se dice («Nadie ha puesto nada todavía») |
| P1827 | **La tarjeta del ganado de `despensa` da las mismas cabezas que `ganado`** (hoy, 18·36·24·12 fijo en todas las semillas y días); una sola cuenta |
| P1828 | **Ninguna orden dice «Hecho» y luego se rechaza:** `dirige` se comprueba al escribir, como las demás (P686); `quemar` hace lo que dice su ayuda o la ayuda dice que se lleva a la asamblea, y las dos cosas a la vez. El sondeo que dice «Va justo · dudan 8» en todas las propuestas se revisa: si es un fallo, se arregla aquí |
| P1829 | **Medir lo decidido en 0016 antes de tocar nada:** 100 partidas de 50 años sin jugador (y la misma tanda con «lo que harían sin ti»): escasez cada 5–7 años, mala grave cada 10–25, muertes del año malo +30–150 %, crecimiento a largo plazo ≈ 0 % (`crisis-demograficas.md`). Si no se cumple, es calibración pendiente de una decisión ya tomada, no diseño nuevo; el resto del peligro espera a la 73 |
