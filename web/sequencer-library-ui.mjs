/* SPDX-License-Identifier: GPL-3.0-only */
import {SequenceProtocol,describe,sequenceJSON,importSequences,renameObject,subset,planRestore,validateObjects,binaryJSON,binaryFromJSON} from './sequencer-library-core.mjs';
import {backupJSON,importBackup,capture,applyChanges,planChanges,equal} from './drums-library-core.mjs';
import {encodeSampleBank,decodeSampleBank} from './drums-sample-core.mjs';
const $=id=>document.getElementById(id);
const el=(tag,t)=>{const n=document.createElement(tag);if(t!==undefined)n.textContent=t;return n;};
const SAMPLE_MAX=392704;
const format='MASHINA-SEQUENCER-COMPLETE';
export function fullJSON(kits,sequences,samples){
 return {format,version:1,kits:backupJSON(kits),sequences:sequenceJSON(sequences),samples:binaryJSON(samples)};
}
export function importFull(j,validate,capacity=SAMPLE_MAX){
 if(j?.format!==format||j.version!==1)throw Error('Not a complete SEQUENCER backup');
 const kits=importBackup(j.kits,validate),sequences=importSequences(j.sequences),raw=binaryFromJSON(j.samples,512+capacity);
 const samples=encodeSampleBank(decodeSampleBank(raw,capacity),capacity);
 return {kits,sequences,samples};
}
export async function captureComplete(p,validate,progress=()=>{}){
  const seq=new SequenceProtocol(p),cap=await p.sampleCapability();
  const sequences=await seq.capture(progress);
  const kits=await capture(p,validate,progress);
  const raw=await p.readSampleBank(progress),samples=encodeSampleBank(decodeSampleBank(raw.data,cap.capacity),cap.capacity);
  // Verify the sequence catalog did not change while reading other domains.
  const again=await seq.capture(progress);
  if(again.size!==sequences.size||[...sequences].some(([k,d])=>!again.has(k)||!equal(d,again.get(k))))throw Error('Sequences changed during backup; no file saved');
  return {kits,sequences,samples,fingerprint:raw.fingerprint,capacity:cap.capacity};
 }
export async function restoreComplete(p,validate,before,desired,progress=()=>{}){
    // Check all domains again after confirmation before the first write.
    const a=await captureComplete(p,validate,progress);
    if(!equal(a.samples,before.samples)||a.sequences.size!==before.sequences.size||[...before.sequences].some(([k,d])=>!a.sequences.has(k)||!equal(d,a.sequences.get(k)))||a.kits.kits.some((d,i)=>!equal(d,before.kits.kits[i]))||!equal(a.kits.current,before.kits.current))throw Error('FM1 changed after preflight; no writes performed');
    await applyChanges(p,a.kits,desired.kits,validate,{restoreCurrent:true,allowReferenced:true,progress:progress});
    const result=await new SequenceProtocol(p).restore(a.sequences,desired.sequences,progress);
    if(!equal(a.samples,desired.samples)){
     const written=await p.writeSampleBank(desired.samples,a.fingerprint,progress);
     const normalized=encodeSampleBank(decodeSampleBank(written.data,a.capacity),a.capacity);
     if(!equal(normalized,desired.samples))throw Error('Sample restore readback mismatch');
    }
    const kits=await capture(p,validate,progress);
    if(kits.kits.some((d,i)=>!equal(d,desired.kits.kits[i])))throw Error('Kit verification failed');
    // LIVE global filter also belongs to the current performance; when
    // the saved LIVE record differs, the restored LIVE setting wins.
    await new SequenceProtocol(p).saveCurrent(kits.current);
    return {kits,sequences:result};
}

