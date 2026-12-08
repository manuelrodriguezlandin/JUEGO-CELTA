# Licencias de terceros

Todo recurso o código ajeno que entra en el repositorio se anota aquí **antes** de integrarlo: qué es, de dónde viene, licencia, dónde está y para qué se usa. Solo se admiten licencias claras y compatibles (CC0, MIT, BSD, Apache 2.0, contenido de Fab con licencia válida para el proyecto, o material propio). Nada extraído de otros juegos.

## Código

| Componente | Versión | Licencia | Origen | Ubicación | Uso |
|---|---|---|---|---|---|
| doctest | 2.4.11 | MIT | https://github.com/doctest/doctest | `third_party/doctest/` (incluye `LICENSE.txt`) | Pruebas automáticas del núcleo |

## Algoritmos implementados por el estudio a partir de referencias públicas

| Algoritmo | Referencia | Estado legal | Ubicación |
|---|---|---|---|
| xoshiro256** 1.0 | D. Blackman y S. Vigna (2018), https://prng.di.unimi.it/ | Algoritmo de dominio público; implementación propia | `sim/src/random.cpp` |
| SplitMix64 | G. Steele, D. Lea y C. Flood (2014) | Algoritmo publicado; implementación propia | `sim/src/random.cpp` |

## Datos geográficos

_Pendiente (fase "mapa real"): modelos de elevación, hidrografía y costa con licencia compatible (p. ej. IGN/CNIG, Copernicus). Cada conjunto se anotará aquí con su licencia y condiciones de atribución._

## Recursos gráficos y sonoros

_Ninguno todavía._
