# 0065 · Seguir trabajando aunque avise el límite de uso

- **Fecha:** 2026-12-17 (noche, 21:00 de Madrid)
- **Quién decide:** el director
- **Estado:** Aceptada. Cambia, mientras el director no diga otra cosa, la «parada por uso» de `CLAUDE.md` (que pedía conservar en torno al 2 %).

## Mensaje literal

> seguid trabajando ignorad el limite

## Contexto

El 17-12 a las 16:10 el estudio paró porque el límite semanal avisaba (`allowed_warning`; se renueva el 18-12 a las 12:00 de Madrid), como pide `CLAUDE.md`. El director, informado, pide seguir.

## Qué se decide

- Con el uso en «allowed» o «allowed_warning», el estudio trabaja con normalidad.
- **No se entra en créditos extra de pago:** si `isUsingOverage` pasa a ser verdadero, o el estado pasa a ser otro (límite alcanzado), se cierra en un punto que compile, se sube y se para, y se le avisa. Pagar créditos extra sería gastar dinero, y eso solo lo decide él de forma expresa (`CLAUDE.md`, «Límites»).
- La tarea programada «Estudio: continuar Lethes» se ha puesto al día con esta regla (paso 0).
