// Hand-drawn game coordinates in metres north/east from El Pino, elevation.
// Distances are measured along the interpolated line, never used for navigation.
export function axarquia(west){
 const coast=west?'Torrox Costa':'Nerja',top=west?'Cómpeta':'Frigiliana';
 const path=[[0,0,52,'Camping El Pino'],[-320,90,34],[-660,-65,11],[-890,0,7],
 ...(west?[
 [-995,-440,6,'Torrox Costa'],[-980,-1550,5],[-840,-2840,8],[-630,-3730,6,'El Morche'],[-470,-5000,10],[-130,-6400,5],[140,-7450,8,'Algarrobo Costa'],
 [820,-7560,26],[1460,-7320,48],[2160,-7640,64],[2840,-7380,92,'Algarrobo'],
 [3340,-7040,117],[3800,-7420,149],[4160,-6900,188],[4520,-7150,205],[4860,-6500,245],[5120,-6830,270],[5480,-6220,309],[5830,-6550,328],[6120,-5700,369],[6610,-5990,403],[6990,-5330,443],[7360,-5510,472],[7640,-4700,512,'Sayalonga'],
 [8100,-5030,549],[8520,-4060,590],[8340,-3510,608],[8930,-3780,631],[9390,-3100,666],[9800,-3470,691],[10200,-2600,722],[10030,-2090,735],[10700,-2320,759],[10980,-1450,718],[11500,-960,660,'Cómpeta'],
 [11140,-350,694],[10460,-640,732],[10050,100,775],[9350,-280,742],[8840,470,702],[8570,-210,661],[8000,370,622],[7710,-310,566],[7300,170,519],[6940,-610,471],[6360,-150,423],[6100,-730,383],[5630,-310,341],[4960,-880,295],[4720,-190,250],[4140,-630,208],[3590,-200,174]
 ]:[
 [-940,880,12,'El Peñoncillo'],[-790,1750,9],[-880,2510,32],[-580,3080,45],[-720,3570,28],[-460,4250,17],[-400,5010,9],[-170,5890,12],[-240,6840,18],[-140,7310,23,'Nerja'],
 [-110,7350,23],[-75,7340,23],[-64,7300,23],[-89,7268,23],[125,6850,38],[810,6770,68],[1550,6510,112],[2160,6770,154],[2680,6410,193],[3380,6560,242],[3910,6140,287],[4570,6350,332,'Frigiliana'],
 [5040,5820,372],[4780,5380,405],[5310,5050,445],[4900,4700,476],[5530,4210,515],[5200,3820,532],[5450,3280,499],[4920,3460,455],[4610,2900,411],[4060,3250,368],[4230,2480,327],[3660,2740,291],[3860,1960,251],[3280,2110,218],[3520,1430,197],[3160,1040,164]
 ]),[2750,360,143,'Torrox Pueblo'],[2130,90,116],[1670,360,94],[950,60,74],[440,-120,63]];
 let length=0,prev;
 const line=[],marks=[];
 for(let i=0;i<path.length;i++){
  const [a,b,c,d]=[-1,0,1,2].map(k=>path[(i+k+path.length)%path.length]);
  const count=Math.ceil(Math.hypot(c[0]-b[0],c[1]-b[1]));
  for(let j=0;j<count;j++){
   const t=j/count;
   const p=[0,1].map(k=>b[k]+.5*t*(c[k]-a[k]+t*(2*a[k]-5*b[k]+4*c[k]-d[k]+t*(3*(b[k]-c[k])+d[k]-a[k]))));
   if(prev)length+=Math.hypot(p[0]-prev[0],p[1]-prev[1]);
   if(!j){if(b[3])marks.push([Math.round(length),b[3]]);line.push([length,b[2]])}
   p[2]=length;prev=p;
   (line.points??=[]).push(p);
  }
 }
 length+=Math.hypot(...prev.slice(0,2));
 line.push([length,52]);line.points.push([0,0,length]);
 const m=Math.round(length/10)*10,xy=[],z=[];
 let h=0,peak=0,k=1,u=1;
 for(let s=0;s<=m;s+=2){
  const q=s*length/m;
  while(k<line.length-1&&line[k][0]<q)k++;
  const [l,y]=line[k-1],[r,v]=line[k];
  const height=y+(v-y)*(q-l)/(r-l);
  if(s){const rise=height-z.at(-1);h+=Math.max(0,rise);peak=Math.max(peak,rise/2)}
  z.push(+height.toFixed(4));
  if(s%10===0){
   const ps=line.points;
   while(u<ps.length-1&&ps[u][2]<q)u++;
   const a=ps[u-1],b=ps[u];
   xy.push([0,1].map(i=>+(a[i]+(b[i]-a[i])*(q-a[2])/(b[2]-a[2])).toFixed(2)));
  }
 }
 const via=marks.map(x=>x[1]).concat('El Pino').join(' → ');
 return {m,xy,z,h:Math.round(h),peak,marks,loop:true,spain:true,key:west?27:26,id:west?'torrox-competa':'torrox-frigiliana',n:'El Pino · '+coast+' – '+top,shots:[0,1],guide:[via+'. Modellert rundløype. Ny runde starter automatisk.',via+'. Modelled circuit. Laps repeat automatically.']};
}
