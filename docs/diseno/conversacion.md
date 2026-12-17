# Conversación · Temas de charla de Una vida (propuesta para M2)

**Estado:** propuesta de Roi (17-12-2026), provisional desde **P530 hasta P538** (`decisiones/provisionales.md`). Equilibrio **sin medir**: los pesos son de partida y se ajustan con las métricas de §8. Las frases son de muestra y **las revisa Iria antes de entrar** (P457).
**Se apoya en:** 0052 §3 y 0054 §5 (pregunta 22 a: charla cotidiana e inesperada, inspirada en *Kingdom Come: Deliverance II*), P453–P457 (`modos-de-juego.md` §10), P474 y P500 (quién se acerca y con qué frecuencia), P501 (qué charla corta el tiempo), la guía de habla de Iria (`historia/guia-de-habla.md`) y lo que el núcleo ya registra (`event_kinds.hpp`).
**Es parte de** `modos-de-juego.md` §10 (enlace en §10.7). Lo que aquí no se toca (maneras de convencer, rumores que se deforman, la tabla larga de lo inesperado de §10.3, la charla del fuego) sigue como está y llega después.

---

## 1. Objetivo y sensación de juego

Hoy, en Una vida, la mitad de lo que le pasa a tu persona es que alguien se acerca «a charlar un rato», sin nada dentro (P500: 1,0 charlas al día, el 47 % de todo lo que pasa). Cansa, corta el tiempo sin motivo y no deja nada.

**Lo que queremos que sienta el jugador:**
- **Que el castro le habla de su partida.** Cada charla trae algo que ha pasado de verdad: la escanda de los de Boutius, la tos de Medama, el jabalí que vio Clutamus en el monte, que a por leña siempre van los mismos.
- **Que enterarse sirve.** Lo que te cuentan pasa a **lo que sabe tu persona** y abre algo que hacer: ir a ver a un enfermo, echar una mano en una obra, saber qué votará una casa, mirar un sitio del monte.
- **Que lo que respondes deja huella.** Si dices que irás y no vas, te lo recuerdan. Si felicitas a una casa por un nacimiento, se acuerdan.
- **Que lo cotidiano no frene, y lo raro sí llame la atención.** La primera charla del día y lo grave paran el tiempo; lo demás pasa como una línea que puedes contestar luego.

**La regla de oro (P530):** *nadie se acerca a hablar sin un tema*. Si no hay nada que contar, como mucho alguien comenta el tiempo al pasar, y eso cuenta como charla sin contenido (la métrica CH1 la vigila).

## 2. Qué ve y qué hace el jugador

**Cuando la charla corta el tiempo** (la primera del día o algo grave, §6):

```
CLUTAMUS · hermano de tu madre · viene del monte con un haz de leña
«Subiendo a por leña vi rastro de jabalí junto al regato. Fresco, de esta mañana.»

  1 ¿Dónde exactamente?      2 Hay que decírselo a los mayores      3 Bien visto
```

**Cuando no corta** (las demás), una línea en lo que pasa, con la respuesta pendiente hasta la noche:

```
Media mañana · Al pasar, Anderca te cuenta que en casa de Camalus ya casi no les queda grano.  (hablar Anderca)
```

Si no contestas antes de dormir, vale la respuesta por defecto (la tercera, la que no compromete). No hay castigo por no contestar, salvo en las peticiones (§5.9), que se toman como un «no» suave sin coste.

**En el texto** (`galsim_texto`, modo vida): la charla que corta sale como arriba y se responde con el número; `hablar <persona>` contesta una pendiente; `sabes` lista lo que sabe tu persona (§7.2) con su grado («lo viste», «te lo contaron»); `hoy` enseña los compromisos del día (§7.3).

## 3. Cómo se elige de qué se habla (P531)

Cada franja libre de la persona llevada, como hoy (P474), puede acercarse alguien. Lo que cambia es el orden: **primero el tema, después quién lo trae**.

1. **Candidatos.** Se construye la lista de pares (persona, tema) posibles entre la gente que está **en el mismo sitio y franja** (en casa, solo los de tu casa, como ahora). Un tema es candidato si su dato del núcleo existe y sigue vigente (§5, columna «vigencia»), y si esa persona puede saberlo (estaba, es de esa casa o se lo contaron).
2. **Peso de cada par** = peso del tema × vigencia × quién × novedad:
   - **vigencia:** 1 los dos primeros días desde el suceso, 0,5 hasta la mitad de su plazo y 0,25 hasta el final;
   - **quién:** de tu casa × 2; pariente cercano (padres, hijos, hermanos, abuelos, nietos, tíos y sobrinos; `kinship` con generaciones sumadas ≤ 3) × 1,5; de otra casa × 1; y los multiplicadores de cada tema (§5);
   - **novedad:** si tu persona ya lo sabe (§7.2), × 0,2; si ya se habló de ese mismo tema y asunto en los últimos 7 días, × 0.
