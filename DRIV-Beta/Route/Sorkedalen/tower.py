"""Build two guided lanes relative to the historic Tryvann route endpoint.
Centre of the existing tower (390,-35). Parking circuit and approach
adapted from the same Oslo OSM extract as the valley. Shape the turns
for a bike and keep the elevation constant across the parking area.
"""
from math import pi
from pathlib import Path
import numpy as np

def sample(points, count=None):
    p=np.asarray(points)
    d=np.r_[0.,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
    if count is None:count=round(d[-1]/2)
    return np.array([np.interp(np.linspace(0,d[-1],count+1),d,x) for x in p.T]).T

def round_off(p):
    p=np.array(p,dtype=float)
    for _ in range(5):
        t=np.stack([.75*p[:-1]+.25*p[1:],.25*p[:-1]+.75*p[1:]],axis=1)
        p=np.vstack((p[0],t.reshape(-1,2),p[-1]))
    return p

def smooth(t):
    t=np.clip(t,0,1)
    return t*t*(3.-2.*t)

def height(x):
    return 2.*smooth(x/93.)+10.3*smooth((x-235.)/137.)

def xyz(p):
    return np.column_stack([p,height(p[:,0])])

def arc(side):
    t=np.linspace(0,pi/2,120)
    return np.column_stack([390.+16.*np.sin(t),-35.+side*16.*np.cos(t)])

up=round_off([(0.066,1.519),(9.,1.12),(22.,-1.2),(39.,-6.6),(52.,-13.4),
    (65.,-23.),(80.,-29.),(110.,-32.),(255.,-32.),(301.,-31.),(342.,-21.),
    (368.,-19.),(390.,-19.)])
# Reverse storage makes the normal descent countdown drive the west lane.
back=round_off([(-.066,-1.519),(8.,-1.88),(21.,-4.3),(38.,-9.8),(50.,-16.),
    (60.,-24.),(66.,-36.),(68.,-53.),(72.,-72.),(80.,-105.),
    (87.,-134.),(97.,-144.),(115.,-144.),(202.,-139.),(244.,-144.),
    (262.,-146.),(275.,-134.),(276.,-114.),(267.,-94.),(254.,-73.),
    (253.,-56.),(260.,-43.),(276.,-36.),(307.,-35.),(343.,-48.),
    (364.,-51.),(390.,-51.)])
u=sample(np.vstack([up,arc(1)[1:]]))
v=sample(np.vstack([back,arc(-1)[1:]]),len(u)-1)
data=np.stack([xyz(u),xyz(v)])
for a in data:
    length=np.linalg.norm(np.diff(a[:,:2],axis=0),axis=1)
    assert min(length)>1.90 and max(length)<3.3
    print('samples',len(a),'length',sum(length),'rate',min(length),max(length))
assert np.linalg.norm(u[-1]-v[-1])<.0001
assert np.dot(u[-1]-u[-2],v[-1]-v[-2])<-3.8
assert min(np.linalg.norm(p-[390.,-35.],axis=1).min() for p in (u,v))>15.9
out=Path(__file__).resolve().parents[2]/'Content'/'DrivData'
np.savetxt(out/'tryvann-tarn.csv',data.reshape(-1,3),delimiter=',',fmt='%.5f')
for name in ['tryvann','sorkedalen']:
    a=np.loadtxt(out/(name+'.csv'),delimiter=',')
    print(name,2*(len(a)+len(u)-2),round(sum(np.maximum(0,np.diff(a[:,2])))+height(406)))
for i in range(0,len(v),10):
    print(i*2, v[i].round(1))
