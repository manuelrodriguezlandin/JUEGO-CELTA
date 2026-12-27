# Calidad de 0082 · Lo que decide jugabilidad tras la QA de Uxía

_Estado: **provisional (0020 §2), Roi, 21-12-2026**, salvo la pregunta 50, que va al director. Responde a la QA de calidad de Uxía ([`docs/qa/qa-calidad-0082.md`](../qa/qa-calidad-0082.md), sobre `main` e534eaf) y se apoya en el análisis de distancias ([`referencias-distancias.md`](referencias-distancias.md), rama `claude/roi-referencias`). Las referencias son las de 0082: *Manor Lords* en la gestión y *Kingdom Come: Deliverance II* en la persona._

_Cómo leerlo:_
- Cada regla lleva su número (P1285–P1316) y va a [`provisionales.md`](../decisiones/provisionales.md). Las cifras son **sin medir** salvo que se diga; cada bloque dice con qué criterio se mide.
- **Los fallos de código puros (puntos 2, 6, 7 y 9) los arregla otra Antía.** Aquí no se deciden; solo se dice dónde algo de este documento los toca.
- Lo que es texto de época (palabras, frases, edades) lleva **[→ IRIA]**.
- La tabla de encargo para Antía está en §12, ordenada por lo que más nota el jugador.

## 0. El diagnóstico en una frase

Uxía tiene razón en lo gordo: **el núcleo es serio, pero el juego todavía no habla con una sola voz ni le pide nada al jugador.** Tres paneles dicen tres cosas de la comida, Novedades entierra lo grave bajo lo de siempre, y dos años sin tocar nada salen perfectos. Lo que propongo no añade sistemas grandes: **une medidas que ya existen, ordena lo que se cuenta y saca a la luz dos diseños ya aprobados y sin programar (metas, P439, y concordia, P435).** Lo único que cambia el rumbo es la pregunta 50 (§5.6): si el castro puede ir bien sin ti.

---

## 1. Una vida: el embarazo y el parto (punto 1)

**Objetivo y sensación.** En un juego de persona a lo *KCD2*, lo que le pasa a tu cuerpo es tuyo y se cuenta en segunda persona. Un embarazo son meses que cambian lo que puedes hacer y lo que te dice la gente; el parto es un momento con nombre, no una línea del parte. El núcleo ya lo sabe casi todo (`dias_final_embarazo` 60, `dias_puerperio` 40, `dias_crianza` 365, `puerperium`, `near_home_only`, `no_strength`): falta **enseñarlo**.

**Base:** el embarazo y el parto existen en la demografía; las restricciones de trabajo son de `un-ano-en-castrolandin.md` §3.6 (punto 6), equilibrio. El contenido sigue CLAUDE.md: el parto se entiende, no se muestra; nada gráfico. Cuándo lo sabe ella y cuándo se nota es **[→ IRIA]** (lo de abajo es propuesta mía).

- **P1285 · El embarazo se ve.** Desde que faltan **190 días** para el parto (a los tres meses, más o menos), `yo` y la ficha de la persona dicen «Esperas una criatura; será hacia {estación}». Los últimos 60 días (los de `dias_final_embarazo`, que ya quitan la fuerza y lo lejos), el cuerpo lo dice al alba de vez en cuando (una vez por semana, como mucho): «Te pesa el vientre: hoy no te piden lo de fuerza ni ir lejos». En «¿cómo estás?» (P547), la gente de su casa lo pregunta desde los 190 días; la de fuera, desde que se nota (**120 días**, propuesta). Nunca antes: «nunca sobre embarazos no anunciados» (`conversacion.md` §5). La pareja y la casa también lo ven en `gente` («espera una criatura»). **[→ IRIA]** las dos cifras y la palabra.
- **P1286 · El día del parto es suyo.** Ese día, la persona no trabaja: la agenda la deja en casa todo el día (como la cama) y con ella a una mujer de su casa o una parienta (la misma búsqueda que `mind_children` c), sin otra regla). El texto **corta** a la hora del parto y lo cuenta en segunda persona, en tres líneas sobrias y con fundido: «Por la tarde te vienen los dolores. {Madre o parienta} y las mujeres de la casa están contigo.» … «Al anochecer das a luz a {criatura}: {nombre}.» Si lleva a la pareja o a otro de la casa: «{Madre} da a luz a {criatura}: {nombre}.», también con corte. Frases **[→ IRIA]**. El parte de la noche no repite «Nace X, de Y» para la madre llevada.
- **P1287 · Parida unos días.** Los **10 primeros días** del puerperio (`dias_parida`, nuevo, equilibrio), la madre no trabaja: casa, cuidar a la criatura y descansar; la visita de P1207 sigue igual. Del día 11 al 40, lo que ya hay (cerca de casa, sin fuerza). **Moler** cuenta como trabajo de fuerza en esos 40 días (el molino de mano cansa: propuesta, **[→ IRIA]**), así que «al día siguiente muele» ya no puede salir.

  - **P1662 (26-12, provisional):** con P1637 (6, 10 o 14 días según las otras mujeres adultas de su casa), en el año 1 casi todas tienen 6 días, porque la fundación son casas de una pareja. Se queda así: es un coste de la fundación, y los 10 y 14 días llegan cuando las casas crecen. EP1 enseña, sin juzgar, el reparto de 6, 10 y 14 días en el año 1 y desde el año 3. Frase opcional al alba del día 7 (→ Iria): «No hay otra mujer en casa que te releve: te levantas.»
  - **P1771 (27-12, provisional; medido por Antía):** EP1 con 15 años da en el año 1 el 95 % de partos con 6 días, y del año 3 al 15 el 89 % con 6, el 11 % con 10 y 1 de 385 con 14. Las casas no ganan otra mujer adulta: son parejas con criaturas, y las hijas se casan y se van antes de que su madre deje de parir. P1662 esperaba otra cosa, pero **se queda así**. Es lo que dan las casas que tenemos: 6 días cabe en el 5–20 de Iria, y forzar los 10 o 14 sería inventar manos que no hay. Para quien juega, el coste se ve en Una vida (la parida se levanta pronto y la casa pierde una semana de sus brazos, no dos), y la frase del día 7 lo cuenta cuando toca. Se descarta otra vez contar a la madre o a una hermana de otra casa: ellas ya vienen el día del parto (P1286), y llevar el trabajo de otra casa dos semanas no tiene base. Los 10 y 14 días se verán cuando haya casas de más de una pareja (viudas que se quedan con un hijo casado, un yerno que entra en la casa); no se fuerza ahora. **EP1:** sigue enseñando el reparto sin juzgarlo, y su objetivo del 100 % se cuenta con los días que le tocan a cada una (6, 10 o 14), no con 10 fijos. Sin cambio de datos ni de núcleo.
- **P1288 · La criatura no «descansa».** Un menor de `dias_crianza` sale en la agenda y en `gente` como «en brazos de {madre}» cuando está con ella y «duerme» en la noche y la siesta; nunca con el nombre de una actividad de adulto. Es presentación pura (no toca la agenda).

**Métrica.** EP1 (con `galsim_life_criteria --texto`, 20 vidas de mujer de 16–35 años, 2 años): en toda vida con parto hay al menos una línea de embarazo en `yo` antes, un corte el día del parto y ninguna franja de trabajo los 10 días siguientes. Objetivo: 100 %.

**Riesgo.** Que el corte del parto se repita en cada vida de mujer joven y canse: es un corte por criatura, como mucho uno al año o dos. Lo vigila CH12.

---

## 2. Las respuestas que no casan con la frase (punto 3)

**El fallo de diseño es mío:** el banco (`conversacion-frases.md` §1) da **tres respuestas por tema**, y el tema 1 mezcla la cosecha con el tiempo y la faena. «¿Y la vuestra cómo viene?» habla de la cosecha, y sale tras «Agua otra vez». La regla «3 por tema» de `conversacion.md` §7 se queda corta.

- **P1289 · Respuestas por grupo de plantillas, no por tema.** Cada plantilla lleva un `grupo_respuesta` (si no lo lleva, el del tema, como hoy). El generador `charla_desde_frases.py` y el validador lo comprueban; siguen siendo exactamente 3 por grupo, con una por defecto. Grupos del tema 1:
  - **cosecha** (1b `siega_lluvia`, 1d, 1e, 1f `verano_seco`): las de hoy, sin cambios («¿Y la vuestra cómo viene?» y su réplica por la despensa).
  - **tiempo** (1a `tiempo_lluvia`, 1c `helada`, 1g `lluvias_largas`, 1h `temporal`): propuesta, **[→ IRIA]**: 1 «Habrá que recoger lo de fuera.» (si es tu casa o vas con quien habla, compromiso suave: nada; solo `sabe`) · 2 «Peor sería en la siega.» · 3 «Ya escampará.» (por defecto).
  - **faena** (1i): 1 «¿Necesitáis manos?» (abre el compromiso de ayuda que ya existe, P546) · 2 «Estaremos.» · 3 «Ya veremos.» (por defecto).
  - **bellota y matanza** (1j–1l): las de hoy si no chirrían; Iria las mira con este mismo criterio.
- **P1290 · Lo que no pide respuesta no la tiene.** Una plantilla puede marcarse `sin_respuesta`: se oye como línea de compañía (como la velada de P949) y no ofrece «responder». Primeros candidatos: «Agua otra vez.» (*callada*) y las de una sola palabra. No cuentan como decisión en CH8–CH12.
- **P1291 · Revisión del resto de temas con la misma regla.** Iria y yo pasamos el banco entero buscando frases cuya respuesta 1 no case; donde no case, grupo propio. Es trabajo de texto, no de núcleo.

**Métrica.** RC1 (nueva en `--charla`): de las charlas respondidas en 20 × 2 años, ninguna con una respuesta cuyo grupo no sea el de su plantilla (es una comprobación de datos: 0). Y la que Uxía midió: «¿Y la vuestra cómo viene?» tras una plantilla de tiempo, 0 (antes 28–41 al año).

---

## 3. La despensa con una sola voz (punto 4)

**Objetivo.** Es el panel central de la gestión. La ficha de una casa (con lo justo y el margen) ya es la mejor pantalla del juego, dice Uxía; el problema es que la cabecera del día mide **otra cosa** (semanas de lo guardado al consumo de hoy, `weeks_band` en `show_food`) y la barra mezcla la comida con la simiente. Base: `economia.md` §15 (P906–P913) y P1200–P1211.

- **P1292 · Una sola medida: «hasta cuándo llega», con todo lo que entra.** La cabecera deja de decir «comida para N semanas» por casa. Dice, por casa, lo mismo que la despensa y con su misma cuenta (la de `larder_rules`: lo guardado, la leche y la carne previstas, a la flecha de la casa): «llega a la siega» o «se acaba a {primeros/mediados/finales} de {mes}», agrupadas como hoy («Se acaba antes de la siega: Burnus (a mediados de mayo), Boutius (a finales de mayo) · Llegan a la siega: las demás»). Las semanas en horquilla (P39) se quedan **solo** en la asamblea y la ficha, rotuladas: «lo guardado, sin leche ni bellota: unas 8–12 semanas». Ninguna pantalla enseña dos medidas sin rotular.
- **P1293 · «Casi nada» nunca en verde.** Si lo guardado está por debajo de 10 kg y aun así la casa llega (la leche cubre lo justo), la celda no dice «casi nada · verde»: dice **«vive al día (la leche)»** con el color que toque, y «para unos 60 días» desaparece (con «casi nada» no se calcula «para cuántos días»: se dice «vive al día» o «se acaba ya»). Si no llega, «casi nada · ROJO» como hoy.
- **P1294 · La barra separa comida y simiente.** «Despensa: 2 casas en ROJO de comida · la comida se acaba a mediados de mayo; la siega, a finales de julio.» Si el rojo es de simiente: «Despensa: la comida llega a la siega · 3 casas sin simiente bastante de mijo.» Si los dos: las dos cláusulas. La cuenta de casas de cada color sale de la misma columna que se ve (así no puede decir «6 en ámbar» con 2 en la tabla: punto 4d). La leña, con su palabra: «la leñera, para 9 días».
- **P1295 · «La siega» dice cuál.** Desde el día de la siega (incluido) hasta el 31-XII, los avisos y la barra dicen «la siega del año que viene». El día de la siega no sale ningún aviso de «no llega» de una casa cuya siega aún no ha entrado ese día: los colores del día de la siega se calculan **después** de meterla.
- **P1296 · «Se acaba» es la cuenta que se ve.** La fila del castro dice la fecha de su cantidad entre su flecha, la misma que enseña; si la fecha incluye algo que no se ve (la siega del año que viene, la leche prevista), lo dice entre paréntesis. El caso 4c de Uxía (4 260 kg / 17 kg/día ≈ finales de mayo y dice «primeros de julio») lo diagnostica Antía: o falta rotular lo que suma, o es un fallo.

**Métricas.** DS1 (nueva, con `galsim_economy_criteria`): en 100 × 2 años, ningún día con una casa que la cabecera ponga en «se acaba antes de la siega» y la despensa en verde, ni al revés: 0. DS2: ninguna celda «casi nada» en verde: 0. DS3: ningún aviso de «no llega» el día de la siega para una casa cuya siega aún no entró: 0. E-M13 (avisos al año) se mira de nuevo.

**Riesgo.** Quitar las semanas de la cabecera pierde una cifra que era cómoda. Por eso se quedan en la ficha y la asamblea, rotuladas.

---

## 4. Novedades: lo grave arriba, lo de siempre agrupado (puntos 8 y 11)

**Objetivo.** Que la muerte de un niño o un robo no pasen «en una línea más» entre 25 catarros (impresión 3 de Uxía). En *Manor Lords* los avisos son pocos y llevan a la causa; aquí el parte es la pantalla de avisos.

- **P1297 · Novedades en cuatro bloques, en este orden:**
  1. **Lo grave:** muertes, heridas, violencia, robo, fuego, hambre de días, el parto o la enfermedad grave en tu casa. **Línea por línea, nunca agrupado ni recortado** (como `keep_line`, P1098).
  2. **Lo que pide que decidas:** avisos que cortan, un «no» a un encargo, una casa que pasa a rojo, una casa que habla de irse.
  3. **Lo que cambia:** nacimientos, uniones, mudanzas, obras que empiezan o acaban, subidas de oficio, la matanza (P1302).
  4. **Lo de siempre:** catarros, bellota llena, quién duerme dónde, racionan, la leña del día.
- **P1298 · La regla de agrupar.** En los bloques 3 y 4, un mismo tipo con **3 o más líneas** en un parte va en **una línea**, con cuántos y hasta 3 nombres: «Catarros: 14 esta estación, ninguno grave; en cama hoy, Vecius.» · «Ya tienen toda la bellota que caben: todas las casas (del 17-X al 16-XI).» · «Empiezan 9 cabañas (obras 1–9).» · «Racionan al 95 %: todas las casas.» (si todas igual) o «Racionan: Boutius y Medamus al 95 %, Burnus al 80 %». El «… y N más» solo recorta el bloque 4, y `parte entero` lo enseña todo.
- **P1299 · Lo fijo, solo si cambia.** Las líneas de población («Alto do Castro: 41 personas en 11 casas») salen cuando cambia algo o una vez por estación, no cada día.
- **P1300 · La noche de Una vida, solo lo que cambia** (punto 11). «Has comido bien» sale solo si ayer no fue así (o la primera noche); «Hoy pasas empapada más de 3 horas…» solo la primera noche de una racha o si te deja un catarro; «Velada: … sin novedad» no sale. En la noche, `seguir` es `dormir` (la orden que más se usa no puede quedarse en nada).
- **P1301 · Catarros (Iria, punto 8).** Iria da por creíbles 15–25 en invierno para 30–40 personas [CONSENSO]; fuera del invierno es alto, y lo dispara mojarse y contagiarse. **Entra ya** su propuesta a): **la mitad de lo que suma mojarse en las estaciones templada y cálida** (`mojado_templada` 0,6 → 0,3 y `mojado_calida` 0,3 → 0,15, `necesidades.json`). Cambia huellas y hay que medir de nuevo S1–S14 (ADR 0049): si alguno deja de cumplir, Antía lo dice y lo miramos antes de integrar. Su propuesta b) (brotes que entran de fuera con una fiesta o una visita y se contagian dentro, [RECONSTRUCCIÓN]) **queda para después**: es una regla nueva de salud, va con la siguiente vuelta de las necesidades.

**Métricas.** NV1 (nueva, con `galsim_texto` por guion, semilla 42 y 10 semillas, 2 años): líneas de Novedades en el parte de cada estación, percentil 90 ≤ 15 sin contar el bloque 1; ninguna línea del bloque 1 recortada. NV2: en Una vida, líneas de la noche de un día sin nada, ≤ 3. Catarros por estación templada o cálida, 2–8 en un castro de 30–40 (S1–S14 aparte).

---

## 5. Jugar sin hacer nada no puede salir perfecto (punto 5)

**El diagnóstico.** No es un fallo: es el diseño de §4.10.2 de `modos-de-juego.md` sin lo que lo equilibraba. Con 9 casas bien, +18 por estación, y la cuenta a mano ya lo decía. Faltan tres piezas: **metas** (P439, diseñadas y sin programar), **la concordia como cifra** (P435, ídem) y que el prestigio que llega solo tenga techo. El ganado idéntico es la reposición estacionaria de ADR 0067 (la norma 109 por defecto «mantiene»): es correcto, pero nadie lo cuenta ni te ofrece cambiarlo.

