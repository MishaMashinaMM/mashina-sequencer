// SPDX-License-Identifier: GPL-3.0-only
class Unified extends AudioWorkletProcessor {
 constructor(){super();this.ex=null;this.device=false;this.port.onmessage=async({data:m})=>{
  try{
   if(m.type==="init"){
    const {instance}=await WebAssembly.instantiate(m.wasm,{});this.ex=instance.exports;this.ex._initialize();
    this.device=!!this.ex.web_ud_device_get;
    if(this.device){this.ex.web_nor_erase();this.ex.web_master(700);this.ex.web_boot();}
    else this.ex.web_ud_init();
    this.port.postMessage({type:"ready",device:this.device});
   }else if(this.ex){
    if(m.type==="set"){const rc=this.call("set",...m.args);if(rc)this.port.postMessage({type:"error",message:"Invalid parameter"});}
    else if(m.type==="get"){const values=m.fields.map(f=>this.call("get",m.pad,m.layer,f));this.port.postMessage({type:"patch",pad:m.pad,layer:m.layer,token:m.token,fields:m.fields,values});}
    else if(m.type==="save-kit"){this.call("kit_save");const bytes=new Uint8Array(this.ex.memory.buffer,this.ex.web_ud_kit_buffer(),this.ex.web_ud_kit_size()).slice();this.port.postMessage({type:"kit-saved",bytes});}
    else if(m.type==="load-kit"){
     if(m.bytes.length!==this.ex.web_ud_kit_size()&&m.bytes.length!==1036)throw Error("Wrong kit length");
     new Uint8Array(this.ex.memory.buffer,this.ex.web_ud_kit_buffer(),m.bytes.length).set(m.bytes);
     const rc=this.call("kit_load",m.bytes.length);if(rc)throw Error("Kit rejected (code "+rc+"); current kit unchanged");
     const pads=Array.from({length:16},(_,p)=>({note:this.call("get",p,0,0),enabled:this.call("get",p,0,11)!==0,channel:this.call("get",p,0,45),choke:this.call("get",p,0,46),layers:[0,1].map(j=>Object.fromEntries([["enabled",1],["model",2],["kind",3],["level",4],["pan",5],["pitch",6],["delay",7],["curve",8],["vmin",9],["vmax",10],["chor",12],["echo",13],["rev",14],["dist",15]].map(([k,f])=>[k,f===1?!!this.call("get",p,j,f):this.call("get",p,j,f)])))}));
     this.port.postMessage({type:"kit-loaded",pads});
    }
    else if(m.type==="pad-hit")this.call("hit_pad",m.pad,m.vel);
    else if(m.type==="hit"){if(this.device)this.ex.web_ud_device_midi(1,0x90|(m.channel??0),m.note,m.vel);else this.ex.web_ud_hit_channel(m.note,m.vel,m.channel??0);}
    else if(m.type==="panic")this.call("panic");
   }
  }catch(e){this.port.postMessage({type:"error",message:String(e)});}
 };}
 call(name,...args){return this.ex["web_ud_"+(this.device?"device_":"")+name](...args);}
 process(_,outputs){const out=outputs[0];if(!this.ex)return true;
 const n=out[0].length;
 if(this.device)this.ex.web_render(n);else this.ex.web_ud_render(n);
 out[0].set(new Float32Array(this.ex.memory.buffer,this.ex.web_out_l(),n));
 out[1].set(new Float32Array(this.ex.memory.buffer,this.ex.web_out_r(),n));return true;}
}
registerProcessor("unified-drums",Unified);
