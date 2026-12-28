# El arte de la demo de Unreal tras la decisión 0095 (62 a) y el plan de MetaHuman (61 a)

_Xoán, 27-12-2026. Rama `claude/xoan-fab-metahuman`. Enlazado desde `docs/diseno/demo-unreal.md` §4.8. Las fichas de Fab están en [`fab-fichas.md`](fab-fichas.md); los pasos del PC, en `docs/tareas-pc.md` §10._

## 0. Por qué hoy se ve «feo y sin sentido»

Casi todo lo de la escena está hecho, pero en ramas sueltas y sin montar (60 a). Lo que ve el director al abrir `Primera` es:
- un relieve con colores planos;
- plantas sustitutas (conos y esferas del motor) o matas sin material de biblioteca;
- cabañas sin texturas;
- maniquíes blancos de Epic, sin humo ni fuego.

Así no se lee que eso es un castro donde vive gente, y por eso «no tiene sentido». La lista de abajo va por ese orden: **primero el suelo y las plantas** (lo que ocupa el 90 % de la pantalla del gestor), **luego lo que dice «aquí vive gente»** (humo, ropa, cosas a la puerta) y **al final las caras**, que solo se ven de cerca.

## 1. La lista de arte de la demo, con prioridades (62 a)

Los días de nube son míos: Blender, Python y material propio, con licencia clara. Las sesiones de PC son de 2–3 horas de la sesión del portátil (`tareas-pc.md` §0), o del PC del hermano donde se dice. Lo de Fab sale de [`fab-fichas.md`](fab-fichas.md) y lo de MetaHuman, del §2.

| N.º | Qué | Por qué cambia la escena | Nube (Xoán, propio) | De Fab o MetaHuman | Nube | PC | Hito |
|---|---|---|---|---|---|---|---|
| 1 | **El suelo con materiales de verdad en sus 7 capas** (hierba, tierra pisada, barro, roca, labor, hojarasca, brezal), más el monte quemado | Es lo que más pantalla ocupa: pasa de colores planos a Galicia | Tabla capa → material, con el color de cada capa medido contra `suelo-vegetacion.jpg`. Ruido de escala grande para que no se vea la repetición cada 2 m | Fichas 1–11 | 0,5 | 2 | U1 |
| 2 | **Las plantas por especie** en el plano A: roble, aliso, avellano, helecho, brecina y hierbas, con las matas propias de tojo, xesta y brezo | Sin ellas no hay robledal aclarado ni monte | Carteles lejanos del roble (en el portátil) como los de las matas; tabla especie → malla; corte de distancias (`corte_plantas.json`) | Fichas 18–26 (y 27–35 en el PC del hermano) | 1 | 3 | U1 |
| 3 | **Las cabañas con texturas:** barro del entramado, postes con corteza, cubierta de brezo y suelo de barro con paja | Las cabañas son el centro del plano A; hoy son de un solo color | Textura de brezo horneada desde la cubierta de Blender (no hay brezo para cubierta en Fab); mapas de hollín y salpicado (canales R y G, ya en las mallas) | Fichas 38, 45 y 37 | 1 | 1 | U1 |
| 4 | **Humo y fuego:** el humo que sale por la cubierta de cada casa con el fuego encendido, el hogar visto por la puerta, el fuego de la croa y la quema de febrero | El humo es la primera señal de que hay gente, también de lejos | Secuencias de humo y llama renderizadas en Blender (propias, en volumen, como las de las láminas) y la ficha del sistema de partículas (Niagara): densidad, viento del núcleo y color | Fichas 39, 40 y 11 (ceniza, carbón y suelo quemado) | 1 | 2 | U1–U3 |
| 5 | **Ropa provisional sobre el maniquí:** túnica y sayo, vestido y manto, y túnica de niño | Quita el maniquí blanco, que es lo que más «rompe» la escena, sin esperar a MetaHuman | **Hecho en la nube el 27-12** (rama `claude/xoan-ropa-maniqui`): 6 prendas en `game/Fuentes/Ropa/`, `ropa_crear.py` las pesa al esqueleto en el PC y `LethesPersonClothes.cpp` las pone; render `docs/capturas/render/ropa-maniqui.jpg`. Falta probarlo en el portátil (`tareas-pc.md` §3.37) y el visto bueno de Iria. Las mismas se ajustarán luego a MetaHuman ([SIN VERIFICAR] que el esqueleto del cuerpo MetaHuman las acepte sin rehacer el pesado; se prueba con la primera) | — | 3 | 1 | adelantado a U2a |
| 6 | **Granito y peñas** del roquedo, junto a las sendas y en el montón de la obra | El cerro de Castrolandín es de bolos de granito; sin ellos parece un prado | — | Fichas 12–17 (y 36, 54) | 0 | 1 | U1 |
| 7 | **Las cosas de cada casa a la puerta y en la croa:** leña apilada, cántaro, cesto, piel tendida, haces de brezo, molino a la puerta, banco | Dice quién vive en cada casa y qué hace; la biblia lo pide «limpio y con detalles que tienen función» | Las piezas ya están (`objetos_juego.py`, `interiores_juego.py`); falta la regla de qué va en cada casa según su estado y oficio (`game/Fuentes/Objetos/escenografia.json`, nueva) | Fichas 41–44 (madera muerta y tocones) | 1 | 1 | U2a |
| 8 | **Sendas, lindes y cercados:** barro y pisadas en las sendas, el talud bajo de tierra de los campos y los cercados de ramas | Une las casas, los campos y el monte; hoy cada cosa está suelta | Calcas de barro y pisada propias (de `huellas_juego.py`); taludes como malla del terreno | Fichas 5 y 6 | 1 | 1 | U2 |
| 9 | **Campos por estado y ganado con pelo** | Ya están hechos; falta verlos con luz y con el pelo de biblioteca | Ajustes tras la primera captura | Fichas 47–49 | 0,5 | 1 | U2–U3 |
| 10 | **Luz, niebla y cielo:** exposición fija, el día nublado gallego, la niebla de la vega | Con la exposición que «bombea», nada se ve bien | Los valores (EV100, colores de niebla y sol por estación) desde mis láminas | — | 0,5 | 1 (PC del hermano) | U1 |
| 11 | **Caras MetaHuman:** las 6 primeras y, después, las 36 | De cerca, en Una vida y en las charlas | Reparto de las 36, guion del editor, peinados y dientes (§2) | MetaHuman | 7 | 6 | U2b y U4 |
| 12 | **La ropa definitiva:** dos armarios (hombre y mujer) y uno de niños, con mojado y vendas | U4 y la ficha «Tú» | Las 11 prendas de la biblia y la lana propia (§2.5) | — | 15 | 3 | U4 |
| 13 | Deseables: el agua del regato, la fauna lejana (corzo y jabalí) y los pájaros | Mundo vivo (0023) | Modelos propios, como el ganado | — | 5 | 2 | U5 |

**Coste.** Lo que hace que Castrolandín «tenga sentido» al abrirlo son los puntos 1 a 10:
- en la nube, **unos 9,5 días** míos;
- en el PC, **unas 14 sesiones**: 13 en el portátil para montar y comprobar que va, y 1 en el PC del hermano para la luz.

Lo que se ve bonito solo se juzga en el PC del hermano (§9). Los puntos 11 y 12 ya estaban en el calendario de `demo-unreal.md` §15.1 (caras, ficha «Tú» y armarios) y no lo mueven. El punto 13 queda para U5, si hay tiempo.

**Orden de trabajo.**
- Primero va la escena entera en mínimo (60 a) y, en cuanto el director añada las fichas, los puntos 1, 2, 3 y 6 en una misma sesión del portátil.
- Mientras tanto, yo en la nube hago el 4 (humo), el 5 (ropa provisional) y el reparto de MetaHuman (§2.7).
- Así el director ve un cambio grande cada 1–2 semanas, como pide 62 a.

## 2. El plan de MetaHuman para los castreños (61 a)

En dos frases: **36 personas MetaHuman** (las de Castrolandín con margen para los nacimientos y la gente de fuera), cada una con su ficha (edad, sexo, estatura, complexión, pelo, barba, dientes y piel según la biblia §2.12), **sin una sola prenda ni peinado de serie**. Se crean por guion en el PC del hermano: el portátil solo comprueba que el proyecto abre con MetaHuman y que la ropa propia encaja. El director mira las 6 primeras caras y el plano D.

### 2.1 Cuántas personas y de qué edades

La fundación de la semilla 42 (la de las pruebas) sube al cerro con **27 personas: 12 mujeres y 15 hombres**. La agrupo por los tramos de edad de `indumentaria-y-aspecto.md` §2.12:

| Tramo (§2.12) | Mujeres | Hombres | Total | Quiénes (semilla 42) |
|---|---|---|---|---|
| Criaturas (0–5) | 3 | 1 | 4 | 2 de pecho (Mantia y Condisa, de 0 años), Meiduena y Adronus, de 3 |
| Niñas y niños (6–13) | 2 | 5 | 7 | de 7 a 13 años |
| Jóvenes (14–24) | 2 | 3 | 5 | de 19 a 23 años |
| Adultos (25–39) | 5 | 5 | 10 | de 25 a 36 años |
| Mayores (40–54) | 0 | 1 | 1 | Burnus, de 48 |
| Viejos (55 y más) | 0 | 0 | 0 | — |

