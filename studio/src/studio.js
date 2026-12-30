const $=id=>document.getElementById(id);
const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches;
const state={backend:'vector',lang:'en',id:'happy',ms:260,playing:!reduced,loop:true,speed:1,demo:false,
  panel:catalog.panels.findIndex(v=>v.id==='k151'),skin:catalog.skins.findIndex(v=>v.id==='pixel')};
const defaults={blockSize:8,pixelGap:0,battery:false,caption:false,signal:false,decorations:true,setupFrame:true,border:false,
  color:'#83efdb',width:3,radius:18};
const style={...defaults};
const messages={
  wall:['Expression wall','表情墙'],
  blockSize:['Block size','像素块大小'],pixelGap:['Black gap','黑色间隙'],
  compare:['Compare','对比'],benchmark:['Benchmark','跑分'],cost:['WASM · Mean time per frame','WASM · 平均每帧耗时'],
  sampling:['Measuring…','测量中…'],timingNote:['240 frames each · Excludes display composition and canvas','各 240 帧 · 不含显示合成和画布绘制'],
  zoomEye:['Magnify left eye','放大左眼'],splitLabel:['Drag to compare Vector and SDF','拖动对比 Vector 和 SDF'],
  lower:['less time','耗时更短'],equalTime:['Within 1%','相差不到 1%'],
  title:['Expression Gallery','表情图鉴'],library:['Library','表情库'],shortcuts:['Shortcuts','快捷键'],
  search:['Search expressions','搜索表情'],prev:['Previous','上一个表情'],next:['Next','下一个表情'],
  toggle:['Play / Pause','播放 / 暂停'],demo:['Play dialogue','模拟对话'],stop:['Exit dialogue','退出对话'],
  ready:['WASM ready','WASM 就绪'],trigger:['Trigger','触发条件'],motion:['Motion','动作表现'],
  play:['Play','播放'],pause:['Pause','暂停'],replay:['Replay','重播'],loop:['Loop','循环'],
  expand:['Expand','放大'],collapse:['Restore','还原'],notice:['Notification','通知'],
  semantic:['Semantic','语义判断'],event:['Device event','设备事件'],host:['Host preview','固件页面示意'],
  empty:['No expressions found','未找到表情'],clear:['Clear search','清空搜索'],
  battery:['Battery','电量'],signal:['Signal','信号'],caption:['Caption','底部文字'],
  decorations:['Expression details','表情装饰'],overlays:['Visible layers','显示图层'],only:['Eyes only','只看眼睛'],
  displayLanguage:['Preview language','预览语言'],followStudio:['Match Studio','跟随 Studio'],
  setupFrame:['Setup eye frame','配网眼框'],cancel:['Cancel','取消'],pick:['Choose a connection method','请选择连接方式'],
  pairing:['Scan to connect','扫码连接'],
  border:['Custom frame','自定义边框'],color:['Color','颜色'],thickness:['Width','宽度'],radius:['Corner radius','圆角'],
  settings:['Display settings','显示设置'],close:['Close','关闭'],reset:['Reset','重置'],done:['Done','完成'],
  panel:['Display','屏幕'],skin:['Skin','皮肤'],speed:['Speed','速度'],seek:['Timeline','时间轴'],
  setup:['Wi-Fi setup','无线网络设置'],scan:['Scan code','扫码配网'],saved:['Wi-Fi saved','已保存网络'],exit:['Exit','退出']
};
const msg=id=>messages[id][state.lang==='zh'?1:0];
const tabs=[['Expressions','Call states','Interactions','Motion','Alerts','Setup'],
            ['对话表情','通话状态','本机互动','动作配合','通知提示','配网']];
