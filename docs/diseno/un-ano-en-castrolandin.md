# «Un año en Castrolandín» · Documento de diseño del prototipo jugable en texto

_Estado: **borrador de Roi (jugabilidad), 15-12-2026**, para el objetivo 2 de `ESTADO.md`. Lo pidió el director en [0020](../decisiones/0020-ronda-8-rumbo-del-estudio.md) §1 («1a»). Se construye en la rama `claude/un-ano-en-castrolandin` y se le enseña al director antes de integrarlo. Puesta al día del 16-12 (Roi): contrato de órdenes con la cola de Antía (§4.1) y respuesta a Iria sobre la salida preparada (§3.1)._

_Cómo leerlo:_
- **Decidido:** lo que ya aprobó el director, con su decisión (0009, 0012, 0014–0018, 0020).
- **(provisional, 0020):** detalle que el estudio aplica con su recomendación ★ sin esperar al director (0020 §2). Cada uno tiene su fila en [`../decisiones/provisionales.md`](../decisiones/provisionales.md) (P34–P40) y se le enseña en la demo para que lo cambie si quiere.
- **Propuesta:** regla de juego de Roi que concreta lo decidido; se enseña en la demo.
- **Pregunta de rumbo:** al final (§9) y en `pendientes.md`.

---

## 0. En una frase

Un año entero de la comunidad fundadora de Castrolandín, de la primavera del 300 a. C. a la del 299 a. C., que se para cuatro veces para que el jugador lleve propuestas a la asamblea de las casas y dos o tres veces más cuando la propia simulación crea un dilema; entre paradas, la gente vive y trabaja sola, y al final se ve qué cambió por lo que propuso el jugador y qué habría pasado sin él.

## 1. Objetivo y sensación de juego

**Objetivo.** Convertir la simulación en un juego: hoy es «un acuario que se mira» (50 años en 28 ms sin ninguna decisión). El prototipo prueba, con el mínimo de sistemas, el bucle central de la vista de organizador: **mirar → proponer → ver cómo responde la comunidad → vivir las consecuencias**.

**Sensación que buscamos:**
- **Pesar sin mandar.** El jugador es una voz con mucho peso, no un rey (0018 §4 y §10). Debe sentir que convence o no convence, y por qué.
- **Decisiones con precio.** Cada propuesta cambia algo que duele: comida, descanso, ánimo, la relación con Alto do Castro o la confianza de las casas. No hay opción «buena» siempre.
- **Información imperfecta.** El jugador sabe lo que le cuentan las casas y lo que ya ha pasado, no las cifras exactas ni el tiempo que hará (0009, 0017 §4).
- **Consecuencias legibles.** Todo lo que pasa se explica con su causa: «se perdió un 15 % de la escanda porque llovió con la mies en el campo y se esperó».
- **Ritmo.** Un año se juega en unos 20 minutos: unas 12–15 decisiones, ninguna de trámite.

**Referencias de mecánica** (sin copiar contenido): la confianza de las casas como precio de la voz, a lo *Crusader Kings* (opinión de los vasallos); el año agrícola con ventanas de trabajo, a lo *Manor Lords* y *Banished*; los dilemas que salen del estado, a lo *RimWorld*.

## 2. Qué ve y qué hace el jugador

### 2.1 El año, de un vistazo

| Momento | Fecha | Qué pasa | Lo que está en juego |
|---|---|---|---|
| **Asamblea de primavera** | 21 de marzo de 300 a. C. (el día siguiente a la llegada al cerro) | Primera asamblea de Castrolandín | ¿Techo o campo primero? Siembra de primavera. ¿Se raciona hasta la siega? |
| Primavera | 20 mar – 20 jun | Fiesta de los primeros pastos (el año 1, la llegada; §3.6 bis), cabañas, siembra del mijo y las habas, escarda, pastos | El «hueco de primavera»: las reservas tienen que llegar a julio (dilema 1) |
| **Asamblea de verano** | 21 de junio (solsticio) | | Esfuerzo extra en la siega, ayuda con Alto do Castro, cuánto se guarda |
| Verano | 21 jun – 21 sep | Siega y trilla del cereal de invierno, cosecha del mijo, banquete de fin de siega | Lluvia sobre la mies (dilema 2) |
| **Asamblea de otoño** | 22 de septiembre | | Siembra de invierno (cuánto y de qué), simiente o comida, bellota, ganado que invierna |
| Otoño | 22 sep – 20 dic | Siembra de invierno, bellota, selección del ganado, matanza | |
| **Asamblea de invierno** | 21 de diciembre (solsticio) | | La obra común del invierno, roturar monte, cómo se pasa el invierno |
| Invierno | 21 dic – 19 mar | Obra común, leña, hilado y tejido, ganado al abrigo | La casa que no cumple (dilema 3) |
| **Balance del año** | 20 de marzo de 299 a. C. | Fin del prototipo, el día de la fiesta de los primeros pastos del año 2 | Cómo llega el castro al segundo año |

- **Paradas (provisional, 0020; P34):** solo las cuatro asambleas, los dilemas y el balance. Nada más interrumpe; lo demás va al resumen de la siguiente parada. Base: la asamblea se reúne «cuando hay un asunto, y al menos en los cambios de estación» (`../historia/04-hierro-castreno/cooperacion-y-conflicto.md`, tabla de parámetros: equilibrio, entre la junta semanal de Vilarinho y la anual de Laraño). Que las de verano e invierno caigan en los solsticios encaja con las fiestas del ciclo agrario (0015 §6, [RECONSTRUCCIÓN]).
- Las fechas de las estaciones son las del núcleo (`calendar.hpp`, `season_of`: equinoccios y solsticios).

### 2.2 La pantalla de estación (qué ve)

Al llegar a cada asamblea el jugador ve, en este orden:

1. **Lo que ha pasado desde la última parada:** de 5 a 8 líneas, cada una con su causa (una orden suya, una decisión de una casa o un suceso del registro). Sin causa no hay línea.
2. **Las casas:** una fila por casa, con su cabeza (0012), cuántas personas y cuántos brazos tiene, la comida que dice tener (en semanas y como horquilla, no la cifra exacta: provisional, 0020; P39), cómo está su cabaña, su ánimo en una palabra y cuánto te escucha (la confianza, §3.2).
3. **El castro:** campos (hectáreas por cultivo y en qué estado), ganado (recuentos), la obra común (avance) y el tiempo: lo que ya ha pasado este año y lo que temen los mayores, en palabras (P4).
4. **Alto do Castro:** una línea (cómo les va, cómo está la relación, si piden algo).

**Maqueta de texto de la primera parada** (cifras de la cuenta a mano de §3.8; los nombres, de `data/nombres.json`):

```
PRIMAVERA DEL 300 a. C. · CASTROLANDÍN · día 1
Habéis subido al cerro: 26 personas en 6 casas. Alto do Castro queda a la vista, a unos 750 m.
Las casas sin techo duermen todavía en Alto do Castro, con los suyos.

LAS CASAS            gente (brazos)  comida, según dicen   cabaña        ánimo     te escuchan
Reburrus, 42         6 (4)           unas 18–22 semanas    a medio techo  bueno     bastante
Camalus, 35          5 (3)           unas 15–18 semanas    sin techo      bueno     bastante
Boutia, viuda, 38    4 (2)           unas 11–13 semanas    sin techo      inquieto  mucho
Clutamus, 30         7 (2)           unas 12–15 semanas    a medio techo  bueno     poco
Medamus, 27          2 (2)           unas 16–20 semanas    postes         alegre    bastante
Arquius, 33          2 (2)           unas 17–21 semanas    postes         bueno     bastante

EL CASTRO
Campos: 5 ha de escanda y cebada sembradas en otoño, ya verdes. Simiente de mijo, panizo y habas para unas 4 ha.
Ganado: 12 cabezas de vacuno (2 yuntas), 42 ovejas y cabras, 8 cerdos.
El tiempo: el invierno fue corriente. Los mayores no ven señales ni buenas ni malas.
ALTO DO CASTRO: 42 personas. Buena relación: casi todos tenéis allí padres o hermanos.

ASAMBLEA DE PRIMAVERA · puedes llevar hasta 3 propuestas (o ninguna)
 1. ¿Qué va primero, el techo o el campo?
 2. ¿Cuánto mijo, panizo y habas se siembra?
 3. ¿Se raciona la comida hasta la siega?
 4. ¿Se pide a Alto do Castro que preste una yunta para labrar?
```

### 2.3 La asamblea: qué propone el jugador y cómo responde

**Qué hace el jugador.** Elige hasta tres propuestas del catálogo de la estación (§3.3) y, en cada una, una opción cerrada (de tres a cuatro). Siempre ve también **«lo que harían sin ti»**: lo que las casas decidirían solas (provisional, 0020; P35). No proponer nada es una jugada legítima y la simulación funciona sin órdenes.

**Cómo responde la asamblea** (decidido en 0018 §4; reglas en §3.2):
- Hablan los cabezas de casa. Cada casa tiene un **peso** distinto (edad, prestigio y parientes), pero todas cuentan.
- Cada casa toma postura según **su** situación: comida, brazos, carácter y confianza en el jugador.
- La voz del jugador pesa más que la de cualquier casa sola, pero no más que toda la asamblea.
- **Resultados posibles:** sale adelante; sale adelante con rebaja (una versión menor, si la propuesta la tiene); se aplaza; no sale.
- **Insistir:** una vez por propuesta, el jugador puede insistir. Gana peso, pero pierde confianza en las casas que estaban en contra (0018 §4: «abusar de ella cuesta opinión»). Antes de la asamblea, el jugador **sondea** a las casas: ve la postura y la razón de cada una y el resultado probable, y decide entonces si insiste (§4.1).
- **Se ven las razones.** Por cada casa, su postura, su peso y su razón principal, en una frase de su época (castellano sobrio, P2):

```
Propuesta: «Las cabañas primero, hasta mediados de abril; luego, el campo»
→ SALE ADELANTE CON REBAJA: las cabañas hasta el 10 de abril.
   Reburrus   a favor     peso alto    «Mis hijos duermen en casa de mi padre, y el ganado aquí arriba solo.»
   Clutamus   en contra   peso medio   «Si el mijo entra tarde, las primeras lluvias de otoño nos lo mojan.»
   Boutia     a favor     peso medio   «Mi casa no tiene techo, y en la de mi hermano no cabemos.»
   Medamus    en contra   peso bajo    «Somos dos; dormimos con el ganado y no nos falta nada.»
   Tu voz     a favor     (te escuchan bastante)
```

- **Influir no es mandar.** Una norma aprobada (por ejemplo, racionar) la cumple cada casa en su cocina, porque el almacenamiento es de cada familia (Sastre 2004: 102, en `cooperacion-y-conflicto.md` §2.1, [DEBATIDO]). La casa que estaba muy en contra o pasa apuros puede no cumplirla, y eso sale en el siguiente resumen o como dilema 3.

### 2.4 Los dilemas

Entre asambleas, la simulación para el tiempo cuando el estado de una casa o del castro lo pide (§3.4). El jugador ve:
- el contexto en 3–4 líneas;
- las opciones como las diría la gente, sin cifras exactas;
- **lo que pasará si no dice nada**.

Elige una opción. Es una propuesta a los afectados, que la siguen o no con la misma regla de la asamblea.

### 2.5 El balance del año

El 20 de marzo de 299 a. C., en el texto y en un informe HTML (§7.2):
- **cómo llega el castro al segundo año:** semanas de reserva para el próximo hueco de primavera, campos sembrados, cabañas, obra común, ganado, gente (nacimientos, muertes, parejas, mudanzas);
- **la confianza de cada casa en el jugador,** y por qué subió o bajó;
- **la cronología** de las decisiones y sus efectos;
- **«lo que habría pasado sin ti»:** la misma semilla sin órdenes, al lado. Es lo que demuestra que decidir importa.

### 2.6 Lo que el jugador no hace (límites del prototipo)

- No asigna tareas a personas ni mueve a nadie: eso lo hacen las casas (0009 §4, 0018 §10).
- No ve cifras exactas de la comida de cada casa ni el tiempo que viene.
- No juega la vista de persona: es la siguiente pieza, y la agenda (§3.5) la prepara.
- No construye planos: la obra común se elige de una lista. Cómo se combina la construcción libre de 0014 §5 con la asamblea es una pregunta de rumbo (§9, pregunta 1).

## 3. Reglas y parámetros

Todos los valores de esta sección son de **equilibrio** salvo donde se cita otra cosa, y van a `data/` con su certeza.

### 3.1 Situación de partida (provisional, 0020; P37)

La partida de la fundación ya existe en el núcleo (`create_founding`, ADR 0010): sale de Alto do Castro un grupo de familias enteras de 26–28 personas. Medido con las semillas 1–5 y 42: 13–19 adultos de 16 a 49 años, 0–2 de 12 a 15, 7–12 menores de 12, 0–1 mayores de 60 y 5–8 parejas; unas 6 casas. Falta lo que tiene cada casa al llegar. **Propuesta: la salida se preparó durante el invierno anterior**, desde Alto do Castro, a unos 750 m (Cobas y Parcero 2006: 81):

