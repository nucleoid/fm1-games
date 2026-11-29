// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
const fs = require('node:fs');
const assert = require('node:assert/strict');
const s = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/web/simulator.wasm'))).exports;
s._initialize(); s.sim_boot(3);
function advance(n) {
    let audible = false;
    for (let i = 0; i < n; i++) {
        const p = s.sim_render();
        const samples = new Float32Array(s.memory.buffer,p,256);
        for (const sample of samples) {
            assert(Number.isFinite(sample) && Math.abs(sample) <= 1);
            if (sample) audible = true;
        }
    }
    return audible;
}
function button(key) { s.sim_control(0,key,1); advance(30); s.sim_control(0,key,0); advance(30); }
function note(key) { s.sim_control(1,key,1); advance(30); s.sim_control(1,key,0); advance(30); }
function home() {
    s.sim_control(0,8,1);
    advance(400);
    assert.equal(s.arcade_state(),0);
    // Holding past the transition stays in the chooser, then releasing is inert.
    advance(200);
    s.sim_control(0,8,0);
    advance(30);
    assert.equal(s.arcade_state(),0);
    assert(!advance(20),'Chooser is silent');
    const leds = new Uint8Array(s.memory.buffer,s.sim_state()+168,41);
    assert.deepEqual(Array.from(leds),Array.from({length:41},(_,i) => +[12].includes(i)));
}
function open(game) {
    while(s.arcade_selected() !== game-1) s.sim_control(2,0,1);
    button(12);
    assert.equal(s.arcade_state(),game);
}
const rhythm = () => new Int32Array(s.memory.buffer,s.rh_state(),18);
const invaders = () => new Int32Array(s.memory.buffer,s.arcade_inv(),16);
advance(50); assert.equal(s.arcade_state(),0); assert(!advance(20));
const flash = Buffer.from(new Uint8Array(s.memory.buffer,s.sim_flash(),536576));
s.sim_control(2,0,-1); assert.equal(s.arcade_selected(),7);
s.sim_control(2,0,9); assert.equal(s.arcade_selected(),0);
s.sim_control(2,0,-16); assert.equal(s.arcade_selected(),0);
button(11); button(2); assert.equal(s.arcade_selected(),0);
open(1);
assert.equal(invaders()[0],0,'Selection PLAY does not also start a game');
button(12); assert.equal(invaders()[0],1); assert(advance(80));
home(); assert.equal(invaders()[0],2);
const invSnapshot = Array.from(invaders());
open(2); assert.equal(rhythm()[0],0);
button(12); assert.equal(rhythm()[0],1); assert(advance(300));
home(); assert.equal(rhythm()[0],2);
const position = s.rh_clock();
open(3);
button(12);
note(0); // Complete tutorial.
const cleared = Buffer.from(new Uint8Array(s.memory.buffer,s.sim_pixels(),115200));
home();
open(2); advance(100);
assert.equal(s.rh_clock(),position,'Inactive game clock freezes');
assert.equal(rhythm()[0],2);
button(12); advance(100); assert(s.rh_clock()>position);
button(8); assert.equal(rhythm()[0],0,'Short HOME retains track menu behavior');
home();
open(1);
assert.deepEqual(Array.from(invaders()),invSnapshot,'Invaders state survives other games');
button(8); assert.equal(invaders()[0],1,'Short HOME still resumes Invaders');
home();
open(3); advance(50);
assert.deepEqual(Buffer.from(new Uint8Array(s.memory.buffer,s.sim_pixels(),115200)),cleared,'Puzzle result preserved');
button(13); // Winning move can still be undone after switching.
advance(50);
const leds = new Uint8Array(s.memory.buffer,s.sim_state()+168,41);
assert.equal(leds[14],1);
assert.equal(leds[16],1);
home();
// Selection keys held during launch must be released before becoming game inputs.
s.sim_control(1,0,1);
open(3);
advance(50);
assert.equal(new Uint8Array(s.memory.buffer,s.sim_state()+168,41)[14],1);
s.sim_control(1,0,0); advance(20);
note(0);
assert.equal(new Uint8Array(s.memory.buffer,s.sim_state()+168,41)[14],0);
home();
for(let round=0;round<4;round++) for(const game of [1,2,3,4,5,6,7,8]) {open(game); advance(20); home();}
assert.deepEqual(Buffer.from(new Uint8Array(s.memory.buffer,s.sim_flash(),536576)),flash);
console.log('PASS chooser, wraparound, short/long HOME, audio, inactive clocks, held-key isolation, state retention, repeated switching and no flash writes.');
