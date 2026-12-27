# 0094 · Las bodas con los vecinos de registro, CF18-a y CF18-b (técnica)

- **Fecha:** 2026-12-27
- **Quién decide:** Antía (programación), sobre el encargo de Roi `docs/diseno/conflictos.md` §18 (P1720–P1738), el dictamen de Iria (§18.12), la respuesta de Roi (§18.13) y la base histórica de `docs/historia/04-hierro-castreno/parentesco-y-parejas.md` §2.7.
- **Rama:** `claude/cf18`. Hechas **CF18-a** (núcleo, datos y criterios) y **CF18-b** (el texto). Quedan CF18-c y CF18-d, como estaba previsto (§18.10).

## Dónde vive

- **`WeddingsSystem`** (`sim/include/galsim/weddings.hpp`, `sim/src/weddings.cpp`), registrado **el último de todos**, detrás de las llegadas (los bloques guardados son posicionales). Roi proponía meterlo en `ArrivalsSystem`. Va aparte por tres motivos:
  1. GF10 y la condición de 0093 piden las bodas encendidas **con y sin llegadas**. Dentro de las llegadas habría que guardar dos interruptores en un bloque que hoy está vacío cuando las llegadas están apagadas.
  2. Así no se toca la versión del bloque de las llegadas (que ya es la 2).
  3. La copia del día vivido de Una vida (`setup_castro` + `World::load`) lo hereda del bloque, como cualquier sistema.
- **Apagado y sin estado** (bloque vacío, fuera de la huella) salvo con `FoundingOptions::neighbour_weddings` (por defecto `false`), y solo se enciende con los vecinos encendidos. Encendido, el bloque lleva la cabecera y la lista de bodas (vacía si aún no hubo ninguna), como las llegadas: lo necesitan la copia de Una vida y una partida cargada con `setup_castro`, que no sabe qué opciones tenía. Una partida de antes carga (le falta el último bloque y el sistema queda apagado).
- Lo encienden `galsim_texto` (`GameOptions`; `--sin-bodas` lo apaga), `galsim --agenda --vecinos` (`--sin-bodas`), `GALSIM_GAME_WEDDINGS` (0x200, nuevo bit dentro de `GALSIM_GAME_TEXT`; añadir un bit no sube `GALSIM_API_VERSION`), `galsim_bench --bodas` y los criterios.
- **Todo lo que da de alta o muda gente va en `on_dawn`**, como las llegadas: la demografía, los nombres, la comida, las habilidades y la agenda ven a quien llega el mismo día.
- **Nadie escribe en otro sistema.** Leen el suceso 60 del día:
  - la demografía, por puntero: `wedding_partner` (empareja a quien llega con un suceso de unión) y `away` (deja estar a quien se fue);
  - los vecinos: parentesco +`parentesco_boda` (el olvido cuenta desde la boda: `kin_year_`), tamaño ±1 y, entre dos vecinos, su parentesco de par;
  - los conflictos: cierran el rencor vivo más grande de peso ≤ 3 con ese vecino (`ConflictSystem::grudge_weight`, una sola regla: el peso del conflicto del rencor, 4 si es de una vida) y recalculan el recelo;
  - la comida: quien llega por `kUnion` desde «ninguna parte» trae las semanas de recién llegado y la dote de la casa media por el camino de siempre (`food.cpp`, «Someone who comes to live here…»), salvo que el 60 del día diga que su castro tiene hambre (P1736). Quien se va con `leave_world(…, kUnion)` se lleva su dote por el camino de siempre (comprobado: la salida a `kNoSettlement` con `kUnion` entra por él).

## Códigos (confirmados en la rama del estudio el 27-12)

