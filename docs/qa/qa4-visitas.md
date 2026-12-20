# QA 4 de Una vida: las visitas tras la QA 3 (ADR 0070, `conversacion.md` §12.16–§12.18)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 20-12-2026 · **Versión:** `main` en 07cbaf3 · Solo en la nube, compilado en `build/uxia` (debug) y `build/uxia-rel` (criterios).

## Qué he jugado

- **Los guiones** `visita.txt` (semilla 42, Comea) y `robo_vida.txt` (semilla 9, Veroblius). Los dos acaban bien, y `ctest -R "texto_visita|texto_robo_vida|texto_vida"` pasa.
- **Reburra** (semilla 42, `elegir 3`, `dias 290`) y 50 días más de invierno.
- **Partidas largas respondiendo siempre que sí** a «Mañana iré a verlo/verla/verlos» (y en primavera, también a «una mano»). Las jugué con un guion automático: `seguir`, `seguir`, `seguir`, `dormir` cada día.
  - Invierno (`dias 270`–`280` más 60–70 días): semillas 1–28, con la persona 1, la 2 o la 3 de la elección.
  - Primavera (`dias 20` más 70 días): semillas 3, 5, 7, 9, 11 y 42.
  - En total, unas 70 partidas.
- **El corte antes de salir** (29-III de `visita.txt`) con `seguir`, `hacer cuidar`, `descansar`, `dormir` (una y dos veces), `esperar noche` (dado en el corte y dado por la mañana) y `hasta-que-acabe`.
- **Guardar y cargar** en ese corte (`guardar`, `fin`, `--cargar`) con tres continuaciones: seguir, `hacer cuidar` y `dormir dormir`.
- **La muerte de una criatura** leída por su madre (semilla 4, `llevar Abana`, madre de Cilenus) y contada a otras casas.

Los guiones que reproducen cada hallazgo están en `docs/qa/qa4-visitas/`. Se juegan con `galsim_texto --seed N --modo vida --guion docs/qa/qa4-visitas/<archivo>`; la primera línea de cada archivo dice la semilla.

## Criterios (`galsim_life_criteria --charla --comprobar`, release, 20 semillas × 2 años)

Sale `EXIT 0` y «CUMPLE CH1-CH4, CH12, CT7-CT9, CT14-CT31».

| Código | Cifra | Juicio |
|---|---|---|
| VV1 | **0,03** visitas que vienen por semana (verano 0,01, invierno 0,02): en cama 24, nacimiento 3, luto 8, convalecencia 22 (a verla a ella, 9); con charla con tema, 21 | Sin juzgar (P1216). En `main` me dijisteis 0,02 |
| CH12 | Media **2,16**; verano 2,87, invierno 2,50 | Cumple hasta M2b (P1052) |
| CH12c | Media **2,50**; verano 3,11, invierno 2,94 (11 de 23 personas llevadas) | Sin juzgar |
| CH12-no | Media 2,48; verano 3,29, invierno 2,78 | Sin juzgar |
| CH4 | **1,61** inesperadas cada 7 días | Cumple (1,5–4 hasta M2b). Está a 0,01 del aviso de 1,6 (P1218), por debajo del 1,66 que me pasasteis |
| VV2, CT30 ampliado, P1164, P1165 | 0 en todo; P1164: 5 en balde al alba y 1 de noche | Cumplen, pero mira Q4-1: P1164 no ve el caso en que el texto dice «no vas» y vas |
| P1210 | 0 anulados sin línea | Sin juzgar |

## Hallazgos

