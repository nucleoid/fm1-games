// Local Windows transport adapter. Firmware protocol and validation stay in the vendor SDK.
const fs = require('node:fs');
const path = require('node:path');
const {spawn} = require('node:child_process');
const readline = require('node:readline');
const crypto = require('node:crypto');
require('../sdk/WebUpdate.js');
const root = path.resolve(__dirname, '..');
const bridge = spawn('python', ['-u', path.join(__dirname,'windows-midi.py')], {stdio:['pipe','pipe','inherit']});
let id = 0, activeInput, transportError, refreshing = false;
const pending = new Map();
function call(op, data={}) {
  return new Promise((resolve,reject)=>{
    const key=++id; pending.set(key,{resolve,reject});
    bridge.stdin.write(JSON.stringify({id:key,op,...data})+'\n');
  });
}
readline.createInterface({input:bridge.stdout}).on('line',line=>{
  const p=JSON.parse(line);
  if(p.event==='midi') {
    const ev={data:Uint8Array.from(p.data)};
    for(const listener of activeInput?.listeners || []) listener(ev);
  } else {
    const task=pending.get(p.id); if(!task)return;pending.delete(p.id);
    p.error?task.reject(Error(p.error)):task.resolve(p.result);
  }
});
bridge.on('exit',code=>{for(const task of pending.values())task.reject(Error('MIDI bridge exited: '+code));pending.clear()});
const access={inputs:new Map(),outputs:new Map()};
function port(kind, item) {
  const p={...item,state:'connected',manufacturer:'',listeners:new Set()};
  p.addEventListener=(name,fn)=>{if(name==='midimessage')p.listeners.add(fn)};
  p.removeEventListener=(name,fn)=>p.listeners.delete(fn);
  p.open=async()=>{
    if(kind==='inputs'){
      const outputs=[...access.outputs.values()].filter(o=>o.name===p.name&&o.state==='connected');
      if(outputs.length!==1)throw Error('Ambiguous MIDI output');
      activeInput=p;await call('open',{input:p.id,output:outputs[0].id});
    }
  };
  p.close=async()=>{if(kind==='inputs'&&activeInput===p){await call('close');activeInput=null}};
  p.send=data=>{if(transportError)throw transportError;call('send',{data:Array.from(data)}).catch(e=>{transportError=e;p.state='disconnected';console.error('MIDI send failure:',e.message)})};
  return p;
}
async function refresh(){
  if(refreshing)return;refreshing=true;
  try{
    const all=await call('list');
    for(const kind of ['inputs','outputs']){
      const old=access[kind], next=new Map();
      for(const item of all[kind]){
        const key=item.id+':'+item.name;
        const p=old.get(key)||port(kind,item);p.state='connected';next.set(key,p);
      }
      for(const [key,p] of old)if(!next.has(key))p.state='disconnected';
      access[kind]=next;
    }
  }finally{refreshing=false}
}
const hash=b=>crypto.createHash('sha256').update(b).digest('hex');
async function packageFile(){
  const bytes=fs.readFileSync(path.join(root,'build/dx7/generated/FM1_OFFICIAL_OPEN.fwsc'));
  if(hash(bytes)!=='3a1dc40bb89059c66eca67f3958e7c83fe49912f23214691b2f3cdd86015c821')throw Error('Firmware changed since validation');
  const raw=FM1Web.inspectPackage(new Uint8Array(bytes));
  const build=JSON.parse(fs.readFileSync(path.join(root,'build/dx7/build-identity.json')));
  return FM1Web.prepare({schema:1,family:7,product:raw.product,build_id:build.build_id,bytes:bytes.length,sha256:hash(bytes),loader_sha256:hash(raw.loader),data:bytes.toString('base64')});
}
(async()=>{
  let timer, updater;
  try{
    await refresh();console.log('MIDI ports:',JSON.stringify([...access.inputs.values()].map(p=>p.name)));
    timer=setInterval(()=>refresh().catch(e=>console.error(e.message)),500);
    const pkg=await packageFile();
    let lastStatus='';
    updater=new FM1Web.Updater(access,pkg,(phase,percent)=>{
      const status=phase+' '+percent;
      if(status!==lastStatus){console.log(status);lastStatus=status}
    });
    const install=process.argv[2]==='install-authorized-no-backup';
    const result=await updater.connect({force:install});
    console.log('DEVICE',JSON.stringify(result));
    fs.mkdirSync(path.join(root,'build/device'),{recursive:true});
    fs.writeFileSync(path.join(root,'build/device/identity.json'),JSON.stringify(result,null,2));
    if(install){
      if(!['FM-1_701',pkg.product,pkg.loaderIdentity].includes(result.identity))throw Error('Unexpected device identity; refusing install');
      const receipt={started:new Date().toISOString(),original:result,package_sha256:pkg.sha256,build_id:pkg.build_id,
        backup:'User explicitly declined backup and approved replacement',completed:false};
      const file=path.join(root,'build/device/install-receipt.json');
      fs.writeFileSync(file,JSON.stringify(receipt,null,2));
      await updater.install({force:true});
      // Vendor install() verifies identity/hash, then closes its MIDI link.
      receipt.completed=true;receipt.finished=new Date().toISOString();receipt.verified_identity=pkg.product;
      fs.writeFileSync(file,JSON.stringify(receipt,null,2));
      console.log('VERIFIED INSTALL',JSON.stringify(receipt));
    }else if(process.argv[2]!=='inspect')throw Error('Unknown operation');
  }finally{
    clearInterval(timer);
    await updater?.disconnect().catch(e=>console.error(e.message));
    await call('close').catch(()=>{});bridge.stdin.end();
  }
})().catch(e=>{console.error(e);process.exitCode=1});