| Qué | Código | Nota |
|---|---|---|
| Suceso | **60 `kNeighbourMarriage`** | Ya estaba reservado. Sujeto = nuestra persona; objeto = quien llega (0 si se va); valor `wedding_value::ours`: vecino (bits 0–3), viene (4), la razón práctica de los nuestros (5–6), a quién cuida (7–8), el parentesco después (9–16), convite en el último año (17), su castro con hambre (18), 0 (19) y si la razón cambió la regla de 0012 (20). Entre dos vecinos: sujeto 0, objeto 0, `wedding_value::between` (el castro de la novia, el del novio, el parentesco del par después y el bit 19 a 1) |
| Mudanzas | `move_reason::kUnion` (1), **sin código nuevo** | Quien viene, desde el origen 0; quien se va, con `World::leave_world` |
| Flujo de azar | **`WEDD`** propio, con propósitos 1 (el sorteo de cada persona y mes), 2 (cuál de los que salen y el vecino), 3 (residencia y edad), 4 (los pares de vecinos) y 5 (reservado al gancho) | No toca el azar de las llegadas (`ARRV`) |
| Interfaz C | `GALSIM_GAME_WEDDINGS` 0x200 | En `GALSIM_GAME_TEXT` |
| CF18-d (sin usar aún) | suceso 166 `kCourtship`, orden 943 `kLifeCourtAnswer` | Siguen libres |

## Datos: `data/vecinos.json`

Junto a los que ya había (`peso_boda`, `parentesco_boda`, `parentesco_olvido_anios`, `boda_recelo_max`; `boda_anio` queda en el archivo, pero solo como nota del objetivo), con la gemela en `NEIGHBOUR_PARAMETERS` del validador:

| Dato | Valor | Rango | Certeza |
|---|---|---|---|
| `boda_fuera_anio` | **0,3** (Roi proponía 0,15) | 0–1 (diseño: 0,05–0,4) | equilibrio |
| `boda_fuera_espera_anios` | **0** (Roi proponía 2) | 0–10 | equilibrio |
| `boda_fuera_edad_max_mujer` · `_hombre` | 40 · 50 | 18–60 · 18–70 (nunca menos de 18) | equilibrio |
| `boda_entre_vecinos_anio` | 0,03 por par | 0–1 | equilibrio |
| `lazo_edad_max` | 55 | 18–100 | reconstruccion, `fernandez_cortizo_2004` |
| `banquete_boda` · `banquete_boda_dias` | 2 · 365 | 1–5 · 0–3650 | equilibrio |
| `peso_boda` de Castrovite | **0,15** (Roi e Iria: 0,1; «si queda bajo el 0,5 %, se sube hacia 0,15») | 0–10 | el registro es `consenso`; la nota dice que este peso es [RECONSTRUCCIÓN], con `fernandez_cortizo_2004` en sus fuentes |

- `banquete_boda` y `banquete_boda_dias` van en `vecinos.json` y **no** en `comida.json` como pedía §18.6, para no tocar a la vez un archivo que edita la E4a (`claude/economia-e4a-3`). Si la E4a los añade a `comida.json`, al juntar hay que quedarse con uno solo.
- `fernandez_cortizo_2004` entra en `data/fuentes.json` con la cita de `parentesco-y-parejas.md`.
- El cargador rechaza cualquier edad máxima por debajo de 18, y el núcleo nunca casa a nadie de menos de 18 aunque los datos lo permitieran.

## Cómo funciona

- **Quién puede** (`WeddingsSystem::why_not`, la única regla para el sorteo, `--pruebas` y los criterios):
  - de Castrolandín y de 19 a 40 años (ella) o de 22 a 50 (él): `edad_union_*` + `boda_fuera_espera_anios`, nunca menos de 18;
  - sin pareja;
  - si es mujer, todavía buscando para la demografía (`DemographySystem::seeks_partner`: no estéril, y si es viuda, pasada la espera y con el sí a volver a casarse);
  - **nunca quien llegó pidiendo sitio**, sea aún «de fuera» o ya «de aquí». Es más estricto que «que no sea de fuera» de §18.2, pero así se cumple por construcción la condición de Iria de 0093: nadie a la vez llegada y boda;
  - ni en cama ni herida, ni de duelo;
  - que no se haya ido nadie de su casa por boda en el último año (misma casa ese día, o un pariente de primer grado);
  - nunca la persona que llevas en Una vida (es CF18-d);
  - **sin candidato ordinario** (`DemographySystem::no_candidates`, de solo lectura, una pasada por los vivos):
    - para ella, ningún soltero que pudiera elegir hoy (límite de edad de 0018, parientes políticos y `kin_pairing` = `kAllowed`: un primo hermano no cuenta);
    - para él, ninguna soltera que busque, o que vaya a buscar en el próximo año (`seeks_soon`), que lo tendría en su ventana.