- **P1302 · La matanza se cuenta y ofrece la decisión.** El día de la selección y el de la matanza, una línea del bloque 3: «Matanza de otoño: 5 cerdos y 4 ovejas. El ganado pasa el invierno como el año pasado.» Si el castro podría criar más (comida y pasto por encima del margen), la asamblea de otoño lo propone sola como pregunta del sondeo: «Hay pasto y comida: ¿pasa más ganado el invierno?» (la 109 que ya existe; solo se pone delante). Base: ADR 0067, P741.
- **P1303 · Techo al prestigio que llega solo.** «Cada casa bien» (+2) y «reservas para el invierno» (causa 11) solo suben el prestigio **hasta 60** (`techo_pasivo`, nuevo, en `mando.json`). Por encima, solo lo que haces: propuestas que salen bien, mediar, defensa, repartos, regalos, banquetes y las metas (P1304). Así se cumple «cuidar a las casas te da libertad» (sigues teniendo para mandar 3–4 veces al año) sin que dejar correr te lleve a 100. Se mide con R9 (5–8 veces al año con buen juego) y una tanda pasiva nueva, PA2: solo `seguir`, 20 × 3 años, prestigio ≤ 60 todo el tiempo.
- **P1304 · Metas del año en El común (primera entrega de P439).**
  - **Cuándo:** el día de la fundación y en la asamblea de primavera de cada año, el juego propone **tres** metas salidas de la situación, y el jugador elige **una** (o ninguna). Plazo: hasta la asamblea de primavera siguiente, salvo las que dicen fecha. En mundo libre, P439 dice «cada pocos años»: los primeros años, cada año; luego se verá con la campaña.
  - **El catálogo** (solo lo que el núcleo ya mide; se ofrece la que no esté ya cumplida, la más urgente primero):
    - **Techo:** todas las casas bajo techo antes del 1-XI (construcción).
    - **Leña:** la leñera para 120 días o más el 1-XI (zonas).
    - **Llegar a la siega:** ninguna casa en ROJO de comida el 1-VII (despensa).
    - **Año malo:** reserva apartada para 4 semanas o más al cerrar el otoño (norma 106).
    - **Más ganado:** un 20 % más de cabezas por boca en el castro tras la matanza (norma 109).
    - **Paz:** ningún pleito de dentro abierto y ninguna casa hablando de irse al cerrar el año (conflictos).
    - **Saber:** alguien joven llega a «buena mano» en curar o en construcción (habilidades).
  - **Qué da:** cumplida, **+6 de prestigio** (cuenta como acto, por encima del techo de P1303) y una línea en la cuenta de la estación. No cumplida, nada: no es castigo (P439: perder es solo perder el castro).
  - **Qué se ve:** una línea fija en la cabecera, «Meta del año: leña para el invierno · 64 de 120 días (hasta el 1-XI)», y su línea en `asamblea`.
  - Órdenes y suceso propios (elegir meta; meta cumplida o vencida); la elección entra en la huella. Antía elige los números libres.
- **P1305 · La concordia, como lectura (primera entrega de P435).** Una palabra en la cabecera, **buena / tensa / mala**, con sus dos causas más fuertes: «Concordia: tensa (pleito entre Boutius y Burnus · Burnus pasa hambre y los de Vecius van sobrados)». Sale de lo que ya existe: confianza media de las casas, pleitos de dentro abiertos, avisos de irse, deudas vencidas y hambre desigual (una casa en rojo mientras otra está por encima de su margen). En esta entrega **no cambia nada de lo que hace la gente** (eso ya lo hacen sus piezas): solo lo junta y lo dice. Umbrales en `mando.json`, equilibrio sin medir; propuesta: buena con confianza media ≥ 50 y sin pleito ni aviso; mala con confianza < 30, o un aviso de irse, o dos pleitos.

### 5.6 Lo que sí es de rumbo: la pregunta 50

Con P1302–P1305, jugar pasivo ya no llega a 100 y el juego te enseña qué falta. Pero la pregunta de fondo sigue: **¿un castro sin jugador debe ir bien?** Hoy la gente, sola, siembra, guarda, reparte y se defiende con sentido, porque así lo pidió la visión («hacen lo que haría un ser humano de su tiempo»). Eso es realista y es nuestro mayor acierto, pero quita presión. Va al director como pregunta 50 (en `pendientes.md`).

---

## 6. Trabajo que no sirve para nada (punto 10)

**Base:** zonas y encargos (ADR 0055, 0059); el montón y la leñera ya se cuentan. La gente del castro no sacaría piedra que nadie pide durante un año: es más realista y más claro que paren solas y lo digan.

- **P1306 · Las zonas de acopio se paran solas cuando sobra.** Una zona de **piedra o barro** deja de recibir gente cuando el montón cubre lo que piden las obras en curso y aprobadas más **100 cargas** (sin obra que lo pida, a las 100). Una de **leña**, cuando la leñera da para **400 días** (un invierno y el siguiente con la leña ya seca; equilibrio, **[→ IRIA]** si secar la leña de un año para otro tiene base). Vuelven a recibirla al bajar del 80 % de esa raya. La zona **sigue marcada**: lo que cambia es que la gente no va. El parte lo dice una vez: «La peña del cerro: ya sobra piedra; la gente vuelve a lo suyo (la zona sigue marcada).» y `zonas` pone «(parada: sobra)». La bellota ya funciona así (P592).
- **P1307 · Una obra parada dice por qué.** Toda obra sin avance en **14 días** lo dice en `obras` y una vez en el parte, con su causa: falta material (cuál), falta gente (en qué están: «todos en la siega»), la estación (si una tarea no se puede hacer con helada o lluvia), la casa dijo que no, o espera otra tarea. La cabaña de Deocena (nueve meses en «mantear el barro» con todo el material) **la diagnostica Antía**: si ninguna de esas causas la explica, es un fallo.

**Métrica.** TI1 (nueva, `galsim_zone_criteria`): días-persona en zonas de piedra o leña con el montón o la leñera por encima de la raya, ≤ 5 % de los de esas zonas. TI2 (`galsim_build_criteria`): ninguna obra parada 30 días o más sin causa dicha: 0.

---

## 7. La asamblea: «a medias» y las razones (punto 12)

**Lo que confunde:** la opción b de «techo» se llama «A medias» y el resultado rebajado se llama también «a medias», y su rebaja (75 %) va hacia lo de siempre, no hacia la mitad. Base: P503, P504; `asamblea.json`.

- **P1308 · Cambian las palabras.** La opción b pasa a «**Repartir:** la mitad de los brazos a las cabañas». El resultado rebajado pasa de «SALE, PERO A MEDIAS» a **«SALE, PERO REBAJADA: {texto_rebaja} (proponías {opción})»**. Ninguna opción de `asamblea.json` puede llamarse «a medias» (lo comprueba el validador).
- **P1309 · El resultado dice por qué, en palabras.** Una línea tras el resultado: «Sale porque nadie se opone y las casas que dudan te siguen» · «Se rebaja porque las casas que dudan no la quieren entera» · «Se aplaza porque pesan más las casas que están en contra». Sin cifras (información imperfecta, 0009); la cifra del peso, solo en `--pruebas`. Sale de las mismas cuentas de P503.
- **P1310 · Una casa que duda da dos razones.** Una indecisa enseña una razón a favor y otra en contra: «Nos ayuda a llegar a la cosecha, pero somos pocos brazos.» Las razones de P504 ya existen por casa: es elegir una de cada lado. Así la razón no va contra el voto.
- **P1311 · Las normas con plazo caducan a la vista.** Una norma que dice hasta cuándo («hasta la siega») sale de NORMAS APROBADAS ese día y pasa a una línea «Acabó: ¿se raciona hasta la siega? (con la siega de 300)» durante una estación. Antía comprueba si el núcleo deja de aplicarla ese día o si solo es el texto.

---

## 8. Los oficios (punto 14)

**El diagnóstico:** no están inflados por error. El nivel 7 es, por diseño, el adulto con oficio de las cifras de la biblia (`habilidades.md` §3.1 y M8). Lo que falla es **la palabra**: llamar «experta» al nivel normal de un adulto hace que todos lo sean.

- **P1312 · La escala se dice de otra manera** (P125, provisional; **[→ IRIA]** las palabras): 0 «no sabe» · 1–2 «aprendiz» · 3–4 «se defiende» · 5–6 «buena mano» · **7 «sabe el oficio»** · **8 «de las mejores del castro»** (o «de los mejores») · 9–10 «maestra, maestro». Las cifras, solo en `--pruebas`.
- **P1313 · `oficios` enseña lo que distingue.** Por oficio, solo quien está por encima de lo normal del castro (8 o más) y quien aprende; los de 7, contados («y 12 que saben el oficio»). Las tarjetas de Una vida dicen el oficio en que **más destaca cada una frente a las otras dos**, no el mismo para las tres (punto 17).
- **P1314 · Los números entre paréntesis.** Fuera de `--pruebas`, ningún número entre paréntesis detrás de un nombre: la edad, «de 9 años»; el nivel, con su palabra. Las erratas de concordancia de Uxía (punto 14) son de Antía.

---

## 9. Unidades y precisión (punto 15)

- **P1315 · Una unidad por cosa y redondeo parejo.** Comida en kilos (nunca kcal fuera de `--pruebas`: también en `zonas`, que dirá lo que rinde una zona en kilos o en «días de comida de una casa»); piedra en cargas; trabajo en jornadas, dichas en palabras («unas 6 jornadas», no «12 medias jornadas»). Toda cifra con «unos» lleva **dos cifras significativas como mucho**, también la del castro: «unos 4 300 kg», «unos 1 700 kg».

---

## 10. Lo demás que es de diseño

- **P1316 · Edades y textos de Iria (puntos 16 y 13).**
  - **Vigías de noche:** `vigias.edad_min` de 12 a **14** en `guerra.json` (igual que `pedir_edad_min`), con su línea en el códice: de día y con el ganado, desde los 12 [RECONSTRUCCIÓN, `guerra-creencias-y-comercio.md`]; de noche y con peligro, mozos y mozas de 14 en adelante. `guarda_ganado` se queda en 12. Cambia la vigía por defecto de algunos planes: Antía mira VG1 y PL1.
  - **`quemar` fuera de su sitio** (punto 13) responde qué y cómo: «Ahora no: la quema es en febrero y marzo.» o «El monte común se quema por la asamblea de invierno: proponer quema_compartida a {sitio}.» Y la asamblea de invierno que no toca dice por qué: «Este año no os toca quemar lo común (toca el año que viene); el monte tiene 7 trozos con tojo.»
  - **Un solo nombre para Alto do Castro** en la voz del narrador; la gente puede decir «el castro viejo», pero la primera vez en una charla va con el nombre («el castro viejo, Alto do Castro»). **[→ IRIA]**.
  - **Una pena por persona** (punto 11): nadie te cuenta dos veces la misma muerte; y si el muerto se llama como tu persona, se le nombra como al resto de homónimos (el patronímico de la E2d: «Alluquius, el hijo de Andergus»). Eso último se junta con el arreglo de los ids del punto 6 (la otra Antía): misma regla.

**Lo que toca a los arreglos de la otra Antía:**
- Punto 2 (la criatura equivocada): sin cambio de diseño; el hueco `{nino}` ya pide el nombre de la criatura. Al arreglarlo, que use la misma forma de §10 para homónimos.
- Punto 6 (ids y jerga): la regla de los nombres repetidos es la de arriba; no hace falta otra.
- Punto 9 (zonas y monte): P1306 añade «(parada: sobra)» a `zonas`; que vaya sobre la versión ya arreglada.
- Punto 7 (`dia` y `semana`): sin cambio de diseño.

---

## 11. Riesgos

- **Muchos retoques pequeños a la vez cambian muchas huellas.** Por eso la tabla de §12 separa lo que es solo texto (no toca huellas) de lo que toca el núcleo.
- **Las metas pueden volverse una lista de tareas.** Tres por año y una elegida, nunca obligatorias; si en la demo cansan, se espacian.
- **La concordia puede contradecir a la asamblea** si se calcula distinto: sale de las mismas piezas, y CC1 lo vigila (en `galsim_prestige_criteria`: con concordia «buena», ninguna casa con aviso de irse: 0).
- **Ninguna cifra de aquí está medida.** Cada bloque dice su criterio.

---

## 12. Encargo para Antía (por lo que más se nota)

| # | Qué | P | Dónde | ¿Huellas? | Criterio | Coste a ojo |
|---|---|---|---|---|---|---|
| 1 | La despensa con una sola voz: cabecera con «hasta cuándo llega», «vive al día», barra con comida y simiente aparte, «la siega del año que viene», colores tras la siega, «se acaba» que cuadra | P1292–P1296 | `text_game.cpp` (`show_food`), `larder_text.cpp`, `larder_rules` | Solo texto (salvo el orden del día de la siega, si es del núcleo) | DS1–DS3 | Medio (1 semana) |
| 2 | El embarazo, el parto y la parida en Una vida | P1285–P1288 | agenda (día del parto, 10 días, moler como fuerza), `life`, texto; frases de Iria | Sí (agenda) | EP1 | Medio (1 semana) |
| 3 | Respuestas por grupo y frases sin respuesta | P1289–P1291 | `conversacion-frases.md` (Iria y yo), `charla_desde_frases.py`, validador, `load_talk` | Sí (charla.json) | RC1 | Bajo-medio |
| 4 | Novedades en cuatro bloques y agrupadas; la noche de Una vida; `seguir` de noche | P1297–P1300 | texto (parte y noche) | No | NV1, NV2 | Medio |
| 5 | Techo pasivo, metas del año, concordia como lectura, la matanza contada | P1302–P1305 | `prestige`, asamblea, texto; `mando.json` | Sí (solo con el mando) | PA2, R9, CC1 | Alto (2–3 semanas; las metas, lo grueso) |
| 6 | Zonas de acopio que paran solas; la obra parada dice por qué (y la de Deocena) | P1306–P1307 | zonas, agenda, construcción, texto | Sí | TI1, TI2, Z1–Z13 | Medio |
| 7 | La asamblea: palabras, por qué, dos razones, normas que caducan | P1308–P1311 | `asamblea.json`, validador, texto | Solo datos y texto | `galsim_assembly_criteria` sin cambios | Bajo |
| 8 | Catarros: la mitad del mojarse en templada y cálida | P1301 | `necesidades.json` | Sí | S1–S14 | Bajo (más la medida) |
| 9 | Oficios: palabras, lo que distingue, sin números entre paréntesis | P1312–P1314 | texto, `habilidades.json` (palabras) | No | M10 | Bajo |
| 10 | Unidades y redondeo | P1315 | texto | No | — | Bajo |
| 11 | Vigías de 14, `quemar` que explica, un nombre para Alto do Castro, una pena por persona | P1316 | `guerra.json`, texto, `life_talk.cpp` | Sí (vigías) | VG1, PL1 | Bajo |

Las frases marcadas **[→ IRIA]** (1, 2 y 3 de la tabla y P1312) esperan su visto bueno antes de integrarse; lo demás puede empezar ya.

---

## 13. Revisión histórica y frases de Iria (Iria, 21-12-2026)

Revisión del documento entero (P1285–P1316) y las frases que Roi deja marcadas **[→ IRIA]**. Las respuestas del tema 1 por grupo (P1289) van al banco, `conversacion-frases.md` §21, porque acabarán en `charla.json`. Lo demás (embarazo, parto, oficios y leña) va aquí: es texto de `galsim_texto` y de `habilidades.json`, no de las charlas. Sin revisar en modo revisión.

### 13.1 Veredicto

**Visto bueno, con un cambio obligatorio y cuatro recomendados.** No hay anacronismos de cultura material ni de época. Lo que falla es de habla y de certeza:

| # | Dónde | Qué falla y por qué | Gravedad | Corrección |
|---|---|---|---|---|
| 1 | P1316, tercer punto (l. 154) | «el castro viejo, Alto do Castro» en boca de la gente. Los topónimos de hoy no los dice nadie (guía de habla §4.5) y «Alto do Castro» está en la lista de **error** del validador (§3.8). | **Media: cambio obligatorio** (si no, lo para el validador) | La gente dice solo «el castro viejo». El nombre lo pone **la voz del juego**, fuera de las comillas, la primera vez que sale en una charla: `… «el castro viejo» (Alto do Castro).` o una nota en el parte. El narrador usa siempre «Alto do Castro». |
| 2 | P1312 (l. 137) | «sabe el oficio» y «maestra, maestro» aplicados a **todas** las habilidades. «Campo», «Ganado», «Molienda y cocina» o «Palabra» no son oficios: la biblia distingue la tarea doméstica de cada casa del oficio (`oficios-y-artesania.md` §10: «moler es una tarea diaria de cada casa, no un oficio»). «Maestro» suena a rango de taller, con título, y esa especialización solo es defendible, y [DEBATIDO], en el metal. | Media | Escala de §13.4, que vale para cualquier habilidad. En P1313, «y 12 que saben hacerlo». El comando puede seguir llamándose `oficios`. |
| 3 | P1289, grupo «tiempo» (l. 40) | «Ya escampará.» como respuesta por defecto también a 1c `helada`: con helada no hay nada que escampe. Y «¿Necesitáis manos?» (faena) dicho a alguien de tu propia casa pregunta por «vosotros» a los tuyos. | Baja | Respuestas de §21 del banco: «Ya pasará.» por defecto, y variante para tu casa. |
| 4 | P1288 (l. 26) | «duerme» en «la noche y **la siesta**». *Siesta* viene de la hora *sexta* del día romano (etimología de diccionario general; no la he comprobado en el DCECH) y no es una franja del núcleo. | Baja | «duerme» por la noche y, de día, «en brazos de {madre}» o «duerme» sin nombrar la franja. |
| 5 | P1301 (l. 78) | «Iria da por creíbles 15–25 en invierno para 30–40 personas [CONSENSO]». Lo que dije es que **encaja con las tasas de catarro de hoy**: el consenso es sobre las tasas actuales, no sobre el castro. | Baja | «… encaja con las tasas de catarro de hoy [CONSENSO sobre las tasas actuales; RECONSTRUCCIÓN para el castro]». |
| 6 | P1292 (l. 54) y P1304, «Año malo» (l. 96) | «semanas» en la ficha, la asamblea y una meta. En la voz del juego no es error (guía §3.8, excepciones), pero el parte ya se quitó las semanas por coherencia (la semana de siete días con nombre llega con Roma; guía, tabla del calendario). Tres pantallas con semanas y un parte sin ellas vuelven a ser dos voces. | Baja | En días: «lo guardado, sin leche ni bellota: para unos 60–80 días»; «reserva apartada para 30 días o más». Decide Roi. |
| 7 | P1308 (l. 126) | «Repartir: la mitad de los brazos a las cabañas». No es un anacronismo, pero en la asamblea «repartir» ya es la comida (las normas de reparto) y se confundirá. | Baja | «Mitad y mitad: la mitad de los brazos a las cabañas». |

