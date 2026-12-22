# Segunda QA de calidad como jugadora (decisión 0082) · Uxía · 22-12-2026

Sobre `main` 8e53d7a («ESTADO: calidad 0082 cerrada»), solo `galsim_texto` compilado en `build/uxia4` (debug). Como en la primera ([qa-calidad-0082.md](qa-calidad-0082.md)), esta QA no mira el sonido. Mira el juego en texto como lo vería un jugador o un crítico que viene de *Manor Lords* (la gestión) o de *Kingdom Come: Deliverance II* (la persona).

## Qué he jugado

- **El común**, semilla 42, con los vecinos encendidos (el valor por defecto). Guion propio de casi cinco años (del 20-III-300 al 20-XII-296):
  - `proponer techo b` y `racion b`, y `zona sugerir`;
  - en cada estación, `despensa`, `deudas`, `ganado`, `mis-ordenes` y `novedades`;
  - `zonas`, `monte`, `obras`, `obra 6`, `plan`, `oficios`, `oficios Reburra`, `gente` y `quemar collado`;
  - los robos del 13-IV-300, del 30-IV-298 y del 25-VIII-296, sin decir nada;
  - aparte: `despensa Vecius`, `despensa castro`, `prestar`, `encargo`, `quemar monte` en abril y `semana 100`, `dia 0` y `segir`.
- **Una vida**, semilla 42, dos vidas de 365 días con un conductor que responde a cada charla rotando 1, 2 y 3 y pide `yo` y `casa` cada 30 días:
  - Reburra [89], mujer de 19 años, que da a luz el 2-I-299;
  - Alluquius [18], hombre de 30 años y cabeza de su casa.
  - Prueba aparte: responder dos veces a la misma charla.
- **Guardar, cargar y repetir:**
  - El común: `guardar` el día 1005, `--cargar` y lo que quedaba de guion, y `--repetir`. Las tres dan la misma huella (`aca432563e54ba07`).
  - Una vida: `guardar` la noche 180, `--cargar` y la segunda mitad con las mismas respuestas. Sale idéntico línea a línea y con la misma huella que de corrido y con `--repetir` (Reburra `279ba6478caed4cc`, Alluquius `cbb035f00fed0b56`).

**Ni un cuelgue ni un error en unas 9 000 órdenes.** Guardar, cargar y repetir siguen perfectos. Las entradas malas reciben una respuesta clara («Di cuántos: de 1 a 3650.», «No entiendo «segir»»).

Gravedad (la misma de la primera QA):
- **Alta:** un jugador o un crítico lo nota en la primera hora y le hace dudar del juego.
- **Media:** lo nota y le molesta.
- **Baja:** pulido.

---

## 1. Los 17 puntos de la primera QA

