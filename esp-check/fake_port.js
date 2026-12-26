// Test fixture only. Chromium uses the production esptool-js serial transport.
const dataChunk=Uint8Array.from({length:4096},(_,i)=>i%256);
const digest=Uint8Array.from(MOCK_DIGEST);
let ctl;
function raw(data){
 const buffer=new Uint8Array(data.length*2+2); let w=0;buffer[w++]=192;
 for(const x of data){
  if(x===192 || x===219){buffer[w++]=219;buffer[w++]=x===192?220:221}
  else buffer[w++]=x;
 }
 buffer[w++]=192;
 ctl.enqueue(buffer.slice(0,w));
}
function cmd(op,value=0,payload=[]){
 const arr=Uint8Array.of(1,op,payload.length+2,0,0,0,0,0,...payload,0,0);
 new DataView(arr.buffer).setUint32(4,value,true);raw(arr);
}
window.ops=[];window.closedCount=0;window.sim='normal';window.errors=[];window.nBlocks=0;
function handler(frame){
 const bytes=[];
 for(let j=1;j<frame.length-1;++j)bytes.push(frame[j]===219?(frame[++j]===220?192:219):frame[j]);
 const view=new DataView(Uint8Array.from(bytes).buffer);
 if(bytes.length===4){
  if(view.getUint32(0,true)===131072)raw(sim==='badDigest'?new Uint8Array(16):digest);
  else raw(dataChunk);return;
 }
 const op=bytes[1];ops.push(op);
 switch(op){
 case 8: for(let i=0;i<8;i++)cmd(8,123);break;
 case 20:{
   const sec=new Uint8Array(20);sec[12]=sim==='wrong'?5:13;
   if(sim==='secure')sec[0]=4;
   if(sim==='locked')sec[4]=1;
   cmd(op,0,sec);break;
 }
 case 10:cmd(op,view.getUint32(8,true)===0x60003058?(sim==='small'?0x1640ef:0x1740ef):0);break;
 case 5:case 7:case 9:case 13:cmd(op);break;
 case 6:cmd(op);raw([79,72,65,73]);break;
 case 210:
  if(view.getUint32(8,true)!==131072*window.nBlocks++||view.getUint32(12,true)!==131072)window.errors.push('range');
  cmd(op);raw(dataChunk);break;
 default:window.errors.push(op);throw Error('bad command');
 }
}
const mock={getInfo(){return{usbVendorId:0x303a,usbProductId:0x1001}},
 async open(){this.readable=new ReadableStream({start(c){ctl=c}});this.writable=new WritableStream({write:handler})},
 async setSignals(){},async close(){window.closedCount++}};
Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>mock}});
window.showSaveFilePicker=async ({suggestedName})=>{
 let out=new Blob();return {name:suggestedName,getFile:async()=>out,
 createWritable:async()=>({async write(contents){out=new Blob([contents])},async close(){}})}
};