- **El sorteo:** el 1 de cada mes, al alba, cada persona que puede tira con `boda_fuera_anio` / 12 y su propio flujo. Si salen varias, se casa una de ellas, al azar (como mucho una boda al mes). El vecino se elige con `weight_of`: `peso_boda` × (1 + parentesco / 100), × `banquete_boda` si hubo un convite con él en los últimos `banquete_boda_dias`. Fuera quedan:
  - los de recelo ≥ `boda_recelo_max`. El recelo es el que enseña `postura` (los rencores de los conflictos, `distrust_us`); sin conflictos, el del registro del vecino;
  - los que tienen un agravio de una vida abierto con nosotros (un conflicto abierto de peso 4 o `life`);
  - los que no existen ese año;
  - los de `peso_boda` 0 (Alto do Castro y «los de fuera»).
- **El convite** es el suceso 106 de la E4a (`kDelivery`) de clase `kFeast` con ese vecino.
- **Quién se muda** (`reason_to_stay`, la única regla): la de 0012 (`residencia_con_la_mujer`). Si los nuestros saldrían y tienen una razón práctica (llevan la casa, `head_of`; tienen hijos de menos de `edad_dependencia` aquí; son el único hijo o hija adulto en la casa de un padre o una madre viudos), viene la otra persona. La razón se guarda siempre, y también si cambió la regla (`overrode`). Solo en ese caso se dice («Viene ella, porque él cuida de su madre»).
- **Quien viene** es gente nueva (`add_founder` sin casa + `move_person(…, kUnion)`). Su edad: la de los nuestros ± la diferencia de `edad_union_hombre` − `edad_union_mujer`, con ± `margen_edad_union_mujer`, dentro del límite de 0018 (el de viudos si los nuestros lo son), nunca de menos de 18 ni de la edad mínima de unión de su sexo, y ella como mucho de `boda_fuera_edad_max_mujer`. La demografía los empareja con un suceso de unión (`pair_wedding`), así que los parientes políticos de 0018 valen después.
- **Quien se va** sale del mundo (`leave_world`), queda en el registro y no muere.
- **Bodas entre dos vecinos:** por cada par de castros de registro (los cinco: diez pares), `boda_entre_vecinos_anio` / 12 al mes, sin recelo ≥ `boda_recelo_max` entre ellos. Es una noticia del bloque 4 y +`parentesco_boda` al par. No escala con el tamaño (era opcional, P1726).

### Lecturas técnicas (provisionales, para Roi)

1. **«Si las dos personas tienen razón, no hay boda ese mes» no puede darse con un vecino de registro:** la otra persona no tiene casa simulada, así que no tiene razones. Llegará con CF18-c (sus padres en el registro). Hoy, si los nuestros tienen razón, siempre viene la otra persona.
2. **Una soltera «que busca» para un hombre** es la que busca o buscará en el próximo año (la vuelta anual de la demografía). Una niña de 15 años no le quita a un hombre de 24 la boda de fuera.
3. **«No se ha ido nadie de su casa»:** la misma casa provisional ese día, o un pariente de primer grado (las casas se nombran por su miembro de id más bajo, que cambia al irse).
4. **CF18h** se mide metiendo en el registro un suceso 106 de convite cada dos años (la herramienta), porque la 115 que lo trae es de la E4a, que se hace en paralelo.

## El texto (`sim/apps/galsim_texto/weddings_text.cpp`, CF18-b)

Con las frases de Iria de §18.12:

- **El parte** (Novedades, bloque 3; no corta el tiempo):
  - «Se casan {A}, de la casa de {B}, y {C}, de los de abajo (Meira, «O Castelo»). Ella viene a vivir aquí. Trae dos cabras para la casa.»;
  - «Se casa {A}, de la casa de {B}, con uno de los de la otra ladera (Xinzo). Se va a vivir allí y se lleva dos cabras.».
  - El nombre del mapa va solo en la primera boda con ese vecino (P1578). La razón práctica, solo con `--pruebas`. La mudanza, la unión y la dote de ese día no salen aparte: las cuenta esta línea (`wedding_told`). Nunca «dote»: siempre «se lleva dos cabras» (con palabras, no cifras).
