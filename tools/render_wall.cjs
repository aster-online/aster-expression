// Capture real frames from the offline Studio, including the host setup mocks.
// Requires playwright-core, CHROME_BIN and ffmpeg on PATH.
const {chromium}=require('playwright-core');
const {execFileSync}=require('node:child_process');
const {pathToFileURL}=require('node:url');
const fs=require('node:fs');
const path=require('node:path');
const root=path.resolve(__dirname,'..');
const destination=path.join(root,'docs');
const output=path.join(root,'build','gallery');

async function capture(page,skin){
  const strip=skin==='skins';
  const folder=path.join(output,skin);
  fs.mkdirSync(folder,{recursive:true});
  const frames=strip?108:60;
  for(let i=0;i<frames;i++){
    const png=await page.evaluate(({skin,i,strip})=>{
      const surface=document.createElement('canvas');
      const columns=6,cellWidth=180,cellHeight=150,gutter=8;
      surface.width=strip?1000:columns*(cellWidth+gutter)+gutter;
      surface.height=strip?256:Math.ceil(all.length/columns)*(cellHeight+gutter)+gutter;
      const ctx=surface.getContext('2d');
      ctx.fillStyle='#141a20';
      ctx.fillRect(0,0,surface.width,surface.height);
      ctx.textAlign='center';
      ctx.textBaseline='middle';
      const draw=(id,preset,time,x,y,w,h,title)=>{
        state.skin=catalog.skins.findIndex(s=>s.id===preset);
        const canvas=document.createElement('canvas');
        render(canvas,id,time,true);
        ctx.save();
        ctx.beginPath();
        ctx.roundRect(x,y,w,h,strip?14:10);
        ctx.clip();
        ctx.fillStyle='#000';
        ctx.fillRect(x,y,w,h);
        ctx.imageSmoothingEnabled=preset!=='pixel';
        // Preserve the entire panel for setup artwork. Native animation only
        // uses the central band, leaving a little more room for the title.
        if(id.startsWith('setup_')){
          ctx.drawImage(canvas,x+10,y+3,w-20,(w-20)*.75);
        }else{
          ctx.drawImage(canvas,0,16,320,208,x,y,w,w*.65);
        }
        ctx.fillStyle=strip?catalog.skins[state.skin].primary:'#cdd9df';
        ctx.font=strip?'bold 22px Arial, sans-serif':'bold 16px Arial, sans-serif';
        ctx.fillText(title,x+w/2,y+h-(strip?23:15));
        ctx.restore();
      };
      if(strip){
        // Three skins share the same scene and millisecond.
        const sequence=[['curious',500],['cuddle',460],['alarm',0],['proud',390],['surprised',240],['shy',440]];
        const [id,start]=sequence[Math.floor(i/18)];
        const ms=(start+i%18*60)%sceneDuration(id);
        ['pixel','classic','amber'].forEach((preset,j)=>{
          draw(id,preset,ms,10+j*330,10,320,236,preset[0].toUpperCase()+preset.slice(1));
        });
      }else{
        all.forEach((id,index)=>{
          const remaining=all.length-Math.floor(index/columns)*columns;
          const offset=Math.max(0,columns-remaining)/2;
          const x=gutter+(index%columns+offset)*(cellWidth+gutter);
          const y=gutter+Math.floor(index/columns)*(cellHeight+gutter);
          draw(id,skin,wallTime(id,i*80),x,y,cellWidth,cellHeight,previewTitle(id));
        });
      }
      return surface.toDataURL().split(',')[1];
    },{skin,i,strip});
    fs.writeFileSync(path.join(folder,String(i).padStart(3,'0')+'.png'),Buffer.from(png,'base64'));
  }
  const file=path.join(destination,strip?'skins.gif':skin+'-wall.gif');
  execFileSync('ffmpeg',['-v','error','-y','-framerate',strip?'50/3':'25/2',
    '-i',path.join(folder,'%03d.png'),'-frames:v',String(frames),'-filter_complex',
    'split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none:diff_mode=rectangle','-loop','0',file]);
  console.log(path.basename(file),fs.statSync(file).size,'bytes');
}

(async()=>{
  const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN,
    args:['--disable-background-networking']});
  try{
    const page=await browser.newPage({offline:true,reducedMotion:'reduce'});
    await page.goto(pathToFileURL(path.join(root,'build/studio/Aster-Studio.html')).href);
    await page.waitForFunction(()=>document.querySelector('#ready').textContent.includes('ready'));
    for(const skin of ['skins','pixel','classic','amber'])await capture(page,skin);
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