No ha habido ningún cuelgue ni ningún hueco `{…}`, y guardar y cargar en el corte de la visita da el mismo texto, línea a línea, con las tres continuaciones. Hay un crítico: el texto dice lo contrario de lo que pasa cuando una calentura se cruza con la obra prometida.

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| Q4-1 | **Crítico** | Calentura y obra prometida: «No has podido ir» la noche en que fuiste; «Con esta calentura no vas» y trabajas en la obra con fiebre | @Antía |
| Q4-2 | Medio | Obra en balde: el alba dice «Vas a la obra…» y debajo «no hay en qué ayudar»; o «no hay en qué ayudar» y «Haces: construir» | @Antía, @Iria |
| Q4-3 | Medio | Lo que va en balde se cobra: «Hoy has dejado sin hacer: …» y reproches en casa | @Antía, @Roi |
| Q4-4 | Medio | Dos «Mañana iré…» para la misma velada: la segunda se acepta y se pierde sin decir nada | @Antía, @Roi |
| Q4-5 | Medio | A la madre se le muere su criatura y el parte dice «Muere Cilenus.», sin más | @Antía, @Iria |
| Q4-6 | Medio | Pide ayuda «en casa» alguien de otra casa que no está contigo | @Antía |
| Q4-7 | Medio | La madre cuenta la muerte de su hijo como un chisme: «Cilenus, el pequeño de la madre, ha muerto.» | @Iria, @Antía |
| Q4-8 | Medio | Anderca habla de sí misma en tercera persona; «Pasaré por su casa» dicho a alguien de esa casa | @Antía, @Iria |
| Q4-9 | Medio | «Sin nombre [159] [159]» en la lista de quién está contigo el día de un parto | @Antía |
| Q4-10 | Medio | Reburra recién parida: ninguna visita en los 40 días (la «prueba buena» de §12.16) | @Roi |
| Q4-11 | Bajo | Visita prometida para el día de asamblea: el alba no avisa y la pista dice «Para quedarte en casa» | @Antía, @Roi |
| Q4-12 | Bajo | «con Deocena [66] …, con Deocena en brazos»: mismo nombre que la anfitriona y falta la «y» | @Antía |
| Q4-13 | Bajo | «Viene» con mayúscula a mitad de línea | @Antía |
| Q4-14 | Bajo | La llegada y la compañía repiten lo mismo: «… a ver a la criatura.» / «Venía a ver a la criatura.» | @Iria |
| Q4-15 | Bajo | `dormir` en el corte: «dejas: reunirse en casa», cuando lo que dejas es la visita | @Antía |
| Q4-16 | Bajo | La pista del corte unas veces dice «hacer cuidar» y otras «descansar» con la misma tarea esperada | @Antía |
| Q4-17 | Bajo | «Deocena… está muy mal. Los suyos no se separan de ella.» el día en que ella charla contigo en la asamblea | @Antía |
| Q4-18 | Bajo | Respuestas que empiezan en «2» cuando falta la 1 (P1165) | @Antía |

### Q4-1 · Crítico · Calentura y obra prometida

**Reproducir:** `galsim_texto --seed 11 --modo vida --guion docs/qa/qa4-visitas/q4-1-calentura-obra.txt` (Medama, `elegir 2`, `dias 20`, sí a todas las «una mano»).

- **12-V:** Acca, de la casa de Adronus: «El montón de brezo se ha quedado en nada.» → «Mañana os echo una mano».
- **13-V:**
  - El alba dice «(Vas a la obra de los de Adronus. Para quedarte: hacer moler.)», con «Estás en el castro, con … Adronus [78] (Construir) … Haces: construir». Por la tarde, Deocena: «Ya tenemos la puerta…» → «Mañana os echo una mano».
  - Por la noche: «Hoy has hecho: **construir** · acarrear · cuidar», «Has cogido un catarro.» y **«No has podido ir a la obra de los de Adronus: te ha subido la calentura.»**, más «Hoy has dejado sin hacer: moler.».
- **14-V:** «Se esperaba de ti: descansar en casa.», **«Con esta calentura no vas a ir a la obra de los de Andergus.»**, «Tienes calentura: deberías quedarte en casa.», pero también «Estás en el castro … **Haces: construir**», y por la noche «Hoy has hecho: construir · descansar · descansar».

**Lo que esperaba:**
- El 13, «Has echado una mano en la obra de los de Adronus, como dijiste.»: la obra se hizo por la mañana y el catarro llegó esa noche.
- El 14, que se quedara en casa, porque el alba dice que no va.

**Lo que sale:**
- La comprobación de en balde de la noche lee la calentura que aún no había cuando trabajó.
- El alba anuncia en balde, pero la orden de ir a la obra sigue viva por la mañana: trabaja con fiebre.
- Es justo lo que P1164 quería quitar («lo que el texto afirma antes de que pase, o pasa, o se explica»), y los criterios de P1164 no lo ven porque solo cuentan las líneas.

### Q4-2 · Medio · Obra en balde, dicha a medias

