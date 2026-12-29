// Run with node web/test.mjs after building the native web adapters.
// Exercise the same HTTP requests and private NDJSON feeds as the browser.
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import {once} from 'node:events';
import {createInterface} from 'node:readline';
import {setTimeout as delay} from 'node:timers/promises';

const server=spawn(process.execPath,['server.mjs'],{
  cwd:new URL('./',import.meta.url),env:{...process.env,PORT:'0'},
  windowsHide:true,stdio:['ignore','pipe','inherit']
});
const clients=[],hosts=[];
let origin;
const stop=()=>{if(server.exitCode===null&&server.signalCode===null&&!server.killed)server.kill();};
process.on('exit',stop);
const deadline=setTimeout(()=>{console.error('Host test timed out');process.exit(1);},60000);
let cleaningUp=false;

async function address(){
  const output=createInterface({input:server.stdout});
  for await(const line of output){
    const url=line.match(/http:\/\/127\.0\.0\.1:\d+/);
    if(url)return url[0];
  }
  throw Error('Could not start a loopback host');
}

function post(action,data,signal=AbortSignal.timeout(6000)){
  return fetch(origin+'/api/'+action,{
    method:'POST',headers:{'Content-Type':'application/json',Origin:origin},
    body:JSON.stringify(data),signal
  });
}

async function request(action,data){
  const res=await post(action,data);
  const result=await res.json();
  // Lobby validation uses HTTP 400. Native order errors use an error field.
  if(result.error)throw Error(result.error);
  assert.equal(res.status,200);
  return result;
}

class Player {
  constructor(ticket){
    this.ticket=ticket;
    clients.push(this);
  }
  call(action,data={}){return request(action,{...this.ticket,...data});}
  order(op,...args){
    return this.call('order',{op,args,serial:this.room.serial,round:this.view.round});
  }
  async connect(){
    this.controller=new AbortController();
    const {signal}=this.controller;
    const response=await post('watch',this.ticket,signal);
    assert.equal(response.status,200);
    this.room=this.view=null;
    this.feed=this.receive(response.body).catch(e=>{if(!signal.aborted)this.error=e;});
    await this.wait('room announcement',p=>p.room);
    return this;
  }
  async receive(body){
    let pending='';
    for await(const text of body.pipeThrough(new TextDecoderStream())){
      const lines=(pending+text).split('\n');
      pending=lines.pop();
      for(const line of lines){
        const msg=JSON.parse(line);
        if(msg.type==='room'){
          assert(msg.players.every(p=>!('token' in p)));
          this.room=msg;
        }else if(msg.type==='state'){
          assert.equal(msg.serial,this.room.serial);
          this.view=msg.view;
        }else if(msg.type==='closed')this.closed=msg.message;
        else if(msg.type==='ping')await this.call('ping');
      }
    }
  }
  async disconnect(){
    this.controller.abort();
    await this.feed;
  }
  async wait(label,condition,timeout=5000){
    const until=Date.now()+timeout;
    for(;;){
      if(this.error)throw this.error;
      if(condition(this))return;
      assert(Date.now()<until,'Timed out waiting for '+label);
      await delay(20,undefined,{ref:!cleaningUp});
    }
  }
}

async function lobby(game,slots){
  const host=new Player(await request('create',{game,slots,map:0,name:'River'}));
  hosts.push(host);
  await host.connect();
  const guest=new Player(await request('join',{code:host.ticket.code,name:'Sky'}));
  await guest.connect();
  await host.wait('second player',p=>p.room.players[1]?.online);
  assert.equal(host.room.seat,0);
  assert.equal(guest.room.seat,1);
  assert.notEqual(host.ticket.token,guest.ticket.token);
  await assert.rejects(guest.call('start'),/host/i);
  await assert.rejects(guest.call('close'),/unavailable/i);
  await assert.rejects(host.call('start'),/ready/i);
  await guest.call('ready',{ready:true});
  await host.wait('ready signal',p=>p.room.players[1]?.ready);
  return [host,guest];
}

async function start(pair){
  const [host]=pair;
  await host.call('start');
  await Promise.all(pair.map(p=>p.wait('first state',c=>c.room.phase==='running'&&c.view)));
  await assert.rejects(request('join',{code:host.ticket.code,name:'Late'}),/started/i);
  await assert.rejects(host.call('order',{op:'end',args:[],serial:host.room.serial-1}),/different match/i);
}

async function close([host,guest]){
  await host.call('close');
  await Promise.all([host,guest].map(p=>p.wait('room closure',c=>c.closed)));
  await assert.rejects(guest.call('ping'),/room not found/i);
  hosts.splice(hosts.indexOf(host),1);
}

