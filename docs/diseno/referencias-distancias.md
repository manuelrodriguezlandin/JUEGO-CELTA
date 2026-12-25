# Distancias frente a las referencias · *Manor Lords*, *Mount & Blade*, *Total War* y *Kingdom Come: Deliverance II*

_Estado: **análisis de Roi (jugabilidad), 21-12-2026**, por el encargo de [0082](../decisiones/0082-a-tope-calidad-profesional-y-unreal-rapido.md) §4. Parte de [0052](../decisiones/0052-dos-modos-de-juego-referencias-y-ritmo.md) (referencias por modo) y [0081](../decisiones/0081-preparar-unreal-en-la-nube.md) (Unreal desde la nube). La referencia de la persona sigue siendo *Kingdom Come: Deliverance II* mientras el director no responda la pregunta 45._

_Cómo leerlo:_
- **Referencia no es copia** (0052): se toman criterios de diseño, nunca arte, menús, nombres ni recursos.
- Lo que digo de los juegos de referencia es **lo publicado de ellos, sin verificar jugándolos**, como en `modos-de-juego.md` §6. No he buscado en la web: está escrito de memoria de oficio y conviene comprobarlo jugando.
- **Coste a ojo**, en semanas de una persona y **sin medir**: bajo (≤ 1), medio (1–4), alto (1–3 meses), muy alto (> 3 meses). En Unreal, el coste es sobre el plan de `demo-unreal.md` y las 25 semanas de Antía (§13).
- **¿Mecánica?** «Sí» quiere decir que el jugador lo notaría como regla nueva: va al director (CLAUDE.md, «autonomía»). «Detalle» es provisional (0020 §2). «No» es presentación o técnica.
- Esta tabla **pone al día** `modos-de-juego.md` §6.1 y §6.2 (del 16-12): desde entonces ya existen las zonas, los encargos, la leña, el mando, los conflictos, el robo perseguido, el monte, la despensa y las charlas con tema.

---

## Resumen en una página (para Breogán y el director)

**Dónde estamos cerca:** en lo que no se ve. El núcleo ya tiene lo que en *Manor Lords* es más difícil de hacer bien: gente que trabaja sola y con su razón, comida con horquilla y semáforo por casa, leña que se gasta, un monte que vuelve, un pueblo que discute en la asamblea, robos que se persiguen y heridas que dejan secuela. En la persona, las charlas con tema, el rumor y el cuerpo (hambre, descanso, frío, mojarse, enfermar) están a la altura de lo que pide *Kingdom Come* en intención.

**Dónde estamos lejos:** en lo que se ve y se toca. Las tres distancias que más pesan:
1. **Colocar cosas en el mundo.** En *Manor Lords* la mitad del gusto es trazar parcelas, campos y caminos sobre el terreno y verlos llenarse. Aquí las cabañas van a solares que pone el núcleo y los campos son una cifra por casa. El diseño existe (`construccion.md`, libro de planos), pero la demo lo deja fuera.
2. **Ver trabajar la economía.** En *Manor Lords* cada saco y cada tronco va a hombros de alguien y se apila donde se ve. Aquí la economía cuadra al gramo, pero hoy solo se lee en texto. Faltan además las **cadenas de oficio** (herramientas, lana y tela): son la fase siguiente (0024 §3), no la demo.
3. **El cuerpo de la persona.** La fluidez, el combate y la física de *Kingdom Come* son casi todo animación y Unreal. Ese trabajo aún no ha empezado: es lo más caro de todo el proyecto.

**Lo que propongo para la demo sin alargarla (§4):** que el trabajo se vea a hombros y en montones, causas a un clic, capas del terreno al pintar zonas, la cámara de obra que pidió el director, metas del primer año y pulido de respuesta (selección, transiciones, sonido de interfaz). Unas 4–5 semanas a ojo, que salen de lo deseable de `demo-unreal.md` §2.3 y §2.4 para no mover el 16-7.

**Preguntas de rumbo (§5):** 46, colocar cabañas y campos en la demo; 47, el robo de ganado en la demo; 48, primera o tercera persona en la demo; 49, gente que llega de fuera cuando el castro va bien.