Con otras semillas y con los años cambia: Castrolandín tiene 30–40 personas y hay partos (Albura ya espera). Por eso **el reparto es de 36 MetaHumans** con margen en cada tramo, y cada persona del núcleo toma el más cercano por sexo y edad, con su casa como desempate (regla para Antía):

| Tramo | Mujeres | Hombres | Total |
|---|---|---|---|
| Criaturas de 2–5 años | 2 | 1 | 3 |
| Niñas y niños (6–13) | 4 | 5 | 9 |
| Jóvenes (14–24) | 3 | 4 | 7 |
| Adultos (25–39) | 6 | 5 | 11 |
| Mayores (40–54) | 2 | 2 | 4 |
| Viejos (55 y más) | 1 | 1 | 2 |
| **Total** | **18** | **18** | **36** |

- **Las criaturas de pecho no son MetaHuman:** van envueltas en un paño, en brazos o en la espalda (pieza propia).
- **Alto do Castro** (41 personas a 0,8 km) se ve como silueta: no lleva caras. Si alguien de allí se acerca (una visita, el forastero de §3.11), usa uno de los 36 con otro paño y otra fíbula (`indumentaria-y-aspecto.md` §3.11).
- Para la gente lejana, **MetaHuman Crowds** (documentación de Epic, 5.9) convierte el pelo en tarjetas y quita los LOD altos, y así sale mucho más barato.

### 2.2 Los cuerpos

- **Estatura media adulta:** mujeres 155 cm y hombres 163 cm, ± 6 cm (biblia, tabla de parámetros) [RECONSTRUCCIÓN]. MetaHuman Creator 5.9 tiene «Height» y las medidas por zona en sus parámetros de cuerpo (página *Body Parameters Tool* de Epic, leída el 27-12).
- **Complexión:** baja y fibrosa, con poca grasa. Hombros, antebrazos y manos de trabajo. Los mayores, con la espalda cargada: eso va en la pose y la animación, no en la malla.
- **Niñas y niños** [SIN VERIFICAR, el riesgo principal]: no he encontrado en la documentación que MetaHuman haga cuerpos de niño con sus proporciones (la cabeza más grande para el cuerpo). Lo primero que se prueba en el PC es «Unlock Body Ranges» con 110–145 cm. Si no sale bien, el plan B son cuerpos propios de MakeHuman (CC0, los de los retratos, `humano.py`) pasados al esqueleto de Epic: 1–1,5 semanas más.
- **Estaturas de los niños por edad:** propuesta de arte con curvas de crecimiento de hoy un poco más bajas [→ IRIA].

### 2.3 La cara: piel, dientes, cejas y ojos (§2.12)

- **Variedad y familia:** se parte de los preajustes de MetaHuman y se mezclan con su herramienta «Blend». A los hermanos se les mezcla la cara de sus padres, para que en cada casa haya un aire de familia. Es una propuesta de arte [RECONSTRUCCIÓN].
- **Pigmentación** [SIN VERIFICAR en la biblia, §2.7]: la mayoría con pelo castaño u oscuro y ojos oscuros, con algo de variedad, y nunca el «celta» pelirrojo como norma.
- **Piel:**
  - curtida a parches: cara, cuello, antebrazos y pantorrillas más oscuros que lo tapado, con una máscara propia sobre el material de la piel;
  - arrugas del sol desde los 30 y manchas;
  - ojos algo enrojecidos en los mayores;
  - **maquillaje a cero**, sin tatuajes ni pintura.
- **Dientes:** la herramienta de dientes de MetaHuman 5.9 tiene «Worn Down» (gastados), «Receding Gums» (encías retiradas) y «Variation» (documentación de Epic). Con eso se hace la tabla de §2.12 por edad:
  - de 14 a 24, bordes ya algo planos;
  - de 25 a 39, desgaste plano y 0–1 piezas perdidas;
  - de 40 a 54, hasta la dentina y algún hueco;
  - de 55 en adelante, muchas piezas perdidas y la boca hundida;
  - el color amarillento y el sarro, en el material de los dientes [SIN VERIFICAR qué deja cambiar].
  - Las piezas que faltan no tienen control propio: las haría con una máscara en el material, [SIN VERIFICAR] hasta probarlo.
- **Cejas** sin tocar, pobladas o finas, y alguna casi unida.
- **Manos y uñas:** uñas cortas, rotas y con tierra, y callos. En primera persona se ven a 40 cm: pesan más que la cara (U4a).

### 2.4 Pelo y barba

- **Pelo largo en todos y en los dos sexos** (Estrabón III 3, 7).
- **Recogido para trabajar:** trenza, coleta, atado a la frente con una cinta o moño bajo. Suelto en algunos.
- **Cómo es el pelo:** graso y apagado, enredado en las puntas. Canas desde los 30–35 y entradas en algunos hombres mayores. Flequillo, solo en algún niño (Iria, 16-12).
- **Nada de** degradados, rapados, raya perfecta ni casquete.
- **Los peinados largos de la biblioteca de MetaHuman son pocos y de hoy.** Hago **6–8 peinados propios** en Blender, con curvas como en los retratos, que se pasan a pelo de MetaHuman:
  - **pelo de hebras** solo para quien habla de cerca;
  - **tarjetas** para todos los demás (las hace la tubería de *Crowds*, o se generan desde el pelo de hebras).
- **Barba:** de cada 10 hombres adultos, entre 3 y 8 con barba, corta y desigual; algún rasurado mal, con sombra y cortes.
  - Nada de bigote galo con las mejillas rasuradas ni de barba larga trenzada (§2.12).
  - Los jóvenes, sin barba o con barba rala.
- **Hecho en la nube el 27-12** (rama `claude/xoan-peinados`): los 11 peinados que pide el reparto (`atado_atras` y `coleta`, también con entradas; `mono_bajo`, `recogido_bajo_manto`, `trenza`, `suelto`, `suelto_revuelto`, `suelto_sin_cortar` y `flequillo`), las 4 barbas (`corta_desigual`, `rala`, `rasurado_malo` y `sombra_desigual`) y la cinta de lana, ajustada a cada uno de los 3 peinados que la llevan. Todos en **tarjetas** (no hebras), con 3 LOD y texturas propias (`tools/render/pelo_juego.py` → `game/Fuentes/Personas/Pelo`; lámina `docs/capturas/render/peinados.jpg`). Los pone `tools/unreal/pelo_poner.py` desde `metahuman_gente.py`, tras quitar los de serie, como mallas estáticas pegadas al hueso `head`. Sin probar en Unreal: la talla de la cabeza y el punto de enganche están [SIN VERIFICAR] (`tareas-pc.md` §10.6, pasos 5–8). El pelo de hebras para quien habla de cerca (plano D) queda para después.

### 2.5 La ropa: de la biblia, nunca la de serie

- **Prendas** (`indumentaria-y-aspecto.md` §2.2–§2.4, §3 y §2.13):
  - para él, la túnica corta de lana ceñida con cinturón de cuero y el sayo de 1,5–2,5 m prendido con una fíbula de bronce sencilla;
  - para ella, el vestido largo con faja y el manto largo;
  - para niñas y niños, la túnica sin teñir con un cordón;
  - para el invierno y el pastor, fajas de lana en las piernas, capa de piel de oveja con el pelo hacia fuera y gorro de piel atado bajo la barbilla;
  - zapato bajo de cuero atado con correa, o descalzo;
  - **11 piezas en total**.
- **Fiesta:** no es otro traje. Es la misma ropa, limpia, con la prenda de más color, la fíbula y el cordón.
- **Lana propia:** textura hecha en Blender y horneada a 2K, gruesa, áspera y algo peluda, de fibra desigual.
  - Los colores salen de `paleta-300ac.jpg`: los hombres en oscuro; las mujeres en teja, ocre, pardo y algún rojo apagado, desiguales y desteñidos.
  - Remiendos en la ropa de los mayores.
  - La capa de mojado y barro y las vendas de lana parda, como en `demo-unreal.md` §15.1.
- **Encaje en el cuerpo:**
  - se modela en Blender con simulación de tela para la caída y se pesa al esqueleto;
  - MetaHuman 5.6 y siguientes tienen prendas que se adaptan al cuerpo de cada persona [SIN VERIFICAR en 5.9: la página de *Hair and Clothing Controls* no se abre desde la nube]; si no, una variante por talla (3 por prenda);
  - tela simulada en vivo (*Chaos Cloth*) solo en mantos y vestidos largos, y solo cerca de la cámara.
- **Nada de MetaHuman de serie:** ni camisetas, ni pantalones, ni botas, ni capuchas cosidas. La lista de §2.11 de la biblia se pasa en cada captura.
- **Coste:** las 5 prendas provisionales van en el punto 5 de la lista (3 días). Las 11 definitivas, en el 12 (unas 3 semanas).

### 2.6 El presupuesto

**El portátil** (Iris Xe, 2 GB compartidos, DirectX 11, sin Nanite):
- Epic recomienda para MetaHuman Creator una gráfica como la RTX 3070 con 8 GB y 32 GB de memoria (*Hardware Requirements*, 5.9). En el portátil **no se crean ni se juzgan caras**.
- En el juego, todas las personas van como multitud: pelo de tarjetas en calidad baja, LOD bajos, sin correctivos ni física, texturas de 512–1K y sin tela simulada.
- El objetivo allí es que funcione, no que se vea bien (0090).

