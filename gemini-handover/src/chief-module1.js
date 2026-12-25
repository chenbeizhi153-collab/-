/* 【首席亲写】CHIEF_R7 v7.1.0 · 1/3 核心结算 */
;(function (w) {
  'use strict';
  const R = w.CHIEF_R7 = w.CHIEF_R7 || {};
  const DIFF_TABLE = Object.freeze([
    {name:'普通', hpM:1,    atkM:1,    legendRate:0.010,
blueprintRate:0.006, S:2},
    {name:'困难', hpM:1.25, atkM:1.10, legendRate:0.016,
blueprintRate:0.010, S:3},
    {name:'噩梦', hpM:1.50, atkM:1.20, legendRate:0.024,
blueprintRate:0.015, S:4},
    {name:'深渊', hpM:1.65, atkM:1.25, legendRate:0.032, blueprintRate:0.020, S:5}
  ].map(Object.freeze));
  const slots = new
Set(['weapon','helm','armor','gaunt','boots','shield','ring','jade']);
  const nat = x => Number.isSafeInteger(x) && x >= 0;
  const count = x => nat(x) ? x : 0;
  const index = d => Math.min(3, Math.max(0, Math.trunc(Number(d)) || 0));
  const validId = x => nat(x) || (typeof x === 'string' && x.trim().length > 0);
  function defaultState() {
    return {legendPity:0,tokens:0,spiritShards:0,learned:{},targetSlot:null,
      reformSlots:{},winsByDiff:[0,0,0,0],_settledIds:[]};
  }
  // 仅用于读档。旧版 tier=4 要在原有上限钳制前传入。
  function normalizeState(s, blueprints = {}) {
    const v = Object.assign(defaultState(),s || {});
    v.legendPity = Math.min(99,count(v.legendPity));
    v.tokens = count(v.tokens);
    v.spiritShards = count(v.spiritShards);
    v.learned = Object.assign({},v.learned);
    v.reformSlots = Object.assign({},v.reformSlots);
    for (const k of slots) if (blueprints && blueprints[k] === 4)
v.learned[k] = true;
    if (!slots.has(v.targetSlot) || v.learned[v.targetSlot])
v.targetSlot = null;
    v.winsByDiff = DIFF_TABLE.map((_,i) => count(v.winsByDiff &&
v.winsByDiff[i]));
    const ids = Array.isArray(v._settledIds) ? v._settledIds : [];
    v._settledIds = ids.filter(validId).slice(-200);
    return v;
  }
  function roll(rng) {
    const n = rng();
    if (!Number.isFinite(n) || n < 0 || n > 1) throw new RangeError('rng');
    return n;
  }
  // 仅最终首领每胜调用一次。扫荡每场独立ID，重试必须复用原ID。
  function settleBossWin(state,diff,rng = Math.random,opts = {}) {
    const id = opts.settleId;
    if (!validId(id)) throw new TypeError('缺少有效 settleId');
    const ids = state._settledIds, key = String(id);
    if (ids.some(x => x===id || (typeof x!==typeof id &&
String(x)===key))) return {duplicate:true};
    const d = index(diff), cfg = DIFF_TABLE[d], S = cfg.S;
    const pre = state.legendPity, target = opts.blueprintTarget;
    const guaranteed = pre + S >= 100;
    const rateUsed = cfg.legendRate * (pre >= 60 ? 4 : 1);
    const legend = guaranteed || roll(rng) < rateUsed;
    const blueprintDrop = slots.has(target) && !state.learned[target] &&
      roll(rng) < cfg.blueprintRate;
    const post = legend ? 0 : pre + S;
    // 随机调用全部完成后再提交。图印已入账，材料与掉图由调用方仅入账一次。
    state.tokens += S;
    state.legendPity = post;
    state.winsByDiff[d]++;
    ids.push(id);
    if (ids.length > 200) ids.splice(0,ids.length-200);
    return {duplicate:false,legend,guaranteed,rateUsed,tokens:S,souls:S,
      spiritShards:S,blueprintDrop,pityAfter:post,legendPityBefore:pre,legendPityAfter:post};
  }
  function purchase(state,slot,gold,G,unlock) {
    if (!slots.has(slot)) return {ok:false,reason:'无效槽位'};
    if (unlock && state.learned[slot]) return {ok:false,reason:'该传说配方已解锁'};
    if (!unlock && !state.learned[slot]) return {ok:false,reason:'尚未解锁该传说配方'};
    if (!nat(G) || G === 0 || !nat(gold) || !nat(state.tokens))
      return {ok:false,reason:'金币基准或余额无效'};
    const costTokens = unlock ? 120 : 30, costGold = (unlock ? 24 : 8)*G;
    if (state.tokens < costTokens) return {ok:false,reason:'图印不足'};
    if (gold < costGold) return {ok:false,reason:'金币不足'};
    state.tokens -= costTokens;
    const out = {ok:true,gold:gold-costGold,costGold,costTokens};
    if (unlock) {
      state.learned[slot] = true;
      if (state.targetSlot === slot) state.targetSlot = null;
      out.giftFirst = out.gift = true;
    }
    return out;
  }
  function blueprintExchange(state,slot,gold,goldBase) {
    return purchase(state,slot,gold,goldBase,true);
  }
  function blueprintCraft(state,slot,gold,goldBase) {
    return purchase(state,slot,gold,goldBase,false);
  }
  function convertShards(state) {
    const n = count(state.spiritShards);
    state.spiritShards = n % 4;
    return {spirit:Math.floor(n/4),shardsLeft:state.spiritShards};
  }
  R.core = Object.assign(R.core || {},{DIFF_TABLE,defaultState,normalizeState,
    settleBossWin,blueprintExchange,blueprintCraft,convertShards});

  const s = defaultState(), miss = () => 0.99;
  s.legendPity = 98;
  const a = settleBossWin(s,0,miss,{settleId:1});
  console.assert(a.guaranteed && a.legend && s.legendPity === 0,'R7 100点');
  s.legendPity = 60;
  const b = settleBossWin(s,0,miss,{settleId:2});
  console.assert(b.rateUsed === 0.04 && b.pityAfter === 62,'R7 加成');
  console.assert(settleBossWin(s,0,miss,{settleId:2}).duplicate &&
s.tokens===4,'R7 去重');
  s.tokens = 200;
  const e = blueprintExchange(s,'weapon',100000,1000);
  console.assert(e.giftFirst && s.tokens===80 && e.gold===76000,'R7 兑换');
  const c = blueprintCraft(s,'weapon',e.gold,1000);
  console.assert(s.tokens===50 && c.gold===68000,'R7 打造');
  s.spiritShards=9;
  console.assert(convertShards(s).spirit===2 && s.spiritShards===1,'R7 合魄');
})(window);

