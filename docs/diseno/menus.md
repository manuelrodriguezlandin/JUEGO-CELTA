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
| **Zonas** | N (propuesta; Z es la vista por capas) | Las zonas de trabajo y los encargos (`modos-de-juego.md` §7.5.1): una fila por zona con quién va hoy, por qué no, cómo aguanta y lo guardado (leñera, montón, bellota) | Marcar, sugerir, quitar, pedir más gente, ofrecer un campo a una casa; mandar a alguien de encargo y hacerle volver | 0052 §8; 0055; P478–P479, P510–P521 |
| **Crónica** | R | El registro de lo que ha pasado, con su causa, filtrable por casa, persona y tipo | Mirar; ir al sitio; «¿Por qué?» abre la causa | §2.2, punto 1, del prototipo |
| **Historia** | H | En campaña: capítulo, objetivos, sucesos vividos (S15). En mundo libre: los hitos del castro | Mirar; ver el «¿Qué se sabe?» de cada suceso | `campanas.md` |
| **Mapa** | M | La comarca: castros vecinos, caminos, monte. En gris hasta el mapa grande, salvo Alto do Castro | Mirar; más adelante, tratos y viajes | 0036 §1 puntos 3–5 |
| **Llevar** | Tab | Baja a la persona seleccionada o, si no hay, a la tuya | — | 0025 §1; P48 |
| **Códice** | L | S14, abierto en el tema de lo seleccionado si lo tiene | Leer | Códice |

**Con el ratón** (propuesta): clic izquierdo, seleccionar y abrir su ficha; **doble clic en una persona, llevarla**; clic derecho, menú corto (Llevar · Ficha · Seguir con la cámara · ¿Qué se sabe?). **No hay clic derecho para «mandar»**: lo que se pide a una persona es un encargo, desde el panel Zonas o desde su ficha («Encargar…»), y puede decir que no (0054 §2, §7.6).

**Lo que interrumpe** (hasta que el director responda la pregunta 6, como hoy, P34): la asamblea y los dilemas paran el tiempo y abren su ventana; todo lo demás llega como aviso. Abrir un panel **no** para el tiempo (provisional, P192); para pararlo está el Espacio, y en pausa se puede mirar, sondear y proponer.

### 4.3 La asamblea y los dilemas en el gestor

La ventana de la asamblea es la de `un-ano-en-castrolandin.md` §2.3 en pantalla: propuestas a la izquierda; a la derecha, cada casa con su postura, su peso y su razón en una frase, y tu voz. Tres botones por propuesta: **Sondear**, **Proponer**, **Insistir** (con su coste escrito: «Clutamus y Medamus te escucharán menos»). Los dilemas, igual que en §2.4 del prototipo: contexto, opciones como las diría la gente y **lo que pasará si no dices nada**.

### 4.4 Las velocidades (provisional, P191; sin medir)

| Mando | Un día de juego dura | Un año | Para qué |
|---|---|---|---|
| ‖ Pausa (Espacio) | — | — | Mirar, sondear, proponer y planear con calma |
| ▶ ×1 (tecla 1) | 2 minutos (P1318; antes 1) | 12 horas | Ver la vida del castro franja a franja: salir, llegar y el gesto |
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
- **Avisos:** los que piden algo (asamblea, dilema) con el **cuerno dentro del mundo** cuando tiene sentido (la asamblea, idea de Iria); los demás, sin sonido o con un toque de interfaz muy suave. Un nacimiento o una muerte se oyen en el mundo (llanto de la criatura, llanto contenido; Iria, `sonido.md` §19.6), no con un tono de interfaz.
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
| P191 | Velocidades del gestor: ×1 = 1 min por día (2 min desde P1318), ×2 = 15 s, ×3 = 3 s, y «hasta el próximo aviso». Sin medir | Otras cifras tras la demo; solo ×1 y ×3 | Ritmo del gestor |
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

## 20. Revisión de 0042: estilo cálido, iconos, mapa, capas, inventario y diálogo

_Roi, 16-12-2026, tarde. Encargo de [0042](../decisiones/0042-interfaz-calida-inventario-interaccion-y-capas.md). Lo de detalle, provisional (P345–P352, §20.10). El estilo concreto de la decoración espera a la pregunta 15 de `pendientes.md`; todo lo demás sirve con cualquier respuesta._

### 20.1 El estilo cálido en todas las pantallas (0042 §2 y §7; P346)

**El principio:** la interfaz parece **hecha a mano con los materiales del castro**, no impresa. Se separa en dos capas para que Xoán pueda avanzar ya:

1. **Materiales (valen con cualquier respuesta a la pregunta 15):**
   - **Paneles de lana tejida** (sarga o pata de gallo, en pardos, crudos, negro y los tintes de `indumentaria-y-aspecto.md` §2.5), tensados en **bastidores de madera de roble** con la veta a la vista.
   - **Botones de madera tallada o de hueso**, que se hunden al pulsarlos; las pestañas, de **cuero cosido** con su puntada.
   - **Esquinas atadas con cordel**; separadores de cuerda.
   - **El mapa, sobre piel curtida** (§20.3); los avisos, como **tablillas de madera** colgadas.
   - **Lo que no es del mundo se distingue:** el códice (la voz de hoy, de la arqueología) va en **papel de cuaderno de campo**, con su lápiz y su escala. Así el jugador sabe, sin leerlo, cuándo le habla el castro y cuándo le habla el estudio.
2. **Decoración (depende de la pregunta 15):** cenefas en los bordes, adornos en las esquinas y en los botones principales.
   - Con **a** o **c**: el repertorio castreño que verifique Iria (sogueado o cordón, espirales, trisqueles, rosetas, círculos), **sin esvásticas curvas** (postura de Breogán).
   - Con **b**: entrelazados en esa misma capa, nada más.

**Reglas de claridad (no negociables, para que lo bonito no se vuelva difícil):**
- **Nada de adorno detrás del texto.** El texto va siempre sobre un fondo liso (el crudo de la lana o el pardo del cuero) con contraste suficiente para leerse de un vistazo (objetivo: 4,5 a 1, la norma habitual de accesibilidad).
- **Densidad según la pantalla:** marcos grandes y ricos en el inicio (S1), la pausa (S10), el códice y los fines (S16–S17); **marcos finos** en el gestor (la barra y los paneles) y **casi nada** en el modo persona, que sigue sin interfaz (P53).
- **Tipografía:** títulos con letra de aspecto **inciso** (como grabada), y el cuerpo con una letra muy legible y de buen tamaño. **Nada de letras «celtas» unciales:** son de los manuscritos irlandeses medievales, el mismo anacronismo que los nudos (Iria lo confirma). Fuentes de licencia libre (OFL), en `licencias.md` (Xoán).
- **Los colores dicen algo y siempre igual:** la certeza (Se sabe · Se discute · Reconstruido · Licencia creativa) con su color discreto de P197; lo gris, con su razón; lo nuevo, con un brillo de brasa. Ningún significado solo por el color (daltonismo): siempre con palabra o forma.
- **Sonido de materia** (P198, Uxía): madera, paño, cuero y piedra; casa con los materiales.

**Cada pantalla** (para la maqueta v3):