- **Entre dos vecinos** (bloque 4): «Dicen que una de los de abajo se casa con uno de los de la otra ladera.».
- **La ficha** (`oficios <persona>`):
  - «Vino de los de abajo (Meira…) al casarse con {A}, hace dos años.» («este año» el primero), con la razón si cambió la regla;
  - de quien se fue: «Se fue a vivir con los de la otra ladera (Xinzo) al casarse, hace tres años.».
- **`postura`**, detrás de la relación con cada vecino: «Tenemos parientes allí: {A} se casó allí; {C} vino de allí.». Hasta tres nombres y «, y {n} más». Quien se fue cuenta mientras no pase de `lazo_edad_max`; quien vino, mientras viva aquí.
- **Una vida:**
  - al alba, «Hoy viene a vivir con vosotros {C}, de los de abajo: se casa con tu hermano.» si es de su casa;
  - esa noche, «{A} se ha ido hoy con los de la otra ladera: se ha casado allí. Se ha llevado dos cabras.».
- **`bodas`, solo con `--pruebas`:** las bodas, el peso y el recelo de cada vecino, y por qué no puede cada soltero o viudo de la edad.

## Pruebas

- `test_weddings.cpp`:
  - los datos;
  - apagadas o sin vecinos, la misma huella;
  - quien puede cumple §18.2 (edad, sin pareja, sin candidato, ella buscando), y un hombre con una soltera de su edad que busca y no es pariente tiene candidato;
  - una boda forzada (`force_wedding_for_test`): quien viene es nuevo, adulto y emparejado, y quien se va sale del mundo y no muere;
  - las razones prácticas: nadie se va dejando críos aquí;
  - determinismo, y guardar → cargar en un mundo con otra semilla → seguir cinco años idéntico;
  - la boda cierra un rencor de peso ≤ 3 y nunca uno de una vida.
- `test_robustness.cpp`: «Corrupt weddings in a save» (200 mutaciones del bloque con dos bodas).
- Las historias de antes con vecinos van sin bodas: `--sin-bodas` en los casos «se ve» `charla_grupos`, `robo_hijos_ida`, `llegada_les_da` y `novedades_el_de` y en `texto_pleito`, y `neighbour_weddings = false` en `test_text_lead` y `test_text_story`. El tamaño fijo de «Corrupt agendas» crece en los 20 bytes del bloque vacío de las bodas. Caso «se ve» nuevo: `boda` (semilla 8).
- **Verificado el 27-12:**
  - en debug, `ctest -E galsim_tests` 168 de 168 tras esos cambios y `galsim_tests` 525 de 525;
  - en sanitize, `ctest -E galsim_tests` 169 de 169 y, de `galsim_tests`, los 12 casos que toca CF18 (bodas, robustez de bodas, agendas y llegadas, `test_text_lead` y `test_text_story`). El `galsim_tests` entero en sanitize no lo he pasado: tarda más de dos horas con la nube cargada; lo pasa la CI;
  - `validar_datos.py`: «Datos válidos».
- Dos avisos de `-Wsign-conversion` que solo salen con sanitize, ya presentes en la rama del estudio, arreglados con un `static_cast` (`arrival_criteria/main.cpp:224`, `test_arrivals.cpp:394`).

## Medidas

`galsim_conflict_criteria --bodas --comprobar` (release, nube cargada; larga 100 × 50 con vecinos, conflictos, mando, llegadas y bodas; pares 40 × 50; convite aparte, 80 × 20):