| # | Punto | Estado | Cómo lo comprobé |
|---|---|---|---|
| 1 | Parto sin embarazo y en tercera persona | **A medias** (mucho mejor) | Reburra: «Esperas una criatura; será hacia el invierno» en `yo` desde agosto, «¿Te mueve mucho la criatura?», «La criatura se mueve mucho esta mañana. Hoy, cerca de casa y sin cargar», «Te duelen los riñones…» la víspera, «Te vienen los dolores. Avisan a Comea…», «Comea te lo pone en brazos: un niño», «Cilenus (en tus brazos)», visitas a ver a la criatura. Lo que falla, en el punto A4 de abajo. |
| 2 | El niño que prometes cuidar no es el que te pidieron | **Arreglado** | Alluquius, 17 y 18-X-300: «¿Te puedo dejar a Condisa?» → «dijiste que te quedarías con Condisa». En un año, 9 promesas de cuidar y todas con el nombre bueno. |
| 3 | Respuestas que no casan con la frase | **Arreglado en lo principal** | Ahora van por grupos: a la lluvia, «Habrá que tener leña a mano · Peor sería en la siega · Ya pasará». Quedan casos sueltos (punto B6). |
| 4 | La despensa se contradice | **Arreglado en lo principal** | En 20 partes seguidos, la cabecera, la línea «Despensa:» y la tabla cuentan las mismas casas y el mismo color. «La siega del año que viene» sale en todas partes. La simiente va aparte («3 casas sin simiente bastante de escanda…»). El montón de `zonas` y el de `despensa` coinciden. Restos, en el punto C5. |
| 5 | Jugar pasivo lleva al máximo sin metas | **A medias** | El prestigio ya no llega a 100: se queda en 68. Pero el techo tiene una fuga, no hay metas ni concordia, la confianza sigue subiendo sola y la matanza sigue sin contarse (punto A2). |
| 6 | Jerga e ids a la vista | **Casi arreglado** | Título limpio. Fuera «(6 intentos…)», «llegará con su sistema», la Puerta de `plan`, «huella» y `orden` de la ayuda. Quedan «Reburrus [7]», «Boutius [59]» y «Camalus [72]» en la tabla de la asamblea, y «orden 1 («Quemar…»): aplicada.» en Novedades. |
| 7 | `dia` y `semana` se saltan las asambleas | **Arreglado** | `semana 100` el 21-IX-296 → «Mañana es la asamblea de invierno: me paro aquí.» |
| 8 | Novedades saturadas | **Arreglado en lo principal** | Lo grave va arriba (muertes y robos), y se juntan catarros, bellota, techos, nacimientos y obras: «del 17 de octubre al 16 de noviembre: ya tienen toda la bellota que pueden guardar: todas las casas». Queda la cabecera «Racionan:» con las nueve casas al 95 % una por una. Siguen saliendo de 17 a 19 catarros por invierno, ahora en una sola línea. |
| 9 | Zonas y monte no casan | **A medias** | `obras` ya suma bien (13 personas: 2 + 13 + 2 medias jornadas). El montón coincide en las dos pantallas y `zona sugerir` cabe en una línea. **Los campos siguen igual:** en `zonas`, el 10, el 12 y el 13 salen como «ninguna casa la ha cogido», y en `monte`, «La vega del río (1): de la casa de Boutius», y así con Camalus y Veroblius, durante cinco años. |
| 10 | Trabajo que no sirve, sin aviso | **Sigue igual** | Montón de 2 700 cargas con «Ninguna obra abierta». Leñera de 2 935 cargas (326 días), y aun así la zona de leña echa 266 medias jornadas esa estación. P1306–P1307 no aparecen en el código. |
| 11 | La noche repetida y la charla vacía | **A medias** | Arreglado: «Has comido bien» (0 veces), «empapada» solo el primer día de cada racha, la velada «sin novedad» y `seguir` de noche, que ya duerme. Sigue igual: «Veroblius te habla mientras atiza el fuego.» sin frase (10 y 26 veces); la misma pena dos veces; `responder` dos veces a la misma charla; «Duermes en el castro viejo». |
| 12 | Asamblea: «a medias» y razones | **A medias** | Solo ha cambiado el nombre de la opción («Mitad y mitad»). El resultado sigue diciendo «SALE, PERO A MEDIAS: tres de cada cuatro brazos», sin decir por qué sale con 8 casas indecisas. «¿Se raciona hasta la siega?… se aplica» sigue en NORMAS APROBADAS en diciembre de 296, cuatro siegas después. |
| 13 | `quemar` sin explicar | **Sigue igual** | `quemar collado` (21-IX) y `quemar braña 3` (13-IV) → «Eso se lleva a la asamblea.» |
| 14 | Oficios inflados y números | **A medias** | Arreglado: las palabras de Iria en `yo` y en la ficha («7 · sabe hacerlo», «8 · de las mejores del castro»). Sigue igual: los números en la tabla, la edad entre paréntesis («hoy aprenden: Reburrus (12) con Reburrus», «Burnus (53) con Albura»), «LOS OFICIOS DE Castrolandín», casi todos 7 u 8, «Dirige Reburrus (6)» en `obras` y «mijo: sembrada». |
| 15 | Unidades y precisión falsa | **Sigue igual** | `zonas`: «trae 32 000 kcal», «1038 000 kcal». Despensa: «unos 8330 kg» para el castro. |
| 16 | Vigías de 12 y 13 años | **Sigue igual (fallo)** | `plan` el 13-IV-300: «Vigías: Camala y Andergus (por defecto)», de 13 y 12 años. P1316 subió `edad_min` a 14 en `guerra.json`, pero el plan no lo lee (punto A1). |
| 17 | Detalles de pantalla | **A medias** | Arreglado: «fin (o salir)» en la ayuda; `encargo Medamus` va; «No hay esa charla.»; «(prudente, por defecto)»; tras cargar, «Sin novedades.». Sigue igual: las tres tarjetas «destaca en campo», «Tarde: pastorear en casa» y «Hoy en Castrolandín, respecto al último parte: ahora sí: Descansar, Sembrar y escardar, Moler, Hilar y tejer, Acarrear, Construir, Cuidar, Jugar». |

