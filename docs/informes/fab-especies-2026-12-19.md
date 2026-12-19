# Inventario de especies en Fab (19-12-2026)

Para Xoán (biblia visual §5.4) y la demo de enero (ADR 0078). Lo hizo la sesión de la nube con el PC del director conectado (`tareas-pc.md` §7.3): búsquedas en la API pública de Fab (`www.fab.com/i/listings/search`), lanzadas desde el PC con Edge sin ventana, dos páginas (48 resultados) por búsqueda, con el nombre latino y los nombres ingleses de cada planta.
Las tablas completas (518 fichas de plantas, con su identificador) están en el PC, en `build/pc-web/dl/fab_inv/compacto.tsv` y `resumen.tsv`, fuera del repositorio.

**Licencia de todo lo de abajo:** la estándar de Fab, salvo que se diga CC BY (ver `docs/licencias.md`, «Unreal Engine, MetaHuman, Fab y Megascans»). Precio de la ficha en USD, nivel Personal, el 19-12-2026. Nada de esto se sube al repositorio público.

## Resumen

| Especie | Gratis de Quixel (0 $) | De pago, la mejor candidata a mirar | Comentario |
|---|---|---|---|
| *Quercus robur* (carballo) | **Megaplants: English Oak** (Nanite, UE 5.7–5.8); y troncos y ramas de roble sueltos (Megascans) | *Quercus robur* de CGAxis (9,99 $, varias alturas, también «Pedunculate Oak»); PVE *Quercus robur*, Greenleaf Vision (59,99 $, ajustes de vegetación procedural, UE 5.8–5.9) | Es la especie clave y está gratis en Megaplants. |
| *Ulex* (tojo) | **No hay** | «Scorched Gorse» de balgorithm (2,99 $, tojo quemado) | No hay ningún *Ulex europaeus* vivo en Fab; «Spanish Gorse» es *Genista hispanica*, otra planta. Habrá que hacerlo nosotros (fotogrametría, §7.5, o modelo propio). |
| *Cytisus* (xesta) | No | *Cytisus scoparius* de 3DGardenPlants (29,99 $); «Broom Bushes» de Dekogon (19,99 $, Nanite y baja); dos de XAM.sagittarius (3,99 $) | La búsqueda «broom» trae también escobas: descartadas. |
| *Erica* (uz, breixo) | No (solo la *Calluna* de abajo) | *Erica arborea* de 3DGardenPlants (24,99 $; versión con viento y Nanite a 59,99 $) y de gold3dlab (24,99 $) | *E. arborea* es la uz alta de Galicia; *E. carnea* y *E. multiflora* no son de aquí. |
| *Calluna* (queiruga) | **Megaplants: Common Heather** (UE 5.8) | *Calluna vulgaris* de 3DGardenPlants (24,99 $) y Razor 3D (4,99 $) | Gratis en Megaplants. |
| *Pteridium* (fento) | **Bracken Fern** (Megascans, 5 fichas) y **Megaplants: Bracken Fern** (UE 5.8) | — | Gratis. |
| *Alnus* (amieiro) | **European Black Alder** (Megascans, árbol, UE 4.25–5.6), **Megaplants: Black Alder** (UE 5.7–5.8), cortezas y troncos | *Alnus glutinosa* de 3DGardenPlants (29,99 $; con viento, 59,99 $) | Gratis, y es *A. glutinosa*, la de los ríos gallegos. |
| *Corylus* (abeleira) | **Common Hazel** (Megascans, UE 5.1–5.6), **Megaplants: Common Hazel** (UE 5.7–5.8), cortezas y hojas | *Corylus avellana* de 3DGardenPlants (29,99 $) | Gratis. |
| *Fraxinus* (freixo) | «Ash Tree» de Megascans (4 fichas de vegetación escaneada y 2 troncos); no hay Megaplants de fresno | *Fraxinus excelsior* de CGAxis (9,99 $, tres alturas), de 3DGardenPlants (29,99 $) y Dekogon «Ash Trees» VOL.7 y VOL.28 (34,99 $) | Falta comprobar que el «Ash Tree» de Megascans sea *F. excelsior* (el de Galicia; *F. angustifolia* en el sur). |
| *Salix* (salgueiro) | **Megaplants: Goat Willow** (*Salix caprea*, UE 5.7–5.8) | *Salix alba* de CGAxis (9,99 $); *S. caprea* de 3DGardenPlants (24,99 $) | El salgueiro más común en Galicia es *S. atrocinerea*, que no está; *S. caprea* se le parece y vale como sustituto. |
| *Rubus* (silva) | Solo «Stone Bramble» de Megascans (28 fichas), que es ***Rubus saxatilis***, otra especie, de monte frío | *Rubus fruticosus* de ScansLibrary (2,99 $, escaneada, UE 5.1–5.8) y de 3DTree (9,99 $) | Para la silva gallega (*R. ulmifolius* y afines) hay que comprar o hacerla. |
| *Sambucus* (sabugueiro) | **Elderberry** (Megascans) y **Megaplants: Elder** (UE 5.8) | *Sambucus nigra* de 3DGardenPlants (29,99 $) y ScansLibrary (2,99 $) | Gratis. |

## Qué cuesta completar las 12

- **Gratis (Quixel):** carballo, queiruga, fento, amieiro, abeleira, salgueiro (*S. caprea*), sabugueiro, y fresno a medias (falta un árbol entero con Nanite).
- **Sin nada adecuado ni pagando:** el **tojo**. Es la planta que más se ve en el monte quemado y en la quema de la demo (ADR 0075): hay que hacerlo.
- **Compra mínima orientativa** si Xoán lo pide, con la regla de 0078 (compra a compra, con alternativa gratis): xesta (19,99–29,99 $), *Erica arborea* (24,99 $), silva (2,99 $) y fresno (9,99 $): unos **60–70 $**. No se compra nada sin el visto bueno del director.

## Avisos para el PC

- Las Megaplants indican UE 5.7–5.8 y el proyecto está en la **5.9**: hay que abrir una en el editor antes de contar con ellas.
- Megascans y Megaplants costaban 0 $ el 19-12-2026; la licencia es la del día en que se añaden a la biblioteca (Fab EULA §7 a). Conviene añadirlos ya a la biblioteca de la cuenta del director y apuntar la fecha.
- Las fichas de CC BY 4.0 que salieron (un sauce de Montaha, un roble hueco de artfletch) exigen atribución; ninguna es de las especies que faltan.
