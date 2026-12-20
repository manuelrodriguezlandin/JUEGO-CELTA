# Conversación · Temas de charla de Una vida (propuesta para M2)

**Estado:** propuesta de Roi (17-12-2026), provisional desde **P530 hasta P538** (`decisiones/provisionales.md`). **Encargo de M2 para Antía en §12 y umbrales de las condiciones en §13 (Roi, 18-12, P785–P795).** Equilibrio **sin medir**: los pesos son de partida y se ajustan con las métricas de §8. Las frases son de muestra y **las revisa Iria antes de entrar** (P457).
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

## 12. Encargo M2 (Roi, 18-12-2026; P785–P795)

**Orden:** M2 va después de la etapa 4 de C1 y antes del monte (0060, «a y luego b»). Todo lo de aquí es detalle sobre provisionales (P530–P538, P585–P591, P695–P701) y no necesita al director. Equilibrio **sin medir**: lo mide Antía con §12.5 y, si algo no cumple, se mueve el parámetro que dice §12.6 antes de tocar reglas.

### 12.1 Qué entra y qué no

- **Entra:** los temas 0–9 de §4 con el banco de Iria (`conversacion-frases.md`, 49 plantillas, 1j incluida), las condiciones de su §12 con los umbrales de §13 de aquí, la «habladora» (§3), lo que sabes (§7.2), los compromisos (§7.3), el perdón (§7.4), la confianza con tope (§7.1), los cortes de §6 y la fase de la luna (P695).
- **Entra si llegan las frases a tiempo (M2b, P793–P794; **lista para programar en §13.5, P1149–P1163**; cada plantilla entra cuando tiene sus 6 textos revisados, como 1j, sin frenar el resto):** el tema 7 leído de «lo que ha pasado» de los conflictos de dentro, el tema 10 «Un pleito entre casas» y los cuatro del ganado de la casa (§13.3).
- **No entra:** rumores que se deforman (P455), el panel «Lo que se dice» de El común, la charla del fuego, las maneras de convencer, el olvido de una habilidad (P700) y nada que mueva un conflicto (ponerse de parte es la orden 831, etapa 5 de C1).

### 12.2 Datos

- **`data/charla.json`** con el esquema de §8.1 (P537): `parametros` (los de §8.1 y los umbrales de §13, todos `certeza: "equilibrio"`), `temas` (códigos 0–9 fijos, el 10 al final con M2b), `plantillas` con sus textos del banco (una condición por texto, `"si"`), `con_haz` (lista de actividades para `actividad_con_haz`) y `condiciones` no hace falta: la lista cerrada vive en el cargador y en su gemela del validador.
- `p_charla` (0,7, P582) y `charlas_que_cortan` (1) **pasan** de `vida.json` a `charla.json`; `vida.json` deja de tenerlos (el cargador de la vida los lee de la charla; una partida guardada no cambia).
- **`asamblea.json`:** cada propuesta lleva `corta` («lo del muro») para `{propuesta}`.
- **Validador:** nombres de condición de la lista cerrada; ≥ 6 textos por plantilla sin condición o con la de la propia plantilla (salvo 2b, P701); exactamente 3 respuestas por tema (o variante «contigo»), una `por_defecto`; la lista de la guía de habla §3.8 (error y aviso; «mas» solo sin tilde, punto 10 de Iria); ninguna cifra en los textos.

### 12.3 Núcleo

- **Todo en `LifeSystem`** (sigue siendo el último de su línea y sin estado en El común). Lee y no escribe en nadie; los cambios de confianza van, como hoy, por `kTrustChange`.
- **Azar:** flujo nuevo `TALK` (por persona llevada y día) para el par (persona, tema), la plantilla y el texto; la «habladora» es función pura de la semilla y la persona en ese mismo flujo, uniforme de −1 a +1, sin estado ni huella (como `DeathCauseTable`).
- **Candidatos:** cada día, del registro del día, la vida apunta solo los sucesos que son fuente de un tema (lista corta con su día y lo que haga falta para sus condiciones, copiado en ese momento: el umbral de la cosecha o de la casa se fija el día del suceso) y la poda por vigencia. Nada que recorra a toda la población por persona (0029, 0041): las condiciones que leen a la casa (`FoodSystem::houses`) se miran **una vez al día como mucho y solo si sale una plantilla que las usa**.
- **Lo que hay que añadir en otros sistemas (derivado, sin estado, fuera de la huella; ninguna huella de oro cambia):**
  1. `FoodSystem::harvested_today()` → (casa, cultivo, kg, kg esperados = hectáreas × `rendimiento_por_hectarea`), porque la superficie se pone a cero al cosechar (cosecha buena o mala, §13).
  2. `ConstructionSystem`: las obras que hoy necesitaban material del montón y no lo encontraron (4g, 9c).
  3. Fase de la luna (P695): función pura del día, ciclo de 29,53 días, en `weather.hpp`; condiciones `luna_nueva` (días 0–2 del ciclo) y `luna_llena` (días 14–16).
- **Órdenes (de la línea 600–619):** **607 `kTalkAnswer`** (p0 número de la charla del día, p1 respuesta 1–3), del día que se vive, como 600–606. Sin respuesta antes de dormir vale la de por defecto (no hace falta orden).
- **Sucesos (de los libres 33–39):** **33 `kTalk`** (sujeto quien habla, objeto la persona o casa de la que se habla, valor tema | plantilla << 8 | texto << 16 | franja << 24), **34 `kTalkAnswer`** (sujeto tu persona, objeto quien habló, valor respuesta | efecto << 8) y **35 `kPromise`** (sujeto tu persona, objeto con quién, valor qué | estado << 8: abierto, cumplido, incumplido). El abordaje sigue siendo el 32 con el motivo 6.
- **Causas de confianza nuevas (`trust_cause`, solo añadir):** 7 charla, 8 compromiso cumplido, 9 compromiso incumplido, 10 perdón. El tope de §7.1 (+2 por casa cada 7 días) solo cuenta la 7.
- **Guardar:** lo que sabes (≤ 32), los compromisos (≤ 3), lo dicho en 7 días, las respuestas «no» al motivo comida (30 días, para `tras_un_no`) y los candidatos vivos van al bloque de la vida (sube su versión; uno de antes carga sin nada de eso).
- **Rendimiento:** dentro de «el resto» de 0041 (≤ 100 ns por persona-día), medido con `galsim_bench --fundacion --vida`.

### 12.4 Texto (`galsim_texto --modo vida`)

La charla que corta sale como en §2 y se responde con el número; las otras, como línea con `(hablar <persona>)` y respuesta pendiente hasta dormir. `sabes` lista lo que sabes con su grado y `hoy` los compromisos. En `--pruebas`, cada charla enseña su tema, plantilla, condición elegida y el umbral con su cifra (para que Uxía pueda comprobar §13 jugando).

### 12.5 Criterios (`galsim_life_criteria --charla`; 20 semillas × 2 años, respuestas por defecto y al azar)

Los de §8.2 (CH1–CH5, CT6–CT11) con estos objetivos, y además:

| Código | Qué mide | Objetivo |
|---|---|---|
| CH5 | Cortes totales al día en Una vida | 1–3 (con temas; P611 pedía 0,8–3 sin ellos) |
| CH8 | Charlas de la propia casa | ≤ 40 % (P611) |
| CT6 | R2, cosas al día | 2–6 (vuelve del 1,5 de P587) |
| CT12 | Cobertura: cada condición de la lista cerrada sale verdadera al menos una vez en las 40 partidas-año | Todas salvo las de «sin dato aún» de §13 (`causa_violencia`, `propone_tu_persona`) |
| CT13 | Reparto de los umbrales (§13): bellota buena / mala (de los años); cosecha buena / mala (de los `kHarvest`); comida bien / justa / no llega (de las réplicas); obra empezada / a medias / casi (de las réplicas); callada, habladora, audaz, tímida (de las personas) | 25–40 % / 20–35 %; 15–35 % / 5–35 %; cada una ≥ 5 %; cada una ≥ 10 %; cada una 25–35 % |
| CT14 | Ningún texto con condición de carácter dicho por alguien que no la cumple | 0 |

Siguen cumpliendo los de antes: R1 (8–20 al año), CH6–CH11, AY1–AY7, CE1–CE4, CU1–CU2 y PA1.

### 12.6 Frecuencia esperada y qué tocar si no cumple (sin medir)

- **Charlas con tema:** 1,0–1,4 al día (con `p_charla` 0,7 y unas dos franjas libres con alguien cerca); **sin tema** < 15 % (CH1); **cortes por charla** ≈ 1 al día más lo grave (unas 2–4 veces al mes).
- **Reparto aproximado:** tiempo y cosecha 20–30 %, obra 10–15 %, enfermos y hambre 10–15 %, peticiones 15–30 %, chisme 8–12 %, encargos 5–10 %, asamblea ≈ 5 %, uniones, nacimientos y muertes ≈ 5 %, quejas 3–6 % (con M2b, quejas y pleitos 6–10 %).
- **Fuentes al año en Castrolandín** (para comprobar que hay de qué hablar): unos 290 sucesos propios (`modos-de-juego.md` §7.2), 4 asambleas, 1 año de bellota, unos 3,4 «lo que ha pasado» de dentro (0063 §12.2), 1–2 días de matanza con 75 o 76 y alguna dote.
- **Si no cumple, en este orden:** CH2 (un tema > 35 %) → bajar el peso de ese tema (el 9, de 1,1 a 0,8; el 1, de 1,0 a 0,8); CT6 < 2 → `p_charla` a 0,8; CH5 > 3 → `p_charla` a 0,65 (P582); CT13 fuera → mover el umbral de §13 que falle, no la regla.

### 12.7 Subir la oferta de charlas (Roi, 18-12-2026; P923–P928; sin medir)

**Diagnóstico.** Con M2 en `claude/m2-charlas` salen 0,46 charlas con tema al día (§12.6 esperaba 1,0–1,4); R2 0,93, CH5 0,60, CH1 77 %, tema 1 al 64 %, CH8 45 %, peticiones 0,01 al día. No es un problema de pesos (ni el tema 1 a 0,8 ni `p_charla` a 0,8 lo mueven): es de **oferta**. Tres fugas: 1) cada hecho se cuenta una sola vez a tu persona y quien lo cuenta tiene que estar en tu sitio y franja, y varias fuentes solo las puede contar su casa (obra, encargo); 2) faltan fuentes que §12.3 ya pedía (9a, 4g, 9c); 3) cuando no hay tema, la franja se queda vacía el 90 % de las veces (`p_charla_sin_tema` 0,1), y de ahí cae R2: las líneas de M1 que la sostenían ya no salen. Mi estimación de §8.2 («hay de sobra») era optimista: 290 sucesos al año contados una vez cada uno, y no todos con quien los cuente al lado, no llegan a uno al día.

**Lo que se elige** (las tres de Antía, cada una acotada para que el jugador no vea repeticiones absurdas):

1. **Fuentes que faltan (c, P923).** La 4a ya está cerrada (P917–P921), así que se añaden los tres derivados de §12.3: la demanda de cuidar mañana (9a, P505 d), la obra que hoy no encontró material en el montón (4g, 9c) y `harvested_today` (1d/1e con `cosecha_buena`/`cosecha_mala`; no sube la oferta, pero cierra CT13).
2. **Quién puede saberlo (P924).** La obra (tema 4) y lo visto en un encargo (tema 6) los puede traer también un **pariente cercano** de esa casa (generaciones sumadas ≤ 3, la regla de `mult_pariente`), con grado «se dice». Las peticiones (9b, 9d) siguen siendo solo de la casa que las necesita: pide quien necesita.
3. **Segunda voz (a acotada, P925).** Un hecho ya contado a tu persona puede volver **una vez más** (`voces_por_hecho` 2 en `dias_sin_repetir`) solo si: es de los temas 2, 3, 4, 6 o 7; la primera vez te llegó como «se dice» (grado 2) y ahora lo trae quien **lo vio** (grado 1: es de esa casa o es la persona de la que se habla), de otra casa que la primera voz; pesa × `mult_ya_sabido` (0,2), así que solo gana cuando no hay nada nuevo. En la segunda voz no salen los textos con `se_dice` ni los de la condición nueva **`primera_vez`** (verdadera solo si tu persona no lo sabía): **Iria marca con `primera_vez`** los textos que dan la noticia («¿Te has enterado…?», «¿Sabes que…?»). Mientras no estén marcados, la segunda voz queda apagada (`voces_por_hecho` 1). Lo que sabes sube de «se dice» a «lo vio» (§7.2): es información imperfecta que se aclara, no una repetición. Nunca el tiempo (1), el chisme (8), la asamblea (5) ni las peticiones (9).
4. **Compañía cuando no hay tema (b acotada, P926).** Si no hay candidato: primero `p_charla_sin_tema` (0,1, tema 0 del banco, como ahora); si no sale, vuelve la **línea de M1** (las frases de P588: «se acerca y charláis mientras trabajáis»…) con **`p_compania` 0,5**: una línea al pasar, **nunca corta**, sin respuesta, con los topes de P585 y P586. **No es una charla:** no cuenta en CH1 ni en CH8; sí en R2, como ya contaban las líneas al pasar (P587). En la QA 3 lo que molestaba era la charla vacía que paraba el tiempo; esta no lo para.
5. **Menos peso de la propia casa (P927).** `mult_casa` 2,0 → **1,3**: fuera de casa, que hable más la gente de otras casas (CH8 y CH5).

**Criterios (P928), con motivo:**

| Código | Antes | Ahora | Por qué |
|---|---|---|---|
| CH1 | ≥ 85 % de las charlas | ≥ 85 %, sobre charlas con tema y de tema 0; las líneas de compañía no cuentan | No piden nada ni paran el tiempo: no son charlas |
| CH5 | 1–3 con temas | **0,8–3** (el de P611 se queda) | Todos los cortes llevan ahora algo que decidir; lo que pidió la QA 3 fue menos cortes vacíos, no más cortes. Seis o siete cortes con contenido a la semana bastan |
| CT7 | Peticiones nuevas (tema 9) 0,3–1 al día | **Tema 9 + motivo «ayuda» (P546), 0,2–1** | La ayuda de ahora es la petición 9e (§5.9). El 0,3 es anterior a los topes de P546 y P612 (2 ayudas cada 7 días), que se pusieron a propósito |
| CT15 (nueva) | — | Líneas de compañía ≤ 1 al día de media; que corten: 0 | Que la compañía no vuelva a ser ruido |
| CH8, R2, CH2 | ≤ 40 %; 2–6; ninguno > 35 % | **Sin cambio** | Si R2 no llega a 2 con el orden de abajo, se queda en ≥ 1,5 (P587) hasta M2b y el monte, y se mira en la QA |

**Cifras que espero (estimación gruesa, sin medir):** charlas con tema 0,75–1,0 al día; CH1 ≥ 88 %; tema 1 ≤ 35–40 %; CH8 36–42 %; CH5 0,8–1,0; R2 1,8–2,3; CT7 0,2–0,35; compañía 0,3–0,5 al día. La expectativa de §12.6 (1,0–1,4) baja a **0,8–1,2**: es lo que da el castro sin inventar hechos.

**Orden para Antía (medir tras cada paso, 20 semillas × 2 años, y parar cuando cumpla):** 0) en `--charla`, un **embudo por fuente** (hechos creados, con alguien que podía contarlo en alguna franja, contados), para ver dónde se pierde; 1) P923 y P924; 2) P927; 3) P926 (si R2 < 2, `p_compania` 0,5 → 0,8; luego `p_charla` 0,7 → 0,8); 4) P925 cuando Iria marque `primera_vez`; 5) si el tema 1 pasa del 35 %, su peso 0,8 → 0,6; si CH8 sigue > 40 %, `mult_casa` 1,3 → 1,0.

### 12.8 Cierre de M2: entra en main (Roi, 18-12-2026; P929–P933)

**Medido por Antía con todo §12.7** (761f2ef, 20 semillas × 2 años; `p_compania` 0,8, `p_charla` 0,8, peso del tema 1 0,6): con tema 0,66 al día; CH1 89 %, CH3 0, CH8 34 %, CT7 0,26, CT9 0, CT14 0, CT15 0,56 sin cortes, R2 1,65, R1 12,7, 201 segundas voces. No cumplen CH5 0,72, CH2 (2,8 temas por semana; tema 1 al 50 % en el peor año) y CH4 1,93.

**¿Peor o distinta? Distinta, y mejor en lo que importa (P929).** Sin M2, R2 2,18 y CH5 1,31 se hacían con charlas vacías: casi un corte al día era «X se acerca a charlar» sin nada que responder, justo el ruido de la QA 3. Con M2 pasan menos cosas (1,65), pero **cada corte trae algo que decidir** (responder, comprometerse, ayudar), lo que se oye deja huella (lo que sabes, compromisos, confianza) y la compañía rellena el día sin pararlo. Es una vida más tranquila. El riesgo es que haya demasiados días sin nada, así que lo vigila la QA. **M2 entra en main** con el ajuste de P930. Si el ajuste no cumple, entra igual, con los umbrales de abajo.

| Criterio | Decisión | Motivo |
|---|---|---|
| CH5 0,72 (0,8–3) | **P930:** `charlas_que_cortan` 1 → **2**, pero la segunda charla de fuera de casa solo corta si es **inesperada** (los temas de CH4: 2 de otra casa, 3, 6, 7, 8). Suelo **≥ 0,7 hasta M2b** | Un segundo corte por el tiempo o la obra sería ruido; una noticia inesperada merece parar. Espero CH5 0,75–0,8: si no llega a 0,8, vale 0,7 |
| CH2 2,8 temas por semana (≥ 4); tema 1 al 50 % | **P931:** hasta M2b, **≥ 2,5 temas por semana** y el tema más frecuente **≤ 50 % en el peor año**. No se toca más el peso del tema 1 | Con unas 4,6 charlas a la semana, 4 temas distintos no es posible. El tiempo muchas veces es el único tema posible: quitarle peso quita charlas, no monotonía. Lo arreglan M2b y el monte, que traen temas nuevos |
| CH4 1,93 (2–4) | **P932:** **≥ 1,8 hasta M2b** | Con 20 semillas es ruido: falta una inesperada cada 14 semanas, y el jugador no lo nota |
| R2 1,65 (suelo 1,5, P928) | Cumple. **No se sube** `p_compania` ni `p_charla` | Más compañía sube R2 con ruido; lo que falta son hechos, no líneas |
| Coste: 213 ns por persona-día (CT11 pide ≤ 100) | **P933:** no es decisión mía (técnica, ADR 0041). Mi propuesta: que entre si el total del núcleo sigue ≤ 2,5 µs por persona-día y la cifra queda anotada en la tabla de 0041, con la optimización pendiente | La charla solo sigue a una persona; no debe frenar la integración si el total cabe |

**Para Antía:**
1. En `data/vida.json`, `charlas_que_cortan` 2.
2. En `life.cpp` (el bucle de cortes de §6), la segunda charla de fuera de casa corta solo si su tema es inesperado; usa la misma definición que CH4 en `talk_criteria.cpp`.
3. En `talk_criteria.cpp` y el pase principal, los umbrales: CH5 ≥ 0,7, CH2 ≥ 2,5 y ≤ 50 % en el peor año, CH4 ≥ 1,8, cada uno con la nota «hasta M2b».
4. Medir otra vez con 20 semillas × 2 años y anotar las cifras en ADR 0070.

**Para Uxía (QA):** jugar dos semanas de Una vida en verano y dos en invierno con `seguir hasta aviso` y contar los días en que no pasa nada que pida decidir. Si pasan de 2 por semana, se vuelve aquí antes de M2b.

### 12.9 Tras la QA 1 de M2: el ritmo y lo que se lee (Roi, 18-12-2026; P947–P955; sin medir)

**Diagnóstico de Q5** (`docs/qa/qa1-charlas-m2.md`). Días sin nada que decidir: 2,9 por semana en verano y 3,6 en invierno (P929 pedía ≤ 2). Tres causas: 1) **no hay a quién oír**: con 0,55 charlas con tema al día, la mitad de los días nadie de fuera trae nada, y quien se queda en casa (Reburra, con un bebé) solo oye a los suyos; 2) **lo de casa no pesa**: el parto o la fiebre de tu casa sale como línea sin corte (§6 solo deja cortar a quien es de fuera) y se pierde entre la compañía; 3) **el segundo corte de P930 no sale nunca**: casi ningún día trae dos charlas de fuera. Coincido con Uxía en no subir la compañía ni `p_charla` (P930–P932 ya lo descartaron: sube el ruido, no las decisiones). Lo que falta es que **las noticias lleguen a casa**, como llegan en una vida real: lo que pasa fuera se cuenta por la noche junto al fuego.

**1. Cómo se mide (P947).** Nuevo **CH12** en `galsim_life_criteria --charla`, con la definición de la QA para que las dos cifras se comparen: un día tiene algo que decidir si trae una charla con tema con respuestas (corte o línea «al pasar… responder»), una petición de ayuda (P546), «¿cómo estás?», un corte del cuerpo, de la casa, del temporal, de la asamblea o de un conflicto. No cuentan la compañía, el fin de tarea ni las noticias de la noche.
- **CH12:** días sin nada por semana, **media ≤ 2,0** y **≤ 2,5 en la peor estación** (verano VI–VIII, invierno XII–II, por separado).
- **CH12b** (sin juzgar): lo mismo sin contar el tema 1 (el tiempo) ni «¿cómo estás?», que deciden poco. Para ver si el número engaña.
- La QA lo repite con las mismas semillas (7, 11, 42 y 3; dos semanas de verano y dos de invierno).