3. **Sorteo.** Con probabilidad **`p_charla` (0,5, la de P500)** alguien se acerca: se sortea un par por su peso (flujo nuevo `TALK`, por persona llevada y día). **Si no hay candidatos,** con `p_charla_sin_tema` (0,1) alguien comenta algo de «charlar de…» (guía de habla §4.6) y cuenta como charla sin contenido; si no, no viene nadie.
4. **Topes:** como mucho `max_abordajes_dia` (3) al día, uno por franja (lo de ahora); como mucho **una petición nueva al día** (`max_peticiones_dia` = 1) y **un mismo tema dos veces al día** nunca.

Los motivos que ya existen (cuídame, asamblea mañana, cómo estás, comida, ayuda; `approach_code`) **se quedan tal cual** y van antes: son los temas de la propia casa. La charla (motivo 6) pasa a llevar un tema.

**El carácter.** El núcleo solo tiene hoy la **audacia** (`AssemblySystem::boldness_of`, para cualquier persona) y la **confianza de su casa en ti** (`trust_of`). Falta lo que más pesa en la charla, **las ganas de hablar** (la sociabilidad de `personas.md`, que aún no está en el núcleo). Propuesta para M2: un valor **«habladora» de −1 a +1, función pura de la semilla y la persona** (flujo `TALK`, sin estado ni huella, como `DeathCauseTable`), que se sustituirá por la sociabilidad cuando exista la personalidad. Multiplica todos los temas por (1 + 0,5 × habladora) y el chisme por (1 + habladora).

## 4. Los temas, de un vistazo

| Código | Tema | Cotidiano o inesperado | Rompe la rutina (abre algo que hacer) | Puede cortar después de la primera |
|---|---|---|---|---|
| 1 | La cosecha y el tiempo | Cotidiano | No (salvo ayudar en la siega) | Nunca |
| 2 | Hambre o un enfermo | De tu casa: cotidiano; de otra: **inesperado** | Sí: ir a ver, ofrecer | **Sí, si es grave** (§6) |
| 3 | Una unión, un nacimiento o una muerte | **Inesperado** (la primera vez que te enteras) | Sí: ir a verlos | **Sí, una muerte o un parto de un pariente cercano** |
| 4 | La obra de la cabaña | Cotidiano | Sí: echar una mano mañana | Nunca |
| 5 | Lo que viene cuando se juntan las casas | Cotidiano | No (saber qué votará esa casa) | Nunca |
| 6 | Lo que vio alguien en un encargo | **Inesperado** | Sí: un sitio que mirar | Nunca |
| 7 | Una queja o un agravio | **Inesperado** | Sí, si es contigo | Nunca |
| 8 | Un chisme | **Inesperado** | No | Nunca |
| 9 | Una petición pequeña | Cotidiano | Sí: un compromiso | **Sí, si es para la franja que viene** |
| 0 | Sin tema («charlar de…») | — | No | Nunca |

## 5. Cada tema: de dónde sale, quién lo trae, qué se dice y qué se responde

**Banco de frases completo (Iria, 17-12): `conversacion-frases.md`** (al menos 6 por plantilla, con huecos y marcas). Frases de muestra (2–3 por tema; para entrar hacen falta **6 variantes por plantilla**, P457). Los huecos entre llaves los rellena el texto con lo que diga la simulación: `{persona}`, `{casa}` («la casa de Camalus»), `{cultivo}`, `{lugar}`, `{pariente}` («tu madre»). En las frases no salen números exactos: las cantidades se dicen con las palabras de la guía (§4.2) y los plazos por la faena y las lunas (§4.1); la luna solo con la fase lunar del día (P695): sin ella, «en unos días». **Lo que manda es el banco de Iria;** las frases de abajo son muestras. Decisiones del 17-12 sobre su §11: P695–P701.

### 5.1 La cosecha y el tiempo (tema 1)

- **De qué dato sale:** `kWeather` del año agrícola (temporal, lluvia de otoño…), el tiempo del día (`NeedsSystem::weather_today`: lluvia, helada), `kHarvest` de su casa o de otra en los últimos días, `kAcornYear` (año de bellota, 1j, P700) y la estación de la agenda (siembra, siega, trilla). **Vigencia:** 3 días (el tiempo del día, solo ese día).
- **Quién lo trae:** cualquiera de 12 o más; × 1,5 si tiene 50 años o más (los mayores hablan del tiempo y de antes). Peso del tema: **1,0** (es el de relleno con contenido: siempre hay algo).
- **Frases:**
  - «Si sigue así, no se secan los haces.» (lluvia en la siega; «parva» fuera: no se conoce era de trilla del Hierro en el NO, P695)
  - «La escanda de los de Boutius ya está dentro. Dicen que ha dado bien.» (`kHarvest` de otra casa)
  - «Esta noche hiela. Mañana el campo estará duro como piedra.» (helada)
