import sys,re
# split output into blocks by echoed commands "> ..."; print words per block
txt=open(sys.argv[1],encoding='utf-8').read().split('\n')
blk=[];cmd='(inicio)';out=[]
for l in txt:
    if l.startswith('> '):
        out.append((cmd,blk));cmd=l[2:];blk=[]
    else: blk.append(l)
out.append((cmd,blk))
for c,b in out:
    w=sum(len(x.split()) for x in b)
    print(f"{w:6d} pal {len(b):4d} lín | {c}")
