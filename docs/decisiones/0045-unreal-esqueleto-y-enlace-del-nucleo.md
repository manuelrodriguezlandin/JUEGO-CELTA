# 0045 · Esqueleto del proyecto de Unreal y enlace del núcleo

- **Tipo:** técnica
- **Fecha:** 2026-12-16
- **Estado:** aceptada (rama `claude/unreal-esqueleto`; la compilación en Unreal se comprueba el 19–20 de diciembre en el PC, 0044 §4)
- **Relacionadas:** 0001 (núcleo y motor), 0026 (agenda), 0041 (fluidez, el núcleo en su propio hilo), 0043 (construcción), 0044 §4 (Unreal el fin de semana)

## Contexto

En la nube no hay Unreal. Para que la sesión del sábado sea «compilar, corregir y mirar», hay que dejar escrito el proyecto, el enlace con el núcleo, una capa fina y una primera escena, y probar en la nube todo lo que no necesite el motor.

## Decisión

1. **Proyecto `game/`:** `Lethes.uproject` (`EngineAssociation` 5.8), módulo de juego `Lethes`, `Lethes.Target.cs` y `LethesEditor.Target.cs` con `BuildSettingsVersion.Latest` y `EngineIncludeOrderVersion.Latest` (así valen para la versión que instale el lanzador), `Config/DefaultEngine.ini` con el modo de juego por defecto. El formato de los descriptores (`FileVersion` 3, `Modules` con `Name`, `Type` y `LoadingPhase`) y las propiedades de `TargetRules` y `ModuleRules` se han cotejado con dev.epicgames.com el 16-12-2026.
2. **Plugin `GalSim`** (`game/Plugins/GalSim/`) con dos módulos:
   - **`GalSimCore`**, externo (`ModuleType.External`): añade `sim/include` y enlaza `galsim_core.lib`. No compila nada.
   - **`GalSimRuntime`**: la capa fina. Es el único que incluye la interfaz C, en privado. El módulo de juego depende de él, nunca de `GalSimCore`. No se llama `GalSim` para que su macro `GALSIM_API` no choque algún día con una macro de exportación de `c_api.h`.
3. **Enlace: biblioteca estática (elegida) frente a DLL.**
   - **Biblioteca estática (elegida).** CMake construye `galsim_core.lib` con el preset nuevo **`unreal`**: Release, x64, CRT dinámico `/MD` (el de Unreal), con el Visual Studio más nuevo instalado. Si no la encuentra, `GalSimCore` busca la del preset `windows`.
     - *Pros:* un solo binario, nada que copiar junto al ejecutable, sin macros de exportación y sin cambiar `c_api.h`. Es lo que ya decía 0001.
     - *Contras:* hay que construirla con el **mismo** Visual Studio, o uno más antiguo, que el que usa Unreal, y en Release. Si no, el enlazador da LNK2038 o símbolos `__std_…` sin resolver. Cada cambio del núcleo pide reconstruirla antes de compilar el juego.
   - **DLL con la misma interfaz C (alternativa, sin implementar).** Haría falta:
     - una macro `GALSIM_EXPORT` en las declaraciones de `c_api.h`, vacía por defecto para no romper a nadie;
     - una opción de CMake `GALSIM_SHARED` que compile el núcleo como `SHARED`;
     - en `GalSimCore.Build.cs`, `PublicDelayLoadDLLs` y `RuntimeDependencies` hacia `$(TargetOutputDir)`.
     - *Pros:* aísla el CRT y el STL del núcleo, y permite cambiar el núcleo sin volver a enlazar el juego.
     - *Contras:* hay que copiar y cargar la DLL, añadir macros de exportación y tocar la interfaz pública.
     - Se usará solo si la estática da problemas de toolchain que no se arreglen construyendo con el mismo Visual Studio.
4. **Datos:**
   - `GalSimCore.Build.cs` añade cada `data/*.json` a `RuntimeDependencies` con destino `$(TargetOutputDir)/GalSimData/`. La forma de dos argumentos copia al compilar y empaqueta con el juego; **queda por comprobar el sábado**.
   - El subsistema busca los datos, por orden, en `-GalSimData=<carpeta>`, en `Binaries/Win64/GalSimData` y en `../data` desde el proyecto (el repositorio). En el editor basta con lo último.
   - La ruta va al núcleo en UTF-8 y el núcleo la abre con `ifstream`: en Windows, una ruta con tildes falla. Por eso, `C:\Lethes`.
5. **Capa fina: `UGalSimSubsystem`** (`UGameInstanceSubsystem` + `FTickableGameObject`):
   - **Un hilo propio (`FGalSimWorker`, `FRunnable`)** es el único que toca el `galsim_world`. Crea la fundación (unos 30 años de historia, del orden de un segundo), avanza **días enteros** cuando se le piden y, tras cada día, publica una foto inmutable (`FGalSimSnapshot`, con `TSharedPtr` seguro entre hilos). Así lo pide 0041: el núcleo nunca entra en el fotograma.
   - **Reloj:** el subsistema, en el hilo del juego, suma `DeltaTime × Speed`. Cada `SecondsPerDay` pide un día más, con un máximo de `MaxDaysAhead` días por delante. Si el núcleo se retrasa, el reloj espera. Dentro del día, el reloj es de la capa (`GetDayFraction`, `GetCurrentSlot`), como dice `c_api.h`.
   - **A Blueprint, lo mínimo:**
     - `GetDate`;
     - `GetPeople`: nombre, sexo, edad, casa, dónde duerme y, por franja, actividad, lugar y obra;
     - `GetWorks`: posición, diámetro, puerta, avance, avance hasta habitable, cubierta, postes y estado;
     - `GetCurrentSlot`, `SetSpeed` por propiedad, `StartFounding`, `OnDayAdvanced` y el coste del día en el núcleo y en la lectura.
   - En C++, `GetSnapshot()` sin copias.
6. **`galsim/c_frontend.h`:**
   - Cabecera C11 que también es C++ válido, solo con funciones `static inline` sobre `c_api.h`: `galsim_fe_start`, `galsim_fe_read_person` y `galsim_fe_slot_at`, más las constantes de la fundación.
   - La usan **la capa de Unreal y la prueba `c_frontend_sequence` de ctest**, para que las llamadas sean **exactamente las mismas**.
   - No forma parte de la frontera estable.
7. **Interfaz C, ampliada sin romper nada** (`GALSIM_API_VERSION` sigue en 1: solo se añade):
   - `galsim_work` (72 bytes) con `galsim_world_work_count`, `galsim_world_work` y `galsim_world_work_label`;
   - `galsim_world_person_housing` (dónde duerme y en qué obra);
   - `galsim_world_household` (la casa provisional de la agenda; 0 justo después de cargar hasta el día siguiente);
   - `galsim_world_person_work_today` (la obra de cada franja; recorre las tareas del día, así que su coste crece con la gente que trabaja en obra);
   - las constantes `GALSIM_WORK_*`, `GALSIM_CONDITION_*` y `GALSIM_HOUSING_*`, ligadas con `static_assert` a `build_code`.
8. **Primera escena sin arte:**
   - `AGalSimTestActor` pinta a cada persona como un cilindro, porque las formas básicas del motor no traen cápsula. La estatura va según la edad, con un tope de 155/163 cm (la biblia), y hay tres colores: en casa, en obra y fuera.
   - Las personas se colocan en posiciones de prueba según su franja: junto a su obra si construyen; en la vivienda donde duerme su casa si están en casa (o en un punto aparte si duermen en Alto do Castro); y en un anillo de lugares de la agenda si están fuera. Se desplazan a velocidad constante.
   - Cada obra es una caja en su solar real (`data/construccion.json`, de decímetros a centímetros), que crece con su avance; las viviendas, en otro color.
   - `ALethesGameMode` crea el actor si el nivel no lo tiene y coloca la cámara: basta con *New Level → Basic* y *Play*.
9. **Pruebas en la nube:**
   - **`c_frontend_sequence` (C11):** la misma secuencia que el hilo de Unreal. Funda, avanza un año día a día leyendo a todos y todas las obras, y comprueba los invariantes: todos con casa y agenda, etiquetas, obras del castro del jugador, avance que no baja, y al menos una vivienda y gente bajo su techo. Después guarda, carga en otro mundo y sigue 30 días idéntico.
   - **`test_c_api.cpp`:** compara campo a campo las funciones nuevas con `ConstructionSystem` y `AgendaSystem` de un mundo gemelo, y compila `c_frontend.h` como C++ con los avisos del núcleo.
   - **`tools/validar_unreal.py`** (en la CI, trabajo «Datos del juego») revisa sin Unreal:
     - JSON y campos de `.uproject` y `.uplugin`;
     - módulos y `Build.cs` con su clase, objetivos y dependencias;
     - que `GalSimCore` apunte a la raíz del repositorio y a los dos presets;
     - `.generated.h` en último lugar y la cabecera propia en primer lugar;
     - que el módulo de juego no incluya la interfaz C;
     - que no haya texto no ASCII en `TEXT()`.
   - **En local**, el C++ de Unreal se ha pasado por `clang++ -fsyntax-only` contra una maqueta mínima de la API (en el scratchpad, no en el repositorio). Caza erratas propias, no errores de la API real.