---

## 1. Gestión (El común) frente a *Manor Lords*

**Qué hace *Manor Lords* que engancha** (criterios, no contenido):
- **Organizas y miras cómo funciona.** El jugador decide dónde va cada cosa y quién trabaja en qué. Después la aldea se mueve sola y todo se ve: quién lleva qué, adónde y por qué tarda.
- **El límite son las familias, no el dinero.** Cada lugar de trabajo pide familias, y una familia que trabaja en una cosa no trabaja en otra.
- **Causas legibles.** La aprobación se desglosa (comida, variedad, leña, ropa, culto…). Un edificio parado te dice por qué.
- **El terreno importa.** Los campos tienen fertilidad por cultivo y los caminos se forman por donde se pisa.
- **Una progresión que se ve.** La aldea sube de nivel y cada nivel abre cosas; las casas se amplían.

### 1.1 Las distancias

| # | Distancia | Qué tenemos hoy | Qué haría falta | Visión e historia | ¿Mecánica? | Coste a ojo |
|---|---|---|---|---|---|---|
| G1 | **Información y causas visibles** | Muy bien en texto: el «no» de cada encargo con su razón, la asamblea casa por casa, el semáforo de la despensa con horquilla, los avisos con causa, el parte. Desde el bloque 3, Unreal recibe esas frases tal cual | En Unreal: un **«¿por qué?» a un clic** en cada cifra de la barra y de las fichas, y una **historia corta** (gráfica de 8–12 semanas) de la comida, la leña y la gente | Encaja. La información imperfecta (horquillas, 0009) se mantiene: el desglose da causas, no cifras exactas | No (presentación de lo que ya existe) | Medio en Unreal (2–3 semanas de interfaz) |
| G2 | **La economía se ve trabajar** | La leña, la piedra y la bellota se gastan y se apilan (0059); la comida va por clases (0079). En el texto se ve; en Unreal está previsto que la leñera crezca | Gente que **acarrea a la vista** (haces, cestos, piedras) entre zona y montón; montones con tamaño según el núcleo; graneros, cestos y pilas en las casas | Encaja (0014: «nada está por estar»). Sin carros: no hay prueba leída (`modos-de-juego.md` §6.1) | No | Medio (objetos en la mano y montones por escalones: 2–3 semanas entre Xoán y Antía) |
| G3 | **Cadenas de producción** | Comida (siembra, siega, ganado, leche, matanza), leña, piedra, bellota y obras con materiales. **No hay** herramientas, ni lana, lino, tela o cerámica, ni metal | Las cadenas de la visión: **herramientas que se fabrican y se gastan** (calidad según quien las hace), lana → hilo → tela, barro → cerámica, mineral → metal (más adelante). Cada eslabón es trabajo de una casa, con su habilidad | Encaja: la visión pide herramientas fabricadas. La historia limita: sin moneda ni mercado, el oficio es de la casa y el excedente va a regalos y trueque (0064). Nada de «talleres» abstractos | **Sí**, pero ya decidido el orden: «construcción y herramientas» es la fase siguiente (0024 §3) | Alto en el núcleo (2–3 meses: herramientas primero); alto en Unreal |
| G4 | **Colocar edificios y campos** | El núcleo acepta obra con sitio (orden 400, x/y, diámetro, puerta). Las zonas se marcan por sitio de una lista (0055). Los campos son superficie por casa, no formas; el monte sabe cuántos caben (`fields_fit`). El diseño del libro de planos y la ayuda inteligente existe (`construccion.md` §4–§5). La demo lo deja **fuera** (§2.3) | Para «se siente como *Manor Lords*»: **elegir sitio** de cada cabaña nueva sobre el terreno (con la ayuda que dice qué piensa la casa) y **pintar** campos y pastos como formas, con su suelo. Para la visión completa: el trazado libre bloque a bloque | Encaja: lo pide la visión (construcción libre, 0014 §5) y lo apoya la historia (castros que crecen sin plano fijo; casas por familias) | **Sí** si entra en la demo (cambia el alcance de 40a) | Elegir solar + pintar campos: medio-alto (3–5 semanas). Trazado libre: alto (2–3 meses) |
| G5 | **Fertilidad y suelo** | Rinde por cultivo y año, tiempo del año, monte que cierra el campo, quema que lo abre y pérdida de suelo (0075) | **Fertilidad por trozo de suelo** visible (capa del terreno) que cambie con el uso, el estiércol y el barbecho | Encaja; la base de rotación y barbecho la tiene Iria a medias (biblia de cultivos). Sin fertilidad «de juego» inventada | **Sí** (regla nueva de rendimiento) | Medio en el núcleo; bajo como capa si ya hay datos |
| G6 | **Metas y progresión** | Rangos del mando (prestigio 0–100, cuatro rangos), campaña tutorial aparcada (0040). Las **metas de la comunidad** de mundo libre (P439) están diseñadas pero **sin programar** | **Tres metas cada pocos años** salidas de la situación (P439), con su progreso en la barra; para la demo, las del primer año (techo antes del invierno, llegar a la siega, leña para el invierno). A largo plazo, la progresión es el castro mismo: más casas, el recinto, la casa de piedra décadas después | Encaja. Un «árbol de mejoras» o niveles que desbloquean edificios **no**: el saber está en las personas (0037) | Detalle (P439 ya es provisional) | Bajo-medio: el núcleo ya sabe quién está sin techo, la despensa y los días de leña |
| G7 | **Ritmo** | Velocidades, «hasta el próximo aviso», lo que corta el tiempo medido (§7.2 de modos), las paradas del robo y del monte. Riesgo conocido: «arriba aburre» (R18) a ▶▶▶ entre asambleas | Las **tarjetas sin pausa** de P426 (pequeñas peticiones con plazo y «lo que pasará si no dices nada»): **sin programar**. Y la **cámara de obra** a ×2–×3 (0052 §5) | Encaja | Detalle (P426) | Medio en el núcleo (2–3 semanas para 3–4 tipos de tarjeta) |
| G8 | **Interfaz** | Maquetas v4–v7 con la dirección de 0051 y 0072, iconos, barra de tres pilares, avisos con retrato. Nada aún en Unreal | En Unreal: barra fina, avisos que llevan la cámara, fichas que se abren en ≤ 0,2 s, **capas del terreno** (suelo, monte, minutos a pie, zonas), tarjetas de casa con retratos en cada zona («quién va hoy») | Encaja | No | Ya en el plan (U2–U3); las capas, medio |
| G9 | **Población y vivienda** | Demografía real (nacimientos, muertes, uniones), casas provisionales, quien duerme sin techo, mudanzas por unión, casas que **se van** tras pleitos (marcha con aviso). **No llega nadie** salvo por unión | Que la gente que llega dependa de cómo va el castro: parejas que se quedan, y, rara vez, una casa de un vecino con hambre o un pleito que pide sitio. **Viviendas que mejoran** con los años | Encaja con cuidado: inmigración frecuente por «aprobación» no tiene base; la llegada de parientes y de quien huye de un pleito es [RECONSTRUCCIÓN] plausible (sin postura de Iria aún) | **Sí** (pregunta 49) | Medio en el núcleo |
| G10 | **Orden público** | Las piezas existen: confianza por casa, rangos, conflictos A–E con su escalera de «se va», mandar e imponer con rencor, deuda vencida que abre pleito. **Falta la cifra**: la «concordia» de la barra (P435–P437) no se calcula en ningún sitio | Una **concordia** del castro con su desglose (como la aprobación de *Manor Lords*): sale de la confianza media, los pleitos abiertos, el hambre desigual y las deudas; en palabras, con el «¿por qué?» de G1 | Encaja (P435, provisional) | Detalle (ya provisional; si cambia lo que hacen las casas, sería mecánica) | Bajo-medio: es un resumen de lo que ya hay |