**El PC del hermano** (RX 7600 de 8 GB y 16 GB de memoria):
- **Crear:** se puede con la gráfica, pero la memoria está por debajo de los 32 GB que pide Epic. Se crea una persona cada vez, con el editor solo, en el ensamblado «UE Optimized» y texturas de 2K, no de 8K. Los 16 GB más de la compra pendiente (pregunta 41) lo harían cómodo.
- **Plano B** (la croa a pie, las 28 personas): LOD 1–3 con pelo de tarjetas.
- **Plano D:** 2 caras de cerca, con LOD0 y pelo de hebras solo en quien habla (`demo-unreal.md` §15.1).
- **Lo que propongo para la gente** (lo fija Antía y se mide en U2b): **≤ 1,5 GB de memoria de vídeo** de los 7 de la escena y **≤ 6 ms de gráfica** en los planos B y D.
- **Disco:** se mide con la primera persona, porque no he encontrado la cifra. El SSD de 1 TB lo hace holgado.

### 2.7 Quién hace qué

**Hecho en la nube el 27-12** (rama `claude/xoan-fab-montar`): `reparto.json` con las 36 fichas, escrito por `tools/render/reparto_personas.py` con las reglas de Iria de §2.11 y §3.1–§3.3 (que comprueba `tools/unreal/metahuman_gente.py --comprobar` y `validar_unreal.py`); el guion del editor `tools/unreal/metahuman_gente.py` con su lanzador `metahuman.ps1 -Solo N`, sobre la API de Python de MetaHuman Creator 5.8–5.9 (página de Epic leída el 27-12: coeficientes de la cara, `head_model_settings.teeth`, `skin_settings`, `makeup_settings`, `build_meta_human`); y la lámina `docs/capturas/render/reparto-36.jpg` (figuras planas a escala, no caras). Sin probar hasta el PC: los nombres de los campos de piel, dientes y maquillaje que la página no da, y si el cuerpo acepta alturas de niño.

**Nube (Xoán):**
- `game/Fuentes/Personas/reparto.json`, con las 36 fichas de §2.1–§2.4: edad, sexo, estatura, complexión, pelo, barba, dientes, piel y prendas, con la certeza de cada cosa;
- la ropa y los peinados en Blender, en FBX y Alembic;
- la lana;
- una lámina de las 36 para Iria y el director;
- el guion de Python del editor que crea las 36 desde el reparto. MetaHuman 5.9 se maneja entero por Python (notas de la 5.9 y *Python Scripting for MetaHuman Creator*). Lo hago en la nube y se prueba en el PC.

**Antía:**
- qué MetaHuman toca a cada persona del núcleo (regla de §2.1);
- los LOD por plano;
- el presupuesto;
- los complementos nuevos en `ENGINE_PLUGINS` de `validar_unreal.py`.

**La sesión del portátil** (`tareas-pc.md` §10.6):
- activa los complementos de MetaHuman y comprueba que el proyecto compila y abre;
- lanza el guion con una persona de prueba, aunque vaya lento;
- prueba que una prenda propia encaja en su cuerpo;
- si MetaHuman Creator no abre en la Iris Xe, lo apunta y lo deja para el hermano;
- no juzga caras.

**El PC del hermano** (sesión de §9, adelantada a U2b): crea y ensambla las 6 primeras y, en U4, las 36. Saca capturas en tres luces (mañana, mediodía nublado y la luz del hogar) y mide.

### 2.8 Lo que necesita los ojos del director

1. **Las 6 primeras caras (U2b):** unos 10 minutos con las capturas, o en el PC del hermano. La pregunta es una: «¿parecen gente de aquí y de su tiempo?».
2. **La ropa provisional sobre la figura (U2a):** un vistazo.
3. **El plano D en el PC del hermano (U4):** las caras de cerca en una charla.

Nada más: las 30 caras restantes y los armarios los revisa Iria por capturas. MetaHuman Creator baja las texturas con la cuenta de Epic que ya está abierta en el lanzador; si pide iniciar sesión, eso sí es suyo.

### 2.9 Riesgos

| Riesgo | Qué pasa | Qué hacemos |
|---|---|---|
| MetaHuman no hace niños con sus proporciones | 9 de 36 sin MetaHuman | Plan B con MakeHuman, 1–1,5 semanas (§2.2) |
| 16 GB de memoria en el PC del hermano | Ensamblar falla o va lento | Una persona cada vez y texturas de 2K; los 16 GB más (pregunta 41) |
| Las prendas adaptables no están o no encajan en 5.9 | Ropa que atraviesa el cuerpo | 3 tallas por prenda, pesadas a mano |
| El pelo largo propio en tarjetas se ve «de cartón» | Peor de lejos | Más tarjetas en el LOD1 y menos gente en hebras |
| El portátil no abre MetaHuman Creator | Todo en el PC del hermano | Ya está previsto: el portátil solo monta |

### 2.10 Lo que pide el visto bueno de Iria [→ IRIA]

1. Las estaturas de niñas y niños por edad (§2.2).
2. La pigmentación y el aire de familia por casa (§2.3).
3. La tabla de dientes por edad llevada a los controles de MetaHuman (§2.3).
4. Los 6–8 peinados: trenza, coleta, cinta y moño, con quién lleva cada uno (§2.4).
5. Cuántos hombres con barba y cómo (§2.4).
6. Las 11 prendas y sus colores por sexo, edad y oficio, también la del forastero (§2.5).
7. Que nada de la biblioteca de MetaHuman (ropa, peinados, maquillaje) entra sin pasar por ella.

### 2.11 Iria, 27-12: dictamen del plan de MetaHuman y de la ropa provisional

**Veredicto: el plan vale con cambios.** No hay nada anacrónico ni sin base en §2.1–§2.5. Cada punto sale de la biblia (`../historia/04-hierro-castreno/indumentaria-y-aspecto.md` §2 y §3), con su certeza. Lo que cambio o concreto va punto por punto, con la numeración de §2.10.

1. **Estatura de niñas y niños. Vale con cambios.**
   - **El dato:** no hay ni un esqueleto castreño infantil ni adulto, así que todo es [RECONSTRUCCIÓN].
   - **La propuesta:** la mediana de las tablas de la OMS (2007) multiplicada por 0,93–0,95. Es la misma rebaja que la de los adultos de la biblia frente a los de hoy (155 y 163 cm). Además, el estirón de la pubertad, uno o dos años más tarde: un chico de 13 parece de 11–12 de hoy. Es lo que se espera en una población con poca comida y mucho trabajo (auxología general [SIN VERIFICAR], no cotejada en una obra concreta).
   - **Las cifras:** sale algo como 108–110 cm a los 6 años, unos 120 a los 8, unos 130 a los 10 y 140–145 a los 13. Eso coincide con el rango de 110–145 cm de §2.2. Las cifras de la OMS están de memoria y hay que cotejarlas antes de fijarlas en `reparto.json`.
   - **El cuerpo:** delgados, nunca rollizos. La cabeza grande para el cuerpo hasta los 8–9 años. Si MetaHuman solo escala un adulto, no vale: plan B.
2. **Pigmentación y aire de familia. Vale.**
   - El aire de familia por casa es una buena [RECONSTRUCCIÓN] de arte.
   - El color sigue [SIN VERIFICAR] (biblia §2.7): mayoría de pelo castaño medio a oscuro y de ojos pardos, alguno castaño claro y ojos claros. Rubios y pelirrojos, como mucho uno o dos entre los 36, nunca agrupados en una casa «celta».
   - Piel del abanico del oeste de Europa, curtida a parches. Ni muy pálida ni oscura.
3. **Dientes. Vale con cambios.**
   - La tabla de §2.3 es la de §2.12 de la biblia.
   - Añado que, de serie, MetaHuman pone los dientes demasiado blancos y alineados: hay que dejar algo de apiñamiento y torsión en los de abajo.
   - Entre los 6 y los 12 años, dentición mixta: huecos y piezas de distinto tamaño.
   - Ningún diente blanco puro en nadie, tampoco en los niños: sin cepillo, los de leche también tienen sarro y manchas [RECONSTRUCCIÓN].
4. **Peinados. Vale.**
   - Trenza, coleta, cinta y moño bajo son [RECONSTRUCCIÓN] sobre Estrabón III 3, 7 (pelo largo; atado a la frente para combatir). La cinta a la frente en el trabajo también es reconstrucción.
   - **Quién lleva cada uno:**
     - ellas: trenza o moño bajo para moler y cocinar;
     - las mayores: el pelo recogido bajo el manto (§3.6);
     - ellos: coleta o atado atrás, y alguno suelto;
     - los jóvenes armados en la fiesta: la cinta a la frente (§3.10);
     - niñas y niños: sueltos y revueltos, y alguna niña con trenza (§3.1); flequillo, como mucho en uno.
   - **Nada de:** rastas, trenzas pegadas al cuero cabelludo, raya en medio perfecta, puntas cortadas rectas ni rapados en los laterales.
