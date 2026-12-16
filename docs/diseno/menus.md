# Menús · Documento de diseño (inicio, pausa, gestor y persona)

_Roi (jugabilidad), 16-12-2026. Primera parte del encargo de [0036](../decisiones/0036-menus-campanas-mapa-faccion-roma.md) §1: «hay que crear menús de inicio del juego, de pausa, menú jugando como gestor y como personaje individual». Viabilidad y versión en texto: Antía. Maqueta que se pueda pulsar: Xoán (lista de pantallas en §15). Sonidos de la interfaz: Uxía (§13). Lo histórico (textos, nombres, el códice): Iria (§14)._

**Revisión del 16-12 (0042):** el director pide iconos en el gestor, una interfaz cálida «rollo celta», un mapa en el modo persona, inventario real, interacción física, diálogo con la misma estética y una vista por capas. Todo está en **§20** (provisionales P345–P352), con el inventario y los objetos en `objetos-e-inventario.md` (P330–P344). Donde §20 cambia algo de lo anterior (la rueda de §5.2, la ficha de §5.3, los botones de §4.2 y los atajos de §12), manda §20.

**Cómo leerlo.**
- **Decidido:** lo que ya aprobó el director, con su decisión.
- **Provisional (P185–P199):** detalle que el estudio aplica con su recomendación sin esperar (0020 §2); tabla en §17 y en `decisiones/provisionales.md`. Xoán lo enseña en la maqueta y el director lo cambia si quiere.
- **Propuesta:** el resto, de Roi.
- **Sin preguntas de rumbo propias.** Todo lo que el jugador notaría en los menús sale de decisiones ya tomadas (visión, 0004, 0014, 0018, 0025, 0028, 0031, 0033) o es detalle que el director juzgará mejor pulsando la maqueta que leyendo una pregunta. Las de rumbo del encargo de campañas ya están respondidas (0038, 0039; `campanas.md` §11). Dos preguntas ya pendientes condicionan los menús, que están diseñados para servir con cualquier respuesta: la **6** (el tiempo corre o va por estaciones) y la **8** (qué épocas y fechas se pueden elegir).

---

## 0. En una frase

Cuatro menús y un solo principio: el gestor **mira, propone y planea**, nunca manda a nadie; la persona **vive**, sin interfaz salvo la que pida; y el inicio y la pausa llevan a todo lo demás en dos pulsaciones como mucho.

## 1. Objetivo y sensación de juego

**Lo decidido en que se apoya:**
- **Visión:** se puede elegir la época de inicio, la dificultad y la velocidad del tiempo; se alterna en cualquier momento entre organizador y persona.
- **0004 §2:** realista por defecto; la dificultad puede suavizar el mundo, y cada ajuste no histórico se documenta en el códice; se puede pausar y acelerar el tiempo. **0004 §4:** solo castellano por ahora, con los textos en tablas de cadenas.
- **0014 §2 y 0025 §1:** personaje propio, elegido del grupo y personalizado (P69), en primera o tercera persona.
- **0018 §4 y §10:** el organizador influye, no decreta. **0028:** la asamblea, con sondeo y resultado. **0031 y 0035:** la comida en semanas y en horquilla (P39), las normas de la asamblea, la reserva apartada que se enseña aparte (P151).
- **0033:** guardar y cargar. **El códice** (`docs/codice/README.md`): se consulta en cualquier momento.
- **`primera-persona.md`** (P46–P56): entrar y salir, el tiempo 15 a 1, tres niveles de ayudas (P53). **`construccion.md`** §4–§5 (P57–P63): el libro de planos y la ayuda inteligente, con tres niveles. **`habilidades.md`** §9 (P140): oficios y ventajas.

**Sensación que buscamos:**
- **Del menú al castro en un minuto.** Quien quiere jugar ya, pulsa «Campaña» y «Empezar» y está en el cerro; quien quiere elegir, tiene todo a mano, pero nada le obliga.
- **El gestor no es Age of Empires en la interfaz.** En AoE cada botón es una orden («construye», «entrena»). Aquí nadie obedece al jugador (0018 §10): sus botones son **mirar, proponer a la asamblea, planear una obra y bajar a una persona**. La interfaz tiene que dejar eso claro sin decirlo: no hay botones de «mandar».
- **La persona no tiene interfaz.** Lo que necesita saber se ve y se oye en el mundo (P53). Lo demás, en la pausa o con una tecla.
- **Nunca un botón muerto sin motivo.** Lo que todavía no se puede hacer aparece en gris **con su razón**, igual que las plantillas de otra época en el libro de planos (`construccion.md` §5.3 e): «Llegará con la fase de épocas», «Solo desde los 12 años», «Hay que llevar a alguien que vaya a la asamblea».
- **Lo que se sabe y lo que no, a un clic.** Cada cosa con base histórica tiene su «¿Qué se sabe?» que lleva al códice.

**Referencias de mecánica** (sin copiar contenido): la barra superior fina y los paneles a demanda de *Manor Lords*; la pausa con órdenes de *RimWorld* y *Total War*; la pantalla de inicio con el paisaje vivo detrás, de *Kingdom Come: Deliverance*; las fichas con causa de *Crusader Kings*.

## 2. El mapa de pantallas

Cada pantalla tiene un código (**S0–S19**) para la maqueta de Xoán y para la versión en texto de Antía.

```
S0 Arranque ──► S1 INICIO ─┬─ Continuar ─────────────────────────────────────────────┐
                           ├─ Campaña ──► S2 Campañas ──► S3 Ficha de campaña ─┐     │
                           ├─ Mundo libre ─────────────────────────────────┐ │     │
                           │                                                 ▼ ▼     │
                           │                                  S4 Ajustes de partida  │
                           │                                                 │       │
                           │                                  S5 ¿Quién eres tú? ──► S6 Personalizar
                           │                                                 │       │
                           ├─ Cargar ──► S11 Cargar ────────────────────────►│◄──────┘
                           ├─ Códice ──► S14 Códice                          ▼
                           ├─ Opciones ► S13 Opciones                 S7 Estampa (carga)
                           └─ Salir ───► S19 Confirmar                       │
                                                                             ▼
          ┌──────────────── Tab ────────────────┐                  S8 GESTOR (organizador)
          ▼                                     │                       │   ▲
   S9 PERSONA ──────────── Tab ───────────────► S8                     Esc  Esc
          │                                                             ▼   │
         Esc ──► S10b Pausa (persona)                           S10a Pausa (gestor)
                                                                   │
                     Guardar S12 · Cargar S11 · Opciones S13 · Códice S14 · Historia S15
                     Salir al inicio ──► S19 Confirmar ──► S1

   Sucesos que abren pantalla desde S8 o S9: S16 Fin de capítulo · S17 Fin de la partida · S18 ¿Con quién sigues?
```

| Código | Pantalla | Se llega desde | Se sale a |
|---|---|---|---|
| S0 | Arranque: título sobre negro y el primer plano del paisaje; sin logotipos largos | Abrir el juego | S1 (solo, en 2–3 s, o con cualquier tecla) |
| S1 | **Inicio** | S0, S19 | S2, S4, S11, S13, S14, S19, S7 (Continuar) |
| S2 | Campañas: tarjetas | S1 | S3, S1 |
| S3 | Ficha de una campaña: capítulos y qué se sabe | S2 | S4, S2 |
| S4 | Ajustes de la partida: época, lugar, dificultad, ritmo, mundo y ayudas | S1 (mundo libre), S3 | S5, atrás |
| S5 | ¿Quién eres tú? Elegir a la tuya | S4 | S6, S7 («después») |
| S6 | Personalizar (P69) | S5 | S7, S5 |
| S7 | Estampa de carga: una lámina y 3–5 líneas | S1, S6, S11 | S8 (o S9 si se cargó llevando a alguien) |
| S8 | **Gestor** | S7, S9, S10a | S9, S10a, S16–S18 |
| S9 | **Persona** | S8 | S8, S10b, S18 |
| S10a/b | **Pausa** del gestor y de la persona | S8, S9 | S8/S9, S11–S15, S19 |
| S11 | Cargar partida | S1, S10 | S7 |
| S12 | Guardar partida | S10, F5 | S10 |
| S13 | Opciones | S1, S10 | atrás |
| S14 | Códice | S1, S10, «¿Qué se sabe?» en cualquier ficha, tecla L | atrás |
| S15 | Historia: objetivos y capítulo de la campaña | S8 (tecla H), S10 | atrás |
| S16 | Fin de capítulo | Se resuelven los objetivos obligatorios del capítulo (`campanas.md` §1, P211) | S8 (seguir) o S7 (pasar al siguiente) |
| S17 | Fin de la partida: victoria, final a medias o castro perdido | `campanas.md` §4.4 (P218) | S8 (seguir en mundo libre, `campanas.md` §4.5) o S1 |
| S18 | ¿Con quién sigues? | Muere la tuya (0025 §1) | S9 con la elegida o S8 |
| S19 | Confirmar salida («¿Guardar antes?») | S1, S10 | S1, cerrar el juego, atrás |
| S20 | ¿Quieres tutorial? (§3.8) | S1 → Campaña o Mundo libre, la primera vez | S3 de Castrolandín, S2 o S4 |

