# El monte que vuelve · Campos, sendas y leña cuando nadie los trabaja (propuesta)

_Estado: **propuesta de Roi (jugabilidad), 17-12-2026 (mañana)**, sobre la directriz del director [0057](../decisiones/0057-conflictos-con-intervencion-y-monte-que-crece.md) §4 («si no se desbroza ni se recogen las cosas naturales, va creciendo como pasa en la vida real»). Amplía las zonas de trabajo ([ADR 0055](../decisiones/0055-zonas-y-encargos.md); [`modos-de-juego.md`](modos-de-juego.md) §7.5) y las sendas (P431). Base: Iria, `docs/historia/paleoambiente.md` §2.5 (17-12). Sin revisar por Iria, Antía ni Xoán. **Al día con [0060](../decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md) (17-12, tarde): 32a, el monte se puede quemar, con riesgo (§3.6); M1 con el fuego, cerrado para programar (§5).** Detalle: **P574–P581, P603, P604 y P606**. **Encargo de M1 para Antía en §10 (18-12, P810–P830).**_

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

**En Una vida:** se ve lo mismo a ras de suelo (el tojo que araña, la senda que se pierde) y se puede rozar como tarea (gesto de hoz o podadera, Iria en `sonido.md` §16.10; `construccion.md` §7, gestos comunes).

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
- **Del encargo (§10, 18-12):** P810–P830.
- **Preguntas:** ninguna abierta (el encargo no cambia el rumbo; no hace falta la 40). La 32 se respondió con la ★ (32a) en [0060](../decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md).

## 9. Listas

**→ Iria:** la entrada del códice de la quema (0060); qué sitios de Castrolandín se comparten con Alto do Castro, Meira o Xinzo y con quién linda cada uno (`compartido_con`, `linda_castro`, §5.4); si la ventana del 1 de febrero al 31 de marzo (elección nuestra, sin fuente) te parece razonable; jornadas de rozar por hectárea (Sobrado Correa 2023, si se abre); qué plantas nombra la gente («toxo», «xesta», «uz», «carqueixa») según la guía de habla.

**→ Antía:** **el encargo de §10** (sustituye a §5 en lo que difieran); §5 entero (M1 con el fuego: trozos, quema, viento del día, escape, órdenes, comandos, `monte.json`, campos de `zonas.json`, sucesos) y MV1–MV16 en `galsim_monte_criteria`. Los conflictos del fuego, con C1.

**→ Xoán:** las etapas en el terreno (y la flor amarilla del tojo y la retama por estación), la senda que se pierde, la palabra en el panel de zonas; **el humo de la quema, el suelo negro que rebrota verde en semanas y la mancha quemada en el mapa ilustrado** (0060), y la tarjeta de la quema (§3.6).

## 10. Encargo M1 para Antía (Roi, 18-12-2026; P810–P830)

**Orden:** M1 va después de M2 (0060). Todo lo de aquí es detalle sobre lo decidido (32a de 0060, 0057 §4) y sobre P574–P581, P603, P604 y P606: **no necesita al director**. Equilibrio **sin medir**: lo mide Antía con §10.9 y, si algo no cumple, mueve el parámetro que dice §10.10 antes de tocar reglas. **Nombres:** «M2» ya es la charla de Una vida; lo que §5 llamaba M2 del monte (etapas 4–6, leña gruesa, Unreal) pasa a llamarse **«monte 2»** (P810). Lo marcado **[→ IRIA]** lo revisa Iria antes de integrar.

### 10.1 Etapas de programación (P810; cada una compila, pasa sus pruebas y se integra)

| Etapa | Qué entra | Criterios |
|---|---|---|
| **M1a · El monte que vuelve** | Datos, cargador, validador y robustez; nodos (trozos, campos, sendas); contadores y etapas 0–3; frenos (cultivar, pastar, rozar); campo de cada casa con su roza; pasto → leche; sendas; palabras en `zonas` y `monte`; suceso 82–83 | MV1, MV3–MV8, MV17 |
| **M1b · La quema** | Viento del día; ventana y día bueno; órdenes 720–722 y propuesta 114; costumbre del castro, de las casas y de Alto do Castro; efectos (pasto tierno, leña, caza, campo de monte, suelo); sucesos 80, 84, 85 | MV9, MV13, MV14, MV16 |
| **M1c · El fuego que se escapa** | Mapa de lindes; fórmula; daños en monte, campos, tejados y vecinos; conflictos (causa 7) y mando; suceso 81 | MV10–MV12, MV15 |

El texto (§10.7) va con cada etapa. Guion nuevo `sim/tests/guiones/monte.txt` (un año desde el otoño con una quema ordenada «mañana» y otra «el primer día bueno») con su `texto_monte` y `monte_guardar`, como los de las zonas.

### 10.2 Sistema y quién lee a quién

- **`MountainSystem`** (`mountain.hpp`, `data/monte.json`), registrado **el último**, detrás de `ConflictSystem` (los bloques son posicionales). Apagado y sin estado salvo con `FoundingOptions::mountain` (por defecto `false`; lo encienden el texto, `galsim --agenda` y las herramientas de criterios), así que **la huella de oro y las de la fundación sin monte no cambian**; cambian a propósito las del texto y las de `galsim --agenda`. Necesita las zonas (sin zonas, no enciende). En Una vida también (el paisaje es el mismo; solo no hay órdenes 720–722).
- **Flujo `MONT`** por (castro, nodo, día) para lo que sortea: el umbral de la etapa 3 de cada nodo (función pura de la semilla y el nodo, sin estado), el escape y el tejado.
- **Nadie escribe en otro** (patrón de 0055 y 0063):
  - **Zonas → monte:** `ZonesSystem::site_days()` (derivado, de hoy): por sitio, si hubo alguien (cualquier franja, en zona, encargo o «donde caiga») y cuántas franjas de `pastorear`. Lo de «donde caiga» se apunta al **sitio por defecto** de su lugar y tipo (`default_site(lugar, tipo)`: el más cercano que admite el tipo; pastar sin zona = el monte del castro).
  - **Monte → zonas:** `path_factor(sitio)` (minutos de camino ×1, ×1,10, ×1,25 o ×1,60), `hunt_factor(sitio)` (caza ×0,5 los 60 días tras una quema) y `wood_burnt(sitio)` (las zonas de leña de un sitio quemado pierden la parte del trozo: existencias × (1 − 1/trozos del sitio); las existencias sin zona no se tocan, P827). La ayuda de las zonas cuenta el camino con `path_factor` (una senda cerrada pesa).
  - **Monte → agenda:** `plan_view()` al empezar el día: la quema de hoy (sitio, trozo, quién la hace y gente que pide) y los que rozan (casa, campo). La agenda los pone con su propósito de azar nuevo **9** (`kPurposeMountain`), detrás de la leña.
  - **Agenda → monte:** el monte lee el plan de hoy (gente en la quema, quién roza, quién trabaja cada campo).
  - **Monte → comida:** `field_open_share(casa)` en cada siembra (la parte del campo abierta; 1 sin monte), `stage1_penalty(casa)` en la cosecha (−10 % la primera cosecha de un campo cogido en etapa 1), `pasture_factor(castro)` en la leche y `burnt_sown(casa)` (lo sembrado perdido ayer por el fuego). Todo derivado del día anterior, como `transfers()` de los conflictos.
  - **Comida → monte:** `FoodSystem::herd_view` (cabezas por especie del castro) para la carga del pasto, y la siembra y la siega de cada casa (`harvested_today()` de M2 y lo mismo para la siembra) para «cultivar».
  - **Monte → construcción:** `roof_fires()` (derivado, de ayer): la casa cuyo tejado ardió. La construcción le quita toda la cubierta con `kWorkDamage` y la causa nueva `work_damage::kFire` = 2; la reparación se abre como la de un temporal.
  - **Monte → conflictos:** el suceso 81 del día anterior, como el 62 (§10.6).
  - **Monte → mando:** el monte anota el suceso 48 con la causa de prestigio nueva **20** `kBurnEscaped` y la confianza con la causa nueva **11** `kFireOnYours` (§10.6).
- **Tiempo:** el viento es nuevo en `weather.hpp` (`DayWeather::wind`), con su **propio flujo `WIND`** (año agrícola, día), así que ninguna lluvia, helada ni calor cambia.

### 10.3 Los nodos y su contador (P811–P816)

**Nodos de cada castro** (ids densos por castro: tipo, sitio, índice):
- **Trozos de monte:** cada sitio con lugar `pasto_monte` tiene `min(6, ⌈hectáreas / 25⌉)` trozos. Castrolandín: el monte del castro 1, la braña alta 4, el collado 6. Los sitios de lugar `bosque` también tienen trozos (1, 3 y 1), pero **en M1 son bosque fijo**: no cuentan ni cambian de etapa (eso es «monte 2»); solo los alcanza el fuego que se escapa (§10.6).
- **Campos:** cada sitio con tipo `campo` tiene `fields_fit(sitio)` campos (hoy 2, 2 y 4: 8 en Castrolandín).
- **Sendas:** una por sitio (14).
- **Tejados** (uno por castro, solo para el fuego) y **cada vecino** de `linda_castro` (solo para el fuego).

**Contador** (P812): días desde el último trabajo. La etapa sale del contador:

| Etapa | Desde (días sin trabajo) | Parámetro |
|---|---|---|
| 0 · Trabajado | 0 | — |
| 1 · Se le mete la zarza | 240 (8 meses: un campo trabajado no pasa nunca de 0, porque entre siega y siembra hay menos) | `etapa1_dias` 240 |
| 2 · Brotes de tojo | 730 | `etapa2_dias` 730 |
| 3 · Matorral cerrado | 4–8 años, sorteado una vez por nodo (flujo `MONT`, sin estado); ×0,8 en los sitios con `acelera` (vegas húmedas y bordes de monte, §3.1) | `etapa3_anios` [4, 8], `acelera_factor` 0,8 |

- En M1 **no hay etapa 4**: el contador sigue contando, pero la etapa se queda en 3.
- **Lo que vuelve el contador a 0** (P813): en un campo, la siembra o la siega de la casa que lo tiene, o acabar de rozarlo; en un trozo, quemarlo (o que lo quemen los vecinos, si es compartido); en una senda, no hay contador: va por días pisados (§10.5).
- **Pastar** (P814; la carga que frena es la media de los meses con ganado fuera de los últimos 12, P981, §10.14): el primer día de cada mes, la carga de cada sitio de pasto es la del mes anterior: cabezas del castro (vaca 1, oveja 0,2, cabra 0,2, caballo 1; cerdo 0, que va al robledal) × la parte de las franjas de `pastorear` del castro que fueron a ese sitio ÷ hectáreas del sitio; en los sitios compartidos se suma `carga_vecino` 0,1 por hectárea (el ganado de Alto do Castro). Con carga ≥ `carga_freno` (0,2 por hectárea), el contador de sus trozos **no pasa del último día de la etapa 2**; si además las cabras y los caballos dan ≥ `carga_freno_cabras` (0,1 por hectárea; con su propio peso `freno_equivalente`: cabra 0,2, caballo 0,4), **no pasa del último día de la etapa 1**. Rigueiro et al. 2002: 115–116 da 1 cabra cada 1–2 ha y 1 yegua cada 2–4 ha para el monte de hoy (aquí, 1 cabra cada 2 ha y 1 caballo cada 4: el borde prudente, P864); la conversión a cabezas es equilibrio.
- **Al fundar** (P816): los campos de las casas fundadoras, a 0 (se rozaron con la historia previa); los campos libres, a 3 años (etapa 2: monte por abrir); cada trozo, con `anios_sin_trabajo` de su sitio en `zonas.json`.

