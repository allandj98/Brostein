'use strict';
// Run "node atlas.js" after generating network.json. The atlas needs no
// server, web fonts, external map tiles or JavaScript libraries.
const fs = require('node:fs');
const path = require('node:path');
const {deflateSync} = require('node:zlib');
const assert = require('node:assert/strict');
const file = name => path.join(__dirname, name);
const mix = (a,b,t) => a + t*(b-a);
const clamp = t => Math.max(0, Math.min(1,t));
const smooth = t => t*t*(3-2*t);
const round = (n,f=10) => Math.round(n*f)/f;
const dist = (a,b) => Math.hypot(a[0]-b[0],a[1]-b[1]);
const crcTable = Array.from({length:256},(_,v) => {
  for(let i=0;i<8;i++) v = (v>>>1) ^ (v&1 ? 0xedb88320 : 0);
  return v;
});
function png(width,height,image) {
  function chunk(tag,bytes) {
    const data=Buffer.alloc(12+bytes.length);
    data.writeUInt32BE(bytes.length); data.write(tag,4,4,'ascii'); bytes.copy(data,8);
    let v=0xffffffff;
    for(let i=4;i<8+bytes.length;i++) v=(v>>>8)^crcTable[(v^data[i])&255];
    data.writeUInt32BE((~v)>>>0,8+bytes.length);
    return data;
  }
  const header=Buffer.alloc(13);
  header.writeUInt32BE(width); header.writeUInt32BE(height,4); header[8]=8; header[9]=2;
  const scan=Buffer.alloc(height*(1+3*width));
  for(let y=0;y<height;y++){
    const row=y*(1+3*width);
    scan[row]=1;
    for(let j=0;j<3*width;j++){
      const k=y*3*width+j;
      scan[row+1+j]=image[k]-(j<3?0:image[k-3]);
    }
  }
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),
    chunk('IDAT',deflateSync(scan,{level:9})),chunk('IEND',Buffer.alloc(0))]);
}
// Signed distance to shoreline. Scanline fill supports concave inlets,
// and two chamfer sweeps keep the cost independent of coastline complexity.
function shore(coast,n,l,t,step) {
  const d = new Float32Array(n*n).fill(n*2);
  const inside = new Uint8Array(n*n);
  const rows = Array.from({length:n},()=>[]);
  coast.forEach(([east,south],i)=>{
    const next=coast[(i+1)%coast.length];
    const x=(east-l)/step,y=(south-t)/step,xx=(next[0]-l)/step,yy=(next[1]-t)/step;
    const m=Math.ceil(2*Math.max(Math.abs(xx-x),Math.abs(yy-y)));
    for(let j=0;j<m;j++){
      const fx=mix(x,xx,j/m),fy=mix(y,yy,j/m),u=Math.round(fx),v=Math.round(fy),k=v*n+u;
      d[k]=Math.min(d[k],Math.hypot(fx-u,fy-v));
    }
    for(let j=Math.ceil(Math.min(y,yy));j<Math.max(y,yy);j++)
      rows[j].push(mix(x,xx,(j-y)/(yy-y)));
  });
  rows.forEach((xs,i)=>{
    xs.sort((a,b)=>a-b);
    for(let j=0;j<xs.length;j+=2)
      inside.fill(1,i*n+Math.ceil(xs[j]),i*n+Math.ceil(xs[j+1]));
  });
  for(let s of [1,-1])
    for(let k=s>0?n+1:n*n-n-2;k>=n+1 && k<n*n-n-1;k+=s){
      d[k]=Math.min(d[k],d[k-s]+1,d[k-s*n]+1,d[k-s*n-s]+Math.SQRT2,d[k-s*n+s]+Math.SQRT2);
    }
  for(let k=0;k<d.length;k++) d[k]*=(inside[k]?step:-step);
  return d;
}
function sample(field,n,x,y) {
  const i=Math.floor(x),j=Math.floor(y),k=j*n+i;
  return mix(mix(field[k],field[k+1],x-i),mix(field[k+n],field[k+n+1],x-i),y-j);
}
// Interpolate a cartographic relief through the actual road elevations.
// Tunnel samples are underground and deliberately do not pin the surface.
function elevation(net,n,l,t,step) {
  const distance=shore(net.coast,n,l,t,step);
  const z=new Float32Array(n*n),sum=new Float32Array(n*n),weight=new Float32Array(n*n);
  net.edges.forEach(({points,tunnels})=>{
    for(let i=0;i<points.length;i+=4){
      if((tunnels||[]).some(([a,b])=>2*i>a&&2*i<b))continue;
      const [x,y,h]=points[i],k=Math.round((y-t)/step)*n+Math.round((x-l)/step);
      sum[k]+=h; weight[k]++;
    }
  });
  for(let k=0;k<z.length;k++){
    if(distance[k]<=0) continue;
    const r=Math.hypot(l+(k%n)*step,t+Math.floor(k/n)*step);
    z[k]=weight[k]?sum[k]/weight[k]:2200*clamp(1-r/12400)**1.92;
  }
  for(let it=0;it<125;it++){
    for(let k=n+1;k<z.length-n-1;k++){
      if(distance[k]<=0 || weight[k]) continue;
      z[k]+=1.79*((z[k-1]+z[k+1]+z[k+n]+z[k-n])*.25-z[k]);
    }
  }
  // Soften grid aliasing around the road constraints.
  for(let i=0;i<3;i++){
    const p=z.slice();
    for(let k=n+1;k<z.length-n-1;k++)
      z[k]=(p[k-1]+p[k+1]+p[k-n]+p[k+n]+p[k]*2)/6;
  }
  return z;
}
function random(i,j){
  let k=Math.imul(i,374761393)+Math.imul(j,668265263);
  k=Math.imul(k^(k>>>13),1274126177);
  return ((k^(k>>>16))>>>0)/2147483648-1;
}
function noise(x,y) {
  const i=Math.floor(x),j=Math.floor(y),u=smooth(x-i),v=smooth(y-j);
  return mix(mix(random(i,j),random(i+1,j),u),mix(random(i,j+1),random(i+1,j+1),u),v);
}
function ridges(x,y) {
  let sum=0,amp=1;
  for(let i=0;i<7;i++){
    const v=noise(x,y);
    sum+=amp*(.38-Math.abs(v));
    [x,y]=[1.62*x-1.3*y+13,1.3*x+1.62*y+7]; amp*=.53;
  }
  return sum;
}
const landPalette=[
  [0,191,186,129],[20,137,162,99],[90,96,144,91],[270,54,115,85],
  [520,63,118,84],[850,118,136,86],[1120,161,140,96],[1450,155,124,91],
  [1730,143,129,115],[1930,189,181,159],[2060,228,230,219],[2200,248,251,252]
];
const seaPalette=[[0,163,223,202],[120,53,165,169],[400,24,119,145],[1100,12,77,106],
  [2500,10,53,78],[5300,8,38,57]];
