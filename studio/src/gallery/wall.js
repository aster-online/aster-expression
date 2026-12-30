// One clock drives the visible tiles. Stagger long tracks so idle blinks
// don't sweep the entire wall at once. Hold short poses between replays.
const wallTiles=[];
let wallClock=0,wallLast=null,wallPlaying=false;
function wallTime(id,ms){
  const length=sceneDuration(id);
  const start=keyTimes[id]??(length>=4000 ? 190+(indices.get(id)*337)%1550 : 420);
  if(id==='interrupt')return Math.min(length-1,(ms+start)%1900);
  return (ms+start)%length;
}
function drawWallTile(tile){
  render(tile.canvas,tile.id,wallTime(tile.id,wallClock),true);
}
function animateWall(ts){
  if(!wallPlaying || document.hidden || (wallLast!==null && ts-wallLast<62))return;
  if(wallLast!==null)wallClock+=Math.min(150,ts-wallLast);
  wallLast=ts;
  for(const tile of wallTiles)if(tile.visible)drawWallTile(tile);
}
function setWallPlayback(playing){
  wallPlaying=playing;
  wallLast=null;
  const label=msg(playing?'pause':'play');
  $('wallPlay').innerHTML=svg(playing?'pause':'play');
  $('wallPlay').title=label;
  $('wallPlay').setAttribute('aria-label',label);
}
function wallSkin(){
  for(const btn of $('wallSkins').children)
    btn.setAttribute('aria-pressed',+btn.dataset.skin===state.skin);
  for(const tile of wallTiles)if(tile.visible)drawWallTile(tile);
}
function openWall(){
  if($('wall').open)return;
  hover=null;
  wallClock=0;
  if(!wallTiles.length){
    const observer=new IntersectionObserver(entries=>{
      for(const entry of entries){
        const tile=wallTiles[+entry.target.dataset.index];
        tile.visible=entry.isIntersecting;
        if(tile.visible)drawWallTile(tile);
      }
    },{root:$('wall'),rootMargin:'100px 0px'});
    for(const id of all){
      const button=document.createElement('button'),canvas=document.createElement('canvas');
      const label=document.createElement('span');
      button.dataset.index=wallTiles.length;
      button.dataset.scene=id;
      canvas.setAttribute('aria-hidden','true');
      button.append(canvas,label);
      button.onclick=()=>{
        $('wall').close();
        $('search').value='';
        choose(id,true);
        window.scrollTo(0,0);
      };
      $('wallGrid').append(button);
      wallTiles.push({id,canvas,label,visible:false});
      observer.observe(button);
    }
  }
  for(const {label,id} of wallTiles){
    label.lang=previewLanguage();
    label.textContent=previewTitle(id);
  }
  $('wallClose').setAttribute('aria-label',msg('close'));
  $('wallSkins').setAttribute('aria-label',msg('skin'));
  setWallPlayback(state.playing);
  $('wall').showModal();
  $('wall').scrollTop=0;
  wallSkin();
}
function setupWall(){
  $('wallCount').textContent=all.length;
  for(const id of ['pixel','classic','amber']){
    const index=catalog.skins.findIndex(s=>s.id===id);
    const button=document.createElement('button');
    button.dataset.skin=index;
    button.textContent=id[0].toUpperCase()+id.slice(1);
    button.onclick=()=>{
      $('skin').value=index;
      $('skin').onchange();
      wallSkin();
      location.replace('#wall/'+id);
    };
    $('wallSkins').append(button);
  }
  $('openWall').onclick=()=>{
    openWall();
    location.replace('#wall/'+catalog.skins[state.skin].id);
  };
  $('wallPlay').onclick=()=>setWallPlayback(!wallPlaying);
  $('wallClose').onclick=()=>$('wall').close();
  $('wall').onclose=()=>{
    lastTick=lastPaint=0;
    location.replace('#'+state.id+'/'+catalog.skins[state.skin].id);
  };
}
