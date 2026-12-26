# QA · el duelo completo, la historia de un robo y colocar tras la QA 6

_Uxía (QA), 26-12-2026. `galsim_texto` de `main` + `claude/vigilant-euler-9wrezh` (0d74f15), compilado en `build/uxia`. Sin `--pruebas` salvo donde se dice. Partidas: semilla 42 (El común y Una vida con Albura), semilla 9 (leña del día 1), `docs/qa/qa6-robos-largo.txt` (100 × «seguir», unos 16 años) en las semillas 5, 7, 9, 12, 23, 30, 41, 42, 50 y 77, y los casos `se_ve/sitios_tarjeta`, `sitios_rehacer` y `sitios_por_el_sitio`._

**Resumen.** El duelo se entiende y no aburre: la frase del alba de Una vida y «Estamos de duelo» en el encargo son de lo mejor del texto. Pero en Una vida la madre nunca ve a la gente ante su puerta si nada corta la velada, y el día de la muerte su casa le habla de obras. La historia del robo cumple RH1–RH4 y R4 en diez semillas. El corte de 8 líneas ha saltado una vez y se lee bien. El fallo serio: las reclamaciones nacidas de una ida se cuelgan de otro robo, a veces de uno de hace un año. Colocar se entiende. Lo que confunde es que el mismo sitio se llama distinto en la misma tarjeta, y que «cada casa irá al sitio que prefiere» no es verdad.

## Fallos

