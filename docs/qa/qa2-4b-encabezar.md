# QA 2 de la 4b en el texto: encabezar en Una vida (P1100), la noche del robo y las frases de Iria (ADR 0063 §20.13–§20.16)

**Quién:** Uxía (papel de calidad, 0052 §9) · **Fecha:** 20-12-2026 · **Versión:** `main` en ada27a0 (segunda y tercera tanda de Antía) · Solo en la nube, compilado en `build/uxia` (debug, `galsim_texto` y `galsim`).

## Qué he jugado

1. **La demo** `galsim_texto --modo vida --seed 9 --guion sim/tests/guiones/robo_vida.txt` (Veroblius), y desde la noche del robo, a mano: `perseguir ya|juntar N|dejar`, `encuentro pelear|hablar|asustar|dejar`, los límites (`juntar` sin número, 0, 1, 2, 8, 9, `abc`, palabra mala), dos y tres órdenes seguidas, `ayuda`, `mis-ordenes` y las órdenes de organizador (`postura`, `plan`, `papel`).
2. **La misma noche pasada con `dias 1` y `dias 3`** (P1186), y `dias 3` después de haber visto la parada de noche; decidir al alba (`dejar`, `juntar 5` + `pelear`).
3. **Partidas libres en Una vida:** semillas 1–12, las 119 personas de 25 a 45 años al empezar (60 hombres), **unos 3 años cada una** (1 100 días de `seguir` ×3 + `dormir`, con `perseguir ya` y `encuentro hablar` cada noche para ver qué contestan). `ver-todos` no dice quién caza, así que he jugado a todos los hombres de esa edad.
4. **El común** con `robo.txt` (semilla 42) y la semilla 9 con `juntar 5` + `pelear`; `papel` a niños y niñas de 0 a 13 años y `postura` tras un robo. `ctest -R texto_robo`: las 4 pruebas pasan (la huella de `robo.txt` no ha cambiado).
5. **Guardar y cargar** en la noche de la parada y al alba, con y sin órdenes dadas, en Una vida y en El común.

## Lo que más importa

- **E1 (crítico):** en Una vida, si guardas después de decir `perseguir` o `encuentro`, la partida no se puede cargar («el archivo está dañado»). La prueba guarda en la noche del robo, pero antes de dar ninguna orden.
- **E2 (crítico, fuera de la 4b):** si tu persona muere y juegas con `seguir` o `dormir`, el juego se queda atascado para siempre en «Hoy no tienes nada que hacer». Me ha pasado en 8 de las 119 vidas.
- **P1100 funciona:** quien encabeza decide, y lo último que dice es lo que cuenta. Pero quedan restos de «esta noche» al alba (E3), un corte de más (E4) y, en Una vida, la noche de la persecución sale desordenada y con una frase vacía (E5).

## Hallazgos

