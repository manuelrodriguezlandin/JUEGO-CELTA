# El monte que vuelve · Campos, sendas y leña cuando nadie los trabaja (propuesta)

_Estado: **propuesta de Roi (jugabilidad), 17-12-2026 (mañana)**, sobre la directriz del director [0057](../decisiones/0057-conflictos-con-intervencion-y-monte-que-crece.md) §4 («si no se desbroza ni se recogen las cosas naturales, va creciendo como pasa en la vida real»). Amplía las zonas de trabajo ([ADR 0055](../decisiones/0055-zonas-y-encargos.md); [`modos-de-juego.md`](modos-de-juego.md) §7.5) y las sendas (P431). Base: Iria, `docs/historia/paleoambiente.md` §2.5 (17-12). Sin revisar por Iria, Antía ni Xoán. **Al día con [0060](../decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md) (17-12, tarde): 32a, el monte se puede quemar, con riesgo (§3.6); M1 con el fuego, cerrado para programar (§5).** Detalle: **P574–P581, P603, P604 y P606**._

_Todo **sin medir**: hoy el núcleo solo hace rebrotar la leña (25 % al año, `zonas.json`)._

---

## Resumen (para el director)

- **El paisaje recuerda lo que haces.** Un campo que se deja se llena de hierba y zarza el primer año, de tojo y retama a los 2–4, es **matorral cerrado a los 6** (ya no se ara sin rozar) y, si hay bosque cerca, **asoman abedules a los 12 y es un bosquete a los 25**. Sin árboles cerca que den semilla, se queda en tojal.
- **Las sendas que nadie pisa se cierran:** la hierba las tapa el primer año y el tojo y la zarza **las cierran a los 3** (2–5). El surco se ve durante décadas y se reabre en poco tiempo.
- **El monte cortado para leña rebrota** (4 años para la leña menuda, como ya hace el juego).
- **Lo frenan** cultivar, pastar (las cabras comen hasta el tojo), rozar (el tojo es cama del ganado y abono) y **quemar** (decidido, 32a).
- **Quemar** un trozo de monte es una obra pequeña de un día a finales del invierno: la decide la asamblea o la ordenas tú si el monte es comunal. Deja pasto tierno y abre campo. Con viento o sequía, el fuego puede **escaparse** a lo de otra casa o de otro castro, y eso abre un conflicto; muy rara vez llega a un tejado. El dilema: **quemar mañana o esperar a que calme el viento y perder el momento** (§3.6).
- **No es una tarea más:** lo que la gente usa se mantiene solo (el campo trabajado, la senda pisada, el pasto con ganado). Lo que dejas de usar es lo que se cierra, y reabrirlo cuesta trabajo. El dilema: **¿cuánto puedes abarcar con la gente que tienes?**

## 1. Objetivo y sensación de juego

- **Consecuencias lentas y visibles.** Abandonar un campo no se castiga al día siguiente: se ve cerrarse estación a estación y se paga cuando quieres volver.
- **El mapa cuenta la historia del castro.** Un castro que creció tiene campos abiertos y sendas marcadas; uno que perdió gente, campos tragados por el tojo y sendas borradas. Como en *Banished* o *Manor Lords*, pero con los ritmos de Galicia.
- **Nada de microgestión:** el jugador no mantiene nada a mano. Decide qué abrir, qué dejar y qué reabrir.
- **Lo que no queremos:** un contador que obliga a «desbrozar» cada pocos días (mantenimiento sin decisión), ni un monte que se cierra tan deprisa que castiga una mala estación.

## 2. Qué ve y qué hace el jugador

**En el mapa** (vista del castro; requisitos para Xoán, P578):
- Cada sitio, campo y senda pinta su **etapa** (§3) con su vegetación: hierba y zarza en los bordes → manchas de tojo y retama (*xesta*, *Cytisus*; amarillas en flor: el tojo de invierno a primavera, la retama en primavera) → matorral cerrado oscuro → abedules claros por encima → bosquete.
- Las **sendas** se ven más o menos marcadas según el paso (P431), y una senda tapada o cerrada se dibuja como un rastro que se pierde en el matorral.

