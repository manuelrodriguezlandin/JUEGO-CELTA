# 0034 · Mapa de habilidades y reparto de la obra (respuestas 4.1–4.3 y 15 del 16-12)

- **Fecha:** 2026-12-16, por la mañana
- **Tipo:** rumbo. Son las respuestas del director a las preguntas 4.1, 4.2, 4.3 y 15 de `pendientes.md`, ya con el formato «más completo» (0032 §6).
- **Estado:** aceptada. El detalle sigue en las provisionales P125–P152 y en los documentos de Roi, revisados por Iria.
- **Origen:** respuesta del director en el chat de la sesión de Breogán: «4.1 a 4.2 a 4.3 a 15 a)».

## 1. Todos los oficios con niveles y ventajas (4.1a)

**Decisión.** Las quince habilidades de [`diseno/habilidades.md`](../diseno/habilidades.md) usan el mismo sistema: diez niveles que suben con la práctica y una lista de ventajas por oficio.
- Los oficios de aprendizaje largo (metal, alfarería, caza, curación…) tienen listas largas.
- Las tareas de casa tienen listas cortas.

Así cada persona es distinta por lo que sabe, como pide la visión. El texto de las ventajas se escribe por fases: la caza está completa; los demás oficios van en primera pasada y se completan al llegar a cada sistema. Cada lista pasa por Iria.

## 2. Cada persona elige su ventaja; el jugador, la suya y la de quien lleve, y aconseja (4.2a)

**Decisión.** Al subir de nivel:
- cada persona elige su ventaja según su familia, su carácter y lo que le falta al castro (regla de P135);
- el jugador elige la de su personaje y la de quien lleve en ese momento;
- como organizador, puede aconsejar a cualquiera, que le hace caso según la confianza de su casa.

Encaja con la vida propia de cada persona y con «influir sin decretar» (0025 §3).

## 3. Los maestros son raros (4.3a)

**Decisión.** El 9 y el 10 son raros: quizá un maestro por generación en cada oficio.
- El personaje propio llega a 7–8 si se dedica, y a 9 solo si hace lo más difícil («la rutina no hace maestros», P127).
- Un maestro se nota en lo que hace y en lo que enseña (P129).

La curva de P126–P131 se calibra con este objetivo, medido en la simulación con las métricas M1–M10 de `habilidades.md` §13.

## 4. Llevando a quien dirige la obra, se reparte el trabajo sin cambiar el plano (15a)

**Decisión.** Si el jugador lleva a la persona que dirige una obra, normalmente la más hábil, reparte el trabajo de la obra ya decidida:
- quién va a la cantera, quién a la esquina y quién acarrea;
- a qué joven enseña y en qué tarea.

El plano no se toca: qué se construye, dónde y cómo lo decide la casa o el castro (0024 §1). Llevando a otra persona, se trabaja en la tarea que te dan y se pide la difícil a quien dirige (P144). Lo concreta Roi en [`diseno/construccion.md`](../diseno/construccion.md) §7.5.

## Qué sigue

- Las preguntas salen de `pendientes.md` (§4 y §15).
- **Implementación del sistema de habilidades en el núcleo:** Antía, cuando cierre la comida y guardar y cargar, con criterios de Roi (M1–M10) y datos en `data/habilidades.json` (esquema de §10). Primero la caza y las tareas de la agenda; las ventajas de los demás oficios, por fases.
