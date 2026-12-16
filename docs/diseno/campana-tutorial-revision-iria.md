# Revisión histórica: campaña tutorial de Castrolandín y maqueta de menús v2

_Iria (historia), 16-12-2026. Revisión con veto de `campanas.md` (versión 0038–0039) y de cuatro capturas de la maqueta v2 de Xoán. Esfuerzo medio: no he vuelto a buscar en la web lo que ya está en `docs/historia/`._

## Veredicto

**Apto para `main` con cambios. Sin veto.** No hay anacronismos. Los fallos son de certeza (un boceto sin la marca de reconstrucción) y de coherencia (el parapeto en la imagen del año 1, la demografía de «Los fundadores»). Lo histórico lo he corregido yo en `campanas.md`, marcado «Iria, 16-12». Lo de diseño queda como petición.

**Lo bueno:** la campaña sin Roma encaja con lo que sabemos de un castro pequeño hacia el 300 a. C. El linaje es «de familia, no de mando», como pide el modelo segmentario. La fundación, el recinto en 20 años y la fisión llevan su [RECONSTRUCCIÓN] en §9. La ficha S3 lleva la nota «Reconstruido» con el s. II a. C.

## 1. Cambios que he hecho en `campanas.md`

| Dónde | Antes | Ahora | Por qué |
|---|---|---|---|
| Boceto, «De qué va» | Sin ninguna marca de certeza | Una línea: la fecha y el recinto en 20 años son reconstrucción; lo más antiguo publicado es, probablemente, del s. II a. C. | La página para el director presentaba una reconstrucción como un hecho. Fuente: Parcero-Oubiña et al. 2009: 100 (`castrolandin.md` §1) |
| Boceto, objetivos de influencia | «si la curandera muere» | «si quien cura muere» | Ver §3.3 |
| §4.0, forma del recinto | «parapeto y foso al este» | El parapeto desaparece al oeste por la pendiente; el pequeño foso está al este. Más la base de la reconstrucción (Alto do Castro, Lérez) | Ayán coord. 2002: 51; Parcero 2000: 88 y 91 |
| §4.0, Castrovite | «→ Iria» | Respuesta con certezas (§3.2) | — |
| §4.2, estampa del capítulo 2 | «Las cabañas aguantan…» | Propuesta nueva con variante por rama | Daba por cumplido el obligatorio del capítulo 1 |
| §4.3 y §4.4, estampas de los capítulos 3 y 4 | No existían | Propuestas con su base | Las pedía §10.1 |
| §4.4, «Crecer o partir» | «como hicieron sus abuelos»; base: la propia fundación | «sus padres»; base: Sastre 2004: 105 (extrapolada) | A los 20 años, quienes subieron son los padres de los jóvenes |

## 2. Hallazgos y peticiones

| N.º | Archivo y lugar | Problema | Gravedad | Corrección propuesta |
|---|---|---|---|---|
| 1 | `campanas.md` §4.4, «Los fundadores» (línea de «muere el último de quienes encabezaban las casas») | Casi nunca saltará en 20 años. Con e15 ≈ 33 (muerte media hacia los 48; `sociedad-y-demografia.md`), una cabeza de casa de 30 años al fundar tiene muchas opciones de seguir viva a los 50, y basta una de nueve | Media (coherencia demográfica) | **@Roi:** que salte con la muerte de la **primera** o de la **mitad** de las cabezas fundadoras, o medirlo con 200 semillas antes de dejarlo así |
| 2 | `docs/capturas/maqueta-menus/03-ficha-campana.jpg` y `22-historia.jpg` | La imagen «Castrolandín en el año 1» enseña un parapeto de tierra con su foso ya hechos. El recinto es el obligatorio del capítulo 4, y su fecha es desconocida | Media | **@Xoán:** quitar el parapeto y el foso de la vista del año 1 (como mucho, un tramo empezado) o cambiar el pie a «hacia el año 10–20» |
| 3 | `campanas.md` §8, «El plazo del capítulo 4» | «Ninguna antes de 14» no tiene sentido: `edad_minima_union_mujer` y `_hombre` no bajan de 18 por la regla de contenido (`data/demografia.json`) | Baja | **@Roi:** «ninguna antes de 18 (la regla de contenido lo impide)», o quitar esa parte |
| 4 | `campanas.md` §4.2 y §4.3, «Una aprendiza para la que cura» y «La que cura» | Están en femenino fijo. Quien cura en la partida puede ser un hombre | Baja | **@Roi:** el texto sigue el sexo de la persona («el que cura», «un aprendiz») |
| 5 | `campanas.md` §4.2, «La fiesta de la matanza» | La fiesta cae hacia el 11-11 (`economia-dieta-y-calendario.md`), que puede ser aún el capítulo 1 si este se cierra en el solsticio | Baja (diseño) | **@Roi:** decidir en qué capítulo cae. El nombre es correcto: nunca San Martiño ni Samaín |
| 6 | `campanas.md` §6, suceso «Lo que pide Boutius» | «Boutius viene a la croa»: *croa* es un término de hoy (arqueología y gallego actual), y en el año 1 aún no hay recinto | Baja | «Boutius viene a la hoguera de Veroblius» o «sube a lo alto del cerro». Lo de las lunas está bien (guía de habla §4.1) |
| 7 | `tools/render/maqueta_menus/plantilla.html`, línea 671 (nota de Castrovite) | «hacia el noreste» no está en ninguna fuente nuestra. Orazo está en A Estrada, al norte o noreste de Cuntis, pero no he podido comprobar el sitio del castro | Baja | **@Xoán:** «en A Estrada, el municipio vecino» si no tienes la coordenada. Lo demás de la nota vale |
| 8 | `01-inicio.jpg` | Las casas de Alto do Castro siguen leyéndose en fila a lo largo del parapeto, y en primer plano los árboles parecen un frutal plantado en hileras | Baja | **@Xoán:** para el próximo render, casas agrupadas y en distinta altura, y robles en bosquetes irregulares. No bloquea: el pie ya marca la reconstrucción |

