# La tarjeta de decidir en Unreal · cómo se monta

_Xoán (arte), 28-12-2026. Rama `claude/xoan-tarjetas-kit`. Decisión del director 0098 («64a 65a 66a 67a»: se decide con tarjetas). Diseño: Roi, `docs/diseno/interfaz-decidir.md` §3–§4 y §7.2. Lámina: `docs/capturas/maqueta/tarjetas-kit.png`._

Este documento es para quien programe la tarjeta en `ULethesHudWidget` (Antía o la sesión del portátil): qué pieza va dónde, con qué medida, letra y color. **No hay que inventar nada**: si falta algo, se me pide y lo añado al kit. Las palabras de la tarjeta (título, situación, fichas, verbos, consecuencias, «si no decides», el «¿por qué?») **no se escriben en Unreal**: las da el núcleo del texto (`interfaz-decidir.md` §6). En Unreal solo están los rótulos fijos de §8.

Todo en **px de diseño** (lienzo de 1600 × 900; en UMG, curva de DPI 1,0 a 900 de alto), como el resto del kit (`game/Fuentes/Interfaz/manifiesto.json`, «unidades»). Los colores son claves de la «paleta» del manifiesto (las mismas de la tabla `Palette` de `LethesUi.cpp`); las fuentes, las de `FontFaces`.

La referencia viva es `tools/render/interfaz_kit/tarjetas_kit.py`: su tabla `SPEC` son las medidas de este documento y monta la lámina solo con los PNG del kit y sus márgenes de 9 cortes (como hace un pincel Box de UMG). Si una medida cambia, cambia en los dos sitios.

---

## 1. Las piezas

Generadas por `tools/render/interfaz_kit.py` (función `decision_cards` y los iconos de `CARD_ICONS`), con su entrada en el manifiesto (`"tarjeta": true`). Material propio, como el resto del kit; los motivos son los ya aprobados (roseta, sogueado, 0072 §9).

| Pieza | Tamaño | Dibujo | Márgenes (izq, arr, der, aba) | Para qué |
|---|---|---|---|---|
| `tarjeta_marco` | 112 × 112 | Box | 28, 28, 28, 28 · sombra 8 · relleno 20 | La tarjeta que pide decidir (filo ámbar arriba) |
| `tarjeta_marco_saber` | 112 × 112 | Box | igual | La de «saber» (un botón: «Entendido» o «Ir allí»), sin filo |
| `boton_opcion_normal` / `_encima` / `_pulsado` / `_haran` / `_apagado` | 160 × 88 | Box | 18, 18, 18, 18 · sombra 4 · relleno 14 | El botón de opción con dos líneas (verbo y consecuencia) |
| `ficha_icono_normal` / `_encima` / `_aviso` | 64 × 28 | Box | 14, 13, 14, 13 · relleno 8 | Las fichas (icono + palabra o número) |
| `cola_pestana_normal` / `_encima` / `_para` | 64 × 40 | Box | 16, 12, 6, 12 · relleno 10 | Las tarjetas que esperan, en el borde izquierdo |
| `cola_paso` | 48 × 22 | Box | 11, 10, 11, 10 · relleno 8 | «1 de 2» en la cabecera |
| `toca_marco` | 96 × 64 | Box | 16, 16, 12, 16 · relleno 12 | El recuadro «Lo que toca» |
| `boton_como_normal` / `_encima` / `_pulsado` | 64 × 26 | Box | 12, 11, 12, 11 · relleno 8 | El botón «Cómo» |
| `resalta_aro` | 96 × 96 | Border | 32, 32, 32, 32 · sombra 16 | El halo que enciende «Cómo» sobre el botón que toca |
| `porque_encima` | 64 × 30 | Box | 8, 8, 8, 8 · relleno 6 | La fila «¿Por qué?» con el ratón encima (en reposo, sin pieza) |
| `porque_fondo` | 96 × 64 | Box | 16, 16, 16, 16 · relleno 14 | El «¿por qué?» abierto: el texto de hoy en un pozo oscuro |

