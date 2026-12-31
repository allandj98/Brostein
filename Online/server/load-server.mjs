// Test-only child. The parent supplies a synthetic clock and a one-use token over IPC.
import { once } from 'node:events';
import { makeServer } from './server.mjs';

let now, liveAt, server;
const samples = [];
function sample() {
  const {rss,heapUsed} = process.memoryUsage();
  samples.push({rss,heapUsed});
}
const mib = n => Math.round(n/1024/1024*10)/10;
function summarize(key) {
  const values = samples.map(s=>s[key]);
  return {start:mib(values[0]),peak:mib(Math.max(...values)),end:mib(values.at(-1))};
}
process.on('disconnect',()=>server?.close());
process.on('message',async msg=>{
  if (msg.now !== undefined) now=msg.now;
  if (msg.adminToken) {
    server=makeServer({database:':memory:',adminToken:msg.adminToken},
      ()=>liveAt ? now+Date.now()-liveAt : now);
    server.listen(0,'127.0.0.1');
    await once(server,'listening');
    setInterval(sample,100).unref();
    process.send(server.address().port);
  } else if (msg.measure) {
    if (msg.liveAt) liveAt=msg.liveAt;
    sample();
    process.send({rssMiB:summarize('rss'),heapMiB:summarize('heapUsed')});
    samples.length=0;
    sample();
  } else process.send(true);
});
