# 0067 · Reposición estacionaria del ganado de la comida (H1.5)

- **Estado:** aceptado (17-12-2026). Arreglo de código: la regla ya estaba decidida (P123, «reposición estacionaria por partos»; nota de `comida.json`: «el rebaño se repone cada año con lo que se sacrifica por defecto»).
- **Base:** ADR 0031 (comida mínima), P123, criterio H1.5 de ESTADO.md («el rebaño no se dispara ni se extingue sin causa en 50 años»).

## 1. El fallo

La comida (`FoodSystem`) lleva el ganado como cabezas esperadas por casa. El 1 de marzo los partos sumaban `sacrificio_anual` (s) del rebaño y en otoño la selección (y el 20 de noviembre la matanza del cerdo) quitaba s del rebaño que encontraba, **partos incluidos**. Cada año quedaba (1 + s)(1 − s) = 1 − s²:

| Especie | s | Factor al año | A 20 años | A 50 años |
|---|---|---|---|---|
| Vacas | 0,15 | 0,9775 | 63 % | 32 % |
| Ovejas y cabras | 0,30 | 0,91 | 15 % | 1 % |
| Cerdos | 0,60 | 0,64 | 0 % | 0 % |

Medido con `galsim_herd_criteria` (100 partidas): ×0,9775, ×0,91 y ×0,64 exactos en los días de partos y selección. No depende de las necesidades, las zonas ni las obras (igual con las tres apagadas): viene de 0031.

## 2. El arreglo

Los partos suman s / (1 − s) del rebaño, de modo que la selección por defecto (s del rebaño de otoño) lo deja como estaba: (1 + s / (1 − s)) (1 − s) = 1. Se mantiene el sentido de `sacrificio_anual` («parte del rebaño que se sacrifica al año») y de la norma 109 (±10 puntos sobre ese sacrificio). Con s = 1 no hay reposición (el rebaño entero se sacrifica). El primer año, la carne de la selección cambia poco (vacas +2 %, ovejas y cabras +10 %) y la del cerdo sube (+56 %: un cerdo deja 1,5 crías al año, en vez de 0,6).

## 3. Cifras (100 partidas de la fundación, peso: vacas ×3, ovejas, cabras y cerdos ×1)

| | A 20 años | A 50 años | La peor partida a 50 |
|---|---|---|---|
| Antes | 31 % | 10 % | 6 % |
| Después | 90 % | 72 % | 33 % |

Lo que aún baja tiene causa y queda contado: lo que se llevan los que mueren **sin heredero** en el castro (−19,8 % a 50 años; el 95 % son personas que vivían solas en su casa) y los que **se van** sin pariente que herede (−5,5 %). Quién hereda el ganado de quien vive solo, y si quien llega casándose trae animales, son reglas nuevas: van a Roi (tablón).

## 4. Criterio nuevo

`galsim_herd_criteria --semillas 100 --anios 50 --comprobar` (3,5 min): **G1** reposición sin causa (cada especie ×1 ± 0,5 % al año en los días de partos y selección sin muertes ni mudanzas; nada cambia los demás días), **G2** sin extinción (ninguna partida por debajo del 25 % de su rebaño de partida y media ≥ 50 %), **G3** sin explosión (ninguna por encima del 200 %). Antes: G1 y G2 fallaban; después, cumplen los tres.

## 5. Huellas de oro

Cambian todas las fundaciones con comida: la de oro (0x5CB7326155FAAA33 → 0x241475C8A87710B4), la de sin zonas, la de sin construcción, la de sin necesidades y la de sin habilidades (`test_golden`, `test_construction`, `test_needs`, `test_skills`). La de sin agenda ni comida no cambia.
