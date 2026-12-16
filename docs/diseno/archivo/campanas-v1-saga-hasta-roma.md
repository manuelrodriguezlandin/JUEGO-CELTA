> **Archivado el 16-12-2026** (Roi). Versión de `campanas.md` anterior a las decisiones [0038](../../decisiones/0038-campanas-alcance-derrota-e-historia.md) y [0039](../../decisiones/0039-campana-tutorial-dinastia-y-diplomacia.md): la saga de Castrolandín en siete capítulos, de la fundación a Roma, con la estructura general de campaña. Con 0039, Castrolandín es una campaña tutorial corta y sin Roma, y los capítulos 3–7 pasan a ideas para otras campañas (`../campanas.md`, apéndice A). Se conserva porque los capítulos 4–7 llevan la revisión de Iria del 16-12 (bases, distancias, certezas) y servirán para la campaña de Roma. No es diseño vigente.

# Campañas · Documento de diseño (estructura general y campaña de Castrolandín)

_Roi (jugabilidad), 16-12-2026. Segunda parte del encargo de [0036](../../decisiones/0036-menus-campanas-mapa-faccion-roma.md) §1: «empezar a crear campañas, rollo campaña de castro landin y montar una historia con objetivos y eventos, rollo total war». Orden de trabajo, decidido por el director (pregunta 10, «a»): los menús y la campaña de Castrolandín se hacen **al cerrar el año jugable de la Fase 1**, primero en `galsim_texto` y luego en Unreal; el mapa grande, las facciones y Roma se diseñan ya y se construyen en sus fases (3–5 y 7). Este documento da ese orden por supuesto: el capítulo 1 se hace ya; los demás, cuando existan sus sistemas, y las campañas con Roma son de la Fase 7._

**Cómo leerlo.**
- **Decidido:** con su decisión. **Provisional (P200–P209):** detalle aplicado con la recomendación del estudio (0020 §2); tabla en §13. **Propuesta:** el resto, de Roi.
- **Preguntas de rumbo:** tres, en §9, con el formato completo de 0032 §6 y la postura de Iria (revisión del 16-12). Las tres cambian cómo es la campaña para el jugador, y ninguna bloquea el capítulo 1.
- **→ Iria:** todo suceso o texto con contenido histórico. Ella lo revisa antes de que entre en el juego; aquí no se da nada por cierto que no esté en la biblia con su certeza.
- **Medidor:** cada objetivo dice qué cifra de la simulación lo comprueba y si **mide ya** (existe hoy en el núcleo) o **medirá** (con qué sistema).

---

## 0. En una frase

Una campaña es una historia en capítulos puesta encima del mismo mundo vivo: cada capítulo propone a la comunidad un objetivo que ella misma querría (techo, comida, hijos, paz con los vecinos, seguir existiendo), unos sucesos escritos que protagoniza la gente de la partida y un final; lo demás lo pone la simulación.

## 1. Objetivo y sensación de juego

**Qué toma de *Total War*** (sin copiar contenido): la **dirección** (siempre sabes qué persigues y por qué), la **cadena de objetivos** con su premio, los **sucesos con dilema** que interrumpen el plan, y la **victoria corta y la larga** (la corta, cuando el proyecto está asentado; la larga, cuando la historia entera se ha cumplido). De *Crusader Kings*, los sucesos protagonizados por personajes que el jugador ya conoce y el linaje que sigue tras la muerte. De *RimWorld*, el narrador que dosifica los sucesos para que no se amontonen.

**Qué no toma:** los objetivos que obligan a jugar **contra** la simulación (en *Total War*, «conquista tal región en diez turnos»). Aquí un objetivo que la comunidad no querría por sí misma sería una orden encubierta, y el organizador no manda (0018 §10).

**Sensación que buscamos:**
- **Una historia, no una lista.** Cada capítulo abre con una estampa y cierra con lo que ha cambiado; el jugador recuerda «el invierno en que los de Boutia casi se vuelven al castro viejo», no «cumplí el objetivo 3».
- **Objetivos que son de la gente.** El principal de cada capítulo es lo que preocupa al castro en ese momento; los secundarios, a menudo, son **encargos** de una casa concreta («Boutia te pide que la asamblea apruebe racionar»).
- **Fallar también cuenta una historia.** Un objetivo fallado no acaba la partida (pregunta 12, ★): abre otra rama, más dura.
- **La gente es la de tu partida.** Los sucesos no traen personajes escritos: los protagoniza quien esté en esa situación en tu mundo.
- **La historia real, al final.** Al cerrar la campaña, el códice cuenta qué pasó de verdad en Castrolandín y qué no se sabe.

## 2. Qué ve y qué hace el jugador

- **Al empezar un capítulo:** la estampa de carga (`menus.md` §3.7): una lámina y 3–5 líneas en la voz del códice, con fechas.
- **Siempre:** el objetivo principal en la barra del gestor (`menus.md` §4.1) y, con H, el panel de Historia (S15): capítulo, objetivos con su estado y su causa, sucesos vividos.
- **Cuando salta un suceso de campaña:** una ventana como la de los dilemas del prototipo (§2.4): contexto en 3–4 líneas, opciones como las diría la gente, **lo que pasará si no dices nada** y su «¿Qué se sabe?». Si el suceso toca a una persona, un botón «Llevar a…» para vivirlo desde dentro.
- **Al cumplirse o vencer el objetivo principal:** la pantalla de fin de capítulo (S16): qué se cumplió, qué no y por qué, cómo queda el castro, y **seguir jugando** o **saltar al siguiente capítulo** (§3.5).
- **Al final:** victoria corta (capítulo 2), victoria larga (capítulo 7) o castro perdido (S17), y en los dos primeros casos, **seguir en partida libre**.

## 3. Estructura general de una campaña (propuesta; detalle provisional P200–P205)

### 3.1 Capítulos

Cada capítulo lleva:

| Campo | Qué es | Ejemplo (capítulo 1) |
|---|---|---|
| **Fechas** | Cuándo empieza y su plazo natural (una estación, un año, una década) | Del 20-3-300 al 20-3-299 a. C. |
| **Estampa** | 3–5 líneas en la voz del códice | «Seis casas suben al cerro…» |
| **Situación** | Si continúa la partida o, más adelante, una situación preparada (pregunta 11) | La fundación (`create_founding`) |
| **Objetivo principal** | Uno, con medidor y plazo | «Que el cerro sea casa» |
| **Secundarios** | De 2 a 4; algunos nacen de sucesos (encargos) | «Nadie pasa el hueco con hambre» |
| **Sucesos de campaña** | De 6 a 10, con condiciones (§3.3) | «Lo que pide Boutia» |
| **Cierre** | Cuándo se cierra y qué cuenta la pantalla S16 | Los primeros pastos del año 2 |
| **Sistemas que necesita** | Qué tiene que existir para que se pueda jugar | Lo que hay hoy + la construcción para el techo |

### 3.2 Objetivos (provisional, P200 y P201)

**Cuatro tipos**, todos comprobables con una cifra de la simulación:
- **Llegar a:** un estado en una fecha («el 20-3-299, todas las casas siguen en el cerro»).
- **Mantener:** que algo no pase durante un plazo («ninguna casa entra en el dilema 1 antes de la siega»).
- **Que ocurra:** un hito («la primera casa de piedra terminada»).
- **Decidir:** elegir en un suceso; cualquier opción lo cumple, y cada una tiene su consecuencia.

**Reglas:**
- **Plazos del calendario, no de turnos:** «antes de la siega», «antes del invierno», como los diría la gente.
- **El estado se ve con la misma información imperfecta del juego:** en horquilla y con su causa («○ En marcha: la casa de Boutia va justa, unas 2–4 semanas»).
- **Premios dentro del mundo y con base** (P201): confianza de las casas, prestigio ante los vecinos, un regalo de parientes del castro viejo cuando la reciprocidad lo justifica (→ Iria), un hito en la crónica. **Nunca** multiplicadores («+10 % de cosecha») ni recursos que caen del cielo.
- **Fallar** (P202, si el director elige b en la pregunta 12): el objetivo se marca ✕ con su causa y abre su rama (otros sucesos, a veces más duros); el capítulo se cierra igual en su fecha.

