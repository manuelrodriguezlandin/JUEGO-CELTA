# Asamblea: datos y reglas para la etapa 2 del prototipo en texto

_Roi (jugabilidad), 16-12-2026. Concreta §3.2, §3.3 y §4.1 de [`un-ano-en-castrolandin.md`](un-ano-en-castrolandin.md) (P34–P36, P40) para que Antía programe `asamblea.json`, su cargador y el `AssemblySystem` (ADR 0027, etapa 2). Todo es **provisional** (0020): P89–P96 en `../decisiones/provisionales.md`._

## 1. Objetivo y sensación de juego

La asamblea es el corazón del año: el jugador propone, cada casa responde con su razón y el jugador decide si insiste y paga en confianza. Tiene que sentirse como **convencer a vecinos con intereses propios**, no como pulsar órdenes: lo normal es que algo salga, a menudo rebajado, y que lo que pide trabajo a una casa con pocos brazos cueste.

## 2. Respuestas a Antía

1. **Valores de `asamblea.json`:** en §6, listos para copiar. Lo que depende de sistemas que aún no existen tiene un sustituto fijo (§4) y lo dice en su `nota`.
2. **¿Se enseña una norma «aprobada pero aún sin efecto»? Sí (P92).** La asamblea es lo que hay que probar: las posturas, los pesos, las razones, la rebaja, insistir y la confianza. Eso se puede jugar y juzgar ya, y el coste de insistir en confianza **sí** tiene efecto desde la etapa 2. Condiciones, para no engañar a nadie (0024 §3):
   - el resultado lo dice tal cual: «Sale adelante con rebaja: ración del 95 %. (Esta versión todavía no la aplica: llegará con la comida.)»;
   - `mis-ordenes` y el parte de la siguiente parada listan las normas vigentes con la misma marca;
   - Breogán la enseña al director como «asamblea, primera versión: se vota de verdad, todavía no se cumple», no como la demo del año.
3. **¿Votan las casas provisionales de la agenda? Sí, hasta que entren las de 0012 (P93),** con dos reglas: una sola definición de casa para la agenda, `gente` y la asamblea (el jugador nunca ve dos repartos distintos), y cabeza de 16 años o más (`edad_minima_cabeza`). Si al entrar las casas de 0012 cambia el número de casas, cambian los pesos: es lo esperado.
4. **¿La parada en la víspera sustituye a `estacion`? Conviven, con un solo sentido (P94):** el comando principal pasa a ser **`seguir`**, «hasta la siguiente parada» (víspera de asamblea, dilema o balance, P34). `estacion` queda como sinónimo. `dia N` y `semana N` **se paran en la víspera** si la cruzan, con el aviso «Mañana es la asamblea de verano: me paro aquí». Nada se salta una asamblea sin querer.

## 3. Cómo vota: la cuenta exacta (P89)

Para cada casa _i_ con cabeza vivo de 16 años o más:

- **Peso** `w_i = min(peso_maximo, peso_base + peso_edad·[edad del cabeza ≥ 45] + prestigio + min(peso_parientes_maximo, peso_por_casa_pariente · casas parientes))`. Una casa es pariente si su cabeza o su pareja y el cabeza o su pareja de _i_ suman como mucho `parentesco_casa_pariente` (2) generaciones en `kinship()`: padres, hijos, hermanos, abuelos y nietos.
- **Postura** frente a la opción _o_ que propone el jugador (las cifras de cada opción son **diferencias con la opción por defecto**; la opción por defecto vale 0 en todo):
  ```
  postura = clamp(-1, +1,
      peso_razon_necesidad   · Σ_k necesidad_o[k] · indicador_i[k]
    − peso_razon_esfuerzo    · esfuerzo_o · (esfuerzo_base + pocos_brazos_i)
    + peso_razon_riesgo      · riesgo_o   · atrevimiento_i        (prudente −1 … atrevida +1)
    + peso_razon_solidaridad · reparto_o  · generosidad_i         (celosa −1 … generosa +1)
    + peso_razon_confianza   · (confianza_i − 50) / 50
    − inercia )
  ```
  El carácter (P40) son dos números de −1 a +1, sorteados uniformes al fundar la casa con su propio flujo. A favor si postura > `banda_neutral`; en contra si < −`banda_neutral`; si no, «no se decide».
- **Razones que se enseñan:** los dos términos de mayor valor absoluto (sin contar la inercia, salvo que sea el único). Su frase sale de los registros `frase` por (razón, cuál, signo del término): para la necesidad, el indicador que más aporta; para el riesgo y la solidaridad, el polo del carácter (`atrevida`/`prudente` según el signo de `atrevimiento_i`, `generosa`/`celosa` según el de `generosidad_i`). @Iria: las frases están para que las revises (P2, castellano sobrio).
- **Voz** `V = voz_fraccion · Σ w_i · confianza_i / 100`; al insistir, `V · insistir_voz`. El jugador siempre está a favor de lo que propone.
- **Resultado:** `apoyo = Σ w_i · postura_i + V`; `U = umbral_sale · Σ w_i`. Sale si `apoyo > U`. Si `−U ≤ apoyo ≤ U`: sale con la rebaja de la opción o, si no tiene (`"rebaja": null`), se aplaza (`kPostponed`). Si `apoyo < −U`: no sale (`kDeclined`).
- **Insistir:** cada casa en contra pierde `insistir_coste_minimo + (insistir_coste_maximo − insistir_coste_minimo) · (−postura − banda_neutral) / (1 − banda_neutral)` puntos, redondeado, con suelo en 0, y queda en el registro con su causa. La postura se calcula **antes** de restar la confianza.
- **Orden dentro de una asamblea:** las propuestas se votan en el orden de la cola; la confianza perdida al insistir en una ya cuenta para las siguientes (§4.1 lo avisa).
- **Validación (P90):** estación (registro `estaciones`; las asambleas son el primer día de cada una), cupo (`propuestas_por_asamblea` y una por tipo: `kNoRoom`), y los parámetros **tienen que coincidir con una opción del catálogo** que no sea la de por defecto (si no, `kInvalidParams`; si es la de por defecto, «Eso ya lo iban a hacer las casas.»). Los rangos de `parametros` validan los datos y quedan para cuando el director quiera cantidades libres (P35). `p0` «castro» de `yunta` y `ayuda_siega` tiene que ser un castro vecino (`kInvalidTarget`).
- **Lo que se guarda:** la norma aprobada (tipo, parámetros aprobados, día, quién votó qué), sin ejecutarla. Sin orden el día de la asamblea, no se guarda nada: la opción por defecto es lo que pasa solo.
- **Cumplir una norma** (para cuando se ejecuten): con postura ≥ 0, `cumplir_a_favor`; con postura < 0, `cumplir_a_favor + cumplir_pendiente_postura · postura + cumplir_confianza · (confianza − 50) / 50`, entre `cumplir_minimo` y `cumplir_maximo`. Se calcula con la postura y la confianza del día de la votación.

