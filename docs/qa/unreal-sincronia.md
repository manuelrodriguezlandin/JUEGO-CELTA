# Auditoría: qué llega del núcleo a la escena de Unreal y qué puede hacer el jugador

Antía (programación), 28-12-2026, rama `claude/antia-sincronia`. Auditoría sin cambios de código: leído `game/Source/Lethes/`, el plugin `GalSim` (`GalSimWorker.cpp`, `GalSimSubsystem.cpp`, `GalSimTypes.h`), `c_api.h`, `c_game.h`, `c_frontend.h`, el despachador de órdenes del texto (`text_game.cpp`, `person_mode.cpp`, `cards_*.cpp`) y las notas del portátil de `docs/tareas-pc.md` §0. Nada de esto se ha visto en pantalla: todo sale del código.

Motivo: el director dice «no se puede hacer nada como tal, el ecosistema no se sincroniza, no hay acciones».

## Resumen en cinco líneas

1. **Lo que se ve:** la gente, su actividad y su sitio en cada franja, las cabañas por tarea, los campos, el ganado, la leña y la piedra, el cielo, la estación y las huellas del robo. De 43 cosas que pasan en el núcleo, 17 se dibujan y siguen al núcleo (40 %), 14 a medias y 12 nada. Contando la mitad por las de a medias, sale un **56 %**.
2. **Lo que no se ve:** el monte que vuelve y las quemas, el fuego, las heridas y la enfermedad (salvo la cama), el hambre, el frío, la asamblea reunida, los vecinos, los ladrones, la comida y el comercio.
3. **Lo que se puede hacer sin teclear:** 36 de las 67 acciones del texto (**54 %**). En El común son 23 de 39; en Una vida, 13 de 28. En El común, lo que falta se puede escribir en la línea de órdenes, pero esa línea solo sale con el panel Zonas abierto. **En Una vida no hay línea de órdenes:** las 15 acciones sin botón no se pueden hacer.
4. **Lo que rompe la sincronía:**
   - la foto de cada día lleva **el estado del final del día**, pero se enseña desde el alba. El montón de leña crece y la cabaña sube su capa antes de que nadie salga a trabajar;
   - a ×1–×3 un robo no para el reloj: a ×3 hay 3 segundos para contestar;
   - el humo no mira si la casa tiene fuego.
5. **Con eso, «no hay acciones» es cierto a medias.** Las acciones de El común que tocan el mundo (zonas, sitio de cabaña, encargo) tardan un día en verse. Las demás son de panel y no tienen consecuencia visible. A ×1 un día dura 2 min: en 10 minutos de mirar pasan 5 días.

## 1. Del núcleo a la escena

La foto (`FGalSimSnapshot`) la publica `FGalSimWorker::Publish` una vez por día del núcleo y cada vez que se da una orden (`RunCommands`). Dibuja `ALethesScene::Tick`. Las cabañas, los montones, la gente, el ganado y las huellas se rehacen con cada foto nueva; los campos, con cada día nuevo; la gente y el ganado, también al cambiar de franja (según el reloj de `GalSimClock`).

Leyenda: **Sí** = se dibuja y sigue al núcleo · **Parcial** = algo se ve, pero no todo, o con datos de la capa · **No** = no está en la escena (como mucho, en un panel de texto).

