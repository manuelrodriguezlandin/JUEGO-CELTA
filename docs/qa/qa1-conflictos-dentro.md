# QA 1 de los conflictos de dentro del castro (ADR 0063 §12 y §15, etapa 3b de C1)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 18-12-2026 · **Versión:** `main` en a9e8906.

## Qué he jugado

- `galsim_texto` en El común, solo con `seguir` (12 paradas, unos 3 años) y `gente` al final, semillas **1–10 y 42**. Sin órdenes, para ver lo que el castro hace solo.
- Las mismas paradas con `zona sugerir` al empezar, semillas 1–6 (para ver «trabajo» y «leña», que dependen de los turnos).
- `--pruebas` con la semilla 42 (10 paradas, `cuentas`, `gente`) y la 8 (`dia 64`, `cuentas`).
- `--vecinos --pruebas`, semillas 42 y 3 (8 paradas, `cuentas`).
- Una vida, semilla 1, Camalus [22] (el que más riñe en El común con esa semilla): 380 días con `seguir` ×4 + `dormir` ×2 cada día, y otra vez con `dias 30` ×13.

Ningún cuelgue ni error. Ninguna frase lleva «pleito», «juicio», «multa», «sentencia» ni «conflicto»; ningún «de el» ni «a el». Nadie muerto sigue riñendo, ningún niño es parte de nada (sí pastor, como pide el diseño), y la casa que se va (semilla 8) no vuelve a salir en 3 años.

**Ritmo:** 11 semillas × ~3 años dan unas **8 líneas al año** (de 2 a 17 según el año), cerca de las 7 que esperaba Roi. Reparto en El común sin zonas (33 años de partida): 67 quejas de ganado o similares, 13 lindes, 23 injurias, 1 herencia, 1 leña y **0 de trabajo**; cierres: 35 arreglos, 27 pagos, 31 «en nada», 4 deslindes, 2 juramentos, 10 peleas, 2 apartadas, 3 rupturas y 1 casa que se va.

## Hallazgos

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| C1 | **Alta** | En Una vida no se cuenta ningún conflicto, ni los de tu casa | @Antía |
| C2 | **Alta** | Una casa se va a los 66 días de fundar, tras una sola queja, y con otro nombre de casa | @Roi, @Antía |
| C3 | Media | Bucle pelea → injuria → pelea: el mismo par, tres peleas en nueve meses | @Roi |
| C4 | Media | «No quiso arreglarlo» no dice qué ni con quién | @Antía |
| C5 | Media | Una casa apartada no se ve en ningún sitio después de la línea | @Antía, @Roi |
| C6 | Media | Casas con el mismo nombre («la casa de Aucalus» hay dos) | @Antía |
| C7 | Media | «Trabajo» no sale nunca sin zonas; con zonas, la primera queja cae en la estación de las cabañas | @Roi |
| C8 | Media | El mismo pastor niño, tres quejas contra su casa en 23 días | @Roi |
| C9 | Baja | «Camalus, de la casa de Camalus, ofendió…»: redundante | @Antía |
| C10 | Baja | Tras una pelea, la injuria nueva se lee como la misma («se ha quedado en nada» a los 3 días de los golpes) | @Antía |
| C11 | Baja | Con vecinos, «los del castro viejo» en vez de Alto do Castro | @Antía, @Iria |
| C12 | Baja | `cuentas` (`--pruebas`): casas por número, días en cifra absoluta y no sale en «ayuda» | @Antía |
| C13 | Baja | Una vida: «si quieres proponer algo, «soltar»», y «soltar» dice que no se puede | @Antía |

### C1 · Alta · Una vida no cuenta los conflictos

- **Reproducir:** `galsim_texto --seed 1 --modo vida`, `elegir 1` (Camalus [22]), y un año jugado de dos formas: `seguir` ×4 + `dormir` ×2 cada día, o `dias 30` ×13. **Cero líneas** de quejas, arreglos, peleas, apartadas o «tu casa». En El común, con la misma semilla, la casa de Camalus riñe una docena de veces en ese año (ganado, injurias en las fiestas, tres peleas con Mearus).
- **Por qué:** el resumen de la noche del modo persona (`person_mode.cpp`, el `switch` de los sucesos del día, hacia la línea 625) solo trata nacimientos, muertes, catarros, tareas dejadas y ayuda. Los sucesos de conflicto (`kConflictOpened`, `kConflictClosed`, `kSetAside`…) no pasan por `conflict_event_line`, aunque esa función ya sabe decir «tu casa». §12.5 pide los de dentro «en El común y en Una vida».
- **Propuesta:** en la noche, las líneas de conflicto en que entra tu casa siempre; las de otras casas, como las demás noticias del castro. Una pelea o «apartan a tu casa» deberían cortar el tiempo (`life_cuts`), porque te cambian el día.

### C2 · Alta · «Se van a Alto do Castro» a los dos meses, tras una sola queja, y con otro nombre

