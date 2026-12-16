# JUEGO-CELTA · Juego de la Galicia prerromana (nombre provisional pendiente)

> **© 2026 · Todos los derechos reservados.** Este repositorio es público solo para consulta: **no es software libre**. No se permite copiar, modificar, redistribuir ni reutilizar su contenido (tampoco para entrenar modelos de IA) sin permiso escrito del titular. Ver [`LICENSE.md`](LICENSE.md).


Juego de gestión y estrategia hiperrealista ambientado en la Galicia prehistórica y protohistórica, del Neolítico a la conquista romana. Visión completa en [`docs/vision.md`](docs/vision.md).

- **Estado del proyecto:** [`docs/ESTADO.md`](docs/ESTADO.md)
- **Biblia histórica:** [`docs/historia/`](docs/historia/)
- **Diseño de sistemas:** [`docs/diseno/`](docs/diseno/)
- **Decisiones:** [`docs/decisiones/`](docs/decisiones/) (y preguntas abiertas en [`pendientes.md`](docs/decisiones/pendientes.md))
- **Glosario:** [`docs/glosario.md`](docs/glosario.md)

## Compilar y probar el núcleo de simulación

Requisitos: CMake ≥ 3.24, Ninja y un compilador C++20 (GCC 12+, Clang 16+ o Visual Studio 2022).

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./build/debug/sim/galsim --seed 42 --start-bce 300 --years 50
```

Más detalles técnicos en [`.claude/rules/tecnico.md`](.claude/rules/tecnico.md).

## Licencia

Repositorio público solo para consulta, **con todos los derechos reservados**: no es software libre ni de código abierto, no se concede ninguna licencia de uso y no se aceptan contribuciones externas. Las condiciones completas están en [`LICENSE.md`](LICENSE.md). El contenido de terceros conserva su licencia ([`docs/licencias.md`](docs/licencias.md)).