| Pantalla | Cómo se viste |
|---|---|
| S1 Inicio | Las opciones en un bastidor de madera grande sobre el paisaje; la opción activa, con su icono grabado |
| S8 Gestor | Barra de arriba como una **correa de cuero** con la estación y la comida; botones de abajo como **fichas de madera** con su icono y su letra; paneles de lana en bastidor fino |
| Ventana de asamblea y sucesos | Un **paño grande** con las casas en corro alrededor de la propuesta |
| S9 Persona | Nada fijo. La rueda (Q), un **disco de madera** con los iconos tallados |
| «Tú» (I) | La piel extendida en el suelo con lo que se lleva encima (§20.5) |
| Mapa (M) | Piel curtida (§20.3) |
| Diálogo | Una **banda de lana** a lo ancho, abajo (§20.6) |
| S10 Pausa, S11–S13 | Bastidor grande; las ranuras de guardado como tablillas |
| S14 Códice | Cuaderno de campo (la voz de hoy) |

### 20.2 Un icono por opción (0042 §1; P345)

**La regla:** si existe un símbolo universal (pausa, velocidades, guardar), se mantiene, **dibujado con el estilo** (grabado en madera); si no, un **objeto o un lugar del 300 a. C.** que se entienda sin leer. Cada icono va siempre con su palabra y su tecla. Los dibuja Xoán (material propio); Iria revisa que cada objeto sea de la época.

**Gestor (botones de abajo y barra):**

| Opción | Icono | Por qué |
|---|---|---|
| **Castro** (C) | Una **cabaña redonda con cubierta cónica** y un hilo de humo | Es la casa del 300 a. C. en Castrolandín; el humo es «aquí vive gente» |
| **Asamblea** (J) | Un **cuerno** de llamada | El cuerno llama a la asamblea en el mundo (§13, idea de Iria): el icono y el sonido dicen lo mismo |
| **Obras** (O) | **Dos estacas con una cuerda tendida** (el replanteo) | El primer gesto de toda obra (`construccion.md` §7); no se confunde con «Castro» |
| **Crónica** (R), con **Historia** dentro (§20.7) | Un **hogar con su fuego** | Lo que pasó se cuenta junto al fuego; no hay escritura en el castro |
| **Mapa** (M) | Un **cerro con un río** que serpentea al pie | El cerro de Castrolandín y el Umia |
| **Llevar** (Tab) | Una **huella de pie descalzo** | Bajar al suelo, ir a pie |
| **Códice** (L) | Una **laja grabada con cazoleta, anillo y surco** (22-12, veto de Iria: la paleta se leía como una pluma de escribir, medieval, y no hubo escritura propia antes de Roma) | Una piedra marcada que se lee como «lo que se sabe»; sirve también de sello del códice en sus páginas |
| **Menú / pausa** (Esc) | **‖** grabado | Universal |
| **Velocidades** | **▶ ▶▶ ▶▶▶ ▶|** grabados | Universal |
| **Comida** (barra) | Un **cuenco con grano** | Lo que se mide |
| **Gente** (barra) | **Tres figuras** de pie | Ídem |

**Persona (la rueda de Q y la ficha):**

| Opción | Icono |
|---|---|
| Seguir con la tarea (F) | Dos manos con la hoz |
| Hacer otra cosa | La hoz y el huso cruzados |
| Ir a… (abre el mapa) | Huellas que se alejan |
| Hablar con… (incluye pedir y ofrecer, §20.7) | Dos cabezas de perfil, frente a frente |
| Dormir o descansar | El sayo enrollado |
| Tú: lo que llevas, sientes y sabes (I) | El zurrón |
| Subir al organizador (Tab) | Un ave planeando (la vista desde arriba) |
| Mapa (M) | El cerro con el río (el mismo que en el gestor) |

**Estados**, con las ayudas completas (P53): cuenco vacío (hambre), brasas apagadas (frío), espalda doblada (cansancio), gota (sed). Con las discretas, no salen: se ven en el mundo.

### 20.3 El mapa de la persona (0042 §3; P347)

**Qué es:** el mapa de lo que **ella** conoce, no el del mundo. Se abre con **M** (o desde «Ir a…» en la rueda), ocupa casi toda la pantalla y **frena el tiempo a la cuarta parte**, como la rueda (P194). **Sin minimapa fijo:** la persona sigue sin interfaz (P53); con las ayudas completas, solo una pequeña brújula arriba.

**Cómo se ve:** **piel curtida extendida**, con el relieve sombreado en tierra y ocre, los ríos en trazo oscuro y los sitios dibujados como pequeños dibujos (la cabaña, el campo, el bosque). **No pretende ser un objeto del castro:** no hay prueba de mapas en la cultura castreña, y el códice lo dice («El mapa es una ayuda del juego: dibuja lo que esta persona conoce»). Es piel porque el papel no existe y el estilo pide materia; **la tablilla tallada** se descarta porque no se lee igual de bien con el zoom.

**Qué enseña:**
- **Dónde está ella:** una marca clara (su silueta pequeña con la dirección a la que mira). Es lo primero que se ve: el mapa se abre centrado en ella.
- **Lo que conoce de sobra,** dibujado entero: su casa, los campos de su casa, la croa, la fuente, el pasto y el monte donde va, el castro viejo y el camino entre los dos. Salen de los lugares de la agenda (casa, croa, campos, pasto_monte, bosque, rio_fuente) y de su historia (dónde nació, dónde vivió).
- **Lo que ha pisado:** lo que se va descubriendo a medida que anda, con el trazo seguro.
- **Lo que solo conoce de oídas** (le han contado, `personas.md` §11): trazo suave y punteado, con su nombre en su voz («donde dicen que hay buen junco»).
- **Lo que no conoce:** la piel en blanco, sin dibujo. Ni niebla de guerra en cuadrícula ni «?»: simplemente, no está.
- **Nombres en su voz** (guía de habla): «el castro viejo», «la fuente», «el monte de los robles»; nunca «Alto do Castro» ni topónimos de hoy. Con las ayudas completas, al pasar el ratón, el nombre de hoy entre paréntesis y en el color del códice.
- **Dos acercamientos:** **el castro** (las casas y la croa, con la de los suyos marcada) y **los alrededores** (el territorio de `territorio-del-castro.md`). Más allá, cuando exista el mapa grande, la comarca que conozca.

**Qué no enseña:** a otras personas (no hay «dónde está Camalus»: hay que buscarlo o preguntar), lo que ella no sabe (ni el ganado ajeno ni lo que hay en otras casas), cifras.

**Qué hace:** clic en un sitio conocido → **«Ir allí»** (anda sola hasta allí, como «Ir a…»; el tiempo vuelve a correr normal mientras anda y se puede interrumpir con cualquier tecla de movimiento). Así «Ir a…» y el mapa son la misma cosa (§20.7).

```
┌ LO QUE CONOCE COMEA ──────────────────────────────────────── [castro] [alrededores] ┐
│                         ·  ·  ·  ·  (monte, de oídas: «donde dicen que hay junco»)   │
│        ≈≈ bosque de robles ≈≈                                                        │
│                  ╲                                                                   │
│        campos de  ╲      ▲ CROA                                                      │
│        tu casa ▦▦  ╲    ◯◯◯  ◯ ← tu casa                                             │
│                     ╲  ◯ ◯ ◯                                                         │
│          ~~~~~~~~~   ●➤ estás aquí (camino del castro viejo)                         │
│      ~~ río ~~~~                ╲                                                     │
│                                   ▲▲ el castro viejo                                 │
│                                                                                      │
│  Clic en un sitio: Ir allí · Rueda: acercar · M o Esc: cerrar                        │
└──────────────────────────────────────────────────────────────────────────────────────┘
```

