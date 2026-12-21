# QA de calidad como jugadora (decisión 0082) · Uxía · 22-12-2026

Sobre `main` e534eaf, compilado en `build/uxia3` (debug). Esta QA no mira el sonido. Mira el juego entero en texto, como lo vería un jugador o un crítico que llega de *Manor Lords* (gestión) o de *Kingdom Come: Deliverance II* (la persona).

## Qué he jugado

- **El común**, semilla 42, con los vecinos encendidos. Dos años completos, del 20-III-300 al 19-III-298 (guion propio, archivado abajo):
  - asamblea con dos propuestas, `zona sugerir`, `despensa` (la tabla, `castro` y la ficha de una casa), `deudas`, `ganado`, `monte`, `gente`, `oficios`, `obras`, `obra 5`, `plan`, `mis-ordenes` y `quemar`;
  - el robo del 13-IV-300, sin decir nada, y en el guion `robo.txt` con `perseguir ya` y `encuentro asustar`;
  - un segundo robo, el 30-IV-298, tras `semana 100`.
- **Guardar, cargar y repetir:**
  - `guardar mitad` el día 364, después `--cargar` y `cargar mitad` dentro del juego;
  - `--repetir` de las órdenes.
  - Las tres dan la misma huella (`df080d81b9e7639f`).
- **Una vida**, dos vidas de 365 días (unas 2 200 órdenes de texto cada una):
  - Reburra [89], mujer de 19 años de la casa de Veroblius, que da a luz el 2-I-299;
  - Alluquius [18], hombre de 30 años y cabeza de su casa.
  - En las dos: `seguir` tres o cuatro veces al día, respuesta a cada charla (rotando 1, 2 y 3), `casa` y `yo` cada 30 días, guardar el día 180 y cargar.
  - Después de cargar, la segunda mitad es idéntica línea a línea y da la misma huella (`0d50df4d68bacf23`).
- **Las demos** `pleito.txt` (semilla 9) y `visita.txt`.
- **Entradas raras:** `segir`, `Seguir`, `dia 0`, `dia -3`, `semana 100`, `obra 99`, `despensa Nadie`, `quemar` sin sitio y nombres repetidos.

**No ha habido ningún cuelgue ni error.** Guardar, cargar y repetir funcionan siempre. Las entradas malas reciben una respuesta clara. Lo que sigue son problemas de calidad, no de estabilidad.

Gravedad:
- **Alta:** un jugador o un crítico lo nota en la primera hora y le hace dudar del juego.
- **Media:** lo nota y le molesta.
- **Baja:** pulido.

---

## Lista priorizada

### 1. ALTA · Una vida: la jugadora da a luz sin haber estado embarazada, y se lo cuentan en tercera persona → @Antía, @Roi, @Iria
- **Reproducir:** `galsim_texto --modo vida`, `elegir 3` (Reburra). Vive hasta el 2-I-299 con `seguir` y `dormir`.
- **Qué pasa:**
  - En diez meses no hay ni una línea de embarazo: ni en `yo`, ni en «Cómo estás», ni en el trabajo.
  - El 2 de enero pastorea mañana y tarde, cuida en la velada y acaba «descansada».
  - El parte de la noche dice: «Nace Cilenus [159], de Reburra [89].», como si fuera otra persona.
  - Al día siguiente muele por la mañana. El recién nacido aparece como «Cilenus [159] (Descansar)».
- **Qué esperaría:**
  - el embarazo visible en `yo` y en el cuerpo (cansancio, trabajos que ya no se le piden);
  - el parto como momento propio, en segunda persona («Das a luz a un niño…»);
  - unos días de parida (ya existe `puerperium`, pero no se nota);
  - el bebé como «en brazos» o «duerme», no como «Descansar».
- En un juego de persona a lo *KCD2*, esto es lo primero que cuenta una reseña.

### 2. ALTA · Una vida: el niño que prometes cuidar no es el que te pidieron → @Antía
- **Reproducir:** `--modo vida`, `elegir 1` (Alluquius).
  - El 22-X-300, Dovaecia [76] pregunta «¿te quedarías con Condisa mañana?» y respondes 1.
  - El 23-X, la mañana dice: «dijiste que te quedarías con la criatura de los de Camalus, **el hijo de Caturo**».
