'use strict';
// Dedicated closed island course. Coordinates are in metres at two-metre intervals.
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const {csv,read,lane,at,curvature}=require('./build.cjs');
const {PI,sin,cos,abs,hypot,min,max,sqrt,round}=Math;
const clamp=(x,a=0,b=1)=>max(a,min(b,x));
const smooth=t=>clamp(t)**2*(3-2*clamp(t));
const dir=path.join(__dirname,'../../Content/DrivData/Solara');
const file=path.join(dir,'10.csv');
const header=path.join(__dirname,'../../Source/DrivOslo/FtpCourse.h');
const course=(rise,flat,coast)=>{
  const WarmEnd=5600, RiseEnd=WarmEnd+rise, HillStart=RiseEnd+flat, Summit=HillStart+6000;
  const Coast=Summit+6200, Finish=Coast+coast;
  return {WarmEnd,RiseEnd,HillStart,Summit,Coast,Finish};
};
function design({WarmEnd:A,RiseEnd:B,HillStart:C,Summit:D,Coast:E,Finish:L}) {
  const n=L/2, angle=new Float64Array(n),x=new Float64Array(n+1),y=x.slice(),z=x.slice();
  const h=8+(B-A)*.05, top=h+(D-C)*.06;
  z[0]=8;
  for(let i=0;i<n;i++) {
    const s=2*i+1,t=2*PI*s/L;
    const alpine=smooth((s-C)/670)*smooth((E-s)/960);
    const winding=smooth((s-C)/900)*smooth((D-s)/600);
    angle[i]=-t+.24*sin(3*t)+.17*sin(8*t)+.17*sin(17*t)+.19*sin(42*t)+.08*sin(71*t)
      +alpine*(.52*sin(s*.0085)+.18*cos(s*.015)) + winding*.58*sin(s*.011);
    const d=s+1;
    if(d<=D) z[i+1]=8+.05*clamp(d-A,0,B-A)+.06*clamp(d-C,0,D-C);
    else if(d<=E) z[i+1]=z[i]+(1+.14*sin(s*.003)+.065*sin(s*.008))*smooth((s-D)/95)*smooth((E-s)/160);
    else z[i+1]=8;
  }
  const fall=(top-8)/(z[E/2]-top);
  for(let i=D/2+1;i<=E/2;i++)z[i]=top-(z[i]-top)*fall;
  // Correct the two first harmonics of the tangent by Newton iteration. Each
  // link stays exactly 2 m while start and end share both position and bearing.
  let u=0,v=0;
  for(let pass=0;pass<8;pass++) {
    let a=0,b=0,c=0,d=0;
    for(let i=0;i<n;i++) {
      const t=2*PI*(i+.5)/n,theta=angle[i]+u*cos(t)+v*sin(t);
      const dx=2*cos(theta),dy=2*sin(theta);
      x[i+1]=x[i]+dx; y[i+1]=y[i]+dy;
      a-=dy*cos(t); b-=dy*sin(t); c+=dx*cos(t); d+=dx*sin(t);
    }
    if(hypot(x[n],y[n])<1e-8)break;
    u-=(d*x[n]-b*y[n])/(a*d-b*c);
    v-=(a*y[n]-c*x[n])/(a*d-b*c);
  }
  assert(hypot(x[n],y[n])<1e-7);
  const cx=(min(...x)+max(...x))/2,cy=(min(...y)+max(...y))/2;
  return {x:x.map(p=>p-cx),y:y.map(p=>p-cy),z};
}

