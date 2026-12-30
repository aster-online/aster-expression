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
// Isolate the question mark from the moving eyes. Check adjacent frames
// and the replay seam against the same screen-space motion budget.
const curious=catalog.scenes.findIndex(item=>item.id==='curious');
for (const [p,panel] of catalog.panels.entries()) {
  const {width:w,height:h}=panel;
  const [x,y,width,height]=panel.artwork||panel.slots.indicator;
  const pixels=new Uint16Array(wasm.memory.buffer,wasm.buffer(),w*h);
  for (const [s,skin] of catalog.skins.entries()) {
    let first,previous,peak=0;
    for(let ms=0;ms<1500;ms+=16) {
      assert.equal(wasm.renderFrame(curious,p,s,ms,0),0);
      const withIcon=pixels.slice();
      assert.equal(wasm.renderFrame(curious,p,s,ms,8),0);
      let weight=0,a=0,b=0;
      for(let j=y;j<y+height;++j)for(let i=x;i<x+width;++i) {
        const at=j*w+i;
        if(pixels[at]===withIcon[at])continue;
        const mass=withIcon[at]>>11;
        a+=i*mass;b+=j*mass;weight+=mass;
      }
      assert.ok(weight>0);
      const pt=[a/weight,b/weight];
      const distance=other=>Math.hypot(other[0]-pt[0],other[1]-pt[1]);
      if(!first)first=pt;
      if(previous)assert.ok(distance(previous)<.2,panel.id+' jump at '+ms);
      peak=Math.max(peak,distance(first));
      if(ms+16>=1500)assert.ok(distance(first)<.1);
      previous=pt;
    }
    assert.ok(skin.pixel_size ? peak===0 : peak>.25);
  }
}
// Measure the alert artwork alone. Movement of the eyes must not count.
for(const [p,panel] of catalog.panels.entries()) {
  const {width:w,height:h}=panel;
  const [x,y,a,b]=panel.slots.face;
  const [u,v,r,q]=panel.artwork||panel.slots.indicator;
  const pixels=new Uint16Array(wasm.memory.buffer,wasm.buffer(),w*h);
  for(const [s,skin] of catalog.skins.entries())for(const id of catalog.groups[4]){
    const t=catalog.scenes.findIndex(item=>item.id===id);
    const signatures=new Set();
    for(const ms of [0,125,225,320,420,660,880,1200,1600,2000,2700,4920]){
      const flags=skin.pixel_size ? (12<<8)|(2<<12) : 0;
      assert.equal(wasm.renderFrame(t,p,s,ms,flags),0);
      const img=pixels.slice();
      assert.equal(wasm.renderFrame(t,p,s,ms,flags|8),0);
      let hash=0,weight=0;
      for(let i=0;i<img.length;i++)if(pixels[i]!==img[i]){
        const col=i%w,row=Math.floor(i/w);
        assert.ok(col>x+a*.70 && row<y+b/3 && col>=u && col<u+r && row>=v && row<v+q,
                  panel.id+' misplaced '+id+' at '+ms);
        hash=(Math.imul(hash,31)+i+img[i])|0;
        weight++;
      }
      assert.ok(weight,panel.id+' blank '+id+' at '+ms);
      signatures.add(hash);
    }
    assert.ok(signatures.size>=2,panel.id+' '+skin.id+' static '+id);
  }
}
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'aster-parity-'));
const out = path.join(dir, 'frame.ppm');
let frames = 0, changes = 0, worst = 0;
try {
  for (const flag of [0,16]) for (const [p,panel] of catalog.panels.entries()) {
    const {width:w,height:h} = panel;
    const header = Buffer.from('P6\n'+w+' '+h+'\n255\n');
    for (const [s,skin] of catalog.skins.entries()) {
      for (const [t,{id}] of [...catalog.scenes,{id:'dialogue'}].entries()) {
        const time = id==='dialogue' ? 4410 : id==='interrupt' ? 77 : 260;
        const result = wasm.renderFrame(t,p,s,time,flag);
        assert.equal(result, id.startsWith('setup_') ? 1 : 0, id);
        const pixels = new Uint16Array(wasm.memory.buffer,wasm.buffer(),w*h);
        if (id==='cuddle' || id==='alarm' || id==='offline') {
          const decorated=pixels.slice();
          assert.equal(wasm.renderFrame(t,p,s,time,flag|8),0);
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
            const [u,v,a,b]=panel.artwork || panel.slots.indicator;
            assert.ok(left>x+width*.75 && bottom<y+height/3, panel.id);
            assert.ok(left>u && right<u+a-1 && top>v && bottom<v+b-1,panel.id);
          } else {
            assert.ok(left>x+width/2 && bottom<y+height/2, panel.id);
          }
          assert.equal(wasm.renderFrame(t,p,s,time,flag),0);
        }
        execFileSync(process.argv[2] || 'build/native/aster-preview',
          [panel.id,skin.id,id,String(time),out,...(flag ? ['--sdf'] : [])]);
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