### 1.2 Lo que no se trae de *Manor Lords*, y por qué

- **El señor, los impuestos y el tesoro:** en un castro no hay señor ni moneda ([CONSENSO]; `territorio-del-castro.md` §7). El mando se gana (0062).
- **El árbol de desarrollo:** el saber está en las personas (0037).
- **Reclamar regiones con un botón:** el territorio sale del uso y de los vecinos.
- **Carros:** sin prueba leída en el Noroeste prerromano.

### 1.3 Lo que ya tenemos y *Manor Lords* no

Merece decirse, porque es lo que hará que el juego no parezca una copia:
- la asamblea que vota casa por casa, con su razón;
- el «no» de cada encargo;
- la ayuda entre parientes y la deuda que acaba en pleito;
- el monte que vuelve y la quema que se escapa;
- la información imperfecta (horquillas), que convierte mirar en una decisión.

---

## 2. Guerra frente a *Manor Lords*, *Mount & Blade* y *Total War*

**Qué hace cada referencia:**
- ***Manor Lords*:** milicia que sale de las familias (cada muerto es un brazo menos), equipo fabricado en cadena, tarjetas de unidad abajo, formación suelta o cerrada, cansancio y moral, el terreno cuenta; pausa en la batalla.
- ***Mount & Blade*:** luchas tú y das órdenes sencillas al grupo («seguidme», «aguantad»).
- ***Total War*:** el mapa de campaña (moverse, aliarse, preparar) y la batalla táctica en directo.

