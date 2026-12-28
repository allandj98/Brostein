import { readFileSync } from 'node:fs'
import { gunzipSync } from 'node:zlib'
import { test } from 'node:test'
import assert from 'node:assert/strict'

const csv = name => readFileSync(new URL(name,import.meta.url),'utf8').trim().split(/\r?\n/).map(row=>row.split(','))
const course=csv('../../Content/DrivData/kopparen.csv').map(row=>row.map(Number))
const road=course.slice(100)
const gps=csv('Kopparen-GPS.csv').slice(1)
const end=2*(road.length-1)
const at=d=>.5*(road[Math.floor(d/2)][2]+road[Math.ceil(d/2)][2])
test('Kopparen. GPS and gameplay use the same two-metre road and slope window',()=>{
    assert.equal(gps.length,road.length)
    assert.equal(end,9528)
    let metres=0,up=0,down=0
    for(const [i,[x,y,z]] of road.entries()){
        const [station,lat,lon,height,percent,surface]=gps[i]
        const s=i*2, a=Math.max(0,s-9), b=Math.min(end,s+9)
        assert.equal(+station,s)
        assert(+lat>63.762 && +lat<63.807 && +lon>9.72 && +lon<9.814)
        assert.equal(+height,z)
        assert(Math.abs(+percent-100*(at(b)-at(a))/(b-a))<.00051)
        assert.equal(surface,s<4472?'asfalt':'grus')
        if(!i)continue
        const [u,v,h]=road[i-1]
        assert(Math.abs(Math.hypot(x-u,y-v)-2)<.02)
        assert(Math.abs(z-h)<.4)
        up+=Math.max(0,z-h)
        down+=Math.max(0,h-z)
        metres+=Math.hypot(x-u,y-v,z-h)
    }
    assert.equal(Math.round(metres),9559)
    assert.equal(Math.round(up),518)
    assert.equal(Math.round(down),45)
})
test('Kopparen. No folded cross sections through bends, including both road edges',()=>{
    const road=course
    // The widest deck fits throughout, even before the taper to the access road.
    let previous
    for(const [i,[x,y]] of road.entries()){
        const [a,b]=road[Math.max(0,i-1)], [c,d]=road[Math.min(i+1,road.length-1)]
        const tx=c-a,ty=d-b, scale=3.5/Math.hypot(tx,ty)
        const row=[-1,1].map(sign=>[x-sign*ty*scale,y+sign*tx*scale])
        if(previous)for(let j=0;j<2;j++){
            const dx=row[j][0]-previous[j][0],dy=row[j][1]-previous[j][1]
            assert(dx*tx+dy*ty>0,'Fold at '+2*i+' m')
        }
        previous=row
    }
})

test('Kopparen. Indoor straight, south gate, bridge, smooth return to the mapped route',()=>{
    assert.equal(course.length,4865)
    const [tx,ty]=road[1], len=Math.hypot(tx,ty)
    const hall=([x,y])=>[(tx*x+ty*y)/len-10,(tx*y-ty*x)/len-69]
    for(let i=0;i<101;i++){
        const [x,y,h]=course[i], [a,b,z]=course[i+1], [u,v]=hall(course[i])
        assert(Math.abs(Math.hypot(a-x,b-y)-2)<.02)
        assert(Math.abs(h-z)<.04)
        if(i<=55)assert(Math.abs(v+33)<.01 && h===8.54)
        if(i===59 || i===60)assert(Math.abs(u+64)<2.5)
        if(i>=62 && i<=69)assert(Math.abs(u+64)<.01 && v< -41 && v> -56)
        if(i>0){
            const [p,q]=course[i-1]
            const angle=Math.acos(Math.min(1,((x-p)*(a-x)+(y-q)*(b-y))/(Math.hypot(x-p,y-q)*Math.hypot(a-x,b-y))))
            assert(angle<.251)
            if(i===100)assert(angle<.001 && Math.abs(2*h-z-course[i-1][2])<.001)
        }
    }
})

test('Kopparen. Terrain mesh and the pedestrian underpass use the course origin',()=>{
    const mesh=gunzipSync(readFileSync(new URL('../../Content/DrivData/kopparen-land.bin.gz',import.meta.url)))
    const [tag,points,faces,lots,trees]=[0,4,8,12,16].map(k=>mesh.readUInt32LE(k))
    assert.equal(tag,0x314e5346)
    assert.equal(mesh.length,20+points*20+faces*12+lots*36+trees*24)
    assert(points>100000 && faces>=points && faces<697000 && lots>180 && trees>3000)
    const [tx,ty]=road[1], len=Math.hypot(tx,ty)
    let below=0, behind=0, ice=0, shore=0, islands=0, inlets=0, crest=0
    for(let i=0;i<points;i++){
        const k=20+20*i, x=mesh.readFloatLE(k), y=mesh.readFloatLE(k+4), h=mesh.readFloatLE(k+8)
        const u=(tx*x+ty*y)/len-10,v=(tx*y-ty*x)/len-69
        assert(Number.isFinite(x+y+h) && h>=-3 && h<900)
        const metres=mesh.readFloatLE(k+12),station=mesh.readFloatLE(k+16)
        assert(metres>=0 && metres<60000 && station<=9528)
        if(station<0)assert(h<0)
        if(y< -9500 && y> -19000 && x<4000 && x> -15000){
            if(h>4)islands++
            if(station< -30)inlets++
        }
        if(station>=8820 && metres<15)crest++
        if(Math.abs(u+64)<2 && Math.abs(v+48.5)<2){assert(h<5);below++}
        if(Math.abs(u+64)<12 && v< -136 && v> -210){assert(h>18);behind++}
        if(Math.abs(u)<92 && Math.abs(v)<36){assert(h<8.4);ice++}
        if(x< -900 && x> -2400 && y> -700 && y< -100 && h<0)shore++
    }
    assert(islands>800 && inlets>4000 && crest>12000)
    assert(below>4 && behind>4 && ice>5000 && shore>30)
    for(let i=0;i<faces*3;i++)assert(mesh.readUInt32LE(20+20*points+4*i)<points)
})