| Qué | Valor | Rango | Certeza y base |
|---|---|---|---|
| Campos de cereal de invierno ya sembrados (otoño anterior) | 70 % de lo que necesita la casa (0,4 ha por persona × 0,7 de cereal de invierno). **No son tierras nuevas:** son la parte de las tierras del castro viejo que cada familia ya trabajaba, en la ladera que mira al nuevo cerro, y que se lleva al irse (a 750 m, todo es el mismo término) | 60–80 % | [RECONSTRUCCIÓN] de una salida preparada (revisión de Iria, 16-12); superficie por persona de `data/economia.json` (equilibrio) |
| Campos de primavera | Los de cada familia, labrados en febrero, listos para sembrar | — | `data/calendario.json` (`arado_y_abonado`, febrero) |
| Cabaña de cada casa | A medio hacer (postes o techo a medias) | 30–60 % de 90 jornadas | Cabaña de materiales perecederos hacia el 300 a. C. (`../historia/castros/castrolandin.md` §3.3); 90 jornadas (40–150), equilibrio de `trabajo-tiempos-y-rendimientos.md` |
| Comida de cada casa | Su parte de la última cosecha de Alto do Castro: 16–20 semanas de media | ±30 % entre casas | Equilibrio, calibrado para que el dilema 1 salte en el 40–80 % de las partidas (§6) |
| Simiente de primavera | Para la superficie de mijo, panizo y habas de la casa | — | Rendimiento 1:5 (`data/economia.json`) |
| Bellota seca del otoño anterior | 2–4 semanas de la casa | — | Equilibrio; bellota ≈ 10 % de la energía (`data/economia.json`) |
| Ganado por casa | 70 % de la media de `data/economia.json` (familias jóvenes): unas 2 cabezas de vacuno, 7 ovejas y cabras y 1–2 cerdos | 50–90 % | Equilibrio |
| Yuntas de bueyes | Una cada 2–3 casas | — | Equilibrio; «los bueyes valen jornadas» (`trabajo-tiempos-y-rendimientos.md`, implicación 5) |
| Confianza de cada casa en el jugador | Entre «bastante» y «poca» | 40–70 sobre 100 | Equilibrio |

**Dónde duermen mientras no hay techo (propuesta, P37; responde a Iria, 16-12).** Nadie duerme al raso en marzo pudiendo dormir en el castro viejo, a un cuarto de hora a pie. La regla:
- **La casa sin techo duerme en Alto do Castro,** en la casa de sus padres o hermanos, y sube cada mañana. Lo que cuesta, todo de equilibrio:
  - **el camino:** ida y vuelta, unos 30 minutos por persona y día que se restan de la jornada (750 m con desnivel);
  - **la apretura:** el ánimo de la casa baja un poco cada semana que dura, y más con niños pequeños;
  - **la paciencia del castro viejo:** a partir de un mes, cada semana resta un poco a la relación con Alto do Castro (son bocas y fuegos en casas ajenas);
  - **la guarda del ganado:** el ganado de las casas fundadoras ya pasta en el nuevo término y se encierra de noche en el cerro, por el lobo y el robo (`ganado-rebanos-y-manejo.md` §6, [RECONSTRUCCIÓN]). Cada noche duermen arriba, por turnos, uno o dos adultos o jóvenes de las casas sin techo, en un abrigo de ramas junto al cercado: cansancio para quien hace el turno.
- **Por qué no se quedan abajo hasta el verano:** porque el ganado, los campos y el trabajo ya están arriba, y porque la apretura y la paciencia del castro viejo empeoran con el tiempo. Así «¿techo o campo primero?» sigue siendo una decisión con precio, sin que nadie haga algo absurdo.
- **Ampliada el 16-12 (P64–P66):** además del castro viejo, cada familia puede levantar un abrigo provisional en el cerro, vivir en su cabaña cuando ya es habitable o con parientes que ya tienen techo, y guardar la simiente en una fosa sellada; ver `construccion.md` §6.
- **Base:** distancia, Cobas y Parcero 2006: 81; encierro nocturno del ganado, `ganado-rebanos-y-manejo.md` §6. Que las familias duerman en el castro viejo mientras levantan el nuevo es [RECONSTRUCCIÓN] por sentido común, sin fuente directa. Para el códice: la fundación hacia el 300 a. C. también es reconstrucción, porque lo publicado apunta a una primera fase del s. II a. C. (`castros/castrolandin.md` §3.2).

- **Otras opciones:** llegar sin nada (inviable: el desbroce es de enero y no habría cosecha hasta el año siguiente), o seguir trabajando el primer año los campos de Alto do Castro (posible, pero obliga a modelar tierras compartidas desde el primer día).
- **Revisado por Iria (16-12):** plausible como [RECONSTRUCCIÓN], con dos condiciones, ya resueltas por Roi el mismo día: los campos son la parte de las tierras que cada familia ya trabajaba (tabla de arriba) y las casas sin techo duermen en el castro viejo (regla de arriba). **Visto bueno de Iria (16-12, revisión de los cambios):** las dos condiciones están cumplidas; todo sigue siendo [RECONSTRUCCIÓN] y así debe decirlo el códice.

### 3.2 La asamblea: peso de cada casa, voz del jugador y confianza (provisional, 0020; P36)

**Decidido (0018 §4):** asamblea de cabezas de casa en la que pesan la edad y el prestigio, sin jefe hereditario; el jugador es una voz con mucho peso, y abusar de ella cuesta opinión; una casa puede tener más autoridad que otra, pero todas se tienen en cuenta.

**Propuesta, con valores de equilibrio:**

| Pieza | Regla | Parámetros (equilibrio) |
|---|---|---|
| **Peso de cada casa** | 1 de base, más la edad del cabeza, su prestigio y sus parientes en el castro | De 1 a 2,5. Edad: +0,5 a partir de 45 años. Prestigio: 0–0,5 (en el primer año, de la historia previa; luego, de banquetes, ayudas y aciertos). Parientes: 0–0,5. Ninguna casa baja de 1: «todas se tienen en cuenta» |
| **Postura de cada casa** | De −1 a +1. Suma cinco razones: necesidad (¿mejora su comida o su techo?), esfuerzo (¿le cuesta más brazos de los que tiene?), riesgo (según su carácter), solidaridad (¿ayuda a otros?) y confianza en el jugador | Las dos razones que más pesan son las que se enseñan |
| **Voz del jugador** | Un peso que crece con la confianza media de las casas | Hasta 0,4 × la suma de los pesos de las casas con confianza plena; con 6 casas, como dos casas grandes |
| **Resultado** | Apoyo = suma de peso × postura + voz del jugador | Sale si supera +0,15 × la suma de los pesos. Entre −0,15 y +0,15, sale con rebaja o se aplaza. Por debajo, no sale |
| **Insistir** | Una vez por propuesta: la voz del jugador ×1,5 | Cada casa en contra pierde de 5 a 15 puntos de confianza, según lo en contra que estuviera |
| **Confianza** | De 0 a 100 por casa, visible en palabras (mucho, bastante, poco, nada) | Sube cuando una propuesta que la casa apoyó sale bien o cuando el jugador la ayuda; baja cuando insiste contra ella o cuando una propuesta suya sale mal. Cada cambio queda en el registro con su causa |
| **Cumplir una norma** | Cada casa la cumple con una probabilidad que sube con su postura y su confianza | Postura −1 y confianza baja: cerca de 0,3. Postura positiva: más de 0,9 |
| **Carácter de cada casa** (provisional, 0020; P40) | Dos ejes: prudente o atrevida, y generosa o celosa de lo suyo. Sustituye por ahora a la personalidad del cabeza (0009 §2), que aún no existe en el núcleo | Sorteado al fundar la casa con su propio flujo de azar |

- **Sin «fin de partida» por perder la confianza.** Si nadie escucha al jugador, la comunidad sigue viviendo a su manera, y él puede recuperar la confianza con aciertos y ayuda. La partida solo termina si el castro desaparece (0008 §3).
- **Por qué la confianza es visible:** es el precio de la voz. Si el jugador no la ve, insistir parece gratis y el sistema se vuelve un menú de órdenes, que es justo lo que 0018 §10 descarta.

### 3.3 Catálogo de propuestas por estación (provisional, 0020; P35)

Hasta tres por asamblea. Cada una tiene opciones cerradas; la marcada con «·» es lo que harían las casas sin el jugador.

| Estación | Propuesta | Opciones | Qué está en juego | Base |
|---|---|---|---|---|
| Primavera | **¿Techo o campo primero?** | a) Cabañas primero hasta tenerlas · b) a medias c) campo primero | Dejar de bajar a dormir al castro viejo (camino, apretura, su paciencia y los turnos de guarda del ganado, §3.1) frente a sembrar el mijo tarde (expuesto a un septiembre lluvioso, suceso G) | `tiempo-anual-y-cosechas.md` (sembrar el mijo tarde esquiva mayo y arriesga septiembre) |
| Primavera | **Siembra de primavera** | a) La mezcla de siempre · b) más mijo y panizo (aguantan la sequía, temen septiembre) c) más habas (temen la humedad de la primavera) d) menos campo y más tiempo para las cabañas | Repartir el riesgo entre cultivos | Ídem, tabla de respuesta de los cultivos |
| Primavera, invierno | **¿Se raciona hasta la siega?** | a) Ración plena · b) ración prudente (90 %) c) ración corta (80 %) y más bellota | Estirar las reservas frente a rendir menos y peor ánimo | 0016 §3 (el hambre según lo que come cada persona) |
| Primavera | **Pedir una yunta prestada a Alto do Castro** | a) Sí, a cambio de jornadas en su siega b) no · | Labrar más deprisa frente a deber trabajo en julio | `ganado-rebanos-y-manejo.md` §5.3 (préstamo); 0018 §6 |
| Verano | **Esfuerzo extra en la siega** | a) Todos, con jornadas largas, hasta acabar b) solo si llueve · c) no | Acortar la exposición a la lluvia frente a cansancio y ánimo | 0015 §9; `trabajo-tiempos-y-rendimientos.md` §9.3 |
| Verano | **Ayuda con Alto do Castro en la siega** | a) Intercambio de jornadas, con la cuenta guardada b) solo pedir · c) nada | Más brazos cuando hacen falta frente a deudas de trabajo | 0018 §6 (*roga* con la cuenta guardada) |
| Verano | **¿Cuánto se guarda tras la siega?** | a) Todo el año más la simiente para ampliar campos b) lo justo, y un banquete de fin de siega · c) además, una reserva para un año malo | Comer y celebrar (ánimo, pertenencia, prestigio) frente a seguridad | 0015 §6 (fiesta de fin de siega); 0018 §8 |
| Otoño | **Siembra de invierno** | Superficie: a) mantener · b) ampliar hasta lo que pide cada casa (más simiente, que sale de la comida) c) reducir. Mezcla: más escanda (aguanta frío y humedad, teme la siega lluviosa), más cebada o repartir | El dilema de comer o sembrar: ampliar a la superficie completa pide unos 1000 kg de simiente (§3.8) | `tiempo-anual-y-cosechas.md`; `data/economia.json` |
| Otoño | **Bellota** | a) Lo normal · b) mucha, como reserva de año malo | Seguro para el año siguiente frente a horas en el pico de la siembra | `data/economia.json` (10 %, 5–25 %); Estrabón III 3, 7 |
| Otoño | **Ganado que pasa el invierno** | a) Guardar más (si el forraje no llega, se pierden animales) b) lo de cada casa · c) sacrificar más (carne para el invierno, banquete de matanza) | Rebaño futuro frente a comida y forraje de hoy | P10 y P11 (`provisionales.md`) |
| Invierno | **La obra común del invierno** | a) Parapeto o cerca del recinto b) fosas para guardar grano c) cercado para el ganado de noche d) ninguna · (cada casa a lo suyo). Tamaño: un tramo o dos | Seguridad, reservas o rebaño frente al descanso y el hilado | 0018 §5; `cooperacion-y-conflicto.md` §1 |
| Invierno | **Roturar monte en enero** | a) Sí, para el año que viene b) no · | Más campo frente a menos monte para el ganado y horas de invierno | `data/calendario.json` (`desbroce_y_quema`, enero) |
| Invierno | **Banquete del solsticio** | a) Sí, cada casa aporta b) no · | Pertenencia, ánimo y prestigio frente a reservas | 0015 §6; 0018 §8 |

### 3.4 Los dilemas que salen de la simulación

Tres dilemas, más uno de reserva. Todos los dispara el estado de la simulación, nunca una fecha fija. Las cifras de las opciones son de equilibrio.

**Dilema 1 · El hueco de primavera.**
- **Disparador:** entre abril y julio, la comida que le queda a una casa, al ritmo de la ración acordada, no llega a su primera cosecha más dos semanas de margen. O una persona lleva siete días comiendo menos del 80 % de lo que necesita.
- **Lo que pasa si no dices nada:** la casa raciona sola, tira de la bellota y, si no basta, come parte de la simiente de mijo.
- **Opciones:**
  - a) Proponer que las casas con más reservas le presten grano, a devolver tras la siega. La casa aguanta; las que prestan pierden margen y queda una deuda en el registro.
  - b) Pedir ayuda a los parientes de Alto do Castro: grano a cambio de jornadas en su siega, justo cuando hacen falta en casa. La relación mejora si se devuelve.
  - c) Que la casa tire de la bellota y de la recolección: más horas, menos campo y peor ánimo, sin coste para los demás.
  - d) Comer parte de la simiente de mijo: alivia ya, pero se siembra menos y la cosecha de septiembre será menor.
- **Base:** hambre de abril a julio (`crisis-demograficas.md`, P23); ayuda mutua y ayuda caritativa (0018 §6; García Ramos 1909, [RECONSTRUCCIÓN]); hambre según lo que come cada persona (0016 §3).

**Dilema 2 · Lluvia sobre la mies.**
- **Disparador:** el cereal de invierno está maduro o casi (desde finales de junio) y empieza una racha de lluvia de la ventana de la siega (suceso E del tiempo de cada año), o la siega se retrasa por falta de brazos.
- **Por qué es un dilema de tiempo y no de brazos:** con todos los adultos, segar las 5 ha cuesta de 2 a 5 días (§3.8). Lo que aprieta es la ventana, como dice `trabajo-tiempos-y-rendimientos.md` §9.3.
- **Lo que pasa si no dices nada:** se espera a que escampe.
- **Opciones:**
  - a) Segar ya, entre aguaceros, y secar la mies bajo techo: se salva casi todo, pero cuesta horas de secado y el grano guardado húmedo se pierde más en el almacén.
  - b) Esperar a que escampe: sin coste ahora; si sigue lloviendo, la pérdida crece cada día, hasta la del suceso E (escanda ×0,68).
  - c) Cortar solo las espigas, alto: es más rápido, pero queda menos paja para los techos y para el ganado en invierno.
  - d) Pedir ayuda a Alto do Castro: como el tiempo es de toda la comarca (P5), allí también están segando, así que la ayuda es menor y deja una deuda.
