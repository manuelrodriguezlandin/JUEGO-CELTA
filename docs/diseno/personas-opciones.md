# Personas y ciclo de vida · Opciones para decidir (borrador para la ronda 3)

_Preparación de H1.1. **Nada de esto está decidido**: son las opciones que el estudio propone, con su base histórica y lo que hacen otros juegos, para que el director elija. Cuando responda, las decisiones pasan a `docs/decisiones/` y este borrador se convierte en el documento de diseño `personas.md`._

**Qué hay ya en el núcleo (provisional, ADR 0007):** una demografía de fondo (tabla de vida, parejas, partos, viudez) que reproduce los números de la biblia: con 20 partidas distintas, las 20 quedan dentro de todos los rangos (`docs/informes/simulacion.html`). Las reglas de parejas son las mínimas y se sustituirán por lo que se decida aquí.

**Actualización del 9-12-2026 ([ADR 0008](../decisiones/0008-ronda-2-prototipo-y-directrices.md)).** El director ya ha decidido §3 (oficios y aprendizaje), §5 (crisis y calibración) y parte de §6 (medicina), y ha pedido dos temas nuevos (§8 y §9). La ronda 3 que queda está en `docs/decisiones/pendientes.md`.

**Actualización del 10-12-2026 ([ADR 0009](../decisiones/0009-rondas-3-y-4-personas-castrolandin-y-alimentos.md)).** Ronda 3 respondida: §1 c (ampliable), §2 c (ampliable), §4 b, §8 a y §9 a, con maestría en los oficios. Como el director no dijo otra cosa, §6 (salud) y §7 (relaciones) siguen la opción ★. Este borrador pasa a ser la base del documento de diseño `personas.md` (H1.1).

**Cómo leer las opciones:** ★ marca la recomendación del estudio. "Referencias" son juegos que el director puede conocer, para hacerse una idea; no se copia nada de ellos.

---

## 1. Necesidades: qué mueve a cada persona

**Base histórica.** Las necesidades biológicas son universales: comida, descanso, calor y salud. Las sociales del Hierro se apoyan en las fuentes y en la arqueología, y el grado de certeza de cada una aparece en los documentos de la biblia:
- **Pertenencia y parentesco:** unidades domésticas y *castella* (`sociedad-y-demografia.md` §1).
- **Prestigio:** torques y banquetes (`economia-dieta-y-calendario.md`; Estrabón III 3, 7).
- **Lo sagrado:** ofrendas, saunas y cultos locales (`guerra-creencias-y-comercio.md` §3).

| Opción | Qué es | Pros | Contras |
|---|---|---|---|
| **a)** Pocas y básicas | Comida, descanso, abrigo y salud. Referencias: *Banished*, *Manor Lords*, que piensan sobre todo en familias. | Fácil de leer y de equilibrar. | Personas planas, que no "hacen lo que haría un ser humano de su tiempo". |
| **b)** Muchas, al estilo de *RimWorld* o *Los Sims* | Hambre, sueño, comodidad, belleza, ocio, compañía… | Mucha vida en pantalla. | Riesgo de anacronismo (el "ocio" moderno) y de micromanejo. |
| **c) ★** Básicas + sociales de su época | Las 4 básicas más 3 sociales: **pertenencia** (familia y castro), **prestigio** (honor, regalos, banquetes) y **lo sagrado** (ritos y ofrendas). | Explica conductas históricas: cooperar con los tuyos, competir por prestigio, acudir a los ritos. Se puede justificar en el códice. | Algo más de trabajo de equilibrio. |

## 2. Emociones y personalidad

**Base histórica.** No hay fuentes sobre la personalidad de nadie de la Edad del Hierro. La psicología humana básica es universal, así que esto es **[RECONSTRUCCIÓN]** por definición, y el códice lo dirá. Lo que sí es de época son los **motivos** de las emociones: el duelo por los hijos (mortalidad infantil del 30 %), el miedo a las incursiones y la vergüenza o el honor ante la comunidad.

| Opción | Qué es | Pros | Contras |
|---|---|---|---|
| **a)** Un solo "ánimo" con causas | Un valor de ánimo que sube y baja por motivos que se ven ("ha muerto su hijo", "buena cosecha"). Referencia: *RimWorld*. | Muy legible. | Pobre para conflictos (la ira y el miedo no son lo mismo). |
| **b)** Varias emociones con duración | Miedo, pena, ira, alegría y vergüenza, cada una con su intensidad y su olvido. | Realista. | Difícil de leer y de equilibrar. |
| **c) ★** Ánimo + emociones fuertes ligadas a sucesos | Ánimo general para el día a día, más emociones intensas y duraderas que nacen de sucesos (duelo, miedo tras un ataque, ira por una ofensa) y que explican decisiones ("se marchó del castro tras perder a su familia"). | Legible y a la vez profundo; cada conducta se puede trazar en el registro de sucesos (criterio de H1.6). | — |