**Resumen:** 3 arreglados del todo (2, 7 y, en lo que importa, 4), 3 casi (3, 6 y 8), 7 a medias (1, 5, 9, 11, 12, 14 y 17) y 4 siguen igual (10, 13, 15 y 16). ESTADO dice «calidad 0082 cerrada», pero sin programar quedan P1304 (metas), P1305 (concordia), P1306–P1307 (acopio que para y obra parada), P1309–P1311 (el porqué de la asamblea y las normas que caducan) y P1313–P1315 (oficios y unidades). Hay que decirlo así en la oficina y en el informe al director.

---

## 2. Lista priorizada de lo que sigue mal o es nuevo

### A. Alta

#### A1. ALTA · Los vigías de noche siguen siendo niños de 12 y 13 años: P1316 no llega al plan → @Antía
- **Reproducir:** `galsim_texto --seed 42`, `seguir` (se para en el robo del 13-IV-300), `plan`. Sale «Vigías: Camala y Andergus (por defecto)». En `gente`: «Camala, mujer de 13» y «Andergus, hombre de 12».
- **Por qué:** `data/guerra.json` dice `"edad_min": 14` para `vigias`. En cambio, `ConflictSystem::default_role` (`sim/src/conflicts_plan.cpp`, líneas 40–41 y 67) usa sus propias constantes, `kWatchYoungMin = 12` y `kWatchYoungMax = 15`, y no lee la tabla.
- **Qué esperaría:** que el plan, la agenda (la vigía de noche) y VG1 lean la edad de `guerra.json`. Ahora mismo, una decisión registrada y revisada por Iria no se aplica, y un criterio debería haberlo pillado.

#### A2. ALTA · El común pasivo: sin metas, con una fuga en el techo y con la confianza que sube sola → @Roi, @Antía, @Breogán
- **Reproducir:** semilla 42, sin hacer nada más que `seguir` (tras las dos propuestas del día 0), casi cinco años.
- **Qué pasa:**
  - **El techo pasivo (P1303) tiene una fuga.** El cierre de invierno de 300 da «8 casas bien: 0» y después «Llegáis al invierno con reservas… +10. Prestigio: 70 (+10).» Pasa de 60. `PrestigeSystem` recorta lo de las casas, pero suma `close_economy` sin techo (`sim/src/prestige.cpp`, hacia la línea 603), y P1303 dice que las reservas también paran en 60.
  - **«8 casas bien (…): 0.»** sale en cada estación sin decir por qué es 0. El jugador lee que cuidar a las casas no sirve de nada. Falta «ya estás en el techo de lo que llega solo (60)», como ya se dice con 100.
  - **La confianza sube +1 cada estación** sin que hagas nada: de 54 a 71, y llegas a «Te siguen» en junio de 297.
  - **La comida del castro crece sin freno:** 1 663 kg, luego 4 360, 5 500 y 8 330 kg.
  - **Las metas del año (P1304) y la concordia (P1305) no están programadas.** La asamblea de primavera no ofrece ninguna meta, y no hay concordia en la cabecera.
  - **La matanza solo se cuenta si es rara:** `herd_day_line` no escribe nada cuando se sacrifica «lo de siempre». En cinco otoños no hay ni una línea de matanza.
