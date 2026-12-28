// Source for two matching, seamless 2.56 m maps. Each texel represents
// 2.5 mm of turf. Run "node groundcover.cjs" in Art. No dependencies.
const fs = require('fs'), path = require('path');
const N = 1024, count = N*N;
const {sqrt, abs, min, max, hypot, floor, sin, cos, round} = Math;
let seed = 548094;
const rand = () => (seed = (Math.imul(seed,1664525)+1013904223)>>>0)/4294967296;
const mix = (x,y,a) => (y-x)*a+x;
const ease = t => t*t*(3-2*t);
function layer(period) {
  const grid = Float32Array.from({length:period*period},()=>2*rand()-1);
  const result = new Float32Array(count);
  for(let y=0;y<N;y++) {
    const v = y/N*period, j = floor(v), q = ease(v-j);
    const j0 = j*period, j1 = ((j+1)%period)*period;
    for(let x=0;x<N;x++){
      const u = x/N*period, i = floor(u), p = ease(u-i), k = (i+1)%period;
      result[x+N*y] = mix(mix(grid[j0+i],grid[j0+k],p),mix(grid[j1+i],grid[j1+k],p),q);
    }
  }
  return result;
}
const damp = layer(5), peat = layer(15), moss = layer(45), grain = layer(157), speck = layer(430);
const level = new Float32Array(count), light = new Float32Array(count), warm = new Float32Array(count);
const at = (x,y) => (x & (N-1)) + (y & (N-1))*N;
for(let i=0;i<count;i++) {
  const d = damp[i]*.57+peat[i]*.5+moss[i]*.36, fine = rand()-.5;
  level[i] = 8*d+grain[i]*1.9+speck[i]*.69+fine*.44;
  light[i] = .98 + d*.32+grain[i]*.13+speck[i]*.18+fine*.36;
  warm[i] = peat[i]*.58 - damp[i]*.32 + moss[i]*.26;
}
// Low moss, quartz grit, flattened blades, brown needles and dry leaves.
// Ground colour remains near neutral so route-specific moisture and verge
// tints retain their effect. Every primitive wraps across all four edges.
function mark(cx,cy,angle,a,b,gain,hue,high,leaf) {
  const c=cos(angle),s=sin(angle);
  const rx=abs(c*a)+abs(s*b)+1,ry=abs(s*a)+abs(c*b)+1;
  for(let y=floor(cy-ry);y<=cy+ry;y++)for(let x=floor(cx-rx);x<=cx+rx;x++){
    const u=((x-cx)*c+(y-cy)*s)/a,v=(-(x-cx)*s+(y-cy)*c)/b;
    const r = 1-u*u-v*v-(leaf?.81*abs(u*v):0);
    if(r<=0) continue;
    const i=at(x,y), t=min(1,r*b*1.83);
    const rib=leaf&&abs(v)<.09?.28:0;
    light[i]=mix(light[i], gain*(.8+.21*r+rib-.09*v+.19*rand()), t);
    warm[i]=mix(warm[i],hue,t);
    level[i]+=high*sqrt(r);
  }
}
for(let i=0;i<30000;i++){
  const x=rand()*N, y=rand()*N, j=at(floor(x),floor(y));
  const r=.64+2.7*rand()**3;
  mark(x,y,rand()*Math.PI,r,1.13*r,.54+rand()*.78+.21*moss[j],warm[j]*.75,.3*r,false);
}
for(let i=0;i<4100;i++){
  const x=rand()*N, y=rand()*N, j=at(floor(x),floor(y));
  const angle=1.8+damp[j]*2.8+rand()*1.4;
  const clump=1.06+.49*peat[j]+.25*grain[j];
  for(let k=0;k<11;k++){
    const theta=angle+(rand()-.5)*3.4;
    const r=(2.9+rand()*11.7)*clump;
    mark(x+r*cos(theta),y+r*sin(theta),theta,r,.54+rand()*.61,
      (.69+.95*rand())*clump**.29,-.37+.51*rand(),.42,false);
  }
}
for(let i=0;i<1140;i++){
  const x=rand()*N, y=rand()*N, a=rand()*Math.PI, r=4.+rand()*8.;
  if(i%8===0) mark(x,y,a,r,.55*r,.93+.52*rand(),1.46,1.36,true);
  else mark(x,y,a,r,.52+rand()*.48,.62+.67*rand(),.86,.64,false);
}
const tga=Buffer.alloc(18+count*3);
tga[2]=2;tga.writeUInt16LE(N,12);tga.writeUInt16LE(N,14);tga[16]=24;tga[17]=32;
const srgb=v=>min(252,round(255*(1.055*max(.042,v*.5)**(1/2.4)-.055)));
for(let i=0;i<count;i++){
  const j=18+3*i, w=warm[i], a=light[i];
  tga[j]=srgb(a*(.937-w*.23));
  tga[j+1]=srgb(a*(1.-w*.076));
  tga[j+2]=srgb(a*(1.+w*.23));
}
fs.writeFileSync(path.join(__dirname,'T_DrivGroundcover.tga'),tga);
for(let y=0;y<N;y++)for(let x=0;x<N;x++){
  const j=18+3*at(x,y);
  const dx=.38*Math.tanh((level[at(x-1,y)]-level[at(x+1,y)])/3.6);
  const dy=.38*Math.tanh((level[at(x,y-1)]-level[at(x,y+1)])/3.6);
  const k=127.5/hypot(dx,dy,1);
  tga[j]=round(127.5+k);
  tga[j+1]=round(127.5+dy*k);
  tga[j+2]=round(127.5+dx*k);
}
fs.writeFileSync(path.join(__dirname,'T_DrivGroundcover_N.tga'),tga);
