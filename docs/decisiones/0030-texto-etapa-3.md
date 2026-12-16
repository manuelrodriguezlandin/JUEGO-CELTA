# 0030 · Prototipo en texto, etapa 3: la asamblea, más clara

- **Tipo:** técnica (aplica decisiones de diseño ya tomadas: 0012 §3 y las provisionales P97–P104)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/texto-v0-etapa3` hasta que Breogán la integre)

## Contexto

La etapa 2 (ADR 0028) hizo votar a la asamblea. Roi la jugó y pidió una lista de arreglos (`docs/diseno/asamblea-datos.md` §10.7, P97–P104). Iria respondió sobre las causas de muerte infantil (`sociedad-y-demografia.md` §4.4) y sobre el nombre de los padres (`pueblos-y-onomastica.md` §4.6). La comida mínima no entra en esta etapa.

## Decisión

1. **P98 · Frases agrupadas.** Si tres casas o más dan la misma frase, se dice una vez encima de las casas: «Las nueve casas: «…»» si son todas, o «Cinco casas (Aio, Bloena, …): «…»» si no. Debajo, cada casa con su postura y sus frases no agrupadas. La línea de cifras (apoyo y umbrales) solo sale en la vista de pruebas, `galsim_texto --pruebas`, que además enseña el resultado exacto del sondeo.
2. **P100 · La rebaja en palabras.** Cada opción con `rebaja` lleva su `texto_rebaja` en `data/asamblea.json` (20 textos, propuestos por Antía en la línea de los de Roi; revisados por Iria el 16-12, que cambió las medidas modernas por lunas y jornadas; commit 9460eba). El cargador y `validar_datos.py` lo exigen si hay rebaja y lo rechazan si no la hay. El resultado se dice «SALE, PERO A MEDIAS: la mitad de los brazos a las cabañas y la otra mitad al campo.», y las normas aprobadas y `mis-ordenes` usan el mismo texto.
3. **P102 · Cabeza de casa según 0012 §3**, en las casas provisionales y en este orden (a igual fecha de nacimiento, el número más bajo):
   1. el hombre de más edad, con 16 años o más, que no tenga en la casa a su padre ni a su madre vivos (la generación mayor);
   2. si no lo hay, la mujer de más edad de esa generación (normalmente la viuda), mientras la agenda la cuente como brazo (`brazos_fuerza_minima`);
   3. si ella ya no puede trabajar, el miembro de más edad con pareja viva (el hijo o la hija casados);
   4. si no, quien tenga más edad, con 16 años o más.
   - **Medido** con `galsim_assembly_criteria --semillas 200`: **12,4 % de casas encabezadas por mujeres** (875 de 7078 casas en las cuatro asambleas del primer año), dentro del 10–30 % de 0012.
4. **P103 · Confianza de la casa, carácter de la persona.** La confianza se sigue escribiendo en todos los miembros y la hereda quien encabece después. El carácter (atrevimiento y generosidad) es de cada persona: se sortea con su flujo (el mismo de la etapa 2 y en el mismo orden: atrevimiento, generosidad, confianza) la primera vez que esa persona encabeza una casa, y lo conserva. La partida guardada añade al final del bloque de la asamblea la lista de quién tiene carácter propio. **Compatibilidad:** un bloque de la etapa 2 (sin esa lista) carga y da a todos los conocidos el carácter de su casa, como antes; el bloque vacío no cambia, así que el formato sigue en 6 y las partidas sin asamblea no cambian. Prueba: guardar sin la lista y cargar; una lista con un número desconocido se rechaza.
5. **P99 · Lo que te dicen depende de cuánto te escuchan** (solo interfaz; el núcleo sigue exacto y la prueba «la votación es la que dijo el sondeo» sigue igual). En el sondeo: con «bastante» o «mucho», postura y razones; con «poco», solo la postura; por debajo, «no te lo dice» (y tampoco se enseña cuánta confianza perdería). El resultado probable se da en tres palabras, igual en `sondear` que en `proponer`:
   - las casas calladas cuentan como si no se decidieran, más o menos la mitad de su peso;
   - **«Saldrá»** si aun en el peor caso pasa del umbral;
   - **«Pinta mal»** si aun en el mejor caso no llega al umbral negativo, o si no puede pasar tal cual y la opción no tiene rebaja (se aplazaría);
   - **«Va justo»** en los demás casos (puede salir tal cual, a medias o no salir).
   - Después de votar, todo se sabe: el parte de la asamblea enseña la postura y las frases de todas las casas, agrupadas.
6. **P97 · Criterios nuevos en `galsim_assembly_criteria`:** sale tal cual 40–65 %, sale de alguna forma 70–92 %, se aplaza o no sale 8–30 %, insistir siempre ≥ 80 % y casas encabezadas por mujeres 10–30 %; con `--comprobar`, cualquiera de esos que falle da código 1. El de **variedad por opción** (como mucho 1 de cada 3 opciones con el mismo resultado en el 90 % de las semillas) se mide y se lista opción por opción, pero sale como **«PENDIENTE de la comida»** y no hace fallar `--comprobar`: no se arregla con números (Roi, §10.1) y marcarlo como fallo duro dejaría la herramienta en rojo hasta que exista la comida, lo que enseña menos que tenerlo aparte. Cuento **28 opciones** (todas las que no son la de por defecto; Roi contaba 30).
7. **P104 · Causa de la muerte de un niño, como la contaría la gente.** Datos nuevos `data/causas_muerte.json` (esquema `causa_muerte`), con cargador `load_death_causes` (`sim/include/galsim/death_causes.hpp`) y su gemelo `check_death_causes` en `validar_datos.py`. Causas `al_nacer` (sin frase: el parte ya dice «a los N días de nacer»), `fiebres`, `diarreas`, `pecho` y `desconocida`; reglas por edad en días y estación cuyas causas se suman: fiebres siempre desde los 28 días (Iria), diarreas en el destete (1–5 años, como la tabla de Roi) y en verano, mal de pecho en invierno; hasta los 15 años cumplidos. Se sortea con pesos iguales (equilibrio: no hay proporciones) y un **flujo propio por persona** (etiqueta `DTHC`): no tiene estado, no cambia el azar de nadie ni la huella. Solo para la muerte de fondo; la de parto sigue diciendo «al dar a luz». Fuente nueva `biblia_muerte_infantil` en `fuentes.json` (sin verificar, para Iria). Pruebas: la tabla de Iria por edad y estación, fiebres siempre posibles, rechazos del cargador, determinismo, robustez con el archivo corrompido.
8. **Nombres (Iria, §4.6).** Al nombrar a un recién nacido se excluye el nombre de su progenitor del mismo sexo, vivo o muerto, con la misma prioridad que el del hermano vivo: solo se levanta si no queda ningún nombre libre de esa época y sexo. Prueba: en 40 años de un castro de 120 personas, ninguna hija se llama como su madre ni ningún hijo como su padre.
   - **Huellas de oro (cambio a propósito: solo cambian los nombres que se sortean, y el estado de los nombres entra en la huella):** castro con demografía de fondo `0x580FCEDB69F5C40A` → `0x723A8AF20AD760A9`; fundación de Castrolandín `0x2B49EE7E40085D55` → `0x95B6F5A97D3285D3`; fundación con la agenda apagada (`test_agenda.cpp`) `0x7AD18DF97C56129C` → `0x679AD7EC666082AA`. Las de los castros sin nombres y la de dos asentamientos no cambian.
9. **P101.** La frase de confianza a favor pasa a «Me fío de tu juicio.» (datos).
10. **Detalles de Breogán.** «(y 1 hila mientras tanto)» en singular. Cada asamblea sale en el parte aunque no lleves nada: «No llevaste ninguna propuesta: la asamblea sigue con lo de siempre.»
11. **§7.5 · Lo que cambió.** Desde el segundo parte, la tabla de «Hoy en Castrolandín» se sustituye por una línea con lo que cambió desde el parte anterior («ahora sí: Segar y trillar, Recolectar; ya no: Sembrar y escardar.»). Comando nuevo `hoy` para la tabla entera; `parte` la vuelve a enseñar entera.

## Lo que no entra

- **Guardar y cargar desde el juego** (criterio 7.1.2): no da tiempo con calidad en esta etapa. El núcleo ya guarda y carga a mitad de partida (también con propuestas pendientes); falta el comando y guardar con la partida las órdenes grabadas para que `--repetir` siga valiendo.
- La comida mínima (§3.7 de «Un año»).
- La interfaz C no cambia (`GALSIM_API_VERSION` sigue en 1): el `texto_rebaja` y la causa contada no se exponen todavía.

## Consecuencias

- La asamblea se lee mejor: menos frases repetidas, rebajas en palabras y un sondeo que ya no es gratis cuando la confianza baja.
- La regla del cabeza cumple 0012 §3 y su métrica está dentro de objetivo. Las casas de una sola generación con viuda incapaz de trabajar pasan al hijo o la hija casados; ceder la casa por decisión propia llegará con las personas.
- La variedad por opción sigue sin cumplirse (18 de 28 opciones con resultado fijo); es lo esperado hasta que exista la comida.