### 3.3 Sucesos de campaña (provisional, P203 y P205)

| Campo | Qué es |
|---|---|
| **Condiciones** | Estado de la simulación que lo dispara (una casa con menos de 6 semanas antes de la siega; el primer nacimiento en el cerro). **Sin fecha fija**, salvo los históricos documentados, que van en su ventana (ficha de Iria, `05-conquista-romana.md`) |
| **Protagonista** | Lo elige la simulación por una regla (la cabeza de la casa más corta de comida; la primera madre del cerro). Nunca un personaje escrito con nombre fijo (pregunta 13, ★) |
| **Texto** | Plantilla con huecos (nombre, parentesco, cifras en palabras), con la guía de habla de Iria (P2): sin meses ni «Alto do Castro» en boca de nadie |
| **Opciones** | De 2 a 4, más «no decir nada», con lo que pasará en cada caso |
| **Efecto** | **Solo con lo que ya existe:** una propuesta a la asamblea, una orden de la cola (ADR 0022), un cambio de confianza, un objetivo nuevo, una ayuda de comida entre casas. El suceso no toca la simulación por detrás |
| **Certeza** | Su etiqueta y su «¿Qué se sabe?» (entrada del códice) |
| **Tipo** | **Con decisión** o **hito** (sin decisión: una línea en la crónica y, si toca, «Llevar a…») |

**Ritmo** (P203): como mucho **un suceso de campaña con decisión por estación**, nunca el mismo día que una asamblea o un dilema de la simulación (si coinciden, espera al día siguiente). Los hitos no tienen límite, pero se agrupan en el parte. Base: el prototipo quiere 12–15 decisiones por año, ninguna de trámite (§1 del prototipo); las cuatro asambleas y los tres dilemas ya dan unas 10.

### 3.4 Ganar, perder y seguir (pregunta 12)

Con la ★ de la pregunta 12:
- **Victoria corta:** cerrar el capítulo 2 con el castro hecho. **Victoria larga:** cerrar el capítulo 7 con la comunidad viva.
- **Derrota:** solo si **el castro se pierde**: no queda nadie, o todos se han vuelto al castro viejo o se han ido. Es un desenlace legítimo (0008 §3).
- **Morir la tuya no es derrota** (0025 §1, 0008 §3): S18, ¿con quién sigues?
- **Tras ganar,** se sigue en partida libre si se quiere, como en *Total War*.

### 3.5 Saltos entre capítulos (provisional, P204)

Entre el capítulo 2 (hacia el 290 a. C.) y el 3 (siglo II a. C.) hay más de un siglo. Al cerrar un capítulo, el jugador elige:
- **Seguir jugando** esos años, en partida libre dentro de la campaña, hasta que llegue el siguiente; o
- **Saltar:** el mundo corre a toda velocidad con «lo que harían sin ti» (las casas deciden solas, como en los criterios de la comida), y **se para solo en lo grave** (hambre en el castro, amenaza de perderlo, muerte de la tuya) para preguntar si se quiere jugar ese momento. Al llegar, una crónica del salto: generaciones, personas que marcaron esos años, lo que cambió.
- **Tu linaje sigue:** si la tuya muere durante el salto, pasa a su hijo o hija mayor vivo (0025 §1), y se cuenta.
- **Por qué así:** saltar sin paradas podría hacer perder el castro sin haber jugado; obligar a jugar 140 años sería un muro. El salto con paradas en lo grave es lo que hace *Crusader Kings* con su linaje, con la simulación de verdad debajo (100 años de 15 000 personas en menos de 20 s, ADR 0029).

### 3.6 Relación con el director de sucesos (Fase 7)

Es **un solo sistema** con tres fuentes:

| Fuente | Qué es | En campaña | En partida libre |
|---|---|---|---|
| **Emergentes** | Los dilemas que nacen del estado (hambre, lluvia en la siega, la casa que no cumple; `un-ano-en-castrolandin.md` §3.4) | Sí | Sí |
| **Históricos** | La ficha de Iria (E0–E13 de `05-conquista-romana.md`): ventana, condiciones, variantes | Sí, con el marco local del capítulo | Sí (cuando exista la Fase 7) |
| **De campaña** | Los de este documento: locales, la mayoría reconstrucciones | Sí | No (P209) |

- **Consecuencia práctica:** la campaña de Castrolandín **adelanta el motor** del director de sucesos (condiciones, ventana, opciones, efecto por la cola, certeza). La Fase 7 le añade los históricos y la IA romana, sin rehacerlo.
- **Prioridad el mismo día:** emergente grave (hambre) > histórico > campaña. El narrador del ritmo (P203) vale para los tres.

### 3.7 Lo que necesita el núcleo (para Antía; la forma es suya)

- **Datos:** `data/campanas/castrolandin.json` (capítulos, objetivos, sucesos), con `certeza` y `fuentes` como el resto de `data/`, su cargador y su validador.
- **Un sistema de campaña** con estado (objetivos, sucesos vistos, rama), guardado en la partida y en la huella, con su flujo de azar propio (p. ej., etiqueta `CAMP`) para elegir protagonista sin tocar el azar del resto.
- **Medidores = consultas de solo lectura** sobre lo que ya hay (población, `kMove`, `kFoodShortage`, `kBirth`, `kDeath` con su causa, confianza, semanas de reserva, superficie sembrada) y, más adelante, la construcción y las habilidades.
- **Respuesta a un suceso:** una orden de la cola (propuesta: un tipo genérico «responder a un suceso de campaña», p0 = suceso, p1 = opción), con efecto al día siguiente como los dilemas (`un-ano-en-castrolandin.md` §4.1).
- **Prueba:** una campaña sin respuestas debe dar la misma huella al repetirla; y guardar → cargar → seguir, idéntico (reglas de `tecnico.md`).

## 4. La campaña de Castrolandín: «Los del cerro nuevo» (primera pasada; nombre provisional, P208)

### 4.0 El arco y su base

La campaña cuenta la vida de un castro real **de su fundación a su final**, y cada capítulo se apoya en lo que dice su ficha (`historia/castros/castrolandin.md`):

| Lo que dice la ficha | Certeza | Capítulo |
|---|---|---|
| Fundación por un grupo de Alto do Castro hacia el 300 a. C. | [RECONSTRUCCIÓN] (opción b de la ronda 4, compatible con las dos cronologías; la fundación del s. IV a. C. solo por el resumen de un póster de 2015 y la Deputación, [SIN VERIFICAR]) | 1 y 2 |
| Alto do Castro, activo en los ss. IV–III a. C. y en los ss. II–I a. C., hasta el cambio de era | [CONSENSO] (ficha de Alto do Castro) | 1 a 6 |
| Fase probablemente del s. II a. C.: fondo de cabaña de materiales perecederos y una pequeña construcción oval de piedra | [CONSENSO] (leído: Parcero-Oubiña et al. 2009: 100) | 3 |
| Ocupación principal, de inicios del s. I a. C. a finales del s. I d. C. | [CONSENSO] (leído) | 5, 6 y 7 |
| Arracada de oro y placa de oro y plata con filigrana, enterradas a propósito según los excavadores; cuentas de pasta vítrea | [CONSENSO] (leído); procedencia del vidrio, [SIN VERIFICAR] | 5 y 6 |
| En época romana, tierra de los *Cileni*; *Aquae Celenae* = Caldas de Reis, a 8,2 km | [RECONSTRUCCIÓN] probable; la mansión, [CONSENSO] | 7 |
| Edificio rectangular «de patrón romano» | [SIN VERIFICAR]: no se usa hasta comprobarlo | (7) |
| Fin de la ocupación principal a finales del s. I d. C. | [CONSENSO] (leído: Parcero-Oubiña et al. 2009: 100); que fuera un abandono «casi total», [SIN VERIFICAR] (solo divulgación; ninguna fuente leída describe el abandono) | Epílogo |

