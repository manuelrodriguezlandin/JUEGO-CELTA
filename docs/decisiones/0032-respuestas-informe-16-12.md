# 0032 · Respuestas al informe de las 8 (16-12): CI, música, fiesta de primavera, bloque a bloque y webs

- **Fecha:** 2026-12-16, por la mañana
- **Tipo:** rumbo. Son las respuestas del director a las cinco preguntas del informe de las 8 (las mismas de la oficina).
- **Estado:** aceptada.
- **Origen:** respuesta del director en el chat de la sesión de Breogán: «1c, 2b, 3b, 4a, 5a, me gustaría añadir matices como que el jugador diseña pero también participa en la construcción, las opciones que me das deberían de ser mas completas».

## 1. Comprobaciones automáticas de GitHub: subir el límite de gasto (1c)

**Decisión.** El director sube el límite de gasto de GitHub Actions para que la CI vuelva a arrancar tal como está: Linux GCC, Linux Clang con detectores y Windows MSVC en cada envío.
- **Quién:** lo hace el director en su cuenta, porque el estudio no compra ni toca la facturación. Los pasos están en `tareas-pc.md` §8.
- **Qué decía GitHub:** «recent account payments have failed or your spending limit needs to be increased». Hay que mirar también que la tarjeta esté bien.
- **Coste orientativo.** Cifras medidas el 16-12, con precios de GitHub sin comprobar:
  - cada envío gasta unos 7 minutos de Linux y 3 de Windows, que cuentan doble: unos 13 minutos;
  - del 1 al 16 de diciembre hubo 321 ejecuciones (unos 4000 minutos), el doble de los 2000 gratuitos al mes;
  - a este ritmo, el exceso rondaría unas decenas de dólares al mes.
- **Qué hace el estudio:** Antía vigila el gasto. Si sube mucho, se propone recortar (opción b) en el siguiente informe. Cuando vuelva la CI, se añade la prueba de rendimiento (ADR 0029).

**Cambio del mismo día: repositorio público en vez de pagar.** El director preguntó si un repositorio público tiene minutos ilimitados.
- **La respuesta:** sí para la CI con las máquinas normales, Linux y Windows incluidas. No es ilimitado el espacio: GitHub rechaza archivos de más de 100 MB.
- **Su decisión:** «si puedes hazlo tú público, te doy permiso».
- **Antes de abrirlo** (16-12):
  - se comprobó que ni el árbol ni el historial tienen claves, correos ni el nombre del director (los cambios van firmados por Claude);
  - se añadió `LICENSE.md`, con todos los derechos reservados: el repositorio se puede ver, pero no es software libre.
- **El paso, a mano:** el estudio no puede cambiar la visibilidad, porque el proxy de la nube no deja tocar los ajustes del repositorio. Lo hace el director; los pasos están en `tareas-pc.md` §8.
- **Una vez público:**
  - no hace falta subir el límite de gasto;
  - los recursos de Fab o Megascans no pueden ir a este repositorio: el proyecto de Unreal irá en uno privado aparte o fuera de Git.

## 2. Música: la gaita también dentro del mundo, como licencia creativa (2b)

**Decisión.** Además de la banda sonora con folk gallego acústico (0023 §2), la gaita y el folk suenan dentro del mundo (fiestas, banquetes y trabajos en común), como **licencia creativa** documentada en el códice.
- **El choque histórico** (Iria, ya explicado en la pregunta):
  - la gaita de fol se documenta en Galicia desde la Edad Media;
  - para el Hierro no hay pruebas de ese instrumento ni de esa música.
- **Qué se hace:**
  - **Uxía:** actualiza `docs/diseno/sonido.md` (dónde y cuándo suena, cómo se mezcla con lo «arqueológico», sin letra inteligible por P1).
  - **Iria:** escribe la entrada del códice que explica la licencia: qué se sabe de la música del Hierro, de dónde viene la gaita y por qué el juego la usa.
- **Matiz del director (16-12, más tarde):** «la banda sonora no tiene por qué ser solo gaita, incluye otros instrumentos gallegos». La paleta abarca los instrumentos tradicionales gallegos y cada uno lleva en el códice desde cuándo se documenta:
  - percusión: pandeireta, pandeiro, tamboril y bombo;
  - idiófonos: cunchas, ferreñas, tarrañolas y charrasco;
  - zanfona, requinta, frauta, violín y trompa;
  - la voz, sin letra inteligible.

  Uxía propone una paleta para cada momento.
