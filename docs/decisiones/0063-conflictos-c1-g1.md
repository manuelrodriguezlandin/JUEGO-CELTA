# 0063 · Plan técnico de C1 + G1: conflictos, robos, defensa mínima, agravios y vecinos simplificados

- **Estado:** aceptado (17-12-2026) con la revisión de Roi (§8, P659–P664). Etapas 1 (§9), 2 (§10) y 3a (§13) hechas; encargos de la 3a en §11 y de la 3b en §12 (Roi, 18-12); las demás, pendientes.
- **Base:** `diseno/conflictos.md` §11–§12, `diseno/guerra.md` §9.1 y sus W, decisión 0060 (orden de programación: tras el mando), `historia/castros/vecinos-de-castrolandin.md` §2 y §2.1, ADR 0062 (mando).

## 1. Sistemas (todos registrados detrás de `PrestigeSystem`, apagados y sin estado hasta encenderse: ninguna huella de antes cambia)

1. **`NeighbourSystem` (`neighbours.hpp`, `data/vecinos.json`).** Un registro agregado por vecino (Alto do Castro, Meira, Xinzo, Montesandeu, Castroloureiro y «los de fuera»): tamaño, hambre (de su año agrícola, sin simular a su gente), fama, parentesco, recelo, postura y ganado robado con su dueña anotada (P467). Un paso al día por vecino; la noche del robo, sorteo con su flujo (`NGHB`). No escribe en nadie: deja `theft_tonight()` para el siguiente.
2. **`ConflictSystem` (`conflicts.hpp`, `data/conflictos.json` y `data/guerra.json`).** El objeto conflicto (ids densos que no se reutilizan, guardado y en la huella), M0–M3 por vencimiento (agenda de vencimientos como la demografía, 0029), desenlaces, factores, recelo y olvido, agravio de una vida, compensaciones, y lo de G1: postura, plan por papeles, persecución y choque resuelto (flujo `CNFL`). Los disparadores se leen **del registro del día y del estado de los otros por casa o por sitio**, nunca persona contra población (0041): sucesos de las zonas en sitios compartidos (vecinos §2.1), dilema 202, fiestas de la agenda, herencias (muertes del día), quema que se escapa (cuando llegue M1) y el robo del vecino.
3. **Quién ejecuta qué (nadie escribe en otro sistema):** la comida lee `transfers(día)` (cabezas y kcal que cambian de casa) al día siguiente, como `delivered_kcal`; la agenda lee `defence_view()` al empezar el día (vigía, ganado junto a las casas, «En peligro», los que salen) con su propósito de azar nuevo; las necesidades leen `wounds()` (días en cama y rendimiento); la demografía mata con `kill(…, death_cause::kViolence)` (causa nueva, restada del fondo como P403); el prestigio gasta con `can_spend` + suceso 48 (zanjar = causa 5, ya reservada; mediar, defensa y convite, causas 6–8 nuevas).

## 2. Datos

- `data/conflictos.json` (§11.5: parámetros, causas, desenlaces, factores, compensación, violencia), `data/vecinos.json` (registros de Iria con `certeza` y `fuentes`; Alto do Castro lee su tamaño de la población simulada) y `data/guerra.json` (postura, papel, robo, persecución, choque, pedir ir). **Heridas en `guerra.json`** (`herida`; cambiado en la etapa 1 para no tocar el cargador ni la huella de los datos de las necesidades: `NeedsSystem` las leerá de ahí en la etapa 4). Cada uno con su cargador, su lista gemela en `validar_datos.py` y su caso en `test_robustness.cpp`. Códigos densos y fijos, solo se añaden.

## 3. Órdenes (libres hoy; no chocan con 720–749 del monte ni con 750–759 del mando)

- **800–809, G1:** 800 postura, 801 papel, 802 perseguir, 803 encuentro (reservados 804–809).
- **820–829, El común:** 820 mediar, 821 pagar, 822 convidar, 823 plantarse, 824 zanjar (`can_spend(…, kFollowed)`), 825 mandar acatar (el precio de 750), 826 pedir a un vecino que medie, 827 dejarlo correr. En Una vida las veta el modo (`kNotInMode`), salvo mediar con sitio.
- **830–839, Una vida (persona, del día que se vive, como 600–619):** 830 testificar o callar, 831 ponerse de parte, 832 pedir perdón, 833 ofrecer pagar, 834 vengarse.
- **Asamblea 113** «compensar, deslindar o apartar» (al final de `asamblea.json`; el conflicto como parámetro). «Pedir ir»: tema nuevo de la 603 (`approach_code` al final).

## 4. Sucesos (52–69 reservados para esta línea; el último hoy es 51)

52 conflicto abierto · 53 paso de momento · 54 conflicto cerrado · 55 compensación · 56 intervención (con el «no» de zanjar) · 57 herida · 58 agravio de una vida · 59 venganza · 60 boda con un vecino · 61 mediación de un vecino · 62 robo · 63 persecución · 64 choque · 65 postura · 66 pedir ir. Motivos de mudanza nuevos al final de `move_reason`.

## 5. Etapas (cada una compila, pasa sus pruebas y se integra)

1. Datos, cargadores, validador y robustez (sin lógica).
2. Vecinos y robo sin jugador: ganado que cambia de dueño, detección, aviso; postura «Atentos» y «En peligro» en la agenda.
3. Conflictos sin jugador: causas, momentos, desenlaces, compensaciones, recelo y olvido (CF1–CF5 con `galsim_conflict_criteria`).
4. Persecución y choque, heridas y muerte violenta (W3, W4, W10, W14).
5. Intervenir en El común con el mando (zanjar, mediar, mandar acatar) y la propuesta 113.
6. Una vida: órdenes 830–834, agravio de una vida, pedir ir.
7. Texto (`cuentas`, `cuenta`, `zanjar`, `postura`, `plan`, `perseguir`…), guion `conflictos.txt` con su `texto_*` y `*_guardar`, demo.

## 6. Criterios y coste

- `galsim_conflict_criteria --comprobar`: CF1–CF21 (`conflictos.md` §12) y W1–W15 (`guerra.md`), salvo W9 (Unreal).
- Coste: ≤ 100 ns por persona-día con los vecinos dentro (CF14, CF20), medido con `galsim_bench --perfil --conflictos` y añadido a la tabla de 0041.

## 7. Huecos que resolveré con la regla más simple (provisional) salvo que Roi diga otra cosa

- El ganado aún no tiene sitio de noche: todo cuenta «junto a las casas» (lo dice §9.1). No hay pastor que duerma con el ganado ni perros: esos factores valen ×1.
- Sin Luchar ni Lanzar: la fuerza usa el nivel de caza (§9.1.3).
- **Imponer (R9e) no se usa nunca** con el núcleo de hoy (ADR 0062): no afecta a C1, pero si Roi cambia cuándo pierden las casas una votación, puede cambiar la propuesta 113.

## 8. Revisión de Roi (17-12-2026)

- **El plan cuadra** con `conflictos.md` §11–§12 y `guerra.md` §9.1: los tres sistemas, quién lee a quién, los rangos de órdenes y sucesos y las siete etapas. No sobra nada.
- **Los dos huecos de §7, aceptados como provisionales:** el ganado «junto a las casas», con la casa robada sorteada por cabezas (P660); la fuerza por el nivel de caza, con los de un vecino (sin personas) sorteados 2–5 (P661).
- **Imponer:** se queda en «Mandas» y su sitio es la **propuesta 113**: las dos casas del pleito y sus parientes son partes, votan por su interés y ni la confianza ni tu voz las mueven (P659). Toca la asamblea en la etapa 5; R9e se mide ahí, con el criterio nuevo **CF22**.
- **Lo que faltaba:** Castrovite en `vecinos.json` y «los de fuera» como cuatro registros (P664); causas de prestigio 6–10 (P662); órdenes 800–803 en la etapa 4, no en la 7; el motivo «conflicto» de quien se acerca en la etapa 6; los cortes de tiempo en la 7 (P664).
- **Criterios:** CF7 sin fisiones en C1, CF8 = W6, W2 con «Atentos» y en qué etapa se mide cada uno (P663).

## 9. Etapa 1 hecha (17-12-2026): datos, cargadores, validador y robustez