| N.º | Capítulo | Fechas | De qué va | Sistemas que necesita | Cuándo se puede jugar |
|---|---|---|---|---|---|
| 1 | **El cerro nuevo** | 300–299 a. C. | El primer año: techo, comida, la primera siega | Lo de hoy (asamblea, comida, agenda, fiestas) + el techo de la construcción | **Al cerrar la Fase 1** (fila «1 bis» de `ESTADO.md`) |
| 2 | **Echar raíces** | 299–c. 290 a. C. | Diez años: cabañas definitivas, el recinto, los primeros hijos del cerro, el segundo hueco. **Victoria corta** | Construcción (Fase 2), habilidades (0034), relación con Alto do Castro | Fase 2 |
| 3 | **El castro de piedra** | s. II a. C. | La primera piedra; crecer o partir | Construcción en piedra, economía con vecinos (Fase 3), segregación de grupos | Fases 2–3 |
| 4 | **Noticias del sur** | 138–136 a. C. | Bruto llega al Miño; el cerro, lejos, oye y decide | Política (Fase 5), director de sucesos | Fases 5–7 |
| 5 | **Velas en la costa** | 61–60 a. C. | El castro grande; la flota de César pasa hacia el norte | Economía y comercio, Roma | Fase 7 |
| 6 | **La guerra de Augusto** | 29–19 a. C. | Seguir siendo: pactar, esconder, resistir | Guerra (Fase 6), Roma | Fase 7 |
| 7 | **Bajo Roma** | c. 15 a. C.–c. 15 d. C. | El censo, el tributo, el camino nuevo. **Victoria larga** | Roma y su territorio (0036 §1 puntos 6–8) | Fase 7 |
| — | **Epílogo** | s. I d. C. | Lo que pasó de verdad: el fin de la ocupación | — | Con el 7 |

### 4.1 Capítulo 1 · El cerro nuevo (300–299 a. C.), completo

**Estampa** (voz del códice; → Iria):
> Primavera del 300 a. C., valle del Umia. En el castro que hoy llamamos Alto do Castro no caben todos. Seis casas suben al cerro de enfrente, a menos de un kilómetro, con su ganado, la simiente y el grano que les queda del invierno. No sabemos cuándo se fundó de verdad Castrolandín; aquí lo fundan ellas.

**Situación:** la fundación de hoy (`create_founding`, `un-ano-en-castrolandin.md` §3.1), con la agenda, la asamblea y la comida encendidas.

**Objetivo principal: «Que el cerro sea casa»** (tipo «llegar a»; plazo: los primeros pastos del año 2, el 20-3-299 a. C.).

| Condición | Medidor | ¿Mide ya? |
|---|---|---|
| Todas las casas fundadoras siguen en el cerro (ninguna se ha vuelto al castro viejo) | Mudanzas `kMove` de Castrolandín a Alto do Castro con un motivo «vuelve» que hoy no existe | **Medirá:** hace falta que una casa pueda decidir volver (`construccion.md` §6.1, P64: dormir en el castro viejo, y la regla de cuándo se queda allí). Hasta entonces, «el castro sigue habitado», que se cumple casi siempre |
| Todas las casas, con cabaña con techo (P65) | Indicador `sin_techo` de la asamblea | **Medirá:** hoy es un sustituto igual para todas (P91); lo da la construcción |
| La siembra de invierno, hecha | Superficie sembrada de invierno en el otoño ≥ la que había al llegar (5,1 ha) | **Mide ya** (superficie por casa de `FoodSystem`) |

**Secundarios:**

| Objetivo | Tipo y plazo | Medidor | ¿Mide ya? | Calibración |
|---|---|---|---|---|
| **«Nadie pasa el hueco con hambre»** | Mantener, hasta la siega del año 1 | Ningún `kFoodShortage` (dilema 1) del castro hasta la trilla | **Sí** | **Medido** (`galsim_food_criteria`, 200 semillas, año normal, 16-12): se cumple en el **23,5 %** sin órdenes, el **69 %** con la ración prudente (90 %) desde la primavera y el **94 %** con la corta (80 %), que cuesta ánimo y trabajo (C4, C5). Está donde lo queremos (P207): difícil sin hacer nada, alcanzable pagando un precio |
| **«Que te escuchen»** | Llegar a, el 20-3-299 | Al menos 4 de las 6 casas te escuchan «bastante» o más | **Sí** (confianza de la casa, `kTrustChange`) | Sin medir |
| **«Simiente para crecer»** | Llegar a, al acabar la siembra de otoño | Sembrar en otoño la superficie completa de invierno (unas 7,3 ha, §3.8 del prototipo) sin comerse la simiente | **Sí** (superficie sembrada; `kSeedEaten`) | Sin medir; es el «comer o sembrar» de §3.8 |
| Encargos (de los sucesos) | Los que abran S1.2 y S1.5 | Los de cada suceso | — | — |

**Premios** (P201; revisado por Iria, 16-12): cumplir el principal hace que la próxima vez que se pida algo al castro viejo (la yunta de la asamblea de primavera) salga con más facilidad, **porque han visto que devolvéis las jornadas**: se presta a quien puede devolver. La crónica lo cuenta con esa causa («Los del castro viejo prestan la yunta: han visto que el cerro devuelve lo que pide») y nunca como un trato de favor sin motivo; la condición es la propia reciprocidad: **cumplir el principal y haber devuelto lo que se debía** al castro viejo (las 7 jornadas de la yunta o las de la ayuda en la siega, `asamblea-datos.md`). Si no se le pidió nada, no hay premio («Aún no os han visto devolver nada»); si se debe y no se ha devuelto, la próxima petición sale **más difícil**, con la causa a la vista. **Medirá:** la respuesta del castro viejo llega con las relaciones entre castros (`asamblea-datos.md`, `yunta`). El «¿Qué se sabe?» dice que la *roga* con la cuenta guardada es una analogía de los ss. XIX–XX (García Ramos 1909; `cooperacion-y-conflicto.md`), [RECONSTRUCCIÓN]. «Nadie pasa el hueco con hambre», **todas las casas suben un grado de confianza** (te lo agradecen). «Simiente para crecer» no tiene premio aparte: el premio es la cosecha del año 2.

**Sucesos de campaña:**

| N.º | Suceso | Tipo | Cuándo (condición) | Protagonista | Opciones y efecto | Certeza |
|---|---|---|---|---|---|---|
| S1.1 | **El primer fuego** | Hito | El día de la llegada | — | El primer hogar encendido en el cerro, como **faena** (no como rito de fundación: no hay base para uno); la fiesta de los primeros pastos va aparte, con su entrada (§3.6 bis, P149). «Llevar a…» la persona que enciende el fuego | Revisado por Iria (16-12): sin rito inventado; la fiesta, [RECONSTRUCCIÓN] en su ficha del códice |
| S1.2 | **Lo que pide** (la casa más corta) | Decisión → encargo | La primera casa que baja de 6 semanas de comida antes de la siega, si no hay norma de ración | Cabeza de esa casa | a) Llevarlo a la asamblea: objetivo nuevo «que salga una norma de ración» (premio: su confianza sube). b) Pedir a la casa con más comida que le preste (ayuda entre casas, `kFoodHelp`). c) Nada: entra antes en el dilema 1 | Sin contenido histórico (la ayuda entre casas es la *roga* de 0018 §6) |
| S1.3 | **El primer nacido en el cerro** | Hito | El primer `kBirth` en Castrolandín | La madre | Línea en la crónica, «Llevar a…» la madre o el padre | Sin contenido histórico |
| S1.4 | **El primer muerto en el cerro** | Hito | La primera muerte en Castrolandín | La familia | Línea sobria en la crónica y el «¿Qué se sabe?»: casi no conocemos cómo trataban a sus muertos | **→ Iria:** los enterramientos son casi invisibles (`guerra-creencias-y-comercio.md` §3.4, [CONSENSO]); el juego no inventa rito: «Lo despidieron los suyos» y el códice |
| S1.5 | **Los que se quieren volver** | Decisión → encargo | Otoño (a la asamblea de otoño), una casa sin techo o con menos de 8 semanas y que te escuche «poco» | Cabeza de esa casa | a) Proponer que la obra común sea su cabaña (objetivo: que esté antes del invierno). b) Que pasen el invierno en el castro viejo y vuelvan en primavera (P64). c) Dejarlos ir: el principal se falla y se abre la rama «una casa menos» | → Iria: que una casa vuelva al castro de sus padres (`residencia-y-herencia.md`, 0012) |
| S1.6 | **La lluvia sobre la mies** | — | Es el dilema 2 del prototipo: **no se duplica**; la campaña solo lo cuenta en la Historia | — | — | — |
| S1.7 | **El primer invierno** | Hito | Solsticio de invierno | — | Estampa corta; asamblea de invierno | Sin contenido histórico nuevo |
| S1.8 | **Los primeros pastos del año 2** | Cierre | 20-3-299 a. C. | — | Pantalla S16 con el balance del año (§2.5 del prototipo) y «lo que habría pasado sin ti» | — |

