// Gallery and player share a synchronous, strictly local WebAssembly instance.
const imageCache=new WeakMap(), glyphCache=new Map();
let wasm, activeLabel='';
const scratch=document.createElement('canvas');
function rasterLabel(text,w,h) {
  const key=[previewLanguage(),w,h,text].join('/');
  if(key===activeLabel) return;
  if(!glyphCache.has(key)){
    scratch.width=w;scratch.height=h;
    const c=scratch.getContext('2d',{willReadFrequently:true});
    let size=Math.min(16,h-3);
    do { c.font='600 '+size--+'px '+previewFont()+',sans-serif' } while(size>8 && c.measureText(text).width>w-4);
    c.fillStyle='white';c.textAlign='center';c.textBaseline='middle';
    c.fillText(text,w/2,h/2,w-4);
    const rgba=c.getImageData(0,0,w,h).data;
    glyphCache.set(key,Uint8Array.from({length:w*h},(_,i)=>rgba[4*i+3]));
  }
  new Uint8Array(wasm.memory.buffer,wasm.glyphs(),w*h).set(glyphCache.get(key));
  activeLabel=key;
}

const hostLayers=new WeakMap();
function render(canvas,id,ms,thumb=false,backend=state.backend){
  const p=catalog.panels[state.panel],w=p.width,h=p.height,n=w*h;
  const cached=hostLayers.get(canvas);
  const hostKey=id.startsWith('setup_') ? [id,p.id,state.skin,previewLanguage(),style.setupFrame,
    style.border,style.color,style.width,style.radius,style.blockSize,style.pixelGap].join('/') : null;
  if(cached){
    if(cached.key===hostKey && canvas.width===w && canvas.height===h){
      cached.draw(ms);
      return;
    }
    hostLayers.delete(canvas);
  }
  const flags=(style.signal?1:0)|(style.battery?2:0)|(style.caption?4:0)|(style.decorations?0:8)|(backend==='sdf'?16:0)|
    (catalog.skins[state.skin].pixel_size ? (style.blockSize<<8)|(style.pixelGap<<12) : 0);
  const scene=id==='dialogue'?catalog.scenes.length:indices.get(id);
  const status=wasm.renderFrame(scene,state.panel,state.skin,Math.floor(ms),flags);
  if(status!==0 && status!==1) throw Error('WASM render failed ('+status+')');
  if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
  const ctx=canvas.getContext('2d');
  let image=imageCache.get(canvas);
  if(!image || image.width!==w || image.height!==h) {
    image=ctx.createImageData(w,h);imageCache.set(canvas,image);
  }
  const host=status===1;
  const pixels=new Uint16Array(wasm.memory.buffer,wasm.buffer(),n);
  const current=id==='dialogue'?stepAt(ms):id;
  const draw=host ? setupScreen(ctx,current,pixels,w,h) : null;
  // The browser supplies the font. The native layer decides whether to draw it.
  if(!host && style.caption) rasterLabel(previewTitle(current),...p.slots.caption.slice(2));
  // Setup owns its own eye frame. Only the physical panel mask applies there.
  const framed=style.border&&!host;
  const radius=framed?style.radius:0;
  const ok=wasm.compose(state.panel,host?0:flags,framed?style.width:0,radius,
      parseInt(style.color.slice(1),16),current==='offline'?0:4,current==='low'?14:86);
  if(!ok) throw Error('WASM display composition failed');
  const alpha=new Uint8Array(wasm.memory.buffer,wasm.coverage(),n);
  const out=image.data;
  for(let i=0;i<n;i++){
    const rgb=pixels[i],o=i*4;
    out[o]=((rgb>>11)*255/31)|0;
    out[o+1]=(((rgb>>5)&63)*255/63)|0;
    out[o+2]=((rgb&31)*255/31)|0;
    out[o+3]=alpha[i];
  }
  ctx.putImageData(image,0,0);
  if(draw){
    hostLayers.set(canvas,{key:hostKey,draw});
    draw(ms);
  }
  if(!thumb){
    canvas.dataset.backend=host?'host':catalog.skins[state.skin].pixel_size?'pixel':backend==='sdf'?'sdf':'vector';
    canvas.dataset.scene=current;
    canvas.dataset.renderer=host?'host':'wasm';
  }
}