**Personalidad:**
- a) Unos pocos rasgos visibles (valiente, generoso, rencoroso…), como en *Crusader Kings*.
- b) Cinco ejes continuos (el modelo psicológico de los "cinco grandes"), invisibles.
- **c) ★** Cinco ejes internos para el cálculo y 2–3 rasgos visibles derivados de ellos, para que el jugador entienda a cada persona.

## 3. Habilidades, oficios y aprendizaje

**Base histórica.** La especialización es limitada y doméstica en la mayoría de los castros. Hay oficios con saber técnico: herrería, orfebrería, cantería y alfarería, para la que el torno llega tarde (`economia-dieta-y-calendario.md` §9; `arquitectura-y-yacimientos.md`). El reparto por sexo y edad depende de la pregunta 4 de la ronda 2. **[RECONSTRUCCIÓN]** El oficio se aprendería en la familia y junto a quien lo domina.

| Opción | Qué es | Pros | Contras |
|---|---|---|---|
| **a)** Habilidades amplias que suben con la práctica | Unas 10–12: labranza, ganado, cantería, carpintería, metal, tejido, cerámica, caza y pesca, guerra, curar, ritual y trato social. Bajan despacio si no se usan. | Clara y suficiente para que la calidad de las herramientas dependa de quien las hace (visión). | Sin transmisión del saber. |
| **b)** Muy finas, al estilo de *Dwarf Fortress* | Decenas de habilidades. | Máximo detalle. | Ilegible para el jugador; mucho dato inventado. |
| **c) ★** Amplias + aprendizaje con maestro | Como (a), y además se aprende mucho más rápido junto a alguien experto (padre, madre, pariente). Los saberes raros pueden perderse si muere quien los tenía. | Da peso a la familia y a los ancianos; crea historias ("murió el último herrero"). | Algo más de simulación. |

**Decidido (0008):** c, ampliado por el director. Cada persona hace los oficios que le corresponden por sus **capacidades** y por las **necesidades del castro**, y el saber se transmite de generación en generación según la lógica del castro: a un hijo o hija, a un pariente o a quien sea más apto. Cuánto interviene el jugador: §8.

## 4. Parejas, familia y residencia

**Base histórica.**
- Estrabón dice que los montañeses "se casan como los griegos" (III 3, 7) **[CONSENSO sobre el texto]**. Lo más sencillo es leerlo como pareja estable y monógama.
- Sobre los **cántabros** dice que las hijas heredan y casan a sus hermanos (III 4, 18). Es un tópico de inversión de roles y su aplicación a Gallaecia está **[DEBATIDO]**.
- La residencia tras el matrimonio (con la familia de él, con la de ella o casa nueva) **no se conoce** **[RECONSTRUCCIÓN]** (`sociedad-y-demografia.md` §3).
- Edades: mujeres hacia los 18 y hombres hacia los 22 **[RECONSTRUCCIÓN]**.

**Quién decide las parejas:**
- a) Solo la atracción y la afinidad entre las dos personas.
- **b) ★** Las familias pesan mucho (parentesco, prestigio, alianzas entre casas o castros) y la afinidad personal también cuenta. El jugador, como organizador, puede proponer o favorecer uniones, pero no imponerlas sin coste. Es lo más verosímil para una sociedad de parentesco y da juego político.
- c) El jugador decide cada pareja.

**Dónde vive la nueva pareja:**
- **a) ★** Flexible según las circunstancias (casa libre, tierras, quién necesita brazos), con una tendencia que el códice explica como reconstrucción.
- b) Con la familia del hombre (patrilocal), el patrón más frecuente en sociedades campesinas con guerra endémica, pero no probado aquí.
- c) Con la familia de la mujer, siguiendo el pasaje cántabro de Estrabón.

**Con quién:** en un castro aislado de 150 personas, hacia el 18 % de las mujeres en edad fértil está sin pareja en algún momento (viudas sobre todo, en la demografía de fondo). Las parejas con gente de **castros vecinos** dependen de la pregunta 3 de la ronda 2 (vecinos simplificados), y serían una vía natural de alianzas.

## 5. Crisis demográficas y calibración

**Base histórica.** Sin crisis, la población de la biblia crece un +0,44 % anual. Las hambres, las epidemias y la violencia la mantienen estable a largo plazo **[RECONSTRUCCIÓN]**.

**Aviso del revisor:** la esperanza de vida de 25 años de las analogías ya incluye las crisis. Si se suman crisis a la demografía actual, se cuentan dos veces (`sociedad-y-demografia.md`, *Ojo al doble recuento*).

**Frecuencia y control:**
- a) Crisis raras y suaves.
- **b) ★** Crisis con la frecuencia y la gravedad que sugieren las analogías: una mala cosecha seria cada 10–20 años y una epidemia grave cada generación (cifras por documentar). El jugador puede **mitigarlas** con reservas, ayuda de parientes y vecinos y la elección de cultivos. La dificultad suaviza su gravedad, coherente con la ronda 1 (ADR 0004).
- c) Solo cuando el jugador falla (sin azar).