| N.º | Gravedad | Qué | A quién |
|---|---|---|---|
| E1 | **Crítico** | Guardar en Una vida después de `perseguir`/`encuentro`: la partida no carga | @Antía |
| E2 | **Crítico** (M1, fuera de la 4b) | Si tu persona muere, `seguir` y `dormir` se atascan para siempre en «Hoy no tienes nada que hacer» | @Antía |
| E3 | Medio | Al alba sigue saliendo «esta noche»: en el título de la parada y en el corte | @Antía, @Iria |
| E4 | Medio | `dias` después de ver la parada de noche corta otra vez al alba, y sin parada | @Antía |
| E5 | Medio | Una vida, la noche de la persecución: «fueron a por .», y la reclamación sale después de haberla dejado | @Antía |
| E6 | Medio | Si nadie oyó el robo, `perseguir` de noche lo descubre: «Eso lo decide Caturo, que encabeza.» | @Antía |
| E7 | Medio | «Sales tras ellos esta noche», pero al alba estás «descansado», y el cansancio se cobra la noche siguiente | @Antía, @Roi |
| E8 | Bajo | `ayuda` y la línea de órdenes no dicen nada de `perseguir` ni de `encuentro` | @Antía |
| E9 | Bajo | Quien sale sin encabezar no se entera esa noche de que sale | @Antía, @Iria |
| E10 | Bajo | Si decides al alba (`dejar`, `juntar`), la mañana que ya has visto no cambia | @Antía |
| E11 | Bajo | «Ya has dicho «…».» no sale nunca en una partida normal | @Antía |
| E12 | Bajo | `perseguir juntar` sin número y `perseguir ya Vecius` se aceptan sin decir qué entienden | @Antía |
| E13 | Bajo · idea | `juntar` con tantos como «ya» lleva a los mismos y más tarde; la demo hace justo eso | @Roi |
| E14 | Bajo | Para una niña de 6 a 15 años sale «a una mujer solo si lo pide» | @Antía, @Iria |
| E15 | Bajo | En El común, `encuentro hablar` y `asustar` no llevan la redacción nueva de Iria | @Iria, @Antía |
| E16 | Bajo · diseño | Con «Atentos» puesta sola, `postura atentos` hace que pase a costar confianza sin avisar | @Roi |
| E17 | Bajo | Retales: «Serían unos dos.», «Tarde: perseguir fuera, sin novedad.», «juntar gente» fuera y la reclamación dicha dos veces | @Antía, @Iria |

### E1 · Crítico · Guardar después de decidir la persecución deja una partida que no carga

```
printf 'llevar Veroblius\nseguir\nperseguir juntar 3\nguardar noche.partida\nfin\n' > g.txt
galsim_texto --modo vida --seed 9 --guion g.txt
printf 'fin\n' > f.txt; galsim_texto --cargar noche.partida --guion f.txt
```

- **Qué sale:** «No puedo cargar la partida: noche.partida: el archivo está dañado.».
- **Cuándo pasa:** con `perseguir` solo, con `encuentro` solo y con los dos. Pasa igual al alba, tras `dias 1` + `perseguir juntar 4`.
- **Cuándo no pasa:** sin órdenes de la persecución carga bien y vuelve a enseñar la parada, y también con `hacer velar`. En El común carga bien, con la misma huella (54f157db545b04aa), porque allí las órdenes van directas a la cola.
- **Qué debería salir:** la partida cargada, con la parada y «Ya has dicho «juntar tres».».
- **Causa probable:** `TextGame::load` (`text_game.cpp`, en torno a la línea 591) solo acepta en `decisions_` órdenes que cumplen `order_kind::is_person`. La 802 y la 803 no lo cumplen.
- **Por qué no lo vio la prueba:** `texto_robo_vida` y `test_text_lead.cpp` guardan en «# Mitad», antes de `perseguir ya`. Habría que guardar también después de una orden.

### E2 · Crítico (Una vida, M1; no es de la 4b) · La muerte de tu persona atasca el juego

```
printf 'llevar 5\ndias 412\nseguir\ndormir\nseguir\nfin\n' > g.txt
galsim_texto --modo vida --seed 12 --guion g.txt
```

- **Qué sale:** «— Mañana · 7 de mayo de 299 a. C. · Albura (37 años) … — / Hoy no tienes nada que hacer.», y lo mismo en cada `seguir`, `dormir`, `hasta-que-acabe`… El tiempo no avanza nunca.
- **Cómo se sale:** solo con `dias 1`, que por fin dice «Ha muerto Albura [5]. Tu vida sigue en otra persona del castro (P439).».
- **Dónde pasa:** Albura muere en la copia del día que se vive por delante. La comprobación de la muerte (`close_day`) solo llega al cerrar un día, y `run()` sale antes porque no hay plan (`person_mode.cpp`, «Hoy no tienes nada que hacer», líneas 495 y 1722).
- **Cuánto pasa:** en mis partidas largas, en 8 de 119 vidas (semillas 1, 4, 6, 9, 10 y 12). Cualquiera que juegue varios años a «seguir» se lo encontrará.
- **Qué debería salir:** al alba, la muerte y las tarjetas para elegir, como con `dias`.

