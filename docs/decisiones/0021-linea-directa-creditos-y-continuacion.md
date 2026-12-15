# 0021 · Línea directa, decisiones entre departamentos, uso de créditos y continuación automática

- **Fecha:** 2026-12-15
- **Tipo:** organización del estudio (instrucciones del director)
- **Estado:** aceptada
- **Origen:** mensaje del director del 15-12, tras la ronda 8. Pidió:
  - poder hablar individualmente con cada departamento;
  - que, si se queda sin créditos, el trabajo siga cuando se renueven;
  - que los departamentos tomen decisiones entre ellos basándose en todo el contexto y en los objetivos ya cumplidos;
  - racionar los créditos de la forma más eficiente, ajustando el nivel de esfuerzo de cada agente a lo que necesite la tarea.

## 1. Línea directa con cada departamento

- **Cómo se pide:** el director escribe en el chat de la sesión el nombre y su mensaje («Iria: …», «@Antía …»).
- **Qué hace Breogán:**
  - convoca a ese departamento con el mensaje literal;
  - devuelve la respuesta firmada, sin filtrarla;
  - si choca con algo, añade debajo una «Nota de Breogán».
- **Continuidad:**
  - dentro de la sesión, la conversación sigue con el mismo agente;
  - entre sesiones, cada departamento tiene una memoria propia en `.claude/agent-memory/<agente>/MEMORY.md` (campo `memory: project` de su ficha), que se carga sola y se sube con el repositorio.
- **Decisiones:** las que salgan de ahí se registran como las demás.
- **Cambia `CLAUDE.md`:** Breogán deja de ser «el único que habla con el director» y pasa a ser su interlocutor habitual.

## 2. Decisiones entre departamentos

- Lo de detalle (criterio de 0020 §2) lo deciden los departamentos entre ellos, en el tablón, a partir de todo el contexto: visión, decisiones del director, `ESTADO.md` y lo ya hecho.
- Si no hay acuerdo, decide Breogán con ese mismo contexto, y queda anotado con las dos posturas.
- Todo queda como provisional en `provisionales.md`.
- Lo de rumbo sigue yendo al director.

## 3. Uso de créditos

- **Esfuerzo por defecto:** cada ficha de departamento lleva el nivel medio (`effort: medium`). Antes heredaban el de la sesión, que es el más alto (`xhigh`).
- **Esfuerzo por encargo:** Breogán lo sube o lo baja en cada uno, según la tabla de `docs/estudio.md` («Uso de créditos»):
  - bajo para lo mecánico;
  - medio para el trabajo normal;
  - alto para sistemas nuevos del núcleo, diseño grande, investigación histórica nueva y vetos;
  - el máximo, nunca por defecto.
- **Modelo:** para lo mecánico puede usarse uno más ligero; nunca para el núcleo ni para la historia.
- **Cada ficha tiene una sección «Uso eficiente»:**
  - leer solo lo necesario;
  - no repetir compilaciones ni búsquedas;
  - parar al cumplir el criterio;
  - avisar si la tarea crece.
- **Como mucho 2 departamentos a la vez,** salvo tareas independientes con uso de sobra.

## 4. Continuación automática

- **La tarea antigua:** «Continuar proyecto Lethes» escribía a la sesión «Fase 0». Esa sesión la desactivó al cerrar, cuando lo integró todo en main. Se deja desactivada, sin borrarla.
- **La tarea nueva, «Estudio: continuar Lethes»:**
  - escribe a la sesión de Breogán cada 2 horas, a las 00:05, 02:05, … (hora de Madrid);
  - si se acabaron los créditos, esa vuelta no hace nada y la siguiente, con el uso renovado, retoma el trabajo;
  - si no hay nada nuevo, termina enseguida para no gastar.
- **Con qué intervalo:** 2 horas, como la tarea anterior. Así se retoma pronto tras la renovación sin gastar en vueltas vacías.
- **Si el director quiere otro ritmo,** basta con decirlo.

## Consecuencias

- **Cambian:** `CLAUDE.md` (`<estudio>`), `docs/estudio.md` (línea directa, desacuerdos, uso de créditos, continuación automática) y las cinco fichas de `.claude/agents/` (esfuerzo, memoria, línea directa, uso eficiente).
- **Nuevo:** `.claude/agent-memory/` con un `MEMORY.md` por departamento.
- **Oficina:** la ficha de cada persona explica cómo hablar con ella.
