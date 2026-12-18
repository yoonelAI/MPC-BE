# MPC-BE BDMenu v1.0.0

**发布日期 / Date**: 2026-12-18 · **基线 / Base**: MPC-BE 1.9.3.45 x64 · libbluray 1.5.1 · Temurin 17  
**源码 / Source**: `bdmenu-qw` @ `34271c5` · **许可 / License**: GPL-3.0

## 概述 / Summary

**中文**：首个正式版本，汇总自 MPC-BE 1.9.3 fork 以来的全部产品与技术改动：蓝光原盘 HDMV / BD-J 菜单导航、遥控器面板与加载动画、"不重建播放链路"的连续播放设计，以及十余项稳定性缺陷修复。

**English**: First public release, consolidating all product and technical changes since forking MPC-BE 1.9.3: HDMV/BD-J menu navigation for Blu-ray discs, the remote panel and loading animation, the "no graph rebuild" design for continuous playback, and fixes for more than a dozen stability defects.

## 下载 / Downloads

| 文件 / File | 类型 / Type | 大小 / Size | MD5 |
|---|---|---|---|
| `MPC-BE-BDMenu-v1.0.0-windows-x64-portable.zip` | 绿色版 / Portable | 70,970,973 字节 / bytes | `4b33e14757ce5545daf7f7a10f73ce12` |
| `MPC-BE-BDMenu-v1.0.0-windows-x64-setup.exe` | 安装版 / Installer | 46,303,229 字节 / bytes | `6a4b8f1352dbe6f448f94e0ea664f6b6` |

系统要求 / System requirements：Windows 10 / 11 x64，SSE2 CPU，DirectX 9.0c (PS 3.0) 显卡。两包内 `mpc-be64.exe` 相同（MD5 `fbe34e58…`）。

## 主要改动 / Highlights

**中文**
- **蓝光菜单**：支持 HDMV 与 BD-J 两类菜单；BD-J 随包附带 Java 17 运行环境（`bdj\`），无需安装系统 Java；DVD 菜单沿用原生导航。
- **遥控器面板与加载动画**：BD-J 盘提供可拖动悬浮遥控器（方向键、确定、弹出/主菜单、四色键）；开盘显示旋转光盘加载动画；暂停时按光盘键自动续播。
- **不重建播放链路**：片头（无声）→ 菜单（有声）、运行中切换音轨/字幕均不重建播放图；切轨按时间戳对齐，无空洞、不闪退，切后立即拖动进度条不丢声。
- **播放连续性**：读盘只领先约 2.5 秒；音轨/字幕与光盘菜单双向同步；进度条、章节标记、书签续播、弹出菜单可用。
- **稳定性修复**：BD-J 静止菜单关闭卡死、正片 seek 后冻结、跳转后进度条/章节标记消失、无音轨片头一闪而过、KARA 自动菜单延迟、重建时闪小窗口或残留封面等。
- **操作与显示**：蓝光正片播放中 ←/→ 为上一章/下一章（不修改全局键位，普通文件仍为 5 秒快进快退）；信息栏默认关闭、章节标记默认开启。
- **HDR 与部署**：绿色版随包 MPC Video Renderer，未注册也可直接加载；绿色版读写自身 `mpc-be64.ini`，安装版与原版 MPC-BE x64 同 AppId 可覆盖升级。
- **回退与诊断**：加密/无菜单/初始化失败自动回退原版播放，带崩溃保护；`bdnav.log` 常开并轮转 3 代。

**English**
- **Blu-ray menus**: HDMV and BD-J menus; the BD-J runtime (Java 17) ships in `bdj\`, so no system Java is needed; DVD menus keep native navigation.
- **Remote panel and loading animation**: a draggable floating remote for BD-J discs (arrows, Enter, pop-up/top menu, colour keys); a spinning-disc loading animation; disc keys while paused resume playback.
- **No graph rebuild**: intro (silent) → menu (with audio) and live audio/subtitle switches keep the playback graph; track switches are timestamp-aligned with no gap and no crash, and seeking right after a switch no longer loses audio.
- **Playback continuity**: read-ahead is limited to about 2.5 s; audio/subtitles stay in two-way sync with the disc menu; seek bar, chapter marks, resume bookmarks and pop-up menus work.
- **Stability fixes**: hang on closing at a BD-J still menu, post-seek freeze, seek bar/chapter marks vanishing after a jump, silent intros skipped, KARA auto-menu delay, shrunken window or leftover cover on rebuild, and more.
- **Controls and defaults**: during Blu-ray feature playback ←/→ change chapter (global bindings untouched; regular files keep 5 s seek); info bar off and chapter marks on by default.
- **HDR and deployment**: the portable build bundles MPC Video Renderer and loads it unregistered; portable uses its own `mpc-be64.ini`, the installer shares the AppId of upstream MPC-BE x64 and upgrades in place.
- **Fallback and diagnostics**: automatic fallback to plain playback for encrypted/menu-less/failed discs with crash protection; `bdnav.log` is always on with 3-generation rotation.

## 已知问题 / Known issues

**中文**：菜单与正片编码不同（如 H.264 菜单 + HEVC 正片）时切换处停约 1–2 秒；BD-J 弹出菜单"缩小视频窗"不支持；绿色版未注册 MPCVR 时其属性页可能打不开；不含解密组件；测试光盘数量有限，反馈请附 `bdnav.log`。

**English**: The switch holds about 1–2 s when menu and feature codecs differ (e.g. H.264 menu + HEVC feature); the BD-J pop-up "shrink video window" is unsupported; MPCVR's property page may not open while unregistered in the portable build; no decryption components are included; testing covers a limited set of discs — please attach `bdnav.log` to reports.

## 组件与许可 / Components and License

GPL-3.0 · MPC-BE 1.9.3 (GPL-3.0, https://github.com/Aleksoid1978/MPC-BE) · libbluray 1.5.1 / libudfread (LGPL-2.1-or-later, https://code.videolan.org/videolan/libbluray) · Eclipse Temurin 17 (GPL-2.0+CE, https://adoptium.net) · FFmpeg (GPL, https://ffmpeg.org) · MPC Video Renderer (GPL-3.0, https://github.com/Aleksoid1978/VideoRenderer)。完整清单见仓库 README。

**验证 / Verification**: 2026-12-18 全盘回归通过，无崩溃、无真实卡死；正片 ←/→ 跳章节、窗口预置、媒体类型重挂、随包 MPCVR 均已确认。 / Full regression on 2026-12-18 passed with no crashes or real stalls; chapter keys, window pre-sizing, media-type re-arm and the bundled MPCVR were all confirmed.
