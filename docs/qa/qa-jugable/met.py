import re,sys
def parse(fn):
    txt=open(fn).read()
    blocks=re.split(r'\n(?=== )',txt)
    out=[]
    for b in blocks:
        m=re.match(r'== (.*?) · .*?día (\d+) de la partida',b)
        if not m: continue
        d=int(m.group(2))
        g=lambda p:(re.search(p,b,re.M).group(1) if re.search(p,b,re.M) else '-')
        out.append((d,{
          'pob':g(r'^Castrolandín: (\d+) personas'),
          'casas':g(r'^Castrolandín: \d+ personas en (\d+)'),
          'comida':g(r'^Comida: ([^·\n]*)'),
          'lena':g(r'^Leña: para unos (\d+)'),
          'prest':g(r'^Prestigio: (\d+)'),
          'conf':g(r'confianza (\d+)'),
        }))
    return out
a=dict(parse(sys.argv[1])); b=dict(parse(sys.argv[2]))
keys=['pob','casas','comida','lena','prest','conf']
print('dia', *keys, sep='\t')
for d in sorted(set(a)|set(b)):
    ra=a.get(d,{}); rb=b.get(d,{})
    if ra!=rb or len(sys.argv)>3:
        print(d, *[f"{ra.get(k,'?')}|{rb.get(k,'?')}" if ra.get(k)!=rb.get(k) else ra.get(k,'?') for k in keys], sep='\t')