- **Qué esperaría:** el techo para todo lo pasivo, un «por qué 0», y las metas como lo siguiente del encargo de Antía. Mientras no estén, ESTADO no debería decir «cerrada».

#### A3. ALTA · Una vida: charlas que piden respuesta sin enseñar las respuestas → @Antía, @Roi
- **Reproducir:** `--modo vida --seed 42`, `elegir 3`. El 22-III-300, por la tarde, sale: «Al pasar, Comea te dice: «Acabamos las ramas. Va saliendo.» (responder 2 <1-3>, antes de dormir).»
- **Qué pasa:**
  - No se ve qué es 1, 2 ni 3. Hay que responder a ciegas: `responder 2 2` dice «¿Cuánto os falta?», y `responder 2 1`, «Cuando pueda, iré.».
  - En un año, 60 veces con Reburra y 103 con Alluquius. Incluye peticiones con compromiso: «¿Nos echas una mano mañana con el armazón? Solos no llegamos.».
  - Además, «Al pasar» significa ahora dos cosas: lo que no pide respuesta (P1290) y lo que sí la pide.
- **Dónde:** `talk_words` en `talk_text.cpp`, rama `else` (líneas 983–986).
- **Qué esperaría:** las respuestas en la línea (como cuando corta) o en la noche, antes de dormir. Y otra entradilla para lo que espera respuesta.

#### A4. ALTA · El día del parto suena falso → @Antía, @Roi, @Iria
- **Reproducir:** `--modo vida --seed 42`, `elegir 3`, vivir hasta el 2-I-299 (tarde).
- **Qué pasa justo después de «Comea te lo pone en brazos: un niño»:**
  - «Estás en casa, con Veroblius (Pastorear).»: el padre sale en casa y pastoreando a la vez, y Comea, que «se queda contigo», no está en la lista.
  - «Cómo estás: descansada. Has comido al salir.»: no has salido.
  - Lo primero que oyes es a Veroblius: «Llevo todo el día con una canción en la cabeza.».
  - La noche: «Hoy has hecho: descansar · descansar · descansar. … Acabas el día descansada.». El parto no sale en el resumen del día.
- **Qué esperaría:**
  - el cuerpo tras parir (agotada, dolorida) en «Cómo estás» y en la noche;
  - la partera en la lista;
  - el padre que reacciona, sin charla trivial ese día;
  - «Hoy has dado a luz a Cilenus» en la noche.
- Lo de antes ya no ocurre, pero este es el momento más emotivo de una vida, y un crítico lo leerá entero.

### B. Media

#### B1. MEDIA · `responder` dos veces a la misma charla sigue aceptándose (punto 11) → @Antía
- **Reproducir:** `--modo vida --seed 42`, `elegir 3`, `seguir`, `responder 1 1` y `responder 1 2`.
- **Qué pasa:** salen las dos, «Le dices: «¿Necesitáis manos?»» y después «Le dices: «Estaremos.»». Con `responder 2 1` dos veces sale «Cuando pueda, iré.» dos veces.
- **Qué esperaría:** «Ya le has contestado.».

#### B2. MEDIA · La misma pena dos veces y el nombre de la jugadora sin aclarar (punto 11, P1316) → @Antía
- **Con Reburra:** Vecius le dice el 13-VI y otra vez el 20-VI-300: «Se nos ha ido Reburra.». La niña muerta se llama como la jugadora, y nada lo aclara.
- **Con Alluquius:**
  - Andergus el 15-X («Se nos ha ido Alluquius, mi hermano.») y Burnus el 24-X («Se nos ha ido Alluquius.»), los dos de la casa del niño muerto;
  - Camala, dos veces («Reburra, mi hermana»);
  - Boutius, el 6-II y el 16-II-299 («Se nos ha ido Viriatus.»).
- **Qué esperaría:** una pena por muerte y por persona que te la cuenta, y una sola por casa a la misma oyente. Y «la pequeña de Albura», no «Reburra», cuando habla con Reburra.