**Lo que Roi me pregunta, punto por punto:**

- **Los 10 días de la madre (P1287): valen como [RECONSTRUCCIÓN].** No hay ningún dato del Noroeste antiguo sobre el parto ni sobre lo que viene después. El único texto clásico (Estrabón III 4, 17: paren y vuelven al trabajo) es el tópico de los «pueblos duros» y no sirve (`salud-medicina-y-curacion.md` §5.3; ya lo dije en P1168, banco §19.1). La analogía es la misma que la de los 40 días: un reposo con nombre tras el parto, con ayuda de las mujeres de la familia, en muchas sociedades campesinas. Dentro de él, unos primeros días sin ningún trabajo es lo esperable. Rango razonable: **7–15 días**. Que la visita siga igual, bien.
- **El embarazo visible a 190 y 120 días (P1285): valen como [RECONSTRUCCIÓN].** El dato físico: la madre nota que la criatura se mueve hacia las **18–21 semanas** de embarazo, antes si ya ha parido (en.wikipedia, «Quickening», que cita a Levene et al. 2000, *Essentials of Neonatal Medicine*: 8; leído en la página, no en el libro). Con unos 280 días de embarazo, eso cae a unos **130–155 días del parto**. Así:
  - **190 días** (unas 13 semanas) es cuando una mujer que ha dejado de sangrar dos o tres lunas lo da por seguro y lo dice en su casa. Bien.
  - **120 días** para que se note por fuera está **del lado tardío**, sobre todo en la primera criatura; prefiero que se quede así (en una primeriza se nota más tarde y la ropa de abrigo lo disimula, [RECONSTRUCCIÓN]), y así nadie de fuera habla antes de que ella lo sepa del todo.
  - La línea «la criatura se mueve» solo desde **140 días** antes del parto.
- **Moler como trabajo de fuerza (P1287): vale como [RECONSTRUCCIÓN].** La biblia ya pone moler por encima de escardar en dureza, justo por debajo de acarrear (`trabajo-tiempos-y-rendimientos.md` §10, tabla «Orden de dureza»), y el molino de vaivén se trabaja de rodillas, apretando con brazos y vientre. **Ojo (diseño, de Roi):** si moler pasa a «fuerza» para todos, también lo pierden las que están en los últimos 60 días del embarazo y cualquiera con `no_strength` (heridas, secuelas). Para las preñadas no tengo dato en ningún sentido. Si solo queréis tocar el puerperio, que la regla sea de los 40 días.
- **Las metas del año (P1304):** sin objeción. Son una herramienta del organizador, en la voz del juego; ninguna pide algo que el castro no hiciera ya. Nada de «tributo», «plan» ni «objetivo» en boca de nadie.
- **La concordia (P1305):** sin objeción. Es un cultismo latino, pero va en la cabecera, en la voz del juego (guía §3.8, excepciones). Nunca en boca de la gente: allí, «hay mal ambiente», «andan a malas».
- **«Repartir» en la asamblea (P1308):** ver fila 7.
- **Las palabras de los oficios (P1312):** ver fila 2 y §13.4.
- **El resto:** P1302 (la matanza contada, la 109 delante), P1306 (el acopio que para; la piedra y la leña, §13.5), P1307, P1309–P1311 y P1315 (kilos, cargas y jornadas en la voz del juego), sin objeción. P1316: los vigías de 14 son lo que pedí; «quemar» con «la quema es en febrero y marzo» vale en la voz del juego como regla de la partida, pero el mes de quemar no tiene fuente, así que en el códice va como [RECONSTRUCCIÓN] (ya lo dice `monte.json`).

### 13.2 El embarazo (P1285)

Voz del juego salvo donde se dice quién habla. Huecos: `{estacion_parto}` (la estación en que caerá el parto, con artículo: «la primavera», «el verano», «el otoño», «el invierno»), `{madre}`, `{persona}`. Nada sobre cómo se concibió ni sobre el cuerpo más allá de lo que se ve: **nunca antes de los 190 días** y **nunca de un embarazo no anunciado** (`conversacion.md` §5). Si ese día también está enferma o rendida, sale la pregunta de la enfermedad, no esta.

### `embarazo_yo` · en `yo` y en la ficha, desde 190 días antes del parto (orden fijo: 1 en `yo`, 2 en la ficha de otra)
1. «Esperas una criatura; será hacia {estacion_parto}.»
2. «Espera una criatura; será hacia {estacion_parto}.»

### `embarazo_gente` · en `gente`, para su casa y su pareja desde los 190 días y para todos desde los 120 (orden fijo)
1. «espera una criatura»
2. «espera una criatura; le falta poco» (*en los últimos 60 días*)

### `embarazo_alba` · los últimos 60 días, al alba, una vez cada siete días como mucho (se sortea)
1. «Te pesa el vientre. Hoy, nada de fuerza ni lejos de casa.»
2. «Te cuesta levantarte: la criatura ya pesa. En casa no te dejan cargar ni alejarte.»
3. «La criatura se mueve mucho esta mañana. Hoy, cerca de casa y sin cargar.»
4. «Te duelen los riñones al levantarte. Lo de hoy, cerca de casa y sin fuerza.»

### `como_esta_embarazo_casa` · «¿Cómo estás?» de alguien de su casa, desde los 190 días (se sortea)
1. «¿Cómo te encuentras? Si te cansas, siéntate un rato.»
2. «¿Cómo vas? Si hay que cargar algo, dímelo.»
3. «¿Te mueve mucho la criatura?» (*solo en los últimos 140 días*)
4. «¿Cómo vas? Ya te queda menos.» (*solo en los últimos 60 días*)
5. «¿Cómo te encuentras hoy?» (*callada*)

### `como_esta_embarazo_fuera` · «¿Cómo estás?» de alguien de otra casa, desde los 120 días (se sortea)
1. «Ya se te nota. ¿Cómo lo llevas?»
2. «¿Cómo lo llevas? Que todo vaya bien.»
3. «¿Cómo estás? Cuídate, que ya te queda poco.» (*solo en los últimos 60 días*)

### 13.3 El parto (P1286)

Tres líneas: la de los dolores, el fundido y la del nacimiento. Segunda persona si es tu persona quien pare. **El parto no se muestra** (CLAUDE.md, «contenido»): ni sangre, ni gritos, ni el cuerpo; solo quién está y lo que nace. Huecos: `{quien}` (la mujer que la agenda deja con ella, con la regla de P1172: parentesco con tu persona, «tu madre», o el nombre y «la de tu casa»: «Albura, la de tu casa»), `{criatura}` («un niño», «una niña»), `{nombre}`, `{lo|la}` (de la criatura), `{madre}`.

Marcas: que asistan las mujeres de la casa o de la familia es **[RECONSTRUCCIÓN]** por analogía etnográfica general (no hay ningún dato del Hierro del Noroeste). Que la criatura tenga nombre el mismo día es **convención del núcleo**: no sabemos cuándo se ponía nombre en un castro. Por eso «Se llamará», sin decir quién lo elige.

### `parto_propio` · tu persona pare (orden fijo por línea: 1–2 la primera, 3 el fundido, 4–6 la última, sorteada)
1. «Te vienen los dolores. {quien} y las mujeres de la casa se quedan contigo.»
2. «Te vienen los dolores. {quien} se queda contigo.» (*si no hay otra mujer adulta en la casa*)
3. «…»
4. «Das a luz a {criatura}. Se llamará {nombre}.»
5. «Ha sido largo, pero ya tienes a {criatura} contigo: {nombre}.»
6. «{quien} te {lo|la} pone en brazos: {criatura}. Se llamará {nombre}.»

### `parto_casa` · pare alguien de su casa y tu persona no es ella (orden fijo: 1 o 2, luego 3 y 4)
1. «{madre} se pone de parto. Las mujeres de la casa se quedan con ella.»
2. «{madre} se pone de parto. Te quedas con ella, con las demás mujeres de la casa.» (*solo si la agenda pone a tu persona con ella*)
3. «…»
4. «{madre} da a luz a {criatura}. Se llamará {nombre}.»

### `parto_triste` · el mismo día muere la criatura o la madre (orden fijo; sustituye a la última línea; después, las líneas de muerte que ya existen, `muerte_criatura_propia` y el relevo de una vida)
1. «Das a luz a {criatura}, pero no vive.» (*tu persona pare y muere la criatura*)
2. «{madre} da a luz a {criatura}, pero no vive.» (*otra de tu casa*)
3. «El parto se complica. {madre} no sale de él.» (*muere la madre*)
4. «El parto se complica. No sales de él.» (*muere tu persona; la vida acaba aquí y sigue el relevo*)

**Para Antía:** si el núcleo no registra la muerte de la criatura o de la madre el mismo día del parto, `parto_triste` no sale nunca y sobra. Si lo hace, ninguna línea dice la causa: el núcleo no la sabe (la causa contada de un niño, `causas_muerte.json`, es para el parte de otro día).

### 13.6 El día del parto (Iria, 22-12, veto a A4 de la segunda QA)

Que la asistan las mujeres de la casa y que la madre no trabaje es [RECONSTRUCCIÓN] por analogía etnográfica (cita concreta [SIN VERIFICAR]). El parto no se muestra, pero ese día no suena a un día cualquiera.

**Regla del día**
- **Cuerpo.** Ese día, «cómo estás» y la noche nunca dicen «descansada»: el día del parto dice «agotada» y los 3 días siguientes, «dolorida». «Has comido al salir» no sale durante los 10 días de parida, porque no sale de casa.
- **Comida.** Come en casa: «Te traen de comer.»
- **Quién está.** {quien} está en la lista en todas las franjas, desde los dolores hasta la noche. El padre no puede estar en casa y a la vez «(Pastorear)»: o está fuera y no sale en la lista, o vuelve a casa por la tarde o en la velada y sale sin actividad.
- **La noche** nombra el parto, no «descansar ×3».

**Frases**
- `parto_propio_estado` («cómo estás» y la noche; la 1 el día del parto, la 2 del día 1 al 3):
  1. «Agotada, tras el parto.»
  2. «Dolorida; aún te cuesta levantarte.»
- `parto_comida`:
  1. «Te traen de comer.»
- `parto_noche` (sustituye a «Hoy has hecho»):
  1. «Hoy has dado a luz a {nombre}.»
  2. «{quien} se queda contigo esta noche.» (si no se va)
- `parto_padre` (la primera línea del padre ese día; orden fijo, la 1 o la 2):
  1. «{padre} vuelve y {lo|la} mira un buen rato, sin decir nada.»
  2. «{padre} vuelve a casa y pregunta por ti antes que por {nombre}.»
- Con `parto_casa` (pare otra de la casa): lo mismo en tercera persona, «Hoy {madre} ha dado a luz a {nombre}.»

**Lo que calla**
- El día del parto y los 3 siguientes, la gente de su casa no dice charlas de compañía triviales: la canción, el tiempo, los chismes de oficio, los chistes ni la velada «sin novedad». Solo caben los cuidados, la criatura, las gracias y las visitas de P1207.
- Del día 4 al 10 de parida, ninguna charla le pide trabajo ni ayuda (las de `ayuda_actividades`).
- Si muere la criatura o la madre (`parto_triste`), nada trivial durante 7 días, como con `child_death_kin`.
- Los días (3, 7, 10) son de equilibrio (Roi); Iria solo veta que salga lo trivial.

**Programado (Antía, 22-12-2026, rama `claude/economia-e2d4`):** el cuerpo (`birth_body_words`: «agotada, tras el parto» desde los dolores, «dolorida; aún te cuesta levantarte» los días 1–3, en «Cómo estás» y en la noche), «Te traen de comer» en lugar de «Has comido al salir» los días de parida, quien la acompaña en la lista por la tarde y en la velada (`AgendaSystem::house_at`: está en casa de la madre), el padre sin tarea en la lista y `parto_padre` (tras el nacimiento si está en casa, o en la velada si vuelve), la noche con `parto_noche` (y «Hoy {madre} ha dado a luz a {nombre}.» con `parto_casa`), y lo que calla en el núcleo (`LifeSystem::draw_approaches`): del día del parto de una mujer de su casa a los 3 siguientes (7 si la criatura no vive) solo charlas de los temas 2 y 3, las gracias y las visitas, sin líneas de compañía ni la noticia de la velada; a la madre, en sus `dias_parida`, ni ayuda ni charlas de la obra ni pequeños encargos. La tarde y la velada no dicen «sin novedad» esos días. Prueba «se ve en pantalla»: `texto_se_ve_parto` (`guiones/se_ve/parto.txt` y `.esperado`; semilla 42, Reburra, el 2-I-299).

### 13.4 Las palabras de los oficios (P1312)

Una escala que vale para cualquier habilidad, sin «oficio» ni «maestro». En femenino o masculino según la persona; fuera de `--pruebas`, sin cifras.

### `nivel_habilidad` · de 0 a 10 (orden fijo: 0, 1–2, 3–4, 5–6, 7, 8, 9–10)
1. «no sabe»
2. «empieza»
3. «se defiende»
4. «se va soltando»
5. «sabe hacerlo»
6. «de las mejores del castro» · «de los mejores del castro»
7. «como pocas se han visto» · «como pocos se han visto»

Para **Palabra**, el 7 es «sabe hablar» y el 5–6, «se va soltando» igual. En `oficios`: «y 12 que saben hacerlo». En las tarjetas de Una vida (P1313), mejor la palabra de la habilidad que la del oficio: «sabe hacerlo en el campo», «de las mejores del castro curando». Por qué no «aprendiz» ni «maestra»: los dos son nombres de un rango de taller (aprendiz, oficial, maestro) que la biblia no da para casi ningún trabajo del castro (fila 2 de §13.1). «Buena mano» sobra: se leía como más que «sabe el oficio» y ese era el fallo.

### 13.5 ¿Seca la leña de un año para otro? (P1306)

**Sí, y es lo normal. La raya de 400 días tiene base como [RECONSTRUCCIÓN].**
- **[CONSENSO] sobre el dato físico:** la madera recién cortada lleva mucha agua y arde mal; se quema seca, con un 20 % de humedad o menos, y la que cae sola y aún no se pudre ya viene medio seca (en.wikipedia, «Firewood», leído hoy; la cifra de que la verde pesa un 70–100 % más va allí con «cita requerida»). Ya estaba en la biblia: «la leña se recoge seca o se deja secar» (`trabajo-tiempos-y-rendimientos.md` §5.1).
- **[SIN VERIFICAR]** Cuánto tarda en secar el roble partido en un clima tan húmedo como el del Umia: del orden de un año, según el saber general de hoy; no tengo una fuente leída.
- **[RECONSTRUCCIÓN]:** cortar en un invierno lo que se quema en el siguiente, y guardarlo bajo cubierto o apilado al aire junto a la casa, es la forma lógica de tener leña seca en Galicia. Una leñera con un invierno de reserva es lo que haría una casa prudente.
- **Riesgos para Roi:** 400 días de leña son varias toneladas por casa (la cuenta de §5.1 da 4–7 t al año). Es un montón grande junto a una cabaña: si un día se ve, que se vea. Y la leña al descubierto más de un par de años se pudre: si se acumula mucho por encima de la raya, que no cuente entera (equilibrio, sin fuente).

## 14. Lo que se aplica tras la revisión de Iria (Breogán, 21-12-2026)

Como productor, acepto todos los cambios de Iria (§13.1). Son de detalle y entran como provisionales con su número P:
- **P1316 (obligatorio):** la gente dice «el castro viejo». «Alto do Castro» solo lo dice la voz del juego, fuera de las comillas.
- **P1312:** la escala de §13.4 en lugar de «sabe el oficio» y «maestra».
- **P1289:**
  - con helada, «Ya pasará» en lugar de «Ya escampará»;
  - a alguien de su propia casa, la variante de Iria en lugar de «¿Necesitáis manos?».
- **P1288:** fuera «la siesta».
- **P1301:** la tasa del castro va como [RECONSTRUCCIÓN].
- **P1292 y P1304:** se cuenta en días, como el parte.
- **P1308:** «Mitad y mitad» en lugar de «Repartir».
- **Moler como trabajo de fuerza (P1287):** se mantiene para todos. Lo que avisa Iria es aceptado: en los últimos 60 días del embarazo, o con heridas o secuelas, no se muele, y muele otra persona de la casa. Si al medirlo una casa se queda sin quien muela, se vuelve a mirar.
- **La línea «la criatura se mueve»** sale solo desde 140 días antes del parto.
- **P1291 (el resto del banco por grupos)** queda para la siguiente tanda de Iria y Roi.
- **El parto sin nadie de su casa (Iria, 22-12; veto a «Te vienen los dolores.» sola):** si nadie de su casa puede quedarse, viene la parienta adulta más cercana de otra casa del castro y, si no la hay, una vecina (la mujer adulta de la casa más próxima). [RECONSTRUCCIÓN] por analogía etnográfica; cita concreta [SIN VERIFICAR] para el códice. Frase: «Te vienen los dolores. Avisan a {quien}, que viene y se queda contigo.»

## 15. Cómo queda programado (Antía, tercera tanda, rama `claude/calidad-0082c`)