**En las zonas** (panel «Zonas», `modos-de-juego.md` §7.5.1), una palabra más por fila:
- campo: «bien cuidado» · «se le mete la zarza» · «se cierra de tojo» · «matorral: hay que rozar antes de arar» · «ya es monte»;
- leña: «el monte da leña» · «aclarado» · «rebrota» (como hoy);
- pasto: «buen pasto» · «se mete el tojo» (el pasto rinde menos) · «cerrado».

**En la ayuda inteligente** (`construccion.md` §5): al marcar una zona en un sitio cerrado, la tarjeta dice el trabajo de reabrirla («Matorral cerrado: unas 30 jornadas de rozar antes de sembrar»).

**Lo que hace:**
- **Dejar** un campo o una zona (no marcarla, quitarla o que su casa ya no pueda): empieza a cerrarse.
- **Reabrir:** rozar un campo o un pasto es un **encargo o una obra pequeña** (según su tamaño); roturar monte nuevo sigue siendo la norma 111. Abrir una senda cerrada, un encargo de un día o dos (P431: «desbrozar»).
- **Frenar sin trabajar:** llevar ganado a un sitio (pasto) lo mantiene en matorral bajo; cabras sobre todo.
- **Quemar** (decidido, 32a; §3.6): ordenarlo en el monte comunal, proponerlo en la asamblea si es compartido, o pedírselo a una casa para lo suyo; elegir el día, o dejar que la gente espere al primer día bueno.

**En Una vida:** se ve lo mismo a ras de suelo (el tojo que araña, la senda que se pierde) y se puede rozar como tarea (gesto de hoz o podón; `construccion.md` §7, gestos comunes).

## 3. Reglas (P574–P577)

### 3.1 La etapa de cada trozo de terreno

Cada **sitio** de `zonas.json`, cada **campo** y cada **senda** lleva un contador: **años sin trabajo** (en días). Su etapa sale del contador (Iria §2.5.1 y §2.5.4; todo [RECONSTRUCCIÓN]):

| Etapa | Años sin trabajo | Qué se ve | Efecto en el juego |
|---|---|---|---|
| 0 · Trabajado | 0 | Campo, pasto o claro | Rinde normal |
| 1 · Se le mete la zarza | 0–1 | Hierba y malas hierbas; zarza y helecho por los bordes | Campo: −10 % si no se escarda; senda tapada |
| 2 · Brotes de tojo | 2–4 | Tojo, retama y brezo: de un cuarto a la mitad | Campo: hay que rozar antes de arar (poco); pasto −25 % |
| 3 · Matorral cerrado | **6** (4–8) | Matorral de 1–2 m | No se ara sin rozar; senda cerrada; pasto −60 %; da leña menuda |
| 4 · Matorral alto con árboles | **12** (8–20), con bosque a menos de 200 m | Matorral de 2–3 m y abedules por encima | Rozar cuesta el doble; refugio de caza |
| 5 · Bosquete | **25** (15–40), con semilla cerca | Abedul con roble debajo | Es bosque: leña y caza; roturar = norma 111 |
| 6 · Robledal joven | **50** (30–80) | Robledal claro | Bosque |

- **Sin semilla de árbol cerca** (ningún bosque a menos de 200 m), la etapa se queda en **3–4 sin árboles** (tojal viejo). El fuego como freno de la sucesión es [CONSENSO] (Izco et al. 2006: 17); que sin semilla cerca no haya bosque es [RECONSTRUCCIÓN] (botánica general y un estudio del Macizo Central Ourensano visto solo en el buscador, [SIN VERIFICAR]).
- **Lo acelera:** bordes que ya son monte y vegas húmedas (×1,25, equilibrio). **Lo que no vuelve:** en laderas quemadas y aradas muchas veces, el suelo se empobrece y el brezal se queda (Iria §2.5.1, [CONSENSO] sobre el registro): un sitio así pierde calidad para siempre (−0,1, equilibrio).

### 3.2 Lo que lo frena (P575)

