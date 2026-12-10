"""Summarize our own bounded diagnostic report; never reads game files."""
import pathlib, re, sys, collections
lines=pathlib.Path(sys.argv[1]).read_text(encoding='utf-8-sig').splitlines()
nodes={}; children=collections.defaultdict(list); texts={}
for line in lines:
    if line.startswith('NODE '):
        fields=dict(re.findall(r'(\w+)=(\S*)',line))
        nodes[fields['at']]=fields
        children[fields['parent']].append(fields['at'])
    elif line.startswith('TEXT '):
        m=re.match(r'TEXT index=(\d+) owner=\S+ value=(.*)',line)
        if m: texts[m[1]]=m[2]
def show(at,path,depth=0):
    n=nodes[at]
    print(path,'i='+n['index'],'vt='+n['vt'],'flags='+n['flags'],repr(texts.get(n['index'],'')))
    if depth>=8:return
    for i,ch in enumerate(children[at]):show(ch,path+'.'+str(i),depth+1)
for n in nodes.values():
    if n['index'] in sys.argv[2:]:show(n['at'],n['index'])
styles=collections.Counter()
for value in texts.values():
    styles.update(re.findall(r'\x15([^\x15\s]+)',value))
print('STYLES',dict(styles),'TEXTS',len(texts))