#### B3. MEDIA · La velada sin frase y el narrador que dice «el castro viejo» (punto 11) → @Antía
- «Velada: cuidar en casa; Veroblius te habla mientras atiza el fuego.», sin decir qué: 10 veces con Reburra y 26 con Alluquius.
- «Duermes en el castro viejo, sin frío.» lo dice la voz del juego (6 noches). P1316 dice que el narrador dice «Alto do Castro», y la tarjeta del mismo día dice «Su casa duerme en Alto do Castro».

#### B4. MEDIA · Una vida: «estás en el bosque» y «te quedas con Condisa» a la vez → @Antía
- **Reproducir:** Alluquius (`elegir 1`). El 17-X-300 respondes «Sí, cuenta conmigo» a Dovaecia.
- **El 18-X por la mañana sale:** «Estás en el bosque, con Vecius (Recolectar)… Haces: recolectar.» y en la línea siguiente «(Te quedas con Condisa. Para ir a lo tuyo: hacer recolectar.)». Condisa no está en la lista.
- **Qué esperaría:** el sitio, la tarea y la gente de la promesa, no los del plan de antes.

#### B5. MEDIA · Las zonas de acopio no paran y la obra parada no dice por qué (punto 10; P1306–P1307 sin programar) → @Antía, @Roi
- **Reproducir:** semilla 42, `cargar mitad` (día 1005, 20-XII-298), `zonas` y `obras`.
- **Qué sale:** «Leñera: 2935 cargas (para unos 326 días) · montón de piedra y barro: 2700 cargas» con «Ninguna obra abierta», y la zona de leña con 266 medias jornadas esa estación.
- **Deocena:** pasa un año entero «aún sin techo» (de marzo de 300 a mayo de 299), con la cabaña al 82–90 %, sin una línea que diga por qué.

#### B6. MEDIA · Respuestas de un grupo que no casa → @Roi, @Iria
- **A un elogio le tocan las respuestas del chisme:** «A Dovaecia le sale cada vez mejor. Ya construye como los mayores.» → «¿Quién te lo ha dicho? · No me gusta hablar de los demás · Algo había oído.». Pasa 16 veces con Reburra y 12 con Alluquius, mezclando elogios, catarros y aprendices.
- **Otras que no casan:**
  - «Mañana, si escampa, todos al campo. Hasta los pequeños.» → «¿Y la vuestra cómo viene?»;
  - «Las habas, dentro. Una cosa menos.» (de su propia casa) → «¿Y la vuestra cómo viene?».
- **Rumores sin sujeto:**
  - «Hoy me han contado que… eso de la puerta ya está.» (¿de quién?);
  - «Por ahí andan diciendo que… dicen que los de abajo…», con «dicen» dos veces.

#### B7. MEDIA · El trueque (E3a) cambia la partida sin una línea → @Antía, @Roi
- **Reproducir:** El común, semilla 42, el mismo guion de un año con y sin `--sin-trueque`. Las huellas son distintas (`d92852d55d2dd3fd` frente a `b42454065072a9cb`), pero en el parte, en `despensa` y en `deudas` no hay ninguna línea de un cambio.
- **El problema:** el texto no escribe los sucesos 100 y 101. Ya sé que la E3b, el trueque a la vista, está en marcha, pero hoy en main la comida de las casas se mueve sin que el jugador lo vea. Va contra la «una sola voz» de la despensa.

#### B8. MEDIA · Ganado: el total del castro no es la suma de las casas → @Antía
- **Reproducir:** semilla 42, `ganado` el 20-VI-300 o el 19-III-299.
- **Qué sale:** «Vacas: 18 · Ovejas: 36 · Cabras: 24 · Cerdos: 12». Sumando las casas salen 19, 35, 22 y 11. En diciembre, cuando el rebaño se rehace, sí cuadra.
- **La causa:** la línea del castro redondea el total con decimales (`v.heads[k].round_int()`), y cada casa redondea lo suyo.
- **Otra cosa:** «Vacas: 18 · las justas» sale igual en primavera durante cinco años.
- **Qué esperaría:** que el total sea la suma de lo que se ve.