| # | Grav. | Qué pasa | Cómo verlo | Lo que esperaba | A quién |
|---|---|---|---|---|---|
| D1 | media | **En Una vida, la madre no ve a la gente ante su puerta.** `wake_scene_line` solo sale en la vista de la velada, y con «seguir» la velada del primer día de duelo no se enseña si nada la corta. El 13-VI-300 se pasa de «Tarde: moler en casa, sin novedad.» a la noche, que tampoco lo cuenta. El momento central del duelo (P1546) no se ve desde la casa en duelo | `--seed 42 --modo vida --guion sim/tests/guiones/se_ve/duelo_vida.txt` (13-VI-300) | Que la velada del primer día corte (como una charla), o que la noche diga «Ante vuestra puerta estuvieron …» | Antía |
| D2 | media | **El día de la muerte, la casa habla de obras.** El 12-VI-300, al alba: «Tu pequeña tuvo fiebre por la noche y ya no despertó.». Esa velada, Vecius corta el tiempo para decir: «los de Camalus ya duermen en su casa nueva», con «Mañana iré a echarles una mano (dejarás el cuidado de los pequeños)». `mourning_quiet` empieza en D+1, y el día de la muerte queda fuera. Esa misma mañana además «Haces: cuidar y, a la vez, hilar y tejer» y «Estás en casa, sin nadie de los tuyos» (Adronus, de 3 años, sí estaba los días antes) | el mismo guion, 12-VI-300 | Que `mourning_quiet` (y P1588, nada «a la vez») valga desde el día de la muerte para su casa | Antía; regla, Roi |
| D3 | media (conocido, P1627) | **«dias N» y «hasta-que-acabe» pasan por la muerte de su hija sin parar.** Con `llevar Albura` y `dias 90`, el resumen da «12 de junio: Cuidar + Hilar…» y «13 de junio: Duelo (fuera del castro)…» sin una palabra de la muerte. La frase del alba no sale nunca. Roi ya lo decidió (solo su casa o pariente cercano); hoy no está | `--seed 42 --modo vida`, `llevar Albura`, `dias 90` | Que pare al alba del 12-VI | Antía |
| R6 | **media** | **Reclamaciones colgadas del robo equivocado.** Semilla 7: «Los de más allá del monte reclaman a la casa de Clutosus por la vida de uno de los suyos» (18-IX-292) nace de la ida del robo del 1-VIII-292. Sale bajo otra cabecera, «Lo de la vaca de la casa de Clutosus, robada el 7 de diciembre:» (¡de 293!), en el mismo parte que la historia del 1 de agosto. Igual con «reclaman a la casa de Aucalus [54] por los golpes de cuando fueron a por la vaca» (19-XII-292, del robo del 9-XI-292) y su pago del 13-I-291, y la pelea del 8-XI-292. Parece que los hijos de una ida se atan al conflicto abierto con ese vecino y no a su caso | `--seed 7 --guion docs/qa/qa6-robos-largo.txt`, partes del 18-IX-292 (el «seguir» n.º 53) y 20-XII-292 | Cada reclamación «por la vida» o «por los golpes» bajo la cabecera del robo de la ida que la causó (P1620) | Antía |
| R7 | baja | **La cabecera no dice el año** cuando el robo es de un año anterior: «robada el 7 de diciembre» en un parte de septiembre del año siguiente. He contado 45 de 258 cabeceras así en diez semillas (y es una cota baja). Con R6 se lee como si fuera un robo nuevo | cualquiera de las diez semillas | «robada el 7 de diciembre de 293 a. C.» si no es de este año | Antía (frase de Iria) |
| G1 | baja | **Dos casas con el mismo nombre, sin número, al cerrar la estación:** «Casa de Caturo: pasó hambre: −2 de prestigio.» dos veces en el mismo cierre, y «7 casas bien (…, Aucalus, Clutosus, Aucalus y Triteus…)». La tabla de casas sí pone Caturo [18] y Caturo [49] | semilla 77, parte del 20-XII-299; semilla 7, cierre del 21-XII-292 | `name_of` también en el cierre | Antía |
| C10 | media | **El mismo sitio, con dos nombres en la misma tarjeta.** «El sitio 23, el llano, lo quieren dos casas» y, debajo, Cilenus «el de junto al agua (23)», Colupata «el llano (23)». En el año 1, «El sitio 11, el llano» y «El sitio 5, el llano»: dos «llanos» distintos, y Alluquius ve el 11 como «el de junto al agua» | `sitios_tarjeta` (semilla 42); `sitios_rehacer` (`--seed 23 --sin-vecinos`, 1-IX-290) | Un nombre por sitio en toda la tarjeta (el de la cabecera), y la razón de cada casa aparte | Antía (palabras de Iria) |
| C11 | baja | **«Si no eliges, mañana cada casa irá al sitio que prefiere.»** debajo de «El sitio 11 lo quieren seis casas: solo una puede tenerlo». Las seis no pueden ir; al día siguiente van a otros (Vecius al 6, Boutius al 1 malo) | `sitios_tarjeta`, día 0 → 1 | «… irá al mejor que le quede libre» | Antía (frase de Iria) |
| C12 | media | **`despensa lena` enseña la comida.** Debajo de la leñera y el montón: «Los últimos 7 días: entró 571 kg (leche 0, carne 215, … bellota 351…)» y «Al día: +63 kg · la comida llega a la siega». En la pantalla de la leña, kilos de comida | `--seed 23 --sin-vecinos --guion sim/tests/guiones/se_ve/sitios_por_el_sitio.txt` (final) | Esas dos líneas solo en la pantalla de la comida, o las de la leña (cargas entradas y quemadas) | Antía |
| D4 | baja | **La víspera:** «Mañana, al alba, la casa sale con tu pequeña.» tiene el mismo problema que Iria vio en «Los tuyos salen con X» (parece que sale viva). La otra ya está cambiada a «sacan a»; esta no | `duelo_vida`, noche del 12-VI-300 | «Mañana, al alba, los tuyos sacan a tu pequeña del castro.» o parecida | Iria → Antía |
| C13 | baja | **Dos líneas gemelas de la leña:** «la casa de Clutosus gasta más leña: está en el borde…» y la misma con Viriatus, en Novedades y en `despensa lena` | `sitios_por_el_sitio`, 1-XI-300 | Juntarlas desde dos («las casas de Clutosus y Viriatus gastan más leña: están en el borde…») | Antía |

## Lo que he medido para Antía (la historia del robo, P1620–P1624)

En las 10 semillas de `qa6-robos-largo.txt` (unos 16 años cada una): 445 entradas de historia, 259 con cabecera «Lo de …».

