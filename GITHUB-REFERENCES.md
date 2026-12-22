# GitHub 开源参考（学习借鉴，尊重许可证）

> 只看架构与实现思路，不复制版权素材；引用代码前逐仓核对 LICENSE 并保留署名。游戏美术/音乐/名称全部原创。

## 3DS homebrew / citro2d
- devkitPro/3ds-examples（630★）https://github.com/devkitPro/3ds-examples — 官方示例：libctru/citro3d/citro2d 图形、输入、音频、RomFS。学：标准启动、帧循环、纹理图集。
- skneko/BeatRush（21★，已归档）https://github.com/skneko/BeatRush — citro2d 节奏游戏。学：精灵动画时序、音画同步。
- AleXwern/Wertactics — FF6/SNES 架构启发 3DS 游戏，citro2d/citro3d/SDL2-mixer。学：RPG 场景/菜单架构。
- roperario233/rgss1-3ds — RPG Maker XP 运行时（引擎 only）。学：地图/事件系统分层思路，不用其素材。
- nitrocylas/undertale-3ds — citro2d 引擎重建（无游戏素材）。学：状态机、对话系统结构。

## 2D 引擎 / 精灵动画
- 检索结论：通用 2D 引擎多为 SDL/OpenGL 桌面实现，不能直接搬 3DS；借鉴动画状态机、精灵表切分、相机、粒子、实体组件思路，在 citro2d 上自研轻量层。
- Tiled 地图工作流：用 Tiled 编辑横版地图（碰撞层/NPC 点/传送门），导出 JSON 由工具转 RomFS 二进制，避免手写坐标。

## 采用原则
1. 官方示例与宽松许可证（MIT/zlib/BSD）可参考实现并署名；GPL 代码只看思路不复制进闭源分发。
2. 不使用任何商业游戏素材、名称、音乐；参考作只对标质感等级。
3. 新版引擎自研模块化：platform（启动/输入/音频）/render（citro2d 图集/粒子）/game（场景/战斗/系统）/tools（素材管线）。

## 2026-12-22 v3 回合制大修检索（GitHub search_repositories）
## query: citro2d

- devkitPro/citro2d (220★, C) https://github.com/devkitPro/citro2d — Library for drawing 2D graphics using the Nintendo 3DS's PICA200 GPU
- devkitPro/3ds-examples (630★, C) https://github.com/devkitPro/3ds-examples — Examples for 3DS using devkitARM, libctru, citro3d and citro2d
- Fishason/DSSH (114★, C) https://github.com/Fishason/DSSH — Nintendo 3DS SSH client with on-screen pinyin IME, RSA auth, citro2d ANSI terminal, and a crab
- oreo639/3ds-theoraplayer (5★, C) https://github.com/oreo639/3ds-theoraplayer — POC example video player for the 3ds using libtheora + citro2d.
- JosssphZhou/iphone-duo-3ds (21★, C) https://github.com/JosssphZhou/iphone-duo-3ds — Native Nintendo 3DS homebrew recreating the iPhone Duo dual-screen home screen. Try the 3D web version in your browser.
- LiquidFenrir/CalculaThreeDS (24★, C++) https://github.com/LiquidFenrir/CalculaThreeDS — 3DS homebrew scientific calculator 
## query: 3ds homebrew game

- amwatson/CitraVR (998★, C++) https://github.com/amwatson/CitraVR — Port of the leading 3DS emulator, Citra — designed for playing 3DS homebrew and personal game backups in 3D on the go with your Quest.
- cpp3ds/cpp3ds (110★, C++) https://github.com/cpp3ds/cpp3ds — Basic C++ gaming framework and library for Nintendo 3DS
- DavidSM64/Minicraft3DS (38★, C) https://github.com/DavidSM64/Minicraft3DS — 3DS Homebrew port of Notch's ludum dare game "Minicraft"
- syelan34/quicklime (21★, C++) https://github.com/syelan34/quicklime — 3DS Homebrew 3D Game Engine
- ankushKun/sh23ds (124★, C) https://github.com/ankushKun/sh23ds — Silent Hill 2 for Nintendo 3DS: a native homebrew port of the PC Director's Cut for the New 3DS and original 3DS, with the Enhanced Edition'
- EstebanPdN/dusklight-3ds (64★, C++) https://github.com/EstebanPdN/dusklight-3ds — Experimental native New Nintendo 3DS port of Twilight Princess, based on Dusklight. Public betas are pre-releases; game data comes from your
## query: turn-based rpg

- gdquest-demos/godot-open-rpg (3117★, GDScript) https://github.com/gdquest-demos/godot-open-rpg — Learn to create turn-based combat with this Open Source RPG demo ⚔
- Grimmys/rpg_tactical_fantasy_game (524★, Python) https://github.com/Grimmys/rpg_tactical_fantasy_game — A tactical turn-based game project in pygame, open to support
- kylixs/javaxyq (72★, Java) https://github.com/kylixs/javaxyq — Pure java 2D turn-based RPG
- hdescottes/GdxGame (213★, Java) https://github.com/hdescottes/GdxGame — Turn-based RPG game using Java and libGDX
- tagniam/Turn (63★, C++) https://github.com/tagniam/Turn — Hacktkober 'n' Slash (C++ turn-based RPG game)
- Grokmoo/sulis (494★, Rust) https://github.com/Grokmoo/sulis — Turn based tactical RPG with several campaigns, written in Rust
## query: jrpg turn based combat

- gdquest-demos/godot-open-rpg (3117★, GDScript) https://github.com/gdquest-demos/godot-open-rpg — Learn to create turn-based combat with this Open Source RPG demo ⚔
- LeviOS31/JRPG-turn-based-combat-addon-Godot (6★, GDScript) https://github.com/LeviOS31/JRPG-turn-based-combat-addon-Godot — a JRPG turn based combat system that is supposed to be a drag and drop solution for godot 4.6
- mechPenSketch/Jrpg_Fragment-TurnBased_Combat (4★, GDScript) https://github.com/mechPenSketch/Jrpg_Fragment-TurnBased_Combat — 
- PolS0bre/Turn_Based_RPG (6★, GDScript) https://github.com/PolS0bre/Turn_Based_RPG — A simple Turn Based combat similar to JRPG games made with Godot 4
- jayakusuma13/Unity-Turn-Based-JRPG (2★, C#) https://github.com/jayakusuma13/Unity-Turn-Based-JRPG — A very simple example of a turn based jrpg with conversation, combat, and 3D movement system
- StarryBlue7/catventure-game (4★, JavaScript) https://github.com/StarryBlue7/catventure-game — Catventure! is a React browser-game where you assemble a team of fantasy role-playing-game cats, find treasure, and engage in JRPG-style tur

### 本轮借鉴结论（只学结构，不复制代码/素材）
- devkitPro/citro2d + 3ds-examples：继续作为 GPU 呈现与 RomFS/输入的官方参照。
- gdquest-demos/godot-open-rpg（MIT）：回合战斗的状态机分层（指令→选目标→按速度执行→结算）
  与本作 battle.c 的 phase 设计一致，验证了「指令菜单与执行队列分离」的做法；
  其行动顺序条/伤害预览思路已落到下屏（顺序横幅+预估伤害）。
- 其余 3DS homebrew 多为模拟器/移植/引擎，无可直接借鉴的回合 RPG 玩法实现；
  本作引擎与玩法保持自研，许可证风险为零。