**2. Lo inesperado de tu casa corta, una vez al día (P948; propuesta de Uxía).** Una charla con tema de alguien de tu casa corta el tiempo si su tema es el 2 (enfermo, hambre) o el 3 (nacimiento, muerte, unión), **como mucho una al día**, y no cuenta para `charlas_que_cortan` (que sigue siendo de fuera). No corta si ese mismo hecho ya cortó la mañana como suceso de la casa (`cut_house` de `life_cuts`: parto o muerte de hoy, mal de pecho): un hecho, un corte. Nunca de tu propia persona (lo arregla Q4). No cambia CH12 por sí solo (esas líneas ya contaban), pero cambia lo que se juega: lo que más pesa en casa para el tiempo.

**3. La velada trae las noticias (P949).** Si al planear el día (`today_`, al empezar) **ninguna franja trae nada que decidir** (definición de CH12) y la noche la pasas en casa con alguien despierto, la velada lleva una charla con tema de **alguien de tu casa que cuenta lo de fuera**: un hecho de otra casa que aún no sabes, de los temas 2, 3, 4, 6 u 8, con grado «se dice» y solo textos que lo admitan (`se_dice`). Corta (es la única cosa del día). Como mucho una al día; sin candidato, no sale nada (no se inventa). No usa la segunda voz (P925) ni el tiempo (1), la asamblea (5) ni las peticiones (9): pide quien necesita. **No cuenta en CH8** (charlas de la propia casa, ≤ 40 %; P611): CH8 vigila que fuera de casa no te hablen siempre los tuyos, y esta solo sale en un día vacío. Se ve en `--pruebas` como «velada (día vacío)».
- **Coste (P933, 0041):** sin pases nuevos por el castro; filtra la lista de hechos del día que la charla ya construye, una vez al día y solo para la persona llevada. La vida no debe subir de su cifra actual (~205 ns por persona-día) más que el ruido de la medida (±5 ns con `galsim_bench --vida`); si sube más, se apaga y se vuelve aquí.
- **Cifras que espero (sin medir):** la velada sale en un 40–60 % de los días vacíos (hay casa y hechos sin contar casi siempre; falta a veces quien esté despierto o un hecho nuevo) → **CH12 1,4–1,9** por semana (invierno 1,8–2,3); CH5 sube a 0,9–1,2 (dentro de 0,8–3); **CT21** (nuevo): veladas ≤ 0,45 al día; CH2 mejora algo (la velada trae chisme y noticias, no tiempo).
- **Si no cumple:** 1) que la velada admita también los hechos de tu casa de los temas 4 (la obra) y 6 (lo visto en un encargo), con grado «lo vio»; 2) si sigue > 2,5 en invierno, se acepta hasta M2b y el monte (que traen temas nuevos), con la cifra anotada en ADR 0070. No se sube `p_charla`, `p_compania` ni `charlas_que_cortan`.
- **P930 se queda** aunque el segundo corte salga poco: no cuesta nada y servirá cuando M2b traiga más charlas.

**4. Lo que se lee (Q8, Q9, Q10, Q13, Q14).**

| N.º | Qué | Regla | Criterio |
|---|---|---|---|
| P950 (Q9) | Cumples con otra casa y te riñe la tuya | Se queda el dilema, pero **se avisa al aceptar**: si el compromiso cae en una franja con tarea fija de tu casa, la respuesta 1 lleva «(dejarás {tarea})». El reproche de tu casa llega como hasta ahora, con su coste, y una variante que nombra el motivo («Ya sé que estabas con {persona}. Pero {tarea} no se hace sola.») | CT16: compromisos aceptados que dejan tarea de casa sin el aviso = 0 |
| P951 (Q9) | Prometer a tu propia casa | Con tu casa solo hay compromiso en las **peticiones** (tema 9: lo pide quien lo necesita, §5.9). Las ofertas («Mañana os ayudo…», «Iré a verla») no salen como respuesta con compromiso si quien habla es de tu casa: ya es tu trabajo. Y una franja cubierta por un compromiso con tu casa **nunca** da reproche de tarea dejada (7e) de tu casa | CT17: compromisos con la propia casa fuera del tema 9 = 0; reproches 7e de la casa en una franja con compromiso con ella = 0 |
| P952 (Q10) | Cumplir no se nota | Al acabar la franja cumplida, una línea: «Has ido a {compromiso} con {persona}, como le dijiste.» Y, la próxima vez que la veas en 7 días, puede (0,5) dar las gracias como línea de compañía (sin corte ni respuesta, cuenta en el tope de P585). La confianza +2 no cambia | CT18: cada compromiso cumplido deja su línea el mismo día (100 %); gracias ≤ 1 por compromiso |
| P953 (Q13) | El mismo chisme a la semana | El chisme (tema 8) de la misma persona y el mismo oficio, como mucho **una vez cada 30 días** (`dias_chisme_persona` 30 en `charla.json`), aunque sean dos subidas de nivel distintas | CT19: repeticiones del tema 8 (persona y oficio) a < 30 días = 0 |
| P954 (Q14) | «Me dijiste que no» sin petición | **Una petición sin respuesta es un «no» suave, sin coste ni reproche** (§5.9, 3), también la ayuda de P546 y lo pedido en los días pasados con `dias`. El reproche de «no» solo sale tras un «No» respondido o un compromiso incumplido | CT20: reproches por un «no» sin «No» respondido = 0 (en la tanda de respuestas por defecto, ninguno) |
| P955 (Q8) | «Ayer» que no fue ayer, y cinco veces | `{franja_pasada}` desde el día real del hecho: «ayer por la mañana» solo si fue ayer; de 2 a 6 días, «el otro día»; más, no sale ese reproche. **Un solo reproche de la casa por racha** de la misma tarea dejada (días seguidos), y como mucho uno cada 7 días por persona y tarea | Lo comprueba la QA (semilla 11 de Q8: un reproche, con «el otro día» o «ayer» bien dicho) |

**La obra no salió como tema** en la QA (8 quincenas). No es diseño: Antía mira en el embudo por fuente de `--charla` si los hechos del tema 4 se crean y dónde se pierden (P924 ya deja contarlos a los parientes cercanos); la velada (P949) los traerá en los días vacíos.

**Frases nuevas, para Iria** (al banco `conversacion-frases.md`, de donde sale `charla.json`; mientras no estén, no sale la línea):
- P950: «(dejarás {tarea})» en la respuesta; reproche con motivo: «Ya sé que estabas con {persona}. Pero {tarea} no se hace sola.» y una o dos variantes.
- P952: «Has ido a {compromiso} con {persona}, como le dijiste.» y 3 gracias cortas («Lo de ayer te lo agradezco.», «Me hiciste un favor.», «Ya te lo devolveré.»).
- P955: «el otro día» y que las tareas vayan con nombre de faena (Q12).
- P949: una entrada opcional de la velada, de oídas («Hoy en el camino me han dicho que…», «Se habla en el castro de que…»), para los textos con `se_dice`.

**Lista exacta para Antía** (después de Q1–Q4; medir con 20 semillas × 2 años tras los pasos 2 y 4):
1. `talk_criteria.cpp`: CH12 y CH12b (media y por estación; definición de arriba), CT16–CT21 y la etiqueta de la velada para que no cuente en CH8.
2. `life.cpp`, bucle de cortes (`a.cuts`): P948, una charla de tu casa con tema 2 o 3 corta, una al día, fuera del contador `chats` y salvo si el hecho ya cortó como `cut_house`.
3. `life.cpp` / `life_talk.cpp`, al final del plan de `today_`: P949, la velada del día vacío (candidatos de otras casas de la lista del día, temas 2, 3, 4, 6, 8; grado «se dice»; textos con `se_dice`; flujo `TALK`). Medir `galsim_bench --vida`: tope, la cifra actual ± 5 ns.
4. `life_talk.cpp` y texto: P950 (aviso en la respuesta, variante del reproche), P951 (sin ofertas con compromiso a la propia casa; sin 7e en franja con compromiso con ella), P952 (línea al cumplir, gracias 0,5 en 7 días), P953 (`dias_chisme_persona` 30 en `charla.json` y el validador), P954 (sin respuesta = «no» suave, también en P546), P955 (`{franja_pasada}` por días, un reproche por racha).
5. Anotar las cifras en ADR 0070 y avisar a Uxía para repetir la QA (CH12 jugado).

**Frases de Iria para P949–P955 y Q12 (18-12-2026).** Van aquí para que Antía las pase al banco con sus plantillas; no toco `conversacion-frases.md` para no romper el generador con secciones a medio definir.
- **`{tarea}` con nombre de faena (Q12).** El banco ya pide «la faena, con artículo»; el fallo es que el código pone el verbo de la actividad. Tabla por id de `actividades.json`: `labrar` «la labranza»; `sembrar_escardar` «la siembra» (III–VI y X–XI) o «la escarda» (resto); `segar_trillar` «la siega» (VII–VIII) o «la trilla» (IX); `pastorear`, `turno_de_pastoreo`, `hilar_pastoreando` «el ganado»; `moler`, `molienda_diaria` «la molienda»; `hilar_tejer`, `hilar_en_la_velada`, `hilar_cuidando` «el hilado»; `acarrear` «el acarreo»; `agua_y_lena` «el agua y la leña»; `recolectar` «la recogida»; `cazar_pescar` «la caza» (o «la pesca» si fue al río); `construir` «la obra»; `cuidar`, `cuidado_de_los_ninos` «los pequeños» (o «el enfermo» si cuida a alguien en cama); `cocina` «la comida»; `vigilar_noche` «la guardia». Así: «Ayer por la mañana faltabas con la siega», «Con el acarreo contábamos contigo». Sin nombre en la tabla, la plantilla no sale.
- **`{oficio}` (8a):** verbo conjugado, nunca «sabe de» + infinitivo: «cura» (no «sabe de curar»), «muele y cocina» (no «sabe de molienda y cocina»); «sabe de ganado» vale porque es sustantivo.
- **P950:** respuesta 1 + « (dejarás {tarea})», p. ej. «Mañana te ayudo con la obra (dejarás el ganado)». Reproche con motivo: 1. «Ya sé que estabas con {persona}. Pero {tarea} no se hace sola.» 2. «Bien está ayudar a {persona}, pero {tarea} era nuestra.» 3. «{persona} tendrá su casa. Aquí {franja_pasada} faltaban manos.»
- **P952:** «Has ido a {compromiso} con {persona}, como le dijiste.» Pero `{compromiso}` ya lleva «ir a…» en algún caso («ir a ver a Medama»): «Has ido a ir a ver» no vale. Forma segura: «Has cumplido con {persona}: {compromiso_hecho}.» o, más simple, «Has cumplido lo que le dijiste a {persona}.» (recomendada, sin variable de compromiso). Gracias: «Lo del otro día te lo agradezco.» (no «de ayer»: puede ser hasta 7 días después), «Me hiciste un favor.», «Ya te lo devolveré.», «Bien hiciste en venir.»
- **P955:** «el otro día» vale tal cual («el otro día te esperamos con la siega»); de 2 a 6 días también admite «anteayer» si son 2 exactos. En la plantilla 6 («lo de {franja_pasada}») con «el otro día» queda «lo del otro día»: contraer «de el» → «del».
- **P949, entradas de la velada:** «Hoy me han contado que…», «Se dice por el castro que…», «Por ahí andan diciendo que…», «Me lo dijeron en la fuente:…». Quito «en el camino» si quien habla no salió del castro ese día; «la fuente» solo si su plan tuvo `agua_y_lena`. Sin anacronismos que señalar.

**Veredicto de Iria:** apto con cambios (los de arriba; ninguno de historia, todos de lengua).

### 12.10 Tras programar §12.9: qué se hace con CH12, CH4, CT16 y la obra (Roi, 18-12-2026; P957–P961; sin medir)

**Lectura de las cifras de Antía** (ADR 0070, `claude/m2-ritmo`, 16678e4). Lo de §12.9 funciona donde se podía medir: CH2 vuelve al 43 %, CT17–CT21 a cero o al 100 %, P948 corta 0,023 veces al día y el coste no sube. No llegan tres cifras, y no por la misma razón:
- **CH12 (2,32; verano 2,99):** la velada está bien pensada pero no tiene **materia**: sale en el 7 % de los días vacíos, porque solo uno de cada cinco días con hablante queda un hecho de otra casa que tu persona no sepa, y la mitad de los hablantes los quita el tope de «misma persona en 3 días» (CH7, P585), que en casa, de noche, no tiene sentido. Mi «40–60 %» de §12.9 era optimista: suponía que los hechos de fuera se te escapaban más de lo que se escapan. Que la mayoría ya te llegue durante el día es buena señal del §12.7.
- **CH4 (1,60):** baja **por lo que quitamos a propósito**: los reproches repetidos de la misma racha (P955, 714 → 247) y el chisme repetido (P953, 734 → 488) eran justo el ruido que vio la QA. El 1,8 de P932 se midió con ese ruido dentro; ya no vale como suelo.
- **CT16 (27 de 619):** no es fallo de reglas sino de momento: el aviso mira el plan de hoy y la tarea dejada sale del plan de mañana (las obras cambian de día).
- **La obra (tema 4, 7 % de las charlas):** se pierde entre «creado» y «contable» porque solo la cuenta su casa o un pariente. Quien trabajó ese día en esa obra **la vio**, sea de la casa que sea: es la fuente más natural que tenemos sin inventar nada.

**Qué se decide:**

| N.º | Qué | Regla | Motivo |
|---|---|---|---|
| P957 | La obra la cuentan quienes trabajaron en ella | Un hecho del tema 4 de las fuentes `obra_tarea_hecha` y `obra_sin_material` lo puede traer también **quien trabajó ese día en esa misma obra** (misma obra en `task_of` en alguna franja del día del hecho), de cualquier casa, con grado **«lo vio»**. Vale de día y en la velada. Los demás temas no cambian (los encargos, tema 6, siguen con casa y parientes: van solos o en casa) | Es lo que ocurre de verdad (quien echa una mano lo cuenta) y da materia a la velada sin hechos inventados; el tema 4 sube hacia el 10–15 % que esperaba §12.6 |
| P958 | La velada no mira el tope de «misma persona en 3 días» | Para la velada (P949) se quita la condición de `charla_dias_misma_persona` (CH7); se queda la de que no se le haya acercado hoy (CH6). **La velada no cuenta en CH7**, como ya no cuenta en CH8 | Los de tu casa duermen contigo: hablar con ellos cada noche no es repetirse. Sigue siendo una al día y solo en día vacío (CT21) |
| P959 | CH12 hasta M2b | Objetivo el de §12.9 (≤ 2,0 de media, ≤ 2,5 en la peor estación). **Si tras P957 y P958 no llega, vale hasta M2b ≤ 2,2 de media y ≤ 2,8 en la peor estación**, con la cifra anotada en ADR 0070. Por encima de eso, vuelve aquí | Un día vacío con `seguir hasta aviso` cuesta una tecla, y lo que molestó en la QA 3 eran las charlas vacías que paraban el tiempo, no los días tranquilos. Lo que falta es materia, y la traen M2b (quejas y pleitos) y el monte. No se sube `p_charla`, `p_compania` ni `charlas_que_cortan` (P930–P932: más ruido, no más decisiones) |
| P960 | CH4 con suelo nuevo | **CH4 ≥ 1,5 hasta M2b** (antes 1,8, P932), recalculado sin las repeticiones que quitaron P953 y P955 («sin ritmo» 1,59). Sin fuentes nuevas solo para CH4: las que vengan (M2b) deben devolverlo a 2–4 | Contar como «inesperado» un reproche repetido era medir ruido. El jugador nota una noticia nueva, no la cuarta riña por lo mismo |
| P961 | CT16: solo se riñe por lo que se avisó (opción b) | El compromiso guarda **la tarea avisada** al aceptarlo («(dejarás {tarea})»). El reproche de tu casa (7e) por esa franja solo sale si se avisó y nombra esa tarea; si el plan cambió y la tarea dejada es otra, o no se avisó nada, **no hay reproche ni coste**. CT16 pasa a medir: reproches 7e en una franja con compromiso **sin aviso guardado** = 0 | Regla de claridad: el jugador decidió con lo que se le dijo; castigar por lo que no se le dijo se lee como trampa. El 4,4 % (opción a) sería poco, pero son justo las riñas que el jugador no entiende. Pierde algo de dilema en esos 27 casos y nada más |

**Cifras que espero (estimación, sin medir):** la velada sale en el 15–20 % de los días vacíos; **CH12 2,0–2,2** (verano 2,6–2,8, invierno 2,3–2,5); CH12b 2,6–2,8; tema 4 el 9–12 % de las charlas con tema; **CH4 1,65–1,75** (la velada trae temas 2, 3, 6 y 8); CH2 ≤ 45 %; CH5 0,78–0,85; R2 1,6–1,7; CT21 ≤ 0,06 al día; CT16 0; CH6, CH7 (sin la velada) y CH8 sin cambio. Coste de la vida, dentro de ±5 ns (P957 mira el `task_of` de la obra solo para los hechos de obra vivos, no recorre el castro).

**Lista exacta para Antía** (en `claude/m2-ritmo`; medir con 20 semillas × 2 años tras los pasos 2 y 3):
1. P961: en `promise_for` / el compromiso, guardar la tarea avisada (`promise_leaves` en el momento de aceptar); el reproche 7e de la casa por esa franja sale solo si hay tarea avisada y usa esa; `talk_criteria.cpp`, CT16 con la definición nueva. Esperado: CT16 0, CH4 −0,01 a −0,03.
2. P957: en `life_talk.cpp`, quién puede contar un hecho de `obra_tarea_hecha` y `obra_sin_material`: además de su casa y parientes, quien tuvo esa obra en `task_of` alguna franja del día del hecho, con grado «lo vio»; vale para la velada. Embudo por fuente: contables de obra_tarea_hecha de 771 a ≥ 1 200 y de obra_sin_material de 394 a ≥ 700 (estimado). Textos: las frases para Iria de abajo, con la condición de quien no es de la casa; mientras Iria no los dé, el de fuera solo usa los textos sin «hemos» (si no hay ninguno, no sale).
3. P958: en la velada, sin la condición de `charla_dias_misma_persona`; `talk_criteria.cpp`, CH7 sin la velada. Esperado: velada en el 15–20 % de los días vacíos; CH12 2,0–2,2.
4. P959 y P960: umbrales en `talk_criteria.cpp` y el pase principal, con la nota «hasta M2b»: CH4 ≥ 1,5; CH12 ≤ 2,0 / ≤ 2,5 si llega, y si no, ≤ 2,2 / ≤ 2,8 (la cifra que dé, en ADR 0070). Si CH12 pasa de 2,2 de media o de 2,8 en verano, no se integra y se vuelve aquí.
5. Cifras en ADR 0070 y aviso a Uxía para la QA (CH12 jugado con las semillas 7, 11, 42 y 3).

**Frases nuevas, para Iria** (al banco, §4 y §14; mientras no estén, no sale la línea):
- P957, quien trabajó en la obra de otra casa (4a, en tercera persona o «hemos» de quien echó una mano): «He estado echando una mano en lo de {casa}: ya tienen {parte}.», «En la obra de {casa} hemos acabado {parte}; les queda {falta}.», «Lo de {casa} va saliendo: hoy dejamos {parte}.»
- P957, `obra_sin_material` dicho por quien estuvo allí: «En lo de {casa} nos quedamos parados: no había {material}.», «Hoy en la obra de {casa} faltó {material}.»
- P957 en la velada, entrada de quien lo vio (no de oídas): «Hoy he estado en la obra de {casa}.» (Que `{casa}` sea la forma con que se nombra a una casa en el banco, «los de {cabeza}» o la que diga Iria.)

**Frases de Iria (18-12-2026, P957; para el banco, §4 y §14):**

Cómo se nombra a la otra casa: con **`{los_de}`** («los de Camalus»), no con `{casa}`. Hoy `talk_text.cpp` rellena `{casa}` como «la casa de X», y «la obra de {casa}» o «lo de {casa}» daría «la obra de la casa de Camalus» o «lo de la casa de Camalus»; «la obra de los de Camalus» es como se dice en el campo. Si la obra resulta ser de la casa de tu persona, el código ya da «los de tu casa», que vale. Quien habla no es de la casa: nada de «hemos» ni «nuestra»; lo que se hizo es de ellos («les», «tienen»), y quien habla solo dice lo que vio o hizo él.

4a `obra_tarea_hecha`, dicho por quien echó una mano (*solo si quien habla no es de la casa y trabajó ese día en esa obra; grado `lo_vio`*):
1. «He estado echando una mano a {los_de}: ya tienen {parte}.»
2. «{los_de} ya tienen {parte}. Les queda {falta}.»
3. «La obra de {los_de} va saliendo. Hoy se acabó con {parte}.»

4g `obra_falta_material`, dicho por quien estuvo allí (*mismas condiciones*):
4. «Fui a echar una mano a {los_de}, pero no se pudo hacer nada: no había {material}.»
5. «Hoy en la obra de {los_de} no había {material}. Así no avanzan.»

`velada_entrada` (§14), entrada de quien lo vio (*solo si quien habla trabajó ese día en esa obra; no es de oídas*):
6. «Hoy he estado en la obra de {los_de}.»

Notas: `{material}` va siempre tras «no había», que no concuerda en número («no había varas», «no había barro»). Ninguna lleva «tú»: no se dirigen a tu persona más que como oyente. Sin anacronismos: la obra es la cabaña de postes, varas y barro del tema 4 [R, biblia `arquitectura-y-yacimientos.md`].

