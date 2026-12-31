"""Compile directed road references into Brostein's 2 m station format. Input lon/lat z NN2000."""
from pathlib import Path
import json, math, re
import numpy as np
out=Path('data')
out.mkdir(parents=True,exist_ok=True)
def load(p):return json.loads(Path(p).read_bytes())
def dump(p,x):Path(p).write_bytes(json.dumps(x,ensure_ascii=False,separators=(',',':'),allow_nan=False).encode())
FR={'paris':(2.33,48.87,73340,111210),'roubaix':(3.17,50.5,70948,111242),'azur':(7.37,43.75,80546,111108),'ventoux':(5.28,44.16,80000,111126),'oisans':(6.05,45.08,78737,111135),'galibier':(6.45,45.16,78625,111135)}
def transform(area):
 if area in FR:return FR[area]
 if area=='oslo':return 10.75,59.91,55945.,111410.
 return 7.42,62.33,51810.,111460.
def project(a,area):
 x,y,k,t=transform(area)
 a=np.array(a,dtype=float);a[...,0]=(a[...,0]-x)*k;a[...,1]=(y-a[...,1])*t
 return a
def length(a):
 return np.r_[0.,np.cumsum(np.linalg.norm(np.diff(a[:,:2],axis=0),axis=1))]
def interp(p,d,q):return np.stack([np.interp(q,d,v) for v in p.T],axis=-1)
def filt(v,n):
 for _ in range(n):
  v[1:-1]=(v[:-2]+2*v[1:-1]+v[2:])/4
 return v
def assemble(graph,route,area):
 edges=graph['edges']; path=route['path']
 p=[]; marks=[]; spans=[];dist=0.;prev=None; link=None; raw=[]
 for ref in path:
  neg=ref.startswith('-'); k=ref.lstrip('-');e=edges[k];a,b=(e['b'],e['a']) if neg else (e['a'],e['b'])
  assert prev==None or prev==a,(k,prev,a)
  prev=b
  pts=project(e['points'],area)
  if neg:pts=pts[::-1].copy()
  if e.get('surface')=='ferry':
   link=dist
   continue
  if link!=None and p and dist==link:
   # Transport has no station, height, wheel, clock or power contribution.
   # Compile the following land section independently.
   raise ValueError("compile as linked legs")
  if p:
   delta=np.linalg.norm(pts[0,:2]-p[-1][-1,:2])
   assert delta<3.5,(ref,delta)
   pts[0]=p[-1][-1]
  d=length(pts);L=d[-1];assert L>.01,k
  lo,hi=0.,L
  if len(p)==0:lo=route.get('from_m',0)
  if len(p)==len(path)-1:hi=route.get('to_m',L)
  if lo or hi<L:
   assert 0<=lo<hi<=L
   pts=interp(pts,d,np.r_[lo,d[(d>lo)&(d<hi)],hi])
  p.append(pts)
  def station(v):return dist+(L-v if neg else v)-lo
  for u,kind,n,side in e.get('pois',[]):
   pos=station(u)
   if dist<=pos<=dist+hi-lo:marks.append(('P',pos,-side if neg else side,kind,n))
  for u in e.get('turns',[]):
   if dist<=station(u)<=dist+hi-lo:marks.append(('T',station(u),0,'turn',''))
  surf=e.get('surface','asphalt')
  spans.append(('S',dist,dist+hi-lo,e.get('width',6.4),surf,e.get('difficulty',3 if surf=='cobble' else 0),e.get('zone',area),e.get('name') or k,k))
  dist+=hi-lo
  raw.append((k,round(dist,2)))
 full=np.vstack(p);s=length(full)
 ok=np.r_[True,np.diff(s)>.02];full,s=full[ok],s[ok]
 sm=interp(full,s,np.linspace(0,s[-1],round(s[-1])))
 sm[:,:2]=filt(sm[:,:2],6)
 if area=='west' or area in FR:
  # Round abrupt corners at the joined roads, including Sogge and the quay.
  # Do not flatten a sustained bend or change the measured vertical profile.
  v=np.diff(sm[:,:2],axis=0)
  yaw=np.abs(np.angle(np.exp(1j*np.diff(np.arctan2(v[:,1],v[:,0])))))
  sharp=np.flatnonzero(yaw>np.radians(13.))+1
  for part in np.split(sharp,np.flatnonzero(np.diff(sharp)>3)+1):
   if not len(part):continue
   i=round((int(part[0])+int(part[-1]))/2)
   a=max(0,i-13); b=min(len(sm),i+14)
   sm[a:b,:2]=filt(sm[a:b,:2],40)
 sm[:,2]=filt(sm[:,2],8)
 after=length(sm)
 n=round(after[-1]/2)
 q=np.linspace(0,after[-1],n+1)
 xyz=interp(sm,after,q)
 # Arc length coordinates must be remapped after rounding junctions.
 def at(v):return round(float(np.interp(v,np.linspace(0,dist,len(after)),after)*2*n/after[-1]),2)
 spans=[(t,at(a),at(b),w,sf,k,z,name,key) for t,a,b,w,sf,k,z,name,key in spans if at(b)>at(a)]
 marks=[(t,at(a),side,kind,name) for t,a,side,kind,name in marks]
 for seg in route.get('segments',[]):
  start,end=at(seg['start']),at(seg['end'])
  if end>start:marks.append(('G',start,end,seg['id'],seg['name']))
 marks.sort(key=lambda m:m[1])
 return xyz,spans,marks
