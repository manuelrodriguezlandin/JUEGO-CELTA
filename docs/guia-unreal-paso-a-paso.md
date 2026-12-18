# Guía paso a paso: preparar el PC para Unreal

Para el director (o su hermano). No hace falta saber programar: solo seguir los pasos en orden, copiar y pegar lo que se indica y mirar las comprobaciones. Escrita por Xoán el 18-12-2026 a partir de `docs/tareas-pc.md` §1–§3.

> **Resumen en 5 líneas**
> 1. Miras si el PC sirve (10 min) y nos mandas una foto de los datos.
> 2. Compruebas que hay unos **300 GB libres en un SSD** (un pen drive **no** sirve; ver §2).
> 3. Instalas cinco programas gratuitos en orden: Git, Python, Visual Studio, Epic Games Launcher con Unreal y la app de Claude.
> 4. Bajas el proyecto a `C:\Lethes` con dos líneas en PowerShell.
> 5. Conectas la carpeta en la app de Claude, escribes «el PC está listo» y el estudio hace el resto mientras tú apruebas permisos.
>
> **Tiempo total:** unos **45 minutos de tu atención** y entre **2 y 4 horas de espera** (descargas e instalaciones; depende de tu conexión). Después, la sesión del estudio en el PC dura **2–3 horas**, con el PC encendido.

**Cómo leer esta guía**
- Lo que va en **negrita** es un botón, una casilla o un menú que tienes que buscar en la pantalla.
- Lo que va en `este tipo de letra` se copia y se pega tal cual.
- **«Cómo sé que ha ido bien»**: una comprobación de 30 segundos al final de cada paso. Si sale lo que dice, sigue.
- **«Si falla»**: los errores más típicos. Si sale otra cosa, para y mira el §7.
- **(sin comprobar)**: el estudio no ha podido abrir esa página oficial desde la nube hoy, o el nombre exacto del botón en castellano puede variar. Si en tu pantalla pone algo parecido, es eso; si no lo encuentras, haz una foto y mándala.
- Las cifras de espacio y tiempo son **estimaciones del estudio**: Epic y Microsoft no las publican para nuestro caso.

---

## 1. Antes de empezar: ¿sirve este PC? (10 minutos)

### 1.1 Qué mirar y dónde

**A. Procesador, memoria (RAM) y versión de Windows**
1. Pulsa la tecla **Windows** y escribe `Configuración`. Ábrela.
2. Ve a **Sistema → Información** (abajo del todo).
3. Apunta:
   - **Procesador** (por ejemplo, «AMD Ryzen 7 5800X»).
   - **RAM instalada** (por ejemplo, «32,0 GB»).
   - En *Especificaciones de Windows*: **Edición** (Windows 10 u 11) y **Versión** (por ejemplo, 24H2).

> *RAM: la memoria de trabajo del PC; con poca, Unreal va a tirones o se cierra.*

**B. Núcleos del procesador, gráfica y tipo de disco**
1. Pulsa a la vez **Ctrl + Mayús + Esc**. Se abre el **Administrador de tareas**.
2. Si sale pequeño, pulsa **Más detalles**. Ve a la pestaña (o al icono de la izquierda) **Rendimiento**.
3. Pulsa **CPU** y apunta **Núcleos** (abajo a la derecha).
4. Pulsa **GPU 0** (y **GPU 1** si la hay) y apunta el nombre de arriba a la derecha (por ejemplo, «NVIDIA GeForce RTX 3070») y **Memoria de GPU dedicada** (por ejemplo, «8,0 GB»). Si hay dos, la buena es la que tiene más memoria dedicada; la otra suele ser la integrada del procesador.
5. Pulsa **Disco 0**, **Disco 1**… y apunta de cada uno la letra (C:, D:…) y el **Tipo** (*SSD* o *HDD*).

> *VRAM (memoria de vídeo): la memoria propia de la tarjeta gráfica, donde caben las texturas y el terreno. Es la cifra que más limita a Unreal.*
> *SSD: disco sin piezas móviles, muchísimo más rápido que un disco duro de los de antes (HDD).*

**C. Confirmar la VRAM (por si el paso B no la muestra)**
1. Pulsa **Windows + R**, escribe `dxdiag` y pulsa **Intro**. Si pregunta por firmas digitales, pulsa **Sí**.
2. Espera a que termine la barra verde de abajo.
3. Pestaña **Pantalla** (o **Representación**): apunta **Nombre** y **Memoria de pantalla (VRAM)**.

**D. Espacio libre**
1. Abre el **Explorador de archivos** (icono de carpeta amarilla) → **Este equipo**.
2. Apunta cuánto queda libre en cada disco («X GB disponibles de Y GB»).

**Atajo opcional (si te atreves con PowerShell; ver §4.1 cómo abrirlo):** pega esto y haz una foto de lo que salga.