**Veredicto de Iria:** visto bueno histórico y de habla a P957 con estas seis frases y `{los_de}` como nombre de la otra casa; ningún veto.

### 12.11 Tras programar §12.10: la obra de otra casa, el aviso de mañana y CH2 con 40 semillas (Roi, 18-12-2026; P965–P968)

**Lectura de las cifras de Antía** (ADR 0070, «Tras §12.10», `claude/m2-ritmo-2`, d279977). P958 hizo lo que tenía que hacer: la velada pasa del 7 al 20 % de los días vacíos y baja CH12 de 2,32 a 2,10, casi todo con obra (666 de unas 1 070). Con 40 semillas (P962) CH12 cumple el tope «hasta M2b» de P959 (2,12; verano 2,73, invierno 2,60), y CH4, CH5, R2 y CT21 también. Quedan tres cosas, ninguna de rumbo:
- **P957 no tiene materia:** la regla está bien (quien echa una mano lo cuenta), pero en el núcleo nadie de otra casa trabaja en una cabaña. No es un fallo de la charla: falta la **roga**, la jornada en la obra de otra casa que se devuelve, que ya está diseñada (`construccion.md` §7.6, P67 y P145, sobre 0018 §6) y no está programada.
- **P961 calla más de lo que quería:** en 191 de 345 franjas dejadas con aviso la tarea dejada no es la avisada, porque el aviso mira el plan de hoy y el compromiso es mañana. La regla de P961 (solo se riñe por lo que se avisó) es correcta; lo que está mal es **el aviso**: el jugador lee «(dejarás el ganado)» y mañana deja la obra. Eso es información falsa, no imperfecta.
- **CH2 con 40 semillas** (53–55 % de tiempo en el peor año) no es que haya empeorado: «el peor año» es un máximo, y con el doble de años de partida el máximo sube solo. Con 20 semillas eran 41–43 %.

**Qué se decide:**

| N.º | Qué | Regla | Motivo |
|---|---|---|---|
| P965 | P957 se queda; la ayuda de otras casas llega con la roga, no con M2 | **No se retira** P957 (ya está programado, con las frases de Iria y sin coste) ni se diseña nada nuevo para darle materia. La roga de `construccion.md` §7.6 (jornada en la obra de otra casa, deuda de una jornada, comida ese día) pasa a la cola de la **construcción** como encargo propio, cuando Breogán lo ponga en ESTADO.md; P957 cobra materia cuando exista. Hasta entonces, P957 no se juzga | Meter brazos de fuera en las obras solo para que haya charlas sería al revés: cambia la construcción, la comida y la agenda (K1–K11, C3), y la roga ya tiene su diseño. La charla lo recoge sola cuando llegue |
| P966 | El aviso se corrige la mañana del compromiso | Al aceptar, «(dejarás {tarea})» sigue saliendo con lo que se sabe ese día (el plan de hoy: el núcleo no planea mañana por adelantado). **La mañana del compromiso**, cuando la agenda ya ha planeado el día, si la tarea de tu casa en esa franja **es otra** que la avisada (o antes no había y ahora hay), sale una línea al alba: «Hoy te toca {tarea}: si vas con {persona}, la dejas.» y el compromiso guarda **la tarea nueva** como avisada. Corta el alba (como mucho una vez al día, junto con lo demás que corte esa mañana), para que el jugador pueda elegir: cumplir con la otra casa o quedarse. P961 sigue igual: el reproche 7e solo sale por la tarea avisada (la de la mañana si se corrigió). Si la franja ya no tiene tarea de casa, no sale nada | Información imperfecta vale; información equivocada no. El jugador decide con lo que sabe y, si cambia, se le dice antes de que cuente. Recupera los reproches que P961 quitó por un desfase de un día y añade un dilema en el momento justo (CH4), sin planear mañana dos veces |
| P967 | CH2 con 40 semillas: el año típico y el peor, por separado | **Hasta M2b:** tema más frecuente **≤ 50 % en el percentil 90 de los años** de partida y **≤ 58 % en el peor**; temas por semana ≥ 2,5 sin cambio. La herramienta dice qué semilla y año es el peor y si tuvo lluvia en la siega o temporal. **No se añade fuente** ni se toca el peso del tema 1 (P931) | Un año de mucha lluvia en el que en el castro solo se habla del tiempo es realista; lo que no queremos es que sea lo normal, y eso lo mide el percentil. Las fuentes nuevas son las de M2b (quejas, pleitos, ganado de la casa) |
| P968 | Las cifras de §12.10 valen | CH4 1,57–1,60 (≥ 1,5, P960), CH12 2,12 (verano 2,73, invierno 2,60; ≤ 2,2 y ≤ 2,8, P959, con 40 semillas por P962), CT21 0,073 al día (≤ 0,45), R2 1,59 (≥ 1,5), CT16 0: **`claude/m2-ritmo-2` puede integrarse ya**; P966 va detrás. El verano queda a 0,07 del tope: cualquier cambio que quite charlas en verano vuelve a medir CH12 | Todo dentro; el margen es estrecho pero el arreglo de P966 solo puede subir reproches, no bajarlos |

**Cifras que espero con P966 (estimación, sin medir; 40 semillas × 2 años):** la tarea dejada coincide con la avisada (tras la corrección de la mañana) en ≥ 95 % de las franjas dejadas con aviso (hoy 154 de 345, el 45 %; lo que falte son cambios de la propia mañana, como alguien que cae en cama); líneas de corrección ≈ 190 en 40 semillas × 2 años (una cada pocos meses de partida); 7e dichos 180–230 (hoy 107, antes de P961 247); CH4 1,65–1,75; CH12 −0,02 a −0,05 (algún día más con reproche); CT16 0; coste de la vida dentro de ±5 ns.

**Lista exacta para Antía** (en una rama detrás de `claude/m2-ritmo-2`; medir con 40 semillas × 2 años):
1. P966: al empezar el día del compromiso (después de `plan_today`, con el plan real), comparar la tarea de casa de esa franja con `Promise::warned`; si cambió, actualizar `warned`, sacar la línea del alba (frase de Iria; mientras no esté, sin línea pero con `warned` actualizado) y cortar el alba con `life_cuts` (una vez al día). Una comparación por compromiso vivo de la persona llevada: dentro de ±5 ns en `galsim_bench --vida`. R1 debe seguir dentro.
2. `talk_criteria.cpp`: **CT22** nuevo, franjas dejadas con aviso cuya tarea dejada es la avisada (tras la corrección) ≥ 95 %; **CT23**, compromisos con la tarea cambiada sin la línea del alba = 0; y el recuento de 7e dichos y de correcciones, a la vista.
3. `talk_criteria.cpp`: CH2 con el percentil 90 de los años (≤ 50 %) y el peor (≤ 58 %), con su semilla, año y si hubo lluvia en la siega o temporal ese año; nota «hasta M2b».
4. P965: nada en código. P957 sale en el embudo como hoy, sin umbral.
5. Frase para Iria: «Hoy te toca {tarea}: si vas con {persona}, la dejas.» y una o dos variantes (con `{tarea}` con nombre de faena, Q12).
6. Cifras en ADR 0070 (CT22, CT23, 7e, CH4, CH12 por estación, CH2 percentil y peor).

**Veredicto de Iria (18-12-2026, `claude/iria-roma-frases`):** apto en lengua `aviso_alba` (1 reordenada: «{la} dejas si vas con {persona}»), las cinco parejas «Ayer…», 4a.10–12 y el reproche 1; corregidas en `conversacion-frases.md` 3a.1, 3c.2 y 6a.2 (pareja «Hoy…»/«Ayer…» en vez de `{cuando_dia}` con perfecto), 4b, 4c y 4g (primera persona solo `de_la_casa`, tres nuevas «ajena» en 4b y 4c y una en 4g; «falta/se ha acabado {material}» no concuerda con «varas»); `charla.json` sin regenerar, porque cambian condiciones (ya existentes): lo regenera Antía.

### 12.12 Tras programar P966: cuántos reproches con motivo (Roi, 18-12-2026; P969)

Con 40 semillas × 2 años salen 507 reproches 7e y 491 correcciones del alba; mis 180–230 y ≈ 190 de §12.11 eran de 20 semillas (con 20 salen 241 y 215, en rango). Por partida son unos 6 reproches al año: uno cada dos meses para quien juega. No sobran: cada uno tiene motivo (dejaste la tarea que el alba te dijo) y es la consecuencia visible del «sí» a otra casa. No se espacian; se pone un tope para que no se amontonen si cambia algo.

- **P969 (provisional):** se aceptan. Criterio CT24: ≤ 1 reproche 7e por persona llevada y semana, y media ≤ 8 por partida y año (hoy ≈ 6,3). Si se pasa, se espacia por persona y semana.
- G9 de los cerdos: ver ADR 0063 §18.12 (P970).

### 12.13 Tras la QA 2 de M2: a quién se responde, la petición de comida y el día vacío (Roi, 19-12-2026; P971–P978; sin medir)

**Lectura de la QA 2** (`docs/qa/qa2-charlas-m2.md`, Uxía). Sin críticos ni altos, guardar y cargar ya aguanta, y el arco «sí» → aviso → alba → «Has cumplido» → reproche funciona: es la primera decisión de Una vida con consecuencia que se ve a los tres días. Lo que falla es de **a quién**: la velada le responde a quien no es (Q2-2), la petición de comida pide algo que no se puede contestar y se repite (Q2-4), y quien se queda en casa sigue con días vacíos (Q2-6). Regla de fondo de esta sección: **una respuesta habla a quien está delante y compromete con quien lo necesita**; y una línea que no se puede contestar no cuenta como decisión.

**Qué se decide (provisional):**

| N.º | Qué | Regla | Motivo |
|---|---|---|---|
| P971 (Q2-2) | Las respuestas, según quien habla y de quién es el hecho | En los temas 2, 3 y 4, si **quien habla no es de la casa del hecho** (la velada siempre; de día, la obra «ajena» 4g.9 y lo que cuenta un tercero), las respuestas van en tercera persona: tema 4, «Mañana iré a echarles una mano» / «¿Cuánto les falta?» (réplica igual) / «Bien les va» o «Mala suerte»; tema 2, «Mañana iré a ver{lo\|la}» / con hambre, «Habrá que decirlo en casa» (si no habla tu cabeza) / por defecto igual; tema 3, «Lo siento por los suyos» en vez de «Lo siento mucho», y «Mañana iré a verlos». **El compromiso de la respuesta 1 es siempre con la casa del hecho**, no con quien habla: la visita, con la persona enferma o de luto (lo que ya pide §5.2: estar con ella esa franja); la obra, una franja en esa obra. Lleva el aviso «(dejarás…)», la línea del alba, «Has cumplido» y las gracias **de esa casa**. Si quien habla es de la casa del hecho, todo como ahora | Prometer y que no pase nada (Q2-2) es peor que no poder prometer: enseña que las palabras no cuentan. Así la velada, que es la única decisión de un día vacío, deja un «mañana» con coste, y P951 se respeta (nunca hay compromiso con tu casa fuera del tema 9) |
| P972 (Q2-4) | La petición de comida: menos y con respuesta | 1) **Frecuencia:** la misma casa pide como mucho **una vez cada 14 días** (`comida_dias_misma_casa`, nuevo en `vida.json`), y antes solo si baja de 7 días de comida (`aviso_comida_dias_ultimo`, una vez). 2) **Respuestas**, mientras no haya reparto de comida entre casas (llegará con el comercio; §5.2 lo daba por hecho y no existe): «Lo hablaré en casa» (**sabes** y la noticia va a tu casa, como §5.2; confianza +1 con esa casa) / «Nosotros también vamos justos» (nada; si tu casa tiene de sobra, confianza −1 con esa casa) / por defecto, callar (un «no» suave, P954). Ninguna promete grano: nada se da que el núcleo no mueva. 3) **CH12** cuenta la petición solo cuando tenga respuestas; hasta entonces, no | Siete veces la misma línea sin poder contestar es ruido (Q2-4). Con respuestas es un dilema pequeño y realista (quedar bien o no comprometerse); con el tope, aparece dos o tres veces en un invierno malo, que es cuando pesa. Dar comida de verdad es del comercio, no de la charla |
| P973 (Q2-6) | La velada también cuenta lo de tu casa que no viste | La velada (P949) admite, además de lo de otras casas, los hechos de **tu casa** de los temas 4 (la obra) y 6 (lo visto en un encargo) **que tu persona no vio** (no estuvo en esa franja en ese sitio), contados por quien los hizo, con grado «lo vio» y textos `de_la_casa`. Respuestas sin compromiso (P951): tema 4, «¿Cuánto nos falta?» (réplica) / «Mañana voy yo también» (no promete: la agenda decide) / «Bien va»; tema 6, las de siempre. Sigue siendo una al día, solo en día vacío y fuera de CH7 y CH8 | Es lo que §12.9 dejaba como primer remedio y lo que pasa junto al fuego: quien ha subido al monte o ha trabajado en la casa lo cuenta a quien se quedó. Es la materia que tiene quien está en casa con un bebé (Reburra), sin inventar nada ni subir `p_charla`; la roga (P965) traerá luego la obra de otras casas |
| P974 (Q2-6) | CH12 se mide como se juega | CH12 cuenta solo líneas **con respuesta** (sin la petición de comida hasta P972, sin las noticias). Umbrales los de P959 (≤ 2,2 de media, ≤ 2,8 en la peor estación) **tras P971–P973**. Si no llega, se acepta **hasta M2b** con la cifra anotada en ADR 0070, sin subir `p_charla`, la compañía ni `charlas_que_cortan`. Nuevo **CH12c** (sin juzgar): CH12 de las personas que pasan en casa ≥ 2 franjas de cada 3 (madres de lactante, mayores), para ver aparte el caso de Reburra | El número que se juzga tiene que ser el que nota el jugador. Que una madre con un bebé tenga una vida más repetida es realista; lo que no queremos es que no tenga nada que decidir, y eso lo vigila CH12c hasta M2b (quejas, pleitos y visitas a casa traen más) |
| P975 (Q2-8) | El aviso no lo dice tu persona | «(dejarás {tarea})» sale en la lista de respuestas, **no** en «Le dices: …» | El aviso es para el jugador; dicho en voz alta suena a que se lo cuentas a la vecina |
| P976 (Q2-9) | La línea del alba dice qué pasa y cómo cambiarlo | Al alba de un compromiso: «Hoy te toca {tarea}, pero le dijiste a {persona} que irías.» y, debajo, la pista del texto en gris: «(Vas con {persona}. Para quedarte: hacer {orden}.)». Sustituye a la `aviso_alba` actual (que sugería que había que ir). La de P966 (tarea cambiada) lleva la misma pista | El jugador tiene que saber qué pasa si no hace nada (vas) y la tecla para la otra opción, sin buscarla |
| P977 (Q2-11) | Lo de la velada queda en `sabes` | Lo que cuenta la velada entra en `sabes` como cualquier charla con tema, con quién lo dijo y el grado («te lo dijo Veroblius, de oídas») | Lo que se oye junto al fuego es lo que más se recuerda; si no queda, la velada no deja nada |
| P978 (Q2-10) | Dos vivos con el mismo nombre | Si en el castro hay dos vivos con el mismo nombre, en lo que se dice el nombre lleva **de quién es**: «Comea, la de Toutonus» (cabeza de su casa); si es ella la cabeza o las dos son de la misma casa, la filiación: «Comea, la hija de Arquius». Solo cuando hay ambigüedad. Iria confirma la forma (la filiación por el padre es la de la epigrafía de la zona) | Sin esto el jugador no sabe de quién le hablan (Q2-5 se lió por eso); con el número rompería la voz |

**Cifras que espero (estimación, sin medir; 40 semillas × 2 años):** P972 quita la mayoría de las peticiones de comida repetidas (de unas 7 a 2 por casa escasa e invierno). CH12 sin la petición sube 0,1–0,4 (más en invierno: Uxía jugó 3,1 → 3,5); P973 y P971 lo bajan: velada en el 30–40 % de los días vacíos (hoy 20 % medido, 4 % jugado), **CH12 2,0–2,3** (verano 2,6–2,9, invierno 2,6–3,0). Puede quedarse por encima del tope de invierno: entonces vale P974 (hasta M2b). Compromisos de la velada: 0,1–0,3 por semana. CH4 sin cambio o +0,05. Coste de la vida dentro de ±5 ns (P973 filtra la misma lista de hechos del día; P972 lee el registro de sucesos 32, como P546).

**Fallos para Antía (confirmados; no son diseño):**
1. **Q2-1:** `sabes` lista también los compromisos de hoy cuya franja no ha acabado («hoy por la tarde»).
2. **Q2-3:** con quien es de tu casa, el tema 1 no pregunta por «la vuestra»: respuesta 1 «¿Llegaremos?» con la réplica por las reservas de **tu** casa (frase de Iria; mientras no esté, la respuesta 1 no sale). Es P951 en el tema 1.
3. **Q2-5:** dos fallos posibles, y los dos lo son: a) si el hecho es de alguien de tu casa, quien es de fuera no te lo cuenta (Q4 de la QA 1); b) una visita solo se cumple si tu persona pasa esa franja **donde está la persona visitada** y ésta no es de su casa (dormir en casa no cumple nada). `--pruebas` enseña el sujeto del hecho (id y casa).
4. **Q2-7:** el punto doble «.».» de las líneas de compañía que citan.
5. **Q2-11:** «Iré a verla» se apunta como «ir a verla» (género de quien se visita).
6. **CH12** en `talk_criteria.cpp` sin `approach_code::kFood` mientras no tenga respuestas (P974), y CH12c.
7. Después, el diseño: P971 (respuestas por quien habla y compromiso con la casa del hecho; CT17 sigue en 0; nuevo **CT25**: compromisos de la velada con quien habla = 0, y compromisos cumplidos sin estar con la persona o la obra = 0), P972 (`comida_dias_misma_casa` 14 en `vida.json` y el validador; respuestas; **CT26**: la misma casa pide comida dos veces en 14 días sin bajar de 7 días = 0), P973, P975–P978. Medir con 40 semillas × 2 años y avisar a Uxía para la QA 3 (mismas semillas y personas).

**Para Iria (al banco; mientras no estén, no sale la línea):**
- **Q2-12:** tras una entrada de oídas (`velada_entrada`, «Por ahí andan diciendo que…»), solo textos `se_dice` **sin detalle de testigo** («y eso que está junto al fuego» no). Marca en el banco qué textos de los temas 2, 3, 4, 6 y 8 lo admiten.
- **P971:** las respuestas en tercera persona de los temas 2, 3 y 4 (las de la tabla son orientativas).
- **P972:** las tres respuestas a la petición de comida.
- **P973:** entrada de la velada para lo de tu casa («Hoy hemos echado el día en la obra.», «Arriba, en el monte, he visto…») y las respuestas del tema 4 con «nos».
- **P976:** la línea del alba nueva y su variante de P966.
- **Q2-3:** «¿Llegaremos?» o lo que diga mejor la pregunta por la cosecha propia.
- **P978:** la forma de distinguir a dos con el mismo nombre («la de {cabeza}», «la hija de {padre}»), con su certeza.

**Veredicto de Iria (19-12-2026, `claude/iria-frases-1213`):** frases hechas en `conversacion-frases.md` (temas 1–4 y §15–§16): Q2-12 con dos marcas por texto (`testigo`, `oidas`) y su tabla; P971, P972, P973 (sin promesa: «A ver si mañana puedo ir yo»), P976 con hueco `{a_donde}` en vez de «le dijiste a {persona}» (con P971 no es la misma persona) y Q2-3 «¿Y nosotros? ¿Llegaremos a la siega?»; P978 corregido: primero el parentesco, luego **la filiación** («la hija de Arquius», [CONSENSO sobre el texto] en la epigrafía) y después **«la de casa de {cabeza}»** («la de Toutonus» se entiende como su mujer); 4d–4f con `de_la_casa` y textos «ajena»; `charla.json` sin regenerar (cambian condiciones existentes, ninguna nueva): lo regenera Antía. Para Roi: «Algo podemos dar» promete grano (tema 2) y P973 solo tiene sentido con 4a y 4g.

### 12.14 Cómo se cumple una visita, y la obra de otra casa (Roi, 19-12-2026; P1046–P1052; sin medir)

**El problema** (ADR 0070, «Fallos de la QA 2», Q2-5 b): «Iré a verla» se apunta bien (a quién, cómo se dijo), pero la agenda no puede poner a nadie **en la casa de otro**: el lugar `casa` es siempre la de cada uno. Resultado medido: 1 visita cumplida y 313 en balde. P971 empeora el hueco, porque en la velada todos los compromisos pasan a ser con la casa del hecho. Lo mismo le pasa a «Mañana iré a echarles una mano»: la construcción pone a cada uno en la obra de su casa (o de una casa pariente sin techo), así que hoy se «cumpliría» trabajando en la propia.

**La idea:** no hace falta una actividad nueva ni que la agenda sepa de casas ajenas. `reunirse` (código 12) ya existe para esto: su nota de `actividades.json` dice «asamblea, banquete, fiesta, **visita a otra casa**», va en la velada y tiene la variante `casa` (0015 §6). La agenda pone `reunirse` en `casa` como cualquier compromiso (`promise_in`, igual que hoy); **de quién es esa casa lo sabe solo la vida**, que guarda la visita en la promesa (`Promise::visit`). Las visitas solo existen en Una vida (los compromisos son de M2), así que nadie más necesita saberlo. Sin datos nuevos: ni la huella de oro ni la del texto de El común cambian.