## 4. Lo que depende de sistemas que aún no existen (P91)

| Pieza | Depende de | Sustituto en la etapa 2 |
|---|---|---|
| `sin_techo` | Obras (cabañas) | 1 en el primer año de un castro nuevo (la condición `castro_nuevo` de la agenda) y 0 después |
| `poca_comida` | Comida por casa | 0 |
| `ganado` | Ganado por casa | 0,5 |
| Prestigio | Banquetes, ayudas, aciertos | `prestigio_inicial` 0 |
| `confianza_acierto` y `confianza_error` | Saber si una norma «salió bien» | Sin efecto |
| Cumplimiento | Ejecución de cada norma | Sin efecto |
| `yunta` y `ayuda_siega` | El castro vecino decide con sus reglas | La asamblea vota; la respuesta de Alto do Castro llega con las relaciones entre castros |
| `jornadas_por_tramo` de la obra | Obras | Solo se guarda |

`pocos_brazos` y `ninos` ya se pueden calcular. **Consecuencia:** en la etapa 2, lo que distingue a una casa de otra es su carácter, sus brazos, sus niños, sus parientes y su confianza. La comida (la razón más fuerte del diseño) llega después y hará las asambleas más variadas.

## 5. Medido en una maqueta, no en la simulación

Maqueta en Python con las 9 casas que tiene Castrolandín el día 0 con la semilla 42 (tamaños, brazos y niños de la agenda), caracteres y confianza al azar, 1500–4000 sorteos. **No sustituye a la medición con `galsim`**, que hará Antía con los guiones tipo de §6 de «Un año».

| Caso | Sale | Con rebaja | Se aplaza | No sale |
|---|---|---|---|---|
| Inercia 0,15, sin comida (primer intento) | 10 % | 64 % | 22 % | 4 % |
| **Inercia 0,05, sin comida** | **52 %** | 36 % | 9 % | 3 % |
| Inercia 0,05, comida al azar | 56 % | 36 % | 7 % | 1 % |
| Inercia 0,05, insistiendo siempre | 86–87 % | 13–14 % | 0 % | 0 % |
| Inercia 0,05: confianza media tras 12 propuestas insistidas | — | — | — | 16 de media; por debajo de «poco» en el 82 % |

- Objetivos de §6 de «Un año»: sale sin insistir del 50 al 85 % (52–56 %: dentro, por abajo, a propósito, porque la comida añadirá apoyos), e insistir siempre deja la confianza por debajo de «poco» en el 80 % o más (82 %).
- **Lo que no me gusta:** cada opción sale casi siempre igual de una partida a otra (por ejemplo, «el campo primero» no sale nunca en el primer año, y el parapeto de un tramo casi siempre se aplaza). Con 9 casas, los caracteres se compensan. La variedad tiene que venir del estado de cada casa (comida, techo, ganado), que aún no existe. Si con la comida sigue así, subo el peso del carácter.

## 6. `asamblea.json`, listo para copiar

Esquema `asamblea`, cuatro `tipo` de registro:
- `parametro`: `valor` y `unidad`;
- `indicador`: `codigo` (fijo, solo se añade);
- `frase`: `razon` (`necesidad`, `esfuerzo`, `riesgo`, `solidaridad`, `confianza`, `inercia`), `cual` (opcional: indicador o polo del carácter), `signo` (+1 a favor, −1 en contra) y `texto`;
- `propuesta`: `codigo` (el de `order_kind`), `nombre`, `estaciones` (`primavera`, `verano`, `otono`, `invierno`), `parametros` (por cada p: `nombre` y `minimo`/`maximo`, o `"castro": "vecino"`), `opciones` y, opcionales, `rechazos` (textos) y `jornadas_por_tramo` (obra).
  - Cada opción: `id` (la letra de la interfaz), `texto` y `parametros` (`null` = sin orden). La de por defecto lleva `"por_defecto": true` y nada más. Las demás llevan `rebaja` (parámetros o `null`), `esfuerzo`, `riesgo` y `reparto` (de −1 a +1) y `necesidad` (indicador → de −1 a +1).

Todo es `equilibrio` salvo lo que dice cómo se organiza la asamblea (cupo, toda casa cuenta, pesan la edad), que es `reconstruccion` con la decisión del director. Para eso hace falta **una fuente nueva** en `data/fuentes.json`:

```json
{"id": "decision_asamblea", "cita": "Decisión del director sobre la asamblea, punto 4 (docs/decisiones/0018-relaciones-parejas-cooperacion-y-huerfanos.md): asamblea de cabezas de casa en la que pesan la edad y el prestigio, sin jefe hereditario; el jugador es una voz con mucho peso y abusar de ella cuesta opinión. Base en docs/historia/04-hierro-castreno/cooperacion-y-conflicto.md (Sastre 2004: 102; Vilarinho da Furna, Dias 1948)", "verificada": true, "nota": "Decisión de diseño apoyada en reconstrucción"}
```