```powershell
Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores
"RAM: {0:N0} GB" -f ((Get-CimInstance Win32_PhysicalMemory | Measure-Object Capacity -Sum).Sum / 1GB)
Get-PhysicalDisk | Select-Object FriendlyName, MediaType, @{n='GB'; e={[int]($_.Size / 1GB)}}
Get-Volume | Where-Object DriveLetter | Select-Object DriveLetter, @{n='Libre GB'; e={[int]($_.SizeRemaining / 1GB)}}
```

(La VRAM no la da bien PowerShell: para eso, el paso B o C.)

### 1.2 Semáforo

| | 🟢 Va bien | 🟡 Va justo (se puede, con calidad baja y más espera) | 🔴 No llega |
|---|---|---|---|
| **Windows** | Windows 11 | Windows 10 versión 22H2 | Windows 10 más antiguo, o Windows 7/8 |
| **Procesador** | 8 núcleos o más | 4–6 núcleos | Menos de 4 núcleos |
| **RAM** | 32 GB o más | 16 GB | Menos de 16 GB |
| **Gráfica (VRAM)** | 8 GB o más (12 GB, ideal) | 4–6 GB | Menos de 4 GB, o solo la gráfica integrada del procesador (Intel UHD o Iris, sin «Arc») |
| **Disco** | SSD con 300 GB libres | SSD con 150–300 GB libres, o un SSD externo (§2) | Solo disco duro mecánico (HDD) muy lleno, o menos de 150 GB libres |

De dónde salen las cifras:
- **Epic** (página oficial de requisitos de Unreal 5.9, consultada hoy) recomienda para Windows: **Windows 11, procesador de 4 núcleos a 2,5 GHz o más, 32 GB de RAM, 8 GB de VRAM o más y gráfica compatible con DirectX 12 con los controladores al día**. Para ejecutar el motor admite **Windows 10 22H2**. Para compilar, dice que **12 a 16 núcleos** es una base práctica (con 8 va, pero más lento). Epic no da cifra de disco.
- **El estudio** recomienda, para nuestro mundo grande y con calidad alta: **32 GB de RAM (64, ideal), gráfica de 8 GB (12, ideal) y SSD**. Con amarillo se puede trabajar (programar, menús, gente moviéndose) con la calidad en «baja»; con rojo, no merece la pena intentarlo.

> **Un rojo no es un drama.** Manda los datos igualmente: el estudio te dice qué hacer (otro PC, otro disco o esperar).

### 1.3 Qué mandar al estudio

Escribe en esta conversación (o manda fotos de las pantallas de 1.1):

```
Procesador: … (… núcleos)
RAM: … GB
Gráfica: … (VRAM … GB)
Windows: 10/11, versión …
Discos: C: SSD/HDD, … GB libres · D: …
```

### 1.4 Puesta a punto antes de instalar (15–40 min, casi todo esperar)
1. **Windows al día:** Configuración → **Windows Update** → **Buscar actualizaciones**. Instala todo y reinicia si lo pide. Repite hasta que diga que estás al día.
2. **Controlador de la gráfica al día** (el «programa» que hace funcionar la tarjeta):
   - NVIDIA: la app **NVIDIA App** → **Controladores** → **Descargar**.
   - AMD: **AMD Software: Adrenalin Edition** → **Buscar actualizaciones**.
   - Si no tienes ninguna de las dos o no sabes, sáltatelo: el estudio lo mirará.
3. **Que no se duerma:** Configuración → **Sistema → Energía** (o **Energía y batería**) → **Pantalla, suspensión e hibernación** → en *Cuando esté enchufado, poner el dispositivo en suspensión después de*, elige **Nunca** (sin comprobar el texto exacto; en Windows 10 está en **Sistema → Inicio/apagado y suspensión**). La pantalla sí puede apagarse.
4. **Cuentas** (gratis; las creas tú, el estudio no crea cuentas):
   - **Epic Games** (para bajar Unreal): https://www.epicgames.com/ → **Iniciar sesión → Registrarse**.
   - **Claude**: la tuya de siempre (Remote Control necesita plan Pro, Max o superior, que es el que ya usas).
   - **GitHub**: no hace falta para bajar el proyecto, porque es público.

---

## 2. El disco: cuánto espacio y qué disco (5 minutos de leer)

### 2.1 Cuánto hace falta: unos 300 GB

| Qué | Espacio aproximado | Dónde va |
|---|---|---|
| Visual Studio con lo de §3.3 | 40–60 GB | En el disco **C:** (una parte va siempre a C: aunque elijas otro) |
| Unreal Engine (el motor) | 100–150 GB | El que elijas en el lanzador (por defecto, C:) |
| El proyecto y lo que se compila | 20–50 GB | `C:\Lethes` |
| Caché de sombreadores y datos derivados | 20–60 GB y crece | En tu carpeta de usuario de **C:** (por defecto, desde Unreal 5.4) |
| Margen para que Windows respire | 30 GB | — |