| N.º | Qué | Regla | Motivo |
|---|---|---|---|
| P1046 | Qué hace y dónde | Una visita prometida es **`reunirse` en `casa`, en la velada**, como hoy (`promise_for` ya pone la velada). La vida lee esa franja como **«en casa de los de {cabeza}»**, la casa de `Promise::visit`, para todo lo suyo: con quién está, quién se le acerca y si cumple. La agenda, las necesidades, la comida y el sueño no cambian: duerme y cena en su casa (la visita es un rato junto al fuego ajeno). No hay contagio por visitar (el catarro va por casa al dormir, `needs`); queda como riesgo | `reunirse` ya es la visita en los datos; la velada es cuando se visita sin dejar la faena, y es la franja en que casi todo el mundo está en su casa |
| P1047 | Quién la hace | Solo la persona llevada en Una vida, con lo mismo que cualquier compromiso: viva en el castro, sin estar en cama y con `check_slot` de `reunirse` en la velada (edad ≥ 6). Un lactante va con su madre, como siempre. Si su casa tenía una tarea fija esa velada (la guardia, cuidar a un enfermo), la deja, con el aviso de P950 y la línea del alba de P966 y P976. Los demás no visitan todavía: las visitas entre casas que no lleva el jugador, y las de otras casas a la tuya (idea de Uxía en P973), van con M2b | Una visita es una decisión del jugador con coste; que la gente se visite sola es vida de fondo que tiene que medirse aparte (CH7, CH8) |
| P1048 | Cuándo se cumple y qué pasa si no está | **Cumplida** si en esa velada la llevada sigue con `reunirse` en `casa` (no la cambió) y la persona visitada está en su casa (`plan` en `casa`), o, si se dijo para la casa («Iré a verlos», «Pasaré por su casa»), alguien de esa casa de `edad_trabajo` o más. Quien está en cama cuenta como en casa (es el caso típico). **En balde** si va pero no la encuentra (está en la croa, de guardia o fuera): sin coste, ni reproche, ni confianza; si hay alguien más de esa casa en la suya, pasa la velada con ellos, y si no hay nadie, vuelve y la velada cuenta en su propia casa. **Rota** si cambió esa franja con una orden o pasa la velada fuera del castro (coste de siempre). Si la persona visitada muere o se va del castro antes, se anula (sin línea; hoy ya es así). La persona visitada **no** se queda en casa por la promesa: no sabe nada de ella (información imperfecta) | Ir y no encontrar a nadie es de verdad y no es culpa del jugador; castigarlo enseñaría que prometer es una trampa. Que la visitada «espere» haría que el mundo girase alrededor del jugador |
| P1049 | Qué deja | Cumplida: **+2 de confianza** con la casa visitada (`trust_kept`, con la casa del hecho por P971, no con quien lo contó), «Has cumplido…» (CT18) y, **en esa misma velada, las gracias** de la visitada (o de quien la reciba): línea de compañía `chat_code::kThanks` con el texto «Bien hiciste en venir.» u otro de los de P952, sin corte ni respuesta. Esas son las gracias de P952 para esa visita (no hay otras en los 7 días). Además, las charlas de esa velada salen de **quienes están en esa casa** (no de los de la suya): los hechos de esa casa se cuentan en primera persona (`de_la_casa`), así que la visita puede traer una charla con tema con su respuesta, con el sorteo de siempre (`p_charla`; no se fuerza). La velada del día vacío (P949) no sale un día de visita (no está en su casa) | Lo que se gana es visible (la línea, las gracias, la confianza) y abre la puerta a otra casa: es la manera de que el jugador vea por dentro la vida de los demás. No se fuerza la charla para no inventar materia |
| P1050 | Cómo se ve | Plan del día: «Velada: a casa de los de {cabeza}, a ver a {persona}.» (o «a verlos»). Al llegar, una línea de quién hay: «{persona} está en la cama.» / «{persona} está junto al fuego.»; si no está: «{persona} no está: {dónde}.» (con el lugar de su plan: «ha subido a la croa», «está de guardia», «ha salido del castro») y, si no queda nadie, «Vuelves a casa.». `sabes` no apunta la visita. `--pruebas`: «visita: cumplida / en balde (no estaba: croa) / rota». En El común no hay visitas (no hay compromisos de charla) | El jugador tiene que ver adónde va, con quién está y por qué no contó, sin cifras |
| P1051 | La obra de otra casa | La promesa de obra con la casa del hecho (P971, «Mañana iré a echarles una mano») se cumple **solo trabajando en esa obra**: la construcción, al repartir las tareas de la mañana, pone primero a la llevada en una tarea de **la obra de la promesa** si hay alguna que pueda hacer (misma regla de nivel que hoy, §3 de `construction.hpp`); lo lee de la promesa, como la agenda (nadie escribe en otro). Cumplida si `task_of(llevada, mañana)` es esa obra; **en balde** si esa mañana la obra no tiene tarea posible (falta material, acabada, parada): sin coste y con la línea «En lo de {los_de} no había nada que hacer: {motivo}.»; rota como hoy. Sin deuda de jornada ni comida (eso es la roga, P965, que sigue en la cola de la construcción) | Hoy la promesa se «cumple» en la obra propia: es el mismo «Has cumplido» falso que quitó Q2-5. Es una roga de una sola persona, sin su economía; cuando llegue la roga, esta regla queda como su caso del jugador |
| P1052 | Cómo se juzga | CH12 ≤ 2,2 de media y ≤ 2,8 en la peor estación con 40 semillas × 2 años **tras P971–P973 y P1046–P1051**. Si queda entre 2,81 y 2,9 en verano, vale hasta M2b (P974) con la cifra en ADR 0070; **por encima de 2,9, o si la media pasa de 2,2, no se integra** y vuelve aquí. Las visitas no cambian la definición de CH12 | Que P974 no sirva para tragarse cualquier cifra: 0,1 de margen sobre lo medido hoy |

**Ahorro de diseño frente a una actividad nueva:** con «visitar» en `actividades.json` cambiarían la huella de oro, `necesidades.json` (dureza) y el validador, y la agenda tendría que saber de casas ajenas para algo que solo usa una persona. Si M2b trae visitas entre casas que no lleva el jugador, entonces sí: lugar «casa de otro» en la agenda, con su diseño.

**Cifras que espero (estimación, sin medir; 40 semillas × 2 años):** con P971, compromisos de visita 0,1–0,3 por semana; de ellos, **cumplidos el 75–90 %** (en la velada casi todos están en su casa; faltan los de la croa en fiestas y asambleas y los vigías), en balde el 10–25 %, rotos < 5 %. Obras de otra casa: cumplidas el 60–80 % (falta de material). CH12 2,0–2,2 (verano 2,6–2,8): la visita no lo baja por sí sola; lo bajan P971 y P973. CH4 +0 a +0,05 (gracias y charlas de otra casa no cuentan como inesperado). Coste de la vida dentro de ±5 ns: una comprobación por promesa viva y, en la velada de visita, la lista de la casa visitada en lugar de la propia.

**Encargo para Antía** (rama propia desde `main`; P971–P978 con la visita y la obra; medir con 40 semillas × 2 años, `galsim_life_criteria --charla`, y R1–R2 con 20 × 2 `--comprobar`):
1. **P1046–P1048, la visita.** `LifeSystem`: un derivado del día «casa que visita en la franja s» (de la promesa `kVisit` de hoy, solo si la agenda la aplicó); en los candidatos de las charlas (`life.cpp`, el bucle de las charlas y el de las ayudas) y en `visit_kept`, esa franja cuenta como en casa de los de la visitada. `visit_kept`: cumplida con `reunirse` en `casa` en la franja y la visitada en `casa` (o alguien de su casa ≥ `edad_trabajo`, si se dijo para la casa); en cama cuenta. Estados: cumplida, en balde (no estaba; nadie más: vuelve a su casa para las charlas), rota (cambió la franja o fuera del castro).
   - Criterio **CT27**: visitas cumplidas / (cumplidas + en balde) **≥ 70 %**, y rotas ≤ 10 % de todas, en la tanda de respuestas por defecto; se enseña cuántas por semana y de qué tema (2 o 3).
   - Criterio **CT28**: visitas cumplidas sin la visitada (o alguien de su casa, si se dijo para la casa) en `casa` esa velada = 0; visitas en balde con coste de confianza o reproche = 0.
2. **P1049, lo que deja.** Confianza con la casa del hecho; gracias `kThanks` de la visitada (o quien esté) en esa velada, que cuentan como las de P952; sin P949 ese día.
   - Criterio **CT29**: cada visita cumplida lleva «Has cumplido» y sus gracias en esa velada (100 %), y gracias por esa visita en los 7 días siguientes = 0.
   - Criterio **CT30**: en una velada de visita, charlas de quien no es de la casa visitada = 0 (salvo en balde sin nadie: las de su casa); velada del día vacío en un día de visita = 0.
3. **P1051, la obra de otra casa.** `ConstructionSystem`, al repartir las tareas: la llevada con una promesa `kWork` de hoy con la casa de una obra toma primero una tarea de esa obra que pueda hacer (lee `LifeSystem::promise_in`, como la agenda). `settle_promises`: cumplida si `task_of(llevada, franja)` es esa obra; en balde si no tenía tarea posible; rota como hoy. Las promesas de obra con su propia casa (tema 9, `kAskWork`) no cambian.
   - Criterio **CT31**: compromisos de obra con otra casa cumplidos en otra obra = 0 (cumplidos en esa obra / cumplidos = 100 %); en balde con coste = 0; K1–K11 de la construcción sin cambio con `galsim_build_criteria` (no hay promesas fuera de Una vida).
4. **P971–P978** según §12.13 («Fallos para Antía», 7), con `charla.json` regenerado (frases de Iria ya en el banco).
   - Criterios: CT25 = 0 (ningún compromiso de la velada con quien habla, ninguno cumplido sin estar con la persona o en la obra), CT26 = 0, CT17 = 0, CT16 = 0, CT22 ≥ 95 %, CT23 = 0, CT24 (≤ 8 por partida y año; ≤ 1 por semana), CT7 ≥ 90 % (contando las visitas en balde como no rotas), CT18 100 %, CH4 ≥ 1,5, CH8 ≤ 40 %, R1 y R2 dentro.
5. **P1052:** CH12 ≤ 2,2 de media y ≤ 2,8 en la peor estación; entre 2,81 y 2,9 en verano vale hasta M2b con la cifra; más, no se integra. CH12c a la vista (sin juzgar), con su cifra de antes (2,61; verano 3,30).
6. **Texto (P1050):** plan del día, línea de llegada, en balde con dónde estaba, `--pruebas` con el estado; un guion `visita.txt` de Una vida con una visita cumplida y otra en balde (semilla que lo dé), y su prueba de repetición y de guardar a mitad (la visita a medio camino debe sobrevivir a `guardar`/`--cargar`: ya va en el bloque de la vida).
7. **Coste:** `galsim_bench --vida` dentro de ±5 ns de la cifra actual; huella de oro y la de `un_ano.txt` sin cambios (no hay datos nuevos).
8. Cifras en ADR 0070 y aviso a Uxía para la QA 3 (mismas semillas y personas que la QA 2).

**Frases para Iria** (al banco; mientras no estén, no sale la línea, pero la visita se cumple igual):
- P1050: plan «Velada: a casa de {los_de}, a ver a {persona}.» y «…, a verlos.»; llegada «{persona} está en la cama.», «{persona} está junto al fuego.»; en balde «{persona} no está: {dónde}.» con `{dónde}` por lugar (croa, guardia, fuera, campo…) y «Vuelves a casa.».
- P1049: confirmar que «Bien hiciste en venir.» y las gracias de P952 valen dichas en la propia casa de quien recibe, y si hace falta una de luto (tema 3: una visita tras una muerte no se agradece igual).
- P1051: «En lo de {los_de} no había nada que hacer: {motivo}.» (falta de material, ya acabada).
- Certeza para el códice: que se visite al enfermo y a la casa de luto por la noche junto al fuego es [RECONSTRUCCIÓN] por analogía etnográfica (como la velada de 0015 §6); Iria dice si hay algo mejor.

**Frases de las visitas (Iria, 19-12-2026).** Sin veto: la visita en la velada, sin ritual y sin contagio, no choca con nada de la biblia. Las frases van en el banco, `conversacion-frases.md` §17, con sus claves propuestas; aquí, lo que cambia del encargo:
- **Plan:** «Velada: a casa de {los_de}, a ver a {persona}.» Si `{persona}` es la cabeza de esa casa, «Velada: a casa de {persona}, a ver{lo|la}.» (no «a casa de los de Camalus, a ver a Camalus»). Para la casa: «Velada: a casa de {los_de}.» (sin «a verlos»: ya lo dice ir a su casa).
- **Llegada:** voz del juego, no de una persona. «{persona} está en la cama.» / «{persona} está junto al fuego.»; para la casa, «{los_de} están junto al fuego.».
- **En balde, `{donde}` por lugar del plan:** **«la croa» no**: es palabra de arqueólogo de hoy (gallego *croa*, la corona del castro), y en el juego el lugar `croa` es todo el recinto, donde ya están las casas, así que «ha subido a la croa» es falso. Va por actividad y lugar (tabla en el banco). Si queda alguien de su casa: «Te sientas con {los_de}.»; si no, «Vuelves a casa.».
- **Obra sin tarea:** «En la obra de {los_de} no hay en qué ayudar: {motivo}.» y «Vuelves a lo tuyo.» («en lo de los de…» repite el «de»). Tres motivos: material, acabada, sin tarea a su alcance.
- **Gracias (P1049): las de P952 no valen todas.** «Lo del otro día te lo agradezco.» y «Ya te lo devolveré.» son falsas dichas en la misma velada, y «Me hiciste un favor.» suena a encargo, no a visita. Hace falta **una lista propia de la visita** (la 4 de P952 entra en ella) y **otra de luto** (casa con una muerte en la vigencia de 3c o 3d): en una casa de luto «Me alegra que vengas» no cabe. Las de luto no nombran al muerto ni dicen nada del entierro ni del llanto (ritual funerario castreño desconocido, banco §0).
- **Certeza para el códice (mejor que «analogía etnográfica» a secas):** [RECONSTRUCCIÓN]. No hay ningún dato del Hierro sobre visitas. La analogía es la ayuda a enfermos, viudas y casas sin brazos de la etnografía de Galicia y del norte de Portugal (García Ramos 1909, «Auxilios cooperativos» §II; Dias 1948: 95–96, vecinos que hacen el trabajo de una familia con fiebre tifoidea; biblia `04-hierro-castreno/cooperacion-y-conflicto.md` §3 y tabla de parámetros), que habla de ayudar, no de visitar: la visita junto al fuego es nuestra extensión. Que la cabaña tiene su hogar y que es donde se pasa la noche es lo único firme (lugar `casa` de `actividades.json`). El luto: nada (ver arriba).

### 12.15 Tras programar las visitas: seis dudas de Antía (Roi, 19-12-2026; P1141–P1148)

**Lectura de las cifras** (ADR 0070, «Las visitas y P971–P978»). CH12 baja a 2,15 (verano 2,75) y cumple P1052 sin el margen; 431 visitas cumplidas, 1 en balde, ninguna rota; CT25–CT31 a cero; coste igual. Mi estimación de «en balde 10–25 %» estaba mal: contaba con gente en la croa y de guardia por la noche, y en la velada casi todos están junto a su fuego. Eso no es un fallo, es el castro tal como lo simulamos. Lo que importa para el jugador sí se cumple: promete, va, ve a quién encuentra y le dan las gracias.

| N.º | Qué | Regla | Motivo |
|---|---|---|---|
| P1141 | Visita prometida para un día de asamblea | **Se deja**: se puede prometer, sale en balde y queda «sin hacer», sin coste, con la línea de dónde estaba («{persona} no está: …», el sitio de la asamblea con la tabla de Iria). No se filtra la víspera | Quien promete no sabe el plan de todos; el día de la asamblea es justo cuando se ve que «no estaba» y por qué. Quitarlo sería esconder la única visita en balde que tenemos. Coste cero |
| P1142 | En balde el 0,2 %, no el 10–25 % | **Vale, no se cambia nada.** Se corrige la estimación de §12.14 (en balde < 1 % mientras no haya visitas entre casas ni guardias de noche fuera de la 4a). CT27 sigue igual (≥ 70 %). No se fuerza ninguna ausencia para que «falle» | Una ausencia inventada para dar sorpresa sería ruido: el jugador la leería como azar sin causa. La incertidumbre volverá sola con M2b (la gente que se visita) y con los vigías de la 4a |
| P1143 | La velada de la visita corta el tiempo (corte 15) | **Confirmado** (provisional): corta, también en balde. Es la consecuencia de una decisión del jugador y hay 0,1 por semana: con «seguir» tiene que verla | Prometer y que «seguir» se salte el resultado rompe el arco prometer → ir → ver. Por su frecuencia no pesa en CH1–CH2 |
| P1144 | Las gracias de la visita (`kVisitThanks`) fuera de CH6, CH7 y CH10 | **Bien así.** CH6–CH10 miden que no te asalten las mismas personas o tu casa (P585–P590); las gracias son el pago de algo que eligió el jugador y no cortan ni preguntan. Siguen contando para CT29 | Si contaran, visitar empeoraría las métricas de agobio y el equilibrio empujaría a no visitar |
| P1145 | «Algo podemos dar» (tema 2, si tu persona encabeza su casa) | **Pasa a «Veré qué podemos hacer.»**, la de Iria, en los dos grupos (quien habla es o no de la casa del hecho). Efecto el de «Lo hablaré en casa» (**sabes** y la noticia a tu casa; nada se promete). Afina P979: la cabeza no «lo habla en casa», decide; así no promete grano y suena a quien manda. **Cuando llegue la E2** (0080, «44a»: préstamo entre parientes), esta respuesta es el enganche natural: con grado de lazo 1–2 y despensa en verde abrirá el préstamo de verdad, con su texto; eso se diseña en la E2, no ahora | Prometer lo que el núcleo no hace es lo que quitaron P972 y P979; y dejar el gancho evita reescribir el tema 2 cuando haya préstamos |
| P1146 | Motivo «lo que queda pide más oficio» (obra sin tarea) | **Se deja en el banco, dormido y sin criterio.** No se cambia la construcción para que salga: dar la tarea más fácil a quien ayuda es lo correcto. Saldrá si un día la obra solo tiene tareas con nivel mínimo (herramientas, piedra labrada) | Quitarlo no ahorra nada y volver a meterlo costaría una ronda de frases; forzarlo empeoraría el reparto de la obra (K1–K11) |

**Para Iria y Antía** (en la misma rama, pequeño): P1145, Iria cambia en el banco (`conversacion-frases.md`, respuesta 2 del tema 2 con `tu_casa_encabezas`) «Algo podemos dar.» por «Veré qué podemos hacer.»; Antía regenera `charla.json` con `tools/charla_desde_frases.py` y comprueba que ninguna cifra se mueve (mismo efecto; solo cambia la huella de Una vida si el texto entra en ella). Lo demás (P1141–P1144, P1146), nada que programar: anotar en ADR 0070 que la estimación de en balde se corrige (P1142).

**Dos dudas de Iria tras revisar las frases** (banco §18, 19-12-2026):

| N.º | Qué | Regla | Motivo |
|---|---|---|---|
| P1147 | `reunirse` y `descansar` no son faena | **Un compromiso no «deja» `reunirse` ni `descansar`:** `promise_leaves` da `kNone` para las dos, así que no hay «(dejarás …)», ni línea del alba ni pista, ni corte del tiempo de P966 («tu casa cuenta hoy contigo para otra cosa»), ni reproche por eso. Sigue igual que la visita del día de asamblea sale en balde (P1141) y que, si la llevada encabeza su casa y falta a la votación, lo cuenta la asamblea como siempre, no la charla | Nadie cuenta contigo para descansar o para ir a la reunión; avisar de que «dejas lo tuyo» es falso y gasta un corte en nada. Menos avisos falsos, y los verdaderos pesan más |
| P1148 | El reproche de tu casa tras una visita a un enfermo o a una casa de luto | **Sin la 3 de `reproche_motivo`** («{persona} tendrá su casa…») cuando el compromiso fue una visita (temas 2 y 3); valen la 1 y la 2, que reconocen la visita («Ya sé que estabas con…», «Bien está ayudar a…»). Si la tarea no admite la 1 ni la 2 (masculina), sale el reproche sin motivo de P950. El coste de confianza con tu casa no cambia | El dilema tiene que seguir costando (tu casa perdió una mano), pero tu gente no desprecia que visites a un enfermo: le pesa la faena, no la visita. Con P1147 el caso es raro (solo guardia o cuidar en la velada) |

**Para Antía** (misma rama, pequeño): P1147 en `promise_leaves` (núcleo; con eso callan solas las líneas del texto) y P1148 en la elección de `reproche_motivo`. Comprobar CT7, CT18, CT22, CT24 y CH1–CH2 con 40 × 2 (`--charla`): las líneas del alba y los cortes de P966 deberían bajar un poco; ningún umbral debería cambiar. Actualizar `texto_visita` si su huella cambia.

### 12.16 Tras la QA 3 de M2: lo que el alba promete, el puerperio y la visita que viene (Roi, 19-12-2026; P1164–P1177; sin medir)

