# Biblia visual del mundo vivo · Castrolandín hacia el 300 a. C.

> **Qué es:** la guía de arte que sigue todo el proyecto, ahora en los renders de Blender y después en Unreal. La pidió el director en [0023](../decisiones/0023-instrucciones-del-director-16-12.md) §3 (amplía [0014](../decisiones/0014-ronda-7-produccion-graficos-y-ampliacion-de-la-vision.md) §3–4), con el principio de [0024](../decisiones/0024-construccion-nombre-y-orden-de-fases.md) §3: paso a paso, lo mejor hecho y lo más preciso.
>
> **De dónde sale lo histórico:** todo lo que aquí es historia viene de Iria, sobre todo de [`indumentaria-y-aspecto.md`](../historia/04-hierro-castreno/indumentaria-y-aspecto.md) (abreviado **IA**). Este documento no añade hechos: los traduce a decisiones de arte. Las etiquetas [CONSENSO], [DEBATIDO], [RECONSTRUCCIÓN] y [SIN VERIFICAR] son las de la biblia. Lo que es **propuesta de arte** (cifras de densidad, colores exactos, proporciones) se marca así y se puede cambiar sin tocar la historia.
>
> **Autor:** Xoán (arte). **Versión:** 1, 16-12-2026. **Láminas:** [`tipos-300ac.jpg`](tipos-300ac.jpg) (los 11 tipos, en el trabajo y en la fiesta) y [`paleta-300ac.jpg`](paleta-300ac.jpg) (tejidos, tintes, cuero, adornos, piel y pelo).

## Resumen en diez líneas

1. **Objetivo:** el realismo de *Kingdom Come: Deliverance II* aplicado a una aldea de la Edad del Hierro. Para la vista de gestión, la claridad de *Manor Lords* y la variedad de *Total War*.
2. **Lo que hace real una imagen no es el polígono:** es la luz que rebota, los materiales con desgaste, la densidad de detalle con lógica y la vida al fondo.
3. **Castrolandín en el año 1 es vegetal, oscuro y en obra:** cabañas nuevas de postes, barro y paja; tocones; humo que sale por toda la paja; barro.
4. **La gente viste lana basta y peluda:** los hombres, de oscuro (sayo sobre túnica corta); las mujeres, con un color cálido y apagado (vestido largo y manto). Pelo largo en todos.
5. **En el año 1 no hay oro**, ni torques, ni lino blanco, ni piedra labrada. El lujo es una fíbula de bronce, un paño más grande o una cuenta de vidrio azul.
6. **El paisaje:** robledal aclarado, monte de tojo, xesta y brezo, alisos en el río y campos pequeños. Nunca pinos en hilera, eucaliptos, castañares ni maíz.
7. **El ganado es pequeño:** vacas de 1,08 m, ovejas de 50 cm de colores mezclados y cerdos con aspecto de jabalí.
8. **Nada está por estar** (0014): cada objeto visible sale de un estado de la simulación (quién muele, qué se seca, qué se ha roto).
9. **Camino técnico:** Unreal 5 con Nanite y Lumen, MetaHuman, Megascans o Fab para lo genérico, y modelado y fotogrametría propios para lo de la época y la piedra del cerro.
10. **Cada render pasa la lista de anacronismos de la sección 6** antes de enseñarse.

---

## 1. Objetivo de calidad

### 1.1 Las referencias y qué estudiamos de cada una

Solo enlaces y análisis. **No entra en el repositorio ninguna imagen ni recurso de otros juegos**, y no se copia el aspecto concreto de nada (0023 §3).