> *Caché de sombreadores (o de datos derivados, DDC): Unreal «precocina» cómo se dibuja cada material para esta gráfica y lo guarda para no repetirlo. La primera vez tarda mucho (20–60 min) y luego escribe y lee miles de archivos pequeños sin parar.*

Todo son estimaciones del estudio: el lanzador de Epic te dice la cifra exacta de Unreal antes de descargar, y el instalador de Visual Studio la suya abajo a la derecha.

**Lo ideal:** todo en **C:** si es un SSD y tiene 300 GB libres. Si C: es SSD pero le falta sitio y hay otro **SSD interno** (D:), pon Unreal y el proyecto en D: (por ejemplo, `D:\Lethes`) y deja Visual Studio en C: (unos 60 GB libres en C: para Visual Studio y la caché).

### 2.2 ¿Un pen drive sirve en vez de un SSD? **No.**

Por cuatro motivos:
1. **Es lentísimo para lo que hace Unreal.** Un pen drive puede copiar rápido una película (un archivo grande), pero Unreal y Visual Studio leen y escriben **decenas de miles de archivos pequeños**, y en eso un pen drive es muchas veces más lento que un SSD. Abrir el editor o compilar pasaría de minutos a horas.
2. **No cabe.** Hacen falta unos 300 GB; la mayoría de pen drives tienen 64–256 GB.
3. **Se gasta.** La memoria de los pen drives aguanta pocas escrituras, y la caché de sombreadores escribe sin parar: se estropearía pronto, y con él el proyecto.
4. **Se desconecta.** Si se mueve, se suelta o Windows lo duerme para ahorrar energía mientras Unreal escribe, el proyecto puede quedar corrupto.

Además, Visual Studio y la caché de Unreal van en el disco del sistema (C:) de todas formas, así que el pen drive no te ahorraría ese sitio.

(Epic no habla de pen drives; sus equipos de referencia usan SSD NVMe para el sistema y para los datos.)

### 2.3 Qué hacer si no hay sitio

- **Plan A:** hacer sitio en un SSD interno (vaciar la papelera, desinstalar juegos que no uséis desde Configuración → **Aplicaciones**). No borres nada que no sea tuyo o de tu hermano.
- **Plan B: un SSD externo** USB-C (USB 3.2 Gen 2, 10 Gbit/s o más) de **500 GB a 1 TB**, enchufado **directamente al PC** (no a un hub ni al frontal suelto), formateado en **NTFS** y siempre con la **misma letra** (por ejemplo, E:). Ahí van **Unreal y el proyecto** (`E:\Lethes`); Visual Studio y la caché se quedan en C: (necesitas unos 60 GB libres en C:). No es tan rápido como uno interno, pero va bien.
- **Plan C: un disco duro mecánico interno (HDD).** Funciona, pero **muy lento**: la primera apertura del editor puede irse a más de una hora. Solo si no hay otra cosa.

> **No compres nada por tu cuenta.** Mándanos los datos del §1.3; si hace falta un disco, Breogán te lo propone con su coste y alternativas.

---

## 3. Instalar los programas, en orden (2–4 h, casi todo esperar)

**Orden:** Git → Python → Visual Studio → Epic Games Launcher + Unreal → app de Claude (+ Claude Code).
Visual Studio y Unreal son las descargas grandes: **puedes lanzar la de Unreal (3.4) mientras se instala Visual Studio (3.3)**.

**Avisos que vas a ver y son normales:**
- *«¿Quieres permitir que esta aplicación haga cambios en el dispositivo?»* → **Sí** (solo con los instaladores de los enlaces de esta guía).
- *«Windows protegió su PC»* (SmartScreen) → **Más información → Ejecutar de todas formas**, solo si el archivo lo has bajado de los enlaces de esta guía.

### 3.1 Git para Windows (5 minutos, ~350 MB)

> *Git: el programa que baja el proyecto y guarda su historial de cambios. Trae también Git LFS, para archivos grandes.*

1. Abre https://git-scm.com/downloads/win
2. Pulsa el enlace del instalador de **64 bits para Windows** (*64-bit Git for Windows Setup* o *x64 Setup*; sin comprobar el texto exacto de hoy).
3. Abre el archivo descargado (`Git-…-64-bit.exe`).
4. Pulsa **Next** en todas las pantallas **sin cambiar nada** y al final **Install**. Son unas 12 pantallas; las opciones por defecto valen.
5. En la última, desmarca *View Release Notes* y pulsa **Finish**.

**Cómo sé que ha ido bien:** abre una PowerShell **nueva** (§4.1) y escribe:
```powershell
git --version
git lfs version
```
Debe salir `git version 2.…` y `git-lfs/3.…`.