**Lectura de la QA 3** (`docs/qa/qa3-m2-visitas.md`, Uxía). Sin críticos, y el arco de la visita es lo mejor de Una vida: prometer por fin sirve. Lo que falla es de confianza en el texto: el alba dice «vas» y no vas (Q3-1), y la tecla que da la pista no hace lo que dice (Q3-2). Regla de fondo de esta sección, la misma de ADR 0063 §20: **lo que el texto afirma antes de que pase, o pasa, o se explica.** Y una lectura de Q3-5 que cambia el orden de lo que sigue: lo que más baja el día vacío de quien está en casa no es M2b (unas 0,02–0,03 charlas al día, §13.5), sino que **vengan a verla**.

**Q3-5, qué mide CH12 y por qué no sale P973 (lo comprobado en el código y en ADR 0070):**
- La tanda «por defecto» de `galsim_life_criteria --charla` (semillas impares) responde lo marcado `por_defecto`, que en los temas 2, 3 y 4 no promete nada («Que se cuide»): **es el jugador que dice que no**. La otra mitad responde al azar (un tercio de «sí»). El 2,15 de CH12 es la mezcla de los dos, sobre el año entero. Uxía jugó la siega y enero, las dos estaciones más vacías; por eso su «no» (3,25–3,5) queda por encima y su «sí» (2,4–2,5) por debajo. No hay un fallo de medida, pero la cifra que se juzga esconde al jugador que no promete.
- **La velada del día vacío no tiene azar**: sale siempre que quede un hecho que tu persona no haya oído ni sepa (`draw_evening`). Si sale en el 4 % de los días vacíos jugados es porque, en la siega y en invierno, las charlas del día ya han gastado lo poco que pasa. **P973 solo cuenta la obra (4a, 4g) y lo visto en un encargo (6)**: en la siega y en invierno la construcción para y los encargos con algo visto son raros, así que no puede salir en las quincenas que jugó Uxía; en primavera sí. Es estacional por diseño, no un fallo. No se ensancha P973 con más fuentes: lo que falta en invierno es gente, no noticias de la propia casa, y eso lo trae P1175.

**Qué se decide (provisional):**

| N.º | Qué | Regla | Motivo |
|---|---|---|---|
| P1164 (Q3-1) | Lo que ya no se puede cumplir, en balde y dicho al alba | Si al alba el compromiso ya no se puede cumplir por algo que se sabe al despertar (**en cama, la calentura que la agenda manda a casa, una herida**; la obra **sin tarea posible ese día**: parada por la estación, acabada o sin material), pasa a **en balde** (estado 6, sin coste ni reproche), no a anulado. El alba **no dice «Vas…» ni da la pista**: dice por qué, «Con esta calentura no vas a ver a Adronus.» / «En la obra de los de Adronus no hay en qué ayudar: {motivo}.» (la de P1051), y por la noche no hay «Has cumplido». Si se tuerce después del alba (cae en cama a mediodía), en balde con línea de noche: «No has podido ir a ver a {persona}: {motivo}.». La comprobación es **una sola**: la misma que hoy anula en el núcleo (`check_slot` y la obra de P1051), leída por el alba. Anulado sin línea solo queda para la muerte o la marcha de la persona visitada (su noticia ya sale) | Que el alba diga «vas» y no vayas enseña que el alba miente; que diga por qué no vas enseña cómo funciona el mundo (estar enfermo cuesta) |
| P1165 (Q3-1.3, Q3-6) | No ofrecer ayuda que se sabe imposible | La respuesta «Mañana iré a echarles una mano» (y «Mañana os echo una mano») **no sale** si mañana esa casa no tiene ninguna obra que se pueda trabajar **por el calendario** (la estación de la obra, la siega) o si no tiene obra abierta (la casa ya está acabada: «ya duermen en su casa nueva»). Lo que no se sabe de antemano (falta de material, tarea fuera de su nivel) sigue saliendo y acaba en balde con su línea (P1051). La lectura es de solo lectura sobre la construcción (meses de la tarea y obras abiertas de esa casa) | Todo el castro sabe que en la siega no se levantan paredes; ofrecerlo es una trampa. El material sí es sorpresa, y en balde se explica |
| P1166 (Q3-2) | La visita se decide al salir | El corte de la visita (corte 15) salta **al empezar la velada, antes de llegar**: «Es hora de ir a casa de los de Camalus, a ver a Condisa. (Para quedarte: hacer {orden}.)». La llegada, quién hay y las gracias salen **después**, al seguir. Si el jugador cambia la franja en ese corte, la visita queda **rota** (coste de siempre) y no hay gracias. La pista del alba de una **visita** pasa a decir cuándo: «(Irás en la velada; antes de salir se para el tiempo por si te quedas.)». La de un compromiso de mañana (la obra) no cambia: `hacer` al alba ya sirve. No se añade una orden para cambiar una franja futura | El jugador decide en el momento en que la persona decide, con la pista que funciona; añadir «hacer en la velada» desde la mañana sería otra regla que aprender para un caso que el corte ya cubre |
| P1167 (Q3-10) | La visita rota se cuenta | Por la noche, si la visita quedó rota: «Le dijiste a {persona} que irías, y no has ido.» (o «a los de {cabeza}», si se dijo para la casa). Sin gracias (con P1166 ya no llegan antes) | Hay línea de «Has ido…»; la de no haber ido, que tiene coste, no puede faltar |
| P1168 (Q3-3) [→ IRIA] | Recién parida y lactante | Durante `dias_puerperio` (40, `actividades.json`, ya en la agenda: «sin trabajo de fuerza ni lejos de casa») **no se le ofrecen** a la madre las respuestas que prometen salir (visita, obra de otra casa); sale en su lugar «Cuando pueda, iré.» (sin compromiso, el efecto de la respuesta por defecto) [→ IRIA, la frase]. Pasados esos días, **el lactante va con ella** a la visita (P1047): «Estás en casa de los de {cabeza}, con … y con {lactante} en brazos.», y nunca sale «Hoy has dejado sin hacer: cuidar» por su propio lactante. Iria dice si 40 días vale como [RECONSTRUCCIÓN] y si una madre con un lactante de pocos meses sale de noche en invierno; si no, se acorta o se alarga el dato, no la regla | Lo que ya sabe la agenda lo respeta la charla (una sola definición del puerperio). El puerperio es justo cuando más falta que vengan a verla: lo trae P1175 |
| P1169 (Q3-5) | CH12 por jugador | CH12 se enseña **por tanda**: la media (se juzga como en P1160) y, aparte, **CH12-no** (la tanda por defecto, la de quien no promete) con su verano e invierno. CH12-no **sin juzgar** hasta medir P1175; con esa medida pongo su umbral aquí (nunca más alto que la cifra medida). Que diciendo «sí» el día se llene más es lo que se busca: es la recompensa de comprometerse | El número que se juzga tiene que ver al jugador que no promete; inventar su tope antes de tener con qué bajarlo sería otro «hasta» |
| P1170 (Q3-5) | La velada y P973 | **No se tocan.** Se enseñan por estación: CT21 (veladas en días vacíos) y cuántas son de P973 | Es estacional por diseño (arriba); la cifra por estación evita volver a sospechar un fallo |
| P1171 (Q3-6) | «Has cumplido» de la obra | Nombra la casa de la obra, como la visita: «Has echado una mano en la obra de {los_de}, como dijiste.» [→ IRIA]. El reproche de tu casa ese mismo día sigue igual (es el coste) | Con P971 el compromiso es con esa casa; nombrar a tu cabeza lo contradice |
| P1172 (Q3-7, Q3-8) | Nombres en todas las líneas | `said_name` (P978) en **todas** las líneas que nombran: el corte, «Estás en casa de…», la llegada, «¿Te puedo dejar a…?», «Mañana te quedas con…». Si la persona es **de la casa de tu persona**, primero el parentesco con ella («tu madre», «tu hija») y, si no lo hay, «la de tu casa»; nunca «la de casa de {tú}» | Una sola regla de nombres; con dos excepciones ya no se distingue a quién se refieren |
| P1173 (Q3-9) | «Has dejado sin hacer» | La lista de la noche **nunca** dice `reunirse` ni `descansar` (la misma definición de P1147, `promise_leaves`) | P1141 ya dijo que la visita del día de asamblea es en balde sin coste; la noche no puede contarlo como faena |
| P1174 (Q3-11) | `sabes` | Una entrada por hecho (la más reciente, si se oyó varias veces); lo que no es de nadie (el tiempo) va por su tema, «Lo que se dice del tiempo», sin nombre | Una lista con cuatro líneas iguales no se lee |
| P1175 | **La visita que viene** (adelanta P1047 para tu casa) | Ver abajo | Lo que más cambia la vida de quien se queda en casa (impresión 3 de la QA 3) y cabe con la misma idea de P1046, sin la agenda |
| P1176 | Orden de lo que sigue | **Antes de M2b**: primero los fallos de la QA 3 (encargo 1–4), luego P1175 (encargo 5–6) y luego M2b tal como está en §13.5 (desde su paso 0). Si Antía ya está a mitad de un paso de M2b, lo acaba y pasa a esto. Las visitas **entre casas que no lleva el jugador** siguen detrás de RGb (§13.5, «Espera»); solo se adelantan **las de otras casas a la tuya**. Anotado en §13.5 | La visita que viene trae más decisiones a quien no sale que toda M2b junta (unas 0,02–0,03 charlas al día) y reutiliza el código de la visita, que está fresco |
| P1177 | Criterios VV1–VV4 | Ver abajo | |

**P1175, la visita que viene (solo Una vida, solo a la casa de tu persona):**
- **Por qué vienen** (hechos de tu casa, con su vigencia): alguien de tu casa **en cama** (catarro en cama, mal de pecho, herida) mientras lo esté; un **nacimiento**, los primeros 14 días (`visita_viene_dias_nacimiento`); una **muerte**, la vigencia de 3c. Es el espejo de lo que tu persona puede prometer (temas 2 y 3).
- **Quién viene:** una persona de **otra casa**, de 14 años o más, que no esté en cama y cuya velada sea en su casa con `reunirse` o `descansar` (ni guardia, ni cuidar, ni fuera), con **lazo** con alguien de tu casa (`kinship`, suma ≤ 4) o, sin lazo, con la confianza de su casa en la tuya ≥ `visita_viene_confianza` (60). Peso: lazo cercano antes que lejano; con lazo, la persona más cercana. Cada casa viene **una vez por hecho**.
- **Cuándo:** en la velada, con `visita_viene_prob` (0,3; sin medir) cada día con un hecho vigente; como mucho **una al día** y `visita_viene_semana_max` (2) a la semana. No viene si tu persona no pasa la velada en su casa (tiene una visita prometida, está fuera o en la asamblea), ni una persona a la que tu persona visita esa noche.
- **Cómo se resuelve sin la agenda** (como P1046): la agenda, las necesidades y la comida no cambian (el que viene cena y duerme en su casa; no hay contagio por visitar, riesgo ya anotado en P1046). Solo la vida lee esa velada como «en casa de tu persona» para el que viene: es uno más de los que pueden hablar con ella. Sin datos nuevos de la agenda: no cambia la huella de oro ni la de El común; cambia la de Una vida.
- **Qué ve el jugador:** «Viene {persona}, de casa de {cabeza}, a ver a {enfermo}.» (o «a ver al pequeño», «a estar con vosotros», según el motivo) y una línea suya de compañía (lista nueva de Iria: enfermo, nacimiento y luto, sin nombrar al muerto ni el rito, como P1049). Después, **la charla de esa velada sale de quien viene** (sustituye a la velada del día vacío de P949 ese día): sus hechos, los de su casa en primera persona (`de_la_casa`) antes que los de oídas, con el sorteo de siempre y sus respuestas, que pueden prometer. Si no tiene nada que contar, solo la llegada y su línea. No se fuerza materia.
- **Qué deja:** nada por sí misma (ni confianza ni compromiso): es vida de fondo que no eligió el jugador. Lo que deje la charla, lo de siempre.
- **Corte y métricas:** la llegada y la línea de compañía no cortan ni cuentan en CH6, CH7 ni CH10 (como las gracias, P1144); la charla con tema corta y cuenta como cualquier charla de otra casa (CH4, CH12, `charlas_que_cortan`).
- **Parámetros nuevos** en `vida.json` (y su validador): `visita_viene_prob` 0,3, `visita_viene_semana_max` 2, `visita_viene_confianza` 60, `visita_viene_dias_nacimiento` 14. Todos de equilibrio, sin medir.
- **Base:** [RECONSTRUCCIÓN], la misma que P1046 (Iria, §12.14: ayuda a enfermos y casas sin brazos en la etnografía de Galicia y del norte de Portugal; la visita junto al fuego es nuestra extensión). Iria confirma si la visita a la recién parida tiene algo mejor o algo en contra.

**P1177, criterios** (en `galsim_life_criteria --charla`, 40 × 2):

| Código | Qué mide | Objetivo |
|---|---|---|
| VV1 | Visitas que vienen por semana, por estación y por motivo; y cuántas traen charla con tema | Sin juzgar; espero 0,2–0,6 por semana en invierno y 0,05–0,2 en verano |
| VV2 | Incoherencias: quien viene no está en su casa en el plan esa velada, está en cama, tiene menos de 14 años o es la persona a la que tu persona visita esa noche; visita sin hecho vigente; dos de la misma casa por el mismo hecho; más de 2 a la semana | 0 en cada una |
| VV3 | CH12c (en casa ≥ 2/3) y CH12-no frente al antes | CH12c **baja al menos 0,2** de media y la media de CH12 no sube; si no llega, se sube `visita_viene_prob` (hasta 0,5), nada más |
| VV4 | Coste de la vida (`galsim_bench --fundacion --perfil --vida`) | ± 5 ns de la cifra actual |
| CT30 | Se amplía: velada de visita prometida con visita que viene el mismo día | 0 |
| P1164 | Compromisos anulados después de que el alba dijo «Vas…»; alba con «Vas…» en un compromiso que acaba en balde por algo sabido al alba | 0 · 0 |
| P1165 | «Mañana iré a echarles una mano» ofrecida sin obra posible por el calendario o sin obra abierta | 0 |

**Cifras que espero (estimación sin medir, 40 × 2):** CH12 −0,05 a −0,15 de media (más en invierno); CH12c −0,2 a −0,4; CH4 +0,05; las visitas en balde por P1164 suben un poco (los catarros de invierno), sin coste. Con P1165 los compromisos de obra de la siega bajan a casi cero.

**Encargo para Antía, en orden** (rama propia desde `main`; medir con 40 × 2 tras el 4 y tras el 6, y R1–R2 con 20 × 2 `--comprobar`):
1. **Q3-4 (fallo):** `sabes` apunta lo que te acaban de contar: la clave de la fiebre y de la tos por persona, no por casa (si es lo que dice Uxía), y la petición de comida respondida con «Lo hablaré en casa» (P972). Con P1174 (una entrada por hecho, el tiempo sin nombre).
2. **P1164, P1165:** en balde al alba con su motivo (la misma comprobación que hoy anula), línea del alba y de noche; respuesta 1 de la obra solo con obra trabajable mañana por el calendario o con obra abierta. Criterios P1164 y P1165 a 0.
3. **P1166, P1167:** el corte 15 al empezar la velada, antes de la llegada; la pista del alba de la visita; la línea de la visita rota. Actualizar `visita.txt` y su prueba de repetición y de guardar (la visita a medio decidir debe sobrevivir a `guardar`/`--cargar` en el corte).
4. **Menores:** P1168 (puerperio en las respuestas; el lactante en la llegada; sin «cuidar» dejado por el propio lactante), P1171, P1172, P1173. P1169 y P1170 en los criterios (CH12-no, CT21 y P973 por estación). Las frases nuevas no salen hasta que estén en el banco; la regla se aplica igual (la respuesta prohibida no sale aunque falte la frase de sustitución).
5. **P1175, la visita que viene:** derivado del día «quién viene a la casa de la llevada en la velada» (flujo `LIFE`, propósito nuevo), en los candidatos de la velada como en P1046; sus líneas; parámetros en `vida.json` y el validador.
6. **Criterios VV1–VV4** y CT30 ampliado; cifras en ADR 0070 (antes y después) y aviso a Uxía para la QA 4 con las mismas semillas y personas (Reburra en puerperio, semilla 42, es la prueba buena).
7. Después, M2b desde §13.5 paso 0.

**Para Iria** (al banco; mientras no estén, la línea no sale, pero la regla sí):
- P1164: «Con esta calentura no vas a ver a {persona}.» y variantes por motivo (en cama, herida); la de noche «No has podido ir a ver a {persona}: {motivo}.».
- P1166: corte «Es hora de ir a casa de {los_de}, a ver a {persona}.» y la pista del alba nueva de la visita.
- P1167: «Le dijiste a {persona} que irías, y no has ido.» y la de la casa.
- P1168 (consulta): si 40 días de puerperio valen como [RECONSTRUCCIÓN] para no salir de visita, y si una madre con un lactante de pocos meses sale de noche en invierno; la respuesta «Cuando pueda, iré.»; la coletilla del lactante en brazos.
- P1171: «Has echado una mano en la obra de {los_de}, como dijiste.».
- P1172: confirmar «la de tu casa» cuando no hay parentesco.
- P1175: llegada por motivo («a ver a {enfermo}», «a ver al pequeño», «a estar con vosotros») y la lista de compañía de quien viene (enfermo, nacimiento, luto), con su certeza para el códice.
- Q3-12: «Reburra, la hija de Vecius, la pequeña de la madre, ha muerto.»: la forma buena para la muerte de una criatura (Uxía propone «La pequeña de Albura ha muerto.»).

**Pregunta para el director:** ninguna. Todo es detalle de M2 y adelantar una parte de M2b que ya estaba en el plan (P1047).

### 12.17 Tras los arreglos de la QA 3: cuatro dudas de Antía (Roi, 20-12-2026; P1207–P1210; sin medir)

Todo es de detalle y provisional (0020 §2); nada cambia el rumbo. Se enseña en la demo de M2 / QA 4.

| N.º | Duda | Regla | Motivo |
|---|---|---|---|
| P1207 | VV3 no se cumple (0,01 visitas que vienen por semana; CH12c no baja ni con `visita_viene_prob` 0,5) | **Se amplían los motivos solo con lo que en la vida real trae visitas, y se deja de juzgar VV3.** Motivos nuevos: (a) **la convalecencia**: los `visita_viene_dias_convalecencia` (5) días siguientes a levantarse de cama (catarro en cama, mal de pecho o herida), también si es tu persona; (b) **la recién parida**: el nacimiento vale todo `dias_puerperio` (40) y no solo 14 (`visita_viene_dias_nacimiento` pasa a 40). «Alguien de tu casa en cama» ya incluye a tu persona: si no la cuenta, es un fallo y se arregla. **No** cuentan los catarros sin fiebre: nadie va a ver a quien solo moquea, y la visita perdería sentido. `visita_viene_prob` vuelve a 0,3. VV3 pasa a **sin juzgar** (se enseña CH12c antes y después); se juzga solo que **la media de CH12 no sube** | El cuello de botella son los hechos, y está bien que lo sean: una visita sin motivo sería ruido. Los días vacíos del verano los llenará M2b (las visitas entre casas y su vida propia), no inflar este motivo. Espero VV1 de 0,05–0,15 por semana; si sale por debajo de 0,03 me lo decís y lo miro con la cifra |
| P1208 | No ofrecer un compromiso cuya tarea la agenda no le dejaría hacer (embarazo avanzado, puerperio, edad) | **Vale.** Es la regla de P1165 y P1168 llevada a su raíz: una sola comprobación (la de la agenda) decide qué se ofrece. En su lugar sale la respuesta sin compromiso («Cuando pueda, iré.» o la que toque) | Ofrecer lo que el cuerpo no deja es lo mismo que el alba que dice «vas» y no vas |
| P1209 | La velada de una visita llega durante `esperar` | **Bien:** el tiempo para antes de salir, como en `seguir` (P1166). Para **una vez** por visita | Decidir si vas es la única decisión de la visita; ninguna tecla de avanzar puede saltársela |
| P1210 | Compromisos imposibles por otras razones, anulados sin línea | **Se quedan así**, con un contador en los criterios (`P1210`, anulados sin línea por motivo, 40 × 2): sin juzgar si ≤ 2; por encima, aviso y me lo pasáis con el motivo | Muy raro: escribir líneas para casos que no se ven no merece la pena, pero hay que saber si dejan de ser raros |

**Encargo para Antía** (misma rama de la QA 3 o la siguiente; medir con 40 × 2 `--charla` y R1–R2 con 20 × 2 `--comprobar`):
1. P1207: motivos de convalecencia y puerperio en P1175 (`visita_viene_dias_convalecencia` 5 nuevo y `visita_viene_dias_nacimiento` 40, en `vida.json` y el validador); comprobar que tu persona en cama cuenta; `visita_viene_prob` a 0,3; VV3 sin juzgar salvo «CH12 media no sube». La llegada de la convalecencia usa «a ver a {persona}» (frase de Iria si quiere una propia: «a ver cómo sigue {persona}»).
2. P1208 y P1209: ya hechos; dejarlos en ADR 0070 con su número.
3. P1210: el contador en los criterios.
4. Cifras de VV1 y CH12c (antes y después) en ADR 0070 y a Uxía para la QA 4.

**Para Iria:** si la convalecencia y la visita a la recién parida durante 40 días tienen base o algo en contra (misma [RECONSTRUCCIÓN] que P1046), y la llegada «a ver cómo sigue {persona}».

**Pregunta para el director:** ninguna.

### 12.18 Tras P1207–P1210 y el paso 0 de M2b: VV1, R1 con el mundo y CH4 (Roi, 20-12-2026; P1216–P1218; sin medir)

Todo es de detalle y provisional (0020 §2); nada cambia el rumbo. Se enseña en la demo de M2 / QA 4.