def physics(p,spans):
 n=len(p)
 width=np.full(n,6.6);crr=np.full(n,.004)
 for _,a,b,w,s,k,*_ in spans:
  sl=slice(math.ceil(a/2),math.ceil(b/2));width[sl]=w
  crr[sl]=.013 if s=='gravel' else .004+(.00115*k if s=='cobble' else 0.)
 width[-1]=width[-2]
 width=filt(width,5)
 axis=np.gradient(p[:,:2],axis=0);mag=lambda v:np.linalg.norm(v,axis=1)
 r=axis[:,::-1]*[-1,1]/np.maximum(.0001,mag(axis)[:,None])
 lane=p.copy();lane[:,:2]+=r*np.minimum(1.52,.21*width)[:,None]
 def sample(x):
  i=np.arange(n)+x*.5;j=np.clip(i.astype(int),0,n-2);return lane[j]+(lane[j+1]-lane[j])*(i-j)[:,None]
 a=(lane-sample(-5))[:,:2];b=(sample(5)-lane)[:,:2]
 cur=2*np.abs(a[:,0]*b[:,1]-a[:,1]*b[:,0])/np.maximum(1.,mag(a)*mag(b)*mag(a+b))
 v2=np.where(cur<.007,576.,3.8/np.maximum(1e-7,cur));v2[-1]=576.
 cap=np.sqrt(np.minimum.reduce([np.minimum(576,np.r_[v2[i:],np.full(i,576.)]+2*2.35*.85*i*2) for i in range(min(56,n))]))
 ds=2*np.arange(n)
 slope=(np.interp(ds+9,ds,p[:,2])-np.interp(ds-9,ds,p[:,2]))/(np.minimum(ds+9,ds[-1])-np.maximum(ds-9,0))
 scale=np.clip(mag(sample(1)-sample(-1))*.5,.70,1.30)
 F=(90+8)*9.80665*(slope+crr)/np.sqrt(1+slope*slope)
 forces,cap,scale=map(list,(F.tolist(),cap.tolist(),scale.tolist()))
 def run(W):
  dt=.1;v=0.;d=0.;sec=0.
  while d<n-1 and sec<80000:
   i=int(d); f=forces[i]+.605*.34*v*v
   u=v
   if v<1.25:
    free=v-dt*f/99.6
    u=.5*(free+math.sqrt(free*free+4*dt*.972*W/99.6))
   accel=(.972*W/u-f)/99.6
   if v>4:accel=min(accel,3*(cap[i]-v))
   v=max(0.,min(24.,v+dt*min(3.5,max(-5.2,accel))))
   d+=dt*v*.5/scale[i];sec+=dt
  assert d>=n-1
  return round(sec)
 return [run(w) for w in [220,280,300]]