**En el gestor**, M sigue siendo el mapa de la comarca (§4.2) con el mismo aspecto de piel, pero con todo lo que sabe el castro y no lo de una sola persona.

**En `galsim_texto`:** `mapa` en modo persona da la lista de lugares que conoce, con el que está marcado y los de oídas aparte; `ir <lugar>` sigue igual.

### 20.4 La vista por capas (0042 §8; P348)

**Qué hace:** quita por capas lo que tapa el interior. **Z** pasa por tres estados y vuelve al primero; también hay un botón de tres posiciones en la barra del gestor (icono: una cabaña cortada).

| Estado | Qué se ve |
|---|---|
| **1 · Entera** | Como es |
| **2 · Sin techos** | Fuera las cubiertas (y los aleros); se ven el suelo, el hogar, los bancos, las vasijas, la gente dentro y el armazón cortado a la altura de las paredes |
| **3 · Sin paredes** | Las paredes cortadas a la altura de la rodilla; se ve el interior entero, la planta y, en las obras, qué tareas están hechas (postes, entramado, barro) y, con la piedra (etapa 3), las hiladas con su calidad |

**En el gestor:**
- **Sin nada seleccionado,** Z corta **todas** las construcciones del castro: sirve para ver de un golpe quién duerme bajo techo y qué tiene cada casa.
- **Con una casa u obra seleccionada,** Z corta **solo esa**, y la cámara se acerca un poco: el «corte de una cabaña» que enseñará Xoán.
- **Lo que se ve dentro** es el estado real (objetos en su sitio, `objetos-e-inventario.md` §5; gente en su franja). No da cifras nuevas: el grano se ve en sus vasijas, no en kilos.

**En el modo persona (límites):**
- Solo funciona en la **cámara en tercera persona** (en primera persona no hace falta: se ve lo que tienes delante).
- Solo corta **la construcción en la que está ella** o una de **su casa** o de **su obra** a menos de unos 20 m. Las casas ajenas no se abren: verlas por dentro sería saber lo que ella no sabe (información imperfecta, 0009) y espiar en un juego de gente con vida propia.
- Solo llega al **estado 2** (sin techo); el 3 es del gestor. Dentro de la casa, el corte se hace solo al entrar si la cámara choca con la cubierta (como en cualquier juego en tercera persona), y Z lo deja fijo.
- Con las ayudas en «inmersión total» no está.

**En `galsim_texto`:** no aplica (no hay cámara). `mirar` dentro de una casa ya cuenta lo que hay.

### 20.5 El inventario y la ficha juntos: «Tú» (I) (0042 §4; P349)

- **I** abre un solo panel, **«Tú»**, con cuatro pestañas: **Lo que llevas** (el inventario, se abre por defecto), **Lo que sientes**, **Lo que sabes** y **Hoy** (lo que se espera de ti). Sustituye a la ficha de §5.3, que tenía tres pestañas en I: así hay **un botón de inventario** (lo que pide el director) sin una tecla más para la ficha.
- **Lo que llevas:** las dos formas de `objetos-e-inventario.md` §8.4 (cuadrícula o lista); el director elige en la demo.
- **Abrir «Tú» frena el tiempo** a la cuarta parte, como la rueda y el mapa (en todas, la misma regla).

### 20.6 El diálogo (0042 §6; P350)

**Sobre lo diseñado** (`primera-persona.md` §9, P54, P71): se habla por temas y la respuesta sale de la simulación (relación, carácter, ánimo, parentesco, lo que sabe), deja memoria y una línea en la crónica. Lo nuevo es **cómo se ve** y **cómo crece**.

**Cómo se ve:**
- Una **banda de lana** a lo ancho, en el tercio de abajo; la cámara se acerca a la otra persona por encima del hombro de la tuya. El mundo sigue y se ve detrás.
- **Arriba de la banda:** su nombre, su relación contigo o su casa (P53) y **su gesto en palabras** («te mira con cansancio»). Ninguna cifra de relación ni de ánimo; con las ayudas completas, una línea más: «Os lleváis bien · le debes dos jornadas».
- **En medio:** lo que dice, entre comillas latinas, en castellano sobrio (guía de habla de Iria). Espacio pasa la frase.
- **Abajo:** los temas como **fichas de madera** con su icono; los que no se pueden, en gris con su razón.
- **Al acabar:** una línea que se desvanece con lo que queda: «Anderca lo recordará: la ayudaste».
- **El tiempo** se frena a la cuarta parte mientras se habla (como la rueda): hablar cuesta un rato, pero el mundo no se para.

**Conversación de ejemplo** (semilla 42, primavera del 300 a. C., día 40). El jugador lleva a **Comea**, de la casa de Burnus. En la fuente se encuentra a **Anderca**, la mujer de Boutius: su casa es la que subió con menos grano (`campanas.md` §6). Frases de ejemplo, **pendientes de la revisión de Iria**.

