#!/bin/bash
# run.sh nombre "opciones" < órdenes en stdin
B=/home/user/JUEGO-CELTA/.claude/worktrees/agent-ae45998497760bd01/build/uxia-jugable/sim/galsim_texto
n=$1; shift
cat > $n.txt
printf 'fin\n' >> $n.txt
timeout 300 $B $@ --guion $n.txt < /dev/null > $n.out 2>&1
echo "exit $? lines $(wc -l < $n.out)"
