# MPC-BE BDMenu v1.0.0 — Release Notes / 发布说明

**发布日期 / Release date**: 2026-12-18  
**基线 / Base**: MPC-BE 1.9.3.45 (x64) · libbluray 1.5.1 · Eclipse Temurin 17.0.21.1  
**源码 / Source**: branch `bdmenu-qw`, commit `34271c5`  
**许可 / License**: GNU GPL v3

---

## 1. 概述 / Summary

**中文**：v1.0.0 是 MPC-BE BDMenu 的首个正式版本，汇总了自 MPC-BE 1.9.3 fork 以来（内部迭代 P1.1–P6）的全部产品与技术改动：为蓝光原盘补齐 HDMV 与 BD-J 菜单导航，随包提供 Java 17 与 MPC Video Renderer，实现了片头到菜单、运行中切换音轨/字幕的"不重建播放链路"设计，并修复了十余项影响播放连续性与稳定性的缺陷。

**English**: v1.0.0 is the first public release of MPC-BE BDMenu. It consolidates every product and technical change made since forking MPC-BE 1.9.3 (internal milestones P1.1–P6): full HDMV and BD-J menu navigation for Blu-ray discs, a bundled Java 17 runtime and MPC Video Renderer, the "no graph rebuild" design for intro→menu transitions and live audio/subtitle switching, and fixes for more than a dozen defects affecting playback continuity and stability.

---

## 2. 下载 / Downloads

| 文件 / File | 类型 / Type | 大小 / Size | MD5 |
|---|---|---|---|
| `MPC-BE-BDMenu-v1.0.0-windows-x64-portable.zip` | 绿色版 / Portable | 70,970,973 字节 / bytes (67.7 MiB) | `4b33e14757ce5545daf7f7a10f73ce12` |
| `MPC-BE-BDMenu-v1.0.0-windows-x64-setup.exe` | 安装版 / Installer | 46,303,229 字节 / bytes (44.2 MiB) | `6a4b8f1352dbe6f448f94e0ea664f6b6` |

两个包内的主程序相同：`mpc-be64.exe` MD5 `fbe34e580dfe09d72b085fdcb45e0663`（34,858,496 字节）。  
Both packages ship the same player binary: `mpc-be64.exe`, MD5 `fbe34e580dfe09d72b085fdcb45e0663` (34,858,496 bytes).