```
                                    (la fuente; Anderca llena un odre, Medama a su lado)
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│  ANDERCA · de la casa de Boutius · te mira con cansancio                                     │
│                                                                                              │
│  «Bien no estamos. El grano se nos va antes de tiempo y hasta la siega queda mucho.         │
│   Medama come como una mayor.»                                                               │
│                                                                                              │
│  [Cómo está] [Preguntar por…] [Pedir…] [Ofrecer…] [Buscar apoyo…] [Contar…] [Consolar]       │
│  [Reprochar — no hay nada que reprocharle]                                      [Despedirse] │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

El jugador elige **Buscar apoyo… → «Que todas las casas coman menos hasta la siega»** (la ración de la asamblea de verano):

```
│  ANDERCA · lo piensa                                                                         │
│  «Si lo pide tu casa, Boutius no dirá que no; es lo que él quería. Pero que sea igual para  │
│   todas: que no coman menos solo los que tienen menos.»                                      │
│                                                                                              │
│  · La casa de Boutius apoyará la ración en la asamblea de verano                       (se va)│
```

La respuesta sale de la simulación: su casa va justa (la propuesta le conviene), su relación con la casa de Burnus es buena y su carácter pide justicia en el reparto. Con otra persona o en otro momento, otra respuesta. **Lo que se consigue abajo sirve arriba:** la postura de la casa de Boutius cambia en el sondeo del gestor.

**Más adelante, con respuestas de tono** (0025 §3, P71). Tras su frase, el jugador contesta con 2–4 opciones, cada una con su tono marcado por un pequeño icono (mano abierta, conciliador; puño, firme; perfil vuelto, evasivo; sonrisa, con humor):

```
│  ANDERCA                                                                                     │
│  «…Pero que sea igual para todas.»                                                           │
│                                                                                              │
│  1 ✋ «Mientras tanto, os podemos dejar algo de grano hasta la siega.»   (promete: deja deuda)│
│  2 ✊ «Cada casa llega con lo suyo. La ración es para que nadie se quede atrás.»             │
│  3 ◐ «Eso lo dirán las casas cuando se junten.»                                              │
│  4 ☺ «Con lo que come Medama, a vosotros os tocaría ración doble.»                           │
```

- **Las opciones cambian la respuesta, no la arreglan:** con la 1, Anderca agradece y la casa de Burnus queda comprometida (si no cumple, reproche más adelante); con la 2, según su carácter, se ofende o lo respeta; la 3 no compromete y no gana nada; la 4 puede acercar o sentar mal, según el ánimo y la relación.
- **Lo que no puede decir no sale:** Comea no puede prometer grano de una casa que no encabeza sin que cuente como promesa suya (P71: la posición limita).
- **Qué necesita el núcleo:** ya previsto en `primera-persona.md` §13 (código de reacción en cada respuesta y el tono en p3 de la orden «Hablar»). Lo nuevo: el tema **Ofrecer** como tema propio (antes iba en «Pedir u ofrecer» de la rueda).

**En `galsim_texto`:** `hablar anderca apoyo` y la respuesta en dos líneas, como hoy; con tonos, `responder <n>`.

### 20.7 Que sea completo e intuitivo: lo frecuente, en cuántos pasos (P351)

**Lo que un jugador quiere hacer a menudo, en el gestor:**

| Quiere… | Cómo | Pasos | Cambio |
|---|---|---|---|
| Saber si hay comida | Mirar la barra | 0 | — |
| Saber qué pasa y por qué | Clic en un aviso (la cámara va allí y abre la causa) | 1 | — |
| Ver una casa | Clic en ella | 1 | — |
| Parar o acelerar | Espacio, 1–4 | 1 | — |
| Ver por dentro | Z (con la casa seleccionada, solo esa) | 1–2 | **Nuevo** |
| Bajar a una persona | Doble clic | 1 | — |
| Sondear o proponer en la asamblea | J · elegir · Sondear o Proponer | 3 | — |
| Ver cómo va una obra | Clic en la obra (o O · elegir) | 1–2 | — |
| Sugerir una obra | O · plano · colocar · confirmar | 4 | — |
| Lo que ha pasado en una casa | Su ficha → «Lo que ha pasado» | 2 | **Junta:** la crónica filtrada desde la ficha |
| Ver los objetivos | H | 1 | **Junta:** Historia es una pestaña de Crónica; H va directo |
| Saber qué herramientas faltan | C → Herramientas y almacén | 2 | **Nuevo** |
| Leer qué se sabe de algo | Seleccionar · L | 2 | — |
| Guardar | F5 | 1 | — |

**Lo que un jugador quiere hacer a menudo, llevando a una persona:**

| Quiere… | Cómo | Pasos | Cambio |
|---|---|---|---|
| Hacer lo que toca | F (va sola a por la herramienta) | 1 | **Nuevo:** sin recados (`objetos-e-inventario.md` P336) |
| Hablar con alguien | Mirarlo · E · tema | 2 | — |
| Pedir u ofrecer algo | Mirarlo · E · Pedir u Ofrecer | 2 | **Junta:** fuera de la rueda; son temas del diálogo |
| Coger algo | Acercarse · E (entra donde quepa) | 1 | **Nuevo** |
| Dejar lo de la mano | G | 1 | **Nuevo** |
| Dar algo a alguien | Mirarlo · mantener E · Dar · elegir | 3 | **Nuevo** |
| Ver qué llevo | I | 1 | **Nuevo** |
| Comer | E sobre la comida (o I · comer) | 1 | **Nuevo** |
| Saber dónde estoy | M | 1 | **Nuevo** |
| Ir a un sitio | M · clic · Ir allí (o Q · Ir a… · clic) | 2–3 | **Junta:** «Ir a…» abre el mapa |
| Cuánto grano tiene su casa | Abrir la vasija (E) o I · Lo que sabes | 1–2 | — |
| Cómo se siente | I · Lo que sientes | 2 | **Junta:** la ficha está dentro de «Tú» |
| Dormir | Q · Dormir | 2 | — |
| Ver dentro de su casa | Z (tercera persona) | 1 | **Nuevo** |
| Volver al gestor | Tab | 1 | — |

**Lo que se quita o se junta:**
1. **Crónica e Historia, un solo botón** (Crónica, con la pestaña Historia; H sigue llevando directo). El gestor pasa de 8 botones a 7.
2. **La rueda de la persona, de 8 sectores a 7:** fuera «Pedir u ofrecer» (son temas del diálogo) y «Lo que sabes» (está en «Tú», I); entra **«Lo que llevas»** (I). «Ir a…» abre el mapa.
3. **Ficha e inventario, un solo panel** («Tú», §20.5).
4. **Una sola regla de tiempo** para todo lo que se abre en el modo persona (rueda, mapa, «Tú», diálogo): frena a la cuarta parte; nada lo para salvo la pausa.

**La rueda queda así:**

```
                          Seguir con la tarea (F)
               Ir a… (mapa)                       Hablar con…
        Dormir o descansar        ( Q )            Hacer otra cosa
               Lo que llevas (I)                  Subir al organizador (Tab)
