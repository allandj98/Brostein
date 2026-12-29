// Optional chart rendering for "node Web/build-routes.mjs --alpine-cards".
// Maps use the same 2 m riding line and east/north terrain as the 3D game.
// No imagery, elevation services or fonts are loaded by the player.
import {createRequire} from 'node:module';
import {compileFunction} from 'node:vm';
import {readFileSync, writeFileSync} from 'node:fs';
import {join} from 'node:path';
import assert from 'node:assert/strict';
const {createCanvas}=createRequire(import.meta.url)('@napi-rs/canvas');

const W=1280,H=640,ink='#f3fbff',aqua='#7ce9ff',lime='#d3fb8a',fog='#abccde',night='#071a2f';
const {abs,max,min,round,floor,ceil,hypot,sin,cos,PI}=Math;
const clamp=(n,a,b)=>max(a,min(b,n));
const num=(value,places=0)=>value.toLocaleString('nb-NO',{minimumFractionDigits:places,maximumFractionDigits:places});
const km=(s,k=1)=>num(s/1000,k)+' km';
const altitude=z=>num(round(z))+' m';
function font(g,size,bold=600){g.font=bold+' '+size+'px "Segoe UI","Arial",sans-serif'}
function text(g,word,x,y,size,color=ink,bold=600,align='left'){
 font(g,size,bold);g.fillStyle=color;g.textAlign=align;g.fillText(word,x,y);
}
function line(g,points,color,width=1){
 g.beginPath();
 for(const [x,y] of points)g.lineTo(x,y);
 g.strokeStyle=color;g.lineWidth=width;g.stroke();
}
function dot(g,x,y,r,color){
 g.fillStyle=color;g.beginPath();g.arc(x,y,r,0,2*PI);g.fill();
}
function mark(g,x,y,r,color){
 dot(g,x,y,r+3,night);dot(g,x,y,r,color);dot(g,x,y,r*.48,night);
}
function gradient(g,x1,y1,x2,y2,stops){
 const p=g.createLinearGradient(x1,y1,x2,y2);
 for(const [v,col] of stops)p.addColorStop(v,col);
 return p;
}
function banner(g,r){
 g.save();g.translate(50,36);g.transform(1,0,-.21,1,0,0);
 g.fillStyle=aqua;
 for(let j=0;j<3;j++)g.fillRect(j*9,0,6,24);
 text(g,'DRIV',34,24,35,ink,900);g.restore();
 line(g,[[191,36],[191,61]],'#7dacc1aa',1.6);
 text(g,'MØRE OG ROMSDAL',211,57,19,fog,700);
 text(g,r.n,43,137,68,ink,700);
}
function symbol(g,type,x,y,color){
 g.save();g.translate(x,y);g.lineCap='round';g.lineJoin='round';
 if(type==='ascent'){
  line(g,[[0,20],[12,0],[24,20],[0,20]],color,2.7);
  line(g,[[7,10],[11,12],[15,9],[18,11]],color,2);
 }else if(type==='route'){
  line(g,[[0,0],[0,7],[21,7],[21,17]],color,2.7);
  dot(g,0,0,3.5,color);dot(g,21,19,3.5,color);
 }else{
  line(g,[[1,20],[23,2],[23,20],[1,20]],color,2.8);
 }
 g.restore();
}
function stat(g,type,x,y,word,color,size=30){
 symbol(g,type,x,y-21,color);
 text(g,word,x+37,y,size,ink,700);
}

// Compile the terrain factory only. It does not reference menus or WebGL.
const courseSource=readFileSync(new URL('../3d/course.js',import.meta.url),'utf8');
const landscapeStart=courseSource.indexOf('function drivFjordLandscape(');
assert.ok(landscapeStart>=0,'Missing fjord terrain function');
const createRelief=compileFunction(
 'const {abs,round,min,max,floor,ceil,sin,cos,PI}=Math;\n'+courseSource.slice(landscapeStart)+
 '\nreturn drivFjordLandscape(route,xs,ys,zs);',['route','xs','ys','zs','clamp']);