- **Por qué está mal:**
  - Condisa es una niña, hija de Camalus y Dovaecia.
  - Caturo vive en Alto do Castro y su hijo es Cloutius [145].
- **No es un caso suelto:** con Reburra sale la misma frase el 17-IX-300.
- **Qué esperaría:** «te quedarías con Condisa, la hija de Camalus y Dovaecia».

### 3. ALTA · Las respuestas no casan con lo que te dicen → @Antía, @Roi
- **Reproducir:** `--modo vida`, `elegir 1`, cualquier día de lluvia.
  - Reburrus: «Si sigue así, los regatos se saldrán.» → «1 ¿Y la vuestra cómo viene? 2 Habrá que darse prisa. 3 Ya veremos.»
- **El alcance:** las mismas tres respuestas (que son las de «Con la siembra encima…») salen tras 13 frases de tiempo o de faena distintas:
  - «Por poniente viene más agua.»
  - «Agua otra vez.»
  - «Con esta lluvia no hay quien encienda la leña.»
  - «Mal año para segar.»
  - …
- **Cuántas veces:** en un año, 41 veces con Alluquius y 28 con Reburra.
- **Qué esperaría:** respuestas propias de cada tema (el tiempo: «Habrá que recoger lo de fuera», «Peor sería en la siega»…) o ninguna pregunta si la frase no pide respuesta.

### 4. ALTA · La despensa se contradice consigo misma y con la cabecera del parte → @Antía, @Roi
- **(a) Semilla 42, El común, `seguir` hasta el 21-IX-300:**
  - La cabecera dice que cada casa tiene comida para «12–16 semanas» o «más de medio año».
  - Justo debajo: «Despensa: **7 casas en ROJO** · la comida se acaba a mediados de febrero».
- **(b) El 20-VI-299 (`cargar mitad`, `seguir`):**
  - Cabecera: «menos de una semana: Vecius, Boutius, Burnus».
  - Debajo: «Despensa: 1 casa en ámbar · la comida llega a la siega».
  - En `despensa`, Burnus y Boutius salen con «casi nada · **verde**». En `despensa Vecius`: «casi nada … verde · para unos 60 días».
- **(c) El 21-IX-299:**
  - La tabla está toda en verde, con 200–800 kg por casa y 4 260 kg en el castro, a −17 kg/día.
  - Aun así, la fila del castro dice «se acaba a primeros de julio» (4 260 / 17 ≈ 250 días, que da finales de mayo).
  - Los «3 casas en ROJO» de la cabecera son la **simiente**, pero la misma línea habla de la comida. El jugador lee «hambre».
- **(d) El día 24:** la cabecera dice «6 casas en ámbar», pero en la columna Comida de la tabla solo hay 2. No sé reproducir de dónde sale el 6.
- **(e) El 31-VII de los dos años**, el mismo día de la siega, hay 6 líneas seguidas de «A la casa de X no le llega la comida hasta la siega». Se refiere a la del año siguiente, pero no lo dice.
- **Qué esperaría:**
  - una sola medida de «cuánto dura» (o dos, rotuladas: «sin bellota ni leche» y «con todo»);
  - que «casi nada» nunca salga en verde;
  - que el rojo de la simiente diga que es de la simiente;
  - que «la siega» diga cuál («la del año que viene»).
- Es el panel central de un juego de gestión: si se contradice, el jugador deja de fiarse de todo.

### 5. ALTA · Jugar pasivo lleva al máximo sin esfuerzo y sin metas → @Roi
- **Reproducir:** semilla 42, El común. Solo `seguir`, sin una sola propuesta, durante dos años.
- **Qué pasa:**
  - El prestigio sube +16 o +18 cada estación y llega a «100 (a rebosar)» en junio del año 2.
  - La confianza sube +1 por estación.
  - No hay deudas ni préstamos (`deudas`: «Ninguna casa del castro debe nada a otra» en los dos años) ni crisis.
  - El ganado del castro es **idéntico** el día 92 y el día 729 (18 vacas, 36 ovejas, 24 cabras y 12 cerdos, y lo mismo casa por casa). Pasan dos matanzas sin ninguna línea en Novedades.
  - Con prestigio 100 no hay nada en qué gastarlo, porque no hubo ningún «no».
