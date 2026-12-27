# La primera demo jugable y bonita en Unreal · plan

_Estado: **propuesta de Roi (jugabilidad), 19-12-2026**, a petición de Breogán tras ver el director el nivel `Primera` en su PC («yo quiero llegar a jugar una demo bonita, ¿cuándo crees que la tendremos?»). La estimación técnica era mía; **la de Antía está en §13** (unas 25 semanas); la estrategia de arte sale de lo que Xoán ya tiene escrito (biblia visual §5, `tareas-pc.md` §3.7 y §7), **sin su postura aún**. Provisionales P1028–P1040 y P1045 (calendario); la ronda 6 y 40–43 ya está respondida (0077, 0078). **Calendario recalculado el 19-12 (§3).** **El 23-12, con la decisión 0085 (colocar, el robo según la situación y Una vida en primera persona), el calendario nuevo está en §15 y las preguntas 53 y 54 en `pendientes.md`; §3 queda como el de antes.**_

_Cómo leerlo: **Decidido** = lo aprobó el director (con su decisión). **Provisional (Pnnn)** = recomendación del estudio que se aplica y se enseña en la demo (0020 §2). **Propuesta** = mía, sin decidir. **Por verificar** = licencia o precio que no he podido leer en su fuente. **Sin medir** = cifra que no sale aún de una medida._

---

## Resumen en una página (para el director)

**Qué jugarás:** tu primer año en Castrolandín, desde que el grupo llega de Alto do Castro en primavera del 300 a. C. hasta la primavera siguiente, **en el relieve real**, con cabañas de postes, barro y brezo que la gente levanta, personas que viven su día, el ganado, el monte y las cuatro estaciones. Lo juegas desde arriba (**El común**: miras, encargas, propones en la asamblea) y **bajas a una persona cuando quieras**, en tercera persona, para vivir su día. **Una vida** (empezar siendo una persona) entra en una versión ligera.

**Cuándo (recalculado el 19-12 con la estimación de Antía y las decisiones 0077 y 0078; §3):** **hacia mediados de julio de 2027** si una Antía se dedica a la demo (horquilla: finales de junio a septiembre), o **hacia mediados de diciembre de 2027** si reparte su tiempo con el núcleo. Verás algo nuevo en tu PC cada 2–4 semanas, en nueve paradas: el 15-1, la comarca y el relieve del año 1; el 29-1, el castro de verdad; el 19-2, la gente yendo a su sitio; el 19-3, con sus gestos y sus caras; el 16-4, la asamblea y la despensa; el 7-5 ya juegas El común; el 28-5 bajas a una persona; el 18-6, Una vida; y el 16-7, la demo pulida y empaquetada para abrir con doble clic. Lo que más la adelanta: que el PC no pida permiso por cada orden (`tareas-pc.md` §3.8).

**Por qué no antes:** el núcleo ya tiene casi toda la demo (agenda, comida, obras, asamblea, zonas, monte, Una vida…); lo que falta es **enseñarlo**: unas 40 animaciones, la gente con cara y ropa de la época, la vegetación de cada estación y una interfaz de verdad. Lo más lento son **las personas** (cara, ropa y gestos que no existen en ninguna biblioteca: moler, hilar, segar con hoz).

**Lo que más acelera (§6):** que el PC esté encendido y conectado muchas horas (sobre todo de noche), el archivo de permisos (§3.8 de `tareas-pc.md`), **16 GB más de memoria** (más que el disco), un presupuesto pequeño de arte (150–300 €, por verificar) y dejar el núcleo **solo para lo que pida la demo** durante estos meses.

**Lo que te pregunto** (5, en `pendientes.md`): el ritmo del tiempo (6), qué abarca la demo (40), el presupuesto de arte (41), las horas del PC y la memoria (42) y qué hace el núcleo mientras tanto (43).

---

## 1. Objetivo y sensación de juego

**Objetivo:** que en una hora de juego el director sienta la visión entera en pequeño: un castro que vive solo, gente con su día, un año que pasa por sus estaciones, decisiones con coste (la asamblea, la leña, la quema) y la posibilidad de bajar a una persona y mirar el mundo con sus ojos.

**Sensación que buscamos** (por orden de las prioridades de 0040: gráficos, decoración, ambientación, mecánicas y fluidez):
1. **«Esto es Galicia y es de verdad»:** el relieve real hasta el horizonte (§3.7 de Xoán), la bruma de los valles, el robledal aclarado, el tojo y el brezo, el humo saliendo por la paja.
2. **«Esta gente vive»:** cada persona está donde dice su agenda, haciendo lo que dice, con un gesto reconocible; nadie está por estar (0014).
3. **«Mis decisiones pesan, pero no lo decido todo»:** la asamblea vota casa por casa; los encargos se pueden negar; el monte vuelve si no lo cuidas.
4. **«Puedo bajar ahí»:** Tab, y estás en la croa al lado de Camala moliendo.

**Lo que no buscamos en esta demo:** construcción libre bloque a bloque, guerra, comercio, mapa de Galicia, campaña con historia. Están diseñados o en camino, pero meterlos alargaría la demo meses sin hacerla más bonita.

---

## 2. Alcance: qué hace el jugador y qué se ve

### 2.1 El bucle

**Bucle corto (minutos):** mirar el castro → ver un aviso (la leñera va corta, una casa va justa, viene viento) → abrir la ficha o el panel → encargar, marcar una zona o preparar una propuesta → dejar correr el tiempo y ver el efecto en el mundo (gente que va al monte, la pila de leña que crece).

**Bucle de estación (10–20 minutos):** la asamblea al empezar cada estación (sondear, proponer, insistir) → las tareas de la estación se ven en el paisaje (siembra, siega, matanza, quema) → la despensa sube o baja → la siguiente asamblea.

**Bucle de la persona (cuando quieras):** Tab sobre alguien → vives su franja en tercera persona → alguien se te acerca y habla (charlas con tema, M2) → respondes, ayudas o sigues con lo tuyo → Tab y vuelves arriba, o te quedas.

**Duración:** un año a ×3 son unos 18 minutos de reloj (`menus.md` §4.4); con asambleas, fichas y bajadas a personas, **la demo completa dura de 1 a 2 horas**. Se puede seguir jugando después del año, pero el pulido solo se garantiza en el primero (P1028).

### 2.2 Lo que ya existe y se enseña

| Sistema del núcleo | En el texto hoy | Qué se ve en Unreal | Imprescindible |
|---|---|---|---|
| Fundación y demografía (0010) | `gente`, parte | 28 personas que llegan; nacimientos y muertes como avisos | Sí |
| Agenda por franjas (0026) y niños nunca solos (P505) | `agenda`, `hoy` | Cada persona en su lugar y con su gesto, franja a franja; los niños con alguien | Sí |
| Necesidades, tiempo del día y salud (0047, 0049) | `gente`, Una vida | Lluvia, viento y niebla del día; gente mojada que vuelve; alguien en cama | Sí (tiempo); salud, deseable |
| Obras de cabañas (0043) | `obras`, `obra` | Las cabañas suben de verdad: postes → entramado → barro → cubierta | Sí |
| Comida y despensa E1 (0031, 0076) | `despensa`, parte | Panel de la despensa con su semáforo; campos que se siembran y se siegan | Sí |
| Asamblea (0028) | `asamblea`, `sondear`, `proponer` | La gente que se junta en la croa y la ventana de la asamblea | Sí |
| Zonas, encargos, leña, piedra y bellota (0055, 0059) | `zonas`, `encargo` | Zonas pintadas en el suelo; gente que va y vuelve con haces; la leñera que crece | Sí |
| Mando y prestigio (0062) | `mandar`, `imponer` | El rango y el prestigio en la barra; «Mandar» ante un «no» | Sí (lectura); mandar, deseable |
| Monte y quema (0075) | `monte`, `quemar` | El tojo que se mete en los campos; la quema de febrero con fuego y humo; el fuego que se escapa | Sí (quema); escape, deseable |
| Ganado (0067) | `ganado` | Vacas, ovejas, cabras y cerdos en el pasto y en el cercado | Sí |
| Habilidades (0037) | `oficios` | En la ficha de la persona | Deseable |
| Vecinos, robo y persecución (0063) | `--vecinos` | Un robo de noche y la partida que sale; **desde 0085, el encuentro y la pelea en directo y la investigación en fichas** (`conflictos.md` §17.7) | **Sí (0085 §3)**; ir a su castro, contado |
| Una vida y charlas M2 (0053, 0070) | `--modo vida`, `llevar` | Tercera persona, quien se acerca y habla, respuestas | Sí (ligera) |

### 2.3 El común en la demo

**Imprescindible:**
- Cámara libre desde arriba sobre el relieve real (§5.3), con pausa, tres velocidades y «hasta el próximo aviso».
- **Seleccionar** una persona, una casa, una obra, una zona o un rebaño con el ratón y ver su ficha.
- **Barra de arriba** (estación, año, hora y tiempo en palabras; gente; comida en horquilla; próxima asamblea; rango y prestigio) y **avisos** a la derecha que llevan la cámara a su sitio (`menus.md` §4.1).
- **Asamblea** cada estación: sondear, proponer (hasta 3), insistir; resultado casa por casa con su razón (0028).
- **Despensa** con el semáforo por casa (E1).
- **Zonas y encargos**: marcar zona en el suelo, sugerir, encargar a alguien (con su «no» y su razón).
- **Quemar** un trozo del monte (orden 720) y ver la quema.
- **Llevar** (Tab o doble clic): bajar a la persona y volver.
- Guardar y cargar.

**Deseable:** «Mandar» e «Imponer»; la vista por capas (Z: sin techos) para ver dentro de las cabañas; el mapa de la comarca (M) con la lámina ilustrada de Xoán; la crónica (R); el códice (L) con 5–10 entradas.

**Fuera:** el libro de planos (trazar obras), la campaña y sus objetivos, el comercio, la guerra. **Desde 0085 §2, dentro:** elegir el sitio de cada cabaña nueva entre los que marca la ayuda y pintar campos y pastos (parada U3b, §15).

### 2.4 Una vida en la demo

**Imprescindible (versión ligera, P1029):**
- Elegir a la persona al empezar, de una lista con su retrato, su casa y una línea («Camala, 23 años, casa de Boutius; muele y teje»).
- **Primera persona por defecto** (0085 §4, como *Kingdom Come*; antes, tercera): andar (WASD), correr, mirar, con brazos y manos en los gestos; **V** pasa a tercera persona; el nombre y el parentesco al mirar a alguien (P53). Tu cara y tu ropa, en la ficha «Tú» con la figura entera, en la vista V y en las escenas de corte; las de los demás, de cerca en las charlas (§15.3).
- **La rueda (Q)**: seguir con la tarea (F), hacer otra cosa, ir a…, hablar con…, dormir; lo que hoy hace `galsim_texto --modo vida` (`menus.md` §5.2).
- **Quien se acerca y habla** (suceso 32 y charlas M2): la frase sale como subtítulo con su retrato y las respuestas en 2–3 botones.
- El tiempo de Una vida: 1 h de juego = 4 min; la tarea larga, a ×3 en tercera persona hasta que pasa algo (`modos-de-juego.md`).

**Deseable:** la ficha «Tú» (I) con lo que sientes, sabes y lo de hoy, en papel (la figura entera ya es imprescindible por 0085 §4).

**Fuera:** coger y dejar objetos con la mano, el inventario real (`objetos-e-inventario.md`), pedir u ofrecer tratos, la persona propia personalizada (S6).

### 2.5 Qué se ve: la escena

| Elemento | Imprescindible | Deseable |
|---|---|---|
| Relieve | El fino (2 × 2 km) con capas de suelo (hierba, tierra pisada, barro, roca, brezal) y la comarca hasta el horizonte con bruma | El Landscape definitivo (§3.5 de `tareas-pc.md`) |
| Vegetación | Robledal aclarado con tocones, tojo, xesta, brezo, helecho, alisos en el río, campos pequeños; colocada por reglas (pendiente, altura, distancia al río, uso de la simulación) | Hierba y matorral que se mueven con el viento del día |
| Estaciones | Cuatro estados de la vegetación y de los campos (biblia §3.2): brote, verde, siega y rastrojo, invierno pardo; luz y altura del sol del día | Los 12 meses con su floración |
| Tiempo | Sol, nubes, lluvia y niebla del día del núcleo (`weather.hpp`); charcos y barro en otoño e invierno | Viento en el humo y la vegetación |
| Castro año 1 | Cabañas de postes, barro y cubierta de brezo o paja según su avance; abrigos de varas; leñera, montón de piedra y tierra; cercados de ramas; humo por la paja | Interior de una cabaña con la puerta como única luz y humo bajo el cono (biblia §4.1) |
| Alto do Castro | A 0,8 km al **sur-sureste** (R5), como silueta de castro habitado (la madre): anillo de tierra, conos de paja y humo, sin piedra (§12.3) | Entrar en él |
| Personas | 28–35 personas con cara, pelo y ropa de la biblia (dos armarios: hombre, mujer, niños), andando entre lugares y con su gesto | Ropa con desgaste por persona; heridas y embarazo visibles |
| Animales | Vacas, ovejas, cabras y cerdos pequeños de la biblia, pastando y en el cercado | Perros; fauna salvaje lejana (corzo, jabalí) |
| Fuego | Hogares, fuegos al aire libre y la quema del monte con humo | El fuego que salta a un tejado |
| Sonido (Uxía) | Ambiente por estación y distancia de la cámara (0040 §5), pasos, hacha, molino (con marcador hasta grabarlo, ver «Sonido (Uxía)»), voces lejanas sin palabras | Instrumentos dentro del mundo (gaita como licencia): fuera de esta demo, no hay grabación libre |

**Base histórica:** el castro del año 1 es vegetal y está en obra: **no hay casas de piedra** ni calles empedradas ni decoración en piedra (biblia §4.2, Iria). Las casas de piedra que se asocian a los castros son posteriores y llegarán cuando la partida avance años; la demo enseña la piedra en el **montón** de la obra, en el zócalo de tierra y piedra y en los petroglifos del monte. Lo digo aquí porque el encargo hablaba de «casas de piedra»: **es una buena noticia para el calendario**, porque una cabaña de postes y barro se modela antes que un muro de piedra irregular (P1030).

---

## 3. Hitos

Cinco hitos, partidos en **nueve paradas**, cada una **vista o jugada por el director en su PC**, con criterios medibles.

### Calendario recalculado (Roi, 19-12-2026; P1045)

**De dónde salen las fechas:** las 25 semanas de programación de Antía (§13, por hito: 3,5 · 6,25 · 6 · 5,5 · 4), el reparto de 0077 (la demo y el proyecto completo a la vez) y la ronda de 0078 (alcance 40a, PC 42a). **Referencia: una Antía dedicada a la demo** y otra al núcleo, que es lo que 0077 prevé «cuando haga falta». Con una sola Antía a medias, columna de la derecha. Se cuenta:
- desde el 21-12, con las dos semanas de Navidad a medio gas y solo en la nube (interfaz C y cámara, que no piden el PC);
- **unas 3 sesiones de PC por semana, agrupadas**, de 3–4 horas: el PC sigue pidiendo «Permitir una vez» (`tareas-pc.md` §3.8), así que cada sesión necesita al director delante, se prepara en pocos scripts (`primera.ps1 -Jugar`) y se le avisa antes. Es lo que Antía ya supone en sus 25 semanas; **si §3.8 se resuelve y valen las noches sin él, todo se adelanta** (unas 2–3 semanas al final);
- la Semana Santa (22–28-3-2027) sin sesiones de PC;
- los recortes de Xoán (§4.6), lo de Iria (§12) y el sonido de Uxía repartido por hitos (§4.7).

**Por qué nueve paradas y no cinco:** U2, U3 y U4 pasan de 5 semanas de trabajo; para que el director vea algo nuevo en su PC **cada 2–4 semanas**, cada uno se parte en dos, y U1 tiene una parada previa con lo que ya está hecho en ramas.

| Parada | Qué ve o juega el director | Semanas de Antía (acumuladas) | Dedicada (referencia) | A medias |
|---|---|---|---|---|
| **U0** | Hecho: relieve real con cajas y cilindros | — | 19-12-2026 | 19-12-2026 |
| **U1a** · el año 1 y la comarca | La comarca hasta el horizonte (`claude/unreal-comarca`); **el relieve del año 1 sin zanja** ni pistas de hoy (`docs/arte/relieve-ano-1.md`, `primera.ps1 -Relieve ano1`); un lecho de sonido por tiempo (calma, lluvia, viento). En la misma sesión: medir la memoria (42a) y leer las licencias de Fab, Megascans y MetaHuman | 0,75 (+ lo de Xoán, Uxía e Iria ya hecho) | vie 15-1-2027 | vie 15-1-2027 |
| **U1** · el castro de verdad | Vegetación por reglas (8 especies, por nombre científico); cabañas del año 1 en 4 estados con **materiales de biblioteca**; el **maniquí de Epic** andando a su lugar; cámara del gestor; cielo y tiempo del núcleo; capturas automáticas en tres luces | 3,5 | vie 29-1 | vie 12-2 |
| **U2a** · la gente va a su sitio | Interfaz C bloques 1–3; caminos propios y llegar a tiempo (DU3), fundido a ×2–×3; clic en persona, cabaña, obra o rebaño y su ficha; velocidades y «hasta el próximo aviso»; sonido con sitio (hacha, ganado, río, hogar). **Antes:** los 16 GB, si la medida pasó de 14 | 6,5 | vie 19-2 | vie 19-3 |
| **U2b** · con su gesto y su cara | **6 gestos propios + «trabajar»** (moler de rodillas, acarrear, cavar, segar con hoz, cortar leña, sentarse junto al fuego); 6 caras MetaHuman con pelo de tarjetas, revisadas por Iria (R7); ropa provisional; animales con 2 animaciones; barra de arriba y avisos; pasos. **Antes:** los originales de Freesound (cuenta del director) | 9,75 | vie 19-3 | vie 30-4 |
| **U3a** · la asamblea y la despensa | Bloque 4 de la interfaz C; la ventana de la asamblea con la gente juntándose en la croa y el cuerno (si Iria da el visto bueno); la despensa con su semáforo; los 12 gestos; animales con 4–6 animaciones | 12,75 | vie 16-4 | vie 11-6 |
| **U3** · El común se juega | Zonas pintadas y encargos con su «no»; quemar un trozo, con su sonido; 4 estados de estación; interior con hogar y Lumen (plano C); guardar y cargar con la misma huella; 6 meses de partida de prueba | 15,75 | vie 7-5 | vie 23-7 |
| **U4a** · bajar a una persona | Tab sin pausar (≤ 1 s de corte); tercera persona, la rueda (Q), seguir con la tarea; el oyente en la cabeza | 18,5 | vie 28-5 | vie 17-9 (agosto fuera) |
| **U4** · Una vida | Elegir persona; charlas con subtítulo y retrato, **sin voz grabada**; las 30 caras con LOD; dos armarios (hombre y mujer) y uno de niños con 2 prendas cada uno; plano D | 21,25 | vie 18-6 | vie 29-10 |
| **U5** · la demo bonita | Paquete con doble clic; menús; el lecho de primavera y la mezcla final; un año entero en 5 partidas; pase de Iria y de QA; recorrido de 10 minutos | 25,25 | **vie 16-7-2027** (horquilla: finales de junio a septiembre) | **vie 17-12-2027** |

**Entre paradas:** dedicada, de 2 a 4 semanas siempre (4, las de U1a, U2b, U3a y U5). **A medias, la mayoría pasa de 4 semanas:** si se elige ese ritmo, entre dos paradas se le enseña al director lo que haya en la rama (un vídeo o una sesión corta) para no dejarle más de 4 semanas sin nada nuevo.

**Lo que mueve las fechas** (Antía, §13): las animaciones y MetaHuman (±3 semanas; se sabe en U2b con las 6 caras), las sesiones de PC (cada semana con menos de 3 es casi una semana más) y si el `TextGame` se deja envolver (±1; se sabe en la primera semana de U2a). Si en U2b va más de 2 semanas tarde, U4 se recorta antes que U3 (Una vida ligera ya es lo mínimo; lo que sobra es lo deseable de §2.4).

Las secciones de cada hito, abajo, siguen con sus criterios; donde había una parada intermedia, sus criterios son los del hito que la lleva.

**Reglas de medida en todos los hitos (P1031):**
- **FPS:** 1080p, calidad alta, en el PC del hermano; **p95 del fotograma ≤ 33,3 ms** (0074) en **tres planos fijos**: A, la vista inicial del gestor (cabeceo −10°, horizonte a la vista); B, la croa a pie con todas las personas en pantalla; C, el interior de una cabaña con hogar y humo (desde U3). 1 800 fotogramas por plano con `CsvProfile`, como en §3.6 de `tareas-pc.md`. Se anotan también la media, el hilo del juego, la GPU y la memoria de vídeo (≤ 7 GB de 8).
- **El núcleo** sigue en su hilo y fuera del fotograma (0041, 0045): coste por día ≤ 5 ms con todo encendido.
- **Arranque:** de doble clic a jugar ≤ 60 s (la primera vez, con sombreadores, aparte).
- **Iria:** la lista de anacronismos de la biblia §6 pasa en cada captura y vídeo antes de enseñarlo.

### U0 · Hecho (19-12-2026): el relieve real con cajas y cilindros

`Primera`: el relieve de Castrolandín, 13 cajas y 27 cilindros sobre el suelo; 4,40 ms de media y 4,71 ms de p95 (≈ 227 FPS).

### U1 · «El castro de verdad» (viernes 29-1-2027; parada previa U1a el 15-1) · se ve

**Qué ve el director:** un vuelo de 1–2 minutos por Castrolandín en la mañana de un día de primavera y otro de otoño con lluvia, y la misma escena moviendo la cámara él mismo.