| Freno | Efecto | Base |
|---|---|---|
| **Cultivar** | Un año con siembra y siega vuelve el contador a 0 | Obvio |
| **Pastar** | Ganado en el sitio por encima de una carga: el contador no pasa de la etapa 2 con vacas y ovejas (comen hierba y brotes), ni de la 1 con cabras (1 cada 1–2 ha) o caballos (1 cada 2–4 ha), que comen también el tojo; los caballos eran raros en un castro (`ganado-rebanos-y-manejo.md`) | Rigueiro et al. 2002: 115 ([CONSENSO] actual; [RECONSTRUCCIÓN] para el Hierro) |
| **Rozar** | Vuelve el contador a la etapa 1; da **tojo** para cama del ganado y abono ([RECONSTRUCCIÓN] para el Hierro) (y leña menuda) | Izco et al. 2006: 19 |
| **Quemar** (decidido, 32a; §3.6) | Vuelve a la etapa 1 en un día, deja rebrote tierno para el pasto; riesgo de que se escape | Izco et al. 2006: 17–18 |

### 3.3 Las sendas (P576)

| Paso | Estado | Efecto en el camino (equilibrio) |
|---|---|---|
| Casi diario | **Abierta** | Normal |
| Una o dos veces al mes | **Estrecha** | +10 % de minutos |
| Sin paso: tras 1 año (0,5–1) | **Tapada** (se ve y se anda) | +25 % |
| Sin paso: tras 3 años (2–5), en monte | **Cerrada** a la marcha | +60 %, o abrirla (1–2 jornadas por cada 10 minutos de senda) |
| Dentro de bosque cerrado | Se cierra más despacio | Plazos ×2 |

- **El paso lo cuenta la agenda:** cada ida a un sitio pisa su senda. No hace falta nada nuevo para mantenerla: si la gente va, se mantiene (Iria §2.5.2, [RECONSTRUCCIÓN] sin fuente).
- **Una senda cerrada** hace que la agenda prefiera otro sitio (el camino pesa en la ayuda, P545) y que un encargo allí diga «hay que abrir la senda».

### 3.4 La leña (P579)

- **Leña menuda** (ramas, rebrotes, tojo, brezo): se queda el **25 % de rebrote al año** de `zonas.json` (rango 15–35 %; Iria §2.5.3: prudente en masa y razonable en años).
- **Leña gruesa** (troncos de roble), si un día se separa como recurso: **5 % al año** (3–7 %, turno de 15–30 años; analogía inglesa [SIN VERIFICAR]).
- **Un robledal talado a matarrasa con ganado dentro** no vuelve a robledal: pasa a matorral (etapa 3 sin árboles).
- **El matorral es leña:** un campo dejado en etapa 3 da leña menuda; así el abandono tiene una cara útil.

### 3.5 Cuánto cuesta reabrir (P577; equilibrio, sin fuente)

No hay ninguna cifra leída del trabajo de rozar (Sobrado Correa 2023, bloqueado; `trabajo-tiempos-y-rendimientos.md`: «sin dato»). Propuesta para medir:

| Etapa | Jornadas por hectárea | Rango |
|---|---|---|
| 1 | 3 | 2–5 |
| 2 | 10 | 6–15 |
| 3 | 30 | 20–45 |
| 4 | 60 (y tocones) | 40–90 |
| 5–6 | Roturar (norma 111) | — |

Un campo de casa (0,75 ha, P542) en matorral cerrado: unas **22 jornadas**, lo que cuesta una semana de toda una casa. Es lo bastante caro para que dejar un campo duela y lo bastante barato para reabrirlo en invierno.

### 3.6 Quemar el monte (decidido, 32a; detalle P603 y P604)

**Base:** el fuego como freno de la vuelta al bosque y el rebrote tierno para el ganado son [CONSENSO] para el monte gallego (Izco et al. 2006: 17–18); en el registro del Hierro hay quemas (Campo Lameiro, Cruz do Bocelo; `paleoambiente.md` §2.3). Sembrar dos años el monte quemado es [RECONSTRUCCIÓN] por analogía con las estivadas modernas, sin centeno; quemar **a finales de invierno** es una **elección del estudio, sin fuente** (Iria, 17-12; entrada del códice).

**Qué es:** una **obra pequeña de un día**. Por la mañana se roza el cortafuegos y por la tarde se quema el trozo, con **4–8 personas** vigilando con ramas.

