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
| **Copernicus DEM GLO-30** | Relieve global 30 m (respaldo) | Licencia propia de Copernicus/WorldDEM-30, gratuita con atribución; **no es CC BY** | Exige aviso específico si se modifica. Info: https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM |
| **EMODnet Bathymetry DTM** | Fondo marino de la plataforma: necesario para reconstruir la costa de épocas con el mar más bajo | CC BY 4.0 (https://emodnet.ec.europa.eu/en/terms-use-emodnet-online-services-data-and-data-products) | Atribución obligatoria; "no usar para navegación". |
| Hidrografía (IGN, EU-Hydro u otros) | Ríos y cuencas | Pendiente de investigar | |
| **Terrain Tiles** de AWS Open Data (formato Terrarium, zoom 15) | Relieve aproximado (≈ 30 m) para la maqueta de `docs/capturas/maqueta/` | Mezcla de fuentes abiertas con atribución (SRTM, EU-DEM © Copernicus y otras, según la documentación del conjunto: https://github.com/tilezen/joerd/blob/master/docs/attribution.md) | Solo para la maqueta; el juego usará el MDT05/MDT02 del IGN. Si alguna captura se publica, citar las fuentes de esa página. |

## Recursos gráficos y sonoros

_Ninguno todavía._