**El campo de cada casa** (P815):
- Una casa con zona de campo tiene **su campo** en el sitio de esa zona. Una casa sin zona recibe cada **1 de octubre** el mejor campo libre (el de menos contador; empate, el más cercano y luego el de menor índice) y lo conserva mientras exista. El campo va con un miembro (`owner`, como `Zone::owner`): si muere o se va, pasa a su casa del día.
- Las casas que no caben (más casas que campos) **siembran como hoy**, sin campo ni roza: M1 no limita la tierra. La tierra que falta llegará con la norma 111 (roturar), que nadie ejecuta aún.
- Un campo sin casa todo un año empieza a cerrarse: es lo que ve un castro que pierde gente.

### 10.4 Rozar y lo que cuesta reabrir (P817)

- **Un campo en etapa ≥ 2 al cogerlo** tiene «parte abierta» 0 y necesita `jornadas_ha[etapa] × hectareas_campo_casa` (etapa 2: 10 × 0,75 = 7,5; etapa 3: 30 × 0,75 = 22,5) jornadas de rozar. En etapa 1, parte abierta 1 y −10 % en su primera cosecha.
- **Quién roza (la costumbre de la casa):** cada mañana libre de noviembre a marzo, hasta **2 adultos** de la casa (de 14 a 65 años, sin tarea protegida, como `wood_runners`) hacen la actividad nueva **`rozar`** en el sitio del campo. Una franja = media jornada × el factor de trabajo de la persona (necesidades y hambre). Con la orden 721 «rozar ya», hasta 3, también por la tarde y en cualquier mes.
- **La siembra:** la comida siembra el campo de esa casa × su parte abierta. Una casa que coge un campo en etapa 3 en octubre siembra poco en invierno y casi todo en primavera.
- **Campo de monte:** un campo quemado en etapa ≥ 2 necesita la **cuarta parte** de las jornadas (`campo_monte_reabrir` 0,25). Las **2 cosechas** de §3.6 no se cuentan aparte en M1: el campo vuelve a ser campo de la casa y se cultiva como los demás (P817).
- **Trozos de monte:** no se rozan en M1 (25 ha en etapa 2 serían 250 jornadas); se queman o se pastan. El tojo para cama del ganado y la leña del matorral (§3.4) quedan para «monte 2» (P827).

### 10.5 Pasto y sendas (P818, P819)

**Pasto → leche** (P818):
- Factor de un trozo: etapa 0–1: 1 · etapa 2: 0,75 · etapa 3: 0,4; **×1,5** desde el día 20 tras quemarlo hasta el 30 de septiembre (pasto tierno); **−0,1 por cada pérdida de suelo** (tope −0,3; §10.6).
- Factor de un sitio: la media de sus trozos. Un campo con tipo `pasto` (la vega) cuenta como trozo en etapa 0.
- **Factor del castro:** la media de los sitios ponderada por las franjas de `pastorear` del último mes, entre 0,5 y 1,25. La comida multiplica por él la **leche** de abril a agosto (`litres_kcal`). Nada más cambia en el ganado.
- La ficha `ganado` del texto lo dice en palabras: «buen pasto» (≥ 0,95) · «el tojo le quita pasto» (0,7–0,95) · «el pasto está cerrado: dan menos leche» (< 0,7).

**Sendas** (P819), por sitio, con los días con alguien en el sitio (`site_days`):
- **Abierta:** ≥ 12 días pisados en el mes en curso o en el anterior → minutos ×1.
- **Estrecha:** pisada en los últimos 270 días, sin llegar a abierta → ×1,10.
- **Tapada:** de 270 a 1 095 días sin pisar → ×1,25.
- **Cerrada:** más de 1 095 días (2 190 si el sitio es `bosque`) → ×1,60.
- Se reabre **usándola** (vuelve a contar días pisados, pagando su recargo) o con la orden **722** «abrir la senda»: 2 adultos, mañanas libres, `senda_jornadas_10min` 1,5 jornadas por cada 10 minutos del sitio; al acabar queda abierta y cuenta como pisada ese día. La agenda la hace con la actividad `rozar`.
- Guardado por senda: último día pisado, días de este mes y del anterior, lo hecho de la orden 722.

### 10.6 La quema y el fuego (P820–P826)

**Viento** (P820): `DayWeather::wind` (sí o no), probabilidad por mes de `clima.json` (`viento_mes`: enero 0,25 · febrero 0,25 · marzo 0,20 · abril 0,15 · de mayo a septiembre 0,10 · octubre 0,15 · noviembre y diciembre 0,25; equilibrio). Es función pura del día: **el de mañana se sabe hoy**. La lluvia de mañana **no** se mira: la tarjeta dice «lo más probable» con la probabilidad de la cadena de hoy (p11 o p01 de `weather.hpp`), nunca con el sorteo.

**El día** (P821): al final de cada día D de la ventana (1-II a 31-III), el monte decide si mañana se quema lo pendiente, con lo que se sabe en D:
- «el primer día bueno»: mañana sin viento, hoy seco con `dry_run` ≥ `dias_secos_min` 2, sin sequía (`dry_run` < `sequia_dias` 10 y sin calor hoy) y mañana no es día de fiesta;
- «mañana»: mañana, haga lo que haga (salvo fiesta, que pasa al día siguiente).
- El día D+1 la agenda manda la cuadrilla (mañana: cortafuegos; tarde: quemar; actividad nueva **`quemar`**). Al final del día, si llovió por la mañana o por la tarde, o `dry_run` de D era < 2, **no prende**: jornada perdida y sigue pendiente. Si no, se quema.
- Si la ventana se acaba sin quemar, el suceso 80 lo dice y se borra lo pendiente.

**La cuadrilla** (P823): pide `gente_buena` 6, como mucho 8, de las casas con más brazos libres (como las zonas). Con menos de 2, se aplaza al siguiente día que valga. En la quema de una casa, sus adultos y los de sus casas parientes (dos generaciones, `Descendants`), hasta 6. El cortafuegos (`cortafuegos_m` del sitio, ≤ 600 m en M1, así que **no hay quemas de dos días**; el validador lo exige) va dentro de la mañana.

**Quién quema** (P822, P824):
- **Orden 720 `kBurn`** (objetivo castro; p0 sitio, p1 trozo (0 = el más cerrado; 1–6 = ese), p2 cuándo: 0 el primer día bueno, 1 mañana, 2 no quemar este año). Solo en sitios **sin** `compartido_con`; en uno compartido, rechazada con `kNotPossible` (el texto dice «eso se lleva a la asamblea»), **también con p2 = 2** (P861): vuestro turno solo se quita votando «no» a la 114. Fuera de la ventana se acepta y espera al 1 de febrero. Solo El común (`is_mountain`, 720–749; Una vida la veta).
- **Orden 721 `kAskHouseField`** (objetivo una persona de la casa; p0: 0 quemar su campo en la ventana, 1 rozar ya). Responde como la oferta de un campo (sí, luego, no y razón, con `ZonesSystem::open_refusal`, así que vale Mandar con la 750). Solo si el campo de esa casa está en etapa ≥ 2.
- **Orden 722 `kOpenPath`** (objetivo castro; p0 sitio). 723–749 libres para «monte 2».
- **Propuesta 114 `kBurnShared`** (p0 sitio, p1 trozo; `asamblea.json`, estación invierno; opciones «sí, el primer día bueno» y «no, este año no»; `necesidad` ganado +0,5, `riesgo` −0,3, `esfuerzo` 0,1). Aprobada, cuenta como una 720 «el primer día bueno» en el sitio compartido. Entra en `is_proposal` cuando entre la 113 (etapa 5 de C1); hasta entonces, comprobación explícita.
  - **Vuestro turno pasa por la asamblea** (P860, revisión de Iria §10.11.3; §3.6 y 0060): la asamblea de invierno (21-XII) anterior a una ventana de vuestro turno lleva **sola** una 114 por cada sitio compartido con el trozo que elegiría la costumbre (si ninguno cumple, no hay 114), con **«sí» por defecto**: es la costumbre, y sale si nadie la tumba. El jugador la tumba proponiendo «no» y ganando el voto (o hablando a las casas). En Una vida la vota la asamblea sin ti.
  - **Una 114 del jugador** (otro trozo) sustituye a la de la costumbre, con «no» por defecto. **En los años de Alto do Castro**, rechazada con `kNotPossible` («este año les toca a los del castro viejo»; P862).
- **La costumbre** (sin órdenes): cada año, en la ventana,
  - **lo comunal:** un trozo por sitio sin `compartido_con`, si está en etapa ≥ 2, se pasta (carga > 0 en el último año) y hace ≥ `costumbre_anios_min` **5** años de su última quema; el más cerrado; **nunca en un sitio con una zona de leña abierta** (la gente no quema su propia leña; tú sí puedes, con la 720, y la tarjeta lo avisa: «Aquí cortáis la leña: se quema con el monte»);
  - **lo compartido, por turnos con Alto do Castro** (P822, P860): vuestro castro, los años pares (año astronómico de la ventana), **siempre por la 114 de la asamblea de invierno** (arriba), nunca sin ella; Alto do Castro, los impares, con `vecino_quema_prob` 0,5 cada año que le toca y la misma elección de trozo (suceso 84, noticia; su quema resetea el trozo y **nunca se escapa** en M1);
  - **cada casa** con su campo en etapa ≥ 2 sin acabar de rozar lo quema en la ventana (con la cuadrilla de su casa y parientes) y roza lo que quede;
  - el jugador para o adelanta lo comunal y lo de las casas con la 720 (p2 = 2 o 1) y la 721; lo compartido, solo en la asamblea (P861).
  - **Leña en el monte del castro** (riesgo de Iria para MV14): la costumbre no quema un sitio con leña abierta, así que el monte del castro solo lo frena el pasto (MV5). Si con la leña abierta todo el año llega a etapa 3, lo mide MV14b y se corrige con §10.10.
- **Lo que deja** (§3.6, P603): el trozo a 0; `burnt_day` (20 días negro; desde el 20, pasto ×1,5 hasta el 30-IX); caza del sitio ×0,5 60 días; leña de las zonas del sitio, §10.2; **suelo**: si es la 3.ª quema de ese trozo en menos de 3 650 días y el sitio tiene `ladera`, −0,1 a su pasto para siempre (tope −0,3; suceso 85). Guardado por trozo: últimos 3 días de quema y pérdida de suelo.

