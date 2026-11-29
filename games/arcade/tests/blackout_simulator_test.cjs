// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
const assert = require('node:assert/strict');
const fs = require('node:fs');
const sim = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/web/simulator.wasm'))).exports;
sim._initialize();
sim.sim_boot(3);

const lower = [0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26];
const keys = Array.from({length:27}, (_,i) => i);
const upper = keys.filter(key => !lower.includes(key));
const bit = key => 1 << key;
const weight = mask => keys.filter(key => mask & bit(key)).length;
const effects = keys.map(key => {
    const row = lower.includes(key) ? lower : upper;
    const at = row.indexOf(key);
    const targets = row.slice(Math.max(0,at-1),at+2);
    if (row === upper) targets.push(key-1,key+1);
    return targets.reduce((mask,k) => mask | bit(k),0);
});

// Solve from the observed LEDs alone. Enumerate the kernel to verify shortest solutions.
const basis = [], kernel = [0];
effects.forEach((lights,key) => {
    let moves = bit(key);
    while (lights) {
        const pivot = 31-Math.clz32(lights);
        if (!basis[pivot]) { basis[pivot] = {lights,moves}; return; }
        moves ^= basis[pivot].moves;
        lights ^= basis[pivot].lights;
    }
    kernel.push(...kernel.map(k => k ^ moves));
});
function solve(lights) {
    let moves = 0;
    while (lights) {
        const row = basis[31-Math.clz32(lights)];
        assert(row,'Unreachable puzzle');
        lights ^= row.lights;
        moves ^= row.moves;
    }
    return kernel.map(k => k ^ moves).sort((a,b) => weight(a)-weight(b))[0];
}
function lights() { return new Uint8Array(sim.memory.buffer,sim.sim_state()+168,41); }
function advance(n) {
    let audible = false;
    for (let i = 0; i < n; i++) {
        const p = sim.sim_render();
        if (new Float32Array(sim.memory.buffer,p,256).some(v => v !== 0)) audible = true;
    }
    return audible;
}
function tap(kind,key) {
    sim.sim_control(kind,key,1);
    const audible = advance(20);
    sim.sim_control(kind,key,0);
    return audible;
}
const button = key => tap(0,key);
const note = key => tap(1,key);
function board() {
    const leds = lights();
    const pixels = new Uint16Array(sim.memory.buffer,sim.sim_pixels(),240*240);
    let mask = 0;
    for (const key of keys) {
        const white = lower.includes(key);
        const x = 9+14*lower.filter(k => k<key).length-(white ? 0 : 7);
        assert.equal(pixels[(white ? 125 : 97)*240+x+5],leds[14+key] ? 0xff06 : 0x21a6,'LCD/LED key '+key);
        if (leds[14+key]) mask |= bit(key);
    }
    return mask;
}
function panel(...expected) {
    if (!expected.includes(8)) expected.push(8);
    assert.deepEqual(Array.from(lights().slice(0,14)),Array.from({length:14},(_,i) => +expected.includes(i)));
}
sim.sim_control(2,0,2); button(12);
advance(40);
const first = board();
assert.equal(first,effects[0]);
panel(2,11,12);
button(2); button(11); assert.equal(board(),first); // wrap both ways
button(12);
for (const key of keys) {
    assert(note(key),'Key cue audible');
    assert.equal(board(),first ^ effects[key]);
    advance(100);
    button(13);
    assert.equal(board(),first);
    panel(8);
}
sim.sim_control(1,26,1);
advance(120);
assert.equal(board(),first ^ effects[26],'A hold counts once');
sim.sim_control(1,26,0);
button(12);
assert.equal(board(),first,'Restart restores the start position');
for (let i = 0; i < 130; i++) note(26);
for (let i = 0; i < 128; i++) button(13);
panel(8,12); assert.equal(board(),first);
button(8); panel(2,11,12); button(12);

const seen = new Set();
const pars = [1,1,2,2,3,4,4,5,5,6,6,7,7,8,8,9,10,11,11,12];
for (const par of pars) {
    const initial = board();
    assert(initial && !seen.has(initial),'Distinct, nonempty circuit');
    seen.add(initial);
    const solution = solve(initial);
    assert.equal(weight(solution),par);
    let before;
    for (const k of keys.filter(k => solution & bit(k))) { before = board(); note(k); }
    assert.equal(board(),0);
    panel(8,11,12,13);
    button(13); assert.equal(board(),before);
    button(12); assert.equal(board(),initial);
    for (const k of keys.filter(k => solution & bit(k))) note(k);
    button(11); panel(8);
}
assert.equal(board(),first);
console.log('PASS: 20 independent shortest solutions, all 27 key footprints, LCD/LED agreement, audio, undo, restart and wraparound.');
