# Renders de Castrolandín (14-12-2026)

> **Aviso del 15-12-2026 (veto histórico de Iria):** `cronica-fundacion.mp4` rotulaba la fundación del 300 a. C. sobre el castro de piedra de hacia el 50 a. C., y lo más antiguo publicado de Castrolandín es del s. II a. C. **Rehecho el 15-12 con el rótulo fijo «Imagen: el castro hacia el 50 a. C. (reconstrucción)» en todo el vídeo** (muestra: `cronica-fundacion-muestra.jpg`); **Iria levanta el veto el 16-12-2026:** el rótulo se lee en todos los fotogramas y el cierre recuerda que la partida empieza en el 300 a. C. Por la misma razón, las 28 personas de las vistas son una escala de referencia, no el grupo fundador en su castro: en el 300 a. C. no había casas de piedra (0014 §5: se empieza con el relieve real y las primeras cabañas). Además, la casa oval junto al edificio rectangular podría ser de una fase anterior, conservada bajo él (Parcero-Oubiña et al. 2009: 100), aunque en la vista desde el suelo parezcan convivir.

Hechos en la nube con `tools/render/` (Blender, Cycles en CPU) a partir del relieve MDT05/MDT25 y la ortofoto PNOA del IGN (CC BY 4.0). No son capturas del juego: los gráficos del juego se harán en Unreal Engine 5. Qué es dato y qué es reconstrucción: `tools/render/README.md`.

| Archivo | Qué muestra | En qué fijarse |
|---|---|---|
| `castrolandin-aerial.jpg` | El castro desde el sureste, a unos 50 m de altura (rehecha el 14-12 por la noche con la gente nueva) | Forma real de la croa y del cerro; casas en su sitio; paja, piedra y robledal; las 28 personas por los caminos de la croa |
| `castrolandin-ground.jpg` | Dentro de la croa, a la altura de los ojos, desde el grupo sur (rehecha el 14-12 por la noche con la gente nueva) | Paja por haces, muros de piedra, el edificio rectangular y la casa con atrio; la gente va por el suelo pisado entre las casas (28 personas, el tamaño del grupo fundador; solo unas pocas caen en el encuadre) |
| `castrolandin-valley.jpg` | El cerro desde el noroeste, a unos 500 m | Relieve real del entorno; manchas de bosque, pasto y matorral |
| `castrolandin-top.jpg` | Vista cenital a la misma escala que la ortofoto | Para comparar la planta con la excavación |
| `comparacion.jpg` | Ortofoto PNOA y render cenital, lado a lado | Las casas coinciden en posición y tamaño con los zócalos consolidados |
| `cronica-fundacion.mp4` | 50 años de la partida de la fundación (semilla 42) sobre el render aéreo del castro hacia el 50 a. C. (rótulo fijo abajo a la derecha) | Cada nombre, edad, pareja, nacimiento y muerte sale tal cual del núcleo `galsim`; la imagen es fija |
| `figuras-antes-ahora.jpg` | Las personas y las vacas de cerca: las de antes (izquierda) y las nuevas (derecha), con `tools/render/figuras.py` | Hombros, pelo largo, sayo oscuro abierto por delante, vestidos de color con cenefa, cesto; vacas de 1,08 m a la cruz con cuernos, papada y rabo. Siguen siendo figuras sencillas para vistas lejanas: las del juego se harán en Unreal |
| `vuelo-castrolandin.mp4` | Vuelo de 14 s alrededor del castro, del oeste-suroeste al foso del este (240 fotogramas de Cycles a 1280×720, unas 2 h en la nube) | Relieve real del IGN y planta medida en la ortofoto; muralla, casas, foso y vegetación son la misma reconstrucción que las imágenes fijas |

Se muestran juntas todas las estructuras consolidadas hoy, aunque no está demostrado que fueran coetáneas; la escena representa el castro hacia el 50 a. C. Atribución: «Contiene datos del Instituto Geográfico Nacional (IGN): MDT05, MDT25 y PNOA, CC BY 4.0».

La maqueta de three.js (`../maqueta/`) queda archivada (ADR 0013).
