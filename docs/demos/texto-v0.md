# Demo · Prototipo en texto v0 de «Un año en Castrolandín» (etapa 1)

_La etapa 2 (la asamblea) está en [texto-v1.md](texto-v1.md); esta página describe la etapa 1._

_Antía, 16-12-2026. Rama `claude/texto-v0`. Decisión técnica: [0027](../decisiones/0027-prototipo-en-texto-etapa-1.md)._

## Qué es

El primer armazón jugable del año en Castrolandín. Empieza el 20 de marzo de 300 a. C., el día en que las familias que salen de Alto do Castro suben al cerro, y te deja avanzar día a día, por semanas o de estación en estación. En cada parada te cuenta la fecha, cuánta gente hay en cada castro, qué hace hoy la gente de Castrolandín (por la mañana, por la tarde y en la velada) y qué ha pasado desde la última vez: nacimientos, muertes, parejas, mudanzas y lo que pasó con tus órdenes.

**Lo que aún no hay:** asambleas, dilemas, comida, campos ni tiempo. Ya puedes dar las 17 órdenes del diseño de Roi (las propuestas de cada asamblea y las respuestas a los dilemas), y el núcleo las recibe el día que toca, pero las rechaza con un motivo claro («todavía no se puede tratar: el sistema que la lleva aún no existe»). La única orden que hoy hace algo es `marca`, que deja una señal en la crónica. Las mecánicas llegan en las etapas siguientes.

## Cómo jugarlo

### En Linux (o en la nube)

```bash
cmake --preset debug && cmake --build --preset debug
./build/debug/sim/galsim_texto                                    # jugar con el teclado
./build/debug/sim/galsim_texto --guion sim/tests/guiones/un_ano.txt   # ver un año ya jugado
```

### En Windows (sin probar todavía: la comprobación automática de Windows está parada)

1. Necesitas Visual Studio con C++ y CMake, que ya están en la lista de `docs/tareas-pc.md` (§2). El ajuste `windows` del proyecto espera Visual Studio 2022; si instalas el 2026, avísanos y lo cambiamos.
2. Abre «Developer PowerShell for VS», ve a la carpeta del proyecto y escribe:
   ```
   cmake --preset windows
   cmake --build --preset windows
   .\build\windows\sim\Release\galsim_texto.exe
   ```
3. Si los acentos salen mal, escribe antes `chcp 65001` en la misma ventana. Los comandos del juego no llevan acentos, así que se pueden escribir igual.

### Qué escribir

| Comando | Qué hace |
|---|---|
| `dia` o `dia 5` | avanza un día (o cinco) y da el parte |
| `semana` o `semana 3` | avanza una semana (o tres) |
| `estacion` | avanza hasta la víspera de la siguiente estación (las asambleas son el primer día de cada una) |
| `agenda` | qué hace hoy cada persona de Castrolandín, casa por casa |
| `agenda Reburrus` o `agenda 7` | qué hace hoy una persona (por su nombre o su número) |
| `gente` | quién vive en cada castro, con su edad y su pareja |
| `ordenes` | las órdenes que puedes dar y qué significa cada número |
| `orden techo 50 0 0 0` | propone en la asamblea de mañana que la mitad de los brazos vayan a las cabañas |
| `orden racion 90 0 0 0 en=3` | lo mismo, para dentro de tres días |
| `mis-ordenes` | las órdenes que has dado y qué fue de cada una |
| `huella` | un número que resume la partida entera (para comprobar repeticiones) |
| `fin` | termina; te dice dónde quedaron grabadas tus órdenes y cómo repetir la partida |

Un año completo: escribe `estacion` cuatro veces y `dia` una vez más (365 días).

## En qué fijarse

1. **El parte se lee de un tirón.** ¿Entiendes, sin explicaciones, qué hace la gente hoy y qué ha pasado? Las actividades y los lugares salen de `data/actividades.json`, con los nombres que puso Roi.
2. **Las órdenes llegan y se contestan.** Da una orden la víspera de una asamblea (`estacion` y después, por ejemplo, `orden siembra-invierno 100 80`) y avanza un día: verás que se trató ese día y por qué se rechazó. Esa es la tubería por la que pasarán las asambleas de verdad.
3. **Repetir es exacto.** Al terminar, el juego escribe tus órdenes en `ordenes-partida.json` y te da el comando para repetir la partida (`galsim_texto --repetir ordenes-partida.json --dias N`). La «huella final» de la repetición tiene que ser igual a la tuya. Así podremos jugar contigo por chat: tú contestas y yo reproduzco exactamente tu año.
4. **El ritmo.** Con `estacion` un año se pasa en un minuto; con `dia`, se ve la vida cotidiana. Dinos qué ritmo te parece el bueno para cuando haya asambleas.

## Comprobaciones automáticas

- `ctest` incluye `texto_repeticion`: juega el año de `sim/tests/guiones/un_ano.txt` y comprueba que la repetición con `galsim_texto --repetir` y con `galsim --agenda --ordenes` da la misma huella.
- `test_text_game.cpp`: una partida por comandos se repite desde sus órdenes; el juego es determinista; los comandos erróneos se explican y no cambian nada.
