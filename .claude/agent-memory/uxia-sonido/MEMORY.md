# Memoria de uxia-sonido

Notas propias entre sesiones: lo que el director me dice directamente y lo que me sirve recordar. Lo que ya está en docs/ no se copia aquí.

## Aprendido (16-12)
- Freesound: el buscador HTML (`/search/?q=…&f=license:"Creative Commons 0"`) va sin cuenta; da 403 si se pide rápido (esperar 3 s entre peticiones). La licencia está en la página del sonido («Go to the full license text»). Vistas previas `…-hq.mp3` (128 kb/s) en cdn.freesound.org sin cuenta; originales, con cuenta (tareas-pc §6).
- xeno-canto: el cárabo en España, 30/30 NC. No contar con xeno-canto para aves.
- No hay grabación libre de molino de vaivén (las de «quern» de neilg son rotatorias): síntesis o grabación propia.
- Sin scipy en la nube; numpy sí. Filtros por FFT, limitador de ffmpeg sobremuestreado a 176,4 kHz para no pasar de −1 dBTP tras Vorbis.
- Muestra y guion: `docs/audio/` (mezcla_muestra.py, semilla fija).
