// Original Norway spruce crowns for distant stands and the inner crown of
// foreground trees. Three ages, separate annual whorls, pendulous side shoots.
// Run with plain Node on the supplied atlas. Other islands remain byte-identical.
const fs=require('fs'),path=require('path');
const target=path.join(__dirname,'T_DrivCanopy.tga'), a=fs.readFileSync(target);
if(a.length!==18+2048**2*4 || a[2]!==2 || a[17]!==40) throw Error('Expected DRIV top-down BGRA atlas');
const {hypot,sin,cos,min,max,floor,ceil,sqrt}=Math;
for(let tile=0;tile<3;tile++){
 let seed=44194+tile*16303;
 const r=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
 const index=(x,y)=>18+4*(2048*y+512*tile+x);
 for(let y=0;y<512;y++)for(let x=0;x<512;x++){
   const n=index(x,y);
   a[n]=a[n+1]=a[n+2]=154;a[n+3]=0;
 }
 function line(x,y,X,Y,w,L){
   const dx=X-x,dy=Y-y,l=dx*dx+dy*dy||1,light=min(255,max(0,L));
   for(let j=max(8,floor(min(y,Y)-w));j<=min(503,ceil(max(y,Y)+w));j++)
    for(let i=max(8,floor(min(x,X)-w));i<=min(503,ceil(max(x,X)+w));i++){
     const t=min(1,max(0,((i-x)*dx+(j-y)*dy)/l));
     const k=min(1,w*(1-.48*t)+.5-sqrt((i-x-dx*t)**2+(j-y-dy*t)**2));
     if(k<=0)continue;
     const n=index(i,j),bg=a[n+3]/255*(1-k);
     a[n]=a[n+1]=a[n+2]=Math.round((k*light+bg*a[n])/(k+bg));a[n+3]=Math.round(255*(k+bg));
    }
 }
 const tiers=[19,15,20][tile],bottom=[376,318,359][tile];
 const apex=10,lean=[-5,8,3][tile],stem=t=>256+lean*(1-t)+2*sin(t*8);
 line(256,505,stem(0),apex,4.7,119);
 const boughs=[];
 for(let i=0;i<tiers;i++){
  const f=(i+.52)/tiers,rad=202*Math.pow(f,[.85,.64,.73][tile])*(1-.17*f**8);
  const y=apex+16+f*(bottom-9);
  const count=5+floor(r()*3);
  for(let j=0;j<count;j++){
   const angle=2.4*i+(j+r()*.35)*6.283/count;
   const size=(.76+.38*r())*rad;
   const lift=size*(.12+.21*f-.24*(1-f)+.19*r());
   boughs.push({f,y:y+(r()-.5)*10,dx:size*cos(angle),depth:sin(angle),size,lift});
  }
 }
 // Back to front. Cast shade onto the lower tier instead of outlining cards.
 boughs.sort((p,q)=>(p.depth-q.depth)*60+q.y-p.y);
 for(const {f,y,dx,depth,size,lift} of boughs){
  const x=stem(f),gain=(1.14-.26*f)*(.88+.2*r()+depth*.08),dip=size*(.14+.32*r());
  const count=8+floor(size*.17);
  let px=x,py=y;
  for(let i=1;i<=count;i++){
   const t=i/count, u=x+t*dx, v=y+t*(lift+depth*size*.085)+dip*t*(1-t);
   line(px,py,u,v,(.93+f*1.2)*(1-t),98*gain);
   px=u;py=v;
   const h=(7+size*(.04+.15*r()))*(1.13-.58*t);
   const br=gain*(102+69*t+49*r());
   for(let s=0;s<3;s++){
    const side=s===0?-1:1;
    const reach=h*(.45+.72*r());
    const tx=u+dx*.04+(r()-.5)*reach*.9,ty=v+reach*side*(side<0?.38:1.);
    const c=br*(side<0?1.13:.86);
    line(u,v,tx,ty,1.55,c);
    for(let j=0;j<6;j++){
     const p=r(),sx=u+(tx-u)*p,sy=v+(ty-v)*p;
     line(sx,sy,sx+(r()-.43)*11+dx*.018,sy+side*(1+7*r()),.84+r()*.57,c*(.86+.35*r()));
    }
   }
  }
 }
 // Leader and short new shoots.
 for(let i=0;i<28;i++){
  const v=apex+3+r()*39;
  line(stem(0),v,stem(0)+(r()-.5)*(v-apex),max(9,v-7*r()),1.15,184+r()*60);
 }
}
fs.writeFileSync(target,a);