| Referencia | Papel | Qué estudiamos | Enlaces |
|---|---|---|---|
| *Kingdom Come: Deliverance II* (Warhorse, 2025, CryEngine) | **Objetivo final** (0023 §3) | Luz natural creíble a ras de suelo, interiores en penumbra, materiales con uso, densidad de vegetación, pueblo que funciona solo | [Web oficial](https://kingdomcomerpg.com/); análisis técnico: [GamingBolt](https://gamingbolt.com/kingdom-come-deliverance-2-tech-analysis-ps5-vs-pc-comparison-graphics-overview-and-more), [PC Gamer](https://www.pcgamer.com/hardware/kingdom-come-deliverance-2-performance-analysis-scalable-frame-rates-decent-graphics-and-barely-a-stutter-in-sight) |
| *Manor Lords* (Slavic Magic, 2024, Unreal) | Apoyo para la **vista de gestión** | Paso de la cámara alta al suelo sin cortes, aldea orgánica que crece sobre el relieve, campos que cambian con la estación, lectura clara desde arriba | [Web oficial](https://manorlords.com/) |
| *Total War: Attila* y la serie | **Listón mínimo** y apoyo para multitudes | Variedad de personas en un grupo (cabezas, cuerpos y prendas combinables), lectura de quién es quién a distancia, clima y estación en el mapa | [Total War: Attila](https://www.totalwar.com/games/attila/) |
| Arqueología experimental (cabañas redondas reconstruidas) | Luz y humo **dentro de una casa de paja** | Cómo entra la luz solo por la puerta, la capa de humo bajo el cono, el hollín de las vigas | Por ejemplo, [Butser Ancient Farm](https://www.butserancientfarm.co.uk/) (Inglaterra: **analogía** de luz y humo, no de forma de casa) |
| El propio Castrolandín y su entorno | **La verdad del lugar** | Relieve, piedra, color del suelo, vegetación y luz de Cuntis | Datos del IGN ya en `tools/render/`; [web del yacimiento](https://castrolandin.es/en/the-archaeological-site-of-the-castro-of-castrolandin/) |

Nota de verificación: los análisis técnicos de *KCD II* se han leído solo en resúmenes del buscador (16-12-2026). Que use iluminación global por vóxeles del CryEngine (SVOGI) lo dicen fuentes de prensa, no la documentación de Warhorse [SIN VERIFICAR]. Para nosotros da igual el método: lo que copiamos es el **resultado que se busca**, no la técnica.

### 1.2 Qué hace que *KCD II* se vea así (y qué significa para nosotros)

1. **La luz rebota.** Las sombras nunca son negras: el suelo, las paredes y la vegetación devuelven luz con su color (verde bajo los robles, cálida junto al barro). Dentro de una casa, la puerta es la única fuente y la luz cae en un charco que se apaga hacia las paredes. **Nosotros:** Lumen siempre activo; interiores de cabaña con la puerta y el hogar como únicas luces y exposición que se adapta despacio al entrar.
2. **La atmósfera es parte de la luz.** Niebla en los valles por la mañana, polvo y humo con rayos de sol, horizonte que se aclara con la distancia. **Nosotros:** el clima de Cuntis ayuda; la niebla del valle del Gallo y el humo de los hogares son nuestra firma visual.
3. **Los materiales cuentan su historia.** La madera está gris donde le da el agua y oscura donde se toca; el barro sube por las paredes y por la ropa hasta media pierna; los bordes se gastan. **Nosotros:** cada material tiene capas de uso (sección 2.4 para la ropa y sección 4 para la casa), y el uso sale de la simulación (edad del objeto, lluvia, oficio).
4. **La densidad tiene lógica.** Hay mucho detalle, pero cada cosa está donde la dejaría alguien: leña junto a la puerta, herramientas cerca del trabajo, desperdicios detrás de la casa. Nunca son objetos repartidos al azar para «llenar». **Nosotros:** «nada está por estar» (0014): no se coloca un objeto de decoración que no tenga dueño o uso en la simulación.
5. **Vida al fondo.** Gente que trabaja lejos, humo, animales, pájaros y ropa tendida. El mundo no espera al jugador. **Nosotros:** la simulación ya lo da (agenda por horas, ganado). Hay que verlo también a 300 m: siluetas y humo legibles a distancia.
6. **Contención del color.** Paleta de tierra, verde apagado y gris, en la que un color saturado (un paño teñido, una flor de tojo) resalta porque es raro. **Nosotros:** aún más contenidos, porque en el 300 a. C. el tinte es caro y escaso (sección 2.2).
7. **Escala humana a ras de suelo.** El juego aguanta la cámara a 1,7 m: hierba que roza, piedras con musgo y textura a 30 cm. **Nosotros:** el objetivo de la primera persona (0023 §4, 0025) obliga a ese nivel de cerca; la vista de gestión es un extra encima.

### 1.3 Lo que no tomamos de esas referencias

- La Bohemia del s. XV tiene piedra con mortero, teja, hierro abundante, carros y tejidos finos. **Nada de eso existe en Castrolandín en el año 1.** Nuestra aldea es más baja, más oscura, más vegetal y más humeante.
- El tópico «celta» de los juegos (tartán, cascos con cuernos, pintura azul, druidas de blanco, oro por todas partes): ver IA §2.11 y la lista de la sección 6.
- La lectura de «juego» (contornos, colores de bando, brillos para señalar objetos). Lo que haga falta señalar se resuelve en la interfaz, con Roi, no tiñendo el mundo.

---

## 2. Personas

### 2.1 Reglas comunes

**Cuerpo** (IA, tabla de parámetros y §2.7):
- Estatura media: **mujeres 155 cm y hombres 163 cm, ± 6 cm** [RECONSTRUCCIÓN]. En MetaHuman, cuerpos bajos y fibrosos, sin musculatura de gimnasio ni barrigas de abundancia.
- Manos y antebrazos de trabajo; espaldas algo cargadas desde los 40 años, encorvadas en los mayores.
- **Dientes gastados** por la molienda en piedra, y alguno que falta desde los 30 años.
- Piel curtida por el sol y el viento: más oscura en la cara, el cuello y los antebrazos que en el cuerpo. Arrugas tempranas alrededor de los ojos.

**Pelo** [CONSENSO sobre el texto]: **largo en hombres y mujeres** (Estrabón III 3, 7).
- Para trabajar, recogido en trenza, coleta o cinta a la frente; peines de asta o hueso.
- Barba variada, de afeitados a barbas cortas y descuidadas [SIN VERIFICAR]; nunca barbas largas cuidadas como norma.
- **Pigmentación provisional** [SIN VERIFICAR]: mayoría de pelo castaño u oscuro y ojos oscuros, con variedad, y sin el tópico del pelirrojo «celta» como norma. Proporción de arte para el grupo fundador, hasta tener datos de ADN antiguo: un 85 % castaño oscuro o negro, un 12 % castaño claro y un 3 % rojizo.
- Nada de tatuajes ni pintura corporal.

**Siluetas** (lo que se tiene que leer a 50 m, antes que cualquier detalle):

| Quién | Silueta | Por qué |
|---|---|---|
| Hombre adulto | Bloque oscuro con hombros anchos (el sayo), piernas desnudas por debajo de la rodilla | Sayo sobre túnica corta (IA §2.2) |
| Mujer adulta | Columna larga hasta el tobillo, con un manto que cae de los hombros; un punto de color | Vestido largo y manto (IA §2.3) |
| Niñas y niños | Túnica sencilla y clara de lana sin teñir; descalzos | IA §2.4 |
| Mayores | Manto sobre la cabeza, espalda curvada, bastón | IA §3.6 |
| Pastor o pastora en invierno | Bulto claro y peludo (piel de oveja) y gorro en punta | IA §3.5 |
| Joven armado de fiesta | Escudo redondo pequeño, dos astas por encima de la cabeza, banda en la frente | IA §3.10 |

**Cómo cae la ropa:**
- La lana gruesa pesa: pliegues anchos, blandos y pocos, sin brillo ni arrugas finas.
- Bordes sin dobladillo perfecto, codos y rodillas dados de sí, pelusa y bolitas en las zonas de roce.
- La ropa nueva es la excepción de la fiesta.

### 2.2 Paleta de tejidos y tintes

La paleta completa, con su origen y su certeza, está en [`paleta-300ac.jpg`](paleta-300ac.jpg) y en `tools/render/paleta.py`, que es la fuente única de los colores de los renders.

- **Lana natural** (los hombres, sobre todo): negro pardo `#2b2420`, pardo oscuro `#4a3628`, pardo `#6b4f37`, gris `#736e66` y crudo `#b3a68c` (sucio, nunca blanco).
  - Que los hombres vistan de negro es [CONSENSO sobre el texto]; que ese «negro» sea sobre todo lana natural de oveja negra o parda es [RECONSTRUCCIÓN] (IA §2.5); oscurecerla con corteza de roble y hierro es [SIN VERIFICAR].
  - **Propuesta de arte:** entre el 70 y el 85 % de las prendas exteriores de los hombres, en los tres tonos más oscuros (IA da del 60 al 90 %).
- **Tintes vegetales** (las mujeres, sobre todo). Ninguno está identificado en el Noroeste (IA §2.5), así que todo esto es reconstrucción:
  - teja `#7e4230` y rosado apagado `#977064`, de raíces de *Galium* o de rubia **silvestre** (*Rubia peregrina*, probable en Galicia y [SIN VERIFICAR]); nunca la rubia cultivada (IA, «Respuestas a Xoán», 2);
  - pardo rojizo `#6c3d28`, de corteza de aliso;
  - ocre `#86784f`, de gualda o brezo [SIN VERIFICAR]. Es el tinte menos seguro de los cálidos: raro y apagado, nunca en dos prendas enteras de la misma escena.
  - El **verde** `#5e6246` y el **azul** `#3b4f69` dependen del glasto [SIN VERIFICAR en Galicia]. **Raros y de prestigio:** como mucho, en una prenda de todo el grupo fundador.
- **Gastado:** cada tinte tiene su versión gastada (la mitad derecha de cada muestra de la lámina), más clara y más gris. Una prenda de diario de una mujer es casi siempre la gastada. **Propuesta de arte:** la mujer adulta del año 1 lleva:
  - en el trabajo, un vestido teñido gastado (60 %) o de lana natural (40 %);
  - en la fiesta, el teñido nuevo.
- **Dibujos:** lisos, en bandas o en cuadros sencillos de dos o tres colores, y una cenefa en el bajo [RECONSTRUCCIÓN por analogía con Huldremose y Hallstatt]. Estrabón llama a la ropa de las mujeres *anthinaí*, «floridas» o de colores vivos (IA §2.3): el texto admite color vistoso y dibujo en la fiesta. **Pocas combinaciones**, nunca un tartán: como mucho, uno de cada cinco paños con dibujo.
- **Cuero y pieles:** cuero curtido con corteza de roble `#4b3221`, cuero crudo `#86684a` y piel de oveja con el pelo hacia fuera `#8a785c`.
- **Adornos del año 1:** bronce `#9b7038` (con pátina `#5f5a3c`), hueso `#cdbf9f` y una cuenta de vidrio azul de «ojos» `#2f6aa3`, rarísima [RECONSTRUCCIÓN sobre un hallazgo: una cuenta así en Punta dos Prados, fechada por su tipo en los ss. V–III a. C.; IA §2.8]. **Ni oro ni plata.**

### 2.3 Texturas (para los materiales de Unreal)

| Material | Cómo es | Notas para el material | Certeza |
|---|---|---|---|
| **Lana basta** | Hilo hilado a mano, desigual, de ovejas primitivas, con pelo (*kemp*): paño grueso, áspero y algo peludo | Sarga 2/2 o tafetán; hilo grueso y de grosor irregular; capa de pelusa (*fuzz* o *sheen* en Substrate) que da un halo claro a contraluz; variaciones de tono por hilos | [RECONSTRUCCIÓN] (IA §2.1). El grosor real del hilo, sin datos: el peso de las fusayolas sigue **abierto** (IA, «Respuestas a Xoán», 1) |
| **Paño fino de fiesta** | El mismo tejido, más prieto y regular | Menos pelusa y un dibujo más nítido | [RECONSTRUCCIÓN] (IA §2.10) |
| **Lino** | **No hay en el año 1** | No se crea el material para el año 1 | [SIN VERIFICAR] (IA §2.1) |
| **Cuero curtido** | Pardo, mate, con arrugas en los pliegues y brillo de roce en los bordes | Correas, cinturones, zapatos, delantal de la forja y zurrones | [RECONSTRUCCIÓN] (IA §2.1) |
| **Cuero crudo** | Más claro, rígido y algo translúcido en los bordes | Odres, cordones y suelas | [RECONSTRUCCIÓN] |
| **Piel de oveja** | Vellón corto, desigual y apelmazado, de colores mezclados | Capa de pastor y gorro puntiagudo atado bajo la barbilla (analogía de Tollund) | [RECONSTRUCCIÓN] (IA §2.1) |

### 2.4 Desgaste y suciedad

**Por oficio:**

| Oficio o tarea | Dónde se ensucia o se gasta | Cómo |
|---|---|---|
| Labrar | Pies, espinillas y bajo de la túnica | Barro que sube hasta media pierna, seco y claro por arriba y húmedo y oscuro abajo; manos con tierra |
| Pastorear | Capa y piernas | Barro, pelos y ramitas en la piel de oveja; capa mojada y más oscura con lluvia |
| Moler | Antebrazos, delantera del vestido y rodillas | Polvo de harina claro y rodillas gastadas de estar arrodillada |
| Hilar y tejer | Manos y regazo | Hebras de lana pegadas; el resto, limpio (es trabajo de casa) |
| Forja | Manos, antebrazos y cara | Hollín negro, quemaduras pequeñas, delantal de cuero chamuscado y pelo recogido |
| Leña y obra | Hombros y espalda | Astillas, corteza, barro de las paredes y desgarros |
| Curar | Zurrón y manos | Manchas verdes y pardas de plantas |

**Por tiempo y estado** (sale de la simulación):
- **Edad de la prenda:** de nueva a vieja, más clara, más gris, con más bolitas y luego remiendos de otro tono.
- **Lluvia:** la lana mojada es más oscura y pesada y cae pegada al cuerpo.
- **Estación:** barro en otoño e invierno y polvo en verano.

### 2.5 Las 11 fichas de arte

Las figuras de [`tipos-300ac.jpg`](tipos-300ac.jpg) siguen estas fichas. Son **figuras de estudio** de silueta y color, no modelos finales. Base: IA §3, todo [RECONSTRUCCIÓN] salvo lo que se marca. En «Fase final» se dice qué cambia hacia los ss. II–I a. C. (IA, implicación 1: dos «armarios»).

**1. Niña (unos 8 años)**
- **Silueta:** túnica parda sin teñir hasta media pierna, ceñida con un cordón; descalza; trenza.
- **Paleta y textura:** pardo y crudo, en lana basta.
- **Desgaste:** pies y bajo de la túnica con barro; hebras de lana en las manos.
- **Útil:** huso pequeño con su fusayola y un copo de lana.
- **Fiesta:** la misma túnica, limpia, y un cordón teja en el pelo y la cintura.
- **Fase final:** igual; quizá un tinte más a mano.

**2. Niño (unos 10 años)**
- **Silueta:** túnica gris o parda hasta la rodilla, pelo largo y revuelto, descalzo.
- **Útil:** palo para guardar cabras o cerdos, o un haz de leña.
- **Desgaste:** el más sucio del grupo: barro hasta la rodilla y rasguños.
- **Fiesta:** túnica limpia, sin útiles.
- **Fase final:** igual.

**3. Mujer adulta hilando o moliendo (unos 30 años)**
- **Silueta:** vestido largo ceñido con faja; mangas recogidas; trenza o moño con cinta; descalza en casa.
- **Paleta:** teja gastado o pardo, con una cenefa oscura.
- **Hilando:** huso que cuelga, copo bajo el brazo y el hilo tenso entre los dos (pide animación propia).
- **Moliendo:** de rodillas ante el molino de vaivén, con polvo de harina en antebrazos y delantera.
- **Fiesta:** teja nuevo con cenefa ocre, manto largo pardo rojizo prendido al hombro con una **fíbula de bronce** y collar de cuentas de hueso. Vestido de color: [CONSENSO sobre el texto]; el manto largo es [RECONSTRUCCIÓN] (no está en el griego de Estrabón, solo en la traducción de Jones; IA §2.3).
- **Fase final:** más color y más dibujo; quizá arracadas pequeñas, escasas.

**4. Hombre labrando (unos 35 años)**
- **Silueta:** túnica corta oscura con cinturón de cuero, piernas desnudas, descalzo; el sayo, doblado en el borde del campo.
- **Útil:** azada de madera, o vara para guiar a los bueyes con el **arado todo de madera** (la reja de hierro es [SIN VERIFICAR] para el año 1).
- **Desgaste:** el máximo de barro: piernas y bajo de la túnica.
- **Fiesta:** sayo negro pardo, grueso y grande, prendido con una fíbula de bronce; zapatos de cuero atados [CONSENSO sobre el texto el sayo oscuro].
- **Fase final:** fíbula de largo travesaño y reja de hierro si Iria la confirma.

**5. Pastor o pastora** (en la lámina, pastora en invierno)
- **Silueta de invierno:** capa de **piel de oveja** con el pelo hacia fuera, **gorro de piel** puntiagudo atado bajo la barbilla, zurrón, cayado y piernas envueltas en fajas de lana o piel.
- **Verano:** túnica sola y descalzo o descalza.
- **Compañía:** un perro de talla media, sin raza moderna reconocible.
- **Desgaste:** pelo de la piel apelmazado, con barro y ramitas.
- **Fiesta:** como la mujer o el hombre adultos.
- **Fase final:** igual.

**6. Anciana (unos 60 años)**
- **Silueta:** encorvada; manto sobre la cabeza y los hombros incluso en verano; bastón.
- **Paleta:** la ropa de la mujer adulta, **desteñida y remendada** con parches de otro tono.
- **Gesto:** hila sentada, cuida de los pequeños y desgrana.
- **Fiesta:** el mejor manto que tenga (pardo con ribete teja), una fíbula de bronce y el **sitio de honor** en el banco [CONSENSO sobre el texto: asientos por edad y rango].
- **Fase final:** igual.

**7. Quien forja**
- **En el año 1, rarísimo:** solo alguien de Alto do Castro; la demo deja la forja fuera del primer año.
- **Silueta:** **delantal de cuero** grueso sobre túnica oscura; pelo atado.
- **Desgaste:** manos y antebrazos ennegrecidos, quemaduras pequeñas.
- **Útiles:** martillo, tenazas, yunque de **piedra** o bloque pequeño de hierro, fuelle de piel, crisoles y moldes. **Nada de yunque de cuerno.**
- **Sexo:** tendencia masculina débil.
- **Fiesta:** sayo oscuro; las manos siguen algo negras.
- **Fase final:** más útiles de hierro y una forja estable.

**8. Quien cura**
- **Quién:** sobre todo una mujer mayor, con la ropa de cualquier otra.
- **Útiles:** zurrón de piel, manojo de plantas, cuchillo pequeño, hilos y trapos. En su casa, manojos secándose de las vigas.
- **Fiesta:** nada la distingue.
- **Nunca:** túnica blanca, capucha ni hoz de oro, porque los druidas no constan en Hispania [CONSENSO].
- **Fase final:** igual.

**9. Cabeza de casa con prestigio (unos 45 años)**
- **En el trabajo:** como cualquier adulto.
- **Fiesta o asamblea:** sayo **más grande y de mejor paño**, con un ribete tejido de color (teja); la mejor fíbula de bronce del grupo; quizá un aro de bronce en el brazo o una cuenta de vidrio en un cordón.
- **Gesto:** se sienta en el sitio de honor y **reparte**.
- **Sin torques** en el año 1 [CONSENSO: la orfebrería se desarrolla en los ss. II–I a. C.].
- **Fase final:** aquí sí, torques o arracadas, siempre pocos y ganados por la partida.

**10. Joven armado en una fiesta (unos 18 años)**
- **Silueta:** túnica corta ceñida; **pelo largo atado a la frente** con una banda.
- **Armas:** *caetra* de unos 60 cm (madera forrada de cuero, colgada del hombro con correas), puñal de antenas al cinto y una o dos jabalinas con punta de hierro.
- **Danza en grupo:** saltos, agacharse y golpes al escudo (pide animación propia).
- **Sin** casco, malla, espada larga ni torques.
- **Certeza:** escudo y puñal en el Hierro II, [CONSENSO] en la iconografía y [DEBATIDO] la cronología; *caetra* lisa en el año 1, sin umbo de metal ni decoración [RECONSTRUCCIÓN] (IA, «Respuestas a Xoán», 3); la danza, [DEBATIDO su valor].
- **En el trabajo:** como el labrador o el pastor; las armas, colgadas en casa.
- **Fase final:** las estatuas de guerreros como modelo, con torques y brazaletes, y la decoración de la *caetra* según confirme Iria.

**11. Forastero de paso**
- **Quién:** alguien de la costa de Arousa que sube con **sal**, o un pariente de Alto do Castro o de Castrovite.
- **Silueta:** manto de viaje grueso con **otro dibujo** en el borde, bastón, cesto a la espalda con un saco y piernas envueltas.
- **Paleta:** otro gris u otro ribete que los de Castrolandín: se le reconoce por el detalle, no por el disfraz.
- **Adorno:** si viene de la costa, quizá un collar de **cuentas de vidrio azul de «ojos»** [RECONSTRUCCIÓN: hay una cuenta así, fechada por su tipo en los ss. V–III a. C., en Punta dos Prados; IA §2.8].
- **Fase final:** más comercio a la vista.

### 2.6 Los dos armarios: 300 a. C. y fase final

| Elemento | Año 1 (300 a. C.) | Fase final (ss. II–I a. C.) |
|---|---|---|
| Oro | Ninguno | Torques, arracadas, pocos y de prestigio |
| Fíbulas | De resorte sencilla, o alfiler de hueso | Se añade la de largo travesaño [DEBATIDO] |
| Color | Poco: lana natural y tintes apagados | Algo más de color y dibujo [RECONSTRUCCIÓN] |
| Molino | Solo de vaivén | Rotatorio, cada vez más [DEBATIDO] |
| Casa | Postes, barro y paja | Zócalos y muros de piedra; decoración en piedra **solo** en el sur (lo que será el *conventus* bracarense, al sur de Castrolandín) |
| Cerámica | A mano, oscura | Se añade la estampillada (desde mediados del s. II a. C.) |

**Regla:** el armario lo elige el año de la partida, y cada pieza tardía entra cuando la simulación la ha hecho posible (comercio, oficio, riqueza), no antes.

### 2.7 Variedad: «muchos diseños de personas» (0023 §3)

El grupo fundador son unas 28 personas; ninguna debe parecer clonada. **Propuesta técnica** (sección 5):
- **Combinaciones:** de 10 a 12 caras base de MetaHuman, mezcladas por familia (los hermanos se parecen).
- **Cuerpos:** 4 por sexo, con la estatura de la simulación.
- **Ropa:** de 6 a 8 prendas por sexo y edad, con el color sacado de la paleta, el desgaste de la edad de la prenda y la suciedad del oficio y la estación.
- **Pelo:** de 8 a 10 peinados.
- **Lo que da la simulación:** el aspecto sale de la persona (edad, salud, oficio, familia, riqueza de la casa). Así la variedad no se inventa: es la consecuencia de quién es cada una.

---

## 3. Fauna y flora del entorno de Castrolandín hacia el 300 a. C.

Base: IA §4, `paleoambiente.md`, `caza-pesca-recoleccion-y-fauna.md` y `ganado-rebanos-y-manejo.md`. Las densidades son **propuesta de arte** para lo que se ve en pantalla. La simulación de fauna por zonas (0017) mandará cuando exista: entonces el arte enseña lo que haya.

### 3.1 Vegetación: qué se ve y cuánto

**Reparto del paisaje** en tierras bajas y medias [RECONSTRUCCIÓN] (IA §4.1):
- un **40 % de bosque** (25–55 %);
- un **30 % de monte abierto**;
- un **10–15 % de campos y prados**;
- el resto, ribera, roquedo y aldea.

**Capas de una vista de suelo (de lejos a cerca):**

| Capa | Especies | Densidad visual (propuesta) | Certeza |
|---|---|---|---|
| Bosque | **Roble carballo** dominante: viejos y grandes junto a rebrotes; avellano en los bordes | Manchas de robledal aclarado, de 150 a 300 pies por hectárea, con claros; nunca masa continua cerrada cerca del castro | [CONSENSO] en el Noroeste; [SIN VERIFICAR] los carbones de Castrolandín (por resumen) |
| Ribera | **Aliso**, fresno y sauces en galería continua junto al Gallo y el Umia | Banda de 5 a 20 m a cada lado del agua | [SIN VERIFICAR] / [RECONSTRUCCIÓN] los sauces |
| Monte | **Tojo, xesta y brezo**, con helechos en las vaguadas y abedul en las alturas pobres | Matorral de 0,5 a 2,5 m (más bajo donde pasta el ganado o se quema) que cubre del 60 al 90 % del suelo del monte, con piedras asomando | [RECONSTRUCCIÓN] la cifra |
| Setos y bordes | Espino, serbal, manzano y peral silvestres; zarzas y saúco | En líneas a lo largo de los campos y caminos | [SIN VERIFICAR] (carbón de Maloideae); [CONSENSO] la zarza y el saúco en Crastoeiro |
| Campos | Escanda, cebada, mijo, panizo, haba y guisante | Parcelas pequeñas e irregulares de 0,1 a 0,5 ha, con tocones, cercadas por setos, muretes de piedra suelta o vallas de ramas | [CONSENSO] los cultivos; [RECONSTRUCCIÓN] la forma |
| Rarezas | Vid silvestre trepando en la ribera; algún tejo | Uno o dos ejemplares en todo el valle | [DEBATIDO] / [RECONSTRUCCIÓN] |

**Junto al castro en el año 1** (IA §4.1 y §5.4):
- tocones y árboles recién talados;
- troncos apilados para las cabañas;
- rozas quemadas para los primeros campos;
- humo de las quemas de monte.

Es lo primero que dice «aquí acaba de llegar gente».

**Nunca:** pinares (ni pinos en fila), eucaliptos, castañares, mimosas, acacias, robinias, plátanos de sombra, maíz, patata ni centeno.
- **Castaño:** como mucho un ejemplar suelto y silvestre lejos del castro, y mejor ninguno [DEBATIDO].
- **Pino:** ninguno cerca de Cuntis [DEBATIDO].
- **Nogal y laurel:** no en el año 1.
- **Alcornoque y rebollo:** no, hasta que Iria los compruebe.

### 3.2 Cómo cambia con la estación

Fenología de las especies actuales [CONSENSO botánico]; que fuera igual en el 300 a. C. es [RECONSTRUCCIÓN]. El calendario agrario viene de `economia-dieta-y-calendario.md`.

| Estación | Bosque y ribera | Monte | Campos | Ganado y fauna a la vista |
|---|---|---|---|---|
| **Invierno** (dic–feb) | Robles pelados o con hoja seca parda pegada; amentos del avellano y el aliso (ene–mar); musgo verde intenso | **Tojo en flor amarilla** (desde el otoño, con el máximo a finales del invierno); helecho seco rojizo | Escanda de invierno verde y baja; rastrojos y barro | Animales flacos al final del invierno, con pelo largo; ganado en la cuadra o cerca de casa |
| **Primavera** (mar–may) | Brotes de roble verde claro (abr–may); espino y endrinos en flor blanca | **Xesta en flor amarilla** (abr–jun); tojo todavía con flor | Siembra de cebada y haba (mar); mijo y panizo (may–jun) | Corderos y cabritos; **ovejas mudando**, con calvas en el vellón (may–jun) |
| **Verano** (jun–ago) | Verde oscuro y denso; saúco en flor y luego en baya | **Brezo en flor morada**; helecho alto | **Siega de la escanda y la cebada en julio**: campos dorados, haces, rastrojos y era | Ganado en pastos más lejos; polvo |
| **Otoño** (sep–nov) | Robles de pardo a ocre; bellotas; moras y endrinas; avellanas | Helecho que se vuelve rojizo | Mijo y panizo cosechados (ago–sep); siembra de invierno (oct); ganado en los rastrojos | **Berrea** del ciervo (sep–oct); jabalí en el robledal; matanza del cerdo (nov) |

**Matiz de Iria** [SIN VERIFICAR, botánica general]: en Galicia hay varios tojos y varios brezos. *Ulex gallii* y *U. minor* florecen a finales del verano y en otoño, y *Erica australis* y *E. umbellata*, en primavera. Habrá algo de tojo en flor casi todo el año y brezo en flor en primavera y en verano (IA, «Respuestas a Xoán», 6).

### 3.3 Fauna salvaje: qué se ve y con qué frecuencia

**Propuesta de arte** para un día de juego en el entorno del castro, sobre la abundancia de IA §4.3:

| Animal | Frecuencia visual | Dónde | Certeza de la presencia |
|---|---|---|---|
| Ciervo | Grupos de 3–8, una o dos veces al día, al alba y al atardecer | Bordes del bosque y del monte | [CONSENSO] |
| Corzo | Solitario o en parejas, a menudo | Claros y bordes | [RECONSTRUCCIÓN] |
| Jabalí | Huellas y hozaduras siempre; el animal, a veces, de noche en los campos | Robledal y campos | [CONSENSO] |
| Zorro | Frecuente, solo | Bordes de la aldea | [RECONSTRUCCIÓN] |
| Lobo | Casi nunca visto; **oído** de noche (Uxía) | Lejos | [RECONSTRUCCIÓN] |
| Gato montés, tejón, marta y nutria | Raros; la nutria, en el río | — | [RECONSTRUCCIÓN] |
| Oso pardo | Rarísimo: un encuentro excepcional | Lejos del castro | [RECONSTRUCCIÓN] |
| Cuervo, corneja, cárabo y pito | Frecuentes: siluetas en el cielo y en los árboles | Todo | [RECONSTRUCCIÓN] |
| Liebre, perdiz, palomas y ánades | Según lo que decida el director (IA §4.3) | — | [RECONSTRUCCIÓN] |

**No se ponen** (sin verificar en Galicia hacia el 300 a. C.; IA §4.3): cabra montés, rebeco, uro, caballo salvaje, castor y conejo. El conejo **no es un anacronismo**: Estrabón (III 2, 6) lo da en «casi toda Iberia»; falta comprobarlo en el Noroeste.

### 3.4 El ganado antiguo frente al actual

El error más fácil es poner razas modernas. Medidas de IA §4.4:

| Especie | Cómo debe verse | Qué evitar | Referencia visual (sin ser su descendiente) |
|---|---|---|---|
| **Vaca** | **1,08 m a la cruz** (1,01–1,16), unos 230 kg, con cuernos, delgada y de patas finas; capa parda o castaña | Vacas grandes de leche o carne, de colores o manchas modernas | Cachena |
| **Buey** | Algo mayor que la vaca; en pareja, con yugo de madera | Bueyes grandes de raza moderna | — |
| **Oveja** | **50 cm a la cruz**, unos 25 kg; **colores mezclados** (pardo, negro, blanco y gris); vellón corto y desigual, con calvas en la muda; hembras sin cuernos y carneros con cuernos enroscados | Ovejas blancas, grandes y lanudas | Soay |
| **Cabra** | Rústica, de monte, unos 64 cm (dato de un castro romanizado) | Cabras lecheras modernas | — |
| **Cerdo** | **Como un jabalí:** oscuro, peludo, con cresta, hocico largo y patas largas; unos 40 kg; suelto en el bosque | El cerdo rosado moderno | — |
| **Caballo** | 0–1 en el castro; unos 1,25 m, robusto, de crin espesa | Caballos altos de silla | Asturcón |
| **Perro** | 1–2 por rebaño, de talla media | Razas modernas reconocibles | — |

- **Estado:** flacos al final del invierno y con el pelo de invierno largo.
- **Sin marcas:** sin herraduras, marcas, crotales ni **cencerros** (coherente con Uxía).
- **Nunca:** gallinas, gatos, asnos, mulos, patos ni ocas.

En `tools/render/creatures.py` están las vacas (1,08 m ± 5 %), las ovejas (0,50 m), las cabras (0,64 m), los cerdos (0,58 m, reconstrucción) y los perros (0,50 m, reconstrucción), a la misma escala en [`animales-300ac.jpg`](animales-300ac.jpg). Faltan el caballo y la fauna salvaje.

---

## 4. Ambientación y decoración

Base: IA §5. **Regla de oro (0014, «nada está por estar»):** cada objeto que se ve tiene dueño, uso y estado en la simulación. La decoración «para llenar» no existe.

### 4.1 La casa por dentro (año 1)

- **La cabaña:** circular, de unos **4 m** de diámetro interior, de postes, entramado y barro, con tejado cónico vegetal [RECONSTRUCCIÓN]: paja larga de escanda (trigo vestido) o de cebada; en el año 1, antes de la primera cosecha propia, también junco, xesta o brezo del monte (IA, «Respuestas a Xoán», 4; `arquitectura-y-yacimientos.md` §5).
  - **Nueva:** barro claro, paja dorada y madera sin ennegrecer.
  - **Con los años:** hollín por dentro y paja gris por fuera.
- **Luz:** la **puerta** es la única luz de día; el **hogar**, la de noche.
  - Penumbra cálida y sombras profundas junto a la pared.
  - Una **capa de humo** flota bajo el cono y el hollín sube por los postes.
  - En Unreal: Lumen, niebla volumétrica local y exposición que se adapta.
- **El humo sale por la paja**, no por una chimenea [CONSENSO: no hay chimeneas]. Desde fuera, todo el cono «humea» despacio en los días quietos. Es la imagen más característica del castro y hay que cuidarla.

**Dónde va cada cosa** (todo [RECONSTRUCCIÓN] salvo lo que se marca):

| Sitio | Objetos |
|---|---|
| Centro | **Hogar** en el suelo: placa de arcilla con piedras alrededor; una olla sobre las brasas; leña menuda al lado |
| Junto a la pared | **Bancos corridos** de tierra, piedra o madera [CONSENSO sobre el texto]; **lechos** de paja, helecho u hojas con pieles [CONSENSO sobre el texto] |
| Cerca de la puerta (luz) | **Telar vertical de pesas** apoyado en la pared, con su urdimbre y las pesas de barro; **molino de vaivén** en el suelo [CONSENSO], con su mano de piedra y harina alrededor |
| Suelo, contra la pared | Grandes **vasijas** de grano, oscuras y hechas a mano (sin torno ni estampillado); sacos de piel; cestos tapados |
| Vigas | Carne y pescado ahumándose sobre el hogar; manojos de hierbas; cestos colgados lejos de los ratones; madejas de lana; la *caetra* y las jabalinas, si las hay |
| A mano | Cuencos y cucharas de madera, artesa, cubo, husos con fusayolas, peine de hueso, cuchillo y hoz de hierro (pocos y cuidados), afiladores de piedra |

Se puede tallar algún motivo geométrico sencillo **en madera** (una puerta, un banco o un cuenco), con mesura. **Nunca en piedra** en el año 1.

### 4.2 La croa en el año 1: un castro en obra

- **Cabañas:** de 5 a 8, entre árboles talados y tocones.
- **Suelo:** caminos de tierra pisada y **barro**.
- **Ganado:** cercados de ramas.
- **Defensas a medio hacer:** montones de tierra y piedra, y zanjas abiertas. El estado de las defensas en el 300 a. C. no se conoce [SIN VERIFICAR]; lo que se ve hoy es posterior.
- **Fuegos al aire libre** mientras no hay techo; refugios provisionales (el diseño de Roi, 0024).
- **No hay:** calles empedradas, muros de piedra cuidados, casas de piedra ni decoración en piedra.

### 4.3 El trabajo a la vista

Cada actividad de la agenda (`docs/diseno/un-ano-en-castrolandin.md`) deja huella visible **mientras dura y después**:

| Actividad | Mientras se hace | Lo que queda |
|---|---|---|
| Moler | Mujer de rodillas ante el molino, con el vaivén | Harina en el suelo; la mano de piedra encima del molino |
| Hilar | Huso que gira, también andando | Madejas colgadas; copos de lana en un cesto |
| Tejer | Telar en la puerta | Paño a medio hacer en el telar |
| Leña | Hacha, astillas que saltan | Pila de leña de roble junto a la puerta; haces de tojo y xesta |
| Obra | Barro que se amasa, postes clavados | Montones de tierra y piedra; paja apilada para el tejado |
| Siega | Hoz, haces atados | Rastrojo, haces en pie y la era con grano y paja |
| Matanza | (respetuosa y sin gore; ver `CLAUDE.md`, contenido) | Carne colgada ahumándose y pieles tendidas |
| Curtir | Pieles en remojo y estacas | Pieles tensadas en bastidores y olor (Uxía) |

### 4.4 Lo apilado y lo colgado fuera

- **Junto a la puerta:** leña de roble y haces de tojo y xesta (leña, cama del ganado y abono).
- **Detrás de la casa:** estiércol y desperdicios.
- **Al aire:** paja para el tejado, piedras sacadas al abrir los campos y bellotas secándose al aire o junto al fuego en otoño.
- **Grano:** alguna fosa forrada y tapada [CONSENSO: fosas y vasijas]; **nunca hórreos** ni cabazos como los de hoy. (Varrón, *De re rustica* I 57, 3, habla de graneros elevados en la Hispania citerior en el s. I a. C.; no constan en el Noroeste ni en el 300 a. C.: IA §4.5).
- **Tendido al sol:** ropa y pieles, sobre setos o en estacas.

### 4.5 Barro, huellas y desgaste del suelo

- **Caminos:** salen del tránsito real de la simulación. Donde pasa mucha gente no crece la hierba, y en otoño e invierno hay charcos con reflejos.
- **Huellas:** pies descalzos, zapatos de cuero y pezuñas del ganado en el barro, y hozaduras del jabalí y de los cerdos en los bordes.
- **Arrastre:** surcos de las rastras y de los troncos. **Nunca rodadas de carro** con ruedas de radios; el carro prerromano del Noroeste está [SIN VERIFICAR].
- **Barro en las paredes:** las salpicaduras de lluvia suben de 20 a 40 cm por las paredes de las cabañas, y más en la cara del viento dominante.
- **Musgo y líquenes:** en piedras y troncos viejos; en el año 1, la obra es nueva y está limpia.
- **Petroglifos** del Calcolítico y del Bronce en las rocas del monte (parroquia de Cequeril, Cuntis), cubiertos de líquenes. Ya eran **antiguos** en el 300 a. C. [SIN VERIFICAR su lugar exacto]: en el monte, no en la croa (IA, «Respuestas a Xoán», 5).

---

## 5. Camino técnico hasta esa calidad

### 5.1 Qué herramienta para qué

| Pieza | Herramienta | Licencia y coste | Estado |
|---|---|---|---|
| Motor | **Unreal Engine 5**, la versión estable al empezar en el PC | Gratis hasta 1 M $ de ingresos brutos (EULA de Unreal) | ADR 0001; en el PC (tareas-pc §2) |
| Geometría | **Nanite**: piedra de castro con millones de polígonos, troncos y rocas | Incluido | Probar también Nanite en la vegetación; está por comprobar en qué versión es estable |
| Luz | **Lumen** (iluminación global y reflejos), sombras virtuales, cielo y nubes volumétricas, niebla volumétrica y humo con volúmenes | Incluido | Lo que más acerca a *KCD II*: interiores con luz rebotada |
| Terreno | **Landscape** a partir del MDT05 del IGN (CC BY 4.0) y **World Partition** | Ya en `docs/licencias.md` | Exportar el mapa de alturas en 16 bits desde la nube (5.3) |
| Vegetación y reparto | **PCG** de Unreal con reglas (pendiente, altura, distancia al río, uso del suelo de la simulación) | Incluido | Las reglas de la sección 3.1 pasan a datos |
| Personas | **MetaHuman** (cara, cuerpo y pelo), integrado en Unreal desde la 5.6 | Según la prensa (junio de 2025), desde la 5.6 se rige por el EULA de Unreal y es gratis por debajo de 1 M $ [SIN VERIFICAR en el texto del EULA: la página no abre desde la nube] | Comprobar en el PC antes de usarlo (5.4) |
| Ropa | Modelado propio en **Blender** (gratis) con simulación de tela, o el sistema de ropa de MetaHuman | Propio | Marvelous Designer (de pago) solo si Blender no llega; antes, propuesta con su coste |
| Animación | *Motion matching* de Unreal; capturas propias o de bancos con licencia clara | Por elegir | Gestos de la época (moler, hilar, danza de las *caetrae*) que no existen en ningún banco: hay que grabarlos o hacerlos a mano |
| Vegetación y rocas genéricas | **Quixel Megascans** en **Fab**; **Poly Haven** (CC0) | Según la prensa de noviembre de 2026, Megascans vuelve a ser gratis con la licencia estándar de Fab, que permite cualquier motor [SIN VERIFICAR: fab.com no resolvía desde la nube] | **Elegir por especie:** solo *Quercus robur*, *Ulex*, *Cytisus*, *Erica*, *Pteridium*, *Alnus*, *Corylus*… Una planta «parecida» de otro continente es un anacronismo |
| Vegetación procedural | **Quixel Megaplants** (Unreal 5.7 y posteriores, según la prensa) | Por comprobar | Ver si sus especies sirven o son de otras regiones |
| Piedra del cerro | **Fotogrametría propia** en Castrolandín: granitoide del Grupo de Lage, con caras partidas y líquenes | Propia (CC0 del estudio) | Necesita a alguien en el sitio (5.4) |
| Objetos de la época | Modelado propio: molino de vaivén, telar, vasijas a mano, *caetra*, puñal de antenas, fíbula, husos… | Propio | Se puede empezar en la nube (5.3) |

**Presupuesto de rendimiento:** lo fija Antía cuando mida el PC (ADR 0014; tareas-pc §1). Hasta entonces, el arte se prepara con **niveles de detalle** desde el principio: personas a 3 distancias, vegetación con impostores lejos y humo por partículas baratas a distancia.

### 5.2 Licencias: reglas

- Solo **CC0**, **CC BY** (anotada en `docs/licencias.md` con su atribución), la **licencia estándar de Fab** (leída en el PC el día de la descarga y anotada) o **material propio**.
- **Nada de otros juegos**, ni texturas, ni modelos, ni capturas como textura.
- Las fotos de referencia (museos, yacimientos) se **enlazan**, no se copian al repositorio, salvo que sean propias o tengan licencia libre.
- Lo de pago (Marvelous Designer o packs de Fab) se propone a Breogán con su coste y su alternativa gratuita.

### 5.3 Qué se hace ya en la nube (Blender) y qué necesita el PC

**En la nube, ya:**
- Láminas de **paleta** y de **tipos de persona** (hechas: `tools/render/paleta.py`, `lamina_paleta.py` y `tipos.py`).
- **Objetos de la época** modelados en Blender y exportados a glTF o FBX con licencia propia: molino de vaivén, telar de pesas, vasijas, *caetra*, fíbula y husos. Es el siguiente paso útil.
- **Mapa de alturas** de 16 bits y **máscaras de vegetación** (pendiente, altura, distancia al río y uso del suelo) desde el MDT, listos para el Landscape y el PCG de Unreal.
- Renders de estudio con la **vegetación del año 1** (tocones, rozas, monte de tojo y xesta) y la **casa por dentro** con humo, para fijar la luz antes de Unreal.
- Más animales: caballo pequeño y fauna salvaje (cerdo, cabra y perro ya están, 16-12-2026).

**En el PC (Unreal):** todo lo que lleva Nanite, Lumen, MetaHuman, Fab o Megascans, la ropa simulada, la animación y la medida del rendimiento.

### 5.4 Peticiones para `docs/tareas-pc.md` (las integra Breogán)

1. **Comprobar licencias en el PC:** el EULA de Unreal en lo que toca a MetaHuman (uso en el juego y límites) y la licencia estándar de Fab con Megascans (que sea gratis y para cualquier uso en el juego). Anotar la fecha y el texto en `docs/licencias.md` antes de descargar nada. Desde la nube no abren fab.com, cgchannel.com ni digitalproduction.com.
2. **Instalar el plugin de MetaHuman** con Unreal y hacer una **cara de prueba** con la estatura y la complexión de la sección 2.1 (155 o 163 cm), para ver hasta dónde llega el editor de cuerpos.
3. **Inventario de especies en Fab:** buscar *Quercus robur*, *Ulex europaeus*, *Cytisus scoparius*, *Erica*, *Calluna*, *Pteridium*, *Alnus glutinosa*, *Corylus avellana*, *Fraxinus*, *Salix*, *Rubus* y *Sambucus*, y anotar cuáles existen y con qué licencia. Lo que falte se modela.
4. **Prueba de luz en Unreal:** una cabaña redonda de 4 m con la puerta como única luz, hogar y humo bajo el cono; medir el coste de Lumen y de la niebla volumétrica. Es la primera comparación seria con *KCD II* y la base del presupuesto de Antía.
5. **Fotogrametría de Castrolandín (opcional; solo si el director o alguien cercano puede ir a Cuntis):**
   - de 200 a 400 fotos con el móvil de piedras sueltas del cerro, de un tramo de zócalo y del suelo;
   - con luz nublada y sin tocar ni mover nada del yacimiento;
   - procesado con RealityScan o RealityCapture (de Epic; licencia por comprobar).
   - Da la piedra real del cerro, que ninguna biblioteca tiene.
6. **Permitir en el entorno de la nube** `www.fab.com` y `www.metahuman.com`, para leer las licencias sin esperar al PC. La 0020 permitió Fab, pero `www.fab.com` no resolvía el 16-12-2026: quizá solo está permitido el dominio sin `www`.

---

## 6. Lista de comprobación de anacronismos visuales

Se pasa **en cada render** antes de enseñarlo. Si algo falla, no se enseña o se dice en el pie. Base: IA §2.11, §4.5 y §5.

**Pie de imagen**
- [ ] Dice el año o la fase que representa, y qué es dato (relieve, planta) y qué es reconstrucción (alzados, cubiertas, vegetación, gente).

**Personas (año 1)**
- [ ] Nada de oro: ni torques, ni arracadas, ni diademas, ni pulseras.
- [ ] Nada de lino blanco, camisas, botones, pantalones ni calzas largas.
- [ ] Nada de tartán, kilt, faldas plisadas masculinas, pintura azul ni tatuajes.
- [ ] Nada de cascos (con o sin cuernos), malla, espadas largas, druidas de blanco, capuchas de monje ni hoces de oro.
- [ ] Ningún collar de hierro con varillas en la cabeza.
- [ ] Los hombres, mayoritariamente de oscuro; las mujeres, con vestido largo y color apagado; el pelo, largo en todos.
- [ ] Los colores, apagados y gastados: ningún tinte saturado ni uniforme. El azul y el verde, rarísimos.
- [ ] El calzado, ninguno o un zapato bajo de cuero atado: ni botas con tacón, ni zuecos.
- [ ] La ropa, usada: sin brillo ni planchado.

**Casa y croa (año 1)**
- [ ] Nada de teja, cal, mortero, chimeneas, ventanas con cristal ni puertas con bisagras de hierro.
- [ ] Nada de piedra labrada con sogueados, trísqueles o rosetas, *pedras formosas*, saunas, casas con vestíbulo ni recintos con patio.
- [ ] Los tejados, de paja de escanda o cebada, o de junco, xesta o brezo; **nunca colmo de centeno**.
- [ ] Ningún hórreo, cabazo, cruceiro ni palloza.
- [ ] Ningún molino de agua; el rotatorio, como mucho, como novedad vista en otro castro.
- [ ] La cerámica, a mano y oscura: ni torno rápido, ni estampillado, ni vidriado, ni *sigillata*, ni ánforas romanas.
- [ ] Ninguna moneda, escritura ni inscripción.
- [ ] Ningún estribo, herradura, silla de arzón, carro de ruedas de radios ni rodada.
- [ ] Ninguna colmena de corcho ni de otro tipo.
- [ ] Ninguna herramienta moderna: ni yunque de cuerno, ni sierras de metal, ni tijeras de esquilar, ni cubos de duelas con aros de hierro.
- [ ] Ningún cencerro ni campana.

**Paisaje y plantas**
- [ ] Ningún eucalipto, pinar ni pino en hilera, castañar o *souto*, mimosa, acacia, robinia, plátano de sombra, chumbera ni pita.
- [ ] Ni maíz, patata, judía, calabaza, tomate, pimiento, centeno, lino ni nogal o laurel (en el año 1).
- [ ] El robledal, aclarado y con tocones cerca del castro; el monte, de tojo, xesta y brezo; la ribera, de alisos.
- [ ] La floración y el estado del campo, de acuerdo con el mes del render (sección 3.2).

**Animales**
- [ ] Ni gallinas, gatos, asnos, mulos, patos ni ocas. (Conejos: no se ponen por ahora, sin verificar en el Noroeste, pero no son anacronismo.)
- [ ] Ni cabra montés, rebeco, uro, caballo salvaje ni castor.
- [ ] Las vacas, de 1,01 a 1,16 m; las ovejas, de 45 a 60 cm y de colores mezclados; los cerdos, oscuros, peludos y con aspecto de jabalí.
- [ ] Ningún animal con herraduras, marcas, crotales ni cencerros.

**Comparación con la referencia (sección 1)**
- [ ] Ninguna sombra negra pura y ninguna superficie limpia de más.
- [ ] Ningún objeto sin dueño ni uso.
- [ ] El render, mirado junto a la ortofoto, el plano o la foto del yacimiento cuando representa un lugar real.

---

## Fuentes y referencias

- **Historia (todo lo histórico de este documento):** [`indumentaria-y-aspecto.md`](../historia/04-hierro-castreno/indumentaria-y-aspecto.md), con las fuentes que cita (Estrabón III 3, 6–7 y Diodoro V 33–34 en la traducción de Loeb; Parcero-Oubiña et al. 2009; Peña Santos 1992; analogías de Huldremose, Tollund, Gerum, Hallstatt y Dürrnberg). Además: `../historia/paleoambiente.md`, `../historia/04-hierro-castreno/ganado-rebanos-y-manejo.md`, `caza-pesca-recoleccion-y-fauna.md`, `economia-dieta-y-calendario.md` y `../historia/castros/castrolandin.md`.
- **Sonido coherente con la imagen:** `../diseno/sonido.md` (Uxía).
- **Referencias de calidad** (vistas el 16-12-2026, solo enlaces): [Kingdom Come: Deliverance II](https://kingdomcomerpg.com/); [GamingBolt, análisis técnico de *KCD II*](https://gamingbolt.com/kingdom-come-deliverance-2-tech-analysis-ps5-vs-pc-comparison-graphics-overview-and-more); [PC Gamer, rendimiento de *KCD II*](https://www.pcgamer.com/hardware/kingdom-come-deliverance-2-performance-analysis-scalable-frame-rates-decent-graphics-and-barely-a-stutter-in-sight); [Manor Lords](https://manorlords.com/); [Total War: Attila](https://www.totalwar.com/games/attila/); [Butser Ancient Farm](https://www.butserancientfarm.co.uk/).
- **Licencias de herramientas** (solo resúmenes del buscador, [SIN VERIFICAR] en el texto original):
  - EULA de MetaHuman y de Unreal: <https://www.unrealengine.com/eula/mhc> y <https://www.metahuman.com/license>;
  - el cambio de junio de 2025 (MetaHuman se rige por el EULA de Unreal desde la 5.6), según la prensa del sector;
  - el traspaso de Quixel a Fab: <https://forums.unrealengine.com/t/quixel-to-fab-transition-faqs/2033839>;
  - la vuelta de Megascans gratis en noviembre de 2026, según cgchannel.com y digitalproduction.com, bloqueados desde la nube.
