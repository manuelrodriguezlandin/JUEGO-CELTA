# 0012 · Residencia, cabeza de casa, herencia y viudez; memoria y autonomía de las personas

- **Fecha:** 2026-12-14
- **Tipo:** diseño (respuestas del director a las cinco preguntas de `docs/historia/04-hierro-castreno/residencia-y-herencia.md`) y un dato aplicado
- **Estado:** aceptada (la regla provisional de los huérfanos la sustituye [0018](0018-relaciones-parejas-cooperacion-y-huerfanos.md) §9)

## Contexto

La investigación `residencia-y-herencia.md` (revisada el 12-12-2026) no encontró datos del Hierro sobre dónde vivían las parejas, quién encabezaba la casa ni quién heredaba. El análogo más cercano es la Galicia occidental del s. XVIII (Cotobade, a 20 km de Cuntis). Allí unas tres de cada cinco parejas empezaban viviendo con al menos uno de los padres, casi por igual con los de él y con los de ella; la viuda solía seguir al frente de la casa; y las segundas nupcias de las viudas eran raras. El director respondió las cinco preguntas el 14-12-2026.

## Decisión

1. **Residencia: tendencia suave hacia la familia del hombre (60 % frente a 40 %).**
   - Solo decide cuando no deciden las razones prácticas: padres que cuidar, una casa libre o brazos que faltan (0009 §3).
   - En el códice va como [RECONSTRUCCIÓN], apoyada sobre todo en ADN antiguo de otras regiones, sin verificar.
   - **Aplicado ya:** el parámetro `residencia_con_la_mujer` de `data/demografia.json` pasa de 0,5 a 0,4. Las razones prácticas llegarán con las casas.
2. **Casa propia o con los padres: según la investigación.**
   - La pareja empieza en casa de unos padres si viven y hacen falta brazos o cuidados.
   - Construye la suya cuando hay sitio y brazos, y suele tener ya hijos para entonces.
   - Uno de los hijos suele quedarse con los padres mayores si hay alguno disponible.
   - Objetivos de calibración, de Cotobade: entre el 25 % y el 60 % de las parejas empiezan en casa propia, y entre el 30 % y el 35 % de los mayores de 60 años viven con un hijo casado.
3. **Cabeza de casa.**
   - Es el hombre de la generación mayor hasta su muerte.
   - Después la encabeza su viuda, que vota en la asamblea mientras pueda trabajar o hasta que ceda la casa a un hijo o una hija casados.
   - Objetivo: entre el 10 % y el 30 % de casas encabezadas por mujeres.
   - Completa la pregunta «Quién decide» de cooperación y conflicto, que sigue pendiente en lo demás.
4. **Herencia: variable, sin una regla única.**
   - Cada familia decide según sus circunstancias y según las personas que la forman: su personalidad, sus emociones, sus relaciones y lo que recuerdan (quién cuidó a los padres, quién se fue, quién ofendió a quién).
   - Si en el castro hay una autoridad o un consenso que fija unas reglas (una costumbre aceptada), esas reglas se cumplen. Saltárselas tiene consecuencias sociales.
   - Las formas posibles salen de la investigación:
     - la casa y el rebaño para quien se queda («casa y compañía»);
     - reparto igual;
     - un heredero único;
     - herencia por hijas (lectura de Estrabón para los cántabros).
   - Ninguna es la norma de partida.
   - Las disputas de herencia nacen sobre todo donde no hay un heredero claro o alguien se siente agraviado.
5. **Viudas que vuelven a emparejarse.**
   - **Lo habitual:** la viuda conserva su casa y sus bienes. Si vuelve a emparejarse, lo mejor visto es que se vaya a la casa del nuevo marido, donde él encabeza la casa y pone las reglas.
   - **Él en la casa de ella:**
     - El nuevo marido puede irse a vivir a la casa de la viuda, pero está mal visto: les cuesta opinión social.
     - Ahí no tiene más autoridad que la madre ni que un pariente cercano de sangre. La casa la sigue encabezando ella o ese pariente.
   - **Juntar los bienes:** cuando dos familias se juntan así, pueden juntar también sus bienes (almacén, rebaño, uso de campos) si lo deciden. No es obligatorio.
   - **Huérfanos (provisional):** el director no lo trató. Se aplica la propuesta del estudio, que hay que confirmarle: van con el pariente más cercano que encabece una casa (abuelos, hermano mayor casado, tíos), que guarda la casa hasta que el mayor sea adulto.
6. **Directriz general sobre las personas.** Cada persona tiene emociones y guarda memoria de lo que hizo, de lo que le pasó y de lo que pasó entre otras personas (lo que vio o le contaron). Actúa con autonomía y lo más parecido posible a un ser humano de su época. La simulación debe ser lo más precisa posible. Amplía `docs/diseno/personas.md` §4 y §7.

## Alternativas descartadas

- Residencia sin tendencia (50 %), fuerte hacia el hombre (80/20) o hacia la mujer.
- Casa propia siempre, o casa de tres generaciones con heredero único como norma.
- Casa encabezada siempre por un hombre, o por el adulto de más edad o prestigio.
- Una regla de herencia fija para todo el juego.
- Que el nuevo marido de una viuda se mude a la casa de ella como norma.

## Consecuencias

- **Historia y códice:**
  - La tendencia 60/40 es [RECONSTRUCCIÓN].
  - La desaprobación social del marido que se muda a casa de la viuda es una decisión de diseño. No choca con lo investigado: en la Galicia moderna las viudas rara vez volvían a casarse, entre otras cosas por el riesgo de perder la tutela de los hijos (Rial García y Rey Castelao 2008: 94, sin cotejar por el revisor). Pero tampoco hay una fuente que la documente, así que el códice la presentará como reconstrucción.
- **Diseño:**
  - Hace falta la **casa** como unidad: personas, cabeza, almacén, campos y rebaño.
  - También hacen falta **costumbres** que el castro adopta por autoridad o consenso: herencia, veda de caza (ronda 6, pregunta 5) y otras.
  - Se diseñarán con las relaciones (H1.6) y entrarán en `docs/diseno/personas.md`.
- **Simulación:** con 0,4, cuando la pareja es de dos asentamientos, algo más de mujeres se mudan al del hombre. Cambia a propósito la huella de oro de los dos asentamientos; las del castro y la fundación siguen iguales, porque en sus partidas de prueba ningún sorteo de residencia cae entre 0,4 y 0,5.
- **Fuentes nuevas en `data/fuentes.json`:** `decision_residencia` y `fernandez_cortizo_2015`.
