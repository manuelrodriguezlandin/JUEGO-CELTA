# Demo · Zonas de trabajo y encargos (El común, ADR 0055)

Lo que pediste: «crear zonas de pesca, caza, cultivos, talado de madera, etc., para poder organizar y hacer que sean más eficaces». Ya se juega en el prototipo de texto.

## Cómo probarlo

```bash
cmake --preset debug && cmake --build --preset debug
./build/debug/sim/galsim_texto --guion sim/tests/guiones/zonas.txt   # un año con zonas y encargos, ya jugado
./build/debug/sim/galsim_texto                                       # jugarlo tú
```

Dentro del juego:

- `zona` enseña los 14 sitios del valle, a cuántos minutos a pie están y para qué valen.
- `zona sugerir` pinta una zona de cada tipo y un campo por casa.
- `zona leña bosque`, `zona caza collado gente 2`, `zona pesca vado`… marcan una zona comunal: se manda directamente.
- `zona campo agra 7` **ofrece** un campo a una casa; al día siguiente dice si lo coge o por qué no, y te propone otra casa.
- `zonas` dice cómo va cada zona: quién va hoy, por qué falta gente, horas de trabajo y de camino, lo que trae y lo que aguanta el monte o el río.
- `encargo cazar bosque` lista a quién puedes mandar (y, en gris, quién ya sabes que dirá que no); `encargo 72 pescar río 2` se lo pide a Camalus: dice que sí, «sí, pero después» o que no, con su razón.

## En qué fijarte

| Por año y castro (50 partidas, tras la QA del 17-12) | Sin zonas | Con las zonas que sugiere el juego |
|---|---|---|
| Comida del monte y del río | 382 000 kcal | 453 000 kcal (+19 %) |
| Caza, pesca y recolección: kcal por hora (con el camino) | 85 | 100 (+18 %) |
| Camino a los campos por hora de trabajo | 6,0 min | 4,3 min (−29 %) |
| Leña | 1 412 cargas | 2 164 (+53 %; +32 % por hora) |
| Piedra y barro | 0 | 966 cargas |

El descanso y el hambre no empeoran. Los cupos de caza y pesca dejan el monte y el río al 66–71 % de su capacidad a los 20 años: no se agotan. El 70 % de los campos que propone la ayuda los coge la casa a la primera; el resto dice por qué no y el juego propone otra casa.

Antes de la QA de Uxía el camino a los campos bajaba un 68 %, pero porque `zona sugerir` metía los 8 campos en las tierras de abajo (2 ha); ahora reparte según lo que cabe (0,75 ha por campo) y la ayuda elige el sitio que más rinde a 30 min o menos (P545).

## Texto real tras la QA (semilla 42, guion `zonas.txt`, verano)

```
> zonas
  1. Leña en el robledal de la vaguada · 10 min a pie · pides al menos 1 por la tarde
     esta estación: 297 medias jornadas, 1352 h de trabajo y 98 h de camino; trae 392 cargas
     esta estación os ha ahorrado 150 h de camino frente a ir donde caiga
  2. Caza en el collado · 25 min a pie · pides al menos 2 por la mañana
     esta temporada se ha sacado de aquí 7226 kcal (la zona, quien va por su cuenta y los encargos); el cupo es el 11 % de lo que hay
     esta estación os ha costado 2 h más de camino que ir donde caiga (queda más lejos); 8 kcal menos por hora que donde caiga (70 frente a 78)
  3. Pesca en el vado · 20 min a pie · pides al menos 4 por la mañana
     Ahora no se manda a nadie al río; pesca quien quiere (se vuelve a mandar gente en noviembre) · el río aguanta
  4. Recolección en la aliseda del río · 18 min a pie
     esta estación os ha ahorrado 17 h de camino frente a ir donde caiga; 58 kcal más por hora que donde caiga (198 frente a 140)
  9. Campo en la vega del río · 18 min a pie · sin casa
     nadie lo ha cogido: ofrécelo a la casa de Burnus [43] («zona ofrecer 9 43») o quítalo («zona quitar 9»)
  Leñera: 157 cargas (para unos 43 días) · montón de piedra y barro: 543 cargas

  - 21 de junio de 300 a. C.: Burnus [43] no va a cazar en el bosque 4 días: «De abril a agosto no se sale a cazar: hay crías y mucho campo (vuelve en septiembre)».
```

## Texto real de la primera versión (semilla 42, guion `zonas.txt`)