**Nuestro punto de partida** (`guerra.md`; 0058, 0060; la 4b del núcleo y del texto): la guerra es **rara y pequeña** antes de Roma. Hay vecinos con hambre, fama y parentesco, robos de noche y una partida que persigue («ya», «juntar» o «dejar»). El choque va por asaltos, con heridas y secuelas, muertes con su conflicto y su peso, postura del castro, plan por papeles, pedir ir y vigía de noche. Todo se juega por momentos y en texto.

| # | Distancia | Qué tenemos hoy | Qué haría falta | Visión e historia | ¿Mecánica? | Coste a ojo |
|---|---|---|---|---|---|---|
| W1 | **Ver el choque** | El choque se resuelve en el núcleo y se cuenta en una línea | En Unreal: la partida que sale de noche, el rastro sobre el terreno y el encuentro en el vado, **por momentos** (tarjetas) y con un plano corto del choque. Es la escala de G1 (24c) | Encaja (24c decidido) | Sí, si entra en la demo (pregunta 47) | Por momentos sin choque en directo: medio (2–3 semanas). Con choque en directo: alto |
| W2 | **Batalla en directo con tarjetas por casa** | Diseñada (`guerra.md` §5.2, §6.1: órdenes, sueltos/en línea/apiñados, moral en palabras); **nada programado** | Simulación de choque por grupos sobre el terreno real (no por asaltos), tarjetas por casa, pausa táctica | Encaja: defensa, coaliciones y Roma (24c). Antes de Roma es rara: no puede ser el bucle principal | No (ya decidido en G3–G4 de `guerra.md` §9) | Muy alto (núcleo, animación de grupo, IA) |
| W3 | **Equipo fabricado** | Las armas no existen como objetos; la fuerza sale de la gente y su habilidad (caza) | Armas como objetos de casa (P462) con calidad de quien las hace; depende de las herramientas (G3) | Encaja; lanza, jabalina, puñal y escudo pequeño (la *caetra*) con sus certezas | Sí (llega con G3, ya en el orden de fases) | Alto, detrás de G3 |
| W4 | **Moral y cansancio en el choque** | Las heridas, la noche fuera y el descanso ya pesan; la «moral» del grupo está diseñada (P465) pero el choque por asaltos no la usa en palabras | La moral en palabras («firmes», «dudan», «ceden», «huyen») en la línea del choque y en la tarjeta | Encaja | Detalle (P465) | Bajo en el núcleo |
| W5 | **Bajar a luchar** (*Mount & Blade*) | Tab y Una vida existen en el texto; en P1100, quien encabeza la persecución decide en primera persona | El combate de la persona (§3, P4) y las órdenes de voz al grupo | Encaja (18 b, 0058 26a: «el combate de la persona en Unreal con la caza») | No (decidido) | Muy alto (§3) |
| W6 | **Mapa de campaña** (*Total War*) | Vecinos como registros, distancias reales, noticias de robos entre ellos; el mapa de la comarca solo en maqueta | Mapa de la comarca jugable: rumbos, rastros, alianzas, quién está a cuántas horas | Encaja (0036) | No (fases 3–5) | Alto |
| W7 | **Las muertes pesan en la economía** | Sí, y mejor que en la referencia: cada muerto es una persona con casa, viuda, huérfanos y conflicto de peso | Enseñarlo: el duelo en el castro y la siega con menos brazos, visibles | Encaja | No | Bajo-medio (presentación) |