10. **Coste medido en la nube (release):** un año de la fundación con la lectura completa de cada día cuesta **28 ms** (unos 77 µs por día con 28–35 personas). La foto diaria cabe de sobra; en castros grandes, `galsim_world_person_work_today` es lo primero que habría que indexar.

## Consecuencias

- La CI no compila Unreal: `game/` no entra en el CMake del núcleo. Solo la validan `validar_unreal.py` y la prueba `c_frontend_sequence`.
- Cambiar una firma de `c_frontend.h` obliga a cambiar el hilo de Unreal y la prueba a la vez. Es lo que se busca.
- Lo que solo se sabrá el sábado: que UBT acepte los descriptores con la 5.8 (o la que instale el lanzador), que el enlace de la estática no dé LNK2038 y que se copien los datos. También que `BasicShapeMaterial` tenga el parámetro `Color` y que `FTickableGameObject` siga con la misma firma. Los errores probables y su arreglo están en `docs/tareas-pc.md` §3.

## Ampliación U1a (Antía, 19-12-2026): el tiempo del día y la calidad del portátil

**El tiempo cruza la frontera.** El sonido y el cielo de U1 necesitan el tiempo del núcleo (`sonido.md` §17.4).
- **Interfaz C:** `galsim_world_weather(mundo, día, out)`, con día 0 = hoy y 1 = mañana. Rellena `galsim_weather` (16 bytes, sin relleno): la lluvia de las cuatro franjas (`GALSIM_RAIN_DRY…STORM`; la cuarta es la noche), la helada, el calor, el viento y las rachas de días con y sin lluvia. Lee `NeedsSystem::weather_today`/`weather_tomorrow`, que son una función pura: leerlo no cambia la huella ni el azar. Devuelve 0 en un mundo sin los sistemas del castro.
- **`GALSIM_API_VERSION` sigue en 1:** el cambio solo añade. Ninguna estructura ni función de antes cambia de tamaño ni de firma, así que lo ya compilado sigue valiendo.
- **`c_frontend.h`:**
  - `galsim_fe_read_weather` lee hoy y mañana;
  - `galsim_fe_bed_state` es la tabla U1a-2 de los lechos (calma, viento, orballo y lluvia, con y sin viento, y temporal). En C, para que la nube la pruebe.
- **Lo comprueban:**
  - `c_frontend_sequence`: el «mañana» de cada día coincide con el «hoy» del siguiente durante 366 días, leerlo no cambia la huella, salen rachas y lechos coherentes y la tabla da lo esperado caso a caso;
  - `test_c_api.cpp`: compara la estructura campo a campo con `NeedsSystem` de un mundo gemelo durante 400 días;
  - `c_api_smoke`: el tamaño, los desplazamientos y que un mundo cargado da el mismo tiempo.
- **Unreal:**
  - el hilo copia hoy y mañana en `FGalSimSnapshot::Weather` y `WeatherTomorrow` (`FGalSimWeather`, con el lecho de cada franja);
  - `UGalSimSubsystem::GetWeather` lo da a Blueprint;
  - `ULethesAmbienceComponent` (módulo de juego, en el `GalSimTestActor` mientras no haya otro actor) solo lee la foto. Encuentra los `AmbientSound` de `sonido_primera.py` por su sonido (`lecho_*`), porque la etiqueta del actor no existe fuera del editor, y los funde con `AdjustVolume` en curva de potencia constante. Lanza los sueltos con sus esperas;
  - su tabla de ganancias es `BED_GAINS` de `sonido_primera.py`, y `validar_unreal.py` comprueba que coinciden.
- **La franja que se oye es la del reloj del subsistema:** mañana, tarde o velada. El reloj todavía no tiene noche, así que la lluvia de la noche solo cuenta para la nube y el sonido de más adelante. Después de la velada viene la mañana de mañana (`WeatherTomorrow`).

**La calidad para un portátil flojo.** `primera.ps1 -Jugar -Calidad baja|media|alta` (por defecto alta, lo que midió la RX 7600):
- fija la escalabilidad `sg.*` (0, 2 o 3) y el porcentaje de pantalla (50, 67 o 100 % por lado);
- en baja apaga Lumen (GI y reflejos), la niebla volumétrica y las sombras virtuales; en media, la niebla va más gruesa;
- lo hace con `-ExecCmds`, que tiene prioridad de consola: ningún grupo de escalabilidad deshace los `r.*` que van detrás;
- la salida dice la calidad, la tarjeta que eligió Unreal (un portátil puede tener dos) y los cvars con los que acabó;
- el CSV se copia como `Primera_<calidad>_<fecha>.csv`, con la calidad también en sus metadatos.

El objetivo de 0074 (30 FPS) se juzga en la calidad que pueda dar el equipo del director.

**Sin probar en Unreal** (solo contra la maqueta de la nube):
- que `AdjustVolume` a 0 no pare el lecho;
- que el panorama de los sueltos con una atenuación solo de espacialización suene a un lado;
- que `-ExecCmds` aplique los `sg.*` antes de medir;
- que el registro traiga la línea de la tarjeta.

Está en `tareas-pc.md` §3.11.

## Ampliación de la decisión 0081 (Antía, 20-12-2026): bloques 1 y 2 de la interfaz C, en la nube

**Qué cruza la frontera** (`demo-unreal.md` §5.1). Una llamada por bloque y día, con estructuras de tamaño fijo y sin relleno; todas son lecturas puras, sin huella ni azar:
- **Bloque 1, el mundo del día:**
  - `galsim_world_day` (32 bytes): fecha, mes, día del mes, estación y la duración de las tres franjas del mes. La hora la sigue llevando el reloj de Unreal: el núcleo no tiene reloj dentro del día.
  - `galsim_world_castro` (40): leñera y montón en cargas ×10, los días que dura la leñera, la gente que debería ir a por leña y el pasto del monte en tantos por mil.
  - `galsim_world_houses` (56 por casa): las cabezas de cada especie ×100, lo sembrado por cultivo, la bellota, el fuego de esta noche y el sitio donde pastó hoy su rebaño.
  - `galsim_world_mountain` (32 por nodo): trozos y bosques, campos y sendas, con su etapa, la última quema, si sigue negro, la casa que tiene cada campo y lo que falta por rozar.
  - `galsim_world_site_count` y `galsim_world_site_label`: los sitios de `zonas.json`.
- **Bloque 2, las personas:**
  - `galsim_world_person_state` (44): cansancio, hambre, frío y mojada en palabras; salud y si está en cama; la herida y las secuelas; quién cuida a cada niño en cada franja; el sitio donde trabajó por la mañana y por la tarde.
  - `galsim_world_person_skills` y `galsim_world_skill_label`: los oficios.

**Una sola definición con el texto.** Las palabras de las necesidades salen de `NeedsSystem::rest_word` y `NeedsSystem::words` (códigos `needs_code::kWord…`), que usan también `rest_words` y `needs_note` de `galsim_texto`. Así, «cansada» o «aterida» significan lo mismo en las dos versiones. El sitio de cada franja es `ZonesSystem::site_of_slot`: se guarda en el mismo punto en que las zonas cuentan los días de cada sitio para el monte. Es un dato derivado: no se guarda, no entra en la huella y queda vacío tras cargar hasta el día siguiente.

**La partida es la del texto.** `galsim_world_create_game(…, flags, …)` crea la fundación con los sistemas que se piden: `GALSIM_GAME_PRESTIGE`, `NEIGHBOURS`, `CONFLICTS`, `MOUNTAIN`, `LARDER` y `LIFE` (Una vida). `GALSIM_GAME_TEXT` es lo que juega `galsim_texto`. `galsim_fe_start` la usa, así que Unreal ya simula lo mismo que el texto: monte, vecinos, conflictos, mando y despensa. `galsim_world_create_founding` pasa a ser `create_game` sin opciones, igual que antes.

**`GALSIM_API_VERSION` sigue en 1.** El cambio solo añade funciones y estructuras: ninguna de antes cambia de tamaño ni de firma.

**El puente con el `TextGame` (P1034) va en el bloque 3, no ahora.** Motivos:
1. Los bloques 1 y 2 son datos del mundo y no textos. Se leen igual de un `World` suelto que del de dentro del `TextGame`, así que no hace falta el `TextGame` para ellos.
2. El puente cambia quién es dueño del mundo. Hoy `galsim_world` lleva el `World` y sus sistemas por valor; con el puente, el dueño será el `TextGame`. Hacerlo a la vez que los bloques mezclaba dos cambios en una sola entrega que no se puede compilar en Unreal hasta el PC.
3. Lo que se ha escrito ya vale para entonces. Las funciones de los bloques 1 y 2 reciben un `galsim_world*`; en el bloque 3 el mando `galsim_game` dará el suyo (`galsim_game_world`), y estas funciones y sus pruebas siguen igual.

