import sys,re
# usage: entre.py file start_regex end_regex [nth]
t=open(sys.argv[1],encoding='utf-8').read()
n=int(sys.argv[4]) if len(sys.argv)>4 else 1
pos=0
for k in range(n):
    m=re.search(sys.argv[2],t[pos:],re.M); s=pos+m.start(); pos=s+1
e=re.search(sys.argv[3],t[s:],re.M)
seg=t[s:s+e.start()]
print(len(seg.split()),'palabras,',seg.count('\n'),'líneas')
if '-v' in sys.argv: print(seg)