**Criterios:**
1. Suelo hasta el horizonte en todas las direcciones, sin franja azul ni rendija en el borde del recorte (§3.7); al oeste-suroeste, el valle del Umia hasta la ría, casi borrado por la bruma.
2. El relieve fino **del año 1** (sin zanja, pistas ni carreteras de hoy; `docs/arte/relieve-ano-1.md`, Iria R1–R2) con **al menos 5 capas de suelo** pintadas por reglas (hierba, tierra pisada en la croa y los caminos, barro, roca, brezal); la ortofoto, solo para el agua y la forma del terreno, **nunca** para el uso del suelo (R2).
3. **Vegetación colocada por reglas** con al menos 8 de las 12 especies de la biblia (§3.1); ninguna especie de la lista prohibida (§6: eucalipto, pino, castaño…).
4. Las cabañas del núcleo como **cabañas de verdad**, rehechas para juego desde las de Blender con **materiales de biblioteca** (Xoán, §4.6), en su **solar reconstruido** (Iria, R3: sin calcar el plano de las casas de piedra), con su estado de obra en 4 pasos (postes, entramado, barro, cubierta). Viviendas, solo las casas que dé el núcleo (Iria cuenta 6–7 para 28 personas, R4); lo demás, abrigos, leñera y cercados, y la ficha de cada una dice qué es.
5. Las personas, aún sin cara: **el maniquí de Epic** (Manny y Quinn, Xoán §4.6) con andar y estar de pie, en sus lugares según la agenda.
6. Cámara del gestor con WASD, rueda, Q/E y límites de altura (§5.3).
7. Ciclo del día (sol y SkyLight) y tiempo del día leído del núcleo: al menos sol, nublado y lluvia.
8. **FPS:** planos A y B con p95 ≤ 33,3 ms.

### U2 · «La gente con su día» (U2a el 19-2 y U2b el 19-3-2027) · se ve y se toca

**Qué hace el director:** deja correr el tiempo a ×1, ×2 y ×3; pincha en personas y cabañas y lee sus fichas; ve una mañana entera de la croa.

**Criterios:**
1. **Interfaz C ampliada** (§5.1, bloques 1–3) y leída por la capa sin tocar el núcleo en el fotograma.
2. **Cada persona va andando a su lugar** por caminos sobre el relieve (no en línea recta por el aire) y llega a tiempo en ×1: en 20 días de prueba, ≥ 95 % de las personas están en el lugar de su franja a los 2 minutos de juego de empezarla (a ×2–×3, ver P1036).
3. **Gestos** (Xoán §4.6): en U2b, **6 propios + «trabajar»**; en U3a, **12 como mínimo** (moler, acarrear, cavar (no arar: R9), segar, cuidar el ganado, cortar leña, amasar barro, poner postes, cuidar a un niño, comer, sentarse junto al fuego, dormir); cada actividad de `actividades.json` tiene un gesto o el de «trabajar» genérico, y ninguna persona se queda en la pose de referencia.
4. **Primeras caras MetaHuman** (si la licencia está leída y anotada, §4.2): al menos 6 personas distintas, con la estatura de la biblia (155 y 163 cm de media) y ropa provisional.
5. **Selección:** clic en persona, cabaña, obra o rebaño abre su ficha en ≤ 0,2 s; doble clic en persona centra la cámara.
6. **Barra de arriba y avisos** (`menus.md` §4.1) con las frases del texto; un aviso pulsado lleva la cámara a su sitio.
7. Velocidades: pausa, ×1, ×2, ×3 y «hasta el próximo aviso».
8. **FPS:** A y B con p95 ≤ 33,3 ms con las 28 personas animadas.

### U3 · «El común se juega» (U3a el 16-4 y U3 el 7-5-2027) · se juega

**Qué hace el director:** juega de la primavera al otoño en El común: una asamblea, encargos, zonas, la siega y la despensa.

**Criterios:**
1. **Asamblea** completa en su ventana: catálogo de la estación, sondear (de solo lectura), proponer hasta 3, insistir con su coste escrito, resultado casa por casa con la razón; la gente se junta en la croa mientras dura.
2. **Despensa** con el semáforo por casa y la línea de lo que falta (E1).
3. **Zonas:** marcar una zona sobre el suelo, ver quién va hoy y por qué no; **encargo** a una persona que puede decir que no, con su razón.
4. **Estaciones:** la vegetación y los campos cambian en al menos 4 estados; el campo sembrado, crecido, segado y en rastrojo se ve.
5. **Guardar y cargar** desde la pausa: misma huella del núcleo tras cargar (la prueba `texto_guardar` en Unreal).
6. **Plano C** (interior con hogar, humo y Lumen) con p95 ≤ 33,3 ms; A y B siguen en verde.
7. **Una partida de prueba** de 6 meses de juego sin cuelgues ni errores de `LogGalSim`, con las mismas órdenes repetidas dos veces ⇒ misma huella (repetición, ADR 0027).

### U4 · «Una vida» (U4a el 28-5 y U4 el 18-6-2027) · se juega

**Qué hace el director:** empieza una partida en Una vida como una persona del grupo, vive una semana, habla con quien se le acerca; y en El común baja a una persona y vuelve.

**Criterios:**
1. **Cambio entre organizador e individuo** (H1.10): Tab baja a la persona en ≤ 1 s de corte (más un vuelo de 2–3 s que se puede saltar) **sin pausar la simulación**; la persona sigue sujeta a las mismas reglas.
2. Tercera persona con WASD, correr y mirar; **la rueda (Q)** con sus 7 sectores; seguir con la tarea (F) acelera hasta que pasa algo.
3. **Charlas** (M2): quien se acerca habla con subtítulo y retrato; 2–3 respuestas; la respuesta queda en el registro y cambia lo que dice el parte. Las frases son las del texto, revisadas por Iria (P1034).
4. Ninguna charla corta más de lo que pide el ritmo del texto (CH1–CH12 de `galsim_life_criteria --charla` siguen cumpliendo).
5. **Todas las personas con cara MetaHuman** y la ropa de la biblia (dos armarios: hombre y mujer adultos, niños), con LOD para que el plano B no pase de su presupuesto.
6. **FPS:** A, B y C en verde, y un plano D nuevo: tercera persona en la croa a la hora de comer (todas las personas cerca).

### U5 · «La demo bonita» (viernes 16-7-2027) · se juega entera

**Qué hace el director:** abre `Lethes.exe` con doble clic desde el inicio con la portada a sangre (0072 §10), elige modo y juega un año.

**Criterios:**
1. **Paquete** del juego (sin editor) que arranca en ≤ 60 s.
2. Menús: inicio (portada a sangre, sin la cinta de Alto do Castro), elegir modo y persona, pausa, guardar, cargar, opciones mínimas (resolución, calidad, volumen), con el estilo del mapa (0072).
3. **Un año entero** jugado sin cuelgues en 5 partidas de prueba (2 en Una vida), con la quema de febrero vista y la asamblea de las cuatro estaciones.
4. **Sonido** por estación y distancia de la cámara (0040 §5): 4 lechos de ambiente y al menos 20 fuentes sueltas.
5. **Pase de anacronismos** de Iria sobre un vídeo de 10 minutos y 20 capturas: ningún veto pendiente.
6. **Pase de QA** (Uxía como jugadora): ningún fallo crítico; los importantes, con arreglo o en la lista de la siguiente versión.
7. **FPS:** los cuatro planos en verde y un recorrido grabado de 10 minutos con p95 ≤ 33,3 ms.
8. Guía de la demo para el director (`docs/demos/unreal-v1.md`): qué hacer en 10 pasos y en qué fijarse.

---

## 4. Estrategia de arte (con lo que ha escrito Xoán; su revisión, en §4.6)

### 4.1 Regla general

**Lo genérico, de bibliotecas gratuitas; lo de la época, nuestro; nada comprado sin el visto bueno del director.** Es la regla de la biblia visual §5.1–5.2: solo CC0, CC BY con atribución, la licencia de Fab leída el día de la descarga y anotada en `docs/licencias.md`, o material propio; nada de otros juegos. Lo de pago se propone con su coste y su alternativa gratuita.

### 4.2 Pieza a pieza

| Pieza | De dónde sale | Licencia (estado) | Coste | Revisa Iria |
|---|---|---|---|---|
| Relieve fino y comarca | MDT05, MDT25 y MDT200 del IGN | CC BY 4.0 (**verificada**, en `licencias.md`) | 0 | No |
| Guía del suelo | Ortofoto PNOA del IGN y máscaras propias (pendiente, altura, río) | CC BY 4.0 (la de los renders de ADR 0013; **comprobar que está anotada** como recurso del juego, no solo de los renders) | 0 | Uso del suelo del 300 a. C. |
| Materiales de suelo (tierra, barro, hierba, roca, brezal) | Megascans en Fab; alternativa, Poly Haven o ambientCG | Megascans: según la prensa de noviembre de 2026, **gratis otra vez y para siempre**, con la licencia estándar de Fab, que permite cualquier motor (**por verificar** en fab.com desde el PC: desde la nube no abre). Poly Haven y ambientCG: CC0 (**conocida; anotarla** al bajar el primer recurso) | 0 | La roca: granitoide del Grupo de Lage (no mármol ni basalto) |
| Vegetación | Megascans y Megaplants (Unreal 5.7 en adelante) **solo por especie** de la biblia §3.1; lo que falte, propio en Blender (como en los renders) | Megascans: ver arriba. Megaplants: **por verificar** licencia y especies | 0 | **Sí, cada especie** (una planta «parecida» de otro continente es un anacronismo) |
| Cabañas del año 1, abrigos, cercados, leñera, montón | **Propias**: la escena procedural de Blender de los renders (`tools/render/`), exportada a FBX o glTF con sus 4 estados de obra | Propia | 0 | **Sí** (postes, barro, brezo o paja de escanda o cebada, nunca centeno; sin piedra labrada) |
| Texturas de paja, barro, madera | Megascans o Poly Haven; o propias | Ver arriba | 0 | El color de la paja nueva y vieja |
| Personas: cara, cuerpo y pelo | **MetaHuman** (dentro de Unreal desde la 5.6) | Según la prensa (junio de 2025) y la página de MetaHuman, desde la 5.6 se rige por el **EULA de Unreal**: gratis por debajo de 1 M$ de ingresos y usable en cualquier motor (**por verificar** en el texto del EULA: `metahuman.com` pide sesión y `unrealengine.com` no abre desde la nube) | 0 | **Sí:** caras del Noroeste (0014 §4), pelo largo en todos, sin tatuajes ni pintura |
| Ropa | **Propia** en Blender con simulación de tela, según las 11 fichas de la biblia §2.5 | Propia | 0; o **Marvelous Designer** (unos 40–50 € al mes, **por verificar**), 1–2 meses | **Sí:** lana basta, colores apagados, sayo y túnica corta, vestido largo y manto; sin lino blanco ni pantalones |
| Locomoción (andar, correr, girar, estar) | **Game Animation Sample** de Epic (motion matching, esqueleto compatible con MetaHuman) | Contenido de Epic para proyectos de Unreal (**por verificar** el texto) | 0 | No |
| Gestos de la época (moler, hilar, segar, cavar, acarrear, poner postes, amasar barro…) | **Propios**: a mano en Blender con referencias, o grabados en vídeo y pasados por una herramienta de captura con cámara (Rokoko Vision, Move One, Cascadeur; **todas por verificar** licencia y si piden cuenta) | Propia | 0; o **packs de Fab** de «campesino medieval» adaptados (unos 20–80 € cada uno, **por verificar**) | **Sí, cada gesto** (moler de rodillas en el molino de vaivén; siega con hoz, no guadaña) |
| Animales | **Propios** (vaca, oveja, cerdo, cabra ya modelados en Blender, `animales-300ac.jpg`) con 4–6 animaciones; o un pack de Fab escalado y retocado (**por verificar**; 30–60 €) | Propia o Fab | 0–60 € | **Sí:** tamaños de la biblia (vacas de 1,08 m, ovejas de 50 cm de colores mezclados, cerdos con aire de jabalí); sin cencerros |
| Objetos (molino, telar, vasijas, hoz, hacha, cestos, pieles) | **Propios** en Blender (biblia §5.3, ya empezados) | Propia | 0 | **Sí** (cerámica a mano y oscura; hierro poco y cuidado) |
| Fuego, humo, lluvia | Niagara y niebla volumétrica de Unreal | Incluido | 0 | El humo por la paja, no por chimenea |
| Cielo y clima | SkyAtmosphere y nubes volumétricas de Unreal, gobernados por el tiempo del núcleo | Incluido; alternativa de pago, Ultra Dynamic Sky (**por verificar**, unos 30–100 €) | 0 | No |
| Interfaz | **Propia**: los motivos y papeles de la maqueta v11 (`motivos.py`, SVG procedural) como texturas | Propia | 0 | **Sí** (ya revisados; licencia de piedra y oro, 0072 §9) |
| Sonido | Uxía: grabaciones CC0 y CC BY de Freesound y propias | Leídas una a una (`docs/audio/fuentes.md`); falta la cuenta de Freesound del director (§6 de `tareas-pc.md`) | 0 | Sí (lo hace ya con Uxía) |
| Piedra real del cerro (deseable) | Fotogrametría propia en Castrolandín (200–400 fotos con el móvil; biblia §5.4) | Propia | 0 (un viaje a Cuntis) | No |

### 4.3 Qué habría que comprar (nada es imprescindible)

| Compra | Para qué | Coste aproximado | Alternativa gratis | Cuánto ahorra (mi estimación) |
|---|---|---|---|---|
| **16 GB más de memoria** para el PC (32 GB en total) | El editor con MetaHuman, la vegetación y la compilación a la vez no caben bien en 16 GB: cada cuelgue o compilación lenta es una sesión perdida | 50–100 € (**por verificar**: la memoria ha subido mucho en 2026) | Trabajar con menos cosas abiertas y escenas por partes | 1–2 semanas, y menos sustos |
| SSD de 1 TB en vez de 500 GB | Unreal 5.9 (≈ 37 GB), su caché (20–50 GB), Megascans y MetaHuman (50–150 GB) y los paquetes de prueba | 20–40 € más que el de 500 GB (**por verificar**) | 500 GB alcanzan para la demo si se limpia la caché | Nada en la demo; evita quedarse sin sitio después |
| Packs de animación de Fab (2–3) | Gestos de trabajo y de estar que retocamos a la época | 50–150 € | Hacerlos a mano en Blender o con vídeo | 2–3 semanas |
| Marvelous Designer (1–2 meses) | Ropa de lana con caída realista | 40–100 € | Tela simulada en Blender | 1 semana |
| Ultra Dynamic Sky | Cielo, lluvia y estaciones listos | 30–100 € | Lo de Unreal, configurado por nosotros | Unos días |

**Mi recomendación (pregunta 41):** **un presupuesto único de hasta 300 €**, gastado solo en lo que el estudio justifique pieza a pieza con su alternativa, empezando por la memoria y las animaciones. Con 0 € la demo sale igual de bonita, pero unas 3–4 semanas más tarde, casi todo en gestos y ropa.

### 4.4 Qué hacemos nosotros (y dónde)

- **En la nube (Xoán, Blender):** cabañas en 4 estados, abrigos, cercados, leñera, objetos, animales, ropa según las fichas, máscaras de vegetación desde el MDT, láminas de estación para fijar colores antes de Unreal, y las texturas de la interfaz. Todo exportado a FBX o glTF con un script que lo deja listo para importar en el PC.
- **En el PC (Antía y Xoán por turnos):** importar por script (como `primera_nivel.py`), MetaHuman, Megascans, PCG de la vegetación, Lumen, materiales, animaciones y medir los FPS.
- **Gestos:** se graban en vídeo de referencia (puede hacerlo cualquiera en casa: moler de rodillas, segar, acarrear un haz) y se pasan a animación. Es lo más lento y lo único que el director o alguien cercano puede adelantar con su móvil (§6.6).

### 4.5 Lo que revisa Iria, por hito

| Hito | Qué revisa |
|---|---|
| U1 | Especies y su reparto; cabañas del año 1 y su obra; uso del suelo; Alto do Castro en el 300 a. C. (qué silueta tenía: **pregunta para Iria**) |
| U2 | Gestos de trabajo; caras y estaturas; la ropa provisional (que no se cuele nada de la lista §6) |
| U3 | Campos y estaciones; ganado; la asamblea en la croa (quién va, dónde se ponen) |
| U4 | Ropa definitiva por persona; las charlas en pantalla (mismas frases revisadas) |
| U5 | Pase completo de anacronismos y el pie de cada captura («reconstrucción»); códice de la demo |

### 4.6 Revisión de Xoán (19-12-2026)

**Veredicto:** la regla de §4.1 (lo genérico de biblioteca, lo de la época nuestro) es la buena y la firmo. El reparto de §4.2 me vale con los cambios de abajo. El calendario es alcanzable en U3–U5; **U1 y U2 están apretados en el arte de personas** y los recorto sin mover las fechas.

**Lo que el plan no cuenta y cuesta semanas:**
1. **Los renders de Blender no son recursos de juego.** Las cabañas, el brezo, la vegetación y los animales de `tools/render/` usan sombreadores procedurales de Cycles, miles de instancias y pelo en curvas: nada de eso pasa a Unreal tal cual. Cada pieza hay que **rehacerla para juego**: malla con LOD (o Nanite), materiales con texturas de biblioteca o horneadas, colisión. Cuento 1–2 días por cabaña tipo (no por cabaña: las 13 salen de 2–3 tipos) y 2–3 días por animal con su esqueleto.
2. **La vuelta de revisión pasa por el PC.** Desde la nube veo Blender, no Unreal: cada recurso necesita importar, mirar con Lumen y corregir. Pido a Antía que el script de importación (como `primera_nivel.py`) saque **capturas automáticas** de cada recurso en tres luces (mañana, mediodía nublado, interior) y las suba, para revisarlas desde la nube sin gastar horas del PC.
3. **El pelo largo de todos** (Estrabón; biblia §2) con MetaHuman: el pelo de hebras (*groom*) ×30 no cabe en 8 GB de vídeo. Propongo **pelo de tarjetas** en todos menos la persona llevada en Una vida.
4. **La ropa sobre MetaHuman:** cada prenda se modela, se ajusta al cuerpo y se pesa al esqueleto (2–3 días cada una las primeras, menos después). Tela simulada en tiempo real (*Chaos Cloth*) **solo en mantos y faldas largas, y solo cerca de la cámara**.

**Cambios en los hitos (sin mover fechas):**
- **U1:** personas con el maniquí de Epic (Manny y Quinn) con andar y estar, en vez de las figuras de Blender: rigar las nuestras para tirarlas en U2 no compensa. Cabañas en sus 4 estados, pero con materiales de biblioteca (barro, madera, brezo) y no los procedurales. Vegetación: 8 especies, valiendo modelos propios simplificados donde Megascans no tenga la especie atlántica (tojo y xesta son los dudosos; robles, brezo y helecho es probable que sí estén, **por comprobar especie a especie**).
- **U2:** **6 gestos propios + el genérico de «trabajar»** (moler, acarrear, cavar, segar, cortar leña, sentarse junto al fuego); los 12 de DU4, en U3. Animales con 2 animaciones (pastar, andar); las 4–6, en U3.
- **U4:** dos armarios (hombre y mujer adultos) y uno de niños con 2 prendas cada uno; las 11 fichas completas, después de la demo.

**Licencias (lo que he podido comprobar el 19-12):** el resumen oficial de la **licencia estándar de Fab** (fab.com/eula, leído desde la nube) permite uso comercial, modificar, distribuir el juego con los recursos dentro y **usarlos con cualquier herramienta, no solo Unreal**; prohíbe revenderlos o redistribuirlos sueltos, y no obliga a citar. Falta, en el PC: que Megascans sea gratis (precio de cada pack), el EULA de Unreal para MetaHuman (unrealengine.com no abre desde la nube) y la del Game Animation Sample. **Consecuencia:** los recursos de Fab y MetaHuman **no se suben al repositorio** si es público (sería «redistribuirlos sueltos»): van fuera de git, como el relieve, con su lista exacta (nombre, id de Fab y fecha) en `licencias.md` para que otro PC los pueda bajar igual.

**Ultra Dynamic Sky:** lo quito de las compras. El tiempo lo manda el núcleo (`weather.hpp`) y lo traducimos nosotros a SkyAtmosphere y nubes volumétricas; un cielo de pago trae su propio reloj y estaciones que habría que desmontar.

### 4.7 Sonido (Uxía, 19-12-2026)

**Veredicto:** el criterio de U5 (4 lechos por estación, ≥ 20 fuentes, alcance por distancia de cámara) es realista; lo que no lo es, es dejar todo el sonido para U5. Ya hay tres lechos mezclados (otoño, invierno, verano en `docs/audio/`) y 23 fuentes con licencia leída (`docs/audio/fuentes.md`); falta la primavera y la integración en Unreal.

1. **Repartirlo por hitos** (poco trabajo del PC cada vez, casi todo por script de Python del editor: importar, clases, atenuación):
   - **U1:** un lecho por estado del tiempo (calma, lluvia, viento) que siga el tiempo del núcleo, sin posición. El vuelo del director ya no es mudo, y es lo que más ambienta por menos.
   - **U2:** las fuentes con sitio (hacha, cantería, ganado, río, hogar) atadas al gesto de la agenda, con la atenuación de `sonido.md` §14.6 y el oyente entre cámara y foco. Pasos solo en tierra y hierba.
   - **U3:** el cuerno de la asamblea (P251, pendiente del visto bueno de Iria), la quema (`sonido.md` §16) y las mezclas `Pausa` e `Interior`.
   - **U4:** el oyente en la cabeza en tercera persona y la franja de cerca (§14); las charlas, con subtítulo y **sin voz grabada** (0020: las voces se deciden en el pulido).
   - **U5:** el lecho de primavera, las cuatro estaciones con su fundido, la mezcla final y medir voces (≤ 48, §7.2) y memoria (≤ 150 MB de audio cargado, provisional hasta que Antía fije el presupuesto).
2. **Originales de Freesound** (`tareas-pc.md` §6): con la cuenta gratuita del director, antes de U2; sin ella, la demo suena con las vistas previas (128 kb/s), que valen para enseñar pero no para el juego final.
3. **Lo que no existe con licencia libre:** molino de vaivén, lluvia sobre paja y murmullo de pueblo sin palabras. Hasta grabarlos (se propondrá al director en el pulido), van con marcador sintético señalado en `fuentes.md`, como permite 0040 §5. Si el director no quiere marcadores en la demo, el molino sale del criterio de U5.
4. **Velocidades (P1036):** a ×2–×3 el sonido no se acelera; se espacian golpes y pasos (como mucho los de ×1 por minuto real) y el lecho sigue igual. En pausa, el mundo baja y se filtra sin cortarse (P254).
5. **Nada que comprar para sonido** (pregunta 41): 0 € de los 300.
6. **Iria revisa** en cada hito lo que suena con la biblia §6 y la lista de lo que nunca suena (`sonido.md` §1: sin gallinas, campanas ni cencerros; aves del robledal), igual que las capturas.

### 4.8 El arte tras 0095: Megascans, MetaHuman y la lista de la demo (Xoán, 27-12-2026)

