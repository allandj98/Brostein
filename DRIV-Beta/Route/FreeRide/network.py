"""Connected, undirected Oslo roads. Centre lines in the shared Gressbanen frame."""
import csv
import json
from pathlib import Path
import numpy as np

HERE=Path(__file__).resolve().parent
DATA=HERE.parents[1]/'Content/DrivData'
NAMES=['Valle Hovin','Operaen','Dildonissen','Gressbanen','Teknisk museum','Svartskog',
       'Grefsenkollen','Tryvannstårnet','Bogstad camping','Galgeberg','Carl Berner','Sinsen',
       'Nydalen','Hammeren','Skar','Skansebakken','Ankerveien','Olaf Bulls vei','Solveien',
       'Ekebergsletta','Kolbotn','Ingierstrand','Grenseveien','Oslo gate','Bjørvika',
       'Holmenkollveien','Kjelsås','Maridalen']

def read(name):
    return np.loadtxt(DATA/(name+'.csv'),delimiter=',')

def distance(p):
    return np.r_[0,np.cumsum(np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1))]

def evenly(p):
    d=distance(p)
    return np.column_stack([np.interp(np.linspace(0,d[-1],round(d[-1]/2)+1),d,x)for x in p.T])

def network():
    roads={name:read(name)for name in ('ekeberg','dawn-patrol','ring3','grefsen','maridalen','sorkedalen')}
    e,d,r,g,m,s=roads.values()
    links=np.loadtxt(HERE/'links.csv',delimiter=',')
    link=[links[links[:,0]==i,1:] for i in range(5)]
    tower=read('tryvann-tarn')[:212]+s[-1]
    tower[:20]+=(s[-1]-tower[0])*np.linspace(1.,0.,20)[:,None]
    nodes=np.array([link[0][0],e[0],d[0],r[0],m[0],d[9104],g[-1],tower[-1],s[0],
        e[6492],e[7571],g[1650],r[5784],m[2160],m[4238],s[4412],s[8949],s[9596],
        d[1335],e[3624],d[6128],d[11554],link[0][-1],e[554],e[344],s[11818],
        m[305],m[4116]])
    edges=[]
    def add(a,b,tag,source,start=0,end=0,p=None):
        if p is None:p=roads[source][start//2:end//2+1].copy()
        else:p=p.copy()
        # Blend small differences between independent map surveys smoothly.
        for i,line in ((a,p),(b,p[::-1])):
            delta=nodes[i]-line[0]
            if np.linalg.norm(delta)>8:raise ValueError((a,b,i,delta))
            w=np.linspace(1.,0.,min(len(line)//2,65))
            line[:len(w)]+=(w*w*(3.-2.*w))[:,None]*delta
            line[0]=nodes[i]
        edges.append((a,b,tag,source,start,p))
    def city(a,b,i):add(a,b,'urban','link',p=link[i])
    city(0,22,0)
    city(9,23,2)
    add(1,24,'urban','ekeberg',0,688)
    add(2,18,'urban','dawn-patrol',0,2670)
    add(3,25,'climb','sorkedalen',22836,23636)
    add(4,26,'urban','maridalen',0,610)
    add(5,21,'coast','dawn-patrol',18208,23108)
    add(3,12,'ring','ring3',0,11568)
    add(18,20,'urban','dawn-patrol',2670,12256)
    add(20,5,'coast','dawn-patrol',12256,18208)
    add(21,18,'coast','dawn-patrol',23108,32798)
    add(24,23,'urban','ekeberg',688,1108)
    add(23,2,'urban','ekeberg',1108,1540)
    add(2,19,'climb','ekeberg',5544,7248)
    add(19,9,'urban','ekeberg',7248,12984)
    add(9,10,'urban','ekeberg',12984,15142)
    add(10,11,'urban','ekeberg',15142,16720)
    add(12,11,'urban','grefsen',568,3300)
    add(11,6,'climb','grefsen',3300,7898)
    add(12,26,'urban','ring3',11568,13598)
    add(26,13,'forest','maridalen',610,4320)
    add(13,27,'forest','maridalen',4320,8232)
    add(27,14,'forest','maridalen',8232,8476)
    add(27,13,'forest','maridalen',8772,13360)
    add(8,15,'forest','sorkedalen',0,8824)
    add(8,16,'forest','sorkedalen',17694,17898)
    add(16,17,'climb','sorkedalen',17898,19192)
    add(16,25,'urban','sorkedalen',20506,22006)
    add(25,7,'climb','sorkedalen',23636,p=np.vstack((s[11818:-1],tower)))
    city(22,9,1)
    city(24,1,3)
    city(22,10,4)
    return nodes,edges

def offsets(edges):
    # Keep the Ring 3 mesh at its original station indices for tunnel fixtures.
    order=[7]+[i for i in range(len(edges)) if i!=7]
    start={}
    n=0
    for i in order:
        start[i]=n
        n+=len(edges[i][-1])
    return start,order

def bake():
    nodes,edges=network()
    start,order=offsets(edges)
    np.savetxt(DATA/'oslo-free.csv',np.vstack([edges[i][-1]for i in order]),fmt='%.4f',delimiter=',')
    with (DATA/'oslo-free-nodes.csv').open('w',encoding='utf8',newline='')as f:
        for i,xyz in enumerate(nodes):f.write(f'{i},{NAMES[i]},'+','.join(f'{z:.4f}' for z in xyz)+'\n')
    with (DATA/'oslo-free-edges.csv').open('w',encoding='utf8',newline='')as f:
        for i,(a,b,tag,source,at,p)in enumerate(edges):
            f.write(f'{i},{a},{b},{tag},{start[i]},{len(p)}\n')
            step=np.diff(distance(p))
            print(i,a,b,start[i],len(p),round(step.min(),2),round(step.max(),2),round(np.abs(np.diff(p[:,2])).max(),2))
if __name__=='__main__':bake()
