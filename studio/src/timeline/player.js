function stepAt(t){
  if(t<1600)return 'connecting';
  if(t<2600)return 'listening';
  if(t<4000)return 'thinking';
  if(t<4200)return 'speaking';
  if(t<5150)return 'surprised';
  if(t<5300)return 'speaking';
  if(t<6200)return 'happy';
  if(t<6380)return 'interrupt';
  return 'listening';
}
function duration(){
  return state.demo ? 7400 : sceneDuration(state.id);
}
function sceneDuration(id){
  const item=catalog.scenes[indices.get(id)];
  return item.duration_ms||({idle:8000,ending:1400,connecting:4600,shake:1700,
    survey:3491,nod:1700,dance:3140}[id]||4600);
}
let lastTick=0,lastPaint=0,lastStep=null;
function redraw(){
  const id=state.demo?'dialogue':state.id;
  const t=Math.min(state.ms,duration()-1);
  previewFrame(id,t);
  if(state.demo && lastStep!==stepAt(t)){lastStep=stepAt(t);updateDetails(lastStep)}
  $('seek').max=duration();$('seek').value=Math.round(state.ms);
  progress($('seek'));
  $('time').value=(state.ms/1000).toFixed(2)+' / '+(duration()/1000).toFixed(2)+' s';
}
function animate(ts){
  if($('wall').open){animateWall(ts);requestAnimationFrame(animate);return}
  const dt=lastTick?ts-lastTick:0;
  lastTick=ts;
  if(state.playing){
    state.ms+=dt*state.speed;
    if(state.ms>=duration()){
      if(state.loop)state.ms%=duration();
      else{state.ms=duration();state.playing=false;updateButtons();redraw()}
    }
  }
  const interval=1000/60;
  if(!lastPaint || ts-lastPaint>=interval-.5){
    if(state.playing) redraw();
    if(hover) render(hover.canvas,hover.id,(ts-hover.start)%Math.max(600,
      catalog.scenes[indices.get(hover.id)].duration_ms||4600),true);
    lastPaint=!lastPaint || ts-lastPaint>=interval*2 ? ts : lastPaint+interval;
  }
  requestAnimationFrame(animate);
}
function playback(){
  if(state.ms>=duration())state.ms=0;
  state.playing=!state.playing;lastTick=0;
  updateButtons();redraw();
}
function setupPlayer(){
  $('next').onclick=()=>move(1);$('prev').onclick=()=>move(-1);
  $('play').onclick=$('screen').onclick=playback;
  $('replay').onclick=()=>{state.ms=0;state.playing=true;lastTick=0;updateButtons();redraw()};
  $('loop').onclick=()=>{state.loop=!state.loop;updateButtons()};
  $('seek').oninput=()=>{
    state.playing=false;state.ms=+$('seek').value;updateButtons();redraw();
  };
  $('speed').onchange=()=>{state.speed=+$('speed').value};
  $('demo').onclick=()=>{
    if(state.demo){choose(state.id,false);return}
    $('search').value='';state.demo=true;state.playing=true;state.ms=0;lastTick=0;
    lastStep=null;refreshGallery();updateButtons();redraw();
    if(innerWidth<=760)$('player').scrollIntoView();
  };
  document.onvisibilitychange=()=>{lastTick=lastPaint=0};
  document.addEventListener('keydown',e=>{
    if($('wall').open || $('options').open || e.metaKey||e.ctrlKey||e.altKey)return;
    if(e.key==='Escape' && document.body.classList.contains('expanded')){$('expand').click();return}
    if(e.target.matches('input,select'))return;
    if(e.key==='ArrowRight'||e.key==='ArrowLeft'){
      e.preventDefault();move(e.key==='ArrowRight'?1:-1);
    }else if(e.code==='Space'){
      e.preventDefault();if(!e.repeat)playback();
    }
  });
}
