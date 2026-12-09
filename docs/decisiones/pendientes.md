# Decisiones pendientes del director

Preguntas de diseño abiertas. Cada una tiene contexto, opciones con pros y contras y la recomendación del estudio (★). El director puede responder rápido, por ejemplo: "1a, 2a, 3a, 4a, 5a". Cuando responda, la decisión pasa a `docs/decisiones/` y se borra de aquí.

_Ronda 1 respondida el 2026-12-08 → [0004](0004-ronda-1-pilares-realismo-idiomas-multijugador.md)._

---

## Ronda 2 · Primer prototipo "vida en el castro" (planteada el 2026-12-08)

Base: `docs/historia/04-hierro-castreno/`. Ojo: casi no hay esqueletos de la Edad del Hierro gallega (suelos ácidos), así que la demografía se reconstruye por analogía con la demografía antigua: esperanza de vida al nacer de unos 25 años, alrededor de un 30 % de muertes en el primer año y unos 6 hijos por mujer, con crisis (hambre, epidemias) que frenan el crecimiento a largo plazo.

### 1. ¿Sobre qué castro construimos el prototipo?

- **a) Castrolandín (Cuntis, Pontevedra) como base, sobre su terreno real ★** — castro pequeño del interior, a 1 km de Cuntis, habitado desde el s. IV a. C. hasta época romana; se excava y musealiza desde el año 2000 y unas 100 personas según la prensa que cita a sus excavadores (dato aún por cotejar). Pros: su tamaño encaja con el prototipo, la economía es la central de la época (cereal, ganado, bellota) y su relieve real servirá para la parte en Unreal. Contras: sin mar, así que sin pesca ni marisqueo en el prototipo.
- **b) Baroña (Porto do Son, A Coruña)** — castro costero en una península con doble muralla. Pros: muy espectacular y con economía marina. Contras: su cronología está en revisión y la economía marina añade sistemas al primer prototipo.
- **c) Un castro genérico inventado** — Pros: libertad total. Contras: menos autenticidad y sin terreno real.

### 2. ¿En qué año empieza el prototipo?

- **a) Hacia el 300 a. C. (Hierro II pleno) ★** — ya hay herramientas de hierro (el molino giratorio empieza a aparecer, raro y solo en algunas zonas), y llega comercio púnico; Roma aún no está en el horizonte. Pros: la época mejor documentada de la vida castreña; 50–100 años simulados no tropiezan con Roma. Contras: ninguno importante.
- **b) Hacia el 150 a. C.** — Pros: tensión previa a Décimo Junio Bruto. Contras: Roma aparecería antes de tener los sistemas de guerra y diplomacia.
- **c) Hacia el 500 a. C. (Hierro I)** — Pros: castros jóvenes, más cambio. Contras: menos datos; casas aún de materiales perecederos en muchos sitios.

### 3. ¿Qué hacemos con los castros vecinos?

Con 100–150 personas no hay parejas suficientes sin buscarlas fuera: las comunidades pequeñas casan con sus vecinos (exogamia).

- **a) Nuestro castro persona a persona y los vecinos simplificados ★** — los vecinos existen como comunidades resumidas que intercambian parejas, regalos y bienes, y pueden tener disputas, pero sin simular a cada persona. Pros: realista y abarcable; prepara la simulación por niveles de detalle. Contras: los vecinos son menos "vivos" de momento.
- **b) Solo nuestro castro, cerrado** — Pros: lo más sencillo. Contras: poco realista; problemas de consanguinidad a las pocas generaciones.
- **c) Varios castros, todos persona a persona** — Pros: lo más rico. Contras: multiplica el trabajo y el cálculo antes de validar lo básico.

### 4. Reparto de tareas por sexo y edad

Las fuentes clásicas dicen que las mujeres trabajaban el campo (Estrabón, sobre pueblos del norte en general); la etnografía y la arqueología sugieren tendencias (telar, cerámica doméstica, ganado, metalurgia, guerra), pero nada es seguro para los castros.

- **a) Tendencias, no reglas ★** — cada tarea tiene una tendencia por sexo y edad según las fuentes (con su certeza en el códice), pero cualquiera puede hacerla; salirse de la costumbre tiene un coste de opinión social, no una prohibición. Pros: realista, flexible y honesto con la incertidumbre. Contras: más complejo de equilibrar.
- **b) Roles fijos por sexo y edad** — Pros: sencillo y "de época". Contras: presenta como hecho algo que no se conoce bien.
- **c) Sin diferencias** — Pros: máxima libertad. Contras: anacrónico; desaprovecha lo que sí se sabe.

### 5. Nombre provisional (mezcla de *Castrexo* y *Lethes*)

