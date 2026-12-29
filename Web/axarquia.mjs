// Original game reconstruction in a local coordinate frame. Waypoints based
// on the rider's route outline. No georeferenced track or map tiles included.
// Shared roads are sampled once, then traversed backwards for Gran Vuelta.
// Altitude anchors: Ruta del Sol Women 2025 stage 2, pp. 25-26, and local
// climb profiles. Only Gran Vuelta's total climb and distance are ride totals.
const axCache=new Map();
function axRoad(key,length,points,profile,cycles) {
 if(axCache.has(key))return axCache.get(key);
 const {sin,cos,hypot,PI}=Math;
 const controls=points.map(([x,y])=>[(568-y)*30,(x-417)*30]);
 function chain(points) {
  const at=[0];
  for(let i=1;i<points.length;i++)at.push(at[i-1]+hypot(points[i][0]-points[i-1][0],points[i][1]-points[i-1][1]));
  let j=1;
  return {length:at.at(-1),eval(u){
    const s=u*at.at(-1);
    while(j<points.length-1&&at[j]<s)j++;
    const t=(s-at[j-1])/(at[j]-at[j-1]||1);
    return [0,1].map(i=>points[j-1][i]+(points[j][i]-points[j-1][i])*t);
  }}
 }
 // A smooth centreline with shorter turns between widely spaced anchors.
 const path=[];
 for(let i=0;i<controls.length-1;i++){
  const [a,b,c,d]=[-1,0,1,2].map(j=>controls[Math.max(0,Math.min(controls.length-1,i+j))]);
  const n=Math.ceil(hypot(c[0]-b[0],c[1]-b[1])/7);
  for(let k=0;k<n;k++){
   const t=k/n;
   path.push([0,1].map(l=>b[l]+.5*t*(c[l]-a[l]+t*(2*a[l]-5*b[l]+4*c[l]-d[l]+t*(3*(b[l]-c[l])+d[l]-a[l])))));
  }
 }
 path.push(controls.at(-1));
 const base=chain(path),count=Math.round(length/6);
 const main=Array.from({length:count+1},(_,k)=>base.eval(k/count));
 // Vary heading rather than offsetting the centreline around the inside
 // of tight bends. Integrate the bearing including sweeps between anchors.
 const bearing=main.map((p,k)=>{
  const a=main[Math.max(0,k-26)],b=main[Math.min(count,k+26)];
  return Math.atan2(b[1]-a[1],b[0]-a[0])
 });
 function bend(amount){
  const out=[controls[0]];
  for(let k=1;k<=count;k++){
   const u=k/count,t=bearing[k]+amount*sin(PI*cycles*u+.48*sin(13*u));
   out.push([out[k-1][0]+cos(t)*length/count,out[k-1][1]+sin(t)*length/count])
  }
  const drift=controls.at(-1).map((v,j)=>v-out.at(-1)[j]);
  return chain(out.map(([x,y],k)=>[x+drift[0]*k/count,y+drift[1]*k/count]))
 }
 let lo=0,hi=2;
 for(let i=0;i<14;i++){const mid=(lo+hi)/2;if(bend(mid).length<length)lo=mid;else hi=mid}
 const final=bend(lo);
 // Approximate rolling relief between roadbook anchors. The shared amplitude
 // is calibrated to the aggregate climbing from the long ride; no GPS claim.
 const amp=4.45;
 let h=1;
 const data=[];
 for(let s=0;s<=length;s+=2){
  while(profile[h][0]<s)h++;
  const [l,z]=profile[h-1],[m,v]=profile[h],t=(s-l)/(m-l);
  const coeff=['east','west','front'].includes(key)?.32:['access','home','back'].includes(key)?.18:1;
  const delta=coeff*amp*Math.min(1,(m-l)/740)*sin(t*PI)*sin(s*.0127+1.3*sin(s*.006));
  data.push([...final.eval(s/length),z+t*(v-z)+delta]);
 }
 axCache.set(key,data);return data;
}
function axRoads(){
 const A=[417,568],J=[436,603],T=[406,454],N=[604,535],F=[549,351],H=[503,327],K=[386,614],G=[97,547],S=[216,350],C=[348,234];
 const access=axRoad('access',1650,[A,[418,576],[424,581],[428,583],[434,592],[437,597],J],[[0,52],[325,45],[510,48],[1140,22],[1650,8]],4);
 const back=axRoad('back',1650,[J,[440,591],[434,582],[426,573],[419,570],A],[[0,8],[550,32],[760,28],[1300,48],[1650,52]],4);
 const coast=axRoad('east',6650,[J,[456,595],[470,592],[486,579],[501,576],[516,571],[532,562],[548,561],[566,558],[576,557],[593,549],N],[[0,8],[950,6],[1610,9],[2100,26],[2560,17],[2940,36],[3530,11],[3980,21],[4780,7],[5520,11],[5800,8],[6650,19]],9);
 const climb=axRoad('nerja',6940,[N,[601,514],[594,493],[582,479],[578,455],[570,435],[571,419],[574,398],[568,379],F],[[0,19],[650,26],[1550,64],[2680,121],[3400,124],[4800,203],[6300,279],[6940,302]],14);
 const pass=axRoad('alto',3500,[F,[534,338],[520,341],[514,329],H],[[0,302],[900,366],[1470,387],[1870,381],[2920,448],[3500,473]],12);
 const down=axRoad('pueblo',12380,[H,[479,329],[471,346],[459,354],[466,373],[461,391],[453,405],[451,420],[439,428],[420,435],T],[[0,473],[720,450],[1430,459],[2760,408],[3590,373],[4320,391],[4900,375],[5700,321],[6920,298],[7280,309],[8060,267],[9180,221],[9900,241],[11370,180],[12380,171]],41);
 const town=axRoad('home',3350,[T,[405,479],[408,509],[410,540],[413,556],A],[[0,171],[640,145],[1120,123],[1850,87],[2450,49],[2890,36],[3350,52]],7);
 const front=axRoad('front',2000,[J,[416,609],[395,614],K],[[0,8],[680,6],[1310,11],[2000,16.5]],3);
 const west=axRoad('west',9000,[K,[354,605],[315,591],[279,578],[247,566],[214,561],[187,559],[172,564],[141,558],G],[[0,16.5],[1560,7.6],[2300,9],[3860,7],[4860,15],[5320,7],[6100,6],[6750,13],[7690,5],[9000,6]],8);
 const valley=axRoad('river',4070,[G,[105,523],[113,494],[128,465],[143,449]],[[0,6],[1100,21],[1870,44],[2570,45],[3580,64],[4070,92]],7);
 const vines=axRoad('vines',5510,[[143,449],[154,431],[150,412],[163,395],[172,382],[190,377],[201,362],S],[[0,92],[980,127],[1830,186],[2570,224],[3830,288],[3970,297],[4720,344],[5100,338],[5510,366]],18);
 const subida=axRoad('subida',7290,[S,[240,337],[253,324],[267,303],[279,292],[275,272],[283,260],[300,259],[320,256],[332,239],C],[[0,366],[1000,407],[2040,462],[2630,478],[3260,467],[4120,498],[5090,543],[5540,536],[6580,578],[7290,589]],23);
 const alto=axRoad('competa',2200,[C,[357,224],[369,229],[373,245],[385,262]],[[0,589],[685,616],[1010,608],[1270,611],[2200,639]],5);
 const vuelta=axRoad('torrox',12590,[[385,262],[404,277],[411,292],[404,316],[383,329],[369,335],[356,349],[347,369],[352,391],[376,400],[383,413],[383,432],T],[[0,639],[960,594],[1870,537],[2820,478],[3610,441],[4190,458],[4930,486],[5720,466],[7160,390],[8050,341],[8760,344],[9620,292],[11200,225],[12590,171]],38);
 return {back,east:[access,coast,climb,pass,down],west:[access,front,west,valley,vines,subida,alto,vuelta],town};
}
export function axarquia(which){
 const kind=Number(which),grand=kind===2,west=kind===1;
 const roads=axRoads();
 const parts=grand?[...roads.east,...roads.west.slice(1).reverse().map(p=>p.slice().reverse()),roads.back]:
 [...(west?roads.west:roads.east),roads.town];
 const path=parts.flatMap((p,i)=>i?p.slice(1):p);
 const m=2*(path.length-1);
 const xy=[],z=[];
 // Smooth and re-sample joins with a closed periodic filter; retain the
 // continuous station at the camp even where the long ride turns home.
 let line=path.slice(0,-1).map(a=>a.slice(0,2));
 for(let pass=0;pass<4;pass++){
  const n=line.length;
  line=line.map((p,i)=>p.map((_,j)=>{
   let x=0;
   for(let l=-15;l<=15;l++)x+=line[(i+n+l)%n][j];
   return x/31;
  }))
 }
 let start=line[0];line.push(start);
 const steps=[0];for(let i=1;i<line.length;i++)steps.push(steps[i-1]+Math.hypot(line[i][0]-line[i-1][0],line[i][1]-line[i-1][1]));
 let row=1;
 const scale=m/steps.at(-1);
 function xyAt(i){
  const s=i*2/scale;
  while(row<steps.length-1&&steps[row]<s)row++;
  const t=(s-steps[row-1])/(steps[row]-steps[row-1]);
  return start.map((v,j)=>+((line[row-1][j]*(1-t)+t*line[row][j]-v)*scale).toFixed(3))
 }
 for(let i=0;i<path.length;i++){
  if(i%5===0)xy.push(i===path.length-1?[0,0]:xyAt(i));
  z.push(+path[i][2].toFixed(4))
 }
 let h=0,peak=0;
 for(let i=1;i<z.length;i++){const rise=z[i]-z[i-1];h+=Math.max(0,rise);peak=Math.max(peak,rise/2)}
 const east=[[2420,'El Peñoncillo'],[8300,'Nerja'],[15240,'Frigiliana'],[18740,'Alto de Frigiliana']];
 const other=[[3650,'Torrox Costa'],[5950,'Los Llanos'],[7510,'El Morche'],[9750,'Lagos'],[11340,'Mezquitilla'],[12650,'Algarrobo Costa'],[16720,'Algarrobo'],[22230,'Sayalonga'],[29520,'Cómpeta'],[31720,'Alto del Portichuelo']];
 const marks=[[0,'Camping El Pino'],...(west?[]:east),...(west?other:[]),[west?44310:31120,'Torrox Pueblo'],...(grand?other.reverse().map(([s,n])=>[m-s,n]):[])];
 const via=marks.map(x=>x[1]).concat('El Pino').join(' → ');
 return {m,xy,z,h:Math.round(h),peak,marks,loop:true,spain:true,key:26+kind,id:['torrox-frigiliana','torrox-competa','torrox-gran-vuelta'][kind],n:['El Pino · Nerja – Frigiliana','El Pino · Algarrobo – Cómpeta','El Pino · Gran Vuelta'][kind],shots:[0,1],guide:[via+'. Modellert rundløype. Ny runde starter automatisk.',via+'. Modelled circuit. Laps repeat automatically.']};
}