5. **Barba. Vale.** De 3 a 8 de cada 10 hombres adultos dentro del 30–80 % de la biblia, que sigue [SIN VERIFICAR]. Barba corta y desigual, algún afeitado malo y los jóvenes con barba rala. Sin bigote galo ni barba trenzada (Diodoro V 28, 3 habla de la Galia).
6. **Las 11 prendas y sus colores. Vale con cambios.**
   - **El manto de ellas es [RECONSTRUCCIÓN]:** el griego de Estrabón no lo nombra (§2.3). Se pone, pero el códice tiene que decirlo.
   - **El color de las mujeres:** el texto no pide ropa apagada (*anthinaí*, «de colores o con dibujo»). Al menos un tercio de las mujeres lleva algo de dibujo sencillo: bandas, cuadros de dos o tres colores o una cenefa en el bajo. Teja, ocre, pardo y rojo apagado como color de fondo, siempre desigual y desteñido.
   - **Azul:** ninguno en el grupo fundador, porque el glasto en Galicia está [SIN VERIFICAR].
   - **Cuentas y adornos:** fíbula de bronce sencilla, de arco y resorte, sin copiar un tipo con nombre, una por adulto. Los niños, sin fíbula. Oro, cero. Cuentas de vidrio, 0–2 collares en todo el grupo (tabla de la biblia).
   - **Lino, ninguno:** ni camisa blanca ni vendas blancas. Vendas de lana parda (§2.13).
   - **Calzado:** zapato bajo de una o dos piezas de cuero atado con correa, sin tacón ni clavos (§2.6).
   - **El forastero (§3.11):** otro dibujo u otro color de paño y una fíbula de forma algo distinta. Si viene de la costa, la cuenta de vidrio azul con «ojos». Nunca un tipo de fíbula con nombre.
   - **Quien forja:** delantal de cuero (§3.7).
   - **Ropa provisional sobre el maniquí (U2a, punto 5): vale.** Túnica y sayo, vestido y manto, y túnica de niño son las formas de la biblia. Tres condiciones:
     - el maniquí con color de piel, no blanco;
     - el sayo, un paño sin capucha cosida, sin cuello y sin forro, prendido con la fíbula;
     - la túnica de niño de lana sin teñir (crudo o pardo grisáceo), hasta la rodilla en ellos y a media pierna en ellas.
7. **La biblioteca de MetaHuman. Confirmado, y es veto.** Nada de serie sin pasar por mí:
   - ni ropa ni calzado;
   - ni peinados ni cejas perfiladas;
   - ni pestañas de maquillaje ni uñas pintadas;
   - ni pendientes, piercings ni tatuajes.
   La lista de §2.11 de la biblia se pasa en cada captura.

**Los niños con MakeHuman (plan B): lo que pido.** Todo es [RECONSTRUCCIÓN] (biblia §2.4, §3.1 y §3.2, y §2.12):
- **Proporciones de niño,** no un adulto escalado.
- **Ropa:** túnica de lana sin teñir ceñida con un cordón; descalzos casi todo el año; en la fiesta, la misma túnica limpia y un cordón de color.
- **Los de 2–5 años:** túnica corta o un paño atado. Las criaturas de pecho, envueltas en paño o piel (§2.1 de arriba).
- **Pelo:** largo, sin cortar y revuelto; alguna niña con trenza.
- **Piel:** arañazos y costras en piernas y brazos, mugre en manos y pies, mejillas rojas en invierno; mocos en invierno, solo de cerca.
- **Lo que no:** amuletos, collares ni fíbulas, de los que no hay ninguna fuente en niños. Tampoco ropa de adulto en pequeño.

**Para el códice:** cuando salga la ficha «Tú», hace falta una entrada «Cómo eran» que diga que la ropa, el pelo, la barba, los dientes y la estatura son reconstrucción, cada cosa con su apoyo. La escribo yo.

### 2.12 Iria, ropa provisional (27-12): dictamen de las seis prendas de Xoán

**Veredicto: apta con cambios. Sin veto.** No hay nada anacrónico. Las seis prendas son las formas de la biblia (`../historia/04-hierro-castreno/indumentaria-y-aspecto.md` §2.2–§2.5) y cumplen las tres condiciones de §2.11: el maniquí con color de piel, el sayo sin capucha, sin cuello y sin forro, y la túnica de niño sin teñir con su largo. Sin azul, sin lino, sin oro, sin botones ni pantalones. Las fichas del manifiesto llevan bien su certeza y dicen que el manto no está en el griego. Puede pasar a `main` como provisional. Los cambios 2 y 3 se hacen antes de la próxima captura de cerca para el director. Los demás pueden esperar a las prendas definitivas.

Lo que pide Xoán, por orden:

1. **El sayo. Vale con un cambio (baja).**
   - Prendido al hombro derecho y abierto en diagonal está bien [RECONSTRUCCIÓN]. Es la forma más corriente de llevar un paño así, porque deja libre el brazo derecho.
   - De frente aún parece una tabla o un poncho cerrado, que cae igual por los dos lados.
   - El cambio: que se vea la abertura del lado derecho, con el brazo y la túnica a la vista desde el hombro, y que el paño caiga en pliegues por la izquierda y la espalda. La fíbula, visible en el hombro.
   - El largo, hasta la rodilla o poco más abajo, vale.
2. **El manto. Vale (sin cambios de forma).**
   - Prendido delante a la altura del pecho, largo y abierto abajo: vale como [RECONSTRUCCIÓN] (biblia §2.3). §3.3 y §2.13 lo dicen «al hombro» para la fiesta, pero las dos maneras valen.
   - Para luego, tu idea es buena: sin manto al trabajar con calor, y sobre la cabeza en las mayores y con lluvia (§2.13, §3.6). En el trabajo, la biblia viste a la mujer sin manto (§3.3), así que la regla debería ser la inversa de hoy: el manto puesto se ve sobre todo con frío, lluvia, de viaje o en la fiesta.
3. **Los dibujos. Valen con cambios (media).**
   - Que la mitad de las mujeres lleven dibujo y que las de una casa tejan igual es una buena [RECONSTRUCCIÓN] y entra en mi «al menos un tercio» de §2.11. Los cuadros tienen apoyo por analogía en los textiles de Hallstatt (biblia §2.5, [SIN VERIFICAR]). Las bandas y la cenefa son lo más sencillo que da un telar de pesas.
   - **Las bandas por todo el vestido** (3,2 cm cada 16 cm, del cuello al bajo) se leen como una camiseta marinera de hoy. El cambio: dos o tres bandas solo en la mitad de abajo o junto al bajo, y quizá una en las mangas.
   - **Los cuadros,** de 10 cm y con mucho contraste en rosado y pardo, se leen como vichy o tartán (biblia §2.11, «ropa de colores saturados» y «tartán»). El cambio: menos contraste entre los dos tonos, unos 5–6 cm, y un hilo algo desigual.
   - **El ocre** (`86784f`), mezclado con el gris de lo gastado, da un verde oliva: se ve en «Vestido: bandas». El verde exige teñir dos veces, con azul y con amarillo, y el azul está [SIN VERIFICAR] (biblia §2.5). El cambio: un ocre más cálido y amarillento, hacia `957040`, que siga pareciendo ocre después del gris.
   - Menor: el comentario de `Dress` dice «six in ten» y `PutOnClothes` usa siete de cada diez. Que digan lo mismo (siete).
4. **Los largos. Valen.** La túnica de él llega por encima de la rodilla (bajo a 61 cm en 180), dentro del «medio muslo a rodilla» de §2.2. El vestido y la túnica de niña llegan a media pierna (§2.3, «tobillo o pantorrilla»; §3.1). La de niño llega a la rodilla (§3.2).
5. **Descalzos. Vale como provisional.**
   - Descalzos es lo esperable en verano, en el trabajo cerca de casa y en los niños casi todo el año (biblia §2.6).
   - No vale para el invierno, para la noche por el monte ni para la salida tras un robo: ahí lo esperable es el zapato bajo de cuero (§2.6; tabla: dos de cada tres calzados en un robo de otoño o invierno).
   - Hasta que esté el zapato, ninguna captura de cerca de invierno o de noche con adultos descalzos. El zapato entra con las prendas definitivas, antes de U4.

**Fuera de la ropa, para Xoán y sin prisa:** el pelo pintado del maniquí da a todos el mismo flequillo recto, y la biblia pide flequillo como mucho en uno (§2.11, punto 4). Se arregla con los peinados de MetaHuman. Y los niños son el adulto escalado, que es el plan B ya conocido.

**Para el códice:** la entrada «Cómo eran» dirá que las seis prendas son reconstrucción, cada una con el apoyo de su ficha del manifiesto.

### 2.13 Iria, el reparto de las 36 (27-12)

He revisado `game/Fuentes/Personas/reparto.json`, `tools/render/reparto_personas.py`, la lámina `docs/capturas/render/reparto-36.jpg` y lo que decide el aspecto en `tools/unreal/metahuman_gente.py` (la comprobación `check`, `blend`, los dientes, el maquillaje y la piel). Lo he comparado con §2.11, §2.12 y §3 y con `../historia/04-hierro-castreno/indumentaria-y-aspecto.md`.

