# Huellas en el barro · dictamen histórico (Iria, 24-12-2026)

Revisión de la lámina `docs/capturas/render/huellas-barro.jpg`, de `manifiesto.json` y de `tools/render/huellas_juego.py` (Xoán).

**Dictamen: APTO CON CAMBIOS.** No hay anacronismos: las cuatro especies son las del castro, no hay clavos, tacón ni zuecos, y el barro de granito, pardo, arenoso y bajo cielo cubierto, es gallego. Se puede integrar como provisional. Los cambios 1 a 3 deben hacerse antes de que las calcas salgan en una demo. No he tocado el manifiesto ni el script: rehacer las calcas le toca a Xoán.

## Cambios

| # | Dónde | Qué falla | Corrección | Gravedad | Certeza |
|---|---|---|---|---|---|
| 1 | `huellas_juego.py` 477 (`step = 690`), manifiesto `cadencia.persona` | En el código, 690 mm es la zancada y cada paso queda en 345 mm: la mitad de lo normal. En la tira, las huellas de una persona casi se pisan. | Paso de 55–65 cm (zancada de 1,1–1,3 m). Una regla habitual da un paso de unas 0,4 veces la estatura (≈ 65 cm con 163 cm); con barro, de noche y llevando ganado, algo menos. | media | [RECONSTRUCCIÓN]; la regla del 0,4 es de memoria [SIN VERIFICAR] |
| 2 | `huellas_juego.py` 460 (`step = 560` es el ciclo entero), manifiesto `cadencia.vaca` | La zancada de la vaca (de una pata a la misma pata) es de 56 cm, con lo que cada paso mide 28 cm. Para una vaca de 108 cm a la cruz es muy corta: la tira sale demasiado apretada. | Zancada del orden de la alzada o algo más (≈ 1,0–1,2 m), ya que el ganado robado va arreado. Que Xoán lo contraste con una guía de rastreo antes de fijarlo. | media | [SIN VERIFICAR] (orden de magnitud) |
| 3 | `huellas_juego.py` 214–227 y 290 (zapato) | El contorno es un óvalo casi simétrico. Además, lleva una costura a lo largo de la planta del talón (`seam`). | Que el contorno siga el pie: delante unos 10 cm de ancho y el talón unos 6,5–7; la punta, redonda y algo inclinada hacia el dedo gordo; el talón y la parte delantera, más hondos. Quitar la costura de la planta y la marca de la correa, porque la correa va por el empeine. Las arrugas leves de la punta y el talón pueden quedarse. Ver `indumentaria-y-aspecto.md` §2.6, «La huella del zapato». | media | [RECONSTRUCCIÓN] (Dürrnberg) |
| 4 | `huellas_juego.py` 172 (`"Cerdo": 1`, punta afilada) | Las puntas del cerdo salen afiladas, como las de la oveja. El cerdo y el jabalí tienen las puntas romas y algo abiertas; puntas afiladas con dos accesorias detrás recuerdan a un ciervo o un corzo en barro blando. | Puntas redondeadas. Las accesorias, algo más afuera que el ancho de las pezuñas, como ya están o un poco más. | baja | [RECONSTRUCCIÓN] |
| 5 | Manifiesto: `Vaca.certeza` | La frase «la vaca Dexter de 97-107 cm deja unos 9-10 cm» no tiene fuente. | Marcarla [SIN VERIFICAR] o quitarla. El tamaño de 9,5 cm, escalado a 108 cm, es razonable. | baja | — |
| 6 | Manifiesto: `Cabra.tamano_de`, `Cerdo.tamano_de` | La cabra se escala a 64 cm, que es un solo animal de un castro ya romanizado. El cerdo de 58 cm viene de `tools/render/README.md`, no de la biblia, que no da la alzada del cerdo. | La cabra prerromana sería probablemente como la oveja: 5–5,5 cm. Para el cerdo, decir «sin dato en la biblia». Los 5 cm sirven. | baja | [RECONSTRUCCIÓN] |
| 7 | Manifiesto: `Zapato.certeza` («Pregunta abierta para Iria») | Ya está respondida. | «RECONSTRUCCION (Dürrnberg; indumentaria-y-aspecto.md 2.6): una pieza, sin costura ni correa en la planta, sin tacón ni clavos». En la lámina, quitar «pendiente de Iria». | baja | — |

## Respuestas a las preguntas de Xoán

1. **Pezuñas:** bien, salvo la punta del cerdo (4). Que la oveja y la cabra apenas se distingan es realista: en arqueozoología se cuentan juntas como «ovicápridos», y en el juego basta con «ovejas o cabras». La vaca, con sus accesorias apenas marcadas, está bien.
2. **Pie descalzo de 24,5 cm para 163 cm** (≈ 15 % de la estatura): correcto. Como idea de pulido, alguien que va descalzo a menudo tiene la parte delantera más ancha y los dedos más abiertos: hasta 9,5–10 cm de ancho.
3. **El zapato:** una pieza, sin costura ni correa visibles en la planta, pero sin forma de óvalo liso (3). Es una deducción del modelo de Dürrnberg; no se conserva ningún zapato castreño.
4. **¿Descalzos en otoño?** Sobre todo calzados: es de noche, por el monte y con frío. Propongo que dos de cada tres lleven zapato (§2.6, tabla). Los ladrones de un robo son de 2 a 6 (`docs/diseno/guerra.md`, valor de equilibrio sin base), así que la tira de 3 vacas y 2 personas está en el extremo bajo y vale. Que las huellas de las personas pisen las de las vacas, como ya hace el script, está bien: así se ve que van detrás.

## Ideas

- Una variante de barro de pizarra, más oscuro y gris, para el oriente de Lugo, cuando el mapa salga de la zona de granito.
- El barro de granito (xabre) es arenoso y no plástico: en la huella fresca, las paredes podrían brillar algo menos que en una arcilla.
