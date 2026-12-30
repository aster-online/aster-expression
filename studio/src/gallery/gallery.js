const previewLanguage=()=>$('previewLanguage').value || state.lang;
const previewTitle=id=>catalog.titles[previewLanguage()][id];
const previewFont=()=>({ja:'"Hiragino Sans"',ko:'"Apple SD Gothic Neo"',zh:'"PingFang SC"'}[previewLanguage()] || 'Arial');
const normalized=s=>s.normalize('NFKD').replace(/\p{M}/gu,'').toLowerCase();
const searchKeys=new Map(catalog.scenes.map(({id})=>[id,
  [id,...Object.values(catalog.titles).map(titles=>titles[id])].map(normalized)]));
const groups=catalog.groups, all=groups.flat();
const indices=new Map(catalog.scenes.map((s,i)=>[s.id,i]));
const groupOf=id=>groups.findIndex(g=>g.includes(id));
const sceneText=id=>state.lang==='zh'?catalog.zh[id]:catalog.scenes[indices.get(id)];
const keyTimes={proud:390,interrupt:77,hello:400,surprised:180,happy:260,shy:420,ending:400,
   thinking:300,tickle:430,dance:230,curious:540,sad:620,shake:230,nod:420};
let tiles=[], hover=null;
function matches(){
  const query=normalized($('search').value.trim());
  if(!query) return null;
  return all.filter(id=>searchKeys.get(id).some(value=>value.includes(query)));
}
function showTab(i) {
  $('search').value='';
  choose(groups[i][0],false);
}
function paintTiles(){
  for(const {canvas,id} of tiles) render(canvas,id,keyTimes[id]??420,true);
}
function refreshGallery(){
  const results=matches();
  const list=results||groups[groupOf(state.id)];
  $('count').textContent=results?list.length:all.length;
  $('empty').hidden=!!list.length;
  $('info').hidden=!list.length;
  [...$('tabs').children].forEach((tab,i)=>tab.setAttribute('aria-pressed',!results&&groupOf(state.id)===i));
  if(tiles.map(x=>x.id).join()!==list.join()){
    hover=null;
    $('grid').replaceChildren();
    tiles=list.map(id=>{
      const button=document.createElement('button'), canvas=document.createElement('canvas');
      const title=document.createElement('span'),code=document.createElement('span');
      button.className='tile';button.dataset.id=id;title.className='title';code.className='id';
      canvas.setAttribute('aria-hidden','true');code.textContent=id;
      button.append(canvas,title,code);$('grid').append(button);
      button.onclick=()=>choose(id,true);
      button.onpointerenter=e=>{
        if(e.pointerType==='mouse' && !reduced) hover={canvas,id,start:performance.now()};
      };
      button.onpointerleave=()=>{
        if(hover?.canvas===canvas){hover=null;render(canvas,id,keyTimes[id]??420,true)}
      };
      return {button,canvas,title,id};
    });
    paintTiles();
  }
  for(const tile of tiles){
    tile.title.lang=previewLanguage();
    tile.title.textContent=previewTitle(tile.id);
    tile.button.setAttribute('aria-pressed',tile.id===state.id&&!state.demo);
  }
  updateDetails(state.demo?stepAt(state.ms):state.id);
}
function updateDetails(id){
  const item=sceneText(id),group=groupOf(id);
  $('name').lang=previewLanguage();
  $('name').textContent=previewTitle(id);
  $('key').textContent=id;
  $('source').textContent=msg(group===0?'semantic':group===5?'host':group===4?'notice':'event');
  $('quote').textContent=group===0?'“'+item.example+'”':item.example;
  $('trigger').textContent=item.trigger;
  $('motion').textContent=item.visual;
}
function move(dir){
  const list=matches()||all;
  if(!list.length)return;
  const id=list[(list.indexOf(state.id)+dir+list.length)%list.length];
  choose(id,false);
}
function choose(id,scroll){
  const playing=state.playing;
  state.demo=false;state.id=id;state.ms=playing?0:keyTimes[id]??420;
  state.ms=Math.min(duration(),state.ms);
  refreshGallery();updateButtons();redraw();
  if(scroll && innerWidth<=760) $('player').scrollIntoView({block:'start',behavior:reduced?'instant':'smooth'});
}
function setupGallery(){
  $('previewLanguage').onchange=()=>{refreshGallery();paintTiles();redraw()};
  groups.forEach((g,i)=>{
    const tab=document.createElement('button');
    tab.onclick=()=>showTab(i);
    $('tabs').append(tab);
  });
  $('search').oninput=()=>{
    const list=matches();
    if(list?.length&&!list.includes(state.id)) choose(list[0],false);
    else refreshGallery();
  };
  $('clear').onclick=()=>{$('search').value='';refreshGallery();$('search').focus()};
}
