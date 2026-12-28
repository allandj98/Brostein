// Tileable scanned-scale grain for a 5.12 m patch of asphalt. No external assets.
const fs=require('fs'),path=require('path'),n=1024;
let seed=98419;
const random=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296);
const data=new Float32Array(n*n);
function octave(size,strength){
 const array=Float32Array.from({length:size*size},()=>random()-.5);
 const sample=(x,y)=>array[(x%size)+(y%size)*size],ease=t=>t*t*(3-2*t);
 const mix=(x,y,t)=>x+(y-x)*t;
 for(let y=0;y<n;y++){
  const v=y*size/n,j=Math.floor(v),t=ease(v-j);
  for(let x=0;x<n;x++){
   const u=x*size/n,i=Math.floor(u),s=ease(u-i);
   data[y*n+x]+=strength*mix(mix(sample(i,j),sample(i+1,j),s),mix(sample(i,j+1),sample(i+1,j+1),s),t);
  }
 }
}
for(const [s,k] of [[4,.035],[12,.07],[40,.11],[128,.23],[256,.34],[512,.56],[1024,.68]])octave(s,k);
for(let i=0;i<49000;i++){
 const a=random()*n,b=random()*n,r=.55+random()**3*2.65,v=random()<.45?-.22:.39;
 for(let y=Math.floor(b-r);y<=b+r;y++)for(let x=Math.floor(a-r);x<=a+r;x++){
  let d=((x-a)**2+(y-b)**2)/r**2;
  if(d<1)data[(x+n)%n+((y+n)%n)*n]+=v*(1-d);
 }
}
// Short branching fissures and contrasting mineral flecks in the surface.
function crack(x,y,a,len,d){
 const orig=a;
 for(let j=0;j<len;j++){
  a+=(orig-a)*.18+(random()-.5)*1.05;
  x+=Math.cos(a);y+=Math.sin(a);
  const X=Math.round(x),Y=Math.round(y);
  for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++){
   const dist=(X+dx-x)**2+(Y+dy-y)**2;
   if(dist<1.28)data[(X+dx+2*n)%n+((Y+dy+2*n)%n)*n]-=(1-dist/1.28)*(.30+.14*random())*(1-j/len*.91);
  }
  if(d>0&&random()<.022)crack(x,y,a+(random()<.5?-1:1)*.86,len*.38,d-1);
 }
}
for(let k=0;k<11;k++)crack(random()*n,random()*n,random()*6.28,84+random()*210,2);
const tga=Buffer.alloc(18+n*n*3);
tga[2]=2;tga.writeUInt16LE(n,12);tga.writeUInt16LE(n,14);tga[16]=24;tga[17]=0x20;
for(let i=0;i<data.length;i++){
 const value=Math.round(Math.min(255,255*(1.055*(.5*Math.max(.12,1+data[i]))**(1/2.4)-.055)));
 tga[18+i*3]=tga[19+i*3]=tga[20+i*3]=value;
}
fs.writeFileSync(path.join(__dirname,'T_DrivGrain.tga'),tga);

// The same stones that tint the pavement also catch low-angle sunlight.
// 5 mm texels. The height field is measured in mm, periodic on both axes.
// Use a central difference and cap slopes for a dry, stable grazing response.
const normal=Buffer.from(tga);
const height=(x,y)=>2.85*data[((x+n)%n)+n*((y+n)%n)];
const slope=v=>Math.max(-.22,Math.min(.22,v/10));
for(let y=0;y<n;++y) for(let x=0;x<n;++x){
 const a=slope(height(x-1,y)-height(x+1,y));
 const b=slope(height(x,y-1)-height(x,y+1));
 const k=127.5/Math.hypot(a,b,1),i=18+3*(y*n+x);
 // TGA top left, BGR. +U is uphill, +V towards the rider's right.
 normal[i]=Math.round(127.5+k);
 normal[i+1]=Math.round(127.5+b*k);
 normal[i+2]=Math.round(127.5+a*k);
}
fs.writeFileSync(path.join(__dirname,'T_DrivAsphalt_N.tga'),normal);

// Additional multiscale modulation for grass, lichen and exposed stone.
// Both samples are neutral at roughly 188 in sRGB. RGB vertex variation
// supplies species, soil moisture and the stratification of the outcrops.
data.fill(0);
for (const [s,k] of [[3,.34],[7,.29],[15,.32],[31,.29],[62,.31],[124,.24],[248,.31],[512,.31],[1024,.41]]) octave(s,k);
for(let i=0;i<14000;i++){
 const a=random()*n,b=random()*n,dir=6.28*random(),l=2+random()*7,shade=(random()-.53)*.6;
 for(let j=0;j<l;j++){
  const x=Math.floor(a+j*Math.cos(dir)),y=Math.floor(b+j*Math.sin(dir));
  data[(x+n)%n+((y+n)%n)*n]+=shade*(1-j/l);
 }
}
for(let i=0;i<data.length;i++){
 const value=Math.round(Math.min(255,255*(1.055*(.5*Math.max(.07,1+data[i]))**(1/2.4)-.055)));
 tga[18+i*3]=tga[19+i*3]=tga[20+i*3]=value;
}
fs.writeFileSync(path.join(__dirname,'T_DrivHeath.tga'),tga);
