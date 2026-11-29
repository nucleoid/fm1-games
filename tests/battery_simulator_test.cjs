// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const root = path.resolve(__dirname,'..');
const colors = [0xf800,0xf800,0xfd20,0x07e0,0x07e0];
for (const game of ['arcade','invaders','rhythm','blackout']) {
    const wasm = fs.readFileSync(path.join(root,'games',game,'build/web/simulator.wasm'));
    const s = new WebAssembly.Instance(new WebAssembly.Module(wasm)).exports;
    s._initialize(); s.sim_boot(3);
    function advance(n) { for (let i = 0; i < n; ++i) s.sim_render(); }
    function button(key) {
        s.sim_control(0,key,1); advance(30);
        s.sim_control(0,key,0); advance(30);
    }
    function gauge(bars) {
        const pixels = new Uint16Array(s.memory.buffer,s.sim_pixels(),240*240);
        assert.equal(pixels[5*240+210],0x738e,'Battery outline on '+game);
        assert.equal(pixels[9*240+235],0x738e,'Battery terminal on '+game);
        const background = pixels[4*240+209];
        for (let bar = 0; bar < 4; ++bar)
            assert.equal(pixels[10*240+213+5*bar],
                bar < bars || (!bars && !bar) ? colors[bars] : background,
                game+' charge '+bars+' bar '+bar);
    }
    advance(60); gauge(4);
    // The idle title/chooser must repaint as charge changes without any input.
    for (const [raw,bars] of [[400,0],[525,1],[540,2],[570,3],[650,4]]) {
        s.sim_control(4,0,raw); advance(4000); gauge(bars);
    }
    s.sim_control(4,0,65535); advance(200);
    const pixels = new Uint16Array(s.memory.buffer,s.sim_pixels(),240*240);
    assert.equal(pixels[5*240+210],0x738e,'Invalid reading keeps battery outline');
    s.sim_control(4,0,650); advance(200); gauge(4);
    if (game === 'arcade') {
        for (let selection = 0; selection < 8; ++selection) {
            s.sim_control(2,0,selection-s.arcade_selected());
            button(12); gauge(4);
            button(12); gauge(4);
            s.sim_control(4,0,400); advance(4000); gauge(0);
            if (selection < 2) {
                button(12); gauge(0);
                button(12); advance(60000);
                assert.equal(selection ? new Int32Array(s.memory.buffer,s.rh_state(),1)[0] :
                    new Int32Array(s.memory.buffer,s.arcade_inv(),1)[0],3,'Results/game over reached');
                gauge(0);
            } else if (selection >= 3) {
                const kind=selection-3;
                // Force each end-state through the real core while the low battery is visible.
                const state=new Uint32Array(s.memory.buffer,s.extras_state(kind),s.extras_size()/4);
                state[0]=3; advance(80); gauge(0);
                state[0]=4; advance(80); gauge(0);
                button(12); button(12); gauge(0);
            }
            s.sim_control(0,8,1); advance(400);
            s.sim_control(0,8,0); advance(40);
            assert.equal(s.arcade_state(),0); gauge(0);
            s.sim_control(4,0,650); advance(4000); gauge(4);
        }
    } else {
        button(12); gauge(4);
        if (game === 'blackout') {
            s.sim_control(1,0,1); advance(40); s.sim_control(1,0,0);
        } else button(12);
        gauge(4);
        s.sim_control(4,0,400); advance(4000); gauge(0);
    }
    console.log('PASS '+game+' battery visibility and live charge changes');
}
