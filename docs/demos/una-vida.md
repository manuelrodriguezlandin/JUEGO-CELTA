# Demo · «Una vida» en el prototipo de texto (M1, ADR 0053, con los ajustes del 17-12)

Juegas como una persona de Castrolandín: no mandas en el castro, vives, trabajas y hablas con los tuyos (decisión del director 18 b, ADR 0054). El tiempo corre solo y se para cuando pasa algo que te importa.

## Cómo probarlo (en el PC, tras compilar: `tareas-pc.md` §2)

```bash
./build/debug/sim/galsim_texto --modo vida                                              # jugarlo tú
./build/debug/sim/galsim_texto --modo vida --guion sim/tests/guiones/una_vida.txt       # dos meses ya jugados
```

1. Elige quién eres entre tres tarjetas (`elegir 1|2|3`) o mira a todos con `ver-todos` y coge a quien quieras con `llevar <nombre>`. No se elige su edad, su familia, su salud ni su casa.
2. `seguir` deja correr el tiempo hasta que pase algo; `hasta-que-acabe` termina la tarea; `esperar noche`, `esperar lluvia` o `esperar <nombre>` dejan pasar el tiempo haciendo lo tuyo (no lo cambian por «descansar») y solo se paran por lo que pide respuesta: «quédate conmigo», una petición de ayuda, la asamblea, tu cuerpo o tu casa (P589).
3. `hacer <tarea> [en <lugar>]`, `ir <lugar>`, `descansar`, `hablar <persona> como-esta|ayuda|cuidame` (vale el número, el nombre o el nombre como sale en pantalla: `hablar Albura [7] ayuda`), `no-comer`, `comer-poco`, `secarse`, `aguantar`.
4. `rutina tarde recolectar en bosque` fija lo que haces cada tarde desde mañana; `rutina` las enseña.
5. `casa` dice dónde está cada uno de los tuyos; `yo`, cómo estás y lo que sabes hacer; `dias 10` vive diez días seguidos.
6. Por la noche: `dormir`, `dormir-aqui` o `velar`. De día, `dormir` es echarte hasta mañana: la primera vez te dice qué dejas («Si te echas ahora, dejas: moler en casa · acarrear en el bosque»), y la segunda lo hace (P589). `guardar <nombre>` y `--cargar` siguen la partida.

**En qué fijarse:** solo corta el tiempo la primera charla del día de alguien de fuera de tu casa; las de tu casa salen en una línea («Arquius [92] se sienta contigo junto al fuego»), como mucho una al día (P586). Nadie se te acerca dos veces el mismo día ni vuelve a charlar antes de 3 días (P585), y la frase de la charla cambia de un día a otro (seis de fuera, tres de casa, P588). «Quédate hoy conmigo» llega antes de salir y nunca si estás tú en cama (P590). Quien se te acerca está donde estás tú. Un niño pequeño nunca se queda solo. Las órdenes del organizador (`proponer`, `gente`, `zona`, `encargo`) no existen en este modo y te lo dice.

## Cifras (20 partidas de 2 años)

- Cosas que te pasan al día: 1,63 (antes de la QA 3, 2,14; el objetivo baja a 1,5 mientras las charlas no tengan tema, P587); días sin nada, 9,2 %.
- El tiempo se corta 0,90 veces al día (antes 1,29; el objetivo es 1–3: ver «Lo que aún no está»); charlas de tu casa, 49 % (tope 40 %).
- Peticiones de ayuda: 3,1 al mes (antes 3,2), ninguna a quien lleva dos franjas mojándose a la intemperie.
- Un niño de menos de 6 años sin nadie de 8 o más en su sitio: 0 de 94 208 franjas, también con decisiones al azar.
- Coste: 50 ns por persona y día con «Una vida»; un día en el texto, 0,14 ms.

## Texto real (semilla 42, guion `una_vida.txt`)

Recortado: se quitan las líneas de ayuda y los días intermedios («[…]»).

