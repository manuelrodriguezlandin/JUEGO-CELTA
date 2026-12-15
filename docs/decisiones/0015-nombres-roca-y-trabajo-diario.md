# 0015 · Nombres repetidos, roca del cerro y trabajo diario

- **Fecha:** 2026-12-15
- **Tipo:** diseño (respuestas del director a las preguntas E1–E9 de `docs/informes/preguntas.html`) y un permiso de red
- **Estado:** aceptada

## Contexto

Las preguntas salen de tres investigaciones:
- **E1 · Homónimos.** Con 46 nombres verificados, en un castro de 40 mujeres los nombres se repiten por fuerza.
- **E2 · Roca del cerro.** La hoja geológica MAGNA 152 del IGME no se podía leer desde la nube.
- **E3–E9 · Trabajo diario (H1.5).** Base: `docs/historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md`, con dos revisiones. No hay medidas de tiempos de trabajo del Hierro del noroeste. Todas las cifras salen de analogías y son de equilibrio.

## Decisión

1. **Homónimos (E1, opción c): las dos cosas.**
   - **Nombre del padre cuando haga falta.** Cuando dos personas se llamen igual, el juego añade el nombre del padre («Camalus, el de Reburrus»), o el de la madre si no hay padre conocido. Es el uso de las inscripciones del Noroeste, documentado en época romana; antes de Roma es [RECONSTRUCCIÓN].
   - **Cuatro nombres femeninos reconstruidos:** *Camala*, *Cloutia*, *Toutona* y *Medama* (lista C de `pueblos-y-onomastica.md` §4.5).
     - Se forman en *-a* a partir de un masculino documentado en *-us*, como en los pares atestiguados *Boutius/Boutia* y *Reburrus/Reburra*.
     - El códice los marca como reconstruidos.
2. **Roca del cerro (E2, opción a).** Se permite al entorno de la nube leer el IGME (`info.igme.es` y `mapas.igme.es`). **Aplicado el 15-12.** Siguiente paso: leer la hoja MAGNA 152 y cambiar la piedra provisional de los renders por la roca real.
3. **Unidad del trabajo (E3, opción a).** Horas de cada persona, con rendimientos por hora o por superficie.
4. **Varias tareas a la vez (E4).** El director va más allá de las opciones: **se puede combinar cualquier tarea con otra**, pero la combinación tiene un coste.
   - El coste depende de la **experiencia** de la persona en esas tareas. Una hilandera experta casi no pierde rendimiento mientras guarda el ganado; una aprendiza pierde mucho.
   - También depende de los **materiales** y herramientas, y del **estado** de la persona: cansancio, salud, embarazo, hambre y ánimo.
   - Propuesta del estudio para el diseño: el coste crece cuanto más se disputen las dos tareas las manos, la atención o el sitio. Algunas combinaciones resultan imposibles en la práctica (arar y cavar a la vez).
5. **Capacidad de trabajo (E5, opción b).**
   - Fuerza y destreza por separado.
   - Modificadores de salud, embarazo y crianza, hambre y maestría.
   - Un anciano sigue siendo buen tejedor y un adolescente ya siega.
6. **Días sin trabajo (E6: «a y b», que equivale a la b).** Los de mal tiempo, enfermedad y unas pocas fiestas del ciclo agrario: fin de la siega, matanza y solsticios. Las fiestas son [RECONSTRUCCIÓN] en el códice.
7. **Sexo y fuerza (E7, opción c, en palabras del director: «las mujeres por lo general menos fuertes, pero puede haber mujeres más fuertes»).**
   - Cada persona tiene su fuerza. La media es algo menor en las mujeres, con mucho solapamiento: hay mujeres más fuertes que muchos hombres.
   - Solo afecta a las tareas de fuerza: arar, cavar, cantería y acarreo.
   - El reparto de tareas por sexo sigue siendo una costumbre del castro (ADR 0008), no una capacidad.
8. **Cuánto trabaja cada casa (E8, opción b).** Lo que necesita: más días con más bocas por trabajador, la regla de Chayanov. El cansancio y la salud ponen el límite.
9. **Esfuerzo extra (E9, opción b).** El organizador puede pedir más esfuerzo durante un tiempo (la siega, una obra común), a costa del ánimo y con más cansancio.

## Consecuencias

- **Datos:** se pueden llevar a `data/` todas las cifras de trabajo de la investigación, con un esquema nuevo de tareas, su cargador en el núcleo y sus reglas en `validar_datos.py`. Ya no dependen de ninguna pregunta.
- **Diseño:** el documento de trabajo y alimentación (H1.5) recoge estas reglas, sobre todo el coste de combinar tareas (punto 4), que es nuevo y hay que concretar.
- **Nombres:** los cuatro femeninos reconstruidos cambian la huella de la lista de nombres y la prueba de oro; las partidas guardadas con la lista anterior se rechazan, como ya estaba previsto. El nombre del padre es cosa de la presentación (interfaz, informes y crónica), no del núcleo.
- **Códice:** el nombre del padre antes de Roma, los femeninos reconstruidos y las fiestas agrarias, como [RECONSTRUCCIÓN].