- **Base:** siega lluviosa y su efecto por cultivo (`tiempo-anual-y-cosechas.md`, suceso E; 1679, la mies sin segar ni trillar); cortar alto o arrancar las espigas (Varrón I 50; Plinio XVIII 297, en `trabajo-tiempos-y-rendimientos.md` §3.1, [RECONSTRUCCIÓN] para el castro); la paja de los tejados como subproducto de la siega (`arquitectura-y-yacimientos.md`, implicación 4).

**Dilema 3 · La casa que no cumple.**
- **Disparador:** con una obra común aprobada, una casa lleva tres semanas aportando menos del 60 % de su parte (según sus adultos, 0018 §5). O una deuda de jornadas (*roga*) o de grano sigue sin devolverse seis semanas después de pedirla.
- **Lo que pasa si no dices nada:** las casas lo arreglan entre ellas según su relación, y puede escalar.
- **Por qué pasa:** la casa tiene muchas bocas y pocos brazos (la regla de Chayanov, 0015 §8), tiene un enfermo o un parto, o es de carácter celoso de lo suyo. El jugador ve la causa.
- **Opciones** (los primeros pasos de la escala de 0018 §7):
  - a) Mediar: ajustar su parte a sus brazos. Gasta algo de la confianza de las otras casas si la causa no se ve.
  - b) Pedir compensación: ganado o jornadas más adelante.
  - c) Excluirla de la ayuda mutua hasta que cumpla: es duro y puede acabar en ruptura o en que la casa se vaya.
  - d) No intervenir.
- **Base:** 0018 §5–§7; `cooperacion-y-conflicto.md` §1.4 y §5.3 ([RECONSTRUCCIÓN] por analogía).

**Dilema de reserva · Una boda con Alto do Castro.** Solo si en el año no saltan dos de los anteriores.
- **Disparador:** una pareja entre los dos castros (suceso `kUnion` que ya produce la demografía) se va a vivir a Alto do Castro y la casa de origen se queda con menos de dos brazos.
- **Opciones:** ofrecer ayuda para levantarles una cabaña si se quedan; aceptarlo; proponer que se queden hasta la siega.
- **Base:** residencia 60/40 y razones prácticas (0012 §1–2), que ya están en el núcleo.

**Límites (provisional, 0020; P34):** como mucho cinco paradas por dilema en un año, y nunca el mismo dilema dos veces para la misma casa en 60 días. Si se cumplen varias condiciones a la vez, salta el más grave y los demás van al resumen.

### 3.5 La agenda: franjas, lugares y actividades (provisional, 0020; P38)

La agenda dice **qué hace y dónde está cada persona en cada franja del día**. La calcula el núcleo; no la decide el jugador. Sirve a tres cosas: al prototipo (las horas de trabajo que dan las cosechas y las obras), a Unreal (qué animación y dónde, para Xoán) y al sonido (qué suena y dónde, para Uxía).

**Franjas (3):**

| Franja | Horas | Qué cabe |
|---|---|---|
| Mañana | La mitad de la jornada del mes: 4 h (noviembre–febrero), 4,5 h (marzo–abril y septiembre–octubre) o 5 h (mayo–agosto); hasta 6 con esfuerzo extra | Todo |
| Tarde | La otra mitad | Todo |
| Velada | Junto al hogar al anochecer: 2 h (abril–septiembre), 3 h (octubre–marzo) | Solo en casa o en la croa: hilar y tejer, moler, cuidar, reunirse, descansar |

- **Base:** la jornada de 8, 9 y 10 h, hasta 12 en la siega (`trabajo-tiempos-y-rendimientos.md`, «Parámetros propuestos», equilibrio sobre Jaén 1904 y la luz de Cuntis: unas 9 h de luz en diciembre). La velada de invierno se apoya en las «veladas invernales» en que se hilaba (García Ramos 1909, analogía de la práctica). El resto del día es sueño.

**Lugares (6, más «fuera»):**

| Código | Lugar | Qué es | Base y certeza |
|---|---|---|---|
| `casa` | La cabaña de cada familia, con su hogar | Hacia el 300 a. C., cabaña de postes, entramado y barro | [RECONSTRUCCIÓN], `castros/castrolandin.md` §3.3 |
| `croa` | El recinto: el espacio entre cabañas, la era y el borde del parapeto | Recinto oval de unos 100 × 60 m | [CONSENSO] para el recinto actual (Ayán 2002: 51); su estado en el 300 a. C. es [RECONSTRUCCIÓN] |
| `campos` | Las tierras de cultivo en la ladera y el valle | Suelos profundos y regados alrededor del castro | [RECONSTRUCCIÓN] por analogía con el Lérez (Parcero 2000: 83–88), `castrolandin.md` §1.3 |
| `pasto_monte` | Brezal, matorral de xestas y toxos, y pastos | Paisaje abierto | Carbones (Fabaceae) en `castrolandin.md` §1.4, [SIN VERIFICAR] (solo resumen); polen de lugares análogos, según Iria (tablón, 15-12) |
| `bosque` | Robledal en manchas y en las vaguadas; bosque de ribera | Leña, madera, bellota, caza | Carbones de roble, avellano y aliso (`castrolandin.md` §1.4), [SIN VERIFICAR] |
| `rio_fuente` | El río Gallo, sus arroyos y el punto de agua del castro | Agua, pesca | Río Gallo [CONSENSO] (`castrolandin.md` §1.2); distancia al agua [SIN VERIFICAR], se medirá en el MDT |
| `fuera` | En otro asentamiento o de camino (Alto do Castro, a unos 750 m) | Visitas, ayuda, bodas | Distancia: `castrolandin.md`, tabla de parámetros |

**Actividades (12, más «descansar»).** Los códigos son fijos: solo se añaden, nunca se renumeran, como los tipos de suceso, porque Unreal casará cada uno con una animación (petición de Xoán) y el sonido con un ruido (petición de Uxía).

| N.º | Código | Qué incluye | Lugar | Quién, como tendencia (0008) | Cuándo (`data/calendario.json`) | Se combina con | Ruido (para Uxía) | Fuerza o destreza (0015 §5 y §7) | Base y certeza |
|---|---|---|---|---|---|---|---|---|---|
| 0 | `descansar` | Comer, dormir, estar enfermo o de parto, ocio | casa | Todos | Siempre | — | No | — | — |
| 1 | `labrar` | Arar con bueyes o cavar a mano; roturar | campos (`pasto_monte` al roturar) | Arar: hombres adultos. Cavar: quien tenga fuerza | Febrero (`arado_y_abonado`), octubre–noviembre (`siembra_invierno`), enero (`desbroce_y_quema`) | — | Suave: voces al buey, el arado | Fuerza | Tiempos: `trabajo-tiempos-y-rendimientos.md` §3.1 [RECONSTRUCCIÓN]. Reparto: `economia-dieta-y-calendario.md` §8 [RECONSTRUCCIÓN] sobre Justino y Estrabón [DEBATIDO] |
| 2 | `sembrar_escardar` | Sembrar a voleo y tapar; escardar; espantar pájaros | campos | Mujeres; niños y niñas en la escarda y espantando pájaros | Marzo (`siembra_primavera`), mayo–junio (`siembra_mijos`, `escarda`), octubre–noviembre | — | Suave, solo si hay niños espantando pájaros en esa franja (tras la siembra y con la espiga madura): voces, palmadas y golpes de palo. Sembrar y escardar, sin ruido | Destreza | Ídem; Justino 44, 3, 7, Estrabón III 4, 17 y Silio, tópicos [DEBATIDO] |
| 3 | `segar_trillar` | Segar con hoz, acarrear los haces, trillar con varas o con la pisada del ganado, aventar | campos (la era, en la croa) | Todos; algo más mujeres en la siega | Julio–agosto (`siega_invierno`, `trilla_y_almacenado`), agosto–septiembre (`cosecha_mijos`) | — | Trillar: sí (golpes de varas). Segar: suave | Destreza | §3.1 y §3.6 de `trabajo-tiempos-y-rendimientos.md`; varas: Plinio XVIII 298, [RECONSTRUCCIÓN] para el castro |
| 4 | `pastorear` | Guardar el ganado en su turno, ordeñar, arrancar la lana, dar de comer al ganado al abrigo | `pasto_monte`; en invierno, casa | Niños y niñas con el ganado menor; adultos con el mayor; turnos por casa | Todo el año (`pastos_bajos`, `pastos_altos`, `rastrojos`); de diciembre a febrero, al abrigo | Hilar | No (los animales, sí) | Destreza | Varrón II 10, 1, analogía; turnos (*vezeira*): Dias 1948, analogía, y 0018 §6 |
| 5 | `moler` | Descascarillar la escanda y moler en el molino de vaivén; moler la bellota | casa | Mujeres | Todos los días; bellota en noviembre (`procesado_bellota`) | Cuidar | Sí: piedra contra piedra, rítmico | Destreza y aguante | `trabajo-tiempos-y-rendimientos.md` §2 (la tendencia femenina es [RECONSTRUCCIÓN]) |
| 6 | `hilar_tejer` | Cardar, hilar con huso, tejer en telar de pesas | casa (y donde se pastorea) | Mujeres, también ancianas | Todo el año; más en invierno y en las veladas (`hilado_y_tejido`) | Pastorear, cuidar, velada | Tejer: suave (el telar). Hilar: no | Destreza | `trabajo-tiempos-y-rendimientos.md` §4; García Ramos 1909, analogía de la práctica |
| 7 | `acarrear` | Leña y agua | `bosque` (leña), `rio_fuente` (agua) | Todos; niños desde los 6–7 años la leña menuda | Todos los días; más leña en invierno; corta en enero–febrero (`lena_y_canteria`) | — | Leña: sí (hacha). Agua: no | Fuerza | Ídem §5; Varrón II 10, 7 |
| 8 | `recolectar` | Bellota (vareo), frutos, setas y miel | `bosque`, `pasto_monte` | Todos, con niños | Bellota en octubre–noviembre (`recogida_bellota`); frutos en septiembre; `data/silvestres.json` | — | Vareo: suave | Destreza | Ídem §5.3; 0009 (especies sin restos, como reconstrucción) |
| 9 | `cazar_pescar` | Rececho, espera, batida con perros, lazos; pesca de trucha y anguila | `bosque`, `rio_fuente` | Hombres; jóvenes con lazos | Todo el año, sin cazar hembras preñadas (0017 §5) | — | Batida: sí (perros, voces). Lo demás: no | Fuerza y destreza | 0009, 0017; `caza-pesca-metodos-y-poblaciones.md` |
| 10 | `construir` | Cabaña de la casa u obra común (parapeto, foso, cercado, fosas) | croa y su borde | Todos en el acarreo; hombres en la cantería; cada casa según sus adultos | Temporada baja: diciembre–marzo y entre la siega y la siembra de otoño; reparaciones en marzo (`reparacion_casas`) | — | Sí: madera, piedra, tierra | Fuerza | `trabajo-tiempos-y-rendimientos.md` §7; 0018 §5 |
| 11 | `cuidar` | Cocinar; cuidar a bebés, niños, enfermos y ancianos; curar; asistir partos | casa | Madres, abuelas y hermanas mayores; la persona que cura | Siempre | Hilar, moler | No | Destreza | `personas.md` §9; `salud-medicina-y-curacion.md` |
| 12 | `reunirse` | Asamblea, banquete, fiesta, visita a otra casa | croa, casa o `fuera` | Cabezas de casa en la asamblea; todos en las fiestas | Asambleas de estación; fiestas de los primeros pastos, fin de siega, matanza y solsticios (0015 §6, 0032 §3; §3.6 bis) | — | Sí: voces; música en las fiestas (0020 §4) | — | 0018 §4 y §8; 0015 §6 |

- **Ruido por lugar:** el sonido sale de la actividad y el lugar juntos. Por ejemplo, `acarrear` en el bosque es el hacha y junto al río no suena. Uxía no necesita más campos.
- **Combinar tareas (0015 §4):** en el prototipo solo se combina hilar con pastorear, con cuidar o en la velada, al **50 % del rendimiento del hilado** (30–70 %, equilibrio de `trabajo-tiempos-y-rendimientos.md`). El coste según la experiencia, los materiales y el estado llega con el mapa de habilidades (provisional, 0020; P38).
- **Forjar, alfarería y curtir** no están en el año 1: el grupo fundador no tiene por qué llevar herrero, y el bronce llega de Alto do Castro (`castros/alto-do-castro.md`, implicación 2). Entran con los oficios (P33) añadiendo códigos al final.

### 3.6 Cómo reparte cada casa su trabajo