// Only the three host-owned pages have a UI mock. No codes or credentials.
const setupLabels={
  ja:{setup:'Wi-Fi 設定',pick:'接続方法を選択',pairing:'スキャンして接続',scan:'スキャン',saved:'設定を保存しました',exit:'戻る',cancel:'キャンセル',done:'完了'},
  ko:{setup:'Wi-Fi 설정',pick:'연결 방법을 선택하세요',pairing:'스캔하여 연결',scan:'코드 스캔',saved:'Wi-Fi 저장 완료',exit:'나가기',cancel:'취소',done:'완료'},
  es:{setup:'Configurar Wi-Fi',pick:'Elige cómo conectarte',pairing:'Escanea para conectar',scan:'Escanear',saved:'Red guardada',exit:'Salir',cancel:'Cancelar',done:'Listo'}
};
const setup=document.createElement('canvas');
const mock=setup.getContext('2d',{willReadFrequently:true});
function setupScreen(ctx,id,pixels,w,h){
  const qr=id==='setup_qr',result=id==='setup_result';
  const lang=previewLanguage();
  const label=key=>setupLabels[lang]?.[key] ?? messages[key][lang==='zh'?1:0];
  const font=previewFont();
  const layout=catalog.panels[state.panel].setup?.[id.slice(6)];
  if(setup.width!==w||setup.height!==h){setup.width=w;setup.height=h}
  const skin=catalog.skins[state.skin];
  const ink='#080b13',cyan=skin.pixel_size?skin.primary:'#84faff',white='#f4f5fc';
  mock.fillStyle=ink;mock.fillRect(0,0,w,h);
  function box(x,y,a,b,r,color){
    mock.beginPath();mock.roundRect(x,y,a,b,r);mock.fillStyle=color;mock.fill();
  }
  function text([x,y,width,height],value,size,color=white){
    mock.fillStyle=color;mock.textAlign='center';mock.textBaseline='middle';
    do {
      mock.font='600 '+size--+'px '+font+',sans-serif';
    } while(size>=11 && mock.measureText(value).width>width-6);
    mock.fillText(value,x+width/2,y+height/2+1,width-6);
  }
  function button(slot,name,primary=true){
    const [x,y,width,height]=slot;
    box(x,y,width,height,Math.round(height*.34),primary?cyan:'#222a3a');
    text(slot,name,height>=40?15:13,primary?ink:white);
  }

  // The dot stays inside the shell's allocated rectangle, including during blinks.
  function shell([x,y,width,height]){
    const dot=Math.round(height*.115),top=y+Math.ceil(dot/2),body=height-(top-y);
    if(style.setupFrame){
      const stroke=style.border?Math.min(style.width,Math.floor(body*.1)):Math.round(body*.058);
      const r=style.border?Math.min(style.radius,body/2):Math.round(body*.41);
      box(x,top,width,body,r,style.border?style.color:white);
      box(x+stroke,top+stroke,width-2*stroke,body-2*stroke,Math.max(0,r-stroke),ink);
      box(x+Math.round(width*.78)-dot/2,top-dot/2,dot,dot,dot/2,'#ff914a');
    }

  }

  // An illustrative symbol with clear margins. It carries no real pairing data.
  function codePlaceholder([x,y,side]){
    const unit=Math.floor(side/18);
    const left=x+Math.floor((side-13*unit)/2),top=y+Math.floor((side-13*unit)/2);
    const mark=(i,j,a,b,color=ink)=>box(left+i*unit,top+j*unit,a*unit,b*unit,0,color);
    box(x,y,side,side,6,white);
    for(const [i,j] of [[0,0],[8,0],[0,8]]){
      mark(i,j,5,5);mark(i+1,j+1,3,3,white);mark(i+2,j+2,1,1);
    }
    for(const part of [[6,0,1,2],[6,3,1,3],[0,6,3,1],[4,6,2,1],[8,6,2,1],
                       [11,6,2,1],[6,8,1,3],[8,8,2,2],[11,8,2,1],[11,9,1,2],
                       [8,10,1,3],[6,12,2,1],[10,12,3,1],[12,10,1,2]])mark(...part);
  }

  if(layout){
    shell(layout.shell);
    if(qr){
      if(layout.title)text(layout.title,label(layout.title[2]<120?'scan':'pairing'),16);
      codePlaceholder(layout.code);
    }else{
      text(layout.title,label(result?'saved':'setup'),18);
      if(layout.note)text(layout.note,label('pick'),14,'#c5cfdf');
    }
    if(layout.wifi)button(layout.wifi,'Wi-Fi');
    if(layout.bluetooth)button(layout.bluetooth,lang==='zh'?'蓝牙':lang==='ko'?'블루투스':'Bluetooth');
    const action=qr && lang==='ja' && layout.exit[2]<70 ? '中止' : label(qr?'cancel':result?'done':'exit');
    button(layout.exit,action,result);
  }else{
    text([0,0,w,h],msg('host'),14);
  }
  const data=mock.getImageData(0,0,w,h).data;
  for(let i=0;i<w*h;i++){
    const off=i*4;
    pixels[i]=((data[off]&248)<<8)|((data[off+1]&252)<<3)|(data[off+2]>>3);
  }
  if(layout)return animateSetup(ctx,layout,qr,result,cyan);
}

