// Use the actual survey (north/east) and elevation samples, including the
// optional return. +X is east, -Z is north. Headings rotate the local -Z axis.
function driv3Course(T,scene,camera,id,route,quality,sun,setup) {
 const n=route.m, points=route.xy||cityGraph.maps[id];
 if(!points||points.length<2)throw Error('No geometry: '+id);
 const reverse=!!route.reverse, ringMode=id==='ring3'||id.startsWith('oslo-'), track=!!route.track;
 const circular=!!route.loop&&!trip?.nav;
 const wrap=s=>circular?((s%n)+n)%n:clamp(s,0,n);
 const key=(x,z)=>floor(x/48)*100003+floor(z/48);
 const index=new Map(),buildings=new Map(),land=cityGraph.art[id]||[];
 const offset=id==='tryvann'?139.5:0;
 const alpine=id==='trollstigen'||id==='dalsnibba';
 const oceania=route.spain||alpine||/lysebotn|kopparen/.test(id);
 const xs=[],zs=[],ys=[];
 const steps=Math.ceil(n/2);
 const dense=alpine&&route.alpine?.xy?.length===steps+1?route.alpine.xy:null;
 const dem=oceania?null:drivElevationGrid();
 function panorama(x,z){
   const u=(-z+29400)/60,v=(x+14400)/60;
   if(oceania||u<0||v<0||u>=695||v>=545)return NaN;
   const ix=floor(u),iz=floor(v),k=ix+iz*696,a=u-ix,b=v-iz;
   return .1*((1-b)*((1-a)*(dem[k]&8191)+a*(dem[k+1]&8191))+b*((1-a)*(dem[k+696]&8191)+a*(dem[k+697]&8191)));
 }
 function cat(a,b,c,d,t){return b+.5*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(3*(b-c)+d-a)))}
 function axis(s,j){
   const i=clamp(floor(s*.1),0,points.length-2),t=clamp((s-i*10)/min(10,n-i*10),0,1);
   const b=points[i][j],c=points[i+1][j];
   return cat(i?points[i-1][j]:2*b-c,b,c,i<points.length-2?points[i+2][j]:2*c-b,t);
 }
 for(let i=0;i<=steps;i++){
   const s=min(i*2,n),q=reverse?n-s:s;
   const xy=dense?.[reverse?steps-i:i];
   xs.push(track?-39.789*cos(q*TAU/n):xy?xy[1]:axis(q,1));
   zs.push(track?-39.789*sin(q*TAU/n):xy?-xy[0]:-axis(q,0));
   ys.push(elevation(route,s)+offset);
 }
 const fjord=alpine?drivFjordLandscape(route,xs,ys,zs):null;
 // Tile index bounded to the route in use (one new lookup per 2 m).
 for(let i=0;i<steps;i+=2){
   const k=key(xs[i],zs[i]);
   if(!index.has(k))index.set(k,[]);
   index.get(k).push(i);
 }
 const corridor=alpine?new Set():null;
 if(corridor)for(const cell of index.keys()){
   for(let a=-1;a<=1;a++)for(let b=-1;b<=1;b++)corridor.add(cell+a*100003+b);
 }
 function closest(x,z){
   let d=1e8,j=-1,base=key(x,z);
   if(corridor&&!corridor.has(base))return;
   for(let k=-1;k<=1;k++)for(let m=-1;m<=1;m++){
     const a=index.get(base+k*100003+m);
     if(!a)continue;
     for(let l=0;l<a.length;l++){
       const i=a[l],sq=(x-xs[i])**2+(z-zs[i])**2;
       if(sq<d){d=sq;j=i}
     }
   }
   if(j===-1)return;
   let h=ys[j],side=0;
   for(let i=max(0,j-2);i<min(steps,j+2);i++){
     const dx=xs[i+1]-xs[i],dz=zs[i+1]-zs[i];
     const t=clamp(((x-xs[i])*dx+(z-zs[i])*dz)/(dx*dx+dz*dz||1),0,1);
     const a=x-xs[i]-dx*t,b=z-zs[i]-dz*t,ds=a*a+b*b;
     if(ds<=d){d=ds;h=ys[i]+(ys[i+1]-ys[i])*t;side=(b*dx-a*dz)>0?1:-1}
   }
   return [Math.sqrt(d),h,side,j*2]
 }
 function field(x,z,pitch=0){
   const near=closest(x,z);
   if(fjord)return fjord.height(x,z,near,pitch);
   const hh=panorama(x,z);
   if(track)return 89.83;
   const rough=sin(x*.034+z*.006)*3.2+cos(z*.054)*2.6+sin(z*.11-x*.079)*.56;
   if(!near)return Number.isFinite(hh)?hh+rough*.32:NaN;
   const [d,h,side,s]=near;
   if(d<=5.45)return h-.17;
   const blend=clamp((d-5.45)/34,0,1),rocky=oceania?1.45:1;
   let height=Number.isFinite(hh)?hh+rough*.65:h+rough*rocky+side*(d-5.45)*.28*rocky;
   if(id==='enebakk'&&s>26300&&s<36750&&side<0)height=max(106,h-(d-9)*.38);
   if(id==='lysebotn-opp'||id==='lysebotn-sirdal'||id==='sirdal-lysebotn'){
     height=h+rough*1.9+(id==='sirdal-lysebotn'?-1:1)*side*(d-6)*.55;
   }
   return h-.17+clamp(height-h,-.55*d,.59*d)*blend;
 }
 function interp(a,s){
   const q=wrap(s)*.5,i=min(steps-1,floor(q));
   return a[i]+(a[i+1]-a[i])*(q-i)
 }
 function sample(s,l=0){
   const q=wrap(s),f=circular?s+3:min(n,q+3),b=circular?s-3:max(0,q-3);
   const dx=interp(xs,f)-interp(xs,b),dz=interp(zs,f)-interp(zs,b);
   const length=Math.hypot(dx,dz)||1,yaw=Math.atan2(-dx,-dz),grade=(interp(ys,f)-interp(ys,b))/max(.01,f-b);
   const ext=circular?0:s-q;
   const x=interp(xs,q)+(dx*ext-dz*l)/length,z=interp(zs,q)+(dz*ext+dx*l)/length;
   const y=abs(l)<5.46?interp(ys,q)+grade*ext-.014*abs(l):field(x,z);
   return {x,y:Number.isFinite(y)?y:interp(ys,q)-.17,z,yaw,grade};
 }
 function zone(s){
   const p=sample(s),e=p.x,north=-p.z,z=p.y;
   if(route.spain)return {urban:route.marks.some(([m])=>abs(s-m)<360),side:1};
   if(fjord)return fjord.zone(s,p);
   const v=osloView(route,s);
   const quay=north< -4510&&north> -5470&&e>3830&&e<5240;
   const urban=!oceania&&(quay||north<100&&north> -5600&&e<7600&&z<149||north> -7300&&north< -5600&&e>5750);
   const farm=north>1100&&e< -1650||north>4050&&e>3200;
   const lake=north>1760&&north<4720&&e>3300&&e<6390||north>1700&&north<3360&&e< -1800;
   const crest=z>308,shore=(v?.coast||0)>.1;
   const target=lake?(e>0?[3480,5340]:[2320,-2950]):quay?[-5400,4220]:[-4900,4340];
   const side=shore?(v.flip?1:-1):cos(p.yaw)*(target[1]-e)+sin(p.yaw)*(target[0]-north)>0?1:-1;
   const city=clamp((z-175)/150,0,.7)*(crest||v?.street?1:0);
   return {n:north,e,z,quay,urban,farm,lake,shore,crest,wide:shore||lake||farm||crest||quay,side,city,...(route.race?raceZone(s,n):{})};
 }
 function ring(s){
   if(!ringMode)return null;
   const returning=id.endsWith('-retur');
   return ringPosition(routes[idx],{m: s+(returning?routes[idx].m:0),returning})
 }
 const width=s=>fjord?fjord.width(s):track?4.5:ring(s)?.blend>.5?4.05:route.widths?.[clamp(round(s/2),0,route.widths.length-1)]||3.68;
 // Reserve the right shoulder and the view on approach. Also check the
 // terrace in world space for scenery generated on a nearby return bend.
 const terraces=(typeof summitStations==='function'?summitStations():[]).map(s=>{
   const p=sample(s);
   return {s,x:p.x,z:p.z,c:cos(p.yaw),d:sin(p.yaw),edge:width(s)};
 });
 function portalVerge(s,l,pad=0,point){
   for(const t of terraces){
     const low=t.edge-.4-pad,high=t.edge+10.5+pad;
     if(s>=t.s-12-pad&&s<=t.s+3+pad&&l>=low&&l<=high)return true;
     point??=sample(s,l);
     const x=point.x-t.x,z=point.z-t.z,right=x*t.c-z*t.d,back=x*t.d+z*t.c;
     if(right>=low&&right<=high&&back>=-3-pad&&back<=12+pad)return true;
   }
   return false;
 }
 function saveBuilding(s,l,w,d){
   const pos=sample(s,l),key0=key(pos.x,pos.z);
   if(!buildings.has(key0))buildings.set(key0,[]);
   buildings.get(key0).push([pos.x,pos.z,Math.hypot(w,d)*.5+1]);
 }
 for(const [s,l,k,w,h,d] of land){
   if((k>=4&&k<=7)||k===31)saveBuilding(reverse?n-s:s,reverse?-l:l,min(58,(k===31?h:w)||12),min(45,d||10))
 }
 for(const r of route.roadside||[])saveBuilding(r.at,r.side,r.kind==='metro'?50:7,4);
 if(alpine){
   for(const s of Object.values(route.alpine?.sites||{})){
     if(Number.isFinite(s))saveBuilding(s,0,36,36);
   }
   saveBuilding(0,0,42,42);
 }
 if(id==='enebakk'){
   saveBuilding(25350,48,115,46);
   for(let at=6880;at<=7110;at+=18)saveBuilding(at,-26,22,14)
 }
 function cover(x,z){
   const ix=round((-z+29400)/60),iz=round((x+14400)/60);
   return oceania||ix<0||ix>=696||iz<0||iz>=546?-1:dem[ix+iz*696]>>13
 }
 const lane=s=>track?1.18:1.28+.37*(ring(s)?.blend||0);
 const tram=id==='kongsveien'?{start:1816,end:2874,offset:-8.6,stopAt:2212}:null;
 const api={tram,cover,lane,scene,camera,quality,id,geo:cityGraph,route,sample,field,zone,ring,width,sun,options,fjord,portalVerge,
   reserveAlpine:alpine?saveBuilding:null,
   gravel:s=>!!(route.gravelAt?s>=route.gravelAt:!track&&setup.gravel),
   ground:(s,l=0)=>sample(s,l).y, occupied(s,l,r=1){
     if(abs(l)<width(s)+2.1+r)return true;
     if(tram&&s>=tram.start-5&&s<=tram.end+5&&abs(l-tram.offset)<3.2+r)return true;
     if(tram&&abs(s-tram.stopAt)<18+r&&abs(l-tram.offset+4)<2+r)return true;
     const pos=sample(s,l),{x,z}=pos,k=key(x,z);
     if(portalVerge(s,l,r,pos))return true;
     if((closest(x,z)?.[0]??1e5)<width(s)+2.1+r)return true;
     for(let i=-1;i<2;i++)for(let j=-1;j<2;j++){
       for(const b of buildings.get(k+i*100003+j)||[])if((b[0]-x)**2+(b[1]-z)**2<(b[2]+r)**2)return true;
     }
     return false
   }
 };
 return api;
}
let drivDem=null;
function drivElevationGrid(){
 if(!drivDem){
   const bytes=Uint8Array.from(atob('__ELEVATION__'),v=>v.charCodeAt(0));
   drivDem=new Uint16Array(bytes.buffer);
 }
 return drivDem;
}

