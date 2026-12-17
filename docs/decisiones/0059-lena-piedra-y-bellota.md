# 0059 · Lo que traen las zonas se gasta: leña, piedra y bellota (28b)

- **Tipo:** técnica (aplica la decisión 0058 §5, pregunta 28 → b, y las provisionales P510, P511, P512 y P517). Los umbrales son de Roi y de Iria; lo añadido al medir está marcado como provisional.
- **Fecha:** 2026-12-17
- **Estado:** propuesta en la rama `claude/lena-piedra`
- **Relacionadas:** 0055 (zonas y encargos), 0047 y 0049 (necesidades), 0043 (construcción), 0031 (comida), 0041 (fluidez)

## Contexto

Con 0055 las zonas traían leña, piedra y comida, pero «no se notaba»: la leña se quemaba y nadie pasaba frío, la piedra se amontonaba y la obra no la usaba. El director eligió la «b» de la pregunta 28: lo que traen las zonas se gasta, y sin zonas la gente se apaña sola, pero peor.

## Decisión

1. **Las zonas cuentan desde la fundación** (`FoundingOptions::zones` pasa a `true`; con la agenda encendida). La leñera existe desde el primer día, sin ninguna zona marcada. También en «Una vida», donde las órdenes de zona siguen vetadas: así el mundo de las dos formas de jugar es el mismo (lo exige `test_life.cpp`). **Cambian las huellas de oro de la fundación**; las pruebas que fijan huellas antiguas apagan `zones`.
2. **La leñera (P510).** Al final de cada día cada casa aparta la leña de la noche siguiente (`burn_wood`): 1 carga de noviembre a marzo y 0,4 el resto (Iria, `trabajo-tiempos-y-rendimientos.md` §5.1). Si no llega para todas, unas casas la tienen entera (por turnos que cambian cada día) y las demás pasan **fuego pobre** (leña verde o húmeda, que humea, o tojo y brezo, que arden vivos pero se consumen enseguida; Iria) [RECONSTRUCCIÓN]; **sin fuego** solo si además esa tarde hay temporal o en la casa no queda nadie de 12 años o más que no esté en cama. Se guarda la lista de casas sin fuego entero (`CastroZones::hearths`) y las necesidades la leen esa noche (`NeedsSystem::set_zones`, `hearth_of`): fuego pobre resta `fuego_pobre_c` (2 °C), seca la ropa a la mitad (`fuego_pobre_secar`) y su humo multiplica por `fuego_pobre_catarro` (1,5) el catarro y el paso a mal de pecho; sin fuego resta `sin_lena_c` (4 °C) y en casa no se seca nada. Quien duerme fuera (orden 602) no lo nota.
3. **La gente se apaña sola (P510).** Si la leñera queda para menos de `lena_aviso_dias` (7) al gasto del mes, la agenda manda por la tarde a una persona por cada `lena_reaccion_casas` (3) casas, una por casa como mucho, de lo que puede esperar (los «movibles» de las zonas), con su flujo (propósito 8); quien ya trae leña esa tarde cuenta. Van a acarrear al bosque: si hay zona de leña allí, trabajan en ella; si no, donde caiga. `AgendaSystem::wood_runners()` es derivado.
4. **Leña inicial (añadido al medir, provisional):** la leñera empieza con `lena_inicial_dias` (10) días del gasto del mes. Sin ella, el primer marzo era de fuego pobre para todas las casas hiciera lo que hiciera el jugador (5,5 noches por casa en el primer mes, también con las zonas sugeridas).
5. **Recogida de leña:** `por_hora` 0,4–0,8 cargas (Iria: la biblia da 0,6, 0,3–1).
6. **La piedra (P511, solo la parte que ya existe).** Un material de la construcción con `del_monton` (hoy, el barro) sale del montón de piedra y barro si lo tiene: la tarea se salta su `parte_acarreo` (cada hora efectiva cuenta 1 / (1 − parte)) y toma las cargas (25 kg, `zone_code::kLoadKg`). La construcción lee el montón como lo dejaron las zonas ayer y apunta lo que toma (`pile_taken`); las zonas lo descuentan al final del día. Nadie escribe en otro sistema.
7. **La bellota (P512).** En octubre y noviembre, lo que trae una zona de recolección en un robledal (`bellota_sitios`) es bellota para el almacén de las casas (`delivered_acorns`), hasta `bellota_max_semanas` (8) de la casa contando lo que ya hay; lo que no cabe se queda en el monte. Rinde `bellota_por_hora` × el factor del año (`bellota_anio` 0,1–1,8, sorteado el 1 de septiembre con su flujo, suceso 46 `kAcornYear`). Que se guardaba bellota es [CONSENSO] (As Laias, en los contenedores con el cereal; Crastoeiro); que el roble da años de mucha y de poca bellota (vecería) es conocimiento ecológico general [SIN VERIFICAR, sin fuente en la biblia]; el rango 0,1–1,8, el tope de 8 semanas y la leña inicial de 10 días son equilibrio, no datos históricos. P512 decía 2 000–6 000 kcal por hora y bajar a 1 500–4 000 si el almacén se llenaba antes de mediados de noviembre: se llenaba en 71 de cada 100 años, así que va con 1 500–4 000 (y aún se llena en 58: ver «Lo que falta»).
8. **Suceso 45 `kFirewood`** (quién va a por leña, fuego pobre, sin fuego y su causa) y **46 `kAcornYear`**. El bloque guardado de las zonas lleva una segunda parte al final (casas, fuegos, contadores, bellota); un bloque de antes termina en las personas y sigue cargando.
9. **Texto:** «Leña: para unos N días» bajo la comida de noviembre a marzo o con menos de 14 días (aviso con menos de 5; P517); «Bellota en el almacén: unas N semanas» de octubre a marzo; en el parte, «falta leña: van a por ella X e Y (y así N tardes)», «en las casas de X (3 noches) e Y arde a veces leña verde o tojo, que se va en nada: humo y poco calor», «las casas de X e Y pasan la noche sin fuego (con el temporal…)» y el año de bellota.

