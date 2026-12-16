# Memoria de roi-jugabilidad

Notas propias entre sesiones: lo que el director me dice directamente y lo que me sirve recordar. Lo que ya está en docs/ no se copia aquí.

## Aprendido (16-12)
- La cola de órdenes (ADR 0022) solo admite días futuros: asambleas → parar la víspera; dilemas → respuesta en D+1; lo hecho en modo persona → «parte» al día siguiente. Para ver el precio antes de pagarlo, pedir consultas de solo lectura (sondeo) a Antía.
- Parámetros de órdenes = cantidades enteras validadas por rango; el catálogo de opciones vive en `asamblea.json` y en la interfaz. Contrato en `un-ano-en-castrolandin.md` §4.1; persona en `primera-persona.md` §13.
- Iria revisa frases de la gente con la guía de habla: nada de meses ni «Alto do Castro» en boca de nadie («el castro viejo», «en la siega»).
- Breogán puede hacer commits de seguridad de mi trabajo a medias; no es un problema.

## Aprendido (16-12, construcción y 0025)
- Construcción: diseño en `docs/diseno/construccion.md` (P57–P68). Clave: la ayuda inteligente = la misma función de valoración que usan familias y asamblea (predice el voto). Pregunta de rumbo abierta: qué significa «bloque a bloque» para el jugador (★ diseña, la gente levanta piedra a piedra).
- 0025: personaje propio personalizable (P69), destreza ±5–14 % según maestría con «seguir» = rendimiento normal (P70), diálogo con opciones más adelante (P71). Reciprocidad en primera persona: P67.
- Frases del director sin terminar («pero eso…», «Luego también.»): no rellenarlas; Breogán pregunta.
- La red de la nube bloquea muchos PDF académicos; no insistir, marcar → Iria.
- 16-12 · Revisión agenda (0026): para medir la agenda de un año, ejecutar `galsim ... --agenda --days N` para N=1..365 (~1 min) y agregar con un script; `--datos DIR` permite probar pesos en una copia de data/ sin tocar el repo. Lección: los pesos de tendencia casi no corrigen los absurdos de tareas fijas; el problema era estructural (casas pequeñas, sorteo lineal, cuidar como persona aparte). P73–P81.
- 16-12 (etapa 2 del texto): asamblea concretada en `docs/diseno/asamblea-datos.md` (P89–P96). Maqueta Python de la votación en el scratchpad (no se guarda): con inercia 0,15 casi nada sale; 0,05 da 52–56 %. Con 9 casas los caracteres se compensan: la variedad tiene que venir del estado de la casa (comida). Si se rehace la maqueta: casas del día 0 de la semilla 42 en `galsim_texto` → `agenda`.
- 16-12 (revisión etapa 2): recuento por opción = `galsim_texto --seed S --grabar /dev/null` con `sondear` de todas las opciones y `seguir` entre estaciones, por stdin (100 semillas ≈ 15 s); `--datos` con copia de data/ para probar pesos. Con casas iguales (sustitutos P91) ningún peso da variedad: 17/30 opciones con resultado fijo. Cabeza de casa ya decidido en 0012 §3 (viuda antes que hijo). P97–P104 en `asamblea-datos.md` §10.
- 16-12 (mapa de habilidades): `docs/diseno/habilidades.md`, P125–P140, preguntas 4.1–4.3 en pendientes. Claves: nivel 7 = referencia de las cifras de la biblia (no mueve la comida); coste ×1,6 por nivel + «la rutina no hace maestros» (con ×1,5 y sin dificultad, todo llegaba al 10 a los 20 años en la maqueta). Maqueta de la curva: script Python con horas por edad supuestas (no se guarda; rehacer si hace falta).
- 16-12 (0032): «bloque a bloque» resuelto (4a + el jugador trabaja en la obra). El director quiere la obra «realista y completa», no solo poner piedras: cadena de 14 tareas en `construccion.md` §7 (P141–P147), cinco gestos comunes. «Colmo» = paja de centeno, anacrónico: usar paja de escanda/cebada. Preguntas al director: formato completo de 0032 §6 (qué es, qué verías, qué supone, mixta, porqué de la ★, bloque «Para el chat»).
- 16-12 (C8): `galsim_assembly_criteria --semillas 200 --datos <copia>` (16 s en release, `build/roi`); script de prueba en el scratchpad que copia data/ y cambia opciones. La variedad sale de dar a cada opción una razón que varía entre casas (comida, brazos, ganado) y más riesgo; `sin_techo` es constante (sustituto) y `poca_comida` satura en junio. P150: 6/28 fijas.
