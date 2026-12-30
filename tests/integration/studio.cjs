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
    // Check the actual display buffer on every panel, including host pages.
    const count=await page.evaluate(()=>{
      const canvas=document.createElement('canvas');
      const ctx=canvas.getContext('2d',{willReadFrequently:true});
      const previous={panel:state.panel,skin:state.skin};
      let frames=0;
      try {
        for(const [i,panel] of catalog.panels.entries()){
          state.panel=i;
          for(const [j,skin] of catalog.skins.entries()){
            state.skin=j;
            for(const {id} of catalog.scenes){
              render(canvas,id,360,true);
              const {width:w,height:h}=canvas;
              if(w!==panel.width||h!==panel.height)throw Error('Wrong dimensions: '+panel.id);
              const rect=id.startsWith('setup_') ? panel.setup[id.slice(6)].shell : panel.slots.face;
              const px=ctx.getImageData(...rect).data;
              let bright=0;
              for(let k=0;k<px.length;k+=4){
                if(px[k+3] && Math.max(px[k],px[k+1],px[k+2])>64)bright++;
              }
              if(!bright)throw Error('Blank face: '+[panel.id,skin.id,id].join('/'));
              frames++;
            }
          }
        }
      } finally { Object.assign(state,previous); }
      return frames;
    });
    console.log(count+' panel / skin / scene previews checked');
    // Reduced motion keeps the pose frozen while we change renderers.
    assert.equal(await page.getAttribute('#screen','data-backend'),'pixel');
    assert.equal(await page.textContent('#pixelSize'),'8 × 8 px');
    assert.equal(await page.inputValue('#pixelGap'),'0');
    await page.selectOption('#skin',{label:'Classic'});
    const vector=await page.evaluate(()=>$('screen').toDataURL());
    const initialTime=await page.inputValue('#seek');
    await page.click('[data-backend="compare"]');
    const measured=()=>page.waitForFunction(()=>!$('measure').disabled &&
      ['vectorTime','sdfTime'].every(id=>parseFloat($(id).value)>0));
    await measured();
    const sdf=await page.evaluate(()=>$('sdfCanvas').toDataURL());
    assert.notEqual(vector,sdf);
    assert.equal(await page.evaluate(()=>$('screen').toDataURL()),vector);
    assert.equal(await page.getAttribute('#sdfCanvas','data-scene'),await page.getAttribute('#screen','data-scene'));
    await page.selectOption('#skin',{label:'Pixel'});
    assert.equal(await page.getAttribute('#screen','data-backend'),'pixel');
    assert.equal(await page.textContent('#pixelSize'),'8 × 8 px');
    const solid=await page.evaluate(()=>$('screen').toDataURL());
    await page.locator('#pixelGap').press('ArrowRight');
    assert.equal(await page.textContent('#gapValue'),'1 px');
    assert.notEqual(await page.evaluate(()=>$('screen').toDataURL()),solid);
    await page.locator('#blockSize').press('End');
    assert.equal(await page.textContent('#pixelSize'),'12 × 12 px');
    await page.click('#settings');
    await page.click('#reset');
    await page.click('#done');
    assert.equal(await page.evaluate(()=>$('screen').toDataURL()),solid);
    assert.ok(await page.isHidden('#backendBar') && await page.isHidden('#timings'));
    assert.ok(await page.isHidden('#comparison'));
    assert.equal(await page.inputValue('#seek'),initialTime);
    await page.selectOption('#skin',{label:'Classic'});
    await measured();
    const box=await page.locator('#split').boundingBox();
    await page.mouse.move(box.x+box.width/2,box.y+box.height/2);
    await page.mouse.down();
    await page.mouse.move(box.x+box.width*.27,box.y+box.height/2,{steps:6});
    await page.mouse.up();
    assert.ok(Number(await page.inputValue('#split'))<40);
    await page.click('#detailZoom');
    assert.ok(await page.locator('#stage.detail').count());
    await page.click('[data-backend="sdf"]');
    assert.equal(await page.evaluate(()=>$('screen').toDataURL()),sdf);
    assert.equal(await page.inputValue('#seek'),initialTime);
    await page.click('[data-backend="compare"]');
    await page.click('#detailZoom');
    const panel=await page.inputValue('#panel');
    await page.click('#measure');
    await page.selectOption('#panel',{index:panel==='0'?1:0});
    await measured();
    await page.selectOption('#panel',panel);
    await page.click('#measure');
    await page.click('#tabs button:last-child');
    assert.ok(await page.isHidden('#timings'));
    assert.ok(await page.isHidden('#backendBar'));
    await page.click('#tabs button:first-child');
    await page.click('[data-backend="vector"]');
    assert.equal(await page.getAttribute('#screen','data-backend'),'vector');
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
    await page.goto(pathToFileURL(path.resolve('build/studio/Aster-Studio.html')).href+'#alarm');
    await page.reload();
    await page.waitForFunction(()=>$('screen').dataset.scene==='alarm');
    assert.equal(await page.getAttribute('#screen','data-backend'),'pixel');
    assert.equal(await page.locator('#grid .tile').count(),10);
    await page.click('#openWall');
    await page.waitForFunction(()=>wallTiles.some(tile=>tile.visible));
    assert.equal(await page.locator('#wallGrid button').count(),46);
    assert.equal(await page.getAttribute('#wallPlay','aria-label'),'Play');
    await page.click('#wallPlay');
    await page.waitForFunction(()=>wallClock>130);
    await page.click('#wallPlay');
    const paused=await page.evaluate(()=>wallClock);
    await page.click('#wallSkins button:last-child');
    assert.equal(await page.evaluate(()=>wallClock),paused);
    await page.click('[data-scene="cuddle"]');
    await page.waitForFunction(()=>location.hash==='#cuddle/amber');
    assert.equal(await page.getAttribute('#screen','data-scene'),'cuddle');
    assert.equal(await page.textContent('#skin option:checked'),'Amber');
    await page.setViewportSize({width:375,height:812});
    await page.goto(pathToFileURL(path.resolve('build/studio/Aster-Studio.html')).href+'#wall/classic');
    await page.reload();
    await page.waitForFunction(()=>$('wall').open && wallTiles.some(tile=>tile.visible));
    assert.equal(await page.textContent('#wallSkins button[aria-pressed=true]'),'Classic');
    assert.ok(await page.evaluate(()=>$('wall').scrollWidth===$('wall').clientWidth));
    await page.locator('#wallGrid button:last-child').scrollIntoViewIfNeeded();
    await page.waitForFunction(()=>wallTiles.at(-1).visible && !wallTiles[0].visible);
    await page.keyboard.press('Escape');
    assert.ok(await page.isHidden('#wall'));
    assert.deepEqual(errors,[]);
    console.log('Studio rendering, wall, benchmarks, localization and setup animation passed');
  } finally {
    await browser.close();
  }
})().catch(e=>{console.error(e);process.exitCode=1});