```

**Lo que sigue sin estar, a propósito:** botones de «mandar» en el gestor (0018 §10); minimapa y barras en la persona (P53).

### 20.8 Atajos nuevos (P352)

Añadidos a §12: **M** en la persona (su mapa), **Z** en los dos modos (capas), **G** en la persona (dejar lo de la mano) e **I** como «Tú» (inventario y ficha). Ninguna choca: en el gestor Z, G e I estaban libres; en la persona, M, Z y G. Riesgo: Z está junto a la A de andar; si en la maqueta se pulsa sin querer, pasa a la tecla N.

### 20.9 Lo que necesita Xoán para la maqueta v3

**Pantallas nuevas o rehechas, por prioridad:**
1. **S8 Gestor** con los iconos de §20.2, la barra de cuero y los 7 botones; **la misma pantalla con Z en el estado 2 y 3** (todas las casas cortadas) y con **una cabaña seleccionada cortada** (el corte que pide 0042 §8).
2. **S9 Persona** con la rueda nueva (7 sectores con iconos) y **el diálogo** de §20.6 (las dos primeras capturas; la de tonos, como «más adelante»).
3. **«Tú» (I)** con **las dos formas** del inventario (cuadrícula y lista), con el contenido de `objetos-e-inventario.md` §8.4 (Comea con el cesto de brezo).
4. **El mapa de la persona** (§20.3), con Comea entre su casa y el castro viejo.
5. **S1 Inicio** y **S10 Pausa** con el marco grande, en **dos versiones de decoración** (pregunta 15: castreña y entrelazada), con los mismos materiales debajo.

**Lo que tiene que comunicar:**
- cálido y hecho a mano, nunca un menú frío, **sin perder legibilidad** (reglas de §20.1);
- cada icono se entiende sin leer su palabra (prueba: enseñar los iconos sueltos y adivinar);
- el mapa enseña lo que ella conoce, no el mundo;
- las capas dejan ver dentro sin quitar el castro de su sitio;
- el códice se distingue del castro (cuaderno de campo frente a lana y madera).

**Cómo se comprueba:** la tabla de §20.7 contada en la maqueta (ningún paso de más) y la primera vez del director: ¿encuentra el inventario, el mapa y las capas sin preguntar?

### 20.10 Provisionales de detalle (P345–P352)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P345 | Un icono por opción: símbolo universal si existe (pausa, velocidades), si no, un objeto o lugar del 300 a. C.: cabaña con humo (Castro), cuerno (Asamblea), estacas con cuerda (Obras), hogar (Crónica), cerro y río (Mapa), huella descalza (Llevar), paleta de arqueólogo (Códice); en la persona, los de §20.2 | Iconos abstractos; todo con objetos de época | Gestor y persona |
| P346 | Estilo en dos capas: materiales (lana en bastidor de roble, madera tallada, hueso, cuero cosido, cordel, piel curtida para el mapa) y decoración según la pregunta 15; el códice en cuaderno de campo; nada de adorno detrás del texto, contraste 4,5 a 1, sin letras unciales «celtas» | Un solo estilo para todo; sin distinguir el códice | Todas las pantallas |
| P347 | Mapa de la persona con M (o «Ir a…»), a pantalla casi completa sobre piel, frena el tiempo a ¼; solo lo que ella conoce (entero, pisado o de oídas), sin personas ni cifras; nombres en su voz; «Ir allí» con un clic; sin minimapa | Minimapa fijo; mapa del mundo entero; tablilla tallada | Modo persona |
| P348 | Vista por capas con Z: entera, sin techos, sin paredes (a la rodilla); en el gestor, todo o lo seleccionado; en la persona, solo en tercera persona, solo su sitio, su casa o su obra (≤ 20 m) y solo sin techos | Capas libres también en la persona; solo en el gestor | Gestor y persona |
| P349 | «Tú» (I): inventario y ficha en un panel con cuatro pestañas (lo que llevas, sientes, sabes, hoy), abierto en el inventario; frena a ¼ | Inventario y ficha en teclas distintas | Modo persona |
| P350 | Diálogo en una banda de lana abajo, gesto en palabras, temas como fichas, línea final de lo que queda; frena a ¼; «Ofrecer» como tema propio; tonos con icono cuando lleguen (P71) | Ventana central que para el tiempo | Conversación |
| P351 | Juntar: Historia dentro de Crónica (7 botones), rueda de 7 sectores (fuera «Pedir u ofrecer» y «Lo que sabes», dentro «Lo que llevas»), «Ir a…» abre el mapa, una sola regla de tiempo en la persona | Mantener los 8 botones y la rueda de P194 | Gestor y persona |
| P352 | Atajos nuevos: M (mapa de la persona), Z (capas), G (dejar), I («Tú») | Otras letras (N si Z se pulsa sin querer) | Controles |

## 21. Maqueta v4: más visual (0044 §1, §2, §5; Roi, 16-12)

**Objetivo:** que dé gusto mirar el menú sin cambiar nada de lo que hace. Misma información, mismos botones, mismas teclas (P186–P199, P330–P352); cambia **cómo se ve y cómo responde**. Referencia de acabado: *Anno 1800* y *Total War*. Se toman **principios**, nunca maquetación, iconos ni dibujos. Los principios de §21.1 son oficio de diseño de interfaz (propuesta de Roi, sin búsqueda en la web); los materiales siguen siendo los de P346 y los motivos, los castreños de 0044 §2.

### 21.1 Qué hace que esas interfaces den gusto: 8 principios para Lethes

1. **Una cosa manda en cada pantalla.** Se lee en un segundo qué es lo importante: un elemento grande (la cifra, el retrato o la imagen), dos o tres medianos y el resto pequeño. Prueba: tapar el texto pequeño y seguir entendiendo la pantalla.
2. **Imagen antes que texto.** Cada casa, persona, obra, suceso y tema del códice lleva su imagen; la palabra la acompaña, no la sustituye. Las imágenes son **renders del mismo mundo** (Blender ahora, Unreal después), con un retoque pintado común para que todas parezcan de la misma mano.
3. **Caras.** La gente es el pilar del juego: donde sale una persona sale su retrato (busto, luz cálida lateral, fondo de su casa desenfocado). Una casa se ve como **la cara de quien la encabeza y las caras pequeñas de los suyos**.
4. **Material con relieve.** La lana, la madera y el cuero tienen grosor: borde biselado, sombra debajo del panel, costura o clavo visible. Lo que se pulsa parece que **sobresale**; lo pulsado, que **se hunde**. Nada plano salvo el texto.
5. **Responde siempre, rápido.** Al pasar: el botón se levanta un poco y le da la luz (en ≤ 0,1 s); al pulsar: se hunde y suena (§13; al pasar no suena nada, P251). Paneles que se abren deslizándose y desplegándose en 0,2–0,25 s; nunca más de 0,3 s, para no frenar a quien juega rápido.
6. **Cifras grandes donde importan, en la forma que permite el juego.** Lo que decide (comida, gente, días hasta la asamblea) va en **número grande con su icono**; pero la información sigue siendo imperfecta: se enseña «4–6 semanas», no «37 días» (P190). La cifra grande es el rango.
7. **Recompensa visible.** Lo que acaba bien se celebra un instante: obra acabada, nacimiento, cosecha recogida, norma aprobada. Ficha con imagen que entra, un golpe de luz y su sonido; sin confeti ni cifras volando: sobrio, como el tono del juego.
8. **Decoración en los bordes, nunca detrás del texto.** Los sogueados, trenzados, rosetas y trisqueles van en marcos, esquinas, separadores y botones grandes (P346). Contraste ≥ 4,5:1 siempre. Lo frecuente (barra, botones de abajo) lleva **menos** adorno que lo solemne (inicio, pausa, asamblea).

### 21.2 Pantalla por pantalla

| Pantalla | Qué cambia en la v4 |
|---|---|
| **S1 Inicio** | Fondo a toda pantalla: render del castro al amanecer con humo, con un movimiento lento de cámara (o paneo en la maqueta). Marco castreño grande (sogueado y rosetas). Botones como tablillas de madera con relieve. El nombre del juego, grabado. |
| **S8 Gestor · barra de arriba** | Pasa de texto a **iconos con cifras grandes**: estación (icono que cambia) y año, tiempo (icono del cielo), gente, comida (rango en semanas, con color: verde, ámbar, rojo), ánimo del castro (cara), días a la asamblea (cuerno). Texto largo solo al pasar el ratón. Máximo 6 indicadores. |
| **S8 · ficha de casa** | Retrato de quien la encabeza y fila de caras pequeñas (niños más pequeños), cabaña en miniatura según su estado (sin techo, a medio, acabada), comida y ánimo con icono. |
| **S8 · Obras** | Cada obra con **miniatura renderizada** de su estado (estacas, muro a medio, acabada) y barra de avance hecha de piedras que se llenan. |
| **S8 · avisos** | **Fichas de suceso con viñeta**: una imagen por tipo (nacimiento, muerte, pelea, obra acabada, hambre, visita), no por suceso. Entran desde el lado; las importantes, más grandes. |
| **S9 Persona** | Retrato pequeño en la esquina con su ánimo (la cara cambia: tranquila, cansada, triste, enfadada) y sus dos necesidades más urgentes como iconos. Nada más en pantalla. |
| **Rueda (Q)** | Sectores de madera tallada con relieve; el que está bajo el ratón se levanta y se ilumina; en el centro, el icono grande y la frase de lo que hará. |
| **Diálogo** | Retrato de quien te habla a la izquierda, con su gesto (el mismo de P350, ahora también en la cara). Los temas, como fichas con relieve. |
| **«Tú» (I)** | La figura de la persona (§21.4). |
| **Mapa de la persona (M)** | Piel curtida con dibujos a tinta de los sitios (cabaña, castro viejo, río, monte) en lugar de puntos; lo de oídas, desvaído. Ella, como una figurita. |
| **Capas (Z)** | Sin cambio de fondo (ya es el corte). Rótulos de lo que se ve dentro con flecha y miniatura (lecho, hogar, telar). |
| **S10 Pausa** | Marco castreño grande sobre el mundo desenfocado y oscurecido; botones tablilla. |
| **S20 Tutorial** | Cada paso con **una ilustración** (render pintado) de lo que pide, y el gesto (tecla o ratón) dibujado. Una frase por paso. |
| **Crónica (R)** | Un libro de fichas con viñeta por suceso (las de los avisos), agrupadas por estación; la estación, como cabecera ilustrada. |
| **Asamblea (J)** | Escena: render del sitio de reunión con la gente sentada. Cada casa, su retrato; la propuesta, en una tablilla grande en el centro; los votos, piedras que caen a un lado u otro. |
| **Códice (L)** | Cuaderno de campo con fotos o dibujos de yacimiento y piezas; la etiqueta de certeza (consenso, debatido, reconstrucción) como sello grande de color. |

### 21.3 Los 5 cambios que más gustan por menos trabajo (orden para Xoán)

1. **Retratos** de las personas de la maqueta (Burnus, Comea, Boutius, Anderca y 4–6 más): un solo montaje de luz en Blender, render de busto. Salen en ficha de casa, persona, diálogo, asamblea y «Tú». Un trabajo, cinco pantallas.
2. **Barra de arriba con iconos y cifras grandes** (§21.2). Es lo que más se mira; los iconos ya existen casi todos (P345).
3. **Relieve y respuesta en botones y paneles:** bisel, sombra, estado al pasar y al pulsar, y apertura de 0,2 s. Es CSS en la maqueta y cambia la sensación de **todas** las pantallas.
4. **Fichas de suceso con viñeta** (6 imágenes por tipo) en avisos y crónica, con su entrada animada.
5. **Miniaturas de las obras** (3 estados por obra) y de la cabaña en la ficha de casa: reutilizan los renders del año 1.

Lo demás de §21.2 (inicio con cámara, asamblea en escena, mapa dibujado, tutorial ilustrado), después y si da tiempo.

### 21.4 «Tú» con la figura (0044 §5)

- **Disposición:** la figura de la persona, de cuerpo entero, a la **izquierda** (unos dos quintos del panel), sobre fondo de su casa desenfocado; a la derecha, la forma A (cuadrícula) o B (lista) de siempre. Las dos se mantienen para la demo.
- **Lo que se ve en la figura:** su ropa (vestido largo o túnica y manto, con su alfiler), el **cinto con lo que cuelga** (zurrón, cuchillo u hoz, odre), lo que lleva en las manos y el **haz atado a la espalda** con su cordel (P360) o el cesto, si lo lleva. Es el mismo modelo del juego (render en la maqueta, personaje en Unreal).
- **Resaltado en los dos sentidos:** al pasar el ratón por una casilla o línea, la prenda u objeto **se ilumina en la figura** (contorno cálido) y el resto se apaga un poco; al pasar por la figura, se ilumina el objeto y **su casilla**. Clic en cualquiera de los dos abre la misma ficha del objeto.
- **La figura cambia al coger o dejar algo**, con un cambio breve (0,2 s). Si va **muy cargada**, la figura se **encorva** y la barra de peso, debajo de ella, se pone ámbar o roja: la carga se ve sin leer cifras.
- **Giro:** arrastrando con el ratón se gira la figura (para ver la espalda y el haz); en la maqueta, dos vistas (frente y tres cuartos de espalda).
- **Otras pestañas de «Tú»:** «Lo que sientes» usa el retrato con el gesto del ánimo; «Lo que sabes», iconos de oficio con su nivel en marcas talladas; «Hoy», su franja actual con la miniatura del sitio.
- Revisa **Iria** la ropa, el cinto y los enseres (0044, consecuencias).

### 21.5 Lo que no cambia

Mecánicas, controles, atajos, reglas de tiempo (frenar a ¼), número de botones (7), rueda de 7, información imperfecta (rangos, no cifras exactas), sonido al pasar (ninguno) y lo decidido en P186–P199 y P330–P352. Si en la maqueta algo nuevo pide una regla, se apunta y se consulta antes de aplicarlo.

### 21.6 Cómo se comprueba

- **Prueba del segundo:** enseñar cada pantalla un segundo y preguntar qué es lo más importante; acierto en 4 de 5 personas (hoy, en el director).
- **Iconos y retratos:** reconocer a Comea y a Burnus por la cara en tres pantallas distintas.
- **«Tú»:** encontrar qué lleva a la espalda y cuánto pesa sin leer la lista.
- **Respuesta:** ningún panel tarda más de 0,3 s en abrirse; todo lo pulsable cambia al pasar.

### 21.7 Riesgos

- **Trabajo de arte:** retratos y viñetas multiplican imágenes; por eso son por tipo, no por suceso, y salen de un montaje común de Blender.
- **Ruido:** «más visual» puede acabar en recargado. Regla 1 y 8: una cosa manda, el adorno al borde, menos adorno en lo frecuente.
- **Cifras grandes que engañan:** si el número grande parece exacto, rompe la información imperfecta. Siempre rango o palabra.
- **Retratos y realismo:** caras y ropa coherentes con el 300 a. C. (sin tatuajes ni peinados inventados sin base): revisión de Iria.

### 21.8 Provisionales de detalle (P361–P366)

| N.º | Decisión provisional (★) | Otras opciones | Dónde se nota |
|---|---|---|---|
| P361 | Retratos de busto renderizados del mismo modelo; la casa se ve como la cara de quien la encabeza y las de los suyos en pequeño; el gesto refleja el ánimo | Iconos genéricos de persona | Gestor, persona, diálogo, asamblea |
| P362 | Barra de arriba con iconos y cifras grandes (máx. 6), la comida en rango de semanas con color; el texto largo al pasar el ratón | Barra de texto (P190) | Gestor |
| P363 | Fichas de suceso con una viñeta por tipo, que entran animadas; las buenas se celebran un instante (luz y sonido), sin confeti | Avisos solo de texto | Gestor y crónica |
| P364 | Respuesta: al pasar, el botón se levanta y se ilumina (≤ 0,1 s, sin sonido); al pulsar, se hunde y suena; paneles en 0,2–0,25 s (nunca > 0,3); opción de «reducir movimiento» | Sin animaciones | Todas las pantallas |
| P365 | «Tú»: figura a la izquierda, resaltado en los dos sentidos figura ↔ casilla, se encorva si va muy cargada, giro arrastrando | Figura sin resaltado; solo lista | Modo persona |
| P366 | Miniaturas renderizadas de las obras y de la cabaña según su estado; avance como piedras que se llenan | Barra de avance simple | Gestor |

## 22. Dirección visual (0051, decidida por el director)

- **Para jugar (gestor, avisos, barra y paneles de obra): cine limpio.** El paisaje ocupa la pantalla; cifras grandes sin cajas, avisos como subtítulos con retrato y paneles translúcidos que solo aparecen al señalar.
- **Para «Tú», el códice y la crónica: cuaderno pintado.** Lámina de acuarela sobre papel, notas a tinta y, en «Tú», doble página con la persona y lo que lleva.
- **La costura:** la misma paleta de tierra, los marcos castreños (15a) en los dos estilos y una transición al abrir a una persona o el códice (el paisaje se funde en papel).
- La interfaz diegética (objetos del mundo como menús) queda fuera como estilo general.

## 23. Los menús con el estilo del mapa (0072; Xoán, 18-12)

Lo que el director pidió: el encuadre del mapa ilustrado (papel, tinta, marco de sogueado y rosetas, nubes de lo desconocido) también en los menús, con «ambiente celta». Hecho en la maqueta (capa CSS «v11m», clase `m11`; `&v10=1` enseña la versión anterior para comparar) en tres pantallas: **inicio** (S1), **pausa** (S10a y S10b) y **nueva partida · ajustes** (S4). Las demás pantallas siguen como estaban hasta que el director vea estas.

- **Cómo se hace:** cada pantalla es una hoja de papel con el marco del mapa; los renders van como **láminas que salen de las nubes de tinta** del mapa (las mismas de `mapa_ilustrado.ink_clouds`, sacadas como capa transparente por `tools/render/menus_mapa.py`). Texto en tinta parda sobre papel; lo marcado, en almagre. Los botones de S4 son las cintas del mapa (cartela con raya interior; la principal, entintada), y el capítulo de la pausa va en una cinta como los castros del mapa.
- **Legibilidad:** medida con `contraste.js` en las capturas 01, 04, 18 y 19: ningún texto ni icono por debajo de 4,5:1 (3:1 los grandes). Tamaños: opciones del inicio 29 px, de la pausa 25 px; textos de ayuda 13–15 px.
- **Capturas:** antes `docs/capturas/maqueta-menus/0072-antes-{01-inicio,04-ajustes,18-pausa-gestor,19-pausa-persona}.jpg`; después, los mismos números sin prefijo (`01-inicio.jpg`, `04-ajustes.jpg`, `18-pausa-gestor.jpg`, `19-pausa-persona.jpg`).

### 23.1 Motivos usados, con su fuente (para la revisión de Iria)

Todos dibujados por nosotros a línea de tinta; ninguno copia una pieza concreta. La fuente es `historia/04-hierro-castreno/decoracion-y-objetos-personales.md` §1.2 (casi todo es de la fase final, como pronto de los ss. II a. C.–I d. C., y del sur; en el año 1 no se ve en Castrolandín: es marco de la interfaz, no objeto del mundo, y el pie del inicio lo dice; la entrada del códice es `../codice/los-adornos-de-la-interfaz.md`).

| Motivo | Dónde va | Referencia | Certeza en la biblia |
|---|---|---|---|
| **Sogueado** (cordón torcido) | marco de las hojas (arriba y abajo), raya bajo los títulos, divisor vertical de la pausa, barra del torques | jambas y dinteles del sur (Peña Santos 1992: 384) | motivo [CONSENSO], fecha [DEBATIDO] |
| **Dintel** con sogueado y una roseta en cada extremo | bloque del título LETHES | ídem: «jambas y dinteles decorados con sogueados» | composición nuestra [RECONSTRUCCIÓN] |
| **Roseta sexifolia** (seis pétalos a compás, doble anillo) | esquinas del marco y extremos del dintel | «rosáceas» de la piedra del sur (Peña Santos 1992: 384) | rosácea [CONSENSO]; la forma concreta de seis pétalos no la da la fuente leída (Peña solo dice «rosáceas»): [SIN VERIFICAR], aceptable como dibujo nuestro |
| **Trisquel curvilíneo** (brazos redondeados que acaban en voluta) | marca de la opción elegida (inicio y pausa) | trisqueles de la piedra del sur; pieza de Castromao (Museo de Ourense) | motivo [CONSENSO]; la pieza, [SIN VERIFICAR] |
| **Torques**: varilla torcida con dos terminales | raya bajo el menú de inicio (sobre el pie) | torques castreños (más de 150; `oficios-y-artesania.md` §3.4); orfebrería de la fase final (ss. II–I a. C.) | [CONSENSO]; el terminal está simplificado a un disco, no es la «doble escocia» de una pieza |
| **Granulado** (fila de puntitos) | subrayado de la opción elegida, separadores de las filas de S4 y del bloque de la persona | granulado de la orfebrería (arracadas; `oficios-y-artesania.md` §3.1–3.2) | [CONSENSO] la técnica |
| **Círculos concéntricos con cazoleta y surco** | definido (`#mo-circulos`), aún sin usar | combinación circular de los petroglifos (Campo Lameiro; `../historia/03-bronce.md`) | motivo [CONSENSO]; fecha [DEBATIDO] (Calcolítico–Bronce en lo comprobado); de otra época: no usarlo en menús del Hierro, sí para partidas que empiecen antes (§1.6) |
| **Espiral** de las nubes | volutas de las nubes de tinta (las mismas del mapa) | **Ninguna castreña.** La cita a Peña Santos era errónea: su lista (p. 384) no nombra espirales; la biblia (§1.2) solo las da en la orfebrería y [SIN VERIFICAR] | **Convención de dibujo del mapa** (nubes «de lo desconocido»), no motivo castreño. Se quedan como están; no se presentan como castreñas ni entran en el códice como tales (Iria, 18-12) |