function paint(rgb,k,palette,h,shade,light=0) {
  let i=1;
  while(i<palette.length-1 && h>palette[i][0])i++;
  const a=palette[i-1],b=palette[i],f=clamp((h-a[0])/(b[0]-a[0]));
  for(let c=0;c<3;c++) rgb[3*k+c]=mix(a[c+1],b[c+1],f)*shade+light;
}
function relief(net) {
  const n=1537,m=257;
  const xs=net.coast.map(p=>p[0]),ys=net.coast.map(p=>p[1]);
  const x=Math.min(...xs),y=Math.min(...ys),w=Math.max(...xs)-x,h=Math.max(...ys)-y;
  const size=Math.max(w,h)+12200,step=size/(n-1),l=x+(w-size)/2,t=y+(h-size)/2;
  const base=elevation(net,m,l,t,size/(m-1)),d=shore(net.coast,n,l,t,step);
  const z=new Float32Array(n*n),rgb=new Uint8ClampedArray(n*n*3);
  for(let j=0;j<n;j++) for(let i=0;i<n;i++){
    const k=j*n+i;
    if(d[k]<=0){
      const band=clamp(1+d[k]/5100);
      const depth=-d[k]*(1+.2*noise(i/103,j/103)+.09*noise(i/40,j/40));
      let line=0;
      for(const delta of [160,420,780,1300,2000,3000,4200])
        line+=Math.max(0,1-Math.abs(-d[k]-delta)/step);
      paint(rgb,k,seaPalette,depth,1+band*.045*noise(i/7,j/7),band*(line*12+3*random(i,j)));
      continue;
    }
    const u=(l+i*step)/2100,v=(t+j*step)/2100;
    const a=sample(base,m,i/6,j/6);
    const fx=u+.46*noise(u*.8,v*.8)+.11*noise(u*3,v*3);
    const fy=v+.41*noise(u*.7+7,v*.7)+.09*noise(u*4,v*4);
    const amplitude=(55+Math.min(195,a*.38))*smooth(clamp(d[k]/400))*clamp((2200-a)/260);
    z[k]=Math.max(1,a+amplitude*ridges(fx,fy));
  }
  for(let k=n+1;k<z.length-n-1;k++){
    if(d[k]<=0)continue;
    const dx=(z[k+1]-z[k-1])/(step*2),dy=(z[k+n]-z[k-n])/(step*2);
    const hill=(.66+.61*dx+.49*dy)/Math.sqrt(1+dx*dx+dy*dy);
    const tint=noise(k%n/13,Math.floor(k/n)/13)*.054;
    const shade=Math.max(.42,.54+.68*hill+tint);
    const contour=Math.abs(z[k]-Math.round(z[k]/120)*120) < Math.min(6,12*Math.hypot(dx,dy));
    const grain=random(k%n,Math.floor(k/n))*6;
    paint(rgb,k,landPalette,z[k],shade,(contour?-14:0)+grain);
    if(d[k]<step*.8) paint(rgb,k,landPalette,0,1.23,16);
  }
  return {image:png(n,n,rgb),bounds:{l,t,size,x,y,w,h}};
}
function build(net) {
  const {nodes,coast,edges,routes}=net;
  assert(nodes.length && edges.length && routes.length && coast.length);
  // Retain all junctions, original distances, bends and tunnel boundaries.
  // 10 m spacing keeps high-resolution curves and profiles inexpensive.
  const roads=edges.map(({a,b,name,points,tunnels=[]})=>{
    const samples=[];let gain=0,loss=0;
    assert(nodes[a]&&nodes[b]&&points.length>1);
    for(let i=0;i<points.length;i++){
      const [x,y,z]=points[i];
      assert(Number.isFinite(x+y+z));
      if(i>0){
        const dz=z-points[i-1][2];
        if(dz>0) gain+=dz; else loss-=dz;
      }
      if(i%5===0 || i===points.length-1) samples.push([round(x),round(y),round(z,100),i*2]);
    }
    assert(dist(points[0],[nodes[a].x,nodes[a].y])<3 && dist(points.at(-1),[nodes[b].x,nodes[b].y])<3);
    // Use the same 16 m bearings as FSolernaGraph::Options in Unreal.
    const bearing=(p,q)=>[Math.round(q[0]*1000)-Math.round(p[0]*1000),Math.round(q[1]*1000)-Math.round(p[1]*1000)];
    const bearings=[bearing(points[0],points[8]),bearing(points.at(-1),points.at(-9))];
    return {a,b,name,tunnels,bearings,length:(points.length-1)*2,gain:round(gain,100),loss:round(loss,100),samples};
  });
  for(const route of routes){
    let prev=-1,total=0;
    for(const id of route.path){
      const e=roads[Math.abs(id)-1];
      assert(e && (prev===-1||prev===(id>0?e.a:e.b)),route.title+' er ikke sammenhengende');
      prev=id>0?e.b:e.a; total+=e.length;
    }
    if(route.id!==11)assert(Math.abs(route.length-total)<3,route.title+' har feil lengde');
  }
  const {image,bounds}=relief(net);
  fs.writeFileSync(file('atlas.png'),image);
  fs.writeFileSync(file('atlas-bounds.json'),JSON.stringify(bounds));
  const data={nodes,edges:roads,routes,bounds};
  const script=fs.readFileSync(file('atlas.html.in'),'utf8')
    .replace('/*NETWORK*/null',()=>JSON.stringify(data).replaceAll('<','\\u003c'))
    .replace('/*RELIEF*/',()=>image.toString('base64'));
  new Function(script.split('<script>')[1].split('</script>')[0]);
  fs.writeFileSync(file('Solerna-Island.html'),script);
  console.log('Solerna-Island.html',Buffer.byteLength(script),'bytes,',nodes.length,'junctions,',roads.length,'roads,',routes.length,'choices');
}
if(require.main===module) build(JSON.parse(fs.readFileSync(file('network.json'),'utf8')));
module.exports={build,relief};