// Coordinates are metres east/north of the two route origins. The optional
// topography is in this same frame, rows run south to north. Never sample the
// Oslo height map at these local coordinates.
function drivFjordLandscape(route,xs,ys,zs){
 const troll=route.id==='trollstigen',m=route.m;
 const data=route.alpine||{},sites=data.sites||{};
 const warm=data.warmup||0,pass=sites.toll??sites.djupvasshytta??m-4800;
 const bridge=sites.stigfossen,fallsSide=data.sides?.stigfossen||-1;
 const grid=route.dem;
 let dem=null;
 if(grid?.nx>1&&grid.ny>1&&grid.step>0&&grid.z){
   dem=typeof grid.z==='string'?new Int16Array(Uint8Array.from(atob(grid.z),c=>c.charCodeAt(0)).buffer):grid.z;
   if(dem.length!==grid.nx*grid.ny)throw Error('Invalid topography for '+route.id);
 }
 const smooth=x=>{const a=clamp(x,0,1);return a*a*(3-2*a)};
 const fade=(s,a,b)=>smooth((s-a)/(b-a));
 const index=s=>clamp(round(s/2),0,xs.length-1);
 const sogge=troll&&Number.isFinite(sites.sogge)&&sites.sogge>=0?index(sites.sogge):-1;
 const riverY=sogge>=0?ys[sogge]-3.5:NaN;
 function channel(i){
   const a=max(0,i-5),b=min(xs.length-1,i+5),dx=xs[b]-xs[a],dz=zs[b]-zs[a];
   const length=Math.hypot(dx,dz)||1;
   return {x:xs[i],z:zs[i],u:dx/length,v:dz/length};
 }
 const river=sogge>=0?channel(sogge):null;
 const radius=new Float32Array(xs.length);
 for(const s of [...(data.bends||[]),...(data.turns||[])]){
   for(let k=index(s-35);k<=index(s+35);k++){
     radius[k]=max(radius[k],.78*fade(abs(2*k-s),35,7));
   }
 }
 function width(s){
   const climb=fade(s,warm-58,warm+58),narrow=troll?1:fade(s,pass-45,pass+45);
   return 3.45-climb*(.4+.3*narrow)+max(radius[index(s)],1.24*fade(s,m-92,m-16));
 }
 // If a grid face touches two traverses, its nearest survey point can be
 // on the upper road at all four corners. Cut using both road profiles and
 // keep the lower sheet. The tangent plane preserves the local climbing grade.
 function cutRoad(axis){
   const radius=288,cell=new Int16Array(2*radius+1);
   for(let i=-radius,k=0;i<=radius;i++){
     while(axis[k+1]<=i)k++;
     cell[i+radius]=k;
   }
   return function(tx,tz,vertices){
     for(let i=0;i<xs.length;i++){
       const x=xs[i]-tx,z=zs[i]-tz;
       if(abs(x)>radius-8||abs(z)>radius-8)continue;
       const left=max(0,i-1),right=min(i+1,xs.length-1),w=width(i*2)+1.08;
       const dx=xs[right]-xs[left],dz=zs[right]-zs[left];
       const grade=(ys[right]-ys[left])/max(3,dx*dx+dz*dz);
       const x0=cell[floor(x-w)+radius],x1=cell[floor(x+w)+radius]+1;
       const z0=cell[floor(z-w)+radius],z1=cell[floor(z+w)+radius]+1;
       const ceiling=ys[i]-.22;
       for(let j=z0;j<=z1;j++)for(let k=x0;k<=x1;k++){
         const idx=3*(j*axis.length+k)+1;
         const rise=grade*(dx*(axis[k]-x)+dz*(axis[j]-z));
         vertices[idx]=min(vertices[idx],ceiling+clamp(rise,-1.2,1.2));
       }
     }
   }
 }

 // A short shoreline guide carries narrow inlets through coarse cells. The
 // south-eastern arm of Geirangerfjorden opens towards the north-west.
 const inlet=troll?
   [[300,530,335],[-460,750,605],[-1350,430,715],[-1850,-280,685],[-2970,620,1250],[-4850,1250,1700]]:
   [[-92,139,81],[-329,338,250],[-696,709,394],[-1103,1361,535],[-1597,2438,735],[-2950,3320,753],[-5560,4070,729]];
 const lake=[[3770,-8040,130],[4230,-8180,304],[4930,-8180,465],[5490,-8310,440],[5930,-8480,215]];
 const lakeY=1017;
 function shoreDistance(x,n,guide){
   let dist=1e5;
   for(let i=1;i<guide.length;i++){
     const a=guide[i-1],b=guide[i],e=b[0]-a[0],v=b[1]-a[1];
     const u=clamp(((x-a[0])*e+(n-a[1])*v)/(e*e+v*v),0,1);
     const dx=x-a[0]-u*e,dn=n-a[1]-u*v;
     dist=min(dist,Math.sqrt(dx*dx+dn*dn)-(a[2]+u*(b[2]-a[2])));
   }
   return dist;
 }
 function water(x,z,y){
   // DEM values are rounded to metres. Keep paths and slopes near sea level dry.
   if(river&&abs(y-riverY)<.001&&abs(x-river.x)<512&&abs(z-river.z)<512)return riverY;
   if(y<=.01)return 0;
   if(!troll&&abs(y-lakeY)<.001&&x>3600&&x<6200&&z>7590&&z<8880)return lakeY;
   return NaN;
 }
 function interpolate(x,n){
   if(!dem)return NaN;
   const {e,n:n0,step,nx,ny}=grid,u=(x-e)/step,v=(n-n0)/step;
   if(u<0||v<0||u>nx-1||v>ny-1)return NaN;
   const i=min(nx-2,floor(u)),j=min(ny-2,floor(v)),k=i+j*nx,a=u-i,b=v-j;
   const l=dem[k],r=dem[k+1],p=dem[k+nx],q=dem[k+nx+1];
   if(min(l,r,p,q)<-1000)return NaN;
   return ((1-a)*l+a*r)*(1-b)+((1-a)*p+a*q)*b;
 }

 // Beyond the supplied DEM (or without it), interpolate a broad valley and
 // fit a residual surface to the actual ascent. This keeps the two sides of
 // a switchback in the same mountain instead of extruding slopes from its yaw.
 const valley=[];
 if(troll)for(let i=0;i<xs.length&&ys[i]<196;i+=55){
   if(!valley.length||zs[i]>valley.at(-1)[0]+45)valley.push([zs[i],xs[i],ys[i]]);
 }
 function shape(x,n){
   const south=-n;
   const fold=sin(.0033*x+.001*n)*.4+cos(.002*n-.004*x)*.27+sin(.012*x+.006*n)*.15+
     .075*sin(.021*x-.017*n)+.032*sin(.064*n+.033*x);
   const coast=n> -3800?shoreDistance(x,n,inlet):5000;
   if(coast<0)return 0;
   let h;
   if(troll){
     const last=valley.at(-1)||[9950,-250,130];
     let center=last[1],floorY=last[2];
     if(south<last[0]&&valley.length>1){
       let lo=0,hi=valley.length-1;
       while(hi-lo>1){const j=(lo+hi)>>1;if(valley[j][0]<south)lo=j;else hi=j}
       const a=valley[lo],b=valley[hi],t=clamp((south-a[0])/(b[0]-a[0]),0,1);
       center=a[1]+(b[1]-a[1])*t;floorY=a[2]+(b[2]-a[2])*t;
     }
     const d=max(0,abs(x-center)-max(120,570-south*.034));
     const wall=min(1540+185*fold,d*(.94+.27*fold)*fade(d,0,250));
     const head=fade(south,last[0]-125,last[0]+1450)*max(0,ys.at(-1)-floorY);
     h=floorY+head+wall*(1-head*.00046)+head*.085*fold;
     if(south<1800)h=min(h,coast*(.34+.15*fold))+max(0,n-855)*.54;
   }else{
     if(south>7000&&x>2270){
       const d=shoreDistance(x,n,lake);
       if(d<=0)return lakeY;
     }
     const e=max(0,x*.79+n*.615);
     const axis=abs(x*.81+n*.584+sin(n*.0016)*406);
     const cut=max(0,axis-214);
     const spine=clamp((south+.35*x)*.115,0,1040);
     h=spine+min(cut*(.92+fold*.32),1230+280*fold-spine*.52);
     h=max(h,lakeY*fade(south,5100,7930));
     if(south>6500&&x>2410)h=min(h,lakeY+max(0,shoreDistance(x,n,lake))*(.62+.15*fold));
     if(south<3000)h=min(h,(.76+.18*fold)*coast);
     if(n>0)h=max(h,min(coast*.51,950+80*fold));
     h=max(h,min(1.1*coast,e*(.72+.21*fold)));
   }
   return max(0,h);
 }
 const sector=(x,n)=>floor(x/512)*65536+floor(n/512);
 let corrections;
 function corrected(x,n){
   if(!corrections){
     corrections=new Map();
     for(let i=0;i<xs.length;i+=18){
       const e=xs[i],v=-zs[i],key=sector(e,v);
       if(!corrections.has(key))corrections.set(key,[]);
       corrections.get(key).push([e,v,ys[i]-shape(e,v)]);
     }
   }
   let sum=0,weight=0;
   const key=sector(x,n);
   for(let k=-1;k<=1;k++)for(let j=-1;j<=1;j++){
     const cells=corrections.get(key+k*65536+j);if(!cells)continue;
     for(const [e,v,delta] of cells){
       const d2=(x-e)**2+(n-v)**2;if(d2>512*512)continue;
       const w=((1-d2/(512*512))/(2600+d2))**2;
       sum+=w*delta;weight+=w;
     }
   }
   const y=shape(x,n);
   if(y===0||y===lakeY)return y;
   return max(.38,y+sum/(weight+1e-11));
 }
 const memo=new Map();
 function node(x,n){
   const key=x*1048576+n;
   let y=memo.get(key);
   if(y===undefined){
     y=corrected(x*32,n*32);
     memo.set(key,y);
   }
   return y;
 }
 function base(x,n){
   const measured=interpolate(x,n);
   if(Number.isFinite(measured))return max(0,measured);
   const i=floor(x/32),j=floor(n/32),a=x/32-i,b=n/32-j;
   return (node(i,j)*(1-a)+a*node(i+1,j))*(1-b)+(node(i,j+1)*(1-a)+a*node(i+1,j+1))*b;
 }

 // Cut a short, open gorge across the line of the stone bridge. The deck
 // remains at survey elevation, the stream passes beneath it.
 const bi=index(bridge||0),bh=ys[bi];
 const {x:brx,z:brz,u:bx,v:bz}=channel(bi);
 function height(x,z,near,pitch){
   const h=base(x,-z);
   // Djupvatnet is level in the survey except for a depressed strip across
   // the western basin. Limit the repair to the lake, before adding scree.
   const lake=!troll&&x>3600&&x<6200&&z>7590&&z<8880&&h>=1009&&h<=lakeY+.6;
   const sea=h<=.05;
   const alpine=fade(h,70,610);
   const stone=sin(.073*x+.017*z)*.67+sin(.116*z-.04*x)*.39+
       .145*cos(x*.38+z*.23)+.11*sin(x*.62-z*.17);
   const bands=sin(.021*x-.019*z)+cos(.035*z+.013*x)*.43+stone*.25;
   let y=sea?0:lake?lakeY:max(.18,h+(.2+2.6*alpine)*bands+(.19+1.2*alpine)*stone);
   if(near){
     const d=near[0],road=near[1]-.38;
     const bank=max(0,d-6.2);
     const cut=clamp(y-road,-bank*.88,bank*1.12);
     // A short level verge keeps the pavement clear. Sea and lake banks
     // should meet the surface precisely instead of producing submerged trees.
     y=road+cut*fade(bank,0,6);
     // Lower the corners of any coarse triangle that can span a bend.
     // The distant ribbon is a little lower than the foreground road.
     if(pitch>0&&d<width(near[3])+min(17,pitch*1.415)){
       y=min(y,road-min(1.32,max(0,pitch-2)*.09));
     }
     if(bank>0&&(sea||lake)&&abs(y-(sea?0:lakeY))<.1)y=sea?0:lakeY;
     if(troll&&Number.isFinite(bridge)&&abs(x-brx)<55&&abs(z-brz)<55){
       const along=abs((x-brx)*bx+(z-brz)*bz);
       const side=((z-brz)*bx-(x-brx)*bz)*fallsSide;
       const cut=fade(along,23,9)*fade(side,-37,-19)*fade(side,38,21);
       const bed=bh-8+min(0,side+5)*.38+max(0,side-11)*1.32;
       y+=cut*min(0,bed-y);
     }
   }
   if(river&&abs(x-river.x)<512&&abs(z-river.z)<512){
     const across=(x-river.x)*river.u+(z-river.z)*river.v;
     const down=(z-river.z)*river.u-(x-river.x)*river.v;
     const u=abs(down),meander=fade(u,13,370)*(48*sin(.012*down)+down*.28);
     const width=36+5*sin(down*.037)+8*fade(u,0,205);
     const bank=abs(across-meander)-width;
     const t=fade(bank,9,0)*fade(u,448,326);
     y+=t*(riverY-y);
   }
   return y;
 }
 function zone(s,p){
   const e=p.x,n=-p.z,z=p.y;
   const town=Math.hypot(e,n);
   const nearLake=!troll&&e>2600&&e<7200&&n< -6630&&z>890&&z<1230;
   const shore=z<55&&n> -1430;
   const urban=town<(troll?560:320);
   const farm=troll&&!urban&&z<135&&s>1800;
   const crest=z>(troll?196:365);
   const dx=cos(p.yaw),dn=sin(p.yaw);
   let side=base(e+36*dx,n+36*dn)<base(e-36*dx,n-36*dn)?1:-1;
   if(shore||nearLake){
     const guide=nearLake?lake:inlet;
     side=shoreDistance(e+65*dx,n+65*dn,guide)<shoreDistance(e-65*dx,n-65*dn,guide)?1:-1;
   }
   if(troll&&Number.isFinite(bridge)&&abs(s-bridge)<65)side=-fallsSide;
   return {n,e,z,urban,farm,lake:nearLake,shore,crest,wide:shore||nearLake||farm||crest,side,quay:false,city:0};
 }
 return {height,zone,width,water,cutRoad};
}
