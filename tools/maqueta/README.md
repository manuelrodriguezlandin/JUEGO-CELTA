# Maqueta visual de Castrolandín

Capturas aproximadas del castro sobre el relieve real, generadas en la nube sin Unreal, para enseñar al director cómo se organiza la escena. **No es el aspecto final del juego**: los gráficos reales se harán en Unreal Engine en el PC del director.

- `relieve.py`: baja las teselas de relieve (AWS Terrain Tiles, ≈ 30 m) y escribe un mapa de alturas cuadrado (biblioteca estándar).
- `maqueta.html`: escena 3D con three.js: relieve, plataforma, parapeto y foso, cabañas, árboles, campos, ganado y personas de la simulación (nombres, edades y parejas reales de `galsim --exportar`). Vistas: `?vista=llegada|decadas|persona`.
- `capturar.js`: abre la escena con el Chromium de Playwright y guarda las capturas en JPEG.

Qué es dato y qué es reconstrucción: el relieve es real pero suavizado; la posición del castro tiene ± 200 m de incertidumbre; la forma oval, el parapeto de tierra, el foso, las cabañas de materiales perecederos y los campos son reconstrucción para el s. III a. C. (`docs/historia/castros/castrolandin.md`). Los arroyos se calculan a partir del relieve (no son la hidrografía oficial).

## Cómo regenerarla

```bash
S=/tmp/maqueta && mkdir -p $S/serve $S/shots $S/node
python3 tools/maqueta/relieve.py --lat 42.6369 --lon -8.5524 --size 2400 --cells 241 --cache $S/tiles --out $S/serve/heightmap.json
./build/release/sim/galsim --seed 42 --start-bce 300 --castro 40 --days 0 --exportar $S/serve/gente_llegada.json
./build/release/sim/galsim --seed 42 --start-bce 300 --castro 40 --years 30 --exportar $S/serve/gente_decadas.json
(cd $S/node && npm init -y && npm install three@0.160.0)
cp tools/maqueta/maqueta.html $S/node/node_modules/three/build/three.module.js $S/serve/
(cd $S/serve && python3 -m http.server 8765) &
NODE_PATH=$(npm root -g) node tools/maqueta/capturar.js http://localhost:8765 $S/shots
```
