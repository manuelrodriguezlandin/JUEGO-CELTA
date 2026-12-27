# Fichas de Fab para Castrolandín (decisión 0095, 61 a)

_Xoán, 27-12-2026. Rama `claude/xoan-fab-metahuman`. La lista de datos es `game/Fuentes/Fab/fichas.json`; estas tablas salen de ella con `python3 tools/render/fab_fichas.py --tabla`. Nada de Fab se sube al repositorio (ADR 0078): solo esta lista._

## Resumen

- **54 fichas**, todas de Quixel: 44 de **Megascans** (superficies, calcas y 3D) y 10 de **Megaplants**. Las 54 costaban **0 $** el 27-12-2026 en los dos niveles (Personal y Professional), con la **licencia estándar de Fab**; ninguna está marcada *NoAI* ni como generada por IA. Lo leí en la API pública de búsqueda de Fab (`www.fab.com/i/listings/search` y `/i/listings/<id>`), que **ya responde desde la nube**. Las imágenes de las fichas (`media.fab.com`) siguen bloqueadas aquí: he elegido por título, etiquetas, tamaño escaneado y la especie que declara la ficha. Lo que pide ojo va en la última columna.
- **Prioridad 1 (26 fichas):** suelos para las 7 capas del terreno, rocas de granito y las plantas que más se ven desde la cámara del gestor. Con estas basta para que el plano A deje de ser gris.
- **Prioridad 2 (24):** lo que se ve de cerca (la croa a pie, la ribera, la casa por dentro, el ganado) y las Megaplants del PC del hermano.
- **Prioridad 3 (4):** deseables, si Iria las da por buenas.
- **20 fichas llevan [→ IRIA]:** especies que la ficha no dice o que no son exactamente las de la biblia, y colores de granito y lana.

## Lo que he aprendido al buscar (y cambia el plan)

1. **Las Megaplants son solo Nanite y no traen LOD.** La ficha técnica de las 10 dice «Nanite: Yes · LODs: No»: son mallas con esqueleto para el viento (*Nanite Foliage* y *Dynamic Wind*, los dos experimentales), con un grafo del editor de vegetación (PVE). Piden activar el complemento **Procedural Vegetation Editor** y **Nanite Foliage (Experimental)**. El portátil va sin Nanite (0090), así que allí no valen tal cual (`tareas-pc.md` §10.4).
2. **El PVE rompió la compatibilidad de 5.7 a 5.8.** La documentación de Epic (página del PVE, versión 5.9) dice que «los recursos hechos para PVE en 5.7 no se abren en 5.8». Por eso hay que probar que abren en 5.9 antes de contar con ellas (§10.3). Lo bueno: el nodo de exportar del PVE «también puede escribir la geometría como malla estática normal», que es el camino para el portátil.
3. **Para el portátil, los árboles clásicos de Megascans:** el aliso (*European Black Alder*) y el avellano (*Common Hazel*) traen **7 LOD** y versiones hasta la 5.6. Del roble no hay versión clásica gratis: en el portátil, malla estática exportada del PVE con LOD, o los nuestros.
4. **Lo que no está gratis en Fab y hacemos nosotros:** tojo, xesta y brezo (*Erica*; ya hay matas propias, `matas_juego.py`), los cultivos del año 1 (escanda, cebada, mijo, panizo, haba: `campos_juego.py`), el espino y los frutales silvestres, y el suelo de brezal (va debajo de las matas).
5. **Trampas de nombre:** las fichas «Wattles» son hojas de acacia (*wattle* es la acacia australiana), no el entramado de varas; fuera. Las «Firewood» llevan la etiqueta «Cut» (troncos serrados): en el 300 a. C. se corta con hacha, fuera. Varias «Burnt Forest Floor» son de pinar: he cogido la que no.
6. **Granito:** Megascans no dice dónde escaneó cada roca. El granito de Castrolandín es del Grupo de Lage (gris, de dos micas, en bolos redondeados con líquenes): las fichas elegidas son las de bolo con líquenes, y el color se juzga con la primera captura en el PC.

## Cómo buscar otra (para la sesión del portátil o para mí)

`https://www.fab.com/i/listings/search?q=<búsqueda>&count=48` (JSON; en el portátil, con Edge sin ventana como en §0, o con `curl`). Lo que debe cumplir una ficha para entrar:
- vendedor **Quixel Megascans** o **Quixel Megaplants** (o CC0 con licencia leída), **0 $**, licencia estándar, sin *NoAI*;
- **especie declarada** que esté en `data/suelo_vegetacion.json` o en `paleoambiente.md`; si la ficha no la dice, [→ IRIA];
- nada que delate el siglo XX: cortes de sierra, ladrillo, gravilla de cantera, flores de jardín, plástico;
- versión con LOD para el portátil, o malla estática que se pueda reducir.

Después de elegir, se añade a `game/Fuentes/Fab/fichas.json` y `python3 tools/render/fab_fichas.py --comprobar` mira otra vez precio y licencia.

## Las fichas

### Prioridad 1 · lo que más cambia la escena del gestor (U1) (26 fichas)