Con la decisión [0095](../decisiones/0095-unreal-escena-entera-megascans-metahuman-y-mas-arte.md) (61 a y 62 a):
- **[`../arte/demo-arte.md`](../arte/demo-arte.md)**, la lista de arte de la demo con prioridades (§1) y el plan de MetaHuman para los castreños (§2).
  - Lo primero, en este orden: el suelo con materiales de Megascans, las plantas por especie y las cabañas con texturas.
  - Los puntos 1–10 cuestan unos 9,5 días en la nube y 14 sesiones de PC.
  - Hay 36 MetaHumans y ninguna prenda ni peinado de serie.
- **[`../arte/fab-fichas.md`](../arte/fab-fichas.md)**, las 54 fichas de Fab con su porqué.
  - Las Megaplants son solo Nanite y sin LOD, y el PVE no abrió lo de 5.7 en 5.8: en el portátil van el aliso y el avellano clásicos, con LOD.
  - Los pasos del director y de la sesión del portátil, en `../tareas-pc.md` §10.
- Lo que cambia de §4.2:
  - la vegetación ya tiene especie por ficha;
  - la ropa sigue siendo propia, y se adelanta una ropa provisional sobre el maniquí a U2a;
  - el pelo largo, con 6–8 peinados propios.

---

## 5. Interfaz y trabajo técnico

### 5.1 Ampliar la interfaz C (estimación de Roi; la de Antía y sus respuestas, en §13)

Hoy Unreal lee de cada persona su nombre, sexo, edad, casa, dónde duerme y su actividad, lugar y obra por franja, y de cada obra su estado (ADR 0045). Para la demo falta, en cinco bloques:

| Bloque | Qué lee Unreal | Del núcleo | Hito |
|---|---|---|---|
| 1. El mundo del día | Tiempo del día (lluvia, viento, temperatura), estación, hora; estado de cada campo; trozos del monte y su etapa; sendas; leñera, montón y bellota por casa; rebaño por casa y dónde pasta | `weather.hpp`, `MountainSystem`, `ZonesSystem`, `FoodSystem::herd_view` | U1–U2 |
| 2. Las personas | Necesidades en palabras (cansancio, hambre, frío, mojada, en cama), heridas, quién cuida a cada niño, oficios | `NeedsSystem`, `AgendaSystem::minder_of`, `SkillsSystem` | U2 |
| 3. Los textos | Las frases del parte, los avisos con su causa, las fichas y los paneles **tal como los escribe el texto** (puente de textos, P1034) | `galsim_text` | U2 |
| 4. El común | Asamblea (catálogo, sondeo, votación, razones), despensa con su semáforo, zonas y encargos con sus «no», prestigio y rango; enviar sus órdenes | `AssemblySystem`, `larder`, `ZonesSystem`, `PrestigeSystem`, `submit_order` (ya existe) | U3 |
| 5. Una vida | Quién se acerca y qué dice, las respuestas posibles, el día vivido por delante en una copia (ADR 0050), órdenes 600–607 | `LifeSystem`, `TextGame` | U4 |

**La clave técnica que propongo a Antía (P1034):** que el hilo de Unreal no lleve un `galsim_world` suelto, sino **lo mismo que lleva `galsim_texto`** (el `TextGame`: la copia del día de Una vida, las órdenes, los textos revisados por Iria, guardar y cargar), con una interfaz C encima. Así Unreal no repite ninguna regla, cada frase ya revisada sale igual en las dos versiones y las pruebas del texto valen para Unreal. Si Antía ve que el `TextGame` no se presta (por cómo escribe en la consola), la alternativa es sacar de él una capa común sin consola. **Es su decisión técnica.**

### 5.2 Lo demás del trabajo técnico (estimación de Roi en semanas de una persona; la de Antía, en §13: unas 25)

| Trabajo | Qué es | Semanas (mi estimación) | Hito |
|---|---|---|---|
| Interfaz C, bloques 1–5 | §5.1, con pruebas en la nube como `c_frontend_sequence` | 2–3 | U1–U4 |
| Lugares sobre el terreno | Tabla de datos con un punto o un área sobre el relieve real para cada lugar de la agenda (casa, croa, campos, pasto, bosque, río, fuera) y cada sitio de las zonas, más los caminos; la hacen Xoán y Roi con Iria y la lee Unreal (P1035) | 0,5 | U1 |
| Personas que andan | Navegación sobre la malla del relieve, caminos que salen del tránsito, llegar a tiempo; aceleración a ×2–×3 (P1036) | 1,5–2 | U2 |
| Gestos | Tabla de actividad → gesto (datos), máquina de estados, objetos en la mano | 1–1,5 (más el arte) | U2–U4 |
| Cámara del gestor y selección | §5.3; rayos de selección; seguir con la cámara | 1 | U1–U2 |
| Interfaz del gestor | Barra, avisos, fichas, paneles de asamblea, despensa, zonas y encargos, con el estilo de 0051 y 0072 | 3 | U2–U3 |
| Estaciones y tiempo | Parámetros de los materiales de vegetación y campos según el mes y el tiempo del día; lluvia, charcos, niebla | 1 (con Xoán) | U1–U3 |
| Una vida | Personaje en tercera persona, rueda, charlas en pantalla, cambio de vista sin pausar | 2–3 | U4 |
| Menús, guardar y cargar, paquete | Inicio, pausa, opciones, partidas guardadas, empaquetar | 1–1,5 | U3–U5 |
| Medidas y arreglos de rendimiento | LOD de MetaHuman, vegetación lejana, Lumen en interiores | 1 | todos |
| **Total** | | **14–18 semanas de programación** | |

**Lectura:** con Antía casi a tiempo completo en Unreal y Xoán en paralelo con el arte, encaja en las 15 semanas del plan; si Antía reparte su tiempo con el núcleo, se va a mayo o junio (pregunta 43).

### 5.3 Controles, cámara y selección (P1032, P1033)

- **Cámara del gestor:** WASD y flechas para moverse, rueda para acercar, Q/E para girar, botón central para orbitar, Mayús rápida; **altura de 5 a 400 m** sobre el suelo y cabeceo de −8° a −70°; **empieza con −10°** para que el horizonte entre en el primer plano (idea de Xoán, `comarca-inicio.jpg`). No atraviesa el suelo ni sale del recorte de 2 × 2 km.
- **Selección:** clic izquierdo, ficha; doble clic en una persona, llevarla; clic derecho, menú corto (llevar, ficha, seguir con la cámara, ¿qué se sabe?); **no hay clic derecho para mandar** (`menus.md` §4.2).
- **Atajos:** los de `menus.md` §12 (C castro, J asamblea, N zonas, R crónica, Tab llevar, Espacio pausa, 1–4 velocidades, F5/F9).
- **Una vida:** WASD, Mayús, E hablar o usar, Q la rueda, F seguir con la tarea, Tab subir (en El común), V primera persona (deseable).

### 5.4 Pantallas: cuáles pasan a la demo (P1037)

| Pantalla (`menus.md`) | Demo | Cómo |
|---|---|---|
| S0 arranque, S1 inicio | **Sí** | Portada a sangre con el menú en papel a la izquierda (0072 §10), sin la cinta de Alto do Castro; solo Nueva partida, Continuar, Cargar, Opciones, Salir |
| S2–S3 campañas, S20 tutorial | No | La campaña está aparcada (0040 §3); en su lugar, ayudas de una línea la primera vez que se abre cada panel |
| S4 ajustes | **Mínima** | Modo (El común o Una vida) y semilla; época, lugar y dificultad fijos (300 a. C., Castrolandín) |
| S5 ¿quién eres tú? | **Sí** (Una vida) | Lista del grupo con retrato y una línea |
| S6 personalizar | No | Fuera de la demo |
| S7 estampa de carga | **Sí** | Una lámina de los renders de Xoán y 3–5 líneas |
| S8 gestor | **Sí** | Barra, avisos, ficha, botones Castro (Casas, Despensa, Gente, Ganado), Asamblea, Zonas, Monte (dentro de Zonas), Crónica (deseable), Mapa (deseable, la lámina ilustrada), Llevar |
| S9 persona | **Sí** (ligera) | Nombre al mirar, línea de la franja, rueda, subtítulos de las charlas |
| S10 pausa | **Sí** | Con el estilo del mapa (0072) |
| S11–S12 guardar y cargar | **Sí** | Lista de partidas con fecha de juego y lámina |
| S13 opciones | **Mínima** | Resolución, calidad, volumen, densidad de la interfaz |
| S14 códice | Deseable | 5–10 entradas de lo que se ve en la demo (cabaña del año 1, quema, asamblea, ganado) |
| S15–S17 historia y finales | No | Sin campaña |
| S18 ¿con quién sigues? | Deseable | Solo si muere tu persona en Una vida (raro en un año) |
| S19 confirmar salida | **Sí** | |
| «Tú» (I), vista por capas (Z), mapa de la persona | Deseable | «Tú» sin inventario; Z con «sin techos» |

**Estilo:** «cine limpio» para jugar (0051) y papel con el encuadre del mapa para menús, pausa, fichas largas y Una vida (0072). Las maquetas aprobadas (v11) son la referencia; Xoán pasa sus piezas (motivos, papeles, iconos) a texturas para la interfaz de Unreal.

---

## 6. Qué acelera el trabajo

Sin créditos de pago (0065): **lo que manda es el uso semanal del estudio y las horas del PC conectado**. Lo que hay en la nube (diseño, núcleo, arte en Blender, sonido, revisión histórica) no necesita el PC; lo de Unreal, sí.

| # | Qué | Efecto (mi estimación, sin medir) | Quién |
|---|---|---|---|
| 6.1 | **Horas con el PC conectado** (encendido, Remote Control abierto) | Es el cuello de botella de Unreal. Con ≥ 25 h por semana (noches incluidas) el plan aguanta; con solo los fines de semana, **+4 a +6 semanas** (mayo) | Director |
| 6.2 | **Permisos** (archivo de §3.8 de `tareas-pc.md`) | Sin él, cada orden en el PC espera a que alguien la apruebe: de noche no se avanza. Con él, el estudio trabaja de noche. **De 1 a 3 semanas** sobre el total | Director (2 minutos) |
| 6.3 | **16 GB más de memoria** | Menos cuelgues y esperas con MetaHuman y la vegetación. **1–2 semanas**. Propongo medirlo en U1: si el editor pasa de 14 GB, se compra | Director |
| 6.4 | SSD de 500 GB | Evita quedarse sin disco (hoy hay unos 110–180 GB libres) y deja instalar Megascans y MetaHuman sin borrar nada. **No acelera, desbloquea**; de 1 TB si cuesta poco más | Director (ya lo va a comprar) |
| 6.5 | **Presupuesto de arte** (hasta 300 €) | **3–4 semanas** menos, sobre todo en gestos y ropa (§4.3) | Director |
| 6.6 | **Vídeos de gestos** con el móvil (moler de rodillas, segar con hoz, acarrear un haz, amasar barro; 10–20 s cada uno, con ropa holgada) | Referencia real para animar; **1 semana**. Opcional | Director o alguien cercano |
| 6.7 | **Paralelizar:** Antía en el PC (Unreal) y Xoán en la nube (Blender) a la vez; Uxía e Iria en tandas cortas | Es lo que ya supone el plan. Más de dos departamentos a la vez gasta el uso semanal más deprisa y no hay dos sesiones a la vez en el PC | Breogán |
| 6.8 | **El núcleo, solo lo que pida la demo** (pregunta 43) | Antía casi entera en Unreal: **sin esto, la demo se va a mayo o junio** | Director |

---

## 7. Interacción con otros sistemas y departamentos

### 7.1 Con el núcleo

La demo **no cambia ninguna regla**: Unreal solo lee y envía órdenes (ADR 0022, 0045). Lo que la demo pide al núcleo en estos meses: la interfaz C (§5.1), la E2 de la despensa si se quiere la leche y la carne contadas (deseable), y los arreglos que salgan de jugar (QA). M2b, la 4b de los conflictos y el comercio esperan si la pregunta 43 va con la ★.

### 7.2 Con el tiempo continuo (pregunta 6)

El texto para por estaciones; en Unreal el tiempo corre. Lo diseñado (`menus.md` §4.2–4.4): **el tiempo corre**, la asamblea y los dilemas llegan como avisos que paran solo si son graves o si el jugador quiere, y la asamblea de cada estación para. Es la pregunta 6 de `pendientes.md`, que dejamos para después de la demo en texto; como el director juega en Unreal, se le hace ahora.

### 7.3 Con la velocidad

A ×3 un día dura 3 segundos: nadie puede andar de casa al campo en ese tiempo sin parecer un dibujo acelerado. **P1036:** a ×1 se ve todo andando; a ×2 y ×3 la gente que va lejos se funde por el camino (aparece en su lugar con un fundido corto) y la que trabaja hace su gesto a velocidad normal; en «hasta el próximo aviso» solo se mueve el sol. Sin medir: se mide en U2 que nadie «patine».

**Nota de Roi (22-12-2026, tras la capa U1–U2 de Antía; P1318–P1323).**
- **Ningún reloj jugable deja andar de verdad.** A ×1 el reloj va unas 900 veces más deprisa que la vida (15 minutos de juego por segundo): el camino de 5 minutos al agra son unos 400 m, unos 5 minutos de andar en pantalla. Para que se fuera andando a la braña haría falta un día de horas. *Manor Lords* y *Age of Empires* hacen lo mismo que nosotros: la gente anda a paso de persona y el reloj va aparte (en *Manor Lords* cada estación dura unos 10–30 minutos a ×1).
- **Decisión (P1318):** ×1 pasa a **2 minutos por día** (12 h el año), con una **noche de 15 s** y las franjas repartidas por sus horas (mañana y tarde de 38–44 s). Con eso cabe andar dentro de la croa y se ve el gesto la mitad de la franja; con 20 s, no. **×2 = 15 s y ×3 = 3 s no cambian**, así que el año de la demo sigue en unos 18 minutos a ×3 y no hace falta preguntar al director (sin pregunta 51).
- **El corte se acepta (P1319, P1320),** y se ve mejor así: se ve salir (hasta 15 s) y llegar (los últimos 10 s, entrando por el camino). El tramo del medio se corta fuera de cámara y, con la cámara lejos, se funde. Cerca de la cámara nunca: si va tarde, llega tarde. A quien sigues, si el viaje no cabe, se le hace un corte de montaje.
- **Por qué no basta «solo fuera de cámara»:** con la cámara del gestor sobre el castro, casi todo el mundo está «en cámara», y quien va a la ladera del sol (unos 100 m, 77 s) andaría la franja entera.
- **Se mide con DU3a–DU3c** (§8, P1321): sin medir.

### 7.4 Preguntas para Antía (en el tablón)

1. ¿Te parece bien que el hilo de Unreal lleve el `TextGame` (o una capa común sin consola) en vez de un `galsim_world` suelto (§5.1)?
2. Tu estimación de la tabla §5.2, por filas: ¿dónde me quedo corto?
3. ¿La interfaz C se amplía con funciones de lectura por sistema (como hasta ahora) o con una foto del día en una sola estructura?
4. ¿Navegación con NavMesh sobre la malla del relieve, o caminos propios entre los lugares (P1035)?
5. ¿Qué necesitas del PC por semana para el plan (horas, y si de noche sirve)?

---

## 8. Métricas para comprobarlo

| Código | Qué se mide | Objetivo | Cómo |
|---|---|---|---|
| DU1 | p95 del fotograma en los planos A–D | ≤ 33,3 ms | `CsvProfile Frames=1800` por plano |
| DU2 | Memoria de vídeo y RAM del juego | ≤ 7 GB y ≤ 12 GB | `stat memory`, administrador de tareas |
| DU3 | Personas en su lugar a tiempo (×1; P1321) | DU3a ≥ 95 % en su sitio a mitad de la franja; DU3b 0 apariciones o desapariciones secas a la vista a < 120 m de la cámara; DU3c nadie a más de 1,7 m/s en pantalla | Registro de la capa frente a `galsim_world_agenda` |
| DU4 | Actividades con gesto propio | ≥ 12 en U2; todas las de la demo en U5 (o «trabajar») | Tabla de gestos frente a `actividades.json` |
| DU5 | Cambio de vista | ≤ 1 s sin pausar (más el vuelo saltable) | Cronómetro en el registro |
| DU6 | Repetición | Mismas órdenes ⇒ misma huella | Prueba de repetición en Unreal (ADR 0027) |
| DU7 | Guardar y cargar | Misma huella tras cargar | Como `texto_guardar` |
| DU8 | Estabilidad | 5 años de juego sin cuelgues ni errores de `LogGalSim` | Partida automática a ×3 de noche |
| DU9 | Ritmo de Una vida | CH1–CH12 y CT7–CT24 cumplen igual que en el texto | `galsim_life_criteria --charla` (no cambia: es el núcleo) |
| DU10 | Anacronismos | 0 vetos de Iria en U5 | Biblia §6 sobre capturas y vídeo |
| DU11 | Primer minuto (propuesta) | El director, sin ayuda, abre una ficha, deja correr el tiempo y baja a una persona en ≤ 3 minutos | Prueba con Uxía como jugadora y luego con el director |
| DU12 | «¿Por qué?» a un clic (§16.6; P1517) | DU12a el director encuentra la causa de ≥ 4 de 5 cosas raras sin preguntar en 5 minutos; DU12b el 100 % de los «¿por qué?» son frases del texto; DU12c toda cifra subrayada da una línea | Partida preparada por Uxía; `texto_porque`; registro de la capa |
| DU13 | Muertes y nacimientos con presencia (§17.5) | DU13a 0 desapariciones a la vista al morir; DU13b ≥ 90 % de la reunión ante la puerta a mitad de la velada; DU13c nadie de la casa en duelo con gesto de trabajo salvo tareas fijas; DU13d 100 % frases del texto; DU13e el director señala la casa en duelo sin abrir su ficha | Registro de la capa frente a la foto; partida preparada por Uxía |
| DU14 | La apertura (§17.2, §17.5) | DU14a ≤ 60 s hasta la tarjeta (≤ 45 s en Una vida); DU14b saltar ≤ 1 s; DU14c acaba en el plano A sin salto; DU14d gente y ganado = foto del día 0; DU14e p95 ≤ 33,3 ms en el plano E (la senda) | Cronómetro y registro; `CsvProfile` en el plano E |

---

## 9. Riesgos

1. **Las personas.** MetaHuman con 28–35 personas, ropa propia y 8 GB de vídeo puede no caber en el plano B. Mitigación: LOD agresivo en la vista del gestor, figuras simplificadas lejos, medir en U2 con 6 caras antes de hacer 30.
2. **Los gestos de la época** no existen en ninguna biblioteca. Mitigación: genérico de «trabajar» para lo que falte, vídeos de referencia (§6.6), packs adaptados si hay presupuesto.
3. **Licencias sin leer** (Megascans, Megaplants, MetaHuman, Game Animation Sample, herramientas de captura). Mitigación: nada se descarga sin leer el texto en el PC y anotarlo en `licencias.md` (biblia §5.2); si una falla, hay alternativa propia o CC0 en cada fila de §4.2.
4. **El PC es del hermano** y no siempre está: el calendario depende de §6.1. Mitigación: el arte y la interfaz C avanzan en la nube; el PC se usa para integrar y medir.
5. **El uso semanal sin créditos de pago.** Si se agota, se para (0065). Mitigación: dos departamentos a la vez como mucho, encargos acotados.
6. **Una vida en primera persona** tienta a crecer (coger objetos, inventario, tratos). Mitigación: la versión ligera de §2.4 y todo lo demás como deseable.
7. **Unreal y el núcleo divergen** si Unreal reescribe reglas para «verse bien». Mitigación: P1034 (los textos y las reglas salen del núcleo y del texto; Unreal solo dibuja).
8. **Lumen en interiores** puede pasar del presupuesto. Mitigación: plano C medido desde U3; si no cabe, la luz del interior con un truco local (luces falsas de rebote).
9. **Navegación sobre la malla del relieve** (no es Landscape): puede dar huecos. Mitigación: caminos propios entre lugares como plan B (§7.4, pregunta 4).
10. **Expectativa:** «bonita» para el director es *Kingdom Come* (0014). La demo de abril será bonita en paisaje y luz; las personas estarán por debajo de *KCD II* de cerca. Se le dice así en cada hito, con capturas.

---

## 10. Preguntas para el director (en `pendientes.md`)

Ronda 6, 40–43 (la 6 es la que dejamos para después de la demo en texto: como vas a jugar en Unreal, toca ahora).

- **6. ¿El tiempo corre o se para por estaciones?** ★ a) corre con pausa y velocidades; la asamblea y lo grave paran.
- **40. ¿Qué abarca la primera demo?** ★ a) un año en El común con «bajar a una persona» y Una vida ligera, en tercera persona.
- **41. ¿Presupuesto de arte?** ★ b) hasta 300 €, pieza a pieza y justificada.
- **42. ¿Cuántas horas puede estar el PC conectado, y la memoria?** ★ a) noches y fines de semana enchufado, y 16 GB más si en U1 se ve que hace falta.
- **43. ¿Qué hace el núcleo mientras tanto?** ★ a) solo lo que pida la demo.

---

## 11. Provisionales de detalle (P1028–P1040, P1045)

| P | Qué | Dónde se ve |
|---|---|---|
| P1028 | La demo empieza el día de la fundación (300 a. C., primavera) y su pulido se garantiza un año; se puede seguir jugando después | Toda la demo |
| P1029 | Una vida ligera: tercera persona, rueda, charlas; sin objetos, inventario ni tratos | §2.4 |
| P1030 | El castro del año 1 sin casas de piedra (biblia §4.2); la piedra, en el montón, el zócalo y los petroglifos | §2.5 |
| P1031 | Reglas de medida: 1080p alta, p95 ≤ 33,3 ms en planos fijos A–D, 1 800 fotogramas, VRAM ≤ 7 GB, arranque ≤ 60 s | §3 |
| P1032 | Cámara del gestor: 5–400 m, cabeceo −8° a −70°, empieza en −10°, dentro del recorte | §5.3 |
| P1033 | Selección y atajos de `menus.md` §4.2 y §12, con N para Zonas y el monte dentro de Zonas | §5.3 |
| P1034 | Unreal no repite reglas ni frases: textos y lógica salen del núcleo y del texto (puente de textos; propuesta técnica para Antía) | §5.1 |
| P1035 | Lugares de la agenda y sitios de las zonas como datos sobre el relieve real (punto o área y caminos), revisados por Iria | §5.2 |
| P1036 | A ×2–×3 la gente que va lejos se funde por el camino; el gesto, a velocidad normal; en «hasta el próximo aviso» solo se mueve el sol | §7.3 |
| P1037 | Pantallas de la demo: las de §5.4; sin campaña ni tutorial, con ayudas de una línea la primera vez | §5.4 |
| P1038 | Estaciones en 4 estados de vegetación y campos en la demo; los 12 meses, deseable | §2.5 |
| P1039 | Sonido en la demo: 4 lechos por estación y ≥ 20 fuentes, con alcance por distancia de cámara (Uxía) | U5 |
| P1040 | Cada hito se entrega con una guía corta para el director (qué hacer, en qué fijarse) y un vídeo de 1–2 minutos | §3 |
| P1045 | Calendario de nueve paradas (U1a–U5) con una Antía dedicada como referencia: U5 hacia el 16-7-2027; a medias, hacia el 17-12-2027 con algo que enseñar cada 4 semanas como mucho | §3 |

