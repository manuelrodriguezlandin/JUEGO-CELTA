# 0006 · Lector de JSON propio en el núcleo

- **Fecha:** 2026-12-09
- **Estado:** aceptada
- **Tipo:** técnica

## Contexto

Los datos del juego (épocas, cultivos, demografía, edificios…) viven en `data/` como JSON (ADR 0003). El núcleo tiene que leerlos. La regla de determinismo (ADR 0005, punto 4) exige que los decimales de los datos se conviertan a coma fija **sin pasar por `double`**, porque la conversión de texto a número con decimales puede variar entre plataformas y, sobre todo, pierde exactitud.

## Decisión

Un lector de JSON pequeño y propio (`sim/include/galsim/json.hpp`, unas 400 líneas con pruebas), de solo lectura:

1. **Los números se guardan como el texto original** y se convierten a petición: `as_int()` (enteros exactos) o `as_fixed()` (decimales simples con `Fixed::parse`). Los exponentes (`1e3`) son JSON válido, pero no se aceptan como valores de juego.
2. **Los objetos conservan el orden del archivo**, así que recorrerlos es determinista.
3. **Entrada estricta**, con línea y columna del error: rechaza claves repetidas, comas finales, comentarios, caracteres de control en textos, sustitutos Unicode sueltos y anidamientos de más de 64 niveles. Acepta la marca BOM de UTF-8.
4. Sin excepciones en el análisis: devuelve un resultado o un error.

## Alternativas consideradas

- **nlohmann/json** (MIT): muy cómoda, pero convierte los números a `double` (habría que usar su interfaz SAX para recuperar el texto) y es una cabecera de casi 1 MB.
- **RapidJSON** (MIT): tiene la opción de leer números como texto, pero su última versión publicada es antigua y suele dar avisos en compiladores modernos, incompatibles con nuestra regla de avisos como errores.
- **simdjson** (Apache 2.0): muy rápida, pero orientada a `double` y desproporcionada para unos pocos megas de datos que se leen al arrancar.

## Consecuencias

- Cero dependencias nuevas y control total del formato de los números.
- El lector valida la sintaxis; el contenido (certeza, fuentes, rangos) lo validan `tools/validar_datos.py` y, al cargarlos, los sistemas que usen cada archivo.
- Si algún día hiciera falta escribir JSON desde el núcleo (no previsto: los informes los genera cada herramienta), se añadiría aparte.
