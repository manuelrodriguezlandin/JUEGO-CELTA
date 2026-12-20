# QA · La E2 de la economía (E2a, E2b, E2s) · Uxía · 20-12-2026

Sobre `main` 0f90c29 (ADR 0079; diseño en `economia.md` §16, §16.13 y §16.15). Compilado en `build/uxia` (debug) y `build/uxia-rel` (release).

## Qué he jugado

- `galsim_texto --guion sim/tests/guiones/despensa.txt` (semilla 42): termina sin errores, huella `fcca7e7f2be72afe` el día 276.
- Un año y dos semanas a mano por guion (semilla 42, El común), con `despensa`, `despensa castro` y la ficha de las 9 casas cada 3 o 4 días, del 21-III-300 al 2-IV-299: 110 tablas y 990 fichas, en modo normal y con `--pruebas` (misma huella, `881d4ecbba2cde13`: la despensa no toca la partida). Pasa por antes de la siega, la siega del 31-VII, las habas del 10-VIII, el mijo del 30-IX, la siembra de octubre, el invierno y la siembra de habas de abril. Lo he revisado con un guion de comprobación (sumas, horquillas y frases).
- Guardar y cargar en los días 40, 133 (siega), 200 y 300: comparo la tabla y las 9 fichas antes y después, en modo normal y con `--pruebas`.
- Una vida (`--modo vida`, Comea de la casa de Burnus, 140 días).
- `galsim_economy_criteria --e2 --comprobar` (release, 60 s).

**Lo que funciona:**
- Las clases cuadran al kilocaloría: la suma de las clases es igual a la comida menos la bellota en las 990 fichas, sin ninguna clase negativa.
- La fila «Castro» es igual a la suma de las casas en las 110 tablas, tanto redondeada como exacta.
- La ficha y la fila de su casa en la tabla dicen lo mismo en las 990.
- Ninguna horquilla sale al revés (lo bajo por encima de lo alto).
- Ningún «menos de 1 kg» sale en rojo y ya no aparece «unos 1 kg» con kilos.
- La previsión se estrecha y cambia de palabra con el año: «normal» en marzo y «floja» tras un final de primavera muy lluvioso.

## Criterios (`galsim_economy_criteria --e2 --comprobar`, release)

Cumplen todos salvo E-M17, tal como se esperaba:
- **E-M17:** dentro de la horquilla el 84,3 % de las veces a 60 días, el 79,4 % a 30 y el 79,7 % a 7. La anchura a 7 días es el 72 % de la de 60, cuando el tope es el 60 %; espera a P1194.
- **E-M1 y E-M18:** 0 fallos.
- **E-M2:** 100 %.
- **E-M2b:** 0,0 %.
- **E-M2c:** 61,3 / 44,9 / 60,3 %.
- **E-M3:** verdes 27,6 < ámbar 78,1 < rojas 92,6.
- **E-M10:** 0,7 cambios de color al año.
- **E-M11, E-M12 y E-M13:** cumplen.
- **E-M14:** 10,5 % de días en rojo; agosto +0,7 sobre marzo.
- **E-M9:** 68,3 ns.

Dos cifras de informe que conviene mirar:
- **Las habas el 1-III suman el 0 % de la comida** (ver M2).
- **La leche que sobra es el 7,69 %** (P1196, con la E2c).

## Hallazgos

No hay nada crítico: nada se cuelga, nada descuadra en el libro y nada sale al revés. Hay cinco medios y seis bajos.

### M1 · Medio · La «Comida» de la ficha no cuadra con su «de qué:» → @Antía (texto), @Roi (decidir qué se enseña)

- **Cómo:** semilla 42, `galsim_texto --pruebas`; `dia`, `despensa Boutius`.
- **Qué sale:**
  - El 21-III-300, Boutius: «Comida 201 kg» y «de qué: escanda 58 kg · cebada 37 kg · mijo 22 kg · panizo 17 kg · habas 4 kg», que suman 138 kg. Faltan 63 kg.
  - En las 990 fichas hay diferencias de hasta 110 kg exactos (Alluquius el 24-III-300: 437 frente a 327) y de 200 kg con el redondeo.
  - También al revés: Medamus el 15-X-300 tiene «Comida 185 kg», pero sus clases suman 201 kg (carne 65 kg).