- **Cargadores** en `conflict_data.hpp`/`conflict_data.cpp` (solo datos; ningún sistema los lee aún): `load_neighbours(ruta, yacimientos)`, `load_conflicts`, `load_war`, cada uno con su huella de datos (`fingerprint`) para que una partida rechace otros datos cuando haya estado. Códigos densos y fijos con sus tablas de ids (`kNeighbourIds`, `kConflictCauseIds`, `kConflictOutcomeIds`, `kConflictFactorIds`, `kStanceIds`, `kRoleIds`, `kWoundIds`) y gemelas en `tools/validar_datos.py`; 141 parámetros con nombre en `kNeighbourParameters`, `kConflictParameters` y `kWarParameters` (gemelas `NEIGHBOUR_`, `CONFLICT_` y `WAR_PARAMETERS`).
- **`vecinos.json`:** diez registros (Alto do Castro simulado, con sus fases de `yacimientos.json`; Meira, Xinzo, Montesandeu y Castroloureiro con fases Hierro II–fase final como [RECONSTRUCCIÓN]; Castrovite, escala C, sin yacimiento aún; cuatro grupos de fuera) y Sebil como `ruina`. Rumbos de Iria corregidos (Meira 210°, Castroloureiro 21°, Sebil 147°).
- **`conflictos.json`:** causas y desenlaces con el reparto por escala que suma 1, factores sobre desenlaces conocidos, compensación por peso, violencia por escala y los parámetros (zanjar, mediar, agravio, propuesta 113 de P659).
- **`guerra.json`:** posturas, papeles, heridas y parámetros del robo (sorteo por cabezas, P660), persecución, choque (caza 2–5 de los vecinos, P661) y pedir ir.
- **Reservas** (sin efecto, ninguna huella cambia): órdenes 800–803 (+804–809), 820–827, 830–834 (+835–839) fuera de `is_designed` (el mundo las sigue rechazando como desconocidas); `kSettleProposal = 113` fuera de `is_proposal`; sucesos 52–66 (+67–69); `death_cause::kViolence = 5`; causas de prestigio 6–10 (P662), con `prestige_code::kCauses` aún en 6 porque dimensiona la cuenta guardada: crece en la etapa 5 con la sección añadida al final.
- **Provisionales míos sin número de diseño** (equilibrio, para que Roi los cambie si quiere): peso típico de cada causa, recelo que deja cada desenlace, variación del hambre del vecino (15), rendimiento e infección de las heridas, edades de «aviso», y el golpe de A en 80,5 % para que el reparto de P599 sume 1.

## 10. Etapa 2 hecha (17-12-2026): vecinos y robo