**Iconos nuevos** (48 y `_24`, blancos, se tiñen con el Tint del pincel; grupo «tarjeta»): `ic_huellas` (rastro claro: huellas hendidas de vaca), `ic_sin_huellas` (las huellas rotas bajo la lluvia), `ic_encabeza`, `ic_lluvia`, `ic_plazo` (lo que queda: sol bajo y el arco de los días), `ic_parientes`, `ic_a_favor` (mano alzada: los votos previstos), `ic_sitio` (solar de cabaña), `ic_no_se_puede`, `ic_plegado`, `ic_abierto`, y tres que estaban en los iconos de la maqueta y no en el kit: `ic_herida`, `ic_vigia`, `ic_concordia`.

**Iconos del kit que la tarjeta ya usa** (no se repiten): gente `ic_gente`, comida `ic_comida`, simiente `ob_grano`, ganado `ob_oveja`, leña `ic_lena`, confianza `ic_confianza`, prestigio `ic_prestigio`, el tiempo del día `ic_tiempo`, robo y defensa `ic_defensa`, asamblea `ic_asamblea`, casas `ic_castro`, obra `ic_tarea`, «ir allí» `ic_ir`. El estado del tiempo de la tarjeta («parado» / «corre») son `ic_pausa` e `ic_v1`, los de la barra.

El núcleo dirá qué icono lleva cada ficha con un código (P1808, la lista cerrada); la tabla de código → pieza irá en `LethesUi.cpp` cuando exista ese código. Hasta entonces, esta lista es la de las piezas que hay.

---

## 2. Dónde va la tarjeta

- **Ancho fijo 560**; el alto sale de sus filas (§3). La tarjeta del robo de la lámina mide 392; la de la comida con el «¿por qué?» abierto, unos 500.
- **A la derecha**: borde derecho a 30 del borde de la pantalla (x = 1010), arriba a 120 (bajo la barra de 66, con aire). Así no tapa el centro (D8) ni los avisos, que van a la izquierda.
- **Alto máximo**: hasta 836 (encima de los botones de abajo). Si con el «¿por qué?» abierto no cabe, se desplaza solo el pozo del «¿por qué?» (§6), nunca la tarjeta entera.
- **Debajo, un `BackgroundBlur` de 10** del mismo tamaño que la parte visible del marco (sin la sombra), como los paneles de cristal.
- Una sola tarjeta abierta a la vez (§4.4 del diseño).

---

## 3. La tarjeta, fila a fila

Un `UVerticalBox` dentro de un `UBorder` con el pincel `tarjeta_marco` (relleno 20: el ancho útil es **520**). De arriba abajo:

