# Licencias de terceros

Todo recurso o código ajeno que entra en el repositorio se anota aquí **antes** de integrarlo: qué es, de dónde viene, licencia, dónde está y para qué se usa. Solo se admiten licencias claras y compatibles (CC0, MIT, BSD, Apache 2.0, contenido de Fab con licencia válida para el proyecto, o material propio). Nada extraído de otros juegos.

## Código

| Componente | Versión | Licencia | Origen | Ubicación | Uso |
|---|---|---|---|---|---|
| doctest | 2.4.11 | MIT | https://github.com/doctest/doctest | `third_party/doctest/` (incluye `LICENSE.txt`) | Pruebas automáticas del núcleo |
| three.js | 0.160.0 | MIT | https://www.npmjs.com/package/three | No se incluye en el repositorio; se descarga con npm al generar la maqueta (`tools/maqueta/README.md`) | Maqueta visual previa a Unreal (solo capturas) |
| Blender como módulo de Python (`bpy`) | 5.3.1 | GPL 2.0 o posterior (el programa); las imágenes que genera son nuestras y no quedan sujetas a la GPL | https://pypi.org/project/bpy/ | No se incluye en el repositorio; se instala con pip en un entorno aparte (`tools/render/README.md`) | Renders fuera de Unreal: herramienta, no forma parte del juego |
| Pillow | la instalada en el sistema (13.0) | MIT-CMU (HPND) | https://python-pillow.org | No se incluye en el repositorio | Crónica en vídeo y hoja de comparación (`tools/render/cronica.py`, `comparar.py`): herramienta |
| FFmpeg con libx264 | la del sistema | LGPL 2.1+ / GPL 2+ (con x264); los vídeos que genera son nuestros | https://ffmpeg.org | Se llama como programa externo; no se incluye ni se enlaza | Codifica la crónica en MP4: herramienta |

## Algoritmos implementados por el estudio a partir de referencias públicas

| Algoritmo | Referencia | Estado legal | Ubicación |
|---|---|---|---|
| xoshiro256** 1.0 | D. Blackman y S. Vigna (2018), https://prng.di.unimi.it/ | Algoritmo de dominio público; implementación propia | `sim/src/random.cpp` |
| SplitMix64 | G. Steele, D. Lea y C. Flood (2014) | Algoritmo publicado; implementación propia | `sim/src/random.cpp` |

## Datos geográficos

**En uso desde el 2026-12-14 (solo para renders; no se guardan en el repositorio, se descargan con `tools/render/bajar_datos.py`):**

| Conjunto | Servicio | Licencia | Uso | Atribución |
|---|---|---|---|---|
| IGN **MDT05** (malla de 5 m, alturas en metros enteros en este servicio) y **MDT25** | WCS de elevaciones del IGN (`servicios.idee.es/wcs-inspire/mdt`) | CC BY 4.0 (productos del IGN/CNIG) | Relieve de los renders de Castrolandín y su entorno | «MDT05 y MDT25 © Instituto Geográfico Nacional, CC BY 4.0» |
| **PNOA** máxima actualidad (ortofoto) | WMS del IGN (`www.ign.es/wms-inspire/pnoa-ma`) | CC BY 4.0 | Digitalizar la planta de las estructuras excavadas y comprobar la fidelidad; no se usa como textura | «PNOA cedido por © Instituto Geográfico Nacional, CC BY 4.0» |

Candidatos investigados el 2026-12-08, a confirmar leyendo la licencia completa antes de descargar:

