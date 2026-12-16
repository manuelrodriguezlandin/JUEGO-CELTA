# 0036 · Encargo del director: menús, campañas, mapa grande, facciones, Roma y control del territorio

- **Fecha:** 2026-12-16, mediodía
- **Tipo:** rumbo (alcance y orden del trabajo). Lo pide el director; el detalle de cada sistema se le consultará con el formato «más completo» (0032 §6).
- **Estado:** aceptado como encargo. El diseño empieza ya, y el orden de implementación queda en `pendientes.md` (pregunta 10).
- **Origen:** mensaje del director en el chat de la sesión de Breogán:

  > hay q crear menus de inicio del juego, de pausa, menú jugando como gestor y como personaje individual. Luego hay que empezar a crear campañas, rollo campaña de castro landin y montar una historia con objetivos y eventos, rollo total war. Luego hay que empezar a trabajar en el mapa a gran escala de galicia incluyendo otros castros, hay que trabajar en las facciones, hay que trabajar en el paisaje entre castros y en la llegada de los romanos ( con todo lo que implica, su cultura su arquitectura, sus indumentarias etc etc) importante los romanos también construyen cuando toman un castro se vuelve de su territorio y tienen control de su zona di limitada, los castros y facciones tienen sus propias zonas y tener el control implica otras cosas como construcción de caminos y otras cosas q te puedas imaginar como mejor seguridad, casa asegurada etc etc.

## 1. Qué pide, en orden

| N.º | Encargo | Encaje en la hoja de ruta | Quién empieza |
|---|---|---|---|
| 1 | **Menús:** de inicio, de pausa, jugando como gestor y como persona concreta | Se adelanta parte de la Fase 9 (interfaz). Se diseña ya y se prueba primero en el prototipo en texto | Roi (diseño), Xoán (maqueta visual), Antía (texto) |
| 2 | **Campañas:** una campaña de Castrolandín con historia, objetivos y sucesos, al estilo de *Total War* | Capa nueva sobre el director de sucesos (Fase 7) y el año en Castrolandín (Fase 1) | Roi (estructura), Iria (sucesos con base) |
| 3 | **Mapa grande de Galicia** con otros castros | Fase 4 (crece por zonas desde la comarca, 0024 §3) | Xoán e Iria, después |
| 4 | **Facciones** | Fases 4 y 5 (los pueblos documentados, 0024 §2) | Iria y Roi, después |
| 5 | **Paisaje entre castros** | Fase 4 | Xoán, después |
| 6 | **Llegada de Roma**, con todo lo que implica: cultura, arquitectura e indumentaria | Fase 7 | Iria (investigación, empieza ya) |
| 7 | **Roma construye y controla territorio:** un castro tomado pasa a su territorio y Roma controla una zona delimitada | Fase 7, mecánica nueva | Iria (base histórica) y Roi |
| 8 | **Zonas de control** de castros y facciones. Controlar una zona trae ventajas: caminos, más seguridad, casas a salvo y otras que propongamos | Mecánica nueva de las fases 3 a 5 y 7 | Roi (propuesta), Iria (base histórica) |

## 2. Lo que hace el estudio ahora

- **Diseño ya, sin esperar:**
  - Roi: los documentos de menús y de la campaña de Castrolandín;
  - Iria: la investigación de Roma en Galicia (cultura, arquitectura, indumentaria, campamentos, caminos y qué pasó con los castros tomados) y del territorio de cada castro.
- **Sin parar lo que ya estaba en marcha:** Antía sigue con las habilidades (0034), que no depende de esto.
- **Cómo se le enseña al director:** maquetas que se puedan pulsar (menús), un esquema de la campaña con sus objetivos y sucesos, y un mapa de zonas de control sobre el terreno real.

## 3. Puntos históricos que Iria debe revisar antes de diseñar

- **Qué pasaba con un castro tomado.** No siempre se tomaba al asalto ni se abandonaba: muchos siguieron habitados en época romana, con tejas y cerámica romanas (por ejemplo, Viladonga y San Cibrao de Las). La mecánica «se vuelve de su territorio» debe recoger esa variedad.
- **Caminos.** Las calzadas con miliarios son romanas y en Galicia son, sobre todo, de época augustea y posteriores. Antes de Roma hay sendas y caminos de tierra. Lo que «construye» un castro que controla su zona debe tener base: arreglar sendas y vados o abrir paso.
- **Zonas de los castros.** Iria debe reunir lo que dice la arqueología del territorio de un castro: los análisis de visibilidad, de captación de recursos y de distancia entre castros vecinos.
- **«Casa asegurada».** El estudio lo interpreta como menos robos, saqueos y robos de ganado dentro de la zona propia. Roi lo propone y el director lo confirma.

## 4. Pregunta al director

El orden de implementación respecto a la hoja de ruta aprobada (0024 §3) se le pregunta en `pendientes.md` 10, con opciones completas.
