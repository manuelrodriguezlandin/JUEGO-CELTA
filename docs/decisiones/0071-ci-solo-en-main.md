# 0071 · La CI solo corre en main (y a mano en una rama)

- **Fecha:** 2026-12-18 (13:20 de Madrid)
- **Quién decide:** Breogán (técnica)
- **Estado:** Aceptada.

## Contexto

`.github/workflows/ci.yml` corría con cada subida a `main` y a cualquier rama `claude/**`. Con varios departamentos a la vez, cada uno con su rama, y Breogán subiendo su rama de integración, a mediodía del 18-12 había 20 ejecuciones en marcha y 34 en cola. Cada ejecución lleva cuatro trabajos, uno de ellos en Windows, así que los resultados de `main` tardaban más de una hora y se gastaban minutos de GitHub Actions del director en ramas que nadie iba a mirar.

## Qué se decide

- La CI corre al subir a `main`, en las peticiones de cambios y a mano (`workflow_dispatch`, desde la pestaña Actions o con `gh api -X POST repos/{owner}/{repo}/actions/workflows/ci.yml/dispatches -f ref=<rama>`).
- Una subida nueva a la misma rama cancela la ejecución anterior (`concurrency` con `cancel-in-progress`). En `main` basta con la última, porque contiene todo lo anterior.
- Las ramas de los departamentos se prueban en local antes de integrar (ctest debug y los criterios que toquen), como hasta ahora. Si un cambio es delicado para Windows o los detectores (MSVC `/WX`, Clang), se lanza la CI a mano en su rama antes de integrarlo.
- Se cancelaron a mano las ejecuciones en cola de las ramas `claude/**` y las de `main` ya superadas.
