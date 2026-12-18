# 0074 · Objetivo de fluidez: 30 FPS en el PC del hermano

- **Fecha:** 2026-12-19 (madrugada)
- **Quién decide:** el director, tras ver la primera escena en Unreal en el PC de su hermano (Ryzen 7 5700X, 16 GB, Radeon RX 7600 8 GB, Windows 11).
- **Pregunta:** cuánta fluidez exigir al juego en ese PC: a) ★ 60 FPS a 1080p en calidad alta; b) 30 FPS con más calidad visual; c) más de 60.
- **Respuesta literal:** «yo creo q con menos llega» → **b**.

## Decisión

- **Objetivo:** al menos **30 FPS estables a 1080p**, con la calidad visual tan alta como quepa en ese presupuesto: **33,3 ms por fotograma**, medidos con el percentil 95 (no la media), en el PC del hermano del director.
- Por encima de 30, la calidad gana: se gasta el margen en relieve, vegetación, luz y gente antes que en más FPS.
- El presupuesto del núcleo de simulación no cambia (ADR 0041: ≤ 2,5 µs por persona-día, en su hilo, fuera del fotograma).

## Consecuencias

- Cada paso visual en Unreal se mide igual que la primera escena (`CsvProfile Frames=1800`, `docs/tareas-pc.md` §3) y se anota su p95.
- Base medida el 19-12: 5,1 ms de media y 5,7 ms de p95 sin arte (≈ 196 FPS): queda un margen de unos 27 ms para el arte.
- Si más adelante el director quiere más fluidez (60 FPS) para el juego final, se revisa esta decisión: no impide subirla.