**Rama si se falla el principal:** «Una casa menos». El año 2 empieza con cinco casas y Alto do Castro más grande; el capítulo 2 tiene su suceso de vuelta («Los que se volvieron preguntan si hay sitio», si el castro tiene cabañas libres).

### 4.2 Capítulo 2 · Echar raíces (299–c. 290 a. C.), primera pasada · victoria corta

**Estampa** (→ Iria): el segundo año en el cerro; el grano del primer año tiene que llegar a la siega.

| | Contenido | Medidor | ¿Mide ya? |
|---|---|---|---|
| **Principal: «Un castro de verdad»** (c. 290 a. C.) | Todas las casas con su cabaña definitiva; el recinto con su parapeto y foso al este (la plantilla documentada de `construccion.md` §5.3: [CONSENSO] la forma, Ayán coord. 2002: 51; su fecha, desconocida); tantas personas como al fundarlo o más | Obras terminadas; población | Medirá (construcción); la población, sí |
| «El segundo hueco» | Ninguna casa en el dilema 1 en el hueco del año 2 | `kFoodShortage` del 20-3 a la trilla del año 2 | **Sí**, pero hoy **no se puede cumplir**: con el año 1 normal, el 99 % de las partidas tiene alguna casa en el dilema 1 en ese hueco, y con la ración prudente, el 95 % (maqueta del 16-12, `un-ano-en-castrolandin.md` §3.7.1). Hay que revisar el segundo hueco antes de usar este objetivo |
| «Un oficio que no tenemos» | Alguien del castro con Metal 3 o más (hoy: «Nadie forja: para reparar, a Alto do Castro») | Habilidades (0034) | Medirá |
| «Casarse fuera» | La primera unión con alguien de un castro que no sea Alto do Castro (Castrovite, el vecino documentado) | `kUnion` con origen en otro castro | Medirá (vecinos de la Fase 3) |

Sucesos (primera pasada): **El monte compartido** (los del castro viejo se quejan del ganado del cerro en su monte: compartir por turnos, ceder, plantarse; → Iria, `cooperacion-y-conflicto.md`), **La casa nueva** (una pareja joven quiere casa propia; residencia de 0012), **La que cura** (solo una persona sabe curar: ¿quién aprende?; `salud-medicina-y-curacion.md`, → Iria), **Pedir al castro viejo** (solo si llega un año malo: el parentesco como seguro, → Iria), **Los que se volvieron** (rama del capítulo 1).

**Cierre:** **victoria corta** («El castro está hecho»). Pantalla S17 con la opción de seguir en la campaña (capítulo 3) o en partida libre.

### 4.3 Capítulo 3 · El castro de piedra (s. II a. C.), primera pasada

Tras el salto (§3.5), unas cinco generaciones después. **Base:** la fase del s. II a. C. con una pequeña construcción oval de piedra (leído, [CONSENSO]).
- **Principal:** «La primera piedra»: la primera casa de piedra del castro (construcción en piedra; medirá).
- **Secundarios:** «Crecer o partir»: si el castro pasa de cierto tamaño, un grupo se va a fundar otro (0008 §3: la segregación es un desenlace real), como hicieron los fundadores; «Sal y metal»: intercambios con los vecinos (Fase 3).
- **Sucesos (→ Iria):** **Los que se van** (el eco de la fundación, ahora desde el otro lado), **Alto do Castro** (sigue activo en los ss. II–I a. C., [CONSENSO]: vecino, pariente o rival), **El cantero** (quién sabe asentar piedra; habilidades).

### 4.4 Capítulo 4 · Noticias del sur (138–136 a. C.), primera pasada

**Base:** la expedición de Bruto llega al Miño (`05-conquista-romana.md` §3; [CONSENSO] el itinerario general, [DEBATIDO] el detalle). Castrolandín queda a unos 50 km en línea recta del punto más cercano del Miño (hacia Ribadavia) y a 60–90 km del bajo Miño (Tui, la desembocadura), por donde llegaría Bruto desde el Limia, que está a unos 95 km (cálculo propio con las coordenadas de la ficha; corregido por Iria, 16-12): **fuera de su paso** [RECONSTRUCCIÓN probable: ninguna fuente leída lo lleva al norte del Miño].
- **Principal:** «Que la guerra no llegue»: cerrar el capítulo sin muertos del castro en combate y sin haber perdido ganado ni grano a manos de nadie (medirá: guerra, Fase 6).
- **Sucesos (→ Iria):** **Piden guerreros** (E1 y E2, adaptados: Orosio V 5, 12 pone a galaicos en ayuda de los lusitanos en la campaña de Bruto; que la petición llegue hasta aquí por los parientes del sur es [RECONSTRUCCIÓN]; mandar mozos da prestigio y trae riesgo; negarse, lo contrario), **Lo que cuentan los que vuelven** (noticias del Limia y del Miño; en boca de la gente, nunca «el río del olvido», que es el nombre griego y romano: guía de habla §4.5), **Esconder o no** (preparar el monte de refugio).
- **Riesgo histórico:** que el capítulo dé a entender que Bruto pasó por Cuntis. La campaña lo cuenta como lo que oyen.

### 4.5 Capítulo 5 · Velas en la costa (61–60 a. C.), primera pasada

**Base:** César va con una flota de Gadir a Brigantium y los de allí se someten (Dión Casio XXXVII.52–53, [CONSENSO] sobre el texto; Brigantium = A Coruña, [DEBATIDO]). Para entonces ya ha empezado la ocupación principal de Castrolandín, que va de inicios del s. I a. C. a finales del s. I d. C. (leído).
- **Principal:** «El castro grande»: el recinto de piedra y el castro en su mayor tamaño (construcción; medirá).
- **Sucesos (→ Iria):** **Velas en la ría** (petición 3 de Iria, aplicada: el suceso es **oír**. Salta cuando llega gente de la costa o vuelve alguien del castro que bajó a la ría. Si en esos días hay alguien de una casa del castro en la ría (de visita a parientes, a cambiar sal o pescado), **esa persona es la protagonista** y es la única que lo ve: «Llevar a…» la deja mirar desde la orilla; el resto del castro solo lo oye contar. Opciones: qué se hace con la noticia (contarlo en la asamblea, mandar a alguien a saber más, no hacer caso). Base: Dión dice que César costeó hasta Brigantium, pero no a qué distancia de tierra ni si se acercó a las rías. El fondo de la ría de Arousa está a 14–18 km del castro y su boca, a 35–42 km (cálculo propio): la flota pudieron verla los de la costa; al castro le llegaría como noticia, salvo que alguien de la casa estuviera allí. Dión no dice que la flota entrara en Arousa. [RECONSTRUCCIÓN]), **Gente del sur que comercia** (no E0, que es gaditano y acaba hacia el 140 a. C.: en el s. I a. C. lo que llega es sobre todo itálico, vino en ánforas y cerámica, [RECONSTRUCCIÓN] de `guerra-creencias-y-comercio.md`; las cuentas de pasta vítrea de Castrolandín están publicadas, pero su tipo, su fecha y su procedencia están [SIN VERIFICAR]; las ánforas del edificio rectangular, solo en divulgación), **El oro de la casa** (orfebrería y prestigio).