| # | En el núcleo | ¿En la foto? | ¿En la escena? | Cómo | ¿Cambia? |
|---|---|---|---|---|---|
| 1 | Personas vivas del castro del jugador | Sí, `People` | **Sí** | `ALethesPerson` por id; nace y se va con la foto (`SyncPeople`); edad, sexo, ropa | Cada día |
| 2 | Actividad de cada franja | Sí, `Slots[].Activity` | **Sí** | Gesto de `gestos.json` (las 19 actividades tienen gesto), objeto en la mano | Cada franja |
| 3 | Dónde está (lugar, sitio de zona) | Sí, `PlaceLabel`, `Sites[]` | **Sí** | `TargetOf`: sitio de `lugares_terreno.json`, parcela de su casa, lugar de la agenda o la croa | Cada franja |
| 4 | Obra en que trabaja | Sí, `Slots[].Work` | **Sí** | Alrededor de la cabaña, mirando a la pared | Cada franja |
| 5 | Obras y su avance por tarea | Sí, `Works[].TaskProgress` | **Sí** | `ALethesHut::ShowWork`: postes, entramado, barro, cubierta, puerta y hogar; acopios por tarea | Cada día (ver §4.1: se adelanta) |
| 6 | Estado de la cubierta (`Roof`, `Posts`, `Condition`) | Sí | **Parcial** | Solo «sin techo» quita la cubierta. «Gotea» y el desgaste poco a poco no se ven | Cada día |
| 7 | Reparaciones | Sí (clase 2) | **No** | `IsDrawn` las salta (no tienen solar). Se ve a la gente en la cabaña | — |
| 8 | Dónde duerme cada casa | Sí, `SleepsInWork`, `Housing` | **Sí** | Interiores con camas ocupadas de noche; Alto do Castro, a la puerta de una de sus 9 casas (cuál, lo elige la capa) | Cada día |
| 9 | Campos: de qué casa y qué siembra | Sí, `Mountain` (campo) y `SownM2` | **Sí** | `ALethesFields::SowStrips`: franjas por cultivo en las parcelas del manifiesto | Al sembrar |
| 10 | Estado del cultivo (siembra → siega) | Solo el calendario, `Crops` | **Parcial** | `StageOf`, por el calendario del cultivo, igual para todas las casas. Ni la cosecha mala ni la siega mojada se ven | Cada día |
| 11 | Ganado de cada casa | Sí, `Houses[].Heads` | **Sí** | `ALethesAnimal`, cabezas redondeadas, 40 como mucho por especie y casa | Cada día |
| 12 | Dónde pace | Sí, `PastureSite` | **Sí** | En el sitio del pasto; sin pasto, junto a la cabaña (el sitio lo pone la capa); de vuelta en la velada | Cada franja |
| 13 | Leña y piedra del castro | Sí, `Castro.WoodLoads`/`StoneLoads` | **Sí** | `ALethesHeaps`: piezas por escalones; la leña a partes iguales detrás de cada cabaña (el reparto lo pone la capa) | Cada día (§4.1) |
| 14 | Casa sin fuego entero (`Hearth`) | Sí | **No** | El humo sale de toda cabaña habitada (§4.3) | — |
| 15 | Bellota de cada casa | Sí, `AcornsKcal` | **No** | — | — |
| 16 | Comida y despensa de cada casa | Sí (paneles, `Larder`) | **No** | Solo en el panel Castro › Despensa | — |
| 17 | Monte: etapas de trozos y sendas, campos que se cierran | Sí, `Mountain[].Stage` | **No** | La vegetación es la horneada, fija. Un campo cogido pierde sus plantas (`ClearPlants`), pero nunca le vuelven | — |
| 18 | Quema del monte | Sí (`Stage`, `bBlack`, `LastBurnDay`); la cuadrilla, en la agenda | **Parcial** | La cuadrilla va al sitio con el gesto de quemar. Ni fuego, ni humo, ni suelo negro | Cada franja |
| 19 | Fuego que escapa, tejado quemado | `Condition` de la obra | **Parcial** | La cubierta desaparece con la foto siguiente; no se ve fuego | — |
| 20 | Zonas abiertas y marcadas | Sí, `Zones` | **Sí** | `ALethesZones` las tiñe en el suelo, **solo con el panel Zonas abierto** | Al dar la orden |
| 21 | Robo de ganado | Sí, `Thefts` | **Parcial** | `ALethesTracks`: huellas 5 días, que borra la lluvia; las cabezas bajan. Ni ladrones ni cercado | Cada día |
| 22 | Persecución, encuentro, choque | Solo la agenda (`perseguir`) | **Parcial** | Los de la partida se van a «fuera» y desaparecen allí. Ni el encuentro, ni la pelea, ni la vuelta con el ganado | Cada franja |
| 23 | Vigía de noche | Sí (agenda) | **Sí** | Despierta en la croa de noche (`AwakeAtNightFor`) | Cada noche |
| 24 | Heridas y secuelas (cojera, mano torpe) | Sí, `bWounded`, `Sequels` | **No** | — | — |
| 25 | Enfermedad y cama | Sí, `Health`, `bInBed` | **Parcial** | En la cama solo si está en cama y su franja es «descansar»; quien la cuida, a su lado. Fiebre y catarro no se ven | Cada día |
| 26 | Hambre, cansancio, frío, mojado | Sí | **No** | El manto sigue a la lluvia del día, no a la persona | — |
| 27 | Nacimientos | Sí (alta en `People`) | **Parcial** | La criatura aparece de golpe; la parida, en casa, y la que la asiste, en su casa (`AtHouse`) | — |
| 28 | Muertes | Sí (baja en `People`) | **Parcial** | El actor desaparece al alba de su día. Ni cuerpo ni entierro | — |
| 29 | Duelo | Sí (`MourningDaysLeft`; agenda `duelo`) | **Parcial** | Gesto de duelo y la velada a la puerta de la casa del muerto (`house_at`). Los días que quedan no se ven | Cada franja |
| 30 | Asamblea reunida | Sí, `bAssemblyDay`, `HeadVotes` (P1830, 28-12) | **Parcial** | La velada de cada asamblea, en corro en la croa; habla una cabeza cada vez y al final cada una enseña su voto (girándose: faltan los gestos de acuerdo, duda y rechazo). Por probar en el PC (`tareas-pc.md` §3.41) | Cada asamblea |
| 31 | Fiestas (solsticios, siega, matanza, pastos) | Sí (agenda) | **Sí** | `reunirse` en la croa | Ese día |
| 32 | Tiempo: lluvia, nubes, viento | Sí, `Weather` | **Sí** | `ALethesSky`, lluvia, cobertura, lechos de sonido (`ULethesAmbienceComponent`), el manto | Cada franja |
| 33 | Estación | Sí, `DayOfYear` | **Sí** | `KeepSeason`: la colección de parámetros de la vegetación | Cada día |
| 34 | Día y noche | Reloj de la capa | **Sí** | El sol y la luna con el reloj a ×1; en Una vida, con `Life.Slot` | Continuo |
| 35 | Humo de los hogares | — | **Parcial** | Cabañas habitadas y las 9 casas de Alto, siempre; más en la mañana y en la velada | Por franja |
| 36 | Alto do Castro y su gente | No (la foto trae solo el castro del jugador) | **Parcial** | Casas y parapeto fijos; solo se ven los nuestros que aún duermen allí | — |
| 37 | Vecinos (otros castros) | No | **No** | — | — |
| 38 | Gente de fuera (llegadas) | Sí (alta en `People`) | **Parcial** | Aparece y desaparece de golpe; no llega andando | — |
| 39 | Bodas con los vecinos | Sí (alta y baja) | **Parcial** | Igual que 38 | — |
| 40 | Trueque, préstamos, regalos | Sí, `Handovers` (P1832, 28-12; sin el regalo a fuera) | **Parcial** | En la velada, alguien lleva o va a buscar el cesto de puerta a puerta. Falta la res de una cuerda. Por probar en el PC (§3.41) | Ese día |
| 41 | Oficios y calidad de las herramientas | `Skills` | **No** | Solo en la ficha | — |
| 42 | Una vida: quien se acerca a hablar | Sí, `Life.Approaches` | **Sí** | `BringTalker` la pone delante y la cámara la mira | Al acercarse |
| 43 | Una vida: visita a otra casa en la velada | No (`house_at` no la cuenta) | **No** | Se queda en su casa | — |

