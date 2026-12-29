"""Bake two right-hand lines from the shared Oslo road network. Units are metres.
Keep 2 m stationing of the source roads. DrivRide integrates actual lane length.
Run this from any directory after updating a segment. No remote data required.
"""
from pathlib import Path
import numpy as np

DATA = Path(__file__).resolve().parents[2]/'Content'/'DrivData'

def read(name):
    return np.loadtxt(DATA/(name+'.csv'), delimiter=',')

def part(p,start,end):
    return p[start//2:end//2+1] if end>=start else part(p,end,start)[::-1]

def lane(path,offset=1.52):
    axis=np.gradient(path[:,:2],axis=0)
    side=np.column_stack((-axis[:,1],axis[:,0]))/np.linalg.norm(axis,axis=1)[:,None]
    out=path.copy()
    out[:,:2]+=side*np.asarray(offset).reshape(-1,1)
    out[:,2]-=.028*(offset/3.35)**2
    return out

def join(*parts):
    for a,b in zip(parts,parts[1:]):
        assert np.linalg.norm(a[-1]-b[0])<.82,(a[-1],b[0])
    return np.concatenate([parts[0]]+[p[1:] for p in parts[1:]])

def smoothstep(x):
    v=np.clip(x,0.,1.)
    return v*v*(3.-2.*v)

def bake():
    valley,ring,gref,ekeberg,tower=map(read,['sorkedalen','ring3','grefsen','ekeberg','tryvann-tarn'])
    assert (len(valley),len(gref),len(ekeberg),len(tower))==(14214,3950,8361,424)
    assert np.allclose(ring[5500],gref[0]) and np.allclose(ekeberg[-1],gref[1650])
    # A through-ride uses the real western exit from the tower car park.
    east,west=np.split(tower+valley[-1],2)
    west=np.column_stack([np.interp(np.linspace(0,211,315),np.arange(212),a) for a in west.T])
    ascent=lane(part(valley,22836,28426))
    descent=lane(part(valley,28426,22836))
    climb=join(ascent,east,west[::-1],descent)
    assert len(climb)==6116
    # Reserve an 8 m radius forecourt beyond the restaurant. Widen from
    # riding lane to a 5.09 m radius before rounding the nose at walking speed.
    cross=join(part(ring,0,11000),gref)
    s=2*np.arange(len(cross))
    # Eastbound centre is the surveyed line. Westbound is 10.27 m across
    # the median. Swing onto the right shoulder of each separate carriageway.
    express=smoothstep((s-4960)/60)*smoothstep((13940-s)/70)
    split=smoothstep((s-5020)/120)*smoothstep((13870-s)/120)
    off=1.52+1.28*express
    radius=16/np.pi
    off+=(radius-1.52)*smoothstep((s-18876)/22)
    # Use a fixed approach tangent on the apron so neither wheel folds
    # back on itself in the final corner.
    v=cross[-1]-cross[-6]
    v[2]=0
    v/=np.linalg.norm(v)
    side=np.array([-v[1],v[0],0.])
    centre=cross[-1].copy()
    centre[2]-=.006
    forward=lane(cross,off)
    backward=lane(cross[::-1],(off+10.27*split)[::-1])[::-1]
    # The crown belongs to the individual carriageway, not the whole highway.
    backward[:,2]=forward[:,2]
    # Round the inner lane of the tight turn at station 2406. The corner
    # uses the same asphalt. Keep its height and timing for both westbound rides.
    for i in range(3):
        backward[1200:1207,:2]=(backward[1199:1206,:2]+2*backward[1200:1207,:2]+backward[1201:1208,:2])*.25
    for row,sign in [(forward,1),(backward,-1)]:
        for j in range(10):
            u=smoothstep((10-j)/8)
            q=centre+side*off[-1-j]*sign-v*2*j
            q[2]=cross[-1-j,2]-.006
            row[-1-j]+=u*(q-row[-1-j])
    a=np.linspace(0,np.pi,9)[:,None]
    bow=centre+radius*(np.cos(a)*side+np.sin(a)*v)
    # The return after either finish is a separate untimed ride to Ankerveien.
    # Both use the existing valley lane in reverse, including its turning bulbs.
    westward=lane(part(valley,22806,19202))
    westward[:10] += (backward[0]-westward[0])*np.linspace(1,0,10)[:,None]
    olaf=lane(part(valley,22836,17898))
    cool=olaf[1817:]
    kings=join(lane(part(valley,17898,22836)),climb,forward,bow[:5])
    back=join(bow[4:],backward[::-1],westward[:1151])
    special=join(lane(ekeberg),forward[7150:],bow,backward[::-1],climb,olaf[:1818])
    return {'oslo-3-kings':(kings,back),'oslo-spesial':(special,cool)}

if __name__=='__main__':
    for key,(line,back) in bake().items():
        for suffix,p in [('',line),('-retur',back)]:
            ds=np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1)
            print(key+suffix,2*(len(p)-1),'m, ascent',round(np.maximum(0,np.diff(p[:,2])).sum(),2),
                  'steps',ds.min(),ds.max(),'at',np.argmin(ds)*2, np.argmax(ds)*2,'dz',np.abs(np.diff(p[:,2])).max())
            assert np.isfinite(p).all() and np.max(np.abs(np.diff(p[:,2])))<.5
            assert np.min(ds)>.65 and np.max(ds)<3.5
            np.savetxt(DATA/(key+suffix+'.csv'),p,delimiter=',',fmt='%.4f')
        assert np.linalg.norm(line[-1]-back[0])<.65
