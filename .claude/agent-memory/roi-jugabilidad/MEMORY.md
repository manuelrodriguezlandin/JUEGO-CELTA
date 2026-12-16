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
