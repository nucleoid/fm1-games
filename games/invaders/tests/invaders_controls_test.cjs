// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
const fs=require('node:fs'),assert=require('node:assert/strict');
const moduleBytes=new WebAssembly.Module(fs.readFileSync('build/web/simulator.wasm'));
function run(key,encoder=false){
  const s=new WebAssembly.Instance(moduleBytes).exports;s._initialize();s.sim_boot(3);
  const pcm=[];
  const advance=n=>{for(let i=0;i<n;i++){const ptr=s.sim_render();pcm.push(...new Float32Array(s.memory.buffer,ptr,256))}};
  s.sim_control(0,12,1);advance(20);s.sim_control(0,12,0);
  if(key!==null)s.sim_control(encoder?2:1,key,1);
  advance(100);
  return {pixels:Buffer.from(new Uint8Array(s.memory.buffer,s.sim_pixels(),115200)),pcm};
}
const neutral=run(null);
for(let key=2;key<25;key++)assert.deepEqual(run(key),neutral,'Unused key '+key);
assert.deepEqual(run(0,true),neutral,'Encoder no longer moves ship');
assert.notDeepEqual(run(0).pixels,neutral.pixels);
assert.notDeepEqual(run(26).pixels,neutral.pixels);
const shot=run(1);assert.deepEqual(run(25),shot,'Both inward keys fire identically');
assert.notDeepEqual(shot.pcm,neutral.pcm,'Firing adds an audible effect');
assert(neutral.pcm.some(v=>v!==0),'Gameplay has background music');
console.log('PASS: only end keys move; adjacent keys fire with sound; other keys and encoder inactive');