**El cortafuegos, solo del lado de riesgo** (decidido por Roi el 17-12 con la revisión de Iria; P603): un trozo de 25 ha tiene unos 2 km de borde, y rozar una faja de 2–3 m alrededor lleva 5–10 jornadas. Por eso no se roza todo el borde: solo **el lado que da a lo que no se quiere quemar** (campos, casas u otro castro), aprovechando arroyos, caminos y pasto pisado. El lado que da a vuestro propio monte se deja sin faja.
- **Cuánto trabajo:** en Castrolandín, el lado de riesgo mide **200–600 m**, que son **1–3 jornadas** (a 3–5 jornadas por km, la cuenta de Iria). Con 4–8 personas sale en una mañana. Si pasa de 600 m (un trozo con campos o casas por dos lados), el cortafuegos se hace **el día antes** y la quema es una obra de dos días.
- **Lo que cambia en el escape:** las lindes con cortafuegos (campos, tejados, otro castro) usan la fórmula de abajo tal cual. Las lindes sin faja, hacia otro trozo de vuestro monte, llevan **×3**. El fuego corre más hacia lo vuestro, que es lo que se acepta al quemar así, y eso no abre conflicto (solo gasta la leña y la caza de ese trozo).
- **Por qué esto y no trozos de 3–8 ha:** con trozos pequeños, el collado (150 ha) pasaría de 6 a 20–50 trozos, cada quema movería poco el pasto del sitio y habría que quemar muchas veces al año para que se notara. Así se queda el tamaño que se ve en el mapa, el trabajo sale realista y el dilema sigue en el mismo sitio: el lado que proteges.

**Los trozos** (P603): cada sitio de monte (lugares `pasto_monte` y `bosque` de `zonas.json`) se parte en **trozos de unas 25 ha** (tantos como hagan falta, 6 como mucho), y cada trozo lleva su propio contador de años sin trabajo (§3.1). En Castrolandín: el monte del castro, 1 trozo; la braña alta, 4; el collado, 6; los robledales y la aliseda, 1–3. Se quema **un trozo** cada vez. El panel enseña el sitio con la palabra de su trozo más cerrado y, al abrirlo, cada trozo.

**Quién decide** (0060: «la decide la asamblea, o la ordenas tú si es comunal»):

| Qué se quema | Quién decide | Cómo |
|---|---|---|
| **Monte comunal de tu castro** (el monte del castro) | **Tú lo ordenas** (orden de lo común) o lo propones en la asamblea | Ordenarlo no cuesta; si se escapa, la cuenta es de lo común y tuya (prestigio; abajo) |
| **Monte compartido con otro castro** (los sitios con `compartido_con`; en Castrolandín, la braña alta y el collado con Alto do Castro; la braña alta linda además con Xinzo, y el robledal del valle y la aliseda del río, con Meira. Tabla por sitio: Iria, [`vecinos-de-castrolandin.md`](../historia/castros/vecinos-de-castrolandin.md) §2.1) | **La asamblea** (propuesta nueva) | Si sale, se avisa al otro castro (un mensajero; sin coste). Quemarlo sin asamblea no se puede |
| **Lo de una casa** (un campo suyo dejado, en etapa 2 o más) | **La casa** | Se lo pides (encargo «quemar», que puede rechazar) o lo hace sola cuando quiere reabrir ese campo |

**Sin jugador (la costumbre):** cada año, si un trozo comunal que se usa de pasto está en etapa 2 o más, el castro quema uno (el más cerrado) el primer día bueno de la ventana. Una casa que quiere reabrir un campo suyo en etapa 2–3 lo quema en vez de rozarlo, si es invierno. Tú puedes pararlo («no quemar este año») o adelantarlo.

**Cuándo:**
- **Ventana:** del **1 de febrero al 31 de marzo** (finales de invierno: elección del estudio, sin fuente). Fuera de ella no se quema.
- **Un día bueno:** sin lluvia en la mañana ni en la tarde; con **al menos 2 días secos** antes (si no, **no prende**: se pierde la jornada y se intenta otro día); **sin viento fuerte**; y **sin sequía** (menos de 10 días seguidos sin llover y sin calor por la tarde).
- **El viento** es un dato nuevo del tiempo del día (propuesta): función pura del día con su propio azar, como el resto del tiempo (0049), con una probabilidad por mes (febrero 25 %, marzo 20 %; equilibrio). Se sabe **desde la víspera** («Mañana sopla del nordeste»), que es lo que hace el dilema.
- **Lo que decides:** «el primer día bueno» (por defecto: la gente espera), «mañana» (aunque sople o esté muy seco) o «no quemar este año». Si la ventana se acaba sin día bueno, se queda sin quemar.

