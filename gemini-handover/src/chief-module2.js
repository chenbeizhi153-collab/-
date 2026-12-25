/* 【首席亲写】CHIEF_R7 v7.1.0 · 2/3 改造、套装、视听与模拟 */
;(function (w) {
  'use strict';
  const R = w.CHIEF_R7 = w.CHIEF_R7 || {};
  const REFORM_TABLE = Object.freeze({
    rates:Object.freeze([1,0.85,0.70,0.55,0.40,0.25]),
    soul:Object.freeze([1,2,3,4,5,6]),
    spirit:Object.freeze([0,0,0,1,2,3]),
    bonusPerLevel:0.02
  });
  const AV_BUDGET = Object.freeze({
    basic:Object.freeze({durMs:450,particles:24,layers:3,sfxVoices:2,shakeMs:0}),
    active:Object.freeze({durMs:900,particles:80,layers:5,sfxVoices:3,shakeMs:60}),
    ult:Object.freeze({durMs:1600,particles:160,layers:7,sfxVoices:4,shakeMs:100}),
    fieldParticles:320,fieldParticlesLow:160,flashAlpha:0.15,flashMs:80,
    shakeAmpRatio:0.005,sfxFieldVoices:16,sfxSameSample:2,sfxMinGapMs:80,hitSyncMs:33
  });
  const nat = n => Number.isSafeInteger(n) && n >= 0;
  const num = n => Number.isFinite(n) ? Math.max(0,n) : 0;
  const int = n => Math.floor(num(n));
  const has = (o,k) => Object.prototype.hasOwnProperty.call(o,k);
  const tier = n => Math.min(6,int(n));
  function reformBonusPct(level) { return tier(level)*2; }
  function legendMainStat(level) { return 112+reformBonusPct(level); }
  function balance(mats,a,b) {
    const x = mats[a] ?? mats[b] ?? 0, y = mats[b] ?? x;
    return nat(x) && nat(y) && x === y ? x : null;
  }
  function reformAttempt(slot,mats,rng = Math.random) {
    const level = slot.level ?? 0, fails = slot.fails ?? 0;
    if (level>=6) return {ok:false,reason:'已满阶'};
    if (!nat(level) || !nat(fails)) return {ok:false,reason:'槽位数据无效'};
    const t = REFORM_TABLE, target = level+1;
    const costSoul = t.soul[level], costSpirit = t.spirit[level], rate
= t.rates[level];
    const a = balance(mats,'精致之魂','soul'), b = balance(mats,'无瑕之魄','spirit');
    if (a===null || b===null) return {ok:false,reason:'材料别名余额不一致'};
    if (a<costSoul || b<costSpirit) return {ok:false,reason:'材料不足'};
    const guaranteed = fails+1 >= target;
    const n = guaranteed ? 0 : rng();
    if (!Number.isFinite(n) || n<0 || n>1) throw new RangeError('rng');
    const success = guaranteed || n<rate;
    mats.soul = mats['精致之魂'] = a-costSoul;
    mats.spirit = mats['无瑕之魄'] = b-costSpirit;
    slot.level = success ? target : level;
    slot.fails = success ? 0 : fails+1;
    return {ok:true,success,level:slot.level,fails:slot.fails,rate,guaranteed,
      costSoul,costSpirit,cost:{soul:costSoul,spirit:costSpirit},
      remainingMax:success ? 0 : target-slot.fails};
  }
  function setCompare(before,after,SETS) {
    const lines = [], retained = [], totals = new Map(), seen = new Set();
    const amount = (obj,id) => obj && has(obj,id) ? int(obj[id]) : 0;
    for (const set of SETS) {
      const id = set.id, name = set.name || String(id);
      if (seen.has(String(id))) continue;
      seen.add(String(id));
      const a = amount(before,id), b = amount(after,id);
      let gainedTier=0, lostTier=0, high=0;
      for (const k of [2,4,6]) {
        if (b>=k) high=k;
        const sign = Number(b>=k)-Number(a>=k);
        if (!sign) continue;
        if (sign>0) gainedTier=k; else lostTier=k;
        for (const [key,v] of Object.entries(set['stats'+k] || {})) {
          if (Number.isFinite(v)) totals.set(key,(totals.get(key)||0)+sign*v);
        }
      }
      if (a!==b)
lines.push({setId:id,name,before:a,after:b,gainedTier,lostTier});
      if (high) retained.push(name+high+'件：'+(set['bonus'+high] ||
set['desc'+high] || '已激活'));
    }
    const net =
Object.fromEntries(Array.from(totals,([key,v])=>[key,+v.toFixed(10)]));
    return {lines,net,retained};
  }
  // used* 为不可抢占的全场占用。装饰先让出预警所需配额。
  function clampFx(kind,req={}) {
    const A=AV_BUDGET, c=A[kind];
    if (!['basic','active','ult'].includes(kind)) throw new RangeError('kind');
    const warn=req.priority==='warn', cap=req.low || req.lowSpec ?
A.fieldParticlesLow : A.fieldParticles;
    const free=Math.max(0,cap-int(req.usedParticles)-(warn?0:int(req.reserveParticles)));
    const voices=Math.max(0,A.sfxFieldVoices-int(req.usedVoices)-(warn?0:int(req.reserveVoices)));
    const same=req.sampleId!=null || req.sampleVoices!=null;
    const sampleCap=same ?
Math.max(0,A.sfxSameSample-int(req.sampleVoices)) : c.sfxVoices;
    const gap=req.sinceSampleMs ?? Infinity;
    const take=k=>Math.min(c[k],int(req[k] ?? c[k]));
    const durMs=take('durMs'), shakeMs=Math.min(durMs,take('shakeMs'));
    return {particles:Math.min(free,take('particles')),layers:take('layers'),
      sfxVoices:gap<A.sfxMinGapMs ? 0 :
Math.min(voices,sampleCap,take('sfxVoices')),
      shakeMs,durMs,shakePx:shakeMs ?
Math.min(num(req.shakePx),num(req.shortSide)*A.shakeAmpRatio) : 0,
      flashAlpha:Math.min(num(req.flashAlpha),A.flashAlpha),
      flashMs:Math.min(int(req.flashMs),durMs,A.flashMs),keepWarning:warn};
  }
  // 同帧候选按预警优先分配，结果保持原顺序。常驻预警轮廓不占粒子配额。
  function planFx(requests,field={}) {
    const out=[], usedSamples=new Set();
    let usedParticles=int(field.usedParticles),
usedVoices=int(field.usedVoices);
    let tint=num(field.flashAlpha), shake=0;
    for (const warn of [true,false]) requests.forEach((r,i)=>{
      if ((r.priority==='warn')!==warn) return;
      const req=Object.assign({},r,{usedParticles,usedVoices,low:!!(field.low||field.lowSpec),
        shortSide:field.shortSide ?? r.shortSide});
      if (r.sampleId!=null && usedSamples.has(r.sampleId)) req.sinceSampleMs=0;
      const fx=clampFx(r.kind,req);
      fx.flashAlpha=Math.min(fx.flashAlpha,Math.max(0,AV_BUDGET.flashAlpha-tint));
      fx.shakePx=Math.min(fx.shakePx,Math.max(0,num(req.shortSide)*AV_BUDGET.shakeAmpRatio-shake));
      tint+=fx.flashAlpha; shake+=fx.shakePx;
      usedParticles+=fx.particles; usedVoices+=fx.sfxVoices;
      if (fx.sfxVoices && r.sampleId!=null) usedSamples.add(r.sampleId);
      out[i]=fx;
    });
    return out;
  }
  R.core = Object.assign(R.core ||
{},{REFORM_TABLE,reformAttempt,reformBonusPct,
    legendMainStat,setCompare,AV_BUDGET,clampFx,planFx});

  // 种子251225，每局预留20对随机数，便于不同输出复用同一批浮动。
  function randomSource(seed,rng) {
    if (typeof rng==='function') return rng;
    if (typeof seed==='function') return seed;
    if (seed==null) return Math.random;
    let x=Number(seed)>>>0;
    return function () {
      x=(Math.imul(x,1664525)+1013904223)>>>0;
      return x/4294967296;
    };
  }
  const diffIdx = d => Math.min(3,Math.max(0,Math.trunc(Number(d))||0));
  function config(d) {
    return R.core.DIFF_TABLE ? R.core.DIFF_TABLE[d] : {
      hpM:[1,1.25,1.5,1.65][d],atkM:[1,1.1,1.2,1.25][d],
      S:d+2,legendRate:[.01,.016,.024,.032][d],blueprintRate:[.006,.01,.015,.02][d]
    };
  }
  function distribution(xs) {
    if (!xs.length) return {median:null,p90:null,max:null};
    xs.sort((a,b)=>a-b);
    const n=xs.length, m=Math.floor(n/2);
    return {median:n%2 ? xs[m] : (xs[m-1]+xs[m])/2,
      p90:xs[Math.ceil(.9*n)-1],max:xs[n-1]};
  }
  function simulateRewards(diff,trials,seed,rng) {
    if (!nat(trials)) throw new RangeError('trials');
    diff=diffIdx(diff);
    const cfg=config(diff), rand=randomSource(seed,rng), core=R.core;
    const linked=typeof core.settleBossWin==='function' && typeof
core.defaultState==='function';
    const s=linked ? core.defaultState() : {legendPity:0,tokens:0};
    let base=0,boost=0,hard=0,last=0,first=null,drop=null,exchange=null;
    const intervals=[];
    for (let i=1;i<=trials;i++) {
      const pre=s.legendPity;
      let r;
      if (linked) {
        r=core.settleBossWin(s,diff,rand,{settleId:i,blueprintTarget:drop===null?'weapon':null});
      } else {
        // 单独粘贴2/3时的离线预演。加载1/3后自动走正式结算。
        const guaranteed=pre+cfg.S>=100;
        const legend=guaranteed || rand()<cfg.legendRate*(pre>=60?4:1);
        r={guaranteed,legend,blueprintDrop:drop===null &&
rand()<cfg.blueprintRate};
        s.legendPity=legend?0:pre+cfg.S;
        s.tokens+=cfg.S;
      }
      if (r.legend) {
        if (r.guaranteed) hard++; else if (pre>=60) boost++; else base++;
        if (last) intervals.push(i-last); else first=i;
        last=i;
      }
      if (r.blueprintDrop && drop===null) {
        drop=i;
        if (linked) s.learned.weapon=true;
      }
      if (exchange===null && s.tokens>=120) exchange=i;
    }
    const stats=distribution(intervals), n=base+boost+hard;
    const cycles=distribution(first===null ? [] : intervals.concat(first));
    return {diff,trials,legendCount:n,legendRate:trials?n/trials:0,
      baseLegendCount:base,boostedLegendCount:boost,guaranteedLegendCount:hard,
      blueprintDropWin:drop,blueprintExchangeWin:exchange,tokensPerWin:cfg.S,
      medianWinsToLegend:stats.median,p90WinsToLegend:stats.p90,maxWinsToLegend:stats.max,
      baseHits:base,boostedHits:boost,pityHits:hard,tokensTotal:s.tokens,
      blueprintDrops:Number(drop!==null),firstLegendWin:first,firstLegend:cycles,
      blueprintByExchange:distribution(exchange===null?[]:[exchange])};
  }
  function simulateWinRate(diff,teamDps,teamHp,seed,trials,rng) {
    if (!nat(trials) || !Number.isFinite(teamDps) || !Number.isFinite(teamHp) ||
        teamDps<=0 || teamHp<=0) throw new RangeError('战斗模拟参数无效');
    const c=config(diffIdx(diff)), rand=randomSource(seed,rng);
    let wins=0,turns=0;
    for (let i=0;i<trials;i++) {
      let hero=teamHp,enemy=550*c.hpM,t=0;
      while (hero>0 && enemy>0) {
        if (++t>10000) throw new RangeError('单局超过10000回合');
        const a=.9+.2*rand(), b=.9+.2*rand();
        enemy-=teamDps*a;
        if (enemy<=0) { wins++; break; }
        hero-=100*c.atkM*b;
      }
      turns+=t;
      for (;t<20;t++) { rand(); rand(); }
    }
    return {wins,trials,winRate:trials?wins/trials:0,avgTurns:trials?turns/trials:0};
  }
  R.sim={simulateRewards,simulateWinRate};
  const m={soul:20,spirit:9,'精致之魂':20,'无瑕之魄':9}, fail=()=>.99;
  const x=reformAttempt({level:5,fails:5},m,fail);
  console.assert(x.guaranteed && x.level===6 &&
legendMainStat(6)===124,'R7 满改');
  const y=reformAttempt({level:3,fails:0},m,fail);
  console.assert(!y.success && y.level===3 && y.fails===1 &&
m.soul===m['精致之魂'] &&
    m.spirit===m['无瑕之魄'],'R7 保级');
  const u=setCompare({a:4},{a:2},[{id:'a',name:'甲',stats2:{atk:1},stats4:{atk:3}}]);
  console.assert(u.net.atk===-3 && u.lines[0].lostTier===4,'R7 拆套');
  const fx=planFx([{kind:'ult'},{kind:'ult',priority:'warn'}],{low:true});
  console.assert(fx[0].particles===0 && fx[1].particles===160,'R7 预警优先');
  const r=simulateRewards(0,100,0);
  console.assert(r.legendCount===r.baseHits+r.boostedHits+r.pityHits &&
    r.blueprintExchangeWin===60 && r.legendCount>=2,'R7 模拟分项');
  console.assert(simulateWinRate(3,112,1000,251225,10).trials===10,'R7 模拟回合');
})(window);