Cada día, cada casa (propuesta, con reglas que ya decidió el director):
1. **Tareas diarias fijas:** moler, agua, leña, cocinar y cuidar a los bebés, en horas según sus bocas (`trabajo-tiempos-y-rendimientos.md`, «Parámetros propuestos»).
2. **Turnos del castro:** pastoreo por turnos según los animales de cada casa (0018 §6) y su parte de la obra común, según sus adultos y en temporada baja (0018 §5).
3. **Tareas del calendario** con su ventana: la urgencia es lo que falta dividido entre lo que queda de ventana. Lo que no se hace a tiempo se pierde: menos superficie sembrada o más pérdida en la siega.
4. **Cuántas horas quiere trabajar la casa** (regla de Chayanov, 0015 §8): más cuantas más bocas por brazo tenga o cuanto más retrasada vaya, menos si va sobrada, con el cansancio como límite. Con el esfuerzo extra (0015 §9) se alarga la jornada hasta 12 h y se descansa menos, a costa de cansancio y ánimo.
5. **Quién hace qué:** cada persona apta va a la tarea más urgente que puede hacer, prefiriendo la costumbre por sexo y edad como peso, no como regla (0008), y la fuerza o la destreza que pida la tarea. La capacidad por edad es la tabla de `trabajo-tiempos-y-rendimientos.md` §8.2, y la fuerza va persona a persona (0015 §5 y §7). Quien no tiene tarea descansa.
6. **Embarazo y crianza:** en el último tramo del embarazo y en los 40 días tras el parto, sin trabajo pesado ni lejos de casa; con un bebé de menos de un año, solo tareas cerca de casa (0015 §5; equilibrio).
7. **Mal tiempo:** los días de lluvia fuerte del generador del tiempo no hay trabajo de campo; se pasa a las tareas de casa.
8. **Fiestas:** primeros pastos, solsticios, fin de la siega y matanza: `reunirse` (0015 §6 y 0032 §3; §3.6 bis).

**Las horas no sobran: se pagan en descanso.** La cuenta de §3.8 da un 39–50 % de la capacidad máxima, pero esa capacidad no es gratis. Lo que no se trabaja se descansa, y el descanso mantiene el ánimo y la salud (Chayanov: se trabaja lo que hace falta). Por eso la obra común y el esfuerzo extra cuestan cansancio y ánimo, no «horas libres».

### 3.6 bis Las cinco fiestas del año (provisional, P148–P149)

Desde [0032](../decisiones/0032-respuestas-informe-16-12.md) §3 son **cinco** (0015 §6 decía cuatro): los primeros pastos, el solsticio de verano, el fin de la siega, la matanza y el solsticio de invierno. **Todas son [RECONSTRUCCIÓN]:** no hay ninguna fiesta documentada en el Noroeste para estas fechas, y el juego **no inventa ritos**: cada fiesta es trabajo que se para, una comida y la gente junta. El códice lo dice así (fichas de Iria).

| Fiesta | Día | Qué se hace | Quién la prepara | Trabajo que quita | Qué se come | Enlace con la comida mínima |
|---|---|---|---|---|---|---|
| **Primeros pastos** (nueva) | **20-3**, el primer día de la primavera | Por la mañana, **todo el castro saca el ganado a los pastos bajos** después del invierno al abrigo; por la tarde, la asamblea de primavera en la croa (los cabezas de casa) y, al anochecer, la comida juntos | Las casas a las que toca el turno de pastoreo ese día abren el camino a los pastos; en cada casa cocina quien suele cocinar (tendencia: mujeres, P38); cada casa lleva lo suyo a la croa | Un día casi entero en el pico de marzo (siembra de cebada y habas, reparaciones y, el año 1, las cabañas): unas 140 horas de adultos en el grupo fundador (16 adultos × 9 h), de las que la mañana con el ganado sustituye al turno de ese día | Lo de cada día (gachas de grano, habas) y, si la casa puede, algo guardado: manteca o queso del verano anterior, carne ahumada de la matanza [RECONSTRUCCIÓN] | **Medio día de comida de la casa** (equilibrio), solo si la casa no se está racionando sola (P115) ni está en el dilema 1: es el principio del hueco de primavera. Si no puede, la fiesta se hace igual «con lo de cada día» y el parte lo dice |
| Solsticio de verano | 21-6 | Reunión en la croa; asamblea de verano | Cada casa | Un día, salvo el turno de pastoreo; nadie hila (P78) | Lo de cada día | Ninguno (es el fondo del hueco de primavera) |
| Fin de la siega | 31-7 (último día de `siega_invierno`) | Banquete de fin de siega en la croa | Cada casa aporta | Un día, salvo el turno de pastoreo | Grano nuevo, carne si se sacrifica algo | Propuesta 106 b y c: **2 días** de comida de cada casa (`banquete_fin_siega_dias`) |
| Matanza | 11-11 (la del cerdo, `matanza`, 20-11 en `comida.json`) | La matanza y la fiesta en la croa | Cada casa con su cerdo | Un día, salvo el turno de pastoreo | Carne fresca y lo que no se puede conservar | La carne de la selección y la matanza (P123); más con la 109 c |
| Solsticio de invierno | 21-12 | Reunión en la croa; asamblea de invierno; banquete si se aprueba | Cada casa aporta | Un día, salvo el turno de pastoreo | Lo guardado | Propuesta 112: 1–3 días de comida de cada casa |

**Los primeros pastos, en detalle:**
- **Por qué esa fecha:** el equinoccio de primavera abre la estación y es el día de la asamblea de primavera (`calendar.cpp`: la primavera empieza el 20-3). Atarla a la salida del ganado le da un motivo práctico, como a la siega y la matanza: se celebra lo que se hace. Base: los pastos bajos de marzo a mayo y el ganado al abrigo de diciembre a febrero son del calendario del juego, [RECONSTRUCCIÓN] sin fuente para los meses (`economia-dieta-y-calendario.md`, tabla de respaldo; `ganado-rebanos-y-manejo.md`).
- **Lo que no es:** ni Beltane (irlandés) ni los «mayos» (sin continuidad prerromana comprobada); el nombre en el juego es siempre «la fiesta de los primeros pastos». Estrabón (III 4, 16) cuenta danzas de luna llena de los celtíberos y sus vecinos del norte, sin estación y sin atribuírselas a los galaicos: no se usa como base (`economia-dieta-y-calendario.md`, punto 5 de las respuestas a la agenda).
- **Qué ve el jugador:** en el parte, una línea («Hoy se ha sacado el ganado a los pastos bajos; por la noche, comida en la croa»), y la asamblea de primavera ese mismo día. En Unreal, el ganado saliendo por la puerta del recinto con todo el castro detrás, y el fuego en la croa al anochecer (Xoán y Uxía; la gaita, como licencia de 0032 §2).
- **Qué decide:** nada propio. Su peso está en la comida: si el castro llega justo al hueco, la fiesta pobre es un aviso visible de lo que viene.
- **El año 1 (P149):** el 20-3 de 300 a. C. es el día de la salida de Alto do Castro (§3.1). Esa fiesta **es la llegada**: el castro viejo despide al grupo (la comida es suya y no entra en la cuenta, porque Alto do Castro no tiene comida simulada, P120) y la primera noche en el cerro se enciende el primer fuego. No gasta comida de las casas nuevas. **El balance del año** (20-3 de 299 a. C.) cae en la fiesta del año 2: el prototipo se cierra con ella.

**Lo que necesita Antía en los datos** (no se toca nada ahora; la forma exacta la decide ella):
- **`data/actividades.json`:** un registro `"tipo": "fiesta"` nuevo, `primeros_pastos`, con `mes` 3, `dia` 20, `actividad` `reunirse` y `lugar` `croa`, que **no mantiene** el turno de pastoreo; y una forma de decir que la **mañana** es `pastorear` en `pasto_monte` para todos los que puedan andar (hoy una fiesta tiene una sola actividad y un solo lugar: hace falta una actividad por franja, opcional). Certeza `equilibrio` para el día y la forma; la nota dice [RECONSTRUCCIÓN] y «nunca Beltane ni mayos», como la de la matanza.
- **El mismo día hay asamblea:** la tarde de los cabezas de casa es la asamblea; los demás siguen en `reunirse`.
- **El año 1:** el día de la salida ya tiene su tratamiento en la fundación; la fiesta no debe duplicarlo (si la agenda la pone, que sea la del cerro nuevo y sin comida).
- **`data/comida.json`:** un parámetro `comida_primeros_pastos_dias` = 0,5 (equilibrio), que solo se come si la casa no se raciona sola (P115) ni está en el dilema 1; suceso `kFeast` con un código de fiesta nuevo.
- **`data/calendario.json`** (con Iria): hoy `pastos_bajos` empieza el 1 de marzo. Para que la fiesta sea la salida, el ganado seguiría al abrigo hasta el 19-3 y `pastos_bajos` empezaría el día de la fiesta. Es equilibrio sin fuente en los dos casos; si cuesta tocar el calendario, basta con que la fiesta marque la salida en el texto.
- **Criterios:** C1 y C7 pueden moverse un poco (medio día de comida en marzo); C9 tiene que seguir exacto con el banquete nuevo en la cuenta.

### 3.6 ter El duelo de la casa (Roi, 18-12-2026; provisional, P854–P856)

**Base:** el rito funerario castreño no se conoce y no hay tumbas en los castros (`guerra-creencias-y-comercio.md` §3.4); que la casa pare el trabajo es [RECONSTRUCCIÓN] de Iria (`sonido.md` §12 y §15.7). Los días son **regla del estudio**, sin fuente: equilibrio. **Sensación:** una muerte se nota en el castro sin hundir a la casa; en Una vida, volver al campo al día siguiente es una decisión.

- **Quién:** los miembros de la casa provisional del muerto (la del día de la muerte) con `edad_trabajo` o más, en el castro del jugador. Toda muerte de alguien que vive en una casa del castro, también la de un niño (la misma regla para todos). El de fuera (un ladrón muerto) no tiene casa aquí: sin duelo.
- **Cuántos días:** `dias_duelo` = **3**, desde el día siguiente a la muerte. En los días de siega de la casa (meses VII–IX con `segar_trillar` en el plan de la casa, la regla de `en_siega` de `conversacion.md` §13.1) se queda en `dias_duelo_faena` = **1**: la siega no espera, y una muerte por azar no debe perder la cosecha de una casa. Dos muertes que se solapan alargan hasta el final de la última.
- **Qué se para:** las tareas del calendario y lo no fijo (labrar, sembrar, segar, construir, acarrear, recolectar, cazar y pescar, explorar, hilar y tejer). Las zonas no los mandan (el «no» seguro, en gris, «de duelo») y no cuentan para la obra común. **Siguen** las tareas fijas de la casa y del castro (agua y leña, cocina, molienda, niños, enfermos, su turno de pastoreo): el ganado y la lumbre no esperan.
- **Qué hacen:** actividad nueva **`duelo`** (código al final de `actividades.json`; lugar `casa`, la dureza de `descansar`, sin práctica de habilidades), para que la presentación y el sonido sepan qué pasa (§15.7). El **primer día por la mañana**, lugar `fuera`: el rito, fuera del castro y sin mostrar nada.
- **Quién lo aplica y cuándo:** la **agenda**, en `plan_today`, al empezar el día, leyendo los `kDeath` (2) del día anterior; después de las fiestas (si cae una fiesta, la casa de duelo no va: se queda en `duelo`; el sonido ya acorta la fiesta, `sonido.md` §15) y antes de `mind_children` y de la persona llevada. En Una vida, la orden de persona (600) va encima (P385): tu persona puede ir a trabajar. Cómo guarda los días que quedan (estado pequeño o derivado de los últimos días del registro, ADR 0029) lo decide Antía. Cambia la huella de oro de la fundación; con `dias_duelo` = 0 todo da lo de antes.
- **Qué ve el jugador:** en el parte, «La casa de {cabeza} guarda duelo» el primer día; en `gente`, «de duelo» en esa casa; en el encargo, el «no» en gris.
- **Métricas (sin medir):** D1, horas de trabajo perdidas por duelo < 1 % de las del año (50 partidas de 10 años); D2, comida C1–C9 y construcción K1–K11 siguen cumpliendo; D3, ningún duelo de más de 1 día dentro de la siega. Si D1 no cumple, se baja `dias_duelo` antes que tocar la regla.

**Revisión de Iria (18-12): apto con cambios, sin veto.**
- **Nada lo contradice.** El rito funerario del Hierro del Noroeste no se conoce: no hay necrópolis por la acidez del suelo y por prácticas que no dejaban tumbas visibles [CONSENSO]; cremación sin cementerio, exposición, ríos o lugares fuera de las murallas son hipótesis [DEBATIDO] (`guerra-creencias-y-comercio.md` §3.4). La regla no afirma ningún rito: solo que la casa deja el trabajo y que algo pasa fuera del castro, y eso coincide con lo que dije en `sonido.md` §12 y con §15.7 y §15.10 (sin plañideras, sin música, sin mostrar el cuerpo). Tampoco choca con el banquete de duelo de `cooperacion-y-conflicto.md` (fila de banquetes, [RECONSTRUCCIÓN] por analogía): no hace falta ahora.
- **Nada lo apoya con fuente.** Ninguna fuente antigua ni dato arqueológico dice cuántos días se paraba ni si se paraba. Que la casa deje el trabajo es [RECONSTRUCCIÓN] débil, con una analogía general: las sociedades campesinas marcan la muerte con días de duelo. No hay ningún paralelo concreto en la biblia. Los 3 días y el 1 en la siega son **convención del juego** (equilibrio), no historia. Que la siega se imponga al duelo es razonable (la comida de la casa depende de ella) y no necesita fuente.
- **Cambio 1 (obligatorio): la certeza en el códice.** Texto propuesto: «No sabemos cómo guardaban duelo en los castros ni qué hacían con los muertos: casi no hay tumbas. Que la casa deje el trabajo unos días es una suposición del juego [RECONSTRUCCIÓN]; los tres días, uno en la siega, son una convención del juego. El rito ocurre fuera del castro y no se muestra, porque no sabemos cuál era.» El parte («guarda duelo») y `gente` («de duelo») no deben decir nada más del rito.
- **Cambio 2 (obligatorio): el primer día `fuera`.** Que no tenga un lugar concreto (ni río, ni pira, ni monte): ninguna de las hipótesis de §3.4 es consenso. «Fuera del castro» y nada más, también en la presentación.
- **Cambio 3 (menor): la base de este apartado.** Ya dice que es [RECONSTRUCCIÓN] y que los días son regla del estudio; basta con citar también `guerra-creencias-y-comercio.md` §3.4 por las hipótesis [DEBATIDO], para que nadie convierta el «fuera» en uno de ellos.