| N.º | Duda | Regla | Motivo |
|---|---|---|---|
| P1216 | VV1 sale 0,02 visitas que vienen por semana (de 37 a 100 en 80 partidas-año; 17 para tu persona en cama), bajo el aviso de 0,03; CH12 no sube (2,19) | **Se acepta y no se ajusta nada ahora.** VV1 sigue **sin juzgar**; se vuelve a mirar al cerrar M2b. No se suben `visita_viene_prob` ni los días de los motivos | Los motivos ya son todos los que en la vida real traen visitas (P1207); la cifra baja dice que en dos años pasan pocas cosas graves, y eso está bien. Una visita debe significar algo: si viene a menudo, deja de notarse. Lo que falta en los días vacíos es vida propia de las otras casas, y eso es M2b, no este motivo. Lo bueno: casi se triplican y CH12 no empeora |
| P1217 | R1 (El común) se juega sin el mundo; Una vida ya juega como el texto | **Sí: R1 también se juega con el mundo** (vecinos, conflictos, monte y despensa, como `galsim_texto`), y `--sin-mundo` da el antes, igual que en Una vida. Mismo rango (8–20 cortes al año). Si con el mundo sale de rango, se enseña el desglose por motivo y me lo pasáis antes de tocar nada | Un criterio mide lo que juega el jugador; El común del texto lleva el mundo encendido, y los robos, el fuego y los avisos de la despensa también cortan el tiempo. Medirlo sin ellos daría un R1 que nadie juega |
| P1218 | CH4 da 1,66 con el mundo, bajo el 1,7 final de P1160 | **Confirmado: el 1,7 se juzga al cerrar M2b** (pasos 1–7); hasta entonces se enseña sin juzgar, con el aviso por debajo de 1,6. **Si M2b no llega a 1,7**, no se inventan temas: se mira el embudo por fuente de `--charla` y se sube el peso de los temas 6 y 8 (las otras casas) en la velada, en pasos de 0,1 y con CH12 vigilado; si aun así no llega, el umbral final pasa a 1,65 con el mundo y lo anoto como provisional | La diferencia es pequeña (0,04) y su causa probable es buena: con el mundo hay más hechos de un mismo tipo (robos, monte). M2b trae justo lo que falta, la variedad de las otras casas. Bajar el umbral es el último recurso, no el primero |

**Encargo para Antía** (en M2b o antes, si es barato):
1. P1217: R1 con el mundo por defecto en `galsim_life_criteria` (`--sin-mundo`, el antes); cifra antes y después en ADR 0070.
2. P1216 y P1218: VV1 y CH4 sin juzgar hasta cerrar M2b (CH4 con aviso < 1,6); al cerrar M2b, CH4 ≥ 1,7 juzgado, con el plan de P1218 si no llega.

**Para Iria:** nada nuevo (sigue lo pedido en P1207: la llegada «a verte» y la compañía en segunda persona).

**Pregunta para el director:** ninguna.

### 12.19 Tras la QA 4 de las visitas: lo en balde, dos promesas y la recién parida (Roi, 20-12-2026; P1219–P1226; sin medir)

Todo es de detalle y provisional (0020 §2); nada cambia el rumbo. Se enseña en la demo de M2. Base: el informe de Uxía (`docs/qa/qa4-visitas.md`). Lo que no está aquí (Q4-1, Q4-2, Q4-6, Q4-9, Q4-12, Q4-13, Q4-15, Q4-17, Q4-18) es fallo de código, y Q4-5, Q4-7, Q4-8 y Q4-14 son de frases (Iria, con Antía); P1221, P1224 y P1225 solo fijan lo que esos arreglos deben cumplir.

| N.º | Duda | Regla | Motivo |
|---|---|---|---|
| P1219 (Q4-3) | Lo que va en balde se cobra: «Hoy has dejado sin hacer: …» y reproches | **En balde nunca cuesta nada, y se mantiene P1164.** (a) Si se sabe **al alba**, el compromiso no ocupa la franja: la persona hace lo que se esperaba de ella (cuidar, acarrear, la asamblea) y, si lo hace, no hay «dejado sin hacer». (b) Si se sabe **después** (la casa vacía al llegar, la calentura de mediodía), la franja perdida **no entra** en «Hoy has dejado sin hacer» ni en los reproches de la casa (ni «te esperamos y no viniste», ni la confianza de P1143): se cuenta solo la línea de en balde. (c) Lo que sí se cobra es lo que el jugador elige después: si vuelve a casa y en vez de cuidar se echa a dormir, eso sí sale como siempre | Castigar algo que el jugador no podía evitar enseña que prometer es malo, y deja de prometer: justo lo contrario de lo que busca M2. El coste tiene que estar en las decisiones, no en la mala suerte |
| P1220 (Q4-4) | Dos «Mañana iré…» para la misma velada; la segunda se pierde | **No se ofrece la segunda.** Si la velada de mañana ya tiene una visita o una obra prometida, las respuestas que prometen esa misma velada se sustituyen por «Cuando pueda, iré.» (sin compromiso, como P1168), y la pista lo dice: «(Mañana ya vas a casa de {cabeza}.)» [→ IRIA, la frase]. Va en la misma comprobación que P1165 (`answer_open`): una sola definición de lo que se puede prometer | Elegir entre dos promesas sería un dilema bonito, pero aquí aparece por azar, con pocas líneas de diferencia, y el jugador no sabe que la primera ya cuenta. Avisar después es peor: se entera de que le hemos dejado hacer algo imposible. No ofrecerlo enseña la regla en el momento (una velada, un sitio) y no cuesta nada |
| P1221 (Q4-11) | Visita prometida para el día de asamblea | **La asamblea se sabe la víspera**: (a) la víspera no se ofrece «Mañana iré…» para una velada de asamblea (misma regla que P1220, pista «(Mañana se juntan las casas.)»); (b) si ya estaba prometida, al alba pasa a **en balde** con su motivo («Hoy se juntan las casas: a casa de {cabeza} irás otro día.») [→ IRIA] y la persona va a la asamblea. Las líneas de la tarde y el corte salen de ese estado, no de la visita | Es la regla de P1164: lo que se sabe al alba se dice al alba. Que la pista mande quedarse en casa el día que se juntan todos es el texto contradiciendo al mundo |
| P1222 (Q4-10) | Reburra, recién parida y sin parientes en el castro, no recibe ninguna visita en 40 días | **Solo para el nacimiento, también vienen las vecinas**: una **mujer** adulta de otra casa con la confianza de su casa en la tuya ≥ `visita_viene_confianza_nacimiento` (**40**, nuevo en `vida.json`, sin medir), además de los parientes y de quien pasa los 60 de siempre. Peso: parientes primero; entre las vecinas, la de más confianza. Cama, convalecencia y luto no cambian (P1207). **Si ni así viene nadie, se acepta**: una casa recién llegada y sin lazos que nadie visita es realista y dice algo del mundo | Ir a ver a la recién parida es lo más compartido entre casas en la etnografía que tenemos (Iria, §12.14), y sobre todo cosa de mujeres; con 60 de confianza y sin lazo, una casa fundadora no lo cumple nunca. Bajarlo para todos los motivos inflaría las visitas (P1216 quiere que signifiquen algo). [RECONSTRUCCIÓN]; **@Iria** confirma que la visita de vecinas a la parida es defendible o la matiza |
| P1223 (idea de Uxía) | P1164 solo cuenta líneas | **Se pasa a criterio, P1164b** (en `galsim_life_criteria --charla`): (a) compromiso en balde o «no has podido ir» cuya persona **sí estuvo** en el sitio prometido en esa franja (plan real); (b) «Has cumplido» o «como dijiste» sin haber estado; (c) alba en balde y la persona en el sitio prometido esa misma mañana o velada; (d) franja en balde contada en «dejado sin hacer» o en una causa de confianza (P1219). **Objetivo: 0 en cada una**, juzgado | Q4-1 pasó con los criterios en verde porque medían el texto y no el mundo. Un criterio de coherencia tiene que comparar los dos |
| P1224 (Q4-16) | La pista del corte dice unas veces «hacer cuidar» y otras «descansar» | La pista del corte nombra **siempre la tarea que se esperaba** de esa franja («hacer {tarea}»); «descansar» solo si lo esperado era descansar. Una sola función para el alba, el corte y `dormir` (Q4-15) | Si la pista propone algo que igualmente deja la tarea sin hacer, el jugador aprende que la pista no sirve |
| P1225 (Q4-5, Q4-7) | La familia y la muerte de su criatura | **Regla de quién habla, frases de Iria**: (a) el padre, la madre y los hermanos **nunca** cuentan un hecho 3d de su propia criatura con las frases de oídas; si hablan de ello, solo con una variante propia en primera persona («Hemos perdido a {nombre}.») [→ IRIA], sin respuesta «¿Qué ha pasado?»; (b) a ellos tampoco se les cuenta 3d con ninguna frase; (c) la línea de la noche para la familia es la suya [→ IRIA, «Ha muerto {nombre}, tu pequeño.»], nunca «Muere {nombre}.». Lo mismo vale para hablar de uno mismo (Q4-8): quien es el sujeto del hecho no habla de sí en tercera persona (como P971) | Son las pocas líneas que más pesan del juego (impresión 3 de Uxía). Una regla de quién puede decir qué evita que vuelva a salir con otra frase |
| P1226 | Q4-1 | Coincido en que es fallo de código, con la regla que debe cumplir: la comprobación de en balde de la noche mira **el estado al empezar la franja** (si fue, fue: «como dijiste»); y lo dicho en balde al alba **quita la orden** de ir (con calentura, a casa como manda la agenda) | Es P1164 tal como estaba; lo apunto para que P1164b lo juzgue |

**Encargo para Antía** (antes de seguir con M2b, en este orden):

| Paso | Qué |
|---|---|
| 1 | Q4-1 con P1226, y Q4-2: en balde al alba quita la orden; la noche lee el estado de la franja; motivo real de la obra (sin material) |
| 2 | P1219: lo en balde fuera de «dejado sin hacer», reproches y confianza; al alba, la tarea esperada |
| 3 | P1220 y P1221 en `answer_open` (velada ya prometida, velada de asamblea) y en balde al alba por asamblea |
| 4 | P1222: `visita_viene_confianza_nacimiento` 40 en `vida.json` y el validador; VV1 con el motivo «vecina» aparte y cuántos puerperios acaban sin ninguna visita (sin juzgar) |
| 5 | P1223: criterio P1164b, juzgado a 0 |
| 6 | P1224, P1225 (la regla; las frases cuando lleguen de Iria) y los fallos Q4-6, Q4-9, Q4-12, Q4-13, Q4-15, Q4-17, Q4-18 |

**Para Iria:** las frases de P1220, P1221 y P1225, la variante «sin material» de P1164 (Q4-2), Q4-8 y Q4-14, y la base de P1222.

**Cifras que espero (sin medir):** VV1 sube a 0,03–0,05 por semana (sobre todo nacimiento); CH12 no se mueve; P1164b a 0 tras el paso 1.

**Pregunta para el director:** ninguna.

### 12.20 Respuesta de Roi a la M2b programada: CB4, 10h, los raros y lo que falta (20-12-2026; ADR 0070; P1238–P1241; sin medir)

Lo medido por Antía (rama `claude/vida-m2b`): CB4 90 % (40–80 %); con solo las dos casas y sus parientes, 84 %. En 20 × 6 años no salen 10f, 10i ni `herencia_castro`. Lo demás cumple (CH4 1,96, CH2 2,99, CH12 2,03, CB5 7 %).

**P1238 · CB4: cambia el rango, no la regla ni la vigencia.** En un castro de 30 personas, enterarse de nueve de cada diez riñas entre casas es lo realista: casi todos son parientes de alguien y todos se ven cada día. Ni el parentesco ni la vigencia son la palanca buena:
- **El parentesco**, ya probado: baja a 84 % porque todo el castro es familia.
- **La vigencia de 14 días** no es la de un rumor suelto: es la de una riña **abierta**, y se habla de ella mientras sigue viva. Bajarla a 7 dejaría sin enterarse sobre todo a quien pasó una semana en el pasto o en cama, que es un azar que el jugador no puede leer ni buscar; y quita charlas de tema 10, que es de lo poco nuevo que trae M2b (CB5, CH4).
- **Lo imperfecto de la información no está en si te enteras, sino en cuándo y en qué sabes:** te enteras días después y por boca de alguien con su lado, y de qué lado está cada casa solo lo sabes si preguntas (P1156). Eso es lo que hay que medir.

Así que CB4 pasa a **60–95 %** (el tope dice que aún hay riñas que se te escapan) y se añade **CB4b, días desde el suceso hasta que tu persona se entera: mediana 2–7 días**, sin juzgar en esta entrega (se juzga tras la QA de Uxía). Con 1 o menos, lo que se habla entre casas funcionaría como el parte de la noche y P1151 no habría servido.

**P1239 · 10h tiene sus propias respuestas.** «¿Y vosotros de parte de quién estáis?» y «Que lo arreglen entre parientes» son de una riña entre casas de dentro; en un robo entre dos castros de fuera no casan (el lado de P851 sale del parentesco entre casas nuestras, y no hay). Para 10h:
1. «¿Y si vienen a por lo nuestro?» → réplica [→ IRIA, dos o tres]: del tipo «Por eso digo.» · «Habrá que mirar el ganado.»
2. «Allá ellos.» (por defecto).
Ninguna deja nada (la charla no escribe en nadie; vigilar el ganado es de El común, la postura). Es una noticia de fuera con una opinión, como la 3c de las muertes. Si las réplicas de Iria tardan, 10h sale con las dos respuestas y una réplica provisional de las de arriba.

**P1240 · Los raros: 10f y 10i, raros aceptados; `herencia_castro`, mirarlo.**
- **10f y 10i** salen del 54 `kLeaves`, del 69 `kWarnLeft` y del 69 `kWarned`, y medí 0 de cada uno en 40 partidas-año (§13.5): la escalera de «se va» es rara a propósito (§18.6 de ADR 0063). Se aceptan como raros. Para que no queden sin probar, **una prueba con los ganchos** (`warn_test`, `end_warning_test` o lo que use QC2) que fuerce un aviso y una marcha de otra casa y compruebe que la charla los trae, con las reglas de quién habla (10e/10f) y sin repetir la noche (CB2). CB1 los cuenta por esa prueba y no por la tanda.
- **`herencia_castro` (8g del 73 `kToCastro`) no es raro:** medí 0,17 al año por castro, así que en 20 × 6 debería haber unos 20 hechos. Que no salga ninguna vez apunta a un filtro (el respeto de 7 días con una vigencia que se acaba antes, quién puede contarlo, o que el sujeto 0 del castro no llega a `collect_facts`). Antía: el embudo de 8g en `--m2b-largo` (sucesos 73 → hechos → candidatos → dichos). Si hay sucesos y se pierden en un filtro, es un fallo; si no hay sucesos, se acepta como raro con la misma prueba de gancho.

**P1241 · Lo que no está hecho.**
- **P1163 (la comida por el color de la despensa): sí antes de la demo.** Es la contradicción que más se nota: el vecino dice «llegamos bien» y la despensa está en rojo. El color ya existe desde E1 (ADR 0076, `larder_rules`); la E2c no cambia cómo se calcula. Si Antía ve una dependencia real de la E2c (por ejemplo, que en Una vida la despensa no esté encendida), que lo diga y se hace con lo que hay.
- **La línea de `--pruebas` con el suceso de origen: antes de la QA de Uxía**, no de la demo: sin ella, la QA no puede ver de qué suceso sale cada charla de M2b.
- **`{a_zona}` de 7a: después.** P1157 ya deja los tres textos sin zona, y la queja de «sus días» se entiende igual.

**Encargo para Antía, en orden:** P1239 (en cuanto lleguen las réplicas, o con la provisional) · P1238 en `talk_criteria.cpp` · el embudo de 8g y la prueba de gancho de 10f/10i (P1240) · P1163 · la línea de `--pruebas`. Con eso, M2b entra en main; `{a_zona}`, con la M2c.

**Para Iria:** las réplicas de 10h (P1239).

**Cifras que espero (sin medir):** CB4 se queda en 85–92 % y CB4b en 3–5 días; nada más cambia.

**Pregunta para el director:** ninguna.

### 12.21 Tras la QA de M2b: las respuestas del tema 10 según quién habla y cómo está el pleito (Roi, 20-12-2026; ADR 0070; P1242–P1246; sin medir)

La M2 de Uxía (`docs/qa/qa-m2b.md`) es el mismo fallo que P1239 arregló para 10h: tres respuestas fijas para situaciones que no se parecen. Una respuesta tiene que ser algo que tu persona diría a **esa** persona sobre **ese** pleito; si no casa, el jugador deja de creerse la charla entera.

**P1242 · Se elige el juego de respuestas por un orden fijo; gana el primero que se cumple.**

| # | Caso | Respuestas (★ = por defecto) | Qué dejan |
|---|---|---|---|
| A | **Cerrado** (10b, 10c), cualquiera que hable | 10b: 1 «¿Y cómo quedó la cosa?» → réplica [→ IRIA, dos o tres: «Pagaron y en paz.» · «Se juró y ya está.»] · 2 «Mejor así.» ★. 10c: 1 «Eso no está cerrado.» → réplica [→ IRIA] · 2 «Mejor dejarlo estar.» ★ | Nada |
| B | **`con_fuera`** abierto (10a, una casa nuestra con otro castro) | 1 «¿Y qué van a hacer los de {fuera}?» → réplica [→ IRIA: «Ya veremos.» · «Si vienen, aquí estamos todos.»] · 2 «Ya se calmarán.» ★ | Nada |
| C | **Quien habla es de una de las dos casas** (abierto, de dentro) | 1 «¿Y cómo lo vais a arreglar?» → réplica [→ IRIA, con su lado: «Que pongan ellos lo que es justo.»] · 2 «Ojalá se arregle pronto.» → confianza +1 con su casa (el efecto de la vieja respuesta 2, dentro del tope) · 3 «No me meto.» ★ | +1 o nada |
| D | **Una de las dos es tu casa** y habla un tercero (abierto) | 1 «¿Y tú de parte de quién estás?» → **sabes** su lado (P1156); réplicas sin «ellos» [→ IRIA: «De ninguno; eso es cosa vuestra.» · «Con los vuestros, ya lo sabes.»] · 2 «Ya lo arreglaremos nosotros.» ★ | `sabes` o nada |
| E | **Tercero, ninguna es tu casa** (abierto, de dentro) | Las de siempre: 1 «¿Y vosotros de parte de quién estáis?» · 2 «Que lo arreglen entre parientes» · 3 «No me meto» ★ | Las de §13.5 |

Así desaparecen los cuatro casos de la QA: a una parte nunca se le pregunta el lado (C), «ellos» no incluye a tu casa (D), Burnus no puede contestar «Con ninguno» a lo que «nos toca a todos» (B) y tras un arreglo no se ofrece arreglar nada (A). 10d (a golpes) sigue el mismo orden; si su casa es parte y es de dentro, C. Si quien habla es de la otra casa del pleito de tu casa, es una charla incómoda que hoy no está diseñada: **no se elige como hablante de 10a** (que hable de ello un tercero o tu casa en 7h–7l); mirar si basta con eso en la próxima QA.

**P1243 · Una sola definición.** El caso (A–E) lo calcula una función del núcleo, la misma para ofrecer las respuestas, para la réplica y para `--pruebas` (que lo enseña en la línea del suceso de origen de P1241). Las respuestas van en `charla.json` por caso, con el generador de siempre; nada a mano.

**P1244 · CT9b, sí, y se juzga.** La misma frase (plantilla y texto) del mismo hecho dicha por **otra** persona en 14 días: objetivo **0**. Es la M3 de Antía vista desde el criterio; CT9 (misma persona, 10 días) se queda como está.

**P1245 · CB2 cuenta también las quejas de tu casa.** Se añade CB2c: textos `primera_vez` de 7h–7l sobre un hecho de **tu casa** que la noche ya contó (P1151 la deja contar todo lo de tu casa), objetivo **0**. Si sale más de 0, la charla de tu casa va sin `primera_vez` («En casa siguen con lo de…»), no se quita.

**P1246 · Métrica nueva sin juzgar: CB7, respuestas por caso.** Cuántas charlas de tema 10 caen en A–E en `--charla --m2b-largo`. Espero E y A como lo más frecuente, B ≈ 1,8/año por castro (de la tabla de §13.5) y D poco. Si D o C no salen nunca, la prueba de gancho de P1240 debe forzarlos.

**Encargo para Antía:** P1242–P1243 (con réplicas provisionales de esta tabla hasta que lleguen las de Iria), CT9b y CB2c en `talk_criteria.cpp`, CB7.
**Para Iria:** las réplicas marcadas [→ IRIA] de A–D, y si «Ya lo arreglaremos nosotros» y «Ojalá se arregle pronto» suenan a su tiempo.
**Pregunta para el director:** ninguna (detalle, provisional por 0020).

### 12.22 Tras los arreglos de la QA 4: el rumor que tarda y el 8g de las marchas (Roi, 20-12-2026; ADR 0070; P1255–P1256; provisionales, 0020 §2; sin medir)

Lo medido por Antía (rama `claude/vida-qa4-arreglos`): CB4b da mediana 1 día (cuartiles 1 y 3); de los 9 sucesos 73 «al castro» en 20 × 6 años, solo 2 son por una muerte y 7 por marchas.

