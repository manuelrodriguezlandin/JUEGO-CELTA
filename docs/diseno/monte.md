# El monte que vuelve · Campos, sendas y leña cuando nadie los trabaja (propuesta)

_Estado: **propuesta de Roi (jugabilidad), 17-12-2026 (mañana)**, sobre la directriz del director [0057](../decisiones/0057-conflictos-con-intervencion-y-monte-que-crece.md) §4 («si no se desbroza ni se recogen las cosas naturales, va creciendo como pasa en la vida real»). Amplía las zonas de trabajo ([ADR 0055](../decisiones/0055-zonas-y-encargos.md); [`modos-de-juego.md`](modos-de-juego.md) §7.5) y las sendas (P431). Base: Iria, `docs/historia/paleoambiente.md` §2.5 (17-12). Sin revisar por Iria, Antía ni Xoán. Pregunta de rumbo: **32** (quemar el monte); detalle: **P574–P581**._

_Todo **sin medir**: hoy el núcleo solo hace rebrotar la leña (25 % al año, `zonas.json`)._

---

## Resumen (para el director)

- **El paisaje recuerda lo que haces.** Un campo que se deja se llena de hierba y zarza el primer año, de tojo y retama a los 2–4, es **matorral cerrado a los 6** (ya no se ara sin rozar) y, si hay bosque cerca, **asoman abedules a los 12 y es un bosquete a los 25**. Sin árboles cerca que den semilla, se queda en tojal.
- **Las sendas que nadie pisa se cierran:** la hierba las tapa el primer año y el tojo y la zarza **las cierran a los 3** (2–5). El surco se ve durante décadas y se reabre en poco tiempo.
- **El monte cortado para leña rebrota** (4 años para la leña menuda, como ya hace el juego).
- **Lo frenan** cultivar, pastar (las cabras comen hasta el tojo), rozar (el tojo es cama del ganado y abono) y, según la **32**, quemar.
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
- **Quemar** (según la **32**): rozar y quemar para pasto o para abrir campo.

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
| **Quemar** (según la 32) | Vuelve a la etapa 1 en un día, deja rebrote tierno para el pasto; riesgo de que se escape | Izco et al. 2006: 17–18 |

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

## 4. Interacción con otros sistemas

- **Zonas (0055):** la etapa del sitio entra en la calidad y en el rendimiento (pasto, campo), en el camino (senda) y en las palabras del panel. Una zona quitada empieza a cerrarse.
- **Comida:** el campo en etapa 1–2 sin escarda rinde menos; en etapa 3 no se siembra hasta rozarlo.
- **Agenda:** las idas a un sitio pisan su senda (paso); rozar es una tarea nueva (de invierno sobre todo, temporada baja).
- **Ganado:** el pasto mantiene el monte bajo; el tojo rozado es cama del ganado.
- **Construcción:** el tojo y el brezo rozados sirven como cubierta de urgencia (ya en `construccion.json`, analogía).
- **Caza (H1.5):** el matorral alto y el bosquete dan refugio a corzos y jabalíes (más caza cerca de los campos dejados).
- **Conflictos:** el monte comunal y sus turnos de roza y quema son una causa de lindes; una quema que se escapa a lo ajeno abre un conflicto ([`conflictos.md`](conflictos.md) §4.1).
- **Paisaje de época:** el brezal y el tojal del Hierro (`paleoambiente.md` §2.3) son lo que queda cuando se roza y se quema; el juego debe llegar a ese paisaje solo, por lo que la gente hace.

## 5. Qué entra primero

- **M1 (núcleo y texto):** contador por sitio y por campo; etapas 0–3 con sus efectos en el campo y el pasto; frenos de cultivo, pasto y roza; sendas por sitio con el paso de la agenda; palabras en `zonas` y en la ayuda; rozar como encargo.
- **M2:** etapas 4–6 (necesitan partidas de décadas), leña gruesa, suelo que se pierde, quema (según la 32), el mapa en Unreal.
- **Rendimiento:** una vez al día por sitio (14 en Castrolandín) y por senda; nada por persona.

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

## 7. Riesgos

- **Mantenimiento sin decisión:** si los sitios usados se cierran, sería una tarea fija aburrida. Por eso lo que se usa se mantiene solo (MV4, MV7).
- **Demasiado lento para verse:** con 6 años hasta el matorral cerrado, una partida de un año casi no lo ve. En la campaña de unos 20 años sí, y un castro que pierde gente lo ve en pocas estaciones (etapa 1–2). No se acelera sin preguntar: sería licencia.
- **Cifras sin fuente:** años de cada etapa, cierre de sendas y jornadas de rozar son [RECONSTRUCCIÓN] o equilibrio. El códice lo dice.
- **El fuego:** es la herramienta real del monte del Hierro, y también un peligro de incendio. La 32 decide si es del jugador.

## 8. Provisionales y preguntas

- **Provisionales P574–P581** en [`provisionales.md`](../decisiones/provisionales.md): etapas por sitio, campo y senda (P574), frenos (P575), sendas (P576), coste de reabrir (P577), lo que se ve (P578), leña (P579), lo usado se mantiene solo (P580) y métricas MV1–MV8 (P581).
- **Pregunta 32** (quemar el monte) en [`pendientes.md`](../decisiones/pendientes.md).

## 9. Listas

**→ Iria:** jornadas de rozar por hectárea (Sobrado Correa 2023, si se abre); si hay base para el cultivo temporal del monte quemado en el Hierro (dos años de cosecha y descanso; el centeno de las estivadas es anacrónico); qué plantas nombra la gente («toxo», «xesta», «uz», «carqueixa») según la guía de habla.

**→ Antía:** contador por sitio, campo y senda (§3), frenos, efectos en zonas y comida, rozar como encargo, MV1–MV8.

**→ Xoán:** las seis etapas en el terreno (y la flor amarilla del tojo y la retama por estación), la senda que se pierde, la palabra en el panel de zonas.