### 3.7 Comida: lo mínimo de H1.5 para que el año no mienta

| Pieza | Regla mínima | Parámetros | Base |
|---|---|---|---|
| **Comida de cada casa** | Una reserva en kilocalorías y, aparte, la simiente de cada cultivo. La simiente no se come salvo decisión de la casa (dilema 1, opción d) | — | Almacenamiento familiar (Sastre 2004: 102, [DEBATIDO]) |
| **Consumo** | Por persona y día, según unidades de consumo por edad y sexo: niños de 0–9, 0,5; 10–14, 0,8; 15–19, 1,0; mujeres adultas, 0,8; hombres adultos, 1,0; mayores de 60, 0,8; embarazo y lactancia, +0,15. La unidad se fija para que la media del castro dé 2200 kcal por persona y día (con el grupo fundador, unas 2800 kcal la unidad) | 2000–2500 kcal por persona | `data/economia.json` (`energia_persona_dia`); pesos de Sahlins como convención (`trabajo-tiempos-y-rendimientos.md` §8.1), [RECONSTRUCCIÓN] |
| **Cosecha** | Al terminar la trilla: superficie × rendimiento × multiplicador del tiempo del año × parte segada a tiempo | 700 kg/ha (400–1000); 3300 kcal/kg | `data/economia.json`; `economia-dieta-y-calendario.md` §4.1; `tiempo-anual-y-cosechas.md` |
| **Tiempo del año** | El generador de `tiempo-anual-y-cosechas.md`: año normal o lluvioso con rachas, y siete sucesos por ventana con su efecto en cada cultivo | Probabilidades de su tabla | 0016 §2; P5, P6 y P8 |
| **Leche y carne** | Leche de abril a agosto por cabeza que pare; carne en la selección de otoño y la matanza | Leche por parto: 200 L la vaca, 25 L la oveja y 50 L la cabra | `ganado-rebanos-y-manejo.md` §5.1 [RECONSTRUCCIÓN]. Carne: 1500–2500 kcal/kg de carne con su grasa (la misma ficha, comprobación con la dieta) y unas 1300 kcal/kg la de caza magra (`caza-pesca-metodos-y-poblaciones.md`), las dos [SIN VERIFICAR]. Leche, orientativa y [SIN VERIFICAR] (tablas de composición actuales vistas solo a través de terceros; USDA y FAO bloqueados): vaca, unas 600–680 kcal/L; cabra, 600–730; oveja, 950–1100. Equilibrio con esas horquillas (revisado por Iria, 16-12) |
| **Bellota, caza, pesca y recolección** | Por horas trabajadas, con un rendimiento fijo por estación (aún sin poblaciones que se agoten) | Bellota 10 kg/h recogida, más procesado; caza y pesca, pequeñas (≈ 3 % de la carne, 0009) | `trabajo-tiempos-y-rendimientos.md` §5.3; 0009 |
| **Pérdidas en el almacén** | Al día, y más si el grano se guardó húmedo (dilema 2, opción a) | 12 % al año (5–25 %) | `data/economia.json` |
| **Ración** | La casa come su necesidad si tiene; con una norma de ración, el 90 % o el 80 %; si no tiene, lo que haya | — | 0016 §3 |
| **Hambre** | Cada persona acumula los días que come menos del 80 % de su necesidad. Con hambre baja la capacidad de trabajo (×0,9 y luego ×0,75), y con hambre larga sube la mortalidad de todas las edades, más en el destete y la vejez (reparto por edad de `crisis-demograficas.md`, [DEBATIDO]; P106), enganchada a la demografía de fondo | Calibración de 0016 §3: en el año malo, de +30 a +150 % de muertes | 0016 §3; `crisis-demograficas.md` |
| **Cansancio y ánimo** | Uno de cada por persona, de 0 a 100. El cansancio sube con las horas por encima de lo normal y baja al descansar; el ánimo, con el hambre, el esfuerzo extra, el abrigo, las fiestas y los resultados | Equilibrio | `personas.md` §3–§4, reducido a lo mínimo |

**Lo que se queda fuera del año 1, y se dice en la demo:**
- el ganado va en recuentos por casa con partos y muertes por tasas, no animal a animal (P9 llega con el sistema de ganado);
- la fauna no se agota todavía;
- no hay maestría (la capacidad depende de la edad, el sexo y el estado);
- no hay epidemias, solo la mortalidad de fondo;
- no hay conflictos con los vecinos, comercio ni intercambios con los vecinos simplificados.

Así el prototipo no miente: lo simplificado se ve como simplificado y ninguna cifra se enseña con más precisión de la que tiene (semanas en horquilla, no kilos).

#### 3.7.1 Criterios de la comida (provisional, 0020; P105–P113)

_Para `galsim_food_criteria --semillas N --comprobar` (Antía), como los de la agenda (P87) y la asamblea (P97). Roi, 16-12. **Todas las horquillas son de equilibrio** salvo donde la columna «Base» cita una decisión o un dato de la biblia; ninguna está medida todavía._

**Definiciones comunes:**
- **Tipo de año** (P105), por la cosecha conjunta del año frente a la de un año sin sucesos (`tiempo-anual-y-cosechas.md` §5): **normal**, 80 % o más; **escasez**, 60–80 %; **año malo** (mala cosecha grave), menos del 60 %. Como el año malo sale 1 de cada 16, la herramienta puede **forzar el tipo de año** con una opción de pruebas que el jugador no ve; si no, no hay muestra.
- **Semanas de reserva** (P109): comida de la casa (grano, legumbre, bellota, carne y leche guardadas; **sin la simiente**) ÷ lo que come la casa en una semana a ración plena. Es la cifra que ve el jugador, en horquilla.
- **Pares de semillas:** cuando un criterio compara dos situaciones (orden sí o no, año normal o malo), se usan **las mismas semillas** en las dos, para que la diferencia sea la de la decisión y no la del azar.
- **Normas forzadas:** para medir el efecto de una norma se aplica con una orden de prueba, sin votación (lo que se mide es la comida, no la asamblea).
- **Fin del año** = 365 días después de la llegada (víspera del segundo hueco de primavera).

| # | Criterio | Qué se mide (semillas) | Horquilla aceptable | Base |
|---|---|---|---|---|
| C1 | **El año normal cuadra** | 200 semillas, sin órdenes, año forzado a normal: (a) comida producida en el año ÷ comida necesaria; (b) semanas de reserva medias del castro a fin de año; (c) parte de la energía comida que viene de la bellota; (d) personas que llegan a hambre larga | (a) 0,85–1,05; (b) 10–18 semanas; (c) 5–25 %; (d) ninguna en el 95 % de las semillas o más | (a) cuenta a mano de §3.8 (≈ 20 de 20,9 millones de kcal); (b) se llega con 16–20 semanas (§3.1) y «algo corto» al segundo hueco (§3.8), equilibrio; (c) `data/economia.json` (bellota 10 %, 5–25 %); (d) «escasez frecuente, hambre mortal rara» (`tiempo-anual-y-cosechas.md`, implicación 5) |
| C2 | **Escasez frecuente, hambre mortal rara** | 200 semillas, sin órdenes, tiempo sorteado, año 1: (a) muertes con hambre larga; (b) partidas con alguna casa en el dilema 1 | (a) 0–1 en el 95 % de las semillas o más; (b) 40–80 % | §6 (las dos métricas ya acordadas); `crisis-demograficas.md` §2.1; 0016 §3 |
| C3 | **El año malo mata lo que toca, y a quien toca** | 500 pares de semillas, sin órdenes, dos años; el año 1 forzado a malo frente al mismo año forzado a normal. Muertes del castro desde la trilla del año 1 hasta la del año 2 (incluye el segundo hueco de primavera) (P110). Igual con escasez frente a normal | Año malo: **+30 a +150 %** de muertes, y al menos el 60 % del exceso en menores de 5 y mayores de 60. Escasez, en dos medidas (P610): **C3c, la comida sola** (sin necesidades ni zonas), de 0 a +15 %; **C3d, con todo encendido** (necesidades y zonas), de 0 a +25 %: los 10 puntos de más son hambre con cansancio y mal de pecho, una interacción buena. Bellota: más parte de la energía en el año malo que en el normal en el 80 % de los pares o más (revisión de Iria, 16-12) | Año malo: 0016 §3 (decisión del director) y `crisis-demograficas.md`; 500 pares por el problema de los números pequeños (§1.3: un castro de 28 tiene ≈ 1 muerte al año). Escasez: «escasez no es mortandad» (`tiempo-anual-y-cosechas.md` §4, punto 4) y `crisis-demograficas.md` (+5 %, 0–15 %). Bellota: nota de `data/economia.json` («más en años malos») |
| C4 | **El hambre se nota en el trabajo** | Los mismos pares de C3: horas trabajadas por adulto de abril a julio del año 2, año malo frente a normal | Bajan entre un 5 y un 25 % | §3.7 (×0,9 y ×0,75); equilibrio |
| C5 | **La ración estira lo que toca y cuesta** | 200 pares, sin otras órdenes: ración prudente (90 %) o corta (80 %) desde la asamblea de primavera, frente a ración plena. (a) Comida consumida hasta la siega ÷ la de ración plena; (b) partidas con dilema 1; (c) ánimo medio de abril a julio | (a) 90 %: 0,88–0,92; 80 %: 0,78–0,82. (b) Baja al menos un 25 % con el 90 % y un 50 % con el 80 %, frente a ración plena. (c) Con el 80 %, más bajo que con ración plena en el 90 % de las semillas o más | 0016 §3; catálogo §3.3 («estirar las reservas frente a rendir menos y peor ánimo»); P107; (b) y (c), equilibrio |
| C6 | **Las pérdidas del almacén son las de los datos, y el grano húmedo pierde más** | (a) 200 semillas, sin órdenes, año normal: pérdidas del año ÷ reserva media del año. (b) 200 pares con el suceso E (lluvia en la siega) forzado y el dilema 2 respondido con a (segar entre aguaceros) frente a b (esperar): ritmo de pérdida del grano húmedo frente al seco, y grano que queda a fin de año | (a) 10–14 %. (b) El grano húmedo pierde de 1,7 a 2,3 veces más deprisa (P108); con la opción a queda más grano a fin de año que con la b en el 60–90 % de las semillas (ni gratis ni inútil) | (a) `data/economia.json` (`perdidas_almacen_anio`, 12 %, 5–25 %, equilibrio); (b) §3.4, dilema 2, y §6 («Siega») |
| C7 | **Las normas de comida de la asamblea tienen efecto** | 200 pares por opción, cada una forzada frente a lo que harían sin ti: semanas de reserva a fin de año (y simiente guardada) | Cada opción mueve la reserva en el sentido esperado en el 80 % de las semillas o más: **suben** la ración 90 % y 80 %, guardar una reserva para año malo, mucha bellota y sacrificar más ganado; **bajan** el banquete de fin de siega, guardar simiente para ampliar (baja la comida, sube la simiente), ampliar la siembra de invierno y el banquete del solsticio. Entre la opción más prudente y la más gastadora, **4 semanas o más** de diferencia media | §3.3 (qué está en juego en cada propuesta); §6 («Las decisiones importan», ≥ 4 semanas) |
| C8 | **La asamblea deja de ser fija** | `galsim_assembly_criteria`, 200 semillas, con la comida real en lugar del sustituto «poca comida = 0» (P91) | Objetivo: como mucho 9 de 28 opciones con el mismo resultado en el 90 % de las semillas (1 de cada 3, P97). Para cerrar esta etapa basta con **14 o menos** (con la comida real, 15; con el ajuste de P150, **6**, medido el 16-12), con las demás explicadas opción por opción (P111). Las tres cifras de P97 (sale tal cual 40–65 %, de alguna forma 70–92 %, se aplaza o no sale 8–30 %) siguen dentro | P97; P91; `asamblea-datos.md` §10.1 |
| C9 | **Nada absurdo** | 200 semillas × los cinco guiones de §6 (sin órdenes, prudente, atrevido, trabajador y festivo), cada día | Cero casos de: reserva o simiente negativas; descuadre en la cuenta de una casa (lo que tenía + lo que entra − lo que come − pérdidas − simiente − banquetes − préstamos ≠ lo que tiene, en enteros, sin redondeos perdidos); simiente comida sin el dilema 1 o sin su suceso en el registro; un menor de 5 años muerto con hambre larga en un año normal sin órdenes; alguien con hambre en una casa con más de 2 semanas de reserva sin norma de ración (P112); una muerte «de hambre» sin hambre larga. Y además: con ración plena, la media del castro come **2090–2310 kcal** por persona y día | §3.7 (consumo, simiente, ración); `data/economia.json` (2200, rango 2000–2500); causa «de hambre» (`asamblea-datos.md` §10.5) |

**Cierre de la comida (Roi, 16-12; ADR 0031):**

- **Ajuste de C8 (provisional, P150).** Con la comida real salían 15 de 28 opciones fijas. Las fijas eran casi todas ajenas a la comida, y lo eran por dos motivos: (1) opciones con un solo motivo flojo (un riesgo de 0,2–0,3 y nada más), que con seis casas siempre salen; y (2) indicadores que valen lo mismo en todas las casas ese día (`sin_techo` es todavía un sustituto fijo, P91). Propuesta: dar a cada opción **la razón que de verdad la mueve**, con una de las que ya varían entre casas (comida, brazos, ganado, carácter). Cifras para `data/asamblea.json` (solo cambian estas opciones; lo demás, igual):

