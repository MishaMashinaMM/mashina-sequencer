/* SPDX-License-Identifier: GPL-3.0-only */
import {CMD,u14,DrumLibraryProtocol} from './drums-library-protocol.mjs';
export async function midiPorts(nav=navigator){
 if(globalThis.isSecureContext===false)throw Error('Open Web Library over HTTPS (or localhost on the same device). An HTTP LAN address cannot access Web MIDI.');
 if(!nav.requestMIDIAccess)throw Error('Web MIDI is unavailable. On Android, open this page in the full Chrome browser, not an in-app browser. Use HTTPS.');
 let access;
 try{access=await nav.requestMIDIAccess({sysex:true});}
 catch(e){throw Error('MIDI/SysEx access denied or unavailable. Allow MIDI access in Chrome site settings, connect FM1 using a USB data/OTG cable, then try again. '+(e.name||''));}
 if(access.sysexEnabled===false)throw Error('SysEx permission is required to transfer FM1 data. Allow MIDI/SysEx access in Chrome site settings.');
 const ins=[...access.inputs.values()].filter(p=>p.state!=='disconnected'),outs=[...access.outputs.values()].filter(p=>p.state!=='disconnected');
 if(!ins.length||!outs.length)throw Error('No USB MIDI input/output pair found. On Android, unlock the phone, check USB host/OTG support, use a data cable, and allow the USB device if prompted. If needed, use a powered USB hub. Reconnect and tap Connect FM1.');
 const pairs=[];for(const out of outs)for(const input of ins)pairs.push({out,input,name:(out.name||out.id)+' ↔ '+(input.name||input.id),rank:(out.name===input.name?4:0)+(/fm.?1|mashina|jiant|felucca|m.vave/i.test(out.name||'')?2:0)+(/fm.?1|mashina|jiant|felucca|m.vave/i.test(input.name||'')?1:0)});
 pairs.sort((a,b)=>b.rank-a.rank);return {access,pairs};
}
export async function openMidi(access,pair,{onDisconnect=()=>{},timeout=5000,commitTimeout=15000}={}){
 const {input,out}=pair;await input.open?.();await out.open?.();
 let pending=null,closed=false;const old=input.onmidimessage;
 function rejectPending(error){if(pending){const p=pending;pending=null;clearTimeout(p.timer);p.reject(error);}}
 function close(){if(closed)return;closed=true;input.onmidimessage=old;access.removeEventListener?.('statechange',changed);rejectPending(Error('MIDI connection closed'));}
 function changed(){if(input.state==='disconnected'||out.state==='disconnected'){close();onDisconnect();}}
 access.addEventListener?.('statechange',changed);
 input.onmidimessage=e=>{
  if(!pending||closed)return;
  const d=Uint8Array.from(e.data||[]);if(d.length<8||d[0]!==240||d[1]!==125||d[2]!==70||d[3]!==76||d[4]!==CMD||d.at(-1)!==247)return;
  const a=d.slice(5,-1),q=pending.args;
  if(a[0]!==q[0])return;
  if(!a[1]&&(q[0]===2||q[0]===4)&&(a.length<6||u14(a,2)!==u14(q,1)||(q[0]===2&&u14(a,4)!==u14(q,3))||(q[0]===4&&u14(a,4)!==u14(q,3)+q[5])))return;
  const p=pending;pending=null;clearTimeout(p.timer);p.resolve(a);
 };
 function exchange(args){
  if(closed||input.state==='disconnected'||out.state==='disconnected')return Promise.reject(Error('USB MIDI disconnected'));
  if(pending)return Promise.reject(Error('Another MIDI request is active'));
  return new Promise((resolve,reject)=>{
   const timer=setTimeout(()=>{rejectPending(Error('FM1 timed out on operation '+args[0]+'; no automatic retry'));},(args[0]===5||args[0]===8||args[0]===10||args[0]===12||args[0]===16||args[0]===18||args[0]===19||args[0]===20||args[0]===21)?commitTimeout:timeout);
   pending={args,timer,resolve,reject};
   try{out.send([240,125,70,76,CMD,...args,247]);}catch(e){rejectPending(e);}
  });
 }
 return {name:pair.name,protocol:new DrumLibraryProtocol(exchange),close,get connected(){return !closed&&input.state!=='disconnected'&&out.state!=='disconnected';}};
}
