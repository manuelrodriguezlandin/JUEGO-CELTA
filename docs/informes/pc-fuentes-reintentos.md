# Fuentes de §4: reintentos (19-12-2026, tarde)

Para Iria y Breogán (`tareas-pc.md` §4). Es la segunda tanda, después de [`pc-fuentes-2026-12-19.md`](pc-fuentes-2026-12-19.md), que está en la rama `claude/pc-licencias`.
La sesión se abrió en la nube, no en el PC. Reintentó desde la nube las 9 fuentes que fallaron por la mañana. El director la paró antes de lanzar el script de descargas en el PC: en el PC solo se leyeron `build/pc-web/dl/fuentes/informe.tsv` y las páginas guardadas por la mañana; no se escribió ni se ejecutó nada.
**No cambia la biblia ni `data/fuentes.json`.** Las marcas `verificada` las integra Breogán con Iria.

## 1. Leída entera: Tereso et al. (2016)

Tereso, J. P.; Bettencourt, A. M. S.; Ramil-Rego, P.; Teira-Brión, A.; López-Dóriga, I.; Lima, A.; Almeida, R. (2016). «Agriculture in NW Iberia during the Bronze Age: A review of archaeobotanical data». *Journal of Archaeological Science: Reports* 10: 44–58. doi:10.1016/j.jasrep.2016.07.011.
Se leyó el PDF del repositorio de la Universidade do Minho (15 págs.; `repositorium.uminho.pt`, archivo `bitstreams/d47e20ea-7be3-428d-8f38-8b76a1ea91c4`), bajado desde la nube.

### 1.1 Lo que se confirma

| Afirmación de la biblia | Qué dice el artículo | Pág. |
|---|---|---|
| 19 yacimientos con semillas, ninguno del Bronce Inicial (`03-bronce.md`, tabla) | «Crop macroremains were found in 19 Bronze Age sites. Unfortunately, these do not include any Early Bronze Age site.» | 47 (y resumen, 44) |
| Bronce Medio: cebada y trigo, desnudos y vestidos | «Middle Bronze Age crops include naked and hulled forms of barley (*Hordeum* spp.) and wheat (*Triticum* spp.).» | 44 |
| Mijo esporádico en el Bronce Medio | «Only one site provided occasional grains of *Panicum miliaceum*.»; «a single Middle Bronze Age site with millet – Sola (Phase IIb) – and even there grains are occasional». Sola IIb está en el norte de Portugal | 44, 53 |
| Mijo, cultivo destacado en el Bronce Final | «This is the phase when *Panicum miliaceum* became a conspicuous crop»; «The Late Bronze Age is the first phase when we seem to have a consistence presence of millet in the region.» | 44, 53 |
| Pocas leguminosas y poco variadas | «The small diversity of pulses – basically *Vicia faba* and *Pisum sativum*» | 54 |
| Almacenaje en fosas | «pits were the main storage facilities used by Bronze Age communities»; «Pits may have been the main type of storage facility during all the Bronze Age» | 44, 55 |
| Más productividad agrícola (`03-bronce.md` §2 y §5) | «It is argued that agricultural productivity increased»; «This probably coincides with an increase in demography and surplus production (Bettencourt, 2009, 2010b)» | 44, 55 |

El crecimiento de la población es una interpretación del propio artículo («probably»), así que la marca [RECONSTRUCCIÓN] de `03-bronce.md` está bien puesta.

### 1.2 Lo que hay que corregir