### 4.6 Capítulo 6 · La guerra de Augusto (29–19 a. C.), primera pasada

**Base:** Antistio y Furnio someten las «partes ulteriores» de *Gallaecia* (Orosio VI.21, [CONSENSO] sobre el texto); el Medulio, de fecha y lugar debatidos; las revueltas de 24 y 22 a. C., que Dión (LIII 29; LIV 5) atribuye a cántabros y astures, no a galaicos (E6–E10). Si hubo campañas en el entorno de Cuntis: no lo sabemos (→ Iria).
- **Principal:** «Seguir siendo»: que la comunidad siga en el cerro al final de la guerra, con sus casas y su gente (medirá: Roma, guerra). Los caminos posibles son los de `05-conquista-romana.md` §10: rendición con condiciones (*deditio*), lealtad premiada, refugio y desgaste, colaboración. La resistencia armada hasta el final queda pendiente de la pregunta 7.
- **Sucesos (→ Iria; peticiones 1 y 2 de Iria, aplicadas el 16-12):**
  - **Bajar al llano** (noticia que siembra miedo; **nunca una orden que el castro cumpla**). Llegan noticias de que los de Roma hicieron bajar de sus montes a otros pueblos. Base: Floro, al final de II 33, lo cuenta de los **astures** («porque estaba en el llano») y de los **cántabros** (los bajó de los montes), y Dión XXXVII 52, 3, de César con los herminios de Lusitania (cotejado por Iria en The Latin Library, 16-12). Ningún texto lo dice de los galaicos, y Castrolandín siguió en su cerro hasta finales del s. I d. C. (leído). **En el juego:** la noticia baja la calma de las casas y abre decisiones que ya existen (pactar a tiempo, esconder lo de valor, preparar el monte de refugio, no hacer nada). **El desenlace por defecto es seguir en el cerro**; ninguna opción ni ningún fallo lo baja al llano. Certeza: la orden, [CONSENSO] sobre el texto para astures y cántabros; que el miedo llegara hasta aquí, [RECONSTRUCCIÓN]. Si algún día se quisiera como orden real para este castro, sería licencia creativa y pregunta al director.
  - **Esconder lo de más valor** (**una acción, no la respuesta de la guerra**). La arracada de oro y la placa de oro y plata que los excavadores creen enterradas a propósito (leído; los autores apuntan también un posible «depósito de orfebre», hipótesis suya). **Se puede esconder en cualquier momento de los capítulos 6 y 7**, por decisión de la casa que lo guarda (con el organizador como consejo, no como orden); la guerra es un motivo más, no el único (un robo en el castro, una muerte en la casa, la llegada del tributo). **Las dos opciones cuestan:** a la vista, el oro da prestigio y sirve para regalos, dotes y pactos, pero se puede perder (robo, tributo, saqueo si llega la guerra); escondido, está a salvo pero no luce ni sirve para pactar. **Si muere quien sabe dónde está sin habérselo dicho a nadie, se queda bajo tierra**: es el puente con el hallazgo real, y la crónica lo cuenta («Nadie supo ya dónde lo había puesto»). El juego no premia esconder como lo correcto: ningún objetivo pide hacerlo. El códice cuenta que se encontró en 2005 y **las dos lecturas**: ocultación (de los excavadores) o depósito de orfebre (también de ellos); atarlo a la guerra es [RECONSTRUCCIÓN] débil, porque apareció en un relleno junto a construcciones de la última fase, que llega hasta finales del s. I d. C. (Parcero-Oubiña et al. 2009: 97–100).
  - **Los del Medulio** (llegan noticias de mucha gente refugiada en un monte junto al Miño, la *magna multitudo hominum* de Orosio VI 21, 7: ¿se va?; tratado con sobriedad, `<contenido>` de `CLAUDE.md`; el final de los sitiados, solo en el códice, contado y sin escena).

### 4.7 Capítulo 7 · Bajo Roma (c. 15 a. C.–c. 15 d. C.), primera pasada · victoria larga

**Base:** organización augustea (E11): censo de *castella*, tributo, levas; la tierra de los *Cileni* ([RECONSTRUCCIÓN] probable) y *Aquae Celenae* en Caldas, mansión de la vía XIX en el Itinerario de Antonino, que es del s. III d. C. **Fecha del camino** (revisado por Iria, 16-12): que la vía XIX sea augustea lo dicen obras de consulta generales [SIN VERIFICAR]; los miliarios más antiguos de la provincia de Pontevedra son de Nerva, 96–98 d. C. (Abascal 2020: 47, leído), y un miliario fecha una obra o una reparación, no el primer trazado. Hacia el cambio de era, un camino romano junto a Caldas es [RECONSTRUCCIÓN]. Tampoco se dice *Iria Flavia* antes de Vespasiano (el epíteto es flavio) ni se da por hecho el *conventus*, cuya fecha de creación está [DEBATIDO] (`05-conquista-romana.md` §7.2).
- **Principal:** «Los del cerro» : que la comunidad conserve su castro, sus tierras y su gente una generación después de la conquista (plazo c. 15 d. C., equilibrio). Es lo que pasó: Castrolandín siguió habitado hasta finales del s. I d. C. (leído).
- **Secundarios:** «Un pacto que dure» (lealtad o patronazgo, con los documentos discutidos marcados como tales: Edicto del Bierzo, *Tabula Lougeiorum*, [DEBATIDO]); «El camino nuevo» (qué trae y qué quita el camino romano cercano; enlaza con las zonas de control de 0036 §1 punto 8). **Petición 5 de Iria, opción a (★ suya y mía):** se mantiene como [RECONSTRUCCIÓN] explicada en el códice («Se suele suponer que este camino es de tiempos de Augusto; las piedras miliares más antiguas de la zona son de finales del s. I d. C., y una piedra miliar fecha una obra o una reparación, no el primer trazado»). En el juego es un camino que se abre y trae gente de paso, no una calzada empedrada terminada; nadie lo llama «vía XIX» ni nombra *Iria Flavia* ni el *conventus*. Por qué a y no b (llevarlo al epílogo) ni c (quitarlo): es el único secundario del capítulo 7 que se juega en el territorio (gente de paso, comercio, levas que pasan) y la reconstrucción es honesta si el códice lo dice; si Iria lee a Álvarez Asorey (2001) y Pérez Losada (2002) y la fecha se cae, se pasa a b sin tocar nada más.
- **Cierre:** **victoria larga** y **epílogo**: el fin de la ocupación principal a finales del s. I d. C. (leído), sin dar por hecho que fuera un abandono casi total ([SIN VERIFICAR]), y lo que no sabemos de cómo fue ni de adónde fue la gente (códice).

## 5. Qué mide cada objetivo (resumen para Antía)

| Medidor | Existe hoy | Objetivos que lo usan |
|---|---|---|
| Población del castro; `kBirth`, `kDeath` con causa | Sí | 1 (principal, S1.3, S1.4), 2 (principal), 7 |
| `kFoodShortage` (dilema 1) por castro y fecha | Sí | 1 «Nadie pasa el hueco», 2 «El segundo hueco» |
| Confianza de cada casa (`kTrustChange`) | Sí | 1 «Que te escuchen», premios |
| Superficie sembrada por cultivo; `kSeedEaten` | Sí | 1 (principal, «Simiente para crecer») |
| `kFoodHelp` (ayuda de comida entre casas) | Sí | S1.2 |
| `kMove` con un motivo «vuelve» | No (el tipo sí; falta el motivo y la regla) | 1 (principal), S1.5 |
| `sin_techo` real; obras terminadas | No (construcción, Fase 2) | 1 y 2 (principal), 3, 5 |
| Niveles de habilidad | No (0034, en curso) | 2, 3 |
| Uniones con otros castros; relación entre castros | No (Fase 3) | 2, 3 |
| Combates, tributo, territorio | No (Fases 5–7) | 4–7 |