Lo que Antía decidió al programar, para que Breogán lo registre como provisional (0020) y Roi lo cambie si no le cuadra.

**RC1 (P1289–P1290).**
- Los grupos van en `charla.json`, dentro del tema: `"grupos"` (cada uno con sus tres respuestas y una por defecto) y, en la plantilla, `"grupo_respuesta"`. Sin grupo, las respuestas del tema, como antes (grupo «cosecha»: 1b, 1d, 1e, 1f).
- Una respuesta puede llevar `"cerrada_si"`: no se ofrece mientras se cumple la condición. «Peor sería en la siega.» lleva `en_siega`.
- `"sin_respuesta"` va en el texto, no en la plantilla: «Agua otra vez.» es un texto de 1a. Esas líneas se oyen al pasar («Al pasar, X te dice: «…»»), no cortan, no ofrecen respuesta y no cuentan en CH8 ni en CH12. La velada del día vacío (P949) no las elige.
- **Pregunta para Roi:** «¿Necesitáis manos?» (faena) no abre compromiso. La ayuda de P546 es una petición en el momento, de quien trabaja con ella; no hay un compromiso de «ayudar en la faena» dentro de 14 días que se pueda reutilizar. Hoy solo cuenta como «sabe». Si quieres un compromiso de verdad, hay que diseñarlo (¿qué día?, ¿qué tarea?).

**NV1 (P1297–P1298).**
- Bloque 1: todo lo que antes no se recortaba (la guerra, las muertes del castro), el mal de pecho y el fuego que se escapa. Bloque 2: los avisos de la despensa, los pleitos y quejas que tocan a una casa del castro, el «no» a un encargo o a una obra, las órdenes rechazadas, el ganado que se mata con hambre. Bloque 3: nacimientos, uniones, mudanzas, obras, cosechas, fiestas, préstamos, la matanza (P1302) y lo que pasa entre otros castros. Bloque 4: catarros, racionar, dónde duerme cada casa, bellota llena, agotamiento, la leña, el tiempo y el monte.
- Se juntan (3 o más en un parte, bloques 3 y 4): nacimientos, muertes de otros castros, parejas, mudanzas, obras que empiezan, dónde duermen (por sitio), catarros, agotados, racionan, bellota llena, ayuda con comida, simiente comida, fiesta sin gastar, robos entre otros, sembrar menos y préstamos. Las frases juntadas son del narrador y siguen los ejemplos de Roi: **[→ IRIA]** que las mire.
- Los avisos de la despensa del mismo día y del mismo tipo van en una línea aunque sean del bloque 2 («A las casas de A y B no les llega la comida hasta la siega»): es la misma frase repetida.
- «… y N más» corta solo el bloque 4, cuando las líneas que no son del bloque 1 llegan a **15** (antes, 40 líneas de lo que fuera).
- Cada línea lleva su sujeto en `galsim_line.who` (persona, o casa con `GALSIM_LINE_HOUSE`), y su bloque en los bits 8–11 de `flags`. Es compatible: el campo era `reserved` y la versión de la interfaz no sube.

**NV2 (P1300, la noche).** «Has comido bien» sale solo si ayer no fue así; «Hoy pasas empapada…», solo el primer día de una racha; la velada sin nada no se resume («Velada: …, sin novedad.» ya no sale; si dejó una tarea o le hablaron, sí, sin «sin novedad»).

**P1300 (`seguir` de noche).** En Una vida, `seguir` de noche hace lo mismo que `dormir`. Los siete guiones de Una vida mandaban 546 `seguir` de noche que no hacían nada («Ya es de noche…»): se han quitado (la partida es la misma y las huellas no cambian).

**P1325 (R9a).** Programado tal cual: el jugador que cuida gasta 10 (con el gancho de prueba del prestigio) cada día que amanece con prestigio ≥ 60, y R9a cuenta esos mandatos por año, años 2–5 de 20 semillas. **Da 3,3 al año: no cumple 5–8.** No es ruido: lo de las casas entra en los cierres de estación (4 al año) y el techo recorta lo que pasa de 60, así que gastando 10 al llegar al techo no caben más de 4 al año. Para Roi: o se mide gastando lo que entraría en el cierre (bajar a 60 − lo que da una estación), o R9a pasa a 3–4, o el techo deja pasar lo que se gasta ese día.

**P1326 (plan y papel).** Sin `--pruebas`, `plan` no enseña Puerta, Guarda del ganado ni Refugio, `papel` no los ofrece y no los acepta; con `--pruebas` salen con «(sin efecto aún)». La línea «Hoy solo cuentan…» queda solo en `--pruebas` (sin esas filas no hace falta).

**Detalles (quinta parte).**
- El punto doble de `asamblea` («300 a. C..») ya estaba arreglado en `main`.
- Las palabras de los oficios son la escala de Iria (§13.4): «no sabe», «empieza», «se defiende», «se va soltando», «sabe hacerlo» (Palabra: «sabe hablar»), «de las mejores / de los mejores del castro», «como pocas / como pocos se han visto». Lo que distingue y las cifras fuera de `--pruebas` (P1313, P1314) quedan para otra tanda.
- La opción b de «¿Techo o campo primero?» es «Mitad y mitad: la mitad de los brazos a las cabañas» (P1308); el validador rechaza una opción que se llame «a medias». El resultado rebajado sigue diciendo «a medias» (la segunda mitad de P1308, sin tocar).
- «El castro viejo» (P1316): la gente ya no decía «Alto do Castro». La primera vez que una charla dice «el castro viejo», la voz del juego lo nombra fuera de las comillas: «…el castro viejo…» (Alto do Castro). «La primera vez» es el día en que se enseña por primera vez; va en la partida guardada (sobre del texto, versión 4).
- `como_esta_embarazo_dias` sigue en 14 (provisional; sin cifra en el diseño).
- **El parto sin nadie de su casa (veto de Iria).** Si no hay mujer adulta de su casa, ni su madre ni una hermana mayor, la agenda pone a «cuidar» en casa, la tarde del parto, a la parienta adulta más cercana de otra casa del castro (parentesco de hasta 4 generaciones en total, la más cercana primero, libre por la tarde antes que ocupada, la mayor) y, si no la hay, a una vecina: una mujer adulta de otra casa, libre por la tarde antes, la mayor. **El núcleo aún no sabe qué casa está más cerca** (no hay plano de las casas): «la casa más próxima» llegará con sus sitios. Frase: «Te vienen los dolores. Avisan a {quien}, que viene y se queda contigo.». En 40 partidas × 3 años (semillas 1–40), de 220 partos, a 211 los acompaña una mujer de otra casa (antes, casi siempre nadie: las casas jóvenes no tienen otra mujer adulta) y 1 queda sin nadie (no hay ninguna mujer adulta libre en el castro). Como antes con la madre de otra casa, «cuidar» la pone en su propia casa: en Unreal se verá en la suya, no junto a la madre (pendiente de @Xoán).
- **Cobertura:** «hablaste con ellos» tiene escenario: semilla 18, primera tarjeta; en el primer robo que encabeza, `perseguir ya` y `encuentro hablar`: los alcanzan y hablan con ellos (prueba de `test_text_lead.cpp`; la semilla 30 dejó de valer al juntar la E3a del trueque).

## 16. Tanda e: lo que la segunda QA encontró sin programar (Roi, 22-12-2026)

_Responde a la segunda QA de Uxía ([`qa-calidad-0082-2.md`](../qa/qa-calidad-0082-2.md), sobre f401224): A2, B5, B6 y las provisionales de calidad que aún no se ven (P1304–P1307, P1309–P1311, P1313–P1315). Las decisiones nuevas son provisionales (0020 §2), de P1346 a P1356. **Nada de este apartado está medido**; cada fila dice con qué se mide. Lo de rumbo sigue siendo solo la pregunta 50 (§5.6), y aquí digo cómo la toca A2._

### 16.1 La regla que faltaba: «se ve en pantalla» (idea de Uxía)

La QA lo dice claro: hay decisiones que constan como hechas y no se ven al jugar (los vigías de 14 es el caso más grave). Un criterio numérico no basta si nadie mira la pantalla.

- **P1346 · Toda P de calidad se cierra con su prueba «se ve».** Cada fila de la tabla de §16.6 lleva un criterio **SV** con semilla, guion o pasos y lo que **debe** salir (o **no debe** salir) en la pantalla del texto. Antía lo pone como prueba de ctest que juega el guion por `galsim_texto` y busca la frase. La forma técnica es suya; propongo un guion por P en `sim/tests/guiones/se_ve/`, con líneas `# espera: …` y `# no-espera: …`. Una P de calidad no se marca «hecha» en ESTADO ni en la oficina sin su SV en verde. La A1 (los vigías) entra también con su SV: «Vigías:» del `plan` del 13-IV-300 (semilla 42) sin nadie menor de 14.

### 16.2 A2 · El común pasivo

**El diagnóstico.** Las tres cosas que Uxía ve (la confianza llega sola a «Te siguen», la comida se multiplica por cinco y «8 casas bien: 0» no dice nada) tienen la misma raíz: **todo lo que sube, sube igual juegues o no.** La confianza crece por «casa bien» (+1 por estación, `confianza_casa_bien`, P650), que no depende de ti. Lo mismo pasaba con el prestigio antes de P1303. Y hoy no hay otra vía programada para ganar confianza en El común: `confianza_acierto` está en los datos, pero no se aplica.

**¿Es un fallo que la confianza suba sola?** **Es un fallo de equilibrio, no de realismo.** Que una casa a la que le va bien se fíe más de quien guía es creíble; que llegue a seguirte sin que hayas hecho nada, no. Además deja el rango sin decisión: «Te siguen» llega igual al jugador que cuida que al que se va a dormir (R9d se midió así, P656). La solución es la misma que con el prestigio:

- **P1347 · El cero se explica.** Cuando lo que llega solo está en su techo, la cuenta de la estación dice «8 casas bien: nada más (lo que llega solo ya está en su techo, 60; para subir, lo que hagas tú)», igual que ya se dice con 100. La fuga de las reservas por encima de 60 la arregla Antía, y la regla es la de P1303 tal cual: **todo lo pasivo** (casas bien y reservas) para en 60.
- **P1348 · Techo pasivo de la confianza.** «Casa bien» sube la confianza de una casa solo **hasta 60** (`techo_pasivo_confianza`, nuevo, en `mando.json`, rango 50–64), contando la confianza que ve la asamblea (la propia más el desplazamiento del prestigio). Por debajo de «Te siguen» (65): **dejar correr te lleva a «Te escuchan» y ahí te quedas.** «Casa mal» sigue bajando sin techo. Lo que sube por encima de 60: las metas cumplidas (P1349), perdonar (`kForgiveThanks`) y lo que se añada después (mediar, acertar con una propuesta). **Va con las metas o después, nunca antes:** sin metas, el techo dejaría «Te siguen» fuera del alcance de todos.
- **P1349 · Las metas del año, concretas** (P1304, con estos añadidos):
  - **Qué se ofrece.** En la asamblea de primavera (y el día después de la fundación) se ofrecen tres metas del catálogo de P1304, por este orden de prioridad: techo, llegar a la siega, leña, paz, año malo, más ganado y saber. Se salta la que ya se cumple hoy y **la que el castro cumplió solo el año pasado sin que eligieras esa meta** (con los datos de la QA, la leña: 326 días sin hacer nada). Así nunca se te regala una meta. Hace falta un bit por meta y año, que va en el bloque del prestigio.
  - **Las barras**, en `mando.json` con su rango (equilibrio sin fuente): techo a 1-XI; leña de 120 días a 1-XI; ninguna casa en rojo de comida a 1-VII; reserva de 4 semanas al cerrar el otoño; +20 % de cabezas por boca tras la matanza; ningún pleito de dentro ni aviso de irse al cerrar el año; alguien de 14 a 25 años llega a «se va soltando» (5) en curar o construir.
  - **Qué da.** +6 de prestigio y **+2 de confianza a cada casa**, los dos por encima de sus techos pasivos. Esto es lo que lleva al jugador que cuida a «Te siguen» entre el 3.º y el 5.º año (55 de media al fundar, 60 hacia el año y medio, +2 por meta), que es lo que pedía R9d.
  - **Qué se ve.** La línea fija en la cabecera («Meta del año: leña para el invierno · 64 de 120 días, hasta el 1-XI»), la pregunta de la asamblea de primavera con las tres y «ninguna», y una línea en el bloque 3 al cumplirla o al vencer.
- **P1350 · La concordia, concreta** (P1305). Una cuenta de puntos con los datos de cada día: cada pleito de dentro abierto suma 2; cada aviso de irse, 3; cada deuda vencida, 1; el hambre desigual (una casa en rojo mientras otra está por encima de su margen), 2; la confianza media por debajo de 40, 2, y por debajo de 30, 3. Con **0–1 puntos es buena, con 2–3 tensa y con 4 o más mala**; las dos causas que más suman van entre paréntesis. Los umbrales van en `mando.json`. Se ve en la cabecera, en `asamblea` y en una línea del bloque 2 cuando empeora (no cuando mejora). En esta entrega no cambia la conducta de nadie.
- **P1351 · La comida que crece se queda como está, pero se vuelve decisión.** Que un castro con años buenos acumule es lo esperable: las casas siembran de más a propósito como seguro (el «excedente normal» de la agricultura de subsistencia; la base, **[→ IRIA]** para el códice). Las pérdidas del almacén (12 % al año, `perdidas_almacen_anio`) siguen sin fuente; Iria las mira cuando pueda. No toco ninguna regla. Lo que falta es que la abundancia **pida algo**: la asamblea de otoño ofrece criar más (P1302), está la meta «más ganado» y, después, el trueque (E3b) y los banquetes. Métrica **CO1**, que se enseña sin juzgar: los kilos por boca del castro en el 5.º año, en 20 partidas pasivas y en 20 con el jugador de R9a.

**Cómo toca a la pregunta 50.** Estas reglas no la contestan: la preparan. Si el director elige 50a (★, el castro sobrevive solo y tu papel es llevarlo más lejos), P1347–P1351 son justo lo que hace verdad «más lejos»: sin ti, «Te escuchan», 60 de prestigio y comida guardada; contigo, metas, «Te siguen» y mando. Si elige 50b o 50c, los techos se revisan con su respuesta. No hace falta otra pregunta. A Breogán: añadir al contexto de la 50 los datos de esta QA (la confianza de 54 a 71 y la comida de 1 663 a 8 330 kg sin hacer nada).

**Orden para Antía:** (1) la fuga del techo y P1347, que son texto y una línea; (2) la matanza contada (P1302, la línea del bloque 3); (3) la concordia (P1350), que las metas de paz necesitan; (4) las metas (P1349) y, con ellas, P1348; (5) la asamblea de otoño que ofrece criar más (P1302, segunda mitad).

**Métricas.** PA2 (ya existe: prestigio ≤ 60 en partidas pasivas). **PA3**, nueva: 20 partidas de 5 años solo con `seguir`; ninguna casa sube por encima de 60 por «casa bien» y el rango nunca pasa de «Te escuchan»: 0 casos. **MT1:** en 20 × 5 años, un jugador que elige siempre la primera meta y no hace nada más cumple como mucho 1 de cada 3. **MT2:** el jugador de R9a, que elige y trabaja la meta, cumple al menos el 60 %. **R9d:** «Te siguen» entre el 3.º y el 5.º año, con metas, en 16 de 20 partidas (se vuelve a medir). **CC1** (§11) y **CC2**, nueva: en 100 × 10 años con vecinos y conflictos, estaciones con concordia buena 50–80 %, tensa 15–40 % y mala ≤ 10 %.

### 16.3 B5 · El acopio que no para y la obra parada

P1306 y P1307 se quedan como están; esto es lo que faltaba para programarlas sin dudas.

- **P1352 · Detalles del acopio que para.**
  - **Lo que para es el reparto automático** (la agenda y `wood_runners`). Un encargo que das tú a una persona va siempre: lo decides tú. Al darlo, el texto avisa: «Ya sobra piedra (2 700 cargas, sin obra que la pida). ¿Lo mandas igual?».
  - **La raya se guarda con un bit por zona y castro**, para la histéresis del 80 %, en una parte nueva al final del bloque de las zonas. Hay un suceso nuevo (para o vuelve, con su motivo) que lee el parte, en el bloque 4.
  - **Parámetros en `zonas.json`:** `monton_sobra_cargas` = 100 (rango 50–200), `lenera_sobra_dias` = 400 (300–450) y `acopio_vuelve_pct` = 80.
  - **La leña sigue con 400 días, y eso explica lo que vio Uxía:** con 326 días en diciembre, seguir cortando es correcto, porque en invierno se corta la del invierno siguiente (Iria, §13.5). Lo que faltaba es decirlo: `zonas` pone «Leña: ya cortan la del invierno que viene; paran cuando haya para unos 400 días.» (Iria, revisión de la tanda e: sin la segunda cuenta de días, que ya da «Leñera: … (para unos N días)»).
  - Que la leña de más se pudra (el aviso de Iria) se deja para otra vuelta.
