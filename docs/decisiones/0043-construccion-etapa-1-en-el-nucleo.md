# 0043 · Construcción, etapa 1, en el núcleo

- **Tipo:** técnica (aplica el contrato de diseño `docs/diseno/construccion-contrato.md`, P306–P320)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/construccion-etapa1` hasta que Breogán la integre tras la QA)
- **Relacionadas:** 0026 (agenda), 0028 (asamblea), 0031 (comida), 0037 (habilidades), 0041 (presupuesto por sistema)

## Contexto

El contrato de la etapa 1 pide la cabaña perecedera de postes, varas y barro con sus 13 tareas, el abrigo provisional, la reparación de la cubierta y el envejecimiento, dónde duerme cada casa, la ayuda de los parientes y la norma 100 («¿techo o campo primero?») ejecutada con su coste en la siembra; con órdenes 400–403, sucesos nuevos, guardar y cargar, y la herramienta de criterios K1–K11.

## Decisión

1. **Datos:** `data/construccion.json` (esquema `construccion`), con su cargador `load_construction` / `construction_from_json` (`construction.hpp`, `construction_data.cpp`) y sus reglas en `tools/validar_datos.py` (`check_construction`, con la tabla gemela `CONSTRUCTION_PARAMETERS`). Códigos densos desde 1 en orden de archivo, solo se añaden. `data/fuentes.json` gana `martin_seijo_2008` (sin verificar) y `decision_ronda_4_fundacion` (decisión del director, no fuente histórica).
2. **Meses:** en los datos, **1–12** (como `actividades.json` y `calendario.json`); en el núcleo, máscaras con **0 = enero** (como `month_of()`). El contrato usaba 1–12 en el texto; el núcleo no cambia de convención.
3. **`ConstructionSystem`** (`construction.cpp`), registrado en todo castro detrás de las habilidades, **apagado**; la fundación lo enciende en el castro del jugador (`FoundingOptions::construction`, en `galsim` solo con `--agenda`; `CastroOptions::construction` apagado). Sin estado no entra en la huella y una partida guardada sin él carga (patrón de 0026). Registro de obras con ids densos que no se reutilizan (las cerradas se conservan). El día va en el orden de la cabecera de `construction.hpp`: dueños y herederos, viviendas, trabajo por franjas, calidad, envejecimiento y temporales, dónde duerme cada casa, franjas de campo antes de las siembras.
4. **Quién lee a quién (P311, P315, P318), sin que nadie escriba en otro sistema:**
   - La **agenda** lee `plan_view()` del estado al empezar el día (= el del día anterior); las variantes de `construir` llevan una `condicion` (`obra_casa`, `obra_reparacion`, `obra`, además de `castro_nuevo`). Sin construcción encendida, `obra_casa` se porta como `castro_nuevo` y las otras como siempre, así que **los mundos sin construcción conservan sus huellas**.
   - La **norma 100** la aplica la agenda: tras elegir una franja libre reasignable, con su propio flujo (propósito 3, persona, día) la manda a la cabaña con probabilidad `norm_pct`, solo si la casa tiene cabaña a la que ir; guarda de qué actividad la movió (`moved_from`, derivado, no se guarda).
   - La construcción cuenta, por persona, las franjas de campo y las movidas en los `ventana_siembra_dias` antes de cada siembra de primavera; la **comida** siembra `× (1 − siembra_coste_norma × L)` con `field_share_lost()`.
   - La **asamblea** toma `sin_techo` de `roofless()` donde la construcción está encendida.
   - `task_of(persona, franja)` da el lugar real de cada franja (P311); el plan de la agenda sigue diciendo «croa».
5. **Sin votación, la norma 100 que rige es la opción por defecto** de la propuesta (la «a», 100 %, hasta tener techo), como hace la comida con sus normas. La orden de prueba `kTestBuildNorm` la fuerza sin votar (criterios y pruebas).
6. **Ayuda de parientes:** el parentesco se mide entre **las cabezas de casa** (`kinship` ≤ `ayuda_parentesco_max`), con una caché derivada; no persona a persona.
7. **Órdenes 400–403** al final de `order_kind` (`is_build`), con las reglas de aceptación del contrato §6; la negativa de la casa va como suceso `kWorkDeclined` con su razón. **Sucesos 18–25** al final de `event_kinds.hpp` (los cinco del contrato, `kWorkDeclined` y dos nuevos: `kWorkCondition`, la cubierta gotea, se queda sin cubierta o los postes se tuercen, para la crónica; y `kWorkHandedOver`, P367).
8. **Guardar y cargar:** bloque propio con huella de los datos (`fingerprint`); valida rangos e ids al cargar; casos nuevos en `test_robustness.cpp` (bloque corrompido al azar y `construccion.json` corrompido).
9. **Herramienta `galsim_build_criteria`** (`--semillas 200 --largas 20 --anios 50 --comprobar`, `--detalle SEMILLA`) y **`galsim_bench --fundacion --sin-obras`** para medir lo que añade.
10. **Huella de oro de la fundación:** cambia a propósito a `0x53FEBD2F79C6C133` (con P368; con 0,5 era `0xFA444688D7078B11`); sin construcción sigue la de 0037 (`0x5B26BCECD43FA54E`, comprobada en `test_construction.cpp` y en K9).

## Cambios respecto al contrato

- «Labrar (5)» de la tarea de postes y puerta: no existe esa habilidad en `habilidades.json`; se usa **madera / mangos_utiles**.
- **Revisión de Iria (apta con cambios, sin veto):**
  - cuatro fuentes nuevas: `pena_santos_1992`, `gonzalez_gomez_aguero_2022`, `biblia_herramientas_hierro_ii` y `decision_obras_comunes`;
  - las 13 herramientas pasan a `reconstruccion` con sus fuentes;
  - el junco cambia de fuente, y se matizan las notas del brezo, la paja, el barro, la reparación, la temporada de obra (`equilibrio`, 0018 §5), la vida de la cubierta y los postes y la capacidad por persona;
  - en el texto: «empezada antes de la salida», «Horas de trabajo en el cerro nuevo», «cabaña» con ñ y «los postes se pudren por el pie y la casa se ladea».
  - No cambian la huella: notas, certezas y fuentes no entran en ella (la huella de los datos solo va en la partida guardada).
- K5 se mide en dos líneas: **K5a** (abrir una segunda cabaña, menores en la obra, obra que avanza sin nadie) y **K5b** (una casa que trabaja a la vez en dos cabañas tras juntarse con otra). Cuando **dos casas provisionales se juntan** (una boda, un huérfano acogido), la casa queda con dos cabañas a medias. **P367 (Roi):** la más avanzada se queda; las otras pasan a la casa pariente más cercana sin cabaña ni vivienda (con algún adulto; suceso `kWorkHandedOver`, una línea en el parte); si no hay ninguna, esperan sin trabajarse hasta que la casa se separe.
- **P368 (Roi):** `siembra_coste_norma` de 0,5 a 0,45 (K4 estaba al borde con −19,9 %). **P369:** sin votación rige la «a».
- «Croa» → «Castro» como nombre visible del lugar 1 en `actividades.json` y en dos frases del texto (Iria); el código y el id `croa` no cambian.
- K6a cuenta como «cubierta rehecha» la cubierta entera repuesta por reparaciones (media cubierta cuenta media); las cabañas nuevas por postes torcidos se dan aparte.

## Resultados (nube, release; 200 semillas el año 1 con la norma «a» y con «c»; 20 semillas × 50 años)

| N.º | Objetivo | Medido | |
|---|---|---|---|
| K1 | ≥ 90 % bajo techo a 31-X | 97,4 % (la peor partida, 71,4 %) | OK |
| K2 | día mediano 15-IV a 30-VI | 3 de mayo (0,9 % sin techo propio en el año 1) | OK |
| K3 | 600–1 100 h por cabaña | 876 h (753 cabañas empezadas en partida); las de la fundación, escaladas, 770 h | OK |
| K4 | área −5 a −20 %; hambre ≤ +1/100 | −17,9 % (con 0,5: −19,9 %); +0,5 por 100 partidas | OK |
| K5a | 0 casos | 0, 0, 0 | OK |
| K5b | 0 casos | 0 (antes de P367 se contaban 1 211 casas-día con dos cabañas). 0 cabañas pasadas a parientes y 1 233 casas-día con una cabaña parada a la espera: en Castrolandín no aparece ninguna casa pariente sin cabaña | OK |
| K5 | franjas perdidas < 2 % | 1,12 % | OK |
| K6a | 8–20 años | 10,8 años (una cabaña nueva cada 14,5 años de vivienda) | OK |
| K6b | < 5 % | 0,2 % | OK |
| K7 | ≥ 50 % feb–abr | 98,2 % | OK |
| K8 | ≥ 70 % | 96,3 % | OK |
| K9 | huellas | iguales; sin construcción, huella de 0037 | OK |
| K10 | < 10 % | 7,7 % del día (año 1); 66 ns por persona-día en 10 años, 103 ns en 50 años | OK |
| K11 | enlaces | 0 fallos en 47 488 comprobaciones; norma: 13 979 franjas movidas con «a», 0 con «c» | OK |

## Presupuesto (0041)

| Sistema | Presupuesto por persona-día | Hoy (fundación, 50 años) |
|---|---|---|
| construcción | ≤ 150 ns | 103 (66 a 10 años) |

La agenda casi no cambia (740 ns por persona-día con construcción, 730 sin ella). El coste crece con los años porque el registro guarda las obras cerradas y varios bucles las recorren todas: el siguiente paso, si hace falta, es una lista de obras vivas (derivada, sin tocar la partida guardada).

## Pendiente

- El paso de P367 que entrega la cabaña a un pariente no se ha dado ni una vez en las 420 partidas de los criterios. Lo ejercitan dos pruebas de `test_construction.cpp`, que montan a mano una casa con dos cabañas con la orden de prueba `kTestBuildOwner`: el traspaso con su suceso y guardar → cargar → seguir, y la cabaña parada cuando no hay pariente posible.
- Los solares son 28 (los de la croa de Castrolandín); un castro grande con construcción encendida se quedaría sin sitio: la etapa del mapa tendrá que generarlos.
- Etapa 1b (obra común, norma 110) sin empezar.

## Ampliación: colocar las cabañas (decisión 0085, 46a; `construccion.md` §5.8–§5.8.2, P1480–P1489; 25-12-2026)

Lo programa Antía con el diseño de Roi (§5.8.1) y las palabras de Iria (§5.8.2).

- **Datos horneados (P1488).** Cada `solar` de `construccion.json` lleva un objeto `sitio` (pendiente en %, abrigo −2…+2 con `abrigo_por` opcional, minutos a pie desde el agua y desde la piedra), con su `certeza` («reconstruccion») y sus fuentes. Lo escribe `python3 tools/render/lugares_terreno.py --hornear-sitios` desde el relieve del año 1 (MDT05): la pendiente, como P1274 (desnivel del círculo / diámetro); el agua y la piedra, con un Dijkstra de Tobler desde todas las celdas de agua (y desde las áreas de `xabre_del_cerro` y `pena_suelta`) hasta el punto del solar, cargado cuesta arriba; el abrigo, con las reglas de `paleoambiente.md` §1.3 (parapeto norte +2, este +1, mitad este +1, borde oeste −1, sombra del parapeto sur −1; altura del parapeto por dentro, 2 m [RECONSTRUCCIÓN], rango 1,5–3 m, Iria). Los parámetros de las notas, los umbrales y los efectos van en `kBuildParameters` (`sitio_*`) y en su gemela del validador; las tareas que reciben las jornadas, en la obra (`sitio_allanar`, `sitio_acarreo`).
- **Una sola valoración** (`ConstructionSystem::site_values`): por castro, casa y diámetro, cada solar con libre o no y por qué, las cuatro notas, la suma, el estado (bueno, sirve, malo), la razón principal y su puesto entre los marcados. El agua cuenta doble en una casa de `sitio_muchas_bocas` o más. La leen la casa que elige sola (`find_house_site`, P1487: su primer marcado en lugar del primer solar libre; los abrigos siguen con el primero libre), el texto y Unreal (por el texto). Con `provisional`, las cabañas de otras casas aún en su ventana no ocupan su sitio (la tarjeta del año 1: «querían el mismo»).
- **Los efectos (P1484), sin estado nuevo:** las jornadas de allanar y de acarreo se suman al `required` de sus tareas al abrir la cabaña (en la fundación, encima de lo hecho antes de empezar, P37) y se mueven si cambia el sitio; la leña de los meses de mucho uso de cada casa sale del solar donde duerme (`winter_wood_factor`, en `ZonesSystem::burn_wood`, y `CastroZones::winter_houses`, derivado, rehecho en `after_load`); el agua, un turno más de «agua y leña» de vez en cuando (`water_turn_chance`, en la agenda; sin sorteo si no hay nada que sumar).
- **Orden 404 `kWorkSite`** (cabaña, código del solar): solo en la ventana de la cabaña (`sitio_elegir_dias` tras abrirla, sin ser aún vivienda). Si en el solar hay otra cabaña en su ventana que nadie ha colocado hoy, esa pasa a su siguiente marcado; si hay cualquier otra cosa, se rechaza.
- **Antes, para medir:** `FoundingOptions::sites` (y `--sin-colocar` en `galsim_texto` y `galsim`) devuelve el primer solar libre y quita los efectos; la fundación da entonces la huella de oro de antes, bit a bit (lo comprueba `test_golden.cpp`). No es estado del mundo: el sobre del texto lo guarda (versión 6) y la copia del día vivido lo hereda.
- **Dictamen de Iria sobre las frases (25-12-2026).** Todas valen salvo lo marcado:
  - «"sitios <casa>" enseña sus sitios y "sitio <casa> <n.º>" le da uno.», «SITIOS PARA LA CASA DE X», «(* lo que marca la ayuda; …)», «ya es de la casa de X», «Ninguna casa va a levantar su cabaña ahora.», «No hay ningún sitio con ese número para esa casa.», «Ese sitio ya es de la casa de X.», «Esa casa no tiene ahora ninguna cabaña por colocar.», «Di la casa … y el número del sitio ("sitios <casa>" los enseña).», «Hecho: "sitio N para la casa de X (bueno · abrigo)"», las líneas de ayuda de `sitios` y `sitio` y la orden «El sitio de la cabaña de una casa»: **vale**.
  - Cabezas del abrigo: «Al abrigo de la muralla: …» → **«Al abrigo del parapeto: …»**; «A la sombra de la muralla en invierno: …» → **«A la sombra del parapeto en invierno: …»**. Castrolandín tiene un parapeto, no una muralla de piedra (Ayán coord. 2002: 51; `paleoambiente.md` §1.3), y así lo dice el resto de la biblia. Las demás («De cara al sol», «Resguardado de donde viene la lluvia», «En el borde, de cara a la lluvia») con sus colas («algo menos de leña en invierno.», «mucha más…»): **vale**. «Cántaros» vale: hay cerámica de almacenaje y transporte de agua en el Hierro.
  - **Altura del parapeto por dentro, 2 m:** la acepto, pero como **[RECONSTRUCCIÓN]**, no como dato: los «unos 7 m» de Ayán son por fuera y la altura por dentro no está medida en lo que he leído. La justifica que un parapeto de tierra y piedra levanta la croa por dentro y queda poco resalte sobre el suelo interior; rango razonable 1,5–3 m. Con 2 m la franja de sombra de invierno es de unos 4,4 m (2,2 × altura). Cambiar la etiqueta en `construccion.json` y en este ADR; no cambia ningún número.
- **Huella de oro:** cambia a propósito. Sobre lo juntado con el duelo (P854–P856): `0xC1812A82A9CE1411` → `0xC3BE5873CF6F502D`; sin zonas, `0xD76AF4ECD73E22A5` → `0x0B8D274F4996A319`; la de `test_needs` sin necesidades, `0xBD144946DB9C860F` → `0x561AB762B729B6A1`. Colocar sin duelo daba `0xD4D5287ADA625FFE` (la de `test_mourning` con `dias_duelo` 0).
- **Medidas** (`galsim_build_criteria --semillas 200 --largas 20 --anios 50 --colocar --comprobar`, release, 2 min; CL1–CL3 con las 20 primeras semillas): CL1 20 de 20 (172 de 172 casas con un sitio bueno libre en la tarjeta); CL2 20 de 20 (llano, abrigo y agua; la piedra nunca es la razón principal); CL3 +7,6 jornadas y +14,2 % de leña de invierno del peor sitio libre (malo) frente al primero marcado (bueno); CL4 K1 96,5 % → 96,1 %, K2 15 → 16 de mayo, área de primavera 34 933 → 34 829 m², 0 → 0 muertes por hambre, franjas sin obra 1,19 % → 1,02 % (antes → ahora). K1–K11 siguen en su objetivo.
- **Coste** (`galsim_bench --fundacion --perfil`, release): construcción 90 ns por persona-día (presupuesto 150), zonas 63, agenda 790 (1 000). La valoración solo corre el día que una casa abre su cabaña y en el texto.

### Segunda vuelta de colocar (Roi, P1603–P1606; 25-12-2026)

- **El año 1, el primer recinto (P1603).** Los solares 14–28 llevan `desde_anio: 2` (campo opcional del solar, 1 por defecto; lo respetan `--mover-solares` y `--hornear-sitios`). `ConstructionSystem::site_open` es la única definición de lo que se ofrece: los años desde `Settlement::founded_day`. `site_values` deja fuera lo que no se ofrece (no hay estaca: Unreal y el texto no lo ven), la orden 404 lo rechaza (`kNotPossible`) y la casa sola no lo elige. **Los abrigos van primero a los solares que aún no se ofrecen** (`find_site(…, spare_offer)`): con 9 casas y 4 abrigos el primer día, los abrigos se comían 4 de los 13 y la tarjeta solo repartía 9 sitios entre 9 casas. Es una decisión técnica sin cambio de diseño a la vista (el abrigo no lo coloca el jugador); si Roi prefiere otra cosa, es una línea. Con colocar apagado, todo como antes.
- **La cabaña empezada no viaja (P1604).** `ConstructionSystem::begun` (alguna tarea con hecho > 0). Al cambiar de sitio por la 404, la cabaña (y la que estaba allí y pasa a su siguiente marcado) vuelve a empezar desde como estaba antes de la primera 404 del día (`move_hut`, `moved_` derivado, se vacía al cambiar de día): todas las tareas a cero, salvo las de `sitio_mover_guarda` de la obra (cortar postes, cortar varas y sacar barro: la madera y el barro ya juntados), que se quedan con `sitio_mover_vuelve_pct` (50) de lo hecho, sus horas y su calidad; `initial` (P37) a cero; las jornadas de allanar y acarreo, las del sitio nuevo. Si el mismo día vuelve a su solar, queda como estaba. **«Vuelve al montón» se modela como tarea hecha**, no como cargas del montón de piedra de las zonas: la cabaña no lleva piedra (el «montón» de la cabaña son su madera y su barro juntados) y las tareas de barro nunca están empezadas el día de la ventana; así no se escribe en las zonas. El texto: «Ya está empezada aquí.» en la ficha del solar donde está (razón a favor sin icono, ocupa el primer hueco) y una línea en la tarjeta del año 1 antes de las casas.
- **La razón principal (P1605)** es la nota a favor con más `2 × nota − (los dos valores del medio)` de las notas de los libres para esa casa; al empate, el orden de la tabla. Con las notas enteras de −2 a +2 y medianas casi siempre en 0, empatan llano, abrigo y agua a +1 y gana «llano»; la piedra sigue sin salir (no distingue: medianas en +1).
- **Sol y sombra (P1606):** no se fuerzan; nada que programar.
- **Frases nuevas [→ IRIA]:** «Las cabañas ya están empezadas: la que cambies de sitio vuelve a empezar, y de la madera y el barro juntados solo se aprovecha la mitad.» (tarjeta del año 1) y «Ya está empezada aquí.» (ficha; esta es de Roi, §5.8).
- **Huellas de oro, a propósito:** la fundación `0xC3BE5873CF6F502D` → `0x56D433B61DB67FE4`; sin zonas, `0x0B8D274F4996A319` → `0x53D6B133EF5229E0`; `test_needs` sin necesidades, `0x561AB762B729B6A1` → `0x587DE3719D19D6F2`; `test_mourning` con `dias_duelo` 0, `0xD4D5287ADA625FFE` → `0x72EA8A21E6046FA2`. Con colocar apagado, la de antes de colocar bit a bit (`0xC1812A82A9CE1411`, sin cambiar). Las historias escritas antes (siete casos «se ve» de robo y charla, `robo_caso_cerrado`, `texto_robo_vida` y las escenas de la semilla 9 de `test_text_lead`) van con `--sin-colocar`; la de la charla con los ladrones pasa de la semilla 51 a la 72.
- **Medidas** (`galsim_build_criteria --semillas 200 --largas 20 --anios 50 --colocar --comprobar`, release): CL1 20 de 20 (172 de 172 casas con un sitio bueno en la tarjeta); CL2 20 de 20 (llano, abrigo y agua; la piedra sigue sin salir); CL3 +6,4 jornadas y +12,0 % de leña; **CL5 no cumple**: 20 de 20 semillas con un sitio disputado (cumple), pero la mediana de casas con uno bueno libre en su turno es 29 % (48 de 172; pide 40–80 %). La palanca de Roi va al revés: con «bueno» ≥ +3, 12 % (20 de 172); con «bueno» ≥ +1, 50 % (80 de 172, cumple). Se deja +2 hasta que Roi decida; el estado no entra en la huella ni en la elección de la casa sola, así que cambiarlo solo mueve el texto y CL1/CL5. CL4: K1 96,5 % → 96,1 %, K2 15 → 18 de mayo, área de primavera 34 928 → 34 610 m², 0 → 0 muertes por hambre, franjas sin obra 1,18 % → 0,94 %. K1–K11 en su objetivo salvo **K4a: 20,8 %** (tope 20,5 %; con colocar 1 era 20,3 % y antes de colocar 20,0 %): las casas del año 1 caen en sitios peores y allanan más en primavera. Pasado a Roi.

### Dictamen histórico de la segunda vuelta (Iria, 25-12-2026)

- **Visto bueno a las dos frases**, sin cambios. «Las cabañas ya están empezadas…» y «Ya está empezada aquí.»: cabañas de madera y barro en el año 1 encajan con las fases de materia perecedera de los primeros castros, que se conocen por sus agujeros de poste (`docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md`; Castrolandín fase I, [SIN VERIFICAR] porque viene de una web de divulgación). Aprovechar la mitad de postes y varas cortados y del barro sacado es [RECONSTRUCCIÓN] de equilibrio y no afirma nada histórico. No hay ningún anacronismo ni ninguna palabra fuera de su época.
- **P1606:** he añadido la línea del códice sobre el sol y la sombra junto a la orientación (`arquitectura-y-yacimientos.md`). Deja claro que es una limitación del juego y que la orientación de las casas sigue [DEBATIDO].
- **P1612, el aviso antes del clic:** en lugar de «Desplaza la obra empezada de …», propongo **«Aquí tiene empezada su cabaña la casa de …: tendrá que volver a empezarla en otro sitio.»** No es un veto, porque el borrador no tiene ningún anacronismo, pero «desplazar la obra» suena a lenguaje administrativo y la frase nueva habla como la tarjeta. Tampoco promete nada que el núcleo no haga: la cabaña vuelve a empezar y se aprovecha la mitad de lo juntado (P1604). El hueco es el nombre de la casa, como en `site_house_words`.

### La palabra para la defensa de Castrolandín (Iria, 25-12-2026; QA 6 de Uxía, C3)

Mis dos dictámenes chocaban (§5.8.2 del 24-12 decía «la muralla»; la revisión de colocar, «el parapeto»). Queda **«el parapeto»** en lo que ve el jugador, en las cabezas del abrigo («Al abrigo del parapeto: …», «A la sombra del parapeto en invierno: …») y en cualquier texto sobre la defensa de tierra de Castrolandín. Motivo: Castrolandín tiene un parapeto de tierra y piedra, no una muralla de piedra (Ayán coord. 2002: 51; `paleoambiente.md` §1.3), y «muralla» promete piedra. «Parapeto» es castellano corriente («parapetarse»), no jerga. Descarto «muro de tierra» (suena a tapia) y «terraplén» (suena a obra de carretera). «La muralla» queda para los castros que la tengan de piedra. §5.8.2 de `construccion.md` corregido.

### Tercera vuelta de colocar (Antía, P1609–P1612 y QA 6; 25-12-2026)

- **P1609:** `sitio_bueno_nota` pasa de 2 a 1 en `construccion.json` (una línea de datos). El estado no entra en la huella ni en lo que elige la casa sola: las huellas de oro no cambian.
- **P1610:** el tope de K4a pasa a 21,0 % en `galsim_build_criteria`, con el motivo en un comentario (es el coste que colocar debe enseñar; por encima, vuelve a Roi).
- **P1611** (los abrigos, primero a los solares que aún no se ofrecen) ya estaba en la segunda vuelta; Roi lo confirma.
- **P1612, el aviso antes del clic**, con la frase de Iria: «Aquí tiene empezada su cabaña la casa de …: tendrá que volver a empezarla en otro sitio.». `TextGame::site_begun_by` es la única definición (la cabaña de otra casa en su ventana, empezada, en ese solar y no mandada hoy a otro). La ficha lo dice como primera línea tras la cabecera (ocupa el hueco de una razón, como «Ya está empezada aquí.»), y llega a Unreal por `galsim_game_site_sheet` sin cambiar la interfaz C. La tarjeta lo dice una vez por cabaña, bajo la primera casa sin elegir cuyo favorito es ese solar. Caso «se ve» `sitios_desplaza`.
- **QA 6 de Uxía:** C4, la 404 aplicada sale en las Novedades como «La casa de X levanta su cabaña en el sitio N.», con el número de orden solo con `--pruebas`. C6, «Aquí ya hay una casa.» cuando lo que ocupa el solar ya es vivienda; mientras se levanta, sigue «Aquí ya se va a levantar otra.» [→ IRIA: la frase es de Uxía]. C8, una tarjeta nombra todas sus casas de la misma manera: la pareja solo si todas las líneas son parejas. C3 se queda como está («el parapeto», Iria). C1, C2, C5, C7 y C9 quedan para la vuelta de Roi (P1613).

### Dictamen de la ficha de un sitio ocupado (Iria, 26-12-2026; QA 6 de Uxía, C6)

- **Visto bueno a las dos**, sin cambios: «Aquí ya hay una casa.» (ya es vivienda) y «Aquí ya se va a levantar otra.» (en obra). Son castellano llano, sin palabras de otra época, y no afirman nada histórico. Distinguen bien lo hecho de lo que se levanta.
- **Con P1618**, una condición: en la ficha que ve la casa de **su propio** sitio manda «Donde estaba la vieja: el suelo ya está hecho.» y no sale «Aquí ya hay una casa.». Si salen las dos, se contradicen: una dice que el sitio está ocupado y la otra que está disponible para rehacer. Las otras casas siguen viendo «Aquí ya hay una casa.».
- Levantar en el mismo sitio de una casa anterior está documentado en Castrolandín y en Alto do Castro [CONSENSO]. Que lo hiciera la misma casa es [RECONSTRUCCIÓN] (`construccion.md` §5.8.3). La línea va en el códice, en `docs/codice/donde-ponia-cada-casa-su-sitio.md`.

## Consecuencias

- La partida de la fundación cambia (las casas construyen de verdad y la norma 100 siembra menos), así que la huella de oro cambia; los mundos sin construcción no.
- `galsim_texto` gana `obras`, `obra N`, `sugerir-obra`, `prioridad`, `dirige`, `pausar`, `seguir-obra` y `dejar`, y el parte de estación dice dónde duerme cada casa y cómo está su casa.