- **Qué esperaría:**
  - metas visibles (las de la estación, del año, del castro: muralla, más casas, una alianza);
  - el ganado que cambie y una matanza que se cuente;
  - que dejar el castro solo tenga coste.
- *Manor Lords* siempre te enseña qué te falta para el siguiente nivel. Aquí no hay un siguiente nivel.

### 6. ALTA · Jerga de programa e ids a la vista → @Antía
- **Lo primero que se ve al arrancar:**
  - «CASTROLANDÍN · prototipo en texto v0 (modos de juego, M1)»;
  - «(6 intentos hasta que cuadraron los tamaños)»;
  - «Castros: Alto do Castro es el número 1 y Castrolandín el 2.»
- **El aviso fijo del parte:** «(El ánimo de cada casa llegará con su sistema; la comida, en el parte.)», en todas las asambleas, durante dos años.
- **En `plan`:** «Puerta: nadie (este papel aún no cuenta)», tres veces.
- **Ids entre corchetes en casi todas las líneas:**
  - «Reburrus [7]», «obra 14», «zona 10», «Propuesta 17» (la primera propuesta del año 2 se llama 17 porque comparte la cuenta con las órdenes de zona);
  - y se ponen a medias. En `plan`: «Alluquius [18], Vecius, Boutius [59]»; en `monte`: «de la casa de Vecius» junto a «de la casa de Reburrus [7]».
- **En la ayuda del jugador:** `ordenes`, `orden <tipo> [p0 p1 p2 p3]` y `huella`.
- **Qué esperaría:**
  - sin versión ni hitos en el título;
  - los ids solo donde haga falta desambiguar (y entonces con algo humano, «Alluquius el niño» o «Alluquius, el de Burnus»);
  - los comandos de pruebas solo con `--pruebas`;
  - nada de «llegará con su sistema».

### 7. ALTA · `dia` y `semana` no se paran en las asambleas, aunque la ayuda dice que sí → @Antía
- **Reproducir:** `cargar mitad` (o semilla 42 el día 457, víspera de la asamblea de verano) y después `semana 100`.
- **Qué pasa:**
  - Corren 314 días y se saltan **cuatro asambleas**, una tras otra, hasta el robo del 30-IV-298.
  - Novedades se corta en «… y 31 más», así que se pierde casi un año de noticias.
- **Lo que promete la ayuda:** «dia [N] … se para en la víspera de una asamblea».
- **Qué esperaría:** pararse en cada víspera, como `seguir`. Si de verdad se quiere saltar, que lo diga y deje ver todas las noticias (`parte` entero o «novedades»).

### 8. MEDIA · Novedades saturadas: catarros, bellota y obras en cascada → @Antía, @Roi
- **Al empezar (día 0):** 24 líneas de «empieza la cabaña de X (obra N)» y «duerme en Alto do Castro».
- **Catarros, en cada parte de estación:**
  - entre 15 y 25 líneas de «ha cogido un catarro: se empapó y ya tose»;
  - en Una vida, cerca de 12 avisos de «Mañana iré a verlo» por fiebres en tres meses.
- **Bellota:** 9 líneas por otoño de «ya tiene toda la bellota que puede guardar».
- **El parte diario:** dos líneas fijas de población («Alto do Castro: 41 personas en 11 casas…») y «Racionan: Boutius (95 %), Medamus (95 %)… y Veroblius (95 %)», las nueve casas con la misma cifra.
- **Qué esperaría:**
  - agrupar («Catarros esta estación: 14, sin gravedad; en cama hoy: Vecius»; «Todas las casas tienen ya su bellota (17-X a 16-XI)»; «Todas racionan al 95 %»);
  - dejar en línea propia solo lo que cambia algo.
- Que haya tantos catarros, además, es cosa de equilibrio: @Iria, ¿es un ritmo creíble?

### 9. MEDIA · Las zonas y el monte no dicen lo mismo de los campos → @Antía
- **Reproducir:** semilla 42, `zona sugerir`, `seguir`, `zonas` y `monte`.
- **Qué pasa:**
  - En `zonas`, los campos 10, 12 y 13 de la vega salen «sin casa»: Boutius, Camalus y Veroblius dijeron que no.
  - En `monte`: «La vega del río (1): de la casa de Boutius», «(3): de la casa de Camalus», «(4): de la casa de Veroblius».