- **P1403 · La raya del acopio sin obra que lo pida (provisional; tanda e, P1352).** Con la semilla 42 la piedra para en el primer verano en 100 cargas. Mirado en `construccion.json` (rama `claude/calidad-0082e`), en la Edad del Hierro II **ninguna obra pide piedra**: la cabaña, el abrigo y la reparación son de madera, cubierta y barro. Así que 100 cargas de piedra sobran para la siguiente obra y **la piedra se queda en 100**. El barro no: la cabaña pide 150 cestos de pared (escala perímetro) y 40 de suelo (escala superficie), 190 cargas de 25 kg con 4 m y unas **280 con 5,5 m**, de modo que con 100 el castro pararía a medio camino de la siguiente casa y la obra se quedaría «falta material». **Regla:** sin obra que lo pida, la raya de cada material es **lo que pide de ese material la obra más cara de la época** (al diámetro máximo), y **como poco `monton_sobra_cargas`** (100); con obras en curso o aprobadas, lo de antes (lo que piden + 100). No hace falta un dato nuevo: sale de `construccion.json` (materiales × escala al diámetro máximo), así que cambia el código de las zonas, no los datos; `monton_sobra_cargas` sigue en 100 en `zonas.json`. Con época nueva y obras de piedra, la regla las recoge sola. **Criterio:** con la semilla 42 y en Z1–Z13, ninguna obra de cabaña empieza parada por «falta material: barro» teniendo la zona de barro marcada y «(parada: sobra)»; el barro para en unas 280 cargas sin obra, la piedra en 100.
- **P1353 · La obra parada dice por qué, con una sola definición.** `ConstructionSystem::stall_reason(obra)` es una función pura del estado y del plan de hoy y la leen `obras`, el parte y el criterio. Las causas, por orden: falta material (cuál y cuánto), la casa dijo que no, falta gente (en qué están: «todos en la siega»), la estación o el tiempo, y espera otra tarea (cuál). Al llegar a 14 días sin avance hay una línea en el parte, en el bloque 2 si la causa la puedes arreglar tú (material o gente) y en el bloque 4 si no. `obras` lo dice siempre: «Cabaña de Deocena: parada 9 meses · falta gente: todos en la siega». Si a la de Deocena no le sirve ninguna causa, es un fallo de la construcción, y lo diagnostica Antía antes de escribir la frase.
- **P1406 · El orden de las causas: la estación antes que la gente (provisional; corrige el orden de P1353).** Confirmo el de Antía: la causa que se dice es la que **bloquea primero**. Si el calendario cierra la obra, nadie va, y decir «falta gente» mandaría al jugador a buscar brazos que no arreglan nada. Orden: falta material, la casa dijo que no, la estación o el tiempo, falta gente, espera otra tarea. **Criterio:** con la semilla 42, ninguna obra con la estación cerrada sale «falta gente».
- **P1407 · Un montón corto frena la obra, no la para (provisional).** Se acepta así y no se bloquea la tarea: bloquearla cambia la simulación por una frase, y es realista que con poco barro se trabaje despacio. Para que el jugador lo vea igual, `obras` dice de una obra que avanza con el montón corto «va despacio · falta barro (unas N cargas)», sin parte (no es parada). «Parada … · falta material» queda para el montón a cero, aunque salga poco. **Criterio:** toda obra con el montón corto de algo que pide lleva su «va despacio» en `obras`; huellas sin cambios.

**Métricas.** TI1 y TI2 de §6. **SV:** semilla 42, `cargar mitad` (día 1005), `zonas` dice «(parada: sobra)» en la peña y `obras` no tiene ninguna obra «sin avance» sin su causa.

### 16.4 B6 · Los grupos de respuestas que no casan (con Iria)

**El fallo es mío otra vez:** el tema 8 junta el elogio con el chisme, y el tema 1 da «¿Y la vuestra cómo viene?» a frases que no hablan de las reservas. La regla de fondo es esta: **la respuesta 1 de un grupo no puede preguntar ni decir lo que la plantilla acaba de decir, ni dar por hecho un tono (el reproche, el chisme) que la plantilla no tiene.**

- **P1354 · Grupos nuevos** (las frases son propuesta mía; **[→ IRIA]** las da por buenas o las cambia):
  - **`elogio`** (8a `chisme_habilidad`): 1 «Se lo ha ganado.» · 2 «A ver si nos enseña a los demás.» · 3 «Ya se le ve.» (por defecto). Los chismes 8b–8g se quedan con las de ahora («¿Quién te lo ha dicho?», que les va bien).
  - **`siega`** (1b `siega_lluvia`): 1 «Mañana os ayudo a meterla.» (el compromiso que ya existe) · 2 «Ojalá escampe.» · 3 «Ya veremos.» (por defecto).
  - **`cosecha_hecha`** (1e `cosecha_propia`): 1 «¿Ha dado bien?», con una réplica según la misma condición que la coletilla de 1d (buena o mala) · 2 «Bien hecho.» · 3 «Una cosa menos, sí.» (por defecto). Si quien habla es de tu casa, las variantes de Iria de Q2-3.
  - El resto del banco (P1291) lo pasamos Iria y yo con la regla de arriba. Antía no espera: los grupos que no salen aquí se quedan como están.
- **P1355 · El rumor con sujeto y un solo «dicen».** Se programan las marcas `testigo` y `oidas` de §15.1 del banco (Q2-12), que ya están decididas. Además, **ningún texto sin sujeto va tras una entrada de oídas**: si un texto no lleva `{persona}`, `{los_de}`, `{casa}`, `{fuera}` ni ningún nombre, el generador lo marca solo como `sin_sujeto` y la velada no lo elige. Es el caso de «Hoy me han contado que… eso de la puerta ya está.».

**Métricas.** RC1 sigue en 0. **RC2**, nueva en `--charla`: tras `velada_entrada`, ningún texto `oidas` ni `sin_sujeto`: 0. **RC3**, de datos: ninguna plantilla 8a con las respuestas del chisme y ninguna 1b o 1e con «¿Y la vuestra cómo viene?»: 0. **SV:** Uxía vuelve a contar con su conductor (`drive.py`, Reburra y Alluquius): 0 elogios con «¿Quién te lo ha dicho?».

### 16.5 Detalles de las demás

- **P1356 · Detalles de las provisionales sin programar:**
  - **P1308, segunda mitad:** el resultado rebajado dice «SALE, PERO REBAJADA», nunca «a medias».
  - **P1310:** las dos razones de la casa indecisa van en una sola frase unida con «pero» («Con lo que queda en mi casa, esto nos ayuda; pero tanto cuidado nos hará perder el año.»), así se lee como una duda y no como una contradicción.
  - **P1313–P1314:** «Los oficios de Castrolandín», sin mayúsculas; «hoy aprenden: Reburrus, de 12 años, con su padre» (con el parentesco si son homónimos); «Dirige Reburrus (se defiende)».
  - **P1315:** «unos 8 300 kg»; la leñera, «lo justo: 7 días; el margen: 10 días».

### 16.6 Encargo de la tanda e (por lo que más se nota)

| # | Qué | P | Dónde | ¿Huellas? | Criterio | Se ve en pantalla (SV) | Coste a ojo |
|---|---|---|---|---|---|---|---|
| 0 | La regla SV y la de los vigías (A1) | P1346, P1316 | ctest, guiones `se_ve/` | No | — | `plan` del 13-IV-300 (s. 42): ningún vigía menor de 14 | Bajo |
| 1 | La fuga del techo y «por qué 0» | P1303, P1347 | `prestige.cpp`, texto | Sí, con el mando | PA2 | Cierre de invierno de 300 (s. 42, pasivo): «Prestigio: 60» y «lo que llega solo ya está en su techo» | Bajo |
| 2 | La matanza contada | P1302 | `herd_day_line` | No | — | Los cinco otoños de la QA (s. 42): una línea «Matanza de otoño: …» en cada uno | Bajo |
| 3 | La concordia como lectura | P1305, P1350 | `prestige`, texto, `mando.json` | Sí, con el mando | CC1, CC2 | La cabecera dice «Concordia: …» todos los días; con el pleito de `pleito.txt`, «tensa (pleito entre …)» | Medio |
| 4 | Metas del año y techo pasivo de la confianza | P1304, P1349, P1348 | `prestige`, asamblea, texto, `mando.json` | Sí, con el mando | PA3, MT1, MT2, R9d, CO1 | Asamblea de primavera de 299 (s. 42): tres metas y «ninguna»; elegida, la línea «Meta del año: …» en la cabecera; pasivo 5 años: nunca «Te siguen» | Alto (2 semanas) |
| 5 | La asamblea de otoño ofrece criar más | P1302 | asamblea | Sí | G10 | Otoño de 298 (s. 42, con comida de sobra): «Hay pasto y comida: ¿pasa más ganado el invierno?» | Bajo |
| 6 | El acopio que para | P1306, P1352 | zonas, agenda, texto, `zonas.json` | Sí | TI1, Z1–Z13 | Día 1005 (s. 42): «(parada: sobra)» en la piedra, «cortan la del invierno que viene» en la leña | Medio |
| 7 | La obra parada dice por qué | P1307, P1353 | construcción, texto | No (si es una lectura pura) | TI2, K1–K11 | `obras` en mayo de 299 (s. 42): la cabaña de Deocena, con su causa | Medio (más el diagnóstico) |
| 8 | Grupos de respuestas y el rumor con sujeto | P1354, P1355 | `conversacion-frases.md` (Iria y yo), generador, validador | Sí (`charla.json`) | RC1–RC3 | Conductor de Uxía: 0 elogios con «¿Quién te lo ha dicho?»; 0 «… que… dicen» en la velada | Bajo-medio |
| 9 | Asamblea: por qué sale, rebajada, dos razones con «pero», normas que caducan | P1308–P1311, P1356 | texto, `asamblea.json` | No | `galsim_assembly_criteria` sin cambios | `un_ano.txt`: «Sale porque…» tras cada resultado; en la asamblea de otoño de 300, «Acabó: ¿se raciona hasta la siega?» y nada de eso en NORMAS APROBADAS | Bajo |
| 10 | Oficios: lo que distingue y sin números | P1313, P1314, P1356 | texto | No | M10 | `oficios` (s. 42): ningún «(12)», «y N que saben hacerlo»; tres tarjetas con tres oficios distintos | Bajo |
| 11 | Unidades | P1315, P1356 | texto | No | — | `zonas` y `despensa castro` (s. 42, 5 años): ninguna «kcal» y ningún «unos» con más de dos cifras significativas | Bajo |

**Frases que esperan a Iria:** P1354 (las tres listas) y la base de P1351. Lo demás puede empezar ya. Las filas 1 y 2 son de un día y se notan desde el primer invierno: van primero aunque la 4 sea la más importante.

### 16.7 Riesgos

- **El techo de la confianza sin metas bloquea «Te siguen»:** por eso P1348 va en la misma entrega que P1349 o después, nunca antes.
- **Las metas que se cumplen solas** vaciarían la regla; las vigila MT1, y la de «lo que el castro hizo solo el año pasado» lo evita sin adivinar el futuro.
- **Las pruebas SV son frágiles** si dependen de un día exacto: mejor buscar la frase en un tramo («en algún día de la primavera de 299») que en un día.

### 16.8 Revisión de Iria y base de P1351 (Iria, 22-12-2026)

**Veredicto: sin veto.** Nada en §16 es anacrónico: metas, concordia, acopio y obra son equilibrio, y los nombres (Reburrus, Deocena) son los de `nombres.json`. Las frases de P1354 están en `conversacion-frases.md` §22, con dos cambios: «Bien hecho.» pasa a «Ya está dentro, que es lo que importa.», y hay variantes para cuando habla alguien de tu casa. Dos avisos de certeza: (1) en P1351, «las casas siembran de más a propósito» es una **[RECONSTRUCCIÓN]** por analogía, no un dato castreño; (2) `perdidas_almacen_anio` = 12 % sigue **[SIN VERIFICAR]**: no he comprobado ninguna cifra de pérdidas de grano en silo o en vasija para el noroeste, y no la doy ni por buena ni por mala.

**Qué hace un castro con lo que le sobra** (base para el códice y para las decisiones de P1351):

| Qué | Certeza | Base |
|---|---|---|
| Sembrar de más como seguro: en un año normal sobra, porque se siembra para el año malo («excedente normal») | [RECONSTRUCCIÓN] | Halstead, «The economy has a normal surplus», en Halstead y O'Shea (eds.), *Bad Year Economics*, Cambridge U. P., 1989 (modelo general de agricultura de subsistencia; no lo he leído entero: tomo la idea, no cifras) |
| Guardarlo: grano en vasijas y en estructuras que se interpretan como almacenes dentro del castro | [DEBATIDO]: qué construcciones eran graneros se discute; ninguna es un hórreo como los de hoy | Excavaciones de castros (biblia, `docs/historia/`); el hórreo moderno es anacrónico |
| Convertirlo en ganado («la despensa con patas»): más cabezas pasan el invierno | [RECONSTRUCCIÓN] por analogía etnográfica y con otras sociedades agropecuarias | Halstead 1989 (misma obra); el ganado como riqueza, en Estrabón III 3,7 solo de forma indirecta |
| Gastarlo en comidas en común y banquetes, que dan prestigio y atan alianzas | [DEBATIDO]: hay acuerdo en que el banquete pesaba; cuánto jerarquizaba se discute | Estrabón III 3,7 (comen sentados en bancos por edad y rango, beben en ronda; mirada romana); González-Ruibal, «Galaicos», *Brigantium* 18–19, 2006–07 (calderos, asadores y banquete como práctica comunal) |
| Cambiarlo: trueque, o pagos con trozos de plata cortada | [CONSENSO] para el trueque como norma; moneda propia, no hay | Estrabón III 3,7 («en lugar de moneda, trueque o láminas de plata cortadas») |
| Darlo o prestarlo a parientes y aliados en apuros | [RECONSTRUCCIÓN] | Ya en el juego (E2c); misma lógica de seguro mutuo de Halstead |

**Decisiones que eso abre al jugador** (Roi decide cuáles son mecánica): criar más (ya en P1302); un banquete de castro o de alianza (gasta comida, da prestigio y confianza con quien venga); trocar con vecinos (E3b); prestar o regalar a una casa o castro en apuros; o guardar más (con la pérdida del almacén como precio). **Ninguna** con moneda.

**Lagunas:** cifras de pérdidas de almacenaje en el noroeste; qué estructuras de castro eran graneros (pido a Breogán que no se dibujen hórreos de patas en Unreal sin pasar por mí).

### 16.9 El equilibrio de las metas (Roi, 22-12-2026, P1399)

_Responde a lo que midió Antía en la primera parte de la tanda e (`claude/calidad-0082e`): R9d 7 de 20, PA3 1 de 20, MT2 35 %. Provisional (0020 §2)._

**El diagnóstico.** Tres causas, ninguna de la regla de P1348:
- **«Más ganado» era imposible:** es la primera meta que queda en la lista casi la mitad de los años (44 de 120 elegidas) y se cumplía 0 veces. Con la 109 «guardar más animales» aprobada, las cabezas por boca suben entre un 4 y un 22 % (mediana 11 %), nunca el 20 % salvo dos veces: una meta que se elige y no se puede trabajar es peor que no ofrecerla.
- **+2 por meta no llegaba:** desde 60 hacen falta tres metas cumplidas para 65; con el jugador del criterio (dos de cada tres), «Te siguen» llega tarde o no llega.
- **Las casas que nacen por encima de 60:** la asamblea las sortea de 40 a 70. Si alguna nace en 68, las demás suben a 60 con «casa bien» y la media pasa de 65 sin que hayas hecho nada (PA3, semilla 15); y con el jugador, llega en el 2.º año (6 de 20). Es lo mismo que pedía P1348, por la puerta de atrás.

**P1399 · La regla:**
- **a) La meta de ganado, alcanzable con una decisión:** `meta_ganado_pct` = **8** (rango 5–12). Se trabaja con la 109 «guardar más animales» en la asamblea de otoño; si la asamblea la rebaja (−5), no suele llegar, y eso está bien: la rebaja es media meta. **Hecho en `mando.json`.**
- **b) Cada meta vale más confianza:** `meta_confianza` = **3** (rango 2–4; con 4, el jugador llega en el 2.º año más veces). **Hecho en `mando.json`.**
- **c) Nadie nace siguiéndote** (lógica, **@Antía**): en `PrestigeSystem::enable`, solo en el castro del jugador y con el mando encendido, cada casa de `assembly_->houses(...)` cuya confianza vista (`base_trust` + `trust_offset(head)`) pase de `techo_pasivo_confianza` baja a ese techo con `change_house_trust(..., techo − vista, causa)`, y luego se recalcula `mean_trust`. La causa, una nueva en `trust_cause` (`kFoundingCap` = 16, que; la 14 es de la E3c y `kGoalMet` pasa a 15, no sale en el parte: es el punto de partida, no un cambio que el jugador vea). Sin mando no cambia nada (va por el desplazamiento del mando), así que las huellas sin mando siguen igual; con el mando cambian. Lo que se ve: el castro empieza en «Te escuchan» con todas las casas a 60 o menos, y la explicación de P1347 vale tal cual («lo que llega solo está en su techo, 60»). La propia de la asamblea no se toca: si un día se apaga el mando, vuelve a la de siempre.
- **d) Los criterios, bien planteados:** MT1 y MT2 cuentan las metas **juzgadas** (la del último año de la tanda aún no ha vencido y contaba como fallada); R9d se juzga con **16 de 20**, como pedía §16.2 (antes el veredicto era «la mayoría», 11 de 20); el jugador de los criterios trabaja «más ganado» con la 109 a. Se enseñan sin juzgar el año en que cada partida llega a «Te siguen» y el % de ganado al juzgar la meta.

**Medido** (`galsim_prestige_criteria --concordia 100 --comprobar`, release):

| Criterio | Antes (Antía) | a + b (en la rama) | a + b + c (prototipo, deshecho) | Pide |
|---|---|---|---|---|
| R9d (quien cuida, 6 años) | 7 de 20 | 13 de 20 (6 en el 2.º año) | **16 de 20** | 16 de 20 |
| R9d con R9a y metas (5 años) | — | 13 de 20 | **16 de 20** (0 en el 2.º año, 4 no llegan) | — |
| PA3 | 1 de 20 | 1 de 20 | **0** | 0 |
| MT1 | 23 % | 28 % | 28 % | ≤ 33 % |
| MT2 | 35 % | **67 %** (ganado 25 de 29 juzgadas) | 67 % | ≥ 60 % |
| CC2 | 55/38/7 | 54/39/7 | — (el pasivo no elige metas) | 50–80, 15–40, ≤ 10 |
| Confianza 5.º año, pasivo / juega | 59,9 / 63,5 | 59,9 / 68,7 | 58,2 / 67,0 | — |