**El fuego que se escapa** (P825, M1c), una vez, al final del día de la quema, en orden fijo de nodos:
- **Lindes:** dentro de un sitio, los trozos en fila (el *i* linda con el *i* ± 1), **sin cortafuegos (×3)**. Entre sitios, por `linda_con` de `zonas.json` (simétrico; lo comprueba el validador): el trozo 0 («de abajo») de cada sitio de monte o bosque, y **todos los campos** de un sitio de campo. Los **tejados**, solo con el trozo 0 de los sitios con `junto_casas`. **Cada vecino** de `linda_castro`, con todos los nodos del sitio (×0,1 si está en `por_rio`). Nunca Castroloureiro, Castrovite ni los de fuera (no lindan con ningún sitio; el validador lo exige).
- **Probabilidad** de que prenda cada nodo que linda con el trozo quemado: `base` 0,02 × combustible × viento (×4) × sequía (×3) × gente (×2 con < 4 en la quema; ×0,5 con ≥ 6) × 3 si es linde sin cortafuegos. **Segunda vuelta** desde cada nodo prendido, a ×0,5, sin repetir nodos. Nada más.
- **Combustible:** campo sembrado o trabajado (etapa 0) 0,2 · etapa 1: 0,3 · etapa 2: 1 · etapa 3: 1,5 · bosque 0,5 · tejado 0,1 · vecino 1.
- **Qué pasa** (P826):
  - **trozo vuestro:** quemado como si se quemara (con sus efectos y su suelo); sin conflicto;
  - **trozo de bosque:** las zonas de leña del sitio −30 % y la caza ×0,5 60 días; sin cambio de etapa;
  - **campo de otra casa:** si tiene siembra de invierno, pierde una parte de esa siembra sorteada en [0,1, 0,5] (en febrero el cereal está verde: se chamusca y rebrota; [RECONSTRUCCIÓN] [SIN VERIFICAR], §10.11.2; P863) (`burnt_sown`, la comida la quita al día siguiente); si no, nada;
  - **tejado:** la casa sorteada (flujo `MONT`) entre las que duermen en casa propia; la construcción le quita la cubierta (§10.2); **nadie muere**;
  - **vecino:** suceso 81 con su código y peso.
- **Quién responde:** quien quemó. Si fue **una casa** (costumbre o 721), conflicto **A** con la casa dañada (campo: peso 2 con siembra, 1 sin ella; tejado: 3). Si fue **lo común** (720, costumbre comunal o 114), **no hay conflicto A** (no hay a quién reclamar hasta que exista la reserva del castro; P826); si lo ordenaste con la 720, **−5 de prestigio** (causa 20) y **−5 de confianza** de la casa dañada (causa 11), y nada si fue costumbre o asamblea. Con un **vecino**, conflicto **B** en todo caso (peso 1 monte o bosque; 2 si el sitio es de campo), y lo pagan las reglas de C1.
- **Conflictos:** `ConflictSystem` lee el 81 del día anterior con el disparador `quema_escapada` (causa 7 `fuego` de `conflictos.json`, que ya existe), con el tope de un abierto por par y causa (P731).

### 10.7 Datos, órdenes y sucesos

**`data/monte.json`** (nuevo; todo `certeza: "equilibrio"` salvo donde se dice, con sus fuentes de §3): parámetros `etapa1_dias` 240, `etapa2_dias` 730, `etapa3_anios` [4, 8], `acelera_factor` 0,8, `trozo_ha` 25, `trozos_max` 6, `carga_freno` 0,2, `carga_freno_cabras` 0,1, `carga_vecino` 0,1, `freno_equivalente` (cabra 0,2, caballo 0,4; el resto 0), `cabeza_equivalente` (vaca 1, oveja 0,2, cabra 0,2, caballo 1, cerdo 0), `jornadas_ha` [3, 10, 30, 60], `rozadores` 2, `rozadores_orden` 3, `meses_rozar` [11, 12, 1, 2, 3], `pasto_etapa` [1, 1, 0,75, 0,4], `pasto_castro` [0,5, 1,25], `senda_abierta_dias` 12, `senda_tapada_dias` 270, `senda_cerrada_dias` 1 095, `senda_bosque_factor` 2, `senda_factor` [1, 1,10, 1,25, 1,60], `senda_jornadas_10min` 1,5, `meses_quema` [2, 3], `dias_secos_min` 2, `sequia_dias` 10, `gente_min` 2, `gente_poca` 4, `gente_buena` 6, `gente_max` 8, `pasto_quemado` 1,5, `pasto_desde_dia` 20, `pasto_hasta` (30-IX), `negro_dias` 20, `caza_factor` 0,5, `caza_dias` 60, `bosque_lena_perdida` 0,3, `campo_monte_reabrir` 0,25, `suelo_quemas` 3, `suelo_dias` 3 650, `suelo_perdida` 0,1, `suelo_tope` 0,3, `costumbre_anios_min` 5, `vecino_quema_prob` 0,5, `escape` (`base` 0,02, `combustible` [0,2, 0,3, 1, 1,5], `bosque` 0,5, `tejado` 0,1, `vecino` 1, `viento` 4, `sequia` 3, `poca_gente` 2, `mucha_gente` 0,5, `sin_cortafuegos` 3, `segunda_vuelta` 0,5, `siembra_perdida` [0,1, 0,5]), `nombres_trozo` (ver abajo), `prestigio_escape` −5, `confianza_escape` −5.
- **Nombres de los trozos** (revisados por Iria, §10.11.5) (por número de trozos del sitio): 1: ninguno · 2: «de abajo», «de arriba» · 3: «de abajo», «del medio», «de arriba» · 4–6: «de abajo», «de la fuente», «del medio», «de la solana», «de las peñas», «de arriba» (los que hagan falta, en ese orden, «de arriba» siempre el último).

**`data/zonas.json`**, campos nuevos por sitio (corregidos con la revisión de Iria, §10.11.4; P865; simétricos):

| Sitio | `linda_con` | `junto_casas` | `ladera` | `acelera` | `cortafuegos_m` | `anios_sin_trabajo` |
|---|---|---|---|---|---|---|
| agra_de_abajo | monte_del_castro, robledal_valle | no | no | no | — | — |
| ladera_del_sol | monte_del_castro | no | **sí** | no | — | — |
| veiga_del_rio | aliseda_del_rio, robledal_valle | no | no | sí | — | — |
| monte_del_castro | agra_de_abajo, ladera_del_sol, robledal_vaguada, collado | **sí** | sí | no | 400 | 1 |
| brana_alta | collado | no | no | no | 300 | 3 |
| collado | monte_del_castro, brana_alta | no | sí | no | 500 | 4 |
| robledal_vaguada | monte_del_castro | no | no | no | — | — |
| robledal_valle | agra_de_abajo, veiga_del_rio, aliseda_del_rio | no | no | no | — | — |
| aliseda_del_rio | veiga_del_rio, robledal_valle | no | no | sí | — | — |

`compartido_con`, `linda_castro` y `por_rio` ya existen y no cambian.

**`actividades.json`:** `rozar` (14) y `quemar` (15), al final; lugar, el del sitio; `necesidades.json`, dureza de `rozar` como `labrar` y de `quemar` como `acarrear`; sin práctica de habilidades en M1. **`clima.json`:** `viento_mes`. **`asamblea.json`:** propuesta 114. **`comida`:** nada nuevo.

**Órdenes:** 720 `kBurn`, 721 `kAskHouseField`, 722 `kOpenPath` (`is_mountain`: 720–749); propuesta 114 `kBurnShared`.

**Sucesos** (nuevos, **80–89**, `kLastMountainEvent` = 89; `mountain_value::pack`):

| N.º | Nombre | Sujeto · objeto · valor |
|---|---|---|
| 80 | `kBurn` | quien quemó (casa, 0 = lo común) · castro · sitio, trozo, resultado (hecha, no prendió, se acabó la ventana, aplazada por falta de gente), origen (720, 114, costumbre, casa, 721), gente |
| 81 | `kFireEscape` | quien quemó · casa dañada, o código de vecino, o castro · de (sitio, trozo), a (tipo de nodo, sitio, índice), pérdida por mil, peso |
| 82 | `kMountainStage` | 0 · castro · tipo de nodo (trozo, campo, senda), sitio, índice, etapa o estado nuevo. Solo al subir a 2 y 3 y en las sendas al pasar a tapada y cerrada (no inunda el registro) |
| 83 | `kCleared` | casa (o 0 si es senda) · castro · campo o senda acabado de rozar o abrir |
| 84 | `kNeighbourBurn` | 0 · código del vecino · sitio, trozo |
| 85 | `kSoilLoss` | 0 · castro · sitio, trozo, pérdida acumulada por mil |

Causas nuevas: prestigio **20** `kBurnEscaped`, confianza **11** `kFireOnYours`, `work_damage::kFire` = 2.

### 10.8 Texto y parte (sin cifras ni porcentajes, P569)

**Las frases que valen son las de la tabla de §10.11.6** (con «del» y «al», `{casa}` que ya lleva «la casa de» y la variante sin trozo); lo de abajo es el borrador que corrigió Iria. Nuevas por P860–P862: asamblea, «Este año os toca quemar el trozo {trozo} de {sitio} con los del castro viejo: si nadie dice lo contrario, se quema el primer día bueno.» · rechazo, «Eso se lleva a la asamblea.» · «Este año les toca quemar a los del castro viejo.» (→ Iria, baja)

**Comandos:** `monte` (cada sitio con su palabra y, debajo, sus trozos con etapa, «quemado» y desde cuándo, y si toca quemarlo por la costumbre; los campos con su casa y lo que falta de rozar; las sendas) · `quemar <sitio> [trozo] [mañana]` · `no-quemar <sitio>` · `encargo <persona> quemar|rozar` (orden 721) · `abrir-senda <sitio>` (722). La línea del tiempo del día añade el viento de mañana. `--pruebas` da contadores, umbrales, carga de cada sitio, factor del pasto y las probabilidades de escape de cada linde.

**Palabras del panel:** las de §2 (campo, leña, pasto) y para la senda: «abierta» · «estrecha» · «tapada de hierba» · «cerrada: se pasa mal».

**Parte:**
- Etapa: «El campo que dejó {casa} se cierra de tojo.» · «En {sitio} el matorral ya está cerrado: hay que rozar antes de arar.» · «La senda de {sitio} está tapada de hierba.» · «La senda de {sitio} se ha cerrado; se pasa mal.»
- Roza: «{casa} acabó de rozar su campo: ya se puede arar.» · «Ya está abierta la senda de {sitio}.»
- Víspera (solo con quema pendiente): «Mañana sopla viento: no es día de quemar.» · «Mañana, sin viento; la tierra lleva días seca. Lo más probable: buen día.» · «Mañana, sin viento, pero el monte está muy seco.»
- Quema: «Se quemó el trozo {trozo} de {sitio}. El humo se vio desde todo el valle.» · «Fueron a quemar {sitio}, pero la tierra estaba húmeda y no prendió.» · «Se acabó el tiempo de quemar sin un día bueno: {sitio} se queda como está.» · «No hubo gente bastante para quemar {sitio}; se deja para otro día.»
- Escape: «El fuego se pasó al trozo {trozo2} de {sitio}: ardió también.» · «El fuego saltó al campo de {casa}: se quemó parte de lo sembrado.» · «El fuego saltó al campo de {casa}, que estaba sin sembrar.» · «El fuego pasó a lo de {fuera} en {sitio}. Lo van a reclamar.» · «Una chispa prendió la cubierta de la casa de {casa}. Salieron todos a tiempo, pero se quedan sin techo.»
- Vecinos: «{fuera} queman en {sitio}; se ve el humo desde aquí.»
- Suelo: «Tanto fuego en {sitio}: la tierra se queda pobre y el brezo no deja volver el pasto.»
- **Una vida:** `hacer quemar` y `hacer rozar` (orden 600) solo valen si hoy hay una quema o una roza de su casa al alcance; el escape le llega como relato con las mismas frases. Corta el tiempo: el escape (los dos modos) y, en El común, la víspera de una quema pendiente con viento (P821).

