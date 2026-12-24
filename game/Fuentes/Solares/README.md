# Solares, cabaña fantasma y capa de pintar (46a)

Piezas para colocar cabañas y campos en la demo (decisión 0085, 46a). Las hace `tools/render/solares_juego.py`; qué es cada una y cómo se importa, en `manifiesto.json`. Lámina: `docs/capturas/render/solares-juego.jpg`.

## Revisión histórica (Iria, 24-12-2026)

**Dictamen: apto con cambios menores.** No hay anacronismos. Los cambios son de nombre y de forma, de gravedad baja, y no impiden integrar: se pueden hacer en la siguiente pasada de Xoán.

**1. El replanteo (estaca central, cordel de radio, estacas de avellano por fuera y surco con un palo): vale, como [RECONSTRUCCIÓN].**
- No hay ninguna prueba directa de cómo se trazaba una casa circular en el Noroeste. Lo que se excava es lo que viene después: agujeros de poste, fosas y zanjas de las cabañas perecederas (fase I de Castrolandín, fuente divulgativa [SIN VERIFICAR]) y, según un resumen que no he podido leer, en el castro de Moura un corte circular en la roca con agujeros de poste en un círculo bastante regular [SIN VERIFICAR].
- Una estaca central y un cordel es la forma más sencilla de sacar plantas así de regulares. Que no se haya encontrado ese agujero central no prueba nada: el hogar va en el centro y lo borraría.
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