**Cambios frente a la tabla de §3.3 y §4.1 de «Un año»** (P90):
- **Siembra de invierno:** cuatro opciones cerradas en vez de dos ejes (3 × 3): a) mantener lo sembrado este año (70 % en el primero, como §3.1; con campos, el % real), b) ampliar (por defecto), c) ampliar con más escanda, d) ampliar con más cebada. «Reducir» sale: con la mezcla eran nueve combinaciones para una sola propuesta, y mantener ya es la opción de «comer antes que sembrar».
- **Rebajas concretas** donde la tabla decía «la mitad»: `techo` b → 75 % y c → 50 %; `ayuda_siega` a → 10 y 10 jornadas; `yunta` → 14 días por 7 jornadas. Las opciones que ya son la versión pequeña (un tramo de obra, «no» al esfuerzo extra, la siembra de primavera) no tienen rebaja: se aplazan.
- **Jornadas por tramo de obra:** parapeto 400, fosas 150, cercado 250 (dos tramos de parapeto ≈ las 50 jornadas por adulto de §3.8). Equilibrio, sin medir.

```json
{
  "esquema": "asamblea",
  "version": 1,
  "registros": [
    {"id": "propuestas_por_asamblea", "tipo": "parametro", "valor": 3, "unidad": "propuestas", "certeza": "reconstruccion", "fuentes": ["decision_asamblea"], "nota": "Cupo por asamblea; una sola de cada tipo (P35)."},
    {"id": "peso_base", "tipo": "parametro", "valor": 1, "unidad": "peso", "certeza": "reconstruccion", "fuentes": ["decision_asamblea"], "nota": "Toda casa cuenta: ninguna baja de 1 (0018 §4)."},
    {"id": "peso_edad", "tipo": "parametro", "valor": 0.5, "unidad": "peso", "certeza": "reconstruccion", "fuentes": ["decision_asamblea"], "nota": "Más peso si el cabeza tiene edad_peso_edad años o más (0018 §4: pesan la edad y el prestigio)."},
    {"id": "edad_peso_edad", "tipo": "parametro", "valor": 45, "unidad": "anios", "certeza": "equilibrio", "nota": "Edad del cabeza desde la que suma peso_edad."},
    {"id": "peso_prestigio_maximo", "tipo": "parametro", "valor": 0.5, "unidad": "peso", "certeza": "equilibrio", "nota": "Tope del prestigio. Depende del sistema de prestigio (banquetes, ayudas, aciertos), que no existe: hasta entonces, prestigio_inicial."},
    {"id": "prestigio_inicial", "tipo": "parametro", "valor": 0, "unidad": "peso", "certeza": "equilibrio", "nota": "Todas empiezan igual hasta que exista el prestigio."},
    {"id": "peso_por_casa_pariente", "tipo": "parametro", "valor": 0.125, "unidad": "peso", "certeza": "equilibrio", "nota": "Por cada otra casa del castro cuyo cabeza (o su pareja) es pariente del cabeza (o su pareja) hasta parentesco_casa_pariente."},
    {"id": "parentesco_casa_pariente", "tipo": "parametro", "valor": 2, "unidad": "generaciones", "certeza": "equilibrio", "nota": "Suma de generaciones de kinship(): padres, hijos, hermanos, abuelos y nietos."},
    {"id": "peso_parientes_maximo", "tipo": "parametro", "valor": 0.5, "unidad": "peso", "certeza": "equilibrio", "nota": "Tope de lo que suman los parientes."},
    {"id": "peso_maximo", "tipo": "parametro", "valor": 2.5, "unidad": "peso", "certeza": "equilibrio", "nota": "Tope del peso de una casa."},
    {"id": "edad_minima_cabeza", "tipo": "parametro", "valor": 16, "unidad": "anios", "certeza": "equilibrio", "nota": "Quien encabeza y vota en la asamblea tiene 16 años o más (0012 §3; equilibrio en la edad)."},
    {"id": "voz_fraccion", "tipo": "parametro", "valor": 0.4, "unidad": "proporcion", "certeza": "equilibrio", "nota": "Voz del jugador = voz_fraccion × suma de (peso × confianza / 100) de las casas (P36)."},
    {"id": "umbral_sale", "tipo": "parametro", "valor": 0.15, "unidad": "proporcion", "certeza": "equilibrio", "nota": "Sale si el apoyo supera umbral_sale × suma de pesos; entre −umbral y +umbral, rebaja o se aplaza; por debajo, no sale (P36)."},
    {"id": "banda_neutral", "tipo": "parametro", "valor": 0.1, "unidad": "postura", "certeza": "equilibrio", "nota": "Con postura entre −0,1 y +0,1 la casa «no se decide»: ni a favor ni en contra (ni paga insistir)."},
    {"id": "insistir_voz", "tipo": "parametro", "valor": 1.5, "unidad": "factor", "certeza": "equilibrio", "nota": "Insistir multiplica la voz del jugador (P36)."},
    {"id": "insistir_coste_minimo", "tipo": "parametro", "valor": 5, "unidad": "confianza", "certeza": "equilibrio", "nota": "Lo que pierde una casa en contra al insistir, con postura −banda_neutral."},
    {"id": "insistir_coste_maximo", "tipo": "parametro", "valor": 15, "unidad": "confianza", "certeza": "equilibrio", "nota": "Lo que pierde con postura −1; interpolación lineal entre los dos."},
    {"id": "confianza_inicial_minima", "tipo": "parametro", "valor": 40, "unidad": "confianza", "certeza": "equilibrio", "nota": "Sorteo uniforme por casa al fundar, con su propio flujo (§3.1)."},
    {"id": "confianza_inicial_maxima", "tipo": "parametro", "valor": 70, "unidad": "confianza", "certeza": "equilibrio", "nota": "Ídem."},
    {"id": "confianza_mucho", "tipo": "parametro", "valor": 75, "unidad": "confianza", "certeza": "equilibrio", "nota": "Desde aquí, «mucho»."},
    {"id": "confianza_bastante", "tipo": "parametro", "valor": 50, "unidad": "confianza", "certeza": "equilibrio", "nota": "Desde aquí, «bastante»."},
    {"id": "confianza_poco", "tipo": "parametro", "valor": 25, "unidad": "confianza", "certeza": "equilibrio", "nota": "Desde aquí, «poco»; por debajo, «nada»."},
    {"id": "confianza_acierto", "tipo": "parametro", "valor": 5, "unidad": "confianza", "certeza": "equilibrio", "nota": "Sube a las casas que apoyaron una propuesta que sale bien. Necesita saber si salió bien (comida, campos): sin efecto en la etapa 2."},
    {"id": "confianza_error", "tipo": "parametro", "valor": -5, "unidad": "confianza", "certeza": "equilibrio", "nota": "Baja a las casas que estuvieron en contra de una propuesta que sale mal. Sin efecto en la etapa 2."},
    {"id": "peso_razon_necesidad", "tipo": "parametro", "valor": 0.4, "unidad": "factor", "certeza": "equilibrio", "nota": "Peso de la necesidad de la casa en su postura."},
    {"id": "peso_razon_esfuerzo", "tipo": "parametro", "valor": 0.3, "unidad": "factor", "certeza": "equilibrio", "nota": "Peso del trabajo de más que le cuesta."},
    {"id": "peso_razon_riesgo", "tipo": "parametro", "valor": 0.25, "unidad": "factor", "certeza": "equilibrio", "nota": "Peso del riesgo según su carácter (prudente o atrevida)."},
    {"id": "peso_razon_solidaridad", "tipo": "parametro", "valor": 0.25, "unidad": "factor", "certeza": "equilibrio", "nota": "Peso de lo que se comparte según su carácter (generosa o celosa de lo suyo)."},
    {"id": "peso_razon_confianza", "tipo": "parametro", "valor": 0.2, "unidad": "factor", "certeza": "equilibrio", "nota": "Postura extra = peso × (confianza − 50) / 50."},
    {"id": "inercia", "tipo": "parametro", "valor": 0.05, "unidad": "postura", "certeza": "equilibrio", "nota": "Lo de siempre: toda propuesta del jugador resta esto a cada casa. Medido en maqueta: con 0,15 solo sale el 10–16 % sin insistir; con 0,05, el 52–56 %."},
    {"id": "esfuerzo_base", "tipo": "parametro", "valor": 0.5, "unidad": "factor", "certeza": "equilibrio", "nota": "El esfuerzo pesa (esfuerzo_base + pocos_brazos): a la casa con pocos brazos le cuesta más."},
    {"id": "cumplir_a_favor", "tipo": "parametro", "valor": 0.92, "unidad": "probabilidad", "certeza": "equilibrio", "nota": "Cumplimiento de una norma por una casa con postura ≥ 0 (§3.2: más de 0,9). Sin efecto hasta que se ejecuten las normas."},
    {"id": "cumplir_pendiente_postura", "tipo": "parametro", "valor": 0.6, "unidad": "factor", "certeza": "equilibrio", "nota": "Con postura < 0: cumplir_a_favor + pendiente × postura + cumplir_confianza × (confianza − 50) / 50."},
    {"id": "cumplir_confianza", "tipo": "parametro", "valor": 0.1, "unidad": "factor", "certeza": "equilibrio", "nota": "Ídem."},
    {"id": "cumplir_minimo", "tipo": "parametro", "valor": 0.3, "unidad": "probabilidad", "certeza": "equilibrio", "nota": "Suelo (§3.2: cerca de 0,3 con postura −1 y confianza baja)."},
    {"id": "cumplir_maximo", "tipo": "parametro", "valor": 0.97, "unidad": "probabilidad", "certeza": "equilibrio", "nota": "Techo: nadie cumple siempre."},
    {"id": "sin_techo", "tipo": "indicador", "codigo": 0, "certeza": "equilibrio", "nota": "La casa no tiene cabaña habitable (0 a 1, 1 − avance de su cabaña). Depende de las obras. Hasta entonces: 1 en el primer año de un castro nuevo (la misma condición castro_nuevo de la agenda) y 0 después."},
    {"id": "poca_comida", "tipo": "indicador", "codigo": 1, "certeza": "equilibrio", "nota": "Le falta comida: (16 − semanas que dice tener) / 8, entre 0 y 1. Depende de la comida. Hasta entonces: 0."},
    {"id": "pocos_brazos", "tipo": "indicador", "codigo": 2, "certeza": "equilibrio", "nota": "Muchas bocas por brazo: (personas / brazos − 1,5) / 2, entre 0 y 1; brazos = personas con fuerza 0,3 o más (capacidad de actividades.json). Ya se puede calcular."},
    {"id": "ninos", "tipo": "indicador", "codigo": 3, "certeza": "equilibrio", "nota": "Niños pequeños: 2 × menores de 6 años / personas, entre 0 y 1. Ya se puede calcular."},
    {"id": "ganado", "tipo": "indicador", "codigo": 4, "certeza": "equilibrio", "nota": "Ganado de la casa frente a la media del castro: 0,5 × cabezas / media, entre 0 y 1. Depende del ganado por casa. Hasta entonces: 0,5."},
    {"id": "frase_necesidad_sin_techo_a_favor", "tipo": "frase", "razon": "necesidad", "cual": "sin_techo", "signo": 1, "texto": "Así tendremos antes techo propio.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_sin_techo_en_contra", "tipo": "frase", "razon": "necesidad", "cual": "sin_techo", "signo": -1, "texto": "Mi casa sigue sin techo, y esto lo retrasa.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_poca_comida_a_favor", "tipo": "frase", "razon": "necesidad", "cual": "poca_comida", "signo": 1, "texto": "Con lo que queda en mi casa, esto nos ayuda a llegar.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_poca_comida_en_contra", "tipo": "frase", "razon": "necesidad", "cual": "poca_comida", "signo": -1, "texto": "Con lo poco que tenemos, no nos lo podemos permitir.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_pocos_brazos_a_favor", "tipo": "frase", "razon": "necesidad", "cual": "pocos_brazos", "signo": 1, "texto": "Somos pocos para tanto trabajo, y esto nos alivia.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_pocos_brazos_en_contra", "tipo": "frase", "razon": "necesidad", "cual": "pocos_brazos", "signo": -1, "texto": "Somos pocos brazos, y esto nos los quita.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_ninos_a_favor", "tipo": "frase", "razon": "necesidad", "cual": "ninos", "signo": 1, "texto": "Es bueno para los pequeños.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_ninos_en_contra", "tipo": "frase", "razon": "necesidad", "cual": "ninos", "signo": -1, "texto": "Con niños pequeños en casa, no.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_ganado_a_favor", "tipo": "frase", "razon": "necesidad", "cual": "ganado", "signo": 1, "texto": "Es bueno para el ganado.", "certeza": "equilibrio"},
    {"id": "frase_necesidad_ganado_en_contra", "tipo": "frase", "razon": "necesidad", "cual": "ganado", "signo": -1, "texto": "Mi ganado lo pagaría.", "certeza": "equilibrio"},
    {"id": "frase_esfuerzo_en_contra", "tipo": "frase", "razon": "esfuerzo", "signo": -1, "texto": "Es mucho trabajo para los brazos que tenemos.", "certeza": "equilibrio"},
    {"id": "frase_esfuerzo_a_favor", "tipo": "frase", "razon": "esfuerzo", "signo": 1, "texto": "Así nos queda tiempo para lo nuestro.", "certeza": "equilibrio"},
    {"id": "frase_riesgo_atrevida_a_favor", "tipo": "frase", "razon": "riesgo", "cual": "atrevida", "signo": 1, "texto": "Quien no arriesga no gana.", "certeza": "equilibrio"},
    {"id": "frase_riesgo_atrevida_en_contra", "tipo": "frase", "razon": "riesgo", "cual": "atrevida", "signo": -1, "texto": "Tanto cuidado nos hará perder el año.", "certeza": "equilibrio"},
    {"id": "frase_riesgo_prudente_a_favor", "tipo": "frase", "razon": "riesgo", "cual": "prudente", "signo": 1, "texto": "Más vale ir con cuidado.", "certeza": "equilibrio"},
    {"id": "frase_riesgo_prudente_en_contra", "tipo": "frase", "razon": "riesgo", "cual": "prudente", "signo": -1, "texto": "Es jugársela, y no estamos para eso.", "certeza": "equilibrio"},
    {"id": "frase_solidaridad_generosa_a_favor", "tipo": "frase", "razon": "solidaridad", "cual": "generosa", "signo": 1, "texto": "Lo que es de todos, entre todos.", "certeza": "equilibrio"},
    {"id": "frase_solidaridad_generosa_en_contra", "tipo": "frase", "razon": "solidaridad", "cual": "generosa", "signo": -1, "texto": "Así cada uno va a lo suyo, y eso no es bueno.", "certeza": "equilibrio"},
    {"id": "frase_solidaridad_celosa_a_favor", "tipo": "frase", "razon": "solidaridad", "cual": "celosa", "signo": 1, "texto": "Lo mío, para los míos.", "certeza": "equilibrio"},
    {"id": "frase_solidaridad_celosa_en_contra", "tipo": "frase", "razon": "solidaridad", "cual": "celosa", "signo": -1, "texto": "Que cada casa mire por lo suyo.", "certeza": "equilibrio"},
    {"id": "frase_confianza_a_favor", "tipo": "frase", "razon": "confianza", "signo": 1, "texto": "Hasta ahora nos has aconsejado bien.", "certeza": "equilibrio"},
    {"id": "frase_confianza_en_contra", "tipo": "frase", "razon": "confianza", "signo": -1, "texto": "No sé si fiarme de ti.", "certeza": "equilibrio"},
    {"id": "frase_inercia_en_contra", "tipo": "frase", "razon": "inercia", "signo": -1, "texto": "Siempre lo hemos hecho de otra manera.", "certeza": "equilibrio"},
    {"id": "techo", "tipo": "propuesta", "codigo": 100, "nombre": "¿Techo o campo primero?", "estaciones": ["primavera"],
      "parametros": [
        {"nombre": "% de los brazos de cada casa sin techo que va a su cabaña", "minimo": 0, "maximo": 100},
        {"nombre": "plazo en días desde la asamblea (0 = hasta tener techo)", "minimo": 0, "maximo": 60}
      ],
      "opciones": [
        {"id": "a", "texto": "Las cabañas primero, hasta tenerlas", "parametros": [100, 0], "por_defecto": true},
        {"id": "b", "texto": "A medias: la mitad de los brazos a las cabañas", "parametros": [50, 0], "rebaja": [75, 0], "esfuerzo": 0, "riesgo": -0.2, "reparto": 0, "necesidad": {"sin_techo": -0.4, "ninos": -0.3}},
        {"id": "c", "texto": "El campo primero; las cabañas, tras sembrar el mijo", "parametros": [0, 0], "rebaja": [50, 0], "esfuerzo": 0, "riesgo": -0.4, "reparto": 0, "necesidad": {"sin_techo": -0.8, "ninos": -0.6, "poca_comida": 0.3}}
      ],
      "certeza": "equilibrio"},
    {"id": "siembra_primavera", "tipo": "propuesta", "codigo": 101, "nombre": "Siembra de primavera", "estaciones": ["primavera"],
      "parametros": [
        {"nombre": "% de mijo y panizo", "minimo": 0, "maximo": 100},
        {"nombre": "% de habas (p0 + p1 = 100)", "minimo": 0, "maximo": 100},
        {"nombre": "% de la superficie que pide cada casa", "minimo": 50, "maximo": 100}
      ],
      "opciones": [
        {"id": "a", "texto": "La mezcla de siempre", "parametros": [76, 24, 100], "por_defecto": true},
        {"id": "b", "texto": "Más mijo y panizo", "parametros": [85, 15, 100], "rebaja": null, "esfuerzo": 0, "riesgo": 0.3, "reparto": 0, "necesidad": {}},
        {"id": "c", "texto": "Más habas", "parametros": [60, 40, 100], "rebaja": null, "esfuerzo": 0, "riesgo": 0.2, "reparto": 0, "necesidad": {}},
        {"id": "d", "texto": "Menos campo y más tiempo para las cabañas", "parametros": [76, 24, 75], "rebaja": null, "esfuerzo": -0.3, "riesgo": 0.3, "reparto": 0, "necesidad": {"sin_techo": 0.5, "poca_comida": -0.6}}
      ],
      "rechazos": ["No hay simiente de habas para tanto.", "No hay simiente de mijo para tanto."],
      "certeza": "equilibrio"},
    {"id": "racion", "tipo": "propuesta", "codigo": 102, "nombre": "¿Se raciona hasta la siega?", "estaciones": ["primavera", "invierno"],
      "parametros": [
        {"nombre": "ración en % de la necesidad", "minimo": 80, "maximo": 100},
        {"nombre": "tirar de la bellota guardada (0 o 1)", "minimo": 0, "maximo": 1},
        {"nombre": "días (0 = hasta la primera cosecha del cereal de invierno)", "minimo": 0, "maximo": 120}
      ],
      "opciones": [
        {"id": "a", "texto": "Ración plena", "parametros": [100, 0, 0], "por_defecto": true},
        {"id": "b", "texto": "Ración prudente", "parametros": [90, 0, 0], "rebaja": [95, 0, 0], "esfuerzo": 0, "riesgo": -0.4, "reparto": 0.2, "necesidad": {"poca_comida": 0.6, "ninos": -0.3}},
        {"id": "c", "texto": "Ración corta y más bellota", "parametros": [80, 1, 0], "rebaja": [85, 1, 0], "esfuerzo": 0.2, "riesgo": -0.6, "reparto": 0.3, "necesidad": {"poca_comida": 0.8, "ninos": -0.6}}
      ],
      "certeza": "equilibrio"},
    {"id": "yunta", "tipo": "propuesta", "codigo": 103, "nombre": "Pedir una yunta prestada a Alto do Castro", "estaciones": ["primavera"],
      "parametros": [
        {"nombre": "castro al que se pide (id)", "castro": "vecino"},
        {"nombre": "días de préstamo", "minimo": 7, "maximo": 30},
        {"nombre": "jornadas que se ofrecen en su siega", "minimo": 4, "maximo": 20}
      ],
      "opciones": [
        {"id": "a", "texto": "Sí, a cambio de jornadas en su siega", "parametros": [1, 21, 10], "rebaja": [1, 14, 7], "esfuerzo": 0.2, "riesgo": 0, "reparto": 0.2, "necesidad": {"pocos_brazos": 0.5, "poca_comida": 0.2}},
        {"id": "b", "texto": "No", "parametros": null, "por_defecto": true}
      ],
      "rechazos": ["El castro viejo no la presta: la necesita para su labranza.", "En el castro viejo no hay yunta libre."],
      "certeza": "equilibrio"},
    {"id": "esfuerzo_siega", "tipo": "propuesta", "codigo": 104, "nombre": "Esfuerzo extra en la siega", "estaciones": ["verano"],
      "parametros": [
        {"nombre": "jornada máxima en horas (0 = sin esfuerzo extra; si no, 10–12)", "minimo": 0, "maximo": 12},
        {"nombre": "0 todos los días hasta acabar; 1 solo con amenaza de lluvia", "minimo": 0, "maximo": 1}
      ],
      "opciones": [
        {"id": "a", "texto": "Todos, con jornadas largas, hasta acabar", "parametros": [12, 0], "rebaja": [11, 0], "esfuerzo": 0.6, "riesgo": -0.5, "reparto": 0, "necesidad": {"poca_comida": 0.3, "ninos": -0.2}},
        {"id": "b", "texto": "Solo si amenaza lluvia", "parametros": [12, 1], "por_defecto": true},
        {"id": "c", "texto": "No", "parametros": [0, 0], "rebaja": null, "esfuerzo": -0.4, "riesgo": 0.5, "reparto": 0, "necesidad": {}}
      ],
      "certeza": "equilibrio"},
    {"id": "ayuda_siega", "tipo": "propuesta", "codigo": 105, "nombre": "Ayuda con Alto do Castro en la siega", "estaciones": ["verano"],
      "parametros": [
        {"nombre": "castro (id)", "castro": "vecino"},
        {"nombre": "jornadas que se ofrecen en su siega", "minimo": 0, "maximo": 40},
        {"nombre": "jornadas que se piden para la vuestra", "minimo": 0, "maximo": 40}
      ],
      "opciones": [
        {"id": "a", "texto": "Intercambio de jornadas, con la cuenta guardada", "parametros": [1, 20, 20], "rebaja": [1, 10, 10], "esfuerzo": 0.4, "riesgo": -0.1, "reparto": 0.6, "necesidad": {"pocos_brazos": -0.3}},
        {"id": "b", "texto": "Solo pedir", "parametros": [1, 0, 20], "por_defecto": true},
        {"id": "c", "texto": "Nada", "parametros": [1, 0, 0], "rebaja": null, "esfuerzo": 0.2, "riesgo": 0.3, "reparto": -0.4, "necesidad": {"pocos_brazos": -0.5}}
      ],
      "rechazos": ["En el castro viejo también están segando: no pueden dar tantas jornadas."],
      "certeza": "equilibrio"},
    {"id": "guardar", "tipo": "propuesta", "codigo": 106, "nombre": "¿Cuánto se guarda tras la siega?", "estaciones": ["verano"],
      "parametros": [
        {"nombre": "reserva para un año malo, en semanas de comida", "minimo": 0, "maximo": 12},
        {"nombre": "simiente de más para ampliar campos, en % de la superficie", "minimo": 0, "maximo": 50},
        {"nombre": "banquete de fin de siega (0 o 1)", "minimo": 0, "maximo": 1}
      ],
      "opciones": [
        {"id": "a", "texto": "Todo el año y simiente para ampliar campos, sin banquete", "parametros": [0, 40, 0], "rebaja": [0, 20, 0], "esfuerzo": 0.2, "riesgo": 0.2, "reparto": -0.4, "necesidad": {"poca_comida": -0.4}},
        {"id": "b", "texto": "Lo justo, y un banquete de fin de siega", "parametros": [0, 0, 1], "por_defecto": true},
        {"id": "c", "texto": "Además, una reserva para un año malo", "parametros": [8, 0, 1], "rebaja": [4, 0, 1], "esfuerzo": 0, "riesgo": -0.6, "reparto": 0, "necesidad": {"poca_comida": -0.5, "ninos": -0.2}}
      ],
      "certeza": "equilibrio"},
    {"id": "siembra_invierno", "tipo": "propuesta", "codigo": 107, "nombre": "Siembra de invierno", "estaciones": ["otono"],
      "parametros": [
        {"nombre": "% de la superficie que pide cada casa", "minimo": 40, "maximo": 100},
        {"nombre": "% de escanda; el resto, cebada", "minimo": 30, "maximo": 90}
      ],
      "opciones": [
        {"id": "a", "texto": "Mantener lo sembrado este año (y comer el resto)", "parametros": [70, 60], "rebaja": [85, 60], "esfuerzo": -0.3, "riesgo": 0.4, "reparto": 0, "necesidad": {"poca_comida": 0.7}},
        {"id": "b", "texto": "Ampliar hasta lo que pide cada casa", "parametros": [100, 60], "por_defecto": true},
        {"id": "c", "texto": "Ampliar, con más escanda", "parametros": [100, 80], "rebaja": [100, 70], "esfuerzo": 0, "riesgo": 0.2, "reparto": 0, "necesidad": {}},
        {"id": "d", "texto": "Ampliar, con más cebada", "parametros": [100, 40], "rebaja": [100, 50], "esfuerzo": 0, "riesgo": 0.2, "reparto": 0, "necesidad": {}}
      ],
      "rechazos": ["No hay grano bastante: habría que comerse la simiente."],
      "certeza": "equilibrio"},
    {"id": "bellota", "tipo": "propuesta", "codigo": 108, "nombre": "Bellota", "estaciones": ["otono"],
      "parametros": [
        {"nombre": "reserva de bellota que busca cada casa, en semanas de su comida", "minimo": 2, "maximo": 10}
      ],
      "opciones": [
        {"id": "a", "texto": "Lo normal", "parametros": [3], "por_defecto": true},
        {"id": "b", "texto": "Mucha, como reserva de año malo", "parametros": [8], "rebaja": [5], "esfuerzo": 0.4, "riesgo": -0.6, "reparto": 0, "necesidad": {"poca_comida": 0.4}}
      ],
      "certeza": "equilibrio"},
    {"id": "ganado_invierno", "tipo": "propuesta", "codigo": 109, "nombre": "Ganado que pasa el invierno", "estaciones": ["otono"],
      "parametros": [
        {"nombre": "cambio en lo que se sacrifica, en puntos del % del rebaño", "minimo": -10, "maximo": 10}
      ],
      "opciones": [
        {"id": "a", "texto": "Guardar más animales", "parametros": [-10], "rebaja": [-5], "esfuerzo": 0.2, "riesgo": 0.4, "reparto": 0, "necesidad": {"ganado": 0.4, "poca_comida": -0.4}},
        {"id": "b", "texto": "Lo de cada casa", "parametros": [0], "por_defecto": true},
        {"id": "c", "texto": "Sacrificar más (carne y banquete de matanza)", "parametros": [10], "rebaja": [5], "esfuerzo": 0, "riesgo": -0.3, "reparto": 0.3, "necesidad": {"poca_comida": 0.5, "ganado": -0.4}}
      ],
      "certeza": "equilibrio"},
    {"id": "obra", "tipo": "propuesta", "codigo": 110, "nombre": "La obra común del invierno", "estaciones": ["invierno"], "jornadas_por_tramo": {"1": 400, "2": 150, "3": 250},
      "parametros": [
        {"nombre": "obra: 1 parapeto o cerca del recinto, 2 fosas para grano, 3 cercado para el ganado de noche", "minimo": 1, "maximo": 3},
        {"nombre": "tramos", "minimo": 1, "maximo": 2},
        {"nombre": "plano (0 por ahora)", "minimo": 0, "maximo": 0}
      ],
      "opciones": [
        {"id": "a1", "texto": "Parapeto, un tramo", "parametros": [1, 1, 0], "rebaja": null, "esfuerzo": 0.5, "riesgo": -0.2, "reparto": 0.4, "necesidad": {}},
        {"id": "a2", "texto": "Parapeto, dos tramos", "parametros": [1, 2, 0], "rebaja": [1, 1, 0], "esfuerzo": 0.9, "riesgo": -0.3, "reparto": 0.5, "necesidad": {}},
        {"id": "b1", "texto": "Fosas para grano, un tramo", "parametros": [2, 1, 0], "rebaja": null, "esfuerzo": 0.3, "riesgo": -0.4, "reparto": 0.2, "necesidad": {"poca_comida": 0.2}},
        {"id": "b2", "texto": "Fosas para grano, dos tramos", "parametros": [2, 2, 0], "rebaja": [2, 1, 0], "esfuerzo": 0.5, "riesgo": -0.5, "reparto": 0.3, "necesidad": {"poca_comida": 0.2}},
        {"id": "c1", "texto": "Cercado para el ganado, un tramo", "parametros": [3, 1, 0], "rebaja": null, "esfuerzo": 0.4, "riesgo": -0.3, "reparto": 0.3, "necesidad": {"ganado": 0.5}},
        {"id": "c2", "texto": "Cercado para el ganado, dos tramos", "parametros": [3, 2, 0], "rebaja": [3, 1, 0], "esfuerzo": 0.7, "riesgo": -0.4, "reparto": 0.4, "necesidad": {"ganado": 0.6}},
        {"id": "d", "texto": "Ninguna: cada casa a lo suyo", "parametros": null, "por_defecto": true}
      ],
      "rechazos": ["Ya hay una obra común sin acabar."],
      "certeza": "equilibrio"},
    {"id": "roturar", "tipo": "propuesta", "codigo": 111, "nombre": "Roturar monte en enero", "estaciones": ["invierno"],
      "parametros": [
        {"nombre": "superficie en décimas de hectárea", "minimo": 5, "maximo": 20}
      ],
      "opciones": [
        {"id": "a", "texto": "Sí, 1 ha para el año que viene", "parametros": [10], "rebaja": [5], "esfuerzo": 0.5, "riesgo": -0.2, "reparto": 0, "necesidad": {"ganado": -0.4, "poca_comida": 0.2}},
        {"id": "b", "texto": "No", "parametros": null, "por_defecto": true}
      ],
      "certeza": "equilibrio"},
    {"id": "banquete", "tipo": "propuesta", "codigo": 112, "nombre": "Banquete del solsticio", "estaciones": ["invierno"],
      "parametros": [
        {"nombre": "lo que aporta cada casa, en días de su comida", "minimo": 1, "maximo": 3}
      ],
      "opciones": [
        {"id": "a", "texto": "Sí, cada casa aporta", "parametros": [2], "rebaja": [1], "esfuerzo": 0, "riesgo": 0.2, "reparto": 0.7, "necesidad": {"poca_comida": -0.6, "ninos": 0.1}},
        {"id": "b", "texto": "No", "parametros": null, "por_defecto": true}
      ],
      "certeza": "equilibrio"}
  ]
}```