### E3 · Medio · «Esta noche» al alba (P1186 a medias)

```
printf 'llevar Veroblius\ndias 1\n' > g.txt; galsim_texto --modo vida --seed 9 --guion g.txt
```

- **Qué sale:**
  - «(Se corta el tiempo: **esta noche** se han llevado ganado y encabezas tú.)»;
  - debajo, la mañana del 22-III y «**ROBO DE ESTA NOCHE** · Tu casa · la vaca · … (se oyó de noche) · Encabezas tú.».
- **Lo que está bien:** las líneas de P1186 («Si no dices nada: sales tras ellos de noche, en cuanto se oyó, con …» y «Sales tras ellos de noche, en cuanto se oyó.»).
- **Qué falla:** el título y el corte siguen diciendo «esta noche» con el sol ya fuera. Pasa lo mismo en la parada al alba de un robo que nadie oyó (semilla 11, `llevar 7`, 22-X-299).
- **Qué debería salir:** al alba, «ROBO DE ANOCHE · …» y «(Se corta el tiempo: anoche se llevaron ganado y encabezas tú.)», o lo que fije @Iria.
- **Ojo:** «Esta noche los de abajo se han llevado la vaca…» en la línea del alba de quien no encabeza es castellano normal de España dicho por la mañana. Lo dejaría, pero que lo decida Iria.

### E4 · Medio · Un corte de más tras ver la parada de noche

```
printf 'llevar Veroblius\nseguir\nperseguir dejar\ndias 3\n' > g.txt; galsim_texto --modo vida --seed 9 --guion g.txt
```

- **Qué sale:** ya has visto la parada y has decidido `dejar`. `dias 3` se para tras un día con «(Se corta el tiempo: esta noche se han llevado ganado y encabezas tú.)» y enseña una mañana normal, sin parada y sin nada del robo.
- **Si no decides nada:** pasa lo mismo, con la línea «sales tras ellos…».
- **Qué debería salir:** si la parada ya se vio de noche (`lead_night_seen_`), `dias` no debe volver a cortar.

### E5 · Medio · Una vida: la noche de la persecución, desordenada y con un hueco

```
printf 'llevar Veroblius\ndias 1\nperseguir juntar 5\nencuentro pelear\nseguir\nseguir\n' > g.txt
galsim_texto --modo vida --seed 9 --guion g.txt
```

- **Qué sale por la noche:**
  > Juntaste gente y salisteis a media mañana. Los alcanzasteis y hubo golpes; los de abajo huyeron y dejaron la vaca. …
  > Los de abajo reclaman a tu casa por los golpes de cuando fueron a por **.**
  > Con la vaca de vuelta, tu casa deja la reclamación.
  > **Tu casa reclama a los de abajo la vaca que se llevaron.**
- **Qué falla:** hay un hueco (en mis partidas largas, 7 de las 48 líneas de «reclaman … por los golpes» salen así, siempre en el parte de la noche de la persecución; las que llegan después, como noticia, dicen «la vaca»). Además, la última línea hace creer que la vaca sigue reclamada.
- **Con `encuentro hablar`** (la demo tal cual): «hablaste con ellos y la devolvieron.» y después «Tu casa reclama a los de abajo la vaca que se llevaron.», sin ninguna línea que la cierre. Q15 calla el acuerdo, pero la apertura sigue saliendo, y además detrás. Con 120 días más no vuelve a salir nada.
- **En El común está bien:** la misma partida (semilla 9, `seguir hasta aviso`, `perseguir juntar 5`, `encuentro pelear`, `dia`) da el orden correcto («reclama», «salieron», «deja la reclamación», «reclaman … por los golpes de cuando fueron a por **la vaca**»). Lo de Una vida parece que lee el conflicto o el orden de los sucesos de la copia del día.
- **Qué debería salir:** lo de El común, en el mismo orden y con «la vaca».