**Lo comprueban:**
- `c_api_smoke`: el tamaño y los desplazamientos de las cinco estructuras, y un mundo sin sistemas que no escribe nada.
- `c_frontend_sequence`: la misma secuencia que `FGalSimWorker` durante un año de la partida del texto (cada persona con su bloque 2, las obras, el tiempo y luego el bloque 1), con ids y castros que no existen, y guardar, cargar y seguir con los bloques idénticos byte a byte. La prueba de antes (otro mundo sin lecturas con la misma huella) también cubre ahora que leer los bloques no cambia nada.

**Unreal:**
- `FGalSimSnapshot` lleva `Castro`, `Houses`, `Mountain`, `SiteLabels` y `SkillLabels`.
- `FGalSimDate` añade el mes, el día y la estación. `FGalSimPerson` añade el bloque 2 (`Tired`, `bHungry`, `Cold`, `Wet`, `Health`, `bInBed`, la herida, `Minders`, `Sites` y `Skills`).
- El subsistema tiene `GetCastro`, `GetHouses`, `GetMountain`, `GetSiteLabels` y `GetSkillLabels`.
- **Sin compilar en Unreal:** solo se ha comprobado contra la maqueta de la nube (clang, `-Wshadow-all`) y con `validar_unreal.py`. Está en `tareas-pc.md` §3.12.

## El terreno del año 1 en `Primera` (Antía, 21-12-2026; decisión 0081)

- **Se hornea en la nube y el editor solo coloca.** `tools/unreal/terreno_horneado.py` evalúa las reglas de `suelo_vegetacion.json` con las mismas funciones que el render de Xoán (`tools/render/suelo_vegetacion.py`, numpy) y escribe en `game/Fuentes/Terreno`:
  - las capas de suelo como pesos, en dos PNG RGBA de 504 × 504 (una celda de 4 m por píxel);
  - `terreno.json`: unas 109 000 plantas por especie, los sitios con su punto de trabajo, los caminos, los solares con un pequeño giro y desvío, y los 997 tramos de lindes de Alto do Castro.
  El PC no necesita numpy. El horneado es determinista y `--comprobar` dice si sigue al día con los datos.
- **El editor:** `terreno_nivel.py` (lo lanza `terreno.ps1`) crea `M_RelieveCapas`. Lee los pesos por la posición en el mundo y les da el color de previa de cada capa, hasta que se elijan los materiales de biblioteca. Pone las plantas en un HISM por especie, con un sustituto marcado `_SUSTITUTO` si falta la malla de Fab. Coloca un `TargetPoint` por sitio y por recodo de camino, las cabañas de vista previa (solo en el editor, ocultas en el juego) y las lindes como cubos estirados.
- **En el juego**, cada persona va al punto de trabajo de su sitio (`FGalSimPerson::Sites`). El trabajador lee `data/lugares_terreno.json` una vez, con el módulo `Json`. Las obras pasan a `Y = -norte`: antes salían en espejo de norte a sur respecto del relieve.
- Sin probar en Unreal: `tareas-pc.md` §3.15.

## Bloque 3: los textos y el puente con el `TextGame` (Antía, 21-12-2026; decisión 0081, P1034)

**Decisión: el hilo de Unreal lleva el `TextGame` entero, detrás de un mando opaco de la interfaz C (`galsim_game`, cabecera `galsim/c_game.h`).** No se saca una capa común nueva: el `TextGame` ya era una biblioteca sin teclado que escribe en un `std::ostream`.
- **Quién es dueño de qué.** `galsim_game` lleva el `TextGame` (y este, el `World` y sus sistemas). `galsim_game_world` da una **vista de solo lectura** del mundo (`const galsim_world*`), así que los bloques 1 y 2, las personas, las obras y el tiempo se siguen leyendo con las mismas funciones de `c_api.h`, sin cambiar ninguna. Para eso, `galsim_world` pasa a `galsim/c_world.hpp` (C++ interno, fuera de la frontera) y lleva el mundo por referencia: propio (`owned`) en `galsim_world_create…` o ajeno en la vista. La vista sigue al «cargar» del texto, porque el `World` no cambia de sitio y sus sistemas se vuelven a apuntar en cada llamada.
- **Unreal no repite ninguna regla ni frase.** El parte, los avisos, las fichas y los paneles salen de las mismas funciones que escriben `galsim_texto`:
  - **El parte.** `report()` escribe en un `std::ostringstream`, marca dónde acaba cada parte (cabecera, población, barra, hoy, asambleas, novedades, víspera de asamblea y parada de un robo) y luego copia el texto tal cual al jugador. Las novedades se guardan además con su día y si se ven o las corta «… y N más». La interfaz parte ese texto en líneas: son los mismos bytes.
  - **Los avisos con su causa.** `TextGame::warnings` es ahora la única definición de lo que corta «seguir hasta aviso» (lo usan `follow_until_warning`, `follow_to` y la interfaz). Cada aviso lleva su causa (`cut_code` del núcleo, más `GALSIM_WARNING_THEFT`), su detalle, a quién se refiere (para llevar la cámara) y las palabras del texto.
  - **Las fichas.** La de una persona es su línea de «gente», su agenda de hoy y «oficios <n.º>»; la de una casa, su línea de «gente», su gente y «despensa <casa>». Las líneas de «gente» salen de `people_house_line` y `people_person_line`, que usa también `show_people`.
  - **Los paneles** (gente, ganado, despensa, lo común, monte, zonas, obras, oficios, asamblea, mis órdenes, plan y obra N) son las mismas órdenes del texto, de solo lectura, en El común.
- **Cómo avanza Unreal.** Cada día, `galsim_fe_step_game` hace lo mismo que un jugador que escribe «dia»: el día y su parte, que para como el texto en la víspera de la asamblea y en la noche de un robo. Después, el hilo lee el parte por partes, los avisos y los bloques 1 y 2 de la vista.
- **Coste medido en la nube (release, semilla 42, un año):** el día con su parte, 0,20 ms, frente a 0,16 ms del mundo solo; leer todas las líneas y los avisos, 1 µs. La huella al final del año es la misma que la del mundo solo (`galsim_fe_start`): Unreal simula lo mismo.
- **Bibliotecas.** El puente (`c_game.cpp`) vive en `galsim_text`, que ahora se construye siempre. Unreal enlaza `galsim_core.lib` y `galsim_text.lib` de la misma carpeta (`GalSimCore.Build.cs`). Lo comprueba `validar_unreal.py`.
- **`GALSIM_API_VERSION` sigue en 1:** solo se añaden funciones, estructuras y una cabecera; nada de antes cambia de tamaño ni de firma. Estructuras nuevas, sin relleno: `galsim_report` (64 bytes), `galsim_line` (16) y `galsim_warning` (24).

**Alternativa descartada: una capa común sin consola** (funciones que devuelvan datos en vez de texto, y Unreal que componga las frases). Duplicaría el formato de cada línea en dos sitios y rompería el criterio de P1034 (las frases que revisó Iria, iguales en las dos versiones). Si más adelante hace falta un dato suelto (el número de una casa para pintar un icono), se añade al lado de la línea, nunca en lugar de ella.

**Lo comprueban:**
- `texto_interfaz` (ctest): juega `un_ano.txt` con `galsim_texto` y con la interfaz (`c_game_sequence --guion`). El texto sale **idéntico byte a byte**, y cada línea que da la interfaz por partes está en ese texto, en orden.
- `c_game_sequence` (C11, la secuencia del hilo): un año día a día con «dia», con un parte nuevo cada día, cada línea en su texto, novedades dentro de las fechas del parte, avisos del día con palabras, personas por la vista, fichas y paneles que no cambian la huella, y guardar, cargar y seguir con la misma huella. El texto sale igual pasados 14 días: la memoria de la despensa no se guarda (P1184, el mismo fallo conocido que CG1).
- `c_api_smoke`: tamaño y desplazamientos de las tres estructuras nuevas. `test_robustness`: partidas corruptas por el puente, rechazadas o legibles con los detectores.

**Unreal:** `FGalSimSnapshot` lleva `Report` (`FGalSimReport`, con las líneas de cada parte en `FGalSimReportLine`) y `Warnings` (`FGalSimWarning`). El subsistema las da con `GetReport` y `GetWarnings`. Las fichas y los paneles todavía no cruzan al hilo del juego: harán falta cuando haya interfaz (U2), con una petición al hilo y la respuesta en la foto siguiente. **Sin compilar en Unreal:** solo contra la maqueta de la nube (clang, `-Wshadow-all`) y con `validar_unreal.py`. Está en `tareas-pc.md` §3.17.

## Bloque 4: El común (Antía, 21-12-2026; decisión 0081)

**La misma idea que el bloque 3: el dato que pinta un panel cruza como número; la frase, como el texto la escribe.**
- **Datos nuevos en `c_game.h`:**
  - el mando: prestigio que queda hoy (el de la barra), confianza media, rango y voz rival (`galsim_command`, 16 bytes), y el rango en palabras con `rank_words`;
  - las luces de la despensa por casa (`galsim_larder_house`, 24 bytes): comida, simiente de cada cultivo y ganado de cada especie, con los colores de `LarderSystem`;
  - el catálogo de la asamblea (`galsim_proposal`, 24 bytes): clave, nombre, letras y textos de `asamblea.json`, la opción de siempre y si cabe en la próxima asamblea.