| # | Fila | Alto | Contenido | Letra y color |
|---|---|---|---|---|
| 1 | **Cabecera** | 30 | Icono de la tarjeta 26 (centrado en vertical) · 10 de hueco · título en mayúsculas · a la derecha, el estado del tiempo: icono 16 (`ic_pausa` o `ic_v1`) + 6 + «parado» / «corre» | Título: Marcellus SC 22, espaciado 0,03 em, `texto`. Icono: `ocre`. Tiempo: Alegreya Sans 13, `ambar`; su icono, `ambar` |
| 2 | **Paso de la cola** (solo si hay cola o es «varias seguidas») | 22 + 8 de hueco | `cola_paso` alineado con el título (x = 36), ancho = texto + 16: «1 de 2 · esta noche», «Asamblea de mañana · 1 de 6» | Alegreya Sans Medium 11,5 en versalitas, espaciado 0,12 em, `ocre` |
| 3 | **Situación** | 24 por línea (1–2) + 12 | Ancho 520, ajuste de línea | Alegreya 18 (la de las frases de la gente), interlineado 24, `texto` |
| 4 | **Fichas** (si hay) | 28 + 16 | Hasta 3, en fila, 8 entre ellas. Cada una: `ficha_icono_*` · icono 18 a 9 del borde · 6 · palabra o número · 12 | Alegreya Sans 14,5, `texto`. Icono `ocre` (`brasa` en «aviso») |
| 5 | **Botones** | 84 | De 2 a 4, mismo ancho: (520 − 10 × (n − 1)) / n; 10 entre ellos. Dentro (relleno 14): verbo arriba, centrado; debajo, la consecuencia (hasta 2 líneas) | Verbo: Alegreya Sans Medium 17 (16 con 4 botones). Consecuencia: Alegreya Sans 13,5, interlineado 16. Colores: los de la pieza (§3.1) |
| 6 | **«Lo que harán»** | 18 | Bajo el botón marcado, centrado en su ancho, el rótulo `lo_que_haran` | Alegreya Sans Medium 11,5 en versalitas, espaciado 0,14 em, `ocre` |
| 7 | **Si no decides** | 8 + 22 | Una línea: rótulo `si_no_decides` + espacio + la frase del núcleo | Alegreya Sans 15; el rótulo `texto_suave`, la frase `texto` |
| 8 | **Sogueado** | 10 + 10 | `sogueado_crema` en mosaico horizontal, ancho 520 | — |
| 9 | **«¿Por qué?»** | 6 + 30 | `ic_plegado_24` a 16 (o `ic_abierto_24` si está abierto) · 6 · rótulo `por_que`. Toda la fila es un botón; encima, `porque_encima` (ancho = contenido + 12) | Alegreya Sans 15, `ambar`; icono `ambar` |
| 10 | **El «¿por qué?» abierto** (§6) | 8 + hasta 260 | `porque_fondo` con el texto de hoy | Alegreya Sans 13,5, interlineado 18, `texto_suave` |

**Palabras visibles**: el núcleo ya respeta los topes de Roi (≤ 60 palabras, título ≤ 5, verbo ≤ 3, consecuencia ≤ 8, «si no decides» ≤ 12). Unreal no recorta: si algo no cabe, es un fallo del texto y se dice (no se pone «…»).

### 3.1 Los estados del botón de opción

| Estado | Cuándo | Verbo (`color_texto`) | Consecuencia (`color_consecuencia`) |
|---|---|---|---|
| `normal` | Se puede, y no es lo que harán | `#f6ecd8` | `texto_suave` |
| `encima` | Ratón encima o foco del teclado (también sobre el de «lo que harán») | `#f6ecd8` | `texto_suave` |
| `pulsado` | Mientras se pulsa (el texto baja 1) | `#f6ecd8` | `texto_suave` |
| `haran` | Es «lo que harán» si no decides (D4); se puede pulsar igual | `#f6ecd8` | `#e4d3b0` |
| `apagado` | No se puede (D7): en lugar de la consecuencia va **el porqué**, en cursiva, con `ic_no_se_puede_24` a 13 delante; no reacciona al ratón salvo para enseñar el porqué entero si no cabe | `#8f826e` | `texto_apagado`, cursiva |

`FButtonStyle` solo tiene normal, encima, pulsado y apagado: para el de «lo que harán», se pone `boton_opcion_haran` como pincel **normal** de ese botón (encima y pulsado, los de siempre). La roseta ocre de su esquina y el rótulo de la fila 6 dicen lo mismo de dos formas, para quien no distinga el ocre.

Pulsar un botón llama a `galsim_game_choose(tarjeta, opción)` (`interfaz-decidir.md` §6.2): Unreal nunca compone la orden.

### 3.2 Las fichas

- `ficha_icono_normal`: dato sin más («3 en casa», «pueden ir 2–8»).
- `ficha_icono_encima`: **solo** las que nombran una casa, persona o sitio y llevan la cámara allí al pulsarlas (D8); el cursor pasa a `cursor_sobre`. En reposo se usa `normal`; esta es la de encima.
- `ficha_icono_aviso`: lo que dice es malo («escasez», «sin huellas»): borde e icono `brasa`. Quién es malo lo dice el núcleo (un indicador en la ficha), no Unreal.

---

## 4. La cola