> **Nota de Iria (historia), 16-12-2026: revisión de las 23 frases y de la certeza.** Veredicto: **apto con cambios.** Ninguna frase nombra dioses, cargos ni instituciones, y casi todas siguen la guía de habla (`../historia/guia-de-habla.md` §2: sobrio, concreto, de su mundo). Cambios (solo el `texto`, el resto del registro igual):
> 1. `frase_riesgo_atrevida_a_favor`: «Quien no arriesga no gana.» es un refrán castellano de hoy, muy reconocible; suena a lema. **Texto nuevo:** «El que no sale al monte no trae caza.»
> 2. `frase_riesgo_prudente_en_contra`: «jugársela» es coloquial de hoy (guía §2.1). **Texto nuevo:** «Si sale mal, no tenemos con qué remediarlo.»
> 3. `frase_necesidad_poca_comida_en_contra`: «permitírselo» suena a cuentas de casa con dinero (guía §3.5). **Texto nuevo:** «Con lo poco que nos queda, no podemos.»
> 4. `frase_necesidad_poca_comida_a_favor`: «llegar» se queda colgado. **Texto nuevo:** «Con lo que queda en mi casa, esto nos ayuda a llegar a la cosecha.»
>
> **Certeza:** bien marcadas como `reconstruccion` el cupo, `peso_base` y `peso_edad`. `edad_minima_cabeza` dice también quién vota, que es organización: el número puede quedarse en `equilibrio`, pero la nota debería decir «que voten los cabezas de casa es reconstrucción (0012 §3)». En la fuente `decision_asamblea`, Vilarinho da Furna es una aldea del s. XX (Dias 1948): conviene añadir «analogía etnográfica del s. XX» a la cita, como hace `cooperacion-y-conflicto.md`. Fuera de las frases: el «Banquete del solsticio» vale, pero solo como reconstrucción (banquetes en Estrabón III 3, 7; ligarlos al solsticio no tiene fuente: `guerra-creencias-y-comercio.md`), y así debe decirlo el códice. «1 ha» y los % están bien en las opciones: son voz de la interfaz, no de una persona (guía §1).