- **Respuestas:**
  1. «¿Y la vuestra cómo viene?» → **sabes** cómo va su casa de comida, en palabras («va bien», «va justa», «no llega a la siega»; de las semanas de `FoodSystem`).
  2. En la siega con lluvia: «Mañana os ayudo a meterla» → **compromiso** (§7.3) de segar con su casa mañana. Fuera de la siega: «Habrá que darse prisa» → nada.
  3. «Ya veremos» (por defecto) → nada.

### 5.2 Hambre o un enfermo (tema 2)

- **De qué dato sale:** `kFoodShortage` (casa con comida para menos de `semanas_escasez`) o alguien con hambre de días (`NeedsSystem`, P473), `kCatarro` con fiebre, `kChestIllness`, alguien en cama, `kExhaustion`. **Vigencia:** mientras dure (en cama, con hambre) y 7 días después.
- **Quién lo trae:** alguien de esa casa (habla de lo suyo, × 2) o de otra que lo sabe (pariente de la casa afectada, × 1,5; los demás, × 1). × 1,5 si la casa afectada es de tus parientes. Peso: **1,6**.
- **Frases:**
  - «Medama no para de toser. Esta noche le ardía el cuerpo.»
  - «En casa de Camalus ya casi no les queda grano. Comen una vez al día.»
  - «Reburrus no se levanta. Tres días ya.»
- **Respuestas:**
  1. «Iré a verla» / «Iré a verlo» (según quien esté enfermo) → **compromiso** de visita (esa tarde o la siguiente: hablar «cómo está» con quien está enfermo). Cumplido, confianza +1 con esa casa.
  2. Solo con hambre: si tu persona encabeza su casa, «Algo podemos dar» → abre el mismo reparto de comida que ya existe para el motivo «comida» (P474); si no, «Lo hablaré en casa» (P696) → **sabes** y la noticia entra en la charla de tu casa (cuando exista la charla del fuego, §10.2 de modos de juego).
  3. «Que haya suerte» (por defecto, P696) → nada; si quien habla es de tu casa o pariente cercano y está grave (mal de pecho o hambre de días), confianza −1.

### 5.3 Una unión, un nacimiento o una muerte (tema 3)

- **De qué dato sale:** `kUnion` (y la `kMove` que la sigue), `kBirth`, `kDeath` de los últimos días. **Vigencia:** 7 días (una muerte, 14). La unión, antes de la mudanza, no se sabe: el núcleo no tiene cortejo, así que no se adelanta.
- **Quién lo trae:** un pariente de los que se unen, del niño o del muerto (× 2); quien estaba (× 1,5); los demás (× 1). Peso: **1,4**. Si el muerto es pariente cercano tuyo, el tema no sale como charla: ya corta como «en tu casa» (`modos-de-juego.md` §7.2) o como grave (§6).
- **Frases:**
  - «La mujer de Clutamus ha parido esta noche. Un niño, y los dos bien.»
  - «Anderca se va con los de Boutius. Ya está hablado entre las dos casas.»
  - «Se nos ha ido Camalus. Su hija no ha dicho palabra en todo el día.»
- **Respuestas:**
  1. «Que crezca fuerte» / «Que os vaya bien juntos» / «Lo siento mucho» → confianza +1 con esa casa (una vez por suceso, aunque te lo cuenten varios).
  2. «Iré a verlos» → **compromiso** de visita; cumplido, confianza +1 más.
  3. Por defecto: «¿Y {madre}, cómo está?» (nacimiento, P697) → **sabes** cómo está la madre («descansa», «está en cama»); «¿Y dónde vivirán?» (unión) → **sabes** la mudanza; «¿Qué ha pasado?» (muerte) → **sabes** la causa (la de `causas_muerte.json` si es un niño, ADR 0030).
- **Unión con otro castro** (`kNeighbourMarriage`): condición de la plantilla 3b, no tema aparte (P700).

### 5.4 La obra de la cabaña (tema 4)

- **De qué dato sale:** `ConstructionSystem::plan_view` (obra abierta de su casa y lo que le falta), `kWorkTaskDone`, `kWorkDamage` (temporal), `kWorkCondition` (gotea, sin techo), `kHousing` (ya duermen dentro) y, con P511, el montón de piedra y barro. **Vigencia:** 5 días desde el suceso; la obra abierta sin suceso, peso × 0,3.
- **Quién lo trae:** alguien de la casa de la obra (× 2) o quien dirige la obra (× 1,5). Peso: **1,2**.
- **Frases:**
  - «Ya están los postes. Si el tiempo deja, en unos días ponemos la cubierta.» (con la fase lunar, P695, puede decir «con la luna nueva» solo cuando lo sea)
  - «Con el temporal se nos ha ido medio techo. Nos llueve dentro.» *(Iria, 17-12: antes «Dormimos con el cielo encima»; «cielo» es de aviso y la frase nueva es más llana)*
  - «Falta barro. Alguien tendrá que bajar al barrero.»