// Reuse the static, WASM-masked background. Display profiles guarantee the
// entire shell is inside the physical panel, away from text and the code.
function setupCell(width){
  return Math.max(2,Math.round(width*.234*.8*style.blockSize/48));
}
function animateSetup(ctx,layout,qr,result,cyan){
  const [x,y,w,h]=layout.shell;
  const top=Math.ceil(Math.round(h*.115)/2),body=h-top;
  const background=mock.getImageData(x,y,w,h);
  const layer=document.createElement('canvas');
  layer.width=w;layer.height=h;
  const pen=layer.getContext('2d',{willReadFrequently:true});
  const scale=.8,eyeWidth=w*.234*scale;
  const block=catalog.skins[state.skin].pixel_size ? setupCell(w) : 0;
  // Keep the smile's height and stroke tied to the unchanged shell height.
  const smileUnit=body/3;
  const dx=qr ? layout.code[0]+layout.code[2]/2-(x+w/2) : 0;
  const dy=qr ? layout.code[1]+layout.code[3]/2-(y+h/2) : 0;
  const distance=Math.hypot(dx,dy)||1;
  const bump=(t,center,spread)=>Math.exp(-(((t-center)/spread)**2));
  return ms=>{
    const t=(ms%4600)/4600,phase=2*Math.PI*t;
    const breath=Math.sin(phase*2);
    const look=.5-.5*Math.cos(phase*2);
    const blink=bump(t,.57,.017)+bump(t,.93,.016);
    const lift=result ? .088*bump(t,.087,.043)+.034*bump(t,.185,.035) : 0;
    const gazeX=qr ? dx/distance*(.018+.068*look) : result ? 0 : .054*Math.sin(phase)**3;
    const gazeY=qr ? dy/distance*(.015+.063*look) : result ? 0 : .032*look;
    const cy=top+body*(.5+gazeY+.024*breath-lift);
    pen.putImageData(background,0,0);
    for(const side of [-1,1]){
      const cx=w*(.5+side*.192*scale+gazeX);
      if(block){
        const columns=Math.max(4,Math.round(eyeWidth/block)),ox=Math.round(cx-columns*block/2);
        const gap=Math.min(style.pixelGap,block-2);
        const rows=Math.max(1,Math.round(body*(side<0 ? .34 : .43)*(1-blink)/block));
        const row=Math.round(cy-(result?1.5:rows/2)*block);
        for(let i=0;i<columns;i++){
          const edge=Math.min(i,columns-1-i);
          const skip=edge===0 && rows>2 ? 1 : 0;
          const start=result?Math.max(0,2-edge):skip;
          for(let j=start;j<(result?start+2:rows-skip);j++){
            const x=ox+i*block,y=row+j*block;
            if(gap){pen.fillStyle='#000';pen.fillRect(x,y,block,block)}
            pen.fillStyle=cyan;pen.fillRect(x,y,block-gap,block-gap);
          }
        }
        continue;
      }
      pen.beginPath();
      if(result){
        const half=eyeWidth*.40,base=cy+smileUnit*.14;
        const crown=base-smileUnit*(.65+.06*breath+lift)/2;
        pen.strokeStyle=cyan;pen.lineCap='round';pen.lineWidth=smileUnit*.32;
        pen.moveTo(cx-half,base);
        pen.bezierCurveTo(cx-half*.56,base+(crown-base)*4/3,
                          cx+half*.56,base+(crown-base)*4/3,cx+half,base);
        pen.stroke();
      }else{
        const open=body*(side<0 ? .42 : .54)*scale*(1+.025*breath);
        const height=open*(1-blink)+2*blink;
        pen.roundRect(cx-eyeWidth/2,cy-height/2,eyeWidth,height,Math.min(eyeWidth,height)*.41);
        pen.fillStyle=cyan;pen.fill();
      }
    }
    // Match the native RGB565 conversion on the dirty rectangle only.
    const patch=pen.getImageData(0,0,w,h),rgba=patch.data;
    for(let i=0;i<rgba.length;i+=4){
      rgba[i]=((rgba[i]>>3)*255/31)|0;
      rgba[i+1]=((rgba[i+1]>>2)*255/63)|0;
      rgba[i+2]=((rgba[i+2]>>3)*255/31)|0;
    }
    ctx.putImageData(patch,x,y);
  };
}