### E6 · Medio · `perseguir` descubre un robo que nadie ha oído

```
printf 'llevar 23\ndias 926\nseguir\nseguir\nseguir\nperseguir ya\ndormir\n' > g.txt
galsim_texto --modo vida --seed 4 --guion g.txt
```

- **Qué sale:** la noche del 3-X-298, el parte no dice nada de ningún robo. Aun así, `perseguir ya` responde «Eso lo decide Caturo, que encabeza.». Al alba se sabe que se llevaron la vaca de los de Arquius.
- **Con quien encabeza** pasa lo contrario: a Pintamus (semilla 11, `llevar 7`) la misma noche le dice «No hay ningún robo que perseguir ahora.».
- **Qué debería salir:** si el robo no se oyó, «No hay ningún robo que perseguir ahora.» para todos hasta el alba. `lead_command` busca la partida de esa noche sin mirar `c.heard`.

### E7 · Medio · Sales de noche, pero el cansancio llega un día tarde

Con `robo_vida.txt` cambiando `perseguir juntar 3` por nada (o por `perseguir ya`):

- **El alba del 22:** «Sales tras ellos esta noche» y por la mañana «Cómo estás: **descansado**. Anoche no pasaste frío.».
- **La noche del 22:** «Duermes en el castro viejo», y al alba del 23, «**muy cansado: rindes menos**», sin explicar por qué.
- **Con `dejar` o `juntar 3`**, el 23 amanece «algo cansado».
- **Por qué:** la noche en vela de quien sale con «ya» (`night_out`) se cobra el día de la partida, así que se nota una noche después.
- **Qué debería salir:** que la noche en vela se note el alba siguiente al robo, o que el texto lo diga («No has pegado ojo: saliste de noche tras ellos.»). Viene de la 4a, pero con P1100 ahora se ve en primera persona.

### E8 · Bajo · `ayuda` no habla de la persecución

- **`ayuda` en Una vida:** no lista `perseguir` ni `encuentro`.
- **La línea de órdenes:** tras la parada de noche es «> dormir · dormir-aqui · velar · casa · yo», y por la mañana, la de siempre.
- **Por qué importa:** si el jugador no lee la parada entera o la deja pasar, no hay forma de descubrir los comandos.
- **Propuesta:**
  - en `ayuda`, «perseguir · encuentro: solo si encabezas la partida de un robo»;
  - y en la línea de órdenes de esa noche y de esa mañana, `perseguir · encuentro`.

### E9 · Bajo · Quien sale sin encabezar no se entera de noche

Semilla 9, `llevar Triteus`, `seguir` hasta la noche del 21-III:

- **De noche:** el parte dice que se oyó al ganado de los de Veroblius, pero nada de que Veroblius sale tras ellos esa noche y Triteus va con él.
- **Al alba:** «Esta noche … se han llevado la vaca de la casa de Veroblius: sales tras ellos con Veroblius.», cuando según el núcleo ya salieron de noche.
- **Propuesta:** si se oyó y quien encabeza sale «ya», una línea esa noche («Veroblius sale tras ellos ahora; vas con él.»). @Iria, la redacción.

### E10 · Bajo · Decidir al alba no rehace la mañana

`llevar Veroblius`, `dias 1`, `perseguir dejar`, `seguir`:

- **Qué sale:** la tarjeta de la mañana ya decía «Estás fuera, con Triteus [21] (Perseguir), Vecius [32] (Perseguir). Haces: perseguir.». Tras `dejar`, `seguir` salta a la tarde, y por la noche pone «Hoy has hecho: **construir** · acarrear · …».
- **Qué falla:** el jugador nunca ve que se ha quedado a construir.
- **Qué debería salir:** tras una 802 al alba, la tarjeta de la mañana de nuevo, o una línea («Te quedas: construir en el castro.»).

### E11 · Bajo · «Ya has dicho «…».» no se ve en una partida normal