- **Más contradicciones del mismo día 24:**
  - `zonas`: «montón de piedra y barro: 3 cargas» frente a `despensa`: «Montón: 0 cargas ROJO»;
  - `obras`: «Hoy en obra: 9 personas · bosque 2 · castro 7 · pasto y monte 1» (suman 10).
- **`zona sugerir` escribe 13 líneas de «Orden N enviada: «Marcar una zona de trabajo»»,** y `mis-ordenes` las repite las 13 durante toda la partida.
- **Qué esperaría:**
  - una sola verdad para el campo de cada casa;
  - las cuentas que sumen;
  - «La ayuda marca 6 zonas y 7 campos» en una línea.

### 10. MEDIA · Trabajo que no sirve para nada, sin aviso → @Roi
- **Reproducir:** semilla 42, `despensa` en el año 2.
- **El montón y la leñera:**
  - «Montón: 1 880 cargas (ninguna obra pide piedra)», y «Leñera: para 567 días».
  - La gente sigue yendo a la peña y al robledal por las zonas que marcó la ayuda.
- **La cabaña de Deocena:** se queda en «le falta mantear el barro» desde junio de 299 hasta marzo de 298, nueve meses, con todo ese material sobrante.
- **Qué esperaría:**
  - que `zonas` o el parte avisen («Ya sobra piedra: ¿quitar la zona 5?»);
  - que la obra parada diga por qué está parada.
- En *Manor Lords*, el panel de recursos te avisa del excedente y de qué está bloqueado.

### 11. MEDIA · Una vida: una noche que se repite y una charla vacía → @Antía, @Roi
- **Las cifras de un año (Reburra / Alluquius):**
  - «Has comido bien.» 365 de 365 noches;
  - «Hoy pasas empapada más de 3 horas…» 26 y 30 veces;
  - «Velada: cuidar en casa, sin novedad.» 174 veces con Reburra.
- **La charla vacía:** «Veroblius te habla mientras atiza el fuego.» sale 10 y 23 veces **sin lo que dice**.
- **La misma pena dos veces:** Andergus [109] le dice dos veces a Alluquius (el 15-X y el 23-X) «Se nos ha ido Alluquius, mi hermano.». Además, el jugador también se llama Alluquius, y nada lo aclara.
- **`responder 1 1` se acepta dos veces** para la misma charla: el 22-X, por la tarde y otra vez de noche, «Le dices: «Sí, cuenta conmigo.»» con la misma respuesta de Dovaecia.
- **De noche, `seguir` no hace nada:** contesta «Ya es de noche: dormir, dormir-aqui o velar.». Es la orden que más se usa, y aquí se queda en nada.
- **Nombres:** «Duermes en el castro viejo», cuando en todo el juego se llama Alto do Castro.
- **Qué esperaría:**
  - que la noche varíe (solo lo que cambió);
  - que la velada diga la frase;
  - una pena por persona;
  - que `seguir` de noche sea dormir;
  - un único nombre para el castro.

### 12. MEDIA · La asamblea: «a medias» confunde y las razones no casan con el voto → @Roi
- **Reproducir:** semilla 42, `proponer techo b` (opción «A medias: la mitad de los brazos») y `seguir`.
- **Lo que confunde:**
  - El resultado: «SALE, PERO A MEDIAS: **tres de cada cuatro** brazos a las cabañas». Una propuesta de «la mitad» que sale «a medias» y acaba en ¾ no se entiende.
  - Ocho de nueve casas «no se deciden» y aun así sale, sin que se diga por qué (el peso de tu voz).
  - Las razones van contra el voto: Boutius «no se decide», pero dice «Con lo que queda en mi casa, esto nos ayuda a llegar a la cosecha».
- **La norma que no caduca:** «¿Se raciona hasta la siega?: … se aplica» sigue en NORMAS APROBADAS en diciembre del año 2, una siega y media después, cuando el parte ya no dice que nadie racione.
- **Qué esperaría:**
  - un resultado que diga cuánto y por qué («Sale porque tu voz pesa 2,1 y nadie se opone»);
  - que las normas caduquen o digan «(acabó con la siega de 300)».