- **Lo que sigue siendo texto, por ahora:** el sondeo, la votación y las razones de cada casa (la respuesta de «sondear» y la parte «asambleas» del parte); las zonas y los encargos con sus «no» (el panel «zonas», la respuesta de «zona» y «encargo», y las novedades); y la ficha de despensa de una casa (`GALSIM_SHEET_LARDER`). Si un panel necesita pintar algo más (el voto de cada casa como icono, una zona en el suelo), se añade el dato al lado de su línea, nunca una frase nueva.
- **Las órdenes van por las órdenes del texto.** Unreal arma la línea con las claves que le da el núcleo («proponer <clave> <letra>», «zona caza bosque», «encargo <persona> cazar bosque 3», «mandar <persona>», «imponer <n.º>», «quemar <sitio>») y la manda con `galsim_game_execute`. Así pasa por las mismas comprobaciones al escribir que el texto (los «no» seguros y el prestigio que gastan las órdenes de mañana, P686) y contesta con sus palabras. `galsim_game_orders_sent` dice cuántas órdenes llegaron al mundo. No hay una segunda vía de órdenes (`galsim_world_submit_order`) para El común: tendría que repetir esas comprobaciones.
- **Unreal:** `UGalSimSubsystem::SendCommand` deja la línea al hilo; el hilo la ejecuta antes del día siguiente y publica en el acto una foto del mismo día con la respuesta (`GetAnswers`: la orden, el texto y cuántas órdenes dio). La capa rechaza las palabras que mueven el tiempo o cambian de partida («dia», «seguir», «cargar», «llevar»…): el tiempo lo lleva el reloj. La foto lleva además `Command`, `Larder` y `Proposals` (el catálogo se lee una vez).
- **Lo comprueban:** `texto_interfaz` con `un_ano.txt`, `zonas.txt`, `mando.txt`, `robo.txt` y `despensa.txt`: con todas sus órdenes, la interfaz escribe lo mismo que `galsim_texto`, byte a byte. `c_game_sequence` lee el mando, las luces de cada casa (y su ficha), el catálogo entero, comprueba que «mandar» sin un «no» no da ninguna orden, que «sondear» no cambia la huella y que «proponer» da una. `c_api_smoke` fija los tamaños. **Sin compilar en Unreal** (maqueta y validador): `tareas-pc.md` §3.18.

## Bloque 5: Una vida (Antía, 21-12-2026; decisión 0081)

**La misma idea que los bloques 3 y 4, ahora con el día vivido por delante.** Unreal lleva la partida del texto en Una vida (`galsim_fe_start_life`: `GALSIM_GAME_TEXT | GALSIM_GAME_LIFE`, lo mismo que `galsim_texto --modo vida`) y le da las órdenes del texto por `galsim_game_execute`: «elegir 2», «llevar 51», «seguir», «hasta-que-acabe», «esperar lluvia», «hacer moler», «ir fuente», «hablar 43 ayuda», «responder 1 2», «responder comida 1», «rutina …», «dormir», «velar», «perseguir ya»… En Una vida el tiempo lo mueven esas órdenes, franja a franja; el reloj de Unreal no pide días.
- **Lo que se pinta va como dato (`c_game.h`):**
  - `galsim_life` (56 bytes): el día vivido, quién es, la franja (o la noche), su actividad, lugar y sitio en esa franja (con sus decisiones), a quién va a ver en la velada de una visita, y si está eligiendo, ante la parada de la visita, ante un robo que encabeza o muerta; cuántas tarjetas, cuántos se le acercan y cuántas charlas lleva hoy.
  - `galsim_game_life_world`: una vista de solo lectura de la copia del día vivido (ADR 0050), con las mismas funciones de los bloques 1 y 2: dónde está cada persona en cada franja de hoy, ya con sus decisiones. La copia ha vivido el día entero: se lee la franja que se vive, no los estados del final.
  - `galsim_approach` (24 bytes): quién se acerca en la franja, por qué, si corta el tiempo, su charla y **la rueda**: qué respuestas (1–3) están abiertas. `galsim_talk` (24 bytes): las charlas de hoy con su tema, sus respuestas abiertas, la que dio y si cortó.
- **Las frases, como las escribe el texto:** la vista de la franja o de la noche partida en partes (`galsim_view`, 72 bytes, y `galsim_game_view_line`: cabecera, escena, lo que se espera, el alba, cómo estás, quién se acerca o lo que pasó hoy, y la línea de órdenes), marcadas al escribirlas como las del parte; la línea de cada uno que se acerca, lo que dice cada charla (sin quién ni comillas, para el subtítulo), las palabras de cada respuesta tal como se listan (con su «(dejarás …)»), las de la petición de comida, las dos líneas de cada tarjeta y las palabras del corte del tiempo (`galsim_game_life_text`). Para eso el texto separa en funciones lo que antes iba dentro de otra (`approach_line`, `card_text`, `talk_said`, `food_answer`) y la vista y la noche guardan sus partes (`TextGame::ViewText`); los bytes que escribe no cambian.
- **Ninguna regla repetida:** las respuestas abiertas son las que lista el texto (`talk_answer_words`, que pregunta al núcleo `answer_open`), y en la parada antes de salir a una visita no hay aún nadie de la velada (P1166), como en el texto.
- **Unreal:** `UGalSimSubsystem::StartLife`, `IsLife` y `GetLife` (`FGalSimLife`, con `FGalSimLifeCard`, `FGalSimViewPart`, `FGalSimApproach` y `FGalSimTalk`). El hilo (`FGalSimWorker::PublishLife`) hace las mismas llamadas que `c_game_sequence`; en Una vida la foto entera (fecha, gente, obras, tiempo, bloques 1 y 2) se lee de la copia del día vivido, y la capa solo rechaza las órdenes de días enteros («dia», «dias», «semana»…), salir, cargar, guardar y «soltar».
- **Lo comprueban:** `texto_interfaz` con los guiones de Una vida (`visita.txt` sin vecinos, `robo_vida.txt` y `pleito.txt` con la semilla 9, `balde_alba.txt` con la 1): la interfaz escribe lo mismo que `galsim_texto`, byte a byte, y tras cada orden cada línea de la vista, de quien se acerca y de cada respuesta listada está en ese texto, y el plan de la copia coincide con la franja. `c_game_sequence` juega además Una vida como el hilo: elige, sigue, contesta con la rueda leída de los datos (charlas y comida) y duerme 200 órdenes; guarda a media partida, carga y sigue con las mismas palabras y el mismo estado. `c_api_smoke` fija los tamaños. **Sin compilar en Unreal** (maqueta y validador): `tareas-pc.md` §3.19.

### La pantalla de los robos y sus botones (sesión del portátil, 27-12-2026)

`GALSIM_PANEL_THEFTS` (22) es «robos» como los demás paneles de `galsim_game_sheet`. Los botones de Unreal salen de lo que escribe el texto: los números de robo y de vecino de «robos» (`ULethesHudWidget::AddThefts`) y las líneas «perseguir ya | …» y «encuentro …» de la parada del robo (`LethesUi::TheftChoices`), y mandan las órdenes de siempre con `galsim_game_execute`. Si cambia la forma de esas líneas, hay que cambiarlos a la vez.

### Llevar a una persona en El común (U4, criterio 1; sesión del portátil, 27-12-2026)

- **Las mismas lecturas que Una vida.** `galsim_game_life`, `galsim_game_life_world`, la vista por partes y `GALSIM_LIFE_TEXT_LOOKED` valen también en El común mientras se lleva a alguien, desde «llevar 51» hasta «soltar»; la marca `GALSIM_LIFE_COMMON` lo distingue. Nadie se acerca ni charla: eso es de Una vida (0053). Con nadie llevado, `galsim_game_life` sigue dando 0. Ninguna estructura cambia.
- **En Unreal** (`FGalSimWorker::NoteLed`): al bajar se olvidan los días que había pedido el reloj y el tiempo lo mueven las órdenes de la persona, franja a franja. Al subir, el hilo juega en el acto el día que ella vivía, con lo que decidió, y `UGalSimSubsystem::Tick` pone el reloj al principio de esa franja: el castro sigue desde el mismo momento. Si muere o se va del castro, el día ya lo ha cerrado el texto.
- **`IsLife()`** es «se vive el día en una persona» (Una vida o llevada en El común); `IsLedInCommon()`, solo lo segundo.
- **Lo comprueba** `texto_interfaz_llevar` (`sim/tests/guiones/llevar.txt`).

### Averiguar un robo en Una vida y el mapa de la persona (sesión del portátil, 27-12-2026)

