/* SPDX-License-Identifier: GPL-3.0-only
 * Optional screen wake lock, held only while an operation is active.
 * Never abort a flash write solely because the page becomes hidden.
 */
export function transferScreen(nav=navigator,doc=document,notice=()=>{}){
 let active=false,lock=null,requesting=false,epoch=0;
 async function acquire(){
  if(!active||doc.visibilityState==='hidden'||lock||requesting)return;
  if(!nav.wakeLock?.request){notice('Keep this tab open and the screen awake manually.');return;}
  const generation=epoch;requesting=true;
  try{
   const next=await nav.wakeLock.request('screen');
   if(!active||epoch!==generation||doc.visibilityState==='hidden'){await next.release();return;}
   lock=next;notice('Screen wake lock active. Keep this tab in the foreground.');
   next.addEventListener('release',()=>{if(lock===next){lock=null;if(active)notice('Screen wake lock released. Keep the screen awake manually.');}});
  }catch{if(active)notice('Screen wake lock unavailable. Keep the screen awake manually.');}
  finally{requesting=false;if(active&&epoch!==generation)void acquire();}
 }
 function visibility(){
  if(!active)return;
  if(doc.visibilityState==='hidden')notice('Transfer active. Return to this tab immediately; do not unplug FM1.');
  else void acquire();
 }
 return {
  start(){active=true;epoch++;doc.addEventListener('visibilitychange',visibility);notice('Keep FM1 connected and this tab visible.');void acquire();},
  stop(){active=false;epoch++;doc.removeEventListener('visibilitychange',visibility);const held=lock;lock=null;if(held)void held.release().catch(()=>{});notice('');}
 };
}
export function downloadJSON(data,filename,pretty=false){
 const url=URL.createObjectURL(new Blob([JSON.stringify(data,null,pretty?2:0)],{type:'application/json'}));
 const a=document.createElement('a');a.href=url;a.download=filename;a.hidden=true;document.body.append(a);
 try{a.click();}finally{a.remove();setTimeout(()=>URL.revokeObjectURL(url),60000);}
}
