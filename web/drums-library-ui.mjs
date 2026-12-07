/* SPDX-License-Identifier: GPL-3.0-only */
import {KIND,SIZE,USER_COUNT,KIT_COUNT,SNAPSHOT_COUNT,label,nameOf,renamed,zero,equal,kitItem,projectItem,collectionJSON,projectsJSON,importCollection,backupJSON,importBackup,cloneSnapshot,references,matchingSlots,remapProject,planChanges,applyChanges,capture,factoryExport} from './drums-library-core.mjs';
import {midiPorts,openMidi} from './drums-library-midi.mjs';
import {createValidator} from './drums-library-validator.mjs';
import {initSamples} from './drums-library-samples.mjs';
import {initSequences} from './sequencer-library-ui.mjs';
import {transferScreen,downloadJSON} from './drums-library-mobile.mjs';
const sampleWorkspace=initSamples({connection:()=>{if(!device?.connected)throw Error('Connect FM1 first');return device;},task,question,progress});
const $=id=>document.getElementById(id),el=(tag,text)=>{const n=document.createElement(tag);if(text!==undefined)n.textContent=text;return n;};
let validator=null,device=null,snapshot=null,base=null,restoreFile=null,restoreCurrent=false,offline=false,busy=false,tab='backup',kitSlot=0,projectSlot=0;
let kits=[],projects=[],selected=new Set(),anchor=-1,projectSelected=-1,kitPage=0,fileResolve=null,dragIds=null;
const status=s=>$('status').textContent=s;
const screen=transferScreen(navigator,document,message=>{$('screen-status').textContent=message;});
const touch=matchMedia('(pointer: coarse)').matches;
const sequenceWorkspace=initSequences({connection:()=>{if(!device?.connected)throw Error('Connect FM1 first');return device;},busy:()=>busy,ready:()=>!!validator,kitPending:queueCount,connected:()=>!!device?.connected&&!offline,validate:()=>validator.validate,task,question,progress,readFile,download,error:err,disconnect,setWorkspace,status});
const show=(id,on)=>$(id).hidden=!on;
const disable=(id,on)=>$(id).disabled=!!on;
const name=(k,d)=>d?nameOf(k,d):'—';
const pad=n=>String(n+1).padStart(3,'0');
const copy=d=>d.slice();
function showModal(title,message,actions=[],progress=false){
 const d=$('modal');$('modal-title').textContent=title;$('modal-body').replaceChildren();
 if(typeof message==='string')$('modal-body').textContent=message;else $('modal-body').append(message);
 $('modal-actions').replaceChildren();$('progress').hidden=!progress;$('operation-warning').hidden=!progress;d.dataset.kind=progress?'operation':title==='Operation stopped'?'error':'confirm';
 if(progress)$('progress').removeAttribute('value');
 for(const a of actions){const b=el('button',a.label);b.type='button';if(a.primary)b.className='primary';b.onclick=a.run;$('modal-actions').append(b);}
 if(!d.open)d.showModal();
}
function closeModal(){if($('modal').open)$('modal').close();}
$('modal').addEventListener('cancel',e=>{e.preventDefault();if(!busy){const b=$('modal-actions').querySelector('button');b?.click();}});
function progress(message,n,total){$('modal-body').textContent=message;$('progress').max=total;$('progress').value=n;}
function question(title,message,yes='Continue'){
 return new Promise(resolve=>showModal(title,message,[{label:'Cancel',run:()=>{closeModal();resolve(false);}},{label:yes,primary:true,run:()=>{closeModal();resolve(true);}}]));
}
function selectPort(pairs){return new Promise(resolve=>{
 const wrap=el('div'),s=el('select');for(let i=0;i<pairs.length;i++){const o=el('option',pairs[i].name);o.value=i;s.append(o);}wrap.append(el('p','Select the FM1 USB MIDI input/output pair.'),s);
 showModal('MIDI connection',wrap,[{label:'Cancel',run:()=>{closeModal();resolve(null);}},{label:'Connect',primary:true,run:()=>{closeModal();resolve(pairs[+s.value]);}}]);
});}
function err(e){status(e.message||String(e));showModal('Operation stopped',e.message||String(e),[{label:'Close',run:closeModal}]);}
async function task(title,fn){
 if(busy)return;busy=true;sampleWorkspace.setBusy(true);render();showModal(title,'Preparing…',[],true);
 screen.start();
 try{await fn();closeModal();}catch(e){err(e);}finally{screen.stop();busy=false;sampleWorkspace.setBusy(false);render();}
}
function queueCount(){if(!base||!snapshot)return 0;return snapshot.kits.filter((d,i)=>!equal(d,base.kits[i])).length+snapshot.projects.filter((d,i)=>!equal(d,base.projects[i])).length+(restoreCurrent&&!equal(snapshot.current,base.current)?1:0);}
function setWorkspace(s,isOffline=false){base=cloneSnapshot(s);snapshot=cloneSnapshot(s);offline=isOffline;restoreCurrent=false;}
function disconnect(message='Disconnected. Collections remain available offline.'){
 device?.close();device=null;sampleWorkspace.setCapability(null);offline=!!snapshot;sequenceWorkspace.reset();status(message);render();
}
async function connect(){
 if(!validator||busy)return;
 if(queueCount()&&!(await question('Discard staged workspace?','Connecting will replace the current workspace. Save a staged performance first if you want to keep it.','Discard and connect')))return;
 let ports,pair;
 try{ports=await midiPorts();pair=ports.pairs.length===1?ports.pairs[0]:await selectPort(ports.pairs);if(!pair)return;}catch(e){err(e);return;}
 await task('Connect FM1',async()=>{
  device?.close();device=null;sampleWorkspace.setCapability(null);sequenceWorkspace.reset();
  let lost=false;
  const link=await openMidi(ports.access,pair,{onDisconnect:()=>{lost=true;device=null;sampleWorkspace.setCapability(null);sequenceWorkspace.reset();offline=!!snapshot;status('FM1 disconnected. Refresh before any further writes.');if(!busy)render();}});
  try{progress('Checking MASHINA SEQUENCER protocol…',0,SNAPSHOT_COUNT);const cap=await link.protocol.connect();if(!cap.ready)throw Error('SEQUENCER storage not ready. No changes made.');
   const sampleCap=await link.protocol.sampleCapability();
   const s=await capture(link.protocol,validator.validate,progress);
   if(lost||!link.connected)throw Error('FM1 disconnected during inspection');
   device=link;sampleWorkspace.setCapability(sampleCap);setWorkspace(s,false);status('Connected: eight USER kits and current performance verified.');
  }catch(e){link.close();throw e;}
 });
}
async function refresh(){
 if(!device)return;if(queueCount()&&!(await question('Discard staged changes?','Refreshing will replace the staged workspace.','Refresh')))return;
 await task('Refresh device',async()=>{const s=await capture(device.protocol,validator.validate,progress);setWorkspace(s,false);status('Device snapshot refreshed and verified.');});
}
function download(j,defaultName){
 const wrap=el('div'),input=el('input');input.value=defaultName;input.setAttribute('aria-label','JSON filename');input.style.width='100%';wrap.append(el('p','Choose a filename. The JSON is downloaded to this device (usually Downloads on Android).'),input);
 showModal('Save JSON',wrap,[{label:'Cancel',run:closeModal},{label:'Save',primary:true,run:()=>{let n=input.value.trim();if(!n||/[\\/:*?"<>|]/.test(n)){input.focus();return;}if(!n.toLowerCase().endsWith('.json'))n+='.json';downloadJSON(j,n,true);closeModal();status('Download requested: '+n);}}]);input.select();
}
function readFile(){return new Promise((resolve,reject)=>{fileResolve={resolve,reject};$('file').value='';$('file').click();});}
$('file').onchange=async()=>{const f=$('file').files[0],p=fileResolve;fileResolve=null;if(!p)return;if(!f){p.resolve(null);return;}try{if(f.size>32*1024*1024)throw Error('JSON exceeds the 32 MiB limit');p.resolve({json:JSON.parse(await f.text()),name:f.name});}catch(e){p.reject(e);}};
$('file').addEventListener('cancel',()=>{fileResolve?.resolve(null);fileResolve=null;});
async function importList(kind,replace){
 try{const f=await readFile();if(!f)return;const j=importCollection(f.json,validator.validate,'Imported');
 if(kind==='kits'&&!j.kits.length||kind==='projects'&&!j.projects.length)throw Error('No '+kind+' in this file');
 if(replace&&((kind==='kits'&&kits.length)||(kind==='projects'&&projects.length))&&!(await question('Replace collection?','The current offline collection will be replaced. Save it first if necessary.','Open collection')))return;
 if(kind==='kits'){kits=replace?j.kits:[...kits,...j.kits];selected.clear();anchor=-1;}
 else{projects=replace?j.projects:[...projects,...j.projects];projectSelected=-1;}
 status('Imported '+f.name);render();
 }catch(e){err(e);}
}
function addKits(items){kits.push(...items.map(x=>kitItem(x.data,x.origin,x.sourceSlot)));status(items.length?items.length+' kits added to collection':'No saved kits in these slots. Save a kit on FM1 or import a kit collection first.');render();}
function changeTab(t){if(t==='library'||t==='projects')return;tab=t;if(t==='user'&&kitSlot>=USER_COUNT)kitSlot=0;if(t==='library'&&kitSlot<USER_COUNT)kitSlot=USER_COUNT;render();}
function inline(k,d,onchange,onselect){
 if(!d||!d[0])return el('span',d?'EMPTY':'—');
 const wrap=el('span');wrap.className='inline-name';wrap.tabIndex=0;
 const n=el('input');n.value=nameOf(k,d);n.maxLength=16;n.readOnly=true;n.setAttribute('aria-label','Rename '+n.value);wrap.title='Double-click to edit name';wrap.append(n);
 const begin=e=>{if(busy)return;e?.stopPropagation();n.readOnly=false;wrap.dataset.editing='true';n.focus();n.select();};
 const finish=()=>{n.readOnly=true;delete wrap.dataset.editing;};
 const edit=el('button','Rename');edit.type='button';edit.className='touch-rename';edit.disabled=busy;edit.setAttribute('aria-label','Edit name '+n.value);edit.onclick=begin;wrap.append(edit);
 wrap.ondblclick=begin;wrap.onkeydown=e=>{if(e.key==='F2'){e.preventDefault();begin(e);}};
 n.addEventListener('click',e=>e.stopPropagation());
 n.addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();n.blur();}if(e.key==='Escape'){n.value=nameOf(k,d);n.blur();}e.stopPropagation();});
 n.onchange=()=>{try{onchange(renamed(k,d,n.value));}catch(e){n.value=nameOf(k,d);err(e);}};n.onblur=finish;return wrap;
}
function fillSelect(s,options,value){s.replaceChildren(...options.map(([v,t])=>{const o=el('option',t);o.value=v;return o;}));s.value=String(value);}
function selectKitSlot(i){kitSlot=i;for(const r of document.querySelectorAll('#kit-rows tr,#kit-rows-second tr'))r.dataset.selected=String(+r.dataset.slot===i);$('kit-target').value=i;buttons();}
function selectProjectSlot(i){projectSlot=i;for(const r of document.querySelectorAll('#project-rows tr,#project-rows-second tr'))r.dataset.selected=String(+r.dataset.slot===i);$('project-target').value=i;buttons();}
function renderSlots(){
 const start=tab==='library'?USER_COUNT:0;$('bank-title').replaceChildren(document.createTextNode(tab==='library'?'LIBRARY ':'USER '),Object.assign(el('span',tab==='library'?'017–032':'001–008'),{className:'muted'}));
 $('bank-heading').textContent='FM1 '+(tab==='library'?'LIBRARY':'USER')+' slots';const body=$('kit-rows'),second=$('kit-rows-second');body.replaceChildren();second.replaceChildren();
 for(let i=start;i<start+USER_COUNT;i++){
  const tr=el('tr'),d=snapshot?.kits[i],b=base?.kits[i];tr.dataset.slot=i;tr.dataset.selected=String(i===kitSlot);tr.tabIndex=0;
  const changed=!!d&&!equal(b,d);tr.dataset.pending=String(changed);
  const cells=[el('td',pad(i)),el('td'),el('td',snapshot?String(references(snapshot,i).length):'—')];cells[1].append(inline(KIND.KIT,d,v=>{snapshot.kits[i]=v;render();},()=>selectKitSlot(i)));cells[1].title=changed?'Pending: '+name(KIND.KIT,b)+' → '+name(KIND.KIT,d):name(KIND.KIT,d);tr.append(...cells);tr.onclick=()=>selectKitSlot(i);tr.onkeydown=e=>{if(e.key==='Enter')selectKitSlot(i);};
  tr.draggable=!!d?.[0]&&!busy&&!touch;tr.ondragstart=e=>{e.dataTransfer.setData('application/x-drums-device',String(i));e.dataTransfer.effectAllowed='copy';};
  tr.ondragover=e=>{if(snapshot&&!busy&&(e.dataTransfer.types.includes('application/x-drums-kits')||e.dataTransfer.types.includes('application/x-drums-device'))){e.preventDefault();tr.classList.add('drop-over');}};tr.ondragleave=()=>tr.classList.remove('drop-over');
  tr.ondrop=e=>{e.preventDefault();tr.classList.remove('drop-over');if(!snapshot||busy)return;try{const ds=e.dataTransfer.getData('application/x-drums-device');if(ds!==''){const id=Number(ds);if(!Number.isInteger(id)||!snapshot.kits[id]?.[0])throw Error('Invalid kit source');queueItems([kitItem(snapshot.kits[id])],i);}else{const ids=JSON.parse(e.dataTransfer.getData('application/x-drums-kits'));queueItems(ids.map(id=>kits[id]),i);}}catch(e){err(e);}};
  (i<start+USER_COUNT/2?body:second).append(tr);
 }
 fillSelect($('kit-target'),Array.from({length:USER_COUNT},(_,i)=>[start+i,label(KIND.KIT,start+i)]),kitSlot);
 show('clear-slot',tab==='user');show('reset-slot',tab==='library');
}
function visibleKits(){const q=$('kit-search').value.toLowerCase(),f=$('kit-origin').value;return kits.map((x,i)=>({x,i})).filter(({x})=>(!q||(nameOf(KIND.KIT,x.data)+' '+x.origin).toLowerCase().includes(q))&&(!f||f==='Device'?(!f||x.origin!=='Factory'&&x.origin!=='Imported'):x.origin===f));}
function pickKit(i,e){
 if(e.shiftKey&&anchor>=0){const ids=visibleKits().map(x=>x.i),a=ids.indexOf(anchor),b=ids.indexOf(i);if(a>=0&&b>=0){if(!(e.ctrlKey||e.metaKey))selected.clear();ids.slice(Math.min(a,b),Math.max(a,b)+1).forEach(x=>selected.add(x));}else selected=new Set([i]);}
 else if(e.ctrlKey||e.metaKey){if(selected.has(i))selected.delete(i);else selected.add(i);anchor=i;}
 else{selected=new Set([i]);anchor=i;}
 for(const row of $('kit-list').children){row.dataset.selected=String(selected.has(+row.dataset.id));const check=row.querySelector('input[type=checkbox]');if(check)check.checked=selected.has(+row.dataset.id);}buttons();
}
function renderCollection(){
 $('kit-count').textContent=kits.length;const list=$('kit-list'),scroll=list.scrollTop;list.replaceChildren();
 const visible=visibleKits(),pages=Math.max(1,Math.ceil(visible.length/32));kitPage=Math.min(kitPage,pages-1);$('kit-page').textContent=(kitPage+1)+' / '+pages;$('kit-prev').disabled=kitPage===0;$('kit-next').disabled=kitPage+1>=pages;
 for(const {x,i} of visible.slice(kitPage*32,(kitPage+1)*32)){
  const row=el('div');row.className='collection-item item';row.dataset.id=i;row.dataset.selected=String(selected.has(i));row.draggable=!busy&&!touch;row.tabIndex=0;
  const check=el('input');check.type='checkbox';check.className='kit-check';check.checked=selected.has(i);check.disabled=busy;check.setAttribute('aria-label','Select '+nameOf(KIND.KIT,x.data));check.onclick=e=>{e.stopPropagation();pickKit(i,{ctrlKey:true});};row.append(check);
  row.append(inline(KIND.KIT,x.data,d=>{x.data=d;render();},e=>{if(e.ctrlKey||e.metaKey||e.shiftKey||!selected.has(i))pickKit(i,e);}),Object.assign(el('span',x.origin),{className:'item-meta'}));
  row.onclick=e=>pickKit(i,e);row.onkeydown=e=>{if(e.key==='Enter')pickKit(i,e);};row.ondragstart=e=>{if(!selected.has(i))pickKit(i,{});dragIds=[...selected].sort((a,b)=>a-b);e.dataTransfer.setData('application/x-drums-kits',JSON.stringify(dragIds));e.dataTransfer.effectAllowed='copy';};list.append(row);
 }
 list.scrollTop=scroll;
}
function queueItems(items,start){
 if(!snapshot)throw Error('Connect FM1 or open an offline workspace first');
 if(!items.length||items.some(x=>!x?.data?.[0]))throw Error('Choose one or more kits');
 const end=start<USER_COUNT?USER_COUNT:KIT_COUNT;if(start<0||start+items.length>end)throw Error('Selection exceeds the destination bank. Choose fewer kits or an earlier slot.');
 items.forEach((x,i)=>snapshot.kits[start+i]=copy(x.data));kitSlot=start;status(items.length+' kit(s) queued from '+label(KIND.KIT,start));render();
}
function renderProjects(){
 const body=$('project-rows'),second=$('project-rows-second');body.replaceChildren();second.replaceChildren();
 for(let i=0;i<0;i++){const d=snapshot?.projects[i],b=base?.projects[i],tr=el('tr');tr.dataset.slot=i;tr.dataset.selected=String(i===projectSlot);tr.dataset.pending=String(!!d&&!equal(d,b));tr.tabIndex=0;const edit=el('td');edit.append(inline(KIND.PROJECT,d,v=>{snapshot.projects[i]=v;render();},()=>selectProjectSlot(i)));tr.append(el('td',label(KIND.PROJECT,i)),el('td',name(KIND.PROJECT,b)),edit,el('td',d?.[0]?String(Array.from(d.slice(1,5)).filter(x=>x!==255).length):'—'));tr.onclick=()=>selectProjectSlot(i);tr.onkeydown=e=>{if(e.key==='Enter')selectProjectSlot(i);};(i<16?body:second).append(tr);}
 fillSelect($('project-target'),[],projectSlot);
 const list=$('project-list'),scroll=list.scrollTop;list.replaceChildren();$('project-count').textContent=projects.length;
 for(let i=0;i<projects.length;i++){const x=projects[i];if(!nameOf(KIND.PROJECT,x.data).toLowerCase().includes($('project-search').value.toLowerCase()))continue;
  const row=el('div');row.className='collection-item item';row.dataset.selected=String(i===projectSelected);row.tabIndex=0;
  row.append(inline(KIND.PROJECT,x.data,d=>{x.data=d;render();},()=>{projectSelected=i;renderDependency();buttons();}),Object.assign(el('span',x.origin),{className:'item-meta'}));row.onclick=()=>{projectSelected=i;renderProjects();buttons();};row.onkeydown=e=>{if(e.key==='Enter'){projectSelected=i;renderProjects();buttons();}};list.append(row);}
 list.scrollTop=scroll;renderDependency();
}
function renderDependency(){
 const div=$('dependency-map'),item=projects[projectSelected];const old=Array.from(div.querySelectorAll('select'),s=>s.value);div.replaceChildren();if(!item)return;
 item.dependencies.forEach((x,t)=>{const l=el('label','T'+(t+1)+' · '+(x?nameOf(KIND.KIT,x.data):'Unassigned')),s=el('select');s.id='dep-'+t;s.setAttribute('aria-label','Track '+(t+1)+' kit');const matches=x&&snapshot?matchingSlots(x,snapshot):[];
 const opts=x?[[-1,'Choose matching kit'],...matches.map(i=>[i,label(KIND.KIT,i)])]:[[255,'Unassigned']];fillSelect(s,opts,matches.includes(+old[t])?+old[t]:x?(matches.includes(item.data[t+1])?item.data[t+1]:matches[0]??-1):255);l.append(s);div.append(l);});
}
function buttons(){
 const blocked=busy||!validator,work=!!snapshot&&!!base,connected=!!device?.connected&&!offline,change=queueCount()>0;
 for(const id of ['kit-open','kit-import','project-open','project-import','add-factory','open-workspace','load-restore','connect'])disable(id,blocked||id==='connect'&&connected);
 disable('select-filtered-kits',blocked||!visibleKits().length);disable('disconnect',busy||!connected);disable('refresh',blocked||!connected);
 for(const id of ['kit-save','remove-kits','queue-kits'])disable(id,blocked||(id==='kit-save'?!kits.length:id==='remove-kits'?!selected.size:!work||!selected.size));
 for(const id of ['add-slot','add-bank','clear-slot','reset-slot','undo-slot'])disable(id,blocked||!work||(id==='add-slot'||id==='clear-slot'? !snapshot?.kits[kitSlot]?.[0]:id==='undo-slot'?equal(snapshot.kits[kitSlot],base.kits[kitSlot]):false));
 for(const id of ['project-add','project-add-all','project-clear','project-undo','project-queue','project-save','project-remove','project-deps'])disable(id,true);
 disable('save-backup',blocked||!work);disable('save-workspace',blocked||!work);disable('factory-export',blocked||!work||!base.kits.slice(0,USER_COUNT).every(d=>d[0]));disable('stage-restore',blocked||!work||!restoreFile);disable('clear-queue',blocked||!change);disable('apply',blocked||!connected||!change);
 $('kit-selected').textContent=selected.size+' selected';$('queue-count').textContent=queueCount()+' changes queued';
 const refChanges=work?snapshot.kits.flatMap((d,i)=>!equal(d,base.kits[i])?references(base,i).map(p=>label(KIND.KIT,i)+' → '+label(KIND.PROJECT,p)):[]):[];
 const list=$('queue-list');list.replaceChildren();if(work){for(const [kind,records,old] of [[KIND.KIT,snapshot.kits,base.kits],[KIND.PROJECT,snapshot.projects,base.projects],[KIND.CURRENT,[snapshot.current],[base.current]]]){if(kind===KIND.CURRENT&&!restoreCurrent)continue;records.forEach((d,i)=>{if(equal(d,old[i]))return;const row=el('div');row.className='row';row.append(el('span',label(kind,i)+': '+name(kind,d)));const undo=el('button','Undo');undo.disabled=busy;undo.onclick=()=>{if(kind===KIND.CURRENT){snapshot.current=copy(base.current);restoreCurrent=false;}else records[i]=copy(old[i]);render();};row.append(undo);list.append(row);});}}if(!list.children.length)list.textContent='No changes queued';
 $('queue-detail').textContent=refChanges.length?'Shared kit impact: '+refChanges.join(', '):restoreCurrent?'Current performance restore is staged (RAM only).':connected?'Writes require silence on FM1 and explicit confirmation.':'Offline collections and workspace editing are available.';
}
function render(){
 $('connection').textContent=device?.connected&&!offline?'Connected · '+device.name:offline?'Offline workspace':'Offline';
 for(const b of document.querySelectorAll('[data-tab]'))b.setAttribute('aria-selected',String(b.dataset.tab===tab));
 show('tab-backup',tab==='backup');show('tab-kits',tab==='user'||tab==='library');show('tab-projects',tab==='projects');show('tab-samples',tab==='samples');show('tab-sequences',tab==='sequences');
 $(tab==='backup'?'backup-queue':tab==='projects'?'project-queue-host':'kit-queue-host').append($('queue-panel'));$('queue-title').textContent=tab==='backup'?'Write queue':tab.toUpperCase()+' write queue';$('write-state').textContent=device?.connected&&!offline?'Verified device data':offline?'Offline workspace':'No verified device data';$('write-state').dataset.ready=String(!!device?.connected&&!offline);
 if(tab==='user'||tab==='library'){renderSlots();renderCollection();}if(tab==='projects')renderProjects();
 $('summary').textContent=base?base.kits.slice(0,USER_COUNT).filter(d=>d[0]).length+' / 8 USER kits': 'No device or offline snapshot.';
 buttons();sequenceWorkspace.render();
}
const action=(id,fn)=>$(id).onclick=async()=>{if(busy)return;try{await fn();}catch(e){err(e);}};
for(const b of document.querySelectorAll('[data-tab]'))b.onclick=()=>{if(!busy)changeTab(b.dataset.tab);};
action('connect',connect);action('disconnect',()=>disconnect());action('refresh',refresh);
action('kit-open',()=>importList('kits',true));action('kit-import',()=>importList('kits',false));
action('kit-save',()=>download(collectionJSON(kits),'mashina-sequencer-kits.json'));
action('add-factory',()=>addKits(validator.factory));action('add-slot',()=>addKits([kitItem(snapshot.kits[kitSlot],label(KIND.KIT,kitSlot),kitSlot)]));
action('add-bank',()=>{const start=tab==='library'?USER_COUNT:0;addKits(snapshot.kits.slice(start,start+USER_COUNT).flatMap((d,i)=>d[0]?[kitItem(d,label(KIND.KIT,start+i),start+i)]:[]));});
action('select-filtered-kits',()=>{selected=new Set(visibleKits().map(x=>x.i));renderCollection();buttons();});
action('remove-kits',()=>{kits=kits.filter((_,i)=>!selected.has(i));selected.clear();anchor=-1;render();});
action('queue-kits',()=>queueItems([...selected].sort((a,b)=>a-b).map(i=>kits[i]),+$('kit-target').value));
action('clear-slot',()=>{snapshot.kits[kitSlot]=zero(KIND.KIT);render();});
action('reset-slot',()=>{snapshot.kits[kitSlot]=copy(validator.factory[kitSlot-USER_COUNT].data);render();});
action('undo-slot',()=>{snapshot.kits[kitSlot]=copy(base.kits[kitSlot]);render();});
$('kit-target').onchange=e=>selectKitSlot(+e.target.value);$('kit-search').oninput=$('kit-origin').onchange=()=>{kitPage=0;renderCollection();};$('kit-prev').onclick=()=>{if(!busy&&kitPage>0){kitPage--;renderCollection();}};$('kit-next').onclick=()=>{if(!busy){kitPage++;renderCollection();}};
$('kit-list').onkeydown=e=>{if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='a'){e.preventDefault();selected=new Set(visibleKits().map(x=>x.i));renderCollection();buttons();}else if(e.key==='Escape'){selected.clear();renderCollection();buttons();}};
$('kit-list').ondragover=e=>{if(!busy&&e.dataTransfer.types.includes('application/x-drums-device')){e.preventDefault();$('kit-list').classList.add('drop-over');}};$('kit-list').ondragleave=()=>$('kit-list').classList.remove('drop-over');$('kit-list').ondrop=e=>{e.preventDefault();$('kit-list').classList.remove('drop-over');const id=Number(e.dataTransfer.getData('application/x-drums-device'));if(snapshot?.kits[id]?.[0])addKits([kitItem(snapshot.kits[id],label(KIND.KIT,id),id)]);};
action('project-open',()=>importList('projects',true));action('project-import',()=>importList('projects',false));action('project-save',()=>download(projectsJSON(projects),'mashina-drums-projects.json'));
action('project-add',()=>{projects.push(projectItem(snapshot.projects[projectSlot],snapshot.kits,label(KIND.PROJECT,projectSlot),projectSlot));render();});
action('project-add-all',()=>{snapshot.projects.forEach((d,i)=>{if(d[0])projects.push(projectItem(d,snapshot.kits,label(KIND.PROJECT,i),i));});render();});
action('project-remove',()=>{projects.splice(projectSelected,1);projectSelected=-1;render();});
action('project-deps',()=>addKits(projects[projectSelected].dependencies.filter(Boolean)));
action('project-clear',()=>{snapshot.projects[projectSlot]=zero(KIND.PROJECT);render();});
action('project-undo',()=>{snapshot.projects[projectSlot]=copy(base.projects[projectSlot]);render();});
action('project-queue',()=>{const x=projects[projectSelected],slots=Array.from({length:4},(_,t)=>+$('dep-'+t).value);snapshot.projects[projectSlot]=remapProject(x,slots,snapshot,validator.validate);render();status('Section queued for '+label(KIND.PROJECT,projectSlot));});
$('project-target').onchange=e=>selectProjectSlot(+e.target.value);$('project-search').oninput=renderProjects;
action('save-backup',()=>download(backupJSON(base),'mashina-sequencer-kits-backup.json'));
action('save-workspace',()=>{planChanges(base,snapshot,validator.validate,{restoreCurrent});download(backupJSON(snapshot),'mashina-sequencer-performance.json');});
action('factory-export',()=>download(factoryExport(base),'mashina-drums-refined-factory-kits.json'));
action('open-workspace',async()=>{const f=await readFile();if(!f)return;const s=importBackup(f.json,validator.validate);if((device||queueCount())&&!(await question('Open offline workspace?','Disconnect FM1 and replace the staged workspace with this backup.','Open offline')))return;device?.close();device=null;sequenceWorkspace.reset();setWorkspace(s,true);status('Offline workspace: '+f.name);render();});
action('load-restore',async()=>{const f=await readFile();if(!f)return;restoreFile=importBackup(f.json,validator.validate);$('restore-info').textContent=f.name+' · validated complete backup';render();});
action('stage-restore',async()=>{if(queueCount()&&!(await question('Replace queue?','The complete backup will replace all currently staged changes.','Stage backup')))return;snapshot=cloneSnapshot(restoreFile);restoreCurrent=true;render();status('Complete backup staged. Review changes before writing.');});
action('clear-queue',async()=>{if(await question('Discard queue?','All staged changes will be discarded. Your offline collections are retained.','Discard')){snapshot=cloneSnapshot(base);restoreCurrent=false;render();}});
action('apply',async()=>{
 const steps=planChanges(base,snapshot,validator.validate,{restoreCurrent});if(!steps.length)return;
 const affected=steps.filter(s=>s.refs.length&&s.to[0]);const info=steps.map(s=>label(s.kind,s.id)+': '+nameOf(s.kind,s.from)+' → '+nameOf(s.kind,s.to)+(s.refs.length?' (references '+s.refs.map(p=>label(KIND.PROJECT,p)).join(', ')+')':'')).join('\n');
 if(!(await question('Write '+steps.length+' verified changes?','Stop playing and do not operate FM1 during transfer. Save a backup first if needed. Writes are individually verified, not one atomic transaction. '+(affected.length?'Replacing shared kits affects existing project sections.\n':'')+'\n'+info,'Write to FM1')))return;
 await task('Writing SEQUENCER kits',async()=>{
  const link=device;
  try{await applyChanges(link.protocol,base,snapshot,validator.validate,{restoreCurrent,allowReferenced:!!affected.length,progress});
   const sampleCap=await link.protocol.sampleCapability();
   const s=await capture(link.protocol,validator.validate,progress);setWorkspace(s,false);status('All changes written and verified. '+(steps.some(s=>s.kind===KIND.CURRENT)?'Use SAVE ALL on FM1 to persist restored current performance.':''));
  }catch(e){device?.close();device=null;sampleWorkspace.setCapability(null);offline=!!snapshot; // keep old snapshot for comparison, never authorize a retry
   status('Transfer stopped. Reconnect and inspect actual device data before retrying.');throw e;}
 });
});
async function init(){
 try{const res=await fetch('felucca.wasm');if(!res.ok)throw Error('Missing offline validator. Extract the complete Web Library folder and serve it over HTTP.');validator=await createValidator(await res.arrayBuffer());status('Ready. Open a JSON collection offline or connect FM1 over USB.');render();}
 catch(e){status('Unable to start Web Library: '+e.message);render();}
}
$('library-guide-language').onchange=e=>{$('library-guide').href='guide.html?lang='+encodeURIComponent(e.target.value);};
if(touch)$('kit-manual-controls').open=true;
render();init();