- **Respuestas:**
  1. «Mañana te echo una mano» → **compromiso** de obra con esa casa mañana (la franja que la agenda tenga libre).
  2. «¿Cuánto os falta?» → **sabes** cómo va la obra, en palabras («a medias», «falta la cubierta»).
  3. «Bien va» (por defecto) → nada; tras un daño del temporal, «Mala suerte» (P696).
- **Postes torcidos** (`kWorkCondition` 3): plantilla 4e de Iria, entra en M2 (P700).

### 5.5 Lo que viene cuando se juntan las casas (tema 5)

- **De qué dato sale:** propuestas en cola para la próxima asamblea y la postura de su casa con sus razones (`AssemblySystem::probe`, de solo lectura, con las razones de P504). **Vigencia:** los 5 días antes de la asamblea (la víspera ya la cubre el motivo «asamblea», P474).
- **Quién lo trae:** la cabeza de una casa (× 2) o un adulto de ella; × (1 + audacia) (los atrevidos dicen lo que piensan). Peso: **1,0**; × 0 si no hay propuestas.
- **Frases:**
  - «Cuando se junten las casas, nosotros diremos que no a lo del muro. Somos pocos brazos.»
  - «Lo de guardar grano para todos me parece bien. El año pasado lo pasamos mal.»
  - «¿Tú qué piensas de lo de la leña? Nosotros aún no lo tenemos claro.» (casa indecisa)
- **Respuestas:**
  1. «Yo también lo veo así» → confianza +1 si su postura y la de tu casa coinciden.
  2. «Yo lo veo de otra manera» → nada en M2 (convencer es P456, después); con audacia alta, confianza −1.
  3. «Ya veremos» (por defecto) → nada. Con una casa indecisa: «Yo diría que sí» / «Yo diría que no», según la postura de tu casa (sin postura, «Ya veremos»), mismo efecto (P696).
  - `{propuesta}` se dice con la **forma corta** de cada propuesta, que va en `asamblea.json` (campo `corta`: «lo del muro», «lo de guardar grano»), y las razones «Me fío de tu juicio» y «No sé si fiarme de ti» solo cuando propone tu persona.
  - En los tres casos **sabes** qué votará esa casa («lo dijo ella»): en Una vida es la única forma de saberlo antes de la asamblea. En los textos para el jugador se dice «qué dirá esa casa», nunca «votar» (nadie del castro usa esa palabra; revisión de Iria, 17-12).

### 5.6 Lo que vio alguien en un encargo (tema 6)

- **De qué dato sale:** `kErrandBack` con línea vista (`seen line` ≠ 0xFFFF) y `kZoneChanged` (una zona que «se resiente»; P515). **Vigencia:** 7 días.
- **Quién lo trae:** quien volvió del encargo (× 2) o alguien de su casa (× 1). Peso: **1,3**. Es el tema que más conviene a M2 («conocimiento y niebla»): es la puerta de lo que se sabe del monte.
- **Frases (P698):** la plantilla envuelve la **línea vista de `zonas.json`** con el hueco `{visto}` («Mira lo que vi: {visto}», 6a de Iria). Lo que se ve (el jabalí, el regato) se escribe allí, por sitio, no aquí; el vado espera al terreno. La zona que se resiente (`kZoneChanged`) sí tiene frases propias: «El monte de la leña ya no da como antes. Cada vez hay que ir más lejos.»
- **Respuestas:**
  1. «¿Dónde exactamente?» → el sitio entra en **lo que sabes** (y en el mapa, cuando exista la niebla de M2) con grado «te lo contaron».
  2. «Hay que decírselo a los mayores» → **sabes**; la noticia queda marcada para la casa de tu persona.
  3. «Bien visto» (por defecto) → **sabes**, sin el sitio exacto.

### 5.7 Una queja o un agravio (tema 7)

- **De qué dato sale** (solo lo que el núcleo registra, nada inventado):
  - **entre casas:** los turnos de las zonas comunes (P478: una casa que ha dado muchos más turnos que otra en la estación), un «no» a pedir comida (motivo «comida» respondido que no, o `kFoodShortage` sin `kFoodHelp` de una casa con sobra), un «no» a una ayuda (`kHelpAsked` con «no»), una casa que dio poco en la fiesta (`kFeast` por debajo de su parte);
  - **contigo:** dejaste la tarea que esperaban (`kSlotNeglected`, P389), un compromiso incumplido (§7.3), un «no» tuyo a una petición.
  - **Vigencia:** 14 días; lo que es contigo, 21.