**Reglas comunes a todas las pantallas** (provisional, P186):
- **Esc** siempre vuelve un paso atrás; en el juego, abre la pausa.
- **Lo gris lleva su razón** en la misma línea.
- **Ninguna pantalla de menú toca la simulación.** Abrir o cerrar menús no cambia la huella del estado; solo cambian el mundo las elecciones que lo crean (S4–S6) y las órdenes de siempre (ADR 0022).
- **Las cifras, como en el juego:** horquillas para el organizador (P39) y palabras para la persona (P53); nunca más precisas de lo que son.

## 3. El menú de inicio (S1)

### 3.1 Qué se ve

- **Detrás, el paisaje real** de Cuntis visto desde la croa de Castrolandín (relieve del IGN), con humo de los hogares y la gente lejos, a lo suyo. **Al fondo, Alto do Castro humeando** (idea de Iria, 16-12): a unos 750–800 m al SSE y unos 30 m más alto, con su parapeto; es el único vecino documentado y activo hacia el 300 a. C., y es de donde viene el grupo, así que el jugador ve desde el primer segundo el castro viejo y el cerro nuevo. En otra época de inicio, solo si Alto do Castro está habitado en ella (ss. IV–I a. C.). Lo que hay y lo que no hay en el paisaje, en la revisión de Iria (`menus-campanas-revision-iria.md` §3, punto 5); ella revisa la captura. Cámara casi quieta. **La estación es la del calendario del jugador** (si juega en diciembre, invierno, niebla en el valle del Umia) (provisional, P198). Sin texto encima salvo el menú.
- **El menú a la izquierda**, una columna corta, letra grande, sin cajas.
- **Abajo a la derecha**, discreto: la versión y «Prototipo: lo que falta, en gris».

```
                                                     (paisaje: el valle del Umia al amanecer,
   LETHES                                             humo de tres hogares, un rebaño que baja;
                                                      al fondo, el humo de Alto do Castro)
   TERRA CASTREXA

   Continuar           otoño del 300 a. C. · Castrolandín · «castrolandin»
   Campaña
   Mundo libre
   Cargar
   Códice
   Opciones
   Salir
                                                                         v0.4 · prototipo
```

### 3.2 Opciones y adónde llevan (provisional, P186)

| Opción | Qué hace | Adónde lleva | Cuándo sale en gris |
|---|---|---|---|
| **Continuar** | Carga la última partida guardada (a mano o automática), con una línea de dónde estaba | S7 → S8 o S9 | No aparece si no hay ninguna partida |
| **Campaña** | Las historias con capítulos y objetivos (`campanas.md`) | S2 | — |
| **Mundo libre** | El mundo sin guion: los sucesos que nacen de la simulación y, más adelante, los históricos (director de sucesos, Fase 7) | S4 | — |
| **Cargar** | Lista de partidas guardadas | S11 | Si no hay ninguna |
| **Códice** | Qué se sabe, qué se discute y qué hemos reconstruido | S14 | — |
| **Opciones** | Juego, ayudas, interfaz, sonido, imagen, controles e idioma | S13 | — |
| **Salir** | Pregunta solo si hay algo sin guardar (no lo hay en el inicio): sale | Cerrar | — |

### 3.3 Campañas (S2) y ficha de campaña (S3)

```
CAMPAÑAS

 ┌──────────────────────────────┐  ┌──────────────────────────────┐  ┌──────────────────────────────┐
 │ CASTROLANDÍN                 │  │ EL RÍO DEL OLVIDO            │  │ BARCOS DEL SUR               │
 │ Los del cerro nuevo          │  │ 138–136 a. C. · entre el     │  │ 61–60 a. C. · la costa de    │
 │ Cuntis · desde el 300 a. C.  │  │ Limia y el Miño              │  │ los ártabros                 │
 │ Para aprender · 4 capítulos  │  │ Llegará con Roma (fase 7)    │  │ Llegará con Roma (fase 7)    │
 │ [ Ver ]                      │  │ (gris)                       │  │ (gris)                       │
 └──────────────────────────────┘  └──────────────────────────────┘  └──────────────────────────────┘
```

```
CASTROLANDÍN · LOS DEL CERRO NUEVO
Cuntis, valle del Umia · primavera del 300 a. C.

En esta historia, varias casas de Alto do Castro se van al cerro de enfrente a fundar un castro propio.
Tienen grano para unas semanas, la siembra de otoño ya verde y las casas por levantar antes de que llegue el invierno.
Lo que pase después depende de ellas, y un poco de ti.

CAPÍTULOS · una campaña para aprender a jugar · unos 20 años de juego · unas 5–6 horas
  1  El cerro nuevo          el primer año                    disponible
  2  La segunda siega        el segundo año                   disponible
  3  Echar raíces            hasta el décimo año, más o menos  llegará con la construcción (fase 2)
  4  Un castro de verdad     hasta el vigésimo, más o menos    llegará con la construcción (fase 2)

¿Qué se sabe?  Reconstruido · La fundación hacia el 300 a. C. es una reconstrucción: lo más antiguo publicado del castro
               es, probablemente, del s. II a. C.  →  Códice: «¿Cuándo se fundó Castrolandín?»

[ Empezar el capítulo 1 ]   [ Ajustes ]   [ Volver ]
```

- **Empezar** usa los ajustes por defecto y pasa a S5 (elegir a la tuya). **Ajustes** abre S4 con la época y el lugar fijados por la campaña.
- Los capítulos que aún no existen se ven, en gris y con la fase que los trae: el director ve hacia dónde va la campaña, y el jugador, que hay más.

### 3.3 bis El nombre: «Mundo libre» (provisional, P300)

El director lo llama «mundo libre» (0040 §1). Un solo nombre en todo el juego: la opción del inicio, la cabecera de S4, el botón de S17 y la línea de cada partida guardada. Antes era «Partida libre».

### 3.4 Ajustes de la partida (S4)

```
NUEVA PARTIDA · ajustes                                                      Mundo libre

  Época          Hierro: la cultura de los castros · 300 a. C.       ◄ ►
                 (Neolítico, Calcolítico y Bronce: en gris, «llegarán con la fase de épocas»)
  Lugar          Castrolandín (Cuntis)                                ◄ ►   (otros, con el mapa grande)
  Dificultad     Realista                                             ◄ ►   [ A medida ]
  Ritmo          Se para en las asambleas y en los dilemas            ◄ ►
  Ayudas         Discretas                                            ◄ ►
  Mundo n.º      42                                                   [ Otro al azar ]
                 Cada número es otra gente, otro tiempo y otras cosechas. Con el mismo número, el mismo mundo.

  [ Seguir: ¿quién eres tú? ]                                                    [ Volver ]
```

