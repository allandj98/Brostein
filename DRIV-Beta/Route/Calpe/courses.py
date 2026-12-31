from graph import W, N, base, run
from pathlib import Path
import numpy as np
import json
from terrain import DEM
import sys
camp=1079392675 # Avinguda dels Exèrcits Espanyols, heading east
fustera=11294927261
benissa=4460982831
moraira=1105535974
gata=1181180509
xalo=6808259958
summit=247643960
altea=9785452867
senija=1946815191
trips={'calpecosta':[camp,fustera,benissa,camp],
       'calpevall':[camp,moraira,gata,xalo,camp],
       'calperates':[camp,fustera,senija,summit,altea,camp]}
def smooth(z,sigma):
    b=int(np.ceil(sigma*3.2))
    k=np.exp(-.5*(np.arange(-b,b+1)/sigma)**2)
    return np.convolve(np.pad(z,b,'wrap'),k/k.sum(),'valid')
def lengths(p):
    return np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
def interp(values,xp,fp):
    return np.column_stack([np.interp(values,xp,c) for c in fp.T])
def course(name,nodes,dem,out):
    edges=sum((run(a,b) for a,b in zip(nodes,nodes[1:])),[])
    print(name,'repeats',len(edges)-len(set(a for a,b,w in edges)))
    assert not any(a==edges[i-1][1] and b==edges[i-1][0] for i,(a,b,w) in enumerate(edges))
    assert all('motorway' not in W[w][0]['highway'] and W[w][0].get('bicycle')!='no' for _,_,w in edges)
    raw=np.array([N[a] for a,b,w in edges]+[N[camp]])
    d=lengths(raw)
    # Round only at the scale of a bike turning into a street. Cap curvature at abrupt intersections.
    s=np.linspace(0,d[-1],int(d[-1]*2),endpoint=False)
    fine=interp(s,d,raw)
    xy1=np.column_stack([smooth(a,5.6) for a in fine.T])
    for _ in range(6):
        a=np.roll(xy1,-1,axis=0)-xy1
        theta=np.arctan2(a[:,1],a[:,0])
        delta=np.abs(np.angle(np.exp(1j*(theta-np.roll(theta,1)))))
        sharp=delta/np.maximum(.05,np.linalg.norm(a,axis=1))
        mask=np.clip((sharp-.13)*16,0,1)
        if not mask.any():break
        mask=np.maximum.reduce([np.roll(mask,i) for i in range(-10,11)])
        target=np.column_stack([smooth(a,5.) for a in xy1.T])
        xy1+=smooth(mask,4.)[:,None]*(target-xy1)
    path=np.vstack([xy1,xy1[0]])
    l=lengths(path)
    u=np.linspace(0,l[-1],round(l[-1]/2),endpoint=False)
    p=interp(u,l,path)
    source_station=np.interp(u,l,np.r_[s,d[-1]])
    wids=np.array([w for a,b,w in edges])[np.searchsorted(d,source_station,side="right")-1]
    flags=[W[w][0] for w in wids]
    # Filter rooftop and bridge artefacts in the surface model. Keep the backs of climbs.
    z=dem.local(*p.T)
    keep=np.array([not t.get('bridge') and not t.get('tunnel') for t in flags])
    z=np.interp(u,u[keep],z[keep])
    z0=smooth(z,17)
    z=smooth(z0+np.clip(z-z0,-3.5,3.5),18.5)

    if name=="calperates":
        i=np.argmin(np.linalg.norm(p-N[summit],axis=1))
        print('summit',i*2,z[i],z[i-3250])
        # Preserve the surveyed road pass. Filter cliff and canopy artefacts around the hairpins.
        z+=(626.-z[i])*np.exp(-.5*((u-u[i])/170)**2)
    print('slope',np.diff(z).min()*50,np.diff(z).max()*50)
    for j in range(4):
        grade=np.abs(np.roll(z,-1)-z)
        if grade.max()<.315:break
        w=smooth((grade>.25).astype(float),35)
        z+=np.minimum(w*3,1)*(smooth(z,35)-z)
    assert max(abs(np.diff(z)))<.45
    full=np.column_stack([p,z])
    full=np.vstack([full,full[0]])
    np.savetxt(out/(name+'.csv'),full,delimiter=',',fmt='%.5f',newline='\n')
    segs=np.r_[0,np.flatnonzero(wids[:-1]!=wids[1:])+1,len(p)]
    trace=[[int(a),int(b),wids[a]] for a,b in zip(segs,segs[1:])]
    (base/(name+'-segments.json')).write_text(json.dumps(trace))
    np.savez(base/(name+'-verify.npz'),source=raw,station=source_station)
    dx=lengths(full[:,:2])
    angle=np.unwrap(np.arctan2(*np.diff(full[:,:2],axis=0).T[::-1]))
    errors=np.linalg.norm(p-interp(source_station,d,raw),axis=1)
    print(name,'rows',len(full),'actual/raw',round(dx[-1]),round(d[-1]),'rise',round(np.maximum(0,np.diff(full[:,2])).sum()),'peak',round(max(z)),np.argmax(z)*2,'slope',np.round([np.diff(z).min()*50,np.diff(z).max()*50],1),'minstep',round(min(np.diff(dx)),3),'sharpest',round(abs(np.diff(angle)).max()*57.3,1),'error p95 max',np.round(np.percentile(errors,[95,100]),2))
    for n in nodes[1:-1]:
        i=np.argmin(np.linalg.norm(p-N[n],axis=1))
        print(n,'@',i*2,round(z[i]),end='   ')
    print()
if __name__=='__main__':
    dem=DEM(base)
    for name,nodes in trips.items():course(name,nodes,dem,Path(sys.argv[1]))