| Medida | Resultado |
|---|---|
| **R4** («vuelve a dormir tranquilo» el día de un paso de robo, ida o pelea) | **0 de 152** «tranquilo». No sale nunca el mismo día que un paso de su historia. Sigue sin caso propio, porque no he encontrado ninguno que lo provoque |
| **El corte de 8 líneas** | **Ha saltado 1 vez** (semilla 12, parte del 13-V-293): «Lo de los golpes con los del otro lado del río, por las dos vacas de la casa de Vereus [55]:» con 5 líneas, debajo de su robo (4). Se lee bien. Entradas de 8 líneas sin cortar: 1 (semilla 41, 20-VI-288); de 7: 4. Máximo visto, 8 |
| RH1 (la entrada empieza por una herida, una cura o «por los golpes») | 0 sin cabecera; con cabecera, la primera línea de debajo puede ser «reclaman … por los golpes» o «Nicer murió de la herida» (semilla 41), y se entiende |
| RH2 (herida encima de su causa) | 0 |
| RH3 (curas dentro de la historia) | 0; ningún texto repetido dentro de una historia |
| El rumor una vez | 2 coletillas, las dos bien: «(y otros dos dijeron lo mismo; el último, el 3 de mayo)» y «(y otro dijo lo mismo el 18 de marzo)» |
| RH4 (`parte`) | `parte` dos veces seguidas da los mismos bytes y no cuenta como día (semilla 41) |

El analizador es un guion de Python que lee las Novedades: no está en el repositorio. Si hace falta, lo paso a `tools/`.

## El duelo (ADR 0026, segunda entrega)

**Lo bueno.**
- El alba de Una vida: «Tu pequeña tuvo fiebre por la noche y ya no despertó.» Sobria y sin números. Después, «Hoy los tuyos salen del castro con la primera luz, por tu pequeña.» y «Estás fuera, con Vecius (Duelo), Camala (Duelo).». La muerte no se repite de noche.
- `casa`: «En tu casa guardáis duelo por tu pequeña hasta el 15 de junio.» Se entiende al instante.
- En El común, «la casa de Vecius guarda duelo por la criatura de Albura (tres días)», «· de duelo» en `gente` y la agenda con «Reunirse (ante la casa de Vecius)» en siete casas. El encargo a Albura avisa antes: «Ya sabes lo que dirá: «Estamos de duelo». Se lo pides igual.» Es lo mejor del bloque.
- Al acabar el duelo, «Burnus te pregunta por los tuyos.» y «Alluquius te pregunta por los tuyos.» Pequeño y humano.
- La leña del día 1: «Nadie corta leña para el castro: marca dónde se corta («zona leña monte»).» sale en `zonas` y en `ayuda zonas`, y se quita en cuanto marcas la zona.

**Lo que chirría (sin ser fallo).**
- **La tarde del rito, la madre muele** («Tarde: moler en casa, sin novedad.»), como manda P1587. En El común no se nota; en Una vida, «sin novedad» ese día suena frío. Bastaría con que la tarde del rito no dijera «sin novedad».
- **Las visitas tras un nacimiento no las he visto ni una vez.** En la semilla 42, la velada siguiente al nacimiento de Reburra (17-IV-300) nadie va «(en casa de Vecius)». En el año 1 casi ninguna casa tiene parientes en otra, así que es lógico. Pero el jugador no las verá hasta pasados años. No es fallo; lo digo para que no se cuente con ellas en la primera demo.
- La leña del día 1 solo sale si abres `zonas`: el parte del día 0 no la dice (la leñera, «para unos 10 días», sí sale).
- ¿Aburre o se repite? No: tres días, una línea en el parte y la agenda. Lo que se repite es «muere …, de unas fiebres» en las criaturas, que es la demografía.

## La historia de un robo en Novedades

**Lo bueno.** La cabecera arregla lo peor de la QA 6. «Lo de las dos vacas de la casa de Medama, robadas el 4 de abril:» y debajo la ida, las heridas y «Los del norte reclaman … por los golpes» se leen como un relato. Las curas en la línea de salud («ya están bien de sus heridas: Aucalus [88] y Clutosus») quitan ruido. Con R6 arreglado, este bloque queda listo.

**Ideas.** «Llega la noticia de que uno de los de más allá del monte murió de la herida.» va entre dos heridas nuestras (semilla 7, 18-IX-292). Mejor al final de las heridas, justo antes de la reclamación «por la vida», que es su efecto.

