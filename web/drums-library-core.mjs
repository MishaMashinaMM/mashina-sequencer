/* SPDX-License-Identifier: GPL-3.0-only
 * MASHINA DRUMS portable library workspace. All records retain their exact
 * firmware bytes; no dependence on the synthesizer's file formats.
 */
import {KIND,crc32} from './drums-library-protocol.mjs';
export {KIND,crc32};
export const SIZE=[5020,1184,380],COUNT=[1,32,32],FORMAT='MASHINA-DRUMS',VERSION=1;
export const USER_COUNT=16,LIBRARY_COUNT=16,KIT_COUNT=32,SNAPSHOT_COUNT=65;
export const zero=k=>new Uint8Array(SIZE[k]);
export const equal=(a,b)=>a.length===b.length&&a.every((x,i)=>x===b[i]);
const invariant=(ok,msg)=>{if(!ok)throw Error(msg);};
export const label=(k,id)=>k===KIND.KIT?(id<USER_COUNT?'USER ':'LIBRARY ')+String(id+1).padStart(3,'0'):k===KIND.PROJECT?'P'+(Math.floor(id/4)+1)+':'+String.fromCharCode(65+id%4):'Current performance';
export const nameOf=(k,d)=>k===KIND.CURRENT?'Current performance':!d[0]?'EMPTY':String.fromCharCode(...d.slice(k===KIND.KIT?4:8,k===KIND.KIT?20:24)).split('\0')[0].trimEnd();
export function renamed(k,data,name){
 invariant(k!==KIND.CURRENT&&data[0]===1,'Choose a populated slot');
 invariant(typeof name==='string'&&name.trim().length>0&&name.length<=16&&/^[\x20-\x7e]+$/.test(name),'Name must be 1–16 printable ASCII characters');
 const out=data.slice(),off=k===KIND.KIT?4:8;out.fill(0,off,off+16);out.set(new TextEncoder().encode(name.trim()),off);return out;
}
export const refs=d=>d[0]?Array.from(d.slice(1,5)).filter(x=>x!==255):[];
export const references=(snap,id)=>snap.projects.flatMap((p,i)=>refs(p).includes(id)?[i]:[]);
export const currentRefs=d=>Array.from({length:4},(_,i)=>d[i*1196+1190]).filter(Boolean).map(x=>x-1);
export function record(k,d,validate){
 invariant(d instanceof Uint8Array&&d.length===SIZE[k],'Wrong DRUMS record size');
 invariant(validate(k,d),'Invalid DRUMS record');
 return d;
}
export function envelope(k,d){return {crc32:crc32(d).toString(16).padStart(8,'0'),hex:Array.from(d,x=>x.toString(16).padStart(2,'0')).join('')};}
function unpackBytes(k,x){
 invariant(x&&typeof x.hex==='string'&&x.hex.length===SIZE[k]*2&&/^[0-9a-f]+$/i.test(x.hex)&&typeof x.crc32==='string'&&/^[0-9a-f]{8}$/i.test(x.crc32),'Invalid JSON record');
 const d=Uint8Array.from(x.hex.match(/../g),s=>parseInt(s,16));invariant(crc32(d)===parseInt(x.crc32,16),'JSON checksum mismatch');return d;
}
export function unpack(k,x,validate){return record(k,unpackBytes(k,x),validate);}
// Project bundles carry exact dependencies separately from source slot numbers.
// Validate a normalized copy of old records before remapping to destination slots.
function portableProject(x,validate){
 const d=unpackBytes(KIND.PROJECT,x);
 if(!d[0])return record(KIND.PROJECT,d,validate);
 invariant(Array.from(d.slice(1,5)).every(id=>id===255||id<64),'Invalid source kit reference');
 const normalized=d.slice();for(let t=0;t<4;t++)if(normalized[1+t]!==255)normalized[1+t]=t;
 record(KIND.PROJECT,normalized,validate);return d;
}
const document=(type,body)=>({format:FORMAT,version:VERSION,protocol:5,type,...body});
const checkDoc=(j,type)=>invariant(j&&j.format===FORMAT&&j.version===VERSION&&j.protocol===5&&(!type||j.type===type),'Not a supported MASHINA DRUMS JSON file');
export function kitItem(data,origin='Collection',sourceSlot=null){
 invariant(data[0]===1,'Empty kits cannot be collected');return {data:data.slice(),origin,sourceSlot};
}
export function projectItem(data,kits,origin='Collection',sourceSlot=null){
 invariant(data[0]===1,'Empty sections cannot be collected');
 return {data:data.slice(),dependencies:Array.from(data.slice(1,5),id=>id===255?null:kitItem(kits[id],label(KIND.KIT,id),id)),origin,sourceSlot};
}
const sourceId=x=>Number.isInteger(x)&&x>=0&&x<64?x:null;
const itemToJSON=x=>({name:nameOf(KIND.KIT,x.data),sourceSlot:x.sourceSlot,record:envelope(KIND.KIT,x.data)});
function itemFromJSON(x,validate,origin){const d=unpack(KIND.KIT,x?.record,validate);return kitItem(d,origin,sourceId(x.sourceSlot));}
export function collectionJSON(items){return document('kit-collection',{kits:items.map(itemToJSON)});}
export function projectsJSON(items){return document('project-collection',{sections:items.map(x=>({name:nameOf(KIND.PROJECT,x.data),sourceSlot:x.sourceSlot,record:envelope(KIND.PROJECT,x.data),dependencies:x.dependencies.map(d=>d?itemToJSON(d):null)}))});}
export function importCollection(j,validate,origin='Imported'){
 checkDoc(j);
 if(j.type==='backup'){
  invariant(Array.isArray(j.kits)&&(j.kits.length===KIT_COUNT||j.kits.length===64)&&Array.isArray(j.projects)&&j.projects.length===32,'Incomplete backup');
  if(j.kits.length===KIT_COUNT){const s=importBackup(j,validate);return {kits:s.kits.flatMap((d,i)=>d[0]?[kitItem(d,label(KIND.KIT,i),i)]:[]),projects:s.projects.flatMap((d,i)=>d[0]?[projectItem(d,s.kits,label(KIND.PROJECT,i),i)]:[])};}
  // Never restore the older physical geometry. Extract checked portable records.
  const kits=j.kits.map(x=>unpack(KIND.KIT,x,validate));
  const oldLabel=i=>(i<32?'USER ':'LIBRARY ')+String(i+1).padStart(3,'0');
  const projects=j.projects.flatMap((x,i)=>{const d=portableProject(x,validate);if(!d[0])return [];
   const dependencies=Array.from(d.slice(1,5),id=>id===255?null:kitItem(kits[id],oldLabel(id),id));
   return [{data:d,dependencies,origin,sourceSlot:i}];
  });
  return {kits:kits.flatMap((d,i)=>d[0]?[kitItem(d,oldLabel(i),i)]:[]),projects};
 }
 if(j.type==='kit-collection'){
  invariant(Array.isArray(j.kits)&&j.kits.length<=4096,'Invalid or oversized kit collection');
  return {kits:j.kits.map(x=>itemFromJSON(x,validate,origin)),projects:[]};
 }
 if(j.type==='project-collection'){
  invariant(Array.isArray(j.sections)&&j.sections.length<=1024,'Invalid or oversized project collection');
  return {kits:[],projects:j.sections.map(x=>{
   const data=portableProject(x.record,validate);
   invariant(data[0]===1&&Array.isArray(x.dependencies)&&x.dependencies.length===4,'Invalid project bundle');
   const dependencies=x.dependencies.map((d,t)=>{invariant((d===null)===(data[1+t]===255),'Missing or unexpected project dependency');return d===null?null:itemFromJSON(d,validate,origin);});
   return {data,dependencies,origin,sourceSlot:Number.isInteger(x.sourceSlot)&&x.sourceSlot>=0&&x.sourceSlot<32?x.sourceSlot:null};
  })};
 }
 throw Error('Unsupported DRUMS JSON type');
}
export function cloneSnapshot(s){return {kits:s.kits.map(d=>d.slice()),projects:s.projects.map(d=>d.slice()),current:s.current.slice()};}
export function validateSnapshot(s,validate){
 invariant(s&&s.kits.length===KIT_COUNT&&s.projects.length===32,'Incomplete backup');
 s.kits.forEach((d,i)=>{record(KIND.KIT,d,validate);invariant(i<USER_COUNT||d[0]===1,'LIBRARY slots must be populated');});
 s.projects.forEach((d,i)=>{record(KIND.PROJECT,d,validate);for(const id of refs(d))invariant(s.kits[id]?.[0]===1,label(KIND.PROJECT,i)+' references an empty kit');});
 record(KIND.CURRENT,s.current,validate);return s;
}
export function backupJSON(s){return document('backup',{kits:s.kits.map(d=>envelope(KIND.KIT,d)),projects:s.projects.map(d=>envelope(KIND.PROJECT,d)),current:envelope(KIND.CURRENT,s.current)});}
export function importBackup(j,validate){
 checkDoc(j,'backup');invariant(Array.isArray(j.kits)&&j.kits.length===KIT_COUNT&&Array.isArray(j.projects)&&j.projects.length===32,'Backup geometry differs: use Import JSON to extract portable kits/projects from older 32+32 backups.');
 return validateSnapshot({kits:j.kits.map(d=>unpack(KIND.KIT,d,validate)),projects:j.projects.map(d=>unpack(KIND.PROJECT,d,validate)),current:unpack(KIND.CURRENT,j.current,validate)},validate);
}
export function getRecord(s,k,id){return k===KIND.KIT?s.kits[id]:k===KIND.PROJECT?s.projects[id]:s.current;}
export function setRecord(s,k,id,d){if(k===KIND.KIT)s.kits[id]=d.slice();else if(k===KIND.PROJECT)s.projects[id]=d.slice();else s.current=d.slice();}
export async function capture(protocol,validate,progress=()=>{}){
 const s={kits:[],projects:[],current:null};let n=0;
 for(const [k,dest] of [[KIND.KIT,s.kits],[KIND.PROJECT,s.projects]]){
  for(let i=0;i<COUNT[k];i++){progress('Reading '+label(k,i),n,SNAPSHOT_COUNT);const r=await protocol.read(k,i);dest.push(record(k,r.data,validate).slice());n++;}
 }
 progress('Reading current performance',n,SNAPSHOT_COUNT);s.current=record(KIND.CURRENT,(await protocol.read(KIND.CURRENT,0)).data,validate).slice();progress('Verified snapshot',SNAPSHOT_COUNT,SNAPSHOT_COUNT);return validateSnapshot(s,validate);
}
export function matchingSlots(item,s){return s.kits.flatMap((d,i)=>equal(d,item.data)?[i]:[]);}
export function remapProject(item,slots,s,validate){
 invariant(slots.length===4,'Four track positions required');
 const d=item.data.slice();
 item.dependencies.forEach((dep,t)=>{
  if(!dep){invariant(slots[t]===255,'Unassigned track must remain unassigned');d[1+t]=255;}
  else{const id=slots[t];invariant(Number.isInteger(id)&&id>=0&&id<KIT_COUNT&&equal(s.kits[id],dep.data),'T'+(t+1)+' needs its matching kit in the selected destination. Queue that kit first.');d[1+t]=id;}
 });
 return record(KIND.PROJECT,d,validate);
}
export function planChanges(before,after,validate,{restoreCurrent=false}={}){
 validateSnapshot(after,validate);
 const steps=[];
 const add=(k,id)=>{const from=getRecord(before,k,id),to=getRecord(after,k,id);if(!equal(from,to))steps.push({kind:k,id,from:from.slice(),to:to.slice(),refs:k===KIND.KIT?references(before,id):[]});};
 // Create/replace kits before project writes. Remove USER kits only after
 // their old references have been removed by the requested project edits.
 for(let i=0;i<KIT_COUNT;i++)if(after.kits[i][0])add(KIND.KIT,i);
 for(let i=0;i<32;i++)add(KIND.PROJECT,i);
 // Move the live associations before clearing their old USER slots.
 if(restoreCurrent)add(KIND.CURRENT,0);
 for(let i=0;i<USER_COUNT;i++)if(!after.kits[i][0])add(KIND.KIT,i);
 // A deleted kit can still be associated with a live track. Do not silently
 // erase the association in RAM. Require the user to select another kit or
 // include a restore whose current associations are valid.
 for(const st of steps)if(st.kind===KIND.KIT&&!st.to[0])invariant(!currentRefs(restoreCurrent?after.current:before.current).includes(st.id),'Cannot clear '+label(st.kind,st.id)+': a current track is associated with it. Load another kit first or restore a matching performance.');
 return steps;
}
export async function applyChanges(protocol,before,after,validate,{restoreCurrent=false,allowReferenced=false,progress=()=>{}}={}){
 const steps=planChanges(before,after,validate,{restoreCurrent});
 if(steps.some(s=>s.refs.length&&s.to[0])&&!allowReferenced)throw Error('Explicit approval required for replacing referenced kits');
 // Compare every saved record before changing anything. This prevents a
 // stale project map from authorizing an unintended shared-kit replacement.
 // Current RAM is also checked if it is to be restored or a kit erased.
 let verified=0;const done=[];let active=null;
 try{
  for(const k of [KIND.KIT,KIND.PROJECT,KIND.CURRENT]){
   if(k===KIND.CURRENT&&!restoreCurrent&&!steps.some(s=>s.kind===KIND.KIT&&!s.to[0]))continue;
   for(let id=0;id<COUNT[k];id++){
    progress('Preflight '+label(k,id),verified,SNAPSHOT_COUNT+steps.length);
    const r=await protocol.read(k,id);invariant(equal(r.data,getRecord(before,k,id)),'Device changed at '+label(k,id)+'; refresh and review the queue before writing');verified++;
   }
  }
  for(const st of steps){
   active=st;progress('Writing '+label(st.kind,st.id),verified+done.length,SNAPSHOT_COUNT+steps.length);
   await protocol.write(st.kind,st.id,st.to,crc32(st.from),{allowReferenced:allowReferenced&&st.kind===KIND.KIT&&!!st.to[0]});done.push(st);active=null;
  }
  progress('All changes verified',SNAPSHOT_COUNT+steps.length,SNAPSHOT_COUNT+steps.length);return done;
 }catch(error){const e=Error(error.message+'; '+done.length+' of '+steps.length+' writes verified'+(active?'; last attempted '+label(active.kind,active.id)+' — state may be uncertain. Refresh before retrying.':' — no further writes attempted.'));e.done=done;e.active=active;e.cause=error;throw e;}
}
export function factoryExport(s){
 invariant(s.kits.slice(0,USER_COUNT).every(d=>d[0]),'All 16 USER slots must contain the refined factory kits');
 return collectionJSON(s.kits.slice(0,USER_COUNT).map((d,i)=>kitItem(d,label(KIND.KIT,i),i)));
}
