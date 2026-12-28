// DRIV • Nordmarka. Optional offline source for the supplied texture.
// Node + @napi-rs/canvas. No generated assets or external services needed at play time.
// See the matching generator in the web ride for the shared distant crowns and meadow.
const {createCanvas:canvas}=require('@napi-rs/canvas'),fs=require('fs'),path=require('path');
const tau = Math.PI * 2, {sin, cos, pow, max, min, abs, floor, sqrt} = Math;
function stream(n) {
  return () => {
    n = (Math.imul(n, 1664525) + 1013904223) >>> 0;
    return n * 2.3283064365386963e-10;
  };
}
const tone = (a,b,c,k=1) => 'rgb('+ ((a*k)|0)+','+((b*k)|0)+','+((c*k)|0)+')';
function foliageAtlas(seed){
  const c=canvas(2048,2048);
  const g=c.getContext('2d',{willReadFrequently:true});
  const r = stream(seed);
  function line(x,y,a,b,w,col){
    g.beginPath(); g.moveTo(x,y); g.lineTo(a,b); g.strokeStyle=col; g.lineWidth=w; g.stroke();
  }
  function arc(x,y,u,v,a,b,w,col){
    g.beginPath(); g.moveTo(x,y); g.quadraticCurveTo(u,v,a,b); g.strokeStyle=col; g.lineWidth=w; g.stroke();
  }
  function leaf(x,y,rx,ry,accent,col){
    g.beginPath();
    g.moveTo(x-rx,y);
    g.quadraticCurveTo(x+accent,y-ry,x+rx,y+accent);
    g.quadraticCurveTo(x-accent,y+ry,x-rx,y);
    g.fillStyle=col; g.fill();
  }
  // Norway spruce. Arched boughs, independent radial twig sprays and hanging tips.
  function spruce(variant){
    const bare=[.087,.126,.097,.159][variant];
    // Spire, mature mountain spruce, broad old spruce, younger open spruce.
    const profile=[.82,.55,.72,.70][variant];
    const widen=[.96,.91,1.07,.99][variant];
    const scale=[.97,.81,1.14,1][variant];
    const count=[112,85,75,71][variant];
    const bend=13*(r()-.5);
    const wind=22*(r()-.5);
    const leader=x=>256+bend*(1-x)+sin(x*7)*2;
    const height=651*(1-bare);
    line(leader(0),10,leader(.36),275,3,'#473f2f');
    for(let k=0;k<count;k++){
      const j=pow((k+r())/count,1.03);
      const h=23+j*height;
      const m=pow(j,profile)*(.9+.1*sin(j*4));
      const x=leader(j), side=k%2?1:-1;
      const l=side*(7+m*(158+r()*79))*widen*(.29+.71*sqrt(r()));
      const dy=(abs(l)*(.07+r()*.38) + (j-.65)*22)*(1.3-.46*j);
      const q=abs(l)*(.09+r()*.43);
      const exposure=(1.29-.53*j)*(.55+.58*r());
      const shade=tone(43,55,37,exposure);
      arc(x,h,x+l*.58,h+dy*.5+q,x+l,h+dy,1+j*3,shade);
      const countSprays=11+abs(l)*.109;
      for(let z=0;z<countSprays;z++){
        const t=(z+r())/countSprays;
        const px=x+l*t+sin(t*7+j)*2, py=h+dy*t+2*t*(1-t)*q+5*r();
        const up=r()<.29;
        const spread=(1.4-t*.75)*(.75+r()*.64)*scale;
        const dx=side*(.06*abs(l)+7)*spread*(.4+.75*r());
        const drop=(11+(.06+.22*r())*abs(l))*spread*(up?-.51:1.12);
        const tx=px+dx+wind*t*.3, ty=py+drop;
        const weight=(.70+r()*.36+(up?.24:0))*exposure;
        const col=tone(51+28*t,91+21*t,69+4*t,weight);
        arc(px,py,tx,py+drop*.62,tx+side*1.2,ty,1.4+2*spread,col);
        for(let a=0;a<12;a++){
          const v=(a+r())/12, sx=px+(tx-px)*v, sy=py+drop*v;
          const ox=(r()-.37)*17*spread, oy=(r()-.26)*13*spread+(up?-4.5:5.8);
          line(sx,sy,sx+side*ox,sy+oy,1+r()*2.1,col);
        }
      }
      if(k%3===0){
        // Branches facing the viewer break the line of the trunk.
        const reach=8+21*j;
        for(let d=0;d<39;d++){
          const q=r(), dx=(r()-.5)*(1-q*.54)*reach*2.23;
          const z=h+reach*q*2;
          line(x,z,x+dx,z+r()*reach*.84,2+r()*4,tone(63,99,71,exposure*(.64+.85*r())));
        }
      }
    }
    for(let t=0;t<38;t++)line(leader(0),14+t,leader(0)+(r()-.5)*(8+t*.53),12+t-r()*10,1.5,'#789458');
  }
  function broad(variant) {
    const birch=variant<2, shrub=variant===3;
    const shade=birch?'#776a58':'#453b30';
    const clusters=[];
    const n=[24,29,35,32][variant];
    
    for(let i=0;i<n;i++){
      const j=(i+r())/n;
      const root=shrub?725:611+56*r();
      const y=85+j*(shrub?518:birch?380:317);
      const radius=sin(Math.PI*(.06+.89*j))**.34;
      const x=256+(r()-.49)*2*radius*171;
      const sx=256+(r()-.5)*5, sy=y+.6*(root-y)+27*r();
      const control=x*.59+sx*.41, cy=y+(sy-y)*(.32+r()*.41);
      arc(sx,sy,control,cy,x,y,2+(sy-y)*.01,shade);
      const head=birch?6:8;
      for(let l=0;l<head;l++){
        const dx=x+(r()-.48)*81;
        const dy=y+(r()-.46)*(birch?124:85);
        arc(x,y,x,dy,dx,dy,1+r()*1.7,shade);
        clusters.push([dx,dy,19+r()*29,.55+r()*.61]);
      }
    }
    // Small distinct leaves over a dense core. The tips of birch branches
    // hang down in sprays instead of forming a single spherical clump.
    for(const [x,y,h,k] of clusters){
      const hang=birch?32+107*r():14;
      const lum=k*(1.06-.50*y/650)*(.99+.31*(x-256)/256);
      const side=12*(r()-.5);
      if(birch)arc(x,y,x+side*2,y+hang*.53,x+side,y+hang,1,shade);
      for(let a=0;a<153;a++){
        const angle=tau*r(), f=pow(r(),.70);
        const depth=r(), dx=h*cos(angle)*f*(1-depth*.41)+side*depth;
        const dy=h*sin(angle)*f+hang*depth;
        const p=lum*(1.01+.56*r()-.59*dy/(h+hang));
        const size=1.7+r()*(shrub?4.9:3.8);
        const col=birch?tone(134,157,55,p):variant===2?tone(100,133,63,p):tone(100,133,54,p);
        leaf(x+dx,y+dy,size,size*1.32,(r()-.48)*size*2.28,col);
      }
    }
  }
  function field(index){
    const flowers=index>3;
    const dry=index===2;
    for(let i=0;i<(flowers?107:364);i++){
      const x=32+r()*446, y=253-r()*16;
      const height=(r()**1.6*.86+.24)*(flowers?100:202)*(1-((x-256)/255)**4);
      const tx=x+(r()-.51)*height*.56, ty=y-height;
      const mid=(x+tx)*.5, bend=(r()-.5)*height*.38;
      const shade=.42+r()*.56+i/1080;
      const col=dry?tone(159,149,72,shade):index===1?tone(136,159,50,shade):tone(111,141,40,shade);
      g.beginPath();g.moveTo(x,y);
      g.quadraticCurveTo(mid+bend,ty+height*.24,tx,ty);
      g.quadraticCurveTo(mid+bend+r()*3+.61,ty+height*.29,x+.7+r()*2.2,y);
      g.fillStyle=col;g.fill();
      if(dry&&i%11===0) line(tx,ty,tx+(tx-x)*.12,ty-height*.08,3,tone(227,200,132,shade));
    }
    if(!flowers) return;
    const spike=index===4 || index===6;
    for(let i=0;i<(spike?16:28);i++){
      const x=33+r()*446, y=252;
      const h=(spike?133:70)+r()*(spike?85:135);
      const tx=x+(r()-.5)*64, ty=y-h;
      const lum=.76+r()*.39;
      arc(x,y,x,ty+54,tx,ty,1.7,tone(115,144,38,lum));
      for(let k=0;k<6;k++){
        const t=.22+r()*.39;
        const lx=x+(tx-x)*t*t;
        const ly=y-h*t;
        arc(lx,ly,lx+(k%2?9:-9),ly-7,lx+(k%2?20:-20),ly-r()*19,5,tone(90,139,43,lum));
      }
      if(spike){
        for(let m=0;m<32;m++){
          const f=m/32, rad=1.9+f*5;
          const dx=tx+(x-tx)*f*.62+(r()-.5)*rad*1.9;
          const dy=ty+f*65;
          const col=index===4?tone(102,118,254,lum*(.82+r()*.65)):tone(225,80,158,lum*(.75+r()*.54));
          leaf(dx,dy,rad,rad*1.5,rad*.41,col);
        }
      }else{
        const poppy=index===7&&r()<.81;
        const d=2.2+r()*(poppy?6.8:4.6);
        for(let k=0;k<9;k++){
          const a=k*tau/9;
          leaf(tx+d*cos(a),ty+d*.61*sin(a),d*.72,d*.81,cos(a)*d*.3,index===5?tone(255,244,213,lum):poppy?tone(255,36+r()*32,20+r()*21,lum):tone(255,177,27,lum));
        }
        leaf(tx,ty,d*.59,d*.9,0,poppy?'#551c16':'#ffb61d');
      }
    }
  }
  // The nearest spruce boughs have separate lateral and dorsal sprays. The two
  // silhouettes share a rachis running from x=15 to 480 around y=256.
  function bough(flat){
    function limb(x,y,X,Y,w,d){
      const col=tone(42,58,38,d);
      arc(x,y,(x+X)*.5,(y+Y)*.5+(flat?0:16),X,Y,w,col);
      const len=Math.hypot(X-x,Y-y);
      const dx=(X-x)/len, dy=(Y-y)/len;
      for(let i=0;i<len*.49;i++){
        const t=r(), sx=x+(X-x)*t, sy=y+(Y-y)*t+(flat?0:32*t*(1-t));
        const angle=Math.atan2(dy,dx)+(i%2?1:-1)*(.33+r()*.93);
        const l=(7+r()*15)*(1-t*.37);
        const k=d*(.59+.66*r()+.3*t);
        line(sx,sy,sx+cos(angle)*l,sy+sin(angle)*l,2+r()*2.8,tone(65,101,45,k));
      }
    }
    arc(11,256,243,flat?250:269,490,247,9,tone(47,36,27));
    for(let k=0;k<31;k++){
      const f=(k+r())/34, x=27+436*f, y=255+(flat?0:5*sin(f*9));
      const s=k%2?1:-1, z=flat?1:s>0?1.12:.6;
      const v=(.9+.27*r())*(sin(f*2.73+.36))**.64*(1-f*.4);
      const tx=min(477,x+(54+r()*74)*v), ty=y+s*z*v*(59+r()*99);
      const lum=(.62+.40*f+.26*r())*(flat?1:s>0?.78:1.19);
      limb(x,y,tx,ty,4.5,lum);
      for(let j=0;j<9;j++){
        const t=j/9;
        const px=x+(tx-x)*t,py=y+(ty-y)*t+(flat?0:32*t*(1-t));
        const a=Math.atan2(ty-y,tx-x)+(j%2?1:-1)*(.43+.62*r());
        const l=(28+43*r())*v*(1-.58*t);
        limb(px,py,px+cos(a)*l,py+sin(a)*l,3,lum*(.72+.31*t+.34*r()));
      }
    }
  }
  // Rounded broadleaf tufts with independent, trailing ends. Draw the
  // occluded leaves first so patches of shade survive mip filtering.
  function tuft(){
    const clumps=[];
    for(let k=0;k<38;k++){
      const a=k*2.4, v=sqrt(k/38);
      const x=256+cos(a)*v*176, y=255+sin(a)*v*185;
      arc(256,350,255,y,x,y,2,tone(40,47,33));
      clumps.push([x,y,36+r()*28]);
    }
    for(const [x,y,h] of clumps){
      const lum=.68+.34*r()+.25*(1-y/512);
      for(let j=0;j<122;j++){
        const a=r()*tau, v=sqrt(r());
        const dx=cos(a)*h*v, dy=sin(a)*h*v;
        const l=4+r()*10;
        const d=lum*(.8+.51*r()-.44*dy/h);
        leaf(x+dx,y+dy,l,l*.85,(r()-.5)*1.78*l,tone(91,110,56,d));
      }
    }
  }
  for(let i=0;i<16;i++){
    g.save();
    g.translate(i%4*512, floor(i/4)*512);
    g.beginPath();g.rect(7,7,498,498);g.clip();
    if(i===3||i===11) bough(i===11);
    else if(i===6) tuft();
    else if(i<8){
      g.scale(1,2/3);
      if(i!==7) {line(256,i<3?34:177,256,760,8,tone(59,51,36));line(253,362,253,760,5,tone(75,70,56));}
      if(i<4) spruce(i);
      else broad(i===4?0:i===5?2:3);
    }else{
      g.scale(1,2);field(i-8);
    }
    g.restore();
  }
  return c.getContext('2d').getImageData(0,0,2048,2048).data;
}
const W=2048, pixels=foliageAtlas(1747), tga=Buffer.alloc(18+4*W*W);
tga[2]=2; tga.writeUInt16LE(W,12); tga.writeUInt16LE(W,14); tga[16]=32; tga[17]=40;
for(let j=0;j<W*W;j++){
  const i=4*j;
  const tree=floor(j/W)<1024 || (floor(j/W)<1536 && j%W>=1536);
  // Greyscale enables per-tree tints. The wildflower tiles keep their pigment.
  if(tree){
    const shade=min(255,roundToByte((pixels[i]*.25+pixels[i+1]*.75)*(j<512*W?1.97:1.78)));
    pixels[i]=pixels[i+1]=pixels[i+2]=shade;
  }
  if(!pixels[i+3]) pixels[i]=pixels[i+1]=pixels[i+2]=tree?144:102;
  tga[18+i]=pixels[i+2]; tga[19+i]=pixels[i+1]; tga[20+i]=pixels[i]; tga[21+i]=pixels[i+3];
}
function roundToByte(x){return Math.round(x);}
fs.writeFileSync(path.join(__dirname,'T_DrivCanopy.tga'),tga);

// Replace the procedural placeholder in tile 6 with the detailed spray.
require('./birch.cjs');
require('./spruce.cjs');
require('./finewoods.cjs');

require('./meadow.cjs');