## 6. Campañas futuras posibles (lista corta; → Iria; todas de la Fase 7 salvo la 4)

| Campaña | Fechas y lugar | Qué haría el jugador | Base (de `05-conquista-romana.md`) | Certeza |
|---|---|---|---|---|
| **El río del olvido** | 138–136 a. C.; una comunidad entre el Limia y el Miño | Decidir si ayuda a los lusitanos (E1), prepararse ante Bruto (E2): rendición con condiciones, monte o batalla. El nombre del juego sale de aquí | Apiano, *Iber.* 71–73; Livio, *Per.* 55; Floro I.33.12; Orosio V.5.12 | El itinerario, [CONSENSO]; las cifras de Orosio, [DEBATIDO]; el episodio de las mujeres brácaras, [DEBATIDO] su literalidad (tratarlo con sobriedad: solo en el códice, contado, nunca como escena; incluye la muerte de niños, `<contenido>`) |
| **Barcos del sur** | 61–60 a. C.; el litoral ártabro | Ver llegar una flota que nunca se había visto: someterse, negociar o huir | Dión Casio XXXVII.52–53; Plutarco, *César* 12 | El texto, [CONSENSO]; Brigantium = A Coruña, [DEBATIDO] |
| **El monte Medulio** | 26–22 a. C.; un monte del interior junto al Miño | Mucha gente se refugia en un monte: romper o evitar el cerco, negociar mientras quede comida. En las fuentes es una derrota | Floro II.33.50; Orosio VI.21.7–8 | El relato, [CONSENSO] sobre los textos; lugar y fecha, [DEBATIDO]: el lugar se elige entre las hipótesis o se reconstruye, y el códice lo dice |
| **Estaño y sal** | c. 500–94 a. C.; una comunidad de ría | Comerciar con los barcos del sur, guardar o vender las rutas (el capitán gaditano), recibir a Craso (si las Casitérides eran gallegas, y qué Craso fue: los dos, [DEBATIDO], `05-conquista-romana.md` §4.1) | Estrabón III.5.11; arqueología púnica en castros (§1) | El texto, [CONSENSO] (cotejar); las Casitérides en Galicia, [DEBATIDO]. **Sin Roma armada: podría ir antes, con la economía (Fase 3)** |
| **El oro del Sil** | c. 16 a. C.–s. I d. C.; una comunidad en zona aurífera | Vivir bajo la organización augustea: censo, tributo, minería, levas; pactos | Plinio, *NH* XXXIII.78; Edicto del Bierzo; *Tabula Lougeiorum* | La minería romana del oro, [CONSENSO] (`05-conquista-romana.md` §9); las 20 000 libras al año de Plinio, [DEBATIDO] (él mismo las da como «dicen algunos»); si el oro fue motivo o consecuencia de la conquista, [DEBATIDO]; los dos documentos, [DEBATIDO] su autenticidad, y son astures, no de la zona del Sil gallego |

Las épocas anteriores (una campaña de las mámoas o del Bronce atlántico) dependen de la pregunta pendiente 8.

## 7. Sucesos con contenido histórico (revisados por Iria el 16-12: aptos con cambios, sin veto)

Veredicto y detalle en `menus-campanas-revision-iria.md` §2. Sus seis peticiones están aplicadas: 1 y 2 en §4.6, 3 en §4.5, 4 en §4.1 (premios), 5 en §4.7 y 6 en `menus.md` (§3.4, §3.5 y §9). Antes de que un suceso de los capítulos 4–7 entre en `data/campanas/`, Iria revisa su texto final.

1. **Estampas** de los capítulos 1 y 2 (§4.1, §4.2): que la fundación se cuente como lo que es (reconstrucción) sin romper la historia.
2. **S1.4, el primer muerto:** cómo se cuenta sin inventar rito.
3. **S1.5, volver al castro viejo:** si encaja con la residencia y la herencia de 0012.
4. **Premios por reciprocidad** con Alto do Castro (§4.1): qué base tiene un regalo o un trato mejor entre castros emparentados.
5. **El monte compartido** (cap. 2): conflictos de pasto y leña entre castros vecinos.
6. **La que cura** y **Pedir al castro viejo** (cap. 2).
7. **La pequeña construcción oval de piedra** como «primera piedra» (cap. 3) y la segregación de grupos.
8. **Noticias del sur** (cap. 4): si una petición de ayuda puede llegar hasta Cuntis por parentesco; que no parezca que Bruto pasó por allí.
9. **Velas en la ría** (cap. 5): si se puede contar que la flota de César se vio desde Arousa; las cuentas de pasta vítrea como bien de intercambio.
10. **Esconder lo de más valor** (cap. 6): atar el oro escondido a la guerra; **Bajar al llano**; **Los del Medulio** (tono).
11. **Capítulo 7:** *Cileni*, *conventus*, *Aquae Celenae* y la fecha de la vía XIX; el edificio rectangular, fuera mientras esté [SIN VERIFICAR]; el epílogo del abandono.
12. **Las cinco campañas futuras** (§6): base y temas duros.
13. **Nombres de capítulo** («Velas en la costa», «Noticias del sur»): son de la voz del códice, no de la gente; que no choquen con la guía de habla.

## 8. Versión en `galsim_texto`

Lo que se prueba primero, al cerrar la Fase 1 (orden de `menus.md` §18):

```
HISTORIA · CASTROLANDÍN, LOS DEL CERRO NUEVO · Capítulo 1: El cerro nuevo (300–299 a. C.)
  Principal  ○ Que el cerro sea casa (hasta los primeros pastos del año que viene)
                · todas las casas siguen aquí ............ sí (6 de 6)
                · todas con techo ........................ aún no se mide (llegará con la construcción)
                · la siembra de invierno ................. en otoño
  Secundarios
             ✕ Nadie pasa el hueco con hambre — la casa de Boutia se quedó sin comida el día 71
             ○ Que te escuchen — 3 de 6 casas te escuchan «bastante» o más
             ○ Simiente para crecer — en otoño
  Sucesos vividos: El primer fuego (día 0) · Lo que pide Boutia (día 52) · El primer nacido en el cerro (día 88)
```

```
SUCESO · LO QUE PIDE BOUTIA                                            (verano del 300 a. C., día 52)
  Boutia viene a la croa con su hija. «En mi casa queda grano para unos veinte días, y hasta la siega
  faltan casi dos lunas. No quiero que mis hijos pasen hambre. Cuando se junten las casas, que se diga
  que todos comamos menos.»
  a) Llevarlo a la asamblea de verano (objetivo nuevo: que salga una norma de ración)
  b) Pedir a la casa de Reburrus, que va más holgada, que le preste grano
  c) No decir nada: su casa irá a menos y lo pasará mal antes de la siega
  «responder 2 a»   ·   ¿Qué se sabe? «codice almacenamiento»
```

- **Órdenes:** `historia`, y `responder <suceso> <letra>` para los sucesos con decisión (orden de la cola al día siguiente, §3.7). El parte para en la víspera de un suceso con decisión, como en las asambleas.
- **Sin campaña** (`galsim_texto` como hoy, o partida libre), `historia` enseña los hitos del castro.

## 9. Preguntas para el director (rumbo)

Tres, con el formato completo de `estudio.md` § Preguntas al director (0032 §6). Numeradas aquí 11–13 de forma provisional: Breogán les da su número en `pendientes.md`. Ninguna bloquea el capítulo 1. La postura de Iria sale de su revisión del 16-12 (`menus-campanas-revision-iria.md`); ella no ha votado entre las opciones.

