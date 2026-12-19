"""Resolves git merge conflicts in docs/tablon.md (and other append-only notes) keeping both sides:
the incoming notes first, then ours. Usage: python3 tools/estudio/tablon_resolver.py docs/tablon.md
After it, run tools/estudio/tablon_archivado_arriba.py so the archive note stays under the header.
Check that no note lost its "### " header (two "- **Hecho" in a row under one header)."""
import re,sys
pat=re.compile(r'^<<<<<<< HEAD\n(.*?)^=======\n(.*?)^>>>>>>> [^\n]+\n',re.S|re.M)
for p in sys.argv[1:]:
    s=open(p,encoding='utf-8').read()
    n=len(pat.findall(s))
    s=pat.sub(lambda m: m.group(2)+m.group(1),s)
    if p.endswith('tablon.md'):
        s=re.sub(r'([^\n])\n(### )',r'\1\n\n\2',s)
    open(p,'w',encoding='utf-8').write(s)
    print(p,n)