### 10.9 Criterios (`galsim_monte_criteria --comprobar`; P829)

Dos tandas: **corta**, 100 semillas × 10 años, y **larga**, 20 × 50; la fundación con todo encendido. Jugadores automáticos: **costumbre** (sin órdenes; la 114 de vuestro turno sale por defecto), **nunca** (720 p2 = 2 en lo comunal y en lo compartido propone «no» a la 114 cada turno), **mañana con viento** (720 p1 el primer día con viento de la ventana, con la cuadrilla forzada a 3) y **cada año** (720 en el monte del castro todos los años). Opciones `--detalle SEMILLA`, `--solo`, `--crisis` (a los 5 años muere un tercio del castro, gancho de prueba).

| N.º | Qué | Objetivo | A 10 años (esperado, sin medir) | A 50 años |
|---|---|---|---|---|
| MV1 | Años hasta matorral cerrado de un campo sin casa ni pasto | 4–8 (media 5,5–6,5) | Media ≈ 6 en los campos libres de la fundación (que empiezan a 3: etapa 3 hacia el año 1–5) | — |
| MV3 | Senda sin paso: tapada / cerrada | 0,75 / 3 años (6 en bosque), exacto | Las de los sitios que nadie usa: tapadas el 1.er año y cerradas al 3.º | Igual |
| MV4 | Sendas de los sitios usados (≥ 1 zona abierta o sitio por defecto) | Abiertas o estrechas el 100 % de los días | 100 % | 100 % |
| MV5 | Trozos con carga ≥ `carga_freno` | Nunca en etapa 3 | 0 días | 0 días |
| MV6 | `--crisis` | A los 10 años de la crisis, ≥ 1 campo en etapa 3 y ≥ 1 senda tapada o cerrada en el 90 % de las partidas | — | (se mide en la tanda corta con la crisis) |
| MV7 | Jornadas de rozar campos y sendas ÷ jornadas del año del castro | < 3 % en todos los años; media < 1 % | 0,3–1 % (las casas nuevas cogen campos en etapa 2–3) | < 0,5 % |
| MV8 | Coste del monte sin quema | ≤ 20 ns por persona-día (`galsim_bench --perfil --monte`) | — | — |
| MV9b | La 114 de vuestro turno, con la costumbre | Aprobada ≥ 90 % de los turnos con trozo que cumple; con «nunca», se mide y se informa (no hay objetivo: que las casas a veces os ganen es el juego) | — | — |
| MV9 | Quemas al año de vuestro castro, con la costumbre | 0,5–2 | ≈ 1,1 (0,2 del monte del castro, ≈ 0,8 de lo compartido, 0,1 de campos) | ≈ 1,0 |
| MV10 | Escapes a lo que no es vuestro monte (campos, tejados, vecinos), con la costumbre | **1**–8 % de las quemas (P866: con las lindes corregidas el collado ya no toca campos) | ≈ 2–4 %; 0–1 por partida | ≈ 2–3 por partida |
| MV10b | Escapes a otro trozo vuestro, con la costumbre | 3–15 % | ≈ 8 % | Igual |
| MV11 | Escapes a lo que no es vuestro monte, «mañana con viento» | 20–45 % | ≈ 35–40 % | — |
| MV12 | Tejados quemados | Costumbre ≤ 1 cada 500 quemas del monte del castro; «mañana con viento», > 0 | 0 en casi todas | Costumbre: 0–1 en las 20 |
| MV13 | Pasto de un trozo quemado, de mayo a septiembre, frente al mismo sin quemar | +30 a +60 % | +50 % (la regla) | Igual |
| MV14b | Monte del castro con una zona de leña abierta todo el año (no lo quema la costumbre) | Nunca en etapa 3 (lo frena el pasto, MV5) | Se mide | Se mide |
| MV14 | Monte del castro con la costumbre | Nunca en etapa 3; **sin pérdida de suelo**; con «cada año», −0,1 a los 3 años y −0,3 antes de los 8 | Costumbre: etapa 1–2, suelo intacto | Ídem; ≈ 10 quemas en 50 años |
| MV15 | Conflictos por fuego (causa 7) | ≤ 0,3 al año por castro; 0 con Castroloureiro, Castrovite y los de fuera | ≈ 0,05 al año | Igual |
| MV16 | Coste del fuego | 0 los días sin quema; ≤ 2 µs por quema; MV8 sigue | — | — |
| MV17 | Leche del castro con el monte, frente a la misma semilla sin monte (`--sin-monte`) | ≥ 85 % de media, ningún año < 70 %; **siguen cumpliendo C1–C9 de la comida, G1–G9 del ganado, Z1–Z13 de las zonas y CF1–CF3 de los conflictos** | ≈ 90–95 % (lo compartido pasa años en etapa 2) | ≈ 90 % |

MV2 (abedules) es de «monte 2».

### 10.10 Qué tocar si no cumple (en este orden)

- **MV17 bajo** → `pasto_etapa[2]` de 0,75 a 0,85; después `carga_freno` de 0,2 a 0,15 (más trozos frenados en etapa 2).
- **MV9 bajo** → `costumbre_anios_min` de 5 a 4 (cuidado con MV14: con 4 años, el monte del castro perdería suelo; si pasa, se deja en 5 y se sube `vecino_quema_prob`, que no cuenta para MV9, y se acepta 0,4 como suelo de MV9). **MV9 alto** → `costumbre_anios_min` a 6.
- **MV10 alto** → `base` de 0,02 a 0,015. **MV11 bajo** → `viento` de 4 a 5. **MV12 alto** → `tejado` de 0,1 a 0,05.
- **MV7 alto** → `jornadas_ha[3]` de 30 a 20 (P577 ya es equilibrio sin fuente).
- **Z (leña) falla con el monte encendido** → la quema de un trozo solo quita la leña de ese trozo si la zona de leña estaba en él (con un trozo, toda); si aún falla, la costumbre de las casas no quema en noviembre–marzo junto a la leña.
- **MV9b bajo** → `necesidad` ganado de la 114 de +0,5 a +0,7; no tocar el «sí» por defecto.
- **MV10 por debajo de 1 %** → se acepta (el rango no tiene fuente); no subir `base`, que movería MV11 y MV12.
- **MV14b falla** → la costumbre quema el trozo del monte del castro aunque haya leña abierta cuando llega a etapa 3 (la leña perdida es el coste; la tarjeta ya lo avisa).
- **El conflicto A pesa poco con la siembra chamuscada** → sube su peso (2 → 3), no `siembra_perdida` (Iria, §10.11.2).
- **MV5 falla** → revisar la carga (`cabeza_equivalente`): no tocar la regla.

### 10.11 Revisión de Iria (18-12-2026; sin veto)

**Veredicto:** **apto con cambios**. Nada anacrónico: ni plantas, ni técnicas, ni palabras de otra época. Los cambios de abajo son de coherencia del mapa, de certeza y de redacción. Las frases y los nombres ya van corregidos aquí; las reglas se las paso a Roi.

**1. Base histórica de M1** (contra `paleoambiente.md` §2.3 y §2.5): **apto.**
- La quema como freno del monte y el rebrote tierno para el ganado son [CONSENSO] para el monte gallego actual (Izco et al. 2006: 17–18).
- En el Hierro hay fuego en el registro: presión ganadera y fuego intensos en Campo Lameiro hasta c. 550 a. C. y quemas en Cruz do Bocelo, [CONSENSO].
- Son [RECONSTRUCCIÓN] el ritmo de las etapas, rozar para reabrir y el campo de monte (estivadas, sin centeno).
- Son **elección del estudio, sin fuente** la ventana de febrero y marzo, la cuadrilla y la fórmula del escape.
- El códice tiene que decir las tres cosas por separado. Que el fuego se escape es de sentido común: no lo presentéis como dato.

**2. Cifras** (§10.3–§10.6 frente a §2.5.4): **apto, con dos cambios.**
- Cuadran con la biblia y tienen bien puesta la certeza (`equilibrio`):
  - etapas de 240 días, 2 años y 4–8 años (biblia: 0–1, 2–4 y 5–8 años, rango 4–8);
  - sendas tapadas a los 270 días y cerradas a los 3 años (biblia: «la primera primavera» y 2–5 años);
  - `carga_freno_cabras` 0,1 por hectárea con la cabra a 0,2, que da 1 cabra cada 2 ha: es el borde de Rigueiro et al. 2002: 115 (1 cada 1–2 ha);
  - `jornadas_ha`, sin fuente, como ya dice §3.5.
- **(baja, regla → Roi) Caballos.** Rigueiro et al. 2002: 115–116 dice que la yegua también frena el tojo (1 cada 2–4 ha), y §3.2 lo recoge, pero §10.3 solo cuenta las cabras para el freno de la etapa 1. Propongo que el caballo cuente en `carga_freno_cabras` con peso 0,4, que da 1 caballo cada 4 ha (el borde prudente). Los caballos eran raros, así que casi no se notará.
- **(media, dato → Roi) `siembra_perdida` [0,3, 1] es demasiado.** En febrero y marzo, el cereal de invierno (sembrado en octubre y noviembre, `economia-dieta-y-calendario.md`) es una hierba verde y húmeda. Un fuego de monte lo chamusca por el borde, pero no lo arrasa, y la planta rebrota desde la base. Propongo [0,1, 0,5]. Es [RECONSTRUCCIÓN] por agronomía general, **[SIN VERIFICAR]** en una fuente: no tengo ninguna cifra leída. Si MV10 o el conflicto A pierden peso con esto, que suba el peso del conflicto, no la pérdida.

**3. Turnos con Alto do Castro (P822):** **apto con cambios** (media, regla → Roi).
- **Fuentes.** No hay ninguna fuente del Hierro sobre cómo se repartían dos castros la quema de un monte compartido. Los turnos de años pares e impares son **[RECONSTRUCCIÓN] sin analogía directa**: valen como abstracción y así deben ir al códice. Que dos comunidades se pongan de acuerdo es lo más verosímil. Que una queme sola, a su aire, es lo que da pleitos, y eso ya lo recoge el conflicto B.
- **Choca con §3.6 y con 0060.** Allí se dice «lo compartido lo decide la asamblea; quemarlo sin asamblea no se puede». Con P822, en cambio, la costumbre lo quema sin pasar por la asamblea, y la 720 p2 = 2 quita el turno sin votar.
- **Propuesta:** el año que os toca, la asamblea del primer día del invierno lleva **sola** la propuesta 114 del trozo que elegiría la costumbre, con «sí, el primer día bueno» **por defecto** (es la costumbre). El jugador la puede votar en contra o hablar a las casas. Así lo compartido pasa siempre por la asamblea, como dice 0060, y MV9 no cambia si nadie se opone. La 720 p2 = 2 sobre lo compartido sobra; se rechaza con «eso se lleva a la asamblea», como las demás.
- **Alto do Castro**, a 0,5 los años impares y sin escape: apto como simplificación de M1. Que su humo llegue como noticia (suceso 84) es justo lo que ve un castro vecino.
- **Riesgo para MV14 (Roi):** el monte del castro tiene `lena`. Si hay una zona de leña abierta allí todo el año, la costumbre no lo quema nunca y puede llegar a la etapa 3.

