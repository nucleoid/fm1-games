// SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
const fs=require('node:fs');
const {WASI}=require('node:wasi');
for(const name of ['rhythm-test','rhythm-audio-test']){
  const wasi=new WASI({version:'preview1',returnOnExit:true});
  const instance=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/'+name+'.wasm')),{wasi_snapshot_preview1:wasi.wasiImport});
  if(wasi.start(instance))process.exitCode=1;
}