function terrain(r){
 const pts=r.alpine.xy;
 const model=createRelief(r,pts.map(p=>p[1]),r.z,pts.map(p=>-p[0]),clamp);
 const d=r.dem;
 model.survey=(e,n)=>{
  if(!d?.z)return 0;
  const x=e-d.e,y=n-d.n;
  const w=clamp(min(x,y,d.step*(d.nx-1)-x,d.step*(d.ny-1)-y)/max(500,d.step*5),0,1);
  return w*w*(3-2*w);
 };
 return model;
}

// Choose an oblique bearing that keeps the mountain and its approaches legible.
// Each map and its round detail inset have a uniform distance scale.
function projection(points,left,top,w,h,preferred=null){
 let best;
 for(let j=0;j<144;j++){
  const a=j*PI/72,c=cos(a),s=sin(a);
  const px=(n,e)=>e*c+n*s,py=(n,e)=>e*s-n*c;
  let x0=Infinity,x1=-Infinity,y0=Infinity,y1=-Infinity;
  for(const [n,e] of points){
   const x=px(n,e),y=py(n,e);
   x0=min(x0,x);x1=max(x1,x);y0=min(y0,y);y1=max(y1,y);
  }
  const m=min(w/max(1,x1-x0),h/max(1,y1-y0));
  const dx=(px(...points.at(-1))-px(...points[0]))*m/w;
  const dy=(py(...points.at(-1))-py(...points[0]))*m/h;
  const score=m*(preferred===null?1+.25*dx-.15*dy:1+.4*cos(a-preferred));
  if(!best||score>best.score){
   const x=left+w*.5-(x1+x0)*m*.5,y=top+h*.5-(y1+y0)*m*.5;
   best={x,y,c,s,m,a,score,at:([n,e])=>[x+px(n,e)*m,y+py(n,e)*m]};
  }
 }
 return best;
}

