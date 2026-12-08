# Datos del juego

Todo lo que es contenido o equilibrio (épocas, edificios, herramientas, recetas, cultivos, animales, valores de simulación, sucesos históricos…) vive aquí, **fuera del código**, en archivos JSON en UTF-8. El núcleo de simulación los lee; así se pueden revisar y ajustar sin programar.

## Formato

```json
{
  "esquema": "epoca",
  "version": 1,
  "registros": [
    {
      "id": "hierro_ii",
      "certeza": "consenso",
      "fuentes": ["gonzalez_ruibal_2007"],
      "nota": "Explicación breve para el códice o para quien revise el dato."
    }
  ]
}
```

- `id`: identificador único dentro del archivo, en minúsculas y sin espacios.
- `certeza`: una de
  - `consenso` — hay acuerdo académico;
  - `debatido` — hay posturas enfrentadas (el registro debe explicar cuáles en `nota` o en el documento de historia correspondiente);
  - `reconstruccion` — hueco rellenado con analogías justificadas;
  - `equilibrio` — valor de diseño de juego sin pretensión histórica (no necesita fuente).
- `fuentes`: lista de identificadores de `data/fuentes.json`. Obligatoria salvo en `equilibrio`.

`data/fuentes.json` es el registro de fuentes: `id`, `cita` (referencia completa), `url` (si la hay) y `verificada` (`true` solo si alguien del estudio la ha consultado de verdad).

## Validación

```bash
python3 tools/validar_datos.py
```

La integración continua (CI) lo ejecuta en cada cambio y falla si algún dato no tiene certeza o cita una fuente que no existe.