1. **`03-bronce.md` §9:** dice «Desde c. 2000–1500 a. C. los registros paleoambientales del Noroeste son abundantes y muestran una apertura creciente del paisaje». El artículo no fecha la abundancia de registros, sino **la deforestación**: «unprecedented deforestation, most likely anthropogenic, took place during the Bronze Age, mostly from 2000 to 1500 cal BC onwards (i.e. in Early and Middle Bronze Ages)» (pág. 45). Además, la deforestación fue «fast and intense» en la costa, la sub-costa y las alturas bajas y medias, y «later and … less intense» en la montaña del interior (pág. 45).
2. **`04-hierro-castreno/economia-dieta-y-calendario.md`**, línea del mijo: atribuye a Tereso et al. 2016 que el mijo «está en varios castros gallegos». El artículo trata del Bronce y no lo dice. Lo que dice de Galicia es esto: «most Bronze Age sites with millet are located in Northern Portugal and the northernmost sites (in Northwestern Spain) are from the most recent phase of the Bronze Age» (pág. 53). Es decir, **en Galicia el mijo solo aparece al final del Bronce** (Penalba, Penarrubia). Lo de los castros necesita otra fuente.
3. **Almacenaje:** conviene añadir el matiz del artículo. Solo en Freixo hay grano en un depósito primario de una fosa (pág. 44), y en Penalba el grano se guardaba «in vessels above-ground» (pág. 55).

### 1.3 Datos útiles que la biblia aún no recoge

- **Dos cosechas al año:** el mijo, cereal de primavera, «demonstrates the possibility of obtaining two crops a year» y sirve de cosecha de reserva si falla la de invierno (pág. 53). Sirve para el calendario agrario.
- **Escanda escasa en el Bronce:** «The sparse presence of *T. dicoccum* in Northwestern Iberia must be noticed». En Penalba aparecieron 2 kg de mijo y 70 kg de *T. dicoccum* (pág. 53).
- **Ni espelta ni avena cultivada** en ningún yacimiento del Bronce. La espelta y la avena son del Hierro (pág. 53).
- **La cebada desnuda pierde peso** frente a la vestida a lo largo del Bronce (págs. 44 y 53–54).
- **Lino y adormidera**, solo en la fosa de Freixo (pág. 54).
- **Bellotas:** son el único fruto silvestre presente de forma constante, y su recolección fue «probably an important complement to agriculture» (pág. 54).
- **Fortificación rara en el Bronce Final:** «actual fortification is rare during this period» (pág. 55). Encaja con `03-bronce.md` §5 (primeros castros).
- **Isótopos de Cova do Santo** (1890–1600 cal BC): no hay señal de plantas C4, así que no se comía mijo (pág. 53).

**Propuesta para Iria:** marcar `tereso_et_al_2016` como `"verificada": true` en `data/fuentes.json`, con estas páginas en la nota, y aplicar las correcciones 1 a 3.

## 2. Las que siguen sin abrir, y por qué

Comprobado hoy desde la nube con `curl` y con la herramienta de lectura web del estudio. La columna «PC, mañana» sale de `build/pc-web/dl/fuentes/informe.tsv` y de las páginas guardadas en esa carpeta.

| Fuente | Nube, hoy | PC, mañana | Causa |
|---|---|---|---|
| Fábregas y Suárez Otero 1999 (`ojs.uv.es/…/saguntumextra/…/2800/2379`) | `ojs.uv.es` redirige a `turia.uv.es`, que no está permitido | 429, y después Edge recibió la página de Anubis («¡Oh no! … insufficient time», Anubis v1.28.2) | La revista de la Universitat de València se ha mudado a `turia.uv.es` y tiene **Anubis**, una protección antirrobots que exige resolver un cálculo en el navegador. Ya no es un problema de esperar entre peticiones |
| Armada Pita 2002 (`ojs.uv.es/…/saguntum/…/1896/1405`) | Igual | Igual (429, luego Anubis) | Igual |
| Prieto Martínez 2023 (doi 10.7203/SAGVNTVM.55.22980) | `doi.org` lleva a `ojs.uv.es` y luego a `turia.uv.es` | Igual (429, luego Anubis; destino final `turia.uv.es/…/article/view/22980`) | Igual |
| Macizo Central Ourensano (`core.ac.uk/download/322909497.pdf`) | 403 con la página «Just a moment…» de Cloudflare | 403, y en Edge la misma verificación de Cloudflare | **Cloudflare**, otra protección antirrobots. No se intentó saltar |
| `ler.letras.up.pt/uploads/ficheiros/12937.pdf` | El **certificado de seguridad del sitio está caducado** (curl, error 60). No se desactivó la comprobación | Sin respuesta (000) | Fallo del propio sitio |
| UNU, lactancia (`archive.unu.edu/…/8F174E0d.htm`) | 503: «This site is offline… temporarily taken offline» | 503 | Archivo de la UNU fuera de línea |
| EDH HD022582 | 200, pero es la página de Anubis (v1.23.1) | Ídem | Anubis. No se intentó saltar |
| Paulo Fabio Máximo (RAH) | `dbe.rah.es/biografias/21859/paullus-fabius-maximus` redirige a `historia-hispanica.rah.es/biografias/15862-paullus-fabius-maximus`, que no está permitido | La búsqueda acabó en la portada (49 caracteres) | El Diccionario Biográfico se ha mudado de dominio |

