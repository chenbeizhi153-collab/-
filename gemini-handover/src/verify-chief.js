const puppeteer=require('/home/hatch/workspace/.tools/node_modules/puppeteer-core');
const EXE='/home/hatch/workspace/.tools/browsers/chrome-headless-shell/linux-159.0.8154.112/chrome-headless-shell-linux64/chrome-headless-shell';
const FILE='file://'+(process.argv[2]||'/home/hatch/workspace/ds-game-round/game.html');
const OUT='/home/hatch/workspace/your_files/ds-game-round/screenshots-round7-chief/';
const fs=require('fs');fs.mkdirSync(OUT,{recursive:true});
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{
 const browser=await puppeteer.launch({executablePath:EXE,args:['--no-sandbox','--disable-gpu','--autoplay-policy=no-user-gesture-required']});
 const page=await browser.newPage();const errors=[];
 page.on('pageerror',e=>errors.push(e.message));
 await page.setViewport({width:393,height:852,isMobile:true,hasTouch:true});
 // 1) 内置测试
 await page.goto(FILE+'?test=1',{waitUntil:'load',timeout:120000});
 await page.waitForSelector('#testout',{timeout:60000});
 const testTxt=await page.$eval('#testout',e=>e.textContent);
 console.log(testTxt.split('\n')[0]);
 console.log(testTxt.split('\n').filter(l=>l.startsWith('FAIL')).join('\n')||'NO FAIL');
 // 2) 终审模拟:每难度奖励结算(缩至可跑规模注明)+胜率
 const sim=await page.evaluate(()=>{
   const sim=window.CHIEF_R7.sim,core=window.CHIEF_R7.core;
   const out={reward:{},winRate:{},boss42:{},reform:{}};
   for(let d=0;d<4;d++){
     out.reward[d]=sim.simulateRewards(d,100000,251225);
     out.winRate[d]=[100,112,124].map(dps=>({dps,...sim.simulateWinRate(d,dps,1000,251225,10000)}));
     B={diff:d,affix:{}};const b=enemyStats(42,true,false);
     out.boss42[d]={hp:b.hp,atk:b.atk,def:b.def};
   }
   // 改造材料期望(种子模拟单槽满改)
   let seed=251225;const rng=()=>{seed=(seed*1103515245+12345)%2147483648;return seed/2147483648;};
   let soul=0,spirit=0,tries=0;const N=20000;
   for(let k=0;k<N;k++){const slot={level:0,fails:0};
     const mats={'精致之魂':9999,'无瑕之魄':9999,soul:9999,spirit:9999};
     const s0=mats.soul,p0=mats.spirit;
     while(slot.level<6){tries++;core.reformAttempt(slot,mats,rng);}
     soul+=s0-(mats.soul!=null?mats.soul:mats['精致之魂']);
     spirit+=p0-(mats.spirit!=null?mats.spirit:mats['无瑕之魄']);}
   out.reform={avgSoul:+(soul/N).toFixed(1),avgSpirit:+(spirit/N).toFixed(1),avgTries:+(tries/N).toFixed(1)};
   return out;
 });
 console.log('SIM',JSON.stringify(sim,null,1));
 fs.writeFileSync('/home/hatch/workspace/ds-game-round/round7/sim-chief.json',JSON.stringify(sim,null,1));
 // 3) 48技能视听量测
 let avRows=[];
 for(const cls of ['sword','axe','fan','staff'])for(let i=0;i<12;i++){
  await page.goto(`${FILE}?scene=battlefx&cls=${cls}&gear=high&wave=2&skill=${i}`,{waitUntil:'load',timeout:120000});
  await sleep(2600);
  const m=await page.evaluate(()=>window.__chiefAvMeasure());
  avRows.push({cls,skill:i,...(m||{})});
 }
 const kindOf=i=>i>=11?'ult':'active';
 const avSummary={};
 for(const r of avRows){const k=kindOf(r.skill);
   avSummary[k]=avSummary[k]||{n:0,maxParticles:0,maxLayers:0,maxVoices:0,maxShakeMs:0,maxElapsedMs:0};
   const s=avSummary[k];s.n++;
   s.maxParticles=Math.max(s.maxParticles,r.particles||0);
   s.maxLayers=Math.max(s.maxLayers,r.layers||0);
   s.maxVoices=Math.max(s.maxVoices,r.maxVoices||0);
   s.maxShakeMs=Math.max(s.maxShakeMs,r.shakeMs||0);
   s.maxElapsedMs=Math.max(s.maxElapsedMs,r.elapsedMs||0);}
 console.log('AV48',JSON.stringify(avSummary));
 fs.writeFileSync('/home/hatch/workspace/ds-game-round/round7/av48-chief.json',JSON.stringify({summary:avSummary,rows:avRows},null,1));
 // 4) 手机视口截图:主城/副本四档/图纸/改造/套装对比/深渊Boss
 await page.goto(FILE+'?scene=hub&cls=axe&gear=high',{waitUntil:'load',timeout:120000});await sleep(1500);
 await page.screenshot({path:OUT+'01-主城.png'});
 await page.evaluate(()=>{S.lv=42;S.clearedDiff={5:3};openDungeons();});
 await sleep(600);await page.screenshot({path:OUT+'02-副本四档难度.png'});
 await page.evaluate(()=>{chiefState().tokens=86;chiefState().legendPity=64;chiefState().targetSlot='weapon';openChiefBlueprint();});
 await sleep(600);await page.screenshot({path:OUT+'03-传说图纸.png'});
 await page.evaluate(()=>{S.mats['精致之魂']=9;S.mats['无瑕之魄']=4;chiefState().spiritShards=6;
   chiefState().reformSlots.weapon={level:4,fails:2};openReform();});
 await sleep(600);await page.screenshot({path:OUT+'04-槽位改造.png'});
 await page.evaluate(()=>{SLOTS.slice(0,4).forEach(sl=>S.equip[sl[0]]=makeEquip(sl[0],2,S.cls,{setId:'doom'}));
   S.equip.armor=makeEquip('armor',2,S.cls,{setId:'stone'});
   const cand=makeEquip('weapon',4,S.cls,{setId:'stone'});S.bag=[cand];
   openModal('<h2>传说装备·套装整套对比</h2>'+eqHtml(cand,S.equip.weapon));});
 await sleep(600);await page.screenshot({path:OUT+'05-套装整套对比.png'});
 await page.goto(FILE+'?scene=battle&cls=sword&gear=high&dungeon=5&wave=2',{waitUntil:'load',timeout:120000});
 await sleep(1500);
 await page.evaluate(()=>{B.diff=3;spawnWave();buildStage();renderBattle();
   blog('深渊难度首领战（血1.65/伤1.25，蓄力打断+护盾+双阶段）','sysLog');});
 await sleep(600);await page.screenshot({path:OUT+'06-深渊Boss.png'});
 const broken=await page.evaluate(()=>[...document.images].filter(im=>im.complete&&im.naturalWidth===0).length);
 console.log('BROKEN_IMGS',broken);
 console.log('ERRORS',errors.length?[...new Set(errors)].join('|'):'none');
 await browser.close();
})().catch(e=>{console.error(e);process.exit(1);});
