// The two WASI reactors communicate through one bounded JSON command buffer.
// They run entirely in memory and have no filesystem, network or clock access.
import type {Doc} from './_generated/dataModel';
type Functions={memory: WebAssembly.Memory; _initialize():void;input():number;run():number;
  buffer():number;save():number;restore(size:number):number};
const encoder=new TextEncoder(),decoder=new TextDecoder();
export function engine(mod:WebAssembly.Module){
  const wasi:Record<string,()=>number>={};
  for(const imp of WebAssembly.Module.imports(mod)){
    if(imp.module!=='wasi_snapshot_preview1')throw Error('Unexpected import');
    wasi[imp.name]=()=>8;
  }
  wasi.proc_exit=()=>{throw Error('Game engine exited')};
  const f=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:wasi}).exports as unknown as Functions;
  f._initialize();
  return {
    run(line:string){
      const input=encoder.encode(line+'\0');
      if(input.length>8192)throw Error('Invalid command');
      new Uint8Array(f.memory.buffer,f.input(),input.byteLength).set(input);
      const start=f.run();
      const raw=new Uint8Array(f.memory.buffer);
      const end=raw.indexOf(0,start);
      if(!start||end<start)throw Error('No engine response');
      return decoder.decode(raw.subarray(start,end));
    },
    save(){
      const len=f.save();
      if(len<1||len>1000000)throw Error('Game could not be saved');
      return new Uint8Array(f.memory.buffer,f.buffer(),len).slice().buffer;
    },
    restore(value:ArrayBuffer){
      if(!value.byteLength||value.byteLength>1000000)throw Error('Invalid save');
      new Uint8Array(f.memory.buffer,f.buffer(),value.byteLength).set(new Uint8Array(value));
      if(f.restore(value.byteLength)!==1)throw Error('Game could not be restored');
    }
  };
}
export function init(r:Doc<'rooms'>){
  const s=r.settings;
  const line=['-1 init',s.slots,r.seats.length,s.map,r.seed,...(s.game==='empires'?[s.climate]:[])];
  const rules=s.rules;
  if(!rules)return line.join(' '); // Resume pre-0.3.0 rooms with the original engine defaults.
  const ranks=Array.from({length:4},(_,i)=>rules.career?r.seats[i]?.skills:undefined);
  if('minutes' in rules){
    line.push(rules.difficulty,rules.minutes,rules.metal,rules.points,rules.outposts,rules.pace,
      ...ranks.map(s=>s?.logistics??0));
  }else{
    line.push(rules.difficulty,rules.credits,rules.ore,rules.rounds,
      ...ranks.flatMap(s=>[s?.commerce??0,s?.industry??0]));
  }
  return line.join(' ');
}
