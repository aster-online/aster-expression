// Local-only snapshots of the reviewed Canvas v2, never loaded by the engine.
const {chromium} = require('playwright-core');
const fs = require('node:fs');
const path = require('node:path');
const {pathToFileURL} = require('node:url');

(async () => {
  const root = path.resolve(__dirname,'..');
  const dir = path.join(root,'build/reference');
  fs.mkdirSync(dir,{recursive:true});
  const browser = await chromium.launch({executablePath: process.env.CHROME_BIN,
    headless:true,args:['--disable-background-networking']});
  try {
    const page = await browser.newPage({offline:true});
    await page.goto(pathToFileURL(path.join(root,'docs/prototypes/k151/Aster-Faces.html')).href);
    const data = await page.evaluate(() => {
      playing(false);
      const canvas = Object.assign(document.createElement('canvas'),{width:320,height:240});
      const frames = [];
      for (const {id,duration_ms} of all) {
        if (id.startsWith('setup_')) continue;
        const samples = [180,260,390,620,890,1320,2400,3780].filter(t=>!duration_ms||t<duration_ms);
        if(id==='interrupt') samples.push(40,77,140);
        for (const ms of samples) {
          // The new head-pat cue keeps the reviewed curve and eye pose.
          // Only the floating heart moves to the upper-right indicator.
          if(id==='cuddle') {
            const ctx=canvas.getContext('2d'), translate=ctx.translate;
            const pulse=Math.sin(ms*.0026);
            let moved=false;
            ctx.translate=function(x,y) {
              if(x===160 && Math.abs(y-(62-5*pulse))<.001) {
                moved=true;
                return translate.call(this,288,58-2*pulse);
              }
              return translate.call(this,x,y);
            };
            try { draw(canvas,id,ms/1000,false); }
            finally { delete ctx.translate; }
            if(!moved)throw Error('Missing Canvas heart anchor');
          } else draw(canvas,id,ms/1000,false);
          const frame = {id,ms,png:canvas.toDataURL().split(',')[1]};
          // Keep the original static reference. Compare the intentional muted
          // blink against Canvas v2 with the normal eyelid motion applied.
          if (id==='muted' && ms===3780) {
            const eyes=eyesAt(id,ms/1000), idle=eyesAt('idle',ms/1000);
            eyes.forEach((eye,i)=>{eye[8]=idle[i][8]});
            draw(canvas,id,ms/1000,false,{eyes});
            frame.blink=canvas.toDataURL().split(',')[1];
          }
          frames.push(frame);
        }
      }
      return frames;
    });
    for (const {id,ms,png,blink} of data) {
      fs.writeFileSync(path.join(dir,id+'-'+ms+'.png'),Buffer.from(png,'base64'));
      if (blink) fs.writeFileSync(path.join(dir,'muted-blink.png'),Buffer.from(blink,'base64'));
    }
    fs.writeFileSync(path.join(dir,'frames.json'),JSON.stringify(data.map(({id,ms})=>[id,ms])));
    console.log(data.length+' Canvas v2 frames');
  } finally { await browser.close(); }
})().catch(e=>{console.error(e);process.exitCode=1;});