**Lo que no se trae:** levas por decreto, mercenarios, séquito pagado, batallas de cientos antes de Roma, formaciones romanas, guerra como bucle de botín. Todo eso choca con 23a y con la base de Iria.

**Lo que ya es mejor que la referencia:** la guerra tiene **cuentas**. Agravios, venganza o compensación, fama ante los vecinos, la escalera de «se va», heridas con secuela de por vida. *Manor Lords* no tiene esa memoria.

---

## 3. La persona (Una vida) frente a *Kingdom Come: Deliverance II*

**Qué hace *Kingdom Come* que engancha:**
- **Eres un cuerpo en el mundo.** Primera persona, animación fluida, peso, barro, el cuerpo cansado.
- **Hablar es un juego.** Cómo vas (ropa, sangre, suciedad) y tu habilidad cambian lo que te dicen. La gente comenta al pasar.
- **Combate de oficio:** pocas direcciones, parada en el momento justo, resistencia. Aprender a pelear es aprender de verdad.
- **El mundo sigue sin ti:** horarios de la gente, delitos con testigos, reputación por pueblo.
- **Interfaz mínima:** brújula y poco más.

| # | Distancia | Qué tenemos hoy | Qué haría falta | Visión e historia | ¿Mecánica? | Coste a ojo |
|---|---|---|---|---|---|---|
| P1 | **Conversación** | Charlas con tema (M2) y su ritmo, la vida de las otras casas (M2b), pleitos con lado, rumor con retraso, visitas, peticiones de ayuda y de comida, compromisos que se cumplen o salen en balde, «¿cómo estás?». En el texto, con respuestas de 2–3 opciones | Que **cómo vas** cambie lo que te dicen (mojada, herida, sucia, ropa de fiesta) y las **maneras de convencer** con la habilidad (P456, diseñadas, sin programar); **frases al pasar** que no piden respuesta; en Unreal, subtítulo con retrato y cámara de diálogo | Encaja (0052 §3, 0054 §5) | Detalle (P453–P457) | Medio en el núcleo (P456: 3–4 semanas); en Unreal, en el plan (U4) |
| P2 | **Necesidades** | Hambre (comidas contadas), descanso, frío, mojarse, catarro, mal de pecho, heridas con secuelas, cama | El **cuerpo que se ve**: barro y agua en la ropa, cojera, tos; lo que llevas encima pesa (inventario, `objetos-e-inventario.md`, sin programar) | Encaja | Detalle (el inventario sí es regla nueva, pero ya diseñado) | Medio (inventario mínimo en el núcleo); el aspecto, Xoán |
| P3 | **Fluidez** (animación, física, cámara) | Nada en Unreal aún. El plan da tercera persona en U4, el maniquí de Epic en U1 y 12 gestos en U3a | Animación de locomoción buena (arranque, giro, pendiente), gestos de trabajo propios, cámara en primera persona con el cuerpo visible, transiciones sin cortes | Encaja (0052 §3: «físicas, fluidez») | No (técnica y arte) | Muy alto: es la partida más cara y la que más mueve fechas (Antía §13: ±3 semanas solo en animaciones y caras) |
| P4 | **Combate de la persona** | Diseñado (`guerra.md` §6.3, P470); el núcleo resuelve choques por asaltos sin persona llevada | Combate en primera persona con direcciones, parada con el escudo pequeño y resistencia del cuerpo; habilidades Luchar y Lanzar (P463) | Encaja (decidido en la idea: 0054 §3; 26a lo pone con la caza) | No (decidido); las habilidades nuevas, detalle | Muy alto (2–4 meses de Unreal tras la demo) |
| P5 | **El mundo sin ti** | Agenda de cada persona por franjas, niños nunca solos, vecinos que se roban entre ellos, pleitos ajenos que oyes tarde | En Unreal, verlo: gente en su sitio a su hora (U2, ya en el plan) | Encaja | No | En el plan |
| P6 | **Reputación** | Confianza por casa y prestigio en El común; en Una vida, el lado que se sabe de ti en un pleito | **Opinión por persona** (0012 §6), sin programar | Encaja | Sí, pero ya diseñado (0012 §6) | Medio-alto en el núcleo |
| P7 | **Delito con testigos** | Los pleitos entre casas existen (A–E); el robo dentro del castro es rarísimo por diseño | Que lo que hace tu persona (un hurto, una pelea) lo sepa quien lo vio, y la asamblea juzgue | Encaja (sin guardias ni cárcel) | Sí (regla nueva) | Alto |
| P8 | **Interfaz mínima** | Diseñada (P441: brújula de lo que conoces, resistencia que aparece sola) | En Unreal (U4) | Encaja | No | En el plan |