**Si falla:**
- *«git no se reconoce como nombre de un cmdlet…»* → cerraste la PowerShell antes de instalar: ciérrala y abre una nueva. Si sigue, reinicia el PC.
- El instalador dice que Git ya está instalado → déjalo actualizar (**Next**) o cancela: si `git --version` funciona, sirve.

### 3.2 Python 3 (5 minutos, ~100 MB)

> *Python: lenguaje en el que están las herramientas del estudio que comprueban los datos y el proyecto de Unreal.*

Desde Python 3.14, python.org recomienda en Windows un programa nuevo, el **Python install manager** (gestor de instalaciones); el instalador clásico se sigue publicando, pero deja de hacerlo con la 3.16. El estudio no ha podido abrir python.org hoy desde la nube, así que verás una de estas dos cosas (sin comprobar cuál):

1. Abre https://www.python.org/downloads/ y pulsa el **botón amarillo grande** de descarga.
2. Abre el archivo descargado.
   - **Si es el «Python install manager»** (archivo `.msix` o `.msi` con *install manager* o *pymanager* en el nombre): pulsa **Instalar**. Después, en una PowerShell nueva, escribe `python --version`. Si te hace preguntas en inglés (por ejemplo, si quieres instalar la última versión o añadir algo al *PATH*), responde **y** (sí) y pulsa **Intro**.
   - **Si es el instalador clásico** (`python-3.1x.x-amd64.exe`): en la **primera pantalla**, abajo, marca **«Add python.exe to PATH»** (¡importante!) y pulsa **Install Now**. Al final, si sale **Disable path length limit**, púlsalo y luego **Close**.

> *PATH: la lista de carpetas donde Windows busca los programas que escribes en PowerShell. Si Python no está en ella, escribir `python` no encuentra nada.*

**Cómo sé que ha ido bien:** en una PowerShell **nueva**:
```powershell
python --version
```
Debe salir `Python 3.1…` (3.12 o más nueva vale).

**Si falla:**
- **Se abre la Microsoft Store** al escribir `python` → ciérrala sin instalar nada. Es un atajo de Windows que se adelanta. Si usaste el instalador clásico y no marcaste «Add python.exe to PATH», vuelve a abrir el instalador → **Modify** → **Next** → marca **Add Python to environment variables** → **Install**. Si no, manda foto.
- *«python no se reconoce…»* → cierra y abre PowerShell; si sigue, prueba `py --version`. Si `py` funciona, apúntalo y sigue: al estudio le vale.

### 3.3 Visual Studio Community 2026 (40–90 min, 40–60 GB)

> *Visual Studio: el programa de Microsoft con el que se compila el código C++ del juego y de Unreal. Lo usa el estudio; tú solo lo instalas. La versión Community es gratis para particulares.*
> *Carga de trabajo (workload): un paquete de piezas de Visual Studio para un tipo de trabajo. Se marcan con casillas.*
> *SDK (kit de desarrollo): piezas de Microsoft que hacen falta para construir programas de Windows.*

Epic (página oficial «Configurar Visual Studio para Unreal», consultada hoy) pide **Visual Studio 2026 (versión 18.0 o posterior)** o 2022 (17.14 o posterior) y recomienda la 2026. Usamos la **2026 Community**.

1. Abre https://visualstudio.microsoft.com/es/downloads/
2. En **Community**, pulsa **Descarga gratuita** (sin comprobar el texto exacto). Asegúrate de que pone **2026**, no «Insiders» ni «Preview».
3. Abre el archivo (`VisualStudioSetup.exe`) → **Continuar**. Espera 1–2 min a que se prepare el instalador.
4. Se abre la pestaña **Cargas de trabajo**. Marca **estas tres** casillas (el nombre en inglés, por si el instalador sale en inglés):
   - ☑ **Desarrollo de juegos con C++** (*Game development with C++*), en el apartado **Juegos** (*Gaming*).
   - ☑ **Desarrollo para el escritorio con C++** (*Desktop development with C++*). Trae CMake, la herramienta con la que se compila el núcleo.
   - ☑ **Desarrollo de escritorio de .NET** (*.NET desktop development*). Unreal la usa para su herramienta de compilación.
5. A la **derecha** aparece **Detalles de la instalación**. Despliega **Desarrollo de juegos con C++** y comprueba que estén marcados (márcalos si no):
   - ☑ **Herramientas de generación de perfiles de C++** (*C++ profiling tools*)
   - ☑ **C++ AddressSanitizer**
   - ☑ **SDK de Windows 11 (10.0.26100…)** (*Windows 11 SDK*): el número más alto que salga, **10.0.26100 o más nuevo**. Si ves varios, marca solo el más nuevo.
   - ☑ **Instalador de Unreal Engine** (*Unreal Engine installer*)
   - (Los nombres en castellano, sin comprobar.)