- **Interfaz C, solo se añade.** `GALSIM_PANEL_THEFTS` se lee también en Una vida; `galsim_life::thefts` (el antiguo `reserved`; sigue en 56 bytes) es cuántos robos sin averiguar decide ella, porque encabeza la casa robada (P1449), y `galsim_game_life_theft` da sus números. `TextGame::thefts_to_decide` es la única definición. Leer ese panel ya no gasta el «(«postura» dice por qué)» que el texto dice una vez (`thefts_sheet`).
- **`GALSIM_GAME_TEST`** (solo `galsim_game_create`) es `--pruebas` del texto. En Unreal, `primera.ps1 -Pruebas`: sirve para ver a voluntad algo raro (`robo-forzado`). `c_game_sequence --guion` acepta `--pruebas`; la prueba nueva es `texto_interfaz_robo_vida_averiguar`.
- **Los botones de un robo** son de `LethesUi::AddThefts` (con `FTheftDesk`): los comparten la pestaña Robos de El común y la tarjeta de Una vida (R).
- **El mapa** (`ULethesMapWidget`; M o «Ir a…» de la rueda). Los dibujos los hace `python3 tools/unreal/mapa_persona.py` (biblioteca estándar, menos de un minuto) en `game/Fuentes/Mapa` con el relieve, las capas del suelo y los caminos del propio juego, y se leen al abrirlo, sin importar nada en el editor. Si cambian esos datos, se vuelve a pasar (`--comprobar` lo dice). Los nombres son los del texto (`FGalSimZonesView::SiteNames`, que ahora llega también en Una vida).
- **«Ir allí»** es la orden «ir <lugar>» del texto; `ALethesScene::SendLed` la pone en el sitio elegido de ese lugar cuando el núcleo ya la tiene allí, hasta que acaba la franja.

### «Tú» y los retratos (sesión del portátil, 27-12-2026)

- **Interfaz C, solo se añade:** `GALSIM_PANEL_ME`, `_HOME` y `_KNOWN` (23–25) son «yo», «casa» y «sabes» de la persona que se vive, en Una vida o llevada en El común; `c_game_sequence` compara cada uno con lo que escribe el texto.
- **En Unreal,** `ULethesLifeWidget::ToggleYou` (I, o «Lo que llevas» de la rueda, que aún no tiene inventario). `LethesUi::AddLines` es ya la única que dibuja líneas y tablas del texto, en los dos modos.
- **Los retratos** provisionales de Xoán (`LethesUi::Portrait`): elige `PortraitName` con la regla «eleccion» de `game/Fuentes/Retratos/manifiesto.json`. Salen en la ficha de la persona, en «Tú», en «¿Quién eres?» y junto a lo que te dicen.
- **La tabla de oficios del texto** deja al menos dos espacios entre columnas («de los mejores del castro» se juntaba con «subiendo»).

## Capa de juego de U1–U2 (Antía, 22-12-2026; decisiones 0081 y 0082)

**Qué se adelanta en la nube:** la capa que pinta el castro con las piezas de verdad, para que en el portátil solo quede compilar, importar, probar y ajustar. Todo va en el módulo de juego `Lethes`; el hilo del juego solo lee la foto del día (0041) y nunca llama al núcleo.

**Parte 1: la cámara y las cabañas.**
- **Interfaz C, solo se añade** (`GALSIM_API_VERSION` sigue en 1):
  - `galsim_world_work_tasks(mundo, obra, out, capacidad)` da el avance (0–1000) de cada tarea de una obra, en el orden de sus `tareas` de `construccion.json`;
  - `galsim_world_work_task_label` da su identificador.
  - Hacía falta porque el avance total de la obra no dice qué capa está hecha: las tareas van en paralelo con sus requisitos, y la escala (perímetro o superficie) cambia su peso con el diámetro.
  - Son lecturas puras. Lo comprueban `c_frontend_sequence` (todas las tareas a 1000 si y solo si la obra está a 1000, y una etiqueta por tarea), `test_c_api.cpp` (campo a campo con `ConstructionSystem` de un mundo gemelo) y `c_api_smoke`.
  - El trabajador las copia en `FGalSimWork::TaskProgress` y `TaskLabels`.
- **`FLethesPlaces`** lee `data/lugares_terreno.json` una vez: el recorte, los solares, las áreas y los puntos de trabajo de los sitios y lugares, y los caminos desde la croa.
  - El desorden estable (el giro y el desvío de un solar; el rincón de cada persona en su sitio) sale de FNV-1a del nombre.
  - `terreno_horneado.py` pasa de SHA-256 a la misma función (`stable_unit`), para que las cabañas de vista previa del editor y las del juego coincidan. Solo cambian esos giros y desvíos de `terreno.json`.
- **Cámara del gestor (`ALethesCameraPawn`, §5.3):**
  - Su estado es un punto del plano, la altura sobre el suelo que tiene debajo, el giro y el cabeceo. Cada entrada mueve el estado, y un solo paso lo recorta (5–400 m, −8° a −70°, 20 m dentro del recorte) y coloca la cámara.
  - La altura sigue al suelo suavizada, pero nunca baja de 5 m sobre el suelo de debajo.
  - La rueda acerca o aleja hacia el punto mirado; Q/E giran alrededor de él; el botón central orbita con el movimiento del cursor.
  - Se queda el cursor a la vista, porque la selección de U2 lo necesita.
  - **Enhanced Input sin recursos del editor:** las acciones (`IA_Gestor_*`) y el contexto (`IMC_Gestor`) se crean en C++ al poseer el peón, salvo que el nivel dé los suyos. `Config/DefaultInput.ini` fija las clases de Enhanced Input y el `.uproject` activa el plugin.
  - Si aun así no llega un `UEnhancedInputComponent`, la cámara lee las teclas a mano y lo dice en el registro.
- **Cabañas por estado de obra (`ALethesHut`, una por obra con solar; criterio 4 de U1):**
  - Las piezas de Xoán salen de una tabla en `LethesHut.cpp`: obra, diámetro de la pieza, malla, tarea con la que sale, tarea con la que se va, si crece con `Avance`, si es la cubierta, y el sitio de un montón.
  - `validar_unreal.py` la compara con el manifiesto de las cabañas y con `construccion.json`. Cada capa del manifiesto debe tener su fila.
  - **Una capa sale cuando su tarea ha empezado**, no cuando acaba. Así se ve la obra en marcha; el entramado y el barro crecen con su avance.
  - **D4 o D5** según el diámetro (por debajo de 4,5 m, D4), con la planta escalada al diámetro del núcleo y la altura sin tocar.
  - **La puerta:** 0 es «sin rumbo dado», que es lo que da el núcleo a todas las obras que abre solo. Entonces sigue la regla de Iria (22-12, reconstrucción: abrigo de los temporales del oeste; `construccion.md`): al sureste ±20°, o ladera abajo si el solar cae entre el este y el sur (pendiente ≥ 3 %), y nunca entre el suroeste y el noroeste. Otro valor es el rumbo de la orden 400, desde el norte en el sentido de las agujas del reloj.
  - Es el mismo cálculo en `LethesHut` (`DoorYaw`, con cuatro rayos al suelo a la distancia del radio del solar) y en `terreno_horneado.py` (`door_yaw`, con el relieve del horneado), para que la vista previa coincida.
  - **Las piezas son `WorldDynamic`:** el rayo del suelo (`LethesGround`, solo `WorldStatic`) nunca pone a nadie sobre un tejado, y la malla de navegación sigue rodeando las paredes.
- **`ALethesScene`** sigue la foto: crea, actualiza y quita las cabañas, y apaga los cilindros y las cajas de `GalSimTestActor`. El texto de pantalla y el sonido siguen en ese actor. El modo de juego la crea si el nivel no la tiene.
- Está en `tareas-pc.md` §3.21.

**Parte 2: la gente y el ganado.**
- **Una persona por cada vivo del castro** (`ALethesPerson`):
  - lleva el maniquí de Epic (Manny o Quinn, del paquete Third Person que trae el motor). `tools/unreal/maniqui.ps1` lo copia a `game/Content/Characters`, que no se sube;
  - `ALethesScene` lo busca por nombre en el registro de recursos, con los nombres de 5.0–5.3 y de 5.4 en adelante;
  - **sin grafo de animación:** el andar y el estar se ponen desde C++ en modo de un solo nodo (`PlayAnimation`). Los gestos se ponen igual. El grafo (§13, punto 3) llegará cuando haya que mezclar.
- **Dónde va en cada franja:** lo decide la escena con la foto. Si construye, junto a su cabaña; en casa, dentro de la vivienda donde duerme su casa (o en Alto do Castro, al final de su camino); si trabaja, en su rincón del sitio (un punto del área de `lugares_terreno.json` sacado con su id y el sitio, el mismo cada día); si no, en el lugar de la agenda.
- **Por dónde va:**
  1. por la malla de navegación si llega a los dos extremos. `terreno_nivel.py` pone un volumen de 300 × 300 m en la croa y la malla se hace al jugar (`RuntimeGeneration=Dynamic`), rodeando las cabañas;
  2. si no, por los caminos de `lugares_terreno.json`, pasando por la croa sin repetir el tramo común (`FLethesPlaces::Route`);
  3. si no, en recto.
  - Siempre pegada al relieve con un rayo por fotograma. Es mi propuesta de §13 (caminos propios) con la malla solo en la croa, como pidió Breogán.
- **Cuándo llega** (P1270–P1272, P1036; cambiado por P1319–P1320, «El ritmo del día» más abajo):
  - a paso normal (1,3 m/s), y a 1,3× si va tarde;
  - si aun así no llega en el primer tercio de la franja, acorta el tramo del medio **solo fuera de cámara** (`WasRecentlyRendered`);
  - a ×2, ×3 y «hasta el próximo aviso», quien va a más de 30 m aparece en su sitio. El fundido corto espera un material con transparencia de Xoán.
