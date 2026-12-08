# 0004 · Ronda 1 del director: pilares, realismo, nombre, idiomas y multijugador

- **Fecha:** 2026-12-08
- **Estado:** aceptada (respuestas del director a la ronda 1)
- **Tipo:** diseño

## Decisiones

### 1. Pilares: los cuatro pesan igual

> "Para mí todos los pilares son importantes y merecen el mismo nivel de detalle."

- **Personas vivas**, **rigor histórico**, **Galicia real** y **estrategia de supervivencia** (economía, política y guerra) tienen el mismo peso y el mismo nivel de detalle.
- Consecuencias para el estudio:
  - La hoja de ruta reserva hitos propios a cada pilar; ninguno se queda en versión "simplificada" por defecto.
  - Cuando dos pilares choquen (por rendimiento, tiempo o jugabilidad), el estudio **no decide solo**: presenta el conflicto al director con opciones que respeten los cuatro.

### 2. Realismo: realista por defecto, la dificultad puede suavizar el mundo, y control de la velocidad del tiempo

> Opción b, "e incluir una opción de acelerar el tiempo".

- Las reglas del mundo son realistas por defecto (demografía, cosechas, enfermedad, viajes…).
- Los niveles de dificultad **pueden** suavizar reglas del mundo (por ejemplo, menos mortalidad o mejores cosechas en "fácil"). Cada ajuste no histórico se documenta y el códice lo explica.
- El jugador puede **acelerar el tiempo** (y pausarlo) para que los periodos largos no se hagan pesados.
- Consecuencia técnica: los valores que la dificultad puede modificar se marcan en `data/` como ajustables, con su valor histórico de referencia.

### 3. Nombre provisional: mezcla de *Castrexo* y *Lethes*

> "Una mezcla entre b y c, a ver qué se te ocurre."

Propuesta del estudio en `pendientes.md` (ronda 2, pregunta 5). Mientras se confirma, el proyecto se llama provisionalmente **_Lethes: Terra Castrexa_**.

### 4. Idiomas: solo castellano por ahora

- Los textos del juego se escriben en castellano; el resto de idiomas llega en la fase de localización.
- Consecuencia técnica (decisión del estudio para no encarecer la localización futura): ningún texto visible queda "incrustado" en el código; todo texto del juego va en tablas de cadenas con identificador.

### 5. Un jugador ahora; multijugador cooperativo como objetivo futuro

- Se desarrolla para un jugador.
- El multijugador cooperativo queda como objetivo futuro y condiciona la técnica desde ya: ver [0005](0005-determinismo-estricto.md).