**Veredicto de Iria (18-12-2026): apto con cambios, ya aplicados.** Ningún anacronismo en los dibujos: sin nudos insulares, sin esvásticas ni tetrasqueles, trisquel curvilíneo de brazos redondeados (§1.5). Corregido: (1) el pie del inicio decía «casi todos posteriores al año 1», que el jugador lee como «después del 1 d. C.», y es falso: la piedra decorada y el oro son, como pronto, de los ss. II–I a. C., con debate hasta el I d. C.; ahora dice «casi todos de los siglos II a. C. al I d. C. y del sur»; (2) la espiral no tenía la fuente que se le atribuía: queda como convención de las nubes, no como motivo; (3) roseta, torques y círculos, con su certeza y fecha. Escrita la entrada del códice. Pendiente de Xoán: rehacer la captura 01 con el pie nuevo. La pieza de Castromao [SIN VERIFICAR] no se nombra al jugador hasta leer la ficha del museo (`tareas-pc.md` §4).

**No usados, a propósito:** esvásticas curvas y tetrasqueles (aunque son castreños, la biblia §1.5 recomienda no ponerlos en la interfaz y explicarlos en el códice), las SS de las estampillas (motivos concretos [SIN VERIFICAR]), la *pedra formosa* (por ahora no hay sitio donde su forma ayude) y cualquier nudo entrelazado insular (0072, nota de rigor).