export function initSequences(bridge){
 if(!$('seq-rows'))return {render(){},reset(){}};
 let base=null,staged=null,selected=new Set(),full=null,sourceName='',page=0;
 const perPage=50;
 const conn=()=>bridge.connection();
 const protocol=()=>new SequenceProtocol(conn().protocol);
 function status(s){$('seq-status').textContent=s;}
 function reset(){base=null;selected.clear();render();}
 function set(m){base=new Map(m);staged=new Map(m);selected.clear();page=0;render();}
 function rows(){
  const q=$('seq-search').value.trim().toLowerCase(),filter=$('seq-kind').value;
  return [...(staged||[])].map(([k,d])=>describe(k,d)).filter(x=>(filter==='ALL'||x.kind===filter)&&(!q||[x.id,x.name,x.detail].some(v=>String(v).toLowerCase().includes(q)))).sort((a,b)=>a.key-b.key);
 }
 function render(){
  const busy=bridge.busy(),online=bridge.connected(),loaded=!!staged,all=rows();
  const pending=base&&staged?planRestore(base,staged).length:0;
  const counts={Pattern:0,Song:0,LIVE:0,Settings:0};for(const [k,d] of staged||[])counts[describe(k,d).kind]++;
  $('seq-summary').textContent=loaded?counts.Pattern+' patterns · '+counts.Song+' songs · '+counts.LIVE+' saved LIVE banks · '+counts.Settings+' settings records':'No sequence collection loaded.';
  $('seq-pending').textContent=base?pending+' staged changes':'Offline collection — read FM1 before writing.';
  page=Math.min(page,Math.max(0,Math.ceil(all.length/perPage)-1));
  $('seq-page').textContent=(all.length?page+1:0)+' / '+Math.ceil(all.length/perPage)+' · '+all.length+' results';
  $('seq-prev').disabled=busy||page===0;$('seq-next').disabled=busy||(page+1)*perPage>=all.length;
  const body=$('seq-rows');body.replaceChildren();
  for(const x of all.slice(page*perPage,(page+1)*perPage)){
   const tr=el('tr'),pick=el('input'),td=el('td');pick.type='checkbox';pick.checked=selected.has(x.key);pick.disabled=busy;pick.setAttribute('aria-label','Select '+x.name);pick.onchange=()=>{if(pick.checked)selected.add(x.key);else selected.delete(x.key);render();};td.append(pick);
   const n=el('td');
   if(x.kind==='Pattern'||x.kind==='Song'){
    const input=el('input');input.value=x.name;input.maxLength=16;input.disabled=busy;input.setAttribute('aria-label','Rename '+x.name);
    input.onchange=()=>{try{staged.set(x.key,renameObject(x.key,staged.get(x.key),input.value));render();status('Name changed in the staged collection.');}catch(e){input.value=x.name;status(e.message);}};n.append(input);
   }else n.textContent=x.name;
   tr.append(td,el('td',x.kind),el('td',String(x.id)),n,el('td',x.detail),el('td',!base?'Offline':!base.has(x.key)?'New':equal(staged.get(x.key),base.get(x.key))?'Saved':'Changed'));Array.from(tr.cells).forEach((cell,j)=>cell.dataset.label=['Select','Type','ID','Name','Contents','Status'][j]);body.append(tr);
  }
  for(const [id,disabled] of Object.entries({'seq-read':!online,'seq-open':false,'seq-merge':!loaded,'seq-save':!loaded,'seq-export':!selected.size,'seq-select-all':!all.length,'seq-delete':!selected.size,'seq-undo':!base||!pending,'seq-write':!online||!base||!pending,'full-save':!online,'full-open':!bridge.ready(),'full-write':!online||!full}))$(id).disabled=busy||disabled;
  $('full-info').textContent=full?sourceName+' · '+full.sequences.size+' sequencer records · '+full.kits.kits.filter(d=>d[0]).length+' kits · '+(full.samples.length-512)+' audio bytes':'No complete backup selected.';
 }
 const act=(id,fn)=>$(id).onclick=async()=>{if(bridge.busy())return;try{await fn();}catch(e){bridge.error(e);}};
 async function captureAll(progress){return captureComplete(conn().protocol,bridge.validate(),progress);}
 async function load(merge){
  const f=await bridge.readFile();if(!f)return;const m=importSequences(f.json);
  if(merge){
   const collisions=[...m].filter(([k,d])=>staged.has(k)&&!equal(d,staged.get(k)));
   if(collisions.length&&!(await bridge.question('Replace matching IDs?',collisions.length+' imported IDs already exist. Replacing a pattern also changes all songs and LIVE keys referencing that ID. Existing unrelated objects remain.','Merge collection')))return;
   const next=new Map([...staged,...m]);validateObjects(next);staged=next;
  }else{
   if(staged&&!(await bridge.question('Open sequence collection?','Replace the staged sequence collection. No FM1 writes until you explicitly write. If connected, omitted IDs will be deleted when writing.','Open collection')))return;
   staged=m;
  }
  selected.clear();page=0;render();status('Loaded '+f.name+' · '+m.size+' objects. No device changes.');
 }
 act('seq-read',async()=>{
  if(base&&staged&&planRestore(base,staged).length&&!(await bridge.question('Discard sequence changes?','Read saved data from FM1 and replace the staged collection.','Read FM1')))return;
  await bridge.task('Read sequences',async()=>{set(await protocol().capture(bridge.progress));status('Saved patterns, songs, LIVE and MIDI settings verified.');});
 });
 act('seq-open',()=>load(false));act('seq-merge',()=>load(true));
 act('seq-save',()=>bridge.download(sequenceJSON(staged),'mashina-sequencer-collection.json'));
 act('seq-export',()=>bridge.download(sequenceJSON(subset(staged,selected)),'mashina-sequencer-selected.json'));
 act('seq-select-all',()=>{for(const x of rows())selected.add(x.key);render();});
 act('seq-delete',async()=>{
  if(!(await bridge.question('Remove selected objects?','Remove '+selected.size+' objects from the staged collection. Referenced patterns cannot be removed without also removing or changing all referring objects.','Remove')))return;
  const next=new Map(staged);for(const k of selected)next.delete(k);validateObjects(next);staged=next;selected.clear();render();
 });
 act('seq-undo',()=>{staged=new Map(base);selected.clear();render();status('Staged sequence changes discarded.');});
 act('seq-write',async()=>{
  const steps=planRestore(base,staged);if(!steps.length)return;
  if(!(await bridge.question('Write sequence collection?','Stop transport, exit LIVE, save edited patterns/song/banks and release keys. Save a separate backup first. '+steps.length+' records will change ('+steps.filter(s=>!s.to.length).length+' deletions). Stable IDs are preserved. Each object is verified; this is not a single atomic collection transaction. Do not operate FM1 during transfer.','Write to FM1')))return;
  await bridge.task('Write sequences',async()=>{
   try{set(await protocol().restore(base,staged,bridge.progress));status('Sequence collection written and verified.');}
   catch(e){base=null;bridge.disconnect('Sequence transfer stopped. Reconnect and read actual data before retrying.');throw e;}
  });
 });
 $('seq-search').oninput=$('seq-kind').onchange=()=>{page=0;render();};
 $('seq-prev').onclick=()=>{if(page){page--;render();}};$('seq-next').onclick=()=>{page++;render();};
 act('full-save',async()=>{
  if((bridge.kitPending()||base&&staged&&planRestore(base,staged).length)&&!(await bridge.question('Discard staged changes?','The backup reads actual saved FM1 data, not staged changes. Save your staged collections first if needed.','Read backup')))return;
  let j=null;await bridge.task('Read complete FM1 backup',async()=>{const a=await captureAll(bridge.progress);j=fullJSON(a.kits,a.sequences,a.samples);set(a.sequences);bridge.setWorkspace(a.kits,false);});
  if(j)bridge.download(j,'mashina-sequencer-complete.json');
 });
 act('full-open',async()=>{
  const f=await bridge.readFile();if(!f)return;
  full=importFull(f.json,bridge.validate());sourceName=f.name;render();
 });
 act('full-write',async()=>{
  // Preflight all data and exact change lists before user confirmation.
  let before=null;const desired=full;
  await bridge.task('Read device before complete restore',async()=>{
   const a=await captureAll(bridge.progress);
   if(desired.samples.length>512+a.capacity)throw Error('Backup sample bank exceeds device capacity');
   planChanges(a.kits,desired.kits,bridge.validate(),{restoreCurrent:true});planRestore(a.sequences,desired.sequences);before=a;
  });
  if(!before)return;
  if(!(await bridge.question('Replace complete FM1 data?','This restores eight USER slots, current performance, all saved patterns/songs/LIVE/settings and the entire sample bank. Omitted objects and samples will be deleted. Save the device’s original complete backup first. Individual writes are verified, but the full restore is not atomic; a power loss during sample write can erase audio. Stop all external playback and do not use FM1 until done.','Write complete backup')))return;
  await bridge.task('Write complete backup',async()=>{
   const link=conn(),p=link.protocol;
   try{
    const {kits,sequences:result}=await restoreComplete(p,bridge.validate(),before,desired,bridge.progress);
    bridge.setWorkspace(kits,false);set(result);
    bridge.status('Complete backup restored, verified and saved on FM1.');
   }catch(e){base=null;bridge.disconnect('Restore stopped. Reconnect and inspect actual data before retrying.');throw e;}
  });
 });
 return {render,reset};
}