**Calibración:**
- **a) ★** Bajar algo la fecundidad de fondo (unos 5,5 hijos en vez de 6,3) y calibrar la mortalidad de fondo en e0 ≈ 27–28, para que con crisis la media quede en ≈ 25.
- b) Mantener 6,3 hijos y aceptar una e0 media de unos 22 años.

**Decidido (0008):** frecuencia b y calibración a. Además, las tasas **no son fijas**: la biblia da la media de referencia, y cada castro se aparta de ella según sus recursos, sus conflictos y sus cuidados y medicina. La aldea puede extinguirse, menguar, crecer o dividirse (§9).

## 6. Salud, envejecimiento y muerte

**Base histórica.** Casi no hay esqueletos de la Edad del Hierro gallega (suelos ácidos). Se recurre a la paleopatología de poblaciones comparables: caries y desgaste dental, artrosis por trabajo, infecciones, parásitos, fracturas y anemia **[RECONSTRUCCIÓN]** (`sociedad-y-demografia.md` §4.4).

- a) Un único valor de salud.
- **b) ★** Unas pocas categorías de dolencia con efectos visibles: infección, herida, desgaste por la edad o el trabajo, dolencia crónica y embarazo y parto. Los cuidados (familia, curandera o curandero) influyen. La muerte llega por la tabla de fondo o por esas causas, sin mostrarse de forma gráfica (`CLAUDE.md`, contenido).
- c) Enfermedades concretas con nombre y síntomas detallados (mucho dato inventado).

**Decidido en parte (0008):** hay medicina natural y **cada castro tiene al menos una persona especialista en curar** (plantas y cuidados), cuya habilidad influye en la salud y la mortalidad. Se propone b como base, salvo que el director diga otra cosa. Lo mitológico y los especialistas religiosos se hablarán más adelante.

## 7. Relaciones entre personas

- **a) ★** Cada persona tiene una **opinión** de las demás que conoce (de muy mala a muy buena), con **recuerdos** de los sucesos que la explican ("le ayudó en la siega", "le robó una oveja"). Sobre ella se construyen amistad, rivalidad, enemistad y amor. El parentesco es una red aparte. Referencias: *Crusader Kings*, *RimWorld*.
- b) Solo parentesco y una simpatía fija.
- c) Relaciones con muchos tipos y estados (más detalle, más difícil de leer).

---

## 8. Oficios: cuánto interviene el jugador (nuevo, 9-12-2026)

**Base histórica.** El reparto de oficios en un castro no está documentado; lo verosímil es que lo decidieran la familia, la costumbre y la necesidad de la comunidad **[RECONSTRUCCIÓN]**. La transmisión en la familia y junto a quien domina el oficio es la norma en las sociedades preindustriales (analogía).

- **a) ★** El castro reparte los oficios solo (aptitud, necesidad, familia y costumbre) y el jugador, como organizador, puede proponer cambios (quién aprende a curar, quién sustituye al herrero). Ir contra la familia o la costumbre tiene un coste de opinión. Coherente con "tendencias, no reglas" (ronda 2).
- b) El jugador asigna cada oficio libremente, como en los juegos de gestión clásicos. Más control, menos vida propia.
- c) Totalmente automático; el jugador solo influye a través de la persona que controla.

## 9. Fundar otro asentamiento (nuevo, 9-12-2026)

**Base histórica.**
- **[CONSENSO]** Los castros se multiplican en el Hierro II (`sociedad-y-demografia.md`).
- **[DEBATIDO]** Currás y Sastre (2020) leen las comunidades castreñas como segmentarias e igualitarias: cuando crecen las tensiones, un grupo se separa y funda otro castro (**fisión**). Otros autores ven un camino hacia la jerarquía (González-Ruibal).
- **[RECONSTRUCCIÓN]** La falta de tierra o de comida también empujaría a segregarse.

Opciones:
- **a) ★** Nace de la comunidad cuando hay presión (falta tierra o comida, tensiones entre familias, parejas jóvenes sin casa). Un grupo propone marcharse, y el jugador puede animarlo, frenarlo o elegir el lugar. También decide si sigue con el castro de origen o se va con el grupo. El nuevo asentamiento pasa a ser un vecino, al principio aliado.
- b) Solo cuando el jugador lo ordena.
- c) Automático, sin intervención del jugador.

---

## Ronda 3 (planteada el 9-12-2026)

Cinco preguntas, en `docs/decisiones/pendientes.md`:
1. Necesidades (§1).
2. Emociones y personalidad (§2).
3. Parejas y residencia (§4).
4. Oficios: intervención del jugador (§8).
5. Fundar otro asentamiento (§9).

Si el director no dice otra cosa, la §6 (con la persona especialista en curar ya decidida) y la §7 siguen la opción ★.

## Fuentes y documentos

`docs/historia/04-hierro-castreno/sociedad-y-demografia.md`, `economia-dieta-y-calendario.md`, `guerra-creencias-y-comercio.md` y `arquitectura-y-yacimientos.md`; `docs/historia/fuentes-clasicas.md`; ADR 0004 (ronda 1) y ADR 0007 (demografía de fondo).
