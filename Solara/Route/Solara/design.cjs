// Solara road book. All lengths in metres. Local X is inland along the
// coastline, Y points seaward and Z is height above the sea. No GPS data.
'use strict';
const {sin,cos,PI,min,max,tanh,abs,round,pow} = Math;
const plans = [
  {name:'Cala Rosa',      gain:100, wave:4900, bay:720},
  {name:'Costa Clara',    gain:160, wave:3950, bay:1050},
  {name:'Mar de Luz',     gain:220, wave:4480, bay:870},

  // Elevations at crests and valley floors. Heights are normalized later.
  // Short rollers by the river and a double rise before the return to vines.
  {name:"Val d'Or", gain:620, base:90, peaks:[
    0,18,4,60,11,38,19,86,35,60,45,125,39,87,0,24,15,64,40,136,88,159,18,70,0]},
  // Seven major ridges, a short saddle, and a last low rise to the village.
  {name:'Siete Lomas', gain:1020, base:103, peaks:[
    0,96,17,169,79,205,33,58,24,180,80,112,86,228,20,138,0,166,0,28,10]},
  // A long staircase into the high country and a final descent to the valley.
  {name:'Sierra Verde', gain:1500, base:75, peaks:[
    0,50,0,99,12,206,134,239,61,102,19,160,64,210,110,192,154,275,18,127,59,224,78,263,80,101,0]},

  // Valley approach, a wooded ramp and two groups of hairpins.
  // Apex locations are fractions of total road length in per mille.
  {name:"Col d'Auriel", gain:1000, base:82, turns:[
    618,654,703,728,756,783,838,886,914,948,975]},
  // Three distinct faces with longer exposed traverses between them.
  {name:'Alto del Aguila', gain:2000, base:170, turns:[
    296,325,367,421,456,479,506,559,608,641,664,689,741,810,846,878,903,931,968]},
  // An unbroken HC climb. At 220 W, the potential energy alone accounts
  // for ~227 minutes. This profile eases at the bends but has no descents.
  {name:'Pic de Solara', gain:3000, base:280, turns:[
    36,71,115,146,174,201,247,293,331,351,374,402,464,505,541,
    567,588,617,646,694,750,778,813,833,857,885,919,948,978]},
].map((p,i)=>({...p,id:i+1,hours:2+i%3,group:['coast','hills','alpine'][Math.floor(i/3)]}));

function smooth(t) {
  t=min(1,max(0,t));
  return t*t*(3-2*t);
}

function noise(seed) {
  // Smooth, seeded changes of heading. Different wavelengths describe
  // headlands, coves, and the short changes of direction between them.
  let a = Array.from({length:4096},()=>{
    seed=Math.imul(seed,1664525)+1013904223|0;
    return seed/2147483648;
  });
  return (x,w,i)=>{
    const t=x/w,k=Math.floor(t);
    return a[i+k]+(a[i+k+1]-a[i+k])*smooth(t-k);
  };
}

function design(p,lengthM) {
  const end=lengthM/2, N=noise(p.id*3100081);
  const x=new Float64Array(end+1),y=x.slice(),z=x.slice();
  let xmin=0,xmax=0,ymin=0,ymax=0;
  const hairpinsM=(p.turns||[]).map(u=>round(u*end/1000)*2);
  let hills;
  if(p.group==='hills') {
    let b=0;
    hills=p.peaks.slice(1).map((v,i)=>{
      const a=b, dz=v-p.peaks[i];
      b+=(14+pow(abs(dz),.87))*(1+.18*sin(14.9*i+p.id));
      return {a,b,start:p.peaks[i],dz};
    });
    for (const h of hills) {
      h.a=round(h.a*end/b);
      h.b=round(h.b*end/b);
    }
  }
  let j=0;
  for(let i=1;i<=end;i++) {
    const s=2*i-1,t=s/lengthM;
    let angle;
    if(p.group==='alpine') {
      // Ride along a contour, turn into the hill on a gradual transition
      // then come back on the next terrace. Strictly decreasing Y ensures
      // that two branches never cross even on the tightest succession.
      const valley=p.id===7 ? 1-smooth((t-.48)/.12) :
                   p.id===8 ? 1-smooth((t-.13)/.14) : 0;
      const apex=hairpinsM[j]??Infinity;
      const width=224+93*(.5+.5*sin(19.7*j+p.id*2.15));
      const q=smooth(.5+(s-apex)/width);
      const bend=(j%2===0 ? q : 1-q);
      const arc=sin(PI*q);
      const bearing=.035+.37*(1+tanh(1.7*N(s,580,90)+1.05*N(s,182,401)+
        .32*N(s,92,962)-.9+valley*.69));
      const drift=bearing*(1-arc)+.09*arc;
      angle=-(drift+(PI-2*drift)*bend);
      // Shelves below steep ramps, a reduced grade at the apex, relief
      // near the finish. Integrate the positive grade, then match gain.
      const envelope=p.id===7 ? .026+.47*smooth((t-.44)/.17)+.53*smooth((t-.545)/.10)
        : p.id===8 ? .078+.73*smooth((t-.125)/.17)+.24*smooth((t-.31)/.17)
        : .86+.14*smooth(t/.08);
      const undulation=1+.152*N(s,1280,0)+.139*N(s,340,814)+.08*N(s,110,1620)
        +.049*sin(s*.037+p.id);
      const rise=envelope*undulation*(1-.23*arc)*(1-.62*smooth((t-.991)/.009));
      z[i]=z[i-1]+rise;
      if(q===1) ++j;
    } else {
      const shore=p.group==='coast';
      const shape=.85*N(s,shore?p.bay:552,0)+.46*N(s,shore?350:215,360)+
        .145*N(s,shore?135:90,1180)+.38*sin(2*PI*t*(4+p.id*.89)-p.id);
      angle=(shore?1.025:1.195)*tanh(shape);
      if(shore) {
        // Low approaches over dunes, beaches and waterfronts.
        z[i]=sin(2*PI*i*2/p.wave)+.7*N(i*2,1382,543)+.37*N(i*2,594,1332)+
             .14*N(i*2,327,2010);
      } else {
        while(i>hills[j].b) ++j;
        const h=hills[j], u=(i-h.a)/(h.b-h.a);
        const v=u+.032*sin(2*PI*u)*sin(j*3.7+p.id)+.018*sin(4*PI*u)*cos(j*2.13);
        z[i]=h.start+h.dz*smooth(v);
      }
    }
    x[i]=x[i-1]+2*cos(angle);
    y[i]=y[i-1]+2*sin(angle);
    xmin=min(xmin,x[i]); xmax=max(xmax,x[i]);
    ymin=min(ymin,y[i]); ymax=max(ymax,y[i]);
  }
  if(p.group==='coast') z[0]=.7*N(0,1382,543)+.37*N(0,594,1332)+.14*N(0,327,2010);
  let rise=0,lo=z[0];
  for(let i=1;i<=end;i++) {
    rise+=max(0,z[i]-z[i-1]);
    lo=min(lo,z[i]);
  }
  for(let i=0;i<=end;i++) {
    x[i]-=(xmax+xmin)/2;
    y[i]-=(ymax+ymin)/2;
    z[i]=(p.base||4)+(z[i]-lo)*p.gain/rise;
  }
  return {x,y,z,hairpinsM};
}

module.exports={plans,design};