**Lo que no se trae:** espadas largas, armaduras de placas, ballestas, caballo de viaje, ganzúas, guardar con aguardiente, alquimia con minijuego (`modos-de-juego.md` §6.2).

**Distancia de rumbo:** el diseño dice **primera persona por defecto** (`modos-de-juego.md` §5.5), y la demo hace **tercera persona** con la primera como deseable (§2.4). *Kingdom Come* es primera persona. Es la pregunta 48.

---

## 4. Para la demo de Unreal (U1–U5): lo que más la acerca a «se ve profesional»

**Criterio:** que en los primeros 10 minutos el director **entienda sin leer** qué pasa, por qué y qué puede hacer, y que todo **responda al tocarlo**. Ordenado por efecto ÷ coste. Ninguno cambia reglas: es presentación de lo que el núcleo ya calcula, salvo el 5, que es provisional (P439).

| Orden | Qué | Por qué se nota | Hito | Coste a ojo | De dónde sale el tiempo |
|---|---|---|---|---|---|
| 1 | **El trabajo a hombros y en montones:** haces de leña, cestos y piedras en la mano de quien vuelve de una zona; leñera, montón de piedra y bellota que crecen y menguan por escalones con la cifra del núcleo | Es la lección grande de *Manor Lords*: la economía se lee mirando, sin abrir paneles | U2b–U3a | 1,5–2 semanas (Xoán: 6–8 objetos propios; Antía: unirlos a la mano y escalones) | Del margen de U3a |
| 2 | **«¿Por qué?» a un clic:** cada cifra de la barra y de la ficha abre su causa en una línea, con las frases del texto (bloque 3); diseño en `demo-unreal.md` §16 | Da sensación de simulación seria y de juego honesto; es casi gratis porque las frases ya existen | U2b | 1 semana | Del cuerpo de U2b (sustituye a escribir textos nuevos) |
| 3 | **La cámara de obra** (0052 §5, decidido): al encargar o mirar una obra, «Ver cómo avanza» a ▶▶ con la gente trabajando, que vuelve sola si pasa algo | Lo pidió el director expresamente y aún no está en el plan de la demo | U3 | 1 semana | De lo deseable de §2.3 (la crónica R) |
| 4 | **Respuesta al tocar:** contorno al pasar el ratón, sonido de interfaz (Uxía, `menus.md` §13), fichas que se abren con un fundido corto, cámara con inercia y vuelo de Tab sin cortes | Es lo que más separa «prototipo» de «profesional» con menos coste | U2a–U4a | 1 semana repartida | Del margen de cada parada |
| 5 | **Metas del primer año** (P439, en versión pequeña): tres metas visibles en la barra (techo antes del invierno, llegar a la siega sin rojo, leña para el invierno) con su progreso y un cierre al pasar la estación | Da dirección al primer año y un «lo he conseguido» al final de la demo | U3 | 1 semana (el núcleo ya sabe quién está sin techo, la despensa y los días de leña) | De lo deseable (el códice L, que se queda en 3 entradas) |
| 6 | **Capas del terreno al pintar una zona:** el suelo y el monte por etapas, los minutos a pie desde el castro, y quién iría | Hace visible la decisión de dónde trabajar, que es el «colocar» que la demo sí tiene | U3 | 1–1,5 semanas | De «Mandar» e «Imponer» en Unreal (deseable; el texto ya los tiene) |
| 7 | **Las muertes y nacimientos con presencia:** la gente que se junta ante la casa, el hogar apagado de una casa en duelo, la línea en la crónica | Cada persona con nombre es lo que nos distingue; se ve barato | U3–U4 | 0,5 semanas (gestos que ya están en los 12: sentarse, estar de pie) | Del margen |
| 8 | **Una apertura de 60 segundos:** el grupo llega desde Alto do Castro con el ganado por la senda, vuelo de cámara hasta la croa y la primera tarjeta («marcad dónde va la leña») | La primera impresión; *Manor Lords* también empieza con la llegada | U5 | 1 semana | Del pulido de U5 |

