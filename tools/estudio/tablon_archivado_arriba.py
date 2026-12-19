"""Puts the "## Archivado" block right under the tablón header, above the first note.
Usage (from the repository root): python3 tools/estudio/tablon_archivado_arriba.py"""
p='docs/tablon.md'
L=open(p,encoding='utf-8').read().split('\n')
idx=[k for k,l in enumerate(L) if l=='## Archivado']
arch=[l for l in L if l.startswith('- `docs/tablon/archivo')]
L=[l for l in L if l!='## Archivado' and not l.startswith('- `docs/tablon/archivo')]
first=next(k for k in range(len(L)) if L[k].startswith('### '))
L[first:first]=['## Archivado','',arch[0],'']
s='\n'.join(L)
while '\n\n\n' in s: s=s.replace('\n\n\n','\n\n')
open(p,'w',encoding='utf-8').write(s)
