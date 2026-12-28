// DRIV: procedural Norway spruce and birch. Run node finewoods.cjs from Art.
// Regenerates tiles 3 (spruce bough), 5 (aspen) and 7 (scrub).
// The same source image supplies diffuse variation and a coverage mask.
const fs=require('fs');
const S=1024, W=S*2, data=Buffer.alloc(18+4*W*W);
data[2]=2; data.writeUInt16LE(W,12); data.writeUInt16LE(W,14); data[16]=32; data[17]=40;
for(let i=18;i<data.length;i+=4)data[i]=data[i+1]=data[i+2]=165;
let seed=496974, tile=0;
const rand=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296);
const sym=()=>2*rand()-1;
const sat=v=>Math.max(0,Math.min(1,v));
const dot=(x,y,w,c,h=w,bark=false,leaf=false)=>{
  const x0=Math.max(6,Math.floor(x-w)),x1=Math.min(S-6,Math.ceil(x+w));
  const y0=Math.max(6,Math.floor(y-h)),y1=Math.min(S-6,Math.ceil(y+h));
  const ox=(tile&1)*S,oy=(tile>>1)*S;
  for(let j=y0;j<=y1;j++){
    const ry=(j-y)/h;
    for(let i=x0;i<=x1;i++){
      const rx=(i-x)/w;
      const d=1-ry*ry-rx*rx-(leaf?.46*Math.abs(rx*ry):0);
      if(d<0)continue;
      const n=18+4*((j+oy)*W+i+ox);
      const t=Math.max(20, Math.min(249,c*(.93-.048*ry+.10*d+.05*sym())));
      data[n]=t*.94;data[n+1]=t*(bark?.77:1.);data[n+2]=Math.min(255,t*(bark?1.38:1.));data[n+3]=255;
    }
  }
};
const twig=(x,y,a,b,r,c,bark=false,leaf=false)=>{
  const N=Math.ceil(Math.hypot(a-x,b-y)/Math.max(.68,r*.4));
  for(let k=0;k<=N;k++){
    const f=k/N;
    dot(x+f*(a-x),y+f*(b-y),Math.max(.95,r*(1.-.77*f)),c,Math.max(1,r*(1.-.78*f)),bark);
  }
};
// The outer needles on a Norway spruce form hanging fingers with clear
// windows between them. Keep these openings even after a few mip levels.
function frond(){
  const y=t=>477+55*t+23*Math.sin(t*Math.PI*1.5);
  const x=t=>18+958*t;
  for(let i=0;i<35;i++){
    const s=i/35,t=(i+1)/35;
    twig(x(s),y(s),x(t),y(t),13-10*t,136,true);
  }
  for(let side of [-1,1])for(let i=0;i<15;++i){
    const t=(i+rand()*.67)/17;
    const h=(.56+.44*Math.sin(t*4.2+.7))*(.41+.67*rand());
    const reach=(149-59*t)*(.42+rand()*.66);
    const fall=h*(side>0?417:-184);
    const drag=(.15+.18*rand())*reach;
    const tone=(side>0?155:181)+18*t+19*sym();
    const curve=u=>[x(t)+u*reach+drag*Math.sin(Math.PI*u), y(t)+fall*u];
    const steps=Math.floor(Math.abs(fall)/12+9);
    for(let j=0;j<steps;j++){
      const u=j/steps;
      const [px,py]=curve(u),[nx,ny]=curve((j+1)/steps);
      twig(px,py,nx,ny,7-u*4,tone*.88);
      const length=(.46+rand()*.67)*(1.-.69*u);
      for(let k of [-1,1]){
        const dx=(19+k*34)*length;
        const dy=(38+rand()*60)*length*side;
        const v=tone*(.87+rand()*.20+.1*u);
        twig(px,py,px+dx,py+dy,4.3,v);
        for(let k=0;k<12;k++){
          const ax=px+dx*k/12,ay=py+dy*k/12;
          twig(ax,ay,ax+sym()*20,ay+side*(6+rand()*21),2.7,v*(1+.15*sym()));
        }
      }
    }
  }
  for(let i=0;i<35;i++){
    const t=.82+.16*rand();
    twig(x(t),y(t),x(t)+25+rand()*18,y(t)+sym()*43,3.6,175+sym()*20);
  }
}
function leaves(x,y,r,tone,n){
  for(let i=0;i<n;i++){
    const a=rand()*Math.PI*2;
    const d=Math.pow(rand(),.62);
    const v=tone*(.85+.21*d+.155*sym()-.09*Math.sin(a));
    const w=r*(.054+.094*rand());
    const px=x+r*d*Math.cos(a),py=y+r*d*Math.sin(a);
    dot(px,py,w,v,w*(.8+rand()*.85),false,true);
    if(r>60){
      twig(px-w*.47,py+w,px+w*.53,py-w,1.25,v*1.12);
      dot(px-w*.26,py-w*.25,w*.3,v*1.11,w*.23);
    }
  }
}
function spray(x,y,dx,dy,r,lod){
  const steps=lod?5:10;
  const tone=(lod?152:165)+20*sym();
  twig(x,y,x+dx,y+dy,lod?3:8,tone*.76,true);
  for(let i=0;i<=steps;i++){
    const f=.23+.77*i/steps;
    const a=Math.atan2(dy,dx)+(i%2?-1:1)*(.55+.79*rand());
    const amp=r*(1.5+.73*rand())*(1.06-.57*f);
    const tx=x+dx*f,ty=y+dy*f;
    const bx=tx+amp*Math.cos(a),by=ty+amp*Math.sin(a);
    twig(tx,ty,bx,by,lod?2.5:5,tone*.77,true);
    leaves(bx,by,r*(.65+.68*rand()),tone*(.95+f*.16+sym()*.08),74);
    leaves((tx+bx)*.5,(ty+by)*.5,r*.67,tone*.90,52);
  }
  leaves(x+dx,y+dy,r,tone*1.18,86);
}
frond();
seed=122592884;
tile=1;
for(let i=0;i<5;i++)spray(521,939,(-2+i)*159+sym()*42,-718+Math.abs(i-2)*133,74,false);
tile=3;
twig(512,1017,485,140,14,148,true);
for(let i=0;i<16;i++){
  const a=Math.cos(2.4*i),f=i/16;
  const y=618-f*337;
  const w=331*(1.-.55*f)*(.81+.31*rand());
  spray(512-19*f,y,w*a,-(109+rand()*122)*(1.-.38*f),42+17*rand(),true);
}
// Fit the spray, shrub and thin-stemmed aspen into the Natt08 4x4 atlas.
// Preserve the isolated spruce and birch generators and all meadow channels.
const target=require('path').join(__dirname, 'T_DrivCanopy.tga');
const dest=fs.readFileSync(target);
if(dest.length!==data.length||dest[17]!==40) throw Error("Unsupported atlas");
for(const [from,to] of [[0,3],[1,7],[3,5]]){
  for(let y=0;y<512;y++)for(let x=0;x<512;x++){
    const index=18+4*((Math.floor(to/4)*512+y)*W+(to%4)*512+x);
    let alpha=0,b=0,g=0,r=0;
    const margin=to===5?40:10;
    if(x>=margin&&x<512-margin&&y>=9&&y<503){
      const sx=Math.floor((x-256)*(to===5?2.21:2.09)+512);
      const sy=Math.floor((y-256)*2.06+512);
      if(sx>=0&&sx<1023&&sy>=0&&sy<1023){
        const i=18+4*(sx+(from&1)*S+(sy+(from>>1)*S)*W);
        for(let j of [i,i+4,i+4*W,i+4*W+4]){
          const a=data[j+3];
          alpha+=a; b+=a*data[j]; g+=a*data[j+1]; r+=a*data[j+2];
        }
      }
    }
    dest[index]=alpha?b/alpha:155;
    dest[index+1]=alpha?g/alpha:155;
    dest[index+2]=alpha?Math.min(255,r/alpha):155;
    dest[index+3]=Math.round(alpha*.25);
  }
}
fs.writeFileSync(target,dest);