**Qué deja** (P603; cifras de equilibrio, sin medir):

| Efecto | Cuánto | Base |
|---|---|---|
| El trozo vuelve a la **etapa 1** (contador a 0) | En el día | Como rozar, sin las jornadas |
| **Suelo negro** que rebrota | 20 días negro; luego verde | Xoán: el arte de 0060 |
| **Pasto tierno** | Rendimiento de pasto del trozo ×1,5 (1,3–1,8) desde el día 20 hasta el 30 de septiembre | [CONSENSO] cualitativo (Izco et al. 2006); la cifra, equilibrio |
| **Abrir campo** | Un trozo quemado que estaba en etapa 2 o más se puede marcar como campo ese año (**campo de monte**): reabrirlo cuesta la cuarta parte de §3.5 y da **2 cosechas** con la calidad del sitio; después vuelve a contar (descanso) | [RECONSTRUCCIÓN]: estivadas, sin centeno |
| **Leña menuda** del trozo | A 0; rebrota con su 25 % al año (§3.4) | — |
| **Caza** en el sitio | −50 % durante 60 días | Propuesta |
| **Suelo que se pierde** | 3 quemas en 10 años en un trozo de ladera: −0,1 de calidad para siempre (P574) | Iria §2.5.1 |

**El fuego que se escapa** (P604; Antía, postura de 0060: propagación determinista una vez al día, solo los días de quema, con su propio azar):
- **El mapa del fuego:** cada trozo de monte, cada campo de cada casa, lo de cada otro castro que linda y **los tejados** del castro son nodos; las lindes entre ellos van en los datos de cada sitio (`zonas.json`, §5.4).
- **A qué otros castros puede llegar** (Iria, [`vecinos-de-castrolandin.md`](../historia/castros/vecinos-de-castrolandin.md) §2 y §4): a **Alto do Castro, Meira y Xinzo**, que lindan; a **Montesandeu** solo cruzando el río (su linde lleva ×0,1); **nunca a Castroloureiro ni a Castrovite**, ni a los de fuera.
- **El día de la quema, una sola vez y en orden fijo:** desde el trozo que se quema, el fuego salta a cada nodo que linda con la probabilidad

  **2 % × combustible del destino × viento (×4 si sopla) × sequía (×3 con sequía) × gente (×2 con menos de 4 personas; ×0,5 con 6 o más)**

  y, desde lo que ha prendido, **una vuelta más** a la mitad de probabilidad. Ahí se para (la noche y el relente lo apagan; propuesta).
- **Lindes sin cortafuegos** (hacia otro trozo de vuestro monte): ×3 en la primera vuelta.
- **Combustible** (propuesta): campo trabajado o sembrado 0,2 · etapa 1: 0,3 · etapa 2: 1 · etapa 3: 1,5 · etapa 4: 1,2 · bosque (5–6), húmedo en invierno: 0,5 · **tejados: 0,1** (solo lindan con el trozo junto a las casas).
- **Cuenta a mano** (no es medición): un día bueno con 6 personas y tres lindes en etapa 2 da un escape cada 30 quemas o así; quemar «mañana» con viento y sequía y 4 personas, más de una vez de cada tres. Un tejado, con la costumbre, menos de una vez en 500 quemas (MV12).

**Qué pasa cuando se escapa:**

| Adónde | Qué pasa | Conflicto ([`conflictos.md`](conflictos.md) §4.1) |
|---|---|---|
| Otro trozo de monte vuestro | Se quema también (etapa 1, con sus efectos) | Ninguno |
| **El campo de otra casa** | Si estaba sembrado (cereal de invierno), pierde del 30 al 100 % de esa cosecha; si no, nada más | **A**, «fuego que se escapa»: peso 2 si había siembra, 1 si no |
| **Lo de otro castro** (Alto do Castro, Meira, Xinzo; muy rara vez Montesandeu) | Su monte o su pasto quemado | **B** con ese castro: peso 1 (monte) o 2 (pasto en uso o campo); sube el recelo |
| **Un tejado** (muy rara vez) | La cubierta de la casa más cercana se quema: la casa queda sin techo y hace falta una obra de reparación (construcción, 0043). Nadie muere: es de día y se sale a tiempo (propuesta) | **A**, peso 3, contra quien quemó |

