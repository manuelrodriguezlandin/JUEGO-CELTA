# 0037 · Habilidades en el núcleo, primera etapa

- **Tipo:** técnica (aplica `diseno/habilidades.md` §3–§5, §8.1, §8.2 y §8.7, con P125–P140 y la decisión 0034; los huecos de detalle, como provisionales P175–P184)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/habilidades-nucleo` hasta que Breogán la integre)

## Qué entra

1. **`data/habilidades.json`** (esquema `habilidades`), con cargador en el núcleo (`load_skills`, `skills.hpp`) y reglas en `tools/validar_datos.py` (`check_skills`). Cuatro tipos de registro:
   - `curva` (uno): coste de cada nivel ×1,6 (P126), horas de franja 4,5 / 4,5 / 3 y la mitad para la actividad combinada (P126), factores de edad (P128), rutina (P127), olvido (P131), maestro (P129), talento y constancia (P130), peso en la agenda (P136) y la vida de partida (P139, P177).
   - `efectos_nivel` (uno): la tabla de P132 entera (rendimiento, desperdicio, duración, riesgo, combinar, margen de destreza, pesos de la calidad y tope de las ventajas). El validador exige 11 valores monótonos y el rendimiento 1 en el nivel 7.
   - `habilidad` (15, P133): código fijo (0 campo … 11 caza … 13 curar, 14 palabra; solo se añaden), aptitud, `h1`, edad de inicio, peso de la maestría, tareas con su dificultad y las horas al año de una vida típica (`inicio`, P177). Opcional `olvida: false` (P179).
   - `practica` (P175): qué actividad de la agenda (con lugar y franjas opcionales) enseña qué habilidad, qué parte de las horas de la franja cuenta y con qué mezcla de tareas. **Tabla provisional para que Roi la revise.**
2. **`SkillsSystem`** (`skills.hpp`, `skills.cpp`): nivel, mejor nivel, horas hacia el siguiente, último día de práctica y reloj del olvido por persona y habilidad; talento (4 aptitudes) y constancia por persona, en milésimas. Se registra en todo castro **apagado** (sin estado: fuera de la huella, como la agenda, ADR 0026) y la fundación lo enciende en Castrolandín (`FoundingOptions::skills`, por defecto sí; `CastroOptions::skills`, por defecto no; en `galsim`, va con `--agenda`).
3. **La práctica sale de la agenda** (sustituto marcado de P126): cada franja cuenta sus horas × la parte de la regla (× 0,5 si es la actividad combinada) × edad × talento × constancia × maestro × rutina × recuperar. Nada antes de la edad de inicio.
4. **El maestro** (P129, P178): en el mismo grupo (castro, franja, actividad, lugar y habilidad), los aprendices, del nivel más bajo al más alto, toman al mejor maestro con sitio (nivel ≥ 5 y 3 por encima, 2 aprendices por franja), primero de su familia (×2) y si no de la comunidad (×1,5). Familia: misma casa provisional, padre o madre, abuelos, hermanos y tíos (por los padres; sin `Ancestry`, coste constante). **La deuda de la casa del aprendiz no se apunta todavía**: el núcleo no tiene la cuenta de ayuda mutua (0018 §6).
5. **El olvido** (P131): un año de gracia, después un nivel cada 3 años, nunca más de dos por debajo del mejor; recuperar ×2 hasta el mejor. Los oficios que ninguna actividad enseña (cestería, piel, alfarería, metal) **no suben ni bajan** (P176), y curar no se olvida (P179): con el sustituto de la agenda, el olvido sería un artefacto.
6. **Sucesos:** `kSkillLevel` (17): sujeto la persona, objeto el código de la habilidad, valor el nivel nuevo con la causa (`skill_cause::kPractice` 1, `kForgotten` 2) en la mitad alta. La subida de la partida de inicio no se apunta.
7. **Partida guardada:** el bloque `skills` (un `u8` 0 si está apagado; si no, huella de los datos, castros, y por persona marca, talentos, constancia y 15 × (nivel, mejor, horas, último día, reloj)). Rechaza otros datos (huella de habilidades y reglas), niveles fuera de 0–10, mejor por debajo del nivel, horas negativas o que ya pagarían el siguiente nivel, y talentos o constancia fuera de su rango. **`kSaveFormatVersion` no cambia**: un sistema nuevo al final que puede faltar (ADR 0026); las partidas guardadas de antes cargan con él apagado.

## Primer efecto en la simulación: no hay caza en el núcleo

**La caza no cuenta todavía en ninguna parte del núcleo**: `cazar_pescar` es una actividad de la agenda (salida pura) y la comida no tiene carne de caza. Darle rendimiento exigiría inventar un sistema de caza, que es diseño. El efecto más limpio que ya existe es el que pide `habilidades.md` §8.2: **la parte de la cosecha que se siega a tiempo con lluvia en la siega (suceso E)** ya depende del factor de trabajo de cada adulto de la casa; ahora ese factor se multiplica por su rendimiento en Campo, `1 + 0,8 × (rendimiento del nivel − 1)` (P181). Al nivel 7 vale 1, así que si el adulto medio está hacia el 7 la comida no cambia (M8).

## El peso de la agenda (P136) y la regla de «salida pura»

La agenda multiplica el peso de quién hace una tarea por `0,6 + 0,06 × nivel` de su **habilidad principal**: la regla de práctica con más parte para esa franja, actividad y lugar, si esa parte es al menos la mitad (P180). Así, cuidar de día (curar, 0,25) y reunirse (palabra, 0,25) no pesan. En las tareas fijas se usa el lugar de la primera variante que la persona puede hacer, en la primera franja de la tarea.

**Cómo encaja con «la agenda es salida pura»:** la agenda **lee** los niveles (del final del día anterior) y sigue sin escribir en nadie ni tocar el azar de otros: sortea con sus propios flujos (`AGND`). Las habilidades **leen** el plan del día después de que la agenda lo haga (se registran detrás). El bucle es de un día a otro y determinista. Lo nuevo es que el plan de la agenda depende ahora del estado de las habilidades, igual que ya dependía de la demografía. Con las habilidades apagadas el factor es exactamente 1 (multiplicar por `Fixed::one()` es exacto) y ninguna huella cambia.

## Situación de partida (P139, versión simple P177)

Al encender las habilidades en un castro, y cada vez que llega alguien que no se seguía (o nace alguien), la persona recibe la vida de su edad, de forma cerrada y sin simular la agenda de la historia:
- para cada habilidad, desde su edad de inicio, las horas al año típicas de su grupo (niña, niño, mujer, hombre) de `inicio.horas_anio`, **medidas con la agenda** para los oficios que ella enseña (`galsim_skill_criteria --practica`) y supuestas para los demás;
- × una dedicación al azar (0,5–1,5), × edad, × talento, × constancia, × maestro 1,5 hasta los 25 años, × rutina de la mezcla de tareas de la habilidad;
- especialistas al azar en alfarería (15 % de las mujeres, 3 % de los hombres, 250 h al año), metal (6 % de los hombres, 350 h) y curar (12 % de las mujeres, 2 % de los hombres, 150 h);
- si nadie del castro llega a Curar 4, la mujer adulta con más Curar (o, si no hay, el adulto) sube a 4. El metal no tiene garantía (P139).

Talento: cada aptitud, la mitad de la media de los padres que se siguen y la mitad al azar (×0,75–1,3); sin padres seguidos, al azar. Constancia al azar (×0,9–1,1): **el núcleo no tiene todavía el eje de responsabilidad de la personalidad** (P184).

## Prototipo en texto (P140, P182)

`oficios` enseña, por oficio, quién destaca (hasta 3 con nivel 3 o más), quién aprende hoy y con quién, y los avisos de curar y metal. `oficios <nombre o número>` da la ficha: hasta 5 oficios con nivel en número y en palabras y cómo va (oxidándose, le falta poco, subiendo, afianzado), los demás en una línea, a quién enseña o con quién aprende hoy y el talento en palabras («tiene mano para el monte», «le cuesta la gente»), solo de las aptitudes en que ya sabe algo. Con `--pruebas`, horas, talento y constancia en cifras. La ficha nunca pasa de 12 líneas (M10, prueba en `test_text_game.cpp`). Los avisos de subida en el parte, `ventajas` y `aconsejar` quedan para la etapa de las ventajas.

## Arreglo aparte

`World::load` rechaza una partida con más de 20 000 años de días (`World::kMaxDaysElapsed`, tres veces el juego entero) o cuyo último año no cabe en el año de 32 bits (`test_serialization.cpp`).

## Medidas (release, nube; `galsim_skill_criteria --semillas 20 --anios 50 --coste --comprobar`, 57 s, código 1)

| Métrica | Resultado | Objetivo | |
|---|---|---|---|
| M1 hilar y tejer | 4 años desde los 6 (n = 240) | 3–8 | cumple |
| M1 madera | 9 años desde los 10 (n = 6) | 3–8 | **no cumple** (por poco) |
| M1 curar | sin casos: nadie nacido en la partida llega a 6 | 3–10 | no medible |
| M1 molienda y cocina (sin objetivo) | 11 años | — | moler (dificultad 2) no enseña el 6 deprisa por P127 |
| M2 | 8 de 20 castros cumplen; falla la **caza** (solo 10 de 20 tienen alguien ≥ 6); ≥ 9: 1,15 personas por castro (campo 19, molienda 5, hilar 1, en 20 castros); ningún 10 | ≥ 80 % | **no cumple** |
| M3 (cuerpo = media de fuerza y destreza, P183) | máximo a los 45–49 (0,84); 0,77 a los 50–59 | máximo 30–45; ≥ 89 % hasta los 56 | cumple (justo) |
| M4 | 20 de 20 | ≥ 95 % | cumple |
| M6 curar | sin casos | ≥ 50 % | no medible |
| M8 | 0,999 | 0,95–1,05 | cumple; `galsim_food_criteria --comprobar`: C1–C9 dentro (C3a +35,4 %, C3c +13,1 %, C1b 16,4 semanas) |
| M9 | 20,5 s con habilidades y 16,1 s sin ellas para 20 partidas de 50 años (+19 a +28 % según la tanda; 0,3–0,4 µs por persona y día); `rendimiento_castro_15000` 1,5 s | sin recorridos por persona; 15 000 < 20 s | cumple |
| M10 | ficha ≤ 12 líneas (prueba) | ≤ 12 | cumple; los avisos de subida, fuera |

Fuera de esta etapa: M5 (ninguna actividad forja), la parte de M6 de las franjas de aprendices (no hay aprendizajes decididos), M7 (sin ventajas) y los avisos de M10.

**Lo que dicen las cifras (para Roi):** la agenda da a los hombres unas 95 h de caza al año, frente a 600–1 100 de campo; la maqueta de `habilidades.md` §3.8 suponía bastantes más. Con eso la caza no llega al 6 en la mitad de los castros a los 50 años (M2). Lo arreglan el peso de `cazar_pescar` en `actividades.json` (0,25 por variante) o la segunda mitad de P136 (aprendices con su maestro), no las fórmulas. Moler, cocinar e hilar reciben 700–1 800 h al año: por eso su regla de práctica lleva menos parte (P175).

## Huellas

- La huella de oro de la fundación cambia a propósito: `0x0FCD49C2D52C1020` (antes `0x8D44877F655D023D`). Las habilidades entran en la huella, la agenda pesa quién sabe y la siega con lluvia usa el rendimiento en Campo.
- Sin habilidades, la fundación da la huella de antes (`test_skills.cpp`); sin agenda, comida ni habilidades, la de `test_agenda.cpp`. Las huellas de los castros (`--castro`) no cambian: allí las habilidades van apagadas.

## Consecuencias

- Coste (M9): las habilidades suben la partida de la fundación de 50 años alrededor de un 19 % (unos 0,28 µs por persona y día del castro). Nada recorre a todos los vivos por persona: un recorrido de los vivos al día, la agenda del día y una ordenación de las entradas de práctica (unas 100–200 al día en un castro de 40).
- Siguiente: las ventajas (P134, P135, P137), la deuda del maestro de fuera, los aprendices con su maestro (segunda mitad de P136), la caza como sistema y las actividades que faltan (cestería, piel, alfarería, metal).
