from terrain import *
import terrain, sys, os, time
base=Path(sys.argv[1])
roads=read_roads(Path(sys.argv[2]))
g=Ground(base)
t=time.time()
zeta=np.fromfile(base/'torrox-relief.bin',dtype='uint8')
fmt,v,f,c,b,w=struct.unpack('<4s5i',zeta[:24])
assert fmt==b'TRX1' and 24+12*v+12*f+4*(c+7*b+4*w)==len(zeta)
samples=np.frombuffer(zeta,dtype=[('x','<i2'), ('y','<i2'), ('z','<u2'), ('rgb','u1',3), ('normal','i1',3)],count=v,offset=24)
indices=np.frombuffer(zeta,dtype='<i4',count=f*3,offset=24+v*12).reshape(f,3)
coast=np.frombuffer(zeta,dtype='<f4',count=c,offset=24+v*12+f*12)
cells=(samples['x'][indices[:,0]].astype(int)//4096)*64+samples['y'][indices[:,0]].astype(int)//4096
assert (np.diff(cells)>=0).all() and len(np.unique(cells))<=256
assert np.isfinite(coast).all() and len(coast)==7169
assert samples['normal'][:,2].min()>=0
assert np.max(np.abs((samples['z']*.05-100)-g.xyz[:,2]))<1e-6
assert np.array_equal(samples['x'],g.xyz[:,0])
assert np.array_equal(samples['y'],g.xyz[:,1])
print(f'{v} vertices, {f} triangles, {len(np.unique(cells))} 4km tiles, {b} roofs {w} trees')
print('Coast range',np.min(coast),np.max(coast),'jumps',np.max(np.abs(np.diff(coast))))
t0=indices[:,0]
t1=indices[:,1]
t2=indices[:,2]
def keys(a,b):return (np.minimum(a,b).astype(np.int64)<<32) + np.maximum(a,b)
links=np.concatenate((keys(t0,t1),keys(t1,t2),keys(t0,t2)))
pairs,n=np.unique(links,return_counts=True)
assert n.max()==2
border=np.flatnonzero(n==1)
a,b=(pairs[border]>>32).astype(int), (pairs[border]&0xffffffff).astype(int)
xx=g.xyz[:,0]; yy=g.xyz[:,1]
bad=~(((xx[a]==X0) & (xx[b]==X0))|((xx[a]==X1) & (xx[b]==X1))|((yy[a]==Y0)&(yy[b]==Y0))|((yy[a]==Y1)&(yy[b]==Y1)))
print('Loose interior edges',bad.sum(),len(border),'first',g.xyz[a[bad]][:3])
assert not bad.any()
for name,road in roads.items():
    dif=np.diff(road,axis=0)
    rr=np.vstack((road[:-1],road[:-1]+.5*dif))
    norm=dif[:,:2]/np.linalg.norm(dif[:,:2],axis=1)[:,None]
    right=np.tile(norm[:,::-1]*(-1,1),(2,1))
    q=rr[:,None,:2]+right[:,None,:]*np.linspace(-4.45,4.45,15)[None,:,None]
    z=g.height(q[:,:,0],q[:,:,1])
    delta=rr[:,2,None]-z
    print(name,np.percentile(delta,[0,1,50,99,100]).round(3),'intersections',np.sum(delta<.06), 'time',time.time()-t)
    idx=np.flatnonzero(np.min(delta,axis=1)<.06)
    if len(idx):print('min',idx[:15],np.min(delta[idx],axis=1)[:15])
print('Complete',round(time.time()-t,1),'s')