| Opción | Antes | Propuesta | Por qué |
|---|---|---|---|
| siembra_primavera b (más mijo y panizo) | riesgo 0,3 | riesgo **0,6** | Es apostar la cosecha a septiembre: lo quieren las atrevidas |
| siembra_primavera c (más habas) | riesgo 0,2 | riesgo **0,5**, esfuerzo **0,2** | Se siembran ya, en marzo, cuando faltan manos para las cabañas |
| siembra_primavera d (menos campo, más cabañas) | sin_techo 0,5; poca_comida −0,6 | sin_techo **0,3**; poca_comida **−1,0** | Sembrar menos asusta a la casa corta de comida |
| siembra_invierno a (mantener y comer el resto) | riesgo 0,4; poca_comida 0,7 | riesgo **1,0**; poca_comida **0,3** | Sembrar poco es arriesgar el año que viene |
| siembra_invierno c y d (más escanda, más cebada) | riesgo 0,2 | riesgo **0,6** | Cambiar la mezcla es una apuesta |
| techo b (a medias) | sin_techo −0,4; niños −0,3 | sin_techo **−0,3**; niños −0,3; poca_comida **+0,4** | La casa corta de comida quiere el campo |
| techo c (campo primero) | sin_techo −0,8; niños −0,6; poca_comida 0,3 | sin_techo **−0,6**; niños −0,6; poca_comida **0,6** | Ídem, más fuerte |
| guardar a (simiente para ampliar) | poca_comida −0,4 | poca_comida **−0,2** | — |
| guardar c (reserva de año malo) | poca_comida −0,5; niños −0,2 | poca_comida **−0,3**; niños −0,2 | — |
| esfuerzo_siega c (sin esfuerzo) | riesgo 0,5 | riesgo **0,8**; poca_comida **−0,4** | Quien va justo de comida no quiere arriesgar la mies |
| obra a1 (parapeto, 1 tramo) | esfuerzo 0,5 | esfuerzo 0,5; ganado **+0,2** | El parapeto guarda el ganado del robo (`arquitectura-…` §2) |
| obra a2 (parapeto, 2 tramos) | — | ganado **+0,5** | Ídem |
| obra c1 (cercado, 1 tramo) | esfuerzo 0,4 | esfuerzo **0,5** | Que las casas con pocos brazos lo noten |
| roturar a | esfuerzo 0,5; ganado −0,4; poca_comida 0,2 | esfuerzo **0,4**; ganado **−0,5**; poca_comida **0,5** | Roturar es más campo para la casa que va corta y menos monte para la que tiene ganado |

- **Medido** con `galsim_assembly_criteria --semillas 200` (release, semillas 1000–1199) sobre una copia de `data/` (el archivo del repositorio no se ha tocado): **6 de 28 fijas** (antes 15), es decir, **cumple el cierre (≤ 14) y el objetivo de P97 (≤ 9)**. Las otras cifras de P97 siguen dentro: sale tal cual 46,3 % (40–65), de alguna forma 88,2 % (70–92), se aplaza o no sale 11,8 % (8–30); insistir siempre deja la confianza por debajo de «poco» en el 99,5 % (≥ 80); casas de mujeres, 12,4 %.
- **Las 6 que siguen fijas, explicadas (P111):** techo b (sale con rebaja el 100 %) y siembra_primavera d (sale el 100 %) dependen de `sin_techo`, que es un sustituto igual para todas las casas hasta que la construcción lo dé de verdad; guardar a y c (con rebaja el 94 y el 96,5 %) se votan el 21-6, en el fondo del hueco, cuando todas las casas van cortas (`poca_comida` llega a su tope); siembra_invierno a (sale el 98 %) y roturar a (con rebaja el 95 %) caen en asambleas con la comida recién cosechada o el invierno, con poca diferencia entre casas el año 1. En un año malo o en el año 2 deberían moverse.
- **Riesgo:** «se aplaza o no sale» queda en 11,8 % (antes 11,3), pero en una variante intermedia (obra a1 con ganado 0,4) bajó a 9,2 %, cerca del suelo de 8: no conviene tocar más las opciones sin rebaja sin volver a medir. Las cifras son de una sola tanda de 200 semillas.

- **Respuestas a Antía (16-12):**
  1. **106 b, «lo justo»: ¿qué se hace con lo que sobra?** Nada especial: se queda en la comida de la casa, sufre las pérdidas del almacén como lo demás (C6) y se come en su orden. «Lo justo» quiere decir que **no se aparta** nada (ni reserva para año malo ni simiente de más), no que se tire o se regale. Cuando haya economía, lo que sobre podrá ir a cerdos, a intercambios o a banquetes que decida la casa; hoy no.
  2. **¿La reserva de año malo cuenta en las semanas que ve el jugador (P122)?** **Sí** (es comida), pero **se enseña aparte**: «para unas 14–16 semanas, de ellas unas 8 apartadas para un año malo». Y para que guardarla tenga efecto (hoy C7 la ve plana), propongo (P151) que la casa **no cuente la reserva al decidir si se raciona sola** (P115) ni para el disparador del dilema 1: quien aparta una reserva aprieta antes el cinturón, y por eso llega con más semanas a fin de año. Así 106 c sube la reserva en el sentido que pide C7. Sin medir: lo mide Antía con `galsim_food_criteria`.
  3. **¿Ajusto yo C8?** Sí: es la tabla de arriba. Lo aplica Antía en `data/asamblea.json` y vuelve a pasar `galsim_assembly_criteria --semillas 200 --comprobar` y la prueba de oro si cambia alguna huella (la asamblea no tiene estado hasta la primera votación, así que la fundación sin propuestas no debería cambiar).

**Cómo se mide la reserva de año malo en C7 (Roi, 16-12; provisional, P185).** Antía tiene razón: la 106 c se aparta en la trilla (31-7) y P151 solo actúa cuando la casa decide racionarse, es decir, en el hueco del año 2, que empieza justo el día en que C7 mira (365 días). A los 365 días la comida es la misma con reserva o sin ella, solo que una parte está apartada: C7 tenía que salir plano.
- **Regla nueva:** la 106 c (y solo ella) se juzga en la **víspera de la cosecha de invierno del año 2** (el día anterior a `fecha_cosecha_invierno` del segundo año; hoy, 30-7 del 299 a. C., 497 días tras la llegada), con dos años simulados y el año 1 forzado a normal. Es el fondo del segundo hueco: el momento en que se ve si apartar sirvió. Las demás opciones siguen a los 365 días, porque ya cumplen ahí.
- **Horquilla:** la reserva **sube** las semanas en la víspera en el 80 % de los pares o más, y lo paga: **más días de casa con ración** en el hueco del año 2 que sin ti (el precio que se ve en la pantalla de estación). Las demás cifras de C7 no cambian (el ≥ 4 semanas entre extremos sigue a los 365 días).
- **Medido** (maqueta en el scratchpad sobre `galsim_food_criteria`, sin tocar el repositorio; 100 semillas, año 1 normal): con la 106 c tal como la prueba C7 (8 semanas y banquete), **+0,89 semanas** en la víspera, **sube en el 100 %**, y quedan **3,8 semanas apartadas** sin tocar; el precio, **682 días de casa con ración frente a 423** sin ti (+61 %). Sin banquete, +1,06. A los 365 días, +0,01, como vio Antía. Para comparar, «lo justo sin banquete» da +0,17 en la víspera, y la ración prudente, +0,97.
- **Lo que no mide:** la reserva existe para un año malo **que venga después**. Con el año 1 forzado a malo no ayuda (+0,03 semanas, 0,41 muertes de hambre por partida con ella y sin ella, 200 semillas): de una cosecha mala no se aparta nada. La prueba de verdad es forzar **el año 2** a malo y mirar el hueco del año 3; queda como C3 bis, deseable, cuando la herramienta pueda forzar el tiempo de un año que no sea el primero. No bloquea el cierre.
- **Aviso para el equilibrio (sin tocar):** en la misma maqueta, con el año 1 normal, **el 99 % de las partidas tiene alguna casa en el dilema 1 en el hueco del año 2** (el 76,5 % en el año 1, C2b). §3.8 ya preveía llegar «algo corto» al segundo hueco, y lo prueban las 4,95 semanas medias que quedan en la víspera; pero casi siempre es demasiado para un dilema que debería dar que pensar. Lo miro con la campaña (objetivo «El segundo hueco» del capítulo 2, `campanas.md` §4.2) antes de proponer nada.

**Coste de la herramienta:** C3 son 500 pares de dos años; el resto, un año. Si en `debug` tarda demasiado, C3 puede ir solo en `release` o con `--semillas` más bajo en la CI, como la prueba de rendimiento.

**Lo que no se mide aún:** la caída de bodas y nacimientos en el año malo y su rebote (`crisis-demograficas.md`, «Parámetros para la simulación», crisis de subsistencia): §3.7 solo engancha el hambre a la mortalidad. Llega con la demografía de crisis.

### 3.8 Cuenta a mano del año (sin medir en la simulación)

Guion propio con las cifras de `trabajo-tiempos-y-rendimientos.md`, `data/economia.json` y la situación de partida de §3.1, para un grupo de 26 personas: 16 adultos, 1 de 12–15 años, 4 de 6–11 y 5 de 0–5, en 6 casas. **No es una medición:** la repetirá Antía con el prototipo (§6).

| Qué | Cifra | Lectura |
|---|---|---|
| Comida que necesita el castro en un año | 20,9 millones de kcal (unos 6300 kg de grano equivalente) | — |
| Campos objetivo | 10,4 ha de cereal: 7,3 de invierno y 3,1 de mijos, más 1 ha de habas | Al llegar hay sembradas 5,1 ha de invierno (70 %) |
| Hueco de primavera (del 20 de marzo al 15 de julio) | 6,7 millones de kcal; con algo de leche, unos 1900 kg de grano | Una reserva media de 16 semanas da 1940 kg: llega justa, y las casas por debajo de la media no llegan → **dilema 1** |
| Cosecha de invierno del año 1 | Unos 3600 kg | Sembrar en otoño la superficie completa (7,3 ha) pide unos 1030 kg de simiente: **comer o sembrar** |
| Comida producida en el año (cereal, mijo, habas, leche, carne, bellota y caza) | Unos 20 millones de kcal | Casi la necesidad del año. El castro llega al segundo hueco de primavera algo corto si amplía campos: la tensión del segundo año |
| Horas de trabajo del año sin obra común | Unas 26 000 h: campo, 4000; molienda y descascarillado, 6300 (casi una cuarta parte del total); leña, 1900; agua, 950; cocina, 2200; pastoreo, 3900; hilado y tejido, 2400; cabañas, 2400; bellota, 1200 | Unas 1450 h por adulto (cada niño cuenta según su edad) |
| Con una obra común de 50 jornadas por adulto | +7200 h → 33 000 h | Unas 1850 h por adulto, en el extremo alto de las analogías (los tupuri, unos 190 días de todo tipo de trabajo). **La obra común se paga en descanso** |
| Uso de la capacidad máxima (jornada más velada, 320 días) | 39 % sin obra; 50 % con obra | El trabajo no es el cuello de botella; lo son el calendario, el tiempo y la comida |
| Siega de julio | 5,1 ha: de 2 a 5 días de siega con todos o con la mitad de los adultos | **El dilema 2 es de ventana de tiempo, no de brazos** |

Conclusiones para el diseño:
1. La tensión del año está en la **comida a destiempo** (primavera), en el **tiempo** (siega) y en el **descanso** (obra común), no en la falta de manos.
2. La molienda es la tarea más pesada: el molino rotatorio será un salto visible más adelante (`trabajo-tiempos-y-rendimientos.md`, implicación 4).
3. La reserva de partida es el mando principal de la dificultad del primer año.

## 4. Qué necesita del núcleo (para Antía)

Antía hará la agenda por franjas y la cola de órdenes (0020 §1). Lo técnico es suyo; aquí va **qué tiene que entrar y salir** para que el diseño funcione.

### 4.1 Las órdenes de la cola: contrato con la cola de Antía (ADR 0022)

_Contrato para programar las propuestas y los dilemas sobre la cola de órdenes de Antía (ADR 0022, `orders.hpp`): un tipo, un sujeto, 4 enteros y el día en que se aplica. Los nombres en el código, en inglés, los pone Antía; aquí van en castellano. Sustituye a los dos tipos genéricos del borrador del 15-12._

**Reglas comunes:**
1. **Un tipo de orden por propuesta (13) y por dilema (4).** Las reclama el sistema de la asamblea:
   - vota con las reglas de §3.2;
   - si sale, deja la norma acordada en el estado del castro;
   - la ejecuta el sistema que se indica en cada fila.
   - _Sugerencia:_ tipos 100–112 para las propuestas y 200–203 para los dilemas, para que se lean bien en los guiones. Antía decide.
2. **Los parámetros son cantidades en unidades enteras,** no letras de opción:
   - el núcleo valida el **rango** de cada parámetro;
   - el catálogo de `asamblea.json` dice qué cantidades corresponden a cada opción (a, b, c…) y cuál es su rebaja;
   - la interfaz solo ofrece las opciones del catálogo (P35). Si un día el director quiere elegir cantidades libres, solo cambia la interfaz.
3. **El cuarto parámetro es siempre «insistir»** (0 o 1), en propuestas y dilemas.
   - Antes de enviar, la interfaz **sondea**: una consulta de solo lectura que no cambia nada y devuelve, por cada casa, su postura, su peso, su razón y el resultado probable.
   - Con eso el jugador decide si insiste: ve el precio antes de pagarlo.
   - Como las órdenes se aplican al empezar el día, antes que ningún sistema, el sondeo de la víspera coincide con la votación. Hay una excepción: insistir en una propuesta baja la confianza y puede cambiar el resultado de las siguientes de la misma asamblea. La interfaz lo avisa.
   - **Petición a Antía:** la consulta de sondeo en la interfaz C (orden de prueba → posturas y resultado, sin tocar el mundo).