| Ajuste | Opciones | Por defecto | Base |
|---|---|---|---|
| **Época** | Las cuatro de la visión; solo el Hierro (300 a. C.) está disponible | Hierro, 300 a. C. | Visión; las fechas dependen de la pregunta pendiente 8 |
| **Lugar** | Castrolandín; los demás llegan con el mapa grande (Fase 4) | Castrolandín | 0024 §3; 0036 §1 punto 3 |
| **Dificultad** | Más llevadero · **Realista** · Sin ayudas · A medida (§3.5) | Realista | 0004 §2 (provisional, P188) |
| **Ritmo** | Se para en las asambleas y los dilemas · El tiempo corre y avisa · Por estaciones | El de la respuesta a la pregunta 6; hasta entonces, «se para en las asambleas y los dilemas», como el prototipo | Pendiente 6; P34 |
| **Ayudas** | Ninguna · **Discretas** · Completas, para las dos vistas y el libro de planos a la vez | Discretas | P53 y P62 |
| **Mundo n.º** | Cualquier número | Al azar | La semilla del núcleo (ADR 0005): dos jugadores con el mismo número juegan el mismo mundo |

### 3.5 La dificultad (provisional, P188)

0004 §2 dice: realista por defecto, y la dificultad **puede suavizar** el mundo, con cada ajuste no histórico documentado en el códice. Propuesta:

| Nivel | El mundo | Lo que ve el jugador | Guardar |
|---|---|---|---|
| **Más llevadero** | Cosechas algo mejores (los años malos, la mitad de frecuentes), menos mortalidad de fondo en la infancia y en las crisis (−25 %) | Ayudas completas; las horquillas, más estrechas; avisos antes de los dilemas | Libre |
| **Realista** (por defecto) | Las reglas de la biblia, sin tocar | Ayudas discretas | Libre |
| **Sin ayudas** | Las reglas de la biblia, sin tocar | Sin ayudas; horquillas más anchas («unas 8–16 semanas»); «lo que harían sin ti» solo en el sondeo, no en la lista | Solo al empezar cada estación y al salir (como el modo duro de *Kingdom Come*) |
| **A medida** | Cada mando por separado, con su valor histórico al lado | — | — |

- **El nombre:** «Realista» y no «Como fue» (petición 6 de Iria, 16-12): buena parte del mundo es reconstrucción, y «Como fue» promete más de lo que sabemos. La línea de ayuda del ajuste lo dice: «Lo más cerca que sabemos de cómo era; lo reconstruido, marcado en el códice».
- **Nunca más duro que la historia:** la dificultad no inventa años peores ni gente más débil que la de la biblia. Lo que endurece es la información y el guardado, no el mundo.
- **Los ajustes del mundo** son los valores que `data/` marca como ajustables (0004 §2, consecuencia técnica). En el códice, una entrada «Cómo cambia el mundo la dificultad» dice qué se toca y cuánto.
- **Se puede cambiar en la pausa**, hacia cualquier lado. La crónica lo anota («Desde aquí, más llevadero»), sin castigo.

### 3.6 ¿Quién eres tú? (S5) y personalizar (S6)

Decidido en 0025 §1: al empezar, el jugador elige a una persona del grupo fundador como «la suya» y la personaliza dentro de lo plausible (P69, P138).

```
¿QUIÉN ERES TÚ?                                          Puedes cambiar de persona cuando quieras; esta es la tuya.

  Tres maneras de empezar:
   ▸ Boutius, 30. Su casa es la que sube con menos grano, y la siega queda lejos.  [ Ser Boutius ]
   ▸ Veroblius, 22, y Reburra, 19. Dos en una casa, sin hijos; todo por hacer.     [ Ser Veroblius ] [ Ser Reburra ]
   ▸ Burnus, 48. Cabeza de la casa que más pesa en la asamblea. Lo que dice, cuenta. [ Ser Burnus ]

  O cualquiera desde los 12 años, casa por casa:
   CASA DE REBURRUS (3)   Reburrus 36 · Camalus 10 · Boutius 7      (los menores de 12, en gris: «Solo desde los 12 años»)
   CASA DE ALLUQUIUS (5)  ...
   ...

  [ Elegir después ]  Empiezas como organizador; te lo pediremos la primera vez que bajes a alguien.
```

- **Las tres maneras de empezar** (provisional, P189) las escoge la partida entre las personas reales del grupo con una regla sencilla: una casa en apuros, una pareja joven y la cabeza de casa con más peso. Cada una con una frase que sale de su estado, no escrita a mano. Ayudan a elegir sin leer 26 fichas.
- **Personalizar (S6):** nombre (lista documentada de `nombres.json`, con los reconstruidos marcados), aspecto (Xoán e Iria), hasta 2 rasgos y el oficio en el que destaca (P69, P138). Arriba, siempre: «Lo que no se elige: su edad, su familia, su salud y el lugar de su casa».
- **«Elegir después»** (provisional, P189): 0025 §1 dice «al empezar», pero obligar a elegir antes de ver el castro es mala primera experiencia para quien solo quiere gestionar. Se puede dejar para luego; se pide la primera vez que se baja a una persona.
- **Para Antía:** el oficio y los rasgos que se eligen **cambian el mundo**, así que entran en la partida (opciones de la fundación u órdenes del primer día) y en la huella; el nombre y el aspecto, no.

### 3.7 La estampa de carga (S7)

Mientras se crea o carga la partida: una lámina (Xoán) y 3–5 líneas en la voz del códice, sobria y con fechas (`codice/README.md`, «Cómo se escribe»). En una campaña, la estampa del capítulo (`campanas.md` §4); en mundo libre, una del lugar y la estación. Debajo, un consejo de juego al azar de una lista corta («Antes de proponer, sondea: verás qué piensa cada casa»).

### 3.8 ¿Quieres tutorial? (S20) (0040 §2; detalle provisional, P303–P305)

**Decidido (0040 §2):** el juego pregunta si quieres tutorial, y la campaña de Castrolandín vale como tutorial tal como está.

**Dónde y cuándo se pregunta** (P303): la primera vez que pulsas **Campaña** o **Mundo libre** en el inicio, antes de seguir. Una sola pantalla, con el paisaje detrás:

```
¿QUIERES TUTORIAL?

  Sí: aprender con la campaña de Castrolandín       Cuatro capítulos que enseñan a jugar, con consejos de una línea.
  Solo consejos                                     Juegas lo que ibas a jugar; la primera vez que aparece algo, una línea lo explica.
  No, ya sé jugar                                   Sin consejos. Puedes activarlos en Opciones → Ayudas.
```

- **Sí** lleva a la ficha de Castrolandín (S3) con el tutorial puesto. **Solo consejos** y **No** siguen adonde ibas (S2 o S4).
- **No vuelve a preguntar**: la respuesta se guarda en las opciones del juego, no en la partida.

**Qué cambia si dices que no** (P304):
- **La campaña de Castrolandín se juega igual:** los mismos capítulos, objetivos y sucesos. Solo se quitan los consejos de una línea (P213) y el «Cómo se hace» de la Historia (S15).
- **En mundo libre**, «Solo consejos» enciende los mismos consejos de una línea; «No» los apaga.
- **La ficha de Castrolandín (S3)** lleva una casilla «Con tutorial», marcada según tu respuesta, para cambiarla en esa partida.
- **Nada de esto toca la simulación:** la misma partida, con o sin tutorial, da la misma huella (como las ayudas, P186).

**Cómo se vuelve a activar** (P305):
- en **Opciones → Ayudas → Tutorial**: Sí / Solo consejos / No, con efecto inmediato, también a media partida desde la pausa;
- con el botón **«Volver a ver los consejos»**, que olvida los ya vistos.
- **En `galsim_texto`:** la pregunta sale en el menú de inicio interactivo (P199); con `--guion`, `--repetir` o `--cargar`, no se pregunta y no hay consejos. La orden `tutorial si|consejos|no` lo cambia, sin tocar la huella.

## 4. Jugando como gestor (S8)

### 4.1 Qué se ve siempre (provisional, P190)

