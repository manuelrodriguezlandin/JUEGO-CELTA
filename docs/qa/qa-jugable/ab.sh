#!/bin/bash
# ab.sh nombre [opciones] < órdenes del día 0 ; compara con el control ctl (semilla 23)
n=$1; shift
(cat; cat tail45.txt) | ./run.sh $n --seed 23 "$@" >/dev/null
python3 met.py ctl.out $n.out
echo "-- líneas de novedades distintas (control < > prueba):"
diff <(grep '^  - ' ctl.out | sort -u) <(grep '^  - ' $n.out | sort -u) | grep '^[<>]' | cut -c1-200 | head -${MAXL:-25}
