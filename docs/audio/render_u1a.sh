#!/bin/sh
# Render the U1a beds and one-shots (mezcla_u1a.py) to Ogg Vorbis at their target loudness.
# Usage: sh render_u1a.sh <rawdir with mezcla_u1a.py output> <outdir, e.g. docs/audio/u1a>
# Targets (sonido.md section 17.2): the beds keep their level relative to each other, so the game
# plays them at volume 1 and only fades between them. No limiter: mezcla_u1a.py tames the crests,
# so the loops stay seamless; the check at the end prints the true peak (must be <= -1 dBTP).
set -e
RAW="$1"; OUT="$2"
mkdir -p "$OUT"
target() {
  case "$1" in
    lecho_calma) echo -30 ;; lecho_orballo) echo -27 ;; lecho_viento) echo -23 ;; lecho_lluvia) echo -22 ;;
    petirrojo_*|carabo_*) echo -30 ;; corneja_*) echo -28 ;; trueno_*) echo -24 ;;
  esac
}
for f in "$RAW"/*.raw; do
  name=$(basename "$f" .raw)
  want=$(target "$name")
  have=$(ffmpeg -hide_banner -nostats -f f32le -ar 44100 -ac 2 -i "$f" -af ebur128 -f null - 2>&1 \
         | awk '/Integrated loudness/{getline; print $2}')
  gain=$(echo "$want - ($have)" | bc -l)
  ffmpeg -hide_banner -loglevel error -y -f f32le -ar 44100 -ac 2 -i "$f" -af "volume=${gain}dB" \
         -c:a libvorbis -q:a 3 "$OUT/$name.ogg"
  meas=$(ffmpeg -hide_banner -nostats -i "$OUT/$name.ogg" -af ebur128=peak=true -f null - 2>&1 \
         | awk '/Integrated loudness/{getline; i=$2} /True peak/{getline; p=$2} END{print i" LUFS, pico "p" dBTP"}')
  echo "$name: $meas"
done