Una **barra arriba**, fina, y una **fila de botones abajo**. Todo lo demás, a demanda.

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│ VERANO · 300 a. C. · media mañana · nublado, sin viento     ‖  ▶  ▶▶  ▶▶▶  ▶|      Castrolandín: 26  │
│ Comida: unas 4–6 semanas (ninguna apartada) · Ración prudente · Asamblea: en 88 días (otoño)        │
│ Historia: «Que el cerro sea casa» (antes del invierno)                                    [H]       │
│                                                                                     ┌────────────┐ │
│                                                                                     │ AVISOS     │ │
│                         (el castro en 3D: cámara libre)                             │ · Nace una │ │
│                                                                                     │   niña en  │ │
│                                                                                     │   casa de  │ │
│                                                                                     │   Camalus  │ │
│  ┌ FICHA ─────────────────────────────┐                                              │ · Boutius  │ │
│  │ CASA DE BOUTIUS · 3 (2 brazos)     │                                              │   va justa │ │
│  │ Comida: unas 2–4 semanas           │                                              └────────────┘ │
│  │ Cabaña: sin techo · Ánimo: inquieto│                                                             │
│  │ Te escuchan: bastante              │                                                             │
│  │ [Llevar a Boutius] [¿Qué se sabe?] │                                                             │
│  └────────────────────────────────────┘                                                             │
│  [C Castro]  [J Asamblea]  [O Obras]  [R Crónica]  [H Historia]  [M Mapa]  [Tab Llevar]  [L Códice] │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

**La barra de arriba**, siempre:
1. **Estación, año, hora y tiempo**, en palabras («media mañana», «nublado, sin viento»), como los ve la gente.
2. **El tiempo de juego:** pausa (‖), tres velocidades y «hasta el próximo aviso» (▶|) (§4.4).
3. **La gente del castro**, en número.
4. **La comida del castro en semanas, en horquilla** (P39), con la **reserva apartada aparte** (P151): «unas 14–16 semanas, de ellas unas 8 apartadas».
5. **Las normas en vigor** de la asamblea, en pocas palabras («Ración prudente»).
6. **La próxima asamblea**, en días y estación.
7. **En campaña**, el objetivo obligatorio activo, en una línea (`campanas.md` §3).

**Avisos**, a la derecha: como mucho cinco a la vista, los más nuevos arriba; cada uno con su causa y, al pulsarlo, la cámara va allí. Se apagan solos en un día de juego salvo los que piden algo (dilema, asamblea). Los avisos de lo bueno y lo malo pesan igual: un nacimiento se ve tanto como una casa que va justa.

**Las tres densidades**, como las ayudas de la persona (P53) y del libro de planos (P62): **limpia** (solo la primera línea de la barra y los avisos que piden algo), **discreta, por defecto** (la de la maqueta) y **completa** (además, las horquillas de cada casa sobre su tejado, los campos con su estado, los nombres sobre la gente). Se cambian en Opciones o con una tecla (F2).

### 4.2 Qué hace el jugador: los botones de abajo

| Botón | Tecla | Qué abre | Qué se puede hacer | Base |
|---|---|---|---|---|
| **Castro** | C | Panel con pestañas: **Casas** (la tabla de `un-ano-en-castrolandin.md` §2.2), **Comida** (por casa, en horquilla; normas en vigor; reserva apartada), **Campos y ganado**, **Oficios** (`habilidades.md` §9), **Gente** (fichas) | Mirar; desde cada ficha, «Llevar a…», «Aconsejar» (ventajas, 0034) y «¿Qué se sabe?» | §2.2 del prototipo; P39, P151; P140 |
| **Asamblea** | J | La próxima asamblea: fecha, catálogo de la estación, «lo que harían sin ti», tus propuestas en cola, las normas aprobadas | **Sondear** (gratis, de solo lectura), **proponer** (hasta 3, P35), **insistir** (cuesta confianza) | 0028; P35, P97 |
| **Obras** | O | El libro de planos (`construccion.md` §4): obras en marcha, planos, plantillas por yacimiento, capas del terreno | Trazar o colocar un plano; la ayuda inteligente dice qué dirá la casa o la asamblea; mandar el plano a votar | 0024 §1; P57–P63 |
| **Crónica** | R | El registro de lo que ha pasado, con su causa, filtrable por casa, persona y tipo | Mirar; ir al sitio; «¿Por qué?» abre la causa | §2.2, punto 1, del prototipo |
| **Historia** | H | En campaña: capítulo, objetivos, sucesos vividos (S15). En mundo libre: los hitos del castro | Mirar; ver el «¿Qué se sabe?» de cada suceso | `campanas.md` |
| **Mapa** | M | La comarca: castros vecinos, caminos, monte. En gris hasta el mapa grande, salvo Alto do Castro | Mirar; más adelante, tratos y viajes | 0036 §1 puntos 3–5 |
| **Llevar** | Tab | Baja a la persona seleccionada o, si no hay, a la tuya | — | 0025 §1; P48 |
| **Códice** | L | S14, abierto en el tema de lo seleccionado si lo tiene | Leer | Códice |

**Con el ratón** (propuesta): clic izquierdo, seleccionar y abrir su ficha; **doble clic en una persona, llevarla**; clic derecho, menú corto (Llevar · Ficha · Seguir con la cámara · ¿Qué se sabe?). **No hay clic derecho para «mandar»**: no se manda a nadie.

**Lo que interrumpe** (hasta que el director responda la pregunta 6, como hoy, P34): la asamblea y los dilemas paran el tiempo y abren su ventana; todo lo demás llega como aviso. Abrir un panel **no** para el tiempo (provisional, P192); para pararlo está el Espacio, y en pausa se puede mirar, sondear y proponer.

### 4.3 La asamblea y los dilemas en el gestor

La ventana de la asamblea es la de `un-ano-en-castrolandin.md` §2.3 en pantalla: propuestas a la izquierda; a la derecha, cada casa con su postura, su peso y su razón en una frase, y tu voz. Tres botones por propuesta: **Sondear**, **Proponer**, **Insistir** (con su coste escrito: «Clutamus y Medamus te escucharán menos»). Los dilemas, igual que en §2.4 del prototipo: contexto, opciones como las diría la gente y **lo que pasará si no dices nada**.

### 4.4 Las velocidades (provisional, P191; sin medir)

| Mando | Un día de juego dura | Un año | Para qué |
|---|---|---|---|
| ‖ Pausa (Espacio) | — | — | Mirar, sondear, proponer y planear con calma |
| ▶ ×1 (tecla 1) | 1 minuto | 6 horas | Ver la vida del castro franja a franja |
| ▶▶ ×2 (tecla 2) | 15 segundos | 1,5 horas | Seguir una obra o una siega |
| ▶▶▶ ×3 (tecla 3) | 3 segundos | 18 minutos | El ritmo del prototipo (un año en unos 20 minutos, §1 del prototipo) |
| ▶| Hasta el próximo aviso (tecla 4) | Lo más deprisa que dé el PC | — | Saltar lo que no pide nada; se para en el primer aviso que pida algo |

- En **modo persona** no hay velocidades: 1 hora de juego = 4 minutos reales (P50), y «seguir con la tarea» y «dormir» aceleran hasta que pasa algo.
- Si el director elige en la pregunta 6 que el tiempo corra siempre, el cuadro vale tal cual; si elige estaciones, ×1–×3 se quedan y la asamblea sigue parando.

### 4.5 Versión en `galsim_texto`

El texto no tiene barra fija: la barra es la **cabecera de cada parte**, y los botones, las órdenes. Las órdenes que ya existen no cambian de nombre (las usan los guiones y la prueba `texto_repeticion`); las nuevas son alias y agrupaciones (provisional, P199).

```
── VERANO DEL 300 a. C. · día 97 · Castrolandín · 26 personas ─────────────────────────────
   Comida: unas 4–6 semanas (ninguna apartada) · Normas: ración prudente · Asamblea: en 88 días (otoño)
   Historia: «Que el cerro sea casa» (antes del invierno)
   [ seguir · dia · semana · castro · asamblea · obras · cronica · historia · llevar · pausa · ayuda ]
```

