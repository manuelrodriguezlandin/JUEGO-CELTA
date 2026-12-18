# 0069 · Tirar de Fable cuando se acabe el uso normal, solo si no es de pago

- **Fecha:** 2026-12-18 (mediodía, 12:50 de Madrid)
- **Quién decide:** el director
- **Estado:** Aceptada. Completa 0065.

## Mensaje literal

> yo diría de que cuando os quedéis sin créditos normales tiréis de fable siempre y cuando no sea de pago claro

## Contexto

El director preguntó si, al acabarse el uso normal, el estudio podía seguir con el modelo Fable. Según la ayuda oficial de Claude («Claude Fable models on your plan», support.claude.com, consultada el 18-12-2026):
- en el plan Max, Fable sale del **mismo límite semanal** que el resto, lo gasta más deprisa y tiene un tope de la mitad de ese límite;
- en el plan Pro, Fable no entra en el plan y va siempre con **créditos de uso** (de pago).
- La página no dice si el límite de 5 horas se aplica a Fable.

Así que, según la ayuda, cuando se agota el uso normal, Fable no suele quedar libre sin pagar. El estudio no ve el plan ni el saldo del director, así que lo comprueba en cada caso.

## Qué se decide

- Si el uso normal se agota (estado distinto de «allowed» o «allowed_warning») y el sistema deja seguir con Fable **sin créditos de pago** (`isUsingOverage` falso), el estudio sigue con los departamentos en Fable (`model: fable` en los subagentes).
- Si seguir con Fable exigiera créditos de uso o de pago (`isUsingOverage` verdadero, o el aviso de «Requires usage credits»), no se usa: se cierra en un punto que compile, se sube y se para, como en 0065.
- Tras lanzar el primer encargo en Fable, Breogán vuelve a mirar el uso. Si `isUsingOverage` pasa a verdadero, para enseguida y se lo cuenta al director.
- Límite práctico: si la propia sesión de Breogán se queda sin uso, no puede lanzar nada, y el modelo de la sesión solo lo cambia el director (con `/model`). En ese caso, el trabajo se retoma al renovarse el uso, con la tarea programada.
- La tarea programada «Estudio: continuar Lethes» se pone al día con esta regla (paso 0).
