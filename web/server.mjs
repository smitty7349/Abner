// Private network host. One small static site, one authoritative process per match.
import {createServer} from 'node:http';
import {networkInterfaces} from 'node:os';
import {spawn} from 'node:child_process';
import {existsSync,readFileSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {fileURLToPath} from 'node:url';
import {Rooms,RoomError,check} from './rooms.mjs';

function local(ip){
  const [a,b]=ip.split('.').map(Number);
  return a===127||a===10||(a===192&&b===168)||(a===172&&b>=16&&b<=31);
}
function hosts(){
  const addresses=Object.values(networkInterfaces()).flat().filter(ip=>
    ip.family==='IPv4'&&!ip.internal&&local(ip.address)).map(ip=>ip.address);
  return [...new Set(['localhost','127.0.0.1',...addresses])];
}
const mime={js:'text/javascript',css:'text/css',html:'text/html',svg:'image/svg+xml',bin:'application/octet-stream'};
const root=fileURLToPath(new URL('./',import.meta.url));
const bins=existsSync(join(root,'bin'))?join(root,'bin'):resolve(root,'../build/web');
const db=new Rooms(bins);
const lan=process.argv.includes('--lan');
const names=lan?hosts():['localhost','127.0.0.1'];
const rates=new Map();
async function body(req){
  let input='';
  req.setEncoding('utf8');
  for await(const chunk of req){
    input+=chunk;
    check(input.length<=8192,'Request too large.');
  }
  let data;
  try{data=JSON.parse(input);}catch{throw new RoomError('Bad request.');}
  check(data&&typeof data==='object'&&!Array.isArray(data),'Bad request.');
  return data;
}
function send(res,status,payload,type='application/json'){
  res.writeHead(status,{'Content-Type':type+(type===mime.bin?'':'; charset=utf-8')});
  res.end(type==='application/json'?JSON.stringify(payload):payload);
}
function consume(address,kind){
  const now=Date.now(),key=address+kind;
  let r=rates.get(key);
  if(!r||now>r.expires)rates.set(key,r={count:0,expires:now+10000});
  check(++r.count<=(kind==='ticket'?60:900),'Too many requests. Give it a moment.');
}
setInterval(()=>{for(const [key,r] of rates)if(r.expires<Date.now())rates.delete(key);},30000).unref();

const server=createServer(async(req,res)=>{
  res.setHeader('Cache-Control','no-store');
  res.setHeader('X-Content-Type-Options','nosniff');
  res.setHeader('Referrer-Policy','no-referrer');
  res.setHeader('Content-Security-Policy',"default-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data: blob:; connect-src 'self'; frame-ancestors 'none'; object-src 'none'; base-uri 'none'");
  try{
    const address=req.socket.remoteAddress;
    const port=server.address().port;
    check(local(address)&&names.some(name=>req.headers.host===name+':'+port||
        (port===80&&req.headers.host===name)),'Use a local host address.');
    const path=req.url.split('?')[0];
    if(req.method==='POST'&&path.startsWith('/api/')){
      check((!req.headers.origin||req.headers.origin==='http://'+req.headers.host)&&
        req.headers['content-type']==='application/json','Use this game page to join.');
      const action=path.slice(5);
      consume(address,action==='create'||action==='join'?'ticket':'play');
      const result=await db.handle(action,await body(req),res);
      if(!res.headersSent)send(res,200,result);
      return;
    }
    check(req.method==='GET','Unsupported request.');
    if(path==='/api/host')return send(res,200,{id:'abner-rooms',links:names.slice(2).map(n=>'http://'+n+':'+port)});
    const name=path==='/'||/^\/room\/[A-Z2-9]{7}$/.test(path)?'index.html':path.slice(1);
    if(!/^[a-z0-9-]+\.(js|css|svg|html)$/.test(name)&&name!=='roster.bin')
      return send(res,404,'Page not found.','text/plain');
    const file=join(name==='roster.bin'?bins:join(root,'public'),name);
    if(!existsSync(file))return send(res,404,'Missing game asset.','text/plain');
    send(res,200,readFileSync(file),mime[name.split('.').pop()]);
  }catch(e){
    if(!(e instanceof RoomError))console.error(e);
    if(!res.headersSent)send(res,400,{error:e instanceof RoomError?e.message:'Host unavailable.'});
    else res.end();
  }
});
const requestedPort=Number(process.env.PORT??8787);
const launch=process.argv.includes('--open')&&process.platform==='win32';
function openLobby(port){
  const url='http://127.0.0.1:'+port;
  spawn('rundll32.exe',['url.dll,FileProtocolHandler',url],{stdio:'ignore',windowsHide:true})
    .on('error',()=>console.log('Open '+url+' in your browser.')).unref();
}
server.on('error',async e=>{
  if(e.code==='EADDRINUSE'&&launch){
    try{
      const info=await fetch('http://127.0.0.1:'+requestedPort+'/api/host',{redirect:'error',signal:AbortSignal.timeout(1500)});
      if((await info.json()).id==='abner-rooms')return openLobby(requestedPort);
    }catch{}
  }
  console.error(e.code==='EADDRINUSE'?'This port is already in use. Choose a different PORT or use the running host.':e.message);
  process.exitCode=1;
});
server.listen(requestedPort,lan?'0.0.0.0':'127.0.0.1',()=>{
  const port=server.address().port;
  console.log('Abner / Empires   |   Browser preview 0.1.0');
  console.log('This computer   http://127.0.0.1:'+port);
  for(const host of names.slice(2)) console.log('Local network   http://'+host+':'+port);
  console.log('Keep the host running during play. Ctrl+C closes all rooms.');
  if(launch)openLobby(port);
});
for(const signal of ['SIGINT','SIGTERM'])process.on(signal,()=>{db.stop();server.close();server.closeAllConnections();});
