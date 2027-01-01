import {openTogether} from '../together.mjs';
import {connectPrivate} from './tunnel.mjs';
import {readFile,stat} from 'node:fs/promises';
import {basename,isAbsolute,join} from 'node:path';
import {pathToFileURL} from 'node:url';

async function startRelay(port,settings,signal,report){
  const root=process.env.ProgramFiles;
  const cli=process.platform==='win32' && root && isAbsolute(root) && join(root,'Tailscale','tailscale.exe');
  if(!cli || !(await stat(cli).catch(()=>null))?.isFile())return report('MISSING');
  if(!settings || !isAbsolute(settings) || basename(settings)!=='tunnel.json')return report('SETUP');
  const file=await stat(settings);
  if(!file.isFile() || file.size>4096)return report('SETUP');
  const config=JSON.parse((await readFile(settings,'utf8')).replace(/^\uFEFF/,''));
  if(config?.accessChecked!==true)return report('SETUP');
  signal.throwIfAborted();
  await connectPrivate({port,config,signal,cli,report});
}

// Only this process and the launching group window share the anonymous pipes.
// A lost parent closes the pipes. Neither player data nor room codes go here.
export async function runGameHost(settings,port=45670){
  const controller=new AbortController();
  const {signal}=controller;
  let local,pending,command='';
  const report=state=>{if(!signal.aborted)process.stdout.write(state+'\n')};
  function stop(){
    if(signal.aborted)return;
    controller.abort();
    process.stdin.destroy();
    if(local)pending=local.close();
  }
  for(const name of ['SIGINT','SIGTERM','SIGHUP'])process.once(name,stop);
  process.stdout.once('error',stop);
  for(const name of ['end','error','close'])process.stdin.once(name,stop);
  process.stdin.on('data',chunk=>{
    command+=chunk.toString('utf8');
    if(command.length>64 || command.split('\n').slice(0,-1).some(s=>s.trim()==='stop'))stop();
    command=command.slice(command.lastIndexOf('\n')+1);
  });
  try{
    local=await openTogether({host:'127.0.0.1',port});
  }catch(error){
    const busy=error.code==='EADDRINUSE';
    report(busy?'BUSY':'ERROR');
    process.exitCode=busy?2:1;
    stop();return;
  }
  if(signal.aborted){await local.close();return}
  report('LOCAL');
  try{await startRelay(local.port,settings,signal,report)}
  catch{report('SETUP')}
  if(pending)await pending;
}

if(process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href) {
  if(process.argv.length>3) {
    process.stdout.write('ERROR\n');
    process.exitCode=1;
  } else {
    await runGameHost(process.argv[2]);
  }
}
