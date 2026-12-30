// Run from the repository root after building both targets. No npm dependencies.
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const assert = require('node:assert/strict');
const {execFileSync} = require('node:child_process');
const html = fs.readFileSync('build/studio/Aster-Studio.html', 'utf8');
const catalog = JSON.parse(html.match(/^const catalog=(.*);$/m)[1]);
const bytes = Buffer.from(html.match(/^const wasmBase64="(.+)";$/m)[1], 'base64');
assert.deepEqual(bytes, fs.readFileSync('build/studio/engine.wasm'));
const binary = new WebAssembly.Module(bytes);
assert.deepEqual(WebAssembly.Module.imports(binary), []);
const wasm = new WebAssembly.Instance(binary).exports;
wasm._initialize();
assert.equal(wasm.renderFrame(999,0,0,0,0), -1);
assert.equal(wasm.compose(999,0,0,0,0,0,0), 0);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'aster-parity-'));
const out = path.join(dir, 'frame.ppm');
let frames = 0, changes = 0, worst = 0;
try {
  for (const [p,panel] of catalog.panels.entries()) {
    const {width:w,height:h} = panel;
    const header = Buffer.from('P6\n'+w+' '+h+'\n255\n');
    for (const [s,skin] of catalog.skins.entries()) {
      for (const [t,{id}] of [...catalog.scenes,{id:'dialogue'}].entries()) {
        const time = id==='dialogue' ? 4410 : id==='interrupt' ? 77 : 260;
        const result = wasm.renderFrame(t,p,s,time,0);
        assert.equal(result, id.startsWith('setup_') ? 1 : 0, id);
        const pixels = new Uint16Array(wasm.memory.buffer,wasm.buffer(),w*h);
        if (id==='cuddle' || id==='alarm' || id==='offline') {
          const decorated=pixels.slice();
          assert.equal(wasm.renderFrame(t,p,s,time,8),0);
          let left=w, right=-1, top=h, bottom=-1;
          for(let i=0;i<pixels.length;i++) if(pixels[i]!==decorated[i]){
            left=Math.min(left,i%w);
            right=Math.max(right,i%w);
            bottom=Math.floor(i/w);
            top=Math.min(top,bottom);
          }
          assert.ok(right>=left, id+' missing on '+panel.id);
          const [x,y,width,height]=panel.slots.face;
          if (id==='offline') {
            const [u,v,a,b]=panel.artwork || panel.slots.indicator;
            assert.ok(left>u && right<u+a-1 && top>v && bottom<v+b-1,
                      'Cloud touches clip boundary on '+panel.id);
          } else if (id==='cuddle') {
            assert.ok(Math.abs((left+right+1)/2-(x+width/2))<=1, panel.id);
            assert.ok(bottom<y+height/3, panel.id);
          } else {
            assert.ok(left>x+width/2 && bottom<y+height/2, panel.id);
          }
          assert.equal(wasm.renderFrame(t,p,s,time,0),0);
        }
        execFileSync(process.argv[2] || 'build/native/aster-preview',
          [panel.id,skin.id,id,String(time),out]);
        const native = fs.readFileSync(out);
        assert.deepEqual(native.subarray(0,header.length),header);
        assert.equal(native.length,w*h*3+header.length);
        let diff=0;
        for(let i=0,j=header.length;i<pixels.length;i++,j+=3){
          const c=pixels[i];
          if(native[j]!==Math.floor((c>>11)*255/31) ||
             native[j+1]!==Math.floor(((c>>5)&63)*255/63) ||
             native[j+2]!==Math.floor((c&31)*255/31)) diff++;
        }
        frames++;
        if(diff) changes++;
        worst=Math.max(worst,diff);
        assert.ok(diff<=8, panel.id+' '+skin.id+' '+id+' mismatch at '+diff+' pixels');
      }
    }
  }
  console.log({frames,changes,worst});
} finally {
  fs.rmSync(dir,{recursive:true,force:true});
}