- **Quién lo trae:** alguien de la casa agraviada; × (1 + audacia); × 1,5 si la confianza de su casa en ti es baja (< 40). Peso: **0,9**; lo que es contigo, **1,5**.
- **Frases:**
  - «A por leña siempre vamos los mismos. Los de Camalus no han ido ni una vez.»
  - «Les pedimos un poco de grano y nos dijeron que no. Con lo que tienen.»
  - Contigo: «Ayer te esperamos en el campo toda la mañana.» / «Dijiste que vendrías a la obra.»
- **Respuestas** (entre casas):
  1. «Tienes razón» → confianza +1 con quien habla; **sabes** el agravio.
  2. «No es para tanto» → con audacia alta, confianza −1.
  3. «Eso dilo cuando se junten las casas» (por defecto) → nada.
- **Respuestas** (contigo):
  1. «Tienes razón. No volverá a pasar» → recuperas la mitad de lo que perdiste (§7.4).
  2. «Tenía otra cosa» (por defecto) → nada.
  3. «No es asunto tuyo» → confianza −2.

### 5.8 Un chisme (tema 8)

- **De qué dato sale** (sobre una tercera persona, siempre de algo registrado): `kSkillLevel` («ya teje mejor que su madre»), `kCatarro` con quien lo contagió, `kSeedEaten` («ya se comen la simiente»), `kExhaustion` repetido, `kWorkDeclined` (una casa que dijo que no a la obra común), `kErrandAnswer` con «no». **Vigencia:** 10 días. **Nunca** sobre intimidad, embarazos no anunciados ni niños (CLAUDE.md, contenido). *(Iria, 17-12)* En la práctica: la persona de la que se habla tiene **14 años o más** (como quien lo cuenta; «la hija de Boutius» solo si ya los tiene); **nunca** sobre una muerte ni sobre una enfermedad grave (mal de pecho, hambre de días: eso es el tema 2, con respeto), ni sobre quién es hijo de quién.
- **Quién lo trae:** cualquiera de 14 o más de otra casa que la del chisme; × (1 + habladora); × 1,5 si la confianza de su casa en ti es alta (≥ 70: a quien te fías le cuentas). Peso: **0,7**.
- **Frases:**
  - «Dicen que la hija de Boutius ya teje mejor que su madre.»
  - «Dicen que fue Reburrus quien les pegó la tos a los de su casa.» *(Iria: con «dicen», porque nadie sabe de verdad quién contagió a quién; el núcleo sí lo sabe)*
  - «Los de Camalus ya se están comiendo la simiente. Ya verás en la siembra.»
- **Respuestas:**
  1. «¿Quién te lo ha dicho?» → **sabes** con su grado («lo vio ella» o «se dice»).
  2. «No me gusta hablar de los demás» → con habladora alta, confianza −1; con habladora baja, +1.
  3. «Algo había oído» (por defecto) → **sabes**, grado «se dice».
- En M2 el chisme no se deforma (eso es P455, rumores); se cuenta tal como pasó. R13 (noticias falsas) queda para después.

### 5.9 Una petición pequeña (tema 9)

- **De qué dato sale** (lo que la agenda ya sabe que hará falta): la demanda de cuidar de un niño mañana (P505, a–d, cuando falta quien), una obra de su casa con tarea abierta y pocos brazos, el barro o la piedra del montón (P511), una carga de leña (P510, si entra) y la ayuda de ahora (el motivo «ayuda» que ya existe). **Vigencia:** el día.
- **Quién lo trae:** quien la necesita; de tu casa × 2, pariente × 1,5. Peso: **1,1**. Como mucho **una petición nueva al día** (`max_peticiones_dia`).
- **Frases:**
  - «¿Te quedas mañana por la tarde con la pequeña? Tengo que ir al campo.»
  - «Si mañana bajas al barrero, súbeme una carga, que yo no llego.»
  - «Echa una mano con este haz, que pesa más que yo.» (la de ahora, motivo «ayuda»)
- **Respuestas:**
  1. «Sí, cuenta conmigo» → **compromiso** (§7.3).
  2. «Mañana no puedo: tengo {tarea}» → sin coste si es verdad (tarea fija de la agenda en esa franja); si no lo es, como un «no».
  3. «No» → confianza −1; sin respuesta antes de dormir, «no» suave sin coste.

### 5.10 Sin tema (tema 0)

Solo si no hay ningún candidato y sale `p_charla_sin_tema`: una frase de «charlar de…» que **no afirme nada que el núcleo no sepa** (P699; banco de Iria §10: un sueño, una canción, una broma). Ni el lobo, ni el salmón, ni cómo suena el río hasta que haya fauna o caudal del día. Una sola respuesta («Ya ves»), sin efecto. Cuenta en contra de CH1.

## 6. Qué corta el tiempo (P535, afina P501)

1. **La primera charla con tema del día corta** (como P501). La sin tema (0) no corta nunca.
2. **Después, solo corta lo grave:**
   - un **pariente cercano** fuera de tu casa en cama con mal de pecho o fiebre alta, o con hambre de días (`hambre_media_dias`);
   - un **parto o una muerte** de un pariente cercano fuera de tu casa (los de tu casa ya cortan por §7.2 de modos de juego);
   - una **petición para la franja que viene** (hay que contestar ya, o no sirve).