| Botón | Orden en el texto | Qué hace | Ya existe |
|---|---|---|---|
| Castro | `castro [casas\|comida\|campos\|oficios\|gente]` | Sin nada, la pestaña de casas | `gente`, `oficios` (P140) y la tabla del parte; `castro` es nueva y las reúne |
| Asamblea | `asamblea`, `sondear`, `proponer`, `mis-ordenes` | Igual que hoy | Sí |
| Obras | `obras` | «Llegará con la construcción (fase 2)» | Nueva |
| Crónica | `cronica [N]` | Las últimas N líneas del registro, con su causa | Nueva (hoy, el resumen del parte) |
| Historia | `historia` | Capítulo y objetivos (`campanas.md` §6) | Nueva |
| Mapa | `mapa` | «Llegará con el mapa grande»; hoy, una línea de Alto do Castro | Nueva |
| Llevar | `llevar <nombre o número>` | Baja a esa persona (§5.5) | Nueva (`primera-persona.md` §12) |
| Velocidades | `seguir`, `dia [N]`, `semana [N]` | Igual que hoy | Sí |
| Pausa | `pausa` (o `menu`) | S10a (§6.3) | Nueva |
| Códice | `codice [tema]` | Lista de temas o la entrada | Nueva |

## 5. Jugando como una persona (S9)

### 5.1 Qué se ve (decidido en P53; forma, provisional P194)

**Casi nada.** Con las ayudas discretas, por defecto:

```
                                       (primera persona: las manos escardando el mijo,
                                        Camala a dos pasos, el castro arriba)

                                    Toutona · tu hermana
                                    E · Hablar

                                                    ─────────────────────────────────────────
                                                    Hoy toca escardar el mijo con Camala.     (se desvanece en 5 s)
```

- **Al mirar a alguien conocido:** su nombre y su parentesco contigo (P53).
- **Al mirar algo que se puede usar:** la palabra de la acción y su tecla («E · Coger el hacha»).
- **Al empezar cada franja:** una línea en la voz de la persona, que se desvanece (P53).
- **El hambre, el cansancio, el frío, la hora:** en el mundo (`primera-persona.md` §10). Con las ayudas completas, además, brújula, marcadores y estados con iconos.

### 5.2 La rueda de la persona (tecla Q, provisional P194)

Lo que en el gestor son botones, aquí es una rueda que aparece al mantener Q y **no para el tiempo** (lo frena a la cuarta parte mientras está abierta, como en *Kingdom Come*; propuesta, sin medir).

```
                          Seguir con la tarea
               Ir a…                              Hablar con…
        Dormir o descansar        ( Q )                 Pedir u ofrecer
               Lo que sabes                       Hacer otra cosa
                          Subir al organizador
```

| Sector | Qué hace | Base |
|---|---|---|
| **Seguir con la tarea** (también F) | La persona trabaja sola y el tiempo corre hasta el final de la franja o hasta que pase algo | P49, P50 |
| **Hacer otra cosa** | Las actividades que puede hacer aquí; en gris las que no, con su razón («En el último tramo del embarazo no se ara») | `primera-persona.md` §2, §4 |
| **Ir a…** | Los lugares que conoce (P38); anda sola hasta allí | §10 |
| **Hablar con…** | Las personas cerca, y luego el tema (4 en la v0: cómo está, pedir, buscar apoyo, contar) | §9; P54 |
| **Pedir u ofrecer** | Tratos para su obra (§9 bis): jornadas, grano, lana, un animal joven, un favor | P67, P145 |
| **Dormir o descansar** | Descansar una franja; dormir hasta el alba si es de noche | §4 |
| **Lo que sabes** | Su ficha (§5.3) | P55 |
| **Subir al organizador** (también Tab) | Vuelo de cámara hacia arriba; la persona sigue su agenda | P48 |

**Sin rueda, con el teclado** (provisional, P193): WASD andar, Mayús correr, E usar o hablar, F seguir con la tarea, V primera o tercera persona (P46), I la ficha, Tab subir, Esc pausa.

### 5.3 La ficha de la persona (tecla I)

Tres pestañas, en palabras y solo con lo que ella sabe (P53, P55):
- **Lo que sientes:** «Algo de hambre. Cansada de la siega. Te duele la espalda.»
- **Lo que sabes:** su familia, sus deudas y favores, lo que vio y lo que le contaron; **la comida de su casa con la cifra exacta** (P55: abajo se sabe lo propio); sus oficios y ventajas (`habilidades.md` §9: «ventaja caza <letra>» cuando sube de nivel).
- **Lo que se espera de ti hoy:** la agenda de su casa para ella, franja a franja.

### 5.4 La asamblea desde dentro

Si la persona es cabeza de casa o acompaña a la suya, el cuerno llama y la asamblea se juega en la croa: se oyen las razones y ella vota o habla con **su** voz (0025 §3: una sola voz a la vez). Si no va, aviso discreto: «Hay asamblea en la croa. [Ir] [Subir al organizador]».

### 5.5 Versión en `galsim_texto` (la v0 de P56)

```
── BOUTIA [17] · viuda, 38 · verano del 300 a. C. · día 97 · MAÑANA ──────────────────────
   Estás en los campos de abajo con Camala, tu hija, y con Toutona y sus dos hijos.
   Hace calor; la cebada ya amarillea. Toutona se queja de la espalda.
   Se espera de ti: escardar el mijo con Camala, hasta el mediodía.
   Lo que sientes: algo de hambre; descansada.
   [ seguir · hacer <actividad> · ir <lugar> · hablar <persona> <tema> · pedir · mirar
     reserva · sabes · sientes · descansar · dormir · subir · pausa ]
```

| Orden | Qué hace | Entra en la cola como |
|---|---|---|
| `seguir` | Sigue la agenda hasta el final de la franja | Nada (es lo que haría sola) |
| `hacer <actividad>` | Cambia de actividad | Parte de la franja (`primera-persona.md` §13) |
| `ir <lugar>` | Va a otro lugar | Parte de la franja |
| `hablar <persona> <tema>` | Conversación con respuesta inmediata (consulta de solo lectura) | Hablar |
| `pedir <persona> <jornadas> <qué ofrece>` | Trato para su obra | Trato |
| `mirar` | Lo que hay alrededor, en 2–3 líneas | — |
| `reserva` | La comida de su casa, con la cifra exacta (P55) | — |
| `sabes` / `sientes` | La ficha (§5.3) | — |
| `descansar`, `dormir` | Descansa la franja; duerme hasta el alba | Parte de la franja |
| `subir` | Vuelve al gestor | — |
| `llevar <otra>` | Cambia de persona sin subir (P48: por su ficha) | — |

## 6. La pausa (S10)

### 6.1 Qué hace (provisional, P195)

- **Para el mundo del todo.** En el gestor, el Espacio también para, pero deja jugar (pausa activa); **Esc** abre el menú.
- **Detrás, el juego congelado y algo oscurecido**, no una pantalla aparte: el jugador no pierde el sitio.
- **Dos variantes:** la del gestor (S10a) y la de la persona (S10b), que añade lo que P53 deja «en la pausa».

### 6.2 Boceto

```
PAUSA                                         │  VERANO DEL 300 a. C. · media mañana
                                              │  Castrolandín · 26 personas
  Seguir                                      │
  Guardar                     F5              │  Historia · Capítulo 1: El cerro nuevo
  Cargar                      F9              │   ● Que nadie vuelva al castro viejo
  Historia: objetivos         H               │   ○ Nadie pasa hambre hasta la siega
  Códice                      L               │   ○ Que te escuchen
  Opciones                                    │
  Atajos y ayuda              F1              │  Guardado hace 12 minutos («castrolandin»)
  Salir al menú de inicio                     │
  Salir del juego                             │
```

**S10b, llevando a una persona,** añade arriba a la derecha (P53):

```
  BOUTIA · media mañana, en los campos de abajo
  Lo que se espera de ti hoy: escardar el mijo con Camala (mañana); hilar (velada).
  Lo que sientes: algo de hambre; cansada.
  [ Lo que sabes ]
```