## 7. Juicio de jugador sobre la etapa 1

**Lo que funciona:** arranca solo, el año pasa en cinco comandos, el parte es corto, cada orden dice qué fue de ella y por qué, y la repetición por guion es sólida. Ver a Reburrus construir por la mañana y acarrear leña por la tarde ya da la sensación de gente viva.

**Lo que confunde o sobra** (peticiones a Antía para el parte; interfaz, provisional P95–P96):
1. **«Descansar 9» la mañana del día 0 se lee como absurdo.** Son 7 niños de 0 a 8 años y un adulto. El parte debe separarlos: una fila «Los pequeños (menos de 6 años): N», fuera de las actividades, y para los de 6 a 11 años «descansar» se muestra como **«jugar»** (solo en la interfaz; el código de actividad no cambia). Así «Descansar» queda para adultos y mayores, y un número alto ahí sí dice algo.
2. **«además, Hilar y tejer 7»** no se entiende. Mejor: «Cuidar 7 (y 7 hilan mientras tanto)».
3. **Órdenes con cifras crudas** (`orden techo 50 0 0 0`): para la etapa 2 hace falta **`proponer <propuesta> <letra> [insistir]`** con las opciones del catálogo y **`sondear <propuesta> <letra>`**, que enseña la tabla de posturas de §2.3 de «Un año». `orden` queda para pruebas. Y en la víspera, el parte enseña ya el menú de la asamblea, con «lo que harían sin ti» marcado.
4. **Las muertes de bebés** salen como «de 0 años»: mejor «a las 8 semanas de nacer» y, como pide §2.2, con su causa en una palabra («de unas fiebres»), con respeto y sin detalle.
5. **El parte diario repite cifras casi iguales.** Con `seguir` (P94) se verá poco; en la parada, mejor una línea de lo que **cambió** desde la anterior («Ya no se siembra: ahora se siega») que la tabla completa.
6. **9 casas, no 6.** Hay casas de una persona (Medamus, 19 años, solo). Con peso 1 cada una, la asamblea de 9 cabezas con dos chavales de 19 y 22 votando igual que una casa de 5 se verá rara. Lo arreglan las casas de 0012 (los solteros jóvenes viven con sus padres o parientes); si no, lo hablo con Iria.

## 8. Riesgos

- Sin comida, las asambleas del primer prototipo serán previsibles (§5).
- 23 frases para todas las razones pueden sonar repetidas en tres o cuatro asambleas: si pasa, frases por propuesta (el esquema ya lo permite con `cual`).
- Enseñar normas sin efecto puede frustrar si se alarga: la comida (H1.5, punto 5) debe seguir de cerca a la asamblea.

## 9. Preguntas para el director

Ninguna de rumbo: todo esto es detalle y va como provisional (P89–P96).
