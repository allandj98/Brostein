// DRIV's Nordic roadside grasses. The three islands keep independent seeds
// so a change here cannot alter trees, flowering plants or route placement.
// Run node meadow.cjs from Art, or run the full canopy.cjs generator.
const fs = require('fs'), path = require('path');
const file = path.join(__dirname, 'T_DrivCanopy.tga');
const pixels = fs.readFileSync(file);
const {sin, cos, min, max, hypot, abs, ceil, floor, round} = Math;
if (pixels.length !== 18 + 2048*2048*4 || pixels[17] !== 40) throw Error('Expected BGRA top-down atlas');

function grass(tile, seed, base, groups, wind) {
  const rand = () => (seed = (Math.imul(seed,1664525)+1013904223)>>>0) / 4294967296;
  const hash = () => 2*rand()-1;
  const idx = (x,y) => 18 + 4*(2048*(y+1024)+tile*512+x);
  for (let y=0;y<512;y++) for(let x=0;x<512;x++) {
    const i=idx(x,y);
    // Colour dilation prevents a fringe on distant masked mip levels.
    for(let k=0;k<3;k++) pixels[i+k] = base[2-k]*.86;
    pixels[i+3] = 0;
  }
  function point(x,y,r,rgb,light) {
    for(let py=max(10,floor(y-r));py<=min(501,ceil(y+r));py++)
      for(let px=max(10,floor(x-r));px<=min(501,ceil(x+r));px++) {
        const a=min(1, r+.5-hypot(px-x,py-y));
        if(a<=0) continue;
        const i=idx(px,py), under=pixels[i+3]*(1-a)/255;
        for(let k=0;k<3;k++) pixels[i+k] = round((a*min(245,rgb[2-k]*light)+under*pixels[i+k])/(a+under));
        pixels[i+3]=round(255*(a+under));
      }
  }
  // A grass crown grows from several root points, each sending out a
  // fountain of leaves. Sparse outer roots break up the cut at ground level.
  const clumps=[];
  for(let j=0;j<groups;j++) {
    const u=(j+.23+.52*rand())/groups;
    const strength=(.74+.25*rand())*(1.-.69*Math.pow(abs(2*u-1),2.1));
    clumps.push([67+376*u,506-rand()*26,strength,hash()*47,rand()]);
  }
  clumps.sort((a,b)=>a[4]-b[4]);
  for(const [root,bottom,strength,lean,front] of clumps){
    const n=floor(14+strength*20);
    for(let i=0;i<n;i++) {
      const seedHead=(i===0 && (rand()<(tile===2?.47:tile===0?.18:.035)));
      const x=root+hash()*9,y=bottom+hash()*6;
      const height=min(403,strength*(seedHead?449:121+rand()**1.6*300));
      const arch=hash();
      const width=seedHead?1.45:.98+rand()*1.48;
      const drift=(wind+lean+106*arch)*height/314;
      const bend=(33*hash()+arch*102)*(height/300);
      const dry=rand()<(tile===2?.43:.075);
      const rgb=dry?[186,162,101]:base;
      const exposure=(.81+rand()*.35)*(.86+.21*front);
      const count=ceil((height+abs(drift)+abs(bend))/.96);
      let a=x,b=y;
      for(let j=0;j<=count;j++){
        const t=j/count;
        a=x+t*(.6*drift+t*(.4*drift+(seedHead?0:bend)));
        b=y-height*t+(seedHead?0:.27*height*t*t*t*abs(arch));
        const radius=width*(seedHead?1.-.3*t:1.-.84*t*t);
        point(a,b,radius,rgb,exposure*(.55+.66*t));
      }
      if(seedHead)for(let k=0;k<10;k++){
        const f=(k+hash()*.27)/10,side=k%2?1:-1;
        for(let j=0;j<11;j++)
          point(a+drift*.115*f+j*side*.48*(1.-f*.65),b-40*f-j*.87,1.2,[207,181,126],.79+.39*f);
      }
    }
  }
}
grass(0,61519,[123,148,78],11,26);
grass(1,73983,[145,157,79],13,-8);
grass(2,14119,[163,152,90],10,46);
fs.writeFileSync(file,pixels);