// The procedural scenery beyond the survey contains narrow repeating rock
// bands. At map scale simplify those into continuous valleys and ridgelines.
function soften(z,w,h,r){
 const temp=new Float32Array(z.length);
 const pass=(src,dest,i,d,span)=>{
  let sum=0;
  for(let a=-r;a<=r;a++)sum+=src[i+max(0,a)*d];
  for(let j=0;j<span;j++){
   dest[i+j*d]=sum/(2*r+1);
   sum+=src[i+min(span-1,j+r+1)*d]-src[i+max(0,j-r)*d];
  }
 };
 for(let j=0;j<h;j++)pass(z,temp,j*w,1,w);
 for(let i=0;i<w;i++)pass(temp,z,i,w,h);
}
function hash(x,y){
 let a=Math.imul(x,2246822519)^Math.imul(y,3266489917);
 a=Math.imul(a^(a>>>16),2246822519);
 return ((a^(a>>>13))>>>0)/2147483648-1;
}
function noise(x,y){
 const i=floor(x),j=floor(y);
 const u=x-i,v=y-j,a=u*u*(3-2*u),b=v*v*(3-2*v);
 return ((1-a)*hash(i,j)+a*hash(i+1,j))*(1-b)+((1-a)*hash(i,j+1)+a*hash(i+1,j+1))*b;
}
function ridges(x,y,pitch){
 let u=x+260*noise(x/900,y/900)+56*noise(x/201,y/305);
 let v=y+290*noise(x/850+137,y/780)+64*noise(x/242,y/205);
 let amplitude=270,sum=0;
 for(let p=1220;p>pitch*2.4;p*=.49){
  const h=1-abs(noise(u/p,v/p));
  sum+=amplitude*(h*h-.4);
  const next=.8*u-.6*v;v=.6*u+.8*v;u=next;
  amplitude*=.53;
 }
 return sum;
}
function relief(g,model,view,x0,y0,w,h){
 // Central differences in screen space give a common NW light for all angles.
 const pitch=1/view.m,stride=w+4,raw=new Float32Array(stride*(h+4)),sea=new Float32Array(raw.length);
 const reliefNoise=new Float32Array(raw.length),survey=new Float32Array(raw.length);
 for(let j=0;j<h+4;j++){
  const v=(y0+j-2-view.y)*pitch;
  for(let i=0;i<stride;i++){
   const u=(x0+i-2-view.x)*pitch;
   const e=view.c*u+view.s*v,n=view.s*u-view.c*v,k=j*stride+i;
   const y=model.height(e,-n,null,0);
   raw[k]=y;
   sea[k]=Number.isFinite(model.water(e,-n,y))?1:0;
   survey[k]=model.survey(e,n);
   if(survey[k]<1)reliefNoise[k]=ridges(e,n,pitch);
  }
 }
 // Lightly feather the raster shoreline to hide stair steps at 60 m resolution.
 soften(sea,stride,h+4,clamp(round(22/pitch),1,6));
 const simplified=raw.slice();
 const radius=clamp(round(226/pitch),3,84);
 soften(simplified,stride,h+4,radius);soften(simplified,stride,h+4,radius);
 soften(raw,stride,h+4,1);
 for(let k=0;k<raw.length;k++){
  if(survey[k]===1)continue;
  const b=simplified[k];
  raw[k]=raw[k]*survey[k]+(b+clamp(b/580,0,1)*reliefNoise[k])*(1-survey[k]);
 }
 const img=g.createImageData(w,h),d=img.data;
 let seed=48301;
 for(let j=0;j<h;j++)for(let i=0;i<w;i++){
  const k=(j+2)*stride+i+2,p=4*(j*w+i);
  const nx=(raw[k+2]-raw[k-2])/(4*pitch),ny=(raw[k+2*stride]-raw[k-2*stride])/(4*pitch);
  const h=raw[k],grain=((seed=Math.imul(seed,1664525)+1013904223|0)>>>24)/255-.5;
  if(sea[k]>.4){
   const coast=clamp(1.8*(.76-sea[k]),0,1);
   const f=.31+coast+grain*.04+.035*sin(i*.01+j*.015);
   d[p]=6+60*f;d[p+1]=69+104*f;d[p+2]=109+94*f;
  }else{
   const light=clamp((.55*nx+.70*ny+.49)/Math.sqrt(1+nx*nx+ny*ny),-.6,1);
   const alt=clamp((h-40)/1400,0,1),snow=clamp((h-1030)*.0024,0,1);
   const curv=(raw[k-2]+raw[k+2]+raw[k-2*stride]+raw[k+2*stride]-4*h)/pitch;
   const t=clamp(.26+light*.61-curv*.045+grain*.063,0,1);
   const interval=pitch<6?40:100,band=abs(h-round(h/interval)*interval);
   const contour=h<10?0:clamp(1.1-band/max(.7,hypot(nx,ny)*pitch*.83),0,1);
   const f=t*(.52+.68*alt+.29*snow)+.115*contour;
   d[p]=9+f*74;d[p+1]=28+f*93;d[p+2]=48+f*105;
  }
  d[p+3]=255;
 }
 g.putImageData(img,x0,y0);
}
function routeLine(g,points,split,scale=1){
 g.lineCap='round';g.lineJoin='round';
 g.save();g.shadowBlur=10;g.shadowColor='#001529ee';
 line(g,points,'#00172cdf',12*scale);g.restore();
 if(split>0)line(g,points.slice(0,split+1),aqua,6.5*scale);
 line(g,points.slice(split),lime,6.5*scale);
}
function compass(g,v){
 g.save();g.translate(1220,61);
 dot(g,0,0,31,'#061a2b9c');
 g.strokeStyle='#e3f6ff70';g.lineWidth=1.2;g.stroke();
 g.rotate(v.a);
 g.fillStyle=ink;g.beginPath();g.moveTo(0,-23);g.lineTo(10,13);g.lineTo(0,6);g.lineTo(-10,13);g.closePath();g.fill();
 g.restore();
 text(g,'N',1220+v.s*42,61-v.c*42+6,17,ink,700,'center');
 const m=[2000,1000,500,250,100,50].find(m=>v.m*m<=140)||50;
 const x=1225-v.m*m;
 text(g,m>=1000?km(m,0):m+' m',1225,577,19,ink,600,'right');
 line(g,[[x,585],[x,592],[1225,592],[1225,585]],ink,2);
}

