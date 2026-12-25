 /* ===== 首席裁决第七轮断言 ===== */
 try{
  assert('chief diffs 4',DIFFS.length===4&&DIFFS[3].name==='深渊');
  assert('chief diff hp/atk',DIFFS[0].hpM===1&&DIFFS[0].atkM===1&&DIFFS[1].hpM===1.25&&DIFFS[1].atkM===1.10&&
    DIFFS[2].hpM===1.50&&DIFFS[2].atkM===1.20&&DIFFS[3].hpM===1.65&&DIFFS[3].atkM===1.25);
  assert('chief no 1.80/1.33',DIFFS[3].hpM<1.80&&DIFFS[3].atkM<1.33);
  B={diff:0,affix:{}};const _h0=enemyStats(42,true,false);
  B={diff:3,affix:{}};const _h3=enemyStats(42,true,false);
  assert('chief abyss hp ratio',Math.abs(_h3.hp/_h0.hp-1.65)<0.02);
  assert('chief abyss atk ratio',Math.abs(_h3.atk/_h0.atk-1.25)<0.02);
  assert('chief legend rates',r7LegendChance(0,42,true)===0.010&&r7LegendChance(1,42,true)===0.016&&
    r7LegendChance(2,42,true)===0.024&&r7LegendChance(3,42,true)===0.032&&r7LegendChance(3,42,false)===0);
  const CORE=window.CHIEF_R7.core;
  assert('chief core exists',!!CORE&&typeof CORE.settleBossWin==='function');
  /* 保底:60点x4,达100必出,仅出传说清零,切难度保留,重复结算不重发 */
  let _cs=CORE.defaultState();_cs.legendPity=98;
  let _r=CORE.settleBossWin(_cs,0,()=>0.99,{settleId:'t1',blueprintTarget:null});
  assert('chief pity guaranteed 100',_r.legend===true&&_cs.legendPity===0);
  _cs=CORE.defaultState();_cs.legendPity=60;
  _r=CORE.settleBossWin(_cs,0,()=>0.99,{settleId:'t2',blueprintTarget:null});
  assert('chief pity 60 rate x4',Math.abs((_r.rateUsed||0)-0.04)<1e-9&&_cs.legendPity===62);
  const _dup=CORE.settleBossWin(_cs,0,()=>0,{settleId:'t2',blueprintTarget:null});
  assert('chief duplicate settle blocked',_dup.duplicate===true&&_cs.legendPity===62);
  _r=CORE.settleBossWin(_cs,3,()=>0.99,{settleId:'t3',blueprintTarget:null});
  assert('chief pity kept across diff',_cs.legendPity===67);
  assert('chief tokens/souls S',_r.tokens===5&&_r.souls===5&&_r.spiritShards===5);
  /* 图纸:兑换120+24G赠首件,定向30+8G,已学移出池 */
  _cs=CORE.defaultState();_cs.tokens=200;
  let _bx=CORE.blueprintExchange(_cs,'weapon',100000,1000);
  assert('chief bp exchange',_bx.ok&&_cs.tokens===80&&(_bx.gold===76000||_bx.newGold===76000||_bx.costGold===24000));
  let _bc=CORE.blueprintCraft(_cs,'weapon',76000,1000);
  assert('chief bp craft',_bc.ok&&_cs.tokens===50&&(_bc.gold===68000||_bc.newGold===68000||_bc.costGold===8000));
  /* 改造:成功率/消耗/最迟必成/失败保级/槽位保留 */
  assert('chief reform rates',JSON.stringify(R7_REFORM_RATE)==='[0,1,0.85,0.7,0.55,0.4,0.25]');
  let _slot={level:5,fails:5};let _mats={'精致之魂':10,'无瑕之魄':10,soul:10,spirit:10};
  let _rf=CORE.reformAttempt(_slot,_mats,()=>0.99);
  assert('chief reform guaranteed 6th',_rf.success===true&&_slot.level===6);
  _slot={level:3,fails:0};_mats={'精致之魂':10,'无瑕之魄':10,soul:10,spirit:10};
  _rf=CORE.reformAttempt(_slot,_mats,()=>0.99);
  assert('chief reform fail keeps level',_rf.success===false&&_slot.level===3&&_slot.fails===1);
  S=newState('sword');S=normalize(S);
  S.equip.weapon=makeEquip('weapon',3,'sword');
  chiefState().reformSlots.weapon={level:6,fails:0};
  const _atkFull=stats().atk;
  S.equip.weapon=makeEquip('weapon',4,'sword');
  assert('chief reform slot kept on swap',chiefState().reformSlots.weapon.level===6&&stats().atk>0);
  assert('chief legend 112',(()=>{const a=makeEquip('weapon',3,'sword'),b=makeEquip('weapon',4,'sword');
    return Math.abs(b.atk/a.atk-1.12)<0.08;})());
  /* 套装整套对比 */
  S=newState('sword');S=normalize(S);
  SLOTS.slice(0,4).forEach(sl=>S.equip[sl[0]]=makeEquip(sl[0],2,'sword',{setId:'doom'}));
  S.equip.armor=makeEquip('armor',2,'sword',{setId:'stone'});
  const _cand2=makeEquip('weapon',3,'sword',{setId:'stone'});
  const _cmp2=r7SetCompareHtml(_cand2,S.equip.weapon);
  assert('chief set compare net',_cmp2.includes('整套计算')&&_cmp2.includes('最终面板净增减'));
  /* 视听预算 */
  assert('chief av budget',CHIEF_AV_BUDGET.basic.particles===24&&CHIEF_AV_BUDGET.active.particles===80&&
    CHIEF_AV_BUDGET.ult.particles===160&&CHIEF_AV_BUDGET.ult.shakeMs===100);
  /* 旧存档兼容:深渊通关/传说图纸/槽位改造 */
  const _oldChief=normalize({cls:'sword',lv:42,gold:5000,clearedDiff:{5:4},
    blueprints:{weapon:4},equip:{weapon:Object.assign(makeEquip('weapon',4,'sword'),{reform:3})},bag:[]});
  assert('chief old save abyss+bp',_oldChief.clearedDiff[5]===4&&_oldChief.blueprints.weapon===4);
  assert('chief old save reform migrate',_oldChief.chief7&&_oldChief.chief7.reformSlots.weapon.level>=3);
 }catch(eChief){out.push('FAIL chief exception: '+(eChief&&eChief.stack||eChief))}
