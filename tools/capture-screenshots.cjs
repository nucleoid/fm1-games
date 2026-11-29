// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
// Capture the real C games' RGB565 LCD output. Build each web simulator first.
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');
const root = path.resolve(__dirname, '..');
const out = path.join(root, 'docs/screenshots');
fs.mkdirSync(out, {recursive:true});

function boot(game) {
  const file = path.join(root, 'games', game, 'build/web/simulator.wasm');
  const s = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(file))).exports;
  s._initialize(); s.sim_boot(3); advance(s,30); return s;
}
function advance(s,blocks) { for(let i=0;i<blocks;i++)s.sim_render(); }
function button(s,key) { s.sim_control(0,key,1); advance(s,8); s.sim_control(0,key,0); }

const crcTable = Array.from({length:256},(_,i)=>{
  for(let bit=0;bit<8;bit++)i=(i>>>1)^((i&1)?0xedb88320:0);
  return i>>>0;
});
function chunk(type,data) {
  const name = Buffer.from(type), bytes = Buffer.concat([name,data]);
  let crc = 0xffffffff;
  for(const byte of bytes)crc=(crc>>>8)^crcTable[(crc^byte)&255];
  const head=Buffer.alloc(4),tail=Buffer.alloc(4);
  head.writeUInt32BE(data.length); tail.writeUInt32BE((crc^0xffffffff)>>>0);
  return Buffer.concat([head,bytes,tail]);
}
function capture(s,name) {
  // Exact nearest-neighbour 2x enlargement keeps the native pixel art sharp.
  const pixels = new Uint16Array(s.memory.buffer,s.sim_pixels(),240*240);
  const raw = Buffer.alloc((480*3+1)*480), header=Buffer.alloc(13);
  for(let y=0;y<480;y++)for(let x=0;x<480;x++){
    const value=pixels[(y>>1)*240+(x>>1)],at=y*(480*3+1)+1+x*3;
    raw[at]=Math.round(((value>>11)&31)*255/31);
    raw[at+1]=Math.round(((value>>5)&63)*255/63);
    raw[at+2]=Math.round((value&31)*255/31);
  }
  header.writeUInt32BE(480,0);header.writeUInt32BE(480,4);header[8]=8;header[9]=2;
  fs.writeFileSync(path.join(out,name),Buffer.concat([
    Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',header),
    chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))
  ]));
  console.log('Captured docs/screenshots/'+name);
}

const invaders=boot('invaders');
capture(invaders,'invaders-menu.png');
button(invaders,12);
invaders.sim_control(1,1,1);invaders.sim_control(1,26,1);advance(invaders,90);
invaders.sim_control(1,26,0);advance(invaders,400);
capture(invaders,'invaders-gameplay.png');

const rhythm=boot('rhythm');
capture(rhythm,'pulsefall-menu.png');
button(rhythm,11);button(rhythm,11);button(rhythm,1);button(rhythm,12);
const lanes=[0,2,24,26];let step=0;
while(rhythm.rh_clock()<44100*10){
  rhythm.sim_render();
  if(step<256 && rhythm.rh_clock()>=rhythm.rh_due(step)){
    const mask=rhythm.rh_chart(step,1);
    for(let lane=0;lane<4;lane++)if(mask&(1<<lane))rhythm.sim_control(1,lanes[lane],1);
    for(let lane=0;lane<4;lane++)if(mask&(1<<lane))rhythm.sim_control(1,lanes[lane],0);
    step++;
  }
}
capture(rhythm,'pulsefall-gameplay.png');

const blackout=boot('blackout');
capture(blackout,'blackout-menu.png');
for(let level=0;level<11;level++)button(blackout,11);
button(blackout,12);
blackout.sim_control(1,0,1);blackout.sim_control(1,0,0);advance(blackout,30);
capture(blackout,'blackout-gameplay.png');

const arcade=boot('arcade');
capture(arcade,'arcade-chooser.png');
for(const [kind,name] of ['ricochet','echo-chamber','coil','stackfall','afterburn'].entries()) {
  // A fresh boot makes each capture independent of all previous games.
  const s=boot('arcade');s.sim_control(2,0,kind+3);button(s,12);advance(s,30);
  capture(s,name+'-menu.png');button(s,12);advance(s,15);
  if(kind===0){s.sim_control(2,5,2);s.sim_control(1,0,1);advance(s,10);s.sim_control(1,0,0);advance(s,100);}
  if(kind===1)advance(s,230);
  if(kind===2)advance(s,80);
  if(kind===3){s.sim_control(1,14,1);advance(s,10);s.sim_control(1,14,0);advance(s,80);}
  if(kind===4)advance(s,400);
  capture(s,name+'-gameplay.png');
}
const more=boot('arcade');more.sim_control(2,0,6);advance(more,60);capture(more,'arcade-more-games.png');