- **`NeighbourSystem`** (`neighbours.hpp`), registrado el último, detrás del prestigio; apagado y sin estado salvo con `FoundingOptions::neighbours` (por defecto `false`; necesita la comida): ninguna huella cambia. Un registro por vecino (tamaño, hambre del año agrícola de la comarca más su variación sorteada cada 1 de octubre, parentesco, fama, recelo, cuentas abiertas, último robo); Alto do Castro cuenta su gente simulada una vez al mes. Flujo `NGHB`: uno al día para los intentos (vecinos por código) y uno por vecino y noche para el robo.
- **El robo:** probabilidad al día de su clase (emparentado; comarca con el tope repartido entre los cercanos; «los de fuera» con una tasa para todos, Castrovite incluido) × hambre, cuentas, estación, parentesco, fama y postura. La casa se sortea con el flujo del vecino por cabezas enteras (vacas ×3, ovejas y cabras ×1; P660): sin ninguna, no hay robo ni suceso. Ladrones 2–6 (nunca más que el 22 % de su tamaño), detección 30 % + los puntos de la postura; si los oyen, se llevan la mitad. Suceso 62 `kCattleTheft` (`TheftValue`); lo robado queda con su casa dueña (`stolen()`, P467). **Nadie escribe en otro sistema:** la comida resta las cabezas a la mañana siguiente (`FoodSystem::set_neighbours`) de la parte de la persona que da nombre a la casa, antes de repartir las de los muertos (el total de la casa nunca baja de cero).
- **«Atentos»:** gancho de prueba `set_test_stance` (suceso 65) hasta la orden 800 (etapa 4). Aún no toca la agenda (vigía al anochecer, −10 % de pasto, coste de confianza): llega con la orden 800. «En peligro» solo con el aviso de la etapa 4.
- **Matiz 1a (P667):** los cercanos (escala B, Alto do Castro incluido) se roban entre ellos con las reglas de siempre (`robo_entre_vecinos` 0,1 al año por par, ×0,5 entre parientes, ×2,5 con hambre, ×1,3 en otoño e invierno), cada par con su parentesco y su recelo (guardados; el parentesco de un par empieza en el menor de los dos con nosotros, provisional sin cifra de Iria). Suceso 62 con sujeto 0 (noticia). El desenlace (§5.2 B) es de la etapa 3; el retraso por distancia, de la 7.
- **Datos nuevos:** seis parámetros en `vecinos.json` (hambre por clase de año, primavera y siega; robos entre vecinos) y, en `guerra.json`, la secuela de cada herida y la infección del corte (P665, P666; los usa la etapa 4). Roi (P665): peso del robo 2 si es una cabeza menor (`peso_cabeza_menor`), venganza con el peso de su origen (`peso_del_origen`, mínimo 3), «aviso» desde los 14.
- **Medido** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`): W1 emparentados 0,021; cada cercano 0,11–0,13; los de fuera juntos 0,42; W13/W2 «Atentos» ×0,40 en robos con éxito; W4 0 de 2 440 muertes (sin choques aún); noticias 2,2 al año (CF23 1–3). **No cumple:** los cuatro cercanos juntos dan 0,50 (≤ 0,4): el tope se aplica a la tasa base y la estación (×1,15 de media) y el hambre lo suben; arreglo propuesto a Roi, tope 0,32 o aplicar el tope después de los multiplicadores. Con partidas de 50 años las tasas bajan (0,17 los cercanos) porque **el ganado de la comida se acaba**: sin vecinos, de 48 ovejas y cabras a 7 en 20 años (las vacas, −40 %), y con robos sin persecución ni reclamación, las vacas caen a 2–4. Lo primero es de la comida (H1.5) y no de esta etapa; lo segundo se corrige con la persecución (etapa 4) y la reclamación (etapa 3).
- **Coste:** 8–9 ns por persona-día en la fundación (10 años, 69 vivas con Alto do Castro; `galsim_bench --fundacion --perfil --conflictos --mando --zonas --years 10`): dentro de CF14 (≤ 100), por encima de CF20 (≤ 5, solo vecinos).
- **Revisión de Roi (P681–P684):** tope de la comarca 0,30 sobre la tasa base (0,075 cada cercano), antes de los multiplicadores; CF20 ≤ 15 ns; el parentesco de un par se queda con la regla del menor (el de Alto do Castro con otro vecino es el de ese vecino con nosotros: con Alto en 90 da lo mismo); los robos sin persecución no se tocan (W17, etapa 4). Medido con el tope nuevo (200 partidas de 10 años): cada cercano 0,083–0,103, los cuatro juntos 0,378, **CF17** un cercano con hambre ≥ 60 roba ×3,17 lo de sin hambre (pide ≥ 1,5), fuera 0,41, W13/W2 ×0,40, noticias 2,2; todo cumple.

## 11. Etapa 3: encargo (Roi, 18-12-2026; provisionales P709–P721)

**Para qué:** que un robo tenga consecuencias sin el jugador: la casa robada reclama, el vecino devuelve, paga, jura, se pelea o deja de hablarse, y eso cambia su fama, el recelo y los robos siguientes. Es también el primer freno al vaciado de las vacas con vecinos (0067 §6.5: hoy, 31 % por boca a 50 años). **Sin órdenes nuevas:** intervenir es de la etapa 5, y perseguir, de la 4.

**Dos entregas (P720),** cada una compila, pasa sus pruebas y se integra:
- **3a, el robo y la reclamación** (esta sección): el objeto conflicto con sus momentos, los conflictos de robo (con nosotros y entre vecinos), la venganza que abre una represalia, la mediación de un vecino, la fama, el recelo y el olvido.
- **3b, las causas de dentro** (después): ganado en lo ajeno, lindes, obra eludida (dilema 202), injurias en fiestas, herencia y leña o caza en lo ajeno, con los disparadores de `conflictos.md` §4.1, escala A y B con Alto do Castro, y los desenlaces de A (apartar y «se va», con `move_person` y un motivo nuevo). Usa el mismo objeto sin cambiarlo. Criterios: CF1, CF2, CF3 (columna A), CF4, CF7 y CF19. **Encargo en §12.**

### 11.1 Qué programa la 3a

1. **`ConflictSystem`** (`conflicts.hpp`), registrado **el último**, detrás de `NeighbourSystem`. Apagado y sin estado salvo con `FoundingOptions::conflicts`, que por defecto es `false` y necesita los vecinos: ninguna huella cambia. Usa el flujo `CNFL`. Objeto conflicto con id denso y en la huella: partes (casa nuestra o código de vecino; o dos vecinos), escala, causa, peso, suceso de origen, momento, día del vencimiento (agenda de vencimientos, 0029), testigos, cabezas en juego por especie y desenlace.
2. **M0, la mañana después de un suceso 62 con cabezas.** Con sujeto ≠ 0, la casa robada reclama al vecino. La escala es la del vecino (B: los cercanos y Alto do Castro; C: Castrovite y los de fuera). El peso sigue P665: 2 si es una sola cabeza menor; 3 si hay alguna vaca o dos cabezas o más. Con sujeto 0, el conflicto es entre los dos vecinos (P667). Un robo con 0 cabezas no abre nada. Tope: `conflictos_abiertos_max` (2) por vecino; un tercer robo se suma al conflicto abierto más antiguo con ese vecino, con el peso mayor (P714).
3. **M1–M3** con los plazos de `conflictos.json`. Sale lo de `conflictos.md` §5.1: en M1, se apaga, arreglo o sigue; en M2, compensación, juramento, mediación de un vecino o sigue; en M3, pelea (represalia) o ruptura. **Los pesos base de cada paso se calibran** para que el total, con los factores encendidos, dé §5.2 (CF3), con el desafío (C2) sumado a «se apaga» (P709). Factores de la 3a:
   - parentesco (≥ `parentesco_alto`);
   - testigos (P710);
   - hambre del vecino ≥ `hambre_umbral`;
   - reincidencia (`reincidencia_anios`);
   - audaz o prudente: el carácter de quien encabeza la casa robada;
   - invierno y lejos.
   
   La fuerza espera a la etapa 4.
4. **Qué mueve cada desenlace de un robo** (P711; lo robado sigue en `stolen()` con su casa dueña hasta el cierre):

| Desenlace | Cabezas | Fama ante ese vecino (P712) | Además |
|---|---|---|---|
| Se apaga | No vuelve nada; lo robado pasa a ser suyo | −10 | Recelo 10 |
| Arreglo | **Vuelve todo** lo robado | +10 | — |
| Compensación | **Vuelve todo** y **1 cabeza menor más** por la ofensa (`compensacion_robo_menores`, nueva, 1; [RECONSTRUCCIÓN], analogía lejana con Tácito, *Germ.* 12; Iria, 18-12, biblia `cooperacion-y-conflicto.md` §9.4 bis) | +10 | Recelo 5 |
| Juramento | No vuelve nada | 0 (reclamamos) | Recelo 15 |
| Pelea (represalia) | **Vuelve la mitad**, redondeando hacia arriba (`devolucion_pelea`, nueva, 0,5) | +10 | Recelo 40; abre la venganza del vecino (P715) |
| Ruptura | No vuelve nada | −10 | Recelo 70; su cuenta sigue abierta 1–3 años, con el robo ×`robo_cuentas` (P714) |

5. **La venganza** (P715). La pelea de un robo es una represalia: los de la casa robada y sus parientes van a por lo suyo. Abre un conflicto del vecino contra nosotros, de causa venganza y peso máx.(3, el del origen), con los mismos momentos y proporciones. Si acaba en **compensación**, pagamos lo de §5.5 (peso 3: 1 vaca; sin vacas, 2 cabezas menores). Paga la casa que fue; si no le llega, sus casas parientes (`parentesco_casa_pariente`); lo que falte queda sin pagar, con el suceso 55 que lo dice y +10 de recelo (P721). Si acaba en **pelea**, el vecino hace un intento de robo fuera del sorteo diario (suceso 62, que respeta `robo_dias_entre`), y ese robo abre otro conflicto (cadena, CF8). Las heridas de las peleas llegan en la etapa 4; en la 3a, una pelea no hiere a nadie.
6. **La mediación de un vecino** (suceso 61; `conflictos.md` §8.2). La ofrece un cercano que no sea parte, con recelo < `vecino_media_recelo_max` con las dos partes, con `vecino_media_prob` (0,3) en los B que llegan a M2 sin arreglo; Castroloureiro cuenta ×2 al elegir. Su efecto: compensación y arreglo ×`vecino_media_mult` (1,5). El regalo al que media es un día de comida de la casa que se queja, que sale del castro (P716).
7. **Entre vecinos** (P667, P717). Es el mismo objeto con dos partes vecinas, la escala B y sin persecución. No mueve cabezas, porque los vecinos no llevan rebaño. Si no hay devolución ni compensación, el hambre del robado sube 5 hasta la siega (`hambre_robado`, nuevo). El recelo del par se suma. Su pelea abre la venganza del par, con el robo entre esos dos ×`robo_cuentas` mientras esté abierta. Como mediador vale un tercer cercano.
8. **Recelo y olvido** (P713). El recelo de cada aporte se suma con tope 100 por par: casa con vecino (en el registro del vecino), par de vecinos o, en la 3b, par de casas. Cada aporte baja en línea recta hasta 0 en su olvido, sorteado al cerrar (`olvido_leve_anios` 1–3; `olvido_grave_anios` 20–30 si el peso es ≥ 3 y no volvió nada ni se compensó), y se recalcula el día 1 de cada mes, como la fama.
9. **Nadie escribe en otro sistema.** La comida lee `transfers(día)` a la mañana siguiente: cabezas que vuelven a una casa o salen de ella, y la comida del regalo. Las suma o las resta en la persona que da nombre a la casa, como el robo de la etapa 2. Si la casa ya no existe, van a su heredero por la cadena de P692. Los vecinos leen `open_with(vecino)` (cuentas abiertas y cuentas de ruptura) y `fame_delta`/`distrust` del día, en vez de llevar ellos esos contadores. Lo técnico es de Antía.

### 11.2 Datos

- **`conflictos.json` (ya están):**
  - plazos: `m1_dias_*`, `m2_dias_*` y `m3_dias_*`;
  - olvido: `olvido_leve_anios_*` y `olvido_grave_anios_*`;
  - `reincidencia_anios`;
  - `desenlace` (`reparto` B y C, `recelo`, `abre_conflicto`);
  - `factor`: parentesco, testigos, sin_testigos, hambre, reincidencia, audaz, prudente e invierno_lejos;
  - `compensacion_2` y `compensacion_3`;
  - `causa` robo y venganza (peso);
  - mediación de vecino: `vecino_media_prob`, `vecino_media_mult` y `vecino_media_recelo_max`.
- **`vecinos.json` (ya están):** `robo_cuentas`, `conflictos_abiertos_max`, `fama_*` y `robo_fama_*`, `parentesco_alto`, `hambre_umbral` y `robo_dias_entre`.
- **`guerra.json`:** nada nuevo en la 3a.
- **Nuevos, al final de `conflictos.json` y con su gemela del validador:** `devolucion_pelea` 0,5, `compensacion_robo_menores` 1, `regalo_mediador_dias` 1 y `hambre_robado` 5 (todos de equilibrio).
- **Sin uso en la 3a:** violencia, zanjar, mediar, asamblea, `venganza_mes` e `irse_plazo_dias` (etapas 4–6) y las causas de dentro (3b).

### 11.3 Órdenes y sucesos

- **Órdenes:** ninguna. Las 800–809 y 820–839 siguen reservadas. Para las pruebas y los criterios hay un gancho de prueba, `open_test_conflict` (causa, partes, peso), como `set_test_stance`.
- **Sucesos:**
  - **52**, conflicto abierto: sujeto, la casa que se queja (0 si es un vecino); objeto, el vecino o la casa señalada; valor, id, causa, peso y escala;
  - **53**, paso de momento;
  - **54**, conflicto cerrado, con su desenlace;
  - **55**, compensación o devolución: quien da y quien recibe; valor, cabezas por especie, si es devolución o pago y lo que faltó;
  - **61**, mediación de un vecino.
  
  Los demás (56–60 y 62–66 salvo el 62 de la venganza) quedan para las etapas 4–6. Ningún motivo de mudanza ni causa de muerte nuevos en la 3a.

### 11.4 Qué ve quien juega (P718)

- **Los vecinos siguen apagados en el texto normal hasta la etapa 4** (P684): que te roben sin poder perseguir ni intervenir no es un juego. La 3a se ve con `galsim_texto --pruebas` y los vecinos encendidos (la opción que elija Antía), y en la guía de demostración interna.
- **El parte**, sin cortar el tiempo (los cortes son de la etapa 7), da una línea al abrirse un conflicto y otra al cerrarse. Las frases van a Iria, con la guía de habla: solo «los de abajo», «los del paso»… y nunca los nombres del mapa.
  - **Revisadas por Iria (18-12-2026).** Variables: `{casa}` = «la casa de» + quien la encabeza (puede ser una mujer); `{fuera}`, la forma de la guía §4.5; `{lo}` = lo robado con número y especie («la vaca», «las dos vacas», «las tres ovejas»), y `{los}`/`{las}`, el pronombre que concuerda; `{menor}` = la cabeza menor con su artículo («una oveja», «una cabra», «un cerdo»). Con una sola cabeza, la pelea la recupera entera (la mitad redondeada hacia arriba): va su propia frase. La primera letra de la línea, en mayúscula («Los de abajo…»). Ninguna lleva «represalia», «multa», «pleito», «juicio», «sentencia» ni «indemnización» (palabras de juristas o de otra época; guía §2).
  - Al abrirse: «{casa} reclama a {fuera} {lo} que se llevaron.»
  - Se apaga: «Lo de {lo} de {casa} se queda así: no han vuelto.»
  - Arreglo: «{fuera} devolvieron a {casa} {lo}; lo hablaron los parientes.»
  - Compensación: «{fuera} devolvieron {lo} a {casa} y dieron {menor} por la ofensa.» Si medió un vecino, en vez de «por la ofensa»: «…{menor} por la ofensa, con {mediador} de por medio.»
  - Mediación (suceso 61, al ofrecerse): «{mediador} se ofrecen a hablar entre {casa} y {fuera}.»
  - Juramento: «{fuera} juraron que no fueron ellos; {lo} no han vuelto.» (Con una cabeza: «no ha vuelto».)
  - Pelea, con más de una cabeza: «Los de {casa} y sus parientes fueron a por {ellas} (o {ellos}) y trajeron {n_vuelven} de {n_robadas}. {fuera} no lo olvidarán.» Con una: «Los de {casa} y sus parientes fueron a por ella y la trajeron. {fuera} no lo olvidarán.»
  - Ruptura: «Con {fuera} ya no hay trato: no devolvieron {lo}.»
  - Venganza, al abrirse: «{fuera} reclaman a {casa} por los golpes de cuando fueron a por {lo}.»
  - Venganza pagada: «{casa} dio {pago} a {fuera} por los golpes de cuando fueron a por {lo}.» Si no llegó (P721): «…; no tenían con qué pagarlo todo.»
  - Entre vecinos (noticia, sin nombres de casa): «Dicen que {fuera} se llevaron ganado de {fuera2}.»
  - Marca del códice: los desenlaces y lo que mueven son **[RECONSTRUCCIÓN]** (biblia `cooperacion-y-conflicto.md` §9.4 y §9.4 bis); la cabeza «por la ofensa», analogía lejana (Tácito, *Germ.* 12), nada del Noroeste.
- **`--pruebas`:** un bloque «cuentas» con id, partes, causa, peso, momento, día del vencimiento y los pesos exactos del paso siguiente; y, por vecino, fama, recelo y cuentas abiertas.

### 11.5 Criterios de la 3a (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, salvo donde se dice)

| N.º | Qué | Objetivo |
|---|---|---|
| CF3 (B, C) | Desenlaces de todos los conflictos B y C (robos, venganzas y entre vecinos) | Cada fila a ±5 puntos de: B 30 · 25 · 25 · 2 · 12 · 6; C 20 · 5 · 25 · 0 · 35 · 15 (se apaga · arreglo · compensación · juramento · pelea · ruptura; P709) |
| CF5 | Conflictos con suceso de origen válido (62, o 54 de una pelea para la venganza) | 100 % |
| CF8 = W6 | Cadenas de represalia de más de 3 eslabones | < 5 % |
| CF12 | Conflictos abiertos a la vez con nuestro castro | Media ≤ 2; máximo ≤ 5; ninguno con un vecino por encima de `conflictos_abiertos_max` |
| **CF24** (nuevo) | Devolución: cabezas robadas que vuelven a su casa (vacas ×3), por escala | B 45–65 %; C 35–55 %; nunca vuelve más de lo robado (cuenta exacta) |
| CF17 / W1 | Los robos siguen en su sitio con fama y cuentas | Los cuatro cercanos juntos ≤ 0,4 de media; cada uno 0,08–0,2; fuera 0,2–0,5 |
| CF23 | Pares de vecinos en ruptura para siempre | ≤ 30 % de las partidas |
| CF20 | Coste de vecinos más conflictos (3a) | ≤ 25 ns por persona-día en la fundación (dentro de CF14) |
| **G7-3** (nuevo; `galsim_herd_criteria --vecinos`, con los conflictos encendidos, 100 partidas de 50 años, por especie y por boca) | Lo que arregla la etapa 3 sola | **Vacas: media ≥ 55 % y ≤ 3 partidas de 100 por debajo del 25 %** (hoy, 31 % y 34). Ovejas: media ≥ 80 % y ninguna < 25 %. Cabras y cerdos, como hoy |

- **Lo que queda para la etapa 4:** G7 entero (cada especie con media ≥ 50 % y **ninguna partida < 25 %**) y W17 (≥ 70 % del ganado sin vecinos a 20 años). Se miden con persecución, «Atentos» y quien encabeza decidiendo sin jugador.
- **Medido con una maqueta** (parche local de `neighbours.cpp` que sortea el desenlace en la noche del robo con las proporciones de §5.2, aplica P711 y P712, y añade la cuenta abierta de la pelea y de la ruptura y la vaca de la venganza pagada; no se subió). Resultado, con 100 partidas de 50 años: **vacas por boca, media 68 %, la peor 17 %, 1 partida < 25 %** (sin la 3a: 31 %, 12 % y 34); ovejas, media 99 % y la peor 85 %. La cifra que se pide (55 %) deja margen para lo que la maqueta no tiene: el retraso de 1–3 meses, la venganza que roba y los factores. **Con la 3a sola, G7 ya cumpliría la media en vacas, pero no «ninguna < 25 %»**: eso necesita perseguir.
- Determinismo, guardar → cargar → seguir idéntico, robustez (`test_robustness.cpp`) y la huella de oro sin cambios con los conflictos apagados, como en cada sistema.

## 12. Etapa 3b: encargo (Roi, 18-12-2026; provisionales P722–P733)

**Para qué:** que el castro tenga roces propios sin el jugador, cada uno con su porqué visible (el ganado que pastoreaba un niño, la linde, la fiesta, el muerto con ganado), que casi todos se apaguen o se arreglen y que alguno deje huella: una casa apartada, dos que no se hablan y, muy de vez en cuando, una que se va. Es lo que hará que intervenir (etapa 5) tenga sentido. **Sin órdenes nuevas.** Va detrás de la 3a (§11) y **usa su objeto conflicto sin cambiarlo**: mismas partes, momentos, vencimientos, factores, recelo, olvido, sucesos 52–55 y 61, `transfers(día)` y el gancho `open_test_conflict`.

### 12.1 Qué programa la 3b

1. **El sistema sin vecinos (P722).** `FoundingOptions::conflicts` deja de necesitar `neighbours`: sin vecinos, solo hay escala A; con vecinos, también las causas B de dentro de §12.2 (con Alto do Castro y los cercanos que comparten o lindan con un sitio). Una parte de A es una **casa nuestra**, con la misma identidad de la 3a (la persona que le da nombre; si deja de existir, su heredero por la cadena de P692).
2. **Lo que ha pasado (M0) y la queja (P725).** Cada disparador de §12.2 que sale anota un suceso nuevo, **«lo que ha pasado»** (67, `kGrievance`: sujeto, la casa ofendida o 0 si es un vecino; objeto, la casa señalada o el vecino; valor, causa, sitio o fiesta y la persona que lo hizo, si la hay), **aunque nadie se queje**. Es el origen del conflicto (CF5) y lo que explica la causa. Con peso ≥ 2 la casa ofendida siempre se queja; con peso 1, con probabilidad `queja_leve_base` + `queja_leve_audacia` × audacia de quien la encabeza (0,5 + 0,5 × audacia, entre 0 y 1; `AssemblySystem::boldness_of`). Un vecino ofendido (B) se queja siempre.
3. **Tope (P731):** entre dos casas, un solo conflicto abierto por causa; un disparador nuevo con uno abierto se suma a él (cuenta para la reincidencia, no abre otro). Con un vecino, el tope de la 3a (`conflictos_abiertos_max`) cuenta todos, robos y causas de dentro.
4. **M1–M3** con los plazos y factores de la 3a. En A: parentesco entre las cabezas de las dos casas (≥ `parentesco_alto`; casi siempre lo hay), testigos (P730), hambre de la casa ofendida (`FoodSystem`: alguna comida perdida en los últimos 30 días), reincidencia del par (a la tercera, apartar ×3) y audaz o prudente la cabeza de la ofendida. Sin «invierno y lejos» (es de B y C) y sin fuerza (etapa 4). **Los pesos base de A se calibran** para que el total dé la columna A de §5.2 con el cambio de P729 (se apaga 30,5 · arreglo 30 · compensación 25 · juramento 3 · apartar 2 · pelea 5 · ruptura 4 · se va 0,5).
5. **Qué mueve cada desenlace dentro (P726).** Todo por `transfers(día)`, como en la 3a; paga la casa y, si no le llega, sus casas parientes (P721):

| Desenlace | Qué mueve | Recelo (P665) | Además |
|---|---|---|---|
| Se apaga | Nada | 10 | — |
| Arreglo | Nada; en **herencia**, 1 cabeza menor de la casa que heredó a la que se queja (es lo que se discute) | 0 | — |
| Compensación | §5.5 por peso: peso 1, `regalo_leve_dias` (1) días de comida de la ofendida; peso 2, 1 cabeza menor (sin ninguna, `compensacion_2_dias` (4) días de comida). **En lindes es deslinde:** no mueve nada y ese par no vuelve a reñir por lindes en ese sitio en `deslinde_anios` (5) | 5 | — |
| Juramento | Nada | 15 | Solo sin testigos |
| Apartar | Nada | 40 | P728 |
| Pelea | Nada (sin heridos hasta la etapa 4) | 40 | Abre la otra parte contra la primera, causa **injurias, honra y peleas**, mismo peso (P727) |
| Ruptura | Nada | 70 | — |
| Se va | La casa señalada (o la otra, P729) se muda con su ganado | 30 | P729 |

6. **Apartar (P728).** La casa queda apartada `apartar_dias` (365): nadie de otra casa cuida a sus niños (la c) de P505 la salta), no recibe ayuda de obra de casas parientes (construcción) y las zonas no la eligen para los turnos directos con «hay casas con menos turnos» (sigue pudiendo ir si no hay nadie más). Lo leen la agenda, la construcción y las zonas de `set_aside(casa)` del día, sin que nadie escriba en otro. **Matiz de Iria (18-12):** si la c) de P505 es la única forma de que un niño pequeño no quede solo, se aplica igual (apartar es a la casa, no a sus niños; biblia §9.11). Suceso 68 (`kSetAside`) al empezar y al acabar. No encadena con «se va» en C1.
7. **Se va (P729).** Se va la casa de las dos con menos casas parientes en el castro (`parentesco_casa_pariente`; empate, la señalada): todos sus miembros, con `move_person` y un motivo nuevo, `move_reason::kConflict` (4), a Alto do Castro (los suyos están allí). Su ganado sale con ellos (la comida lo anota como sale una dote, con un `how` nuevo de `herd_value`; G4 lo tiene que contar como salida con causa). **Nunca** la casa de la persona que llevas en Una vida ni una casa con alguien en cama ese día: entonces el desenlace es ruptura. Sin Alto do Castro con gente, también ruptura.
8. **Rendimiento:** los disparadores se miran por pastor del día, por casa que trabaja un campo, por día de fiesta, por muerte del registro y por casa al cambiar de estación; nunca persona contra población (0041).

### 12.2 Las causas y sus disparadores (P723, P724; ritmos de partida sin medir, los calibra Antía con CF1 y CF2)

**Sitio de cada día:** el de la zona a la que va la persona, si va a una; si no, el sitio por defecto de su lugar de la agenda (el primero de ese lugar en `zonas.json`: campos → las tierras de abajo, pasto y monte → el monte del castro, bosque → el robledal de la vaguada, río → el pozo grande). Sin zonas de campo por casa, todas las casas tienen su campo en el mismo sitio.

| Causa (peso, P665) | A: qué la dispara | B (con vecinos): qué la dispara | Ritmo de partida | Objetivo al año |
|---|---|---|---|---|
| **Ganado en lo ajeno** (2) | Cada día de **turno de pastoreo** (vezeira, `turno_de_pastoreo`) con sembrados (meses de `meses_mas`, III–VIII), por cada pastor: el rebaño entra en el sembrado de otra casa (sorteada entre las que tienen campo en el sitio del pasto o, sin campos allí, entre todas). Ofendida, esa casa; señalada, la casa del pastor (P730: sin testigos salvo otra casa en el mismo sitio y franja). **Pastor menor de `pastor_nino_edad` (12): ×`ganado_ajeno_nino` (2,5).** Con hambre en el castro, ×`hambre_frecuencia`. El sembrado pierde `dano_ganado_dias` (3) días de comida de esa casa | Si el sitio del pasto **linda** con un castro (`linda_castro`), el sembrado es suyo con `ganado_ajeno_linde` (0,4): ofendido el vecino, señalada la casa del pastor | `ganado_ajeno_prob` 0,0025 por pastor y día | A 1,0 · B 0,8 |
| **Lindes** (2) | Cada día que una casa **labra o siembra** en un sitio donde otra casa también tiene campo: riñen por la linde con otra de ese sitio (sorteada). Con testigos si hay una tercera casa allí ese día | Un día de trabajo de una casa nuestra en un campo que linda con un castro, o en un pasto **compartido** (`compartido_con`): el vecino reclama el sitio | `lindes_prob` 0,0015 por casa y día; `lindes_vecino_prob` 0,002 por casa y día | A 0,6 · B 0,7 |
| **Trabajo** (1) | Al cambiar de estación: una casa que dio menos de `trabajo_parte_min` (0,6) de su parte en los turnos de las zonas directas (o en la obra común, cuando exista; la regla del dilema 3, `un-ano-en-castrolandin.md` §3.4), por adultos sanos. Se queja la casa que dio más por adulto. Siempre con testigos | — (la *roga* con Alto do Castro es de C2) | `trabajo_prob` 0,4 por casa que no llega | A 0,6 |
| **Injurias, honra y peleas** (1) | Cada día de fiesta de la agenda (solsticios, fin de la siega, matanza, primeros pastos): dos casas sorteadas por sus hombres de 16–45, cada uno ×(1 + audacia); se queja la del que recibe la ofensa. Siempre con testigos. **Además**, la pelea de cualquier conflicto A o B que no sea un robo (P727) | — (las fiestas son de cada castro en C1) | `injurias_fiesta_prob` 0,2 por fiesta | A 0,6 |
| **Herencia** (2) | Una muerte del día de alguien con al menos 1 cabeza entera, cuyo ganado va a una casa (la cadena de hoy y P692) mientras un hijo, hija, hermano o hermana suyo encabeza o vive en **otra** casa del castro: esa casa reclama a la que heredó. Siempre con testigos | — (C2) | `herencia_prob` 0,5 por muerte así | A 0,4 |
| **Caza, leña o pesca en lo ajeno** (1) | Al cambiar de estación: la casa que quemó más de `lena_exceso` (1,5) veces la leña media por boca del castro; se queja la que dio más turnos de leña. Siempre con testigos | Cada día de alguien nuestro en un sitio **compartido** (pesca en el río; caza o pasto en la braña alta o el collado; el regato) con ese castro; ×3 si la zona está por encima de su cupo | `lena_prob` 0,3; `caza_vecino_prob` 0,0015 por persona y día | A 0,2 · B 0,2 |

- **Sin hurto dentro, parejas, injurias y herencia B ni causas C sin robo en la 3b (P732):** el hurto de un animal dentro necesita a alguien que robe (con la persona y el modo, C2), las parejas llegan con el cortejo, las fiestas compartidas y la herencia entre castros piden a Alto do Castro con casas, y lo de fuera es robo y venganza. CF2 los descuenta. **El fuego que se escapa** entra en lindes cuando llegue M1 del monte, con el mismo `linda_castro`. **Lo de dentro de Alto do Castro** no se simula en C1 (llegará como noticia).
- **Las cifras de partida son cuentas a mano, sin medir** (ganado: unos 270 días de pastor con sembrados al año → 0,0025 × 270 × 1,5 de media con niños ≈ 1). Lo que manda son los objetivos de la última columna: A en total ≈ 3,4 al año (el 4 de §9 sin parejas ni hurto) y B sin robos ≈ 1,7, con los robos de la 3a ≈ 2,1 (CF1 B 0–3).

### 12.3 Datos

- **`conflictos.json`, al final y con su gemela del validador:** `queja_leve_base` 0,5 y `queja_leve_audacia` 0,5; `pastor_nino_edad` 12; `ganado_ajeno_prob` 0,0025, `ganado_ajeno_nino` 2,5, `ganado_ajeno_linde` 0,4 y `dano_ganado_dias` 3; `lindes_prob` 0,0015, `lindes_vecino_prob` 0,002 y `deslinde_anios` 5; `trabajo_parte_min` 0,6 y `trabajo_prob` 0,4; `injurias_fiesta_prob` 0,2; `herencia_prob` 0,5; `lena_exceso` 1,5, `lena_prob` 0,3 y `caza_vecino_prob` 0,0015; `regalo_leve_dias` 1 y `compensacion_2_dias` 4; `apartar_dias` 365. Todos de equilibrio.
- **`conflictos.json`, un cambio:** el reparto A de `se_va` pasa de 0,01 a 0,005 y el de `apagarse`, de 0,30 a 0,305 (P729).
- **`zonas.json`, en cada sitio:** `compartido_con` y `linda_castro` (códigos de `vecinos.json`; con `por_rio` donde lo hay), copiados de la tabla de Iria (`historia/castros/vecinos-de-castrolandin.md` §2.1, [RECONSTRUCCIÓN]); el validador comprueba que los códigos existen. Los leerá también el fuego (M1).
- **Ya están:** causas 0–6 con su reparto y su peso, desenlaces A, factores, `hambre_frecuencia`, `parentesco_casa_pariente` (`asamblea.json`).

### 12.4 Órdenes y sucesos

- **Órdenes:** ninguna. `open_test_conflict` ya admite dos casas.
- **Sucesos:** los de la 3a (52–55, 61) y dos nuevos de los reservados: **67** `kGrievance` (lo que ha pasado, §12.1.2) y **68** `kSetAside` (casa apartada: valor 1 al empezar, 0 al acabar). Si la 3a ya hubiera tomado alguno, los siguientes libres que fije Antía. Motivo de mudanza nuevo `kConflict` (4).

### 12.5 Qué ve quien juega (P722)

- **Los de dentro, encendidos en el texto normal desde la 3b,** en El común y en Una vida; los vecinos siguen apagados hasta la etapa 4 (P684), así que en el texto normal solo sale la escala A. Por qué: son la vida del castro, casi todos se apagan o se arreglan, cuestan poco (unas 7 líneas al año) y lo grave es raro (apartar, una vez cada 15 años; irse, una cada 60). Que el jugador vea antes de poder intervenir le enseña quién se lleva mal con quién, que es lo que necesitará en la etapa 5.
- **El parte**, sin cortar el tiempo (etapa 7): una línea al pasar lo que ha pasado **solo si alguien se queja**, y otra al cerrarse. La casa de tu persona, en Una vida, con «tu casa». **Frases propuestas, para Iria** (`{casa}` la ofendida, `{casa2}` la señalada, como en la 3a; `{sitio}` el nombre del sitio de `zonas.json`; `{fiesta}` la de la agenda):
  - Ganado: «{casa} se queja a {casa2}: el ganado que llevaba {pastor} se les metió en el sembrado.»
  - Lindes: «{casa} y {casa2} discuten por la linde de sus campos de {sitio}.»
  - Trabajo: «{casa} se queja de que {casa2} no ha dado sus días esta estación.»
  - Injurias: «En {fiesta}, {persona}, de {casa2}, ofendió a {persona2}; {casa} no lo deja pasar.»
  - Herencia: «{casa} dice que del ganado de {muerto} también le toca una parte, y se lo ha quedado {casa2}.»
  - Leña: «{casa} se queja de que {casa2} quema más leña de la que trae.»
  - B (con vecinos, solo en `--pruebas` hasta la etapa 4): «{fuera} se quejan a {casa2}: el ganado que llevaba {pastor} se les metió en el sembrado.» · «{fuera} dicen que tienen tanta parte como nosotros en {sitio}.» · «{fuera} se quejan de que {casa2} pesca (caza) en {sitio} más de lo que le toca.»
  - Se apaga: «Lo de {casa} y {casa2} se ha quedado en nada.»
  - Arreglo: «{casa} y {casa2} lo arreglaron entre ellas, con parientes de las dos.» Herencia: «…; {casa2} le dio {menor}.»
  - Compensación: «{casa2} dio {pago} a {casa}, y quedaron en paz.» Deslinde: «{casa} y {casa2} volvieron a marcar con piedras la linde de {sitio}, con los mayores delante.»
  - Juramento: «Los de {casa2} juraron delante de todos que no fue así; {casa} no se lo cree.»
  - Apartar: «Como {casa2} no quiso arreglarlo, las demás casas la dejan aparte: nadie le echa una mano.» Al acabar: «{casa2} vuelve a contar para todos.»
  - Pelea: «Lo de {casa} y {casa2} acabó a golpes; los separaron los parientes.»
  - Ruptura: «{casa} y {casa2} ya no se hablan.»
  - Se va: «Los de {casa2} se van a Alto do Castro, con los suyos: después de lo de {casa}, no quieren seguir aquí.»
  - Marca del códice: causas, desenlaces y lo que mueven son **[RECONSTRUCCIÓN]** (biblia `cooperacion-y-conflicto.md` §5.1, §5.3, §9.3–§9.6); apartar, por César VI 13 y Vilarinho (Dias 1948: 92); las lindes y la herencia **como causas de disputa**, por César VI 13 («de hereditate, de finibus»); marcar la linde con piedras no tiene fuente y la herencia que reclama un hijo de otra casa se apoya en la Galicia moderna (biblia §9.11). Corregido por Iria, 18-12: César no dice cómo se cerraba una linde. Ninguna frase lleva «pleito», «juicio», «multa», «sentencia» ni «conflicto» (guía §2; Iria §9.10: «lo de Burnus y Clutamus»).
  - **Revisadas por Iria (18-12-2026), apto con cambios (ya aplicados arriba):** «tan suyo como nuestro» no concordaba con «la braña alta» ni con «las tierras de abajo» → «tienen tanta parte como nosotros en {sitio}»; «más de lo que se suele» → «más de lo que le toca»; «y lo tiene» → «y se lo ha quedado» (el «lo» era ambiguo); «y asunto cerrado» (suena a oficina) → «y quedaron en paz»; «pusieron piedras nuevas» → «volvieron a marcar con piedras» (se lee mejor; los mojones con letras, los *termini*, son de época romana y no se nombran); «{casa2} juró» → «Los de {casa2} juraron» (jura la gente, no la casa); «el castro viejo» → «Alto do Castro, con los suyos» (quien juega lo conoce por su nombre) y la concordancia de «se va… no quieren» con «Los de {casa2} se van». «No lo deja pasar», «nadie le echa una mano», «vuelve a contar para todos», «acabó a golpes» y «ya no se hablan» van bien. **Para Antía:** los nombres de `zonas.json` llevan artículo, así que «de {sitio}» con un sitio masculino da «de el collado»: contraer a «del» (y «a el» → «al»). Ninguna frase lleva «multa», «pleito», «juicio», «sentencia» ni «indemnización».
- **`--pruebas`:** el bloque «cuentas» de la 3a también con los de dentro, el recelo de cada par de casas con algo y las casas apartadas con su día de vuelta.

### 12.6 Criterios de la 3b (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, con zonas sugeridas en el castro del jugador; con vecinos salvo donde se dice)

| N.º | Qué | Objetivo |
|---|---|---|
| CF1 | Conflictos al año: A (también sin vecinos) · B con robos · C | A 2–8 (media 2,7–4,1) · B 0–3 · C 0,2–1 |
| CF2 | Reparto de causas, sobre las que hay (P732) | A a ±5 puntos de: ganado 29 · lindes 18 · trabajo 18 · injurias 18 · herencia 12 · leña 6. B a ±5 de: ganado 42 · lindes 33 · caza o pesca 8 · robo 17. C no se mide en C1 |
| CF3 (A) | Desenlaces de todos los conflictos A | Cada fila a ±5 puntos de 30,5 · 30 · 25 · 3 · 2 · 5 · 4 · 0,5; apartar 1–4 % y se va ≤ 1 % |
| CF4 | Conflictos A que acaban sin pelea | ≥ 90 % |
| CF5 | Con suceso de origen válido (67, 62 o el 54 de una pelea) | 100 % |
| CF7 | Casas que se van por un conflicto (`--largas 20 --anios 50`) | ≤ 2 por siglo y castro; ninguna es la de la persona llevada |
| CF12 | Abiertos a la vez (A, B y C juntos) | Media ≤ 2; máximo ≤ 5; nunca dos entre las mismas casas por la misma causa |
| CF19 | Mediaciones de un vecino (con vecinos) | 0,1–0,3 al año; ≥ 1 en 10 años en el 80 % de las partidas. Si pasa de 0,3, `vecino_media_prob` a 0,15 (dentro de P602) |
| **CF25** (nuevo) | El porqué se nota: ganado en lo ajeno por día de pastor menor de 12 frente a adulto; conflictos A de ganado y leña en los años con hambre frente a sin ella | ≥ 2× · ≥ 1,5× |
| **CF26** (nuevo) | Apartar acaba: casas apartadas que vuelven a su día; ninguna apartada más de una vez cada 10 años de media | 100 % · sí |
| CF20 | Coste de vecinos más conflictos (3a y 3b) | ≤ 35 ns por persona-día en la fundación (dentro de CF14) |

- Los de la 3a (§11.5) siguen cumpliendo; **G7-3 no debe empeorar** (las compensaciones de dentro mueven cabezas entre casas, no fuera; solo «se va» saca ganado).
- Determinismo, guardar → cargar → seguir idéntico, robustez y huella de oro con los conflictos apagados; las huellas del texto (`texto_repeticion`, `texto_guardar` y los guiones) cambian a propósito por P722.
## 13. Etapa 3a hecha (18-12-2026): el robo y la reclamación

- **`ConflictSystem`** (`conflicts.hpp`), registrado el último, detrás de los vecinos; apagado y sin estado salvo con `FoundingOptions::conflicts` (necesita los vecinos): **ninguna huella cambia** (la de oro, las de la fundación y las de los vecinos sin conflictos, comprobado en `test_conflicts.cpp`). Flujo `CNFL` por conflicto y día. Objeto conflicto con id denso, partes (casa nuestra y vecino, o dos vecinos), escala, causa, peso, momento, vencimiento, testigos, reincidencia, mediador, cadena (eslabón, raíz y padre), índice del suceso de origen en el registro y lo que está en juego por casa.
- **M0:** un suceso 62 con cabezas abre el conflicto la mañana siguiente, leído del registro del día anterior. Peso de P665; tope `conflictos_abiertos_max` por pareja de partes (el tercero se suma al más antiguo con el peso mayor; también cuenta para la venganza, que se suma igual en vez de abrir).
- **M1–M3:** cada paso sortea entre sus desenlaces y «sigue» (el peso de los de los pasos siguientes), así que con factores fijos el total es un solo sorteo con esos pesos. Peso = reparto de §5.2 por escala (el desafío, que no es de C1, sumado a «se apaga», P709) × **`ajuste`** × factores. Los plazos de M2 y M3 se cuentan desde el paso anterior.
- **Calibración (técnica):** `ajuste` es un campo nuevo y opcional de cada `desenlace` en `conflictos.json` (multiplicador por escala, 1 si falta; cargador y validador), calibrado con `galsim_conflict_criteria` para que con los factores encendidos el total dé §5.2 (CF3): apagarse 0,74/0,74, arreglo 1,4/2,2, compensación 1,23/1,19, juramento 0,5 (B), pelea 1,04/1,0, ruptura 1,02/1,12 (B/C). Lo que más mueve es «sin testigos» (el 70 % de los robos).
- **Factores de la 3a:** parentesco (≥ `parentesco_alto`, el del vecino con nosotros o el del par), testigos = los oyeron (P710; en la venganza, siempre), hambre del vecino acusado, reincidencia (1 o 2+ en `reincidencia_anios`), carácter de quien encabeza nuestra casa (audacia de la asamblea, P103: audaz ≥ 1/3, prudente ≤ −1/3; provisional técnico), invierno (diciembre a febrero) en B y C. La mediación multiplica la compensación (el arreglo es de M1 y ya pasó).
- **Lo que mueve cada desenlace** (P711, P712, P715, P717, P721), tal cual §11.1. La cabeza por la ofensa es siempre `compensacion_robo_menores` (1), nunca un múltiplo: de la especie menor más robada, o sorteada entre oveja, cabra y cerdo si solo se llevaron vacas (provisional técnico). La venganza pagada: 1 vaca (§5.5, peso 3) o, sin vacas, 2 cabezas menores (ovejas y cabras), de la casa que fue y luego de sus casas parientes (`related_houses` de la asamblea); lo que falta, en el suceso 55 y +10 de recelo.
- **Nadie escribe en otro sistema:** la comida lee `transfers()` del día anterior (después de los robos; a la casa del día, y si ya no está, a un miembro de su casa) y cuenta el regalo al mediador en `feasts`; los vecinos leen `open_with`, `pair_open`, `extra_hunger`, `fame_changes` y `forced_thefts` del día anterior (el robo de la pelea de una venganza va fuera del sorteo y respeta `robo_dias_entre`). La casa que recibe se resuelve el día del desenlace: la del dueño, o la de su pareja, padres, hijos o hermanos, o la que menos cabezas tiene por boca (la cadena de P692, en corto).
- **Recelo y olvido** (P713): aportes con su olvido (1–3 años, o 20–30 si peso ≥ 3 y no volvió nada), recalculados el día 1 de cada mes y al cerrar un conflicto; tope 100 por par. Cuenta de ruptura con el olvido leve (P714).
- **Sucesos:** 52, 53, 54, 55 y 61 (cargas en `event_kinds.hpp` y `conflict_value`); el 62 de la venganza. Gancho de prueba `open_test_conflict`.
- **Texto (P718):** `galsim_texto --vecinos` (con `--pruebas`) enciende vecinos y conflictos; el parte da una línea al abrirse y otra al cerrarse con las frases de Iria (§11.4) y el bloque «cuentas» (orden `cuentas` y al final de `gente`). **Frases mías para Iria** (no estaban en §11.4): el cierre de una venganza que no es pago («Lo de los golpes con {fuera} se queda así», «{casa} y {fuera} hablaron lo de los golpes; queda arreglado», «{fuera} no se dan por pagados de los golpes: vendrán a por ganado», «Con {fuera} ya no hay trato desde lo de los golpes») y la venganza sin nada con que pagar («{casa} no tenía con qué pagar a {fuera} por los golpes…»). «de/a el castro viejo» se contrae en «del/al». **Revisadas por Iria (18-12-2026), apto con cambios (aplicados):** `{fuera}` y el mediador con verbo en plural pasan a «los del castro viejo» cuando la forma de la guía va en singular («El castro viejo devolvieron» no concordaba); «fueron a por las» → «fueron a por ellas/ellos» (tras preposición, el pronombre tónico; el error venía de mi frase de §11.4); juramento de la venganza: «Los de {casa} juraron ante {fuera}…» (jura la gente, no la casa, como en §12.5). Las demás, y «no tenía con qué pagar», van bien. Los provisionales de invierno (diciembre a febrero), la especie de la cabeza por la ofensa y los tercios de la audacia son técnicos sin lectura histórica que objetar: la cabeza por la ofensa sigue siendo [RECONSTRUCCIÓN] (Tácito, *Germ.* 12, analogía lejana).
- **Medido** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, «Tranquilos», 6 725 conflictos): **CF3** B apagarse 30,9 · arreglo 25,1 · compensación 24,6 · juramento 2,0 · pelea 12,0 · ruptura 5,4; C 20,3 · 7,5 · 23,6 · 0 · 33,0 · 15,6 (todo a ±5); **CF5** 100 %; **CF8** 0,47 % de cadenas de más de 3 eslabones; **CF12** media 0,07, máximo 3, ninguno sobre el tope; **CF24** B 58,5 %, C 48,9 %, nunca más de lo robado; **CF17/W1** emparentados 0,02, cada cercano 0,085–0,1, los cuatro 0,39, hambre ×3,13, fuera 0,48; W13/W2 ×0,41; noticias 2,3 al año; mediaciones 0,36 al año (CF19, de la 3b, pide 0,1–0,3). **CF23:** el 22,5 % de las partidas acaba con un par de vecinos aún en ruptura (cuenta abierta), pero el 74,5 % tiene alguna ruptura grave entre vecinos (olvido de 20–30 años): con P713 nada es «para siempre»; la herramienta comprueba lo primero y enseña lo segundo (→ Roi).
- **G7-3** (`galsim_herd_criteria --vecinos`, 100 partidas de 50 años): **vacas por boca 59 % de media, la peor 15 %, 6 partidas < 25 % (no cumple: pide ≤ 3)**; ovejas 98 %, la peor 67 % (cumple); cabras 101 %, cerdos 106 %. Sin la reclamación (`--sin-conflictos`): vacas 30 % · 9 % · 38; ovejas 79 % · 20 % · 3. **Diagnóstico:** con una copia de los datos sin el pago de la venganza (`compensacion_3` a 0), vacas 68 % · 19 % · 1, lo mismo que la maqueta de Roi: la diferencia es **la vaca que se paga por los golpes** (P715). G9: 1 caso en cabras y 1 en cerdos con conflictos (0 sin ellos): lo que vuelve empuja algún otoño por encima del 120 % (→ Roi).
- **Coste** (`galsim_bench --fundacion --perfil --conflictos --mando --zonas --years 10`): conflictos 2,7–2,8 ns por persona-día, vecinos 8,7–8,9; juntos ≈ 11,5 (CF20 ≤ 25). Fila en la tabla de 0041.


## 14. Tras la 3a (Roi, 18-12-2026; provisionales P750–P753)

Medido con los dos cambios de datos puestos a mano en una copia (sin tocar el núcleo): `galsim_herd_criteria --semillas 100 --anios 50 --vecinos --solo vecinos` y `galsim_conflict_criteria --comprobar` con 200 partidas de 10 años y 50 de 50 años.

1. **G7-3, la venganza (P750).** La venganza pagada son **2 cabezas menores** (ovejas, luego cabras; casa que fue y sus parientes), nunca una vaca: parámetro nuevo `venganza_pago_menores` (2), solo para `pay_revenge`; §5.5 no cambia para lo demás. La cuenta era desigual: un robo nos devolvía una cabeza menor y devolver el golpe nos costaba una vaca. Vacas por boca 66 % · la peor 15 % · **3 partidas < 25 % (cumple, justo)**; ovejas 97 · 80 · 0; cabras 102 · 82 · 0; cerdos 106 · 89 · 0. La peor partida sigue en el 15 %: lo que queda es de los robos, para la persecución (etapa 4).
2. **CF23 (P751).** Mide **un par de vecinos con la cuenta de ruptura aún abierta al acabar**: ≤ 30 % de las partidas, a 10 y a 50 años. «Alguna ruptura grave» se enseña sin límite (es la noticia). Medido: 26,0 % a 10 años, 20,0 % a 50; alguna grave, 79,5 % y 100 %.
3. **Mediaciones (P752).** `vecino_media_prob` a 0,15 ya en la 3a: 0,18 al año a 10 años y 0,20 a 50 (CF19, 0,1–0,3). El «≥ 1 en 10 años en el 80 %» se mide en la 3b.
4. **G9 (P753).** Con 1 y 3, **0 casos** en las cuatro especies. Sigue pidiendo 0; si reaparece con conflictos, como mucho 1 por especie en 100 partidas, marcado aparte (ganado que vuelve por compensación, no el rehacerse).
5. **Lo demás, sin cambios:** CF3 B 30,0 · 25,4 · 24,5 · 2,0 · 12,5 · 5,6 y C 19,8 · 8,0 · 24,1 · 0 · 33,0 · 15,2; CF12 media 0,07; CF24 B 59,6 %, C 49,8 % (a 50 años 57,2 y 50,1); W1, W13 y CF17 cumplen; venganzas contra nosotros 0,17 al año, 2 cabezas sin pagar en 200 partidas.

**Encargo para Antía:** el parámetro y su uso en `pay_revenge` (con validador y robustez), `vecino_media_prob` 0,15, el texto de CF23 en la herramienta (lo que comprueba y lo que enseña) y la marca de G9 con compensación; volver a pasar las dos herramientas. Las frases del pago de la venganza pasan de «una vaca» a las cabezas que sean (Iria las revisa con las de la 3b).

**Hecho (Antía, 18-12-2026):** `venganza_pago_menores` (2) en `conflictos.json`, con cargador, validador y casos en `test_conflict_data.cpp` (falta o fuera de rango); `pay_revenge` paga 2 cabezas menores (ovejas y, si faltan, cabras; la casa que fue y luego sus parientes; nunca una vaca, comprobado en `test_conflicts.cpp`). `vecino_media_prob` 0,15. `galsim_conflict_criteria` comprueba CF23 como ruptura abierta al final y enseña la grave sin límite; `galsim_herd_criteria` separa en G9 los casos con ganado devuelto por un conflicto desde el otoño anterior (suceso 55, devolución o la cabeza por la ofensa) y admite como mucho 1 por especie en 100 partidas. Frase del pago, para Iria: «Los de {casa} dieron dos ovejas {a fuera} por los golpes de cuando fueron a por {lo}.» (y «…; no tenían con qué pagarlo todo.»); sin nada: «Los de {casa} no tenían con qué pagar {a fuera} por los golpes…». **Medido**, sin cambios frente a la maqueta de Roi: `galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, todo cumple; CF3 B 30,0 · 25,4 · 24,5 · 2,0 · 12,5 · 5,6 y C 19,8 · 8,0 · 24,1 · 0 · 33,0 · 15,2; CF23 26,0 % (grave 79,5 %); mediaciones 0,18 al año; venganzas 0,17 al año, 2 cabezas sin pagar. Con 50 partidas de 50 años: CF23 20,0 % (grave 100 %), mediaciones 0,20. `galsim_herd_criteria --semillas 100 --anios 50 --vecinos --comprobar`: vacas 66 · 15 · **3** (G7-3 cumple), ovejas 97 · 80 · 0, cabras 102 · 82 · 0, cerdos 106 · 89 · 0; G9 0 casos y 0 con compensación.