const icons={
  wall:'<rect x="3" y="3" width="7" height="7" rx="1.4"/><rect x="14" y="3" width="7" height="7" rx="1.4"/><rect x="3" y="14" width="7" height="7" rx="1.4"/><rect x="14" y="14" width="7" height="7" rx="1.4"/>',
  timer:'<circle cx="12" cy="14" r="8"/><path d="M12 10v4l3-2M9 2h6m-3 0v4m6 2 2-2"/>',
  monitor:'<rect x="2" y="3" width="20" height="14" rx="2"/><path d="M12 17v4M7 21h10"/>',
  down:'<path d="m5 9 7 7 7-7"/>',expand:'<path d="M8 3H3v5M16 3h5v5M3 16v5h5M21 16v5h-5"/>',
  collapse:'<path d="M3 8h5V3M21 8h-5V3M8 21v-5H3M16 21v-5h5"/>',
  search:'<circle cx="10.5" cy="10.5" r="7"/><path d="m16 16 5 5"/>',
  next:'<path fill="currentColor" d="M5 5v14l11-7z"/><path stroke-width="2.4" d="M19 5v14"/>',
  prev:'<path fill="currentColor" d="M19 5v14L8 12z"/><path stroke-width="2.4" d="M5 5v14"/>',
  play:'<path fill="currentColor" d="M6 3.8v16.4L20 12z"/>',
  pause:'<path stroke-width="4" d="M8 5.5v13M16 5.5v13"/>',
  stop:'<rect x="5" y="5" width="14" height="14" rx="1" fill="currentColor"/>',
  restart:'<path d="M4 4v6h6M4 10a8.3 8.3 0 1 1 .3 5.6"/>',
  loop:'<path d="m16 2 4 4-4 4m4-4H9Q3 6 3 12m5 10-4-4 4-4m-4 4h11q6 0 6-6"/>',
  sliders:'<path d="M3 7h4m4 0h10M3 17h10m4 0h4"/><circle cx="9" cy="7" r="2.4"/><circle cx="15" cy="17" r="2.4"/>',
  globe:'<circle cx="12" cy="12" r="9"/><ellipse cx="12" cy="12" rx="4" ry="9"/><path d="M3 12h18"/>',
  close:'<path d="m5 5 14 14M5 19 19 5"/>'
};
const svg=name=>'<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+icons[name]+'</svg>';
function progress(el){
  el.style.setProperty('--progress',100*(+el.value- +el.min)/(+el.max- +el.min)+'%');
}
function updateButtons(){
  const expanded=document.body.classList.contains('expanded');
  for(const key of ['prev','next','loop','replay','play','expand','settings','close','panel','skin','speed','seek']){
    const term=key==='play'&&state.playing?'pause':key==='expand'&&expanded?'collapse':key;
    $(key).title=msg(term);$(key).setAttribute('aria-label',msg(term));
    if(key==='play'||key==='expand')$(key).innerHTML=svg(term);
  }
  $('loop').setAttribute('aria-pressed',state.loop);
  $('demo').innerHTML=svg(state.demo?'stop':'play')+msg(state.demo?'stop':'demo');
}
function localize(){
  const zh=state.lang==='zh';
  document.documentElement.lang=zh?'zh-CN':'en';
  document.title='Aster Studio · '+msg('title');
  document.querySelectorAll('[data-msg]').forEach(el=>el.textContent=msg(el.dataset.msg));
  $('ready').textContent=msg('ready');
  $('openWall').setAttribute('aria-label',msg('wall'));
  $('openWall').title=msg('wall');
  $('search').placeholder=state.lang==='en' && innerWidth<=760?'Search…':msg('search');$('search').setAttribute('aria-label',msg('search'));
  [...$('tabs').children].forEach((el,i)=>el.textContent=tabs[zh?1:0][i]);
  const names=zh?{square:'方屏',round:'圆屏',cutout:'异形屏',portrait:'竖屏'}:
    {square:'Square',round:'Round',cutout:'Cutout',portrait:'Portrait'};
  const devices={k151:'K151 / Core',stick:'StickS3 / Plus2',atom:'AtomS3R',cardputer:'Cardputer-Adv',watcher:'Watcher',passport:'AI Passport'};
  $('panel').replaceChildren(...catalog.panels.map((p,i)=>new Option(names[p.id]||devices[p.id]||p.id,i)));
  $('panel').value=state.panel;
  localizeComparison();refreshGallery();updateButtons();redraw();
}
function updateStyle(){
  const panel=catalog.panels[state.panel];
  $('resolution').textContent=panel.width+' × '+panel.height+' px';
  $('radius').min=panel.radius||0;
  $('radius').max=Math.max(36,panel.radius||0);
  for(const key in style){
    const el=$(key);
    if(el.type==='checkbox')el.checked=style[key];
    else el.value=style[key];
    if(el.type==='range'){
      if(key==='radius' && panel.outline==='circle'){
        el.style.setProperty('--progress','100%');
      }else progress(el);
      if(key!=='blockSize' && key!=='pixelGap')el.nextElementSibling.value=el.value+' px';
    }
  }
  $('borderTools').disabled=!style.border;
  $('radius').disabled=catalog.panels[state.panel].outline==='circle';
  document.body.classList.toggle('pixel',!!catalog.skins[state.skin].pixel_size);
  $('swatch').style.background=catalog.skins[state.skin].primary;
  paintTiles();redraw();
}
function setupOptions(){
  for(const key of ['signal','battery','caption','decorations','setupFrame']){
    const row=document.createElement('label');row.className='option';
    row.innerHTML='<span data-msg="'+key+'"></span><input type="checkbox" role="switch" id="'+key+'">';
    $('toggles').append(row);
  }
  for(const key of Object.keys(defaults)){
    const el=$(key);
    el.oninput=()=>{
      style[key]=el.type==='checkbox'?el.checked:el.type==='range'?+el.value:el.value;
      updateStyle();
    };
  }
  $('eyes').onclick=()=>{
    Object.assign(style,{signal:false,battery:false,caption:false,decorations:false,setupFrame:false,border:false});
    updateStyle();
  };
  $('reset').onclick=()=>{Object.assign(style,defaults);updateStyle()};
  $('settings').onclick=()=>$('options').showModal();
  $('close').onclick=$('done').onclick=()=>$('options').close();
  $('options').onclick=e=>{if(e.target===$('options')){
    const b=e.target.getBoundingClientRect();
    if(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom)e.target.close();
  }};
  $('expand').onclick=()=>{document.body.classList.toggle('expanded');updateButtons();window.scrollTo(0,0)};
  $('skin').replaceChildren(...catalog.skins.map((p,i)=>new Option(p.id[0].toUpperCase()+p.id.slice(1),i)));
  $('skin').value=state.skin;
  for(const key of ['panel','skin']) $(key).onchange=()=>{state[key]=+$(key).value;updateStyle()};
  $('lang').onchange=()=>{state.lang=$('lang').value;localize();paintTiles()};
}
async function boot(){
  const bytes=Uint8Array.from(atob(wasmBase64),ch=>ch.charCodeAt(0));
  const {instance}=await WebAssembly.instantiate(bytes,{});
  wasm=instance.exports;wasm._initialize();
  document.querySelectorAll('[data-icon]').forEach(el=>el.innerHTML=svg(el.dataset.icon));
  const [scene,skin]=location.hash.slice(1).split('/');
  const selection=catalog.skins.findIndex(v=>v.id===skin);
  if(selection>=0)state.skin=selection;
  if(indices.has(scene)){
    state.id=scene;
    state.ms=reduced ? keyTimes[scene]??420 : 0;
  }
  setupOptions();setupGallery();setupPlayer();setupComparison();localize();updateStyle();
  setupWall();
  if(scene==='wall')openWall();
  requestAnimationFrame(animate);
}
boot().catch(err=>{
  $('error').textContent='Unable to start Studio. '+err.message;
  $('error').hidden=false;$('ready').textContent='WASM unavailable';
});