### 23.2 Segunda ronda (0072 §6–§8; Xoán, 18-12)

**El nombre de cada castro, centrado justo debajo de su dibujo (§6).** Sin línea de puntos ni alfiler: la cinta y su línea pequeña van pegadas al pie del recinto (o del foso, o de las casas) de su castro, en todas las vistas (comarca, caza, explorar, cerca, vecinos, señales y Noroeste). Así ningún nombre queda entre dos castros: Meira está bajo Meira, el castro viejo bajo su foso y Castrolandín bajo sus cabañas. Las cintas tienen la misma altura, letra y raya; el ancho es el de cada nombre (con un ancho común, «Castroloureiro» hacía chocar las de abajo). Dos casos de borde, siempre pegados a su dibujo: **Xinzo**, dibujado al pie de la hoja, lleva el nombre justo **encima** (debajo no cabe; en el juego el mapa se desplazará y no pasará); **Castroloureiro y Castrovite**, fuera de la hoja, cuelgan de la flecha del borde. Para dejar sitio se movieron otros rótulos, nunca el del castro: el pie del mapa pasa abajo a la derecha, bajo la leyenda; «la peña de los círculos», a la izquierda de su peña; «la piedra larga del sur», al pie de la hoja; la zona «campo» de la comarca, al nordeste de Castrolandín (donde está en la vista cercana, «La ladera de arriba»); en el Noroeste, *Cileni* sube al noroeste de la comarca (hacia Caldas, *Aquis Celenis*, donde lo pone Plinio) y *Laeros* baja por su río. Solapes medidos con Playwright en 15 estados: ninguno.

