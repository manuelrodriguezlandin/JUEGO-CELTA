# 0022 · Cola de órdenes del jugador en el núcleo

- **Tipo:** técnica
- **Fecha:** 2026-12-15
- **Estado:** aceptada (en la rama `claude/un-ano-en-castrolandin` hasta que Breogán la integre)

## Contexto

«Un año en Castrolandín» ([0020](0020-ronda-8-rumbo-del-estudio.md) §1) necesita que el jugador influya en la simulación (propuestas a la asamblea en cada estación) sin romper el determinismo: misma semilla y mismas órdenes ⇒ misma partida. Unreal usará la misma vía. Además, el gestor influye pero no decreta ([0018](0018-relaciones-parejas-cooperacion-y-huerfanos.md) §10): una orden es una propuesta que la simulación puede rechazar.

## Decisión

1. **Una sola puerta de entrada** para lo que hace el jugador: `World::submit_order` (`sim/include/galsim/orders.hpp`). Una orden lleva el día en que se aplica (siempre posterior a hoy), un tipo (`order_kind`, solo se amplía), un sujeto (persona, casa o asentamiento, según el tipo) y 4 parámetros enteros (o `Fixed` en crudo). Recibe un número denso (1, 2, 3…) que no se reutiliza.
2. **Cuándo y en qué orden:** al empezar su día, antes de que corra ningún sistema, en orden (día, número). El mundo ofrece cada orden a sus sistemas en el orden de registro (`System::on_order`); el primero que la reconoce la aplica o la rechaza con un motivo (`order_reason`). Si nadie la reconoce, se rechaza con `kUnknownKind`.
3. **Trazabilidad:** cada resultado va al registro de sucesos (`kOrderApplied` = 6, `kOrderRejected` = 7 con el motivo, `kOrderCancelled` = 8). Las órdenes pendientes se pueden anular. Las del día se sacan de la cola de una en una, así que un sistema que está aplicando una orden puede anular otra posterior del mismo día; la que se está aplicando ya no se puede anular.
4. **Partida guardada y huella:** la cola entera (pendientes y resueltas) entra en la huella y en la partida guardada (formato 6). Las partidas de formato 5 siguen cargando, sin órdenes.
5. **Una partida sin órdenes no cambia:** la cola solo entra en la huella si alguna vez recibió una orden, así que las huellas de oro no cambian.
6. **Tipos de momento:** solo `kMarker` (1), que no cambia la simulación (marca en la crónica y prueba de la tubería), y un rango reservado a las pruebas (`0xFFFF0000` en adelante), que `submit_order` rechaza; las pruebas entran por `submit_test_order`. Los tipos de la asamblea (siembra, reservas, obras, esfuerzo extra) los añadirá el sistema que los trate cuando el diseño de Roi esté aprobado.
7. **Interfaz C** (sin cambio incompatible, `GALSIM_API_VERSION` sigue en 1): `galsim_world_submit_order`, `galsim_world_cancel_order`, `galsim_world_order_count` y `galsim_world_order`, con estructuras de tamaño fijo comprobado en `c_api_smoke`.
8. **Línea de comandos:** `galsim --ordenes archivo.json` (`"dia"` 1 = el día siguiente al inicio de la partida). El lector es estricto: una clave desconocida (una errata como `"parametro"`) es un error, no se ignora.

## Motivo

- Es el patrón de los juegos deterministas con repetición (entrada con fecha + simulación pura): sirve igual para el prototipo en texto, para Unreal, para repetir una partida y, en el futuro, para multijugador.
- Que los sistemas reclamen sus órdenes evita un `switch` central que haya que tocar con cada mecánica nueva.
- Guardar también las resueltas deja la historia de lo que pidió el jugador (crónica, códice, depuración) a un coste mínimo: 61 bytes por orden.

## Alternativas descartadas

- **Órdenes como llamadas directas a los sistemas:** no se guardan ni se repiten y saltan el orden del día.
- **Aplicarlas al final del día:** el jugador vería efectos un día tarde y mezclaría su entrada con lo que ya ha pasado ese día.
- **Meter la cola vacía en la huella:** habría cambiado todas las huellas de oro sin ganar nada.