- **Por qué:**
  - El total mete la bellota, que además sale en su propia línea («Bellota 52 kg») y en su columna de la tabla: quien juega la cuenta dos veces.
  - El total se calcula todo a 3300 kcal/kg, mientras que cada clase usa sus propias kcal por kilo. La carne va a unas 2000 kcal/kg, así que sus kilos reales «pesan» más que su parte del total.
- **Lo que esperaba:** que los kilos de «de qué» sumen la Comida, o una línea que diga por qué no.
- **Propuestas:**
  - (a) Comida sin la bellota, que ya tiene su columna. Esta es la que yo haría.
  - (b) La bellota dentro de «de qué».
  - (c) El total como «como N kg de grano» y la carne también «(como N kg de grano)», igual que la leche y la carne previstas en la línea de lo justo.
- **Ojo:** el parte dice «Comida de las casas (sin la simiente)». Si el total lleva la bellota, debería decirlo.

### M2 · Medio (conocido: P1197, entra con la E2c) · Las habas desaparecen de la despensa casi todo el año → @Roi, @Antía, @Iria

- **Cómo:** semilla 42, guion largo con `--pruebas`, mirando la clase «habas» (`por clase (kcal)`) de las 9 casas.
- **Qué sale:**
  - **Casas con habas en la comida:**

    | Fecha | Casas con habas |
    |---|---|
    | 24-III | 8 de 9 |
    | 13-IV | 1 de 9 |
    | Del 4-V al 25-VII | 0 de 9 |
    | 15-VIII, tras recogerlas | 9 de 9 |
    | 5-IX | 3 de 9 |
    | Del 24-IX al 29-III siguiente | 0 de 9 |

  - En la tanda de los criterios, las habas el 1-III son el 0 %.
- **Por qué:** el orden al comer de main sigue poniendo las habas antes que el grano (ADR 0079: «habas y las cuatro de grano a partes»), y la mezcla de la fundación lleva las habas a la mitad (P1088).
- **Lo que esperaba:** lo que pide P1197: grano y habas a partes, y habas con su parte entera en la fundación.
- **Riesgo para la E2c:** con la regla de la E2c («la simiente de un cultivo solo sale del grano de ese cultivo»), una casa con la simiente de habas corta no tendrá habas en la comida con las que cubrirla. Ejemplo: Veroblius el 6-III-299, con 12 kg de simiente, 18 kg de lo justo y 0 kg de habas en la comida.
  - Hoy esa falta la cubre la escanda o la cebada, que es justo lo que Iria quería evitar (§15.16).
  - Con la regla de la E2c, esa casa sembraría menos habas.
  - **P1197 tiene que entrar antes que la regla de simiente de la E2c, o con ella**, y E-M19 debería mirarlo.

### M3 · Medio (misma causa que P1184, pero alcanza más que «Despensa: …») · Guardar y cargar cambia la ficha y la tabla → @Antía

- **Cómo:** semilla 42; `dia` × 40, `despensa` y las fichas, `guardar gc`; después, `galsim_texto --cargar gc.partida` y las mismas órdenes. Lo mismo en los días 133, 200 y 300.
- **Qué cambia, aparte de la línea «Despensa: …»:**
  - **Los colores:**
    - Día 40: Boutius pasa de ROJO a ámbar en la comida (`--pruebas`), y el panizo de Deocena, de ámbar a verde.
    - Día 200: la escanda de Reburrus pasa de ámbar a verde.
    - Día 300: Medamus pasa de ámbar a verde.
  - **Lo que desaparece:**
    - en la tabla, la flecha y el «llega a la siega» o «se acaba…» del castro;
    - en `despensa castro`, «Los últimos 7 días» y «Siega: +2305 kg»;
    - en la ficha, «Últimas N semanas» y «baja N kg al día».
- **Por qué:** la memoria de la despensa (histéresis, historia y flecha) no se guarda. P1184 lo deja para «al acabar la E2» y «hecho antes de la siguiente demo». No es un fallo nuevo, pero no se queda en una línea: una casa en rojo sale en ámbar al cargar, y la previsión del castro tarda 3 días en volver.
- **Lo que esperaba:** la misma tabla y las mismas fichas antes y después de cargar. Si no da tiempo antes de la demo, que CG1 o `texto_guardar` lo digan como fallo conocido de toda la despensa, no solo de la línea del parte.