- **Reproducir:** `--seed 8`, `seguir` ×1–2. La partida empieza el 20-III-300.
  - 26-III, 13-IV y 18-IV: tres quejas por el ganado que llevaba Reburra [127], de 9 años, contra «la casa de Aucalus».
  - 25-V-300: «Los de la casa de Praenia se van a Alto do Castro, con los suyos: después de lo de la casa de Viriatus, no quieren seguir aquí.» Se van Praenia [30], Aucalus [55], Reburra, Adronus y la recién nacida Acca.
- **Por qué importa:**
  1. **Ritmo.** Entre la queja (18-IV) y la marcha no hay ningún paso visible: ni juramento, ni apartar, ni ruptura. El diseño dice «irse, una vez cada 60 años», y aquí pasa al segundo mes, por una vaca en un sembrado. `cuentas` el 24-V enseña el conflicto en M3 con `se_va 0.004`: ha tocado la lotería, pero quien juega lo ve sin causa suficiente. Propuesta para @Roi: que «se va» exija algo previo (una ruptura o una apartada con ese par, o el recelo alto), o que no pueda salir en el primer año de la fundación.
  2. **Nombre.** Todas las líneas anteriores, la asamblea y `gente` llaman a esa casa «de Aucalus» (Aucalus [55] la encabeza). La marcha dice «la casa de Praenia», y `cuentas` la lleva como «casa 30». Quien juega no sabe qué casa se ha ido hasta leer las líneas de mudanza. Para @Antía: la casa de un conflicto debería nombrarse siempre con la cabeza que da la asamblea (la misma `unique_name` del día).

### C3 · Media · El mismo par se pega tres veces en nueve meses

- **Reproducir:** `--seed 1`, 12 `seguir`. Camalus y Mearus:
  - 26-IX-300: «Lo de la casa de Mearus y la casa de Camalus acabó a golpes»; el mismo día, «La casa de Camalus no deja pasar lo que le dijeron los de la casa de Mearus».
  - 20-III-299: «En la fiesta de los primeros pastos, Camalus, de la casa de Camalus, ofendió a Mearus».
  - 19-V-299: otra vez a golpes, y otra vez «no deja pasar».
  - 30-VI-299: otra vez a golpes, y otra vez «no deja pasar».
  - Se cierra el 26-VII-299 con «comida para un día».
- **Por qué importa:** cada pelea abre una injuria (P727) que puede volver a acabar en pelea: es una cadena sin freno. En las 11 semillas salen 10 peleas de unos 114 cierres (≈ 9 %, frente al ≈ 5 % medido en CF3). Además, el mismo Camalus ofende en 2 de las 5 fiestas de ese año.
- **Propuesta:** que la injuria que nace de una pelea no pueda acabar en otra pelea en, por ejemplo, un año (o que su peso de pelea baje con cada eslabón), y que quien ya está en un conflicto abierto con alguien no salga sorteado en la fiesta contra esa misma casa.

### C4 · Media · «Como la casa de Boutius no quiso arreglarlo», ¿el qué?

- **Reproducir:** `--seed 42`, 12 `seguir`. El 14-VI-298: «Como la casa de Boutius no quiso arreglarlo, las demás casas la dejan aparte: nadie le echa una mano.» Boutius tenía dos cosas recientes: la linde con Burnus (ya cerrada el 29-III) y el ganado de Medama en el sembrado de Deocena (20-III). La línea no dice cuál.
- **Propuesta:** «Como la casa de Boutius no quiso arreglar lo de la casa de Deocena, las demás…». Lo mismo en la semilla 7 (8-XI-300, casa de Aucalus).

### C5 · Media · La casa apartada desaparece del texto

- **Reproducir:** `--seed 42 --pruebas`, 10 `seguir`, `gente`, `asamblea`. Boutius está apartada hasta el 14-VI-297, pero `gente` y la tabla de la asamblea no lo dicen. Solo sale en `cuentas`: «casa 59 apartada (conflicto 7, 3 personas) hasta el día 12209».
- **Por qué importa:** tampoco se ve ningún recelo ni ninguna ruptura fuera de `--pruebas`. §12.5 da por bueno que el jugador aprenda «quién se lleva mal con quién» antes de la etapa 5, pero hoy solo puede hacerlo si tiene buena memoria.
- **Propuesta:** en `gente`, junto a la casa, «apartada hasta la primavera» y «no se habla con la casa de X».

### C6 · Media · Dos casas con el mismo nombre

- **Reproducir:** `--seed 7`. Hay dos «casa de Aucalus», la de [54] y la de [88]. El 13-X-299: «La casa de Clutosus y la casa de Aucalus ya no se hablan.» ¿Cuál de las dos?
- **Más casos:** también hay nombres de cabeza que repite un niño del castro: en la semilla 2, Veroblius [63] y Veroblius [122], de 10 años; en la 42, Deocena [66] y Deocena [155]. Con los pastores («el ganado que llevaba Deocena») la duda es real.
- **Propuesta:** el número cuando el nombre se repite en el castro, como ya hacen las líneas de la noche en Una vida (`unique_name`).

### C7 · Media · El trabajo no sale sin zonas, y con zonas sale cuando no toca

