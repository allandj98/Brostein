// Optional developer tool for node Web/build-routes.mjs --race-photos.
// Only the image refresh needs @napi-rs/canvas. The game remains standalone.
import {createContext,Script} from 'node:vm';
import {createRequire} from 'node:module';
import {writeFileSync} from 'node:fs';
import {join} from 'node:path';
const {createCanvas}=createRequire(import.meta.url)('@napi-rs/canvas');

export function renderRace(html){
 const w=1280,h=640,world=createCanvas(w,h),nodes={world},noop=()=>{};
 const element=()=>({style:{},innerHTML:'',replaceChildren:noop,querySelector:()=>({focus:noop})});
 const sandbox=createContext({
  document:{createElement:k=>k==='canvas'?createCanvas(1,1):element(),
   getElementById:k=>nodes[k]??(nodes[k]=element()),addEventListener:noop,
   documentElement:{},body:{classList:{toggle:noop}}},
  localStorage:{getItem:noop,setItem:noop},innerWidth:w,innerHeight:h,devicePixelRatio:1,
  URLSearchParams,location:{search:''},performance:{now:()=>0},requestAnimationFrame:noop,addEventListener:noop
 });
 const run=s=>new Script(s).runInContext(sandbox);
 run('window=parent=globalThis');
 run(html.split('<script>')[1].split('</script>')[0]);
 run("handle('route:'+routes.findIndex(r=>r.id==='enebakk'));handle('start');options.map=0");
 const length=run('routes[idx].m');
 const raelingen=run("routes[idx].towns.find(([,name])=>name==='RÆLINGEN')[0]");
 for(const [i,m]of [length-10014,raelingen-13].entries()){
  run('trip.m='+m+';trip.sec=19.6;trip.phase=1.12;scene(0)');
  writeFileSync(join(import.meta.dirname,'enebakk-'+(i+1)+'.jpg'),world.toBuffer('image/jpeg',91));
 }
}