---

## 12. Revisión de Iria (historia), 19-12-2026

**Veredicto: apto con cambios.** El plan parte de lo que dice la biblia (año 1 vegetal y en obra, ganado antiguo, lista de §6) y no trae ningún anacronismo escrito. Los cambios son de **lo que el plan no dice** y que, sin cuidarlo, se colaría en U1: el relieve de hoy y el plano del castro de hoy. Lo que no se cumpla en un hito no se enseña al director sin decirlo en el pie; si llega a `main` como «Castrolandín en el 300 a. C.», lo veto.

### 12.1 Lo que está bien

- **Cabañas de postes, barro y brezo en el año 1, sin piedra (P1030):** correcto. [CONSENSO] en lo publicado: la fase más antigua conocida de Castrolandín tiene un **fondo de cabaña de materiales perecederos** y una pequeña construcción oval de piedra (Parcero-Oubiña et al. 2009: 100), aunque fechada «probablemente» en el s. II a. C. La fundación en el s. IV a. C. es [SIN VERIFICAR] (póster de 2015 y divulgación; `historia/castros/castrolandin.md` §3.2–3.3). Que el castro exista en el 300 a. C. es una **decisión del director** (0009) con su lectura alternativa en el códice; su aspecto, [RECONSTRUCCIÓN]. Las casas de piedra que se ven hoy son posteriores en cualquiera de las dos lecturas.
- **Cubierta:** brezo, xesta o junco en el año 1 y paja de escanda o cebada cuando la haya (de la primera cosecha o traída de Alto do Castro): [RECONSTRUCCIÓN] (biblia §4.1). Nunca centeno.
- **Ganado, ropa y anacronismos:** el plan remite a la biblia §2.5, §3.4 y §6, que ya están revisadas. La gaita dentro del mundo es **licencia aprobada** (0032 §2): vale, con su entrada del códice.

### 12.2 Lo que falta en el plan (riesgos de rigor)

| # | Riesgo | Por qué | Qué lo arregla | Gravedad |
|---|---|---|---|---|
| R1 | **El relieve fino es el de hoy**, con el parapeto de 5–7 m y los fosos de Castrolandín ya acabados | El MDT05 recoge las defensas tal como quedaron al final (`castrolandin.md`, parámetros: 7 m de media según Ayán coord. 2002: 51). Su fecha no se conoce [SIN VERIFICAR] y en el año 1 las defensas están **a medio hacer** (biblia §4.2). Enseñar el parapeto entero en la primavera del 300 a. C. es un anacronismo de terreno | En U1, el castro del año 1 sobre un relieve **retocado**: parapeto y fosos rebajados a una zanja abierta con su montón de tierra (lo que diga la obra del núcleo), o, si no da tiempo, el relieve de hoy con el pie «defensas de fases posteriores» | **Alta** |
| R2 | **Huellas modernas en el MDT y la ortofoto** | La ficha recoge un acceso para vehículos hasta la croa, una pista por el norte que corta el parapeto, extracción de piedra y catas (`castrolandin.md`); además carreteras, el pueblo de Cuntis, canteras y plantaciones. La ortofoto enseña el parcelario y los eucaliptos de hoy | Borrar o suavizar en el relieve fino las pistas, taludes de carretera y canteras; usar la ortofoto **solo** para la hidrografía y la forma del terreno, **nunca** para el uso del suelo (que sale de las reglas de §3.1 de la biblia y de la simulación) | Alta (en el fino); baja (en la comarca, con bruma) |
| R3 | «Las 13 cabañas **en su solar real**» (U1-4) | No se conoce ningún solar de cabaña del 300 a. C. en Castrolandín. El plano de las casas de piedra excavadas es de los ss. I a. C.–I d. C. [CONSENSO en lo publicado] y no sirve para el año 1 | Llamarlo «solar reconstruido»; que no calque el plano de las casas de piedra de hoy | Media |
| R4 | **Trece cabañas** para 28–35 personas | La biblia da 5–8 cabañas en la croa del año 1 y la ficha de Castrolandín 8 (4–10) [RECONSTRUCCIÓN]; con unas 5 personas por casa, el grupo son 6–7 casas | Si las 13 son viviendas, sobran; si incluyen abrigos, leñeras y cercados, que la ficha de cada una diga qué es. Lo cuadra Roi con el núcleo | Media |
| R5 | **Alto do Castro «al sur»** (§2.5) | Castrolandín está a unos 750 m **al noroeste** de Alto do Castro (Cobas y Parcero 2006: 81) [CONSENSO]; desde Castrolandín, Alto do Castro queda al **sur-sureste** (0,75–0,85 km) | Corregir la dirección y colocarlo con las coordenadas de la ficha | Baja |
| R6 | **Bibliotecas de «campesino medieval»** (§4.2 y §4.3) para gestos y animales | Traen guadaña, horca y pala de hierro, cubo de duelas, capucha, calzas y bueyes o cerdos de raza moderna; escalar un animal no le cambia la forma | Solo como esqueleto de movimiento, sin sus objetos ni su ropa; cada gesto y cada animal, revisado contra la biblia §3.4 y §6 | Media |
| R7 | **MetaHuman trae la cara de hoy**: cejas depiladas, dientes perfectos, cortes de pelo modernos, afeitados, maquillaje, piel limpia | La biblia pide caras del Noroeste (0014 §4), pelo largo en todos (Estrabón III 3, 7: los hombres llevan el pelo largo como las mujeres [CONSENSO sobre el texto]), piel curtida y estatura de 155 y 163 cm | Plantillas de cara y pelo revisadas por mí en U2 antes de hacer las 30; ningún «celta» de cine (pelirrojos en mayoría, trenzas vikingas, pintura) | Media |
| R8 | **Los campos del año 1** | El grupo llega en primavera: no hay escanda de invierno sembrada en Castrolandín, salvo que el núcleo la traiga de antes | El campo que se ve en julio es el que diga el núcleo (cebada, mijo, panizo, haba); nada de escanda dorada si no se sembró | Baja |
| R9 | **Arar** en la lista de gestos (U2-3) | El arado de madera con yunta es [RECONSTRUCCIÓN] para el castro (`trabajo-tiempos-y-rendimientos.md`); en el año 1, con pocos bueyes y rozas recién abiertas, lo normal es **cavar** con azada o laya | En la demo, «cavar» como gesto principal; arar solo si el núcleo da una yunta a la casa, con arado sin vertedera | Baja |
| R10 | **Temas duros a la vista** (matanza, heridas, muerte de un niño, «lo grave para el tiempo») | Reglas de `<contenido>` | La matanza, fuera de plano o con el corte antes; heridas sin exagerar; la muerte de un niño como aviso sobrio, sin plano | Media |

### 12.3 Alto do Castro en el 300 a. C. (la pregunta de Roi)

Base: `historia/castros/alto-do-castro.md`, con la memoria de 1993 leída a texto completo (Cobas y Parcero 2006; Parcero en Ayán coord. 2002).

- **[CONSENSO]** Está en su **fase 2** (ss. IV–III a. C.), la de más actividad: **todo el recinto habitado**, un espolón de 120 × 140 m a 272 m de altitud sobre el valle del Gallo, con una croa de 50 × 40 m arriba y **terrazas habitadas en la ladera oeste**.
- **[CONSENSO]** **Defensa de tierra, no muralla de piedra:** un parapeto que va de oeste a sur pasando por el norte y el este (unas tres cuartas partes del anillo), **doblado en alto y ancho a comienzos del s. IV a. C.**, con un foso nuevo, mayor y más alejado; otro foso al pie del escarpe sur. El arco suroeste lo cierran terrazas. Hacia el 300 a. C. la defensa tiene «casi exactamente» la apariencia final.
- **[CONSENSO]** Casas **circulares**; un hogar con base de piedra. **[RECONSTRUCCIÓN]** el material de las paredes (no se publica en lo leído): de lejos, conos de cubierta vegetal con humo, que es lo que se ve a 0,8 km. Más viejo y gastado que Castrolandín: paja gris, caminos marcados, sin tocones recientes.
- **[CONSENSO] en la interpretación de los excavadores** Fuera: terrazas de cultivo hacia el valle y un paisaje que se abre (roble sin bosque cerrado, más brezo y gramíneas, cultivo y pasto en el polen; Cobas y Parcero 2006: 81).
- **[RECONSTRUCCIÓN]** Unas 60–70 personas antes de la salida del grupo (Parcero 2000: 92), así que unas 35–40 después: de 7 a 10 humos.
- **Silueta para Xoán:** un espolón con un **anillo de tierra** alto y verde-pardo por el norte, conos de paja escalonados en la ladera oeste, humo, y campos en terraza debajo. Nada de muralla de piedra ni de casas de piedra. Falta comprobar en el MDT si se ve desde la croa de Castrolandín (intervisibilidad).

### 12.4 La quema de febrero

- **[CONSENSO]** El fuego para mantener el monte abierto y dar rebrote al ganado (Izco et al. 2006: 17–18) y quemas en el registro del Hierro (`paleoambiente.md` §2.3).
- **Sin fuente:** que sea **a finales de invierno** (ventana 1-II a 31-III) es una **elección del estudio** (`monte.md` §3.6), razonable por la analogía con el uso moderno del monte. El códice lo dice así, y el vídeo de U5 no la llama «la quema tradicional de febrero».
- **Cómo se ve:** fuego bajo de matorral que avanza a favor de pendiente y viento, con gente con ramas verdes o varas para guiarlo; humo blanco-gris. Nada de antorchas ni de aspecto de ritual (no hay base para un rito de la quema).

### 12.5 Especies, gestos, ropa y caras: qué miro

