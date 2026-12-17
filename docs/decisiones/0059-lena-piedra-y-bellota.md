# 0059 · Lo que traen las zonas se gasta: leña, piedra y bellota (28b)

- **Tipo:** técnica (aplica la decisión 0058 §5, pregunta 28 → b, y las provisionales P510, P511, P512 y P517). Los umbrales son de Roi y de Iria; lo añadido al medir está marcado como provisional.
- **Fecha:** 2026-12-17
- **Estado:** aceptada (Roi, P592–P595; Iria, apta con cambios)
- **Relacionadas:** 0055 (zonas y encargos), 0047 y 0049 (necesidades), 0043 (construcción), 0031 (comida), 0041 (fluidez)

## Contexto

Con 0055 las zonas traían leña, piedra y comida, pero «no se notaba»: la leña se quemaba y nadie pasaba frío, la piedra se amontonaba y la obra no la usaba. El director eligió la «b» de la pregunta 28: lo que traen las zonas se gasta, y sin zonas la gente se apaña sola, pero peor.

## Decisión

1. **Las zonas cuentan desde la fundación** (`FoundingOptions::zones` pasa a `true`; con la agenda encendida). La leñera existe desde el primer día, sin ninguna zona marcada. También en «Una vida», donde las órdenes de zona siguen vetadas: así el mundo de las dos formas de jugar es el mismo (lo exige `test_life.cpp`). **En «Una vida» la comunidad marca sola las zonas sugeridas el primer día (P594):** `create_founding` envía las órdenes de `suggested()` y `LifeSystem::allow_community_orders` deja pasar esas (las de número ≤ la última; se guarda al final del bloque de la vida); las de la persona siguen vetadas. `test_life.cpp` compara la huella de las zonas de Una vida con la de El común con las sugeridas marcadas. **Cambian las huellas de oro de la fundación**; las pruebas que fijan huellas antiguas apagan `zones`.
2. **La leñera (P510).** Al final de cada día cada casa aparta la leña de la noche siguiente (`burn_wood`): 1 carga de noviembre a marzo y 0,4 el resto (Iria, `trabajo-tiempos-y-rendimientos.md` §5.1). Si no llega para todas, unas casas la tienen entera (por turnos que cambian cada día) y las demás pasan **fuego pobre** (leña verde o húmeda, que humea, o tojo y brezo, que arden vivos pero se consumen enseguida; Iria) [RECONSTRUCCIÓN]; **sin fuego** solo si además esa tarde hay temporal o en la casa no queda nadie de 12 años o más que no esté en cama. Se guarda la lista de casas sin fuego entero (`CastroZones::hearths`) y las necesidades la leen esa noche (`NeedsSystem::set_zones`, `hearth_of`): fuego pobre resta `fuego_pobre_c` (2 °C), seca la ropa a la mitad (`fuego_pobre_secar`) y su humo multiplica por `fuego_pobre_catarro` (1,5) el catarro y el paso a mal de pecho; sin fuego resta `sin_lena_c` (4 °C) y en casa no se seca nada. Quien duerme fuera (orden 602) no lo nota.
3. **La gente se apaña sola (P510).** Si la leñera queda para menos de `lena_aviso_dias` (7) al gasto del mes, la agenda manda por la tarde a una persona por cada `lena_reaccion_casas` (3) casas, una por casa como mucho, de lo que puede esperar (los «movibles» de las zonas), con su flujo (propósito 8); quien ya trae leña esa tarde cuenta. Van a acarrear al bosque: si hay zona de leña allí, trabajan en ella; si no, donde caiga. `AgendaSystem::wood_runners()` es derivado.
4. **Leña inicial (P595):** la leñera empieza con `lena_inicial_dias` (10, horquilla 7–14) días del gasto del mes. Sin ella, el primer marzo era de fuego pobre para todas las casas hiciera lo que hiciera el jugador (5,5 noches por casa en el primer mes, también con las zonas sugeridas).
5. **Recogida de leña:** `por_hora` 0,4–0,8 cargas (Iria: la biblia da 0,6, 0,3–1).
6. **La piedra (P511, solo la parte que ya existe).** Un material de la construcción con `del_monton` (hoy, el barro) sale del montón de piedra y barro si lo tiene: la tarea se salta su `parte_acarreo` (cada hora efectiva cuenta 1 / (1 − parte)) y toma las cargas (25 kg, `zone_code::kLoadKg`). La construcción lee el montón como lo dejaron las zonas ayer y apunta lo que toma (`pile_taken`); las zonas lo descuentan al final del día. Nadie escribe en otro sistema.
7. **La bellota (P512).** En octubre y noviembre, lo que trae una zona de recolección en un robledal (`bellota_sitios`) es bellota para el almacén de las casas (`delivered_acorns`), hasta `bellota_max_semanas` (8) de la casa contando lo que ya hay. **Almacén lleno (P592):** lo que no cabe ese día se come al día siguiente como comida del monte (`FoodLedger::wild`); la casa entra en `CastroZones::acorn_full` (suceso 47 `kAcornFull`, una vez por casa y otoño; se vacía el 1 de septiembre) y su `recolectar` deja de ir al robledal de la zona: vuelve a «donde caiga» (la agenda y las zonas la saltan al elegir zona). Rinde `bellota_por_hora` × el factor del año (`bellota_anio` 0,1–1,8, sorteado el 1 de septiembre con su flujo, suceso 46 `kAcornYear`). Que se guardaba bellota es [CONSENSO] (As Laias, en los contenedores con el cereal; Crastoeiro); que el roble da años de mucha y de poca bellota (vecería) es conocimiento ecológico general [SIN VERIFICAR, sin fuente en la biblia]; el rango 0,1–1,8, el tope de 8 semanas y la leña inicial de 10 días son equilibrio, no datos históricos. P512 decía 2 000–6 000 kcal por hora y bajar a 1 500–4 000 si el almacén se llenaba antes de mediados de noviembre: se llenaba en 71 de cada 100 años, así que va con 1 500–4 000, y P592 lo deja ahí: llenarlo pronto ya no tira trabajo.
8. **Suceso 45 `kFirewood`** (quién va a por leña, fuego pobre, sin fuego y su causa), **46 `kAcornYear`** y **47 `kAcornFull`**. **El temporal (P593)** deja sin fuego a todas las casas sin leña seca a la vez (se queda así). El bloque guardado de las zonas lleva una segunda parte al final (casas, fuegos, contadores, bellota); un bloque de antes termina en las personas y sigue cargando.
9. **Texto:** «Leña: para unos N días» bajo la comida de noviembre a marzo o con menos de 14 días (aviso con menos de 5; P517); «Bellota en el almacén: unas N semanas» de octubre a marzo; en el parte, «falta leña: van a por ella X e Y (y así N tardes)», «en las casas de X (3 noches) e Y arde a veces leña verde o tojo, que se va en nada: humo y poco calor», «el temporal os pilla sin leña seca: las casas de X, Y y Z pasan la noche sin fuego» (una línea con la causa, P593), «el almacén de bellota de la casa de X está lleno: este otoño ya no vuelven al robledal» (P592) y el año de bellota. La barra avisa la tarde anterior si hay temporal con la leñera por debajo de 2 días: «Viene temporal y no hay leña seca» (P593).