6. **Solo si el instalador dice arriba «Visual Studio Community 2026 — 18.10» o un número mayor** (18.10, 18.11…): ve a la pestaña **Componentes individuales**, escribe `14.50` en el buscador y marca el que diga **MSVC v14.50** para **x64/x86** (puede llevar «LTSC» en el nombre; sin comprobar el texto exacto). Epic lo pide así porque Unreal **no admite** el compilador 14.51 que traen esas versiones. Si no encuentras nada con «14.50», haz una foto de la lista y sigue: el estudio lo resuelve.
7. **No marques** *Desarrollo de interfaz de usuario de aplicaciones multiplataforma .NET* (*.NET MAUI*): Epic la cita, pero es para apps móviles, ocupa muchísimo y no la necesitamos ahora (si hiciera falta, se añade luego con **Modificar**).
8. Abajo a la derecha verás **Espacio total requerido**. Deja la ubicación por defecto (C:) y pulsa **Instalar** (o **Instalar mientras se descarga**).
9. Si al final pide **Reiniciar**, reinicia. Si se abre Visual Studio y pide iniciar sesión, pulsa **Omitir y agregar cuentas más tarde** (o *Ahora no, quizás más tarde*), elige un tema y ciérralo. No hace falta usarlo.

**Cómo sé que ha ido bien:**
1. Pulsa **Windows**, escribe `Developer PowerShell for VS 2026` y ábrelo (si no aparece así, busca `Developer PowerShell`).
2. Escribe:
```powershell
cmake --version
cl
```
Debe salir `cmake version 3.…` (3.25 o más) y, con `cl`, unas líneas que empiezan por *«Compilador de optimización de C/C++ de Microsoft (R) versión 19.…»* (o *Microsoft (R) C/C++ Optimizing Compiler*). Haz una foto: al estudio le sirve el número.

**Si falla:**
- **Se queda parado o da error de descarga** → en el **Visual Studio Installer** (búscalo en el menú Inicio), pulsa **Reintentar** o **Más → Reparar**. No desinstales.
- **Falta de espacio** → el instalador lo dice antes de empezar. Ve al §2.3 y no sigas.
- **Te equivocaste de casillas** → abre **Visual Studio Installer** → **Modificar** junto a Visual Studio 2026 → corrige las casillas → **Modificar**. No hace falta empezar de cero.

### 3.4 Epic Games Launcher y Unreal Engine (30 min–2 h, 100–150 GB)

> *Unreal Engine: el motor del juego, el programa que dibuja el mundo. Se baja gratis desde el lanzador de Epic.*

1. Abre https://store.epicgames.com/download y pulsa **Descargar**. Instala el archivo `EpicInstaller-….msi` con **Instalar**.
2. Abre **Epic Games Launcher** e **inicia sesión** con tu cuenta de Epic.
3. A la izquierda, pulsa **Unreal Engine**. Arriba, pestaña **Biblioteca** (*Library*).
4. Junto a **Versiones del motor** (*Engine Versions*), pulsa el **+** amarillo.
5. Aparece una tarjeta con un número de versión: despliégalo y elige **la más alta que no diga «Preview»** (hoy, 5.8 o 5.9; el estudio adapta las rutas a la que sea).
6. Pulsa **Instalar**. Te pregunta la carpeta: deja `C:\Program Files\Epic Games` si C: tiene sitio (si no, ver §2.3). Pulsa **Instalar**.
7. Antes de que empiece (o luego, en la flecha de la tarjeta → **Opciones**), deja marcado:
   - ☑ **Core Components** (obligatorio)
   - ☑ **Starter Content**
   - ☑ **Templates and Feature Packs**
   - ☐ **Editor symbols for debugging**: **desmárcalo**. Ocupa decenas de GB y ahora no hace falta.
   - Las **plataformas** (Android, iOS, Linux…): **desmarcadas**.
   Pulsa **Aplicar**.
8. Espera. La barra amarilla de la tarjeta muestra el progreso. **No hace falta abrir Unreal**: lo abrirá el estudio.

**Cómo sé que ha ido bien:** en la tarjeta de la versión, el botón dice **Iniciar** (*Launch*) en lugar de una barra. Y en PowerShell:
```powershell
Get-ChildItem "C:\Program Files\Epic Games"
```
Debe salir una carpeta `UE_5.8` (o `UE_5.9`). Apunta el número para el estudio.

**Si falla:**
- **La descarga se para o va lentísima** → en la tarjeta, **Pausar** y **Reanudar**. Si sigue, cierra el lanzador del todo (icono junto al reloj → clic derecho → **Salir**) y vuelve a abrirlo: retoma donde estaba.
- **«Not enough disk space»** → no sigas: §2.3.
- **Error de instalación con un código (por ejemplo, IS-…)** → foto del mensaje al estudio. No borres la carpeta a mano.

