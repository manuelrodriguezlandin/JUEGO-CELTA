# 0018 · Relaciones: parejas, cooperación, disputas y huérfanos; el gestor puede influir

- **Fecha:** 2026-12-15
- **Tipo:** diseño (respuestas del director a las preguntas D1–D9 de `docs/informes/preguntas.html`), con reglas que se aplican ya en la demografía
- **Estado:** aceptada

## Contexto

Las bases son tres documentos de `docs/historia/04-hierro-castreno/`, revisados entre el 12 y el 14-12:
- **`parentesco-y-parejas.md`:** a 100 años de la partida de la fundación salían un 12 % de parejas de primos hermanos, un 3–4 % de tío o tía con sobrina o sobrino y un 8 % de parejas en las que el hombre era 20 años o más mayor.
- **`cooperacion-y-conflicto.md`:** no hay datos directos sobre quién mandaba ni cómo se resolvían las disputas. Hay analogías de las aldeas gallegas y portuguesas de los ss. XIX–XX y el modelo segmentario de Sastre frente a la «sociedad de casas».
- **`residencia-y-herencia.md`:** los huérfanos eran lo único que quedaba sin confirmar de 0012.

## Decisión

1. **Parientes de sangre (D1, «impedir por lo general»).**
   - **Siempre impedido:** línea directa, hermanos y medio hermanos (como hasta ahora) y, además, tío o tía con sobrina o sobrino.
   - **Impedido salvo último recurso:** primos hermanos y tío abuelo o tía abuela con sobrina o sobrino nieto (el mismo grado de sangre). Solo se emparejan si no hay ningún otro candidato posible.
   - **Choque con la historia:** el ADN antiguo da en torno a un 3 % de nacidos de padres primos o más cercanos, cifra leída solo en extractos y sin verificar. Con esta regla salen muchos menos (medido abajo). El códice lo explica como licencia: la regla es del juego, y la costumbre real del Noroeste se desconoce.
2. **Parientes políticos y criados en la misma casa (D2, opción b).**
   - **Impedido:**
     - padrastro o madrastra con hijastros;
     - suegros con nueras o yernos;
     - aunque la pareja que los unía haya muerto.
   - El apoyo es Gayo I 63 y las dispensas raras de la Galicia del s. XVIII.
   - **Menos probable, pero posible:** hermanastros que se criaron en la misma casa.
3. **Diferencia de edad (D3, opción b).**
   - Un límite blando: si el candidato es demasiado mayor o demasiado joven, la persona espera un año o busca en otro castro.
   - Más tolerante en las segundas uniones de viudas y viudos.
   - Objetivo: un 2 % o menos de parejas con 20 años o más de diferencia.

**Cómo se aplica en la demografía (15-12, medido).**
- Parámetros en `data/demografia.json`: `limite_diferencia_edad` = 20 años, `limite_diferencia_edad_viudos` = 23 y `penalizacion_pareja_hermanastros` = 5 años de más al comparar candidatos.
- El límite de edad es un filtro: quien está fuera no es candidato ese año. Si hay algún candidato sin parentesco pero todos están fuera del límite, ella **espera un año** en vez de recurrir a un primo (así se lee juntos el §1, «solo si no hay ningún otro candidato», y el §3, «espera un año»). Sin esta lectura, el límite de edad empujaba hacia los primos: 2,9 % de nacidos de primos a los 100 años.
- Partida de la fundación (`--alto 70 --grupo 28`), 300 semillas, antes → después:
  - nacidos de primos hermanos: 5,9 % → 0,2 % a 50 años y 12,4 % → 0,4 % a 100 años;
  - nacidos de tío o tía con sobrina o sobrino: 2,0–2,9 % → 0;
  - parejas con 20 años o más de diferencia: 7 % → 1,3–1,4 % (casi todas, segundas uniones);
  - parientes políticos prohibidos: 5–31 casos → 0; hermanastros: 0,5 % → 0,15 % de las parejas;
  - población media de Castrolandín: 79,9 → 78,1 a 50 años y 90,6 → 87,1 a 100;
  - mujeres de 30 años que nunca tuvieron pareja: 3,4 % → 4,4 %; parejas en que ella es mayor: 20 % → 27 % (la investigación da 15–40 %).