### M4 · Medio · Horquillas de la previsión que se cierran en una cifra: «se espera entre 200 y 200 kg» → @Antía

- **Cómo:** semilla 42, sin `--pruebas`; el 1-VII-300, `despensa Reburrus` (confianza «poco»).
- **Qué sale:**
  - «Escanda en el campo: se espera entre 200 y 200 kg», cuando la horquilla exacta es 191–242.
  - «Cebada en el campo: se espera entre 100 y 100 kg», cuando la exacta es 116–147, así que lo que se ve ni siquiera contiene la horquilla de verdad.
  - Pasa en 99 de 2583 líneas de previsión (escanda, cebada, habas «entre 20 y 20», mijo y panizo).
- **Por qué:** `round_digits` redondea los dos extremos a una cifra.
- **Lo que esperaba:**
  - lo bajo redondeado hacia abajo y lo alto hacia arriba, como ya se hace con confianza < 30 (`floor_one_digit` / `ceil_one_digit`);
  - o, si se cierra, «unos 200 kg».
- Una horquilla que no es horquilla rompe la idea de §16.3: «lo que aún puede pasar».

### M5 · Medio · Aviso «no le llega la simiente» por gramos de mijo, que la ficha no explica → @Antía, @Roi

- **Cómo:** semilla 42, guion largo; parte del 16-IV-300 y del 2-I-299.
- **Qué sale:**
  - «A la casa de Vecius no le llega la simiente de mijo y panizo para la siembra.» Faltan 584 g de mijo y 389 g de panizo, en una casa con 295 kg de comida.
    - La ficha del 17-IV dice «mijo: 2 kg … ámbar (lo justo: 2 kg)», con la barra llena hasta lo justo y sin decir que falta nada.
    - Exacto: 2334 g frente a 2918 g.
  - Veroblius, el 2-I-299: faltan 562 g y 375 g.
  - De los 4 avisos de simiente del año, 3 son por menos de un kilo de mijo o panizo.
  - Salen cuando la casa crece y crece lo que piensa sembrar, porque la simiente se apartó en la siega para la superficie del año anterior.
- **Lo que esperaba:** con 8 kg/ha, una falta de menos de un kilo que su comida cubre no debería salir en el parte. Tampoco debería salir una ficha que dice «2 kg, lo justo 2 kg» el día del aviso.
- **Propuestas:**
  - que el aviso de simiente pida una falta mínima (`almost_nothing_seed_kg`);
  - que la ficha redondee, en lugar de truncar (ver B1).

### B1 · Bajo · La simiente en kilos truncados: «cerca de 1 kg» son 1,75 kg, y sale verde con «falta» → @Antía

- **Qué sale:**
  - Boutius, el 21-III-300: 1751 g de mijo se ven como «cerca de 1 kg» (sin `--pruebas`) y «1 kg» (con `--pruebas`).
  - Veroblius, el 2-IV-299, con `--pruebas`: «mijo: 1 kg … verde · falta menos de un kilo; saldrá de su comida (lo justo: 1 kg)».
    - Exacto: 1167 g frente a 1751 g.
    - El núcleo lo da en ámbar («ámbar como mucho»), pero el texto vuelve a calcular el color con los kilos truncados (`seen_colour` con `seed_g / 1000`) y sale verde.
- **Lo que esperaba:**
  - redondear al kilo más cercano;
  - el color exacto del núcleo, como ya hace `under_a_kilo`.

### B2 · Bajo · «lo justo: unos 0 kg» → @Antía

