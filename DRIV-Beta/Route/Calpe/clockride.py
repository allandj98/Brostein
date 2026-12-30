from terrain import read_roads
import numpy as np,math
# DRIV physics at 220 W, 90 + 8 kg, no draft or wind. 2m steps, 5m curvature, 110m brake preview.
def duration(p,W=220,kg=90):
 h=p[:-1,2]
 p=p[:-1,:2]
 axis=np.roll(p,-1,0)-np.roll(p,1,0)
 r=axis[:,::-1]*[-1.,1.]/np.linalg.norm(axis,axis=1)[:,None]
 q=p+1.52*r
 def at(t):
  x=int(t//2)
  return np.roll(q,-x,0)*(1-t/2+x)+np.roll(q,-x-1,0)*(t/2-x)
 a=q-at(-5);b=at(5)-q
 mag=lambda x:np.linalg.norm(x,axis=1)
 k=2*abs(a[:,0]*b[:,1]-a[:,1]*b[:,0])/np.maximum(1,mag(a)*mag(b)*mag(a+b))
 lim=np.minimum(576,3.8/np.maximum(k,.00001))
 lim=np.minimum.reduce([np.roll(lim,-i)+2*2.35*.85*i*2 for i in range(56)])**.5
 slope=((np.roll(h,-4)+np.roll(h,-5))-(np.roll(h,4)+np.roll(h,5)))/36
 F=(kg+8)*9.80665*(slope+.004)/np.sqrt(1+slope*slope)
 scale=np.clip(.5*mag(at(1)-at(-1)),.7,1.3)
 dt=.12;v=0.;d=0.;sec=0.
 while d<len(lim):
  i=int(d); accel=(.972*W/max(.8,v)-F[i]-.605*.34*v**2)/(kg+9.6)
  if v>4:accel=min(accel,3*(lim[i]-v))
  v=max(0,min(24.,v+dt*min(3.5,max(-5.2,accel))))
  d+=dt*v*.5/scale[i];sec+=dt
 return round(sec)
if __name__=="__main__":
 for name,p in read_roads().items():print(name,duration(p)/60)