- Las tarjetas que esperan son pestañas **a la izquierda** de la tarjeta abierta, con su borde derecho 6 por debajo del marco (la pestaña asoma; el marco la tapa). La primera, 20 por debajo de la parte de arriba de la tarjeta; una cada 46; alto 40.
- Cada una: `cola_pestana_*` (relleno 10) · icono 18 (`ocre`) · 8 · título (Alegreya Sans 14,5; `texto_suave` en reposo, `texto` encima). Ancho = contenido.
- `cola_pestana_para`: la que para el tiempo (filo `brasa`). Las demás, `normal`; con el ratón, `encima`.
- **Como mucho 3**; si hay más, una cuarta con `ic_plegado` y el rótulo `y_mas` («y {0} más», con el número). Pulsar una pestaña abre esa tarjeta y la abierta pasa a la cola (orden de P1803; lo pone el núcleo).

---

## 5. «Lo que toca» y «Cómo»

- `toca_marco` (relleno 12), **x = 30, y = 84** (bajo la barra, a la izquierda), **ancho 420**. Sale siempre, también sin tutorial (§7.2 del diseño).
- Arriba, el rótulo `lo_que_toca`: Marcellus SC 13 en versalitas, espaciado 0,12 em, `ocre`. Luego hasta 3 filas de 34: icono 20 (`texto`) · 10 · el texto del núcleo (Alegreya Sans 15, `texto`) · a la derecha, `boton_como_*` de 62 × 26 con el rótulo `como` (Alegreya Sans 13; `ambar` encima).
- **«Cómo»** enciende `resalta_aro` alrededor del botón que hay que pulsar (16 más grande por cada lado; dibujado como Border, encima de todo). Late: opacidad de 1 a 0,45 y vuelta en 1,2 s, hasta que se pulsa ese botón o pasan 8 s. Qué botón es lo dice el núcleo (un código de botón de `interfaz.json`, «botones»), no Unreal.

---

## 6. «¿Por qué?» plegado y abierto

- **Plegado** (siempre al abrir una tarjeta): la fila 9 con `ic_plegado_24`.
- **Abierto**: `ic_abierto_24` y, debajo (8 de hueco), `porque_fondo` a todo el ancho (520) con el texto largo de hoy de esa parada, **tal cual**, dibujado con `LethesUi::AddLines` (como las fichas de hoy). Alto: el del texto + 28, **como mucho 260**; si pasa, se desplaza dentro del pozo (barra de 5 a la derecha, `texto_suave` sobre crema al 10 %).
- Se pliega al pulsar otra vez o al cambiar de tarjeta. No se guarda abierto entre tarjetas.

---

## 7. Las filas para `LethesUi.cpp`

Las piezas nuevas llevan en el manifiesto `"pendiente_cpp"`: `tools/validar_unreal.py` las da como **AVISO** (no como error) mientras no tengan fila. Quien programe la tarjeta pega estas filas, y yo quito la marca en `interfaz_kit.py` (`CARD_PENDING = None`) y vuelvo a generar el kit; desde entonces, una pieza sin fila vuelve a ser error.

En `Pieces[]` (generadas del manifiesto; deben coincidir con él):