| Conjunto | Qué aporta | Licencia (según metadatos) | Notas |
|---|---|---|---|
| IGN/CNIG **MDT05** (PNOA-LiDAR, malla 5 m) | Relieve terrestre de toda Galicia | CC BY 4.0 (geoportal INSPIRE: https://inspire-geoportal.ec.europa.eu/srv/api/records/spaignMDT05) | ETRS89 UTM huso 30 extendido; descarga gratuita en el Centro de Descargas del CNIG. Candidato principal. |
| IGN/CNIG **MDT02** (2.ª cobertura LiDAR, 2 m) | Relieve de alta resolución para zonas jugables | Sin confirmar | Verificar en el Centro de Descargas del CNIG. |
| **Copernicus DEM GLO-30** | Relieve global 30 m (respaldo) | Licencia propia de Copernicus/WorldDEM-30, gratuita con atribución; **no es CC BY** (texto «COP-DEM-GLO-30-F», mismo PDF que el GLO-90, págs. 22–24, leído en el PC el 19-12-2026: mismos derechos y obligaciones que el GLO-90, abajo) | Modificado: «produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved». Info: https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM |
| **EMODnet Bathymetry DTM** | Fondo marino de la plataforma: necesario para reconstruir la costa de épocas con el mar más bajo | CC BY 4.0 (https://emodnet.ec.europa.eu/en/terms-use-emodnet-online-services-data-and-data-products) | Atribución obligatoria; "no usar para navegación". |
| Hidrografía (IGN, EU-Hydro u otros) | Ríos y cuencas | Pendiente de investigar | |
| **Terrain Tiles** de AWS Open Data (formato Terrarium, zoom 15) | Relieve aproximado (≈ 30 m) para la maqueta de `docs/capturas/maqueta/` | Mezcla de fuentes abiertas con atribución (SRTM, EU-DEM © Copernicus y otras, según la documentación del conjunto: https://github.com/tilezen/joerd/blob/master/docs/attribution.md) | Solo para la maqueta; el juego usará el MDT05/MDT02 del IGN. Si alguna captura se publica, citar las fuentes de esa página. |

## Recursos gráficos y sonoros

### Unreal Engine, MetaHuman, Fab y Megascans (leídas en el PC el 19-12-2026, `tareas-pc.md` §7.1; ADR 0078)

Textos oficiales leídos enteros; las copias de trabajo están en el PC (`build/pc-web/dl/`, fuera del repositorio). Ningún recurso de Fab, Megascans ni MetaHuman está todavía en el proyecto.

| Qué | Texto que manda | Lo que importa para Lethes |
|---|---|---|
| **Unreal Engine** | EULA de Unreal, **actualización 23, 10-12-2026** (unrealengine.com/eula/unrealengine; registro de cambios en /eula-change-log/unreal). Cada versión del motor se rige por el EULA con el que salió y, si un proyecto mezcla versiones, por el de la más nueva (§8 a): el proyecto usa la **5.9** (`game/Lethes.uproject`) | Gratis para uso no comercial. Para vender el juego: **5 % de regalías** sobre los ingresos brutos de cada producto, con los **primeros 1 000 000 $ exentos** y los trimestres de menos de 10 000 $ exentos (§21–22); lo vendido en la Epic Games Store no paga regalías (§22 b iii). Hay que enviar el **Release Form** antes de publicar algo que genere ingresos (§20). **Asientos (Seats):** no hacen falta mientras el grupo ingrese menos de **10 M$** al año (§19 b; antes 1 M$). Créditos obligatorios si el juego tiene créditos (§9 a): «[Producto] uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.» y «Unreal® Engine, Copyright 1998 – [año], Epic Games, Inc. All rights reserved.» Se puede usar a través de agentes de IA, con el usuario como responsable (§8 e). |
| **MetaHuman** | Página oficial de licencias (metahuman.com/license, leída el 19-12-2026) y el EULA de Unreal | Desde la **5.6** va incluido en la licencia de Unreal: gratis por debajo de 1 M$ de ingresos y, por encima, las condiciones normales de Unreal. Personajes y animaciones son «productos lineales» (antes «Non-Engine Products») y se pueden usar en cualquier motor; en Unreal siguen las regalías normales del juego. La página aún dice que no se pueden usar para entrenar IA, pero el registro de cambios del EULA dice que esa restricción **se quitó en la actualización 22 (30-10-2026)**: manda el EULA. |
| **Fab, licencia estándar** | Fab EULA, **última actualización 1-10-2024** (fab.com/eula) | Uso comercial y modificación, **sin atribución obligatoria**. Se puede distribuir el juego con los recursos dentro, solo en código objeto y sin que el jugador pueda extraerlos (§4 c). **No se pueden repartir sueltos** salvo a colaboradores, en un repositorio **privado** (§5 a): por eso nada de Fab, Megascans ni MetaHuman se sube al GitHub público (ADR 0078). Prohibido mezclarlos con licencias GPL, LGPL (salvo enlace dinámico) o CC BY-SA (§6 a) y meterlos en herramientas de edición de mapas que dejen exportarlos (§6 b iii). Niveles: «Personal» solo si el grupo ingresa **menos de 100 000 $** al año en contenido digital; «Professional», por encima; los dos dan los mismos derechos (§2 a). Los recursos ya adquiridos siguen con la licencia del día en que se cogieron (§7 a): hay que **apuntar la fecha** de cada uno. Los marcados *NoAI* no pueden alimentar IA generativa (§16 l). Algunos recursos de Fab van con **CC BY 4.0** en lugar de la licencia estándar: esos sí exigen atribución. |
| **Megascans (Quixel)** | Las fichas de Fab, con la licencia estándar | El 19-12-2026, **las 169 fichas de «Quixel Megascans» y «Quixel Megaplants» que salieron en el inventario cuestan 0 $ en Personal y en Professional** (API de búsqueda de Fab). No se ha encontrado el anuncio oficial de que vuelvan a ser gratis; como la licencia es la del día de la adquisición, conviene **añadirlos a la biblioteca de la cuenta mientras estén a 0 $**. Megaplants (plantas con Nanite) indican UE 5.7–5.8; hay que probar que abren en la 5.9. |

#### Fichas de Fab en la biblioteca del director (decisión 0095)

Xoán eligió el 27-12-2026 **54 fichas de Quixel** (44 de Megascans y 10 de Megaplants). Su porqué está en `docs/arte/fab-fichas.md` y sus datos, en `game/Fuentes/Fab/fichas.json`. Ese día las 54 costaban **0 $** en Personal y en Professional, con la **licencia estándar** (sin CC BY, así que sin atribución), y ninguna estaba marcada *NoAI* ni como generada por IA. Lo leímos en la API pública de búsqueda de Fab.

**El director añadió las 54 a su biblioteca de Fab el 27-12-2026** (lo dijo en el chat: «ya está todo guardado en la biblioteca»). Manda la licencia de ese día (Fab EULA §7 a): la estándar, sin atribución. La sesión del portátil rellena la versión bajada y la carpeta (fuera de git, `game/.gitignore`) cuando las baje (`tareas-pc.md` §10.2–§10.3), y vuelve a sacar esta tabla con `python3 tools/render/fab_fichas.py --licencias`.

| N.º | Ficha (id de Fab) | Añadida a la biblioteca | Versión bajada | Carpeta del proyecto (fuera de git) |
|---|---|---|---|---|
| 1 | Uncut Grass (`69f0e5f2-0fce-43f5-b737-b3d18de2eb62`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Uncut_Grass_oilpt20 |
| 2 | Wild Grass (`459a98c9-6424-4a96-a625-1d915f153c8b`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Wild_Grass_sfknaeoa |
| 3 | Trampled Forest Path (`d3634d90-b9b4-419e-acfc-7739cc5257e8`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Trampled_Forest_Path_ub4jdihkw |
| 4 | Dry Grassy Ground (`f62291d8-8ed3-4170-9fab-4e8184de28be`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Dry_Grassy_Ground_vbmkdje |
| 5 | Muddy Ground (`a64ab663-9c55-44ef-aa07-5dbc6ef27d25`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Muddy_Ground_tkkncg0o |
| 6 | Moist Chunky Mud (`80b01ee6-81a3-48c8-92eb-979f9aebcdb8`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Moist_Chunky_Mud_sb0oaalp |
| 7 | Rock Granite With Lichen (`6286942b-20ed-4bc7-af59-17d93d5e3838`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Rock_Granite_With_Lichen_tcupeg3s |
| 8 | Ploughed Soil (`21e083bc-f3df-4ad5-bc30-d36bbf65410d`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Ploughed_Soil_tijicf3aw |
| 9 | Oak Forest Floor (`39780389-fc04-46fe-8d92-1ed2d5c5475a`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Oak_Forest_Floor_vbflajkew |
| 10 | Forest Path (`b7a8a798-5bf2-4039-a09d-a06f47521c27`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Forest_Path_vl4lccvn |
| 11 | Burnt Forest Floor (`85b73693-1b7c-4a73-8c8c-ba1954918ac6`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/Surfaces/Burnt_Forest_Floor_tijmbfkxa |
| 12 | Granite Rock (`d1777536-668e-47c7-8506-e600d0900eed`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/3D/Granite_Rock_pkeeM |
| 13 | Granite Rock (`da896be1-9e7e-4b21-b90a-a5b4c492df9a`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/3D/Granite_Rock_pdcgj |
| 14 | Granite Rock (`3e441085-0d1d-4476-93bc-e68d184026f2`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/3D/Granite_Rock_ohhaY |
| 15 | Rock Granite (`481b2d60-e602-40b7-82b6-51eeb938ad34`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/3D/Rock_Granite_pkjsG |
| 16 | Granite Rocky Ground (`146ee9db-634a-41b9-8bef-592843dabc3c`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/3D/Granite_Rocky_Ground_rjAsO |
| 17 | Small Granite Rock (`e647e9d7-ac66-46d9-8656-5034d0918030`) | 2026-12-27 | Medium 2K (gltf), UE_5.9 | Content/Fab/Megascans/3D/Small_Granite_Rock_wjwvac3 |
| 18 | Megaplants: English Oak (`83642c38-7661-4df1-8629-0422e1898d26`) | 2026-12-27 | UE_5.8 (paquete, sin selector de calidad) | Content/Megaplant_Library/Tree_English_Oak |
| 19 | European Black Alder (`9de7ce19-5813-42d2-a5f0-5e6447006f72`) | 2026-12-27 | UE_5.6 (paquete MS_Alder_UE51_V3, sin selector de calidad) | Content/BlackAlder |
| 20 | Common Hazel (`81bc7ba6-4686-4f94-9d2b-83eb1fdc4079`) | 2026-12-27 | UE_5.6 (paquete MS_Hazel_UE51, sin selector de calidad) | Content/CommonHazel |
| 21 | Megaplants: Common Heather (`5d88b60a-524c-4774-a9d7-7e1cd4510be6`) | 2026-12-27 | — | — |
| 22 | Megaplants: Bracken Fern (`4d60e635-7a49-4f19-818c-d018046be39f`) | 2026-12-27 | — | — |
| 23 | Bracken Fern (`b4bf4ef7-f341-48ee-b851-c3297909485d`) | 2026-12-27 | — | — |
| 24 | Blackberry (`5839c15b-97f3-452f-9ddd-3318ea2d44b4`) | 2026-12-27 | — | — |
| 25 | Velvet Grass (`19845a7b-bc09-4a34-8837-666f4d5f3e15`) | 2026-12-27 | — | — |
| 26 | Cock's-foot Grass (`237bfa58-1039-4835-8970-be9505d47e07`) | 2026-12-27 | — | — |
| 27 | Megaplants: Black Alder (`9257b627-e37a-4112-82c7-4a99c1a8aec6`) | 2026-12-27 | — | — |
| 28 | Megaplants: Common Hazel (`27ded0d2-8bb2-4e44-a795-3a35725af218`) | 2026-12-27 | — | — |
| 29 | Megaplants: Elder (`fe7a58b3-19fe-4249-b496-2214b32650b3`) | 2026-12-27 | — | — |
| 30 | Elderberry (`d72dd7bb-d514-4a14-8b4b-3333c99057fb`) | 2026-12-27 | — | — |
| 31 | Megaplants: European Ash (`fe1cd5bd-2777-40f5-95ae-04d46eabb10e`) | 2026-12-27 | — | — |
| 32 | Megaplants: Goat Willow (`7186b73d-7bca-4095-b195-15f050262c64`) | 2026-12-27 | — | — |
| 33 | Rough Meadow Grass (`82b4a272-5e9a-4113-a393-e513772da73f`) | 2026-12-27 | — | — |
| 34 | Ribwort Plantain (`86df4da9-aaed-4518-8d7e-4b933fc507c6`) | 2026-12-27 | — | — |
| 35 | Lady Fern (`3eead001-af7f-4b65-afcc-89c368f089bc`) | 2026-12-27 | — | — |
| 36 | Granite Rock Face (`6896fe23-db5a-427b-acd1-c826b38d43d3`) | 2026-12-27 | — | — |
| 37 | Straw and Mud Surface (`35cf334b-d08f-4694-be76-1c5a54189e1b`) | 2026-12-27 | — | — |
| 38 | Mud Ground (`2926f16d-4caf-48df-ba07-3f3be6cad0ed`) | 2026-12-27 | — | — |
| 39 | Powdered Ash (`2d705483-52d7-4510-a181-18a0d6865ee9`) | 2026-12-27 | — | — |
| 40 | Charcoal Pile (`13b5f1e8-2292-47e5-80cf-8f5f8caf6e71`) | 2026-12-27 | — | — |
| 41 | Burnt Tree Stump (`e3c2a107-becf-44f6-b5d9-cb47e1567b1f`) | 2026-12-27 | — | — |
| 42 | Broken Stump (`767f5e4d-21ca-4971-8554-aab5ebd532f1`) | 2026-12-27 | — | — |
| 43 | Fallen Log (`8c058dd2-d70a-4f3d-b797-bf4e80730ad5`) | 2026-12-27 | — | — |
| 44 | Dead Oak Branch (`a95982ec-8d1b-4ac0-9d5a-0793e81ec1ea`) | 2026-12-27 | — | — |
| 45 | Oak Bark (`68025ac3-ac2f-4166-b045-2e9e18a64038`) | 2026-12-27 | — | — |
| 46 | Hay (`fdaa18a8-fa21-4e07-87c3-aa282b4162c6`) | 2026-12-27 | — | — |
| 47 | Tileable Sheep Fur (`178c554f-4770-4ed1-b44c-efd551a218ff`) | 2026-12-27 | — | — |
| 48 | Cow Fur Tileable (`5b2dcde1-780b-420c-b470-f753e20eb6bd`) | 2026-12-27 | — | — |
| 49 | Goat Fur Tileable (`10833942-69c4-4842-a8ed-06068a377bb9`) | 2026-12-27 | — | — |
| 50 | Sheep Skin (`3c13eb3b-fba4-411d-895f-26a9e10c6385`) | 2026-12-27 | — | — |
| 51 | Megaplants: Silver Birch (`94262633-61ed-4f4b-993e-dbc24af3e6ba`) | 2026-12-27 | — | — |
| 52 | Megaplants: Rowan Tree (`aa1a2a69-9440-4c95-a143-706d247bc717`) | 2026-12-27 | — | — |
| 53 | Clovers (`e7671b8f-a4a4-44df-a84e-d8d453e22689`) | 2026-12-27 | — | — |
| 54 | Granite Cliff (`9253e224-5522-4052-82e2-2447e62ff80f`) | 2026-12-27 | — | — |

### Audio (muestras `docs/audio/castrolandin-otono-llovizna.ogg`, `castrolandin-invierno-temporal.ogg` y `castrolandin-verano-siega.ogg`, 2026-12-16)

Licencia leída en la página de cada sonido el 2026-12-16. Lista completa de candidatos y descartes en `docs/audio/fuentes.md`. **Música (gaita e instrumentos gallegos, 0032 §2):** ninguna grabación en uso ni bajada; la búsqueda y los dos candidatos CC0 para prototipo están en `docs/audio/fuentes.md` §5. Hoy solo se usan las vistas previas públicas (128 kb/s), no se guardan los originales en el repositorio.

| Sonido (Freesound) | Autor | Licencia | Uso | Atribución |
|---|---|---|---|---|
| [28136](https://freesound.org/people/HerbertBoland/sounds/28136/) «Regen_inhet_Bos_kort.wav» | HerbertBoland | **CC BY 4.0** | Llovizna en el bosque | «Regen_inhet_Bos_kort.wav» de HerbertBoland, CC BY 4.0; recortado y mezclado |
| [734533](https://freesound.org/people/Sacha.Julien/sounds/734533/) «Wren song close» | Sacha.Julien | CC0 1.0 | Chochín (otoño; sustituye a 521360, retirado: grabado en Escocia sin lista de especies) | — |
| [446019](https://freesound.org/people/BurghRecords/sounds/446019/) | BurghRecords | CC0 1.0 | Río | — |
| [26220](https://freesound.org/people/Walter_Odington/sounds/26220/) | Walter_Odington | CC0 1.0 | Chubasco | — |
| [778374](https://freesound.org/people/BlondPanda/sounds/778374/) | BlondPanda | CC0 1.0 | Truenos | — |
| [276294](https://freesound.org/people/Sandermotions/sounds/276294/) | Sandermotions | CC0 1.0 | Viento en hojas | — |
| [414767](https://freesound.org/people/samarobryn/sounds/414767/) | samarobryn | CC0 1.0 | Fuego del hogar | — |
| [179365](https://freesound.org/people/lolamadeus/sounds/179365/) | lolamadeus | CC0 1.0 | Golpes de piedra | — |
| [567249](https://freesound.org/people/iwanPlays/sounds/567249/), [567251](https://freesound.org/people/iwanPlays/sounds/567251/) | iwanPlays | CC0 1.0 | Piedras que caen y ruedan | — |
| [753925](https://freesound.org/people/xkeril/sounds/753925/) | xkeril | CC0 1.0 | Hacha | — |
| [535629](https://freesound.org/people/leo153/sounds/535629/) | leo153 | CC0 1.0 | Mazo de madera | — |
| [465699](https://freesound.org/people/Breviceps/sounds/465699/) | Breviceps | CC0 1.0 | Murmullo (filtrado, sin palabras) | — |
| [371377](https://freesound.org/people/goldkelchen/sounds/371377/) | goldkelchen | CC0 1.0 | Niños | — |
| [342838](https://freesound.org/people/tuhinpaul/sounds/342838/) | tuhinpaul | CC0 1.0 | Risas | — |
| [163727](https://freesound.org/people/felix.blume/sounds/163727/) | felix.blume | CC0 1.0 | Vaca (procesada: +1,5 semitonos y menos graves, vaca pequeña del Hierro; otoño e invierno) | — |
| [210511](https://freesound.org/people/Yuval/sounds/210511/) | Yuval | CC0 1.0 | Ovejas | — |
| [581240](https://freesound.org/people/Kinoton/sounds/581240/) | Kinoton | CC0 1.0 | Cabra | — |
| [257858](https://freesound.org/people/tompallant/sounds/257858/) | tompallant | CC0 1.0 | Cerdo | — |
| [440865](https://freesound.org/people/v23/sounds/440865/) | v23 | CC0 1.0 | Perro lejano | — |
| [418425](https://freesound.org/people/naturenotesuk/sounds/418425/) | naturenotesuk | CC0 1.0 | Petirrojo | — |
| [56234](https://freesound.org/people/Q.K./sounds/56234/) | Q.K. | CC0 1.0 | Cornejas | — |
| [231317](https://freesound.org/people/jonccox/sounds/231317/) | jonccox | CC0 1.0 | Pasos en barro | — |
| [656680](https://freesound.org/people/Kinoton/sounds/656680/) «Heavy Wind, Through Grass & Bushes» | Kinoton | CC0 1.0 | Temporal (invierno) | — |
| [459983](https://freesound.org/people/florianreichelt/sounds/459983/) «Rain Water Dripping Softly» | florianreichelt | CC0 1.0 | Goteo del alero (invierno) | — |
| [688869](https://freesound.org/people/Elanor1995/sounds/688869/) «Tawny owl.wav» | Elanor1995 | CC0 1.0 | Cárabo (invierno) | — |
| [753896](https://freesound.org/people/Sacha.Julien/sounds/753896/) «Adult and young wolves howling far away» | Sacha.Julien | CC0 1.0 | Lobos lejanos (invierno) | — |
| [743360](https://freesound.org/people/qubodup/sounds/743360/) «Strong Double Cough» | qubodup | CC0 1.0 | Tos de un viejo dormido (invierno) | — |
| [81721](https://freesound.org/people/silencyo/sounds/81721/) «Silencyo_COUNTRY_DAY_Sickle_Wheat.aif» | silencyo | CC0 1.0 | Siega con hoz (verano; Gers, Francia) | — |
| [705228](https://freesound.org/people/hadescolossus/sounds/705228/) «to cut and drag the grass with a knife and sickle» | hadescolossus | CC0 1.0 | Cortes de hoz (verano) | — |
| [776155](https://freesound.org/people/soundandmelodies/sounds/776155/) «SFX-Dry Grass,Hay,Movement» | soundandmelodies | CC0 1.0 | Haces de paja que se recogen y atan (verano) | — |
| [38976](https://freesound.org/people/Uganda/sounds/38976/) «WIND, Wind through Wheatfield.wav» | Uganda | CC0 1.0 | Viento en el cereal (verano) | — |
| [407172](https://freesound.org/people/Spyboticer/sounds/407172/) «Bees.WAV» | Spyboticer | CC0 1.0 | Abejas (verano) | — |
| [387426](https://freesound.org/people/Kinoton/sounds/387426/) «Single Skylark» | Kinoton | CC0 1.0 | Alondra (verano) | — |
| [640200](https://freesound.org/people/bruno.auzet/sounds/640200/) «swallows in a barn» | bruno.auzet | CC0 1.0 | Golondrinas (verano) | — |
| [404663](https://freesound.org/people/straget/sounds/404663/) «House sparrow.wav» | straget | CC0 1.0 | Gorriones (verano) | — |
| [607224](https://freesound.org/people/D4XX/sounds/607224/) «Wood Pigeon Call» | D4XX | CC0 1.0 | Paloma torcaz (verano) | — |

El molino de vaivén, los golpes de cantería y las reverberaciones son **síntesis propia** (`docs/audio/mezcla_muestra.py`). En la de invierno también lo son los crujidos de la madera del tejado, la puerta, los golpes del viento contra la casa y el filtro del muro (`docs/audio/mezcla_invierno.py`). En invierno se reutilizan 26220, 778374, 414767, 567249, 440865 y 163727 de la tabla. En la de verano son síntesis propia los grillos de campo y el maullido del busardo ratonero (`docs/audio/mezcla_verano.py`), y se reutilizan 276294, 446019, 465699, 342838, 56234, 163727, 210511 y 440865.

**Sonidos de la interfaz y cuerno de la asamblea** (`docs/audio/interfaz/*.ogg`, regrabados el 2026-12-16 por la decisión 0040 §5): **grabaciones CC0 de Freesound** (licencia leída en la página de cada una ese día; proceso en `docs/audio/interfaz_grabada.py`; detalle en `docs/audio/fuentes.md` §6). La primera versión, de síntesis propia, queda archivada en `docs/audio/archivo-sintesis/` como marcador. La muestra `docs/audio/menus-recorrido-interfaz.ogg` usa de fondo `castrolandin-otono-llovizna.ogg`, así que hereda sus licencias y la atribución CC BY 4.0 de Freesound 28136 (HerbertBoland), que se mantiene.

| Sonido (Freesound) | Autor | Licencia | Uso | Atribución |
|---|---|---|---|---|
| [835316](https://freesound.org/people/Fenodyrie/sounds/835316/) «Big Horn» | Fenodyrie | CC0 1.0 | Cuerno de vacuno: aviso de asamblea y cuerno lejano de la muestra de cámara | — |
| [788998](https://freesound.org/people/Sadiquecat/sounds/788998/) «Gewa Claves - Multi-take XY» | Sadiquecat | CC0 1.0 | Madera contra madera (elegir) | — |
| [188208](https://freesound.org/people/Yuval/sounds/188208/) «fabric movement wool» | Yuval | CC0 1.0 | Paño de lana (abrir, guardar) y ropa en primera persona | — |
| [700537](https://freesound.org/people/NistuGgner/sounds/700537/) «stone_slab3.wav» | NistuGgner | CC0 1.0 | Piedra sobre losa (confirmar) | — |
| [399540](https://freesound.org/people/Vendarro/sounds/399540/) «Leather» | Vendarro | CC0 1.0 | Roce de cuero (rueda del modo persona) | — |
| [676420](https://freesound.org/people/arduenn/sounds/676420/) «Little Wooden Box Opening And Closing» | arduenn | CC0 1.0 | Tapa de caja de madera (guardar) | — |
| [512741](https://freesound.org/people/exe2be/sounds/512741/) «Man breathing regularly then faster» | exe2be | CC0 1.0 | Respiración en primera persona (muestra de cámara) | — |


**Muestra de la etapa 4 de C1: noche en «Atentos», robo y alba** (`docs/audio/castrolandin-atentos-robo-alba.ogg`, 2026-12-18; `docs/audio/mezcla_atentos.py`; `sonido.md` §15): solo grabaciones CC0, sin síntesis. Reutiliza 276294, 446019, 414767, 688869, 177253, 163727, 231317, 440865, 465699, 346853, 418425 y 835316 (ya arriba). Nuevas, con la licencia leída en su página el 2026-12-18:

| Sonido (Freesound) | Autor | Licencia | Uso | Atribución |
|---|---|---|---|---|
| [438152](https://freesound.org/people/craigsmith/sounds/438152/) «G17-06-Cattle Roundup.wav» | craigsmith | CC0 1.0 | Pezuñas de vacuno (solo 47–56 s, filtrado) | — |
| [770097](https://freesound.org/people/Vrymaa/sounds/770097/) «Footsteps Mud - Walk & run» | Vrymaa | CC0 1.0 | Carreras en barro (vigía, partida) | — |

**Muestra de M1: el monte y la quema** (`docs/audio/castrolandin-monte-quema.ogg`, 2026-12-18; `docs/audio/mezcla_quema.py`; `sonido.md` §16): solo grabaciones CC0, sin síntesis. Reutiliza 276294, 446019, 56234, 465699, 231317 y 770097 (ya arriba). Nuevas, con la licencia leída en su página el 2026-12-18:

| Sonido (Freesound) | Autor | Licencia | Uso | Atribución |
|---|---|---|---|---|
| [755366](https://freesound.org/people/goochiano/sounds/755366/) «Wild fire. Large» | goochiano | CC0 1.0 | Crepitar del fuego de matorral (marcador: es pino) | — |
| [564621](https://freesound.org/people/Nox_Sound/sounds/564621/) «Ambiance_Fire_Bushes_Loop_Stereo.wav» | Nox_Sound | CC0 1.0 | Rumor grave del frente del fuego | — |
| [705228](https://freesound.org/people/hadescolossus/sounds/705228/) «to cut and drag the grass with a knife and sickle.aif» | hadescolossus | CC0 1.0 | Hoz de la roza (marcador: es hierba) | — |
| [254866](https://freesound.org/people/blukotek/sounds/254866/) «swish twig.wav» | blukotek | CC0 1.0 | Rama contra la llama (marcador) | — |
| [850408](https://freesound.org/people/bruno.auzet/sounds/850408/) «stonechat» | bruno.auzet | CC0 1.0 | Tarabilla | — |
| [432170](https://freesound.org/people/rykenn/sounds/432170/) «Various short puffs or blows of air from male mouth» | rykenn | CC0 1.0 | Soplido sobre la brasa al prender (marcador: soplar polvo de una lente) (v2, 18-12) | — |
| [483309](https://freesound.org/people/craigsmith/sounds/483309/) «R09-65-Kindling Fire.wav» | craigsmith | CC0 1.0 | Primer crepitar del brezo que prende (marcador: astillas) (v2, 18-12) | — |
| [770112](https://freesound.org/people/Vrymaa/sounds/770112/) «Plants or ferns - Manipulation & Hit» | Vrymaa | CC0 1.0 | Roce del haz de brezo o paja al prender (v2, 18-12) | — |
| [384362](https://freesound.org/people/Ali_6868/sounds/384362/) «Digging a Hole and Shovelling Soil/Dirt 2» | Ali_6868 | CC0 1.0 | Tierra echada sobre las brasas (solo las caídas de tierra, sin la pala) (v2, 18-12) | — |
| [846861](https://freesound.org/people/chathu1982/sounds/846861/) «Hay roof burning» | chathu1982 | CC0 1.0 | Paja de la cubierta que arde (sin el retumbo grave de la grabación) (v2, 18-12) | — |
| [319208](https://freesound.org/people/worthahep88/sounds/319208/) «Hitting Tall Grass.wav» | worthahep88 | CC0 1.0 | Golpes de palo en la paja de la cubierta vecina (marcador: hierba alta seca) (v2, 18-12) | — |
| [763461](https://freesound.org/people/FOSSarts/sounds/763461/) «pouring water on grass - 1» | FOSSarts | CC0 1.0 | Vasija de agua vaciada sobre una cubierta (marcador: césped) (v2, 18-12) | — |
| [454062](https://freesound.org/people/kyles/sounds/454062/) «kids young teenagers playing outside shouting echo soccer4 distant.flac» | kyles | CC0 1.0 | Voces de aviso lejanas, filtradas a menos de 1 kHz y ralentizadas (sin palabras inteligibles) (v2, 18-12) | — |

**Muestra de niveles de detalle según la cámara** (`docs/audio/castrolandin-camara-niveles.ogg`, 2026-12-16; `docs/audio/camara_lod.py`): solo grabaciones, sin síntesis. Usa 835316, 188208 y 512741 de la tabla anterior y reutiliza de la tabla de las muestras 446019, 276294, 440865, 753925, 56234, 465699, 179365, 535629, 371377, 210511, 163727, 414767, 418425 y 231317 (todas CC0). No lleva material CC BY.

**Lechos y sueltos de U1a para Unreal** (`docs/audio/u1a/*.ogg`, 2026-12-19; `docs/audio/mezcla_u1a.py` y `render_u1a.sh`; `sonido.md` §17): solo grabaciones, sin síntesis: de la tabla de arriba (licencias leídas el 16-12 y el 18-12) y, desde la revisión de Iria (`sonido.md` §17.6–§17.7), la lluvia 651189 (licencia leída en su página el 19-12). Vistas previas de 128 kb/s; los originales, con la cuenta del director (`tareas-pc.md` §6). En Unreal se importan a `/Game/Sonido/U1a` en el PC (no se suben).

| Archivo | Fuentes | Licencia |
|---|---|---|
| `lecho_calma.ogg` | 276294 (Sandermotions), 446019 (BurghRecords) | CC0 |
| `lecho_viento.ogg` | 656680 (Kinoton), 276294, 446019 | CC0 |
| `lecho_orballo.ogg` | **28136 (HerbertBoland)**, 459983 (florianreichelt), 446019, 276294 | **CC BY 4.0** (28136) y CC0 |
| `lecho_lluvia.ogg` | [651189](https://freesound.org/people/Borgory/sounds/651189/) «Heavy Rain Regen Starkregen Raining Atmosphere Ambient Forest Wald» (Borgory; bosque junto a la Kaiserturm, Harz, Alemania), 446019 | CC0 1.0 |
| `trueno_1.ogg`, `trueno_2.ogg`, `trueno_3.ogg` | 778374 (BlondPanda) | CC0 |
| `petirrojo_1.ogg`, `petirrojo_2.ogg`, `petirrojo_3.ogg` | 418425 (naturenotesuk) | CC0 |
| `carabo_1.ogg`, `carabo_2.ogg` | 688869 (Elanor1995) | CC0 |

Retirados de U1a y archivados en `docs/audio/u1a-retirados/` (no se importan en Unreal): `lecho_lluvia_26220.ogg` (26220, Walter_Odington, CC0: grabada desde un tercer piso, con el goteo del canalón) y `corneja_1_56234.ogg`, `corneja_2_56234.ogg` (56234, Q.K., CC0: sin especie ni lugar en la ficha). Siguen siendo CC0; se retiran por la revisión histórica, no por la licencia.

**Muestras de U3b y U3c: colocar un sitio y el robo con pelea en el cercado** (`docs/audio/castrolandin-colocar-sitio.ogg` y `castrolandin-cercado-robo-pelea.ogg`, 2026-12-25; `docs/audio/mezcla_u3.py`; `sonido.md` §18): solo grabaciones CC0 y la interfaz propia de `docs/audio/interfaz/`, sin síntesis. Reutiliza 276294, 446019, 346853, 418425, 535629, 179365, 465699, 231317, 414767, 688869, 163727, 440865, 438152, 770097 y 319208 (ya arriba). Nuevas, con la licencia leída en su página el 2026-12-25 (enlace a `creativecommons.org/publicdomain/zero/1.0/`):

| Sonido (Freesound) | Autor | Licencia | Uso | Atribución |
|---|---|---|---|---|
| [369816](https://freesound.org/people/felix.blume/sounds/369816/) «Hammering a wood pole with a wooden log» | felix.blume | CC0 1.0 | Estaca clavada con un tronco (solo 0,25 s de seis golpes, con paso bajo de 1,2 kHz: entre golpes hay aves de Tierra del Fuego) | — |
| [664929](https://freesound.org/people/vestibule-door/sounds/664929/) «rope leathery creaking.wav» | vestibule-door | CC0 1.0 | El cordel que se tensa (y su «tic» en la interfaz) | — |
| [574444](https://freesound.org/people/thecrow_br/sounds/574444/) «Staff.mp3» | thecrow_br | CC0 1.0 | Madera contra madera en la pelea (palos) | — |
| [485279](https://freesound.org/people/Joao_Janz/sounds/485279/) «Wooden Stick Swing 1_4» | Joao_Janz | CC0 1.0 | Palo o tizón que corta el aire | — |
| [480805](https://freesound.org/people/craigsmith/sounds/480805/) «R15-73-Small Group of Men Shouting.wav» | craigsmith | CC0 1.0 | Gritos sin palabras (al revés, ×0,85, por debajo de 600 Hz y en llamadas cortas) | — |
| [321669](https://freesound.org/people/darranambler/sounds/321669/) «Heavy Breathing Man/Boy.WAV» | darranambler | CC0 1.0 | Respiración de esfuerzo tras la pelea y en el rastro | — |
| [852535](https://freesound.org/people/CAT-FOX_ALEX/sounds/852535/) «EarlyFiles-TSR-Yell-Female Yell 2-Single Yell-Oh» | CAT-FOX_ALEX | CC0 1.0 | Llamada de alarma de mujer sin palabras (marcador) | — |

**Muestra de la apertura de 60 s de la demo (mejora 8): la llegada desde Alto do Castro** (`docs/audio/castrolandin-apertura-llegada.ogg`, 2026-12-25; `docs/audio/mezcla_apertura.py`; `sonido.md` §19.3): solo grabaciones CC0 ya anotadas arriba y la interfaz propia (`ui_pano_abrir`), sin síntesis y **sin ninguna fuente nueva**. Usa 276294, 656680, 734533, 418425, 163727, 210511, 581240, 257858, 438152, 231317, 188208, 465699, 454062, 440865, 446019, 319208, 787860, 179365, 414767 y 688869 (CC0 1.0; licencias leídas en su página del 16-12 al 25-12, `docs/audio/fuentes.md`).

**Tema de la apertura (decisión 0089 §2)** (`docs/audio/tema-apertura-solo.ogg` y `docs/audio/castrolandin-apertura-con-tema.ogg`, 2026-12-26; `docs/audio/tema_apertura.py`; `sonido.md` §19.8): **síntesis propia** (caramillo de caña por guía de ondas, como la flauta de Cook/STK, escrito de cero en Python, y un tarareo de mujer con pulsos glotales y formantes); ninguna grabación nueva. La mezcla con el tema reutiliza `castrolandin-apertura-llegada.ogg` tal cual (sus fuentes CC0, en la entrada de arriba). Licencia del estudio, como el resto del material propio.

**Muestra de la primera persona de Una vida (U4a): de la croa a la cabaña y junto al fuego** (`docs/audio/castrolandin-primera-persona-cabana.ogg`, 2026-12-25; `docs/audio/mezcla_primera_persona.py`; `sonido.md` §20.9): solo grabaciones CC0 y `lecho_calma.ogg` (mezcla propia de CC0, arriba), sin síntesis. Reutiliza 188208, 399540, 512741, 787860, 465699, 163727, 210511, 418425 y 440865 (ya arriba). Nuevas, con la licencia leída en su página el 2026-12-25 (enlace a `creativecommons.org/publicdomain/zero/1.0/`):

| Sonido (Freesound) | Autor | Licencia | Uso | Atribución |
|---|---|---|---|---|
| [720441](https://freesound.org/people/bruno.auzet/sounds/720441/) «bare foot on a summer path» | bruno.auzet | CC0 1.0 | Pasos propios descalzos en tierra y hierba seca (fuera) y, filtrados y con sala, en el suelo de tierra de la cabaña | — |
| [734248](https://freesound.org/people/yfjesse/sounds/734248/) «(binaural) fire crackling» | yfjesse | CC0 1.0 | El hogar de cerca dentro de la cabaña (sin su retumbo bajo 150 Hz) | — |

**Atribución obligatoria de `lecho_orballo.ogg` (CC BY 4.0), en los créditos del juego y de la demo:** «Regen_inhet_Bos_kort.wav» de HerbertBoland, https://freesound.org/people/HerbertBoland/sounds/28136/, licencia https://creativecommons.org/licenses/by/4.0/. Recortado, filtrado, en bucle y mezclado.

### Retratos y figura de la maqueta v4 (`tools/render/humano.py`, `figura.py`, `retratos.py`, `tu_figura.py`; `docs/maquetas/menus/v4/`, 2026-12-16, decisión 0044)

| Recurso | Autor | Licencia | Ubicación | Uso |
|---|---|---|---|---|
| Malla base **hm08** (`base.obj`), esqueleto `default.mhskel`, pesos `default_weights.mhw` y blancos de forma `macrodetails` (mujer y hombre, niño, joven y viejo) y `universal-*-maxmuscle-minweight` | Proyecto MakeHuman (makehumancommunity/makehuman, carpeta `makehuman/data`) | **CC0 1.0** (`LICENSE.md` del repositorio: los recursos son CC0 y lo que se genera con ellos es libre) | No se incluyen en el repositorio: `humano.fetch()` los baja de raw.githubusercontent.com a una caché temporal (`MH_CACHE`, por defecto `/tmp/mh-cache`) | Cuerpo, cara y postura de los retratos de busto y de la figura de «Tú» |

Todo lo demás es **material propio**: las caras se deforman con reglas nuestras sobre la malla base; pelo, cejas, pestañas y barba son curvas generadas; ropa, faja, alfiler, hoz, bolsa, zurrón, odre y haz de brezo son geometría procedural; materiales y luces son de Blender. Los fondos y las miniaturas salen de nuestros renders de Castrolandín. Nada de MetaHuman ni de otros juegos.

### Fondos de otoño e invierno (`tools/render/estaciones.py`, `docs/maquetas/menus/estaciones/`, 2026-12-18)
Relieve del **MDT05 y MDT25 del IGN** (CC BY 4.0, ya en la tabla de arriba). Todo lo demás es **material propio**: la misma escena procedural de `ano1.py` e `inicio.py` (plantas, suelo, cielo, humo y gente) con colores de estación, monte quemado y tallos carbonizados generados en Blender. Sin texturas ni modelos de terceros.

### Relieve de Castrolandín para el Landscape de Unreal (`tools/unreal/heightmap_castrolandin.py`, `game/Content/Terreno/castrolandin_1009.png`, 2026-12-18)
Mapa de alturas de 16 bits sacado del **MDT05 del IGN** (CC BY 4.0, ya en la tabla de arriba), remuestreado y suavizado con un filtro propio (numpy). Atribución en los créditos del juego: «MDT05 © Instituto Geográfico Nacional, CC BY 4.0; modificado (remuestreado a 2 m y suavizado)». Los marcadores del script del editor son material propio.

### Relieve lejano de Unreal, la comarca hasta el horizonte (`tools/unreal/heightmap_lejano.py`, `relieve_lejano.py`, `game/Content/Terreno/comarca_{a,b,c}.png`, 2026-12-19)
Tres mapas de alturas de 16 bits sacados del **MDT25** (±21 km, cobertura `Elevacion4258_25`) y del **MDT200** (±65 km, `Elevacion4258_200`) del IGN, CC BY 4.0, ya en las tablas de arriba; remuestreados a 25, 100 y 400 m con un filtro propio (numpy). Donde la malla del IGN vale 0 sin ser mar abierto (Portugal, en la esquina sureste de la rejilla de 400 m, fuera de la vista del castro) se rellena con la media de la tierra de alrededor: [RECONSTRUCCIÓN], anotada en `comarca.json`. Atribución en los créditos del juego: «MDT25 y MDT200 © Instituto Geográfico Nacional, CC BY 4.0; modificados (remuestreados, curvatura terrestre)». La malla, sus anillos, la costura con el relieve fino y la vista previa (`tools/render/comarca_previa.py`, `docs/capturas/render/comarca-*.jpg`) son **material propio**.

### Árboles y suelo provisionales de Unreal (`tools/unreal/arboles_crear.py`, `terreno_nivel.py`, 2026-12-27)
Mallas, textura de hojas y ruido del suelo hechos por guion: material propio, sin terceros.

### Pelo y matas del suelo provisionales de Unreal (`tools/unreal/pelo_crear.py`, `suelo_crear.py`, 2026-12-27)

Material propio, hecho por guion y sin texturas de nadie. El pelo, la barba y la cinta (y una ropa de reserva, por si no están las prendas de `game/Fuentes/Ropa`) se cortan a la medida del maniquí de Epic (`SKM_Manny_Simple` y `SKM_Quinn_Simple`, licencia de Unreal, solo dentro del motor) y usan sus huesos; ni el maniquí ni las mallas resultantes se suben al repositorio.

### Mapa de la persona en Unreal (`tools/unreal/mapa_persona.py`, `game/Fuentes/Mapa/`, 2026-12-27)
Dibujo propio hecho por guion sobre el mapa de alturas del **MDT05 del IGN** y las capas del suelo de arriba (CC BY 4.0, la misma atribución). La piel, los árboles y los trazos son material propio.

### Relieve del año 1 de Castrolandín (`tools/unreal/relieve_ano1.py`, `game/Content/Terreno/castrolandin_1009_ano1.png` y `castrolandin_1009_huellas.png`, 2026-12-19)
Diferencia de 16 bits sobre el mapa de alturas del **MDT05 del IGN** de arriba (CC BY 4.0). Las líneas de carreteras y pistas salen de la **red de transporte del IGN** (WMS INSPIRE `servicios.idee.es/wms-inspire/transportes`, capa `TN.RoadTransportNetwork.RoadLink`) y los ríos, de las líneas azules del **mapa IGN Base** (WMS `www.ign.es/wms-inspire/ign-base`, capa `IGNBaseTodo-nofondo`), los dos productos del IGN con CC BY 4.0, rasterizados a la malla de 2 m (`castrolandin_1009_huellas.png`). El relleno del año 1 (y la zanja de `--zanja`, para el capítulo 4) son **material propio** (numpy). Atribución en los créditos del juego: «MDT05 y red de transporte © Instituto Geográfico Nacional, CC BY 4.0; modificados (relieve del 300 a. C. reconstruido)».

### Cabañas y piezas del año 1 para Unreal (`tools/render/cabanas_juego.py`, `game/Fuentes/Cabanas/*.fbx` y `manifiesto.json`; `tools/unreal/cabanas_importar.py`; 2026-12-20)
Mallas FBX (vivienda de 4 y 5 m en capas, abrigo, leñera, cercado, montones; tres LOD cada una) y las vistas de comprobación `docs/capturas/render/cabanas-juego.jpg` y `cabanas-juego-piezas.jpg`: **material propio**, generado por código con Blender (`bpy`, herramienta GPL que no se transmite a lo que genera) y numpy. Sin texturas ni recursos de terceros: los materiales son de color por canal, provisionales; los de biblioteca que los sustituyan en el PC se anotarán aquí con su licencia al bajarlos.

### Matas del monte de reserva para Unreal (`tools/render/matas_juego.py`, `game/Fuentes/Vegetacion/*.fbx`, `*_impostor*.png` y `manifiesto.json`; 2026-12-21)
Tojo, xesta y brezo en tres variantes (alta, pastada y quemada), con dos LOD de malla y un impostor de tarjetas cuyas texturas son renders propios de las mismas mallas; vista de comprobación `docs/capturas/render/matas-juego.jpg`. **Material propio**, generado por código con Blender (`bpy`) y numpy, sin recursos de terceros.

### Ganado para Unreal (`tools/render/animales_juego.py`, `animales_lamina.py`, `game/Fuentes/Animales/*.fbx` y `manifiesto.json`; 2026-12-21)
Vaca, oveja, carnero, cabra y cerdo con tres LOD, esqueleto de 25 huesos y seis animaciones por especie, y la lámina `docs/capturas/render/animales-juego.jpg`: **material propio**, generado por código con Blender (`bpy`) y numpy (formas de `creatures.py`, también propias). Sin texturas, capturas de movimiento ni recursos de terceros; la persona de escala de la lámina es la figura propia de `creatures.person`.

### Objetos de la vida diaria para Unreal (`tools/render/objetos_juego.py`, `game/Fuentes/Objetos/*.fbx` y `manifiesto.json`; 2026-12-21)
Molino, telar, cerámica, hoz, hacha, cestos y pieles con tres LOD, y la lámina `docs/capturas/render/objetos-juego.jpg`: **material propio**, generado por código con Blender (`bpy`) y numpy, sin recursos de terceros.

### Lo que se ve en la escena cuando pasa (`tools/render/escenas_juego.py`, `montones_juego.py` y `tools/unreal/gestos_crear.py`; `game/Fuentes/Objetos/SM_Haz_Lena_*`, `SM_Cesto_Espalda_Lleno_*`; lámina `docs/capturas/render/escenas-se-ve.png`; 2026-12-28)
Haz de leña y cesto de espalda lleno y tapado con tres LOD, la testa clara de la leñera (slot `testa`) y cinco gestos nuevos escritos como números (`hablar_manos`, `escuchar`, `encogido`, `manos_fuego`, `andar_palo`): **material propio**, generado por código con Blender (`bpy`), numpy y Pillow. Sin capturas de movimiento, animaciones, texturas ni recursos de terceros; las poses se resuelven sobre el esqueleto del maniquí de Epic en el editor, como los gestos de antes. Fuentes de la lámina: Inter y Caladea (del sistema, licencias libres; solo en la lámina).

### Huellas en el barro que borra la lluvia (`tools/render/huellas_juego.py`, `game/Fuentes/Huellas/*.png` y `manifiesto.json`; lámina `docs/capturas/render/huellas-barro.jpg`; 2026-12-24)
Calcas de pezuña de vaca, oveja, cabra y cerdo, de pie descalzo y de zapato bajo de cuero, en tres pasos de borrado, y una tira de rastro: **material propio**, generado por código con numpy y Pillow (formas, ruido y gotas procedurales). Sin fotos, escaneos, texturas ni recursos de terceros; las referencias de forma son conocimiento general de rastros de ganado y del pie, y los tamaños salen de la biblia. La tipografía de la lámina es DejaVu Sans (licencia libre de Bitstream Vera/DejaVu, del sistema; solo en la lámina, no en el juego).

### Solares, cabaña fantasma y capa de pintar (`tools/render/solares_juego.py`, `game/Fuentes/Solares/*.fbx`, `*.png` y `manifiesto.json`; lámina `docs/capturas/render/solares-juego.jpg`; 2026-12-24)
Estacas, cordel, surco y remates de la estaca central con tres LOD, la cáscara de la cabaña fantasma, el calco del surco, las texturas de la capa de pintar campos y pastos y la lámina: **material propio**, generado por código con Blender (`bpy`), numpy y Pillow, sin recursos de terceros. Los cuatro iconos de la ayuda (`ic_ayuda_llano`, `ic_ayuda_abrigo`, `ic_ayuda_agua`, `ic_ayuda_piedra`) son dibujo propio dentro del kit de la interfaz (`interfaz_kit.py`). Fuentes de la lámina: Marcellus SC y Alegreya Sans (OFL, ya anotadas con el kit).

### Herramientas de mano de la primera persona (`tools/render/herramientas_juego.py`, `game/Fuentes/Herramientas/*.fbx` y `manifiesto.json`; lámina `docs/capturas/herramientas-mano.jpg`; 2026-12-25)
Hoz, hacha, azada de madera, cántaro, cesto de mano, huso con fusayola, lanza, caetra, cuchillo y palo con tres LOD y sus sockets de agarre: **material propio**, generado por código con Blender (`bpy`) y numpy, sin texturas, escaneos ni recursos de terceros; las formas salen de la biblia histórica, no de otros juegos. La mano de la lámina es un maniquí propio de tubos (no va al juego). Tipografías de la lámina (solo ahí): Caladea (Apache 2.0) e Inter (SIL OFL 1.1), del sistema.

### Interiores de las cabañas de 4 y 5 m para la primera persona (`tools/render/interiores_juego.py`, `game/Fuentes/Interiores/*.fbx` y `manifiesto.json`; lámina `docs/capturas/interiores-cabana.jpg`; 2026-12-25)
Suelo, banco corrido, lechos, hogar de día y de noche, leña, colgadero, hollín bajo la cubierta, clavijas y puerta cerrada con tres LOD: **material propio**, generado por código con Blender (`bpy`) y numpy, sin texturas, escaneos ni recursos de terceros; las formas y el sitio de cada cosa salen de la biblia histórica, no de otros juegos. La lámina usa además las mallas propias de las cabañas y los objetos (ya anotadas). Tipografías de la lámina (solo ahí): Caladea (Apache 2.0) e Inter (SIL OFL 1.1), del sistema.

### Segunda tanda de piezas (`tools/render/herramientas_juego.py`, `interiores_juego.py` y `piezas_lamina.py`; jabalina, puñal de antenas y su vaina, vaina del cuchillo, cántaro pequeño, huso tumbado y lechos con gente dormida; lámina `docs/capturas/piezas-segunda-tanda.jpg`; 2026-12-26)
**Material propio**, generado por código con Blender (`bpy`) y numpy, sin texturas, escaneos ni recursos de terceros; la forma del puñal es una reconstrucción a partir de la descripción de la biblia (tipos Cariño y Vilalba), no copia de ninguna pieza dibujada ni de otros juegos. Tipografías de la lámina (solo ahí): Caladea (Apache 2.0) e Inter (SIL OFL 1.1), del sistema.

### Ropa provisional sobre el maniquí (`tools/render/ropa_maniqui.py`, `game/Fuentes/Ropa/*.fbx` y `manifiesto.json`, `tools/unreal/ropa_crear.py` y `ropa_ajuste.py`, `game/Source/Lethes/LethesPersonClothes.cpp`; render `docs/capturas/render/ropa-maniqui.jpg` y lámina `ropa-maniqui-lamina.jpg`; 2026-12-27)
Túnica corta y sayo, vestido y manto, y túnicas de niño y de niña, con su fíbula, cinturón y faja: **material propio**, generado por código con Blender (`bpy`) y numpy, sin texturas, escaneos ni recursos de terceros. La túnica y el vestido parten de las mallas auxiliares de MakeHuman (`helper-tights` y `helper-skirt` de la malla hm08, **CC0 1.0**, en la tabla de MakeHuman de arriba; no hace falta atribución), recortadas, ensanchadas y con pliegues; el sayo y el manto son mallas propias sobre el contorno del cuerpo; el color y los dibujos los pinta un material propio. Las formas salen de la biblia histórica (`indumentaria-y-aspecto.md` §2), no de otros juegos ni de la ropa de MetaHuman. En Unreal se pesan sobre el esqueleto del maniquí de Epic (contenido del motor, no se sube al repositorio); de él solo se guardan, si la sesión del PC lo sube, las posiciones de sus huesos (`esqueleto_pc.json`). Los cuerpos de los renders son el cuerpo de MakeHuman (CC0) con el pelo pintado; la cabaña y la leñera, las piezas propias del juego. Tipografía del pie (solo ahí): DejaVu Sans (licencia libre de Bitstream Vera), del sistema.

### Cubierta de brezo de las cabañas y montaje de Fab (`tools/render/cubierta_brezo.py`, `game/Fuentes/Texturas/T_Cubierta_Brezo_*.png`; `tools/unreal/fab_montar.py` y `game/Fuentes/Fab/montaje.json`; 2026-12-27)
La textura de la cubierta (color, normal y ORM, 1 × 1 m) es **material propio**, dibujada por código con numpy y Pillow (haces de ramitas procedurales), sin fotos ni escaneos: Fab no tiene cubierta de brezo. `montaje.json` y `fab_montar.py` solo dicen qué ficha de Fab va en cada sitio y la montan en el PC del director desde su biblioteca: **ningún recurso de Fab, Megascans ni Megaplants entra en el repositorio** (licencias en la tabla «Fichas de Fab en la biblioteca del director», arriba). Los materiales `M_Fab_*` que crea el guion en `/Game/Castro/Fab` (sin subir) son grafos propios que leen las texturas bajadas.

### Reparto de las 36 personas MetaHuman (`tools/render/reparto_personas.py`, `game/Fuentes/Personas/reparto.json`, `tools/unreal/metahuman_gente.py`; lámina `docs/capturas/render/reparto-36.jpg`; 2026-12-27)
Fichas y lámina de figuras planas: **material propio**, dibujado con Pillow; fuentes Marcellus SC y Alegreya Sans (OFL, ya anotadas con el kit). Las personas que crea el guion en el PC son de **MetaHuman** (licencia de MetaHuman de Epic, leída en el PC el 19-12, arriba) y se quedan en `/Game/MetaHumans/` sin subir; no usan ropa, peinados ni maquillaje de su biblioteca.

### Peinados, barbas y cintas propios del reparto (`tools/render/pelo_juego.py`, `game/Fuentes/Personas/Pelo/*.fbx`, `T_Pelo_*.png` y `manifiesto.json`; `tools/unreal/pelo_poner.py`; lámina `docs/capturas/render/peinados.jpg`; 2026-12-27)
Once peinados, cuatro barbas y tres cintas de lana en tarjetas de pelo, con sus tres LOD y su atlas de texturas (color, alfa, raíz y punta): **material propio**, generado por código con Blender (`bpy`), numpy y Pillow, sin fotos, escaneos ni recursos de terceros. Las trayectorias de los mechones salen de `figura.py` (propio, el de los retratos); la cabeza de referencia y las zonas del cuero cabelludo y de la barba, de la malla base hm08 de MakeHuman (**CC0 1.0**, en la tabla de MakeHuman de arriba; se baja a una caché y no va en el repositorio ni en los FBX, que solo llevan pelo). Ningún peinado, barba ni groom de MetaHuman ni de otros juegos (veto de Iria, `arte/demo-arte.md` §2.11, 7). Tipografía de la lámina: DejaVu Sans (licencia libre de Bitstream Vera), del sistema.

### Kit de la interfaz para Unreal (`tools/render/interfaz_kit.py`, `tools/render/interfaz_kit/`, `game/Fuentes/Interfaz/*.png`, `svg/` y `manifiesto.json`; `tools/unreal/interfaz_importar.py`; 2026-12-22)
Marcos, barra, botones, fichas, avisos, rueda, semáforo, iconos y cursor, y las láminas `docs/capturas/interfaz/kit-*.jpg`: **material propio**, SVG escritos por código y pasados a PNG con el Chromium de Playwright (herramienta, no se distribuye con lo que genera), Pillow y numpy. La barra de arriba es el dintel de granito de la maqueta (`motivos.py`, propio); los iconos salen de `maqueta_menus/iconos.svg` (propio) salvo leña, piedra y bellota, nuevos. Las fuentes que usa la interfaz son las de la maqueta, ya anotadas abajo (Marcellus SC, Alegreya Sans y Alegreya, SIL OFL 1.1): se importan en Unreal desde `tools/render/maqueta_menus/fuentes/` con su `OFL-*.txt` al lado, sin cambiarles el nombre. Los fondos de las láminas son renders propios (la previa de U1 y la vista de la persona del año 1) y los retratos, los de la maqueta v4.

Casillas de las tareas (`casilla_*`, 22-12, 2.ª vuelta): **material propio**, como el resto del kit. **Retratos provisionales de las fichas** (`tools/render/retratos_ficha.py`, `game/Fuentes/Retratos/retrato_*.png` y `manifiesto.json`, `docs/capturas/interfaz/retratos-ficha.jpg`): renders propios en Blender (Cycles) con la misma tubería que los bustos de la maqueta: malla base hm08 y blancos de forma de MakeHuman (**CC0 1.0**, en la tabla de MakeHuman de más arriba; se bajan a una caché y no van en el repositorio; los PNG son renders, no llevan la malla), pelo, ropa, ojos y alfileres de `figura.py` y `retratos.py` (propios); fondo, el corte de la cabaña desenfocado (render propio). Todo es [RECONSTRUCCIÓN] y lo dice el pie.

Despensa v2 (22-12, decisión 0084; X1–X3): los estados `estado_*`, las marcas `marca_*`, `filtro_*`, `miga_separador`, `franja_prevision` y `tramo` y las láminas `docs/capturas/interfaz/despensa-v2-*.jpg` (`tools/render/interfaz_kit/despensa_v2.py`): **material propio**, SVG escritos por código; las cifras, de los volcados de `galsim_texto` (`despensa exportar`); el fondo, la previa de U1 (render propio).

Tarjetas de decidir (28-12, decisión 0098): `tarjeta_marco*`, `boton_opcion_*`, `ficha_icono_*`, `cola_*`, `toca_marco`, `boton_como_*`, `resalta_aro`, `porque_*` y los iconos del grupo «tarjeta» (`ic_huellas`, `ic_sin_huellas`, `ic_encabeza`, `ic_lluvia`, `ic_plazo`, `ic_parientes`, `ic_a_favor`, `ic_sitio`, `ic_no_se_puede`, `ic_plegado`, `ic_abierto`; `ic_herida`, `ic_vigia` e `ic_concordia` salen de `iconos.svg`, propio), y la lámina `docs/capturas/maqueta/tarjetas-kit.png` (`tools/render/interfaz_kit/tarjetas_kit.py`): **material propio**, SVG escritos por código; el fondo de la lámina, la previa de U1 (render propio).

### Maqueta de los menús v5 (`tools/render/acuarela.py`, `docs/maquetas/menus/v5/`, bloque «v5» de `plantilla.html`, 2026-12-16, decisión 0051)
Todo **material propio**, sin terceros. Las láminas de acuarela (`tu-acuarela.png`, `tu-acuarela-espalda.png`, `castro-acuarela.png`) son nuestros renders de «Tú» y del cerro en el año 1 pasados por un filtro propio (numpy y Pillow). El grano del papel y la mancha de la transición son filtros SVG `feTurbulence` escritos en la plantilla, y el sogueado y la roseta a línea, dibujos propios del mismo repertorio castreño. Las capturas de *Manor Lords* y *Kingdom Come* que mandó el director (0052) solo se miraron como referencia: no están en el repositorio y no se copia nada de ellas.

### La comarca, mapa de la maqueta (`tools/render/mapa.py`, `docs/maquetas/menus/v5/mapa-*`, bloque «v5c» de `plantilla.html`, 2026-12-16, decisión 0052)
El relieve y el agua salen del **MDT25 del IGN** (CC BY 4.0, ya en la tabla de arriba; atribución en el pie del mapa); los sitios de los castros, de `data/yacimientos.json`. El resto es **material propio**: tintas hipsométricas, sombreado, curvas, niebla y manchas de caza (numpy y Pillow), caminos de menor tiempo andando (función de Tobler), y las miniaturas de las cabañas, las zonas y los iconos `ic-caza` e `ic-zona`, dibujados a mano en SVG.

### El Noroeste, mapa ilustrado a escala grande (`tools/render/mapa_noroeste.py`, `docs/maquetas/menus/v5/ilus-noroeste.jpg`, bloque «v5g» de `plantilla.html`, 2026-12-17, decisión 0054 §6)
| Recurso | Fuente | Licencia | Uso | Atribución |
|---|---|---|---|---|
| IGN **MDT200** (malla de 200 m) | WCS de elevaciones del IGN (`servicios.idee.es/wcs-inspire/mdt`, cobertura `Elevacion4258_200`), 41,2–43,9 N, 10,2–3,7 O | CC BY 4.0 (productos del IGN/CNIG) | Relieve y costa de la parte española del Noroeste (la malla vale 0 sobre el mar y sobre Portugal) | «MDT200 © Instituto Geográfico Nacional, CC BY 4.0» |
| **Copernicus DEM GLO-90** (90 m), teselas N41–N42 × W009–W007 | `copernicus-dem-90m.s3.amazonaws.com` (AWS Open Data) | «Licence for COP-DEM-GLO-90-F Global 90m Full, Free & Open» (anexo del PDF *Copernicus Contributing Mission Data Access*, ESA, 21-2-2025, págs. 19–21; leído en el PC el 19-12-2026, `tareas-pc.md` §7.7). Gratis, mundial y sin límite de tiempo (arts. 3 y 5); permite **reproducir, distribuir, comunicar al público y adaptar, modificar y combinar** con otros datos (art. 4), también con fines comerciales, porque no pone ninguna restricción de uso. **No es CC BY:** los derechos siguen siendo de Airbus (art. 9) | Relieve y costa del norte de Portugal (*Bracari*, Limia baja, Tâmega) | Modificado (nuestro caso, art. 6 b): «produced using Copernicus WorldDEM™-90 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved». Si se reparten los datos (no solo la imagen), hay que añadir además la frase de exención del art. 6 c: «The organisations in charge of the Copernicus programme by law or by delegation do not incur any liability for any use of the Copernicus WorldDEM™-90», y no dar a entender que Copernicus respalda el juego (art. 6 d). **Ojo:** el pie del mapa usa hoy la frase de los datos sin modificar; hay que cambiarla por la de «produced using…» |

Los ríos salen del propio relieve (relleno de depresiones, D8 y área drenada), no de una capa de hidrografía. Lo demás es **material propio**: tintas, sombreado, normales de grabado, líneas de costa en el mar, copas de roble (`crown_sprite`), manchas de los pueblos y nubes grabadas (`ink_clouds`), numpy y Pillow.

### Maqueta de los menús v3 (`tools/render/maqueta_menus/`, `docs/maquetas/menus/`, 2026-12-16, decisión 0042)

**Tipos de letra** (bajados de github.com/google/fonts; licencia y texto completo en `tools/render/maqueta_menus/fuentes/OFL-*.txt`; van incrustados en `docs/maquetas/menus/index.html`):

| Fuente | Autor | Licencia | Uso |
|---|---|---|---|
| Marcellus SC | Brian J. Bonislawsky (Astigmatic), 2012; nombre reservado «Marcellus» | SIL OFL 1.1 | Títulos y botones grandes (letra «inciso» romana, no uncial) |
| Alegreya Sans (Regular, Italic, Medium) | The Alegreya Sans Project Authors, 2013 | SIL OFL 1.1 | Texto de la interfaz |
| Alegreya (variable) | The Alegreya Project Authors, 2011 | SIL OFL 1.1 | Frases de los personajes en el diálogo |

**Material propio, sin terceros:** los motivos (sogueado, trenzado, roseta, trisquel curvo, círculos, estampillas, cordel y la muestra del entrelazado de la pregunta 15) y las texturas de roble, lana, cuero, piel, hueso y papel, más la piedra de la cabecera de El común (granito con petroglifo, vetas y líquenes) y su variante de pizarra con fósil (`motivos.py`, SVG procedural); los iconos (`iconos.svg`, dibujados a mano); y el corte de la cabaña (`tools/render/cabana_corte.py`, Blender, geometría y materiales procedurales).