- **El ganado** (`ALethesAnimal`):
  - de cada casa, tantos animales de cada especie como cabezas redondeadas da el bloque 1, hasta 40 por especie y casa;
  - la capa, el tamaño y si la oveja es carnero salen de un hash de casa, especie y número;
  - pasta, está o anda a ratos alrededor del centro del rebaño, a la `velocidad_cm_s` de su andar por su tamaño, y en la velada se tumba;
  - el centro del rebaño está en el sitio donde pastó hoy (`PastureSite`) o junto a la cabaña de la casa;
  - la tabla de clases va en `LethesAnimal.cpp`, y `validar_unreal.py` la compara con el manifiesto de Xoán cuando está en la rama.
- **Sin colisión** la gente ni los animales: no paran los rayos del suelo ni la cámara.

**Parte 3: los gestos y las velocidades.**
- **La tabla actividad → gesto va en `game/Datos/gestos.json` y no en `data/`.** El núcleo no la usa, y en `data/` cada esquema lleva su cargador en el núcleo. La lee `FLethesGestures` y la comprueba `validar_unreal.py`:
  - cada actividad una vez, y gestos definidos;
  - `estar`, `trabajar` y los 12 de U3a presentes;
  - tareas y franjas que existen;
  - objetos de `game/Fuentes/Objetos` cuando su manifiesto está.
  - El reparto es provisional de detalle, para Xoán, Roi e Iria.
- **Velocidades** (`EGalSimSpeed`, `SetSpeedMode`, `TogglePause`; P191: 60, 15 y 3 s por día; ×1 a 120 s desde P1318, más abajo):
  - ×1–×3 son el reloj de siempre, que pide días enteros al hilo;
  - «hasta el próximo aviso» lo hace **el hilo** (`RunUntilWarning`): avanza con «dia» y publica cada día. Para con lo que dice el texto, sin regla propia: un aviso del día (`TextGame::warnings`), la víspera de una asamblea, un robo por responder o un día que no avanza. Si no, para al cabo de 365 días.
  - Al empezar descarta los días que el reloj ya había pedido, para que el día de la parada sea el último. Después pone el reloj en pausa y lo anuncia (`OnStoppedAtWarning`).
  - Mientras corre, solo se mueve el sol (`GetDayFraction`, un día por segundo).
  - En Una vida no hace nada: el tiempo lo mueven sus órdenes.
- **Sin compilar en Unreal (las tres partes):** comprobado contra la maqueta de la nube (clang, `-Wshadow-all`), con `validar_unreal.py` y con los scripts del editor y de PowerShell contra un Unreal falso y PowerShell 7. Las firmas dudosas llevan `// PC: comprobar firma`. Está en `tareas-pc.md` §3.21–§3.23.

## El ritmo del día y los gestos por sitio (Antía, 22-12-2026; P1318–P1323, rama `claude/unreal-ritmo`)

**El reloj (P1318).**
- ×1 = **120 s por día**, con **15 s de noche** al final; ×2 = 15 s y ×3 = 3 s con las mismas proporciones (la noche de ×2 dura 1,9 s y la de ×3, 0,4 s).
- La cuenta va en `GalSimClock.h` (plugin, C++ sin tipos del motor, para poder probarla fuera de Unreal): la noche es `NightSecondsAtNormal / SecondsPerDayBySpeed[0]` del día (como mucho la mitad) y las tres franjas se reparten el resto por `SlotMinutes` (los `minutos_mes` del mes). En enero, mañana y tarde de 38,2 s y velada de 28,6 s; en junio, 43,8 y 17,5 s.
- `GetCurrentSlot` sigue con `galsim_fe_slot_at` sobre la parte de luz y da la velada de noche (la agenda no tiene noche). Lo nuevo: `IsNight`, `GetNightShare` (para el sol, cuando lo haya) y `GetPhaseWindow` (fase 0–3 y los segundos reales que lleva y le quedan a la velocidad de ahora; falso en pausa, «hasta el próximo aviso» y Una vida). El sonido lo usa para anticipar la lluvia (de la velada a la mañana hay que sumar la noche).
- **De noche** todos van a su casa con el gesto `dormir`, salvo las actividades de `excepto` del caso `noche` de `gestos.json` (la vigía y la partida).

**El viaje (P1319–P1320; en `ALethesPerson`).**
- La escena escribe cada fotograma un `FLethesRhythm` común (segundos a la mitad de la fase, si va a ×2–×3, el encuadre de la cámara y a quién sigue); cada persona lleva su propio tiempo de viaje, que no corre en la pausa.
- Objetivo de cada viaje: estar **un segundo antes de la mitad** de la franja. Si no llegaría a paso normal, va tarde: aprieta a 1,3× y, cuando ha visto salir (`OutingSeconds`, 15 s) o ya no queda tiempo, acorta el tramo del medio dejando la llegada (`ArrivalSeconds`, 10 s de camino; en las fases cortas, lo que quepa apretando, con un mínimo de 3 s, para no aparecer nunca en el sitio).
- Cómo se acorta: **la persona seguida**, fundido a negro de la cámara (`StartCameraFade`, 0,5 s en total) y la deja a 30 m; si no, **a la vista a menos de 120 m, nunca** (anda y llega tarde: «tarde cerca»); si no, se busca dónde aterrizar a pasos de 5 m hacia atrás hasta un punto que no se vea de cerca; si ella o ese punto se ven (lejos), **fundido** de 0,3 s de ida y 0,3 de vuelta; si no, **corte seco**.
- **«A la vista»** = el punto (con 1,5 m de margen para el cuerpo) dentro del encuadre de `PlayerCameraManager` (campo de visión y proporción del viewport) **o** `WasRecentlyRendered(0,2)`. El encuadre no ve los tapados por una cabaña: los cuenta como vistos (prudente). `WasRecentlyRendered` solo llega tarde y no vale para un punto donde aún no está.
- Con la simulación de la regla en una dimensión (fuera de cámara, mitades de 7,5–21,9 s y caminos de 5 m a 1,2 km): todos llegan antes de la mitad y nadie pasa de 1,69 m/s. **La salida vista dura 8–11 s, no 15**: con la mitad de la franja a 19–22 s y 10 s de llegada no cabe más (dicho a Roi).
- A ×2–×3, quien va a más de 30 m se pone en su sitio con fundido si se la ve y con corte si no (P1036); la seguida, con el fundido a negro. «Hasta el próximo aviso» los pone a todos.
- **El fundido** usa el parámetro escalar **`LethesFundido`** del material de la gente (`SetScalarParameterValueOnMaterials`); el nombre es fijo y lo comprueba `validar_unreal.py` contra `tareas-pc.md` §3.23. Sin el parámetro (el maniquí de hoy) avisa una vez y el fundido lejano es un salto.
- **Seguir a alguien** en la cámara (`FollowPerson`, G provisional y `-LethesSeguir=<id>`): la cámara la mantiene en el centro y se suelta al moverla. Es lo mínimo para P1320; la selección de U2 llamará a `FollowPerson`.

**DU3 (P1321).** Contadores estáticos (`FLethesTripStats`) y una línea `Lethes DU3:` por minuto: (a) a ×1, en la mitad de cada franja, quién está en su sitio; (b) saltos secos vistos a menos de 120 m, donde sale o donde aterriza; (c) segundos de gente vista a más de 1,7 m/s y la máxima. También cortes, fundidos (y sin material), montajes y «tarde cerca». Las pasadas están en `tareas-pc.md` §3.22, punto 8.

**Gestos (P1322–P1323; `gestos.json` versión 2).** Orden de `FLethesGestures::GestureOf`: en cama o de noche; `por_tarea`; `por_sitio` (el sitio de la franja de `zonas.json` o, si no, el lugar de `actividades.json`); `por_franja`; el de la actividad. Después, los casos `cuidar_sin_criatura` (sin nadie en `Minders` que la tenga por cuidadora en esa franja) y `comer` (el primer 10 % de la velada, en casa), y al final la edad: `edad_minima` y `menor` por gesto (segar 12, cortar leña y cavar 14; reconstrucción de Iria del 22-12). `validar_unreal.py` comprueba sitios y lugares, que la edad lleve su `menor` (otro gesto, sin edad propia) y los cuatro casos con sus campos.

**Sin compilar en Unreal:** comprobado contra la maqueta (`antia_uemock6`, con `StartCameraFade`, `GetFOVAngle`, `GetViewportSize`, `FRotationMatrix` y lo del material añadidos), `validar_unreal.py` y la regla del viaje simulada aparte. No toca el núcleo.

## La interfaz del gestor y de Una vida en C++ (Antía, 22-12-2026; U2–U3, decisiones 0081 y 0082, rama `claude/unreal-interfaz`)

