# 0063 · Plan técnico de C1 + G1: conflictos, robos, defensa mínima, agravios y vecinos simplificados

- **Estado:** aceptado (17-12-2026) con la revisión de Roi (§8, P659–P664). Etapas 1 (§9) y 2 (§10) hechas; las demás, pendientes.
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