**Recuento:** 17 sí, 14 a medias y 12 no, de 43. Por sistemas del núcleo:
- se ven bien la agenda, la construcción, las zonas y el tiempo;
- a medias, la comida (campos y ganado sí, la despensa no), la demografía (altas y bajas de golpe), las necesidades (solo la cama) y los conflictos (huellas y la partida que se va);
- nada del monte, la asamblea, el prestigio, las habilidades, la despensa, los vecinos ni el trueque.

## 2. Del jugador al núcleo

Unreal manda órdenes de cinco maneras:
- `SendCommand` (las palabras del texto por `galsim_game_execute`);
- `ChooseCard` (el botón de una tarjeta, que compone el núcleo);
- `SetSpeedMode`;
- la cámara;
- la línea de órdenes libre del gestor (`CommandBox`), que **solo se ve con el panel Zonas abierto** (`LethesHudWidget.cpp:1249`) y **no existe en Una vida** (`ULethesLifeWidget` no tiene caja de texto).

Además, la capa esconde las líneas «Escribe «…»» del texto (`LethesUi::IsTyped`). En la Asamblea se quitan todas, así que el jugador no ve ni la pista de órdenes como `imponer`.

### 2.1 El común (39 acciones)

| Orden del texto | ¿Sin teclear? | Cómo |
|---|---|---|
| `dia`, `semana`, `seguir`, `seguir hasta aviso` | **Sí** | Pausa, ×1, ×2, ×3 y «hasta aviso» de la barra |
| `proponer`, `sondear`, `proponer … insistir` | **Sí** | Panel Asamblea, un botón por opción; tarjeta de la propuesta (`proponer`) |
| `meta` | **Sí** | Asamblea o tarjeta de la meta |
| `sitio <casa> <n>` | **Sí** | Tarjeta de la cabaña, estaca en el suelo, `ULethesSitesWidget` |
| `zona <tipo> <sitio>` | **Sí** | Clic en el suelo con el panel Zonas abierto → ficha del sitio → «marcar aquí» |
| `zona <campo> <sitio> <casa>`, `zona ofrecer` | **Sí** | La misma ficha, «campo para…» |
| `zona quitar`, `zona sugerir` | **Sí** | Ficha del sitio; botón «sugerir» del panel |
| `zona … gente N` | No | Solo tecleando |
| `encargo <persona> <qué> <lugar> <días>` | **No** | «Encargar» en la ficha solo escribe `encargo <id> `; lo demás, a mano |
| `mandar` (750) | No | Tecleando |
| `imponer` (751) | Parcial | Solo con la tarjeta «no salió» (T2.20); si no, tecleando |
| `obra`, `sugerir-obra` (402) | No | Tecleando |
| `prioridad`, `dirige`, `pausar`, `seguir-obra`, `dejar` | No | La ficha de la obra solo tiene «mirar» y «su casa» |
| `acoger` (940) | No | Ni tarjeta ni botón |
| `prestar` (900), `abrir-reserva` (901) | Parcial | Solo con la tarjeta de comida o simiente (T3.1, T3.2) |
| `perdonar` (902) | No | Tecleando |
| `cambiar` (910) | No | Tecleando |
| `quemar`, `no-quemar`, `abrir-senda` (720–722) | No | La pestaña Monte enseña el texto; se teclea |
| `proponer quema_compartida`, `proponer para_fuera` | Parcial | Con su tarjeta; el botón del catálogo manda `proponer para_fuera a` sin vecino |
| `postura` (800) | No | Tecleando |
| `perseguir` (802), `encuentro` (803) | **Sí** | Botones sacados de las líneas de la parada (`TheftChoices`) |
| `plan`, `papel` (801) | No | La pestaña Plan solo enseña |
| `acusar`, `ver-ganado`, `preguntar`, `dejarlo` (826–829) | **Sí** | Pestaña Robos (`LethesUi::AddThefts`) |
| `ir-a-por` (804) | **Sí** | Pestaña Robos |
| `llevar`, `soltar` | **Sí** | Tab, doble clic, menú del botón derecho, ficha; la rueda |
| `guardar`, `cargar` | No | `galsim_game_save`/`_load` no se llaman en Unreal; solo `guardar` tecleado (escribe donde arrancó el editor) |
| Lecturas: `gente`, `despensa`, `ganado`, `oficios`, `obras`, `asamblea`, `zonas`, `monte`, `plan`, `robos` | **Sí** | Paneles Castro (5 pestañas), Asamblea, Zonas (4 pestañas), Crónica |
| `llegadas`, `deudas`, `trueque`, `grafica`, `ordenes` | No | No hay panel; solo tecleando |