**4. Tabla de lindes y laderas de §10.7:** **apto con cambios** (media, datos → Roi y Antía). La comparo con la colocación de `vecinos-de-castrolandin.md` §2.1, que es [RECONSTRUCCIÓN] sin MDT:
- **`ladera_del_sol` — `collado`: quitarla.** La ladera está al S, hacia el arroyo del SSE; el collado, al E/NE, en la sierra. Entre los dos está el monte del castro, que ya los une. Queda `ladera_del_sol`: `monte_del_castro`.
- **`robledal_valle` — `collado`: quitarla.** El robledal del valle baja hacia el río, al O (con la vega y la aliseda), y el collado queda en el lado contrario. En su lugar, **`robledal_valle` — `agra_de_abajo`**: las tierras de abajo están al pie del cerro, hacia el O, y son el paso natural entre el cerro y el valle. Quedan:
  - `collado`: `monte_del_castro`, `brana_alta`;
  - `robledal_valle`: `agra_de_abajo`, `veiga_del_rio`, `aliseda_del_rio`;
  - `agra_de_abajo`: `monte_del_castro`, `robledal_valle`.
- **`ladera_del_sol`, `ladera`: sí** (baja). Es un campo en pendiente, así que por coherencia se marca. En M1 no cambia nada, porque solo pierden suelo los trozos, pero servirá el día que arar en ladera erosione (Cruz do Bocelo).
- **El resto, apto:**
  - `junto_casas` solo en el monte del castro, que rodea el recinto;
  - `ladera` en el monte del castro y en el collado;
  - la braña alta sin ladera, porque una braña es pasto de altura en terreno suave;
  - `acelera` en la vega y la aliseda, que son húmedas (en la aliseda no hace nada en M1, porque es bosque fijo);
  - los cortafuegos de 300–500 m.
- Con esto, el fuego sigue llegando solo a Alto do Castro, Meira y Xinzo, y a Montesandeu por el río, como dice §2.1.

**5. Nombres de los trozos (P830):** **apto con un cambio** (baja).
- Son castellano llano de la toponimia menor («de abajo», «de arriba», «la fuente», «la solana»).
- **Cambio:** «de la umbría» pasa a **«de las peñas»**. Los trozos van en fila (el *i* linda con el *i* ± 1), y la solana y la umbría son las dos caras opuestas de un cerro: ponerlas una al lado de la otra en la fila confunde. Además, Castrolandín está sobre granito (`castrolandin.md`, MAGNA 152), así que es un monte con peñas.
- **Lista para 4–6 trozos:** «de abajo», «de la fuente», «del medio», «de la solana», «de las peñas», «de arriba».
- **Con un solo trozo** (el monte del castro) no hay nombre, y las frases llevan su variante sin trozo (abajo).
- En `zonas.json`, `toxal` y `xabre` pueden quedarse como palabras que entiende el intérprete, pero nunca en un texto que se le muestra al jugador (§2.5.5: ni «toxo» ni «xesta»). La mención a *xesta* de §2 es una nota de arte y vale.

**6. Frases de §10.8:** **apto con cambios.** Dos reglas de forma para @Antía:
- **Contracciones.** Los sitios llevan artículo («el monte del castro», «el collado»), así que «de {sitio}» y «a {sitio}» tienen que dar **«del»** y **«al»**. Hace falta un `{de_sitio}` o una función que contraiga; si no, sale «la senda de el collado».
- **Mayúscula.** `{casa}` es «la casa de Camalus» (`conversacion-frases.md` §0), con minúscula. Cuando abre la frase, va con mayúscula, y nunca «la casa de {casa}».

| Caso | Era | Queda | Por qué |
|---|---|---|---|
| Etapa, campo a 2 | «El campo que dejó {casa} se cierra de tojo.» | Igual. Campo libre: «El campo libre de {sitio} se cierra de tojo.» | Hay campos que nadie ha dejado (los libres de la fundación) |
| Etapa, a 3 | «En {sitio} el matorral ya está cerrado: hay que rozar antes de arar.» | Campo: «El campo de {casa} ya es matorral cerrado: hay que rozarlo antes de arar.» · Trozo: «En {sitio}, el trozo {trozo} ya es matorral cerrado: el ganado apenas encuentra pasto.» (sin trozo: «{Sitio} ya es matorral cerrado: …») | En M1 los trozos no se aran; el suceso 82 sale para los dos |
| Senda | «La senda de {sitio} está tapada de hierba.» · «… se ha cerrado; se pasa mal.» | Iguales, con «del» | — |
| Roza | «{casa} acabó de rozar su campo: ya se puede arar.» · «Ya está abierta la senda de {sitio}.» | Iguales | — |
| Víspera | «Mañana sopla viento: no es día de quemar.» | «Mañana viene viento: no es día de quemar.» | Es lo que se lee en el cielo; «sopla» suena a algo ya sabido |
| Víspera | las otras dos | Iguales | — |
| Quema | «Se quemó el trozo {trozo} de {sitio}. El humo se vio desde todo el valle.» | Igual (sin trozo: «Se quemó {sitio}. …») | — |
| No prende | «…pero la tierra estaba húmeda y no prendió.» | «Fueron a quemar {sitio}, pero el monte estaba mojado y no prendió.» | Lo que no arde es la mata, no la tierra |
| Ventana, gente | las dos | Iguales | — |
| Escape, campo | «…se quemó parte de lo sembrado.» | «El fuego saltó al campo de {casa} y chamuscó parte de lo sembrado.» | Cereal verde en febrero (punto 2) |
| Escape, vecino | «El fuego pasó a lo de {fuera} en {sitio}. Lo van a reclamar.» | Monte: «Desde {sitio}, el fuego pasó al monte de {fuera}. Lo van a reclamar.» · Campo: «… pasó a las tierras de {fuera}. …» | «Lo de los de Meira» no se entiende bien |
| Escape, tejado | «Una chispa prendió la cubierta de la casa de {casa}. …» | «Una chispa prendió la cubierta de {casa}. Salieron todos a tiempo, pero se quedan sin techo.» | Con `{casa}` saldría «la casa de la casa de…». Cubierta vegetal: [CONSENSO] (`arquitectura-y-yacimientos.md`) |
| Vecinos | «{fuera} queman en {sitio}; se ve el humo desde aquí.» | Igual; con Alto do Castro, «Los del castro viejo queman…» | El nombre que ya usan las frases de M2b |
| Suelo | «Tanto fuego en {sitio}: la tierra se queda pobre y el brezo no deja volver el pasto.» | «Tanto fuego en {sitio}: la tierra se ha quedado pobre y ya solo medra el brezo.» | Más corta. Base: brezal que se queda en suelo erosionado, [CONSENSO] sobre el registro (§2.5.1) |

- Las palabras del panel (abierta, estrecha, tapada de hierba, cerrada) son aptas.
- «Cortafuegos» vale en la interfaz y en la tarjeta. En boca de una persona, mejor «la faja rozada» (guía de habla §1).

**Lo que queda para el códice (mío):** una entrada «Quemar el monte» con las tres certezas del punto 1, los turnos como reconstrucción (punto 3) y la ventana como elección del estudio. La escribo cuando Antía integre M1b.

### 10.12 Rendimiento

- Una pasada al día por los nodos del castro (unos 45 en Castrolandín: 13 trozos, 8 campos, 14 sendas y los de fuego); nada por persona salvo lo que ya cuenta la agenda (los rozadores, como `wood_runners`). La carga, una vez al mes. El fuego, solo los días de quema (MV16).
- Fila nueva en 0041, medida con `galsim_bench --fundacion --perfil --monte`.

### 10.13 Respuesta de Roi (18-12-2026; P860–P867)

1. **Turnos (P860–P862):** acepto la propuesta de Iria. La 114 de vuestro turno la lleva sola la asamblea del 21-XII con «sí» por defecto; la 720 ya no toca lo compartido (ni p2 = 2), y en los años de Alto do Castro no hay 114. MV9 no cambia si nadie la tumba; MV9b lo vigila. Gana el juego: el jugador ve la quema compartida en la asamblea y puede pelearla.
2. **Cifras (P863, P864):** `siembra_perdida` a [0,1, 0,5] y el caballo con 0,4 en el freno de la etapa 1. MV1–MV17: no cambia ningún recuento (MV10–MV12 y MV15 cuentan escapes, no la pérdida); la comida pierde menos (MV17 y C1–C9, mejor o igual). El caballo puede frenar algún trozo más en la etapa 1: más pasto (MV17 ↑) y, si acaso, alguna quema comunal menos (MV9 ↓, despreciable: hay pocos caballos).
3. **Lindes y «de las peñas» (P865–P867):** tabla de §10.7 corregida y simétrica (comprobado a mano), `ladera_del_sol` con `ladera`. El collado (compartido) ya no toca campos: MV10 baja a ≈ 2–4 % y su suelo pasa a 1 % (P866); MV11, MV12 y MV15 siguen en rango (tejados y vecinos llegan por el monte del castro y la braña). Riesgo de la leña en el monte del castro: MV14b y su arreglo en §10.10 (P867). Nombres y frases, los de §10.11; todo sin medir.


### 10.14 Respuesta de Roi a M1a (19-12-2026; P981–P986, provisionales)

Sobre lo que deja Antía en ADR 0075 («Lo que queda para Roi»). Nada de esto cambia el rumbo: todo provisional (0020) y se enseña en la demo del monte.