4. **«Lo que harían sin ti» no es una orden.** Si el día de la asamblea o del dilema no llega orden de ese tipo, el sistema aplica la opción por defecto (la marcada con «·» en §3.3). Un guion vacío es el jugador que calla. Si llega una orden igual a la opción por defecto, se rechaza: «Eso ya lo iban a hacer las casas.»
5. **Qué día:**
   - **Asambleas:** la simulación para al cerrar la víspera (pantalla de estación, §2.2) y las órdenes llevan el día de la asamblea: 21 de marzo, 21 de junio, 22 de septiembre y 21 de diciembre. La primera es el día 1 del guion, el siguiente a la llegada: el grupo se junta la primera tarde en el cerro.
   - **Dilemas:** el núcleo abre el dilema durante el día D, con un suceso «dilema abierto» y su número, y para al cerrar D. La respuesta lleva el día D + 1. Sin respuesta, el día D + 1 se aplica «lo que pasará si no dices nada».
6. **Cuántas:** como mucho 3 propuestas por asamblea, y una sola de cada tipo. Una respuesta por dilema.
7. **Resultados que no son rechazo:** «sale adelante» y «sale con rebaja» son órdenes aplicadas. La rebaja va en el suceso «resultado de una propuesta», con las cantidades que de verdad se aprobaron. Que una casa no cumpla una norma aprobada no es un rechazo: es un suceso posterior («norma incumplida»).

**Motivos de rechazo y texto que ve el jugador.** Los cuatro primeros ya existen en la cola; los tres últimos son nuevos y se añaden al final, sin renumerar.

| Motivo (código) | Cuándo | Texto para el jugador |
|---|---|---|
| Sujeto no válido (`kInvalidTarget`, 2) | La casa ya no existe o se fue; el castro no es el del jugador; el vecino no es vecino | «Esa casa ya no está en el castro.» · «Ese castro no es vecino vuestro.» |
| Parámetros no válidos (`kInvalidParams`, 3) | Fuera de rango, o igual a la opción por defecto | «Eso no se puede proponer así.» · «Eso ya lo iban a hacer las casas.» |
| No es posible hoy (`kNotPossible`, 4) | Fuera de la asamblea de su estación, o falta lo que pide (simiente, mies, obra en marcha). El texto concreto va en cada fila | «Eso no se trata en la asamblea de verano.» y los de cada fila |
| No estuvieron de acuerdo (`kDeclined`, 5) | No sale en la votación, o dice que no el castro vecino o las personas afectadas | «La asamblea no lo aprobó.», con las posturas de §2.3. Si dice que no un vecino o una pareja, el texto de su fila. **Petición a Antía:** que el suceso diga quién dijo que no (la asamblea, el castro vecino o las personas), por ejemplo en la mitad baja del valor |
| **Nuevo:** se aplaza (6) | Apoyo entre −0,15 y +0,15 y la propuesta no tiene rebaja (§3.2) | «La asamblea lo deja para más adelante. Puedes volver a llevarlo a la próxima, si es de su estación.» |
| **Nuevo:** sin sitio (7) | Ya hay 3 propuestas en esta asamblea, o ya hay una de ese tipo | «Ya llevas tres propuestas a esta asamblea.» · «Eso ya está en la asamblea.» |
| **Nuevo:** asunto cerrado (8) | El dilema ya se respondió o caducó, o la asamblea ya pasó | «Ese asunto ya se cerró.» |

**Propuestas de la asamblea.** Sujeto: el castro del jugador (id del asentamiento) en todas. En «opciones», el valor de cada parámetro y la opción por defecto, que es la marcada con «·» en §3.3. Todas las cantidades son de **equilibrio** y van a `asamblea.json`.

| Propuesta (estación) | Parámetros: rango y unidades | Opciones → parámetros | Rebaja | Sistema que la ejecuta | Rechazos propios (texto) |
|---|---|---|---|---|---|
| **¿Techo o campo primero?** (primavera) | p0: parte de los brazos de cada casa sin techo que va a su cabaña, en % (0–100). p1: plazo en días desde la asamblea (0 = hasta tener techo; 1–60) | a) 100, 0 (por defecto); b) 50, 0; c) 0, 0 (las cabañas, tras sembrar el mijo) | Plazo de 20 días | Trabajo (reparto de §3.6) | — |
| **Siembra de primavera** (primavera) | p0: mijo y panizo, en % de la superficie de primavera (0–100). p1: habas, en % (0–100; p0 + p1 = 100). p2: superficie, en % de la que pide cada casa (50–100) | a) 76, 24, 100 (por defecto); b) 85, 15, 100; c) 60, 40, 100; d) 76, 24, 75 | Ninguna (se aplaza) | Campos, con la simiente de cada casa | «No hay simiente de habas para tanto.» (o de mijo) |
| **¿Se raciona hasta la siega?** (primavera e invierno) | p0: ración, en % de la necesidad (80–100). p1: tirar de la bellota guardada para cubrir lo que falta (0 o 1). p2: duración en días (0 = hasta la primera cosecha del cereal de invierno; 1–120) | a) 100, 0, 0 (por defecto); b) 90, 0, 0; c) 80, 1, 0 | La ración, 5 puntos más alta | Comida: cada casa en su cocina, con el cumplimiento de §3.2 | — |
| **Pedir una yunta prestada a Alto do Castro** (primavera) | p0: castro al que se pide (id). p1: días de préstamo (7–30). p2: jornadas que se ofrecen a cambio en su siega (4–20) | a) Alto do Castro, 21, 10; b) no: sin orden (por defecto) | 14 días | Relaciones entre castros: el vecino decide con sus reglas, sin jugador. Después, trabajo (labrado más rápido) y la deuda de jornadas | No del vecino: «El castro viejo no la presta: la necesita para su labranza.» No es posible: «En el castro viejo no hay yunta libre.» |
| **Esfuerzo extra en la siega** (verano) | p0: jornada máxima en horas (0 = sin esfuerzo extra; 10–12). p1: cuándo (0 = todos los días hasta acabar; 1 = solo con amenaza de lluvia). Vale hasta acabar la siega del cereal de invierno | a) 12, 0; b) 12, 1 (por defecto); c) 0, 0 | Jornada de 11 h | Trabajo: jornada, cansancio y ánimo (0015 §9) | — |
| **Ayuda con Alto do Castro en la siega** (verano) | p0: castro (id). p1: jornadas que se ofrecen en su siega, en total (0–40). p2: jornadas que se piden para la vuestra (0–40) | a) Alto do Castro, 20, 20; b) Alto do Castro, 0, 20 (por defecto); c) Alto do Castro, 0, 0 | La mitad de las jornadas | Relaciones entre castros (*roga* con la cuenta guardada, 0018 §6) y trabajo | No del vecino: «En el castro viejo también están segando: no pueden dar tantas jornadas.» El vecino puede aceptar solo una parte: se aplica con la cifra aceptada |
| **¿Cuánto se guarda tras la siega?** (verano) | p0: reserva para un año malo, en semanas de comida, que no se toca salvo hambre (0–12). p1: simiente de más para ampliar campos, en % de la superficie de este año (0–50). p2: banquete de fin de siega (0 o 1) | a) 0, 40, 0; b) 0, 0, 1 (por defecto); c) 8, 0, 1 | La mitad de p0 o de p1 | Comida (reservas de cada casa) y fiestas (`reunirse`) | — |
| **Siembra de invierno** (otoño) | p0: superficie, en % de la que pide cada casa (40–100). p1: escanda, en % del cereal de invierno; el resto, cebada (30–90) | Superficie: a) mantener (la interfaz calcula el % de este año); b) 100 (por defecto); c) el de este año menos 20. Mezcla: más escanda, 80; más cebada, 40; repartir, 60 (por defecto) | La mitad de la ampliación | Campos (siembra); la simiente sale de la comida de cada casa | «No hay grano bastante: habría que comerse la simiente.» |
| **Bellota** (otoño) | p0: reserva de bellota que busca cada casa, en semanas de su comida (2–10) | a) 3 (por defecto); b) 8 | 5 semanas | Trabajo (horas de `recolectar` en octubre y noviembre) y comida | — |
| **Ganado que pasa el invierno** (otoño) | p0: cambio en lo que se sacrifica en otoño, en puntos del % del rebaño (−10 a +10). La fiesta de la matanza ya existe (0015 §6); con más sacrificio, hay más carne en ella | a) −10; b) 0 (por defecto); c) +10 | La mitad del cambio | Ganado (recuentos por casa) y comida | — |
| **La obra común del invierno** (invierno) | p0: tipo de obra, código fijo que solo se amplía (1 parapeto o cerca del recinto, 2 fosas para grano, 3 cercado para el ganado de noche). p1: tramos (1–2); las jornadas por tramo, en `asamblea.json`. p2: reservado al plano (0 por ahora; ver «Lo que no cabe») | a) 1, b) 2 o c) 3, con 1 o 2 tramos; d) ninguna: sin orden (por defecto) | Un tramo | Obras, con el reparto de §3.6 y la parte de cada casa según sus adultos (0018 §5) | «Ya hay una obra común sin acabar.» |
| **Roturar monte en enero** (invierno) | p0: superficie en décimas de hectárea (5–20) | a) 10 (1 ha); b) no: sin orden (por defecto) | La mitad | Campos y trabajo; resta pasto de monte al ganado | — |
| **Banquete del solsticio** (invierno) | p0: lo que aporta cada casa, en días de su comida (1–3) | a) 2; b) no: sin orden (por defecto) | 1 día | Fiestas (`reunirse`; ánimo, pertenencia y prestigio) y comida | — |

**Dilemas.** El parámetro p0 es siempre el número del dilema abierto (lo da el suceso «dilema abierto»), y p3, insistir.

| Dilema | Sujeto | p1: opción | p2: cantidad, según la opción | Sin respuesta | Sistema | Rechazos propios (texto) |
|---|---|---|---|---|---|---|
| **1 · El hueco de primavera** | La casa en apuros | 1 préstamo de las casas con más reservas · 2 ayuda de los parientes de Alto do Castro · 3 bellota y recolección · 4 comer parte de la simiente de mijo | 1 y 2: semanas de comida que se piden (1–6). 4: % de la simiente de mijo que se come (10–50). 3: 0 | La casa raciona sola, tira de la bellota y, si no basta, come simiente | Comida; relaciones entre casas y entre castros (deudas) | No: «Las casas con grano no quieren prestar tanto.» · «En el castro viejo no les sobra grano.» |
| **2 · Lluvia sobre la mies** | El castro | 1 segar ya y secar bajo techo · 2 esperar · 3 cortar solo las espigas, alto · 4 pedir ayuda a Alto do Castro | 4: jornadas que se piden (5–30). Las demás: 0 | Esperar | Campos (siega), trabajo y relaciones entre castros | No es posible: «La mies ya está segada.» No: «En el castro viejo también están segando.» |
| **3 · La casa que no cumple** | La casa que no cumple | 1 mediar · 2 pedir compensación · 3 excluirla de la ayuda mutua · 4 no intervenir | 2: jornadas de compensación (5–20). 3: días de exclusión (0 = hasta que cumpla; 30–180). Las demás: 0 | No intervenir: las casas lo arreglan entre ellas | Cooperación: obras, *roga* y escala de disputas (0018 §5–§7) | No: «La casa de Clutamus no acepta pagar.» (con su nombre) |
| **Reserva · Una boda con Alto do Castro** | La casa de origen | 1 ofrecer ayuda para su cabaña si se quedan · 2 aceptarlo · 3 proponer que se queden hasta la siega | 1: jornadas de ayuda ofrecidas (10–40). Las demás: 0 | Aceptarlo | Demografía (residencia, 0012) y cooperación | No: «La pareja prefiere irse al castro viejo.» |

**Lo que no cabe en 4 enteros** (no hace falta en el año 1, pero hay que saberlo):
- **La obra con plano.** Con la construcción libre (§9, pregunta 1), una obra necesita forma, sitio, orientación y materiales. **Propuesta:** el plano es una entidad propia del núcleo, con su número, creada con su orden o desde el editor; la orden de la obra lo cita en p2.
- **Elegir qué casas prestan en el dilema 1:** no hay sitio para la cantidad, el insistir y una lista de casas. Prestan las casas con más reservas, según una regla del sistema; si hace falta elegir, sería una orden por casa.
- **Las propuestas libres en modo persona** (decir lo que se quiera en la asamblea) tampoco caben: ver `primera-persona.md`.

**Lo que no es orden:** la pausa, la velocidad y el sondeo, porque no cambian la simulación.

**La interfaz C necesita, además de la cola** (petición a Antía):
- la decisión pendiente: si hay asamblea o dilema, cuál, con sus opciones y su «lo que harían sin ti»;
- el sondeo de una orden sin aplicarla.

- **Reproducible:** misma semilla y mismas órdenes ⇒ mismo resultado; las órdenes se guardan en la partida y en el registro de sucesos (ADR 0022).
- **Unreal** usará la misma cola. Las órdenes de construcción esperan a la pregunta de rumbo 1 (§9).

### 4.2 Lo que sale

