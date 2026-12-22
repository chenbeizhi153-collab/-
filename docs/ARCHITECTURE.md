# 架构说明

## 分层

- **engine/** 不知道玩法：帧缓冲、文字、资产加载、渲染呈现、输入。
  新系统（音频、存档、粒子）先在这里长成独立模块，再被 game 调用。
- **game/** 只用 engine 的公开 API：场景（title/town）、状态（game.h）、
  下屏 HUD。场景之间通过 `Game.scene` 切换，不互相 include 实现文件。
- **platform/3ds/** 启动与链接；**host/** 主机 shim。同一份 engine/game
  源码两处编译，差异只在 `HOST_PREVIEW` 宏与 `host/3ds.h`。

## 渲染合同（render.h）

每帧：`render_begin_frame` → 背景 → 阴影/精灵 → UI 画进 `fbT/fbB` →
`render_present`。

- GPU 模式（3DS 默认）：citro2d 画纹理背景与精灵，CPU 帧缓冲作为
  UI/特效叠加纹理每帧上传。背景/精灵须先 `render_register_*`。
- CPU 回退（GPU 初始化失败）：同一场景软件绘制，含双线性精灵缩放。
- 主机预览：软件绘制 + 脚本输入截图，验证逻辑与画面构图；
  不验证 GPU 路径与真机时序。

像素格式全工程统一：`Pix = r | g<<8 | b<<16 | a<<24`，romfs 资产、
帧缓冲、GPU 上传（内部转 PICA Morton/ABGR）都以它为源。

## 启动顺序（main.c）

`gfxInitDefault` → 闪屏先呈现（双缓冲各一帧）→ `romfsInit` →
逐项加载资产并在闪屏上报名 → 注册纹理 → `render_init_gpu` → 主循环。
任何一步卡住，屏幕上留的是该步名字而不是黑屏。资产加载全部有界
（`assets.c`），失败给可见兜底图，不崩、不挂。

## 扩充路线（按质量标准垂直切片推进）

1. 城镇切片达标：正式素材、NPC 动画、对话系统、存档。
2. 选角（四职业，武器固定配对）+ 野外/副本战斗切片。
3. 装备/打造/强化（职业壁垒全链路同一校验）、技能（每职业 12+）、
   日常/主线、元神跟随。
每步先截图对照参考质感再扩内容，不摊大饼。
