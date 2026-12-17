# 0063 · BORRADOR · Plan técnico de C1 + G1: conflictos, robos, defensa mínima, agravios y vecinos simplificados

- **Estado:** borrador de Antía (17-12-2026), sin programar. Se cierra como ADR cuando empiece la etapa 1.
- **Base:** `diseno/conflictos.md` §11–§12, `diseno/guerra.md` §9.1 y sus W, decisión 0060 (orden de programación: tras el mando), `historia/castros/vecinos-de-castrolandin.md` §2 y §2.1, ADR 0062 (mando).

## 1. Sistemas (todos registrados detrás de `PrestigeSystem`, apagados y sin estado hasta encenderse: ninguna huella de antes cambia)

1. **`NeighbourSystem` (`neighbours.hpp`, `data/vecinos.json`).** Un registro agregado por vecino (Alto do Castro, Meira, Xinzo, Montesandeu, Castroloureiro y «los de fuera»): tamaño, hambre (de su año agrícola, sin simular a su gente), fama, parentesco, recelo, postura y ganado robado con su dueña anotada (P467). Un paso al día por vecino; la noche del robo, sorteo con su flujo (`NGHB`). No escribe en nadie: deja `theft_tonight()` para el siguiente.
2. **`ConflictSystem` (`conflicts.hpp`, `data/conflictos.json` y `data/guerra.json`).** El objeto conflicto (ids densos que no se reutilizan, guardado y en la huella), M0–M3 por vencimiento (agenda de vencimientos como la demografía, 0029), desenlaces, factores, recelo y olvido, agravio de una vida, compensaciones, y lo de G1: postura, plan por papeles, persecución y choque resuelto (flujo `CNFL`). Los disparadores se leen **del registro del día y del estado de los otros por casa o por sitio**, nunca persona contra población (0041): sucesos de las zonas en sitios compartidos (vecinos §2.1), dilema 202, fiestas de la agenda, herencias (muertes del día), quema que se escapa (cuando llegue M1) y el robo del vecino.
3. **Quién ejecuta qué (nadie escribe en otro sistema):** la comida lee `transfers(día)` (cabezas y kcal que cambian de casa) al día siguiente, como `delivered_kcal`; la agenda lee `defence_view()` al empezar el día (vigía, ganado junto a las casas, «En peligro», los que salen) con su propósito de azar nuevo; las necesidades leen `wounds()` (días en cama y rendimiento); la demografía mata con `kill(…, death_cause::kViolence)` (causa nueva, restada del fondo como P403); el prestigio gasta con `can_spend` + suceso 48 (zanjar = causa 5, ya reservada; mediar, defensa y convite, causas 6–8 nuevas).

## 2. Datos

- `data/conflictos.json` (§11.5: parámetros, causas, desenlaces, factores, compensación, violencia), `data/vecinos.json` (registros de Iria con `certeza` y `fuentes`; Alto do Castro lee su tamaño de la población simulada) y `data/guerra.json` (postura, papel, robo, persecución, choque, pedir ir). **Heridas en `necesidades.json`** (las lleva `NeedsSystem`, que ya tiene la cama). Cada uno con su cargador, su lista gemela en `validar_datos.py` y su caso en `test_robustness.cpp`. Códigos densos y fijos, solo se añaden.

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
