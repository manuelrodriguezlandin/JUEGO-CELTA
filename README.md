# JUEGO-CELTA · Juego de la Galicia prerromana (nombre provisional pendiente)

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

Repositorio público para consulta, **con todos los derechos reservados**: no es software libre. Ver [`LICENSE.md`](LICENSE.md). El contenido de terceros conserva su licencia ([`docs/licencias.md`](docs/licencias.md)).