**Total a ojo:** 7–9 semanas de varias personas, de las que a Antía le tocan unas 4–5. Para no mover el 16-7 salen de lo deseable de §2.3 (crónica, «Mandar» e «Imponer» en Unreal, códice más corto) y del margen de cada parada. **Sin medir:** lo confirma Antía sobre su estimación de §13. Si no cabe, el orden de la tabla dice qué se cae primero (por abajo).

**Lo que no metería en la demo**, aunque acerque a la referencia: trazado libre, cadenas de oficio, batalla en directo, combate de la persona. Cada una pasa del mes y no hace la demo más bonita en su primera hora. Las dos que podrían entrar en versión pequeña (elegir solar y el robo por momentos) son las preguntas 46 y 47.

---

## 5. Preguntas para el director (rumbo; apuntadas en `pendientes.md`)

Las cuatro cambian el alcance o el rumbo. Lo demás de este documento es detalle (provisional) o ya está decidido.

**46 · Colocar cabañas y campos en la demo**
- **Contexto:** en *Manor Lords*, colocar es la mitad del gusto. Hoy, en la demo, las cabañas aparecen en solares que pone el núcleo y los campos son una cifra; el libro de planos quedó fuera (40a).
- **Opciones:**
  - a) ★ **Elegir el sitio** de cada cabaña nueva sobre el terreno, entre los que la ayuda marca como buenos (con lo que diría la casa), y **pintar** campos y pastos como zonas. Unas 3–5 semanas más, que movería U3 unas 2 semanas si no sale de otro sitio.
  - b) Como está: solares del núcleo y zonas por sitio. Sin coste.
  - c) Trazado libre de la cabaña (forma y tamaño) y de los campos. Unos 2–3 meses más.
- **Posturas:** Roi, a, porque es lo que más se siente como la referencia por menos. Antía, Xoán e Iria **no han opinado**. Iria ya pidió solares reconstruidos sin calcar casas de piedra (R3), y eso vale para a y c.

**47 · El robo de ganado en la demo**
- **Contexto:** lo militar es uno de los tres pilares que pediste para El común. El robo y la persecución ya funcionan en el núcleo y en el texto (4b), pero en la demo están como «deseable, fuera si aprieta».
- **Opciones:**
  - a) ★ **Un robo por momentos**: la noche, la tarjeta de «ya, juntar o dejar», la partida que sale y vuelve por el terreno y el desenlace contado, sin choque en directo. Unas 2–3 semanas.
  - b) Fuera de la demo, como ahora.
  - c) Con el choque en directo y la opción de bajar a luchar. Unos 2–3 meses más: pide el combate de la persona.
- **Posturas:** Roi, a. Iria ya revisó los textos del robo y de la persecución (aptos). Antía y Xoán **sin opinar** sobre el coste en Unreal.