| Opción | Adónde lleva | Nota |
|---|---|---|
| Seguir | Al juego | También Esc |
| Guardar | S12: nombre (con uno propuesto: castro, estación y año) y lista de las que hay | Al sobrescribir, pregunta (en el texto no, P161, para no romper los guiones) |
| Cargar | S11 | Si hay cambios sin guardar, pregunta (en el texto no, P162) |
| Historia | S15 | Solo en campaña; en mundo libre, los hitos |
| Códice | S14 | — |
| Opciones | S13, con la dificultad y las ayudas cambiables | La dificultad se anota en la crónica (§3.5) |
| Atajos y ayuda | La tabla de §12 y la ayuda del texto | — |
| Salir al menú de inicio | S19: «¿Guardar antes?» (Guardar y salir · Salir sin guardar · Volver) | — |
| Salir del juego | Ídem, y cierra | — |

### 6.3 Versión en `galsim_texto`

`pausa` (o `menu`) escribe el bloque de arriba como lista numerada; se responde con el número o con la orden de siempre (`guardar`, `cargar`, `historia`, `codice`, `fin`). En el texto el tiempo nunca corre solo, así que la pausa es solo un menú: no cambia nada del mundo ni de la huella.

```
PAUSA · verano del 300 a. C., día 97 · Castrolandín (26 personas) · guardado: «castrolandin», día 90
  1. Seguir                       5. Códice
  2. Guardar [nombre]             6. Opciones
  3. Cargar [nombre]              7. Ayuda (todas las órdenes)
  4. Historia (objetivos)         8. Salir al menú de inicio      0. Salir del juego
```

## 7. Guardar y cargar (S11, S12)

Sobre lo decidido en 0033 (P160–P163). Propuesta para el juego completo (provisional, P196):
- **Ranuras con nombre**, sin límite, y **tres automáticas que rotan**: la víspera de cada asamblea y al empezar cada capítulo. Más el **guardado rápido** (F5) y la **carga rápida** (F9).
- **La lista de partidas** enseña: nombre, castro, estación y año, capítulo (si es campaña), personas, a quién llevabas (0033 y `primera-persona.md` §13: «la partida guardada debe recordar a quién se llevaba»), mundo n.º, dificultad y fecha real.
- **En «Sin ayudas»** (§3.5), solo los guardados automáticos de estación y al salir.
- **Si no carga:** los mensajes de 0033 §5, tal cual, en una ventana («es de otra versión del juego», «el archivo está dañado»).

```
CARGAR
  castrolandin            Castrolandín · otoño del 300 a. C. · cap. 1 · 27 personas · llevabas a Boutius   hoy, 18:40
  auto · asamblea         Castrolandín · víspera del otoño, 300 a. C. · cap. 1 · 26 personas               hoy, 18:31
  mitad                   Castrolandín · verano del 300 a. C. · mundo libre · mundo 7 · Sin ayudas        ayer
```

En el texto: `cargar` sin nombre lista los `.partida` de la carpeta con esas mismas columnas (lo que sabe el sobre de 0033), y `cargar <nombre>` carga.

## 8. Opciones (S13) (provisional, P197)

| Pestaña | Qué hay |
|---|---|
| **Juego** | Dificultad (§3.5; cambiable), ritmo (pregunta 6), avisos que paran el tiempo (cuáles) |
| **Ayudas** | Nivel de ayudas de la persona (P53), del libro de planos (P62) y densidad del gestor (§4.1), juntos o por separado; **Tutorial** (Sí / Solo consejos / No) y «Volver a ver los consejos» (§3.8) |
| **Interfaz** | Tamaño del texto, subtítulos (siempre en la v0, sin voces), contraste, velocidad de los avisos |
| **Sonido** | Volumen general, del mundo, de la música del mundo, de la banda sonora (P174: nunca suenan a la vez) y de la interfaz |
| **Imagen** | Lo de Unreal (Xoán y Antía, en el PC); campo de visión (75–90°) y balanceo al andar (P46) |
| **Controles** | Todas las teclas, cambiables (§12) |
| **Idioma** | Castellano (0004 §4); los demás, en gris: «llegarán con la localización» |

No se ofrece un «modo estricto» sin gaita: 0032 §2 lo deja para cuando el director lo pida.

## 9. El códice (S14)

- **Se llega** desde el inicio, la pausa, la tecla L y el **«¿Qué se sabe?»** de cada ficha, suceso, plantilla de obra o capítulo, que abre la entrada justa.
- **Cada entrada** con el formato de `codice/README.md`: en pocas palabras; lo que se sabe; lo que se discute; lo que hemos reconstruido; licencias; fuentes.
- **La certeza se ve** con la etiqueta escrita y un color discreto (provisional, P197), igual en las fichas, los sucesos y el códice, con los nombres de las secciones del códice (petición 6 de Iria): **Se sabe · Se discute · Reconstruido · Licencia creativa**, que traducen las marcas internas de la biblia [CONSENSO], [DEBATIDO], [RECONSTRUCCIÓN] y licencia. Las marcas entre corchetes son del estudio y **no se enseñan**. «Licencia creativa» lleva, la primera vez que aparece, una línea: «El juego se aparta a sabiendas de lo que se sabe; lo decidió el director». Lo [SIN VERIFICAR] no entra nunca (`codice/README.md`).
- **Índice** por temas (la gente, la casa, la comida, el trabajo, las creencias, la música, Roma…) y por lo que el jugador ha visto («Visto en tu partida»), que es la puerta de entrada natural.

```
CÓDICE                                                          Buscar: [          ]
  Visto en tu partida             LA FIESTA DE LOS PRIMEROS PASTOS
  ▸ La fiesta de los primeros     En pocas palabras: no sabemos qué fiestas había en los castros...
    pastos              Reconstruido
  ▸ ¿Qué lengua hablaban?         Lo que se sabe ................................................ Se sabe
  ▸ La gaita   Licencia creativa  Lo que hemos reconstruido ................................ Reconstruido
  Temas                           Fuentes
  ▸ La gente  ▸ La casa  ...
```

En el texto: `codice` lista los temas (los archivos de `docs/codice/` mientras no haya datos propios) y `codice <tema>` imprime la entrada.

## 10. Historia y fin de capítulo (S15–S17)

Lo que contiene cada pantalla está en `campanas.md` §2 y §3. Aquí, solo su forma:
- **S15 Historia:** capítulo, estampa, objetivo principal y secundarios con su estado (● cumplido, ○ en marcha, ✕ fallado, con la causa en una línea) y los sucesos vividos con su «¿Qué se sabe?».
- **S16 Fin de capítulo:** qué se cumplió y qué no, por qué, cómo queda el castro (la tabla del balance del año, §2.5 del prototipo) y dos botones: **Seguir en el día a día** o **Pasar al siguiente capítulo**; en los capítulos 3 y 4 de Castrolandín, además, **dejar pasar el año** (`campanas.md` §4.3, P204).
- **S17 Fin de la partida:** victoria, final a medias o castro perdido (`campanas.md` §4.4), con la crónica entera y «lo que se sabe de verdad» (el códice del lugar; Iria, 16-12: no sabemos qué pasó, solo lo que se ha excavado y publicado, como dice `campanas.md` §4.4). Botones: **Seguir en mundo libre** y **Volver al inicio**. Con cualquier final (0040 §1); en «castro perdido», sigues con los tuyos donde vivan, o en gris si no queda nadie (`campanas.md` §4.5, P302). Mientras no haya sucesos históricos (fase 7), una línea lo avisa (P301). En el texto: `seguir` o `salir`.
- **S18 ¿Con quién sigues?:** si muere la tuya (0025 §1), fundido a negro, su línea en la crónica y la elección: un hijo o una hija vivos desde los 12 años, o el organizador. No hay fin de partida por eso (0008 §3).

## 11. Cómo se pasa de una vista a otra

| De | A | Cómo | Qué pasa |
|---|---|---|---|
| Gestor | Persona | Tab (la seleccionada o la tuya), doble clic, «Llevar a…» en su ficha o en un aviso | Vuelo de 2–3 s que se puede saltar (P48); la barra y los botones se desvanecen |
| Persona | Gestor | Tab o la rueda | Vuelo hacia arriba; la persona sigue su agenda |
| Persona | Otra persona | Su ficha (I → Lo que sabes → la persona → Llevar) | Dos pasos, sin subir (P48) |
| Cualquiera | Pausa | Esc | Se congela |
| Gestor | Asamblea | Llega la asamblea (para el tiempo) o J | Ventana encima del castro |
| Persona | Asamblea | El cuerno; «Ir» | Se juega desde dentro (§5.4) |