**Veredicto: vale con cambios. Sin veto sobre los datos.** No hay nada anacrónico en las 36 fichas: ni azul, ni lino, ni oro, ni botones, pantalones o capuchas; cada cuota cumple mis reglas. He corregido yo dos cosas (las estaturas de los jóvenes y cuatro edades) en `reparto_personas.py` y he vuelto a generar el JSON y la lámina. **Mantengo el veto de §2.11, punto 7, para las capturas:** ninguna foto de `metahuman_gente.py` se enseña como «la gente» mientras lleve el pelo o la ropa del preajuste (punto 5).

1. **Estaturas de niñas y niños. Cambiado (media).**
   - **Qué fallaba:**
     - las medianas de la OMS siguen de memoria. Desde la nube no se abren `who.int` ni ninguna copia, así que no las he podido cotejar: siguen [SIN VERIFICAR] y van a `tareas-pc.md` §4, punto 32;
     - el método de Xoán, «OMS × 0,94 y el estirón un año más tarde solo dentro de una ventana», daba saltos. La niña pasaba de 134 cm a los 12 años a 156 a los 15 (22 cm en tres años), y quedaba más alta que la media de las mujeres. El chico de 17 medía 166 y solo un hombre le pasaba. Además, todos dejaban de crecer a los 18.
   - **Qué he puesto:** el adulto de la biblia (155 y 163 cm) multiplicado por la fracción de la talla adulta que tiene hoy un niño de su «edad de crecimiento». Esa edad va por detrás de la real: 0 años de retraso a los 6, uno a los 10–11 y año y medio en el estirón. El crecimiento termina más tarde que hoy, a los 18 en ellas y a los 20 en ellos. Cada persona lleva ± 3 %. La OMS da solo la forma de la curva, y así un error de memoria en una cifra mueve poco.
   - **Certeza:** [RECONSTRUCCIÓN]. No hay ni un esqueleto infantil castreño ni del Noroeste prerromano. El retraso es auxología general de poblaciones mal alimentadas (pubertad más tardía, crecimiento más largo) [SIN VERIFICAR en una obra concreta]. La serie más cercana que he encontrado es la de los niños medievales de Leiria (Cardoso y Garcia 2008, *AJPA*, doi:10.1002/ajpa.20910). Según el resumen, el fémur de los niños crece como el de los de Lisboa a principios del s. XX, que eran pobres, y la diferencia solo aparece en la adolescencia. Solo he visto el resumen en el buscador, porque el repositorio está bloqueado: [SIN VERIFICAR], en el mismo punto 32.
   - **Las cifras que salen ahora:**

     | Edad | Ellas | Ellos |
     |---|---|---|
     | 2–4 | 80 (2), 100 (4) | 90 (3) |
     | 6–9 | 109 (6), 120 (8) | 108 (7), 114 (8), 118 (9) |
     | 10–13 | 126 (10), 133 (12) | 128 (11), 135 (13) |
     | 15–17 | 154 (15) | 149 (15), 162 (17) |
     | 19–23 | 152, 160 | 164, 164 |

     Los chicos se quedan más atrás que ellas porque la biblia separa a los adultos por 8 cm y no por los 13 de hoy. Es coherente con la tabla de parámetros y no lo toco.
2. **Estaturas y complexión de los adultos. Vale.** De 20 años en adelante, la media es de 153,8 cm en ellas y 162,4 en ellos, con 10 personas de cada sexo y todos dentro de ± 6 cm (biblia: 155 y 163, López-Costas 2021: 789, menos 2 cm). La complexión baja y fibrosa y la espalda cargada desde los 45, en la pose y no en la malla, valen. Los viejos de 58 y 64 años pierden algo de talla al encorvarse, y eso va en la pose.
3. **Edades de padres e hijos. Cambiado (alta, regla de contenido).** El viejo de la casa B (MH_08) tenía 62 años y su hijo MH_09, 45: habría sido padre a los 17. Tres madres lo eran a los 18 años cumplidos, y eso supone concebir a los 17. El juego solo tiene parejas entre adultos de 18 años o más (`CLAUDE.md` `<contenido>`; `edad_minima_union_*` de `data/demografia.json`).
   - He subido un año o dos a MH_08 (64), MH_10 (39), MH_17 (36) y MH_28 (30). Ninguno cambia de tramo.
   - La comprobación de `metahuman_gente.py` pedía 16 años de diferencia. Ahora pide 19 y dice por qué.
4. **Dientes. Valen.** La tabla cumple §2.12 de la biblia (corregida el 26-12):
   - dentición mixta de 6 a 12 años;
   - bordes algo planos de los 14 a los 24;
   - 0–1 piezas perdidas entre los 25 y los 39, con dos casos de 2, dentro del «3 como mucho»;
   - de 1 a 4 entre los 40 y los 54, y 8–12 en los viejos;
   - siempre amarillentos, con sarro y algo de apiñamiento abajo.
   - **Condición (media):** el guion solo lleva al editor *Worn Down*, *Receding Gums* y *Variation*. El color, el sarro, las piezas que faltan y el apiñamiento se quedan en la ficha hasta que haya material, y mientras tanto MetaHuman los pinta blancos y completos. Hasta entonces, ninguna captura de cerca con la boca abierta se enseña al director.
5. **Pelo y ropa del preajuste: el veto de §2.11, punto 7 (alta para las capturas).** `metahuman_gente.py` duplica Jelena o Jorge y no quita su pelo, su barba ni su ropa. La prueba del 26-12 dice que el pelo «sale bien» (`tareas-pc.md`, U2b), así que viene puesto.
   - **Antes de la primera captura que se enseñe:** quitar el pelo, la barba y la ropa del preajuste. Las cejas pueden quedarse si no están perfiladas.
   - Si la API no deja quitarlos, el registro y el nombre de la foto tienen que decirlo («con pelo de serie: no juzgar»).
   - La prueba técnica del portátil (que el proyecto abre y crea una persona) puede hacerse así.
6. **Pelo, barba, cintas, cuchillo, collar, dibujo y ojos. Valen.**
   - **Pelo:** 30 oscuros, 5 castaño medio y una pelirroja, que no está agrupada en una casa «celta».
   - **Ojos:** 7 de 36 claros, dentro de §3.1.
   - **Flequillo:** uno, en un niño de 7.
   - **Peinados:** ellas con trenza o moño, y las mayores con el pelo bajo el manto.
   - **Barba:** 6 de 8 hombres de 25 años o más con barba corta y desigual, uno rasurado mal y otro con sombra desigual. De 17 a 24, rala.
   - **Cintas:** de lana, en 8 de 24 (6 hombres, más entre los jóvenes).
   - **Cuchillos:** 6 de 12 hombres y 3 de 12 mujeres, primero quien encabeza y las mayores.
   - **Collar de cuentas:** uno.
   - **Dibujo:** 5 de 12 mujeres, con las bandas solo abajo, cuadros de poco contraste y una cenefa.
   - **Ropa:** el sayo, al hombro derecho; el manto, prendido delante y sobre la cabeza desde los 40; la capa y el gorro de piel, en el pastor.
   - **Niños:** sin fíbula, cuchillo ni cinta, y descalzos.
   - Lo que he corregido es menor: la nota de MH_09 decía «rasurado con filo de hierro» como un hecho y ahora lleva [SIN VERIFICAR] (biblia §2.12). El subtítulo de la lámina decía «todo es reconstrucción», pero el color del pelo, de los ojos y de la piel está [SIN VERIFICAR].
7. **Certezas. Valen**, con el texto nuevo de `estatura` en la cabecera. El aire de familia de `blend` (70 % de los padres y 30 % propio) es una buena [RECONSTRUCCIÓN] de arte.
8. **Para Xoán, sin prisa (baja, no es de historia):** con solo dos preajustes, todas las mujeres sin parientes en el reparto salen de la misma cara con un ± 12 %. Cuantos más preajustes, menos aire de clon. Una casa sin vecinos que se parezcan entre sí es lo que pide la pregunta del director («¿parecen gente de aquí?»).

**Para el códice:** la entrada «Cómo eran» explicará que la estatura de los niños es reconstrucción: la de los adultos de A Lanzada con 2 cm menos, y una curva de crecimiento de hoy retrasada.

### 2.14 Iria, peinados y barbas (27-12)

Lámina `docs/capturas/render/peinados.jpg`, `tools/unreal/pelo_poner.py` (`pieces_for`) y `reparto.json`, frente a §2.4, §2.11–§2.13, §3.1 e `indumentaria-y-aspecto.md` §2.7. **Vale con cambios. Sin veto.** Todo sigue siendo [RECONSTRUCCIÓN] sobre Estrabón III 3, 7 (pelo largo en los dos sexos, atado a la frente para combatir); el color, [SIN VERIFICAR]. `pieces_for` reparte bien: siempre un peinado, la barba solo si el reparto la da y la cinta ajustada al peinado; los niños no llevan cinta.

