"""Build DRIV's two-metre Enebakk Rundt race track in the Oslo map frame."""
from pathlib import Path
import sys, json, math, csv, xml.etree.ElementTree as ET
import cv2
import numpy as np
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT.parent/'Maridalen'))
import scene
OUTPUT=ROOT.parent.parent/'Content/DrivData'
CACHE=ROOT/'cache'

def cumulative(p):
    return np.r_[0.,np.hypot(*np.diff(p[:,:2],axis=0).T).cumsum()]

def sample(p,s):
    d=cumulative(p)
    return np.stack([np.interp(s,d,v) for v in p.T],axis=1)

def blur(x,sigma):
    r=math.ceil(4*sigma)
    w=np.exp(-.5*(np.arange(-r,r+1)/sigma)**2)
    return np.convolve(np.pad(x,r,mode='reflect',reflect_type='odd'),w/w.sum(),'valid')

def smooth_path(raw):
    # Build at 1 m before applying the minimum bend radius, then resample
    # on true horizontal distance so the bike's wheel travel is continuous.
    d=cumulative(raw)
    uniform=sample(raw,np.linspace(0,d[-1],round(d[-1])+1))
    p=np.column_stack([blur(v,4.85) for v in uniform[:,:2].T])
    for _ in range(3):
        u=np.gradient(p,axis=0)
        yaw=np.unwrap(np.arctan2(u[:,1],u[:,0]))
        tight=np.abs(np.gradient(yaw))>.088
        if not tight.any():break
        w=np.clip(blur(np.convolve(tight.astype(float),np.ones(21),'same').clip(0,1),5.),0.,1.)
        p+=w[:,None]*(np.column_stack([blur(v,5.4) for v in p.T])-p)
    line=np.c_[p,uniform[:,2]]
    length=cumulative(line)[-1]
    return sample(line,np.linspace(0,length,round(length/2)+1))

def gpx(path):
    root=ET.parse(path)
    trk=root.findall('.//{*}trkpt') or root.findall('.//{*}rtept')
    out=[]
    for pt in trk:
        lon,lat=float(pt.get('lon')),float(pt.get('lat'))
        alt=float(pt.findtext('{*}ele',default='nan'))
        out.append((*scene.loc((lon,lat)),alt))
    return np.array(out)

def report(p):
    d=np.diff(p,axis=0)
    horizontal=np.hypot(d[:,0],d[:,1])
    curve=np.abs(np.diff(np.unwrap(np.arctan2(d[:,1],d[:,0]))))
    rise=d[:,2].clip(min=0).sum()
    print('m',(len(p)-1)*2,'rising',round(rise,1),'range',p[:,2].min(),p[:,2].max(),'grade',abs(d[:,2]).max()*50,
          'radius',2/curve.max(),'step',horizontal.min(),horizontal.max(),'start',p[0],'end',p[-1])
    return round(rise,1)

def save(raw):
    print('source',len(raw),'points',cumulative(raw)[-1],'largest gap',np.diff(cumulative(raw)).max())
    p=smooth_path(raw)
    p[:,2]=blur(p[:,2],9.0)
    report(p)
    assert np.isfinite(p).all() and 37000<len(p)<44500
    np.savetxt(OUTPUT/'enebakk.csv',p,fmt='%.4f',delimiter=',')
    return p

if __name__=='__main__':
    p=save(gpx(sys.argv[1]))
    for i in range(0,len(p),500):print(i*2,*p[i].round(2))
