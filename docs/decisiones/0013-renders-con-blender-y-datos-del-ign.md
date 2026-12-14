# 0013 · Renders fuera de Unreal con Blender (bpy) y datos del IGN

- **Fecha:** 2026-12-14
- **Tipo:** técnica
- **Estado:** aceptada

## Contexto

El 14-12-2026 el director pidió tres cosas:
- ver la simulación con gráficos de más calidad que la maqueta de three.js (`tools/maqueta/`);
- un castro fiel a los planos de excavación (de los planos publicados solo se ha podido leer la figura 25 de Parcero-Oubiña et al. 2009; los de las memorias de *El Museo de Pontevedra* 60 y 61 no se han leído);
- un relieve preciso.

La nube no tiene GPU ni Unreal, y el PC del director aún no está disponible (H0.6). Además, la maqueta tenía dos fallos:
- usaba un relieve de unos 30 m con la posición del castro a ± 200 m;
- usaba una forma oval inventada.

## Decisión

1. **Herramienta de imagen:** Blender 5.3 como módulo de Python (`pip install bpy`), con Cycles en CPU, en un entorno virtual aparte. Es la única forma de lograr imágenes fotorrealistas en la nube. Las herramientas de `tools/render/` son una excepción documentada a la regla de «solo biblioteca estándar»: necesitan `bpy`, `numpy` y `tifffile`, y la crónica en vídeo (`cronica.py`), Pillow y ffmpeg.
2. **Datos reales:**
   - relieve MDT05 y MDT25 del IGN, por WCS;
   - ortofoto PNOA, por WMS.
   Para ello se permitieron en el entorno `servicios.idee.es`, `www.ign.es` y `centrodedescargas.cnig.es`. Los datos no se guardan en el repositorio: se descargan con `tools/render/bajar_datos.py`.
3. **Planta:** se digitaliza a mano sobre la ortofoto (0,12 m por píxel) y se coteja con el plano publicado (Parcero-Oubiña et al. 2009, fig. 25). Queda en `tools/render/planta.py`, en píxeles de la ortofoto, para poder revisarla.
4. **Escena:** recursos procedurales propios (piedra irregular colocada hilada a hilada, haces de paja por hiladas, robles, avellanos, alisos, fresnos, tojo, hierba), sin bibliotecas externas de recursos. La piedra se pinta como granito de forma provisional: la roca del cerro está sin comprobar.
5. **La maqueta de three.js queda archivada:** sus capturas no se borran, pero ya no son la referencia visual.

## Alternativas descartadas

- **Mejorar la maqueta de three.js:** en la nube corre sin GPU, y su techo de calidad es mucho más bajo.
- **Esperar al PC del director:** dejaría al director sin resultados visuales durante semanas.
- **Copernicus DEM de 30 m:** no muestra el parapeto ni la croa.

## Consecuencias

- **Precisión:**
  - el castro queda situado con un margen de ± 10 m (antes, ± 200 m);
  - la croa se mide: unos 93 × 55 m según sus ejes (el mayor, de NNO a SSE), 0,41 ha y 243 m de perímetro de su borde (la coronación del parapeto; la muralla es reconstrucción). Es un cálculo propio sobre la planta digitalizada, compatible con los «100 × 60 m» NO–SE × NE–SO de Ayán coord. 2002: 51, medidos antes de excavar.
- **Revisión histórica (14-12-2026):** el revisor histórico corrigió etiquetas y atribuciones (muralla, foso, puerta, fases, casa con atrio) y tres fallos de la escena: el muro del atrio estaba al sur de la casa en vez de al norte, el parapeto rodeaba también el tramo oeste, donde Ayán dice que desaparece, y la vegetación tenía abedul, que no está en los carbones del yacimiento. Todo está corregido; lo que es dato y lo que es reconstrucción está en `tools/render/README.md`.
- **Pendiente:** el MDT05 de este servicio viene en metros enteros, así que se suaviza. Para más detalle hace falta el MDT02 o la nube LiDAR del Centro de Descargas del CNIG (host ya permitido).
- **Lo que sirve para Unreal:** el mismo relieve, la planta y los criterios de materiales.
- **Coste:** un render final tarda unos 5–8 minutos por vista.