**Peinados**
- **Atado atrás y coleta, con y sin entradas: valen.** Se leen como pelo atado para trabajar, no como casquete. Las entradas, solo en los mayores del reparto (MH_01, 49 años; MH_09, 45), como pide §2.4. Cambio (bajo): por delante el pelo sale demasiado peinado hacia atrás, en franjas paralelas; deja salir dos o tres mechones sueltos en las sienes y la nuca.
- **Moño bajo: vale.** Está en la nuca y no en la coronilla, que es lo que pedía (§2.11: trenza o moño bajo para moler y cocinar). Cambio (bajo): que el moño sea algo menos redondo y apretado, con alguna punta suelta; hoy parece un moño de peluquería.
- **Recogido bajo el manto: vale con cambios.** La pieza es solo lo que asoma: en el juego **nunca sale sin el manto o el paño encima** (§2.11, §3.6 de la biblia). Si alguna escena la deja sin manto, que use el moño bajo. Las sienes: los mechones grises que salen en abanico por delante de la oreja quedan bien como pelo que escapa, pero son demasiado rígidos y paralelos; hazlos menos y más finos.
- **Trenza: vale.** Bien de espaldas. Que el arranque no sea tan alto: mejor desde la nuca.
- **Suelto: vale con cambios (media).** Se ve una raya en medio limpia y recta, y §2.4 pide «nada de raya perfecta». Rómpela: raya torcida o sin raya, con el pelo cayendo a un lado.
- **Suelto revuelto y sin cortar: valen.** Graso, enredado en las puntas; es lo que pide §2.4.
- **Flequillo (niño): vale con cambios (media).** El corte de delante es recto y parejo, como de tijera de hoy. Hazlo desigual, con puntas de distinto largo, como pelo cortado a cuchillo o crecido.

**Barbas**
- **Corta desigual: vale con cambios (baja).** La forma vale (corta, con bigote, sin mejillas afeitadas). Hoy parece estropajo: menos densa en las mejillas altas y más oscura, con el borde irregular.
- **Rala: vale.** Parches en barbilla y bigote, para los de 17–24 (§3.1, punto 2).
- **Rasurado malo y sombra desigual: tienen sentido, pero en la piel (media).** Afeitarse en el Hierro es posible: hay navajas en la Europa de la Edad del Hierro, pero no he leído ninguna publicada del Noroeste, así que sigue [SIN VERIFICAR] (§2.12, nota de MH_09). Mantén las dos (una persona cada una), porque dan variedad y son lo que dice §2.4. Pero como tarjetas se leen como manchas o tiña. Pásalas al material de la piel (mapa de sombra de barba con zonas más largas y alguna marca de corte pequeña, sin sangre) y quita las tarjetas. Si en Unreal la piel no lo admite, deja tarjetas muy cortas y más oscuras que el pelo de la cabeza, nunca claras.

**La cinta de lana (las tres)**
- **Color: vale con cambios (media).** En la lámina la de la coleta sale naranja vivo y la del suelto, rosa. Los colores del reparto están bien (pardo rojizo apagado `#7e4230`, crudo `#b3a68c`, pardo `#6b4f37`…), pero el render los satura. El material debe dar el tono del reparto, mate, sin brillo, con un poco de pelusa de lana. Nada de rojo ni naranja limpios.
- **Altura: vale.** En la frente, más baja detrás, por encima de las orejas.
- **Nudo y puntas: vale con cambios (media).** El nudo detrás vale. Las puntas son dos tiras planas, largas hasta los hombros y rectas, como una cinta de kárate o un pañuelo de hoy. Que cuelguen solo unos 5–10 cm, más estrechas, con el extremo deshilachado o con un nudo, y que no sean del todo planas: un cordón o una tira tejida tiene grosor. No tengo paralelo publicado de cómo eran las puntas: [RECONSTRUCCIÓN] sobre la cinta de lana de la biblia (§2.7).

**Para el códice:** «Peinados y barbas: reconstrucción. Estrabón dice que llevaban el pelo largo y que se lo ataban a la frente para combatir; cómo se lo recogían a diario y cómo se afeitaban no lo sabemos.»

### 2.15 Iria, las escenas de lo que pasa (28-12)

Lámina `docs/capturas/render/escenas-se-ve.png` (0100, 69 a). **Vale con cambios. Sin veto.** Nada de la lámina es anacrónico; todo es [RECONSTRUCCIÓN], porque ni la arqueología ni las fuentes clásicas describen estas escenas.

**Las cinco preguntas**
1. **Haz: vencejo, y lo que dé el monte.** [RECONSTRUCCIÓN] Atar con una vara verde retorcida (sauce, avellano) no pide nada hecho antes y es lo que se ha usado siempre en el campo; la cuerda de fibra existía, pero es un bien trabajado que no se gasta en leña. La madera, mezclada: roble sobre todo, con abedul (corteza blanca), aliso y brezo, que son los árboles que dan los análisis de polen y carbón del Noroeste en el Hierro ([CONSENSO] en lo general; la proporción en cada sitio, sin cifra). A la espalda, con correa: vale.
2. **El grano prestado: cesto tapado, y lo lleva quien recibe.** [RECONSTRUCCIÓN] El grano se guardaba en vasijas y en la casa ([CONSENSO]: grano carbonizado en recipientes en varios castros), pero para llevarlo de casa a casa la vasija pesa y se rompe: cesto o saco. Me quedo con el cesto tapado de la lámina. Lo lleva la casa que pide: va a buscarlo, que es como funciona la ayuda en el juego (pide la casa en rojo).
3. **La partida: palo y lanza, alguna jabalina.** La lanza es el arma más común en los castros (puntas de hierro en muchos yacimientos, [CONSENSO]); Estrabón (III 3, 6) da jabalinas y lanzas a los lusitanos y montañeses, leído con cuidado porque escribe desde Roma. Para ir tras unos ladrones de ganado: la mayoría con lanza, alguno con palo de pastor y uno o dos con jabalinas. Nada de espadas ni escudos grandes en esta escena.
4. **Asamblea: de pie, en corro, habla quien da un paso.** [RECONSTRUCCIÓN] No hay fuente de cómo se reunía un castro. De pie se lee mejor y es una reunión corta; quien habla se adelanta un paso dentro del corro y vuelve a su sitio (no uno fijo en medio, que daría un jefe que no tenemos). Las viudas que encabezan una casa **entran** en el corro: es la regla del juego (0030), y la «ginecocracia» de Estrabón (III 4, 18) es [DEBATIDO], así que no la exageres: una o dos mujeres entre los cabezas, sin destacar.
5. **El frío: las dos, según dónde.** Las casas castreñas tienen hogar en el suelo y en algunas un banco corrido de piedra pegado a la pared ([CONSENSO] el hogar; el banco, en varias casas, [SIN VERIFICAR] cuáles). Dentro: sentados en el banco o en el suelo, de cara al hogar. Fuera: en cuclillas, como la lámina.

**Las piezas**
- 1 y 11 `SM_Haz_Lena`: **vale con cambios (media).** Hoy son tarugos hendidos iguales, de leñera. Lo que se trae del monte son ramas y troncos finos de varios gruesos, algunos con corteza clara de abedul y alguna punta torcida. Ataduras de vencejo (dos vueltas, nudo retorcido), no correas de cuero.
- 2 y 12 `SM_Cesto_Espalda_Lleno`: **vale.** El paño, de lino o lana cruda, sin color vivo.
- 3: **vale.**
- 4 y 5 leñeras: **valen.** Hendir con cuña y hacha es correcto; la testa clara también. La idea de la testa que agrisa, bien.
- 6 `hablar_manos` y 7 `escuchar`: **valen.** Que los brazos de quien habla no pasen de los hombros: gesto sobrio.
- 8 `encogido`: **vale.**
- 9 `manos_fuego`: **vale con cambios (baja).** El hogar de piedras redondas en anillo es de acampada. En el castro, el hogar es una placa de barro o de lajas en el suelo, a ras, a veces con borde de piedras planas.
- 10 `andar_palo`: **vale.** Valdrá igual con lanza en la mano (pregunta 3).

**Para el códice:** «Cómo se reunían, se prestaban el grano o salían tras un robo no lo sabemos: lo que ves es una reconstrucción con lo que dejó la arqueología (hogares, bancos, puntas de lanza, grano guardado).»

### 2.16 Iria, frases de la Crónica (28-12)

Frases nuevas de la maqueta `docs/capturas/maqueta/cronica-eco.png` (decisión 0102). Criterio: que no digan más que el texto entero del núcleo, que no nombren a quien el castro no sabe (los ladrones son «ellos») y castellano sobrio (0020 §5). Ningún veto: no hay anacronismos. Dos cambios.

