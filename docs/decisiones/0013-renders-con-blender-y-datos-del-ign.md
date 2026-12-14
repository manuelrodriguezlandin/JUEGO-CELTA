# 0013 · Renders fuera de Unreal con Blender (bpy) y datos del IGN

- **Fecha:** 2026-12-14
- **Tipo:** técnica
- **Estado:** aceptada

## Contexto

El 14-12-2026 el director pidió tres cosas:
- ver la simulación con gráficos de más calidad que la maqueta de three.js (`tools/maqueta/`);
- un castro fiel a los planos de excavación;
- un relieve preciso.

La nube no tiene GPU ni Unreal, y el PC del director aún no está disponible (H0.6). Además, la maqueta tenía dos fallos:
- usaba un relieve de unos 30 m con la posición del castro a ± 200 m;
- usaba una forma oval inventada.

## Decisión

1. **Herramienta de imagen:** Blender 5.3 como módulo de Python (`pip install bpy`), con Cycles en CPU, en un entorno virtual aparte. Es la única forma de lograr imágenes fotorrealistas en la nube. Las herramientas de `tools/render/` son una excepción documentada a la regla de «solo biblioteca estándar»: necesitan `bpy`, `numpy` y `tifffile`.
2. **Datos reales:**
   - relieve MDT05 y MDT25 del IGN, por WCS;
   - ortofoto PNOA, por WMS.
   Para ello se permitieron en el entorno `servicios.idee.es`, `www.ign.es` y `centrodedescargas.cnig.es`. Los datos no se guardan en el repositorio: se descargan con `tools/render/bajar_datos.py`.
3. **Planta:** se digitaliza a mano sobre la ortofoto (0,12 m por píxel) y se coteja con el plano publicado (Parcero-Oubiña et al. 2009, fig. 25). Queda en `tools/render/planta.py`, en píxeles de la ortofoto, para poder revisarla.
4. **Escena:** recursos procedurales propios (piedra de granito irregular colocada hilada a hilada, paja, robles, tojo, hierba), sin bibliotecas externas de recursos.
5. **La maqueta de three.js queda archivada:** sus capturas no se borran, pero ya no son la referencia visual.

## Alternativas descartadas

- **Mejorar la maqueta de three.js:** en la nube corre sin GPU, y su techo de calidad es mucho más bajo.
- **Esperar al PC del director:** dejaría al director sin resultados visuales durante semanas.
- **Copernicus DEM de 30 m:** no muestra el parapeto ni la croa.

## Consecuencias

- **Precisión:**
  - el castro queda situado con un error de pocos metros (antes, ± 200 m);
  - la croa se mide: unos 93 × 55 m según sus ejes (el mayor, de NNO a SSE), 0,41 ha y 243 m de perímetro del muro. Es un cálculo propio sobre la planta digitalizada, coherente con los «100 × 60 m» NO–SE × NE–SO de Ayán coord. 2002: 51, medidos antes de excavar.
- **Pendiente:** el MDT05 de este servicio viene en metros enteros, así que se suaviza. Para más detalle hace falta el MDT02 o la nube LiDAR del Centro de Descargas del CNIG (host ya permitido).
- **Lo que sirve para Unreal:** el mismo relieve, la planta y los criterios de materiales.
- **Coste:** un render final tarda unos 5–8 minutos por vista.
