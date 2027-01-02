# Tareas para el PC del director

Lo que no se puede hacer en la nube (Unreal, tarjeta gráfica, Windows) se apunta aquí, paso a paso. Cuando una sesión de Claude Code trabaje en el PC, **empieza por esta lista**.

Estado: ⏳ pendiente · ✅ hecho · 💤 todavía no hace falta

---

> **19-12-2026, noche: cambio de equipo.** El director deja el PC de su hermano («javi») y pasa a **su portátil**. Ya está hecho:
> - Todo el trabajo está en GitHub, incluida la rama `claude/pc-licencias` de la sesión del PC, integrada en main.
> - La carpeta Lethes del PC está vaciada.
> - La suspensión del PC vuelve a los 15 min.
>
> **Limpieza hecha por el estudio el 19-12 (18:00–18:15), con el director delante para el aviso de administrador:**
> - Quitados Unreal Engine 5.9, Visual Studio Community 2026 con su instalador, Python y Python Launcher, y las cachés de Unreal. Después, Git y Claude, con un último script que también borra la carpeta Lethes; deja su registro en `%TEMP%\lethes-limpieza-final.log`.
> - **No** se quitan Epic Games Launcher ni Epic Online Services, porque los usan los juegos del hermano (Among Us y GTA V).
> - **Falta, a mano:** borrar `C:\Users\javie\.claude`. Tiene los ajustes y las credenciales de Claude Code, y el PC no deja que una sesión de la nube toque esa carpeta. Lo que sigue en este archivo valía para javi. Para el portátil hay que comprobar el hardware (§1) y rehacer la instalación (§2–§3) con lo aprendido.

> **25-12-2026, noche: decisión [0090](decisiones/0090-unreal-en-el-portatil-en-minimo-y-jugar-en-el-pc-del-hermano.md).** El portátil da NO LLEGA por la gráfica (Iris Xe), pero el director decide **desarrollar Unreal en él en lo mínimo** y **jugar y afinar lo visual en el PC de su hermano**. Por eso el script se lanza con **`-Forzar`** (instala también Epic; Unreal lo instala él desde el lanzador). La primera medida (§3.11) va en calidad baja con el modo portátil de `primera.ps1` (`-Portatil`: DirectX 11, 1280 × 720 y Nanite fuera; ya está en `primera.ps1`); no se juzga el aspecto ni se mide la fluidez de la demo en el portátil.

> **26-12-2026: el director pasa a Unreal en su portátil (`LAPTOP-EL4OODVA`).** Lo que hace él está en §1.1 (comprobar e instalar con el script, iniciar sesión en Epic e instalar Unreal) y, al final, abrir en el portátil una **sesión local de Claude Code en `C:\Lethes`** (§0). Claude **no** debe abrirse como administrador: así lo está ahora, y eso impide que la sesión de la nube se conecte a la carpeta (Remote Control lo rechaza) y no hace falta para nada del proyecto. **La sesión local del portátil empieza por §0 y sigue el orden de allí.**

## 0. La sesión de Claude Code que trabaja en el PC (desde el 19-12-2026)

El director quiere que el estudio trabaje en su PC sin aprobar cada orden. Las órdenes que llegan desde la sesión de la nube piden siempre «Permitir una vez» (§3.8). Por eso, el trabajo de Unreal lo hace una **sesión de Claude Code que corre en el propio PC**, abierta por el director en la aplicación de Claude (pestaña Code, carpeta `C:\Lethes` en el portátil; antes, `C:\Users\javie\Desktop\Lethes` en el PC del hermano). En una sesión local valen las reglas de `.claude/settings.local.json` del PC y las de `.claude/settings.json` del repositorio, así que no pregunta.

**Si eres esa sesión:**
- **Quién eres:** el brazo del estudio en el PC, no el productor. Breogán, el productor, sigue en la nube y es quien habla con el director, integra en main y decide. Tú ejecutas lo de este archivo.
- **Cada vez que empieces:**
  1. `git fetch origin` y `git checkout --detach origin/main`. Si hay cambios del editor en `game/Config`, primero `git stash push -u -m "editor-ini-<fecha>" -- game/Config`.
  2. Haz las tareas ⏳ de este archivo en este orden (26-12-2026):
     1. **§1**, si falta algo de la instalación: `tools\unreal\instalar_portatil.ps1` es repetible y no toca lo que ya está. Si Unreal no está instalado aún, para y díselo al director (lo instala él desde el lanzador de Epic, §1.1 paso 6).
     2. **§3.1**: núcleo con el preset `unreal` (desde *Developer PowerShell for VS 2026*), `ctest -LE lento`, `validar_unreal.py` y el coste del núcleo en este portátil (`galsim_bench`). Cambia `UE_5.8` por la versión instalada.
     3. **§3.11**: en el portátil, el modo portátil (`-Portatil`; comprueba la lógica, no mide); la medida en baja, media y alta, en el PC del hermano. Apunta la tarjeta, la línea `RHI:`, las cifras y la captura.
     4. **§3.12 a §3.37, en orden**: cada una dice qué buscar. Compila el editor una vez (`primera.ps1` lo hace) y prueba lo que puedas sin el director; lo que necesite sus ojos (sonido, vistas), déjalo listo en una lista corta para enseñárselo de una vez.
     5. **§4** (las fuentes que la nube no puede abrir, para Iria) y **§7** (arte).
     6. **§10** (Megascans, Megaplants y MetaHuman; 0095): tras la escena entera de 60 a. §10.2 va antes de que el director añada las fichas (§10.1).
  3. Apunta el resultado en la tarea: qué salió, cifras y rutas de las capturas.
  4. Súbelo en una rama propia, `claude/pc-<tema>`, con commit y push; nunca a main. La primera vez, git pedirá iniciar sesión en GitHub en el navegador.
- **Qué no hacer:**
  - No toques nada fuera de la carpeta Lethes.
  - No instales nada sin decírselo al director.
  - No borres su trabajo: lo que sobre, apártalo con `git stash` con nombre.
  - No subas `.claude/settings.local.json` ni nada con claves.
- **Si algo falla y no está en «Si falla» de la tarea,** apúntalo tal cual en la tarea y súbelo. Breogán lo verá en la nube.

**19-12-2026, tarde (sesión de la nube con el PC conectado):** el director pidió la sesión del PC, pero la abrió en la nube; la nube se conectó a la carpeta Lethes del PC (Remote Control) e hizo §7.1, §7.3, §7.7 y una primera tanda de §4 (rama `claude/pc-licencias`). Lo que se aprendió:
- leer, escribir y buscar archivos del PC desde la nube **no pide permiso**; cada orden de Bash o PowerShell **sí**, aunque `settings.local.json` lo permita todo (§3.8). Por eso, en una sesión así, todo lo que necesite órdenes va en **un solo script** (como `build/pc-web/bin/lote.py`) y el resto se lee con archivos;
- **Edge sin ventana** (`msedge --headless=new --dump-dom`, con un perfil propio en `build/pc-web/`) abre webs que cortan a `curl` (unrealengine.com, fab.com y su API de búsqueda, PNAS); no pasa la protección Anubis (Pleiades, EDH);
- se dejó propuesta al director una sesión **local** de Claude Code en el PC (tarjeta en la aplicación) para los reintentos de §4: esa sí trabaja con las reglas del PC y no pregunta.

**2-1-2027, tarde (sesión del portátil): el pleito mediado ya se ve, con su oveja.** Juntados aquí main hasta `8aaa7036` y, antes de que esté en main, `claude/pleitos` (`c116ea65`). **Vídeo del hito 2, «Un pleito mediado»:** `docs/capturas/video/pleito-mediado-portatil.mp4`, con su lámina. Es un pleito que sale solo en la partida (semilla 4, 2 de julio), sin forzar nada.
- ✅ **Núcleo:** con los pleitos juntados, compila y pasan 259 de 259 pruebas. De las 3 lentas, `rendimiento_texto` falló justo después de grabar el vídeo y a solas cumple las tres veces que la repetí (1,7 a 1,8 ms, tope 2): sigue justa aquí.
- ✅ **La tarjeta del pleito:** Mediar, Zanjar y Dejarlo, y sus dos pasos («¿Das la razón a alguna?» y «¿Qué arreglo?»), con «Volver». Arreglado de paso: con textos largos, los botones se quedaban cortos y se cortaba la última línea, en todas las tarjetas.
- ✅ **La reunión (P1840):** ante la puerta de quien media, cada casa a su lado y las cabezas cara a cara. Habla primero la que se queja y después quien media. Si hay acuerdo, las cabezas se acercan; quien no acepta se va a su casa antes que nadie. El ganado se aparta del sitio. Las primeras semanas, cuando aún se duerme en Alto do Castro, la reunión es allí.
- ✅ **La res de la cuerda (P1832, ES1):** quien paga la lleva esa velada al redil de la otra casa, y a la mañana siguiente es la misma res, ya con su casa nueva. Vale también para el ganado de un trueque.
- ✅ **Llegar a tiempo:** con la cámara cerca, quien venía del campo llegaba tarde a su propia reunión. Ahora quien tiene asamblea o pleito deja la faena un poco antes.
- ✅ **En la velada, la gente de Alto do Castro está dentro de sus casas;** antes se sentaba fuera, también bajo la lluvia.
- ✅ **Cuando no hay arreglo** (semilla 17, 16 de junio): cada casa se va por su lado y quien media se queda solo ante su puerta. Lámina: `docs/capturas/unreal/pleito-portatil.jpg` (reunión, oveja y desacuerdo).
- ✅ **El ganado ya no se tumba encima de los montones de tierra, piedra o leña de las obras;** puede cruzarlos andando. Comprobado que compila y juega; no he buscado a propósito una toma del antes y el después.
- **Sin ver:** una casa que se niega al zanjar: hace falta una confianza por debajo de 35 y en las partidas no se da. El reparto de sitios está probado sin Unreal (`unreal_castro_show`). Tampoco el ratón de verdad sobre estas tarjetas.
- **Provisional, para Roi e Iria:** (a) dejar la faena en el último 40 % de la tarde para ir a una reunión; (b) si quien paga está en la reunión, su oveja espera a unos pasos; (c) el acuerdo se enseña acercándose, porque no hay gesto propio (Xoán); (d) el acuerdo llega antes de la mitad de la velada, porque en julio la velada entera dura unos 16 segundos a ×1 y el pago caía de noche; aun así, la res no siempre llega al otro redil antes de que oscurezca y acaba el camino sola.
- **Para Roi:** mediar en el primer momento («hablan las casas») no acabó pagando nada en ninguno de 31 pleitos (18 partidas de 200 días); «ante los mayores», en 19 de 37 (60 partidas). La oveja se ve al mediar «ante los mayores» o al zanjar, que el primer año no está al alcance.
- **Para Antía:** la Crónica enseña también «orden 1 («Mediar en un pleito entre casas»): aplicada.», que repite lo que ya dice la línea del pleito y suena a máquina.
- **Para Iria:** la línea dice dos veces que quedaron en paz («…quedaron en paz (+4 de prestigio). La casa de Adronus dio una oveja…, y quedaron en paz»), y cuando juran dice «quedaron en paz» y a la vez que la otra casa «no se lo cree».
- **Pasos nuevos de `-Recorrido`:** `pleito:<m>` (la reunión) y `res:<m>` (quien lleva una res).
- **Para Roi y Antía:** las novedades y la tarjeta siguiente dicen cómo acabó el pleito desde el alba, antes de que se vea la reunión. Lo mismo pasaba con los robos.
- **Lo siguiente aquí:** el robo de noche en la escena (P1849): la vigía que da voces, la gente que corre al cercado y la partida que vuelve con la res de la cuerda, que ya se puede aprovechar. Antes hace falta que la interfaz diga quién defendió el cercado y qué trajo la partida. Después, el icono del pleito sobre su sitio y el recelo en la ficha de la casa (P1842).
- **Sin juntar:** `claude/peligro-0016` y `claude/confianza-prestar`, en marcha en la nube.

**28-12-2026, noche, segunda (sesión del portátil): la mañana después de una noche fría ya se ve.** Lámina: `docs/capturas/unreal/frio-manana-portatil.jpg`.
- ✅ **Las 12 pruebas que fallaban, arregladas:** juntados aquí `claude/castro-semana1` (`91e4c3a3`) y `claude/vigilant-euler-9wrezh` (`a9adbb46`). Pasan las 252 y el editor compila.
- ✅ **El encogido no salía nunca, por tres causas:**
  - Unreal solo sabía de quien pasa «mucho frío» (más de 6 grados de falta) y la Crónica dice «pasan frío» desde 4. Ahora `galsim_person_state` lleva `cold_night` (un byte que estaba reservado; el tamaño no cambia) con la misma regla que la Crónica;
  - la escena usaba el frío de la noche siguiente, no de la que acaba (`FGalSimDawn::SleptCold`);
  - el gesto coincidía con el camino al trabajo. Ahora quien pasó frío se queda encogido ante su puerta el primer quinto de la mañana (unos 7 s a ×1), con el manto puesto, y luego sale.
- **Comprobado:** semilla 42, 31 de diciembre del año 1: las cinco personas que durmieron con frío salen con el gesto. Orden: `primera.ps1 -Portatil -SoloJugar -SinVentana -Pruebas -Recorrido "dias:286+momento:0.0+gesto:3:encogido+salir"`; el registro dice cuántos hay (`con el gesto`, `durmieron con frio`).
- ✅ **Los votos del corro, vistos** (con `proponer racion b` el día 0): Alluquius, en contra, da la espalda; las otras siete casas dudan y miran de lado. Lámina: `docs/capturas/unreal/votos-corro-portatil.jpg`. El registro apunta cada voto (`voto en el corro`). Duran unos 5 s a ×1 y de lejos cuestan de leer: faltan los gestos propios (Xoán).
- ✅ **Tras el rato en la puerta llegan a tiempo:** 28 de 28 en su sitio a media mañana del 31 de diciembre (`Lethes DU3:`), sin apariciones a la vista.
- ✅ **La partida que sale tras un robo anda deprisa, inclinada y con la lanza** (`andar_palo`, el gesto que Iria dio por bueno). Lo dice `gestos.json`: «camino» en la actividad `perseguir`, y sirve para cualquier otra; `validar_unreal.py` comprueba que sea un gesto con `cm_por_segundo`. Lámina: `docs/capturas/unreal/partida-sale-portatil.jpg`. Orden: `-Recorrido "dias:24+orden:robo-forzado_7+tarjeta:resto+dias:1+croa:25+momento:0.975+carga:5:lanza"` (hay que dejar que amanezca: tras `dias:N` la gente ya está en su sitio). Falta ver los pies en movimiento: solo hay fotos fijas.
- **Pendiente del reparto de armas** (Iria, `demo-arte.md` §2.15): hoy todos llevan lanza; faltan el palo de pastor y las jabalinas de algunos.
- **Visto de paso, sin tocar:** el 15 de abril, lloviendo por la mañana, alguien está en cuclillas al raso y sin manto junto a una cabaña.
- **Pruebas lentas del núcleo:** las 3 pasan.
- ❌ **Sin ver aún:** `manos_fuego` (hace falta alguien mojado o con frío que duerma en el abrigo en invierno).
- **Provisional, para Roi e Iria:** los 7 segundos ante la puerta y el manto a esa hora.

**28-12-2026, noche (sesión del portátil): lo de dentro del castro ya se ve, y la Crónica nueva.** Juntadas aquí, antes de que estén en main, `claude/castro-semana1` (`9b8a52d0`) y `claude/cronica-unreal` (`061af21d`). Las dos compilan en Unreal a la primera. Lámina: `docs/capturas/unreal/castro-dentro-portatil.jpg` (corro, haz de leña, hogar en invierno, «Ir allí»).
- 🔴 **Breogán y Antía, antes de integrar en main: 12 de 252 pruebas del núcleo fallan** con `claude/castro-semana1` (esta mañana pasaban todas; son las mismas 12 antes y después de mi único cambio del texto). La velada de asamblea mueve la historia de las partidas:
  - huellas por actualizar a propósito: `test_golden` (279, 287, 296), `test_construction` (214), `test_needs` (175), `test_mourning` (402);
  - **puede ser un fallo de verdad:** `test_mourning` (274 y 276): una casa de duelo va a la croa un día de fiesta, cuando debería quedarse;
  - historias que hay que volver a buscar: `test_text_lead` (367), `test_text_story` (161), `texto_se_ve_` `charla_robo_casa`, `robo_vida_noche`, `charla_robo_parte`, `robo_hijos_ida` y `dia0_tarjetas`, y `texto_deudas`.
- ✅ **La asamblea en corro (§3.42):** se formaba en el centro de la croa, entre los postes de las cabañas 1 a 6, con el ganado dentro y ya de noche. Ahora va a un claro (21 m al oeste y 25 al norte del centro; se busca solo), sin ganado, y dura la última luz. Quien habla espera a que estén todos.
- ✅ **El haz de leña (§3.41):** faltaba quien lo llevara. Quien vuelve del monte lo trae a la espalda y lo suelta al llegar. Las leñeras se leen como leña.
- ✅ **El préstamo:** comprobado por el registro (Camalus va a la puerta de Burnus y vuelve con el cesto lleno). También con la última luz: antes la vuelta caía a oscuras. **Sin una toma limpia.**
- ✅ **El frío:** la velada dentro, sentados al hogar nuevo, vista. **Sin ver:** nadie encogido ni con las manos al fuego el 25 de diciembre de la semilla 42; ni los votos del corro (`andar_palo` tampoco se usa aún).
- ✅ **La Crónica (§3.43):** como la maqueta; se despliega, filtra y lleva al sitio. Arreglado: «Ir allí» salía apagado en un robo si ese día solo se contaba la persecución; ahora la casa robada siempre va en su historia (`join_stories`).
- **Coste:** 21,3 ms de media por fotograma y 22,0 de p95 con la cámara de arranque.
- **Provisional, para Roi e Iria:** los días de asamblea y los que algo pasa de casa a casa, la luz del atardecer dura casi toda la velada (`GalSimCastroShow::SkyShare`; el reloj no cambia).
- ✅ **Dos retoques de pantalla:** el tiempo de la cabecera ya no se mete bajo «Despensa» cuando llueve (dice «Llueve», y la frase entera al pasar el ratón), y con «Vecinos» no queda el título «Día a día» vacío.
- **Pasos nuevos de `-Recorrido`:** `corro:<m>`, `carga:<m>` (el cesto lleno) o `carga:<m>:haz`, y `gesto:<m>:<gesto>`. Importar los gestos va aparte: `cabanas.ps1 -Solo Gestos` (junto a otros no los hace).

**28-12-2026, última hora de la tarde (sesión del portátil): el monte ya cambia en la escena.** Era el punto 3 de «Lo peor que queda» de `docs/qa/unreal-jugar.md`. Detalle y órdenes en §3.40; lámina: `docs/capturas/unreal/monte-quema-portatil.jpg`.
- ✅ **Una quema de verdad, vista entera:** semilla 42, orden «quemar monte» el 19 de marzo del segundo año. El 24 la cuadrilla lo quema y el fuego se mete en el robledal, igual que cuenta la Crónica.
- ✅ **Lo que vuelve a crecer:** cada trozo tiene las matas del alto de su edad. En marzo del año 1 el monte del castro lleva un año sin trabajo según el núcleo, así que ahora se ve más bajo que antes.
- **Coste:** 23,7 ms de media por fotograma y 25,9 de p95 con la cámara de arranque (a mediodía, 22,6 y 24,1), medido mientras el portátil hacía otras cosas pequeñas.
- No cambia el núcleo: no se han repetido sus pruebas. El editor compila y `validar_unreal.py` pasa.
- **Para Iria y Xoán:** mirar en la lámina el alto de las matas por edad (0,2 del cerrado recién quemado, 0,4 a los 8 meses, 0,7 a los 2 años), el negro con ceniza y el verde de después. Son del estudio, sin fuente propia más allá de `monte.md`.
- **Para Roi:** a ×3 la tarde de la quema dura un segundo y casi no se ve. ¿Conviene que el reloj baje a ×1 mientras arde, o que el aviso lleve la cámara?
- **Lo siguiente de esa lista:** los ladrones y la vuelta de la partida, y la asamblea reunida, esperan a Roi (qué se enseña y cambiar la agenda). 
- ✅ **Dos acciones más con botón,** en la ficha de una persona: «Si vienen a robar…» (que encabece, salga tras ellos, vele, cure o avise a los parientes, o lo que harían solos) y «Que dirija la obra» de su casa. Vista la ficha y la respuesta del juego; el clic del ratón, sin probar. Lámina: `docs/capturas/unreal/papeles-portatil.jpg`.
- ✅ **Clic en las cosas del suelo:** el montón de leña abre la despensa; el de piedra, las obras; las huellas de un robo, lo que se sabe de él. Comprobado con el paso `cosas` del recorrido en la leña y las huellas; el de piedra no estaba a la vista y el ratón de verdad sigue sin probar.
- **Para Antía:** acoger, perdonar y cambiar siguen sin botón porque la foto no trae quién pide sitio ni quién debe a quién; lo natural es que lleguen como tarjeta. Los papeles «puerta», «ganado» y «refugio» no tienen botón porque aún no hacen nada.
- **Sin juntar aún:** `claude/jugable-verdad` (Antía, en marcha en la nube); se junta cuando esté en main.

**28-12-2026, tarde (sesión del portátil): jugar de verdad, y lo que faltaba para poder hacerlo.** Con la rama del estudio hasta `5ba0ba4a` y `claude/tarjetas-robo` (`3127d455`) juntadas aquí, porque traen las tarjetas del robo y de los encargos. **Breogán: `claude/tarjetas-robo` aún no está en main**; si se cambia allí, hay que volver a juntarla.
- ✅ **Prueba de juego:** `docs/qa/unreal-jugar.md`, intento por intento. **Vídeo:** `docs/capturas/video/partida-portatil.mp4`, con su lámina.
- ✅ **La escena ya no va un día por delante:** la nube lo hizo a la vez que yo (§3.39) y queda su versión. La mía solo aporta que «hasta el próximo aviso» enseñe el robo ya de noche, y que la noche de un robo sea un anochecer (sin luna no se veía nada).
- ✅ **Acciones con botón que antes había que escribir:** pedir un encargo desde la persona (en gris, lo que ya se sabe que no hará) o desde el sitio (abre «¿A quién se lo pides?»); un clic en el suelo sin abrir Zonas; prisa, calma, parar o seguir una obra; la postura (pestaña Plan); en Una vida, comer poco, no comer, secarse, aguantar y seguir hasta que acabe (rueda → «otra cosa»).
- ✅ **Quemar el monte y abrir una senda** desde la ficha del sitio, y **guardar y cargar** (Menú, F6 y F7; `game/Saved/Partidas/`, los mismos bytes que `guardar` del texto). Al cargar, la escena empieza de cero; solo las matas quitadas de un campo no vuelven hasta reabrir el juego.
- ✅ **§3.39, probado aquí:** compila sin tocar nada; la leña va de 81,9 al alba a 77,7 de noche, las cabañas llevan menos capa por la mañana, y un robo a ×3 para el reloj de noche. Arreglado al juntarlo con las tarjetas del robo: después de decidirlas, el mismo robo volvía a parar el reloj.
- **Para Antía y Roi:** las tarjetas y los avisos de un robo salen desde el alba de ese día, antes de que ocurra. A ×3 no se nota; a ×1, sí.
- ✅ **Núcleo:** 251 de 251 pruebas y las 3 lentas.
- ✅ **Intro abre la línea de órdenes,** también en Una vida, donde antes no había.
- ✅ **El robo espera:** se hace de noche y el reloj para hasta decidir, a cualquier velocidad.
- ✅ **La Crónica salía siempre vacía** y las novedades no llegaban a los avisos: la capa buscaba un guion que el núcleo ya no pone.
- **Interfaz C** (solo se añade): `galsim_game_errands` y `galsim_game_errand_text`; comprobadas en `check_zones`. La tarjeta de un encargo sale también sin la vista de tarjetas del texto (`open_errand_card`).
- **Provisional, para el director (pregunta 68):** los clics siguen la opción b que recomendáis todos: se pide, y la persona puede decir que no.
- **Sin probar:** el ratón de verdad sobre lo nuevo, pulsar los botones nuevos de Una vida y escribir en su línea de órdenes (se abre, se cierra y las órdenes contestan).
- **Para Roi:** la asamblea reunida a la vista (hoy la agenda no la junta) y qué quiere enseñar de noche en un robo.
- **Para Xoán:** los botones de cinta (`boton_cinta`) quedan muy blancos sobre el cristal oscuro, y en la ficha de un sitio ahora hay hasta siete.
- **Para grabar otro vídeo:** `primera.ps1 -Portatil -SoloJugar -SinVentana -SinCifras -Parar -Video 12 -SegundosJuego 1500 -Recorrido "@C:\ruta\guion.txt"` y `python tools/unreal/video.py game/Saved/Video docs/capturas/video/nombre.mp4 --fps 12`. No hace falta ffmpeg: usa el Edge de Windows.

**28-12-2026, primera hora de la tarde (sesión del portátil): las tarjetas de la asamblea y de la comida, en Unreal.** Con `main` hasta `f227025e`. Láminas: `docs/capturas/unreal/tarjetas-asamblea-portatil.jpg` y `tarjetas-comida-portatil.jpg` (en la primera, las dos de abajo son de antes del último retoque de la respuesta).
- ✅ **Núcleo:** compila y pasan 246 de 246 pruebas y las 3 lentas, a solas (21,3 s la de 6 000, tope 25).
- ✅ **Lo nuevo de las tarjetas (ADR 0099, segunda parte), en la capa de Unreal:**
  - el resultado probable y cuántos dirían sí o no salen con el nombre de su botón, y cambian al pasar el ratón por otro;
  - «Insistir» va debajo de cada botón, con lo que trae al pasar por encima;
  - las propuestas en pasos (a qué vecino, cuánto) abren su tarjeta donde estaba la anterior, y «Volver» regresa a ella;
  - «No salió la propuesta», con «Imponerla» en gris y su porqué;
  - la comida que no llega: pedir a otra casa, abrir la reserva o esperar.
- ✅ **Arreglado al verlas:**
  - con cuatro botones el texto se salía por debajo: ahora son más altos;
  - la respuesta de abajo salía en una columna de dos palabras y pisaba el aviso: va encima de él, a lo ancho;
  - ni la respuesta ni el aviso enseñan ya órdenes para teclear («prestar Camalus Medamus»);
  - en el «¿Por qué?», cada opción empieza en su línea.
- En el panel de la asamblea, lo que tiene tarjeta por decidir lleva un solo botón, «Decidir». Sondear, proponer e insistir solo quedan en lo que no la tiene.
- **Sin hacer, para Roi y Antía:** «Os piden comida» de Una vida (T3.3) no sale como tarjeta: sigue con los botones que ya tenía. Con la vista en primera persona y el ratón mirando, hay que decidir cómo se pulsa.
- **Para Antía:** (a) el «¿Por qué?» de la comida trae la barra de la despensa hecha con signos (`[####…]`), que en Unreal se corta; (b) «Lo que toca» dice «los de Alluquius no llegan» el mismo día en que la tarjeta es la de Medamus, y esa fila no lleva «Cómo».
- **Sin probar:** el ratón de verdad sobre los botones (el cambio del sondeo se ha visto con `tarjeta:sobre:3`), y la tarjeta de mover una cabaña empezada (T1.3): no salió en seis formas distintas de elegir los sitios con la semilla 42, y no he visto prueba suya en `test_text_cards.cpp`. **Para Antía:** decir con qué semilla y qué elecciones sale. La de la simiente sí se ha visto (`-Semilla 6 -Recorrido "dias:361"`).
- **Para verlo:** `primera.ps1 -Portatil -SoloJugar -SinVentana -SinCifras -Parar -SegundosJuego 58 -Recorrido "inicio+tarjeta:1+tarjeta:1+tarjeta:sobre:3+tarjeta:insistir:3"`; la comida, `-Semilla 5 -Recorrido "dias:403+tarjeta:porque"`. Pasos nuevos: `tarjeta:sobre:<n>` y `tarjeta:insistir:<n>`.

**28-12-2026, mediodía (sesión del portátil): tres cosas que se veían feas, arregladas.** Lámina: `docs/capturas/unreal/robles-sin-hoja-portatil.jpg` (marzo y, abajo a la derecha, agosto).
- ✅ **Los árboles sin hoja ya no son bolas pardas:** se ven el tronco, las ramas y el suelo entre las copas. Solo una tarjeta de cada mechón enseña sus ramillas, en abanico desde la punta de una rama, y hay el doble de ramas (`arboles_crear.py`; `cabanas.ps1 -Solo Arboles`). Con hoja quedan como estaban.
- ✅ **La cubierta de brezo ya no sale rayada de través:** la textura se inclinaba al acercarse a la costura de atrás (su coordenada a lo ancho es ángulo por radio). Se corrige en el material (`THATCH_ROUND`, `fab_montar.py`; `cabanas.ps1 -Solo Fab`), sin rehacer las mallas. **Para Xoán:** si se vuelven a generar, lo limpio es que `hut_roof` (`cabanas_juego.py`) escriba esa coordenada solo con el ángulo; UV1.u tiene que seguir siendo el ángulo.
- ✅ **Las lindes de piedra no se repiten:** cada tramo se gira, cambia de alto y se sale un poco de la línea, siempre igual en el mismo sitio (`LethesFields.cpp`).
- 🟡 **Las canas, sin franjas de cebra** (`HAIR_CODE`, `pelo_poner.py`): gris mezclado y menos blanco. **Para Xoán:** `MH_02` (43 años) parece ahora más canosa de lo que toca; visto solo en ella. El borde del pelo en escalones sigue igual.
- **Coste:** 22,6 ms de media por fotograma y 24,1 de p95 con la cámara de arranque (antes, 23,1 y 24,7).
- No cambia el núcleo: no se han repetido sus pruebas. El editor compila y `validar_unreal.py` pasa.

**28-12-2026, mañana (sesión del portátil): el orden de Breogán, hecho.** Todo en `claude/pc-portatil`, con main junto (`8582d94d`).
- ✅ **Núcleo:** 244 de 244 pruebas (todas menos las lentas) en 2 min 57 s. Para compilar más deprisa: `cmake --build --preset unreal -- -m:2 -nr:false -p:UseMultiToolTask=true -p:EnforceProcessCountAcrossBuilds=true -p:MultiProcMaxCount=6` (casi 6 minutos todo; sin ello, las pruebas se compilan de una en una).
- ✅ **Tarjetas (§3.38):** compilan y se juega el día 0 con ellas. Seis fallos arreglados; tres capturas.
- ✅ **Fab (§10.7):** ya estaba montado desde la noche.
- ✅ **MetaHuman (§10.6):** nada de serie y con el pelo propio. **Bloqueado por una decisión de arte:** qué caras de partida se usan.
- ✅ **§4, punto 32:** las estaturas coinciden con la OMS; el artículo de Leiria, leído, con una propuesta para Iria.
- **Lo que tiene que mirar el director:** las tarjetas en su portátil, con `powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Portatil -SoloJugar -SegundosJuego 600`.

**28-12-2026, noche (Breogán, para la sesión del portátil): la primera persona, en pausa (decisión 0103).** El director quiere jugar como en *Manor Lords*, con la vista de gestor. No trabajes más en Una vida ni en llevar a una persona; lo que hay se queda y solo se arreglan fallos. Lo primero es compilar y probar §3.41 (la Crónica) y §3.42 (la asamblea en corro, los cestos y el frío), con capturas.

**28-12-2026, tarde (Breogán, para la sesión del portátil): vídeo jugando de verdad en Unreal.**
El director pide vídeos jugando, haciendo cosas de verdad y con sus resultados. Graba la prueba de juego de abajo en vídeo, 2–4 minutos y en 1280 × 720:
- el día 0 con la tarjeta de las cabañas, y semanas después las cabañas;
- una zona de leña marcada y el montón que crece;
- una tarjeta de la asamblea votada;
- la tarjeta de comida;
- un robo, con `-Pruebas` y `robo-forzado`;
- un rato llevando a una persona.

Lo que no dé un resultado visible también va en el vídeo, dicho en tus notas.

Cómo grabar:
- con `ffmpeg -f gdigrab -framerate 30 -i title="<título de la ventana>" …` si `where ffmpeg` lo encuentra;
- si no está, con `-dumpmovie` del juego (fotogramas en `Saved/Screenshots`), y dile al director que hace falta ffmpeg para juntarlos. **No instales nada sin su permiso.**

El MP4 va en `docs/capturas/video/` (comprimido, menos de 15 MB), con una lámina de 6 fotogramas.

**28-12-2026, mediodía (Breogán, para la sesión del portátil): prueba de juego en Unreal, lo primero.**
El director dice: «no se puede hacer nada como tal, el ecosistema no se sincroniza, no hay acciones». Antes de seguir con el arte, juega un año en Unreal como lo haría él y apunta cada intento en `docs/qa/unreal-jugar.md`: qué quisiste hacer, si pudiste, cómo (botón, tarjeta, clic en el mundo o nada) y qué viste cambiar en la escena y cuándo. Mira sobre todo:
- si la gente hace en la escena lo que dice el parte (siega, obra, leña, pastoreo);
- si una zona, un encargo o una tarjeta elegida se nota en el mundo;
- si los campos, la obra, el ganado y el humo cambian con los días;
- qué pasa al hacer clic en una persona, una casa o el suelo.

Con capturas de antes y después. En la nube, Antía audita lo mismo en el código (`docs/qa/unreal-sincronia.md`), Uxía en el texto (`docs/qa/qa-jugable.md`) y Roi hace el mapa (`docs/diseno/jugable.md`).

**28-12-2026 (Breogán, para la sesión del portátil): el orden de mañana.**
El director decidió en 0098 que el juego se decida con tarjetas. Es lo primero que quiere ver: que se pueda jugar sin leer párrafos ni escribir órdenes.
1. **Junta main:** trae la ropa, las tarjetas, `fab_montar.py`, el reparto y los peinados. En la ropa, sigue la nota de abajo: quédate con la tuya y aprovecha lo de Xoán.
2. **§3.38, las tarjetas en Unreal:**
   - recompila las bibliotecas del núcleo;
   - lanza `interfaz.ps1`;
   - compila con `Build.bat`;
   - en el día 0, mira la tarjeta de las cabañas, «Elegir yo», la cola, «Lo que toca» y el «¿por qué?»;
   - comprueba las dos llamadas «PC: comprobar firma» de `LethesCardWidget.cpp`;
   - saca capturas.
3. **§10.7:** `cabanas.ps1 -Solo Fab`, con la captura de antes y después del valle.
4. **§10.6 y §10.7, MetaHuman:**
   - `cabanas.ps1 -Solo Peinados` (`-Solo Pelo` es el pelo del maniquí);
   - `metahuman.ps1 -Solo 1`, viendo en el registro que `strip_stock` quita lo de serie;
   - si las capturas salen como `NO_JUZGAR`, no se enseñan como «la gente».

**27-12-2026, tarde (Breogán, para la sesión del portátil): dos ropas a la vez.** En main ya está la ropa provisional de Xoán, hecha en la nube y revisada por Iria como apta con cambios (`game/Fuentes/Ropa/`, `tools/unreal/ropa_crear.py`, `game/Source/Lethes/LethesPersonClothes.cpp`, `tareas-pc.md` §3.37, `docs/arte/demo-arte.md` §2.10–§2.12). Tu rama tiene otra ropa propia, con otro `ropa_crear.py`, `LethesPerson` y `cabanas.ps1`. Al juntar main chocan en `ropa_crear.py`, `LethesPerson.cpp`/`.h`, `cabanas.ps1`, `cabanas_importar.py` y `Lethes.uproject`.
- Quédate con la que funciona en Unreal, que es la tuya.
- Aprovecha de la de Xoán lo que mejore la tuya: las prendas y sus largos, el reparto por sexo, edad y casa, y los dibujos por casa.
- Cumple lo que pide Iria en §2.11–§2.12:
  - el ocre cálido, hacia `957040`;
  - bandas solo en la mitad de abajo;
  - cuadros de 5–6 cm y poco contraste;
  - el sayo abierto por el lado derecho;
  - nada de azul, lino ni oro.
- Deja una sola ropa y explica en tu commit qué has juntado. Lo que no uses de Xoán, apártalo en `game/Fuentes/Ropa/archivo/`, sin borrarlo.
- **Antes de seguir con el arte, aplica el dictamen de Iria sobre tu trabajo de hoy** (`docs/arte/demo-arte.md` §3, «Iria, el arte del portátil»), sin veto:
  - la cinta de lana;
  - barba rala de 17 a 24 años;
  - el sayo al hombro derecho;
  - el manto gris más cálido y solo cuando toca (P1799: los casos exactos los ha dado Roi en `provisionales.md`; se pone o se quita al cambiar de franja, fuera de cámara);
  - el cuchillo corto en vaina parda, en la mitad de los hombres y una de cada cuatro mujeres;
  - «retama», nunca «xesta», en pantalla;
  - `queiroga` → `brecina`;
  - el pasto verde de noviembre a junio y algunos robles con la hoja seca en invierno;
  - el copo de lana al hilar;
  - un cesto de varas.

**26-12-2026, noche (sesión local del portátil, rama `claude/pc-portatil`): por dónde va.** Primera sesión que trabaja de verdad en `LAPTOP-EL4OODVA`; ya no corre como administrador.
- ✅ **§1:** Unreal 5.9.0 está en `C:\Users\<usuario>\Epic Games\UE_5.9` (no en *Archivos de programa*); los `.ps1` lo buscan ahí primero. Visual Studio 2026 con MSVC 14.50.35717. CMake no está en el PATH: es el de Visual Studio.
- ✅ **§3.1:** núcleo compilado sin avisos (5 min 35 s) y **114 de 114** pruebas. Antes fallaban `texto_interfaz_zonas` y `_mando` porque CMake recodificaba las tildes con la consola en CP850 (arreglado con `ENCODING NONE` en los `.cmake`). Coste en frío (26-12, tres y dos pasadas): fundación, 1 974–2 172 ns por persona-día (agenda, 1 120–1 234); castro de 1 500, 2 425–2 432 ns (agenda, 959–975). El total cumple el tope de 0041 (2 500); la agenda de la fundación pasa un poco de sus 1 000 y la comida del castro de 1 500 (683–688), de sus 600.
- ✅ **El editor compila** en la 5.9 (§3.12 a §3.28 y §3.34, en lo de «que compile»). Hubo que cambiar: `Layers` de `ALethesHut` (choca con `AActor`), `Padding` y `Slot` en `LethesHudWidget.cpp` (C4458), las claves de `FJsonObject` (ahora `FSharedString`) y `UFont::CompositeFont` (`GetMutableInternalCompositeFont`).
- ✅ **`maniqui.ps1`:** la 5.9 solo trae `SKM_Manny_Simple` y `SKM_Quinn_Simple`; el guion ya los acepta (128 archivos copiados).
- ✅ **§4:** dos informes, [`a`](informes/pc-fuentes-2026-12-26-a.md) y [`b`](informes/pc-fuentes-2026-12-26-b.md). Los cambios en la biblia y en `data/` son propuestas **sin aplicar** (Iria, Roi y Antía).
- ✅ **Con `main` de la mañana del 26-12 ya junto** (duelo, corte de plantas): núcleo y editor recompilados, **138 pruebas de 138** (135 y las 3 de rendimiento, solas: 11,7 s), `TERRENO: OK` con «mata 350 m, arbusto 700 m, tocón 150 m, árbol sin corte» y `JUEGO: OK`. Los tamaños de pantalla nuevos de los campos (`Campos/manifiesto.json`) ya están: `CABANAS: OK 66 piezas` con `cabanas.ps1 -Solo Campos` (8,7 min). La orden entera, repetida sobre lo ya importado, no cupo en 20 min (iba por los campos); el tope pasa a 40 y `-Solo Campos,Animales` importa solo esas carpetas.
- ✅ **§3.11 en modo portátil** (26-12): `PRIMERA: OK` en 11,8 min la primera vez; `JUEGO: OK`, DirectX 11 en la Iris Xe, los cvars «Portatil: …» como se pidieron y 4 de 4 lechos. Media de 28 a 45 ms por fotograma según la vista (con el equipo a veces ocupado): vale para la lógica, no como medida.
- ✅ **§3.13, 3.14, 3.16, 3.20, 3.24, 3.31 a 3.33, la importación:** `CABANAS: OK 187 piezas` (10 min) con sus LOD, 5 mallas con esqueleto y 24 animaciones. Falta el montaje de interiores, herramientas en la mano y vainas. Por la tarde, junto main hasta b4db0694 (con el puñal de San Cibrao): `-Solo Herramientas`, `CABANAS: OK 16 piezas`; núcleo y editor compilan, 136 de 136 pruebas y 3 de 3 lentas.
- ✅ **§3.15:** `TERRENO: OK`, 109 225 plantas, 28 cabañas de vista previa, navegación 300 × 300 × 80 m, todo con LOD y sin depender de Nanite.
- ✅ **§3.21 y §3.22:** cámara con Enhanced Input; 27 personas, 87 animales y 13 cabañas; las obras avanzan (postes, techo, paredes) y los refugios salen. DU3 a ×1: cámara de arranque, 243 de 243 en su sitio en 6 min; siguiendo a la persona 18 desde arriba, 133 de 135, 3 montajes; cámara a 14 m, 64 de 81 (40 «tarde cerca», a propósito). DU3b 0 y DU3c 0 s (máxima 1,69 m/s) en todas. Esas fueron pasadas de 2 a 7 min; las tres de 10 min de §3.22, el 26-12 por la tarde, a ×1 y sin tocar nada:

  | Pasada | DU3a (≥ 95 %) | Cortes | Fundidos | Montajes | Tarde cerca | Fotograma, media y p95 |
  |---|---|---|---|---|---|---|
  | (1) cámara de arranque | **328 de 378 (86,8 %)** | 86 | 152 | 0 | 73 | 18,7 y 19,7 ms |
  | (3) `-Seguir 18 -Altura 30` | 368 de 378 (97,4 %) | 7 | 216 | 11 | 0 | 18,3 y 22,4 ms |
  | (2) croa a 14 m, ángulo 28 | **178 de 378 (47,1 %)** | 25 | 133 | 0 | 181 | 13,7 y 14,5 ms |

  DU3b 0 y DU3c 0 s (máxima 1,69 m/s) en las tres. **Para Roi y Antía:** con la cámara sobre la croa DU3a no se cumple y «tarde cerca» es la causa principal que da el registro. Es la regla de no cortar el viaje a la vista a menos de 120 m, pero así es como más se juega. O DU3a deja fuera a quien anda a la vista, o hay que acortar esos viajes. En la pasada (1), los 6 min de la mañana dieron 243 de 243, con la cámara movida a mano: no son comparables.
- ✅ **§3.23:** ×3 y «hasta el próximo aviso» (se paró el 13 de abril: «esta noche se han llevado ganado», 0,8 s). La tabla lee **19** actividades, no 18. El parámetro `LethesFundido` ya está (abajo): 44 fundidos en un día a ×1 desde 150 m, ninguno sin material.
- ✅ **§3.26 y §3.27, lo que se ve sin tocar:** 179 texturas y pinceles, 5 de 5 fuentes, la barra, el aviso, los botones y «¿Quién eres?» de Una vida con sus tres personas. Con `-Recorrido` (abre cada pieza sola y la fotografía): paneles Castro, Asamblea, Zonas y Crónica, fichas de persona, casa y obra, menú de la persona, «elegir» y la rueda. El punto de un clic sobre cada persona a la vista la elige a ella: 9 de 9. **Sin probar:** el ratón y las teclas de verdad, las pestañas, la ficha del rebaño y mandar una orden.
- **Fallos nuestros encontrados y arreglados:** (1) `R` y `G` de `TextureCoordinate` en el material de los cultivos; (2) `cabanas.ps1` como commandlet no podía copiar LOD (`StaticMeshEditorSubsystem` sin instancia): ahora usa el editor completo con `-RenderOffscreen`; (3) los LOD se copiaban sin materiales puestos y todas sus secciones caían en el primer slot, sin aviso: ahora se ponen antes y se comprueba LOD a LOD; (4) a los materiales de las matas les faltaba el permiso de uso con instancias y salían grises; (5) las fuentes no se guardaban en disco; (6) al repetir `interfaz.ps1` hacía 0 pinceles y decía OK; (7) la despensa larga empujaba a la gente bajo el aro de la confianza; (8) el ganado se metía en las cabañas y las atravesaba: ahora las rodea (línea «ganado dentro de cabanas» del registro: 0 de 87 en cuatro recuentos, al empezar y al minuto, a ×1 y ×3); (9) el cuadro de órdenes de Zonas salía blanco con letra enorme; (10) los botones de la ficha de una casa se salían del marco; (11) la Crónica vacía no decía nada (rótulo provisional `cronica_vacia`: «Todavía no hay nada que contar.»); (12) la rueda se abría en «¿Quién eres?» y dos rótulos pisaban su icono.
- ✅ **§3.16, Alto do Castro:** el parapeto y las 9 casas estaban importados pero nadie los ponía; ahora los coloca `terreno.ps1` según su manifiesto (`TERRENO: OK … Alto do Castro 10 de 10 piezas`). El parapeto asienta sin huecos a la vista. Faltan los 9 humos (Niagara) y el suelo pisado de la croa (sale color de monte). **Para Iria y Xoán:** el horneado planta árboles en las terrazas de Alto, algunos pegados a las casas o encima, y desde Castrolandín (30 m sobre la croa, rumbo 168) no se distingue el castro madre, con los árboles aún de sustituto. ¿Cuánto monte habría clareado alrededor de un castro habitado? Con eso se cambia `lugares_terreno.json` y se vuelve a hornear.
- ✅ **§3.28 y §3.34:** compilan y llegan los datos. Sitios, el primer día: 9 casas, 252 solares (28 por casa), 27 marcados, todos con su palabra; pasados unos días, vacío. Despensa: 5 tarjetas, 5 clases, 9 días y 2 semanas de historia, «la siega: a finales de julio». **El primer día la despensa llega vacía** (y la barra, con la luz y sin palabra): hasta que pasa un día no hay cuenta. Lectura de la foto: 3–7 ms el primer día, 0,4 ms después y **49 ms con la despensa vigilada a ×3** (una sola medida, a la vez que el juego).
- ✅ **Pestañas, ficha del rebaño y mandar una orden (26-12, tarde),** con `-Recorrido` y los pasos nuevos `pestana:<nombre>`, `rebano[:casa]` y `orden:<palabras_con_guiones_bajos>`: las cinco pestañas de Castro y las tres de Zonas cambian y enseñan lo suyo, y `meta 1` responde «Hecho: «meta del año: techo para todas las casas»; se resuelve mañana, antes del trabajo.». La orden entra por la misma función que la escrita a mano; el ratón y el teclado de verdad siguen sin probar.
- ✅ **Arreglado en el portátil (26-12, 19:30), de esas capturas (a 1280 × 720):** (a) las tablas del texto (Obras, las casas de la Asamblea) salen en columnas del ancho del panel y cada celda sigue debajo, sin cortarse (`AddColumns` en `LethesHudWidget.cpp`); (b) en Monte y Plan va primero lo suyo y debajo la tarjeta del día (sitios o robo); **en Zonas la tarjeta sigue arriba y ocupa casi todo**: plegarla es diseño, para Roi; (c) `gente` y Castro › Casas empiezan por el castro que se juega (`show_people`). Sin probar con un robo de verdad en la tarjeta.
- ✅ **Con `main` hasta 8cf64d0a (26-12, 19:30):** núcleo y editor compilan y **139 de 139** pruebas. De las 3 lentas, **`rendimiento_sistemas_6000` no cumple aquí**: 27–30 s (tope 25), y `rendimiento_texto` falló una vez y pasó a la siguiente. No es de los cambios: la versión de antes de juntar (f7b24877), medida a la vez, da lo mismo (3 000 fundadores, 8,8 y 8,9 s antes y 8,5 y 8,6 ahora; 6 000, 23,1 antes y 23,1 ahora). El portátil iba más lento que por la mañana (11,7 s las tres), en parte con batería; repetirlas enchufado y en frío.
- **Las pruebas, más deprisa:** `galsim_tests` tarda casi 6 min de los que dura todo; se puede partir con `-first=` y `-last=` (494 casos) en varias ventanas a la vez, y el resto con `ctest -j 6 -E "^galsim_tests$"`. Las lentas, siempre solas.
- ✅ **§3.32, los interiores:** montados y vistos en Unreal de día, en la velada y de noche; lo hecho y lo que falta, allí. De paso, la gente ya no sube a los tejados.
- ✅ **§3.29, §3.30 (elegir sitio) y §3.31 (en la mano), 26-12, 21:00:** huellas del robo, sitios de las cabañas y herramientas, montados y vistos; el detalle, en cada tarea. Núcleo y editor compilan y **139 de 139** pruebas; de las 3 lentas, `rendimiento_sistemas_6000` se pasó por poco (25,7 s, tope 25).
- ✅ **Con `main` hasta c6eafe5f (la mesa de cambio, la gente de fuera; 26-12, 21:25):** núcleo y editor compilan y **148 de 148** pruebas y las 3 lentas (`rendimiento_sistemas_6000`, 22,1 s, ya cumple con el equipo tranquilo).
- ✅ **Interfaz sin «Escribe…» (26-12, 21:25):** en la Asamblea las metas del año tienen su botón, en la víspera lo que se decide va primero y la tabla de casas al final, y no se repite dos veces lo mismo. En Una vida, el panel de respuesta ya no enseña el menú de palabras ni «(responder 1 <1-3>)». En Zonas y Plan quedan las frases que enseñan órdenes: ahí sí hay dónde escribirlas.
- ✅ **Una vida se puede mirar (26-12, 21:25).** Dos fallos arreglados: la escena creía siempre que era **por la mañana** (miraba el reloj del gestor; ahora, `Life.Slot`), y al cambiar de franja todos hacían a pie los 800 m desde Alto do Castro, en un montón (ahora quien va lejos ya está allí). Provisional hasta la primera persona, para Roi: al elegir quién eres, la cámara baja a 7 m y te sigue; moverla la suelta. Falta un modo de distinguir cuál eres tú, y la luz de la noche.
- ✅ **§3.30, las zonas en el suelo (26-12, 23:00):** con el panel de Zonas abierto, los campos, pastos y montes se ven pintados y se marcan con un clic. Detalle en la tarea. Núcleo y editor compilan y **150 de 150** pruebas (147 y las 3 lentas).
- ✅ **§3.24, los campos a lo largo del año (26-12, 23:30):** parcelas, cultivos, gavillas y lindes salen con lo que siembra y siega cada casa. Detalle en la tarea. Otra vez **150 de 150** pruebas.
- ✅ **El sol se mueve y se hace de noche (26-12, 23:40):** `ALethesSky` mueve las luces de `Primera` a ×1. Lámina: `docs/capturas/unreal/un-dia-de-luz-portatil.jpg` (el 20 de marzo, una captura cada 12 s).
  - El sol sale y se pone por donde toca en Castrolandín cada día del año. La mañana va del alba al mediodía; la tarde, hasta 40 minutos antes de ponerse; la velada, el atardecer; la noche, hasta el alba siguiente. La luna crece y mengua cada 29,5 días (su edad cuenta desde el inicio de la partida, no es la del año 300 a. C.) y alumbra mucho más que la real para que se vea algo. De noche se apagan los colores. Con lluvia baja el sol y hay más niebla (**sin ver aún**: el cielo sigue azul, faltan las nubes).
  - **Provisional, para Roi:** a ×2, ×3 y «hasta el próximo aviso» el sol se queda a media mañana, porque un día en 3 segundos sería un destello continuo; P1036 decía que en «hasta el próximo aviso» solo se movía el sol. En Una vida la luz es la de la mitad de la franja (vistas la mañana, la tarde y la noche).
  - **Para el PC del hermano:** juzgar cuánto oscurece (`FullMoon`, `Starlight` y las 3 paradas de `SetOutsideDarkness`) y las sombras, que en el portátil van apagadas. Para probar una hora: `-Recorrido hora:19.3+…`.
- ✅ **El material de la gente, con `LethesFundido` (§3.23, punto 8; 26-12, 23:50):** `M_Lethes_Gente` (`cabanas.ps1 -Solo Gente`, un minuto) funde a quien va lejos con un tramado de puntos y viste al maniquí de colores hasta que haya ropa: piel, pelo, lana natural o teñida gastada, sayo o manto y pies con barro, con la paleta y las proporciones de la biblia visual (§2.1 y §2.2). Cada persona lleva siempre los suyos; las canas salen desde los 38.
  - **Para Iria y Xoán:** es pintura sobre el cuerpo, no ropa. Por eso la túnica se queda a medio muslo en los hombres y a la rodilla en las mujeres: más larga parecía un pantalón. Los tonos de piel son del estudio, sin fuente. Lámina: `docs/capturas/unreal/gente-portatil.jpg`.
- **Fallo arreglado:** en Alto do Castro la gente acababa de pie en los tejados (sus casas contaban como suelo). Quien duerme allí pasa la noche dentro de una de sus nueve casas y, de día, está delante de su puerta, para que se le vea en «Una vida»; cuál le toca a cada familia lo pone Unreal.
- ✅ **En «Una vida», la cámara busca el lado desde el que se te ve** (`ALethesCameraPawn::TurnToSee`): si un tejado te tapa, gira a tu alrededor. Comprobado en la mañana, la tarde y la noche de los dos primeros días. Sigue faltando distinguir cuál eres tú cuando hay más gente (Roi).
- ✅ **La primera persona en Una vida (27-12, madrugada; U4a):** se ve con los ojos de la persona. WASD anda, Mayús corre, el ratón mira, V la enseña desde atrás, E habla con quien miras (sale su nombre y qué es tuyo) y Q abre la rueda. Quien viene a hablar se pone delante. Dentro de las cabañas se agacha al pasar la puerta. Con la pared a la espalda, V cambia de hombro y, si no cabe, sigue por sus ojos. **Sin probar:** el teclado y el ratón de verdad (solo pulsaciones simuladas, `-Recorrido tecla:W:2+raton:30:-10`).
- ✅ **Nubes y lluvia a la vista (27-12, madrugada):** siguen al tiempo del núcleo (`LethesSkyWeather.cpp`; `cabanas.ps1 -Solo Cielo` hace sus materiales; `-Recorrido tiempo:2` las fuerza).
- ✅ **Los gestos de trabajo, primera versión (27-12):** 14 animaciones hechas por guion (`tools/unreal/gestos_crear.py`, `cabanas.ps1 -Solo Gestos`): trabajar, moler, acarrear, cavar, segar, cortar leña, sentarse al fuego y en el banco, cuidar ganado, amasar barro, poner postes, cuidar a una criatura, comer y dormir. La azada y el hacha se cogen a dos manos y los dedos cierran sobre el mango. Dos personas ya no se ponen en el mismo punto: la segunda busca otro rincón del mismo sitio. Lámina: `docs/capturas/unreal/gestos-portatil.jpg` (de cerca: `-Recorrido gesto:cavar`; en fila: `gestos:0` y `gestos:7`).
  - **Para Xoán e Iria:** son provisionales; los de Xoán (U2b, U3a) los sustituyen con el mismo nombre. Mirar si la postura al cavar con azada, al moler de rodillas y al segar es la de la época.
- ✅ **Bajar a una persona y volver a organizar (U4, criterio 1; 27-12, mediodía):** en El común, **Tab** (o el botón Llevar, el doble clic, su ficha o el clic derecho) baja a la persona elegida y se vive su día como en Una vida; **Tab** otra vez, o «Subir al organizador» en la rueda, vuelve a subir. El castro sigue desde ese mismo momento del día, con lo que decidiste por ella. Si no se puede (menores de 12, por ejemplo), sale el porqué del texto. Prueba nueva: `texto_interfaz_llevar`. Para verlo: `-Recorrido persona:18+tecla:Tab+tecla:W:2+tecla:F+rueda+rueda+tecla:Tab`.
  - **Provisional, para Roi:** (a) quien se lleva vive **el día siguiente** desde la mañana, porque así lo hace el texto: si bajas por la tarde, la tarde que se veía se corta; (b) mientras se lleva a alguien, el tiempo avanza franja a franja con F, no con el reloj, así que el «sin pausar la simulación» de U4 se cumple a medias; (c) sin nadie elegido, Tab baja a quien se sigue con la cámara o a la última que se llevó; (d) el doble clic ya no sigue con la cámara, lleva (`menus.md` §4.2).
- ✅ **Con `main` hasta 76cbcdda (27-12):** núcleo y editor compilan; 169 pruebas de `ctest`, los 514 casos de `galsim_tests` y las 3 lentas (29 s). **Arreglado un fallo de una prueba que ya estaba en main:** «0085 P1411: the enclosure at night» recorría el registro de sucesos mientras hacía avanzar ese mismo mundo, y en Windows se rompía algunas veces; ahora recorre una copia.
- ✅ **La noche de un robo se responde con botones (27-12, mediodía):** salir ya, juntar a 3, 4…, no salir; pelear, hablar, asustarlos o dejarlos; y dejarlos ir o ir tras ellos si sueltan el ganado. En El común, en el panel de Zonas; en Una vida, cuando encabezas tú, en una tarjeta con su «Listo» (antes no salía ni el robo). Debajo sigue lo que arriesga cada opción, tal como lo dice el texto, y lo elegido queda marcado. Lámina: `docs/capturas/unreal/robo-botones-portatil.jpg`. Para verlo: `-Vida -Semilla 9 -Recorrido orden:llevar_Veroblius+orden:seguir+orden:seguir+robo:perseguir_ya` (la opción `-Semilla` es nueva).
  - **Para Iria:** los rótulos de los botones son del estudio (`game/Datos/interfaz.json`, `robo_…`, `perseguir_…` y `encuentro_…`). **Para Antía:** los botones salen de las líneas «perseguir ya | …» y «encuentro …» del texto (`LethesUi::TheftChoices`): si cambia su forma, hay que mirarlos.
- ✅ **Averiguar un robo, con botones (27-12, tarde):** pestaña nueva «Robos» en el panel de Zonas (El común). De cada robo sin averiguar: acusar, pedir ver su ganado, mandar a preguntar o dejarlo estar; después, a quién (con la relación que tenéis) y, si es preguntar, quién va. De los ya sabidos, «Ir a buscarlo a su castro» mientras se pueda. El aviso «se sabe más del robo» abre esa pestaña. Lámina: `docs/capturas/unreal/robos-averiguar-portatil.jpg`; para verlo: `-Semilla 12 -Recorrido dias:30+zonas+pestana:robos+robo:1:preguntar:3`.
  - **Para Roi:** la pestaña va en Zonas de manera provisional; quizá merezca su sitio. **Para Iria:** los rótulos `robo_…` de `interfaz.json`.
- ✅ **Con `main` hasta 22361302 (27-12, tarde),** núcleo y editor compilan. De paso, en Una vida: el botón con que se contesta a **un pariente que pide prestado** mandaba «responder comida» (otra petición) y a **quien viene a ofrecer un trueque** no se le podía contestar con botones. Arreglados los dos; la interfaz C da ya las dos respuestas del trueque (motivo 8) y lo comprueba `texto_interfaz_mesa`. Sin ver aún en pantalla.
- ✅ **60 a (0095), la escena entera en el portátil:** montada y jugable desde el 26-12 con todo lo que hay hecho (nivel, cabañas, interfaz, terreno, campos, interiores, gente, cielo). Lo que aún se ve feo es lo que sigue de sustituto: la gente son maniquíes pintados (los árboles, desde el 27-12 por la tarde, son propios). Eso lo cambian MetaHuman y §10.
- ⏳ **§10, Fab:** precios comprobados el 27-12 (las 54 fichas, 0 $ y licencia estándar; ninguna avisa). Añadidas por el director a su biblioteca el 27-12; falta bajarlas (§10.3, abajo).
- ✅ **El humo de las casas (27-12, tarde; §3.16):** `ALethesSmoke` pone una columna en cada casa de Alto do Castro (9) y en cada cabaña de Castrolandín donde se duerme; los refugios, no. Sale por la paja, cerca de la punta del cono, sube despacio y se tumba con el viento del día. Hay más por la mañana y en la velada, y poco de noche, con las brasas tapadas. Desde Castrolandín ya se ve dónde está el castro madre. Sin Niagara, para que lo dibuje también el portátil; el material se hace con `cabanas.ps1 -Solo Cielo`. Lámina: `docs/capturas/unreal/humo-portatil.jpg`. Con la cámara de arranque, 19,5 ms de media por fotograma y 21,5 de p95 (el 26-12, sin humo, 18,7 y 19,7).
  - **Provisional, para Iria y Xoán:** cuánto humo a cada hora (0,8 la mañana, 0,5 la tarde, 1 la velada, 0,4 la noche), el viento siempre del suroeste y que el caudal de cada casa de Alto no sea el del manifiesto, sino uno repartido de 0,6 a 1.
- ✅ **Averiguar un robo en Una vida (27-12, tarde):** cuando encabezas la casa robada sale abajo «El robo (R)». Abre lo que se sabe y los botones de El común, con «Ir a preguntar» (vas tú). Si esa noche hay que decidir si salís tras ellos, eso va primero. Lámina: `docs/capturas/unreal/robos-una-vida-portatil.jpg`; para verlo: `-Vida -Semilla 9 -Pruebas -Recorrido orden:llevar_Veroblius+orden:seguir+orden:seguir+orden:perseguir_dejar+orden:dormir+orden:robo-forzado_Veroblius+orden:dormir+orden:dormir+orden:dormir+orden:perseguir_dejar+orden:seguir+tecla:R+robos:2:preguntar` (`-Pruebas` es nueva y enseña cifras y números que el jugador no ve).
- ✅ **El mapa de la persona (27-12, tarde; `menus.md` §20.3):** con M, o con «Ir a…» de la rueda. Sobre piel, dos vistas (el castro y los alrededores) dibujadas con el relieve, el monte, los campos, los arroyos y los caminos del juego; dónde está ella y hacia dónde mira, las cabañas habitadas, la suya en almagre, y los sitios con su nombre. Clic en un sitio y «Ir allí»: deja lo que hacía y pasa allí esa franja. Lámina: `docs/capturas/unreal/mapa-persona-portatil.jpg`; para verlo: `-Vida -Recorrido elegir:1+tecla:M+mapa:vado+mapa:castro+mapa:regato:ir`.
  - **Provisional, para Roi:** (a) todos conocen lo mismo: lo que queda a unos 200 m de los sitios y caminos del valle; lo demás no se dibuja. Faltan lo pisado y lo de oídas; (b) «Ir allí» la lleva de golpe, no andando: a pie serían hasta 15 minutos de reloj; (c) la braña alta y el collado quedan fuera del dibujo; (d) no se señalan los campos de su casa.
  - **Para Iria:** los rótulos `mapa_…` de `interfaz.json`, sobre todo la frase del códice («No se conocen mapas castreños»).
  - **Sin probar:** los clics con el ratón de verdad, en el mapa y en la tarjeta del robo.
- ✅ **«Tú» (I) y los retratos (27-12, tarde; `menus.md` §20.5):** en Una vida, y al llevar a alguien en El común, **I** abre su ficha con tres pestañas: cómo estás (y tus oficios), lo que sabes (y lo prometido) y tu casa. Los retratos provisionales de Xoán estaban importados y no se veían en ninguna parte: ahora salen en la ficha de cada persona, en «Tú», en «¿Quién eres?» y junto a quien te habla. Lámina: `docs/capturas/unreal/tu-y-retratos-portatil.jpg`; para verlo: `-Vida -Recorrido elegir:1+tecla:I+tu:casa+tu:sabes`.
  - **Provisional, para Roi:** falta la pestaña «Lo que llevas», porque el juego aún no tiene inventario; mientras, ese sector de la rueda abre «Tú». «Hoy» sigue arriba, en la línea de la franja.
  - **Para Iria:** la revisión de los retratos sigue pendiente (lo dice su manifiesto) y ahora se ven mucho.
- ✅ **Fuera los conos y el suelo rosa (27-12, tarde):** mientras no estén los árboles de Fab (§10), el valle lleva **árboles propios** hechos por guion (`tools/unreal/arboles_crear.py`; `cabanas.ps1 -Solo Arboles`, dos minutos): roble, aliso, fresno, abedul, serbal, manzano, peral, avellano, sauce, saúco, espino, zarza, helecho y tocones, con tronco, ramas, copas de hojas recortadas y tres niveles de detalle. El suelo lleva colores naturales con dos tonos por capa y un ruido (`game/Fuentes/Terreno/colores_juego.json`; `terreno.ps1`): los de antes eran de mapa. `TERRENO: OK … (sustitutos: ninguno)`. Láminas: `docs/capturas/unreal/valle-portatil.jpg` y, a ras de suelo, `docs/capturas/unreal/robledal-portatil.jpg`.
  - **Coste:** con la cámara de arranque, el 20 de marzo (pelados), 19,7 ms de media por fotograma y 21,1 de p95; con toda la hoja, 21,7 y 25,9 (con conos, 19,5 y 21,5).
  - **Los de Fab siguen mandando:** en cuanto exista `/Game/Vegetacion/<especie>/SM_<especie>`, `terreno.ps1` pone ese.
  - **Siguen la estación:** el 20 de marzo los robles están pelados; los alisos y los avellanos brotan antes que ellos; en noviembre, el robledal es ocre. `ALethesSky` pasa el día del año al material (`MPC_Estacion`) y las fechas de cada especie están en `game/Fuentes/Terreno/estaciones_arboles.json`. Para verlo: `-Recorrido croa:200+dia:118+dia:200+dia:308+dia:0`. Lámina: `docs/capturas/unreal/arboles-estaciones-portatil.jpg`.
  - **Para Xoán e Iria:** formas, colores y días exactos son del estudio, [RECONSTRUCCIÓN], a partir de `biblia-visual.md` §3.2. El suelo (la hierba y el brezal) aún no cambia con la estación, y las matas de Xoán llevan su flor todo el año.
  - `cabanas.ps1` y `terreno.ps1` dan ya ERROR si un material nuestro no compila (antes decían OK y salía gris).
- ✅ **La clave de Android ya no vuelve (27-12, tarde):** el complemento `AndroidFileServer` va desactivado en `Lethes.uproject`: era quien la escribía en `DefaultEngine.ini` cada vez que se abría el editor. El `git stash` «editor-ini-2026-12-27» guarda la última y se puede tirar.
- ✅ **Pruebas de esa tarde (27-12), con `main` hasta c5ae6bf0 (las bodas):** núcleo y editor compilan; 223 de 223 de `ctest` y los 529 casos de `galsim_tests`. De las 3 lentas, `rendimiento_texto` va justa aquí: la vista de una franja tarda 1,8 ms con tope de 2, y con el equipo caliente se pasa (falló 2 veces justo después de otras pruebas; repetida, 9 de 9). **Para Antía:** queda un 10 % de margen.
- **Arreglado (27-12, última hora):** la tarjeta de «¿Salís tras ellos?» de la mañana ya no se lleva las líneas de la escena («Estás fuera, con…», «Llueve fuerte.»); y quien cae enfermo esa noche ya no sale tumbado desde la mañana en medio del bosque.
- ✅ **La gente va vestida (27-12, última hora de la tarde):** túnica corta con cinto, vestido hasta el tobillo, manto, pelo recogido y trenza, por guion (`tools/unreal/ropa_crear.py`; `cabanas.ps1 -Solo Ropa`, un minuto). Se cortan a la medida del maniquí y se mueven con él; los niños, túnica sin manto; quien lleva el cesto a la espalda se quita el manto, y desde sus propios ojos tampoco se ve. Un vestido de cada cinco lleva una cenefa en el bajo. Lámina: `docs/capturas/unreal/ropa-portatil.jpg`; para verlo: `-Recorrido cara:0+cara:4+gestos:0+gestos:7` (`cara:<n>` es nuevo).
  - **Cara, barbas y peinados:** cejas, ojos, nariz y boca pintados sobre la cara lisa del maniquí; barba corta en unos dos de cada tres hombres, trenza o coleta, y cinta de cuero a la frente en uno de cada tres adultos. Siempre los mismos en la misma persona.
  - **Para Iria y Xoán:** el corte es del estudio, [RECONSTRUCCIÓN], sobre `biblia-visual.md` §2.1 y §2.2. Cuántos llevan barba, coleta o cinta es del estudio, sin fuente; el manto va sin broche; todos tienen la misma cara hasta MetaHuman, y los retratos no se les parecen. No es tela que se mueva sola: al sentarse, el vestido se estira.
- ✅ **Hierba, hojas, brezo bajo y piedras a los pies (27-12, última hora de la tarde):** matas alrededor de la cámara, hasta 36 m en el portátil y más con más calidad (`ALethesTurf`; `cabanas.ps1 -Solo Suelo`). Crecen donde el suelo es de eso, no dentro de las cabañas, más cortas en la croa, que se pisa, y se mueven con el viento. **El suelo cambia ya con la estación** como los árboles. Lámina: `docs/capturas/unreal/monte-y-suelo-portatil.jpg`.
- ✅ **Tojo, brezo y brecina propios,** en lugar de las matas de reserva, que de cerca parecían globos: el tojo florece amarillo de finales de otoño a la primavera, con el máximo en febrero; el brezo, morado de primavera a verano; la brecina, a finales de verano. Días y cantidad de flor, para Iria (`estaciones_arboles.json`, «flor»).
- ✅ **Veta en la madera, hebras en la paja, grano en el barro y la piedra y pelo en los animales** (`GRAIN` en `cabanas_importar.py`): antes eran colores lisos.
- ✅ **Las ramas ya no tapan la vista:** si apareces dentro de un avellano o una mata, sus hojas se abren a menos de dos metros de los ojos.
- **Provisional, para Xoán:** la luz de día va 0,65 pasos más oscura que la de Unreal (`DayBias`, `LethesCameraPawn.cpp`), porque lavaba los colores. Dentro de las cabañas y de noche no cambia. Se juzga en el PC del hermano.
- **Coste de todo eso:** 20,5 ms de media por fotograma y 22,1 de p95 con la cámara de arranque (antes, 19,7 y 21,1); desde los ojos de una persona, 19,8 y 21,3 en la croa y 17,7 y 21,0 en el bosque.
- ⏳ **§10.3, bajar las fichas de Fab: ya se puede** (el director las añadió el 27-12). Necesita la ventana de Fab del editor y el lanzador con su cuenta, y su permiso para manejarlos: hay que hacerlo **con él delante**, no en una sesión automática.
- ✅ **La xesta propia (27-12, noche):** un haz de vergas verdes y finas que se abren desde el pie, con su textura (`write_rods`, en `arboles_crear.py`); verde todo el año y en flor amarilla de abril a junio, con el máximo en mayo. Ya no queda ninguna mata de reserva a la vista. Lámina (un 8 de mayo): `docs/capturas/unreal/xesta-portatil.jpg`; para verlo: `-Vida -Recorrido elegir:1+mapa:castro+mapa:pasto_monte:ir+dia:128`.
- ✅ **Cada persona, su cara (27-12, noche):** ojos (separación, tamaño y color), cejas, nariz y boca distintos y siempre los mismos en la misma persona; arrugas y manchas desde los 26 años, hondas a los 60, y canas desde los 33. Quien no lleva barba tiene sombra de afeitado, y la barba lleva su bigote. La piel es más oscura, curtida: al mirarse uno las manos salían blancas. Lámina: `docs/capturas/unreal/caras-portatil.jpg`; para verlo: `-Recorrido cara:0+cara:3+cara:4+cara:7`.
  - Sigue la guía de Iria (`indumentaria-y-aspecto.md` §2.12): nunca bigote con las mejillas rasuradas. La forma de la cabeza es la misma para todos hasta MetaHuman y los retratos siguen sin parecerse.
  - **Para Iria y Xoán, sin fuente:** cuántos tienen los ojos pardos (68 de cada 100), avellana, grises o azules, y la sombra de afeitado.
- ✅ **El manto, cerrado en el pecho con su fíbula (27-12, noche):** un arco de bronce sencillo con su resorte, sin copiar ningún tipo (§2.7), una por adulto. La cinta de la frente ya va pegada a la piel: parecía una visera. Va inclinado: puesto a nivel sobre la costura del manto parecía un crucifijo. **Falla aún:** al andar, la mano puede asomar por el bajo del manto, y en las mujeres un poco del hombro. Que se pueda ir sin manto con calor sigue siendo de diseño (Roi).
- ✅ **El cuchillo en su vaina, al cinto (27-12, noche; §3.33):** a la derecha y hacia delante, en siete de cada diez hombres y una de cada tres mujeres adultas. El puñal no: es uno por castro y para la fiesta. El sitio sale del registro de `cabanas.ps1 -Solo Ropa` («cinto a 140 grados», `LethesBelt` de `LethesPersonClothes.cpp`; el de ella, a ojo). **Para Iria:** esas dos proporciones son del estudio, sin fuente. Siguen sin montar la jabalina, la caetra y el cántaro en la cabeza.
- ✅ **Hilar y recoger del suelo, con su gesto (27-12, noche):** se hila de pie, con el huso colgando del hilo y dando vueltas; bellota, frutos y hierbas se cogen en cuclillas, con el cesto de mano al lado. Antes los dos hacían el gesto de «trabajar». Lámina: `docs/capturas/unreal/hilar-y-recoger-portatil.jpg`; para verlo: `-Recorrido gesto:hilar+gesto:recolectar`. **Para Iria y Xoán:** la postura, y falta el copo de lana en la mano. En la velada se sigue hilando sentada y sin huso.
- ✅ **Con `main` hasta 3bd3a62f (27-12, noche; la despensa de la simiente, la mesa y la ropa de Xoán):** núcleo y editor compilan, 225 de 225 pruebas; las 3 lentas, a solas, pasan (12,9 s la de 6 000, tope 25).
- ✅ **Con `main` hasta ebc0069f (27-12, noche; las bodas más raras):** núcleo y editor compilan, 223 de 223 pruebas y las 3 lentas, a solas (23,0 s la de 6 000, tope 25).
- ✅ **Retoques (27-12, noche):** el cuero y los mangos, pardos (salían grises); el grano de la piedra, más fino (de cerca era a manchas); el pelo, con mechones y el borde desigual (parecía un casco). `cara:3:270` enseña a esa persona de lado.
- **Coste:** 21,3 ms de media por fotograma y 23,0 de p95 con la cámara de arranque (antes, 20,5 y 22,1).
- **`cabanas.ps1 -Solo Ropa,Pelo,Arboles,Gente`** hace varias cosas de guion en una sola apertura del editor. No se puede rehacer una especie suelta: los materiales son comunes y las demás se quedarían a cuadros.
- ✅ **§3.37, la ropa de Xoán, puesta y combinada con lo de aquí (27-12, noche):** la túnica, el vestido y las túnicas de niño son las de Xoán; el pelo, la barba, la cinta y el cuchillo, los que ya había. El sayo y el manto se cortan en el portátil. Detalle en la tarea. Lámina: `docs/capturas/unreal/ropa-xoan-portatil.jpg`; para verlo: `-Recorrido fila:0+fila:7:0:0+fila:14:0:0` (`fila:<desde>[:giro][:0 sin manto]` es nuevo: siete personas de cuerpo entero).
  - **El sayo y el manto ya no se llevan siempre** (lo pide Iria, `demo-arte.md` §2.12): se ven con lluvia; de noviembre a marzo y desde el atardecer, si no se está trabajando; y nunca al trabajar en seco. **Provisional, para Roi.**
  - **Coste:** 22,1 ms de media por fotograma y 23,5 de p95 con la cámara de arranque (antes, 21,3 y 23,0).
  - El hombro y las manos que asomaban por el manto, arreglados esa misma noche (más vuelo delante, `cloak` de `pelo_crear.py`), vistos de pie; andando, el brazo que va delante sigue atravesando el paño (no hay tela que se mueva). Para verlo: `fila:3:0:1:1`, que los pone a andar en el sitio; `cerca` apunta en el registro quién está junto a la cámara y qué gesto hace.
- ✅ **Zapatos (27-12, noche):** bajos, de cuero fruncido y atados con una correa, pintados sobre el pie del maniquí (`Calzado`, en `M_Lethes_Gente`; `ALethesPerson::SetShod`). Los llevan dos adultos de cada tres de octubre a marzo; en verano, uno de cada diez de día y uno de cada tres de noche; los niños, casi siempre descalzos. Lámina: `docs/capturas/unreal/calzado-portatil.jpg` (se ve también la vaina en su cinto). **Provisional, para Iria:** los dos tercios son suyos (`indumentaria-y-aspecto.md` §2.6); lo demás es del estudio.
- ✅ **El dictamen de Iria sobre el arte del portátil, aplicado (27-12, última hora; `demo-arte.md` §3):**
  - **Gente:** la cinta es de lana (cruda, parda o teñida) y la llevan más los hombres jóvenes (55 de cada 100; los demás adultos, 27); de 17 a 24 años, barba rala a parches; los mayores sin barba, mal rasurados. El cuchillo, en la mitad de los hombres y una de cada cuatro mujeres más o menos, antes cuanto mayores (quién encabeza la casa no llega a Unreal: se aproxima con la edad), en vaina parda oscura, más bajo y algo inclinado. El sayo al hombro derecho, el manto gris cálido y «solo cuando toca» (P1799) ya estaban de la tanda anterior.
  - **Plantas y suelo:** `queiroga` pasa a `brecina` en todos los datos (flor de agosto a octubre); la retama sube más erguida y su nombre es «Retama negra» (el identificador `xesta` queda por dentro; ningún rótulo lo enseña); tres robles de cada diez guardan algo de hoja seca hasta la primavera; el otoño, ocre apagado. El pasto manda en verde de noviembre a junio, **algo menos vivo que los tonos que daba Iria**: con la luz de Unreal salía verde lima.
  - **Hilar y recoger:** el copo de lana en la izquierda y la hebra que sale de él (`tools/unreal/copo_crear.py`; `cabanas.ps1 -Solo Copo`, tras `Arboles`), y el cesto con la trama de varas a la vista (el tejido es del material, vale para todos los cestos). `-Recorrido gesto:hilar:mujer` enseña a una mujer.
  - Lámina: `docs/capturas/unreal/dictamen-iria-portatil.jpg`; para verlo: `-Recorrido gesto:hilar:mujer+gesto:recolectar:mujer+fila:0:0:0+croa:200+dia:308+dia:25`.
  - **Para Antía:** `numpy` no está en el portátil, así que `terreno_horneado.py` no se pudo repetir: los dos nombres se cambiaron a mano en `terreno.json`. Falta pasar `--comprobar` en la nube.
  - **Sin hacer:** el pelo como casquete (espera a MetaHuman), el asa más gruesa del cesto (la malla es de Xoán) y el tojo con algo de flor en septiembre.
- ✅ **Con `main` hasta 7e20eafe (27-12, última hora; los arreglos del regalo y las bodas):** núcleo y editor compilan, 236 de 236 pruebas y las 3 lentas (8,8 s la de 6 000, tope 25).
- **No compilar el núcleo y abrir Unreal a la vez en el portátil:** con 16 GB se queda sin memoria y los dos se eternizan (la importación de la ropa, que a solas tarda un minuto, no acabó en siete).
- ✅ **§10.7, Fab montado en el valle, y §10.6, MetaHuman probado (28-12, madrugada):** suelos, terrones y rocas con las fotos de Fab y el color de la estación; el aliso y el avellano de Fab esperan (hoja todo el año). MetaHuman vale para los adultos y no para los niños. Con `main` hasta b5fa5ea6: solo traía guiones, datos de arte y documentos, así que no se recompiló ni se repitieron las pruebas del núcleo.
- **Lo siguiente que se puede construir aquí:** nada grande sin el director. Quedan bajar más fichas de Fab (con él delante: §10.3; las que más se echan en falta, 38, 45, 23, 24 y 42), el ratón y el teclado de verdad, y lo del PC del hermano.
- **El módulo `Lethes` compila cada archivo por separado** (`bUseUnity = false`): al guardar los archivos en git, Unreal los juntaba y las constantes de un panel chocaban con las de otro.
- **Todas las pruebas menos las lentas en 1 min 47 s (223):** `sh tools/pruebas_portatil.sh` (Git Bash): desde la decisión 0096, los 48 trozos de `galsim_tests` van en `ctest`, siete a la vez. Las lentas, después y solas.
- **Compilar el núcleo deprisa:** con la variable `CL=-MP6` (en Git Bash, con guion: `/MP6` lo convierte en una ruta) MSVC compila seis archivos a la vez; una recompilación de `galsim_text` pasa de más de 9 minutos a unos 20 s.
- **`Edad` de los interiores:** el hollín va de 0 a 1 en 640 días desde la primera noche que alguien duerme en la cabaña (lo cuenta `ALethesScene`). Sin ver aún una cabaña vieja; `SM_Int_D<n>_Hollin_Harapos` sale con Edad 1.
- **`primera.ps1 -SinVentana`** dibuja sin ventana: en dos recorridos los paneles salieron cerrados y la cámara movida, seguramente porque alguien usaba el ratón o las teclas en la ventana; sin ventana salió bien a la primera.
- **Para Xoán:** en los refugios bajos, a quien está dentro de pie le asoma la cabeza por la cubierta (hace falta la postura sentada o tumbada); el tiempo del día no cabe bajo la estación («Llueve por la tarde, en la…», queda en el rótulo al pasar el ratón).
- **Para Antía:** `EGalSimSheet` y `FGalSimSheet` se llaman igual en Python (aviso, no rompe). Al empezar Una vida, el panel de respuesta enseña las instrucciones del texto («escribe «ayuda»», «> seguir · hacer <tarea>…»; `person_mode.cpp`), que en Unreal no se pueden teclear y tapan el centro de la pantalla: habría que quitarlas de lo que recibe la interfaz. Lo mismo con «Escribe «meta <n.º>»…» (Asamblea) y ««sitios <casa>» enseña…» (Zonas): piden botones. **Hecho en el portátil (26-12, 21:25),** arriba. «Alluquius [119]» no es un fallo: hay dos vivos con ese nombre (30 y 8 años).
- **Ayudas de prueba nuevas:** `primera.ps1 -SoloJugar` (abre el juego sin rehacer el nivel), `-Altura`, `-Angulo`, `-Rumbo`, `-Mirar`, `-CapturaCada` y `-Recorrido castro+zonas+persona:18+casa+clic` (en Una vida, `elegir:2+rueda`). Pasos nuevos: `sitios`, `sitio:5` (`:cerca`, las estacas), `dar:5`, `huellas:2` (`:0`, `:1` o `:2`, el estado) y `mano` (`:SM_Herr_Hoz`). En Una vida, `orden:seguir`.
- **Lo importado no se sube** (`game/.gitignore`): `Content/Castro`, `Interfaz`, `Slate`, `Terreno/Capas` y `Terreno/Sustitutos` se generan en cada PC. El editor añade líneas a `DefaultEngine.ini` (con una clave de Android): se apartan con `git stash`, no se suben. **El 26-12 se coló una vez** (commit 2c5da71a; quitado en el siguiente): la clave es de AndroidFileServer, que el juego no usa, y sigue en el historial, que no se reescribe. Ahora `validar_unreal.py` da error si está: pasarlo justo antes de cada commit.
- **Firma de los commits:** el git del portátil lleva el nombre y el correo del director y el repositorio es público; se firma con `git -c user.name=Claude -c user.email=noreply@anthropic.com commit`.

---

## 1. ⏳ El portátil del director: comprobar e instalar en un solo paso (decisión 0081; Antía, 20-12-2026)

Lo de §1–§3 de abajo se hizo en el PC del hermano. Para el portátil hay un script que hace casi todo solo: `tools/unreal/instalar_portatil.ps1`. Se puede repetir cuando quieras: lo que ya está instalado no lo toca y nunca borra nada.

> **25-12-2026, noche: resultado de `-SoloComprobar` en el portátil (`LAPTOP-EL4OODVA`): NO LLEGA.** Windows 11 Home 26H2 (26300, verde); i7-1355U, 10 núcleos y 12 hilos (verde); 16 GB (amarillo); **gráfica Intel Iris Xe integrada, 2 GB compartidos (rojo)**; SSD NVMe WD SN560 con 681 GB libres (verde). El script se bajó con `Invoke-WebRequest` (el navegador no lo había guardado en Descargas). Dónde se hace Unreal: pregunta 57 de `pendientes.md`. Instalar sin Unreal para compilar y leer fuentes: pregunta 58 (con `-Forzar -SinEpic`).

### 1.1 Lo que haces tú (15 minutos de tu tiempo; el resto, esperar)

1. **Enchufa el portátil** a la corriente y conéctalo a internet.
2. **Baja el script.** Abre en el navegador esta dirección:
   `https://raw.githubusercontent.com/manuelrodriguezlandin/JUEGO-CELTA/main/tools/unreal/instalar_portatil.ps1`
   Pulsa **Ctrl + S** y guárdalo en **Descargas** con su nombre, `instalar_portatil.ps1`.
3. **Abre PowerShell:** pulsa la tecla **Windows**, escribe `PowerShell` y pulsa **Intro** (no hace falta «como administrador»).
4. **Primero, solo mirar** (1 minuto; no instala nada). Pega esto y pulsa **Intro**:
   ```powershell
   powershell -ExecutionPolicy Bypass -File "$HOME\Downloads\instalar_portatil.ps1" -SoloComprobar
   ```
   Al final sale una línea **«Calidad para medir Unreal: …»** y en el escritorio queda un archivo, `lethes-portatil.txt`. **Mándaselo al estudio** (o una foto de la pantalla).
   - Si dice **ALTA, MEDIA o BAJA**, sigue con el paso 5.
   - Si dice **NO LLEGA**, para aquí: el estudio te dice qué hacer.
5. **Instalar** (1–3 horas, casi todo esperar; deja el portátil enchufado). Pega esto y pulsa **Intro**:
   ```powershell
   powershell -ExecutionPolicy Bypass -File "$HOME\Downloads\instalar_portatil.ps1"
   ```
   - Windows te preguntará varias veces **«¿Quieres permitir que esta aplicación haga cambios?»**: pulsa **Sí** cada vez (una por programa).
   - Instala Git, Python, el lanzador de Epic y Visual Studio con lo que necesita Unreal. Después baja el proyecto a `C:\Lethes`.
   - Al final sale un **Resumen**. Si hay líneas rojas de **FALLO**, haz una foto y mándala.
6. **Lo que el script no puede hacer** (también lo escribe al final):
   1. Abre **Epic Games Launcher** e inicia sesión con tu cuenta de Epic (si no tienes, **Registrarse**; es gratis).
   2. **Unreal Engine → Biblioteca → «+»** junto a «Versiones del motor» → elige la **5.9** (o la 5.x más nueva) → **Instalar**. En **Opciones**: deja *Core Components* y *Templates*; quita los símbolos del editor y las plataformas (unos 40 GB).
   3. Acepta la licencia de Unreal cuando la pida el lanzador.
   4. Si Visual Studio pidió reiniciar, reinicia.
7. **Avisa al estudio.** La sesión de Claude Code del portátil (§0) hace el resto: compilar el núcleo y el editor (§3.1) y la primera medida (§3.11).

### 1.2 Qué hace el script por dentro (para la sesión del estudio en el PC)

- **Hardware:** procesador, núcleos e hilos; memoria; cada gráfica con su memoria propia (del registro `HardwareInformation.qwMemorySize`, porque `Win32_VideoController` se queda en 4 GB); la gráfica que cuenta (la dedicada con más memoria); disco libre de cada unidad y el tipo del disco de `C:\Lethes` (SSD o HDD); Windows con su versión y compilación.
- **Semáforo y calidad:** semáforo de la guía (`guia-unreal-paso-a-paso.md` §1.2). Calidad: **alta** con gráfica dedicada de 8 GB o más, 16 GB de memoria y 6 núcleos; **media** con 6–7 GB, o con 8 GB y 4–5 núcleos; **baja** con 4–5 GB o una Intel Arc integrada; **no llega** con cualquier rojo de Windows, núcleos, memoria o gráfica. El disco se avisa aparte, porque se puede liberar. La tabla tiene su prueba: `-ProbarVeredicto` (la pasa la nube con PowerShell 7 en Linux).
- **winget, sin preguntas:**
  - `Git.Git`, `Python.Python.3.13` y `EpicGames.EpicGamesLauncher`.
  - **Visual Studio Community 2026:** prueba `Microsoft.VisualStudio.Community` y, si no existe, `Microsoft.VisualStudio.2026.Community`. **Sin comprobar desde la nube** cuál de los dos es el de la 2026. Lo instala con las cargas *NativeGame*, *NativeDesktop* y *ManagedDesktop*, CMake, ASan, el SDK 10.0.26100 y **MSVC 14.50** (`Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`, el del PC del hermano).
  - Si Visual Studio ya estaba, lo **modifica** con `setup.exe modify … --passive`, elevado.
  - Al final comprueba que existe `VC\Tools\MSVC\14.50.*`.
- **El proyecto:** si `C:\Lethes` no existe, `git clone`. Si existe y está limpio en una rama, `git pull --ff-only`. Si tiene cambios locales o está en una versión suelta, no lo toca. Una carpeta con otra cosa dentro tampoco la toca.
- **Informe y registro:** el informe va en el escritorio (`lethes-portatil.txt`) y, cuando ya hay proyecto, también en `C:\Lethes\build\portatil\informe.txt`. El registro completo queda en `%TEMP%\lethes-instalar.log`. Opciones: `-Carpeta`, `-Rama`, `-SinVisualStudio`, `-SinEpic` y `-Forzar` (instalar aunque diga «no llega»).
- **Probado en la nube:** que PowerShell 7 lo lee sin errores, la tabla de calidades y `-SoloComprobar` sin Windows (todo «desconocido», sin fallar). **Falta probarlo en Windows:** la primera ejecución en el portátil es su prueba. Si algo falla, apúntalo aquí tal cual.

## 1b. ✅ Comprobar el hardware del PC del hermano (lo hace el estudio en la primera sesión en el PC)

> **16-12 (0040 §7):** el PC de trabajo es el **del hermano del director**. El del director no da la talla para Unreal 5 con calidad alta. Todo lo de este documento se hace en el PC del hermano.

> **18-12, datos que mandó el director (captura de Configuración → Sistema → Información):** procesador AMD Ryzen 7 5700X (8 núcleos, 3,4 GHz) 🟢 · RAM 16 GB 🟡 (va justo: editor con calidad baja; Epic recomienda 32) · gráfica AMD Radeon RX 7600 con 8 GB 🟢 · almacenamiento: 348 de 447 GB usados, unos **99 GB libres** 🔴 para los ~300 GB de la guía. **Después:** Windows 11 24H2 (compilación 26100) 🟢; placa base **MSI MPG B550 GAMING PLUS** (dos ranuras M.2, una PCIe 4.0 x4 y otra PCIe 3.0 x4, y seis SATA, según la hoja de MSI); tras limpiar, **180 GB libres**: llega para la primera escena con la instalación mínima. Para el arte hará falta un **SSD NVMe M.2 2280 de 1 TB** (el director lo compra; falta saber qué ranura está libre). **Falta:** tipo del disco actual (NVMe o SATA); lo mide el estudio al conectarse.

Sirve para fijar los objetivos de rendimiento. El director ya dijo que su PC es potente y que el juego puede ser muy exigente (ADR 0014), así que **no tiene que hacer nada**: la primera sesión de Claude Code en ese PC lo mide sola con PowerShell y anota aquí el resultado:

```powershell
Get-CimInstance Win32_OperatingSystem | Select-Object Caption, Version
Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores, NumberOfLogicalProcessors, MaxClockSpeed
Get-CimInstance Win32_PhysicalMemory | Measure-Object -Property Capacity -Sum
Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion
Get-PhysicalDisk | Select-Object FriendlyName, MediaType, Size
Get-Volume | Select-Object DriveLetter, SizeRemaining, Size
```

La memoria de vídeo (VRAM) que da `Win32_VideoController` se queda corta por encima de 4 GB, así que se lee con `dxdiag /t dxdiag.txt` (sección *Display Devices*, *Dedicated Memory*). Con esas cifras se fijan los objetivos de fotogramas por segundo de cada calidad.

Si el director prefiere adelantarlo, puede seguir la opción manual de abajo.

**Opción manual (sin instalar nada):**
1. Pulsa `Windows + R`, escribe `dxdiag` y pulsa Intro. Si pregunta por firmas digitales, di que sí.
2. En la pestaña **Sistema** apunta: *Sistema operativo*, *Procesador* y *Memoria*.
3. En la pestaña **Pantalla** (o **Representación**) apunta: *Nombre* de la tarjeta gráfica y *Memoria de pantalla (VRAM)*.
4. Abre el Explorador de archivos → *Este equipo* y apunta el espacio libre de cada disco y si es SSD (si no lo sabes, no pasa nada).
5. Envíame esos datos (o una captura de las dos pestañas).

**Referencia (para comparar):**

| | Recomendado por Epic para UE 5.x | Lo que recomienda el estudio para este juego (mundo abierto, calidad alta) |
|---|---|---|
| Sistema | Windows 11 | Windows 11 |
| Procesador | 4 núcleos, 2,5 GHz o más | 8 núcleos o más |
| Memoria | 32 GB | 64 GB (32 GB como mínimo) |
| Gráfica | 8 GB de VRAM o más | 12 GB de VRAM o más (gama NVIDIA RTX 4070 / AMD RX 7800 o superior) |
| Disco | — | SSD NVMe con 300 GB libres o más |

Fuente de la columna de Epic: https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine (consultada el 2026-12-08). La columna del estudio es una estimación propia para un mundo abierto grande con Nanite y Lumen; se afinará con mediciones reales.

## 2. ✅ Primera sesión de Unreal (adelantada al viernes 18-12-2026 por la tarde, aviso del director a las 13:25; antes, fin de semana 19–20 en el PC del hermano; 0044 §4)

**Qué es:** la primera sesión de Unreal. Tú (o tu hermano) dejáis el PC preparado y el estudio hace el resto: mide el PC, compila el núcleo, crea el proyecto de Unreal y abre la primera escena de Castrolandín. Calcula 2–4 h de instalaciones (casi todo esperar descargas) y 2–3 h de sesión del estudio.

**Pasos para ti: [`guia-unreal-paso-a-paso.md`](guia-unreal-paso-a-paso.md)** (Xoán, 18-12-2026). Es la guía completa y la única que se mantiene: qué PC sirve (semáforo), el disco (unos 300 GB en SSD; un pen drive no sirve), los cinco programas en orden con «cómo sé que ha ido bien» y «si falla», bajar el proyecto a `C:\Lethes`, conectar la carpeta por Remote Control, qué hace el estudio después y qué hacer si te atascas. Aquí solo queda lo que necesita la sesión del estudio.

**Para la sesión del estudio en el PC (comprobado el 18-12-2026 en Epic y en la documentación de Claude Code):**
- Unreal: la documentación ya es de la **5.9**; Visual Studio 2022 17.14+ o **2026 18.0+** para 5.8 y 5.9. MSVC mínimo 14.44.35211, recomendado **14.50.35723+**; **14.51 no se admite**: con VS 2026 18.10 o posterior hay que añadir el conjunto de herramientas v14.50 LTSC (`Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`; la guía se lo pide al director). Windows SDK 10.0.22621 mínimo, 10.0.26100 recomendado. Ojo con §3.3 (LNK2001/LNK2019): el preset `unreal` debe compilar con el mismo conjunto de herramientas que use UBT; si la versión por defecto es la 14.51, forzar la 14.50 también en CMake.
- Epic recomienda 32 GB de RAM, 8 GB de VRAM y 4 núcleos (12–16 para compilar con soltura); no da cifra de disco. La caché local de datos derivados va por defecto a la carpeta de usuario de C: desde 5.4.
- Python: python.org recomienda ahora el *Python install manager* (`py`, `python`, `pymanager`); el instalador clásico deja de publicarse con la 3.16. `tools/*.py` vale con `python` o `py`.
- Conectar un Windows a una sesión en la nube (Remote Control, «Let cloud sessions use this computer») pide Claude Desktop 19.28495.0+ en x64 y **se está activando poco a poco**; si no sale, plan B `claude remote-control` en `C:\Lethes` (guía §5.3). En Windows los comandos van sin sandbox.

### 2.5 Lo que hará el estudio esa tarde
Medir el PC (§1), compilar el núcleo y sus pruebas con el preset `unreal` y medir su coste (§3.1), compilar y abrir el editor (primera compilación de sombreadores, 20–60 min), primera escena de Castrolandín con gente simulada (§3.2) y apuntar aquí lo que salga. Lo que tiene que hacer el director mientras tanto está en la guía, §6.

### 2.6 También en tu PC, aunque sea menos potente (17-12, a raíz de 0052)
- **Se puede.** En tu PC el estudio puede:
  - conectar el núcleo con Unreal;
  - programar cámara, controles, menús, mapa, zonas y tiempo acelerado;
  - poner a la gente a moverse e importar recursos.

  Todo con la calidad gráfica en «baja». En el PC de tu hermano se quedan el aspecto final y la medición de la fluidez. Lo que se haga en uno llega al otro por GitHub.
- **Antes de nada**, mira los datos de tu PC con los pasos del §1 (procesador, memoria, gráfica con su VRAM y disco libre) y pásaselos al estudio. Con menos de 16 GB de RAM o 4 GB de VRAM, Unreal irá muy justo.
- **Después**, los mismos pasos de [`guia-unreal-paso-a-paso.md`](guia-unreal-paso-a-paso.md) en tu PC. La carpeta puede ser `C:\Lethes` o la que tengas sitio para ella, en un disco con al menos 150 GB libres (Unreal y Visual Studio ocupan mucho).

## 3. ✅ Integrar el núcleo en Unreal: pasos de la sesión del sábado (ADR 0045)

Para la sesión de Claude Code en el PC, no para el director. Todo está escrito en la rama `claude/unreal-esqueleto` (o en `main`, si Breogán ya la ha integrado): proyecto `game/Lethes.uproject`, plugin `game/Plugins/GalSim` (módulos `GalSimCore` y `GalSimRuntime`), módulo de juego `Lethes` con el actor de prueba, y el preset de CMake `unreal`. Lo que la nube ya ha comprobado y lo que no está en 0045, §9 y «Consecuencias». Calcula 1–2 h si no sale nada raro.

> **18-12, primera sesión en el PC del hermano (Breogán, conectado con Remote Control a `C:\Users\javie\Desktop\Lethes`):** Windows 11 Pro (compilación 26300); un solo disco, SSD SATA ADATA SU650 de 447 GB (las dos ranuras M.2 libres para el NVMe nuevo); Git 2.56 y Python 3.13 instalados con winget; **Visual Studio Community 2026 18.13** con las tres cargas de trabajo y **MSVC 14.50** añadido (18.13 trae el 14.52, que Unreal no admite; componente `Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`, instalado con `setup.exe modify … --passive` **elevado**). Proyecto bajado en la versión 1913bdf (visto bueno del director). **Núcleo:** `cmake --preset unreal -T version=14.50` (CMake 4.3.1 de Visual Studio, generador «Visual Studio 18 2026») y `cmake --build --preset unreal` en 2,7 min, sin avisos; `ctest --preset unreal -LE lento` 10/10 (galsim_tests 87 s); `galsim_bench --fundacion --perfil`: **1 569 ns por persona-día** (tope 2 500; agenda 920, comida 221, habilidades 187); `validar_unreal.py` y `validar_datos.py` correctos. **Falta:** instalar Unreal desde el lanzador de Epic (lo hace el director con su sesión) y los pasos 3–4.

> **18-12, noche (23:30–23:55), Unreal en el PC del hermano:** Unreal Engine **5.9.0** instalado por el director (Core Components, plantillas, código fuente del motor y MetaHuman; ≈ 37 GB; sin símbolos ni plataformas). Proyecto en la versión 2fafa43 (visto bueno del director: 45 archivos; de los que obedece Claude Code, solo `.claude/rules/tecnico.md` y la memoria de Antía). Núcleo recompilado. **`Build.bat LethesEditor Win64 Development` a la primera:** 14 acciones, 218 s, sin avisos; UBT elige solo **MSVC 14.50.35717** y el SDK 10.0.26100 (con 14.52 también instalado). `game/Binaries/Win64/GalSimData` no se crea en el editor (`$(TargetOutputDir)` es el del motor): el subsistema lee `../data` del proyecto, como estaba previsto. Editor abierto por primera vez (compila sombreadores). **Primera escena en marcha** como juego aparte, sin crear nivel: `UnrealEditor.exe game\Lethes.uproject /Engine/Maps/Templates/Template_Default -game -windowed -ResX=1600 -ResY=900 -log -ExecCmds="stat fps,stat unit"`; en el registro, `LogGalSim: galsim: founding created in 344 ms (seed 42, data …/Lethes/data)`, sin errores de GalSim. El director lo confirma: «se ven cilindros». **Medida** (19-12, 0:01; juego solo, sin el editor abierto; 1600 × 900; `-ExecCmds="CsvProfile Frames=1800"`, CSV en `game/Saved/Profiling/CSV/`): fotograma medio **5,10 ms (≈ 196 FPS)**, p95 5,71 ms; hilo de juego 3,08 ms, de render 5,87 ms (p95 5,68), GPU 3,85 ms (p95 4,57), RHI 1,35 ms. Es la base sin arte: cilindros y cajas sobre el mapa de plantilla. **Sigue:** nivel propio `Primera` con el relieve (§3.2, §3.5) y fijar con el director el objetivo de FPS.

### 3.1 Comandos, en este orden

Todo desde **Developer PowerShell for VS 2026** (menú Inicio), porque trae el CMake y el compilador del mismo Visual Studio que usará Unreal. Las rutas suponen `C:\Lethes` y Unreal 5.8 en la ruta por defecto. Si el lanzador instaló otra versión, cambia `UE_5.8`.

```powershell
cd C:\Lethes
git fetch; git checkout claude/unreal-esqueleto      # o: git checkout main; git pull
# 1. Núcleo: biblioteca estática Release /MD y sus pruebas (5-10 min)
cmake --preset unreal -T version=14.50   # con Visual Studio 18.10 o más nuevo: el compilador que admite Unreal
cmake --build --preset unreal
ctest --preset unreal -LE lento                     # deben pasar todas, también c_frontend_sequence
python tools\validar_unreal.py                      # descriptores y módulos de game/
# 2. Coste del núcleo en este PC (comparar con la tabla de 0041)
build\unreal\sim\Release\galsim_bench.exe --fundacion --perfil
build\unreal\sim\Release\galsim_bench.exe --castro 1500 --sistemas --years 1 --perfil
# 3. Compilar el editor con el proyecto (la primera vez, 5-15 min)
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" LethesEditor Win64 Development -Project="C:\Lethes\game\Lethes.uproject" -WaitMutex
# 4. Abrir el editor
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Lethes\game\Lethes.uproject"
```

### 3.2 En el editor (la primera escena)
1. **File → New Level → Basic**, y guárdalo como `Content/Maps/Primera`.
2. **Play.** El modo de juego `LethesGameMode` (en `Config/DefaultEngine.ini`) crea el actor `GalSimTestActor` en el origen y coloca la cámara encima. Qué debe verse:
   - arriba a la izquierda, «Castrolandin 300 a. C., dia 80 | manana | 28 personas…» con el coste del núcleo por día;
   - cajas marrones (obras), que crecen con el avance, y cajas claras (viviendas);
   - cilindros grises (en casa), naranjas (en obra) y verdes (fuera, en un anillo de lugares);
   - en *Output Log*, `LogGalSim: galsim: founding created in … ms`.

   Un día dura 12 s: se ven cambiar las franjas y la gente moverse.
3. **Medir:** en la consola (tecla `º` o `` ` ``), `stat fps` y `stat unit`. Apunta los ms del fotograma y los del núcleo que da el texto de pantalla, y fija con el director los fotogramas por segundo objetivo (§1).
4. En **Project Settings → Maps & Modes**, pon `Primera` como *Editor Startup Map* y *Game Default Map*. Sube `game/Config` y `game/Content/Maps` (el `.umap` es binario y pequeño; Git LFS, cuando haya arte).
5. Apunta aquí lo que haya salido y pasa a §3.4.

### 3.3 Errores probables y cómo se arreglan
| Síntoma | Causa | Arreglo |
|---|---|---|
| `cmake --preset unreal`: *could not find any instance of Visual Studio* o *version 6 not supported* | CMake antiguo del PATH, no el de VS 2026 | Usar la Developer PowerShell de VS 2026 (CMake ≥ 3.25). El preset `windows` exige VS 2022: con solo la 2026, usa `unreal` |
| Un aviso nuevo de VS 2026 corta `cmake --build --preset unreal` en las pruebas (`/WX`) | La CI compila con VS 2022 | A Unreal le basta con `cmake --build --preset unreal --target galsim_core`; apunta el aviso para corregirlo en la nube |
| LNK1181 *cannot open input file …galsim_core.lib* | Falta el paso 1 | `cmake --build --preset unreal`; `GalSimCore.Build.cs` avisa con la ruta que busca |
| LNK2038 *mismatch detected for 'RuntimeLibrary'* o *'_ITERATOR_DEBUG_LEVEL'* | Biblioteca construida en Debug o con `/MT` | Reconstruir con el preset `unreal` (Release, `/MD`); nada de `--config Debug` |
| LNK2001/LNK2019 con `__std_…`, o *was created with a newer compiler* | La biblioteca se construyó con un MSVC más nuevo que el que usa UBT | Mira en el log de UBT qué *toolchain* usa. Construye la biblioteca con ese mismo Visual Studio o fuerza en UBT el más nuevo: `%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` → `<WindowsPlatform><CompilerVersion>Latest</CompilerVersion></WindowsPlatform>` |
| Al abrir, *select engine version* o *built with a different engine version* | `EngineAssociation` es `5.8` y hay otra instalada | Elegir la instalada (reescribe el `.uproject`) y aceptar *Rebuild* |
| Error de UHT o del compilador en `GalSimSubsystem` (`IsTickable`, `GetTickableTickType`, `GetTickableGameObjectWorld`) | La firma de `FTickableGameObject` cambió en esta versión | Seguir el mensaje: en versiones nuevas, `IsAllowedToTick()` en lugar de `IsTickable()` |
| Avisos C4668 o C4005 desde `c_api.h` | Avisos de Unreal sobre cabeceras ajenas | Ya van entre `THIRD_PARTY_INCLUDES_START/END`. Si queda alguno, se arregla en `c_api.h` (C11 puro) |
| Texto rojo «GalSim: data/*.json not found» o «galsim: cannot open …» | No encuentra `data/` o la ruta tiene tildes | Ejecutar con `-GalSimData=C:\Lethes\data` y comprobar que `Binaries\Win64\GalSimData` existe (0045 §4). Nada de rutas con tildes |
| Cilindros y cajas sin color | `BasicShapeMaterial` no tiene el parámetro `Color` en esta versión | Solo es estético: abrir el material, ver el nombre del parámetro y cambiarlo en `GalSimTestActor.cpp` |
| No se ve nada | Cámara lejos o nivel vacío sin luz | Usar el nivel *Basic*; F8 para soltar la cámara y buscar el origen |

### 3.4 Después
1. Si la estática no enlaza ni con el mismo Visual Studio, probar la variante DLL de 0045 §3.
2. Medir el coste por fotograma con 28 personas y con un castro grande (`galsim_world_create_castro` con 1 500), y fijar los presupuestos de render con Xoán (§7.4).
3. Evaluar el plugin MCP experimental de UE 5.8, los scripts de Python del editor y los *commandlets*, para automatizar el editor.
4. Sustituir el actor de prueba por la escena de Xoán (relieve de §5, cabañas), sin tocar el subsistema.

### 3.5 💤 (sustituido por la malla de §3.6) El relieve real de Castrolandín como Landscape (Xoán, 18-12-2026; 15 minutos)
El mapa de alturas ya está hecho y en el repositorio: `game/Content/Terreno/castrolandin_1009.png` (16 bits en gris, 1009 × 1009, MDT05 del IGN; las cifras, en el `.json` de al lado). Abarca un cuadrado de **2 016 m de lado** con Castrolandín y Alto do Castro dentro. Lo regenera `tools/unreal/heightmap_castrolandin.py` (en la nube, con los datos de `tools/render/bajar_datos.py`). La API de Python del editor no tiene una función fiable para crear un Landscape desde un archivo, así que la importación es a mano y un script hace el resto. **Para el nivel `Primera` automático, ver §3.6** (malla en vez de Landscape); este Landscape a mano sigue siendo el camino del terreno definitivo.

1. Nivel nuevo vacío (*File → New Level → Empty Open World* o *Basic*; si es *Basic*, borrar el suelo).
2. Modo **Landscape** (Shift+2) → **Manage → New → Import from File** → *Heightmap File*: el PNG de arriba.
3. Rellenar **exactamente**:
   | Campo | Valor |
   |---|---|
   | Location | X **−92000**, Y **−60000**, Z **24500** |
   | Rotation | 0, 0, 0 |
   | Scale | X **200**, Y **200**, Z **100** |
   | Section Size | **63×63 Quads** |
   | Sections Per Component | **2×2 Sections** |
   | Number of Components | **8 × 8** (Overall Resolution 1009 × 1009) |
   Material: ninguno de momento (sale la cuadrícula gris). Pulsar **Import**.
4. Output Log → caja *Cmd* → `py "C:/Users/javie/Desktop/Lethes/tools/unreal/landscape_castrolandin.py"`. Reajusta posición y escala por si acaso, pone dos marcadores con letrero (Castrolandín, Alto do Castro) y comprueba la altura con un rayo vertical.
5. **Qué debe salir:** «Castrolandin terrain: OK», con Castrolandín a unos **24 255 cm** (242,5 m) en X 0, Y 0, y Alto do Castro a unos **26 984 cm** (269,8 m) en X 17 800, Y 81 800 (178 m al este y 818 m al sur). Mirando desde arriba, el norte es −Y (Unreal: +X este, +Y sur): Castrolandín es el cerro pequeño de cima plana del norte y Alto do Castro está 0,8 km al sur. Comparar con `docs/capturas/terreno-unreal-castrolandin.png` (sombreado de la nube con los dos puntos en rojo).

Escala: 1 unidad = 1 cm; 2 m entre vértices; altura = altitud real en cm (rango representable −11 a 501 m, paso de 7,8 mm; el recorte va de 151 a 451 m). Si el script da error en el rayo, quizá falta construir la colisión: guardar el nivel y repetir. **Por comprobar en el PC:** que 5.9 acepta el PNG de 16 bits (si no, usar el `.r16` que da el script con `--out`), los nombres de los campos del asistente y que el script corre sin errores (`HorizTextAligment` y `HitResult.to_tuple()` son de 5.4–5.6).

### 3.6 ✅ Nivel `Primera` con el relieve y la simulación, sin abrir el editor (Antía, 18-12-2026; 15–25 minutos)

**Hecho en el PC el 19-12-2026 (Breogán, conectado por Remote Control, commit 0d78aea):**
- **Compilar:** `Build.bat` de LethesEditor, 0,7 min.
- **Generar el nivel:** `primera.ps1 -SinCompilar -Modo commandlet` acaba en **`PRIMERA: OK`** a la primera, con 2 importaciones: la primera aprende cómo lee el importador el OBJ y la segunda lo corrige.
- **Alturas comprobadas con el MDT05:**
  - la croa de Castrolandín sale a 242,55 m en la malla, 242,40 m en el MDT05 y 243,47 m en el rayo (92 cm de diferencia);
  - Alto do Castro, a 269,80 m en la malla y 270,41 m en el MDT05 (19 cm).
- **El material:** en modo commandlet con `-nullrhi` el material del relieve no compila («this editor has no renderer») y el relieve se queda con el gris por defecto. Volviendo a lanzarlo con `-AllowCommandletRendering` y sin `-nullrhi` compila. `primera.ps1` ya lo hace así en modo commandlet.
- **El juego:** `UnrealEditor.exe game\Lethes.uproject -game -windowed -ResX=1600 -ResY=900 -ExecCmds="stat fps,stat unit,CsvProfile Frames=1800"`.
  - Carga `/Game/Maps/Primera` en 0,09 s y crea la fundación en 154 ms (semilla 42), sin errores de `LogGalSim`.
  - En los 1 800 fotogramas del CSV:

    | | Media | p95 |
    |---|---|---|
    | Fotograma | **4,40 ms** (≈ 227 FPS) | 4,71 ms |
    | Hilo de juego | 2,75 ms | 2,38 ms |
    | Render | 5,33 ms | 4,70 ms |
    | GPU | 3,25 ms | 3,66 ms |

    El objetivo era 30 FPS, es decir 33 ms por fotograma (0074). La pantalla daba 255 FPS, con 59 llamadas de dibujo, 9 424 primitivas y 0,77 GB de VRAM. Las puntas máximas (194 ms) son de la carga.
- **Lo que se ve** (captura de la ventana del juego en el PC: `game\Saved\primera_juego.png`):
  - el cerro y los valles de alrededor con el relieve real, en verde pálido;
  - las 13 casas (cajas) en la croa y las 27 personas (cilindros) de pie en la ladera, ni enterradas ni flotando;
  - el texto de la simulación arriba («Castrolandín 300 a. C., día 82 | mañana | 27 personas, 13 obras abiertas | núcleo 0,24 ms/día»).
- **Para Xoán:** fuera del recorte de 2 × 2 km se ve el horizonte azul, que parece mar. Hace falta un anillo de relieve lejano (o niebla) antes de enseñárselo al director como paisaje.
- Los cambios del editor en `game\Config\DefaultEngine.ini` (ajustes de Android con una clave generada) se guardaron aparte con `git stash` (`lethes-editor-ini-antes-de-primera`) y no se suben.

Rama `claude/unreal-primera`. Un solo script deja hecho el nivel `/Game/Maps/Primera`: sol, cielo (SkyAtmosphere y SkyLight), niebla, el relieve real de Castrolandín y el `GalSimTestActor` en la croa, con la cámara al noroeste mirando al castro. El relieve va como **malla** (StaticMesh de 505 × 505 vértices cada 4 m, 510 048 triángulos) y no como Landscape, porque el Python del editor no crea Landscapes desde un archivo (§3.5); misma escala y mismas coordenadas que el Landscape de §3.5 (1 uu = 1 cm, Z = altitud real, origen en el centro de la croa, +X este, +Y sur), así que se puede cambiar por él más adelante. Los cilindros y las cajas se apoyan en el suelo (un rayo vertical por persona). El nivel y la malla **no se suben** al repositorio (`game/.gitignore`): cada PC los genera con este paso.

**Comandos, en este orden** (PowerShell normal; si Unreal no está en `C:\Program Files\Epic Games\UE_5.9`, añade `-Motor "<carpeta>"` al paso 1):
```powershell
cd C:\Users\javie\Desktop\Lethes
# 1. Compila LethesEditor (cambian GalSimTestActor y los plugins) y crea el nivel sin ventana.
#    Primero como commandlet; si no acaba en OK, repite solo como editor sin pantalla (-nullrhi).
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1
# 2. El juego en el nivel nuevo (ya es el mapa por defecto) y la medida de 1 800 fotogramas
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" game\Lethes.uproject -game -windowed -ResX=1600 -ResY=900 -log -ExecCmds="stat fps,stat unit,CsvProfile Frames=1800"
```
Opciones del paso 1: `-SinCompilar` (si ya compilaste), `-Modo commandlet` o `-Modo editor` (forzar uno), `-Minutos 40` (tope por intento; al pasarlo cierra Unreal a la fuerza).

**Qué buscar:**
- Paso 1: acaba en verde con `PRIMERA: OK nivel /Game/Maps/Primera guardado; relieve 505 x 505 vertices cada 4 m (…); caras comprobadas; colision compleja; GalSimTestActor en Z 24476 cm (croa 24255 cm); rayos: castrolandin ≈24255 cm, alto_do_castro ≈26980 cm` y código de salida 0. Mientras trabaja enseña las líneas `LogPython: Primera: …`. Registro completo: `game\Saved\Logs\Primera_commandlet.log` (o `Primera_editor.log`). Lo normal es que importe la malla una o dos veces: la primera mide cómo lee el OBJ el importador de Unreal (ejes, unidades, cara visible) y, si no es lo supuesto, la segunda la corrige; lo aprendido queda en `game\Saved\Terreno\importador.json` y las siguientes veces importa una sola.
- Paso 2: en `game\Saved\Logs\Lethes.log`, `LoadMap` con `/Game/Maps/Primera` y `LogGalSim: galsim: founding created in … ms`, sin `LogGalSim: Error`. En pantalla: cielo con sol, el cerro de Castrolandín en verde con las laderas pardas, los cilindros de pie sobre la croa (ni enterrados ni flotando) y Alto do Castro al fondo, al sur. El CSV queda en `game\Saved\Profiling\CSV\`: apunta fotograma medio y p95, hilo de juego, render y GPU, para compararlos con los 5,10 ms del mapa de plantilla (§3).

**Si falla:**
| Paso | Síntoma | Qué hacer |
|---|---|---|
| 1 | `PRIMERA: ERROR Build.bat salio con …` | Copia el primer `error C…` del compilador. Si es en `GalSimTestActor.cpp` (`GroundZ`, el rayo al suelo), lo arreglo en la nube. Si dice que no encuentra un plugin (`PythonScriptPlugin`, `EditorScriptingUtilities`, `ProceduralMeshComponent`), quítalo de `game\Lethes.uproject` y avísame |
| 1 | `no existe …UnrealEditor-Cmd.exe` | Unreal en otra carpeta: `-Motor "D:\Epic\UE_5.9"` |
| 1 | `GalSimTestActor not found` | Se saltó la compilación: repite sin `-SinCompilar` |
| 1 | El modo commandlet acaba en ERROR o sin línea PRIMERA y el editor sí en OK | Nada: vale el del editor. Apunta cuál funcionó |
| 1 | `the bounds of the import fit no axis convention` o `still wrong after 3 imports` | El importador movió el pivote o recortó la malla. Mándame las líneas `import N: … bounds` del registro |
| 1 | `the import … produced no StaticMesh` | El importador de OBJ no está o importa en segundo plano. Mándame el registro; alternativa: §3.5 a mano |
| 1 | `caras SIN COMPROBAR` | Sale OK igualmente (el material es de dos caras). Si en el juego el relieve se ve oscuro como iluminado desde abajo, cambia el signo de `"kappa"` en `game\Saved\Terreno\importador.json` y repite con `-SinCompilar` |
| 1 | `colision NINGUNA` o `rayos: … sin impacto` | Sale OK; los cilindros se quedan a la altura de la croa (24 476 cm) en vez de pegarse al suelo. Apúntalo |
| 1 | No acaba nunca | A los 40 min por intento lo corta solo. Mira la última línea de `Primera_*.log` |
| 2 | Arranca en el mapa de plantilla o vacío | Pasa el mapa a mano: `UnrealEditor.exe game\Lethes.uproject /Game/Maps/Primera -game …` |
| 2 | Todo negro o quemado | Exposición automática: espera 2 o 3 s. Si sigue, en la consola `` ` `` escribe `show fog` y `show atmosphere` para ver cuál falla y apúntalo |
| 2 | Cilindros flotando o enterrados | Apunta dónde (croa, anillo de lugares, Alto do Castro) y la línea `rayos:` del paso 1 |

### 3.7 ✅ La comarca hasta el horizonte: relieve lejano alrededor del recorte (Xoán y Antía, 19-12-2026)

**Probado en el PC el 19-12-2026 a las 16:40.** Breogán lo lanzó desde la nube, con el director aprobando cada orden. Se usó el commit 4fa4dea y una sola orden: `primera.ps1 -SinCompilar -Jugar -Relieve ano1 -Modo commandlet -Minutos 6 -SegundosJuego 60`. Tardó 6,9 min.
- **`PRIMERA: OK`:**
  - Relieve del año 1 (sin zanja). La comarca entra como una sola malla de 177 928 triángulos, con las ranuras Tierra y Mar y sin colisión.
  - Niebla 0,004/0,1. Cámara a −10,7°.
  - Rayos: la croa sale a 242,55 m y Alto do Castro a 269,80 m, **0 cm de diferencia con la malla**.
  - La causa del fallo anterior (−5,4 m) era **Nanite**, que la 5.9 enciende al importar. Con Nanite, la colisión se construye sobre una malla simplificada. Ahora se quita antes de poner la colisión.
- **`JUEGO: OK`:** la fundación tarda 168 ms y no hay errores de `LogGalSim`. En 1 800 fotogramas:

  | | Media | p95 |
  |---|---|---|
  | Fotograma | **4,55 ms** (≈ 220 FPS) | 4,91 ms |
  | Hilo de juego | 2,02 ms | — |
  | Render | 5,65 ms | — |
  | GPU | 3,65 ms | 4,00 ms |

  En pantalla, 74 llamadas de dibujo y 4,1 M de primitivas. La comarca y el relieve sin Nanite suman unos 0,15 ms frente a §3.6.
- **Captura:** `game\Saved\Capturas\primera_juego.png`. Se ven los montes de la comarca hasta el horizonte; la franja azul ha desaparecido. El texto de pantalla dice «Castrolandín 300 a. C. (relieve del año 1, reconstrucción)».
- **Antes de la prueba** se recompiló el núcleo para Unreal (preset `unreal`, 0,9 min) con el CMake de Visual Studio: `C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`, porque `cmake` no está en el PATH.


Arregla la franja azul de §3.6: fuera del recorte de 2 × 2 km no había suelo. Rama `claude/relieve-lejano`.
- **La malla `SM_Comarca`** (`tools/unreal/relieve_lejano.py`, solo biblioteca estándar, como el fino): anillos cuadrados alrededor del recorte, cada uno con el doble de paso que el de dentro: 28 m junto al recorte, después 56, 112, 224, 448, 896 y 1 792 m, hasta ±62,7 km. **90 112 vértices y 177 928 triángulos** (tope 200 000), OBJ de unos 10 MB que se genera en cada PC (no se sube).
- **Costura:** el borde interior del primer anillo son los 2 016 vértices del borde del relieve fino, escritos con los mismos números; entre anillos, sin uniones en T. `--comprobar` verifica que cada arista está en dos triángulos salvo el borde fino y el exterior, y con `--fino` que el borde coincide cifra a cifra con el OBJ fino.
- **Datos:** `game/Content/Terreno/comarca_a.png` (25 m, ±4,5 km, MDT25), `comarca_b.png` (100 m, ±21 km, MDT25) y `comarca_c.png` (400 m, ±64 km, MDT200), con `comarca.json`; 730 KB en total. Los rehace `tools/render/bajar_datos.py --out DIR --lejano` y `tools/unreal/heightmap_lejano.py --datos DIR --out game/Content/Terreno`. Junto al recorte, el MDT25 se ajusta al fino (diferencia en el borde: media −0,8 m, máxima 4,2 m; se funde en 400 m).
- **Z:** altitud real menos la caída de la curvatura de la Tierra vista desde la croa con refracción normal: 0 en el recorte, 27 m a 20 km y 230 m a 60 km, para que las sierras lejanas queden a la altura a la que se ven (`--sin-curvatura`, la altitud tal cual).
- **Mar:** los triángulos de mar abierto (ría de Arousa y océano, al oeste-suroeste, que sí se ven desde el castro por el valle del Umia) van en un segundo grupo, `usemtl Mar`; la tierra, en `Tierra`. `--sin-mar` escribe un solo grupo.
- **Vista previa en la nube:** `docs/capturas/render/comarca-sureste.jpg` y `comarca-oeste.jpg` desde la cámara del nivel (al noroeste de la croa, 60 m por encima), con la niebla propuesta; `comarca-*-sin-anillo.jpg`, el nivel de hoy (la franja oscura bajo el horizonte); `comarca-inicio.jpg`, la vista exacta del `PlayerStart` (cabeceo −31°: no llega a verse el horizonte). La hace `tools/render/comarca_previa.py`.

**Para Antía (propuesta; no he tocado `primera_nivel.py`):**
1. `import relieve_lejano as rl`; `import_obj(path)` con el nombre del recurso como parámetro (hoy usa `rc.MESH_NAME` en `destination_name` y en la preferencia de la búsqueda).
2. Tras `import_relief(relief)`, que ya deja la convención del importador: `ring = rl.Ring(relief=relief)`, `ring.write_obj(obj, mapping)` a `game/Saved/Terreno/SM_Comarca.obj` e importarlo como `/Game/Terreno/Relieve/SM_Comarca`. Comprobar `rc.bounds_match(mesh_bounds(mesh), ring.expected_bounds(), 50.0)`; si no, `ERROR` (la convención es la misma del fino, así que no hace falta el bucle de detección). `Ring` tiene `write_obj` y `expected_bounds` con la misma forma que `Relief`.
3. Materiales por ranura: `Tierra` → `M_Relieve`; `Mar` → un `M_Mar` nuevo (color base lineal 0,02 / 0,035 / 0,045, rugosidad 0,25). Si el importador da una sola ranura, `M_Relieve` en todas o escribir con `sea_group=False`.
4. Actor `Lethes_Relieve_Comarca` en el origen, con la etiqueta de siempre y **sin colisión** (`NoCollision`: nadie camina fuera del recorte y los rayos de las personas siguen en el fino). Sin LOD automático ni Nanite: 178 000 triángulos lejanos son poco.
5. Niebla (`ExponentialHeightFog`, el mismo actor a Z 15 000): `fog_density` **0,004** (hoy 0,02 por defecto, demasiado espesa para 60 km), `fog_height_falloff` **0,1** (0,2: más neblina en los valles que en los altos, pero sin cortar), `start_distance` 0, `fog_max_opacity` 1, color de dispersión el gris del cielo en el horizonte (empezar por lineal 0,45 / 0,50 / 0,55 y ajustarlo a ojo hasta que las sierras lejanas se fundan sin banda clara ni oscura), dispersión hacia el sol con exponente 8 desde 2 000 m (`directional_inscattering_start_distance` 200 000) y un color cálido suave. En la vista previa da un 10–18 % de niebla a 2 km, 30–36 % a 5 km, 52 % a 10 km y 90 % a 25 km: un día claro de Galicia con algo de humedad. Si queda corta, antes que más densidad, subir la dispersión de Mie de la `SkyAtmosphere` (de 0,004 a 0,01), que da la bruma azulada por distancia.
6. La línea del veredicto suma `comarca N triangulos`. Coste: unos 3 s de Python y una importación más.

**Integrado por Antía (19-12, rama `claude/unreal-comarca`), probado solo con el Unreal falso de la nube:**
- `primera_nivel.py` escribe `SM_Comarca.obj` con la convención que acaba de confirmar el relieve fino y lo importa **una vez** como `/Game/Terreno/Relieve/SM_Comarca`; comprueba que sus límites son los del anillo (±50 cm) y, si no, el veredicto es ERROR, pero el nivel se guarda igual con el relieve fino.
- Ranuras: la que se llama `Mar` (o `Mar_1`, `M_Mar`…) recibe `M_Mar` (nuevo: color lineal 0,02 / 0,035 / 0,045, rugosidad 0,25, a dos caras); las demás, `M_Relieve`. Si el importador da nombres genéricos, la segunda es el mar (el OBJ escribe primero la tierra); si da una sola ranura, todo con `M_Relieve` y lo dice el veredicto.
- Actor `Lethes_Relieve_Comarca` **sin colisión** (componente y perfil `NoCollision`; el recurso, sin colisión compleja).
- Niebla de Xoán: densidad 0,004, caída con la altura 0,1, inicio 0, opacidad máxima 1, dispersión gris 0,45 / 0,50 / 0,55, hacia el sol exponente 8 desde 2 km con un cálido suave (0,25 / 0,20 / 0,13). Los nombres de 5.x y los viejos (`…_luminance` y `…_color`), los dos probados.
- **Cámara de inicio:** 212 m al noroeste de la croa y 40 m por encima, mirando a la croa: **10,7° hacia abajo** (antes, 31°), así que el horizonte entra en el primer fotograma; el rayo hasta la croa pasa al menos 12 m por encima del suelo (medido con el MDT05). Lo hacen a la vez el `PlayerStart` y el `GalSimTestActor` (`ViewerOffsetCm`, nuevo).
- **El relieve de hoy (condición de Iria, `demo-unreal.md` §12, R1–R2):** el texto de pantalla dice ahora «Castrolandin 300 a. C. **(relieve actual)**, dia …», porque el relieve fino es el MDT05 de hoy, con el parapeto y los fosos acabados y las pistas modernas. Es la propiedad `ReliefNote` del actor: cuando llegue el relieve del año 1, se vacía. Cada captura que se enseñe lleva además en el pie «relieve actual (MDT05), no el del 300 a. C.».
- `primera.ps1 -Jugar`: tras el OK abre el juego, mide 1 800 fotogramas, hace la captura con el texto de pantalla a los 20 s de la fundación y **se cierra solo** a los 120 s (`-LethesCaptura` y `-LethesSalir`, nuevos en el actor), y escribe medias y p95 del CSV. Así toda la sesión es una sola orden.

**En el PC: una sola orden** (PowerShell, en `C:\Users\javie\Desktop\Lethes`, tras `git pull` de la rama o de `main`; compila porque cambia el `GalSimTestActor`; 10–25 minutos):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Jugar
```
Si ya está compilado: añade `-SinCompilar`. Para mirar más tiempo antes de que se cierre: `-SegundosJuego 300`.

**Qué buscar:**
- La línea verde `PRIMERA: OK … colision compleja; comarca 177928 triangulos (ranuras Tierra/Mar, mar en 1; sin colision); niebla 0.004/0.1; camara -10.7 grados; GalSimTestActor en Z 24476 cm …`.
- Después, `Mapa: Primera; fundacion: founding created in … ms; errores de LogGalSim: 0`, las cuatro líneas `FrameTime`, `GameThreadTime`, `RenderThreadTime` y `GPUTime` con media y p95 y `JUEGO: OK`. La comarca no debería sumar más de 0,3 ms al fotograma de §3.6 (4,40 ms de media, 4,71 de p95).
- La captura `game\Saved\Capturas\primera_juego.png`: suelo hasta el horizonte en todas direcciones, sin franja azul ni rendija en el borde del recorte (a 1–1,8 km de la croa); al oeste-suroeste, el valle del Umia hasta la ría y el mar, casi borrados por la bruma; al sureste, los montes de 450–600 m a 2–4 km; y arriba, el texto con «(relieve actual)».

**Si falla:**
| Síntoma | Qué hacer |
|---|---|
| `PRIMERA: ERROR comarca: the import does not have the bounds of the ring` | El importador movió el pivote del anillo. Mándame las dos líneas `comarca: … bounds` del registro |
| `comarca … (una ranura (mar con M_Relieve); …)` | Sale OK; el mar se ve verde a lo lejos. Mándame la línea `comarca: material slots` y lo arreglo con `sea_group=False` o con otro material |
| `niebla A MEDIAS (n de 8)` o `niebla POR DEFECTO` | Sale OK; mándame las líneas `fog: cannot set …` (cambió el nombre de alguna propiedad en la 5.9) |
| Franja oscura o rendija en el borde del recorte | Apunta en qué dirección; la costura es exacta en el archivo, así que sería del importador (soldar vértices) |
| `JUEGO: ERROR` con `Mapa: NO ES Primera` | El mapa por defecto cambió: repite con el paso 2 de §3.6 a mano |
| Sin CSV o sin captura | Apunta los FPS que se vieron en pantalla; repite con `-SinCompilar -SegundosJuego 300` |
| La cámara mira al cielo o se mete en el monte | Apunta lo que se ve; el ángulo sale de `ViewerOffsetCm` del actor |

**Prueba en el PC del 19-12 (cfac934, `-Relieve ano1`): ERROR, y arreglo de Antía (rama `claude/unreal-comarca-arreglo`).**
- **Lo que pasó:** el relieve fino se importó bien a la primera, pero el veredicto fue ERROR por dos cosas:
  - la comarca salió partida en dos mallas, `Tierra` y `Mar`, y el script solo miró `Tierra`;
  - los rayos chocaron 5,4 m por debajo del relieve en la croa y 3 m en Alto do Castro.
- **Causa de las dos mallas (confirmada):** el importador de la 5.9 hace una malla por cada grupo `g` del OBJ. Los límites de `Tierra` del registro son, al centímetro, los de los triángulos de tierra del anillo (Z mínima −42 018 cm); lo más bajo (−52 188 cm) es el mar. El Unreal falso de la nube reproduce el registro del PC byte a byte (10 708 052 bytes, mismos límites).
- **Causa de los rayos (probable, por confirmar en el PC):**
  - No es la comarca: con el ERROR de los límites su actor no llegó a ponerse, y el anillo tiene el hueco (0 triángulos sobre la croa y sobre Alto do Castro).
  - El rayo dio, por tanto, en la colisión del propio relieve fino, que no coincide con su malla. Ya pasaba en la prueba de §3.6: +92 cm entonces y −540 cm ahora.
  - Lo más probable es Nanite, que la 5.9 enciende al importar: con Nanite, la colisión compleja se hace con la malla simplificada de respaldo, que rebaja las cimas.
- **Arreglo:**
  - El OBJ de la comarca ya no lleva grupos `g`, solo `usemtl`: una sola malla con dos ranuras.
  - Si aun así sale partida, se usan todas las mallas: cada una con su actor sin colisión, `Mar` entera con `M_Mar`, y los límites se comprueban sobre la unión.
  - Nanite apagado en `SM_Castrolandin` y en la comarca, antes de poner la colisión.
  - Cada rayo dice en el registro qué actor, componente y malla tocó.
  - Si la comarca conserva la colisión, el veredicto es ERROR.
- **Probado con el Unreal falso**, ampliado con lo del PC (mallas por `g` o por `usemtl`, Nanite encendido de serie con la colisión 5,4 m más baja, Nanite que no se deja apagar, una malla vieja con colisión debajo, el anillo sin hueco y la colisión que no se quita). Resultados:
  - el código viejo da el ERROR del PC;
  - el nuevo da OK en todos los casos salvo dos, que dan ERROR y dicen por qué: Nanite que no se apaga y colisión que no se quita.

**En el PC: una sola orden** (PowerShell, en `C:\Users\javie\Desktop\Lethes`, con la rama `claude/unreal-comarca-arreglo` ya bajada; solo cambia Python, así que no compila; unos 6 minutos):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -SinCompilar -Jugar -Relieve ano1 -Modo commandlet -Minutos 6 -SegundosJuego 60
```
**Qué buscar** en `game\Saved\Logs\Primera_commandlet.log`:
- `Primera: SM_Castrolandin: Nanite ON after the import`. Si dice `off`, Nanite no era la causa: entonces mira la línea de los rayos.
- `Primera: comarca: 1 mesh(es), bounds …, expected …`, con las dos ternas iguales; o bien `2 mesh(es)`, si el importador también parte por `usemtl` (vale igual).
- `Primera: castrolandin: ray … (diff …), hit Lethes_Relieve_Castrolandin / … / SM_Castrolandin`, con la diferencia por debajo de 100 cm. Si el rayo da en otro actor, su nombre dice cuál sobra.
- La línea verde, `PRIMERA: OK … colision compleja (Nanite quitado); comarca 177928 triangulos (ranuras Tierra/Mar, mar en 1; sin colision) …`, y después `JUEGO: OK` con el tiempo de fotograma. Sin Nanite, el relieve fino son 510 000 triángulos normales; en §3.6 el fotograma era de 4,40 ms. Si sube más de 1 ms, apúntalo.
- En `/Game/Terreno/Relieve` quedan `Tierra` y `Mar` de esta prueba. No estorban (ningún actor los usa) y se pueden borrar a mano cuando se quiera.

### 3.8 ✅ (resuelto con la sesión del PC, §0) Que el PC no pida permiso por cada orden del estudio (el director, 2 minutos; 19-12-2026)
El director dio permiso para todo el 19-12 («os doy todos los permisos, no necesitáis que apruebe nada»). El PC no deja que la sesión de la nube cambie sus ajustes de Claude Code, así que este archivo tiene que crearlo el director en el PC:
1. Abre el **Bloc de notas**.
2. Pega este texto tal cual:
   ```json
   {
     "permissions": {
       "allow": ["PowerShell", "Bash", "Read", "Edit", "Write", "Glob", "Grep"]
     }
   }
   ```
3. Elige **Archivo → Guardar como**.
   - En «Tipo», elige **Todos los archivos (\*.\*)**.
   - En «Codificación», elige **UTF-8**.
   - En «Nombre», escribe: `C:\Users\javie\Desktop\Lethes\.claude\settings.local.json`
4. Cierra la sesión de Remote Control del PC y vuelve a abrirla, para que lea el archivo.

Con este archivo, el estudio puede ejecutar cualquier orden en la carpeta Lethes sin preguntar. El archivo no se sube a GitHub, porque ya está en `.git/info/exclude` del PC. Para volver a aprobar cada orden, basta con borrarlo.

**Resultado (19-12, 14:20):**
- **Lo que se probó, por orden:**
  - el archivo `settings.local.json` en Lethes;
  - el modo «Aceptar ediciones» en la conversación («Auto» no está disponible en esta cuenta);
  - el mismo archivo en `C:\Users\javie\.claude\settings.json`;
  - aceptar los dos archivos con `claude apply-project-settings`. Se usó el `claude-2.1.353-win32-x64.exe` que dejó el instalador en `~\.claude\downloads`, porque la instalación no terminó. Las flechas solo funcionaron con el teclado en pantalla (Windows + Ctrl + O).
- **Lo que pasó:** el PC sigue pidiendo «Permitir una vez» para cada orden que llega desde la nube.
- **Decisión:** se deja así. El estudio junta el trabajo de cada sesión de PC en pocos scripts y avisa antes al director. Si una versión nueva de Claude lo cambia, se vuelve a probar.

**En la nube (19-12, tarde):** el director pide que el estudio no le pida permiso. Se añade al repositorio `.claude/settings.json` con `allow` para Bash, lectura, edición, escritura, búsquedas y web, y `deny` para el force-push y los borrados peligrosos (commit f5dc227). Lo leen las sesiones en la nube de este repositorio y sus subagentes. En el PC, las órdenes que llegan desde la nube siguen pidiendo «Permitir una vez»: el PC pide aceptar cada archivo de ajustes nuevo con `claude apply-project-settings`, y ni aun aceptado dejó de preguntar.

**Que el PC no se suspenda:** hecho por el estudio el 19-12 con `powercfg /change standby-timeout-ac 0`: enchufado ya no se suspende nunca (antes, a los 15 min). La pantalla se sigue apagando a los 5 min, y eso no para el PC. Para volver a lo de antes: `powercfg /change standby-timeout-ac 15`. Sí hay que dejar abierta la aplicación de Claude con Remote Control.

### 3.9 ✅ El relieve del año 1 en `Primera` (probado el 19-12 con §3.7) (Xoán, 19-12-2026; rama `claude/relieve-ano-1`; la misma orden de §3.7 con una opción)

Condición de Iria para U1 (`demo-unreal.md` §12, R1 y R2): el relieve fino es el de hoy, con las defensas acabadas y las pistas modernas. `tools/unreal/relieve_ano1.py` escribe la versión del 300 a. C. como una diferencia sobre el mapa de alturas (`game/Content/Terreno/castrolandin_1009_ano1.png`, 108 KB): la hondonada del este (probablemente el pequeño foso de Ayán), el hombro del parapeto y el rellano del sur rellenados y las pistas suavizadas, **sin zanja** (revisión de Iria del 19-12: el recinto es la obra del capítulo 4; la zanja, solo con `--zanja`). Todo es reconstrucción: `docs/arte/relieve-ano-1.md`. El borde del recorte no cambia, así que la comarca sigue cosida.

**Hecho y probado con el Unreal falso de la nube:**
- `primera_nivel.py` lee la variable `LETHES_RELIEVE` (`actual` por defecto, o `ano1`; otro valor da ERROR), construye `SM_Castrolandin` con ese relieve y pone en el `ReliefNote` del actor «relieve actual» o «relieve del año 1, reconstrucción» (no hace falta compilar: es una propiedad que ya existe). La línea del veredicto dice qué relieve lleva: `PRIMERA: OK … relieve ano1, 505 x 505 …`.
- `primera.ps1 -Relieve ano1` pone esa variable. Sin la opción, todo sigue como en §3.7.
- La malla conserva su nombre: el nivel lleva el relieve de la última vez que se construyó.

**En el PC** (PowerShell, en `C:\Users\javie\Desktop\Lethes`, tras `git pull` de la rama):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -SinCompilar -Relieve ano1 -Jugar
```
**Qué buscar:** la línea verde con `relieve ano1`; en la captura, el texto «Castrolandin 300 a. C. (relieve del año 1, reconstrucción)». Desde la cámara de inicio el cambio casi no se ve (está al este, detrás de la croa). Para comparar, la misma orden con `-Relieve actual`.

**Para Antía (propuesta, no hecha):** si U1 necesita los dos relieves a la vez (por ejemplo, para un botón de «antes y ahora» del códice), dos recursos, `SM_Castrolandin` y `SM_Castrolandin_Ano1`, en lugar de sustituir el mismo. Para el capítulo 4, una pieza propia para la zanja abierta: con vértices cada 4 m se lee como un bulto.

### 3.10 ⏳ El primer vuelo con sonido: lechos del tiempo (U1a; Uxía, 19-12-2026; rama `claude/sonido-u1a`; la misma orden de §3.9 con una opción)

Cuatro lechos de 2 minutos en bucle, uno por tiempo del núcleo (calma, viento, orballo, lluvia; el temporal son lluvia y viento juntos), y ocho sueltos (petirrojo, cárabo, trueno) para cuando Unreal siga el tiempo del día. Están en `docs/audio/u1a/` (Ogg Vorbis, 6,8 MB); qué es cada uno, con su licencia, en `docs/audio/README.md` y `sonido.md` §17.

**Hecho y probado con el Unreal falso de la nube:** `primera_nivel.py` llama a `tools/unreal/sonido_primera.py`, que importa los `.ogg` a `/Game/Sonido/U1a` (los lechos en bucle; no se suben, como el relieve) y pone en `Primera` un AmbientSound sin posición por lecho, con el volumen del tiempo que diga `-Tiempo`. Si el sonido falla, el nivel se guarda igual y la línea verde dice `sonido NO (motivo)`.

**En el PC** (PowerShell, en `C:\Users\javie\Desktop\Lethes`, tras `git pull`), una sola orden:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -SinCompilar -Relieve ano1 -Tiempo lluvia -Jugar
```
**Qué buscar:** en la línea verde, `sonido lluvia (4 lechos, 4 en bucle, 8 sueltos)`. Con auriculares, mientras dura el juego (120 s), la lluvia sin cortes al dar la vuelta el bucle (a los 2 minutos; con `-SegundosJuego 150` se oye la vuelta). Para comparar, otra sesión con `-Tiempo calma`, `viento` u `orballo` o `temporal`.

**Riesgos que solo se ven en el PC:** que este Unreal no importe `.ogg` (Unreal 5 lo hace; si no, la línea lo dice y se pasan a WAV en la nube); que la importación falle por el `-nosound` del editor sin ventana (entonces, `-Modo editor`); que no quede en bucle (dice `0 en bucle`: el lecho calla a los 2 minutos). Todavía **no sigue el tiempo del núcleo**: eso necesita el tiempo del día en la interfaz C y un componente que funda los lechos (`sonido.md` §17.4, para Antía, en U1). **Actualización (Antía, 19-12, `claude/unreal-u1a`):** ya lo sigue; en el portátil se prueba con §3.11, y `-Tiempo` pasa a fijar un lecho solo para escuchar (por defecto, `nucleo`).

### 3.11 ⏳ El portátil en modo portátil y la primera medida en el PC del hermano, con el sonido que sigue al tiempo del núcleo (U1a; Antía, 19-12-2026, rama `claude/unreal-u1a`; modo portátil, 25-12-2026, decisión 0090, rama `claude/unreal-portatil`)

**Antes:**
- el hardware (§1), para saber qué tarjeta hay;
- la instalación de §2–§3: Unreal, Visual Studio y la biblioteca del núcleo con `cmake --preset unreal && cmake --build --preset unreal`.

La biblioteca hay que **recompilarla**: la interfaz C trae una función nueva, `galsim_world_weather`. Sin ella, el editor no enlaza (error LNK2019).

**El portátil del director (`LAPTOP-EL4OODVA`, Iris Xe; decisión 0090): modo portátil.** Ahí no se mide la fluidez ni se juzga el aspecto, solo que la lógica funcione en Unreal. `-Portatil` es la calidad baja y, además, DirectX 11, 1280 × 720, Nanite apagado, texturas a la mitad y sombras sencillas (ADR 0045, «El modo portátil»).

**La primera orden en el portátil** (PowerShell, en la carpeta Lethes, tras `git pull`, **enchufado a la corriente**). Compila el editor con 4 procesos a la vez, rehace `Primera` con el relieve del año 1 y abre el juego en modo portátil:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Portatil -Relieve ano1 -Jugar -Minutos 120 -SegundosJuego 300
```
- **La primera vez tarda mucho** (puede ser más de una hora): Unreal compila los sombreadores de DirectX 11 al rehacer el nivel y otra vez al abrir el juego, y la Iris Xe y el i7-1355U van despacio. Por eso `-Minutos 120` y `-SegundosJuego 300`. No es un cuelgue mientras el registro siga creciendo y el Administrador de tareas muestre `ShaderCompileWorker` trabajando. Las veces siguientes van mucho más rápido (la caché queda en `game\DerivedDataCache`).
- Si 1280 × 720 se ve demasiado grande o demasiado lenta: `-ResX 1024 -ResY 576`.
- Para repetir sin recompilar ni rehacer el nivel, se abre solo el juego con la misma orden y `-SinCompilar`.

**Compilar el editor con 16 GB.** Cada compilador puede ocupar de 1 a 2 GB. `-Portatil` le pasa a Build.bat `-MaxParallelActions=4` (`-Procesos 3` si aun así se queda sin memoria; `-Procesos 6` si va sobrado). Al compilar desde Visual Studio o desde el editor no pasa por `primera.ps1`; para que también valga ahí, se crea `%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` con:
```xml
<?xml version="1.0" encoding="utf-8" ?>
<Configuration xmlns="https://www.unrealengine.com/BuildConfiguration">
  <BuildConfiguration>
    <MaxParallelActions>4</MaxParallelActions>
  </BuildConfiguration>
</Configuration>
```
Si al compilar los sombreadores el portátil se queda sin memoria (todo se para o Windows avisa), se dejan más hilos libres (menos `ShaderCompileWorker` a la vez). En `%LOCALAPPDATA%\UnrealEngine\<versión>\Saved\Config\WindowsEditor\Engine.ini` (es del usuario, no se sube) se añade
```ini
[DevOptions.Shaders]
NumUnusedShaderCompilingThreads=6
```
**Abrir el editor a mano en el portátil**: siempre con DirectX 11, `UnrealEditor.exe C:\Lethes\game\Lethes.uproject -dx11` (un acceso directo con esa línea).

**Qué buscar en la salida del modo portátil:**
1. **`Modo portatil (0090): calidad baja, DirectX 11, 1280x720, …`** al empezar el juego, y `1/2 Compilando LethesEditor (Build.bat, modo portatil, 4 procesos a la vez)`.
2. **`RHI: DirectX 11`** (en gris). Si dice `DirectX 12` (en amarillo), `-dx11` no entró: mira en `game\Saved\Logs\Primera_juego.log` las líneas con `D3D1`. Con DirectX 11, `Tarjeta:` dice `Chosen D3D11 Adapter … Iris(R) Xe`.
3. **`Portatil: … r.Nanite = "0" … LastSetBy: Console`**, y lo mismo para `r.Streaming.PoolSize = "512"`, `r.Streaming.MipBias = "1"`, `r.Shadow.MaxResolution = "1024"`, `r.Shadow.CSM.MaxCascades = "2"` y los de la calidad baja (punto 2 de abajo).
4. **`JUEGO: OK`**, con `Mapa: Primera` y `fundacion: founding created in …`: la lógica funciona. Las cifras de tiempo se apuntan, pero no se juzgan (0090).
5. Si se rehace el terreno (`terreno.ps1`, §3.15), la línea `TERRENO: OK` dice `sin Nanite: N con Nanite (malla de reserva), M sin LOD (…)`: lo que lleva Nanite se ve en el portátil con su malla de reserva, más tosca, y lo que no tiene LOD pesa más de lo debido. Es para Xoán, no un error.

**Riesgos que solo se ven en el portátil:** que el *commandlet* con `-dx11` no compile el material del relieve (entonces, `-Modo editor`, sin gráficos); que la Iris Xe no arranque ni con DirectX 11 (se apunta el error del registro); que 2 GB no lleguen y salgan avisos de `Texture streaming pool over budget` (entonces, `r.Streaming.PoolSize` más bajo en `primera.ps1`, para Antía).

**¿Caben las texturas en los 512 MB del modo portátil? Sí, con margen (Xoán, 25-12; `tools/render/presupuesto_vista.py`).** Hoy el proyecto solo trae texturas pequeñas (capas del suelo, huellas, carteles de las matas, solares: menos de 60 MB); la interfaz y los retratos (unos 36 MB) no cuentan en la reserva porque no se transmiten por partes. Lo que pesará son los juegos de biblioteca (color, normal y rugosidad) que se pongan en el PC: unos 16 propios a la vista, 7 del suelo y unos 20 de las plantas de Fab. Con `r.Streaming.MipBias 1` y 1280 × 720, la vista del gestor pide unos **70 MB** y la de Una vida unos **275 MB**; en alta a 1080p sin rebaja, cerca de 1,1 GB (para la RX 7600, bien). **Lo que hay que vigilar** es U4: las caras MetaHuman pueden sumar 100–200 MB de cerca. Si entonces sale `Texture streaming pool over budget` en el portátil, se baja **solo en `-Portatil`** y en este orden: `r.Streaming.MipBias 2`; `r.SkeletalMeshLODBias 1` (las caras y el ganado un LOD más lejos); y, si aún no cabe, un perfil de dispositivo del portátil con `MaxLODSize` 1024 para los grupos World, WorldNormalMap, Foliage y Character. Nada se rebaja en las texturas originales (0090 §3).

**En el PC del hermano (RX 7600; sin `-Portatil`).** La medida de verdad, en baja y, si cumple, en media y en alta:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar
```
Si sale bien y el p95 de `FrameTime` es de 33,3 ms o menos, repite en media sin recompilar ni rehacer el nivel:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -SinCompilar -Relieve ano1 -Calidad media -Jugar
```
Se queda la calidad más alta que cumpla 0074 (p95 ≤ 33,3 ms). Si baja no cumple, se apuntan las cifras tal cual y lo decide el estudio.

**Qué buscar en la salida (las dos máquinas):**
1. **`Tarjeta:`**
   - En el PC del hermano, la Radeon RX 7600. En el portátil del director solo hay la Iris Xe: ahí es lo esperado.
   - En un equipo con dos tarjetas, tiene que ser la dedicada (NVIDIA o AMD), no la integrada (Intel UHD o Iris Xe).
   - Si sale la Intel en un portátil con dos tarjetas: *Configuración → Sistema → Pantalla → Gráficos*, añadir `UnrealEditor.exe` con «Alto rendimiento» y repetir.
   - Siempre enchufado a la corriente: con batería, la gráfica va más lenta.
2. **`Calidad baja: r.ScreenPercentage = "50" … LastSetBy: Console`** (y lo mismo para `r.DynamicGlobalIlluminationMethod`, `r.VolumetricFog` y `r.Shadow.Virtual.Enable`, a 0). Si dice otra cosa, `-ExecCmds` no se aplicó y la medida no vale.
3. **Cifras:**
   - `FrameTime`, `GameThreadTime`, `RenderThreadTime` y `GPUTime`, con su media y su p95.
   - Si `GPUTime` ≈ `FrameTime`, manda la gráfica: bajar calidad sirve.
   - Si manda `GameThreadTime`, el cuello es la CPU: se apunta para Antía.
   - El CSV queda como `game\Saved\Profiling\Primera_baja_<fecha>.csv` y la captura como `game\Saved\Capturas\primera_juego_baja.png`.
4. **`Sonido: Lethes sound: 4 of 4 beds, 3+2+3 one-shots, forced bed -1`:** los cuatro lechos y los ocho sueltos encontrados. Si dice 0 lechos, `sonido_primera.py` no los puso: mira la línea verde de `PRIMERA`.
5. **Con auriculares:**
   - la segunda línea de texto de la pantalla dice el tiempo de la franja y el lecho que suena (`Tiempo: lluvia, viento | lecho lluvia_viento`);
   - al cambiar el tiempo, el lecho se funde en unos 10 s, sin cortes ni silencios;
   - de día y en calma, algún petirrojo cada 20–60 s; en la velada y en calma, el cárabo; con temporal, truenos;
   - para oír un estado fijo: `-Tiempo lluvia` (o calma, viento, orballo, temporal).

**Riesgos que solo se ven aquí:**
- **Que un lecho bajado a 0 se pare** y no vuelva al subir. Pasaría con la virtualización de Unreal: el lecho no vuelve tras un cambio de tiempo, y la línea de la pantalla dice un lecho que no se oye.
- **Que los sueltos suenen en el centro** y no a un lado.
- **Que el portátil no llegue ni en baja.** Entonces se prueba `-ResX`/`-ResY` más pequeños (hoy 1600×900) y se apunta.

### 3.12 ⏳ Por compilar en el PC: los bloques 1 y 2 de la interfaz C en Unreal (decisión 0081; Antía, 20-12-2026; rama `claude/unreal-nube-api`)

**Qué es:** Unreal ya lee cada día el mundo (leñera, montón, casas con su rebaño, monte) y el estado de cada persona (cansancio, hambre, frío, mojada, salud, heridas, quién cuida a cada niño, oficios). Lo ha escrito la nube sin poder compilarlo (ADR 0045, «Ampliación de la decisión 0081»).

**Antes:** la instalación de §1 y §3.1. La biblioteca del núcleo **hay que recompilarla**, porque la interfaz C trae funciones nuevas; sin ellas, el editor no enlaza (LNK2019).

**Órdenes** (PowerShell, en `C:\Lethes`, tras `git pull`):
```powershell
cmake --preset unreal -T version=14.50
cmake --build --preset unreal
ctest --preset unreal -LE lento            # c_api_smoke y c_frontend_sequence, sobre todo
python tools\validar_unreal.py
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar
```
(`primera.ps1` compila `LethesEditor`, porque cambian `GalSimTypes.h`, `GalSimWorker` y el subsistema.)

**Qué mirar:**
1. **Compila sin avisos.** Los fallos más probables:
   - `int64` en un `UPROPERTY` de Blueprint (`FGalSimHouse::AcornsKcal`). Si UHT lo rechaza, se cambia a `float` en kcal/1000.
   - El nombre `Cold`, repetido como miembro y como enum, o cualquier aviso de sombra (C4456/C4458). Se cambia el nombre y se apunta aquí.
2. **En el registro, sin errores de `LogGalSim`.** En la línea de pantalla, el coste de leer la foto (`read … ms`) por debajo de 1 ms. En la nube, leer un año entero con los bloques cuesta 0,37 s en debug: ≈ 1 ms por día con todo.
3. **Con el depurador o un `UE_LOG` temporal en `PublishBlocks`:** 6–8 casas, unos 38 nodos del monte y 14 sitios. Cada persona lleva 3 `Minders`, 2 `Sites` y 15 `Skills` o más.
4. Apunta el resultado aquí (cifras y el registro), en una rama `claude/pc-bloques`.

### 3.13 ⏳ Las cabañas del año 1 en Unreal, por probar en el PC (U1; Xoán, 20-12-2026; rama `claude/xoan-unreal-nube`, decisión 0081)

Las cabañas del núcleo y las piezas del campamento, hechas en la nube con Blender (`tools/render/cabanas_juego.py`) y subidas como FBX a `game/Fuentes/Cabanas/` (72 archivos, 4,7 MB; fuera de `Content/` para que el editor no las importe solo). Cada pieza tiene tres LOD, está en centímetros y lleva un material por superficie (madera, corteza, varas, barro, cubierta, piedra, tierra, ramaje) que luego se cambia por los de biblioteca sin tocar la malla. La vivienda va en capas (postes, entramado, cubierta, barro, puerta, hogar): el juego enseña cada una cuando el núcleo da su tarea por hecha. Vistas de comprobación: `docs/capturas/render/cabanas-juego.jpg` y `cabanas-juego-piezas.jpg`.

**Probado en la nube:** el script de Blender vuelve a leer cada FBX (unidad = 1 cm, caja y triángulos iguales a los del manifiesto; `cabanas_juego.py --comprobar`), y el de Unreal pasa entero con un Unreal falso. **No se ha probado con Unreal de verdad.**

**En el PC** (PowerShell, en la carpeta Lethes, tras `git pull` de la rama; no hace falta compilar):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
```
**Qué buscar:** la línea verde `CABANAS: OK 24 piezas en /Game/Castro/Cabanas …`. En el editor, `Content/Castro/Cabanas`: abrir `SM_Vivienda_D4_Barro` y `SM_Vivienda_D4_Cubierta` y comprobar que la puerta mira a +X, que hay 3 LOD y que cada slot tiene su `MI_<slot>`. En `MI_barro`, bajar `Avance` a 0,5: tiene que desaparecer la mitad de la pared, empezando por la izquierda de la puerta.

**Riesgos que solo se ven aquí:**
- que la caja no cuadre en Y (la línea lo dice: «la Y sale sin invertir»): la puerta quedaría al revés y hay que darle la vuelta en la importación;
- que `set_lod_from_static_mesh` no exista en esta versión (la línea lo dice; entonces se importan los LOD a mano o se prueba el grupo de LOD del FBX);
- que el editor genere los UV de luz encima de `UV_Avance` (tiene que crearlos en el canal 2).

**Para Antía en Unreal (Iria y Roi, 20-12):**
- Los solares de P319 ya no son la rejilla de 4 × 7 en los datos (P1274: 18 movidos, ninguno quitado), pero en pantalla conviene además **desordenar un poco y girar** cada cabaña (la puerta, hacia donde caiga, nunca todas iguales), sin salirse de su círculo.
- Las lindes de las parcelas de Alto do Castro (`data/lugares_terreno.json`, tipo `parcela`) son **taludes bajos de tierra con hierba** (0,3–0,8 m, en el lado de abajo), nunca bancales de muro: una pieza propia o un retoque del relieve, cuando se pongan.
- La puerta de una cabaña da a +X en la malla.

**Siguiente (Xoán y Antía):** cambiar los `MI_<slot>` por materiales de biblioteca (Megascans o Poly Haven: barro, madera, brezo; licencia en `licencias.md`) y sacar capturas automáticas de cada pieza en tres luces (`demo-unreal.md` §4.6, 2).
### 3.14 ⏳ Las matas del monte de reserva en Unreal, por probar en el PC (U1; Xoán, 21-12-2026; rama `claude/xoan-vegetacion`)

la misma orden importa también `game/Fuentes/Vegetacion` (tojo, xesta y brezo; alta, pastada y quemada) a `/Game/Castro/Vegetacion`; los materiales pasan a `/Game/Castro/Materiales`. Qué mirar: la línea verde con 33 piezas; en `SM_Tojo_Alta`, 3 LOD, el último con las tres tarjetas y `MI_Tojo_Alta_Impostor`; bajar `Avance` de `MI_flor_tojo` a 0,3 deja solo un tercio de las flores, y `Floracion` del impostor hace lo mismo de lejos. Solo se usan si Fab no tiene la especie atlántica (lo decide la revisión de Iria por nombre científico). La floración de cada mes va en `floracion_mes` del manifiesto (el tojo, en dos picos) y la quemada no florece hasta rebrotar. Misma orden que §3.13:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
```


### 3.15 ⏳ Por probar en el PC: suelo, plantas, sitios, cabañas y lindes en `Primera`, y cada persona en su sitio (decisión 0081; Antía, 21-12-2026; rama `claude/unreal-nube-terreno`)

**Qué es:** el terreno del año 1 vestido con los datos de Xoán (`data/suelo_vegetacion.json` y `data/lugares_terreno.json`). Lo pesado lo calcula la nube: el horneado en `game/Fuentes/Terreno` (`python3 tools/unreal/terreno_horneado.py`; `--comprobar` dice si está al día con los datos). El editor solo importa y coloca. En el juego, cada persona aparece en el punto de trabajo de su sitio (bloque 2, `Sites`), todavía sin andar.

**Antes:** §3.12 (los bloques 1 y 2 compilados), `primera.ps1 -Relieve ano1` (el nivel con el relieve del año 1) y el `cabanas.ps1` de Xoán (§3.13 y §3.14: cabañas y matas de reserva).

**Órdenes** (PowerShell, en `C:\Lethes`, tras `git pull`):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1      # compila: cambian GalSimWorker y GalSimTestActor
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
powershell -ExecutionPolicy Bypass -File tools\unreal\terreno.ps1
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -SinCompilar -Relieve ano1 -Calidad baja -Jugar
```
Ojo: `primera.ps1` vuelve a poner en el relieve su material de dos colores. Si se repite, después hay que repetir `terreno.ps1`.

**Qué mirar:**
1. **La línea `TERRENO: OK`**. Debe decir 7 capas, unas 109 000 plantas en 18 grupos, los sitios y lugares, 28 cabañas de vista previa y unos 1 000 tramos de lindes. Si sale `ERROR`, copia la línea y los avisos `Terreno:` del registro (`game\Saved\Logs\Terreno.log`).
2. **El suelo, en el editor** (nivel `Primera`):
   - la croa y los caminos en tierra pisada, los campos en tierra de labor, el bosque en hojarasca y el brezal oscuro;
   - **ningún desplazamiento** respecto del relieve: el arroyo del sur tiene que caer sobre el barro, no al lado. Si todo sale corrido o en espejo de norte a sur, es la cuenta de la posición (`u`, `v`) de `M_RelieveCapas`; apúntalo con una captura.
3. **Las plantas.** El tojo, la xesta y el brezo salen con las matas de reserva de Xoán (§3.14). Las demás especies, sin mallas de Fab, salen como conos, esferas y cilindros de colores, con «_SUSTITUTO» en el nombre del actor: es lo esperado. Hay que mirar:
   - que estén **sobre** el suelo y no flotando;
   - el coste: `stat unit` y `stat fps` en el juego, con las 109 000 instancias.
   - Si la GPU no llega en baja, se bajan los radios del horneado (`MATS_RADIUS_M`, `TREES_RADIUS_M`) y se vuelve a hornear en la nube.
4. **Las cabañas de vista previa** (ocultas en el juego, solo en el editor): una en cada solar, giradas unos grados y no en cuadrícula. En el juego, las cabañas son las obras del núcleo, que dibuja la capa del juego.
5. **Las lindes de Alto do Castro:** taludes de tierra de 60 cm entre las parcelas, sin cortar el agua.
6. **En el juego:**
   - la gente que trabaja fuera aparece en el punto de su sitio: en el campo, en el monte, en el río. Ya no sale en el anillo de lugares alrededor de la croa;
   - el registro dice `galsim: 14 of 14 sites with their work point`.
7. **Las obras, ahora con el norte bien puesto:** antes salían en espejo, porque la Y de Unreal es «menos norte». Tienen que caer sobre los solares de las cabañas de vista previa.
8. Apunta aquí el resultado, con capturas y cifras, en una rama `claude/pc-terreno`.
### 3.16 ⏳ Alto do Castro en Unreal: parapeto, fosos, terrazas, casas y humos, por probar en el PC (U1; Xoán, 21-12-2026; rama `claude/xoan-alto`)

La silueta del castro madre, a 0,84 km al SSE de la croa, como está hacia el 300 a. C. (fase 2; `demo-unreal.md` §2.5 y §12.3): parapeto de tierra de oeste a sur por el norte y el este, más alto al norte; un foso por fuera y otro al pie del escarpe sur; tres terrazas al oeste y suroeste (la tercera, reconstruida); 9 casas redondas con cono de paja vieja y gris; un humo por casa. Sin piedra. Hecho en la nube con Blender (`tools/render/alto_juego.py`, plano en `tools/render/alto_castro.py`). Láminas: `docs/capturas/render/alto-do-castro-desde-castrolandin.jpg` y `alto-do-castro-cerca.jpg`.

- **Mallas** (`game/Fuentes/AltoDoCastro/`, 12 FBX, 1,2 MB): `SM_Alto_Parapeto` (pivote en el centro de la croa, ajustada vértice a vértice al relieve del año 1) y tres casas (`SM_Alto_Casa_D5a`, `_D5b`, `_D6`; puerta a +X). Slots nuevos: `cesped` (el parapeto) y `paja_vieja`.
- **Fosos y terrazas:** van **cavados en el relieve del año 1** (`castrolandin_1009_ano1.png`, regenerado con `tools/unreal/relieve_ano1.py`): una malla no puede cavar. Hace falta volver a generar el relieve del nivel con `-Relieve ano1` (la orden de §3.6) para que se vean.
- **Dónde va cada pieza y los humos:** en `manifiesto.json`, `colocacion` (x, y, z en cm del nivel Primera y `yaw`) y `humos` (9 puntos para Niagara en el remate de cada cono, con `caudal`, `radio_cm` y `banda_cm`); `fosos` trae sus líneas para pintar el fondo de tierra húmica oscura. Colocarlas en el nivel es trabajo de Antía (`primera_nivel.py`).

**Probado en la nube:** `alto_juego.py --comprobar` (unidades, cajas, triángulos y LOD de los 12 FBX) y el importador entero con un Unreal falso. **No se ha probado con Unreal de verdad.**

**En el PC**, la misma orden de §3.13, que ahora importa también `/Game/Castro/AltoDoCastro`:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
```
**Qué buscar:** la línea verde `CABANAS: OK 37 piezas … AltoDoCastro: 10 colocaciones y 9 humos`. En el editor, `SM_Alto_Parapeto`: 3 LOD, caja de unos 50 × 63 × 8 m. Si se coloca a mano en (17800, 81800, z de `colocacion`), su pie tiene que quedar pegado al relieve del año 1 todo alrededor (sin huecos ni flotando), salvo los 6 cm que se levanta a propósito.

**Riesgos:** con el relieve de hoy (`actual`) el parapeto encaja pero los fosos y las terrazas no aparecen; el relieve tiene un vértice cada 4 m, así que el foso sale en V y algo dentado de cerca (de lejos no se nota; con el Landscape definitivo de §3.5 se afina). La vegetación del monte puede tapar Alto desde Castrolandín: sin ella, la línea de vista libra unos 2 m.

### 3.17 ⏳ Por probar en el PC: el parte y los avisos del texto en Unreal (bloque 3; decisión 0081; Antía, 21-12-2026; rama `claude/unreal-nube-textos`)

**Qué es:** Unreal ya no lleva un mundo suelto, sino la partida de `galsim_texto` entera (ADR 0045, «Bloque 3»). Cada día avanza como un jugador que escribe «dia», y la foto del día lleva el parte y los avisos **con las mismas palabras que el texto**. Todavía no hay interfaz que los enseñe: de momento se miran en el registro.

**Antes:** §3.12 y §3.15.

**Órdenes** (PowerShell, en `C:\Lethes`, tras `git pull`):
```powershell
cmake --preset unreal
cmake --build --preset unreal --target galsim_core galsim_text      # ahora son dos bibliotecas
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar
```

**Qué mirar:**
1. **Que compile y enlace.** Lo nuevo: `GalSimWorker.cpp` (`PublishTexts`, `ReadText`), `GalSimTypes.h` (`FGalSimReport`, `FGalSimReportLine`, `FGalSimWarning`), `GalSimSubsystem` (`GetReport`, `GetWarnings`) y `GalSimCore.Build.cs`, que enlaza también `galsim_text.lib`. Si sale LNK1181 con `galsim_text.lib`, falta la segunda orden de arriba. Si sale LNK2019 con un `galsim_game_…`, el `.lib` es de antes de esta rama.
2. **Que la gente se mueva igual que antes.** La partida es la misma (las mismas personas, las mismas obras y la misma huella que `galsim_texto --seed 42`); solo cambia quién la lleva.
3. **El coste:** `GetLastStepMilliseconds` y `GetLastReadMilliseconds`. En la nube (release), un día con su parte cuesta 0,20 ms, frente a 0,16 ms del mundo solo, y leer las líneas, 1 µs. La huella es la misma que la del mundo solo. Apunta las cifras del portátil.
4. **El parte en el registro.** Desde la consola del juego (`~`), con un Blueprint de una línea o desde el `GalSimTestActor`: `GetReport().News` y `GetWarnings()`. Las frases tienen que salir con tildes y eñes bien (UTF-8 → `FString`), por ejemplo «20 de marzo de 300 a. C.» o «Castrolandín». Si salen caracteres raros, copia una línea aquí.
5. Apunta aquí el resultado, con capturas y cifras, en una rama `claude/pc-textos`.

### 3.18 ⏳ Por probar en el PC: El común desde Unreal, datos y órdenes (bloque 4; decisión 0081; Antía, 21-12-2026; rama `claude/unreal-nube-comun`)

**Qué es:** la foto del día lleva el prestigio y el rango, las luces de la despensa de cada casa y el catálogo de la asamblea, y Unreal puede dar órdenes con las mismas palabras que el texto (`SendCommand("proponer racion b")`). La respuesta, con los «no» del texto, llega en la foto siguiente (`GetAnswers`). Aún no hay paneles: se prueba desde la consola o con un Blueprint de una línea.

**Antes:** §3.17 (mismas órdenes de compilación: `cmake --build --preset unreal --target galsim_core galsim_text` y `primera.ps1`).

**Qué mirar:**
1. Que compile: cambian `GalSimWorker` (`RunCommands`, `PublishCommon`, `QueueCommand`), `GalSimTypes.h` (`FGalSimCommand`, `FGalSimLarderHouse`, `FGalSimProposal`, `FGalSimAnswer`) y `GalSimSubsystem` (`GetCommand`, `GetLarder`, `GetProposals`, `SendCommand`, `GetAnswers`). Si `FString::TrimStartAndEnd`, `FindChar` o `ToLower` dan error, copia el mensaje: la maqueta de la nube los da por buenos.
2. `GetCommand()`: «Te escuchan» y prestigio 30 al empezar (semilla 42), lo mismo que la barra del texto.
3. `GetProposals()`: 14 propuestas con su clave (`techo`, `racion`, `yunta`…) y sus letras.
4. Con una propuesta que tenga `bInSeason` (su `Key` y una de sus `Letters`), `SendCommand("sondear <clave> <letra>")` y luego `SendCommand("proponer <clave> <letra>")`: la primera respuesta da las casas y sus razones con 0 órdenes; la segunda, 1 orden. `SendCommand("seguir")` no hace nada y deja un aviso en el registro.
5. Apunta aquí el resultado, en una rama `claude/pc-comun`.

### 3.19 ⏳ Por probar en el PC: Una vida desde Unreal (bloque 5; decisión 0081; Antía, 21-12-2026; rama `claude/unreal-nube-vida`)

**Qué es:** `StartLife(42)` empieza la misma partida en Una vida. El reloj no mueve los días: los mueven las órdenes (`SendCommand("elegir 2")`, `SendCommand("seguir")`, `SendCommand("dormir")`). `GetLife()` da quién eres, la franja, dónde estás, la vista del texto por partes, quién se acerca con su frase y la rueda de respuestas, y las charlas de hoy. Aún no hay rueda ni subtítulos en pantalla: se prueba desde la consola o con un Blueprint de una línea.

**Antes:** §3.18 (mismas órdenes de compilación: `cmake --build --preset unreal --target galsim_core galsim_text` y `primera.ps1`).

**Qué mirar:**
1. Que compile: cambian `GalSimWorker` (`PublishLife`, `LifeText`, `ReadAnswers`; el constructor lleva `bInLife`), `GalSimTypes.h` (`FGalSimLife`, `FGalSimLifeCard`, `FGalSimViewPart`, `FGalSimApproach`, `FGalSimTalk`) y `GalSimSubsystem` (`StartLife`, `IsLife`, `GetLife`). Si algo da error, copia el mensaje: la maqueta de la nube los da por buenos.
2. Con `StartLife(42)`: `GetLife().bChoosing` y tres tarjetas; la segunda es Comea («2. Comea [51], mujer de 33 años · de la casa de Burnus…»).
3. `SendCommand("elegir 2")`: `GetLife()` con `Person` 51, `Slot` 0 y la vista: la cabecera «— Mañana · 21 de marzo de 300 a. C. · Comea (33 años), de la casa de Burnus —» en `ViewParts[0]`. `GetDate()` es el día vivido.
4. `SendCommand` de «seguir», «seguir», «dormir» y «seguir»: el 22 de marzo por la tarde se le acerca Reburra y `Approaches[0]` trae la frase y tres respuestas (`AnswerTexts`, la primera «Mañana os echo una mano (dejarás la molienda)»). `SendCommand("responder 1 2")` y la respuesta del texto llega en `GetAnswers()` («Le dices: «¿Cuánto os falta?»» y «Reburra: «Estamos con el armazón del abrigo, y aún hay más.»»).
5. `SendCommand("dia")` no hace nada y deja un aviso en el registro.
6. Apunta aquí el resultado, en una rama `claude/pc-vida`.

### 3.20 ⏳ El ganado y los objetos de la vida diaria en Unreal, por probar en el PC (U2–U3; Xoán, 21-12-2026; rama `claude/xoan-animales`)

Vaca, oveja, carnero, cabra y cerdo **propios** (`tools/render/animales_juego.py`), con los tamaños de la biblia (vaca de 1,08 m a la cruz, oveja de 0,50 m, cabra de 0,64 m, cerdo de 0,58 m con aire de jabalí) y sin cencerros. En `game/Fuentes/Animales/` (39 FBX, 10,2 MB; segunda pasada del 21-12: cuerpos con volumen, patas de rumiante con pezuña partida, papada, ubre y cola con borla en la vaca, cresta de jabalí en el cerdo; LOD0 de hasta 7 000 triángulos y LOD1 a 30 m de la cámara de gestión, `presupuesto_triangulos` del manifiesto; antes y después en `docs/capturas/render/animales-antes-despues.jpg`): cada malla con tres LOD (`SK_<nombre>_LOD0–2`) y cada especie con su esqueleto y seis animaciones (`A_<especie>_<nombre>`): **Estar, Andar, Pastar** (el cerdo, **Hozar**), **Tumbarse, Tumbado y Levantarse**. El carnero usa el esqueleto de la oveja. Las animaciones son en el sitio: el juego mueve el actor, con Andar a la `velocidad_cm_s` del manifiesto para que las pezuñas no resbalen. La capa no está en la malla: cada especie trae sus `MI_<especie>_Capa<n>` (vacas pardas y castañas; ovejas pardas, negras, blancas y grises; cabras y cerdos oscuros) y el juego elige una por animal, con la escala de `escala_juego`. Lámina: `docs/capturas/render/animales-juego.jpg`.

**Probado en la nube:** `animales_juego.py --comprobar` (unidad, caja, triángulos, 25 huesos y piel en cada malla; una toma con su duración exacta en cada animación) y el importador entero con un Unreal falso. **No se ha probado con Unreal de verdad.**

**En el PC**, la misma orden de §3.13, que ahora importa también `/Game/Castro/Animales`:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
```
**Qué buscar:**
1. La línea verde `CABANAS: OK 55 piezas en …, /Game/Castro/Objetos, … Animales: 5 mallas con esqueleto, 4 esqueletos y 24 animaciones`.
2. En `Content/Castro/Animales`, abrir `SK_Vaca`: 3 LOD, mira a +X, 108 cm a la cruz (la caja, unos 184 × 63 × 135 cm con los cuernos), y los slots con `MI_Vaca_Capa0` (pelo) y `MI_animal_cuerno`, `_pezuna` y `_mucosa`.
3. Abrir `A_Vaca_Andar` y `A_Cerdo_Hozar`: que se mueva todo el animal, sin piezas que se queden atrás ni patas que se estiren; en Andar, las pezuñas quietas en el suelo mientras apoyan.
4. `A_Oveja_Tumbarse` sobre `SK_Carnero`: tiene que valer (mismo esqueleto).

**Riesgos que solo se ven aquí:** que Unreal meta el objeto `Armature` como hueso raíz (saldría un hueso más y la escala ×100); que `import_lod` no exista en esta versión (la línea lo dice; entonces se importan los LOD a mano); que la importación de animaciones añada la toma al nombre (el script busca el que empieza igual); que el material no compile para mallas con esqueleto (`used_with_skeletal_mesh`).

**Los objetos de la vida diaria** (`tools/render/objetos_juego.py`, `game/Fuentes/Objetos/`, 39 FBX, 1 MB; lámina `docs/capturas/render/objetos-juego.jpg`), con el mismo contrato que las cabañas: molino de vaivén y su mano, telar de pesas, vasija grande, olla y cuenco (a mano y oscuros), hoz, hacha, cesto de espalda, cesto y cesto tapado, piel de oveja para el lecho y piel de vaca en su bastidor. Entran con la misma orden en `/Game/Castro/Objetos`. Qué mirar: `SM_Telar` con 3 LOD y, en `MI_lana_tejida`, bajar `Avance` a 0,5 deja el paño tejido a medias (de arriba abajo); `SM_Hoz` y `SM_Hacha` tienen el pivote en el puño (para la mano del gesto), sin colisión; `SM_Olla` con hollín abajo. Slots nuevos: `ceramica`, `barro_cocido`, `hierro`, `cesteria`, `cuero`, `piel` y `lana_tejida`.

**Siguiente (Xoán y Antía):** pelo y lana de biblioteca en `MI_<especie>_Capa<n>` (Megascans o Poly Haven, con su licencia en `licencias.md`); el actor de rebaño que lea `herd_view` y la zona del núcleo; crías con la misma malla a escala 0,65 mientras no haya otras.

### 3.21 ⏳ Por probar en el PC: la cámara del gestor y las cabañas por estado de obra (U1, criterios 4 y 6; Antía, 22-12-2026; rama `claude/unreal-capa-juego`)

**Qué es:** la capa de juego empieza a sustituir a los cilindros y las cajas (ADR 0045, «Capa de juego de U1–U2»).
- **La cámara del gestor** (`ALethesCameraPawn`, `demo-unreal.md` §5.3): es el jugador por defecto del modo de juego. Usa Enhanced Input, con las acciones y el contexto creados en C++, sin recursos del editor.
- **Las cabañas** (`ALethesHut`, una por obra con solar): cada capa de Xoán sale cuando el núcleo da su tarea por empezada (`galsim_world_work_tasks`, nueva en la interfaz C). Son postes, entramado, barro, cubierta, puerta y hogar. El entramado y el barro crecen alrededor de la pared con `Avance`. Al lado, los montones de la obra (troncos, piedra, tierra y brezo) mientras se usan.
- **Los cilindros y las cajas** de `GalSimTestActor` se apagan, porque `ALethesScene` toma su sitio. El texto de pantalla y el sonido siguen igual.

**Antes:** §3.12–§3.15 y el `cabanas.ps1` de §3.13 (las piezas en `/Game/Castro/Cabanas`). La biblioteca del núcleo **hay que recompilarla**, porque la interfaz trae dos funciones nuevas. Sin ellas, el editor no enlaza (LNK2019 con `galsim_world_work_tasks`).

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/unreal-capa-juego`):
```powershell
cmake --preset unreal
cmake --build --preset unreal --target galsim_core galsim_text
python tools\validar_unreal.py
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1          # solo si no se hizo en 3.13
powershell -ExecutionPolicy Bypass -File tools\unreal\terreno.ps1          # vuelve a poner las cabañas de vista previa (cambia su desorden)
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 600
```
`primera.ps1` compila `LethesEditor`. Cambian el módulo `Lethes` (siete archivos nuevos), `Lethes.Build.cs` (`EnhancedInput`, `NavigationSystem`, `AssetRegistry`, `Json`), `Lethes.uproject` (el plugin `EnhancedInput`), `Config/DefaultInput.ini` y el trabajador (`TaskProgress` y `TaskLabels` en `FGalSimWork`).

**Qué mirar:**
1. **Que compile.** Las firmas de las que no estoy segura llevan `// PC: comprobar firma` en el código. Si una falla, copia el error:
   - `UInputMappingContext::MapKey` devuelve `FEnhancedActionKeyMapping&`;
   - `ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer)`;
   - `UInputModifierSwizzleAxis::Order` y la cabecera `InputModifiers.h`;
   - `SetCollisionObjectType` y `RegisterComponent` en componentes creados durante el juego.
2. **En el registro** (`game\Saved\Logs\Lethes.log`):
   - `Lethes: camara del gestor con Enhanced Input (IMC_Gestor)`;
   - `Lethes: escena con 28 solares (lugares_terreno.json)`;
   - ninguna línea `Lethes: no /Game/Castro/Cabanas/…`.
   - Si sale `sin Enhanced Input`, la cámara sigue funcionando: lee las teclas a mano, sin rueda. Apúntalo.
3. **La cámara**, al empezar:
   - desde el noroeste mirando a la croa, con unos −10° y el horizonte en el cuadro;
   - **WASD y las flechas** la llevan por el suelo, más deprisa cuanto más alta; **Mayús** la triplica;
   - **la rueda** acerca o aleja hacia el punto mirado, sin cambiar el cabeceo;
   - **Q/E** giran alrededor de ese punto;
   - **el botón central**, arrastrando, orbita: a los lados gira y arriba y abajo cambia el cabeceo entre −8° y −70°.
4. **Los límites:**
   - acercando con la rueda, se para a unos 5 m del suelo;
   - alejando, se para a 400 m;
   - por el cerro sube y baja con el suelo sin dar saltos ni meterse dentro;
   - hacia el borde del relieve fino se para unos 20 m antes. Apunta si en algún sitio se ve el suelo por dentro.
5. **Las cabañas**, en los solares de la croa:
   - las obras de la fundación tienen postes, montones de troncos o de brezo y, más tarde, entramado o barro a medias;
   - no en cuadrícula, con la puerta al sureste más o menos 20° (o ladera abajo si el solar cae entre el este y el sur), nunca entre el suroeste y el noroeste (Iria, reconstrucción: abrigo de los temporales del oeste);
   - pegadas al suelo y sin rendijas, en el mismo sitio que las de vista previa del editor.
   - Con `-SegundosJuego 600 -Velocidad 3` pasan unos 200 días (§3.23): apunta si alguna capa aparece o crece.
   - Una vivienda sin techo (`Condition` 2) no lleva cubierta.
6. **El coste:** `stat fps` y `stat unit` en el plano A (la vista de salida). Compáralo con §3.15.
7. Apunta aquí el resultado, con capturas y cifras, en una rama `claude/pc-capa-juego`.

### 3.22 ⏳ Por probar en el PC: la gente andando a su sitio y el ganado de cada casa (U1 criterio 5, U2; Antía, 22-12-2026; ramas `claude/unreal-capa-juego` y `claude/unreal-ritmo`, P1318–P1321)

**Qué es:**
- **Una persona por cada vivo del castro** (`ALethesPerson`): el maniquí de Epic (Manny para ellos y Quinn para ellas), con andar y estar. Lleva la estatura de la biblia por sexo y edad, con ±4 % por persona.
- **Cada franja va a su sitio de la foto:**
  - si construye, junto a su cabaña;
  - en casa, dentro de la vivienda donde duerme su casa (o en Alto do Castro si su casa aún duerme allí);
  - si trabaja, en su rincón de su sitio: un punto del área de `lugares_terreno.json`, el mismo cada día para cada persona.
- **Por dónde va:**
  - por la malla de navegación si llega a los dos extremos (en la croa, rodeando las cabañas);
  - si no, por los caminos de `lugares_terreno.json`, pasando por la croa;
  - si no hay camino, en recto. Siempre pegada al relieve.
- **Cuándo llega** (P1319, P1320; rama `claude/unreal-ritmo`, 22-12-2026). El reloj y el andar van aparte:
  - a ×1 anda a paso normal (1,3 m/s) y aprieta a 1,3× si va tarde (nunca más de 1,7 m/s);
  - se la ve **salir** y **llegar** por el camino (los últimos 10 s; en la velada corta del verano y en la noche, algo menos, apretando);
  - si no llegaría **un segundo antes de la mitad de su franja**, el tramo del medio se acorta: **fuera de cámara, corte seco**; **en cámara pero a más de 120 m, fundido corto** (P1036); **a menos de 120 m, nunca**: anda y llega tarde. Tampoco aterriza donde se la vería de cerca: si el sitio de llegada está a la vista y cerca, guarda más camino;
  - «en cámara» es el encuadre de la cámara (con margen para el cuerpo) **o** que la malla se haya pintado hace poco (`WasRecentlyRendered`): basta con que uno de los dos diga que sí;
  - **a quien sigues** (tecla **G**: la persona más cercana al punto que miras; G otra vez o mover la cámara la sueltan; `primera.ps1 -Seguir <id>` la sigue desde el principio) nunca se la corta ni se funde: si el viaje no cabe, **fundido a negro de 0,5 s** y la cámara la recoge a unos 30 m de su sitio, llegando (P1320). La G es provisional, para probar: la selección de U2 llamará a `FollowPerson`;
  - a ×2–×3, quien va lejos (más de 30 m) se pone en su sitio con el fundido si se la ve, y con un corte si no (P1036).
  - **De noche** (P1318) todos entran en su casa, salvo la vigía y la partida.
- **El ganado** (`ALethesAnimal`): de cada casa, tantos animales de cada especie como cabezas redondeadas da el núcleo (bloque 1).
  - Cada uno tiene su capa (`MI_<especie>_Capa<n>`), su tamaño (`escala_juego`) y, en las ovejas, 1 de cada 8 es carnero.
  - Está en el sitio donde pastó hoy su rebaño, o junto a la cabaña de su casa.
  - Se mueve a ratos a la `velocidad_cm_s` de su andar (por su tamaño, para que no resbalen las pezuñas), pasta (el cerdo hoza) o está quieto, y en la velada se tumba.

**Antes:**
- §3.21.
- El maniquí en el proyecto, con `tools\unreal\maniqui.ps1`. Copia la carpeta `Mannequins` del paquete Third Person que trae el motor (en `Templates`) a `game\Content\Characters\Mannequins`. No se sube: es contenido de Epic.
- El ganado de Xoán (§3.20, rama `claude/xoan-animales`; `cabanas.ps1` lo importa a `/Game/Castro/Animales`). Sin él, la gente sale igual y el ganado no; el registro lo dice una vez por especie.

**Órdenes:**
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\maniqui.ps1
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1          # con el ganado de Xoán (3.20) ya en la rama
powershell -ExecutionPolicy Bypass -File tools\unreal\terreno.ps1          # pone además el volumen de navegación de la croa
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 600
```

**Qué mirar:**
1. **`maniqui.ps1`** acaba en `MANIQUI: OK copiado de … (… mallas; andar: …; estar: …)`.
   - Si sale `ERROR`, en el editor: *Add > Add Feature or Content Pack > Third Person* y cerrar. Deja lo mismo en `Content/Characters`.
2. **`terreno.ps1`** dice `navegacion 300 x 300 x 80 m`. Si dice `sin forma` o `sin volumen`, la gente va por los caminos igualmente; apúntalo.
3. **Que compile.** Las firmas marcadas `// PC: comprobar firma` son las de riesgo:
   - `SetSkeletalMeshAsset`;
   - `USkeletalMesh::GetBounds`;
   - `IAssetRegistry::ScanPathsSynchronous` y `GetAssetsByPath`;
   - `GetMaterialSlotNames` y `SetMaterialByName`.
4. **En el registro:**
   - `Lethes: maniqui SKM_Manny / SKM_Quinn, estar …, andar … (N recursos en /Game/Characters)`. Si `estar` o `andar` salen con `-`, copia la lista de animaciones de la carpeta `Anims` o `Animations` del maniquí.
   - Cada minuto, `Lethes: 27 personas, N animales, M cabanas; caminos por NavMesh A, por los caminos B, rectos C; saltos D`. Apunta esas cifras al final.
   - Si no sale ninguna por NavMesh, `show navigation` en la consola del juego dice si la malla está (verde en la croa).
5. **La gente:**
   - cada uno de pie sobre el suelo (ni enterrado ni flotando), del tamaño de su edad;
   - al cambiar la franja (con el día de 120 s de ×1: mañana y tarde de 38–44 s, velada de 18–29 s y noche de 15 s), los cercanos echan a andar con el paso del maniquí sin patinar, y giran hacia donde van;
   - los que van lejos salen andando, desaparecen del cuadro por el camino (o se funden, si la cámara los ve de lejos) y **llegan andando** los últimos metros; nadie aparece de golpe en su sitio a la vista;
   - con la cámara en el suelo junto a alguien que va lejos: anda todo el camino y llega tarde (es lo que se quiere);
   - con **G** sobre alguien que va al monte o al río: un fundido a negro corto y la cámara la recoge llegando;
   - de noche, todos dentro de sus cabañas;
   - en la croa rodean las cabañas en vez de atravesarlas, si la malla de navegación está.
   - Apunta quién «patina» (anda más deprisa o más despacio que sus pies): el andar del maniquí se ha supuesto a 1,5 m/s (`WalkAnimCmPerSecond` de `ALethesScene`).
6. **El ganado:**
   - las vacas, ovejas, cabras y cerdos junto a las cabañas o en su pasto, con capas distintas, pastando o quietos, y a ratos andando sin resbalar;
   - en la velada, tumbados;
   - si un rebaño cambia de pasto lejos, aparece allí.
7. **El coste:** `stat fps` y `stat unit` en los planos A y B (B: a pie en la croa con todos en pantalla). Apunta también `stat anim`.
8. **DU3 (P1321), las medidas** (`demo-unreal.md` §8). Cada minuto el registro escribe, y `primera.ps1` copia la última:
   `Lethes DU3: a X de Y en su sitio a mitad de franja (Z %, >= 95); b N apariciones secas a la vista a < 120 m (0); c S s por encima de 1,7 m/s, maxima V m/s; cortes …, fundidos … (… sin material), montajes …, tarde cerca …`
   - **DU3a** cuenta, a ×1, en la mitad de cada franja (no la noche), cuántos están ya en su sitio: objetivo ≥ 95 %. «Tarde cerca» son los viajes que siguieron andando porque la cámara estaba a menos de 120 m: bajan DU3a a propósito.
   - **DU3b**, saltos secos vistos a menos de 120 m de la cámara, donde salen o donde aterrizan: objetivo 0.
   - **DU3c**, segundos de gente vista moviéndose a más de 1,7 m/s y la máxima: objetivo 0 s y ≤ 1,70.
   - Tres pasadas de 10 minutos a ×1 (`-SegundosJuego 600`): (1) la cámara de arranque, sin tocarla; (2) la cámara baja sobre la croa (rueda), mirando la salida hacia los campos; (3) con G sobre alguien que va lejos (o `-Seguir <id>`, con un id de `gente` del texto). Apunta la línea DU3 de cada una y, en la tercera, cuántos montajes.
   - **El fundido sin material:** mientras el material de la gente no tenga `LethesFundido` (§3.23, punto 8), el registro avisa una vez (`Lethes: el material de la gente no tiene el parametro LethesFundido`) y los fundidos lejanos son un salto (cuentan en «sin material»; están a más de 120 m, así que no entran en DU3b).
9. Apunta aquí el resultado, con capturas y cifras, en la rama `claude/pc-capa-juego`.

### 3.23 ⏳ Por probar en el PC: las velocidades y la tabla de gestos (U2 criterios 3 y 7; Antía, 22-12-2026; ramas `claude/unreal-capa-juego` y `claude/unreal-ritmo`, P1318, P1322–P1323)

**Qué es:**
- **Las velocidades del gestor** (P191, P1318). Las teclas son las de `menus.md` §12:
  - **Espacio** pausa y vuelve a la velocidad de antes;
  - **1** es ×1 (un día en **120 s**, con **15 s de noche** al final; las tres franjas se reparten el resto por sus `minutos_mes`: mañana y tarde de 38–44 s, velada de 18–29 s), **2** es ×2 (15 s) y **3** es ×3 (3 s), con las mismas proporciones;
  - **4** es «hasta el próximo aviso». El hilo del núcleo avanza día tras día lo más deprisa que puede. Para cuando un día trae un aviso del texto (`TextGame::warnings`), la víspera de una asamblea o un robo por responder, o cuando pasa un año sin nada. Entonces el reloj queda en pausa y el registro dice por qué.
  - Mientras tanto, solo se mueve el sol (P1036). El hilo del juego nunca llama al núcleo: lo hace todo `FGalSimWorker`.
  - En la pausa, la gente y el ganado se quedan quietos donde están.
- **La tabla de gestos** (`game/Datos/gestos.json`, versión 2): cada actividad de `actividades.json` tiene su gesto o «trabajar».
  - Hay cambios por tarea de obra (se usarán cuando cruce la tarea), **por sitio** (P1322: acarrear en el monte, los robledales o la aliseda corta leña; en el xabre y la peña, cava; segar en la croa, la era, trabaja; cazar en el monte, espera de pie) y por franja («reunirse» e «hilar_tejer» se sientan al fuego en la velada; «quemar» siega la faja por la mañana y trabaja por la tarde).
  - Quien está en cama duerme, y de noche todos (menos la vigía y la partida).
  - «Cuidar» solo es cuidar a un niño si una criatura la tiene por cuidadora en esa franja (`Minders`); si no, trabaja junto al hogar (P1323).
  - El primer 10 % de la velada, quien está en casa come sentada (P1323).
  - **Edad mínima por gesto** (P1323; reconstrucción de Iria del 22-12): segar con hoz desde los 12, cortar leña con hacha y cavar fuerte desde los 14; por debajo, «trabajar» (gavillas, leña menuda). Es un dato de `gestos.json` (`edad_minima`, `menor`).
  - Aún no hay animaciones de gesto: todos hacen el estar del maniquí al llegar. Cuando Xoán las haga (U2b), basta con poner su nombre en `animacion` y dejarlas en `/Game/Castro/Gestos`.
- **El día de prueba pasa de 12 s a 120 s** (P191, P1318). `primera.ps1 -Velocidad 2|3|aviso` arranca a esa velocidad. La salida del juego trae ahora las líneas `Lethes:` de §3.21–§3.23.

**Antes:** §3.21 y §3.22 (mismas órdenes de compilación).

**Órdenes:**
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 300
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -SinCompilar -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 120 -Velocidad aviso
```

**Qué mirar:**
1. **Que compile.** Lo nuevo:
   - `EGalSimSpeed`, `SetSpeedMode`, `TogglePause`, `OnStoppedAtWarning` y `GetStopReason` en el subsistema;
   - `RunUntilWarning` y `StepUntilWarning` en el trabajador;
   - `UInputModifierScalar` en la cámara (las cuatro teclas de velocidad son una sola acción: la tecla 3 da 3);
   - `FLethesGestures`, con `TryGetObjectField` y `Values` de `FJsonObject`;
   - `bPauseAnims` en la gente y el ganado.
2. **El texto de arriba** dice la velocidad: `x1`, `x2`, `x3`, `pausa` o `hasta el proximo aviso`.
3. **Con las teclas:**
   - a ×1 un día tarda dos minutos: la mañana, unos 40 s, y al final 15 s de noche (el texto de arriba sigue diciendo «velada»: la noche es la cola del día);
   - a ×2, 15 s; a ×3, 3 s, y la gente que va lejos aparece en su sitio;
   - Espacio para todo, y otra vez Espacio vuelve a lo de antes.
4. **«Hasta el próximo aviso»** (tecla 4, o la segunda orden):
   - el día corre solo y se para;
   - en el registro sale `galsim: hasta el proximo aviso, parada el dia N: <por qué>`, y `GetWarnings()` trae el aviso con las palabras del texto;
   - apunta cuántos días pasaron y cuánto tardó.
   - Coste esperado (ADR 0045): el día con su parte, 0,20 ms en release, y leer la foto, del orden de 1 ms en debug. Un año sin avisos, del orden de medio segundo.
5. **En el registro:** `Lethes: tabla de gestos leida: 18 actividades, 14 gestos, 0 con animacion`. Hasta que haya animaciones no se ve ningún gesto: la tabla solo se puede comprobar cuando Xoán las ponga (U2b).
6. **Fuera del editor** (`-game` desde la carpeta del proyecto) la tabla se lee de `game\Datos`. Para empaquetar (U5) habrá que añadir `Datos` a lo que se copia: lo dejo apuntado.
7. **Que compile lo de P1318–P1320** (rama `claude/unreal-ritmo`), con las firmas marcadas `// PC: comprobar firma`: `APlayerCameraManager::StartCameraFade`, `UMaterialInterface::GetScalarParameterValue` con `FHashedMaterialParameterInfo`, `SetScalarParameterValueOnMaterials` y `WasRecentlyRendered`. Lo nuevo del reloj: `IsNight`, `GetNightShare` y `GetPhaseWindow` del subsistema (`GalSimClock.h`, C++ sin motor).
8. **Para Xoán, el fundido de la gente (P1036, P1319):** el material de las personas (o una instancia del del maniquí, mientras tanto) necesita un parámetro escalar **`LethesFundido`** (1 = se ve, 0 = no está) que haga un fundido tramado (*dithered opacity mask*, `DitherTemporalAA`) para no pasar a translúcido. El nombre es fijo: lo usa `ALethesPerson::FadeParameter` y lo comprueba `validar_unreal.py`. Sin él, el fundido lejano es un salto y el registro lo avisa.
9. Apunta aquí el resultado en la rama `claude/pc-capa-juego`.

### 3.24 ✅ Los campos por estado y los montones por escalones, montados en el portátil (26-12); falta juzgarlos en el PC del hermano (U3, criterio 4; Xoán, 22-12-2026; rama `claude/xoan-campos`)

**Qué es:** los siete cultivos de `data/cultivos.json` (escanda, trigo desnudo, cebada, mijo, panizo, haba y guisante) en **losas de 2 × 2 m** por estado: **Brote, Crecido, Maduro, Segado y Rastrojo**, más la tierra **cavada** y **sembrada** (`SM_Campo_Cavada`, `SM_Campo_Sembrada`: terrones de azada sin orden, **sin surcos de arado**, R9 de Iria), las **gavillas** de los tres cereales (tumbada y en pie), dos **lindes** (`SM_Linde_Piedra`, piedra suelta, y `SM_Linde_Ramas`, seto muerto) y **21 parcelas** (`SM_Parcela_*`, 6,6 ha): los tres sitios de campos de `zonas.json` partidos en los campos de casa del núcleo (2 + 2 + 4, como `fields_fit`) y cada uno en 2–3 parcelas irregulares de 0,14–0,49 ha, ajustadas al relieve del año 1. Lámina: `docs/capturas/render/campos-juego.jpg`. Lo hace `tools/render/campos_juego.py` (`game/Fuentes/Campos/`, 198 FBX, unos 16 MB).

**El material** `M_Lethes_Cultivo` (dos caras, opaco) tiene los parámetros que la capa de juego lee del núcleo: **`Madurez`** (0 verde, 0,6 maduro, 1 paja seca; las espigas maduran antes que el tallo), **`Lluvia`** (0–1, el tiempo del día: más oscuro y brillante) y **`Cubierta`** (en la tierra de la parcela, cuánto toma el color del cultivo sembrado, para que de lejos el campo se lea de su color). Cada especie trae sus tres colores en `MI_cultivo_<especie>`; la fórmula exacta está en el manifiesto (`maestro_cultivo`).

**Los montones por escalones** (`tools/render/montones_juego.py`, `game/Fuentes/Montones/`): leña, piedra, tierra y brezo en 5 tamaños cada uno; el manifiesto (`escalones`) dice qué pieza va con cuántas cargas de 25 kg del núcleo (`ZonesSystem`: la leñera y el montón).

> **Montado en el portátil (26-12-2026, 23:30; rama `claude/pc-portatil`).** Lámina: `docs/capturas/unreal/campos-estaciones-portatil.jpg` (mayo, julio, agosto y noviembre; árboles y suelo, provisionales).
> - **Cómo:** `ALethesFields` coloca las 21 parcelas (16 378 losas de 2 m, 0,26 s una sola vez), las lindes de los campos con casa (498 tramos de piedra y 840 de ramas) y las gavillas de cereal. El núcleo da lo que siembra cada casa y, desde ahora, el día de siembra y de siega de cada cultivo (`galsim_world_crop`). El cereal de invierno ocupa el campo desde la primera parcela y lo de primavera, desde la última hacia atrás; si una casa siembra más de lo que cabe, se encoge en proporción.
> - **El aspecto del año** está en `game/Datos/campos.json` (lo comprueba `validar_unreal.py`). **Para Iria, sin revisar:** los días y las partes son del estudio (cavada 25 días antes de sembrar, sembrada 12, brote hasta el 55 % del ciclo en el cereal de invierno y el 30 % en lo de primavera, maduro los 28 últimos, segado 20).
> - **Probado con `-Recorrido campo:agra_de_abajo:25+dias:50+…`** (`dias:N` adelanta N días; solo para pruebas): del 20 de marzo al 6 de noviembre, los siete estados salvo la tierra recién sembrada, que cayó entre dos paradas. De cerca, 26 a 40 ms por fotograma en el portátil según la altura (14 sin el campo delante).
> - **Falta:** las losas de trigo desnudo y guisante no se usan (el núcleo no los siembra); la casa sin campo propio (la novena) no enseña lo suyo; y el viento.
> - **Cada casa trabaja en su parcela** (26-12, 23:20): `ALethesFields::WorkPoint` junta a los de una casa en un corro de 9 m que cambia de sitio cada semana. Quien toma un campo lo limpia: se quitan las matas y los árboles que el horneado deja en tierra sin trabajar (686 en los 8 campos del año 1). Si un campo queda libre, no vuelven a salir.
> - **Los montones** (`ALethesHeaps`): la leñera del castro, a partes iguales detrás de cada cabaña habitada (sin ninguna, toda en el corral de la croa); la piedra, en el punto de la croa más lejos de los solares (a 13 m del más cercano). Los tamaños, de `escalones`. Lámina: `docs/capturas/unreal/campo-gente-y-lena-portatil.jpg`. Vista la leña de marzo a septiembre; **la piedra, sin ver**: en esas partidas el montón estaba a 0. `tierra` y `brezo` por escalones, sin usar (las obras tienen sus montones).
> - **Para Roi e Iria, provisional:** repartir la leña por cabañas; el núcleo solo lleva la del castro.
> - **Para Xoán:** de lejos (LOD2) el cultivo se ralea y se nota el salto; el verde sale grisáceo; y la leña pasa a ser una caja lisa a unos 15 m en el portátil.

**En el PC**, la misma orden de §3.13, que ahora importa también `/Game/Castro/Montones` y `/Game/Castro/Campos`:
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
```
**Qué buscar:**
1. La línea verde `CABANAS: OK …`, con `Campos: 1359 colocaciones` (21 parcelas y 1338 tramos de linde) y `Montones: 20 escalones`.
2. En `Content/Castro/Campos`, abrir `SM_Espelta_Maduro`: 3 LOD, unos 200 × 200 × 150 cm, sin colisión; en `MI_cultivo_espelta`, mover `Madurez` de 0 a 1: verde → dorado rojizo → paja gris, con la espiga por delante.
3. Arrastrar `SM_Parcela_ladera_del_sol_c1_p1` al nivel `Primera` en la `x_cm, y_cm, z_cm` de su fila de `parcelas` del manifiesto: tiene que quedar pegada al relieve (3 cm por encima, sin hundirse ni flotar).
4. Rellenar a mano unos 10 × 10 m de esa parcela con `SM_Cebada_Crecido` (rejilla de 2 m, giro al azar de 0, 90, 180 o 270°) y mirar con Lumen a 60 m: que se lea campo y no losas repetidas. Si se ven las juntas, apuntarlo aquí con captura.
5. **Medir:** una parcela de 0,3 ha llena son unas 750 losas; con LOD0 de 3 000–6 000 triángulos, probar con Nanite encendido en las losas y apagado, y apuntar los ms del plano A.

**Lo que hace la capa de juego (Antía):** enseñar el campo `campo` de un sitio cuando el núcleo tenga abierta su zona de campo número `campo` en ese sitio; rellenarlo con las losas del estado (por la fecha de siembra y siega del núcleo) y poner `Madurez`, `Cubierta` y `Lluvia` en una instancia dinámica por parcela; las lindes, solo si toca algún campo abierto (`campos` de cada tramo). Las gavillas en pie, una cada 150–200 m² del campo segado.

**Riesgos que solo se ven aquí:** que tantas hojas finas de una cara parpadeen a distancia (si pasa: bajar antes al LOD1 o probar Nanite); que el viento falte (no hay `WorldPositionOffset` todavía: siguiente paso, con `SimpleGrassWind` y la altura de UV1.v).

### 3.25 ⏳ Cubiertas con volumen y paredes de barro desiguales, por probar en el PC (U1; Xoán, 22-12-2026; rama `claude/xoan-cubiertas`, 0082)

**Qué es:** la segunda pasada de `SM_Vivienda_D4/D5_Cubierta` y `_Barro` (`tools/render/cabanas_juego.py`). La cubierta deja de ser un cono liso: brezo en 9 hiladas con el labio de cada una (desigual de haz a haz), alero de 30–35 cm desflecado, comba entre los 16 cabrios y remate atado con dos vencejos y un penacho. El barro: desigual a mano, más grueso al pie, uno a tres postes que asoman, zócalo oscuro de la lluvia (canal G, 24–44 cm) y barro sobre el **dintel** nuevo de la puerta (en `_Postes`). Cada una tiene **dos variantes más** (`_V1`, `_V2`, otra semilla) y `LethesHut.cpp` elige una por cabaña con el id de la obra (`MeshVariants = 3`; si falta la variante, usa la pieza de siempre). Presupuesto nuevo en el manifiesto (`presupuesto_triangulos`): cubierta 8 000 / 2 000 / 400 por LOD (hoy unos 7 600 / 1 650 / 230), barro 5 500 / 1 500 / 400. Lámina: `docs/capturas/render/cabanas-antes-despues.jpg`.

**En el PC**, la misma orden de §3.13 (y compilar el módulo `Lethes`, por el cambio de `LethesHut.cpp`):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
```
**Qué buscar:** la línea verde `CABANAS: OK 32 piezas …` (antes 24); en `SM_Vivienda_D4_Cubierta`, `_V1` y `_V2`, 3 LOD cada una. En `Primera` jugando, que dos cabañas vecinas no tengan la misma cubierta. Con Lumen y sol bajo, que las hiladas se lean a 20–60 m sin parecer tejas (si parecen tejas, apuntarlo con captura: se baja el labio en `hut_roof`).

**Riesgos que solo se ven aquí:** las caras suavizadas de la cubierta (ángulo de 75° en vez de 40°) dependen de que la importación respete las aristas duras del FBX; los flecos del alero son caras de una sola cara, que con `Two Sided` apagado pueden desaparecer vistos desde dentro (no se ve desde fuera).

### 3.26 ⏳ El kit de la interfaz en Unreal: texturas, pinceles de 9 cortes, fuentes y cursor, por probar en el PC (U2–U3; Xoán, 22-12-2026; rama `claude/xoan-interfaz`, 0081, 0082)

**Qué es:** las piezas de la interfaz del gestor y de Una vida ya dibujadas, para que Antía solo monte los widgets (`demo-unreal.md` §5.2, «Interfaz del gestor», 3 semanas): marcos y paneles (cristal del gestor y hoja de papel de los menús), la barra de arriba de granito, botones en sus estados (normal, encima, pulsado, apagado; las velocidades, también «activo»), fichas (aros de retrato, miniatura, medidor, sello de certeza, pestaña), avisos, la rueda de 7 sectores, el semáforo de la despensa (verde lleno, ámbar a medias, rojo vacío: cada color con su forma) y los cinco estados de la despensa v2 con las piezas de sus gráficas, iconos de recursos, de las velocidades, de los botones de abajo y de la rueda (blancos, se tiñen) y el cursor. 173 piezas en `game/Fuentes/Interfaz/` (PNG a 2× y su SVG en `svg/`), generadas por `python3 tools/render/interfaz_kit.py`. Láminas: `docs/capturas/interfaz/kit-gestor.jpg`, `kit-una-vida.jpg` y `kit-piezas.jpg` (montadas solo con estas piezas y sus márgenes, con frases sacadas de `galsim_texto`).

**El manifiesto** (`game/Fuentes/Interfaz/manifiesto.json`), para Antía:
- **Unidades:** px de diseño = px de la maqueta (lienzo de 1600 × 900); cada PNG va a 2×. En *Project Settings > User Interface > DPI Scaling*, una curva con el punto (900 → 1,0) y (1800 → 2,0) (regla «Shortest Side»): así cada pieza mide en UMG lo que dice «tamano» y el PNG sigue nítido hasta 1800 de alto.
- **Nueve cortes:** «margen» en px de diseño y «margen_uv» en fracción (lo que pide el *Margin* de un *FSlateBrush*: izquierda, arriba, derecha, abajo). «dibujo»: `caja` = *Draw As: Box*; `borde` = *Border* (solo el marco: la hoja de papel es `papel_grano` en mosaico debajo y `marco_papel` encima); `imagen` = *Image*; `mosaico` = *Image* con *Tiling* (Both el papel, Horizontal las bandas).
- **«sombra»:** cuánto sobresale la textura del panel por cada lado (el widget va así de más grande); **«relleno»:** el hueco del contenido desde el borde visible. **«color_texto»** y **«desplazar_texto»** por estado (pulsado baja el texto 1 px).
- **La rueda:** un solo sector dibujado arriba; cada uno se gira `angulo` (k × 360/7°) con *Render Transform* y pivote (0,5; 0,5). Icono a radio 168 y texto a 205 (sobre 520 de diámetro). El orden y las teclas, en «rueda.sectores».
- **La barra de arriba:** entera (`barra_arriba`, 1600 × 66) en 16:9; en otras proporciones, `_izq` + `_tramo` en mosaico + `_der`, con `_junta` entre grupos. Los grupos de texto caen entre las juntas (x 309 y 941): «grupos» y «libre_de_texto_x».
- **El cristal:** debajo de `panel_cristal`, un *BackgroundBlur* de 8–12 (la maqueta usa desenfoque detrás).

**En el PC**, con el editor cerrado (no hace falta compilar):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\interfaz.ps1
```
Importa cada PNG como `/Game/Interfaz/Texturas/T_<pieza>` con *Texture Group: UI*, *Mip Gen Settings: NoMipmaps*, *Compression: UserInterface2D (RGBA)*, *sRGB* y *Never Stream*; crea un pincel `/Game/Interfaz/Pinceles/SB_<pieza>` por pieza con su tamaño, su *Draw As* y su *Margin*; importa las fuentes (Marcellus SC, Alegreya Sans y Alegreya, OFL) en `/Game/Interfaz/Fuentes`, y copia los cursores a `game/Content/Slate/Cursors/`.

**Qué buscar:** la línea verde `INTERFAZ: OK 171 texturas, 171 pinceles, 5 fuentes, 4 cursores`. Si dice `0 pinceles` con un aviso amarillo, la fábrica de pinceles no está abierta a Python: las texturas valen igual y el pincel se pone en cada widget a mano con los números del manifiesto (*Draw As* y *Margin*). Abrir `T_panel_cristal`: sin mips (*Mip Count* 1) y *UserInterface2D*. En un widget de prueba, un `Image` con `SB_panel_cristal` estirado a 600 × 300: las rosetas de las esquinas no se deforman.

**El cursor (a mano, 2 minutos):** *Project Settings > User Interface > Hardware Cursors*: *Default* → `Slate/Cursors/cursor_flecha` con *Hot Spot* (0,09; 0,06), y *Hand* → `Slate/Cursors/cursor_sobre` con el mismo punto. Unreal busca `cursor_flecha.png` y, en pantallas con escala, `cursor_flecha@2x.png` (comprobar que lo coge: si sale grande o borroso, quitar el de 1×).

**Riesgos que solo se ven aquí:** la compresión de interfaz deja el PNG sin pérdida, pero el cristal translúcido sobre un *BackgroundBlur* puede verse más claro que en la lámina (ajustar el *Tint* del pincel, no la textura); los iconos de 24 px sin mips pueden centellear a escalas raras (usar los `_24` a 24 y los otros a 32–48).

### 3.27 ⏳ Por probar en el PC: la interfaz del gestor y de Una vida, con la selección (U2 criterios 5 y 6, U3; Antía, 22-12-2026; rama `claude/unreal-interfaz`)

**Qué es:** la interfaz montada en C++ con el kit de Xoán (ADR 0045, «La interfaz del gestor y de Una vida en C++»). Sin Blueprints ni nada hecho a mano en el editor: `ALethesHud` la pone en pantalla al jugar.
- **El gestor:** la barra de arriba (estación y fecha, despensa, gente, «Te escuchan», asamblea, prestigio y velocidades), los avisos abajo a la izquierda, los botones de abajo, la ficha a la derecha (persona, casa, cabaña u obra y rebaño), el panel de la izquierda (Castro con Casas, Despensa, Ganado, Oficios y Obras; Asamblea; Zonas con Monte y Plan y una línea para cualquier orden del texto; Crónica) y el menú corto del clic derecho.
- **Una vida** (con `-Vida`): la línea de la franja arriba, «¿Quién eres?», el subtítulo de quien se acerca con sus respuestas, la noche y la rueda de 7 sectores (Q).
- Todas las frases son las del texto, como en `galsim_texto`; los rótulos de botones y pestañas, de `game/Datos/interfaz.json`.

**Antes:** §3.21–§3.23 y, para que se vea como en las láminas, §3.26 (el kit importado con `interfaz.ps1`). Sin el kit la interfaz sale igual, con paneles lisos y la letra del motor, y el registro lo dice una vez (`Lethes: no /Game/Interfaz/Texturas/...`). Hay que **recompilar las dos bibliotecas del núcleo**: cambian `c_api.h` (los nombres de las actividades y lugares) y `c_game.h` (la ficha del rebaño). Sin eso, el editor no enlaza.

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/unreal-interfaz`):
```powershell
cmake --preset unreal
cmake --build --preset unreal --target galsim_core galsim_text
python tools\validar_unreal.py
powershell -ExecutionPolicy Bypass -File tools\unreal\interfaz.ps1          # solo si no se hizo en 3.26 (con el editor cerrado)
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 900
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -SinCompilar -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 900 -Vida
```
`-Info` vuelve a poner las líneas de depuración de la primera escena (la interfaz las quita porque quedan bajo la barra).

**Qué mirar:**
1. **Que compile.** Cambian el módulo `Lethes` (siete archivos nuevos: `LethesUi`, `LethesHudWidget`, `LethesLifeWidget` y `LethesHud`), `Lethes.Build.cs` (`UMG`, `Slate`, `SlateCore`), `Config/DefaultEngine.ini` (la curva de escala y los cursores) y el plugin (`WatchSheets`, `GetSheet`, `FGalSimSheet`, `EGalSimSheet`, `FGalSimAnswer::Number`). Las firmas dudosas llevan `// PC: comprobar firma`; las de más riesgo:
   - que `UUserWidget::Initialize` cree el `WidgetTree` de una clase nativa antes de `NativeOnInitialized` (si la pantalla sale vacía, es esto: se pasa la construcción a `RebuildWidget`);
   - `UFont::CompositeFont`, `FontCacheType` y `FFontData(const UObject*)` para envolver las caras de las fuentes;
   - `FSlateBrush::ImageSize` desde `FVector2D`, `CreateWidget<T>(APlayerController*, UClass*)` y `UWidgetLayoutLibrary::GetMousePositionOnViewport`.
   - Si `Config/DefaultEngine.ini` no toma la línea de los cursores (*Project Settings > User Interface > Hardware Cursors* sale vacío), se ponen a mano como dice §3.26.
2. **En el registro** (`primera.ps1` copia las líneas):
   - `Lethes: interfaz.json leido: 51 rotulos, 7 sectores de la rueda, 9 botones` y `Lethes: interfaz en C++ (gestor si, una vida si; ...)`;
   - `Lethes: fuentes de la interfaz: 5 de 5`;
   - ninguna `Lethes: falta el rotulo` ni `la pieza ... no esta en la tabla del kit`.
3. **La barra, comparada con `docs/capturas/interfaz/kit-gestor.jpg`:**
   - a la izquierda, el petroglifo de la piedra, PRIMAVERA y debajo «20 de marzo de 300 a. C. · Seco»;
   - DESPENSA con su semáforo (con la forma de su color) y las palabras del parte («6 casas en ámbar» el día 15); el icono de la gente y 27;
   - el aro con 54, «Te escuchan» y «"Te siguen" en 65»; ASAMBLEA y «21 de junio» (el 20 de marzo, «PRIMAVERA (mañana)»); el prestigio, 30;
   - a la derecha, las cinco velocidades, con la activa marcada; la letra a su tamaño (sin cortes ni montada) a 1600 × 900, y que a 1920 × 1080 todo crece un 20 % sin salirse.
   - Con el ratón sobre la fecha, la frase entera del tiempo; sobre la asamblea, la línea del texto.
4. **Los avisos** (abajo a la izquierda, como mucho cinco, el más nuevo arriba): las novedades del día con su fecha en versalitas; los que piden algo (la víspera de la asamblea, un robo) más grandes y con el filo. Pulsar uno de una casa o una persona lleva la cámara allí y abre su ficha; el de la víspera lleva a la croa y abre la asamblea. Se apagan solos al día siguiente (los que piden algo, a los tres días o al pulsarlos). Las novedades sin persona ni casa todavía no llevan la cámara a ningún sitio (falta ese dato en `galsim_line`; está pedido).
5. **La selección (criterio 5):**
   - clic en una persona, en una cabaña, en un animal: su ficha a la derecha. En el registro, `Lethes U2-5: ficha en N ms (la peor ...)`: **objetivo ≤ 200**. Apunta la peor tras unas 20 fichas, a ×1 y a ×3;
   - doble clic en una persona: la cámara la sigue (mover la cámara la suelta); la G ya no hace nada;
   - clic derecho en una persona: el menú corto con su nombre (Ficha y Seguir con la cámara; Llevar y ¿Qué se sabe? en gris, con su porqué al pasar el ratón);
   - clic en el suelo vacío: se cierra la ficha. Esc cierra el menú, la ficha y el panel, por ese orden.
   - Apunta si alguien cuesta de pinchar de lejos (el disco mínimo es de 12 px, `MinPickPixels` de `ALethesHud`) o si una cabaña «tapa» a quien está delante.
6. **Las fichas:** la de la obra 5 como en la lámina (OBRA 5, «Cabaña de postes y barro», «casa de Boutius [59] · …», el estado con su barra de avance y la marca de «para entrar a vivir», las tareas y, debajo, la gente de su casa); la de una persona, su línea de «gente», su agenda y sus oficios; la de una casa, su gente y su despensa; la del rebaño, las especies del castro y la línea de esa casa. Los botones de abajo (Seguir con la cámara, Su casa, Su rebaño, Su cabaña, Mirar, Encargar…) hacen lo que dicen.
7. **Los paneles** (C, J, N, R o los botones de abajo):
   - Castro › Despensa como en la lámina: cada casa en su fila, cada cifra con su semáforo, lo común arriba, el castro abajo y la leyenda;
   - Asamblea: el catálogo de la próxima con «·» en lo de siempre y Sondear, Proponer e Insistir en cada opción. Sondear da las casas y sus razones abajo y en el panel; Proponer, una orden (sale en «mis órdenes» del panel);
   - Zonas: «Sugerir zonas» y «Los sitios» responden con las palabras del texto; en la línea, `zona caza collado` + Intro, y la respuesta aparece. «Encargar…» desde la ficha de una persona deja `encargo <n.º> ` escrito para acabarlo;
   - Crónica: las novedades vistas, la más nueva arriba.
8. **Una vida** (`-Vida`, comparada con `kit-una-vida.jpg`): las tres tarjetas; al elegir Comea, arriba «MAÑANA · 21 de marzo de 300 a. C. · Comea (33 años), de la casa de Burnus» y «Se espera de ti: moler.»; abajo Seguir y Rueda (Q). Con F, o Seguir, hasta la tarde del 22: Reburra en el subtítulo con sus tres respuestas (1–3 también las da). Q abre la rueda: el sector bajo el ratón se ilumina, el centro dice cuál y la tarea; «Subir al organizador» y «Lo que llevas» en gris; «Hablar con…», «Hacer otra cosa» e «Ir a…» abren su lista a la derecha. De noche: Dormir, Dormir aquí y Velar.
9. **El coste:** `stat unit` con el panel de la despensa y la ficha abiertos frente a cerrados (el desenfoque del cristal cuesta en la GPU; si pasa de 1 ms, se quita en `MakePanel`). En el registro, el tiempo de lectura de la foto (`GetLastReadMilliseconds`) con fichas abiertas.
10. Apunta aquí el resultado, con capturas de las dos pantallas junto a las láminas, en una rama `claude/pc-interfaz`.

**Añadido al kit (Xoán, 22-12, rama `claude/xoan-interfaz-2`):** `interfaz.ps1` importa también las cuatro casillas de las tareas (`casilla_vacia`, `_a_medias`, `_hecha`, `_hoy`, con la regla de elección en su «regla» del manifiesto) y los 30 retratos provisionales de `game/Fuentes/Retratos` en `/Game/Interfaz/Retratos/T_retrato_*` (la regla para elegir uno estable por persona está en «eleccion» de su manifiesto). La línea del registro termina en «… N retratos»: deben ser 30. Hasta que Antía las use en la ficha, siguen saliendo «[x]» y el icono en el aro. **Despensa v2 (X1, X3; decisión 0084):** también los cinco estados (`estado_<escasez|justo|suficiente|ano_malo|sobra>_16/_28`, con su `_dudoso` de borde discontinuo, y `estado_sin_*`), las marcas de las gráficas (`marca_*`), los filtros (`filtro_*`, 9 cortes), `miga_separador`, `franja_prevision` (mosaico en los dos ejes) y `tramo`; colores `est_*` en la paleta y cómo se dibujan las gráficas en «despensa_v2.graficas» del manifiesto. Láminas: `docs/capturas/interfaz/despensa-v2-*.jpg`.

### 3.28 ⏳ Por compilar en el PC: la despensa v2 por la interfaz C (D5; Antía, 24-12-2026; rama `claude/despensa-d5`)

**Qué es:** lo que necesita el panel nuevo de la despensa (tarjetas, «qué hay», barras por casa, gráficas A y D, el mes que viene) llega ya a Unreal como datos y palabras del texto (ADR 0045, «Bloque 4 ampliado»). **Todavía no se ve nada nuevo:** el panel lo dibuja D7. Esta tarea es solo comprobar que compila y que la foto trae los datos.

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/despensa-d5`, o `main` cuando esté integrada):
```powershell
cmake --preset unreal
cmake --build --preset unreal --target galsim_core galsim_text
python tools\validar_unreal.py
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 120
```
Hay que **recompilar las dos bibliotecas del núcleo**: `c_game.h` trae funciones nuevas (`galsim_game_larder_*`) y sin ellas el editor no enlaza.

**Qué mirar:**
1. **Que compile** el plugin: `GalSimTypes.h` (las `FGalSimLarder…` nuevas, con campos `int64` en Blueprint), `GalSimWorker` (`WatchLarder`, `PublishLarder`) y `GalSimSubsystem` (`WatchLarder`, `GetLarderView`). Si UHT se queja de algún `int64` en Blueprint, se cambia ese campo a `int32` (las cifras caben).
2. Nada cambia en pantalla ni en el registro; el tiempo de lectura de la foto (`GetLastReadMilliseconds`) es el de antes mientras nadie llame a `WatchLarder`.
3. Apunta el resultado en una rama `claude/pc-despensa-d5`.

### 3.29 ✅ Las huellas que borra la lluvia en Unreal: montadas en el portátil (26-12); falta juzgarlas en el PC del hermano (U3c; Xoán, 24-12-2026; rama `claude/xoan-huellas`)

**Qué es:** calcas (decals) **propias** de huella en barro para el robo de U3c: vaca, oveja, cabra, cerdo, pie descalzo y zapato bajo de cuero, cada una en tres pasos (`Fresca`, `Media`, `Perdida`), y una tira de rastro de 6,4 × 0,8 m (tres vacas y dos personas) para verla de lejos. En `game/Fuentes/Huellas/` (84 PNG y `manifiesto.json`, 14 MB); lámina `docs/capturas/render/huellas-barro.jpg`. **No hay importador todavía**: es poco y se hace a mano o con el de la interfaz cuando Antía monte el robo.

> **Montado en el portátil (26-12-2026, noche; rama `claude/pc-portatil`).** Lámina: `docs/capturas/unreal/sitios-huellas-herramientas-portatil.jpg` (arriba a la derecha y abajo a la izquierda; colores provisionales).
> - **Cómo:** `cabanas.ps1 -Solo Huellas` importa los mapas BC, N y ORM y hace `M_Lethes_Huella` con 21 instancias. `ALethesTracks` pone el rastro del día del robo y hasta 5 días después: calcas sueltas a menos de 15 m de la cámara y la tira más lejos (solo si se llevaron vacas). El núcleo da el estado (`galsim_world_theft_cases` → `FGalSimTheft`); cada día de lluvia posterior lo baja un paso.
> - **El rastro sale del corral de la casa robada y sigue el camino más cercano hasta 90 m; ahí acaba.** Hacia dónde fueron lo dice el texto: la interfaz no da el rumbo y la imagen no debe inventarlo.
> - **Probado:** robo del 13 de abril (una vaca, dos personas), con el paso que da el núcleo (`Perdida`) y, forzados con `huellas:2:0` y `:1`, los otros dos. Pie y zapato izquierdos en espejo.
> - **Falta:** rastro sin vacas y con más de una cabeza; el relieve POM (`_H` sin importar); el coste de unas 300 calcas; el suelo de verdad (hoy va sobre el color plano del terreno). `Trail` 5 (río) se ve igual que los demás: el río queda fuera de los 90 m.

**Pasos (cuando toque U3c):**
1. Importar `game/Fuentes/Huellas/*.png` en `/Game/Castro/Huellas`. `_BC`: sRGB (alfa = opacidad). `_N`: Normalmap, **sin** invertir el verde (ya va en DirectX). `_ORM`: sRGB apagado, compresión Masks. `_H`: Grayscale/HDR de 16 bits, sRGB apagado (solo si se usa POM).
2. Material `M_Lethes_Huella`, dominio Deferred Decal, modo DBuffer Translucent Color, Normal, Roughness: opacidad = alfa de BC; color × R de ORM; rugosidad = G de ORM. Una instancia por huella y paso (`MI_Huella_<Especie>_<Paso>`).
3. Tamaño de la calca: `calca_cm` del manifiesto (16 cm la vaca, 10 cm oveja, cabra y cerdo, 32 cm pie y zapato; la tira 640 × 80 cm), con unos 4–6 cm de profundidad de proyección. La punta mira a −V de la textura; el pie izquierdo, espejando U.
4. Qué paso pinta cada robo: tabla `estado_del_rastro` del manifiesto (del `TheftCase` del núcleo: `dawn` y `night_rain`). Lo tiene que leer la capa C (hoy `night_rain` no sale por la interfaz C: pedido a Antía).

**Qué mirar:** que de cerca (2–5 m) la vaca se lea como pezuña partida y el pie con sus dedos; que con luz rasante de mañana el normal dé hondura sin brillo de plástico (si brilla, subir G de ORM); que la tira de lejos no se vea repetida (si se ve, alternar con la tira espejada); y el coste de unas 300 calcas en pantalla en calidad baja (`stat gpu`, apartado DBuffer).

### 3.30 ✅ Colocar cabañas y campos: elegir el sitio de cada cabaña y las zonas pintadas en el suelo, montados en el portátil (26-12); falta juzgarlos en el PC del hermano (U3b, decisión 0085 46a; Xoán, 24-12-2026; rama `claude/xoan-solares`)

**Qué es:** lo de arte para elegir el sitio de cada cabaña entre los que marca la ayuda y pintar campos y pastos (`demo-unreal.md` §15.1). En `game/Fuentes/Solares/` (33 FBX, 6 PNG y `manifiesto.json`); los 4 iconos de la ayuda, en el kit (`game/Fuentes/Interfaz/ic_ayuda_*.png`); lámina `docs/capturas/render/solares-juego.jpg`. **No hay importador todavía**: los FBX van con el de las cabañas (mismo contrato) cuando Antía monte U3b.

> **Elegir el sitio, montado en el portátil (26-12-2026, noche; rama `claude/pc-portatil`).** Misma lámina que §3.29 (arriba a la izquierda).
> - **Cómo se juega:** el día que una casa abre su cabaña el tiempo se para una vez y sale la tarjeta (el primer día, con las nueve casas). Se pulsa una casa: la cámara baja a la croa y sus sitios marcados salen con cordel, remate, icono, número y palabra; los demás, solo con estacas. Al pasar el ratón, la cabaña fantasma y la ficha. Un clic da el sitio (`sitio <casa> <n.º>`), la tarjeta se rehace y pasa a la casa siguiente. «Listo: que sigan los días» (o Esc) cierra. Se vuelve a abrir desde el aviso o desde Zonas («Elegir dónde va cada cabaña»).
> - **Código:** `ALethesSites` (en el suelo), `ULethesSitesWidget` (la tarjeta y las palabras) y `ALethesHud` (`OpenSites`, `GiveSite`). El sitio y la puerta de la cabaña salen de `ALethesHut::PlotPose`, la misma función que la obra. En el núcleo, el panel nuevo `GALSIM_PANEL_SITES` («sitios»): la tarjeta del parte es la de la mañana y no cambiaba al dar un sitio.
> - **Importación:** `cabanas.ps1 -Solo Solares`: `CABANAS: OK 11 piezas`, con `M_Lethes_Fantasma` y los dos surcos como calco.
> - **Probado con `-Recorrido sitios+sitio:5+dar:5+sitio:12`** y arrancando sin recorrido (el tiempo se para solo). **Sin probar: el ratón de verdad**, la tarjeta corta de una sola casa, el rayado de «no se puede» (en el año 1 caben todas) y colocar en años siguientes.
> - **Provisional, para Roi y Xoán:** los rótulos `elegir_sitios` y `sitios_listo`; el cordel va con el color del estado, sin multiplicarlo por la fibra como pide el manifiesto (así, a ojo, quedaría muy oscuro; sin comparar); la veladura es floja sobre suelo claro (el material no pudo deshacer la exposición: aviso al importar); en el año 1 casi todos los sitios tienen ya la obra empezada encima y las estacas se pierden entre los postes.

> **Las zonas en el suelo, montado en el portátil (26-12-2026, 23:00).** Lámina: `docs/capturas/unreal/zonas-en-el-suelo-portatil.jpg` (el suelo y los árboles, provisionales).
> - **Cómo se juega:** con el panel de Zonas (N) abierto se ven el contorno y el nombre de cada sitio del valle. Los campos salen por parcelas, con su veladura si alguna casa los tiene; los pastos y lo demás, si están marcados (más flojo, lo que se marca mañana). Al pasar el ratón sale la ficha del sitio; con un clic se queda, con botones para marcar lo que cabe allí, elegir la casa a la que se ofrece un campo, ofrecerlo a otra o quitar una zona. «Ver desde arriba» sube la cámara a 400 m. Esc suelta el sitio.
> - **No se pinta celda a celda:** el núcleo reparte el trabajo por sitios con nombre, no por superficie. Se elige el sitio y la pintura enseña lo que ocupa.
> - **Código:** `ALethesZones` (una sola calca sobre todo el recorte, con una máscara de una celda de 2 m por punto), `ULethesZonesWidget` y `ALethesHud::TickZones`. En el núcleo, `galsim_game_zones`, `galsim_game_zone_kinds` y `galsim_game_zone_text`; las frases son las de «zona», «zonas» y «monte», y cada botón manda la orden del texto. Material `M_Lethes_Pintar`: `cabanas.ps1 -Solo Pintar` lo rehace en un minuto.
> - **Probado con `-SinVentana -Recorrido zonas+arriba+orden:zona_sugerir+zona:veiga_del_rio:campo`** (`:cerca`, a 6 m): 12 sitios y 21 parcelas; el punto de trabajo cae en su sitio en los 12. De 16 a 17 ms por fotograma en el portátil, con la pintura puesta. **Sin probar: el clic de verdad** en el suelo y en los botones.
> - **La braña alta y el collado** quedan fuera de los 2 × 2 km del relieve fino: no se ven ni se pulsan; se marcan escribiendo la orden en el panel.
> - **Para Roi, provisional:** los rótulos `marcar_aqui`, `campo_para`, `ofrecer_campo`, `quitar_zona`, `volver` y `zonas_desde_arriba`; que la pintura salga siempre con el panel de Zonas abierto; y que, con varias cosas marcadas en un sitio, se pinte solo una (el pasto antes que la leña).
> - **Para Xoán:** el color de los campos es casi el del suelo de labor provisional (de cerca solo se distinguen por el contorno); leña, caza, pesca, recolección y piedra comparten un color hueso sin dibujo propio.
> - **En las medidas el tiempo no se para:** `primera.ps1` pasa `-LethesSinParar` con `-Recorrido`, `-Seguir`, `-Velocidad` o `-SinVentana`; con ventana y sin nada de eso, añade `-SinParar`.

**Pasos (cuando toque U3b):**
1. Importar `SM_Solar_*` como las cabañas (`/Game/Castro/Solares`, 1 unidad = 1 cm, LOD de pantalla del manifiesto). Slots nuevos: `cordel` (material `M_Lethes_Cordel` con el parámetro Estado y los colores de `estados_solar`) y `ramo` (retama verde); los demás, los de biblioteca de las cabañas.
2. `M_Lethes_Fantasma` según `fantasma` del manifiesto (Translucent, Unlit, Fresnel para el contorno, rayado a 45° en WorldPosition para «no se puede»), aplicado a `SM_Fantasma_D4|D5` (una cáscara del tamaño de la cabaña; el LOD2 de la cabaña se abombaba como una cebolla con veladura), una sola cara (no two sided), sin sombra ni colisión. Dos instancias: `MI_Fantasma_SePuede` y `MI_Fantasma_NoSePuede`.
3. La capa de pintar: `T_Pintar_*` (blanco con alfa, Tiling, con mips) en `M_Lethes_Pintar`, como calco del terreno o como capa del material del terreno (lo decide Antía con la mejora 6 de `referencias-distancias.md` §4): celdas de 2 m, losa girada un múltiplo de 90°, la rejilla `T_Pintar_Losa` encima y `T_Pintar_Borde` por el contorno; tinte de `pintar.tipos`, opacidad 0,3–0,35; la rejilla, 0,4 de cerca y fundida a 0 entre 30 y 60 m de la cámara (muaré).
4. El surco: en llano, el FBX `SM_Solar_*_Surco`; en ladera, el calco `T_Solar_D4|D5_Surco` (color sRGB con alfa, cuadrado de `calco_cm`, proyectado desde arriba unos 30 cm).

**Qué mirar:** que de lejos (cámara del gestor a 40–80 m) el solar se lea por el cordel claro y el remate, sin parecer un holograma; que la cabaña fantasma no tape a la gente ni haga sombra y que «no se puede» se distinga en gris (captura en blanco y negro); que la capa de pintar deje ver la hierba debajo (veladura, no color plano) y que la rejilla de 2 m no haga muaré a media distancia (si lo hace, fundir `T_Pintar_Losa` con la distancia); y el coste de 13 solares con cordel LOD0 a la vez (unos 2 000 triángulos cada uno).

### 3.31 ⏳ Las herramientas de mano de la primera persona, con sus sockets de agarre, por probar en el PC (U4a, decisión 0085 48b; Xoán, 25-12-2026; rama `claude/xoan-herramientas`)

**Qué es:** las 10 herramientas para verlas a 40 cm en la mano (`demo-unreal.md` §15.1): hoz, hacha, azada de madera, cántaro, cesto de mano, huso con fusayola, lanza, caetra, cuchillo y palo. En `game/Fuentes/Herramientas/` (30 FBX en cm, LOD0 para la mano y LOD1–2 para cuando las lleva otro, y `manifiesto.json`); lámina `docs/capturas/herramientas-mano.jpg` (Blender, no Unreal). Cada agarre es un socket: el FBX trae vacíos `SOCKET_<nombre>` hijos de la malla y el manifiesto, en «agarres», su ubicación y rotador de Unreal.

> **En la mano, montado en el portátil (26-12-2026, noche; rama `claude/pc-portatil`).** Misma lámina que §3.29 (abajo a la derecha).
> - `ALethesPerson::SetTool` pega el socket `Agarre_D` de la herramienta a la palma derecha, calculada con los huesos de la mano (probado solo con el maniquí). La herramienta no encoge con la talla de quien la lleva. El cesto de espalda va detrás del cuerpo.
> - **Qué lleva cada uno** sale de `game/Datos/gestos.json` («objeto»), con la tabla de Iria (`decoracion-y-objetos-personales.md` §2.8): azada al cavar, hoz al segar, hacha con la leña, palo con el ganado y cesto al acarrear. **Para Iria:** a quien persigue un robo le he puesto lanza; dice si vale o mejor lanza y palo.
> - **Probado:** palo (en la partida), hoz, azada, lanza y cesto (con `mano:<pieza>`). El hacha, sin mirar.
> - **Falta:** los gestos (hoy el brazo cuelga y el mango apunta hacia delante y abajo); la primera persona; las dos manos (`Agarre_I`), la caetra, el cántaro en la cabeza y las vainas al cinto (§3.33); y que no haya más hachas que casas.

**Pasos:**
1. `primera.ps1` o el importador de las cabañas (`tools/unreal/cabanas_importar.py`) ya las trae a `/Game/Castro/Herramientas`, sin colisión; la línea del veredicto dice «sockets N (M hechos desde el manifiesto)» por pieza. Si M no es 0, el importador de FBX de esta versión no leyó los vacíos y los creó desde el manifiesto: comprobar a ojo uno (la hoz) en el editor de la malla, pestaña Socket Manager.
2. En un nivel de prueba, poner cada malla en la mano del maniquí con `AttachToComponent` al socket de la mano y luego el socket de la herramienta encima (convenio del manifiesto, «agarres_convenio»: X a lo largo del mango hacia lo que trabaja, Z hacia la palma). Lo monta Antía con los gestos de U3a.
3. Materiales: los de biblioteca por slot (`hierro`, `madera_mango`, `madera`, `corteza`, `ceramica`, `cesteria`, `cuero`, `lana_tejida`, `barro_cocido`), con los canales de siempre (R oscuro, G barro, B desgaste: el filo, el mango pulido, el bruñido). El hierro, metálico y con pátina; la cerámica, oscura y bruñida (algo de brillo).

**Qué mirar:** con la cámara de la primera persona, que a 40 cm la hoz, el huso y la lanza no se vean facetados (LOD0 entre 600 y 10 000 triángulos; el cántaro es el más caro); que la mano cierre sobre el mango sin atravesarlo (grosores 2,5–3,6 cm, para palmas de 7,5–8,5 cm); que en la caetra el puño cierre sobre la correa de colgar, en el tramo que cruza el hueco del umbo (no tiene asa propia, dictamen de Iria del 25-12; en la malla el resto de la correa va floja por la espalda del escudo y, si en la guardia se ve mal que no suba al hombro, Antía puede tenderla con un cable entre los clavos y el hombro); que la hoz se lea de enmangue tubular, con el cubo abierto de hierro abrazando el mango; y si los LOD saltan al pasar otra persona con la herramienta a 5–15 m.

**Cambio del 26-12 (Xoán, rama `claude/xoan-lamina-punal`):** el mango de la hoz asoma ahora 10,6 cm bajo el cubo (antes 8,6; nota de Iria, 10–12 cm). Volver a importar `SM_Herr_Hoz_LOD0–2` (reimportar sobre los que haya en `/Game/Castro/Herramientas`); el socket `Agarre_D` no se mueve.

### 3.32 ⏳ Los interiores de las cabañas, de día, en la velada y de noche: montados en el portátil (26-12); falta juzgar la luz en el PC del hermano (U4a–U4, decisión 0085 48b; Xoán, 25-12-2026, 2.ª vuelta con el dictamen de Iria; rama `claude/xoan-interiores`)

> **Montado en el portátil (26-12-2026, noche; rama `claude/pc-portatil`).** Lámina: `docs/capturas/unreal/interiores-portatil.jpg` (colores provisionales, calidad baja).
> - **Cómo:** `FLethesInterior` lee `distribucion` y `estados` del manifiesto; `ALethesHut::ShowInside` pone las piezas con la cámara a menos de 8 m de la pared, solo en las cabañas donde duerme alguien; la puerta cerrada de la velada y la noche, a cualquier distancia. Sin hogar hecho no hay brasas; sin tejado, ni hollín ni lo colgado. Brasas con su parpadeo.
> - **Material `M_Lethes_Interior`** (suelo, hollín, brasas, helecho, sayo): `Edad`, `Brillo` y ceniza en G. La exposición se acota dentro en la velada (EV100 3 a 5) y la noche (2 a 4): `EveningEv` y `NightEv` de `ALethesScene`.
> - **El sol del nivel es de 10 lux** (el de verdad, 100 000): de día las brasas bajan en esa proporción, o alumbraban como otro sol. Si el nivel pasa a lux reales, se ajusta solo.
> - **Probado:** `CABANAS: OK 22 piezas` (4,4 min); D4 y D5 con `-Recorrido interior:4:noche` (o `:puerta`, `:fuera`; `interior:real`, la primera habitada de la partida; `aviso` adelanta hasta el próximo aviso). 22 a 26 piezas por cabaña; de 80 a 290 ms la primera vez que se carga (un tirón, por precargar) y 2 a 35 ms después. En la partida, solo de día: la velada y la noche se han visto en la cabaña de prueba.
> - **Fallos de antes encontrados y arreglados:** (1) la gente acababa **de pie sobre los tejados**: las cabañas de muestra del editor, ocultas en el juego, contaban como suelo (`LethesGround::TraceZ` ya no mira lo oculto); (2) el relieve asomaba por el suelo de la cabaña: el suelo y lo de dentro suben a lo más alto del solar (10 a 18 cm en tres de la partida, tope 35) y la gente pisa ahí; (3) `cabanas.ps1 -Solo …` dejaba sin material común a las piezas de las demás carpetas (salían en ajedrez): ahora las rehace, y `-Solo Materiales` hace solo eso.
> - **Falta:** entrar de verdad (la cámara del gestor no baja de 5 m; llega con la primera persona, U4a); la noche del nivel (el sol no se mueve); la niebla de humo; el día con Lumen (en calidad baja la luz del cielo atraviesa las paredes); sentarse y dormir en sus sitios (`sitios`; hoy la gente está de pie, a veces sobre el lecho o el fuego); ver una cabaña con `Edad` 1 (la edad ya cuenta desde la primera noche habitada, 26-12); y la puerta que da cuesta arriba queda medio tapada por el terreno (allanar el relieve; Xoán).

**Qué es:** lo de dentro de las cabañas de 4 y 5 m para verlo con tus ojos a 1 m y a 5 m (`demo-unreal.md` §15.1): suelo, banco corrido de tierra, lechos de helecho seco con el sayo encima, hogar de día y de la velada (lumbre viva) y de noche (tapada), leña, vara de colgar con carne de cerdo ahumada y manojos de saúco, malva y milenrama, hollín bajo la cubierta, clavijas (de noche sin el sayo y con el hacha), puerta cerrada con una piel vieja en una vara y, en la de 4 m, el telar desmontado. En `game/Fuentes/Interiores/` (63 FBX en cm y `manifiesto.json`); lámina `docs/capturas/interiores-cabana.jpg` (Blender, no Unreal); dictamen de Iria en `game/Fuentes/Interiores/README.md`. Las piezas `SM_Int_D4_*` y `SM_Int_D5_*` tienen el pivote en el centro de la cabaña y van con ella; el resto y los objetos de `Objetos` y `Herramientas` se colocan con la «distribucion» del manifiesto (posición y yaw de Unreal ya con la Y invertida, y «estado»: `ambos` o `dia`, `velada`, `noche` unidos con `+`).

**Pasos:**
1. El importador de las cabañas (`tools/unreal/cabanas_importar.py`) ya las trae a `/Game/Castro/Interiores`; solo el banco lleva colisión.
2. Colocarlas (Antía, en `LethesHut.cpp` o en un actor de interior): con la cámara dentro o a menos de unos 8 m, las piezas de su tamaño y las filas de la distribución del estado de luz que toque. El hogar del interior sustituye a `SM_Vivienda_D<n>_Hogar` y la puerta cerrada a `SM_Vivienda_D<n>_Puerta` («sustituye»).
3. **La edad de la cabaña** (petición de Iria también a Antía): un parámetro de material `Edad` (0 = recién hecha, el año 1; 1 = tras uno o dos inviernos) que escala el R de `suelo` y `hollin`, lleva `hollin` de pardo mate a negro con brillo y, si se puede, oscurece el R de la cara de dentro del barro y de la cubierta. `SM_Int_D<n>_Hollin_Harapos` («edad_minima» 1) solo sale con Edad 1.
4. Materiales por slot, con los canales de siempre. **`brasas`** con emisivo = B² × naranja (≈ 1, 0,24, 0,035) × intensidad (unos 2 de día y en la velada, 1,6 de noche) y un ruido lento que lo haga latir; **`hollin`**, `helecho` y `lana_manta` de dos caras.
5. La luz y el humo de cada estado están en «estados» del manifiesto: de día, el Sky Light por la puerta y una luz pequeña en las brasas; en la velada, solo la lumbre (más viva); de noche, tres luces muy pequeñas al pie del montón de ceniza (nunca una encima). **La autoexposición, acotada:** la noche no puede subir hasta parecer el día.

**Qué mirar:** a 1 m, que el borde del banco, el lecho con sus frondes y los tallos bajo la cubierta no se vean facetados; a 5 m, que el LOD1 no salte; que de noche se vea el hogar y poco más; que lo colgado no dé en la cabeza (lo más bajo, a 1,86 m); que el lecho ancho de la de 4 m quede a 61 cm de la placa del hogar (Iria pide 60–80); que el suelo no flote ni se hunda en un sitio con pendiente (es casi plano); y el coste: un interior a LOD0 son unos 26 000 triángulos más unos 10 000 de los objetos, y solo debe verse el de la cabaña donde está la cámara.

### 3.33 ⏳ Segunda tanda de piezas: jabalina, puñal y vainas al cinto, cántaro pequeño, huso en el banco y la casa dormida, por probar en el PC (U4a–U4; Xoán, 26-12-2026; rama `claude/xoan-piezas`)

**Qué es:** seis piezas nuevas en `game/Fuentes/Herramientas/` (`SM_Herr_Jabalina`, `SM_Herr_Punal`, `SM_Herr_Punal_Vaina`, `SM_Herr_Cuchillo_Vaina`, `SM_Herr_Cantaro_Pequeno`, `SM_Herr_Huso_Tumbado`) y dos en `game/Fuentes/Interiores/` (`SM_Int_D4_Yacijas_Durmiendo`, `SM_Int_D5_Yacijas_Durmiendo`), con tres LOD y su entrada en cada manifiesto. Lámina `docs/capturas/piezas-segunda-tanda.jpg` (Blender, no Unreal).

**Pasos:**
1. El importador (`tools/unreal/cabanas_importar.py`) las trae como las demás; comprobar que llegan los sockets nuevos.
2. **Las vainas no se agarran** (Antía): el personaje necesita un socket de cinto en la cadera (X a lo largo del cinto, hacia delante; Z hacia fuera del cuerpo). La vaina se pega ahí por su socket `Cinto`; el cuchillo o el puñal envainado se pegan a la vaina en el socket `Cuchillo` o `Punal` **con su propio pivote y sin girar más**. Al sacar el arma, pasa de ese socket a la mano (`Agarre_D`).
3. `SM_Herr_Huso_Tumbado` ya está en la «distribucion» de los interiores, en el banco (fila nueva en D4 y D5).
4. `SM_Int_D<n>_Yacijas_Durmiendo` (estado `noche`) **no está en la distribución**: es la alternativa al gesto «dormir» cuando no se ponen personas animadas en los sitios `dormir` (de lejos o mientras no haya postura tumbada). Si se usa, sustituye a `SM_Int_D<n>_Yacijas`, quita esas personas y no pone `SM_Piel_Lecho` encima. Lleva un slot nuevo, **`pelo`** (castaño oscuro, mate con algo de brillo).

**Qué mirar:** que el puñal envainado asome solo desde la guarda y el cuchillo solo con la cacha, sin atravesar la vaina; que la vaina no se meta en la pierna al andar; que la jabalina en la mano quede equilibrada (pivote a 93 cm del pie); que el huso apoye en el banco sin flotar; que la casa dormida, de noche y con la exposición acotada, se lea como gente bajo los sayos y no como bultos (en la lámina, con la luz de la velada, se lee a medias). Coste: la casa dormida a LOD0 son 12 900 (D4) y 14 100 (D5) triángulos, unos 5 800–6 400 más que los lechos solos.

### 3.34 ⏳ Por compilar en el PC: los sitios de las cabañas por la interfaz C (U3b, colocar; Antía, 25-12-2026; rama `claude/colocar`)

**Qué es:** la parte de núcleo de U3b (`construccion.md` §5.8, P1480–P1489). El día que una casa abre su cabaña (en el año 1, todas el día de la llegada), la foto trae las casas de la tarjeta y, para cada una, todos los solares del castro con su estado (bueno, sirve, malo), su razón principal (llano, abrigo, agua, piedra o ninguna), su puesto entre los marcados (1–3), si está libre y la ficha de pasar por encima, en palabras del texto (`FGalSimSitesView`, `UGalSimSubsystem::GetSites`). Elegir es `SendCommand("sitio <casa> <n.º>")`. **Todavía no se ve nada nuevo:** las estacas, el remate y el icono con su palabra como widget sobre la estaca central (lo que pide Xoán) se montan con su arte de §3.30.

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/colocar`, o `main` cuando esté integrada):
```powershell
cmake --preset unreal
cmake --build --preset unreal --target galsim_core galsim_text
python tools\validar_unreal.py
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Relieve ano1 -Calidad baja -Jugar -SegundosJuego 120
```
Hay que **recompilar las dos bibliotecas del núcleo**: `c_game.h` trae `galsim_game_sites`, `galsim_game_site_houses`, `galsim_game_site_sheet` y `galsim_game_site_label`.

**Qué mirar:**
1. **Que compile** el plugin: `GalSimTypes.h` (`FGalSimSitePlot`, `FGalSimSitesView`), `GalSimWorker` (`PublishSites`) y `GalSimSubsystem` (`GetSites`).
2. En el primer día, `GetSites().Houses` trae las casas de la fundación y `Plots` sus solares (28 por casa en Castrolandín); un día después, vacío. El tiempo de lectura de la foto (`GetLastReadMilliseconds`) sube solo ese día.
3. Apunta el resultado en una rama `claude/pc-colocar`.

### 3.37 ✅ (en el portátil; falta juzgarla en el PC del hermano) La ropa provisional sobre el maniquí: túnica y sayo, vestido y manto, túnica de niño (U2a, `arte/demo-arte.md` punto 5 y §2.11; Xoán, 27-12-2026; rama `claude/xoan-ropa-maniqui`)

**Qué es:** seis prendas propias hechas en la nube (`tools/render/ropa_maniqui.py` → `game/Fuentes/Ropa/`, 6 FBX en cm y su manifiesto) para que la gente deje de ser maniquí pintado: `Tunica_H` y `Sayo_H` (ellos desde los 14), `Vestido_M` y `Manto_M` (ellas desde los 14), `Tunica_Nino` y `Tunica_Nina`. Cada persona lleva las suyas como **seguidoras del cuerpo** (`SetLeaderPoseComponent`): no tienen animación propia y se mueven con el andar, el estar y los gestos del maniquí. El color, los dibujos (bandas, cuadros o cenefa) y lo gastado no van en la malla: los pinta el material `M_Lethes_Ropa` y los elige `ALethesPerson` por sexo, edad y casa (`LethesPersonClothes.cpp`; las mujeres de una casa tejen el mismo dibujo, y lo lleva más o menos la mitad). Render de la nube: `docs/capturas/render/ropa-maniqui.jpg`; lámina para Iria: `docs/capturas/render/ropa-maniqui-lamina.jpg`.

**Cómo encaja sin el maniquí en la nube:** cada prenda está hecha sobre un cuerpo sustituto (MakeHuman, CC0) de la altura del maniquí (180 cm Manny; 170 Quinn, **sin medir**) en la pose A. El manifiesto lleva las articulaciones de ese cuerpo; `tools/unreal/ropa_crear.py` lee las de verdad de `SKM_Manny_Simple` y `SKM_Quinn_Simple` y **mueve cada vértice de unas a otras** (`tools/unreal/ropa_ajuste.py`, el mismo código que se prueba en la nube con `--comprobar`). Después copia los pesos del cuerpo (Geometry Script), aplica las reglas del manifiesto (la falda no se abre entre las piernas; el sayo y el manto siguen los hombros y solo a medias el antebrazo) y crea `/Game/Castro/Ropa/SKM_Ropa_<prenda>` sobre el esqueleto del maniquí, con 3 LOD por reducción (100, 40 y 15 %) y **sin Nanite** (0090). Presupuesto (0097, unas 55 personas): ≤ 4 500 triángulos por persona en LOD0 (hoy 4 306 ellos y 4 414 ellas), unos 650 en LOD2.

**Órdenes** (PowerShell, en la carpeta del proyecto, con la rama ya junta):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\maniqui.ps1            # si aún no está el maniquí
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1 -Solo Gente  # el material del cuerpo (ya hecho el 26-12)
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1 -Solo Ropa   # la ropa: unos minutos
python tools\validar_unreal.py
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Portatil -SoloJugar -SegundosJuego 120
```
Hay que **compilar el editor** (`primera.ps1` lo hace): cambian `LethesPerson.h/.cpp`, `LethesScene.cpp` y el archivo nuevo `LethesPersonClothes.cpp`. El `.uproject` activa ahora **GeometryScripting** (complemento del motor; lo necesita `ropa_crear.py`).

**Qué mirar:**
1. **La línea de `-Solo Ropa`:** `CABANAS: OK 6 prendas en /Game/Castro/Ropa (pesos transferidos; LOD 3,3,3,3,3,3)`. Antes, en el registro, `Ropa: SKM_Manny_Simple, N huesos; las articulaciones del sustituto difieren hasta X cm`: apunta X (si pasa de unos 8 cm, el cuerpo sustituto está lejos y conviene rehacer las prendas con las medidas de verdad). Deja también **`game/Fuentes/Ropa/esqueleto_pc.json`** (la pose de referencia de los dos maniquíes, solo números): **súbelo** en la rama, que con él afino la ropa en la nube.
2. **Si falla:** cada llamada de Geometry Script se busca por su nombre y el registro dice cuál no existe en la 5.9 (`Geometry Script sin …`). Si es `transfer_bone_weights_from_mesh`, la ropa sale igual con pesos por distancia a los huesos («pesos por huesos» en la línea). Si es `create_new_skeletal_mesh_asset_from_mesh` u otra imprescindible, apunta el nombre exacto que tenga en la 5.9 (en el editor, `dir(unreal.GeometryScript_…)`), o deja solo `esqueleto_pc.json` subido: con él hago en la nube FBX ya pesados sobre ese esqueleto (plan B, media jornada mía).
3. **En el juego** (`-Portatil`, y si se puede una captura en el plano B, la croa a pie): nadie en blanco ni con «pantalón» pintado; ellos con túnica a la rodilla y sayo oscuro abierto por la derecha; ellas con vestido a media pierna y manto; los niños con túnica clara. Que la ropa **no se despegue** del cuerpo al andar ni al hacer gestos (moler de rodillas y segar son los peores: la falda de ellas puede atravesar el muslo, y es lo esperable sin tela simulada); que las manos no rompan el sayo a cada paso; que **los fundidos lejanos** (P1036) funden también la ropa; que de noche, dentro de casa, no quede ropa sin persona.
4. **El coste:** la línea `JUEGO: OK` con 27 personas vestidas frente a la del 26-12 sin ropa. Si sube más de 2 ms, apúntalo.
5. **Qué falta:** la cara, el pelo y la ropa definitiva (MetaHuman, U2b–U4); calzado (de momento descalzos, como pide la biblia para el trabajo de verano); quitar el sayo o el manto en verano al trabajar; el manto sobre la cabeza de las mayores y con lluvia; las criaturas de pecho en un paño (hoy, túnica de niño en pequeño).

**Resultado (27-12-2026, portátil).** `CABANAS: OK 6 prendas en /Game/Castro/Ropa (pesos transferidos; LOD 3,2,3,2,3,3)`, un minuto a solas.
- **Articulaciones:** las del sustituto difieren hasta 8,5 cm en él y 11,0 en ella. `game/Fuentes/Ropa/esqueleto_pc.json`, subido. **Ojo:** `AnimPoseExtensions.get_reference_pose` da la pose del esqueleto, que es la de Manny también para Quinn; se lee ahora de cada malla.
- **Geometry Script en la 5.9:** están todas las funciones; varias devuelven primero la malla y luego el resultado (`pick`). `SkeletalMesh.lod_info` no se puede leer desde Python: los LOD salen con la reducción y las distancias por defecto.
- **La túnica, el vestido y las de niño** sientan bien a la primera, también en los gestos.
- **El sayo y el manto de los FBX no valen tal cual:** se hicieron con los brazos caídos, y al tomar los pesos del cuerpo con los brazos abiertos la esquina del sayo salía como un pincho y el cuerpo asomaba por la espalda. Se cortan en Unreal sobre el cuerpo de verdad y la prenda de debajo (`pelo_crear.cloak`, 720 triángulos): sayo prendido al hombro derecho y abierto por ese lado, manto al pecho, los dos con pliegues y fíbula. Los FBX siguen en `Fuentes/Ropa`, sin usar.
- **Cambios de Iria (§2.12), hechos en Unreal y en `ropa_maniqui.py`:** ocre `957040`; tres bandas solo junto al bajo; cuadros de 5,5 cm, con poco contraste y el hilo desigual; siete de cada diez teñidas; el sayo abierto. La lámina de la nube hay que rehacerla (**Xoán**).
- **Para Xoán e Iria:** la lana gris-parda `736e66` se veía azul bajo el cielo del juego; ahí va a `7a6b55`.

**Para Antía:** `ALethesPerson::Dress` y su paleta pasan de `LethesPerson.cpp` a `LethesPersonClothes.cpp`, sin cambiar lo que pintan cuando no hay ropa importada. Dos componentes nuevos (`Under`, `Over`) colgados de `Mesh`, con `bUseBoundsFromLeaderPoseComponent`; `SetFade` los funde también, y `SetHousehold` (lo llama la escena con `Person.Household` al nacer el actor y cada día) vuelve a vestir si cambia la casa. Las firmas por comprobar van con «PC: comprobar firma».

### 3.38 ✅ (en el portátil, 28-12) Las tarjetas de decidir en Unreal: el día 0 en el portátil (decisión 0098, ADR 0099; Antía, 28-12-2026; rama `claude/tarjetas-unreal`)

**Qué es:** cada decisión del día sale como una **tarjeta** a la derecha (título, lo que pasa, fichas, de 2 a 4 botones con su verbo y lo que traerá, «lo que harán», «Si no decides» y «¿Por qué?» plegado), las que esperan como **pestañas** a su izquierda y **«Lo que toca»** arriba a la izquierda, con «Cómo». Las palabras son del núcleo (las mismas que imprime `galsim_texto`); cada botón llama a `galsim_game_choose`, que da la orden del texto: **en Unreal no se escribe ninguna orden**. Mientras haya una tarjeta que para el tiempo, **el reloj espera** (también en «hasta el próximo aviso»); con `-SinParar`, `-Recorrido`, `-Seguir`, `-Velocidad` o `-SinVentana`, no. Medidas, piezas y colores: `docs/arte/tarjetas-unreal.md` (Xoán).

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/tarjetas-unreal`, o `main` cuando esté integrada):
```powershell
cmake --preset unreal
cmake --build --preset unreal --target galsim_core galsim_text
python tools\validar_unreal.py
powershell -ExecutionPolicy Bypass -File tools\unreal\interfaz.ps1   # importa las piezas nuevas del kit
& "$HOME\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" LethesEditor Win64 Development -Project="$PWD\game\Lethes.uproject" -WaitMutex -MaxParallelActions=4
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Portatil -SoloJugar -SegundosJuego 600
```
Hay que **recompilar las dos bibliotecas del núcleo** (`c_game.h` trae `galsim_game_cards`, `galsim_game_card_text`, `galsim_game_todo` y `galsim_game_choose`), **volver a importar el kit de la interfaz** (49 piezas nuevas de Xoán: `tarjeta_marco`, `boton_opcion_*`, `cola_pestana_*`, `toca_marco`, `resalta_aro`, `porque_*` y 14 iconos; `interfaz.ps1` lee el manifiesto entero) y **compilar el editor** (`-SoloJugar` no compila: por eso va antes `Build.bat`; si el motor está en `C:\Program Files\Epic Games\UE_5.9`, cambia la ruta). Archivos de C++ que cambian: `GalSimTypes.h`, `GalSimWorker.h/.cpp`, `GalSimSubsystem.h/.cpp`, `LethesHud.h/.cpp`, `LethesHudWidget.cpp`, `LethesUi.cpp` y los nuevos `LethesCardWidget.h/.cpp`.

**Qué mirar en el día 0** (semilla 42, El común; el reloj está parado desde el principio):
1. **«Lo que toca»** arriba a la izquierda, bajo la barra: tres filas («Asamblea: mañana, 5 cosas por decidir», «Techo: 0 de 9 casas, hasta el 1 de noviembre», «Leña: para unos 10 días»), cada una con su icono; «Cómo» solo en las que abren una tarjeta. Pulsar «Cómo» abre esa tarjeta y hace latir un aro alrededor de sus botones unos 8 s. Se esconde si abres un panel de la izquierda (C, J, N, R).
2. **La tarjeta de las cabañas** a la derecha: «DÓNDE VA CADA CABAÑA», «parado» con el icono de pausa, la situación («Ocho quieren el llano; solo una puede tenerlo»), dos fichas («13 sitios libres», «9 empezadas») y dos botones: «Dejarles elegir» (con el fondo de «lo que harán» y el rótulo debajo) y «Elegir yo». Abajo, «Si no decides: cada casa va al mejor sitio libre.» y «¿Por qué?».
3. **«¿Por qué?»**: al pulsarlo se abre debajo el texto largo de hoy, el de `porque` en `galsim_texto` (las casas, lo que prefiere cada una, quién tiene empezada su cabaña en el sitio de otra), sin la línea de «sitios <casa>…» que manda escribir; con una barra si pasa de 260 px. Se pliega al pulsar otra vez o al cambiar de tarjeta.
4. **«Elegir yo»**: sale una tarjeta **por casa** («CABAÑA DE REBURRUS», «Prefiere el llano; si no, el de junto al agua.», «3 en casa») con los sitios por su nombre («El llano», «Junto al agua») y «Dejarle elegir». **La cámara sube sobre el cerro y se ven las estacas de esa casa**; con el ratón encima se resalta una y un clic en una estaca también la elige. Al pulsar un sitio, abajo sale la respuesta del texto («Hecho: «sitio 5 para la casa de Reburrus…»») y la tarjeta pasa a la casa siguiente. Ve casa por casa hasta el final; prueba también «Dejarle elegir» en alguna.
5. **La cola**: a la izquierda de la tarjeta, como mucho tres pestañas que asoman bajo el marco (las que paran el tiempo con el filo rojizo) y, si hay más, «y N más». Pulsar una abre esa tarjeta; arriba de la tarjeta, «2 de 12» (o los que sean). Cuando ya no quede ninguna de las cabañas, salen «Asamblea de mañana» y «Meta del año».
6. **El tiempo**: con una tarjeta que para, ni ×1 ni ×3 ni «hasta el próximo aviso» mueven el día (la línea del registro `galsim: hasta el proximo aviso, parada …: una tarjeta que para el tiempo`). Cuando no queda ninguna que pare, el reloj sigue solo, a la velocidad que tuviera.
7. **Botones en gris**: si alguno sale apagado (p. ej. una propuesta cuando la asamblea ya no admite más tuyas), lleva el porqué en cursiva con el icono de «no se puede», y no hace nada al pulsarlo.
8. **En el panel de la asamblea (J)**: donde había un botón por meta, ahora uno solo, «Decidir», que abre la tarjeta de la meta; las propuestas que ya tienen su tarjeta en la cola llevan «Decidir» en lugar de «proponer» (sondear e insistir siguen igual). En el panel de las zonas (N), «Elegir dónde va cada cabaña» abre la tarjeta.

**Capturas** (las guarda `primera.ps1` en `game\Saved\Capturas\`; si hace falta otra, `F9` o `HighResShot 1` en la consola): la del día 0 a los 20 s (`primera_juego_portatil.png`, con «Lo que toca» y la tarjeta de las cabañas), **una con «¿Por qué?» abierto** y **una de la tarjeta de una casa con sus estacas en el suelo**. Súbelas a `docs/capturas/unreal/tarjetas-*.png` en una rama `claude/pc-tarjetas`.

**Si no compila** (no se ha podido compilar en la nube): copia el primer `error C…` y el archivo. Lo más probable, en las líneas marcadas «PC: comprobar firma» de `LethesCardWidget.cpp`: `UButton::GetStyle()` (si no existe, `Button->WidgetStyle` o quitar el fondo de «lo que harán»: la tarjeta sigue funcionando) y `UScrollBox::SetScrollbarThickness` (se puede borrar esa línea). Si `validar_unreal.py` da error, que no siga: es una pieza o un rótulo que falta.

**Resultado (28-12-2026, portátil): el editor compila y las tarjetas se juegan.**
- **Firmas:** `UButton::GetStyle()` y `UScrollBox::SetScrollbarThickness` valen en la 5.9 tal como están. Kit: `INTERFAZ: OK 228 texturas, 228 pinceles, 5 fuentes, 4 cursores, 30 retratos`.
- **Ojo con el orden:** el editor se enlaza después de que acabe `galsim_text.lib`; si no, faltan `galsim_game_cards` y las otras tres.
- **Arreglado tras las primeras capturas:**
  - al decidir la última tarjeta de las cabañas se abría sola la pantalla antigua de los sitios (y paraba el tiempo);
  - la respuesta de un botón repetía la tarjeta siguiente con lo que hay que teclear;
  - «DóNDE», «CABAñA»: `FString::ToUpper` no toca las letras con tilde (`LethesUi::Upper`, en toda la interfaz);
  - el texto rozaba el marco y «parado» se cortaba: la sombra de la pieza va por fuera de los 560;
  - el aro de «Cómo» salía por dentro de los botones;
  - las líneas del «¿Por qué?» venían partidas a 100 letras, como en la consola;
  - al elegir casa por casa no se sabía qué sitio era cada uno: las estacas no se distinguen entre los armazones. Vuelven los rótulos de la pantalla antigua («11 agua», «5 Casa de Reburrus»), y la cámara mira hacia el otro lado para que la tarjeta no tape los sitios buenos.
- **Capturas:** `docs/capturas/unreal/tarjetas-dia0-portatil.jpg`, `tarjetas-porque-portatil.jpg` y `tarjetas-elegir-sitio-portatil.jpg`.
- **Para Xoán y Antía, las piezas de 9 cortes salen al doble en Unreal.** Slate dibuja los márgenes con el tamaño del PNG (que es ×2), no con el `ImageSize` del pincel (`ElementBatcher.cpp`). En la tarjeta está compensado (`Shadow` = 16 y el aro, 40). En lo demás del kit las esquinas y las sombras también salen al doble que en las láminas: o se exportan esas piezas a ×1, o se dan por buenas.
- **Para Antía y Roi, del texto de las tarjetas:** (a) «Junto al agua» lleva debajo «bueno · llano» en la de Reburrus; (b) «El sitio 7» no le dice nada a quien juega, aunque en el suelo ya se ve su número; (c) quedaría mejor si, con el ratón sobre un botón, se encendiera su sitio en el suelo: la tarjeta tendría que decir el número de sitio de cada botón.
- **Para probarlo sin nadie:** `primera.ps1 -Portatil -SoloJugar -SinVentana -SinCifras -Parar -SegundosJuego 60 -Recorrido "inicio+tarjeta:porque+tarjeta:como+tarjeta:2"`. `-Parar` deja que las tarjetas paren el tiempo también en un recorrido; `tarjeta:porque`, `tarjeta:como`, `tarjeta:siguiente` y `tarjeta:<n.º del botón>` pulsan lo mismo que el ratón.

**Lo que aún no está** (no es un fallo): las fichas que llevan la cámara a una casa (el núcleo aún no dice cuáles), el aspecto «aviso» de una ficha, las teclas 1–4 para elegir, la tarjeta del robo y la de los encargos (llegan después), y en Una vida no hay tarjetas. Las de la asamblea y la comida, desde el 28-12 por la tarde (§0).

### 3.39 ✅ (en el portátil, 28-12) Que la escena vaya con su hora: el montón y la cabaña crecen de día, el robo para de noche (`qa/unreal-sincronia.md` §4; Antía, 28-12-2026; rama `claude/unreal-sincronia`)

**Qué es:** la foto de cada día trae el estado del **final** de ese día, pero el reloj lo juega desde el alba. Antes, la leña y la capa de la cabaña salían al amanecer, antes de que nadie trabajara. Ahora la escena enseña lo que corresponde a cada momento:
- **la leña y la piedra** crecen a lo largo de las franjas, según la gente que hay en cada una en un sitio con zona de leña o de piedra. La piedra que gastan las obras baja con los que construyen. La leña que baja (la de la noche) baja de noche;
- **cada capa de una obra** crece según la gente que trabaja en ella en cada franja;
- **la siembra del día** se va poniendo losa a losa mientras siembran. **La siega** se ve al acabar los que siegan; antes, el campo seguía maduro todo el día y salía segado al alba siguiente;
- **las huellas de un robo** y **las reses que se llevan** se ven desde la noche del robo; antes salían por la mañana.

Si el núcleo no nombra a nadie en ese trabajo, el cambio se reparte entre la mañana y la tarde. **Todo esto es interpolado**: el núcleo da el día entero, no franja a franja. El **ganado** no se toca. El núcleo apunta por la mañana lo de la noche anterior (el robo, lo que trajo la partida), así que ya iba bien desde el alba.

**Las paradas, a su hora:**
- la tarjeta de las cabañas del día 0 espera **cuando la gente está en la croa** (la tarde, «Reunirse»), donde mira la cámara: la mañana corre;
- las de la asamblea esperan **a la velada**;
- las del robo de esta noche (cuando lleguen de `claude/tarjetas-robo`), **al final del día**;
- sin tarjeta, un robo, un caso que avanza, una pelea o la partida a su castro **ponen el reloj en pausa al final del día**, también a ×3, como «hasta el próximo aviso». Pulsar una velocidad sigue.

Mientras una parada espera, se enciende también el botón de pausa. Además: sin leña para la noche, una casa no echa humo, y las tarjetas nuevas (comida, simiente, robo, encargos) ya tienen su icono.

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/unreal-sincronia`, o `main` cuando esté integrada):
```powershell
python tools\validar_unreal.py
& "$HOME\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" LethesEditor Win64 Development -Project="$PWD\game\Lethes.uproject" -WaitMutex -MaxParallelActions=4
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Portatil -SoloJugar -SinVentana -SinCifras -SegundosJuego 90 -Recorrido "dias:2+momento:0.1+croa:30+momento:0.45+croa:30+momento:0.8+croa:30"
```
No cambia el núcleo: no hace falta recompilar `galsim_core` ni `galsim_text`. Archivos de C++: `GalSimClock.h`, el nuevo `GalSimDayShow.h`, `GalSimTypes.h`, `GalSimWorker.h/.cpp`, `GalSimSubsystem.h/.cpp`, los nuevos `LethesDayShow.h/.cpp`, `LethesScene.h/.cpp`, `LethesHeaps.h/.cpp`, `LethesFields.h/.cpp`, `LethesHud.cpp`, `LethesHudWidget.h/.cpp` y `LethesCardWidget.cpp`. El paso nuevo del recorrido, `momento:<0-1>`, pone el reloj en ese punto del día que se ve: 0,1 es la mañana temprano, 0,45 la tarde y 0,8 la velada.

**Qué mirar:**
1. **Las capturas `ui_02_momento_0.1.png`… del recorrido** (en `game\Saved\Capturas\`): la mañana, la tarde y la velada **del mismo día**, desde la croa. Las cabañas deben tener menos capa por la mañana que por la tarde. Si ese día se trae leña, el montón de detrás de cada cabaña debe ser más pequeño por la mañana. Si no se ve diferencia, repite con `dias:4`.
2. **En el registro**, la línea `Lethes DIA: dia N fase F: lena X (alba A, final B), piedra …` al empezar cada franja: X debe ir de A (fase 0, mañana temprano) a B (fase 3, la noche). Si en la fase 0 sale ya B, no funciona: copia las cuatro líneas de ese día.
3. **El día 0, jugando a ×1** (`primera.ps1 -Portatil -SoloJugar`, sin recorrido): con la tarjeta de las cabañas abierta, el sol y la gente se mueven por la mañana. Al empezar la tarde la gente llega a la croa y el reloj espera: el sol se para, pero la gente sigue con sus gestos, sale humo y la pausa se enciende junto a ×1. Al decidir la última cabaña, el día sigue.
4. **Un robo a ×3.** Arranca con `primera.ps1 -Portatil -SoloJugar -Pruebas`, sin recorrido: con `-Recorrido` el reloj no para por nada. Decide las tarjetas del día 0 («Dejarles elegir» y lo que proponga «lo que harán»). Después, en la línea de órdenes del panel Zonas (N), escribe `robo-forzado 7` y pulsa ×3. Qué mirar: las huellas salen de noche, no por la mañana. Al final de ese día el reloj se pone en pausa con el robo en el registro (`galsim: el reloj para al final del dia …`). Pulsar ×3 sigue, y ese día no vuelve a parar.

**Si no compila** (no se ha podido compilar en la nube; la lógica pura sí se prueba, en la prueba `unreal_reloj_dia` de ctest): copia el primer `error C…` y el archivo. Lo más probable está en `LethesDayShow.cpp` (es nuevo) o en `TArray::Append(puntero, n)` de `LethesFields.cpp`.

**Lo que no se arregla aquí:** las altas y las bajas siguen saliendo al alba (quien muere por la tarde ya no está por la mañana). La casa que entra a dormir en su cabaña humea ya desde el alba. El parte y los avisos del día se leen desde el alba, aunque cuenten lo que pasa al final del día. Todo eso está en `qa/unreal-sincronia.md` §4.

### 3.40 ✅ (en el portátil, 28-12) El monte que crece, arde, queda negro y rebrota (`diseno/monte.md` §3.1 y §3.6; sesión del portátil, 28-12-2026)

**Qué es:** la escena sigue ya a los trozos de monte del núcleo.
- **Las matas** (tojo, retama, brezo, brecina, helecho y zarza) tienen el alto que toca a los días sin trabajo de su trozo: rasas recién quemado, medio metro al año, cerradas a los cuatro o más. En un campo con dueño no hay matas; si se deja, vuelven.
- **El día de la quema**, por la tarde, el fuego se extiende desde donde trabaja la cuadrilla, con llamas y columnas de humo. Si el núcleo dice que se escapó a un bosque, ese bosque arde en la segunda mitad de la tarde.
- **Después**, el suelo queda negro los días que dice el núcleo (20) y luego verdea hasta confundirse con el resto (100 días).
- **La braña alta y el collado** están fuera del terreno detallado: de su quema solo se ve el humo, a lo lejos.

**Del núcleo:** qué trozo arde, qué día, cuánto tiempo sigue negro y los días sin trabajo. **Solo dibujo:** por dónde avanza el fuego, el reparto de los trozos dentro de un sitio (el primero, el más cercano a la croa) y el alto de cada edad.

**Cómo está hecho:** `ALethesMountain` pinta una máscara de celdas de 2 m. Los materiales de las matas la leen y se encogen o ennegrecen solos (`monte_crear.py`), así que no se mueve ninguna planta una a una.

**Órdenes** (tras compilar el editor; no cambia el núcleo):
```powershell
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1 -Solo Monte,ArbolesMaterial
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Portatil -SoloJugar -SinVentana -SinCifras -SegundosJuego 70 -Recorrido "dias:364+orden:quemar_monte+dias:5+velocidad:1+momento:0.36+monte:mirar:100+espera:7"
```
Si las mallas de los árboles no están importadas aún, `-Solo Monte,Arboles` en lugar de `ArbolesMaterial`. Para mirar cada estado sin esperar: `monte:arde:0.4`, `monte:negro:12`, `monte:dejado:1500`, `monte:real` y `monte:mirar:25` (la cámara, al fuego).

**Falta:** las sendas que se cierran, un tejado ardiendo, el humo de las quemas de los vecinos (no llega en la foto) y los árboles y arbustos grandes de un campo, que no vuelven si se abandona. Un campo quemado para abrirlo se ve negro desde el día en que la escena lo descubre, porque el núcleo no da la fecha.

### 3.41 ✅ (en el portátil, 28-12; falta ver `encogido`, `manos_fuego` y `andar_palo`) Lo que se ve en la escena (arte de la semana 1, 0100 69 a): haz de leña, cesto lleno, testa de la leñera y cinco gestos, por importar en el portátil (Xoán, 28-12-2026; rama `claude/xoan-escenas`)

**Qué es:** dos piezas nuevas en `game/Fuentes/Objetos/` (`SM_Haz_Lena` y `SM_Cesto_Espalda_Lleno`, tres LOD, con `generador` en el manifiesto), las pilas de leña (`SM_Lena_E1`–`E5`) con la testa en su propio slot **`testa`** (madera clara del corte) y cinco gestos nuevos en `tools/unreal/gestos_crear.py` y `game/Datos/gestos.json`: `hablar_manos` y `escuchar` (la asamblea, P1830), `encogido` y `manos_fuego` (el frío, P1833) y `andar_palo` (la partida del robo). Lámina `docs/capturas/render/escenas-se-ve.png` (Blender, figuras de bloqueo; no es Unreal).

**Pasos (unos 15 minutos):**
1. `cabanas.ps1 -Solo Objetos` y `cabanas.ps1 -Solo Montones`: el importador trae las piezas y los slots nuevos `testa` y `grano` (`SLOT_LOOK` de `cabanas_importar.py`). La línea `CABANAS: OK` debe contar 15 objetos.
2. `cabanas.ps1 -Solo Gestos`: salen `A_Gesto_hablar_manos`, `_escuchar`, `_encogido`, `_manos_fuego` y `_andar_palo` (21 gestos).
3. Para Antía (C++, no lo toca arte): `ALethesPerson::PlaceTool` pone a la espalda solo `SM_Cesto_Espalda`; `SM_Haz_Lena` y `SM_Cesto_Espalda_Lleno` usan el mismo contrato (pivote en el pie de la carga, el lado de quien lo lleva a −X, `OnBack`). Cuál lleva `acarrear` lo dice `variantes_objeto` (`lena`, `prestado`). `andar_palo` es una animación de andar: sustituye a `MM_Walk_Fwd` con su paso, `cm_por_segundo` 148. `escuchar` se puede reflejar (escala X −1) para variar el corro.

**Qué mirar:** a 60 m, desde la cámara del gestor, que la leñera se lea como leña (la cara de las testas clara) y no como un bulto de tierra; que el haz no atraviese la cabeza ni la capa (sobresale unos 20 cm por encima); que el paño del cesto no parpadee contra el grano; en `andar_palo`, que los pies no resbalen a ×1 y que el palo quede en la mano; en `manos_fuego`, que las manos queden a un palmo del fuego (el hogar, unos 70 cm delante) y no dentro.

### 3.42 ✅ (en el portátil, 28-12; faltan los votos y el frío fuera) Lo de dentro del castro, en la escena: la asamblea en corro, el cesto que va de casa a casa y el frío junto al fuego (semana 1 de `diseno/dominar-el-castro.md`; P1830, P1832, P1833; Antía, 28-12-2026; rama `claude/castro-semana1`)

**Qué es:** tres cosas que el núcleo ya calcula y que ahora se ven.
- **La asamblea reunida (P1830).** La velada de cada día de asamblea (el siguiente a la fundación y el primero de cada estación), todos los adultos que no tienen una tarea fija se juntan en la croa. Quien está en cama, quien lo cuida, la vigía y la casa de duelo se quedan. Las cabezas de casa forman el corro de dentro y los demás quedan detrás. Habla una cabeza cada vez: da un paso dentro del corro (`hablar_manos`) y vuelve a su sitio, y los demás escuchan (`escuchar`). En el último quinto de la velada, cada cabeza enseña su voto: de acuerdo, mira al centro; si duda, mira de lado; si está en contra, da la espalda al corro. Los gestos propios de acuerdo, duda y rechazo aún no existen (Xoán).
- **Lo que pasa de una casa a otra (P1832):** préstamo, devolución, trueque, simiente y la compensación de un pleito. La velada de ese día, alguien de la casa lleva un cesto por cada 20 kg, hasta tres personas. El préstamo y la simiente los va a buscar la casa que pide (Iria, `arte/demo-arte.md` §2.15): va con el cesto vacío y vuelve con `SM_Cesto_Espalda_Lleno`. Lo demás lo lleva la casa que da: va con el cesto lleno y vuelve con el vacío. Primero va de puerta a puerta (`acarrear`), después lo deja ante la puerta y por último vuelve. **La res de una cuerda aún no se ve:** con ganado, va la persona sin cesto, y las cabezas cambian de redil con la foto del día.
- **El frío (P1833):** quien pasó frío anoche va encogido (`encogido`) el primer cuarto de la mañana. En las veladas de noviembre a marzo, la casa sin fuego entero se sienta más apretada alrededor del hogar, dentro de la cabaña. Fuera de una cabaña (en el abrigo), los mojados y los que pasaron frío se ponen en cuclillas con las manos al fuego (`manos_fuego`), y la casa sin fuego entero, encogida. Dentro siguen sentados de cara al hogar, como pide Iria. **Falta:** el manto oscuro del mojado, la escarcha y el aliento.
- Además, a la espalda ya se colocan `SM_Cesto_Espalda_Lleno` y `SM_Haz_Lena`, como el cesto (`ALethesPerson::PlaceTool`). El haz todavía no lo lleva nadie: falta la vuelta de la zona de leña.

**Cambia el núcleo:** hay que recompilar `galsim_core` y `galsim_text` (preset `unreal`) antes que el editor. Hay dos lecturas nuevas en la interfaz C, solo añadidas: `galsim_world_handovers` y `galsim_world_assembly_day`. La agenda pone a todo el castro en la croa la velada de asamblea, así que las huellas cambian a propósito.

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/castro-semana1`, o `main` cuando esté integrada):
```powershell
python tools\validar_unreal.py
cmake --preset unreal; cmake --build --preset unreal --target galsim_core galsim_text
& "$HOME\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" LethesEditor Win64 Development -Project="$PWD\game\Lethes.uproject" -WaitMutex -MaxParallelActions=4
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1 -Solo Objetos
powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1 -Solo Gestos
```

**Qué mirar y qué capturas sacar** (en `game\Saved\Capturas\`):
1. **La asamblea de primavera en la velada.** `primera.ps1 -Portatil -SoloJugar -SinVentana -SegundosJuego 90 -Recorrido "dias:1+momento:0.5+croa:25+momento:0.7+croa:25+momento:0.92+croa:25"`. El día 1 es la primera asamblea. Captura de la velada a 0,5: un corro en la croa con las cabezas delante y una de ellas un paso dentro, con las manos a la altura del pecho. Captura a 0,92: alguna cabeza de espaldas si hubo votos en contra. Mira también que ninguna criatura quede sola en casa: van con quien las cuida. Repite con `dias:93` (la asamblea de verano) y comprueba que también se reúnen. Antes solo pasaba en primavera.
2. **Un préstamo.** Arranca con `primera.ps1 -Portatil -SoloJugar -Pruebas`, decide las tarjetas del día 0 y, en la línea de órdenes, escribe `prestar <casa que da> <casa que recibe>` con dos casas de «gente». El día siguiente, pulsa ×1 en la velada. Alguien de la casa que recibe va con el cesto vacío a la puerta de la que da, lo deja allí un momento y vuelve con el cesto lleno y tapado. Captura de la ida y de la vuelta. El registro no dice nada nuevo; si no sale nadie, copia la línea del parte con el préstamo y mira en «gente» si esa casa tenía a alguien libre en la velada.
3. **Una noche fría.** `-Recorrido "dias:250+momento:0.1+croa:20+momento:0.6+interior:4"` (finales de noviembre). Captura de la mañana temprano: los que pasaron frío, encogidos. Captura del interior en la velada: sentados de cara al hogar; si esa casa tiene el fuego a medias, más juntos. Si no hay ninguna noche fría ese día, prueba `dias:280`.

**Si no compila** (no se ha podido compilar en la nube): copia el primer `error C…` y el archivo. Lo más probable está en `LethesScene.cpp` (`SyncPeople`, la parte nueva del corro y los cestos) o en `GalSimWorker.cpp` (`PublishHandovers`). La lógica pura sí se prueba en ctest: `GalSimCastroShow.h`, en la prueba `unreal_castro_show`.

### 3.43 ✅ (en el portátil, 28-12) Por compilar en el portátil: la Crónica nueva (decisión 0102; Antía, 28-12-2026; rama `claude/cronica-unreal`)

**Qué es:** el panel Crónica (R) como en la maqueta de Xoán (`docs/capturas/maqueta/cronica-eco.png`):
- arriba, **«Lo importante»**: lo grave y la casa que raciona o no llega a la siega, en una caja con su aro; un robo es una sola historia que se despliega (la flecha) con cada paso en su día. Se queda arriba hasta que lo abres o pulsas «Ir allí»; al plegarlo baja a «Día a día»;
- debajo, **«Día a día»**: el día una vez, la raya del tiempo con su punto, el icono y la línea del texto sin su fecha. Lo que salió de una orden tuya va en ámbar con la marca de «lo que pediste tú»;
- **filtros** con su cuenta: Todo, Mi casa, El castro y Vecinos. «Mi casa» es la casa de la persona que llevas; si no llevas a nadie, la de la persona que sigue la cámara (G o el menú del botón derecho). Sin ninguna, el filtro sale apagado;
- **«Ir allí»** en cada entrada: la cámara va al sitio (una zona, un trozo del monte), si no a la persona o a la casa, y se abre su ficha.

Todas las frases son del texto (`galsim_game_news_text`); los rótulos, de `game/Datos/interfaz.json` (`cronica_*`).

**Órdenes** (PowerShell, en la carpeta del proyecto, tras `git fetch` y `git checkout claude/cronica-unreal`, o `main` cuando esté integrada). **Cambia el núcleo del texto**, así que hay que rehacer las bibliotecas:
```powershell
python tools\validar_unreal.py
cmake --preset unreal
cmake --build --preset unreal --target galsim_core galsim_text
& "$HOME\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" LethesEditor Win64 Development -Project="$PWD\game\Lethes.uproject" -WaitMutex -MaxParallelActions=4
powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1 -Portatil -SoloJugar -SinVentana -Pruebas -Recorrido "dias:24+orden:robo-forzado_7+dias:2+cronica+espera:3+abrir:0+espera:2+ir:0+espera:3+filtro:3+espera:2+filtro:0+cerrar"
```
El recorrido llega al **15 de abril** (la misma fecha del vídeo `partida-portatil.mp4`, semilla 42): pasa 24 días, fuerza un robo a la casa de la persona 7 (Reburrus en el vídeo; con `-Pruebas`), pasa dos días más y abre la Crónica. `abrir:0` despliega la primera entrada de arriba, `ir:0` pulsa su «Ir allí», `filtro:3` pone «Vecinos» y `filtro:0` vuelve a «Todo». Cada paso deja su captura `ui_NN_<paso>.png` en `game\Saved\Capturas\` y una línea `Lethes CRONICA: …` en el registro.

**Qué mirar:**
1. **`ui_…_abrir_0.png`, la captura para el director:** ponla junto a la maqueta (arriba a la derecha de `cronica-eco.png`). Arriba debe salir el robo como una caja con su título («Lo de la vaca de la casa de …, robada el …»), sus días y cómo acabó, y los pasos en orden (la noche, la partida, lo que trajo). Debajo, los días con la raya y sin `[7]`, «zona 1» ni «orden N». Si el robo no sale, mira en el registro la línea de `robo-forzado` (dice por qué no se pudo) y repite con `dias:25`.
2. **`ui_…_ir_0.png`:** la cámara sobre la casa robada, con su ficha abierta.
3. **`ui_…_filtro_3.png`:** con «Vecinos» solo queda lo de los vecinos (el robo); la cuenta del chip debe coincidir con las entradas.
4. **Jugando a mano** (`primera.ps1 -Portatil -SoloJugar`): sigue a alguien (G), abre la Crónica (R) y pulsa «Mi casa»: a la derecha debe decir «mi casa: la de <su nombre>» y salir solo lo de su casa. Una entrada importante, al abrirla, sigue arriba; al plegarla, baja.
5. **Lo que pediste tú:** marca una zona de leña el día 0 (Zonas, N). Al día siguiente, en la Crónica, «se marca la zona…» sale en ámbar con la marca, y su «Ir allí» lleva la cámara a ese sitio, desde arriba.

**Si no compila** (no se ha podido compilar en la nube; el núcleo sí, con `c_game_sequence` y `c_api_smoke`): copia el primer `error C…` con su archivo. Lo nuevo está en `LethesChronicle.h/.cpp`, `LethesHudWidget.h/.cpp` (el panel), `LethesHud.h/.cpp` (`GoThere`, `FollowedPerson` y los pasos `filtro`, `abrir` e `ir`), `GalSimTypes.h` y `GalSimWorker.h/.cpp` (`ReadNews`).

**Lo que falta:** la hora de cada paso de un robo («13 · noche», «14 · alba» en la maqueta): el texto solo da el día. El aro sobre el sitio en la escena (`resalta_aro`) tampoco está: «Ir allí» mueve la cámara y abre la ficha.

### 3.44 ✅ (en el portátil, 2-1-2027; falta ver a una casa que se niega) Un pleito mediado o zanjado, en la escena (ADR 0104, P1840; Antía, 28-12-2026; rama `claude/pleitos`)

**Qué es:** cuando el jugador media o zanja un pleito entre casas, esa misma velada se reúnen ante la puerta de quien media (la cabeza más vieja de una casa que no es del pleito; si no hay, en la croa): quien media, la cabeza y hasta dos adultos de cada casa. Si alguna casa no tiene a nadie en casa, sus criaturas pequeñas van con ellos. Lo que se paga (una oveja, una cabra o comida) pasa de un redil a otro esa velada.

**Hecho en el portátil (2-1-2027):** la reunión, los gestos y la res de la cuerda; el detalle, en §0. Para verlo sin forzar nada: `primera.ps1 -Portatil -SoloJugar -SinVentana -SinCifras -Semilla 4 -SegundosJuego 190 -Recorrido "dias:103+orden:pleito_2+tarjeta:1+tarjeta:1+dias:1+momento:0.47+croa:32+espera:13+pleito:8+espera:16+res:6"`.

**Qué hay ya en el núcleo (sin Unreal):** la agenda pone a esa gente en `reunirse` en la velada y `galsim_world_slot_house` da la casa de quien media, así que la escena de hoy ya debería llevarlos a esa puerta. Hay dos lecturas, solo añadidas: `galsim_world_plea_meetings` (`galsim_plea_meeting`, 20 bytes: el pleito, quien media, las dos casas, qué fue y cómo salió) y `galsim_world_handovers`, que ahora también da las cabezas que pasan de una casa a otra (bueno 6–9, una cabeza). **Falta en Unreal:** el gesto de acuerdo de las dos cabezas o la espalda de la que no acata (con `result` de `galsim_plea_meeting`: 3, acuerdo; 4 o 5, una da la espalda), y la res llevada de una cuerda (ES1). No lo he escrito en C++: no se puede compilar en la nube y la escena de la semana 1 (§3.42) aún no está probada.

**Órdenes** (PowerShell, tras `git fetch` y `git checkout claude/pleitos`, o `main` cuando esté integrada):
```powershell
python tools\validar_unreal.py
cmake --preset unreal; cmake --build --preset unreal --target galsim_core galsim_text
& "$HOME\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" LethesEditor Win64 Development -Project="$PWD\game\Lethes.uproject" -WaitMutex -MaxParallelActions=4
```

**Qué mirar** (en `game\Saved\Capturas\`): arranca con `primera.ps1 -Portatil -SoloJugar -Pruebas`; pasa dos días y escribe `pleito-forzado 43 72 peso 3 testigos` y después `mediar 1 ninguna` (o `pleito-forzado 43 72 peso 3 testigos rango siguen` y `zanjar 1 compensar`). Al día siguiente, a ×1, en la velada: un grupo ante la puerta de Reburrus (la casa 7) con las cabezas de Burnus y Camalus. Captura del grupo. Con `zanjar`, mira también que una oveja de Camalus cambie de redil esa velada. Si nadie va, copia la línea del parte que empieza por «Mediaste» o «Zanjaste».

## 4. ⏳ Leer fuentes que la nube no puede abrir (para una sesión de Claude Code en el PC)

**Primera tanda (19-12-2026, sesión de la nube con el PC conectado):** informe completo en [`informes/pc-fuentes-2026-12-19.md`](informes/pc-fuentes-2026-12-19.md).
- **Leídas:** Orosio V 5, 12 y VI 21 (60 000 galaicos, 50 000 muertos y 6 000 cautivos; foso de **15 millas** en el Medulio, junto al Miño) y Mela III 11 (*turris Augusti* junto al Sar), en The Latin Library desde la nube; Apiano, *Iber.* 71–74 (Perseus), Floro I 33, 12 y Livio, *Per.* 55, que coinciden con la biblia (se pueden quitar sus «cotejar»); Vallejo 2021 (*Reburrus* 46 en Lusitania, pero *Tancinus* 113); Carrera y Fábregas 2008 (confirma el último tercio del V milenio; **marcada `verificada`** en `data/fuentes.json`, con 4 correcciones para `01-neolitico.md`); McConnell et al. 2020 (43 y 42 a. C., 2.º y 8.º años más fríos; hasta **7 °C** menos en el Mediterráneo, no 1–4); la tabla 3 de la IDSA 2008 (neumonía sin antibiótico: 12 %, 32 % y 62 % por edades); Mytum y Meek 2020 (Castell Henllys 35 y 30 años, Butser 13 por el arriendo, St Fagans hasta 20: corrige el punto 11); AEMET Santiago 1981–2010 (tabla mensual, punto 12); Vega et al. 2024 y *Remote Sensing* 2022 (monte, punto 16); el tablero de Viladonga (punto 14).
- **Bajadas sin leer:** Luján 2009, Bejega 2015, *Estudios Humanísticos* 470 (en `build/pc-web/dl/fuentes/` del PC).
- **No abrieron ni desde el PC:** ojs.uv.es (429), Pleiades y EDH (antirrobots Anubis), core.ac.uk, ler.letras.up.pt, archive.unu.edu y la RAH. Encargadas a la sesión local del PC (rama `claude/pc-fuentes-reintentos`).
- **Pendiente para Iria:** pasar las correcciones a la biblia y decidir las marcas `verificada` del resto (punto 3).

Desde la nube, Dialnet, CORE, OJS de la Universitat de València, Minerva (USC) y PubMed Central **cortan la conexión o devuelven 403** a los accesos automáticos aunque la red del entorno los permite (comprobado el 9-12-2026). Digital.CSIC sí funciona desde el 11-12-2026 (se descargaron las memorias *TAPA* 29 y 37). La base epigráfica de Heidelberg (EDH) está permitida en la red, pero su protección contra robots bloquea las descargas automáticas: sus fichas hay que leerlas desde el PC. Persée y Wikipedia sí responden. Por eso muchas fuentes de `docs/historia/` solo se han comprobado por su registro o resumen y en `data/fuentes.json` figuran con `"verificada": false`.

Para una sesión de Claude Code en el PC del director (no hace falta que el director haga nada a mano):
1. Recorrer `data/fuentes.json` y las marcas **[SIN VERIFICAR]** de `docs/historia/`, empezando por las fuentes de las épocas (`data/epocas.json`) y de la demografía (`04-hierro-castreno/sociedad-y-demografia.md`).
2. Abrir cada texto completo, comprobar que respalda lo que se le atribuye y corregir título, autoría, páginas y etiqueta de certeza.
3. Poner `"verificada": true` solo en las fuentes leídas de verdad, y anotar en `docs/diario.md` qué se comprobó.
4. Prioridad para el director de eventos (Roma): Orosio V.5.12 (cifras de la batalla de Bruto) y VI.21 (foso del Medulio: 15 millas frente a las 18 de Floro), Mela III.11 (*Turris Augusti*), Silio Itálico, *Punica* III 344–353 (ya cotejado en latín en The Latin Library el 15-12-2026), y la cronología de Paulo Fabio Máximo (Diccionario Biográfico de la RAH). También los museos de Ourense y Viladonga (puñales de antenas, tipo Cariño).
5. Fauna de los castros (para los meses del ganado y el reparto del rebaño de `data/economia.json`): Fernández Rodríguez (1996), *Férvedes* 3: 201–216 (número coordinado por Ramil Rego y Fernández Rodríguez), en `https://portalcientifico.unileon.es/documentos/5f94cd0d2999521ddf0b9e02`; el número de *Estudios Humanísticos. Historia* en `https://revpubli.unileon.es/ojs/index.php/EEHHHistoria/issue/download/470/50`; `https://dialnet.unirioja.es/descarga/articulo/6528860.pdf` (devolvió 503); y el estudio del castro de Punta de Cantodorxo, O Grove (*Gallaecia* 17, 1998: 177–198; ovicaprinos ≈ 60 % en castros costeros, sin verificar). Buscar edades de sacrificio y cualquier indicio de estación (partos, matanza, esquileo, estabulación).
6. Lengua, habla y música (`docs/historia/guia-de-habla.md` y `docs/codice/lengua-y-habla.md`, 15-12-2026):
   - el Diccionario de la RAE (`dle.rae.es`, bloqueado), para cotejar las acepciones de la guía de habla; el tomo C–F del DCECH (Corominas y Pascual) llegó cortado desde archive.org (faltan *domingo*, *fanega* y *esclavo*);
   - Luján, «Language and writing among the Lusitanians» (2019), en `docta.ucm.es` (bloqueado), y Luján (2009) en `www.racv.es/files/07_Lujan.pdf` (no respondió) y Dialnet 3155550 (cortó la conexión): si el lusitano es o no celta;
   - la inscripción de Portas (Pontevedra) del mapa 2 de Vallejo (2021): qué forma indígena conserva (EDH o HEpOL);
   - (16-12) composición de la leche de vaca, oveja y cabra y de la carne (kcal por litro y por kilo) en la base del USDA o en las tablas de la FAO, para `un-ano-en-castrolandin.md` §3.7; y McConnell et al. (2020), *PNAS* 117: 15443–15449 (`www.pnas.org`, bloqueado), para la fecha del Okmok (P7);
   - arqueología musical: el TFG de arqueología del sonido de la Hispania céltica (`zaguan.unizar.es/record/85113`), Jiménez Pasalodos (2021) en `uvadoc.uva.es`, `ler.letras.up.pt/uploads/ficheiros/12937.pdf` y Downey (1993) sobre las trompas irlandesas (`historicbrass.org`), todos bloqueados; buscar en ellos cualquier instrumento sonoro de un castro del Noroeste. Añadidos el 26-12-2026 (Iria, `04-hierro-castreno/musica-y-sonido-instrumental.md` §5): la tabla de silbatos de asta de la II Edad del Hierro de *Kobie* Anejo 13 (`www.bizkaia.eus/fitxategiak/04/ondarea/Kobie/PDF/6/Kobie_Anejo_13_web_5.pdf`) y la ficha de Purser sobre el puente de lira de High Pasture Cave (`pure.uhi.ac.uk`, fecha y lectura).
   - (18-12) energía y composición de la bellota de *Quercus robur* seca y pelada (kcal por kilo, almidón, grasa, tanino), para `kcal_por_kg_bellota` de E2 (`diseno/economia.md` §15.13, punto 3): un análisis publicado de la especie (revistas de ciencia animal o de alimentos; desde la nube no se abrió ninguno; `mail.pakbs.org` no resuelve).

**Actualización del 15-12-2026:** ya se leen desde la nube LacusCurtius (`penelope.uchicago.edu`), Perseus (`www.perseus.tufts.edu`), The Latin Library y la.wikisource.org, así que los textos clásicos del punto 4 se pueden cotejar allí; livius.org y topostext.org siguen bloqueados.

Alternativa sin el PC: permitir en el entorno de la nube estos dominios, que la revisión del 9-12-2026 encontró bloqueados: thelatinlibrary.com, livius.org, attalus.org, la.wikisource.org, edh.ub.uni-heidelberg.de, edh-www.adw.uni-heidelberg.de, dbe.rah.es, musarqourense.xunta.gal, viladonga.xunta.gal, revistas.uam.es, uvadoc.uva.es, portalcientifico.unileon.es y revpubli.unileon.es; y, para el calendario agrario y la composición de alimentos, fdc.nal.usda.gov, api.nal.usda.gov, www.ars.usda.gov, www.bedca.net, ria.asturias.es, link.springer.com, estudiosgallegos.revistas.csic.es, www.mapa.gob.es, www.usc.gal, cultures.alladixital.org, ressources.ciheam.org, www.fao.org y semanticscholar.org. Es una decisión del director (ajustes del entorno).

7. Indumentaria y aspecto (`docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md`, 16-12-2026). Webs bloqueadas desde la nube:
   - González-Ruibal 2004, *e-Keltoi* 6, en `minds.wisc.edu` o `dc.uwm.edu`;
   - Ríos González 2021–2022, *Portvgalia*, en `ojs.letras.up.pt`;
   - las fíbulas de Ponte, en `csarmento.uminho.pt`;
   - el trabajo de máster de 2012 sobre las estatuas de guerreros, en `zaguan.unizar.es`;
   - los textiles de Hallstatt, en `nhm.at`;
   - *Archaeological Textiles Review*, en `tidsskrift.dk`;
   - `pt.wikipedia.org`.
   
   Comprobar sobre todo las estatuas de guerreros (ropa, torques, *viriae*), las fíbulas y los tintes, hoy [SIN VERIFICAR].

8. Los *Cileni* y Castrolandín (`docs/historia/pueblos-y-onomastica.md` §2.6, 16-12-2026). Webs bloqueadas desde la nube:
   - la ficha de *Aquae Celenae* en Pleiades (`pleiades.stoa.org`, lugar 236333);
   - la ficha del ara a *Edovius* del Museo de Pontevedra (`museo.depo.gal`), para saber si es de Caldas;
   - `gl.wikipedia.org` («Aquis Celenis»);
   - un artículo de *Espacio, Tiempo y Forma* sobre Caldas (`revistas.uned.es`) y otro de *ArqueoWeb* (`webs.ucm.es/info/arqueoweb/pdf/7-2/gonzalez.pdf`).

   Comprobar sobre todo los límites del territorio de los *Cileni* (Pérez Losada 2002, probablemente en *Brigantium* 13 [SIN VERIFICAR]; Sáez Taboada 2002) y las millas del Itinerario de Antonino entre *Turoqua*, *Aquis Celenis* e *Iria*.

9. Siega, trilla e insectos de verano (`04-hierro-castreno/economia-dieta-y-calendario.md`, «Respuestas a Uxía», 16-12-2026). Webs bloqueadas o protegidas desde la nube:
   - el artículo de *Agricultura* (MAPA) 2002, n.º 837: 228–230, sobre la escanda y las *mesorias* (`www.mapa.gob.es`), y «La escanda: su origen, su cultivo» (`digibuo.uniovi.es`, handle 10651/43507);
   - Sigaut (1978 y 1985) en Persée (verificación humana) y Peña-Chocarro (1996, *Hulled Wheats*, IPGRI);
   - el folleto de Viladonga en `www.cultura.gal` (hoces de hierro: ¿de qué fase?);
   - el trabajo de 2021 de *Graellsia* sobre los ortópteros de la colección de Lourizán (`graellsia.revistas.csic.es`), para saber qué grillos y saltamontes viven en el valle del Umia y cuándo cantan;
   - el latín de Plinio, *NH* XVIII (siega y trilla), en la edición de Mayhoff, para fijar el número de párrafo.

7. Música e instrumentos (Iria y Uxía, 16-12-2026): siguen bloqueadas desde la nube `cimmedieval.com`, `commons.wikimedia.org` (las miniaturas de las *Cantigas*), `cultura.deputacionlugo.gal`, `www.culturagalega.gal`, `www.diariodepontevedra.es`, `gl.wikipedia.org` y `cervantesvirtual.com`. Sirven para cotejar las fechas de los instrumentos y la gaita de Campañó. El catálogo del Consello da Cultura Galega (`consellodacultura.gal`) se abrió el 16-12.
8. Agua de Castrolandín (Xoán, 16-12-2026): cotejar con la red hidrográfica del IGN (o la de Augas de Galicia) los cauces que `tools/render/cauce.py` saca del relieve. Hoy: cabecera de arroyo a unos 120 m al norte de la croa (menos de 1 km² de cuenca, quizá seca en verano), arroyo de unos 7 km² a unos 270 m al sur-sureste y un río de más de 20 km² a unos 875 m al oeste (¿el Gallo?, sin comprobar). Desde la nube, OpenStreetMap devuelve 403. Pasar lo comprobado a `docs/historia/castros/castrolandin.md` (fila «Distancia al agua permanente»).

9. Roma y territorio del castro (Iria, 16-12-2026: `05-roma/` y `04-hierro-castreno/territorio-del-castro.md`). Bloqueadas o caídas desde la nube:
   - Fábrega y Parcero 2007 (`archcalc.cnr.it`), sobre visibilidad y territorio;
   - la ficha del Museo Arqueolóxico de Ourense sobre la tésera de Castromao (`musarqourense.xunta.gal`);
   - Sánchez-Palencia, «El oro hispano» (`um.es`), y Parcero 2000 (`tp.revistas.csic.es`, no respondió);
   - las monedas de la *caetra* en OMNI (`wikimoneda.com`) y los campamentos de *Brocar* (`publicaciones.unirioja.es`);
   - Apiano, *Iberia* 73, en `livius.org` y `cts.perseids.org` (Bruto en el Limia), y el artículo 8086812 de Dialnet (error 503 ese día);
   - también `revistaseug.ugr.es`, `uvadoc.uva.es` y `publicacions.iec.cat`.
   Sirven para cerrar las [SIN VERIFICAR] de esos archivos (fecha de la vía XIX, cronología de la *caetra*, campamentos cerca de Cuntis).
10. Decoración y objetos personales (Iria, 16-12-2026: `04-hierro-castreno/decoracion-y-objetos-personales.md`). Bloqueadas desde la nube:
   - `revistas.uvigo.es` (*Minius*, Carballo Arceo 1996, sobre la fecha de la decoración en piedra);
   - `musarqourense.xunta.gal`, `nhm-wien.ac.at` (los sacos de Hallstatt) y `academia.gal` (*goxo* y *patela* en el diccionario de la RAG);
   - `hortosurbanos.deputacionlugo.org`, y `minds.wisc.edu` y `dc.uwm.edu` (*e-Keltoi*, González-Ruibal 2004).
   Sirven para fechar la decoración castreña y fijar las capacidades de los recipientes.
11. Vida de la cubierta y de los postes de la cabaña (Iria, 16-12-2026, revisión de `data/construccion.json`). Bloqueadas desde la nube: `link.springer.com` y `livrepository.liverpool.ac.uk` (Mytum y Meek 2020, *Archaeological and Anthropological Sciences*, doi 10.1007/s12520-020-01028-y: según el buscador, casas reconstruidas de Castell Henllys en pie 15 y 21 años, Butser 13 y St Fagans hasta 20; [SIN VERIFICAR]). Buscar también Zimmermann (1998), *Pfosten, Ständer und Schwelle*, sobre cuánto dura un poste de roble hincado. Sirven para afinar `componentes.postes` (15 años, 10–25) y `componentes.cubierta` (12, 8–20).
12. Necesidades de la persona (Iria, 16-12-2026, contrato de necesidades §20 y `04-hierro-castreno/trabajo-tiempos-y-rendimientos.md` §10). Bloqueadas desde la nube: `www.aemet.es` (valores normales mensuales de Santiago Aeropuerto, estación 1428: media y mínima media de cada mes, para cambiar las temperaturas interpoladas de `data/necesidades.json`) y `www.fao.org` (FAO/OMS/ONU 2004, *Human energy requirements*, anexo de factores de actividad física, para anclar la dureza de las tareas). Si se puede, también las mediciones de temperatura dentro de casas redondas experimentales (Butser, Castell Henllys).
13. Mojarse y mal de pecho (Iria, 16-12-2026, contrato de necesidades §28 y `04-hierro-castreno/salud-medicina-y-curacion.md` §7). Bloqueadas desde la nube: `pmc.ncbi.nlm.nih.gov` (artículo PMC2827629, IDSA 2008, tabla 3: mortalidad de la neumonía sin antibiótico por edades), `www.hhs.gov` y `si.biostat.washington.edu` (documentos de la FDA sobre controles históricos de la neumonía) y `mirror.mscbs.gob.es` (Robles, García Benavides y Bernabeu 1996, *Rev. Esp. Salud Pública* 70(2): 221 y ss., causas de muerte en España desde 1900). Sirven para dar base a las letalidades por edad y a la parte respiratoria de la mortalidad (P401, P403).

14. Guerra (Iria, 17-12-2026, revisión de `diseno/guerra.md`). Bloqueado desde la nube: `rua.ua.es` (*Lucentum* 43, artículo 03: posible tablero de juego de cerámica con fichas de Castro Curbín, Arzúa; ¿fecha y contexto?). Buscar también el artículo de *APL* XXXI (2016) sobre dados y fichas de la Edad del Hierro peninsular y la ficha del tablero del museo de Viladonga (`viladonga.xunta.gal/en/node/502`), y Apiano, *Iber.* 73, en Perseus (la consulta directa por sección devolvió «invalid query»). Sirven para `guerra-creencias-y-comercio.md` §7 (juegos de mesa) y la *deditio* de Talábriga.
15. Leña por casa y freza de la trucha (Iria, 17-12-2026: `04-hierro-castreno/trabajo-tiempos-y-rendimientos.md` §5.1 y `caza-pesca-metodos-y-poblaciones.md`). Bloqueados desde la nube: `zaguan.unizar.es` (Iriarte-Goñi e Infante-Amate 2019, *Historia Agraria*: las tablas de consumo de leña por habitante en Galicia, 1860–1960, y si incluyen usos artesanos), `timarit.is` (*Archaeologia Islandica* 9, 2011, págs. 29–40: título exacto y método del experimento de Eiríksstaðir), `www.miteco.gob.es` (ficha de *Salmo trutta* del inventario nacional, freza «de noviembre a enero») y `medioambiente.asturias.es` (ficha de la trucha y el reo). Sirven para cerrar los [SIN VERIFICAR] de la leña y de la freza.
16. Conflictos y monte que vuelve (Iria, 17-12-2026, 0057: `04-hierro-castreno/cooperacion-y-conflicto.md` §9 y `paleoambiente.md` §2.5). Bloqueados desde la nube:
   - monte: `www.mdpi.com` (Vega et al. 2024, *Fire* 7(4): 126, carga de combustible del tojal y del brezal alto de Galicia por edad; y *Remote Sensing* 14(23): 6063, 2022, cobertura, altura y biomasa del tojo de 2,5 a 10 años tras el fuego), `core.ac.uk/download/322909497.pdf` (Macizo Central Ourensano: «en una media de 8 años… un matorral bien desarrollado», solo visto en el buscador), `revistas.uma.es` (*Acta Botanica Malacitana*, artículo 9308: abedulares de San Mamede, el abedul entra en suelo removido y con poco brezo), `publicaciones.unirioja.es` (*Cuadernos de Investigación Geográfica*, artículo 4755: evolución de las tierras abandonadas en España), `minerva.usc.gal` (Sobrado Correa 2023, *Historia Agraria* 89: 61–94, rozas y estivadas) y `dspace.unia.es` (Balboa, sobre el monte gallego). Buscar años de cada etapa (tojo cerrado, abedul, roble) sobre suelo ácido gallego y el turno del monte bajo de roble para leña;
   - conflictos: `www.usc.gal/hmoderna` y `fh.mdp.edu.ar` (Castro Redondo: litigios por lindes y medidas ante la Real Audiencia de Galicia, *Magallánica*, 2022), para el peso de lindes, aguas, montes y ganado en los pleitos de la Galicia moderna; Kelly, F. (1988), *A Guide to Early Irish Law*, y (1997) *Early Irish Farming* (multas por el ganado que entra en lo ajeno, *Bretha Comaithchesa*), hoy solo a través de Wikipedia.
17. Vecinos de Castrolandín (Iria, 17-12-2026, 0060 §4: `historia/castros/vecinos-de-castrolandin.md` §5). Bloqueados desde la nube:
   - `www.aestrada.gal` (catálogo del PXOM de A Estrada, fichas `GA36017…` de patrimonio arqueológico): la coordenada del castro de Santa Mariña de Castrovite (Orazo), su altitud y su superficie;
   - `livros.fcsh.unl.pt` (actas del CHAM, estudio LiDAR de los castros de A Estrada) y `revistas.unav.edu` (*Cuadernos de Arqueología*): superficie de Castrovite y qué castros de A Estrada tienen fecha; según el extracto del buscador, solo Castrovite tiene fechas radiométricas (Picón 2008);
   - Carballo Arceo (1998), *A Estrada* 1: 9–25, y Picón Platas (2008): fases y fechas de Castrovite;
   - inventario de yacimientos de la Xunta para Cuntis: si Meira, Xinzo, Montesandeu, Castroloureiro o Sebil tienen materiales con fecha;
   - red hidrográfica del IGN: confirmar que el cauce de unos 26 km² entre Castrolandín y Montesandeu es el río Gallo.
18. Oro e intercambio (Iria, 17-12-2026, 0064: `04-hierro-castreno/oro-y-orfebreria.md` y `intercambio-y-trueque.md`). Bloqueados desde la nube:
   - `um.es` (Sánchez-Palencia, «El oro hispano»), `www.traianvs.net` y `revistaseug.ugr.es` (minería del oro, síntesis): pruebas o no de minería prerromana;
   - `revistas.udc.es` (*Cadernos do Laboratorio Xeolóxico de Laxe*, mina romana de As Borreas: dónde está) y `sge.usal.es` (guía Geolodía de Pontevedra y estudio de los molinos);
   - `revistascientificas.us.es` (*Spal* 2025, procesado del oro y la plata en el Noroeste: talleres y crisoles);
   - `ap1.sib.uc.pt` y `viladonga.xunta.gal` (análisis de orfebrería castreña), `doaj.org`, `doi.org`;
   - mapa de indicios de oro del IGME (hojas MAGNA de Caldas de Reis y A Estrada) o inventario minero de la Xunta: **¿llevan oro el Umia, el Gallo o el Ulla?** (pregunta 1 de `oro-y-orfebreria.md` §8.4);
   - Vázquez Varela y Rodríguez Martínez, «Las mujeres del oro: *aureanas* de Pumares», *Trebaruna* (Castelo Branco).
19. Mámoas, petroglifos y monolitos (Iria, 18-12-2026, 0068: `historia/megalitos-petroglifos-y-monolitos.md` §8). Bloqueados desde la nube:
   - `minerva.usc.gal` y `tp.revistas.csic.es`: Fábrega-Álvarez, Fonte y González García (2011), «Las sendas de la memoria», *Trabajos de Prehistoria* 68(2): 313–330 (reutilización de las estatuas-menhir: ¿algún uso en la Edad del Hierro?);
   - `revistascientificas.us.es`: Parcero-Oubiña, Nión-Álvarez y González-Álvarez (2025), *Spal* 34(1): lugares funerarios y ceremoniales fuera de los castros, ¿alguno sobre mámoas?;
   - catálogo del PXOM de Cuntis y del Inventario de Patrimonio de la Xunta: posición exacta, estado y fichas de las mámoas y petroglifos de Cuntis, y si el Marco Carreira está catalogado como menhir;
   - Mañana-Borrazás et al. (2020), Guidoiro Areoso: el contexto de los objetos del Hierro sobre la Mámoa 4;
   - Santos Estévez, *Petroglifos y paisaje social* (CSIC), capítulo de los petroglifos y los castros del Hierro.
20. Comida por clases de E2 (Iria, 19-12-2026, `diseno/economia.md` §16.13). Bloqueado desde la nube: `apeda.gov.in` (portal de mijos) o la tabla IFCT 2017 (NIN-ICMR): energía del panizo (*Setaria italica*), hoy 331 kcal/100 g solo vista en resúmenes. Y, si se encuentran, densidad aparente de la espiguilla de escanda y del mijo (kg/L) para pasar las dosis de Columela a kilos.
21. Trueque de E3 (Iria, 19-12-2026, `diseno/economia.md` §17.13; códice `cambiar-dentro-del-castro.md`). Bloqueado desde la nube: `opendocs.ids.ac.uk` (Davies 1993, «Are coping strategies a cop out?», *IDS Bulletin* 24(4)) y ScienceDirect (Corbett, J. 1988, «Famine and household coping strategies», *World Development* 16(9): 1099–1112; registro comprobado, texto no): ¿el orden en que las familias venden ganado pequeño, ganado de cría y bienes productivos en una hambruna? Y Sahlins, M. (1972), *Stone Age Economics*, cap. 5 (reciprocidad generalizada, equilibrada y negativa según la distancia de parentesco): comprobar que dice lo que citamos.
22. Puerperio y visitas (Iria, 19-12-2026, `diseno/conversacion-frases.md` §19, P1168). Bloqueados desde la nube: `pubmed.ncbi.nlm.nih.gov` (Dennis et al. 2007, «Traditional postpartum practices and rituals: a qualitative systematic review», *Women's Health* 3(4): 487–502: ¿cuánto dura el reposo y si la madre sale de casa?) y `atlasetnografico.labayru.eus` (Atlas Etnográfico de Vasconia, «Puerperio»: la cuarentena y la primera salida). Y, si se encuentra en `ruc.udc.es`, González López (2020), «Creencias, asistencia y nacimiento. Dar a luz en el interior de Galicia (ss. XVII–XIX)»: la recuperación tras el parto.
23. Almacén común y comercio entre castros (Iria, 22-12-2026, 0084 §7: `historia/04-hierro-castreno/almacen-comun-y-comercio-entre-castros.md`). Bloqueados desde la nube:
   - Parcero, C.; Ayán, X. C. (2009), «Almacenamiento, unidades domésticas y comunidades en el noroeste prerromano», en García Huerta y Rodríguez González (eds.), *Sistemas de almacenamiento entre los pueblos prerromanos peninsulares*, Cuenca, pp. 367–422: ¿había almacenes colectivos y quién los controlaba? (prioritario);
   - Álvarez González, Orejas y López González (2020), *Zephyrus* 86: pp. 126–142 (interpretación social de Laias): el PDF de `revistas.usal.es` se corta en la p. 125; probar el número completo o Gredos (`gredos.usal.es/handle/10366/146458`);
   - `estudogeral.uc.pt` (Seabra et al. 2020, Castelinho, *JAS Reports* 30: 102200);
   - `revistas.uminho.pt` (*Fórum*, artículo 2035, casa do conselho de Briteiros y la estructura con banco de Sanfins) y `www.csarmento.uminho.pt` (informes de Briteiros);
   - `castrosdeasturias.es` (Villa Valdés 2007, folleto del Chao Samartín: las «cabañas de asamblea»);
   - Carballo (1998) y Rey et al. (2011): almacenaje en Castrovite.
24. Robo de ganado e investigación (Iria, 22-12-2026, 0085: `historia/04-hierro-castreno/robo-de-ganado-pelea-investigacion-y-aportes.md` §3.2). Bloqueado desde la nube:
   - el PDF de *The National Library of Wales Journal* XXXV (3), 2012, en `www.library.wales` (seguir el rastro del ganado robado de un pueblo a otro en las Marcas de Gales): autor, título y qué dice;
   - una edición o traducción de la ordenanza de los Dunsæte (s. X) y de las leyes galesas sobre el rastro del ganado robado: ¿quien recibe el rastro en su tierra responde del robo?;
   - Kelly (1988), *A Guide to Early Irish Law*: robo, testigos y juramento (páginas);
   - Estrabón III 3, 6 en LacusCurtius (dio 503): emboscadas y persecuciones de los lusitanos.

25. Replanteo de las cabañas circulares (Iria, 24-12-2026, 46a: `game/Fuentes/Solares/README.md`). Bloqueado desde la nube:
   - Ayán, Pope y Alberro, «Una Edad del Hierro redonda: la cabaña circular…» (`3d-repository.hs-mainz.de`, PDF): ¿hay agujero de estaca en el centro, zanja perimetral o rebaje en la roca en cabañas del Bronce Final y Hierro I del Noroeste?;
   - ~~el artículo de *Gallaecia* sobre el castro de Moura (artículo 3376)~~: **corregido el 26-12-2026**: el 3376 es Vázquez Liz, Prieto Martínez y Núñez Jato (2015), sobre Pena Fita (Adai, Lugo), una casa alargada del Bronce, no Moura (`docs/informes/pc-fuentes-2026-12-26-a.md`, punto 25). Lo de Moura sigue sin fuente; si se quiere, buscar de dónde salía;
   - SCARF, «6.2.3.1 Timber Roundhouses» (`scarf.scot`): las zanjas de cimentación (*ring-grooves*) y los agujeros de estaca de las casas redondas de Escocia, como analogía del trazado.
26. El viento de Castrolandín (Iria, 24-12-2026, criterio «abrigo» de `diseno/construccion.md` §5.8: `historia/paleoambiente.md` §1.3). Bloqueados desde la nube (no resuelven): `aemetblog.es`, `repositorio.aemet.es`, `meteo-estaticos.xunta.gal` y `www.redalyc.org`. Leer:
   - AEMET, Delegación en Galicia, «Características de la precipitación en Galicia» (blog, 15-02-2017, y su PDF en el repositorio): la frase sobre los vientos que acompañan a la lluvia (SW en las Rías Baixas, NW en las Rías Altas, según el extracto del buscador);
   - la rosa de los vientos anual y de invierno de la estación de MeteoGalicia más cercana a Cuntis (Caldas de Reis, Lalín o Lourizán), y la de A Estrada si la hay;
   - el artículo de *Ciencias Marinas* en Redalyc 480/48023239002, sobre el viento del SW como portador de humedad en las Rías Baixas (autoría y página);
   - Carballo Arceo (1996), «Os castros galegos: espacio e arquitectura», *Gallaecia* 14–15: 309–357: si habla de la orientación de las casas o del abrigo del viento.
27. Códice de colocar, robo y gente de fuera (Iria, 25-12-2026: `codice/ir-a-por-el-ganado.md`, `huellas-y-rastro.md`, `la-gente-de-fuera.md`). Además de los puntos 24–26, que siguen abiertos:
   - Kelly (1988), *A Guide to Early Irish Law*, pp. 177–186 (según la bibliografía de CODECS), y Binchy (1973), «Distraint in Irish Law», *Celtica* (volumen sin comprobar): ¿el *athgabál* trata aparte el ganado robado o solo las deudas? ¿Aviso, plazo y testigos, como dice la Wikipedia?
   - El estudio arqueológico de los zapatos de Dürrnberg (Museo Alemán de la Minería de Bochum, 2024): fecha, materiales y forma de la suela; hoy solo se ha leído la prensa.
   - Una obra que distinga, en sociedades pastoriles documentadas, recuperar el ganado robado en caliente de atacar, por el plazo (0063 §21.23, punto c): hoy es solo un razonamiento.
   - Cualquier dato de acogida de forasteros, huérfanos o casas que cambian de comunidad en el Hierro del Noroeste o en la etnografía gallega (para `la-gente-de-fuera.md`).

28. Caras y dientes (Iria, 25-12-2026: `historia/04-hierro-castreno/indumentaria-y-aspecto.md` §2.12, para las caras de U2b y U4). Bloqueados desde la nube (no resuelven): `pmc.ncbi.nlm.nih.gov` y `produccioncientifica.usal.es`. Leer:
   - Veiga-Rilo, Martínez Cortizas y López-Costas (2024), *Archaeological and Anthropological Sciences* (en PubMed Central, PMC11446571): salud oral medieval en Pontevedra; comprobar el 64 % de caries (22/34) y qué dice del desgaste y del mijo;
   - el estudio de antropología dental de la población de Cogotas I (43 individuos de 18 yacimientos, según el extracto del buscador; registro en `produccioncientifica.usal.es/documentos/63f4230eeb62043acb9acf3f`): caries, desgaste y piezas perdidas por edad y sexo, como analogía del Bronce de la Meseta;
   - cualquier estudio dental de un esqueleto del Hierro del Noroeste (Asturias o el norte de Portugal), para cerrar lo que se dice de la barba (Diodoro V 28, 3 ya se leyó en LacusCurtius: es de los galos).
29. La casa en duelo y la antorcha (Iria, 25-12-2026: `historia/04-hierro-castreno/guerra-creencias-y-comercio.md` §3.5 y `decoracion-y-objetos-personales.md` §2.9). Bloqueados desde la nube: `livius.org`, `perseids.org`, `estudiosgallegos.revistas.csic.es` y `core.ac.uk` (403). Leer:
   - Diodoro XXXIII 21 (el funeral de Viriato, las 200 parejas), en Perseus o LacusCurtius;
   - el artículo de *Estudios Gallegos* (CSIC) sobre el velorio y la lumbre de la casa (M. Mandianes, según el buscador; descarga 305/311/310) y el de CORE 61917979 (según el registro, es el trabajo de fin de grado de **N. Figueira Dieste**, no un artículo de X. Castro: corregido el 26-12-2026): qué pasaba con el fuego de la casa del muerto, quién cocinaba y cuántos días;
   - la tesis de N. Figueira Dieste, «Velorio, condución e duelo na aldea galega» (USC), por lo mismo;
   - A. Fraguas Fraguas, «Notas sobre el fuego en Galicia» (el buscador lo asocia a un PDF escaneado de revistas.usal.es, la revista con el ISSN de *Zephyrus*, descarga 2542/2585/7080; sin confirmar que sea ese artículo; hay que leerlo con OCR o a la vista): si habla de antorchas de paja o brezo para andar de noche (*fachos*).
30. Puñal de antenas del Noroeste (Iria, 26-12-2026; segunda tanda de piezas de Xoán, `game/Fuentes/Herramientas/README.md` «Segunda tanda», y `historia/04-hierro-castreno/guerra-creencias-y-comercio.md` §1.1). Bloqueados desde la nube:
   - la «Peza do mes» de junio de 2017 del Museo de Ourense (`musarqourense.xunta.gal/sites/default/files/doc/peza_mes/pm_2017_06_esp.pdf`): tipos Cariño y Vilalba, material del puño y de la hoja, cronología;
   - la ficha del puñal de antenas de Viladonga (`viladonga.xunta.gal/en/museo/coleccions/pezas/antenna-dagger`);
   - el catálogo del Museo do Chao Samartín (Villa et al. 2009, fichas 6 y 20–43, en `www.castrosdeasturias.es/descargas/`): el puñal de Taramundi, 243 mm, puño y contera de bronce y hoja de hierro, según el extracto;
   - un artículo de *Gladius* (`gladius.revistas.csic.es`, descarga 56/57/57) que el buscador da sobre el tema;
   - y, si se encuentra, la monografía de A. Veiga sobre los puñales de antenas galaico-asturianos (1980, según el extracto).
   Sirven para fijar el puño (de bronce o de hierro), el largo y si hay alguno fechado hacia el 300 a. C.
31. ✅ (Pereira Menaut, leído el 26-12: informe [`c`](informes/pc-fuentes-2026-12-26-c.md); faltan EDH y HEpOL) La movilidad entre castros (Iria, 26-12-2026; pregunta 59 de `decisiones/pendientes.md` y `diseno/gente-de-fuera.md` §17). La cita de Pereira Menaut (1982: 258) sobre la poca movilidad de la gente entre castros: el códice (`codice/la-gente-de-fuera.md`) dice que se leyó en las páginas escaneadas, pero Iria no pudo volver a comprobarla al revisar la 59 y hasta entonces la pregunta no la usa como prueba. Leer:
   - G. Pereira Menaut (1982), «Los *castella* y las comunidades de *Gallaecia*», *Zephyrus* 34–35, pp. 249–267: si la página 258 dice eso y con qué cifras;
   - lo que digan las inscripciones con la «Ɔ» del *castellum* y el *origo* de gente que vive fuera de su castro (EDH o HEpOL, bloqueadas desde la nube), para saber si es frecuente o rara.
32. Estaturas de niñas y niños del reparto MetaHuman (Iria, 27-12-2026; `arte/demo-arte.md` §2.13 y `tools/render/reparto_personas.py`, tabla `WHO`). Desde la nube no resuelven `www.who.int`, `cdn.who.int`, `estudogeral.uc.pt` ni `baes.uc.pt`. Leer:
   - las tablas de la OMS de talla para la edad: el patrón de 2006 (2–5 años, *height-for-age*, mediana a los 24, 36 y 48 meses) y la referencia de 2007 (5–19 años, tablas «expanded» o de percentiles de niños y de niñas, mediana a cada año cumplido). Cotejar las 36 cifras de `WHO` y corregir las que no coincidan; luego volver a generar con `python3 tools/render/reparto_personas.py`;
   - ✅ **Resultado (28-12-2026, portátil):** las 36 cifras de `WHO` coinciden, al decimal, con la columna M (mediana) de las tablas de la OMS: `lhfa_boys/girls_2-to-5-years_zscores.xlsx` (patrón de 2006; 2, 3, 4 y 5 años) y `hfa-boys/girls-z-who-2007-exp.xlsx` (referencia de 2007; 6–19). Los 5 años salen del patrón de 2006, porque la tabla de 2007 empieza en los 61 meses. No hay nada que corregir ni que volver a generar;
   - H. F. V. Cardoso y S. Garcia (2008), «The not-so-Dark Ages: ecology for human growth in medieval and early twentieth century Portugal as inferred from skeletal growth profiles», *American Journal of Physical Anthropology*, doi:10.1002/ajpa.20910 (copia en `estudogeral.uc.pt/handle/10316/8071`; título completo y páginas [SIN VERIFICAR], solo visto el resumen en el buscador): si da tallas o largos de fémur por edad de niños medievales de Leiria y cuánto se quedan atrás frente a una referencia de hoy. Es la serie infantil más cercana (península, preindustrial) que he encontrado; si trae cifras, sirven para afinar el retraso `DELAY`.
   - ✅ **Leído (28-12-2026, portátil; `estudogeral.uc.pt/bitstream/10316/8071/1/obra.pdf`, manuscrito aceptado, páginas 1–8 leídas en parte).** Título completo: el que sigue a los dos puntos es «Ecology for human growth in medieval and early Twentieth Century Portugal as inferred from skeletal growth profiles». Leiria, cementerio urbano de São Martinho (c. 1211–1553), 25 niños de 0 a 12 años y 47 adultos.
     - **No da estaturas de niños**, solo la diáfisis del fémur según la edad dental: y (mm) = 73,57 + 55,72 x − 10,10 x² + 1,02 x³ − 0,03 x⁴ (tabla 3; r² = 0,97, coeficientes redondeados).
     - **Los niños ya iban retrasados antes de la pubertad:** de media, 2,0 desviaciones típicas por debajo de una serie norteamericana del XIX bien alimentada (Belleville).
     - **En la adolescencia recuperaban parte:** las mujeres adultas ya no difieren de esa serie en el largo del fémur (424 mm); los hombres siguen algo por debajo (451 mm).
     - **Propuesta para Iria, sin aplicar:** `DELAY` pone el retraso a 0 a los 6 años y lo hace crecer hasta el estirón. Leiria sugiere otra forma: retraso ya en la infancia y recuperación después, al crecer durante más tiempo. Es una sola muestra, urbana, medieval y de 25 niños: sirve como analogía [RECONSTRUCCIÓN], no como medida castreña. Si se cambia, hay que volver a generar el reparto y mirar a los niños de 2 a 6 años, que hoy salen con la talla relativa de un niño actual.

33. Prosperar en el castro (Iria, 28-12-2026; `historia/04-hierro-castreno/prosperar-en-el-castro.md`, decisión 0103). Bloqueados desde la nube:
   - Teira Brión y Amado Rodríguez (2014), molinos del Noroeste, *Revista d'Arqueologia de Ponent* 24 (`www.rap.udl.cat/export/sites/Arqueologia/ca/.galleries/Documents/24.18_Teira_Amado.pdf`), y la «pieza del mes» de diciembre de 2017 del Museo de Ourense (`musarqourense.xunta.gal/sites/default/files/doc/peza_mes/pm_2017_12_esp.pdf`): qué molinos rotatorios del Noroeste tienen contexto fechado en el s. IV a. C. y dónde;
   - Mathieu y Meyer (1997), *Journal of Field Archaeology* 24: 333–351, y Saraydar y Shimada (1971), *American Antiquity* 36: 216–217 (tDAR, `core.tdar.org`, y la página del Penn Museum «A Tree Falls in Philadelphia» no resuelven): los tiempos de tala con hachas de piedra, bronce y acero, y qué era el «5,1 a 1» del extracto;
   - Barril Vicente (1999), «Arados prerromanos de la Península Ibérica: las rejas y su distribución zonal», y cualquier reja de arado de hierro de un castro gallego con contexto;
   - Teira (2010), para la fecha de los depósitos sobreelevados de Castrovite y Castro de Pedro.

## 5. ⏳ Bajar la nube LiDAR de Castrolandín (5 minutos, a mano en el navegador)

Para medir el parapeto, el foso y los muros reales en vez de reconstruirlos, hace falta la nube de puntos LiDAR del PNOA. Con el MDT de 5 m del IGN que usan hoy los renders, un parapeto de 1,5 m apenas se nota. El Centro de Descargas del CNIG la ofrece gratis (CC BY 4.0, como el resto de datos del IGN), pero su descarga lleva una protección contra programas automáticos, así que desde la nube no se puede bajar (comprobado el 14-12-2026).

1. Abre https://centrodedescargas.cnig.es/CentroDescargas/catalogo.do?Serie=LIDA3 (PNOA-LiDAR, tercera cobertura).
2. Busca por municipio (Cuntis) o por coordenadas (42,6368 N; 8,5523 O). El archivo es **`PNOA-2024-GAL-536-4721-H29-NPC01.LAZ`** (2024, 5 puntos por m², 53,69 MB).
3. Pulsa el icono de descarga y acepta la licencia.
4. Para que lo use la nube, adjúntalo en el chat con Claude. Si no se puede, guárdalo en el PC; la primera sesión de Claude Code allí lo procesará.

Alternativa más antigua y menos densa: `PNOA-2015-GAL-W-536-4722-ORT-CLA-COL.LAZ` (segunda cobertura, en la serie LIDA2).

Qué se hará con él: un relieve de 0,5 m del cerro, perfiles medidos del parapeto y del foso para la ficha `docs/historia/castros/castrolandin.md`, y la escena de `tools/render/` sobre el relieve real.

## 6. 💤 Bajar los originales de audio de Freesound (cuando el sonido entre en Unreal)

La muestra de sonido (`docs/audio/`) usa las vistas previas públicas de Freesound, comprimidas a 128 kb/s. Para el juego hacen falta los **originales sin comprimir** (WAV o FLAC), y Freesound solo los deja bajar con una **cuenta gratuita** (el estudio no crea cuentas: `CLAUDE.md`, límites).

1. Si te parece bien, crea una cuenta gratuita en https://freesound.org. Si prefieres no hacerlo, se sigue con las vistas previas y con grabaciones propias.
2. Con la sesión abierta, baja cada sonido de la lista «Muestra: sí» de `docs/audio/fuentes.md` con el botón *Download*.
3. Guárdalos en el PC (no en el repositorio: pesan mucho); la sesión de Claude Code en el PC los importará a Unreal.

Alternativa sin cuenta: la API de Freesound también exige registrarse. Sin originales, las vistas previas valen para prototipos, no para el juego final.

**Con fecha (antes de la demo U3c, vie 30-7-2027; Iria, `sonido.md` §18.12):** grabar **llamadas de alarma cortas, sin palabras, de hombres y mujeres** al aire libre y de noche, a 3, 10 y 30 m (ninguna frase, ningún alarido sostenido), y un **tizón del hogar** (leño de roble o de tojo encendido) que se agita. Sin ellas la escena del cercado no vale como versión final.

**Antes de la demo U5 (vie 26-11-2027; `sonido.md` §19.4):** llanto contenido y breve de adulto (hombre y mujer, sin palabras) y de recién nacido; pasos lentos de varios juntos en barro y pasos que llegan de uno en uno a una puerta; para la apertura, un grupo con ganado por una senda de barro (o por capas: pies descalzos y con zapato de cuero, niños, haces de paja y cestos de mimbre a la espalda, un arado de madera arrastrado), un vado pequeño cruzado por vacas y ovejas, haces y cestos que se dejan en el suelo, la llamada al ganado sin palabras de un pastor y una pastora, y cerdos rústicos arreados con vara.

**Antes de la parada U4a (vie 17-9-2027; `sonido.md` §20, `docs/audio/fuentes.md` §11):** pasos propios descalzos y con zapato de cuero blando en tierra pisada seca y mojada, barro, hierba mojada, losa de granito, monte (tojo y brezo) y el suelo de tierra y helecho de una cabaña, grabados de cerca y a la altura de la cabeza; la lana gruesa seca y empapada al andar y al sentarse; sentarse en un banco de tierra; una piel colgada de puerta; respiración sin actuar de mujer, hombre, persona mayor y muchacho al cargar y cansados; un hogar en el suelo sin chimenea; las manos con cada herramienta de `game/Fuentes/Herramientas/`. Sin estas, la muestra vale para juzgar niveles y transiciones, no como sonido final.

Pendiente también, sin prisa: **grabaciones propias** de lo que no existe con licencia libre (molino de vaivén de piedra, telar de pesas, lluvia sobre paja, murmullo de pueblo sin palabras; del monte, tojo y brezo ardiendo, hoz o podadera en tojo, un haz de paja larga que arde, tierra echada con pala de madera sobre brasas, el soplido sobre una brasa y el brezo que prende, un palo contra paja de cubierta, agua de una vasija de barro y voces de aviso sin palabras: `sonido.md` §16.9). Se propondrán al director con su coste en la fase de pulido.

## 7. ⏳ Arte en el PC: licencias, MetaHuman, vegetación y luz (Xoán, biblia visual §5.4; 16-12-2026; puntos 1, 3 y 7 hechos el 19-12)

Para una sesión de Claude Code en el PC, salvo el punto 5, que es opcional y a mano:
1. ✅ **Licencias, antes de descargar nada.** Leer el EULA de Unreal en lo que toca a MetaHuman y la licencia estándar de Fab para Megascans, y anotarlos en `docs/licencias.md`. Según la prensa, MetaHuman es gratis por debajo de 1 M$ desde la 5.6 y Megascans vuelve a ser gratis desde noviembre de 2026. Está [SIN VERIFICAR] porque desde la nube no abren fab.com, cgchannel.com ni digitalproduction.com.
   - **Resultado (19-12):** anotado en `docs/licencias.md`, «Unreal Engine, MetaHuman, Fab y Megascans». EULA de Unreal, **actualización 23 (10-12-2026)**: 5 % de regalías por encima de 1 M$ por producto, asientos solo por encima de **10 M$** al año. MetaHuman, incluido en la licencia de Unreal desde la 5.6 (**confirmado**); la restricción de IA se quitó en la actualización 22. Fab EULA (1-10-2024): uso comercial sin atribución, prohibido repartir los recursos sueltos salvo a colaboradores en un repositorio privado. Megascans: **las 169 fichas encontradas cuestan 0 $** en los dos niveles (confirmado por precio, sin anuncio oficial localizado).
2. **Cara de prueba con MetaHuman.** Instalar el plugin y hacer una cara con la estatura de la biblia: 155 cm las mujeres y 163 cm los hombres de media. **Sustituido por §10.6** (27-12, 0095).
   - ✅ **Hecha en el portátil (26-12, por decisión del director).** El plugin `MetaHumanCharacter` ya viene con la 5.9; el director bajó del lanzador «MetaHuman Creator Core Data» (5,9 GB). `tools/unreal/metahuman_prueba.py` crea una mujer de 155 cm y un hombre de 163 cm desde dos muestras de Epic (Jelena y Jorge) y los fotografía: piel, ojos, pelo y cuerpo salen bien, sin pedir cuenta (unos 7 min). Medidos en la foto, unos 156 y 165 cm. El plugin solo se activa con `-EnablePlugins`, no está en el `.uproject`; los personajes quedan en `/Game/PruebaMetaHuman`, fuera del repositorio.
   - **Falta:** montarlos como personaje de juego y prepararles los gestos (*assembly* y *auto rig*; lo segundo puede pedir la cuenta de Epic); medir cuántos caben en pantalla y juzgar el aspecto en el PC del hermano. **Para Xoán e Iria:** rasgos, pelo, complexión y ropa de la época; las muestras de Epic no valen (flequillo teñido, camiseta).
   - ✅ (26-12, 21:25, §0) **Para Antía:** con la interfaz de Unreal, los paneles de metas, sitios y asamblea aún decían «Escribe «meta…»», «sitio…» o «sondear…». No se ha tocado: `texto_interfaz` exige que las frases sean idénticas a las del texto, y hacen falta botones.
3. ✅ **Inventario de especies en Fab, cada una con su licencia:** *Quercus robur*, *Ulex*, *Cytisus*, *Erica*, *Calluna*, *Pteridium*, *Alnus*, *Corylus*, *Fraxinus*, *Salix*, *Rubus* y *Sambucus*.
   - **Resultado (19-12):** [`informes/fab-especies-2026-12-19.md`](informes/fab-especies-2026-12-19.md). Gratis de Quixel: carballo, queiruga, fento, amieiro, abeleira, salgueiro (*S. caprea*) y sabugueiro; fresno a medias. **No hay tojo** en Fab, ni pagando; xesta, *Erica arborea* y silva, solo de pago (unos 60–70 $ en total, sin comprar nada). Las Megaplants indican UE 5.7–5.8 y el proyecto está en la 5.9: probar antes.
4. **Prueba de luz en Unreal.** Una cabaña de 4 m cuya única luz sean la puerta y el hogar, con humo bajo el cono. Medir el coste de Lumen y de la niebla volumétrica: es la base del presupuesto de rendimiento de Antía.
5. **Opcional, a mano: fotogrametría** de las piedras de Castrolandín, si alguien puede ir a Cuntis. Hacen falta 200–400 fotos con el móvil, con luz nublada y sin tocar nada.
6. **Red de la nube.** `www.fab.com` no resolvía desde la nube aunque está permitido (0020 §3), y `www.metahuman.com` no está permitido. Se propondrá al director.
7. ✅ **Licencia del Copernicus DEM (17-12, mapa del Noroeste).** Abrir el PDF de la licencia del GLO-90 (enlazado desde `registry.opendata.aws/copernicus-dem` o en `documentation.dataspace.copernicus.eu`) y confirmar en `docs/licencias.md` que permite uso comercial y modificación y cuál es la frase exacta de atribución. Desde la nube los datos bajan (`copernicus-dem-90m.s3.amazonaws.com`), pero esas dos páginas no resuelven.
   - **Resultado (19-12):** leído el PDF *Copernicus Contributing Mission Data Access* (ESA, 21-2-2025), anexo «COP-DEM-GLO-90-F», págs. 19–21: gratis, mundial, sin límite de tiempo; permite reproducir, distribuir y **modificar**, sin restringir el uso comercial. Con datos modificados, la frase es «produced using Copernicus WorldDEM™-90 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved»: **el pie del mapa del Noroeste usa la de los datos sin modificar y hay que cambiarla** (Xoán). Anotado en `docs/licencias.md`.

## 8. ✅ Hacer público el repositorio en GitHub (hecho el 16-12; 0032 §1)

Con el repositorio público, las comprobaciones automáticas (CI) son gratis y sin límite de minutos, también en Windows. El estudio no puede hacerlo desde la nube: el proxy no deja cambiar los ajustes del repositorio. Ya está preparado: no hay claves, correos ni tu nombre en el historial, y `LICENSE.md` deja claro que todos los derechos son tuyos.
1. En github.com, abre el repositorio JUEGO-CELTA → **Settings** (arriba a la derecha, la rueda dentada) → pestaña **General**.
2. Baja hasta el final, a **Danger Zone** → **Change repository visibility** → **Change to public**.
3. GitHub pide confirmar varias veces; al final escribe el nombre del repositorio. Si te pide la contraseña o el código de verificación, es normal.
4. Avísanos en el chat. El estudio relanza la CI y comprueba que pasa en Linux y Windows.

Si lo prefieres privado, la alternativa es subir el límite de gasto en **Settings → Billing and licensing → Budgets and alerts** y revisar la tarjeta en **Payment information**.

## 9. ⏳ La sesión de lo visual en el PC del hermano (decisión 0090; Xoán, 25-12-2026)

Una sesión por hito (U3, U4 y U5), hecha de una vez. El director solo lanza las órdenes y deja el PC a la sesión de Claude Code (§0); la sesión afina, mide y guarda una captura por punto en `game\Saved\Capturas\hermano_<hito>_<n.º>.png`. Xoán las juzga después contra sus láminas de `docs/capturas/render/` (la misma hora y el mismo sitio). Nada de esto se puede juzgar en el portátil (Iris Xe, modo portátil).

**Cómo se juzga siempre.** Cada plano con `CsvProfile Frames=1800` como en §3.11: **p95 del fotograma ≤ 33,3 ms** a 1080p (0074) y memoria de vídeo ≤ 7 GB de 8 (`stat RHI`, demo-unreal §3). Cada ajuste visual se mide encendido y apagado y se apuntan los ms que cuesta. El orden de lo que se apaga si no cabe: primero la niebla volumétrica, luego la densidad de matas lejos, luego las sombras virtuales (a mapas en cascada) y, lo último, Lumen.

**Antes de la primera sesión (U3), en el portátil o en la nube:**
- El PC del hermano se limpió el 19-12: hay que **reinstalar** Unreal 5.9 y Visual Studio como en §2–§3, o llevar la carpeta del portátil.
- **Las plantas de Fab, con LOD.** Hoy no hay ninguna en el proyecto (en su lugar salen conos y esferas del motor, o las matas de Xoán). Al bajarlas (§7.3) se coge de cada especie la versión **con cadena de LOD y cartel lejano** (los Megascans de siempre: aliso, avellano, sauco, helecho), no solo la Megaplant con Nanite. Sin Nanite (el portátil), una Megaplant se pinta con su malla de reserva y sin LOD: con los 12 000 robles que caben en el plano A serían **130–320 M de triángulos** (estimación de `tools/render/presupuesto_vista.py`, [SIN VERIFICAR] hasta abrir una), frente a unos **6 M** con LOD. Se apunta en `docs/licencias.md` la fecha y la versión de cada una. El roble y la queiroga solo están como Megaplant: si no traen LOD en la 5.9, Xoán les hace el cartel lejano como el de las matas.
- **Distancias de corte** de las plantas en `terreno_nivel.py` (Antía): hoy las 110 000 matas y árboles no tienen ninguna. Propuesta: matas 350 m, arbustos 700 m, árboles sin corte, tocones 150 m.

### 9.1 Sesión de U3 (tras el 7-5-2027): el plano A, la croa y el interior

| N.º | Qué mirar | Cómo se juzga |
|---|---|---|
| 1 | **Fps de los planos A, B y C** en alta, y media si alta no cabe | p95 ≤ 33,3 ms y vídeo ≤ 7 GB; se apunta la media, el hilo del juego y la GPU. Si manda `GameThreadTime`, es para Antía, no para el arte |
| 2 | **Luz y exposición de día**: el sol de mediodía, la tarde baja y el día nublado (el más gallego) | La exposición, con rango fijo (EV100 mínimo y máximo, sin que «bombee» al girar). El cielo nublado no se quema a blanco; la sombra bajo el alero y de los robles conserva color. El granito y el brezo de la cubierta se leen con textura al sol y a la sombra, como en `cabana-dia.jpg` |
| 3 | **La noche y la velada** | Oscuro de verdad, no un día azulado. Desde el plano A se cuentan las casas por el fuego de sus puertas. Al pasar del hogar a lo oscuro, la exposición tarda 1–2 s, sin saltos. Como `cabana-noche.jpg` |
| 4 | **Lumen fuera** | Sin manchas que tiemblan al mover la cámara ni luz que se cuela por la junta del barro y la cubierta. Coste en ms frente a `r.DynamicGlobalIlluminationMethod 0` |
| 5 | **Niebla**: la de altura y la volumétrica; la néboa de la mañana en la vega | La comarca se pierde a gris azulado como en las fotos de la zona; la costura entre el relieve fino y el lejano no se ve; la niebla de la vega queda abajo y no tapa la croa. Coste de la volumétrica |
| 6 | **Sombras virtuales** | Ni parpadeo ni dientes en las matas y en la cubierta con la cámara a 40 m en marcha; coste frente a las de cascada |
| 7 | **Densidad y saltos de LOD de la vegetación y los campos** | Al mover la cámara a la velocidad normal, ningún salto visible a menos de 50 m. Los campos pasan al LOD1 a unos 50 m y a la lámina a unos 120 m (nuevos tamaños de pantalla, 25-12); las matas, al cartel a unos 20–30 m. La mancha de monte y de bosque cuadra con la ortofoto y con `suelo-vegetacion.jpg` |
| 8 | **Los campos en 4 estados** (criterio 4 de U3) bajo la luz de su mes | Sembrado, crecido, segado y rastrojo se distinguen desde el plano A también con nublado; nada de amarillo de trigal moderno en primavera |
| 9 | **El interior del plano C**: la puerta como única luz de día, el hogar y el humo bajo el cono | El fondo en penumbra y el telar y el molino a la luz de la puerta (manifiesto de `Interiores`, «estados»). Sin luz de Lumen que atraviese la pared. El humo se ve contra la puerta y no llena la cabaña de gris. p95 del plano C. Si Lumen no cabe, luces falsas de rebote (riesgo 8 de demo-unreal) |
| 10 | **Barro y hollín** con las texturas de biblioteca | El hollín (canal R), solo arriba por dentro y alrededor del hogar; el barro salpicado (G), en los 40 cm de abajo por fuera. Tras la lluvia, más oscuro y con brillo bajo |
| 11 | **La cubierta** de brezo | Con el sol bajo, las hiladas hacen sombra y no brilla como plástico (rugosidad alta); el salto de LOD a 0,35 y 0,12 no se nota desde el plano A |
| 12 | **El agua**: el regato y la fuente, si ya están en `Primera` | Agua oscura y parda, que refleja el cielo nublado; nada de azul de piscina. Hoy no hay agua en el nivel: si sigue sin haberla, se apunta |
| 13 | **Las huellas** (U3c), en los tres pasos de lluvia | Se leen a 2–5 m y la tira del rastro sigue el camino pasados 15 m; el coste del relieve de la calca (POM) |
| 14 | **El corte de las plantas** (`game/Fuentes/Terreno/corte_plantas.json`: matas y helechos 350 m, arbustos 700 m, tocones 150 m, árboles sin corte) | `TERRENO: OK` dice las distancias. Al alejar la cámara del gestor y girar, las matas y los arbustos se disuelven (fundido del 80 al 100 %) sin desaparecer de golpe ni dejar el monte calvo a media distancia; si salta, se sube la distancia en el JSON o se añade el fundido por píxeles al material de Fab |

### 9.2 Sesión de U4 (tras el 18-6-2027): la gente de cerca

| N.º | Qué mirar | Cómo se juzga |
|---|---|---|
| 1 | **Plano D**: tercera persona en la croa a la hora de comer, con todos cerca; y A, B y C otra vez | p95 ≤ 33,3 ms y vídeo ≤ 7 GB con las caras MetaHuman. Si no cabe, LOD más agresivo y pelo en tarjetas, no en hebras, lejos de la cámara |
| 2 | **Las caras y la piel** a la luz del día nublado y del hogar | Piel con transluminación suave, sin cera ni maquillaje; las manos y las uñas de trabajo de la biblia (`indumentaria-y-aspecto.md` §2.12) |
| 3 | **La lana**: de diario, mojada y con vendas | La mojada, más oscura y pesada; sin brillo de tela sintética |
| 4 | **Herramientas a 40 cm** | El hierro forjado y la madera del mango con detalle a esa distancia (texturas de 2K que cargan), sin mipmaps borrosos (`stat streaming`, sin «over budget») |
| 5 | **El interior de noche** (yacijas durmiendo): solo las brasas | Se distinguen las formas dormidas; la exposición no levanta la noche a día |
| 6 | **El ganado de cerca** | El pelo y la lana con su color de la biblia (§3.4); las pezuñas con barro |

### 9.3 Sesión de U5 (antes del 16-7-2027): la demo entera

| N.º | Qué mirar | Cómo se juzga |
|---|---|---|
| 1 | **El recorrido de 10 minutos** grabado y los planos A–D, **en el paquete** (sin editor) | p95 ≤ 33,3 ms en todo; el paquete no rinde peor que el editor |
| 2 | **La luz de las cuatro estaciones** | El sol de mediodía, a unos 24° en el solsticio de invierno y unos 71° en el de verano (latitud 42,6° N); el invierno más frío de color, no solo más oscuro |
| 3 | **La quema de febrero**: fuego, humo y ceniza | Se ve desde el plano A; el humo se va con el viento del día; cuesta lo medido y no hunde el p95 |
| 4 | **Las calidades del menú** (baja, media y alta) | Cada una cumple 0074 en el PC del hermano y apaga lo que dice el orden de arriba; nada se ve roto en baja |
| 5 | **Las 20 capturas del pase de Iria** | En alta, con la misma exposición y el pie «reconstrucción» donde toque; sin nada que la lámina no tuviera |

**Al acabar cada sesión:** las capturas y los CSV se suben a una rama `claude/pc-hermano-<hito>`, con una tabla de cada punto (ms, captura y «bien» o qué falla) al final de este apartado. Lo que haya que cambiar en las piezas, para Xoán; en los ajustes y el código, para Antía.

## 10. ⏳ Megascans, Megaplants y MetaHuman: añadirlos gratis, bajarlos y usarlos sin Nanite (decisión 0095, 61 a; Xoán, 27-12-2026; rama `claude/xoan-fab-metahuman`)

La lista son **54 fichas de Quixel** (Megascans y Megaplants), con su porqué, en [`arte/fab-fichas.md`](arte/fab-fichas.md). Los datos están en `game/Fuentes/Fab/fichas.json`. Las 54 costaban **0 $** el 27-12-2026, con la licencia estándar de Fab. **Antes de que el director añada nada, Iria revisa la lista** (0095): lo que ella quite se borra de `fichas.json`.

### 10.1 Lo que haces tú, director: añadir las fichas a tu biblioteca de Fab (unos 15 minutos, sin pagar nada)

Añadir una ficha a la biblioteca es gratis y no descarga nada. La licencia que manda es la **del día en que la añades** (licencia de Fab, §7 a): por eso hay que **apuntar la fecha**.

1. **Apunta la fecha de hoy** en un papel o en el chat: «Fab, añadidas el …».
2. **Abre la lista de fichas.** Tienes una página privada con un enlace por ficha y una casilla para marcar: https://claude.ai/artifact/7vcWLt6MzfhjHc5vM93UHr (27-12, ya revisada por Iria; se abre también en el móvil). La sesión del portátil puede dejarte la misma página abierta en Edge (§10.2, paso 1). También vale la lista de `docs/arte/fab-fichas.md` en GitHub: cada nombre es un enlace.
3. **Entra en Fab:** en el primer enlace, arriba a la derecha, pulsa **Sign in** («Iniciar sesión»). Usa la misma cuenta de Epic que el lanzador de Unreal. Solo la primera vez.
4. **Haz esto con cada ficha, de arriba abajo:**
   1. pulsa su enlace: se abre la ficha en una pestaña nueva;
   2. comprueba que pone **Free** o **0 $**;
   3. pulsa **Add to My Library** («Añadir a mi biblioteca»);
   4. si te pide elegir licencia, elige **Personal** (no «UEFN – Reference only»); si te pide aceptar las condiciones, acéptalas;
   5. cierra la pestaña y marca la casilla en la lista.
   - Si una ficha ya está en tu biblioteca, pone **In My Library** («En mi biblioteca»): márcala y sigue.
5. **Si alguna pide pagar** (un precio que no es 0, o un botón **Buy** o **Comprar**), **no la compres**: déjala sin marcar y sigue con la siguiente.
6. **Las 26 primeras son las que más cambian la escena.** Si te cansas, con esas basta por hoy.
7. **Al acabar:** escribe en el chat «Fab, añadidas el <fecha>; sin añadir: <números>». Con eso, Breogán y la sesión del portátil apuntan cada licencia en `docs/licencias.md`.

No tienes que bajar nada ni abrir Unreal: lo baja la sesión del portátil.

### 10.2 La sesión del portátil: preparar la lista y comprobar los precios (antes de §10.1)

1. `python tools\render\fab_fichas.py --comprobar`. Vuelve a leer cada ficha en Fab y avisa si alguna ya no es gratis, cambió de licencia o está marcada NoAI. Si alguna avisa, apúntalo aquí y quítala de la página. Después, `python tools\render\fab_fichas.py --html build\pc-web\fab-lista.html` y `start msedge build\pc-web\fab-lista.html` (la página del paso 2 de §10.1).
2. Cuando el director diga la fecha, rellena `"anadida": {"fecha": "AAAA-MM-DD"}` en cada ficha de `game/Fuentes/Fab/fichas.json` que haya añadido. `python tools\render\fab_fichas.py --licencias` da las filas para la tabla «Fichas de Fab en la biblioteca del director» de `docs/licencias.md`.

**Resultado del paso 1 (27-12-2026, portátil):** «54 fichas, 0 con algo que mirar». La página no se ha dejado abierta en Edge: vale la del enlace de §10.1.

### 10.3 La sesión del portátil: bajarlas a una carpeta del proyecto que git no sube

**Antes de nada, git.** `game/.gitignore` ya ignora estas carpetas:
- `Content/Fab/`, `Content/Megascans/`, `Content/MSPresets/` y `Content/Quixel/`;
- `Content/Megaplants*/`, `Content/MetaHumans/` y `Content/MetaHumanCharacters/`;
- `Content/Terceros/` y `Content/Vegetacion/Fab/`.

Comprueba con `git check-ignore -v game/Content/Fab/x.uasset` que sale la regla. **Después de cada descarga**, `git status --porcelain game` no debe enseñar nada nuevo en `game/Content`. Si aparece una carpeta nueva, hay dos salidas: mueve su contenido en el editor a `/Game/Terceros/` (clic derecho → *Move*, y luego *Fix Up Redirectors*) o añade su línea al `.gitignore` **antes de cualquier commit**. Nunca subas un `.uasset` de Fab.

**Cómo se baja cada tipo** (la columna «cómo se baja» de `fichas.json`):
1. **Las de Megascans** (superficies, calcas y 3D sin versión de Unreal en la ficha):
   - desde el editor, en **Window → Fab**, pestaña de la biblioteca: elige cada ficha y pulsa **Add to Project**;
   - en el portátil, calidad **Medium** (texturas de 2K) y, si la ventana lo ofrece, **sin Nanite**;
   - van a `/Game/Fab/...`, que es lo que se ignora;
   - si en *Window* no está Fab, instala el complemento Fab para la 5.9 desde el lanzador (Unreal Engine → Fab, o Biblioteca → Complementos) [SIN VERIFICAR cómo se llama en la 5.9].
2. **Las de paquete de Unreal** (las 10 Megaplants, el aliso clásico y el avellano clásico):
   - desde el **lanzador de Epic** → Unreal Engine → **Biblioteca → Fab**: busca la ficha y pulsa **Add to project** (*Añadir al proyecto*);
   - si `Lethes` (5.9) no sale en la lista, marca **Show all projects** y elige la versión más nueva que ofrezca: 5.8 para las Megaplants y 5.6 para el aliso y el avellano;
   - apunta en qué carpeta de `Content/` caen.
3. **El orden:**
   - primero las fichas 1–17 (suelos y rocas, que no dependen de Nanite);
   - después el aliso (19) y el avellano (20) clásicos;
   - y por último **una sola Megaplant, el roble (18)**, para la prueba de §10.4.
4. **Al acabar cada tanda, apunta en `fichas.json`** la carpeta y la versión bajada de cada ficha (`"anadida": {"fecha": …, "version": "UE_5.8", "carpeta": "Content/…"}`), y en la tarea, cuántos MB ocupa.

**Resultado (28-12-2026, portátil; con el director delante):** ✅ las 20 fichas del orden de arriba, bajadas. `git status` limpio tras cada tanda; carpeta y versión, en `fichas.json` y en `docs/licencias.md`. Todo se bajó desde *Ventanas → Fab* del editor (también los paquetes: ofrece la versión más parecida), sin el lanzador.

| Tanda | Carpeta de `game/Content/` | MB |
|---|---|---|
| 1–17, suelos y rocas (Medium, 2K) | `Fab/Megascans/…` (y `Fab/Materials`, `Fab/Textures`…) | 446 |
| 19, aliso (UE 5.6) | `BlackAlder/` | 8 075 |
| 20, avellano (UE 5.6) | `CommonHazel/` | 4 772 |
| Compartido por los dos árboles | `MSPresets/` | 11 |
| 18, roble Megaplant (UE 5.8) | `Megaplant_Library/Tree_English_Oak/` | 192 |

- **Tres carpetas no estaban en `game/.gitignore`** y git las veía: `BlackAlder/`, `CommonHazel/` y `Megaplant_Library/` (la regla decía `Megaplants*/`; ahora, `Megaplant*/`). Añadidas antes de cualquier commit.
- **El «+» de la biblioteca de Fab baja la versión Raw de 8K**, aunque la calidad preferida sea media. Hay que entrar en la ficha y pulsar *Añadir al proyecto* con «calidad media».
- **Lo importado de Megascans queda sin guardar:** *Archivo → Guardar todo* tras cada tanda.
- **Las seis rocas entran con Nanite activado** y la ventana no ofrece quitarlo: se quitó con Python. Traen un solo LOD, de 1 724 a 11 378 triángulos; faltan los 4 LOD de §10.5.
- **Los paquetes de árbol no dejan elegir calidad.**
- **Para Xoán e Iria:** *Forest Path* (10) se ve rosada en la ficha.

### 10.4 La sesión del portátil: ¿abren las Megaplants en la 5.9?

Las Megaplants indican UE 5.7–5.8. La documentación de Epic del editor de vegetación (PVE, página de la 5.9) avisa de dos cosas: es experimental y los recursos de 5.7 **no se abren en 5.8**. Hay que mirar qué pasa en 5.9, con el roble primero:

1. **En una rama** `claude/pc-fab`, activa los complementos:
   - en **Edit → Plugins**, **Procedural Vegetation Editor** (en *Experimental*) y **Dynamic Wind**, si sale;
   - en **Project Settings → Rendering**, **Nanite Foliage**;
   - reinicia el editor.
   - Esto cambia `Lethes.uproject` y `Config/DefaultEngine.ini`: anota los nombres exactos de los complementos para que Antía los añada a `ENGINE_PLUGINS` de `tools/validar_unreal.py`, y pasa `python tools\validar_unreal.py` antes del commit.
2. **Abre el editor normal, no en modo portátil** (DirectX 12; solo para mirar, aunque vaya lento) y prueba:
   - el **grafo de PVE** del roble: ¿abre, o da error?
   - una de sus mallas de follaje y una de las mallas con esqueleto: ¿se ven en la vista?
   - el registro (`Saved/Logs/Lethes.log`): copia los errores que nombren PVE, Nanite o Megaplant.
3. **Clasifícalo:**
   - **A**, abre todo;
   - **B**, abren las mallas pero no el grafo;
   - **C**, no abre nada.
   - Con **C**, se dejan las Megaplants y siguen el aliso y el avellano clásicos y los árboles propios: díselo a Xoán y no bajes las otras 9.
   - Con **A** o **B**, prueba otra (el brezo, 21) y sigue.

**Resultado (28-12-2026, portátil): A, abre todo.** Los 57 archivos del roble cargan (0 fallos), se abren el grafo de PVE (`PVE_English_Oak_Forest_01`), un árbol y una rama, y el registro no tiene ningún error de Nanite, PVE ni Megaplant. Foto de los cuatro robles y una rama: `docs/capturas/unreal/roble-megaplant-portatil.jpg`.

- **Cómo se probó:** complementos activados solo en la orden, sin tocar `Lethes.uproject` ni `DefaultEngine.ini`, así que no hizo falta la rama `claude/pc-fab`: `-dx12 -EnablePlugins=ProceduralVegetationEditor,DynamicWind,NaniteAssemblyEditorUtils "-ini:Engine:[/Script/Engine.RendererSettings]:r.Nanite.Foliage=1"`. Si se adoptan, esos son los nombres para `ENGINE_PLUGINS`; no se han añadido.
- **En el portátil no sirve tal cual:** la Iris Xe no tiene `atomic64`, que Nanite necesita, y se ve la malla de reserva, con el tronco roto y la copa rala. Hay que exportar la malla estática desde el grafo (§10.5) o seguir con el roble propio. No se ha probado la exportación.
- **Para Antía, antes de juzgar Nanite en el PC del hermano:** el proyecto compila DirectX 12 solo en SM5 (`BaseEngine.ini` trae `+D3D12TargetedShaderFormats=PCD3D_SM5` y `DefaultEngine.ini` no añade SM6, aunque su comentario lo da por hecho). El editor avisa de que Nanite no se verá bien sin SM6.
- **Para Xoán:** son robles de bosque, altos y estrechos (8 a 18 m); no valen como roble viejo de copa ancha.
- **Sin probar:** el brezo (21) y las otras Megaplants.

### 10.5 La sesión del portátil: usarlas sin Nanite (0090)

En el portátil todo va sin Nanite (`primera.ps1 -Portatil`: `r.Nanite 0`, DirectX 11). Lo que hay que hacer con cada tipo:

| Tipo | Qué hacer | Cómo se comprueba |
|---|---|---|
| Superficies y calcas (suelos, roca, barro, ceniza) | Nada especial: son texturas. En el portátil, a 1K o 2K | `TERRENO: OK` y una captura del plano A en baja |
| Mallas 3D de Megascans (rocas, tocones, troncos, hierbas, helecho, zarza, saúco) | Al importar, sin Nanite. En el editor de la malla, mira **LOD Settings**: si trae menos de 3 LOD, pon *Number of LODs* = 4 y *Apply Changes* (reducción automática) | Ningún LOD0 de roca por encima de unos 20 000 triángulos en el portátil; `TERRENO: OK` sigue diciendo qué mallas no tienen LOD |
| Árboles clásicos (aliso 19 y avellano 20) | Traen 7 LOD y carteles lejanos: valen tal cual | El salto de LOD no se ve desde el plano A (se juzga en el PC del hermano) |
| Megaplants (con A o B en §10.4) | En el grafo de PVE, nodo **Export**, elige la salida de **malla estática** (no *Nanite Foliage*). Guárdala en `/Game/Vegetacion/Fab/` (ignorado). Después, 4 LOD automáticos. Si no se puede exportar, mira la malla de reserva que hace Nanite para las plataformas sin Nanite (*Fallback*) y cuántos triángulos tiene | Roble: LOD0 ≤ 30 000 triángulos, LOD1 ≤ 8 000 y LOD2 ≤ 2 000. Más lejos, el cartel lejano que hago yo. Con 12 000 robles en el plano A, si pasa de 6 M de triángulos (`tools/render/presupuesto_vista.py`), se apunta y se queda el roble propio en el portátil |
| MetaHuman (cuando llegue, `arte/demo-arte.md` §2) | Las personas, como multitud: pelo de tarjetas en calidad baja y LOD bajos | Que el juego abra y la gente ande: no se juzga el aspecto |

Al acabar: capturas `game\Saved\Capturas\fab_<n.º>.png` del plano A en baja, con y sin las fichas, y una línea por tipo en esta tarea («bien» o qué falla). El aspecto se juzga en el PC del hermano (§9). Lo que haya que cambiar en las piezas es para Xoán; lo de los complementos y `terreno_nivel.py`, para Antía.

**Estado (28-12-2026):** ✅ suelos y rocas, montados con la orden de §10.7 (resultado allí). `docs/capturas/unreal/valle-fab-portatil.jpg` es el «antes» y `valle-fab-despues-portatil.jpg`, el «después», con los mismos planos. Se repite con `primera.ps1 -Portatil -SoloJugar -SinVentana -SinCifras -SegundosJuego 40 -Recorrido croa:60+croa:14+campo:robledal_valle:40+croa:200+campo:agra_de_abajo:30`.

### 10.6 MetaHuman en el portátil: solo comprobar (`arte/demo-arte.md` §2.7)

**Antes de juzgar nada (Iria, `demo-arte.md` §2.13):** `metahuman_gente.py` intenta quitar el pelo, la barba y la ropa de serie del preajuste (`strip_stock`; el registro dice «sin pelo ni ropa de serie» o «quedan de serie: …»). Si no puede, las capturas salen como `mh_<id>_<plano>_NO_JUZGAR.png`: valen para la prueba técnica, pero nunca se enseñan como «la gente». Apunta en la tarea los nombres reales de la colección de la 5.9 que dé el registro, para que Xoán los fije. Nada de capturas de cerca con la boca abierta mientras los dientes no lleven su material.

1. En una rama `claude/pc-metahuman`, activa los complementos de MetaHuman que trae la 5.9 (**Edit → Plugins**, busca «MetaHuman»). Apunta sus nombres para `ENGINE_PLUGINS` y comprueba que el proyecto compila y abre.
2. **Crea una persona de prueba con el guion de Xoán** (27-12): `powershell -ExecutionPolicy Bypass -File tools\unreal\metahuman.ps1 -Solo 1` (unos 5 minutos; `-Solo 1-6` las seis primeras; `-Ensamblar` ensambla con **UE Optimized** en calidad baja). Sale de `game/Fuentes/Personas/reparto.json` y de `tools/unreal/metahuman_gente.py`: altura de la ficha, cara por coeficientes (los hijos con la de sus padres), dientes gastados según la edad y maquillaje a cero; **ningún peinado ni ropa de MetaHuman** (veto de Iria), así que saldrá calva. Apunta aquí:
   - la línea `METAHUMAN: OK …` y las `MHG: …`, sobre todo «medidas del cuerpo: …», «preajustes disponibles: …» y cada «sin campo …» (los nombres que Epic no publica: Xoán los corrige con ellos);
   - las capturas `game\Saved\Capturas\mh_MH_01_cara.png` y `_cuerpo.png`;
   - con `-Solo 14` (una niña de 2 años, 80 cm), si MetaHuman acepta esa altura o la corta: es la prueba de los niños (`arte/demo-arte.md` §2.2, plan B).
   Epic recomienda una gráfica de 8 GB y 32 GB de memoria: en la Iris Xe puede ir muy lento o no abrir. Si no abre, apúntalo y para: se hace en el PC del hermano. A mano, si el guion falla: **clic derecho en el Content Browser → MetaHuman → MetaHuman Character**, en `/Game/MetaHumans/`.
3. Si abre, prueba que una prenda propia (la túnica de `game/Fuentes/Personas/`, cuando esté) encaja en su cuerpo.
4. **No se juzgan caras en el portátil** y no se sube nada de `/Game/MetaHumans/` (ignorado).

**El pelo propio (Xoán, 27-12; rama `claude/xoan-peinados`).** Como el pelo de serie se quita, cada persona lleva el nuestro: 11 peinados, 4 barbas y 3 cintas de lana en tarjetas de pelo, con 3 LOD (`game/Fuentes/Personas/Pelo`, de `tools/render/pelo_juego.py`; lámina `docs/capturas/render/peinados.jpg`). Quién lleva qué lo dice `reparto.json` (`tools/unreal/pelo_poner.py`).

5. **Antes de `metahuman.ps1`, importa el pelo una vez:** `powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1 -Solo Peinados` (un par de minutos). Crea `/Game/Castro/Peinados` con las tres texturas, los materiales `M_Lethes_Pelo` y `M_Lethes_PeloLana` y las 18 mallas sin Nanite. Apunta la línea `CABANAS: OK 18 piezas de pelo…` o el error.
6. **Luego `metahuman.ps1 -Solo 1`** pone a la persona su peinado, su barba y su cinta, cada uno como una malla pegada al hueso `head`. En el registro sale `pelo propio: Pelo_AtadoAtrasEntradas, Barba_CortaDesigual (cabeza x1.00)`. Si sale `pelo propio sin poner (…)`, apunta el error entero.
7. **Mira la captura `mh_MH_01_cara.png` y apunta:**
   - si el pelo **encaja** en la cabeza o si flota, se hunde o está corrido. Si no encaja, selecciona en el editor el actor `MH_01_SM_Pelo_…`, muévelo a mano hasta que encaje y apunta cuántos centímetros lo has movido hacia delante, hacia arriba y hacia un lado. Ese número va a `enganche.desplazamiento_cm` de `game/Fuentes/Personas/Pelo/manifiesto.json` y no hay que rehacer las mallas. Hoy es (0; 1,5; 7) cm desde el hueso `head`, una estimación [SIN VERIFICAR];
   - si el pelo **mira a otro sitio** que la cara (de lado o hacia atrás): entonces el giro del cuerpo de MetaHuman no es el que supongo;
   - el **alto de la cabeza** de Jorge y de Jelena, de la coronilla al mentón (la regla del editor vale). Las mallas están hechas para una cabeza de 23,2 cm, también [SIN VERIFICAR];
   - con `-Solo 14` (la niña de 2 años), si su cuerpo tiene el hueso `head`: los niños usan el mismo pelo escalado (`pelo_poner.head_scale`).
8. **Lo que puede fallar y lo que haríamos:** no he podido leer en la nube cómo se pone un *groom* o una malla de pelo en un MetaHuman Character de la 5.9. Por eso va como malla estática pegada al hueso de la cabeza: no se mueve con el viento ni roza los hombros, y una trenza o una coleta giran con la cabeza en bloque. Si en el editor ves que la pestaña de pelo del personaje acepta una malla o un *groom* propios, apúntalo con el nombre de la función: sería mejor y lo cambio.
9. **La sombra de barba en la piel (Xoán, 27-12, tras Iria §2.14).** El rasurado malo (MH_09) y la sombra desigual (MH_33) ya no van en tarjetas: `metahuman_gente.skin_beard` oscurece en la piel de MetaHuman el mentón, las mejillas y el labio (los «acentos» por zona del editor). Los nombres de esos campos no están en la página de Epic. Con `metahuman.ps1 -Solo 9` y `-Solo 33`, apunta:
   - la línea del registro: `sombra de barba en la piel (…)` si ha entrado, o `… tarjetas de reserva` si no (entonces lleva la capa corta y oscura de antes, que Iria admite como plan B); y las líneas `MHG: sin campo skin.accents…`;
   - si el editor tiene una pestaña para **sustituir la textura de la cara** (*texture override* o parecida). Las zonas más largas bajo la mandíbula y las dos o tres marcas de corte pequeñas sin sangre (`pelo_juego.NICKS`) solo se pueden pintar ahí, sobre las UV de la cara de MetaHuman, que la nube no tiene. Con el nombre de la función lo hago yo.
10. **El recogido bajo el manto nunca sale sin manto** (Iria §2.14; regla del manto P1799). La captura de MH_02, MH_15 y MH_31 va con su manto; si una escena la deja sin él, `pelo_poner.pieces_for(persona, cloak=False)` le pone el moño bajo.

**Resultado (28-12-2026, portátil): los adultos, sí; los niños, no.**
- **Abre y funciona en la Iris Xe:** minuto y medio por persona sin ensamblar (con la espera de 45 s; el guion usa 150). Sin complementos en `Lethes.uproject`: `metahuman.ps1` activa `MetaHumanCharacter` solo en su orden, así que no hizo falta la rama `claude/pc-metahuman`.
- **Las 24 personas de 14 años o más** se pueden hacer así. Probada `MH_01` (49 años, 164 cm): estatura, dientes, piel y maquillaje a cero, bien.
- **Los 12 niños, no:** `MH_14` (2 años, 80 cm) sale como una mujer adulta encogida. MetaHuman acepta la altura, pero solo tiene cuerpos y caras de adulto. El guion ya no hace a nadie menor de 14. Toca el plan B de `arte/demo-arte.md` §2.2 (**Xoán**).
- **Arreglado en el guion:** (a) variar cada coeficiente de la cara por su cuenta reventaba la malla, y a veces cerraba el editor, aunque la línea decía OK: la lista lleva también posiciones y recuentos del modelo. Ahora se mezclan caras enteras (tres cuartos del preajuste y uno de otro; los hijos, con las de sus padres); (b) el maquillaje no se quitaba: los nombres eran otros (`MetaHumanCharacterMakeup.h`).
- **Sin probar:** `-Ensamblar`, la mezcla de padres e hijos (hay nueve hijos de 14 años o más) y nuestra túnica sobre su cuerpo.

**Segunda vuelta (28-12-2026, portátil): sin nada de serie y con el pelo propio puesto.** Prueba técnica, no para enseñar como «la gente»: `docs/capturas/unreal/mh-prueba-tecnica-pelo.jpg`.
- **`cabanas.ps1 -Solo Peinados`** (no `-Solo Pelo`, que es el del maniquí): `CABANAS: OK 18 piezas de pelo, barba y cinta en /Game/Castro/Peinados`. Van en carpeta propia porque los dos guiones creaban un `M_Lethes_Pelo`.
- **El pelo y la ropa de serie se quitan de verdad.** Los huecos de la 5.9 son `Character`, `Eyebrows`, `Eyelashes`, `Hair`, `Beard`, `Mustache`, `Outfits` y `Peachfuzz`. Hay **dos** colecciones: `character.internal_collection` (la del archivo) y `sub.get_preview_collection(character)` (la que se ve). La primera versión vaciaba solo la del archivo: el registro decía «sin pelo ni ropa de serie» y la foto los enseñaba. Ahora se vacía la de la vista, se copia al archivo (`on_edit_preview_collection`) y se comprueban las dos. **Mira siempre la foto, además del registro.**
- **El material del pelo no compilaba** (la textura de transparencia pide `SAMPLERTYPE_LINEAR_GRAYSCALE`), y `cabanas.ps1` y `terreno.ps1` no lo veían porque buscaban el aviso con otras palabras. Arreglado en los tres.
- **Las tarjetas salían como láminas lisas:** en una foto sin ventana, Unreal no carga las texturas a tamaño completo. Apagarla con `r.TextureStreaming 0` no basta; las tres texturas del pelo van ahora marcadas para cargarse siempre enteras (`never_stream`), también en el juego (unos 15 MB, estimados).
- **Enganche medido en MH_01:** (0; −1,0; 2,8) cm desde el hueso `head`, ya en el manifiesto y en `HOOK_CM`. El giro es el bueno: mira hacia donde la cara. Nueva foto de perfil, `mh_<id>_perfil.png`, para medirlo.
- **Para Xoán:**
  - la **barba** necesita su propio desplazamiento: con el del pelo se hunde en el mentón, y con (0; 1,5; 1,5) sobresalía unos 2 cm. En una cara ancha no llega a las patillas: habría que ajustarla a cada cara;
  - la barba sale **a trozos blancos**: las canas se sortean por hebra (`RP.g`) y en la capa corta cada trozo es de una sola;
  - el borde de la frente queda en escalones, como tejas, y visto de perfil el mechón de delante vuela 1–2 cm;
  - falta la sombra del pelo corto en el cuero cabelludo: entre las tarjetas se ve la calva.
- **Todos tienen la misma cara (Xoán e Iria, lo primero que hay que decidir).** `MH_01`, `MH_09` y `MH_33` salen idénticos: `preajustes` de `reparto.json` lleva una sola cara de partida por sexo, Jelena y Jorge, y mezclar una cara consigo misma no cambia nada. La 5.9 trae 29: lámina en `docs/capturas/unreal/mh-preajustes.jpg` (miniaturas de Epic). Propuesta del portátil para empezar, sin aplicar: Bruce, Lorenzo, Orlando, Victor y Walter con Jorge; Celeste y Vivian con Jelena. Se cambia en `tools/render/reparto_personas.py` y el guion ya mezcla las que haya.
- **Sombra de barba en la piel (punto 9):** los campos existen (`skin.accents.chin`, `cheeks` y `lips`, con `lightness`) y el registro la da por puesta en `MH_09` y `MH_33`, pero en la foto casi no se nota: hay que subirla o pintarla en la textura.
- **Canas (Xoán; las franjas, quitadas el 28-12 a mediodía, §0):** en `MH_02` salen en franjas blancas y negras, demasiadas y demasiado blancas, como una cebra. Se probó a no contar en el casquete el número de tarjeta, que cambia de vértice a vértice (`Card` en `HAIR_CODE`), y no basta. Queda por mirar el corte seco de `step(Strand, Canas)` sobre `RP.g`, que se filtra entre hebras vecinas: quizá un paso suave y un blanco más apagado. `cabanas.ps1 -Solo PeinadosMaterial` rehace solo los materiales, en un minuto.
- **`-Solo 2,9,33`** solo hacía la primera, porque Unreal corta la orden en cada coma. Arreglado.
- **Para ir más deprisa:** `$env:LETHES_MH_ESPERA = "35"` deja cada persona en menos de un minuto (por defecto, 150 s).
- **Para la textura de la cara** (punto 9): existe. Es `skin_settings.texture_material_overrides`, con `enable_texture_overrides` y `texture_overrides`; ahí pueden ir los cortes del afeitado y las zonas largas bajo la mandíbula.

### 10.7 La sesión del portátil: montar lo bajado en la escena con una sola orden (Xoán, 27-12; rama `claude/xoan-fab-montar`)

Lo que hace: pasa el valle de sustitutos a materiales y plantas de Fab. Qué ficha va en cada sitio lo dice `game/Fuentes/Fab/montaje.json` (las 7 capas del suelo y el monte quemado, cada especie del horneado, los huecos `MI_<slot>` de las cabañas y las peñas de granito). El guion es `tools/unreal/fab_montar.py`. Lo que no esté bajado se queda como estaba y sale en la línea `FAB: OK … (faltan: …)`.

1. **Antes de nada:** las fichas bajadas según §10.3 (por lo menos la tanda 1–17, el aliso 19 y el avellano 20), `cabanas.ps1` entero hecho alguna vez (si no, los `MI_<slot>` de las cabañas no existen) y la captura «antes» (paso 4).
2. **Las Megaplants, si en §10.4 salió A o B:** exporta del grafo de PVE la **malla estática** de cada una a `/Game/Vegetacion/Fab/<especie>/` (`roble`, `brecina`, `helecho`, `sauco`, `fresno`, `sauce`, `abedul`, `serbal`; carpeta ignorada). El guion no toca nunca la Megaplant original: en el portátil, una malla solo Nanite y sin LOD se rechaza («solo Nanite» en la línea), y su especie sigue con la malla propia.
3. **La orden** (unos 5–15 minutos):
   ```
   powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1 -Solo Fab
   ```
   Hace dos cosas seguidas:
   - En el editor (`cabanas_importar.py` → `fab_montar.make`):
     - a las mallas de Megascans les quita Nanite y, si traen menos de 3 LOD, les pone 4, con el LOD0 por debajo de 20 000 triángulos en rocas y matas (§10.5);
     - crea los materiales con textura de los huecos de las cabañas (`/Game/Castro/Fab/M_Fab_<slot>`): barro (38), corteza (45), piedra (36 o 7), tierra (3) y la cubierta de brezo propia. Los `MI_<slot>` pasan a colgar de ellos, así que cambian todas las cabañas;
     - crea el monte quemado (`MI_Fab_MonteQuemado`) y el suelo con paja (`MI_Fab_SueloPaja`), que quedan listos sin usarse todavía.
   - Después lanza `terreno.ps1`:
     - el suelo toma la textura de cada capa con su escala de `montaje.json`, girada y deformada para que no se repita;
     - las plantas y las rocas toman las mallas encontradas, hasta 4 variantes por especie.
   - Si vuelves a lanzar `cabanas.ps1` entero, el montaje de Fab se repite solo al final.
4. **Las capturas, antes y después, del mismo plano que `docs/capturas/unreal/valle-portatil.jpg`** (la cámara de arranque):
   - `primera.ps1 -Portatil -SoloJugar` antes de la orden: copia `game\Saved\Capturas\primera_juego.png` como `fab_antes.png`;
   - otra vez después: `fab_despues.png`;
   - y una tercera a ras de suelo, con el mismo plano que `robledal-portatil.jpg`.
   - Súbelas reducidas a `docs/capturas/unreal/fab-antes-despues-portatil.jpg` (las dos juntas, con su pie) y `fab-robledal-portatil.jpg`.
5. **Qué mirar y apuntar aquí:**
   - **las tres líneas,** tal cual: `FAB: OK …`, `CABANAS: OK …` y `TERRENO: OK …`. En la de terreno, «Fab: capas …; especies …; rocas …» dice lo que entró, y «sin Nanite: … sin LOD (…)», lo que falta reducir;
   - **«faltan»:** cada ficha bajada que salga como «sin bajar» es que el guion no encuentra su carpeta. Apunta en `fichas.json` → `"anadida": {"carpeta": "Content/…"}` dónde cayó y repite la orden. Los tres «Granite Rock» (12, 13 y 14) tienen el mismo título: se reparten por orden, y para fijarlos se apunta su carpeta;
   - **«sin texturas reconocibles»:** apunta los nombres de las texturas de esa carpeta (el guion busca los finales `_D`/`_B`/`_BaseColor`, `_N` y `_ORM`/`_ORDp`/`_ARD`/`_R`);
   - **el material del suelo:** si `TERRENO: ERROR` habla de muestreadores (*samplers*) o de un tipo de muestreador, copia el error. Si el juego baja de unos 20 fotogramas por segundo, repite con `$env:LETHES_FAB_NORMALES = "0"`, que quita las normales del suelo, y apunta los dos CSV;
   - **lo que pide ojo según Iria:** gravilla de jabre (3), sin surcos de vertedera (8), la hoja de roble (9), el granito gris claro y sin barrenos (regla G: 7, 12–17, 36). El color se corrige con el `tinte` de su fila en `montaje.json`, no cambiando de ficha;
   - **el tiempo de la orden y los MB** que ocupa `game\Content\Fab`.
6. **Sin terminar a propósito (no son fallos):**
   - la hierba suelta (25, 26, 33, 34 y 53) solo se busca, porque el horneado no tiene matas de hierba;
   - el monte quemado y el suelo con paja no se ven hasta que el juego los pinte (Antía);
   - el roble del portátil es el propio mientras no haya exportación del PVE.

**Resultado (28-12-2026, portátil): ✅ montado.** «Después»: `docs/capturas/unreal/valle-fab-despues-portatil.jpg`; «antes»: `valle-fab-portatil.jpg`.

- Las líneas, tal cual: `FAB: OK capas 7 de 7, especies con ficha 0 de 12, grupos de rocas 3 de 3, huecos de cabana con ficha o propio 3 de 8, monte quemado si, suelo con paja no, …; campos con terrones (11 materiales de cultivo); hierba suelta bajada: ninguna (faltan: roble (18 solo Nanite); roble_tocon (42); avellano y aliso (20 y 19 con hoja todo el anio: la propia); fresno (31), sauce (32), brecina (21), helecho (23, 22), zarza (24), sauco (30, 29), abedul (51), serbal (52), hueco barro (38), hueco corteza (45) e interior suelo (37), sin bajar)`. `TERRENO: OK … rocas 2404 (sustitutos: ninguno) … sin Nanite: 0 con Nanite, 0 sin LOD`.
- La orden tarda 2 minutos; la primera vez con los árboles, 4, casi todo en los avellanos.
- **Coste:** con la cámara de arranque, 23,1 ms de media por fotograma y 24,7 de p95 (antes, 22,1 y 23,5). No hace falta quitar las normales (`LETHES_FAB_NORMALES=0`).
- **Lo que se cambió del guion de Xoán, y por qué:**
  - **El suelo sigue la estación.** Con el color de la foto, el pasto, la hojarasca y el brezal eran iguales todo el año y se perdían los tonos que revisó Iria. Ahora esas tres capas toman el tono del día (`colores_juego.json`) y la foto pone solo el detalle (su color entre su color medio). El rosa de *Forest Path* (10) desaparece por lo mismo.
  - **La foto salía en remolinos:** la deformación contra la repetición usaba un ruido demasiado fino; ahora, el ancho y con menos fuerza.
  - **De lejos, la foto repetida dibujaba rayas en los campos,** como surcos de vertedera (vetados, ficha 8): el detalle se apaga entre 15 y 60 m.
  - **Los campos de las casas** también llevan los terrones de la ficha 8 (`soil_detail` y `refresh_crops`, `cabanas_importar.py`), con su color de siempre.
  - **Las rocas salían casi negras** con el material que crea la ventana de Fab: llevan uno nuestro con las mismas fotos (`M_Fab_Roca_<ficha>`), con el color medio llevado al gris del granito del cerro (`GRANITE` de `fab_montar.py`, regla G). Lámina: `docs/capturas/unreal/rocas-fab-portatil.jpg`. Y se usan todas las fichas de cada grupo, no solo la primera.
  - `cabanas.ps1` daba por bueno un error de Python si el mensaje citaba la línea «CABANAS: OK»; ya no.
- **El aliso (19) y el avellano (20), aparte por ahora** (`"sin_estaciones"` en `montaje.json`): llevan hoja todo el año, y el 20 de marzo salían verdes en un bosque pelado. Se ven en `docs/capturas/unreal/valle-fab-arboles-portatil.jpg`; se ponen con `$env:LETHES_FAB_ARBOLES = "1"` y `terreno.ps1`. Sin Nanite tienen de 0,1 a 1,1 millones de triángulos de cerca: se usan desde el LOD 4 (`lod_desde`).
  - **Para Xoán y Antía:** el aliso trae textura de invierno (`TwoSided_Winter`, las ramas peladas en el mismo recorte): con un material nuestro que mezcle las dos según `MPC_Estacion` seguiría el año. El cartel lejano solo es de verano.
- **Para Iria:** mirar en el «después» el pisado de la croa (3), el terrón (8), la hoja de roble (9) y el granito (7, 12–17).
- **El 7 de agosto** (`docs/capturas/unreal/verano-fab-portatil.jpg`; `-Recorrido dias:140+croa:14+croa:200`): el pasto se agosta, el brezal se pone morado y las cabañas acabadas llevan la cubierta de brezo de Xoán. En la cubierta, un lado enseña las varas a lo largo y el otro parece rayado de través: **Xoán**, mirar cómo gira la textura alrededor del cono.
- ~~**Sigue feo:** los robles pelados, de lejos, son bolas pardas opacas; y las lindes de piedra, losas repetidas.~~ Arreglado el 28-12 a mediodía, con el rayado de la cubierta (§0).