Sin c), R9d (16 de 20) y PA3 siguen sin cumplir en la rama: es lo que falta, y es de Antía. R9a (3,4 mandatos al año) y PE11 (+0,6) no dependen de esto y ya fallaban en main; se miran aparte.

**Riesgo.** El jugador del criterio solo trabaja tres metas (techo, año malo y ganado); un jugador de verdad que también preste para llegar a la siega cumplirá más y llegará antes. Si en la demo «Te siguen» llega en el 2.º año a quien juega bien, se baja `meta_confianza` a 2 con c) ya puesto (sin el empujón de las casas altas, 2 puede bastar). Sin medir: si «más ganado» se cumple sola algún año sin la 109 (el jugador de MT1 nunca la eligió); la regla de P1349 de no ofrecer la que se cumplió sola el año pasado lo cubre en parte.

**Programado c) (Antía, 22-12-2026, rama `claude/calidad-0082e`):** en `PrestigeSystem::enable`, castro del jugador con el mando: cada casa vista por encima de `techo_pasivo_confianza` baja a él (causa `kFoundingCap` = 16; `kGoalMet` pasa de 14 a 15, porque la 14 es de la E3c, `kTradeOffended`, P1135); sin mando, ninguna huella cambia. Medido con `galsim_prestige_criteria --concordia 100 --comprobar` (release): R9d 16 de 20 (cumple), PA3 0 (cumple), MT1 28 % (cumple), MT2 67 % (cumple), CC2 54/39/7 (cumple), R9a 3,4 (no cumple, como en main), PE11 +0,6 (no cumple, como en main), R9e no cumple. La meta «más ganado» dice «(la meta: +8 %)» (Iria).

**Programado de la segunda parte de la tanda e (Antía, 22-12-2026, rama `claude/calidad-0082e`):**
- **P1306, P1352 (fila 6):** `ZonesSystem::plenty(castro, tipo)` es la única definición (la leen `limit()` → `kWhyPlenty` en la agenda y en «donde caiga», el texto y el criterio). La raya de la piedra es `pile_line` (lo que piden las obras en curso y la siguiente + `monton_sobra_cargas`); la de la leña, `lena_sobra_dias` al gasto del mes; vuelve bajo `acopio_vuelve_pct`. Un byte por castro en una tercera parte al final del bloque de las zonas, solo si hay alguno (uno de antes carga); solo se mira con una zona abierta de ese tipo, así que sin zonas de piedra o leña nada cambia. Suceso 112 `kStockpile` (para o vuelve, bloque 4 del parte). `zonas`: «(parada: sobra)», «ya sobra» y «Leña: ya cortan la del invierno que viene; paran cuando haya para unos 400 días.» cuando la leñera ya cubre lo que queda de este invierno. El encargo de piedra va siempre y el texto avisa. TI1 en `galsim_zone_criteria`: 0,0 % (50 × 2 años, 161 paradas y vueltas en 100 años de partida). Z10d no cumple en el brazo sin zonas (2,14 al año, pide ≤ 2), que no tiene zonas que parar. Se ve: `se_ve/acopio`.
- **P1310, P1356:** la casa que duda dice sus dos razones con «pero» (`show_votes`). Se ve: `se_ve/dudas`.
- **P1313, P1314, P1356:** `oficios` nombra a los de 8 o más con su palabra y cuenta los de 7 («y 13 que saben hacerlo»), «hoy aprenden: X, de 12 años, con Y» (con el parentesco si se llaman igual); la ficha y «Dirige» sin cifras fuera de `--pruebas`; cada tarjeta de Una vida, el oficio en que más destaca frente a las otras dos. Se ve: `se_ve/oficios`, `se_ve/tarjetas`.
- **Sin hacer:** P1353 (la obra parada, espera a la despensa v2), P1315 de la despensa («unos 8 300 kg», la leñera con lo justo y el margen: está en `larder_text.cpp`, que reescribe la despensa v2) y P1354–P1355 (`charla.json`: grupos nuevos fuera del tema 1, réplicas con condición, marcas `testigo`/`oidas` y `sin_sujeto` en el generador y la velada).

**Programado de la tanda f (Antía, 22-12-2026, rama `claude/calidad-0082f`):**
- **P1353 (fila 7):** `Work::advanced` (el día del último avance de cada obra; entra en la huella y va al final del bloque de la construcción, y una partida de antes carga) y `ConstructionSystem::stall_reason`, la única definición del porqué: parada por orden, el montón corto hoy, un «no» de la casa a darle prisa, la estación (el material de la tarea que espera), falta gente (en qué están los adultos de la casa) y otra obra de la casa. `obras` lo dice siempre desde `obra_parada_dias` (14, `construccion.json`) y el parte una vez, el día que llega, en el bloque 2 si es material o gente y en el 4 si no. **Diagnóstico de la de Deocena:** no es un fallo de la construcción; es una casa de un solo adulto (Deocena, 27 años, con un hijo de 8) que pasa la mañana moliendo y la tarde acarreando o hilando, y que en la primavera de 300 construye antes su abrigo (los abrigos van con prisa). Con la semilla 42 lo mismo le pasa a Reburrus. **Ojo, Roi:** en el núcleo un montón corto solo frena la obra (se acarrea a mano), nunca la para, así que «falta material» casi nunca sale como causa de 14 días. Se ve: `se_ve/obra_parada`.
- **P1354:** grupos `siega`, `cosecha_hecha` y `elogio` en el generador, comprobados contra §22 del banco (también la 1 a tu casa y las réplicas); la ayuda en la siega es la respuesta `os_ayudo` de su grupo (`LifeSystem::harvest_help_answer`), y el elogio no tiene el efecto de «No me gusta hablar de los demás». «¿Ha dado bien?» no se ofrece a «Este año {cultivo} nos ha dado {como}.», que ya lo dice. «Ojalá escampe.» pasa a «A ver si escampa.» (la guía de habla no deja «ojalá»). RC3 en `validar_datos.py`. Se ve: `se_ve/charla_grupos`.
- **P1355:** `testigo` y `oidas` de la tabla de §15.1 (el generador comprueba que reparte todos los textos numerados de cada plantilla) y `sin_sujeto`, que el generador pone solo. RC2 en `--charla`: antes, 331 de 929 veladas de oídas llevaban un texto `oidas`, `sin_sujeto` o `testigo`, y 533 líneas de día eran `testigo` de quien no lo vio; ahora, 0 y 0.
- **P1310:** tras «pero» baja también la mayúscula con tilde o «Ñ», y `validar_datos.py` no deja que una razón de `asamblea.json` empiece por un nombre propio.

## 17. QA 4: la comida con una sola voz y el ritmo de El común (Roi, 25-12-2026; provisionales P1530–P1545)

_Responde a la QA 4 de Uxía ([`qa4-robo-y-un-ano.md`](../qa/qa4-robo-y-un-ano.md), sobre `825de0e`): 12 fallos, 0 críticos. Todo de detalle (0020 §2): provisional, se enseña en la próxima demo. **Nada medido**: cada regla dice con qué se mide. Lo del robo y la 804 (puntos 1–4) va en ADR 0063 §21.25; lo de la despensa (puntos 5, 6 y 12), resumido en `despensa-v2.md` §13. Ninguna cambia el rumbo: no hay pregunta 56._

**El diagnóstico en una frase.** El robo ya es un sistema redondo; lo que chirría son dos cosas que vienen de antes de la despensa v2 y del robo: **(1) la comida aún se cuenta con medidas viejas en el parte, la cabecera y la concordia** (las semanas de P522, el rojo de E1, `free < just` del prestigio), y **(2) el tiempo corta por reglas sueltas** que se escribieron cada una con su sistema, sin una regla común. Las dos se arreglan sin sistemas nuevos: una sola cuenta para la comida y una sola tabla de paradas.

### 17.1 Qué corta el tiempo: una sola tabla (punto 8, impresión 2; P1530)

La regla de Uxía es buena y ya era la nuestra (P1024: «solo con dilema o daño irreversible»), pero nadie la había escrito en un sitio. **P1530 · Corta el tiempo lo que pide una decisión que pierde valor si esperas, y nada más.** Tres pruebas, las tres a la vez:
1. **Hay algo que decidir hoy**: al menos una orden del jugador cambia lo que va a pasar (si no hay ninguna orden posible, no es una parada: es una noticia).
2. **Esperar cuesta**: la ventana se cierra antes de la siguiente parada fija (la víspera de la asamblea), o el daño crece cada día.
3. **No está resuelto**: al final del día sigue abierto (un robo devuelto ese mismo día, una comida que llega a la siega o un campo que se sembrará igual no paran).

La excepción, una sola: **el resultado de una orden de riesgo que diste tú** (la que puede acabar en golpes: hoy, la 804) corta el día en que se resuelve, aunque ya no quede nada que decidir. Es cerrar el bucle: si mandaste a siete hombres a otro castro, tienes que verlos volver.

**La tabla** (lo que corta los saltos largos, `seguir` y `seguir hasta aviso`; `dia N` y `semana N` siguen parando solo en la víspera y en la noche de un robo, como hoy):

| Parada | Corta | Orden al lado (P1531) | Estado |
|---|---|---|---|
| Víspera de la asamblea | los dos | `asamblea`, `proponer` | ya |
| Robo con partida que preparar (W15) | los dos | `perseguir <robo> ya|juntar|dejar` | ya |
| Lo que se sabe del robo (P1441), **solo si el caso sigue abierto al final del día** | los dos | la que toque: `acusar`, `ver-ganado`, `ir-a-por`, `dejarlo` | corregir (P1534) |
| Venganza anunciada, herido grave o muerto nuestro (P1448) | los dos | `postura atentos` | ya |
| **La ida a por el ganado (804)**: siempre si fue orden tuya; si la casa fue sola, solo con golpes | los dos | con golpes, `postura atentos`; sin ellos, ninguna | **nuevo** (P1532) |
| Fuego que se escapa; víspera con viento de una quema de lo común | los dos | `no-quemar <sitio>` | ya |
| **Una casa entra en escasez de comida y no llega a la siega** | los dos | `prestar <casa> <casa>` o `abrir-reserva <casa>` | **nuevo**, sustituye a P522 (P1536) |
| **Una casa entra en escasez de simiente dentro de su ventana de siembra y ningún pariente se la ha prestado** | los dos | `prestar <casa> <casa> simiente <cultivo>` | **nuevo** (P1538) |
| Muerte, mal de pecho | solo `seguir hasta aviso` | — | ya (aviso grave, no parada) |

**No cortan** (van al parte, bloque 2 si piden algo, con su orden al lado): el campo rechazado (P1540), la obra parada (P1353), la comida «justa por ahora» que llega a la siega, la pista de un caso que se cerró ese día, el trueque.

- **Una sola definición:** `TextGame::warnings` sigue siendo lo único que corta (`seguir hasta aviso`, Unreal); `follow_to` (`seguir`) usa la misma lista con la marca «parada» frente a «aviso grave». Las paradas del mismo día se juntan en una línea, como hoy.
- **Por qué así y no más cortes:** en Manor Lords o en Banished el juego para por lo que te pide mover algo, y el silencio entre medias no molesta si lo que para siempre merece la pena. Un corte sin decisión enseña al jugador a darle a «seguir» sin leer: el día que importa, tampoco lo lee.

### 17.2 Cada parada lleva su orden al lado (impresión 3; P1531)

**P1531 · Toda parada de §17.1 y toda línea del bloque 2 del parte que pide una decisión termina con la orden que la resuelve, escrita tal cual se teclea y con los nombres de verdad:** «A la casa de Viriatus no le llega la simiente de escanda. La de Vecius tiene de sobra: «prestar Vecius Viriatus simiente escanda».» Ya lo hace la zona rechazada; se generaliza.
- **Qué orden se sugiere:** la que el propio juego ya sabe calcular, sin inventar consejo nuevo: quien presta, la casa con más holgura de esa cosa (la misma función que el trueque y la ayuda, `trade_rules`; para la simiente, `seed_lack_spare`); el caso, su número de `robos`; la zona, la casa que no ha dicho «no» a ese sitio (P1540).
- **Con nombres, nunca ids** fuera de `--pruebas` (QA 0082): la coletilla de hoy, «zona ofrecer 10 57», enseña el id de la casa; pasa a «zona ofrecer 10 Viriatus» (el comando ya acepta nombres o debe aceptarlos).
- **La orden sugerida, dada tal cual, pasa las comprobaciones del texto** (P686). Si no hay ninguna que pase, no hay parada (§17.1, prueba 1) y la línea no lleva coletilla.
- **En Unreal**, la coletilla es un botón con la orden ya rellena (Xoán: qué aspecto); el texto es el mismo.

### 17.3 La comida con una sola palabra (punto 5; P1535)

Hoy, la misma casa el mismo día: la cabecera dice «muy justa para la siega» (el rojo de E1), el parte «no le llega la comida hasta la siega» (el aviso de cruzar J), la concordia «no les llega hasta la siega» (`free < just` del prestigio), el corte «le queda comida para dos semanas» (P522) y la despensa «JUSTO POR AHORA · justo para la siega». Cinco cuentas. La causa del caso de Viriatus es el **suelo de 14 días de J** (`dias_minimos_comida`): a 5 días de la siega, con dos semanas de comida, la casa está por debajo de J (estado 2) pero **sí llega**.

**P1535 · De la comida de una casa, en cualquier pantalla, se dicen solo dos cosas, y las dos salen de la despensa:**
1. **La palabra del estado** (`state_word`, la de la tarjeta: escasez, justo por ahora, suficiente, para un año malo, sobra), la exacta (DV1b).
2. **Si llega a la siega**, con una sola regla: **llega** si lo que hay cubre lo justo hasta la siega **sin el suelo de 14 días** (`J₀`; fuera de los últimos 14 días, J₀ = J). Si no llega, la fecha de «se acaba a {primeros|mediados|finales} de {mes}» sale de la cantidad entre la flecha (P1296); si la flecha diera una fecha después de la siega, se dice «se acaba justo antes de la siega» (nunca una fecha que contradiga «no llega»). **Si llega, nunca se da fecha.**
- **Así queda el caso de Uxía:** «Viriatus: justo por ahora · llega a la siega». En la cabecera: «Comida: suficiente · 1 casa justa por ahora (Viriatus, llega a la siega)». Ningún aviso, ningún corte.
- **Dónde se aplica (todas leen lo mismo):** la barra de arriba (§2.4 de `despensa-v2.md`), la línea «Comida de las casas» (`larder_header`: deja de usar el rojo y «muy justa» de E1; agrupa por estado, de peor a mejor, con la cláusula), los avisos del parte (el aviso de «no llega a la siega» sale solo si la regla 2 dice que no llega, no al cruzar J), la concordia (abajo) y la ficha.
- **La concordia** (`concord_code::kUnevenHunger`): la causa es **una casa en escasez o justo por ahora mientras otra está en sobra**. El núcleo lo mira con las mismas rayas (J y S = 2 × M) y, como no tiene la histéresis de la despensa, pide **S × 1,05** para contar «sobra» (subir pide pasar la raya × 1,05: así nunca dice «sobra» de una casa que la despensa aún ve en «para un año malo»; por abajo, cruzar J es inmediato en los dos). Hoy pide solo «por encima del margen», así que puede dar algo menos de esa causa: **CC2 se vuelve a medir**. Las palabras, con el estado de cada una: «los de Viriatus van justos por ahora y los de Vecius tienen de sobra» (Iria). «No les llega hasta la siega» solo si la regla 2 dice que no llega.
- **Lo que dice la gente** (razones de la asamblea, charlas `comida_*`, «A {los_de} no les llega hasta la siega») sigue con su voz, pero **no puede decir que no llega si llega**: la condición de esas frases es la regla 2 (la charla ya lee `food_light`; la luz que lee es la de la regla 2).
- **«La siega» sin nombre** es la siguiente siega grande (el cereal de invierno); si el horizonte de una casa es otra (el mijo), se dice: «la siega del mijo». P1295 sigue para «la del año que viene».
- **Las semanas desaparecen del parte** del todo: P522 se va (P1536). Las de la ficha y la asamblea, en días (Iria §12, fila 6: «para unos 60–80 días»).

### 17.4 El corte de la comida (punto 5; P1536)

**P1536 · El corte por comida es uno: una casa entra en escasez (estado 1) y no llega a la siega (regla 2 de P1535).** Una vez por casa cada `food_warn_rearm_days`; y una segunda vez, solo si sigue sin llegar y a 7 días de acabarse no ha recibido préstamo ni reserva. Sustituye a los dos cortes de P522 (14 y 7 días de lo guardado, `food_warn_days`, `food_warn_last_days`), que no miraban la siega ni la leche.
- **Por qué sí corta** (cambia la última frase de §2.6 de `despensa-v2.md`, «ningún aviso corta el tiempo»): es exactamente lo que pide una decisión con ventana (prestar o abrir la reserva antes de que la casa racione o alguien enferme), y desde la E2 hay orden para ello. Los demás avisos de la despensa (cruzar J, sobra) siguen sin cortar.
- **Cuántas veces:** sin medir. De mayo a julio, el 12–18 % de las casas está en escasez (medido en D1, §2.2 de `despensa-v2.md`), pero casi todas llegan a la siega con la leche; las que no llegan son pocas. Se mide con CT-R2 (§17.11); si pasa de 4 al año en un castro asentado, se sube a «escasez y se acaba antes de 30 días».

### 17.5 «Lo justo», una sola cifra (punto 6 y 12; P1537)

