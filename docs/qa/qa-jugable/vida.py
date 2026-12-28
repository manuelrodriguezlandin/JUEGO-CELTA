import subprocess, select, sys, os, re
# vida.py pick days outfile [args...] ; env ANSWER=1|2|3|cycle, EVERY="cmd1;cmd2" cada noche, WEEK="cmd" cada 7 noches
B='/home/user/JUEGO-CELTA/.claude/worktrees/agent-ae45998497760bd01/build/uxia-jugable/sim/galsim_texto'
pick, days, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
p = subprocess.Popen([B]+sys.argv[4:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=os.path.dirname(os.path.abspath(out)))
fd=p.stdout.fileno(); log=open(out,'w')
def read(idle=0.05, first=60):
    buf=b''; t=first
    while True:
        r,_,_=select.select([fd],[],[],t)
        if not r: break
        d=os.read(fd,65536)
        if not d: break
        buf+=d; t=idle
    s=buf.decode('utf-8','replace'); log.write(s); log.flush(); return s
def cmd(c):
    log.write('\n> '+c+'\n'); p.stdin.write((c+'\n').encode()); p.stdin.flush(); return read()
read()
for c in pick.split(';'): cmd(c)
ans=os.environ.get('ANSWER','1'); k=[0]; seen=set()
def handle(s):
    for m in re.finditer(r'\(responder (\d+) <1-3>', s):
        if m.group(1) in seen: continue
        seen.add(m.group(1))
        a = str(1+(k[0]%3)) if ans=='cycle' else ans; k[0]+=1
        cmd('responder %s %s'%(m.group(1),a))
night=0; n=0
while night<days and n<8000:
    n+=1
    s=cmd('seguir'); handle(s)
    if '— Noche' in s:
        night+=1; seen.clear()
        for c in filter(None, os.environ.get('EVERY','').split(';')): cmd(c)
        if night%7==0:
            for c in filter(None, os.environ.get('WEEK','').split(';')): cmd(c)
cmd('fin'); read(first=3); log.close()
