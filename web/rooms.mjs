import {spawn} from 'node:child_process';
import {randomBytes,randomInt} from 'node:crypto';
import {createInterface} from 'node:readline';
import {join} from 'node:path';

export class RoomError extends Error {}
export function check(ok, message) { if (!ok) throw new RoomError(message); }

const queries = new Set(['catalog','map','study','inspect','build','train','cities','units','diplomacy','policy','victory']);
const letters='ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
const code = () => Array.from({length:7},()=>letters[randomInt(letters.length)]).join('');
const valid = (n,min,max) => Number.isSafeInteger(n) && n>=min && n<=max;
const session = () => randomBytes(24).toString('base64url');

class Engine {
  constructor(exe, fault) {
    this.waiting=[];
    this.proc=spawn(exe,[],{windowsHide:true,stdio:['pipe','pipe','inherit']});
    const failed = () => { if(!this.dead){ this.stop(); fault(); }};
    this.proc.on('error',failed).on('exit',failed);
    this.proc.stdin.on('error',failed);
    createInterface({input:this.proc.stdout}).on('line', line=>{
      const action=this.waiting[0];
      if(!action)return failed();
      let value;
      try {value=JSON.parse(line);} catch {return failed();}
      clearTimeout(action.timeout);
      this.waiting.shift();
      action.resolve(value);
    });
    this.failed=failed;
  }
  call(seat,op,args=[]) {
    check(!this.dead,'The game server stopped.');
    check(this.waiting.length<100,'Too many orders. Try again.');
    return new Promise((resolve,reject)=>{
      this.waiting.push({resolve,reject,timeout:setTimeout(this.failed,30000)});
      this.proc.stdin.write([seat,op,...args].join(' ')+'\n');
    });
  }
  stop(){
    this.dead=true;
    this.proc.kill();
    for(const item of this.waiting.splice(0)){
      clearTimeout(item.timeout);
      item.reject(new RoomError('Game closed.'));
    }
  }
}