function simulate(road,p,riseW=400,hillW=350,samples=0) {
  const {WarmEnd:A,RiseEnd:B,HillStart:C,Summit:D,Coast:E,Finish:L}=p;
  const track=lane(road),{u,v,z}=track,dt=1/60,m=99;
  const times=[],points=[];
  let s=0,secs=0,speed=0,km=0,peak=0;
  for(const end of [A,B,C,D,E,L]) {
    const start=secs;
    while(s<end) {
      const a=max(0,s-9),b=min(L,s+9);
      const g=s<A?0:s<B?.05:s<C?0:s<D?.06:s<E?(at(z,b)-at(z,a))/(b-a):0;
      const power=s<A?200:s<B?riseW:s<C?200:s<D?hillW:200;
      const scale=clamp(hypot(at(u,s+1)-at(u,s-1),at(v,s+1)-at(v,s-1),at(z,s+1)-at(z,s-1))*.5,.70,1.30);
      if(samples && s>=points.length*L/samples)
        points.push([at(road.x,s),at(road.y,s),at(z,s),100*g,secs,speed*3.6,km,s]);
      const prev=s;
      let step=dt;
      if(end===A||end===D) {
        const duration=end===A?600:1200;
        const t=min(secs-start+dt,duration);
        step=t-(secs-start);
        s=end===A?A*(t<10?t*t/20:t-5)/595:C+(D-C)*t/1200;
        if(t>duration-1e-7)s=end;
        speed=(s-prev)*scale/step;
      } else {
        const drag=m*9.80665*(g+.004)/sqrt(1+g*g)+.5*1.21*.34*speed*speed;
        let accel=(.972*power/max(1.25,speed)-drag)/(m+1.6);
        if(speed>4) {
          let limit=24;
          for(let ahead=0;ahead<=110;ahead+=2) {
            const k=curvature(track,s+ahead);
            if(k>=.007)limit=min(limit,sqrt(3.8/k+2*2.35*ahead*.85));
          }
          accel=min(accel,3*(limit-speed));
        }
        speed=clamp(speed+dt*clamp(accel,-5.2,3.5),0,24);
        step=min(step,(end-s)*scale/speed);
        s=step<dt?end:min(end,s+speed*step/scale);
      }
      secs+=step; km+=(s-prev)*scale; peak=max(peak,speed*3.6);
      assert(secs<5500);
    }
    times.push(secs-start);
  }
  if(samples)points.push([road.x.at(-1),road.y.at(-1),8,0,secs,speed*3.6,km,L]);
  return {times,points,seconds:secs,riddenM:km,maxKmh:peak};
}
function validate(road,p) {
  const {x,y,z}=road,n=x.length-1,lanePath=lane(road);
  assert.equal(n*2,p.Finish);
  assert.deepEqual([x[0],y[0],z[0]],[x[n],y[n],z[n]]);
  let radius=Infinity;
  const nearby=new Map();
  for(let i=1;i<=n;i++) {
    assert(abs(hypot(x[i]-x[i-1],y[i]-y[i-1])-2)<.0002);
    assert(abs(z[i]-z[i-1])<.2);
    radius=min(radius,1/curvature(lanePath,i*2));
    const a=Math.floor(x[i]/90),b=Math.floor(y[i]/90);
    for(let dx=-1;dx<=1;dx++)for(let dy=-1;dy<=1;dy++)
      for(const j of nearby.get([a+dx,b+dy].join())||[])
        if(min(i-j,n-i+j)>65)assert(hypot(x[i]-x[j],y[i]-y[j])>90,'Road overlaps');
    const key=[a,b].join();
    if(!nearby.has(key))nearby.set(key,[]);
    nearby.get(key).push(i);
  }
  console.log('Tightest radius:',radius.toFixed(2),'m');
  assert(radius>45);
}
function generate(test) {
  let dims=[1160,3840,7580];
  const even=x=>2*round(x/2);
  for(let i=0;i<10;i++) {
    const p=course(...dims),data=csv(design(p)),road=read(data);
    const {times:t,seconds,riddenM}=simulate(road,p);
    console.log(p,t.map(v=>v.toFixed(3)),seconds.toFixed(3),riddenM.toFixed(1));
    if(abs(t[1]-180)<.18 && abs(t[2]-420)<.18 && abs(t[4]+t[5]-1200)<.18 && abs(seconds-3600)<.35) {
      validate(road,p);
      const cpp='// Generated with Route/Solara/ftp.cjs\n#pragma once\nnamespace FtpHill\n{\n'+
        Object.entries(p).map(([k,v])=>'    inline constexpr double '+k+' = '+v+'.;\n').join('')+'}\n';
      const outputs=[[file,data],[header,cpp],[path.join(__dirname,'ftp.json'),JSON.stringify(p,null,2)+'\n']];
      for(const [f,s] of outputs) {
        if(test)assert.equal(fs.readFileSync(f,'utf8').replace(/\r/g,'')===s,true,'Stale '+f);
        else fs.writeFileSync(f,s);
      }
      if(test) {
        const slow=simulate(road,p,200,100).times;
        assert(slow[1]>t[1] && abs(slow[3]-1200)<1e-6);
        console.log('200 W rise:',slow[1].toFixed(2),'s');
      }
      return;
    }
    dims=[even(dims[0]+6.3*(180-t[1])),even(dims[1]+9.17*(420-t[2])),even(dims[2]+9.17*(1200-t[4]-t[5]))];
  }
  throw Error('Failed calibration');
}
module.exports={simulate};
if(require.main===module)generate(process.argv.includes('--test'));