- **Cuándo podría salir:** solo cuando la parada se repite el mismo día de la orden. De noche se enseña una vez, y al alba solo si no se vio de noche, así que no se repite nunca.
- **El único caso:** cargar en la noche del robo con órdenes dadas, y eso es justo E1.
- **Qué hace falta:** una vez arreglado E1, comprobarlo. Y quizá que `yo` o `casa` recuerden lo dicho esa noche.

### E12 · Bajo · Órdenes aceptadas a medias

- **`perseguir juntar`** sin número contesta «Juntas gente y salís más tarde…» sin decir cuántos (son 5).
- **`perseguir ya Vecius`** acepta la orden y se calla que «Vecius» no sirve de nada (en El común, `perseguir … [persona]` elige la partida).
- **Propuesta:**
  - «Juntas a cinco…»;
  - con una palabra de más, «perseguir ya | juntar <n> | dejar».

### E13 · Bajo · idea · `juntar` con tantos como «ya»

- **En la demo:** «ya» lleva a tres (Veroblius, Triteus y Vecius), y la demo dice `perseguir juntar 3`: los mismos tres, a media mañana y con más ventaja para ellos. Es la peor opción posible, y la parada no avisa.
- **Propuesta:**
  - @Roi: que `juntar` no deje pedir menos de los que irían con «ya» + 1, o que lo diga («Con tres ya salís ahora: juntar no os da más gente.»);
  - para la demo, `juntar 5`.

### E14 · Bajo · «a una mujer» para una niña de 7 años

El común, semilla 42:

- **`papel 120 salen`** (Medama, 7 años): «Medama no puede ser de los que salen: a una mujer solo si lo pide.». Pasa lo mismo con Camala, de 13.
- **Lo que está bien:** el «es una niña» de Iria sale por debajo de `edad_trabajo` (6): Meiduena, de 3 años, «es una niña».
- **Propuesta:** @Iria, de 6 a 15, «a una moza solo si lo pide», o «a una niña de 7 años solo si lo pide», como ya se hace con los chicos («a alguien de 7 años…»).

### E15 · Bajo · El común sin las frases nuevas del encuentro

- **En El común:**
  - `encuentro hablar` dice «Si los alcanzan, se habla con ellos: suelen devolver parte.»;
  - `encuentro asustar` dice «… si no lo son, decide quien encabeza.».
- **En Una vida** ya salen «devolverán al menos la mitad, y lo demás se reclamará» y «(pueden plantarse, y entonces habrá golpes)».
- **Qué falta saber:** @Iria, ¿tus cambios eran solo para Una vida? La promesa de «la mitad» y el riesgo de plantarse valen igual para el organizador.

### E16 · Bajo · diseño · Confirmar «Atentos» la encarece

- **Qué pasa:** semilla 42, tras el robo del 13-IV. La postura dice «Atentos (se puso sola … no cuesta confianza; hasta el 29 de mayo)». `postura atentos` contesta lo de siempre («Si pasan treinta días sin un robo… te escuchan 1 menos»), y desde entonces es «porque lo dices tú», que sí cuesta.
- **Por qué importa:** un jugador que solo quiere confirmar la postura pierde la gratuita.
- **Propuesta:** @Roi, que diga «Ya está Atentos (sola, sin coste). Si lo dices tú, desde mañana cuesta confianza: repítelo para mantenerla tú.», o que la orden igual a la actual no cambie nada.

### E17 · Bajo · Retales de texto

- **«Serían unos dos.»** (semilla 6, casa de Triteus): mejor «Serían dos.» o «Serían dos o tres.».
- **«Tarde: perseguir fuera, sin novedad.»:** el día de la partida, la franja en que pasa todo dice «sin novedad» (el resultado sale de noche). Propuesta: «Tarde: perseguir fuera.», sin «sin novedad».
- **«Juntar gente» con todos «fuera»** (semilla 4, Reburrus, 4-X-298): juntar gente debería ser en el castro.
- **La reclamación dicha dos veces:** tras `dejar`, de noche, «Nadie sale tras ellos: tu casa lo reclamará.» y debajo «Tu casa reclama a los de abajo la vaca que se llevaron.». Sobra una.