#### B9. MEDIA · `quemar` en un sitio compartido sigue diciendo «Eso se lleva a la asamblea.» (punto 13) → @Antía
- **En sitios compartidos:** `quemar collado` en septiembre y `quemar braña 3` en abril. Los dos son compartidos con el castro viejo (`mountain_text.cpp:865`).
- **En el monte del castro:** `quemar monte` el 13-IV dice «Hecho… se resuelve mañana», cuando es para el febrero siguiente. Además, Novedades enseña «orden 1 («Quemar un trozo del monte de lo común»): aplicada.», con jerga y un número de orden.

### C. Baja

- **C1. Oficios** (punto 14) → @Antía, @Roi:
  - la edad entre paréntesis («Reburrus (12) con Reburrus», que encima son homónimos), «Dirige Reburrus (6)» y «LOS OFICIOS DE Castrolandín»;
  - en la ficha, «8 · de las mejores del castro» sin espacio antes de «subiendo»;
  - casi todos los adultos siguen en 7 u 8.
- **C2. Concordancia:** «mijo: sembrada», «mijo y panizo: sembradas», «escanda, cebada, mijo, panizo y habas: sembradas». Con mijo o panizo en la lista, va en masculino: «sembrados».
- **C3. Unidades** (punto 15): kcal en `zonas` («trae 32 000 kcal», «1038 000 kcal», con el separador de miles a medias), «unos 8330 kg» y «Leñera … (lo justo: 7; el margen: 10)», sin decir que son días.
- **C4. Cabecera:** «Racionan: Boutius (95 %), Vecius (95 %)…», las nueve casas, en vez de «Todas racionan al 95 %». «… y 1 más («novedades» las da todas).»: si queda una, que se escriba.
- **C5. Despensa:**
  - «Simiente escanda: unos 70 kg … ROJO (lo justo: unos 70 kg)»: lo justo, en rojo;
  - la cabecera dice «muy justas para la siega: Vecius, Burnus y Boutius» y la línea de abajo, «3 casas en ROJO»: el rojo vale unas veces «muy justa» y otras «se acaba antes».
- **C6. Novedades:**
  - «muere Reburra [153], a las 8 semanas» sale antes que «nace Reburra [153]» (bloques 1 y 3);
  - el 31-VII-296, dos casas piden prestado grano el mismo día en que siegan y dan al banquete, y lo devuelven en una semana.
  - Se lee raro, aunque sea correcto.
- **C7. Restos del punto 17:**
  - las tres tarjetas dicen «destaca en campo»;
  - «Tarde: pastorear en casa»;
  - «respecto al último parte: ahora sí:» con ocho actividades en el primer parte;
  - los niños pequeños como «(Descansar)» (el bebé ya sale «en brazos de…», bien).
- **C8. Asamblea:**
  - las dos razones de una casa indecisa (P1310) se leen como una contradicción: «Con lo que queda en mi casa, esto nos ayuda…» seguido de «Tanto cuidado nos hará perder el año.»;
  - falta el «por qué sale» de P1309.

---

## 3. Lo nuevo que funciona (y hay que proteger)

- **El embarazo ya se vive:** «Esperas una criatura», «¿Te mueve mucho la criatura?», «Hoy, cerca de casa y sin cargar», los riñones la víspera, la partera que viene de otra casa, «Cilenus (en tus brazos)» y las visitas («Que crezca fuerte.»). Es otro juego respecto a la primera QA.
- **La despensa habla con una sola voz:** cabecera, línea de la despensa y tabla dicen lo mismo durante cinco años, y la ficha de una casa sigue siendo la mejor pantalla («lo justo… ya descontados unos 200 kg que darán por lo bajo el mijo y el panizo…»).
- **Los préstamos se leen como gente de verdad:** «la casa de Camalus presta unos 90 kg de grano a la casa de Burnus (Burnus es padre de Dovaecia, la mujer de Camalus)» y «devuelve… lo que le prestó en verano». Y `prestar` explica el «no» antes de mandar la orden: «no tiene nada por encima de lo justo: te dirá que no».
- **Novedades por bloques:** lo grave, arriba; lo de siempre, en una línea por grupo. Con `novedades`, el detalle.
- **El prestigio con desglose:** «Casa de Deocena: sin techo en invierno: −2 de prestigio. Prestigio: 68 (−2).» se entiende. Le falta el porqué del 0.
- **Ni un cuelgue**, y huellas idénticas al cargar y al repetir en los dos modos.