Cuento 23 de 39 acciones con botón; cuando la acción solo sale con su tarjeta, cuenta como botón.

### 2.2 Una vida (28 acciones)

Con botón o tecla: `seguir`, `hacer <actividad>` («otra cosa» en la rueda), `ir` (el mapa, M), `hablar` (tres temas), `responder` (1–6 o botones), `dormir` y `descansar`, `velar` y `dormir-aqui` (en la visita), `soltar`, `elegir`, los verbos del robo (R) y `perseguir`/`encuentro` cuando encabezas. Son 13.

Sin botón y **sin manera de teclearlas** (no hay caja): `rutina`, `no-comer`, `comer-poco`, `aguantar`, `secarse`, `esperar`, `hasta-que-acabe`, `dias`, `mesa`, `ofrecer`, `tantear`, `aceptar`/`rechazar` (la contraoferta), `pedir`, `devolver` y `perdonar`. Son 15. Las tarjetas están ocultas en Una vida (`LethesHud.cpp:160`), así que la tarjeta T3.3 «os piden comida» tampoco sale. La petición se contesta con la rueda.

### 2.3 Clic en el mundo (`ALethesHud::HandleMouse`, `PickAt`)

| Clic | Qué hace |
|---|---|
| Persona, izquierdo | Su ficha (seguir con la cámara, su casa, encargar, llevar) |
| Persona, doble clic | Llevarla (`llevar <id>`) |
| Persona, derecho | Menú: llevar, ficha, seguir con la cámara; «qué se sabe» apagado (sin códice) |
| Animal | La ficha del rebaño de su casa |
| Cabaña o refugio | La ficha de la obra (mirar, su casa); nada que mandar |
| Estaca | Solo con una tarjeta de cabaña abierta o con la pantalla de sitios: `sitio <casa> <n>` |
| Suelo | Con el panel Zonas abierto, la ficha del sitio (marcar, ofrecer campo, quitar); sin él, cierra la ficha |
| Montón, campo (sin Zonas), huella, casa de Alto, humo | Nada |

