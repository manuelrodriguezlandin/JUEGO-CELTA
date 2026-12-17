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

## Lo que aún no está

- Quedarse sin lo que traen las zonas aún no tiene consecuencias: la leña se descuenta de la leñera cada noche, pero si se acaba nadie pasa frío, y la piedra no va a las obras. Es la **pregunta 28**.
- La cosecha de los campos sigue dependiendo solo de la superficie (P513, después).
- En Unreal, las zonas se verán como en la captura 57 de la maqueta (`diseno/modos-de-juego.md` §7.5.1).