### 3.5 La app de escritorio de Claude y Claude Code (10 minutos)

> *Claude Code: el programa con el que el estudio trabaja en un ordenador. La app de escritorio lo trae dentro; el de PowerShell (llamado `claude`) es el plan B.*

**A. La app de escritorio (lo principal)**
1. Abre https://claude.ai/claude-code/desktop-download?platform=win (enlace oficial de la documentación de Claude Code; es para procesadores x64, los normales).
2. Abre el archivo descargado e instálalo.
3. Abre **Claude** desde el menú Inicio e **inicia sesión** con tu cuenta.
4. Arriba en la barra de la izquierda, pulsa la pestaña **Code**. Si te pide algo, sigue lo que diga en pantalla.

**Cómo sé que ha ido bien:** ves la pestaña **Code** abierta sin errores. En **Ajustes** (*Settings*) → **Code** o **Claude Code** aparece un grupo llamado **Remote Control**.

**B. Claude Code en PowerShell (plan B; 3 minutos)**
1. Abre PowerShell (§4.1) y pega:
```powershell
irm https://claude.ai/install.ps1 | iex
```
2. No muestra progreso mientras baja: espera a que vuelva a salir `PS C:\…>`.
3. **Cierra esa PowerShell y abre otra nueva.**

**Cómo sé que ha ido bien:**
```powershell
claude --version
```
Debe salir un número como `2.1.… (Claude Code)`.

**Si falla:**
- *«claude no se reconoce…»* → abre una PowerShell nueva. Si sigue, reinicia el PC. Si sigue, foto al estudio.
- *«'irm' no se reconoce…»* → estás en «Símbolo del sistema» (CMD), no en PowerShell: abre PowerShell (§4.1).
- *«The token '&&' is not a valid statement separator»* → al revés: estás en PowerShell pegando la orden de CMD. Usa la de arriba.

---

## 4. Bajar el proyecto a `C:\Lethes` (3 minutos)

### 4.1 Cómo abrir PowerShell y pegar

> *PowerShell: la ventana de Windows en la que se escriben órdenes. Fondo oscuro (azul o negro) y una línea que empieza por `PS C:\…>`.*

1. Pulsa la tecla **Windows** y escribe `PowerShell`.
2. Pulsa **Windows PowerShell** (no la que dice *ISE*). No hace falta «como administrador».
3. **Pegar:** copia el texto de la guía (selecciona y **Ctrl + C**), haz clic en la ventana de PowerShell y pulsa **Ctrl + V** (o **clic derecho**). Luego **Intro**.
4. Si pegas varias líneas a la vez y pregunta si quieres pegarlas, di que **sí** (*Pegar de todos modos*).
5. Espera a que vuelva a salir `PS C:\…>` antes de pegar lo siguiente.

### 4.2 Bajar el proyecto

Pega estas dos líneas:
```powershell
git clone https://github.com/manuelrodriguezlandin/JUEGO-CELTA.git C:\Lethes
cd C:\Lethes
```
Tarda 1–3 minutos. Verás líneas como `Receiving objects: 100%` y `Resolving deltas: 100%`.

(Una ruta corta como `C:\Lethes`, sin espacios ni tildes, evita problemas de Unreal con las rutas largas. Si usas otro disco por el §2.3, cambia `C:\Lethes` por `D:\Lethes` o `E:\Lethes` en las dos líneas y dínoslo.)

**Cómo sé que ha ido bien:**
```powershell
Test-Path C:\Lethes\game\Lethes.uproject
git -C C:\Lethes log -1 --oneline
```
La primera debe decir **True**; la segunda, una línea con un código y un mensaje del último cambio.

**Si falla:**
- *«destination path 'C:\Lethes' already exists and is not an empty directory»* → ya lo bajaste antes. **No borres la carpeta**: escribe `git -C C:\Lethes pull` y, si da error, foto al estudio.
- *«git no se reconoce…»* → PowerShell abierta antes de instalar Git: abre una nueva (§3.1).
- *«Could not resolve host: github.com»* o *«unable to access»* → mira tu conexión a internet y repite. Si sigue, foto.

---

## 5. Darle el PC al estudio (10 minutos)

Así el estudio (desde esta misma conversación, con la misma memoria y el mismo equipo) puede usar la carpeta `C:\Lethes` de este PC para compilar y abrir Unreal.