- **Especies (U1):** las 12 de la biblia §3.1 por nombre científico, no por parecido; los paquetes de Megaplants o Megascans traen especies de otros continentes con el mismo nombre común («oak», «heather», «gorse»): solo *Quercus robur*, *Ulex europaeus* (y *U. gallii*/*minor*), *Cytisus scoparius*, *Erica*, *Calluna*, *Pteridium*, *Alnus glutinosa*, *Corylus avellana*, *Fraxinus*, *Salix*, *Rubus*, *Sambucus*. Ni pino, ni eucalipto, ni castaño cerca del castro.
- **Gestos (U2):** moler **de rodillas** en el molino de vaivén [CONSENSO: molinos planos en Alto do Castro]; hilar con huso y fusayola, también andando; segar **con hoz** a media caña o espiga [CONSENSO: filos de hoz de hierro en Alto do Castro], nunca guadaña; acarrear a la espalda o en la cabeza, sin carretilla ni carro de radios; hacha de hierro **poca y cuidada**. La asamblea en la croa es [RECONSTRUCCIÓN] (0028): gente de pie o sentada en el suelo, sin tribuna ni gesto de orador romano.
- **Ropa (U2 provisional, U4 definitiva):** la lista §6. Ojo con Estrabón III 3, 7: los hombres van de oscuro con sayo, y la ropa de las mujeres es *anthinaí*, «florida» o de color vivo [CONSENSO sobre el texto] (`indumentaria-y-aspecto.md`): el texto **no** pide a las mujeres ropa gris; la biblia §2.2 ya lo recoge (algún paño con dibujo, nunca tartán).
- **Caras (U2):** ver R7.

### 12.6 Qué vigilo en cada hito para que pase

| Hito | Para pasar mi veto |
|---|---|
| U1 | R1, R2, R3 y R5; las especies por nombre científico; ninguna piedra labrada ni casa de piedra; el pie de cada captura con «300 a. C., reconstrucción» y qué es dato (relieve) y qué no |
| U2 | Gestos de la lista (12.5), con la hoz y el molino bien; caras y pelo (R7); ropa provisional sin nada de §6 (ni pantalones ni lino blanco ni capuchas); R4 cuadrado con el núcleo |
| U3 | Campos de su mes (R8, biblia §3.2); ganado con los tamaños y colores de §3.4 y sin cencerros; matanza sin gore (R10) |
| U4 | Ropa definitiva; las charlas en pantalla con las mismas frases revisadas (P1034) y sin palabras que delaten otra época (guía de habla) |
| U5 | Pase completo sobre el vídeo y las 20 capturas; códice de la demo con al menos: cabaña del año 1 (y las dos lecturas de la fundación), la quema (fecha sin fuente), la gaita (licencia, 0032), el castellano (licencia, 0020 §5) y Alto do Castro |

### 12.7 Huecos de la biblia para U2–U5 (Iria, 25-12-2026)

Repaso de lo que piden §3, §15 (con 0085) y §16 frente a lo que dice `docs/historia/`. Por fecha de parada (§15.2). «Lleno hoy» quiere decir escrito hoy, con su certeza; casi todo es [RECONSTRUCCIÓN], porque no hay esqueletos, retratos ni ropa castreña.

| Parada | Qué hace falta | Quién lo usa | Estado en la biblia |
|---|---|---|---|
| U2b (19-3) | Las 6 primeras caras (R7): dientes, piel, cejas, pelo y barba por edad y sexo | Xoán | **Lleno hoy:** `indumentaria-y-aspecto.md` §2.12 (tabla por edad, lo que falla en MetaHuman, la barba sin norma y sin el bigote galo de Diodoro V 28, 3) |
| U2b–U3a (19-3, 30-4) | Qué lleva en la mano cada uno de los 12 gestos y qué no | Xoán (animación y objetos), Antía (`gestos.json`) | **Lleno hoy:** `decoracion-y-objetos-personales.md` §2.8 (tabla por gesto y tres precisiones a `gestos.json`: el hacha de ojo es [SIN VERIFICAR], el lecho con el sayo encima y la laya de madera para «cavar») |
| U2b | Ropa provisional | Xoán | Ya estaba: `indumentaria-y-aspecto.md` §3 y §6 |
| U3a (30-4) | Los montones junto a la obra (mejora 1): cómo se apila la leña, la piedra y el barro | Xoán | **Hueco (bajo).** Solo dice dónde se guarda (leña contra la pared, `decoracion-y-objetos-personales.md` §2.5) y que el matorral va en haces (§2.7). Sin fuente posible; lo propongo como reconstrucción cuando Xoán tenga la primera prueba |
| U3b (28-5) | Dónde se pone una cabaña: el viento, la orientación de la puerta, el abrigo | Roi, Antía, Xoán | **Hueco a medias.** El viento, `paleoambiente.md` §1.3; la orientación de las puertas, [SIN VERIFICAR] (Carballo Arceo 1996, `tareas-pc.md` §4, punto 26). Nada del solar de una cabaña del año 1 (R3) |
| U3b | Los lindes de los campos pintados | Xoán | Ya estaba: sin lindes ni mojones antes de Roma (`territorio-del-castro.md`); cercados de varas para el ganado de noche (`ganado-rebanos-y-manejo.md`). Si se ve un seto o una cerca de varas alrededor de un campo, es [RECONSTRUCCIÓN] y lo reviso |
| U3 (25-6) | Interior del plano C, la quema, los campos de su mes | Xoán | Ya estaba: `indumentaria-y-aspecto.md` §5.2; §12.4 de aquí; R8 y `tiempo-anual-y-cosechas.md` |
| U3c (30-7) | **La luz del cercado de noche**: de qué es una antorcha sin pinos | Xoán, Uxía (el chisporroteo) | **Cerrado (25-12):** `../historia/04-hierro-castreno/decoracion-y-objetos-personales.md` §2.9. Confirmada la propuesta como [RECONSTRUCCIÓN]: lo normal, un **tizón del hogar**; en noches secas, uno o dos **manojos de brezo o tojo** en un palo; nunca tea de pino ni antorcha de cine. En el texto, «tizón» mejor que «antorcha». Con una línea para Uxía (cómo suena) y otra para Xoán (cómo se ve) |
| U3c | Lucha, huellas, ganado que corre, heridas | Xoán | Ya estaba: §15.6; `indumentaria-y-aspecto.md` §2.6 (huella del zapato); `ganado-rebanos-y-manejo.md`; `salud-medicina-y-curacion.md` §5.2 |
| U4a (17-9) | Manos y herramientas a 40 cm | Xoán | **Lleno hoy:** manos y uñas en `indumentaria-y-aspecto.md` §2.12; el hierro forjado de cerca en `decoracion-y-objetos-personales.md` §2.8 |
| U4 (22-10) | Caras de cerca (las de quien habla, la ficha «Tú») | Xoán | **Lleno hoy** (§2.12, la misma tabla) |
| U4 | Ropa de diario frente a fiesta; mojada; vendas | Xoán (capas del material de la ficha «Tú») | **Lleno hoy:** `indumentaria-y-aspecto.md` §2.13 (la fiesta no es otro traje; la lana mojada; sin capucha ni coroza; vendas de lana, no de lino) |
| U4 | La embarazada y la que cría: ropa y cómo lleva a la criatura | Xoán (EP1 de Una vida, la escena del parto de §15.6) | **Hueco (bajo).** Solo hay «envuelta en un paño o una piel» (`indumentaria-y-aspecto.md` §2.4) y el portaje de §2.8 |
| U5 (26-11) | **Una casa en duelo** (mejora 7, `referencias-distancias.md` §4) | Xoán (la escena), Antía (qué se ve y cuánto dura), Uxía (si hay llanto o silencio) | **Cerrado (25-12):** `../historia/04-hierro-castreno/guerra-creencias-y-comercio.md` §3.5, con las analogías (Viriato en Apiano XII 75, comprobado; el velorio gallego, en extracto) y lo que vale cada una. Responde a §17.4, 1–3: «una por casa» además de los parientes, sí; de pie ante la puerta, sin fuego fuera, sí; **el hogar sigue encendido** (el apagado no tiene fuente: de acuerdo con P1545); **ninguna señal visible con base** salvo la casa quieta (ni ropa de luto, que no consta y el sayo de diario ya es negro, ni gestos de duelo de otras culturas); la mañana del rito, con las manos vacías, con la primera luz y juntos. Idea opcional: alguien de una casa pariente entra con una olla tapada |
| U5 | **La llegada del grupo** desde Alto do Castro (mejora 8): qué llevan, por dónde, en qué estación | Xoán, Antía (la apertura de 60 s), Uxía | **Cerrado (25-12):** `../historia/castros/alto-do-castro.md` §8. El núcleo da el 20 de marzo, unas 28 personas en unas 6 casas y el ganado de cada casa; la senda pisada (no un camino hecho) baja al arroyo del sur, lo vadea y sube; qué lleva cada uno en el primer viaje (tabla), las brasas en una olla como opción sin sentido ritual; el ganado delante (los cerdos, al final o en otro viaje), parientes del castro viejo que ayudan a cargar; las palabras de §17.4, 5. **Aviso para A4:** las casas sin techo duermen en el castro viejo (§3.1 de `un-ano-en-castrolandin.md`) |
| U5 | El códice de la demo (§12.6) | Iria | Por hacer, como estaba |

**Dos correcciones que salen del repaso:**
- **§12.5 decía «[CONSENSO: filos de hoz de hierro en Alto do Castro]».** La memoria habla de dos filos de hierro **«de hoz o cuchillo»** (Cobas y Parcero 2006: 68–71, en `../historia/castros/alto-do-castro.md` §4): no es seguro que sean de hoz. Que se segaba con hoz de hierro se apoya en la hoz de Torroso (s. VII a. C.; Peña Santos 1992: 381) y en la tabla de herramientas del Hierro II, como [RECONSTRUCCIÓN] firme. El gesto no cambia. Gravedad baja.
- **`salud-medicina-y-curacion.md` §5.2 dice «vendar con lino o lana».** El lino está fuera del año 1 ([SIN VERIFICAR] en el Hierro gallego): vendas de lana (`indumentaria-y-aspecto.md` §2.13). Gravedad baja; lo cambio en la próxima pasada del archivo.

**Siguiente que llenaría yo**, por fecha: la antorcha (U3c, julio), la casa en duelo y la llegada (U5, noviembre). Ninguno bloquea U2b ni U3a. **Los tres, cerrados el 25-12** (arriba).

---

## 13. Estimación de Antía (programación), 19-12-2026

**Veredicto:** el plan técnico es bueno y lo firmo en lo esencial (P1034, la foto por día, el núcleo fuera del fotograma). **La cifra de §5.2 se queda corta:** yo cuento **unas 25 semanas de mi trabajo** (horquilla 21–30), no 14–18. Con unas 12–15 horas útiles de PC por semana, el calendario depende de cómo se aplique 0077 (núcleo y demo a la vez): **con una Antía dedicada a la demo y otra al núcleo**, U3 (El común jugable) hacia mayo y **U5 hacia julio de 2027** (horquilla junio–septiembre); **con una sola Antía a medias**, U3 hacia agosto y U5 hacia final de año. «Semana» = una semana de trabajo mío dedicado a la demo; casi la mitad (interfaz C, interfaz de usuario en C++, pruebas) se hace en la nube, el resto pide el PC.

**Dónde se queda corta §5.2 (por qué 25 y no 14–18):**
1. **No puedo ver Unreal desde la nube.** Cada cambio visual es: escribir aquí → sesión en el PC → log y capturas → corregir. Una vuelta cuesta un día, no una hora. Cuento ×1,5 en todo lo que se mira (arte, animación, cámara, interfaz).
2. **La integración del arte no estaba en la tabla:** importar por script cada recurso (cabañas en 4 estados, plantas, animales, MetaHuman), materiales, LOD o Nanite, colisión, y las **capturas automáticas en tres luces** que pide Xoán (§4.6). Unas 5 semanas repartidas.
3. **Las animaciones piden un recurso del editor** (el *Animation Blueprint*, el grafo que mezcla andar, estar y los gestos) que casi no se puede crear por script. Plan: uno solo, mínimo, con la lógica en C++ y la tabla actividad → gesto en datos; si Python no lo crea, 15 minutos a mano en `tareas-pc.md`. Más el reajuste de esqueletos de cada gesto o pack.
4. **La interfaz (UMG), en C++ y no en el editor**, para poder escribirla y revisarla desde la nube: más lenta al principio, pero sin recursos binarios que solo se tocan en el PC.

**Desglose por hito** (semanas de Antía; en cada celda, qué es):

| Hito | Interfaz C (lo que Unreal lee del núcleo) | Cámara, selección y órdenes | Interfaz de usuario (UMG) | Animaciones e integración del arte | Total |
|---|---|---|---|---|---|
| U1 · castro de verdad | 0,5 · bloque 1 parcial: tiempo del día, estación, hora, campos y obras (las obras ya están) | 0,5 · cámara del gestor (§5.3) con límites | 0 · solo el texto de depuración de hoy | 2,5 · importar cabañas en 4 estados, maniquí con andar y estar, lugares sobre el terreno (P1035), cielo y tiempo del núcleo, vegetación por reglas con Xoán, capturas automáticas | **3,5** |
| U2 · la gente con su día | 1,5 · bloque 1 completo, bloque 2 y bloque 3 (puente de textos con el `TextGame`) | 0,75 · selección con rayo, fichas, velocidades, «hasta el próximo aviso» | 1,5 · barra de arriba, avisos que llevan la cámara, ficha de persona y de obra | 2,5 · caminos y llegar a tiempo, fundido a ×2–×3 (P1036), 6 gestos + «trabajar», grafo de animación, 6 caras MetaHuman | **6,25** |
| U3 · El común se juega | 1 · bloque 4: asamblea, despensa, zonas, encargos, prestigio; órdenes y sondeo | 1 · pintar zonas en el suelo, encargar, quemar un trozo, menú de clic derecho | 2 · ventana de la asamblea, despensa con semáforo, zonas y encargos con su «no» | 2 · 12 gestos, animales con 2–4 animaciones, 4 estados de estación, interior con Lumen; guardar y cargar con la misma huella | **6** |
| U4 · Una vida | 1 · bloque 5: quien se acerca, respuestas, la copia del día (0050), órdenes 600–607 | 1,5 · tercera persona, cambio de vista sin pausar (≤ 1 s), seguir con la tarea | 1 · la rueda, subtítulos con retrato, elegir persona | 2 · las 30 caras con LOD, ropa en dos armarios, locomoción del Game Animation Sample | **5,5** |
| U5 · la demo bonita | 0,25 · arreglos | 0,25 · pulido | 1,5 · inicio, pausa, guardar y cargar, opciones | 2 · paquete, sonido de Uxía en el mundo, rendimiento de los cuatro planos, recorrido de 10 minutos | **4** |
| **Total** | **4,25** | **4** | **6** | **11** | **≈ 25** |

**Lo que más puede mover la cifra:** las animaciones y MetaHuman (±3 semanas, se sabe en U2 con 6 caras); las horas de PC sin permisos (cada noche sin el archivo de §3.8 es una vuelta menos); y si el `TextGame` se deja envolver sin rehacerlo (±1 semana, se sabe en la primera semana de U2).

**Respuestas a Roi (§7.4):**
1. **El hilo de Unreal lleva el `TextGame`, sí (P1034).** Ya es una biblioteca (`galsim_text`) sin teclado y escribe en un `std::ostream`, así que cada ficha o panel sale como texto con un `std::ostringstream`. Lo envuelvo en un mando opaco nuevo de la interfaz C (`galsim_game`), con el `World` dentro para todo lo que ya se lee hoy. Lo que haya que sacar de la consola (preguntas «¿seguro?», menús numerados), lo separo poco a poco en funciones que devuelvan datos; no hace falta una capa nueva entera.
2. **La cifra:** arriba. Te quedabas corto sobre todo en la integración del arte, la animación y las vueltas por el PC.
3. **Una foto del día por bloques:** una llamada por bloque y día que llena un vector de estructuras de tamaño fijo (personas, obras, campos, rebaños, monte), no una función por dato ni una estructura gigante. Así el hilo de la simulación copia todo de una vez a la foto inmutable (`FGalSimSnapshot`, 0045), y cada bloque crece sin romper los demás (cada estructura lleva su tamaño, como hoy).
4. **Caminos propios entre los lugares** (los de P1035), con el suelo leído con un rayo vertical, como los cilindros de hoy. Para 30 personas es casi gratis (< 0,1 ms por fotograma), el tiempo de llegada es predecible (DU3) y el fundido de P1036 es trivial. El NavMesh, solo si en la croa se chocan con las cabañas, y solo allí.
5. **Del PC:** el archivo de permisos (§3.8) más que horas sueltas; 3 sesiones a la semana de 3–4 horas, de noche valen. La primera de enero, para medir la memoria (pregunta 42).

---

## 14. Lugares sobre el terreno: minutos y solares (Roi, 20-12-2026)

Respuesta a lo que vio Xoán al hacer `data/lugares_terreno.json` (P1035). Detalle, provisional (0020 §2); se enseña en la demo U1.

**Minutos de camino.** El relieve da cifras muy distintas de `zonas.json` (ladera del sol 1,3 frente a 10; braña alta 50 frente a 35; collado 45 frente a 25). Los minutos de `zonas.json` no son solo andar: son de equilibrio y meten cargar, juntarse y el rodeo de siempre; tocarlos ahora cambia Z1–Z13, la leña, la comida y las huellas por una cifra que el jugador del texto no ve. Elijo **(c)**: el núcleo manda en el tiempo; Unreal pone el sitio y el andar.

| N.º | Regla | Por qué |
|---|---|---|
| P1270 | `zonas.json` no cambia para U1. El tiempo que el núcleo da a un camino es el que la persona tarda en Unreal en salir de casa y empezar a trabajar en el sitio | Ni huellas ni criterios que rehacer antes de la demo |
| P1271 | Camino real más corto que el del núcleo (ladera del sol, monte del castro, xabre): anda a paso normal y el resto lo pasa en el sitio preparando (cargar, afilar, atar haces), con su gesto; nunca esperando quieta | Andar despacio a propósito se nota y parece un fallo |
| P1272 | Camino real más largo: primero, Xoán busca dentro del área del sitio el punto de trabajo más cercano que quede a ≤ 1,2 × los minutos del núcleo; si no lo hay (braña alta y collado, seguramente), anda a paso ligero hasta 1,3 × y, por encima, el tramo del medio fuera de cámara se acorta (corte al perderla de vista, nunca a la vista) | Correr a 1,8 × por el monte se ve falso; el corte fuera de cámara no |
| P1273 | `minutos_relieve` se queda en la tabla como dato. Si algún día se ajusta `zonas.json` (lo miraría con la economía, E3), los criterios a volver a medir son Z1–Z13 (`galsim_zone_criteria`, con R4, R6 y la leñera), C1–C9 de la comida, MV1–MV20 del monte (las sendas suman minutos), CH12 de Una vida (días sin nada) y la huella de oro y las de los guiones; propuesta: acercar los extremos a mitad de camino (p. ej. ladera 6, braña 42) y no calcar el relieve | El rodeo, la carga y la reunión existen; el relieve solo da el andar |

**Solares de P319.** Seis tocan casas de piedra de hoy (R3 de Iria: ningún solar calca las de piedra) y siete caen en el borde de la croa. Xoán los mueve con esta regla:

| N.º | Regla |
|---|---|
| P1274 | Cada solar malo va al punto libre más cercano a donde estaba que cumpla todo: su círculo a ≥ 1 m de cualquier casa de piedra de hoy; a ≥ 3 m del borde interior de la croa (paso junto a la muralla y sitio para el parapeto); a ≥ 1,5 m de otro solar (callejón para pasar con carga); pendiente bajo el círculo ≤ 15 %. Si no cabe, se acorta `diametro_max_dm` hasta el mínimo de una cabaña de `construccion.json`; si aún no cabe, el solar se quita y se dice |
| P1275 | El orden de la lista no cambia (la casa elige «el primer solar libre»): los primeros siguen siendo los del centro y del lado del sol, para que el castro crezca desde dentro hacia fuera y se lea en la vista del gestor |
| P1276 | Iria revisa la tabla nueva antes de main (veto histórico); Xoán deja en la imagen los solares viejos tachados y los nuevos, para comparar. Cambiar `construccion.json` toca la huella de oro de la fundación: Antía la actualiza a propósito y se repasan K1–K11 (`galsim_build_criteria`), que no deberían moverse |

## 15. El calendario con 0085 (Roi, 23-12-2026; P1426–P1427; sin medir, a ojo)

_La decisión [0085](../decisiones/0085-ronda-46-48-y-52-aportes-colocar-robo-y-primera-persona.md) mete en la demo tres cosas que estaban fuera: **colocar** cabañas y campos (46a), **el robo según la situación** con pelea en directo e investigación (47a ampliada) y **Una vida en primera persona por defecto** (48b). Se suman a las 8 mejoras de `referencias-distancias.md` §4 y, si sale la b de la 51, a la despensa nueva. Las cifras son las que dieron Antía y Xoán para la 46–48 (`pendientes.md`, posturas de la 49) y las mías donde no hay otra; **lo que no han dado ellos va «por confirmar»**. Todo a ojo: se mide en U2b, como siempre (§3)._

### 15.1 Lo que suma cada cosa (semanas de Antía, la que manda en las fechas)

| Qué | Antía | Xoán (en paralelo) | De dónde sale la cifra |
|---|---|---|---|
| Las 8 mejoras de `referencias-distancias.md` §4 | +3,5 (le salen 6–7, de las que unas 3 salen de lo deseable y de los márgenes) | 6–8 objetos propios | Antía (`pendientes.md`, 46–48) |
| **Colocar** cabañas y campos (46a) | +3,5 (calcula 4: 1 de núcleo y 2–2,5 de Unreal; media semana se solapa con la mejora 6, las capas del terreno al pintar) | Solares y marcas de la ayuda: **1 semana** (estacas y cordel del solar, la cabaña «fantasma» con su LOD2, los 4 iconos de la ayuda en el kit, la capa de pintar con las losas de `campos_juego.py`) | Antía; lo de Xoán, Xoán (23-12) |
| **El robo por momentos** (47a de antes) | +2,5 | — | Antía |
| **Encuentro y pelea en directo** (0085 §3; `conflictos.md` §17.7) | +2 | **4–5 semanas**: la huida y la carrera son la locomoción del Game Animation Sample (solo comprobarla con la ropa); la **lucha corta**, unos 8 clips hechos a mano en el PC sobre el esqueleto de Epic (amagar y golpear con lanza o palo, parar con la caetra, empujón, caer, levantarse herido, retroceder, espantar el ganado): **2,5–3 semanas** y casi todo en sesiones de PC; **el ganado que corre** y se asusta, las 4 especies: **1 semana** (nube, `animales_juego.py`); antorchas y noche del cercado: 0,5 | Antía (23-12); lo de Xoán, Xoán (23-12) |
| **Investigación en Unreal** (tarjetas, fichas y huellas en el barro; el núcleo lo hace la otra Antía) | +0,5 | Huellas que borra la lluvia: **0,5 semanas** (calcas propias de pezuña y pie, en 3 pasos de borrado; nube) | Roi; lo de Xoán, Xoán (23-12) |
| **Primera persona por defecto** (48b) | +2,5 (cámara, brazos con los gestos, alternar con V, la figura entera en la ficha «Tú») | **3,5 semanas** (confirmo 3–4): brazos y manos en primera persona de los 12 gestos, 2 (no vale la de tercera: los brazos tapan la vista y hay que reencuadrarlos); 8–10 herramientas de mano para verlas a 40 cm (hoz, hacha, azada, cántaro, cesto, huso, lanza, caetra, cuchillo, palo), 1; interiores para verlos de cerca (hogar, lechos, vasijas, telar), 0,5–1. **La ficha «Tú» con la figura entera: 1 semana más** (luz de estudio, la persona MetaHuman con la ropa del día, mojado y vendas como capas del material, girable) | Xoán (23-12); lo de Antía, Antía (23-12) |
| **Caras de cerca y escenas de corte** (0085 §4) | +1,5 | **Caras de cerca: 1,5 semanas** (LOD0 y pelo de hebras solo para quien habla; parpadeo, mirada y 5 expresiones sin voz; dientes, piel y cejas de la época, R7). **En el plano D caben 2 caras de cerca** (quien habla y una más); el resto, LOD1 con pelo de tarjetas; se mide en U2b. **Las tres escenas de corte: 2 semanas** (la del medio en dos variantes, robo y parto; Sequencer con los gestos ya hechos, sin habla; cámara y luz) | Antía (23-12); lo de Xoán, Xoán (23-12) |
| Despensa nueva, si 51 b | +1 como mucho (§15.4) | El kit ya hecho (X1–X3); 0,5 semanas de ajustar pinceles en el PC | Roi (`despensa-v2.md` §10); Xoán |
| **Total** | **+17 a +17,5**: de 25,25 a unas **42,75** semanas (Antía, 23-12: medio punto más en la pelea, la primera persona y las caras) | Xoán, unas **14 semanas más** (12–15) repartidas entre marzo y octubre, sin contar los 6–8 objetos de las mejoras | Xoán (23-12; Roi había puesto 5–7) |

- **El núcleo de 0085** (los ladrones que eligen, lo sabido y las pistas, acusar; los aportes de cada casa con la E4) lo hace la Antía del núcleo (0077): **4 semanas** (Antía, 23-12) para el robo y 1–1,5 para los aportes, sin mover la demo si se empieza antes de U3c (marzo–mayo).
- **Lo de Xoán no mueve las fechas si** la lucha corta empieza en cuanto estén los 12 gestos de U3a (abril) y tiene sus sesiones de PC: son las únicas 3 semanas de arte que compiten con Antía por el PC. Si no llegan, la alternativa es un paquete de animaciones de lucha de Fab (precio **por verificar** en el PC; lo lleva Breogán al director), revisado para que no parezca de fantasía. Xoán (23-12).
- **Agosto:** a medio gas (el calendario dedicado de §3 acababa en julio y no lo necesitaba): cuenta como dos semanas de las cuatro.

### 15.2 Las paradas nuevas (P1426; sustituye a P1045: el director eligió la a de la 53, [0086](../decisiones/0086-ronda-51-53-54-despensa-calendario-y-pelea.md))

Con las cifras de Antía del 23-12 (§15.1): +0,5 en U3c (la pelea), +0,5 en U4a (la primera persona) y +0,5 en U4 (caras y escenas). Desde U3 cada semana de Antía es un viernes, agosto cuenta la mitad y se redondea al viernes más cercano (al empate, el siguiente).

| Parada | Qué ve o juega el director | Antía (acumuladas) | Dedicada | Antes |
|---|---|---|---|---|
| U1a · el año 1 y la comarca | Igual que §3 | 0,75 | vie 15-1-2027 | 15-1 |
| U1 · el castro de verdad | Igual | 3,5 | vie 29-1 | 29-1 |
| U2a · la gente va a su sitio | Igual, con la respuesta al tocar (mejora 4) | 6,5 | vie 19-2 | 19-2 |
| U2b · con su gesto y su cara | Igual, con «¿por qué?» a un clic (mejora 2) | 9,75 | vie 19-3 | 19-3 |
| **U3a** · la asamblea y la despensa | La despensa por estados y sus gráficas (51 b); el trabajo a hombros y los montones (mejora 1); los 12 gestos | 14,75 | **vie 30-4** | 16-4 |
| **U3b** · colocar (**nueva**) | Elegir el sitio de cada cabaña entre los que marca la ayuda (pendiente, abrigo, agua, piedra); pintar campos y pastos con las capas del terreno (mejora 6). Detalle: `construccion.md` §5.8 | 18,75 | **vie 28-5** | — |
| **U3** · El común se juega | Zonas y encargos, la quema, las estaciones, interior y guardar; la cámara de obra (mejora 3) y las metas del año (mejora 5) | 22,75 | **vie 25-6** | 7-5 |
| **U3c** · el robo (**nueva**) | Un robo de otoño (forzado en la demo, `conflictos.md` §17.7): el cercado abierto, la partida, **el encuentro y la pelea en directo** (sueltan el ganado o se plantan, decides), la vuelta; si no se sabe quién fue, **las pistas en la ficha** y las huellas que borra la lluvia | 27,75 | **vie 30-7** | — |
| **U4a** · bajar a una persona | **En primera persona** (Tab ≤ 1 s), brazos y manos con los gestos, V a tercera, la rueda | 33 | **vie 17-9** | 28-5 |
| **U4** · Una vida | Elegir persona; charlas con **caras de cerca**; la ficha «Tú» con la figura entera; las **escenas de corte** (P1427); las 30 caras y los armarios | 37,25 | **vie 22-10** | 18-6 |
| **U5** · la demo bonita | Paquete, menús, mezcla; las muertes y nacimientos con presencia (mejora 7) y la apertura de 60 s (mejora 8); un año entero en 5 partidas; pases de Iria y QA | 42,75 | **vie 26-11-2027** (horquilla: octubre a enero) | 16-7 |

- **A medias** (una Antía repartiendo con el núcleo): U5 hacia **julio de 2028** (antes, 17-12-2027; las 1,5 semanas del 23-12 no la mueven de mes). No lo detallo parada a parada; si el director lo prefiere, lo hago.
- **Entre paradas:** de 2 a 6 semanas; la de U3c → U4a (7, con agosto) es la más larga: a mitad, un vídeo de la primera persona en la rama.
- **Lo que más mueve las fechas:** lo de §3 (animación y MetaHuman ±3 semanas) y ahora **la primera persona**: brazos y manos que se ven siempre y no pueden fallar. Se sabe en U2b con los primeros gestos; si en U2b va más de 2 semanas tarde, se recorta por abajo de la tabla de §4 de `referencias-distancias.md` (la 8, la 7) y la pelea del cercado (`conflictos.md` §17.7), nunca colocar ni la primera persona, que eligió el director.
- **Por qué este orden:** colocar va **antes** de jugar El común entero (U3) porque cambia cómo empiezas el año; el robo va **después** de U3 porque necesita El común jugable y es una escena de otoño; la primera persona va con Una vida, donde se usa.

### 15.3 La cara y la ropa: dónde se ven (P1427)

- **La de tu persona** (0085 §4): **la ficha «Tú»** con la figura entera (la persona de pie, en su ropa del día, mojada o herida si lo está, girable); **la vista V** (tercera persona, la de siempre); y **tres escenas de corte** cortas, que se pueden saltar: **el primer alba** (sales de casa y te ves), **la vuelta tras algo grande** (el robo, un parto en tu casa) y **el cierre del año** a la puerta de tu casa. Más escenas, después de la demo. Coste de arte: la ficha, 1 semana; las escenas, 2 (§15.1, Xoán); lo de Antía va dentro de sus +2,5 y +1,5 de §15.1.
- **La de los demás:** **de cerca en las charlas** (la cámara de diálogo de U4, ahora con caras MetaHuman de LOD alto: Xoán dice cuántas caras de cerca caben en el plano D) y al pasar a su lado en primera persona.
- **Lo que no:** espejos, agua que refleja ni cámaras que giran para enseñarte la cara mientras juegas (rompe la primera persona).

### 15.4 La despensa nueva en la demo (pregunta 51, al día con la maqueta X2 de Xoán)

Con las láminas `docs/capturas/interfaz/despensa-v2-castro.jpg`, `-comida.jpg`, `-filtros.jpg` y `-piezas.jpg` (datos reales de `despensa exportar`, semilla 42), la b se ve entera: las cinco tarjetas con su barra de cinco tramos, «Sobra · 1 casa» que lleva a quién le falta, la gráfica D del castro con «Quién tira del total», la B por casa con lo justo y el margen, la A con el mes que viene en franja y la pestaña **Tratos** al lado. Lo que la maqueta enseña de **Tratos** es la a; en la b va en el texto. Ver `pendientes.md`, 51.

### 15.5 Preguntas para el director

_Respondidas el 23-12 («1b, 2a, 3a»): 51 b, 53 a y 54 a, en [0086](../decisiones/0086-ronda-51-53-54-despensa-calendario-y-pelea.md)._

La **53**: cómo encajar lo de 0085 en la demo. Respondida: a, todo en una demo, que con las cifras de Antía del 23-12 queda el **vie 26-11-2027** (se preguntó con el 12-11). La **54**: si «pelea en directo» es verla y decidir o luchar tú. Respondida: a. Las cifras de arte de esta sección son de Xoán (23-12) y las de Antía, de Antía (23-12).

### 15.6 Revisión de Iria (23-12-2026)

**Vale, sin veto.** Lo histórico de §15 son las escenas de corte, la primera persona y los clips de la lucha. Pido cuatro cosas, para Xoán y Roi:
1. **La escena de la vuelta tras un parto** (media, contenido): se ve **después**, nunca el parto: la casa con poca luz, las mujeres que ayudaron, la criatura envuelta en brazos de alguien, la madre acostada y tapada. Ni sangre ni el cuerpo de la madre al descubierto (`CLAUDE.md`, `<contenido>`; `../historia/04-hierro-castreno/salud-medicina-y-curacion.md`). Si la criatura muere, la escena no se usa.
2. **El cierre del año** (baja): a la puerta de casa y sin rito. No hay ninguna fuente de una fiesta de fin de año castreña; nada de hogueras de Samaín ni de nada que lo parezca (`../historia/guia-de-habla.md` §3.7, lista de error).
3. **Los clips de la lucha corta** (baja): lanza o jabalina, palo, piedras y puñal; la *caetra* solo en algunos de la partida del camino (la de las estatuas de guerreros, con su cronología [DEBATIDO]: `../historia/04-hierro-castreno/guerra-creencias-y-comercio.md` §1). Sin cascos ni corazas por defecto, sin espadas largas y sin filas: se lucha suelto y se retrocede sin vergüenza (César, *BC* I 44, «rari dispersique», analogía lusitana; misma §7). En el cercado de noche, nadie con lanza ni *caetra*: palos, piedras y antorchas (`conflictos.md` §17.12).
4. **Las herramientas de mano y los interiores** (sin objeción): hoz y hacha de hierro, azada, cántaro, cesto, huso con fusayola, cuchillo y telar caben en un castro del Hierro II (fusayolas y pesas de telar se hallan; el telar vertical de pesas es [RECONSTRUCCIÓN] deducida de ellas, `../historia/04-hierro-castreno/oficios-y-artesania.md` §7). Los **espejos**, fuera, como ya dice §15.3 (no conozco ninguno en un castro del 300 a. C.).

### 15.7 La E4 (lo que se da fuera, tratos con un vecino y huéspedes) y la demo (Roi, 25-12-2026; P1510)

- **Fuera de la demo de Unreal**, siguiendo 0086 (el comercio, en el texto): los aportes de cada casa (0085 §1), los regalos, el banquete de alianza, los tratos con un vecino y los huéspedes (`economia.md` §18–§19) se juegan en `galsim_texto` y llegan a Unreal después de la demo, con el trueque y la pestaña Tratos.
- **En el núcleo puede estar antes** (la Antía del núcleo; §15.1 ya contaba 1–1,5 semanas para los aportes, que son la mitad de la E4a; la E4 entera, 5,5–6,5 a ojo, `economia.md` §19.13). Con la E4 encendida y sin jugador, el castro de la demo solo recibe 1–3 huéspedes de boda al año; la demo no los dibuja y no cambia nada de lo que se ve.
- **Pregunta 55** (`pendientes.md`, no bloquea): si el director quiere ver en la demo un regalo de otoño con «lo que pone cada casa» (b, +1,5 semanas de Antía y 0,5 de Xoán, por confirmar: hacia el 10-12-2027) o todo (c). Si sale la b, entra en U3c (otoño) junto al robo: la misma asamblea de otoño y la gente que sale al camino.

## 16. «¿Por qué?» a un clic (Roi, 25-12-2026; P1512–P1518; parada U2b, 19-3-2027)

Es la mejora 2 de `referencias-distancias.md` §4. Todo es de detalle (0020 §2): va como provisional y se enseña en U2b. No cambia ninguna regla; no hay pregunta para el director.

### 16.1 Objetivo y sensación

Que el jugador **nunca se quede con un «¿y esto por qué?»**. Cada cifra o estado que se sale de lo normal (una casa que va justa, una obra que no avanza, una zona sin gente, alguien en cama) dice su causa en una línea, con las palabras del texto. Da sensación de simulación seria (el mundo tiene razones) y de juego honesto (no hay dados escondidos). La referencia de mecánica es la ficha con causa de *Crusader Kings* (`menus.md` §1), pero más corta: una línea, no un desglose.

**Información imperfecta, a propósito:** el «¿por qué?» dice lo que **sabe tu gente**, nunca la verdad del núcleo. Un robo sin averiguar dice «no se sabe quién fue» (como `robos` y `talk_closed`, 0085); la muerte de una criatura, la causa contada (`DeathCauseTable`); la previsión de la siega, lo visto en el campo. Honesto no es omnisciente.

### 16.2 Cómo se ve (P1512)

- **Ratón encima** de una cifra o un estado que tiene causa (0,4 s): aparece **una línea** debajo, en la misma tipografía de la ficha. **Clic:** la línea se queda fija y, si la causa tiene sitio (una casa, una obra, una zona), un nombre subrayado dentro lleva la cámara allí.
- **Forma:** `estado: causa · causa`. **Como mucho dos causas**, en el orden en que las da el texto (el que más pesa primero, como ya hace la concordia, `concord_words`). Si el texto tiene más, la línea acaba en «…» y el clic abre el panel donde está entero (la despensa de la casa, la obra, Zonas).
- **Se lee sin color:** empieza siempre por la palabra del estado («Justo por ahora: …», «Sin avanzar: …»); el color, si lo hay, es solo refuerzo.
- **Sin cifras de más** (0082): solo las que ya dice esa frase del texto («faltan unas 3 cargas en el montón»). Nada de kilos exactos, ids, porcentajes ni nombres de código.
- **Qué tiene causa se nota:** las cifras con «¿por qué?» llevan un subrayado fino de puntos (Xoán decide el trazo); las que no, nada. **Sin causa, no hay línea:** nunca «sin motivo conocido» ni una línea vacía.
- **En las tres densidades** (`menus.md` §4.1): también en la limpia, porque es a demanda.
- **Una vida:** fuera de U2b. Allí la causa la dicen las personas (charlas, «¿cómo estás?»); un globo de «¿por qué?» rompería la vista de persona (P53).

### 16.3 El inventario: qué lleva «¿por qué?» y de dónde sale (P1513)

Lo que ve el jugador de la demo (§2.3, §5.4 y la interfaz del gestor de Xoán, `menus.md` §21.2). **Existe**: la frase ya la escribe el texto hoy. **A medias**: la frase existe pero en otra pantalla o falta escoger cuál. **Nueva**: hay que escribirla (Antía la saca del núcleo; Iria revisa el tono).

| Dónde | Cifra o estado | Causa en el texto de hoy | ¿Existe? |
|---|---|---|---|
| Barra | **Comida del castro** (estado y horquilla) | Las casas que van cortas, justas o llegan (`larder_header`) y, si cambió, «Quién tira del total» (`larder_pulls`, las dos primeras filas) | Existe |
| Barra | **Gente** (número) | Lo último que la cambió: nacimiento, muerte o marcha, con la línea del parte («…, con su pareja», la causa contada) de los últimos 30 días; como mucho dos | A medias: las líneas existen; falta escoger las dos últimas |
| Barra | **Prestigio y rango** | `rank_progress` (lo que falta para el siguiente y el de abajo) y la voz rival (`rival_words`); si bajó, primero **lo gastado desde el último cierre** (sucesos 48 `kPrestigeSpent` del castro desde el último 49, con la línea de las Novedades: §16.10, P1581) y después las casas «mal» del último cierre con su razón (pasó hambre · sin techo en invierno · encargos · mandaste a su casa) | A medias: el cierre existe (`command_text.cpp`); lo gastado entre cierres es nuevo (§16.10) |
| Barra | **Concordia** (si entra en los 6 indicadores) | `concord_words`: ya da el nivel y dos causas. Es el modelo de todo el apartado | Existe |
| Barra | **Meta del año** (U3, mejora 5) | `goal_measure` y `goal_deadline_words` | Existe |
| Despensa, tarjetas | **Comida** de una cosa o casa | `food_verdict_words` («justo para la siega», «se acaba a mediados de …», «vive al día (…)») y, con histéresis, «(aún …)» | Existe |
| Despensa, tarjetas | **Ganado** | Las frases del plan del castro (`herd_text.cpp`: «el castro guarda …, porque hay pocas para tanta gente», «no se rehace este año») | Existe |
| Despensa, tarjetas | **Leña** | Días de leñera frente al invierno y «ya sobra» del acopio (`zones_text.cpp`, `kWhyPlenty` y la línea de `lena_sobra_dias`) | Existe |
| Despensa, tarjetas | **Montón de la obra** | `pile_demand` con las palabras de `stall_words` (falta material: piedra, roble…) | Existe |
| Despensa, tarjetas | **Simiente** | Si va corta: «sembró menos» (suceso 95) o lo prestado (simiente prestada, P1067) | Nueva (frases cortas) |
| Ficha de casa | **Comida** | El veredicto (arriba) y **qué la movió** en los últimos 60 días: le robaron, se quemó la siembra, **la siega le dio poco** (§16.10, P1580), sembró menos, bocas nuevas, prestó | A medias: el veredicto existe; «qué la movió» es nueva (del registro de la casa: 62, 81, 95, 12 `kHarvest`, nacimientos, 90–92; frases en §16.9) |
| Ficha de casa | **Resentida** (`trust_note`) | Las razones de su último cierre (arriba) y lo que le falta para que se le pase (`command_text.cpp`, P702) | Existe |
| Ficha de casa | **La confianza bajó entre cierres** | Una frase por causa de confianza que toca la demo: insististe, mandaste, impusiste, la quema que se escapó, lo prestado que no volvió, el perdón, la meta | A medias: solo la quema tiene frase en el texto (`mountain_text.cpp`); las demás, escritas por Iria en §16.9 (c), faltan en el texto |
| Ficha de casa | **Sin techo / obra de su casa** | `stall_words` de su obra, o «Sin techo y con el invierno encima, no paramos» | Existe |
| Ficha de casa | **Pasan frío / sin fuego entero** | La leñera corta (`hearths`, días de leña) | A medias: «pasa mucho frío por la noche» existe; el porqué (sin leña en casa) es nuevo |
| Ficha de persona | **En cama** | El suceso que la tumbó: «ha cogido el catarro de …», «se empapó y ya tose», «mal de pecho, grave», la herida (`war_event_line`), recién parida | Existe (líneas del parte; falta escoger la última de esa persona) |
| Ficha de persona | **Hambrienta** | El veredicto de su casa (arriba) | Existe |
| Ficha de persona | **Agotada / muy cansada** | La franja dura de ayer y la noche (frío, vela, la noche fuera de una persecución) | Nueva |
| Ficha de persona | **Cojea u otra secuela** | La herida que la dejó (suceso 57 fase 3) | Existe |
| Ficha de persona | **«¿Por qué está aquí?»** (su franja) | El motivo de la agenda: zona y por qué, leña corta, cuidar a una criatura (`minder_of`), perseguir | Nueva. **Fuera de U2b**; deseable en U3a |
| Ganado (ficha del rebaño) | **Cabezas que faltan / no se rehace** | Las del plan (arriba) y el robo (suceso 62) | Existe |
| Obras | **Sin avanzar** | `stall_words`: parada por orden, falta material (cuál y cuántas cargas), la casa dijo que no, espera a la estación, falta gente, otra obra | Existe |
| Zonas | **Pedía N, van M** | `zone_why_words` (en la siega no sobra nadie, no es su tiempo, ya sobra…) | Existe |
| Zonas | **Parada: sobra** | La línea del acopio que para (raya y días de leña) | Existe |
| Zonas | **El «no» de un encargo** | `zone_reason_words` con `trust_words` («(se fía de ti, pero no del todo)») | Existe |
| Monte (en Zonas) | **La quema no salió / se aplazó** | Las líneas del suceso 80 (lluvia, víspera poco seca, poca gente) y `burn_reason` | Existe |

**No llevan «¿por qué?»** (porque no hay causa que contar o ya está a la vista): estación, hora y tiempo; velocidad; días a la asamblea; normas en vigor (el clic abre la Asamblea, donde está cada voto con su razón); los avisos (ya llevan causa, `menus.md` §4.1); el resultado de la asamblea (ya va casa por casa); la edad, los oficios y sus niveles; las cifras sueltas de kilos y cabezas (son lo que hay, no un estado).

**Cuenta:** 26 entradas: 18 existen, 5 a medias y 3 nuevas (una fuera de U2b). Lo nuevo es poco y acotado (§16.5).

### 16.4 Reglas (P1514)

1. **Una sola definición en el texto.** Cada «¿por qué?» es `TextGame::why(cosa, sujeto)` y llama a las funciones de la tabla; Unreal pinta los bytes tal cual (ADR 0045, bloques 3–5: no compone frases). El texto gana también la orden `porque <cosa> <sujeto>` (alias en la ayuda), para que el jugador del texto lo tenga y para las pruebas.
2. **Solo con causa:** `why` devuelve vacío si el estado es el normal (suficiente, avanza, va la gente pedida, sana). Vacío ⇒ sin subrayado.
3. **Lo que se sabe:** las mismas reglas que el resto del texto sin `--pruebas` (0082, QA 0082): sin ids, sin «huella», sin cifras que no diga la pantalla, sin nombrar al ladrón que el castro no sabe.
4. **Corto:** una línea (≤ 140 caracteres; a 1080p cabe en la ficha), ≤ 2 causas unidas con « · »; lo demás, «…».
5. **Mismo día:** la causa es la del último día cerrado, como la ficha (no se adelanta a lo que pasa en el día en curso).

### 16.5 Para Antía (P1515, P1516)

**La interfaz C** (bloque 3, junto a `galsim_game_sheet`): una función nueva, de solo lectura, que devuelve los bytes de `TextGame::why`:

```c
#define GALSIM_WHY_BAR_FOOD 0u     /* id 0 */
#define GALSIM_WHY_BAR_PEOPLE 1u
#define GALSIM_WHY_BAR_RANK 2u
#define GALSIM_WHY_BAR_CONCORD 3u
#define GALSIM_WHY_BAR_GOAL 4u
#define GALSIM_WHY_LARDER 10u      /* id = household; thing 0-9 as GALSIM_LARDER_THINGS */
#define GALSIM_WHY_HOUSE_TRUST 11u /* id = household */
#define GALSIM_WHY_HOUSE_ROOF 12u
#define GALSIM_WHY_HOUSE_HEARTH 13u
#define GALSIM_WHY_PERSON 20u      /* id = person; thing = the word (bed, hungry, tired, sequel) */
#define GALSIM_WHY_HERD 30u        /* id = household */
#define GALSIM_WHY_WORK 40u        /* id = work */
#define GALSIM_WHY_ZONE 50u        /* id = zone; thing 0 short of people, 1 plenty, 2 refusal */
#define GALSIM_WHY_BURN 51u        /* id = site */
size_t galsim_game_why(galsim_game* game, uint32_t kind, uint32_t id, uint32_t thing, char* out, size_t capacity);
```

Va aparte de `galsim_game_sheet` porque la ficha es un panel de varias líneas y esto es una línea con «vacío = sin causa»; los códigos y su orden los fija Antía. Es una función nueva (no cambia ninguna estructura de `c_api_smoke.c`); si sube `GALSIM_API_VERSION`, lo decide ella. **En el hilo:** las de la barra se publican con la foto de cada día (`FGalSimWorker`, cinco llamadas); las de una ficha, solo con la ficha abierta (`WatchSheets`). El coste se mide con `galsim_bench --texto` (sin presupuesto propio: es lectura a petición).

**Lo nuevo del núcleo y del texto** (frases nuevas, Iria revisa el tono): (a) escoger las dos últimas líneas de gente y de cama de una persona o del castro (sin frases nuevas); (b) «qué movió la comida de la casa» y la simiente corta, del registro de la casa en 60 días, más la siega corta de §16.10; (c) una frase por causa de confianza de la demo (1–6, 11–13, 15); (d) agotada (la franja dura de ayer y la noche); (e) sin fuego entero por la leñera. La (f), «¿por qué está aquí?», queda para U3a.

**La prueba** `texto_porque` (y su gemela `texto_interfaz_porque`):
1. Juega `un_ano.txt` y `zonas.txt` (y `mando.txt` para el rango y la confianza). Cada día, para cada entrada del inventario y cada sujeto vivo (casas, obras, zonas, la gente en cama o con una palabra), compara `galsim_game_why` con la orden `porque` del texto: **idénticas byte a byte**.
2. **Es una frase del texto:** cada causa (lo que va tras «estado:», partido por « · ») aparece tal cual en lo que el texto escribió ese día o en la pantalla de su sitio (el parte, `despensa <casa>`, `obra <n>`, `zonas`, `gente`, `ganado`). Una frase nueva de §16.5 entra en su pantalla antes de entrar aquí.
3. **Forma:** una línea, ≤ 140 caracteres, ≤ 2 causas, sin ids, sin códigos (`k[A-Z]`), sin cifras que no estén en la frase de origen.
4. **Cobertura:** cada entrada «sí» del inventario da no vacío al menos una vez en el año de los guiones (si un guion no la alcanza, un caso de `se_ve/porque_<cosa>.txt` la fuerza con los ganchos de `--pruebas`).
5. `validar_unreal.py` ya comprueba que no hay frases en Unreal; nada nuevo allí.

**Coste a ojo (sin medir):** Antía 1–1,5 semanas (la función, `why`, (a)–(e) y la prueba), Iria 0,5 días (frases de (b)–(e)), Xoán 0,5 días (el trazo del subrayado y la línea). Es algo más de la semana de §4 por las frases nuevas; si no cabe, (b)–(e) se caen y su entrada se queda sin subrayado en U2b (la regla 2 lo permite).

### 16.6 Métrica (P1517; DU12 en §8)

- **DU12a · cinco cosas raras:** Uxía prepara una partida (semilla y día) con cinco situaciones: una casa que va justa, una obra parada, una zona sin la gente pedida (en la partida de Uxía, la de piedra; `docs/qa/du12-cinco-cosas-raras.md`), alguien en cama y el rango o la confianza que bajó. El director (antes, Uxía como jugadora) **encuentra la causa de 4 de 5 o más sin preguntar, en 5 minutos** y la dice con sus palabras.
- **DU12b · honesto:** `texto_porque` en verde: el 100 % de los «¿por qué?» de la interfaz son frases del texto (§16.5, puntos 1–3).
- **DU12c · cobertura:** en 20 días de U2b con la partida de DU12a, toda cifra subrayada da una línea y ninguna cifra con causa del inventario queda sin subrayar (registro de la capa frente a `galsim_game_why`).

### 16.7 Riesgos

- **Una línea que no cabe** en otro idioma o a menor resolución: se corta en «…» y el clic abre el panel; la prueba mide los 140 caracteres en castellano.
- **Que la causa mienta por la histéresis** (la casa «aún justa» cuya causa ya pasó): se dice con el «(aún …)» del texto, que ya explica por qué no cambia.
- **Que diga de más:** la tentación de usar la verdad del núcleo (quién robó, la previsión exacta). La regla 3 y el punto 3 de la prueba lo impiden; Iria lo vigila en U2b.
- **Que sea casi gratis solo en apariencia:** 7 de 26 entradas necesitan escoger o escribir; por eso van marcadas y la regla 2 deja que lleguen tarde.

### 16.8 Provisionales (en `provisionales.md`)

P1512 (cómo se ve), P1513 (el inventario), P1514 (reglas), P1515 (la función de la interfaz C), P1516 (la prueba), P1517 (DU12), P1518 (Una vida y «¿por qué está aquí?», fuera de U2b), P1580 (la siega corta) y P1581 (lo gastado de prestigio entre cierres), estas dos en §16.10.

### 16.9 Palabras, de Iria (25-12-2026)

Las frases nuevas de (b)–(e) de §16.5, más la simiente corta y la palabra de estado de las entradas que la necesitan. Entre llaves, lo que pone el texto: `{casa}` es «los de Alluquius», como en `concord_words`; `{persona}`, el nombre sin número (`plain_name`); `{tarea}`, `chore_words`; `{cultivo}`, el de `kSownCrop` («escanda», «cebada», «mijo», «panizo», «habas»). Lo que está *en cursiva* ya lo escribe el texto en otra pantalla y se copia tal cual (punto 2 de la prueba); lo demás es nuevo y **entra antes en su pantalla** (el parte, la ficha o `gente`), como pide §16.5. Las variantes de género van con barra (`agotada/agotado`): una sola se escribe.

**Criterios que he seguido.** La palabra del estado, con mayúscula y dos puntos; las causas en minúscula, sin punto final. Cada causa dice un hecho que la gente del castro vio o sabe (quién robó, nunca si no se sabe; el fuego, «de la quema», nunca un número de riesgo). Sin cifras: ni kilos, ni cabezas, ni noches, ni días (la regla de 0082; donde el texto ya da una cifra, como las cargas del montón, se queda en su frase y no se trae aquí). Las frases de confianza hablan desde la casa y del jugador de tú: el jugador tiene que leer qué hizo él. Las medí con 140 caracteres juntando el estado más largo con las dos causas más largas y nombres de nueve letras: la peor da 131 (comida de la casa), así que caben todas.

#### (a) Gente y En cama: solo la palabra del estado

Sin frases nuevas en las causas (son las líneas del parte), pero la línea tiene que empezar por un estado que se lea sin color:

| Entrada | Palabra del estado | Ejemplo |
|---|---|---|
| Barra · Gente | «Más que hace un mes:», «Menos que hace un mes:» o, si cambió pero el número es el mismo, «Los mismos que hace un mes:» | *Menos que hace un mes:* murió Ammia (calentura) · Reburrus se fue con su pareja |
| Ficha de persona · En cama | «En cama:» | En cama: *mal de pecho, grave* |

#### (b) Ficha de casa · Comida: qué la movió

La palabra del estado es el veredicto de siempre con mayúscula (*Justo para la siega*, *Se acaba a mediados de …*, *Vive al día*). Las causas, de lo que pasó en la casa en los últimos 60 días, la que más pesó primero:

| Suceso | Causa |
|---|---|
| 62, robo de su ganado | le robaron ganado · si el castro sabe quién: los de {fuera} se llevaron su ganado |
| 62 con lo devuelto (121, cerrado) | le devolvieron el ganado robado |
| 81, el fuego en su siembra | el fuego de la quema chamuscó su siembra |
| 95, sembró menos | *sembró menos {cultivo}: no le quedaba simiente* |
| Nacimiento en la casa | una boca más: ha nacido {persona} · si son varios: bocas nuevas en casa |
| Llegada por pareja (mudanza `kUnion` a la casa) | una boca más: ha llegado {persona}, con su pareja |
| 90, prestó | prestó a {casa} · si fue por la 900: prestó a {casa} porque se lo pediste |
| 90, dio sin deuda (`kNoReturn`) | dio a {casa}, donde no hay quien pueda trabajar |
| 90, le prestaron | le prestaron {casa} |
| 92, devolvió | devolvió lo que debía a {casa} |
| 901, lo apartado | abriste lo apartado y puso su parte |

Ejemplo: «Justo para la siega: le robaron ganado · prestó a los de Cloutius porque se lo pediste» (88 caracteres).

**Petición a Roi y Antía:** la causa que más mueve la comida de una casa es la **siega corta**, y no está en la lista de Roi. Si hay de dónde sacarla sin decir más de lo que sabe la casa (lo segado frente a lo que esperaba, que ya ve la previsión), propongo «la siega de {cultivo} le dio poco». Sin fuente en el núcleo, mejor no ponerla.

#### Simiente corta (Despensa · tarjetas)

Estado, la palabra de `state_word` con mayúscula (*Escasez*, *Justo por ahora*):

| Suceso | Causa |
|---|---|
| 95 | *sembró menos {cultivo}: no le quedaba simiente* |
| 90 con `kSeed`, se la prestaron | le prestaron simiente de {cultivo} {casa} (y la debe) |
| 90 con `kSeed`, la prestó ella | prestó simiente de {cultivo} a {casa} |

«(y la debe)» solo mientras la deuda siga abierta.

#### (c) Ficha de casa · La confianza cambió entre cierres

Estado: «Se fía menos de ti:» o «Se fía más de ti:» (también las que suben: el jugador tiene que ver lo que hizo bien). Las causas 7–10 son de Una vida y la 16 no se cuenta (P1399): sin frase.

| Causa | Sentido | Frase |
|---|---|---|
| 1 `kInsisted` | baja | volviste a la asamblea con lo que había votado en contra |
| 2 `kCommanded` | baja | mandaste a {persona} después de que dijera que no |
| 3 `kImposed` | baja | impusiste lo que había votado en contra |
| 4 `kHouseWell` | sube | la estación le fue bien: comió, durmió bajo techo y no la cargaste |
| 5 `kHouseBad` | baja | la estación le fue mal: {la razón del cierre: pasó hambre, sin techo en invierno, encargos, mandaste a su casa} |
| 6 `kCommandedKin` | baja | mandaste a {persona}, que es de su sangre |
| 11 `kFireOnYours` | baja | el fuego de la quema que mandaste saltó a su campo · o: prendió su cubierta |
| 12 `kLoanUnpaid` | baja | prestó porque se lo pediste y no le ha vuelto nada |
| 13 `kForgiveThanks` | sube | le perdonaron lo que debía porque tú lo pediste |
| 15 `kGoalMet` | sube | se cumplió la meta del año que elegiste |

Las causas 4 y 5 solo pueden salir en el último cierre; entre cierres, las demás. Si en el mismo tramo hay de las dos (sube y baja), manda el sentido del cambio total y van primero las causas de ese sentido. Ejemplo: «Se fía menos de ti: mandaste a Corollea después de que dijera que no · impusiste lo que había votado en contra» (105).

#### (d) Ficha de persona · Agotada o muy cansada

Estado: «Agotada:»/«Agotado:» o «Muy cansada:»/«Muy cansado:» (las palabras de `needs_note`). Causas de ayer y de la noche, la que más descanso quitó primero:

| De dónde | Causa |
|---|---|
| Franja dura de ayer, dos o tres franjas | ayer, {tarea} de sol a sol |
| Franja dura de ayer, una | ayer, {tarea} toda la mañana · o: toda la tarde |
| Sitio de dormir sin techo (los de `kSite` salvo «bajo tu techo», «en casa de parientes» y «en el castro viejo») | durmió al raso · durmió en la cabaña a medias · durmió en el abrigo |
| Frío de la noche | *aterida/aterido de frío por la noche* · *pasa mucho frío por la noche* |
| Sin fuego entero en su casa | sin fuego en casa por la noche |
| Vigía (media noche) | le tocó velar media noche |
| La noche fuera de una persecución (P1188) | pasó la noche fuera, tras el ganado robado |
| Salud | *tose* · *con calentura* · *convaleciente del mal de pecho* |
| Herida (57) | no se repone de la herida |
| Parida | recién parida |
| Sin causa de ayer (el cansancio que arrastra) | arrastra el cansancio de varios días |

«arrastra el cansancio de varios días» solo si ninguna otra causa de ayer sale: no es una causa más, sino la que queda. Ejemplo: «Agotado: ayer, segar de sol a sol · durmió al raso» (49).

#### (e) Ficha de casa · Sin fuego entero (y Pasa frío)

Estado: «Sin fuego:» (`kFireNone`) o «Fuego pobre:» (`kFirePoor`). Lo primero, siempre, es la leñera; lo segundo, por qué esa casa y no otra:

| De dónde | Causa |
|---|---|
| La leñera del castro no llega (`burn_wood`, siempre) | no queda leña en la leñera |
| Fuego pobre | quema leña verde o tojo, que se va en nada |
| Sin fuego por el temporal (`kNoFireStorm`) | el temporal la pilló sin leña seca |
| Sin fuego por falta de brazos (`kNoFireNoArms`) | *no queda nadie sano en casa para traer tojo* |
| La poca leña va por turnos | la poca leña va por turnos y esta noche no le tocó |
| La zona de leña sin gente | nadie va a por leña: {`zone_why_words`, p. ej. *en la siega no sobra nadie*} |

Solo dos: la leñera y la que explique esa casa (temporal, brazos o turno, en ese orden); el turno solo si ninguna de las otras. «nadie va a por leña: …» sustituye a «no queda leña en la leñera» cuando la zona de leña está pedida y sin gente, porque dice más. Ejemplo: «Sin fuego: no queda leña en la leñera · el temporal la pilló sin leña seca» (69).

**Pasa frío** (ficha de persona, la palabra que ya existe): «Pasa mucho frío por la noche: sin fuego en casa · duerme sin techo, la casa está a medias» (la segunda, si duerme en la cabaña a medias o al raso).

#### Lo que vigilo

- **Nada de «turno de noche», «estrés», «recursos» ni «moral»**: el registro es el del parte. «Meta del año» se queda porque ya es palabra del juego (0082).
- **Robo:** solo «los de {fuera} se llevaron su ganado» si el castro lo sabe (suceso 121); si no, «le robaron ganado». Lo mismo vale para el ladrón equivocado: si el castro acusó a otro, la causa no lo corrige.
- **Tojo, leña verde, panizo, escanda:** de época y de zona; no se cuela «maíz» ni «patata» al copiar cultivos.


### 16.10 Las dos causas que faltaban para DU12 (Roi, 25-12-2026; P1580–P1581; sin medir)

Con el texto de hoy, la partida de Uxía da 3–4 de 5. Estas dos cierran la 3 (la casa justa) y la 5 (el prestigio).

**La siega corta (P1580; ficha de casa y tarjeta de comida).**
- **Dato:** el suceso 12 `kHarvest` (casa, cultivo, kg segados), que ya existe, frente a **lo que esa casa esperaba de ese campo**: la siega por lo bajo de su propia previsión (`sown_floor`/`harvest_forecast` de su campo, el percentil bajo que ya usa la despensa). Es lo que la casa sabe (lo vio crecer, P1194); no se usa nada que ella no vea.
- **Cuándo sale:** si lo segado queda por debajo de esa raya baja. No mira 60 días como las demás: vale **desde la siega de ese cultivo hasta la siguiente**, porque es lo que explica una casa justa todo el año (en la partida, la siega del 31-VII y la casa justa en marzo). Pesa primero si es el único suceso del año que bajó su comida.
- **Frase (Iria, §16.9):** «la siega de {cultivo} le dio poco». Con dos cultivos cortos, «la siega le dio poco» (una causa, no dos).
- **Para Antía:** guardar en la memoria del texto (o de la despensa, que ya va al sobre) la raya baja de cada casa y cultivo el día antes de segar, porque la previsión es derivada y tras segar ya no dice lo que se esperaba. Si sale más barato, la alternativa honesta es comparar con el rendimiento normal del cultivo por hectárea sembrada (`crop_yield` de su campo sin la suerte del año, por debajo del 75 %): peor (no es lo que vio la casa), pero sin memoria nueva. Decide ella; las dos pasan el punto 2 de la prueba si la frase entra antes en `despensa <casa>`.

**Lo gastado de prestigio entre cierres (P1581; barra, Prestigio).**
- **Dato:** los sucesos 48 `kPrestigeSpent` del castro desde el último cierre (suceso 49), que ya existen con su causa (`prestige_code`). Lo que se lee al revés del registro, sin estado nuevo.
- **Frase:** «gastaste {n}: {la línea de las Novedades de ese día, corta}», la de más gasto primero, ≤ 2. Para la 10 (mandar): «gastaste 10: mandaste a {persona} después de que dijera que no» (la frase 2 de Iria en §16.9 c). Las demás causas, con la palabra de su Novedad (impusiste, abriste lo apartado, la quema que saltó).
- **Orden en la línea:** «Prestigio 50 · bajó: gastaste 10: mandaste a Reburrus después de que dijera que no · …» (lo gastado antes que el cierre, porque es lo que el jugador hizo y puede no repetir).
- **Para Antía:** una línea nueva en la ficha de mando (`command_text.cpp`) que también enseñe la pantalla del prestigio del texto, para que pase el punto 2 de `texto_porque`. Arregla además el fallo 1 de Uxía (las Novedades se pierden al cargar): esta causa ya no depende del parte.

**Métrica:** DU12a con la partida de Uxía: la 3 y la 5 dan no vacío en el día de la partida (con lo de hoy, 3 de 5 tienen causa; con esto, 5 de 5) y cada frase cabe en 140 caracteres.

---

## 17. Las muertes y los nacimientos con presencia, y la apertura de 60 segundos (Roi, 25-12-2026; mejoras 7 y 8; P1545–P1553; sin medir)

_Las mejoras 7 y 8 de `referencias-distancias.md` §4, escritas plano a plano para Antía, Xoán y Uxía. Todo es presentación de lo que el núcleo ya calcula o calculará con lo de §17.3; nada cambia reglas de economía, salvo dónde pasa la velada quien acompaña (P1546, P1548). Detalle, provisional (0020 §2). **La regla de siempre:** Unreal no compone frases; cada palabra en pantalla sale del texto (parte, avisos, fichas, tarjetas). Lo que necesito de Iria va en §17.4 (ella escribe en §12.7)._

**Lo que encontré al prepararlo, y cambia el coste:** el duelo de P854–P856 **está diseñado pero no programado** (no hay actividad `duelo` en `actividades.json` ni nada en la agenda ni en el texto). La mejora 7 se apoya en él, así que suma núcleo (§17.3).

### 17.1 Las muertes y los nacimientos con presencia (mejora 7; U3–U4)

**Objetivo y sensación.** Que una muerte se note en el castro sin abrir ningún panel: una casa quieta, la gente que se acerca a su puerta al caer la tarde, el aviso con su nombre. Y que un nacimiento se note igual de sobrio: alguien entra a ayudar, al día siguiente vienen los parientes. Es lo que nos distingue de *Manor Lords* (cada persona tiene nombre) y cuesta poco, porque casi todo son gestos que ya están en los 12 (estar, sentarse junto al fuego).

**Lo que no se ve nunca** (`CLAUDE.md`, contenido; Iria en `menus-campanas-revision-iria.md` S1.4 y §15.6): ni un cuerpo, ni el parto, ni el rito. Si quien muere es un niño, nada distinto: como nunca hay cuerpo, la regla es la misma para todos (P854).

**El hogar no se apaga (P1545).** La mejora 7 decía «el hogar apagado de una casa en duelo». Lo quito: choca con nuestra propia regla (P854: «el ganado y la lumbre no esperan», siguen el agua, la leña y la cocina) y con la base de Iria para el duelo («llanto contenido, voces bajas **y el fuego**», `sonido.md` §12 y §15.7). Un hogar apagado diría algo que no sabemos y que además contradice la simulación. **La señal es otra:** la casa quieta (nadie de ella trabaja fuera, las herramientas apoyadas en la pared) y la gente ante su puerta la primera tarde. Si Iria encuentra base para otra señal visible, entra (§17.4).

#### Guion de una muerte en El común

| Plano | Cuándo (del núcleo) | Qué se ve | Cámara | Suena (para Uxía) | Lee del núcleo |
|---|---|---|---|---|---|
| M1 · el aviso | Día D, el suceso `kDeath` (ya corta «seguir hasta aviso», `common_cuts`, `cut_code::kDeath`) | El aviso a la derecha con la línea del parte («muere Camalus, de 54 años, en Castrolandín…») | Nada se mueve solo; clic en el aviso vuela a la casa (como todos los avisos, `menus.md` §4.1) | Ningún sonido de interfaz (P847, `menus.md` §13: una muerte no lleva aviso sonoro; Uxía `sonido.md` §19, Iria §19.6); sin música (eso es de las muertes: la única música de la demo es la de la apertura, §17.2) | La línea del parte (bloque 3, `galsim_game_report_line`) y el sujeto (`who`) |
| M2 · quien falta | La noche de D | **Nadie muere a la vista** (P1547): la persona se quita de la escena de noche, dentro de su casa o fuera de cámara (el fundido lejos de DU3b); si cayó fuera (una herida en el choque), simplemente no vuelve con la partida | — | — | La lista de vivos de la foto del día siguiente |
| M3 · la mañana del rito | D+1, mañana: la casa con `duelo` en `fuera` (P855) | Los de la casa con edad de trabajo salen juntos por la senda, despacio, **con las manos vacías**, y se funden a unos 150 m del parapeto, fuera de cámara. **Sin destino visible** (cambio 2 de Iria a §3.6 ter: «fuera del castro» y nada más) | La de siempre; no hay escena | Pasos, nada más; el castro sigue con su ruido bajado en esa casa | `galsim_world_person_state` (actividad `duelo`, lugar `fuera`) |
| M4 · la casa quieta | D+1 tarde a D+3 (D+1 en siega, P854) | Los de la casa en `duelo`: sentados junto al hogar dentro o a la puerta si no llueve (gesto `sentarse_fuego`); las tareas fijas siguen (agua, leña, cocina, niños, el turno de pastoreo) con su gesto normal | — | Lo de `sonido.md` §15.7: llanto contenido de alguien de la casa, voces bajas, el fuego; sin música, cuerno ni plañideras | `duelo` en la foto; la ficha de la casa dice «de duelo» (P854) |
| M5 · la gente ante la puerta | D+1, velada | Los que se juntan (P1546, abajo) llegan andando, se quedan **de pie ante la puerta**, en semicírculo y sin fuego fuera; los de la casa a la puerta o dentro. Sin comida ni bebida a la vista (no es un banquete) | Si el jugador vuela a la casa, la de siempre; la reunión se ve desde la cámara del gestor sin acercarse sola | Pasos y voces que llegan a la puerta (§15.7), murmullo bajo; nada más | `galsim_world_person_state` (`reunirse` en `casa`) y `galsim_world_slot_house` (la casa del muerto); la bandera de casa en duelo (§17.3) para elegir el gesto de pie |
| M6 · la vuelta al trabajo | El día después del último de duelo | La casa vuelve a su trabajo; nada especial | — | — | El plan de ese día |

**Saltar:** no hay nada que saltar: no corta el tiempo más que el aviso (que ya existía) y todo pasa en el mundo, a la velocidad elegida.

**Quién se junta ante la puerta (P1546).** La velada del primer día de duelo (D+1), la agenda pone a `reunirse` en la casa del muerto (como una visita, §12.13 de `conversacion.md`) a:
1. **los parientes** de 14 años o más de las otras casas, con la misma regla de parentesco que la visita que viene (P1175: generaciones sumadas ≤ 4);
2. **una persona por cada otra casa** del castro que no haya mandado ya a un pariente: quien encabeza o, si no puede, el adulto mayor que pueda (Iria lo revisa, §17.4: su base son las visitas de los parientes).
Fuera: quien está en cama, de vigía, en una partida, en su propio duelo o con una criatura que no puede dejar (P505: va con ella si es lactante). Es solo la velada: **no se pierde trabajo** y el resto del duelo (D+2, D+3) siguen las visitas de Una vida que ya existen (P1175, `visitor_why::kDeath`). Si hay dos muertes en el castro el mismo día, cada casa va a la del pariente más cercano y la «una por casa» a la de más gente.

**En Una vida.** La misma reunión en el mundo; si tu persona es de la casa del muerto, la orden 600 sigue encima (P385): puedes ir a trabajar. Si eres de otra casa y te toca ir (pariente o la de tu casa), la agenda te pone en la puerta como a los demás y la rueda deja «seguir» o «hacer otra cosa». **Sin escena de corte nueva** (las tres de P1427 bastan para la demo).

#### Guion de un nacimiento en El común

| Plano | Cuándo | Qué se ve | Cámara | Suena | Lee del núcleo |
|---|---|---|---|---|---|
| N1 · quien ayuda | Día D del parto, tarde | La mujer que asiste (`AgendaSystem::birth_attendant`, ya existe) entra en la casa; la madre no sale en todo el día (`dias_parida`, P1285). Nada del parto | — | Nada fuera; dentro, lo de §15.6 de Iria si la cámara entra | `galsim_world_slot_house` (la casa de la madre para quien acompaña) |
| N2 · la línea | D | La línea del parte («nace Boutia, hija de …»). **No corta** el tiempo (como hoy); queda en las Novedades y en la crónica si entra | — | — | La línea del parte |
| N3 · los parientes | D+1, velada (P1548) | Los parientes de 14 o más de otras casas (la regla 1 de P1546, **sin** «una por casa») van a `reunirse` en la casa. Dentro si llueve; a la puerta si no, con la criatura envuelta en brazos de alguien de la casa, nunca de la madre al descubierto | — | Voces algo más altas que en el duelo; el llanto corto de la criatura (`sonido.md`, «Llanto», breve) | Como M5 |
| N4 · dentro (si la cámara entra) | D y D+1 | Lo de Iria §15.6: casa con poca luz, las mujeres que ayudaron, la criatura envuelta, la madre acostada y tapada. Ni sangre ni el cuerpo de la madre al descubierto | La del interior (vista Z o plano C) | El fuego, voces bajas | — |

**Si la criatura o la madre mueren** (`kChildbirth` o la criatura en sus primeros días): no hay visitas de nacimiento; pasa al guion de la muerte. En **Una vida**, la escena de corte «la vuelta tras algo grande» en su variante del parto (§15.3) ya cubre tu casa, y no se usa si la criatura muere (Iria §15.6).

**La línea en la crónica (P1549).** La crónica (R) es deseable en la demo (§2.3) y su tiempo fue a la mejora 3, así que la línea vive **donde el jugador ya mira**: el aviso (la muerte), las Novedades del parte y la ficha de la casa («de duelo» hasta su último día; P854). Si la crónica entra, las mismas líneas, sin frase nueva. Lo único que falta en el texto es «La casa de {cabeza} guarda duelo» (P854, sin programar).

### 17.2 La apertura de 60 segundos (mejora 8; U5)

**Objetivo y sensación.** La primera impresión: en un minuto, sin leer nada salvo un rótulo, el director sabe **quiénes** son (unas 30 personas con nombre y su ganado), **de dónde** vienen (el castro viejo a la vista), **a dónde** van (un cerro vacío de monte) y **qué tiene que hacer primero** (repartir los sitios de las cabañas). Y la cámara acaba exactamente donde empieza a jugar: sin corte entre «película» y «juego».

**Cuándo se ve (P1550).** Al empezar una partida nueva, tras la estampa de carga (S7); **nunca al cargar** una partida. **Se puede saltar siempre**, también la primera vez: Esc, Espacio o clic, con el rótulo «Saltar» desde el primer segundo; saltar funde en 0,5 s al plano A con la primera tarjeta. Ver la llegada otra vez: opción «Ver la llegada al empezar: sí/no» en Opciones (S13), «sí» por defecto.

**El núcleo, quieto (P1551).** La apertura cuenta el día de la salida (el día 0 de la partida) con la foto del núcleo de ese día: quiénes son (bloque 2: casa, sexo, edad), cuántas cabezas de cada especie lleva cada casa (bloque 1, el rebaño por casa), el tiempo de ese día de verdad (`galsim_world_weather`: si llueve, llegan mojados) y las obras que ya estaban empezadas (`· empezada antes de la salida`). **Es la única coreografía de la demo**: nadie sigue su agenda durante el minuto (DU3 no se mide aquí) y el tiempo del núcleo no avanza hasta la tarjeta.

#### Guion (El común)

| Plano | Dura | Qué se ve | Cámara | Suena (para Uxía) | Lee del núcleo |
|---|---|---|---|---|---|
| A0 · el rótulo | 0–4 s | Negro; una línea centrada: la frase de la salida del texto (por ejemplo, «28 personas suben al cerro a fundar Castrolandín; en Alto do Castro quedan …») y debajo la fecha y la estación de la cabecera del parte | — | El lecho de primavera entra desde el silencio; la música aún no | La frase de la salida, **sin** «Semilla …» ni «Escribe «ayuda»…» (§17.3) y la cabecera del parte (`ReportPart::kHeader`) |
| A1 · el castro viejo | 4–16 s | Alto do Castro con su silueta de §12.3 (anillo de tierra, conos de paja, humo); el grupo sale por su entrada con el ganado delante; los que se quedan, pequeños, a la puerta | Plano general fijo a unos 60 m de altura y 300 m, con un empuje lento | Ganado (sin cencerros, `sonido.md` §1), voces lejanas sin palabras, viento según el día; **entra el tema, bajo** (§17.2 bis) | La foto (gente y rebaños), el tiempo del día |
| A2 · la senda | 16–34 s (corte desde A1) | A media senda: pasa el grupo, casa por casa, con lo que lleva a cuestas (cestos, haces, aperos: §17.4), los niños, una criatura en brazos; el ganado conducido. Caras de lejos (LOD1), nadie habla a cámara | Travelling lateral bajo, a la altura de una persona y a unos 15 m, que acompaña el paso | Pasos sobre tierra y hierba, pezuñas, una voz que llama al ganado; el tema sigue debajo | La foto; la senda es la de `lugar_fuera` hacia su `destino` (`lugares_terreno.json`) |
| A3 · el cerro vacío | 34–48 s (sin corte) | La cámara se adelanta al grupo, sube y vuela hacia el cerro de Castrolandín: monte, tojo y brezo, la croa sin casas (o con lo empezado antes de la salida) | Vuelo en curva suave, subiendo de 2 a 80 m | El viento del alto; el ganado queda atrás; **el tema se apaga** antes de verse la croa vacía | Las obras de la foto; el monte por trozos y etapas (bloque 1) |
| A4 · la llegada y la primera noche | 48–56 s | El grupo llega a la croa y deja las cargas; la luz baja; fundido rápido a la **primera noche** (unos 3 s): los fuegos de los abrigos en la croa; fundido al alba | La cámara se posa **exactamente en el plano A** del gestor (cabeceo −10°, horizonte a la vista; §5.3) y ya no se mueve | Las cargas en el suelo; de noche, el fuego y el silencio | La foto; el alba ya es la foto del día 1 |
| A5 · la primera tarjeta | 56–60 s | Entra la interfaz (barra arriba) y la **tarjeta de colocar** del año 1: «La casa de … va a levantar su cabaña: ¿dónde?», con todas las casas debajo (`construccion.md` §5.8); los solares se marcan en la croa | Plano A; desde aquí, la cámara del jugador | El sonido de tarjeta de `menus.md` §13; el lecho sigue | La tarjeta de colocar (P1480, núcleo por programar) |

**La primera tarjeta es la de colocar, no la de la leña (P1552).** La mejora 8 decía «marcad dónde va la leña», pero se escribió antes de 0085: ahora la primera decisión que da el núcleo es dónde va cada cabaña (el día siguiente a la fundación, P1480), y además es la que se ve en el terreno al que acaba de llegar la cámara. Por eso la apertura incluye la primera noche y acaba al alba del día 1. **El orden de las tarjetas del día 1**, una cada vez: colocar → la asamblea de la fundación (con las metas del año, que van dentro) → la leña: si al cerrar la asamblea no hay ninguna zona de leña, la línea de ayuda de Zonas («marcad dónde va la leña», palabras de Iria) lleva al panel. Así las tres ideas de la mejora están, en el orden en que el juego las pide.

**Una vida (P1553).** Se elige la persona antes (S5). La misma llegada, más corta (**≤ 45 s**: A0, A1 corto, A2 y A3), y en vez de A4–A5 la cámara baja hasta **tu persona andando en el grupo** y entra en sus ojos sin corte (la primera persona por defecto, 0085 §4): los últimos 20 m hasta la croa ya los andas tú. La primera noche pasa como cualquier noche de Una vida y **el primer alba** (la escena de corte de P1427) es la mañana del día 1, saliendo del abrigo, porque aún no hay casa.

#### La música bajo el mundo (decisión [0089](../decisiones/0089-ronda-55-56-aportes-y-musica-de-la-apertura.md) §2, 56 a y b)

- **El mundo va siempre delante.** El tema entra **bajo** después del silencio de A0 (en A1), nunca tapa el ganado, el arroyo ni los pasos, y **se apaga en A3, antes de la croa vacía**: la primera noche, el alba y la primera tarjeta van solo con el mundo. En Una vida, igual, y apagado antes de bajar a tu persona.
- **Instrumentos y forma:** los de Iria en `sonido.md` §19.7 (voz sin palabras y caramillo, bordón con cuidado; pocas notas, una línea, ritmo libre, melodía nueva; nada de cuerno, tambor, lira, gaita ni sintetizadores). Licencia clara (CC0 o propia, en `licencias.md`).
- **En el códice:** una **convención del juego** (la banda sonora) con instrumentos **[RECONSTRUCCIÓN]** y melodía inventada; **no es licencia creativa** (Iria, tablón 26-12; `../codice/la-musica-de-la-apertura.md`).
- **Quitarla:** el volumen de «Música» en Opciones (S13), como cualquier pista; a 0, la apertura suena solo con el mundo y nada más cambia.
- **Métrica (PC, sensación):** DU14g: en la mezcla de A1–A2, el ganado y los pasos se oyen por encima del tema (Uxía lo comprueba con el director); el tema ya no suena al aparecer la croa.

**Coste, a ojo (por confirmar):** Antía, la 1 semana de la tabla (cámara por raíles o Sequencer, la coreografía desde la foto, saltar y el empalme con el plano A y con la primera persona); Xoán, sin objetos nuevos si están los de la mejora 1 (cestos y haces) y la silueta de Alto do Castro de U1, más el ganado andando en grupo (la locomoción de §15.1); Uxía, la mezcla de los cinco planos y **el tema de la apertura** (componerlo o buscarlo con licencia, pasarlo por Iria y fundirlo: unos días más, por confirmar; va en paralelo y no mueve U5).

### 17.3 Para Antía (lo que el núcleo ya da y lo que falta)

**Ya está:** el suceso `kDeath` y su corte en El común; las líneas «muere …» y «nace …» del parte; `birth_attendant`, `house_at` y `galsim_world_slot_house` (la casa donde está cada uno en cada franja); `dias_parida`; las visitas de Una vida (`draw_visitor`, `visitor_why::kDeath` y `kBirth`), cuya regla de parientes sirve para P1546; la frase de la salida en `TextGame::intro`; la cabecera del parte; el tiempo del día; la gente, los rebaños y las obras de los bloques 1 y 2; `lugar_fuera` con su `destino` en Alto do Castro.

**Falta (núcleo y texto; a ojo, por confirmar):**
1. **El duelo de P854–P856** tal como está en `un-ano-en-castrolandin.md` §3.6 ter (actividad `duelo` al final de `actividades.json`, la agenda leyendo los `kDeath` de ayer, el «no» seguro «de duelo» de las zonas, la línea «La casa de {cabeza} guarda duelo» y «de duelo» en `gente`; criterios D1–D3). Con su gesto en `gestos.json` (`validar_unreal.py` lo pedirá).
2. **La reunión ante la puerta (P1546) y la de los parientes tras un nacimiento (P1548):** la agenda, en la velada de D+1, pone `reunirse` en `casa` con la casa del muerto o de la criatura (el mismo camino que una visita: `visit_for`, `house_at`). Parientes bajando desde los antepasados (`Descendants`), nunca recorriendo a todos por persona (ADR 0029). Cambia la huella de oro de la fundación, como el duelo.
3. **La casa en duelo en la foto:** en `galsim_world_houses`, el último día de duelo de cada casa (0 si no lo está), para elegir el gesto de pie ante la puerta y la ficha. Cambia el tamaño de la estructura (`c_api_smoke.c`; `GALSIM_API_VERSION` si toca).
4. **La frase de la salida como pieza propia** (`galsim_game_intro` o una parte marcada), sin la semilla ni «Escribe «ayuda»»: los mismos bytes que el texto.
5. **La línea de la leña del día 1** (P1552): si el texto no tiene ya una ayuda de Zonas que sirva, una línea en `ayuda zonas` (palabras de Iria) que Unreal enseña como tercera tarjeta.
6. **Criterios en la nube** (en `galsim_agenda_criteria --duelo` o donde veas): J1–J3 de §17.5.

Mi cuenta a ojo: 1–1,5 semanas del núcleo (el duelo era lo grande) y la media semana de Unreal de la tabla para la 7; la semana de Unreal para la 8. Si el núcleo no llega a U3–U4, la 7 se queda en M1, M4 y la línea (el duelo solo), que ya se lee.

### 17.4 Para Iria (en tu §12.7; yo no escribo ahí)

1. **¿Una persona por casa ante la puerta** (P1546, regla 2), o solo los parientes (tu base de `sonido.md` §15.7)? Yo recomiendo una por casa: con 6–7 casas es el castro entero que se entera, y una muerte en un grupo de 30 lo es.
2. **Cómo están ante la puerta:** de pie, sin fuego fuera, sin comida, al caer la tarde. ¿Algo en contra o algo que añadir? ¿Hay alguna señal visible de una casa en duelo con base (el hogar apagado choca con P854 y con tu «el fuego»)?
3. **La mañana del rito:** salir con las manos vacías y fundirse a unos 150 m del parapeto. ¿Llevarían algo que se pueda enseñar sin afirmar ningún rito?
4. **La llegada:** qué llevan a cuestas (cestos, haces, aperos, simiente, ¿el fuego en un recipiente desde el castro viejo?), si el camino entre los dos castros estaría ya marcado, quién va delante (yo pondría el ganado con los del turno de pastoreo) y si los que se quedan salen a la puerta.
5. **Las palabras:** el rótulo de A0 (la frase del texto vale si te gusta), la línea de ayuda de la leña (P1552) y el rótulo «Saltar».

### 17.5 Métricas para comprobarlo

**En la nube (núcleo; sin medir):**
- **J1:** tamaño de la reunión ante la puerta: media 6–15 personas; ninguna con menos de 3 en un castro de 25 o más (50 partidas de 10 años).
- **J2:** nadie en la reunión que esté en cama, de vigía, en una partida o en su propio duelo: 0 casos.
- **J3:** la reunión no quita trabajo: K1–K11 y C1–C9 como antes del duelo (más D1–D3 de §3.6 ter).

**En el PC (DU13 y DU14 en §8):**
- **DU13a:** 0 personas que desaparecen a la vista (< 120 m de la cámara) al morir; **DU13b:** ≥ 90 % de los que el núcleo pone en la reunión están ante la puerta a mitad de la velada (como DU3a); **DU13c:** nadie de la casa en duelo con gesto de trabajo salvo las tareas fijas (registro de la capa frente a la foto); **DU13d:** el 100 % de las líneas de muerte, nacimiento y duelo en pantalla son bytes del texto (como DU12b); **DU13e** (sensación): en la partida preparada por Uxía, el director señala la casa en duelo sin abrir su ficha.
- **DU14a:** de «Nueva partida» (tras la carga) a la tarjeta de colocar, ≤ 60 s en El común y ≤ 45 s hasta tener el control en Una vida; **DU14b:** saltar deja el plano A con la tarjeta en ≤ 1 s; **DU14c:** la cámara acaba en la posición y el cabeceo del plano A sin salto (registro); **DU14d:** personas y cabezas en la senda = las de la foto del día 0; **DU14e:** p95 del fotograma ≤ 33,3 ms en A2 (todo el grupo y el ganado a 15 m; plano nuevo E de `CsvProfile`); **DU14f:** DU11 empieza a contar al acabar la apertura.

**J1 tras la primera medida (Roi, 25-12; P1584–P1586).** J1 falló 4 de 548, siempre con dos muertes el mismo día en casas distintas. No se rebaja el criterio: en un castro pequeño, nadie dejaría a una casa en duelo sola ante su puerta, y el jugador lo leería como desprecio sin motivo. **Reparto (P1584):** cada uno va primero a la puerta del muerto con quien tiene más parentesco; el resto, a la que tenga menos gente, hasta que cada puerta tenga al menos 3 (o todos los disponibles, si no llegan). J1 se queda igual. **Confirmo las dos de Antía:** la velada de fiesta también va a la puerta del muerto (P1585: el duelo pesa más que la fiesta, y una reunión de 0 no se entiende) y una muerte que parte su casa tiene una sola puerta, la de la casa donde vivía el muerto (P1586).

### 17.6 Riesgos

- **El duelo sin programar** es el riesgo grande de la 7: sin él, no hay casa quieta. Va antes que el arte.
- **Que la reunión parezca una fiesta** (mucha gente junta al caer la tarde): de pie, sin fuego fuera, sin comida, el sonido bajo. Si en la primera prueba se lee como fiesta, se quita la «una por casa» antes que tocar el resto.
- **Que la apertura sea lo más caro por segundo de la demo** (30 personas y su ganado a 15 m de la cámara): por eso A2 es un plano de rendimiento propio (DU14e). Si no llega, A2 se hace más lejos (40 m) antes que quitarlo.
- **Que A4 parezca un salto** al juntar la llegada y el alba: si el fundido de la primera noche se nota, se alarga a 5 s y A2 se recorta.
- **Que el orden de las tarjetas del día 1 abrume** (colocar, asamblea, leña): una sola a la vez y la de la leña solo si hace falta. DU11 lo dirá.

### 17.7 Provisionales (en `provisionales.md`) y pregunta

P1545 (el hogar no se apaga), P1546 (quién se junta), P1547 (nadie muere a la vista), P1548 (el nacimiento), P1549 (dónde va la línea), P1550 (cuándo se ve y saltar la apertura), P1551 (el núcleo quieto durante la apertura), P1552 (la primera tarjeta, la de colocar, y el orden del día 1) y P1553 (la apertura en Una vida). **Ninguna cambia el rumbo.** La 56 (música o solo el mundo en la apertura) está respondida: a y b, en [0089](../decisiones/0089-ronda-55-56-aportes-y-musica-de-la-apertura.md). Lo único que se aparta de la tabla de `referencias-distancias.md` §4 es el hogar apagado y la tarjeta de la leña como primera, y las dos por coherencia con lo ya decidido (P854 y 0085).

### 17.8 El duelo tras la QA 5 (Roi, 26-12-2026; provisionales P1587–P1594; sin medir)

_Responde a F1, F2 y E3 de `docs/qa/qa5-duelo-y-su-castro.md` y a las ideas de Uxía sobre el duelo. Todo de detalle (0020 §2): provisional, se enseña en la próxima demo. E1 y E2 (las frases) son de Iria; F1 lo programa Antía con la regla de abajo. **La idea de fondo:** el duelo de P854 está bien en El común (se ve en el parte, en `gente` y en la agenda); lo que falla es que en la casa del muerto, que es donde más debería notarse, el día sigue como cualquier otro. Una muerte en tu casa tiene que cambiar tu día desde el alba, y el castro tiene que callar lo que no toca._

**1. La mañana del rito va toda la casa (F1; P1587).** Hoy la madre se queda moliendo porque moler es tarea fija (P854). Pero M3 y §3.6 ter dicen «los de la casa con edad de trabajo salen juntos», y que la madre de la niña muerta muela mientras los demás salen se lee como un fallo, no como una regla.
- **Regla:** la mañana del primer día de duelo (`duelo` en `fuera`) va **toda la casa con edad de trabajo**, también quien tenía una tarea fija esa franja. Las tareas fijas de esa mañana **se corren a la tarde** de la misma casa (moler, agua, cocina) o, si no pueden esperar, las cubre otra casa como hoy (el turno de pastoreo pasa a la casa siguiente del turno; los niños, `mind_children` con la parienta de otra casa, regla c de P505). Una criatura de pecho va con su madre (P505). **Fuera** solo quien está en cama o herido (`no_strength`) y la vigía.
- **Por qué:** es una sola mañana, no cuesta comida ni cosecha (la siega ya tiene su regla de un día) y es la imagen que el jugador recuerda (M3).

**2. El duelo para también lo que se hace «mientras» (F1; P1588).** «Cuidar (Casa) + Hilar y tejer» durante el duelo: cuidar sigue (es fija), pero **lo que se suma a la franja** (hilar, tejer, cualquier tarea no fija que acompaña a cuidar o a estar en casa) **no**, igual que se para hilar solo. En la velada del primer día, nadie de la casa hila: está a la puerta o dentro, con la gente.

**3. En Una vida, la muerte de los tuyos se sabe al alba (F2; P1589).** Hoy la niña desaparece de la lista de la mañana y la madre se entera por la noche. **Regla:** la muerte de alguien de tu casa o de tu familia de primer grado (hija, hijo, pareja, padre, madre, hermanos) **se cuenta en el momento en que la sabrías**: si ocurrió de noche o al alba, en la línea del alba y cortando el tiempo antes de la mañana; si ocurrió durante el día con tu persona en casa, en esa franja. La noche ya no la repite (como el parto, P1285). **Sin aviso de enfermedad previo:** una criatura de pecho que muere de unas fiebres en una noche es lo que pasaba (la mortalidad infantil de fondo no avisa) y no inventamos una enfermedad que el núcleo no tiene; lo que sí hace falta es que la línea del alba diga cómo («tuvo fiebre por la noche y ya no despertó», palabras de Iria, con la causa contada de ADR 0030).

**4. La mañana del rito en Una vida (F2 e idea de Uxía; P1590).** El primer día de duelo, si tu persona es de la casa:
- **El alba lo dice:** «Hoy los tuyos salen fuera del castro con la primera luz.» (idea de Uxía; palabras finales de Iria) y «Se espera de ti:» dice el duelo, no moler (sale de la regla 1).
- **La elección:** la rueda da «ir con ellos» (por defecto, `seguir`) o «hacer otra cosa» (la orden 600, P385). Es la decisión de §3.6 ter («volver al campo al día siguiente es una decisión»).
- **Su coste, solo en palabras para la demo:** si tu persona trabaja en vez de ir, por la noche alguien de tu casa lo nota con una línea («Nadie te ha dicho nada, pero te han echado en falta.», Iria). **Sin efecto en números** por ahora: no hay aún confianza persona a persona dentro de la casa, y no inventamos un sistema para una línea. Si la demo pide más, se mide un pequeño coste de ánimo después.

**5. La casa en duelo calla (F2 e idea de Uxía; P1591).** Mientras **la casa de tu persona** guarda duelo (sus días de duelo, no solo la velada), y en la franja en que tu persona está **ante la puerta de otra casa en duelo**:
- **No salen** las charlas de chisme (tema 8), de obra (tema 4), de asamblea (tema 5), de pleitos ajenos (tema 10) ni la velada de «un día sin nada» (P949) con su chisme; **ni se ofrecen compromisos de trabajo** para otra casa («Mañana iré a echarles una mano»).
- **Sí salen:** lo de la propia muerte (tema 3: el consuelo, quién ha venido), las peticiones de los tuyos (tema 9), el hambre o un enfermo (tema 2) y lo de un robo a tu casa (10g): lo que no puede esperar.
- **La velada de la puerta se dice por lo que es:** «Ante vuestra puerta están Reburrus, Alluquius y siete más: han venido por Reburra.» (Iria), en lugar de la lista con «(Reunirse)». Si tu persona es de otra casa y está ante la puerta: «Estás ante la casa de Vecius, con los demás: ha muerto Reburra.».
- **Sonido:** es lo que pide Uxía para U5 (voces bajas, `sonido.md` §15.7): el texto y el sonido dicen lo mismo.

**6. `casa` y la ficha lo dicen (F2, E3; P1592, P1593).**
- En Una vida, `casa` añade «En tu casa guardáis duelo por {nombre} hasta el {día}.» los días de duelo.
- En El común, **la ficha de la casa** (la cabecera de `despensa <casa>`, que es lo que abre quien juega, y el panel de la casa en Unreal) dice «· de duelo hasta el {día}» tras «N personas», como `gente`. La línea de `gente` sigue. Así M4 y §17.1 («la ficha de la casa dice «de duelo»») se cumplen en las dos.
- `hoy` dice dónde se reúne la velada: «Velada: Reunirse 9 (ante la casa de Vecius)».

**7. Tu propia familia, sin número (idea de Uxía; P1594).** En Una vida, la familia de primer grado de tu persona y los de su casa **nunca llevan el número** fuera de `--pruebas`, aunque haya otra persona con el mismo nombre en el castro: «tu pequeña», «tu madre» ya dicen quién es. El número sigue para los demás (calidad 0082).

**Métricas (para Antía; sin medir):**
- **D4:** 0 personas de la casa en duelo con edad de trabajo y sin cama que no estén en `duelo` `fuera` la primera mañana (50 partidas de 10 años, `--duelo`).
- **D5:** 0 franjas de duelo con una tarea no fija sumada (hilar, tejer…).
- **D6** (Una vida, `--charla`): 0 charlas de los temas 4, 5, 8 y 10, ni veladas de P949, a una persona cuya casa guarda duelo; 0 compromisos de trabajo ofrecidos en esos días.
- **D7** (Una vida): en el 100 % de las muertes de la casa o de primer grado, la línea sale el día de la muerte (alba o franja), nunca solo por la noche.
- **J3 de nuevo:** la regla 1 corre la molienda a la tarde; K1–K11 y C1–C9 deben seguir cumpliendo.

**Riesgos:** que correr las tareas fijas a la tarde deje alguna sin hacer (la molienda de una casa de dos): si D4 obliga, la molienda de ese día la cubre la parienta de otra casa antes que dejar a nadie en casa. Que callar las charlas deje días mudos en Una vida: es lo que debe pasar en una casa en duelo, y la noche ya dice «En tu casa guardáis duelo».

**Para Antía:** F1 con P1587–P1588; F2 con P1589–P1594 (la noche que ya no repite la muerte contada; `night_by_chat` y `draw_evening` leen el duelo de la casa); D4–D7. **Para Iria:** las frases entre comillas de 3–6.

---

**J1 y D4 tras la segunda medida (Roi, 26-12; P1625–P1627).** No se toca la regla en ninguno: los dos fallos son casos en que la regla ya hace lo único sensato. **J1 (P1625):** los 2 de 546 casos caen el día de otra muerte, con todos los disponibles ya repartidos; llegar a 3 exigiría sacar a alguien de cama o vaciar la otra puerta, y eso se leería peor. Se juzga salvo esos días (allí, «van todos los que pueden»). **D4 (P1626):** la casa sin nadie de fuera que cuide a sus niños deja a uno con ellos; dejar criaturas solas sería peor y P505 manda. Se cuenta aparte, con tope ≤ 1 de 1 000; la noche puede decirlo («X se quedó con los niños»), si Iria da la frase. **Corte al alba en Una vida (P1627):** entra, pero solo si el muerto es de su casa o pariente cercano: es justo el momento en que el jugador quiere decidir qué hace su persona ese día; con toda muerte del castro cortaría demasiado (CH12) y perdería peso.

### 17.9 Revisión de las frases de §17.8 (Iria, 26-12-2026)

_Sin veto. Criterio: castellano sobrio, sin giros de otra época, y no afirmar del rito más de lo que se sabe: cómo enterraban los castreños es en gran parte desconocido [DEBATIDO]: hay muy pocos enterramientos de la Edad del Hierro en el noroeste, y el texto solo dice que la casa sale y vuelve, nunca qué hace fuera._

- §3 «tuvo fiebre por la noche y ya no despertó»: **vale tal cual** si la causa contada (ADR 0030) son unas fiebres; para las demás causas, la misma forma con su causa, sin palabras médicas («se ahogó», «no pudo respirar» no; «se quedó sin fuerzas y ya no despertó», sí).
- §4 «Hoy los tuyos salen fuera del castro con la primera luz.» → **«Hoy los tuyos salen del castro con la primera luz, por {nombre}.»** (sobra «fuera»; nombrar al muerto dice a qué salen sin describir el rito).
- §4 «Nadie te ha dicho nada, pero te han echado en falta.»: **vale tal cual.**
- §5 «Ante vuestra puerta están Reburrus, Alluquius y siete más: han venido por Reburra.»: **vale tal cual** (con un solo nombre, «está {nombre}: ha venido por {muerto}»).
- §5 «Estás ante la casa de Vecius, con los demás: ha muerto Reburra.» → **«Estás ante la casa de Vecius, con los demás, por Reburra.»** La muerte ya se contó; repetir «ha muerto» cada velada suena a parte.
- §6 «En tu casa guardáis duelo por {nombre} hasta el {día}.»: **vale tal cual.**
- §6 «· de duelo hasta el {día}»: **vale tal cual** (mismo formato de fecha que `gente`).
- §6 «Velada: Reunirse 9 (ante la casa de Vecius)»: **vale tal cual.**
- §7 «tu pequeña», «tu madre»: **vale tal cual.** «Tu pequeña» solo para criaturas de menos de unos 7 años; después, «tu hija»/«tu hijo».

## Fuentes de las licencias (consultadas el 19-12-2026 desde la nube; ninguna es el texto oficial)

- Megascans gratis otra vez: [CG Channel, 11-2026](https://cgchannel.com/2026/11/epic-has-made-megascans-free-again-for-good-this-time), [Digital Production, 13-11-2026](https://digitalproduction.com/2026/11/13/quixel-megascans-free-again), [80.lv](https://80.lv/articles/entire-quixel-megascans-library-now-available-for-free/). **Falta leer** la licencia estándar de Fab en fab.com.
- MetaHuman bajo el EULA de Unreal desde la 5.6: [CG Channel, 4-6-2025](https://www.cgchannel.com/2025/06/you-can-now-sell-metahumans-or-use-them-in-unity-or-godot/); la página oficial (`metahuman.com/license`) pide iniciar sesión y `unrealengine.com` no abre desde la nube. **Falta leer** el EULA en el PC.
