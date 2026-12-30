"""Gåsbubakken: DRIV sampling at 2 m. Map geometry OSM contributors, ODbL.
Road elevations from Kartverket DTM (CC BY 4.0), EPSG:25833.
Input directory contains osm.jsonl and terrain.tiff. See README.md.
"""
from pathlib import Path
import numpy as np
from PIL import Image
import json, heapq, math, sys
from collections import defaultdict
from math import sin,cos,tan,radians,sqrt

HERE=Path(__file__).parent
N,E=111426.,54450.
centre=np.array([60.793,11.101])
F=np.array([cos(radians(25.8)),sin(radians(25.8))])
R=np.array([-F[1],F[0]])
def hall(x,y=0):
    return F*x+R*(y+40)
def dist(p):
    return np.r_[0,np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1).cumsum()]
def interp(a,s):
    m=dist(a)
    return np.stack([np.interp(s,m,j) for j in a.T],axis=-1)
def filt(z,sigma):
    r=int(sigma*3.5)
    w=np.exp(-.5*(np.arange(-r,r+1)/sigma)**2)
    return np.convolve(np.pad(z,(r,r),mode='edge'),w/w.sum(),mode='valid')
def smooth(p,sigma=3):
    a=np.asarray(p)
    q=interp(a,np.linspace(0,dist(a)[-1],int(dist(a)[-1]*2)+1))
    for j in range(2):
        x=q[:,j]
        # linear padding retains heading at connections
        q[:,j]=filt(np.r_[2*x[0]-x[50:0:-1],x,2*x[-1]-x[-2:-52:-1]],2*sigma)[50:-50]
    return q
def sample(q,count=None):
    m=dist(q)[-1]
    return interp(q,np.linspace(0,m,(round(m/2) if count is None else count)+1))
def utm(lon,lat):
    # Same conversion as Maridalen/roads.py, vectorized for terrain meshes.
    phi=np.radians(lat)
    e=.00669437999
    t=np.tan(phi)**2
    c=e/(1-e)*np.cos(phi)**2
    a=np.cos(phi)*np.radians(lon-15)
    n=6378137/np.sqrt(1-e*np.sin(phi)**2)
    m=6378137*((1-e/4-3*e**2/64-5*e**3/256)*phi-(3*e/8+3*e**2/32+45*e**3/1024)*np.sin(2*phi)+(15*e**2/256+45*e**3/1024)*np.sin(4*phi)-35*e**3/3072*np.sin(6*phi))
    return (.9996*n*(a+(1-t+c)*a**3/6+(5-18*t+t*t+72*c-58*e/(1-e))*a**5/120)+500000,.9996*(m+n*np.tan(phi)*(a*a/2+(5-t+9*c+4*c*c)*a**4/24+(61-58*t+t*t+600*c-330*e/(1-e))*a**6/720)))
