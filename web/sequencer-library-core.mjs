/* SPDX-License-Identifier: GPL-3.0-only
 * Portable logical objects. Song data is normalized independently of
 * physical chunk-bank choice. Preserve IDs and hidden pattern hits.
 */
import {crc32,p14,u14,p32,u32,pack7,unpack7} from './drums-library-protocol.mjs';
export const PAT=0x01000000,SONG=0x02000000,LIVE=0x04000000,MIDI=0x05000001;
const kind=k=>k&0xff000000, id=k=>k&65535, fail=m=>{throw Error(m);};
const assert=(v,m)=>{if(!v)fail(m);};
const u16=(a,i)=>a[i]|a[i+1]<<8;
const le32=(a,i)=>(a[i]|a[i+1]<<8|a[i+2]<<16|a[i+3]<<24)>>>0;
const nameOK=s=>s.length>=1&&s.length<=16&&/^[\x20-\x7e]+$/.test(s);
const text=a=>String.fromCharCode(...a);
const same=(a,b)=>a.length===b.length&&a.every((v,i)=>v===b[i]);
export const keyOK=k=>Number.isInteger(k)&&k>0&&k<0x06000000&&!(k&0x00ff0000)&&id(k)>0&&(kind(k)===PAT||kind(k)===SONG||kind(k)===LIVE&&id(k)<=17||k===MIDI);
export function describe(key,d){
 assert(keyOK(key)&&d instanceof Uint8Array&&d.length>0,'Invalid sequencer object');
 const k=kind(key),i=id(key),refs=new Set();let name='',detail='';
 if(k===PAT){
  const len=d[3],nl=d[4],mode=d[5],count=u16(d,6),width=mode===1?2:mode===2?4:0;
  assert(d[0]===83&&d[1]===81&&d[2]===1&&len>=1&&len<=32&&nl>=1&&nl<=16&&mode<=2&&count<=512&&!(width===2&&len>16)&&d.length===8+nl+16*width+count*4,'Invalid pattern encoding');
  name=text(d.slice(8,8+nl));assert(nameOK(name),'Invalid pattern name');
  const active=new Uint8Array(512),map=8+nl;
  if(width)for(let p=0;p<16;p++)for(let s=0;s<width*8;s++)if(d[map+p*width+(s>>3)]&(1<<(s&7)))active[p*32+s]=1;
  let prev=-1;
  for(let o=map+16*width;o<d.length;o+=4){
   const v=le32(d,o),pos=v&511,vel=v>>>9&255,t=v>>>17&127,pitch=v>>>24&63,layer=v>>>30;
   assert(pos>prev&&vel>0&&vel<=128&&t<=100&&pitch<=48&&layer<=2&&(!width||active[pos]&&!(vel===128&&t===50&&pitch===24&&layer===0)),'Invalid pattern hit');
   active[pos]=1;prev=pos;
  }
  let pads=0,hits=0;for(let p=0;p<16;p++){let h=0;for(let s=0;s<len;s++)h+=active[p*32+s];if(h)pads++;hits+=h;}
  detail=len+' steps · '+pads+' pads · '+hits+' hits';
 }else if(k===SONG){
  const rows=u16(d,2),bpm=u16(d,4),count=u16(d,6),header=d[0]===1?32:d[0]===2?92:0;
  assert(header&&d.length===header+4*rows&&d[1]===0&&rows<=32768&&bpm>=30&&bpm<=300&&d[8]>=1&&d[8]<=8&&d[9]>=1&&d[9]<=128&&d[10]<=100&&d[11]>=1&&d[11]<=8&&d[12]<=100&&d[13]<=72&&!d[14]&&!d[15],'Invalid song metadata');
  name=text(d.slice(16,32)).split('\0')[0];assert(nameOK(name),'Invalid song name');
  if(header===92){
   const p=d.subarray(32,92),signed=v=>v>=128?v-256:v;
   assert(p[0]<=16&&p[1]<=127&&p[2]<=50&&Math.abs(signed(p[3]))<=64&&Math.abs(signed(p[4]))<=36&&Math.abs(signed(p[5]))<=50&&p.subarray(6,26).every(v=>v<=100)&&p.subarray(26,32).every(v=>!v)&&p[32]<=1&&p.subarray(33,36).every(v=>Math.abs(signed(v))<=15),'Invalid song performance');
   const fx=p.subarray(36,59),live=p[59];
   assert((fx.every(v=>!v)||(fx[0]===0xa7&&fx[1]===1))&&(!live||((live&0xe0)===0x80&&(live&3)<=2&&((live>>3)&3)<=2&&((live&4)||!(live&0x18))&&(live&31))),'Invalid song performance extension');
  }
  if(count)refs.add(count);
  for(let o=header;o<d.length;o+=4){const v=le32(d,o),p=v&65535,r=v>>>16&127,b=v>>>23;assert(p&&r&&(!b||b>=30&&b<=300),'Invalid song row');refs.add(p);}
  detail=rows+' rows · USER '+String(d[8]).padStart(2,'0')+' · '+bpm+' BPM'+(header===92?' · performance':'');
 }else if(k===LIVE){
  assert(d.length===72&&d[0]===1&&!d[1]&&u16(d,2)>=30&&u16(d,2)<=300&&d[4]<=100&&d[5]<=72&&d[6]<=127&&!d[7],'Invalid LIVE record');
  const maps=new Set();let assigned=0;
  for(let p=0;p<16;p++){const o=8+p*4,v=u16(d,o),ch=d[o+2],note=d[o+3],m=ch*128+note;
   assert(ch>=1&&ch<=16&&note<=127&&!maps.has(m)&&!(i===17&&v),'Invalid LIVE mapping');maps.add(m);if(v){refs.add(v);assigned++;}}
  name=i===17?'Shared LIVE settings':'LIVE Bank '+String(i).padStart(2,'0');
  detail=i===17?u16(d,2)+' BPM · level '+d[4]+'%':assigned+' / 16 assigned keys';
 }else{
  assert(d.length===9&&d[0]===1&&d[1]<=4&&d[2]<=1&&d[3]<=1&&d[4]<=1&&d[5]<=1&&d[6]>=1&&d[6]<=16&&d[7]<=1&&d[8]>=5&&d[8]<=200,'Invalid MIDI settings');
  name='SYNC / MIDI OUT';detail=['INT','USB','TRS','BT1','BT2'][d[1]]+' · clock '+(d[2]?'USB':'OFF')+' · notes '+(d[5]?'CH'+d[6]:'OFF');
 }
 return {key,id:i,kind:k===PAT?'Pattern':k===SONG?'Song':k===LIVE?(i===17?'Settings':'LIVE'):'Settings',name,detail,refs:[...refs]};
}
export function validateObjects(map,{dependencies=true}={}){
 assert(map instanceof Map&&map.size<=4896,'Invalid sequence collection');
 let bytes=0;
 for(const [k,d] of map){const x=describe(k,d);bytes+=d.length+20+Math.ceil(d.length/1024)*20;if(dependencies)for(const r of x.refs)assert(map.has(PAT|r),x.name+' references missing pattern '+r);}
 // The payload is physically bounded by the 96 KiB partition. Actual
 // placement/transaction reserve is checked by the firmware at write time.
 assert(bytes<=98304+4896*20,'Collection exceeds sequencer storage');return map;
}
export function binaryJSON(d){let str='';for(let i=0;i<d.length;i+=8192)str+=String.fromCharCode(...d.subarray(i,i+8192));return {bytes:btoa(str),crc32:crc32(d).toString(16).padStart(8,'0')};}
export function binaryFromJSON(j,max){
 assert(j&&typeof j.bytes==='string'&&j.bytes.length<=Math.ceil(max/3)*4&&typeof j.crc32==='string'&&/^[a-f\d]{8}$/i.test(j.crc32),'Invalid binary record');
 const d=Uint8Array.from(atob(j.bytes),x=>x.charCodeAt(0));assert(d.length<=max&&crc32(d)===parseInt(j.crc32,16),'Backup checksum mismatch');return d;
}
export function sequenceJSON(map){validateObjects(map);return {format:'MASHINA-SEQUENCER-OBJECTS',version:1,objects:[...map].sort((a,b)=>a[0]-b[0]).map(([key,d])=>({key,...binaryJSON(d)}))};}
export function importSequences(j){
 assert(j?.format==='MASHINA-SEQUENCER-OBJECTS'&&j.version===1&&Array.isArray(j.objects)&&j.objects.length<=4896,'Not a sequencer collection');
 const m=new Map();for(const r of j.objects){assert(keyOK(r.key)&&!m.has(r.key),'Duplicate or invalid object ID');m.set(r.key,binaryFromJSON(r,131164));}return validateObjects(m);
}
export function renameObject(key,d,name){
 name=name.trim();assert(nameOK(name),'Use 1–16 printable ASCII characters');describe(key,d);
 if(kind(key)===PAT){const old=d[4],out=new Uint8Array(d.length-old+name.length);out.set(d.subarray(0,8));out[4]=name.length;out.set(new TextEncoder().encode(name),8);out.set(d.subarray(8+old),8+name.length);return out;}
 if(kind(key)===SONG){const out=d.slice();out.fill(0,16,32);out.set(new TextEncoder().encode(name),16);return out;}
 fail('Only patterns and songs have editable names');
}
export function subset(map,keys){const out=new Map();for(const k of keys){const d=map.get(k);if(!d)continue;out.set(k,d);for(const r of describe(k,d).refs){const p=map.get(PAT|r);assert(p,'Missing referenced pattern '+r);out.set(PAT|r,p);}}return validateObjects(out);}
export function planRestore(before,after){
 validateObjects(before);validateObjects(after);
 const steps=[],add=(k,d)=>{const old=before.get(k)||new Uint8Array();if(!same(old,d))steps.push({key:k,from:old,to:d});};
 // Free obsolete arrangements and banks first, then create patterns,
 // then replace arrangements/references, and only then remove old patterns.
 for(const [k] of before)if(!after.has(k)&&kind(k)!==PAT)add(k,new Uint8Array());
 for(const [k,d] of after)if(kind(k)===PAT)add(k,d);
 for(const [k,d] of after)if(kind(k)!==PAT)add(k,d);
 for(const [k] of before)if(!after.has(k)&&kind(k)===PAT)add(k,new Uint8Array());
 return steps;
}
export class SequenceProtocol {
 constructor(protocol){this.p=protocol;}
 async cap(){const r=await this.p.req([14]);assert(r.length===11&&r[2]===1&&r[3]<=1&&r[4]<=1&&r[5]<=1&&r[10]<=15,'Incompatible sequencer backup protocol');return {ready:!!r[3],dirty:!!r[4],running:!!r[5],generation:u32(r,6)};}
 async read(key){
  assert(keyOK(key),'Invalid key');let token=0;
  try{const r=await this.p.req([16,...p32(key)]);assert(r.length===14&&r[8]<=15&&r[13]<=15,'Invalid read header');token=u14(r,2);const len=u32(r,4),crc=u32(r,9);assert(len<=131164,'Invalid object size');
   const d=new Uint8Array(len);for(let off=0;off<len;){const n=Math.min(112,len-off),q=await this.p.req([17,...p14(token),...p32(off),n]);assert(q.length>=10&&u14(q,2)===token&&u32(q,4)===off&&q[9]===n,'Object read reply mismatch');d.set(unpack7(q.subarray(10),n),off);off+=n;}
   assert(crc32(d)===crc,'Object read checksum mismatch');if(len)describe(key,d);return d;
  }finally{if(token)try{await this.p.req([6,...p14(token)]);}catch{}}
 }
 async capture(progress=()=>{}){
  const c=await this.cap();assert(c.ready&&!c.running,'Stop playback and exit LIVE before reading sequences');assert(!c.dirty,'Save edited patterns, song and LIVE assignments first');
  const m=new Map();let pos=0;for(;;){const r=await this.p.req([15,...p14(pos),...p32(c.generation)]);assert(r.length===9&&r[8]<=15,'Invalid catalog reply');const next=u14(r,2),key=u32(r,4);if(!key)break;
   assert(keyOK(key)&&next>pos&&!m.has(key)&&m.size<4896,'Invalid catalog position');pos=next;progress('Reading saved sequencer objects: '+(m.size+1),pos,Math.max(pos+1,4896));const d=await this.read(key);assert(d.length,'Catalog changed');m.set(key,d);}
  const end=await this.cap();assert(end.generation===c.generation&&!end.dirty&&!end.running,'Device changed during read; save/stop and refresh');return validateObjects(m);
 }
 async write(key,data,old){
  assert(keyOK(key)&&data instanceof Uint8Array&&old instanceof Uint8Array,'Invalid write');if(data.length)describe(key,data);
  let token=0;
  try{const r=await this.p.req([18,...p32(key),...p32(data.length),...p32(crc32(old)),...p32(crc32(data)),0x59]);
   assert(r.length===14&&u32(r,4)===data.length&&u32(r,9)===crc32(old),'Invalid prepare reply');token=u14(r,2);
   for(let off=0;off<data.length;){const n=Math.min(112,data.length-off);const q=await this.p.req([19,...p14(token),...p32(off),n,...pack7(data.subarray(off,off+n))]);off+=n;assert(q.length===9&&u14(q,2)===token&&u32(q,4)===off,'Write reply mismatch');}
   const done=await this.p.req([20,...p14(token),0x59]);token=0;assert(done.length===7&&u32(done,2)===crc32(data),'Commit checksum mismatch');assert(same(await this.read(key),data),'STOP: object readback mismatch');
  }finally{if(token)try{await this.p.req([6,...p14(token)]);}catch{}}
 }
 async saveCurrent(data){const crc=crc32(data),r=await this.p.req([21,...p32(crc),0x59]);assert(r.length===7&&u32(r,2)===crc,'Current performance SAVE verification failed');}
 async restore(before,after,progress=()=>{}){
  const actual=await this.capture(progress);assert(actual.size===before.size&&[...before].every(([k,d])=>actual.has(k)&&same(d,actual.get(k))),'Device changed; read again before writing');
  const steps=planRestore(before,after);let done=0;
  try{for(const s of steps){progress((s.to.length?'Writing ':'Deleting ')+describe(s.key,s.to.length?s.to:s.from).name,done,steps.length||1);await this.write(s.key,s.to,s.from);done++;}}
  catch(e){throw Error(e.message+'; '+done+' of '+steps.length+' object changes verified. Reconnect and read before retrying.');}
  const result=await this.capture(progress);assert(result.size===after.size&&[...after].every(([k,d])=>result.has(k)&&same(d,result.get(k))),'Final sequence collection verification failed');return result;
 }
}
