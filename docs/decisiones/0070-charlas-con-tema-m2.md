# 0070 · Charlas con tema de Una vida (M2): cómo está hecho

- **Fecha:** 2026-12-18 · **Quién:** Antía (programación) · **Estado:** aceptada (técnica); el equilibrio, provisional hasta que Roi vea las cifras.
- **Diseño:** `docs/diseno/conversacion.md` §12–§13; frases en `docs/diseno/conversacion-frases.md` (revisión de Iria).

## Qué se ha hecho

- **Datos:** `data/charla.json` (esquema `charla`) se genera desde las frases con `tools/charla_desde_frases.py` (no se edita a mano): parámetros (`registros`), los 10 temas con sus tres respuestas y réplicas, y 51 plantillas de M2 (más `sin_tema`). Las de M2b (1k, 1l, 7h–7l, 8g, tema 10) se saltan hasta que haya sus datos. Cargador `load_talk` (`talk.hpp`, tabla `kTalkParameters` gemela de `TALK_PARAMETERS`) y reglas en `validar_datos.py` (condiciones de la lista cerrada, fuentes, 3 respuestas con una por defecto, mínimo de 6 textos, palabras de la guía §3.8 como aviso).
- **Núcleo:** todo en `LifeSystem` (`sim/src/life_talk.cpp`), que sigue sin estado en El común. Cada día lee los sucesos del día anterior (copia) y el estado de hoy (tiempo, faena que se acerca, obra de una casa con pocos brazos) y los guarda como hechos con su vigencia; sortea tema y quién lo trae con el flujo `TALK` (`talk_stream_key`) por franja; respuesta con la orden 607 `kTalkAnswer` (o la por defecto al dormir); compromisos que la agenda pone como rutina del día siguiente (`promise_in`) y se juzgan ese día. Sucesos 33 `kTalk`, 34 `kTalkAnswer`, 35 `kPromise`; causas de confianza 7–10. La confianza de las charlas la guarda la vida (`talk_trust`) y la escribe en todos los de la casa; **la asamblea aún no la suma** (pendiente, cambia votos).
- **Guardado:** sección M2 al final del bloque de la vida, solo si hay algo (huella de `charla.json`, hechos, lo sabido, compromisos, lo dicho en 7 días, confianza). Un bloque de antes carga.
- **Texto:** `talk_text.cpp` rellena los huecos, enseña las respuestas de la charla que corta («responder [n] <1-3>») y la línea de la que no corta; `sabes` lista lo sabido y los compromisos; `--pruebas` enseña tema, plantilla, texto, condición y grado.
- **Criterios:** `galsim_life_criteria --charla` (CH1–CH4, CT7–CT9, CT12–CT14).

## Lo que no está (y por qué)

- `harvested_today` (comida) y «obra sin material del montón» (construcción) no se han añadido para no tocar otros sistemas mientras la 4a está abierta: 1d sale sin coletilla y 4g y 9c no salen. 9a (cuidar un niño mañana) tampoco: hace falta que la agenda diga cuándo falta quien cuide (P505 d).
- `p_charla` y `charlas_que_cortan` siguen en `vida.json` (moverlos cambia su huella); el tema 5 no corta porque en Una vida no hay propuestas.

## Huellas

- El común y todas las pruebas de oro: **no cambian**.
- Una vida: cambia a propósito (charlas con tema, sus sucesos y su sorteo). Las pruebas de M1 que fijan las charlas sin tema apagan los temas con `set_talk_enabled(false)`.

## Coste

`galsim_bench --fundacion --vida --perfil`: la vida pasa a unos 9 µs por día (130 ns por persona-día de media del castro), con la máquina compartida.

## Oferta de charlas (Roi, 18-12-2026; P923–P928)

Con lo medido (0,46 charlas con tema al día) la oferta no llega. Decisión de detalle, provisional, en `docs/diseno/conversacion.md` §12.7: las fuentes que faltan (9a, 4g/9c, `harvested_today`), los parientes cercanos pueden contar la obra y lo visto en un encargo, una segunda voz acotada (de «se dice» a «lo vio», con la condición `primera_vez` que marca Iria), la línea de compañía de M1 cuando no hay tema (no corta y no es charla) y `mult_casa` 1,3. Criterios: CH1 sin las líneas de compañía, CH5 0,8–3, CT7 con la ayuda (0,2–1) y CT15 nueva. Orden de medida y cifras esperadas, en §12.7.