- **Quién responde:** la casa que quemó; si fue el monte comunal, **lo común** (paga la reserva) y, si lo ordenaste tú, **−5 de prestigio** y −5 de confianza de la casa dañada (27a). Si lo decidió la asamblea, el recelo se reparte (nadie pierde prestigio).
- **Lo que se ve:** humo en el monte en febrero, la mancha negra en el mapa ilustrado y, si se escapa, una tarjeta que corta el tiempo con lo quemado y la cuenta que se abre.

**La tarjeta de la quema** (requisitos para Xoán; palabras, nunca porcentajes, P569):
```
QUEMAR EL MONTE DEL CASTRO · trozo de arriba · etapa: se cierra de tojo
Mañana: sin viento; la tierra lleva 3 días seca.   Lo más probable: buen día.
Linda con: el campo de Burnus (sembrado), la braña alta.
  [Quemar el primer día bueno]   [Quemar mañana]   [No quemar este año]
```

## 4. Interacción con otros sistemas

- **Zonas (0055):** la etapa del sitio entra en la calidad y en el rendimiento (pasto, campo), en el camino (senda) y en las palabras del panel. Una zona quitada empieza a cerrarse.
- **Comida:** el campo en etapa 1–2 sin escarda rinde menos; en etapa 3 no se siembra hasta rozarlo.
- **Agenda:** las idas a un sitio pisan su senda (paso); rozar es una tarea nueva (de invierno sobre todo, temporada baja).
- **Ganado:** el pasto mantiene el monte bajo; el tojo rozado es cama del ganado.
- **Construcción:** el tojo y el brezo rozados sirven como cubierta de urgencia (ya en `construccion.json`, analogía).
- **Caza (H1.5):** el matorral alto y el bosquete dan refugio a corzos y jabalíes (más caza cerca de los campos dejados).
- **Conflictos:** el monte comunal y sus turnos de roza y quema son una causa de lindes; una quema que se escapa a lo ajeno abre un conflicto A o B ([`conflictos.md`](conflictos.md) §4.1; §3.6 aquí).
- **Vecinos (31a):** el fuego puede escaparse a lo de un vecino que linde y abrir un conflicto con su registro ([`conflictos.md`](conflictos.md) §8).
- **Tiempo del día (0049):** la quema lee la lluvia, los días secos y el calor; el viento es un dato nuevo del día, con su propio azar.
- **Asamblea y mando (0028, 27a):** propuesta nueva para quemar lo compartido; prestigio y confianza si se escapa lo que ordenaste.
- **Paisaje de época:** el brezal y el tojal del Hierro (`paleoambiente.md` §2.3) son lo que queda cuando se roza y se quema; el juego debe llegar a ese paisaje solo, por lo que la gente hace.

## 5. Qué entra primero: M1 con el fuego, cerrado para programar (P606)

### 5.1 Qué entra

- **M1 (núcleo y texto):** contador por trozo de monte, por campo y por senda; etapas 0–3 con sus efectos en el campo y el pasto; frenos de cultivo, pasto y roza; sendas por sitio con el paso de la agenda; palabras en `zonas` y en la ayuda; rozar como encargo; **y la quema entera de §3.6** (quién decide, ventana y día bueno con el viento, efectos, campo de monte, fuego que se escapa y sus conflictos con C1).
- **M2, después:** etapas 4–6 (necesitan partidas de décadas), leña gruesa, el mapa en Unreal. El suelo que se pierde entra en M1 solo por las quemas (§3.6).
- **Dependencias:** los conflictos que abre el fuego necesitan C1 ([`conflictos.md`](conflictos.md) §11); hasta entonces, el escape se registra como suceso y no abre nada. El prestigio de una quema ordenada que se escapa, 27a.

### 5.2 Órdenes (propuesta; Antía fija los códigos)

| Código | Orden | Parámetros | Quién |
|---|---|---|---|
| 720 | Quemar | sitio; trozo; cuándo (el primer día bueno, mañana aunque sople, no quemar este año) | El común, en el monte comunal |
| 710 (existente) | Encargo «quemar» o «rozar» | persona de la casa; lugar; días | El común, a una casa para lo suyo |
| — | Propuesta de la asamblea «quemar el monte compartido» (tipo **114**, detrás del 113 de conflictos) | sitio; trozo | El común; en Una vida, la cabeza de casa |