### 11. Cuánto abarca la campaña de Castrolandín

- **Contexto:** se decide qué es la primera campaña del juego y cuándo estará completa. El castro real va de su fundación (que reconstruimos hacia el 300 a. C.) a finales del s. I d. C., con Roma por medio. Los capítulos 1 y 2 caben en las fases 1 y 2; los demás piden economía, política, guerra y Roma (fases 3 a 7).
- **Opciones:**
  - **a) Corta: solo la fundación** (capítulos 1 y 2, unos 10 años de juego).
    - *Qué es:* una campaña sobre asentarse y sobrevivir en el cerro nuevo; Roma iría en otras campañas.
    - *Qué verías:* unas pocas horas con principio y final. Ni Bruto, ni César, ni Augusto.
    - *Para el proyecto:* se termina pronto (fases 1 y 2). Desaprovecha la historia real del castro, que es lo que la hace única. Iria: los capítulos 1 y 2 son aptos ya.
  - **b) Larga, de una pieza:** los siete capítulos seguidos, con saltos entre ellos.
    - *Qué es:* la vida entera del castro, de la fundación a Roma.
    - *Qué verías:* tu linaje de generación en generación y Roma al final; pero hasta la Fase 7 solo se juega el capítulo 1, sin final.
    - *Para el proyecto:* no se termina hasta la Fase 7. Iria: los capítulos 4 a 7 son aptos con cambios (ya aplicados), y ella revisa el texto final de cada suceso antes de que entre en el juego.
  - **c) Capítulos sueltos:** cada capítulo es una partida aparte que empieza en su fecha con su situación preparada.
    - *Qué verías:* jugar «La guerra de Augusto» sin pasar por los 250 años anteriores.
    - *Para el proyecto:* cada situación de partida hay que construirla con base, como la fundación de hoy, que simula la historia previa: mucho trabajo de Iria y Antía por capítulo, y depende de las fechas de inicio (pregunta 8). Iria: cada capítulo se apoya en una fase de la ficha del yacimiento, pero el castro de cada fecha (cuántos son, cómo son sus casas) habría que reconstruirlo uno por uno.
  - **d) ★ Mixta: la saga de b), con una victoria corta al capítulo 2 y, más adelante, los capítulos sueltos de c).**
    - *Qué es:* los siete capítulos seguidos con saltos; la **victoria corta** al cerrar el capítulo 2 (el castro está hecho) y la **larga** al cerrar el 7, como en *Total War*. Cada capítulo se abre cuando existen sus sistemas; cuando haya fechas de inicio (pregunta 8), también se podrán empezar sueltos.
    - *Qué verías:* con la Fase 2, una campaña con principio y final; después, la misma historia crece hasta Roma sin rehacer nada.
    - *Para el proyecto:* el capítulo 1 es el año que ya se juega; cada fase añade su capítulo. Lo caro de c) se aplaza hasta que haga falta.
- **Posturas:**
  - **Roi (jugabilidad):** d). Da pronto una campaña completa y cuenta la historia real del castro, que es el gancho de *Total War* sin inventar nada.
  - **Iria (historia):** sin objeción a ninguna opción. Los siete capítulos cuadran con la ficha del yacimiento y la cronología con sus correcciones (revisión del 16-12, §2). Condición suya para b) y d): lo de Roma llega al castro como noticia, y nada escrito lo baja al llano ni lo abandona antes de tiempo.
- **★ d), por qué:** es la única que da a la vez una campaña terminada en la Fase 2 y la historia completa del yacimiento después, sin trabajo tirado.
- **Para el chat:** «11. Campaña de Castrolandín: a) solo la fundación (10 años); b) de la fundación a Roma de una pieza; c) capítulos sueltos; d★ de la fundación a Roma, con victoria corta a los 10 años y capítulos sueltos más adelante».

### 12. Cómo se gana y cómo se pierde

- **Contexto:** se decide cuánto pesa cada fracaso y si la campaña puede acabar mal. En *Total War*, perder tu facción acaba la partida. Aquí ya decidiste que la aldea puede extinguirse, menguar o crecer (0008 §3) y que la muerte de tu persona no acaba nada (0025 §1).
- **Opciones:**
  - **a) Como *Total War*:** fallar el objetivo principal o perder el castro acaba la campaña.
    - *Qué verías:* mucha tensión; una mala cosecha en el momento equivocado te obliga a cargar la partida.
    - *Para el proyecto:* lo más sencillo de escribir. Choca con «personas con vida propia»: el fracaso de la gente se vuelve un «fin de juego».
  - **b) ★ Solo se pierde si el castro se pierde** (no queda nadie, o todos se han vuelto al castro viejo o se han ido). Un objetivo fallado no acaba nada: la historia sigue por otra rama, más dura, y el capítulo se cierra en su fecha. Tras ganar o perder, se sigue en partida libre si queda gente.
    - *Qué verías:* nunca un «fin» por una mala decisión; los fracasos se viven (una casa que se vuelve al castro viejo, menos confianza, un capítulo más duro).
    - *Para el proyecto:* cada objetivo principal necesita su rama de fallo: más sucesos que escribir y que Iria revise.
  - **c) Nunca se pierde:** aunque no quede nadie, la campaña sigue con otro grupo (por ejemplo, desde el castro viejo).
    - *Qué verías:* sin miedo al fracaso, pero cada decisión pesa menos.
    - *Para el proyecto:* lo más fácil; quita tensión.
  - **d) Mixta: b) por defecto y a) como opción** en la dificultad «A medida», para quien quiera el reto de *Total War*.
    - *Qué verías:* lo de b); quien lo active, lo de a).
    - *Para el proyecto:* poco más que b): un interruptor.
- **Posturas:**
  - **Roi (jugabilidad):** b), y d) si quieres ofrecer también el reto duro.
  - **Iria (historia):** b) encaja con lo que revisó: que una casa vuelva al castro de sus padres es una fisión que se puede deshacer ([RECONSTRUCCIÓN] con base, `residencia-y-herencia.md`), y la rama «una casa menos» es apta. Que la simulación pierda el castro no contradice la historia si el códice cuenta que el real siguió habitado hasta finales del s. I d. C.; lo que no admite es que un suceso **escrito** lo lleve a ese desenlace sin licencia.
- **★ b), por qué:** encaja con 0008 §3 y con que la gente tenga vida propia: el fracaso es parte de la historia, no un menú de «has perdido».
- **Para el chat:** «12. Perder: a) fallar el objetivo principal acaba la campaña; b★ solo se pierde si el castro se pierde, y fallar abre otra rama; c) nunca se pierde; d) b, con a como opción de dificultad».

### 13. Cuánta historia escrita y cuánta de la simulación

- **Contexto:** se decide qué es una campaña: una historia contada o un mundo que se cuenta solo. Pediste «montar una historia con objetivos y eventos». La simulación ya crea sus propios dilemas (hambre, lluvia en la siega, la casa que no cumple); los sucesos escritos dan la sensación de historia, pero pueden chocar con lo que ha pasado en tu partida (un personaje escrito puede haber muerto).
- **Opciones:**
  - **a) Solo lo que nace de la simulación:** capítulos y objetivos, sin sucesos escritos.
    - *Qué verías:* cada partida muy distinta y verosímil, pero pocos momentos «de historia» con su estampa.
    - *Para el proyecto:* lo más barato. Riesgo de que no se sienta como una campaña.
  - **b) Guion escrito:** sucesos con fecha fija y personajes escritos por el estudio.
    - *Qué verías:* una historia muy contada, igual en cada partida, con personajes que a veces no encajan con lo que ha pasado en la tuya.
    - *Para el proyecto:* mucho texto. Iria: personajes inventados con nombre e historia propios son reconstrucción y hay que marcarlos; y un guion con fechas fijas tiende a hacer que el castro «vea» a Bruto o a César, cosa que no tiene base.
  - **c) ★ Mixta: un esqueleto escrito que salta por condiciones y protagoniza la gente de tu partida.**
    - *Qué es:* capítulos, estampas y unos 6–10 sucesos escritos por capítulo, que saltan por el estado del mundo y no por fecha (salvo los históricos documentados, en su ventana). Los protagoniza quien esté en esa situación (la casa más corta de comida, la primera madre del cerro, quien esté en la ría cuando pasa la flota). Además, los dilemas que nacen solos.
    - *Qué verías:* la sensación de historia de *Total War* con personajes que conoces porque los has visto vivir; dos partidas cuentan la misma historia con otra gente y en otro orden.
    - *Para el proyecto:* un sistema de sucesos con condiciones, que es el mismo motor del director de sucesos de la Fase 7 (se adelanta, no se duplica), y textos de plantilla con la guía de habla. Iria revisa cada suceso.
