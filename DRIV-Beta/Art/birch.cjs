// Autumn birch spray. Run with node from any directory. The foliage material
// multiplies the sampled sRGB value (in linear space) by twice the crown tint.
const fs = require('fs'), path = require('path');
const n=512, image=Buffer.alloc(18+n*n*4);
image[2]=2; image.writeUInt16LE(n,12); image.writeUInt16LE(n,14);
image[16]=32; image[17]=0x28; // top-down BGRA, 8 bits of alpha
let seed=754220;
const rnd=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296);
const sat=x=>Math.max(0,Math.min(1,x));
// Neutral bleed colour prevents black fringes on filtered edges.
for(let i=18;i<image.length;i+=4) image.fill(183,i,i+3);
function paint(x,y,alpha,light,warm){
  if(alpha<=0) return;
  if(x<1||x>=n-1||y<1||y>=n-1) throw Error('spray exceeds card');
  const k=18+4*(x+n*y), a=sat(alpha), old=(1-a)*image[k+3]/255;
  for(const [i,c] of [light-warm,light,light+.54*warm].entries())
    image[k+i]=Math.round(Math.min(255,(a*c+old*image[k+i])/(a+old)));
  image[k+3]=Math.round(255*(a+old));
}
function stem(x,y,X,Y,w){
  const steps=Math.max(1,Math.ceil(Math.hypot(X-x,Y-y)*1.3));
  for(let s=0;s<=steps;++s){
    const t=s/steps,u=x+(X-x)*t,v=y+(Y-y)*t,r=w*(1-.43*t);
    for(let j=Math.floor(v-r);j<=v+r+1;j++)
      for(let i=Math.floor(u-r);i<=u+r+1;i++)
        paint(i,j,r+.5-Math.hypot(u-i,v-j),94+t*25,14);
  }
}
function leaf(x,y,angle,size,light){
  const dx=Math.cos(angle),dy=Math.sin(angle),half=size*(.21+.23*rnd());
  const warmth=23*rnd()-9, bend=(rnd()-.5)*half*.7;
  for(let j=Math.floor(y-size);j<=y+size;j++)
    for(let i=Math.floor(x-size);i<=x+size;i++){
      const u=((i-x)*dx+(j-y)*dy)/size;
      if(u<=0||u>=1) continue;
      const v=(j-y)*dx-(i-x)*dy-bend*Math.sin(Math.PI*u);
      const width=half*Math.sqrt(u)*(1-u)*(2.5+.18*Math.sin(40*u+Math.sign(v)));
      const l=light+(v>0?6:-8)+10*u+15*sat(1-Math.abs(v)*1.8);
      paint(i,j,width+.5-Math.abs(v),l,warmth);
    }
}
stem(256,502,243,324,4.8);
stem(243,324,256,188,2.8);
// Fan limbs out from several forks on the stem. Golden angle ordering layers
// neighbouring sprays at different depths without aligning their leaves.
for(let b=0;b<26;++b){
  const a=b*2.399963+.085*rnd(),radius=164+57*rnd();
  const X=256+radius*Math.cos(a), Y=242+radius*.95*Math.sin(a);
  let y=235+(Y-40)*.48, x=243+Math.abs(y-324)*(y>324?.073:.095);
  const dx=X-x,dy=Y-y, heading=Math.atan2(dy,dx);
  const m=Math.ceil(Math.hypot(dx,dy)/20),curve=32*(rnd()-.5);
  const tint=154+34*rnd();
  for(let k=0;k<m;k++){
    const drift=curve*Math.sin((k+1)*Math.PI/m);
    const u=x+dx/m-drift*Math.sin(heading)*.25,v=y+dy/m+drift*Math.cos(heading)*.25;
    stem(x,y,u,v,2.1-1.1*k/m);
    const side=k%2?1:-1, d=heading+side*(.53+rnd()*.9);
    const length=27+38*rnd();
    let tu=length*Math.cos(d),tv=length*Math.sin(d)+9;
    while(Math.hypot(u+tu-256,v+tv-245)>220 && Math.hypot(tu,tv)>1){
      tu*=.88; tv*=.88;
    }
    stem(u,v,u+tu,v+tv,1);
    const lum=tint+25*rnd()-9;
    for(let i=0;i<12;i++){
      const t=(i+rnd())/12, dir=d+(i%2?1:-1)*(.6+rnd()*.9);
      const px=u+tu*t,py=v+tv*t;
      if(Math.hypot(px-256,py-245)>220) continue;
      leaf(px,py,dir,11+11*rnd(),lum+27*rnd()-13+t*16);
    }
    x=u; y=v;
  }
}
// Patch just tile six. Preserve the atlas gutter through low mips.
const file=path.join(__dirname,'T_DrivCanopy.tga');
const atlas=fs.readFileSync(file);
if(atlas.length!==18+2048*2048*4 || atlas[16]!==32 || atlas[17]!==40)
  throw new Error("Expected DRIV 2048px BGRA atlas");
for(let y=0;y<n;y++){
  const dest=18+4*((y+512)*2048+1024);
  for(let x=0;x<n;x++){
    const k=dest+x*4;
    if(x<7||x>=505||y<7||y>=505){
      atlas.fill(173,k,k+3);atlas[k+3]=0;
    }else{
      const from=18+4*(Math.floor((y-7)*512/498)*512+Math.floor((x-7)*512/498));
      image.copy(atlas,k,from,from+4);
    }
  }
}
fs.writeFileSync(file,atlas);