## 4. Mis 5 impresiones como jugadora

1. **Ahora me fío de los números.** La despensa, que era lo que más me hacía dudar, ya cuadra. Es el cambio más importante desde la primera QA.
2. **Una vida tiene alma, pero el parto aún no.** El embarazo está muy bien llevado. El día del parto, en cambio, se cierra con «descansada» y una canción en la cabeza. Es el momento que más pesa de una vida, y hay que escribirlo con el mismo cuidado que el robo.
3. **El común sigue sin pedirme nada.** El prestigio ya no llega a 100, pero en cinco años sin hacer nada la confianza llega a «Te siguen», la comida se multiplica por cinco y nadie me propone una meta. Sin P1304, el jugador de *Manor Lords* se aburre en el segundo año.
4. **Hay decisiones que se dan por hechas y no lo están.** Los vigías de 14, las zonas que paran, las normas que caducan y `quemar` que explica constan como hechos o provisionales, pero no los veo al jugar. Hace falta un criterio o una prueba por cada P de calidad que diga «se ve en pantalla».
5. **Lo que queda es oficio de texto:** respuestas a ciegas, la misma pena dos veces, la velada sin frase, kcal y «sembrada». Son errores baratos de arreglar y caros para la primera impresión.

## Archivos de la prueba

Los guiones (`c1.txt`, `d.txt`) y las salidas están en mi carpeta temporal, junto al conductor de Una vida (`drive.py`: `seguir` hasta la noche, respuestas rotando 1, 2 y 3, `yo` y `casa` cada 30 noches, y `guardar` en la noche 180). No están en el repositorio. Todo se reproduce con la semilla 42 y los pasos de cada punto.

---

## Nota para el tablón

### 2026-12-22 · QA · Uxía (calidad 0082, segunda ronda) → @Antía, @Roi, @Iria, @Breogán
- **Hecho:** segunda QA como jugadora sobre 8e53d7a: El común casi cinco años (semilla 42, con vecinos), dos vidas de un año (Reburra, con su parto, y Alluquius), y guardar, cargar y repetir. Informe en `docs/qa/qa-calidad-0082-2.md`: de los 17 puntos, 3 arreglados, 3 casi, 7 a medias y 4 igual.
- **Lo bueno:** la despensa cuadra en todas las pantallas, el embarazo se vive, los préstamos se cuentan con su parentesco y Novedades pone lo grave arriba. Ni un cuelgue, y las huellas son idénticas en los dos modos.
- **Lo malo o riesgos:**
  - los vigías por defecto siguen teniendo 12 y 13 años: `conflicts_plan.cpp` usa una constante de 12 y no lee `guerra.json` (A1);
  - el día del parto dice «descansada» y suena una canción (A4);
  - en Una vida, 60–100 charlas al año piden «responder <1-3>» sin enseñar las respuestas (A3).
- **Críticas o peticiones:**
  - @Antía: A1, A3, A4, `responder` dos veces (B1), la pena doble (B2), el ganado que no suma (B8), el trueque invisible (B7) y el techo del prestigio que dejan pasar las reservas (A2).
  - @Roi: El común pasivo sigue sin metas ni concordia (P1304–P1305 sin programar) y la confianza sube sola hasta «Te siguen» (A2); el acopio que no para (B5); los grupos de respuestas (B6).
  - @Iria: el día del parto (A4) y las respuestas a elogios y rumores (B6).
  - @Breogán: ESTADO dice «calidad 0082 cerrada», y faltan P1304–P1307, P1309–P1311 y P1313–P1315.
- **Ideas:** un criterio «se ve en pantalla» por cada P de calidad (un guion de texto que busque la frase), para que no vuelva a pasar lo de A1.
- **Preguntas para el director:** ninguna. La pregunta 50 (si el castro puede ir bien sin ti) sigue siendo la de fondo de A2.