**P1255 · CB4b: el rumor tarda, salvo en lo de tu casa.** Un día es el mínimo posible (el hecho se recoge del registro de ayer), así que hoy un pleito ajeno llega a tu persona tan rápido como el parte de la noche, y eso le quita sentido a P1151: enterarse por la gente tiene que sentirse como enterarse por la gente. Pero si el pleito es de tu casa, tardar no es realista: lo sabes esa misma noche.
- Hechos del tema 10 y de 7h–7l: si ninguna de las dos casas es la de tu persona, la vigencia empieza tras un retraso sorteado de **1 a 5 días** más (uniforme, flujo `TALK`, función pura de la semilla y el hecho; derivado, sin guardar), y la vigencia **se corre entera** (no se acorta: 14 días siguen siendo 14).
- Si una de las dos casas es la tuya, o el que lo cuenta salió con la partida (10h ×1,5), sin retraso.
- CB4b se mide solo con los pleitos ajenos: **mediana 2–5 días**, sin juzgar hasta la siguiente QA; aparte, la mediana de los de tu casa (espero 1). CB4 debe seguir en 60–95 % (el retraso no quita hechos, solo los corre; si baja de 60, el retraso se acorta a 1–3).
- Rechazo (b), dar 1 día por bueno: deja el rumor igual que el parte. Rechazo (c), retraso para todo: lo de tu casa no se entera uno tarde.

**P1256 · 8g: la marcha no da el 8g; se acepta raro.** El 8g es el chisme de la herencia de un muerto (P852: «el ganado de un muerto fue a una casa que no es la de siempre», con su respeto de 7 días). Una casa que se va ya tiene sus hechos (10f «se va», 10i «hablan de irse», la coletilla `con_dote`), y meter su ganado en 8g daría un chisme de luto sobre alguien vivo y repetiría lo de 10f.
- `herencia_castro` se queda solo con muertes y se acepta como raro (2 en 20 × 6), con la prueba de gancho que ya pide P1240.
- Mi cifra de 0,17 al año (§12.20) contaba marchas y muertes juntas: el embudo de Antía lo aclara y no hay fallo.
- Idea para la M2c, sin encargo ahora: si las marchas dejan ganado al castro a menudo, una coletilla de 10f («y las vacas se quedan para el castro»), no un hecho nuevo.

**Encargo para Antía:** P1255 en `life_talk.cpp` y CB4b partido (ajenos / de tu casa) en `talk_criteria.cpp`; P1256 no cambia código.

### 12.23 Dudas de los arreglos de la QA de M2b (Roi, 20-12-2026; ADR 0070, rama `claude/vida-qa-m2b-arreglos`; P1259–P1264; provisionales, 0020 §2; sin medir)

**P1259 · M1: sí, nadie de tu casa te cuenta como tema 10 un pleito de tu casa.** Lo tuyo lo sabes por la noche (P1151) y lo vives en 7h–7l; que tu madre te lo «cuente» como chisme, con «¿Y cómo lo vais a arreglar?», suena a que no vivís juntos. El caso C queda para quien habla siendo de una casa del pleito que **no** es la tuya (pleito ajeno, contado por una de las partes). Confirmado tal como está.

**P1260 · 10e y 10f pasan por A–E, sin respuestas propias.** El caso lo decide quién habla y de quién es el pleito, no el subtema; las réplicas de Iria ya son genéricas. Una sola excepción: en 10f («se va») el caso A no aplica aunque el conflicto esté cerrado, porque la marcha no es un arreglo; si el selector cae en A con un 10f, pasa al siguiente caso que se cumpla. Si la próxima QA encuentra una respuesta que no casa, se añade entonces.

**P1261 · B1: se amplía la ventana de CH3 a 10 días para la misma queja de la misma persona** (igual que CT9). Ocho días después la misma queja de la misma boca se nota como repetición; 7 era una cifra mía sin base. Objetivo de CH3 sin cambio; si con 10 salta otro caso a los 11, se acepta: ya es «sigue con lo suyo».

**P1262 · P1255: 1–3 días y CB4b de tu casa con mediana 2, se da por bueno.** Con M1 lo de tu casa te llega por 7h–7l (que tarda un día más por el registro de ayer), no por el tema 10; la noche ya te lo dijo el mismo día, así que el jugador no lo nota tarde. CB4b de tu casa pasa a objetivo ≤ 2 (sin juzgar); CB4 sigue en 60–95 %.

**P1263 · Caso C: 3–8 charlas por tanda es suficiente.** Es el caso más estrecho (una parte de un pleito ajeno que te lo cuenta a ti) y debe ser raro; lo importante es que cuando sale, case. Se mantiene la prueba de gancho de P1240 que lo fuerza. Aviso, sin juzgar, si sale 0 en una tanda de 20 × 6.

**P1264 · `arreglo_herencia`: se acepta como raro**, como `herencia_castro` (P1256): depende de una herencia disputada que además se arregle. Se mide en 40 × 6 y se cubre con su prueba de gancho; sin objetivo de frecuencia.

**Encargo para Antía:** P1260 (la excepción de 10f en el selector) y P1261 (ventana de CH3 a 10) en `life_talk.cpp`/`talk_criteria.cpp`; el aviso de P1263. El resto no cambia código.
**Pregunta para el director:** ninguna.

## 13. Umbrales de las condiciones (Roi, 18-12-2026; P785–P792)

**Estado de cada una:** **hay** (el dato existe hoy en el núcleo), **nuevo en M2** (lo crea M2 en la vida), **derivado** (falta un dato derivado pequeño en otro sistema, §12.3), **sin dato aún** (mientras tanto, la condición es siempre falsa; el validador la acepta y sus textos no salen). Cifras en `charla.json` con el nombre que va entre paréntesis.

### 13.1 Las 62 condiciones del banco (y las dos de la luna)

| Condición | Regla exacta (umbral) | Dato del núcleo | Estado |
|---|---|---|---|
| `callada` / `habladora` | habladora ≤ −0,4 / ≥ +0,4 (`umbral_habladora` 0,4): unos 30 % de la gente cada una | «habladora» (§3), flujo `TALK` | Nuevo en M2 |
| `audaz` / `timida` | audacia ≥ +0,4 / ≤ −0,4 (`umbral_audacia` 0,4): 30 % cada una | `AssemblySystem::boldness_of` (uniforme −1..+1) | Hay |
| (las cuatro de carácter) | **Filtro**, y además el texto que la cumple pesa ×3 (`peso_texto_caracter`) en el sorteo de su plantilla, para que el carácter se note | — | — |
| `en_siega` | El plan de hoy de quien habla tiene `segar_trillar` (3) en alguna franja de día **y** el mes es VII–IX (`siega_invierno` y `cosecha_mijos` de `calendario.json`) | `AgendaSystem::expected` | Hay |
| `en_siembra` | Ídem con `sembrar_escardar` (2) y mes III–VI o X–XI | `AgendaSystem::expected` | Hay |
| `tras_siembra` | Hoy está entre una fecha de siembra (haba 1-IV, mijos 20-V, invierno 25-X) y 30 días después (`dias_tras_siembra` 30, «una luna») | `FoodParams::day_sow_*` | Hay |
| `en_primavera`, `en_otono`, `otono_invierno` | Estación astronómica del día | `season_of` (`calendar.hpp`) | Hay |
| `helada_tardia` | Suceso C en el tiempo de este año agrícola | `FoodSystem::weather().has(C)` | Hay |
| `mijo_sembrado` / `panizo_sembrado` | La casa de quien habla tiene superficie > 0 de mijo / panizo | `HouseFood::area_m2` | Hay |
| `cultivo_escanda` | Cultivo del `kHarvest` = escanda | objeto del suceso 12 | Hay |
| `cosecha_buena` / `cosecha_mala` | r = kg / (hectáreas × `rendimiento_por_hectarea`) **≥ 1,05** / **≤ 0,80** (`cosecha_buena` 1,05, `cosecha_mala` 0,80). Sin sucesos del tiempo solo hay ruido (σ 0,10): sale «buena» en 3 de cada 10 cosechas limpias y «mala» casi nunca; con lluvia en la siega (×0,6–0,68) o temporal (×0,6), «mala» casi siempre | `harvested_today()` | Derivado (mientras: 1d sale sin coletilla) |
| `bellota_buena` / `bellota_mala` | Valor de `kAcornYear` **≥ 125** / **≤ 60** (`bellota_buena` 1,25, `bellota_mala` 0,60). El factor es uniforme 0,1–1,8: 32 % de años buenos, 29 % malos y 39 % normales, en los que 1j no sale | suceso 46 | Hay |
| `comida_no_llega` / `comida_va_justa` / `comida_va_bien` | S = semanas hasta la próxima siega (31-VII, `fecha_cosecha_invierno`); semanas de la casa < S / entre S y M / ≥ M, con M = máx(1,25 × S, S + `margen_escasez_semanas`) (`comida_margen` 0,25). Es **el semáforo de lo justo y el margen** de `economia.md` §3.1 (P672): cuando exista, una sola función para los dos | `HouseFood::weeks_x10` | Hay |
| `mal_de_pecho` | `health` de la persona = mal de pecho | `NeedsSystem::person` | Hay |
| `catarro_sin_mal_de_pecho` | En cama (`bedridden`) sin mal de pecho (de plantilla, P701) | `NeedsSystem` | Hay |
| `alguien_cuida` | Alguien de su casa la cuidó el último día (`PersonNeeds::cared`; un día de retraso, vale) | `NeedsSystem::person` | Hay |
| `se_saltan_comidas` | Algún miembro de la casa comió menos que la ración de la casa (`ate_pct` < `ration_pct`): perdió una comida, no solo raciona | `FoodSystem::ate_pct`, `HouseFood::ration_pct` | Hay |
| `casa_con_bellota` | Bellota de la casa ≥ 1 semana de su comida (`bellota_casa_semanas` 1) | `HouseFood::acorns`, `need_day` | Hay |
| `hay_menores_en_casa` | Algún miembro con menos de `edad_trabajo` | agenda | Hay |
| `tras_simiente_comida` | `kSeedEaten` de esa casa en los últimos 60 días (`simiente_dias` 60, como el `shortage` de la casa) | suceso 14 | Hay |
| `tu_casa_encabezas` | Tu persona es la cabeza de su casa (0030) | `AssemblySystem::head_of` | Hay |
| `criatura_vive` | El recién nacido vive al día siguiente | `People` | Hay |
| `union_con_otro_castro` | La mudanza de la unión (`kMove`, motivo unión) cruza de castro | suceso de mudanza | Hay (el 60, `kNeighbourMarriage`, no se registra aún; cuando se registre se lee también) |
| `hablas_con_la_pareja`, `tiene_pariente_en_castro`, `mayor_60`, `menor_de_un_ano`, `contagiado_adulto` | Tal como dice el banco | `People`, `kinship` | Hay |
| `causa_fondo_mayor` / `causa_fondo_menor` | Causa de fondo con 55 años o más / menos | `death_cause` | Hay |
| `causa_parto_criatura_vive` / `_muere` | Muerte en el parto y el recién nacido de ese parto vive / ha muerto cuando sale la charla | `death_cause`, `People` | Hay |
| `causa_hambre`, `causa_mal_de_pecho` | Causa de la muerte | `death_cause` | Hay |
| `causa_violencia` | Causa violencia | `death_cause::kViolence` (reservada) | **Sin dato aún** hasta que la etapa 4 mate por herida; mientras, falsa |
| `casa_habitable` / `casa_acabada` | `kHousing` 4 / 5 | suceso 20 | Hay |
| `obra_empezada` / `obra_a_medias` / `obra_casi_acabada` | Avance de la obra < 250 / 250–749 / ≥ 750 milésimas (`obra_a_medias` 250, `obra_casi` 750) | `ConstructionSystem::progress` | Hay |
| `propone_tu_persona` | La propuesta en cola es de tu persona | — | **Sin dato aún:** en Una vida las propuestas son órdenes de organizador y el modo las veta; mientras, falsa (esas dos razones no salen) |
| `zona_lena` … `zona_piedra_barro` | Tipo de la zona (o del turno) | `zone_code` | Hay |
| `tras_un_no` | Tu persona respondió «no» al motivo comida de esa casa en los últimos 30 días (`no_comida_dias` 30) | respuestas guardadas por la vida | Nuevo en M2 (hoy el motivo comida no deja respuesta) |
| `casa_sin_escasez` | `HouseFood::shortage` falso | `FoodSystem::houses` | Hay |
| `pariente_con_menos_nivel`, `no_palabra` | Nivel y código de la habilidad | `SkillsSystem` | Hay |
| `lo_vio` / `se_dice` | Grado de lo que sabe quien habla: estaba en el sitio y la franja, o es de la casa / se lo contaron | lo que sabes (§7.2) | Nuevo en M2 |
| `actividad_con_haz` | La actividad de la ayuda está en `con_haz` de `charla.json` (leña, matorral, cubierta) | agenda | Hay |
| `luna_nueva` / `luna_llena` (P695) | Días 0–2 / 14–16 del ciclo de 29,53 días | fase de la luna (§12.3) | Nuevo en M2 |

### 13.2 Umbrales de las plantillas (cuándo hay tema)

| Plantilla | Cuándo sale | Dato |
|---|---|---|
| 1a `tiempo_lluvia` | Lluvia o temporal en 2 o más franjas de día, o temporal en una (`lluvia_franjas` 2); el orballo solo no cuenta (en Galicia sería todos los días); fuera de `en_siega` | `weather_today` |
| 1b `siega_lluvia` | La misma lluvia en un día `en_siega`, o el suceso E | `weather_today`, `kWeather` |
| 1c `helada` | Helada al alba | `weather_today().frost` |
| 1i `faena` | Faltan 14 días o menos (`faena_dias` 14) para el primer día del mes de una tarea de `calendario.json` (las siembras, la siega, la cosecha de mijos) o para `fecha_bellota` o `fecha_matanza`; peso del tema × 0,3 | calendario, comida |
| 2e `hambre_persona` | Hambre de `hambre_baja_dias` (7) días o más; grave (§6) desde `hambre_media_dias` (21) | `NeedsSystem`, `comida.json` |
| 4g `obra_falta_material`, 9c `pedir_carga` | Una obra de la casa necesitaba hoy material del montón y no lo encontró | derivado (§12.3); mientras, no salen |
| 7a `turnos_zona` | «Lo que ha pasado» (67) con causa trabajo, de los conflictos de dentro (P792): la vida no cuenta turnos por su cuenta | suceso 67 |
| 7b `no_comida` | `tras_un_no`, o una casa con `kFoodShortage` 14 días o más (`escasez_sin_ayuda_dias` 14) sin `kFoodHelp` mientras otra está en `comida_va_bien` (se queja de la de más semanas) | sucesos 13, 16; `houses` |
| 7d `poco_fiesta` | `kFeast` de esa casa < 0,6 de su parte (necesidad diaria × días de la fiesta; `fiesta_parte_min` 0,6, el mismo corte que `trabajo_parte_min`). Raro: una casa solo da menos si no le queda comida | suceso 15 |
| 8d `chisme_agotamiento` | 2 `kExhaustion` de la misma persona en 14 días | suceso 26 |
| 9b `pedir_obra` | Obra de la vivienda de su casa con tarea disponible y 1 persona de la casa o ninguna en ella el día anterior (`pocos_brazos` 1) | `ConstructionSystem::today` |
| 9d `pedir_lena` | `kFirewood` de la leñera corta (`kWoodRun`) o fuego pobre de esa casa (`kWoodPoor`) | suceso 45 |

### 13.3 Temas nuevos de los conflictos de dentro y del ganado de la casa (M2b; P793–P794, frases [→ IRIA])

**Por qué:** los conflictos de dentro (3b) anotan «lo que ha pasado» aunque nadie se queje (0063 §12.1.2). Lo que nadie dice en voz alta **solo se puede saber charlando**: es justo lo que la charla debe aportar (información imperfecta) y prepara la etapa 5 (ponerse de parte, 831). Y el ganado de la casa (P692–P694, P741, P747) da noticias del otoño que hoy nadie comenta.

**Tema 7 desde «lo que ha pasado» (67).** Una plantilla por causa de dentro: 7a turnos (causa trabajo, con las frases que ya hay), **7h `ganado_en_sembrado`** (ganado en lo ajeno), **7i `lindes`**, **7j `rina_fiesta`** (injurias), **7k `herencia_reclamada`** y **7l `lena_de_mas`** (leña en lo ajeno). Condiciones nuevas **`con_queja` / `sin_queja` / `pariente_ofendida`** (`grievance_complained` y quién habla; §13.4, P850). Sin queja, solo lo trae alguien de la casa ofendida (lo cuenta en confianza: «Mi padre dice que lo dejemos estar»); con queja, también sus parientes, con sus propias frases («les», no «nos»). Vigencia 14 días. Respuestas, las de «entre casas».

**Tema 10 `pleito`, «Un pleito entre casas» (código 10, al final).** De los sucesos 52, 54, 55 y 68 de escala A (y, con los vecinos, 61 y 62). Plantillas: **10a `pleito_abierto`**, **10b `pleito_arreglado`** (arreglo, compensación, deslinde), **10c `pleito_sin_arreglo`** (se apaga, juramento, ruptura), **10d `pleito_a_golpes`** (pelea, sin detalles de heridas), **10e `casa_apartada`** (68 al empezar), **10f `casa_se_va`** (se va); y, cuando los vecinos estén en el texto (etapa 4), **10g `robo_ganado`** (62 a una casa nuestra) y **10h `robo_vecinos`** (62 con sujeto 0, noticia). Inesperado; **corta si tu casa es una de las dos**. Quién: de una de las dos casas × 2, pariente de una × 1,5. Peso 1,3; vigencia: abierto, mientras dure y 7 días; cerrado, 14. Respuestas: 1 «¿Y vosotros de parte de quién estáis?» → **sabes** de qué lado está su casa; 2 «Que lo arreglen entre parientes» → confianza +1 si su casa es parte (dentro del tope); 3 «No me meto» (por defecto) → nada. Nada de esto mueve el conflicto en M2.

**Ganado de la casa.** **1k `matanza_corta`** (75 del castro: se rehace el rebaño, se mata menos) y **1l `matanza_larga`** (76: sobran cabezas), vigencia 7 días desde el día de la selección o la matanza; coletilla de 3b **`con_dote`** (74 de salida el día de la unión: «se lleva unas cabras»; sin cifras, la especie con palabras); **8g `chisme_herencia`** (73 con `kToKin` o `kToCastro`: el ganado de un muerto fue a una casa que no es la de siempre; nunca la parte de un menor, P747).

### 13.4 Las 16 condiciones de M2b (Roi, 18-12-2026; P850–P853)

Mismo formato que §13.1. «Casa» es la casa provisional de quien habla el día de la charla (`provisional_households`); la casa de un suceso es la de su miembro anotado ese día. Todas leen el suceso fuente que la vida apuntó en su lista corta (§12.3), copiado el día del suceso: nada recorre a la población.

| Condición | Regla exacta (umbral) | Dato del núcleo | Estado |
|---|---|---|---|
| `con_queja` | El 67 tiene `grievance_complained` **y** quien habla vive en la casa ofendida (sujeto del 67) | suceso 67, `conflict_value::grievance_complained` | Hay |
| `sin_queja` | El 67 sin queja; la plantilla solo la trae alguien que vive en la casa ofendida (con otro, el par no es candidato) | ídem | Hay |
| `pariente_ofendida` | El 67 con queja y quien habla **no** vive en la casa ofendida pero es pariente de algún miembro con `kinship` ≤ 4 (suma de generaciones, como la herencia de P692) | suceso 67, `kinship` (solo los miembros de esa casa) | Hay |
| `pastor_nino` | `{pastor}` (`grievance_who` de la causa ganado) tiene menos de `pastor_nino_edad` el día del suceso | `ConflictParams::herder_child_age`, `People` | Hay |
| `con_dote` | Hay un 74 con `kOut` de esa persona el mismo día de su unión (`kUnion`) | suceso 74 | Hay |
| `con_pago` | 54 con desenlace `kCompensation` y causa que no es lindes | `conflict_value::outcome_of`, causa del 52/54 | Hay |
| `deslinde` | 54 con `kCompensation` y causa `kCauseBorders` | ídem | Hay |
| `arreglo_herencia` | 54 con `kAgreement` o `kCompensation`, causa `kCauseInheritance` **y** un 55 de escala A de ese conflicto (mueve una cabeza) | sucesos 54 y 55 | Hay |
| `se_apaga` / `juramento` / `ruptura` | 54 con `kFadeAway` / `kOath` / `kBreak` | `outcome_of` | Hay |
| `herencia_pariente` / `herencia_castro` | 73 con `kToKin` / `kToCastro` (nunca la parte de un menor, P747: el núcleo no la anota) | suceso 73, `herd_value` | Hay |
| `apartada_con_ninos` | La casa apartada (sujeto del 68 con valor 1) tiene hoy algún miembro de menos de `edad_trabajo` | suceso 68, casa provisional | Hay |
| `lado_propio` | Quien habla vive en una de las dos casas del conflicto (sujeto u objeto del 52) | suceso 52 | Hay |
| `sin_lado` | Ni `lado_propio` ni una casa con más parentesco que la otra (regla del lado, abajo) | suceso 52, `kinship` | Hay |

**El lado de la respuesta 1 del tema 10 (P851).** Si quien habla no es de ninguna de las dos casas, su casa «está con» la de las dos que tiene el parentesco más cercano con ella: para cada una, la menor suma de generaciones de `kinship` entre un adulto de la casa de quien habla y un miembro de esa casa (≤ 4). Gana la de menor suma; si empatan, o ninguna llega a 4, `sin_lado`. Se calcula una vez, al salir la réplica (unas 5 × 5 llamadas a `kinship`). `{lado}` es «los de {cabeza}» de esa casa. Es lo que se **sabe** (§7.2) y lo que leerá ponerse de parte (831) en la etapa 5.