**Decisión: `UUserWidget` con el árbol construido en C++, no Slate puro ni Blueprints.** Cada pantalla es una clase (`ULethesHudWidget` para el gestor, `ULethesLifeWidget` para Una vida) que monta su árbol de UMG en `NativeOnInitialized` con `WidgetTree->ConstructWidget`. Las pone en pantalla `ALethesHud` (el `HUDClass` de `ALethesGameMode`).
- **Por qué UMG y no Slate puro:** el resultado es el mismo (UMG es una capa fina sobre Slate), pero con UMG el reflector de widgets del editor enseña cada pieza con su nombre, Xoán puede abrir la clase en un Blueprint hijo para ajustar márgenes sin tocar C++ y las referencias las guarda el recolector de basura del motor (`UPROPERTY`), sin `TSharedPtr` a mano. Slate puro pide el doble de código para lo mismo y no se puede tocar desde el editor.
- **Por qué no Blueprints:** un `WidgetBlueprint` es un binario que solo se hace en el editor, a mano. Con el árbol en C++, en el portátil solo queda compilar; y el código se revisa y se compara en git.
- **Los pinceles se hacen en C++ desde las texturas** (`LethesUi::Brush`): `T_<pieza>` con el tamaño, el modo de dibujo y los márgenes de 9 cortes del manifiesto de Xoán. No hacen falta los `SB_<pieza>` de `interfaz.ps1` (si la fábrica de pinceles no se abre a Python, no se pierde nada). Las fuentes (caras importadas por `interfaz.ps1`) se envuelven en una `UFont` de tiempo de ejecución. Sin el kit importado, la interfaz sale igual, con paneles lisos de la paleta y la letra del motor, y lo dice una vez en el registro.
- **Las tablas del código las comprueba `validar_unreal.py` contra el manifiesto:** las 132 piezas (tamaño, dibujo y márgenes), la paleta, las seis familias de botones (color del texto encendido y apagado, relleno y desplazamiento al pulsar), las fuentes frente a `FONT_FILES` del importador, cada pieza que nombran los widgets, cada rótulo que piden, la rueda y los botones de `game/Datos/interfaz.json`.
- **La escala:** la curva de §3.26 (900 → 1,0; 1800 → 2,0, por el lado más corto) va en `Config/DefaultEngine.ini`, con los cursores del kit. Los tamaños del código son píxeles de diseño del lienzo de 1600 × 900; los de letra, los del manifiesto pasados a puntos de Slate (× 0,75).

**Ninguna frase nace en Unreal.** Todo lo que se lee sale del texto en la foto del día: la cabecera y la barra del parte, los avisos (`TextGame::warnings`) y las novedades, las fichas y los paneles (`galsim_game_sheet`) y las respuestas de las órdenes. Unreal solo las coloca y las parte donde el texto ya las separa («Despensa: …», « · »). Los rótulos de botones, pestañas y teclas (menús §4.2 y §20.2) van en `game/Datos/interfaz.json`, no en el código.
- La barra: estación y fecha (cabecera del parte), el tiempo (su primera frase; si es larga, con puntos suspensivos y la frase entera al pasar el ratón), la despensa (la primera parte de su línea, con el semáforo de su palabra de color), la gente (las personas de la foto), «Te escuchan» con la confianza media y lo que pide el rango siguiente, la próxima asamblea (de «asamblea»; en su víspera, la línea de la víspera) y el prestigio.
- Lo comprobé con un año de `galsim_texto` (semilla 42, 53 partes): todas las cabeceras, líneas del tiempo, de la despensa, del prestigio y de «asamblea» tienen la forma que se lee; si un día no la tienen, la barra enseña la línea entera o nada, nunca una frase inventada.

**Cruzan dos datos nuevos (solo se añade; `GALSIM_API_VERSION` sigue en 1):**
- `GALSIM_SHEET_HERD` en `c_game.h`: la ficha del rebaño de una casa, con las líneas del castro de «ganado» y la de esa casa. `show_herd` se parte en `herd_castro_lines` y `herd_house_line`, y `TextGame::herd_sheet` usa las mismas, así que «ganado» escribe los mismos bytes (lo comprueban los `texto_interfaz`). `c_game_sequence` pide la de cada casa y comprueba que trae una sola casa.
- `GALSIM_AGENDA_LABEL_ACTIVITY_NAME`, `PLACE_NAME` y `SLOT_NAME` en `c_api.h`: los nombres de `actividades.json` en las palabras del texto («Sembrar y escardar», «Río y fuente»), para las listas de la rueda de Una vida («hacer <id>», «ir <id>»). Lo comprueba `c_api_smoke`.

**El hilo y la foto:**
- `UGalSimSubsystem::WatchSheets` dice qué fichas y paneles lleva cada foto (la ficha abierta, el panel abierto y «asamblea» para la barra). Un cambio publica en el acto una foto del mismo día, como las órdenes del bloque 4: el clic no espera al día siguiente (U2, criterio 5). El registro dice cuánto tardó cada ficha (`Lethes U2-5: ficha en N ms`).
- `FGalSimAnswer::Number` y las 16 últimas respuestas en cada foto (antes, solo las de la foto anterior): si entre dos fotogramas llegan dos fotos, la segunda ya no tapa la respuesta de la primera.
- Los nombres de las actividades y los lugares van en la foto (`ActivityNames`, `PlaceNames`).

**La selección (U2, criterio 5)**, en `ALethesHud`: la gente y el ganado no tienen colisión, así que se elige en pantalla. Cada persona es un disco alrededor de su cintura (55 cm proyectados, nunca menos de 12 px); cada animal, uno de 70 cm (abre el rebaño de su casa); cada cabaña, uno de su diámetro. La persona gana al animal y el animal a la cabaña. Clic izquierdo: su ficha; doble clic en una persona: la cámara la sigue (`FollowPerson`; se quita la G provisional); clic derecho en una persona: el menú corto (Ficha, Seguir con la cámara; Llevar y ¿Qué se sabe? apagados hasta U4 y el códice). Teclas de §12: C, J, N, R y Esc; en Una vida, Q (la rueda), F (seguir) y 1–3 (la respuesta).

**Las órdenes desde la interfaz** son las del texto por `SendCommand` y la respuesta, la de `GetAnswers`: «sondear», «proponer» e «insistir» de cada opción en temporada (catálogo de la asamblea); «zona sugerir» y «zona»; «Encargar…» desde la ficha de una persona abre la línea de órdenes con «encargo <n.º> »; una línea de órdenes libre en el panel de zonas para todo lo demás del texto; en Una vida, «elegir», «responder», «dormir», «dormir-aqui», «velar», «seguir», «descansar», «hacer <id>», «ir <id>» y «hablar <n.º> como-esta|ayuda|cuidame».

**Revisión del cambio de Xoán en `LethesHut.cpp` (variantes):** funcionaba, pero buscaba `<pieza>_V<n>` en todas las capas (postes, puerta, hogar, montones), que no tienen variantes: una carga fallida por capa y cabaña. Ahora solo las cuatro de `VariedPieces` (las de «variante_de» del manifiesto, comprobado por `validar_unreal.py`), y si falta la variante, el registro lo dice una vez y va la pieza de siempre.

**Sin compilar en Unreal:** comprobado contra la maqueta (`antia_uemock7`, ampliada con UMG), con `validar_unreal.py` y con el texto real de un año. Las firmas dudosas llevan `// PC: comprobar firma`. Está en `tareas-pc.md` §3.27.

## Bloque 4 ampliado: la despensa v2 (D5; Antía, 24-12-2026; decisiones 0084 y 0086, rama `claude/despensa-d5`)

**Lo que pinta el panel de la despensa cruza como cifras y códigos; las palabras, como las escribe el texto.** Sin la pestaña Tratos (0086, 51 b): el comercio (D6) se queda en `galsim_texto`.
- **Una sola definición: la vista.** Cada pantalla de la despensa del texto es primero una vista con sus cifras y sus palabras (`TextGame::larder_card_views`, `larder_items`, `larder_bars`, `larder_series`, `larder_counts`, `larder_pulls`, `larder_ahead`, en `larder_text.cpp`). «despensa», «despensa <categoría>», «grafica comida …» y «grafica castro …» imprimen esas vistas, y `c_game.cpp` las copia campo a campo. El texto sale igual byte a byte que antes (comprobado contra el binario de `main` con `despensa.txt`, los tres `se_ve/despensa_*`, `--pruebas` y otra semilla, y los cuatro volcados de la maqueta). La holgura en palabras (`holgura_visto`, P1440) pasa a `larder_slack_seen`, que usan el volcado y la interfaz.
- **Datos nuevos en `c_game.h`** (solo se añade; `GALSIM_API_VERSION` sigue en 1). Todo de El común: en Una vida, o antes del primer día de la despensa, cada llamada da 0.

  | Función | Estructura | Qué lleva |
  |---|---|---|
  | `galsim_game_larder_card` | `galsim_larder_card` (64 B) | la tarjeta de cada categoría: estado del castro, la cifra clave como se dice (con «unos»), lo que baja o sube al día, el día en que se acaba y las casas en cada estado (la barrita de cinco tramos) |
  | `galsim_game_larder_thing` | `galsim_larder_thing` (72 B) | cada cosa del castro exacta (comida, simiente de cada cultivo, ganado de cada especie): estado, cantidad, rayas C, J, M y S y las casas en cada estado |
  | `galsim_game_larder_items` | `galsim_larder_item` (72 B) | «qué hay» de una categoría, fila a fila: cada clase de comida, leche y lo del monte, bellota, reserva; cada simiente; cada especie; la leñera y el montón con sus rayas |
  | `galsim_game_larder_bars` | `galsim_larder_bar` (192 B) | la gráfica B: cada casa en el orden del texto, con sus kilos apilados por clase, lo justo, el margen y la holgura en kg; en simiente y ganado, lo que cuenta de cada cultivo o especie con su estado |
  | `galsim_game_larder_series` | `galsim_larder_point` (128 B) | la gráfica A de la comida de una casa o del castro, día a día (35) o por semanas (104 y hoy), en kg, kg por persona o días de comida: el valor, cómo lo dice el texto, las rayas, las kcal exactas y, del castro, la leñera y el montón |
  | `galsim_game_larder_counts` | `galsim_larder_count` (64 B) | la gráfica D, primera parte: casas y personas en cada estado en cada punto, y el estado del castro |
  | `galsim_game_larder_pulls` | `galsim_larder_pull` (40 B) | la gráfica D, «Quién tira del total»: el cambio de holgura de cada casa en el periodo, **en kg** (o cabezas), lo que pidió Xoán |
  | `galsim_game_larder_projection` | `galsim_larder_projection` (1016 B) | el mes que viene: la franja día a día, exacta y como la dice el texto, las rayas al final y el estado de cada borde |
  | `galsim_game_larder_text` | — | las palabras: estados (mayúsculas, «¿…?» y minúsculas), categoría, línea de la tarjeta y su «casas: …», nombre, cantidad y «va» de cada fila, nombre, celda y holgura de cada barra, el nombre de una casa, «la siega: …», «en un mes: …», «sin contar robos…», «lo justo hoy: …» y el día de un eje («7-III») |