```cpp
		{TEXT("tarjeta_marco"), 112, 112, EDraw::Box, 28, 28, 28, 28},
		{TEXT("tarjeta_marco_saber"), 112, 112, EDraw::Box, 28, 28, 28, 28},
		{TEXT("boton_opcion_normal"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_encima"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_pulsado"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_haran"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_apagado"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("ficha_icono_normal"), 64, 28, EDraw::Box, 14, 13, 14, 13},
		{TEXT("ficha_icono_encima"), 64, 28, EDraw::Box, 14, 13, 14, 13},
		{TEXT("ficha_icono_aviso"), 64, 28, EDraw::Box, 14, 13, 14, 13},
		{TEXT("cola_pestana_normal"), 64, 40, EDraw::Box, 16, 12, 6, 12},
		{TEXT("cola_pestana_encima"), 64, 40, EDraw::Box, 16, 12, 6, 12},
		{TEXT("cola_pestana_para"), 64, 40, EDraw::Box, 16, 12, 6, 12},
		{TEXT("cola_paso"), 48, 22, EDraw::Box, 11, 10, 11, 10},
		{TEXT("toca_marco"), 96, 64, EDraw::Box, 16, 16, 12, 16},
		{TEXT("boton_como_normal"), 64, 26, EDraw::Box, 12, 11, 12, 11},
		{TEXT("boton_como_encima"), 64, 26, EDraw::Box, 12, 11, 12, 11},
		{TEXT("boton_como_pulsado"), 64, 26, EDraw::Box, 12, 11, 12, 11},
		{TEXT("resalta_aro"), 96, 96, EDraw::Border, 32, 32, 32, 32},
		{TEXT("porque_encima"), 64, 30, EDraw::Box, 8, 8, 8, 8},
		{TEXT("porque_fondo"), 96, 64, EDraw::Box, 16, 16, 16, 16},
		{TEXT("ic_huellas"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_huellas_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sin_huellas"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sin_huellas_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_encabeza"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_encabeza_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_lluvia"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_lluvia_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plazo"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plazo_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_parientes"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_parientes_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_a_favor"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_a_favor_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sitio"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sitio_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_no_se_puede"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_no_se_puede_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plegado"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plegado_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_abierto"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_abierto_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_herida"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_herida_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_vigia"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_vigia_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_concordia"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_concordia_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
```

En `ButtonFamilies[]` (texto encendido, apagado, relleno, desplazamiento al pulsar):

```cpp
		{TEXT("boton_opcion"), 0xf6ecd8, 0x8f826e, 14, 0, 1},
		{TEXT("boton_como"), 0xf1e7d3, 0xf1e7d3, 8, 0, 1},
```

El color de la consecuencia no cabe en `FButtonFamily`: está en el manifiesto (`color_consecuencia`, `estilo_consecuencia`) y en §3.1.

Las texturas las importa `tools/unreal/interfaz_importar.py` como las demás (lee el manifiesto entero; ajustes de «importar»).

---

## 8. Rótulos fijos (`game/Datos/interfaz.json`, «rotulos»)

| Clave | Texto | Dónde |
|---|---|---|
| `si_no_decides` | «Si no decides:» | Fila 7 |
| `por_que` | «¿Por qué?» | Fila 9 |
| `lo_que_toca` | «Lo que toca» | §5 |
| `como` | «Cómo» | §5 |
| `lo_que_haran` | «lo que harán» | Fila 6 |
| `tarjeta_parado` / `tarjeta_corre` | «parado» / «corre» | Fila 1 |
| `siguiente` | «Siguiente» | «Varias seguidas» (la asamblea): botón principal abajo a la derecha de la tarjeta, `boton_principal_*`, alto 40 |
| `y_mas` | «y {0} más» | §4 (`FText::Format`) |
| `ir_alli` / `entendido` | «Ir allí» / «Entendido» | El botón de la tarjeta de «saber» |

`validar_unreal.py` comprobará que cada `Label(TEXT("…"))` que use el widget está aquí (ya lo hace con todos).

---

## 9. Lo que queda fuera (y de quién es)

- **Los datos de la tarjeta** (`TextGame::cards()`, `galsim_game_cards`, `galsim_game_card`, `galsim_game_card_text`, `galsim_game_choose`): de Antía, `interfaz-decidir.md` §6.2. Sin eso, el widget solo puede probarse con una tarjeta de ejemplo fija en una prueba.
- **«Elegir en el mapa»** (las cabañas): la tarjeta da sus dos botones con estas piezas; lo del terreno ya está (`ALethesSites`, `ULethesSitesWidget`).
- **Teclas** para elegir (1–4) o para abrir el «¿por qué?»: no están en el diseño de Roi; si se quieren, las decide él.
- **Las palabras de los ejemplos** de la lámina son de Roi y mías, provisionales hasta que las pase Iria (P1806).