1. **El freno del pasto (P981): confirmado.** La carga que frena es la **media de los meses con ganado fuera de los últimos 12** (los meses de cuadra no cuentan; sin ningún mes fuera, carga 0). Es lo que pedía §3.2: lo que frena el monte es el pastoreo **sostenido**, no el del último mes; con el mes anterior, el freno se apagaba en la cuadra y en los rastrojos, y eso no lo entendería nadie. Efecto para el jugador: un castro que pierde el ganado no ve volver el tojo hasta un año después (el contador ya pide 240 días para la etapa 1, así que no se nota retraso). **Antía:** nada (ya está así); §10.3 «Pastar» queda sustituida por esta línea. Métrica: MV5 como está.
2. **MV4 en la vega (P982): se acepta la regla; `senda_tapada_dias` sigue en 270.** Los 270 días salen de la biblia («la primera primavera») y MV3 los mide al día. Un sitio que solo se pisa dos meses al año (los rastrojos de agosto y septiembre) se tapa de verdad las semanas antes de volver: es una consecuencia visible, barata (×1,25 de camino unos 25 días) y con su ritmo de estación. Subir a 300 no lo arregla (de un 30-IX al 1-VIII hay 305 días) y alejaría la regla de su fuente. Lo que está mal es el criterio: MV4 mezclaba sitios de todo el año con sitios de temporada. **Criterio nuevo:** MV4 cuenta solo los sitios con algún día pisado en **≥ 3 de los últimos 12 meses** (100 % abiertas o estrechas, como antes); **MV4b**, los sitios de temporada (1–2 meses pisados de 12): **≤ 45 días tapada al año** y **nunca cerrada**. **Antía, en `galsim_monte_criteria`:** (a) llevar por sitio, en la herramienta, los meses con algún día pisado de los últimos 12 (de `site_days`, sin tocar el núcleo); (b) partir MV4 en MV4 y MV4b con esa clase; (c) imprimir MV4b con el peor año de la tanda larga.
3. **Coger un campo cerrado no puede salir peor que no tener campo (P983): gracia de la primera siembra.** La casa que coge un campo en etapa 2–3 el 1 de octubre siembra el **cereal de invierno de ese otoño como una casa sin campo** (en la tierra de siempre, «como hoy»; parte 1) y desde la **siembra de primavera** siembra × la parte abierta. Así el coste de un campo cerrado es el que buscábamos: el trabajo de rozarlo en invierno (MV7) y, si la casa no tiene brazos para acabar antes de la primavera, menos siembra en primavera. Es un dilema que el jugador ve (una viuda con un campo cerrado), no un castigo por recibir tierra. La gracia **no** vale para el campo propio que se cierra por dejarlo (ADR 0075, decisión 5): ese coste es merecido. **Antía:** (a) guardar en cada campo el día en que lo cogió su casa (si no se guarda ya; al final del bloque del monte, uno de antes carga con «sin gracia»); (b) en la siembra de invierno de la comida, un campo cogido en etapa ≥ 2 desde el 1 de octubre de ese año agrícola cuenta con parte 1; (c) **MV18** en la tanda `--crisis` (donde quedan campos libres): de las casas que cogen un campo en etapa 2–3, la siembra de invierno de ese año es igual a la de una casa sin campo de su tamaño en el 100 %, y la de primavera ≥ 95 % de la de sin campo en las que tienen ≥ 2 adultos de 14–65 años (se informa el resto).
4. **MV7 casi a cero (P984): se acepta en M1a.** MV7 es un techo (< 3 %, media < 1 %) y cumple. Que casi nadie roce es honrado: con 8 casas y 8 campos, la tierra no falta hasta que falte (la norma 111, roturar) o hasta que el castro pierda gente (MV6 ya lo enseña). No toco `jornadas_ha` ni los campos por sitio: quitar campos solo dejaría más casas «sembrando como hoy», sin rozar tampoco. La roza se verá con M1b (campo quemado, ¼ de jornadas), con una zona de campo que el jugador abra en un sitio cerrado y con la 111. **Antía:** solo informar en la herramienta, sin objetivo, **casas que rozan por partida** (corta, larga y `--crisis`). **Para el diseño de la 111:** la roza es su coste principal; apuntado.
5. **Peor año de leche al 75 % con pocas cabras (P985): se acepta; `pasto_etapa[2]` sigue en 0,75.** MV17 cumple (≥ 85 % de media, ningún año < 70 %) y el hecho es correcto: sin cabras que lo frenen, el monte del castro se queda en tojo. La palanca para el jugador es la **quema** de M1b (la costumbre quema el monte del castro cada 5 años o más y da pasto tierno), así que tocar la cifra ahora taparía el problema que M1b viene a resolver. **Antía:** nada ahora; **volver a medir MV17 con M1b** y, si el peor año sigue < 80 % en los castros con menos de ~17 cabras, aplicar §10.10 (`pasto_etapa[2]` a 0,85).
6. **Las sendas que se tapan el mismo día (P986): una línea por día y estado.** Las sendas empiezan abiertas en la fundación, así que todas las que nadie usa se tapan el mismo día (el 15-XII del primer año: 7 líneas). En el parte, juntarlas: «Se tapan las sendas de {sitio}, {sitio} y {sitio}: nadie va por allí.» (y lo mismo con «se cierran»); con una sola, la frase de §10.11.6. Siete líneas iguales esconden lo importante del parte. **Antía:** agrupar en el texto del parte los sucesos 82 de sendas del mismo día y la misma etapa. **Iria:** revisar la frase (y la del trozo que llega a la etapa 2, que ya te pidió Antía).

**Métricas que cambian:** MV4 se parte en MV4 y MV4b; MV18 nueva; MV7 informa casas que rozan. Ninguna cifra de `monte.json` cambia, así que MV1, MV3, MV5, MV6, MV8 y MV17 quedan como las midió Antía. P983 cambia la siembra de las casas que cogen campo cerrado (pocas fuera de `--crisis`): Antía vuelve a pasar C1–C9 con `--monte` al programarlo. **Sin medir:** MV4b, MV18 y el efecto de P983 en la comida.

### 10.15 Respuesta de Roi a M1b (19-12-2026; P988–P993, provisionales)

Las cinco decisiones de Antía en M1b (ADR 0075, sección M1b) quedan confirmadas como provisionales:

1. **Monte compartido pastado por el vecino cuenta como pastado** (P988). Es lo que pasaba en las brañas comunales: la costumbre quema lo que el ganado usa, sea de quien sea. Sin esto, 0,01 quemas al año: la costumbre no existiría.
2. **Si pierde la 114 del jugador, sigue la de la costumbre; una 114 por monte compartido en cada asamblea** (P989). Perder no deja el monte sin quemar, y el jugador puede pelear cada monte por separado, que es la decisión interesante.
3. **Cuadrilla de febrero de 2 a 5, casi nunca 6** (P990). Se acepta; en M1c (el fuego que se escapa) el tamaño pesará en contenerlo y habrá que medirlo allí.
4. **La 721 no se fuerza con Mandar** (P991). Quemar con el castro en contra es de la asamblea (114), no de un mandato a una casa; evita que el prestigio salte la costumbre.
5. **MV14 se juzga como regla: pierde suelo con la tercera quema** (P992).

**Cifra de «no» a la 114** (P993): con el jugador diciendo siempre «no», sale en el 53,8 % de los turnos. Sin objetivo, pero está bien: el «no» pesa sin ser seguro, que es el dilema buscado. Si en la demo baja del 30 % o pasa del 80 %, se revisa.

**Fuera de M1b:** en Una vida, `hacer quemar` / `hacer rozar` y el corte la víspera de una quema con viento («mañana queman; hay viento») van a **M2b** (es la vista de persona); el riesgo del viento para el fuego que se escapa, a **M1c**.

### 10.16 Respuesta de Roi a M1c (19-12-2026; P994–P999, provisionales)

Sobre las decisiones 2, 3, 8 y 10 de Antía en M1c (ADR 0075, sección M1c) y sus cifras. Nada cambia el rumbo: todo provisional (0020) y se enseña en la demo del monte. **M1c se puede integrar tal cual**; lo de P998 es un cambio pequeño que va después, sin bloquear.

1. **Ante un vecino responde la casa con más gente en la cuadrilla** (P994): confirmado. Es «los que estaban allí» y el jugador lo entiende sin explicarlo; la frase del parte («Lo van a reclamar») no culpa a ninguna casa. Riesgo aceptado: si el conflicto B acaba en un pago, lo paga esa casa sola por una tarea de todos. Con MV15 en 0,009 al año casi no pasa; se revisa cuando exista la reserva del castro (entonces responde el castro).
2. **Los campos de un mismo sitio lindan entre sí** (P995): confirmado. Un agro es tierra abierta, sin cercas entre las parcelas de cada casa ([PROPUESTA]; la analogía es etnográfica, → Iria si quiere matizarlo en el códice). §10.6 queda completado con esta línea. Pesa poco: un campo sembrado arde con combustible 0,2.
3. **Criterios (P996, P997):** MV11 se juzga en las quemas mandadas que caen **en día de viento** (31 %, dentro de 20–45 %): es la decisión que medimos («quemar con viento»), y si no prende y se pasa al día siguiente sin viento ya no es esa decisión. Que de todas las «mañana» mandadas se escape el 17,6 % se informa sin objetivo: es el riesgo real que ve quien manda quemar «mañana» a ciegas. MV12 de la costumbre por 500 quemas del castro se acepta, pero es flojo (casi ninguna quema toca casas). **La prueba de verdad** se hace en la tanda «cada año» (el monte del castro, el que linda con los tejados, quemado todos los años): **tejados por cada 500 quemas del monte del castro ≤ 1** (con 20 × 50, como mucho 2). Si falla, §10.10 (`tejado` a 0,05).
4. **La quema del campo de una casa no reúne cuadrilla** (P998): **no se acepta**. «Cada casa quema su campo» es una costumbre que el jugador tiene que ver, y es la única vía del conflicto A (la casa que quema y alcanza el campo de otra). Regla: la cuadrilla de la quema de una casa coge **su casa, luego sus parientes y, si aún faltan para `gente_min`, brazos libres de las demás casas** (la ayuda entre vecinos para un trabajo de un día; [PROPUESTA], → Iria), por el mismo orden que la quema de lo común. Sigue respondiendo la casa dueña del campo. **Criterio nuevo MV19** (tanda `--crisis`, donde hay campos cerrados): de las quemas de casa pendientes, «aplazada por falta de gente» al final de la ventana **≤ 20 %**; se informa cuántos conflictos A salen (sin objetivo).
5. **Contención y MV15** (P999): bien como están; no se toca nada. Con 2–3 en la quema salta a otro trozo vuestro el 16–19 % y con 6 el 3–5 %: la cuadrilla pesa donde debe y el jugador lo ve en «Linda con:». MV15 (0,009 al año) es un techo: el fuego con los vecinos queda como riesgo de quien quema con viento (MV11), no como suceso de fondo, que es lo que queríamos.

**Para Antía (después de integrar M1c):** (a) en `agenda.cpp`, la quema de una casa: quien no es de la casa ni pariente entra como grupo 2 (detrás de los parientes) en vez de quedar fuera, con los mismos filtros de tarea que puede esperar; (b) en `galsim_monte_criteria`: MV12 en la tanda «cada año» (tejados por quemas del monte del castro) y MV19 en `--crisis`. Cambia la huella del monte encendido si alguna casa quema su campo; la de oro no.

### 10.17 Respuesta de Roi a la QA 1 del monte (19-12-2026; P1000–P1013, provisionales)

Sobre `docs/informes/qa-monte-1.md` (Uxía). Nada cambia el rumbo: todo provisional (0020) y se enseña en la demo del monte. **Fallo** = Antía lo arregla tal cual; **regla** = cambio de diseño con su P.

| QM | Qué es | Gravedad | Decisión |
|---|---|---|---|
| 1 | Regla | Crítico | P1000–P1002 |
| 2 | Regla (texto) | Importante | P1003 |
| 3 | Regla | Importante | P1004 |
| 4 | Regla | Importante | P1005 |
| 5 | Regla | Importante | P1006 |
| 6 | Fallo | Importante | P1007 (ya era la regla, §3.3) |
| 7 | Regla | Menor | P1008 |
| 8 | Regla y fallo de frase | Menor | P1009 |
| 9 | Fallo | Menor | Cada línea de norma con sitio y trozo (las dos líneas son la braña y el collado); la 114 caduca al quemarse («hecho el 12 de marzo») o al acabar la ventana |
| 10 | Fallo | Menor | Mientras está negro manda «recién quemado»; sin «buen pasto»; «la tierra se ha quedado pobre» se queda |
| 11 | Fallo | Menor | Título propio «Quemas:»; con todas las sendas abiertas, «Sendas: todas abiertas» |
| 12 | Fallo | Menor | Los bosques en `monte`, una línea («El robledal de la vaguada: bosque; da leña»); nombre ambiguo: «¿Cuál: el robledal de la vaguada o el del valle?» |
| 13 | Fallo | Menor | «No quemar este año {sitio}» |
| 14 | Fallo | Menor | «el primer día bueno: mañana» |
| 15 | Fallo | Menor | Con quema pendiente, solo la línea de la víspera (sin «Mañana viene viento.» en el tiempo) |
| 16 | Regla | Menor | P1010 |
| 17 | Fallo de frase | Menor | Asamblea de invierno sin 114 ni quema de la costumbre: «Este año ningún monte pide fuego.» (→ Iria) |
| 18 | Fallo | Menor | `abrir-senda` de una senda abierta o estrecha, rechazada al escribirla («La senda {del sitio} está abierta: no hace falta»); el rechazo del núcleo, con su razón. Solo se abren las tapadas y las cerradas (una estrecha se abre sola con el paso), para no gastar jornadas en balde |
| 19 | Regla provisional | Menor | P1012 (lo demás, M2b) |
| 20 | Fallo | Menor | La frase y la cifra el mismo día: la frase va en el parte del día en que baja la cabecera (o la cabecera ya rebajada); lo que sea más barato |
| 21 | Frase | Menor | → Iria: el nombre la primera vez en «Linda con:» |
| 22 | Equilibrio | Importante | P1011 (MV20) |
| 23 | Demo | Menor | P1013 |