| N.º | Resultado | Objetivo | Veredicto |
|---|---|---|---|
| CF18 | 701 bodas en 5 000 castro-años = **0,140** al año. Cumplen §18.2 cada mes 0,45 personas de media; de los demás solteros y viudos de la edad, 0,84 no buscan (estériles, viudas en la espera o sin el sí), 0,42 tienen con quién dentro y 0,31 llegaron de fuera | 0,1–0,3 | cumple |
| CF18b | Castrovite 25 de 3 390 uniones = **0,74 %** (Wilson 0,50–1,09); los cuatro cercanos 676 de 701 = 96 % (Meira 165, Xinzo 163, Montesandeu 185, Castroloureiro 163, Castrovite 25) | 0,5–2 %; ≥ 90 % | cumple |
| CF18c | menores 0, recelo ≥ 50 0, agravio de una vida abierto 0, cerrado por una boda 0, cabezas de un castro con hambre 0, padres viudos solos 0, candidato ordinario dentro 0 (comprobado aparte de `no_candidates`), «de fuera» 0, críos 0 | 0 | cumple |
| CF18d | sin razón práctica se van 53 de 92 mujeres (58 %; Wilson 47–67) y 67 de 157 hombres (43 %; 35–50); la razón cambió la regla en 188 (lleva la casa 162, críos 5, padres 21) | 60 % · 40 % | cumple |
| CF18e | 2 136 de 3 390 = **63,0 %** | 40–85 % | cumple |
| CF18f | adultos de 25–45 sin pareja al final: 16,9 % con bodas, 22,7 % sin; hombres de 46 o más que nunca tuvieron pareja: 5 de 193 con, 17 de 165 sin | menos con bodas | cumple |
| CF18g | nacidos de primos hermanos 0,33 % con bodas (14 de 4 207) y 0,31 % sin (11 de 3 546) | 0–5 % (1–3 el objetivo); no más con bodas | cumple (por debajo del 1–3 que Iria esperaba: con Alto do Castro al lado casi nadie tiene que tirar de un primo) |
| CF18h | 80 × 20 (`--semillas 0 --convite 80`): en el año que sigue a cada convite, 40 bodas con convite frente a 23 «nunca» = **×1,74**; en toda la partida, 82 / 66 = ×1,24 (con un convite cada dos años, el ×2 vale un año de cada dos) | ×1,5–2,5 | cumple (en el año del convite; P1706 dice «durante un año») |
| CF18i | parentesco al final (media): Meira 26,4, Xinzo 31,5, Montesandeu 27,4, Castroloureiro 16,3, Castrovite 0,6 | se informa | — |
| GF2 | 1 508 personas que piden sitio / 2 136 que mueven las parejas con otro castro (entran 1 289, salen 847) = **0,71** | 0,3–1,0 | cumple |
| GF10 | con bodas en los dos brazos: 57,7 con llegadas / 49,4 sin = **+16,8 %**; sin bodas: 47,6 / 37,8 = +25,9 % | 15–35 %; con bodas, no más de 5 puntos por encima | cumple (−9,1 puntos: las llegadas no bajan) |
| 0093 | nadie a la vez llegada y boda: 0; el crecimiento de fuera junto, 57,7 frente a 37,8 = **+52,7 %** | 0; el 45 %, se informa | cumple; +52,7 % para Breogán |
| H1.4 | con bodas y llegadas: 36 de 40 sin extinción ni bajar de la mitad ni pasar del triple, +1,45 % al año, mortalidad infantil 291 ‰, edad media al morir 18,6, casos absurdos 0; sin bodas: 39 de 40, +1,03 %, 289 ‰, 19,0, 0 | sigue | casos absurdos 0; 4 de 40 partidas salen del rango con bodas frente a 1 sin (no he mirado aún si por arriba o por abajo: va a Roi) |

**CF18j, el coste** (`galsim_bench --fundacion --conflictos --llegadas [--bodas] --perfil --years 20`, release, semilla 42, tres pases cada uno, con `boda_fuera_anio` y `boda_entre_vecinos_anio` a 0 en una copia de `data/` para que las dos historias sean la misma): el alba con las bodas sube de 3,7–4,4 ms a 4,2–5,1 ms en 20 años. Son **≈ 1,0–1,5 ns por persona-día** (mínimo y media; la nube cargada da ±1 ms). Su `on_day` está vacío (0,8 ns, lo que cuesta el observador). Para no pasar de 2 ns, las casas provisionales (una pasada por el mundo) solo se calculan si alguien pasa todo lo demás, y `no_candidates` va justo antes, tras los filtros baratos.

**CF3, QC2, CF12 y CF23 con bodas** (`galsim_conflict_criteria --semillas 200 --anios 10 --largas 40 --anios-largas 50 --llegadas --con-bodas`): cumplen todos, y la lista de veredictos es la misma que sin `--con-bodas`, línea a línea (CF1, CF2, CF27, W10 y PL1c ya no cumplían sin bodas: W10 66,2 % sin y 67,4 % con; PL1c 7 distintos sin y 5 con). CF3 B 30,7/24,4/25,0/2,2/12,1/5,6; CF3 C 21,8/8,9/23,0/0/30,2/16,1; CF12 media 0,18 y máximo 4 (todas las escalas 0,30 y 5); CF23 26,5 %; QC2 0,45 casas por siglo, avisos 0,75. Las bodas entre dos vecinos: 0,26 al año.