3. **Lo demás sale como una línea** con la respuesta pendiente hasta la noche (§2). No para `seguir` ni la cámara a ×3.
4. **«Rompe la rutina»** (columna de §4) no es cortar: es que el tema trae algo que hacer (un compromiso, un sitio, una visita). Esas líneas salen marcadas como **nuevas** en «Tú → Hoy» para que se vean al mirar, sin parar el tiempo.

Con esto, la charla da como mucho **1 + lo grave** cortes al día (lo grave, unas pocas veces al mes). Junto a lo demás de §7.2 queda dentro de **1–3 cortes al día** (P501).

> **Aviso de nombres:** P501 llamó «R3» a los cortes al día, pero en `modos-de-juego.md` §12 R3 ya son los minutos reales por día. Aquí se usa **CH5** para los cortes; conviene que Breogán renombre el de P501.

## 7. Lo que deja la charla

### 7.1 Confianza (P532)

- Los cambios son de la **confianza de la casa de quien habla en ti** (`trust_of`; la misma de la asamblea), con el suceso `kTrustChange` y una causa nueva («charla»).
- **Tope:** lo que sube por charlas (no por compromisos cumplidos) es como mucho **+2 por casa cada 7 días**; lo que baja no tiene tope. Así no se puede «hacer la pelota» charlando para ganar la asamblea.
- Valores: +1 / −1 / −2 según la respuesta (§5); compromiso cumplido +2, incumplido −2 (§7.3).

### 7.2 Lo que sabes (P533)

- Una lista corta de la persona llevada: **qué** (tema y asunto), **de quién** (quien lo contó), **grado** («lo viste», «te lo contaron», «se dice», como P430 y P455) y **cuándo**.
- Como mucho **32 cosas**; se olvidan a los **60 días** (los agravios contigo, a los 180).
- **Para qué sirve ya en M2:** no repetir (novedad × 0,2, §3), que la respuesta «¿Dónde exactamente?» abra el sitio (cuando exista la niebla), saber el voto de una casa y dar contenido a «Tú → Hoy». Es el embrión de los rumores (P455), sin deformación todavía.

### 7.3 Compromisos (P534)

- Al aceptar una petición, ofrecer ayuda o decir «iré a verla», se apunta un **compromiso**: con quién, qué (obra, cuidar, segar, visita, una carga), qué día y franja. Como mucho **3 abiertos**.
- **El día que toca,** sale arriba en «Tú → Hoy» y **es lo que hace la rutina por defecto** en esa franja: si dejas correr el tiempo, tu persona cumple. Solo se incumple si el jugador hace otra cosa en esa franja.
- **Cumplido:** confianza +2 con esa casa. **Incumplido:** −2 y, en los días siguientes, puede salir el agravio «contigo» (§5.7).
- Así las decisiones tienen coste visible sin microgestión: comprometerse es una tecla, y cumplir es dejar que pase el día.

### 7.4 Pedir perdón

«Tienes razón. No volverá a pasar» (§5.7) devuelve la mitad de lo perdido por ese agravio (redondeando hacia abajo; −2 → +1). Si el mismo agravio vuelve a pasar en 30 días, no devuelve nada.

## 8. Datos y métricas

### 8.1 Archivo propuesto: `data/charla.json` (P537)

Un archivo propio en vez de crecer `vida.json`: la charla tendrá muchas plantillas, y la charla del fuego y El común las reutilizarán. `vida.json` se queda con quién se puede llevar y los motivos de P474. Esquema (valores de partida, **todos `certeza: "equilibrio"`, sin medir**):

