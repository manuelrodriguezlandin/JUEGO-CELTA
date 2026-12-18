# La tarea programada «Estudio: continuar Lethes» (copia para rehacerla)

Copia exacta de la tarea programada que retoma el trabajo cada 2 horas (0021, 0065, 0069), guardada el 18-12-2026 antes de quitarla: mientras haya una tarea programada en la sesión de Breogán, no se puede conectar el PC del hermano del director (Remote Control). Al terminar con el PC, se vuelve a crear igual, en la misma sesión.

- **Nombre:** Estudio: continuar Lethes
- **Horario:** `CRON_TZ=Europe/Madrid 5 */2 * * *` (a las 0:05, 2:05, 4:05… hora de Madrid)
- **Dónde dispara:** en la sesión de Breogán (la misma conversación)
- **Conectores:** ninguno

## Texto de la tarea

```text
Continuación automática del estudio (la pidió el director el 15-12: que el trabajo siga solo, también cuando se renueve el uso tras agotarse, y «a tope» con el listón activo de ESTADO.md).

Eres Breogán. Sigue CLAUDE.md y docs/estudio.md:
0. Parada por uso: consulta get_session (rate_limit_info). El director pidió el 17-12 por la noche seguir trabajando aunque el límite avise (decisión 0065): con el estado «allowed» o «allowed_warning», sigue. Si el estado es otro (uso normal agotado), mira la decisión 0069: si se puede seguir con Fable sin créditos de pago, sigue con los departamentos en Fable (model: fable) y vuelve a mirar el uso tras el primer encargo; si Fable exigiera créditos de uso o de pago, o isUsingOverage es true, no empieces nada nuevo: cierra en un punto que compile, sube y termina con una línea.
1. Si quedó un turno a medias, termínalo primero. Si la última continuación fue hace menos de 1 hora y no hay nada nuevo (ni mensajes del director, ni trabajo útil que no dependa de él), termina enseguida con una línea.
2. Lee docs/ESTADO.md (sobre todo el «Listón activo»), lo nuevo de docs/tablon.md y docs/decisiones/pendientes.md; git fetch e integra main en tu rama.
3. Si el director contestó algo en el chat, regístralo (docs/decisiones/ o provisionales.md) y repártelo en el tablón. Si escribió a un departamento («Iria: …»), pásale el mensaje literal y devuelve su respuesta sin filtrar.
4. Sigue el listón activo en orden: convoca a los departamentos con trabajo útil (2, o 3 si son tareas independientes), con el esfuerzo que pida cada tarea; quien termine antes ayuda a otro o adelanta trabajo. Antía trabaja en un worktree aislado cuando toque código. Lo de detalle lo deciden ellos entre sí y queda provisional; lo de rumbo va a pendientes.md. Vuelve a mirar el uso (paso 0) entre fases.
5. Commit y push tras cada avance que funcione; integra en main lo que pase las pruebas y la CI, sin force-push. Iria revisa lo histórico antes de integrar.
6. Al parar: ESTADO.md (listón al día), diario, tablón y oficina (republicada en el mismo enlace) y un mensaje breve al director (Hecho · Cómo probarlo · Necesito que decidas · Siguiente).
```
