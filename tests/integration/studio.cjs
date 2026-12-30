// Exercise the actual offline bundle. Use the same browser as capture_reference.cjs.
const { chromium } = require('playwright-core');
const { pathToFileURL } = require('node:url');
const path = require('node:path');
const assert = require('node:assert/strict');

(async () => {
  const browser = await chromium.launch({executablePath:process.env.CHROME_BIN,headless:true});
  try {
    const page = await browser.newPage({offline:true,reducedMotion:'reduce'});
    const errors = [];
    page.on('pageerror', error=>errors.push(error.message));
    await page.goto(pathToFileURL(path.resolve('build/studio/Aster-Studio.html')).href);
    await page.waitForFunction(()=>document.querySelector('#ready').textContent.includes('ready'));
    for (const [lang,name] of Object.entries({
      en:'Look around', zh:'环视', ja:'見回す', ko:'둘러보기', es:'Mirar alrededor'
    })) {
      await page.selectOption('#previewLanguage',lang);
      await page.fill('#search',name);
      await page.click('[data-id="survey"]');
      assert.equal(await page.textContent('#name'),name);
      assert.equal(await page.textContent('#key'),'survey');
    }
    await page.fill('#search','compilacion fallida');
    assert.equal(await page.textContent('#key'),'fail');
    await page.click('#tabs button:last-child');
    await page.evaluate(()=>{
      const canvas=document.createElement('canvas');
      const ctx=canvas.getContext('2d',{willReadFrequently:true});
      for (const [i,panel] of catalog.panels.entries()) {
        state.panel=i;
        for (const [page,slots] of Object.entries(panel.setup)) {
          const id='setup_'+page;
          const [x,y,w,h]=slots.shell;
          const draw=ms=>render(canvas,id,ms,true);
          const frame=()=>ctx.getImageData(0,0,panel.width,panel.height).data;
          const eye=()=>ctx.getImageData(...slots.shell).data;
          draw(0);
          const original=frame();
          let previous=eye(),changes=0;
          for (let t=50;t<4600;t+=50) {
            draw(t);
            const current=eye();
            if(current.some((v,k)=>v!==previous[k]))changes++;
            previous=current;
          }
          if(changes<60)throw Error('Motion stalled on '+panel.id+' '+id);
          draw(4280);
          const blink=frame();
          for(let k=0;k<blink.length;k+=4){
            const u=(k/4)%panel.width,v=Math.floor(k/4/panel.width);
            if(u>=x&&u<x+w&&v>=y&&v<y+h)continue;
            for(let c=0;c<4;c++)if(original[k+c]!==blink[k+c])throw Error('Background moved');
          }
          draw(4600);
          if(!frame().every((v,k)=>v===original[k]))throw Error('Loop discontinuity');
          for (const lang of Object.keys(catalog.titles)) {
            $('previewLanguage').value=lang;
            draw(500);
            const cached=frame();
            const fresh=document.createElement('canvas');
            render(fresh,id,500,true);
            const first=fresh.getContext('2d').getImageData(0,0,panel.width,panel.height).data;
            if(!cached.every((v,k)=>v===first[k]))throw Error('Stale setup page '+id+' '+lang);
          }
        }
      }
    });
    assert.deepEqual(errors,[]);
    console.log('Studio localization and setup animation passed');
  } finally {
    await browser.close();
  }
})().catch(e=>{console.error(e);process.exitCode=1});