**P1537 · «Lo justo» de la comida es una cifra: J, en kilos de verdad con el factor de la casa (P1211), y la cantidad que se pone a su lado es siempre la cantidad del estado** (comida que se come, con la bellota, sin reserva ni simiente: la misma que compara `larder_rules::state`). Ficha, gráfica, tabla, tarjeta y volcado la sacan de la misma función y con el mismo redondeo (`see_range` y las reglas de P1440).
- **El caso de Uxía:** la ficha dice «lo justo: cerca de 1 kg (la bellota ya cuenta)» y la gráfica «44 kg». Una de las dos le quita la bellota a lo justo; las dos pasan a decir lo justo entero y la cantidad con la bellota («unos 50 kg con la bellota · lo justo, unos 44 kg»). Si una pantalla enseña la comida sin bellota (la tabla: «700 kg y 205 kg de bellota»), enseña también el total con que se juzga.
- **«← hoy» es hoy**, no la foto de la semana: la gráfica pone hoy la misma cifra que la tarjeta (950 frente a 910, punto 12). Las semanas de atrás, su foto (P1212).
- **El rótulo de la historia** de la ficha dice de qué es: «Comida con la bellota, últimas 8 semanas: …» (no debajo de la bellota, donde parece de ella).
- **La proyección que cruza la siega** (P1379): cada punto se juzga con las rayas de su día, que es lo correcto, pero hay que decirlo. La gráfica marca la siega («← siega») y añade debajo una línea: «Tras la siega, lo justo es lo de un año entero: hasta la siega del año que viene.» (Iria). «Lo justo» se dibuja como escalón en ese día. Así cuatro veces más comida y «justo por ahora» se entienden juntos.
- **Una sola forma de redondear** todos los kilos de la comida, también la bellota («unos 43 kg» de una casa y «unos 30» de las demás, punto 12): la misma regla de P1440 en todas las casas.

### 17.6 La simiente que falta (impresión 3; P1538)

**P1538 · `prestar` en El común presta también simiente:** `prestar <casa que da> <casa que recibe> simiente <cultivo>` (la 900 con el cultivo, como ya hace la 903 en Una vida: grano de ese cultivo por encima de la simiente y el margen de quien da, P1067; sin dejarla en rojo). Hoy El común solo presta comida a semanas, y la comida prestada no es del cultivo que falta, así que «no le llega la simiente» era un aviso sin orden.
- **La parada** (§17.1): la casa entra en escasez de simiente (estado 1: la falta que su comida no cubre) dentro de los `pedir_simiente_dias` antes de su siembra y, tras el repaso semanal de la ayuda entre parientes (`lend_week`, paso 3), nadie se la ha prestado. Una vez por casa, cultivo y siembra. Coletilla con la casa que más tiene de ese cultivo por encima de lo suyo.
- **Fuera de esa ventana**, la línea va al bloque 2 sin cortar, con la misma coletilla.

### 17.7 «Bajo techo» (punto 7; P1539)

**P1539 · «Bajo techo» es habitable: armazón, cubierta y paredes tejidas** (tareas 5, 7 y 9; `construccion-contrato.md` §4.2). **El manteado del barro y el hogar se hacen viviendo dentro** (la secuencia aprobada con Iria, `construccion.md` §10.1), así que una cabaña a la que solo le falta el barro **sí está bajo techo**. Vivir con parientes que tienen techo también cuenta (K1, `houses_without_roof`). Es la misma definición que ya usan K1, `sin_techo` de la asamblea y la meta: la meta estaba bien; lo que contradice es el texto.
- **Cabecera:** «8 de 8 casas bajo techo (3 sin acabar)». **Tabla de las casas:** «bajo techo, sin acabar · le falta mantear el barro» en vez de «en su cabaña a medias». «A medias» queda para la que aún no tiene cubierta («en su cabaña a medias · le falta la cubierta»: esa no está bajo techo).
- **Por qué no la cabaña entera:** realista (se vivía dentro mientras se acababa) y jugable: «techo antes del invierno» es la carrera de verdad del primer año (la que mide K1); acabar el barro es trabajo de invierno, sin prisa. Pedir la cabaña entera haría la meta casi imposible para las casas de uno o dos adultos (sin ayuda, el 16 % no llegaba ni a habitable: medida de la etapa 1 en `construccion-contrato.md`) sin añadir decisión.
- **Que no quede a medias para siempre:** si una cabaña lleva `obra_parada_dias` sin barro, `obras` ya dice por qué (P1353). No hace falta más.

### 17.8 Los campos que se rechazan (punto 8; P1540)

**P1540 · El rechazo de un campo no corta el tiempo.** Una zona de campo ahorra camino (Z1: de 6,0 a 4,3 min por hora de trabajo) y ordena el monte, pero **no siembra más**: la cosecha sale de la superficie (ADR 0055: «la zona organiza y ahorra camino, pero no siembra más») y «donde caiga» trabaja el campo de la casa igual (las 865 h que vio Uxía). Esperar no cuesta nada que se pierda: no pasa la prueba 2 de §17.1. Cortar por ello sería enseñar al jugador que las paradas no importan.
- **Lo que sí cambia:** que se vea a tiempo y que se diga lo que cuesta. La línea del rechazo va al bloque 2 de las Novedades del tramo (sale en la siguiente parada, sea cual sea, no solo en la del día): «Vecius no quiere el campo 10 de la vega: le queda lejos. Sin campo propio, su gente trabaja donde caiga, con más camino.» + coletilla (P1531).
- **El consejo no da vueltas:** nunca se aconseja ofrecer un sitio a una casa con un «no» vigente a ese mismo sitio (`ZonesSystem::open_refusal`, la misma definición que el mando, P685) ni a una con el «no» seguro (`yes_chance`, como los «no» en gris de `encargo`). Si no queda ninguna: «Nadie más quiere ese campo: déjalo, quítalo («zona quitar 10») o mándalo si te siguen.»
- **`zonas` enseña lo de mañana:** tras `zona sugerir` (o cualquier orden de zona del día), `zonas` añade «Mañana se marcan: …» con lo que va en la cola (las órdenes de mañana ya las descuenta el texto, P686).
- **Un nombre por casa** en todas las pantallas: el de quien la encabeza (`head_name(house_head)`), también en las zonas («de la casa de Talavia» → «de la casa de Cilenus»).
- «(el campo de cada casa, en «monte»)» → frase nueva (Iria, §17.13).

### 17.9 Lo demás que pide regla (puntos 9–12; P1541–P1544)

- **P1541 · Una vida (punto 9).** Lo que tu persona supo hoy está en `robos` **esa misma noche** (la noche es el final del día: el 130 de quien fue a preguntar se lee al cerrar el día). Una tarea de mañana y tarde iguales se dice una vez: «preguntar donde viven los de Alto do Castro (todo el día)». **La parada va antes del plan:** al alba, primero lo que decides (perseguir o no) y después «Haces: …». Si encabezas tú, la parada habla en primera del plural («llegáis», «iríais»; Iria).
- **P1542 · El orden de las Novedades (punto 10).** Dentro de un bloque, lo de una misma historia va en el orden en que pasó (la pelea: «acabó a golpes» antes de «salió con un golpe», con `story_step` como el robo), y las fechas en orden. **«Pidió ir con los que salían» se cuenta con la salida de la partida** (el parte del día siguiente), porque la noche del robo el jugador aún puede cambiar quién va.
- **P1543 · El trueque (punto 11).** **Una fila por par** de cosas, y la flecha nombra la cosa: «10 kg de escanda → unos 6 kg de cebada · la escanda vale menos». La fila la encabeza la que más se ha movido; la inversa no se enseña.
- **P1544 · Restos (punto 12).** Las líneas de rutina del bloque 4 (abrigo, catarro, agotados) se juntan desde **dos** del mismo tipo en el mismo tramo (los bloques 1–3 siguen desde tres: ahí cada persona importa). **Una meta ofrecida enseña su avance desde el día en que se ofrece**, nunca desde la fundación: «más ganado · +44 %» antes de elegirla parece cumplida; o es un fallo de la base o la meta no debería ofrecerse (P1349 ya excluye la cumplida hoy). Antía mira cuál.

### 17.10 Cómo se ve (SV, P1346)

Cada P de este apartado se cierra con su caso en `sim/tests/guiones/se_ve/` (los nombres, de Antía):

| P | Semilla y pasos | Debe salir | No debe salir |
|---|---|---|---|
| P1535 | 23: `meta 1`, `zona sugerir`, `seguir`, `seguir hasta aviso` (26-VII-300) | «justo por ahora» y «llega a la siega» de Viriatus en la cabecera y en `despensa Viriatus` | «muy justa», «no le llega», «dos semanas» |
| P1536 | la misma | — | «Se corta el tiempo» por la comida el 26-VII ni el 28-VII |
| P1537 | la misma: `despensa Viriatus`, `grafica comida Viriatus` | la misma cifra de «lo justo» en las dos; «Tras la siega, lo justo es» | — |
| P1538 | un año malo con una casa sin simiente (la semilla la busca Antía) | la parada con «prestar … simiente …» | — |
| P1539 | 23: `meta 1`, `zona sugerir`, `seguir` (20-VI) | «bajo techo, sin acabar» | «en su cabaña a medias · le falta mantear» |
| P1540 | 23: `zona sugerir`, `zonas`, `seguir` | «Mañana se marcan»; el rechazo en Novedades del tramo con su coletilla; «la casa de Cilenus» en `zonas` | un consejo a una casa que dijo «no» a ese sitio; «Se corta el tiempo» por un campo |
| P1543 | 23, 26-VII-300: `trueque` | una fila por par | dos «baja» en el mismo par |

### 17.11 Métricas

- **CT-R1 (cero paradas vacías):** jugador pasivo (solo `seguir hasta aviso`), 20 partidas × 3 años: en cada parada de §17.1, la orden de su coletilla pasa las comprobaciones del texto. **0 paradas sin ninguna orden posible** (salvo la excepción de la 804 y los avisos graves). Juzgado.
- **CT-R2 (el ritmo):** la misma tanda: paradas por año sin contar asambleas, por tipo, año 1–2 y desde el 3.º. Sin juzgar la primera vez; **AVISO** si las de comida y simiente pasan de 4 al año desde el 3.º año (P1536). Junto, los días seguidos sin ninguna parada (Uxía vio 93): se enseña; no se fuerza a bajar, porque un castro asentado y en paz puede estar tranquilo (la pregunta 50 decide si debe tentarte más).
- **DS1–DS3 ampliados (P1535):** hoy leen la cabecera, la tabla y la barra; añaden las Novedades, la línea de la concordia y las razones de la asamblea: **0 casa-días en que una pantalla diga «no llega» y otra «llega»**, y 0 con una palabra de estado distinta de la de la despensa.
- **CC2 de nuevo** con la concordia de P1535.

### 17.12 Riesgos

- **La parada de la comida puede volver a ser ruido** en el año de la fundación, que tiene mucha escasez (§2.2 de `despensa-v2.md`: 29–36 % al mes). La guarda es CT-R2 y la cláusula «no llega a la siega»; si aun así sobra, subir a «se acaba antes de 30 días».
- **J₀ es una segunda raya.** No se enseña nunca como cifra: solo decide «llega / no llega». Si un día se ve como número, vuelven las dos voces.
- **La coletilla puede empujar:** sugerir siempre una casa que preste es casi decirle al jugador qué hacer. Se acepta porque es la que el juego ya calcula (la de más holgura) y porque Uxía, jugando de nueva, no sabía que podía hacerlo; si en la demo el director la ve como «el juego juega por mí», se quita la casa y queda «prestar <casa> Viriatus».

### 17.13 Para Iria [→ IRIA]

Frases nuevas o cambiadas (en castellano llano, de la voz del juego salvo donde se dice):
1. **La comida (P1535):** «justo por ahora (llega a la siega)»; «se acaba justo antes de la siega»; la concordia: «los de {casa} van {estado} y los de {casa} tienen de sobra»; «la siega del mijo».
2. **La gráfica (P1537):** «Tras la siega, lo justo es lo de un año entero: hasta la siega del año que viene.»; «Comida con la bellota, últimas 8 semanas».
3. **La simiente (P1538):** «A la casa de {casa} no le llega la simiente de {cultivo}. La de {casa} tiene de sobra: «prestar …».»; lo que contesta `prestar … simiente` al darla y al rechazarla (no le falta, la otra no tiene, la dejaría corta).
4. **El techo (P1539):** «bajo techo, sin acabar · le falta mantear el barro»; «{n} de {n} casas bajo techo ({n} sin acabar)»; «bajo techo (con sus parientes)» si hace falta.
5. **Los campos (P1540):** «Sin campo propio, su gente trabaja donde caiga, con más camino.»; «Nadie más quiere ese campo: déjalo, quítalo («zona quitar {n}») o mándalo si te siguen.»; «Mañana se marcan: …»; y la frase que sustituye a «(el campo de cada casa, en «monte»)».
6. **El trueque (P1543):** «{cosa} vale menos» / «vale más».
7. **Una vida (P1541):** la parada de tu propio robo en primera del plural.
8. **El robo** (en ADR 0063 §21.25): la parada de la 804 y su marca en `robos`.

### 17.14 Para Antía, por orden (los 12 puntos de la QA 4)

Prioridad por lo que más se nota al jugar el primer año; entre paréntesis, la P y dónde está la regla.

1. **Punto 5, la comida con una palabra y sin el corte de P522** (P1535, P1536; §17.3–§17.4). Lo primero: es lo que Uxía ve en la cabecera nada más llegar. `larder_header`, la barra, los avisos del parte, `concord_cause_words` y la condición de `kUnevenHunger` (S × 1,05), la luz de `food_light`; quitar los cortes `kFoodLow` de P522 y poner el de escasez sin llegar. DS1–DS3 ampliados y CC2.
2. **Punto 6 y los kilos del 12, «lo justo» una cifra** (P1537; §17.5). Ficha, gráfica, tabla, «← hoy», rótulo de la historia, nota de la siega en la proyección, redondeo único de la bellota.
3. **Punto 2, la 804 corta y queda en `robos`** (P1532; ADR 0063 §21.25).
4. **Punto 4, la parada del caso solo con el caso abierto; «se lo reclama»** (P1534; ADR 0063 §21.25).
5. **Punto 1, una persona en una sola partida** (P1533; ADR 0063 §21.25).
6. **La tabla de paradas y la coletilla** (P1530, P1531; §17.1–§17.2), con CT-R1 y CT-R2. Incluye la parada de la simiente y `prestar … simiente` (P1538; §17.6).
7. **Punto 7, «bajo techo, sin acabar»** (P1539; §17.7). Solo texto.
8. **Punto 8, las zonas** (P1540; §17.8): el rechazo en el tramo, el consejo sin «no», «Mañana se marcan», el nombre de la casa, la coletilla con nombres.
9. **Punto 9, Una vida** (P1541; §17.9).
10. **Punto 10, el orden de las Novedades** (P1542; §17.9).
11. **Punto 11, el trueque** (P1543; §17.9).
12. **Punto 3, `ir-a-por` en la parada con `res-vista`** (ADR 0063 §21.25, sin regla nueva: P686) y **los restos del 12** (P1544).

Cada uno con su SV (§17.10).

### 17.15 Palabras, de Iria (25-12-2026)

_Registro del texto: de tú, corto, sin cifras de más, sin nombrar a quien el castro no sabe. Las órdenes, tal cual se teclean, entre comillas bajas. Nada que vetar en las reglas: «bajo techo» con el barro por mantear es fiel a cómo se vivía una cabaña de entramado mientras se acababa ([RECONSTRUCCIÓN], analogía etnográfica ya aceptada en `construccion.md` §10.1)._

**1. La comida (P1535).**
- Cláusula: «justo por ahora (llega a la siega)». Sin la cláusula, nunca se pone «llega».
- Si no llega: «se acaba a {primeros|mediados|finales} de {mes}»; con la fecha tras la siega: «se acaba justo antes de la siega».
- Cabecera: «Comida: {estado} · {n} casa(s) {estado} ({casa}, llega a la siega)». Con varias, separadas por «;».
- Concordia: «Los de {casa} van {justos por ahora | en escasez} y los de {casa} tienen de sobra.» Con «no llega»: «A los de {casa} no les llega hasta la siega y los de {casa} tienen de sobra.»
- Horizonte que no es el cereal de invierno: «la siega del mijo» (y «la del año que viene», P1295).

**2. La gráfica (P1537).** «Tras la siega, lo justo es ya lo de un año entero, hasta la siega siguiente.» Rótulo: «Comida con la bellota, últimas 8 semanas:». Marca: «← siega».

**3. La simiente (P1538).**
- Parada y bloque 2: «A la casa de {casa} no le llega la simiente de {cultivo}. La de {casa} tiene de sobra: «prestar {casa} {casa} simiente {cultivo}».»
- Sin nadie con sobra: «A la casa de {casa} no le llega la simiente de {cultivo}, y nadie tiene de sobra. Sembrará menos.» (sin coletilla; no es parada, P1530 prueba 1).
- Respuestas de `prestar … simiente`: al darla, «La casa de {casa} presta simiente de {cultivo} a la de {casa}: la devolverá de la siega.»; no le falta, «A la casa de {casa} no le falta simiente de {cultivo}.»; la otra no tiene, «La casa de {casa} no tiene simiente de {cultivo} de sobra.»; la dejaría corta, «Si la presta, la casa de {casa} se queda corta para su propia siembra.»; fuera de tiempo, «Ya no es tiempo de sembrar {cultivo}.»

**4. El techo (P1539).** Tabla: «bajo techo, sin acabar · le falta mantear el barro» (o «· le falta el hogar»). La que no tiene cubierta: «en su cabaña a medias · le falta la cubierta». Cabecera: «{n} de {n} casas bajo techo ({n} sin acabar)». Con parientes: «bajo techo, con sus parientes».