**Red de la nube:** el director aprobó hoy seis dominios en el entorno «JUEGO-CELTA»: `ojs.uv.es`, `doi.org`, `archive.unu.edu`, `ler.letras.up.pt`, `dbe.rah.es` y `repositorium.uminho.pt` (con este último bajó Tereso). La segunda propuesta (`turia.uv.es`, `historia-hispanica.rah.es` y `web.archive.org`) la **rechazó el servicio de entornos**, no el director, y no se aplicó.

### 2.1 Lo que se vio solo en el buscador (sigue [SIN VERIFICAR])

Nada de esto es lectura del texto. Sirve para saber qué buscar cuando se abran:
- **Fábregas y Suárez Otero 1999:** *Saguntum-PLAV* Extra 2: 541–548. El resumen habla de «episodios deforestadores a partir del V milenio Cal. BC que a mediados de éste van acompañados de la presencia de cereal», como dice `01-neolitico.md`. Hay copia en Minerva (USC), `hdl.handle.net/10347/24607`, archivo `1999_saguntum_fabregas_proceso.pdf` (691 KB).
- **Armada Pita 2002:** «A propósito del Bronce Atlántico y el origen de los calderos de remaches peninsulares», *Saguntum* 34: 91–104 (una bibliografía da 91–103). Es el título que ya usa `03-bronce.md`. **La cita de `data/fuentes.json` no coincide:** habla de un artículo «sobre … el banquete y la desigualdad» con título sin verificar; habrá que cambiarla. Según el resumen, los calderos peninsulares serían de los ss. XI–X cal BC, no de los VIII–VII.
- **Prieto Martínez 2023:** *SAGVNTVM* 55: 91–116, licencia CC BY-NC-ND 4.0, con copia en Minerva (`hdl.handle.net/10347/38464`). El resumen dice que pocos vasos campaniformes tuvieron un papel realmente funerario y que su función principal fue la apropiación ritual del espacio neolítico, como dice `02-calcolitico.md`.
- **Macizo Central Ourensano:** el buscador relaciona la frase de los «8 años» con un proyecto de fin de carrera de la UAB de 2012, de Pablo Agustín García, sobre la recurrencia de incendios en la vegetación y el suelo (`ddd.uab.cat/pub/trerecpro/2012/hdl_2072_205712/PFC_PabloAgustinGarcia_part01.pdf`; en CORE, `13325268`, también con Cloudflare). Según el extracto, en una media de unos 8 años hay un matorral bien desarrollado, y para volver al bosque hace falta bosque cerca. **No se sabe si es el mismo documento que CORE 322909497.**
- **UNU:** según el extracto del buscador, sin lactancia el intervalo entre nacimientos sería de **unos 20 meses**. `sociedad-y-demografia.md` dice **18,5 meses**. Hay que mirarlo al leer la página.
- **EDH HD022582:** una enciclopedia secundaria (Hispanopedia, «Estela de Nícer») sitúa el hallazgo en 1933, por Arturo Barcia García, en La Pedreira (La Corredoira, parroquia de Piantón, Vegadeo), y lee NICER / CLVTOSI. Esto concuerda con `pueblos-y-onomastica.md`.
- **Paulo Fabio Máximo (RAH):** nacido en Roma hacia el 46 a. C. y muerto en el 14 d. C.; gobernó la Citerior **entre el 4 y el 1 a. C.**; Roddaz fecha su viaje de inspección por el Noroeste en el 3–2 a. C. Esto concuerda con `05-conquista-romana.md`, pero todavía no se ha leído la entrada.
- **`ler.letras.up.pt` 12937:** el buscador no identifica el documento.