- **Posturas:**
  - **Roi (jugabilidad):** c). Es lo que pediste sin romper «personas con vida propia» ni la regla de no inventar certezas.
  - **Iria (historia):** su revisión encaja con c), con tres reglas que ya están aplicadas: lo de Roma llega como **noticia** (nadie del castro ve a un romano salvo que la fuente lo permita: Bruto y César pasan lejos); un suceso histórico solo protagoniza a alguien si esa persona está donde pasó (la flota, solo quien esté en la ría); y ningún suceso escrito lleva el castro a un desenlace que contradiga el yacimiento (bajar al llano). Con b), cada personaje con nombre fijo iría marcado como reconstruido.
- **★ c), por qué:** da historia y objetivos, que es lo que pediste, con la gente de tu partida, y respeta lo que se sabe del castro.
- **Para el chat:** «13. Historia: a) solo lo que crea la simulación; b) guion con fechas y personajes escritos; c★ sucesos escritos que saltan por condiciones y protagoniza tu gente, más los que nacen solos».

## 10. Interacción con otros sistemas

- **Asamblea (0028):** los encargos de los sucesos se cumplen con propuestas; el sondeo dice si saldrían. La campaña no añade tipos de propuesta.
- **Comida (0031, 0035):** los medidores del capítulo 1 son los de los criterios C1–C9.
- **Primera persona:** cada suceso con protagonista ofrece «Llevar a…»; vivido desde dentro, la persona responde con su voz (0025 §3), no con la del organizador.
- **Construcción (Fase 2):** da el principal de los capítulos 1–3 y 5.
- **Habilidades (0034):** secundarios de los capítulos 2 y 3.
- **Mapa grande, facciones, zonas de control y Roma (0036 §1 puntos 3–8):** capítulos 4–7. Las zonas de control encajan en el capítulo 7 («El camino nuevo») y en las campañas futuras.
- **Códice:** cada capítulo y cada suceso tienen su «¿Qué se sabe?»; el epílogo es una entrada propia.
- **Menús:** `menus.md` S2, S3, S15–S17.

## 11. Métricas para comprobarlo en la simulación

| Qué | Cómo | Objetivo (equilibrio) |
|---|---|---|
| **Los objetivos piden jugar** (P207) | Para cada objetivo con medidor, 200 semillas sin órdenes y 200 con un guion prudente (los cinco guiones de C9) | Sin órdenes, cumplido en el **20–50 %**; con el guion que lo busca, en el **70 %** o más. Medido el 16-12 para «Nadie pasa el hueco con hambre»: 23,5 % y 69 % (ración prudente), 94 % (ración corta) |
| **Ritmo** | Sucesos con decisión por estación (campaña + dilemas + asambleas) | 3–4 por estación; nunca dos el mismo día |
| **El castro no se pierde sin jugar** | Capítulo 1 sin órdenes, 200 semillas | Se pierde en menos del 1 % (es un desenlace raro, no la norma) |
| **Los saltos no matan el castro en silencio** | Saltos de 100 años, 200 semillas | Toda pérdida del castro pasa antes por una parada «grave» |
| **Determinismo** | Repetir una campaña con sus respuestas; guardar → cargar → seguir | Misma huella |
| **El protagonista tiene sentido** | Revisión de 50 sucesos sorteados: ¿encaja la persona elegida con lo que dice el texto? | Ningún absurdo (un niño que pide en la asamblea, un muerto que habla) |

## 12. Riesgos

- **El segundo hueco está demasiado duro** (99 % de partidas con dilema 1, `un-ano-en-castrolandin.md` §3.7.1): el objetivo «El segundo hueco» no se puede cumplir hoy. Hay que mirarlo antes del capítulo 2.
- **Objetivos que se cumplen solos** (el principal del capítulo 1 sin el techo ni la vuelta al castro viejo es casi gratis). Mitigación: P207; no se enseña un objetivo cuyo medidor no exista todavía, o se enseña como «aún no se mide».
- **Escribir demasiado:** 6–10 sucesos por capítulo y siete capítulos son unos 60 sucesos con sus ramas. Se escriben por fases, como los capítulos.
- **Dar por hecho lo reconstruido:** la fundación del 300 a. C., el oro escondido por la guerra, el camino romano junto a Caldas o la flota vista desde Arousa son reconstrucciones. Cada una lleva su etiqueta y su códice; Iria tiene veto. Regla que sale de su revisión: **lo de Roma llega al castro como noticia** salvo que la fuente lo ponga aquí, y **ningún suceso escrito puede llevar el castro a un desenlace que contradiga la ficha del yacimiento** (bajar al llano, abandonarlo antes de finales del s. I d. C.) sin licencia del director; la simulación sí puede (0008 §3), y entonces el códice cuenta la diferencia.
- **Temas duros** (Medulio, las mujeres brácaras, la esclavización): relato sobrio, con su certeza y sin recrearse (`<contenido>`).
- **Saltar demasiado:** si el jugador salta siempre, la campaña se vuelve una lista de capítulos sin vida. Medir en la demo cuánto se salta.

## 13. Provisionales de detalle (P200–P209)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P200 | Capítulos con estampa, 1 objetivo principal y 2–4 secundarios (algunos, encargos que abren los sucesos); cuatro tipos de objetivo; plazos del calendario, no de turnos | Turnos; objetivos sin plazo | Campañas |
| P201 | Premios dentro del mundo y con base (confianza, prestigio con los vecinos, regalos de parientes por reciprocidad, hito en la crónica); nunca multiplicadores | Premios de juego (recursos, puntos) | Campañas |
| P202 | Un objetivo fallado abre una rama y no acaba el capítulo (depende de la pregunta 12) | Derrota al fallar el principal | Campañas |
| P203 | Ritmo: como mucho 1 suceso de campaña con decisión por estación; nunca el mismo día que una asamblea o un dilema; prioridad: emergente grave > histórico > campaña | Sin límite; uno por mes | Ritmo de la campaña |
| P204 | Saltos entre capítulos: el mundo corre con «lo que harían sin ti» y para en lo grave; crónica del salto; el linaje sigue | Saltar sin paradas; prohibido saltar | Entre capítulos |
| P205 | Protagonistas elegidos por la simulación con una regla por suceso; textos de plantilla con la guía de habla | Personajes escritos | Sucesos |
| P206 | Estampas en la voz del códice (sobria, con fechas); los sucesos, en la voz de la gente | Todo en la voz de un narrador | Campañas |
| P207 | Calibración: cada objetivo, sin órdenes, cumplido en el 20–50 % de las semillas; con un guion que lo busca, en el 70 % o más | Sin calibrar; más fáciles | Dificultad de los objetivos |
| P208 | Nombres: «Castrolandín: los del cerro nuevo» y los siete capítulos de §4 | Otros nombres | Menús y campaña |
| P209 | En partida libre, el director de sucesos con los emergentes y los históricos, sin los de campaña; la Historia enseña los hitos del castro | Partida libre con algunos sucesos de campaña | Partida libre |