## 15. Etapa 3b hecha (Antía, 18-12-2026): las causas de dentro

- **Sin vecinos:** `FoundingOptions::conflicts` ya no necesita `neighbours` (sí la comida, y la agenda o los vecinos); sin vecinos solo hay escala A y lo B de dentro necesita los vecinos. Las seis causas de §12.2 con sus disparadores, la queja leve (P725), el tope (un abierto por par y causa; con un vecino cuenta el de la 3a), los factores de A, lo que mueve cada desenlace (§12.1.5), apartar (P728, con el matiz de Iria: la c) de P505 se salta para una casa apartada y solo se aplica si es la única forma) y «se va» (P729: `move_reason::kConflict`, a Alto do Castro; la comida saca su ganado la mañana siguiente con `herd_value::kLeft`; nunca la casa llevada en Una vida ni una con alguien en cama). Sucesos 67 y 68. Lo leen sin escribir en nadie la agenda (niños, pool de las zonas: las apartadas, las últimas), la construcción (ayuda de parientes) y la comida (`transfers`, con destinatario dentro y daño del sembrado).
- **Provisionales técnicos:** la compensación en comida va de despensa a despensa (`Transfer::to`); el daño del ganado se anota como comida perdida (`lost_storage`); el trabajo solo se mira en las estaciones con turnos que dar (al menos uno por adulto del castro); la despensa de quien se va queda a sus parientes del castro (la cadena de P692), solo sale el ganado; la herencia necesita ≥ 1 cabeza entera **sumando** especies.
- **Calibración** (datos de equilibrio, `conflictos.json`): `ganado_ajeno_prob` 0,0038, `ganado_ajeno_linde` 0,6, `lindes_prob` 0,0005, `lindes_vecino_prob` 0,0014, `trabajo_prob` 0,08, `injurias_fiesta_prob` 0,15, `herencia_prob` 1,0, `lena_prob` 0,08, `caza_vecino_prob` 0,00015; `ajuste` A: arreglo 1,15, compensación 0,75, juramento 10 (casi todo lo de dentro lleva testigos), apartar 1,2, ruptura 0,9. Parámetro nuevo `abiertos_castro_max` (5, provisional técnico): una causa de dentro no abre con 5 abiertos con el castro (CF12); queda en el suceso 67.
- **Huellas (P722, a propósito):** los de dentro se encienden en el texto normal (El común y Una vida) y en `galsim --agenda`, así que cambian las huellas del texto (`texto_repeticion`, `texto_guardar`, guiones) y las de `galsim --agenda`. La huella de oro y las de la fundación sin conflictos no cambian.
- **Frases (para Iria):** las de §12.5 tal cual, con «tu casa» en Una vida y «de/a el» contraído. Mías: el nombre de cada fiesta («la fiesta del invierno», «del verano», «del fin de la siega», «de la matanza», «de los primeros pastos»; sin «solsticio»), la compensación en comida («{casa2} dio comida para cuatro días a {casa}, y quedaron en paz»), la caza o pesca B («{fuera} se quejan de que {casa2} saca de {sitio} más de lo que le toca», porque el disparador no sabe si fue leña, caza o pesca), los cierres de B de dentro (como los de A con «{fuera}») y, si el pastor se llama como la cabeza de la casa que se queja, «{pastor}, de {casa2},».
- **Coste (CF20):** una pasada al día por las personas del castro; listas de trabajo como miembros (sin reservar memoria cada día), un flujo por disparador y día, los vecinos que existen una vez al año y los miembros de una casa apartada una vez por semana; `plan`, `household_of` y `zone_tag` de la agenda pasan a la cabecera (en línea). `galsim_bench --fundacion --perfil --conflictos --mando --zonas --years 10`: conflictos 24,6–24,8 ns por persona-día y vecinos 9,0–9,6 (≈ 34 juntos; cumple, justo). Fila en 0041.
- **Medido** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`): **CF1** A 3,02 (sin vecinos 3,97) · B 2,23 · C 0,56; **CF2** A ganado 31,6 · lindes 17,9 · trabajo 18,3 · injurias 20,8 · **herencia 4,0 (no cumple: pide 12 ± 5)** · leña 7,5; B ganado 43,2 · lindes 31,0 · caza o pesca 8,0 · robo 17,8; **CF3 A** 29,6 · 29,3 · 26,4 · 3,4 · 2,4 · 5,2 · 3,3 · 0,4; **CF4** 94,8 %; **CF5** 100 %; **CF12** media 0,28, máximo 5, ninguno doble; **CF19** 0,29 al año, 93 % de las partidas; **CF25** ×2,57 los niños, ×1,65 con hambre; **CF26** 119 de 119 vuelven a su día, 0,008 por casa y año. La 3a sigue cumpliendo (CF3 B y C, CF8, CF23, CF24, W1, W13). **CF7** (`--largas 20 --anios-largas 50`): 1,5 casas por siglo, ninguna la llevada. **Herencia:** con `herencia_prob` = 1, a 10 años mueren pocos con ganado y con hijo o hermano en otra casa (≈ 0,12 al año): o se baja el objetivo o se amplía quién reclama (→ Roi).
- **G7-3 y G9** (`galsim_herd_criteria --semillas 100 --anios 50 --vecinos --comprobar`; G9 cuenta aparte también el ganado que mueve un conflicto de dentro o una casa que se va): vacas por boca **63 · 17 · 4 (no cumple, pide ≤ 3)**; con otro orden de azar de los disparadores, 63 · 18 · 3 (cumple); antes de la 3b, 66 · 15 · 3. Ovejas 97 · 71 · 0, cabras 102 · 88 · 0, cerdos 106 · 88 · 0. G9: 1 caso en cabras sin conflicto ese año (en la otra tanda, 0). Sin el daño del sembrado (`dano_ganado_dias` 0, en una copia), 61 · 20 · 4: no es eso. Está en el borde y se mueve con el azar; la 3b no saca vacas salvo «se va» (→ Roi).
- **Ajustes de Roi (P758–P759):** CF2, herencia A al 2–8 % (medido 4,0 %; no se amplía quién reclama: el rebaño es de la casa); G7-3 con vecinos, ≤ 5 de 100 bajo el 25 % con media ≥ 60 % y la peor ≥ 15 %, provisional hasta la etapa 4, que lo devuelve a ≤ 3 (medido 63 · 17 · 4). Cambia solo las herramientas (`galsim_conflict_criteria`, `galsim_herd_criteria`).
- **Junta con main (Antía, 18-12, `claude/conflictos-e3b-main`).** La herencia de la 3b casa con P742 y P747: el suceso 73 sale también en la herencia corriente (`kToFamily`), nunca por la parte de un menor de 18 (P756), y los menores tampoco abren conflicto de herencia (`inherited()` ya no los lleva). Una casa que se va por un conflicto (P729) se lleva su ganado con la parte de sus menores dentro: antes de repartir, la parte de cada menor que se va con su madre (o, sin ella, su padre) pasa a la de ese progenitor, y solo se cuenta en su suceso 74 `kLeft`; el menor sin progenitor que se vaya con él lleva su parte sin contarla. El texto ya no dice «se va con {persona}» en `kLeft` (el objeto es el castro). La frase de herencia, si el muerto faltara (solo con una partida editada a mano: el núcleo siempre lo pone), dice «del ganado del difunto», no «de alguien» (riesgo de Iria). **Huellas:** ninguna fijada cambia (`ctest` debug completo en verde; las del texto se comparan consigo mismas). **Medido** (200 × 10): CF1 A 3,00 (sin vecinos 3,96) · B 2,23 · C 0,55; CF2 A herencia **3,4 %** (antes 4,0: sin los menores; cumple 2–8), el resto a ±5; CF3 A 29,7 · 29,1 · 26,6 · 3,5 · 2,4 · 5,2 · 3,1 · 0,4; CF12 media 0,27; CF19 0,29 al año, 92 %; CF23 21,5 %; CF24 B 57,4 · C 51,0; todo cumple. **G7-3 con vecinos (100 × 50): vacas 61 · 15 · 6 y ovejas 96 · 11 · 1, no cumple ni con P759.** No es la 3b: main solo (3a, con los arreglos de la QA del ganado) da vacas **58 · 17 · 7** y ovejas 98 · 52 · 0; antes de esos arreglos, 66 · 15 · 3. Las casas que se van sacan en 100 partidas 110 vacas en total, y de las 6 partidas bajo el 25 % solo en una (semilla 40, 3 vacas) se fue alguna; la oveja baja es la semilla 100. → Roi: mirar qué de P742–P757 baja las vacas con vecinos.