## 3. Respuestas a las preguntas

### 3.1 Lista de Roi (§10)

1. **Estampas 2–4:** escritas (§1). El recinto en los primeros 20 años se cuenta como reconstrucción en la del capítulo 4.
2. **Sucesos nuevos:**
   - **El que sabe de lazos:** vale. Caza menor con lazos, [RECONSTRUCCIÓN] por analogía etnográfica (`caza-pesca-recoleccion-y-fauna.md`).
   - **La que cura:** vale, con la petición 4. Que el saber se pierda si nadie aprende es razonable; el oficio en sí es [RECONSTRUCCIÓN] (`salud-medicina-y-curacion.md`).
   - **El linaje:** vale. «Linaje» como palabra de la interfaz, no en boca de la gente. Que algunos autores vean linajes en las comunidades pequeñas es una postura (Sastre 2004: 102, n. 8): el texto no debe decir que hubiera linajes con mando.
   - **Los fundadores:** histórico y sin problema de texto; la regla del disparo, en la petición 1.
   - **Crecer o partir:** vale, corregido (§1).
   - **Pedir al castro viejo** (el parentesco como seguro): vale, [RECONSTRUCCIÓN] (`territorio-del-castro.md`).
3. **Castrovite:** sí. Su ocupación en el Hierro II es [CONSENSO] (Parcero 2000: 90, tabla I, que cita a Carballo 1998, no leído). Que estuviera habitado justo hacia el 300 a. C. es [RECONSTRUCCIÓN] probable, porque el Hierro II dura siglos. Distancia y rumbo, [SIN VERIFICAR].
4. **«{Nueve} casas se van»:** correcto.
5. **El plazo del capítulo 4:** encaja con la guía de habla. «Casarse» y «formar su casa» son castellano sin marca de época, y «castro» es la palabra de la gente (guía §4.5). Si se quiere aún más de la época: «Cuando los que nacieron aquí se casen, que vivan dentro del muro» (guía §4.5: «dentro del muro»). Las dos valen.
6. **Lo aplicado de la revisión de la maqueta:** correcto.

### 3.2 «La curandera» en el boceto

En un texto **para el director**, «curandera» vale: es el nombre del oficio que propone la biblia (`salud-medicina-y-curacion.md`, pregunta 1, opción a). En el **juego**, en boca de la gente, «la que cura» (guía de habla §4.4). Lo he cambiado a «quien cura» en el boceto para que coincida con el título del objetivo y no presuponga que es una mujer. **@Breogán:** cambia lo mismo en `docs/informes/boceto-campana-tutorial.html`, y añade la línea de «Qué es historia y qué no».

### 3.3 Preguntas de Xoán

- **Tridia:** vale. Es un nombre de mujer atestiguado (Albertos; Pereira Menaut 1982) y su uso en la Edad del Hierro es una extrapolación, como el de todos los nombres. La muerte de la niña («La despidieron los suyos», sin detalle) cumple la regla de contenido. Como Tridia muere, el plazo del capítulo 4 pasa al siguiente nacido (P212): está bien que se vea así en S15.
- **Nota de Castrovite sin distancia:** vale, con la petición 7 sobre el rumbo.

### 3.4 Capturas

- **01-inicio:** apta. Pie correcto (750–850 m, 27 m más alto, reconstrucciones marcadas). Petición 8 para la próxima vez.
- **03-ficha-campana:** texto y nota «Reconstruido» correctos. La imagen tiene la petición 2.
- **20-codice-gaita:** apta. «No hay ninguna prueba» (no «no existía»), Estrabón III 3, 7 y Silio III 344–353 bien citados, licencia de 0023 §2 y 0032 §2 a la vista.
- **22-historia:** apta salvo la imagen (petición 2). La estampa y los sucesos coinciden con `campanas.md`.