**5. Los campos (P1540).**
- Rechazo: «{casa} no quiere el campo {n} de {sitio}: le queda lejos. Sin campo propio, su gente trabaja donde caiga, con más camino.» + «Ofréceselo a la casa de {casa}: «zona ofrecer {n} {casa}».»
- Sin nadie: «Nadie más quiere ese campo. Déjalo, quítalo («zona quitar {n}») o mándalo, si te siguen.»
- `zonas`: «Mañana se marcan: {lista}.»
- Sustituye a «(el campo de cada casa, en «monte»)»: «(cada casa trabaja su campo; dónde está, en «monte»)».

**6. El trueque (P1543).** «la {cosa} vale menos» / «la {cosa} vale más» (con el artículo de la cosa: «el mijo vale más»).

**7. Una vida (P1541, QA 4 punto 9).**
- Parada de tu robo, si encabezas, en primera del plural: «ya: casi seguro que llegáis tarde; si los alcanzáis, iríais {n} contra {n}.» · «juntar: salís más tarde, pero más.» · «dejar: no salís.» Si no encabezas, se queda en tercera («llegan», «irían»).
- La tarea de todo el día: «Hoy has hecho: preguntar donde viven los de {fuera} (todo el día) · cuidar.»
- La vuelta de preguntar, esa misma noche en `robos` con la fecha de hoy; sin cambio de frase.

**8. La parada del caso cerrada el mismo día (QA 4 punto 4, P1534).** En las Novedades, en el orden de la historia: «La vieron entre el ganado de {fuera}, y la devolvieron.» Con reclamación anterior: «vuelve a reclamárselo»; sin ella: «se lo reclama». Lo del robo, entero, en ADR 0063 §21.26.

### 17.16 Cómo queda programado (Antía, 25-12-2026, rama `claude/qa4-comida`)

_Lo de §17.14 que no es del robo (puntos 5–12 y la tabla de paradas). Los puntos 1–4, la parada del caso, la 804 y lo del robo de los puntos 9 y 10 (lo de hoy en `robos` esa misma noche, la parada antes del plan, la primera del plural, «pidió ir» con la salida y las fechas de una historia de robo) quedan para la instancia de la 804b._

**La comida con una sola palabra (P1535, P1536).**
- **Una sola regla de «llega a la siega»:** `LarderHouse::reaches_harvest()`: la comida con la bellota cubre J₀ (`food_reach`: lo justo hasta la siega sin el suelo de `dias_minimos_comida` cuando quedan menos de esos días; más lejos, J₀ = J). J₀ no se enseña nunca. La fecha de «se acaba …» es `days_left()` (la cantidad entre la flecha que baja; sin flecha que baje, a ración entera), también una sola definición; si cae tras la siega, «se acaba justo antes de la siega».
- **Quién la lee:** la cabecera (`Comida: sobra · 1 casa justa por ahora (Viriatus, llega a la siega).`, agrupada por estado de peor a mejor, con «; » entre casas), la ficha, la tabla, los avisos del parte (el de «no le llega la comida hasta la siega» solo si no llega; el de la escasez dice «está en escasez, pero llega a la siega» o «… y no le llega»), la concordia y la luz de las charlas (`food_light`: rojo solo si no llega). La línea de la ración ya no dice que no llega: «racionan y tiran de la bellota, por si no llegan a la siega».
- **El corte (P1536):** `LifeSystem::food_cuts` (sigue en `common_cuts`, así que lo ven el texto, Unreal y R1): escasez y no llega, una vez por casa cada `aviso_comida_rearme`; otra si quedan menos de `aviso_comida_dias_ultimo` días y nadie le ha prestado desde el primero. Solo si hay una orden que pase (P1530, prueba 1). `aviso_comida_dias` (P522) se quita de `vida.json`, del cargador y del validador.
- **La concordia** (`kUnevenHunger`): «sobra» es S × (1 + `histeresis`), con S = `trade_rules::spare_line`. Las palabras, de Iria; en un parte de otro día (el suceso 111 de una tirada larga) no se lee el estado de hoy: «los de X andan cortos de comida y los de Y tienen de sobra» [→ IRIA].
- **El caso de Uxía (semilla 23, 26-VII-300):** ningún corte; cabecera, concordia, ficha y gráfica dicen «justo por ahora · llega a la siega» (`se_ve/comida_una_palabra`, `comida_sin_corte`). Un corte de verdad, con su orden, en `se_ve/comida_corte` (semilla 5, Medamus).

**«Lo justo», una cifra (P1537).** «Comida» en kilos es ahora con la bellota (`LarderSystem::food_kg`; sin ella, `grain_kg`), y lo justo, el margen y las rayas en esos mismos kilos (`outside_comida` ya solo es la leche y lo del monte). Así la ficha dice «Comida unos 43 kg con la bellota … lo justo: unos 44 kg» y la gráfica «lo justo hoy: unos 44 kg» (las dos de `said_food`); «← hoy» es la cifra de la tarjeta (la de la casa, o la suma de la tabla para el castro: 1100 y 1100); la tabla lleva «Comida (con la bellota)» y el castro «unos 1100 kg con la bellota (205 kg de bellota)»; el volcado añade `bellota_kg` y `llega_a_la_siega`. La historia de la ficha se llama «Comida con la bellota, últimas 8 semanas:» y la previsión marca «← siega» y añade la línea de Iria. **El redondeo de la bellota** («unos 43 kg» frente a «unos 30 kg») no es un fallo: es la confianza de cada casa (37a: dos cifras desde «bastante afinados», una por debajo), la misma regla en todas; se deja.

**La tabla de paradas y la orden al lado (P1530, P1531, P1538).** Una sola definición de lo que se le puede pedir a una casa: `FoodSystem::lend_can` (la 900, el texto al escribirla y la coletilla), `lend_suggestion` (la casa con más que dar), `reserve_possible` (la 901) e `in_seed_ask_window`. La coletilla la escribe `TextGame::food_hint`, con nombres (el número solo si dos cabezas se llaman igual: «prestar Burnus 74 simiente habas»). Las líneas del bloque 2 de comida y simiente llevan la misma orden; sin nadie que preste, «…, y nadie tiene de sobra. Sembrará menos.». `prestar <da> <recibe> simiente <cultivo>` es la 900 con p2 = cultivo + 1 (`loan_value::kOrderedSeed`), con las cinco respuestas de Iria; la casa puede decir que no, como en la 900 de comida (la frase al dar la orden, «Mañana se lo pides … Puede decir que no.», es [→ IRIA]). La parada de la simiente sale el día del repaso semanal, una vez por casa, cultivo y siembra (`se_ve/prestar_simiente`, semilla 35).

**«Bajo techo, sin acabar» (P1539).** La tabla de las casas dice «bajo techo, sin acabar · la cubierta aguanta; le falta mantear el barro» y la meta «8 de 8 casas bajo techo (3 sin acabar)» (`se_ve/techo_sin_acabar`). La noche de Una vida: «Duermes bajo techo, en la cabaña sin acabar» [→ IRIA].

**Los campos (P1540).** El rechazo va al bloque 2 con lo que cuesta y a quién ofrecerlo («Ofréceselo a la casa de X: «zona ofrecer 10 X».»), nunca a una casa que dijo que no a un campo de ese sitio ni con el «no» seguro (`ZonesSystem::house_to_offer`); si no queda nadie, la frase de Iria. `zonas` dice «Mañana se marcan: …»; las casas se llaman por quien las encabeza; la coletilla nueva de «(el campo de cada casa, en «monte»)». No corta (`se_ve/zonas_rechazo`: en la semilla 23 las cuatro casas sin campo dicen que no a la vega, así que el consejo es «Nadie más quiere ese campo»).

**Lo demás (P1541–P1544).** «Hoy has hecho: pastorear (todo el día) · descansar.» (`se_ve/vida_todo_el_dia`). Una pelea que no es robo es una historia en las Novedades: lo dicho, «acabó a golpes» y después la herida (`se_ve/pelea_orden`). El trueque, una fila por par, encabezada por la que se movió (o por el grano del castro) y con la cosa nombrada: «la escanda vale menos», «las habas valen menos» (`se_ve/trueque_pares`). El bloque 4 junta desde dos (`se_ve/novedades_dos`). **La meta «más ganado»** era un fallo de la base al enseñarla: compara cabezas por boca tras la matanza con las del otoño pasado, y antes de la matanza del año entran los partos de la primavera (+44 %); ahora, hasta la matanza, dice «se cuenta tras la matanza (la meta: +8 % …)» [→ IRIA] (`se_ve/meta_ganado`).

**Cifras.**
- **CT-R1** (`galsim_life_criteria --ritmo`, 20 × 3 años, pasivo; sobre main con colocar, el duelo y la QA 4 del robo): 36 paradas con orden al lado, las 36 órdenes probadas en una copia pasan; 0 paradas de comida o simiente sin orden. **Cumple.**
- **CT-R2** (la misma tanda; sin asambleas): 3,48 paradas al año en los años 1–2 y 4,05 desde el 3.º. Comida 0,78 y 0,20; simiente 0,03 y 0. En el año de la fundación, 2 paradas por comida y 1 por simiente en 20 partidas (0,10 y 0,05 por partida): el riesgo de §17.12 no se da. Robo 0,70 y 0,75, caso del robo 0,12 y 0, golpes 0,03 y 0,10, muerte 1,25 y 1,40, mal de pecho 0,47 y 0,45, monte 0 y 1,15, otras (el solar de colocar) 0,10 y 0. Días seguidos sin parada: 93 como mucho (833 sin contar las asambleas: un castro asentado y en paz puede pasar más de dos años sin nada que decidir; es la pregunta 50). Sin AVISO. El segundo corte de una casa nunca llega al día siguiente del primero (necesita `aviso_comida_dias_ultimo` días entre los dos).
- **DS1–DS3 ampliados** (`--ds`, 20 × 2 años): 0 contradicciones de «llega»/«no llega» con la regla en 43 922 cosas dichas (cabecera, concordia, novedades), 0 palabras distintas de la de la tabla, 0 casas en escasez o justo por ahora sin nombrar. Las razones de la asamblea («esto nos ayuda a llegar a la cosecha») no dicen si una casa llega: no entran.
- **CC2** (`galsim_prestige_criteria --concordia 100`, debug, también sobre main juntado): buena **62 %**, tensa **33 %**, mala **6 %** (antes, el 22-12: 54/39/7; pide 50–80, 15–40, ≤ 10). **Cumple.** Con la sobra a S × 1,05, «comen desiguales» sale menos y la concordia es algo mejor.
- **R1** (`galsim_life_criteria`, 20 × 2 años): 6,9 días con corte al año (de 4,5 a 9,5); casas en escasez que no llegan 20, simiente 0, en 40 años de partida. Sigue bajo el suelo de 8 (ya lo estaba, sin juzgar hasta los dilemas); el tope de 20 cumple.
- **Pruebas (sobre main con colocar, el duelo y la QA 4 del robo, `fe40e31`):** ctest debug 123 de 123 y `galsim_tests` debug 488 de 488; ctest sanitize sin `galsim_tests` 123 de 123 y `galsim_tests` sanitize de los archivos que toca esta rama (vida, despensa, comida, oro, habilidades, prestigio, zonas, texto de Una vida y del parte) en verde, sin avisos de los detectores (el sanitize completo de `galsim_tests` pasa de dos horas con la máquina compartida: lo hace la CI). `validar_datos.py`, válidos. **Huellas de oro:** lo de la QA 4 no cambia ninguna (sin mando ni despensa no se lee nada nuevo; la concordia solo cuenta con el mando). Al juntar con main: «Hoy has hecho … (todo el día)» y la pelea como historia (`kInsideStory`) ya venían de la QA 4 del robo y se quedan las suyas; la semilla de la charla con los alcanzados es la 51 de main; `robo.txt` y `robo_llevar.txt` llevan «papel 59 avisa» (la concordia nueva cambia cuándo sale el suceso 111, y con él el sorteo de la persecución); `se_ve/robo_perdido` juega cuatro «seguir hasta aviso» en vez de catorce (sin los cortes de P522 llegaba a más de un año del caso); `se_ve/prestar_simiente` da la orden dos días después de la parada (el día de la parada la casa de Burnus dice que no, también válido). `c_game.h`: `GALSIM_WARNING_FOOD_LOW` dice lo nuevo y `GALSIM_WARNING_SEED_LOW` es la causa 16 (son códigos de corte del núcleo; no hace falta la 105).

**Riesgos.** La plantilla de charla «A {los_de} no les llega hasta la siega. Lo dicen ellos mismos.» no tiene condición: puede decirlo de una casa que llega (`charla.json` se genera desde el banco; pide «si: comida_no_llega» a Iria y Roi). Los volcados de la maqueta (`tools/render/interfaz_kit/despensa_volcado_*.json`) ya no son los de hoy (la comida va con la bellota): Xoán los rehace con `guion_despensa.txt`.

**Dictamen de Iria sobre las frases [→ IRIA] (25-12-2026).** Ningún anacronismo; sin veto. Todas pasan salvo dos retoques de estilo (baja):
- Pasan tal cual: la parada («está en escasez y no le llega la comida hasta la siega»), «racionan y tiran de la bellota, por si no llegan a la siega» (la bellota como recurso de carestía es coherente con la biblia: complemento constante [CONSENSO arqueobotánico], su peso en Estrabón III 3, 7 [DEBATIDO]), «está en escasez, pero llega» y su versión de Una vida, «andan cortos de comida» (bien que no lea el estado de hoy), «Duermes bajo techo, en la cabaña sin acabar», «que preste simiente de …», «se cuenta tras la matanza (la meta: …)» (la matanza de otoño es la de la biblia; el porcentaje es voz del organizador, no de los personajes, y vale) y «todas las casas llegan a la siega».
- Retoque 1 (`larder_text.cpp:798`): «… con la bellota (N kg de bellota)» repite la palabra; propongo «… (de ellos, N kg de bellota)».
- Retoque 2 (`larder_text.cpp:788`): la columna «Comida (con la bellota)» convive con otra «Bellota»; si esta es la misma bellota ya sumada, conviene rotularla «de ella, bellota» o quitarla para que nadie la sume dos veces. Si es otra cosa (la que no cabe), dilo en el rótulo.
- Banco: la plantilla 2c-3 «A {los_de} no les llega hasta la siega» lleva ya `si: comida_no_llega` (la condición existe, §tabla de condiciones). Falta pasar el generador (Antía).

**Dictamen de Iria sobre las frases de la despensa tras los retoques (26-12-2026).** Sin veto.
- Columna «De ella, bellota» y «unos 2500 kg (de ellos, 119 kg de bellota)» (`larder_text.cpp:788`, `:798`): **aptas**; son mis retoques de arriba, bien aplicados.
- Maqueta de Xoán, tarjeta Comida «unos 6300 kg con la bellota»: **apta** (sale de la misma fila «Castro»).
- Nota de la maqueta «La comida lleva dentro la bellota; la leche y lo del monte van aparte.» (baja): **apta con cambio**; «lleva dentro» se lee como si la bellota estuviera dentro de otro alimento. Frase: «En la comida va ya contada la bellota; la leche y lo del monte van aparte.»

## Novedades juntadas (P1643): frases de Iria

Siguen el molde de `join_news` (`news_text.cpp`): la fecha de `when_from_to` delante, el cuerpo en plural y, tras los dos puntos, las casas como `the_houses` («las casas de A, B y C»; con más de tres, «las casas de A, B, C y N más», N en cifra como en `join_news`). Nombres con número solo si hay dos iguales. Ninguna cifra de comida: solo la palabra de estado y «la siega».

| Línea de hoy | Juntada (3 o más casas en el parte) | Misma casa varias veces |
|---|---|---|
| «La casa de A está en escasez y no le llega la comida hasta {siega}.» (`larder_text.cpp`, `kWarnScarce`) | «{fechas}, están en escasez y no les llega la comida hasta {siega}: las casas de A, B y C.» · con 4: «…: las casas de A, B, C y D.» · muchas: «…: las casas de A, B, C y 3 más.» | la línea de siempre con la última fecha y « (dos veces)», « (tres veces)», « (cuatro veces)»…; desde diez, « (N veces)» en cifra |
| «A la casa de A no le llega la simiente de {cultivos} para la siembra.» (`kWarnSeed`) | «{fechas}, no les llega la simiente para la siembra: las casas de A, B y C.» (sin cultivos: cada casa puede faltarle uno distinto; si es el mismo para todas, «…la simiente de {cultivo} para la siembra: …») · con 4 y muchas, igual que arriba | igual: « (dos veces)»… La coletilla de la orden que pasa (`food_hint`) o «y nadie tiene de sobra. Sembrará menos.» no se junta: la línea con coletilla sale sola |
| «La casa de A buscó quien le diera grano, y nadie tenía de sobra.» / «… a cambio de {su X}, y nadie quiso.» (`trade_text.cpp`) | Las dos salidas en una: «{fechas}, buscaron quien les diera grano y no lo encontraron: las casas de A, B y C.» Si todas son la misma salida: «…y nadie tenía de sobra: …» o «…y nadie quiso lo que daban a cambio: …» | « (dos veces)»…; si una vez fue «nadie tenía» y otra «nadie quiso», vale la última |
| «La casa de A pidió grano a sus parientes y nadie le dio.» (`debts_text.cpp`) | «{fechas}, pidieron grano a sus parientes y nadie les dio: las casas de A, B y C.» | « (dos veces)»… |

Notas:
- Las veces van entre paréntesis al final, antes del punto: «La casa de A pidió grano a sus parientes y nadie le dio (tres veces).» No «esta estación»: el parte ya dice el tramo con la fecha.
- Números en letra hasta nueve («dos», «tres»… «nueve»), como `number_word`; desde diez, en cifra.
- El rumor («Se dice que…») no se junta con lo sabido: si hay de las dos, dos líneas («{fechas}, se dice que están en escasez…: las casas de …»).
- Escasez «pero llega a {siega}» no entra en P1643 (no es «no llega»); si se juntara: «{fechas}, están en escasez, pero llegan a {siega}: las casas de …».