## 3. El bucle visual: lo que haces y cuándo lo ves

Las órdenes se aplican **el día siguiente** (`submit_order`). La foto del día siguiente llega cuando acaba el día de reloj: a ×1 tarda hasta 2 minutos y a ×3, unos 3 segundos.

| Si haces… | Ves enseguida | Ves después | ¿Cierra el bucle? |
|---|---|---|---|
| Marcar una zona de leña en el bosque | El sitio teñido como «mañana» (con Zonas abierto) | Al día siguiente van allí con el gesto de leña y vuelven en la velada. El montón crece **al alba de ese mismo día, antes de que salgan** (§4.1) | Sí, con el orden al revés |
| Marcar un campo para una casa | El tinte | Cuando se siembra, sus franjas; la gente cava en su parcela (`WorkPoint`) | Sí |
| Elegir el sitio de una cabaña | Las estacas | Los acopios y las capas de la cabaña por tarea, a saltos de un día | Sí |
| `encargo` (tecleado) | La respuesta del texto | La persona va al sitio al día siguiente | Sí, pero tecleando |
| Proponer una norma | La respuesta y el sondeo | La votación en el panel; la gente no se reúne (salvo en primavera); el efecto, solo si mueve gente (la 100, las obras) | A medias |
| Perseguir ya o juntar a N | El botón marcado | Al día siguiente la partida se va a «fuera» y desaparece. Si vuelve el ganado, aparecen las cabezas. No se ve el encuentro | A medias |
| Acusar, ver ganado o preguntar | La respuesta del texto | Quien pregunta se va a «fuera» (`explorar`); lo demás, en el panel | No |
| Quemar monte (tecleado) | La respuesta | La cuadrilla va con el gesto; el monte no cambia, ni antes ni después | No |
| Prestar, regalar, cambiar o acoger | La respuesta o la tarjeta | Nada en la escena | No |
| Mandar o imponer | La respuesta | Nada propio (lo que mueva la orden en la agenda) | No |
| Llevar a una persona | La cámara baja a ella | Se vive su día con la rueda y la primera persona | Sí |