## Criterios (`galsim_zone_criteria --semillas 50 --anios 2 --largas 20 --comprobar`)

| | Qué | Sin zonas → con las sugeridas | Umbral |
|---|---|---|---|
| Z10 | Noches sin fuego por casa y año, todas con causa | 1,40 → 0,00 (0 sin causa) | 0–5; con zonas 0–1 |
| Z10b | Noches de fuego pobre por casa y año | 9,3 → 0,0 | sin zonas 3–15; con zonas 0–3 |
| Z12 | Horas de quien va a por leña por su cuenta, al año | 154 → 5 | ≤ 500 |
| — | Días con la leñera vacía | 5,3 % → 0,0 % | — |
| — | Obra: horas ahorradas con el montón | 0 → 27 h (1,1 % de la obra) | P511 pedía 10–25 %: ver «Lo que falta» |
| Z10c | Sin zonas: muertes por mal de pecho en los 20 días tras una noche con ≥ 4 casas sin fuego | 0,10 cada 10 años | ≤ 1 cada 10 años (si no, P593 b) |
| Z10d | Sin zonas: noches con ≥ 4 casas sin fuego | 1,91 al año | ≤ 2 al año (P609, Roi, 17-12; antes ≤ 1); con las zonas sugeridas, 0 |
| Z13 | Bellota el 1 de diciembre con zona; franjas en el robledal de casas llenas; comida del monte de octubre-noviembre | 2,8 → 7,8 semanas (años normales 8,0; con factor < 0,3, 3,9 en 4 de 100 años); 0 franjas; 127 663 → 2 145 406 kcal | 6–8 y 2–5; 0; con ≥ sin |

Z1–Z9 y Z11 siguen cumpliendo (Z4 cuenta ya la bellota en el total del monte, P592). En Una vida, Z10 y Z10b son los de El común con las sugeridas: la huella de las zonas es idéntica (`test_life.cpp`).

## Coste (ADR 0041)

`galsim_bench --fundacion --perfil` (365 días): zonas 50 ns por persona-día (tope 100); agenda 710 (tope 1 000); necesidades 76 (74 sin zonas); total 1 334 ns (tope 2 500). Con `--sin-zonas`, como antes.

## Lo que falta

- **Piedra:** hoy ninguna obra lleva piedra (las cabañas son de barro y entramado), así que el montón solo ahorra el acarreo del barro. El 10–25 % de P511 necesita las obras de piedra (zócalo, cercado de piedra seca, casa de piedra desde el s. II a. C.) y la despedrega: es diseño y datos de construcción nuevos.
- **Temporal (P593, Z10d):** sin zonas salen 1,91 noches al año con 4 o más casas sin fuego (Roi pedía ≤ 1). El tope de daño (Z10c, el que manda pasar a la b) se cumple con holgura: 0,10 muertes cada 10 años. Roi decide si Z10d se queda como medida o si se toca.
- **C3c (comida):** +23,8 % con 200 pares (tope 15). Por causa, en la escasez: hambre +45, mal de pecho +11, fondo 0. Sin zonas ni necesidades, +19,1 % (hambre +46); sin zonas, necesidades, obras ni habilidades, +16,0 % (hambre +38): las zonas no lo empeoran (sin ellas, +25,5 %).
