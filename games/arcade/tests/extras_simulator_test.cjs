// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
const fs=require('node:fs'),assert=require('node:assert/strict');
const s=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/web/simulator.wasm'))).exports;
s._initialize();s.sim_boot(3);
const state=kind=>new Uint32Array(s.memory.buffer,s.extras_state(kind),s.extras_size()/4);
function advance(n){let audible=false;for(let i=0;i<n;i++){
    const p=s.sim_render();for(const v of new Float32Array(s.memory.buffer,p,256)){
        assert(Number.isFinite(v)&&Math.abs(v)<=1);audible ||= v!==0;
    }
}return audible;}
function button(k){s.sim_control(0,k,1);const heard=advance(25);s.sim_control(0,k,0);return advance(25)||heard;}
function note(k){s.sim_control(1,k,1);const heard=advance(12);s.sim_control(1,k,0);return advance(12)||heard;}
function home(){s.sim_control(0,8,1);advance(350);s.sim_control(0,8,0);advance(40);assert.equal(s.arcade_state(),0);assert(!advance(100));}
function open(kind){s.sim_control(2,0,kind+3-s.arcade_selected());button(12);assert.equal(s.arcade_state(),kind+4);}
function gauge(){const p=new Uint16Array(s.memory.buffer,s.sim_pixels(),240*240);assert.equal(p[5*240+210],0x738e);}
advance(60);const flash=Buffer.from(new Uint8Array(s.memory.buffer,s.sim_flash(),536576));
for(let kind=0;kind<5;kind++){
    open(kind);assert.equal(state(kind)[0],0,'Menu on first launch');gauge();
    assert(button(12),'Start cue is audible');assert.equal(state(kind)[0],1);gauge();
    if(kind===0){
        const x=state(0)[5];s.sim_control(2,0,4);assert.equal(state(0)[5],x,'SELECT does not move paddle');
        s.sim_control(2,5,1);assert.equal(state(0)[5],x+4,'Slow first click is precise');
        advance(7);s.sim_control(2,5,1);assert.equal(state(0)[5],x+28,'Fast clicks accelerate');
        s.sim_control(2,5,-1);assert.equal(state(0)[5],x+24,'Reversal is immediate and precise');
        const stopped=state(0)[5];advance(50);assert.equal(state(0)[5],stopped,'No paddle coasting');
        assert(note(0),'Launch cue');assert.equal(state(0)[8],0);
    }
    if(kind===1){
        let guard=0;while(state(1)[7]&&guard++<1500)advance(1);
        assert(!state(1)[7]);const pattern=new Uint8Array(s.memory.buffer,s.extras_state(1)+44,32);
        assert(note([0,2,24,26][pattern[0]]));assert.equal(state(1)[1],10);
    }
    if(kind===4){assert(advance(20),'Engine sound');s.sim_control(3,0,0);advance(50);assert(!advance(20),'MASTER mute');s.sim_control(3,0,1023);assert(advance(50));}
    button(12);assert.equal(state(kind)[0],2,'PLAY pauses');gauge();
    const snapshot=Buffer.from(state(kind).buffer,state(kind).byteOffset,s.extras_size());
    const copy=Buffer.from(snapshot);advance(100);assert.deepEqual(Buffer.from(state(kind).buffer,state(kind).byteOffset,s.extras_size()),copy);
    assert(!advance(150),'Pause silent');
    home();open((kind+1)%5);advance(50);home();open(kind);
    assert.deepEqual(Buffer.from(state(kind).buffer,state(kind).byteOffset,s.extras_size()),copy,'State retained across switches');
    button(12);assert.equal(state(kind)[0],1);button(13);assert(state(kind)[3]<10,'REC resets simulation');
    assert(kind===4?state(kind)[1]<10:state(kind)[1]===0,'REC restarts score');
    button(8);assert.equal(state(kind)[0],0,'Short HOME returns to menu');gauge();
    // Charge changes repaint even on an idle game menu.
    s.sim_control(4,0,400);advance(4000);gauge();
    assert.equal(new Uint16Array(s.memory.buffer,s.sim_pixels(),240*240)[10*240+213],0xf800);
    s.sim_control(4,0,650);advance(4000);home();
}
// Holding launch keys across a switch cannot launch Ricochet's ball.
s.sim_control(1,0,1);open(0);button(12);assert.equal(state(0)[8],1);
s.sim_control(1,0,0);advance(20);note(0);assert.equal(state(0)[8],0);home();
assert.deepEqual(Buffer.from(new Uint8Array(s.memory.buffer,s.sim_flash(),536576)),flash);
console.log('PASS five game menus, controls, KNOB4 isolation, audio/mute, pause, restart, switching, retained state, held keys, idle battery and no flash writes');