**系统要求 / System requirements**：Windows 10 / 11 x64；SSE2 CPU；DirectX 9.0c (PS 3.0) 显卡。BD-J 光盘需要随包的 `bdj\` 目录（两个包均已包含）。  
Windows 10 / 11 x64; SSE2 CPU; DirectX 9.0c (PS 3.0) GPU. BD-J discs require the bundled `bdj\` folder (included in both packages).

---

## 3. 产品层面改动 / Product Changes

### 3.1 蓝光菜单导航 / Blu-ray menu navigation

**中文**：
- 打开蓝光 ISO、BDMV 文件夹或 `index.bdmv` 时，按光盘自身流程播放片头、警告、菜单与正片；菜单叠加在视频上，可用鼠标和键盘操作。
- 支持 **HDMV**（光盘自带图形/文本菜单）与 **BD-J**（Java 菜单）两类蓝光菜单；DVD 菜单使用 MPC-BE 原生导航。
- BD-J 运行时随包附带（Eclipse Temurin 17，`bdj\` 目录），无需系统安装 Java，不修改系统设置。
- 光盘自带的"恢复播放"（书签）可用；BD-J 书签与设置保存在数据目录的 `bdj_storage`。
- 进度条显示当前播放列表时长与位置，可点击/拖动；章节标记显示在进度条上；右键 导航 → 章节 可直接选章节。

**English**:
- Opening a Blu-ray ISO, BDMV folder or `index.bdmv` follows the disc's own flow — intro, warnings, menus, feature — with menus composited over the video and operable by mouse and keyboard.
- Both **HDMV** (declarative graphics/text menus) and **BD-J** (Java) menus are supported; DVD menus use MPC-BE's native navigation.
- The BD-J runtime is bundled (Eclipse Temurin 17 under `bdj\`); no system Java installation or system change is required.
- The disc's own resume bookmarks work; BD-J bookmarks and settings are stored in `bdj_storage` under the data directory.
- The seek bar shows the current playlist's duration and position and is clickable/draggable; chapter marks are shown on it; right-click → Navigation → Chapters jumps directly.

### 3.2 遥控器面板与加载动画 / Remote panel and loading animation

**中文**：
- 新增 BD-J 遥控器悬浮面板：方向键、确定、弹出菜单、主菜单、红/绿/黄/蓝四色键、位置复位、关闭；鼠标移动时出现、3 秒自动隐藏、可拖动，由底栏 AUD/SUB 旁的圆形按钮开关。
- 新增 BD-J 加载动画：开盘后显示旋转光盘、播放器机身与光盘名，替代早期的空心圆环。
- 暂停时按光盘按键自动继续播放。

**English**:
- New floating remote panel for BD-J discs: arrow keys, Enter, pop-up menu, top menu, red/green/yellow/blue keys, position reset and close; shows on mouse movement, hides after 3 s, draggable, toggled by the round button next to AUD/SUB in the status bar.
- New BD-J loading animation: a spinning disc, player chassis and disc title after opening a disc, replacing the early hollow ring.
- Pressing a disc key while paused resumes playback automatically.

### 3.3 播放连续性 / Playback continuity

**中文**：
- **片头（无声）→ 菜单（有声）不再重建播放链路**：早期版本这一步会固定卡顿 4–5 秒；v1.0.0 通过静音填充与软切换保持播放图，切换连续。
- **运行中切换音轨/字幕不重建播放链路**，切换无空洞、不闪退；切换后立即拖动进度条也不会丢声。
- 读盘只领先播放约 2.5 秒，光盘菜单响应及时，警告片与片头完整播放。
- 音轨/字幕与光盘菜单双向同步；弹出菜单期间字幕不消失。
- 片头/菜单/正片编码不同需重建时，窗口先按 16:9 预置、重建前刷黑并屏蔽加载 logo，不再闪出缩小窗口或残留封面。
- 蓝光正片播放中（菜单未显示、按键未交给光盘）←/→ 为上一章/下一章，标题无章节时仍为 5 秒快进/快退；PgUp/PgDn 始终上下章；普通文件 ←/→ 保持 5 秒快进/快退。

**English**:
- **Intro (silent) → menu (with audio) no longer rebuilds the graph**: earlier builds stalled 4–5 s at this point; v1.0.0 keeps the graph alive through silent fill and soft switching, so the transition is continuous.
- **Live audio/subtitle switching no longer rebuilds the graph**, with no gap and no crash; seeking right after a switch no longer loses audio.
- Read-ahead is limited to about 2.5 s of media time, so menus react promptly and warnings/intros play in full.
- Audio/subtitles are in two-way sync with the disc menu; subtitles stay visible while the pop-up menu is open.
- When a rebuild is unavoidable (menu/intro/feature codecs differ), the window is pre-sized to 16:9 and painted black with the loading logo suppressed, so no shrunken window or leftover cover flashes.
- During Blu-ray feature playback (menu hidden, keys not captured by the disc) ←/→ go to the previous/next chapter, falling back to 5 s seek when the title has no chapters; PgUp/PgDn always change chapter; regular files keep 5 s seek on ←/→.

### 3.4 HDR、绿色版与安装版 / HDR, portable and installer

**中文**：
- 绿色版随包 MPC Video Renderer（`Filters\MpcVideoRenderer64.ax`），未注册时直接加载，全新绿色版默认即可 HDR 输出。
- 绿色版读写同目录 `mpc-be64.ini`，不写注册表；安装版与 MPC-BE 原版 x64 同 AppId、同安装目录，可覆盖升级。
- 默认配置：信息栏默认关闭、章节标记默认开启、默认音频渲染器为 MPC Audio Renderer。

**English**:
- The portable build bundles MPC Video Renderer (`Filters\MpcVideoRenderer64.ax`) and loads it even when unregistered, so a fresh portable install outputs HDR by default.
- The portable build reads/writes `mpc-be64.ini` beside the executable and never touches the registry; the installer shares the AppId and install directory of upstream MPC-BE x64 and upgrades it in place.
- Defaults: info bar off, chapter marks on, MPC Audio Renderer as the default audio renderer.

### 3.5 回退与稳定性 / Fallback and reliability

**中文**：
- 自动回退为原版直接播放（无菜单）：加密、无菜单、libbluray 打不开、BD-J 缺 `bdj\` 或 Java 启动失败、导航建图失败、开始播放后 20 秒内读盘失败。
- 崩溃保护：某张盘上次导致异常退出时以后按原版方式播放；删除数据目录 `bdnav_blocklist.txt` 恢复。
- 日志：`bdnav.log` 常开，5 MB 轮转、保留 3 代；数据目录新建 `bdnav_debug.txt` 开启详细日志。

**English**:
- Automatic fallback to plain playback (no menus): encrypted disc, no menu, libbluray cannot open it, BD-J disc missing `bdj\` or Java fails to start, navigation graph build failure, or read failure within 20 s of playback start.
- Crash protection: a disc that previously caused an abnormal exit is played the plain way; delete `bdnav_blocklist.txt` in the data directory to restore menus.
- Logging: `bdnav.log` is always on, rotating at 5 MB with 3 generations; create `bdnav_debug.txt` in the data directory for verbose logging.

---

## 4. 技术层面改动 / Technical Changes

**中文**：

| 方向 / Area | 改动 / Change |
|---|---|
| 导航架构 | `CBDNavigator`（跨重建保留的 libbluray 会话）+ `BDNavReader`（虚拟 BD-TS 源，携带 clip 信息）+ `BDMenuSubPic`（HDMV RLE/调色板与 BD-J ARGB 叠加、脏矩形）+ `bdnav.dll`（libbluray 封装、BD-J 运行时、API v4–v8） |
| 不重建播放链路 | 静音填充（按真实音频格式合成静音包，seek/盘内跳转恢复真实类型）；软切换（同一管脚上换流不重建，片段边界取 `max(视频结尾, 音频结尾)`，同输入跳过 flush）；格式变化随包传递、被 flush 清掉时在下一包重挂 |
| 时间戳切轨 | 实时切轨延迟到解复用循环安全点执行：新轨超前则旧轨送到新轨首包时间，新轨滞后则丢到旧轨末尾；修复切换 UAF、320 ms 空洞与切换后立即 seek 无声 |
| 音频时钟 | `MpcAudioRenderer::NewSegment()` 从属模式以当前时钟重基准、首包采纳自身时间戳（修复 seek 后冻结）；时钟看门狗兜底；两项仅导航模式启用 |
| BD-J 稳定性 | 静止菜单读取支持外部中止（`AbortRead` + `OnStopping`），修复停在菜单关闭时卡死；`ClearAbort()` 在 `Stop()` 末尾清标志；修 flush 死锁、`END_OF_TITLE` 忙循环 |
| 读盘与时机 | 按媒体时间限速 2.5 s；KARA 类自动菜单读取阈值 8 MB → 1 MB（2.62 s → 0.998 s）；章节与进度条跟随实际播放数据 |
| 窗口与画面 | 开盘按 16:9 预置窗口；重建前刷黑；加载 logo 在光盘会话重建期间屏蔽；BD-J 菜单与视频同步显示；光盘自带时间轴画面不再覆盖进度条 |
| 设置与迁移 | `BDMenuDefaults` v1→v4：信息栏关、章节标记开；v3 的全局左右键改绑已撤回，v4 恢复被改动的存储；最终左右键行为仅在导航正片生效 |
| 诊断 | 日志轮转 3 代、`stall check` 500 ms、诊断预算改速率限制、图转储、渲染器诊断仅在导航模式输出 |

**English**:

| Area | Change |
|---|---|
| Navigation architecture | `CBDNavigator` (libbluray session surviving rebuilds) + `BDNavReader` (virtual BD-TS source carrying clip info) + `BDMenuSubPic` (HDMV RLE/palette and BD-J ARGB overlay with dirty rects) + `bdnav.dll` (libbluray wrapper, BD-J runtime, API v4–v8) |
| Keeping the graph alive | Silent fill (synthesised packets in the real audio format; real type restored on seek/disc jump); soft switching (stream change on the same pins, clip boundary `max(video end, audio end)`, same-input flush skipped); format change carried by a packet and re-armed on the next packet if a flush discards it |
| Timestamp track switching | A live switch is applied at a safe point in the demux loop: if the new track leads, the old one plays until the new track's first packet; if it lags, the new one is dropped until after the old track's end. Fixes the switch UAF, the 320 ms gap, and the silence after seeking right after a switch |
| Audio clock | `MpcAudioRenderer::NewSegment()` re-bases on the running clock in slave mode and lets the first packet adopt its own timestamp (fixes the post-seek freeze); clock watchdog as backstop; both navigation-mode only |
| BD-J stability | Still-menu reads can be aborted from outside (`AbortRead` + `OnStopping`), fixing the close hang while a menu is on screen; `ClearAbort()` clears the flag at the end of `Stop()`; fixes the flush deadlock and the `END_OF_TITLE` busy loop |
| Read-ahead and timing | 2.5 s media-time throttle; KARA auto-menu read threshold 8 MB → 1 MB (2.62 s → 0.998 s); chapters and seek bar follow the data being played |
| Window and picture | Window pre-sized to 16:9 at disc open; black before rebuild; loading logo suppressed while the disc session rebuilds; BD-J menu shown in sync with video; disc's own timeline overlay no longer hides the seek bar |
| Settings and migration | `BDMenuDefaults` v1→v4: info bar off, chapter marks on; the v3 global arrow rebinding was withdrawn and v4 restores any store it touched; the final arrow-key behaviour applies only during navigation feature playback |
| Diagnostics | 3-generation log rotation, 500 ms stall check, rate-limited diagnostics, graph dump, renderer diagnostics only in navigation mode |

---

## 5. 缺陷修复清单（自 fork 以来）/ Defect Fixes Since the Fork

| 编号 / ID | 问题 / Issue | 状态 / Status |
|---|---|---|
| P-1 | 纵横四海等无音轨片头"一闪而过"（静音填充空转） / Silent intro skipped (silent-fill idle) | ✅ 修复 / Fixed |
| D-2 | 静音填充误触发 / Silent-fill false trigger | ✅ 修复 / Fixed |
| D-4 | KARA 自动菜单延迟 2.5 s / KARA auto-menu delay 2.5 s | ✅ 修复（0.998 s） / Fixed |
| D-8 | BD-J 静止菜单处关闭播放器卡死 / Hang on close at BD-J still menu | ✅ 修复 / Fixed |
| D-9 | 片头末尾顿音 / Stutter at intro end | ✅ 实测不再出现（用户验收）/ No longer observed in verification |
| D-10 | 正片 seek 后冻结、音画不同步 / Post-seek freeze and A/V desync | ✅ 修复 / Fixed |
| D-11 | 跳转后进度条/章节标记消失 / Seek bar and marks disappear after seek | ✅ 修复 / Fixed |
| D-12① | 切音轨 320 ms 空洞 / 320 ms gap on track switch | ✅ 修复 / Fixed |
| D-12② | 切音轨闪退（释放后使用）/ Crash on track switch (UAF) | ✅ 修复 / Fixed |
| D-12③ | 切音轨后立即 seek 长时间无声 / Long silence after switch + seek | ✅ 修复 / Fixed |
| D-13 | 英雄本色重建时闪出缩小窗口/残留封面 / Shrunken window or leftover cover on rebuild | ✅ 修复 / Fixed |
| C2 | seek 后时钟不推进看门狗 / Clock watchdog for post-seek stall | ✅ 新增 / Added |
| H1–H7 | 左右键仅导航正片跳章节、渲染器诊断仅导航模式、补静音类型恢复、停止→播放清标志、媒体类型跨 flush 重挂、切轨跳过静音包等 / Arrow keys chapter-only in nav feature, nav-only renderer diagnostics, silent-fill type restore, abort flag reset on Stop, media-type re-arm across flush, switch skips silence packets | ✅ 修复 / Fixed |

---

## 6. 默认配置变更 / Default Configuration Changes

**中文**：以下默认值通过 `BDMenuDefaults` 迁移写入一次，不会覆盖用户此后的手动设置；绿色版写入自己的 `mpc-be64.ini`，安装版写入原版 MPC-BE 的注册表位置。

| 配置项 / Setting | 默认值 / Default |
|---|---|
| 查看 → 信息栏 / View → Info bar | 关闭 / Off |
| 显示章节标记 / Show chapter marks | 开启 / On |
| 音频渲染器 / Audio renderer | MPC Audio Renderer |
| 左右键（仅蓝光正片）/ Arrow keys (Blu-ray feature only) | 上一章 / 下一章 / Prev / next chapter |
| 视频渲染器（绿色版）/ Video renderer (portable) | 随包 MPC Video Renderer / Bundled MPC Video Renderer |

**English**: These defaults are written once by the `BDMenuDefaults` migration and never overwrite later manual changes; the portable build writes its own `mpc-be64.ini`, the installer writes the standard MPC-BE registry location.

---

## 7. 随包开源组件与许可 / Bundled Open-source Components and Licenses

**中文**：本项目以 GPL-3.0 发布。随包/随源码使用的组件及其上游许可如下（完整列表见 README）：

| 组件 / Component | 许可 / License | 上游 / Upstream |
|---|---|---|
| MPC-BE 1.9.3 | GPL-3.0 | https://github.com/Aleksoid1978/MPC-BE |
| libbluray 1.5.1 | LGPL-2.1-or-later | https://code.videolan.org/videolan/libbluray |
| libudfread | LGPL-2.1-or-later | https://code.videolan.org/videolan/libudfread |
| Eclipse Temurin 17 (OpenJDK) | GPL-2.0 with Classpath Exception | https://adoptium.net |
| FFmpeg | GPL（按上游构建配置）/ GPL as configured upstream | https://ffmpeg.org |
| MPC Video Renderer | GPL-3.0 | https://github.com/Aleksoid1978/VideoRenderer |

**English**: This project is released under GPL-3.0. Components shipped in the packages or source tree, with their upstream licenses (full list in the README):

| Component | License | Upstream |
|---|---|---|
| MPC-BE 1.9.3 | GPL-3.0 | https://github.com/Aleksoid1978/MPC-BE |
| libbluray 1.5.1 | LGPL-2.1-or-later | https://code.videolan.org/videolan/libbluray |
| libudfread | LGPL-2.1-or-later | https://code.videolan.org/videolan/libudfread |
| Eclipse Temurin 17 (OpenJDK) | GPL-2.0 with Classpath Exception | https://adoptium.net |
| FFmpeg | GPL as configured upstream | https://ffmpeg.org |
| MPC Video Renderer | GPL-3.0 | https://github.com/Aleksoid1978/VideoRenderer |

---

## 8. 已知问题与限制 / Known Issues and Limitations

**中文**：
- 菜单、片头、正片编码不同（如 H.264 菜单 + 4K HEVC 正片）时，切换处仍会停在最后一帧约 1–2 秒；H.264↔HEVC 不重建列入后续版本。
- BD-J 弹出菜单里的"缩小视频窗"不支持（视频仍全屏显示在菜单图形下方）。
- 绿色版未注册 MPC Video Renderer 时其属性页可能打不开；播放与 HDR 不受影响。
- 测试覆盖的光盘数量有限，冷门盘或特殊菜单脚本可能出现未预料问题，请附 `bdnav.log` 反馈。
- 本项目不含解密组件；加密光盘需先由系统或第三方工具解密/挂载。

**English**:
- When menu, intro and feature use different codecs (e.g. H.264 menu + 4K HEVC feature), the switch still holds the last frame for about 1–2 s; a no-rebuild H.264↔HEVC path is planned for a later release.
- The BD-J pop-up "shrink video window" is not supported (video stays full-screen beneath the menu graphics).
- In the portable build, MPC Video Renderer's own property page may not open while unregistered; playback and HDR are unaffected.
- Testing covers a limited number of discs; unusual discs or menu scripts may still misbehave — please report with `bdnav.log`.
- This project includes no decryption components; encrypted discs must be decrypted or mounted by the system or third-party tools first.

---

## 9. 验证记录 / Verification

**中文**：2026-12-18 全盘回归通过：所有测试盘无崩溃、无真实卡死（两段长时间 `NOT ADVANCING` 均对应用户暂停/继续）；正片 ←/→ 跳章节确认；D-13 窗口预置确认（每次重建保持 1641×1047）；H5 媒体类型重挂触发一次且正常；随包 MPCVR 模块路径在图转储中确认。发布包校验：绿色版与安装版内主程序 MD5 均为 `fbe34e58…`，与 `builds\local` 一致；绿色版包内另含 `bdnav.dll`（`46059d50…`）与 `Filters\MpcVideoRenderer64.ax`（`0160ff64…`）。

**English**: Full regression on 2026-12-18 passed: no crashes and no real stalls on any test disc (the two long `NOT ADVANCING` runs both correspond to user pause/resume); ←/→ chapter navigation during feature playback confirmed; D-13 window pre-sizing confirmed (1641×1047 through every rebuild); the H5 media-type re-arm fired once and worked; the bundled MPCVR module path was confirmed in the graph dump. Package verification: the player binary in both packages has MD5 `fbe34e58…`, identical to `builds\local`; the portable package also contains `bdnav.dll` (`46059d50…`) and `Filters\MpcVideoRenderer64.ax` (`0160ff64…`).

---

## 10. 版本号说明 / Versioning Note

**中文**：P1.1–P6 为内部开发里程碑，不对应公开版本；自本版本起产品版本统一为语义化版本号 `v1.0.0`，发布资产统一命名为 `MPC-BE-BDMenu-v<版本>-windows-x64-portable.zip` 与 `MPC-BE-BDMenu-v<版本>-windows-x64-setup.exe`。早期 P 系列包仅作历史留档，不再更新。

**English**: P1.1–P6 were internal development milestones, not public versions. Starting with this release, product versions follow semantic versioning from `v1.0.0`, and release assets are named `MPC-BE-BDMenu-v<version>-windows-x64-portable.zip` and `MPC-BE-BDMenu-v<version>-windows-x64-setup.exe`. Earlier P-series packages are kept for historical reference only and are no longer updated.
