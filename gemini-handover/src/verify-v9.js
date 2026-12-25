const puppeteer=require('/home/hatch/workspace/.tools/node_modules/puppeteer-core');
const EXE='/home/hatch/workspace/.tools/browsers/chrome-headless-shell/linux-159.0.8154.112/chrome-headless-shell-linux64/chrome-headless-shell';
const FILE='file:///home/hatch/workspace/your_files/ds-game-round/'+encodeURIComponent('小小英杰-GeminiV9深度重做版-20261225.html');
const OUT='/home/hatch/workspace/your_files/ds-game-round/screenshots-gemini-v9/';
const fs=require('fs'),crypto=require('crypto');fs.mkdirSync(OUT,{recursive:true});
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{
 const browser=await puppeteer.launch({executablePath:EXE,args:['--no-sandbox','--disable-gpu','--autoplay-policy=no-user-gesture-required']});
 const page=await browser.newPage();const errors=[];
 page.on('pageerror',e=>errors.push(e.message));
 await page.setViewport({width:393,height:852,isMobile:true,hasTouch:true});
 await page.goto(FILE+'?test=1',{waitUntil:'load',timeout:120000});
 await page.waitForSelector('#testout',{timeout:60000});
 const t=await page.$eval('#testout',e=>e.textContent);
 console.log(t.split('\n')[0]);console.log(t.split('\n').filter(l=>l.startsWith('FAIL')).join('\n')||'NO FAIL');
 // 17素材生效: 页面A键与文件base64长度/哈希比对
 const adir='/home/hatch/workspace/ds-game-round/gemini-v9/assets/';
 const expect={};for(const f of fs.readdirSync(adir)){const k=f.rsplit?f:f.replace(/\.(png|jpg)$/,'');expect[k]=crypto.createHash('md5').update(fs.readFileSync(adir+f).toString('base64')).digest('hex');}
 const got=await page.evaluate(()=>{const o={};for(const k of Object.keys(window.__expectKeys||{})){}return null;}).catch(()=>null);
 const pageHashes=await page.evaluate((keys)=>{const o={};for(const k of keys){const v=A[k]||'';o[k]=v.split(',')[1]||'';}return o;},Object.keys(expect));
 let ok=0;for(const k in expect){const h=crypto.createHash('md5').update(pageHashes[k]).digest('hex');const good=h===expect[k];if(good)ok++;console.log('ASSET',k,good?'OK':'MISMATCH');}
 console.log('ASSETS_OK',ok+'/17');
 // 逐屏截图+逐键: hub四职业
 for(const cls of ['sword','axe','fan','staff']){
  await page.goto(`${FILE}?scene=hub&cls=${cls}&gear=high`,{waitUntil:'load',timeout:120000});await sleep(1200);
  await page.screenshot({path:OUT+'hub-'+cls+'.png'});
 }
 const btns=await page.evaluate(()=>[...document.querySelectorAll('button,[onclick]')].map(e=>(e.textContent||'').trim().slice(0,20)).filter(Boolean));
 console.log('HUB_BUTTONS',btns.length,JSON.stringify([...new Set(btns)].slice(0,40)));
 const screens=[['equip',()=>openEquip&&openEquip()],['bag',()=>openBag&&openBag()],['forge',()=>openForge&&openForge()],['pet',()=>openPet&&openPet()],['dungeons',()=>{S.lv=42;S.clearedDiff={5:3};openDungeons();}],['reform',()=>{S.mats['精致之魂']=9;S.mats['无瑕之魄']=4;openReform();}]];
 for(const [name,fn] of screens){
  try{await page.evaluate(fn);await sleep(700);await page.screenshot({path:OUT+name+'.png'});
   const info=await page.evaluate(()=>({broken:[...document.images].filter(i=>i.complete&&i.naturalWidth===0).length,overflow:document.documentElement.scrollWidth>393+2,text:document.body.innerText.length}));
   console.log('SCREEN',name,JSON.stringify(info));
  }catch(e){console.log('SCREEN_FAIL',name,e.message.slice(0,120));}
 }
 // 深渊可进入实测
 await page.goto(FILE+'?scene=battle&cls=sword&gear=high&dungeon=5&wave=2',{waitUntil:'load',timeout:120000});await sleep(1500);
 const abyss=await page.evaluate(()=>{try{B.diff=3;spawnWave();buildStage();renderBattle();return 'entered diff='+B.diff;}catch(e){return 'ERR '+e.message;}});
 console.log('ABYSS',abyss);await page.screenshot({path:OUT+'abyss-boss.png'});
 // 48技能量测
 const rows=[];
 for(const cls of ['sword','axe','fan','staff'])for(let i=0;i<12;i++){
  await page.goto(`${FILE}?scene=battlefx&cls=${cls}&gear=high&wave=2&skill=${i}`,{waitUntil:'load',timeout:120000});
  await sleep(2200);
  const m=await page.evaluate(()=>window.__chiefAvMeasure?window.__chiefAvMeasure():null);
  rows.push({cls,skill:i,...(m||{})});
  if(i===11)await page.screenshot({path:OUT+'ult-'+cls+'.png'});
 }
 const sum={};for(const r of rows){const k=r.skill>=11?'ult':'active';sum[k]=sum[k]||{n:0,maxParticles:0,maxLayers:0,maxVoices:0,maxShakeMs:0};
  const s=sum[k];s.n++;s.maxParticles=Math.max(s.maxParticles,r.particles||0);s.maxLayers=Math.max(s.maxLayers,r.layers||0);s.maxVoices=Math.max(s.maxVoices,r.maxVoices||0);s.maxShakeMs=Math.max(s.maxShakeMs,r.shakeMs||0);}
 console.log('AV48',JSON.stringify(sum));
 fs.writeFileSync('/home/hatch/workspace/ds-game-round/gemini-v9/av48.json',JSON.stringify({sum,rows},null,1));
 console.log('ERRORS',errors.length?[...new Set(errors)].join('|'):'none');
 await browser.close();
})().catch(e=>{console.error(e);process.exit(1);});
