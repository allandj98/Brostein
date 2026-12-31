import assert from 'node:assert/strict';
import test from 'node:test';
import {axarquia} from './axarquia.mjs';

const rides = [0,1,2].map(axarquia);
test('All Axarquía loops close at the campsite with finite, regularly spaced samples',()=>{
 assert.equal(new Set(rides.map(r=>r.key)).size,3);
 for (const r of rides) {
  assert.ok(r.loop && r.spain);
  assert.equal(r.z.length,1+r.m/2);
  assert.equal(r.xy.length,1+r.m/10);
  assert.deepEqual(r.xy[0],r.xy.at(-1));
  assert.equal(r.z[0],r.z.at(-1));
  assert.equal(r.z[0],52);
  for(let i=1;i<r.xy.length;i++){
   const [x,y]=r.xy[i],[a,b]=r.xy[i-1];
   assert.ok(Math.abs(Math.hypot(x-a,y-b)-10)<.2,r.id+' at '+i*10);
  }
  let climb=0;
  for(let i=1;i<r.z.length;i++){
   const delta=r.z[i]-r.z[i-1];
   assert.ok(Math.abs(delta)<.4);
   climb+=Math.max(0,delta);
  }
  assert.equal(Math.round(climb),r.h);
  for (let i=1;i<r.marks.length;i++)assert.ok(r.marks[i][0]>r.marks[i-1][0]&&r.marks[i][0]<r.m);
 }
});
test('Grand loop reuses both mountain profiles and reverses Cómpeta',()=>{
 const [east,west,grand]=rides;
 assert.deepEqual([grand.m,grand.h],[75430,1379]);
 assert.deepEqual(grand.z.slice(0,15561),east.z.slice(0,15561));
 assert.deepEqual(grand.z.slice(15560,-825),west.z.slice(825,22156).reverse());
 assert.ok(west.marks.find(([s,name])=>name==='Alto del Portichuelo'&&west.z[s/2]===639));
 assert.equal(Math.max(...east.z),473);
});