| N.º | Ficha de Fab | Qué es | Para qué en Castrolandín | Especie o material | ¿Encaja? | Sin Nanite (portátil) y lo que hay que mirar |
|---|---|---|---|---|---|---|
| 1 | [Uncut Grass](https://www.fab.com/listings/69f0e5f2-0fce-43f5-b737-b3d18de2eb62) · Megascans, superficie | Hierba sin segar, tupida (material 2 × 2 m) | La capa de hierba: claros, prados y la croa fuera de la obra | gramíneas sin especie | sí | Mirar que no tenga flores de jardín ni trébol de césped |
| 2 | [Wild Grass](https://www.fab.com/listings/459a98c9-6424-4a96-a625-1d915f153c8b) · Megascans, superficie | Hierba corta de pasto (material 2 × 2 m) | La hierba comida por el ganado junto al cercado y en las sendas | gramíneas sin especie | sí | — |
| 3 | [Trampled Forest Path](https://www.fab.com/listings/d3634d90-b9b4-419e-acfc-7739cc5257e8) · Megascans, superficie | Senda de tierra pisada con piedrecillas y ramitas (2 × 2 m) | La croa en obra y las sendas (1,5 m a cada lado) | tierra y gravilla | sí | Mirar que la gravilla no sea de cantera (cantos redondos o de granito, sí; caliza blanca, no) |
| 4 | [Dry Grassy Ground](https://www.fab.com/listings/f62291d8-8ed3-4170-9fab-4e8184de28be) · Megascans, superficie | Tierra seca con hierba rala (2 × 2 m) | El borde entre la tierra pisada y la hierba, para que la croa no sea una mancha beis | tierra y hierba | sí | — |
| 5 | [Muddy Ground](https://www.fab.com/listings/a64ab663-9c55-44ef-aa07-5dbc6ef27d25) · Megascans, superficie | Barro húmedo con hojas y palos (2 × 2 m) | La capa de barro: orillas, hondonadas y sendas húmedas | barro | sí | — |
| 6 | [Moist Chunky Mud](https://www.fab.com/listings/80b01ee6-81a3-48c8-92eb-979f9aebcdb8) · Megascans, superficie | Barro espeso de invierno (2 × 2 m) | El barro ancho de otoño e invierno, con charcos, junto a las puertas y el cercado | barro | sí | — |
| 7 | [Rock Granite With Lichen](https://www.fab.com/listings/6286942b-20ed-4bc7-af59-17d93d5e3838) · Megascans, superficie | Granito con líquenes y musgo, de bosque (2 × 2 m) | La capa de roca: el granito que asoma en el cerro y el monte | granito | sí [→ IRIA] | Iria y Xoán: comparar el color y el grano con el granito del Grupo de Lage (gris, de dos micas); nada rosado |
| 8 | [Ploughed Soil](https://www.fab.com/listings/21e083bc-f3df-4ad5-bc30-d36bbf65410d) · Megascans, superficie | Tierra arada con terrones (2 × 2 m) | La tierra cavada de los campos abiertos | tierra | sí [→ IRIA] | El surco de arado moderno sería un anacronismo: en el año 1 se cava con azada y laya y el arado es todo de madera (biblia §3.4). Iria: ¿vale si el terrón es irregular y sin surcos rectos? |
| 9 | [Oak Forest Floor](https://www.fab.com/listings/39780389-fc04-46fe-8d92-1ed2d5c5475a) · Megascans, superficie | Suelo de robledal con hoja seca de roble (2 × 2 m) | La hojarasca del robledal y de la ribera | hoja de roble (Quercus sin especie) | dudosa [→ IRIA] | Biblia: hoja de Quercus robur, no de otra especie. Mirar la forma de la hoja (lóbulos redondos y orejuelas en la base, casi sin rabillo) |
| 10 | [Forest Path](https://www.fab.com/listings/b7a8a798-5bf2-4039-a09d-a06f47521c27) · Megascans, superficie | Senda de monte seca y pedregosa (3 × 3 m) | La base del suelo de brezal, bajo el tojo, la xesta y el brezo propios | tierra pobre y piedra | sí | En Fab no hay suelo de brezal gratis: este va debajo de las matas y casi no se ve |
| 11 | [Burnt Forest Floor](https://www.fab.com/listings/85b73693-1b7c-4a73-8c8c-ba1954918ac6) · Megascans, superficie | Suelo quemado con ceniza y hollín (2 × 2 m) | El monte quemado tras la quema de febrero (ADR 0075) y los campos recién abiertos | ceniza y suelo | sí | Otras fichas «Burnt Forest Floor» son de pinar (etiqueta Pine): esta no |
| 12 | [Granite Rock](https://www.fab.com/listings/d1777536-668e-47c7-8506-e600d0900eed) · Megascans, 3D | Bolo de granito liso con líquenes, 1,2 × 1,5 × 1 m | Los bolos sueltos del monte y del cerro; escalado ×2–4 para las peñas grandes | granito | sí [→ IRIA] | Iria: el color del granito, como la capa de roca |
| 13 | [Granite Rock](https://www.fab.com/listings/da896be1-9e7e-4b21-b90a-a5b4c492df9a) · Megascans, 3D | Bolo de granito con líquenes, 0,9 m | Bolos medianos entre el tojo y junto a las sendas | granito | sí | — |
| 14 | [Granite Rock](https://www.fab.com/listings/3e441085-0d1d-4476-93bc-e68d184026f2) · Megascans, 3D | Roca de granito angulosa con líquenes, 1,5 m | Peña rota y escarpes pequeños; la piedra que se saca para el zócalo | granito | sí | Malla abierta (sin cara de abajo): se entierra |
| 15 | [Rock Granite](https://www.fab.com/listings/481b2d60-e602-40b7-82b6-51eeb938ad34) · Megascans, 3D | Bolo de granito con musgo, 1,1 m | Variedad de bolos en el robledal | granito | sí | — |
| 16 | [Granite Rocky Ground](https://www.fab.com/listings/146ee9db-634a-41b9-8bef-592843dabc3c) · Megascans, 3D | Losa de granito a ras de suelo con ramitas, 2,3 × 2 m | Afloramientos planos en la croa y en las sendas (donde el relieve tiene roca) | granito | sí | Malla abierta: va a ras del suelo |
| 17 | [Small Granite Rock](https://www.fab.com/listings/e647e9d7-ac66-46d9-8656-5034d0918030) · Megascans, 3D | Piedra de granito redondeada, 0,8–1 m | Piedra suelta del monte y del borde de los campos (lo que se despedrega) | granito | sí | — |
| 18 | [Megaplants: English Oak](https://www.fab.com/listings/83642c38-7661-4df1-8629-0422e1898d26) · Megaplants, 3D · UE 5.7–5.8 | Megaplant: roble carballo (Quercus robur), con grafo de PVE | El árbol que manda: robledal aclarado, bosquetes y robles viejos | Quercus robur (declarada en la ficha) | sí | Solo Nanite (Nanite Foliage, experimental), sin LOD; UE 5.7–5.8, por probar en 5.9 (§10.3). En el portátil, malla estática con LOD (§10.4) o los nuestros |
| 19 | [European Black Alder](https://www.fab.com/listings/9de7ce19-5813-42d2-a5f0-5e6447006f72) · Megascans, 3D · UE 4.25–5.6 | Aliso negro (Alnus glutinosa), árboles y brinzales con 7 LOD | La galería del río y el regato | Alnus glutinosa (nombre de la ficha (European Black Alder)) | sí | Clásico de Megascans con LOD (hasta UE 5.6): el que vale en el portátil |
| 20 | [Common Hazel](https://www.fab.com/listings/81bc7ba6-4686-4f94-9d2b-83eb1fdc4079) · Megascans, 3D · UE 5.1–5.6 | Avellano (Corylus avellana), matas y brinzales con LOD | Bordes del bosque, setos y riberas; las varas del entramado | Corylus avellana (nombre de la ficha (Common Hazel)) | sí | Clásico con LOD (UE 5.1–5.6): vale en el portátil |
| 21 | [Megaplants: Common Heather](https://www.fab.com/listings/5d88b60a-524c-4774-a9d7-7e1cd4510be6) · Megaplants, 3D · UE 5.8–5.8 | Megaplant: brecina o queiroga (Calluna vulgaris) | El brezal bajo de suelo pobre del monte | Calluna vulgaris (declarada en la ficha) | sí | Solo Nanite, sin LOD; UE 5.8. Las matas propias de reserva siguen en el portátil |
| 22 | [Megaplants: Bracken Fern](https://www.fab.com/listings/4d60e635-7a49-4f19-818c-d018046be39f) · Megaplants, 3D · UE 5.8–5.8 | Megaplant: helecho común (Pteridium aquilinum) | Vaguadas, claros del bosque y bordes de campo; seco y rojizo en otoño | Pteridium aquilinum (declarada en la ficha) | sí | Solo Nanite, sin LOD; UE 5.8 |
| 23 | [Bracken Fern](https://www.fab.com/listings/b4bf4ef7-f341-48ee-b851-c3297909485d) · Megascans, 3D | Helecho común escaneado (verde y seco) | El helecho del portátil y de cerca (con LOD de Megascans) | Pteridium aquilinum (nombre de la ficha (Bracken Fern)) | sí | Mirar al importar que trae LOD |
| 24 | [Blackberry](https://www.fab.com/listings/5839c15b-97f3-452f-9ddd-3318ea2d44b4) · Megascans, 3D | Zarza con moras escaneada | Bordes, sendas, riberas y lindes | Rubus sin especie (la ficha no la dice) | dudosa [→ IRIA] | Biblia: Rubus ulmifolius. Iria: ¿vale una zarza sin especie, o la hacemos? Mirar hojas (envés blanquecino en ulmifolius) |
| 25 | [Velvet Grass](https://www.fab.com/listings/19845a7b-bc09-4a34-8837-666f4d5f3e15) · Megascans, 3D | Matas de hierba: «velvet grass» | Prado húmedo y hierba alta de los bordes | Holcus lanatus (deducida) (deducida del nombre inglés [SIN VERIFICAR]) | dudosa [→ IRIA] | Si es Holcus lanatus, es de los prados atlánticos; Iria lo confirma |
| 26 | [Cock's-foot Grass](https://www.fab.com/listings/237bfa58-1039-4835-8970-be9505d47e07) · Megascans, 3D | Matas de dáctilo («cock's-foot») | Prado y bordes de campo | Dactylis glomerata (deducida) (deducida del nombre inglés [SIN VERIFICAR]) | dudosa [→ IRIA] | Nativa en Galicia; Iria lo confirma |

### Prioridad 2 · de cerca: la croa a pie, la ribera y la casa (U2–U4) (24 fichas)

| N.º | Ficha de Fab | Qué es | Para qué en Castrolandín | Especie o material | ¿Encaja? | Sin Nanite (portátil) y lo que hay que mirar |
|---|---|---|---|---|---|---|
| 27 | [Megaplants: Black Alder](https://www.fab.com/listings/9257b627-e37a-4112-82c7-4a99c1a8aec6) · Megaplants, 3D · UE 5.7–5.8 | Megaplant: aliso (Alnus glutinosa) | El aliso de cerca en el PC del hermano, con viento | Alnus glutinosa (declarada en la ficha) | sí | Solo Nanite; UE 5.7–5.8 |
| 28 | [Megaplants: Common Hazel](https://www.fab.com/listings/27ded0d2-8bb2-4e44-a795-3a35725af218) · Megaplants, 3D · UE 5.7–5.8 | Megaplant: avellano (Corylus avellana) | El avellano de cerca en el PC del hermano | Corylus avellana (declarada en la ficha) | sí | Solo Nanite; UE 5.7–5.8 |
| 29 | [Megaplants: Elder](https://www.fab.com/listings/fe7a58b3-19fe-4249-b496-2214b32650b3) · Megaplants, 3D · UE 5.8–5.8 | Megaplant: saúco (Sambucus nigra) | Junto a las casas y en la ribera | Sambucus nigra (declarada en la ficha) | sí | Solo Nanite; UE 5.8 |
| 30 | [Elderberry](https://www.fab.com/listings/d72dd7bb-d514-4a14-8b4b-3333c99057fb) · Megascans, 3D | Saúco escaneado (Elderberry) | El saúco del portátil y de cerca | Sambucus nigra (deducida) (deducida del nombre y las etiquetas (Black, Elder, European)) | sí | Mirar al importar que trae LOD |
| 31 | [Megaplants: European Ash](https://www.fab.com/listings/fe1cd5bd-2777-40f5-95ae-04d46eabb10e) · Megaplants, 3D · UE 5.8–5.8 | Megaplant: fresno (Fraxinus excelsior) | La ribera y el robledal húmedo | Fraxinus excelsior (declarada en la ficha) | dudosa [→ IRIA] | Biblia: F. angustifolia en la ribera baja [SIN VERIFICAR]; F. excelsior también crece en Galicia. Iria elige. Solo Nanite; UE 5.8 (salió el 17-12-2026) |
| 32 | [Megaplants: Goat Willow](https://www.fab.com/listings/7186b73d-7bca-4095-b195-15f050262c64) · Megaplants, 3D · UE 5.7–5.8 | Megaplant: sauce cabruno (Salix caprea) | Al borde mismo del agua | Salix caprea (declarada en la ficha) | dudosa [→ IRIA] | Biblia: S. atrocinerea, que no está en Fab; el inventario del 19-12 lo dio por sustituto parecido. Iria decide si se acepta como licencia visual |
| 33 | [Rough Meadow Grass](https://www.fab.com/listings/82b4a272-5e9a-4113-a393-e513772da73f) · Megascans, 3D | Matas de poa («rough meadow grass») | Prado y sombra húmeda | Poa trivialis (deducida) (deducida del nombre inglés [SIN VERIFICAR]) | dudosa [→ IRIA] | Nativa en Galicia; Iria lo confirma |
| 34 | [Ribwort Plantain](https://www.fab.com/listings/86df4da9-aaed-4518-8d7e-4b933fc507c6) · Megascans, 3D | Llantén menor («ribwort plantain»), con flor | Prados pisados y bordes de senda: la planta del pasto | Plantago lanceolata (deducida) (deducida del nombre inglés [SIN VERIFICAR]) | dudosa [→ IRIA] | Iria: ¿sale en el polen de Alto do Castro o del Noroeste del Hierro? |
| 35 | [Lady Fern](https://www.fab.com/listings/3eead001-af7f-4b65-afcc-89c368f089bc) · Megascans, 3D | Helecho hembra («lady fern») | Ribera sombría y el regato | Athyrium filix-femina (deducida) (deducida del nombre inglés [SIN VERIFICAR]) | dudosa [→ IRIA] | Etiquetas de jardín (Ornamental, Home): mirar que no sea una variedad de vivero |
| 36 | [Granite Rock Face](https://www.fab.com/listings/6896fe23-db5a-427b-acd1-c826b38d43d3) · Megascans, superficie | Cara de granito meteorizada con líquenes (material) | Peñas grandes y escarpes, y la piedra del montón y del zócalo | granito | sí [→ IRIA] | Iria: color, como la capa de roca |
| 37 | [Straw and Mud Surface](https://www.fab.com/listings/35cf334b-d08f-4694-be76-1c5a54189e1b) · Megascans, superficie | Barro con paja suelta (material 0,4 m) | El suelo de dentro de la cabaña y la puerta; el barro del entramado de cerca | barro y paja | sí [→ IRIA] | Iria: la paja en el suelo del año 1 (lechos de paja, Estrabón III 3, 7); la cubierta es de brezo |
| 38 | [Mud Ground](https://www.fab.com/listings/2926f16d-4caf-48df-ba07-3f3be6cad0ed) · Megascans, superficie | Barro seco agrietado (2 × 2 m) | El barro de las paredes de entramado, de lejos y de cerca | barro | sí | Etiqueta Village: mirar que no sea adobe de ladrillo |
| 39 | [Powdered Ash](https://www.fab.com/listings/2d705483-52d7-4510-a181-18a0d6865ee9) · Megascans, superficie | Ceniza fina (material 0,36 m) | El hogar de dentro y los fuegos de la croa | ceniza | sí | — |
| 40 | [Charcoal Pile](https://www.fab.com/listings/13b5f1e8-2292-47e5-80cf-8f5f8caf6e71) · Megascans, calca | Montón de carbones (calca 0,5 m) | El hogar, los fuegos apagados y los restos de la quema | carbón vegetal | sí | — |
| 41 | [Burnt Tree Stump](https://www.fab.com/listings/e3c2a107-becf-44f6-b5d9-cb47e1567b1f) · Megascans, 3D | Tocón quemado, 1,3 × 1,5 × 1,2 m | Los tocones del monte quemado y de la roza junto al castro | madera sin especie | dudosa | Xoán, al importar: si el corte es plano de motosierra, no vale (en el 300 a. C. se tala con hacha) |
| 42 | [Broken Stump](https://www.fab.com/listings/767f5e4d-21ca-4971-8554-aab5ebd532f1) · Megascans, 3D | Tocón roto con raíces, 0,95 m | Tocones viejos y rotos del robledal y del claro | madera sin especie | sí | Roto, no serrado: vale |
| 43 | [Fallen Log](https://www.fab.com/listings/8c058dd2-d70a-4f3d-b797-bf4e80730ad5) · Megascans, 3D | Tronco caído con musgo, 1,65 m | El suelo del robledal; madera muerta que se recoge | madera sin especie | sí | — |
| 44 | [Dead Oak Branch](https://www.fab.com/listings/a95982ec-8d1b-4ac0-9d5a-0793e81ec1ea) · Megascans, 3D | Rama seca de roble, 0,9 m | Leña menuda caída en el robledal y junto a la leñera | roble sin especie | sí | — |
| 45 | [Oak Bark](https://www.fab.com/listings/68025ac3-ac2f-4166-b045-2e9e18a64038) · Megascans, superficie | Corteza de roble con musgo (material 1 × 2 m) | Los postes con corteza de las cabañas y los abrigos; los robles de reserva | corteza de roble | sí | — |
| 46 | [Hay](https://www.fab.com/listings/fdaa18a8-fa21-4e07-87c3-aa282b4162c6) · Megascans, superficie | Heno o hierba seca (material 2 × 2 m) | Lechos de paja y hierba dentro de la cabaña y el pienso del cercado | hierba seca | sí [→ IRIA] | Iria: heno para el ganado en el año 1, ¿sí o no? |
| 47 | [Tileable Sheep Fur](https://www.fab.com/listings/178c554f-4770-4ed1-b44c-efd551a218ff) · Megascans, superficie | Vellón de oveja (material 0,5 m) | La lana de las ovejas de cerca (biblia §3.4) y las pieles de oveja | lana de oveja | dudosa [→ IRIA] | Lana de oveja moderna: las ovejas del Hierro tienen fibra desigual y con pelo (biblia §2.1). Iria y Xoán, con la captura |
| 48 | [Cow Fur Tileable](https://www.fab.com/listings/5b2dcde1-780b-420c-b470-f753e20eb6bd) · Megascans, superficie | Pelo de vaca (material 1 m) | El pelo de las vacas pequeñas de cerca | pelo de vaca | sí | Solo el relieve y el brillo; el color, el de la biblia |
| 49 | [Goat Fur Tileable](https://www.fab.com/listings/10833942-69c4-4842-a8ed-06068a377bb9) · Megascans, superficie | Pelo de cabra (material 0,5 m) | Las cabras de cerca y la capa de pelo de cabra | pelo de cabra | sí | — |
| 50 | [Sheep Skin](https://www.fab.com/listings/3c13eb3b-fba4-411d-895f-26a9e10c6385) · Megascans, calca | Piel de oveja tendida (calca 2 × 2 m) | Pieles en los lechos, en la puerta y sobre los hombros del pastor | piel de oveja | sí [→ IRIA] | Iria: pieles con el pelo hacia fuera, sí (Huldremose); mirar el corte |

### Prioridad 3 · deseable, si Iria lo da por bueno (4 fichas)

| N.º | Ficha de Fab | Qué es | Para qué en Castrolandín | Especie o material | ¿Encaja? | Sin Nanite (portátil) y lo que hay que mirar |
|---|---|---|---|---|---|---|
| 51 | [Megaplants: Silver Birch](https://www.fab.com/listings/94262633-61ed-4f4b-993e-dbc24af3e6ba) · Megaplants, 3D · UE 5.7–5.8 | Megaplant: abedul («Betula pendula / papyrifera») | Abedules del monte que vuelve y de las alturas | Betula pendula / B. papyrifera (declarada en la ficha) | dudosa [→ IRIA] | Biblia: B. pubescens. La ficha mezcla una especie europea y una americana: Iria decide; si no, abedul propio |
| 52 | [Megaplants: Rowan Tree](https://www.fab.com/listings/aa1a2a69-9440-4c95-a143-706d247bc717) · Megaplants, 3D · UE 5.8–5.8 | Megaplant: serbal de cazadores (Sorbus aucuparia) | Sueltos en setos y bosque de las alturas | Sorbus aucuparia (declarada en la ficha) | dudosa [→ IRIA] | Biblia: [SIN VERIFICAR] (carbón de Maloideae sin especie) |
| 53 | [Clovers](https://www.fab.com/listings/e7671b8f-a4a4-44df-a84e-d8d453e22689) · Megascans, 3D | Matas de trébol | Prados pisados | Trifolium sin especie (la ficha no la dice) | dudosa [→ IRIA] | Etiqueta Garden: mirar que no sea trébol de césped de hoy |
| 54 | [Granite Cliff](https://www.fab.com/listings/9253e224-5522-4052-82e2-2447e62ff80f) · Megascans, 3D | Escarpe de granito, 8 × 29 × 16 m | Si el relieve tiene escarpe de roca: el roquedo grande | granito | sí | Pesado: solo en el PC del hermano |

## Para Iria: lo que pide su visto bueno antes de que el director añada nada (0095)

Las 20 fichas con [→ IRIA] de las tablas, agrupadas:
1. **Especies que la ficha no dice o que deduzco del nombre inglés:** zarza (24, *Rubus* sin especie; la biblia dice *R. ulmifolius*), las hierbas (25 *Holcus lanatus*, 26 *Dactylis glomerata*, 33 *Poa trivialis*, 34 *Plantago lanceolata*, 53 trébol), el helecho hembra (35, *Athyrium filix-femina*) y la hojarasca (9: ¿hoja de *Q. robur*?).
2. **Especies parecidas, no las de la biblia** (¿licencia visual o se hacen?): fresno *F. excelsior* (31) frente a *F. angustifolia*; sauce *S. caprea* (32) frente a *S. atrocinerea*; abedul «*B. pendula / papyrifera*» (51) frente a *B. pubescens*; serbal (52), que la biblia tiene [SIN VERIFICAR].
3. **Materiales:** el color del granito (7, 12, 36), la tierra de labor sin surcos de arado moderno (8), paja y heno en el año 1 (37, 46), la lana de oveja moderna (47) y la piel de oveja (50).

Si Iria rechaza una, se quita de `fichas.json` antes de pasar la lista al director; lo que no tenga sustituto lo hago yo (como el tojo).

## Iria, 27-12: dictamen histórico de las 54 fichas (0095)

_Revisión con derecho de veto (rama `claude/iria-fab`). Juzgo por título, etiquetas, especie declarada y la API pública de Fab, que leí otra vez el 27-12 para las 22 dudosas: no dice más que las etiquetas. Las imágenes no se abren desde la nube, así que las fichas con «sí» en la última columna se miran en el PC antes de usarlas. Los veredictos están también en `fichas.json` (`revision_iria`)._

**Resumen:**
- **32 valen** tal cual.
- **22 valen con cambios.** Nueve son de granito y llevan la misma regla, la G.
- **Ninguna queda fuera desde la nube.** Cuatro pueden quedar fuera al ver la imagen en el PC:
  - 9, si la hoja no es de *Q. robur*;
  - 41, si el tocón tiene corte de sierra;
  - 51, si el abedul no se separa de *B. papyrifera*;
  - 14, 36 y 54, si muestran barrenos.
- **Ningún anacronismo de especie:** no hay eucalipto, acacia, pino, castaño ni planta americana. Las tres sustituciones de especie (fresno 31, sauce 32 y abedul 51) son licencias visuales menores. El juego no nombra la especie, así que van anotadas aquí y no hace falta una entrada en el códice.

**Regla G del granito** (7, 12–17, 36 y 54). La roca del cerro es el granitoide migmatítico del Grupo de Lage (hoja MAGNA 152, `../historia/castros/castrolandin.md` §1.3) [CONSENSO]:
- **Color:** gris claro, de grano fino a medio, con brillos de mica (biotita negra y moscovita plateada), un bandeado ligero y vetas oscuras.
- **Lo que no:** feldespato rosa o rojo, granito oscuro casi negro y el grano gordo de cristales grandes.
- **Si el tono no coincide:** se corrige el color base en el material, no se cambia la malla.
- **Líquenes:** costras grises y amarillo verdosas sobre la roca a la luz, y musgo solo en la sombra del robledal.
- **Forma:** de lejos dominan los bolos y las lajas redondeadas por la meteorización. Las roturas angulosas, solo donde se saca piedra.
- **Ninguna marca de herramienta moderna:** ni barreno, ni cuña en hilera, ni corte de disco.

| N.º | Ficha | Veredicto | Cambios (o nota) | ¿Ver la imagen en el PC? |
|---|---|---|---|---|
| 1 | Uncut Grass | **vale** | — | sí: Que no salgan flores de jardín ni césped segado |
| 2 | Wild Grass | **vale** | — | no |
| 3 | Trampled Forest Path | **vale con cambios** | La gravilla tiene que ser jabre (xabre: arena y grava angulosa clara del granito deshecho). Nada de canto rodado de río en la croa, nada de grava de cantera calibrada ni de caliza blanca | sí: Tipo de gravilla |
| 4 | Dry Grassy Ground | **vale** | — | no |
| 5 | Muddy Ground | **vale** | — | no |
| 6 | Moist Chunky Mud | **vale** | — | no |
| 7 | Rock Granite With Lichen | **vale con cambios** | Regla G del granito (§Iria 27-12) | sí: Color y grano |
| 8 | Ploughed Soil | **vale con cambios** | Solo terrón irregular, sin surcos paralelos ni tierra volteada en lomos de arado de vertedera. El arado del año 1 es de madera y solo araña: surco somero y cruzado, o tierra cavada con azada y laya. En los campos de roza del año 1, mezclar con ceniza (11) y tocones (42) | sí: Que no tenga surcos rectos |
| 9 | Oak Forest Floor | **vale con cambios** | Solo si la hoja es de Quercus robur (lóbulos redondeados, orejuelas en la base, rabillo casi nulo). No vale si es roble americano (Q. rubra, lóbulos en punta) o si hay hojas de arce o de plátano de sombra (etiquetas Park y Garden) | sí: Forma de la hoja: decide si entra |
| 10 | Forest Path | **vale** | — | no |
| 11 | Burnt Forest Floor | **vale** | — | no |
| 12 | Granite Rock | **vale con cambios** | Regla G del granito (§Iria 27-12) | sí: Color y grano |
| 13 | Granite Rock | **vale con cambios** | Regla G del granito (§Iria 27-12) | sí: Color y grano |
| 14 | Granite Rock | **vale con cambios** | Regla G del granito (§Iria 27-12). Además, sin marcas de barreno ni de cuña (etiquetas Jagged y Sharp: mirar que la rotura sea natural) | sí: Color, grano y barrenos |
| 15 | Rock Granite | **vale con cambios** | Regla G del granito (§Iria 27-12) | sí: Color y grano |
| 16 | Granite Rocky Ground | **vale con cambios** | Regla G del granito (§Iria 27-12) | sí: Color y grano |
| 17 | Small Granite Rock | **vale con cambios** | Regla G del granito (§Iria 27-12) | sí: Color y grano |
| 18 | Megaplants: English Oak | **vale** | — | no |
| 19 | European Black Alder | **vale** | — | no |
| 20 | Common Hazel | **vale** | — | no |
| 21 | Megaplants: Common Heather | **vale** | — | no |
| 22 | Megaplants: Bracken Fern | **vale** | — | no |
| 23 | Bracken Fern | **vale** | — | no |
| 24 | Blackberry | **vale con cambios** | Licencia visual menor: zarza sin especie por Rubus ulmifolius (en Crastoeiro, solo Rubus sp.). Moras solo de agosto a octubre y flor de junio a julio; el resto del año, la zarza sin fruto | sí: Que la hoja no sea enorme y lisa (zarza de jardín) |
| 25 | Velvet Grass | **vale** | — | sí: Que sea Holcus lanatus: panícula blanda, gris verdosa o rosada |
| 26 | Cock's-foot Grass | **vale** | — | no |
| 27 | Megaplants: Black Alder | **vale** | — | no |
| 28 | Megaplants: Common Hazel | **vale** | — | no |
| 29 | Megaplants: Elder | **vale** | — | no |
| 30 | Elderberry | **vale** | — | no |
| 31 | Megaplants: European Ash | **vale con cambios** | Licencia visual menor: F. excelsior por F. angustifolia. El carbón no separa las dos especies. Si el PVE lo deja, folíolos más estrechos. Anotada en la ficha, sin entrada del códice: el juego dice «fresno», sin especie | no |
| 32 | Megaplants: Goat Willow | **vale con cambios** | Licencia visual menor: S. caprea por S. atrocinerea. Solo en forma de arbusto o arbolillo bajo al borde del agua, nunca como árbol grande suelto. Anotada en la ficha; el juego dice «sauce» | no |
| 33 | Rough Meadow Grass | **vale** | — | sí: Etiqueta Ornamental: que no sea una variedad de vivero |
| 34 | Ribwort Plantain | **vale** | — | no |
| 35 | Lady Fern | **vale** | — | sí: Etiquetas Ornamental y Home: que no sea una variedad de vivero (frondes rizadas o crestadas) |
| 36 | Granite Rock Face | **vale con cambios** | Regla G del granito (§Iria 27-12). Etiqueta Quarry: sin barrenos, cuñas ni cortes de disco | sí: Color y barrenos |
| 37 | Straw and Mud Surface | **vale con cambios** | La paja, solo después de la primera siega del año 1. Antes, el lecho y el suelo llevan helecho y brezo con pieles (ADR 0047). En el barro del entramado, la paja como desgrasante, sí | no |
| 38 | Mud Ground | **vale** | — | sí: Etiqueta Village: que no sea adobe en ladrillos |
| 39 | Powdered Ash | **vale** | — | no |
| 40 | Charcoal Pile | **vale** | — | no |
| 41 | Burnt Tree Stump | **vale con cambios** | Solo si el tocón está roto o quemado sin corte plano. Con corte de motosierra o de sierra no vale (en el 300 a. C. se tala con hacha) | sí: El corte: decide si entra |
| 42 | Broken Stump | **vale** | — | no |
| 43 | Fallen Log | **vale** | — | no |
| 44 | Dead Oak Branch | **vale** | — | no |
| 45 | Oak Bark | **vale** | — | no |
| 46 | Hay | **vale con cambios** | El heno está [SIN VERIFICAR]: no hay pruebas de prados de siega en el Noroeste prerromano. El corte de hierba del calendario es una decisión de diseño. Solo hierba seca suelta y en poca cantidad en el cercado. Nada de pacas, de almiares grandes ni de pajar (etiquetas Barn y Stable). No sirve para los lechos del año 1 (helecho y brezo) | sí: Que no sea heno prensado |
| 47 | Tileable Sheep Fur | **vale con cambios** | Solo el relieve y la normal, como el pelo de vaca (48). El color base y el rizo, los nuestros: oveja primitiva con fibra desigual y pelo, sobre todo parda y negra con alguna clara, a manchas; mechones sueltos de la muda (la lana se arranca, no se esquila) | sí: Con la captura de Xoán |
| 48 | Cow Fur Tileable | **vale** | — | no |
| 49 | Goat Fur Tileable | **vale** | — | no |
| 50 | Sheep Skin | **vale con cambios** | Color propio desigual (pardo, negro, crudo) en vez del blanco uniforme de una oveja de hoy. Borde irregular de piel desollada y curtida en casa. Para la capa del pastor, dos o tres pieles cosidas con el pelo hacia fuera | sí: Color y borde |
| 51 | Megaplants: Silver Birch | **vale con cambios** | Solo con el ajuste de B. pendula, ramas poco colgantes y corteza blanca agrietada en la base, sin la corteza de papel de B. papyrifera (americana). Si el grafo no lo separa, no vale y se hace un abedul propio (B. pubescens) | sí: Corteza y porte: decide si entra |
| 52 | Megaplants: Rowan Tree | **vale** | Pocos, en setos y en lo alto; la especie sigue [SIN VERIFICAR] (carbón de Maloideae) | no |
| 53 | Clovers | **vale con cambios** | Solo salpicado en el pasto pisado y junto a las sendas, nunca en alfombra de césped | sí: Que sea Trifolium y no Oxalis |
| 54 | Granite Cliff | **vale con cambios** | Regla G del granito (§Iria 27-12). Solo enterrado y recortado como peña de pocos metros. No consta un escarpe de 16 m en Castrolandín (las pendientes fuertes son de ladera). Sin barrenos | sí: Color y barrenos |
**Respuestas a las preguntas de Xoán:**
- **Las hierbas (25, 26, 33, 34 y 53):**
  - *Holcus lanatus*, *Dactylis glomerata*, *Poa trivialis*, *Plantago lanceolata* y los *Trifolium* son plantas nativas de los prados atlánticos (conocimiento botánico general [SIN VERIFICAR]: no lo he cotejado en una flora gallega).
  - El polen no separa los géneros de gramíneas. Lo que sí está en el polen de Alto do Castro, bajo el parapeto de antes del 400 a. C., son las gramíneas y *Plantago* (Cobas y Parcero 2006: 81; `../historia/castros/alto-do-castro.md` §1) [CONSENSO]. El llantén (34) es justo la planta que delata el pasto, así que vale.
  - Lo único que vigilar es que no se vean como un prado sembrado de hoy: hierba desigual, comida y pisada, no un césped verde parejo.
- **La hojarasca (9).** Además del *Q. robur*, la biblia no documenta el rebollo (*Q. pyrenaica*) en Cuntis (`../historia/04-hierro-castreno/indumentaria-y-aspecto.md` §4.5). Una hoja muy honda y peluda tampoco vale.
- **La tierra de labor (8).** El arado del año 1 es todo de madera (biblia §3.4). Solo araña la tierra y no la voltea, así que el surco recto en lomos de un arado de vertedera es un anacronismo. El terrón irregular, sí.
- **La paja y el heno (37 y 46).**
  - Paja, sí, pero desde la primera siega, en julio. Antes, lechos de helecho y brezo (ADR 0047, mi corrección).
  - El heno queda [SIN VERIFICAR] (`../historia/04-hierro-castreno/ganado-rebanos-y-manejo.md` §4). Entra como poca hierba seca suelta, porque el corte de hierba es una decisión de diseño del calendario. Nunca en pacas ni en pajar.
- **La lana y la piel (47 y 50).**
  - De la textura escaneada se aprovecha el relieve, no el color. Las ovejas del Hierro tienen fibra desigual con pelo y muchas son oscuras (biblia §2.1 y §2.5).
  - La piel con el pelo hacia fuera sí vale, por analogía con Huldremose (§2.1, [RECONSTRUCCIÓN]).
- **El serbal (52).** Vale, pero escaso y en lo alto o en los setos. La especie sigue [SIN VERIFICAR], porque el carbón de Castrolandín solo dice Maloideae.
- **Me queda pendiente:** `salud-medicina-y-curacion.md` llama *F. excelsior* al fresno del carbón de Castrolandín, y `data/suelo_vegetacion.json` lo llama *F. angustifolia*. El carbón no separa las dos especies; lo dejo como «*Fraxinus* sp.» en la próxima revisión de la biblia.