| Frase de la maqueta | Lo que debe decir |
|---|---|
| Lo importante | Bien. |
| Día a día | Bien. |
| Ir allí | Bien. |
| lo que pediste tú | Bien. |
| Se llevan la vaca de Vecius | Bien. |
| acabado: sin la vaca | Bien. |
| Se la llevan sin que nadie lo oiga. Con la lluvia, no hay huellas. | Bien (no dice quién: correcto mientras no se sepa). |
| Reburrus y Vecius salen tras ellos. | Bien. |
| Llegan tarde y vuelven sin la vaca. | Bien. |
| Alguien vela cada noche. | Bien. |
| Los de Boutius racionan | Bien. |
| y tiran de la bellota, por si no llegan a la siega | **Cambio:** «y comen bellota, por si no llegan a la siega» (más sobrio; «tirar de» es coloquial de hoy). |
| Catarro en cuatro: Vereus y Comea, con calentura; Burnus y Alluquius. | **Cambio:** «Cuatro con catarro: Vereus y Comea, con calentura; Burnus y Alluquius.» («en cuatro» se lee mal sin sustantivo). |
| Cuatro casas duermen ya en abrigo: Burnus, Boutius, Alluquius y Veroblius. | Bien. |
| Vereus vuelve de cazar con poco. Cuenta: «Un roble grande caído junto al camino». | Bien. |
| Reburrus vuelve de recoger: «Tierra hozada por los jabalíes bajo los robles». | Bien. |
| Trueque: Boutius da una oveja a Veroblius por unos 20 kg de grano. | Bien (los kg son del jugador, como en la despensa; «unos» deja la cifra aproximada). |
| Zona de leña en el robledal de la vaguada. | Bien. |
| Meta del año: techo para todas las casas. | Bien. |
| Las nueve cabañas ya tienen sitio. | Bien. |
| El cercado de Vecius | Bien. |
| La leña del robledal de la vaguada ya llega a las casas. | Bien. |
| Mañana de asamblea: las casas votan la meta del año. | Bien. |

Las preguntas de las escenas (leña, asamblea, préstamo, robo) siguen respondidas en §2.15; las cuatro escenas son [RECONSTRUCCIÓN] y el códice debe decirlo.
**Hecho por Xoán (28-12, rama `claude/xoan-escenas-2`):** `SM_Haz_Lena` rehecho (3 LOD): ramas y troncos finos de 1–9 cm de cinco gruesos, roble con algo de abedul (slot nuevo `abedul`, corteza clara), puntas torcidas en las finas y dos vencejos de dos vueltas con nudo retorcido; la correa de cargar se queda. El hogar de la escena del frío y el de los interiores (`SM_Int_Lar_Dia`, `SM_Int_Lar_Noche`) son ahora una placa de barro a ras con borde de lajas planas, sin anillo de piedras redondas. Lámina rehecha.

**Para Antía y el portátil (gestos y figurantes de estas escenas):**
- **La partida del robo:** la mayoría con lanza en la mano (`andar_palo` sirve igual), alguno con palo de pastor y uno o dos con jabalinas. Nada de espadas ni escudos grandes.
- **La asamblea:** de pie, en corro; quien habla da un paso dentro y vuelve a su sitio (no hay sitio fijo en medio). Una o dos mujeres entre los cabezas (viudas que encabezan casa, 0030), sin destacar. Los brazos de `hablar_manos` no pasan de los hombros.
- **El frío:** dentro, sentados en el banco corrido o en el suelo, de cara al hogar; fuera, en cuclillas con las palmas al fuego (`manos_fuego`) o encogidos (`encogido`).
- **Códice:** la frase de Iria de arriba, tal cual.

## 3. Iria, el arte del portátil (27-12)

**Para la sesión del portátil.** He revisado la rama `claude/pc-portatil` hasta `b8bb67e`: las seis láminas de `docs/capturas/unreal/` (`caras`, `ropa`, `xesta`, `hilar-y-recoger`, `monte-y-suelo` y `arboles-estaciones`), las notas de `tareas-pc.md`, `LethesPerson.cpp` (`Dress`, `PutOn`, `WearKnife`), `ropa_crear.py`, `gestos.json`, `estaciones_arboles.json` y `colores_juego.json`.

**Veredicto: vale con cambios. Sin veto.** No hay nada anacrónico: ni oro, ni azul, ni lino, ni botones, pantalones o capuchas, ni plantas que no estuvieran (eucalipto, pino en hilera, castaño). Todo lo nuevo es [RECONSTRUCCIÓN] con apoyo en la biblia, y así debe decirlo cada archivo. Los cambios van por cosa, con su gravedad. Los de gravedad media se hacen antes de enseñarle una captura de cerca al director. Los de gravedad baja pueden esperar a MetaHuman o a las prendas definitivas.

Las tablas de `estaciones_arboles.json` y de `colores_juego.json` («estaciones») quedan revisadas con lo que pide este apartado: cambia su «Revisión de Iria pendiente» por «revisado por Iria el 27-12 (demo-arte.md §3)».

### 3.1 Caras, pelo, barbas y cintas: vale con cambios

- **Vale:**
  - una cara para cada persona, siempre la misma;
  - las arrugas desde los 26 años y las canas desde los 33. Encaja con «canas desde los 30–35» de §2.4;
  - la piel curtida. Los tres tonos de `Skin` están dentro del abanico de §2.11, punto 2;
  - los ojos: 68 % pardos, 14 % avellana y 18 % grises o azules, una mayoría oscura con alguno claro (§2.11, punto 2, [SIN VERIFICAR]). La chica de ojos claros de la lámina entra en ese 18 %;
  - el pelo: 85 % oscuro, 12 % castaño medio y 3 % rojizo. El rojizo da uno de cada 36, dentro de mi «uno o dos como mucho»;
  - la barba en dos de cada tres hombres desde los 19, con su bigote y sin el bigote galo sobre mejillas afeitadas, dentro del 30–80 % de la biblia ([SIN VERIFICAR]).
- **Cambios:**
  1. **La cinta de la frente, de lana y no de cuero (media).** La biblia la pide de lana o un cordón de lana (`indumentaria-y-aspecto.md` §2.7: cinta y peine en la capa de Huldremose, *ref.*). Una cinta de cuero se lee como el «bárbaro» de cine. Pon a `Band` el color de una lana (cruda, parda o un teñido de `Dyed`), no el `Leather`. La proporción de uno de cada tres adultos vale como [RECONSTRUCCIÓN]. Pon más cintas entre los hombres jóvenes, porque Estrabón (III 3, 7) dice que se atan el pelo a la frente «antes de combatir».
  2. **La sombra de afeitado (baja).** Hoy la llevan todos los hombres sin barba desde los 17, igual de uniforme, como si todos se afeitaran cada mañana. Pide dos cambios:
     - de 17 a 24 años, barba rala a parches en vez de afeitado (§2.4: «los jóvenes, sin barba o con barba rala»);
     - en los mayores sin barba, la sombra desigual, con alguna zona más larga (§2.4: «algún rasurado mal»).
     No hay navaja de afeitar publicada del Noroeste que yo haya leído: [SIN VERIFICAR].
  3. **El pelo (baja; se arregla con MetaHuman).** Aún se lee como un casquete oscuro pegado al cráneo, con raya en medio en las mujeres (lámina `ropa`, centro). La biblia pide nada de casquete ni de raya perfecta (§2.4 y §2.11, punto 4). Con los mechones del último retoque ha mejorado. No hace falta más hasta los peinados propios.

### 3.2 Ropa, manto y fíbula: vale con cambios

- **Vale:**
  - túnica corta con cinto, vestido largo y manto en los adultos; los niños con túnica y sin manto;
  - el manto fuera cuando se lleva el cesto a la espalda;
  - los colores de `Wool` y `Dyed` (la paleta, sin azul ni verde);
  - el zapato bajo pardo de la lámina `hilar`;
  - **la fíbula: vale.** Es un arco de bronce sencillo con su resorte, sin copiar ningún tipo, una por adulto y ninguna en los niños, como pide §2.11, punto 6. Que vaya inclinada está bien. Que nunca copie un tipo con nombre (Sabroso, Santa Luzia, transmontana o de largo travesaño), porque esos tipos tienen una fecha discutida y siguen en niveles romanos (Peña Santos 1992: 384–385, *leído*).
- **Cambios:**
  1. **El sayo de él, prendido al hombro derecho (media).** En la lámina `caras`, los dos hombres llevan la fíbula en el centro del pecho y el paño cae igual por los dos lados, como una capa de hoy. La biblia y mi §2.12, punto 1, lo piden al hombro derecho y abierto en diagonal, con el brazo derecho libre y la túnica a la vista por ese lado. Así se distingue además del manto de ella, que sí va prendido delante, en el pecho (§2.12, punto 2). En la lámina `ropa`, arriba a la izquierda, ya se ve casi así: esa es la buena.
  2. **El manto puesto siempre (diseño; para Roi y Breogán).** Hoy todo adulto lleva el manto o el sayo también trabajando, a mediodía y en la croa. La biblia viste el trabajo sin él: ella hilando o moliendo sin manto (§3.3) y él con el sayo doblado al borde del campo (§3.4). La regla debería ser la inversa (§2.12, punto 2): se lo ponen con frío o lluvia, de viaje, de noche y en la fiesta. No es anacronismo, sino la escena del trabajo que pinta la biblia. Lo decide Roi; lo apunto para que no se olvide.
  3. **La cenefa (baja).** En el portátil, uno de cada cinco vestidos lleva cenefa. Mi suelo es «al menos un tercio con algo de dibujo» (§2.11, punto 6). Al juntar con la ropa de Xoán, que manden los dibujos de Xoán ya corregidos en §2.12, punto 3 (bandas solo abajo, cuadros de poco contraste, ocre `957040`), no la cenefa sola del portátil.
  4. **El manto gris de ella (baja).** El gris `736e66` es lana gris natural y vale. Bajo el cielo se lee azulado (lámina `caras`, la tercera). Dale un punto más cálido, hacia `756c60`, para que nadie lo tome por azul, que en el grupo fundador no hay (§2.11).

### 3.3 El cuchillo en su vaina: vale con cambios