- **Lo que sigue siendo texto:** la ficha de una casa (`GALSIM_SHEET_LARDER`), la tabla («despensa tabla», `GALSIM_PANEL_LARDER`) y lo común («despensa castro», `GALSIM_PANEL_COMMONS`). Las luces de E1 (`galsim_game_larder`) se quedan para la barra de hoy.
- **Unreal:** `UGalSimSubsystem::WatchLarder(FGalSimLarderWatch)` (encendida, la casa cuyas gráficas se piden y la unidad) y `GetLarderView` (`FGalSimLarderView`: tarjetas, cada categoría con «qué hay», barras, cuentas diarias y semanales y quién tira en un mes, una estación y un año, las gráficas y el mes que viene del castro y de la casa, y las palabras). El hilo (`FGalSimWorker::PublishLarder`) solo lee mientras el panel la pide, en el orden que describe `c_frontend.h`; un cambio publica en el acto una foto del mismo día, como las fichas. D7 dibuja con esto.
- **Lo comprueban:**
  - `texto_interfaz_despensa` (`despensa.txt`, con cinco órdenes más de solo lectura: `grafica comida dias`, `grafica comida Reburrus sin-prevision`, `despensa lena`, `despensa obra` y `grafica castro ganado`): además de escribir lo mismo que `galsim_texto`, tras cada orden de la despensa `c_game_sequence` lee la interfaz y busca en el texto cada palabra y cada cifra (la de cada tarjeta, las casas por estado, cada fila, cada barra, cada punto de la gráfica con su día, cada día del mes que viene, las letras de la gráfica D y cada «quién tira» con su signo). Con un campo cambiado en una unidad, falla.
  - `c_game_sequence` lee la despensa entera como el hilo y comprueba que no cambia la huella.
  - `galsim_tests`, «Despensa v2 D5»: juega `guion_despensa.txt` de la maqueta por la interfaz y, en cada volcado, compara con la interfaz todo lo que pinta la maqueta (casas, barras, clases, holgura en kg y en palabras, simiente y ganado vistos, cosas del castro con sus rayas y casas por estado, leñera y montón, la historia del castro y de cada casa, la cuenta de la gráfica D y quién tira); exige que los volcados de `tools/render/interfaz_kit/` sean de la versión 5 y no tengan ningún campo que no esté en el de hoy, y avisa (sin fallar) si ya no son iguales byte a byte al de hoy. Hoy lo son los cuatro.
  - `c_api_smoke` fija tamaños y desplazamientos. **Sin compilar en Unreal** (maqueta `antia_uemock7` y `validar_unreal.py`): `tareas-pc.md` §3.28.

## El modo portátil (Antía, 25-12-2026; decisión 0090, rama `claude/unreal-portatil`)

El portátil del director (Iris Xe con 2 GB compartidos) sirve para comprobar la lógica en Unreal, no el aspecto. `primera.ps1 -Portatil`:
- es `-Calidad baja` (una `-Calidad` distinta se ignora con aviso) y, además, `r.Nanite 0`, `r.Streaming.PoolSize 512`, `r.Streaming.MipBias 1` (texturas a la mitad por lado), `r.Shadow.MaxResolution 1024` y `r.Shadow.CSM.MaxCascades 2`, todo por `-ExecCmds`;
- lanza el juego y el *commandlet* que hace `Primera` (el que compila el material del relieve) con `-dx11`, a 1280 × 720 (`-ResX`/`-ResY` lo cambian, también sin `-Portatil`);
- compila el editor con `-MaxParallelActions=<-Procesos>` (4 por defecto), para no agotar los 16 GB;
- la salida dice «modo portátil», la línea `RHI:` (DirectX 11 o 12, por las líneas `LogD3D11RHI`/`LogD3D12RHI`; en amarillo si en el modo portátil no es la 11) y todos los cvars que quedaron; el CSV y la captura se llaman `portatil`.

**Nada depende de Nanite.** El relieve y la comarca ya lo apagan (`nanite_off`, por las colisiones). Las piezas de Xoán entran por FBX sin `build_nanite`, así que se dibujan con sus LOD. Una malla de Fab con Nanite se dibuja, sin Nanite, con su malla de reserva (una sola, sin cadena de LOD). `terreno_nivel.py` lo dice ahora en la línea `TERRENO: OK` («sin Nanite: N con Nanite (malla de reserva), M sin LOD (…)») sin cambiar ninguna malla: todo sigue preparado para Nanite en el PC (0090 §3). Con DirectX 11 lo único de DX12 eran las sombras virtuales y Lumen, que la calidad baja ya apaga. `DefaultEngine.ini` pide además los sombreadores SM5 (`+D3D11TargetedShaderFormats=PCD3D_SM5`), por si este motor no los pide por defecto: sin ellos `-dx11` no tendría sombreadores (con `+` no se duplica si ya estaban).

**Sin probar en Unreal**: comprobado con PowerShell 7 para Linux y un Unreal de mentira (las órdenes que recibe y la lectura del registro). Lo que solo se ve en el portátil está en `tareas-pc.md` §3.11.

**Corte de las plantas (25-12-2026).** Las instancias de `terreno_nivel.py` llevan distancia de corte por forma (`game/Fuentes/Terreno/corte_plantas.json`, fundido del 80 al 100 %; árboles sin corte); en el peor giro de la vista del gestor bajan de 27 106 a 22 212 instancias de plantas (`presupuesto_vista.py`, `--sin-corte` da el antes).

## Bloque 3 ampliado: la Crónica (Antía, 28-12-2026; decisión 0102, rama `claude/cronica-unreal`)

- **Qué:** la Crónica de la maqueta de Xoán (`capturas/maqueta/cronica-eco.png`) en Unreal, con los datos del núcleo del texto. Es una ampliación de `c_game.h`, sin subir `GALSIM_API_VERSION`:
  - `galsim_news` (40 bytes, en `c_api_smoke.c`), que se lee con `galsim_game_news(juego, i, out)` para la línea `i` de `GALSIM_REPORT_NEWS`. Lleva los días que cuenta (primero y último), las banderas `GALSIM_NEWS_IMPORTANT`, `_YOURS`, `_CASTRO`, `_OUTSIDE` y `_STORY`, el tipo de suceso de su primera línea (para el icono), el caso del robo, los pasos, el sitio (+1) y cuántas casas toca;
  - `galsim_game_news_houses`, con las casas que toca;
  - `galsim_game_news_text`, con las palabras sin la fecha, los días cortos, el título y el estado de una historia, y cada paso con su día.
- **Una sola definición, en el texto** (`news_text.cpp`):
  - `news_origin` dice qué salió de una orden tuya, qué es de los vecinos y el sitio;
  - `news_important` es «Lo importante»: el bloque 1, más la escasez que no llega y el racionar. Esto es provisional, porque la maqueta pone ahí la casa que raciona;
  - las líneas juntadas (`absorb`) suman las casas, los días y las marcas;
  - `join_stories` guarda los pasos;
  - el robo de una casa nuestra tiene esa casa por sujeto.
- **Unreal:**
  - `FGalSimWorker::ReadNews` hace las mismas llamadas que `check_news` de `c_game_sequence.c`;
  - `FLethesChronicle` (`LethesChronicle.h/.cpp`) guarda las entradas de parte en parte (una historia que sigue suma pasos), filtra y construye el panel. No escribe ninguna frase.
- **Por qué así:** el texto ya junta, ordena y quita los números de prueba. Si Unreal lo hiciera por su cuenta, habría dos verdades de lo mismo.