## Criterios (`galsim_zone_criteria --semillas 50 --anios 2 --largas 20 --comprobar`)

| | Qué | Sin zonas → con las sugeridas | Umbral |
|---|---|---|---|
| Z10 | Noches sin fuego por casa y año, todas con causa | 1,40 → 0,00 (0 sin causa) | 0–5; con zonas 0–1 |
| Z10b | Noches de fuego pobre por casa y año | 9,3 → 0,0 | sin zonas 3–15; con zonas 0–3 |
| Z12 | Horas de quien va a por leña por su cuenta, al año | 154 → 5 | ≤ 500 |
| — | Días con la leñera vacía | 5,3 % → 0,0 % | — |
| — | Obra: horas ahorradas con el montón | 0 → 27 h (1,1 % de la obra) | P511 pedía 10–25 %: ver «Lo que falta» |
| — | Bellota en el almacén el 1 de diciembre | 2,8 → 7,9 semanas (años normales 8,0; con factor < 0,3, 3,9) | 3–8 y 0–2 |

Z1–Z9 y Z11 siguen cumpliendo. 

## Coste (ADR 0041)

`galsim_bench --fundacion --perfil` (365 días): zonas 50 ns por persona-día (tope 100); agenda 710 (tope 1 000); necesidades 76 (74 sin zonas); total 1 334 ns (tope 2 500). Con `--sin-zonas`, como antes.

## Lo que falta

- **Piedra:** hoy ninguna obra lleva piedra (las cabañas son de barro y entramado), así que el montón solo ahorra el acarreo del barro. El 10–25 % de P511 necesita las obras de piedra (zócalo, cercado de piedra seca, casa de piedra desde el s. II a. C.) y la despedrega: es diseño y datos de construcción nuevos.
- **Bellota:** con 1 500–4 000 kcal por hora el almacén sigue lleno antes de mediados de noviembre en 58 de cada 100 años, porque toda la recolección de octubre y noviembre en el robledal (P519 la deja fija) cuenta para la zona. Roi decide si se baja más o si la zona deja de mandar gente con el almacén lleno.
- Las noches sin fuego son de temporal casi todas (Galicia en diciembre): con la leñera vacía, un temporal deja sin fuego a todas las casas que no tenían leña, no a una.