**8g y §5.8 (P852).** 8g es la única excepción a «nunca sobre una muerte»: no sale hasta el 8.º día desde la muerte (la vigencia de 10 días cuenta desde ahí) y nunca lo cuenta nadie de la casa del muerto ni de la que recibe. Sin una palabra de cómo murió.

### 13.5 M2b lista para programar (Roi, 19-12-2026; P1149–P1163; equilibrio sin medir salvo las fuentes)

**Por qué hace falta repasarla.** M2b se diseñó el 18-12 (§13.3–§13.4) antes de la escalera de «se va» y la marcha con aviso, la 4a y la 4b, el ritmo y las veladas, las visitas, la herencia y la dote del ganado, el monte y la despensa. Tres cosas cambian el encargo:
1. **La noche de Una vida ya cuenta todos los conflictos del castro** (`person_mode.cpp`: 52, 54, 61, 68, 69, robos oídos, partidas y heridas de cualquier casa). Si se deja así, el tema 10 repite el parte, y lo que §13.3 quería (que lo que se habla entre casas solo se sepa charlando) no existe.
2. **`galsim_life_criteria --charla` juega sin vecinos ni conflictos** (las opciones por defecto), y `galsim_texto` con ellos: hoy los criterios de la charla no ven ni una fuente de M2b.
3. **Hay menos materia de la que suponía §12.6.** Medido (40 partidas-año de Una vida con vecinos, conflictos, monte y despensa, como el texto; herramienta propia, 20 semillas × 2 años):

| Fuente | Al año por castro | Lo que da |
|---|---|---|
| 67 «lo que ha pasado» dentro | 2,6 con queja (ganado 1,1, injurias 0,6, lindes 0,3, trabajo 0,2, leña 0,1, herencia 0,1); **sin queja 0,3** | 7a, 7h–7l |
| 52 / 54 de escala A | 2,6 abiertos; cerrados: se apaga 0,7, arreglo 0,75, compensación 0,5, pelea 0,17, apartar 0,1, juramento 0,07, ruptura 0,05; se va 0 | 10a–10f |
| 52 de escala B con una casa nuestra (Alto do Castro se queja) | 1,8 abiertos (ganado 0,8, lindes 0,6, injurias 0,25, leña 0,2) | 10a–10c «con los de fuera» (nuevo) |
| 62 entre vecinos (noticia) · 62 a una casa nuestra | 2,55 · 0,9 | 10h · (10g espera) |
| 57 heridas de gente nuestra (fase herida) | 1,4 | 2g (nuevo) |
| 69 aviso de irse · 68 apartar | 0 en 2 años · 0,1 | 10i (nuevo) · 10e |
| 75 del castro · 76 | 0,17 · 0 en 2 años | 1k · 1l |
| 74 dote (de 0,85 uniones) · 73 a pariente / al castro | 0,35 · **0** / 0,17 | coletilla `con_dote` · 8g |

Son **unos 12–14 hechos por castro y año**, frente a unos 300 de M2. Contando los que tu persona no oye y los de su propia casa, **M2b añade 0,02–0,03 charlas con tema al día** (+4 %; hoy 0,66). No cambia la densidad de Una vida: aporta **lo que faltaba de contenido** (la política de dentro, quién está con quién, los de fuera) y una decisión nueva (de qué lado está la casa de quien te habla). Los umbrales «hasta M2b» no se arreglan con M2b; se fijan abajo (P1160).

**1. Qué entra ahora y qué espera (P1149, P1150).** Cada plantilla entra cuando tiene sus 6 textos (P457) y no frena a las demás.

| Entra (fuente → plantilla) | Estado de las frases |
|---|---|
| 75/76 del castro → **1k**, **1l** | En el banco (revisadas) |
| 74 `kOut`/`kIn` el día de la unión → coletilla **`con_dote`** de 3b | En el banco |
| 67 causa trabajo → **7a** (cablear: la fuente `lo_que_ha_pasado` existe y nadie la crea) | En el banco; faltan 3 sin `{a_zona}` [→ IRIA] |
| 67 dentro, causas ganado, lindes, injurias, herencia, leña → **7h–7l** | En el banco |
| 73 `kToKin`/`kToCastro` → **8g** | En el banco |
| 52/54/68 de escala A → **10a–10f**; 54 `kLeaves` y 69 `kWarnLeft` → 10f | En el banco; `{por_que}` del fuego [→ IRIA]; dos frases de 10e [→ IRIA] |
| 52/54 de escala B con una casa nuestra → **10a–10c `con_fuera`** | Nuevas [→ IRIA] |
| 69 `kWarned` de otra casa → **10i `hablan_de_irse`** | Nuevas [→ IRIA] |
| 62 entre vecinos → **10h `robo_vecinos`** | Nuevas [→ IRIA] |
| 57 fase herida de gente del castro → **2g `herido`** | Nuevas [→ IRIA] |

| Espera | Por qué |
|---|---|
| **10g** (robo a una casa nuestra) | La noche (si se oyó) y el alba (si no) ya lo cuentan, y la persecución es de El común; sin decisión nueva para tu persona hasta la etapa 5 (830–834) |
| Lo de la **E2** (préstamos y deudas: chisme «les deben», queja «no devuelven», 7b con `kLoanRefused`) | Sin sucesos 90–95 en main. La E2 ya trae su petición que corta (0080, §16.6); los temas, en una M2c cuando esté medida (E-M21) |
| Lo de la **roga** (jornadas que no se devuelven, quién ayudó a quién) | Ya tiene su charla que corta y la comida en la casa ajena (P1116); los temas, con la M2c |
| Las **visitas entre casas que no lleva el jugador** (P1047 las dejaba «con M2b») | Necesitan un lugar «casa de otro» en la agenda (huella de oro, `necesidades.json`). La roga ya pone gente en casa ajena con motivo: se miran después de RGb, con su QA. **Las de otras casas a la tuya se adelantan** (§12.16, P1175–P1176): van antes de esta M2b, sin la agenda |
| El **monte** como tema (la quema, el fuego que se escapó) | El fuego ya corta el tiempo por sí; solo entra aquí su `{por_que}` en el tema 10 (el conflicto que abre). Tema propio, M2c |
| Pleitos con los de fuera por robo o venganza (B por robo, C) · parejas (C2) · ponerse de parte (831) | La noche los cuenta y son de El común; las parejas no existen; el lado sabido (P1156) ya queda guardado para la etapa 5 |

**2. Que no se repita lo que ya se cuenta (P1151, P1152).**
- **P1151, la noche cuenta lo que ve todo el castro; lo que se habla entre casas, se sabe charlando.** En Una vida la noche **sigue contando** todo lo de **su casa** (QC7 no cambia), lo **público** de cualquier casa (pelea, apartar y su vuelta, «se va»), los robos oídos a casas nuestras, las partidas y las heridas. **Deja de contar** de las demás casas, en cuanto entra la plantilla que lo dice: 52 abierto, 54 con se apaga, arreglo, compensación, juramento o ruptura, 61 mediación y 69 aviso (→ 10a–10c, 10i), y el 62 entre vecinos (→ 10h). Es lo que ya hace Iria §19.4.1 con el robo que nadie oyó. El común no cambia.
- Lo público que también es tema (10d, 10e, 10f, 2g): la charla trae la **opinión o la decisión** (ir a verlo, de qué lado están), nunca la noticia: sin textos `primera_vez`. Como ya pasa con las muertes (3c).
- **P1152, un hecho, una noticia.** El 67 con queja y el 52 que abre el mismo día son el mismo hecho: **misma clave** (el id del conflicto). La casa ofendida y sus parientes lo cuentan como 7h–7l (su voz: «nos», «les»); los demás, como 10a. Si tu persona ya lo sabe por una, la otra pesa × `mult_ya_sabido` y sin `primera_vez`. El cierre (10b, 10c) es otro hecho, con su clave. Un 67 sin queja no tiene conflicto: solo 7.
- **Veladas (P1154).** La velada del día vacío (P949) admite, de otras casas y de oídas (`velada_entrada`): 10a–10c, 10e, 10f, 10h, 10i y 8g; de su casa (P973, lo vio): 7a y 7h–7l cuando la casa ofendida es la suya (el «En casa dicen que lo dejemos estar» es justo una frase de junto al fuego). Nunca 1k, 1l ni 2g de su casa (tema 1 fuera; la herida de su casa ya corta como `cut_house`).

**3. Reglas de detalle (P1153, P1155–P1159).**

| N.º | Qué | Regla |
|---|---|---|
| P1153 | Tu persona dentro del hecho | 7h–7l **no salen** si tu persona es `{pastor}` o `{persona}` (quien lo hizo): la noche ya se lo dice en segunda persona (Iria §18.7.3). Si la casa señalada es **la suya**, sí salen, con `{los_de}` = «los de tu casa» (es una queja a la cara): cuentan como inesperadas y cortan; las respuestas, las de entre casas. Tema 10: corta si su casa es una de las dos y quien habla es de fuera de ella, salvo que ese conflicto ya cortara ese día por P806 (un hecho, un corte). El tema 10 entra en la lista de inesperados (CH4 y el segundo corte de P930, la misma definición). 10d no sale si la pelea dejó una herida mortal o una muerte: eso va por 3c con `causa_violencia` |
| P1155 | Ganado de la casa | 1k/1l: solo del 75/76 del castro (sujeto 0), vigencia 7 días desde el suceso, cualquiera de 14 años o más; tema 1, sin corte. La noche de Una vida no cuenta el ganado: es noticia nueva. `con_dote`: el hecho de la unión lleva el 74 de esa persona y ese día; una coletilla al azar de las que cumplan (`kIn` solo la de «Viene de {fuera}»). 8g: P852 tal cual. `herencia_pariente` no ha salido en 40 partidas-año: queda en el banco, dormida, como P1146 |
| P1156 | Lo que deja el tema 10 | Respuesta 1: **sabes** el lado de su casa (P851), guardado con el hecho (id del conflicto y casa) y visible en `sabes` («Los de Camalus están con los de Burnus»); es lo que leerá la 831. Respuesta 2: confianza +1 con la casa de quien habla si es parte (dentro del tope de §7.1). Respuesta 3 (por defecto): nada. Nada mueve el conflicto |
| P1157 | 7a, turnos | Del 67 de trabajo; solo lo trae quien vive en la casa ofendida, con queja o sin ella (las frases son «nosotros»). `{a_zona}`: la zona común donde más turnos dio la casa ofendida esa estación; sin ninguna, solo los textos sin `{a_zona}` (Iria) |
| P1158 | 2g, herido | Del 57 fase herida de alguien del castro que no es tu persona; vigencia mientras esté en cama y 3 días más. Tema 2: sus respuestas en tercera persona (P971), la visita de P1046 con la persona herida y grave si es pariente (§6). Ni la herida ni quién la hizo |
| P1159 | 10h y 10i | 10h: del 62 entre vecinos; vigencia 10 días; × `mult_fuera_castro` (1,5, nuevo) si quien habla salió del castro ayer u hoy (pasto, encargo, partida); no corta. 10i: del 69 avisado de otra casa; quien habla no es de esa casa (regla de 10e y 10f); vigencia hasta que el aviso acabe o 14 días; corta si su casa es la otra parte |
| P1163 | La comida en las condiciones | `comida_no_llega`, `comida_va_justa` y `comida_va_bien` leen el **color de la despensa** (ADR 0076, una sola definición) cuando está encendida; sin despensa, como ahora (§13.1 ya lo pedía). Que el vecino no diga «llegamos» con la despensa en rojo |

**4. Umbrales finales (P1160).** Con lo medido, M2b no da la materia que suponían P931, P932, P959 y P960. Los objetivos de §8.2 se escribieron antes de saber cuánto produce el castro; el director ha pedido (0078, 6a) que el tiempo corra y se pare solo lo grave. Desde M2b, sin «hasta»:

| Criterio | Hoy (40 × 2, sin conflictos) | Hasta M2b | **Final** | Motivo |
|---|---|---|---|---|
| CH2 | 2,73 temas/semana; p90 38,6 %, peor 53 % | ≥ 2,5; p90 ≤ 50 %, peor ≤ 58 % | **≥ 2,7; p90 ≤ 45 %; peor ≤ 58 %** | Con ~4,6 charlas a la semana, 4 temas no caben (P931). Que el tiempo sea la charla de fondo de una aldea es realista; lo que se vigila es el año típico |
| CH4 | 1,69 | ≥ 1,5 | **1,7–4** | M2b suma +0,1–0,2 (estimado); el 2 de §8.2 contaba reproches repetidos que se quitaron a propósito (P960) |
| CH5 | 0,77 | ≥ 0,7 | **0,75–3** | Seis cortes con contenido a la semana bastan (P929); más cortes vacíos fue lo que se quejó la QA 3 |
| CH12 | 2,15 (verano 2,75) | ≤ 2,2; ≤ 2,8 (2,81–2,9 tolerado, P1052) | **≤ 2,2 de media; ≤ 2,8 en la peor estación, sin margen** | M2b lo baja poco (−0,05 a −0,1); E2 y la roga traen peticiones que cortan y ya tienen «CH12 no empeora más de 0,1» (E-M21, RG7) |
| R2 (CT6) | 1,57 | ≥ 1,5 (P928) | **≥ 1,5** | Lo mismo: lo que falta son hechos, no líneas |

CH12b y CH12c siguen sin juzgar. Si una cifra final no se cumple tras M2b, **no se integra con otro «hasta»**: vuelve aquí con el embudo por fuente.

**5. Criterios nuevos (P1161), en `galsim_life_criteria --charla`:**

| Código | Qué mide | Objetivo |
|---|---|---|
| CB1 | Cada plantilla de M2b sale al menos una vez: 40 × 2; las raras (8g, 10b-9, 10e, 10f, 10i, `deslinde`, `juramento`, `ruptura`, `apartada_con_ninos`) en una tanda **`--m2b-largo`** de 20 × 6 años | Todas, salvo `herencia_pariente` (P1155) |
| CB2 | Repetición noche y charla: líneas de la noche sobre hechos que P1151 pasa a la charla; textos `primera_vez` sobre un hecho que la noche ya contó | 0 · 0 |
| CB3 | Quién no debe hablar: 7h–7l con tu persona como `{pastor}`/`{persona}`; 10e, 10f o 10i dichos por alguien de `{los_de2}`; 8g antes del 8.º día o por la casa del muerto o la que recibe; 10d tras una herida mortal | 0 en cada uno |
| CB4 | **Te enteras, pero no de todo:** conflictos A y B de dentro de otras casas que tu persona llega a saber (lo que sabes) antes de que acabe su vigencia | 40–80 % |
| CB5 | Quejas de dentro y pleitos (temas 7 de un 67, 10 y 2g) entre las charlas con tema | 2–8 % (§12.6 decía 6–10 %, sin medir la oferta) |
| CB6 | El lado (P1156): réplicas con `lado_propio`, con lado y `sin_lado` | Sin juzgar; que se vea si el parentesco decide |
| CB7 | Coste de la vida con `galsim_bench --fundacion --perfil --vida` | La cifra actual ± 5 ns (lee del registro de ayer, que ya recorre; el lado, 25 `kinship` por réplica) |

CT12 cubre las 16 condiciones de §13.4 con la misma lista de raras que CB1. CF y G no cambian (la charla no escribe en nadie).

**6. Frases [→ IRIA]** (al banco, §13 y donde toque; cada plantilla entra con sus 6):
1. **7a** sin `{a_zona}` (la queja es de «sus días» de la estación, no de una zona): 3 textos.
2. **`{por_que}` del fuego** (52 causa 7, P994–P999): «por el fuego que se les escapó» o lo que diga Iria.
3. **10e-3 y 10e-4** («Hasta que cambien», «Mientras no lo arreglen…»): apartar acaba **en su día** (P808, CF26), no cuando arreglan. Revisar o marcar.
4. **10a–10c `con_fuera`** (Alto do Castro u otro vecino se queja de una casa nuestra; `{fuera}` en vez de `{los_de}`): 3 por plantilla.
5. **10h `robo_vecinos`** («Dicen que los de … se llevaron ganado de los de …»): 6 y una *callada*.
6. **10i `hablan_de_irse`** (una casa habla de volver al castro viejo; quien habla no es de ella): 6.
7. **2g `herido`** (sin herida, sangre ni quién la hizo; con la persona por su nombre): 6, más una que valga para pariente.
8. **7h–7l con `{los_de}` = «los de tu casa»** (P1153): decir cuáles no se leen bien dichas a la cara y marcarlas `no_a_tu_casa`.
- **Sobran:** ninguna. `herencia_pariente` (8g-7) se queda dormida (P1155).
- **Comprobado** contra las condiciones de hoy: las 16 de §13.4 tienen dato en el núcleo; `causa_violencia` ya lo tiene (4a); `{fiesta}` sale de `feast_name`; `{sitio}` del 67; `{especie}` de `herd_value::castro_day`. 10f-1 y 10f-4 dicen «castro viejo»: solo si el destino es `old_castro()`.

**7. Encargo para Antía, en orden** (medir 40 × 2 tras los pasos 0, 3 y 6). **Antes de empezar** (P1176, §12.16): los fallos de la QA 3 y la visita que viene (P1175); el paso 0 mide el antes ya con ellos:
0. **Criterios como se juega (P1162):** `--charla` y el pase principal con vecinos, conflictos, monte y despensa encendidos (como `galsim_texto`; nunca el mando en Una vida). Medir el **antes** (CH2, CH4, CH5, CH12, R2, CH8 y el embudo) y anotarlo en ADR 0070.
1. **Datos:** en `tools/charla_desde_frases.py`, quitar `M2B` y el salto del 10 para las plantillas con 6 textos; tema 10 al final de `TOPICS` (peso 1,3, vigencia 14 días, cerrado 14; respuestas de §13.3 con sus réplicas por lado); fuentes nuevas solo al final de `kTalkSourceNames` (`pleito`, `pleito_cerrado`, `apartada`, `se_va`, `hablan_de_irse`, `robo_vecinos`, `herido`, `matanza`, `herencia_ganado`) y las 16 condiciones de §13.4 en `kTalkConditions` y su gemela del validador; parámetros `herencia_dias_respeto` 7, `mult_fuera_castro` 1,5.
2. **Núcleo** (`life_talk.cpp`, `collect_facts`, del registro de ayer): los hechos de §1 con la clave de P1152; quién habla (P1153, P1157–P1159, regla de 10e/10f, P852); P1156 (el lado en lo que sabes, sección al final del bloque de la vida solo si hay); P1163.
3. **Cortes:** tema 10 en la lista de inesperados (CH4 y P930) y el corte de P1153 sin doblar el de P806.
4. **Velada:** P1154.
5. **Texto:** el filtro de la noche de P1151 (solo para las plantillas que ya están); huecos `{los_de2}`, `{los_de_ofendida}`, `{por_que}`, `{lado}`, `{sitio}`, `{pastor}`, `{muerto}`, `{especie}`, `{ganado_dote}`; «los nuestros»/«los tuyos» (banco §0); `sabes` con el lado; `--pruebas` con el suceso de origen. Guion **`sim/tests/guiones/pleito.txt`** en Una vida (una semilla con un conflicto A de otra casa en los primeros meses: te lo cuentan, preguntas de qué lado están y lo ves en `sabes`), para la demo.
6. **Criterios:** CB1–CB7, CT12 con las raras, umbrales finales de P1160 (sin «hasta M2b» en `talk_criteria.cpp`); la tanda `--m2b-largo`.
7. ADR 0070 con las cifras; huellas de Una vida cambian a propósito, las de El común no. Las plantillas de §6 entran según lleguen las frases de Iria.

**Cifras que espero (estimación sin medir, 40 × 2 con conflictos):** charlas de M2b 0,02–0,03 al día; CB5 3–5 %; CB4 55–70 %; CH4 1,8–1,9; CH2 2,8 y p90 36–38 %; CH5 0,8; CH12 2,05–2,15 (verano 2,65–2,75). Encender los conflictos en el paso 0 ya mueve algo (los cortes de P806): por eso se mide el antes.

**Tras las frases de Iria (Roi, 19-12-2026; P1178–P1180).** Iria entregó las 35 frases (banco, revisión al final del §13: apta con cambios). Sus tres puntos:
- **P1178, 2g no sale si la herida es mortal** (`mortal()`), igual que 10d: sus frases dan por hecho que sale adelante, y la muerte va por 3c con `causa_violencia`. CB3 suma «2g de una herida mortal = 0».
- **P1179, a la cara `{casa}` es «tu casa»** (además de `{los_de}` = «los de tu casa»), como propone Iria: «Hemos ido a tu casa a quejarnos» es lo natural y nos ahorra marcar seis frases más. Solo cambian las nueve marcadas `no_a_tu_casa` (secretos y «ellos»).
- **P1180, a la cara bastan 5 textos** en los casos que se quedan en 5 (sin queja, y con queja en 7h y 7i): es una excepción a P457 como la de 2b (P701). Motivo: las quejas a la cara son raras (unos 0,4 al año por castro, una de cada seis o siete del 67), así que con 5 no se nota la repetición, y CT9 ya impide la misma frase de la misma persona en 10 días. Iria no escribe más. El validador acepta 5 en ese caso (el mínimo se cuenta sin las `no_a_tu_casa` solo para el caso a la cara).