**Por qué así (lo que cambia para el jugador):**
- **QM1.** Lo negro no arde: no hay nada que quemar en un trozo quemado hace menos de 8 meses, ni a propósito ni por un escape. Quemar en etapa 1 (año tras año) **sí** se puede: es la decisión con coste que queremos, y por eso avisa (P1002) en lugar de prohibirla. MV14 «cada año» no cambia (quema una vez al año). Una sola quema pendiente por sitio y «mañana» se gasta en un intento: repetir la orden ya no multiplica nada.
- **QM3 y QM4.** Un corte por quema, no por día de viento: el jugador decide una vez (quemar igual o esperar) y otra al final de la ventana. El escape que toca lo de otros o pierde suelo es grave e irreversible: corta siempre.
- **QM5.** Que la frase no prometa lo que el texto sin vecinos no hace, y que con vecinos se diga quién responde. La casa que ya perdió su siembra por la quema de todos no carga además con el vecino.
- **QM22.** Sí busco que el monte se cierre si se deja, pero **trozo a trozo**, no todo a la vez: el arranque igualado de los trozos sincroniza el cierre y el parte se llena. La palanca de lo compartido sigue siendo la asamblea; «quemar en el año del vecino con su permiso» es diplomacia (órdenes 8xx) y queda para después.

**Encargo para Antía (en este orden; ninguna cifra de `monte.json` cambia):**
1. **P1000:** rechazo de la 720 sobre un trozo en etapa 0 (texto al escribir, núcleo al aplicar, misma comprobación, como P686); trozo 0 = el más cerrado que no esté en etapa 0 (si no hay, rechazo); combustible 0 para un trozo en etapa 0 en el escape. **Criterio:** el guion de QM1 (semilla 42, `quemar monte mañana` + `dia` × 7 desde el 2-II) da como mucho una quema y ninguna pérdida de suelo; MV14 sigue igual en «cada año».
2. **P1001:** una pendiente por sitio (la nueva sustituye, el texto lo dice); «mañana» que no prende pasa a «el primer día bueno». **Criterio:** en ese guion no arde nada sin orden nueva tras el primer intento de «mañana» salvo un día bueno.
3. **P1002:** aviso de la tercera quema en ladera al dar la 720.
4. **P1003:** trozos por número o nombre en `quemar` y `proponer quema_compartida`; número delante en `monte`; error con la lista; línea de qué es un trozo en `monte` y `ayuda`; fuera el mensaje de «insistir» para un trozo mal escrito.
5. **P1007 (QM6):** `quemar`, `rozar` y abrir la senda cuentan en `site_days`. **Criterio:** MV4 con los sitios quemados; en la semilla 7, la senda del collado no se tapa en los 60 días tras una quema.
6. **P1004 y P1005:** cortes en `cuts_in` (víspera con viento, una vez por quema y otra a 7 días del fin; escape fuera de vuestro monte y pérdida de suelo) en «seguir» y «seguir hasta aviso»; `ayuda` con el fuego. **Criterio CM1** en `galsim_monte_criteria` (o en `galsim_life_criteria --texto`): cortes del monte por año en El común con la costumbre, media 0,5–3, ninguno > 5.
7. **P1006:** frase sin conflictos y con quien responde; en `ConflictSystem`, saltar la casa dañada por una quema de lo común en la misma ventana.
8. **P1011:** escalonar al fundar los trozos de cada sitio (k = 0 el «de arriba», el más cerrado: `anios_sin_trabajo` × (n − k) ÷ n); juntar en el parte las líneas de etapa 3 de un mismo sitio y día. **MV20** en `galsim_monte_criteria` (a los 3 años ≤ 50 % de los trozos compartidos en etapa 3; años 10–50 de la larga, 10–50 %). Volver a pasar MV9, MV17 y C1–C9 con `--monte`. **Además (QM22):** aislar si el monte influye en el hambre de la semilla 7 en marzo de 297 a. C. (`galsim_food_criteria` con y sin `--monte`, C3 por causa) y decírmelo.
9. **P1008, P1009:** «mañana» fuera de la ventana; la cuadrilla no sale con lluvia de mañana; «Lo más probable: buen día».
10. **P1010:** razones de la 114 por propuesta (frases de Iria) y sin «Tu voz» en la 114 de la costumbre.
11. **Fallos de texto:** QM9–QM15, QM17, QM18, QM20 (tabla de arriba); QM12 con el aviso de nombre ambiguo.
12. **P1012 y P1013:** mensajes de Una vida y el guion `monte_casa.txt` (campo cerrado con el gancho de `--pruebas`, quema de casa con viento, conflicto A y, si sale, un tejado).

Cambian a propósito las huellas del monte encendido (texto, `galsim --agenda`) por P1000, P1001, P1007, P1009 y P1011; la de oro no. Todo **sin medir**: lo mide Antía con los criterios de arriba.

#### Frases (Iria)

Revisadas el 19-12-2026 contra las de `sim/apps/galsim_texto/mountain_text.cpp`. Ningún anacronismo; ninguna lleva cifras. Antía programa **la columna «Definitiva»**.

| P / QM | Propuesta de Roi | Definitiva | Cambio y por qué |
|---|---|---|---|
| P1000 | «{Sitio}: se quemó hace nada; no queda qué quemar.» | «{Sitio}, el trozo {t}: se quemó hace nada; aún está negro y no queda qué quemar.» | Nombra el trozo (el rechazo es por trozo) y repite «aún negro» del parte, para que el jugador lo relacione. |
| P1002 | «Es la tercera vez en pocos años: la tierra se puede quedar pobre.» | «Es la tercera quema de este trozo en pocos años, y está en cuesta: la tierra se puede quedar pobre.» | El aviso solo sale en ladera, así que la frase dice por qué. «Quedar pobre» encaja con «la tierra se ha quedado pobre» del parte. |
| P1003 | «Cada monte se quema por trozos: un trozo es lo que una cuadrilla quema en un día.» | Igual. | Clara y sin medidas. |
| P1006 | «Desde {sitio}, el fuego pasó al monte de {fuera}; no les habrá gustado.» | «Desde {sitio}, el fuego pasó al monte de {fuera}; allí no lo habrán tomado bien.» | «No les habrá gustado» suena irónico para un daño serio; la nueva dice lo mismo con sobriedad. |
| P1006 | «… Lo van a reclamar, y responderá {casa}, que llevaba más gente en la quema.» | «… Lo reclamarán, y responderá {casa}, que llevaba más gente en la quema.» | Más seca; el sentido no cambia. |
| P1001 | «Sustituye a la quema que había prevista en {sitio}» | «Sustituye a la quema que estaba prevista en {sitio}.» | Corrección gramatical. |
| P1008 | «Fuera de febrero y marzo no se quema: queda para el primer día bueno de febrero.» | Igual. | Los nombres de los meses entran en la licencia del habla en castellano (0020 §5). |
| P1008 / P1004 | «Mañana viene viento, y vais a quemar igual.» | «Mañana viene viento, y vais a quemar {sitio} igual.» | Con varias quemas pendientes hace falta saber cuál. Las dos salidas de P1004 van detrás, como las pone Roi. |
| P1009 | «Lo más probable: buen día» | «Mañana, sin viento; la tierra lleva días seca. Lo más probable es que sea buen día.» | Sustituye a la frase actual («Lo más seguro es…»): una previsión no puede ser «segura», y con P1009 puede llover por la mañana. |
| QM17 | «Este año ningún monte pide fuego.» | Igual. | Sobria y de la época. |
| P1012 | «El monte lo ves al ir.» | «Cómo está el monte, lo sabrás cuando vayas.» | La original se entiende mal (parece «lo ves de camino»). |
| P1011 | «En {sitio} se cierran de matorral los trozos {a} y {b}: el ganado apenas encuentra pasto.» | «En {sitio}, los trozos {a} y {b} ya son matorral cerrado: el ganado apenas encuentra pasto.» | Misma fórmula que la línea de un solo trozo («ya es matorral cerrado»). |
| P1010 a favor | «El ganado necesita el rebrote.» | Igual. | |
| P1010 en contra | «Si sopla, se nos va a los campos.» | «Si sopla el viento, se nos va a los campos.» | El sujeto, para que se entienda leída sola en la asamblea. |
| P1010 sin decidir | «Que lo digan los que suben con el ganado.» | Igual. | |
| QM18 | «La senda {del sitio} está abierta: no hace falta» | «La senda {del sitio} está abierta: no hace falta abrirla.» | Faltaba el complemento. |

**Certeza de las prácticas que nombran (para el códice):**
- **Quemar el monte para pasto y abrir terreno:** [CONSENSO] sobre el registro. En el Bronce y el Hierro I hay mucho fuego y mucha presión ganadera (Campo Lameiro: Carrión Marco et al. 2010; Kaal et al. 2013; `docs/historia/paleoambiente.md`). Cómo se organizaba (por trozos, por turnos o en cuadrilla) es [RECONSTRUCCIÓN] por analogía con las estivadas y las rozas de la Galicia moderna (paleoambiente.md §«El monte se rehace»).
- **Solo a finales del invierno (febrero y marzo):** [RECONSTRUCCIÓN] por analogía etnográfica y climática; ninguna fuente arqueológica da la estación de las quemas castreñas.
- **Laderas que se empobrecen al quemarlas de más:** [CONSENSO] sobre el registro (erosión en las laderas quemadas y aradas, Cruz do Bocelo; paleoambiente.md); el ritmo de «tres veces en pocos años» es [RECONSTRUCCIÓN] de juego.
- **Lo recién quemado frena el fuego (cortafuegos):** [RECONSTRUCCIÓN] por el sentido físico y la práctica tradicional; no tiene fuente arqueológica.
- **Reclamar al vecino el fuego que pasa a su monte:** [RECONSTRUCCIÓN], igual que la reclamación de los robos (ADR 0063).

### 10.18 Respuesta a los arreglos de la QA 1 (Roi, 19-12-2026; P1024–P1026, provisionales)

Sobre `claude/monte-qa1-arreglos` (72d9868). Nada cambia el rumbo; ninguna cifra de `monte.json` cambia.

**1. CM1 (P1024): se acepta lo que da la regla; ni la a) tal cual ni la b).** La b) cortaría la víspera de toda quema decidida, y casi siempre no hay nada que decidir: la costumbre solo quema en un día bueno (sin viento) y casi nunca pasa nada (MV15). Sería un corte al año que el jugador aprende a saltarse, justo lo contrario de P1004 («un corte por quema con dilema»). Lo que el jugador tiene que decidir ya corta: el viento con una quema pendiente, los 7 últimos días y lo irreversible (escape a lo de otros, suelo perdido). Mi 0,5 era una cifra sin medir. **CM1 queda:** media de 0,3 a 3 cortes del monte al año en El común con la costumbre, ningún año > 5 (el suelo vigila que el monte no se quede mudo y el techo, que no se llene de avisos), y el desglose por motivo (viento, 7 días, escape, suelo) se enseña sin juzgar.