## 12. Atajos (provisional, P193; todos cambiables)

| Tecla | Gestor | Persona | Menús |
|---|---|---|---|
| Esc | Pausa | Pausa | Atrás |
| Espacio | Parar o seguir el tiempo (pausa activa) | Pasar la frase de un diálogo | Aceptar |
| 1, 2, 3, 4 | Velocidades ×1, ×2, ×3 y «hasta el próximo aviso» | — | — |
| WASD y flechas, rueda, Q/E | Mover, acercar y girar la cámara | WASD andar; Q la rueda; E usar o hablar | Moverse por la lista (flechas) |
| Mayús | Cámara rápida | Correr (cansa) | — |
| Tab | Llevar a la persona seleccionada o a la tuya | Subir al organizador | — |
| F | — | Seguir con la tarea | — |
| V | — | Primera o tercera persona | — |
| I | — | **«Tú»**: lo que llevas (inventario), sientes, sabes y hoy (§20.5) | — |
| M | Mapa de la comarca | **Mapa de la persona** (§20.3) | — |
| Z | **Vista por capas**: entera → sin techos → sin paredes (§20.4) | Ídem, con límites | — |
| G | — | Dejar lo que tienes en la mano (`objetos-e-inventario.md` §2) | — |
| C | Castro | — | — |
| J | Asamblea | — | — |
| O | Obras: el libro de planos | — | — |
| R | Crónica | — | — |
| H | Historia (objetivos) | Historia | — |
| L | Códice | Códice | — |
| F1 | Atajos y ayuda | Ídem | Ídem |
| F2 | Densidad de la interfaz (limpia, discreta, completa) | Ayudas (ninguna, discretas, completas) | — |
| F5, F9 | Guardado y carga rápidos | Ídem | — |

- **Por qué estas letras:** WASD, Q y E son de la cámara en el gestor y del cuerpo en la persona (lo que esperan los jugadores de *Manor Lords*, *Total War* y *Kingdom Come*); las de los paneles, por su inicial en castellano cuando está libre (C, O, R, H, M, L) y, si no, por una palabra cercana (J de junta, porque la A es de la cámara). «Junta» es solo mnemotecnia del estudio y **no se enseña** en la tabla de atajos ni en ningún texto: en castellano de hoy evoca instituciones modernas (y en Galicia, la Xunta), y la guía de habla (§4.4) dice «cuando se juntan las casas» (revisión de Iria, 16-12).
- **Mando de consola:** fuera de la v0; cuando llegue, la rueda (Q) ya es la forma natural de un mando.

## 13. Sonido de la interfaz (para Uxía)

Capa G de `sonido.md` (2 voces). Propuesta (provisional, P198):
- **Sonidos de materia, cortos y bajos:** madera contra madera al elegir, el roce de un paño al abrir un panel, una piedra pequeña al confirmar. Nada de campanillas ni tonos electrónicos.
- **La banda sonora** en el inicio y en la estampa de carga, con la paleta de P170 (Uxía); en la pausa, se baja y queda el ambiente del mundo congelado, muy bajo.
- **Avisos:** los que piden algo (asamblea, dilema) con el **cuerno dentro del mundo** cuando tiene sentido (la asamblea, idea de Iria); los demás, sin sonido o con un toque de interfaz muy suave. Un nacimiento o una muerte se oyen en el mundo (llanto, lamento lejano), no con un tono de interfaz.
- **En modo persona** no hay sonidos de interfaz salvo la rueda (un roce) y el guardado.

## 14. Lo que debe revisar Iria (revisado el 16-12: apto con cambios, sin veto)

Veredicto y detalle en `menus-campanas-revision-iria.md` §3. Aplicado: los retoques de la ficha de campaña (§3.3), «escardando el mijo» (§5.1), «J · Asamblea» sin «junta» (§12), los nombres «Realista» y **Se sabe · Se discute · Reconstruido · Licencia creativa** (§3.4, §3.5, §9) y Alto do Castro en el paisaje del inicio (§3.1). Regla para las estampas de carga: la primera frase no da por hecho lo reconstruido, y las de mundo libre no nombran pueblos (*Cileni*) para el 300 a. C. Lo que se le pidió revisar:

1. Los **textos de la ficha de campaña** (§3.3) y las **tres maneras de empezar** (§3.6): que ninguna frase dé por hecho lo reconstruido.
2. La **etiqueta de certeza** y sus nombres visibles (§9): si «licencia creativa» se enseña así al jugador.
3. **«J de junta»:** el panel se llama «Asamblea»; la tecla solo es mnemotecnia. Que no choque con la guía de habla (nadie en el juego dice «junta» si no tiene base).
4. Las **estampas de carga** (§3.7): voz del códice, con fechas; la de cada capítulo, en `campanas.md`.
5. **El paisaje del inicio** (§3.1): el valle del Umia hacia el 300 a. C. (vegetación de `paleoambiente.md` y carbones de Castrolandín, §1.4 de su ficha), no el de hoy.

## 15. Lo que necesita Xoán para la maqueta

**Formato:** una página que se pueda pulsar (HTML autónomo), con las pantallas enlazadas según el mapa de §2 y los atajos de §12 que tengan sentido sin simulación (Esc, Tab, C, J, H, L, F1). No corre la simulación: los datos son fijos.

**Pantallas, por prioridad:**
1. **Completas (las que el director pulsará):** S1 Inicio, S3 Ficha de campaña, S4 Ajustes, S5 ¿Quién eres tú?, S8 Gestor, S9 Persona, S10a y S10b Pausa, S14 Códice y **S15 Historia** (es lo nuevo de la campaña; contenido, el boceto de `campanas.md` §6).
2. **Una ventana de suceso** encima de S8: «Lo que pide Boutius» (`campanas.md` §6), con sus tres opciones, «lo que pasará si no dices nada», el botón «Llevar a Boutius» y su «¿Qué se sabe?».
3. **Como cajas con su título y sus botones de salida:** S0, S2, S6, S7, S11–S13 y S16–S19.

**Contenido de ejemplo** (no texto de relleno): el de los bocetos de este documento y de `campanas.md` §6, con la semilla 42: 27 personas en 9 casas, las de Reburrus, Alluquius, Vecius, Burnus, Boutius, Deocena, Camalus, Veroblius y Medamus (lo que da `galsim_texto --seed 42`; la maqueta del prototipo de `un-ano-en-castrolandin.md` §2.2, con 6 casas, es anterior y no vale de ejemplo; P215). Los textos de la ficha de campaña (§3.3) y de las tres maneras de empezar (§3.6) ya están revisados por Iria: se copian tal cual.

**Nombres que tienen que salir así** (revisión de Iria, 16-12):
- **Dificultad:** Más llevadero · **Realista** (por defecto) · Sin ayudas · A medida. Nunca «Como fue».
- **Certeza:** **Se sabe · Se discute · Reconstruido · Licencia creativa**, como etiqueta escrita con un color discreto, igual en las fichas, los sucesos y el códice (§9). Nunca las marcas internas ([CONSENSO], [RECONSTRUCCIÓN]…). «Licencia creativa», con su línea de explicación la primera vez (en la maqueta, en la entrada de la gaita del códice).
- **Atajo J:** «J · Asamblea». La palabra «junta» no aparece en ningún sitio.
- **El castro viejo**, no «los de abajo»: Alto do Castro está más alto que Castrolandín.

**El inicio (S1):** el paisaje desde la croa de Castrolandín, con **Alto do Castro humeando al fondo** (a unos 750–800 m al SSE y unos 30 m más alto, con su parapeto; idea de Iria) y la estación del calendario del jugador (P198). Lo que hay y lo que no hay en ese paisaje (sin eucalipto, pinares, maíz, viñas, soutos, muros de fincas, hórreos ni caminos empedrados; nada en los manantiales; los otros castros del municipio, sin habitar), en `menus-campanas-revision-iria.md` §3, punto 5. Para la maqueta basta una lámina o un boceto; **Iria revisa la captura** antes de enseñarla.