- **Qué sale:** Boutius, el 27-IV-300 (semilla 42): «panizo: cerca de 1 kg [:####…] verde (lo justo: unos 0 kg; …)». Exacto: 1167 g frente a 872 g de lo justo.
- **Por qué:** `under_a_kilo` exige que los dos estén por debajo de 1000 g. Si solo lo está lo justo, sale «0 kg», y la barra pone el margen a la izquierda y no dibuja lo justo.
- **Lo que esperaba:** «(lo justo: menos de 1 kg)».

### B3 · Bajo · Cosas parecidas dichas con palabras distintas: «casi nada» y «menos de 1 kg»

- **Qué sale:** Veroblius, el 2-IV-299: «panizo: casi nada … ámbar · falta menos de un kilo (lo justo: 1 kg)» con 778 g. En otras casas, 300–900 g se dicen «menos de 1 kg».
- **Lo que esperaba:** «menos de 1 kg» siempre que haya algo.

### B4 · Bajo · Concordancia con «1 día» → @Antía

- «de qué: … · lo del monte: para unos 1 día»: 19 veces en el año, por ejemplo en Medamus. Es de la E2a, `larder_text.cpp`, línea 600.
- «Leñera: para 1 días» en `despensa castro` (línea 439; de E1).
- «Leña: para unos 1 día» en el parte.
- **Lo que esperaba:** «para un día» o «para 1 día».

### B5 · Bajo · La bellota a cero sale como «—» con un color

- **Qué sale:** Burnus, el 21-IX-300: «—  ámbar» en la columna Bellota. En la ficha, la misma casa dice «casi nada».
- **Lo que esperaba:** «casi nada» también en la tabla.

### B6 · Bajo · Simiente apartada de más tras la siega → @Roi (pregunta)

- **Qué sale:** Medamus, el 15-X-300: apartó 6,1 kg de habas para 3,7 kg de lo justo, y 583 g de mijo para 350 g.
- **Por qué:** la simiente se aparta para la superficie de este año, y la del año que viene es menor.
- **La pregunta:** lo que sobra se queda en «Simiente» hasta la siembra, y E2c dice que vuelve a la clase de su cultivo. ¿Cuándo vuelve, el día de la siembra?

### Nota · Una vida

En Una vida no se ve nada de la E2:
- `despensa` no existe en el modo persona;
- `casa` dice «Comida: para unos meses».

Es lo esperado hasta la E2d (§16.6), así que no lo cuento como fallo.

## Cumple lo pedido

- **E2a:** cumple §16.2 y §16.5 en la ficha (las clases en kilos; leche y lo del monte en días), salvo M1.
- **E2b:** cumple §16.3 (la horquilla y la palabra buena, normal, floja o mala, «si se siega a tiempo»), salvo M4. La rama de confianza < 30 («?») no la he visto en esta partida.
- **E2s:** las dosis entran.
  - La escanda va a 110 en grano limpio (P1198).
  - Con el mijo a 8 kg/ha, la simiente baja a 1–3 kg por casa, y de ahí salen B1–B3 y M5.
  - **C1b queda en 17,9 semanas según la ADR, con el tope en 18.** Cualquier cambio que dé más comida, como P1196 en la E2c, lo puede pasar.

## Nota para el tablón

```
### 2026-12-20 · QA · Uxía (la E2 de la economía) → @Antía, @Roi, @Iria
- **Hecho:** jugada la E2 (semilla 42: despensa.txt, 1 año con 990 fichas en normal y --pruebas, guardar/cargar ×4, Una vida) y `--e2 --comprobar`: todo cumple salvo E-M17 (72 %, P1194). Informe: docs/qa/qa-e2-economia.md.
- **Lo bueno:** las clases cuadran al kcal en las 990 fichas, el castro es la suma de las casas, ninguna horquilla al revés, ningún «menos de 1 kg» en rojo, ni un cuelgue.
- **Lo malo o riesgos:** 0 críticos, 5 medios. M1: la Comida de la ficha no suma su «de qué» (lleva la bellota, que ya sale aparte, y la carne a 3300 kcal/kg; hasta 110 kg de diferencia). M2: las habas a 0 en 9 de 9 casas de mayo a julio y de octubre a marzo (P1197). M3: cargar cambia colores (rojo → ámbar) y borra la flecha, la siega y las semanas (P1184, más que «Despensa: …»). M4: «entre 200 y 200 kg» en 99 de 2583 previsiones. M5: «no le llega la simiente» por 0,6 kg de mijo.
- **Críticas o peticiones:** @Antía M1, M3–M5 y los bajos B1–B5 (kilos truncados: «cerca de 1 kg» = 1,75 kg, verde con «falta»; «lo justo: unos 0 kg»; «para unos 1 día»). @Roi decide en M1 qué es la Comida (recomiendo sin bellota) y que P1197 entre antes que la simiente de la E2c (si no, Veroblius sembrará menos habas por no tener habas en la comida). @Iria, nada histórico nuevo: solo te afecta P1197.
- **Ideas:** el aviso de simiente con una falta mínima (`almost_nothing_seed_kg`); en la previsión, floor/ceil como con confianza < 30.
```
