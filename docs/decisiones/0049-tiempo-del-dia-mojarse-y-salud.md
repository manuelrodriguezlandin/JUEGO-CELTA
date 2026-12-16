# 0049 · Tiempo del día, mojarse y la salud (etapa A2a de las necesidades)

- **Tipo:** técnica (aplica la parte C del contrato `docs/diseno/necesidades-y-persona-contrato.md`, §22–§35, P393–P407, aprobada por Iria)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/necesidades` hasta que Breogán la integre tras la QA)
- **Relacionadas:** 0047 (etapa A1), 0048 (decisión del director: mojarse y enfermar jugable, clima con efectos), 0031 (comida y su tiempo del año), 0007 (demografía de fondo), 0041 (presupuestos)

## Decisión

1. **Tiempo del día como función pura** (`weather.hpp`, `weather_year`, `DailyWeather`), no como sistema: lluvia por tramo (mañana, tarde, velada, noche: seco, orballo, lluvia, temporal), helada al amanecer y calor de tarde. Cadena de dos estados por año agrícola (1 de octubre), con los días de lluvia, helada y calor de cada mes (`clima.json`, registros `dia_mes`, §23.3), la persistencia y los modificadores del año de la comida (año lluvioso, sucesos húmedos con `meses_lluvia`, verano seco). Flujo propio `WDAY` por (año, día): no toca el azar de nadie y no se guarda (se recalcula). El día 0 del año agrícola usa la base sin modificadores (opción 2 de §23.2). **Confirmado con la huella:** el tiempo del año de la comida y sus sucesos son idénticos con y sin necesidades (`test_needs.cpp`), y la huella de la fundación sin necesidades sigue siendo `0x53FEBD2F79C6C133`.
2. **Mojarse y secarse** dentro de `NeedsSystem`, con cuotas enteras de 2^20 (sin `Fixed::ratio` en el bucle del día). Cada actividad tiene en `necesidades.json` su comportamiento con `lluvia` y con `orballo` (`a_cubierto`, `aplaza`, `vuelve`, `sigue`). Secarse primero en casa salvo las que «siguen»; el sayo se seca en la velada y se duerme con él; la noche al raso o en abrigo con temporal gotea.
3. **La agenda aplica la lluvia** (`kPurposeRain`, derivados `rain_moved` y `carer_of`, no guardados): lo cubierto cerca de casa pasa a casa; lo aplazado se replanifica entre lo de casa; relevo del pastoreo dentro de la casa si el de la mañana se empapó; quien está en cama descansa en casa; una casa con calentura dedica una franja de día a `cuidar` (dos con mal de pecho).
4. **Catarro y mal de pecho** (`run_health`, flujo `HLTH` perezoso): inicio por estación × vulnerabilidad × frío, por mojarse de más y por contagio dentro de la casa (`1 − (1 − c)^k`); calentura en cama; complicación a mal de pecho con riesgo diario por bisección; inmunidad tras curarse. Sucesos nuevos `kCatarro` (27, valor = causa + 4 si hay calentura) y `kChestIllness` (28).
5. **Muerte por mal de pecho:** `death_cause::kRespiratory` (4). La necesidad marca a quien muere (`kDying`) y la demografía lo mata **a la mañana siguiente**, al empezar su día: así la cuenta de la comida de ese día cuadra al entero.
6. **P403, restar y no sumar:** cuando a alguien de un castro con salud le toca una muerte de fondo, con la `parte_respiratoria` de su tramo (0,05 · 0,08 · 0,11 · 0,21 · 0,24; primer año incluido) se le perdona y se vuelve a sortear su muerte con la tabla de vida condicionada (`redraw_death`; flujo `kTagRespiratory` = 9).
7. **Ánimo del clima** (`weather_mood`, −10 a +5) guardado y sin efecto (gancho, P404).
8. **Bloque guardado versión 2** (`kBlockVersion`): por persona seguida, exceso mojada, días seguidos, calentura, contagio, inmunidad, duración del mal de pecho, causa, fuente, cuidado y ánimo. La versión 1 sigue cargando si sus campos reservados están a 0. La robustez prueba la versión futura 3.
9. **Opciones de prueba** `NeedsSystem::TestOptions` (sin la regla de la lluvia, sin salud, sitio forzado, días de hambre) solo para los criterios; no entran en la partida.
10. **Texto:** línea «Tiempo de hoy», cada catarro con su causa (agrupados por casa y día), el mal de pecho y su muerte; `gente` y `agenda` añaden tos, calentura, empapada, mal de pecho y convalecencia.
11. **Huella de oro de la fundación:** cambia a propósito a `0x02ECFAAEDFBF57A6` (antes `0xA92DBCF74804E1A1`, 0047).

## Cifras (`galsim_needs_criteria --comprobar`: 20 semillas N, 100 semillas de salud × 3 años, 100 partidas × 30 años; release)

| | Objetivo | Medido |
|---|---|---|
| N1–N11 | como en 0047 | todos OK; N10 = 0 también con la 104 a 12 h (P409) |
| S1 | catarros por persona y año: adultos 1–2,5; menores 1–3 | 1,87 y 1,78 |
| S2 | ≥ 55 % de octubre a marzo | 61 % |
| S3 | días perdidos 1–4; tos ≤ 15 | 2,20; 10,9 |
| S4 | mojada 15–40 %; contagio 15–40 % | 32 % y 30 % |
| S5 | sin la regla de la lluvia: episodios −50 %, catarros −30 % | −70 %; −44 % |
| S6 | cabaña frente a abrigo con hambre: catarros ≤ 1/2, muertes ≤ 1/3 | 1,74 frente a 5,37; 9,7 frente a 85,0 |
| **S7** | 5–15 muertes por 100 partidas-año; ≤ 30 % de las muertes de cada tramo | 10,3; por tramo 8 %, 12 %, 15 %, 29 %, **51 %** (65+) → **NO** |
| **S8** | cada tramo ±5 % de sin salud; infantil 0,30 ± 0,015 | infantil 0,319 (sin salud 0,320); 1–4 +3,3 %; 5–49 +5,8 %; **50–64 +13,2 %; 65+ +22,3 %** (220 años-persona) → **NO** |
| S9 | ≤ 1 % de partidas con un año de > 3 muertes | 0,0 % |
| S11 | episodios > 3 h 5–20; ≥ 50 % ganado y siega | 14,2; 67 % |
| S12 | minutos de obra perdidos 10–25 % | 20 % |
| S13 | «harta de lluvia» 3–20 días | 18,4 |
| **S14 / N12** | ≤ 150 ns por persona con necesidades y día | **153 ns** con la máquina libre (166 con carga; A1: 86–110) → **NO por poco**. `galsim_bench --fundacion --perfil`: necesidades 59–62 ns por persona-día de toda la fundación (≤ 100 de 0041), agenda 645 (620 sin necesidades; ≤ 1 000) |

**K1–K11 vueltos a medir** (`galsim_build_criteria --semillas 200 --largas 20 --anios 50`): todos OK salvo **K4a: 23,3 %** (33 487 frente a 43 657 m²; antes 18,0 %). K1 96,5 % (peor partida 55,6 %), K3 909 h, K10 7,4 %. No se ha cambiado el diseño: la palanca que nombra §26 es que `construir` «vuelva» en vez de «aplazar».

**Lectura de S7/S8:** el fondo se resta bien en los jóvenes, pero en 50–64 y 65+ el mal de pecho mata más que la parte que se resta (29 % y 51 % de sus muertes frente a 21 % y 24 %). Para que S8 cuadre harían falta partes de ~0,33 y ~0,6 (la segunda choca con la cuarta parte que Iria da por analogía), o menos complicación o letalidad en los viejos. Es diseño: va a Roi. 65+ tiene pocos casos (220 años-persona).

## Tras P411–P414 (Roi, 16-12)

- **Datos:** complicación × 1,8 en 50–64 y × 2,5 en 65 o más; letalidad de 65 o más 0,35 (P411). `construir` «vuelve» con orballo y con lluvia y solo «aplaza» con temporal: campo opcional nuevo `temporal` en cada `dureza` (si falta, vale lo de `lluvia`; P412). Huella de oro de la fundación: `0x55A69332AFCCB040`.
- **S7 y S8 con viejos:** `galsim_needs_criteria` suma a las 100 partidas de 30 años 40 castros de 150 personas con la estructura de edades de fondo y todo encendido, 15 años (`--viejos`, `--anios-viejos`, `--personas-viejos`); 65 o más pasa de 220 a 3 113 años-persona. S8 compara con y sin salud tramo a tramo, primer año incluido (±5 %).
- **Medido:** S7 OK (6 %, 13 %, 16 %, 22 %, 20 %). S8: primer año −0,5 %, 1–4 +4,2 %, 50–64 −1,5 %; **5–49 +6,6 % y 65 o más −10,4 % no cumplen** (el mal de pecho da el 16 % de las muertes de 5–49 frente a una parte de 0,11, y el 20 % de las de 65 o más frente a 0,24). S12: 15 % de obra perdida (antes 20 %). **K4a 22,5 %** (antes 23,3 %; pide 5–20 %). **N8: horas por cabaña +13 %** (pide ±5 %; antes +3,9 %): volver a casa a secarse alarga las obras. **K11:** 11 fallos en 47 481 comprobaciones, todos en la semilla 74: una casa de la agenda formada por un niño de 6 años solo, en un abrigo, que la asamblea no cuenta; es un caso raro de las casas provisionales que el camino nuevo de P412 destapa, no de la lluvia.
- P413 y P414: confirmadas; P414 entra con B1 (ADR 0050).

## Tras P415–P419 (Roi, 16-12)

- **Datos:** las partes de P403 pasan a ser las medidas: 0,06 · 0,13 · 0,16 · 0,22 · 0,20 (P415). `siembra_coste_norma` baja a 0,40 (P416). Se añaden dos parámetros: `coste_velar` (12) y `complicacion_salir` (1,5).
- **P419:** la complicación se sortea al final de cada día de calentura. La probabilidad de §28.1 (edad, hambre, agotada) se reparte entre los días medios de calentura (3), igual que la letalidad. Cada día lleva sus factores: frío o mojada esa noche, nadie la cuidó ese día y, para la persona llevada, que saliera de casa. Repartirla entre los días de calentura de cada persona habría pedido guardar su duración; con la media no cambia el formato.
- **S8, después de P419:** salía 50–64 −7,4 % y 65+ −5,8 %, porque el mal de pecho mataba menos que lo restado. Como pide P415, se ajustó la complicación del tramo y no la letalidad, aunque al alza: `complicacion_madura` 2,2 (antes 1,8) y `complicacion_vieja` 3,8 (antes 2,5).
- **Medido** (100 partidas de 30 años y 40 castros con viejos de 15 años):
  - S7: 6 · 11 · 15 · 23 · 20 %.
  - S8: primer año −1,1 %, 1–4 +0,3 %, 5–49 −0,2 %, 50–64 −3,0 % y 65+ +0,2 %. **Todos cumplen.**
  - S6: 11,0 frente a 84,3.
- **K1–K11 cumplen todos** (200 semillas y 20 × 50 años). K4a da **20,0 %**, justo en el límite. K11 da 0 fallos.
- **N8 cumple** con la regla de P417 (horas +13,0 %, dentro de −5 a +15 %). No hay otra forma de separar «con el tiempo del día y sin necesidades», porque el tiempo del día solo existe con las necesidades.
- **N12:** 150–152 ns con la máquina cargada.
- **K11, la causa:** dos huérfanos hermanos menores de edad se juntaban entre sí, por la regla de los hermanos, y la regla del huérfano solo miraba a los niños solos. Así quedaba una casa sin ningún adulto. Ahora la regla del huérfano mira las familias sin adultos, y los hermanos se van juntos con el pariente adulto más cercano (`provisional_households`).
- **Huellas de oro:** la de la fundación es `0xD7B73226686939C3`; sin necesidades, `0x871826ED82AE9FD7` (por P416).

## Lo que se interpretó (para Roi)

- Con orballo, lo que «aplaza» con lluvia sigue (construir, que «vuelve», también vuelve).
- El relevo del pastoreo solo dentro de la casa (aún no hay vecera).
- La racha de días de lluvia empieza de cero el 1 de octubre.
- S13 cuenta los días con racha ≥ 6 (cota alta de la palabra).
- «Sin nadie que cuide» de la complicación = nadie capaz en la casa.
- Las muertes por mal de pecho se anotan a la mañana siguiente (punto 5).

## Consecuencias

- Todo castro con necesidades tiene tiempo del día; los demás no pagan nada.
- La huella de la fundación con necesidades cambia; las pruebas que fijan huellas antiguas siguen apagando las necesidades.
- Pendiente de Roi: K4a, S7/S8 en los viejos y el coste (S14).