```
¿QUIÉN ERES?
  1. Alluquius [18], hombre de 30 años · cabeza de su casa · destaca en campo
     Su casa duerme en Alto do Castro; cabaña a medias (54 % para entrar).
  2. Comea [51], mujer de 33 años · de la casa de Burnus · destaca en campo
     Su casa duerme en Alto do Castro; cabaña a medias (63 % para entrar).
  3. Reburra [89], mujer de 19 años · de la casa de Veroblius · destaca en campo
     Su casa duerme en Alto do Castro; cabaña a medias (62 % para entrar).
No se elige: su edad, su familia, su salud ni su casa.

> elegir 2
— Mañana · 21 de marzo de 300 a. C. · Comea (33 años), de la casa de Burnus —
Estás en casa, con Alluquius [119] (Descansar). Haces: moler.
Cómo estás: descansada. Anoche no pasaste frío.
Se te acerca Andergus [109]: «¿Me echas una mano con construir?» (hacer construir en castro)

> seguir
(Se corta el tiempo: se acaba una tarea del abrigo de Burnus (obra 11).)
— Tarde · 21 de marzo de 300 a. C. · Comea (33 años), de la casa de Burnus —
Estás en el castro, con Alluquius [18] (Construir), Burnus [43] (Construir), Boutius [59] (Construir), Deocena [66] (Construir), Dovaecia [76] (Construir), Veroblius [80] (Construir) y 5 más. Haces: construir.
[…]
> hasta-que-acabe
(Se acaba lo de construir: construir no se hace a esta hora del día.)
— Velada · 22 de marzo de 300 a. C. · Comea (33 años), de la casa de Burnus —
Estás en casa, con Burnus [43] (Hilar y tejer), Andergus [109] (Descansar), Alluquius [119] (Descansar). Haces: cuidar y, a la vez, hilar y tejer.
Al pasar, Burnus [43] se para a charlar contigo un momento.
[…]
> esperar noche
  Velada: descansar en casa, con lluvia fuerte, sin novedad.
— Noche · 23 de marzo de 300 a. C. · Comea —
Hoy has hecho: moler · descansar · descansar.
Duermes en el castro viejo, sin frío. Acabas el día algo cansada.
  Hoy has dejado sin hacer: Reunirse.
  Meiduena ha cogido un catarro.

> proponer techo a
En «Una vida» no hay organizador: solo ves y haces lo que Comea («casa», «yo», o hablar con la gente). Para pasar días, «dias <N>».
```

## Lo que aún no está

- Ya hecho tras la tercera QA (17-12, rama `claude/vida-qa3-arreglos`): lo de arriba (P585–P591); la noche dice «Has comido a ración: en tu casa se come menos para que la comida llegue a la cosecha» y `casa` lo explica (desde el 1 de abril una casa con comida para unos meses pero no hasta la siega se raciona sola, al 80 %: no era un fallo de la comida, era que el texto no lo decía); «Nace Reburra [153], de Albura [56].»; «hoy otros han hecho lo que te tocaba» solo si hoy dejaste algo; `yo` sin la cabecera repetida y en segunda persona; `hablar` solo con quien está contigo de verdad (mismo castro, mismo sitio y, en casa, tu casa); el parte solo da por dejado lo que se te enseñó como esperado (en las franjas que pasan solas, «(dejas cuidar)»).
- Con los topes de P585 y P586 las charlas bajan y el tiempo se corta 0,90 veces al día, por debajo del 1 de CH5, y las de tu casa son el 49 % (CH8 pide ≤ 40 %). Bajar las de casa a ese 40 % deja R2 en 1,46. Lo decide Roi.
- Las charlas aún no llevan tema. El diseño con temas, «lo que sabes» y compromisos ya está (`diseno/conversacion.md`, P530–P538) y es M2.
- Ya hecho tras la segunda QA (17-12, rama `claude/vida-qa2`): la ayuda solo la pide quien está contigo en ese momento, con una tarea de la lista (labrar, sembrar y escardar, segar y trillar, moler, hilar y tejer, acarrear, recolectar y construir), la misma persona no repite antes de 7 días y entre todas como mucho 2 por semana (unas 3,7 al mes); nunca a ti enferma, con catarro reciente o muy cansada. «¿Cómo estás?» solo sale si estás enferma, con catarro reciente o muy cansada en ese momento («Te hemos visto mal» o «Se te ve rendida»), no se repite en 3 días salvo que empeores y no corta el tiempo si tu cuerpo ya lo cortó ese día. Tras `--cargar` se va directo a tu franja; `fin` sin vivir el día dice «noche del…»; `casa` de noche dice dónde duerme tu casa esa noche; «Hoy has dejado sin hacer» va en una línea; `hablar` con alguien que no está no gasta la franja; `dormir` de día deja correr el día hasta la noche parándose en lo importante.
- Con menos peticiones de ayuda había menos cosas al día (1,67 de media, por debajo del objetivo de 2 a 6); Roi subió las charlas a 0,7 (P582) y ahora salen 2,18 al día, con 1,31 cortes (20 semillas × 2 años).
- Ya hecho tras la demo (17-12, 7:50): las novedades van por fecha, lo tuyo sale primero y en segunda persona («Has cogido un catarro»), el recién nacido sale con su nombre, y en El común «seguir hasta aviso» se corta cuando a una casa le queda comida para dos semanas o una (P522).
- Pendiente, sin revisar en esta sesión: en la asamblea, las razones del sondeo frente a las del voto, y una casa que vota en contra diciendo «Me fío de tu juicio» (la frase es una razón a favor de P101; cómo se cuenta lo decide Roi).