- **Semilla 3, Clutamus** (`q4-2-obra-balde-alba.txt`). El 22-V, Comea: «los de Arquius se han quedado sin brezo» → «Mañana iré a echarles una mano». El 23-V, el alba dice tres cosas seguidas:
  - «(Vas a la obra de los de Arquius, el mayor. Para quedarte: hacer acarrear.)»
  - «En la obra de los de Arquius, el mayor, no hay en qué ayudar: hoy no se trabaja en ella.»
  - «Vuelves a lo tuyo.»

  Con P1164, el «Vas…» no debería salir. Además el motivo no es «hoy no se trabaja en ella»: es la falta de brezo, que es justo de lo que se hablaba. Arquius [17] está en el castro construyendo esa misma mañana.
- **Semilla 42, Alluquius** (`q4-3-obra-balde-construye.txt`). El 18-V sale «En la obra de los de Veroblius no hay en qué ayudar: hoy no se trabaja en ella.», sin «Vuelves a lo tuyo», con «Haces: construir» en el castro y «Se esperaba de ti: descansar en casa». Esa noche, «Hoy has hecho: construir · …».
- **Esperaba:** en balde dicho solo como en balde, con el motivo real (@Iria: falta la variante «sin material», ya prevista en P1164), y volver a la tarea de casa.

### Q4-3 · Medio · Lo que va en balde se cobra

P1141 y P1164 dicen «en balde, sin coste ni reproche». Lo que sale:

- **Calentura** (semilla 5, Comea, `q4-4-calentura-visita.txt`). El 13-I por la noche:
  - «No has podido ir a ver a Reburrus: te ha subido la calentura.», con la velada en casa («reunirse en casa (dejas cuidar)»).
  - Y además **«Hoy has dejado sin hacer: cuidar.»**
- **Obra sin brezo** (semilla 3, el mismo 23-V de Q4-2): «Hoy has dejado sin hacer: acarrear.».
- **Día de asamblea** (`visita.txt`). El 21-VI sale «En casa de los de Vecius no hay nadie. Vuelves a casa.» (bien), pero el 23-VI Andergus: **«Anteayer por la noche te esperamos con la faena y no viniste.»**.
- **Esperaba:** que, al volver de una visita en balde, la persona hiciera lo que tocaba (cuidar, o ir al castro el día de asamblea) o que no se le cobrara.

### Q4-4 · Medio · Dos visitas para la misma velada

**Reproducir:** `galsim_texto --seed 42 --modo vida --pruebas --guion docs/qa/qa4-visitas/q4-5-dos-visitas.txt` (Reburra).

- El 21-XII, en la asamblea, dice «Mañana iré a verla.» (Deocena) y, por la tarde, «Mañana iré a veros.» (la casa de Boutius, por el parto de Anderca). Las dos respuestas salen con «Le dices: …».
- En `sabes` solo está la de Deocena. El 22-XII va a casa de Deocena, y de la casa de Boutius no se dice nada: ni en balde, ni rota, ni cumplida.
- Con Alluquius (semilla 42, persona 1), dos promesas en días distintos a la misma casa sí funcionan.
- **Esperaba:** que la segunda respuesta no se ofrezca si esa velada ya tiene visita (o que salga «Cuando pueda, iré.»). Si no, que se diga por la noche.

### Q4-5 · Medio · La madre y la muerte de su criatura

**Reproducir:** `galsim_texto --seed 4 --modo vida --guion docs/qa/qa4-visitas/q4-7-muerte-madre.txt` (`llevar Abana`, `dias 290`).

- Abana es la madre de Cilenus [155], de menos de un año. El 11-I por la noche, la única línea es **«Muere Cilenus.»** (`person_mode.cpp`, el mismo texto que para cualquier muerte).
- Al día siguiente sigue «Haces: moler» y nadie le dice nada en 10 días. El 22-I llega la primera visita del luto («Viene Boutius… a estar con vosotros. Boutius: «Lo siento mucho.»»): eso sí funciona.
- `muerte_criatura_propia` no sale nunca en lo que he jugado:
  - nadie le cuenta a una madre que su hijo ha muerto, y está bien que no;
  - la línea de la noche no la usa;
  - en el código (`talk_text.cpp`), solo sustituye al texto 3 de 3d («… pequeñ{o|a} de {madre} …»). Si a la madre le tocara otro texto de 3d, oiría «Abana ha perdido a su criatura.» o «Abana no habla con nadie. Ha perdido a Cilenus.». Esto no lo he visto jugando; lo digo leyendo el código.
