# MPC-BE BDMenu

**基于 MPC-BE 1.9.3 的蓝光原盘菜单版 · Blu-ray Disc menu edition of MPC-BE 1.9.3**

![License](https://img.shields.io/badge/license-GPL--3.0-blue)
![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011%20x64-lightgrey)
![Version](https://img.shields.io/badge/version-v1.0.0-green)

> 仅用于播放您合法拥有的光盘与镜像。本项目不附带任何光盘内容、密钥或解密组件。
> For playback of discs and images you legally own. This project ships no disc content, keys, or decryption components.

---

## 1. 简介 / Overview

**中文**：MPC-BE BDMenu 是 [MPC-BE](https://github.com/Aleksoid1978/MPC-BE) 1.9.3 的分支版本，为蓝光原盘（ISO、BDMV 文件夹、`index.bdmv`）补上了完整的导航能力：打开光盘时按光盘自己的流程播放——片头、警告、菜单、正片——菜单叠加在视频画面上，可用鼠标与键盘操作。普通（HDMV）菜单与 BD-J（Java）菜单均支持，DVD 菜单沿用 MPC-BE 原生导航；其他格式（MKV、MP4 等）与原版 MPC-BE 行为一致。

**English**: MPC-BE BDMenu is a fork of [MPC-BE](https://github.com/Aleksoid1978/MPC-BE) 1.9.3 that adds full Blu-ray Disc navigation for ISO images, BDMV folders and `index.bdmv`: a disc opens and plays the way it was authored — intro, warnings, menus, feature — with the disc's own menus composited over the video and operable by mouse and keyboard. Both HDMV (declarative) and BD-J (Java) menus are supported; DVD menus keep MPC-BE's native navigation. All other formats (MKV, MP4, …) behave exactly as in upstream MPC-BE.

---

## 2. 功能特性 / Features

### 2.1 蓝光菜单 / Blu-ray menus

**中文**：
- HDMV 菜单：由 libbluray 驱动光盘导航，菜单图形（RLE/调色板）叠加在播放器画面上，鼠标悬停高亮、左键点击，方向键 + 回车亦可。
- BD-J 菜单：随包附带 Java 17 运行环境（Eclipse Temurin，位于 `bdj\` 文件夹），无需系统安装 Java、不修改系统设置；支持 ARGB 菜单叠加、静止/空闲画面重绘、BD-J 鼠标与弹出菜单、数字键与红/绿/黄/蓝四色键。
- 光盘自带的"恢复播放"（书签）可用，书签与 BD-J 设置保存在数据目录的 `bdj_storage`。
- 菜单、片头、正片使用各自原有的播放列表与章节结构；章节标记显示在进度条上。

**English**:
- HDMV menus: navigation is driven by libbluray; menu graphics (RLE/palette) are composited over the player's video, with mouse hover/click as well as arrow keys + Enter.
- BD-J menus: a Java 17 runtime (Eclipse Temurin, in the `bdj\` folder) is bundled, so no system Java installation or system change is needed; ARGB overlay, still/idle repaint, BD-J mouse and pop-up menus, number keys and red/green/yellow/blue colour keys are supported.
- The disc's own resume bookmarks work; bookmarks and BD-J settings are stored in `bdj_storage` under the data directory.
- Menus, intros and features keep their own playlists and chapter structure; chapter marks are shown on the seek bar.

### 2.2 遥控器面板与加载动画 / Remote panel and loading animation

**中文**：
- 遥控器悬浮面板（BD-J 光盘）：底栏 AUD/SUB 旁的圆形按钮开关（蓝色为开）。开启后鼠标在画面上移动即出现，3 秒无操作自动隐藏；包含方向键、确定、弹出菜单、主菜单、红/绿/黄/蓝键；可拖动空白处移动位置，圆形箭头复位到顶部居中，× 关闭。
- BD-J 加载动画：打开 BD-J 光盘后显示旋转光盘与播放器机身，并显示光盘名，直到光盘程序初始化完成。
- 暂停时按光盘按键（确定、弹出菜单、主菜单等）会自动继续播放，与蓝光机一致。

**English**:
- Floating remote panel (BD-J discs): toggled by the round button next to AUD/SUB in the status bar (blue = on). When enabled it appears as soon as the mouse moves over the video and hides after 3 seconds of inactivity. It provides arrow keys, Enter, pop-up menu, top menu and the four colour keys; drag on an empty area to move it, the circular arrow resets it to top-centre, × closes it.
- BD-J loading animation: when a BD-J disc is opened, a spinning disc and player chassis with the disc title are shown until the disc's Java application has initialised.
- Pressing a disc key (Enter, pop-up menu, top menu, …) while paused resumes playback automatically, as on a hardware player.

### 2.3 播放体验 / Playback experience

**中文**：
- **不重建播放链路**：片头（无声）→ 菜单（有声）、运行中切换音轨/字幕都不再销毁并重建 DirectShow 播放图，切换连续、不卡顿；只有编码真正不兼容时（如 H.264 菜单 ↔ HEVC 正片）才重建。
- **按时间戳切轨**：运行中切换音轨延迟到解复用循环的安全点、按时间戳对齐执行，不再出现切换空洞、切换闪退或切换后立即拖动进度条导致长时间无声。
- **读盘节流**：读盘只领先播放约 2.5 秒，光盘菜单响应及时，警告片与片头完整播放；章节与进度条跟随实际播放数据。
- **音轨/字幕双向同步**：在光盘菜单里切换，播放器随之切换；在播放器里（右键菜单、快捷键）切换，也会同步回光盘，菜单选中项保持一致。
- **章节**：蓝光正片播放中（菜单未显示、按键未交给光盘时）←/→ 为上一章/下一章，标题无章节时仍为 5 秒快进/快退；PgUp/PgDn 始终为上一章/下一章；普通文件（MKV/MP4 等）←/→ 始终为 5 秒快进/快退。
- **进度条与章节标记**：显示当前播放列表的时长与位置，可点击/拖动；光盘自带的临时时间轴画面不再覆盖进度条；菜单画面中不显示进度条。
- **窗口过渡**：开盘时先按 16:9 预置窗口尺寸，编码不兼容触发重建时不再闪出缩小窗口或残留封面。
- **HDR**：绿色版随包 MPC Video Renderer（`Filters\MpcVideoRenderer64.ax`），未注册时也可直接加载，全新绿色版默认即可 HDR 输出。

**English**:
- **No graph rebuild**: the intro (silent) → menu (with audio) transition and live audio/subtitle switching no longer tear down and rebuild the DirectShow graph, so transitions are continuous. The graph is rebuilt only when the format is genuinely incompatible (e.g. H.264 menu ↔ HEVC feature).
- **Timestamp-based track switching**: a live audio track switch is deferred to a safe point in the demux loop and applied at a timestamp, eliminating the switching gap, the switch-time crash, and the long silence that occurred when seeking right after a switch.
- **Read-ahead throttle**: the reader stays only about 2.5 s ahead of playback, so menus react promptly and warnings/intros play in full; chapters and the seek bar follow the data actually being played.
- **Two-way audio/subtitle sync**: changing a track in the disc menu switches the player, and changing it in the player (context menu, hotkeys) is reflected back to the disc menu.
- **Chapters**: during Blu-ray feature playback (menu not shown and keys not captured by the disc), ←/→ go to the previous/next chapter, or fall back to 5-second seek when the title has no chapters; PgUp/PgDn always go to the previous/next chapter; in regular files (MKV/MP4, …) ←/→ are always 5-second seek.
- **Seek bar and chapter marks**: shows the duration and position of the current playlist, clickable and draggable; the disc's own transient timeline overlay no longer hides it; hidden while a menu is on screen.
- **Window transition**: the window is pre-sized to 16:9 when a disc opens, so a format-triggered rebuild no longer flashes a shrunken window or a leftover cover.
- **HDR**: the portable build bundles MPC Video Renderer (`Filters\MpcVideoRenderer64.ax`) and loads it even when it is not registered, so a fresh portable install outputs HDR by default.

### 2.4 自动回退与稳定性 / Fallback and reliability

**中文**：
- 以下情况自动回退为原版 MPC-BE 直接播放正片（无菜单）：光盘加密、没有菜单、libbluray 无法打开、BD-J 盘缺少 `bdj` 文件夹或 Java 无法启动、导航模式建图失败、开始播放后 20 秒内读盘失败。
- 崩溃保护：某张盘上次导致播放器异常退出时，以后该盘按原版方式播放；删除数据目录中的 `bdnav_blocklist.txt` 可恢复菜单。
- 日志：`bdnav.log` 常开，单文件超过 5 MB 轮转，最多保留 3 代；数据目录中新建空文件 `bdnav_debug.txt` 可开启详细调试日志。

**English**:
- Automatic fallback to plain MPC-BE feature playback (no menus) when: the disc is encrypted, has no menu, libbluray cannot open it, a BD-J disc lacks the `bdj` folder or Java fails to start, the navigation graph cannot be built, or reading fails within 20 s of playback start.
- Crash protection: if a disc previously made the player exit abnormally, that disc is played the plain way afterwards; delete `bdnav_blocklist.txt` in the data directory to re-enable menus for it.
- Logging: `bdnav.log` is always on, rotates at 5 MB and keeps up to 3 generations; create an empty `bdnav_debug.txt` in the data directory to enable verbose debug logging.

### 2.5 绿色版与安装版 / Portable and installer

**中文**：
- **绿色版**（`*-portable.zip`）：解压即用，读写同目录的 `mpc-be64.ini`，不写注册表；随包 `bdj\`（Java 17 + libbluray jars）与 `Filters\MpcVideoRenderer64.ax`。
- **安装版**（`*-setup.exe`）：Inno Setup 安装包，与 MPC-BE 原版 x64 使用同一 AppId 与安装目录，可覆盖升级原版；随包安装 `bdnav.dll`、`bdj\`、`BDMenu-README.txt`。
- 发布包命名：`MPC-BE-BDMenu-v<版本>-windows-x64-portable.zip` 与 `MPC-BE-BDMenu-v<版本>-windows-x64-setup.exe`，版本号自 `v1.0.0` 起。

**English**:
- **Portable** (`*-portable.zip`): unzip and run; reads and writes `mpc-be64.ini` next to the executable and does not touch the registry; ships `bdj\` (Java 17 + libbluray jars) and `Filters\MpcVideoRenderer64.ax`.
- **Installer** (`*-setup.exe`): Inno Setup package that shares the same AppId and install directory as upstream MPC-BE x64 and can upgrade it in place; installs `bdnav.dll`, `bdj\` and `BDMenu-README.txt`.
- Asset naming: `MPC-BE-BDMenu-v<version>-windows-x64-portable.zip` and `MPC-BE-BDMenu-v<version>-windows-x64-setup.exe`; product versioning starts at `v1.0.0`.

---

## 3. 截图 / Screenshots

### 3.1 HDMV 菜单：光盘自带视频背景与文本按钮 / HDMV menu: disc-authored video background and text buttons

![HDMV menu — Last Tango in Paris](docs/images/hdmv-menu-last-tango.png)

**中文**：《巴黎最后的探戈》(1972) 的 HDMV 菜单。光盘以视频画面作背景，按钮（PLAY FILM / SUBTITLES / REEL 1–7）由光盘的导航指令绘制，播放器将其叠加在画面上，鼠标可悬停高亮并点击，也可用方向键移动、回车确认。

**English**: The HDMV menu of *Last Tango in Paris* (1972). The disc plays a video background while its navigation commands draw the buttons (PLAY FILM / SUBTITLES / REEL 1–7); the player composites them over the picture. Buttons can be hovered and clicked with the mouse, or selected with the arrow keys and Enter.

### 3.2 BD-J 加载动画 / BD-J loading animation

![BD-J loading animation — Poor Things](docs/images/bdj-loading-poor-things.png)

**中文**：打开 BD-J 光盘后，播放器先显示自绘的加载动画：旋转的蓝光光盘、播放器机身与光盘名称。此时光盘的 Java 程序正在初始化（通常数秒），初始化完成后自动进入光盘自己的画面。

**English**: When a BD-J disc is opened, the player shows its own loading animation — a spinning Blu-ray disc, a player chassis and the disc title — while the disc's Java application initialises (typically a few seconds) before handing over to the disc's own video.

### 3.3 BD-J 主菜单与遥控器面板（含光盘书签对话框） / BD-J main menu with remote panel (and the disc's own resume prompt)

![BD-J menu with remote panel — Poor Things](docs/images/bdj-menu-remote-poor-things.png)

**中文**：《可怜的东西》的 BD-J 主菜单。画面中央的"THIS FILM HAS BEEN VIEWED BEFORE. WOULD YOU LIKE TO CONTINUE WHERE YOU LEFT OFF? YES / NO"是光盘自己的书签续播对话框，由播放器把 BD-J 图形叠加在视频上渲染。顶部悬浮的是播放器提供的遥控器面板：方向键、确定、弹出菜单、主菜单、红/绿/黄/蓝四色键、位置复位与关闭；鼠标移动时出现，3 秒无操作自动隐藏。

**English**: The BD-J main menu of *Poor Things*. The dialog in the centre ("THIS FILM HAS BEEN VIEWED BEFORE. WOULD YOU LIKE TO CONTINUE WHERE YOU LEFT OFF? YES / NO") is the disc's own bookmark prompt, rendered by the player as an ARGB overlay over the video. The bar at the top is the player's remote-control panel: arrow keys, Enter, pop-up menu, top menu, red/green/yellow/blue keys, position reset and close. It appears on mouse movement and hides after 3 s of inactivity.

### 3.4 BD-J 主菜单（《奥德赛》） / BD-J main menu (*The Odyssey*)

![BD-J menu with remote panel — The Odyssey](docs/images/bdj-menu-remote-odyssey.png)

**中文**：《奥德赛》的 BD-J 菜单，光盘自己的 RESUME MOVIE / MENU 按钮叠加在动态背景上，顶部为遥控器面板。BD-J 菜单多为遥控器设计，通常不支持鼠标悬停，请用方向键或遥控器面板操作。

**English**: The BD-J menu of *The Odyssey*: the disc's RESUME MOVIE / MENU buttons over a moving background, with the remote panel at the top. BD-J menus are designed for a remote control and usually do not support mouse hover — use the arrow keys or the remote panel.

### 3.5 BD-J 章节页 / BD-J chapters page

![BD-J chapters — The Odyssey](docs/images/bdj-chapters-odyssey.png)

**中文**：《奥德赛》的章节页：光盘以缩略图 + 分段（1–4、5–8、9–12、13–16、17–20）呈现章节，方向键移动选中项、回车确认。进入正片后，播放器进度条上同样显示章节标记。

**English**: The chapters page of *The Odyssey*: the disc presents thumbnails and chapter groups (1–4, 5–8, 9–12, 13–16, 17–20); navigate with the arrow keys and confirm with Enter. Once the feature is playing, the player's own seek bar shows the chapter marks as well.

### 3.6 BD-J 设置页：音轨选择 / BD-J setup page: audio track selection

![BD-J setup / audio — The Odyssey](docs/images/bdj-setup-audio-odyssey.png)

**中文**：《奥德赛》的设置 → 音频页，当前选中 ENGLISH 5.1 DTS-HD。在光盘菜单里切换音轨，播放器同步切换；在播放器里切换，也会同步回光盘，菜单高亮保持一致。

**English**: The SETUP → AUDIO page of *The Odyssey*, with ENGLISH 5.1 DTS-HD selected. Choosing a track in the disc menu switches the player, and switching in the player is reflected back so the highlighted item in the disc menu stays in sync.

### 3.7 弹出菜单 / Pop-up menu

![BD-J pop-up menu — The Odyssey](docs/images/bdj-popup-menu-odyssey.png)

**中文**：《奥德赛》正片播放中按 Ctrl+M（或遥控器面板的"弹出菜单"）调出的弹出菜单：左上角为缩小的视频窗，背景为光盘绘制的弹出菜单画面（MAIN MENU / CHAPTERS / SETUP / RETURN TO MOVIE）。关闭弹出菜单即回到正片，字幕在弹出菜单期间不消失。

**English**: The pop-up menu of *The Odyssey* opened with Ctrl+M (or the remote panel's pop-up button) during feature playback: the video shrinks to the upper-left corner while the disc's pop-up graphics (MAIN MENU / CHAPTERS / SETUP / RETURN TO MOVIE) are drawn over a dimmed background. Closing the pop-up returns to the feature; subtitles stay visible while it is open.

---

## 4. 下载与安装 / Download and Installation

**中文**：请从本仓库的 [Releases](https://github.com/yoonelAI/MPC-BE/releases) 页面下载最新版本。

| 资产 / Asset | 说明 / Description |
|---|---|
| `MPC-BE-BDMenu-v1.0.0-windows-x64-portable.zip` | 绿色版：解压到任意目录运行 `mpc-be64.exe`。设置写入同目录 `mpc-be64.ini`，不写注册表。 |
| `MPC-BE-BDMenu-v1.0.0-windows-x64-setup.exe` | 安装版：Inno Setup 安装包，与 MPC-BE 原版 x64 同 AppId，可覆盖安装/升级。 |

**系统要求**：Windows 10 或 Windows 11，64 位（x64）；支持 SSE2 的 CPU；支持 DirectX 9.0c（PS 3.0）的显卡。BD-J 光盘需要随包的 `bdj\` 文件夹（两个版本均已包含）。

**English**: Download the latest version from the [Releases](https://github.com/yoonelAI/MPC-BE/releases) page of this repository.

| Asset | Description |
|---|---|
| `MPC-BE-BDMenu-v1.0.0-windows-x64-portable.zip` | Portable: unzip anywhere and run `mpc-be64.exe`. Settings go to `mpc-be64.ini` next to it; the registry is not touched. |
| `MPC-BE-BDMenu-v1.0.0-windows-x64-setup.exe` | Installer: Inno Setup package sharing the AppId of upstream MPC-BE x64; installs over or upgrades it. |

**System requirements**: Windows 10 or Windows 11, 64-bit (x64); SSE2-capable CPU; DirectX 9.0c (PS 3.0) capable GPU. BD-J discs require the bundled `bdj\` folder (included in both packages).

---

## 5. 快速上手 / Quick Start

| 操作 / Action | 按键 / Input | 说明 / Notes |
|---|---|---|
| 移动选中项 / Move selection | 方向键、鼠标悬停 / Arrow keys, mouse hover | HDMV 菜单支持鼠标悬停高亮 / HDMV menus highlight on hover |
| 确认 / Confirm | 回车、鼠标左键 / Enter, left click | BD-J 菜单通常只认方向键 + 回车 / BD-J menus usually need arrows + Enter |
| 数字键 / Number keys | 0–9 | 交给光盘处理 / Passed to the disc |
| 四色键 / Colour keys | F1–F4 | 红/绿/黄/蓝，等同遥控器 / Red/green/yellow/blue remote keys |
| 弹出菜单 / Pop-up menu | Ctrl+M | 没有弹出菜单的盘回到主菜单 / Falls back to top menu if none |
| 主菜单 / Top menu | Home | 右键 导航 → 标题菜单/根菜单 亦可 / Also via right-click Navigation |
| 上一章 / 下一章 / Prev / next chapter | PgUp / PgDn；蓝光正片中 ← / → | 普通文件 ←/→ 仍为 5 秒快进快退 / In regular files ←/→ stay 5 s seek |
| 遥控器面板 / Remote panel | 底栏圆形按钮 / Round button in status bar | 仅 BD-J 盘 / BD-J discs only |
| 暂停时操作光盘键 / Disc key while paused | 回车、Ctrl+M、Home | 自动继续播放 / Resumes playback automatically |

**中文**：右键菜单的 导航 → 章节 可直接选择章节；进度条可点击/拖动；`AUD` / `SUB` 按钮切换音轨/字幕并与光盘同步。

**English**: Right-click → Navigation → Chapters jumps directly to a chapter; the seek bar is clickable and draggable; the `AUD` / `SUB` buttons switch audio/subtitles in sync with the disc.

---

## 6. 默认设置与配置 / Defaults and Configuration

**中文**：本分支只改了少量默认值，均通过 `BDMenuDefaults` 一次性迁移写入（不会覆盖用户之后的手动修改）：

| 项 / Item | 默认值 / Default | 说明 / Notes |
|---|---|---|
| 查看 → 信息栏 / View → Info bar | 关 / Off | 保持画面干净 / Keeps the picture clean |
| 选项 → 播放器 → 界面 → 显示章节标记 / Show chapter marks | 开 / On | 进度条显示章节标记 / Chapter marks on the seek bar |
| 播放 → 音频渲染器 / Audio renderer | MPC Audio Renderer | 引擎默认值；改用 DirectSound 会复现进菜单卡顿 / Engine default; DirectSound reintroduces menu stutter |
| 左右键（仅蓝光正片）/ Arrow keys (Blu-ray feature only) | 上一章/下一章 / Prev/next chapter | 导航播放中生效，不修改全局键位；普通文件仍为 5 秒快进快退 / Applies during navigation playback only; no global key rebinding |
| 视频渲染器（绿色版）/ Video renderer (portable) | MPC Video Renderer（随包）/ bundled | 未注册时直接加载 `Filters\MpcVideoRenderer64.ax`，保证 HDR / Loaded directly if unregistered, keeping HDR |
| 设置存储（绿色版）/ Settings storage (portable) | 同目录 `mpc-be64.ini` | 不写注册表 / No registry writes |

**English**: This fork changes only a few defaults, applied once through the `BDMenuDefaults` migration (later manual changes by the user are never overwritten):

| Item | Default | Notes |
|---|---|---|
| View → Info bar | Off | Keeps the picture clean |
| Options → Player → Interface → Show chapter marks | On | Chapter marks on the seek bar |
| Play → Audio renderer | MPC Audio Renderer | Engine default; switching back to DirectSound reintroduces menu stutter |
| Left/right arrows (Blu-ray feature only) | Prev/next chapter | Active during navigation playback; global bindings are not changed, regular files keep 5 s seek |
| Video renderer (portable) | MPC Video Renderer (bundled) | Loaded from `Filters\MpcVideoRenderer64.ax` even if unregistered, keeping HDR |
| Settings storage (portable) | `mpc-be64.ini` beside the exe | No registry writes |

---

## 7. 技术方案 / Technical Design

**中文**：本节只列要点，完整设计、实测数据与缺陷档案见 [`docs/BDMENU_HANDOVER.md`](docs/BDMENU_HANDOVER.md) 与 [`docs/P1阶段总结与遗留问题分析.md`](docs/P1阶段总结与遗留问题分析.md)。

**English**: This section is a summary only; full design notes, measurements and defect records are in [`docs/BDMENU_HANDOVER.md`](docs/BDMENU_HANDOVER.md) and [`docs/P1阶段总结与遗留问题分析.md`](docs/P1阶段总结与遗留问题分析.md).

### 7.1 架构 / Architecture

**中文**：`CBDNavigator` 持有跨播放图重建保留的 libbluray 会话；`BDNavReader` 作为虚拟 BD-TS 源滤镜向 `MpegSplitter` 供流并携带 clip 信息；`BDMenuSubPic` 负责 HDMV/BD-J 图形叠加；`FGManager` 与 `MainFrm` 管理导航模式下的建图、回退与输入分发；`bdnav.dll` 封装 libbluray 与 BD-J 运行时（随包 Temurin 17 + libbluray j2se/awt jars）。

**English**: `CBDNavigator` owns the libbluray session, which survives playback-graph rebuilds; `BDNavReader` is a virtual BD-TS source filter feeding `MpegSplitter` together with clip information; `BDMenuSubPic` composites HDMV/BD-J graphics; `FGManager` and `MainFrm` handle graph construction, fallback and input routing in navigation mode; `bdnav.dll` wraps libbluray and the BD-J runtime (bundled Temurin 17 + libbluray j2se/awt jars).

### 7.2 不重建播放链路 / Keeping the graph alive

**中文**：
- **静音填充**：片头没有音轨而菜单有音轨时，按真实音频格式合成静音包填补空窗，避免为新增音频连接而重建；seek/盘内跳转时恢复真实音频类型。
- **软切换**：片段切换/音轨切换若目标流能落在现有管脚上，就不动播放图，只切换流与解码器输入；片段边界取 `max(视频结尾, 音频结尾)`，同一输入时切换器跳过 flush。
- **媒体类型跨 flush**：格式变化随包传递，若带格式的包被 flush 清掉，会在下一个包上重新挂接，避免解码器按旧格式解码。
- **按时间戳切轨**：实时切轨请求在解复用循环中延迟执行，新轨超前则旧轨送到新轨首包时间再切，新轨滞后则旧轨停、新轨丢到旧轨末尾，杜绝空洞、重叠与释放后使用。
- **读盘节流**：按媒体时间把读取超前量限制在约 2.5 秒，避免导航已读太远导致菜单/片头被跳过或按钮提前出现。

**English**:
- **Silent fill**: when an intro has no audio track but the menu does, silent packets in the real audio format are synthesised to bridge the gap, avoiding a rebuild just to add an audio connection; the real audio type is restored on seek/disc jump.
- **Soft switching**: when a clip or track change can use the existing pins, the graph is left alone and only the stream/decoder input is switched; clip boundaries use `max(video end, audio end)` and the switcher skips flushing when the input is unchanged.
- **Media type across flush**: a format change travels with a packet; if the packet carrying it is discarded by a flush, the change is re-armed on the next packet so the decoder never decodes new data with the old format.
- **Timestamp-based switching**: a live track-switch request is applied later in the demux loop — if the new track leads, the old track keeps playing until the new track's first packet time; if it lags, the old track stops and the new track is dropped until after the old track's end. No gap, no overlap, no use-after-free.
- **Read-ahead throttle**: read-ahead is bounded to about 2.5 s of media time so navigation never runs far ahead of playback (which would skip intros or reveal menu buttons early).

### 7.3 时钟、时间戳与窗口 / Clock, timestamps and window

**中文**：
- `MpcAudioRenderer::NewSegment()` 在从属模式下以当前时钟重基准，首包采纳自身时间戳，修复 seek 后音频时钟被虚假跳变污染导致的画面冻结；时钟看门狗兜底 seek 后不推进的异常；两项均只在导航模式启用。
- 修正 `BDNavResync()` 重同步路径的补静音状态；BD-J 静止菜单读取支持外部中止（`AbortRead`），关闭播放器不再卡死。
- 开盘时按 16:9 预置窗口尺寸；重建前刷黑、屏蔽加载 logo，避免闪出小窗口或残留封面。
- 诊断日志：`bdnav.log` 5 MB 轮转保留 3 代，关键事件（格式变化、欠载、队列深度、切换、窗口等）有固定字段，便于问题定位。

**English**:
- `MpcAudioRenderer::NewSegment()` re-bases on the running clock in slave mode and lets the first packet adopt its own timestamp, fixing the post-seek freeze caused by a polluted audio clock; a clock watchdog covers a clock that fails to advance after a seek; both are enabled only in navigation mode.
- The silent-fill state is reset on the `BDNavResync()` path; BD-J still-menu reads can be aborted from outside (`AbortRead`), so closing the player no longer hangs.
- The window is pre-sized to 16:9 when a disc opens; before a rebuild the view is painted black and the loading logo suppressed, so no shrunken window or leftover cover flashes.
- Diagnostics: `bdnav.log` rotates at 5 MB with 3 generations; key events (format changes, underruns, queue depth, switches, window events, …) use stable fields for troubleshooting.

---

## 8. 兼容性与已知问题 / Compatibility and Known Issues

**中文**：
- 已在多张 HDMV、BD-J 与 UHD 光盘上实测（包括片头→菜单格式变化、多段无声片头、菜单背景为长循环视频、BD-J 书签续播、章节/设置页等场景）。
- 菜单、片头、正片编码不同（如 H.264 菜单 + 4K HEVC 正片）时，切换处仍会停在最后一帧约 1–2 秒（根治需要 H.264↔HEVC 不重建，列入后续版本）。
- BD-J 弹出菜单里的"缩小视频窗"不支持，视频仍全屏显示在菜单图形下方。
- 绿色版未注册 MPC Video Renderer 时，它自己的属性页可能打不开；播放与 HDR 不受影响。
- 仅在有限光盘上测试，冷门盘或特殊菜单脚本可能出现未预料的问题；遇到问题请附 `bdnav.log` 反馈。
- 本项目只做导航与播放衔接，不含任何解密组件；加密光盘需由系统/第三方工具先行解密或挂载。

**English**:
- Tested on a range of HDMV, BD-J and UHD discs (intro→menu format changes, multi-part silent intros, long looping menu backgrounds, BD-J resume bookmarks, chapter/setup pages, …).
- When menu, intro and feature use different codecs (e.g. H.264 menu + 4K HEVC feature), the switch still holds the last frame for about 1–2 s (a full fix needs a no-rebuild H.264↔HEVC path, planned for a later release).
- The BD-J pop-up "shrink video window" is not supported; the video stays full-screen beneath the menu graphics.
- In the portable build, MPC Video Renderer's own property page may not open while it is unregistered; playback and HDR are unaffected.
- Testing covers a limited set of discs; unusual discs or menu scripts may still misbehave — please report with `bdnav.log`.
- This project only handles navigation and playback integration and includes no decryption components; encrypted discs must be decrypted or mounted by the system or third-party tools first.

---

## 9. 回退、数据与日志 / Fallback, Data and Logs

**中文**：
- 数据目录：绿色版为播放器所在文件夹；安装版为 `%LOCALAPPDATA%\MPC-BE-BDMenu`。
- 其中包含：`bdnav.log` / `bdnav.old.log`（日志）、`bdj_storage\`（BD-J 书签与设置）、`bdnav_blocklist.txt`（崩溃保护名单）。
- 彻底回退：删除或改名 `bdnav.dll`，播放器即恢复原版 MPC-BE 行为。

**English**:
- Data directory: the player's own folder for the portable build; `%LOCALAPPDATA%\MPC-BE-BDMenu` for the installer build.
- It contains `bdnav.log` / `bdnav.old.log` (logs), `bdj_storage\` (BD-J bookmarks and settings) and `bdnav_blocklist.txt` (crash-protection list).
- Full rollback: delete or rename `bdnav.dll` and the player behaves like upstream MPC-BE.

---

## 10. 构建与文档 / Building and Documentation

**中文**：
- 源码分支：`bdmenu-qw`（本分支）；上游基线为 MPC-BE 1.9.3。
- 构建：`repo\build.bat`（MSVC 2022）；`bdnav.dll` 见 `tools\build_bdnav.cmd`；发布打包见 `tools\make_release.cmd`（Inno Setup 6）。
- 文档：`docs\BDMENU_HANDOVER.md`（完整开发记录）、`docs\P1阶段总结与遗留问题分析.md`（缺陷档案与测量数据）、`docs\worklog\`（工作日志）、`docs\RELEASE_NOTES_v1.0.0.md`（本版本发布说明）。

**English**:
- Source branch: `bdmenu-qw` (this branch), based on upstream MPC-BE 1.9.3.
- Build: `repo\build.bat` (MSVC 2022); `bdnav.dll` via `tools\build_bdnav.cmd`; packaging via `tools\make_release.cmd` (Inno Setup 6).
- Documentation: `docs\BDMENU_HANDOVER.md` (full development record), `docs\P1阶段总结与遗留问题分析.md` (defect records and measurements), `docs\worklog\` (work logs), `docs\RELEASE_NOTES_v1.0.0.md` (release notes).

---

## 11. 第三方组件与许可 / Third-party Components and Licenses

**中文**：本项目以 **GNU GPL v3** 发布（见 `LICENSE.txt`）。随包或随源码使用的开源组件如下，均保留其上游许可：

| 组件 / Component | 用途 / Purpose | 许可 / License | 上游 / Upstream |
|---|---|---|---|
| MPC-BE 1.9.3 | 播放器基础 / player base | GPL-3.0 | https://github.com/Aleksoid1978/MPC-BE |
| libbluray 1.5.1 | 蓝光导航与 BD-J 桥接 / Blu-ray navigation & BD-J bridge | LGPL-2.1-or-later | https://code.videolan.org/videolan/libbluray |
| libudfread | UDF/ISO 读取 / UDF image reading | LGPL-2.1-or-later | https://code.videolan.org/videolan/libudfread |
| Eclipse Temurin 17 (OpenJDK) | BD-J 运行时 / BD-J runtime（随包 `bdj\jre`） | GPL-2.0 with Classpath Exception | https://adoptium.net |
| FFmpeg | 音视频解码（静态链接于播放器）/ decoding (linked in player) | GPL（按上游构建配置）/ GPL as configured upstream | https://ffmpeg.org |
| MPC Video Renderer | 视频渲染（绿色版随包）/ video renderer (bundled in portable) | GPL-3.0 | https://github.com/Aleksoid1978/VideoRenderer |
| Inno Setup 6 | 安装包制作（仅构建时）/ installer builder (build-time only) | Inno Setup License | https://jrsoftware.org/isinfo.php |

**English**: This project is released under the **GNU GPL v3** (see `LICENSE.txt`). Open-source components used in the packages or source tree keep their upstream licenses:

| Component | Purpose | License | Upstream |
|---|---|---|---|
| MPC-BE 1.9.3 | player base | GPL-3.0 | https://github.com/Aleksoid1978/MPC-BE |
| libbluray 1.5.1 | Blu-ray navigation & BD-J bridge | LGPL-2.1-or-later | https://code.videolan.org/videolan/libbluray |
| libudfread | UDF image reading | LGPL-2.1-or-later | https://code.videolan.org/videolan/libudfread |
| Eclipse Temurin 17 (OpenJDK) | BD-J runtime (bundled `bdj\jre`) | GPL-2.0 with Classpath Exception | https://adoptium.net |
| FFmpeg | decoding (linked in the player) | GPL as configured upstream | https://ffmpeg.org |
| MPC Video Renderer | video renderer (bundled in portable) | GPL-3.0 | https://github.com/Aleksoid1978/VideoRenderer |
| Inno Setup 6 | installer builder (build-time only) | Inno Setup License | https://jrsoftware.org/isinfo.php |

上游 MPC-BE 自带的其余第三方代码与翻译列表见 `docs\README.md` 与 `Authors.txt`。设计上参考了 mpv 的蓝光导航思路（https://github.com/mpv-player/mpv，GPL-2.0-or-later / LGPL-2.1-or-later），未复制其代码。 / The remaining third-party code and translations shipped with upstream MPC-BE are listed in `docs\README.md` and `Authors.txt`. The Blu-ray navigation design was informed by mpv (https://github.com/mpv-player/mpv, GPL-2.0-or-later / LGPL-2.1-or-later); no mpv code was copied.

---

## 12. 致谢与链接 / Credits and Links

**中文**：
- 感谢 [MPC-BE](https://github.com/Aleksoid1978/MPC-BE)（Aleksoid1978 及贡献者）提供播放器基础，感谢 [libbluray](https://code.videolan.org/videolan/libbluray)（VideoLAN）提供蓝光导航库，感谢 [mpv](https://github.com/mpv-player/mpv) 社区公开的蓝光导航实践。
- 项目主页：https://github.com/yoonelAI/MPC-BE（分支 `bdmenu-qw`）
- 问题反馈：请附 `bdnav.log`（及 `bdnav.old.log`）与光盘名称/现象描述。

**English**:
- Thanks to [MPC-BE](https://github.com/Aleksoid1978/MPC-BE) (Aleksoid1978 and contributors) for the player base, to [libbluray](https://code.videolan.org/videolan/libbluray) (VideoLAN) for the Blu-ray navigation library, and to the [mpv](https://github.com/mpv-player/mpv) community for its public Blu-ray navigation practice.
- Project home: https://github.com/yoonelAI/MPC-BE (branch `bdmenu-qw`)
- Issue reports: please attach `bdnav.log` (and `bdnav.old.log`) with the disc title and a description of the problem.