## Lo que funciona

- **P1100, en lo esencial:**
  - quien encabeza ve la parada de noche si se oyó, y al alba si no;
  - si encabeza otro, sale «Eso lo decide Veroblius, que encabeza.»;
  - lo último que dices es lo que cuenta: `perseguir ya` + `juntar 3` da «Juntaste gente y salisteis a media mañana», `juntar 4` + `dejar` da «Nadie sale», y en la cola solo queda una 802 y una 803.
- **Los límites:** `juntar 1`, `0`, `9` y `abc` responden «Juntar: de 2 a 8.»; la palabra mala da la lista; `hablar` solo sale con los de cerca. `postura`, `plan` y `papel` no existen en Una vida y lo dicen.
- **P1186:** tras `dias` salen «(se oyó de noche)», «sales tras ellos de noche, en cuanto se oyó» y «Sales tras ellos de noche, en cuanto se oyó.» (salvo E3).
- **Las frases de Iria** se ven todas en Una vida:
  - «devolverán al menos la mitad, y lo demás se reclamará»;
  - «Nadie sale tras ellos: …»;
  - «(pueden plantarse, y entonces habrá golpes)»;
  - «… junta gente para salir por la tarde; vas con ellos.» (19 veces en mis partidas);
  - «es una niña» y «es un niño»;
  - «Postura: Atentos, por el robo (desde mañana, porque lo dices tú).» (y sin «por el robo» cuando no hubo robo).
- **El común no se ha movido:** las 4 pruebas `texto_robo*` pasan; la parada, la persecución y la reclamación salen en buen orden; guardar en la parada y cargar da la misma huella.
- **Guardar y cargar en Una vida sin órdenes** en la noche del robo y al alba: la parada vuelve a salir igual.
- **Ningún cuelgue** en 119 vidas de unos 3 años (aparte de E2) **ni ningún `{…}` sin rellenar.**

## ¿Llega a encabezar? (P1187, PV2 jugado)

| Personas de 25–45 años (semillas 1–12, ~3 años cada una) | Vidas | Con al menos una parada | Paradas | Por vida y año |
|---|---|---|---|---|
| Hombres | 60 | 16 (27 %) | 18 | 0,10 |
| Mujeres | 59 | 0 | 0 | 0 |

- **Cuánto se ve:** uno de cada cuatro hombres de esa edad encabeza al menos una vez en tres años. Se ve, pero no en una sesión corta: la demo segura sigue siendo `robo_vida.txt`.
- **El cazador:** no he podido elegir «un cazador», porque ni las tarjetas ni `ver-todos` lo dicen. Solo se sabe con `yo` una vez elegido. Eso apoya la idea de Roi (P1187) de decir en una palabra qué suele hacer cada uno.
- **Cuando encabeza otro de tu casa o vas sin encabezar:** no he visto nada roto salvo E6, E9 y E17. El parte en segunda persona («Caturo juntó gente y salisteis por la tarde. Llegasteis tarde…», «Veroblius habló con ellos y la devolvieron») se lee bien.

## Tres impresiones como jugadora

1. **Decidir tú se nota mucho.** La parada en «tú» («la casa robada es la tuya», «lo decide tu carácter») y luego «hablaste con ellos y la devolvieron» es de lo mejor de Una vida: pasa algo grave y es tuyo.
2. **Pero el día siguiente desdice la noche.** Sales «esta noche» y amaneces descansado (E7); recuperas la vaca y el parte termina con «tu casa reclama la vaca» (E5). El jugador se queda sin saber qué ha pasado de verdad.
3. **Los dos críticos no son de redacción.** Una partida guardada que no carga en el momento más tenso, y un juego que se atasca cuando tu persona muere, harían que el director dejara de fiarse del prototipo. Yo arreglaría E1 y E2 antes de enseñar la demo de P1100.