```json
{
  "esquema": "charla",
  "version": 1,
  "descripcion": "Temas de charla de Una vida (docs/diseno/conversacion.md; P530-P538, provisional).",
  "parametros": [
    {"id": "p_charla",            "valor": 0.5,  "unidad": "probabilidad", "certeza": "equilibrio", "nota": "Por franja libre, alguien con tema se acerca (P500; pasa de vida.json aquí)."},
    {"id": "p_charla_sin_tema",   "valor": 0.1,  "unidad": "probabilidad", "certeza": "equilibrio", "nota": "Si no hay ningún tema candidato."},
    {"id": "max_peticiones_dia",  "valor": 1,    "unidad": "peticiones",   "certeza": "equilibrio"},
    {"id": "charlas_que_cortan",  "valor": 1,    "unidad": "charlas",      "certeza": "equilibrio", "nota": "P501; pasa de vida.json aquí."},
    {"id": "mult_casa",           "valor": 2.0,  "unidad": "factor",       "certeza": "equilibrio"},
    {"id": "mult_pariente",       "valor": 1.5,  "unidad": "factor",       "certeza": "equilibrio", "nota": "kinship con generaciones sumadas <= 3."},
    {"id": "mult_ya_sabido",      "valor": 0.2,  "unidad": "factor",       "certeza": "equilibrio"},
    {"id": "dias_sin_repetir",    "valor": 7,    "unidad": "dias",         "certeza": "equilibrio", "nota": "Mismo tema y asunto: peso 0."},
    {"id": "tope_confianza_charla", "valor": 2,  "unidad": "puntos",       "certeza": "equilibrio", "nota": "Subida máxima por casa cada dias_sin_repetir."},
    {"id": "max_sabido",          "valor": 32,   "unidad": "cosas",        "certeza": "equilibrio"},
    {"id": "dias_memoria",        "valor": 60,   "unidad": "dias",         "certeza": "equilibrio"},
    {"id": "dias_memoria_agravio","valor": 180,  "unidad": "dias",         "certeza": "equilibrio"},
    {"id": "max_compromisos",     "valor": 3,    "unidad": "compromisos",  "certeza": "equilibrio"},
    {"id": "confianza_cumplir",   "valor": 2,    "unidad": "puntos",       "certeza": "equilibrio"},
    {"id": "confianza_incumplir", "valor": -2,   "unidad": "puntos",       "certeza": "equilibrio"}
  ],
  "temas": [
    {
      "id": "obra", "codigo": 4, "peso": 1.2, "vigencia_dias": 5,
      "fuentes": ["obra_abierta", "obra_tarea_hecha", "obra_dano", "obra_estado", "casa_bajo_techo"],
      "inesperado": false, "grave": "nunca",
      "quien": {"edad_min": 12, "de_la_casa": 2.0, "dirige_la_obra": 1.5},
      "respuestas": [
        {"id": "mano_manana", "efecto": {"compromiso": "obra"}},
        {"id": "cuanto_falta", "efecto": {"sabe": "estado_obra"}},
        {"id": "bien_va", "por_defecto": true, "efecto": {}}
      ],
      "plantillas": [
        {"id": "obra_postes", "fuente": "obra_tarea_hecha", "tarea": "postes",
         "textos": ["Ya están los postes. Si el tiempo deja, en unos días ponemos la cubierta.",
                    {"texto": "Ya están los postes. Con la luna nueva ponemos la cubierta.", "si": "luna_nueva"}],
         "revisado_iria": false}
      ]
    }
  ]
}
```

- **Códigos de tema fijos** (0–9 de §4; solo se añaden al final), como los de `actividades.json`.
- **`fuentes`:** nombres fijos que el núcleo traduce a lo que lee (tabla de §5, «de qué dato sale»); un nombre que el núcleo no conoce es error de validación.
- **`grave`:** `"nunca"`, `"pariente_en_cama"`, `"pariente_hambre"`, `"pariente_parto_muerte"`, `"para_ya"`.
- **`quien`:** multiplicadores con nombre (`de_la_casa`, `pariente`, `afectado_pariente_tuyo`, `mayor_50`, `audacia`, `habladora`, `confianza_baja`, `confianza_alta`, `dirige_la_obra`, `volvio_del_encargo`).
- **Respuestas:** exactamente 3 por tema (o por variante «contigo» del 7), una `por_defecto`. Efectos posibles: `confianza` (entero), `sabe` (qué), `compromiso` (tipo), `comida` (abre el reparto de P474), `perdon`.
- **Plantillas:** cada una con su `fuente`, sus `textos` (≥ 6 para entrar, P457) y `revisado_iria`.
- **Una condición por texto:** muchas frases del banco llevan *(solo si…)*; cada texto es `{"texto": …, "si": "<condición>"}` (o una cadena suelta, sin condición). Las condiciones son nombres fijos que el núcleo sabe leer (`kChestIllness`, `cuidando`, `bellota_casa`, `primavera`, `nace_vivo`, `castro_vecino`, `luna_nueva`…; lista en el banco de Iria); uno que no conoce es error de validación. Para el mínimo de P457 cuentan los textos sin condición o con la de la propia plantilla. Excepción, 2b con catarro sin mal de pecho: se sortea con 2a (P701).
- **Forma corta de la propuesta:** cada propuesta de `asamblea.json` lleva `corta` («lo del muro») para el hueco `{propuesta}` del tema 5.
- **Plantillas nuevas de M2:** 1j `ano_bellota` (`kAcornYear`, vigencia 14 días; frases de Iria). **Después de M2:** el olvido (`kSkillLevel` que baja) en el chisme, y `kCattleTheft` y `kLifeGrievance` en el tema 7 cuando C1 los registre (P700). `validar_datos.py` pasa la lista de la guía de habla §3.8 (error y aviso) sobre todos los textos.

### 8.2 Métricas (criterio nuevo `galsim_life_criteria --charla`; 20 semillas × 2 años, decisiones por defecto y al azar)