class Course:
    def __init__(self,d):
        self.root=Path(d)
        self.grid=np.array(Image.open(self.root/'terrain.tiff'))
        self.ways={}; self.edges=defaultdict(list);self.pos={};self.used=set()
        for l in open(self.root/'osm.jsonl',encoding='utf8'):
            i,t,p,ids=json.loads(l)
            q=(np.array(p)[:,::-1]-centre)*[N,E]
            self.ways[i]=t,q,ids
            if not t.get('highway') in ('trunk','trunk_link','primary','secondary','tertiary','unclassified','residential','primary_link','secondary_link','tertiary_link','service','living_street'):continue
            if t.get('access')=='private' or t.get('bicycle')=='no':continue
            self.pos.update(zip(ids,q))
            for a,b,m in zip(ids,ids[1:],np.diff(dist(q))):
                if t.get('highway') in ('service','living_street','residential'):m*=1.7
                if t.get('oneway')!='-1':self.edges[a].append((b,m,i))
                if t.get('oneway') not in ('yes','1') and t.get('junction')!='roundabout':self.edges[b].append((a,m,i))
    def height(self,x,y):
        e,n=utm(centre[1]+y/E,centre[0]+x/N)
        u=np.clip((e-285000)/8-.5,0,1498.99);v=np.clip((6760000-n)/8-.5,0,1998.99)
        a=u.astype(int);b=v.astype(int);u=u-a;v=v-b
        z=self.grid
        return (1-v)*((1-u)*z[b,a]+u*z[b,a+1])+v*((1-u)*z[b+1,a]+u*z[b+1,a+1])
    def path(self,a,b,quiet=False):
        done={};queue=[(0,a,-1,'')]
        while queue:
            cost,k,j,i=heapq.heappop(queue)
            if k in done:continue
            done[k]=j,i
            if k==b:break
            for n,h,way in self.edges[k]:
                if n not in done:heapq.heappush(queue,(cost+h,n,k,way))
        pts=[];names=[]
        while b!=a:
            pts.append(self.pos[b]);b,i=done[b]; self.used.add(i)
            t=self.ways[i][0];name=t.get('name',i)
            if not names or names[-1]!=name:names.append(name)
        q=np.array([self.pos[a]]+pts[::-1])
        if not quiet:print(round(dist(q)[-1]),' -> '.join(names[::-1]))
        return q


    def ride(self):
        # Start from the blue apron. Cross the mapped fire-station access to
        # the motel forecourt and its marked parking aisle before heading east.
        w=lambda i:self.ways['W'+str(i)][1]
        city=np.vstack([self.path(1335582333,8618090596),self.path(8618090596,8618090574)])
        back=self.path(8618090542,8618090596)
        home=self.path(8618090596,4207891481)
        tail=np.vstack([self.path(4207891481,255114594),self.path(255114594,9131750874)])
        self.used.update('W'+str(i) for i in [117891796,117891798,118809444,27589458,118808228,208076829])
        # Right-handed loop through the two rows at the motel. The first and
        # last links across the paved public areas are game-only connectors.
        entry=np.vstack([hall(0),hall(100),hall(115),[96,87],[107,80],
                         w(117891796)[12::-1],w(117891798)[::-1],
                         [192,-58],[183,-79],[175,-94],[177,-102],[195,-132],
                         [201,-140],[207,-140],[211,-134],[206,-128],[192,-112],[183,-97],
                         [182,-88],[188,-77],[212,-47],[218,-39],city])
        end=np.vstack([back,home,tail,w(27589458)[:6],w(118808228),
                       [-133,-86],[-145,-63],[-150,-46],[-146,-29],hall(-133),hall(-100),hall(0)])
        # Two approaches share the south-west arc. At its midpoint there are
        # two possible exits: the southern feed home or the northbound climb.
        circle=w(208076829);mid=circle[27];v=circle[28]-circle[26];v=v/np.linalg.norm(v)
        # A short continuous lane through the decision with matching tangents.
        arc=lambda k: mid+14.55*(v*sin(k/14.55)+np.array([v[1],-v[0]])*(1-cos(k/14.55)))
        wayup=self.path(8618090560,312542130)
        down=self.path(312542130,8618090561)
        outward=sample(smooth(np.vstack([entry[:-4],[6342,3141],[6351,3149],[6359,3154],[6363,3158],arc(-6),arc(0)]),4.0))
        asc=sample(smooth(np.vstack([arc(0),arc(4),circle[29:-1],circle[:10],wayup]),3.4))
        desc=sample(smooth(np.vstack([down,circle[13:26],arc(-4),arc(0)]),3.4))
        homeward=sample(smooth(np.vstack([arc(0),arc(5),[6350,3175],[6344,3172],[6336,3162],end[4:]]),4.6))
        for k in range(4):
            outward[-1-k]=desc[-1-k]=arc(-2*k)
            asc[k]=homeward[k]=arc(2*k)
        for a in (outward[::-1],asc,desc[::-1],homeward):
            a[:24]=sample(smooth(np.vstack([a[:4],a[6:25],a[25:40]]),2.9),39)[:24]
        for k in range(2):
            outward[-1-k]=desc[-1-k]=arc(-2*k)
            asc[k]=homeward[k]=arc(2*k)
        # A broad left hairpin on the Gåsbu car park. Project the two
        # approaches onto the access road with a gradual lateral taper.
        d=(asc[-1]-asc[-12]);d/=np.linalg.norm(d)
        r=np.array([-d[1],d[0]])
        pivot=asc[-1]+d*2-r*7
        turn=np.array([pivot+7*(r*cos(a)+d*sin(a)) for a in np.linspace(0,np.pi,12)])
        asc=asc[:-9]
        desc=desc[9:]
        bend=sample(smooth(np.vstack([asc[-1],turn,desc[0]]),3.1))
        q=np.vstack([outward,asc[1:],bend[1:-1],desc,homeward[1:]])
        repeat=len(outward)-1
        decision=len(q)-len(homeward)
        summit=repeat+len(asc)-1+len(bend)//2
        foot=repeat+8
        gate=foot+2920
        # Re-space the four pieces with identical shared arcs at their join.
        for a,b in [(0,repeat-2),(repeat+2,summit),(summit,decision-2),(decision+2,len(q)-1)]:
            q[a:b+1]=sample(q[a:b+1],b-a)
        # One smooth path across short bridges rather than following the river bed.
        z=self.height(*q.T)
        s=np.arange(len(q))
        for i in sorted(self.used):
            t,p,ids=self.ways[i]
            if not ('bridge' in t or 'tunnel' in t):continue
            a,b=[int(np.argmin(np.sum((q-pt)**2,axis=1))) for pt in p[[0,-1]]]
            a,b=min(a,b)-6,max(a,b)+6
            if b-a>150:continue
            z[a:b+1]=np.linspace(z[a],z[b],b-a+1)
        z=filt(z,8.2)
        z[:252]=128.;z[-210:]=128.
        z=128+(z-128)*np.clip(np.minimum(s-252,len(q)-210-s)/38,0,1)
        # Mapped road shape, segment reference delta. Blend corrections
        # into the approaches and mirror them for the return.
        # Use the published height difference, not noisy cumulative ascent.
        for k in (repeat,decision):
            u=np.clip((np.abs(s-k)-24)/25,0,1)
            z=z*u+(1-u)*266.
        climb=np.clip(np.minimum(s-foot,decision-s-8)/2920,0,1)
        blend=np.clip(1+np.minimum(s-foot,decision-s-8)/780,0,1)
        z+=blend*((258-z[foot])*(1-climb)+(538-z[gate])*climb)
        # The railway underpass and the two Åkersvikvegen bridge approaches
        # occupy the same deck in both directions. DTM samples include the
        # ground below, so carry the deck between the abutments.
        dz=np.minimum(s,len(q)-1-s)
        z=128.+(z-128.)*np.clip((dz-507)/68,0,1)
        for k in (repeat,decision):
            z=258.+(z-258.)*np.clip((np.abs(s-k)-27)/12,0,1)
        z=533.8+(z-533.8)*np.clip((np.abs(s-summit)-19)/20,0,1)
        # Tie the two fork approaches to a shared cambered surface.
        z+=.091*np.exp(-((2*s-27472)/13.)**2)-.042*np.exp(-((2*s-3966)/16.)**2)
        road=np.column_stack([q,z])
        self.marks=dict(repeat=repeat*2,foot=foot*2,gate=gate*2,turn=summit*2,decision=decision*2,end=(len(q)-1)*2)
        self.road=road
        print(self.marks)
        print('ascent',np.maximum(0,np.diff(z)).sum(),'gate',z[foot],z[gate],centre+q[gate]/[N,E])
        step=np.linalg.norm(np.diff(q,axis=0),axis=1)
        bearing=np.unwrap(np.arctan2(*np.diff(q,axis=0).T[::-1]))
        print('step',min(step),max(step),'sharpest degrees',np.degrees(abs(np.diff(bearing))).max(),'grade range',np.diff(z).min()*50,np.diff(z).max()*50)
        for k in np.where((step<1.82)|(step>2.18)|(abs(np.diff(z))>.499)|(np.r_[np.abs(np.diff(bearing)),0]>.49))[0][:12]:
            print(k*2,q[k].round(2),step[k],np.diff(z)[k],np.degrees(np.diff(bearing)[k]))
        return road
if __name__=='__main__':
    c=Course(sys.argv[1]); road=c.ride()
    np.savetxt(c.root/'hamar-gasbu.csv',road,delimiter=',',fmt='%.4f')
    (c.root/'marks.json').write_text(json.dumps(c.marks))