- El criterio H1.4 se sigue cumpliendo (100 de 100 partidas estables, 8 de 8 medidas, 0 casos absurdos).
4. **Quién decide (D4, opción b, con un matiz del director).**
   - Decide una asamblea de cabezas de casa en la que pesan la edad y el prestigio, sin jefe hereditario.
   - El jugador es una voz con mucho peso, y abusar de ella cuesta opinión.
   - **Matiz del director:** una casa puede tener más autoridad que otra, pero todas se tienen en cuenta.
   - El cabeza de casa ya está decidido en 0012.
5. **Obras comunes (D5, opción b).**
   - La asamblea acuerda la obra.
   - Cada casa aporta su parte según sus adultos.
   - Se trabaja en temporada baja y se celebra un banquete al terminar.
6. **Ayuda mutua (D6, opción c).**
   - Intercambio de jornadas entre casas, con la cuenta guardada: es la *roga* o *axuda* de la Galicia de 1909, como analogía.
   - Ayuda a quien no puede trabajar.
   - Además, turnos de pastoreo según el número de animales de cada casa.
7. **Disputas (D7, opción b).**
   - Se resuelven por una escala: arreglo entre casas, mediación, compensación, exclusión, represalia y, al final, que un grupo se vaya.
   - La pena de muerte que cita Estrabón queda solo en el códice.
8. **Banquetes y prestigio (D8, opción b).**
   - Hay banquetes familiares y comunitarios en el calendario.
   - El asiento va por edad, y quien convida gana un prestigio modesto.
   - El banquete de élite queda para el sur en la fase final.
9. **Huérfanos (D9: «todas las opciones se tienen en cuenta; se abre un árbol de decisión»).**
   - Sustituye a la regla provisional de 0012 §5. No hay una regla única.
   - Según la situación, la familia y la comunidad eligen entre las tres salidas:
     - el pariente más cercano que encabece una casa;
     - el cuidado de la comunidad;
     - lo que decida la familia, como con la herencia.
   - **Lo que pesa en la elección:**
     - quién vive y quién puede;
     - qué casa tiene sitio y comida;
     - las relaciones y la memoria de cada persona;
     - la costumbre del castro.
   - El reparto de la casa de los padres se decide igual.
10. **Principio general: el gestor ve estas situaciones y puede influir.**
    - Cuando el jugador hace de organizador, el juego le presenta estas situaciones (un huérfano, una disputa, una obra común, una pareja que la familia no aprueba, una herencia).
    - El jugador puede influir en lo que ocurre: con su voz en la asamblea, con propuestas, con ayuda o con presión, y con el coste de opinión que eso tenga.
    - No las decide por decreto: las personas siguen actuando con su autonomía (0012 §6).

## Alternativas descartadas

- Dejar las parejas entre parientes como estaban.
- Que el jugador decida todo lo común o asigne a cada persona.
- Un jefe con autoridad.
- Disputas que solo cambian la opinión.
- Sin banquetes.
- Una única regla para los huérfanos.

## Consecuencias

- **Aplicado ya en la demografía:** puntos 1 a 3, con parámetros nuevos en `data/demografia.json` y la prueba de oro actualizada a propósito. Las cifras medidas antes y después van al diario.
- **Diseño (H1.6):** casa, asamblea con autoridad desigual entre casas, cuentas de ayuda mutua, turnos de pastoreo, escala de disputas, banquetes y el árbol de decisión de los huérfanos. Todo entrará en `docs/diseno/personas.md` y en un documento de relaciones y comunidad.
- **Interfaz:** el organizador necesita un sitio donde le lleguen estas situaciones (avisos con su contexto y sus opciones de influencia), sin convertirlas en un menú de órdenes.
- **Códice:** la regla de los primos como licencia frente al ADN antiguo, y la ayuda mutua y los banquetes como [RECONSTRUCCIÓN] por analogía.