```
  - 21 de marzo de 300 a. C.: la casa de Reburrus coge el campo de las tierras de abajo.
  - 21 de marzo de 300 a. C.: la casa de Vecius no coge el campo de la vega del río: «Ese campo queda lejos». Ofrécelo a la casa de Burnus: «zona ofrecer 9 43».
  - 22 de marzo de 300 a. C.: Camalus dice que sí: sale a pescar en el río 2 días.
  - 23 de marzo de 300 a. C.: Alluquius vuelve antes, enfermo. Cuenta: «Un sendero nuevo baja hacia el valle de al lado».
  - 23 de marzo de 300 a. C.: Medamus vuelve. Cuenta: «Tierra hozada por los jabalíes bajo los robles».

> zonas
  1. Leña en el robledal del valle · 28 min a pie · 1 por franja
     hoy: nadie · por la tarde 0 de 1: están todos en la obra
     esta estación: 20 medias jornadas, 71 h de trabajo y 19 h de camino; trae 29 cargas
     rinde por estación (1 por franja): 101 cargas a 202 cargas · el monte da leña
  7. Campo en las tierras de abajo · 5 min a pie · de la casa de Reburrus
     hoy: Camalus, Boutius · por la mañana 0 de 1: están todos en la obra
  9. Campo en la vega del río · 18 min a pie · sin casa

  - 5 de diciembre de 300 a. C.: pesca en el vado (zona 3): ya está lo de este año; lo que queda, para el que viene.
```

## La leña, la piedra y la bellota se gastan (pregunta 28 → b, ADR 0059)

Desde el primer día hay leñera, aunque no marques ninguna zona. Cada noche cada casa quema la suya (1 carga en invierno, 0,4 el resto).

- **Sin zona de leña**, la gente trae leña por costumbre, pero en invierno la tarde es corta: cuando a la leñera le quedan menos de 7 días, alguien de cada 3 casas deja lo que puede esperar y va a por ella. Si aun así no llega, esa noche arde leña húmeda o tojo (**fuego pobre**: menos calor, más humo y más catarros). **Sin fuego**, solo si además hay temporal por la tarde o en la casa no queda nadie sano para traer tojo.
- **Con la zona de leña** que sugiere el juego, la leñera no se vacía y nadie pierde la tarde.
- **Si viene temporal** con la leñera para menos de 2 días, la barra lo avisa la tarde anterior («Viene temporal y no hay leña seca»), a tiempo de un encargo. Esa noche el temporal deja sin fuego a todas las casas sin leña seca, y el parte lo dice en una línea.
- **En «Una vida»** las órdenes de zona no son tuyas: el castro marca solo las zonas sugeridas el primer día, como lo organizarían las ancianas y los cabezas de casa.
- **El barro de las obras** sale del montón de piedra y barro si lo hay: esa tarea se hace más rápido.
- **La bellota** que trae una zona de recolección en un robledal en octubre y noviembre va al almacén de las casas (hasta 8 semanas). Con el almacén lleno, esa casa deja de ir al robledal y lo que no cabía se come al día siguiente; el parte lo dice una vez. Cada septiembre se dice cómo viene el año: «los robles vienen cargados», «apenas hay bellota»…

| Por casa y año (50 partidas de 2 años) | Sin zonas | Con las zonas sugeridas |
|---|---|---|
| Noches de fuego pobre | 9,3 | 0,0 |
| Noches sin fuego (todas con temporal o sin brazos) | 1,4 | 0,0 |
| Horas al año del castro yendo a por leña por su cuenta | 154 | 5 |
| Días con la leñera vacía | 5,3 % | 0,0 % |
| Bellota en el almacén el 1 de diciembre | 2,8 semanas | 7,8 semanas |

En qué fijarte al jugar (`galsim_texto --guion sim/tests/guiones/un_ano.txt`, sin zonas; semilla 42):

```
Leña: la leñera está vacía (¡poca! van a por ella por su cuenta; una zona de leña lo evita)
Bellota en el almacén: unas 4 semanas
  - 1 de septiembre de 300 a. C.: este año hay bellota como otros años.
  - 4 de diciembre de 300 a. C.: falta leña: van a por ella Deocena y Veroblius (y así 7 tardes hasta hoy).
  - 17 de diciembre de 300 a. C.: el temporal os pilla sin leña seca: las casas de Burnus y Boutius pasan la noche sin fuego.
  - 19 de diciembre de 300 a. C.: en las casas de Burnus (2 noches), Boutius (2 noches), Deocena (2 noches), Camalus (2 noches), Vecius y Veroblius arde a veces leña verde o tojo, que se va en nada: humo y poco calor.
```

## Lo que aún no está

- La piedra solo sirve hoy para el barro de las cabañas (un 1 % de las horas de obra): las obras de piedra (zócalo, cercado de piedra seca, casa de piedra) están por diseñar.
- Sin zonas hay unas 2 noches al año en que el temporal deja sin fuego a 4 casas o más (Roi pedía 1 como mucho); las muertes que siguen son pocas (1 cada 100 años).