- **Reproducir:** sin órdenes, 11 semillas × 3 años: 0 quejas de trabajo, 1 de leña (semilla 3, 20-III-299) y 1 de herencia (semilla 4, 1-VI-299). Con `zona sugerir` al empezar, semillas 1–6: salen 7 de trabajo. Cinco de las seis semillas tienen la primera el 21-VI-300 o el 22-IX-300: «La casa de Camalus se queja de que la casa de Adronus no ha dado sus días esta estación» (semilla 1).
- **Por qué importa:** es la regla del dilema 3, pero quien no marca zonas nunca la ve. Y la primera estación todo el castro está levantando las cabañas: quejarse de que otra casa no dio sus turnos justo entonces chirría, salvo que la obra de la casa cuente como excusa. Con `zona sugerir`, en la semilla 6 la casa de Abana se queja tres veces en tres años, cada vez de una casa distinta.
- **Para @Roi:** ¿excluir la estación de la fundación, o contar la obra de la propia casa como días dados? Herencia y leña, muy raras en una partida de 3 años; ya lo sabéis por CF2 (herencia 3,4 %), solo lo confirmo jugando.

### C8 · Media · El mismo niño pastor, tres veces en 23 días

- **Reproducir:** `--seed 8`: el 26-III, el 13-IV y el 18-IV-300, «el ganado que llevaba Reburra», de 9 años, se mete en tres sembrados distintos. Desemboca en C2.
- **Por qué importa:** el ×2,5 de los niños más el arranque de la primavera junta demasiado. Una casa ya señalada por su pastor debería tener más cuidado unas semanas (o mandar a otro), y la queja siguiente contra la misma casa en el mismo mes debería ser menos probable.

### C9 · Baja · «Camalus, de la casa de Camalus»

- **Reproducir:** cualquier semilla; en 19 de las 23 injurias, quien ofende es la cabeza que da nombre a su casa. Por ejemplo, la semilla 1, el 20-III-299: «En la fiesta de los primeros pastos, Camalus, de la casa de Camalus, ofendió a Mearus; la casa de Mearus no lo deja pasar.»
- **Propuesta:** quitar «de la casa de X» cuando X es la cabeza: «En la fiesta de los primeros pastos, Camalus ofendió a Mearus, y en su casa no lo dejan pasar.» La frase nueva va a @Iria antes de cambiarla.

### C10 · Baja · La injuria que sale de una pelea se confunde con la de antes

- **Reproducir:** `--seed 42`. El 17-VI-299, «La casa de Vecius se queja a la casa de Deocena». El 23-VIII-299, «Lo de la casa de Vecius y la casa de Deocena acabó a golpes». El 26-VIII-299, «Lo de la casa de Deocena y la casa de Vecius se ha quedado en nada».
- **Por qué importa:** con el orden de las casas cambiado y tres días después de los golpes, parece que la pelea «se quedó en nada». Es la injuria nueva de P727, pero la línea «no deja pasar lo que le dijeron» no basta para verlo.
- **Propuesta:** en el cierre de una injuria nacida de una pelea, «Lo que se dijeron en la pelea se ha quedado en nada».

### C11 · Baja · «Los del castro viejo» (escala B, solo con `--vecinos`)

- **Reproducir:** `--seed 42 --vecinos --pruebas`. El 4-VI-299: «Los del castro viejo se quejan a la casa de Veroblius: el ganado que llevaba Veroblius se les metió en el sembrado.»
- **Por qué importa:** Iria cambió «el castro viejo» por «Alto do Castro» en «se va», porque quien juega lo conoce por su nombre. Con los vecinos, Alto do Castro sigue siendo «el castro viejo», y otro vecino es «los de más allá del castro viejo». Que lo decida @Iria con la etapa 4.

### C12 · Baja · `cuentas` cuesta de leer

- Casas por número («casa 66 contra casa 30») y días absolutos («hasta el día 12209»). Para comprobar, haría falta el nombre y la fecha.
- `cuentas` no sale en la «ayuda» de `--pruebas`.
- Sin `--vecinos`, lista los nueve vecinos con «fama 50 · recelo 0», que no dicen nada.

### C13 · Baja · (fuera de los conflictos) «soltar» en Una vida

- **Reproducir:** `--seed 1 --modo vida`, el día 92. La víspera de la asamblea dice: «Mañana hay asamblea: si quieres proponer algo, «soltar».» Al escribir `soltar`, responde: «En «Una vida» no hay organizador: eres Camalus hasta el final.»

## Lo que funciona

- Las frases de §12.5 se entienden y suenan bien: «volvieron a marcar con piedras la linde», «lo arreglaron entre ellas, con parientes de las dos», «dio una oveja… y quedaron en paz» y «ya no se hablan».
- La herencia se lee clara, justo debajo de la muerte (semilla 4, 1-VI-299).
- La vuelta de la casa apartada sale el día justo, al año («La casa de Aucalus vuelve a contar para todos», semilla 7, 8-XI-299).
- La compensación en ganado cuadra con lo que se dice.
- El ritmo general es bueno: se nota un castro con roces, sin saturar el parte.
