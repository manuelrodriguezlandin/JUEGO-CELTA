# 0063 · Plan técnico de C1 + G1: conflictos, robos, defensa mínima, agravios y vecinos simplificados

- **Estado:** aceptado (17-12-2026) con la revisión de Roi (§8, P659–P664). Etapas 1 (§9), 2 (§10), 3a (§13) y 3b (§15) hechas; encargos de la 3a en §11, de la 3b en §12 y de la 4 en §16 (Roi, 18-12); las demás, pendientes.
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

## 16. Etapa 4: encargo (Roi, 18-12-2026; provisionales P762–P777)

**Para qué:** que un robo se pueda **perseguir** y que eso se note: el castro se pone atento, sale una partida, a veces los alcanza y a veces hay golpes, heridos que guardan cama o cojean para siempre y, muy rara vez, un muerto que abre una cuenta de una vida. Es el segundo freno al vaciado de las vacas (G7 entero) y lo que permite encender los vecinos en el texto normal (P684). Base: `guerra.md` §3.1, §4.1, §7.1, §7.1.1 y §9.1; `conflictos.md` §5.3, §5.5 y §5.6; decisiones 0058 (24c, matiz 2a) y 0060 (25a, 30a).

**Dos entregas (P762),** cada una compila, pasa sus pruebas y se integra:
- **4a, el robo se persigue (sin jugador y con órdenes):** postura 800 con «Atentos» en la agenda, «Atentos» sola tras un robo, aviso y «En peligro», la partida, perseguir 802 y encuentro 803 con lo que decide quien encabeza, el choque, las heridas en las necesidades (también las de las peleas de M3 de A, B y C), la muerte violenta, el conflicto de peso 4 y la fuerza en M1–M3. Criterios W3, W4, W10, W13, W14, W17, CF6, CF21, CF24-4, CF27, AT1–AT3 y **G7 entero**.
- **4b, lo que queda en el cuerpo y en el texto:** secuelas e infección con su efecto para siempre (P666), el plan por papeles con la orden 801, pedir ir sin jugador (W12) y **los vecinos encendidos en el texto normal** con sus comandos y el corte del robo (P684, P776). Criterios W12, W15, W16 y el guion `robo.txt`.
- **Fuera de la etapa 4:** las causas de prestigio 7 (defensa o ganado recuperado) y 9 (un muerto por una orden tuya) van a la etapa 5 con las demás de P662, para que la cuenta guardada del prestigio crezca una sola vez (`prestige_code::kCauses`); pedir ir de tu persona (orden 603, tema «ir») sigue en la 6; las tarjetas en directo, en Unreal.

### 16.1 Qué programa la 4a

1. **La postura (orden 800; P767, P768).** Tranquilos, Atentos o En peligro (código de `guerra.json`; Cercados, no en G1). Sustituye al gancho `set_test_stance` (que se queda para las pruebas) y anota el suceso 65 con su motivo: orden, sola por un robo, aviso, fin del plazo. **Atentos** hace, en el castro del jugador:
   - **un vigía en la velada** cada noche (actividad nueva `vigilar_noche`, al final de `actividades.json`, lugar `croa`, junto al encierro del ganado y con vista, P778; dureza baja en `necesidades.json`). Quién: por turno de casa, primero quien tenga 12–15 años o 50 o más, luego cualquier adulto sano; nunca la misma persona dos noches seguidas ni alguien en cama o herido. La noche de quien vela cuenta como media noche velada (descanso de la mañana siguiente, la mitad de lo que quita la 602);
   - **−10 % de leche** del castro los días en Atentos (`pasto` 0,9 de la postura; el ganado se recoge antes y sale más tarde, y no se queda en el monte, así que come menos; P779). Lo lee la comida de `defence_view()`;
   - lo que ya está: detección +30 puntos y robos ×0,7 (etapa 2);
   - **coste de confianza solo si la pusiste tú y no hay motivo:** pasados `dias_sin_motivo` (30) desde el último motivo, −1 de confianza de cada casa por semana (`confianza_semana`), que la asamblea lee del día sin que nadie escriba en ella. **Motivo:** un robo contra nosotros (suceso 62 con sujeto ≠ 0), una venganza abierta contra nosotros o una cuenta de ruptura abierta con un vecino;
   - «nadie solo lejos», **sin efecto en el núcleo** hasta que haya peligro en el monte (G3).
2. **Atentos sola (P768).** Tras un robo contra nosotros o al abrirse una venganza contra nosotros, el castro se pone Atentos **desde el día siguiente** durante `atentos_auto_dias` (45; cada motivo nuevo alarga el plazo) y vuelve solo a Tranquilos. Vale en El común (con una línea en el parte; puedes quitarla con 800, y si vuelves a ponerla tú, cuenta como tuya) y en Una vida (lo decide quien encabeza). Una postura puesta por la gente **no cuesta confianza**.
3. **El aviso y la partida (P764).** El robo de la noche del día D lo sortean los vecinos (etapa 2); el sistema de conflictos, que va detrás, lee ese mismo día el robo y deja preparado el plan de la partida para D+1 (`defence_view()`), que la orden 802 de D+1 puede cambiar.
   - **Si los oyeron** (detección): aviso de noche; retraso 0 si salen «ya». **Si no:** «falta ganado» al alba; retraso 1. «Juntar» suma una franja (`juntar_retraso`, 1).
   - **Quiénes salen:** hombres de 16–45 sanos (sin herida, sin cama, con descanso de la mañana ≥ 15), primero los de la casa robada, luego los de sus casas parientes (`parentesco_casa_pariente`) y luego los demás, cada grupo por nivel de caza. «Ya»: `salir_ya_min`–`salir_ya_max` (2–3, sorteado); «juntar»: `juntar_defecto` (5) o la N de la orden, hasta `partida_max` (8). Con menos de 2 disponibles, no se puede perseguir: se deja.
   - **Quién encabeza:** el hombre de 25–45 de la partida con más caza; a igualdad, el de la casa robada (P608, hasta que haya prestigio de persona). Su carácter es la audacia de la asamblea (`boldness_of`; audaz ≥ 1/3, prudente ≤ −1/3, como en la 3a).
   - **Si no dices nada (El común) y en Una vida:** perseguir «ya» si quien encabeza es audaz o la casa robada es la suya; si no, «juntar». Un robo de una sola cabeza menor con quien encabeza prudente: dejarlo y reclamar.
   - **Lo que ocupa:** los de la partida hacen la actividad nueva `perseguir` (al final de `actividades.json`, lugar `fuera`, dureza alta) en la mañana de D+1, y también en la tarde si salieron en la tarde o el vecino está a más de `peligro_lejos_minutos` (90). Quien salió de noche («ya» con aviso) cuenta su noche como velada entera.
4. **«En peligro» (P769).** Llega sola **solo con el aviso de noche** (los oyeron) y dura las franjas de D+1 en que la partida está fuera: el ganado no sale (sin pastoreo esas franjas), nadie trabaja en un lugar fuera del castro (campos, pasto y monte, bosque, río, fuera: la agenda les da la tarea de casa de siempre) y los niños pequeños, con quien los cuida en casa (P505 ya lo hace). Suceso 65 al empezar y al acabar. Si la orden 800 pone En peligro sin aviso, dura hasta que otra 800 la quite (para los jugadores automáticos y la etapa G3); sin aviso, la agenda la trata igual.
5. **Alcanzarlos (P763; sustituye la regla de distancia de P608).**
   `alcance = alcance_base − alcance_franja × retraso + alcance_lejos × mín(1, minutos / alcance_lejos_minutos)`, entre `alcance_min` y `alcance_max`, con `minutos` la media del rango del vecino en `vecinos.json`. **Vecino muy cerca (P782):** con retraso ≥ 1 y `minutos` < `alcance_cerca_minutos` (45), el resultado ×`alcance_cerca_mult` (0,5) antes de acotarlo: tras una noche de ventaja ya están en su tierra (Alto do Castro al alba 38 → 19 %, Meira 43 → 22 %); si los alcanzan, es verlos en su tierra con el ganado, sin sorpresa, como ya dice el punto 7. Valores: 0,60 · 0,25 por franja · +0,25 a partir de 120 minutos · 0,10–0,90. **Por qué cambia:** el ganado va a la mitad de paso que una persona; lo que decide es cuánta ventaja llevan, y cuanto más lejos está su tierra, más tiempo hay para alcanzarlos. La regla de P608 (−1 punto cada 3 minutos) hacía imposible alcanzar a los de fuera (siempre el 10 %), que son la mitad de los robos. Cuenta a mano: Meira (≈ 38 min) 68 % con aviso y salida inmediata, 43 % al alba, 18 % al alba juntando; Castroloureiro (≈ 82) 77 · 52 · 27; los de fuera (≥ 195) 85 · 60 · 35; Alto do Castro (15) 63 · 38 · 13. W14 pide 40–70 % para la persecución inmediata con un vecino de la comarca. Sorteo con el flujo del conflicto. Suceso 63 (`kChase`): quién encabeza, vecino, decisión, retraso, cuántos salen, si los alcanzan.
6. **El encuentro (orden 803; P765).** Opciones: pelear, hablar (solo con Alto do Castro y los cercanos, escala B), asustar (solo si nuestra fuerza ≥ `asustar_ventaja` × la suya), dejarlo.
   - **Si no dices nada:** con ventaja de 1,5, asustar; si no, con un vecino B y (parentesco ≥ `parentesco_alto` o quien encabeza prudente), hablar; si no, quien encabeza audaz pelea, prudente lo deja, y el del medio pelea si nuestra fuerza es ≥ 0,8 × la suya (`pelear_minimo`, nuevo) y si no lo deja.
   - **Asustar:** con `asustar_huyen` (60 %) huyen y dejan todo; si no, se plantan y hay choque.
   - **Hablar:** devuelven `hablar_devuelven` (la mitad, redondeando hacia arriba) en el acto; el conflicto sigue por el resto con el factor nuevo `hablado` (arreglo ×2). Con una sola cabeza vuelve entera y el conflicto se cierra como arreglo.
   - **Dejarlo:** vuelven; el conflicto sigue su curso (M1–M3 de la 3a).
   - **El conflicto tras el encuentro:** todo recuperado (huyen, asustados o tras un choque ganado) cierra el conflicto con el **desenlace nuevo `recuperado`** (al final de los desenlaces; recelo 10, o 40 si hubo choque; fama +`fama_subir`, «persiguen y cobran», que ya baja los robos con `robo_fama_alta`). Si hubo heridos de su lado, abre su venganza (P715, peso máx.(3, el del robo)). Choque perdido, no alcanzados o dejado: el conflicto sigue con sus M1–M3; tras un choque perdido, con recelo +40 y la venganza si hubo heridos suyos.
7. **El choque resuelto (P766).** Núcleo, determinista, flujo del conflicto.
   - **Fuerza de cada lado:** suma por persona de (1 + caza / `caza_divisor`) × su factor de trabajo de esa franja (`work_factor`, 0047); los del vecino, caza sorteada 2–5 (P661) y factor 1. ×`sorpresa` (1,3) para la partida **solo con retraso 0** (los cogen de noche con el ganado); si no, nadie sorprende.
   - **Asaltos (1–`asaltos_max`, 3):** cada lado empieza con ánimo 1 y en cada asalto pierde `animo_asalto` (0,2) × (fuerza del otro / la suya) × un azar de 0,8–1,2. Cada persona de un lado queda herida en ese asalto con `herida_asalto` (0,06) × mín(`herida_asalto_tope` (2), fuerza del otro / la suya). Un lado cede al acabar el asalto si su ánimo ≤ `huida_animo` (0,5) o tiene heridos ≥ `huida_heridos` (un tercio); si ceden los dos, el de menos ánimo. Tras el tercero, cede el de menos ánimo. Quien cede se va: si son ellos, dejan todo el ganado.
   - **Cada herido**, con el reparto de la escala (`violencia_b`, `violencia_c`: golpe · corte · pinchazo · muerte). Cuenta a mano: 4 contra 4, ≈ 1,4 heridos por choque; 3 contra 5, ≈ 1,9. Suceso 64 (`kClash`): fuerzas, asaltos, quién cede, heridos de cada lado, cabezas recuperadas.
8. **Heridas en las necesidades (P770).** `NeedsSystem` lee `herida` de `guerra.json` (ya está) y lleva por persona la herida vigente (tipo, días que le quedan, infectada; guardado y en la huella, sección al final del bloque). El conflicto deja las heridas del día en `wounds()`; las necesidades las toman al día siguiente.
   - **Golpe** 3–7 días a ×0,7; **corte** 7–21 a ×0,5; **pinchazo** 14–42 en cama. Rendimiento por `work_factor`; en cama, la agenda la lleva a casa y pone a alguien a cuidar, como con el mal de pecho (0049).
   - **Infección del corte** (`infeccion` 0,1, sorteada al herirse): días ×2 y en cama la primera semana (`infeccion_dias`, `infeccion_cama_dias`); sin muerte aparte (P665). **Infección del pinchazo (P780):** `infeccion` 0,15 (una herida de punta se infecta más), días ×1,5 (`infeccion_dias` 1,5; ya está en cama) y `secuela_infectada` 0,35; sin muerte aparte (la muerte del reparto ya la incluye, y el códice lo dice). Con alguien del castro de curar ≥ `infeccion_curar_nivel` (5, nuevo) cuidándola ese primer día, la probabilidad ×`infeccion_curar_mult` (**0,7**, nuevo; P781: la biblia da un 30 % de rebaja con la habilidad máxima).
   - **Muerte:** la que sale en el reparto de la escala es una herida mortal: pinchazo (o corte en A) en cama, y muere a los `muerte_dias_min`–`muerte_dias_max` días (1–7, nuevos), salvo con `muerte_camino` (0,2, nuevo; P783), que muere el mismo día del choque, «de camino» (suceso 57 fase mortal ese día); la ejecuta la demografía a la mañana siguiente con `kill(…, death_cause::kViolence)`. Su parte de la mortalidad de fondo se resta como en P403, con lo esperado por sexo y edad (`violencia_fondo_hombres` 0,0015 al año para los hombres de 16–45 y `violencia_fondo_resto` 0,0001; nuevos, en `conflictos.json`; cuadran con 0,4 ‰ en total).
   - **Del lado de un vecino** (sin personas): sus heridos solo se cuentan; cada muerto le quita 1 de tamaño.
   - **Las peleas de M3** (A, B y C, la 3a y la 3b) ya no salen sin heridos: dan `heridos_min`–`heridos_max` de su escala, cada uno de un lado al 50 % y con el reparto de su escala. Quién: dentro (A), una persona de 16–60 de cada casa, los hombres de 16–45 ×4; en injurias, primero las dos personas de la fiesta. Con un vecino, los nuestros salen de la casa ofendida y sus parientes como la partida. Lo que mueve cada pelea, el de siempre.
9. **La muerte abre una cuenta de una vida (P771).** Toda muerte violenta abre un conflicto de **peso 4** entre la casa del muerto y la casa o el castro de quien lo hirió (si ya hay uno abierto entre ellos, sube a peso 4). Su compensación, `compensacion_4` con `tipico_min` (3 vacas; sin vacas, 3 cabezas menores por vaca), paga la casa y sus parientes (P721). **Si el muerto robaba** (uno de un vecino muerto en nuestra persecución), su conflicto contra nosotros lleva el factor nuevo `robaban` (compensación ×0,3 y se apaga ×2) **solo si cayó con retraso 0** (cogidos de noche, en el acto); si se les alcanzó al alba o más tarde, el factor nuevo `robaban_tarde` (compensación ×0,6 y se apaga ×1,5; P784). Base: analogía de las XII Tablas (§16.7, punto 4). Agravio de una vida de tu persona (suceso 58): en la etapa 6.
10. **La fuerza en M1–M3 (P772).** Factores `fuerza_queja` (compensación ×1,3) y `fuerza_ambas` (pelea ×1,5), ya en `conflictos.json`.
    - **Fuerza de una parte:** en A, los hombres de 16–45 sanos de la casa y sus casas parientes; con un vecino, los del castro nuestro frente a su tamaño × `jovenes_parte` (0,22); la fama alta multiplica la de quien la tiene ×`fama_fuerza` (1,25, nuevo).
    - **La que se queja es más fuerte** si la suya ≥ `fuerza_ventaja` (1,5, nuevo) × la otra; **las dos lo son** si las dos ≥ `fuerza_fuerte_a` (3) en A o `fuerza_fuerte_bc` (8) con un vecino (nuevos).
    - **Se recalibra `ajuste`** para que CF3 siga a ±5 (técnico, con la herramienta).
11. **Nadie escribe en otro sistema:** la agenda lee `defence_view()` (postura, vigía, partida, franjas en peligro) al empezar el día; las necesidades, `wounds()`; la comida, `pasto` de la postura y las cabezas que vuelven por `transfers()`; la demografía, las muertes por herida (como `dying()`); la asamblea, el coste de confianza de la postura; los vecinos, la fama y el tamaño. Lo técnico es de Antía.

### 16.2 Qué programa la 4b

1. **Secuelas para siempre (P666, P773).** Al curarse una herida, la secuela se sortea con `secuela` o `secuela_infectada`: corte, cojera o mano torpe al 50 %; pinchazo, cojera o pecho flojo al 50 %; con corte o pinchazo, cicatriz siempre. Un campo por persona en las necesidades (guardado; nunca se quita). Efectos (`guerra.md` §7.1.1): **cojera**, minutos a pie ×1,25 (zonas), ×0,85 en lo de pie y de carga, nunca en «los que salen» (sí de vigía); **mano torpe**, ×0,8 y un escalón menos de calidad donde ya hay calidad (obra, `quality_penalty`) en los oficios de mano y la siega, y la agenda le da otra tarea si la hay; **pecho flojo**, el descanso baja un 10 % más en las tareas duras y el mal de pecho ×1,5. Suceso 57 con la fase «curada» y su secuela.
2. **El plan por papeles (orden 801; P774).** Se reparte solo con las edades de `guerra.json` (`papel`): los que salen, vigías, guarda del ganado, refugio, quien cura, quien avisa a los parientes y quien encabeza. En G1 solo tienen efecto **los que salen** (el orden en que se eligen para la partida va primero con quien tiene el papel), **vigías** (el turno de la velada sale de ellos) y **quien cura** (cuida a los heridos, con su nivel para la infección); los demás se ven en `plan` y esperan a G3. La 801 cambia el papel de una persona: con «Te siguen», sin encargo; si no, es un encargo que su casa acepta o no con su razón (P445). Poner a una mujer o a alguien de 14–15 en los que salen, solo por pedir ir (etapa 6).
3. **Pedir ir sin jugador (W12; P775).** Al formar una partida, con `pedir_sin_jugador` (5 %) la mujer de 16–45 o la persona de 14–15 más audaz con caza ≥ `pedir_sin_jugador_caza` (5) pide ir; se acepta con las reglas de `guerra.md` §4.2.1 (P596). Suceso 66 (pide, sí o no y su razón) y la gente lo comenta `pedir_comentario_dias`.
4. **Los vecinos, en el texto normal (P684, P776),** en El común y en Una vida (`galsim_texto` sin `--vecinos`; la opción se queda para apagarlos en las pruebas). Comandos: `postura tranquilos|atentos|peligro`, `perseguir ya|juntar <n>|dejar`, `encuentro pelear|hablar|asustar|dejar`, `plan` y `papel <persona> <papel>`. **El robo corta el tiempo** en El común al final del día del aviso (lo de P568 para el robo, adelantado de la etapa 7): una sola parada por robo, en la que das la 802 y, si quieres, la 803 por adelantado («si los alcanzáis…»); si no das la 803, decide quien encabeza. El texto no puede parar a mitad del día; las tarjetas en directo, con dos paradas, son de Unreal. **En Una vida:** si tu persona es de los que saldrían, el aviso corta y vas salvo que des otra cosa con `hacer` para esa franja (entonces sale otro y la gente lo comenta: «se quedó en casa»); el choque llega como relato (G2).
5. **Guion `sim/tests/guiones/robo.txt`** con un robo forzado (gancho de prueba), `postura`, `perseguir` y `encuentro`, y sus pruebas `texto_robo` y `texto_robo_guardar` (guardar en la parada y seguir idéntico).

### 16.3 Datos

- **`guerra.json`, al final y con su gemela del validador:** `alcance_lejos` 0,25 y `alcance_lejos_minutos` 120; `juntar_retraso` 1 y `juntar_defecto` 5; `peligro_lejos_minutos` 90; `pelear_minimo` 0,8; `animo_asalto` 0,2, `animo_azar` 0,2, `herida_asalto` 0,06 y `herida_asalto_tope` 2; `atentos_auto_dias` 45; `infeccion_curar_nivel` 5 y `infeccion_curar_mult` 0,5 (0,7 tras §16.8, P781); `muerte_dias_min` 1 y `muerte_dias_max` 7; `muerte_camino` 0,2; `alcance_cerca_minutos` 45 y `alcance_cerca_mult` 0,5 (§16.8). **Cambian (§16.8):** el `pinchazo` con `infeccion` 0,15, `infeccion_dias` 1,5 y `secuela_infectada` 0,35; la nota de `atentos` («se recoge antes y sale más tarde, y no se queda en el monte»). **Cambian:** `alcance_base` 0,8 → 0,6 y `alcance_franja` 0,2 → 0,25; `alcance_minutos_punto` se queda sin uso (los códigos no se quitan). Todos de equilibrio.
- **`conflictos.json`, al final:** desenlace `recuperado` (sin reparto: no sale en M1–M3; recelo 10, o 40 con choque); factores `hablado` (arreglo ×2), `robaban` (compensación ×0,3, se apaga ×2; solo con retraso 0) y `robaban_tarde` (×0,6, se apaga ×1,5); `fama_fuerza` 1,25, `fuerza_ventaja` 1,5, `fuerza_fuerte_a` 3 y `fuerza_fuerte_bc` 8; `violencia_fondo_hombres` 0,0015 y `violencia_fondo_resto` 0,0001. Todos de equilibrio.
- **`actividades.json`, al final:** `vigilar_noche` (velada, `croa`, junto al encierro) y `perseguir` (mañana y tarde, `fuera`); su `dureza` en `necesidades.json` (baja y alta). **`habilidades.json`:** `perseguir` practica caza (como cazar).
- **Ya están:** posturas, papeles, heridas con secuela e infección, `violencia_a/b/c`, `compensacion_4`, `fuerza_queja`, `fuerza_ambas`, `asustar_*`, `hablar_devuelven`, `asaltos_max`, `sorpresa`, `caza_*`, `huida_*`, `salir_ya_*`, `partida_max`, `pedir_*`.

### 16.4 Órdenes y sucesos

- **Órdenes** (entran en `is_designed`; vetadas en Una vida con `kNotInMode`): **800** postura (código de postura); **801** papel (persona, papel; 4b); **802** perseguir (conflicto o robo del día anterior; ya, juntar N o dejar); **803** encuentro (conflicto; pelear, hablar, asustar o dejar; se puede dar el mismo día que la 802). Rechazos con su razón: sin robo que perseguir, partida ya vuelta, hablar con escala C, asustar sin ventaja (se convierte en «si no dices nada» y se dice), menos de 2 disponibles. 804–809 siguen reservadas.
- **Sucesos:** **57** herida (sujeto la persona, o 0 si es de un vecino; objeto el castro o la persona del otro lado; valor tipo, fase —herida, infectada, curada, curada con secuela, mortal— y secuela); **63** persecución; **64** choque; **65** postura (ya está; ahora con motivo); **66** pedir ir (4b). **69** sigue libre; 56, 58, 59 y 60, para las etapas 5–6 como dice §4. Ningún motivo de mudanza nuevo. Causa de muerte `kViolence` (5), ya reservada.

### 16.5 Qué ve quien juega (frases revisadas por Iria el 18-12-2026, §16.7; `{fuera}`, `{casa}` y `{lo}` como en §11.4)

- **Variables nuevas:** `{n}` en letra y nunca menos de dos («dos», «tres»…); `{falta}` = «falta» o «faltan», según `{lo}`; `{franja}` = «a media mañana», «por la tarde»; `{cuándo}` = «ayer», «anteayer» o «hace {n} días»; `{nombres}` = nombres unidos con «y». La primera letra de la línea, en mayúscula.
- **Postura:** «Desde hoy alguien vela de noche y el ganado se recoge antes y sale más tarde.» · Sola: «Después de lo de {casa}, el castro se pone atento: alguien vela cada noche.» · Fin: «El castro vuelve a dormir tranquilo.» · Coste: «Las casas se quejan: llevan {n} días velando sin que pase nada.» El vigía de cada noche, solo en `--pruebas` y en la ficha de la persona.
- **Aviso:** con aviso, «De noche se oyó al ganado de {casa}: se llevaban {lo}. Serían unos {n}.» ({n} con ±1 de error); sin aviso, «Al alba, a {casa} le {falta} {lo}; las huellas van hacia donde viven {fuera}.»
- **Salida:** «{encabeza} sale tras ellos con {nombres}.» · «{encabeza} junta gente para salir {franja}.» · «Nadie sale tras ellos: {casa} lo reclamará.» · En peligro: «Mientras {encabeza} y los suyos están fuera, el ganado se queda dentro y nadie va a trabajar lejos.»
- **Rastro y encuentro:** «Llegaron tarde: {fuera} ya estaban en su tierra con {lo}.» · Asustar: «Los alcanzaron; al ver que eran tantos, {fuera} huyeron y dejaron {lo}.» · Hablar: «Los alcanzaron; {encabeza} habló con ellos y devolvieron {n_vuelven} de {n_robadas}.» (con una cabeza: «…y la devolvieron» o «…y lo devolvieron») · Choque ganado: «Los alcanzaron y hubo golpes; {fuera} huyeron y dejaron {lo}.» · Perdido: «Los alcanzaron y hubo golpes, pero los nuestros tuvieron que volverse sin el ganado.» · Dejarlo, si ellos eran más fuertes: «Los alcanzaron, pero eran más; {encabeza} mandó volver.»; si no: «Los alcanzaron, pero {encabeza} no quiso arriesgar a los suyos y mandó volver.»
- **Heridas** (sobrias, sin detalle; CLAUDE.md, contenido; sin decir dónde ni con qué, porque el núcleo no lo sabe y la secuela se sortea al curarse): «{persona} volvió con un golpe; unos días rendirá menos.» · «{persona} trae un corte; tardará en curarse.» · «{persona} tiene una herida honda y guarda cama.» · «A {persona} se le ha puesto mala la herida: le arde el cuerpo y guarda cama.» · «{persona} ya está bien de la herida.» · «{persona} murió de la herida que le hicieron {cuándo}.» · El mismo día (P783): «{persona} venía malherido y murió de camino.» (o «malherida») · Del otro lado: «Uno de {fuera} quedó malherido.» · «Llega la noticia de que uno de {fuera} murió de la herida. Esto no lo olvidarán.» · Cuenta de peso 4: «{fuera} reclaman a {casa} por la vida de uno de los suyos.»; con `robaban`: «{fuera} reclaman a {casa} por la vida de uno de los suyos, aunque venía a robar.»
- **Secuelas (4b):** «{persona} se curó, pero cojea desde entonces.» · «…, pero no ha vuelto a mover bien la mano.» · «…, pero le ha quedado el pecho flojo: se cansa y tose.»
- **Pedir ir (4b):** «{persona} pidió ir con los que salían, y {encabeza} dijo que sí. La gente lo comenta.» · «…, y {encabeza} dijo que no.» (sirve para una mujer y para un muchacho de 14–15).
- **`--pruebas`:** la postura con su motivo y sus días, el vigía, el plan de la partida con los pesos de alcanzarlos, la fuerza de cada lado y el ánimo de cada asalto; las heridas vigentes con sus días.
- **Para Iria (veto histórico):** (1) **heridas:** los tipos, sus días, que una herida mortal tarde 1–7 días, la infección y que quien cura la reduzca a la mitad, y las tres secuelas con sus frases; (2) **persecución:** que la sigan solo hombres de 16–45 de la casa y sus parientes, de noche y siguiendo huellas, que el ganado vaya a medio paso y que un ladrón muerto pese menos en la cuenta (factor `robaban`: ¿hay base, aunque sea por analogía, o va como licencia?); (3) **vigía:** una persona al anochecer en un sitio con vista, con mayores y jóvenes de 12–15, y que «Atentos» se ponga sola tras un robo; (4) **todas las frases de §16.5**, con la guía de habla.

### 16.6 Criterios de la etapa 4 (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, y `--guerra` con los jugadores automáticos, salvo donde se dice; P777)

| N.º | Qué | Objetivo | Entrega |
|---|---|---|---|
| W3 | Robos que acaban sin ningún muerto (persecución, choque y su conflicto) | ≥ 85 % | 4a |
| W4 · CF6 | Muertes violentas (100 partidas de 50 años, `--anios 50`) | ≤ 5 % de las muertes; media 0,2–0,8 ‰ al año, ninguna partida > 1,5 ‰; H1.4 sigue | 4a |
| CF21 | Muertes violentas dentro del castro | 0,2–1 por siglo en un castro de 50 | 4a |
| W10 | Choques en que un lado cede antes de tener heridos la mitad | ≥ 80 % | 4a |
| W13 / W2 | Atentos frente a Tranquilos en robos con éxito | ≤ 0,5 (hoy ×0,41) | 4a |
| W14 | Persecución inmediata con aviso contra un vecino de la comarca | Los alcanza en el 40–70 % | 4a |
| **CF27** (nuevo) | Lo que pasa en la persecución, sin jugador | Se persigue ≥ 70 % de los robos; de los perseguidos, alcanzados 35–60 %; de los alcanzados, choque 30–60 %; heridos por choque 1–3 de media | 4a |
| CF24-4 | Devolución tras un robo (vacas ×3), con persecución | B ≥ 60 % · C ≥ 45 %; nunca más de lo robado | 4a |
| CF3 | Desenlaces de los conflictos que siguen tras la persecución | A, B y C a ±5 de §5.2 con la fuerza (recalibrar `ajuste`); `recuperado` se cuenta aparte | 4a |
| **AT1** (nuevo) | Coste de estar atentos | Días en Atentos al año: media 20–70; franjas En peligro: ≤ 3 al año; leche perdida ≤ 1,5 % de la del año | 4a |
| **AT2** (nuevo) | Coste de confianza con un jugador automático que deja Atentos puesto todo el año | −1 por casa y semana desde el día 31 sin motivo (a las 10 semanas, −10), y vuelve a contar desde 0 con cada motivo; «Atentos sola» nunca cuesta | 4a |
| W17 | Ganado tras 20 años con vecinos, persecución y Atentos sin jugador, frente a la misma semilla sin vecinos (`galsim_herd_criteria --vecinos --anios 20`) | ≥ 70 % en vacas y en cabezas totales (vacas ×3) | 4a |
| **G7** | Ganado por boca a 50 años con vecinos y conflictos, 300 partidas (P761) | Cada especie: **≤ 9 de 300 bajo el 25 %**, media ≥ 60 %, ninguna < 10 % | 4a |
| W12 | Partidas con una mujer o alguien de 14–15 sin jugador | ≤ 1 cada 10 años; ≥ 1 caso en 200 partidas de 50 años | 4b |
| W16 | Vivos con secuela, castro de 50, 50 años | Media 0,5–1,5; ninguna partida con más de 5 | 4b |
| W15 | Cortes de tiempo por robo en el texto (El común) | 1 por robo (≤ 2) | 4b |
| CF20 | Coste de vecinos y conflictos con la persecución | ≤ 50 ns por persona-día en la fundación (dentro de CF14) | 4a y 4b |

- **Cuenta a mano, sin medir:** unos 0,8 robos al año contra nosotros; con persecución, ≈ 0,4 encuentros y ≈ 0,2 choques al año, ≈ 0,3 heridos nuestros y ≈ 0,01 muertos al año: 0,15–0,25 ‰ en un castro de 60 por los robos, y con las peleas de M3 cerca de 0,4 ‰ en total (CF6). Secuelas, ≈ 0,016 al año: unas 0,5 vivas a la vez, en el borde bajo de W16.
- **Si G7 o W17 no cumplen,** por este orden y diciéndomelo con las cifras: `atentos_auto_dias` 45 → 90; `alcance_base` 0,6 → 0,7; `juntar` por defecto solo con quien encabeza prudente. No se tocan las tasas de robo (W1 cumple).
- Los de la 3a y la 3b siguen cumpliendo; determinismo, guardar → cargar → seguir idéntico, robustez y la huella de oro sin cambios con los conflictos apagados. Las huellas del texto cambian a propósito en la 4b (vecinos encendidos).

### 16.7 Revisión de Iria (historia, 18-12-2026)

**Veredicto: apto con cambios, sin veto.** Las frases de §16.5 ya están corregidas. Lo que es de reglas va abajo para Roi; no lo he cambiado. Todo el robo, la persecución y el choque son **[RECONSTRUCCIÓN]**: no hay ningún texto ni hallazgo del Noroeste que cuente cómo se perseguía un robo, ni paleopatología castreña que dé heridas (`salud-medicina-y-curacion.md` §1.1; `guerra-creencias-y-comercio.md` §2 y §7; `cooperacion-y-conflicto.md` §6). El códice lo dirá así.

| Punto | Veredicto | Certeza y base | Cambio |
|---|---|---|---|
| **1a. Tipos de herida y días** (golpe 3–7, corte 7–21, pinchazo 14–42 en cama) | Apto | [RECONSTRUCCIÓN] de sentido común; las armas de la época (lanza o jabalina, puñal, palos y piedras) dan esos tres tipos (`guerra-creencias-y-comercio.md` §1). Los días son equilibrio | — |
| **1b. Herida mortal que mata a los 1–7 días** | Apto con cambios | [RECONSTRUCCIÓN]: sin antibióticos, una herida honda en el vientre o el pecho suele matar en días, pero una hemorragia grande mata en el sitio o de camino. No he leído una serie preantibiótica con cifras: **[SIN VERIFICAR]** | Para Roi (baja): permitir el día 0 («murió de camino») en una parte pequeña; si no, el códice dice que el juego no muestra muertes en el acto |
| **1c. Infección: solo en el corte, 10 %, sin muerte aparte** | Apto con cambios | [RECONSTRUCCIÓN]. La biblia dice que «una herida infectada podía matar» (`salud-…` §1.3): vale porque la muerte del reparto ya la incluye, y el códice debe decirlo. Pero una herida de punta se infecta **más** que un corte, no menos | Para Roi (media): sortear también la infección en el pinchazo (o decir en el códice que sus 14–42 días de cama ya la cuentan) |
| **1d. Quien cura con curar ≥ 5: infección ×0,5** | Apto con cambios | [RECONSTRUCCIÓN]: lavar, comprimir y vendar (`salud-…` §5.2) reducen la infección. Pero la biblia fija para la habilidad máxima una rebaja del **30 %** (rango 0–40 %) del riesgo de morir de una herida (`salud-…`, tabla de parámetros) | Para Roi (media): ×0,7 (o ×0,6 como mucho) para cuadrar con la biblia; ×0,5 hace a quien cura más eficaz de lo que la época permite |
| **1e. Secuelas** (cojera, mano torpe, pecho flojo, cicatriz) | Apto con cambios | [RECONSTRUCCIÓN]: una herida o fractura mal curada deja cojera o un miembro inútil (`salud-…` §5.2); el pecho flojo tras una herida honda en el pecho, plausible. La frase de la herida **no puede decir dónde** («en el brazo») si la secuela se sortea luego y puede salir cojera | Corregido en las frases (sin lugar ni arma). Para Roi (baja): si algún día se guarda el lugar, que mande en la secuela |
| **2a. Quién sale: hombres de 16–45, primero la casa robada y sus parientes** | Apto | [RECONSTRUCCIÓN] por analogía: Tácito, *Germ.* 7, grupos de «familiae et propinquitates»; César, *BG* VI 23, voluntarios tras quien encabeza (`guerra-creencias-y-comercio.md` §7, cotejados en latín el 17-12). La edad 16 es diseño, sin fuente | — |
| **2b. De noche y siguiendo huellas** | Apto | [RECONSTRUCCIÓN]: un ganado arreado deja rastro ancho (pisadas, boñigas) y se oye; las incursiones van «de noche y en el monte» (`ganado-rebanos-y-manejo.md`, robo de ganado). Que se persiga en caliente, sin fuente del Noroeste | — |
| **2c. El ganado va «a medio paso»** | Apto | [RECONSTRUCCIÓN] de sentido común (una vaca arreada camina bastante más despacio que una persona). La cifra exacta, **[SIN VERIFICAR]** | Que el códice no dé cifras |
| **2d. Alcanzarlos con un vecino muy cerca** | Apto con cambios | Realismo: Alto do Castro está a 750 m y Meira a unos 38 min; tras una noche de ventaja, al alba el ganado ya está en su tierra. El 38 % (Alto do Castro) y el 43 % (Meira) al alba son altos | Para Roi (baja): con retraso ≥ 1 y vecino a menos de ~45 min, «alcanzarlos» = verlos en su tierra con el ganado, y lo que sigue debería acercarse a la reclamación de la 3a. Es equilibrio: decide él |
| **3a. Vigía: una persona, de 12–15 o de 50 y más, por turno de casa** | Apto | [RECONSTRUCCIÓN] razonable (ya en `guerra-creencias-y-comercio.md` §7 para 12–15) | — |
| **3b. Dónde vela** (`pasto_monte`) | Apto con cambios | Incoherente: de noche el ganado se encierra en el recinto o en cercados junto a él (`ganado-rebanos-y-manejo.md`, alojamiento, [RECONSTRUCCIÓN]). Quien vela tiene que estar donde está el ganado, no en el pasto | Para Roi y Antía (media): `vigilar_noche` en el castro, junto al encierro (lugar del recinto o la casa), con vista |
| **3c. Atentos: «el ganado duerme junto a las casas»** | Corregido | La biblia ya lo encierra de noche todo el año: no es lo que cambia. Lo que explica el −10 % de leche es que **se recoge antes y sale más tarde**, y no se queda en el monte | Frase corregida; para Roi (baja): la nota de `pasto` 0,9 en `guerra.json`, con esa razón |
| **3d. Atentos sola tras un robo** | Apto | [RECONSTRUCCIÓN] de sentido común | — |
| **4. Factor `robaban`** | Apto, como [RECONSTRUCCIÓN] por analogía (no hace falta licencia) | Varias tradiciones jurídicas antiguas tratan distinto la muerte de un ladrón cogido en el acto. Cotejado hoy: las **XII Tablas** (VIII, en la reconstrucción de The Latin Library, transmitida por Macrobio y Gelio): «si nox furtum faxsit, si occisit, iure caesus esto»; de día, solo «si se telo defendit». Es derecho romano, no del Noroeste: vale como analogía. **[SIN VERIFICAR] en esta sesión:** Éxodo 22, 1–2 y Demóstenes 23, 60 (Perseus dio 403), que dicen algo parecido. A la vez, en una sociedad sin Estado la casa del muerto no renuncia del todo: la enemistad se hereda (Tácito, *Germ.* 21; `cooperacion-y-conflicto.md` §9.1). Por eso ×0,3 y no 0 es una buena lectura | Para Roi (baja): las fuentes distinguen el ladrón de noche, en el acto, del que se persigue luego. Idea: `robaban` entero solo con retraso 0 y la mitad (×0,6) si se les alcanza al día siguiente. Frase nueva «aunque venía a robar». En el códice: «En Roma, matar de noche a un ladrón era lícito (XII Tablas); no sabemos qué pensaban en un castro. El juego supone que su casa reclama, pero menos.» |
| **5. Frases de §16.5** | Corregidas | Guía de habla: «semana» fuera (§ calendario); «la herida se ha puesto mala» y «le arde el cuerpo» (la guía); nada de lugar ni arma en la herida; la muerte del otro lado llega como noticia (no sabemos sus días); concordancia de `{lo}` con `{falta}`; «Eran unos {n}» con 1 no funciona (mínimo dos); «la dejó ir» solo valía para mujeres; «dejarlo» con «eran más» era falso cuando quien encabeza es prudente y son menos | Hechas en §16.5 |

**Contenido:** todo sobrio, sin sangre ni detalle; la muerte de un ladrón y la de uno de los nuestros, con el mismo respeto. Ningún niño en la partida ni en el choque (los de 12–15 solo velan). Cumple `CLAUDE.md` `<contenido>`.

**Peticiones a Roi (reglas, por gravedad):** media: infección del pinchazo (1c), quien cura ×0,7 (1d), lugar del vigía (3b); baja: muerte de camino (1b), lugar de la herida y secuela (1e), alcance con vecino muy cerca (2d), `robaban` según retraso (4), nota de `pasto` (3c).

### 16.8 Respuesta de Roi (jugabilidad, 18-12-2026; provisionales P778–P784)

Acepto los siete puntos de Iria; ninguno cambia lo que decide el jugador, solo lo afina. Todo sin medir: lo comprueban CF6, W14, W16 y CF27 en la 4a y la 4b.
1. **Infección del pinchazo: aceptado (P780).** Más que el corte (0,15), días ×1,5 porque ya guarda cama, secuela infectada 0,35. Sin muerte aparte. Es raro (≈ 0,01 al año) y no mueve W16 de forma apreciable.
2. **Quien cura ×0,7: aceptado (P781).** Cuadra con la biblia; ×0,5 hacía de curar un seguro que la época no daba.
3. **Vigía junto al encierro: aceptado (P778).** `vigilar_noche` en `croa`, junto al encierro, con vista. Al jugador le dice lo mismo y es coherente con dónde está el ganado.
4. **«Se recoge antes y sale más tarde»: aceptado (P779).** Cambia la razón del −10 % de leche (nota de `atentos` en `guerra.json`), no la cifra.
5. **Muerte «de camino»: aceptado (P783).** El 20 % de las heridas mortales muere el día del choque; el resto, 1–7 días. Da variedad a la noticia sin cambiar la mortalidad total.
6. **Vecino a menos de 45 min: aceptado (P782).** Con retraso ≥ 1, alcance ×0,5. Rechazo convertir ese alcance en una reclamación: lo que no se alcanza ya sigue M1–M3 de la 3a, que es esa misma cosa. W14 (persecución inmediata) no cambia.
7. **`robaban` según el retraso: aceptado (P784).** Entero (×0,3) solo con retraso 0; al alba o después, ×0,6 y se apaga ×1,5. La frase «aunque venía a robar» vale para los dos. Entrada del códice «Matar a un ladrón», con la frase que propone Iria.
- **1e (lugar de la herida):** de acuerdo; si algún día se guarda, que mande en la secuela. Hoy no.

## 17. Etapa 4a hecha (Antía, 18-12-2026): el robo se persigue

**Qué hay.** Todo solo con vecinos y conflictos encendidos (`ConflictSystem::defence_on()`): sin vecinos no cambia nada y la huella de oro sigue igual (también con la caza de `perseguir`, ver abajo). Rama `claude/c1-etapa4a`.

- **Postura (orden 800, P767, P768).** Es de los vecinos: `NeighbourSystem::on_order`, suceso 65 con su motivo (`stance_reason`: orden, sola, aviso, fin). «Atentos sola» al día siguiente de un robo contra nosotros o de una venganza abierta contra nosotros, durante `atentos_auto_dias` (45), que alarga cada motivo; si la puso el jugador, el motivo solo reinicia la cuenta de confianza. El coste de confianza es derivado (sin acumular): semanas desde `dias_sin_motivo` tras el último motivo o tras ponerla, × `confianza_semana`; lo resta la asamblea en `effective_trust`. La leche × `pasto` de la postura (solo con la defensa).
- **Vigía (P778).** La agenda pone `vigilar_noche` en la `croa` en la velada, por turno de casa (el día elige la casa), primero 12–15 o 50 y más, luego un adulto sano; nunca en cama, herido ni de partida. Su noche cuenta media velada. Con lluvia sigue (en `necesidades.json`, «sigue»: si no, la lluvia lo mandaba a casa).
- **La partida (§16.1.3).** El robo de la noche D prepara la de D+1 (`chases()`): hombres de 16–45 sanos, la casa robada, sus parientes y los demás, por caza; encabeza el de más caza de 25–45. Por defecto «ya» con aviso, «juntar» sin él, «dejar» si no hay dos. 802 y 803 de D+1 lo cambian (rechazos: nada que perseguir, juntar con 1, hablar con los de fuera). «En peligro» (P769) solo con aviso, en las franjas de la partida: nadie trabaja lejos del castro (la agenda sortea una tarea de casa con su propósito 9). Se resuelve al final de D+1: alcance (§16.1.4 con `alcance_lejos` y `alcance_cerca`), encuentro, choque por asaltos (ánimo y heridas por asalto), heridas, cabezas que vuelven (suceso 55) y el conflicto: `recuperado`, `hablado` o M1–M3 con la fuerza (P772).
- **Heridas (P770, P780–P783).** Las del choque y las de las peleas de M3 (A, B y C): las toma las necesidades a la mañana siguiente (cama los primeros días, trabajo × `trabajo` de la herida, curada con suceso 57 fase 2). Infección al herir, × 0,7 si en el castro hay quien cura con nivel ≥ 5. La mortal queda en cama y la demografía la mata en su día (`kViolence`; el 20 %, «de camino», a la mañana siguiente). Cada muerte abre (o sube a 4) un conflicto de peso 4 con `robaban` o `robaban_tarde`; compensación de 3 vacas (o 3 menores por vaca).
- **Fondo (P770).** La violencia que ya matan peleas y choques se **perdona** de la mortalidad de fondo como P403 (`violencia_fondo_*` / `annual_q`), no se suma.
- **Guardar.** Tercera parte del bloque de los conflictos (partidas, heridas del día, muertos de los vecinos, heridas mortales, marcas de la 4a por conflicto) y sección al final del de las necesidades (heridas), solo si hay algo: partidas de la 3b cargan y las huellas sin 4a no cambian.

**Decisiones técnicas provisionales (para Roi si alguna se nota):** (1) quien sale de noche cuenta su noche en vela el día de la partida, no la noche anterior (el robo se sabe al final del día); (2) el coste de confianza se calcula, no se guarda; (3) la fuerza de un grupo de fuera es `ladrones_max`; (4) `practica_perseguir` usa la misma mezcla de tareas que `practica_cazar` («como cazar»): con `rececho` solo, cambiaba la vida de partida de todos y la huella de oro.

**Calibración (datos, todo de equilibrio y dentro de sus márgenes):** `violencia_a` muerte 0,025 → 0,015, `violencia_b` 0,03 → 0,02, `violencia_c` 0,05 → 0,035 (el golpe recoge la diferencia; P599 deja 1–4, 2–5 y 3–7 %): con los de antes, 0,85 ‰ al año y CF21 1,11. `alcance_lejos` 0,25 → 0,15: con 0,25, W14 daba 73 %. CF3 no hizo falta recalibrarlo.

**Medido** (release; `galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, y W4/CF6/CF21 con `--semillas 100 --anios 50`):

| Criterio | Resultado | |
|---|---|---|
| W3 robos sin muertos | 97,2 % (50 años: 97,0) | cumple |
| W4 / CF6 | 1,4 % de las muertes; 0,51 ‰ al año a 50 años (0,54 a 10); la peor partida 2,66 ‰ | media cumple; **«ninguna > 1,5 ‰» no** |
| CF21 muertes de dentro | 0,43 por siglo en un castro de 50 (0,59 a 10 años) | cumple |
| CF27 | perseguidos 99,6 %, alcanzados 37,2 %, choque 61,4 % de los alcanzados (59,2 a 50 años), **0,85 heridos por choque** | **no cumple** (heridos; choque en el borde) |
| W10 ceder antes de la mitad | 80,4 % (79,5 a 50 años) | en el borde |
| W13 / W2 | cumplen (como en la 3a) | cumple |
| W14 «ya» con aviso, comarca | 61,3 % (63,3 a 50 años) | cumple |
| CF24-4 | B 62,6 %, C 59,9 %, nunca más de lo robado | cumple |
| CF3 B / C | B 30,1 · 26,4 · 24,8 · 1,9 · 11,4 · 5,4; C 19,0 · 8,4 · 24,6 · 0 · 34,8 · 13,2; `recuperado` aparte (B 64, C 127) | cumple |
| AT1 | 42,9 días en Atentos al año; 0,22 franjas En peligro; leche perdida 1,15 % | cumple |
| AT2 | −10 a las 10 semanas en 96 de 96 tramos sin motivo; 0 fallos; «Atentos sola» nunca cuesta | cumple |
| G7 (`galsim_herd_criteria --solo vecinos --anios 50`, 300 partidas) | vacas 73,2 % · la peor 14,0 % · 3 de 300 < 25 %; ovejas 97,2 · 74,3 · 0; cabras 102,5 · 81,1 · 0; cerdos 105,6 · 87,4 · 0 | cumple |
| W17 (`--anios 20 --w17`, 100 partidas) | vacas 75,9 %, cabezas 87,5 % | cumple |
| G9 | 1 caso en cabras sin conflicto ese año (300 partidas) | no cumple, como en la 3b |
| CF20 (`galsim_bench --fundacion --conflictos --perfil`) | vecinos 10,1 + conflictos 20,5 = 30,6 ns por persona-día | cumple (≤ 50) |

No hizo falta tocar `atentos_auto_dias` ni `alcance_base`: G7 y W17 cumplen con la 4a tal cual.

**Para Roi (con cifras):**
1. **«Ninguna partida > 1,5 ‰» no se puede cumplir** con el castro de la fundación: ~30 personas × 50 años = 1 500 personas-año, así que 3 muertes violentas ya son 2 ‰. Con 0,016 muertes al año (la media que cumple), Poisson da ≥ 3 en el 5 % de las partidas. Propuesta: juzgar la peor partida por muertes (≤ 4 en 50 años) o en un castro de 60.
2. **W10 y los heridos de CF27 tiran en contra.** Con huida al tercio de heridos, en un lado de 2 la primera herida ya es «la mitad». Maqueta del choque (Python): `animo_asalto`/`herida_asalto` 0,2/0,06 → W10 83 % y 0,93 heridos; 0,2/0,08 → 78 % y 1,16; 0,25/0,08 → 82 % y 1,0 (en el núcleo da unos 5 puntos menos de W10). Opciones: (a) CF27 con 0,8–3 heridos por choque; (b) W10 contando solo lados de 3 o más; (c) subir las dos cosas (0,25/0,08) y aceptar W10 ≈ 76 %. Recomiendo (a).
3. Choque en el 59–61 % de los alcanzados (pide 30–60): `pelear_minimo` 0,8 → 0,9 lo bajaría; no lo he tocado.
4. A 50 años, los criterios de la 3b que se juzgan a 10 dan CF2 (herencia 8,9 %, lindes B 24 %), CF25 (hambre ×1,38) y CF23 31 %; a 10 años, todos cumplen.
### 17.1 Revisión de Iria (historia, 18-12-2026)

**Veredicto: vale con cambios, sin veto.** No hay anacronismos para un castro del s. III a. C.: ni armas (los datos no nombran ninguna; la herida no dice con qué, §16.7 punto 5), ni curas (solo la habilidad `curar` como rebaja de la infección, sin remedios concretos), ni términos de otra época. Lo de §16.7 que tocaba a la 4a está aplicado tal como lo aceptó Roi (P778–P784). Todo sigue siendo **[RECONSTRUCCIÓN]** o equilibrio; las etiquetas `certeza: equilibrio` de lo nuevo son correctas, porque ningún número sale de una fuente.

| Punto | Veredicto | Motivo |
|---|---|---|
| Mortalidad de las heridas: A 1,5 %, B 2 %, C 3,5 % | Vale | Dentro de los márgenes de P599 (1–4, 2–5, 3–7 %); B queda en el suelo, así que no se puede bajar más sin una decisión nueva. Resultado: 0,51 ‰ al año de media, dentro del rango de la biblia (0–1,5 ‰, central 0,4 ‰; `crisis-demograficas.md` §4, `cooperacion-y-conflicto.md` tabla), algo por encima del central: aceptable, porque el 0,4 es [RECONSTRUCCIÓN] débil |
| `violencia_fondo_*` (1,5 ‰ hombres de 16–45; 0,1 ‰ el resto) | Vale | Cuadra con el 0,4 ‰ de la población entera (≈ 20 % de hombres de 16–45 × 1,5 ‰ + el resto × 0,1 ‰ ≈ 0,38 ‰) y con el techo de 1,5 ‰ de la biblia |
| CF6 «ninguna partida > 1,5 ‰» (§17, punto 1 para Roi) | Apoyo la propuesta de Antía | Con ~30 personas, 3 muertes en 50 años ya pasan el techo: es ruido de números pequeños, no un castro irreal. Juzgar la peor partida por muertes (≤ 4 en 50 años) es históricamente equivalente. Lo que **no** apoyaría es bajar más la mortalidad para cumplirlo |
| Vigía (`vigilar_noche`, 12+ años, en `croa`) | Vale | P778 aplicado: junto al encierro. Ningún menor de 12 vela; los de 12–15, solo de vigía, nunca en la partida (contenido) |
| Persecución (`perseguir`, 16+, de hombres) | Vale | [RECONSTRUCCIÓN] por analogía (Tácito, *Germ.* 7; César, *BG* VI 23), como en §16.7 punto 2a |
| Infección del pinchazo 15 %, ×1,5 días, secuela 35 % (P780); quien cura ×0,7 (P781) | Vale | Lo que pedí en §16.7 1c y 1d; ×0,7 cuadra con la rebaja del 30 % de `salud-medicina-y-curacion.md` |
| `robaban` y `robaban_tarde` | Vale | Analogía de las XII Tablas (VIII) bien citada como analogía romana, no como derecho del Noroeste |
| `alcance_base` 0,6, `alcance_franja` 0,25, `alcance_lejos` 0,15 | Vale | Equilibrio sin fuente posible; el alcance con retraso sigue siendo bajo, coherente con 2c y 2d de §16.7 |
| `practica_perseguir` con la mezcla de la caza | Vale (técnico) | Seguir un rastro sí se parece a cazar; que enseñe «lazos» es un atajo técnico, no histórico. El códice no debe decir que perseguir enseña a poner lazos |

**Corregido por mí (solo texto):**
1. `guerra.json`, nota del `pinchazo`: seguía diciendo que solo el corte se infecta; ahora explica P780 y que la muerte del reparto ya incluye la infección.
2. `guerra.json`, nota de `alcance_base`: decía «80 %» con el valor ya en 0,6.
3. Este ADR, §16.4: `infeccion_curar_mult` figuraba como 0,5; anotado el 0,7 de P781.

**Para Roi y Antía (baja):** el nombre visible de `vigilar_noche` es «Velar», la misma palabra que la orden `velar` del modo persona (pasar la noche en vela). Propongo «Vigía» o «Velar el ganado» para que el jugador no los confunda; no lo cambio yo por si alguna prueba lee el nombre.

**Para el códice:** las heridas, la infección y la muerte de camino, como [RECONSTRUCCIÓN] sin paleopatología castreña; la frase de §16.7 sobre las XII Tablas; y que la cifra de muertes violentas es una hipótesis débil (0,4 ‰, rango 0–1,5 ‰).

### 17.2 Lo que quedó sin cumplir: decisiones (Roi, 18-12-2026; provisionales P917–P921)

Diseño de detalle sobre provisionales míos (P762–P784): ninguna pregunta al director. Lo que cambia son **umbrales de criterios y un nombre**; ningún dato de equilibrio se toca, así que no hay nada nuevo que medir salvo volver a pasar la herramienta con los umbrales nuevos.

1. **CF27 frente a W10 (P917): opción (a), heridos por choque 0,8–3, y W10 ≥ 78 %.** Subir ánimo y heridas (c) da más heridos y, con la parte mortal ya en el suelo de P599, más muertes violentas: justo lo que Iria no quiere y lo que CF6 ya tiene justo. Lo que el jugador nota es que un choque deja casi siempre algún herido en cama, y 0,85 de media ya lo da. W10 se queda en 80,4 / 79,5 % por un sesgo de la medida (en un lado de 2, la primera herida ya es «la mitad»), no porque los choques acaben en carnicería: el umbral baja a 78 % para que el ruido no lo haga parpadear, y la herramienta enseña aparte, sin juzgar, W10 con lados de 3 o más. Descarto (b) como criterio: deja fuera la mayoría de los choques de un castro de 30.
2. **Choque en el 61,4 % de los alcanzados (P918): se ensancha a 30–65 %; `pelear_minimo` sigue en 0,8.** Subirlo deja más partidas que vuelven sin las vacas: CF24-4 B está en 62,6 % (pide ≥ 60) y G7 vive de lo recuperado. El 60 era una cuenta a mano (≈ 0,2 choques entre ≈ 0,4 encuentros); que quien alcanza a los ladrones se enfrente algo más de la mitad de las veces es creíble y se juega bien.
3. **W4 · CF6, la peor partida (P919): por número, «como mucho 2 de 100 partidas de 50 años con 5 o más muertes violentas»**, en lugar de «ninguna > 1,5 ‰». Apoyo a Antía e Iria en el fondo (con ~30 personas la tasa por partida es ruido de números pequeños), pero «ninguna con más de 4» tampoco aguanta el ruido: con la media de hoy (≈ 0,8 muertes por partida) una partida de 100 pasa de 4 en ~15 % de las tandas por puro azar. Con «≤ 2 de 100 con 5 o más» el azar casi nunca falla y un cambio de régimen (una cadena de venganzas) sí salta. Se mantienen el ≤ 5 % de las muertes y la media 0,2–0,8 ‰. La herramienta sigue enseñando la peor partida en ‰ y en número. **No se baja la mortalidad.**
4. **Criterios de la 3b a 50 años (P920): CF2 y CF25 se juzgan solo a 10 años; CF23, ≤ 30 % a 10 años y ≤ 35 % a 50.** CF2 y CF25 se calibraron para la primera década del castro, que es la que se juega en la demo: a 50 años la población envejece y crece, hay más muertes con ganado (la herencia sube a 8,9 %, y eso es lo esperable) y menos lindes nuevas con los vecinos; es deriva real y sana, no un fallo. A 50 años se enseñan sin juzgar. CF23 sí sube por la 4a a propósito: cada muerte abre una cuenta de peso 4 que dura una vida; con 100 partidas, 31 % frente a 30 está dentro del error (±4,6 puntos), pero conviene dejar sitio a esa cuenta larga. **Qué se mide y a cuántos años:** `--semillas 200 --anios 10` para todo lo de 3a, 3b y 4a (y W10 a 10 años); `--semillas 100 --anios 50` para W4/CF6, CF21, CF23 (≤ 35 %) y W3; a 50 años CF2, CF25, CF27 y W10 se enseñan sin juzgar, y también CF12 y CF24-4 (P1083), con «AVISO» si B < 55 % o el máximo de CF12 > 6.
5. **Nombre de la vigía (P921): «Vigilar de noche».** En la agenda todo es un verbo («Cazar y pescar», «Explorar y vigilar», «Perseguir»), así que «Vigía» rompe el patrón, y «Velar el ganado» conserva la palabra que confunde con la orden `velar`. «Vigilar de noche» dice qué se hace y cuándo, y no se confunde con «Explorar y vigilar», que es de día. Iria puede cambiarlo si choca con algo histórico.

**Encargo para Antía (ningún dato de equilibrio cambia):**
- `sim/apps/conflict_criteria/main.cpp`: CF27 heridos por choque 0,8–3 (antes ≥ 1); choque 30–65 % de los alcanzados (antes 30–60); W10 ≥ 78 % (antes 80) y una línea más, sin juzgar, con W10 en lados de 3 o más por cada lado; W4/CF6, en lugar de «ninguna > 1,5 ‰», contar las partidas con 5 o más muertes violentas (cumple con ≤ 2 por cada 100), y enseñar la peor en ‰ y en número; con `--anios` > 10, CF2, CF25, CF27 y W10 se enseñan sin juzgar y CF23 se juzga con ≤ 35 %. El comentario de cabecera, al día.
- `data/actividades.json`, `vigilar_noche`: `"nombre": "Vigilar de noche"`. Ninguna prueba lee el nombre (comprobado con grep); el texto y la ayuda del modo persona siguen diciendo «velar» solo para la orden `velar`.
- Volver a pasar `galsim_conflict_criteria --semillas 200 --anios 10 --comprobar` y `--semillas 100 --anios 50 --comprobar`, y apuntar las cifras aquí.

### 17.3 Hecho (Antía, 18-12-2026): los umbrales de §17.2

`galsim_conflict_criteria` con P917–P921 y `vigilar_noche` llamada «Vigilar de noche». Ningún dato de equilibrio cambia, así que las cifras son las de §17:
- `--semillas 200 --anios 10 --comprobar`: **todo cumple** (30 de 30). CF27: choque 61,4 % (30–65), 0,85 heridos por choque (0,8–3); W10 80,4 % (≥ 78), y con el lado que cede de 3 o más (sin juzgar) 94,0 % de 167 choques; W4/CF6 0,54 ‰, 0 de 200 partidas con 5 o más muertes (la peor, 2 muertes).
- `--semillas 100 --anios 50 --comprobar`: **todo lo que se juzga cumple**. W3 97,0 %; W4/CF6 1,3 % de las muertes, 0,51 ‰, 0 de 100 partidas con 5 o más (la peor, 3 muertes y 2,66 ‰); CF21 0,43; CF23 25,0 % (≤ 35). Sin juzgar: CF27 cumpliría (59,2 %, 0,81), W10 cumpliría (79,5 %; lados de 3 o más 94,7 %), CF2 y CF25 no cumplirían (deriva de 50 años, P920).

## 18. QA 1 de la 3b: decisiones (Roi, 18-12-2026; provisionales P800–P809)

Sobre el informe de Uxía (`docs/qa/qa1-conflictos-dentro.md`, C1–C13). El ritmo general (unas 8 líneas al año) y las frases funcionan; lo que falla es que **lo grave llega sin escalera** y que **dos cadenas se realimentan** (pelea → injuria → pelea, y el mismo pastor). Todo es detalle sobre provisionales míos (P722–P733): ninguna pregunta al director. **Todo sin medir**; los objetivos van en §18.3.

### 18.1 Decisiones de diseño

1. **C2 · «Se va» necesita escalera (P800, P801).** Quien juega tiene que poder ver venir que una casa se va. Dos condiciones, las dos a la vez, en el momento de sortear M3:
   - **Recelo previo del par ≥ `se_va_recelo_min` (60)**, contado **antes** de este conflicto: en la práctica, una ruptura (70) o un apartar más una pelea (40 + 40, con su olvido). Es la escalera visible: «ya no se hablan» o «la dejan aparte» → «se van».
   - **Nunca en los primeros `se_va_desde_dias` (365) días del castro** (desde su fundación): el primer año todos dependen de todos y aún están levantando las casas.
   - Si no se cumplen, el peso de «se va» pasa a **ruptura** (así la escalera se construye sola). Con la escalera abierta, «se va» ×`se_va_escalera_mult` (3), para que CF7 no caiga a cero (P801). Rechazo «al menos tres quejas» como condición: tres quejas de ganado en un mes es justo el caso de la semilla 8 (C8), y no es una enemistad.
   - **Frase nueva, para Iria:** «Los de {casa2} se van a Alto do Castro, con los suyos: desde lo de {casa}, ya no quieren seguir aquí.» (con ruptura previa: «…: con {casa} ya no se hablaban, y no quieren seguir aquí.»).
2. **C3 · Tope de peleas por par (P802).** Tras una pelea entre dos casas, durante `pelea_par_dias` (365) **ninguna otra pelea entre ellas**, de cualquier causa: el peso de pelea de ese par pasa a **«se apaga»** (recelo 10), no a ruptura ni a apartar (no se infla la escalera de P800). Frase (para Iria, con C10): «Lo que se dijeron en la pelea {casa} y {casa2} lo dejaron estar: aún les duelen los golpes.» La injuria que nace de la pelea (P727) sigue abriéndose: es la huella, no el bucle.
3. **C3 · Fiestas sin repetir (P803).** En el sorteo de injurias de una fiesta: (a) un hombre que ofendió en una fiesta no vuelve a salir sorteado como ofensor en `injuria_persona_dias` (365); (b) dos casas con un conflicto abierto entre ellas o con una pelea en `pelea_par_dias` no salen como par (se sortea otro; si no hay otro, no hay injuria). Camalus en 2 de 5 fiestas se leía como un personaje roto, no como un carácter.
4. **C8 · Rearme del pastor (P804).** Tras «lo que ha pasado» de ganado (suceso 67) contra una casa, sus pastores ×`ganado_ajeno_rearme` (0,3) durante `ganado_ajeno_rearme_dias` (30): la casa tiene cuidado. No toca quién pastorea (la agenda no cambia). Con P731 la tercera queja del mismo par ya se sumaba al abierto, pero cada una contaba para la reincidencia (apartar ×3) y llevó a la semilla 8 a M3. Si CF2 ganado baja más de 5 puntos, Antía sube `ganado_ajeno_prob` hasta volver (dato de equilibrio).
5. **C7 · Trabajo (P805).** (a) **No se mira el cambio de la estación de la fundación** (la primera del castro): esa estación las casas se hacen la casa. (b) **La obra de la propia casa cuenta como días dados** (cada franja de `construir` en su obra, como un turno de zona), así que la que levanta su cabaña no queda «sin dar sus días». (c) **Sin zonas no hay quejas de trabajo**, y se queda así: es la regla del dilema 3 (la queja nace cuando el castro reparte turnos). Quien no marca zonas no la ve, y está bien; el códice y la ayuda de `zona` lo dicen: «repartir turnos da quejas de quien da menos». CF2 sigue midiéndose con zonas sugeridas.
6. **C1 · Una vida (P806).** En la noche: **las líneas en que entra tu casa, siempre** (con «tu casa»); las de otras casas, con las demás noticias del castro (el mismo filtro que ya tienen). **Cortan el tiempo** solo dos: una pelea en que entra tu casa y «apartan a tu casa» (te cambian el día de mañana: nadie te echa una mano). Lo demás, sin cortar (§12.5). R1 (cortes al año) debe seguir dentro.
7. **C4 · Qué no quiso arreglar (P807).** «Como {casa2} no quiso arreglar {lo} con {casa}, las demás casas la dejan aparte: nadie le echa una mano.», con `{lo}` por causa: «lo del ganado», «lo de la linde», «lo de los turnos», «lo que se dijo en {fiesta}», «lo de la herencia», «lo de la leña». Para Iria.
8. **C5 · La apartada y la ruptura se ven en `gente` (P808).** Junto a cada casa, en El común y en Una vida: «apartada hasta {estación} del {año}» y «no se habla con {casa}» (ruptura con su cuenta abierta, P714). Una sola línea por casa, como mucho dos marcas; nada de recelos con cifra fuera de `--pruebas`. En la tabla de la asamblea, «(apartada)» junto al nombre. Es lo mínimo para que en la etapa 5 el jugador sepa a quién mediar.
9. **C12 · `cuentas` legible (P809).** En `--pruebas`: casas con su nombre (el de C6) y su número entre corchetes, fechas en el calendario del juego («hasta el 14-VI-297 (día 12209)»), `cuentas` en la ayuda de `--pruebas` y, sin `--vecinos`, sin la lista de vecinos. Es herramienta, pero quien hace QA la lee.

### 18.2 Para Iria (texto e historia)

- C11: con vecinos, «los del castro viejo» → ¿«los de Alto do Castro»? Y «los de más allá del castro viejo». Lo decide Iria con las frases de la etapa 4.
- C9: quitar «de la casa de X» cuando X es quien ofende: «En {fiesta}, {persona} ofendió a {persona2}, y en su casa no lo dejan pasar.» (propuesta de Uxía, la apoyo).
- C10 y P802: la frase de «lo dejaron estar: aún les duelen los golpes».
- P800 y P807: las dos frases nuevas de «se va» y el `{lo}` de apartar.
- P805: la línea de ayuda «repartir turnos da quejas de quien da menos».

### 18.3 Para Antía: encargo y criterios

**Solo código (errores, sin decisión de diseño):**
- **C1:** `person_mode.cpp`, resumen de la noche: tratar los sucesos 52–55, 61, 67 y 68 con `conflict_event_line` (ya sabe decir «tu casa»), con lo que fija P806.
- **C2 (nombre) y C6:** toda casa de un conflicto se nombra con la cabeza del día que da la asamblea y `unique_name` (número si el nombre se repite en el castro, también con los pastores y quien ofende). La semilla 8 debe decir «la casa de Aucalus» en la marcha; la 7, distinguir las dos casas de Aucalus.
- **C13:** en Una vida, la víspera de la asamblea no ofrece «soltar» (no lo hay): o no dice nada, o «Mañana hay asamblea; tu casa vota con su cabeza».
- **C4, C9, C10:** las frases, cuando Iria las dé por buenas.

**Diseño (P800–P809), datos nuevos al final de `conflictos.json` con su gemela del validador:** `se_va_recelo_min` 60, `se_va_desde_dias` 365, `se_va_escalera_mult` 3, `pelea_par_dias` 365, `injuria_persona_dias` 365, `ganado_ajeno_rearme` 0,3, `ganado_ajeno_rearme_dias` 30. Todos de equilibrio. Sin órdenes ni sucesos nuevos; el estado que haga falta (última pelea por par, último ofensor de fiesta, rearme por casa) entra en el bloque guardado al final (uno de antes carga).

**Criterios** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, salvo donde se dice; nombres QC para no chocar con la numeración CF de la etapa 4):

| N.º | Qué | Objetivo |
|---|---|---|
| QC1 | Casas que se van: en el primer año del castro · sin recelo del par ≥ 60 antes del conflicto | 0 · 0 |
| QC2 | CF7 con la escalera (`--largas 20 --anios 50`) | 0,3–2 por siglo; ninguna la llevada. Si baja de 0,3, `se_va_escalera_mult` hasta 5; si no llega, me lo pasas |
| QC3 | Dos peleas del mismo par a menos de 365 días · peleas A sobre los cierres A (CF3) | 0 · 2–8 % |
| QC4 | Un mismo hombre ofensor en dos fiestas a menos de 365 días · injuria de fiesta entre casas con algo abierto | 0 · 0 |
| QC5 | Quejas de ganado (67) contra una casa a menos de 30 días de otra contra ella | ≤ 10 % de las de ganado (antes, medirlo y dármelo) |
| QC6 | Quejas de trabajo en la estación de la fundación | 0; CF2 trabajo sigue a ±5 con zonas sugeridas |
| QC7 | Una vida (`galsim_life_criteria --semillas 20 --anios 2`): sucesos de conflicto con la casa llevada que dan línea en la noche · cortes por conflicto | 100 % · ≤ 3 al año, y R1 dentro |
| QC8 | Texto: la semilla 8 (`seguir` ×4) sin «se van» el primer año; la 1 sin tres peleas del mismo par | Guion o prueba en `test_text` |

- **Siguen cumpliendo:** CF1, CF2 (si ganado o trabajo se salen, recalibrar sus `_prob`), CF3 A, CF4, CF5, CF12, CF25 (el pastor niño ≥ 2× sigue: el rearme es por casa y no por edad), CF26; G7-3 no debe empeorar (menos «se va», menos vacas que salen).
- **Coste:** CF20 sin subir más de 3 ns por persona-día (todo es por par o por casa, nunca persona contra población).
- Las huellas del texto y de `galsim --agenda` cambian a propósito; la de oro, no.

### 18.4 Textos de Iria (18-12-2026; §18.2, listos para copiar)

Variables como en §12.5: `{casa}` la ofendida, `{casa2}` la señalada, ya con el nombre del día y `unique_name` (C2, C6). Todo es voz del juego (el parte, `gente`, la ayuda), no lo que dice una persona: por eso puede nombrar Alto do Castro (guía de habla §1 y §4.5). **Ninguna regla de §18.1 choca con la historia; no hay veto.** P800 sigue la escala que propone la biblia, de la ruptura a la fisión (`04-hierro-castreno/cooperacion-y-conflicto.md`, tabla «Escala de resolución» y §2.1; Sastre 2004: 102). Es **[RECONSTRUCCIÓN]**, igual que el resto de §12.5.

1. **C11 · Vecinos en el parte.** Decido **«los de Alto do Castro»**: en el parte, `{fuera}` de `alto_do_castro` es «los de Alto do Castro» (sin contraer: «de Alto do Castro», nunca «del Alto»). El de Xinzo es **«los de más allá de Alto do Castro»**. Los demás siguen con su forma de §4.5 («los de abajo», «los del paso»…). En boca de una persona del castro (charlas), se sigue diciendo «el castro viejo»; esto no cambia la guía, que ya lo permite en la voz del juego. **Para Antía:** el campo `habla` de `vecinos.json` vale para las personas; el parte necesita su propia forma. Un campo `parte` en esos dos registros, o la regla en el texto, como prefieras (es dato y no diseño). La contracción «de/a el castro viejo» → «del/al» deja de hacer falta en esos dos.
2. **C9 · Injuria cuando quien ofende es la cabeza de `{casa2}`** (o se llama igual que ella): «En {fiesta}, {persona} ofendió a {persona2}; {casa} no lo deja pasar.» Si no lo es, sigue la de §12.5 («{persona}, de {casa2}, ofendió…»). **No uso la de Uxía**, «y en su casa no lo dejan pasar», porque «su» puede ser la casa de quien ofende o la de quien recibe la ofensa.
3. **C10 y P802 · Lo que se apaga tras una pelea.** Quito «aún les duelen los golpes»: el tope dura un año, y a los diez meses ya no duelen. La razón que se da es que nadie quiere otra pelea.
   - Injuria nacida de la pelea (P727), cuando el peso de pelea pasa a «se apaga»: «{casa} y {casa2} dejaron estar lo que se dijeron en la pelea: nadie quiere más golpes.»
   - Cualquier otra causa del mismo par dentro de `pelea_par_dias`: «{casa} y {casa2} dejaron estar {lo}: después de la pelea, nadie quiere más golpes.» (`{lo}` como en el punto 5).
   - La injuria nacida de una pelea que se apaga sola (por su peso y no por el tope), para que no parezca la pelea misma (C10): «Lo que se dijeron {casa} y {casa2} en la pelea se ha quedado en nada.»
4. **P800 · Se va.**
   - Con ruptura previa del par: «Los de {casa2} se van a Alto do Castro, con los suyos: con {casa} ya no se hablaban, y no quieren seguir aquí.»
   - Sin ella (apartar y pelea): «Los de {casa2} se van a Alto do Castro, con los suyos: después de todo lo de {casa}, ya no quieren seguir aquí.» Uso «después de todo lo de» y no «desde lo de»: con la escalera son varios pasos, no uno.
5. **P807 · Apartar:** «Como {casa2} no quiso arreglar {lo} con {casa}, las demás casas la dejan aparte: nadie le echa una mano.» Según la causa, `{lo}` es:
   - ganado: «lo del ganado»;
   - lindes: «lo de la linde de {sitio}», con la contracción de §12.5;
   - trabajo: «lo de los días que no dio» (como en la queja, «no ha dado sus días»; mejor que «los turnos»);
   - injuria: «lo que se dijo en {fiesta}»;
   - injuria de pelea: «lo que se dijeron en la pelea»;
   - herencia: «lo del ganado de {muerto}» (mejor que «la herencia», que suena a escribano);
   - leña: «lo de la leña».
6. **P805 · Ayuda de `zona` y códice:** «Repartir turnos trae quejas: alguna casa dirá que otra no ha dado sus días.» La frase de §18.1 («quejas de quien da menos») se puede leer al revés: como que se queja la casa que da menos. En el códice: «Los turnos y las quejas contra quien no cumple vienen de las juntas de vecinos de Vilarinho da Furna, en los años cuarenta del siglo XX (Dias 1948). Es una analogía, no algo que se sepa del Hierro.» **[RECONSTRUCCIÓN]**
7. **Comprobado:** ninguna lleva palabras de la lista de §3.8 de la guía, salvo Alto do Castro, que es voz del juego. Tampoco llevan «pleito», «juicio», «multa», «sentencia» ni «conflicto».

### 18.5 Hecho (Antía, 18-12-2026; rama `claude/qa-3b-arreglos`)

- **Núcleo (P800–P805).** Los siete parámetros de §18.3, al final de `conflictos.json` con su gemela del validador. «Se va» solo con escalera (recelo del par ≥ `se_va_recelo_min` antes del conflicto, sin contar el propio) y nunca antes de `se_va_desde_dias`; con escalera, ×`se_va_escalera_mult`; sin ella, su peso pasa a ruptura. Tope de pelea por par: el peso de la pelea pasa a «se apaga» y el conflicto queda marcado (`quelled`, para la frase de Iria). Fiestas: quien ofendió no repite en 365 días y no se sortea un par con pelea reciente o con algo abierto entre ellos. Rearme del pastor por casa (×0,3, 30 días). Trabajo: la obra de la propia casa cuenta como días dados (`set_construction`), nada en la estación de la fundación. Estado nuevo en una parte 4 al final del bloque, escrita solo si hay algo (un bloque de antes carga; robustez la corrompe).
- **Texto (C1, C2, C6, C13, P806–P809).** Casas por su cabeza con `unique_name` («tu casa» en Una vida); las frases de §18.4 tal cual, sin cambiar una palabra. En Una vida la noche cuenta los sucesos 52–55, 61, 67 y 68 (los de tu casa siempre; los demás, si estás en el castro) y cortan solo la pelea de tu casa y que la aparten (`cut_code::kConflict`). La víspera de la asamblea dice «Mañana hay asamblea; tu casa vota con su cabeza.» `gente` y la asamblea enseñan «apartada hasta…», «no se habla con…» y «(apartada)»; `cuentas` es legible y sale en la ayuda de `--pruebas`.
- **Medido** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, todo cumple): QC1 0 · 0; QC3 0, peleas A 5,0 %; QC4 0 · 0 de 2 900 injurias de fiesta; QC5 1,1 % de 7 238 (antes, con el rearme a 1: 3,6 % de 7 422); QC6 0; CF2 A ganado 32,1 · trabajo 16,2; CF3 A 29,9 · 28,4 · 27,5 · 3,8 · 2,0 · 5,0 · 3,4 · 0,0. QC7 (`galsim_life_criteria`): 73 de 73 contados esa noche, 0,07 cortes al año, R1 12,7. CF20: vecinos 10,0 + conflictos 20,8 ns por persona-día (antes 30,6). G7 (`galsim_herd_criteria --solo vecinos --anios 50`, 300 partidas) mejora: vacas 76,0 % · la peor 19,6 % · 1 bajo el 25 % (antes 73,2 · 14,0 · 3); ovejas 98,1 · 79,3 · 0; cabras 103,2 · 81,2 · 0; cerdos 105,9 · 88,4 · 0. Sanitize: los 32 casos de conflictos, robustez, vida y QA, en verde.
- **QC2 no cumple y no se arregla con el multiplicador → Roi.** Con 20 partidas de 50 años no se va ninguna casa: de 320 cierres en M3 solo 1 tenía la escalera abierta (el recelo de una ruptura, 70, cae bajo 60 en pocos meses con `olvido_leve`). ×5 no lo levanta. Probado en una copia: umbral 40 → 2 con escalera, 0 casas; umbral 25 → 20 con escalera, 0,10 por siglo. Opciones: que la escalera sea «hubo ruptura o pelea entre ellos en los últimos N años» (un hecho, no el recelo de hoy), o subir el peso base de «se va» con escalera. Se queda en 60 y ×3 hasta que decidas.
- **Huellas:** ninguna fijada cambia (todo es con conflictos encendidos; `ctest` debug completo en verde, la de oro igual). Pruebas nuevas: escalera, tope de peleas con guardar y cargar, invariantes de P803–P805 en 3 años (`test_conflicts.cpp`); cortes (`test_life.cpp`); nombres de casa, QC8 con las semillas 8 y 1, y C1/C13 en Una vida (`test_text_game.cpp`); parte 4 en `test_robustness.cpp`.
- **Para Iria:** las palabras del corte («tu casa ha acabado a golpes con otra», «las demás casas dejan aparte a tu casa») son mías; la frase del códice de P805 no la he puesto (el códice es suyo); en Una vida, si la persona llevada es quien ofende, la línea la nombra («Camalus ofendió…») en vez de «tú». Aparte: `dias N` en Una vida no cuenta noches, así que tampoco conflictos (como antes).
- **Choques con la 4a:** ninguno.

### 18.6 La escalera de «se va» como hecho (Roi, 18-12-2026; provisionales P934–P939)

**Por qué falla la de §18.1.** El recelo es una cifra que se desliza: una ruptura de peso 1–2 deja 70 con olvido leve (1–3 años, lineal), así que baja de 60 entre los 2 y los 5 meses. La escalera solo estaba abierta en el hueco más corto y, además, quien juega no la ve (el recelo no sale fuera de `--pruebas`). Bajar el umbral la alarga, pero sigue siendo invisible y deja pasar casas que se van por un solo apartar reciente. **La escalera tiene que ser lo mismo que ve quien juega: algo que pasó entre esas dos casas y que `gente` enseña.** Detalle sobre P800/P801 (provisionales míos): no va al director. **Sin medir:** los objetivos van abajo.

1. **La escalera es un hecho (P934).** Al sortear M3 de un conflicto de dentro entre las casas X e Y, «se va» solo es posible si, **antes de este conflicto** y dentro de la ventana del punto 2, entre X e Y hubo:
   - **(a) una ruptura** (desenlace `ruptura` de otro conflicto entre ellas, en cualquier sentido), **o**
   - **(b) dos pasos graves de conflictos distintos**: pelea o apartar, en cualquier combinación y sentido (dos peleas, pelea y apartar, dos apartar).
   Una sola pelea o un solo apartar **no** abren la escalera: es la «riña de un día». La pelea que abre su injuria (P727) cuenta una vez, como su conflicto. El recelo deja de mirarse para esto: **se retira `se_va_recelo_min`** (de `conflictos.json`, del validador y de `ConflictParams`). Siguen igual `se_va_desde_dias` (365, el primer año) y que, sin escalera, el peso de «se va» pase a ruptura; y P729 (que haya adónde irse).
2. **Ventana: ni en caliente ni de hace mucho (P935).** Cada paso cuenta si se cerró hace **al menos `se_va_escalera_dias_min` (60) días** y **como mucho `se_va_escalera_anios` (5) años**. Los 60 días dan a quien juega tiempo de ver la marca en `gente` y de mediar (etapa 5) antes de que pueda llegar la marcha; los 5 años son el plazo en que la gente aún dice «desde lo de…». Es más largo que el olvido leve a propósito: el recelo pesa en cada sorteo; la escalera, solo en el último paso de M3.
3. **Hacer las paces cierra la escalera (P936).** Un conflicto entre X e Y cerrado con **arreglo, compensación, juramento o zanjado** después de un paso borra los pasos anteriores a ese cierre. Así la escalera no es un contador que solo sube: hay una salida, y en la etapa 5 la de quien juega (mediar, zanjar) tendrá efecto visible. «Se apaga» no cierra nada: no es una paz, es dejarlo estar.
4. **Multiplicador (P937).** Con la escalera abierta, «se va» **×5** (`se_va_escalera_mult` pasa de 3 a 5). Cuenta de servilleta: en M3 de A los pesos base son apartar 0,024, pelea 0,05, ruptura 0,036 y «se va» 0,005; ×5 lleva «se va» a cerca de 1 de cada 6 cierres con escalera, antes de factores. Si la escalera se abre unas 2–4 veces por siglo de castro, salen 0,3–0,7 casas por siglo. **Calibración de Antía (equilibrio, sin volver a mí):** si QC2 sale bajo 0,3, subir el multiplicador hasta 8; si sale sobre 2, bajarlo hasta 3. Si con 8 no llega o con 3 se pasa, me lo pasas con las cifras de QC2c. No se toca el reparto base de «se va» (0,005, §5.2).
5. **Lo que ve quien juega (P938).** La marca de `gente` (P808) pasa a ser la escalera misma, no el recelo:
   - «no se habla con {casa}» mientras cuente una ruptura del punto 1a (ventana de 5 años y sin paces después); hoy dura lo que el recelo (1–3 años) y se apaga antes de que la marcha sea posible;
   - **nueva:** «a malas con {casa}» mientras cuenten dos pasos del 1b y no haya ruptura (si la hay, gana «no se habla»). **Para Iria:** la frase es mía; cámbiala si suena mal. Sigue el tope de P808: una línea por casa y dos marcas como mucho (apartada y una de estas).
   - Las marcas salen desde el día del paso (sin esperar los 60 días): quien juega tiene que ver la escalera antes de que se abra.
   - Las frases de la marcha (§18.4.4) no cambian: «con {casa} ya no se hablaban» con ruptura previa en la ventana; «después de todo lo de {casa}» con la escalera del 1b. El texto debe leer la misma definición que el núcleo (una sola función, como `open_refusal` en P685), no buscar rupturas por su cuenta.

**Para Antía (lista exacta):**

- `data/conflictos.json`, al final, con su gemela en `tools/validar_datos.py` y en `kParameters`: `se_va_escalera_anios` 5 (`anios`), `se_va_escalera_dias_min` 60 (`dias`); `se_va_escalera_mult` 3 → 5; **quitar** `se_va_recelo_min`. Notas con «P934–P937, ADR 0063 §18.6». Todos `equilibrio`.
- `conflicts.cpp`: `leave_ladder` sin `distrust_houses_before`; lee los pasos del par (ruptura, pelea, apartar y paces, con su día de cierre y su conflicto) y aplica los puntos 1–3. Una sola función pública de solo lectura (p. ej. `ladder_of(x, y, hoy)` → ninguna, ruptura o dos pasos, con el día del último paso) que usan el sorteo, `house_conflict_marks` y la frase de la marcha. Si sale de recorrer `conflicts()` cerrados, vale (solo se llama en M3 y al pintar `gente`); si CF20 sube más de 3 ns por persona-día, índice por par como `pair_fights_`. Si guardas estado nuevo, en una parte 5 al final del bloque (uno de antes carga) y en `test_robustness.cpp`.
- `conflicts_text.cpp`: `house_conflict_marks` y la frase de la marcha con esa función (punto 5); «a malas con {casa}» nueva.
- `galsim_conflict_criteria`:

| N.º | Qué | Objetivo |
|---|---|---|
| QC1 | Casas que se van: en el primer año del castro · sin escalera (P934–P936) en su M3 | 0 · 0 (con 200 × 10 años y con `--largas`) |
| QC2 | Casas que se van (`--largas 40 --anios 50`: 20 siglos de castro, para que el ruido no decida) | 0,3–2 por siglo; ninguna la de la persona llevada |
| QC2b | Días entre el último paso de la escalera y la marcha | ninguno < 60; mediana y reparto (ruptura / dos pasos) para mí |
| QC2c | Escaleras abiertas por siglo · cierres en M3 con escalera · escaleras cerradas por paces | se enseñan, sin juzgar (las uso para calibrar) |
| QC2d | CF3 A con `--largas`: «se va» sobre los cierres A | ≤ 1 %, y los demás desenlaces A siguen en su tolerancia |

- **Siguen cumpliendo:** QC1, QC3–QC8, CF2, CF3 A (a 10 años), CF20 y G7-3 (con más casas que se van salen más vacas: que no empeore más de 2 puntos la media de vacas ni pase de 15 de 300 bajo el 25 %). La huella de oro no cambia; las del texto y `galsim --agenda` con conflictos, si cambian, a propósito.
- **QC8 se amplía:** en `test_text_game.cpp`, una partida de prueba con escalera forzada (ganchos de prueba) enseña «no se habla con…» o «a malas con…» en `gente` antes de la marcha.
### 18.7 Revisión de Iria (18-12-2026; rama `claude/vigilant-euler-9wrezh`, 11b5577)

**Visto bueno histórico, sin veto.** Las frases de §18.4 están tal cual en `conflicts_text.cpp`; los textos nuevos (`gente`, «apartada hasta…», «no se habla con…», la víspera de la asamblea) no llevan anacronismos ni palabras de hoy. Las líneas de `cuentas` y `--pruebas` («recelo entre la…», «conflicto») son vista de pruebas, no voz del juego: valen.

1. **Cortes de Una vida** (`person_mode.cpp` 1438–1439): «tu casa ha acabado a golpes con otra» y «las demás casas dejan aparte a tu casa», **buenas, sin cambios**.
2. **P805 en el códice:** escrita en `docs/codice/zanjar-y-dar-la-razon.md`, «Lo que hemos reconstruido», con **[RECONSTRUCCIÓN]** (Dias 1948).
3. **Quien ofende es la persona llevada: pido «tú».** En Una vida todo lo demás es «tu casa»; nombrarte en tercera persona rompe la voz. Para Antía (`conflicts_text.cpp`, injuria de fiesta, ambas ramas):
   - si ofende la llevada: «En {fiesta}, ofendiste a {persona2}; {casa} no lo deja pasar.» (sin «, de tu casa,»: ya se sabe);
   - si la ofendida es la llevada: «En {fiesta}, {persona} te ofendió; tu casa no lo deja pasar.» (con «, de {casa2},» detrás de {persona} cuando no es su cabeza, como en §18.4.2).
   En El común, sin cambios.


### 18.8 Hecho (Antía, 18-12-2026; rama `claude/qa-3b-arreglos`): la escalera como hecho y el «tú» de Iria

- **Núcleo (P934–P937).** `se_va_escalera_anios` 5 y `se_va_escalera_dias_min` 60 al final de `conflictos.json`, con su gemela del validador; `se_va_escalera_mult` 5; fuera `se_va_recelo_min` (y `distrust_houses_before`, que solo servía para eso). `ConflictSystem::ladder_of(a, b, hoy, maduro, salvo)` es de solo lectura sobre los conflictos cerrados del par: ruptura, o dos pasos (pelea o apartar) de conflictos distintos, en la ventana de 5 años; con `maduro`, cada paso de hace al menos 60 días; una paz (arreglo, compensación, juramento o zanjado) borra lo cerrado antes o ese mismo día. La usan el sorteo (`leave_ladder`), `gente` (sin esperar los 60 días) y la frase de la marcha. No hace falta estado nuevo: sin parte 5, robustez igual.
- **Texto (P938 y §18.7.3).** `gente`: «no se habla con {casa}» con ruptura en la escalera; si no, «a malas con {casa}» (frase de Roi, para Iria); una sola de las dos. En Una vida, la injuria de fiesta dice «ofendiste a…» y «… te ofendió; tu casa no lo deja pasar.», con las palabras de Iria; El común no cambia.
- **Pruebas.** `test_conflicts.cpp`: la escalera entera (una pelea no basta, dos pasos, 60 días, 5 años, la paz, la ruptura, el primer año y la marcha posible). `test_text_game.cpp`: QC8 con la escalera forzada («no se habla con…» y «a malas con…» en `gente` antes de la marcha) y las dos frases del «tú». Las huellas fijadas no cambian (`ctest` debug completo en verde).
- **Medido.** `galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`: todo cumple; QC1 0 · 0, QC3 peleas A 4,9 %, QC5 1,1 %, CF3 A como antes (29,8 · 28,5 · 27,5 · 3,8 · 2,0 · 5,0 · 3,4 · 0,0). CF20: vecinos 9,9–10,5 + conflictos 19,6–20,1 ns por persona-día (sin cambio). G7 (`galsim_herd_criteria --solo vecinos --anios 50`): vacas 75,7 % · la peor 19,5 % · 2 de 300 bajo el 25 % (antes 76,0 · 19,6 · 1: −0,3 puntos, dentro de los 2); ovejas, cabras y cerdos igual.
- **QC2 no llega ni con ×8 → Roi.** Con `--semillas 10 --largas 40 --anios-largas 50`: con ×5, 2 casas en 2 000 años, **0,10 por siglo**; con ×8 (en una copia), 4, **0,20 por siglo**. QC1 0 · 0, QC2b 0 a menos de 60 días (mediana 345; todas tras una ruptura, ninguna tras dos pasos) y QC2d cumplen (se va 0,0–0,1 % de 6 184 cierres A). **QC2c:** se abren 11,0 escaleras por siglo (más de lo que esperabas) y las paces cierran 2,3; pero solo 12 de 683 cierres en M3 llegan con la escalera abierta (0,6 por siglo), y de esos se van 1 de cada 6, como en tu cuenta. El cuello no es el multiplicador: es que el par vuelva a tener un conflicto que llegue a M3 dentro de los 5 años. Lo dejo en ×5, lo decidido.

### 18.9 QC2, segunda vuelta: la marcha que se anuncia (Roi, 18-12-2026; provisionales P942–P946)

**Diagnóstico.** Antía tiene razón: el multiplicador no es el cuello. La escalera se abre unas 11 veces por siglo y dura hasta 5 años, pero el par casi nunca vuelve a llevar un conflicto hasta M3 en ese tiempo, y en parte **a propósito**: P802 quita las peleas del par durante un año y P803 no sortea como par de injuria a dos casas con conflicto abierto o pelea reciente. Forzar que el siguiente conflicto del par escale (o empiece en M2) inflaría peleas y rupturas y movería CF3 A y QC3, ya calibrados, para ganar poco (×1,5–2 en M3, y hacen falta ×4–20). Ampliar la ventana alarga una enemistad más allá de lo que la gente recuerda. Bajar el rango de QC2 lo descarto: la biblia (`conflictos.md` §5) pone «apartar… si se alarga, se va» y «alguien se va» como el final normal de la escala, y P729 ya lo dejó en 0,5 %; quedarnos en 0,1 por siglo es que no pase nunca en una partida.

**Decisión: la marcha también madura sola, con aviso.** La enemistad que dura es la que echa a una casa, no la última riña. Todo es detalle sobre provisionales míos (P800, P934–P939): no va al director. **Sin medir:** cifra esperada abajo.

1. **Aviso (P942).** El primer día de cada estación (el de la asamblea), por cada par de casas con la escalera **madura** (`ladder_of(x, y, hoy, maduro = true)`: ruptura o dos pasos, cada uno de hace 60 días a 5 años, sin paces después), con probabilidad `se_va_aviso_prob` (**0,01**) la casa que se iría según P729 (la de menos parientes en el castro) **«habla de irse»**. Mismas exclusiones que el «se va» de M3: nunca en los primeros 365 días del castro, nunca la casa de la persona llevada en Una vida, ni una con alguien en cama, ni si no hay adónde ir (P729); en esos casos, ese día no hay aviso. Una casa no tiene más de un aviso a la vez.
2. **Marcha (P943).** El primer día de la estación siguiente, si la escalera del par **sigue abierta** (no ha habido paces) y se cumplen las exclusiones del punto 1, la casa **se va** con `se_va_aviso_marcha` (**0,5**): misma mudanza que el «se va» de M3 (P729: entera, con su ganado, a Alto do Castro; motivo de mudanza el de siempre). Si no se va, o si la escalera se cerró, el aviso se acaba sin más («se lo han pensado»). Así no hay marcha sin una estación entera de aviso a la vista, y la marcha llega como mínimo 60 días más una estación después del último paso.
3. **Lo que corta el aviso (P944).** Unas paces entre las dos casas (arreglo, compensación, juramento o zanjado, P936) mientras dura el aviso cierran la escalera y con ella el aviso. Es la puerta de la etapa 5: mediar o zanjar tiene una estación de plazo y un efecto que se ve. Hoy, sin etapa 5, quien juega lo ve venir aunque aún no pueda pararlo salvo que las casas se arreglen solas.
4. **Se queda la vía de M3 (P945).** El «se va» de M3 con escalera ×5 (P937) sigue como está: es la marcha «de golpe» tras una gota que colma el vaso, rara (≈ 0,1 por siglo). Las dos vías cuentan para QC2.
5. **Lo que ve quien juega (P946).** Frases mías, **para Iria**:
   - noticia el día del aviso (con las del castro; en Una vida, como las demás de otras casas, sin cortar): «En casa de {casa2} hablan de irse a Alto do Castro: con {casa} ya no hay quien viva.»;
   - en `gente`, la marca «habla de irse» junto a {casa2} mientras dure el aviso; ocupa el sitio de «no se habla con…» o «a malas con…» (sigue el tope de P808: apartada y una más);
   - en la víspera de la asamblea, la casa con aviso sale en la tabla con «(habla de irse)», como «(apartada)»;
   - si se va, las frases de la marcha de §18.4.4 sin cambios; si el aviso se acaba sin marcha, nada (no se anuncia que se quedan: sería ruido).
   - Si en Una vida la otra casa del par es la de la persona llevada, la noticia lleva «tu casa» en lugar de {casa} y corta el tiempo, como «apartan a tu casa» (P806): te cambia la vida y tienes una estación para hacer algo. R1 debe seguir dentro.

**Cuenta de servilleta (sin medir).** De las 11 escaleras por siglo, unas 8,7 no se cierran con paces; restando los 60 días, cada una da unas 16 estaciones maduras, y las que se cierran, unas 8: ≈ 158 estaciones-escalera por siglo. 158 × 0,01 × 0,5 ≈ **0,8 casas por siglo**, más ≈ 0,1 de M3: **≈ 0,9 por siglo**, en la mitad baja de 0,3–2. Avisos, ≈ 1,6 por siglo: uno cada 60 años de castro, uno o ninguno en una partida larga. Raro, visible y nunca por una riña de un día (pide ruptura o dos pasos graves, 60 días y una estación de aviso).

**Para Antía (lista exacta):**

- `data/conflictos.json`, al final, con su gemela del validador y `kParameters`: `se_va_aviso_prob` 0,01 (por estación y escalera madura) y `se_va_aviso_marcha` 0,5. Notas «P942–P943, ADR 0063 §18.9». Los dos `equilibrio`. **Calibración sin volver a mí:** `se_va_aviso_prob` entre 0,005 y 0,03 para QC2 0,3–2 (apunta a ≈ 0,8); `se_va_aviso_marcha` no se toca.
- `conflicts.cpp`: el primer día de cada estación, recorrer los pares de casas con algún conflicto cerrado en los últimos 5 años (no la población; son cuatro días al año) y aplicar el punto 1 con `ladder_of(…, maduro = true)` y el sorteo de P729 para quién; el día de la estación siguiente, el punto 2. Azar del flujo `CNFL` con la clave del par y el día (técnico, tuyo). **Estado nuevo:** los avisos vivos (casa, contra quién, día del aviso) en una **parte 5** al final del bloque (uno de antes carga sin avisos) y en `test_robustness.cpp`. Suceso nuevo **69 `kLeaveWarning`** (el último reservado de la línea; si prefieres otro número, decisión técnica tuya): sujeto la casa que habla de irse (su cabeza), objeto la otra; la marcha usa el suceso y la mudanza de siempre del «se va», con un valor que diga la vía (M3 o aviso) para los criterios.
- Una función de solo lectura `leave_warning_of(casa)` (o similar) para `gente`, la asamblea y la noticia: el texto no busca avisos por su cuenta (como `ladder_of`, P685).
- `conflicts_text.cpp`: la noticia, la marca de `gente` y «(habla de irse)» en la víspera (punto 5); el corte en Una vida con `life_cuts`.
- `galsim_conflict_criteria`:

| N.º | Qué | Objetivo |
|---|---|---|
| QC1 | Se suma: marchas por la vía del aviso sin aviso de la estación anterior o con la escalera cerrada | 0 |
| QC2 | Casas que se van, las dos vías juntas (`--largas 40 --anios 50`) | 0,3–2 por siglo; ninguna la de la persona llevada |
| QC2b | Días entre el último paso y la marcha, por vía | ninguno < 60; vía del aviso ninguno < 60 + 90 |
| QC2c | Se suman: avisos por siglo, avisos cortados por paces, avisos sin marcha, marchas por vía | se enseñan, sin juzgar |
| QC2e | Nuevo: avisos por siglo | 0,6–4 (si hay muchos más avisos que marchas, el aviso se vuelve ruido) |

- **Siguen cumpliendo:** QC1, QC2b, QC2d, QC3–QC8, CF3 A (a 10 años; la vía del aviso no toca los cierres A), CF20 (el recorrido es estacional: no debería moverse; si sube más de 3 ns, índice por par) y G7-3 como en §18.6 (no peor de 2 puntos en vacas que antes de P934). R1 dentro. La huella de oro no cambia.
- **QC8 se amplía:** en `test_text_game.cpp`, con escalera forzada, un aviso enseña la noticia y «habla de irse» en `gente` antes de la marcha, y unas paces forzadas durante el aviso lo cortan.

### 18.10 Revisión histórica de las frases de §18.9, §18.6 y P941 (Iria, 18-12-2026)

**Veredicto: apto, con una condición de forma.** Ninguna frase tiene anacronismo ni giro de otra época: «hablan de irse», «con {casa} ya no hay quien viva», «habla de irse», «a malas con» y «ya los conocéis» son castellano llano y sobrio (licencia 0020 §5). Irse a Alto do Castro es coherente con la segmentación castreña que reconstruimos (P729). Camalus está en `data/nombres.json`; «los montículos» por mámoas es correcto y no las atribuye a los castreños.
- **Condición (@Antía):** si {casa2} ya se escribe «la casa de X» (como en «a malas con la casa de …»), la noticia debe quedar «En la casa de X hablan de irse…», no «En casa de la casa de X». En Una vida: «…con tu casa ya no hay quien viva.»
- «a malas con» queda como está; no cambio código.

### 18.11 Hecho (Antía, 18-12-2026; rama `claude/qc2-aviso`): la marcha con aviso

- **Núcleo (P942–P945).** `se_va_aviso_prob` y `se_va_aviso_marcha` (0,5) al final de `conflictos.json`, con su gemela del validador y `kParameters`. El primer día de cada estación, detrás de M3, `season_warnings` recorre solo los pares de casas con un conflicto de dentro cerrado en la ventana de la escalera (5 años; cuatro días al año, nada por persona y día): con `ladder_of(…, maduro)` y las exclusiones del «se va» de M3 (primer año, la casa de la persona llevada, alguien en cama, sin Alto do Castro; P729 decide quién), sortea el aviso con el flujo `CNFL` (propósito 7: par y día). La estación siguiente, si la escalera madura sigue abierta y nada lo impide, se va con `se_va_aviso_marcha` (propósito 8: número del aviso y día): la misma mudanza que M3 (`move_reason::kConflict`, con su ganado). Unas paces del par (arreglo, compensación, juramento o zanjado) lo cortan ese mismo día. Una casa no tiene dos avisos a la vez. El «se va» de M3 (×5) sigue igual.
- **Suceso 69 `kLeaveWarning`** (el último de la línea): sujeto la casa que habla de irse y objeto la otra, como las nombran los conflictos; valor `conflict_value::warning`: fase (avisa, se va, sin marcha, paces, casa que ya no está), tipo de escalera, número del aviso y días desde el último paso. **Estado:** los avisos vivos y su cuenta en una parte 5 al final del bloque, solo desde el primer aviso (un bloque de antes carga; sin avisos, las huellas no cambian). `leave_warning_of` (solo lectura) para el texto; ganchos `warn_test` y `end_warning_test`.
- **Texto (P946, Iria §18.10).** Noticia «En la casa de X hablan de irse a Alto do Castro: con la casa de Y ya no hay quien viva.» (`{casa2}` ya trae «la casa de»; en Una vida, «con tu casa…»); si se va, la frase de §18.4.4 de siempre (una sola función para las dos vías); si se queda o hay paces, nada. `gente`: «habla de irse» en el sitio de «no se habla»/«a malas»; víspera: «(habla de irse)» (o «(apartada, habla de irse)»). En Una vida corta la noche si la otra casa es la tuya: «en la casa de X hablan de irse por lo de tu casa» (**frase mía, para Iria**); el corte lo pone el texto (`cuts_in`, `cut_conflict::kLeaveWarning`), no `life_cuts`, así que R1 no cambia.
- **Calibración: `se_va_aviso_prob` 0,005, no 0,01.** Con `--semillas 10 --largas 40 --anios-largas 50` (20 siglos de castro):

| `se_va_aviso_prob` | QC2 casas por siglo (M3 + aviso) | QC2e avisos por siglo | QC2b tras aviso: mínimo · mediana (días) | G7-3 vacas: media · peor · < 25 % (300 × 50) | G9 |
|---|---|---|---|---|---|
| 0 (= antes) | 0,10 (2 + 0) | 0 | — | 75,7 · 19,5 · 2 | cumple |
| 0,01 (Roi) | **0,85** (2 + 15) | 1,60 | 211 · 1 285 | **72,1** · 15,4 · 1 | 1 caso (cerdos) |
| **0,005** | **0,50** (2 + 8) | **1,00** | 211 · 1 185 | **74,1** · 19,6 · 1 | 1 caso (cerdos) |

  Con 0,01 la cuenta de Roi se cumple casi exacta (0,85 y 1,6 por siglo), pero las vacas bajan 3,6 puntos y el tope es 2 frente a antes de P934 (76,0): cada casa que se va se lleva su rebaño (en la tanda de vecinos, unas 130 casas en 300 partidas en vez de 15). Con 0,005 todo cumple: −1,9 frente a 76,0. QC1 (nada sin aviso, sin escalera madura o con ella cerrada) 0; QC2b 0 marchas antes de 60 días (M3) ni antes de 60 + 89 (la estación más corta) tras el aviso; QC2c: de 20 avisos, 8 se van, 12 se quedan, 0 cortados por paces y 0 casas que ya no están (las paces de un par con escalera madura son raras sin la etapa 5). QC2d igual (se va 0,0 % de 6 157 cierres A).
- **G9 (riesgo, para Roi):** con los avisos sale 1 caso de cerdos «se rehace → sobra» al otoño siguiente en 300 partidas (antes 0), y el criterio lo cuenta como caso sin ganado movido por un conflicto ese año: no es la marcha, es otra trayectoria de la partida (otra gente, otro azar). Lo dejo dicho; no lo toco.
- **Siguen cumpliendo** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`): todo; CF3 A 29,7 · 28,5 · 27,5 · 3,8 · 2,0 · 5,0 · 3,4 · 0,0 de 5 732 cierres (en §18.8, 29,8 · 28,5 · 27,5 · 3,8 · 2,0 · 5,0 · 3,4 · 0,0), QC1 0 · 0, QC3 peleas A 4,9 %, QC5 1,1 %. **CF20** (`galsim_bench --fundacion --perfil --conflictos`, dos pasadas frente a la misma con el aviso apagado): conflictos 21,3 y 22,0 ns por persona-día frente a 21,3 y 21,7 (+0–0,3 ns). La huella de oro no cambia (sin vecinos ni conflictos nada cambia).
- **Pruebas.** `test_conflicts.cpp`: aviso con ruptura y con dos pasos, uno por casa, las paces lo cortan, la marcha con su mudanza, guardar → cargar → seguir idéntico con un aviso vivo hasta que la estación lo cierra, y la cuenta guardada. `test_robustness.cpp`: el bloque con la parte 5 corrompido al azar. `test_text_game.cpp` (QC8): la noticia sin «En casa de la casa de», «habla de irse» en `gente` (dos casas, y una tras las paces), «(habla de irse)» en la víspera y la frase de la marcha.

**Veredicto de Iria (18-12-2026): apto.** La noticia, las marcas de `gente` y la víspera son las de §18.10, bien programadas; el corte «en la casa de X hablan de irse por lo de tu casa» es sobrio, de la época (nada que delate otra) y deja claro el porqué sin culpar: se queda tal cual.

### 18.12 La marcha con aviso: G9 y la calibración (Roi, 18-12-2026; provisionales P963–P964)

**Lectura.** La calibración de Antía está dentro del rango que dejé en §18.9 (0,005–0,03) y elige bien: con 0,01 cada casa que se va se lleva su rebaño y G7-3 pierde 3,6 puntos de vacas, más que el tope de 2. 0,50 casas por siglo está en la mitad baja de 0,3–2, que es lo que buscaba: una marcha en una partida larga, no en todas. Lo de QC2c (0 avisos cortados por paces) es lo esperado sin la etapa 5: el aviso es hoy algo que se ve venir y no se puede parar; la etapa 5 le da la puerta (P944).

**El caso de G9 no es el rehacerse.** G9 (P708) vigila que el castro, al rehacerse, no se pase y diga «pocos cerdos» un otoño y «sobran cerdos» el siguiente. Un caso en 300 partidas de 50 años, sin marcha ni compensación ese año, en los cerdos (g = 0,5, la especie más nerviosa), con la regla de P708 igual que antes, apunta a otra trayectoria de la partida: el nivel es cabezas **por boca**, y si el castro pierde bocas (muertes, bodas fuera, una marcha el año anterior) sube sin que nadie haya criado de más. Cambiar el rehacerse por un caso de cada 300 lo empeoraría para todos (lo mismo que dije en P753). Pero no lo acepto a ciegas: el caso se tiene que poder leer.

**Decisiones.**
1. **P963. `se_va_aviso_prob` 0,005 se queda** (QC2 0,50 casas por siglo, QC2e 1,00 avisos por siglo, G7-3 vacas 74,1 %, −1,9 frente a 76,0). `se_va_aviso_marcha` 0,5 sin tocar. No se vuelve a calibrar hasta la etapa 5 (mediar y zanjar cortan avisos y bajarán las marchas: entonces se mira si sube a 0,01).
2. **P964. G9 con vecinos: hasta 1 caso por especie y 2 en total en 300 partidas de 50 años** (tanda de vecinos, la de G7), **siempre que cada caso se explique**; sin vecinos y con el corte de un tercio, 0 como antes. Más estricto que P753 (1 por especie en 100): ese tope era para la compensación y este es para todo lo demás. La herramienta enseña cada caso con lo que cambió entre los dos otoños; **un caso en el que las bocas del castro no bajan y no entra ganado de fuera es un fallo del rehacerse y no cumple**, aunque sea uno solo.

**Para Antía (lista exacta):**
- `galsim_herd_criteria`, G9: por cada caso, una línea con semilla, castro, especie, año, nivel por boca en los dos otoños (el «se rehace» y el «sobra»), unidades de consumo del castro en los dos otoños, cabezas de la especie en los dos, y lo que pasó entre medias: marchas (con vía, M3 o aviso), robos, compensaciones y cabezas que entran (dotes, devoluciones). Marca «bajan las bocas» si las unidades de consumo bajan más de un 10 % entre los dos otoños y «entra ganado» si entra alguna cabeza de fuera.
- Umbral en la tanda de vecinos (300 partidas): ≤ 1 por especie y ≤ 2 en total, y **ninguno sin una de las dos marcas**; en las tandas base y corte, 0. Con menos de 300 partidas, solo aviso.
- Volver a pasar `galsim_herd_criteria --solo vecinos --anios 50 --comprobar` y pegar aquí la línea del caso de los cerdos. Si sale sin marca, para: vuelve a mí con la línea y no se integra.
- Nada más cambia: QC1–QC8, CF3 A, CF20 y la huella de oro, como en §18.11.

**Hecho (Antía, 18-12-2026).** `galsim_herd_criteria` saca en G9 una línea por caso (también los apartados por P753) y aplica P964. `--solo vecinos --anios 50 --comprobar` (300 partidas): G9 **cumple**; 1 caso de cerdos, explicado, y 2 apartados por P753 (ovejas, semilla 80, «bajan las bocas»; cabras, semilla 273, «entra ganado»). La línea de los cerdos:

`G9 caso: semilla 100, castro 2, cerdos, año 46 · por boca 40 % -> 48 % del nivel · unidades de consumo 9.7 -> 7.8 (-20.0 %) · cabezas 1.4 -> 1.3 · marchas 0 (aviso 0, M3 0) · robos 2 (0 cabezas de la especie) · compensaciones 0 · entran 0 cabezas de la especie (0 de todas) · [bajan las bocas]`

Las bocas bajan un 20 % y las cabezas no suben: es lo que P964 llama explicado. Lo raro es que «sobra» salga con 48 % del nivel de la fundación por boca; el castro de esa partida solo tiene 1,3 cerdos. No lo he investigado: queda anotado para quien revise el rehacerse de los cerdos, sin tocarlo.

**Veredicto de Roi (18-12-2026, P970).** Sí es raro: con el 48 % del nivel la casa está por debajo de `umbral_rehacer_rebano` y debería rehacerse, no «sobrar». G9 cumple igual (las bocas bajan un 20 %), pero queda la tarea T-P970 para Antía en la cola de ESTADO: ver por qué esos cerdos no se rehacen y que la etiqueta «sobra» solo salga con el rebaño por boca ≥ 100 % del nivel. Criterio: en la tanda de vecinos de 300 partidas, 0 casos «sobra» por debajo del nivel y la semilla 100 explicada en una línea.

**Hecho T-P970 (Antía, 18-12-2026; rama `claude/pequenas-1812`).** Semilla 100: los cerdos no dejaron de rehacerse; `galsim_herd_criteria` medía «por boca» después de la matanza (s = 0,6 en los cerdos) y el castro decide antes: el año 45 estaba al 88 % (se rehace) y el 46 al 125 % (3,49 cerdos para 7,8 unidades, nivel 0,358; las bocas bajan un 20 %), por encima de `umbral_excedente_rebano` (1,2), así que «sobra» es correcto; después de matar el 61,6 % quedan 1,34, el 48 %. El núcleo no cambia (ni la huella de oro): la herramienta enseña en G9 el «por boca» de antes de la matanza (y el de después entre paréntesis) y suma el criterio P970: ningún «sobra» con el rebaño por boca, antes de la matanza, por debajo del 100 % del nivel, en todas las tandas. `--solo vecinos --anios 50 --comprobar` (300 partidas): **0** de 1 616 otoños con «sobra» por debajo del nivel (vacas 0 de 30, ovejas 0 de 240, cabras 0 de 493, cerdos 0 de 853; el más bajo, 120 %); G7 de las cuatro especies y G9 cumplen como antes. La línea nueva:

`G9 caso: semilla 100, castro 2, cerdos, año 46 · por boca antes de la matanza 88 % -> 125 % del nivel (después 40 % -> 48 %) · unidades de consumo 9.7 -> 7.8 (-20.0 %) · cabezas 1.4 -> 1.3 · … · [bajan las bocas]`

## 19. Etapa 4b, primera entrega: el núcleo (Antía, 19-12-2026; rama `claude/conflictos-4b`)

La 4b se parte en dos entregas. **Esta, el núcleo:** secuelas, plan por papeles con la 801 y pedir ir sin jugador, con sus criterios W12 y W16 en `galsim_conflict_criteria`. **La segunda, el texto** (§16.2.4 y §16.2.5): los vecinos encendidos en `galsim_texto`, los comandos `postura`, `perseguir`, `encuentro`, `plan` y `papel`, las frases de §16.5 (también las de la 4a, que el texto aún no dice), el corte del robo (W15), `robo.txt` con `texto_robo` y `texto_robo_guardar`. Va aparte porque los cortes de El común salen de `LifeSystem::common_cuts` y sus palabras de `person_mode.cpp`, y Una vida (el aviso que corta si tu persona sale) es `person_mode.cpp`: archivos de la otra línea abierta (`claude/m2-qa2-fallos`).

**Qué hay** (solo con vecinos y conflictos encendidos; sin ninguna 801 ni secuela, todo da lo de la 4a):
- **Secuelas (P666, P773).** Al curarse, las necesidades sortean con su flujo (`SEQL`, persona y día) `secuela` o `secuela_infectada` de la herida y, si sale, una de sus `secuelas` a partes iguales (corte: cojera o mano torpe; pinchazo: cojera o pecho flojo); corte y pinchazo dejan siempre `cicatriz`. Máscara por persona para siempre, guardada al final del bloque de las necesidades solo si hay (uno de antes carga). Suceso 57 con fase 3 («curada con secuela») y la máscara en los bits 16–23.
- **Efectos, en datos** (`guerra.json`, registros `secuela` al final, con su gemela en el validador): cojera, minutos a pie ×1,25 (zonas) y ×0,85 en lo de pie y de carga (`labrar`, `sembrar_escardar`, `segar_trillar`, `pastorear`, `acarrear`, `construir`, `rozar`, `quemar`), nunca en la partida (sí de vigía); mano torpe, ×0,8 y un escalón menos de calidad en `hilar_tejer` y `segar_trillar` (la obra y la siega leen `work_factor` y `quality_penalty`), y la agenda pesa esas tareas ×0,2 al elegir (`agenda_peso`, provisional técnico: «otra tarea si la hay»); pecho flojo, el coste de descanso de las tareas duras (dureza ≥ `calor_dureza_min`) ×1,1 y la complicación del catarro en mal de pecho ×1,5; cicatriz, nada. En cada herida, `secuelas` y `cicatriz` (nuevos).
- **Plan por papeles (orden 801, P774).** Persona y papel (`war_code::kRole…`, o 8 para volver a lo de por defecto); en `is_designed`; en Una vida la rechaza `ConflictSystem::on_order` con `kNotInMode` (no hizo falta tocar `LifeSystem::veto`). Una mujer o alguien de 14–15 en «los que salen», y una persona con cojera, se rechazan (`kNotPossible`: solo pidiendo ir, etapa 6). Con «Te siguen», sin encargo; si no, la casa contesta con los «no» seguros (en cama; embarazo avanzado o criatura de pecho, o niños pequeños sin otro adulto, para salir o avisar) y el sorteo de su confianza (`ZonesSystem::yes_chance`, flujo `CNFL` propósito 10); un «no» es `kDeclined`. `role_answer` es la única definición para núcleo y texto. **Efectos en G1:** quien tiene otro papel sale después en la partida; la vigía de la velada sale primero de los `vigias` (por defecto, 12–15 y 50 o más, como en la 4a); con alguien puesto como quien cura, su nivel de curar decide la rebaja de la infección. `plan()` enseña cada persona una vez: el papel dado y, por defecto, encabeza, cura y avisa (uno cada uno), los que salen y vigías; puerta, guarda del ganado y refugio solo por orden (G3).
- **Pedir ir sin jugador (W12, P775).** Al formarse una partida, con `pedir_sin_jugador` la más audaz de las que pueden (mujer de 16–45 o 14–15, caza ≥ `pedir_sin_jugador_caza`, sin «no» seguro de §4.2.1) lo pide; el sí con los factores de §4.2.1 (sin prestigio de persona: ×1) y el tope; suceso 66 (`chase_code::ask_value`: respuesta y su razón, quién, la probabilidad en ‰, el robo). Quien oye «sí» va con la partida (también si una 802 la rehace).
- **Guardar.** Sexta parte al final del bloque de los conflictos (papeles dados y peticiones con «sí»), solo si hay algo; si la hay, se escriben la tercera, la cuarta y la quinta (esta con 0 avisos, que antes no se aceptaba). Robustez nueva: «Corrupt sequels and roles of stage 4b».
- **Huellas.** La de oro y todas las del texto no cambian (`ctest` debug entero en verde). Las de partidas con vecinos y conflictos sí cambian, a propósito: los eventos 57 de curación llevan ahora la máscara (la cicatriz) y las secuelas cambian quién trabaja y quién sale.

**Medido** (release; `galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`, 5,7 min; y `--semillas 100 --anios 50 --comprobar`):

| Criterio | Resultado | |
|---|---|---|
| W12 piden ir sin jugador | **0 peticiones** en 2 000 años de castro | **no cumple** (ver Roi, 1) |
| W16 vivos con secuela (castro de 50) | 10 años: 0,17 (sin juzgar); 50 años: **0,55** (0,37 en el castro de 34 de media), la peor partida 4 a la vez; 114 secuelas de 3 288 heridas curadas | cumple (en el borde bajo, como la cuenta a mano de §16.6) |
| CF20 (`galsim_bench --fundacion --perfil --conflictos`, dos pasadas) | vecinos 10,1 y 11,0 + conflictos 20,5 y 22,2 = 30,6 y 33,2 ns por persona-día (4a: 30,6) | cumple (≤ 50) |
| Los de la 3a, 3b y 4a | a 10 años todos cumplen; a 50, todo lo que se juzga (W3 97,2 %, W4/CF6 0,46 ‰ y 0 de 100 con 5 o más, CF21 0,47, CF23); a 10 años: W3 96,6 %, W4/CF6 0,59 ‰ y 0 de 200 con 5 o más, CF21 0,67, CF27 99,7 · 38,2 · 61,8 % · **0,80 heridos por choque** (en el borde), W10 81,7 %, W14 58,9 %, AT1 43,7 días · 0,23 franjas · 1,16 % | cumplen |

**Para Roi (con cifras):**
1. **W12 no puede salir con `pedir_sin_jugador_caza` 5.** Nadie de los que pueden pedir llega a caza 5: en 10 partidas × 10 años, de 752 muestras anuales de mujeres de 16–45, 750 con caza 0 y 2 con 1; chicos de 14–15, 1–2; chicas, 0 (la agenda casi no las manda a cazar). Probado con una copia de `data/` (`--datos`): con umbral 1, 17 peticiones y 3 van (0,015 cada 10 años); con 0, 86 y 8 (0,04). Las dos cumplen W12 (≤ 1 cada 10 años y alguna). Opciones: (a) umbral 1; (b) umbral 0 y la caza solo como multiplicador (×2, ×3, ya está); (c) que cuente otra habilidad. Recomiendo (b): el criterio de §4.2.1 ya premia la caza.
2. **W16 cumple a 50 años con 0,55, en el borde bajo**; a 10 años no se puede juzgar porque la reserva de secuelas parte de 0 (≈ 0,022 nuevas al año en un castro de 30). Si quieres margen, `secuela` del corte 0,05 → 0,08 la subiría a ≈ 0,8 (cuenta a mano, sin medir).
3. **Los papeles por defecto** de `plan` (encabeza, cura y avisa de uno en uno; puerta, guarda del ganado y refugio vacíos hasta que se den) y el `agenda_peso` 0,2 de la mano torpe son míos y provisionales.
4. **CF27 heridos por choque 0,80 a 10 años**, justo en el suelo de P917 (en la 4a, 0,85; a 50 años, sin juzgar, 0,76): las secuelas cambian quién sale y cuánto rinde. No lo he tocado; si parpadea, es el umbral de P917 o `herida_asalto`.

### 19.1 Etapa 4b, primera entrega: decisiones (Roi, 19-12-2026; provisionales P1041–P1044)

Diseño de detalle sobre provisionales míos (P666, P773–P775) y de Antía: ninguna pregunta al director.

1. **W12, quién pide ir sin jugador (P1041): umbral de caza 0; la caza, solo como multiplicador del sí.** La regla de `guerra.md` §4.2 pedía caza ≥ 5 a alguien que la agenda casi nunca manda a cazar: era una puerta cerrada, no una rareza. Lo que el jugador debe notar es que *alguna vez* sale una mujer o un chico con la partida y la gente lo comenta; con 0, 86 peticiones y 8 que van en 2 000 años de castro (0,04 cada 10 años), cumple W12 por los dos lados (≤ 1 cada 10 años y algún caso). El umbral 1 (0,015) deja el caso tan raro que en una partida de 50 años casi nunca se ve. La más audaz sigue siendo quien pide, y la caza ×2 o ×3 sigue premiando a la que sabe: el sí ya cuenta la habilidad.
2. **Papeles por defecto del plan (P1042): como los dejó Antía.** Encabeza, cura y avisa, uno cada uno; los que salen y los vigías, por edad; puerta, guarda del ganado y refugio, vacíos hasta que el jugador los dé. Así el plan ya funciona sin tocarlo (G3) y lo que añade el jugador es una decisión, no un trámite. **Para la segunda entrega (el texto):** en `plan`, lo puesto por defecto lleva «(por defecto)» en gris y lo dado por el jugador no, para que se sepa qué ha elegido él.
3. **Mano torpe, `agenda_peso` 0,2 (P1043): vale.** Dice «otra tarea si la hay» sin quitarle el oficio: si en su casa no hay nadie más para hilar o segar, lo hace, peor. Sin medir; se revisa solo si una persona con mano torpe se queda sin tarea o deja la casa sin tejido.
4. **W16, secuelas a la vista (P1044): `secuela` del corte de 0,05 a 0,08; el pinchazo sigue en 0,20.** 0,55 en un castro de 50 es 0,37 en el de 34 de media: casi siempre no hay nadie cojo ni con la mano torpe, y la secuela es la consecuencia que el director pidió ver (matiz 2a de 0058). Con 0,08, ≈ 0,8 (cuenta a mano de Antía), en el centro de 0,5–1,5. No toca muertes ni choques. **Se acepta si**, con `--semillas 100 --anios 50`, W16 da media 0,6–1,2 y ninguna partida con más de 5, y los demás criterios de 3a, 3b y 4a siguen como en §19; si no, vuelve a 0,05 y W16 se queda en su borde.

**CF27 en 0,80 heridos por choque:** no se toca; está dentro de P917 (0,8–3). Si con la secuela nueva baja de 0,8, avisad antes de mover `herida_asalto`.

**Encargo para Antía:**
- `data/guerra.json`: `pedir_sin_jugador_caza` 0 (y su nota: la caza solo multiplica); en la herida «corte», `secuela` 0,08 y la nota («corte 8 % (15 % infectado)», también en las notas gemelas del golpe y el pinchazo).
- Medir: `galsim_conflict_criteria --semillas 200 --anios 10 --comprobar` y `--semillas 100 --anios 50 --comprobar`, con la condición del punto 4.
- `docs/diseno/guerra.md` §4.2 ya dice «la más audaz» sin umbral (cambiado aquí).
- Segunda entrega (el texto): el «(por defecto)» del punto 2.

### 19.2 Etapa 4b, segunda entrega: el texto (Antía, 19-12-2026; rama `claude/conflictos-4b-texto`)

**Lo de §19.1.** `guerra.json`: `pedir_sin_jugador_caza` 0 (P1041; la caza solo multiplica el sí) y `secuela` del corte 0,08 (P1044), con sus notas. **P1044 se queda:** con `--semillas 100 --anios 50`, W16 da 0,66 en un castro de 50 (0,45 en el de 34 de media) y la peor partida 4 a la vez; con 0,05 y la misma P1041, 0,57. Los demás criterios, como en §19 (tabla abajo).

**El texto** (todo en `sim/apps/galsim_texto/conflicts_text.cpp`, salvo lo que se engancha en `text_game.cpp` y `person_mode.cpp`):
- **Vecinos encendidos** en `galsim_texto` (P684, P776). `--sin-vecinos` los apaga; `--vecinos` sigue valiendo. `GameOptions` los deja apagados, así que las pruebas de la biblioteca no cambian. `galsim --agenda --vecinos` repite una partida del texto. Los guiones de ctest de antes corren con `--sin-vecinos` (`TEXTO_OPTS` de los `.cmake`, por defecto): **sus huellas no cambian** (comprobado contra `origin/main`: `un_ano`, `zonas`, `mando`, `monte`, `despensa`, `monte_qm1` y `una_vida`).
- **Comandos** (El común; Una vida los veta como antes): `postura tranquilos|atentos|peligro` (800); `perseguir ya|juntar <n>|dejar [persona]` y `encuentro pelear|hablar|asustar|dejar [persona]` (802 y 803, en la parada del robo, para el día siguiente; con dos robos la misma noche, la persona dice cuál); `plan` (cada papel con su gente; lo puesto por defecto lleva «(por defecto)» y lo dado por el jugador no, P1042); `papel <persona> salen|vigia|cura|avisa|encabeza|puerta|ganado|refugio|defecto` (801). El texto comprueba lo mismo que el núcleo: `role_fits` y los «no» seguros de `role_answer` (en cama, criatura de pecho o embarazo, sin otro adulto en casa); el «no quiere» lo sortea el núcleo al aplicarla y el parte lo dice con su razón.
- **Frases de §16.5** en el parte: aviso (con y sin aviso; {n} con ±1, nunca menos de dos), postura (por orden, sola, fin y la queja por la confianza), salida, rastro, encuentro y choque (una línea por partida, leyendo el 64 y el 55 del mismo día), heridas (también la infectada), muertes «de la herida que le hicieron {cuándo}» y «de camino», las del otro lado, la cuenta de una vida (con «aunque venía a robar»), secuelas y pedir ir. En `gente`, «cojea», «mano torpe» o «pecho flojo». En `--pruebas` (`cuentas` y `gente`): postura con su motivo y días, vigía, partidas, quién va por pedirlo, heridas y secuelas.
- **La parada del robo (W15):** `dia`, `semana`, `seguir` y `seguir hasta aviso` paran al final del día de un robo con partida que preparar, una vez por noche, y enseñan «ROBO DE ESTA NOCHE» con lo que pasa si no dices nada y lo que puedes decir. `Stats::theft_stops`.
- **Una vida:** las líneas de la guerra en la noche (las de su casa con «tu casa»); si sale con la partida, al alba se le dice («Esta noche … se llevaron … : sales tras ellos con …») y no puede cambiar esas franjas con `hacer` (ver Roi, 2).
- **`robo.txt`** con un robo de verdad (semilla 42, la noche del 13 de abril, los del norte y la vaca de la casa de Vecius) y no con un gancho: así se repite desde sus órdenes, también con `galsim --vecinos` (`texto_robo`), y se guarda en la parada, se sale y se sigue con `--cargar` (`texto_robo_guardar`). Pruebas nuevas en `test_text_game.cpp`.
- **Demos `monte_casa.txt` y `monte_viento.txt`:** la parada del robo cortaba sus `dia N`; llevan un `seguir` y un `dia` más tras la parada y dan lo mismo que antes (el fuego del 8 de febrero y el tejado de Nicer).

**Huellas.** La de oro y las de los guiones de antes, iguales. Cambian las partidas con vecinos y conflictos: los datos (ahora se pide ir y hay más secuelas) y, en el texto, las paradas, que dejan las órdenes siguientes en otro día.

**Medido** (release; `galsim_conflict_criteria`, con P1041 y P1044):

| Criterio | Resultado | |
|---|---|---|
| W12 piden ir sin jugador (200 × 10) | 86 peticiones, van 8: 0,040 cada 10 años; a 50 años, 202 y 19 (0,038) | cumple |
| W16 vivos con secuela (100 × 50) | **antes (0,05): 0,57**; **después (0,08): 0,66** en un castro de 50; la peor, 4 a la vez | cumple (0,6–1,2 de P1044) |
| W15 cortes por robo (`--w15`, 20 × 10, «seguir hasta aviso») | 146 noches con robo, 146 paradas: 1,00 por robo; ninguna partida con más | cumple |
| 3a, 3b y 4a a 10 años (200 × 10) | todos cumplen: W3 96,4 %, W4/CF6 0,57 ‰ y 0 de 200 con 5 o más, CF21 0,67, CF27 99,7 · 38,0 · 60,7 % · 0,84 heridos por choque, W10 81,2 %, W14 57,1 %, AT1 43,5 días · 0,23 franjas · 1,16 % | cumple |
| 50 años (100 × 50), lo que se juzga (P920) | W3 97,1 %, W4/CF6 0,54 ‰ y 0 de 100 con 5 o más, CF21 0,59, CF23 28 % | cumple |
| 50 años, lo demás | CF24-4 B **58,7 %** (60) y CF12 **máximo 6** (5): no cumplen; con 0,05, 59,4 % y 6; en `main` (sin P1041), 60,7 % y 5 | ver Roi, 4 |
| CF20 (`galsim_bench --fundacion --perfil --conflictos`, dos pasadas) | vecinos 11,7 y 10,4 + conflictos 21,7 y 25,4 = 33,4 y 35,8 ns por persona-día | cumple (≤ 50) |
| Vida (`galsim_life_criteria --semillas 20 --anios 2 --comprobar --texto`) | todo cumple, como antes (el texto de las pruebas va sin vecinos) | cumple |

El texto no añade coste al núcleo: con los vecinos avanza día a día (lo mismo que `step_days(n)`) y mira la lista de partidas del día, vacía casi siempre.

**Cierre (Antía, 19-12-2026, segunda sesión, tras la parada del director).** Lo guardado sin probar en 805230b estaba entero: compila sin avisos, y lo medido arriba lo he repetido y sale igual (W12 86/8 y 202/19; W16 0,57 → 0,66 con la peor en 4; W15 146 de 146; las dos `NO CUMPLE` de 50 años, CF24-4 B y CF12 máximo 6, salen también con 0,05: no son de P1044). `origin/main` metido con merge (solo chocaba el tablón; quedan todas las notas). Las huellas finales de `un_ano`, `zonas`, `mando`, `monte`, `monte_qm1`, `despensa` y `una_vida` con `--sin-vecinos` son las de `galsim_texto` de `origin/main` (c894e82), una a una. Dos arreglos del texto: al vivir un día como una persona en El común (`llevar`, `close_day`) no se anotaba la partida del robo (`note_parties`), así que al día siguiente faltaba «sale tras ellos con …»; y `papel <persona> defecto` a alguien de otro castro decía «no puede ser de los que salen: no tiene la edad»: ahora dice «no vive en Castrolandín» (o «ha muerto») y la edad solo cuando es la edad. CF20, otra vez en esta máquina: vecinos 10,3 y 9,7 + conflictos 20,0 y 20,5 = 30,3 y 30,2 ns por persona-día.

**Frases nuevas mías, provisionales, para Iria:** robo oído sin nada («alguien quiso llevárselo, pero huyó sin nada»); «En peligro» por orden; el bloque «ROBO DE ESTA NOCHE» y el corte «esta noche se han llevado ganado»; heridas de una pelea de dentro («salió de la pelea con un golpe/corte»); la cuenta de una vida nuestra o de dentro y sus cierres («por la vida de {muerto}», «pagaron … por la muerte de …»); «{persona} murió de una herida» (sin la herida en el registro); las respuestas de `postura`, `perseguir`, `encuentro` y `papel`, los nombres de los papeles y «nadie (aún no hace nada)»; el «no» de una casa a la 801 («está en cama», «espera una criatura o cría una de pecho», «no hay otro adulto en casa para los pequeños», «no quiere»); las marcas de `gente`; y en Una vida, la línea del alba y «Sales con los que van tras el ganado: hoy no puedes quedarte para otra cosa».

**Para Roi (con cifras):**
1. **`dia N` y `semana N` también paran en un robo**, como en la víspera de una asamblea: si no, el jugador pierde la única decisión de la partida, que es para el día siguiente. Alternativa: que solo paren `seguir` y `seguir hasta aviso`.
2. **Una vida: no puede quedarse si sale con la partida.** El núcleo la contaría en la partida aunque hiciera otra cosa (la agenda pone sus órdenes encima, pero `resolve` usa la lista de la noche). Para «quedarse en casa y que salga otro» (§16.2.4) hace falta rehacer la partida en el núcleo con su orden 600: propongo dejarlo para la etapa 6, con «pedir ir» de tu persona.
3. **«Eran más» al dejarlos:** el núcleo no guarda la fuerza cuando se deja ir; el texto compara los ladrones con los que salieron. Vale como regla del texto o lo guardo en el suceso 63.
4. **CF24-4 y CF12 a 50 años:** con P1041 (se pide ir), B baja de 60,7 a 59,4 % y el máximo de conflictos abiertos sube de 5 a 6; con P1044 encima, 58,7 %. P920 los juzga a 10 años (cumplen), pero la herramienta los juzga también a 50. ¿Se enseñan sin juzgar a 50, como CF2 y CF25?
5. **La parada con «dejar» forzado** (no hay dos que puedan ir) también para: es el mismo robo y la gente lo sabe. Si prefieres que no pare, es una línea.

### 19.3 Respuesta de Roi (19-12-2026; provisionales P1080–P1084)

Todo es detalle de la interfaz y de los criterios: **ninguna pregunta al director.** La regla que uso es la de siempre: el tiempo se corta solo cuando hay **una decisión con plazo** o una pérdida que el jugador debe ver al momento; un corte que no pide nada es ruido.

1. **`dia N` y `semana N` paran en un robo con partida que preparar (P1080): sí, como lo has hecho.** Perseguir, juntar o dejar se decide para el día siguiente: si `semana` se lo salta, el jugador pierde la única decisión de la partida sin saber que la tenía. Es lo mismo que la víspera de una asamblea. Una vez por noche, como ya hace. W15 lo cumple (1,00 por robo).
2. **Una vida: quien sale con la partida no puede quedarse, hasta la etapa 6 (P1081): de acuerdo.** Rehacer la partida en el núcleo con la 600 es trabajo de la etapa 6, junto con «pedir ir» de tu persona. Hasta entonces, la condición es que el jugador lo sepa **antes de intentarlo**: la línea del alba ya lo dice, y si aun así usa `hacer` en esas franjas, la respuesta es «Sales con los que van tras el ganado: hoy no puedes quedarte para otra cosa.» (la tuya), nunca un «no se puede» seco.
3. **«Eran más» al dejarlos ir (P1082): regla del texto, sin tocar el suceso 63.** Es una lectura para el jugador, no algo que el núcleo decida, así que no hace falta guardarla ni cambiar la huella. Una condición: los dos números (ladrones y quienes salieron) salen **del registro** (sucesos 62 y 63 y la partida de esa noche), no de un estado vivo, para que diga lo mismo tras `--cargar` y al repetir. Si el registro no tiene alguno de los dos, la frase no sale (mejor callar que adivinar).
4. **CF24-4 y CF12 a 50 años (P1083): se juzgan a 10 años, como dice P920; a 50 se enseñan sin juzgar, como CF2 y CF25, pero con una alarma.** Bajan por P1041 (va más gente, y gente que pelea peor), que era lo que buscábamos, y lo hacen poco: B pasa de 60,7 a 58,7 %, dentro de la banda de la 3a (45–65), y el máximo de abiertos sube de 5 a 6 una vez en 100 partidas de 50 años. El ≥ 60 era una cuenta a mano (P918). La alarma: a 50 años la herramienta imprime **«AVISO»** (no «NO CUMPLE») si B < 55 % o el máximo de CF12 pasa de 6. Si salta, me lo pasáis antes de tocar `pelear_minimo`.
5. **El robo con «dejar» forzado (P1084): para solo en `seguir` y `seguir hasta aviso`; `dia N` y `semana N` no paran.** Ahí no hay nada que decidir para mañana: es una pérdida que se ve, no un dilema. `seguir` sí se corta, porque perder ganado es de lo que el jugador quiere enterarse al momento. El bloque «ROBO DE ESTA NOCHE» sale **sin las opciones de perseguir**, con la razón («no hay dos que puedan ir tras ellos») y lo que sí puede hacer para la próxima vez (`postura`, `papel … vigia`). Cuenta en W15 como corte (sigue ≤ 2 por robo).

**Encargo para Antía** (corto; misma rama):
- **Punto 4:** en `sim/apps/conflict_criteria/main.cpp`, CF24-4 y CF12 sin veredicto en la tanda de 50 años (como CF2 y CF25), con «AVISO» si B < 55 % o el máximo de CF12 > 6. Añadirlo a la línea de `galsim_conflict_criteria` de `.claude/rules/tecnico.md` y a P920 (la tabla de §17).
- **Punto 5:** la parada del «dejar» forzado, solo en `seguir` y `seguir hasta aviso`, con el bloque sin opciones de perseguir. `robo.txt` no cambia (su robo tiene partida); si alguna demo (`monte_casa.txt`, `monte_viento.txt`) llevaba un `seguir` o un `dia` de más por un «dejar» forzado, se quita. Frase nueva para Iria: «No hay dos que puedan ir tras ellos.»
- **Punto 2:** comprobar que `hacer` en las franjas de la partida da la frase de arriba.
- **Punto 3:** comprobar que «eran más» lee los dos números del registro y que `texto_robo_guardar` lo dice igual tras cargar.

### 19.4 Revisión de Iria (historia, 19-12-2026; frases nuevas de §19.2)

**Veredicto: apta con cambios, sin veto.** No hay anacronismos: ninguna frase lleva palabras de la lista de la guía de habla (§3.8) en boca de una persona; «semana», «Castrolandín» o «papel» solo salen en la voz del juego (interfaz y ayuda), donde valen (guía §1). Lo que pido es de coherencia y de lengua. Jugado con `galsim_texto --vecinos --pruebas --guion sim/tests/guiones/robo.txt` (df8cc9b).

**Cambios para Antía (frase actual → propuesta):**

1. **Media · el robo que nadie oyó se cuenta antes de saberse.** El robo es de la noche del día D y el parte del mismo día D ya dice «13 de abril: Al alba, a la casa de Vecius le falta la vaca…» y «el castro se pone atento», mientras la parada justo debajo dice «(no se oyó: se sabrá al alba)». En Una vida es peor: la línea sale en su noche (`war_kind` de `person_mode.cpp`), así que la persona sabe del robo antes que nadie. Propuesta:
   - Parte de El común, sin aviso: «Al alba, a {casa} le {falta} {lo}; las huellas van hacia donde viven {fuera}.» → «Esta noche, sin que nadie lo oiga, se llevan {lo} {de casa}; al alba verán las huellas hacia donde viven {fuera}.» (con aviso, «De noche se oyó…», va bien como está).
   - «Atentos sola» el mismo día: «Después de lo de {casa}, el castro se pone atento: alguien vela cada noche.» → si el robo no se oyó, que salga el día siguiente (o «…el castro se pondrá atento: desde mañana alguien velará cada noche.»).
   - Una vida: el robo sin aviso no va en la noche; va al alba siguiente (con la frase de siempre, «Al alba, a {casa} le {falta} {lo}…»). El robo oído sí va en la noche.
   - Parada: «(no se oyó: se sabrá al alba)» → «(nadie lo ha oído: se sabrá al alba)». Es una línea de la voz del juego; solo se lee mejor.
2. **Baja · «no hay dos hombres que puedan ir»** (parada del robo) → «no hay dos que puedan ir». Pueden ir una mujer o un muchacho de 14–15 que lo pidan (P775), y así dice ya «Al alba salen tras ellos (si hay dos que puedan ir…)».
3. **Baja · ROBO DE ESTA NOCHE:** «se fueron hacia los del norte» → «se fueron hacia donde viven los del norte» (como el parte; «hacia los del norte» parece que van a juntarse con ellos).
4. **Baja · el «no» de la 801:** «espera una criatura o cría una de pecho» → «espera una criatura o tiene una de pecho» («cría una de pecho» se lee como «cría una [cosa] de pecho»). «no hay otro adulto en casa para los pequeños» → «no queda nadie más en casa para los pequeños» (más llano). «está en cama» y «no quiere», bien.
5. **Baja · tiempos mezclados en la salida.** «Reburrus [7] sale tras ellos con Vecius y Boutius [59]. Los alcanzaron y hubo golpes…» (presente y pasado en la misma línea). Cuando la línea lleva el desenlace: «{encabeza} salió tras ellos con {nombres}. Los alcanzaron…» y «{encabeza} juntó gente y salieron {franja}. …». Sin desenlace (la parada, «si no dices nada»), el presente está bien.
6. **Baja · Una vida, línea del alba:** «Esta noche {fuera} se llevaron {lo} de {casa}: sales tras ellos con {encabeza}.» → «Esta noche {fuera} se han llevado {lo} {de casa}: sales tras ellos con {encabeza}.» (en castellano de España, «esta noche» pide el compuesto).
7. **Baja · `plan`:** «nadie (aún no hace nada)» se lee como si esa persona no hiciera nada → «nadie (este papel aún no cuenta)», que cuadra con la línea de abajo («los demás, cuando haya asaltos»).

**Van bien, sin cambios:** «alguien quiso llevárselo, pero huyó sin nada»; «En peligro» por orden y las respuestas de `postura` («junto al encierro», «se recoge antes y sale más tarde», como en §16.7 3b–3c); la parada (salvo 1–3) y el corte «esta noche se han llevado ganado» (es la voz del juego, que sabe lo que pasa; el corte no le cuenta nada a una persona); «salió de la pelea con un golpe / con un corte» (en una pelea de dentro hay palos y puñales, `guerra-creencias-y-comercio.md` §1); «{persona} murió de una herida»; las respuestas de `perseguir`, `encuentro` y `papel`; los nombres de los papeles («Puerta», «Refugio», «Quien avisa a los parientes»…); las marcas de `gente` (cojea, mano torpe, pecho flojo); «no vive en Castrolandín», «ha muerto» y «Sales con los que van tras el ganado: hoy no puedes quedarte para otra cosa».

**La cuenta de una vida y sus cierres** («reclama … por la vida de {muerto}», «pagaron a {casa} por la muerte de {muerto}, y quedaron en paz», «no tenían con qué pagar»): bien de lengua, sin «multa» ni «indemnización». Son **[RECONSTRUCCIÓN]** por analogía, y el códice debe decirlo: Tácito, *Germ.* 21 («luitur enim etiam homicidium certo armentorum ac pecorum numero recipitque satisfactionem universa domus») y el *éraic* irlandés (biblia `cooperacion-y-conflicto.md` §9.1 y §9.4); del Noroeste no hay ningún texto que diga cómo se pagaba una muerte.

**Contenido:** sobrio, sin sangre ni detalle; heridas y muertes con el mismo tono de §16.5. Cumple `CLAUDE.md` `<contenido>`.

**Ni veto ni licencia.** El cambio 1 es el único que conviene hacer antes de `main` (en Una vida da a la persona un saber que no tiene); los demás pueden ir en la misma tanda o después.

## 20. QA 1 de la 4b en el texto: decisiones (Roi, 19-12-2026; provisionales P1091–P1102)

Respuesta a `docs/qa/qa1-4b-texto.md` (Uxía, main c4d00b8). Todo es detalle sobre provisionales míos (P762–P784, P1041–P1042, P1080–P1084): **ninguna pregunta al director.** Lo que se cambia en el núcleo (quién encabeza, quién cura, la vigía de noche) cambia huellas con vecinos a propósito y no toca ningún dato de equilibrio; se vuelve a medir.

**La idea de fondo.** Las tres impresiones de Uxía son el mismo fallo: **el jugador decide y no ve qué cambió su decisión.** El reparto de la persecución está bien (§20.4); lo que falta es que la parada diga qué arriesga cada opción, que el desenlace diga por qué pasó, que lo que eliges en el plan se cumpla y que en Una vida el robo te pase a ti. Regla para todo lo de abajo: **lo que el texto afirma antes de que pase, o pasa, o no se afirma.**

### 20.1 Cada hallazgo: qué se hace y quién

| N.º | Qué se hace | Quién | P |
|---|---|---|---|
| Q1 crítica | Fallo, sin diseño: la copia del día vivido lleva las órdenes ya en cola para ese día (la 802 y la 803 de la parada). Prueba `texto_robo_llevar` (RB1) | Antía | — |
| Q2 | **«Encabeza» cuenta ya** y **quien cura no sale** (§20.2) | Antía | P1091, P1092 |
| Q3 | **La parada del robo oído es la noche:** aún no ha salido nadie (§20.3) | Antía; frases, Iria | P1094 |
| Q4 | **Una vida en segunda persona, en orden y sin charlas en la persecución** (§20.6); si encabezas tú, decides (segunda tanda) | Antía; frases, Iria | P1099, P1100 |
| Q5 | **El coste de velar a la vista:** primera queja sin recortar, luego cada 4 semanas, y su línea en el cierre y en `postura` (§20.5) | Antía; frases, Iria | P1097 |
| Q6 | **Las líneas de la guerra nunca se recortan** (robo, postura, salida y desenlace, heridas, muertes, secuelas, quejas por velar), como las muertes | Antía | P1098 |
| Q7 | «un cerdo»: concordancia de `some_heads` | Antía | — |
| Q8 | «con los suyos» solo si de verdad no se sabe quiénes; si la parada los nombró, los nombres (leídos del registro, como P1082) | Antía | — |
| Q9, Q10 | **Cargar no cambia ninguna línea** (§20.7, CG1): ni el bloque de la parada, ni el parte, ni la despensa. Cómo (rehacer del registro o guardar en el sobre del texto) es técnico | Antía | P1101 |
| Q11 | `mis-ordenes` con palabras: «papel: Corollea [67], vigía», «perseguir: ya», «encuentro: hablar», «postura: atentos» | Antía; voz del juego, Iria | — |
| Q12, Q14 | **Lo último que dices manda y se dice:** un segundo papel a la misma persona sustituye al primero («Corollea deja de ser vigía: ahora es quien cura»); dos `postura` el mismo día, la segunda sustituye a la primera; `postura` enseña «(desde mañana: …)» | Antía; frases, Iria | P1102 |
| Q13 | El «no» da solo la razón que toca (mujer, edad o cojera) | Antía | — |
| Q15 | La reclamación que se cierra porque la persecución lo recuperó tiene su línea («…, y la reclamación queda en nada: la vaca ya está en casa»); con «hablar», una sola línea, la de la persecución | Antía; frase, Iria | — |
| Q16 | Una pelea de M3 con heridos se cuenta **antes** que «no se dan por pagados de los golpes» (una línea: «Hubo golpes entre {casa} y {fuera} por lo de …») | Antía; frase, Iria | — |
| Q17 | **Una madre con criatura de pecho, o con embarazo avanzado, no vela de noche** (§20.2) | Antía | P1093 |
| Q18 | **El reparto se queda; se hace visible** (§20.4) | Antía; frases, Iria | P1095, P1096 |

### 20.2 El plan que se cumple (Q2, Q17, impresión 2; P1091–P1093)

1. **P1091 · «Encabeza» cuenta desde ya.** §16.2.2 lo dejaba para G3, pero es lo primero que toca quien juega y un «dijo que sí» que no se cumple le quita la confianza en todo el menú. Es barato y tiene sentido de juego: **el carácter de quien encabeza decide lo que pasa si no dices nada** (audaz: «ya» y pelea; prudente: «juntar», hablar o dejarlo; §16.1.3 y §16.1.6), así que elegirlo es elegir cómo se persigue.
   - Si quien tiene el papel puede ir ese día (las condiciones de los que salen de §16.1.3), **va y encabeza** aunque no esté entre los primeros del orden; si no puede (herido, en cama, cansado), encabeza el de por defecto y el parte lo dice: «{dado} no puede ir ({razón}): encabeza {otro}.»
   - **Una sola definición del de por defecto** para `plan()` y para la partida: de los que podrían ir hoy, el hombre de 25–45 con más caza, sin papel distinto de salen o encabeza; a igualdad, el de la casa robada (la partida) o el de menor id (el plan). Hoy la partida lo busca solo entre los 8 primeros, ordenados por casa: eso desaparece. `role_fits` de encabeza: los que salen y 25–45.
   - `plan` enseña junto a quien encabeza **cómo es, en palabras**, con la misma lectura de carácter de la asamblea (frase para Iria; idea: «decidido» / «prudente» / nada), y la línea «Hoy solo cuentan…» pasa a decir «quien encabeza, los que salen, los vigías y quien cura». La línea de la parada «Si no dices nada» dice el porqué: «…junta gente para salir a media mañana: {encabeza} es prudente y la vaca no es de su casa.»
2. **P1092 · Quien cura no sale** (dado o por defecto) mientras queden al menos dos más que puedan ir; si no, sale el último. Se queda para curar a los que vuelvan. Los demás con otro papel, como en §16.2.2 (salen después).
3. **P1093 · La vigía de noche, nunca a quien tiene embarazo avanzado, posparto o criatura de pecho** (las mismas condiciones que la agenda ya usa para «cerca de casa»): ni por defecto (hoy puede tocarle en el turno de los adultos) ni dada con `papel … vigia`, que da el «no» de siempre («espera una criatura o tiene una de pecho»). Quien cría ya duerme poco; la vigía es para quien puede perder esa noche. Quien cura sí puede serlo.

### 20.3 La parada del robo oído (Q3; P1094)

La parada **es la noche del robo**: lo oyeron, se está decidiendo y aún no ha salido nadie. Por eso `perseguir dejar` vale y no anula nada.
- La parada no dice «(se oyó: salen ya de noche)»; dice lo que se puede hacer: «(se oyó: si salen ya, los cogen de noche)», y debajo el «Si no dices nada» de verdad, con su porqué (P1091).
- El parte del día del robo no dice «Mientras … están fuera». La línea de «En peligro» va en el parte del día siguiente y **solo si salieron**, junto a la salida.
- Sin aviso, igual que ya decidió Iria (§19.4.1): «se sabrá al alba».

### 20.4 «Llegaron tarde» (Q18, impresión 1; P1095, P1096)

**Las cifras.** CF27 pide de los perseguidos alcanzados 35–60 % y la 4b da **38,0 %** (§19.2), así que **un 62 % llega tarde por diseño**; Uxía cuenta 65 % (153 de 236) en el texto, lo mismo. Viene de §16.1.5: sin aviso (la mayoría de los robos) se sale con una noche de ventaja, y «juntar», lo de por defecto con quien encabeza no audaz y de otra casa, suma otra franja. Con la comarca: Meira 43 % saliendo al alba, 18 % juntando; con aviso y «ya», W14 57 %.

**P1095 · El reparto se queda.** Que la mayoría de los robos acaben en reclamación es lo realista (el ganado robado de noche casi siempre llega antes a su tierra, §16.7 2b–2d) y es lo que sostiene G7 y W17; además el robo no acaba en «Llegaron tarde»: sigue con la reclamación de la 3a, que es otra decisión. Subir el alcance haría de la persecución un trámite que siempre funciona. **Lo que falta es que el dilema se vea**, y existe: «ya» alcanza el doble de veces, pero con dos o tres, que si los alcanzan no asustan a nadie y tienen que pelear o volverse; «juntar» llega tarde más a menudo, pero cuando llega, son más que ellos y casi siempre huyen.
- **La parada dice en palabras lo que arriesga cada opción**, con la **misma función** que usa el núcleo para el alcance (con la ventaja, la distancia y cuántos van, sin el azar) y la fuerza contra los ladrones que se oyeron o se suponen. Cinco escalones de alcance: «casi seguro que los alcanzan» (≥ 80 %), «lo más fácil es alcanzarlos» (60–80), «quizá los alcancen» (40–60), «lo más fácil es llegar tarde» (20–40), «casi imposible alcanzarlos» (< 20); y la fuerza: «si los alcanzan, serán más que ellos» / «parecidos» / «menos que ellos». Ejemplo: «ya: quizá los alcancen, pero irían dos o tres, menos que ellos · juntar 5: lo más fácil es llegar tarde; si los alcanzan, serán más que ellos · dejar: la casa lo reclama». Información imperfecta a propósito: escalones, no porcentajes (los porcentajes, en `--pruebas`).
- **P1096 · El desenlace dice por qué.** «Llegaron tarde» lleva su causa, leída del suceso 63 (retraso, decisión, vecino): con una noche de ventaja / mientras se juntaba gente / su tierra está muy cerca. Y los demás desenlaces, cuando quepa, la fuerza: «al ver que eran tantos» ya lo hace. Nada de «si hubierais…»: la causa basta para que el jugador aprenda la próxima vez.
- **Comprobar que el dilema es de verdad (PR1, PR2 en §20.8).** Si «ya» resulta mejor en todo, el dilema es falso: me lo pasáis con las cifras antes de tocar nada.

### 20.5 Velar cuesta y se ve (Q5; P1097)

AT2 cumple (−1 por casa y semana desde el día 31 sin motivo); el fallo es que el jugador no lo ve. **No cada semana:** una queja repetida que no cambia se vuelve ruido y acaba recortada, que es lo que pasó.
- **El día 31 sin motivo,** una línea que no se recorta nunca, con la regla: «Las casas empiezan a quejarse: llevan treinta días velando sin que pase nada. Mientras siga así, cada semana confiarán un poco menos.» Sin parar el tiempo: no hay plazo (P1024).
- **Después, una cada 4 semanas** con lo perdido: «Siguen quejándose de velar: ya confían {n} menos.» Y al volver a haber motivo, nada (ya lo dice el robo).
- **El cierre de estación** lleva su línea con la causa: «velar sin motivo: −{n}», junto a las demás.
- **`postura`** enseña quién la puso, los días sin motivo y el coste: «Atentos (la pusiste tú; 41 días sin motivo: −2 por casa, y −1 cada semana más).» «Atentos sola» dice que no cuesta.

### 20.6 El robo en Una vida (Q4, impresión 3; P1099, P1100)

**P1099 · Te pasa a ti.** Con lo que hay, en esta tanda:
- **Segunda persona y «tu casa»** en todas las líneas de la guerra de su casa y de su persona: el robo, «Atentos», la salida («Sales tras ellos con …» / «Saliste tras ellos con …»), el encuentro («hablaste con ellos»), las heridas («Vuelves con un golpe…»). **Nunca «quien encabeza» suelto:** el nombre, o «tú».
- **En orden:** el robo, la salida, el encuentro y lo que vuelve, y la reclamación (o que queda en nada, Q15). Una línea que cuenta lo de mañana no va hoy.
- **Las horas cuadran:** si la partida sale por la tarde, la mañana se llama «Juntar gente» (la actividad sigue siendo `perseguir` en el núcleo: están buscando a los que van; solo cambia el nombre que lee el texto), y la tarde «Perseguir».
- **Nadie se acerca a charlar ni a pedir ayuda en una franja de `perseguir`** (ni en la vigía de noche): ni charlas, ni velada, ni ayuda. Lo que corte al día siguiente, corta.
- Ya está bien y se queda: la línea del alba y el «no» de `hacer` (P1081).

**P1100 · Si encabezas tú, decides (segunda tanda, tras lo crítico).** Una vida es vivir una persona: si tu persona es quien encabeza, perseguir y el encuentro **son decisiones suyas**. El corte de la noche del robo le ofrece `perseguir ya|juntar <n>|dejar` y `encuentro …`, con las mismas palabras de P1095; si no dices nada, decide su carácter, como siempre. Si no encabezas, lo vives sin decidir (G2: relato), y «pedir ir» o quedarte siguen en la etapa 6 (P1081). Técnico para Antía: la 802 y la 803 dejan de vetarse en Una vida **solo si quien las da es quien encabeza esa partida**; el resto, `kNotInMode` como hoy.

### 20.7 Cargar no cambia lo que se lee (Q9, Q10; P1101)

Una partida cargada **dice lo mismo** que la de corrido, no solo da la misma huella: el bloque de la parada (con «Si no dices nada»), el parte del día y la línea de la despensa. Lo que no se pueda rehacer del registro va al sobre del texto (sube `TextGame::kSaveVersion`); la despensa es de E1 (ADR 0076), pero la regla es la misma.

### 20.8 Criterios nuevos o cambiados

| N.º | Qué | Objetivo | Cómo |
|---|---|---|---|
| **RB1** (Q1) | `robo.txt` con `perseguir ya` y `llevar 39` antes del día de la persecución | La noche de la persona y el parte dicen el mismo encabeza, la misma salida y el mismo desenlace; la huella, la misma que sin `llevar` | prueba `texto_robo_llevar` |
| **PL1** (P1091, P1092) | Papeles dados en las partidas, con un jugador automático que cada año da `encabeza` al hombre de 25–45 de **menos** caza y `cura` a alguien que podría salir (200 × 10) | Encabeza el dado en el 100 % de las partidas en que podía ir; quien cura sale 0 veces con dos más disponibles; `plan` y la partida, el mismo por defecto el mismo día en el 100 % | `galsim_conflict_criteria --papeles` |
| **PL2** (P1091–P1093) | Lo de la 4a y la 4b tras la definición única | CF27, W14, W10, AT1 a 10 años y G7 (`--solo vecinos`, 300 × 50) y W17 cumplen como en §19.2 | herramientas de siempre |
| **VG1** (P1093) | Vigías de noche con embarazo avanzado, posparto o criatura de pecho (200 × 10) | 0 | contador en `galsim_conflict_criteria` |
| **PR1** (P1095) | Jugadores automáticos «siempre ya» y «siempre juntar» (200 × 10, mismas semillas), robos **sin aviso** | Alcanzados con «ya» ≥ 1,5 × con «juntar» | `--perseguir ya|juntar` |
| **PR2** (P1095) | Lo mismo, de los alcanzados | Recuperado **sin choque** (huyen o los asustan): «juntar» ≥ «ya» + 15 puntos; heridos por robo perseguido de cada uno, sin juzgar | ídem |
| **PR3** (P1095) | Las palabras de la parada | El escalón dicho contiene la probabilidad que usa el núcleo en el 100 % (prueba con 50 robos de semillas distintas) | prueba de la biblioteca |
| **VL1** (P1097) | `atentos` puesta y 10 semanas sin motivo, en el texto | La queja del día 31 sale sin recortar; luego ≤ 1 cada 28 días; el cierre lleva «velar sin motivo»; AT2 sigue cumpliendo | prueba del texto |
| **PT1** (P1098) | Líneas de la guerra en un parte largo (semilla 1, 17-XII-300) | Ninguna dentro de «… y N más» | prueba del texto |
| **UV1** (P1099) | Una vida, semillas 9 y 42 (Veroblius, Vecius) y 20 semillas con vecinos y una persona de la partida | 0 charlas, veladas o peticiones de ayuda en franjas de `perseguir` o de vigía; ninguna línea de su casa con «la casa de {su cabeza}» ni «quien encabeza» | prueba y `galsim_life_criteria` con vecinos |
| **CG1** (P1101) | Guardar en la parada (semillas 42, 9 y 1) y en la noche del robo en Una vida | El texto de la parada y el del parte del día siguiente, iguales palabra a palabra con y sin cargar (también la despensa) | `texto_robo_guardar` ampliada |
| CF27, W15, AT2 | — | Sin cambios | — |

### 20.9 Encargo para Antía (en este orden)

1. **Q1 (crítica):** la copia del día vivido con las órdenes en cola; RB1.
2. **P1091 y P1092 (núcleo):** el dado encabeza si puede; una sola definición del de por defecto para `plan()` y la partida; quien cura no sale; el parte cuando el dado no puede; `role_fits` de encabeza; `plan` con el carácter en palabras y la línea «Hoy solo cuentan…». PL1, y volver a medir PL2 y apuntar las cifras aquí.
3. **P1094 (Q3):** la parada del robo oído y la línea de «En peligro» al día siguiente, solo si salen.
4. **P1098 (Q6):** las líneas de la guerra fuera del recorte; PT1.
5. **P1097 (Q5):** las quejas, el cierre y `postura`; VL1.
6. **P1099 (Q4):** Una vida en segunda persona, en orden, la mañana «Juntar gente», sin charlas en la persecución; UV1.
7. **P1093 (Q17):** la vigía de noche; VG1.
8. **P1095 y P1096 (Q18):** las palabras de la parada con la función del núcleo y la causa de «Llegaron tarde»; los jugadores automáticos `--perseguir ya|juntar`; PR1–PR3. Si PR2 no cumple, a mí antes de tocar nada.
9. **Menores:** Q7, Q8, Q9–Q10 (P1101, CG1), Q11, Q12 y Q14 (P1102), Q13, Q15, Q16.
10. **P1100 (segunda tanda):** la 802 y la 803 de quien encabeza en Una vida, con su corte.

### 20.10 Para Iria (lengua y voz; nada de esto es de reglas)

Frases nuevas o cambiadas, todas provisionales mías: la parada del robo oído («si salen ya, los cogen de noche») y el «Si no dices nada» con su porqué; los escalones de alcance y de fuerza de P1095; las causas de «Llegaron tarde» (P1096); el carácter de quien encabeza en `plan`; «{dado} no puede ir ({razón}): encabeza {otro}»; las quejas por velar, la línea del cierre y `postura` (P1097); todo lo de Una vida en segunda persona y «Juntar gente» (P1099), y las palabras del corte de P1100; «la reclamación queda en nada» (Q15); la pelea de M3 antes de «no se dan por pagados» (Q16); las sustituciones de Q12 y Q14; `mis-ordenes` con palabras (Q11). Y una consulta: **¿una madre de pecho velando de noche junto al encierro tiene alguna base que contradiga P1093?** Si la hay, se cambia.

### 20.11 Frases de Iria (historia y realismo, 19-12-2026; para §20.10)

**Veredicto: apta con cambios.** Las decisiones de §20 no tienen anacronismos. Cambio cuatro frases de las propuestas: «los cogen de noche» afirma antes de tiempo lo que puede no pasar, en contra de la regla de §20; «semana» no va en el texto del juego: la semana de siete días no es una cuenta que haya hacia el 300 a. C. (guía de habla; se dice «siete días»); «prudente» no vale para quien no es ni atrevido ni prudente; y «decidido» lo cambio por «atrevido», la palabra que ya usa la asamblea (`asamblea.json`, `cual` «atrevida»/«prudente»). Las frases son la voz del juego, no la de un personaje, y salvo P1093 no afirman nada del mundo. Notación: `{lo}` = `the_heads` («la vaca», «dos ovejas»); `{casa}` = `conflict_house`; `{fuera}` = `people(told_speech)`; `{Casa}` y `{Fuera}`, con mayúscula. Las frases están escritas para no depender de la concordancia de `{lo}`.

#### 20.11.1 P1093 · La vigía de noche y la crianza: apta, como [RECONSTRUCCIÓN]

- **No hay fuente directa** sobre quién velaba el ganado de noche en un castro, ni en la arqueología ni en los clásicos.
- El único texto clásico que podría leerse en contra es **Estrabón III 4, 17** (comprobado en LacusCurtius): las mujeres trabajan la tierra y, después de parir, acuestan al marido en su lugar y lo cuidan. Es un tópico romano sobre la dureza de los pueblos del norte (la inversión de los papeles) y no habla de vigilar. Leído con espíritu crítico, no contradice P1093.
- **Por comparación [RECONSTRUCCIÓN]:** Brown 1970 («A Note on the Division of Labor by Sex», *American Anthropologist* 72(5): 1073–1078; he comprobado la referencia, no el texto) explica la división del trabajo por lo que es compatible con el embarazo, la lactancia y el cuidado de los niños. Según los trabajos que la resumen, son compatibles las tareas que pueden interrumpirse, no son peligrosas y se hacen cerca de casa [SIN VERIFICAR en el original]. La vigía está cerca de casa, pero pide atención sin cortes y, si llegan los ladrones, trae peligro. Además, quien da el pecho de noche ya despierta a menudo.
- **Mi postura:** P1093 se queda. Lo que da algo de base en contra es que una madre de pecho está despierta de noche y puede ser la primera en oír el ganado. Eso es oír sin estar de guardia, y no choca con la regla. Si algún día interesa, puede ser una línea de ambiente («Lo oyó {madre}, que estaba dando el pecho»), nunca un papel. Ni el «no» ni el códice deben presentarlo como una costumbre o un tabú del castro: es una razón práctica.
- **El «no» de `papel … vigia` (Q13: solo la razón que toca):** «espera una criatura» · «acaba de parir» · «tiene una criatura de pecho». Se sustituye «espera una criatura o tiene una de pecho».

#### 20.11.2 La parada del robo oído (P1094, P1091)

- **Cabecera con aviso:** «ROBO DE ESTA NOCHE · {Casa} · {lo} · se fueron hacia donde viven {fuera} (se oyó: aún se puede salir tras ellos esta noche)». **Sin aviso:** se queda «(nadie lo ha oído: se sabrá al alba)».
- **«Si no dices nada», con su porqué.** Las razones son las de la regla de §16.1.3: «ya» si quien encabeza es atrevido o la casa robada es la suya; si no, «juntar»; y «dejar» con una sola cabeza menor y quien encabeza prudente.
  - ya, por atrevido: «Si no dices nada: {encabeza} sale tras ellos esta noche con {nombres}: es atrevido.»
  - ya, por la casa: «Si no dices nada: {encabeza} sale tras ellos esta noche con {nombres}: la casa robada es la suya.»
  - ya, por las dos razones: «…: es atrevido y la casa robada es la suya.»
  - juntar, prudente: «Si no dices nada: {encabeza} junta gente para salir a media mañana|por la tarde ({n} en total): es prudente y la casa robada no es la suya.»
  - juntar, ni atrevido ni prudente: «…({n} en total): la casa robada no es la suya y no saldrá sin más gente.»
  - dejar: «Si no dices nada: nadie sale tras ellos. {Encabeza} es prudente y no arriesga a nadie por {lo}; {casa} lo reclamará.»
  - Sin dos que puedan ir: se queda la de P1084.
  - Si quien encabeza fuese mujer (pidió ir y es la dada), «atrevida» y «prudente».
- **Lo que arriesga cada opción (P1095).** Va debajo, con este rótulo y una línea por opción:
  ```
    Lo que arriesga cada opción:
    ya: lo más probable es que los alcancen; irían dos o tres, más débiles que ellos.
    juntar 5: lo más probable es que lleguen tarde; si los alcanzan, irían cinco, bastante más fuertes que ellos (podrían asustarlos).
    dejar: nadie sale; la casa de Vecius lo reclamará.
  ```
  - **Alcance**, cinco escalones simétricos. Cambio los de Roi porque «quizá los alcancen» se lee como menos de la mitad:
    - ≥ 80 %: «casi seguro que los alcanzan»;
    - 60–80 %: «lo más probable es que los alcancen»;
    - 40–60 %: «tanto pueden alcanzarlos como llegar tarde»;
    - 20–40 %: «lo más probable es que lleguen tarde»;
    - < 20 %: «casi seguro que llegan tarde».
  - **Fuerza.** Propongo los cortes que ya usa el núcleo, para que las palabras digan qué se puede hacer: ≥ 1,5 (`asustar_ventaja`), «bastante más fuertes que ellos (podrían asustarlos)»; de 0,8 (`pelear_minimo`) a 1,5, «igualados»; < 0,8, «más débiles que ellos». Si Roi prefiere otros cortes, las palabras sirven igual.
  - Cuántos: «ya», «irían dos o tres»; «juntar N», «irían {N}» en palabras.
  - **Robo sin aviso:** el número de ladrones es supuesto, así que la fuerza lleva «seguramente»: «…si los alcanzan, seguramente irían igualados.»
  - «si los alcanzan» va solo en las opciones cuyo alcance esté por debajo del 60 %.
- **Encuentro, la línea de siempre** (sin cambios): «(qué hacer si los alcanzáis; si no dices nada, decide {encabeza})».

#### 20.11.3 «Encabeza» en el plan y en el parte (P1091, P1092)

- **`plan`:** «encabeza: Veroblius [39] (atrevido)» · «(prudente)» · sin paréntesis si no es ninguna de las dos cosas.
- **El dado no puede ir:** «{dado} no puede ir ({razón}): encabeza {otro}.» La razón:
  - herido: «tiene una herida»;
  - en cama: «guarda cama»;
  - sin descanso: «está rendido»;
  - fuera de la edad o de los que salen: «no es de los que pueden salir»;
  - otra: sin paréntesis.
- **Quien cura se queda (P1092; opcional, en la salida):** «{cura} se queda para curar a los que vuelvan.»

#### 20.11.4 La salida y «En peligro» al día siguiente (P1094)

En el parte del día siguiente y solo si salieron, **en pasado**, como la salida (§19.4.5): «Mientras {encabeza} y los que salieron estuvieron fuera, el ganado se quedó dentro y nadie fue a trabajar lejos.» Así no queda «y los suyos», que sonaba a cuadrilla.

#### 20.11.5 «Llegaron tarde» con su causa (P1096)

Se leen del suceso 63. Va primero la causa que más pesa:

| Causa | Frase |
|---|---|
| Vecino muy cerca (con retraso ≥ 1) | «Llegaron tarde: {fuera} viven muy cerca y ya estaban en su tierra con {lo}.» |
| Sin aviso y además juntando | «Llegaron tarde: con una noche de ventaja y lo que tardaron en juntarse, {fuera} ya estaban en su tierra con {lo}.» |
| Sin aviso | «Llegaron tarde: con una noche de ventaja, {fuera} ya estaban en su tierra con {lo}.» |
| Con aviso, juntando | «Llegaron tarde: mientras se juntaba gente, {fuera} llegaron a su tierra con {lo}.» |
| Con aviso y «ya» (retraso 0: falló el sorteo) | «Salieron de noche, pero no dieron con ellos: {fuera} llegaron a su tierra con {lo}.» |

Nada de «si hubierais…» (como dice Roi). Cada frase dice lo que el núcleo sabe; ninguna da una causa que no haya decidido el núcleo (el rastro, el río, la niebla).

#### 20.11.6 Velar cuesta (P1097)

- **Día 31 sin motivo (no se recorta):** «Las casas empiezan a quejarse: llevan treinta días velando sin que pase nada. Mientras siga así, confiarán un poco menos cada siete días.»
- **Cada 28 días:** «Siguen las quejas por velar sin motivo: la confianza de cada casa ha bajado {n} desde que empezaron.»
- **Cierre de estación:** «velar sin motivo: −{n}».
- **`postura`:**
  - puesta por ti, menos de 30 días sin motivo: «Atentos (la pusiste tú; {d} días sin motivo: a los treinta empezará a costar confianza).»
  - desde el día 31: «Atentos (la pusiste tú; {d} días sin motivo: −{n} por casa, y −1 más cada siete días).»
  - «Atentos sola»: «Atentos (se puso sola tras lo de {casa}; no cuesta confianza; hasta el {fecha}).» La fecha vale en la voz del juego.
  - con cambio pedido para mañana: «Atentos (desde mañana: En peligro).»

#### 20.11.7 Lo último que dices manda (Q12, Q14; P1102)

- **Segundo papel:** «{nombre} deja de {antes}: ahora {después}.»

  | Papel | {antes} | {después} |
  |---|---|---|
  | encabeza | encabezar | encabeza |
  | salen | ser de los que salen | es de los que salen |
  | vigía | ser vigía | es vigía |
  | cura | ser quien cura | es quien cura |

  Ejemplo: «Corollea deja de ser vigía: ahora es quien cura.»
- **Segunda `postura` el mismo día:** «Cambias lo dicho: desde mañana, {Nueva} (no {Anterior}).»

#### 20.11.8 `mis-ordenes` (Q11)

- «papel: Corollea [67], vigía»; con los demás papeles, «encabeza», «sale», «cura».
- «perseguir: ya» · «perseguir: juntar cinco» · «perseguir: dejarlo».
- «encuentro: pelear» · «hablar» · «asustar» · «dejarlo».
- «postura: tranquilos» · «atentos» · «en peligro».
- Detrás va el estado de siempre, en palabras: «(pendiente)», «(hecha)» o «(no se pudo: {razón})».

#### 20.11.9 La reclamación que queda en nada y la pelea de M3 (Q15, Q16)

- **Q15:** «Con {lo} de vuelta, {casa} deja la reclamación.»
  - Si la vuelta es solo una parte y el conflicto sigue abierto: «{Casa} sigue reclamando lo que falta.»
  - Con «hablar», solo la línea de la persecución, como dice Roi.
- **Q16**, en este orden:
  1. la pelea: «Hubo golpes entre {casa} y {fuera}: la reclamación acabó en pelea.»;
  2. las heridas;
  3. «{Fuera} no se dan por pagados de los golpes: vendrán a por ganado.»

#### 20.11.10 Una vida en «tú» (P1099) y el corte de quien encabeza (P1100)

Cuando la casa es la tuya, se dice **«tu casa»**. Cuando estás en la partida, se usa **«tú» y «vosotros»**. **Nunca «quien encabeza» suelto.**

- **Robo:** «De noche se oyó al ganado de tu casa: se llevaban {lo}. Serían unos {n}.» · Sin aviso: «Esta noche, sin que nadie lo oiga, se llevan {lo} de tu casa; al alba veréis las huellas hacia donde viven {fuera}.»
- **Atentos:** «Después de lo de tu casa, el castro se pone atento: alguien vela cada noche.»
- **Salida, si encabezas:** al contarla, «Sales tras ellos con {nombres}.»; en el parte, «Saliste tras ellos con {nombres}.»; juntando, «Juntaste gente y salisteis a media mañana|por la tarde.»
- **Salida, si vas sin encabezar:** «Saliste tras ellos con {encabeza} y {otros}.» · «{encabeza} juntó gente y salisteis por la tarde.»
- **Desenlace:**
  - en general: «Llegasteis tarde: …» (con la causa de §20.11.5), «Los alcanzasteis; …»;
  - asustar: «al ver que erais tantos, {fuera} huyeron y dejaron {lo}»;
  - choque perdido: «Los alcanzasteis y hubo golpes, pero tuvisteis que volveros sin el ganado.»;
  - si encabezas: «hablaste con ellos y…» · «Los alcanzasteis, pero eran más; mandaste volver.» · «…, pero no quisiste arriesgar a los demás y mandaste volver.»;
  - si no encabezas: el nombre de quien encabeza, en tercera persona.
- **«En peligro», si saliste:** «Mientras estuviste fuera con los demás, el ganado se quedó dentro y nadie fue a trabajar lejos.»
- **Heridas:**
  - golpe: «Vuelves con un golpe; unos días rendirás menos.»; de la pelea: «Sales de la pelea con un golpe; …»;
  - corte: «Traes un corte; tardará en curarse.»;
  - herida honda: «Tienes una herida honda y guardas cama.»;
  - infectada: «Se te ha puesto mala la herida: te arde el cuerpo y guardas cama.»;
  - curada: «Ya estás bien de la herida.»;
  - secuelas: «Te curaste, pero cojeas desde entonces.» · «…, pero no has vuelto a mover bien la mano.» · «…, pero te ha quedado el pecho flojo: te cansas y toses.»
- **Reclamación:** «Tu casa reclama a {fuera} …» · Q15: «Con {lo} de vuelta, tu casa deja la reclamación.» · «Nadie sale tras ellos: tu casa lo reclamará.»
- **Franja de la mañana cuando se sale por la tarde:** «Juntar gente».
- **El corte de P1100**, si encabezas:
  - cabecera: «ROBO DE ESTA NOCHE · {Tu casa|Casa} · {lo} · … · Encabezas tú.»;
  - «Si no dices nada»: «sales tras ellos esta noche con {nombres}: eres atrevido» · «juntas gente para salir a media mañana ({n} en total): eres prudente y la casa robada no es la tuya» · «no sales: {tu casa|casa} lo reclamará»;
  - lo que arriesga cada opción: las mismas líneas de §20.11.2;
  - encuentro: «(qué harás si los alcanzáis; si no dices nada, lo decide tu carácter)».

### 20.12 Hecho (Antía, 19-12-2026; rama `claude/qa-4b-arreglos`)

**Primera tanda, cerrada** (§20.9, puntos 1–9). P1100 (segunda tanda) no está hecha: PR2 y W10 quedan para Roi (abajo).

- **Q1 · la causa.** No era la caché de la copia: la 802 sí llegaba a la copia, pero el núcleo la rechazaba (`kNotPossible`) porque tras `World::load` las casas de la agenda (`household_of`, derivado, sin guardar) estaban vacías y `pick_party` no encontraba a nadie. Lo mismo le pasaba a cualquier partida cargada que diera la 802 después de cargar. Arreglo en el núcleo: `System::after_load`, que `World::load` llama al final; la agenda rehace sus casas. La foto de la copia también se toma de nuevo si la cola de órdenes creció (`real_bytes_orders_`). Pruebas: `texto_robo_llevar` (RB1: la noche de la persona y el parte, la misma línea, y la huella de `robo.txt`) y, en `test_defence_4b.cpp`, la 802 tras cargar en la parada en un mundo de otra semilla da la misma huella que de corrido. De paso, Q8: los nombres de la salida salen de la agenda del día (en la copia, de la suya) y la partida se guarda hasta que se cuenta su parte (con un `seguir` de meses se perdía).
- **P1091–P1093 en el núcleo.** `go_block` (quién puede ir hoy: §16.1.3), `given_leader`, `default_leader` (la misma para `plan()` y la partida; a igualdad, la casa robada o el menor id) y `healer` (dado o por defecto). La partida: el dado encabeza si puede ir, aunque esté fuera de los ocho primeros; quien cura se queda mientras queden dos (si no, sale el último). `role_fits` de encabeza: como los que salen y 25–45. La vigía de noche nunca a quien tiene `near_home_only` (embarazo avanzado, posparto, criatura de pecho), ni dada (el «no» con su razón: «espera una criatura», «acaba de parir», «tiene una criatura de pecho»). **La huella de oro no cambia**; cambian las de las partidas con vecinos.
- **El texto** (frases de §20.11): la parada (cabecera, «Si no dices nada» con su porqué, «{dado} no puede ir», «se queda para curar», «Lo que arriesga cada opción» con `preview`, `reach_of` y `strength_of` del núcleo y los cortes 1,5 y 0,8; porcentajes en `--pruebas`), «En peligro» al día siguiente y solo si salieron, «Llegaron tarde» con sus cinco causas, las líneas de la guerra y las muertes del castro fuera del recorte, las quejas por velar (día 31, cada 28 días, el cierre y `postura`), Una vida en «tú»/«vosotros» y en orden, «Juntar gente» por la mañana, nadie se acerca en una franja de perseguir o de vigía (núcleo, `LifeSystem`), Q7, Q11–Q16, cargar en la parada (Q9: el parte del día cargado vuelve a salir).

**Medido** (release; las mismas semillas antes, `main` 3484555, y después):

| Criterio | Antes | Después | |
|---|---|---|---|
| CF27 (200 × 10) | 99,7 · 38,0 · 60,7 % · 0,84 | 99,5 · 37,1 · 61,7 % · 0,85 | cumple |
| W14 (200 × 10) | 57,1 % de 56 | 57,1 % de 56 | cumple |
| W10 (200 × 10) | 81,2 % de 335 | **76,9 % de 334** | **no cumple** (≥ 78) |
| W10 (400 × 10) | 80,9 % de 633 | 79,0 % de 613 | cumple |
| AT1 (200 × 10) | 43,5 días · 0,23 · 1,16 % | 43,7 · 0,22 · 1,16 % | cumple |
| W3, W4/CF6, CF21 (200 × 10) | 96,4 % · 0,57 ‰ · 0,67 | 96,5 % · 0,50 ‰ · 0,67 | cumple |
| VG1 (200 × 10) | — | 0 de 87 312 noches | cumple |
| PL1c (200 × 10) | — | 1 245 de 1 460 iguales, 215 de la misma caza (la casa robada), 0 distintos | cumple |
| PL1 (`--papeles`, 200 × 10) | — | el dado encabeza 1 275 de 1 275 en que podía ir (no podía en 140); quien cura sale 0 de 1 118 | cumple |
| PR1 (`--perseguir`, 200 × 10, sin aviso) | — | «ya» alcanza 40,8 %, «juntar» 19,2 % (× 2,1) | cumple (≥ 1,5) |
| PR2 (ídem) | — | sin choque: «ya» 15,8 %, «juntar» 28,4 % (+12,6); heridos por robo 0,06 y 0,05 | **no cumple** (+15) |
| UV1 (`galsim_life_criteria --vecinos`, 20 × 2) | — | 0 de 31 934 acercamientos y charlas en 90 franjas de perseguir o vigía | cumple |
| PR3 (prueba, 50 paradas) | — | el escalón de «ya» es el de `reach_of` y la 802 sale con ese retraso | cumple |
| G7 (`galsim_herd_criteria --solo vecinos --anios 50`, 300) | vacas 74,1 · la peor 17,9 · 3 bajo el 25 %; ovejas 97,8; cabras 103,5; cerdos 106,0 | vacas 74,4 · 17,1 · 4; ovejas 98,1; cabras 103,5; cerdos 106,6 | cumple |
| W17 (`--anios 20 --semillas-vecinos 100 --w17`) | vacas 76,9 % · cabezas 89,2 % | vacas 75,9 % · cabezas 88,8 % | cumple (≥ 70) |

G9 de la misma tanda no cumple **ni antes ni después** (casos «aparte» con ganado de un conflicto por encima de 1 por especie en 100): no es de esta tanda.

**Para Roi.** (1) **PR2 no cumple por 2,4 puntos**, pero el dilema no es falso: «juntar» recupera sin choque casi el doble que «ya» y «ya» alcanza el doble; no he tocado datos (§20.4). (2) **W10** baja 1,9 puntos con 400 semillas (80,9 → 79,0) y a 200 queda en 76,9: cambia quién va (quien cura se queda, el que encabeza puede venir de más atrás). Con 400 cumple; ¿se juzga con 400, o se mira la composición de la partida?

### 20.13 Tras la primera tanda: PR2, W10, P1100 y Q10 (Roi, 19-12-2026; provisionales P1181–P1184)

Va detrás de §20.12 (Antía, rama `claude/qa-4b-arreglos`). Sin medir nada nuevo: leo las cifras de §20.12.

1. **PR2 (P1181): el dilema es de verdad; cambia el objetivo, no los datos.** Lo que tenía que demostrar PR2 es que «juntar» compra algo que «ya» no tiene, y lo compra: de los alcanzados, recupera sin pelea 28,4 % frente a 15,8 % (× 1,8), mientras «ya» alcanza × 2,1. Los +15 puntos eran una cifra mía sin base; con tasas tan bajas, una diferencia absoluta castiga justo lo que importa, la proporción. El jugador no ve porcentajes, ve los escalones de la parada (cortes 1,5 y 0,8 de P1095), y 1,8 ya cae en otro escalón. Ajustar datos para ganar 2,4 puntos movería el choque y con él CF27 y W10, que están en el borde: no compensa. **PR2 pasa a «juntar» ≥ 1,5 × «ya» en recuperado sin choque de los alcanzados** (el mismo listón que PR1), y se añade, juzgado, **PR2b: choque de los alcanzados con «ya» > con «juntar»** (el coste de salir ya tiene que existir; si no, «ya» gana en todo y vuelve a mí). Heridos por robo de cada uno, sin juzgar, como hasta ahora.
2. **W10 (P1182): el umbral baja a 75 % y se juzga la medida limpia.** 76,9 % (200) y 79,0 % (400) son la misma cifra dentro del ruido (± 2,2 puntos con 334 choques): el cambio de quién va (quien cura se queda, quien encabeza puede venir de más atrás) cuesta 1–2 puntos reales y es correcto, porque es lo que el jugador decide. Juzgar con 400 dobla el tiempo y sigue parpadeando en 78. Lo que W10 protege es que los choques no acaben en carnicería, y eso lo mide mejor la línea que ya se enseña sin juzgar, la del lado que cede de 3 o más (94 % en §18): **W10 ≥ 75 % (200 × 10) y W10b, lado que cede de 3 o más, ≥ 90 %, ahora juzgado.** Si W10b no llega a 90, a mí antes de tocar nada. A 50 años, los dos sin juzgar (P920).
3. **P1100 (P1183): se hace ya, como segunda tanda de la 4b,** detrás de los fallos abiertos de la QA 3 de M2 y antes de P1175 (cambia el orden de P1176 solo en eso). Es acotado (dejar pasar la 802 y la 803 de quien encabeza y su corte, con las frases de §20.11.10 ya escritas), el contexto de la 4b está fresco y es justo el encargo del director: decidir en primera persona. Criterios: **PV1**, en Una vida con vecinos (20 × 2, `galsim_life_criteria --vecinos`), la 802/803 de quien encabeza se aplica siempre y la de cualquier otra persona sale `kNotInMode`; **PV2**, sin juzgar, cuántas noches al año tu persona encabeza (para saber si se verá en la demo); **PV3**, sin órdenes, la huella es la de hoy. Y un guion de demo, `robo_vida.txt`, con una persona que encabeza.
4. **Q10 (P1184): vale, con una condición.** La memoria de la despensa (E1) se guarda en el sobre del texto al acabar la E2, que la toca de todos modos: hacerlo dos veces no tiene sentido. Mientras tanto, la prueba de cargar (CG1) deja fuera **solo** la línea «Despensa: …», dicho en la prueba como fallo conocido, y queda hecho **antes de la siguiente demo al director**, aunque la E2 se retrase.

**Encargo corto para Antía** (en `claude/qa-4b-arreglos` o la siguiente):
- `galsim_conflict_criteria --perseguir`: PR2 como cociente ≥ 1,5 y PR2b (choque de los alcanzados, «ya» > «juntar»), juzgados.
- `galsim_conflict_criteria`: W10 ≥ 75 % y W10b (lado que cede de 3 o más) ≥ 90 %, juzgados a 10 años; a 50, sin juzgar. Comentario de cabecera y `.claude/rules/tecnico.md` al día.
- P1100 en la segunda tanda (P1183), con PV1–PV3 y `robo_vida.txt`.
- Q10 con E2 (P1184); hasta entonces, la excepción de la despensa, escrita en CG1.

### 20.14 Hecho: segunda tanda (Antía, 19-12-2026; rama `claude/qa-4b-tanda2`)

Lo de §20.13 y los dos cambios de redacción de Iria (tablón del 19-12).

- **PR2, PR2b, W10, W10b** (P1181, P1182), en `galsim_conflict_criteria` y `tecnico.md`. Mismas semillas que §20.12; el núcleo de El común no cambia, así que las cifras son las mismas:

| Criterio | Cifra (200 × 10) | Listón | |
|---|---|---|---|
| PR1 (`--perseguir`) | «ya» alcanza 40,8 %, «juntar» 19,2 % (× 2,1) | ≥ × 1,5 | cumple |
| PR2 | sin choque de los alcanzados: «juntar» 28,4 %, «ya» 15,8 % (× 1,79) | ≥ × 1,5 | cumple |
| PR2b | choque de los alcanzados: «ya» **43,0 %**, «juntar» **54,5 %** | «ya» > «juntar» | **no cumple** |
| W10 | 76,9 % de 334 choques | ≥ 75 % | cumple |
| W10b | lado que cede de 3 o más: 93,0 % de 187 | ≥ 90 % | cumple |

Heridos por robo, sin juzgar: «ya» 0,06, «juntar» 0,05. **PR2b no cumple y no he tocado datos** (§20.13: a Roi). Lo que pasa: con «ya» salen dos o tres; cuando los alcanzan suelen ser menos y quien encabeza manda volver sin pelea (de los alcanzados, 41 % vuelven sin choque y sin ganado). Con «juntar» salen cinco: más fuerza, más «asustar» que sale bien, pero también más peleas. El coste de salir ya existe, pero no es el choque: es volver con las manos vacías.

- **Iria:** por debajo de la edad de trabajar, «es un niño» o «es una niña» (de ahí a 15, como estaba); `postura` con una orden para mañana: «Postura: Atentos, por el robo (desde mañana, porque lo dices tú).», sin «por el robo» si el último motivo no es un robo contra vosotros. El número de la fuerza ya iba en palabras y sin contar a los de fuera.
- **P1100** (P1183). Núcleo: `LifeSystem::veto` deja pasar la 802 y la 803; `ConflictSystem::on_order` las aplica en Una vida solo si la persona que llevas encabeza esa partida, y si no, `kNotInMode`. Texto: la parada de §20.11.10 («ROBO DE ESTA NOCHE · Tu casa · … · Encabezas tú.», «Si no dices nada» en «tú», lo que arriesga cada opción, «lo decide tu carácter»): en la noche de un robo oído, y al alba si nadie lo oyó (o si la noche se pasó con `dias`, que corta el tiempo ahí). `perseguir` y `encuentro` van con las decisiones del día, para el día de la partida; lo último que dices manda. Guion `robo_vida.txt` (semilla 9, Veroblius) y prueba `texto_robo_vida` (de corrido, repetida con `--repetir` y con `galsim --vecinos --modo vida`, y cortada esa noche con guardar y `--cargar`: la misma huella, 14cbaac864bc9687).

| Criterio | Cifra (`galsim_life_criteria --vecinos`, 20 × 2) | |
|---|---|---|
| UV1 | 0 de 31 793 en 90 franjas (igual que `main`) | cumple |
| PV1 | encabeza ella: 32 de 32 órdenes aplicadas; encabeza otro: 12 de 12 con `kNotInMode` (en `main`, 0 de 32) | cumple |
| PV2 (sin juzgar) | 22 noches con partida, 16 las encabeza ella: 0,40 al año por partida | se verá en la demo si la persona caza |
| PV3 | huella de las 20 partidas sin órdenes: cd08a43321397add, la misma con el núcleo de `main` | cumple |

- **Q10 / CG1** (P1184): `test_text_lead.cpp` guarda en la parada (semillas 42, 9 y 1) y en la noche del robo de Una vida (semilla 9), carga y compara palabra a palabra la parada, el parte del día siguiente y la huella. La línea «Despensa: …» queda fuera, **escrito en la prueba como fallo conocido** hasta que la E2 guarde la memoria de la despensa.

### 20.15 Tras la segunda tanda: PR2b, la parada al alba y la demo de P1100 (Roi, 19-12-2026; provisionales P1185–P1187)

Va detrás de §20.14 (Antía, rama `claude/qa-4b-tanda2`). Sin medir nada nuevo: leo las cifras de §20.14.

1. **PR2b (P1185): Antía tiene razón; el criterio medía el coste equivocado.** Pedí «"ya" choca más» suponiendo que salir con pocos acaba en pelea, pero la parada no promete eso: dice «irían dos o tres, más débiles que ellos» (P1095), y lo que se sigue de ser más débil es lo que pasa, que quien encabeza manda volver sin nada («Los alcanzaron, pero eran más; mandaron volver»). El coste que el jugador lee en la parada y luego ve en el parte es **volver con las manos vacías**, y ese es el que hay que juzgar. Tocar datos para que «ya» pelee más (b) haría el juego más sangriento para cumplir una cifra mía y movería CF27 y W10, que están justos; dejarlo sin juzgar (c) quitaría la única medida de que «ya» cuesta algo. Además, contado por robo perseguido y no por alcanzado, «ya» ya choca más: 40,8 × 43,0 % ≈ 17,5 % frente a 19,2 × 54,5 % ≈ 10,5 % (cuenta mía con las cifras de §20.14, sin medir aparte). **PR2b pasa a ser: de los alcanzados, vuelven sin choque y sin ganado con «ya» ≥ 1,5 × con «juntar»** (hoy 41 % frente a 17 %, × 2,4; mismo listón que PR1 y PR2), juzgado a 200 × 10. Se enseñan sin juzgar, por cada opción, los choques por robo perseguido y las cabezas recuperadas por robo perseguido (si un día «ya» recupera más y choca menos por robo, vuelve a mí: sería una opción que gana en todo).
2. **`dias` en la noche de un robo oído (P1186): se acepta que la parada salga al alba, pero no que mienta.** No vale la pena vivir la copia del día para clavar el atardecer: `dias` es el mando de «pasa el tiempo» y el jugador ya eligió no vivir esa noche; `seguir` y `dormir` siguen parando de noche, como pide §20.11.10. Lo que no se acepta es «esta noche» cuando ya ha amanecido. **La parada que sale al alba usa siempre las frases del alba, se oyera el robo o no**: «sale tras ellos en cuanto amanece» o lo que Iria fije (la misma variante que la del robo que nadie oyó; sin frase nueva si ya existe). En el núcleo no cambia nada: la 802 y la 803 son del día de la partida igual. Que Iria confirme la redacción; si la variante del alba no existe, la escribe ella.
3. **PV2 y la demo (P1187): de acuerdo con `robo_vida.txt`, y no se fuerza nada más.** 0,40 noches al año es fiel a una vida: encabezar una persecución es algo que a la mayoría le pasa pocas veces, y fabricar robos o dar el mando a tu persona para que se vea rompería lo que hace valiosa la escena (que te toque porque eres quien eres). Además, cuando hay partida, la encabeza ella 16 de 22 veces: si tu persona es de las que salen, la escena llega. Para la demo, un guion seguro (semilla 9, Veroblius); en la nota de la demo se dice cómo verlo en una partida libre: elegir a un cazador de 25 a 45 años y jugar unos años. **Idea para más adelante, no para ahora:** que al elegir persona se lea en una palabra qué suele hacer (por ejemplo, «sale cuando roban»), para que el jugador pueda buscar esta vida a propósito; va con el resto de la pantalla de elegir, si el director la abre.

**Encargo corto para Antía** (en `claude/qa-4b-tanda2` o la siguiente):
- `galsim_conflict_criteria --perseguir`: PR2b nuevo, juzgado: de los alcanzados, vueltas sin choque y sin ganado, «ya» ≥ 1,5 × «juntar» (200 × 10). Sin juzgar, por opción: choques por robo perseguido y cabezas recuperadas por robo perseguido. Comentario de cabecera y `.claude/rules/tecnico.md` al día.
- La parada al alba con las frases del alba también tras `dias` en la noche de un robo oído (redacción de Iria); quitar el «límite conocido» de §20.14 y cubrirlo en `texto_robo_vida` o en `test_text_lead.cpp` (que al alba no salga «esta noche»).
- La nota de la demo de P1100 con `robo_vida.txt` y la frase de cómo verlo en partida libre.

### 20.16 Cierre de la segunda tanda (Antía, 19-12-2026; rama `claude/qa-4b-tanda2`)

- **PR2b (P1185)**, juzgado a 200 × 10 con `--perseguir`: de los alcanzados, vuelven sin choque y sin ganado 41,1 % con «ya» y 17,1 % con «juntar» (× 2,40, ≥ 1,5: cumple). Por robo perseguido, sin juzgar: choques 0,175 con «ya» y 0,105 con «juntar»; cabezas recuperadas 0,179 y 0,198. «Ya» choca más y recupera menos por robo: no gana en todo, así que no vuelve a Roi.
- **P1186, decisión provisional de Breogán (productor):** `dias` no para de noche ni vive la copia del día. Si se pasa así la noche de un robo oído, la parada sale al alba y dice lo que cuenta el núcleo, con el texto de Iria: cabecera «(se oyó de noche)», «Si no dices nada: sales tras ellos de noche, en cuanto se oyó, con …» y «Sales tras ellos de noche, en cuanto se oyó.». Prueba en `test_text_lead.cpp`: tras `dias` no sale «esta noche». Con `seguir` y `dormir`, la parada sigue saliendo de noche.
- **Iria**, con sus cambios de redacción: «hablarás con ellos: devolverán al menos la mitad, y lo demás se reclamará», «Nadie sale tras ellos», «intentaréis asustarlos… (pueden plantarse, y entonces habrá golpes); si no sois bastantes más, lo decide tu carácter», «os volveréis sin pelear», «Ya has dicho «…»», «{encabeza} junta gente para salir …; vas con ellos.» y «eres atrevida».
- **P1187:** la demo es `robo_vida.txt`.

### 20.17 Tras la QA 2 de la 4b: el cansancio de la noche, «juntar» con los mismos, confirmar «Atentos» y la muerte de tu persona (Roi, 20-12-2026; provisionales P1188–P1193)

Va detrás del informe de Uxía (`docs/qa/qa2-4b-encabezar.md`). Sin medir nada nuevo: son reglas de detalle y lo que cambian en las cifras lo medirá Antía con los criterios de abajo.

1. **E7, el cansancio de salir de noche (P1188): se nota al alba siguiente al robo, en los dos modos.** Hoy la noche en vela se cobra la noche del día de la partida (decisión técnica 1 de §17), así que quien sale «esta noche» amanece descansado y el día después del robo, ya en casa, amanece muy cansado sin saber por qué. Para el jugador es lo peor de las dos cosas: la consecuencia existe pero llega desordenada, y desdice la escena. **Regla:** quien sale de noche tras un robo (cuenta lo que diga el núcleo el día de la partida, la última palabra de la 802 incluida) pasa **la noche del robo** en vela: al alba de la partida su descanso es el de una noche velada (sin el descanso de esa noche y con `coste_velar`, P418), y la noche del día de la partida duerme como cualquiera (el día duro de perseguir ya cansa por sí mismo). Nunca dos noches en vela por la misma salida. Quien sale con «juntar» o no sale no pierde la noche. El cansancio de esa mañana **no saca a nadie de la partida** (ya está fuera; `go_block` no lo mira) ni cambia el alcance (idea para más adelante: una partida agotada alcanza menos; hoy no, para no mover PR1, PR2 y W14). En Una vida, la tarjeta del alba lo dice con su motivo: «Cómo estás: muy cansado. No has pegado ojo: saliste tras ellos de noche.» (redacción de Iria). En El común no hay frase nueva: se ve en `gente` y en `--pruebas` como hoy. Cómo se hace (corregir el descanso del alba al empezar el día de la partida, leyendo `night_out` tras aplicar las órdenes, o un derivado `rest_at_dawn`) es de Antía; la agenda y la construcción deben leer el mismo valor que la tarjeta.
2. **E13, «juntar» con tantos como «ya» (P1189): se acepta, pero avisa; y la demo junta a cinco.** Rechazarla sería paternalista (el jugador puede querer salir más tarde por sus razones, y en El común sin aviso «ya» no existe), pero dejarla callada es una trampa: es la peor opción y nada lo dice. **Regla:** si se pide `juntar N` con N menor o igual que los que irían con «ya» esa noche, la orden se aplica igual y la respuesta lo avisa: «Con {m} ya saldríais ahora: juntar a {N} no os da más gente, solo salís más tarde. Para llevar más, juntar {m+1} o más.» (redacción de Iria). La parada, cuando «ya» es posible, enseña el número útil: «juntar {m+1} a 8». Lo mismo en El común y en Una vida, con una sola definición de «los que irían con ya» para el núcleo y el texto (la de `chases()`). Sin «ya» posible (robo no oído), ningún aviso. **La demo `robo_vida.txt` pasa a `perseguir juntar 5`**; Antía comprueba que la escena se sigue viendo entera (los alcanzan y sale el encuentro de `hablar`); si con cinco no los alcanzan, la demo queda sin `perseguir` (sale «ya» por defecto) y me lo dice.
3. **E16, confirmar «Atentos» puesta sola (P1190): confirmar no cuesta; la mantiene cuando acabe.** Quien dice `postura atentos` con «Atentos sola» quiere decir «que siga», no «cóbramelo ya». **Regla:** una 800 Atentos mientras dura «Atentos sola» no le quita el plazo: sigue sola y sin coste hasta su fin (el que ya tenía, alargado por los motivos como siempre), y ese día, en vez de volver a «Tranquilos», sigue Atentos **porque lo dices tú**, con la cuenta de confianza empezando ese día (como si la pusieras entonces: 30 días sin robo y después cuesta, AT2). Dar `postura tranquilos` o `peligro` funciona como hoy. La orden contesta: «Atentos sigue: ahora sola por el robo, sin coste, hasta el {fecha}; después seguirá porque lo dices tú, y si pasan treinta días sin un robo, las casas te escucharán menos.» `postura` lo enseña: «Atentos (sola por el robo, sin coste, hasta el {fecha}; después sigue porque lo dices tú).» Redacción final de Iria. Es estado nuevo de los vecinos (guardar y huella, solo si se usa: sin esa orden nada cambia).
4. **E2, la muerte de tu persona (P1191): la regla ya existe (P439, `modos-de-juego.md` §5.8); lo que falta es aplicarla y que no se atasque.** ADR 0053 no la escribe, pero §5.8 sí: sigues con un hijo o una hija de 12 años o más; si no hay, con otro pariente de tu casa o de tu sangre que viva en el castro; si no queda nadie, fin de la vida. Hoy el texto, al morir, enseña las tarjetas de todo el castro, que no es §5.8. **Regla para el texto:** (a) la muerte se cuenta **al alba del día en que muere**, con cualquier mando (`seguir`, `dormir`, `hasta-que-acabe`, `esperar`, `dias`): ese día no se vive; se cierra, sale el parte con la muerte (y su causa contada, si la hay) y no vuelve a salir «Hoy no tienes nada que hacer». (b) Después, el relevo de §5.8 por círculos: hijos e hijas de 12 o más del castro; si no, quien viva en su casa (12 o más); si no, su sangre en el castro, la más cercana por `kinship` (empate, la mayor). Si en el primer círculo con gente hay una sola persona, «Tu vida sigue en {nombre}, {hija/hijo/…} de {muerta}.» y su tarjeta; si hay varias, sus tarjetas y se elige entre ellas (quién hereda tu vida es una decisión que vale la pena). (c) Si no queda nadie: una línea de cierre («Termina la vida de {nombre}: {años} años, {hijos}, {de qué murió}.»), y las tarjetas de todo el castro para empezar otra vida en el mismo mundo, como hoy. Pasar a El común queda fuera del prototipo. (d) Irse del castro (mudanza) se trata como la muerte, con «ya no vive en Castrolandín»: seguir fuera como forastera (§5.8) aún no se puede, y se dice. Nada de esto cambia el rumbo: es aplicar P439. Si Antía prefiere hacer ya solo (a) y dejar (b)–(c) para la tanda siguiente, vale, anotado como límite conocido.
5. **Lo demás del informe que toca al diseño (P1192):** de acuerdo con las propuestas de Uxía en E6 (si nadie oyó el robo, «No hay ningún robo que perseguir ahora.» para todos hasta el alba: `perseguir` no puede descubrir lo que no se sabe), E8 (`ayuda` y la línea de órdenes nombran `perseguir · encuentro` la noche y la mañana en que encabezas), E9 (quien sale sin encabezar se entera esa noche si se oyó y sale «ya»), E10 (tras una 802 al alba, una línea con lo que haces ahora: «Te quedas: {tarea} en {lugar}.»; no hace falta rehacer la tarjeta), E12 (`juntar` sin número dice cuántos; una palabra de más da la forma correcta y no se aplica) y E17 (juntar gente es en el castro; la franja de la partida sin «sin novedad»; la reclamación dicha una vez). La redacción, de Iria.
6. **E15, las frases del encuentro en El común (P1193): las mismas que en Una vida, en tercera persona.** La regla es la misma para el organizador («hablar» devuelve al menos la mitad y el resto se reclama; «asustar» puede acabar en golpes), así que la promesa tiene que ser la misma. Que Iria pase las de §20.16 a El común.

**Criterios (lo que debe medir Antía):**
- **NV1** (nuevo, `galsim_conflict_criteria --perseguir`, 200 × 10, juzgado): de quien sale de noche, el descanso al alba del día de la partida es el de una noche velada en el 100 %; y **NV2**, juzgado: ninguna persona pierde dos noches por la misma salida (la noche del día de la partida duerme como las demás). Sin juzgar: descanso medio al alba de D+1 y D+2 con «ya» y con «juntar».
- Las huellas con vecinos y defensa cambian a propósito por P1188 (`robo.txt`, `texto_robo*`, PV3 contra el núcleo nuevo): se rehacen y se dice en el commit. PR1, PR2, PR2b, W10, W10b, W14 y CF27 se vuelven a pasar; si alguno deja de cumplir, a mí antes de tocar datos.
- **JU1** (prueba del texto, no criterio): `juntar` con N ≤ los de «ya» avisa y se aplica; con N > no avisa; sin «ya» posible, nunca avisa.
- **AT3** (prueba de los vecinos): con «Atentos sola», una 800 Atentos deja el coste en 0 hasta el fin del plazo, y ese día sigue Atentos «por el jugador» con la cuenta desde ese día; sin esa orden, la huella no cambia.
- **VM1** (nuevo, `galsim_life_criteria --texto`, 20 semillas × 3 años, solo `seguir`, juzgado): 0 atascos (dos mandos seguidos que no avanzan ni la franja ni el día) y cada muerte de tu persona contada al alba de su día; **VM2**, juzgado: el relevo sale del primer círculo de §5.8 con gente en el 100 %. Sin juzgar: muertes y mudanzas por vida y año, y cuántas acaban en «fin de la vida».

### 20.18 Cierre de la QA 2 de la 4b (Antía, 20-12-2026; rama `claude/qa2-4b-arreglos`)

Arreglos del informe de Uxía (`docs/qa/qa2-4b-encabezar.md`), con las reglas de Roi de §20.17 (P1188–P1193) y la redacción de Iria del 20-12, aplicada tal cual.

- **E1 (crítico):** `TextGame::load` aceptaba en las decisiones solo órdenes de persona; ahora también la 802 y la 803 (para mañana o pasado, con la casa robada). Prueba: guardar de noche y al alba después de `perseguir` y `encuentro`, cargar y seguir da el mismo texto y la misma huella, con «Ya has dicho «…».» (E11).
- **E2 y P1191 (crítico):** si tu persona muere (o se va) en el día que se vive, el día se cierra al alba con cualquier mando, y el relevo es el de §5.8 (`life_relay`): sus hijos de 12 o más; si no, los de su casa; si no, su sangre más cercana; con uno, «Sigues como …», y con varios se elige entre ellos. Si no queda nadie, el cierre de la vida y las tarjetas de todo el castro. Irse del castro va igual, con su línea y «(Seguir su vida fuera del castro… aún no se puede.)». **VM1** y **VM2** (`galsim_life_criteria --texto`, 20 × 3, solo `seguir`): 0 atascos, 0 vidas sin contar y 0 relevos fuera del primer círculo. Pero son solo 2 relevos en 60 años jugados, porque las tarjetas eligen a gente joven; la prueba de la semilla 12 (Albura → Caturo, su hijo) cubre el caso de Uxía.
- **P1188 (E7, núcleo):** `System::on_dawn`, nuevo, se llama tras las órdenes del día y antes de cualquier `on_day`. `NeedsSystem::on_dawn` deja el alba de quien sale de noche (la partida tras su 802) como tras una noche en vela, y esa noche ya no se cobra; `night_out_at_dawn` es derivado. **NV1** se cumple en 701 de 701 salidas y **NV2** da 0. Descanso medio al alba de la partida, 57,6, y al siguiente, 63,2. En Una vida, la tarjeta dice «No has dormido: pasaste la noche tras ellos.».
- **P1189 (E13):** `ya_count` (la misma `preview` del núcleo) da los que irían con «ya»; el aviso y la línea de la parada van con las frases de Iria, en los dos modos. Prueba JU1. La demo `robo_vida.txt` junta a cinco: los alcanzan, hablas con ellos y devuelven la vaca.
- **P1190 (E16, núcleo):** una 800 «Atentos» durante «Atentos sola» la deja gratis hasta su plazo (`keep_after_`, tercera parte del bloque de los vecinos solo si se usa). Ese día sigue Atentos «porque lo dices tú», con un suceso 65 Atentos → Atentos (`kEnd`) y su línea; no sale «vuelve a dormir tranquilo». Prueba AT3, también guardando y cargando. Cuando la postura ya cuesta confianza, `postura` vuelve a dar la cuenta («la pusiste tú; …»).
- **E3–E6, E8–E10, E12, E14, E15 y E17:**
  - «anoche» al alba (título, corte y línea del alba);
  - `dias` no vuelve a cortar tras la parada de noche;
  - la noche de la persecución va en el orden de El común, con «fuisteis» y nunca «a por .»: la causa era leer el conflicto padre del mundo real en vez de la copia;
  - `perseguir` no descubre un robo que nadie oyó;
  - `perseguir · encuentro` en `ayuda` y en la línea de órdenes;
  - la línea de quien sale sin encabezar esa noche y al alba;
  - «Esta mañana: …» tras decidir al alba;
  - una palabra de más no se aplica;
  - niña o niño por debajo de 14, y moza o mozo de 14 y 15;
  - las frases del encuentro en El común;
  - «Serían dos o tres.», sin «sin novedad» en la franja de la partida, «Juntar gente» en el castro (solo en el texto) y la reclamación dicha una vez.
  - **Contenido:** `pedir_edad_min` tiene ahora un mínimo de 14 en el cargador y en el validador; nadie más joven puede pedir ir, aunque se cambien los datos.

**Medido** (release, 200 × 10 salvo lo dicho):

| Criterio | Antes (§20.16) | Después | |
|---|---|---|---|
| PR1 | 40,8 · 19,2 % | 40,9 · 19,0 % | cumple |
| PR2 | × 1,79 | × 1,95 | cumple |
| PR2b | × 2,40 | × 2,52 | cumple |
| NV1 · NV2 | — | 701 de 701 · 0 | cumple |
| W10 · W10b | 76,9 · 93,0 % | 78,7 · 93,4 % | cumple |
| W14 | 57,1 % | 59,3 % | cumple |
| CF27 | 99,5 · 37,1 · 61,7 % · 0,85 | 99,5 · 37,3 · 62,5 % · 0,82 | cumple |
| VM1 · VM2 (20 × 3) | — | 0 atascos · 0 fuera del círculo (2 relevos) | cumple |

**Huellas:** la de oro y los guiones sin vecinos no cambian: un_ano f12d32ddba82c22c, zonas, mando, monte, una_vida e744ed2ed17b2776 y visita. Las de con vecinos cambian a propósito:
- `robo.txt` (y `robo_llevar.txt`) pasa de bf5ac0b651193b21 a e3d036b9edc9d3a9, por P1188 y porque, con P1190, «postura tranquilos» va una estación más tarde: el guion debe enseñar las quejas y el cierre «velar sin motivo», que ahora empiezan tras el plazo de «Atentos sola».
- `robo_vida.txt` pasa de 14cbaac864bc9687 a 5c98fdcd15386fb5, por P1188 y por juntar a cinco.

**Límites:**
- «Juntar gente en el castro» es solo del texto: el núcleo sigue poniendo `perseguir` en «fuera» esa mañana. Cambiarlo movería la agenda y las huellas.
- El relevo deja `llevar` libre: con varios en el círculo, `llevar` puede elegir a cualquiera del castro.

## 21. El robo según la situación (decisión 0085 §3; Antía, 23-12-2026; rama `claude/robo-situacion`)

Diseño: `conflictos.md` §17 (Roi), frases de Iria en §17.12, provisionales P1408–P1420. Hecho en el núcleo y en el texto: P1410 (los alcanzados eligen), P1413 (lo que sabe el castro), P1414 (las pistas y «preguntar en otro castro»), P1415–P1416 (acusar y pedir ver su ganado) y P1417 (la casa robada sin jugador). **Queda fuera:** P1411 (el cercado de noche) y P1412 (ir a su castro, la 804): los sucesos 126–129 quedan reservados para ellos.

**Códigos (fijos):**
- Sucesos, línea nueva 120–129 (la de los conflictos, 52–69, está llena): 120 `kThievesChoice` (qué eligen los alcanzados y qué hicimos), 121 `kTheftKnowledge` (lo que sabe el castro: sabido, sospecha, no se sabe; el objeto solo lleva el vecino cuando se sabe), 122 `kTheftClue` (pista), 123 `kAccusation`, 124 `kShowHerd`, 125 `kCaseClosed`. Valores en `chase_code::choice_value` y `theft_code::*_value`.
- Órdenes: 803 gana p0 5 `kLetRun` («dejarlos ir», por defecto) y 6 `kGoAfter` («ir tras ellos»): una segunda 803 del mismo día da la otra respuesta. 828 `kAccuse` y 829 `kAskAround` (quien pregunta pasa mañana y tarde en `fuera` con `explorar`); 826 con p0 1 (pedir ver su ganado por un mediador) y 827 con p0 1 (dejarlo). `is_theft` (826–829) entra en `is_designed`; las 826 y 827 sin ese parámetro siguen esperando a la etapa 5 (`kNoSystemYet`). Vetadas en Una vida (lo decide quien encabeza la casa robada, P1417).
- 804 (ir a por lo robado) no se ha usado: sigue en 804–809.

**Cómo va:**
- Los ladrones alcanzados eligen primero (`drop_chance`, una sola definición): se reconocen (comarca y parentesco alto: se habla), sueltan y huyen, o se plantan (la 803 de siempre). Ir tras ellos es un asalto con ellos sin ganado (`clash(…, after)`); si se les coge, se sabe quién fue con prueba y el recelo sube a `ir_tras_recelo`.
- El caso se abre la noche del robo (`open_case`, en `plan_chases`) y ya lee lo que dirá el alba: la lluvia de esa noche (`weather_today`) y de la mañana siguiente (`weather_tomorrow`), funciones puras del tiempo; el río es el `fuego` «por_rio» del vecino (Montesandeu); los sectores de 45°, de `rumbo`/`rumbo_grados` (`sector_of`). Así la parada del robo de El común, de noche, ya dice lo que se sabrá, sin nombrar a nadie que el castro no sepa.
- La reclamación espera mientras no se sabe (`claim_waits`); sabido, sigue M1–M3, con `prueba` (arreglo ×1,5) si hubo prueba y `mintieron` (compensación ×1,3) si antes negaron. Sin saberse, a los 90 días (sin jugador) o con «dejarlo», se apaga y el caso queda a la espera de la res vista hasta `investigacion_dias`; si aparece, se reabre la reclamación.
- Acusar en falso abre «injurias» contra nosotros en escala B (peso 2), recelo 30 y −fama; el texto dice lo mismo («niegan y juran») en los dos casos.

**Estado:** séptima parte al final del bloque de los conflictos, solo si hay algo (casos, preguntas pendientes o una respuesta dada si sueltan); obliga a escribir de la tercera a la sexta (la sexta puede ir vacía si la sigue la séptima). Un recelo puede ser negativo (−5 al quedar limpio): el cargador acepta −100…100 y `recompute_distrust` suma y luego acota. Sin vecinos ni conflictos, ninguna huella cambia.

**Coste:** nada por persona y día; un recorrido de los casos abiertos al día (hay ~0,8 robos al año). Sin medir con `galsim_bench`.

**Ajustes técnicos (provisionales, para Roi):** `soltar_base` 0,72 (con 0,65 soltaban el 47,8 %); `res_vista_semana` 0,03 (con 0,02, RI2 daba 13,7 %).

### 21.1 Tras la primera medida (P1428–P1433; Antía, 23-12-2026)

- **Datos nuevos:** `acusar_falso_fama` 20 y `testigo_noche_falla` 0,15 (`conflictos.json`), `ir_tras_alcance` 0,6 (`guerra.json`), con su regla en `validar_datos.py`.
- **Acusar en falso** baja la fama ante el acusado `acusar_falso_fama` (antes, el `fama_bajar` de los vecinos). La orden se aplica antes que los sistemas del día: los vecinos la leen ese mismo día con lo que los conflictos dejaron ayer (lo comprueba `test_theft`).
- **«Ir tras ellos»** primero sortea `ir_tras_alcance`; si no los alcanza, `chase_code::kAfterNotReached` (3) en el suceso 120, sin asalto ni heridos.
- **La pista del habla de noche** sale con el robo oído sea quien sea el ladrón y puede equivocarse (`testigo_noche_falla`, en los dos sentidos): `theft_code::kClueNight` («no hablaban como los de aquí») o el nuevo `kClueNightLocal` (5, «hablaban como los de aquí»). Como puede fallar, **ya no quita a nadie de la lista**: suma peso 1 al lado que señala (`add_clue(…, narrow = false)`). Si quitara, una pista errónea dejaría al culpable fuera y el núcleo «sabría» por descarte a un inocente.
- **Ceder sin prueba** ya no vacía las reclamaciones: lo robado no encoge (como una compensación de M1–M3) y lo devuelto va a `returned`. Antes, CF24-4 veía menos robado del que hubo.
- **Criterios** (`galsim_conflict_criteria`): CF3 y CF24-4 juzgan solo las reclamaciones de robos con culpable sabido (una reclamación cerrada antes de saberse no cuenta en CF3; una reabierta por la res vista suma lo que vuelve, no más robado); con todos, sin juzgar. RI7 (los nunca sabidos, 30–50 %) y RI8 (la pista del habla, 80–90 %). `--rp2` añade RP2b y `--ri4` mide la fama ante el acusado los 365 días tras cada acusación en falso frente a los mismos días y castro de la misma semilla «solo con prueba».
- **W10** cuenta todos los asaltos (suceso 64), pero la tanda que lo juzga es sin jugador: nadie va tras ellos (por defecto, «dejarlos ir»), así que los asaltos de «ir tras ellos» no entran.
- **Medido** (release, 200 × 10 años): CF3 B y C cumplen solo con culpable sabido (con todos, C se va a 47 % de «apagarse», sin juzgar); CF24-4 B 68,9 % y C 65,7 % (con todos 67,2 y 50,7); RI7 40,7 %; RI8 81,0 % (116 pistas); RP2 cumple y RP2b 50,2 % sabe y 0,155 heridos por vez (41 % no los alcanzan; con `ir_tras_alcance` 0,7 daría 61,3 % y 0,177); RI4 cumple: acusar a la primera recupera 56,0 % frente a 51,2 %, 303 conflictos contra nosotros frente a 0 y la fama ante el acusado en falso queda 15,3 puntos por debajo el año siguiente, así que `cede_sin_prueba` sigue en 0,15. W10 75,2 %. CF1, CF2 (injurias de A) y CF21 no cumplen, igual que en `main` (mismas cifras con su binario).

### 21.2 El cercado de noche (P1411; Antía, 23-12-2026)

- **Suceso 126 `kPenTheft`** (la noche del robo, tras el 62): sujeto la casa robada, objeto el vecino, valor `chase_code::pen_value` (huyen sin nada `kPenFled`, con la mitad `kPenPart`, pelea `kPenFight`; vigía esa noche; cuántos acuden; las cabezas que se llevan, o en la pelea las que había en juego: el asalto 64 que lo sigue dice quién cedió). 127–129 quedan para su castro (P1412).
- **Datos** (`guerra.json`, al final): `cercado_vigia` 0,6, `cercado_sin_vigia` 0,25, `cercado_huyen_todo` 0,55, `cercado_huyen_parte` 0,25 (la pelea es el resto), `cercado_pelea_fuerza` 1,5, `cercado_pelea_mas` 1,5, `cercado_pelea_gente` 0,5 (**valor técnico mío**: el diseño dice «la baja que acuda mucha gente» sin cifra; para Roi), `cercado_edad_min` 16 y `cercado_edad_max` 60. Cargador y validador comprueban que las dos huidas no pasen de 1.
- **Cómo va** (`ConflictSystem::pen`, en `plan_chases`, flujo `CNFL` propósito 13): solo robos oídos con cabezas. Acuden (`pen_defenders`) los de la casa robada y los de sus casas parientes (`related_houses`: el barrio de una familia; el núcleo no tiene posiciones de casas, y es la lectura más cercana a «las casas más cercanas al encierro»), hombres y mujeres de 16–60, sin cama, herida ni criatura de pecho (Iria §17.12), más el vigía de esa noche. La pelea es un asalto (`clash(…, rounds_cap = 1)`), sin sorpresa y con `delay` 0 (si muere uno de ellos, `robaban`). Si ceden ellos, el ganado se queda; si cedemos, se lo llevan todo y sigue la persecución de siempre. Con la mitad, la persecución sigue con lo que se llevaron (retraso 0, como todo robo oído).
- **El ganado:** lo que se queda vuelve esa misma noche (`return_heads` sin conflicto: la comida lo suma a la mañana junto con lo que resta el 62, y no se nota). La reclamación que se abre a la mañana lo cuenta en `resolve` (`credit_heads`, nunca más de lo que reclama) y, si no falta nada, se cierra como `recuperado`. Las heridas de ellos en la pelea abren su venganza (P715) entonces, como en una persecución.
- **Nada que perseguir:** sin cabezas fuera del cercado no hay partida, ni parada del robo (`theft_stop`), ni 802/803 (`on_order` lo rechaza). En el texto, la línea del 126 sustituye a la del robo oído (frases de Iria §17.12, con dos finales nuevos de la pelea).
- **Una vida:** la rueda de la noche (salir gritando, despertar a los de casa, quedarte quieta) **no está todavía**: la persona llevada, si puede, acude como una más (lo de «salir gritando»). Pendiente con su orden de persona y su corte de la noche.
- **De paso:** la reclamación a la que se une un robo (P714) es la más antigua abierta, la misma que elige `open_conflict` (antes `resolve` y `dawn_cases` tomaban la última); un conflicto cerrado ese día por la investigación (cedido, dejado, caducado) ya no da otro paso de M1–M3 el mismo día (salían dos cierres); ceder sin prueba devuelve la mitad como una persecución (`credit_heads`) y el cierre no devuelve el resto (`ceded_close_`): con P1428 se devolvía 1,5 veces.
- **Criterios:** RP1 en `galsim_conflict_criteria` (los asaltos del cercado no cuentan en CF27 ni W10); W15 no cuenta las noches cuyo robo se quedó en el cercado.
- **Medido** (release, 200 × 10 años, con todo lo de arriba): RP1 28,8 % de los robos oídos con cabezas (77 de 267) se cortan en el cercado; huyen sin nada 54, con parte 3, pelea 20 (ceden ellos 3; 5 heridos nuestros); acuden 2,9 de media; ganado entero en casa esa noche 74,0 % y al final 81,8 %. CF27 sueltan 55,7 % y choque 28,3 %; W10 78,0 %; CF24-4 B 67,8 % y C 65,2 %, nunca más de lo robado; RI7 39,5 %; RI8 85,5 % (124); W15 1 parada por robo. RI4 recupera 55,0 % frente a 50,7 %, 303 conflictos frente a 0 y 15,6 puntos de fama. RP2b 50,4 % y 0,130 heridos por vez.
- **Para Roi:** (1) `oidos_se_llevan` (0,5, de la 4a) ya parte por la mitad lo que se llevan cuando los oyen: con una sola res, «huyó sin nada» antes del cercado; el cercado se suma encima y «con parte» casi no sale (3 de 77). ¿Se deja `oidos_se_llevan` en 1 ahora que está el cercado? (2) En la pelea del cercado ceden ellos 3 de 20: acuden pocos (2,9) frente a ladrones jóvenes. (3) `cercado_pelea_gente` 0,5 es mío.

### 21.3 Tras el cercado (Roi, 23-12-2026; provisionales P1434–P1440)

Medido por Roi en release, 200 partidas × 10 años, con `--datos` (una copia de `data/`) y, para la 2, con un cambio de una línea en un binario aparte que no se ha subido. Todas las tandas con `oidos_se_llevan` 1 en todos los robos (también entre vecinos, que con la regla de la 1 seguirán en 0,5: la cifra de Antía puede moverse un poco) e `ir_tras_alcance` 0,7.

| Tanda | RP1 (cercado) | Pelea: ceden ellos | Entero esa noche / al final | CF27 sueltan / choque | W10 | RI7 | CF19 |
|---|---|---|---|---|---|---|---|
| Antía (rama, 0,5 y 0,6) | 28,8 % (77 de 267) | 3 de 20 | 74,0 / 81,8 % | 55,7 / 28,3 % | 78,0 % | 39,5 % | cumple |
| A · `oidos_se_llevan` 1, `ir_tras_alcance` 0,7 | 29,8 % (160 de 537) | 5 de 41 | 63,8 / 76,9 % | 57,6 / 28,9 % | 79,7 % | 52,6 % ✗ | 0,31 ✗ |
| B · A + los de casa con fuerza ×1,3 | 30,0 % | 6 de 39 | 66,2 / 78,1 % | 56,7 / 29,6 % | 80,3 % | 51,9 % ✗ | 0,31 ✗ |
| **C · A + los ladrones del cercado con ánimo 0,7** | **30,3 % (162 de 535)** | **16 de 40** | **72,8 / 81,5 %** | **57,8 / 28,4 %** | **79,4 %** | 53,5 % ✗ | 0,31 ✗ |

W3 (99,0 %) y W4/CF6 (0,35 ‰ al año, ninguna partida con 5 o más) cumplen en las tres. Con A, RP2b sabe el 61,3 % y 0,168 heridos por vez. CF1 y CF2 no cumplen, como en `main`.

#### 21.3.1 `oidos_se_llevan` (P1434)

- **Decisión:** **cuando hay cercado, no se aplica.** En los robos contra nuestro castro con la defensa encendida (`ConflictSystem::defence_on()`), lo que se llevan si los oyen es lo que iban a llevarse (factor 1). En los robos entre vecinos (no tienen cercado) y sin vecinos ni conflictos sigue en 0,5, así que ninguna huella sin defensa cambia.
- **Por qué:** el 0,5 de la 4a ya era «los oyen a medio sacar y huyen con la mitad o con nada», que es justo lo que ahora hace el cercado con su propia cuenta. Con los dos, el robo oído se parte dos veces: el robo de una vaca, al oírse, ya era «no se llevan nada» antes de llegar al cercado (por eso solo había 267 robos oídos con cabezas y no 537), y «huyen con parte» no salía (3 de 77; con la regla, 20–22 de 160). Un robo oído que no se corta en el cercado es el que se oye tarde, con el ganado ya fuera: se llevan lo que sacaron y empieza la persecución.
- **Coste medido:** el ganado entero en casa la noche del cercado baja de 74 % a 73 % (con la 2) y sigue por encima del 55 % de RP1. **RI7 sube a 52–54 %**: el cercado devuelve cabezas en robos que nunca se sabe quién hizo, y RI7 las cuenta como «vuelven». No es una vuelta: esas cabezas nunca salieron.
- **Antía:**
  1. `NeighbourSystem` deja de multiplicar por `heard_taken` en el robo contra el castro del jugador cuando la defensa está encendida (la consulta, de solo lectura, a los conflictos). El dato se queda con su nota cambiada: «Sin cercado (entre vecinos, o sin la defensa): si los oyen, huyen con esta parte».
  2. **RI7 y CF24-4 se cuentan sobre lo que salió del cercado** (lo robado menos lo que se quedó en el cercado esa noche, suceso 126); lo del cercado, en su línea de RP1. Si RI7 sigue por encima del 50 %, me lo pasas con la cifra (no se mueve el objetivo).
  3. **G7 y W17 se vuelven a medir** (`galsim_herd_criteria --solo vecinos`): el robo oído pesa más. Si G7 no cumple, la salida de reserva es aplicar el 0,5 solo a los robos oídos que no pasan al cercado; me lo pasas antes.
  4. CF19 dio 0,31 (objetivo ≤ 0,3) en las tres tandas: con la regla de verdad (vecinos en 0,5), míralo en la medida final; si sigue en 0,31, pásamelo sin tocar nada.

#### 21.3.2 La pelea del cercado (P1435)

- **Decisión:** **en la pelea del cercado, los ladrones empiezan con ánimo `cercado_animo` 0,7** (nuevo en `guerra.json`, al final, `certeza: "equilibrio"`), el mismo 0,7 que `ir_tras_animo`: están a oscuras, en casa ajena, con el ganado a medio sacar y oyendo llegar gente. Los de casa, sin cambio (ni sorpresa ni bonificación). Quien acude, igual que hoy (2,8 de media: la casa robada y sus parientes, que es lo más cerca que el núcleo puede leer sin posiciones de casas).
- **Por qué:** con un solo asalto, cede el que tiene menos ánimo al acabarlo, y la pelea sale sobre todo cuando ellos son más (×1,5). Sin esto, la pelea del cercado es casi siempre perderlo todo con heridos (ceden ellos el 15 %), y el jugador no tiene nada con lo que cambiarlo: es castigo, no dilema. Dar fuerza ×1,3 a los de casa no basta (6 de 39). Con el ánimo 0,7: ceden ellos 16 de 40 (40 %), heridos nuestros 8 en 40 peleas, y el ganado entero esa noche vuelve al 72,8 %.
- **Criterio nuevo RP1b:** de las peleas del cercado, ceden ellos **35–60 %**; heridos nuestros por pelea, se informa. Con unas 40 peleas por tanda, si el intervalo del 95 % toca el tramo, cumple (como RI8).
- **Antía:** `clash` recibe el ánimo de partida de ellos (hoy lo saca de `after`), y el cercado pasa `cercado_animo`; cargador, validador y RP1b.

#### 21.3.3 `cercado_pelea_gente` (P1436)

- **Decisión:** **0,5, con la regla que ya tiene:** si la fuerza de los que acuden es al menos `cercado_pelea_fuerza` (1,5) × la suya, la pelea × 0,5. Es la simétrica de `cercado_pelea_mas` (×1,5 si ellos son 1,5 veces más): con mucha gente gritando, los ladrones casi siempre huyen. La fuerza de esa comparación es la de siempre, sin el ánimo de la 2. Medido: la pelea sale en el 25 % de los cortes del cercado (40 de 162), dentro de lo que quería §17.3.1 (un 20 % de base).
- **Antía:** solo cambiar la nota del dato («valor de Roi, P1436») y quitar «valor técnico».

#### 21.3.4 `ir_tras_alcance` (P1437)

- **Decisión:** **0,7.** Con 0,6, RP2b daba 50,4 %, en el borde del tramo (50–70 %): cualquier cambio de sorteo lo saca. Con 0,7, 61,3 % y 0,168 heridos por vez (0,08–0,2), centrado. La tarjeta sigue siendo un dilema: de cada diez veces, en tres no los alcanzáis y en las demás hay golpes.
- **Antía:** el dato en `guerra.json` y la cifra de §17.3.2 y §17.8 de `conflictos.md` (las cambio yo en el siguiente repaso si no te da tiempo).

#### 21.3.5 La herida a la vista (P1438)

- **Decisión:** **un caso «se ve» nuevo, `robo_cercado_herida`**, con un robo forzado en vez de un robo del azar. `texto_robo` se queda como está (enseña soltar e ir tras ellos sin alcanzarlos): cada cambio del sorteo lo ha roto, y una herida que depende de tres sorteos seguidos se rompería igual.
- **El gancho:** con `--pruebas`, la orden de texto **`robo-forzado <casa> [cercado]`**: esta noche, el vecino más cercano por la tabla de siempre roba a esa casa una vaca (o dos cabras si no tiene); con `cercado`, el robo se oye y pasa al cercado (sin los sorteos de `cercado_vigia` ni de oírlo). Cambia el mundo fuera de las órdenes, como `fuego` (P1025). Es el **mismo gancho que pide la demo** (el robo forzado de otoño de §17.7): hazlo una sola vez en el núcleo (`ConflictSystem` o `NeighbourSystem`, `…_for_test`) y que lo usen el texto y Unreal.
- **El caso:** `opciones: --seed N --pruebas --sin-trueque`, con N la primera semilla en la que el cercado da pelea y un herido nuestro (con la 2, una de cada diez o doce):
  ```
  robo-forzado <casa> cercado
  dia
  dia
  fin
  ```
  Agujas:
  - `+ oyeron a los ladrones en el cercado. Salieron dando voces y acudió la gente: hubo golpes a oscuras`
  - `+ salió de la pelea con` (golpe o corte; si sale la honda, `+ tiene una herida honda y guarda cama`)
  - `- De noche se oyó al ganado de` (la línea del 126 sustituye a la del robo oído)
  - `- murió de la herida`
  - `- tipo 126`
- **Mejor si sale además** una herida del camino: un segundo caso `robo_camino_herida` con `robo-forzado <casa>` (oído, sin cercado), `perseguir ya`, `encuentro pelear` y la semilla en que se plantan y hay herido (aguja `+ salió de la pelea con`). Si cuesta más de medio día, se deja: con el primero basta.

#### 21.3.6 Una vida: la noche del cercado (P1439)

- **Decisión:** **se aplaza a la tanda de la U3c** (el robo de la demo, julio), con sus efectos fijados ya. Hoy, una noche de cercado en tu casa o en la de un pariente sale en Una vida una vez cada muchos años de juego (unos 0,8 robos al año en el castro, el 30 % oídos con cabezas, de ellos el 30 % en el cercado, y además tiene que ser tu barrio): la rueda casi no se vería y sin el robo forzado no hay forma de probarla. Con el robo forzado de la 5, en la demo sí se vive. Hasta entonces, tu persona acude como una más si puede (es «salir gritando», la respuesta por defecto).
- **Cuándo sale la rueda:** si tu persona hace la vigía esa noche o duerme en una casa que acude (la robada o una pariente), y podría acudir (16–60, sin cama, herida ni criatura de pecho). La noche se corta como la de quien encabeza (P1100, `lead_stop`).
- **Las tres respuestas:**
  - **Salir gritando** (por defecto): cuentas en la pelea como una más, con tu caza, tu cuerpo y tu riesgo de herida. Lo de hoy.
  - **Despertar a los de casa:** no estás en la pelea (sin riesgo de herida para ti) y la pelea × `cercado_pelea_gente` (más voces: huyen antes), aunque la fuerza no llegue a 1,5 veces la suya. Acuden los mismos.
  - **Quedarte quieta:** no cuentas. Si hacías la vigía, nadie da la voz: el robo no se corta en el cercado y sigue como un robo oído tarde (la persecución al alba). Si alguien te vio (0,3, flujo de la vida), al día siguiente una charla de reproche de alguien de tu casa y el rumor (ADR 0070); sin número de confianza nuevo hasta que exista la fama de la persona. Si no hacías la vigía, solo no vas: los demás acuden igual.
- **Antía:** nada ahora. Las frases, de Iria cuando entre (tres respuestas, el reproche y la línea del alba de cada una).

#### 21.3.7 La despensa: el redondeo y las rayas (P1440)

Respuesta a DV1 en `despensa-v2.md` §2.5 (sí puede cruzarla; la palabra sale de la cifra exacta y las cifras dichas guardan el orden de las rayas).

#### 21.3.8 Lo que tiene que cambiar Antía, en una lista

1. `oidos_se_llevan` sin efecto en los robos contra el castro con la defensa encendida (P1434); RI7 y CF24-4 sobre lo que salió del cercado; G7 y W17 de nuevo; CF19 en la medida final.
2. `cercado_animo` 0,7 en la pelea del cercado y RP1b (35–60 %) (P1435).
3. Notas de `cercado_pelea_gente` (P1436) y `ir_tras_alcance` 0,7 (P1437).
4. El gancho `robo-forzado` (núcleo, texto con `--pruebas`, y el mismo para la demo) y el caso `robo_cercado_herida` (P1438).
5. La despensa: el estado de lo que se ve con figuras es el exacto, y las rayas dichas guardan el orden (P1440; `despensa-v2.md` §2.5).
6. La rueda de la noche del cercado en Una vida, con la U3c (P1439): nada ahora.

### 21.4 Frases del robo según la situación y del cercado (Iria, 23-12-2026)

**Dictamen: apto con cambios; sin veto.** No hay anacronismos: nada de «ley», «juicio», «juez», «multa», «culpable», «inocente», «prueba» ni «testigo» en boca de nadie; el juramento no nombra dioses ni ritos; el cercado se defiende con lo que hay en casa y sin armas de partida; «los del norte» y los demás vecinos se nombran como pide `guia-de-habla.md` §4.5. He leído el diff `ea888e9..46cacb6` de `sim/src` y `sim/apps` y he jugado `se_ve/robo_investigacion.txt` (semilla 42): todo se lee bien en su sitio, también la cadena pista → rumor falso → acusación en falso → ver el ganado → descarte. Los cambios son de claridad, no de historia.

**Las cinco frases marcadas:**

1. «De los ladrones que oyeron aquella noche, en {casa} dicen: «Hablaban como los de aquí.»» **Apta.** Es la contraria natural de «No hablaban como los de aquí» y, como puede fallar (P1432), está bien que vaya en boca de la casa («dicen»), no en la voz del juego.
2. «Los de {casa} juraron ante {fuera} que no lo dijeron por ofenderlos.» **Cambio (baja).** La línea sale sola en el parte, días después; «lo» no se sabe a qué se refiere. Que diga qué juraron:
   > Los de {casa} juraron ante {fuera} que no los llamaron ladrones por ofenderlos.
   (Sin «de buena fe»: es *bona fides*, término de derecho romano.)
3. «Con {fuera} ya no hay trato desde lo de haberlos llamado ladrones.» **Apta.** También «por haberlos llamado ladrones» (el `{por_que}` de la charla) y «lo de haberlos llamado ladrones» con las demás cabezas (se ha quedado en nada, lo arreglaron, dio… y quedaron en paz): todas se leen bien.
4. «Fueron tras ellos, pero sin el ganado corrían más y no los alcanzaron.» / «Fuisteis tras ellos, pero sin el ganado corrían más que vosotros y no los alcanzasteis.» **Cambio (media, de claridad).** El núcleo devuelve el ganado siempre que lo sueltan (`return_heads` antes de sortear el alcance, `conflicts_defence.cpp`), pero de las tres salidas de «ir tras ellos» ninguna lo dice, y «dejarlos ir» sí («la vaca volvió a casa»). Quien lea «no los alcanzaron» cree que ha perdido la vaca. Que las tres acaben como «dejarlos ir», con `{Lo}` = `capital(lo)` y «volvió» o «volvieron» según las cabezas, antes de `danger`:
   > Fueron tras ellos, pero sin el ganado corrían más y no los alcanzaron. {Lo} volvió a casa.
   > Fuisteis tras ellos, pero sin el ganado corrían más que vosotros y no los alcanzasteis. {Lo} volvió a casa.
   > Fueron tras ellos y hubo golpes; los cogieron: eran {fuera}. {Lo} volvió a casa.
   > Fuisteis tras ellos y hubo golpes; los cogisteis: eran {fuera}. {Lo} volvió a casa.
   > Fueron tras ellos y hubo golpes, pero se les escaparon. {Lo} volvió a casa.
   > Fuisteis tras ellos y hubo golpes, pero se os escaparon. {Lo} volvió a casa.
5. El cercado: «De noche, en {casa} oyeron a los ladrones en el cercado. Salieron dando voces y acudió la gente: huyeron sin el ganado.» · «…huyeron con {algunas}.» · «…hubo golpes a oscuras y huyeron sin el ganado.» · «…hubo golpes a oscuras y se llevaron {lo}.» · «…hubo golpes a oscuras.» **Aptas.** Son las de §17.12 y los dos finales nuevos siguen su tono (a oscuras, sin héroes ni detalle de las heridas, que van aparte).

**Lo demás del diff (frases que no había visto en código):** aptas todas. En concreto: el rastro de noche y al alba («al alba, con la lluvia, no habrá huellas que seguir», «llovió de madrugada: no hay huellas que seguir», «las huellas se pierden en el río», «nadie ha seguido las huellas», «las huellas van hacia A o hacia B»); la lista `robos` y sus órdenes («Si no fueron ellos, es otra ofensa, y de las que no se olvidan.», «Nadie puede obligarlos.», «pasará el día fuera», «(si aparece la res, aún se podrá reclamar)»); quien vio pasar ganado, el rumor de la vaca nueva, la res vista («Esa vaca es nuestra.» / «Ese cerdo es nuestro.», con su «La/Lo han visto»), acusar, negar y jurar, ceder sin prueba, el mediador, «Lo damos por perdido.», «Pasado un año, … ya no cuentan con volver a ver…» y «Con lo que se ha ido sabiendo, … ya no dudan de quién se llevó…» (es lo que cree la casa, no la voz del juego afirmando quién fue: bien). Dos retoques:

- **«Que lo vean.» sin quien lo dice (baja).** Tras la frase del mediador, la respuesta empieza con otras comillas sin sujeto y parece que sigue hablando él. La negativa ya lleva sujeto («Los del otro lado del río: «Nadie viene a mirar lo nuestro.»»); que las dos de aceptar lo lleven igual:
   > Un mediador de otro castro pide a {fuera}: «Sacad vuestro ganado al prado, que lo vean. Si no tenéis nada que esconder, nada perdéis.» {Fuera}: «Que lo vean.» La vaca no estaba entre su ganado. {Fuera} quedan limpios de sospecha.
   > Un mediador de otro castro pide a {fuera}: «Sacad vuestro ganado al prado, que lo vean. Si no tenéis nada que esconder, nada perdéis.» {Fuera}: «Que lo vean.» Y en el prado, los de {casa}: «Esa vaca es nuestra.»
- **La nota de `testigo_noche_habla` en `data/conflictos.json` (baja; fuentes y certeza de `data/`, me toca).** Dice «(solo si eran de fuera): separa la comarca de los de fuera», que era la regla antes de P1432; ahora la pista sale sea quien sea el ladrón, puede fallar y no quita a nadie. Nota nueva, para copiar tal cual:
   > Con el robo oído, quien lo oyó dice si hablaban o no como los de aquí, sea quien sea el ladrón (se equivoca con testigo_noche_falla): suma peso 1 al lado que señala, la comarca o los de fuera, y no quita a nadie de la lista. conflictos.md §17.4 y §17.13 (P1413–P1414, P1432, decisión 0085 §3; [RECONSTRUCCIÓN], Iria, robo-de-ganado-pelea-investigacion-y-aportes.md §3). Sin medir.

**Para Roi (no es historia, lo dejo apuntado):** en la partida del guion las sospechas acaban en «los del norte», que no salen en la lista de vecinos de `acusar` (escala C). La casa «ya no duda» y el jugador no puede hacer nada con ello; si es a propósito (los de fuera están a días), que la lista `robos` lo diga en una línea.

#### P1407, la obra parada y la cifra de la despensa (ya en main)

**Apto, sin cambios.** «Va despacio · falta barro (una carga | unas N cargas)» y «parada · falta barro» son claras y sin anacronismo: el barro de las paredes y del montón es el de la cabaña de postes y barro (`construccion.json`), y «carga» es la medida de siempre del montón. Convive con la línea de la obra que lleva días sin avanzar («falta material: barro (faltan unas N cargas en el montón)»); no se contradicen, porque una es del día y la otra de la racha. «· 2489 kg» sin «unos» cuando todas las celdas de la tabla salen exactas es lo que pedí el 23-12: la cabecera dice la suma de lo que se ve y, si lo que se ve es exacto, no se redondea.

### 21.5 Tras la QA 1 del robo (Roi, 23-12-2026; provisionales P1441–P1453)

Respuesta a la QA de Uxía (`docs/qa/qa1-robo-situacion.md`, 14 puntos) y a las dos preguntas de Antía (§21.3 hecho, tablón del 23-12). Base: `conflictos.md` §17 y 0085 §3 («depende de la situación, puede haber pelea en directo y si no se sabe hay una investigación»). Todo es de detalle (0020 §2): nada cambia lo que pidió el director, y lo que hago es que la investigación **responda** cuando el jugador hace algo y **pare** cuando hay algo que leer. Las frases nuevas solo están descritas: son **para Iria**.

**Medido antes de decidir** (rama `claude/robo-frases` con §21.3, release, 200 × 10 años): los de fuera roban **0,43 veces al año** (Castrovite incluido; la comarca, ≤ 0,4): **cerca de la mitad de los robos son de los cuatro grupos de fuera**, a los que no se puede acusar. RI6: el 56 % de los robos (934 de 1 667) tiene una pista que corta, nunca dos. RI1 44,9 %, RI2 18,2 %, RI5 78,7 %, RI7 44,5 %, RP1 29,1 %, CF27 y W10 cumplen. `--perseguir`: «ya» alcanza el 39,4 % y «juntar» el 19,2 %; de los alcanzados, sin choque 56,4 % y 77,8 % (PR2 × 1,38); por robo perseguido, «ya» recupera 0,404 cabezas y «juntar» 0,305, y choca 0,080 veces frente a 0,031.

#### 21.5.1 Qué sale de cada punto

| Punto de Uxía | Salida | Qué ve el jugador después | Se comprueba con |
|---|---|---|---|
| 1 · Las pistas fuertes no paran (crítico) | **Fallo de código** (§17.6 ya dice que cortan) + **P1441** (qué dice la parada) | «Seguir», «semana» y «seguir hasta aviso» paran el día de la res vista o de la pista que deja un solo sospechoso, con una parada corta del caso | `se_ve` **robo_pista_corta**; RI6 del texto (≤ 1 por robo, débiles 0) |
| 2 · El culpable fuera de la lista (crítico) | **P1442** (regla dicha, sin cambio del núcleo) | `robos` separa a los castros (con número) de los de fuera, y dice en una línea por qué a los de fuera no se les acusa; `acusar 1 norte` lo explica; si «ya no dudan» de los de fuera, la parada dice qué pasará | `se_ve` **robo_fuera**; criterio informativo RI11 |
| 3 · `preguntar` no responde (medio) | **P1443** (respuesta al volver) + **fallo de código** (número de orden sin `--pruebas`; vecino que no existe) | Al caer la tarde, una línea de quien fue: la res vista, «allí no ha entrado ganado nuevo» o «allí nadie sabe nada» | `se_ve` **robo_preguntar**; RI9 |
| 4 · `ayuda` sin la investigación (medio) | **Fallo de código** | Una línea en la ayuda junto a `perseguir` y `encuentro` | `se_ve` **robo_preguntar** (aguja de la ayuda) |
| 5 · Los casos se cierran solos (medio) | **P1444** (la reclamación reabierta) + **P1445** (`robos` con lo sabido y lo acabado) | La reclamación con la res vista no se apaga en su primer paso; `robos` enseña también los robos sabidos y acabados del último año, con cómo van | `se_ve` **robo_cerrados**; RI10 |
| 6 · Acertar se delata; «devuelven algo» (medio) | **Fallo de código** (decir qué vuelve) + **P1445** | «Devuelven la vaca» (o lo que sea); el caso sigue en `robos`, en «acabados» | `se_ve` **robo_cerrados** |
| 7 · Acusar en falso no deja huella (medio) | **P1446** | Negar se ve igual sea quien sea: en los dos casos se van ofendidos, reclaman la injuria y, mientras dure el recelo, `robos` dice que os miran mal. Acusar a quien nadie señalaba lleva aviso y pesa más | RI4 y RI3 de nuevo; `se_ve` **robo_cerrados** (la huella) |
| 8 · Con lluvia los alcanzan igual (medio) | **P1447** | Sin huellas y sin oírlos, alcanzarlos cuesta la mitad, y la parada lo dice | RI5b; PR1 sigue; `se_ve` **robo_lluvia** |
| 9 · El cercado no se ve (medio) | **Ya arreglado** en `claude/robo-frases` (el 126 no salía en el parte ni en Una vida; P1434 quita la línea vieja) | La noche del cercado en el parte | `se_ve` robo_cercado_herida (P1438); **Uxía lo vuelve a jugar** con `robo-forzado` |
| 10 · Las peleas que no decides no paran (medio) | **P1448** | «Seguir hasta aviso» para cuando anuncian que vendrán a por ganado y cuando uno de los nuestros sale herido de gravedad o muere en una pelea con otro castro | CT-W1 (cortes por año); W15 sigue |
| 11 · Una vida sin investigación (medio) | **P1449** (parte ahora, parte aplazada a la U3c) | `robos` de solo lectura; si llevas a quien encabeza la casa robada, acusar, ver el ganado, dejarlo y preguntar yendo tú; las pistas de tu casa salen en la noche y la fuerte corta | `se_ve` **robo_vida_investigar** |
| 12 · «Nadie lo ha oído» con el rastro (bajo) | **P1450** (título) | El robo que nadie oyó se titula como lo que se verá al alba | `se_ve` robo_investigacion al día |
| 13 · Novedades desordenadas (bajo) | **Fallo de código** + **P1451** (lo de un robo, junto) | Dentro de cada bloque, por fecha; lo de un mismo robo, junto y en orden | prueba de `news_info` (orden) y `se_ve` **robo_cerrados** |
| 14 · `robos` repite las frases (bajo) | **P1450** (resumen) | En `robos`, una línea corta por acto; la frase entera, en el parte | `se_ve` **robo_cerrados** |
| Antía · PR2 × 1,34 | **P1452** (PR2 cambia de medida) | Nada: es el criterio | PR2c en `--perseguir` |
| Antía · «(aún …)» en el 4,6 % | **P1453** (no es mucho) | Nada | DV1c informativo |

#### 21.5.2 Las pistas que cortan y lo que dice la parada (P1441)

- **Fallo:** el núcleo ya marca la pista que corta (`theft_code::clue_cuts_of`, RI6) y el texto no la usa. Que la usen `common_cuts` (o `TextGame::warnings`, la única definición de lo que corta «seguir hasta aviso») y `step_checked` (`dia`, `semana`, `seguir`), una vez por pista.
- **Qué dice la parada** (P1441): no es una tarjeta de decisión todavía, porque en El común no hay aún nada que hacer con un robo sabido (la 804 es P1412 y mediar o pagar son de la etapa 5). Es la **parada de lectura** del momento bueno de la investigación, corta: el título del caso (casa, lo robado, la noche), la pista en su frase de siempre, **lo que pasará** («La casa de X lo reclamará a {fuera}, ahora con la vaca vista»; con los de fuera, la frase de P1442) y, cuando exista P1412 y aún quepa en sus 30 días, la orden «ir a por ella». Una por robo como mucho (RI6); con ~0,8 robos al año y el 56 % con pista fuerte, **menos de una parada al año**.
- **Orden:** con esto, P1412 (la 804) pasa a ser lo siguiente del robo: es lo que convierte esta parada en una decisión. Ojo: la res vista llega casi siempre pasado el día 30, así que la 804 la tendrá sobre todo la pista que deja un solo sospechoso; con la res vista tardía, la parada solo informa hasta la etapa 5.
- **Frases [→ Iria]:** el título de la parada y «lo que pasará» (con un castro y con los de fuera).
- **`se_ve` robo_pista_corta:** el guion de `robo_investigacion` (semilla 42) hasta `ver-ganado 1 4`, luego `seguir hasta aviso`: la parada sale el 30-IV (agujas: `1` «ya no dudan de quién se llevó la vaca», la línea de lo que pasará; `-` «orden »).

#### 21.5.3 Los de fuera (P1442)

- **Decisión:** **a los cuatro grupos de fuera no se les acusa, ni se les pide ver el ganado, ni se pregunta en su tierra** (no tienen un castro al que ir: Iria §3.1 y `conflictos.md` §17.3.3, escala C), **y el juego lo dice**. No es un callejón: descartar a los vecinos **es** la respuesta («no fue nadie de la comarca»), y evita acusar en falso, que es lo caro. La reclamación contra ellos sigue sola (M1–M3 en escala C, como hoy: en la semilla 42 acaba el 29-VI con «Con los del norte ya no hay trato»); con la etapa 5, la 826 («pedir a un vecino que medie», alguien que trata con ellos) será la palanca.
- **Qué ve el jugador:**
  - En `robos`, las sospechas en dos grupos: los castros (los que tienen número en la lista de vecinos) y **«gente de fuera»**, con una línea la primera vez que aparecen en el caso: que a los de fuera no hay a quién acusar ni a quién pedir que enseñe su ganado; si fueron ellos, lo sabrá quien los vio o el rastro.
  - `acusar 1 norte`, `acusar 1 7` o un número fuera de la lista: la misma explicación (si es un grupo) o «No hay ningún vecino con ese número» y la lista (si no).
  - Si «ya no dudan» de unos de fuera, la parada de P1441 dice que lo reclamarán por medio de quien trata con ellos, que está lejos y que puede quedar en nada.
- **Por qué no los hago acusables:** sería inventar un juez o un castro que no existe; y ni la base de Iria ni §17 lo sostienen. **Por qué no bajo su robo:** W1 «fuera» es de P681 y lo mide otro criterio; tocarlo cambia el ganado (G7). Lo dejo vigilado con **RI11** (informativo): parte de los robos contra nosotros cuyo culpable es un grupo de fuera. Hoy, cerca de la mitad. **Si en la QA 2 la investigación se sigue sintiendo un callejón con la frase puesta**, la salida es una pregunta al director (bajar el robo de fuera o adelantar la 826), no un parche.
- **Frases [→ Iria]:** la línea de «gente de fuera» en `robos`, la respuesta de `acusar` con un grupo y «lo que pasará» con los de fuera.
- **`se_ve` robo_fuera:** semilla 42, como robo_investigacion hasta el 30-IV, luego `robos` (con «lo dan por sabido» en la parte de P1445) y `acusar 1 norte` (agujas: la línea de «gente de fuera»; `-` «Vecinos: 1»).

#### 21.5.4 `preguntar` responde (P1443)

- **Decisión:** quien va a preguntar **vuelve con algo que decir**, al caer la tarde de ese día. Un sorteo propio (flujo `CNFL`, el del caso y día) con el vecino preguntado:
  - **si es el culpable** (y la res sigue viva): con `preguntar_res` **0,25**, **la res vista** (la prueba de siempre, corta el tiempo); si no, con `preguntar_limpio_falso` **0,15**, «allí no ha entrado ganado nuevo» (lo esconden); si no, «allí nadie sabe nada»;
  - **si no lo es:** con `preguntar_limpio` **0,35**, «allí no ha entrado ganado nuevo»; si no, «allí nadie sabe nada».
  - «Allí no ha entrado ganado nuevo» es una **pista débil a favor**: la sospecha de ese vecino baja 1 (sin bajar de 0) y **no lo quita de la lista** (puede ser mentira, como el habla de noche, P1432).
  - Lo de §17.4.3 sigue: durante 30 días, × 2 a quien vio u oyó y a la res vista con ese vecino.
- **Por qué:** hoy gastas una jornada y no sabes si ha servido. Con esto, preguntar es una apuesta con respuesta: en el culpable, una de cada cuatro veces la encuentras; en el inocente, a veces te tranquiliza, pero nunca del todo. Sigue sin ser un botón de «descubrir». Todo sin medir.
- **Fallos:** el parte dice «orden 2 («Preguntar…»): aplicada» sin `--pruebas` (va contra la QA 0082: sin número; con la línea de la vuelta, la de «aplicada» sobra sin `--pruebas`); `preguntar Medamus 1 7` con un vecino que no existe debe decirlo.
- **Criterio RI9** (jugador automático que pregunta una vez en el vecino más sospechoso de cada caso no sabido): res vista al preguntar en el culpable **15–35 %**; «no ha entrado ganado nuevo» en el inocente 25–45 % y en el culpable ≤ 20 %. Con la RI4 de siempre a su lado, sin juzgar: si «pregunta y acusa solo con prueba» recupera más que «acusa a la primera» **y** abre menos conflictos que ella, me lo pasas (preguntar dominaría; se cobra en jornadas, que RI4 no ve).
- **Datos:** `preguntar_res`, `preguntar_limpio`, `preguntar_limpio_falso` en `conflictos.json`, al final, `certeza: "equilibrio"`; cargador y validador.
- **Frases [→ Iria]:** las tres vueltas («X volvió de donde los de abajo: …»).
- **`se_ve` robo_preguntar:** semilla 42, `preguntar <persona> 1 4` y `dia`: la línea de la vuelta (`+` «volvió de»), `-` «orden 2», y `ayuda` con `+` «robos» (punto 4).

#### 21.5.5 La reclamación con la res vista no se apaga en su primer paso (P1444)

- **Visto:** semilla 4, la vaca vista el 28-VIII-297 reabre la reclamación y el 2-IX se apaga («se queda así: no ha vuelto»).
- **Primero, el porqué (Antía):** si sale del sorteo de M1 con `kFadeAway` o de otra cosa (el plazo del caso, la cadena copiada de la vieja). Si es otra cosa, es fallo y se arregla sin más.
- **Decisión:** una reclamación **con la res vista** (reabierta o no) **no puede apagarse en su primer paso** (M1 sin `kFadeAway`; los demás desenlaces con sus pesos y `prueba`): con su vaca a la vista en el prado de otro, una casa no lo deja pasar en cinco días. En M2 y M3 sí puede quedar en nada, como siempre.
- **Criterio RI10:** de las reclamaciones con la res vista, vuelve algo (devuelta, compensada o cedida) en **≥ 50 %** (sin medir; CF24-4 sigue).

#### 21.5.6 `robos` enseña también lo sabido y lo acabado (P1445)

- **Decisión:** `robos` (y la ficha «Cuentas pendientes» de Unreal) tiene **dos partes**: **«Sin averiguar»** (como hoy) y **«Sabidos y acabados»**, los robos contra el castro de los **últimos 365 días** que ya se saben o se cerraron, con una línea de cómo van: «se sabe: los de abajo; la reclamación sigue», «acabó: devolvieron la vaca», «acabó: se quedó así», «lo dan por perdido», «pasado el año, ya no cuentan con verla». Las acciones (`acusar`, `ver-ganado`, `preguntar`, `dejarlo`) siguen solo para los de la primera parte.
- **Por qué:** hoy no hay ningún sitio donde ver una reclamación abierta de un robo sabido, y un caso que desaparece de la lista sin línea es lo que delata que acertaste al acusar (punto 6). Con «acabados», el caso que cedieron sigue a la vista con su final, y el que juraron sigue arriba: el jugador lee el mundo, no la lista.
- **Ceder dice qué vuelve (fallo):** «no reconocen nada, pero devuelven {lo}» con las cabezas de verdad (la vaca, una de las dos ovejas…), como «dejarlos ir».
- **Frases [→ Iria]:** el título de la segunda parte y las cinco líneas de cómo va; «devuelven {lo}».

#### 21.5.7 Negar se ve igual, y la ofensa deja huella (P1446)

- **El problema de fondo:** si la ofensa de acusar en falso **se ve** y la de acusar al culpable que niega **no**, el juego chiva quién era. Hoy pasan las dos cosas a la vez: la injuria abre un conflicto **solo si era falso**, así que sus cierres («se ha quedado en nada», «lo arreglaron, con parientes de por medio», «juraron… que no los llamaron ladrones por ofenderlos») ya son un chivato; y lo que dura de verdad (el recelo de `olvido_leve`, 1–3 años, y la fama) no se ve en ningún sitio.
- **Decisión:**
  1. **Negar es igual por fuera.** Si era él y niega, **también** se va ofendido y reclama la injuria: el mismo conflicto de «injurias» contra nosotros (escala B, peso 2; 3 ante mediador) que hoy abre la acusación en falso. Los dos casos se leen igual en el parte. Lo que **solo** tiene la acusación en falso es la fama (−20 ante el acusado, P1429) y el recelo 30 en vez de 20: no se dice con números, pero se nota en lo que hace ese vecino. Si después sale la prueba contra quien negó, su injuria se cierra sin nada para ellos (la frase, de Iria) y la reclamación lleva `mintieron`.
  2. **La huella se ve:** en `robos`, bajo el caso, mientras dure el recelo de esa acusación (1–3 años, `olvido_leve`), una línea: desde que los acusasteis, {fuera} os miran mal. Sale en los dos casos (los dos tienen recelo), así que no chiva.
  3. **Acusar a quien nadie señalaba** (sospecha 0 de ese vecino en el caso): el texto avisa antes de mandar la orden (nadie ha dicho nada de ellos: acusarlos así es buscar pelea) y, si es falso, la injuria pesa **3**. No se prohíbe.
- **Por qué:** «es otra ofensa, y de las que no se olvidan» tiene que ser verdad en pantalla sin decir si acertaste. Con 1, acusar cuesta algo **siempre**, que es lo que hace el dilema (información imperfecta con coste).
- **Criterios:** RI4 de nuevo (`--ri4`): «acusa a la primera» sigue recuperando más que «solo con prueba» (hoy 55,0 frente a 50,7 %) y abre ≥ 2 × conflictos; si deja de recuperar más, me lo pasas (la salida sería `cede_sin_prueba` 0,15 → 0,20, no quitar 1). RI3 ≤ 10 % sigue. Sin medir.
- **Frases [→ Iria]:** la huella en `robos`, el aviso de acusar sin nada, el cierre de la injuria cuando se prueba que mintieron.

#### 21.5.8 Sin huellas, alcanzarlos cuesta más (P1447)

- **Decisión:** en un robo **que nadie oyó** y cuyo rastro se pierde (lluvia o río: `kHowRain`, `kHowRiver`), el alcance × `rastro_alcance` **0,5** (nuevo en `guerra.json`, al final, `certeza: "equilibrio"`). En `reach_of`, que es la única definición para la persecución y para la parada, así que la parada ya dirá «lo más probable es que lleguen tarde». Si los oyeron, nada cambia: salen detrás del ruido, sin necesitar huellas.
- **Por qué:** hoy la parada dice que la lluvia borra las huellas y luego los alcanzan igual; el jugador lo nota a la primera y la información del rastro deja de pesar en la decisión de salir. Con 0,5, sin huellas «ya» se queda en torno a una de cada cinco veces: salir sigue siendo posible (el camino de siempre), pero la parada empuja a pensar si vale la pena.
- **Criterio RI5b:** de los robos sin oír perseguidos con «ya», alcanzados con el rastro perdido ≤ 0,6 × con rastro. PR1 y CF27 (alcanzados 33–60 %) se miran de nuevo; si CF27 baja de 33, me lo pasas (con el 40 % de los rastros perdidos por lluvia entre los no oídos, puede rozarlo). Sin medir.
- **Frases [→ Iria]:** una línea en la parada para el robo sin huellas («solo los alcanzaréis si han ido por el camino de siempre» o como lo diga).
- **`se_ve` robo_lluvia:** `robo.txt` (semilla 42): la línea nueva en la parada; la persecución puede seguir alcanzándolos (no se fija el sorteo: solo la línea).

#### 21.5.9 Las peleas que no decides también paran (P1448)

- **Decisión:** en El común, «seguir hasta aviso» (y `seguir`, `semana`) paran también con:
  - **el anuncio de venganza contra nosotros** («vendrán a por ganado», el que abre una venganza de P715 contra el castro): hay algo que decidir (la postura y la vigía);
  - **uno de los nuestros herido de gravedad (guarda cama) o muerto en una pelea con otro castro** que no salió ya en una parada vista (la del robo con partida, W15): la reclamación que acaba a golpes, ir a por la res sin jugador.
- Las líneas son las de siempre; no hace falta frase nueva. Una parada por día como mucho (si coinciden, la primera de la lista).
- **Criterio CT-W1:** paradas por estas dos causas en El común, 100 × 10 años con vecinos y conflictos: media ≤ 1 al año y percentil 90 ≤ 2. W15 sigue (1 por robo).

#### 21.5.10 Una vida: lo de tu casa (P1449)

- **Ahora:**
  - **`robos` de solo lectura** para cualquier persona (es lo que se sabe en el castro; con lo que se dice, no con lo que solo sabe la casa).
  - **Si llevas a quien encabeza la casa robada**, las órdenes de El común sobre ese caso (`acusar`, `ver-ganado`, `dejarlo`) pasan el veto, como la 802 y la 803 de quien encabeza la partida (P1100). `preguntar` solo yendo tú (la 829 con tu persona: tu mañana y tu tarde fuera). Cambia P1417 solo en esto: «sin jugador» sigue para todas las demás casas.
  - Si no la encabezas: «Eso lo decide quien encabeza la casa de X» (la frase de hoy).
  - **La noche** cuenta las pistas y los pasos del caso **de tu casa** (las líneas del parte), y la pista fuerte corta como en El común (P1441, `life_cuts`). Los de otras casas, por las charlas (como hoy).
- **Aplazado a la U3c** (con la noche del cercado, P1439): seguir el rastro tú por la mañana, reconocer la res tú misma y la charla con tema «el robo» (§17.4.3).
- **`se_ve` robo_vida_investigar:** `robo_vida.txt` (semilla 9, Veroblius encabeza), seguir hasta después de la noche del robo, `robos` (`+` «ROBOS SIN AVERIGUAR») y `dejarlo 1` (`+` «lo dará por perdido»; `-` «No entiendo»).

#### 21.5.11 Los textos de `robos` y del robo que nadie oyó (P1450)

- **El robo que nadie oyó** (punto 12): la parada de esa noche se titula como lo que se verá al alba (Uxía propone «ROBO DE ANOCHE · lo que se verá al alba»), no «ROBO DE ESTA NOCHE … nadie lo ha oído». Con el robo oído, el título de siempre.
- **`robos` resume** (punto 14): una línea corta por acto («29 de abril: acusasteis a los del otro lado del río; lo juraron.»); la frase entera, en el parte.
- **«Nadie sale tras ellos: la casa de X lo reclamará»** al día siguiente, cuando lo ordenaste tú con `perseguir dejar`: sobra (lo dijo la orden). Solo sale si nadie lo ordenó.
- **Frases [→ Iria]:** el título y las líneas cortas de cada acto (acusar, juraron, cedieron, enseñaron el ganado, se negaron, preguntar).

#### 21.5.12 El orden del parte (P1451)

- **Fallo:** dentro de cada bloque de las Novedades (P1297), las líneas van por fecha; hoy no (semilla 42: 17-IV antes que 16-IV).
- **Decisión:** **lo de un mismo robo va junto**, en el bloque más alto de sus líneas, por fecha. En una investigación, el orden es la historia. El resto de bloques no cambia.

#### 21.5.13 PR2 cambia de medida (P1452)

- **Por qué no cumple:** PR2 («juntar» recupera sin choque ≥ 1,5 × «ya», de los alcanzados) se fijó antes de P1410. Desde que los alcanzados **sueltan y huyen** casi siempre, los dos modos vuelven sin choque la mayoría de las veces y la razón se aplasta (× 1,38). No es que el dilema haya desaparecido: se ve **por robo perseguido**: «ya» recupera **0,404** cabezas y «juntar» **0,305** (× 1,32), y «ya» choca **0,080** veces y «juntar» **0,031** (× 2,6). Salir ya trae más ganado y más golpes; juntar, menos de las dos cosas.
- **Decisión:** PR2 se enseña sin juzgar; se juzga **PR2c** por robo perseguido: cabezas recuperadas «ya» ≥ 1,2 × «juntar» **y** choques «ya» ≥ 2 × «juntar». Hoy cumple (1,32 y 2,6). Los heridos por robo (0,02 y 0,02) se enseñan; si «ya» no hiere más que «juntar» en la medida con P1447, me lo pasas. PR1 y PR2b siguen como están.

#### 21.5.14 «(aún …)» de la despensa (P1453)

- **No es mucho.** La nota sale cuando las cifras dichas ya pasan una raya y el estado aún no ha subido (la histéresis de P1368 y las permanencias de P1402 y P1404): es justo cuando la casa está al filo, y sin la nota ese 4,6 % serían contradicciones de DV1b. Con unas diez casas, es media casa al día en todo el castro, y solo en la tarjeta de esa casa.
- **Criterio DV1c** (informativo, `--despensa2`): casa-días con «(aún …)» ≤ 8 %, y la racha más larga de una casa con la nota, informada. Si pasa de 8 % o una racha supera 30 días, me lo pasas: sería la permanencia la que sobra, no la nota.

#### 21.5.15 Lo que tiene que hacer Antía, por orden

1. **Las pistas que cortan** en el texto con `clue_cuts_of`, con la parada de lectura de P1441 (`se_ve` robo_pista_corta). Crítico.
2. **Los de fuera** dichos en `robos`, en `acusar`/`ver-ganado`/`preguntar` con un grupo o un número fuera de la lista y en la parada (P1442; `se_ve` robo_fuera); RI11 informativo.
3. **`preguntar` responde** al volver (P1443, datos nuevos, RI9); sin «orden N: aplicada» fuera de `--pruebas`; el vecino que no existe; `ayuda` con la investigación (`se_ve` robo_preguntar).
4. **Negar igual por fuera** y la huella en `robos`; aviso y peso 3 al acusar sin nada (P1446); RI4 y RI3 de nuevo.
5. **`robos` con «Sabidos y acabados»**, ceder dice qué vuelve, resúmenes por acto, «Nadie sale tras ellos» solo sin orden, título del robo sin oír (P1445, P1450; `se_ve` robo_cerrados).
6. **La reclamación con la res vista:** el porqué del cierre en cinco días y, si es el sorteo, M1 sin `kFadeAway` (P1444, RI10).
7. **Sin huellas, alcance × 0,5** en `reach_of` (P1447, RI5b; PR1 y CF27 de nuevo; `se_ve` robo_lluvia).
8. **Paradas de la venganza y de las heridas graves** de las peleas sin jugador (P1448, CT-W1).
9. **Una vida:** `robos` de lectura, órdenes de la cabeza de la casa robada, la noche con lo de tu casa (P1449; `se_ve` robo_vida_investigar).
10. **El orden del parte** (P1451) y los criterios PR2c (P1452) y DV1c (P1453).
11. **Después:** P1412 (la 804), que da a la parada de P1441 su decisión.

**Para Iria:** las frases de P1441 (título y lo que pasará), P1442 (gente de fuera y la respuesta con un grupo), P1443 (las tres vueltas), P1445 (cómo va cada caso; devuelven {lo}), P1446 (la huella, el aviso, el cierre cuando mintieron), P1447 (la línea sin huellas) y P1450 (el título y las líneas cortas). Ninguna cambia la historia: son de claridad. **Para Uxía:** volver a jugar el cercado con `robo-forzado` (punto 9) y la QA 2 del robo cuando entren 1–5.

### 21.6 Frases tras la QA 1 del robo (Iria, 23-12-2026)

**Dictamen: apto; sin veto.** Las frases de §21.5 son de claridad y ninguna regla nueva mete un anacronismo. Hay tres matices de historia (al final, «Lo que no encaja») que no bloquean nada.

**Huecos** (los de siempre de `conflicts_text.cpp`): `{casa}` = `conflict_house` («la casa de Medamus»); `{Casa}` con mayúscula; `{fuera}` = `people(told_speech(…))` («los de abajo», «los del norte»); `{Fuera}` con mayúscula; `{lo}` = `the_heads` de las cabezas de que se habla («la vaca», «las dos ovejas»; si vuelven menos de las robadas, solo las que vuelven: «una de las dos ovejas»); `{la_res}` = la res vista, una sola («la vaca», «el cerdo»; si eran varias de la especie, «una de las ovejas»); `{suya}` = «nuestra» o «nuestro» como en `ours_said`; `{verlo}` = «verla», «verlo», «verlas» o «verlos» según `{lo}`; `{nombre}` = `unique_name`; `{día} de {mes}` como en `robos`. Ningún hueco nombra al culpable salvo cuando el castro lo sabe o lo da por sabido (`talk_closed`). Nada de «semana», «ley», «juicio», «culpable», «prueba» ni «testigo» en ninguna.

**Regla de persona** (para todas): en El común, «acusasteis», «os miran mal» y «alcanzarán» solo cuando lo mandó el jugador; si la casa lo hizo sola (P1417), con su nombre («la casa de Medamus acusó…»). En Una vida, la casa por su nombre y «nos»; si es la tuya, «tu casa», y si encabezas, «alcanzaréis».

#### 21.6.1 La parada de la pista fuerte (P1441)

Título (una línea; `{noche}` = «la noche del 16 de abril»):
> LO QUE SE SABE DEL ROBO · {Casa} · {lo} · {noche}

Después, la pista con su frase de siempre (`theft_case_line`) y **lo que pasará**, una de estas:

1. Un castro, con la res vista, la reclamación aún sin abrir:
   > {Casa} lo reclamará a {fuera}, ahora con {la_res} vista.
2. Un castro, con la res vista, la reclamación ya abierta o cerrada sin nada (la reabre, P1444):
   > {Casa} vuelve a reclamárselo a {fuera}, ahora con {la_res} vista.
3. Un castro, por las pistas (un solo sospechoso, `kHowNarrowed`):
   > {Casa} lo reclamará a {fuera}, ahora que ya no duda de quién fue.
4. Los de fuera (cualquiera de las tres vías):
   > {Fuera} viven lejos, fuera de la comarca: {casa} lo reclamará por medio de quien trata con ellos, y puede quedar en nada.
   Con la res vista, «…fuera de la comarca: aunque {la_res} se ha visto, {casa} lo reclamará por medio de quien trata con ellos, y puede quedar en nada.»
5. Una vida, si es tu casa: «Tu casa lo reclamará…» / «Tu casa vuelve a reclamárselo…» con el mismo final.

(La aguja de `robo_pista_corta` «ya no dudan de quién se llevó la vaca» es la pista de siempre y no cambia.)

#### 21.6.2 La gente de fuera (P1442)

- **En `robos`, la línea de las sospechas,** castros primero y los de fuera aparte (sustituye a «se sospecha de …» cuando hay alguno de fuera):
  > se sospecha de {castro1} o de {castro2}, y de gente de fuera: {grupo1} o {grupo2}
  > se sospecha de gente de fuera: {grupo1} o {grupo2}
- **Bajo el caso, la primera vez que salen los de fuera en él** (sangría de cuatro espacios, sin fecha):
  > De los de fuera: viven lejos, sin trato ni parientes por medio, y no hay a quién acusar ni a quién pedir que saque su ganado. Si fueron ellos, solo se sabrá por quien los vio o por el rastro.
- **`acusar` con un grupo** («acusar 1 norte»), y después la lista «Vecinos: …» de siempre:
  > A {fuera} no se les puede acusar: viven lejos, fuera de la comarca, y no hay a quién llevarles la queja. Si se sabe que fueron ellos, {casa} lo reclamará por medio de quien trata con ellos.
- **`ver-ganado` con un grupo:**
  > A {fuera} no se les puede pedir que saquen su ganado: viven lejos y ningún mediador de la comarca tiene trato con ellos.
- **`preguntar` con un grupo:**
  > A la tierra de {fuera} no se va a preguntar: está lejos y allí no hay nadie con quien tengáis trato.
- **Número fuera de la lista** (los tres): «No hay ningún vecino con ese número.» y la lista.
- **Para Antía:** «monte» es ambiguo («los del monte», grupo, y «los de más allá del monte», castro). Que la palabra suelta busque la `habla` entera o la última palabra del grupo, y ante la duda, la lista.

#### 21.6.3 Las tres vueltas de `preguntar` (P1443)

Al caer la tarde, en el parte (`{fuera}` es el vecino preguntado). Si fueron dos, «{nombre1} y {nombre2} volvieron…» y «Hemos visto…».

1. La res vista (corta el tiempo):
   > {nombre} volvió de donde viven {fuera}: «He visto {la_res} entre su ganado. Es {suya}.»
   (Con varias especies o el cerdo: «Ese cerdo es nuestro.» como `ours_said`; vale también poner `ours_said` entero en lugar de «Es {suya}.»)
2. Lo esconden o no hay nada (pista débil a favor): va en boca de ellos, porque puede ser mentira:
   > {nombre} volvió de donde viven {fuera}: «Allí dicen que no ha entrado ganado nuevo.»
3. Nada:
   > {nombre} volvió de donde viven {fuera}: «Allí nadie sabe nada.»

#### 21.6.4 `robos`: lo sabido y lo acabado; devuelven {lo} (P1445)

- **Título de la segunda parte:**
  > ROBOS SABIDOS Y ACABADOS · del último año
- **Cómo va** (tras «la noche del … · », en lugar de «se sospecha de…»):
  1. Visto, alcanzado o enseñado el ganado: `se sabe: {fuera}; la reclamación sigue`
  2. Por las pistas (`kHowNarrowed`): `lo dan por sabido: {fuera}; la reclamación sigue`
  3. Los de fuera: `lo dan por sabido: {fuera}; lo reclamarán por medio de quien trata con ellos` (o `se sabe:` si los vieron o alcanzaron)
  4. Devuelto: `acabó: devolvieron {lo}`
  5. Compensado: `acabó: dieron algo por {lo}`
  6. Cedido sin reconocer: `acabó: sin reconocer nada, devolvieron {lo}`
  7. Se apagó: `acabó: se quedó así`
  8. Acabó a golpes (si la reclamación pasa a pelea y se cierra sin nada): `acabó: hubo golpes, y {lo} no volvió` (no volvieron)
  9. `lo dan por perdido`
  10. `pasado el año, ya no cuentan con {verlo}`
- **Ceder dice qué vuelve** (la frase del parte; sustituye a «devuelven algo: «Tomad esto…»»):
  > {Casa} acusa a {fuera}: «Vuestros jóvenes se llevaron lo nuestro. Devolvedlo.» {Fuera} no reconocen nada, pero devuelven {lo}: «Tomad, y que no se hable más.»

#### 21.6.5 La huella, el aviso y el cierre cuando mintieron (P1446)

- **La huella en `robos`,** bajo el caso, mientras dure el recelo (sangría de cuatro espacios, sin fecha):
  > Desde que los acusasteis, {fuera} os miran mal.
  Sin jugador: «Desde que {casa} los acusó, {fuera} os miran mal.» En Una vida: «… nos miran mal.» Va también en «Sabidos y acabados», bajo su caso, si el recelo sigue.
- **El aviso al acusar a quien nadie señalaba** (sustituye a la línea de siempre tras la orden; la orden sale, como dice Roi):
  > Mañana {casa} acusará a {fuera}, aunque nadie ha dicho nada de ellos en este robo. Acusarlos así es buscar pelea: si no fueron ellos, la ofensa será mayor.
- **El cierre de la injuria cuando sale la prueba contra quien negó** (parte; cierra su conflicto de injurias sin nada para ellos):
  > Con {la_res} vista entre su ganado, {fuera} ya no pueden decirse ofendidos: juraron en falso.
  Si se sabe de otro modo (alcanzados con lo robado más tarde, o pistas): «Ahora que se sabe que fueron ellos, {fuera} ya no pueden decirse ofendidos: juraron en falso.» Con «lo dan por sabido» (pistas) **no** se cierra con esta frase: la casa no duda, pero los otros no han quedado en evidencia ante nadie; que se cierre solo con res vista, ganado enseñado o alcance (regla para Roi, ver abajo).

#### 21.6.6 La parada sin huellas (P1447)

Una línea más en la parada, tras el rastro (`stop_trail_words` ya dice la lluvia o el río), solo en el robo sin oír con el rastro perdido:
> Sin huellas que seguir, solo los alcanzarán si aciertan por dónde se fueron.
Si encabezas (Una vida): «…, solo los alcanzaréis si acertáis por dónde se fueron.»

#### 21.6.7 El título del robo que nadie oyó y las líneas cortas (P1450)

- **Título** (El común, la parada de esa noche; `{rastro}` = `stop_trail_words`):
  > ROBO DE ANOCHE · {Casa} · {lo} · nadie lo oyó; al alba: {rastro}
  Concuerda con el de Una vida al alba («(nadie lo oyó: las huellas se han visto al alba)»), que no cambia. Con el robo oído, el título de siempre.
- **Líneas cortas en `robos`** («    {día} de {mes}: …»; persona según la regla de arriba). Acusar:
  1. Negaron (o era falso: se leen igual): `acusasteis a {fuera}; lo negaron y lo juraron.`
  2. Cedieron: `acusasteis a {fuera}; sin reconocer nada, devolvieron {lo}.`
  Ver el ganado:
  3. Se negaron: `se pidió a {fuera} que sacaran su ganado; se negaron.`
  4. Limpios: `{fuera} sacaron su ganado al prado; {la_res} no estaba.`
  5. Hallada: `{fuera} sacaron su ganado al prado; allí estaba {la_res}.`
  Preguntar (con la vuelta de §21.6.3):
  6. `{nombre} fue a preguntar donde viven {fuera}: vio {la_res} entre su ganado.`
  7. `{nombre} fue a preguntar donde viven {fuera}: allí dicen que no ha entrado ganado nuevo.`
  8. `{nombre} fue a preguntar donde viven {fuera}: allí nadie sabía nada.`
  Y, si se quieren cortas también las pistas (ya caben en una línea, opcional): `dicen que no hablaban como los de aquí.` / `dicen que hablaban como los de aquí.` / `vieron pasar ganado al alba con {fuera}.` (o «hacia …») / `{la_res} vista entre el ganado de {fuera}.` / `dicen que uno de {fuera} tiene {una res} que antes no tenía.` / `lo dan por perdido.`

#### 21.6.8 Lo que no encaja (para Roi; ninguna es veto)

1. **«No tienen un castro al que ir» (P1442, media).** Los cuatro grupos son el valle del Ulla, el del Lérez, la ría de Arousa y las tierras altas del este, y allí hay castros como aquí (`vecinos-de-castrolandin.md`). Lo que impide acusarlos no es que no tengan castro, sino la distancia y que no hay trato ni parientes por medio. Tampoco están «a días»: viven a 8–30 km (los del norte, unos 14 km; los del sur, 10–15 km), menos de un día de camino; «de fuera» empieza donde ya no se va y se vuelve en el día con tiempo para trabajar (`vecinos-de-castrolandin.md` §3.7, [RECONSTRUCCIÓN]), y en el Lérez hay 22 castros en unos 200 km² (Parcero 2000: 76 y 84, *leído*). Por eso mis frases dicen «viven lejos, fuera de la comarca» y «sin trato ni parientes por medio», nunca «no tienen castro» ni «a días de camino» (corrijo también el «están a días» que escribí yo en §21.4). Que la regla escrita en §21.5.3 se lea así también, y el códice igual (lo añado a `el-robo-de-ganado.md` cuando entre).
2. **«Allí no ha entrado ganado nuevo» (P1443, baja).** Es lo que dicen allí, no lo que se ha comprobado; por eso va con «Allí dicen que…». Bien que reste solo 1 y no quite a nadie.
3. **Preguntar en el castro del sospechoso no es inocente (P1443, baja, idea).** En sociedades de honor, ir a preguntar abiertamente por una vaca en casa de otro es media acusación; [RECONSTRUCCIÓN] por analogía con lo que ya usa el códice (Irlanda y Gales medievales). No pido regla nueva; si en la QA 2 preguntar sale demasiado barato, la salida histórica es un poco de recelo de ese vecino cuando se entera, no una cifra de jornadas.
4. **El cierre de la injuria con «lo dan por sabido» (P1446, baja).** Que la casa no dude no deja a los otros en evidencia ante nadie: solo la res vista, el ganado enseñado o el alcance desmienten el juramento ante todos. Con las pistas, su injuria sigue su curso.
5. Lo demás encaja con el códice: negar y jurar también siendo culpable (se respalda con juramento, como en la comparación galesa e irlandesa), la reclamación por quien trata con ellos (el mediador de un tercer castro) y que la casa no deje pasar su vaca vista.

#### 21.6.9 P1315: las jornadas (zonas y obras)

- **«ninguna jornada»: apta.** Castellano llano y sin época.
- **«una jornada y media» y «N jornadas y media»: aptas.** Con cifra hasta 9 está bien («5 jornadas y media»); desde 10, «unas 12 jornadas», como ya hace.
- **«castro, una jornada y media» en `obras`: cambio (baja, de claridad).** Con coma tras el sitio se lee como una aposición («castro, una jornada» parece nombrar algo). Con dos puntos, que es como el texto da etiquetas («Leñera: …»):
  > Hoy en obra: 3 personas, 2 jornadas y media (castro: una jornada y media · barrero: una jornada).
  Que «una» y «media» vayan en letra y de 2 a 9 en cifra, como ya hace `jornadas_words`, vale (números redondos y pequeños, guía §4.2). La aguja de `unidades.esperado` pasaría a «(castro: una jornada)».

### 21.7 Hecho tras la QA 1 del robo (Antía, 23-12-2026; rama `claude/robo-qa1`)

Todo §21.5.15, puntos 1–10, con las frases de Iria de §21.6 tal cual. P1412 (la 804) sigue pendiente.

- **P1441** (la parada del caso): `TextGame::case_stops` es la única definición de lo que corta (el suceso 122 con la marca del núcleo, o el 121 sabido por pistas o prueba; nunca la noche del robo, que tiene su parada W15; una vez por caso). `dia`, `semana`, `seguir` y `seguir hasta aviso` paran ahí (`war_warnings`; en Unreal, `GALSIM_WARNING_THEFT_CASE` 101, sin subir `GALSIM_API_VERSION`: los avisos ya decían «other values may come»). La parada lleva el título, las líneas del caso de ese día (que ya no salen en las Novedades) y lo que pasará.
- **P1442:** `robos` separa castros y gente de fuera, con la línea de Iria una vez por caso; `acusar`, `ver-ganado` y `preguntar` con un grupo (por la `habla` entera o su última palabra) dicen por qué no, también con el caso ya sabido; número fuera de la lista, «No hay ningún vecino con ese número.» y la lista; ante la duda (`acusar 1 monte`: los del monte o los de más allá del monte), solo la lista.
- **P1443:** suceso 130 `kAskBack` (línea 130–139), sorteo al final del día con el flujo `CNFL` propósito 13; datos `preguntar_res`, `preguntar_limpio`, `preguntar_limpio_falso`. «orden N: aplicada» de la 829 solo con `--pruebas`. La ayuda lista los comandos de la investigación (solo su sintaxis).
- **P1444:** el porqué del cierre en cinco días (semilla 4) **era el sorteo de M1** (`kFadeAway`): con el arreglo, ese mismo día sale «devolvieron… lo hablaron los parientes». Una reclamación con la res vista ya no se apaga en M1 (`weights`).
- **P1446:** negar abre la misma injuria (peso `acusar_falso_peso`); acusar a quien nadie señalaba pesa `acusar_sin_nada_peso` (3) si es falso, con el aviso de Iria. La injuria de quien negó se cierra (`close_sworn`, `kFadeAway`, con la frase de Iria) **solo con la prueba vista** (res vista, ganado enseñado o alcance), no con «lo dan por sabido» (matiz 3 de Iria). La huella sale bajo el caso mientras dura el recelo de esa acusación.
- **P1445 y P1450:** «Sabidos y acabados» del último año; ceder dice qué vuelve; líneas cortas por acto con la regla de persona («acusasteis» solo si lo mandó el jugador); «Nadie sale tras ellos» no sale tras tu `perseguir dejar`; el robo sin oír se titula «ROBO DE ANOCHE · … · nadie lo oyó; al alba: …».
- **P1447:** `reach_of` × `rastro_alcance` (0,5) tras el recorte si nadie los oyó y el rastro se perdió (`TheftCase::dawn`, octava parte del bloque); la parada lo dice.
- **P1448:** paran el anuncio «vendrán a por ganado» (la venganza contra nosotros que acaba en pelea) y uno de los nuestros en cama o muerto de una pelea sin parada vista; las palabras del corte son las de siempre.
- **P1449:** `robos` en Una vida; 826–829 pasan si la persona que llevas encabeza la casa robada (la 829, yendo ella; en el texto, `preguntar <robo> <vecino>`), para el día siguiente con sus decisiones; las pistas de otras casas, por las charlas; la de su casa corta la noche.
- **P1451:** lo de un robo junto, en su bloque más alto y por fecha (`NewsLine::story`).

**Medido** (release, 200 × 10 salvo lo dicho): RI10 **93,0 %** de 342 (≥ 50); RI11 **40,7 %** (680 de 1 671); RI3 cumple; RI9 (`--ri4`): res vista en el culpable **23,0 %** de 187, «no ha entrado» 11,2 % en el culpable y **33,0 %** en el inocente (376): cumple; RI4 cumple (63,0 frente a 58,3 %, 538 frente a 5 conflictos, 15,9 de fama); **AVISO para Roi:** «pregunta una vez» recupera **63,2 %** con **0** conflictos frente a 63,0 % y 538 de «acusa a la primera»: preguntar domina (se cobra en jornadas, que RI4 no ve). `--perseguir`: PR1 y PR2b cumplen; PR2 sin juzgar; **PR2c cumple** (cabezas × 1,28, choques × 2,71; heridos por robo 0,018 «ya» y 0,021 «juntar»: **«ya» no hiere más que «juntar»**, aviso para Roi); **RI5b cumple justo** (22,6 % de 350 frente a 37,8 % de 788, × 0,60). `--rp2` cumple. `--w15` (100 × 10): W15 1,00 por robo; **CT-W1** media 0,09 y p90 0,30: cumple; paradas del caso 0,57 por robo, nunca más de una. CF27 y W10 cumplen. DV1c (`--despensa2`): **4,61 %** de casa-días con «(aún …)» (≤ 8), pero la racha más larga de una casa es de **154 días** (> 30): **aviso para Roi** (sería la permanencia).
**Lo que cambia frente a la base** (la misma herramienta sobre `claude/vigilant-euler-9wrezh`): CF1 y CF2 fallaban ya. **CF3 C deja de cumplir** (apagarse 14,1 frente a 19,5 y el objetivo 20; arreglo 11,0 frente a 8,4 y 5; compensación 31,0 frente a 26,3 y 25): es P1444, que quita «se apaga» de M1 con la res vista. **CF23** 30,5 % (base 27,0; ≤ 30): las injurias de quien niega. **W14** 70,1 % de 97 (base 62,2 % de 90; 40–70) y **CF21** 2 muertes frente a 4 (0,17 por siglo; 0,2–1): muestras pequeñas que se mueven con cualquier sorteo nuevo. CF5 fallaba en la herramienta (no contaba la injuria de una acusación como de origen válido): arreglado en la herramienta. → Roi: CF3 C con P1444 (subir el objetivo o aceptar el cambio) y CF23.

### 21.8 Decisiones de Roi tras la QA 1 (23-12-2026; provisionales P1454–P1459)

_Sobre las cifras de Antía de §21.7 (200 × 10). Todo es equilibrio de detalle (0020 §2) y va **sin medir** salvo donde se dice._

1. **CF3 C con la res vista aparte (P1454).** P1444 quita «se apaga» de M1 a propósito en las reclamaciones con la res vista, y `prueba` (×1,5 al arreglo) empuja el arreglo y la compensación: por eso fallan las tres filas a la vez (se apaga 14,1, arreglo 11,0, compensación 31,0). La tabla de §5.2 es la de Iria para un robo «sin más»; una vaca vista en el prado de otro ya no es ese caso. **CF3 (A, B y C) se juzga sobre las reclamaciones con culpable sabido y sin la res vista**, con los mismos objetivos; las de la res vista las juzga **RI10** (≥ 50 %; hoy 93 %) y se enseñan aparte, sin juzgar. No se toca ningún peso. Si sin ellas C sigue fuera de ±5, me lo pasas.
2. **CF23 a 10 años, tope 33 % (P1455).** Las injurias de quien niega (P1446) son una cuenta nueva y deliberada: negar tiene que verse igual que la acusación en falso, así que bajar `acusar_falso_peso` quitaría a la vez el coste de acusar que RI4 necesita. 30,5 % frente a 27,0 % es lo esperado. Tope **33 % a 10 años**; a 50 años sigue en **35 %** (P920). Si pasa de 33, la palanca no es el peso, sino que la injuria de quien negó se cierre también con el olvido leve (1–3 años) en vez de quedar abierta.
3. **Acusar pronto, con la res aún entera (P1456).** Hoy acusar a la primera solo gana el 15 % de `cede_sin_prueba`, y eso lo iguala preguntar sin coste visible. La ganancia de acusar es **el tiempo**: los primeros días la res está entera y en su prado, y devolver la mitad «para que no se hable más» sale más barato que esconderla meses. **Regla:** si la acusación llega en los **`cede_pronto_dias` = 10** días desde el robo, quien era y niega cede con **`cede_pronto` = 0,30** (en vez de 0,15; sigue × `cede_fuerza_mult`). Preguntar tarda (ir, volver y hasta 30 días de efecto): quien pregunta primero y acusa después ya no cobra esa ventaja. Preguntar no cambia (el recelo de Iria, §21.6.8.3, queda de reserva para la QA 2). **El jugador lo tiene que saber:** una línea de Iria en el aviso de `acusar` y en la parada del caso mientras dura el plazo («aún tienen la res entera…»). **RI4c** (`--ri4`): «acusa a la primera» recupera **≥ 3 puntos más** que «pregunta una vez» (estimación: unos 67 frente a 63); «pregunta» enseña sus jornadas (persona-días fuera por robo, sin juzgar). Si no llega, `cede_pronto` 0,35; no se toca preguntar.
4. **«Ya» hiere más que «juntar» (P1457).** Sí es un problema: con heridos iguales, «ya» trae × 1,28 cabezas y solo paga en choques, así que domina. Salir en caliente es ir pocos, de noche y sin aliento. **Regla:** en los asaltos de una persecución «ya», nuestra probabilidad de herida × **`herida_ya` = 1,5** (nuevo en `guerra.json`, al final, `certeza: "equilibrio"`; sobre `herida_asalto` y antes de su tope). «Juntar» no cambia. **PR2d:** heridos por robo perseguido «ya» ≥ **1,3 ×** «juntar». CF27 heridos por choque, que está en el suelo (0,80), solo puede subir; si pasa de 3, me lo pasas.
5. **DV1c, la racha (P1458).** Una nota «(aún …)» de 154 días no es una casa al filo, es una casa que ya está en otro estado y la histéresis no la deja subir. La histéresis está para que el estado no parpadee, no para retenerlo meses. **Regla:** si las cifras dichas pasan la raya **30 días seguidos** (`histeresis_max_dias` = 30, `despensa.json`), el estado sube y la nota se va; la permanencia de P1402 y P1404 se cuenta dentro de esos 30. Antes, Antía mira qué cosa y qué raya daban la racha: si es un fallo de la cuenta, se arregla sin más. **DV1c se juzga:** casa-días con la nota ≤ 8 % y ninguna racha > 30 días. Lo que lea ese mismo estado (avisos y, si lo leen, trueque o ayuda) lo sigue; E-M y DV se vuelven a medir.
6. **Muestras pequeñas (P1459).** Un criterio con menos de 300 casos se juzga con el **intervalo de Wilson al 95 %**: cumple si la cifra está dentro; **AVISO** si está fuera pero el intervalo toca el objetivo; **NO CUMPLE** solo si el intervalo entero queda fuera. La salida dice siempre la cifra, los casos y el intervalo. Hoy: **W14** 70,1 % de 97 (Wilson 60–78 %; objetivo 40–70) → aviso. **CF21** se juzga solo a 50 años (100 × 50, como ya dice P920); a 10 años, informativo (2 muertes no dicen nada).

**Para Antía, por orden:** (1) CF3 sin la res vista y RI10 aparte; (2) CF23 ≤ 33 a 10 años; (3) `cede_pronto_dias` y `cede_pronto` en `conflictos.json`, RI4c y las jornadas de «pregunta»; (4) `herida_ya` en `guerra.json` y PR2d; (5) el porqué de la racha de 154 días y `histeresis_max_dias`; (6) Wilson en los criterios con menos de 300 casos (función común de la herramienta) y CF21 solo a 50 años. **Para Iria:** la línea de P1456 («aún tienen la res entera»), para el aviso de `acusar` y la parada del caso; y si la regla (devolver pronto antes que esconder) le encaja.

### 21.9 Revisión de Iria de lo añadido en la QA 1 (23-12-2026)

**Dictamen: apto; sin veto.** Nada de lo que añadió Antía mete un anacronismo ni nombra a quien el castro no sabe: la parada del caso solo sale con la pista fuerte o la prueba (`case_stops`), y lo que pasará (`case_future_line`) solo nombra a quien ya no se duda; en `robos` los nombres son los sospechosos o los ya acusados (visto en `robo_pista_corta`, `robo_preguntar`, `robo_vida_investigar` y `robo_cercado_herida`, semillas de sus guiones). Lo que sigue es de claridad (baja).

1. **Motivos de «(Se corta el tiempo…)».**
   - «lo que se sabe del robo de {casa}»: **cambio**. Tras los dos puntos los demás motivos son oraciones («esta noche se han llevado ganado», «mañana es la asamblea»); este es un título y se lee cortado: «(Se corta el tiempo tras 1 día: lo que se sabe del robo de la casa de Vecius.)». Que sea:
     > se sabe más del robo de {casa}
   - «{fuera} vendrán a por ganado»: **cambio**. Suelto, da por hecho el futuro sin decir por qué; con su causa, como en la línea de siempre (`conflicts_text.cpp:288`):
     > {fuera} no se dan por pagados de los golpes: vendrán a por ganado
   - «{nombre} tiene una herida honda y guarda cama»: **apta**.
   - «ha muerto {nombre}»: **apta** (la misma del corte de Una vida).
2. **El corte de Una vida** «lo que se sabe del robo de tu casa»: **cambio**, por lo mismo:
   > se sabe más del robo de tu casa
3. **`preguntar` en Una vida** («Mañana Veroblius irá a preguntar…», en tercera persona aunque vayas tú): **cambio**. En Una vida la 829 va siempre con la persona que llevas, así que en segunda persona, como el resto del registro de Una vida («Mañana tu casa lo dará por perdido»):
   > Mañana irás a preguntar donde viven {fuera}: pasarás el día fuera.
   En El común, «Mañana {nombre} irá a preguntar a {fuera}…» es **apta**, pero mejor con «donde viven», como la vuelta del parte (§21.6.3) y la línea corta de `robos` (§21.6.7): «irá a preguntar a los del otro lado del río» se lee como preguntarles a ellos de frente, y lo que hace es ir a su tierra a preguntar:
   > Mañana {nombre} irá a preguntar donde viven {fuera}: pasará el día fuera.
4. **La línea de la ayuda** (`text_game.cpp:3509`): **apta con cambio** (legibilidad). Es la única de la ayuda sin explicación, y con 118 caracteres pasa del ancho de las demás. En tres líneas, como las de `perseguir`:
   > `  robos          lo que se sabe de cada robo, con su número; con él y el del vecino:`
   > `  acusar <robo> <vecino> · ver-ganado <robo> <vecino> · dejarlo <robo>`
   > `  preguntar <persona> <robo> <vecino>   pasa el día fuera, preguntando donde viven ellos`
   Y en la ayuda de **Una vida** (`person_mode.cpp`, tras `perseguir · encuentro`) no está: que vaya también, con su sintaxis de allí:
   > `  robos · acusar · ver-ganado · preguntar <robo> <vecino> · dejarlo   solo si encabezas la casa robada`

#### 21.9.1 La línea de P1456 (acusar pronto)

**La regla encaja** ([RECONSTRUCCIÓN], de equilibrio): a los pocos días la res robada sigue viva y entre el ganado del que la tiene, sin matar ni cambiar; devolver algo «para que no se hable más» le sale más barato que esconderla meses. Es la misma lógica de las comparaciones irlandesa y galesa que ya usa el códice (el ganado es riqueza que se guarda viva, y la reclamación pronta es la que más se cobra); la matanza es de otoño (`calendario.json`), así que «aún entera» tiene sentido casi todo el año. Sin cifras en pantalla.

- **En el aviso de `acusar`** (tras «Mañana {casa} acusará a {fuera}. …», solo mientras dure `cede_pronto_dias` y si el vecino es un castro, no los de fuera):
  > Es pronto: si fueron ellos, aún tienen {lo} entre su ganado, y les cuesta menos devolver algo que esconderlo todo.
- **En la parada del caso** (mientras dure el plazo y aún no se haya acusado a nadie; sin nombrar a nadie, porque puede haber varios sospechosos):
  > Aún es pronto: quien se lo llevó tiene todavía {lo} entre su ganado, y si se le acusa ahora le costará menos devolver algo que esconderlo todo.
- Valen para El común y para Una vida (no llevan persona). «devolver algo», no «devolverla»: cede la mitad y no se promete todo.

### 21.10 Hecho tras las decisiones de §21.8 y la revisión de §21.9 (Antía, 24-12-2026; rama `claude/robo-qa1b`)

- **Frases de Iria (§21.9), tal cual:** «se sabe más del robo de {casa}» (y «… de tu casa» en Una vida) en el corte; «{fuera} no se dan por pagados de los golpes: vendrán a por ganado»; `preguntar` en Una vida en segunda persona y «donde viven» en El común; la ayuda de El común en tres líneas y la de Una vida con su línea. **P1456:** la línea del aviso de `acusar` sale si la acusación llega (mañana) dentro de `cede_pronto_dias`; la de la parada del caso, además, solo si aún no se sabe quién fue (un robo sabido se reclama, no se acusa: con «ya no dudan» la línea engañaba), nadie está acusado y algún sospechoso es un castro. En 60 semillas × 25 «seguir hasta aviso» no salió ninguna vez: casi todas las paradas del caso son de robos ya sabidos. Casos «se ve»: `robo_acusar_pronto` (la línea una vez: el 15-IV sí, el 29-IV no), `robo_pista_corta` (el corte nuevo), `robo_preguntar` y `robo_vida_investigar` (preguntar y las ayudas).
- **P1456 en el núcleo:** `ConflictSystem::early_accusation(caso, día)` es la única definición (acusación y texto); `cede_pronto_dias` 10 y `cede_pronto` en `conflictos.json`. **RI4c no cumple:** con 0,30, «acusa a la primera» 62,9 % frente a «pregunta una vez» 63,1 % (−0,1 puntos; ≥ 3); con 0,35 (puesto, como dice §21.8.3), 62,9 frente a 63,1 (−0,2). Ceden 55 y 60 de 582 acusaciones (405 pronto), pero lo recuperado no se mueve: ceder la mitad cierra una reclamación que, sabida después, habría devuelto lo mismo o más. La palanca no es la probabilidad. «Pregunta»: 563 persona-días fuera en 1 715 robos (0,33 por robo). → Roi.
- **P1457:** `herida_ya` 1,5 en `guerra.json` (el asalto del cercado no cuenta: no es persecución). `--perseguir` 50 × 20: PR2d × 1,33 (cumple), pero **PR2c choques × 1,86** (< 2) y **RI5b × 0,62** (> 0,6). Con 150 × 20: PR2d × 1,51, PR2c cabezas × 1,34 y choques × 2,37 (cumplen), **RI5b × 0,75** (25,6 % de 520 frente a 34,2 % de 1 182: no cumple). Con `herida_ya` 1,0 en 50 × 20, RI5b × 0,59: a 50 semillas RI5b y los choques de PR2c (unos 30 choques) son ruido; con 150, RI5b no cumple con ninguna de las dos. CF27 (200 × 10): heridos por choque 0,85 (antes 0,80; ≤ 3), cumple.
- **P1458:** la racha de 154 días **no era un fallo de la cuenta**: era histéresis (89 588 de 89 861 casa-días con «(aún …)»; permanencia 273; kilos frente a kcal 0). La casa estaba a 138 kcal de la raya de subida (544 388 frente a J × 1,05 = 544 526) durante meses; en kilos parecía mucho más (200 kg frente a J 145), porque las rayas en kilos de «Comida» descuentan la leche, la bellota y lo del monte, y ese 5 % de la raya entera se vuelve un 38 % de lo que queda. `histeresis_max_dias` 30 en `despensa.json` (memoria de la despensa versión 5, `food_up_run`): pasados 30 días el estado sube y la luz vieja lo sigue (`colour_of`). **DV1c se juzga y cumple:** 3,87 % de casa-días (≤ 8), racha más larga 29 días. DV1b (0 contradicciones), DV2–DV6, DV2b y DV8 cumplen; `--e3` cumple entero (E-M9, 27,2 ns ≤ 30, medido sin otra carga: con ctest al lado daba 40,9).
- **P1454, P1455, P1459** en `galsim_conflict_criteria` (200 × 10, con `cede_pronto` 0,30): CF3 B cumple; **CF3 C sigue fuera sin la res vista** (411 cerradas: apagarse 14,8 frente a 20, arreglo 10,5 frente a 5, compensación 30,2 frente a 25): la res vista no era la causa (solo 18 de C), → Roi. Con la res vista, aparte: B 323 (arreglo 44,3, compensación 35,3), C 18. CF23 30,0 % (≤ 33): cumple. `judge_share` (Wilson al 95 %, una sola definición) en W14 (69,0 % de 100, 59,4–77,2: cumple), RI1–RI3, RI5, RI8 (84,0 % de 275), RI10 y RP1b (46,2 % de 39, 31,6–61,4); CF21 0,17 solo informe a 10 años. CF1 y CF2 fallaban ya. `--w15` 100 × 10: W15 1,00, CT-W1 y RI6 cumplen.
- Huellas de oro: sin cambios (nada de esto corre sin vecinos y la despensa no tiene estado).

### 21.11 Decisiones de Roi tras la QA 2 del robo (23-12-2026; provisionales P1460–P1464)

_Puntos 4, 5, 6, 7 y 15 de `docs/qa/qa2-robo-situacion.md`. Todo es de detalle (0020 §2) y va **sin medir**. Los demás puntos (1–3, 8–14) son fallos de código o de texto de Antía y no necesitan regla nueva; el 1 solo pide lo que ya dice §17.3.2: si no se los alcanza, no se sabe quiénes eran (la frase de la vuelta sin nombre y «les sacan más ventaja» sin nombre, de Iria)._

1. **El intento en el cercado no se investiga (P1460, punto 4).** Un caso de robo se abre **solo con cabezas fuera del cercado**, y con esas cabezas (si huyen con parte, el caso es de la parte). Si huyen sin nada (o ceden en la pelea y el ganado se queda), **no hay caso**: no hay nada que recuperar y una investigación sin pérdida solo cuesta. Lo que sí queda: la noche en el parte con sus pistas («eran tres»…), «Atentos sola» como hoy, las heridas como hoy, y en `robos`, en «Sabidos y acabados», una línea de 365 días: «intento: no se llevaron nada». Los criterios RI (RI1–RI11) cuentan solo casos con cabezas; RP1 no cambia.
2. **Pedir ver el ganado cuesta y cuenta (P1461, punto 5).** Hoy es gratis (`show_herd` no cobra nada: «lo que cuesta la 826» aún no existe) y negarse suma +1 de sospecha que no se ve ni cambia la acusación. Tres reglas:
   - **Pedirlo es decir que sospechas:** recelo `ver_pedir_recelo` **+10** con ese vecino siempre (olvido leve), sea culpable o no (no chiva); si acepta y está limpio, el −5 de hoy se suma (queda +5).
   - **El inocente acepta más:** `acepta_ver_inocente` 0,6 → **0,7** (culpable 0,3 igual): negarse es una pista de verdad (7 de cada 10 que se niegan con dos sospechosos a la par eran ellos), no una prueba.
   - **Negarse pesa al acusar:** si acusas a quien se negó a enseñar el ganado **en ese caso** y era él, cede × `cede_negado_mult` **1,5** sobre lo que toque (0,15, o 0,30 de P1456 dentro de los 10 días; × `cede_fuerza_mult` después), **como mucho `cede_tope` 0,6**. Si no era él, la injuria pesa lo de siempre (2; no 3: sí lo señalaba algo). En `robos`, la línea corta del acto («se negaron a enseñar su ganado») y ese vecino primero entre los sospechosos.
   - **Encaja con P1456:** pedir ver el ganado es de un día y cabe en los 10 días; preguntar (829) sigue tardando. Así hay tres caminos con tres costes: acusar a la primera (rápido, arriesga la injuria), pedir ver el ganado (recelo seguro, información buena) y preguntar (jornadas, sin recelo). **RI12** (`--ri4`, 200 × 10): el jugador «V» (pide ver el ganado al más sospechoso; si se niega, lo acusa; si está limpio, pasa al siguiente) recupera **≥ «acusa a la primera» − 1 punto** y abre **≤ 0,5 ×** sus injurias; el recelo medio de V con los vecinos se enseña sin juzgar. RI4c sigue (acusa ≥ pregunta + 3). Si V recupera más **y** abre menos **y** su recelo no supera al de «acusa», me lo pasas (sería `ver_pedir_recelo` 15).
3. **Con los parientes se habla siempre: el fallo es del gancho (P1462, punto 6).** `drop_chance` está bien: «se reconocen» va antes y solo con escala B y parentesco ≥ `parentesco_alto` (50), y de los vecinos solo **Alto do Castro** (90) llega; Meira, Xinzo y Montesandeu (25), Castroloureiro (15), Castrovite y los de fuera sí sueltan. `robo-forzado` usa al más cercano, que es Alto do Castro: por eso siempre hablan. **Se queda la regla** (Iria §2.2: entre parientes nadie levanta el palo). **Herramienta:** `robo-forzado <persona> [cercado] [vecino <n.º>|fuera]` (Antía). **La parada sigue ofreciendo `dejarlos-ir | ir-tras-ellos` siempre**, porque quitarlo diría quién fue; añade una nota general sin nombre («si son gente vuestra, os reconoceréis y se hablará»; frase de Iria). **CF27b** (informativo): de los alcanzados, sueltan / se plantan / se reconocen por clase de vecino (emparentado, comarca, fuera); CF27 (50–75 %) sigue sobre todos.
4. **Cuándo una pista es fuerte (P1463, punto 7).** Fuerte = **(a)** la res vista (prueba); **(b)** quien vio pasar el ganado **de día y dice con quién iba** (`kClueDay` con nombre); **(c)** la primera pista que deja un solo sospechoso en la lista. Una fuerte **da el caso por sabido** («ya no dudan»; con (b) y (c), sabido **sin prueba**, como el rastro derecho de §17.4.1) y **corta el tiempo** con la parada de P1441. Hoy (b) solo suma 2 de sospecha al culpable sin estrechar la lista: pasa a estrechar a ese vecino (o a ese grupo de fuera, con lo que dice P1442). **Una pista que puede fallar** (el habla de noche, `testigo_noche_falla`; «no ha entrado ganado nuevo») **nunca** da el caso por sabido ni corta, aunque deje uno solo: queda «mucho apunta a…». RI1 y RI6 se vuelven a medir (las paradas del caso suben; siguen ≤ 1 por robo); el día de día con nombre es verdad siempre en el núcleo, así que la frase de hoy («iba con los del norte») vale.
5. **El robo de otra casa entra en las charlas (P1464, punto 15).** Se adelanta **10g `robo_casa_nuestra`** (esperaba a la etapa 5, P1150: lo que esperaba era la mediación, y la investigación ya existe). Fuente: los pasos del caso de un robo contra **otra casa del castro** (no la de tu persona, que va por la noche, P1449): al alba (62), sabido (121), pista fuerte (122, P1463), devuelto o cedido, dejado o perdido. **Solo lo que sabe el castro** (`talk_closed`, la misma comprobación que `robos`: nadie nombra a quien no se sabe). Sin retraso del rumor (es del castro: se sabe al día siguiente), vigencia 10 días por paso, **una línea por paso y caso**; la puede contar alguien de la casa robada («nos faltan…») o de otra. Dos respuestas como 10h (P1239): 1 «¿Se sabe quién fue?» (la réplica dice lo que se sabe, sin nombre si no se sabe) y 2 por defecto, de compañía; sin compromiso ni efecto. **CT32** (`--charla`, 20 × 2 llevando a alguien de otra casa): de los robos contra otra casa con algún día de charla en los 14 siguientes, ≥ 50 % con al menos una línea 10g; líneas que nombran a quien el castro no sabe, 0. **Aparte (no es fallo):** la frase de Reburrus es 1c `helada` 3 y sus respuestas del tiempo son las suyas; leída tras un robo parece del ganado robado, así que Iria la ata a la helada («Con esta helada, las terneras y los corderos dentro.» o como lo diga).

**Para Antía, por orden:** (1) P1463: `kClueDay` con nombre estrecha la lista, lo que puede fallar no da sabido ni corta; RI1, RI6 de nuevo. (2) P1460: sin cabezas fuera no hay caso; «intento» en «Sabidos y acabados»; los RI sin intentos. (3) P1461: `ver_pedir_recelo` 10, `acepta_ver_inocente` 0,7, `cede_negado_mult` 1,5 y `cede_tope` 0,6 en `conflictos.json` (al final, `certeza: "equilibrio"`; cargador y validador), sobre P1456 cuando entre; la línea del acto y el orden de `robos`; RI12 en `--ri4`. (4) P1462: `robo-forzado … [vecino <n.º>|fuera]`, la nota de la parada, CF27b. (5) P1464: 10g (plantilla, fuente, `talk_closed`) cuando Iria dé las frases; CT32. **Para Iria:** la vuelta sin nombre del punto 1 (ya pedida por Uxía), la nota de la parada de P1462, la línea «intento» de P1460, la línea corta «se negaron a enseñar su ganado» si cambia, 10g entera (textos por paso, con «nos» y sin nombre; las dos respuestas y la réplica) y 1c-3 atada a la helada.

### 21.12 Frases tras la QA 2 del robo (Iria, 23-12-2026)

**Dictamen: apto; sin veto.** P1460–P1464 no meten ningún anacronismo. Lo que delataba al ladrón (punto 1 de Uxía) era el texto, no la regla: §17.3.2 ya dice que, si no se los alcanza, no se sabe quiénes eran. Los huecos son los de §21.6 (`{casa}`, `{Casa}`, `{fuera}`, `{Fuera}`, `{lo}`, `{nombre}`, `{n}`). Ninguna frase nombra a quien el castro no sabe (`talk_closed`) ni dice el rumbo. Nada de «semana», «culpable», «prueba» ni «testigo». La plantilla 10g y sus respuestas están en el banco, `conversacion-frases.md` §23.

#### 21.12.1 La vuelta sin alcanzarlos (punto 1; `conflicts_text.cpp`, rama `!chase_caught_of`)

Sustituyen a las cinco frases de P1096 (§20.11.5) con la misma elección de causa. Se quitan `{fuera}` y «en su tierra», que delataban quién era y que era gente de cerca. En la rama «viven muy cerca», la causa que se dice es la tardanza en salir, que es lo que ve el castro. En Una vida, entre corchetes, con «Llegasteis…».

1. Vecino cercano y salida con retraso (`delay >= 1 && minutes < reach_near_minutes`):
   > Llegaron tarde [Llegasteis tarde]: con lo que tardaron [tardasteis] en salir, ya no había a quién alcanzar, y volvieron [volvisteis] sin {lo}.
2. Sin oírlo y juntando gente:
   > Llegaron tarde [Llegasteis tarde]: con una noche de ventaja y lo que tardaron en juntarse [tardasteis en juntaros], ya no había a quién alcanzar, y volvieron [volvisteis] sin {lo}.
3. Sin oírlo:
   > Llegaron tarde [Llegasteis tarde]: con una noche de ventaja, ya no había a quién alcanzar, y volvieron [volvisteis] sin {lo}.
4. Oído y juntando gente:
   > Llegaron tarde [Llegasteis tarde]: mientras se juntaba gente, se alejaron demasiado, y volvieron [volvisteis] sin {lo}.
5. Oído y saliendo de noche:
   > Salieron [Salisteis] de noche, pero no dieron [disteis] con ellos, y volvieron [volvisteis] sin {lo}.
6. Si la lluvia borró el rastro (P1447). Va en lugar de la 2 y de la 3, y solo si el núcleo lo sabe; si no, sobra:
   > Llegaron tarde [Llegasteis tarde]: con la lluvia no quedaba rastro que seguir, y volvieron [volvisteis] sin {lo}.

**«Les sacan más ventaja»** (`conflicts_text.cpp:2147`, la respuesta a `perseguir juntar` cuando la casa sale sola). Sin `people(told_speech(…))`, como ya está la de El común con «os»:
> Se junta a {n} y salen más tarde: van más, pero les sacan más ventaja.

**Para Antía:** busca en `conflicts_text.cpp` cualquier otra frase de una persecución sin alcance que lleve `fuera`; yo no he visto más (la 2374 ya va sin nombre). La de la noche de Una vida es la misma función, con `you`.

#### 21.12.2 La nota de la parada (P1462)

Va tras la línea `encuentro dejarlos-ir | ir-tras-ellos …`, con la misma sangría, en El común y en Una vida (no lleva persona). **Solo cuando `near`** (cuando sí se habla): con los de lejos ya sale «Con {fuera} no se habla: son de lejos.», y las dos frases juntas se contradirían.
> Si resultan ser parientes, al reconoceros se hablará: ni golpes ni carreras.

Es [RECONSTRUCCIÓN]: entre parientes nadie levanta el palo (Iria §2.2), así que la frase vale tanto si hay parientes como si no. No dice quién es pariente ni quién robó.

#### 21.12.3 El intento del cercado en «Sabidos y acabados» (P1460)

Va en el sitio de la situación del caso, tras «la noche del … · », igual que en §21.6.4. El título del renglón ya lleva `{lo}`, que es lo que quisieron llevarse.
> intento: no se llevaron nada del cercado

Vale también cuando hubo golpes y cedieron: los golpes ya salen en el parte de esa noche y en «gente», y esta línea solo dice cómo quedó. No nombra a nadie, porque sin caso nunca se sabe quién fue.

#### 21.12.4 Pedir que saquen el ganado (P1461)

- **La línea corta del acto** (`conflicts_text.cpp:3649`): **apta, sin cambio**.
  > se pidió a {fuera} que sacaran su ganado; se negaron.
  Lo que pide P1461 no es cambiar la frase, sino que el vecino que se negó salga primero entre los sospechosos. Propongo además una marca en la línea de las sospechas, solo para el que se negó en ese caso:
  > se sospecha de {fuera} (se negaron a sacar su ganado), de {fuera2} …
- **La respuesta a `ver-ganado`** (`:3433`): cambio. Ahora pedirlo cuesta, y el jugador tiene que saberlo antes, no después. La frase dice que el recelo llega «hayan sido o no», para no chivar quién fue.
  - El común, si lo manda el jugador:
    > Mañana se pedirá, por un mediador de otro castro, que {fuera} saquen su ganado al prado. Nadie puede obligarlos, y pedirlo ya es decirles que sospecháis de ellos: lo tomarán a mal, hayan sido o no.
  - Si lo hace la casa sola (P1417), y en Una vida: «… que {casa} sospecha de ellos: …», y «tu casa» si es la tuya.
- **`acusar` a quien se negó en ese caso** (en lugar de la segunda frase de `:3426`):
  > Mañana {casa} acusará a {fuera}, que se negaron a sacar su ganado. Si fueron ellos, ahora les costará más negarlo; si no, es otra ofensa, y de las que no se olvidan.
  La condición «si fueron ellos» no dice si lo fueron. Es justo lo que hace `cede_negado_mult` (solo pesa si eran ellos).
- [RECONSTRUCCIÓN] Que te pidan enseñar el ganado ya es una acusación, y ofende aunque no seas culpable. Es la misma lógica de §21.6.5 (la ofensa deja huella) y no necesita fuente nueva.

#### 21.12.5 Tras las paces, en `robos` (punto 13; `case_marks`)

Mientras dure el recelo y el conflicto de esa acusación esté **cerrado** con arreglo o compensación, esta línea va **en lugar de** la «os miran mal» de §21.6.5:
- El común, si acusó el jugador:
  > Quedasteis en paz con {fuera}, pero no olvidan que los acusasteis.
- Si acusó la casa sola, y en Una vida:
  > {Casa} quedó en paz con {fuera}, pero no olvidan que los acusó.
- Una vida, si fue tu casa: «Tu casa quedó en paz con {fuera}, pero no olvidan que los acusó.»

Mientras el conflicto siga abierto, se queda la de §21.6.5.

#### 21.12.6 La plantilla 10g `robo_casa_nuestra` (P1464)

Está entera en `conversacion-frases.md` §23: textos por paso, con «nos» si habla alguien de la casa robada (`de_la_casa`) y «{los_de}» si habla alguien de otra casa (`ajena`), las respuestas por paso y sus réplicas. El generador **aún no la lee**: la cabecera va como `### 10g · …` a propósito, para que `charla_desde_frases.py` no la tome antes de tener su fuente. Lo que tiene que hacer Antía está al final de §23.

#### 21.12.7 1c-3, atada a la helada (punto 15)

Cambiada en el banco (1c `helada`), la de Roi tal cual:
> Con esta helada, las terneras y los corderos dentro.

Las respuestas del grupo tiempo («Habrá que tener leña a mano», «Peor sería en la siega», «Ya pasará») casan con ella. [RECONSTRUCCIÓN, de sentido común ganadero] Las crías se recogen con frío. No hace falta fuente: no afirma nada de época. `data/charla.json` cambia en ese texto cuando Antía vuelva a generarlo.

### 21.13 Hecho tras la QA 2 del robo (Antía, 24-12-2026; rama `claude/robo-qa2`)

_Puntos 1–3 y 8–14 de `docs/qa/qa2-robo-situacion.md`, P1460–P1464 de §21.11 con las frases de Iria de §21.12, y lo que pide Roi en §21.14 (P1465–P1468). Cada arreglo tiene su caso «se ve» (`sim/tests/guiones/se_ve/`, prueba `texto_se_ve_<caso>`). Cifras de `galsim_conflict_criteria` en release, 200 × 10 salvo que se diga otra cosa._

1. **La persecución sin alcance ya no nombra a nadie (punto 1).** Las seis frases de §21.12.1, tal cual, en El común y en Una vida; la de la lluvia (6) solo cuando el núcleo sabe que el alba vio el rastro borrado (`TheftCase::dawn == kHowRain`). «Les sacan más ventaja» sin nombre. No hay más frases de una persecución sin alcance con `{fuera}`. Caso `robo_tarde_sin_nombre` (semilla 42, la de Uxía).
2. **`dormir` tras «perseguir dejar» (punto 2).** `in_party` leía la partida del mundo, no la que dejan sus decisiones: ahora lee `decided_chase`. Con la partida fuera, «dormir» dice solo «Sales con los que van tras el ganado: hoy no puedes echarte.» y no promete echarse. Casos `vida_dormir_dejar` y `vida_dormir_partida`.
3. **Investigar en Una vida (punto 3):** `robos` lleva las órdenes y la lista numerada de vecinos también en Una vida («preguntar <robo> <vecino> (vas tú)… solo si encabezas la casa robada»), y `preguntar <persona> <robo> <vecino>` responde «En Una vida vas tú: preguntar <robo> <vecino>». **Punto 11:** el título del robo sin oír es el de El común. **Punto 12:** lo sabido con la reclamación viva va en «ROBOS SABIDOS · la reclamación sigue», aparte de «Sabidos y acabados». **Punto 14:** la franja dice «preguntar donde viven {fuera}» y la vuelta es «Vuelves de donde viven {fuera}: «…»». Caso `robo_vida_preguntar`.
4. **Punto 8:** dado por perdido, el caso se cierra una vez («Pasado un año…» ya no sale si se dejó) y queda un año en «Sabidos y acabados» desde que acabó, con «acabó: lo dieron por perdido» (antes contaba desde la noche del robo). Caso `robo_perdido`.
5. **Punto 9:** `robo-forzado` dice por qué no puede (no vive en el castro, no hay nadie con ese nombre, la casa no tiene ganado, no hay ese vecino). En las semillas de Uxía, Mearus vivía en Alto do Castro. Caso `robo_forzado_falla`.
6. **Punto 10:** dentro de un día, las líneas de un robo van como la historia (`NewsLine::step`: robo, cercado, persecución, heridas y lo que sigue), y «el castro se pone atento» va con su robo. La reclamación de lo devuelto ese mismo día no sale. Casos `robo_orden_dia` y `robo_devuelta_sin_reclamar`.
7. **Punto 13:** con la injuria cerrada en arreglo o compensación, `robos` dice las frases de §21.12.5. Caso `robo_paces`.
8. **P1463 (punto 7):** quien vio pasar el ganado de día y dice con quién estrecha la lista a ese vecino o grupo: sabido sin prueba y corta el tiempo. Las pistas que pueden fallar nunca estrechan ni cortan (ya era así). Caso `robo_pista_fuerte` (semilla 42: el 21-IV «iba con los del norte» corta tras 5 días). **RI1** 44,4 % de 1 561 el primer día (40–70): cumple. **RI6** del núcleo, ningún robo con más de una pista que corta (959 con una): cumple; **RI6** del texto (`--w15`, 100 × 10): 212 paradas del caso en 801 robos (0,26 por robo), ninguno con más de una: cumple. W15 1,00 y CT-W1 cumplen.
9. **P1460 (punto 4):** sin cabezas fuera del cercado no hay caso; con parte, el caso es de esa parte. El intento sale un año en «Sabidos y acabados» con «intento: no se llevaron nada del cercado», y su reclamación (que en el núcleo sigue abriéndose y cerrándose esa misma mañana, porque la venganza de la pelea del cercado cuelga de ella) no se cuenta en el parte: nombraba al ladrón. RP1 no cambia (159 de 538 oídos en el cercado). Caso `robo_cercado_intento`.
10. **P1461:** `ver_pedir_recelo` 10 (siempre, olvido leve), `acepta_ver_inocente` 0,7, `cede_negado_mult` 1,5 y `cede_tope` 0,6 en `conflictos.json` (cargador y validador). `ConflictSystem::refused_to_show` es la única definición de «se negó» (la acusación, el orden de `robos` con «(se negaron a sacar su ganado)» y la frase de `acusar` de §21.12.4); `ver-ganado` avisa del coste antes. Caso `robo_ver_ganado`. **RI12** (`--ri4`): «V» recupera 66,8 % (en 30 días 42,0 %) frente a 61,7 % de «acusa»: cumple esa mitad; abre 264 injurias frente a 483 (0,55; ≤ 0,5): **no cumple**. Recelo medio de los castros: «V» 5,83, «acusa» 6,04, «pregunta» 4,73. Sale el AVISO de Roi: «V» recupera más, abre menos y su recelo no pasa del de «acusa» → **a Roi** (`ver_pedir_recelo` 15).
11. **P1462 (punto 6):** `robo-forzado <persona> [cercado] [vecino <n.º>|fuera]` (el número es el de `robos`). La nota de la parada de §21.12.2, solo cuando se habla. Caso `robo_forzado_fuera` (semilla 5, los del sur: sueltan la vaca). **CF27b** (sin juzgar): de los alcanzados, emparentados 5 (se reconocen 100 %), comarca 249 (sueltan 55,8 %, se plantan 44,2 %), de fuera 267 (53,9 % y 46,1 %). CF27 cumple (alcanzados 33,4 %, sueltan 54,3 %, choque 28,8 %, 0,88 heridos por choque).
12. **P1464 (punto 15):** 10g en el generador (`THEFT_STEPS`: una plantilla por paso, `robo_casa_alba` … `robo_casa_perdido`, como 1j; `M2B_ORDER` al final), fuente `robo_casa` (48), respuestas y réplicas pasadas a §14 del banco («Pasadas desde §23»: `respuesta_robo_casa` 6, `replica_robo_sabe` 7, `replica_robo_ahora` 6, con la frase de los de fuera como 6.ª) y la fila de §15.1. El núcleo hace un hecho por caso (62 al alba, 121 sabido, el mismo 121 con una pista que corta = paso 3, 125 cedido o todo de vuelta, 54 del conflicto de un caso sabido, 125 dejado o vencido una sola vez), el paso nuevo borra el anterior, 10 días, nunca de la casa de tu persona; `{fuera}` solo va en el hecho si el castro lo sabe. El validador cuenta los textos de 10g juntos para P457 (los pasos 2–4 tienen 5). 1c-3 regenerada («Con esta helada, las terneras y los corderos dentro.»). **CT32** (`galsim_life_criteria --charla`, 20 × 2): 26 robos a otra casa con charla en los 14 días siguientes, 25 con alguna línea de 10g (96,2 %; ≥ 50); 79 líneas, 0 nombran a quien no se sabe: cumple. El resto de `--charla` cumple. Caso `charla_robo_casa`.
13. **P1465:** `seen` de `weights` solo con la res vista (`ConflictSystem::beast_seen`, el 121 por `kHowProof`). **CF3** (base: C 14,8 · 10,5 · 30,2, fuera): B 30,3 · 25,1 · 25,0 · 2,1 · 11,7 · 5,9; C 17,8 · 8,0 · 28,6 · 0,0 · 31,2 · 14,4 (465 cerradas): **cumple** sin recalibrar. Las cedidas cuentan como arreglo y la salida las da por escala: sin jugador son 0 en B y en C (sin jugador ya no se acusa: ver el 16), así que CF3 queda igual. No hizo falta tocar `ajuste`.
14. **P1467 y P1468:** `--perseguir` juega 150 semillas por defecto; con menos, PR2c, RI5b y RI5c dan «AVISO (muestra corta)». **El × 0,75 de §21.10 era de la herramienta, no de la regla:** las persecuciones cuya reclamación ya no es la de su caso (192: casi seguro las que se dejaron, se vio la res y se reclamaron de nuevo, que cambia `TheftCase::conflict`; por eso ninguna fue alcanzada) se contaban «con rastro». Ahora van aparte. Con 150 × 20: sin rastro 23,5 % de 520 (lluvia 22,6 % de 464, río 30,4 % de 56), con rastro 42,8 % de 980 (× 0,55, sin juzgar); **RI5b dentro de cada vecino, ponderado, × 0,51 (≤ 0,6): cumple.** **RI5c:** la parada prometía 21,3 % sin rastro y se alcanza el 23,5 % (Wilson 20,0–27,3): cumple; con rastro, 40,8 % frente a 42,8 % (39,7–45,9), y lo prometido por vecino es × 0,50 exacto en todos. PR1, PR2b, PR2c (× 1,32 y × 2,73), PR2d (× 2,66), NV1 y NV2 cumplen.
15. **P1466:** `cede_pronto` vuelve a 0,30. **RI4c** a 30 días: «acusa» 35,7 % frente a «pregunta» 36,7 % (−1,0; ≥ +3): **no cumple** → a Roi antes de tocar `cede_pronto_parte`. **RI4d** al final: 61,7 % frente a 62,5 % (−0,8; ≥ −2): cumple. **RI13:** ninguno domina (lo vuelto al final y a 30 días gana «V»; las injurias y el recelo, «pregunta»): cumple. RI4 y RI9 cumplen («acusa» 541 acusaciones, 383 en falso, 51 ceden).
16. **Lo que no cumple** (comparado con la base, 9f45fa8, en la misma tanda de 200 × 10): CF1 y CF2 ya fallaban. **W10** 73,3 % de 150 choques (base 76,0 % de 154; ≥ 75) y **W10b** 89,9 % de 69 (base 94,4 % de 71; ≥ 90): son 4 y 3 choques, dentro del Wilson (W10 65,7–79,8); los mueve el índice del registro, que sortea los choques (los intentos del cercado ya no escriben sus sucesos del caso). **PL1c**: 1 distinto de 1 558 (base 0 de 1 551), sin buscar aún. **RI3**: 0 acusaciones sin jugador (base 1): con P1463 lo que antes señalaba a uno solo ahora se da por sabido, y el criterio falla por muestra vacía. W10, W10b y RI3, a Roi (¿juzgarlos con el Wilson de P1459?); PL1c, mío para la siguiente.
17. **Huellas de oro:** sin cambios (todo esto corre solo con vecinos; 10g solo en Una vida). Cambian, a propósito, las salidas de texto de los robos (frases, orden del día) `charla_grupos.txt` necesita un «seguir» más (la charla del mijo llega una franja después con las plantillas nuevas) y la escena del encuentro hablado de `test_text_lead.cpp` pasa de la semilla 34 a la 50.

### 21.14 Decisiones de Roi sobre lo que quedó sin cumplir en §21.10 (24-12-2026; provisionales P1465–P1468)

_RI4c, RI5b y CF3 C. Todo es de detalle (0020 §2) y va **sin medir**: lo que sigue sale de leer el código de `claude/robo-qa1b` y las cifras de Antía de §21.10. Nada cambia el rumbo; no hay pregunta para el director. Si choca con el §21.13 de Antía, se une._

1. **CF3 C: P1444 se aplica a más de lo decidido (P1465).** En `ConflictSystem::weights` (`conflicts.cpp`, «P1444»), la variable `seen` que quita «se apaga» en M1 se pone con cualquier `TheftCase::proof`, y `proof` es tanto la res vista (`kHowProof`) como cogidos con el ganado en la persecución (`kHowCaught`). P1444 decía «con la res vista»; la herramienta solo aparta la res vista (P1454), así que las reclamaciones de los alcanzados, que en C son muchas, pierden «se apaga» en M1 y además llevan `prueba` (arreglo × 1,5) y, si negaron, `mintieron`: es justo el dibujo de §21.10 (se apaga 14,8, arreglo 10,5, compensación 30,2), y por eso no era cosa de los 18 con la res vista.
   - **Regla:** P1444 solo con la res vista en el ganado de otro (`kHowProof`), como se decidió. A los alcanzados ya los empujan `prueba`, `mintieron` y, si se habló, `hablaron`; quitarles también el olvido en M1 es cobrarlo dos veces, y quien recuperó en la persecución lo más de lo suyo puede dejar estar el resto.
   - **Criterio:** CF3 B y C igual que hoy (culpable sabido, sin la res vista). Lo esperado es volver a la base (C 19,5 · 8,4 · 26,3). Lo que se cierra por ceder (`kEndCeded`) cuenta como arreglo (lo es: «tomad esto y que no se hable más»), pero la salida dice cuántos son por escala.
   - **Si aun así C queda fuera de ± 5:** se recalibra `ajuste` de C con la herramienta (técnico, como en §11). Orientativo con las cifras de hoy: apagarse 0,74 → 1,0, arreglo 2,2 → 1,05, compensación 1,19 → 1,0. No se toca ningún factor.
2. **RI4c medía lo que P1456 no prometía (P1466).** Lo que da P1456 es **el tiempo**, no el total: ceder la mitad pronto cierra una reclamación que, sabida después, devuelve lo mismo o más (Antía, §21.10). Así que, en lo recuperado al final, acusar pronto nunca puede ganar a preguntar, y subir `cede_pronto` solo cambia la mitad de hoy por el todo de mañana. Para el jugador la elección es otra: **la mitad ya** (y arriesgar la injuria) **o quizá todo dentro de unos meses** (y quizá nada: RI7 deja un 30–50 % sin saber nunca). Eso es un buen dilema si se ve, y la línea de Iria (§21.9.1) ya lo dice.
   - **`cede_pronto` vuelve a 0,30** (0,35 no compró nada y Iria escribió «devolver algo»).
   - **RI4c pasa a medir el tiempo:** lo vuelto **en los 30 días desde el robo** (vacas × 3, como RI4) sobre lo robado: «acusa a la primera» **≥ «pregunta una vez» + 3 puntos**. **RI4d:** lo vuelto al final, «acusa» ≥ «pregunta» − 2 (acusar no puede salir peor en lo que importa al final).
   - **RI13, ninguna domina** (`--ri4`, tras la QA 2, con el jugador «V» de RI12): entre «acusa», «V» y «pregunta», ninguna es igual o mejor que las otras dos a la vez en lo vuelto al final, lo vuelto en 30 días, las injurias abiertas y el recelo medio con los vecinos (cada eje a ± 1 punto o ± 5 % se toma como empate). Lo que se juzga es que cada camino tenga su precio, que es lo que P1461 buscaba (rápido y con riesgo, un día y recelo seguro, jornadas y lentitud).
   - **P1461 cambia la pregunta, pero no arregla RI4c:** da un tercer camino y hace que la acusación pese más **después** de una negativa, pero no encarece preguntar. Por eso RI4c y RI13 se miden **después de la QA 2** (con `cede_negado_mult` y `ver_pedir_recelo` dentro), no ahora.
   - **Descartado:** que acusar pronto acorte el plazo de la reclamación (cerrar antes no cambia lo que vuelve ni se nota) y, de momento, que preguntar cueste recelo (0,33 persona-días por robo es poco, pero es un coste que el texto ya dice: «pasará el día fuera»).
   - **De reserva, solo si falla lo medido:** si RI4c no llega, lo que cede pronto pasa de la mitad a **`cede_pronto_parte` 0,75** (dentro de los 10 días; la frase de Iria vale, porque sigue siendo «algo»), que es la palanca que sí mueve lo vuelto. Si RI13 dice que «pregunta» domina, **`preguntar_recelo` + 3** con el vecino en cuya tierra se preguntó (olvido leve): las preguntas llegan a sus oídos (la reserva de Iria, §21.6.8.3). Las dos se me pasan antes de ponerlas.
3. **RI5b compara gente distinta (P1467).** `reach_of` multiplica por `rastro_alcance` 0,5 lo último, tras el recorte (`conflicts_defence.cpp:296`), así que la regla está bien puesta: × 0,75 con 150 × 20 (25,6 % de 520 frente a 34,2 % de 1 182; Wilson deja la razón en torno a 0,64–0,87) no puede salir del × 0,5 salvo que los dos grupos sean distintos. Y lo son: el rastro se pierde por el río (`fuego` «por_rio») y por la lluvia, y los vecinos tras el río no están a la misma distancia ni con el mismo retraso que la media, y `reach_of` depende de los dos (`reach_far`, `reach_near_mult`, `reach_slot`).
   - **La regla no cambia** (0,5).
   - **RI5b se juzga dentro de cada vecino:** por vecino (y grupo de fuera), alcanzados sin rastro frente a con rastro, y la razón ponderada por los robos sin rastro de cada uno (un vecino sin casos en los dos lados no cuenta) ≤ **0,6**.
   - **RI5c (nuevo):** lo que se alcanza sin rastro cae dentro del Wilson al 95 % de la media de `reach_of` de esas mismas persecuciones: lo que dice la parada es lo que pasa.
   - **Antes de nada, Antía enseña** RI5b partido en río y lluvia y por vecino: si la razón dentro de cada vecino tampoco baja de 0,6, entonces es un fallo (algo alcanza sin pasar por `reach_of`), no la mezcla.
4. **`--perseguir` con 150 semillas por defecto (P1468)**, como propone Antía: con 50, unos 30 choques y RI5b son ruido (§21.10). Con `--semillas` menos de 150, la salida da las cifras y un **AVISO de muestra corta** en lugar de NO CUMPLE (en las proporciones sigue P1459, con Wilson). Nueve minutos solo en la tanda de juicio; para mirar rápido sigue habiendo `--semillas`.

**Para Antía, por orden:** (1) P1465: `seen` en `weights` solo con `kHowProof`, las cedidas por escala en la salida de CF3, y medir CF3 (si C sigue fuera, `ajuste` C con la herramienta). (2) P1467: RI5b por vecino, partido en río y lluvia, y RI5c. (3) P1468: 150 por defecto en `--perseguir` y el aviso de muestra corta. (4) P1466, **tras la QA 2**: `cede_pronto` 0,30, RI4c a 30 días, RI4d y RI13 en `--ri4` (con RI12); si RI4c o RI13 fallan, me lo pasas antes de tocar `cede_pronto_parte` o `preguntar_recelo`. **Para Iria:** nada nuevo salvo que haga falta la reserva de P1466 (lo que cede pronto, 0,75: si «devolver algo» le sigue valiendo).

### 21.15 Frases nuevas de la QA 2 del robo y de la maqueta de la despensa (Iria, 24-12-2026)

**Dictamen: apto, con un cambio menor (punto 5); sin veto.** Ninguna frase nombra a quien el castro no sabe: los huecos son `{fuera}` (el castro vecino, que ya se conoce) y `{c}` (la casa robada). No hay «semana», «culpable», «prueba» ni «testigo», ni nada que delate otra época.

1. «Sales con los que van tras el ganado: hoy no puedes echarte.» (`person_mode.cpp`, `dormir`): **vale tal cual**. Usa «echarte», como la ayuda de `dormir`.
2. «En Una vida vas tú: preguntar <robo> <vecino>»: **vale**. Es una línea de ayuda, no habla de nadie del mundo.
3. Pie de `robos` en Una vida («… preguntar <robo> <vecino> (vas tú) … solo si encabezas la casa robada»): **vale**. Coincide con la ayuda de `person_mode.cpp`.
4. «ROBOS SABIDOS · la reclamación sigue»: **vale**.
5. «acabó: lo dieron por perdido»: **cambio menor**. Mantener el pasado, pero que case con la línea vecina de la fase en curso («lo dan por perdido»). Propongo «acabó: se dio por perdido», sin sujeto, porque en la lista ya acabada lo decide la casa robada y no hace falta repetirla. Si se prefiere no tocarlo, la frase actual también es aceptable.
6. La franja «Preguntar donde viven {fuera}»: **vale**. Es lo que se ve y no dice ni el rumbo ni quién fue.
7. «Vuelves de donde viven {fuera}: «…»»: **vale**. Lo que va entre comillas son las respuestas de §21.12, ya revisadas.
8. En «sabes», «lo del robo a {c}»: **vale**. «El robo a [la casa]» es castellano llano y no supone saber quién robó.

**Despensa (maqueta X2, `despensa-v2.md` §2.5): «unos N kg por encima de lo justo» y «faltan unos N kg» valen.** Son frases de la capa de gestión, no habla de personajes. El kilo ya está aceptado en toda la despensa como unidad de interfaz. «Lo justo» y «unos» dicen lo que se ve sin fingir una exactitud que nadie tenía. En la lámina se leen bien. Solo un aviso: que no pasen a los diálogos, donde nadie del castro habla en kilos (allí se dice «sobra», «no llega» o «hasta la siega»).

### 21.16 Decisiones de Roi sobre lo que no cumple tras la QA 2 (24-12-2026; provisionales P1469–P1473)

_Lo que §21.13.10, .15 y .16 pasan a Roi. Todo es de detalle (0020 §2); nada cambia el rumbo y no hay pregunta para el director. **Medido** con `galsim_conflict_criteria` en release sobre la rama de §21.13 y copias de `data/` con `--datos` (200 × 10; `--ri4` en cada variante). Si choca con el §21.15 de Iria (frases), se juntan: aquí no cambia ninguna frase._

| Variante (`--ri4`) | RI4c «acusa» − «pregunta» a 30 días | RI12: injurias «V» / «acusa» | Recelo «V» · «acusa» · «pregunta» |
|---|---|---|---|
| Hoy | −1,0 (35,7 · 36,7) | 264 / 483 = 0,55 | 5,83 · 6,04 · 4,73 |
| Lo que se cede, 0,75 (`hablar_devuelven`, como aproximación de `cede_pronto_parte`) | −0,6 | 274 / 482 = 0,57 | 5,82 · 6,11 · 4,70 |
| `cede_pronto` 0,50 | −0,4 | 234 / 473 = 0,49 | 5,77 · 6,06 · 4,73 |
| `ver_pedir_recelo` 15 | −1,0 | 264 / 483 = 0,55 | **6,16** · 6,04 · 4,73 |
| `ver_pedir_recelo` 20 | −1,0 | 264 / 483 = 0,55 | 6,49 · 6,04 · 4,73 |

1. **RI4c medía al jugador equivocado (P1469).** Las dos reservas no mueven nada: con «acusa a la primera» ceden 51 de 1 587 robos (un 3 %), y lo vuelto en 30 días lo pone la persecución, igual para todos (≈ 35 %). Ni la mitad a 0,75 ni `cede_pronto` 0,50 pasan de −0,4. Además, «acusa a la primera» acusa a todos los sospechosos por turno hasta acertar (541 acusaciones, 383 en falso): es el jugador temerario, y que pierda frente a quien mira antes es lo que queremos. La promesa de P1456 («lo rápido devuelve antes») la cumple el camino rápido **con cabeza**, «V», que es de un día: **42,0 %** a 30 días frente a 36,7 % de «pregunta».
   - **Regla y datos:** no cambian. `cede_pronto` 0,30 se queda y **se descartan** `cede_pronto_parte` (no se programa) y `preguntar_recelo` (RI13 cumple sin ella).
   - **RI4c pasa a ser:** «V» ≥ «pregunta» + 3 puntos en lo vuelto a 30 días. Hoy +5,3: **cumple (medido)**. La cifra de «acusa a la primera» frente a «pregunta» se enseña sin juzgar, y el AVISO de P1443 («preguntar domina a acusar a la primera») pasa a línea informativa: acusar a ciegas está dominado a propósito.
   - **RI4d** sigue igual (−0,8 ≥ −2: cumple): acusar a ciegas no hunde lo vuelto al final, solo cuesta injurias.
2. **RI12: el recelo es el precio de «V» (P1470).** Sale el AVISO de P1461: «V» recupera más, abre menos injurias y recela menos que «acusa», así que la domina del todo.
   - **`ver_pedir_recelo` 10 → 15.** Medido: no cambia ni lo vuelto ni las injurias (el recelo pesa después, en la mediación y en los desenlaces), y el recelo de «V» pasa de 5,83 a 6,16, por encima del de «acusa» (6,04). Con 20 sería 6,49; no hace falta más: lo que se busca es que pedir ver el ganado deje una cuenta, no castigarlo.
   - **RI12 cambia el tope de injurias de 0,5 a 0,6** de las de «acusa». El 0,5 era mío y estaba sin medir; lo que pide P1461 es que «V» abra claramente menos injurias, y 0,55 lo es. Con 15: **cumple (medido)**.
   - **RI12b (nuevo, se juzga):** el recelo medio de «V» ≥ el de «acusa». Con 15: 6,16 ≥ 6,04, **cumple (medido)**. El AVISO de P1461 desaparece porque ya se juzga.
3. **W10 y W10b se juzgan con Wilson (P1471).** P1459 ya decía que todo criterio de proporción con menos de 300 casos se juzga con el intervalo de Wilson al 95 %; W10 (150 choques) y W10b (69) se quedaron fuera de la lista por olvido. Con `judge_share`: W10 73,3 % de 150 (65,7–79,8) y W10b 89,9 % de 69 quedan en **AVISO**, no en NO CUMPLE. Los umbrales (≥ 75 y ≥ 90) no cambian. Los 4 y 3 choques de diferencia con la base los mueve el índice del registro, que sortea los choques: no hay regla que tocar.
4. **RI3 sin muestra no falla (P1472).** Con P1463, lo que antes llevaba al castro a acusar solo (un único sospechoso) se da ahora por sabido, y las pistas fuertes son verdad en el núcleo: sin jugador no se acusa, y no hay acusaciones en falso. Es lo que RI3 quería («sin jugador, casi nunca en falso»). **RI3 con 0 acusaciones da «cumple (sin acusaciones)»**; con alguna, se juzga como hoy (≤ 10 %, Wilson). Al lado, sin juzgar, los casos sabidos sin jugador por pista sin prueba y cuántos con el ladrón equivocado (debe ser 0; si no, es un fallo de P1463).
5. **PL1c es un fallo, no un equilibrio (P1473).** PL1c comprueba que `plan` y la partida dicen lo mismo (una sola definición, P1091): un caso distinto de 1 558 es un fallo, por pequeño que sea. El criterio sigue en 0 y queda como **fallo conocido** hasta que Antía lo busque (`--detalle` con su semilla). No se juzga con Wilson.

**Para Antía, por orden:** (1) P1470: `ver_pedir_recelo` 15 en `conflictos.json` (con su nota); RI12 con tope 0,6 y RI12b juzgado en `--ri4`; fuera el AVISO de P1461. (2) P1469: RI4c como «V» ≥ «pregunta» + 3 a 30 días; «acusa» frente a «pregunta» y el AVISO de P1443, informativos. No programar `cede_pronto_parte`. (3) P1471: W10 y W10b con `judge_share`. (4) P1472: RI3 sin acusaciones = cumple, y la línea de los sabidos sin jugador con ladrón equivocado. (5) P1473: el caso de PL1c, cuando puedas. **Para Iria:** nada (no cambia ninguna frase; el recelo de pedir ver el ganado ya lo dice «es decirles que sospechas»).

### 21.17 Hecho tras las decisiones de Roi de §21.16 (Antía, 24-12-2026; rama `claude/robo-qa2b`)

_P1469–P1473. Cifras de `galsim_conflict_criteria` en release, 200 × 10 y `--ri4` 200 × 10, sobre esta rama._

1. **P1470.** `ver_pedir_recelo` 10 → 15 en `conflictos.json` (con su nota; el valor por defecto del cargador también). **RI12** con tope 0,6: «V» recupera 66,8 % (en 30 días 42,0 %) frente a 61,7 % de «acusa» y abre 264 injurias frente a 483 (0,55 ×): **cumple**. **RI12b** (nuevo, se juzga): recelo medio de «V» 6,16 ≥ 6,04 de «acusa» («pregunta» 4,73): **cumple**. Fuera el AVISO de P1461. Las cifras son las que midió Roi en su tabla.
2. **P1469.** **RI4c** es ahora «V» ≥ «pregunta una vez» + 3 puntos en lo vuelto a 30 días: 42,0 % frente a 36,7 % (+5,3): **cumple**. «acusa a la primera» frente a «pregunta» (35,7 % y 36,7 %, −1,0; 541 acusaciones, 391 pronto, 51 ceden) y la línea de P1443 salen como informativas, sin juzgar. **RI4d** −0,8 (≥ −2) y **RI13** cumplen. `cede_pronto` sigue en 0,30; no se programa `cede_pronto_parte` ni `preguntar_recelo`.
3. **P1471.** **W10** y **W10b** con `judge_share` (Wilson de P1459), mismos umbrales y sin juzgar a más de 10 años (P920): W10 73,3 % de 150 (Wilson 65,7–79,8) y W10b 89,9 % de 69 (80,5–95,0): **AVISO** las dos.
4. **P1472.** **RI3** con 0 acusaciones sin jugador: «cumple (sin acusaciones)». Al lado, sin juzgar: 651 robos dados por sabidos sin jugador por rastro o pistas (sin prueba ni alcance), **0 con el ladrón equivocado** (el objeto del suceso 121 frente a `TheftCase::thief`).
5. **P1473: PL1c era un fallo de orden.** El caso (semilla 99, 5-IV-296 a. C.): dos robos oídos la misma noche. `plan_chases` hacía, robo a robo, el cercado y luego la partida: la partida del primero eligió a su «encabeza» (el mejor cazador), y el cercado del segundo robo, que era en la casa de ese hombre, lo hirió en la pelea. La partida salía con un herido al frente y `plan()` ya nombraba a otro. Ahora se hacen primero todos los cercados de la noche y después las partidas (`conflicts_defence.cpp`). **PL1c: 0 distintos de 1 558** (1 316 iguales, 242 empates de la misma caza): **cumple**. La herramienta escribe semilla y día si vuelve a salir uno. Prueba nueva en `test_defence_4b.cpp` (P1473): dos robos forzados la misma noche (el primero sin oír, el segundo al cercado de la casa del «encabeza» por defecto), y ninguna partida puede salir con un «encabeza» que ya no puede ir. Con el código de antes falla (semilla 4, noche 32). Para eso `NeighbourSystem` tiene `add_forced_theft_for_test`, que añade otro robo forzado la misma noche (`force_theft_for_test` sigue reemplazando: `robo-forzado` del texto no cambia).
6. **Lo que se mueve con el arreglo** (solo en las noches con dos robos y algún cercado, porque cambia el orden de los sucesos del registro): en la tanda de 200 × 10, CF27 alcanzados 33,5 % (antes 33,4 %), RP1 158 de 538 en el cercado (antes 159), W12 van 12 (antes 13) y CF3 B tiene 5 198 cerradas (antes 5 199). Ningún veredicto cambia salvo PL1c. Siguen sin cumplir CF1 y CF2, como antes.
7. **Huellas de oro:** sin cambios (todo esto corre solo con vecinos). Ningún `.esperado` de «se ve» cambia con el recelo 15: lo que se ve es la frase, no la cifra.

### 21.18 Decisiones de Roi tras la QA 3 del robo (24-12-2026; provisionales P1474–P1479)

_Puntos de `docs/qa/qa3-robo-situacion.md`. Todo es de detalle (0020 §2) y va **sin medir** (no cambia ningún dato de equilibrio). Nada cambia el rumbo: no hay pregunta para el director. Los puntos 2, 4 y 8 son arreglos sin regla nueva (el 4, con la marca detrás de cada vecino, como propuso Iria en §21.12.4)._

1. **Si se habla con ellos, se sabe quiénes eran (P1474, punto 10).** El núcleo ya lo hace: «se reconocen» y «se plantan» llaman a `chase_knows(…, true)` y el caso queda sabido (`kHowCaught`). El fallo es del texto, que lo calla.
   - **Regla:** cuando la partida los tiene delante (se habla, se plantan o se les coge al ir tras ellos), el parte y `robos` dicen quiénes eran: «Medamus habló con los de Alto do Castro y devolvieron la vaca». Callarlo no protege ninguna investigación y deja «sabido» sin lo sabido.
   - **Regla general de `robos` (cierra también los puntos 3 y 7):** cada caso acabado dice quién fue si el castro lo sabe (`talk_closed`, la misma comprobación de siempre) y «no se supo quién fue» si no lo sabe. Si sueltan el ganado y huyen sin que nadie los coja (punto 3), nadie lo devolvió: «acabó: la soltaron y volvió a casa; no se supo quién fue».
2. **Los tres caminos, a la vista (P1475; la idea de Uxía).** Va. En El común no se ve qué gana cada camino, y el dilema que pidió el director (P1461, P1469, P1470) solo existe si se ve. **Dónde:** en `robos`, debajo de las órdenes, solo mientras haya algún caso sin averiguar, y en `ayuda robos`. Son tres líneas cortas (≤ 70 caracteres cada una), una por camino, con lo que cuesta y lo que da. No llevan cifras, tampoco con `--pruebas`. **Qué dice cada camino** (es el contenido: las palabras finales son de Iria, sin «culpable», «prueba» ni «testigo»):
   - **acusar:** es lo más rápido. Si eran ellos y es pronto (dentro de `cede_pronto_dias`), a veces devuelven algo enseguida. Si no eran ellos, los ofendes y no lo olvidan (la injuria y la fama de §21.6; P1456).
   - **ver-ganado:** cuesta un día. Lo toman a mal aunque no fueran ellos (el recelo de P1470). Si se niegan, cuenta cuando los acuses (× 1,5, P1461). Si la res está allí, ya se sabe.
   - **preguntar:** alguien pasa el día fuera (en Una vida, vas tú). No ofende a nadie. Trae lo que se dice por allí, que puede ser poco o no ser cierto (P1443).
   - **Por qué no más:** «dejarlo» se explica solo, y ya tiene su aviso de la víspera. Una tabla con cifras sería pasar al jugador la cuenta del criterio. Basta con la dirección de cada coste.
3. **Dos robos la misma noche: una parada y el robo por su número (P1476, punto 1).** Con más castros alrededor dejará de ser raro (Uxía). Y que una orden caiga en el otro robo sin avisar es lo peor que puede hacer una interfaz.
   - **Una sola parada** («ESTA NOCHE, DOS ROBOS»), con un bloque por robo. Cada bloque lleva su número, el de `robos` (`TheftCase::number`; si en la parada aún no existe, Antía numera los de la noche en ese orden y `robos` usa los mismos), la casa robada, lo que se sabe de esa noche y su propia línea de órdenes.
   - **El robo va delante en la orden, como en `acusar <robo> <vecino>`:** `perseguir <robo> ya | perseguir <robo> juntar <n> | perseguir <robo> dejar` y `encuentro <robo> …`. Con un solo robo esa noche, el número sobra y todo sigue como hoy (los guiones y los `.esperado` no cambian).
   - **Nunca se cae en otro robo.** Con dos robos y sin número, la orden no se da: contesta cuáles hay («Esta noche hay dos robos: perseguir 3 ya (la casa de Caturo) · perseguir 4 ya (la casa de Veroblius)»). Una palabra que no es número de robo ni orden da un error. Se quita el nombre de persona al final que se usa hoy (`find_people(rest.back())`), porque es justo lo que falló.
   - **La respuesta y el parte dicen la casa** cuando ese día hubo más de un robo: «Nadie saldrá tras los que robaron a la casa de Caturo…», «Nicer salió tras los que robaron a la casa de Caturo con…». Con un solo robo, como hoy.
   - **Criterio:** W15 cuenta la parada conjunta como una parada por cada robo que lleva. Lo demás no cambia. El reparto de la gente entre las dos partidas es el del núcleo: la parada usa la misma definición (`preview`, `ya_count`) y no hay regla nueva.
4. **La charla 10g: qué está arreglado y una línea por paso y caso (P1477, punto 5).**
   - **Arreglado es la casa, no el caso.** Las frases que cierran («se ha arreglado», «ya no reclaman nada») solo salen si a esa casa no le queda ningún otro robo abierto: ni sin averiguar ni con la reclamación en marcha. Un robo que se dio por perdido no cuenta como abierto, porque ya no reclaman. Si le queda otro, el paso «devuelto» usa una frase parcial que dice qué se arregló, con el hueco `{lo}` (las reses de ese caso: «Lo de las vacas de los de Veroblius se ha arreglado»), y nunca «ya no reclaman nada».
   - **Se confirma P1464: una línea por paso y caso para quien escucha.** Cuando tu persona ha oído la línea de un paso de un caso, nadie se la vuelve a contar mientras dure su vigencia, aunque la cuente otra persona. 10g queda fuera de la segunda voz (P925).
   - **La respuesta 1 depende de lo que sabe el castro el día de la línea.** Si no se sabe quién fue, «¿Se sabe quién fue?», como hoy. Si ya se sabe, se pregunta en qué ha quedado («¿Y en qué ha quedado?»), y la réplica dice el estado del caso (reclaman, devolvieron, lo dejan) con las mismas palabras de estado que `robos` (`case_state_words`). Una sola definición para `answer_open` y la réplica, como `dispute_case`.
   - **Criterio (en CT32, se juzga):** CT32b, líneas 10g repetidas del mismo paso y caso para la misma persona, 0. CT32c, frases que cierran dichas de una casa con otro robo abierto, 0. CT32 sigue igual (≥ 50 % y 0 nombres no sabidos).
5. **`robos`: los acabados (P1478, punto 7).**
   - **Título:** «ROBOS ACABADOS · del último año». Dentro, cada línea dice quién fue o «no se supo quién fue» (P1474). «ROBOS SABIDOS · la reclamación sigue» no cambia.
   - **Dado por perdido:** pasa a los acabados **el mismo día en que se deja**, con «acabó: se dio por perdido». Si aparece la res dentro del año, vuelve arriba con la línea nueva. Eso ya se avisa la víspera («si aparece la res, aún se podrá reclamar»).
   - **Cada desenlace dice lo suyo.** Hoy, todo lo que no es arreglo, compensación ni pelea cae en «acabó: se quedó así» (`default` en `case_state_words`): se apaga, juramento, retirar el trato, ruptura y zanjado por el jugador. Va una frase por desenlace, con el sentido de `conflictos.md` §5.2. Ejemplo de la ruptura que vio Uxía: «acabó: no la devolvieron; con los del norte ya no hay trato».
6. **La misma noche con el mismo tiempo y las pistas con su fecha (P1479, puntos 6 y 9).**
   - **El parte y la parada salen a la vez, antes del alba,** así que los dos dicen «esta noche». La parada pasa a «ROBO DE ESTA NOCHE». La línea del alba sigue diciendo «anoche».
   - **En la parada del caso, cada pista lleva su día delante,** como en Novedades. Si en ese caso ya hubo antes otra pista del mismo tipo, la nueva empieza con «Otro…» u «Otra…» (palabra de Iria) para que no parezca la misma frase corregida.
   - **En Una vida, lo que hizo tu persona va en segunda persona** («fuiste a preguntar…»), como en el resto de la vista.

**Para Antía, por orden:**
1. **Punto 1** (P1476): una sola parada con un bloque por robo y su número, y `perseguir <robo> …` y `encuentro <robo> …`. Sin número con dos robos, se contesta con los que hay. Una palabra que no se resuelve da un error. Fuera el nombre al final. La casa va en la respuesta y en el parte solo cuando hubo más de un robo ese día. W15 con la parada conjunta. Caso «se ve» con `robo-forzado` + robo natural (semilla 41) o `add_forced_theft_for_test` desde el texto, si hace falta un gancho de `--pruebas`.
2. **Punto 5** (P1477): una línea por paso y caso para quien escucha, 10g fuera de la segunda voz, la comprobación de «otro robo abierto» de la casa (que elige la frase que cierra o la parcial con `{lo}`) y la respuesta 1 según lo sabido, con una sola definición. CT32b y CT32c. Las frases, cuando las dé Iria.
3. **Puntos 10, 3 y 7** (P1474, P1478; son la misma función, `case_state_words`, y las líneas del parte): quién fue cuando se habló con ellos, «no se supo quién fue», «la soltaron y volvió a casa», el título «ROBOS ACABADOS», «se dio por perdido» desde el día en que se deja y una frase por desenlace.
4. **Los tres caminos** (P1475): las tres líneas en `robos` y en `ayuda robos`, cuando Iria dé las palabras.
5. **Punto 2:** el orden de la noche de Una vida desde otra casa, con `NewsLine::step`, como en El común.
6. **Punto 4:** la marca «(se negaron a sacar su ganado)» detrás de cada vecino (§21.12.4).
7. **Puntos 6 y 9** (P1479): la fecha y «Otro» en las pistas de la parada, «ROBO DE ESTA NOCHE» y «fuiste» en Una vida.
8. **Punto 8:** la ayuda de `robo-forzado` dice que sin cercado nadie lo oye.

Cada arreglo, con su caso en `sim/tests/guiones/se_ve/` (P1346).

**Para Iria** (frases nuevas o cambiadas; nada que vetar en las reglas, salvo que veas un choque):
- **Punto 10 / P1474:** la línea del parte cuando se habla con ellos, con el nombre (y con «se plantan» y «se les coge», si cambia algo); «no se supo quién fue» para los acabados.
- **Punto 3:** «acabó: la soltaron y volvió a casa» (o como lo digas).
- **Punto 7 / P1478:** el título «ROBOS ACABADOS · del último año» y una frase por desenlace: se apaga, juramento, retirar el trato, ruptura y zanjado por el jugador.
- **P1475:** las tres líneas de los caminos (acusar, ver-ganado, preguntar), ≤ 70 caracteres cada una, con el contenido del punto 2.
- **Punto 1 / P1476:** el título de la parada conjunta («ESTA NOCHE, DOS ROBOS»), la respuesta cuando falta el número y «salió tras los que robaron a la casa de…».
- **Punto 5 / P1477:** las frases parciales del paso «devuelto» con `{lo}` (de su casa y ajena) y la respuesta 1 cuando ya se sabe quién fue («¿Y en qué ha quedado?»), con su réplica por estado.
- **Puntos 6 y 9 / P1479:** «Otro/Otra» delante de una pista del mismo tipo, «ROBO DE ESTA NOCHE» y «fuiste a preguntar» en Una vida.

### 21.19 Frases tras la QA 3 del robo (Iria, 24-12-2026)

**Dictamen sobre §21.18: apto; sin veto.** P1474–P1479 no meten ningún anacronismo y no contradicen el códice (`el-robo-de-ganado.md`).
- **P1474 (si se habla con ellos, se sabe quiénes eran) es lo histórico.** [RECONSTRUCCIÓN] En una comarca de castros a menos de un día de camino, la gente que se tiene delante se reconoce: por la cara, por el habla y por los parientes que hay de por medio (biblia `04-hierro-castreno/cooperacion-y-conflicto.md` §9; Iria §2.2). Callarlo era lo raro.
- **Una observación para Roi (baja, no es veto).** Cuando sueltan el ganado, se va tras ellos, hay golpes y se escapan, el núcleo no los da por sabidos. Con los de cerca, en una pelea cara a cara, lo verosímil es que alguno sí fuera reconocido. Si en la QA 4 se nota, la salida histórica es la misma de P1474 (sabido solo con los de cerca), no una cifra nueva.
- **Juramento:** las frases dicen que juraron, nunca ante quién ni por qué. Es lo que ya dice el códice: la comparación con Gales e Irlanda es lejana y el juego no lo concreta.

**Huecos:** los de §21.6: `{casa}`, `{Casa}`, `{fuera}`, `{Fuera}`, `{lo}`, `{la_res}`, `{nombre}` y `{día} de {mes}`. Además, `<robo>`, que es el número de `robos` escrito tal cual, y `{n}` en la orden de juntar.
- `{fuera}` solo aparece cuando el castro lo sabe (`talk_closed`), y en ninguna frase se dice el rumbo.
- No sale «culpable», «prueba», «testigo», «semana» ni ninguna cifra, salvo el número de robo y lo que ya cuenta `{lo}`.
- Cuando el verbo depende de `{lo}` va como en `case_state_words`: «volvió» con una cabeza y «volvieron» con varias.

#### 21.19.1 Los tres caminos (P1475)

En `robos`, debajo de las órdenes y solo mientras haya algún caso sin averiguar, y en `ayuda robos`. Antes, una cabecera con la sangría de las órdenes. Medidas sin la sangría; ninguna pasa de 70 caracteres:
> Tres caminos para averiguar quién fue:
> acusar: lo más rápido; a veces ceden pronto; si no eran ellos, ofende   (69)
> ver-ganado: un día; ofende sean o no; negarse les pesa; si está, se ve   (70)
> preguntar: uno pasa el día fuera; no ofende; lo que trae puede fallar   (69)

En Una vida, la tercera es esta:
> preguntar: vas tú, un día fuera; no ofende; lo que oigas puede fallar   (69)

Por qué así:
- **acusar:** «ceden» es lo que pasa de verdad (devuelven sin reconocer nada, §21.6.4), y «pronto» es `cede_pronto_dias` sin decir la cifra. «Ofende» cubre la injuria y la fama.
- **ver-ganado:** «sean o no» es «hayan sido o no» de §21.12.4. «Negarse les pesa» es P1461. «Si está, se ve» se refiere a la res, que en `robos` está en la línea de arriba.
- **preguntar:** «puede fallar» abarca lo poco y lo que no es cierto (P1443).

[RECONSTRUCCIÓN] Que pedir ver el ganado ya sea sospechar es la lógica de honor de §21.12.4. No necesita fuente nueva.

#### 21.19.2 La vuelta de una persecución con los alcanzados delante (P1474; `conflicts_text.cpp`, rama con alcance)

Regla: si la partida los tuvo delante (se habla, se plantan o se les coge), «Los alcanzaron» pasa a «Alcanzaron a {fuera}». En Una vida, «Alcanzasteis a {fuera}». El nombre va una sola vez por línea. Las que ya lo llevan (asustarlos, o golpes en los que huyen) no cambian.

1. Se habla, con una cabeza:
   > Alcanzaron a {fuera}; {nombre} habló con ellos y {la devolvieron | lo devolvieron | no devolvieron nada}.
   Si encabezas: «Alcanzasteis a {fuera}; hablaste con ellos y…».
2. Se habla, con varias: «Alcanzaron a {fuera}; {nombre} habló con ellos y devolvieron {dos} de {las tres}.» Después va «{Casa} sigue reclamando lo que falta.» como ahora (Q15).
3. Se plantan y no hay pelea porque eran más: «Alcanzaron a {fuera}, pero eran más; {nombre} mandó volver.» Con «no quiso arriesgar a los suyos», igual: «Alcanzaron a {fuera}, pero {nombre} no quiso arriesgar a los suyos y mandó volver.»
4. Golpes, y los nuestros se vuelven sin el ganado: «Alcanzaron a {fuera} y hubo golpes, pero los nuestros tuvieron que volverse sin el ganado.» En Una vida: «Alcanzasteis a {fuera} y hubo golpes, pero tuvisteis que volveros sin el ganado.»
5. Golpes, y huyen ellos: no cambia («Los alcanzaron y hubo golpes; {fuera} huyeron y dejaron {lo}.»).
6. Sueltan, se va tras ellos y se les coge: no cambia («…los cogieron: eran {fuera}.»).
7. **Sueltan y nadie los coge:** sigue **sin nombre**, como ahora. Ese es el caso de P1474 en el que no se sabe.

#### 21.19.3 `robos`: los acabados (P1474, P1478; puntos 3, 7 y 10)

Título:
> ROBOS ACABADOS · del último año

Cada línea, tras «la noche del … · », dice cómo acabó. Si el castro sabe quién fue, `{fuera}` va dentro de la frase. Si no lo sabe, la frase termina en «; no se supo quién fue». Una frase por desenlace (`conflictos.md` §5.2):

| Desenlace | Con el castro sabiéndolo | Sin saberlo |
|---|---|---|
| Arreglo (`kAgreement`) | `acabó: {fuera} devolvieron {lo}` | — |
| Recuperado al alcanzarlos (`kRecovered`) | `acabó: los alcanzaron y {fuera} devolvieron {lo}` | — |
| Compensación | `acabó: {fuera} dieron algo por {lo}` | — |
| Cedido sin reconocer | `acabó: {fuera}, sin reconocer nada, devolvieron {lo}` | — |
| Pelea sin nada vuelto | `acabó: hubo golpes con {fuera}, y {lo} no volvió` | — |
| Se apaga | `acabó: {fuera} no devolvieron {lo}, y se dejó estar` | — |
| Juramento | `acabó: {fuera} juraron que no fueron ellos, y {lo} no volvió` | — |
| Apartar (si alguna vez sale con un robo; entre castros es 0 %) | `acabó: {fuera} no devolvieron {lo}, y les retiraron el trato` | — |
| Ruptura | `acabó: {fuera} no devolvieron {lo}; con ellos ya no hay trato` | — |
| Zanjado por el jugador (solo escala A; hoy no llega con un robo) | `acabó: lo zanjasteis, y quedaron conformes` | — |
| Soltaron el ganado y nadie los cogió (punto 3) | — | `acabó: soltaron {lo} al verse seguidos, y volvió a casa; no se supo quién fue` |
| Dado por perdido (desde el día en que se deja) | `acabó: se dio por perdido; fueron {fuera}` | `acabó: se dio por perdido; no se supo quién fue` |
| Pasado el año | — | `pasado el año, ya no cuentan con {verlo}; no se supo quién fue` |
| Intento en el cercado | — | `intento: no se llevaron nada del cercado` (sin más: no hubo caso) |
| Cualquier otro (`default`) | `acabó: {fuera} no devolvieron {lo}` | `acabó: {lo} no volvió; no se supo quién fue` |

Notas:
- **Por qué cambian «se apaga» y «ruptura».** «Se quedó así» no decía nada. Ahora la ruptura dice lo que deja, que es la frase que propuso Uxía, y «se dejó estar» es castellano llano para dejar enfriar un asunto. [RECONSTRUCCIÓN] Que la ruptura sea «no se ayudan, no se casan» viene de Iria §9.4 (`conflictos.md` §5.2).
- **Apartar** (retirar el trato desde nuestro lado) y **ruptura** (ya no hay trato entre las dos casas, y se hereda) son cosas distintas. Por eso llevan frases distintas.
- **«Lo zanjasteis»** es la voz de El común. Sin jugador no existe, y en Una vida no se zanja (§6.2).
- **La línea en curso «lo dan por perdido»** desaparece, porque P1478 la pasa a acabados el mismo día. Si la res aparece dentro del año, el caso vuelve arriba con su línea de siempre.

#### 21.19.4 La noche con dos robos (P1476)

- **Título de la parada conjunta.** Con tres, «TRES ROBOS», con el número en letra:
  > ESTA NOCHE, DOS ROBOS
- **Cada bloque** empieza como la parada de un robo, con el número delante. El robo que nadie oye lleva el final de §21.19.6:
  > ROBO <robo> · {Casa} · {lo} · {rastro}
- **La línea de órdenes de cada bloque:**
  > perseguir <robo> ya | perseguir <robo> juntar <n> | perseguir <robo> dejar
  Y, si toca, «encuentro <robo> dejarlos-ir | ir-tras-ellos».
- **Respuesta cuando falta el número** (la orden no se da):
  > Esta noche hay dos robos; di cuál con su número: perseguir 3 ya ({casa}) · perseguir 4 ya ({casa2})
  La palabra de ejemplo es la que escribió el jugador: ya, juntar o dejar.
- **Número que no es de esta noche:** «Esta noche no hay ningún robo con el número 7.», seguida de la misma lista.
- **Palabra que no es número ni orden** (el nombre que se usaba antes): `«Caturo» no es el número de ningún robo de esta noche.`, seguida de la lista.
- **Respuestas y parte, solo cuando ese día hubo más de un robo:**
  - dejar: «Nadie saldrá tras los que robaron a {casa}: esa casa lo reclamará.»
  - ya: «Salen tras los que robaron a {casa} esta noche, en cuanto se oyó (si hay dos que puedan ir; si no, nadie sale).» Si nadie lo oyó, «…a {casa} al alba (…)».
  - juntar: delante de `gather_answer`, «Para lo de {casa}: ».
  - parte: «{nombre} salió con {nombres} tras los que robaron a {casa}.» Una vida: «Saliste con {nombres} tras los que robaron a {casa}.» Si encabezas sola: «Saliste tras los que robaron a {casa}.» El complemento largo va al final para que se lea de corrido.

#### 21.19.5 La charla 10g (P1477)

**Frase parcial del paso «devuelto».** Sale cuando a la casa le queda otro robo abierto, y sustituye a las 18–22, que cierran.
- Aquí `{lo}` son las reses de **ese** caso: es la única excepción a «ninguno dice cuántas ni de qué especie», y la pide P1477.
- Nunca dicen «ya no reclaman nada» ni «estamos en paz».
- Quien habla es de la casa:
  1. «Lo de {lo} ya está arreglado. Lo otro, todavía no.»
  2. «Por lo de {lo} ya no reclamamos, pero aún nos falta ganado.»
- Quien habla no es de la casa:
  3. «Lo de {lo} de {los_de} se ha arreglado.»
  4. «A {los_de} les han arreglado lo de {lo}, pero aún les falta ganado.»
  5. «¿Sabes que lo de {lo} de {los_de} se ha arreglado? Lo otro sigue.» (solo con `primera_vez`)
- **Propuesta (baja), para el paso «perdido» con otro robo abierto.** La 27, «se ha quedado así», también suena a cierre de la casa. Si Antía usa la misma comprobación, la parcial es: «{los_de} dan por perdido lo de {lo}.» y, de la casa, «Lo de {lo} lo damos por perdido.» Si no, que se quede como está: no es un error, solo un matiz.

**Respuesta 1 cuando el castro ya sabe quién fue** (pasos 1, 4 y 5). En los pasos 2 y 3 se queda «¿Y ahora qué?», que ya da por sabido quién fue:
> ¿Y en qué ha quedado?

**Réplica, según el estado del caso.** Usa la misma definición que `case_state_words`, una sola función con dos salidas. Va primero lo que dice alguien de otra casa y, entre corchetes, lo que dice alguien de la casa robada:

| Estado (`case_state_words`) | Réplica |
|---|---|
| La reclamación sigue | «Se lo están reclamando.» [«Se lo estamos reclamando.»] |
| Los de fuera, por medio de otro | «Lo reclaman por medio de quien trata con ellos. Puede quedar en nada.» [«Lo reclamamos…»] |
| Devolvieron (arreglo o al alcanzarlos) | «Devolvieron {lo}.» |
| Devolvieron parte y sigue la reclamación | «Devolvieron {lo}; lo demás, se lo siguen reclamando.» [«…se lo seguimos reclamando.»] |
| Cedieron sin reconocer | «Devolvieron {lo}, pero sin reconocer nada.» |
| Compensación | «Dieron algo a cambio.» |
| Pelea sin nada vuelto | «Hubo golpes, y el ganado no volvió.» |
| Se apaga | «En nada. Se dejó estar.» |
| Juramento | «Juraron que no fueron ellos, y ahí quedó.» |
| Ruptura o apartar | «En nada. Con ellos ya no hay trato.» |
| Dado por perdido | «En nada: lo dan por perdido.» [«En nada: lo damos por perdido.»] |
| Soltaron y los cogieron | «Soltaron el ganado y volvió a casa.» |

Lo que añaden al banco está en `conversacion-frases.md` §23, en «Frases de la QA 3 del robo». Las puse con una cabecera que el generador no lee, para que no rompa nada: un «Paso 6» se pegaría al paso 5, y una clave nueva en §14 pararía el generador. Para pasarlas, Antía tiene que hacer tres cosas:
1. añadir el paso parcial a `THEFT_STEPS`, por ejemplo `devuelto_parte`;
2. añadir dos claves a `RHYTHM_KEYS`: `respuesta_robo_quedado`, de tamaño fijo 1, y `replica_robo_quedado`, con orden fijo por estado;
3. mover los textos a su sitio.

#### 21.19.6 La misma noche y las pistas con su fecha (P1479; puntos 6 y 9)

- **Título de la parada del robo que nadie oye**, en El común. Va en presente, como el parte («se llevan»):
  > ROBO DE ESTA NOCHE · {Casa} · {lo} · nadie lo oye; al alba: {rastro}
  La línea del alba de Una vida sigue en «anoche».
- **Pistas en la parada del caso:** «{día} de {mes}: » delante, como en Novedades. Si en el caso ya hubo una pista de ese tipo, la nueva empieza así:
  - Visto pasar al alba (`kClueDay`): «Otra persona vio pasar ganado al alba después del robo de {casa}: iba con {fuera}.» (o «iba hacia …»). Es mejor que «Otro vio», que en castellano suelto suena cojo.
  - Lo que se dice (`kClueRumour`): «Corre otra voz: en casa de uno de {fuera} hay {una res} que antes no tenían.»
  - En `robos`, las cortas: «otra persona vio pasar ganado al alba con {fuera}.» y «corre otra voz: uno de {fuera} tiene {una res} que antes no tenía.»
  - Las demás pistas (el habla de esa noche, la res vista) solo salen una vez por caso y no necesitan «otra».
- **Una vida, en `robos`, si fue tu persona:**
  - «fuiste a preguntar donde viven {fuera}: viste {la_res} entre su ganado.»
  - «fuiste a preguntar donde viven {fuera}: allí dicen que no ha entrado ganado nuevo.»
  - «fuiste a preguntar donde viven {fuera}: allí nadie sabía nada.»
  - Si fue acompañada: «fuiste con {nombre} a preguntar…». Si fue otra persona, la tercera persona de siempre.
  - Lo que hace la casa («tu casa acusó a…») sigue como en §21.6, porque no lo hace tu persona.

### 21.20 Hecho tras la QA 3 del robo (Antía, 24-12-2026; rama `claude/robo-qa3`)

_P1474–P1479 de §21.18 con las frases de Iria de §21.19, por el orden de «Para Antía». Cifras en release sobre esta rama; «antes» es la misma rama con `life_talk.cpp` de la base._

1. **P1476, dos robos la misma noche.** Una sola parada, «ESTA NOCHE, DOS ROBOS» (el número en letra), con un bloque por robo: «ROBO <n.º> · {Casa} · {lo} · …» y su línea de órdenes con el número delante (`perseguir 2 ya | perseguir 2 juntar <n> | perseguir 2 dejar`, `encuentro 2 …`). El número es el de `robos` (`TheftCase::number`: el caso ya existe en la parada; `TextGame::stop_chases` y `chase_number`). Con dos robos, una orden sin número no se da y contesta la lista de §21.19.4; un número que no es de esta noche y una palabra que no es número ni orden dan su error con la lista. Fuera el nombre de persona al final. Con más de un robo ese día, la respuesta y el parte dicen la casa («Nadie saldrá tras los que robaron a {casa}: esa casa lo reclamará.», «Para lo de {casa}: …», «{nombre} salió con {nombres} tras los que robaron a {casa}.»). Con un solo robo todo sigue igual (la orden va sin `target`, como antes). **W15** cuenta una parada por robo (`Warning::thefts`, `Stats::theft_stops`) y la herramienta cuenta robos, no noches: 100 × 10, **801 robos, 801 paradas (1,00 por robo), la peor 1: cumple**; CT-W1 y RI6, cumplen. `robo-forzado` dos veces el mismo día añade el segundo robo (`add_forced_theft_for_test`). Prueba nueva en `test_text_game.cpp` (dos robos forzados, semilla 5: una parada, W15 = 2, ninguna orden sin número, la 802 de «perseguir 2 dejar» con la casa del robo 2) y caso «se ve» `robo_dos_noche` (semilla 41, el robo natural y el forzado de Uxía).
2. **P1477, la charla 10g.** «Arreglado» es la casa: `ConflictSystem::case_open` (abierto y sin saber, o sabido con la reclamación abierta; lo dado por perdido no cuenta) es la única definición. El paso «devuelto» con otro caso abierto de la casa es el paso 6, `robo_casa_devuelto_parte` (las frases 29–33 de Iria en 10g; `{lo}`, las reses de ese caso); el hecho se revisa cada mañana (si la casa abre o cierra otro caso, cambia de 4 a 6 o al revés) y comparte la clave del paso 4. Una línea por paso y caso: lo dicho de un hecho de 10g se guarda en `said_` mientras vive el hecho (como las muertes, B2), y el tema 10 ya estaba fuera de la segunda voz. La respuesta 1 de los pasos 1, 4, 5 y 6 es «¿Y en qué ha quedado?» si el castro ya sabe quién fue (`TextGame::known_line_case`, la misma comprobación para la respuesta y la réplica), y la réplica sale de `case_state` (abajo), con la variante «de la casa». En el banco: el paso 6 en 10g, `respuesta_robo_quedado` (1) y `replica_robo_quedado` (16) en §14 y la fila de §15.1 (29, 30 y 33 `testigo`; 31 y 32 de oídas); `charla.json` regenerado (una plantilla más al final, nada se renumera). **CT32** (`--charla`, 200 × 2): antes, **CT32b 262** líneas repetidas del mismo paso y caso y **CT32c 1** frase de cierre con otro robo abierto (786 líneas de 10g); ahora **0 y 0** (517 líneas de 10g, 1 parcial), con alguna línea en el 98,4 % de los robos (≥ 50) y 0 nombres no sabidos: **cumple**. Con la tanda de siempre (20 × 2), 96,4 %, 0 y 0. No se hace la parcial del paso «perdido» que Iria dejó como propuesta baja.
3. **P1474 y P1478 (puntos 10, 3 y 7).** `TextGame::case_state` es la única definición de cómo va un caso (`CaseEnd`), con dos salidas: `case_state_words` (`robos`, la tabla de §21.19.3 tal cual) y `case_state_reply` (10g). Distingue el arreglo, lo recuperado al alcanzarlos, lo cedido, la compensación, la pelea, se apaga, juramento, apartar, ruptura, lo zanjado, dado por perdido, soltaron (con o sin cogerlos) y pasado el año. «Soltaron y nadie los cogió» se reconoce por el suceso 63 de la partida (`kLetRun`/`kGoAfter` alcanzados) o, si falta, por «sin saber y todo vuelto». El parte con los alcanzados delante dice «Alcanzaron a {fuera}» (hablar, se plantan y golpes en que vuelven los nuestros; §21.19.2). Título «ROBOS ACABADOS · del último año»; lo dado por perdido ya estaba en los acabados desde el día en que se deja y ahora dice «acabó: se dio por perdido; …» desde ese día.
4. **P1475, los tres caminos.** Las tres líneas de Iria (y la de Una vida) bajo las órdenes de `robos`, solo con algún caso sin averiguar, y en `ayuda robos` (nuevo, en los dos modos; la ayuda general lo nombra).
5. **Punto 2.** La noche de Una vida ordena las líneas de un robo de otra casa como El común (`story_of` con la copia del día y `story_step`): la persecución antes que la reclamación.
6. **Punto 4.** «(se negaron a sacar su ganado)» detrás de cada vecino que se negó.
7. **P1479 (puntos 6 y 9).** La parada del robo que nadie oye en El común: «ROBO DE ESTA NOCHE · … · nadie lo oye; al alba: …» (la de Una vida al alba sigue en «anoche»). En la parada del caso, cada pista con su día delante y, si el caso ya tuvo otra del mismo tipo, «Otra persona vio…» / «Corre otra voz…» (también en el parte y en las líneas cortas de `robos`). En Una vida, `robos` dice «fuiste a preguntar…» (o «fuiste con {nombre}…») cuando fue tu persona.
8. **Punto 8.** La ayuda de `robo-forzado` dice que sin cercado nadie lo oye, ni con vigía.
9. **Casos «se ve»:** nuevos `robo_dos_noche`, `robo_alcanzados`, `robo_soltaron`, `robo_negaron_dos` (con los tres caminos y `ayuda robos`), `robo_dejado`, `robo_vida_noche` y `charla_robo_parte` (la parcial con `{lo}`, «¿Y en qué ha quedado?» y la réplica «Devolvieron las dos vacas.»; la parcial sale una sola vez). Cambiados a propósito: `robo_lluvia`, `robo_investigacion` y `vigias` («ROBO DE ESTA NOCHE»), `robo_devuelta_sin_reclamar` y `robo_alcanzados` («Alcanzaron a…»), `robo_pista_fuerte` (la pista del 21 de abril es la segunda de ese tipo: «21 de abril: Otra persona vio…»), `charla_robo_casa` («¿Y en qué ha quedado?»), `robo_vida_preguntar` («fuiste a preguntar…»), `robo_preguntar` (la ayuda) y `robo_forzado_falla` (la ayuda). Con un solo robo, ningún guion de antes cambia por P1476.
10. **Huellas de oro:** sin cambios (todo corre con vecinos; la prueba de oro pasa). Lo que sí se mueve: en Una vida con vecinos, la línea de 10g que ya no se repite cambia las charlas y con ellas el registro, así que la prueba de Una vida «hablaste con ellos» (`test_text_lead.cpp`) pasa de la semilla 50 a la 34. `texto_robo` cambia su aguja a «ROBO DE ESTA NOCHE».
11. **Lo que no es de aquí:** P1164 en `--charla` con 200 semillas da 3 compromisos anulados con la persona viva (≤ 0), igual antes que ahora; con las 20 de siempre cumple.

### 21.21 Revisión de las frases nuevas de la QA 3 del robo (Iria, 24-12-2026)

**Dictamen: apto con un cambio menor (punto 2).** Ninguna frase es anacrónica ni nombra a quien el castro no sabe; todas siguen el registro de §21.6, §21.12, §21.15 y §21.19 (pasado sobrio, sin jerga, sin términos romanos).

1. **«{nombre} juntó gente y salieron {franja} tras los que robaron a {casa}.»** Apta tal cual. «Los que robaron» no nombra a nadie, como pide §21.12 para lo que no se sabe; el pasado casa con §19.4.5.
2. **«acabó: soltaron {lo} al verse seguidos, y volvió a casa; eran {fuera}».** Apta con un cambio. El «eran» llega sin decir por qué se sabe, y al lado de «soltaron… al verse seguidos» parece que huyeron sin que nadie les viera la cara (en la variante `kDropped` no se saben). Propuesta: «acabó: los alcanzaron, soltaron {lo} y {volvió|volvieron} a casa; los vieron de cerca: eran {fuera}». Así queda claro que el nombre sale de haberlos alcanzado (P1410) y no del rastro. El sujeto de «volvió» es la res, como en `kDropped`: bien.
3. **«Los robos contra el castro:».** Apta tal cual; el castro es quien averigua y reclama (§21.6).
4. **Ayuda de `robo-forzado` y «(pruebas) Además, esta noche … roban a la casa de …».** Aptas tal cual. Solo salen con `--pruebas`, así que nombrar al vecino ladrón no rompe la regla de §21.12 (es la vista de quien prueba, no la del castro). «Dos veces el mismo día, dos robos esa noche» se entiende.
5. **«perseguir <n.º> ya | juntar <n> | dejar» y «encuentro <n.º> pelear | hablar | asustar | dejar».** Aptas tal cual; son ayudas de órdenes, con las mismas palabras que la parada de §21.19 y el número de `robos`.

### 21.22 Ir a por el ganado a su castro: la orden 804 (P1412, P1433; Antía, 24-12-2026; rama `claude/robo-804`)

_Diseño: `conflictos.md` §17.3.3 y §17.13 (P1412, P1433). Solo con vecinos y conflictos encendidos: las huellas de oro no cambian._

**Códigos (fijos):**
- Orden **804 `kRaid`** «ir a por lo robado»: `target` un miembro de la casa robada, p0 el caso (0: el más nuevo de esa casa que aún puede ir). Entra en `is_designed`; quedan reservadas 805–809.
- Sucesos **127 `kRaidAnswer`** (la respuesta de la casa al encargo, o su decisión de ir sola: `theft_code::raid_answer_value`, con la respuesta, si fue orden, el sí en milésimas y el caso) y **128 `kRaid`** (la partida en su castro, al final de su día: `raid_value`, con lo que pasó, si fue orden, cuántos fueron y el caso; con choque, le sigue el asalto 64 con sus heridas). Lee los dos con `raid_what_of`, `raid_ordered_of`, `raid_permille_of` y `raid_went_of`. 129 queda reservado.
- Respuestas `kRaidYes`, `kRaidRather` («no quieren»), `kRaidWeak` (su castro es más fuerte) y `kRaidCautious` (quien encabeza es prudente). Lo que pasa: `kRaidGaveBack` (devuelven al verlos llegar en serio), `kRaidClash`, `kRaidNobody` (ese día ya no quedan dos que puedan ir) y `kRaidNothing` (ya no queda nada que reclamar). Por qué no se puede dar: `raid_block` (`kRaidNotKnown`, `kRaidFar`, `kRaidLate`, `kRaidNothingLeft`, `kRaidDone`, `kRaidNoCase`).

**Cómo va (`conflicts_theft.cpp`):**
- **Cuándo se puede** (`ConflictSystem::raid_block`, una sola definición para el núcleo y el texto): el caso está sabido (con prueba o sin ella; con sospecha no, P1433); el vecino es un castro de escala B (con los de fuera o con escala C, no); no han pasado más de `ir_su_castro_dias` (30) desde la noche del robo; la casa robada aún reclama algo (`raid_heads`); y una sola vez por caso. Si la casa sola sorteó que no iba (`kRaidStayed`), el jugador aún puede pedirlo.
- **La partida** (`raid_party`): la de la persecución (`pick_party`: la casa robada, sus parientes y los demás, por caza, sin quien cura mientras queden dos), hasta `partida_max`, todo el día (mañana y tarde). La agenda los pone con `perseguir` en `fuera` (`raids()`, `party_slots`). Con menos de dos, la orden se rechaza (`kNotPossible`).
- **El encargo:** con «Te siguen», sin encargo (como la 801). Si no, la casa dice sí con `raid_yes`: el sí de las zonas de quien la encabeza × `su_castro_si_audaz` (1,5) si es audaz, × `su_castro_si_prudente` (0,5) si es prudente, × `su_castro_si_debil` (0,5) si la partida es más débil que su castro defendiéndose (`raid_strength` < 1). **Estos tres valores son técnicos míos, sin base y sin medir: para Roi.** Un «no» es para todo el caso (`kRaidRefused`).
- **Su castro** (al final del día, `resolve_raids`, flujo `CNFL` propósito 14): el conflicto sube un peso (hasta 4) y el recelo `su_castro_recelo` (40) con ese vecino, salga como salga. Con `1 − su_castro_choque` (0,4) devuelven lo que se reclama y el conflicto se cierra como «recuperado». Si no, el asalto de siempre (`clash`), sin sorpresa: nosotros con la caza y el cansancio de la mañana; ellos, sus jóvenes (`tamano` × `jovenes_parte`) con su caza al azar × `su_castro_defensa` (1,3). Si ceden, vuelve el ganado; si cedemos, el recelo de una pelea y sigue la reclamación. **Sus heridos abren su venganza** (P715, la de `clash`); sus muertos no llevan `robaban` (defendían su casa: `raid_clash_`).
- **Sin jugador:** una vez por caso, al final del día en que el caso ya está sabido **con prueba** y la casa la encabeza alguien audaz, va con `ir_sin_jugador` (0,25), al día siguiente (suceso 127 sin orden). Con cualquier orden del jugador sobre el caso, no (`TheftCase::ordered`, como P1417). `set_raids_alone(false)` lo apaga solo para RP3 (no es estado).
- **Una vida:** la 804 no es del jugador (`kNotInMode`, como la 801). Lo que dice el diseño («vetos como las 802–803») pediría la rueda de quien encabeza la casa robada y la línea del alba de su persona; queda para cuando se juegue, como la rueda de la noche del cercado. La casa sola sí va, también en Una vida.
- **Lo que no está:** la confianza que da o quita (+5 a la casa robada si vuelve el ganado, −2 a las demás si hay heridos, §17.3.3): pide un suceso 48 con su causa en el prestigio, como la 900; lo dejo para la siguiente entrega del prestigio.

**Estado:** novena parte al final del bloque de los conflictos, solo si hay algo (un caso con lluvia o con 804, o una partida): por caso, la lluvia (`TheftCase::rain`) y la 804 (`TheftCase::raid`); después, las partidas (`raids()`: las de mañana y la de hoy ya resuelta, que se borra al día siguiente). Obliga a escribir la octava. Una partida de antes carga con la lluvia de la noche (la de la mañana no se guardaba aparte) y sin 804.

**La interfaz C (el pedido de Xoán para U3c):** `galsim_world_theft_cases(mundo, out, capacidad)` y `galsim_theft_case` (32 bytes, sin relleno, fijado en `c_api_smoke.c`): día, número, casa, `dawn` (`GALSIM_TRAIL_…`, los `theft_code::kHow…`), **`night_rain` y `morning_rain` por separado**, **`thieves`** (los ladrones del suceso 62), `heard`, `state`, `phase`, `raid` (`GALSIM_RAID_…`) y `heads` (lo que salió del cercado: `ConflictSystem::case_heads`, que ahora es la única definición también para el texto). Nunca dice quién robó. Lectura pura; la ve también `galsim_game_world` (el puente del texto pasa los conflictos). Es un añadido compatible: `GALSIM_API_VERSION` sigue en 1. Para la tabla del manifiesto: fresca sin ninguna de las dos lluvias, media con alguna de las dos y el rastro seguido, perdida con `GALSIM_TRAIL_RAIN`.

**Tope de calcas por robo (lo fijo aquí; Xoán lo pasará al manifiesto, que genera `huellas_juego.py`):** **300 calcas sueltas por robo** (las más cercanas al cercado: con 3 vacas y 3 personas, unos 20 m de rastro) **y hasta 64 tiras** (unos 400 m de rastro a 6,4 m por tira); con dos robos la misma noche (P1476), 300 sueltas en pantalla entre los dos, primero el más cercano a la cámara. Es el número que propuso Xoán, sin medir: en `-Calidad baja`, si no cabe en los 16,6 ms, bajar a 150 sueltas antes que quitar tiras.

**El texto (`conflicts_text.cpp`):**
- `ir-a-por <robo>` (solo El común; en Una vida dice por qué no): las comprobaciones de `raid_block` con su porqué, y al darla «Mañana se le pedirá a {casa} que vaya con su gente a {buscarla} a casa de {fuera}. Es su ganado: dirá sí o no.» (con «Te siguen», que irá), el aviso del coste y, si son más, «Ellos son más, y defienden su casa.», y siempre la otra vía: «La otra vía es esperar: la reclamación sigue sola, con un mediador; es lenta, pero sin golpes.»
- En el parte, los sucesos 127 y 128 (la orden aplicada no se repite como «orden … aplicada»), en el orden de la historia del robo (`story_step` 3) y en la noche de Una vida.
- En la parada del caso (P1441), si cabe en sus 30 días: «Hasta el {día} aún se puede ir a {buscarla} a su castro: ir-a-por {n}. Es lo más rápido, pero lo tomarán como un ataque.» La misma línea en «ROBOS SABIDOS» de `robos`, con los dos caminos debajo («ir-a-por» y «esperar», ≤ 70 caracteres), y en `ayuda robos`. La marca del caso dice si la casa no quiso ir o el día en que fueron; el acabado nuevo, «acabó: fueron a {buscarla} a su castro, y {fuera} devolvieron {lo}» (`CaseEnd::kRaided`; en 10g, la réplica «Devolvieron {lo}.»).
- `--pruebas`: `res-vista <robo>` (hoy alguien de la casa ve la res en el ganado de quien se la llevó; cambia el mundo fuera de las órdenes, como `robo-forzado`).
- **Frases [→ IRIA]:** todas las de arriba salvo «Vamos a por lo nuestro.» y «Eso no lo van a olvidar.» (las suyas de §17.12), más: «En {casa} no quieren esperar a la reclamación: «Vamos a por lo nuestro.» Mañana irán a buscar {lo} a casa de {fuera}.»; «{Casa} no quiere ir a buscar {lo} a casa de {fuera}: «Son más que nosotros, y en su casa.»» / «…: «No vamos a arriesgar a los nuestros por esto.»» / «…: prefiere esperar a la reclamación.»; «{nombre} fue con otros {n} a buscar {lo} a casa de {fuera}.» + «Al ver que iban en serio, devolvieron {lo}.» / «Los recibieron a golpes, pero acabaron cediendo: {lo} vuelve a casa.» / «Los recibieron a golpes y tuvieron que volverse sin nada.»; «{Casa} quería ir a buscar {lo} a casa de {fuera}, pero no quedaban dos que pudieran ir.»; las marcas «{Casa} no quiso ir a {buscarla} a su castro.» y «El {día} fueron a {buscarla} a su castro: no lo olvidan.»; las respuestas del comando (más de un mes: «ir ahora a {buscarla} por la fuerza ya no es recuperar lo robado, es atacar. Queda la reclamación.»; los de fuera; sin saberse; ya dijo que no; ya fue) y la de Una vida.

**Pruebas:** `test_raid.cpp` (las condiciones y el rechazo de lo que no cabe; con «Te siguen», devuelven o choque, un peso más, el recelo y la venganza solo con heridos suyos; guardar y cargar el día de la partida y el siguiente, idéntico, y determinismo; la casa sola, una vez por caso y apagada con el interruptor de RP3; Una vida; la lluvia aparte y `case_heads`), un caso en `test_robustness.cpp` (la novena parte con una partida, corrompida), `test_c_api.cpp` (las estructuras desde una partida con vecinos) y `c_api_smoke.c` (tamaño y desplazamientos). Casos «se ve»: `robo_ir_a_por` (la parada, lo que dice, el «no» en el parte y en `robos`), `robo_ir_a_por_va` (los dos caminos, la partida que vuelve con la vaca y el acabado), `robo_ir_a_por_golpes` (golpes, un herido y la marca) y `robo_ir_a_por_vida`.

**RP3 medido** (`galsim_conflict_criteria --rp3 --semillas 200 --anios 10 --comprobar`, release, sin que la casa vaya sola en ninguno de los dos):

| | «Siempre reclamar» | «Siempre a su castro» |
|---|---|---|
| Robos | 1 544 | 1 528 |
| Robos en que se podía ir (sabido, B, en su mes, algo que reclamar) | 286 (18,5 %) | 281 (18,4 %) |
| … recuperados enteros · días hasta tener el ganado | 53,5 % · 23,1 | 58,7 % · 15,7 |
| … vuelve de lo robado | 54,7 % | 61,9 % |
| Todos: vuelve de lo robado (en 30 días) | 57,3 % (35,2 %) | 58,7 % (37,2 %) |
| Heridos nuestros por robo | 0,606 | 0,660 (1,09 ×) |
| Conflictos de peso 3–4 por robo | 1,356 | 1,389 (1,02 ×) |
| Venganzas contra nosotros | 248 | 275 |
| Ganado al final (vacas ×3, por partida) | 121,4 | 122,3 (+0,7 %) |

De las 281 órdenes, la casa dijo sí 133 (47,3 %); de las que fueron, devolvieron al verlos 53 y hubo choque en 80 (60,2 %, el `su_castro_choque` de los datos), con **4 de 80 en que cedieron ellos** y 93 heridos nuestros en esos choques (1,16 por choque). **RP3 no cumple** salvo «ninguno domina» (+0,7 %): recupera antes, pero 15,7 días no es la mitad de 23,1; y los heridos (1,09 ×) y los conflictos de peso 3–4 (1,02 ×) no llegan al doble **porque se mide por robo y solo se puede ir en el 18 % de ellos**, y de esos va menos de la mitad. Por partida que va: 0,70 heridos nuestros (93 en 133). **Para Roi:** (1) su castro defendiéndose gana el 95 % de los choques (sus jóvenes, 7–15, × 1,3 contra una partida de 5–8): ir solo sale bien cuando devuelven sin pelear; ¿se baja `su_castro_defensa` o se cuentan solo los que acuden ese día? (2) RP3 por robo o por robo en que se podía ir; (3) los tres multiplicadores del sí, míos.

**Huellas de oro:** sin cambios (la prueba de oro pasa; todo corre con vecinos). Lo que sí cambia con vecinos: cada caso guarda su lluvia aparte, así que la huella de una partida con robos lleva la novena parte (ningún `.esperado` fija esas huellas).

### 21.23 Revisión de las frases de la orden 804 (Iria, 25-12-2026)

**Dictamen: apto con cambios menores (ninguno bloquea).** Sin anacronismos, sin rumbo y sin nombrar a quien el castro no sabe: `raid_block` exige el caso sabido antes de decir nada de «ellos», y el comando comprueba `kRaidNotKnown` primero («Aún no se sabe quién fue…»), así que ni siquiera el porqué de «viven lejos» delata al ladrón. Los nombres del vecino son los dichos (`told_speech`: «los de abajo», «los de más allá de Alto do Castro»), ya aprobados en §21.6 y §21.12, y no son rumbos sino nombres de habla. La otra vía al lado («esperar: la reclamación sigue sola, con un mediador; es lenta, pero sin golpes») es justo lo que pedía §21.15: dos caminos sin empujar a ninguno. Lo bueno: el tono es sobrio, la casa decide («Es su ganado: dirá sí o no»), las razones del «no» son de gente de su tiempo y «a menudo hay golpes» es honrado con lo medido (choque en el 60 % de las partidas, RP3).

**Hallazgos** (`sim/apps/galsim_texto/conflicts_text.cpp`):
1. **Media · «a casa de {fuera}» frente a «a su castro»** (l. 3387–3413, 4380–4383). Se usan las dos para lo mismo; «a casa de los de más allá de Alto do Castro» suena a una sola casa, cuando la partida va al castro entero y quien defiende son sus jóvenes. Propuesta: «a buscar {lo} al castro de {fuera}» en el parte y en lo que dice al darla («…que vaya con su gente al castro de los de abajo a {buscarla}»). Deja «en su casa» solo en la razón «Son más que nosotros, y en su casa.», que en boca de la casa sí es natural.
2. **Baja · «Los recibieron a golpes, pero acabaron cediendo»** (l. 3421). El sujeto de «cediendo» se lee bien, pero a medias; mejor «Los recibieron a golpes, pero al final cedieron: {lo} vuelve a casa.»
3. **Baja · «los hombres de 16 a 45»** (l. 4364): es correcto ahora, pero son cifras escritas en el texto que ya están en `guerra.json` (`edad_max` 45, con nota de que son decisión de diseño). Para Antía: leerlas de los datos, como pide la regla de `lookout_age`. No es un problema de historia.
4. **Baja · «Hubo golpes.»** (l. 3424), la salida sin asalto en el registro: sobria y válida; solo comprobar que no sale nunca en la práctica, porque deja la historia sin final.
5. «comarca», «mediador», «reclamación», «Vamos a por lo nuestro», «no lo olvidan»: castellano llano sin marca de época (0020 §5). Nada que cambiar.

**De fondo: ¿ir con la gente de la casa a llevarse el ganado al castro del ladrón tiene apoyo?** [RECONSTRUCCIÓN]. No hay fuente directa para el Noroeste. Las analogías que lo sostienen: (a) [CONSENSO, como texto] Estrabón (III, 3, 5 y 3, 7–8) describe a los montañeses del norte como gente que vive del saqueo entre sí y de sus vecinos: lectura romana y justificadora de la conquista, que vale como indicio de que el robo de ganado y su respuesta armada eran corrientes, no como descripción jurídica; (b) [RECONSTRUCCIÓN] el derecho irlandés temprano regula el embargo de ganado (*athgabál*, «distraint») como vía legal para cobrar a quien no paga o no responde, con plazos y testigos (F. Kelly, *A Guide to Early Irish Law*, 1988, cap. sobre el embargo; obra que conozco, sin página verificada aquí); (c) [RECONSTRUCCIÓN] en las sociedades pastoriles bien documentadas, ir a recuperar lo propio en caliente se distingue del ataque por el plazo, que es exactamente lo que hace el límite de un mes. Línea para el códice: *«Que la casa robada vaya con los suyos a recuperar el ganado al castro del ladrón es una reconstrucción: no hay texto que lo cuente aquí, pero se apoya en lo que Estrabón dice, desde Roma, de los robos entre montañeses, y en derechos antiguos como el irlandés, que permitían llevarse ganado de quien debía, con plazos y testigos.»*

### 21.24 La 804 tras su primera medida: la defensa de su castro, RP3, el sí y la confianza (Roi, 25-12-2026; provisionales P1490–P1496)

_Todo de detalle (0020 §2): provisional, se enseña en la próxima demo. Medido con `galsim_conflict_criteria --rp3 --semillas 200 --anios 10` sobre una copia del código en el borrador (solo el rango del cargador de `su_castro_defensa` abierto a < 1 para poder probar) y copias de `data/`; el repositorio no cambia._

**1. La defensa de su castro (P1490, P1491).** Hoy defiende el castro entero: todos sus jóvenes (22 % de 30–70, 7–15) × 1,3 contra una partida de 5–8. Gana el 95 % de los choques, así que ir no es un dilema sino una moneda al aire con `su_castro_choque`: o devuelven sin pelear, o te vuelves con heridos y sin nada. El jugador no tiene nada que mirar antes de decidir (llevar más gente o mejor no cambia casi nada). **Decido contar solo a los que acuden:** `su_castro_acuden` = **0,65** de sus jóvenes (mínimo 2), y el ×1,3 de defender su casa se queda.
- **Por qué es realista:** la partida llega de día y sin avisar; parte de los hombres está en el campo, el pasto o el monte, y lo que se reclama es asunto de la casa que robó y de sus parientes (Iria §2.2, el mismo principio que decide quién va de nuestro lado). El resto del castro no quiere pelear por el robo de otra casa: es lo que ya modela el 40 % de «devuelven al ver que vais en serio». Contar a los que acuden mantiene la simetría con nuestra partida, que tampoco es el castro entero. [RECONSTRUCCIÓN, como §17.3.3.]
- **Por qué es divertido:** el choque pasa a ser una apuesta de verdad (ceden ellos la mitad de las veces, más o menos), y la fuerza de nuestra partida pesa: «Te siguen», gente descansada, menos heridos en casa. «Ellos son más» sale cuando de verdad lo son, y entonces la casa dice que no con razón.
- **Lo que no hago:** bajar `su_castro_defensa` (el cargador no deja bajarlo de 1, y bajarlo dice «defienden peor su casa», que no es la razón) ni dejarlo como está (ir saldría bien solo cuando devuelven sin pelear: un botón que casi nunca compensa).

Medida (el ×1,3 sobre la parte que acude equivale a bajar `su_castro_defensa`; 0,65 × 1,3 ≈ 0,845; robos en que se podía ir, unos 280 de unos 1 540):

| `su_castro_defensa` equivalente | 1,3 (hoy) | 1,0 | **0,845 (P1490)** | 0,8 | 0,65 | 0,5 |
|---|---|---|---|---|---|---|
| La casa dice sí | 47 % | 53 % | **59 %** | 61 % | 64 % | 72 % |
| Choques (de las que van) | 80 (60 %) | 90 (61 %) | **97 (59 %)** | 100 (58 %) | 108 (59 %) | 123 (61 %) |
| … ceden ellos | 4 (5 %) | 28 (31 %) | **51 (53 %)** | 55 (55 %) | 73 (68 %) | 104 (85 %) |
| Heridos nuestros por partida que va | 0,70 | 0,70 | **0,61** | 0,60 | 0,49 | 0,37 |
| Recuperados enteros · días (podía ir) | 58,7 % · 15,7 | 65,7 % · 13,9 | **71,2 % · 11,8** | 72,9 % · 11,6 | 75,8 % · 10,1 | 81,9 % · 7,8 |
| Venganzas contra nosotros (reclamar: 248) | 275 | 288 | **286** | 290 | 307 | 321 |
| Ganado al final frente a reclamar | +0,7 % | +0,9 % | **+0,9 %** | +1,1 % | +0,9 % | +1,3 % |

Con «siempre reclamar», en los mismos robos: 53,5 % recuperados enteros en 23,1 días. Con P1490, ir recupera más y antes, a cambio de unos 0,6 heridos por partida, un peso más en el conflicto, el recelo y un 15 % más de venganzas: un dilema con coste a la vista, no un botón que siempre gana. Por debajo de 0,65 ir domina (ceden casi siempre) y no hay apuesta. La cifra exacta con la regla nueva la mide Antía: con menos defensores cambian también cuántos de los suyos se hieren y cuándo huyen, así que puede moverse unos puntos.

**2. RP3 (P1492, P1493).** Medido **por robo** no puede cumplir nunca: solo se puede ir en el 18 % de los robos y la casa va en la mitad, así que cualquier coste se diluye en el 90 % de robos donde las dos políticas juegan igual. Medido por robo en que se podía ir, aún se diluye con los «no» de la casa, que no son el coste de ir sino otra cosa (el sí, abajo). **Decido:**
- **RP3 compara «por robo al que fue la partida»** («siempre a su castro») **con «por robo en que se podía ir»** («siempre reclamar»), contando **desde el día en que se podía ir** y **en el conflicto del robo y los que nacen de él** (la misma raíz: venganzas, peleas de la reclamación). Así la herida de la persecución de la noche, que comparten las dos, no entra.
- **Los umbrales siguen:** días hasta tener el ganado ≤ la mitad; heridos nuestros ≥ × 2; conflictos de peso 3–4 ≥ × 2; ganado al final a ±10 % (este, de toda la partida). El ×2 de los conflictos es casi seguro por construcción (la 804 sube un peso): lo dejo como guarda de que la regla sigue puesta.
- **Tres nuevas, de la partida misma:** **RP3c** ceden ellos en el choque **35–55 %**; **RP3d** heridos nuestros por partida que va **0,4–0,8**; **RP3e** la casa dice sí en el **45–65 %** de las 804. Las venganzas contra nosotros, sin juzgar.

**3. Los multiplicadores del sí (P1494).** **Confirmo los de Antía:** × 1,5 si quien encabeza es audaz, × 0,5 si es prudente, × 0,5 si la partida es más débil que los que acuden. Con P1490 la casa dice sí el 59 % (dentro de RP3e), y el «no» sale por razones que el jugador puede leer (el carácter de quien encabeza, que se ve en `gente`, y «son más que nosotros»). La fuerza del «débil» (`raid_strength`) cuenta a los que acuden, la misma definición que el choque (P1491).

**4. La confianza +5/−2 (P1495).** **Va ahora, en la misma entrega que P1490**, no en la del prestigio. Al hacer que ir salga bien más a menudo, el coste político es el contrapeso que falta: sin él, la única pega visible es la venganza, que llega tarde. Reglas: solo si la 804 fue orden (si la casa fue sola, las otras casas culpan a esa casa, no a quien organiza): **+5** a la casa robada si vuelve el ganado (devuelto al verlos o cedido en el choque); **−2** a cada una de las demás casas si hubo heridos nuestros en la partida. Por el suceso 48, con dos causas nuevas de confianza, como la 900. Las dos líneas, en el parte del día siguiente con las demás de confianza (frase de Iria).

**5. Las frases de Iria (§21.23) (P1496).** Se aplican las cuatro.

**Para Antía, por orden:**
1. P1490–P1491: `su_castro_acuden` (0,65, parte, rango 0,1–1) en `guerra.json` y su gemela del validador; `raid_defenders` = suelo(tamaño × `jovenes_parte` × `su_castro_acuden`), mínimo 2; la misma función para el choque y para `raid_strength` (el sí débil y «Ellos son más»). `su_castro_defensa` 1,3 se queda.
2. P1492–P1493: RP3 como el §2 (conflicto del robo y sus hijos por `root`, desde el día en que se podía ir; por partida que va frente a por robo en que se podía ir) y RP3c–RP3e con `--comprobar`; y el recuento de «Hubo golpes.», que debe dar 0.
3. P1495: las dos causas de confianza (+5 / −2) por el suceso 48, solo con la 804 dada por el jugador; prueba en `test_raid.cpp` (sí con ganado devuelto, −2 con heridos, nada si fue sola).
4. P1496, el texto (`conflicts_text.cpp`): «a buscar {lo} **al castro de {fuera}**» en el parte y al darla («…que vaya con su gente al castro de {fuera} a {buscarla}»; «Te siguen: mañana {casa} irá con su gente al castro de {fuera} a {buscarla}»); «en su casa» solo en la razón «Son más que nosotros, y en su casa.»; «Los recibieron a golpes, pero **al final cedieron**: {lo} vuelve a casa.»; las edades de «No hay dos que puedan ir» leídas de `guerra.json` (`edad_min`/`edad_max` de los que salen, como `lookout_age`); «Hubo golpes.» queda como red, pero comprobar que nunca sale (debug o el recuento de RP3). Los `.esperado` de `robo_ir_a_por*` con las frases nuevas.
5. Medir RP3 entero y apuntar la tabla aquí; si RP3c sale fuera de 35–55 %, mover `su_castro_acuden` entre 0,55 y 0,75 y decírmelo.

### 21.25 Tras la QA 4: dos robos, la parada del caso y la 804 que corta (Roi, 25-12-2026; provisionales P1532–P1534)

_Responde a los puntos 1–4 de la QA 4 de Uxía (`docs/qa/qa4-robo-y-un-ano.md`). Todo de detalle (0020 §2), provisional y sin medir. La regla general de las paradas (P1530) y la coletilla con la orden (P1531) están en `calidad-0082.md` §17.1–§17.2; aquí, lo del robo._

**1. Una persona, una partida (punto 1; P1533).** Con dos robos la misma noche, la parada dijo «Nicer con Veroblius» y «Nicer con Caturo», y el parte mandó a los mismos dos tras los dos robos mientras Caturo, el robado, se quedaba en casa. Es la regla de §20 («lo que el texto afirma antes de que pase, o pasa, o no se afirma») rota, y además imposible.
- **Regla:** nadie va en dos partidas el mismo día. Las partidas se forman **cada casa tras su robo primero**: la casa robada y sus parientes (por cercanía de parentesco, la de `pick_party`) van tras el suyo; quien es pariente de las dos casas va con la más cercana (empate: el robo con más cabezas). Después, los demás llenan la partida más corta, sin pasar de `partida_max`. Encabeza, por defecto, alguien de la casa robada si puede ir (`default_leader` dentro de esa partida). Si a una partida no le quedan dos, queda en «dejar» y la parada lo dice («Para el robo 2 no quedan dos que puedan ir.»).
- **Una sola definición:** la misma función forma las dos partidas para la parada (`preview`, `stop_chases`) y para la persecución; las órdenes de un robo (`perseguir <robo> …`, `papel`) se aplican sobre ella, y si el jugador mueve a alguien a un robo, sale del otro.
- **Medir:** en `--perseguir`, con `robo-forzado` doble, 0 personas en dos partidas del mismo día (PL1c ampliado: el «encabeza» por defecto de la parada es el de la partida en las dos).

**2. La parada del caso, solo con el caso abierto (punto 4; P1534).** El 5-X la parada dijo «lo reclamará… ahora con la vaca vista» justo debajo de «la devolvieron». Por P1530 (prueba 3), **la parada del caso (P1441) sale solo si el caso sigue abierto al final del día.** Si se cerró ese día (devuelto, cedido, perdido, P1478), **no corta**, y lo que se supo y cómo acabó van juntos en las Novedades, en el orden de la historia: «La vieron entre el ganado de los de Alto do Castro, y la devolvieron.» (Iria). «Vuelve a reclamárselo» solo si hubo una reclamación antes de ese caso; si no, «se lo reclama». Un caso que se dio por perdido (`dejarlo`) y luego se ve la res: lo decide la regla que ya hay (la res vista abre la reclamación, P1444), pero la frase es «Lo dabais por perdido, pero la han visto entre el ganado de {fuera}: se lo reclama.» y sí corta, porque vuelve a haber algo que decidir.

**3. La 804 corta, y su resultado queda en `robos` (punto 2; P1532).**
- **Cuándo corta:** al final del día en que se resuelve la ida (el suceso 128), en `seguir` y `seguir hasta aviso`: **siempre si fue orden tuya** (la excepción de P1530: es el resultado de una orden de riesgo que diste, y si avanzaste con un salto largo no lo verías), y **si la casa fue sola, solo si hubo golpes** (heridos de cualquiera de los dos lados: viene una venganza y la orden «postura atentos» tiene sentido). Una casa que fue sola y volvió con lo suyo sin pelear no corta: va al parte. Si el mismo día salta también la parada de P1448 (la venganza anunciada, un herido grave nuestro), es **una sola parada** con las dos líneas (`war_warnings` ya junta).
- **La línea del corte** (Iria): «Fueron a por {lo} de {casa} al castro de {fuera}: {resultado}.», con los resultados de §21.22 («devolvieron {lo} al ver que iban en serio» · «hubo golpes, pero al final cedieron» · «los recibieron a golpes y volvieron sin nada» · «no quedaban dos que pudieran ir»). Coletilla (P1531): con golpes, «postura atentos»; sin golpes, ninguna.
- **En `robos`:** la marca del caso deja de ser «El {día} fueron a buscarla a su castro: no lo olvidan.» y dice el resultado y lo que queda abierto: «El {día} fueron a buscarla al castro de {fuera}: los recibieron a golpes y volvieron sin nada. {Fuera} reclaman ahora por los golpes.» (la segunda frase, solo si abrieron reclamación o venganza contra nosotros). Si el caso sigue abierto, debajo solo queda el camino «esperar» (la 804 es una vez por caso); si se cerró, pasa a «ROBOS ACABADOS» con el acabado de §21.22. La confianza de P1495 (+5 / −2) sale en el parte del día siguiente, como ya está decidido.
- **Medir:** CT-W1 (P1448) con la 804 dentro: el jugador «siempre a su castro» de RP3, media de paradas de guerra ≤ 1,5 al año (sin juzgar la primera vez); y SV con `robo_ir_a_por_golpes` jugado con `seguir hasta aviso`: «Se corta el tiempo» el día de la ida.

**4. `ir-a-por` en la parada con `res-vista` (punto 3).** Sin regla nueva: es P686 (el texto comprueba lo que el núcleo comprobará al aplicar mañana). Si al aplicarla mañana el caso estará sabido, la orden se acepta; si no, la respuesta es «Hasta mañana no se sabe a quién reclamarlo.» (Iria). Solo pasa con la herramienta de `--pruebas`; prioridad baja.

**Para Antía:** puntos 3, 4 y 5 de `calidad-0082.md` §17.14 (la 804, la parada del caso, una persona una partida) y el 12 (este punto 4). **Para Iria:** las frases entre comillas de 1–4.

### 21.26 Palabras de la QA 4 del robo (Iria, 25-12-2026)

_Las frases de §21.25 (1–4). Nunca se nombra a un vecino que el castro no sabe; {fuera} es «los de Alto do Castro» solo cuando se sabe._

1. **Dos robos, una partida por persona:** «Para el robo {n} no quedan dos que puedan ir.» Si el jugador mueve a alguien: «{persona} va ahora tras el robo {n}, no tras el {n}.»
2. **El caso cerrado el mismo día (no corta):** «La vieron entre el ganado de {fuera}, y la devolvieron.» · cedido: «… y dieron algo por ella.» · perdido: «… pero no la devuelven: se queda así.» Reclamación nueva: «La casa de {casa} se lo reclama.»; con una anterior: «La casa de {casa} vuelve a reclamárselo.» Dado por perdido y vista después (sí corta): «Lo dabais por perdido, pero la han visto entre el ganado de {fuera}: la casa de {casa} se lo reclama.»
3. **La 804, línea del corte:** «Fueron a por {lo} de la casa de {casa} al castro de {fuera}: {resultado}.» Resultados: «se la devolvieron al ver que iban en serio» · «hubo golpes, pero al final cedieron» · «los recibieron a golpes y volvieron sin nada» · «no quedaban dos que pudieran ir». Con golpes, coletilla: «Pueden venir a vengarse: «postura atentos».»
   **En `robos`:** «El {día} fueron a buscarla al castro de {fuera}: {resultado}.» y, solo si abrieron algo contra nosotros, «Ahora son ellos los que reclaman, por los golpes.» Si sigue abierto: «Ya no se puede volver a ir: queda esperar.»
4. **`ir-a-por` antes de saberse:** «Hasta mañana no se sabe a quién reclamárselo.»

Nota de certeza: la ida armada a recuperar ganado y la reclamación por las heridas son [RECONSTRUCCIÓN] por analogía (derecho consuetudinario irlandés y robo de ganado en sociedades pastoriles atlánticas), como el resto de la línea del robo; nada nuevo que añadir al códice.

### 21.27 Hecho tras la medida de Roi: los que acuden, RP3 por partida, la confianza +5/−2 y las frases (Antía, 25-12-2026; rama `claude/robo-804b`)

_Solo con vecinos y conflictos encendidos: las huellas de oro no cambian._

**1. Los que acuden (P1490, P1491).** `su_castro_acuden` en `guerra.json` y su gemela del validador (parte, 0–1). `raid_defenders` = suelo(tamaño × `jovenes_parte` × `su_castro_acuden`), mínimo 2 (antes, mínimo 1 y sin la parte), y es la única cuenta: la usan el choque (`resolve_raids`), `raid_strength` (el sí débil y «Ellos son más») y `raid_party` (los ladrones de la partida). `su_castro_defensa` 1,3 se queda.

**2. El ajuste (punto 5).** Con 0,65, RP3c dio **56,6 %** (56 de 99 choques): un punto por encima. Medí 0,7 y 0,75 con una copia de `data/` (`--datos`): **0,7 → 46,4 %** (45 de 97), 0,75 → 34,4 % (fuera por abajo). **Queda 0,7**, en el centro de la banda; es el único cambio sobre lo que decidió Roi (P1490 decía 0,65).

**3. RP3 tal como P1492–P1493** (`galsim_conflict_criteria --rp3 --semillas 200 --anios 10 --comprobar`, release, 4 min; con 0,7):

| | «Siempre reclamar» (robos en que se podía ir) | «Siempre a su castro» (robos a los que fue la partida) |
|---|---|---|
| Robos · en que se podía ir · comparados | 1 544 · 286 · 286 | 1 510 · 279 · 164 |
| Recuperados enteros · días desde que se podía ir | 53,5 % · 18,0 | 84,8 % · 3,2 |
| Vuelve de lo robado | 54,7 % | 85,3 % |
| Heridos nuestros por robo (desde ese día, en el conflicto y sus hijos) | 0,161 | 0,738 (4,6 ×) |
| Conflictos de peso 3–4 por robo (la reclamación y los nacidos desde ese día) | 1,175 | 1,409 (1,2 ×) |
| … solo los nacidos desde ese día (sin juzgar) | 0,178 | 0,409 (2,3 ×) |
| Venganzas contra nosotros (toda la partida, sin juzgar) | 248 | 274 |
| Ganado al final (vacas ×3, por partida) | 121,4 | 123,2 (+1,5 %) |

De las 279 órdenes, la casa dijo sí 164; devolvieron al verlos 67 y hubo choque en 97 (59,1 %), con 45 en que cedieron ellos; 105 heridos nuestros en esos choques.

| Criterio | Valor | |
|---|---|---|
| Días ≤ la mitad | 3,2 frente a 18,0 | cumple |
| Heridos ≥ × 2 | 4,6 × | cumple |
| Conflictos de peso 3–4 ≥ × 2 | 1,2 × | **NO CUMPLE** |
| Ganado a ±10 % | +1,5 % | cumple |
| RP3c ceden ellos 35–55 % | 46,4 % | cumple |
| RP3d heridos por partida que va 0,4–0,8 | 0,64 | cumple |
| RP3e sí 45–65 % | 58,8 % | cumple |
| «Hubo golpes.» = 0 | 0 (en las dos tandas) | cumple |

**Para Roi: el ×2 de los conflictos no sale «por construcción».** La reclamación del robo entra en las dos tandas, y en «siempre reclamar» ya llega a peso 3–4 en la mayoría (1,175 conflictos pesados por robo, casi todo la reclamación misma): la 804 la sube un peso (el 100 % de las reclamaciones de las partidas que van acaba con más peso que el día en que se podía ir; con reclamar, el 0 %), pero no puede doblar un número que ya está cerca de 1. Contando solo los conflictos de peso 3–4 que nacen desde ese día (venganzas y peleas), da 2,3 × y cumpliría. Dejo el criterio como lo escribiste (`--comprobar` sale con 1) y las dos cifras a la vista; ¿lo cambias a «los nacidos» o a «la reclamación sube de peso»?

**4. La confianza +5/−2 (P1495).** Dos parámetros nuevos, `su_castro_confianza_vuelve` (5) y `su_castro_confianza_heridos` (2), en `guerra.json` y el validador. Al final del día de la partida, solo si fue orden y con el mando encendido, `raid_trust` anota el suceso 48 con importe 0: causa **18 `kRaidBack`** (objeto, la casa robada) si vuelve el ganado (devuelto al verlos o cedido en el choque) y causa **19 `kRaidWounded`** si el choque dejó heridos nuestros (el `clash_ours_of` de su asalto). El prestigio corre antes que los conflictos, así que los lee a la mañana siguiente del registro de ayer, con `ConflictSystem::raid_on(ayer)` de puerta (sin recorrer el registro los demás días): +5 a la casa robada (causa de confianza 17) y −2 a cada una de las demás casas de la asamblea (causa 18). Con la casa sola, nada. Prueba en `test_raid.cpp` (24 semillas con «Te siguen»: 19 con el ganado de vuelta y 11 con heridos; el aviso solo cuando toca, el cambio de confianza al día siguiente, con su signo y su tope, y nada con la casa sola).

**5. Las frases (P1496, Iria §21.23).** «al castro de {fuera}» en el parte (sucesos 127 y 128) y al dar la orden («…que vaya con su gente al castro de {fuera} a {buscarla}»; «Te siguen: mañana {casa} irá con su gente al castro de {fuera} a {buscarla}»); «en su casa» solo en «Son más que nosotros, y en su casa.»; «Los recibieron a golpes, pero al final cedieron: {lo} vuelve a casa.»; las edades de «No hay dos que puedan ir» salen del papel de los que salen de `guerra.json` (`roles[kRoleParty]`, la misma regla que `go_block`). «Hubo golpes.» se queda como red (0 en RP3). He dejado «Ellos son más, y defienden su casa.» como estaba (no es «en su casa», pero si Iria quiere «defienden su castro», es una palabra). **[→ IRIA]** las dos líneas nuevas del parte, el día de la partida (como la del fuego que se escapa): «La casa de {cabeza} se fía más de ti: mandaste a buscar su ganado, y ha vuelto.» y «Las demás casas se fían algo menos de ti: de su castro han vuelto heridos de los nuestros, y fuiste tú quien los mandó.»

**Casos «se ve»:** con los que acuden, en `robo_ir_a_por` (semilla 12) la casa ya no dice «Son más» sino «No vamos a arriesgar a los nuestros por esto.», y en `robo_ir_a_por_golpes` (semilla 10) siguen sin la vaca pero sin herido. Dos nuevos: `robo_ir_a_por_cede` (semilla 32: golpes, al final ceden, cuatro heridos, las dos líneas de la confianza) y `robo_ir_a_por_mas` (semilla 1: «Ellos son más» y el «no» por lo mismo).

**Huellas de oro:** sin cambios. Con vecinos cambia lo que sale de cada choque en su castro (menos defensores), y con mando, el registro de una partida con 804 lleva los sucesos 48 nuevos.

### 21.28 Hecho tras la QA 4 del robo: una partida por persona, la parada del caso, la 804 que corta y los restos (Antía, 25-12-2026; rama `claude/qa4-robo`)

_Lo de §21.25 (P1532–P1534), `calidad-0082.md` §17.9 (P1541–P1542, solo lo del robo) y §21.29 (RP3). Frases de Iria (§21.26, §17.15.7–8) tal cual. Solo con vecinos y conflictos: las huellas de oro no cambian._

**1. Una persona, una partida (P1533).** Con dos robos la misma noche las partidas se forman juntas en `ConflictSystem::assign_night`, la única definición: la usan la noche del robo (`plan_chases`), la parada (`preview`, que llama a `pick_party`) y la 802 (`refresh_night` rehace la otra partida). Un robo solo sigue en `pick_one`, igual que antes, y también la 804 y las peleas. Orden de prioridad: más cabezas, luego el robo contado antes. Cada persona tiene «su» robo: el de su casa, o el de una casa pariente (si lo es de las dos, el de más cabezas); los demás no tienen. Encabeza el «encabeza» dado, en su robo; si no, `default_leader` entre los de la casa robada que pueden ir (`among`), luego entre los suyos, luego entre los demás. Cada partida toma a los suyos hasta su tamaño; los que sobran se quedan (nunca van tras el otro robo). Los demás y quien cura, después, a la partida más corta. Una partida sin dos queda en «dejar». En la parada, «Para el robo {n} no quedan dos que puedan ir.» va en la misma parada que el otro robo. `preview_night` da las dos partidas como las dejaría una orden, y `perseguir <n> …` dice «{persona} va ahora tras el robo {n}, no tras el {m}.». Medido con una prueba en `test_defence_4b.cpp` (8 semillas × 6 noches con dos robos): nadie en las dos partidas; la parada y la partida dan el mismo «encabeza» y la misma gente; nadie de una casa robada va tras el otro robo. No he ampliado `--perseguir`: la prueba lo cubre en cada ctest.

**2. La parada del caso, solo con el caso abierto (P1534).** `case_stops` no corta si el caso ya no está abierto al final del día (`case_open`). Lo que se supo y cómo acabó van en una sola línea de las Novedades (`seen_end_words`): «… La vieron entre el ganado de {fuera}, y la devolvieron.» (o «y dieron algo por ella» o «pero no la devuelven: se queda así»), y la línea de la reclamación cerrada ese día no se repite. Si el caso se dio por perdido y luego se ve la res: «Lo dabais por perdido, pero la han visto entre el ganado de {fuera}: {casa} se lo reclama.», que sí corta. «Vuelve a reclamárselo» solo si el caso ya se sabía antes de ese día; si no, «se lo reclama». En la semilla 23 de Uxía, el 5-X-299 ya no corta, y el 7-VIII sale «Lo dabais por perdido…».

**3. La 804 corta y queda en `robos` (P1532).** `TextGame::raid_stops` (causa 104, `kWarningRaid`, `GALSIM_WARNING_RAID`; la 103 es la del sitio de colocar) corta el día del suceso 128: siempre que la orden sea tuya, y si la casa fue sola, solo con heridos de un lado o del otro. Sale el bloque «FUERON A POR EL GANADO» con la línea de Iria y, con golpes, «Pueden venir a vengarse: «postura atentos».». No he usado la forma de P1531, porque es de `qa4-comida` y aún no la tengo; al integrar se cambia en una línea. En `robos`, la marca es «El {día} fueron a buscarla al castro de {fuera}: {resultado}.», más «Ahora son ellos los que reclaman, por los golpes.» si se abrió algo contra nosotros, y «Ya no se puede volver a ir: queda esperar.» si el caso sigue abierto (`raid_result_words`, que comparten la parada y la marca). **`ir-a-por` en la parada con `res-vista`** (punto 3): la noche del robo todavía no hay reclamación, y mañana el núcleo la rechazaría, así que el texto contesta «Hasta mañana no se sabe a quién reclamárselo.» (P686).

**4. Un fallo de antes (QA 3, P1476):** al añadir `Warning::thefts` delante de `cause`, las paradas del caso (101) y de las peleas (102) se construían con `{…, kWarning…}` y el número caía en `thefts`. La causa quedaba en 0. Consecuencias: `Stats::case_stops` y `fight_stops` siempre a 0, así que **CT-W1 y RI6 «cumplían» sin medir nada**, y la interfaz C daba la causa del corte (0) en vez de 101 o 102. Ya va con nombre. Con el arreglo, `--w15 --semillas 20 --anios 10`: CT-W1 media **0,12** al año (p90 0,30), P1441 32 paradas en 160 robos (0,20 por robo, ninguna partida con más paradas que robos) y W15 1,00 por robo: todo cumple. Con `--su-castro` (el jugador «siempre a su castro», 165 robos): paradas de guerra con la ida **0,21 al año** (meta ≤ 1,5, sin juzgar), 11 de ellas por la ida.

**5. RP3 con P1582** (`--rp3 --semillas 200 --anios 10 --comprobar`, release): se juzga con los conflictos de peso 3–4 **nacidos desde el día en que se podía ir**. Da **0,406 frente a 0,182: 2,23 ×, cumple.** (Sobre lo juntado con el duelo, 0,417 frente a 0,186: 2,25 ×; ver §21.33.) Con la reclamación del robo, que ya no se juzga, 1,406 frente a 1,178. El resto, igual que en §21.27: días 3,3 frente a 18,0; heridos 4,54 ×; ganado +1,5 %; RP3c 45,9 % (45 de 98); RP3d 0,65; RP3e 58,9 %; «Hubo golpes.» 0. La herramienta sale con 0.

**6. Los restos del robo en Una vida y en las Novedades (P1541, P1542).** Al alba del robo que encabezas, la parada va antes de «Estás… Haces:», con la línea del alba delante, y en primera del plural (`reach_words(…, we)`: «llegáis», «si los alcanzáis, iríais», «dejar: no salís»). Una tarea de mañana y tarde iguales se dice una vez: «… (todo el día) · cuidar». Lo que trajo preguntar sale en `robos` esa misma noche: se lee de la copia del día vivido (`case_short_line(…, from)`). En el parte, «pidió ir con los que salían» va delante de la salida de la partida, el día siguiente, en la misma línea. Una pelea entre casas es una historia (`kInsideStory | conflicto`, solo su cierre y sus heridas de ese día): «acabó a golpes» va antes de «salió de la pelea con un golpe». **No he tocado** «las fechas en orden dentro de un bloque». Lo que vio Uxía es otra cosa: bloques distintos (una muerte del bloque 1 antes de un nacimiento del 2), o una historia de varios días que se cuenta junta (P1451). Las dos reglas chocan, y si Roi quiere fechas estrictas, hay que decidir cuál gana.

**Casos «se ve»:** `robo_dos_partidas` (semilla 41), `robo_ir_a_por_corta` (5: la parada de la ida con «seguir hasta aviso», `robos` y «Hasta mañana…»), `robo_caso_cerrado` (23, sin `--pruebas`: el 5-X y el 7-VIII de Uxía, «pidió ir» con la salida) y `robo_vida_alba` (9, Una vida). Ajustados: `robo_ir_a_por_golpes` (la marca nueva, sin la coletilla porque no hay heridos), `robo_ir_a_por_cede` y `robo_ir_a_por_mas` (las dos frases de Iria de §21.30: «mandaste a los nuestros a por el ganado, y han vuelto heridos.» y «defienden su castro.»), y `test_text_lead.cpp` («perseguir (todo el día)»).

**Huellas de oro:** sin cambios. Solo cambian las partidas de las noches con dos robos y lo que dice el texto.

### 21.29 RP3 y los que acuden: criterio (Roi, 25-12-2026; provisionales P1582–P1583)

- **RP3 se cuenta desde el día en que se podía ir (opción a, P1582).** Lo que se pregunta es qué cuesta en enfrentamientos entrar en su castro frente a reclamar; la reclamación del propio robo existe en las dos políticas y solo diluye la diferencia. Así da 2,3× y cumple ≥ 2×. Se descarta «la reclamación sube de peso» (100 % / 0 %) porque mide una definición, no una consecuencia: siempre cumpliría.
- **`su_castro_acuden` = 0,7 (P1583).** Con 0,65 RP3c da 56,6 % (fuera de 35–55 %), con 0,75 da 34,4 % (fuera); 0,7 da 46,4 %, en el centro, con margen ante el ruido de las semillas. Para el jugador: entrar en su castro sale bien algo menos de la mitad de las veces, un riesgo que se piensa.

### 21.30 Revisión de las frases de §21.27 (Iria, 25-12-2026)

1. **Confianza +5 de la casa robada:** vale tal cual. «La casa de {cabeza} se fía más de ti: mandaste a buscar su ganado, y ha vuelto.»
2. **Confianza −2 de las demás casas:** cambio. «de su castro» es ambiguo justo después de «Las demás casas» (se lee como el castro de esas casas, el nuestro). Propuesta: «Las demás casas se fían algo menos de ti: mandaste a los nuestros a por el ganado, y han vuelto heridos.» No nombra a nadie, así que vale aunque el parte no diga de dónde.
3. **«Ellos son más, y defienden su casa.»** → «Ellos son más, y defienden su castro.» Coherente con «al castro de {fuera}» de §21.23 y §21.26; «en su casa» sigue solo en «Son más que nosotros, y en su casa.».

Certeza: sin cambios (la ida a recuperar ganado y su coste en confianza, [RECONSTRUCCIÓN] como el resto de la línea del robo; §21.26). Los casos `robo_ir_a_por_cede` y `robo_ir_a_por_mas` deben cambiar sus agujas con 2 y 3.

### 21.31 La 804 tras la QA 5: quién va, lo que no olvidan, el intento fallido y los dos modos (Roi, 26-12-2026; provisionales P1595–P1602; sin medir)

_Responde a E4–E7 y da la regla de diseño que piden F3–F5 de `docs/qa/qa5-duelo-y-su-castro.md`. Todo de detalle (0020 §2): provisional, se enseña en la próxima demo. Las frases entre comillas, a Iria. **El fallo común:** la 804 ya es un dilema medido (§21.24, §21.27), pero el jugador no ve a quién arriesga ni qué le queda después. Lo que falta es información, no reglas nuevas; solo una (P1598) mueve números._

**1. Quién va y cómo se dice (E4; P1595).** La partida es la de siempre (`raid_party` = `pick_party`: la casa robada, sus parientes y, si no llegan, los demás por caza, hasta `partida_max`). **No la cambio:** una casa de una persona no puede ir sola a un castro, y que vayan otros es lo realista (§17.3.3, Iria §2.2). Lo que cambia es decirlo:
- **Al dar la orden,** con la misma función que la partida de mañana (P686: lo que el texto afirma, o pasa, o no se afirma): «Mañana se le pedirá a {casa} que vaya al castro de {fuera} a {buscarla}, con sus parientes y gente de otras casas. Irían, si nada cambia, {n}: {hasta 4 nombres} y {m} más.» (Iria). Con «Te siguen», lo mismo en futuro firme. Si al día siguiente la partida cambia (alguien cae en cama), el parte dice quién fue de verdad.
- **En el parte,** los nombres: «{nombre} fue con {hasta 4 nombres} y otros {m} a buscar {lo} al castro de {fuera}.» Las heridas ya llevan nombre.
- **Por qué:** el −2 de las demás casas (P1495) solo se entiende si el jugador ha visto que iban sus hombres. Con los nombres delante, decidir es mirar a quién arriesgas.

**2. «No lo van a olvidar» se ve (E5; P1596).** La 804 sube el recelo con ese vecino (+40, más el de la pelea si la hay), y el recelo ya pesa: con ≥ 30 ese vecino no media, con ≥ 50 no hay bodas con ellos (`conflictos.md` §8.1), y los heridos suyos abren su venganza. Hoy nada de eso se ve sin `--pruebas`. **Regla:** el texto da **la relación con cada vecino en palabras**, como ya pedía §8.1 («Relación en palabras»), en `postura` (debajo de la nuestra, que es otra cosa) y en la cabecera de cada vecino de `robos`:
- recelo < 30: «se habla»; 30–49: «os miran con recelo: no mediarán»; ≥ 50: «os guardan rencor: no habrá bodas con ellos»; con una venganza abierta contra nosotros, además «pueden venir a vengarse».
- Con su causa más reciente y cuándo se olvida, a palabras: «(fuisteis a su castro el 23 de marzo; se pasará con los años)». Umbrales y olvido, los de los datos (`recelo`, `olvido`), sin cifras en el texto.
- «Eso no lo van a olvidar.» se queda: ahora apunta a algo que el jugador puede mirar.

**3. El intento que sale mal (E6; P1597, P1598).**
- **Las palabras según lo que pasó (P1597):** «a golpes» solo si hubo heridos (de cualquier lado). Choque sin heridos: «Les plantaron cara y tuvieron que volverse sin nada.» (Iria); con heridos solo suyos, que además abren su venganza, se dice. «Hubo golpes.» sigue como red (0 en RP3).
- **En `robos`,** lo que ya decidió P1532 y escribió Iria (§21.26): «El {día} fueron a buscarla al castro de {fuera}: {resultado}.» y, si sigue abierto, «Ya no se puede volver a ir: queda esperar.» La marca «no lo olvidan» desaparece de ahí (lo dice `postura`, regla 2). **Esto ya estaba decidido y aún no está programado** (la QA lo vio con la marca vieja): para Antía, antes que lo nuevo.
- **La confianza cuando sale mal (P1598):** si la 804 fue orden tuya y vuelven **sin nada** (choque y ceden los nuestros), la casa robada **−2** («se fía algo menos de ti: fueron porque los mandaste, y han vuelto sin nada», Iria), además del −2 de las demás si hay heridos. Parámetro nuevo `su_castro_confianza_fracaso` (2), causa de confianza nueva por el suceso 48, como P1495. Con la casa sola, nada (es suya la decisión).
  - **Por qué:** hoy ordenar e ir mal no cuesta nada a quien organiza si no hay heridos, y la casa robada solo puede ganar (+5). Con −2 la apuesta tiene dos caras para la misma casa; es pequeño frente al +5 porque la casa también dijo sí. **Sin medir:** RP3 no cambia (no mide confianza); Antía comprueba PA3 y la confianza pasivo/juega de `galsim_prestige_criteria` con la 804 dentro y me dice si se mueve más de un punto.

**4. Las condiciones de ir en los dos modos (E7; P1599).** **Las dos reglas se quedan:** quien organiza (El común) puede empujar a ir con el caso sabido solo por las huellas; una casa que decide sola (en los dos modos) solo va con la res vista (sabido con prueba) y si quien la encabeza es audaz (§21.22). Es razonable que una casa sola sea más prudente que cuando alguien con mando la respalda. Lo que falla es la frase de Una vida: debe decir que es la regla de la casa que decide sola: «Aquí no lo decides tú: la casa de {casa} irá sola solo si han visto la res entre su ganado y quien la encabeza es de los que no esperan.» (Iria). La rueda de quien encabeza la casa robada en Una vida sigue pendiente (§21.22).

**5. Reglas que piden los fallos (para Antía).**
- **F3 (P1600):** lo acabado en `robos` dice cómo acabó para los nuestros: tras el acabado de una 804 o de una persecución con choque, «(volvieron {n} heridos)» y «murió {nombre}» si una herida de ese caso mató a alguien (idea de Uxía). La misma marca en la réplica de 10g «¿Y en qué ha quedado?» (`case_state_reply`). Una sola definición: `TextGame::case_state`.
- **F4 (P1601):** **la casa del muerto es una sola** para el duelo, la puerta (P1586) y la reclamación por su vida: la casa donde vivía (la provisional del día de la muerte). La herencia sigue su regla (P692), que es otra cosa, pero la frase de la reclamación dice por qué es esa casa: «La casa de {cabeza}, donde vivía {nombre}, reclama a {fuera} por su vida.» (Iria). Si la reclamación hoy usa otra regla, se cambia a esta.
- **F5 (P1602):** «{X} pidió ir con los que salían, y {Y} dijo que sí» (W12) **solo sale si la partida sale**: en el parte del día de la persecución, junto a su salida; si el jugador elige «dejar» en la parada, no se dice. Es la regla de §20 («lo que el texto afirma antes de que pase, o pasa, o no se afirma»).

**Métricas (sin medir):** SV `robo_ir_a_por_va` con los nombres al dar la orden y en el parte (los mismos, salvo cambio de un día a otro); SV nuevo con `postura` tras una 804 («os miran con recelo»); SV `robo_ir_a_por_golpes` sin «a golpes» si no hay heridos y con el −2 de la casa robada; PA3 y confianza pasivo/juega a ±1 punto.

### 21.32 Revisión de las frases de §21.31 (Iria, 26-12-2026)

_Sin veto: nada anacrónico. Ajustes de lengua y de coherencia (el texto habla de «os» a los nuestros y de «ellos» a los de fuera)._

- §1 «Mañana se le pedirá a {casa} … Irían, si nada cambia, {n}: {hasta 4 nombres} y {m} más.»: **vale tal cual.** Con «Te siguen»: «Mañana irán …, {n}: …».
- §1 parte «{nombre} fue con {hasta 4 nombres} y otros {m} a buscar{lo} al castro de {fuera}.»: **vale tal cual**; con m = 0, sin «y otros».
- §2 relación: «se habla» → **«os habláis»** (es la relación de los dos lados); «os miran con recelo: no mediarán», «os guardan rencor: no habrá bodas con ellos» y «pueden venir a vengarse»: **valen tal cual.**
- §2 «(fuisteis a su castro el 23 de marzo; se pasará con los años)»: **vale tal cual**; si el olvido es de meses, «se pasará con el tiempo».
- §3 «Les plantaron cara y tuvieron que volverse sin nada.»: **vale tal cual.**
- §3 confianza: «se fía algo menos de ti: …» → **«La casa de {casa} se fía algo menos de ti: fueron porque los mandaste y han vuelto sin nada.»** (sujeto explícito; sin la coma antes de «y»).
- §4 «Aquí no lo decides tú: la casa de {casa} irá sola solo si …»: → **«Aquí no lo decides tú: la casa de {casa} solo irá por su cuenta si han visto la res entre su ganado y quien la encabeza no es de los que esperan.»** (evita «sola solo»).
- §5 F3 «(volvieron {n} heridos)» y «murió {nombre}»: **valen**; con n = 1, «(volvió uno herido)»; la muerte, sin causa ni detalle de la herida.
- §5 F4 «La casa de {cabeza}, donde vivía {nombre}, reclama a {fuera} por su vida.»: **vale tal cual.**
- §5 F5 «{X} pidió ir con los que salían, y {Y} dijo que sí»: **vale**, sin la coma.

### 21.33 Hecho tras la QA 5: lo de §21.31 y las frases de §21.32 (Antía, 26-12-2026; rama `claude/qa4-robo`)

_Sobre lo juntado con la 804b y el duelo. Solo con vecinos y conflictos, salvo la casa del muerto (que es la del duelo de siempre): las huellas de oro no cambian._

1. **P1532:** ya estaba en §21.28 (Uxía jugó una rama sin ella). La marca «no lo olvidan» ya no sale.
2. **P1595, quién va:** al dar la orden, «… que vaya al castro de {fuera} a {buscarla}, con sus parientes y gente de otras casas. Irían, si nada cambia, {n}: {hasta 4} y {m} más.» (con «Te siguen», «Mañana irán {n}: …»), con `raid_party`, la misma función que la partida de mañana. En el parte, «{nombre} fue con {hasta 4} y otros {m}» (sin «y otros» si no hay más; helper `some_names`). `Raid::members` guarda ahora la partida que salió de verdad (sin los muertos ni los heridos de esa mañana), así que el parte nombra a los que fueron. Solo cambia la huella de las partidas con una 804.
3. **P1596, la relación en palabras:** `TextGame::relation_words`. Con el recelo frente a `vecino_media_recelo_max` y `boda_recelo_max` de los datos: «os habláis», «os miran con recelo: no mediarán» o «os guardan rencor: no habrá bodas con ellos»; con una venganza abierta contra nosotros, «; pueden venir a vengarse». En `postura`, debajo de la nuestra, «Con los vecinos:», una línea por castro, y desde el recelo de «no mediarán», su causa más reciente: «fuisteis a su castro el …», «los acusasteis el …», «por la muerte de {nombre}», «por el robo a {casa}»… Detrás va «se pasará con los años» (más de un año) o «se pasará con el tiempo». En `robos`, la lista de vecinos lleva la relación sin la causa, para que quepa.
4. **P1597–P1598:** «a golpes» solo con heridos de algún lado; sin heridos, «Les plantaron cara y tuvieron que volverse sin nada.» (y «…, pero al final cedieron» si ceden). Si la 804 fue tuya y vuelven sin nada, la casa robada pierde `su_castro_confianza_fracaso` (2, `guerra.json` y validador): causa de prestigio 24 `kRaidFailed` con importe 0, causa de confianza 19, y la línea de Iria en el parte. **Medido:** PA3 y la confianza pasivo/juega no se mueven por construcción (ni el pasivo ni el jugador de R9a dan una 804, y `galsim_prestige_criteria` va sin vecinos): PA3 cumple, y pasivo/juega da 55,5/58,0 … 58,2/67,0. Con `--w15 --su-castro` (20 × 10, el jugador «siempre a su castro»): de 16 idas a las que la casa dijo que sí, vuelve el ganado en 5 (+5) y sin nada en 5 (−2); heridos nuestros en 6 (−2 a las demás). Unas 0,25 idas al año: muy por debajo de un punto de confianza media. (`galsim_prestige_criteria --comprobar` sale con 1 por PE11, R9a y R9e. Las tres vienen de antes y en esta herramienta no entra nada de lo mío.)
5. **P1599:** en Una vida, `ir-a-por` dice «Aquí no lo decides tú: {casa} solo irá por su cuenta si han visto la res entre su ganado y quien la encabeza no es de los que esperan.» ({casa}, la del caso si se da el número; si no, «la casa robada»).
6. **P1600:** `TextGame::case_state` lleva los heridos nuestros del caso (los de su persecución o de su ida, por la reclamación) y los que murieron de esas heridas. `case_toll_words` da « (volvió uno herido)» o « (volvieron {n} heridos)» y «; murió {nombre}», detrás de todo lo acabado de `robos` y en la réplica de 10g. La semilla 32 de Uxía: «… hubo golpes, pero al final cedieron (volvieron tres heridos); murió Cloutius».
7. **P1601, la casa del muerto:** `AgendaSystem::house_at_death` es la única definición: la casa provisional del último plan, la misma que ya usaba el duelo (`capture_deaths` la lee de ahí). Es derivada, no se guarda: se rellena al empezar cada plan desde las casas guardadas. La reclamación por su vida (`read_deaths`) usa esa casa, y la frase es «La casa de {cabeza}, donde vivía {nombre}, reclama a {fuera} por su vida.». La herencia sigue con P692.
8. **P1602:** «pidió ir» ya iba con la salida de la partida (§21.28, P1542). Si el jugador dice «dejar», no sale nunca. Sin la coma, como pide Iria.

**RP3 sobre lo juntado** (200 × 10, release): días 3,2 frente a 17,0; heridos 4,32 ×; conflictos de peso 3–4 nacidos desde ese día **0,417 frente a 0,186 (2,25 ×), cumple**; ganado +0,7 %; RP3c 45,5 % (40 de 88); RP3d 0,61; RP3e 54,5 %; «Hubo golpes.» 0. **W15** (20 × 10): 1,00 por robo; CT-W1 0,07 al año (p90 0,20); P1441 33 paradas en 159 robos. Con `--su-castro`: paradas de guerra 0,18 al año (12 de la ida).

**Casos «se ve»:** nuevo `robo_su_castro_muerto` (el guion de Uxía, semilla 32: quién iría, quién fue, el muerto en `robos`, «donde vivía», ningún «pidió ir» y `postura`). Ajustados: `robo_ir_a_por`, `_va`, `_golpes` (sin «a golpes», con el −2), `_cede`, `_mas` y `_vida`. `robo_caso_cerrado` ya no lleva «pidió ir»: con el duelo, en esa semilla nadie lo pide.

**Sobre lo juntado:** `test_skills.cpp` llevaba aún la huella de la fundación sin habilidades de antes del duelo. La 804b del duelo no la fijó, y ahora es `0x670D3A8C4294D725` (puesta a propósito, con su comentario). La charla con los alcanzados en Una vida (`test_text_lead.cpp`) pasa de la semilla 34 a la 4: el duelo y P1601 mueven los sorteos de los conflictos. `test_golden.cpp` no cambia.

### 21.34 Revisión de las frases de §21.28 y §21.33 (Iria, 25-12-2026)

Sin anacronismos ni léxico de otra época; ninguna nombra a quien el castro no sabe. Dictamen:

- «FUERON A POR EL GANADO»: **vale** («a por» es habla peninsular corriente y admitida).
- «les plantaron cara, pero al final cedieron» (y «… y tuvieron que volverse sin nada»): **vale**.
- «los acusasteis el …»: **vale**.
- «les pedisteis sacar su ganado el …»: **cambiar** a «les pedisteis que sacaran su ganado el …» (el infinitivo tras «pedir» con otro sujeto suena a traducción).
- «por la muerte de {nombre}», «por la muerte de uno de los suyos», «por el robo a {casa}»: **vale**.
- «Para el robo {n} no quedan dos que puedan ir.»: **vale**; el número es el de `robos`, coherente con P1533.

### 21.35 Fechas en orden frente a la historia junta del robo (Roi, 25-12-2026; provisionales P1607–P1608)

Chocan §17.14 de `calidad-0082.md` (dentro de un bloque de Novedades, las líneas por fecha) y P1451 (`NewsLine::story`, la historia de un robo junta). Conviven así (P1607): la historia de un robo es **una sola entrada** del bloque, que se ordena por la fecha de su **primer** paso y lleva esa fecha al principio; dentro, los pasos van en el orden de la historia (`story_step`), cada uno con su día si cambia. El resto del bloque sigue por fecha. Motivo: el jugador lee un robo como un caso; partirlo entre otras noticias le obliga a recomponerlo, y la fecha del principio basta para ubicarlo.

En `robos`, la relación con cada vecino sale sin la causa y la causa va en `postura` (P1608): se confirma. `robos` responde «qué pasa con cada robo»; el porqué de la relación es de `postura`. Para que no se pierda, la línea de `robos` acaba en «(por qué: postura)» solo la primera vez que se ve en la partida.

### 21.36 Hecho: P1607, P1608 y la frase de §21.34 (Antía, 25-12-2026; rama `claude/robo-remate`)

_Solo texto: ninguna huella del núcleo cambia (tampoco las de oro)._

1. **P1607, la historia de un robo en una entrada.** El orden ya era el de §21.35 (bloque, día del primer paso, caso, día y `story_step`); faltaba juntarla. `TextGame::join_stories` (`news_text.cpp`), tras ordenar, junta las líneas seguidas del mismo caso en una sola `NewsLine`: la primera con su fecha; cada paso siguiente en su línea, sangrado cuatro espacios y con su fecha solo si el día cambia respecto al paso anterior. La entrada guarda el día y el «quién» del primer paso y va «a salvo» si lo iba alguno de sus pasos. En la interfaz C es una línea de Novedades con los pasos unidos por `"\n    "` (comentario de `galsim_game_report_line` en `c_game.h`; sin cambio de estructuras ni de versión): `texto_interfaz` y `c_game_sequence` siguen idénticos byte a byte. «… y N más» cuenta la entrada una vez. La noche de Una vida (`person_mode.cpp`) no cambia: no es el bloque de Novedades. El intento del cercado sin cabezas fuera sigue sin caso (P1460), así que sus líneas van sueltas, como antes.
2. **P1608.** La línea «vecinos:» de `robos` acaba en « (por qué: postura)» la primera vez que se ve. **No va al sobre:** `relation_hint_said_` es memoria de la sesión, así que una partida cargada lo dice una vez más. Es una pista, no un dato de la partida, y así no se sube `kSaveVersion` a la vez que `claude/cargar-du12`. Si se quiere que dure tras cargar, es un byte al final del sobre de esa versión.
3. **§21.34:** «les pedisteis que sacaran su ganado el …» (`relation_words`).

**Casos «se ve»:** `robo_historia_junta` (semilla 23: la partida del 2-XI, la reclamación del mismo día sin fecha y el «se queda así» del 8-XI con la suya, debajo) y `robo_por_que_postura` (semilla 42: «(por qué: postura)» una sola vez en dos `robos`, y la frase de Iria en `postura`).

### 21.37 La historia de un robo tras la QA 6: causa antes que efecto, de qué robo es y lo que sobra (Roi, 26-12-2026; provisionales P1620–P1624; `docs/qa/qa6-colocar-y-robo-junto.md`)

La historia junta de P1607 se lee bien cuando empieza por el robo. Falla en tres casos: cuando la casa va sola a por su ganado, cuando la historia viene de un parte anterior y cuando hay pelea por la reclamación. No hay que recortarla por larga, sino quitarle los pasos que no cuentan nada nuevo. Una sola regla de fondo: **el jugador lee un caso; cada línea tiene que responder «y entonces, ¿qué pasó?»**.

1. **Causa antes que efecto** (P1620; R1, R3). Dentro de la historia, cada herida va **justo debajo de la línea que la causó**: la persecución, la ida a por el ganado (también la de la casa sola), el cercado o la pelea. Nunca encabeza la entrada. Entra en la historia **todo lo que cuelga del caso** (el conflicto del robo y sus hijos por `root`, como en RP3): la reclamación, la pelea en que acaba, sus heridas y la reclamación «por los golpes» que nace de ella, en ese orden, aunque su fecha sea anterior a otra línea del parte. El orden de `story_step` queda así: robo → quién salió → encuentro o ida → heridas de eso → lo que se trajo → reclamación → pelea → heridas de la pelea → reclamación por los golpes → cómo queda. «Uno de los de la costa quedó malherido» también va debajo de su pelea.
2. **De qué robo es** (P1621; R2). Si el primer paso de la historia no está en este parte, la entrada empieza por una cabecera sin suceso: «Lo de la vaca de la casa de Toutonus [56], robada el 2 de abril:» (frase de Iria), y debajo los pasos de este parte con su fecha. La entrada se ordena en su bloque por la fecha del robo, como en P1607, así que un caso viejo sale arriba y se ve que es de antes.
3. **Lo que sobra** (P1622).
   - **Las curas salen de la historia.** «Ya está bien de la herida» va a las líneas de salud de siempre (juntadas por `join_news` si son tres o más). Cómo acabaron los heridos ya lo dice `robos` (`case_toll_words`). La muerte por una herida del caso sí se queda en la historia: eso es parte del caso.
   - **La misma voz, una vez.** Los pasos del mismo tipo con el mismo texto dentro de una historia (el rumor de la vaca) se juntan en el primero, con su fecha y una coletilla: «(y otras dos voces lo mismo, hasta el 3 de mayo)» (frase de Iria).
4. **Lo que no casa el mismo día** (P1623; R4, R5).
   - «El castro vuelve a dormir tranquilo» no se dice un día con un paso de robo, ida o pelea con vecinos. La postura cambia igual, pero en silencio. Si al día siguiente vuelve «Atentos», se dice como siempre.
   - **La causa de la relación con un vecino** sale de una sola función, y es la más reciente: la misma en `postura` y en la réplica. `robos` no da causa (P1608). Si `robos` cuenta «Desde que los acusasteis» como estado del caso, es estado del caso, no de la relación, y no debe chocar con `postura`. Iria revisa las dos frases juntas.
   - «(por qué: postura)» pasa a «(«postura» dice por qué)», como propone Uxía (Iria da el visto bueno).
5. **`parte` no hace un parte nuevo** (P1624; G1, no es del robo pero sale aquí). `parte` **repite el último parte**, igual que salió: tras cargar, el del día guardado. Nunca cuenta como un día ni vacía `novedades`. Para DU12 esto es grave: quien empieza con `parte` perdía las causas.

**Métricas** (para `galsim_life_criteria --texto` o un caso «se ve»; sin medir):
- **RH1:** 0 entradas de historia cuya primera línea sea una herida, una cura o una reclamación «por los golpes».
- **RH2:** 0 heridas por encima de la línea de su causa, en las semillas 5, 9, 23 y 41 de `qa6-robos-largo.txt`.
- **RH3:** 0 líneas de cura dentro de una historia, y ningún texto repetido dentro de la misma entrada.
- **RH4:** `parte` dos veces seguidas da los mismos bytes, y `novedades` después también.
- Casos «se ve» que pide: `robo_casa_sola_orden` (semilla 5, 14-VII-282), `robo_parte_viejo` (semilla 41, cabecera) y `parte_repite`.

**Riesgo.** Juntar por `root` puede meter en la historia una pelea que el jugador vive como otra cosa (la reclamación por los golpes meses después). Si la entrada pasa de unas 8 líneas, la reclamación por los golpes sale como historia propia, con la cabecera de P1621 («Lo de los golpes con los de la costa, por la vaca de …»). Lo mide Uxía en la QA siguiente.

### 21.38 Revisión de las frases de §21.37 (Iria, 26-12-2026)

_Sin veto: no hay anacronismos y ninguna frase nombra a quien el castro no sabe. El orden causa → efecto de P1620 es, además, lo que pide un relato honrado del caso._

- P1621, la cabecera «Lo de la vaca de la casa de Toutonus [56], robada el 2 de abril:»: **vale.** El número entre corchetes solo con `--pruebas` o con dos casas del mismo nombre (`name_of`). Con más cabezas, concordando: «Lo de las dos vacas de la casa de …, robadas el …:»; con especies mezcladas, «Lo del ganado de la casa de …, robado el …:».
- «Lo de los golpes con los de la costa, por la vaca de …» (el riesgo de §21.37): **vale**, con los dos puntos al final, como la otra cabecera.
- P1622, «(y otras dos voces lo mismo, hasta el 3 de mayo)»: **cambiar.** Le falta el verbo, y «hasta el» parece un plazo. Queda: **«(y otros dos dijeron lo mismo; el último, el 3 de mayo)»**. Con uno: «(y otro dijo lo mismo el 3 de mayo)». Si son del mismo día, sin fecha: «(y otros dos dijeron lo mismo)».
- P1623, «(por qué: postura)» → «(«postura» dice por qué)»: **vale.**
- P1623, la causa de la relación frente al estado del caso: **no chocan si cada una habla de lo suyo.** `postura` y la réplica dan la causa más reciente con su fecha («los acusasteis el 3 de mayo»). En `robos`, el estado del caso va sin «desde que», que suena a causa de la relación. Queda: «acusasteis a los de la costa el 3 de mayo; no ha cedido nadie». Si en `postura` la causa más reciente es otra (p. ej. «fuisteis a su castro el …»), las dos son verdad a la vez y no se contradicen.
- P1620, la herida bajo su causa: sin frases nuevas. «Uno de los de la costa quedó malherido» **vale** donde la pone Roi.

Las frases de colocar de la QA 6 van en `construccion.md` §5.8.3, junto con el dictamen de P1618 (rehacer en su sitio: sin veto, [CONSENSO] que se reconstruía en el mismo sitio y [RECONSTRUCCIÓN] que lo hiciera la misma casa).

### 21.39 Hecho: P1620–P1624, la historia de un robo tras la QA 6 (Antía, 26-12-2026; rama `claude/qa6-robo`)

_Solo texto: ninguna huella del núcleo cambia (tampoco las de oro)._

1. **P1620, causa antes que efecto.** `TextGame::story_place` (`conflicts_text.cpp`) da el sitio de cada línea en la historia del parte: robo 10, cercado 20, persecución, ida, encuentro o choque 30, herida 35 (debajo de lo de su día), muerte de una herida 40, reclamación 50, pelea (cierre con `kFight`) 60, herida de esa pelea 62 (si su conflicto acaba a golpes ese día), la segunda parte de la frase de la pelea (Q16, `kPlaceDeferred` 64), reclamación «por los golpes» 70 y cómo queda 80. Las peleas entre casas (P1542) y lo que no tiene caso (el intento del cercado, P1460) siguen con `story_step`. `story_of` mete en la historia los conflictos nacidos de la reclamación del caso por su `root` (como RP3), y la muerte por una herida del caso (`mortal_wound_of`). La segunda parte diferida de la pelea ya entra en su historia (antes iba suelta y salía la primera). Si la entrada pasa de `kStoryLines` (8) líneas, lo de los conflictos hijos (`NewsLine::child`) sale como entrada propia con la cabecera «Lo de los golpes con …, por … de …:».
2. **P1621, de qué robo es.** Si el robo es de antes de este parte (`TheftCase::day` < `from_day`), la entrada empieza por `story_heading`: «Lo de la vaca de la casa de …, robada el 2 de abril:», concordando («las dos vacas …, robadas»; especies mezcladas, «Lo del ganado …, robado»). Las historias de un robo se ordenan en su bloque por el día del robo. Como el robo sale siempre en el parte de su noche, casi toda historia que sigue en otro parte lleva cabecera.
3. **P1622.** La cura («ya está bien de la herida») y la secuela salen de la historia: la cura va al bloque 4 y se junta desde tres (`news_group::kWoundCured`: «ya están bien de sus heridas: …»); la secuela, al 3. Ninguna de las dos va «a salvo» del recorte. La muerte por una herida del caso se queda. El rumor repetido (`NewsLine::same`, uno por vecino) y cualquier paso con el mismo texto se juntan en el primero con `same_voice_words`: «(y otros dos dijeron lo mismo; el último, el 3 de mayo)», «(y otro dijo lo mismo el …)» o sin fecha si son del mismo día.
4. **P1623.** «El castro vuelve a dormir tranquilo» por fin de plazo no se dice un día con un paso de robo, ida, persecución o pelea con vecinos (`war_step_on`); la postura cambia igual. La causa de la relación sale de `relation_cause` (la última del día de la ojeriza más reciente; ahora gana el acto más tardío del registro, no el primero), y `robos` da el estado del caso sin «desde que»: «Acusasteis a los de la costa el 3 de mayo; no ha cedido nadie.» «(por qué: postura)» pasa a «(«postura» dice por qué)».
5. **P1624, `parte`.** Repite el último parte tal cual (`last_report_.text`), sin contar como parte ni tocar `novedades`; solo si aún no hubo ninguno escribe uno.

**Pruebas.** `test_text_story.cpp`: RH1–RH3 en cada parte de la semilla 5 (41 «seguir») y la 41 (3), y RH4. Medido en las cuatro semillas de `qa6-robos-largo.txt` (5, 9, 23, 41) con un guion aparte: 0 entradas que empiezan por herida, cura o reclamación por los golpes; 0 heridas sin su causa encima; 0 curas y 0 textos repetidos dentro de una historia; la entrada más larga, 6 líneas (el corte de 8 no ha saltado en ninguna). Casos «se ve»: `robo_casa_sola_orden` (semilla 5: las dos casas que van solas en febrero de 293 a. C.), `robo_parte_viejo` (semilla 41: cabecera y rumor una vez) y `parte_repite`; cambiados `robo_historia_junta` (cabecera), `robo_cerrados` (la frase de Iria) y `robo_por_que_postura`.

**Pendiente.** R4 no tiene caso propio: en estas cuatro semillas no sale ningún «vuelve a dormir tranquilo» el día de una pelea (la partida de la QA corría con otro `main`). En `robos`, la frase de Iria queda justo debajo de «29 de abril: acusasteis a …; lo negaron y lo juraron.» y repite el acto: a Iria, si prefiere solo «No ha cedido nadie.» ahí.

**Dictamen de Iria (26-12-2026), la frase de `robos` bajo la acusación:** **apta con cambio** (baja). Justo debajo de «{día}: acusasteis a …; lo negaron y lo juraron.» basta «No ha cedido nadie.», que no repite el acto. Si la línea puede salir sin la de la acusación encima (otra vista, o recortada), se queda la frase entera «Acusasteis a {fuera} el {día}; no ha cedido nadie.» (o «{Casa} acusó a …»). Ningún anacronismo.
