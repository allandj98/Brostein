'use strict';
// Run after atlas.js. A small DOM/canvas stand-in checks data, control flow
// and finite geometry without depending on a browser or network access.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const html=fs.readFileSync(path.join(__dirname,'Solerna-Island.html'),'utf8');
assert(!html.includes('/*NETWORK*/')&&!html.includes('/*RELIEF*/'));
const script=html.split('<script>')[1].split('</script>')[0];
const nodesById=new Map();
const ctx=new Proxy({
  measureText:value=>({width:value.length*7}),
  createLinearGradient:()=>({addColorStop(){}}),
},{get(o,k){
  if(k in o)return o[k];
  return (...args)=>{for(const v of args)if(typeof v==='number'&&!Number.isFinite(v))throw Error('Non-finite geometry in '+k)};
}});
let width=1350;
class Element {
  constructor(id){this.children=[];this.style={};this.id=id}
  set id(id){this.name=id;if(id)nodesById.set(id,this)}
  add(e){this.children.push(e)}
  append(e){this.children.push(e)}
  prepend(e){this.children.unshift(e)}
  replaceChildren(){this.children=[]}
  getContext(){return ctx}
  getBoundingClientRect(){return {left:0,top:0,width:width>820?width-300:width,height:this.name==='profile'?127:width>820?570:385}}
  setAttribute(key,v){this[key]=v}
  addEventListener(){}
  insertAdjacentHTML(){}
  set src(v){assert(v.startsWith('data:image/png;base64,iVBOR'))}
}
for(const [,id] of html.matchAll(/ id="([^"]+)"/g))new Element(id);
const document={getElementById:id=>nodesById.get(id),createElement:()=>new Element(),addEventListener:(name,handler)=>{document[name]=handler}};
class Observer{observe(){}}
const run=new Function('document','Image','ResizeObserver','Option','cancelAnimationFrame','requestAnimationFrame','assert','setWidth',
  'let innerWidth=1350,devicePixelRatio=1;\n'+script+`
  assert.equal(selected.id,12);
  assert.equal(track.length,79998);
  for(const r of presets){
    choose(r);assert.equal(track.length,r.length);
    assert(Math.abs(track.gain-r.ascent)<.6);
    for(const stop of track.stops){
      const p=at(stop.m),n=nodes[stop.node];assert(Math.hypot(p.x-n.x,p.y-n.y,p.z-n.z)<.12);
    }
    for(const [a,b] of track.tunnels)assert(a>=0&&a<b&&b<=track.length);
    position(track.length/2);profile.onkeydown({key:'End',preventDefault(){}});
    assert.equal(current,track.length);
    if(r.id===13||r.id===16)assert.equal(at(current).z,2200);
    $('play').onclick();assert.equal(current,0);assert(playing);stop();
  }
  for(innerWidth of [390,768,1366,1920]){
    setWidth(innerWidth);resize();choose(free);
    assert.equal(here(),0);
    assert.deepEqual(choices().sort((a,b)=>a-b),[-16,1,17]);
    const r=presets.find(r=>r.id===13);
    for(const id of r.path){
      assert(choices().includes(id));
      const sample=edge(id).samples[Math.floor(edge(id).samples.length/2)];
      const hit=nearest(X(sample[0]),Y(sample[1]));assert.equal(hit?.id,id);
      next(id);assert.equal(here(),to(id));assert(choices().includes(-id));
    }
    assert.equal(here(),summit);assert.equal(track.length,r.length);
    assert.equal(at(track.length).z,2200);
    next(-steps.at(-1));$('undo').onclick();assert.equal(here(),summit);
    $('plus').onclick();assert(zoom>1);$('fit').onclick();assert.equal(zoom,1);
    $('reset').onclick();assert.equal(track.length,0);assert.equal(steps.length,0);
    $('start').onchange({target:{value:'8'}});assert.equal(here(),8);
    $('start').onchange({target:{value:'0'}});
    const key=key=>document.keydown({key,target:{tagName:'BODY'},preventDefault(){}});
    const firstOption=choices()[0];key('1');assert.equal(steps[0],firstOption);
    key('U');assert.equal(here(),0);$('reset').onclick();
  }
  console.log('Atlas OK:',presets.length,'presets, both summit routes, map picking, undo, reverse, zoom, start selection, playback, 4 viewport sizes');
  `);
run(document,Element,Observer,Element,()=>{},()=>1,assert,n=>{width=n});