- **a) *Lethes: Terra Castrexa* ★** — *Lethes* (el río del olvido) vale para todas las épocas, porque es la historia "olvidada" que el juego rescata; *Terra Castrexa* ancla la identidad. Suena bien también fuera de Galicia.
- **b) *Castrexo: Alén do Lethes*** ("más allá del Lethes") — más identitario, pero el título principal remite solo a la Edad del Hierro.
- **c) *Alén do Lethes*** — muy evocador (lo que Roma encontró al cruzar el río), pero se pierde "castrexo".

---

## Para rondas siguientes (anotado, aún sin plantear)

- **Criterio demográfico de H1.4** (decidir con la hoja de ruta, H0.5). Hoy pide que, en al menos el 95 % de 100 partidas de 50 años, el crecimiento medio de cada partida caiga en el rango de la biblia (−0,1 % a +1,0 % anual). Con la demografía de fondo, las medias del conjunto clavan la biblia (8 de 8 medidas en rango, 0 casos absurdos), pero por puro azar el crecimiento de una aldea pequeña varía mucho: cumplen 83 de 100 partidas con 100 personas, 93 con 150 y 98 con 300 (`python3 tools/informe_simulacion.py --partidas 100 --anios 50 --castro N`). Opciones:
  - a) Por partida, pedir solo que la aldea no se extinga ni se dispare (que en 50 años no baje de la mitad ni pase del triple), y medir los rangos de la biblia en el conjunto de partidas ★. Es lo que hace la demografía real; las crisis lo harán aún más variable.
  - b) Mantener el criterio tal cual: obligaría a una demografía artificialmente estable o a una aldea más grande que la documentada.
  - c) Medir el crecimiento en la comarca (castro y vecinos juntos), si en la ronda 2 se eligen vecinos simulados.

- Cómo llama el juego a la cultura del Hierro ("castreños", "galaicos", etnónimos de cada zona…) y cómo trata el debate "celta" (recomendación del estudio: no usar "celtas" como nombre de la cultura; explicar el debate en el códice).
- Sacrificios y ritos violentos que citan las fuentes clásicas: recomendación del estudio, solo en el códice, con su grado de certeza.
- **Calendario agrario** (plantear en la ronda de trabajo y alimentación, H1.5). La investigación del 9-12-2026 (`economia-dieta-y-calendario.md`, «Respaldo documental de cada tarea») no encontró meses para la Edad del Hierro; solo etnografía de los ss. XVI–XX como analogía. Tres propuestas:
  - a) Sembrar mijo y panizo en mayo–junio, como la etnografía del Noroeste, en vez de abril–mayo ★.
  - b) Permitir la doble cosecha en el mismo campo (cereal de invierno y, en junio, mijo), documentada en la Galicia moderna; es una mecánica, así que va con el diseño de trabajo y alimentación.
  - c) Usar el calendario de la escanda asturiana (siembra en noviembre–diciembre, siega en agosto) cuando se verifique, porque la escanda es el cereal principal del castro atlántico.
- Nombres de personas en el Neolítico y el Bronce, épocas de las que no se conoce ningún nombre (propuesta en `docs/historia/pueblos-y-onomastica.md` §4.5). Y en Hierro I (c. 900–400 a. C.): los nombres atestiguados son de los ss. I–III d. C.; por defecto los datos solo los usan en Hierro II y la fase final (recomendación del estudio), y extenderlos a Hierro I sería una reconstrucción más débil.
- Resistencia frente a Roma: históricamente ninguna comunidad del Noroeste conservó la independencia armada después del 19 a. C.; sobrevivir sería posible (pactos, sumisión, integración), pero una independencia duradera sería licencia creativa documentada en el códice.
- Orden de las fases posteriores a la 1.
- Crisis demográficas (hambre, epidemias, violencia): con los parámetros coherentes de la biblia, la población crece de fondo un +0,4 % anual y son las crisis las que la mantienen estable a largo plazo (`docs/historia/04-hierro-castreno/sociedad-y-demografia.md`, *Comprobación de coherencia*). Plantear en la ronda de diseño de personas (H1.1): frecuencia y gravedad, si el jugador puede mitigarlas y cómo las suaviza la dificultad. Ojo al doble recuento (revisión del 9-12-2026): la e0 ≈ 25 de las analogías ya incluye las crisis; para que la media con crisis quede en ≈ 25 sin crecimiento a largo plazo, la recomendación del estudio es bajar algo la fecundidad de fondo (≈ 5,5 hijos en vez de 6,3) y calibrar la mortalidad de fondo en e0 ≈ 27–28; la alternativa es mantener 6,3 hijos y aceptar una e0 media de ≈ 22.