**48 · Primera o tercera persona en la demo** (depende de la 45)
- **Contexto:** *Kingdom Come* es primera persona, y el diseño de Una vida también (`modos-de-juego.md` §5.5). Pero la demo hace tercera persona, con la primera como deseable, porque la primera pide manos y cuerpo visibles bien animados.
- **Opciones:**
  - a) ★ **Tercera persona en la demo**; la primera llega después, junto con el combate, que la necesita igual.
  - b) Primera persona por defecto ya en U4. Unas 3–4 semanas más de animación (manos, cuerpo, gestos vistos desde dentro).
  - c) Las dos en U4, la primera sin gestos de trabajo propios.
- **Posturas:** Roi, a: una primera persona a medias se nota más que una tercera bien hecha. Xoán y Antía **sin opinar**; es su coste.

**49 · Gente que llega de fuera cuando el castro va bien**
- **Contexto:** en *Manor Lords*, si la aldea va bien, llegan familias. Hoy en el castro solo se entra naciendo o por una unión, y las casas pueden irse tras un pleito. Es para después de la demo y cambia cómo crece el castro.
- **Opciones:**
  - a) Solo nacimientos y uniones, como ahora.
  - b) ★ **Rara y con causa**: además de las uniones, de vez en cuando una pareja o una casa de un vecino (con hambre, con un pleito en su castro o pariente vuestra) pide sitio, y la asamblea decide acogerla. Depende de cómo vaya el castro (comida, concordia, fama).
  - c) Como la referencia: llegan casas con frecuencia si la concordia es alta.
- **Posturas:** Roi, b. **Iria sin opinar**: necesito su base sobre movimientos de gente entre castros antes de enviarla.

---

## 6. Riesgos

- **Querer la referencia entera.** *Manor Lords* y *Kingdom Come* son juegos de equipos grandes con años de trabajo. Si se intenta todo, la demo no llega. El orden de §4 es para eso.
- **Copiar sin querer.** Cuanto más se mire la referencia, más fácil es calcar menús o iconos. La regla de 0052 se revisa en cada maqueta (Xoán) y en cada pase (Iria).
- **La animación decide la sensación.** P3 y P4 son las distancias más caras y las que más se notan. Mientras no haya una prueba en el PC (U2b, las 6 caras y los gestos), cualquier fecha de la persona es frágil.
- **Información de más.** Un «¿por qué?» que se abre en cada cifra puede llenar la pantalla. Se queda a demanda: la barra sigue limpia (0051).
- **Lo que digo de las referencias está sin comprobar jugando.** Antes de cerrar la interfaz de U3, alguien del estudio debería jugar las dos referencias una hora con esta lista delante. Uxía, como QA.

## 7. Métricas para comprobarlo

- **Primeros 10 minutos** (U3 y U5, con el director o la QA de Uxía): ¿sabe decir qué falta en el castro y por qué sin abrir más de dos paneles? Meta: sí, en 3 de 3 partidas.
- **«¿Por qué?» cubierto:** cada cifra de la barra y de la ficha de casa tiene su causa en una línea. Meta: 100 %.
- **Tiempo muerto arriba** (R18, CH12): días a ▶▶▶ sin nada que mirar ni decidir. Se mide con lo que ya da `galsim_life_criteria` y, en El común, con un recuento nuevo de días sin aviso ni tarjeta (por escribir).
- **Respuesta:** selección y ficha en ≤ 0,2 s (U2, ya en el plan); Tab ≤ 1 s de corte.

## 8. Interacción con otros documentos

- `demo-unreal.md` §2.3–§2.5 y §3: §4 propone cambios de alcance dentro del calendario. Si el director responde 46a o 47a, Roi recalcula las paradas con Antía.
- `modos-de-juego.md` §6: esta tabla la pone al día (nota en §6).
- `construccion.md` §4–§5 (46), `guerra.md` §6.1 (47), `modos-de-juego.md` §5.5 (48), `conflictos.md` §8 y `economia.md` (49).