### 5.1 Activar Remote Control en la app (comprobado hoy en la documentación oficial de Claude Code)
1. Abre la app **Claude** → **Ajustes** (*Settings*; suele estar abajo a la izquierda, en tu nombre o la rueda dentada).
2. Ve a **Code** o **Claude Code** y baja hasta el grupo **Remote Control**.
3. En el desplegable **Usar Remote Control desde tu teléfono y otros dispositivos** (*Use Remote Control from your phone and other devices*), elige **Continuar e iniciar sesiones nuevas** (*Continue and start new sessions*).
4. En **Sesiones en la nube en este equipo** (*Cloud sessions on this computer*), activa el interruptor **Permitir que las sesiones en la nube usen este equipo** (*Let cloud sessions use this computer*) y pulsa **Permitir** (*Allow*).
5. En **Carpetas** (*Folders*), pulsa **Añadir carpeta** (*Add folder*) y elige `C:\Lethes` (Este equipo → Disco local C: → Lethes → **Seleccionar carpeta**).
6. **Deja la app abierta** (puedes minimizarla, no cerrarla).

(Los nombres en castellano, sin comprobar: la documentación oficial está en inglés. Busca la frase parecida.)

**Cómo sé que ha ido bien:** `C:\Lethes` aparece en la lista **Folders** sin ningún aviso debajo. En Windows, si Claude no puede usar el equipo, la app pone **debajo de la carpeta una línea que dice por qué**: haz una foto y mándala.

**Si no aparece el interruptor del paso 4:** según la documentación oficial, conectar un PC con Windows a una sesión en la nube **se está activando poco a poco** y necesita la app en la versión **19.28495.0 o posterior**. Primero actualiza la app (cerrar y abrir suele bastar). Si sigue sin salir, usa el **plan B** de abajo.

### 5.2 Avisar al estudio
1. En esta conversación (la de siempre con Breogán, en la web o el móvil), escribe: **«el PC está listo»**.
2. El estudio te pedirá **usar una carpeta de tu ordenador**: verás una tarjeta con `C:\Lethes`. Comprueba que es esa carpeta y pulsa **Permitir** (*Allow*).
3. Arriba de la conversación aparecerá el nombre del PC: está conectado. Para desconectarlo cuando acabéis, pulsa ese nombre → **Desconectar** (*Disconnect*).

**Lo que conviene saber antes de pulsar Permitir:** el estudio trabajará en `C:\Lethes`, pero los programas que ejecuta pueden llegar a otras carpetas del PC, y en Windows no hay «caja de arena» que lo impida. El estudio solo toca `C:\Lethes` y lo que hay que instalar para Unreal, y te avisa antes de instalar nada. Si una petición te parece rara (borrar cosas fuera de `C:\Lethes`, tus documentos, comprar algo), pulsa **No** y pregunta.

### 5.3 Plan B: desde PowerShell
Si la app no deja conectar el PC:
1. Abre PowerShell y escribe:
```powershell
cd C:\Lethes
claude
```
2. La primera vez abre el navegador para **iniciar sesión** con tu cuenta de Claude. Hazlo y vuelve a PowerShell. Si pregunta si confías en la carpeta, responde que **sí**. Escribe `/exit` para salir.
3. Ahora escribe:
```powershell
claude remote-control
```
4. Si pregunta *«Trust C:\Lethes? [y/N]»* o *«Enable Remote Control? (y/n)»*, escribe **y** y pulsa **Intro**.
5. **Deja esa ventana abierta** y escribe aquí «el PC está listo (plan B)». El estudio te dirá qué elegir.

**Plan C** (si nada de lo anterior funciona): en PowerShell, dentro de `C:\Lethes`, escribe `claude`, inicia sesión y dile: *«Empieza por docs/guia-unreal-paso-a-paso.md y docs/tareas-pc.md»*. Será una sesión nueva en ese PC, sin la memoria de esta conversación, pero con todo lo que está en el proyecto.

---

## 6. Qué hará el estudio después (2–3 horas) y qué haces tú

**El estudio, en este orden:**
1. **Medir el PC** (5 min): procesador, RAM, gráfica y disco, para fijar cuántos fotogramas por segundo pedirle al juego (`tareas-pc.md` §1).
2. **Compilar el núcleo** de la simulación con Visual Studio y pasar sus pruebas (15–30 min).
3. **Compilar el proyecto de Unreal** con el núcleo dentro (10–20 min la primera vez).
4. **Abrir Unreal por primera vez** (20–60 min): **compila los sombreadores**. El ventilador sonará fuerte y el procesador irá al 100 %: **es normal**, no lo cierres.
5. **Primera escena**: Castrolandín con 28 personas simuladas moviéndose (cilindros y cajas de colores todavía, sin arte), y medir cuánto tarda cada fotograma.
6. Apuntar en `docs/tareas-pc.md` lo que haya salido y lo que falte, y subirlo.

**Tú, mientras tanto:**
- **Aprueba los permisos** que salgan en la conversación (léelos: deben hablar de `C:\Lethes`, de compilar o de instalar algo para Unreal).
- **Deja el PC encendido y despierto** (§1.4, paso 3) y **la app de Claude abierta** (o la ventana de PowerShell del plan B).
- **No abras ni cierres** Unreal ni Visual Studio por tu cuenta mientras el estudio compila, y no juegues en ese PC durante la sesión (le quitarías potencia y podría fallar una compilación).
- Si el estudio te pide que **mires la pantalla** (por ejemplo, que Unreal se ha abierto y se ven las personas), haz una **foto o captura** (**Windows + Mayús + S**) y mándala.