### 2.2 Cómo se podrían abrir (sin saltar ninguna protección)

- **Copias en repositorios:** Minerva (USC) para Fábregas y Suárez Otero 1999 y Prieto 2023; el repositorio de la UAB (`ddd.uab.cat`) para el trabajo del Macizo Central Ourensano.
- **Copias archivadas en la Wayback Machine** (`web.archive.org`): las páginas de Valencia y de la EDH anteriores a Anubis, la de la UNU y el PDF de `ler.letras.up.pt`, si están archivados.
- **RAH:** la dirección nueva, `historia-hispanica.rah.es`.
- **Dónde hacerlo:** dos caminos.
  - En la nube, permitiendo `minerva.usc.gal`, `ddd.uab.cat`, `historia-hispanica.rah.es` y `web.archive.org` (lo decide el director en los ajustes del entorno).
  - En el PC, con un solo script (una sola aprobación), como `lote.py`. El director eligió este camino (ver §3).

## 3. El script para el PC (preparado, sin ejecutar)

El director eligió el PC. El script está en esta rama, en [`tools/pc/reintentos.py`](../../tools/pc/reintentos.py), con su lector de PDF [`tools/pc/pdftext.py`](../../tools/pc/pdftext.py). Solo usa la biblioteca estándar de Python y el `curl` de Windows.
- **Qué hace, por fuente y en orden:**
  - Minerva por su API: Fábregas y Suárez Otero, Prieto.
  - Copias de la Wayback Machine, sacadas de su índice (CDX): las tres de Valencia, la UNU (página y portada del libro), CORE, `ler.letras.up.pt` y la EDH (tanto `edh.ub` como el dominio antiguo, `edh-www.adw`).
  - El repositorio de la UAB: las dos partes del trabajo del Macizo Central Ourensano.
  - La dirección nueva de la RAH. Si `curl` recibe la página sin la biografía, la abre con Edge, y solo en ese caso.
  - Reintenta además una vez las tres direcciones de Valencia, con más de un minuto entre una y otra, para dejar constancia.
  - Nunca intenta saltar una página de Anubis o de Cloudflare: la anota como «BLOQUEO antirrobots» y pasa a la siguiente vía.
- **Qué deja:** todo en `build/pc-web/dl/reintentos/`, fuera del repositorio. Cada documento (`.pdf` o `.html`) va con su texto en `.txt`, más `informe.tsv`, `registro.txt` y las páginas fallidas en `fallos/`. Tarda unos 5 minutos y tiene un tope de 9.
- **El lector de PDF:** el PC no tiene `pdftoppm` ni `pypdf`, y no se instaló nada. El lector se probó en la nube con tres PDF (Tereso 2016, de Elsevier; Vallejo 2021 e Olivares 2022, de InDesign). Recupera el 97–98 % de las palabras que saca `pdftotext` y conserva tildes y eñes.
- **Prueba en la nube:** se ejecutó con los dominios que la nube permite. Bajó y leyó el PDF de Tereso, marcó la página de Anubis de la EDH como bloqueo y anotó cada fallo en `informe.tsv`.
- **Por qué no se ejecutó:** cuando iba a copiarlo al PC, la sesión de la nube se reinició y «javi» quedó **fuera de línea**. No llegó a escribirse nada en el PC.
- **Para lanzarlo:** con Claude abierto en el PC (sesión local o conectada) y desde la carpeta Lethes, con esta rama traída:

  ```bash
  python -I tools/pc/reintentos.py
  ```

  Después hay que leer los `.txt` de `build/pc-web/dl/reintentos/` y completar §1 y §2.1 de este informe.

## 4. De paso

- **Olivares Pedreño 2022** (`olivares_2022` en `data/fuentes.json`, que duda entre «231–247 o 235–251»): el PDF de *Complutum*, bajado en la nube para probar el lector, lleva en la cabecera «Complutum 33(1) 2022: 231-247». **Son las págs. 231–247.**
