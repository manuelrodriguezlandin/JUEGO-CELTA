# Renders de Castrolandín (Blender + datos del IGN)

Imágenes fotorrealistas del castro hechas en la nube, sin Unreal, para enseñar al director cómo será el juego y comprobar la fidelidad a los datos. **No es el motor del juego**: los gráficos interactivos se harán en Unreal Engine 5 en el PC del director, partiendo de estos mismos datos.

## Qué es dato y qué es reconstrucción

| Elemento | Origen | Certeza |
|---|---|---|
| Relieve | MDT05 (5 m) y MDT25 del IGN, suavizados para quitar el escalonado de metro entero | Dato (relieve actual) |
| Posición y forma de la croa | Ortofoto PNOA y curvas de nivel del MDT05 | Dato |
| Planta de las casas excavadas | Ortofoto PNOA de las estructuras consolidadas, cotejada con Parcero-Oubiña et al. 2009, fig. 25 (`planta.py`) | Dato (planta); alzados, reconstrucción |
| Muralla de piedra sobre el parapeto | Ayán coord. 2002: 51 y la divulgación del yacimiento; altura de 2,2 m | Reconstrucción |
| Foso del este | «Pequeño foso al este» (Ayán coord. 2002: 51); sección en V de 5 × 2 m por analogía con Punta dos Prados | Reconstrucción |
| Puerta | Donde entra hoy la senda, al sur | Reconstrucción |
| Cubiertas cónicas de paja | Modelo más aceptado (`docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md`) | Reconstrucción |
| Vegetación, campos, gente y ganado | Robledal atlántico con abedul y aliso, tojo y brezo en las laderas, campos en las tierras llanas; personas y vacas pequeñas | Reconstrucción |

El castro se muestra en su **última fase excavada (ss. I a. C. – I d. C.)**. La partida empieza en el 300 a. C. con la llegada del grupo fundador, así que en el juego estas casas serán el resultado de lo que construya la comunidad.

## Cómo generarlos

```bash
python3 -m venv /tmp/blendenv && /tmp/blendenv/bin/pip install bpy==5.3.1 numpy tifffile
/tmp/blendenv/bin/python tools/render/bajar_datos.py --out /tmp/castro-datos
SUN_EL=17 SUN_AZ=250 /tmp/blendenv/bin/python tools/render/build.py --lidar /tmp/castro-datos --view aerial --res 1920x1080 --samples 64 --out aerial.png
```

- **Vistas:** `aerial` (desde el sureste), `ground` (dentro de la croa), `valley` (desde el noroeste) y `top` (cenital, a la misma escala que la ortofoto `croa.jpg`, para comparar).
- **Sol:** `SUN_EL` es la altura del sol en grados y `SUN_AZ`, su dirección.
- **Prueba rápida:** `--res 800x450 --samples 12` (unos 15 s).
- **Tiempo de un render final:** unos 5–8 min por vista en 4 núcleos.

## Archivos

- `bajar_datos.py`: descarga el MDT05, el MDT25 y las ortofotos (licencia CC BY 4.0, ver `docs/licencias.md`).
- `geo.py`: sistema local en metros (origen en el centro de la croa) y muestreo del relieve.
- `planta.py`: planta digitalizada (anillo de la croa, casas, edificio rectangular, muros), en píxeles de la ortofoto.
- `assets.py`: piedras de granito irregulares, árboles, matorral, hierba, personas y vacas, todos procedurales.
- `build.py`: monta la escena, los materiales, la luz y la cámara, y renderiza con Cycles.
