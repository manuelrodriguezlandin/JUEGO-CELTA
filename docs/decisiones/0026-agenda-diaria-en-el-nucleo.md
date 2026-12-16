# 0026 · Agenda diaria por franjas en el núcleo

- **Tipo:** técnica (el diseño es la provisional P38 de Roi)
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/un-ano-en-castrolandin` hasta que Breogán la integre; si el número choca con otra decisión, se renumera al integrar)

## Contexto

«Un año en Castrolandín» (`docs/diseno/un-ano-en-castrolandin.md` §3.5–§3.6 y §4.2) y la primera persona (`docs/diseno/primera-persona.md` §4) necesitan saber qué hace y dónde está cada persona en cada franja del día: el prototipo de texto lo cuenta, Unreal lo dibuja (animación por código de actividad) y el sonido lo hace sonar (actividad y lugar). Todavía no existen las casas (0012), las horas de trabajo, los campos ni el tiempo atmosférico de H1.5, así que la agenda tiene que funcionar ya con lo que hay y dejar sitio a lo que llegará.

## Decisión

1. **Datos en `data/actividades.json`** (esquema `agenda`): las 3 franjas con sus minutos por mes, los 7 lugares, las 13 actividades con códigos fijos (solo se añaden al final), sus variantes (lugar y cuándo: tarea de `calendario.json` o meses), tendencia por niña, niño, mujer y hombre (0008: peso, nunca 0), fuerza o destreza, ruido, las combinaciones (hilar al 50 %), las tareas fijas de cada casa y del castro, las 4 fiestas de 0015 §6, la curva de capacidad por edad de `trabajo-tiempos-y-rendimientos.md` §8.2 y 7 parámetros con nombre. Cargador `load_agenda(ruta, farming)` y reglas gemelas en `tools/validar_datos.py` (`AGENDA_PARAMETERS`).
2. **Sistema `AgendaSystem`** (`sim/include/galsim/agenda.hpp`). Cada día, después de la demografía y los nombres, planifica a cada persona viva con casa, por este orden: fiestas; tareas fijas (pastoreo por turnos del castro, una persona todo el día por cada 6 casas; molienda, agua y leña, cuidado de los niños pequeños y cocina por casa), sorteadas en la casa o el castro con peso costumbre × capacidad; el resto de franjas de día, entre las actividades de temporada y el descanso; la velada, solo cerca de casa; la actividad secundaria si la tendencia por la capacidad llega al umbral; y los menores de 6 años descansan donde esté su madre si está cerca de casa. Restricciones: final del embarazo y puerperio (sin fuerza ni lejos de casa) y bebé de menos de un año (solo cerca de casa).
3. **Casas provisionales.** Hasta que las casas de 0012 lleguen al núcleo, la «casa» de la agenda es la familia: la pareja con sus hijos solteros; con 0012 §2, una pareja sin hijos propios vive con los padres de él (o de ella), una persona mayor sin pareja (60 años o más) con su hijo adulto mayor y una persona soltera sin padres en el castro con su hermano mayor. Sin estas uniones salían 16 casas para 41 personas en Alto do Castro y la mitad de los hombres solos molían cada mañana.
4. **Salida pura.** La agenda no cambia nada del resto de la simulación ni gasta su azar (flujos propios con la etiqueta `AGND`, por propósito, asentamiento o persona y día). Una prueba lo comprueba: con la agenda apagada, la partida de la fundación da la huella de antes.
5. **Encendida solo donde hace falta.** El sistema se registra siempre en los mundos de castro, pero apagado (`CastroOptions::agenda`, `--agenda` en la línea de comandos). La fundación la enciende el día de la salida (`FoundingOptions::agenda`, encendida por defecto; la línea de comandos solo la enciende con `--agenda`, para que los informes por lotes no paguen su coste). Un sistema apagado no tiene estado y queda fuera de la huella (`System::has_state`), así que **las huellas de oro de castro no cambian**; la de la fundación cambia a propósito (solo por el estado de la agenda).
6. **Solo el plan de hoy.** Se guarda y entra en la huella el plan del día (9 bytes por persona). No hay histórico: el prototipo y Unreal lo leen cada día. Si hace falta el de días pasados (crónica, «qué hizo ayer»), se guardará un anillo de días o se leerá de los partes de franja de la primera persona.
7. **Sin reloj dentro del día.** El núcleo avanza días enteros. La interfaz C da, con cada franja, su duración hoy (`minutes`); el motor lleva el reloj del día y decide en qué franja está.
8. **Partidas guardadas.** Sin cambio de formato. Una partida puede no traer los últimos sistemas si en el mundo de destino no tienen estado (`World::load`): las partidas de castro anteriores a la agenda siguen cargando.
9. **Interfaz C** (solo se añade; `GALSIM_API_VERSION` sigue en 1): `galsim_world_agenda` (persona y franja → actividad, lugar, secundaria y minutos), `galsim_world_set_agenda` y `galsim_world_agenda_label` (identificador de un código), con `galsim_agenda_entry` de 24 bytes fijado en `c_api_smoke`.
10. **Demografía:** `DemographySystem::days_to_birth`, consulta de solo lectura para el embarazo.

## Motivo

- Datos fuera del código, con certeza: Roi e Iria ajustan pesos, meses y fiestas sin programar.
- Sorteo ponderado por costumbre y capacidad: respeta 0008 (la costumbre pesa, no prohíbe) y 0015 §5 y §7 (fuerza y destreza por edad; la fuerza persona a persona llegará con los rasgos).
- Apagada por defecto y fuera de la huella: no rompe las 3 huellas de castro ni las partidas guardadas, y no cuesta nada en las partidas por lotes de los informes.

## Coste

Medido en `release` con GCC (este entorno, 4 núcleos): castro de 150 personas, 50 años: 8,7 ms sin agenda y 973 ms con ella, unos 53 µs por día simulado con unas 200 personas vivas (0,27 µs por persona y día) después de quitar los recorridos lineales y las reservas de memoria por sorteo. Para Unreal (un día por segundo o menos) no se nota. Para siglos con muchos castros no vale: la agenda se encenderá solo en los asentamientos con detalle (niveles de detalle de la visión) y las partidas por lotes la dejan apagada.

## Límites conocidos (para Roi)

- **Las franjas son gruesas:** una molienda de 2–3 h ocupa una franja de 4–5 h. En un año, las mujeres adultas pasan un 36 % de sus franjas de día moliendo y los hombres un 22 % acarreando (§3.8 da un 24 % de las horas en molienda). Las horas de trabajo de H1.5 deben salir del sistema de trabajo (`trabajo.json`), no de contar franjas.
- No hay enfermedad (no existe el sistema de salud), ni días de lluvia (no existe el generador del tiempo), ni asambleas, ni obras reales: `construir` solo dice dónde se trabaja.
- `fuera` está reservado: ninguna regla lo usa todavía.

## Alternativas descartadas

- **Calcular la agenda bajo demanda, sin estado:** no deja sitio a los partes de franja de la primera persona («lo que hizo» sustituye a lo planeado) ni a las casas, que tendrán estado.
- **Agenda solo en la fundación, sin registrarla en el castro:** las partidas de la fundación ya no cargarían en `setup_castro(mundo, 0, datos)` ni en `galsim_world_create_castro(…, 0, …)`, que es el contrato actual.
- **Encendida siempre:** cambia las 3 huellas de castro y multiplica por 100 el coste de las partidas por lotes.