- **Agenda:** por persona viva (de Castrolandín y de Alto do Castro), día y franja: actividad principal, lugar y actividad secundaria (0 si no hay). Se consulta por la interfaz C para un día dado.
- **Por casa:** cabeza; miembros; bocas (unidades de consumo) y brazos (adultos equivalentes); comida en kcal y en semanas; simiente por cultivo; campos por cultivo (hectáreas y estado); ganado (recuentos por especie); deudas de jornadas o de grano con cada casa; parte de la obra común y lo aportado; confianza en el jugador; peso en la asamblea; carácter; ánimo y cansancio medios.
- **Para Unreal y el sonido (petición de Uxía, 16-12):** por día, el **tiempo del día** (lluvia de 0 a 4: nada, llovizna, lluvia, chubascos, temporal; viento de 0 a 3; niebla de mañana, helada de noche y calor, sí o no; granizo como suceso T), sacado del generador del año (P5, P6) con rachas de días; la **hora del alba y del ocaso** y los límites de cada franja (la hora dentro de la franja la interpola Unreal); y por persona y franja, la **intensidad** de su actividad de 0 a 3 (parada o vigilando, suave, normal, a buen paso o con esfuerzo extra), según el esfuerzo extra (0015 §9), la prisa por la lluvia y el cansancio.
- **Por castro:** obras (tipo, jornadas hechas y necesarias); sucesos del tiempo ya observados y la señal de riesgo en palabras (P4); la decisión pendiente, con sus opciones y «lo que harían sin ti».
- **Por asamblea:** por propuesta, la opción, la postura, el peso y las dos razones principales de cada casa, la voz del jugador y el resultado.
- **Sucesos nuevos** (Antía les da número; solo se añaden): orden aplicada, asamblea celebrada, resultado de una propuesta, norma incumplida, dilema abierto, dilema respondido, siembra, cosecha (casa, cultivo, kg, pérdidas y su causa), escasez en una casa, ayuda o préstamo entre casas, deuda saldada, avance de una obra (25, 50, 75 y 100 %), suceso del tiempo (A–G y T), fiesta o banquete, cambio de confianza (casa, cantidad y causa). La muerte por hambre usa `kDeath` con una causa nueva.

### 4.3 Datos nuevos en `data/` (con cargador, validador y pruebas)

| Archivo | Contenido | Estado |
|---|---|---|
| `actividades.json` | Las 13 actividades y los 7 lugares de §3.5: código, lugares, tendencias por sexo y edad, fuerza o destreza, combinable con, ruido, certeza y fuentes | Nuevo (P38) |
| `trabajo.json` | Rendimientos de las tareas, jornada por mes y capacidad por edad de `trabajo-tiempos-y-rendimientos.md`, con la fuerza persona a persona (0015 §7) | Ya desbloqueado por 0015 (objetivo 4 de `ESTADO.md`); el año 1 necesita solo las filas de §3.6–§3.7 |
| `clima.json` | El generador de `tiempo-anual-y-cosechas.md` y la respuesta de cada cultivo | Nuevo (P5, P6 y P8) |
| `asamblea.json` | Pesos, voz del jugador, umbrales, costes de insistir y cambios de confianza (§3.2); catálogo de propuestas con sus opciones (§3.3); disparadores y límites de los dilemas (§3.4) | Nuevo, todo de equilibrio (P34–P36); valores y cuenta exacta en [`asamblea-datos.md`](asamblea-datos.md) (P89–P96) |
| `partida_fundacion.json` | Situación de partida de §3.1 | Nuevo (P37) |

Se usan los que ya existen: `cultivos`, `calendario`, `economia`, `ganado`, `ganado_ciclo` y `silvestres`.

### 4.4 Lo mínimo de H1.5 y en qué orden

Sin esto el año no tiene sentido; por orden de dependencia:
1. **Casas** (0012): cabeza, miembros, cada familia fundadora como casa; las parejas nuevas, según 0012 §2.
2. **Trabajo en horas** con la capacidad por edad y sexo, y el reparto de §3.6, que es lo que produce la agenda.
3. **Campos por casa** con el calendario y sus ventanas.
4. **Tiempo del año** (generador).
5. **Comida por casa** (§3.7): consumo, cosechas, leche y carne en recuentos, bellota, pérdidas y ración.
6. **Hambre, cansancio y ánimo** mínimos, con el enganche a la mortalidad de fondo.
7. **Asamblea, confianza y dilemas** (§3.2–§3.4) y la cola de órdenes.
8. **Alto do Castro con las mismas reglas,** sin jugador (0009). Es el socio de las ayudas y la prueba de que lo que no se mira sigue funcionando.

## 5. Interacción con otros sistemas

| Sistema | Qué toma o qué da |
|---|---|
| Demografía y nombres (ADR 0007, 0010; 0018 §1–3) | Nacimientos, muertes, parejas y mudanzas siguen como están; el hambre añade un multiplicador de mortalidad; la boda entre castros alimenta el dilema de reserva |
| Casa, residencia y herencia (0012) | La casa es la unidad de comida, trabajo y voto |
| Tiempo y cosechas (0016 §2) | Generador y respuesta por cultivo; da el dilema 2 |
| Crisis (0016) | El hambre del año 1 es la primera crisis real; las epidemias y la violencia esperan |
| Cooperación (0018 §5–§8) | Asamblea, obras, *roga*, turnos de pastoreo, escala de disputas y banquetes |
| Trabajo (0015) | Horas, combinación de tareas, capacidad, días sin trabajo, Chayanov, esfuerzo extra |
| Ganado (P9–P15) | Recuentos por casa en el año 1; el sistema completo después |
| Arte (Xoán) | Código de actividad ↔ postura en Blender y animación en Unreal; lugar ↔ zona del terreno |
| Sonido (Uxía) | Actividad y lugar ↔ ruido; la música, solo en `reunirse` durante las fiestas (0020 §4); un aviso sonoro por dilema. **Propuesta (idea de Iria, guía de habla §8):** el cuerno de buey llama a la asamblea y avisa al castro vecino cuando se pide ayuda; dentro del mundo, como señal, no como música ([RECONSTRUCCIÓN] por analogía etnográfica) |
| Unreal | Agenda y cola de órdenes por la interfaz C |
| Códice (Iria) | Entradas de la salida preparada (§3.1), la asamblea, la *roga*, el hueco de primavera y la siega lluviosa |

## 6. Métricas para comprobarlo en la simulación

Se miden con `galsim` por lotes y un informe nuevo en `tools/`, con **cinco guiones de órdenes** que hacen de jugadores tipo:
- sin órdenes;
- prudente (reservas y diversificar);
- atrevido (más escanda, ampliar campos y obra grande);
- trabajador (esfuerzo extra siempre y obra);
- festivo (banquetes y ración plena).

Todos los umbrales son de equilibrio y se ajustan con la demo.

| Métrica | Objetivo | Por qué |
|---|---|---|
| Supervivencia del castro en el año 1, sin órdenes, en 200 semillas | ≥ 99 % | La comunidad vive sola (0009) |
| Muertes por hambre en el año 1 | 0–1 en ≥ 95 % de las semillas | «Escasez frecuente, hambre mortal rara» (`tiempo-anual-y-cosechas.md`, implicación 5) |
| Partidas con alguna casa en escasez (dilema 1) | 40–80 % | Ni siempre ni nunca |
| Dilemas distintos por año | ≥ 2 en el 80 % de las semillas; nunca más de 5 paradas | Ritmo (§3.4) |
| Las decisiones importan | Entre el mejor y el peor guion, ≥ 4 semanas de diferencia media en la reserva para el segundo hueco de primavera | Si no se nota, no es una decisión |
| No hay estrategia dominante | Ningún guion es el mejor a la vez en reserva final, avance de la obra, ánimo medio y confianza en más del 70 % de las semillas | Dilemas con coste |
| Propuestas que salen sin insistir | 50–85 % | Si sale todo, la asamblea es decorado; si no sale nada, frustra |
| Coste de insistir | Insistir siempre deja la confianza media por debajo de «poco» antes de fin de año en ≥ 80 % de las semillas | Que abusar cueste (0018 §4) |
| Horas por adulto y año | 1400–2000 sin contar la obra; días de campo y ganado, 80–160 | `trabajo-tiempos-y-rendimientos.md` §9.2 |
| Siega | Pérdida media por lluvia sin intervenir cerca de la del suceso E; con la opción a, menos de la mitad | Que la opción tenga efecto y no sea gratis (más pérdidas en el almacén) |
| Agenda coherente | 0 personas sin agenda; 0 menores de 6 años trabajando; 0 actividades de fuerza en el último tramo del embarazo; 0 actividades de campo en día de lluvia fuerte | Comprobación automática de absurdos |
| Rendimiento | Un año de los dos castros con agenda en menos de 0,5 s en `debug` en la nube | Que se puedan correr lotes |

## 7. Criterios de aceptación y demo

### 7.1 Criterios de aceptación

Amplían los de `ESTADO.md`, objetivo 2:
1. Se juega un año completo (4 asambleas, los dilemas que salten y el balance) desde la línea de comandos, respondiendo en pantalla o con un guion de órdenes.
2. Misma semilla y mismas órdenes ⇒ misma huella del estado (prueba automática). Guardar → cargar → continuar da lo mismo, también guardando en una parada pendiente.
3. Cada orden, cada resultado de asamblea y cada dilema queda en el registro de sucesos. Cada línea del resumen de estación remite a uno o más sucesos (comprobación automática: ninguna línea sin causa).
4. La agenda existe para todas las personas vivas de los dos castros, se consulta por la interfaz C y pasa las comprobaciones de absurdos de §6.
5. Las métricas de §6 están medidas en un informe y las que no se cumplen se explican.
6. Todo lo provisional está en `provisionales.md` y se ve en la demo.

### 7.2 Cómo se le enseña al director

1. **Una partida por chat** (cabe en una sesión): Breogán juega con él el año con la semilla 42. Cada asamblea llega como una ronda numerada, igual que las preguntas, y él contesta «1b, 2a, 3c». Breogán ejecuta el guion y le pega el resumen de la estación. Son 4 rondas, más los 2 o 3 dilemas y el balance.
2. **Informe HTML del año** (`docs/informes/un-ano.html`): cronología con causas, comida de cada casa por semanas, horas por actividad y estación, confianza y ánimo, y **la misma semilla jugada con otras decisiones** (sin órdenes, prudente y atrevida), lado a lado.
3. **En qué fijarse:**
   - si las decisiones se sienten como decisiones;
   - si las razones de las casas se entienden a la primera;
   - si el año dura lo justo (el objetivo son unos 20 minutos);
   - la lista de provisionales que se ven en juego (P34–P40 y las del tiempo), para cambiarlas si quiere.
4. **Para jugarlo él**, cuando haya compilación de Windows: los pasos, en `docs/tareas-pc.md`.

## 8. Riesgos

| Riesgo | Qué lo haría aburrido o falso | Cómo se evita |
|---|---|---|
| **El H1.5 mínimo se convierte en el H1.5 entero** | Seis sesiones se vuelven quince | La lista cerrada de §4.4 y lo que se queda fuera en §3.7; lo que no esté ahí va a la siguiente versión |
| **La asamblea parece azar** | El jugador no entiende por qué le dicen que no y deja de proponer | Razones por casa en una frase; peso y postura a la vista; «lo que harían sin ti» siempre visible |
| **Menús de trámite** | Doce decisiones iguales cada año | Tres propuestas como mucho, opciones cerradas con precio y dilemas que solo salen del estado; medir con la demo |
| **El año sale fácil** | Con un 39–50 % de la capacidad ocupada, nada aprieta | La tensión está en la comida a destiempo, el tiempo y el descanso (§3.8); la reserva de partida es el mando; medir con los guiones |
| **El año sale imposible** | Hambre segura en primavera | La misma reserva, calibrada al 40–80 % de partidas con escasez |
| **Cifras sin base que parecen datos** | El prototipo «miente» | Todo parámetro con su certeza en `data/`; horquillas en pantalla; la lista de simplificaciones en la demo |
| **La salida preparada no es plausible** | Un anacronismo de partida | Revisión de Iria (§3.1); en el códice, como reconstrucción |
| **Carácter de casa provisional** | Hay que tirarlo al llegar la personalidad | Dos ejes que se derivan después de los cinco de 0009 §2 sin cambiar las reglas |
| **Diseñar un juego por turnos sin querer** | El prototipo se para por estaciones y el juego completo es de tiempo continuo (visión, 0004 §2) | Las paradas son una herramienta del prototipo; el ritmo del juego completo es una pregunta de rumbo tras la demo (§9, pregunta 2) |
| **Alto do Castro con las mismas reglas duplica el equilibrio** | Alto se muere de hambre o rebosa sin que nadie mire | Las mismas métricas de §6 también para Alto do Castro |

## 9. Preguntas para el director (rumbo)

Las de detalle de este documento ya van como provisionales (P34–P40). De rumbo quedan dos, apuntadas en `pendientes.md`:

**1. ¿Cómo encaja la construcción libre con «influir, no decretar»?** El director pidió construcción libre, donde y como quiera el jugador (0014 §5), y también que el gestor influya sin decretar y que las obras comunes las acuerde la asamblea (0018 §5 y §10). Afecta a las obras del prototipo y a las órdenes de construcción que usará Unreal.
- **a) ★ El jugador traza libremente qué se construye y dónde (planos sin el límite de la planta excavada, con las reglas de materiales y trabajo de cada época), pero levantarlo lo deciden quienes lo hacen:** la obra común, la asamblea; la casa de una familia, esa familia; en modo persona, lo suyo con sus manos y con quien quiera ayudarle. Es coherente con 0018 y con la planta como patrón de lo que la comunidad hace sola.
- b) Construcción directa, como en *Age of Empires*: el gestor coloca la obra y la gente la hace, con coste de opinión si la comunidad no la quiere. Más inmediato, pero choca con «no decreta».
- c) Solo en modo persona: el gestor propone y quien construye es la persona que lleva el jugador. Muy inmersivo, pero el gestor pierde su herramienta más visible.

**2. (Después de la demo) ¿Se para el juego completo en cada estación?** El prototipo se para por estaciones para poder probar el bucle. En el juego completo, con mapa y tiempo continuo (0004 §2: pausa y velocidades), puede no tener sentido.
- **a) ★ (a confirmar con lo que se mida en la demo) No: el tiempo corre; las asambleas y los dilemas llegan como avisos con la estación, y solo paran si el jugador quiere o si son graves.**
- b) Sí, como el prototipo: un juego de estrategia por estaciones.
- c) Que lo elija el jugador al empezar la partida.