class Room {
  constructor(settings,db){
    const {game,slots,map,climate=0}=settings;
    check(game==='abner'||game==='empires','Choose a game.');
    check(valid(slots,2,4)&&valid(map,0,game==='abner'?11:4)&&valid(climate,0,2),'Invalid settings.');
    this.game=game;this.settings={game,slots,map,climate};
    this.db=db;
    do {this.code=code();} while(db.rooms.has(this.code));
    this.players=[];this.phase='lobby';this.serial=0;
    this.lastSeen=Date.now();
  }
  get connected(){return this.players.every(p=>p.pipe||(this.phase==='running'&&p.view?.eliminated));}
  add(name){
    check(this.phase==='lobby','This match has already started.');
    check(this.players.length<this.settings.slots,'This room is full.');
    check(typeof name==='string'&&/^[\p{L}\p{N} ._'-]{1,20}$/u.test(name.trim()),'Use 1–20 letters or numbers for your name.');
    name=name.trim();
    check(!this.players.some(p=>p.name.toLowerCase()===name.toLowerCase()),'That name is in use. Choose another.');
    const p={name,token:session(),ready:false,seen:Date.now(),pipe:null};
    this.players.push(p);
    this.announce();
    return {code:this.code,token:p.token};
  }
  send(p,msg){
    if(!p.pipe||p.pipe.destroyed)return;
    if(p.pipe.writableLength>3_000_000){p.pipe.destroy();return;}
    p.pipe.write(JSON.stringify(msg)+'\n');
  }
  announce(){
    const players=this.players.map(p=>({name:p.name,online:!!p.pipe,ready:p.ready,ai:false,eliminated:!!p.view?.eliminated}));
    if(this.phase!=='lobby'){
      while(players.length<this.settings.slots) players.push({name:'CPU '+(players.length+1),online:true,ai:true,ready:true});
    }
    this.players.forEach((p,seat)=>this.send(p,{type:'room',phase:this.phase,seat,players,
      settings:this.settings,paused:this.phase==='running'&&!this.connected,serial:this.serial}));
  }
  watch(p,res) {
    const old=p.pipe;
    p.pipe=res; p.seen=Date.now();
    if(old){old.end(JSON.stringify({type:'replaced'})+'\n');}
    res.on('close',()=>{
      if(p.pipe!==res)return;
      p.pipe=null;p.seen=Date.now();
      if(this.phase==='lobby')p.ready=false;
      this.announce();
    });
    this.announce();
    if(p.view)this.send(p,{type:'state',serial:this.serial,view:p.view});
  }
  async start(p){
    check(p===this.players[0]&&this.phase==='lobby','Only the host can start a lobby.');
    check(this.connected&&this.players.slice(1).every(other=>other.ready),'Wait for everyone to be ready.');
    check(this.db.running()<8,'All game slots on this host are busy.');
    const {game,slots,map,climate}=this.settings;
    this.phase='starting'; this.serial++; this.announce();
    const engine=new Engine(join(this.db.bin,game+(process.platform==='win32'?'.exe':'')),()=>this.close('Simulation stopped.'));
    this.engine=engine;
    const args=[slots,this.players.length,map,randomInt(1,1000000)];
    if(game==='empires')args.push(climate);
    const reply=await engine.call(-1,'init',args);
    if(reply.error){this.close(reply.error);throw new RoomError(reply.error);}
    if(engine!==this.engine)return;
    this.phase='running';this.announce();
    await this.refresh();
    if(game==='abner'&&this.phase==='running'){
      this.lastTick=performance.now();
      this.interval=setInterval(()=>this.pump().catch(()=>this.close('Simulation stopped.')),100);
    }
  }
  async pump(){
    if(this.inFlight||this.phase!=='running')return;
    const now=performance.now();
    if(!this.connected){this.lastTick=now;return;}
    const ticks=Math.min(6,Math.floor((now-this.lastTick)/50));
    if(ticks<1)return;
    this.lastTick=Math.max(this.lastTick+ticks*50, now-50);
    this.inFlight=true;
    try{
      await this.engine.call(-1,'step',[ticks]);
      await this.refresh();
    } finally {this.inFlight=false;}
  }
  async refresh(){
    const engine=this.engine;
    if(!engine)return;
    const views=await Promise.all(this.players.map((_,seat)=>engine.call(seat,'state')));
    if(engine!==this.engine)return;
    if(views.some(v=>v.error))return this.close('Could not load a player view.');
    const done=views[0].winner>=0;
    const rosterChanged=views.some((view,i)=>!!view.eliminated!==!!this.players[i].view?.eliminated);
    this.players.forEach((p,i)=>{
      p.view=views[i];
      this.send(p,{type:'state',serial:this.serial,view:p.view});
    });
    if(done&&this.phase==='running'){
      clearInterval(this.interval);
      this.phase='finished';this.announce();
    }else if(rosterChanged)this.announce();
  }
  async order(p,body){
    const {op,args}=body;
    check(typeof op==='string'&&/^[a-zA-Z]{1,20}$/.test(op)&&
      !['step','init','state','new','save','resume'].includes(op),'Unknown command.');
    check(Array.isArray(args)&&args.length<550&&args.every(x=>valid(x,-10000000,10000000)),'Invalid arguments.');
    const read=queries.has(op)&&(this.game==='empires'||op==='map'||op==='catalog');
    check(this.phase==='running'||(this.phase==='finished'&&read),'Match is not running.');
    check(body.serial===this.serial,'This order belongs to a different match.');
    check(p.pipe&&(read||this.connected),'Waiting for a player to reconnect.');
    if(this.game==='empires'){
      check(args.length<=5,'Too many arguments.');
      check(read||(!this.busy&&p.view&&body.round===p.view.round&&this.players[p.view.active]===p),'Wait for your turn.');
    }
    const engine=this.engine;
    const sync=this.game==='empires'&&!read;
    if(sync)this.busy=true;
    try{
      const result=await engine.call(this.players.indexOf(p),op,args);
      if(sync&&!result.error&&!result.confirm&&engine===this.engine)await this.refresh();
      return result;
    } finally {if(sync)this.busy=false;}
  }
  reset(){
    clearInterval(this.interval);
    this.engine?.stop();this.engine=null;
    for(const p of this.players){p.view=null;p.ready=false;}
  }
  close(message='The host closed this room.'){
    this.reset();this.db.rooms.delete(this.code);
    for(const p of this.players){
      this.send(p,{type:'closed',message});p.pipe?.end();p.pipe=null;
    }
  }
  remove(player,message){
    this.send(player,{type:'closed',message});player.pipe?.end();player.pipe=null;
    this.players.splice(this.players.indexOf(player),1);
    this.announce();
  }
  heartbeat(now){
    for(const p of this.players.slice()){
      if(p.pipe){
        this.lastSeen=now;
        if(now-p.seen>25000)p.pipe.destroy();
        else this.send(p,{type:'ping'});
      }else if(this.phase==='lobby'&&p!==this.players[0]&&now-p.seen>90000){
        this.remove(p,'Seat expired.');
      }
    }
    if(now-this.lastSeen>30*60*1000)this.close('Inactive room closed.');
  }
}

export class Rooms {
  constructor(bin){
    this.bin=bin;this.rooms=new Map();
    this.timer=setInterval(()=>{for(const room of this.rooms.values())room.heartbeat(Date.now());},5000);
    this.timer.unref();
  }
  running(){return [...this.rooms.values()].filter(r=>r.engine).length;}
  stop(){clearInterval(this.timer);for(const r of this.rooms.values())r.close('Server stopped.');}
  async handle(action,data,res){
    if(action==='create'){
      check(this.rooms.size<50,'All rooms are busy.');
      const room=new Room(data,this);
      const ticket=room.add(data.name);
      this.rooms.set(room.code,room);
      return ticket;
    }
    const room=this.rooms.get(data.code);
    check(room,'Room not found. Check the host address and code.');
    if(action==='join')return room.add(data.name);
    const p=room.players.find(player=>player.token===data.token);
    check(p,'That seat is unavailable. Join again.');
    if(action==='status')return {game:room.game,name:p.name,online:!!p.pipe};
    p.seen=Date.now();
    if(action==='watch'){
      res.writeHead(200,{'Content-Type':'application/x-ndjson','X-Accel-Buffering':'no'});
      room.watch(p,res);return;
    }
    if(action==='order')return room.order(p,data);
    const host=p===room.players[0];
    if(action==='start')await room.start(p);
    else if(action==='ready'&&room.phase==='lobby'){
      p.ready=!!data.ready;room.announce();
    }else if(action==='leave'&&room.phase==='lobby'&&!host)room.remove(p,'You left the room.');
    else if(action==='remove'&&room.phase==='lobby'&&host&&valid(data.seat,1,room.players.length-1)){
      room.remove(room.players[data.seat],'Your seat was released by the host.');
    }else if(action==='reset'&&room.phase==='finished'&&host){
      room.reset();room.phase='lobby';room.announce();
    }else if(action==='close'&&host)room.close();
    else check(action==='ping','That action is unavailable.');
    return {};
  }
}