def book(graph,route,area):
 key=route['id']; assert re.fullmatch(r'[a-z0-9-]{1,64}',key)
 p,spans,marks=assemble(graph,route,area)
 p=np.round(p,3)
 step=np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1)
 dz=np.diff(p[:,2]); end=2*(len(p)-1)
 print(key,end,round(np.maximum(0,dz).sum()),'step',round(step.min(),2),round(step.max(),2),'max dz',max(abs(dz)),flush=True)
 if step.min()<.4 or max(abs(dz))>.59:
  print('CHECK',key,'at', np.where((step<.4)|(abs(dz)>.59))[0][:32]*2)
 np.savetxt(out/(key+'.csv'),p,fmt='%.3f',delimiter=',')
 sec=physics(p,spans)
 climbs=[(a,b) for t,a,b,kind,n in marks if t=='G' and (kind.startswith('climb-') or np.interp(b/2,np.arange(len(p)),p[:,2])-np.interp(a/2,np.arange(len(p)),p[:,2])>45)]
 peaks=sorted(set(b for t,a,b,kind,n in marks if t=='G' and kind.startswith('climb-'))) if area in ('oisans','azur','ventoux','roubaix','paris','galibier') else [b for a,b in climbs];warm=round(climbs[0][0]) if climbs and area!='oslo' else 0
 title=route['name']; sub=area if area in FR else 'oslo' if area=='oslo' else 'geir' if key.startswith('geir') else 'troll'
 dist=lambda s:round(sum(b-a for t,a,b,w,sf,*_ in spans if sf==s))
 aliases=(' '.join(dict.fromkeys([s[7] for s in spans]+[m[4] for m in marks]))+' '+str(route.get('aliases','')))
 if area not in FR:aliases+=' '+{'oslo':'Oslo sentrum Myntgata Damstredet Akershus','geir':'Geiranger','troll':'Stigfossen Trollstigen Åndalsnes'}[sub]
 info=dict(id=key,area=sub,name=title,parent=route.get('base') or '',description=route.get('description',title),aliases=aliases,peaks=peaks,cobbles=dist('cobble'),gravel=dist('gravel'),warmup=warm,longest=round(max([b-a for a,b in climbs] or [0])),rows=len(p),seconds220=sec[0],seconds280=sec[1],seconds300=sec[2])
 if area in FR:
  info.update(concrete=dist('concrete'),country='FR',kind={'paris':'crit','roubaix':'classic','azur':'loop' if key=='fr-corniches' else 'climb' if key.startswith('fr-madone') else 'tt','oisans':'loop' if key=='fr-balcons' else 'climb'}.get(area,'climb'),surface='cobble' if info['cobbles'] else 'asphalt')
  info['warmup']=round(route.get('warmup',warm if area not in ('paris','roubaix','azur') else 0))
  info['aliases']=' '.join(dict.fromkeys(aliases.split()))
 lines=[('N47',key,area,len(p),title)]+spans+marks
 (out/(key+'.bin')).write_bytes(('\n'.join('\t'.join(str(x).replace('\t',' ').replace('\n',' ') for x in r) for r in lines)+'\n').encode())
 dump(out/(key+'.meta'),dict(**info,km=end/1000,ascent=round(np.maximum(0,dz).sum()),line=[[round(x),round(-y),round(z,1)] for x,y,z in p[np.linspace(0,len(p)-1,200).round().astype(int)]]))
 return info
