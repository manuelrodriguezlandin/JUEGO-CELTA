# 0016 · Ronda 5: Alto do Castro y crisis

- **Fecha:** 2026-12-15
- **Tipo:** diseño (respuestas del director a la ronda 5, preguntas B1–B5 de `docs/informes/preguntas.html`)
- **Estado:** aceptada

## Contexto

La ronda se planteó el 10-12. Sus bases son:
- **ADR 0009:** la partida empieza con la llegada a Castrolandín de un grupo de Alto do Castro.
- **`docs/historia/04-hierro-castreno/crisis-demograficas.md`:** malas cosechas, hambre, epidemias y violencia, con la frecuencia de las analogías.
- **`tiempo-anual-y-cosechas.md`:** el tiempo de cada año y su efecto en los cultivos.

Ya estaba decidido que las crisis se calibran con esas frecuencias y que la dificultad las suaviza (0004, 0008 §2).

## Decisión

1. **Población (B1, opción c).**
   - Castrolandín empieza con unas 28 personas y en Alto do Castro quedan unas 42: 70 en total.
   - Es la estimación de Parcero (2000: 92), «tal vez no más de 60 ó 70 individuos».
   - Sustituye a las «unas 40 personas» de 0009; el rango que eligió el director (25–60) se mantiene.
   - Ya era el valor por defecto de la partida de la fundación (`--alto 70 --grupo 28`), así que no cambia nada en la simulación.
2. **Malas cosechas (B2, opción c).**
   - Salen del tiempo de cada año (lluvia, heladas, sequía) actuando sobre cada cultivo, con el modelo de `tiempo-anual-y-cosechas.md`.
   - Además hay unos **«años terribles» raros**, sorteados aparte.
   - Se calibra con las analogías: una escasez cada 5–7 años y una mala cosecha grave cada 10–25.
   - El jugador se protege variando los cultivos y guardando reservas.
3. **Hambre (B3, opción b).**
   - Mata según lo que come cada persona: las reservas de su casa, el reparto, la ayuda de parientes y vecinos y los recursos de emergencia, como la bellota.
   - Objetivo de calibración, de las crisis gallegas modernas: en el año malo las muertes suben entre un 30 % y un 150 %, sobre todo entre niños pequeños y viejos, y bajan las bodas y los nacimientos.
4. **Epidemias (B4).** El director pide más que la opción b: las epidemias se generan **por causas reales** y se transmiten **como dice la ciencia**, lo más realista posible. En la práctica:
   - **Cada enfermedad tiene su causa** y sus condiciones. Por ejemplo:
     - agua o comida contaminadas;
     - hacinamiento y frío;
     - contagio del ganado (zoonosis);
     - insectos;
     - la llegada de alguien enfermo.
   - **Cada enfermedad se contagia por su vía:** respiratoria, fecal-oral, por contacto o por vectores. Tiene su incubación, su duración, su gravedad por edad y estado de nutrición y la inmunidad que deja.
   - **Pasa por los contactos reales** de la simulación: convivir en la misma casa, visitas, parejas de otros castros, intercambio y trabajo en común. Por eso una epidemia puede ir de Alto do Castro a Castrolandín.
   - **Solo las enfermedades plausibles hacia el 300 a. C.:** nada de viruela, sarampión, peste ni cólera, como ya decía `crisis-demograficas.md`. Para cada enfermedad, el códice dice qué está documentado (paleopatología y ADN antiguo de patógenos) y qué es reconstrucción.
5. **Violencia (B5, opción b).**
   - Sale del sistema de conflictos con los vecinos: robos de ganado, incursiones y venganzas.
   - Cada muerte violenta tiene causas que se pueden seguir en el registro de sucesos.

## Alternativas descartadas

- Alto do Castro con 30 personas, o 100 en total como licencia.
- Malas cosechas, hambre o epidemias como sorteos o multiplicadores sin causa.
- Dejar la violencia fuera del prototipo hasta la fase de guerra.

## Consecuencias

- **Investigación nueva (B4):**
  - qué enfermedades infecciosas son plausibles en el Noroeste de la Edad del Hierro (paleopatología y ADN antiguo de patógenos en la Península);
  - cómo se transmite cada una y con qué estacionalidad;
  - cómo se modela una epidemia persona a persona: modelos epidemiológicos por compartimentos, como el SEIR (susceptibles, expuestos, infectados, recuperados), aplicados a cada persona.
  - Va antes del diseño de salud (H1.1 y H1.3).
- **Preguntas que se desbloquean:**
  - Las cinco del «Tiempo de cada año» se plantean ya, porque dependían de que B2 fuera la b o la c.
  - La de los años fríos de origen volcánico queda en parte respondida: los «años terribles» al azar existen. Falta decidir si, además, los años fríos con fecha (como el 43–42 a. C.) son sucesos del director de eventos.
- **Hambre:** necesita el sistema de comida por casa y por persona (H1.5). Hasta entonces, la demografía de fondo sigue sin crisis.
- **Violencia:** necesita el sistema de conflictos (H1.6), junto con el robo de ganado (pregunta 5 del ganado, aún pendiente).
