# 0095 · Unreal más rápido: la escena entera en el portátil, Megascans y MetaHuman, y más peso al arte

- **Fecha:** 27-12-2026
- **Quién decide:** el director («60a 61a 62a»).
- **Estado:** en vigor.

## Contexto

El director abrió el juego en Unreal y preguntó si era normal que se viera «todo muy feo» y qué impedía ir más rápido.

Lo que hay hoy:
- la escena del portátil está a medias: faltan los guiones de las cabañas, la interfaz y el suelo (`tareas-pc.md` §0);
- la gente son los maniquíes de Unreal;
- el portátil va en calidad mínima (0090);
- el esfuerzo ha ido sobre todo a la simulación (0024 §3).

El freno principal es que Unreal solo corre en la máquina del director. Las licencias de MetaHuman, Fab y Megascans ya están leídas (`licencias.md`, 19-12; ADR 0078).

Preguntas 60–62 de `pendientes.md`.

## Decisión

1. **60 a.** Las próximas sesiones del portátil montan Castrolandín entero con lo que ya está hecho, aunque sea en mínimo, y lo dejan jugable. Lleva el portátil encendido con la sesión local unas 2–3 h. El orden es el de `tareas-pc.md` §0:
   1. el nivel en modo portátil;
   2. `cabanas.ps1`;
   3. `interfaz.ps1`;
   4. `terreno.ps1`;
   5. `primera.ps1 -Portatil -SoloJugar`.
2. **61 a.** Entran Megascans y Megaplants (suelos, rocas y plantas) y MetaHuman (la gente).
   - Xoán elige las fichas de Fab y escribe los pasos en `tareas-pc.md`.
   - El director las añade gratis a su biblioteca de Fab (unos 15 minutos; no se compra nada).
   - La sesión del portátil las baja.
   - Iria revisa que ropa, peinados y aspecto sean de época (`historia/04-hierro-castreno/indumentaria-y-aspecto.md`).
3. **62 a.** Más peso al arte ya: Xoán tiene encargos seguidos para la escena de la demo (cabañas, ropa, ganado, vegetación) en paralelo a la simulación.

## Condiciones

- **Licencias:**
  - Nada de Fab, Megascans ni MetaHuman se sube al GitHub público, porque la licencia de Fab prohíbe repartir los recursos sueltos (ADR 0078). Va fuera del repositorio, en una carpeta del proyecto ignorada por git.
  - Se apunta en `licencias.md` la fecha en que se añadió cada ficha: manda la licencia de ese día.
  - Los recursos con CC BY 4.0 llevan su atribución.
- **Comprobaciones técnicas:** Megaplants indica UE 5.7–5.8, así que hay que probar que abre en la 5.9. En el portátil, todo va sin Nanite (0090).
- **Rigor histórico:** Megascans trae plantas y rocas actuales. Iria comprueba que las especies son las del paleoambiente de Castrolandín (`paleoambiente.md`), sin plantas llegadas después. La ropa de MetaHuman se hace a partir de la biblia, nunca la de serie.

## Consecuencias

- **Xoán:**
  - la lista de fichas de Fab con su porqué;
  - los pasos para el director en `tareas-pc.md`;
  - el plan de MetaHuman para los castreños;
  - la lista de arte de la demo, con prioridades.
- **Iria:** revisa la lista (especies y aspecto) antes de que el director añada nada.
- **La sesión del portátil:** primero la escena entera (60 a); después, bajar e integrar lo de Fab.
- **Breogán:** en cada ronda, el arte tiene al menos un encargo en marcha.