**2. Demo `monte_casa.txt` (P1025): vale como primera parte, con una segunda parte sin trampas para el viento.** Que la quema de una casa espere a un día sin viento es lo sensato y no se toca: el riesgo con viento lo elige el organizador, no la IA. Pero `fuego 8` enseña el salto, no la decisión. El dilema central del sistema (viento mañana: ¿quemar igual?) y el tejado salen solos con el monte del castro, que linda con las casas: la víspera con viento corta el tiempo y el jugador ordena `quemar monte mañana`. Así se ven el corte de P1004, la frase «vais a quemar … igual», el tejado y el coste de prestigio y confianza de la 720, con el viento de verdad. La primera parte (campo cerrado, 721, conflictos A y B) sigue con `fuego 8`, y el guion lo dice en pantalla («aquí se fuerza lo que pasa pocas veces»).

**3. Frases (P1026; las cierra Iria).** Lo que tienen que decir, no cómo:
- Los 7 días: qué pasa si no se hace («si no, se queda para el año que viene») y, en un sitio que se quema solo, las dos salidas, como la víspera con viento.
- El corte por viento: lo que va a pasar si el jugador no hace nada; con «el primer día bueno», que se espera («mañana viene viento; {sitio} espera a un día sin viento»), no «queda por quemar».
- El corte por suelo: la misma fórmula que el parte y P1002 («la tierra se ha quedado pobre»), con el sitio y el trozo; no «sin suelo».
- «… responderá {casa}, que quemaba su campo»: vale.
- **QM21**, los vecinos la primera vez en «Linda con:»: tiene que juntar su apodo (el de la gente, «los de abajo») con el nombre que sale en `cuentas` (el castro), una vez por pantalla, para que el jugador sepa con quién abrirá la cuenta si el fuego pasa. Después, solo el apodo.

**Encargo para Antía (en este orden):**
1. **P1024, CM1:** cambiar el criterio a 0,3–3 de media y ningún año > 5, y añadir el desglose por motivo (sin veredicto). **Criterio:** `galsim_monte_criteria --comprobar` cumple en la corta y en la larga.
2. **P1025, demo:** segunda parte de `monte_casa.txt` (o un `monte_viento.txt`) con el monte del castro: «seguir» hasta el corte de la víspera con viento y `quemar monte mañana`. Elegir la semilla o el año en que el fuego llegue a un tejado sin ganchos; si no aparece en las semillas 1–50 en los 3 primeros años, usar `fuego` solo en esa quema y que el guion lo diga. **Criterio:** se juega de principio a fin sin errores con `--vecinos --pruebas`, y enseña el corte de la víspera, la quema con viento, un tejado y la pérdida de prestigio. Los comentarios del guion dicen qué mirar, como en la primera parte.
3. **P1026, frases:** cuando Iria las cierre, las de los 7 días, el viento, el suelo y QM21.

### 10.19 Frases de los arreglos (Iria, 19-12-2026; P1026)

Revisado `claude/monte-qa1-arreglos` (72d9868) y §10.18. **Sin veto:** ningún anacronismo. Sustituyen a las provisionales de Antía; Antía las programa. `{lugar}` es lo que ya da `mountain_patch_place` (el trozo con su sitio) o el nombre del sitio si es «el más cerrado»; `{casa}` es la de `mountain_house` («la casa de Camalus»; en Una vida, «tu casa»).

| Dónde | Provisional (Antía) | Definitiva | Por qué |
|---|---|---|---|
| Parte, 7 días, sitio vuestro | «Quedan siete días para quemar y {lugar} sigue sin quemarse.» | «Quedan siete días para quemar y {lugar} sigue sin quemarse: si no arde antes, se queda para el año que viene.» (detrás, las dos salidas de siempre) | Dice qué pasa si no se hace (P1026). |
| Parte, 7 días, sitio compartido con Alto do Castro | Igual | «Quedan siete días para quemar y {lugar} sigue sin quemarse: si no arde antes, no se quemará hasta que os vuelva a tocar.» | Lo compartido se quema un año sí y otro no: no es «el año que viene». |
| Corte, 7 días | «quedan siete días para quemar {sitio}» | Vuestro: «quedan siete días para quemar {lugar}; si no, se queda para el año que viene». Compartido: «quedan siete días para quemar {lugar}; si no, hasta que os vuelva a tocar» | La misma idea que el parte, en corto. |
| Corte, víspera con viento, quema «mañana» | «mañana viene viento y queda por quemar {sitio}» | «mañana viene viento, y vais a quemar {lugar} igual» | La misma frase que la víspera del parte (P1008/P1004). |
| Corte, víspera con viento, «el primer día bueno» | Igual que arriba | «mañana viene viento: {lugar} espera a un día sin viento» | Lo que pasa si no haces nada es esperar (P1026). |
| Parte, víspera con viento, «el primer día bueno» | «Mañana viene viento: no es día de quemar.» | Se queda. Con una sola quema pendiente puede añadir «; {lugar} espera a un día sin viento.» | Opcional; la de ahora no dice nada falso. |
| Corte, escape a un campo | «el fuego de la quema se ha escapado» | «el fuego de la quema ha saltado al campo de {casa}» (Una vida, con su casa: «a vuestro campo») | Dice qué es lo grave. |
| Corte, escape a un tejado | Igual | «el fuego de la quema ha prendido la cubierta de {casa}» (Una vida: «de vuestra casa») | Misma palabra que el parte («cubierta»). |
| Corte, escape a un vecino | Igual | «el fuego de la quema ha pasado al monte de {vecinos}» (o «a las tierras de», como el parte) | `{vecinos}` en la voz del juego, como QM21. |
| Corte, varias cosas el mismo día | — | «el fuego de la quema se ha escapado» (la de ahora) | Cuando hay más de un destino; el parte da el detalle. |
| Corte, suelo | «el monte se ha quedado sin suelo de tanto fuego» | «en {lugar}, la tierra se ha quedado pobre de tanto fuego» | La fórmula del parte y de P1002 (P1026). «Sin suelo» exagera: queda tierra, pero pobre. |
| Parte, vecino con casa que responde | «… Lo reclamarán, y responderá {casa}, que quemaba su campo.» | **Visto bueno.** En Una vida, con su casa: «… y responderá tu casa, que quemaba vuestro campo.» | Solo falta la concordancia de Una vida. |

**QM21, los vecinos en «Linda con:».** La primera vez en cada pantalla, la gente de la voz del juego y, entre paréntesis, el castro como sale en el mapa; después, solo lo primero:

| Vecino (`vecinos.json`) | Primera vez | Después |
|---|---|---|
| `alto_do_castro` | «el monte de los de Alto do Castro» | igual (ya lleva el nombre) |
| `meira` | «el monte de los de abajo (Meira)» | «el monte de los de abajo» |
| `xinzo` | «el monte de los de más allá de Alto do Castro (Xinzo)» | «el monte de los de más allá de Alto do Castro» |
| `montesandeu` (solo `por_rio`) | «el monte de los del otro lado del río (Montesandeu)» | «el monte de los del otro lado del río» |

Con tierras de labor, «las tierras de» en lugar de «el monte de». El nombre del castro es la parte de `nombre_mapa` antes de la coma («Meira», no «Meira, «O Castelo»»); `cuentas` debería enseñar ese mismo nombre junto al id, para que el jugador lo reconozca allí.

**Coherencia con C11 (conflictos, ADR 0063 §18).** En la voz del juego (parte y tarjeta), Alto do Castro va por su nombre; «el castro viejo» es solo de la boca de la gente. Hoy `fire_people` y la línea del humo del vecino (suceso 84) dicen «los del castro viejo» en el parte: deben pasar a «los de Alto do Castro» y a «los de más allá de Alto do Castro» (como `told_speech`). Gravedad baja; no es veto. El menú de la asamblea («con los del castro viejo») puede quedarse: es lo que se dice en la asamblea.

**Certeza para el códice:**
- **Nombres de los castros vecinos:** no se conoce el nombre antiguo de ninguno [CONSENSO]; el juego usa el topónimo actual del mapa, como con Castrolandín, para que el jugador los sitúe. Los apodos («los de abajo», «los del otro lado del río») son [RECONSTRUCCIÓN] de juego por su posición respecto al castro (`vecinos.json`, `rumbo` y `distancia_m`).
- **Que lo compartido se queme por turnos con el castro vecino:** [RECONSTRUCCIÓN] (ya en §10.17).

**Demo `monte_casa.txt`:** sus comentarios no dicen nada falso de la época. El tojo en un campo abandonado, quemarlo y rozarlo antes de arar y una siembra de invierno ya nacida en febrero encajan con la biblia (`paleoambiente.md` §«El monte que vuelve», `04-hierro-castreno/economia-dieta-y-calendario.md`). Camalus y Boutius son nombres documentados en la epigrafía del noroeste (`data/nombres.json`). La fecha «299 a. C.» y los meses son la voz del juego (0020 §5). Un matiz (baja): «1100: se cierra de tojo» y «se ha cerrado de tojo» (líneas 7 y 13). Con unos 3 años sin trabajo, la biblia y `monte.json` dan brotes de tojo (etapa 2, 2–4 años); el matorral cerrado llega a los 5–8 años, o algo antes en la vega. Mejor «1100: se le mete el tojo» y «se le ha metido el tojo», salvo que el gancho lo deje de verdad en etapa 3.

**Adenda (Iria, 2026-12-19, sobre `claude/monte-qa1-remate`, 2402984).** Visto bueno histórico, sin veto. Las adaptaciones de Antía son fieles a §10.19: la víspera con viento del parte (solo con una quema de trozo pendiente), «responderá tu casa, que llevaba más gente en la quema» (buena analogía con la del campo), el corte del fuego que nombra el destino si es uno («ha saltado al campo de…», «ha prendido la cubierta de…», «ha pasado al monte de…»), «se ha escapado» si son varios, «vuestro campo» y «vuestra casa» en Una vida, y `{casa}` por quien la encabeza con su número si el nombre se repite. Los guiones `monte_viento.txt` y `monte_casa.txt` no afirman nada falso de la época, y el de viento avisa del gancho `fuego 20`. Cambios de texto míos (sin lógica): etapa 2 del campo en `monte`, «se cierra de tojo» → «se le mete el tojo»; en el parte, «El campo que dejó {casa} se cierra de tojo.» → «… se llena de tojo nuevo.» (también el campo libre), y el trozo de pasto, «se cierra de tojo: el ganado encuentra menos pasto» → «se llena de tojo nuevo: …» (con unos 3 años sin trabajo hay brotes, no matorral cerrado; el cerrado es la etapa 3). En «Quemas», «les toca a los del castro viejo» → «les toca a los de Alto do Castro» (C11). Se quedan con «el castro viejo» las líneas de la asamblea (`mountain_assembly_lines` y la respuesta de la 114), porque es lo que se dice en la asamblea. Las maquetas antiguas de este documento (§3, la tarjeta y las tablas de frases) siguen con «se cierra de tojo»; vale lo de esta adenda.
