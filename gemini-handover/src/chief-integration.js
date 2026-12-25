/* ===== 第七轮首席裁决集成层（呆嚼布集成；核心逻辑见 CHIEF_R7 首席亲写模块） =====
   覆盖暂存版冲突数值：难度四档/传说保底/永久图纸/槽位改造/套装整套对比/视听预算。
   与 DeepSeek 建议冲突处以首席为准（深渊1.65/1.25，不上1.80/1.33）。 */
(function(){
'use strict';
const CORE=window.CHIEF_R7&&window.CHIEF_R7.core;
const BOSS=window.CHIEF_R7&&window.CHIEF_R7.boss;
if(!CORE){console.warn('[chief7] CHIEF_R7.core missing');return;}
/* --- 1 难度四档：倍率相对同级普通，速度/控制时长不翻倍 --- */
const CHIEF_DIFFS=[
 {name:'普通',hpM:1.00,atkM:1.00,defM:1.00,reward:1.0,mult:1.00},
 {name:'困难',hpM:1.25,atkM:1.10,defM:1.05,reward:1.8,mult:1.25},
 {name:'噩梦',hpM:1.50,atkM:1.20,defM:1.10,reward:2.8,mult:1.50},
 {name:'深渊',hpM:1.65,atkM:1.25,defM:1.15,reward:3.8,mult:1.65}];
CHIEF_DIFFS.forEach((d,i)=>{if(!DIFFS[i])DIFFS[i]={};Object.assign(DIFFS[i],d);});
DIFFS.length=4;
/* Boss血/攻难度爬坡改为与难度无关的等级爬坡，相对倍率只由DIFFS决定 */
bossHpRamp=function(lv,diff){
  if(lv>=21)return 2.4;
  const x=Math.max(0,(lv-1)/20);
  return 1.10+(2.4-1.10)*Math.pow(x,2.2);
};
bossAtkRamp=function(lv,diff){return DIFFS[Math.max(0,Math.min(3,diff|0))].atkM;};
/* 首席数值覆盖暂存版:传说率/改造率与倍率/传说112口径 */
window.r7LegendChance=function(diff,lv,isBoss){
  if(!isBoss||lv<26)return 0;
  return [0.010,0.016,0.024,0.032][Math.max(0,Math.min(3,diff|0))];
};
window.R7_REFORM_RATE=[0,1,0.85,0.70,0.55,0.40,0.25];
if(window.R7_REFORM)window.R7_REFORM.forEach((r,i)=>{r.mul=+(1+0.02*i).toFixed(2);});
const _chiefMake=makeEquip;
makeEquip=function(slot,tier,cls,opts){
  tier=tier|0;
  if(tier<4)return _chiefMake(slot,tier,cls,opts);
  const e=_chiefMake(slot,3,cls,opts);if(!e)return e;
  e.tier=4;e.set=4;e.q='传说';e.lvReq=40;
  e.name=slot==='weapon'?(WPN_NAME[e.cls][4]||e.name):(SLOT_NAME[slot][4]||e.name);
  e.atk=Math.round(e.atk*1.12);e.def=Math.round(e.def*1.12);e.hp=Math.round(e.hp*1.12);
  e.price=Math.round((e.price||1000)*2.4);
  e.legendFx=true;e.legendTrait='守势反击';
  if(typeof equipScore==='function')e.score=equipScore(e)+160;
  return e;
};
/* --- 存档状态：S.chief7，旧档迁移（改造进度绑装备->绑槽位） --- */
function chiefState(){
  if(!S.chief7||typeof S.chief7!=='object')S.chief7=CORE.defaultState?CORE.defaultState():{};
  const c=S.chief7;
  if(c.legendPity==null)c.legendPity=0;
  if(c.tokens==null)c.tokens=0;
  if(c.spiritShards==null)c.spiritShards=0;
  if(!c.learned||typeof c.learned!=='object')c.learned={};
  if(!c.reformSlots||typeof c.reformSlots!=='object')c.reformSlots={};
  SLOTS.forEach(([slot])=>{
    if(!c.reformSlots[slot])c.reformSlots[slot]={level:0,fails:0};
    const rs=c.reformSlots[slot];
    rs.level=Math.max(0,Math.min(6,rs.level|0));rs.fails=Math.max(0,rs.fails|0);
    if((S.blueprints&&S.blueprints[slot]>=4))c.learned[slot]=true;
    if(c.learned[slot]){S.blueprints=S.blueprints||{};S.blueprints[slot]=4;}
  });
  if(c.targetSlot&&c.learned[c.targetSlot])c.targetSlot=null;
  S.mats=S.mats||{};
  if(S.mats['精致之魂']==null)S.mats['精致之魂']=0;
  if(S.mats['无瑕之魄']==null)S.mats['无瑕之魄']=0;
  S.mats['图印']=c.tokens;S.mats['魄碎片']=c.spiritShards;
  return c;
}
window.chiefState=chiefState;
const _chiefNorm=normalize;
normalize=function(s){
  const keepDiff=(s&&s.clearedDiff)?Object.assign({},s.clearedDiff):null;
  const keepBp=(s&&s.blueprints)?Object.assign({},s.blueprints):null;
  const out=_chiefNorm(s);
  if(out&&keepDiff){out.clearedDiff=out.clearedDiff||{};
    Object.keys(keepDiff).forEach(k=>{
      out.clearedDiff[k]=Math.max(out.clearedDiff[k]||0,Math.min(4,keepDiff[k]|0));});}
  if(out&&keepBp){out.blueprints=out.blueprints||{};
    Object.keys(keepBp).forEach(k=>{
      out.blueprints[k]=Math.max(out.blueprints[k]||0,Math.min(4,keepBp[k]|0));});}
  if(out){
    const keep=S;S=out;
    try{
      const c=chiefState();
      /* 旧档：已穿戴装备上的 reform 迁移为槽位进度（取较高者，不丢） */
      Object.entries(out.equip||{}).forEach(([slot,e])=>{
        if(e&&e.reform&&c.reformSlots[slot])
          c.reformSlots[slot].level=Math.max(c.reformSlots[slot].level,Math.min(6,e.reform|0));
      });
      out.clearedDiff=out.clearedDiff||{};
      Object.keys(out.clearedDiff).forEach(k=>{
        out.clearedDiff[k]=Math.max(0,Math.min(4,out.clearedDiff[k]|0));});
    }catch(e){console.warn('[chief7] normalize',e);}
    S=keep;
  }
  return out;
};
/* --- 4 改造：进度随槽位，每阶+史诗基准2%，传说满改124 --- */
const TIER_MUL=[1,1.4,1.85,2.45,2.45*1.12];
function epicBase(e,field){
  const t=Math.max(0,Math.min(4,e.tier|0));
  return (e[field]||0)*(2.45/TIER_MUL[t]);
}
const _chiefStats=stats;
stats=function(){
  const st=_chiefStats();
  if(!S||!S.equip)return st;
  /* 扣除暂存版按装备 reform 的旧加成，改按槽位进度计（不乘套装/强化） */
  let atk=0,def=0,hp=0;
  const c=S.chief7;
  Object.entries(S.equip).forEach(([slot,e])=>{
    if(!e)return;
    if(e.reform){const k=(window.R7_REFORM[Math.min(6,e.reform)].mul-1),en=1+(e.enh||0)*0.06;
      atk-=(e.atk||0)*en*k;def-=(e.def||0)*en*k;hp-=(e.hp||0)*en*k;}
    const lv=c&&c.reformSlots&&c.reformSlots[slot]?c.reformSlots[slot].level:0;
    if(lv>0){const k=0.02*lv;
      atk+=epicBase(e,'atk')*k;def+=epicBase(e,'def')*k;hp+=epicBase(e,'hp')*k;}
  });
  st.atk+=Math.round(atk);st.def+=Math.round(def);st.maxHp+=Math.round(hp);
  st.power=_calcPower(st);
  return st;
};
const REFORM_NAMES=['未改造','略微改造','精致改造','优良改造','卓越改造','完美改造','鬼神改造'];
window.chiefReformInfo=function(slot){
  const c=chiefState(),rs=c.reformSlots[slot];
  const lv=rs.level;
  if(lv>=6)return{level:6,name:REFORM_NAMES[6],max:true};
  const rate=[1,0.85,0.70,0.55,0.40,0.25][lv];
  return{level:lv,name:REFORM_NAMES[lv],next:REFORM_NAMES[lv+1],rate,
    soul:lv+1,spirit:[0,0,0,1,2,3][lv],fails:rs.fails,
    remainingMax:(lv+1)-rs.fails,guaranteedNext:rs.fails+1>=lv+1};
};
window.r7DoReform=function(slot){
  const e=S.equip[slot];if(!e)return toast('该部位未装备');
  const c=chiefState(),rs=c.reformSlots[slot];
  if(rs.level>=6)return toast('已达鬼神改造上限');
  const mats={'精致之魂':S.mats['精致之魂']||0,'无瑕之魄':S.mats['无瑕之魄']||0,
    soul:S.mats['精致之魂']||0,spirit:S.mats['无瑕之魄']||0};
  const r=CORE.reformAttempt(rs,mats,Math.random);
  if(!r||r.ok===false)return toast((r&&r.reason)||'材料不足（首领胜利每胜得魂与魄碎片，4碎片合1魄）');
  S.mats['精致之魂']=mats['精致之魂']!=null?mats['精致之魂']:mats.soul;
  S.mats['无瑕之魄']=mats['无瑕之魄']!=null?mats['无瑕之魄']:mats.spirit;
  if(r.success){sfx('level');burst(innerWidth/2,innerHeight*0.42,'holy',40,8);
    toast('改造成功！'+slotNameOf(slot)+'槽 · '+REFORM_NAMES[rs.level]+'（每阶+史诗基准2%，换装保留）');}
  else{sfx('hit');
    toast('改造失败，材料已消耗，保级不碎装。当阶已失败'+rs.fails+'次，至多再'+Math.max(0,(rs.level+1)-rs.fails)+'次必成');}
  saveSilent();openReform();renderHub();
};
function slotNameOf(slot){const f=SLOTS.find(s=>s[0]===slot);return f?f[1]:slot;}
window.openReform=function(){
  const c=chiefState();
  const rows=SLOTS.map(([slot,label])=>{
    const e=S.equip[slot],info=chiefReformInfo(slot);
    return '<div class="item'+(e?' rar'+e.tier:' locked')+'"><h4>'+label+'槽 · '+info.name+'</h4>'+
    '<div class="small">'+(e?e.name:'未装备（进度仍保留）')+' · 改造加成 +'+(info.level*2)+'%史诗基准'+
    (info.max?' · 已满阶（传说主属性124口径）':
      ' → '+info.next+' · 成功率 '+Math.round(info.rate*100)+'% · 耗 精致之魂×'+info.soul+
      (info.spirit?' + 无瑕之魄×'+info.spirit:'')+
      ' · 当阶失败'+info.fails+'次 · 至多再'+info.remainingMax+'次必成'+
      (info.guaranteedNext?' · <b class="gold">本次必成</b>':'')+
      ' · 失败耗材保级不碎')+'</div>'+
    (!info.max&&e?'<button onclick="r7DoReform(\''+slot+'\')">改造'+label+'槽</button>':'')+'</div>';
  }).join('');
  openModal('<h2>装备改造（槽位进度）</h2><div class="small">精致之魂 '+(S.mats['精致之魂']||0)+
   ' · 无瑕之魄 '+(S.mats['无瑕之魄']||0)+' · 魄碎片 '+c.spiritShards+'（4合1）'+
   '<br>改造进度随角色槽位保留，换装不丢（含当阶失败次数）；每阶+同级史诗基准2%，传说112满改124，不乘套装。每胜首领得S魂+S魄碎片（S随难度2/3/4/5）。</div>'+
   '<div class="grid">'+rows+'</div><button onclick="openChiefBlueprint()">传说图纸</button> '+
   '<button onclick="openSmith()">返回铁匠铺</button>');
};
/* --- 3 永久图纸：选定配方/图印兑换/定向打造 --- */
function goldBase(){return manualReward(Math.max(1,S.lv),0).gold;}
window.chiefGoldBase=goldBase;
window.chiefSelectTarget=function(slot){
  const c=chiefState();
  if(c.learned[slot])return toast('该传说配方已解锁，已移出掉落池');
  c.targetSlot=slot;saveSilent();openChiefBlueprint();
  toast('已选定传说配方：'+slotNameOf(slot)+'（首领胜利独立抽指定图纸）');
};
function grantLegend(slot,lines,tag){
  const e=makeEquip(slot,4,S.cls);
  if(bagPush(e)){const t=(tag||'★★★ 传说装备')+'【'+e.name+'】';
    if(lines)lines.push(t);return e;}
  if(lines)lines.push('背包已满，传说装备未拾取');return null;
}
window.chiefExchangeBlueprint=function(slot){
  const c=chiefState(),G=goldBase();
  const r=CORE.blueprintExchange(c,slot,S.gold,G);
  if(!r||!r.ok)return toast((r&&r.reason)||'图印或金币不足');
  S.gold=(r.gold!=null?r.gold:(r.newGold!=null?r.newGold:S.gold-(r.costGold||24*G)));
  c.learned[slot]=true;S.blueprints[slot]=4;
  if(c.targetSlot===slot)c.targetSlot=null;
  const lines=[];grantLegend(slot,lines,'★ 图纸解锁赠首件');
  S.mats['图印']=c.tokens;
  saveSilent();sfx('level');openChiefBlueprint();renderHub();
  toast('永久解锁传说·'+slotNameOf(slot)+'图纸'+(lines.length?'，'+lines[0]:''));
};
window.chiefCraftLegend=function(slot){
  const c=chiefState(),G=goldBase();
  const r=CORE.blueprintCraft(c,slot,S.gold,G);
  if(!r||!r.ok)return toast((r&&r.reason)||'图印或金币不足');
  S.gold=(r.gold!=null?r.gold:(r.newGold!=null?r.newGold:S.gold-(r.costGold||8*G)));
  const lines=[];grantLegend(slot,lines,'★ 定向打造传说');
  S.mats['图印']=c.tokens;
  saveSilent();sfx('coin');openChiefBlueprint();renderHub();
  toast(lines[0]||'定向打造完成（不再抽品质）');
};
window.openChiefBlueprint=function(){
  const c=chiefState(),G=goldBase();
  const rows=SLOTS.map(([slot,label])=>{
    const learned=!!c.learned[slot],target=c.targetSlot===slot;
    return '<div class="item'+(learned?' rar4':'')+'"><h4>'+label+' · 传说配方'+
      (learned?' <span class="gold">已永久解锁</span>':target?' <span class="gold">已选定</span>':'')+'</h4>'+
      '<div class="small">'+(learned?'定向打造 30图印 + '+(8*G)+'金（8G），不再抽品质':
        '指定图纸率 普通0.6%/困难1.0%/噩梦1.5%/深渊2.0%（最终首领胜利独立抽）· 兑换 120图印 + '+(24*G)+'金（24G），解锁赠首件')+'</div>'+
      (learned?'<button onclick="chiefCraftLegend(\''+slot+'\')">定向打造</button>'
        :'<button onclick="chiefSelectTarget(\''+slot+'\')">'+(target?'已选定':'选定配方')+'</button> '+
         '<button onclick="chiefExchangeBlueprint(\''+slot+'\')">120图印兑换</button>')+
      '</div>';
  }).join('');
  openModal('<h2>传说图纸（永久）</h2><div class="small">图印 '+c.tokens+
   ' · 金币 '+S.gold+' · G（同级普通首领净金币基准）='+G+
   ' · 传说保底点 '+c.legendPity+'/100（≥60点基础率×4，达100必出，仅出传说清零，切难度保留）'+
   '<br>开打前选定一张未解锁配方；每胜另得S图印（S=2/3/4/5随难度），与保底互不扣减。已学配方移出掉落池。</div>'+
   '<div class="grid">'+rows+'</div><button onclick="openReform()">装备改造</button> '+
   '<button onclick="openSmith()">返回铁匠铺</button>');
};
/* 铁匠铺/副本页入口 */
const _chiefSmith=openSmith;
openSmith=function(){
  _chiefSmith();
  try{const body=document.getElementById('sheetBody');
    if(body&&!document.getElementById('chiefBpBtn')){
      const d=document.createElement('div');
      d.innerHTML='<button id="chiefBpBtn" class="primary" style="margin:10px 6px 10px 0" onclick="openChiefBlueprint()">传说图纸 · 图印兑换/定向打造</button>';
      body.insertBefore(d,body.firstChild);
    }}catch(e){}
};
const _chiefDungeons=openDungeons;
openDungeons=function(filter){
  _chiefDungeons(filter);
  try{const body=document.getElementById('sheetBody');
    if(body&&!document.getElementById('chiefBpBtn2')){
      const c=chiefState();
      const d=document.createElement('div');
      d.innerHTML='<button id="chiefBpBtn2" class="primary" style="margin:8px 0" onclick="openChiefBlueprint()">'+
        '传说配方：'+(c.targetSlot?slotNameOf(c.targetSlot)+'（已选定）':'未选定，点此选定')+
        ' · 保底点'+c.legendPity+'/100 · 图印'+c.tokens+'</button>';
      body.insertBefore(d,body.firstChild);
    }}catch(e){}
};
/* --- 2 传说保底结算：仅同级副本最终首领手动胜利，每次独立抽，防重复结算 --- */
let settleSeq=0;
const _chiefGrant=grantRaidLoot;
grantRaidLoot=function(i,diff,times,swept,lines){
  const _keepChance=window.r7LegendChance;
  window.r7LegendChance=function(){return 0;}; /* 旧传说直掉关闭,统一走首席保底结算防双抽 */
  try{_chiefGrant(i,diff,times,swept,lines);}finally{window.r7LegendChance=_keepChance;}
  if(swept||times!==1)return; /* 扫荡不打最终首领，不抽传说/图纸/材料 */
  const d=DUNGEONS[i];if(!d)return;
  if(d.lv<26||d.lv<S.lv-8)return; /* 同级门槛：低等级副本不产传说线奖励 */
  const c=chiefState();
  const settleId='boss-'+i+'-'+diff+'-'+Date.now()+'-'+(++settleSeq);
  const r=CORE.settleBossWin(c,diff,Math.random,{
    settleId,blueprintTarget:(c.targetSlot&&!c.learned[c.targetSlot])?c.targetSlot:null,
    goldBase:manualReward(d.lv,0).gold});
  if(!r||r.duplicate)return;
  const Spts=r.tokens!=null?r.tokens:[2,3,4,5][diff];
  S.mats['精致之魂']=(S.mats['精致之魂']||0)+(r.souls!=null?r.souls:Spts);
  c.spiritShards=(c.spiritShards||0)+(r.spiritShards!=null?r.spiritShards:Spts);
  if(CORE.convertShards){const cv=CORE.convertShards(c);
    const got=typeof cv==='number'?cv:(cv&&cv.spirit)||0;
    if(got)S.mats['无瑕之魄']=(S.mats['无瑕之魄']||0)+got;}
  else{const got=Math.floor(c.spiritShards/4);c.spiritShards%=4;
    if(got)S.mats['无瑕之魄']=(S.mats['无瑕之魄']||0)+got;}
  S.mats['图印']=c.tokens;S.mats['魄碎片']=c.spiritShards;
  lines.push('图印 +'+Spts+'（共'+c.tokens+'）· 精致之魂 +'+(r.souls!=null?r.souls:Spts)+
    ' · 魄碎片 +'+(r.spiritShards!=null?r.spiritShards:Spts)+'（4合1无瑕之魄）');
  if(r.blueprintDrop&&c.targetSlot&&!c.learned[c.targetSlot]){
    const slot=c.targetSlot;c.learned[slot]=true;S.blueprints[slot]=4;c.targetSlot=null;
    lines.push('★★ 指定图纸掉落：永久解锁传说·'+slotNameOf(slot)+'配方');
    grantLegend(slot,lines,'★ 图纸解锁赠首件');
  }
  if(r.legend){
    grantLegend(pickDropSlot(),lines,'★★★ 传说装备降临');
    lines.push('传说保底点清零'+(r.guaranteed?'（达100点必出）':''));
  }else{
    lines.push('传说保底点 '+c.legendPity+'/100'+(c.legendPity>=60?'（已达60，基础率×4）':''));
  }
  c.winsByDiff=c.winsByDiff||[0,0,0,0];c.winsByDiff[diff]=(c.winsByDiff[diff]||0)+1;
};
/* --- 5 套装对比：整套计算，同屏保留效果+最终属性净增减 --- */
window.r7SetCompareHtml=function(e,cur){
  if(!e||!cur||e===cur)return '';
  const before=_getSetCounts();
  const after={...before};
  if(cur.setId)after[cur.setId]=Math.max(0,(after[cur.setId]||0)-1);
  if(e.setId)after[e.setId]=(after[e.setId]||0)+1;
  const cmp=CORE.setCompare?CORE.setCompare(before,after,SETS):null;
  const names={atk:'攻击',def:'防御',hp:'生命',crit:'暴击%',critDmg:'暴伤%',skillDmg:'技能伤%',
    lifesteal:'吸血%',dodge:'闪避%',resist:'抵抗%',pierce:'破防%',cdr:'凝神%',mp:'灵力',spd:'速度'};
  let lines='',netHtml='',retainedHtml='';
  if(cmp){
    lines=(cmp.lines||[]).map(l=>{
      const set=SETS.find(s=>s.id===l.setId);
      const tag=l.gainedTier?' <span class="green">▲激活'+l.gainedTier+'件</span>':
        l.lostTier?' <span class="red">▼失去'+l.lostTier+'件</span>':'';
      return '<div class="cmpLine"><span style="color:'+(set?set.color:'#fff')+'">'+(l.name||l.setId)+
        '</span><span>'+l.before+'件 → '+l.after+'件'+tag+'</span></div>';
    }).join('');
    const net=cmp.net||{};
    const diffs=Object.keys(net).filter(k=>net[k]).map(k=>
      '<span class="'+(net[k]>0?'green':'red')+'">'+(names[k]||k)+' '+(net[k]>0?'+':'')+net[k]+'</span>');
    netHtml=diffs.length?'<div class="small">套装属性净增减：'+diffs.join(' · ')+'</div>':
      '<div class="small">套装属性净增减：无（档位变化见上）</div>';
    if(cmp.retained&&cmp.retained.length)
      retainedHtml='<div class="small">保留效果：'+cmp.retained.join('；')+'</div>';
  }
  /* 最终面板净增减：临时换装用同一 stats() 计算（预览=实穿=战斗） */
  let finalHtml='';
  try{
    const slot=e.slot,old=S.equip[slot];
    const stB=stats();
    S.equip[slot]=e;const stA=stats();S.equip[slot]=old;
    const rows=[['攻击','atk'],['防御','def'],['生命','maxHp'],['暴击%','crit'],['战力','power']]
      .map(([label,k])=>{const d=Math.round((stA[k]||0)-(stB[k]||0));
        return '<span class="'+(d>0?'green':d<0?'red':'')+'">'+label+' '+(d>0?'+':'')+d+'</span>';});
    finalHtml='<div class="small">最终面板净增减（整套计算）：'+rows.join(' · ')+'</div>';
  }catch(err){}
  if(!lines&&!netHtml)lines='<div class="small">换上后套装件数不变</div>';
  return '<div class="eqCompare"><div class="secTitle">套装对比（整套计算）</div>'+
    lines+retainedHtml+netHtml+finalHtml+'</div>';
};
/* 传说特性显示（同名不叠加） */
const _chiefEqHtml=eqHtml;
eqHtml=function(e,cur){
  let html=_chiefEqHtml(e,cur);
  if(e&&e.tier>=4)html+='<div class="eqCompare"><div class="secTitle">传说特性</div>'+
    '<div class="small">【守势反击】防御回合受击后，下一次技能伤害+25%（同名特性不叠加）· 主属性为同级史诗112口径</div></div>';
  return html;
};
/* --- 1 首领机制接线：蓄力打断窗口/护盾破除/双阶段 --- */
const _chiefSpawn=spawnWave;
spawnWave=function(){
  _chiefSpawn();
  if(B&&B.type==='dungeon'&&B.wave===2&&BOSS&&BOSS.createBossMech){
    try{B.chiefMech=BOSS.createBossMech(B.diff);}catch(e){}
    const boss=B.enemies.find(x=>x.boss);
    if(boss&&B.diff>=1)blog('【首领机制】'+DIFFS[B.diff].name+'：蓄力技有打断窗口'+
      (B.diff>=2?'，阶段护盾须限回合打碎':'')+(B.diff>=3?'，50%血进入二阶段变招':'')+'。','sysLog');
  }
};
const _chiefApplyBoss=applyBossActionDamage;
applyBossActionDamage=function(e,amount){
  if(e&&e.boss&&B&&B._legendGuard&&B._chiefSkillKind&&B._chiefSkillKind!=='basic'){
    amount=Math.round(amount*1.25);B._legendGuard=false;
    blog('【守势反击】传说特性触发，本次技能伤害+25%（同名不叠加）','critLog');
  }
  const eff=_chiefApplyBoss(e,amount);
  if(e&&e.boss&&B&&B.chiefMech&&BOSS&&BOSS.onPlayerHit){
    try{
      const r=BOSS.onPlayerHit(B.chiefMech,{dmg:eff,crit:!!B._chiefCrit,
        skillKind:B._chiefSkillKind||'active',isAoe:!!B._chiefAoe,
        bossHp:e.hp,bossMaxHp:e.maxHp,shield:e.shield||0,charging:!!e.charging});
      if(r&&r.interrupted&&e.charging){
        e.charging=false;e.answer='';e.reply='';e.st.stun=1;
        if(typeof clearMonsterWarn==='function')clearMonsterWarn();
        banner('★ 打断蓄力 ★',null,8);
        blog('【打断】蓄力技被打断，'+e.name+'失衡一回合！','critLog');
      }
      if(r&&r.shieldBroken)blog('【破盾】阶段护盾已被打碎！','critLog');
      if(r&&r.phase2&&!e._chiefPhase2){
        e._chiefPhase2=true;e._double=true;
        banner('★ '+e.name+' · 二阶段变招 ★',null,9);
        blog('【二阶段】'+e.name+'姿态与攻击方式改变，连击与招式组合变化！','critLog');
      }
    }catch(err){}
  }
  return eff;
};
const _chiefPlayerAttack=playerAttack;
playerAttack=async function(ti,sk){
  if(B){B._chiefSkillKind=sk<0?'basic':sk>=11?'ult':'active';
    const m=sk>=0?skillMeta(S.cls,sk):null;B._chiefAoe=!!(m&&m.type==='aoe');}
  avBeginCast(B?B._chiefSkillKind:'active');
  try{await _chiefPlayerAttack(ti,sk);}finally{avEndCast();}
};
const _chiefCastSelf=castSelf;
castSelf=async function(i,cost){
  if(B)B._chiefSkillKind=i>=11?'ult':'active';
  avBeginCast(B?B._chiefSkillKind:'active');
  try{await _chiefCastSelf(i,cost);}finally{avEndCast();}
};
const _chiefEnemyTurn=enemyTurn;
window.__chiefOrig={playerAttack:_chiefPlayerAttack,castSelf:_chiefCastSelf,enemyTurn:_chiefEnemyTurn};
enemyTurn=async function(){
  if(B&&B.chiefMech&&BOSS){
    try{
      const boss=B.enemies.find(x=>x.boss&&x.hp>0);
      if(BOSS.onTurnStart)BOSS.onTurnStart(B.chiefMech,boss);
      if(BOSS.onBossAct){
        const act=BOSS.onBossAct(B.chiefMech);
        if(act&&boss){
          if(act.type==='shield'&&B.diff>=2&&!(boss.shield>0)){
            boss.shield=Math.round(boss.maxHp*0.10);
            blog('【护盾】'+boss.name+'展开阶段护盾（10%生命），限回合内打碎，否则回血强化！','critLog');
          }
          if(act.type==='phase2'&&!boss._chiefPhase2){
            boss._chiefPhase2=true;boss._double=true;
            banner('★ '+boss.name+' · 二阶段变招 ★',null,9);
          }
          if(act.telegraph)blog('⚠ '+act.telegraph,'critLog');
        }
      }
      /* 护盾超时惩罚由状态机事件驱动 */
      const st=B.chiefMech;
      if(st&&st.shieldExpired&&boss){
        st.shieldExpired=false;boss.shield=0;
        const heal=Math.round(boss.maxHp*0.05);
        boss.hp=Math.min(boss.maxHp,boss.hp+heal);boss.atk=Math.round(boss.atk*1.08);
        blog('【护盾未破】'+boss.name+'恢复'+heal+'生命且攻击+8%！','critLog');
      }
    }catch(e){}
  }
  await _chiefEnemyTurn();
};
/* 传说特性：防御受击后下一次技能+25%（同名不叠加） */
const _chiefDefend=cmdDefend;
cmdDefend=async function(){
  await _chiefDefend();
  if(B&&Object.values(S.equip||{}).some(e=>e&&e.tier>=4))B._legendGuard=true;
};
/* --- 6 全技能视听预算：写入代码约束并量测 --- */
const AV=CORE.AV_BUDGET||{
  basic:{durMs:450,particles:24,layers:3,sfxVoices:2,shakeMs:0},
  active:{durMs:900,particles:80,layers:5,sfxVoices:3,shakeMs:60},
  ult:{durMs:1600,particles:160,layers:7,sfxVoices:4,shakeMs:100},
  fieldParticles:320,fieldParticlesLow:160,flashAlpha:0.15,flashMs:80,
  shakeAmpRatio:0.005,sfxFieldVoices:16,sfxSameSample:2,sfxMinGapMs:80};
window.CHIEF_AV_BUDGET=AV;
let avCast=null;const avVoices=[];const avSampleAt={};
function avBeginCast(kind){
  avCast={kind:kind||'active',t0:performance.now(),particles:0,layers:0,voices:0,shakeMs:0,maxDurMs:0};
  window.__chiefAvLast=avCast;
}
function avEndCast(){if(avCast)avCast.elapsedMs=Math.round(performance.now()-avCast.t0);avCast=null;}
function avBudget(kind){return AV[kind]||AV.active;}
const _chiefBurst=burst;
burst=function(cx,cy,el,count,power,dark){
  if(avCast&&!dark){
    const b=avBudget(avCast.kind);
    const want=Math.round((count||26)*1.9);
    const room=Math.max(0,b.particles-avCast.particles);
    if(room<=0)return;
    count=Math.max(1,Math.floor(Math.min(want,room)/1.9));
    avCast.particles+=Math.min(want,room);
  }
  return _chiefBurst(cx,cy,el,count,power,dark);
};
const _chiefFxShape=fxShape;
if(window.__chiefOrig)window.__chiefOrig.fxShape=_chiefFxShape;
fxShape=function(kind,opts){
  opts=opts||{};
  if(avCast){
    const b=avBudget(avCast.kind);
    if(avCast.layers>=b.layers&&opts.priority!=='warn')return;
    avCast.layers++;
    if(opts.dur)opts.dur=Math.min(opts.dur,b.durMs);
    avCast.maxDurMs=Math.max(avCast.maxDurMs,opts.dur||0);
  }
  return _chiefFxShape(kind,opts);
};
function avVoice(sample,durSec,delaySec){
  const now=performance.now();
  for(let i=avVoices.length-1;i>=0;i--)if(avVoices[i].end<=now)avVoices.splice(i,1);
  if(avVoices.length>=(AV.sfxFieldVoices||16))return false;
  if(avVoices.filter(v=>v.sample===sample).length>=(AV.sfxSameSample||2))return false;
  if(avSampleAt[sample]&&now-avSampleAt[sample]<(AV.sfxMinGapMs||80))return false;
  if(avCast&&avVoices.filter(v=>v.cast===avCast).length>=avBudget(avCast.kind).sfxVoices)return false;
  avSampleAt[sample]=now;
  avVoices.push({sample,cast:avCast,end:now+((delaySec||0)+(durSec||0.3))*1000});
  if(avCast){avCast.voices++;avCast.maxVoices=Math.max(avCast.maxVoices||0,
    avVoices.filter(v=>v.cast===avCast).length);}
  return true;
}
const _chiefTone=tone;
tone=function(f,dur,type,vol,slideTo,delay){
  if(!avVoice('tone'+Math.round(f),dur,delay))return;
  return _chiefTone(f,dur,type,vol,slideTo,delay);
};
const _chiefNoise=noise;
noise=function(dur,vol,fType,fFrom,fTo,delay){
  if(!avVoice('noise'+(fType||'')+Math.round(fFrom||0),dur,delay))return;
  return _chiefNoise(dur,vol,fType,fFrom,fTo,delay);
};
const _chiefShake=shake;
shake=function(level){
  if(!level||(typeof S!=='undefined'&&S&&S.noShake))return;
  const kind=avCast?avCast.kind:(B&&B._chiefSkillKind)||'active';
  const b=avBudget(kind);
  if(b.shakeMs<=0&&kind==='basic')return;
  const cap=Math.min(innerWidth,innerHeight)*(AV.shakeAmpRatio||0.005);
  const px=Math.min(typeof level==='number'?level:2,Math.max(1,cap));
  if(avCast)avCast.shakeMs=Math.max(avCast.shakeMs,b.shakeMs);
  _chiefShake(px);
  setTimeout(()=>{try{stopShake();}catch(e){}},Math.max(30,b.shakeMs||60));
};
const _chiefFlash=flashScreen;
flashScreen=function(color,alpha){
  return _chiefFlash(color,Math.min(alpha||0.3,AV.flashAlpha||0.15));
};
window.__chiefAvMeasure=function(){return window.__chiefAvLast||null;};
})();
