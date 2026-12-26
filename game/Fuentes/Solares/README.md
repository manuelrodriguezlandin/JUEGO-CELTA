# Solares, cabaña fantasma y capa de pintar (46a)

Piezas para colocar cabañas y campos en la demo (decisión 0085, 46a). Las hace `tools/render/solares_juego.py`; qué es cada una y cómo se importa, en `manifiesto.json`. Lámina: `docs/capturas/render/solares-juego.jpg`.

## Revisión histórica (Iria, 24-12-2026)

**Dictamen: apto con cambios menores.** No hay anacronismos. Los cambios son de nombre y de forma, de gravedad baja, y no impiden integrar: se pueden hacer en la siguiente pasada de Xoán.

**1. El replanteo (estaca central, cordel de radio, estacas de avellano por fuera y surco con un palo): vale, como [RECONSTRUCCIÓN].**
- No hay ninguna prueba directa de cómo se trazaba una casa circular en el Noroeste. Lo que se excava es lo que viene después: agujeros de poste, fosas y zanjas de las cabañas perecederas (fase I de Castrolandín, fuente divulgativa [SIN VERIFICAR]) y dos casos con zanja circular: **A Carballeira do Espírito Santo** (Silleda, Bronce Final), zanja de cimentación de 40–60 cm de ancho y casa de unos 4,30–4,40 m, y **A Graña** (Hierro I), pared perecedera marcada por una zanja con restos de postes y estacas, hogar en el centro **y agujero de poste central** (Ayán Vila 2008, «A Round Iron Age…», *e-Keltoi* 6, p. 929, *leído en parte* desde el PC el 26-12-2026, `docs/informes/pc-fuentes-2026-12-26-a.md`, punto 25). Lo del «castro de Moura» con un corte circular en la roca venía de un buscador que lo atribuía al artículo 3376 de *Gallaecia*; ese artículo es en realidad Vázquez Liz, Prieto Martínez y Núñez Jato (2015), sobre una casa alargada de la Edad del Bronce en Pena Fita (Adai, Lugo) (solo el resumen): lo de Moura queda **sin fuente** [SIN VERIFICAR].
- Una estaca central y un cordel es la forma más sencilla de sacar plantas así de regulares. **Corrección (26-12-2026):** sí hay agujero de poste central en A Graña, junto al hogar [CONSENSO sobre el hallazgo]; lo normal es leerlo como apoyo de la cubierta, y que sirviera para trazar el círculo es [RECONSTRUCCIÓN]. Ni Ayán ni la síntesis escocesa (ScARF 6.2.3.1) dicen nada de cordel, estaca ni compás: el trazado con estaca y cuerda sigue siendo [RECONSTRUCCIÓN].
- El surco encaja bien, porque es justo la línea por la que luego se abren la zanja y los agujeros de los postes. No he encontrado nada mejor fundado. Lo que falta por leer está en `docs/tareas-pc.md` §4, punto 25, y la laguna, en `docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md` («Lagunas»).
- En el códice: «No se sabe cómo se trazaban las casas; el juego usa estaca y cuerda porque es lo más sencillo y deja la planta circular que se excava».

**2. Los remates del estado (ramo, madeja, estaca cruzada): valen como convención de la interfaz.**
- Ninguno afirma nada sobre la época y los tres usan materiales a mano en el 300 a. C.
- La costumbre de poner un ramo en una casa es etnográfica y moderna, y además se pone al rematar la obra, no al empezarla. El códice no debe presentarla como costumbre castreña.
- La xesta (*Cytisus*) es del monte de la época (biblia visual, monte de tojo, xesta y brezo). En cualquier texto que vea el jugador se dice **retama** (guía de habla), no «xesta». El nombre interno de los archivos puede quedarse.

**3. Lo que hay que cambiar (gravedad baja):**

| Dónde | Qué falla | Cambio | Certeza |
|---|---|---|---|
| Manifiesto (`slots.cordel`) y `solares_juego.py` l. 56 | «ortiga» como fibra del cordel: la biblia solo da mimbre, junco, varas de avellano y corteza (`oficios-y-artesania.md` §8). La ortiga se conoce en la prehistoria europea, pero no está comprobada en Galicia | Quitar la ortiga o marcarla [SIN VERIFICAR]; mejor «corteza, junco o lana torcida», porque la lana sí está | [RECONSTRUCCIÓN] |
| Remate «malo» y rótulos («malo: cruz») | Una estaca atravesada en forma de **+**, o una cruz latina, se lee como cruz cristiana. En la lámina va oblicua y está bien | Mantenerla oblicua, como un aspa (X), a 30° o más de la horizontal, y llamarla «aspa» o «estaca atravesada» en la interfaz y en la documentación, no «cruz» | Convención |
| Icono `ic_ayuda_piedra` | La cúpula con una raya se puede confundir con una choza o un horno, sobre todo en 24 px | Mejor unos bolos irregulares o un montón de piedras sueltas | Convención |
| Textos de la ayuda | «xesta» si llega al jugador | «retama» | Guía de habla |

**4. Lo demás está bien:**
- Las proporciones: 4 y 5 m de diámetro interior, como `construccion.json`. Las estacas están a 12 cm por fuera de la pared, la estaca central mide 0,75 m y el cordel va a 30 cm del suelo.
- Los materiales son de madera con corteza y cordel vegetal. No hay metal, ni clavos, ni cuerda de cáñamo o de lino.
- La cabaña fantasma es la cabaña perecedera de 4 m, con la puerta y la cubierta cónica atada.
- En «no se puede» salen bolos de granito, que encajan con la zona.
- Las losas de 2 m y los iconos de pendiente, abrigo y agua son interfaz y no fingen ser objetos de la época.
- El pie de la lámina dice bien qué es reconstrucción y qué es convención.