- La quema es una actividad nueva de la agenda (`quemar`, código al final de `actividades.json`), un día, mañana y tarde, en el lugar del sitio. En Una vida tu persona va si le toca o si quiere (`hacer quemar`), y el escape le llega como relato.

### 5.3 Comandos del texto

`monte` (sitios y trozos con su etapa, si están quemados y cuándo se puede quemar) · `quemar <sitio> [trozo] [mañana]` · `no-quemar <sitio>` · `encargo <casa> quemar|rozar <lugar>` (ya existe la forma). El **viento de mañana** sale en la línea del tiempo del día. La vista de pruebas da las probabilidades de escape de cada linde.

### 5.4 Datos propuestos

**`data/monte.json`** (nuevo; con `certeza` y `fuentes`):
- `etapa` (código fijo): años de cada etapa, efectos en campo, pasto y senda (§3.1).
- `freno`: cultivar, pastar (carga por especie), rozar (§3.2).
- `senda`: estados y su efecto en el camino (§3.3).
- `reabrir`: jornadas por hectárea y etapa (§3.5).
- `quema`: `trozo_ha` 25, `trozos_max` 6, `meses` [2, 3], `dias_secos_min` 2, `sequia_dias` 10, `viento_mes` (probabilidad por mes), `gente_min` 4, `gente_buena` 6, `pasto_factor` 1,5, `pasto_desde_dia` 20, `campo_monte_reabrir` 0,25, `campo_monte_cosechas` 2, `caza_factor` 0,5, `caza_dias` 60, `suelo_quemas` 3 en 10 años, `suelo_perdida` 0,1, `costumbre_etapa_min` 2.
- `escape`: `base` 0,02, `combustible` por etapa (y campo, bosque, tejado), `viento` 4, `sequia` 3, `poca_gente` 2, `mucha_gente` 0,5, `segunda_vuelta` 0,5, `cosecha_perdida` [0,3, 1].

**`data/zonas.json`**, campos nuevos por `sitio`: `linda_con` (otros sitios), `linda_castro` (Alto do Castro o el código de un vecino de `vecinos.json`, con su factor: 1, o 0,1 si hay un río por medio), `junto_casas` (si linda con los tejados), `compartido_con` (castro con el que se comparte), `ladera` (para el suelo que se pierde). Los valores de Castrolandín los cierro con Iria a partir de su ficha de vecinos.

### 5.5 Sucesos (propuesta; Antía fija los códigos)

| Suceso | Valor (propuesta) |
|---|---|
| Quema | sitio, trozo y resultado: hecha, no prendió, se acabó la ventana |
| Fuego escapado | de qué trozo, adónde (trozo, campo de una casa, otro castro, tejado) y lo perdido |
| Cambio de etapa | sitio, trozo, campo o senda, y la etapa nueva (para el panel y la crónica) |

### 5.6 Rendimiento

- El monte, una vez al día por trozo (unos 20 en Castrolandín), por campo y por senda; nada por persona.
- El fuego, **solo los días de quema** (uno o dos al año): el resto de días cuesta 0.

## 6. Métricas (P581; propuesta, sin medir)