**Estados de cada botón:** normal, encima, pulsado, **gris con su razón** (§1: «llegará con la construcción (fase 2)») y **nuevo** (lo recién desbloqueado).

**Variantes de un mismo momento** (como capturas, no hace falta que se cambien en vivo): las tres densidades del gestor (§4.1) y los tres niveles de ayudas de la persona (P53).

**Lo que tiene que comunicar** (cómo dibujarlo es suyo):
- el gestor mira y propone, no manda (no hay botón de «mandar»; la asamblea vota);
- la persona vive sin interfaz;
- lo que no se puede, en gris y con su razón;
- la certeza, siempre a mano y con el mismo aspecto en todas partes;
- la campaña da dirección (el objetivo en la barra y en S15) sin convertir el castro en una lista de tareas.

**Cómo se comprueba:** las métricas de §16 que se pueden medir en la maqueta (pulsaciones del arranque al castro, de proponer en la asamblea y de guardar; ningún botón muerto) y la primera partida del director: ¿encuentra la asamblea, la Historia y el códice, y sabe bajar a una persona y volver?

## 16. Métricas y pruebas

| Qué | Cómo se mide | Objetivo (equilibrio) |
|---|---|---|
| **Del arranque al castro** | Pulsaciones y tiempo desde S1 hasta S8 con las opciones por defecto | Campaña: 3 pulsaciones (Campaña · Empezar · una de las tres maneras de empezar); menos de 60 s con la carga |
| **Proponer en la asamblea** | Pulsaciones desde el gestor hasta una propuesta en cola | 3 como mucho (J · elegir · Proponer) |
| **Guardar** | Desde el juego | 1 (F5) o 2 (Esc · Guardar) |
| **Ningún botón muerto** | Revisión de la maqueta y prueba del texto | Todo lo gris tiene razón escrita |
| **Los menús no tocan el mundo** | Prueba automática del texto: un guion que abre `pausa`, `castro`, `historia`, `codice` y `cargar` sin nombre entre días da la misma huella que sin abrirlos | Misma huella |
| **El texto sigue sirviendo a las pruebas** | `texto_repeticion` y `texto_guardar` sin cambios: el menú de inicio no sale con `--guion`, `--repetir` ni `--cargar` | Pasan igual |
| **Se entiende sin leer** | Primera partida del director con la maqueta: ¿encuentra la asamblea, sabe bajar a una persona y volver? | Sin preguntar |

## 17. Provisionales de detalle (P185–P199)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P185 | La reserva de año malo (106 c) se juzga en C7 en la víspera de la cosecha de invierno del año 2 (`un-ano-en-castrolandin.md` §3.7.1) | Medirla a los 365 días (plana); quitarla de C7 | Criterios de la comida |
| P186 | Mapa de pantallas S0–S19; Esc siempre atrás; lo gris con su razón; inicio con Continuar, Campaña, Mundo libre, Cargar, Códice, Opciones y Salir | Inicio que va directo a la partida; sin «Continuar» | Todo el juego |
| P187 | Ajustes de partida: época (solo Hierro, 300 a. C., hasta la pregunta 8), lugar (Castrolandín), dificultad, ritmo, ayudas y mundo n.º visible | Esconder lo que no hay; semilla oculta | Nueva partida |
| P188 | Dificultad: Más llevadero, **Realista** (por defecto; antes «Como fue», cambiado por la revisión de Iria), Sin ayudas y A medida; nunca más dura que la historia; cambiable en la pausa y anotada en la crónica | Más niveles; un nivel que endurezca el mundo; fijarla al empezar | Todo el juego |
| P189 | ¿Quién eres tú?: tres maneras de empezar sacadas del grupo real, cualquier persona desde los 12 años y «elegir después» | Elección obligatoria al empezar (0025 §1 al pie de la letra) | Inicio de la partida |
| P190 | Gestor: barra fina arriba (estación, hora, tiempo, velocidad, gente, comida en horquilla con la reserva aparte, normas, asamblea, objetivo) y botones abajo; tres densidades | Interfaz completa siempre visible (tipo *Age of Empires*); solo paneles | Vista de gestor |
| P191 | Velocidades del gestor: ×1 = 1 min por día, ×2 = 15 s, ×3 = 3 s, y «hasta el próximo aviso». Sin medir | Otras cifras tras la demo; solo ×1 y ×3 | Ritmo del gestor |
| P192 | Abrir un panel no para el tiempo; la asamblea y los dilemas sí (hasta la pregunta 6); pausa activa con Espacio | Que todo panel pare el tiempo | Ritmo del gestor |
| P193 | Atajos de §12, todos cambiables | Otras letras | Controles |
| P194 | Persona: sin barra; rueda de acciones con Q que frena el tiempo a la cuarta parte; ficha con tres pestañas (I) | Menú de lista; rueda que para el tiempo | Modo persona |
| P195 | Pausa con el juego congelado detrás, dos variantes (gestor y persona) y lo que P53 deja «en la pausa» | Pantalla aparte | Pausa |
| P196 | Guardado: ranuras con nombre, tres automáticas que rotan (víspera de asamblea e inicio de capítulo), F5 y F9; en «Sin ayudas», solo las automáticas | Solo a mano; una sola automática | Guardar y cargar |
| P197 | Opciones en 7 pestañas; certeza con etiqueta escrita y color discreto en todo el juego, con los nombres **Se sabe · Se discute · Reconstruido · Licencia creativa** (revisión de Iria); sin modo estricto (0032 §2) | Iconos de certeza | Opciones, códice |
| P198 | Inicio con el paisaje de la croa en la estación del calendario del jugador; sonidos de interfaz de materia (madera, paño, piedra), avisos con el cuerno cuando tiene sentido | Imagen fija; sonidos de interfaz clásicos | Inicio, avisos |
| P199 | `galsim_texto`: el menú de inicio solo en modo interactivo (sin `--guion`, `--repetir` ni `--cargar`); órdenes nuevas como alias (`castro`, `cronica`, `historia`, `mapa`, `obras`, `llevar`, `pausa`/`menu`, `codice`); ninguna cambia la huella; lo que cambia el mundo (dificultad, personaje propio) entra en la partida | Renombrar las órdenes de hoy (rompe guiones y pruebas) | Prototipo en texto |

## 18. Orden de trabajo propuesto (para Antía, en el texto)

1. **`pausa`, `castro`, `cronica`, `historia` (vacía si no hay campaña) y `codice`**: solo lectura, sin tocar el núcleo. Prueba de «los menús no tocan el mundo».
2. **El menú de inicio** (S1, S3, S4, S5) en modo interactivo, con la dificultad «Realista» como única activa hasta que existan los mandos de `data/`.
3. **`llevar` y el modo persona** de §5.5, cuando lleguen las órdenes de persona (`primera-persona.md` §13).
4. **La campaña** (`campanas.md` §6), cuando exista su sistema.

## 19. Riesgos

- **Demasiados paneles para un juego que quiere inmersión.** Mitigación: la densidad limpia y la discreta por defecto; ninguna cifra en pantalla que no sea la de la barra.
- **Que «pausa activa» convierta el juego en una hoja de cálculo parada.** Si el director elige en la pregunta 6 que el tiempo corra, conviene medir en la demo cuánto tiempo pasa el jugador parado.
- **Atajos que chocan** entre el gestor y la persona: el mismo dedo hace cosas distintas (Q gira la cámara arriba y abre la rueda abajo). Se prueba en la maqueta; si confunde, la rueda pasa al botón central del ratón.
- **La dificultad «Más llevadero» toca el mundo:** es fácil que se convierta en la que todos juegan y que el juego se mida con ella. Los criterios (C1–C9, H1.4) se miden siempre con «Realista».
- **Elegir después** (P189) se aparta de la letra de 0025 §1. Si el director quiere la elección obligatoria, basta con quitar el botón.