**Capas (§7).** Botón «Capas» en la barra del mapa, con el estilo de los otros; abre «Qué se ve en el mapa», con casillas: nombres de los castros (y vecinos o pueblos), señales de los antiguos, lo que se cuenta («dicen que…»), rastros recientes, zonas marcadas, caminos y sendas, ríos y nombres del agua, y leyenda; y dos atajos, «Todo» y «Solo el terreno». Lo que no hay en esa vista sale en cursiva con la casilla punteada. Se recuerda al cambiar de vista (comarca, cerca, vecinos, Noroeste) y al volver a entrar. Lo dibujado en la lámina (caminos, ríos y señales) también se quita (parches de `tools/render/mapa_capas.py`); en el Noroeste de la maqueta los ríos se quedan y solo se quitan sus nombres. **La niebla no se quita**, y la lista lo dice: es lo que tu gente aún no sabe; quitarla enseñaría lo que tu gente no sabe (provisional: si el director la quiere en la lista, se añade).

**Marcos de las láminas (§8).** Fuera las nubes de los menús (se quedan solo en el mapa, para lo desconocido). Tres propuestas, en inicio, pausa y nueva partida (`&marco=a|b|c`):

| | Marco | Motivos (ya revisados, §23.1) | Lo bueno | Lo malo |
|---|---|---|---|---|
| **a** (por defecto) | **Dintel tallado:** banda de granito punteado con un sogueado y una roseta sexifolia en cada esquina; la imagen, hundida | sogueado, roseta | el mismo lenguaje que el marco del mapa y el dintel de LETHES: todo el menú habla igual; el más «castreño» | el más pesado de los tres |
| b | **Lámina pegada:** margen de papel, doble filete de tinta con una fila de granulado y una sombra leve | granulado | el más limpio, de atlas | el menos «celta» |
| c | **Torques:** la imagen en un óvalo de varilla torcida, abierto al pie con sus dos terminales y el nombre del sitio entre ellos | torques, sogueado | el más original; une la portada con el oro castreño | recorta las esquinas de la imagen; en la pausa, apaisada, el óvalo se vuelve una superelipse |

En el inicio, la lámina lleva su cinta («Alto do Castro»), como los castros del mapa; el pie dice ahora «En la lámina…». Capturas: `docs/capturas/maqueta-menus/104-marco-a-dintel.jpg`, `105-marco-b-lamina.jpg` y `106-marco-c-torques.jpg`; con el marco a, `01-inicio.jpg`, `04-ajustes.jpg`, `18-pausa-gestor.jpg` y `19-pausa-persona.jpg`. Capas: `107-capas-lista.jpg`, `108-capas-quitadas-vecinos.jpg` y `109-capas-solo-terreno.jpg`; mapa rehecho: 49–51, 55, 57, 58, 63, 64 y 97–102. Contraste medido: nada por debajo de 4,5:1.

**Para Iria:** ningún motivo nuevo. Dos usos nuevos de motivos ya revisados: el **torques como aro** alrededor de una lámina (marco c; terminal simplificado a un disco, como en la raya del inicio) y el **sogueado con rosetas como marco de lámina** (marco a; la composición, nuestra [RECONSTRUCCIÓN], como el dintel del título). La banda de granito punteado es dibujo, no motivo.

### 23.3 Tercera ronda: sin marco (0072; Xoán, 18-12)

El director: «no me convencen los marcos» (le gustan la idea de un remate alrededor de la lámina, el estilo del mapa y la portada nueva; su referencia es Manor Lords). Tres caminos sin marco para la lámina de la portada (`&portada=1|2|3`; `&marco=a|b|c` sigue enseñando los de la ronda anterior para comparar):

| | Camino | Lo bueno | Lo malo |
|---|---|---|---|
| **1** (por defecto) | **A sangre:** el castro a pantalla completa y el menú en una hoja de papel del mapa, con su sogueado arriba y abajo y un doble filete, apoyada a la izquierda con una sombra leve (como el menú de Manor Lords) | la imagen se ve entera y grande, que es lo que vende el realismo; el papel sigue diciendo «mapa»; en Unreal es lo más barato (la escena viva detrás, o el render) | el cielo vacío pesa: la lámina del castro viejo pide un encuadre nuevo para pantalla completa (más tierra, el castro un poco más a la derecha) |
| 2 | **Fundida en el papel:** la lámina se pierde en la hoja con una aguada irregular (borde desplazado y granulado, línea de marea donde se seca el pigmento y una primera aguada más pálida que se sale) | la más «cuaderno»; no hay borde recto en ningún sitio | a pantalla pequeña recuerda a una foto con el borde roto; en el juego pide un sombreado de interfaz propio |
| 3 | **De tinta a color:** la misma imagen, dibujada a tinta (contornos y sombras en sepia) en los bordes y a color en el centro | la más original; une el render con el mapa ilustrado | el paso de tinta a color aún se ve como una mancha; la tinta sale de un filtro, no de un dibujo, y en el follaje es ruido |

Mi recomendación es la **1**, y es la que queda por defecto. En la variante por defecto, la pausa y los ajustes siguen el mismo camino: en la pausa, el juego parado se ve nítido detrás (sin desenfocar) y la hoja, con el capítulo en su cinta y los objetivos en una columna, deja libre el tercio derecho; en los ajustes, el castro año 1 de fondo, la hoja de los ajustes a la derecha y el lugar en una cartela de papel abajo a la izquierda. Las variantes 2 y 3 solo cambian la portada. Capturas (2×): `docs/capturas/maqueta-menus/110-portada-1-a-sangre.jpg`, `111-portada-2-aguada.jpg`, `112-portada-3-tinta-a-color.jpg`, `113-pausa-por-defecto.jpg` y `114-ajustes-por-defecto.jpg` (y rehechas con el camino 1: 01, 04, 18, 19 y 23). Contraste medido: nada por debajo de 4,5:1. Ningún motivo nuevo (sogueado y doble filete, ya revisados en §23.1).

**Elegido (0072 §10, 18-12):** el camino 1, la lámina a sangre, sin la cinta «Alto do Castro» en la portada. Los caminos 2 y 3 se quedan en la maqueta (`&portada=2|3`) solo para comparar.
