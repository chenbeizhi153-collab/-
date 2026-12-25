/* 【首席亲写】CHIEF_R7 v7.1.0 · 3/3 首领机制事件 */
;(function (w) {
  'use strict';
  const R = w.CHIEF_R7 = w.CHIEF_R7 || {};
  const K = Object.freeze({
    interruptHp:0.08,phaseHp:0.50,firstShield:2,shieldPeriod:4,
    shieldWindow:3,breakCooldown:3
  });
  const valid = x => Number.isFinite(x) && x>=0;
  function createBossMech(diff) {
    return {diff:Math.min(3,Math.max(0,Math.trunc(Number(diff))||0)),
      turn:0,phase:1,chargeDmg:0,shieldActive:false,shieldTurnsLeft:0,
      shieldExpired:false,shieldCooldown:0,phase2Done:false,
      phase2Pending:false,interruptedWindow:false,actedTurn:-1};
  }
  // 输入为结算后的真实扣血与盾值。本模块只发事件，不重复扣血、加盾或施加失衡。
  function onPlayerHit(s,hit={}) {
    const e={interrupted:false,shieldBroken:false,phase2:false};
    if (!s.diff) return e;
    const max=hit.bossMaxHp, hasMax=valid(max) && max>0;
    if (!hit.charging) {
      s.chargeDmg=0;
      s.interruptedWindow=false;
    } else if (!s.interruptedWindow) {
      s.chargeDmg+=valid(hit.dmg)?hit.dmg:0;
      if (hit.crit || hit.skillKind==='ult' || (hasMax &&
s.chargeDmg>=max*K.interruptHp)) {
        s.chargeDmg=0;
        s.interruptedWindow=e.interrupted=true;
      }
    }
    if (s.diff>=2 && s.shieldActive && Number.isFinite(hit.shield) &&
hit.shield<=0) {
      s.shieldActive=false;
      s.shieldTurnsLeft=0;
      s.shieldCooldown=K.breakCooldown;
      e.shieldBroken=true;
    }
    if (s.diff>=3 && !s.phase2Done && hasMax && valid(hit.bossHp) &&
        hit.bossHp>0 && hit.bossHp<=max*K.phaseHp) {
      s.phase=2;
      s.phase2Pending=s.phase2Done=e.phase2=true;
    }
    return e;
  }
  function onTurnStart(s,boss=null) {
    s.turn++;
    if (!s.diff) return;
    s.interruptedWindow=false;
    if (s.diff<2) return;
    if (s.shieldCooldown>0) s.shieldCooldown--;
    if (s.shieldActive && --s.shieldTurnsLeft<=0) {
      s.shieldTurnsLeft=0;
      s.shieldActive=false;
      // 调用方消费一次后清除此标志，按约定处理回血5%与攻击+8%。
      s.shieldExpired=true;
    }
  }
  function onBossAct(s) {
    const none={type:null,telegraph:''};
    if (s.diff<2 || s.actedTurn===s.turn) return none;
    s.actedTurn=s.turn;
    // 同回合冲突时变招优先，不同时开盾。phase2提示不再次执行变身。
    if (s.diff===3 && s.phase2Pending) {
      s.phase2Pending=false;
      return {type:'phase2',telegraph:'二阶段变招！'};
    }
    if (!s.shieldActive && s.shieldCooldown<=0 && s.turn>=K.firstShield &&
        (s.turn-K.firstShield)%K.shieldPeriod===0) {
      s.shieldActive=true;
      s.shieldTurnsLeft=K.shieldWindow;
      return {type:'shield',telegraph:'阶段护盾展开，'+K.shieldWindow+'回合内打碎！'};
    }
    return none;
  }
  R.boss={createBossMech,onPlayerHit,onTurnStart,onBossAct};
  const h={charging:true,dmg:81,crit:false,skillKind:'active',bossHp:500,bossMaxHp:1000,shield:0};
  const p=createBossMech(3), ev=onPlayerHit(p,h);
  console.assert(ev.interrupted && ev.phase2 && p.phase===2,'R7 双事件');
  console.assert(onBossAct(p).type==='phase2' && !onBossAct(p).type &&
    !onPlayerHit(p,h).phase2,'R7 一次变招');
  const n=createBossMech(0);
  console.assert(!Object.values(onPlayerHit(n,h)).some(Boolean) &&
!onBossAct(n).type,'R7 普通');
  const q=createBossMech(2);
  onTurnStart(q); onTurnStart(q);
  console.assert(onBossAct(q).type==='shield' && q.shieldTurnsLeft===3,'R7 开盾');
  console.assert(onPlayerHit(q,{shield:0}).shieldBroken &&
q.shieldCooldown===3,'R7 破盾');
  const u=createBossMech(2);
  for (let i=0;i<5;i++) { onTurnStart(u,null); onBossAct(u); }
  console.assert(u.shieldExpired && !u.shieldActive,'R7 护盾到期');
})(window);