function mapLabels(g,r,points,troll){
 const a=r.alpine,sites=a.sites||{},q=m=>points[clamp(round(m/2),0,points.length-1)];
 const labels=[];
 // Place these in order of importance. Avoid covering another switchback.
 function label(m,name,color,endpoint=false){
  if(!Number.isFinite(m)||m<0||m>r.m)return;
  const [x,y]=q(m),size=endpoint?24:21;
  font(g,size,700);
  const w=ceil(g.measureText(name).width)+16,h=34;
  let candidate;
  for(const dx of [0,-1,1])for(const dy of [-1,1])for(const offset of [52,87,121]){
   const mx=clamp(x+dx*(w*.5+26),378+w*.5,1249-w*.5),my=y+dy*offset;
   const x0=mx-w*.5,y0=my-h*.5,x1=mx+w*.5,y1=my+h*.5;
   if(x0<377||x1>1250||y0<23||y1>609||x1>1147&&y0<143||x1>1069&&y1>548)continue;
   if(labels.some(b=>b.x1+8>x0&&b.x0-8<x1&&b.y1+7>y0&&b.y0-7<y1))continue;
   let penalty=offset*.5+abs(dx)*7,crossings=0;
   // A hairpin just behind a pin can cross the leader. Prefer a clear pointer.
   const ex=mx-x,ey=my-y-15*dy,len=ex*ex+ey*ey;
   for(let j=0;j<points.length;j+=9){
    const [u,v]=points[j];
    if(u>=x0-7&&u<=x1+7&&v>=y0-7&&v<=y1+7)penalty+=23;
    const t=((u-x)*ex+(v-y)*ey)/len;
    if(t>0&&t<=1&&t*t*len>144&&(x+ex*t-u)**2+(y+ey*t-v)**2<25)crossings++;
   }
   penalty+=min(57,crossings*9);
   if(!candidate||penalty<candidate.penalty)candidate={x0,y0,x1,y1,mx,my,penalty};
  }
  if(candidate&&(candidate.penalty<=128||endpoint)){
   const {mx,my}=candidate;
   labels.push(candidate);
   const connector=[[x,y],[mx,my-Math.sign(my-y)*15]];
   line(g,connector,'#021524aa',4);line(g,connector,color,1.6);
   g.save();g.shadowColor='#061829';g.shadowBlur=6;g.lineWidth=6;g.strokeStyle='#071a2ec5';g.textAlign='center';
   g.strokeText(name,mx,my+7);text(g,name,mx,my+7,size,ink,700,'center');g.restore();
  }
  mark(g,x,y,endpoint?10:6.8,color);
 }
 label(r.m,altitude(a.summit),lime,true);
 if(troll){
  mark(g,...q(0),10,aqua);
  label(sites.sogge,'Sogge bru',aqua);
  label(a.warmup,'Isterdalen',aqua);
  label(sites.stigfossen,'Stigfossen',lime);
 }else{
  label(0,'Geiranger',aqua,true);
  for(const [i,m] of (a.turns||[]).entries())label(m,i?'Grande':'Homlong',aqua);
  label(sites.djupvasshytta,'Djupvasshytta',lime);
  label(sites.flydalsjuvet,'Flydalsjuvet',lime);
 }
}
function detail(g,r,model,troll,view){
 const a=r.alpine,sites=a.sites||{};
 const bends=a.bends.filter(m=>m>=a.warmup&&m<=r.m);
 const middle=troll?(sites.stigfossen??(r.m+a.warmup)/2):((sites.toll??r.m-4700)+r.m)*.5;
 const focus=troll?bends:bends.filter(m=>abs(m-middle)<2500);
 const lo=max(a.warmup,(focus[0]??middle-1430)-170),hi=min(r.m,(focus.at(-1)??middle+1430)+170);
 const pts=a.xy.slice(floor(lo*.5),ceil(hi*.5)+1);
 const w=304,h=297,x=48,y=245;
 const canvas=createCanvas(w,h),c=canvas.getContext('2d');
 const v=projection(pts,30,29,w-60,h-58,view.a);
 relief(c,model,v,0,0,w,h);
 const path=pts.map(v.at);
 routeLine(c,path,0,.8);
 for(const m of focus)mark(c,...v.at(a.xy[round(m/2)]),4.7,ink);
 g.save();g.beginPath();g.roundRect(x,y,w,h,19);
 g.strokeStyle='#91c3d9a0';g.lineWidth=2;g.stroke();g.clip();g.drawImage(canvas,x,y);g.restore();
 text(g,troll?'Stigfossen':'Nibbevegen',x,y+h+43,25,ink,700);
 text(g,km(hi-lo),x+w,y+h+43,21,fog,600,'right');
}
function routeMap(r){
 const a=r.alpine,troll=r.id==='trollstigen';
 const image=createCanvas(W,H),g=image.getContext('2d'),model=terrain(r);
 const view=projection(a.xy,422,116,738,402);
 relief(g,model,view,0,0,W,H);
 g.fillStyle=gradient(g,0,0,W,0,[[0,'#06182cfb'],[.245,'#06182cd8'],[.415,'#06182c3c'],[1,'#06182c08']]);
 g.fillRect(0,0,W,H);
 g.fillStyle=gradient(g,0,350,0,H,[[0,'#08192f00'],[1,'#0515288c']]);g.fillRect(0,0,W,H);
 banner(g,r);
 stat(g,'route',53,192,km(r.m),aqua);
 stat(g,'ascent',229,192,'+'+altitude(r.h),lime,28);
 const points=a.xy.map(view.at);
 routeLine(g,points,round(a.warmup/2));
 mapLabels(g,r,points,troll);
 compass(g,view);
 detail(g,r,model,troll,view);
 return image;
}