## Colocar tras la QA 6

**Lo bueno.** «CABAÑAS QUE HAY QUE REHACER», en una tarjeta y con un corte. «Donde estaba la vieja: el suelo ya está hecho.» y «Aquí ya hay una casa.» para la otra casa. «desmontan la cabaña de Cilenus (obra 1): la nueva se levanta en el mismo sitio.» C6 y C7 de la QA 6, resueltos. «Por el sitio» ahora se ve: «Su cabaña: sitio 3, malo · en cuesta; en el borde, de cara a la lluvia.» en `sitios` y en la ficha, «allanar el sitio (en cuesta)» en `obras`, y el 1-XI, «la casa de Clutosus gasta más leña: está en el borde». La lista dice «de mejor a peor para esta casa».

**Lo que falla:** C10, C11, C12 y C13 de arriba.

## Tres impresiones de jugadora

1. El duelo da peso a una muerte sin hacerla pesada. Lo que rompe el tono no es lo que se dice, sino lo que se cuela: la charla de obras el día de la muerte y la puerta que no se ve.
2. La historia del robo ya se lee como un caso. Pero cuando una reclamación cae bajo otro robo, el jugador deja de fiarse del bloque entero.
3. Colocar se entiende en la ficha y en «por el sitio». En la tarjeta, que el mismo sitio tenga dos nombres hace que tenga que abrir `sitios` para saber de qué se habla.

## Revisión de Iria de los arreglos (26-12-2026)

Revisado sobre `claude/vigilant-euler-9wrezh` (con `claude/qa-duelo-arreglos` dentro). Compilado `galsim_texto` y pasados los 99 casos `texto_se_ve`. Sin cambios de texto: las cuatro frases son **aptas** y ninguna lleva anacronismo.

1. **D1, la noche de la puerta** («Ante vuestra puerta estuvieron Reburrus [7], Alluquius [18] y cinco más: vinieron por tu pequeña.»): **apta**. Es el pasado de la frase que ya di por buena para la velada (`demo-unreal.md` §5, «han venido por Reburra»), con la misma forma en singular («estuvo… vino por»). El pasado simple va bien en la noche, que cuenta el día ya cerrado.
2. **C13, la leña de varias casas** («Las casas de X y Y gastan más leña: están en el borde, de cara a la lluvia.», «están a la sombra del parapeto», «dan al viento»): **apta**; concuerda en plural y sigue las razones de §5.8.2. **Esto decido sobre «e»:** el castellano pide «e» solo cuando la palabra que sigue empieza por el sonido /i/ seguido de consonante (I-, Hi-: «Ibérico», «Hispano»). Se queda «y» delante de i- o hi- seguidas de vocal, porque ahí suenan como diptongo o consonante («y Iuventus», «y Iulia», «y hierro»). Hoy ningún nombre de `data/nombres.json` empieza por I ni por Hi, así que no hace falta tocar el código. Si un día entra uno, la regla se aplica en todas las listas que juntan nombres (leña, puerta, tarjeta), no solo en esta.
3. **C10, los nombres de los sitios en la tarjeta** («el sitio N» cuando no queda palabra libre, «en el sitio N» al elegir, «el del abrigo», «el de junto a la piedra»): **apta**. Se dice «sitio» y no «solar» (P1489; el caso `sitios_tarjeta` lo vigila con `~ [Ss]olar`), y los nombres siguen la tabla de §5.8.2 (llano, abrigo, agua, piedra), en la misma forma que «el de junto al agua». «El sitio 11, el llano, lo quieren seis casas» se lee bien. Que el número haga de nombre cuando no queda palabra es mejor que repetir una palabra para dos sitios.
4. **R7, el año en la cabecera** («robada el 9 de noviembre de 292 a. C.:»): **apta**. Usa la misma forma de fecha que el resto de las Novedades («3 de marzo de 299 a. C.»). Es voz del narrador, no de un personaje, así que el cómputo «a. C.» no es un anacronismo.

**De paso, P1628** («Ha venido alguien de Alto do Castro: ha muerto tu padre, Andergus.», caso `vida_pariente_fuera`): está con mi frase y el caso pasa.