## 4. Lo que rompe la sincronía

1. **Un día por delante (gravedad alta).** `Publish` lee el mundo **después** de `galsim_fe_step_game`: la foto del día D trae la agenda de D y el estado del final de D. La escena la juega franja a franja durante los 120 s del día D, pero cabañas, montones, campos, ganado, altas y bajas cambian al empezar la foto, es decir, al alba. Ejemplos que fallan:
   - la capa de barro sale antes de que lleguen los que la manchan;
   - la leña del día está ya en el montón por la mañana;
   - quien muere esa tarde desaparece al alba y no está en su franja de la mañana;
   - las huellas de un robo de la noche D salen la mañana de D (`Today >= Theft.Day`).

   La cama se arregló aparte, con `LethesInBed`; lo demás no.
2. **El reloj no para ante un robo a ×1–×3 (media).** Solo paran las tarjetas (`bCardHolds`) y «hasta aviso». Los avisos solo mueven la cámara si se pulsan (`OnWarning`, desde la barra). Con un robo, el día siguiente llega al terminar el día de reloj, y con él la decisión por defecto. A ×3 hay unos 3 segundos para contestar.
3. **Humo inventado (baja).** `SyncSmoke` pone humo en toda cabaña habitada y en las 9 casas de Alto, sin mirar `Houses[].Hearth`. Una casa sin leña humea igual.
4. **El monte fijo (alta para «el ecosistema»).** La vegetación horneada no sigue a `Mountain[].Stage`. Un campo dejado no se cierra y un trozo quemado sigue verde.
5. **El cultivo por calendario (baja).** `StageOf` usa los días de `Crops`, que son la única definición del núcleo (bien). Pero una casa que siega tarde, siembra menos o pierde la cosecha se ve igual que las demás.
6. **Repartos que pone la capa (baja):**
   - la leña del castro, a partes iguales entre cabañas;
   - qué casa de Alto ocupa cada familia (`Household % 9`);
   - el redil junto a la cabaña.

   Son de presentación, pero el jugador puede leerlos como datos.
7. **Alto do Castro sin su gente (media).** La foto solo trae el castro del jugador (`GALSIM_FE_PLAYER_SETTLEMENT`). El castro madre humea, pero no tiene a nadie.
8. **Fuentes de tarjeta desconocidas (baja).** El núcleo tiene 11 fuentes (`GALSIM_CARD_SOURCE_*`) y `EGalSimCardSource` conoce 5. Las de la 6 a la 11 entran como `None`: se ven y se eligen, pero sin icono propio, y `OpenCard` no las encuentra.
9. **Una vida y el reloj (media, ya anotado en §0 de `tareas-pc.md` para Roi).** El tiempo lo mueven las órdenes (F), no el reloj. Al llevar a alguien en El común, se vive su día siguiente desde la mañana.
10. **El día 0 parado.** La tarjeta de los sitios para el reloj (sol incluido) hasta que se decide. Si no se ve la tarjeta, el mundo está quieto, y la gente está en Alto do Castro, a 800 m de la cámara de arranque. Es lo que se quería (ADR 0099), pero puede leerse como «no pasa nada».

## 5. Coste de cerrar cada hueco

Días de trabajo de un departamento. «PC» = solo se puede juzgar en el portátil o en el PC del hermano. «Diseño» = el jugador lo notaría: antes, Roi y el director.

