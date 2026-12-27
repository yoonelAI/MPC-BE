# MPC-BE BDMenu

**基于 MPC-BE 1.9.3 的蓝光原盘菜单版 · Blu-ray Disc menu edition of MPC-BE 1.9.3**

![License](https://img.shields.io/badge/license-GPL--3.0-blue)
![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011%20x64-lightgrey)
![Version](https://img.shields.io/badge/version-v1.0.0-green)

> 仅用于播放您合法拥有的光盘与镜像。本项目不附带任何光盘内容、密钥或解密组件。
> For playback of discs and images you legally own. This project ships no disc content, keys, or decryption components.

---

## 1. 简介 / Overview

[MPC-BE](https://github.com/Aleksoid1978/MPC-BE) 1.9.3 的分支，为蓝光原盘（ISO、BDMV 文件夹、`index.bdmv`）补上完整导航：按光盘自身流程播放——片头、警告、菜单、正片——菜单叠加在视频画面上，可用鼠标与键盘操作。HDMV 与 BD-J（Java）菜单均支持；DVD 菜单沿用 MPC-BE 原生导航。其他格式（MKV、MP4 等）与原版 MPC-BE 行为一致。

A fork of [MPC-BE](https://github.com/Aleksoid1978/MPC-BE) 1.9.3 adding full Blu-ray Disc navigation for ISO images, BDMV folders and `index.bdmv`: a disc plays the way it was authored — intro, warnings, menus, feature — with the disc's own menus composited over the video, operable by mouse and keyboard. Both HDMV and BD-J (Java) menus are supported; DVD menus keep MPC-BE's native navigation. All other formats (MKV, MP4, …) behave exactly as upstream MPC-BE.

---

## 2. 功能特性 / Features

**蓝光菜单 / Blu-ray menus**
- HDMV：libbluray 驱动导航，菜单图形叠加在画面上，鼠标悬停高亮 + 左键点击，或方向键 + 回车。/ HDMV: libbluray-driven navigation, menu graphics composited over the picture; mouse hover/click or arrow keys + Enter.
- BD-J：随包 Java 17 运行时（`bdj\`），无需系统安装 Java、不改系统设置；支持 ARGB 叠加、静止画面重绘、BD-J 鼠标与弹出菜单、数字键与红/绿/黄/蓝四色键。/ BD-J: bundled Java 17 runtime (`bdj\`), no system Java or system changes needed; ARGB overlay, still-frame repaint, BD-J mouse and pop-up menus, number and colour keys.
- 光盘自带"恢复播放"书签可用，书签与 BD-J 设置存于数据目录 `bdj_storage`。/ The disc's own resume bookmarks work; stored in `bdj_storage` under the data directory.
- 菜单、片头、正片各自保留原有播放列表与章节结构，章节标记显示在进度条上。/ Menus, intros and features keep their own playlists and chapters, shown on the seek bar.

**遥控器面板与加载动画 / Remote panel and loading animation**
- BD-J 盘可开关悬浮遥控器面板（底栏圆形按钮）：方向键、确定、弹出菜单、主菜单、四色键；鼠标移动时出现，3 秒无操作自动隐藏，可拖动、可复位、可关闭。/ Optional floating remote panel for BD-J discs: arrows, Enter, pop-up/top menu, colour keys; appears on mouse move, auto-hides after 3 s, draggable, resettable, closable.
- 打开 BD-J 盘时显示自绘加载动画（旋转光盘 + 机身 + 盘名），直到光盘 Java 程序初始化完成。/ A loading animation (spinning disc, chassis, disc title) is shown for BD-J discs until the disc's Java application finishes initialising.
- 暂停时按光盘按键（确定/弹出菜单/主菜单等）自动恢复播放，与蓝光机行为一致。/ Pressing a disc key while paused resumes playback automatically, as on a hardware player.

**播放体验 / Playback experience**
- **不重建播放链路**：片头（无声）→ 菜单（有声）、运行中切换音轨/字幕均不再销毁重建 DirectShow 图；仅编码真正不兼容时（如 H.264 菜单 ↔ HEVC 正片）才重建。/ **No graph rebuild** for silent-intro→menu and live audio/subtitle switching; the graph rebuilds only on a genuine codec incompatibility (e.g. H.264 menu ↔ HEVC feature).
- **按时间戳切轨**：运行中切换音轨延迟到安全点、按时间戳对齐执行，消除切换空洞、闪退与切换后拖动导致的长时间无声。/ **Timestamp-based track switching**: deferred to a safe point and applied at a timestamp — no gap, no crash, no long silence after a post-switch seek.
- **读盘节流**：读取只领先播放约 2.5 秒，菜单响应及时，警告片与片头完整播放。/ **Read-ahead throttle**: capped at ~2.5 s ahead of playback, so menus react promptly and intros/warnings play in full.
- **音轨/字幕双向同步**：光盘菜单与播放器任一侧切换都会同步到另一侧。/ **Two-way audio/subtitle sync** between the disc menu and the player.
- **章节**：蓝光正片播放中（菜单未显示、按键未交给光盘）←/→ 为上一章/下一章，无章节时退回 5 秒快进退；PgUp/PgDn 恒为上一章/下一章；普通文件 ←/→ 恒为 5 秒快进退。/ **Chapters**: during Blu-ray feature playback, ←/→ go to prev/next chapter (falling back to 5 s seek with no chapters); PgUp/PgDn always chapter-step; regular files keep 5 s seek on ←/→.
- **进度条与章节标记**：显示当前播放列表时长与位置，可点击拖动；光盘自带的临时时间轴不再遮盖它；菜单画面中不显示。/ **Seek bar & chapter marks**: shows the current playlist's duration/position, clickable/draggable; survives the disc's own transient overlay; hidden on menu screens.
- **窗口过渡**：开盘即按 16:9 预置窗口尺寸，格式切换触发重建时不再闪出缩小窗口或残留封面。/ **Window transition**: pre-sized to 16:9 on open, so a rebuild no longer flashes a shrunken window or a leftover cover.
- **HDR**：绿色版随包 MPC Video Renderer（`Filters\MpcVideoRenderer64.ax`），未注册也可直接加载，默认即可 HDR 输出。/ **HDR**: the portable build bundles and directly loads MPC Video Renderer even when unregistered, so HDR output works by default.

**自动回退与稳定性 / Fallback and reliability**
- 以下情况自动回退为原版 MPC-BE 直接播放正片（无菜单）：光盘加密、无菜单、libbluray 无法打开、BD-J 盘缺 `bdj` 或 Java 无法启动、导航建图失败、开始播放 20 秒内读盘失败。/ Falls back to plain MPC-BE playback (no menus) when: the disc is encrypted, has no menu, libbluray fails to open it, a BD-J disc lacks `bdj` or Java fails, the graph fails to build, or reading fails within 20 s of start.
- 崩溃保护：某张盘上次导致播放器异常退出后，该盘此后按原版方式播放；删除数据目录下的 `bdnav_blocklist.txt` 可恢复菜单。/ Crash protection: a disc that previously crashed the player plays plainly afterwards; delete `bdnav_blocklist.txt` to re-enable its menus.
- 日志 `bdnav.log` 常开，单文件超过 5 MB 轮转，保留 3 代；数据目录下新建空文件 `bdnav_debug.txt` 可开启详细调试日志。/ `bdnav.log` is always on, rotates at 5 MB, keeps 3 generations; create an empty `bdnav_debug.txt` for verbose debug logging.

**绿色版与安装版 / Portable and installer**
- 绿色版（`*-portable.zip`）：解压即用，设置写入同目录 `mpc-be64.ini`，不写注册表；随包 `bdj\`（Java 17 + libbluray jars）与 `Filters\MpcVideoRenderer64.ax`。/ Portable: unzip and run, settings in `mpc-be64.ini` beside the exe, no registry writes; ships `bdj\` and `Filters\MpcVideoRenderer64.ax`.
- 安装版（`*-setup.exe`）：Inno Setup 安装包，与 MPC-BE 原版 x64 共用 AppId 与安装目录，可原地升级覆盖；随包 `bdnav.dll`、`bdj\`、`BDMenu-README.txt`。/ Installer: shares AppId and install directory with upstream MPC-BE x64, can upgrade in place; installs `bdnav.dll`, `bdj\`, `BDMenu-README.txt`.
- 发布资产命名：`MPC-BE-BDMenu-v<版本>-windows-x64-portable.zip` 与 `...-setup.exe`，版本号自 `v1.0.0` 起。/ Asset naming: `MPC-BE-BDMenu-v<version>-windows-x64-{portable.zip,setup.exe}`, versioning starts at `v1.0.0`.

---

## 3. 截图 / Screenshots

| 截图 / Screenshot | 说明 / Caption |
|---|---|
| ![HDMV menu](docs/images/hdmv-menu-last-tango.png) | HDMV 菜单（《巴黎最后的探戈》）：光盘自绘视频背景 + 按钮，鼠标悬停高亮、方向键可选。/ HDMV menu (*Last Tango in Paris*): disc-drawn video background and buttons; mouse hover or arrow keys to select. |
| ![BD-J loading](docs/images/bdj-loading-poor-things.png) | BD-J 加载动画（《可怜的东西》）：光盘 Java 程序初始化期间显示，完成后自动进入光盘画面。/ BD-J loading animation (*Poor Things*): shown while the disc's Java app initialises, then hands over automatically. |
| ![BD-J menu + remote](docs/images/bdj-menu-remote-poor-things.png) | BD-J 主菜单 + 遥控器面板（《可怜的东西》）：中央为光盘自带的书签续播对话框，顶部为播放器遥控器面板。/ BD-J main menu + remote panel (*Poor Things*): disc's own resume-bookmark dialog in the centre, player's remote panel at the top. |
| ![BD-J menu + remote](docs/images/bdj-menu-remote-odyssey.png) | BD-J 主菜单（《奥德赛》）：光盘按钮叠加在动态背景上，顶部遥控器面板；BD-J 菜单多为遥控器设计，通常不支持鼠标悬停。/ BD-J main menu (*The Odyssey*): disc buttons over a moving background; BD-J menus are usually remote-only, no mouse hover. |
| ![BD-J chapters](docs/images/bdj-chapters-odyssey.png) | BD-J 章节页（《奥德赛》）：缩略图 + 分段呈现，方向键选择、回车确认。/ BD-J chapters page (*The Odyssey*): thumbnails grouped by range, navigate with arrows and Enter. |
| ![BD-J audio setup](docs/images/bdj-setup-audio-odyssey.png) | BD-J 设置 → 音频页（《奥德赛》）：光盘菜单与播放器双向同步选中音轨。/ BD-J setup → audio page (*The Odyssey*): track selection syncs both ways with the player. |
| ![BD-J pop-up menu](docs/images/bdj-popup-menu-odyssey.png) | 弹出菜单（《奥德赛》，Ctrl+M）：正片播放中视频缩小到左上角，光盘弹出菜单图形叠加显示。/ Pop-up menu (*The Odyssey*, Ctrl+M): video shrinks to the corner while the disc's pop-up graphics are shown. |

---

## 4. 下载与安装 / Download and Installation

从 [Releases](https://github.com/yoonelAI/MPC-BE/releases) 页面下载最新版本。/ Download the latest release from [Releases](https://github.com/yoonelAI/MPC-BE/releases).

| 资产 / Asset | 说明 / Description |
|---|---|
| `MPC-BE-BDMenu-v1.0.0-windows-x64-portable.zip` | 绿色版，解压到任意目录运行 `mpc-be64.exe`。/ Portable — unzip anywhere and run `mpc-be64.exe`. |
| `MPC-BE-BDMenu-v1.0.0-windows-x64-setup.exe` | 安装版，与 MPC-BE 原版 x64 共用 AppId，可覆盖安装/升级。/ Installer — shares AppId with upstream MPC-BE x64; installs over or upgrades it. |

**系统要求 / Requirements**：Windows 10/11 x64；支持 SSE2 的 CPU；支持 DirectX 9.0c（PS 3.0）的显卡。BD-J 盘需要随包的 `bdj\` 文件夹（两个版本均已包含）。/ Windows 10/11 x64; SSE2 CPU; DirectX 9.0c (PS 3.0) capable GPU. BD-J discs need the bundled `bdj\` folder (included in both packages).

---

## 5. 快速上手 / Quick Start

| 操作 / Action | 按键 / Input | 备注 / Notes |
|---|---|---|
| 移动选中 / Move selection | 方向键、鼠标悬停 / Arrows, hover | HDMV 支持悬停高亮 / HDMV highlights on hover |
| 确认 / Confirm | 回车、鼠标左键 / Enter, click | BD-J 通常只认方向键+回车 / BD-J usually needs arrows+Enter |
| 数字键 / Number keys | 0–9 | 交给光盘处理 / Passed to the disc |
| 四色键 / Colour keys | F1–F4 | 红/绿/黄/蓝，等同遥控器 / Red/green/yellow/blue |
| 弹出菜单 / Pop-up menu | Ctrl+M | 无弹出菜单的盘回退到主菜单 / Falls back to top menu if none |
| 主菜单 / Top menu | Home | 也可右键→导航→标题菜单/根菜单 / Also via right-click→Navigation |
| 上一章/下一章 / Prev/next chapter | PgUp/PgDn；蓝光正片中 ←/→ | 普通文件 ←/→ 仍为 5 秒快进退 / Regular files keep 5 s seek on ←/→ |
| 遥控器面板 / Remote panel | 底栏圆形按钮 / Status-bar round button | 仅 BD-J 盘 / BD-J discs only |
| 暂停时按光盘键 / Disc key while paused | 回车、Ctrl+M、Home | 自动恢复播放 / Resumes automatically |

右键菜单的"导航 → 章节"可直接跳章节；进度条可点击/拖动；`AUD`/`SUB` 按钮切换音轨/字幕并与光盘同步。/ Right-click → Navigation → Chapters jumps directly; the seek bar is clickable/draggable; `AUD`/`SUB` switch tracks in sync with the disc.

---

## 6. 默认设置变更 / Default Setting Changes

本分支只改了下列默认值，均通过 `BDMenuDefaults` 一次性迁移写入，不会覆盖用户之后的手动修改。/ This fork changes only the defaults below, applied once via the `BDMenuDefaults` migration; later manual changes are never overwritten.

| 项目 / Item | 默认值 / Default | 原因 / Reason |
|---|---|---|
| 查看 → 信息栏 / View → Info bar | 关 / Off | 保持画面干净 / Keeps the picture clean |
| 选项 → 播放器 → 界面 → 显示章节标记 / Show chapter marks | 开 / On | 进度条显示章节标记 / Chapter marks on the seek bar |
| 播放 → 音频渲染器 / Audio renderer | MPC Audio Renderer | 换回 DirectSound 会复现菜单卡顿 / Switching back to DirectSound reintroduces menu stutter |
| 左右方向键（仅蓝光正片）/ Arrow keys (Blu-ray feature only) | 上一章/下一章 / Prev/next chapter | 仅导航播放期间生效，不改全局键位 / Active during navigation only, no global rebinding |
| 视频渲染器（绿色版）/ Video renderer (portable) | MPC Video Renderer（随包）/ bundled | 未注册也直接加载，保证 HDR / Loaded even unregistered, keeps HDR |
| 设置存储（绿色版）/ Settings storage (portable) | 同目录 `mpc-be64.ini` | 不写注册表 / No registry writes |

---

## 7. 技术方案 / Technical Design

本节仅列要点；完整设计、实测数据与缺陷档案见 [`docs/BDMENU_HANDOVER.md`](docs/BDMENU_HANDOVER.md) 与 [`docs/P1阶段总结与遗留问题分析.md`](docs/P1阶段总结与遗留问题分析.md)。/ Summary only — full design notes, measurements and defect records are in [`docs/BDMENU_HANDOVER.md`](docs/BDMENU_HANDOVER.md) and [`docs/P1阶段总结与遗留问题分析.md`](docs/P1阶段总结与遗留问题分析.md).

**架构 / Architecture**：`CBDNavigator` 持有跨播放图重建保留的 libbluray 会话；`BDNavReader` 作为虚拟 BD-TS 源滤镜向 `MpegSplitter` 供流并携带 clip 信息；`BDMenuSubPic` 负责 HDMV/BD-J 图形叠加；`FGManager`/`MainFrm` 管理导航模式下的建图、回退与输入分发；`bdnav.dll` 封装 libbluray 与 BD-J 运行时（随包 Temurin 17 + libbluray j2se/awt jars）。/ `CBDNavigator` owns the libbluray session across graph rebuilds; `BDNavReader` is a virtual BD-TS source feeding `MpegSplitter` with clip info; `BDMenuSubPic` composites HDMV/BD-J graphics; `FGManager`/`MainFrm` handle graph build, fallback and input routing; `bdnav.dll` wraps libbluray and the bundled BD-J runtime.

**不重建播放链路 / Keeping the graph alive**：
- 静音填充：片头无音轨而菜单有音轨时，按真实格式合成静音包填补空窗，避免因新增音频连接而重建；seek/盘内跳转时恢复真实音频类型。/ Silent fill bridges a no-audio-track intro, avoiding a rebuild; the real type is restored on seek/jump.
- 软切换：片段/音轨切换若目标流能接在现有管脚上，只切换流与解码器输入，不动播放图；片段边界取 `max(视频结尾, 音频结尾)`，同一输入时切换器跳过 flush。/ Soft switching reuses existing pins; clip boundary = `max(video end, audio end)`; the switcher skips flush on an unchanged input.
- 媒体类型跨 flush 存活：格式变化随包传递，若携带该变化的包被 flush 丢弃，会在下一个包上重新挂载，避免解码器用旧格式解码新数据。/ A format change surviving a flush is re-armed on the next packet.
- 按时间戳切轨：切换请求延后到解复用循环中按时间戳执行——新轨领先则旧轨播到新轨首包时间，新轨落后则旧轨先停、新轨丢帧到对齐；杜绝空洞、重叠与释放后使用。/ Timestamp-based switching avoids gaps, overlap and use-after-free.
- 读盘节流：按媒体时间把读取超前量限制在约 2.5 秒，避免导航读太远导致菜单/片头被跳过或按钮提前出现。/ Read-ahead capped at ~2.5 s of media time.

**时钟、时间戳与窗口 / Clock, timestamps and window**：
- `MpcAudioRenderer::NewSegment()` 在从属模式下以当前时钟重新定基准、首包采纳自身时间戳，修复 seek 后音频时钟被虚假跳变污染导致的画面冻结；另有时钟看门狗兜底 seek 后不推进的异常；两者仅导航模式启用。/ `NewSegment()` re-bases on the running clock in slave mode, fixing the post-seek freeze; a clock watchdog covers a stalled clock; both navigation-mode only.
- `BDNavResync()` 重同步路径修正补静音状态；BD-J 静止菜单的读取支持外部中止（`AbortRead`），关闭播放器不再卡死。/ `BDNavResync()` fixes the silence-fill state on resync; BD-J still-menu reads support external abort (`AbortRead`).
- 开盘即按 16:9 预置窗口尺寸；重建前刷黑、屏蔽加载 logo，避免闪出缩小窗口或残留封面。/ Pre-sized to 16:9 on open; the view is painted black and the logo suppressed before a rebuild.
- 诊断日志：`bdnav.log` 5 MB 轮转、保留 3 代，关键事件（格式变化、欠载、队列深度、切换、窗口事件等）字段固定，便于定位问题。/ `bdnav.log` rotates at 5 MB with 3 generations; key events use stable fields for troubleshooting.

---

## 8. 兼容性与已知问题 / Compatibility and Known Issues

- 已在多张 HDMV、BD-J 与 UHD 光盘上实测（片头→菜单格式变化、多段无声片头、长循环菜单背景、BD-J 书签续播、章节/设置页等场景）。/ Tested on a range of HDMV, BD-J and UHD discs covering format-change transitions, long silent intros, looping menu backgrounds, BD-J bookmarks, chapter/setup pages.
- 菜单、片头、正片编码不同时（如 H.264 菜单 + 4K HEVC 正片），切换处仍会停在最后一帧约 1–2 秒（根治需要 H.264↔HEVC 不重建，已立项，见 `docs/P7_VIDEO_INBAND_SWITCH_PLAN.md`）。/ When menu/intro/feature use different codecs, the switch still holds the last frame for ~1–2 s (root fix needs a no-rebuild H.264↔HEVC path, planned — see `docs/P7_VIDEO_INBAND_SWITCH_PLAN.md`).
- BD-J 弹出菜单的"缩小视频窗口"效果不支持，视频仍全屏显示在菜单图形下方。/ The BD-J pop-up's "shrink video" effect is not supported; video stays full-screen beneath the menu.
- 绿色版未注册 MPC Video Renderer 时，其自身属性页可能打不开；播放与 HDR 不受影响。/ In the portable build, MPC Video Renderer's own property page may not open while unregistered; playback and HDR are unaffected.
- 仅在有限光盘上测试过，罕见光盘或特殊菜单脚本可能有未预料的问题；遇到问题请附 `bdnav.log` 反馈。/ Testing covers a limited set of discs; please report issues with `bdnav.log` attached.
- 本项目只做导航与播放衔接，不含任何解密组件；加密光盘需由系统或第三方工具先行解密/挂载。/ This project handles navigation and playback only, with no decryption components; encrypted discs must be decrypted/mounted first by other tools.

---

## 9. 回退、数据与日志 / Fallback, Data and Logs

- 数据目录：绿色版为播放器所在文件夹；安装版为 `%LOCALAPPDATA%\MPC-BE-BDMenu`。/ Data directory: the player's own folder (portable) or `%LOCALAPPDATA%\MPC-BE-BDMenu` (installer).
- 内含：`bdnav.log`/`bdnav.old.log`（日志）、`bdj_storage\`（BD-J 书签与设置）、`bdnav_blocklist.txt`（崩溃保护名单）。/ Contains `bdnav.log`/`bdnav.old.log`, `bdj_storage\`, `bdnav_blocklist.txt`.
- 彻底回退：删除或重命名 `bdnav.dll`，播放器即恢复原版 MPC-BE 行为。/ Full rollback: delete or rename `bdnav.dll` to restore upstream MPC-BE behaviour.

---

## 10. 构建与文档 / Building and Documentation

- 源码分支：`bdmenu-qw`（本分支），上游基线为 MPC-BE 1.9.3。/ Branch `bdmenu-qw`, based on upstream MPC-BE 1.9.3.
- 构建：`repo\build.bat`（MSVC 2022）；`bdnav.dll` 见 `tools\build_bdnav.cmd`；发布打包见 `tools\make_release.cmd`（Inno Setup 6）。/ Build via `repo\build.bat` (MSVC 2022); `bdnav.dll` via `tools\build_bdnav.cmd`; packaging via `tools\make_release.cmd` (Inno Setup 6).
- 文档：`docs\BDMENU_HANDOVER.md`（完整开发记录）、`docs\P1阶段总结与遗留问题分析.md`（缺陷档案与测量数据）、`docs\worklog\`（工作日志）、`docs\RELEASE_NOTES_v1.0.0.md`（版本说明）。/ `docs\BDMENU_HANDOVER.md` (full record), `docs\P1阶段总结与遗留问题分析.md` (defects & measurements), `docs\worklog\`, `docs\RELEASE_NOTES_v1.0.0.md`.

---

## 11. 第三方组件与许可 / Third-party Components and Licenses

本项目以 **GNU GPL v3** 发布（见 `LICENSE.txt`）。随包或随源码使用的开源组件均保留其上游许可：/ Released under **GNU GPL v3** (see `LICENSE.txt`). Bundled/vendored open-source components keep their upstream licenses:

| 组件 / Component | 用途 / Purpose | 许可 / License | 上游 / Upstream |
|---|---|---|---|
| MPC-BE 1.9.3 | 播放器基础 / player base | GPL-3.0 | https://github.com/Aleksoid1978/MPC-BE |
| libbluray 1.5.1 | 蓝光导航与 BD-J 桥接 / navigation & BD-J bridge | LGPL-2.1-or-later | https://code.videolan.org/videolan/libbluray |
| libudfread | UDF/ISO 读取 / image reading | LGPL-2.1-or-later | https://code.videolan.org/videolan/libudfread |
| Eclipse Temurin 17 (OpenJDK) | BD-J 运行时 / BD-J runtime | GPL-2.0 with Classpath Exception | https://adoptium.net |
| FFmpeg | 音视频解码 / decoding | GPL（按上游构建配置）/ as configured upstream | https://ffmpeg.org |
| MPC Video Renderer | 视频渲染（绿色版随包）/ video renderer (bundled) | GPL-3.0 | https://github.com/Aleksoid1978/VideoRenderer |
| Inno Setup 6 | 安装包制作（仅构建时）/ installer builder (build-time) | Inno Setup License | https://jrsoftware.org/isinfo.php |

上游 MPC-BE 自带的其余第三方代码与翻译列表见 `docs\README.md` 与 `Authors.txt`。设计上参考了 mpv 的蓝光导航思路（https://github.com/mpv-player/mpv，GPL-2.0-or-later / LGPL-2.1-or-later），未复制其代码。/ Remaining third-party code and translations shipped with upstream MPC-BE are listed in `docs\README.md` and `Authors.txt`. The Blu-ray navigation design was informed by mpv (GPL-2.0-or-later / LGPL-2.1-or-later); no mpv code was copied.

---

## 12. 致谢与链接 / Credits and Links

- 感谢 [MPC-BE](https://github.com/Aleksoid1978/MPC-BE)（Aleksoid1978 及贡献者）提供播放器基础，[libbluray](https://code.videolan.org/videolan/libbluray)（VideoLAN）提供蓝光导航库，以及 [mpv](https://github.com/mpv-player/mpv) 社区公开的蓝光导航实践。/ Thanks to [MPC-BE](https://github.com/Aleksoid1978/MPC-BE), [libbluray](https://code.videolan.org/videolan/libbluray), and the [mpv](https://github.com/mpv-player/mpv) community.
- 项目主页 / Project home：https://github.com/yoonelAI/MPC-BE（分支 `bdmenu-qw`）
- 问题反馈 / Issues：请附 `bdnav.log`（及 `bdnav.old.log`）、光盘名称与现象描述。/ Please attach `bdnav.log` (and `bdnav.old.log`) with the disc title and a description.