- **Esperaba:** para su madre, su padre o un hermano, la línea de la noche con la forma de Iria («Ha muerto Cilenus, tu pequeño.»). Y que las otras frases de 3d no se le digan nunca a esa familia.

### Q4-6 · Medio · Ayuda pedida por quien no está

**Reproducir:** `galsim_texto --seed 24 --modo vida --guion docs/qa/qa4-visitas/q4-6-ayuda-ausente.txt` (Ammia).

- El 28-XII por la mañana: «Estás en casa, con Burnus, Cilenus, Boutius, Mearus, Toutonus.» y debajo **«Se te acerca Cloutia [90]: «¿Me echas una mano con moler?» (hacer moler en casa)»**.
- Cloutia es su hermana, de la casa de Aucalus, y está moliendo en su propia casa. La víspera había venido de visita.
- En `help_candidates` (`life.cpp`) se compara solo el lugar (`theirs->place != here->place`), y «casa» es el mismo código para todas las casas. Con lazo de parentesco, alguien en su casa cuenta como si estuviera en la tuya.
- **Esperaba:** solo quien está de verdad en tu casa.

### Q4-7 · Medio · La madre cuenta la muerte de su hijo como un chisme

`galsim_texto --seed 4 --modo vida --guion docs/qa/qa4-visitas/q4-8-pequeno-de-la-madre.txt` (Cloutia). El 16-I, en el bosque:

- **Abana [88], la madre:** «Cilenus, el pequeño de la madre, ha muerto.». Es la frase de Q3-12 que se arregló en el parte, pero sigue en el texto 3 de 3d cuando habla la madre: el código deja «el texto del banco» y `{madre}` acaba en «la madre».
- Las respuestas son «Lo siento mucho / Mañana iré a veros / ¿Qué ha pasado?». La 2 está bien, porque a la madre se le dice «a veros».
- **Semilla 42, Alluquius:** el padre, Boutius, dice «Ha muerto Viriatus. Tan pequeño.»
- **Semilla 12:** «Ha muerto Ammia. Tan pequeña.», en boca de Arquius, de esa casa.
- **Propuesta (@Iria, @Roi):**
  - que el padre, la madre y los hermanos no salgan como quien cuenta 3d;
  - o que tengan una variante propia, sobria y en primera persona («Hemos perdido a Cilenus.»).

### Q4-8 · Medio · Hablar de uno mismo en tercera persona

- **Semilla 42, Reburra** (`q4-5-dos-visitas.txt`), 21-XII: **Anderca [65]: «En la casa de Boutius hay una boca más: Anderca ha tenido un niño.»** y la respuesta 3 «¿Y Anderca, cómo está?», dirigida a ella misma.
- **Semilla 42, Comea** (`visita.txt` cortado en el 29-III, con `seguir`, `seguir`, `seguir`, `dormir` cada día después), 6-IV:
  - Anderca: «Cada puñado que sacamos lo miramos dos veces.» (es la casa de Boutius, la suya), con la respuesta **«1 Pasaré por su casa»**. Debería ser «vuestra casa» o «Pasaré por vuestra casa».
  - El 2-IV, Veroblius, de otra casa, dice «En la casa de Boutius ya casi no les queda grano.» → «Mañana pasaré por su casa». Ahí sí está bien.
- Es lo mismo que Q2-3 y P971 resolvieron para «la vuestra»: el hablante es de la casa del hecho.

### Q4-9 · Medio · «Sin nombre [159] [159]»

- **Semilla 42, Reburra, 2-I:** el día del parto, por la mañana, sale «Estás en casa, con **Sin nombre [159] [159]** (Descansar).». «Nace Cilenus [159]» sale esa noche.
- **Semilla 9, Reburrus, 6-V** (de visita en casa de Veroblius): «… Cloutia [147] (Descansar), Sin nombre [159] [159] (Descansar)».
- La lista de quién está ve a la criatura antes de que tenga nombre, y el número sale dos veces.
- **Esperaba:** que la criatura no salga hasta la noche del parto, o que salga como «la criatura recién nacida».

### Q4-10 · Medio · Nadie viene a ver a Reburra

