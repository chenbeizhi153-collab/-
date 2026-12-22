# 《小小英杰》v3 — 3DS 回合制版

单主角剑客的回合制 RPG：洛阳城镇 + 洛水原野 + 黄巾寨副本（两波守军 + 渠帅 Boss）。
探索 = 行走 / 与 NPC 对话 / 采集 / 开宝箱 / 走近敌人进入回合战斗；
战斗每回合一条指令（攻击 / 技能 / 道具 / 防御 / 逃跑），按速度顺序执行，
元神宠物自动助战。装备 8 部位（职业+等级壁垒、对比、强化光效、打造、商店）、
12 式剑技（秘籍研习高级技）、元神低掉落+保底、主线+日常、存档、下屏五页签、BGM/SFX。

**没有实时战斗**：无跳跃、无闪避、无连招、无技能栏快捷键，旧实时引擎已整段删除。

质量标准遵循 `~/workspace/custom-skills/game_development_standard/SKILL.md`
（3DS《冒险岛：命运的少女》为最低线），画面对齐 `art-samples/` 已确认渲染样张
（夕阳洛阳 / 燃烧黄巾寨 / 宣纸金边下屏）。八维差距诚实记录在交付报告，不冒充达标。

## 操作

| 按键 | 作用 |
|---|---|
| ←→ / 摇杆 | 行走 |
| A | 对话 / 进入 / 采集 / 开宝箱；战斗中确认指令 |
| ↑↓ | 战斗指令与菜单选择 |
| ←→ | 战斗中切换目标 |
| B | 返回上一级 |
| START | 打开下屏面板；L/R 或触摸切换页签 |

## 构建

```bash
./build.sh                  # build/小小英杰-v3.cia + .3dsx
./tools/build_host.sh       # 主机预览截图 shots/host_*.png（8 场景）
python3 tools/gen_v5_assets.py   # v5 美术表 -> romfs/*.bin
python3 tools/gen_font.py        # 新增 UI 汉字后重生成字形
python3 tools/validate_assets.py
```

工具链默认 `~/workspace/.build3ds`（可用 `XXYJ_TOOLCHAIN` 覆盖）。
存档为 v3 格式（`sdmc:/xiaoxiaoyingjie_v3.sav`），旧 v2 存档不兼容、会被拒绝。

## 目录

```
src/engine/  帧缓冲/文字/素材/渲染(citro2d)/输入/音频/平台胶水
src/game/    main/title/town(探索)/battle(回合战斗)/hud(下屏面板)/data/save
assets/src_v5/  本版新生成美术源图（主角6姿势/NPC+狐+石傀/三全景/装备图标）
assets/src_v4/  战斗人物与指令图标源图
art-samples/    已确认渲染样张（质量对标，不进游戏）
docs/           DeepSeek 评审原文与采纳记录、架构与质量文档
shots/          本版主机截图 + 与样张并排对比图
```
