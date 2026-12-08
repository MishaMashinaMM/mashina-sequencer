// SPDX-License-Identifier: GPL-3.0-only
import {SAMPLE_SLOTS,SAMPLE_RATES,emptySamples,stageSample,sampleBudget,encodeSampleBank,decodeSampleBank} from './drums-sample-core.mjs';
import {downloadJSON} from './drums-library-mobile.mjs';
const el=(tag,txt)=>{const n=document.createElement(tag);if(txt!==undefined)n.textContent=txt;return n;};
const $=id=>document.getElementById(id);
const bytes=n=>n.toLocaleString('en-US')+' B';
const kib=n=>(n/1024).toFixed(2)+' KiB';
const PLANNING_CAPACITY=392704; // Not a device-reported capacity; never used to authorize writes.
let audio=null;
async function decode(file,rate){
  if(file.size>32*1024*1024)throw Error('Audio file exceeds 32 MiB. Trim it to a short sample before importing.');
  audio??=new AudioContext();
  const original=await audio.decodeAudioData(await file.arrayBuffer());
  const length=Math.max(1,Math.round(original.duration*rate));
  if(length>PLANNING_CAPACITY)throw Error('This sample is too long for the entire FM1 sample bank. Trim it or choose a lower sample rate.');
  const offline=new OfflineAudioContext(1,length,rate);
  const src=offline.createBufferSource();
  src.buffer=original;src.connect(offline.destination);src.start();
  const mono=(await offline.startRendering()).getChannelData(0);
  const pcm=new Int8Array(length);
  for(let i=0;i<length;i++)pcm[i]=Math.max(-128,Math.min(127,Math.round(mono[i]*128)));
  const name=file.name.replace(/\.[^.]+$/,'').replace(/[^ -~]/g,'_').trim().slice(0,16)||'SAMPLE';
  return {name,rate,pcm};
}
function fromJSON(j){
  if(j?.format!=='mashina-drums-samples'||j.version!==1||!Array.isArray(j.slots)||j.slots.length!==SAMPLE_SLOTS)throw Error('Invalid sample collection');
  let result=emptySamples();
  for(let i=0;i<SAMPLE_SLOTS;i++){
    const s=j.slots[i];if(s===null)continue;
    if(!s||typeof s.pcm!=='string')throw Error('Invalid sample data');
    if(s.pcm.length>Math.ceil(PLANNING_CAPACITY/3)*4)throw Error('Sample exceeds maximum bank size');
    const raw=atob(s.pcm),pcm=Int8Array.from(raw,c=>c.charCodeAt(0));
    result=stageSample(result,i,{name:s.name,rate:s.rate,pcm});
  }
  return result;
}
function toJSON(slots){
  return {format:'mashina-drums-samples',version:1,slots:slots.map(s=>s?{name:s.name,rate:s.rate,pcm:btoa(Array.from(s.pcm,x=>String.fromCharCode(x&255)).join(''))}:null)};
}
export function initSamples(bridge){
  if(!$('sample-rows'))return {setCapability:()=>{}};
  let slots=emptySamples(),target=0,working=false,preview=null,capacity=PLANNING_CAPACITY,deviceCap=null,externalBusy=false;
  const status=s=>$('sample-status').textContent=s;
  function render(){
    const b=sampleBudget(slots,capacity);
    $('sample-count').textContent=b.count+' / '+SAMPLE_SLOTS+' slots';
    $('sample-meter').max=capacity;
    $('sample-capacity-note').textContent=deviceCap?'Connected FM1 reports '+bytes(capacity)+' usable audio bytes. '+(deviceCap.writable?'Ready for sample transfers.':'Sample storage is locked.'):'Offline planning limit only; connect to verify actual sample capacity.';
    $('sample-meter').value=Math.min(b.used,b.capacity);
    $('sample-used').textContent=kib(b.used)+' / '+kib(b.capacity)+' ('+bytes(b.used)+')';
    $('sample-free').textContent=b.fits?kib(b.remaining)+' free':kib(b.over)+' over budget';
    $('sample-meter').parentElement.classList.toggle('over',!b.fits);
    const rows=$('sample-rows');rows.replaceChildren();
    for(const entry of b.entries){
      const i=entry.slot-1,s=slots[i],tr=el('tr'),name=el('input'),td=el('td');
      name.value=s?.name??'';name.placeholder='EMPTY';name.maxLength=16;name.disabled=!s||working||externalBusy;
      name.setAttribute('aria-label','Sample '+entry.slot+' name');
      name.onchange=()=>{try{slots=stageSample(slots,i,{...s,name:name.value.trim()});render();}catch(e){status(e.message);name.value=s.name;}};
      td.append(name);tr.append(el('td',String(entry.slot).padStart(2,'0')),td,
        el('td',s?(s.rate/1000)+' kHz':'—'),el('td',s?entry.seconds.toFixed(3)+' s':'—'),el('td',bytes(entry.bytes)));
      const actions=el('td'),row=el('div');row.className='row';
      function button(label,run,disabled=false){const b=el('button',label);b.disabled=disabled||working||externalBusy;b.onclick=run;row.append(b);}
      button(s?'Replace':'Import',()=>{target=i;$('sample-replace-file').click();});
      button('Play',async()=>{try{audio??=new AudioContext();await audio.resume();if(preview){try{preview.stop();}catch{}}
        const buffer=audio.createBuffer(1,s.pcm.length,s.rate);buffer.copyToChannel(Float32Array.from(s.pcm,x=>x/128),0);
        preview=audio.createBufferSource();preview.buffer=buffer;preview.connect(audio.destination);preview.start();
      }catch(e){status(e.message);}},!s);
      button('Clear',()=>{slots=stageSample(slots,i,null);render();},!s);
      actions.append(row);tr.append(actions);Array.from(tr.cells).forEach((cell,j)=>cell.dataset.label=['Slot','Name','Rate','Duration','Size','Actions'][j]);rows.append(tr);
    }
    for(const id of ['sample-add','sample-open','sample-save','sample-usb','sample-factory','sample-clear','sample-rate'])$(id).disabled=working||externalBusy;
    $('sample-usb').disabled=working||externalBusy||!b.fits;
    $('sample-read').disabled=working||externalBusy||!deviceCap;
    $('sample-write').disabled=working||externalBusy||!deviceCap?.writable||!b.fits;
    $('sample-write').title=b.fits?'Replace the entire sample bank':'Sample bank exceeds capacity';
  }
  async function task(fn){if(working||externalBusy)return;working=true;render();try{await fn();}catch(e){status(e.message);}finally{working=false;render();}}
  $('sample-add').onclick=()=>$('sample-files').click();
  $('sample-files').onchange=e=>{const files=Array.from(e.target.files);e.target.value='';if(!files.length)return;task(async()=>{
    const free=slots.flatMap((s,i)=>s===null?[i]:[]);if(files.length>free.length)throw Error('Only '+free.length+' empty sample slots remain. No files added.');
    let next=slots.slice();const rate=+$('sample-rate').value;
    for(let i=0;i<files.length;i++)next=stageSample(next,free[i],await decode(files[i],rate));
    slots=next;const b=sampleBudget(slots,capacity);status(b.fits?'Imported '+files.length+' sample(s).':'Imported for offline editing; '+bytes(b.over)+' over capacity. No samples truncated.');
  });};
  $('sample-replace-file').onchange=e=>{const file=e.target.files[0];e.target.value='';if(!file)return;const i=target;task(async()=>{
    slots=stageSample(slots,i,await decode(file,+$('sample-rate').value));status('Staged sample '+(i+1)+'.');
  });};
  $('sample-open').onclick=()=>$('sample-collection').click();
  $('sample-collection').onchange=e=>{
    const file=e.target.files[0];e.target.value='';if(!file)return;
    task(async()=>{
      // Android file providers often label .SMP as generic binary data.
      // Recognize the extension case-insensitively; the decoder validates
      // the actual format, checksums, slot metadata and negotiated capacity.
      const binary=/\.smp$/i.test(file.name);
      let next;
      if(binary){
        if(file.size<512||file.size>512+capacity)throw Error('Invalid sample bank size or bank exceeds current sample capacity');
        next=decodeSampleBank(new Uint8Array(await file.arrayBuffer()),capacity);
      }else{
        next=fromJSON(JSON.parse(await file.text()));
      }
      if(slots.some(Boolean)&&!confirm('Replace the offline sample collection?'))return;
      slots=next;status((binary?'SMP bank loaded: '+file.name:'Collection loaded')+'. No device changes.');
    });
  };
  $('sample-save').onclick=()=>{try{const j=toJSON(slots);downloadJSON(j,'mashina-sequencer-samples.json');status('Sample collection download requested.');}catch(e){status(e.message);}};
  $('sample-usb').onclick=()=>{try{
    const data=encodeSampleBank(slots,capacity);
    let name=prompt('Name this sample bank. Copy it into MASHINA-SEQUENCER on your FAT32 stick.','BANK.SMP');
    if(name===null)return;name=name.trim();
    if(!name||/[<>:"/\\|?*\x00-\x1f]/.test(name))throw Error('Invalid sample bank filename');
    if(!/\.smp$/i.test(name))name+='.SMP';
    if(name.length>255||name.length<=4)throw Error('Invalid sample bank filename');
    const url=URL.createObjectURL(new Blob([data],{type:'application/octet-stream'})),a=el('a');a.href=url;a.download=name;a.hidden=true;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),60000);
    status('Copy '+name+' into MASHINA-SEQUENCER on the FAT32 USB stick. This export does not change FM1.');
  }catch(e){status(e.message);}};
  $('sample-factory').onclick=()=>task(async()=>{
    if(slots.some(Boolean)&&!confirm('Replace staged samples with the starter collection? Save your current collection first. FM1 is not changed until Write to FM1.'))return;
    const response=await fetch('starter-samples.json',{cache:'no-cache'});if(!response.ok)throw Error('Starter collection unavailable: '+response.status);
    const next=fromJSON(await response.json());if(!sampleBudget(next,capacity).fits)throw Error('Starter collection exceeds device capacity');
    slots=next;status('Factory samples staged. Write to FM1 to restore the device.');
  });
  $('sample-clear').onclick=()=>{if(slots.some(Boolean)&&!confirm('Clear all staged samples?'))return;slots=emptySamples();render();status('Sample staging cleared.');};
  $('sample-read').onclick=async()=>{
    if(!deviceCap||working||externalBusy)return;
    if(slots.some(Boolean)&&!(await bridge.question('Read device samples?','Replace the staged sample collection with the current FM1 bank? Save your collection first if needed.','Read samples')))return;
    await bridge.task('Read FM1 samples',async()=>{
      const link=bridge.connection(),r=await link.protocol.readSampleBank(bridge.progress);
      if(!link.connected)throw Error('FM1 disconnected');
      slots=decodeSampleBank(r.data,capacity);status('Read and verified sample bank.');
    });
  };
  $('sample-write').onclick=async()=>{
    if(!deviceCap?.writable||working||externalBusy)return;
    const data=encodeSampleBank(slots,capacity);
    if(!(await bridge.question('Replace FM1 sample bank?','All 16 sample slots will be replaced by this collection, including empty slots. Existing kits keep their slot numbers but may sound different. Save the original samples first using Read FM1 and Save collection. Stop external sequencers and automated playback before writing. FM1 enters PANIC and ignores notes during the transfer. This overwrites the only sample bank; an interrupted transfer can erase your collection. Save your new collection as well before writing. Keep FM1 powered and connected. On a phone, keep Chrome visible and the screen awake.','Write samples')))return;
    await bridge.task('Write FM1 samples',async()=>{
      const link=bridge.connection();
      try{
        const before=await link.protocol.readSampleBank(bridge.progress);
        const result=await link.protocol.writeSampleBank(data,before.fingerprint,bridge.progress);
        decodeSampleBank(result.data,capacity);
        status('Sample bank written and verified. Ready to play.');
      }catch(e){
        // A lost reply or interrupted overwrite is ambiguous; inspect before retrying.
        deviceCap=null;status('Transfer stopped. Reconnect and restore the saved sample collection if necessary. '+e.message);throw e;
      }
    });
  };
  render();
  return {setCapability(cap){deviceCap=cap;capacity=cap?.capacity??PLANNING_CAPACITY;render();},setBusy(value){externalBusy=value;render();}};
}