---

## 7. Si te atascas

**La regla de oro:**
1. **Para.** No sigas al paso siguiente.
2. **Copia el mensaje de error tal cual** (selecciónalo y **Ctrl + C**) o haz una **foto** (o captura con **Windows + Mayús + S**) y mándala en esta conversación, diciendo en qué paso estabas (por ejemplo, «3.3, paso 8»).
3. **No borres nada** y **no reinstales a ciegas**: casi todo se arregla con **Reparar** o **Modificar**, y el estudio te dice cuál.

**Lo más típico, resumido:**

| Qué ves | Qué hacer |
|---|---|
| *«… no se reconoce como nombre de un cmdlet…»* | Abre una PowerShell **nueva**; si sigue, reinicia el PC |
| Se abre la Microsoft Store al escribir `python` | Ciérrala sin instalar; §3.2 «Si falla» |
| Falta espacio en un instalador | Para; §2.3 y mándanos el dato |
| Un instalador se queda parado más de 30 min sin moverse | Foto; después **Reintentar** o **Reparar** (no desinstalar) |
| El PC se ha dormido o reiniciado en mitad de la sesión | Vuelve a abrir la app de Claude (o `claude remote-control` en `C:\Lethes`) y avisa aquí |
| Un mensaje en inglés que no entiendes | Foto y pregunta; no pulses al azar |

**Nunca:**
- **Comprar** nada (discos, licencias, suscripciones) sin que Breogán te lo proponga con su coste.
- **Compartir contraseñas**, códigos de verificación ni datos de tarjeta en la conversación. El estudio **nunca** te los va a pedir; si una ventana te pide tu contraseña, la escribes tú en esa ventana, nunca aquí.
- **Pegar órdenes** que no salgan de esta guía o del estudio (por ejemplo, de un foro).
- **Borrar** la carpeta `C:\Lethes`, formatear un disco o desinstalar programas que no sean de esta guía.
- **Desactivar el antivirus** o Windows Defender.

---

## 8. Lista de comprobación final

```
[ ] 1.3  Datos del PC mandados al estudio (procesador, RAM, gráfica y VRAM, Windows, discos)
[ ] 1.4  Windows al día · controlador de la gráfica al día · PC sin suspensión
[ ] 2    300 GB libres en un SSD (o plan B acordado con el estudio)
[ ] 3.1  git --version          → git version 2.…
[ ] 3.2  python --version       → Python 3.1…
[ ] 3.3  Developer PowerShell:  cmake --version → 3.25 o más · cl → versión 19.…
[ ] 3.4  Unreal instalado: la tarjeta dice «Iniciar» · carpeta UE_5.x en Epic Games
[ ] 3.5  App de Claude con la pestaña Code · claude --version → 2.1.…
[ ] 4    Test-Path C:\Lethes\game\Lethes.uproject → True
[ ] 5.1  Remote Control: «Continuar e iniciar sesiones nuevas» · sesiones en la nube permitidas · C:\Lethes en Carpetas
[ ] 5.2  «el PC está listo» escrito aquí · carpeta C:\Lethes permitida
[ ] 6    App abierta, PC encendido y despierto durante la sesión
```

---

### Fuentes comprobadas hoy (18-12-2026)
- Epic, *Hardware and Software Specifications* (UE 5.9): https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine
- Epic, *Setting Up Visual Studio for Unreal Engine* (tabla de versiones, cargas de trabajo, componentes, MSVC 14.50 y no 14.51): https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine
- Epic, *Using Derived Data Cache* (por los resultados de búsqueda: la caché local va por defecto a la carpeta de usuario desde 5.4): https://dev.epicgames.com/documentation/unreal-engine/using-derived-data-cache-in-unreal-engine
- Claude Code, instalación en Windows: https://code.claude.com/docs/en/setup · app de escritorio: https://code.claude.com/docs/en/desktop-quickstart · Remote Control: https://code.claude.com/docs/en/remote-control · usar una carpeta del PC desde una sesión en la nube: https://code.claude.com/docs/en/claude-code-on-the-web
- Python install manager (por los resultados de búsqueda; python.org no se abre desde la nube): https://www.python.org/downloads/ y https://docs.python.org/3/using/windows.html

**Sin comprobar hoy** (la red de la nube no deja abrir esas webs): las pantallas actuales de git-scm.com, python.org, visualstudio.microsoft.com y store.epicgames.com, y los nombres en castellano de los botones de Visual Studio, el lanzador de Epic y la app de Claude.