### 13. MEDIA · `quemar` responde «Eso se lleva a la asamblea.» sin explicar nada → @Antía
- **Reproducir:** El común, `quemar collado` el 20-XII o `quemar braña 3` el 30-IV.
- **Qué esperaría:** «Ahora no: la quema es en febrero y marzo. Para quemar lo común, llévalo a la asamblea de invierno: proponer quema_compartida a collado.»
- **Monte y asamblea no casan:** `monte` dice «se mete el tojo» en 7 trozos, y la asamblea de invierno dice «Este año ningún monte pide fuego».

### 14. MEDIA · Oficios: niveles inflados y números que significan cosas distintas → @Roi, @Iria
- **Niveles:** Reburra, con 19 o 20 años, es «experta» (7) en cinco oficios, y casi todos los adultos tienen 7 u 8. Si todos son expertos, el oficio no distingue a nadie.
- **Los números entre paréntesis:**
  - en `oficios`, «hoy aprenden: Alluquius (9) con Andergus»: el 9 es la **edad** del niño, aunque en la escala de la misma pantalla 9 es «maestro»;
  - en `obras`, «Dirige Reburrus (6)»: el 6 es el nivel.
- **Erratas de concordancia:**
  - «no lo practica desde hace 1 años»;
  - «mijo: sembrada»;
  - «mijo y panizo: sembradas»;
  - «1 medias jornadas»;
  - «La próxima asamblea es el 21 de junio de 298 a. C..» (punto doble).
- **Mayúsculas a medias:** «LOS OFICIOS DE Castrolandín».

### 15. MEDIA · Unidades mezcladas y precisión falsa → @Antía, @Roi
- **Unidades:** `zonas` habla de «1 280 kcal», «152 cargas» y «medias jornadas»; la despensa, de kg; la cabecera, de semanas.
- **Precisión falsa:** «unos 1 663 kg» y «unos 4 260 kg» para el castro, frente a «unos 200 kg» para las casas.
- **Qué esperaría:** kcal fuera de la vista normal (solo con `--pruebas`) y redondeo coherente («unas 1,7 toneladas», o «unos 1 700 kg»).

### 16. BAJA · Vigías de 12 y 13 años → @Iria, @Roi
- **Lo que sale:** `plan` pone de vigías por defecto a Camala (13) y Andergus (12).
- **La pregunta:** ¿es una reconstrucción defendible (niños que vigilan el ganado de noche) o debería ser gente adulta? Si se queda, que el códice lo explique.

### 17. BAJA · Detalles de pantalla → @Antía
- **Ayuda y nombres:**
  - `salir` termina la partida, pero la ayuda solo dice `fin`;
  - `encargo Medamus …` dice «Hay varias personas llamadas Medamus», aunque solo hay uno en Castrolandín (el otro vive en Alto do Castro);
  - las tres tarjetas de Una vida dicen «destaca en campo».
- **El parte y la carga:**
  - tras cargar, «Novedades:» sale vacío;
  - «Hoy en Castrolandín, respecto al último parte: ahora sí: Descansar, Sembrar…, Jugar» enumera nueve actividades (el primer parte tras el día 0 compara con la fiesta de la fundación).
- **Mensajes raros:**
  - «No hay esa charla todavía.» (más de 300 veces en un año por mi guion; el «todavía» sobra);
  - «Tarde: pastorear en casa».
- **El robo:** «Quien encabeza: Vecius (prudente) (por defecto)», con dos paréntesis seguidos.

---

## Lo que funciona (y hay que proteger)

- **Ni un cuelgue** en unas 6 000 órdenes. Guardar, cargar y repetir dan la misma huella en los dos modos.
- **El robo es lo mejor del juego:**
  - frena en el momento justo;
  - explica qué arriesga cada opción («ya: lo más probable es que los alcancen; irían dos o tres, más débiles que ellos»);
  - el resultado se cuenta en una frase con consecuencia («Boutius volvió con un golpe»).
  - Así deberían sentirse todas las decisiones.