| Código | Qué mide | Objetivo | Estado |
|---|---|---|---|
| CH1 | Charlas con tema (no la 0) | ≥ 85 % | Sin medir |
| CH2 | Variedad: temas distintos en cada 7 días; parte del tema más frecuente en el año | ≥ 4 de media; ninguno > 35 % | Sin medir |
| CH3 | Repetidas: mismo tema y asunto en 7 días; mismo tema en 7 días | 0; ≤ 3 (percentil 95) | Sin medir |
| CH4 | Inesperadas (2 de otra casa, 3, 6, 7, 8) cada 7 días | 2–4 | Sin medir |
| CH5 | Cortes por charla al día; cortes totales al día en Una vida (lo que P501 llamó R3) | ≤ 1,3; **0,8–3 mientras no haya temas** (P611), 1–3 con los temas (M2) | 0,90 cortes al día (Antía, `claude/vida-qa3-arreglos`, con P585–P591) |
| CT6 | R2 (cosas al día) sigue dentro | 2–6 | Medido antes de los temas: 2,12 (P500) |
| CT7 | Peticiones nuevas al día; compromisos cumplidos con la rutina por defecto | 0,3–1 (R10); ≥ 90 % | Sin medir |
| CT8 | Subida de confianza de una casa en un año **solo** por charlas | ≤ +10 | Sin medir |
| CT9 | Misma frase de la misma persona en 10 días (R14) | 0 | Sin medir |
| CT10 | Palabras de error de la guía §3.8 en las plantillas | 0 (lo comprueba `validar_datos.py`) | Sin medir |
| CT11 | Coste: la charla solo mira a la persona llevada y su sitio | Dentro de «el resto» de ADR 0041 (≤ 100 ns por persona-día) | Sin medir |

**Nombres (P611):** en `galsim_life_criteria`, **CH6–CH11 son las métricas de P585–P591** (misma persona el mismo día, en 3 días, charlas de la propia casa, cortes de la casa…). Las de esta tabla que eran CH6–CH11 pasan a **CT6–CT11** (charlas con tema, M2) para que no se pisen. La que importa aquí: **CH8, charlas de la propia casa: ≤ 50 % mientras no haya temas** (P611; 40 % con los temas). Medido: 49 %.

**Estimación gruesa, sin medir:** con lo que el castro ya produce (unos 290 sucesos al año, `modos-de-juego.md` §7.2: 52 catarros, 48 tareas de obra, 43 cosechas, 11 avisos de escasez, 3 nacimientos…) más los encargos, las zonas y el tiempo del día, hay de sobra para que CH1 pase del 85 %. El riesgo es el contrario: que la obra y el tiempo lo llenen todo (CH2). Por eso pesan menos que el hambre, los nacimientos y lo visto en un encargo, y la novedad multiplica por 0,2.

## 9. Interacción con otros sistemas

- **Una vida (`LifeSystem`):** elige el tema y quién lo trae; guarda lo que sabes, los compromisos y lo dicho en 7 días (todo en su bloque guardado, sube su versión). Sigue siendo el último sistema registrado y sin estado en El común.
- **Agenda:** el compromiso del día se pone como lo que hace la rutina en su franja, por el mismo camino que las órdenes de persona (P385); la agenda no escribe en nadie.
- **Asamblea:** `probe` (solo lectura) para el tema 5; `kTrustChange` con la causa nueva para la confianza.
- **Comida, necesidades, construcción, zonas y encargos, demografía:** solo se leen (sus sucesos del día y sus vistas).
- **El común:** nada en M2. Después, la misma tabla alimenta el panel «Lo que se dice» y la charla del fuego.

**Para no recorrer el registro entero:** la vida apunta cada día, del registro del día, solo los sucesos que son fuente de un tema (una lista corta con su día) y la va podando por vigencia (ADR 0029 y 0041).

## 10. Riesgos

- **Plantillas que se notan** (`modos-de-juego.md` §12): con 3 frases por tema el jugador las ve repetirse en un mes. Mínimo 6 por plantilla antes de entrar y CH9.
- **Confianza fácil:** si las respuestas amables suben demasiado, la asamblea se gana charlando. De ahí el tope (CT8).
- **Que la charla vuelva a cansar:** si CH5 pasa de 1,3, bajar `p_charla` antes que quitar temas.
- **Chismes que hieren:** el chisme solo sale de sucesos registrados y nunca de intimidad ni de niños; aun así, lo revisa Iria.
- **La «habladora» provisional** puede chocar con la personalidad cuando llegue; es una función pura sin estado, se cambia sin romper partidas.
- **Sin medir:** todo el equilibrio.

## 11. Preguntas para el director

Ninguna bloquea: todo va como provisional (P530–P538) y se le enseña en la demo de M2 jugando una semana de Una vida. Si quiere decidirlo antes, la única de rumbo sería si la charla debe poder mover la confianza que decide la asamblea (P532); la recomendación es que sí, con tope.
