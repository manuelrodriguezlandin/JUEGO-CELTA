# 0026 · Agenda diaria por franjas en el núcleo

- **Tipo:** técnica (el diseño es la provisional P38 de Roi)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/un-ano-en-castrolandin` hasta que Breogán la integre; si el número choca con otra decisión, se renumera al integrar)

## Contexto

«Un año en Castrolandín» (`docs/diseno/un-ano-en-castrolandin.md` §3.5–§3.6 y §4.2) y la primera persona (`docs/diseno/primera-persona.md` §4) necesitan saber qué hace y dónde está cada persona en cada franja del día: el prototipo de texto lo cuenta, Unreal lo dibuja (animación por código de actividad) y el sonido lo hace sonar (actividad y lugar). Todavía no existen las casas (0012), las horas de trabajo, los campos ni el tiempo atmosférico de H1.5, así que la agenda tiene que funcionar ya con lo que hay y dejar sitio a lo que llegará.

## Decisión

1. **Datos en `data/actividades.json`** (esquema `agenda`): las 3 franjas con sus minutos por mes, los 7 lugares, las 13 actividades con códigos fijos (solo se añaden al final), sus variantes (lugar y cuándo: tarea de `calendario.json` o meses), tendencia por niña, niño, mujer y hombre (0008: peso, nunca 0), fuerza o destreza, ruido, las combinaciones (hilar al 50 %), las tareas fijas de cada casa y del castro, las 4 fiestas de 0015 §6 (la del fin de la siega se deduce del último día del último mes de `siega_invierno` en `calendario.json`), la curva de capacidad por edad de `trabajo-tiempos-y-rendimientos.md` §8.2 y 11 parámetros con nombre. Cargador `load_agenda(ruta, farming)` y reglas gemelas en `tools/validar_datos.py` (`AGENDA_PARAMETERS`).
2. **Sistema `AgendaSystem`** (`sim/include/galsim/agenda.hpp`). Cada día, después de la demografía y los nombres, planifica a cada persona viva con casa, por este orden: tareas fijas (pastoreo por turnos de casas del castro, una persona todo el día por cada 6 casas; molienda, cuidado de los niños pequeños, agua y leña y cocina por casa), sorteadas en la casa con peso (costumbre × capacidad)², sin dárselas a quien tenga menos de 0,3 de capacidad si en la casa hay alguien que llegue (P75); las fiestas (todos se reúnen en todas las franjas, salvo las tareas que la fiesta `mantiene`, hoy el pastoreo, y sin actividades secundarias; P78); el resto de franjas de día, entre las actividades de temporada y el descanso; la velada, solo cerca de casa; la actividad secundaria si la tendencia por la capacidad llega al umbral; y los menores de 6 años descansan donde esté su madre si está cerca de casa. Restricciones: final del embarazo y puerperio (sin fuerza ni lejos de casa) y bebé de menos de un año (solo cerca de casa).
3. **Casas provisionales.** Hasta que las casas de 0012 lleguen al núcleo, la «casa» de la agenda es la familia: la pareja con sus hijos solteros; con 0012 §2, una pareja sin hijos de ninguno de los dos en el castro vive con los padres de él (o de ella), una persona mayor (60 años o más) sin pareja viva en el castro, o una pareja en la que los dos llegan a esa edad (P76), con el hijo adulto mayor de cualquiera de los dos, y una persona soltera sin padres en el castro con su hermano mayor. Un huérfano menor sin nadie de esos vive con el pariente adulto más cercano del castro (parentesco de `kinship.hpp`: menos generaciones hasta el antepasado común, luego el lazo más parejo, luego el id menor) y, si no tiene ninguno, con la familia con más adultos del castro (P82). Sin estas uniones salían 16 casas para 41 personas en Alto do Castro y la mitad de los hombres solos molían cada mañana.
4. **Salida pura.** La agenda no cambia nada del resto de la simulación ni gasta su azar (flujos propios con la etiqueta `AGND`, por propósito, asentamiento o persona y día). Una prueba lo comprueba: con la agenda apagada, la partida de la fundación da la huella de antes.
5. **Encendida solo donde hace falta.** El sistema se registra siempre en los mundos de castro, pero apagado (`CastroOptions::agenda`, `--agenda` en la línea de comandos). La fundación la enciende el día de la salida (`FoundingOptions::agenda`, encendida por defecto; la línea de comandos solo la enciende con `--agenda`, para que los informes por lotes no paguen su coste). Un sistema apagado no tiene estado y queda fuera de la huella (`System::has_state`), así que **las huellas de oro de castro no cambian**; la de la fundación cambia a propósito (solo por el estado de la agenda).
6. **Solo el plan de hoy.** Se guarda y entra en la huella el plan del día (9 bytes por persona). No hay histórico: el prototipo y Unreal lo leen cada día. Si hace falta el de días pasados (crónica, «qué hizo ayer»), se guardará un anillo de días o se leerá de los partes de franja de la primera persona.
7. **Sin reloj dentro del día.** El núcleo avanza días enteros. La interfaz C da, con cada franja, su duración hoy (`minutes`); el motor lleva el reloj del día y decide en qué franja está.
8. **Partidas guardadas.** Sin cambio de formato. Una partida puede no traer los últimos sistemas si en el mundo de destino no tienen estado (`World::load`): las partidas de castro anteriores a la agenda siguen cargando.
9. **Interfaz C** (solo se añade; `GALSIM_API_VERSION` sigue en 1): `galsim_world_agenda` (persona y franja → actividad, lugar, secundaria y minutos), `galsim_world_set_agenda` y `galsim_world_agenda_label` (identificador de un código), con `galsim_agenda_entry` de 24 bytes fijado en `c_api_smoke`.
10. **Demografía:** `DemographySystem::days_to_birth`, consulta de solo lectura para el embarazo.
11. **Turnos y tareas fijas (P73–P80).** La molienda y el agua y leña tocan cada día con probabilidad «personas de la casa ÷ 5» (`personas_por_turno`, como mucho 1; sorteo entero, sin coma flotante). El cuidado de los niños se decide después de la molienda y no hace falta si alguien de la casa de 8 años o más (`edad_cuida_ninos`) ya está en casa o en la croa en esa franja. El pastoreo va por turnos de casas (vecera): cada día les toca a las siguientes casas en orden y, si en una nadie puede, pasa a la siguiente. El primer año de un castro (`dias_castro_nuevo`, 365) `construir` tiene una variante de peso 4 en la croa de marzo a junio y en septiembre (`condicion: castro_nuevo`).
12. **Huella de la agenda (QA H1).** Un `hash_mix` por franja: antes se empaquetaban las 3 franjas (3 × 24 bits) en una palabra de 64 bits y la de la mañana se salía. Una prueba de `test_robustness.cpp` cambia solo la actividad de la mañana en una partida guardada y exige otra huella.

**Huella de oro de la fundación:** `0xB91A733BE1C6F2EF` → `0x3CB4B2452B1F7007` (2026-12-16), a propósito, por el punto 12 (cómo se calcula la huella de la agenda), las reglas de los puntos 2, 3 y 11 y el calendario de Iria (arado también en abril, escarda desde abril, haba y guisante con la cebada de primavera, reparación de casas también en abril). Solo cambia el estado de la agenda: con ella apagada la fundación sigue dando `0x7AD18DF97C56129C` y las 3 huellas de castro no cambian.

## Motivo

- Datos fuera del código, con certeza: Roi e Iria ajustan pesos, meses y fiestas sin programar.
- Sorteo ponderado por costumbre y capacidad: respeta 0008 (la costumbre pesa, no prohíbe) y 0015 §5 y §7 (fuerza y destreza por edad; la fuerza persona a persona llegará con los rasgos).
- Apagada por defecto y fuera de la huella: no rompe las 3 huellas de castro ni las partidas guardadas, y no cuesta nada en las partidas por lotes de los informes.

## Coste

Medido en `release` con GCC (este entorno, 4 núcleos): castro de 150 personas, 50 años: 8,7 ms sin agenda y 973 ms con ella, unos 53 µs por día simulado con unas 200 personas vivas (0,27 µs por persona y día) después de quitar los recorridos lineales y las reservas de memoria por sorteo. Con las reglas de la revisión (puntos 3 y 11) sube a unos 1,28 s (unos 70 µs por día, 0,35 µs por persona y día); la regla de los huérfanos pesa unos 100 ms (el parentesco se calcula como mucho una vez al día por adulto y solo si hay un huérfano solo). Para Unreal (un día por segundo o menos) no se nota. Para siglos con muchos castros no vale: la agenda se encenderá solo en los asentamientos con detalle (niveles de detalle de la visión) y las partidas por lotes la dejan apagada.

## Límites conocidos (para Roi)

- **La agenda dice lo que se ve, no cuánto se trabaja (P81).** Una franja con `moler` significa que a esa persona se la ve moliendo esa mañana, no que muela 4 o 5 horas: una molienda de 2–3 h ocupa una franja de 4–5 h. Las horas de trabajo de H1.5 salen del sistema de trabajo (`trabajo.json`), nunca de contar franjas.
- **Casas de solo hombres.** Con las casas provisionales, una cuarta parte de las veladas de los hombres de 16 a 59 años son de casas sin mujer (viudos, hermanos que viven juntos); en ellas cocinan el 62 % de las veladas y muelen el 15 % de las mañanas. En casas con esposa o madre, el 8 % y el 4 %. Se arregla con las casas de 0012 o con una regla de «comer en casa de un pariente», que es de diseño.
- No hay enfermedad (no existe el sistema de salud), ni días de lluvia (no existe el generador del tiempo), ni asambleas, ni obras reales: `construir` solo dice dónde se trabaja.
- `fuera` está reservado: ninguna regla lo usa todavía.

## Deuda técnica (QA H4 y H5, sin arreglar a propósito)

- **H4:** el bucle de asentamientos recorre a todos los vivos y a todas las familias por cada castro (O(castros × personas)). Con 2 castros no se nota; antes del mapa grande hay que agrupar residentes y familias por asentamiento en una sola pasada.
- **H5:** la agenda se enciende para todo el mundo o para nadie. Antes del mapa grande hace falta un interruptor por asentamiento (agenda solo donde hay detalle, de acuerdo con los niveles de detalle de la visión).

## Alternativas descartadas

- **Calcular la agenda bajo demanda, sin estado:** no deja sitio a los partes de franja de la primera persona («lo que hizo» sustituye a lo planeado) ni a las casas, que tendrán estado.
- **Agenda solo en la fundación, sin registrarla en el castro:** las partidas de la fundación ya no cargarían en `setup_castro(mundo, 0, datos)` ni en `galsim_world_create_castro(…, 0, …)`, que es el contrato actual.
- **Encendida siempre:** cambia las 3 huellas de castro y multiplica por 100 el coste de las partidas por lotes.