- **Vale:** un cuchillo de hierro en su vaina de cuero colgada del cinturón es lo que pide la biblia (`decoracion-y-objetos-personales.md` §2.7: «el cuchillo en su vaina de cuero y, en el trabajo, la hoz»). En Alto do Castro hay dos filos de hierro «de hoz o cuchillo» (Cobas y Parcero 2006: 68–71, en `../historia/castros/alto-do-castro.md` §4). Que no se lleve el puñal, que es de quien lo tiene y para la fiesta, está bien.
- **Cambios:**
  1. **La forma y el color (media).** En la lámina `caras`, lo que asoma del cinto se lee como una estaca clara de madera que sube hasta el pecho. La biblia da una hoja de 10–15 cm y un cuchillo de 15–25 cm entero (`decoracion…` §2.7, tabla de pesos). Lo que debe verse:
     - una vaina de cuero pardo oscuro, como `Leather`, que cubra la hoja entera;
     - una cacha corta, de madera o asta parda y gastada, que asome unos 8–10 cm;
     - colgada casi vertical o algo inclinada hacia delante, nunca más arriba del cinto que la propia cacha;
     - sin remaches brillantes, guarda ni pomo (§2.7, «En primera persona»).
  2. **Cuántos lo llevan (baja).** Siete de cada diez hombres y una de cada tres mujeres es más de lo que dice la biblia: «a veces una bolsa al cinto y un cuchillo» y las herramientas de metal «pocas por casa» (`decoracion…` §1 y §2.7; `indumentaria` §5.2). Baja a **la mitad de los hombres y una de cada cuatro mujeres**, y que lo lleve antes la persona que encabeza la casa y las mujeres mayores (la que cura lleva «un cuchillo pequeño», `indumentaria` §3). Es [RECONSTRUCCIÓN] y así debe decirlo el comentario de `LethesPerson.cpp`.

### 3.4 La xesta: vale (es la retama), con un cambio de nombre

- **Qué es.** *Xesta* es el nombre gallego de las retamas o escobas de flor amarilla, sobre todo *Cytisus scoparius* y *C. striatus*. Son matas de 1–3 m, de varas verdes, erguidas y casi sin hoja, verdes todo el año y con flor amarilla en primavera. La biblia las pone en el monte con el tojo y el brezo (`biblia-visual.md`, punto 6 y tabla del monte). En el carbón de Castrolandín salen leguminosas leñosas, «xestas y toxos» (Martín Seijo 2008, en `../historia/castros/castrolandin.md`, [SIN VERIFICAR] por lo pequeño de la muestra).
- **Vale:**
  - el haz de varas verdes que se abren desde el pie;
  - verde todo el año;
  - la flor de abril a junio con el máximo en mayo, como en `biblia-visual.md` §3.2, tabla de primavera.
- **Cambios:**
  1. **El nombre que ve el jugador (media).** En el juego se habla en castellano (decisión 0020 §5; `../historia/paleoambiente.md`, nombres de las plantas): se dice **retama**, nunca «xesta». El identificador interno `xesta` puede quedarse. Ningún rótulo, ficha ni texto a la vista puede decir «xesta» ni «toxo».
  2. **La forma (baja).** Que las varas suban más erguidas, más altas que anchas, para que de lejos no sea una bola como el tojo.

### 3.5 Tojo, brezo y brecina: valen, con un cambio de nombre

- **El tojo: vale.** La flor dura de finales de octubre a principios de junio, con el máximo en febrero (día 45 ± 115). Es lo que pide la biblia: «desde el otoño, con el máximo a finales del invierno» (`biblia-visual.md` §3.2). En marzo, el tojo en flor está bien (`../historia/castros/alto-do-castro.md`, «Tojo en flor en marzo, sí»). Si algún día se quiere afinar: *Ulex gallii* y *U. minor* florecen a finales del verano y en otoño (matiz de `biblia-visual.md` §3.2, [SIN VERIFICAR]). Unas pocas matas con algo de flor en septiembre lo dirían.
- **El brezo: vale.** Flor morada de abril a principios de octubre, con el máximo a primeros de julio, entre *Erica australis* (primavera) y *E. cinerea* (verano). El color apagado `[126, 82, 106]` está bien; en la lámina sale algo más rosa por la luz, pero no hace falta tocarlo.
- **La brecina (`queiroga`): vale la planta, cambia el identificador (baja).** Por las notas, la mata que florece a finales del verano es la brecina, *Calluna vulgaris*. En gallego, «queiroga» se dice sobre todo de otro brezo (*Erica umbellata*, de flor en primavera) y, según la zona, también de la *Calluna*. Esto lo digo [SIN VERIFICAR], de botánica general. Para no confundir, renombra el identificador a `brecina` y anota «*Calluna vulgaris*» en la descripción. Su flor, mejor de agosto a octubre: día 245 ± 45 en vez de 235 ± 55.

### 3.6 Hojarasca, suelo y árboles por estación: vale con cambios

- **La hojarasca parda: vale** bajo el robledal y en los bordes del bosque, con los tonos más pardos de noviembre a febrero. En el monte abierto, lo pardo de invierno no es hoja de roble, sino hierba seca, helecho seco rojizo y brezo. Así lo tiene la capa `brezal`, y vale.
- **La hierba del pasto y de la croa, más verde de noviembre a junio (media).** Es coherencia de zona, no anacronismo. En las láminas `ropa`, `hilar` y `arboles-estaciones` (20 de marzo), el pasto se ve beis y seco, como la Meseta o el sur en verano. En la Galicia atlántica, con lluvia de otoño a primavera, el pasto está verde en invierno y en primavera; en el bajo Miño se agosta algo solo en julio y agosto, y no siempre (`biblia-visual.md` §3.2: «musgo verde intenso» en invierno; `../historia/paleoambiente.md`, clima). En `colores_juego.json` → `estaciones.hierba`, los tonos de los días 295, 25 y 110 tienen el verde apenas por encima del rojo (`[72, 76, 42]`). Que el verde mande claramente, hacia `[58, 84, 38]` / `[84, 104, 52]`, y que el del día 225 (agosto), más pajizo, se quede como está. Lo pisado de la croa puede seguir siendo tierra.
- **Los árboles: valen.** En marzo, robles pelados; el avellano, el aliso y el saúco brotan antes; en mayo, verde claro; en noviembre, pardo. Las fechas son las de `biblia-visual.md` §3.2. Dos retoques de gravedad baja:
  1. **La hoja seca que se queda.** La biblia dice «robles pelados o con hoja seca parda pegada» en invierno: los robles jóvenes y el rebollo guardan la hoja seca hasta la primavera. Pon a `roble` un `queda` de 0,15–0,25, para que algunos conserven hoja parda en invierno.
  2. **El otoño, menos naranja.** En la cuarta lámina, el robledal de noviembre sale naranja vivo. El roble carballo amarillea hacia un pardo ocre apagado. El tono de `seca` vale; baja la saturación del tramo de transición o de la luz de esa vista.

### 3.7 Los gestos de hilar y de recoger: valen, con un cambio cada uno

- **Hilar de pie con el huso colgando: vale.** Es [RECONSTRUCCIÓN] sobre las fusayolas halladas, y la biblia la pinta hilando «a la puerta de casa o andando» (`indumentaria` §2.2 y §3.3).
  1. **Falta el copo de lana (media), como ya decís.** Pon un copo de lana cruda en la mano izquierda, o atado a una rueca corta de madera bajo el brazo izquierdo (§3.3: «la rueca o el copo de lana bajo el brazo»), con la hebra bajando hasta el huso. Sin copo, el gesto se lee como alguien que balancea un péndulo.
  2. **Quién hila en la lámina (baja).** La lámina enseña a un hombre con barba. Como prueba del gesto vale; en el núcleo hilan casi solo ellas (`actividades.json`, `hilar_tejer`: mujer 1, hombre 0,05). La lámina para el director, con una mujer o una niña.
- **Recoger del suelo, en cuclillas y al cesto: vale.** Es lo que pide la biblia para la bellota y los frutos (`indumentaria` §3.1: «recoge bellotas o leña menuda en un cesto»).
  1. **El cesto (media).** En la lámina parece un cubo gris con asa de alambre. Tiene que verse un cesto de varas: pardo pajizo, con la trama del tejido visible, el borde rematado y el asa de una vara gruesa doblada, nunca fina ni metálica (`decoracion…` §2.7: «cubo» en la columna de lo que no; `indumentaria` §5, cestería de mimbre, junco y avellano).

### 3.8 Fuera de lo pedido (para Xoán, sin prisa)

- En la lámina `ropa`, abajo, hay animales claros con cuernos o astas entre las cabañas, y uno saltando. Si son cabras u ovejas, que se lean como tales. Un ciervo dentro de la croa sería un error de comportamiento, no de época.

### 3.9 Para el códice

La entrada «Cómo eran», que escribo yo, dirá:
- que la cara, el pelo, la barba, la cinta, la fíbula sin tipo y el cuchillo al cinto son reconstrucción, cada cosa con su apoyo de arriba;
- que las plantas y su calendario son los de hoy en Galicia, aplicados a un monte del 300 a. C. cuyo polen da robledal aclarado con brezo y gramíneas (Alto do Castro, `../historia/castros/alto-do-castro.md`).