| N.º | Qué | Objetivo |
|---|---|---|
| MV1 | Años hasta matorral cerrado de un campo dejado, sin pasto | 4–8 (6) |
| MV2 | Años hasta abedules con bosque cerca / sin bosque | 8–20 / nunca |
| MV3 | Senda sin paso: tapada / cerrada | 0,5–1 / 2–5 años |
| MV4 | Senda con la agenda normal (Castrolandín, 20 años) | Las de los sitios usados siguen abiertas el 100 % del tiempo |
| MV5 | Pasto con su carga de ganado | No pasa de la etapa 2 en 20 años |
| MV6 | Castro que pierde un tercio de la gente (crisis) | A los 10 años, al menos un campo y una senda cerrados que se ven en el panel |
| MV7 | Jornadas de reabrir por castro y año en una partida normal | Menos del 3 % del trabajo del año (no es una tarea fija) |
| MV8 | Coste | ≤ 20 ns por persona-día |
| MV9 | Quemas al año por castro con la costumbre (sin jugador) | 0,5–2 |
| MV10 | Escapes con la costumbre (días buenos) | 2–8 % de las quemas |
| MV11 | Escapes quemando siempre «mañana» aunque sople o esté seco (jugador automático) | 20–45 % de las quemas |
| MV12 | Tejados quemados | Con la costumbre, ≤ 1 cada 500 quemas; forzando, más de 0 (existe) |
| MV13 | Pasto del trozo quemado ese verano | +30 a +60 % frente al mismo trozo sin quemar |
| MV14 | Monte comunal con su costumbre de quemas, 30 años | No pasa de la etapa 2; pierde calidad solo con 3 quemas en 10 años |
| MV15 | Conflictos por fuego | ≤ 0,3 al año por castro (dentro de CF1); ninguno con Castroloureiro, Castrovite ni los de fuera |
| MV16 | Coste del fuego | 0 los días sin quema; ≤ 2 µs por quema; MV8 sigue |

- **Herramienta:** `galsim_monte_criteria --semillas 50 --anios 30 --comprobar` (MV1–MV16; `--fuego` solo las de la quema), con jugadores automáticos («la costumbre», «quemar siempre mañana», «no quemar nunca»).

## 7. Riesgos

- **Mantenimiento sin decisión:** si los sitios usados se cierran, sería una tarea fija aburrida. Por eso lo que se usa se mantiene solo (MV4, MV7).
- **Demasiado lento para verse:** con 6 años hasta el matorral cerrado, una partida de un año casi no lo ve. En la campaña de unos 20 años sí, y un castro que pierde gente lo ve en pocas estaciones (etapa 1–2). No se acelera sin preguntar: sería licencia.
- **Cifras sin fuente:** años de cada etapa, cierre de sendas y jornadas de rozar son [RECONSTRUCCIÓN] o equilibrio. El códice lo dice.
- **El fuego como botón gratis:** si quemar sale siempre bien, es rozar sin trabajo y el dilema desaparece. Por eso el día bueno hay que esperarlo, la ventana es corta y quemar con viento se paga (MV10–MV11).
- **El fuego como castigo injusto:** si se escapa en días buenos, el jugador lo siente como azar. Por eso la víspera se sabe el viento y la tarjeta dice «lo más probable».
- **Un tejado quemado es un golpe grande** para una casa en pleno invierno. Por eso solo linda el trozo junto a las casas, con combustible 0,1, y nadie muere.

## 8. Provisionales y preguntas

- **Provisionales P574–P581** en [`provisionales.md`](../decisiones/provisionales.md): etapas por sitio, campo y senda (P574), frenos (P575), sendas (P576), coste de reabrir (P577), lo que se ve (P578), leña (P579), lo usado se mantiene solo (P580) y métricas MV1–MV8 (P581). **De 0060:** la quema (P603), el fuego que se escapa (P604) y M1 con el fuego cerrado, con MV9–MV16 (P606).
- **Preguntas:** ninguna abierta. La 32 se respondió con la ★ (32a) en [0060](../decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md).

## 9. Listas

**→ Iria:** la entrada del códice de la quema (0060); qué sitios de Castrolandín se comparten con Alto do Castro, Meira o Xinzo y con quién linda cada uno (`compartido_con`, `linda_castro`, §5.4); si la ventana del 1 de febrero al 31 de marzo (elección nuestra, sin fuente) te parece razonable; jornadas de rozar por hectárea (Sobrado Correa 2023, si se abre); qué plantas nombra la gente («toxo», «xesta», «uz», «carqueixa») según la guía de habla.

**→ Antía:** §5 entero (M1 con el fuego: trozos, quema, viento del día, escape, órdenes, comandos, `monte.json`, campos de `zonas.json`, sucesos) y MV1–MV16 en `galsim_monte_criteria`. Los conflictos del fuego, con C1.

**→ Xoán:** las etapas en el terreno (y la flor amarilla del tojo y la retama por estación), la senda que se pierde, la palabra en el panel de zonas; **el humo de la quema, el suelo negro que rebrota verde en semanas y la mancha quemada en el mapa ilustrado** (0060), y la tarjeta de la quema (§3.6).