function chartPins(g,pins,X,Y,z){
 const used=[];
 for(const [at,label,color] of pins){
  if(!Number.isFinite(at))continue;
  const x=X(at),y=Y(z(at));
  font(g,22,700);
  const w=ceil(g.measureText(label).width)+13;
  let box;
  place:for(const offset of [97,151,209])for(const shift of [0,-60,60,-125,125]){
   const mx=clamp(x+shift,110+w/2,1234-w/2),my=max(176,y-offset);
   const x0=mx-w/2,x1=mx+w/2;
   if(used.some(b=>b.x1+12>=x0&&b.x0-12<=x1&&abs(b.my-my)<63))continue;
   if(my+42>y&&abs(mx-x)<w*.5)continue;
   box={x0,x1,mx,my};break place;
  }
  if(!box)continue;
  used.push(box);
  const {mx,my}=box;
  line(g,[[x,y-5],[x,max(y-23,my+36)],[mx,my+36]],color+'bf',1.8);
  mark(g,x,y,7.2,color);
  text(g,label,mx,my,22,ink,700,'center');
  text(g,altitude(z(at)),mx,my+27,20,color,600,'center');
 }
}
function climbProfile(r){
 const image=createCanvas(W,H),g=image.getContext('2d'),a=r.alpine,sites=a.sites||{};
 const z=m=>r.z[clamp(round(m/2),0,r.z.length-1)];
 const troll=r.id==='trollstigen',start=a.warmup,length=r.m-start,net=z(r.m)-z(start);
 let gain=0,low=z(start),high=low;
 for(let i=round(start*.5)+1;i<r.z.length;i++){
  low=min(low,r.z[i]);high=max(high,r.z[i]);gain+=max(0,r.z[i]-r.z[i-1]);
 }
 const left=106,right=1224,top=247,bottom=486;
 const yStep=[50,100,150,200,250,300,400,500,1000].find(v=>v*4.9>=high-low)||1000;
 const minZ=max(0,floor(low/yStep)*yStep);
 const X=m=>left+(right-left)*(m-start)/length;
 const Y=v=>bottom-(bottom-top)*(v-minZ)/max(1,high-minZ);
 g.fillStyle=gradient(g,0,0,1100,H,[[0,'#0d2a44'],[.58,'#0a2039'],[1,'#06172a']]);g.fillRect(0,0,W,H);
 g.lineJoin='round';g.lineCap='round';
 banner(g,r);
 stat(g,'route',586,127,km(length,2),aqua,31);
 stat(g,'ascent',818,127,'+'+altitude(gain),lime,31);
 stat(g,'slope',1055,127,num(net/length*100,1)+' %',lime,31);
 const step=[500,1000,2000,2500,3000,4000,5000].find(d=>length<=d*11)||5000;
 const ticks=[start];
 for(let m=start+step;m<r.m-step*.58;m+=step)ticks.push(m);
 ticks.push(r.m);
 for(let h=minZ;h<=high;h+=yStep){
  line(g,[[left,Y(h)],[right,Y(h)]],'#8bb8d43f',1.4);
  text(g,altitude(h),left-14,Y(h)+6,19,fog,500,'right');
 }
 for(const m of ticks)line(g,[[X(m),top],[X(m),bottom]],'#85b6d51f',1.3);
 const linePath=[];
 for(let m=start;m<r.m;m+=max(2,floor(length/1300)))linePath.push([X(m),Y(z(m))]);
 linePath.push([right,Y(z(r.m))]);
 g.beginPath();g.moveTo(left,bottom);for(const [x,y] of linePath)g.lineTo(x,y);
 g.lineTo(right,bottom);g.closePath();
 g.fillStyle=gradient(g,0,top,0,bottom,[[0,'#86ecca80'],[.43,'#39afc17c'],[1,'#1f75994a']]);g.fill();
 g.save();g.clip();
 for(let j=-500;j<right;j+=10)line(g,[[j,top],[j-129,bottom]],'#aff3ff14',1);
 g.restore();
 g.save();g.shadowBlur=14;g.shadowColor='#b4ed7a58';
 line(g,linePath,gradient(g,left,0,right,0,[[0,aqua],[.54,'#8aebd8'],[1,lime]]),4.8);g.restore();
 const intermediate=troll?[[sites.stigfossen,'Stigfossen',lime]]:
  [[sites.flydalsjuvet,'Flydalsjuvet',aqua],[sites.djupvasshytta,'Djupvasshytta',lime]];
 chartPins(g,[[r.m,r.n,lime],[start,troll?'Isterdalen':'Geiranger',aqua],
  ...intermediate.filter(([m])=>m>start&&m<r.m)],X,Y,z);
 for(let j=1;j<ticks.length;j++){
  const l=ticks[j-1],t=ticks[j],d=(z(t)-z(l))/(t-l)*100;
  const col=d<4?aqua:d<7?'#74e8c8':d<9?lime:d<10.5?'#ffdc82':'#ffa17d';
  const w=X(t)-X(l);
  g.fillStyle=col;g.beginPath();g.roundRect(X(l)+1.5,511,w-3,44,6);g.fill();
  text(g,num(d,1)+'%',(X(l)+X(t))/2,540,min(22,w/3.85),night,700,'center');
 }
 for(let i=0;i<ticks.length;i++){
  const m=ticks[i],last=i===ticks.length-1;
  if(!last&&right-X(m)<100)continue;
  const v=(m-start)/1000;
  text(g,last?km(length,1):num(v,Number.isInteger(v)?0:1),X(m),594,21,fog,600,last?'right':!i?'left':'center');
 }
 return image;
}

export function renderCards(route,dir=import.meta.dirname){
 assert.ok(['trollstigen','dalsnibba'].includes(route.id));
 assert.equal(route.alpine.xy.length,route.z.length);
 assert.equal(route.m,2*(route.z.length-1));
 assert.ok(route.alpine.warmup>0&&route.alpine.warmup<route.m);
 for(const [j,make] of [routeMap,climbProfile].entries()){
  const jpeg=make(route).toBuffer('image/jpeg',92);
  writeFileSync(join(dir,route.id+'-'+(j+1)+'.jpg'),jpeg);
 }
}
