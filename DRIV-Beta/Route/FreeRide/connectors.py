"""Optional import from the original Ekeberg extract, before network.py."""
import json, sys
from pathlib import Path
import numpy as np
from PIL import Image

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'Maridalen'))
from roads import graph_of,path_between,chain,local,sample,smooth,glob,utm,runs
base=Path(sys.argv[1])

m,n=json.loads((base/'osm.json').read_text(encoding='utf8'))
allowed=[]
for t,l in m:
 if t.get('name') in ('Dronning Eufemias gate','Bispegata','St. Halvards gate','Oslo gate') and t.get('highway') in ('trunk','trunk_link','secondary','primary','tertiary','unclassified','residential','service','living_street','pedestrian','cycleway'):
  t=dict(t,highway='residential',access='yes',motor_vehicle='yes',bicycle='yes')
 if not t.get('highway') or t.get('highway') in ('motorway','motorway_link','trunk_link') or t.get('tunnel')=='yes' or t.get('bicycle')=='no':continue
 if t.get('highway')=='trunk' and t.get('name') not in ('Dronning Eufemias gate','Bispegata','Grenseveien','Strømsveien','Oslo gate','Schweigaards gate'):continue
 allowed.append((t,l))
graph=graph_of(allowed)
for a,es in list(graph.items()):
 for d,b,t in es.copy():graph[b].append((d,a,t))
INN=(10.8045749,59.9165914); X=(10.8008048,59.915575); GAL=(10.7799299,59.907218);CARL=(10.7760139,59.9260118);OPE=(10.7499752,59.9089864)
lines=[]
for a,b in [(INN,X),(X,GAL),(GAL,OPE),(X,CARL)]:
 edges=path_between(graph,a,b)
 print(a,b,round(sum(np.linalg.norm(local(utm(*a))-local(utm(*b)))for a,b,t in edges)),[(edges[i][0],k) for i,j,k in runs([t.get('name')for a,b,t in edges])])
 lines.append(edges)
edges=lines
t=np.array(Image.open(base/'dtm.tiff'))
def bake(es):
    p=np.array([local(utm(*a))for a,b,x in es]+[local(utm(*es[-1][1]))])
    a=sample(p,np.arange(0,chain(p)[-1]+1,1.))
    q=np.column_stack([smooth(v,7.)for v in a.T])
    q[:24]+=(p[0]-q[0])*np.linspace(1,0,24)[:,None]
    q[-24:]+=(p[-1]-q[-1])*np.linspace(0,1,24)[:,None]
    p=sample(q,np.linspace(0,chain(q)[-1],round(chain(q)[-1]/2)+1))
    i,j=((glob(p)-[260000,6655000])/[10,-10]).astype(int).T
    z=smooth(t[j,i],15.)
    return np.c_[p,z]
allrows=[]
for i,line in enumerate([edges[0],edges[1],edges[2][:72],edges[2][110:],edges[3]]):
 p=bake(line)
 allrows.extend([i,*x]for x in p)
np.savetxt(here/'links.csv',allrows,fmt='%d,%.4f,%.4f,%.4f')
