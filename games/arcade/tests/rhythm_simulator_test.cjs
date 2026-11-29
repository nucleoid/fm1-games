// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
const fs=require('node:fs'),assert=require('node:assert/strict');
const moduleBytes=new WebAssembly.Module(fs.readFileSync('build/web/simulator.wasm'));
const keys=[0,2,24,26];
function boot(){const s=new WebAssembly.Instance(moduleBytes).exports;s._initialize();s.sim_boot(3); s.sim_control(2,0,1); for (const b of [12]) {s.sim_control(0,b,1);for(let i=0;i<20;i++)s.sim_render();s.sim_control(0,b,0);} return s}
const names=['mode','hard','score','best','combo','max_combo','perfect','great','good','miss','stray','total','judgement','last_lane','feedback_until','position','offset','song'];
function state(s){const a=new Int32Array(s.memory.buffer,s.rh_state(),18);return Object.fromEntries(names.map((n,i)=>[n,a[i]]))}
function advance(s,n){let audible=false;for(let i=0;i<n;i++){const p=s.sim_render();audible ||= new Float32Array(s.memory.buffer,p,256).some(v=>v!==0)}return audible}
function assertLights(s){
  const mode=state(s).mode, active=[8,12,13,...(mode===0?[0,1,2,11]:mode===3?[11]:[])];
  const leds=new Uint8Array(s.memory.buffer,s.sim_state()+168,41);
  for(let button=0;button<14;button++)assert.equal(leds[button],+active.includes(button),'Active panel lights, mode '+mode+', button '+button);
  for(let key=0;key<27;key++)assert.equal(leds[key+14],+keys.includes(key),'Lane key light '+key);
}
function button(s,k){s.sim_control(0,k,1);advance(s,4);s.sim_control(0,k,0);assertLights(s)}
const s=boot();advance(s,30);
assertLights(s);
const leds=new Uint8Array(s.memory.buffer,s.sim_state()+168,41);
for(let key=0;key<27;key++)assert.equal(leds[key+14],+keys.includes(key),'Only bottom-row end keys are lit: '+key);
const title=Buffer.from(new Uint8Array(s.memory.buffer,s.sim_pixels(),115200));
assert(title.some(v=>v));button(s,12);assert.equal(state(s).mode,1);
assert(advance(s,50));button(s,12);advance(s,20);const clock=s.rh_clock();
const paused=Buffer.from(new Uint8Array(s.memory.buffer,s.sim_pixels(),115200));
assert(!advance(s,100));assert.equal(s.rh_clock(),clock);
assert.deepEqual(Buffer.from(new Uint8Array(s.memory.buffer,s.sim_pixels(),115200)),paused);
button(s,12);advance(s,10);assert(s.rh_clock()>clock);
button(s,13);assert(s.rh_clock()<2000);assert.equal(state(s).score,0);
button(s,8);assert.equal(state(s).mode,0);assert.equal(s.rh_clock(),0);
const heldTest=boot();button(heldTest,12);
while(heldTest.rh_clock()<heldTest.rh_due(0))heldTest.sim_render();
heldTest.sim_control(1,0,1);assert.equal(state(heldTest).perfect,1);
while(heldTest.rh_clock()<heldTest.rh_due(8)+7000)heldTest.sim_render();
assert.equal(state(heldTest).perfect,1,'Holding a key cannot hit subsequent notes');
assert(state(heldTest).miss>0);
const wrongKey=boot();button(wrongKey,12);
while(wrongKey.rh_clock()<wrongKey.rh_due(0))wrongKey.sim_render();
for(let key=0;key<27;key++)if(!keys.includes(key))wrongKey.sim_control(1,key,1);
assert.equal(state(wrongKey).perfect,0,'Only the lit lane keys judge notes');
assert.equal(state(wrongKey).stray,0);
for(let song=0;song<4;song++)for(const hard of [0,1]){
  const t=boot();for(let i=0;i<song;i++)button(t,11);assert.equal(state(t).song,song);if(hard)button(t,1);button(t,12);
  const flash=Buffer.from(new Uint8Array(t.memory.buffer,t.sim_flash(),536576));
  let step=0, blocks=0;
  while(state(t).mode!==3){
    assert(++blocks<30000,'Song must reach results');
    t.sim_render();
    const at=t.rh_clock();
    if(step<256 && at>=t.rh_due(step)){
      const mask=t.rh_chart(step,hard);
      for(let lane=0;lane<4;lane++)if(mask&(1<<lane))t.sim_control(1,keys[lane],1);
      for(let lane=0;lane<4;lane++)if(mask&(1<<lane))t.sim_control(1,keys[lane],0);
      step++;
    }
    assert(at<=3500000,'Song clock must be bounded');
  }
  const g=state(t);assert.equal(g.perfect,g.total);assert.equal(g.miss,0);assert.equal(g.stray,0);
  assertLights(t);
  assert.equal(g.score,g.total*1000);assert.equal(g.max_combo,g.total);
  assert.deepEqual(Buffer.from(new Uint8Array(t.memory.buffer,t.sim_flash(),536576)),flash);
  advance(t,30);fs.writeFileSync('build/pulsefall-results.rgb565',Buffer.from(new Uint8Array(t.memory.buffer,t.sim_pixels(),115200)));
  if(!song&&!hard){
    button(t,12);assert.equal(state(t).song,song);assert.equal(state(t).best,g.score);assert.equal(state(t).score,0);
    for(let n=0;state(t).mode!==3;n++){assert(n<30000);t.sim_render()}
  }
  button(t,11);assert.equal(state(t).song,(song+1)%4);assert.equal(state(t).mode,1);assert.equal(state(t).score,0);assert(t.rh_clock()<2000);
  button(t,8);assert.equal(state(t).song,(song+1)%4);assert.equal(state(t).best,0);
  button(t,2);assert.equal(state(t).song,song);assert.equal(state(t).best,g.score);
  button(t,12);assert.equal(state(t).song,song);assert.equal(state(t).score,0);assert(t.rh_clock()<2000);
  console.log('PASS song',song+1,hard?'Hard':'Normal');
}
console.log('PASS: SDK title, audio, pause/resume/retry/home, Normal+Hard perfect full-song autoplay, chords, no flash writes');