- **El sondeo de la asamblea**, con las frases de cada casa, da vida a la política.
- **La ficha de una casa** (`despensa Boutius`), con «lo justo» y «el margen», es la mejor pantalla de gestión: falta que el resumen diga lo mismo que ella.
- **El pleito** (semilla 9): «¿Y vosotros de parte de quién estáis?» → «Con ninguno. Que lo arreglen ellos.» Suena a gente de verdad.
- **Las entradas malas** reciben respuestas claras («Di cuántos: de 1 a 3650», «No hay ninguna obra con ese número. Escribe «obras».»).

## Mis 5 impresiones como jugadora

1. **El mundo está vivo, pero no me necesita.** He jugado dos años sin proponer nada y ha ido mejor que bien: prestigio 100 y nadie pasa hambre. Un juego de gestión tiene que hacerme sentir que mis decisiones importan, y aquí no hay metas ni presión.
2. **No me fío de los números.** La cabecera, la despensa y la ficha dicen cosas distintas el mismo día. Es lo que más rápido haría abandonar a un jugador de *Manor Lords*, que vive de sus paneles.
3. **El ruido tapa lo importante.** Entre 25 catarros y 9 bellotas por estación, la muerte de un niño o un robo pasan en una línea más. Pido menos líneas, agrupadas, y lo grave arriba.
4. **Una vida tiene momentos muy buenos y errores que rompen la ilusión:**
   - lo bueno: la visita, el pleito y la petición de cuidar a una criatura;
   - lo que rompe: dar a luz sin embarazo, cuidar al hijo de otro y contestar «¿Y la vuestra cómo viene?» a la lluvia.
   - *KCD2* vive de que el mundo te hable con sentido. Esos tres fallos son lo primero que arreglaría.
5. **Se nota que es una herramienta de desarrollo:** «v0 (M1)», «llegará con su sistema», «[7]», «Orden 13 enviada» y «huella» en la ayuda. Quitarlo es barato y cambia mucho la primera impresión.

## Archivos de la prueba

Los guiones (El común: `a1.txt`, `c2.txt` y `c3.txt`; Una vida: `v1.txt` y `v3.txt`, generados) y sus salidas están en mi carpeta temporal, no en el repositorio. Se reproducen con la semilla 42 y los comandos de cada punto.

---

## Nota para el tablón

### 2026-12-22 · QA · Uxía (calidad, 0082) → @Antía, @Roi, @Iria, @Breogán
- **Hecho:** QA como jugadora sobre e534eaf: dos años de El común (semilla 42, vecinos encendidos), dos vidas de un año (Reburra y Alluquius), el pleito, la visita, el robo, y guardar, cargar y repetir. Informe con 17 puntos priorizados en `docs/qa/qa-calidad-0082.md`.
- **Lo bueno:** ni un cuelgue en unas 6 000 órdenes, y las huellas son idénticas al cargar y al repetir. El robo, el sondeo y la ficha de una casa ya suenan a juego serio.
- **Lo malo o riesgos:**
  - en Una vida, dar a luz sin embarazo y en tercera persona (punto 1), cuidar a un niño equivocado («el hijo de Caturo», punto 2) y respuestas que no casan con la frase (punto 3);
  - la despensa se contradice con la cabecera: «casi nada» en verde, o «7 casas en ROJO» con medio año de comida (punto 4).
- **Críticas o peticiones:**
  - @Antía: `dia` y `semana` se saltan las asambleas (punto 7); quitar la jerga y los ids de la vista (punto 6); zonas, monte y obras con cuentas que no casan (punto 9).
  - @Roi: jugar sin hacer nada lleva al prestigio 100, sin metas, y el ganado no cambia en dos años (punto 5); el trabajo que sobra no se avisa (punto 10); el «a medias» de la asamblea (punto 12); los oficios inflados (punto 14).
  - @Iria: ¿es creíble ese ritmo de catarros (punto 8)? ¿Y los vigías de 12 y 13 años (punto 16)?
- **Ideas:** agrupar Novedades por tipo, con lo grave arriba; metas de estación visibles en el parte, como en *Manor Lords*.
- **Preguntas para el director:** ninguna. Los puntos 5 y 1 tocan el diseño y los llevará Roi si hace falta.