## Frases nuevas fuera de §18.12 [→ IRIA]

1. El parte sin «de la casa de …» cuando quien se casa lleva su casa: «Se casan {A} y {C}, de los de abajo (Meira). Ella viene a vivir aquí.» y «Se casa {A}, con uno de …».
2. «Viene él, porque ella tiene a sus hijos aquí.» (Iria solo dio la de él) y «Va él, porque ella cuida de …» no se usa: con un vecino de registro solo viene la otra persona.
3. «Tenemos parientes allí: …, y {n} más.»: dónde va «y {n} más» cuando hay idos y venidos.
4. La ficha de quien vino, con la razón en pasado (el presente chirriaba detrás de «Vino de …»): «Vino ella, porque él cuidaba de su madre.», «… él llevaba la casa.», «… él tenía a sus hijos aquí.».
5. La ficha de quien se fue, en `oficios <persona>` (no hay «los que ya no viven aquí» en `gente`).
6. Con `--pruebas`, «En esta partida no hay bodas con los vecinos.» y las palabras de `bodas` («puede», «tiene con quién dentro», «su casa ya perdió a alguien»…).

## Lo que falta

1. **CF18-c** (los nuestros de allí) y **CF18-d** (el cortejo de Una vida), como estaba previsto.
2. En Una vida, la boda de otra casa en una charla (M2b): sin plantilla (Roi, §18.13: CF18-d).
3. Escalar `boda_entre_vecinos_anio` con el tamaño de los castros (opcional, sin hacer).

## Iria, 27-12

Revisión de las frases [→ IRIA]. Ningún anacronismo; no hay veto.

1. **El parte sin «de la casa de …»**: bien. «Se casan {A} y {C}, de los de abajo (Meira). Ella viene a vivir aquí.» y «Se casa {A}, con uno de …» se leen limpias; con casa, las comas («{A}, de la casa de {X}, y {C}») también. Se quedan.
2. **«Viene él, porque ella tiene a sus hijos aquí.»**: bien; que «Va él, porque ella cuida de …» no salga con un vecino de registro es coherente. La regla de quién se muda es [DEBATIDO] (biblia, parentesco) y la razón práctica no contradice nada.
3. **«y {n} más»**: cambiado. Pegado a la última cláusula («Comea vino de allí, y dos más») parece que esos dos también vinieron. Ahora va tras punto y coma: «Tenemos parientes allí: Toutona se casó allí; Cloutia vino de allí; y dos más.».
4. **La razón en pasado** («Vino ella, porque él cuidaba de su madre.», «… llevaba la casa.», «… tenía a sus hijos aquí.»): bien, el pasado concuerda con «Vino de …». Se quedan.
5. **La ficha de quien se fue en `oficios <persona>`**: sin objeción histórica; es interfaz. «Se fue a vivir con {los de abajo} al casarse, hace {n} años.» está bien.
6. **`--pruebas`**: bien, salvo «en cama o herida», que solo vale en femenino: ahora «en cama o con heridas». «En esta partida no hay bodas con los vecinos.» y el resto se quedan.
7. **«Allí no había tierra para una casa más.»** (motivo de pareja en pasado, de Antía): correcta y sobria. Se queda.

## 0,15 (decisión 0097)

Antía, 27-12. `boda_fuera_anio` baja de 0,3 a **0,15** (`data/vecinos.json`, con la nota a 0097); Castrovite sigue con `peso_boda` 0,15 y `boda_fuera_espera_anios` en 0 (P1780). Cambios en la herramienta (`sim/apps/conflict_criteria/weddings.cpp`):
- CF18 se juzga en **0,08–0,3**;
- el crecimiento de fuera junto se juzga (≤ +45 %, P1785);
- H1.4 en los **cuatro casos** (con y sin bodas, con y sin llegadas), con 100 pares por defecto, juzgado a ≥ 95 % con `judge_share` (Wilson al 95 %), las partidas que se salen **por arriba** (> triple) y **por abajo** (extinción o < mitad) aparte y, de cada una, la semilla, el año en que se sale y lo que entró (nacidos, llegadas y las que vuelven, parejas con otro castro que entran y salen, bodas con vecinos), frente a la media de su tanda (P1784).