async function campaign(pair){
  const [a,b]=pair;
  const round=a.view.round;
  assert.equal(a.view.active,0);
  assert.equal(b.view.active,0);
  assert(a.room.players[2].ai);
  assert.notEqual(a.view.capital,b.view.capital);
  for(const p of pair){
    const home=p.view.tiles.find(t=>t.i===p.view.capital);
    assert.equal(home.owner,p.room.seat);
    assert(p.view.tiles.length<p.view.cols*p.view.rows);
  }
  await assert.rejects(b.order('end'),/turn/i);
  await assert.rejects(b.order('build',b.view.capital),/turn/i);
  const {items}=await a.order('build',a.view.capital);
  const job=items.find(i=>i.op==='enqueue'&&!i.disabled);
  assert(job,'Expected a building available on turn one');
  await assert.rejects(a.order(job.op,b.view.capital,job.b),/your city/i);
  await a.order(job.op,job.a,job.b,job.c,job.d,job.e);
  const queue=await a.order('build',a.view.capital);
  assert(queue.items.some(i=>i.op==='cancel'&&i.label.includes(job.label)));
  await a.order('end');
  await Promise.all(pair.map(p=>p.wait('second nation',c=>c.view.active===1)));
  await assert.rejects(a.order('end'),/turn/i);
  await a.disconnect();
  await b.wait('campaign pause',p=>p.room.paused);
  await assert.rejects(b.order('end'),/reconnect/i);
  await a.connect();
  await a.wait('restored capital',p=>p.view?.active===1);
  await b.wait('resumed campaign',p=>!p.room.paused);
  assert.equal(a.view.capital,job.a);
  await b.order('end');
  await Promise.all(pair.map(p=>p.wait('AI turn',c=>c.view.active===0&&c.view.round===round+1)));
  await assert.rejects(a.call('order',{op:'end',args:[],serial:a.room.serial,round}),/turn/i);
  console.log('Empires passed: private views, production, turn ownership, reconnect and AI round trip');
}

async function battle(pair){
  const [a,b]=pair;
  const [map,catalog]=await Promise.all([a.order('map'),b.order('catalog')]);
  assert(map.width>0&&map.height>0);
  assert.equal(map.terrain.length,map.width*map.height);
  assert.equal(map.starts.length,2);
  const hq=a.view.units.find(u=>u.side===0);
  const base=catalog.kinds[hq.k];
  assert.equal(base.name,'Command Center');
  const engineer=base.train.find(k=>/engineer/i.test(catalog.kinds[k].name));
  assert.notEqual(engineer,undefined);
  await assert.rejects(b.order('train',hq.id,engineer,1),/own active/i);
  await assert.rejects(a.order('step',20),/unknown/i);
  assert.equal((await a.order('train',hq.id,engineer,2)).accepted,2);
  await a.wait('engineer production',p=>p.view.units.find(u=>u.id===hq.id).queue.length===2);
  await b.disconnect();
  await a.wait('battle pause',p=>p.room.paused);
  assert.deepEqual(await b.call('status'),{name:'Sky',online:false,game:'abner'});
  await assert.rejects(a.order('train',hq.id,engineer,1),/reconnect/i);
  await delay(200); // Allow the step already in flight to finish.
  const ticks=a.view.ticks;
  await delay(350);
  assert.equal(a.view.ticks,ticks);
  await b.connect();
  await b.wait('guest view',p=>p.view?.ticks>ticks);
  assert(b.view.units.every(u=>u.side===1||!('queue' in u)));
  assert(b.view.units.some(u=>u.side===1&&u.k===hq.k&&u.queue.length===0));
  const crew=()=>a.view.units.filter(u=>u.side===0&&u.k===engineer);
  await a.wait('both engineers',()=>crew().length===2,26000);
  const [leader,follower]=crew();
  assert.equal((await a.order('follow',leader.id,follower.id)).accepted,1);
  await a.wait('escort order',()=>crew().some(u=>u.follow===leader.id));
  assert.equal((await b.call('status')).online,true);
  await assert.rejects(a.order('follow',follower.id,leader.id),/loop/i);
  await assert.rejects(b.order('stop',follower.id),/own active/i);
  await a.order('stop',follower.id);
  await a.wait('escort stopped',()=>crew().every(u=>u.follow===0));
  console.log('Abner passed: map, catalog, ownership, pause, production and Follow');
}

try{
  origin=await address();
  const [rts,emp]=await Promise.all([lobby('abner',2),lobby('empires',3)]);
  assert.notEqual(rts[0].ticket.code,emp[0].ticket.code);
  await assert.rejects(emp[0].call('start',{token:rts[0].ticket.token}),/seat/i);
  await Promise.all([start(rts),start(emp)]);
  await Promise.all([battle(rts),campaign(emp).then(()=>close(emp))]);
  await close(rts);
  console.log('Both private rooms passed');
}finally{
  cleaningUp=true;
  await Promise.allSettled(hosts.map(p=>p.call('close')));
  for(const p of clients)p.controller?.abort();
  if(server.exitCode===null&&server.signalCode===null){
    const exited=once(server,'exit');
    stop();
    await exited;
  }
  clearTimeout(deadline);
}