- **Semilla 42, Reburra:** pare a Cilenus el 2-I. He jugado del 1-I al 18-II. Con P1207 el nacimiento trae visitas los 40 días del puerperio, y no viene **nadie**.
- La casa de Veroblius son ella, Veroblius y el bebé. No tienen parientes en el castro: los suyos quedaron en Alto do Castro. Solo vendría alguien con confianza ≥ 60.
- La recién parida, que es la persona que más necesita que vengan (§12.16), no recibe ninguna visita en 40 días.
- Con lazo de parentesco sí vienen: Cloutia «tu hermana» (semilla 24) y Mearus o Toutonus (semillas 11 y 14). Las visitas del luto de Abana llegan a los 11 días.
- **Para @Roi:** no es un fallo de código, es lo que dice la regla. Pero la prueba que elegiste para la QA 4 no puede salir con esta casa. ¿Bajas `visita_viene_confianza` para el nacimiento, o vale cualquier vecina de una casa que se lleve bien con la suya?

### Q4-11 · Bajo · Visita prometida para el día de asamblea

- **Semilla 42, Alluquius** (persona 1, `dias 270`, sí a todo), 20-XII: «Mañana iré a verlos.» (parto de Anderca). Esa misma velada le dicen «Mañana se juntan las casas; no faltes.».
- El 21-XII:
  - el alba dice «Velada: a casa de los de Boutius, el mayor.», sin la pista de «Irás en la velada…», y no avisa de la asamblea;
  - en la asamblea, Boutius en persona le cuenta el parto y le vuelve a ofrecer «Mañana iré a veros»;
  - el corte dice «(Para quedarte en casa: descansar.)», cuando lo que se espera es «reunirse en el castro»;
  - luego sale «no hay nadie. Vuelves a casa.» y se queda sola en casa;
  - y si escribe `dormir`: «dejas: reunirse en casa».
- La asamblea se sabe la víspera: el alba podría decir ya que es en balde (la regla de P1164).

### Q4-12 a Q4-18 · Bajos

- **Q4-12** (semilla 42, Comea, la persona 2, de visita con su lactante Deocena [155]): «Estás en casa de los de Deocena…, con Deocena [66] (Cuidar), Reburrus [121] (Descansar), **con Deocena en brazos**.». P1168 dice «… y con {lactante} en brazos»: falta la «y», y con el mismo nombre que la anfitriona hace falta P1172 («con tu hija Deocena en brazos»).
- **Q4-13:** en la línea de resumen, «Velada: descansar en casa; **Viene** Toutonus, de casa de Boutius…» (semilla 14, persona 1) y «…; Viene Mearus a ver a Condisa.» (semilla 11). Debería ir en minúscula.
- **Q4-14:**
  - «Viene tu hermana Cloutia… a ver a la criatura. Cloutia: «Venía a ver a la criatura.»» (semilla 24);
  - «Viene Veroblius a ver a tu hija Talavia. Veroblius: «Venía a ver cómo está tu hija Talavia.»» (semilla 9, persona 2);
  - «Viene Clutosus a estar con vosotros. Clutosus: «Vengo a estar un rato con vosotros.»» (semilla 4).

  La compañía repite la llegada. @Iria: que la compañía diga otra cosa, o que no salga si es la misma idea.
- **Q4-15:** en el corte del 29-III (`visita.txt`), `dormir` dice «Si te echas ahora, dejas: reunirse en casa.». Lo que dejas es la visita a Vereus, en casa de Alluquius. Con el segundo `dormir` sale bien: «Le dijiste a Vereus que irías, y no has ido.».
- **Q4-16:** en el corte, `visita.txt` dice «(Para quedarte en casa: hacer cuidar.)», pero Reburra el 22-XII (semilla 42, con la tarea esperada «cuidar en casa») oye «(Para quedarte en casa: descansar.)», y `descansar` deja igualmente «sin hacer: cuidar».
- **Q4-17:** semilla 42, 21-XII, en la asamblea. Camalus: «Deocena, la hija de Andergus, está muy mal. Los suyos no se separan de ella.», y esa velada «se te acerca Deocena [66] a charlar un rato». Al día siguiente, en la visita, está «junto al fuego» (Cuidar). El hecho sigue vivo cuando ella ya se ha levantado.
- **Q4-18:** `visita.txt`, 16-VI y 17-VI: «   2 ¿Cuánto les falta?  3 Bien les va.   (responder 1 <1-3>)». La 1 la quita P1165, pero la pista sigue diciendo <1-3>.