- **Abierto, para más adelante:** si se quiere un modo estricto sin gaita dentro del mundo, se puede ofrecer como opción. No se hace sin que el director lo pida.

## 3. Fiesta de los primeros pastos hacia el 20 de marzo (3b)

**Decisión.** Hay una quinta fiesta, la de los «primeros pastos», hacia el equinoccio de primavera (20-3), atada a la salida del ganado a los pastos bajos.
- Es [RECONSTRUCCIÓN], como las de los solsticios: no hay fiesta de primavera documentada en el Noroeste.
- No lleva ni Beltane ni «mayos».
- Cambia 0015 §6 (de cuatro fiestas a cinco).
- **Qué se hace:**
  - **Roi:** la añade al diseño de «Un año» y a la agenda (qué se hace ese día y quién la prepara);
  - **Antía:** la lleva a `data/actividades.json`;
  - **Iria:** escribe su ficha del códice;
  - **Uxía:** su ambiente.
- Sale de `pendientes.md` (pregunta 14).

## 4. «Bloque a bloque»: el jugador diseña y además participa en la obra (4a, con matiz)

**Decisión (4a).** El jugador diseña la obra: forma, sitio, puerta, altura y materiales. La gente la levanta piedra a piedra, y cada piedra se ve colocar y sale de una cantera real. La calidad del muro es la de quien lo hizo.

**Matiz del director:** «el jugador diseña pero también participa en la construcción».
- Llevando a una persona, el jugador **trabaja en la obra con los demás**: saca y carga piedra, la coloca en su hilada y ayuda en lo que haga falta. Es el trabajo a mano de 0025 §2, gestos sencillos con algo de destreza, y la calidad depende de la habilidad de esa persona.
- Esto encaja con 0024 §1. En primera persona no se mandan las decisiones de la obra: se pide ayuda, se ofrece un favor o un intercambio, o ayuda la familia. Lo que sí se puede es arrimar el hombro.
- **Segundo matiz del director (16-12, más tarde):** «la construcción no es solo poner piedras, eh; quiero que sea realista y completa». La participación abarca toda la cadena de la obra:
  - elegir el sitio;
  - desbrozar;
  - cavar zanjas, cimientos, terraplén y foso;
  - sacar y desbastar la piedra con herramientas fabricadas;
  - acarrear;
  - preparar el barro;
  - levantar y rellenar el muro;
  - labrar y poner la madera;
  - cubrir el tejado con paja de escanda o cebada, junco, retama o brezo (no con colmo: el colmo es paja de centeno, y el centeno no se cultiva aquí antes de Roma; corrección de Roi, 16-12);
  - revocar;
  - hacer el suelo y el hogar;
  - poner la puerta;
  - mantener y reparar.

  Cada tarea lleva su base histórica y su certeza.
- **Qué se hace:**
  - **Roi:** concreta en `docs/diseno/construccion.md` y `primera-persona.md` cómo se participa: qué tareas, qué controles, cómo se reparte el mérito y cómo afecta a la calidad y a la habilidad;
  - **Xoán:** prepara el aspecto de esas tareas en primera persona cuando toque Unreal.
- Sale de `pendientes.md` (pregunta 13).

## 5. Webs bloqueadas: abiertas (5a)

**Decisión.** Se abren en el entorno de la nube:
- `www.mapa.gob.es`, `digibuo.uniovi.es`, `www.cultura.gal` y `graellsia.revistas.csic.es`, las fuentes de Iria y Uxía;
- `www.metahuman.com`, para Xoán.

El director lo aprobó en el aviso del entorno el 16-12. `www.fab.com` ya estaba permitida; lo que falla es la resolución de nombres desde la nube, y se probará en el PC.

**Cuenta de Freesound (opcional).**
- La crea el director, porque el estudio no crea cuentas.
- Cuando la tenga, Breogán le abre el formulario seguro para la clave: nunca en el chat ni en el repositorio.
- Sirve para bajar los originales de audio (`tareas-pc.md` §6).

## 6. Las preguntas, más completas

**Indicación del director:** «las opciones que me das deberían de ser más completas». Desde ahora, cada opción de una pregunta de rumbo lleva:
- **qué es**, en una o dos frases;
- **qué vería o haría el jugador** con ella;
- **qué supone para el proyecto**: trabajo, coste o riesgo histórico.

Se añaden opciones mixtas cuando tienen sentido, y la ★ dice por qué. El formato está en `estudio.md` (§ Preguntas al director). Las tres preguntas del mapa de habilidades (`pendientes.md` §4) se rehacen así antes de llevárselas.
