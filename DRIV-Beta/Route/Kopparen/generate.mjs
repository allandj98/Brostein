import { readFileSync, writeFileSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
import assert from 'node:assert/strict'
const path = name => fileURLToPath(new URL(name, import.meta.url))
const read = name => readFileSync(path(name), 'utf8').trim().split(/\r?\n/).slice(1)
const verify = process.argv.includes('--check')
function write(name,lines) {
    const content=lines.join('\n')+'\n'
    if(verify) assert(readFileSync(path(name),'utf8').replaceAll('\r\n','\n')===content,'Stale export: '+name)
    else writeFileSync(path(name),content)
}

// Inverse Transverse Mercator for ETRS89 / UTM 33N, GRS80. Preserve the
// original NVDB grid for height sampling. Output lat/lon in decimal degrees.
function gps(x,y) {
    const a=6378137, f=1/298.257222101, e=f*(2-f), ep=e/(1-e), k=.9996
    const n=f/(2-f), u=y/(k*a*(1-e/4-3*e**2/64-5*e**3/256-175*e**4/16384))
    const p=u+(1.5*n-27*n**3/32)*Math.sin(2*u)+(21*n*n/16-55*n**4/32)*Math.sin(4*u)
        +151*n**3/96*Math.sin(6*u)+1097*n**4/512*Math.sin(8*u)
    const t=Math.tan(p), T=t*t, c=Math.cos(p), C=ep*c*c
    const D=(x-500000)*Math.sqrt(1-e*Math.sin(p)**2)/(k*a)
    const lat=p-(1+C)*t*(D**2/2-(5+3*T+10*C-4*C*C-9*ep)*D**4/24
        +(61+90*T+298*C+45*T*T-252*ep-3*C*C)*D**6/720)
    const lon=(D-(1+2*T+C)*D**3/6+(5-2*C+28*T-3*C*C+8*ep+24*T*T)*D**5/120
        -(61+662*T+1320*T*T+720*T**3)*D**7/5040)/c
    return [lat*180/Math.PI,15+lon*180/Math.PI]
}

const raw=read('nvdb.csv').map(r=>{
    const [x,y,z,id,ref]=r.split(',')
    return {x:+x,y:+y,z:+z,id,ref}
})
assert.equal(raw.length,1343)
function measure(nodes,utm) {
    let s=0
    return nodes.map((q,i)=>{
        const p=nodes[i-1]??q
        // Local UTM scale factor, including the effect of road elevation.
        const scale=utm ? .9996*Math.cosh(((p.x+q.x)*.5-500000)/(.9996*6385000))/(1+(p.z+q.z)*.5/6371000) : 1
        s+=Math.hypot(q.x-p.x,q.y-p.y)/scale
        return {...q,s}
    })
}
function resample(points,count){
    let j=1
    return Array.from({length:count+1},(_,i)=>{
        const s=points.at(-1).s*i/count
        while(j<points.length-1 && points[j].s<s)j++
        const p=points[j-1], q=points[j], f=(s-p.s)/(q.s-p.s)
        return {x:p.x+f*(q.x-p.x),y:p.y+f*(q.y-p.y),z:p.z+f*(q.z-p.z),s}
    })
}
function smooth(points,field,sigma){
    const last=points.length-1
    const value=i=>i<0?2*points[0][field]-points[-i][field]:
        i>last?2*points[last][field]-points[2*last-i][field]:points[i][field]
    return points.map(({s},i)=>{
        const width=sigma(s)
        let total=value(i),weight=1
        for(let k=1;k<=Math.ceil(width*3);k++){
            const w=Math.exp(-.5*(k/width)**2)
            total+=w*(value(i+k)+value(i-k))
            weight+=w*2
        }
        return total/weight
    })
}
const original=measure(raw,true)
const fine=resample(original,Math.round(original.at(-1).s))
const clamp=x=>Math.max(0,Math.min(1,x))
// Avoid spikes at the two junctions, roundabout and upper access road.
// Smooth the steering independently of the vertical profile.
const blend=s=>2.3+2.5*clamp(2-Math.min(...[291,4208,4476,9416].map(k=>Math.abs(s-k)))/20)
const east=smooth(fine,'x',blend),north=smooth(fine,'y',blend)
const line=measure(fine.map((p,i)=>({...p,x:east[i],y:north[i]})),true)
const knots=resample(line,Math.round(line.at(-1).s/2))
const nearest=ref=>{
    const j=raw.findIndex(p=>p.ref.startsWith(ref))-1
    assert(j>0)
    return 2*knots.map(p=>Math.hypot(p.x-raw[j].x,p.y-raw[j].y)).reduce((best,v,i,a)=>v<a[best]?i:best,0)
}
const gravel=nearest('PV1203 '),turn=nearest('KV1204 '),parking=nearest('PV1203 S1D1 m215-')
// Use road elevations at bridges and in town. The upper NVDB link has a
// synthetic constant 13.495% grade, so blend to DTM1 before that link.
const dtm=read('dtm1.csv').map(r=>r.split(',').map(Number))
const samples=knots.map((p,i)=>{
    if(i<3200)return p
    const [s,x,y,z]=dtm[i-3200]
    assert(s===2*i && Math.hypot(p.x-x,p.y-y)<.01 && z>45 && Math.abs(z-p.z)<25)
    return {...p,z:p.z+clamp((s-6400)/40)*(z-p.z)}
})
// 3.5 samples = 7 m standard deviation. Compute grades from the same
// quantised heights that Unreal reads from disk.
const height=smooth(samples,'z',()=>3.5).map(h=>+h.toFixed(4))
const model=knots.map((p,i)=>({...p,z:height[i]}))
const axis=measure(model,true)
const positions=axis.map((p,i)=>{
    const [lat,lon]=gps(p.x,p.y),s=i*2
    // Match the centred grade window in DrivRide.cpp including both ends.
    const h=d=>d%2?(height[(d-1)/2]+height[(d+1)/2])/2:height[d/2]
    const a=Math.max(0,s-9),b=Math.min(s+9,(axis.length-1)*2)
    return [s,lat.toFixed(8),lon.toFixed(8),p.z.toFixed(4),(100*(h(b)-h(a))/(b-a)).toFixed(3),s<gravel?'asfalt':'grus']
})
const local=[]
let up=0,down=0,radius=Infinity,step=0,steep=0,road=0
for(const [i,p] of axis.entries()){
    const prev=axis[i-1]??p, l=Math.hypot(p.x-prev.x,p.y-prev.y),ds=p.s-prev.s,dh=p.z-prev.z
    const [x,y]=local[i-1]??[0,0]
    local.push([x+(p.x-prev.x)*ds/(l||1),y-(p.y-prev.y)*ds/(l||1),p.z])
    up+=Math.max(0,dh);down+=Math.max(0,-dh);road+=Math.hypot(ds,dh)
    if(i>0)step=Math.max(step,Math.abs(ds-2))
    steep=Math.max(steep,Math.abs(dh)*50)
    if(i>=2)radius=Math.min(radius,4/Math.hypot(p.x-2*prev.x+axis[i-2].x,p.y-2*prev.y+axis[i-2].y))
}
const grades=positions.map(p=>+p[4])
const length=positions.at(-1)[0]
console.log({source:raw.length,chords:axis.at(-1).s,grid:original.at(-1).s,n:axis.length,length,road,turn,gravel,parking,up,down,
    max:Math.max(...grades),min:Math.min(...grades),steep,radius,step})
for(const s of [0,294,turn,gravel,parking,2*grades.indexOf(Math.max(...grades)),length])console.log(positions[s/2].join(','))
assert(step<.08&&steep<25&&radius>3.5)
assert.equal(length,9528)
assert.equal(Math.round(up),518)
assert.equal(parking-gravel,216)
assert(Math.abs(Math.max(...grades)-18.85)<.01)
assert(grades.slice(3350,4600).some(g=>g<8) && grades.slice(3350,4600).some(g=>g>16))
assert(Math.abs(positions[0][1]-63.762838)<.00001 && Math.abs(positions[0][2]-9.813528)<.00001)
assert(Math.abs(positions.at(-1)[1]-63.806888)<.00001 && Math.abs(positions.at(-1)[2]-9.737493)<.00001)
// Fictional indoor start. Local X points along the first outdoor tangent,
// Y to its right. Two quarters join the 15 m bridge and a straight runout.
// The final cubic matches both the altitude and the tangent of Langliveien.
const lead=200, first=lead-41-15-(8+13)*Math.PI/2
const tx=local[1][0]/Math.hypot(...local[1].slice(0,2)), ty=local[1][1]/Math.hypot(...local[1].slice(0,2))
function inHall(d){
    const u=d-first, v=u-4*Math.PI, w=v-15, end=w-13*Math.PI/2
    if(u<=0)return [-56-u,-33]
    if(v<=0)return [-56-8*Math.sin(u/8),-41+8*Math.cos(u/8)]
    if(w<=0)return [-64,-41-v]
    if(end<=0)return [-51-13*Math.cos(w/13),-56-13*Math.sin(w/13)]
    return [-51+end,-69]
}
const start=Array.from({length:lead/2},(_,i)=>{
    const [x,y]=inHall(i*2), t=Math.max(0,(i*2-138)/62), h=local[0][2]
    const height=8.54+(h-8.54)*t*t*(3-2*t)+(local[1][2]-h)*31*t*t*(t-1)
    return [tx*(x+10)-ty*(y+69),ty*(x+10)+tx*(y+69),height]
})
const ride=start.concat(local)
const header=readFileSync(path('../../Source/DrivOslo/Kopparen.h'),'utf8')
assert(header.includes('GravelStart = '+(gravel+lead)+'.;') && header.includes('Stations = '+ride.length+';'))
assert(header.includes('TurnOff = '+(turn+lead)+'.;'))
assert(local.every(([x,y,h])=>Number.isFinite(x+y+h) && Math.abs(x)<6000 && Math.abs(y)<6000 && h>=0))
assert(Math.abs(axis.at(-1).s-length)<3 && Math.abs(up-down-(height.at(-1)-height[0]))<1e-5)
write('Kopparen-GPS.csv',['station_m,latitude,longitude,elevation_m,grade_pct,surface',...positions.map(row=>row.join(','))])
write('../../Content/DrivData/kopparen.csv',ride.map(r=>r.map(v=>v.toFixed(4)).join(',')))

if(process.argv[2]==='--gpx'){
    // Optional external track export with the outdoor grade stations only.
    const lines=['<?xml version="1.0" encoding="UTF-8"?>',
        '<gpx version="1.1" creator="DRIV" xmlns="http://www.topografix.com/GPX/1/1">',
        '<metadata><name>Fosenhallen – Botngård – Kopparen</name>',
        '<desc>Bearbeidet for DRIV. Statens vegvesen, NVDB (NLOD 2.0). © Kartverket, DTM1 (CC BY 4.0). Grusskiftet er anslått.</desc></metadata>']
    for(const [d,label] of [[0,'Fosenhallen'],[294,'Botngård'],[turn,'Kottengsveien'],
            [gravel,'Kopparveien – antatt grusstart'],[parking,'Ved parkeringen'],[length,'Kopparen – veienden']]){
        const [,lat,lon,z]=positions[d/2]
        lines.push('<wpt lat="'+lat+'" lon="'+lon+'"><ele>'+z+'</ele><name>'+label+'</name></wpt>')
    }
    lines.push('<trk><name>Fosenhallen – Kopparen</name><type>cycling</type><trkseg>')
    for(const [,lat,lon,z] of positions) lines.push('<trkpt lat="'+lat+'" lon="'+lon+'"><ele>'+z+'</ele></trkpt>')
    lines.push('</trkseg></trk></gpx>')
    writeFileSync(process.argv[3],lines.join('\n')+'\n')
}