**Medida** (`galsim_conflict_criteria --bodas --semillas 100 --pares 100 --convite 0 --comprobar`, release; larga 100 × 50 y pares 100 × 50, semillas 3000–3099):

| | Cifra | Objetivo | |
|---|---|---|---|
| CF18 | 486 bodas en 5 000 castro-años = **0,097** | 0,08–0,3 | cumple |
| Quién puede cada mes | 0,68 personas | — | |
| CF18b Castrovite | 15 de 3 093 uniones = **0,48 %** (Wilson 0,29–0,80 %) | 0,5–2 % | **NO CUMPLE** (por poco; con 0,3 daba 0,74 %) |
| CF18c, CF18d, CF18e, GF2, 0093 | 0; mujeres 59 %, hombres 48 %; 60,8 %; 0,78; 0 | | cumplen |
| CF18f (25–45 sin pareja) | 16,5 % con / 20,8 % sin; hombres de 46+ que nunca: 12 de 446 / 38 de 408 | menos con bodas | cumple |
| CF18g (de primos hermanos) | 0,10 % / 0,12 % | ≤ 5 %, no más con bodas | cumple |
| **GF10** (con bodas en los dos) | 53,9 / 44,3 = **+21,7 %** | 15–35 % | cumple |
| guarda de 0093 | −1,6 puntos (sin bodas +23,3 %) | ≤ 5 | cumple |
| **Crecimiento de fuera junto** | 53,9 / 38,5 = **+40,0 %** | ≤ +45 % | cumple |
| **H1.4 con bodas y llegadas** | **96 de 100** (Wilson 90–98 %); 3 por arriba, 1 por abajo; +1,30 %/año | ≥ 95 % | cumple |
| H1.4 con bodas, sin llegadas | 99 de 100; 0 por arriba, 1 por abajo; +0,87 %/año | | cumple |
| H1.4 sin bodas, con llegadas | 100 de 100; +1,05 %/año | | cumple |
| H1.4 sin bodas ni llegadas | 99 de 100; 0 por arriba, 1 por abajo; +0,55 %/año | | cumple |

**Las que se salen** (con bodas y llegadas; media de la tanda: 98,7 nacidos, 8,1 llegadas netas, +2,8 por parejas con otro castro):
- **Por arriba, 3027, 3036 y 3096**: empiezan con 26–27 y acaban en 76–88; se salen **tarde, los años 35, 38 y 49**. Lo común es **la natalidad**: 161, 145 y 144 nacidos (×1,5 la media). Las llegadas netas (22, 13, 10) y las parejas con otro castro netas (+8, +11, +1) suman encima, pero solas no la explican: 3096 tiene +1 por parejas. Ninguna se sale en los dos casos sin llegadas.
- **Por abajo, 3003** (29 → 14, el año 46, muchas parejas que se van: 15 salen, 4 entran) y **3018** (la misma semilla se sale por abajo con bodas y sin llegadas y sin nada: es la base, no las bodas).
- Con 100 pares, H1.4 cumple en los cuatro casos; con bodas y llegadas queda justo (96 %), y el intervalo baja a 90 %. No toco más cifras (0097).

**El caso «se ve» `boda`** (semilla 8) sigue dando su escena con 0,15: no cambia.

**Huellas:** ninguna cambia (todas las de ctest corren sin bodas o sin vecinos); solo la comprobación del dato en `test_weddings.cpp` (0,3 → 0,15).

### Castrovite a 0,2 (Breogán, 27-12; P1786)

Con las bodas a 0,15, CF18b daba 0,48 % (por debajo del 0,5 %). Con `peso_boda` de Castrovite a 0,2, en 100 × 50 (`--bodas --convite 0`): CF18 0,097 al año; CF18b 16 de 3 092 = 0,52 % (Wilson 0,32–0,84 %), los cuatro cercanos 97 %; GF10 +21,7 %; crecimiento de fuera junto +40,0 %; H1.4 96, 99, 100 y 99 de 100 en los cuatro casos. Todo cumple.