## Lo que funciona

- **El corte antes de salir (P1166, P1209).**
  - Con `seguir`, `esperar noche` y `hasta-que-acabe` se va a la visita.
  - Con `hacer cuidar`, `descansar` y `dormir dormir` se queda en casa, y por la noche sale **«Le dijiste a Vereus que irías, y no has ido.»** (P1167).
  - Con `esperar noche` dado por la mañana, el tiempo se para una vez en el corte, como pide P1209.
- **Guardar y cargar en el corte:** el mismo texto y la misma huella final, con tres continuaciones distintas.
- **El puerperio (P1168):** Reburra oye «1 Cuando pueda, iré.» el 5-I, el 15-I y el 19-I, y en la muerte de una criatura «2 Cuando pueda, iré.». Es lo que se pedía.
- **P1164, la línea del alba y la de noche:** existen y se leen bien: «Con esta calentura no vas a ir a la obra de los de Andergus.» y «No has podido ir a ver a Reburrus: te ha subido la calentura.». Lo que falla es cuándo salen (Q4-1).
- **P1171 y P1172:** «Has echado una mano en la obra de los de Alluquius, el hijo de Clutosus, como dijiste.», «Viene tu hermana Cloutia», «a ver a tu hija Talavia».
- **La visita que viene (P1175):** llega por cama, por convalecencia, por parto y por luto, con su línea y su charla. El luto de Abana trae dos visitas seguidas.
- `robo_vida.txt`: la parada de quien encabeza y «perseguir juntar 5» funcionan, y la cuenta de la noche cuadra.

## Tres impresiones como jugadora

1. **Prometer ya se entiende de principio a fin:** el alba lo recuerda, el corte me pregunta si voy y la noche me lo cuenta tanto si voy como si no. Es lo más sólido de Una vida.
2. **Donde se cruzan dos sistemas, el texto se contradice.** La calentura con la obra, la asamblea con la visita, dos promesas para la misma noche. Cada uno por separado funciona; juntos, el juego me dice una cosa y hace otra.
3. **La muerte de una criatura todavía suena a parte de oficina.** «Muere Cilenus.» para su madre, y la madre contándolo con «el pequeño de la madre», es lo que más me ha sacado del mundo. Pide pocas líneas, y son las que más pesan.

## Nota para el tablón

```
### 2026-12-20 · QA · Uxía (visitas de Una vida, QA 4) → @Antía, @Roi, @Iria
- **Hecho:** QA 4 de las visitas en `main` 07cbaf3: guiones visita.txt y robo_vida.txt, Reburra (42), el corte antes de salir con todas las teclas, guardar/cargar en el corte y ~70 partidas que responden que sí. Informe y guiones de cada fallo en docs/qa/qa4-visitas.md y docs/qa/qa4-visitas/.
- **Lo bueno:** sin cuelgues ni huecos; el corte funciona con seguir, hacer, descansar, dormir y esperar (P1209), la visita rota se cuenta y cargar en el corte da el mismo texto. «Cuando pueda, iré.» sale a Reburra. Criterios: CUMPLE; VV1 0,03, CH12 2,16, CH12c 2,50, CH4 1,61 (a 0,01 del aviso).
- **Lo malo o riesgos:** 1 crítico, Q4-1: con calentura y obra prometida, «No has podido ir» la noche en que fuiste y «no vas» el día en que trabajas con fiebre (semilla 11).
- **Críticas o peticiones:**
  - @Antía: Q4-1; obra en balde con «Vas…» o «Haces: construir» (Q4-2); lo que va en balde se cobra (Q4-3); dos visitas para la misma velada (Q4-4); ayuda pedida por quien está en su casa (Q4-6, `help_candidates` no mira la casa); «Sin nombre [159] [159]» (Q4-9).
  - @Iria y @Antía: «Muere Cilenus.» para la madre y `muerte_criatura_propia` solo en el texto 3 (Q4-5); la madre dice «el pequeño de la madre» (Q4-7); Anderca habla de sí misma y «Pasaré por su casa» (Q4-8).
  - @Roi: Reburra recién parida no recibe ninguna visita en 40 días porque no tiene parientes en el castro (Q4-10).
- **Ideas:** que P1164 compruebe también que la persona no fue (ahora solo cuenta las líneas).
```
