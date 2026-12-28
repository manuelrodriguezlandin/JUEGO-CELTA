# 0098 · Preguntas 64–67: decidir con tarjetas, poco texto, guía que se elige y mecánicas en pausa

- **Fecha:** 28-12-2026
- **Quién decide:** el director («64a 65a 66a 67a»).
- **Estado:** en vigor.

## Contexto

El director probó el juego y dijo: «no es intuitivo jugar, tomas una decisión o quieres hacer algo y ves textos larguísimos y parece imposible tomar una decisión».

Lo medimos:
- **Roi** (`diseno/interfaz-decidir.md`): el día 0 salen 1 050 palabras antes de poder hacer nada, con tres decisiones a la vez y 11 instrucciones de qué escribir.
- **Uxía** (`qa/qa-decidir.md`): Una vida se lee bien, unas 45 palabras por franja. El común no:
  - la víspera de la asamblea, 760 palabras hasta la primera opción;
  - un robo, entre 496 y 858 palabras;
  - el sitio de la cabaña, 841 palabras;
  - la llegada de gente de fuera ni siquiera para el tiempo;
  - la mitad de lo que se puede hacer no lo ofrece nadie: hay que saber que existe y escribir la orden.

La causa es que Unreal enseña tal cual el texto de la versión de consola. Las maquetas de Xoán (`capturas/maqueta/decidir-*.png`) enseñan el antes y el después. Los cinco departamentos eligieron la **a** en las cuatro preguntas.

## Decisión

1. **64 a · Una decisión es una tarjeta.** Lleva:
   - un título de 5 palabras como mucho y la situación en 1–2 líneas;
   - de 2 a 4 botones, cada uno con un verbo y lo que traerá según lo que sabe tu gente;
   - «si no decides», con uno de los botones marcado como lo que harán;
   - un «¿por qué?» plegado, que abre el texto entero de hoy.

   Nunca se escribe una orden en Unreal. La tarjeta sale del mismo núcleo que el texto y `galsim_texto` también la imprime, así que no hay dos fuentes de verdad; cada botón lleva dentro la orden que compone el núcleo.
2. **65 a · Poco texto sin pedirlo:** la tarjeta (60 palabras como mucho) y como mucho 5 novedades cortas con icono. Al empezar la partida, 150 palabras como mucho. Lo demás queda a un clic («¿por qué?», la Crónica). La densidad completa puede quedar más adelante en Opciones.
3. **66 a · La guía del primer año se elige al empezar:** «Sí, guíame» (ocho pasos según la estación), «Solo consejos» o «No». Siempre, también sin guía, hay un recuadro «Lo que toca» con hasta 3 cosas pendientes y un botón «Cómo». La partida es la misma con guía o sin ella.
4. **67 a · Las mecánicas nuevas quedan en pausa** hasta que las cinco primeras paradas estén en tarjeta en el texto y en Unreal, y una persona nueva juegue el primer año sin escribir nada y sin ayuda. Las cinco son el día 0, la asamblea, la comida, el robo de noche y los encargos.
   - Solo se arreglan fallos, y la CI en rojo sigue yendo primero.
   - El arte de 0095 sigue: Fab, MetaHuman y peinados.
   - La E4b–d, CF18-c/d y las QA de mecánicas nuevas esperan.

## Condición de Iria

La tarjeta nunca afirma más que el texto entero. Lo que esté marcado como [DEBATIDO] o [RECONSTRUCCIÓN] no se presenta como un hecho en la versión corta, y el «¿por qué?» lleva al códice. La guía explica una vez qué significan las marcas de certeza.

## Coste y orden (Antía)

| Parte | Días |
|---|---|
| Base en el núcleo: `TextGame::cards()`, clave estable en el día, la orden compuesta por el núcleo, `1`/`2`/`3` y `porque` en `galsim_texto` | unos 3 |
| Herramienta `--tarjetas`, con los criterios TJ de Roi | 1,5 |
| Las cinco primeras paradas (la asamblea, la más cara: 2) | unos 6 |
| La capa de Unreal (solo se prueba en el PC) | 2–3 |
| «Lo que toca» y la guía | 3–4 |

En total, unos 15–18 días. Las frases cortas de Iria llevan 2–3 días para las cinco primeras. `c_game.h` solo se amplía (`galsim_game_cards`, `galsim_card`, `galsim_card_option`, `galsim_game_card_text`, `galsim_game_choose`), sin subir `GALSIM_API_VERSION`.

El orden de las paradas: día 0, asamblea, comida, robo de noche, encargos; después, la llegada, el caso del robo y las charlas de Una vida.

## Criterio de hecho

Lo comprueban la herramienta `--tarjetas` y una partida de un jugador nuevo:
- **TJ:** 60 palabras visibles por tarjeta como mucho, 1–2 clics hasta actuar y 0 órdenes escritas en Unreal.
- Al empezar, 150 palabras como mucho.
- Una persona nueva juega el primer año sin escribir nada y sin ayuda. La QA la hace Uxía, primero en el texto y después en el PC.
