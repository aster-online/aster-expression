// One timeline and one read-only catalog feed both renders. The second
// canvas is clipped in CSS, so moving the divider never resamples the pose.
let previewKey='',testGeneration=0,automaticTest=0;
function previewFrame(id,ms){
  const host=id.startsWith('setup_');
  const pixel=catalog.skins[state.skin].pixel_size;
  const compare=!host && !pixel && state.backend==='compare';
  const key=[id,state.panel,state.skin,style.decorations].join('/');
  if(key!==previewKey){
    previewKey=key;
    clearBenchmark();
    if(compare)automaticTest=setTimeout(runBenchmark,180);
  }
  $('backendBar').hidden=host || !!pixel;
  $('pixelBar').hidden=!pixel;
  if(pixel){
    const panel=catalog.panels[state.panel];
    const [,,w,h]=panel.slots.face;
    const size=host ? setupCell(panel.setup[id.slice(6)].shell[2]) :
      Math.max(1,Math.round(style.blockSize*Math.min(w/248,h/142)));
    $('pixelSize').value=size+' × '+size+' px';
    $('gapValue').value=Math.min(style.pixelGap,size-2)+' px';
  }
  $('comparison').hidden=!compare;
  $('stage').classList.toggle('detail',compare && $('detailZoom').getAttribute('aria-pressed')==='true');
  render($('screen'),id,ms);
  if(compare)render($('sdfCanvas'),id,ms,false,'sdf');
}

function clearBenchmark(){
  ++testGeneration;
  clearTimeout(automaticTest);
  $('timings').hidden=true;
  $('measure').disabled=false;
}

function localizeComparison(){
  $('detailZoom').title=msg('zoomEye');
  $('detailZoom').setAttribute('aria-label',msg('zoomEye'));
  $('split').setAttribute('aria-label',msg('splitLabel'));
  $('clearStats').setAttribute('aria-label',msg('close'));
  clearBenchmark();
  previewKey='';
}

function setupComparison(){
  const zoom=$('detailZoom'),stage=$('stage');
  function positionZoom(){
    const p=catalog.panels[state.panel];
    const [x,y,w,h]=p.slots.face;
    const scale=Math.min(w/248,h/142);
    const cx=x+w/2-catalog.skins[state.skin].spacing*scale/2;
    const fit=Math.min(stage.clientWidth/p.width,stage.clientHeight/p.height);
    stage.style.setProperty('--zoom-x',3*(p.width/2-cx)*fit+'px');
    stage.style.setProperty('--zoom-y',3*(p.height/2-y-h/2)*fit+'px');
  }
  new ResizeObserver(positionZoom).observe(stage);
  for(const key of ['panel','skin'])$(key).addEventListener('change',positionZoom);
  for(const btn of $('backends').children)btn.onclick=()=>{
    state.backend=btn.dataset.backend;
    for(const other of $('backends').children)other.setAttribute('aria-pressed',other===btn);
    if(state.backend==='compare'){
      positionZoom();
      if($('timings').hidden) runBenchmark();
    }else{
      clearTimeout(automaticTest);
    }
    paintTiles();redraw();
  };
  $('split').oninput=()=>stage.style.setProperty('--split',$('split').value+'%');
  zoom.onclick=()=>{
    zoom.setAttribute('aria-pressed',zoom.getAttribute('aria-pressed')!=='true');
    positionZoom();redraw();
  };
  $('measure').onclick=runBenchmark;
  $('clearStats').onclick=clearBenchmark;
}

// Measure identical, interleaved batches to reduce clock quantization and
// order bias. This is WASM replay + RGB565 rendering, excluding overlays,
// browser pixel conversion, display transport and the host frame limiter.
async function runBenchmark(){
  clearBenchmark();
  const key=previewKey,token=testGeneration;
  const id=state.demo?'dialogue':state.id;
  if(id.startsWith('setup_') || catalog.skins[state.skin].pixel_size)return;
  const scene=state.demo?catalog.scenes.length:indices.get(id);
  const {panel,skin}=state,flags=style.decorations?0:8;
  const samples=240,span=duration();
  const times=Array.from({length:samples},(_,i)=>Math.floor(i*span/samples));
  const total=[0,0];
  $('measure').disabled=true;
  $('timings').hidden=false;
  $('scope').textContent=msg('timingNote');
  $('verdict').value=msg('sampling');
  for(const name of ['vector','sdf']){
    $(name+'Time').value='—';
    $(name+'Bar').style.width='0%';
  }
  const batch=(index,start)=>{
    const mask=flags|(index?16:0);
    const before=performance.now();
    for(let i=start;i<start+12;i++){
      if(wasm.renderFrame(scene,panel,skin,times[i],mask)!==0)throw Error('WASM benchmark failed');
    }
    return performance.now()-before;
  };
  try{
    for(let i=-2;i<samples/12;i++){
      await new Promise(requestAnimationFrame);
      if(token!==testGeneration || key!==previewKey)return;
      for(const index of [i&1,1-(i&1)]){
        const elapsed=batch(index,Math.max(0,i)*12);
        if(i>=0)total[index]+=elapsed;
      }
    }
    const peak=Math.max(...total);
    if(Math.min(...total)<=0)throw Error('Insufficient timer resolution');
    for(const [index,name] of ['vector','sdf'].entries()){
      $(name+'Time').value=(total[index]/samples).toFixed(3)+' ms';
      $(name+'Bar').style.width=100*total[index]/peak+'%';
    }
    const gain=100*Math.abs(total[0]-total[1])/peak;
    const best=total[0]<total[1]?'Vector':'SDF';
    $('verdict').value=gain<1 ? msg('equalTime') : state.lang==='zh' ?
      best+' 耗时少 '+gain.toFixed(1)+'%' : best+' · '+gain.toFixed(1)+'% '+msg('lower');
  }catch(err){
    $('verdict').value=err.message;
  }finally{
    if(token===testGeneration)$('measure').disabled=false;
  }
}