| Hueco | Qué haría falta | Días | ¿PC? | Quién |
|---|---|---|---|---|
| 4.1 Un día por delante | Guardar la foto anterior y que la escena aplique lo que cambia (capas, montón, altas y bajas) cuando lo hace la franja: la obra al acabar la franja de obra, la leña en la velada y la muerte en su franja. Sin tocar el núcleo | 1,5 | Sí | Antía |
| 2.x Órdenes de El común sin botón | Ficha de obra (prioridad, pausar, dirige), encargo con selector (quién, qué, dónde, días), postura, papel, acoger, perdonar, cambiar, quemar y senda en la ficha del sitio de monte, mandar en el «no» | 4–6 | Sí | Antía + Xoán (iconos) + Roi (diseño de menús) |
| 2.2 Una vida sin línea ni botones | Rueda o tarjetas para rutina, comer poco, esperar, hasta que acabe, la mesa del trueque y pedir/devolver; o, como mínimo, la línea de órdenes también en Una vida (0,5 días) | 3–4 (0,5 la línea) | Sí | Antía + Roi |
| 4.2 Robo a ×1–×3 | Que la parada del robo pare el reloj como una tarjeta (lo cubren las tarjetas del robo que hace la otra Antía) | 0,5 | Sí | Antía (la de las tarjetas) |
| 4.4 Monte, quema y fuego | Cambiar las instancias de vegetación por etapa del nodo, una calca de quemado, fuego y humo de quema, y tejado ardiendo | 5–8 | Sí | Xoán + Antía |
| 24–26 El cuerpo de la gente | Cojera, vendas, palidez y tiritona, alguien sentado con fiebre | 3–5 | Sí | Xoán + Iria |
| 21–22, 37 Ladrones, partida, vecinos | Ladrones en las huellas de la noche; la partida que vuelve con el ganado y el encuentro en el borde; los castros vecinos de lejos | 4–6 | Sí | Antía + Xoán; diseño de lo que se enseña de noche |
| 30 Asamblea reunida | Que la agenda ponga `reunirse` en la croa el día de la asamblea | 1 núcleo + 0,5 escena | Sí | Diseño (Roi), después Antía; cambia huellas de oro |
| 27–28 Nacimiento, muerte y entierro | La criatura en brazos, el cuerpo en la casa y el entierro | 2–3 | Sí | Xoán + Iria |
| 4.7 Alto do Castro vacío | Lectura de la gente de otro castro (función nueva de la interfaz C, compatible; nivel agregado) | 2–3 | Sí | Antía |
| 4.3 Humo según el fuego | Leer `Houses[].Hearth` en `SyncSmoke` | 0,25 | Sí | Antía |
| 4.8 Fuentes de tarjeta | Ampliar `EGalSimCardSource` y sus iconos | 0,25 | Sí | Antía |
| 2.3 Clics en montón, campo y huella | Montón → despensa; campo → su zona; huella → su robo | 1–1,5 | Sí | Antía |
| Guardar y cargar | `galsim_game_save`/`_load` con un botón | 1 | Sí | Antía |
| 15–16, 40 Comida y comercio a la vista | Hórreo o granero que se llena, y cestas que se llevan | 3+ | Sí | Diseño + Xoán |

Todo se programa en la nube, pero nada de la escena se puede ver aquí: cada arreglo necesita una pasada en el portátil.

## Los cinco peores, para la queja del director

1. **No se puede mandar lo que más se manda** (encargos, obras, postura, plan, monte, acoger), y en Una vida 15 acciones no se pueden hacer de ninguna manera: 4–6 días, más 3–4 de Una vida (0,5 si basta con la línea de órdenes).
2. **El día por delante:** los resultados se ven antes que el trabajo, y eso es justo «no se sincroniza». 1,5 días.
3. **El monte no vive:** ni lo que vuelve, ni quemas, ni fuego. 5–8 días.
4. **Robo, partida y vecinos sin nadie a la vista,** y a ×1–×3 el robo no espera: 4–6 días, más 0,5.
5. **El cuerpo de la gente no cuenta nada** (heridas, enfermedad, hambre, muerte): 3–5 días, más 2–3 de nacimiento y muerte.
