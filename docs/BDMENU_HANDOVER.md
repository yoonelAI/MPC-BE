# MPC-BE BDMenu 项目移交文档

## 2026-12-18 文件整理与归档（P6 已发布）

- P6 发布：`release\MPC-BE.1.9.3-BDMenu-P6.x64-portable.zip`、`release\MPC-BE.1.9.3-BDMenu-P6.x64-setup.exe`；源码提交 `34271c5`（移植工作区 2026-12-06-16-53-46 的修复并入 bdmenu-qw），含 P-1、D-2/D-4、D-8、C2、D-9、D-10、D-11、D-12（按时间戳切轨 + UAF 修复 + H7 静音包保护）、H1~H7、D-13（开盘按 16:9 预置窗口 + 封面清黑/重建刷黑/logo 屏蔽）、绿色版随包 MPC Video Renderer。12-18 全盘回归通过（无崩溃、无真实卡死；正片 ←/→ 跳章节、D-13 预置窗口、H5 re-arm 均已实测确认）。
- 归档到 `docs\worklog\`：工作日志 `2026-12-06.md` ~ `2026-12-10.md`（5 份，原样）；`docs\worklog\evidence\`：D-9 测量与修复前后日志 4 份（`bdnav.d9_before_fix.log` / `bdnav.d9_measure.log` / `bdnav.d9_underrun.log` / `bdnav.d9_gap6ms.log`）、切音轨切换器修复前日志 1 份（`bdnav.pre_switcher_fix.log`）、含 12-09 22:06 切音轨后 25.8 s 无声原始记录（`underrun ended after 25828 ms`）的 `bdnav.old.log`。11 份文件逐文件 MD5 校验通过。
- 旧工作区 `E:\AI\2026-12-06-16-53-46`（7.5 GB）已整体移入回收站：源码已全部移植（33 个改动文件中 32 个与 `34271c5` MD5 一致，唯一差异 `docs\BDMENU_HANDOVER.md` 为本项目较新版本）；`work\repo`、`work\builds`、各备份目录、调试转储、工具脚本一并回收；回收前停止残留的旧构建守护进程（`work\tools\build_agent_v3.cmd` 轮询循环）。
- 本项目其余目录（`backup_20261213_preport`、`tmp`、`src`、`upstream`、`builds` 各阶段、`builds\logs_archive`、`release` 旧版本）按要求保留未动。

## 2026-12-13 01:00 移植：工作区 E:\AI\2026-12-06-16-53-46\work 的修复并入本项目（bdmenu-qw）

- 移植前备份：`backup_20261213_preport\`（28 个源文件 + tools\make_release.cmd 的移植前版本）。本项目这 28 个文件自 12-06 分叉后未改动，整文件覆盖，逐文件 MD5 与工作区一致。`docs\BDMENU_HANDOVER.md` 未覆盖。
- 编译：00:55:02 → 00:57:59 main build_ok，0 error；部署 `builds\local\mpc-be64.exe` MD5 `fbe34e580dfe09d72b085fdcb45e0663`（与 repo\_bin 一致）。另放 `builds\local\Filters\MpcVideoRenderer64.ax`。
- 包含的修复（详情见本项目 `docs\P1阶段总结与遗留问题分析.md`、`docs\P1方案_补静音_设计.md`、`docs\纵横四海片头快进_验证报告.md`；原工作区 `E:\AI\2026-12-06-16-53-46` 已归档，这三份是从那里搬过来的）：
  P-1 无音轨片段补静音（纵横四海片头）；D-2/D-4（KARA 菜单 0.998 s）；D-8 BD-J 静止菜单关闭卡死（AbortRead）；C2 时钟看门狗；D-9 片头顿音（输出固定混音格式、边界取 max、切换器同输入跳过 flush）；D-10 seek 冻结（NewSegment 重基准）；D-11 进度条在光盘 OSD 上保留；D-12 切音轨按时间戳 + UAF 修复 + flush 丢格式补发；H1~H7 隐患修复（←/→ 只在蓝光正片跳章节、渲染器诊断仅导航模式、补静音恢复类型、停止→播放清 D-8 标志等）；D-13 英雄本色重建闪小窗口（开盘先按 16:9 定窗口大小 + 封面清黑/重建刷黑/logo 屏蔽）；绿色版自带 MPC Video Renderer（Filters\ 直接加载，保证 HDR，make_release.cmd 已改）。
- 待做：在本项目 builds\local 跑一次全盘回归；日志轮转为 3 代；H.264↔HEVC 不重建（D-13 治本，另立项）。
- 注意：本项目 builds\local 没有 ini，仍读写 HKCU\Software\MPC-BE，与其他 build 共用设置（快捷键曾因此被改，见工作区 12-09 记录）。


## 可怜的东西新发现两个问题：关闭播放器卡死（已确认根因）+ 片头searchlight处音频单次卡一下（2026-12-07 21:0x，纯日志/代码核对，未写代码）

用户复测背景：之前测可怜的东西菜单交互时从未在"片头→语言选择静止菜单"这一步就直接关闭播放器（都是等进主菜单再关），今天用户因观察到片头尾部声音卡一下而提前在语言菜单处关闭，意外暴露了一个从未被测过的隐藏 bug。今天还重新下载了一份光盘文件（`C:\Users\Vesper Hao Long\Downloads\2023.可怜的东西.Poor Things.iso`）排除文件损坏，本机改造的mpv（模拟蓝光机播放顺序）播该盘片头不卡声音。**两个问题在其他agent的旧版本和我们自己的P4/P5上都能复现**，说明是项目素来就存在的潜藏缺口，与最近P-1/补静音等改动无关。

### 问题A：在"片头后的语言选择"静止菜单处关闭播放器，每次都卡死（已确认根因）

**日志证据**（`builds\local\bdnav.log`，连续3次打开该盘均复现，18:02/18:31/20:56三个会话）：三次都是`event STILL 0 (read 0.0 MB)`（片头开始）→ 约24秒后`event STILL 0 (read 104.9 MB)`紧接`event MENU 1 (read 105.0 MB)`（进入语言选择的无限静止交互菜单，background视频继续播）。第一次会话之后24分钟，下次启动时触发`previous session did not end normally -> menus disabled`（崩溃锁）；第二、第三次会话同样走到进菜单后，日志在某一行`stall check`（视频帧计数还在正常+12/+13增加，并未冻结）之后彻底断掉，**之后整个文件到末尾全是被2026-12-07 00:4x诊断过的那条libbluray库内部裸打直排消息`_update_time_psr(): timestamp before clip start`（无我们自己的时间戳前缀，不记入BDNavLog()，不受详细日志开关控制），没有任何后续结构化日志**——这就是"关闭播放器时卡死"的直接证据，卡住的时机恰好是进菜单之后、用户点关闭那一刻。

**根因已在源码层面找到，且和历史注释对得上**：
- `BDNavReader.cpp::CBDNavStream::Read()`当请求的数据还没被读到时，进入轮询等待：`while (!m_bEndOfStream && !m_bSegmentEnd && m_len < m_SizeComplete && !m_EventComplete.Wait(5));`——**这个循环的唯二退出条件是`m_bEndOfStream`或`m_bSegmentEnd`**，无任何"请求停止/被外部取消"的第三条件。在语言选择这类**无限STILL**场景下，光盘本身永远不会再产生新TS数据（`ReadTS()`只会不断`Sleep(10)`），`m_len`永远不会追上`m_SizeComplete`，这个等待就永远不会自然结束。
- 关闭播放器时，`BaseSplitter.cpp::CBaseSplitterFilter::Stop()`执行`DeliverBeginFlush(); CallWorker(CMD_EXIT); DeliverEndFlush();`——`CallWorker()`是**同步阻塞调用**，会一直等到解复用工作线程回复。但解复用线程此刻正深陷在上述`Read()`的轮询等待中，它自己根本没机会回到`CheckRequest()`去发现CMD_EXIT。`DeliverBeginFlush()`只会把flush信号传给下游pin，**并不会自动让我们这个自定义`Read()`里的等待循环解锁**。于是：主线程等`CallWorker(CMD_EXIT)` → 解复用线程在`Read()`里等数据 → 数据永远不会来（STILL） → 两边互等，整个关闭流程永远走不完。
- 这与P2-2那个已修复的死锁（`TruncateUnread()`里"NOTE: no m_csLock here ... deadlock (P2-2, Poor Things)"那条注释）**是同一家族、但不是同一个闸门**：那次是lock争用导致的死锁，已通过不在`TruncateUnread()`里拿`m_csLock`解决；这次是`Read()`的等待循环根本没有可被外部触发的"请求允许退出"入口，属于同一家族里还没被堵住的另一个洞。之前没测到过这个洞，是因为以前所有测试都是先点按钮/跳转再关，从来没在"背景视频还在跑、但分离器读取线程已在无限STILL里等数据"这个精确状态下点过关闭。

**候选修复方向（仅是思路，未实现、未验证）**：给`CBDNavStream`加一个独立于`m_bEndOfStream`/`m_bSegmentEnd`的"请求停止"原子标志，在`CBaseSplitterFilter::Stop()`调`CallWorker(CMD_EXIT)`之前（或在`DeliverBeginFlush()`那一步）先把它置上，`Read()`的轮询条件里加上这个标志即可立即`return E_FAIL`解锁。注意这个标志需要是全局/跨对象可见的（主线程和解复用线程不是同一个对象调用），且要确认这样提前返回`E_FAIL`不会在正常关闭流程里被误读成异常。**下一轮建议先加诊断日志验证这个因果链，不要直接按这个思路写正式修复**——本项目历史上已多次出过"理论说得通但证据核对后被推翻"，这类涉及线程/锁的问题更不能免检。

### 问题B：片头searchlight最后画面处，音频单次卡一下（每次同一位置），画面不卡

**日志证据**（同一会话，片头→菜单边界处）：`title time 0.0 s, read 105.1 MB`（进入菜单背景片段）的同一时刻，日志打印`splitter: clip change applied in the running graph (0 ms): audio decoder switched to Audio - English, HDMV LPCM, 48.0 kHz, 2.0 chn, 16 bit, 1536 kbit/s (1100); 2 audio / 0 PG streams`——**音频解码器在这一刻从片头的DTS-HD MA 24bit/5.1整个切换成菜单的HDMV LPCM 16bit/2.0**，前后左右的`stall check`都显示视频帧数正常+12/+13无停顿，与用户"画面不卡、声音卡一下"的描述在时间点和表现形式上完全对得上。

**判断**：这是和倩女幽魂/龙虎风云"进菜单后卡一下"同一类问题的镜像——那边是音频图参考时钟（DirectSound）在clip边界做格式切换时拖住了视频渲染节奏，换成MPC Audio Renderer后消失；这边因为2.0ch/16bit和5.1ch/24bit差异极大（不是采样率类微调），切换本身的启动/重连成本被音频渲染器直接听见了（表现为音频而非视频卡一下，因为这次是MPC Audio Renderer、视频渲染节奏不跑图参考时钟本身不受影响）。mpv表现正常是因为它根本没有DirectShow这种"整条图重建换解码器"的开销，其解码器重初始化只是轻量的FFmpeg内部上下文切换（与本项目mpv/PotPlayer架构对比那轮的结论一致）。

**诚实标注：未做 A/B 排除实验（比如暂时把音频渲染器换回系统默认复测是否仍卡，或确认是否和音频渲染器无关），因此这个判断目前是高信心推断，不是已验证结论**。修复价值较低（单次短暂嗝音，非卡死/非冻结），和问题A相比优先级较低。若未来要根治，批量解决方案与 KARA/倩女幽魂类问题共享：不要单盘特修。

### 二次更正（2026-12-07 23:3x，用户直接实测反馈）：D-9 确认是渲染器相关，不是独立于渲染器的纯解码器重连问题

**用户原话**：探照灯片头末尾，画面不卡、声音顿一下，**换成 DirectSound 就消失**，明显是渲染器问题；但换不换渲染器，"进度条"都有问题。

**核实（日志，`MPC-BE-BDMenu\builds\local\bdnav.log`，含S1修复后最新构建）**：
- 22:54:39 会话用 `graph: MPC Audio Renderer`；23:04:30 会话切到 `graph: Default DirectSound Device`（用户实测时切换生效，已核对该行确实出现）。
- 用 DirectSound 的 23:04:53 会话，在同一 searchlight 片头→菜单切换点（`event END_OF_TITLE` → `PLAYLIST 1355 format change`），切换前后的 `stall check` 显示帧数连续 `+12`，**没有** `NOT ADVANCING`——与 MPC Audio Renderer 会话（20:57:24）当时记录的"帧数连续、无停顿"表面上看起来相似，但用户这次是**亲耳听到顿音消失**，这是日志无法反向验证、只能不矛盾的那种证据。
- **本轮之前（15.7节）把 D-9 归类为"与选哪个渲染器无关的纯解码器重连代价"是不完整的**——此前只验证了"mpv 无此现象"，从未真正拿 DirectSound 复测过 D-9，是用一次 mpv 对比就下了"独立于我们两个渲染器"的结论，犯了和历史上"单次测试下结论"同样的错。

**更正后的理解**：D-9（片头格式切换顿音）与 D-3/D-10 本质上是**同一组"把音频渲染器时钟当图参考时钟"问题家族的第三种表现**——MPC Audio Renderer 下解码器重连的短暂空窗被它自己的时钟机制放大成可闻顿音；DirectSound 下同样的重连空窗被其约1秒的预填充缓冲"天然吞掉"，所以听不出来。三者（D-3 卡片头、D-9 顿音、D-10 卡正片）共享同一个根源，只是在不同场景下以不同严重程度（卡住/顿一下/冻结）表现出来。

**用户第二句"换不换进度条都有问题"的核实**：这里指的是**进度条/章节锚点短暂消失再重新出现**这个较轻的现象（15.8.6 节已有 A/B 证据：P5 archived 版本在两个渲染器下都会复现"点进度条后锚点消失数秒再现"），**不是** D-10 那种彻底冻结、`reading has waited for playback` 反复刷屏的严重冻结（该严重冻结目前证据只在 MPC Audio Renderer 下出现）。23:04-23:06 用户用 DirectSound 做的多次 seek 测试里，日志里出现的都是单次、孤立的 `+0 NOT ADVANCING`（下一行立刻恢复推进，不是连续两次+0），按本项目自己定的判定标准（连续两次+0才算真冻结），**这次 DirectSound 测试没有复现 D-10 的严重冻结**，只有"锚点消失重现"这个两边都有、且 15.8 节已判定为"正常重新定位行为、非 bug"的轻微现象。

**结论**：
1. D-9 需要补一次正式的 A/B 对照（MPC Audio Renderer vs DirectSound，同一盘同一位置），而不是停留在"用户单次主观听感"——但用户这次的实测方向明显可信，建议直接把 D-9 的根因判断从"与渲染器无关"改为"与 D-3/D-10 同源，渲染器相关"。
2. "进度条消失重现"（轻微，两边都有，非bug）与"正片 seek 后彻底冻结"（严重，只在 MPC Audio Renderer 下出现）要继续分开记录，不要混为一谈——这正是 15.8.6→15.8.11 节已经做的区分，用户这次的反馈与该区分一致，不是新矛盾。
3. 不建议再单独为 D-9 开一条修复路径——它和 D-3/D-10 共享根因（图参考时钟选型），C1/C2 方案一旦落地，D-9 的顿音大概率会随之消失，应等 C2 验证后一并复测，不要在 C2 之前单独为 D-9 立项。

### 重要更正（2026-12-07 22:1x，用户质疑后核实）：此前"项目素来潜藏、与最近改动无关"的归因有误，真正怀疑方向应是"MPC Audio Renderer切换的副作用"

**用户提出关键质疑**：之前为修倩女幽魂/龙虎风云卡顿，把音频渲染器从系统DirectSound手动切换成了MPC Audio Renderer；用户此前多次测试过可怜的东西，确定没有这个音频卡一下的现象。

**日志逐条核实，质疑成立**：同一份`bdnav.log`里，2026-12-06 21:25测纵横四海时渲染器还是`graph: Default DirectSound Device`；而2026-12-07今天测可怜的东西的三次会话（18:02、18:31、20:56）**全部显示`graph: MPC Audio Renderer`**。渲染器切换发生在这两个时间点之间（与此前记录的"12-06 23点多决定切换"吻合）。**也就是说，本轮暴露问题B的三次测试，全都是在渲染器切换之后做的**，手头完全没有"切换前测可怜的东西"的日志可比对——但用户的记忆就是这个缺失的对照组。

**结论更正**：之前写"在其他agent旧版本和P4/P5上都能复现，说明是项目素来潜藏的缺口"这个归因是误导性的——那几次"复现"测试同样是在渲染器已切换到MPC Audio Renderer的状态下进行的（该设置写在`HKCU\Software\MPC-BE`注册表里，不区分exe版本，所有本机build共享），并不能证明这是老版本本来就有的bug。真正能区分"老毛病"与"渲染器切换副作用"的证据，恰恰是用户记忆中的"切换前测了很多次没卡"。

**机制上也完全说得通**：DirectSound启动/重连需预填充约1秒缓冲区，这个大缓冲天然会把片头→菜单切换瞬间（DTS-HD MA 24bit/5.1 → HDMV LPCM 16bit/2.0）那一下解码器重连开销盖住听不出来；MPC Audio Renderer缓冲区仅约50ms，同样的重连开销直接暴露成可闻嗝音。这与倩女幽魂/龙虎风云那边的方向正好相反（那边大缓冲卡视频，换小缓冲渲染器修好；这边小缓冲把本来被大缓冲盖住的音频重连声暴露出来），但根子是同一个改动——换了缓冲区大小不同的渲染器。

**新判定**：问题B大概率不是"项目素来就有的潜藏缺口"，而是**为修D-3（倩女幽魂/龙虎风云）切换音频渲染器这个改动本身带来的副作用**，只是因为可怜的东西此前从未在切换后被完整测过片头到菜单这一段，才在今天暴露。

**验证方法（待执行，尚未做）**：在设置里把音频渲染器临时切回`Default DirectSound Device`（零代码、可逆），复测可怜的东西片头→语言菜单同一位置，确认嗝音是否消失。若消失，问题B的根因板上钉钉是渲染器切换副作用，需要重新权衡"D-3用MPC Audio Renderer修"这个方案是否要保留、或找别的办法让这类大幅度声道/位深切换在MPC Audio Renderer下也不出声。若复测后依然卡，则说明和渲染器无关，需另找原因。

**问题A（关闭卡死）的结论不受此次更正影响**——那是`Read()`等待循环和`Stop()`同步调用互锁的纯线程/同步问题，与音频渲染器选择无关。

### 回归与影响范围
- 问题A（卡死）的修复需要在`BDNavReader.cpp`/`BaseSplitter.cpp`这两个所有光盘共用的文件里动，属于高风险区，必须回归所有已测盘；且因为是"关闭时"才触发，回归需要每张盘都走一遍"进入主菜单后直接关闭播放器"，这个测试点之前从没被覆盖过，建议以后固化进回归测试清单。
- 问题B（音频卡一下）不单独是Poor Things的问题，凡是片头结尾音频格式与菜单背景音频格式不一致的盘（通道数/位深相差较大时）都可能纯音频卡一下，回归时应留意其他BD-J盘（奥德赛、奥德赛类型）是否也有类似现象。

### 本轮未改任何代码，纯日志+源码比对得出上述结论；两个问题均已在测试盘（Poor Things，前所未测的问题片区）上实测复现3次，前后一致

> 每轮开发后更新本文件（顶部"当前状态"和末尾"开发记录"）。换 agent / 换对话时先读这里。
> 最后更新：2026-12-18 18:35（Asia/Shanghai） 版本 **P6（已发布：已打包、已推送 34271c5）**
> 11-26 01:30 新对话接手：远端最新提交为 f57fe87（仅交接文档）；P2 BD-J 方案草案见 `docs\P2_BDJ_PLAN.md`（待用户批准）。
> 11-26 01:50 用户批准 P2，从 P2-0 验证开始。发现：deps\bdlibs 的静态 bluray.lib 1.5.1 **已含 BD-J 本地代码**（JNI、Java 9+ --patch-module、JAVA_HOME/LIBBLURAY_CP 查找），只缺 jar 和 JRE。
> 新增：`repo\.github\workflows\bdj.yml`（ubuntu 编 libbluray-j2se/awt jar，JDK17/21 两份，发布到 release `bdj-1.5.1`）、`repo\bdmenu\tools\bdjprobe.c`（BD-J 验证工具）、`tools\bdj_deps.cmd`（下载 jar + Temurin JRE 21/17 到 deps\bdj）、`tools\bdj_probe.cmd`（编译并跑 4 组配置，输出 builds\bdjprobe）；代理新增命令 `bdjdeps`、`probe`（改了 build_agent.cmd，需用户重开代理）。
> 11-26 17:50 **P2-0 通过**（推送 873d5fe；deps\bdj 有 jars17/jars21/jre17/jre21）：**Java 17 下 Odyssey BD-J 菜单完整可用**（片头、主菜单、左右键高亮、PLAY 进正片、弹出菜单、回主菜单）；
>   Java 21 失败（VFS 缓存不按需拷 JAR\00001\*.xml → Xlet 启动失败）→ 交付 Java 17。BD-J 菜单不吃鼠标（mouse_select=0）。详见 docs\P2_BDJ_PLAN.md 顶部"P2-0 结果"、截图 docs\P2_0_java17_shots.png。下一步 P2-1（bdnav.dll API v6）。
> 11-26 18:20 用户新要求（**长期有效**）：
>   1. **阶段性版本不再做补丁包**，改为 **安装版（Inno Setup exe，和原版一样写注册表/卸载项/文件关联）+ 绿色版**。安装版基于 `repo\distrib\mpc-be_setup.iss` 修改：
>      加 bdnav.dll、BDMenu-README、（P2 起）bdj\jre17 + jar；版本名带 BDMenu；本机未装 Inno Setup 6（需 ≥6.5.2，打包前让代理装便携版）；
>      distrib\MPC_components\DirectX\x64 为空，打包时从 builds\local 拷 d3dcompiler_47.dll / d3dx9_43.dll。
>      **用户已定：安装版覆盖原版**（沿用原版 AppId {FE09AF6D-...}、目录 C:\Program Files\MPC-BE x64），但**只在绿色版确认完全正常后**才用来替换用户日常的原版。
>   2. **默认设置**：查看→信息栏 默认关；选项→播放器→界面→显示章节标记 默认开。已改 AppSettings.cpp（ResetSettings fChapterMarker=true；LoadSettings 末尾一次性迁移：
>      设置里无 `BDMenuDefaults` 时 nCS 去掉 CS_INFOBAR、ChapterMarker=1、写 BDMenuDefaults=1 —— 原版设置沿用过来也会生效一次）。18:16 main 编译成功，已部署 builds\local（未推送）。
>      注意：builds\local 无 ini → 用注册表 HKCU\Software\MPC-BE，和已安装的原版共用设置。
> 11-26 18:11 新测试盘（bdjprobe，Java 17，agent\probe_discs.txt 列表模式，日志 builds\bdjprobe\log_<名>.txt，截图 artifacts）：
>   - **可怜的东西 Poor Things**（`E:\AI\MPC-BE-BDMenu\2023.可怜的东西.Poor Things.iso`，50GB，UHD，**BD-J**，56 BD-J + 34 HDMV 标题，已解密）：✅ 片头 → BD-J 语言选择菜单（13 种语言，上下键移动）→ 回车 → 主菜单 PLAY/SCENES/SET UP/EXTRAS，键盘可用。
>     注意：语言菜单是**无限静止画面**（连发 STILL_TIME param=0，读取停止）→ P2-1/2 要处理静止：停读、继续泵 VM、保持最后一帧。
>   - **罗宾汉之死 The Death of Robin Hood**（UHD，**HDMV**）：bdjprobe ✅；18:22 **用户用 builds\local 实测正常、鼠标可点** → 用户已删除该 ISO（非 BD-J 不保留）。
> 11-26 18:25 BD-J 鼠标：查证为普遍情况——PowerDVD 对 BD-J 盘同样不能直接用鼠标（官方说明：BD-J 内容不支持鼠标，需用遥控/方向键面板）；libbluray 会把鼠标作为 AWT 事件转给 BD-J，但光盘程序多数不处理；mpv 用同一 libbluray，同样受限。
>   方案保持：BD-J 下鼠标左键=回车，方向键/回车/弹出菜单为主；P2-2 可加"屏幕方向键面板"（类似 PowerDVD）作为可选增强，待用户定。
> 11-26 18:45 **P2-1 完成**（bdnav.dll API v6，dll + exe 已编译部署 builds\local，builds\local\bdj 已放 JRE17 + jar；已推送）：
>   - dll 新接口：`bdnav_open_ex(path, BDNAV_CONFIG*)`（JAVA_HOME/LIBBLURAY_CP 在 dll 的 CRT 和进程环境里设置；预加载 JRE 自带 VC 运行库（系统没有时）；
>     BD-J 持久存储/缓存 = 数据目录\bdj_storage\persist|cache；启动时清 %TEMP%\libbluray-bdj-cache 下 1 小时前的旧缓存）、
>     ARGB 叠加回调（BD-J 菜单画到同一 IG 平面结构）、`BDNAV_PLANE` 加脏矩形 dx0..dy1（unlock 时清零）+ argb_source、
>     `bdnav_read_ex`（flags BDNAV_READ_POS_JUMP = 读取位置不连续）、`bdnav_get_title_kind`、`bdnav_bdj_started`；`bdnav_set_debug(2)` 加 BD-J 日志。
>   - 播放器：BDNavLib 加载新导出（API 版本 6，exe 和 dll 必须一起换）；CBDNavigator::Open 用 open_ex（exe目录\bdj\jre + bdj\libbluray-j2se-1.5.1.jar）；
>     OnNotify 按脏矩形只复制/转换变化区域（m_bPlaneSynced 不同步时整帧）；ReadTS 用 read_ex。**BD-J 盘仍回退原版**（P2-2 才放开），日志会写 Java/BD-J 是否可用。
>   - 验证：新工具 `repo\bdmenu\tools\bdnavtest.c`（通过 bdnav.dll 跑盘，每帧比对"脏矩形增量副本"与整帧）；代理 `dll` 同时编 bdnavtest.exe 到 builds\bdjprobe；
>     `probe` 在 agent\navtest.txt 存在时用 probe_discs.txt 列表跑 bdnavtest（日志 builds\bdjprobe\navlog_<名>.txt）。
>     结果：Odyssey 131 帧 / Poor Things 62 帧 / KARA(HDMV) 3 帧，**增量副本与整帧 0 差异**；Odyssey 增量只复制 17.9 Mpx（整帧需 271.6）。截图 artifacts p2_1_odyssey_dll_v6.png。
>   - 待用户：用 builds\local 复测 KARA / 倩女幽魂（HDMV 回归），确认 P1.4 功能不变。下一步 P2-2：放开 BD-J、静止/IDLE 泵、黑场、按键。
> 11-26 18:54 用户复测 P2-1：**KARA、倩女幽魂正常**（HDMV 无回归）。
>   - 倩女幽魂"标题菜单"= 正片中的**光盘弹出菜单**（透明悬浮、背景电影继续播，日志 user: pop-up menu -> 1 / MENU 1），"根菜单"= Top Menu，**属正确行为**（以前没注意到）。
>   - **输入法 bug**：播放器在前台时输入法显示英文、点别的窗口变回中文。原因：P1.3（11-25 20:00）为修快捷键在主窗口/视频窗口 ImmAssociateContextEx(NULL) 禁用了 IME。
>     18:57 修复（已编译部署 builds\local，未推送）：不再禁用 IME；PreTranslateMessage 遇 VK_PROCESSKEY（Edit/RichEdit/ComboBox 除外）还原真实按键后
>     ImmNotifyIME(NI_COMPOSITIONSTR, CPS_CANCEL) + NI_CLOSECANDIDATE 取消候选。待用户复测：中文输入法下前台仍显示中文，且字母/方向键/空格/PageUp 等快捷键仍有效、不弹候选框。
> 11-26 19:06 **P2-2 第一版**（已编译部署 builds\local，已推送）：BD-J 盘不再回退，进入导航模式（需 exe目录\bdj\jre + jar，缺失或 bdj_handled=0 仍回退）。
>   - 首次取数据等待：BD-J 盘 25 秒（JVM + Xlet 启动，Odyssey 首个播放列表约 5.9 秒才出数据），HDMV 仍 3 秒；日志 "stream: first data after N ms"。
>   - IDLE / STILL_TIME 事件不再算"有事件"→ 读取线程 Sleep(10)，不再空转。
>   - 菜单变化后 80ms 若还没有一帧画出它（静止画面/空闲，没有新视频帧）→ m_pCAP->Paint(false)（TIMER_BDNAV_REPAINT，IsRenderPending）。
>   - BD-J 标题（TITLE 事件 + bdnav_get_title_kind：BDNAV_TITLE_BDJ/INTERACTIVE）：鼠标悬停转发；点击 = 光盘报告命中时 MOUSE_ACTIVATE，否则 ENTER；
>     Ctrl+M 直接发 POPUP 键（BD-J 不发 POPUP 事件）；自动调菜单也用 POPUP；读取位置无事件跳变 → 新时间锚点。
>   - 菜单显示时新增按键：0-9（含小键盘）、F1-F4 = 红绿黄蓝。
>   - 已知限制：BD-J 只画图形不放任何播放列表的菜单（没有视频）→ 25 秒无数据回退原版（需要时再做黑场视频）；BD-J 弹出菜单里的"缩小视频窗"不支持（视频仍全屏，在图形下面）。
>   - 本轮测试开了详细日志：builds\local\bdnav_debug.txt（**测完删除**），旧日志移到 builds\logs_archive\1126_1907_bdnav.log。
> 11-26 19:19 用户测 P2-2 第一版：**Odyssey** 启动约 5 秒；鼠标点击=确定、方向键可操作；字幕有；PageUp/Down、Ctrl+M（弹出菜单 + 画中画小窗，下面按钮可操作）正常；
>   但 PLAY 后 FBI 警告一闪就进正片。**Poor Things** 片头上的语言菜单（从上到下）→ 闪一下（1611→1355 音频 DTS-HD→LPCM 重建图）→ 换背景的语言菜单（带进度条）可选；
>   选语言后 PLAY **卡住**，按暂停**播放器卡死**（被 blocklist 加入，已手动清除）。KARA 正常。
>   19:25 修复（已编译部署，已推送）：
>   - **卡死根因 = 死锁**：CAsyncRequest::Complete 在 Read() 等数据期间持有流的 m_csLock；读取线程遇用户跳转 flush 时 TruncateUnread 也要 m_csLock →
>     BD-J 静止菜单（无数据、分离器在 Read 里等）+ 回车跳转 = 互等。TruncateUnread 改为只用 m_csPacketsLock。
>   - **FBI 一闪**：用户跳转后 3 秒内的格式变化会"立即重建、丢弃旧数据"，但 Odyssey 在 0.2 秒内就读完了 21 秒警告片（00004+00100）→ 被丢。
>     改为按字节判断：跳转后读了 <1MB 就遇到格式变化才立即重建，否则播完再重建（m_flushTotal）。
>   - END_OF_TITLE 连发几百次：不再当"有事件"空转，日志只记第一条。
>   - BD-J 菜单（短播放列表 <10 分钟 + 菜单可见）及 interactive 标题不显示进度条。
>   - 启动 5 秒分析：JVM 0.3 秒、Xlet 1 秒内就绪，之后光盘程序自己等约 4 秒（读 loading 资源）才放第一个播放列表 → 期间没有视频图，画面空白。
>     → 进**已排期待办**：先建"黑场视频图"让光盘的 loading 画面立刻显示（感知启动 ~1 秒）。
> 11-26 19:57 用户测 P2-2 修复版：KARA 正常；**Odyssey** 出现"恢复播放"菜单（=光盘 BD-J 自己的书签，bdj_storage 持久存储生效，非 bug）；标题栏显示"<盘名>.bdnav"；
>   FBI 警告时进度条已是正片（21 章）；Home 后正片背景继续 + 左下角透明按钮，几秒后才回到主菜单。**Poor Things** 语言→（1495 瞄准镜转场=光盘内容）→主菜单，PLAY 后 40 秒无反应，
>   接着显示 5h12m 进度条（=菜单背景循环 00149.mpls 18733 s），再过 73 秒才进正片（播放用户期间拖动的位置）。
>   根因：**读取远超播放**——低码率菜单/警告片被分离器整段吃进（Poor Things 菜单读超前约 70 秒，Odyssey 21 秒警告 0.2 秒读完）；光盘导航（BD-J/HDMV）都按读取位置运作，
>   进度条/章节/标题类型也按读取时刻更新 → 与画面错位，格式变化重建要等旧数据播完。
>   20:07 修复（已编译部署，已推送）：
>   - CBDNavStream 读取线程按**媒体时间限速**：已送出样本时间 - 当前流时间 > 2.5 s 就等（BDNAV_MAXAHEAD），字节上限 3MB 保留。
>   - 章节按播放列表缓存（m_chapterCache），**对应播放列表的数据开始播放时**才换到进度条（GetChapters 按当前锚点；TIMER_STREAMPOSPOLLER 每次调用 BDNavUpdateChapters）。
>   - 时间锚点带标题类型（kMarkInteractive/BDJ/TopMenu）：进度条隐藏按"正在播放的数据"判断；BD-J 菜单 + 超长循环（>4 小时）也隐藏。
>   - 用户跳转（TITLE 事件 flush）后**第一个新播放列表再 flush 一次**（BD-J 在新标题起播前继续读旧播放列表，Odyssey Home 时多读 34MB 正片）→ 该播放列表若需重建则立即重建。
>   - 窗口标题 = 盘名（不再显示 .bdnav）；导航模式不读写播放位置历史（SaveHistory 跳过）。
> 11-26 20:20 用户测读取限速版：**Odyssey 恢复播放可用、FBI 正常、Home 正常**；**Poor Things PLAY 后出现光盘自己的"恢复播放"提示，操作有效**（=BD-J 书签，PLAY 不再卡）；KARA 正常。
>   剩余：标题仍显示 .bdnav（窗口标题来自 m_PlaybackInfo.FileName，不是 m_SessionInfo.Title）；Universal 片头最后约 4 秒被截掉直接进主菜单。
>   截断原因：用户在片头时按了方向键（恢复提示）→ UserAction 标记"用户跳转"（15 秒窗口）→ 片头**自然结束**的 TITLE 0 被当成用户跳转 → flush 丢掉播放中的结尾。
>   20:24 修复（已编译部署）：END_OF_TITLE 之后的跳转视为光盘自然前进，不 flush（m_bNaturalEnd）；方向键不再 UserAction（只有回车/数字/彩色键/菜单/点击/拖动才算）；
>   导航模式 m_PlaybackInfo.FileName = 原 ISO/文件夹名。
> 11-26 20:38 用户测：KARA 正常。Odyssey：无恢复按钮（光盘自己决定，第 4 次打开又出现）、标题变成长文件名（用户要"单纯的名字"）、环球片头上就出现了菜单按钮、
>   片头里按方向键 = MPC 快进 5 秒（日志 user: seek 0/5/10/15）→ 片头被跳/重放、BD-J 提前进主菜单；"恢复→主菜单→PLAY"直接进正片无 FBI（光盘自己直接 TITLE 1，未读警告片，非播放器丢弃）。
>   Poor Things：恢复提示选 No → 正片前又一次探照灯 logo（=正片 00800 自带的片头，播放器未插播别的）；**选字幕后字幕不显示、进度条章节消失、再出现时从头开始**。
>   根因：① MPEG 分离器切字幕/音轨 = 整个图 Stop→Run，导航流时间归零、锚点全失效；② 每次跳转会生成 2–3 个同位置标记（SeekTitle+SEEK 事件+无事件跳变），
>   后到的锚点"同一标题时间、更晚流时间"→ 进度条落后/回跳；③ BD-J 菜单按"读到"时画出，比画面早 ~3 秒（环球片头上出现按钮）。
>   20:46 修复（已编译部署，待测）：
>   - MpegSplitter::Enable：导航模式下（m_pBDNavSource）新 PID 下游能直接接受 → 运行中直接 RenameOutputPin(不重连、不 Stop)；否则仍走原流程。
>   - AddAnchor 去重（同播放列表、同标题时间、6 秒内且小于播放列表长度 → 丢弃）；有跳转事件时不再为"无事件跳变"另加标记（m_bJumpEventPending）。
>   - BD-J 菜单出现闸门：无用户输入时菜单从无到有 → 在读取位置排一个 kMarkMenuShow 标记，等视频播到该处（或 4 秒超时）才显示（PollShowGate，进度轮询里检查）。
>   - BD-J 片头/警告等短播放列表（<10 分钟）里方向键/回车交给光盘（WantsRemoteKeys），不再触发 MPC 快进；正片里仍是快进。
>   - 窗口标题 = 光盘标题（BD 元数据/卷标，如 "The Odyssey"），没有才用文件名。
> 11-26 20:55 用户测：**Odyssey 正常、KARA 正常；Poor Things 字幕有效、进度条正常**，只剩进入正片后章节刻度延迟出现（等第一个时间锚点 ~3 秒）。
>   20:57 修复（已编译部署）：GetChapters 在新图还没有到达任何锚点时，用第一个锚点的播放列表 / 建图时的播放列表（m_segPlaylist）。
>   **P2-2 主体完成**。剩余 P2-3（字幕/音轨双向同步：播放器里切换写回光盘 bd_select_stream）、P2-4（稳定性、打包安装版+绿色版）。
> 11-26 21:17 **P2-3**（已编译部署 builds\local，已推送；dll API **v7**，exe 和 dll 必须一起换）：
>   - 播放器 → 光盘：新导出 `bdnav_select_stream(kind, number, enable)`（bd_select_stream，写 PSR1/PSR2）；CBDNavigator::SelectDiscStream(kind, pid, enable) 按当前播放列表/播放项把 PID 换成流编号。
>     MainFrm::BDNavPollStreams（进度轮询里，每 300ms）：播放器当前音轨 PID / 字幕状态（PID、-1 关、0 外挂字幕）与"双方一致值"（m_nBDNavAudioSynced/SubSynced）不同 → 写回光盘；
>     光盘 → 播放器同步后、BDNavAfterOpen 后更新一致值；重建/打开时置未知（只初始化不写）。外挂字幕不改光盘。光盘拒绝（UO 掩码）时返回 0，日志 "player -> disc ... (no change or not allowed)"。
>   - 菜单叠在字幕上：CBDMenuSubPicProvider 持有当前字幕 provider（SetInner）；Render 先画字幕再把菜单 alpha 混合上去（RenderMenu bBlend，BlendSubpic 预乘/反 alpha）；
>     同步队列分段 = 到字幕下一次变化为止（≤1 秒）；纹理尺寸用字幕的（菜单缩放进去）。UpdateSubtitle/SetSubtitle 改走 BDNavSetSubProvider：菜单显示时换字幕不会把菜单顶掉。
> 11-26 21:37 用户测 P2-3：**Poor Things 正常**（关字幕后光盘 SET UP 显示 None）、**KARA 正常**；Odyssey 光盘 SETUP 字幕与右键选择一致（双向同步生效），Ctrl+M 弹出菜单正常。
>   **用户要求：以后一律用中文回复**（英文有些说法会误解）。
>   问题：Odyssey 正片中 右键→标题菜单→PLAY **只有声音没画面**。日志：续播点在正片中间（SEEK 76155968），重建的图里**没有视频解码器/渲染器**——
>   4K HEVC 从片段中间开始时，前 5MB（约 0.5 秒）里没有参数集，MPEG 分离器流式探测（5MB/5 秒）没找到视频流。（另一次同样操作能出画面，看续播点运气。）
>   21:41 修复（已编译部署，待测）：MpegSplitterFile::Init 流式 + m_bIsBD（=导航模式）且 5MB 内没找到视频、clip info 有视频 → 继续搜到 64MB（15 秒上限）。
>   说明给用户：主菜单 PLAY 从上次位置续播 = 环球 BD-J 光盘自己的书签行为（真机同样），从头看用章节菜单或拖进度条。
> 11-26 22:15 用户测：Odyssey 回标题再 PLAY 有画面 → **P2-3 完成**，进入 **P2-4 收尾打包**。
>   已做：删除 builds\local\bdnav_debug.txt（关详细日志）；README 改为 P2（repo\bdmenu\packaging\BDMenu-README.txt）；
>   distrib\mpc-be_setup.iss 加 `#ifdef BDMenu`（bdnav.dll、README、bdj\* 递归；卸载项名后缀 " + BDMenu P2"；AppId 不变 = 覆盖原版）；
>   新 tools\make_release.cmd（绿色版：robocopy builds\local 排除日志/调试/bdj_storage/pdb，新建 mpc-be64.ini，tar -a 打 zip；
>   安装版：没有 Inno Setup 就下载装到 E:\AI\tools\InnoSetup6（/CURRENTUSER），DirectX dll 从 builds\local 补到 MPC_components\DirectX\x64，ISCC /DBDMenu /F 名字）；
>   代理新命令 `release`（版本名 agent\release_ver.txt）。**改了 build_agent.cmd → 需用户重开代理**。
>   发布顺序：push → full（exe 与 Lang 同修订号）→ release。产物 release\MPC-BE.1.9.3-BDMenu-P2.x64-portable.zip / -setup.exe。
> 11-26 22:24 **P2 打包完成**：push b69bc93 → full（exe/Lang 1.9.3.43）→ release。
>   - `release\MPC-BE.1.9.3-BDMenu-P2.x64-portable.zip` 70.5MB（489 项，含 bdj\jre 17 + 2 jar，mpc-be64.ini 只有 [Settings]，无日志/调试/bdj_storage/pdb）
>   - `release\MPC-BE.1.9.3-BDMenu-P2.x64-setup.exe` 46.3MB（Inno Setup 6.7.4 装在 E:\AI\tools\InnoSetup6，安装包从 GitHub issrc release 下载并校验 SHA256；
>     与原版同 AppId → 覆盖安装原版 C:\Program Files\MPC-BE x64，卸载项名 "MPC-BE x64 1.9.3.43 + BDMenu P2"）
>   - 坑：build_agent 的 release 状态取 cmd /c 返回值不可靠（下载失败也写 release_ok）→ 以 agent\release.log 末尾 RELEASE_OK 为准（下次改代理时修）。
>   - 安装版数据目录 = %LOCALAPPDATA%\MPC-BE-BDMenu（Program Files 不可写）；安装版用注册表设置（和原版共用），绿色版用 mpc-be64.ini。

> 11-29 20:35 遥控器面板按钮外观修正（已编译部署 builds\local，待用户测，未推送）：用户对比截图指出复位/关闭按钮应是**正方形**外框（现为 32×40 的长方形），
>   方向键/复位/关闭图标应**更小、更居中**（现在偏大、贴边）。改法：复位、关闭按钮宽度改为 = 行高（keyH，与其他方键一致，变成正方形）；
>   方向键箭头、复位圆形箭头、关闭 X 的线条尺寸各缩小约 25%（SV(8)→SV(6) 等），视觉上图标在键内更居中、更小，不再几乎顶满按钮。
>   待用户用奥德赛复测外观是否符合设计图（docs\BDJ_remote_panel_design.png 方案 B）的比例感。
> 12-05 18:4x 新盘结构分析 + 菜单进度条全局修复（已编译部署 builds\local main，未推送；dll/API未变）：洛丽塔/十二怒汉/英雄本色"菜单显示超长进度条"根因找到并修复——BD-J菜单背景是几十分钟量级循环视频，原判断按时长分两段（<10分钟/>4小时）留了空档，三张盘刚好落空档；改为"BD-J且菜单覆盖层可见"即隐藏进度条，不再分段，全局生效、无副作用，待复测确认。龙虎风云闪退：用bdnavtest.exe纯导航层探测120秒`RESULT: OK`无崩溃，已排除光盘结构/libbluray导航问题，缩小到MPC-BE播放器自身分离器/渲染管线，需要下次复测时提供"崩溃时机+Windows崩溃对话框模块名"才能继续定位。纵横四海二级菜单点击无反应：诊断指向和夜班经理同一类光盘制作限制（按钮页面机制），非我方代码缓存问题。另确认：KARA延迟从"不重建"功能开发以来从未有过真正零延迟版本（最好是22:43版约1-2秒），和巴黎探戈提前出现是同一套HDMV等待机制的两面权衡，没有免费解法；巴黎探戈确认从未修好过；倩女幽魂冻结换SSD仍卡同一位置，推翻"存储介质慢读"猜测，改回代码层面排查，列为下一轮首要待办。详见末尾开发记录。
> 12-05 23:5x **版本定为 P5**（已打包：release\MPC-BE.1.9.3-BDMenu-P5.x64-portable.zip / -setup.exe；长期存档在 builds\archive\MPC-BE.1.9.3-BDMenu-P5.x64，P4 的纯净存档在 builds\archive\MPC-BE.1.9.3-BDMenu-P4.x64）。P5内容=片头→菜单不重建+菜单进度条通用修复+毫秒级日志诊断+96KB低缓冲旁路+KARA窗口v2迁移。已知问题（KARA延迟/纵横四海片头一闪而过/倩女幽魂龙虎风云菜单卡一下）已写入BDNavReader.cpp注释和BDMenu-README.txt。**重要**：release命令会清空整个builds\stage_portable目录，不只清本版本子文件夹——长期保留版本快照必须用builds\archive，不能放在stage_portable。未推送GitHub。下一步：准备mpv式持续浅层超前读取节流改造（架构级，估3-5天）。

## ⏳ 长期待办（不排期）
- 编译代理 release 命令改为检查 agent\release.log 里的 RELEASE_OK（现在 cmd /c 返回值不可靠）。
- **Java 21 下 BD-J 失败**（用户 11-26 18:22 要求进长期待办）：Odyssey/Java 21 时 libbluray VFS 缓存未按需从 ISO 拷出 `BDMV\JAR\00001\*.xml` → FileNotFoundException → MenuXlet 启动失败；Java 17 正常。
  线索：Java 18+ 文件系统钩子（java.io.BDFileSystem / FileInputStream 补丁）行为变化；复现：`agent\request.txt` 写 probe（删 agent\probe_discs.txt 走 4 组配置）。当前交付 Java 17。

## 📌 已排期待办
- **动态切换解码器（不重建播放链路）**（用户 11-25 23:26 要求提醒、11-26 19:57 要求加入待办）：格式变化（H.264↔HEVC、DTS-HD↔LPCM、新增音轨/PG）时现在整条重建，
  切换处停 1–2 秒、末帧停留/闪一下（Poor Things 语言菜单 1611→1355 也会闪）。目标：保留图，分离器输出 pin 动态换媒体类型，MPC Video/Audio Decoder 动态接受；失败再回退重建。
- **BD-J 启动加速**（用户 11-26 19:19：Odyssey 启动 5 秒"想办法加速或放入待办"）：JVM 只占 0.3 秒，其余是光盘程序自己的初始化；
  方案：Xlet 一启动就建一个黑场视频图（内置 1080p 黑帧 TS），BD-J loading 画面立刻可见，第一个播放列表来时再重建。可能再试：JVM 预热（播放器启动后空闲时创建）。
- **屏幕方向键面板**（BD-J 菜单用鼠标点方向键/确定，类似 PowerDVD）：用户 11-26 18:29 同意后续排期加上，**动手前先出设计图给用户看**。计划放在 P2-2 之后。

## 1. 目标（用户需求）
- 基于 **MPC-BE 1.9.3**（最新稳定版）改内核，实现**蓝光 ISO / BDMV 先出菜单、鼠标可操作**；参考 mpv 0.42（PR #18080）和 Yaozhil/mpv-Yaozhi。
- 默认开启、**没有配置项**，出错自动回退原版播放；交付**绿色版压缩包**（含全部依赖，将来 BD-J 需要精简 Java）+ **安装版补丁包**。
- 用户决定：开盘直接进正片的盘（弹出式菜单盘）→ 正片开始约 3 秒后自动调出菜单。
- 项目放 `E:\AI`，不放 C 盘。回复用户用中文。


## ⏰ 用户要求提醒的待办（以后做）
- **格式切换改为"不重建、动态切换解码器"**（用户 11-25 23:26 要求以后提醒）：当前 P1.4 遇视频/音频格式变化（H.264↔HEVC、新增音轨/PG）会整条重建播放链路，切换处停顿 1–2 秒、末帧停留。
  目标：保留图，分离器输出 pin 动态换媒体类型（QueryAccept/ReceiveConnection 或 IPinConnection 动态重连），解码器 MPC Video Decoder 支持动态格式；失败再回退为重建。已加入用户 To-dos 和记忆。

## 2. 当前状态（P1.4）
| 功能 | 状态 |
|---|---|
| HDMV 蓝光菜单（ISO/BDMV/index.bdmv） | ✅ KARA 测试盘全部正常 |
| 鼠标悬停/点击、方向键/回车、Ctrl+M 弹出菜单、Home 主菜单 | ✅ |
| 菜单无闪烁、跟手（同步字幕队列） | ✅ |
| 跳转后画面声音立即切换（链路 flush + 时间重设） | ✅ |
| LPCM 16/24bit 片段间格式变化 | ✅ |
| 进度条（标题时间）显示/点击/拖动 | ✅ |
| 章节：PageUp/PageDown、导航→章节、进度条标记 | ✅ 用户确认；刻度需开 选项→播放器→界面→显示章节标记（MPC-BE 原生，默认关） |
| 中文输入法下快捷键（VK_PROCESSKEY） | ✅ 主窗口/视频窗口禁用 IME + PreTranslateMessage 还原真实按键（待用户复测） |
| 语言包版本检查 | ✅ 只比较 1.9.3，不比较修订号（修订号=git 提交数，推送后会变） |
| 光盘切音轨 → 播放器同步 | ✅ 已编译；进正片时按光盘选择的音轨 PID 同步（未专门测） |
| 崩溃保护（blocklist）、开始 20 秒内读盘失败自动回退 | ✅ 已编译，未测 |
| 日志精简（bdnav_debug.txt 打开详细日志，2MB 轮换） | ✅ |
| DVD 菜单 | ✅ MPC-BE 原生，用户确认可用 |
| 菜单与正片编码不同的盘（重建链路） | ✅ P1.4 倩女幽魂3 UHD（H.264 片头/菜单 ↔ HEVC 4K 正片）用户测通：菜单背景有声、Play Film 立即开始、片头完整、正片菜单/进度条/章节正常；切换处末帧停 1–2 秒 |
| PG 字幕与导航同步 | ✅ P1.4：PG_TEXTST/PG_TEXTST_STREAM → 按 PID 选分离器字幕流；倩女幽魂正片字幕用户确认有 |
| BD-J（Java 菜单） | ❌ 自动回退原版（Odyssey 盘用户确认：直接播正片、章节有效、不卡）；已有 BD-J 测试盘 The Odyssey 2026 UHD，P2 需精简 JRE + libbluray BD-J |

## 3. 目录结构（E:\AI\MPC-BE-BDMenu）
```
HANDOVER.md            本文件
docs\PLAN.md           方案与逐条开发记录（详细） ; docs\P1_DESIGN.md 早期设计
repo\                  ★ 主源码（git clone yoonelAI/MPC-BE 分支 bdmenu-qw，本机编译用这个）
agent\                 本机编译代理的通信目录（request.txt / status.txt / build.log / errors.log / dll.log / push.log）
tools\                 setup_local.cmd 环境准备 | build_agent.cmd 编译代理 | build_bdnav.cmd 编 bdnav.dll
                       git_push.cmd 提交推送 | check_env.cmd 环境检查
deps\bdlibs\           libbluray 静态库 + 头文件（云端 bdlibs.yml 打包，Run 45592615593）
builds\local\          ★ 本机编译后的测试目录（mpc-be64.exe + bdnav.dll + 其余文件来自 1.9.3 便携包）
builds\logs_archive\   历次测试日志
release\               交付压缩包（portable / patch）
upstream\, src\        早期只读源码快照/镜像（已被 repo\ 取代，勿再改）
*.iso                  测试盘：KARA...Disc1.iso（HDMV, 弹出式菜单, LPCM 16/24bit）；倩女幽魂 III UHD（HDMV，格式切换）；
                       The Odyssey 2026 UHD（BD-J，P2 用）；www.98t.la@HAVD_112A.iso（DVD）
tmp\                   抽出的片段（cgs3_00003/00004.m2ts，诊断用，可删）
```
其他：Vita.and.Virginia ISO 在 `C:\Users\...\Downloads`（HDMV 14 标题，00005.m2ts 部分数据全零，菜单 IG 缺失，暂不可用）。

## 4. 本机编译（重要）
- 环境：VS2022 **Build Tools** 17.14（MSVC 14.44、ATL、MFC）、SDK 10.0.26100/28000、Git、WinRAR（无 7-Zip）、MSYS GCC 在 `E:\AI\tools\MSYS`。代理端口 127.0.0.1:7897。
- agent（AI）**不能在用户电脑上启动进程**（沙箱禁止 subprocess），所以用户常开 `tools\build_agent.cmd`；
  AI 写 `agent\request.txt`（白名单命令，原子写：先写 request.tmp 再 os.replace），代理执行后写 `agent\status.txt`。
  | 命令 | 作用 |
  |---|---|
  | full | 完整编译（含 ffmpeg，首次约 5–30 分钟） |
  | main | 增量编译主程序（约 1.5 分钟），成功后自动部署到 builds\local |
  | dll  | 编 bdnav.dll（几秒），部署到 agent\ 和 builds\local |
  | deploy | 只部署 | kara | 用 builds\local 打开 KARA | push | 提交推送 GitHub | stop | 退出 |
- 修改 build_agent.cmd 后要让用户**关掉代理窗口重开**（cmd 运行中的批处理被改会出错）。
- 坑：**修订号 REV_NUM = git describe 的提交数**，推送/提交后会变；agent `main` 只编 exe 不编 Lang → 语言包版本不一致（已放宽检查；发布前用 `full` 同时重编 Lang）。
- 坑：系统代码页 936 → 必须 `set CL=/utf-8`（代理已设）；改编译选项后删 `repo\_obj` 下 .obj/.pch；
  `repo\build.bat` 的 vswhere 加了 `-products *`（否则找不到 Build Tools）。
- 云端：GitHub Actions `.github/workflows/main.yml`（完整绿色包，约 15 分钟）、`bdlibs.yml`（libbluray 库包）、`bdprobe.yml`（诊断工具）。
  浏览器下载 ≥15MB 的 artifact 常超时 → 让用户手动下载。

## 5. 架构（代码位置：repo\src\apps\mplayerc\BDNav\ 等）
- **bdnav.dll**（`bdmenu\bdnav\bdnav.c`，静态 libbluray 1.5.1）：C API，见 `BDNav\bdnav_api.h`（API v5）。overlay 回调把 IG 平面画成 ARGB。
- **CBDNavLib**（BDNavLib.*）：LoadLibrary exe 目录的 bdnav.dll，版本校验；日志 `BDNavLog`；数据目录 `BDNavGetDataDir()`（exe 目录可写则用之，否则 %LOCALAPPDATA%\MPC-BE-BDMenu）。
- **CBDNavigator**（BDNavigator.*，单例）：libbluray 会话；读 192 字节 BD-TS；事件处理；自动调菜单；IG 平面拷贝+预转换；鼠标/按键（CUILock 让 UI 优先）；
  时间锚点/进度条（Marker→Anchor）；SeekTitle（bd_seek_time）；章节；音轨 PID；崩溃锁 `bdnav_session.lock` / `bdnav_blocklist.txt`。
- **CBDNavReader / CBDNavStream**（BDNavReader.*）：DirectShow 源滤镜（仿 CUDPReader），Size()=0 → 分离器流式模式；3MB 缓冲；
  用户跳转时截断未读数据并增加 flush 代数；时间标记；实现 `IBDNavSource`（`include\IBDNavSource.h`）。
- 打开方式：`%TEMP%\MPC-BE-BDMenu\<盘名>.bdnav` 标记文件（内容 BDNAV-MPC1），FGManager 按 chkbytes 选中 CBDNavReader；
  GetCurFile 报虚拟 `...\BDMV\STREAM\<clip>.m2ts`，旁边写入真实 .clpi → MPEG 分离器读到流信息（m_bIsBD）。
- **MPEG 分离器改动**（`src\filters\parser\MpegSplitter\MpegSplitter.cpp/.h`）：识别 CBDNavReader（CLSID 6B1C2A51-...C0DE）；
  DemuxLoop 检查 flush 代数 → `BDNavResync()`（清队列、Begin/EndFlush、NewSegment、`m_rtResyncTo`=流时间+200ms）；时间标记打标。
- **BaseSplitter 改动**：`m_rtResyncTo`、`m_nBDNavMarkArm/m_rtBDNavMarkTime`、`CPacket::bBDNavMark`（DSUtil\Packet.h）；
  `BaseSplitterParserOutputPin::ParseHDMVLPCM` 检测 LPCM 格式变化发新媒体类型、裁整样本块。
- **菜单叠加**：`BDMenuSubPic.*`（ISubPicProvider）；导航模式下 FGFilter.cpp 创建渲染器时 SubpicSets.nCount=0 → CSubPicQueueNoThread（同步）；
  全局 `g_bBDNavSubpicNoQueue / g_bBDNavNoQueueApplied`。
- **MainFrm.cpp**：OpenCurPlaylistItem 先 `OpenBDNav`；OnPostOpen 建图失败回退；OnBDNavNotify（菜单、章节、音轨、回退）；
  鼠标/按键（PreTranslateMessage、OnLButtonDown、OnMouseMove）；TIMER_STREAMPOSPOLLER 用 GetTitlePos；SeekTo→SeekTitle；OnNavigateSkip 章节；CloseMediaPrivate 关闭会话。

### 格式变化重建（P1.4-dev）
- 每个 clip 的签名 = 视频 "pid=codec/格式" 列表 + 音频 "pid=codec" 集合（bdnav_get_clip_info desc，bdnav.c 加了视频 /f 格式）。
- PLAYITEM 事件时若视频签名不同或出现当前图没有的音频 → `m_bSegmentEnd`：本次 bd_read 返回的新 clip 数据存入 `m_carry`，ReadTS 返回 kReadSegmentEnd，
  补一个时间标记，PostMessage(WM_BDNAV_NOTIFY, kNotifyRebuild)。读取线程停读 → 缓冲读完后 Read 返回 EOF → 分离器 EOS → EC_COMPLETE。
- MainFrm：EC_COMPLETE 且 IsRebuildPending → TIMER_BDNAV_REBUILD(1ms)；或 4 秒超时。BDNavRebuild：m_bBDNavKeepSession=true → CloseMedia(TRUE)（不关导航）→ OpenFile(标记文件)。
  CBDNavReader::Load → nav.BeginSegment()（清 segment 标志、锚点）→ 先送出 m_carry → PrepareClipInfoPath 用新 clip 的 clpi 并记录新签名。
  OnPostOpen → BDNavAfterOpen（菜单叠加、章节、光盘音轨/字幕同步）。
- dev2 修正：libbluray 只在 PSR 播放项号**变化**时发 PLAYITEM（00004 item0 → 00001 item0 无事件）→ PLAYLIST 事件也做格式检查（CheckFormatChange）；
  clip 有 PG 而当前图没有 PG → 也重建；旧图的 CBDNavReader 析构晚于新图 Load → 用 ClearReader(this)（否则流时间=0，进度条不动）；
  读完旧格式数据 → kNotifyDrained → 400ms 后重建（不再等 4 秒超时，分离器流式 EOF 常不发 EC_COMPLETE）；
  顶层菜单标题（title 0，常为数小时循环播放列表）不显示进度条。
- dev3 修正：重建时机改为"旧图播完"：分离器输出 pin 记录最后送出样本的结束时间（m_rtBDNavLastOut）→ IBDNavSource::SetDeliveredTime →
  CBDNavReader::IsPlayedOut（数据已读完且流时间 ≥ 最后样本-30ms）；MainFrm TIMER_BDNAV_PLAYOUT 每 40ms 检查，最多 8 秒；EC_COMPLETE 仍立即重建。
  CheckFormatChange 重建时同步更新 m_graphPG（否则 PLAYLIST 后的 PLAYITEM 再次触发 → 新图 Load 读不到数据 → 回退原版 → 正片无菜单）。
- dev4 修正：dev3 的“已送出时间”只在 DemuxLoop 里上报，而读完数据后 DemuxLoop 就停了 → 判断永远失效、等满 8 秒（Play Film 后停 8 秒）。
  改为输出 pin 每送出一个包就上报（CBaseSplitterFilter::OnBDNavDelivered 虚函数 → MpegSplitter → IBDNavSource::SetDeliveredTime）；
  用户跳转（菜单按钮/顶层菜单，3 秒内有 flush）引起的格式变化 → 立即重建（旧数据作废，不必播完）；日志 "stream: played out (...)"。
- dev5 修正：libbluray 读盘远快于播放（KARA 23 秒片头 9 秒就读完），固定 8 秒保底会截掉片头 → 保底改为"剩余未播时长 + 1.5 秒"（CBDNavReader::RemainingMs，暂停时自动延长，硬上限 2 分钟）。

## 6. 交付
- 当前发布：**P1.4**（`release\MPC-BE.1.9.3-BDMenu-P1.4.x64-portable.zip` 25.3MB / `...-P1.4.x64-patch.zip` 25.2MB，exe 与语言包版本 1.9.3.31，源码提交 c897005）。
  发布流程：更新 `bdmenu\packaging\BDMenu-README.txt` → `push` → `full`（exe+Lang 同修订号）→ AI 用 Python 从 builds\local 打包（排除 bdnav_*/日志/ini，portable 另写干净 mpc-be64.ini，patch 去掉 MPCBEShellExt64.dll 并加 release_scripts）。
- `release\MPC-BE.1.9.3-BDMenu-<版本>.x64-portable.zip`：绿色版（含 mpc-be64.ini → 设置保存在程序目录）。
- `release\MPC-BE.1.9.3-BDMenu-<版本>.x64-patch.zip`：安装版补丁（files\ + install_patch.cmd/uninstall_patch.cmd，自动备份到 安装目录\BDMenu_backup）。
  安装版路径 `C:\Program Files\MPC-BE x64`。脚本模板在 `repo\bdmenu\release_scripts\`。
- 回退：删 bdnav.dll 即原版行为。

## 7. GitHub
- 账号 yoonelAI，仓库 https://github.com/yoonelAI/MPC-BE ，分支 **bdmenu-qw**（从 tag 1.9.3）。他人旧分支 bdmenu-m1/m2-menu 不用。
- 推送：`tools\git_push.cmd`（或代理 push 命令），以远端最新为父提交本机工作区（reset --soft），提交信息取 `agent\commit_msg.txt`。首次弹 GitHub 登录。
- AI 无法直接用 git；以前用浏览器网页上传（已登录 yoonelAI）。

## 8. 经验/坑
- AI 沙箱写出的 exe/dll 带低完整性标签 → 运行时拒绝访问；**可执行文件一律由用户进程（代理/资源管理器）生成或解压**。
- run_python_on_device 禁 subprocess；Program Files 只能检测存在不能读。写 .cmd 用 GBK 编码。
- libbluray：用户跳转（菜单按钮/Home/seek）只在 UserAction 后首个 TITLE/PLAYLIST/SEEK 事件 flush；PLAYITEM 不 flush。
- 进度条：分离器流时间≠标题时间，靠锚点换算；CBaseSplitterFilter::GetCurrentPosition 是 E_NOTIMPL，流时间取自 CBDNavReader::StreamTime。
- BD-J 识别：BDMV\BDJO\*.bdjo 和 BDMV\JAR\*.jar **有文件**（目录存在但为空 = HDMV，例如 KARA）。

## 9. 下一步（按优先级）
0. 测试盘 **倩女幽魂 III 1991 UHD（TTG ISO, 99.3GB, E:\AI\MPC-BE-BDMenu\倩女幽魂 III ... -TTG.iso）** 已核对（11-25 21:50）：
   完整（UDF 分区边界与文件大小一致，主片 00007 抽样 300 点无空洞）、已解密（无 AACS 目录）、INDX0300（UHD）、FirstPlay/TopMenu/14 个标题全部 HDMV（BDJO/JAR 空目录）。
   编码：菜单循环 00000.mpls = 00000/00001.m2ts **H.264 1080p + LPCM**，IG 菜单在 00011.m2ts；片头 00002.mpls（H.264）、00004.mpls（HEVC 2160p + LPCM）；
   正片 00001/00005.mpls = 00007.m2ts **HEVC 2160p + 1080p DV 增强层 + LPCM 1.0 + AC3 + PGS**（6547s）。→ 正好测"菜单与正片编码不同/4K/DV/新增 AC3 与 PGS 轨"。
   早期候选（用户提供目录清单 E:\AI\MPC-BE-BDMenu\新建文本文档.txt）：
   - 蜘蛛侠：崭新之日 2026 UHD（BDJO 5 个 .bdjo、JAR\00000.jar、CERTIFICATE app/bu.discroot.crt）→ **BD-J**，UHD HEVC，TrueHD/Atmos
   - 倩女幽魂3 1991 UHD（无 BDJO/JAR，MovieObject.bdmv 1.81KB，大量 18–30KB 小 m2ts 菜单片段）→ **HDMV**，UHD HEVC + LPCM 1.0
1. 用户测输入法修复。
2. 收集"菜单与正片编码不同"的蓝光盘 → 实现格式变化时重建视频/音频解码链路。
3. PG 字幕同步（PG_TEXTST / PG_TEXTST_STREAM 事件 → 选择分离器字幕流 / 开关）。
4. BD-J：需 BD-J 测试盘；打包精简 JRE（参考 mpv-Yaozhi），libbluray BD-J 需 libbluray.jar（vcpkg 是否带 BD-J 支持待确认）。
5. 最终打包、发布 GitHub Releases。

## 10. 开发记录（摘要，详细见 docs\PLAN.md）
- 11-24 P0 验证 libbluray 直读 ISO、IG 菜单、鼠标命中；P1.1 bdnav.dll + 探测；P1.2 导航源/菜单叠加（云构建）。
- 11-25 本机编译环境；修沙沙声（LPCM 格式）、悬停延迟、跳转卡顿/重复（全链路 flush+resync）、根菜单、进度条（锚点+seek_time）、
  菜单闪烁（同步字幕队列）、进度条闪回/延迟（待定 seek 序号）；本机编 bdnav.dll；
  P1.3：章节、音轨同步、崩溃保护、早期失败回退、日志精简、绿色版+补丁包、git_push。
- 11-25 19:52 用户本机 git 登录并推送成功（baf65e7，27 文件）；20:00 中文输入法快捷键修复。
- 11-26 00:08 用户测 dev5：KARA 正常；Odyssey（BD-J）日志 "navigation not used (no HDMV navigation)" → 原版直播正片、章节正常、不卡；
  倩女幽魂 warning 现在完整播放（played out 27.986 s），首次看到 Arrow 标志后的英文段，**该段末尾有拖影、字被上下拉长**后进菜单。
  已把片头 clip 抽出到 `tmp\cgs3_00003.m2ts`（7.2MB），请用户用原版方式直接播放比对，判断是片源本身效果还是解码/重建问题（云端 ffmpeg 无 H.264 解码器，无法自检）。
- 11-26 00:19 查明：warning 片头 00002.mpls = 2 个播放项 **00003（18.56s，warning+Arrow）+ 00004（10.01s，英文段）**，同为 H.264 1080p 无音频（不重建），
  两个 clip in_time 都是 600s → 衔接处 PTS 回跳 18.56s、连接条件 1（非无缝）。用户确认 00004.m2ts 单独用 Pot 和本项目 MPC（原版方式）播放**都正常** → 问题在导航模式。
  抽出文件：`tmp\cgs3_00003.m2ts`、`tmp\cgs3_00004.m2ts`。
- dev6（诊断）：数据目录有 `bdnav_dump.txt` 时，每个播放链路段送给分离器的 TS 数据写到 `dump\seg_NN.m2ts`（总上限 4GB；含 carry 数据）；
  PLAYITEM 事件现在总写日志。已在 builds\local 放了 bdnav_dump.txt。下一步：AI 比对 seg_01 与 00003+00004 原文件（截断/多余数据/顺序），
  用户用 Pot 播 seg_01 看是否有拖影 → 区分"送出的数据有问题（libbluray/读取）"还是"分离器/解码处理 PTS 回跳有问题"。**排查完删除 bdnav_dump.txt。**
- 11-26 00:45 **P1.4 发布**：README 更新为 P1.4 → push c897005（ae22d68..c897005）→ full 编译（exe/Lang 1.9.3.31）→ 打包 portable（102 项）/patch（103 项），zip 校验通过。
  下一步 P2 BD-J（The Odyssey 2026 UHD：First Play/Top Menu=BD-J，90 标题=56 BD-J+34 HDMV，JAR 签名、证书齐全）。
- 11-26 00:28 结果：用户用 dev6 测 2 次**都没有拖影**，Pot 播 seg_01 也正常。AI 逐包比对：seg_01 = 00003 全部 + 00004 去掉开头 4 个 PSI 包（PAT/PMT/SIT/PCR，libbluray 正常行为），无截断/多余/乱序 → **数据正确**。
  dev6 与 dev5 的播放逻辑相同（只加了转储和日志）。差别在重建时机：dev5 那次是 "played out" 正好在最后一帧时重建；这次 played out 没触发（容差 30ms < 一帧 41.7ms），
  是在"剩余+1.5 秒"保底时重建，最后一帧先静止约 1.5 秒。推断拖影是**最后一帧还在显示时就拆渲染器**造成的偶发画面（字被拉伸），不是数据或解码问题。
  处理：保持现状（最后一帧静止后再重建，用户认可停顿可接受）；不要把容差调到 ≥1 帧。已删除 bdnav_dump.txt 和 dump 目录（转储功能代码保留，需要时再建 bdnav_dump.txt）。
  若拖影再出现：在 BDNavRebuild 里拆图前先暂停渲染/黑屏，或保证最后一帧显示后至少 300ms 再重建。
- 11-25 23:38 用户测 dev4：倩女 Play Film 立即开始、片头播完进正片、正片菜单可用、warning 停顿缩短；KARA 环球标志片头没播完就进正片（8 秒保底截断）→ 23:43 dev5。
  新测试盘 **The Odyssey 2026 UHD（TGA ISO，88.2GB）**：AI 解析 UDF 完整，无 AACS 目录、TS 同步字节/复制权限位正常（已解密）；INDX0300；**BD-J 盘**：First Play/Top Menu=BD-J，90 标题（56 BD-J + 34 HDMV）；JAR 00000.jar（515 项、签名）、00001\ 资源目录、CERTIFICATE 证书齐全；正片 00294.m2ts 86.2GB。→ 作为 P2 BD-J 测试盘。
- 11-25 23:26 用户测 dev3：正片右键菜单/字幕/进度条/章节正常、KARA 正常；Play Film 后暂停数秒（日志：8 秒超时）、4K 片头末尾仍被截。→ 23:30 dev4。
- 11-25 22:31 用户测 dev2：warning→菜单背景卡（日志：重建等满 4 秒）；菜单进度条已隐藏；4K 片头末尾被截；进正片时二次重建失败 → 回退原版（右键无菜单，字幕/章节正常）。→ 22:36 dev3。
- 11-25 22:18 用户测 dev：菜单背景有声；片头→菜单闪一下（重建等了 4 秒超时）；菜单进度条不动；正片无字幕（00004→00001 无 PLAYITEM 事件 → 没重建）；根/标题菜单相同（无弹出菜单的盘正常）。→ 22:24 dev2。
- 11-25 22:00 用户测倩女幽魂3：片头后菜单背景无声（首个 clip 00003 无音轨 → 图里没有音频）；Play Film 卡死（H.264 解码器收到 HEVC 4K）。→ 22:08 P1.4-dev 格式变化重建链路（编译成功）。
- 11-25 20:25 P1.3.1：推送后修订号 25→29，旧中文语言包被拒（"Your language pack will not work..."）→ mplayerc.cpp SetLanguage 只比较前三段版本；full 重编 Lang。
  用户确认：章节刻度（开启显示章节标记后）正常，片头无章节属正常。重新打包 release\*-P1.3.1-*.zip。
  测试盘：用户说倩女幽魂/蜘蛛侠下载可能不完整，会换别的盘。


## P3-1 屏幕遥控器面板（2026-11-27，exe 已编译，待用户测试）
- 设计：方案 B（顶部横排），设计图 docs\BDJ_remote_panel_design.png。
- 底栏新按钮 "RC"（Remote Control）放在 AUD / SUB 后面（工具栏索引 10；后面的分隔/音量索引都 +1：sep {2,7,11,12}、音量 13、GetMinWidth ×13）。
  图标是程序画的（PlayerToolBar.cpp kBDRemoteSvg，和 toolbar.svg 的 AUD/SUB 风格一样）：开=蓝色，关=灰色，不可用=暗灰；只在 BD-J 盘导航模式可点。命令 ID_NAVIGATE_BDREMOTE=1205。
- 面板 repo\src\apps\mplayerc\BDNav\BDRemotePanel.{h,cpp}：分层弹出窗口（WS_EX_LAYERED|NOACTIVATE，整体透明度 230），不抢键盘焦点；按键 ← ↑ ↓ → 确定 | 弹出菜单 主菜单 | 红绿黄蓝 | ×。
  点空白处可拖动，位置存 ini：BDRemotePosX/Y（视频区千分比，默认 500/30）；开关存 BDRemotePanel（默认开）。× = 关掉开关。
  文字按界面语言：简体/繁体/英文（BDRemoteText）。
- 显示规则（CMainFrame::BDRemoteUpdate，150ms 定时器 TIMER_BDREMOTE）：开关开 + BD-J 盘 + 菜单显示中或 BD-J 片头（WantsRemoteKeys）+ 鼠标 3 秒内在画面上动过；鼠标在面板上时一直显示；刚按开时强制显示一次。
  主窗口不在前台、右键菜单打开、最小化、madVR/MPCVR 独占、D3D 全屏时隐藏。
- 下一步：动态切换解码器（方案见上一轮回复：MPCVideoDec SetMediaType 后 m_bReinit 会一直跳过数据 → 需要处理；HEVC 保持硬解）。

### P3-1 第二轮（2026-11-27 18:56 编译，待测）
- 用户反馈：RC 文字太小 → 改成图标（左侧播放键风格），四个方案见 docs\RC_icon_options.png（A 十字方向键 / B 圆形方向盘 / C 遥控器 / D 屏幕+菜单），等用户选。
- 显示规则改：BD-J 盘上鼠标在画面上动就显示（正片里也显示，方便开弹出菜单），3 秒不动隐藏；去掉 m_bBDRemoteForce。图重建时面板不隐藏（MLS_LOADING 时保持原状）。
- 新增 BDNavResumeIfPaused：暂停状态下点确定/数字/彩色键/弹出菜单/主菜单/鼠标点菜单 → 自动播放。
  原因：暂停时图不读数据，光盘的跳转要等按播放才执行（用户看到"点 play 无反应，按播放栏播放突然跳到别处"）。
- 光盘自己发起的 SEEK 现在总写日志（"event SEEK ... -> title time x s"）。
- 断点续播查证：用 bdnavtest + 播放器的 bdj_storage 副本（builds\bdjprobe\resume_storage）测奥德赛，12 秒按 ENTER → TITLE 1 → PLAYLIST 800 → SEEK 到 7308 s，libbluray/光盘续播本身正常。
  书签存在 bdj_storage\persist\7fff5553\4001\efd99231.res（含 playlist 800 + 纳秒时间）。用户那次不准，多半是上一次会话结束时位置本身就乱了（暂停时跳转那次）。待用户重测。
- bdnavtest 新增环境变量 BDNAVTEST_STORAGE / BDNAVTEST_SCRIPT（"秒 键名" 每行）；bdj_probe.cmd navtest 模式下自动用 agent\navtest_script.txt 和 builds\bdjprobe\resume_storage。
- 奥德赛章节跳转慢：日志里是光盘过场片段（clip 00473，约 5 秒）+ 换正片时音频 AC3→DTS-HD MA 重建图（约 2 秒）。后者由"动态切换解码器"解决。
- BD-J 主菜单叠在正片上时再按弹出/主菜单无反应：日志 "top menu refused by disc"，是光盘自己拒绝，正常。

### P3-1 第三轮（2026-11-27 19:58 编译，待测）
- RC 图标改为方案 B 圆形方向盘（PlayerToolBar.cpp kBDRemoteSvg，toolbar.svg 同款渐变；开=蓝色渐变；不可用=灰度，经典主题转遮罩色）。
- 面板最右加"复位"按钮（圆形箭头图标，CMD_RESET）：位置回到默认顶部居中（BDRemotePosX/Y=500/30），无提示。
- 面板显示/隐藏状态变化写 bdnav.log（"remote panel shown / hidden: 原因"）。
- 主菜单按 PLAY 卡住（19:46:54 ENTER → 19:47:14 才 TITLE 1 → 19:48:22 才换图）：
  原因推断：菜单背景循环（00149.mpls 同一 clip 00175 多个 playitem）里，读取限速用的是"所有流最大结束时间"，
  一个时间戳异常的包会把它推到几十秒后 → 读取停住 → 光盘导航（走读取线程）也停住 → PLAY 晚 20 秒；随后又要等这段缓冲播完（68 秒）。
  修改：① 限速改用"最新视频包结束时间"（IBDNavSource::SetDeliveredTime(rtVideo, rtMax)，BaseSplitterOutputPin 记 m_rtBDNavLastVideo）；
  播完判断用 min(max, video+1s)。② 离开交互式菜单标题（m_bLeftMenuTitle）且格式变化 → 立刻重建图，不等菜单缓冲播完。
  ③ 诊断日志：分离器时间戳跳变（"splitter: track ... time stamp jump"）、读取等待超过 6 秒、某包比视频超前 3 秒以上。IBDNavSource 新增 Log()。
- 续播：日志 19:42:57 "event SEEK -> title time 7305.5 s"，这次续播位置正确。
- 用户确认：RC 一直蓝色、面板 3 秒自动隐藏、鼠标滑入再出现 = 正确行为。

### P3-1 第四轮（2026-11-27 20:29 编译，待测）
- 复位按钮移到 × 左边。
- 环球片头按"继续播放"进度条闪一下：00020.mpls（24 s BD-J 片头）上菜单（续播对话框）一关，短 BD-J 片段规则不再隐藏进度条，
  直到 1 秒后换图。改：GetTitlePos 里菜单关闭后 3 秒内仍当作有菜单（m_dwPlaneHideTick），重建图待定时（m_bRebuildPending）也不显示。
- 正式版日志一直保留（用户要求，用于给朋友诊断）：bdnav.log 本来就一直写，在数据目录；轮换改为 5MB（保留 bdnav.old.log）。
  每次开盘先写一行 "---- MPC-BE BDMenu <版本> | <bdnav/libbluray 版本> | Windows x.y.build"（BDNavPlayerVersion 在 MainFrm.cpp）。
  README 加了遥控器面板说明、暂停时自动播放、日志发送说明（提醒日志里有路径/用户名）。
- 日志降噪：分离器流开头的正常时间戳归零不再记；"包比视频超前"阈值 3 s→6 s；面板隐藏原因细分（switched off / not a BD-J disc / player menu open / minimized / ...）。
- 用户反馈分析（日志 20:17–20:24）：
  * 主菜单 PLAY 卡住已解决：ENTER 后 2 秒内进正片。
  * 正片弹出菜单→main：ENTER 20:20:35 → 光盘 20:20:37 才发 TITLE 0。中间 2 秒是光盘 Xlet 先关弹出菜单、把主菜单按钮画在正片上，
    再切标题（光盘自身行为）；之后我们重建图约 1 秒（动态切换解码器后会缩短）。
  * 主菜单 PLAY 跳到"不明位置"：SEEK 7713.4 s / 7806.5 s = 离开正片时的位置（光盘的续播），属正常。

### P3-1 第五轮（2026-11-27 20:42 编译，待测）
- 用户确认：环球片头续播位置正确、进度条不闪；复位按钮位置、PLAY 等其他正常。
- 新问题：正片进度条和章节标记要几秒才出现。
  根因：时间锚点靠分离器给"标记后第一个带时间的包"打 bBDNavMark，但解析输出脚（HEVC/DTS/AC3/PGS 等 CBaseSplitterParserOutputPin）
  重新组包时丢了这个标记 → 锚点只能等 3 秒超时估算（now+0.5 s）。这个问题从 P2 起就在，以前被其他现象盖住。
  修：Packet.h 加 nBDNavMarkArm（标记 id）；解析脚收到带标记的包时记 m_nBDNavMarkPending，下一个带时间的输出包上报；
  只在 id 仍是当前标记时生效。超时估算时写日志 "splitter: time marker not reached ... -> estimated"。


## P3-2 动态切换解码器（2026-11-27 21:04 编译，待用户测试）
目标：光盘换片段时格式变化不重建播放图（消除 1–2 秒停顿/闪烁）。
- 统计全部日志里的格式切换（11 种）：奥德赛 AC3↔DTS-HDMA + PG 0↔5；KARA H264 f4→f6；可怜的东西 音轨数量/编码变化；
  倩女幽魂 LPCM f3→f1、LPCM↔AC3、PG 0→1；只有 H264↔HEVC（倩女幽魂菜单↔正片、罗宾汉第一段）和"无音轨→有音轨"仍需重建。
- 导航（BDNavigator::CheckFormatChange）：视频编码相同（忽略分辨率/帧率 /fN）且两边都有音轨 → 不重建：
  写新片段 CLPI 到临时目录（WriteClipInfoFile），排一个 kMarkClipChange 标记（Marker.clipInfo），日志 "[format change -> switched in the running graph]"；
  否则照旧重建，日志写原因 "[format change -> rebuild graph: other video codec / ...]"。
  数据目录放空文件 bdnav_nosoftswitch.txt = 一律重建（诊断用）。
- 读取源（CBDNavStream）：kMarkClipChange 进单独队列 m_clips（位置 = 新片段第一个字节）；用户跳转截断时位置夹到截断点；
  IBDNavSource 新增 GetNextClipChange / ClipChangeDone / GetAvailableBytes。KEEPBEHIND 512KB→10MB（分离器检测时会往前读 6MB 再退回），
  读取上限改按"未读数据"算（GetUnreadSize，不含已读保留部分）。
- 分离器（CMpegSplitterFilter::BDNavClipChange，DemuxLoop 读到该位置时执行，持 m_mtxBDNavStreams）：
  读新 CLPI 替换 m_ClipInfo；音轨：PID+编码类型不变的保留，其余在新数据里检测（CMpegSplitterFile::BDNavDetectStreams，只看这些 PID，
  最多 6MB/1.5 s，只读已到的数据）；PG 字幕按 CLPI 重建列表（保留 "No subtitles" 空流）；
  正在播放的音轨编码变了 → QueryAccept 后用带内媒体类型切换（SetNewMediaType，BaseSplitter 新增），旧片段最后一个包先按旧类型送出；
  PID 不在新片段 → 改到新片段第一个音轨（RenameOutputPin）；解码器不接受 → 返回失败 → 导航 m_bRebuildRequest → 立即重建。
  导航模式强制"空字幕输出脚"（m_SubEmptyPin || m_pBDNavSource），以后出现 PG 字幕时在运行中切过去。
  IAMStreamSelect Count/Info/Enable 加 m_mtxBDNavStreams 锁（分离器线程只 try_lock，避免 Enable 里 Stop 图死锁）。
- 音频解码器（MpaDecFilter::Receive）：带内编码类型变化时清缓冲、重新做 bitstream 检查（SetMediaType 已重开解码器）。
- 主窗口：kNotifyStreams → 按光盘当前选择同步音轨/字幕。
- 日志关键字：splitter: clip change applied ... / the audio decoder does not accept ... / not found in the data / the running graph cannot switch → rebuild。

### P3-2 第二轮（2026-11-27 22:15 编译，待测）
用户反馈（21:49–22:02 日志）：奥德赛切换快了；但 PageUp/Down 跳章要几秒；可怜的东西进主菜单后无画面无声音（进度条在走）；
倩女幽魂片头警告还没出来菜单按钮就出现、金公主片头放一半正片进度条出现；拖动窗口时遥控器条晃。
- 根因（时间戳）：原 PACKET_PTS_DISCONTINUITY 逻辑在各输出脚自己的线程里改"共享的"偏移 m_rtOffset，音视频跨片段边界的时间不同 →
  来回改（日志一串 "time stamp jump" 互相抵消），结果视频可能整体落后/超前几十秒（可怜的东西："video 0.000 s, max 23.8 s"，
  之后读取限速失效狂读 10GB、画面全被丢弃）。以前每次格式变化都重建图所以少见，现在不重建就暴露了。
  修：导航模式（m_bBDNavTiming，MpegSplitter 有 m_pBDNavSource 时开）改在分离线程里按字节顺序处理（CBaseSplitterFilter::BDNavTimePacket）：
  每个片段边界（某轨时间戳跳 >5 s）开一个"时间段 epoch"，偏移 = 第一个进入新片段的轨道的上一个输出时间 − 新原始时间；
  其他轨道自己跳变时直接用同一个偏移（音画同步）。用户跳转（m_rtResyncTo）清空重来。最多保留 16 段。
  日志 "splitter: clip boundary on track N (time stamps a -> b s), continues at c s"。输出脚里的旧逻辑在导航模式下不再执行。
- 时间标记、读取限速、播完判断改用分离线程里的时间（包含输出队列）：标记立刻有时间（不再 3 秒估算），
  读取领先量 = 2.5 s（含队列）+ 未读缓冲；未读缓冲上限 3MB→1MB（低码率片头约 3 秒）。
- 跳转（进度条 / PageUp/Down 都走 SeekTitle）：设 m_dwSeekWake，读取线程在跳转被处理前不受限速限制（未读上限 64MB，最长 3 秒）。
- 菜单出现闸门扩展到 HDMV（以前只 BD-J）：无输入时菜单出现 → 等视频播到那里（≤4 s）；重建图待定时不放出，新图开始时放出。
- 遥控器面板：主窗口 OnMove 时立即重新定位（不再等 150ms 定时器）。
- 诊断：读取线程发现播放比实际时间慢（5 秒内播了 <70%）写 "playback: only x s played in y s ..."（每图最多 3 条）。
- 未改：正片弹出菜单→Main 时先闪主菜单按钮 = 光盘 Xlet 自己先画菜单 2 秒后才切标题（ENTER 21:52:45 → TITLE 0 21:52:47）。
- 启动时间：日志里 21:49 这次 开盘→出数据 5.0 s→图建好→叠加层 +2 s，与之前（20:17、19:42）相同。
- 倩女幽魂片头 28 s 用了 58 s 才播完（以前 29 s），原因未确认；新诊断日志可定位。

### P3-2 第三轮（2026-11-27 23:02 编译，待测）
用户反馈（22:50–22:58 日志）：KARA、倩女幽魂无法播放；可怜的东西开头卡 5 秒、菜单瞄准镜卡 2 秒、正片回主菜单黑几秒；
奥德赛续播按钮先于环球画面几秒出现；FBI/MPA 警告页出现进度条。
- 根因 1（上一轮引入）：BDNavTimePacket 第一个时间段偏移=0 → 视频时间戳 = 片段自己的起点（奥德赛 11.65 s、KARA/倩女幽魂 600 s）
  → 渲染器等那么久才出第一帧（KARA/倩女幽魂"无法播放"=要等 10 分钟）。旧代码会把第一个包归零。修：第一个时间段偏移 = −第一个包时间。
- 根因 2：片段切换时检测新音轨先等"可用数据 ≥2MB"，但未读缓冲上限已改成 1MB → 每次都等满 1.5 s，分离线程卡住
  （日志 "clip change applied ... (1547 ms)"，可怜的东西 22:53:39 还因此没检测到音轨 → 重建）。
  修：检测时通知读取源 SetDetecting(TRUE)（IBDNavSource 新增）→ 读取不受限速/1MB 限制；分离器边读边扫，
  只读已到的数据（留 160KB 余量，不阻塞，避免持锁卡 UI），最多 1 s / 6 MB。BDNavDetectStreams 改为可分段调用（bReset）、返回是否全找到。
- 进度条：当前播放列表 < 60 秒（logo、警告、短片头）不显示（BDNavigator::GetTitlePos）。

### P3-2 第四轮（2026-11-27 23:53 编译，待测）
用户反馈（23:36–23:45 日志）：奥德赛全部正常；KARA 自动菜单晚 1 秒；倩女幽魂英文字幕淡出时上下拖影、主菜单仍卡一下；
可怜的东西选语言后进菜单无背景无声音（日志：1535→149 后连续 "time marker not reached"，即几秒没有带时间的包）。
- 时间戳改为"导航报告片段边界"：导航在 PLAYLIST / PLAYITEM / SEEK 事件和 BD-J 无事件跳位置时排一个空 clipInfo 的
  kMarkClipChange（QueueBoundary）；分离器读到该字节位置时 m_nBDNavEpochSeq++，每个包记下自己的 epoch（CPacket::nBDNavEpoch，
  HandleMPEGPacket 里赋值）。BDNavTimePacket：每个 epoch 一个偏移（全部轨道共用），新 epoch 偏移 = 目前已送出的音视频最大时间
  + 1 帧（417083）− 新片段第一个包的原始时间；第一段从 0 开始；用户跳转（resync）清空。不再靠"跳变 >5 s"猜边界
  （可怜的东西 1535 这种 0.3 s 小片段、B 帧乱序导致的重叠都能正确处理）。日志 "splitter: clip N starts on track ..., continues at ..."。
- 卡住保护：运行中切换后 15 s 内，读取线程发现 4 s 内播放 <40% → RequestRebuild（立即重建图）。
  OnClipChangeDone 失败也直接 RequestRebuild（不再等 ReadTS）。
- 菜单闸门：HDMV 菜单只在"属于下一个图"（m_bRebuildPending）时等；平时立即显示（恢复 KARA 原来的行为）。BD-J 照旧。
- 说明给用户：奥德赛主菜单 PLAY 从头播放（TITLE 6 警告 → 800 无 SEEK）是光盘逻辑（没在片头选"继续"时）；
  倩女幽魂片头（无音轨）→ 菜单（有音轨）仍需重建图（"the graph has no audio"），下一阶段处理。

### P3-2 第五轮（2026-11-28 00:19 编译，诊断版，待测）
用户反馈（23:57–00:02 日志）：奥德赛、KARA 正常；可怜的东西 searchlight 片头末尾卡一下、选语言后菜单无背景无声音、PLAY 后有进度条无画面声音；
倩女幽魂英文字幕时菜单按钮已出现、字仍拉长、进主菜单仍卡一下。
- 用 bdnavtest 导出两张盘的原始 TS（BDNAVTEST_DUMP，事件带字节位置 "@bytes r=")，Python 解析 PES PTS：
  可怜的东西 1611→1355 @110026752：新片段视频 PES 从 +768 开始（PTS 11.651/DTS 11.609，第一帧 700KB），音频 +280512；
  按同样的边界位置模拟本轮的时间段算法 → 结果正确（音视频对齐）。但播放器日志显示新片段视频用了片头的偏移（"video 3.681 s, max 26.238 s"），
  即播放器里实际执行和模拟不一致 → 本轮加诊断日志定位：
  "splitter: clip N from byte X (boundary at Y)"、"splitter: track T in clip N: raw a -> b s (offset, a/v end)"（各 120 条以内）、
  "splitter: demux loop starts at byte X, time base Y"。读取源日志预算 60→400。
- 倩女幽魂 00003→00004 @7249920：时间戳衔接正确（新片段 18.561 s 接在 18.519 s 后）；两段 SPS/PPS 内容不同（同 ID）。拉长原因未定
  （可能是菜单提前叠在旧画面上 / 解码器换 SPS），先修菜单提前：ShowGateOpen 里 m_bRebuildPending 时一律不显示（以前只在闸门开着时才判断）。
- bdnavtest：BDNAVTEST_DUMP 环境变量；bdj_probe.cmd navtest 模式下 agent\navtest_dump.txt 存在 → 写 builds\bdjprobe\dump_<名>.m2ts。

### P3-2 第六轮（2026-11-28 00:34 编译，待测）
用户反馈（00:22–00:27 日志）：可怜的东西菜单有背景声音、PLAY 有画面（靠卡住保护重建），但 searchlight 末尾仍卡一下；
倩女幽魂不提前出菜单、不拉长；正片点进度条后自动暂停，再按播放卡约 10 秒后自动继续。
- 根因 1：音轨切换 CStreamSwitcherFilter::Enable 里的 PauseGraph/ResumeGraph 会对整个图 SetPositions（跳到当前位置）→
  分离器 demux 循环重启、图的流时间归零，而导航模式的时间戳接着往后走 → 卡住（可怜的东西：光盘每次换片段都会选音轨 1101/1100）。
  修：图里有 IBDNavSource（导航模式）时不暂停、不 SetPositions，只让分离器在运行中切换。
- 根因 2（倩女幽魂暂停）：用户跳转截断缓冲时，CBDNavStream::Read 可能在等完数据、加锁之前被截断 → 读到 0 字节返回 E_FAIL →
  分离器 demux 循环结束 → 全部输出 EOS → EC_COMPLETE → MPC 当作播完暂停；再按播放 = STOP+PLAY（又一次图重启）。
  修：Read 加锁后若数据被截掉就继续等（不返回短读）。
- 保护：① demux 循环重启（停止/跳转）时 BDNavTimePacket 把第一个包重新映射到 0，并把时间锚点等按差值平移
  （IBDNavSource::ShiftStreamTime → CBDNavigator::ShiftStreamTimes）；日志 "splitter: graph restarted (stop / seek)..."。
  ② 导航没结束（!IsNavEnded）时收到 EC_COMPLETE → RequestRebuild（新图），不再暂停；导航读到 bd_read 错误时 m_bNavEnded=true。
  ③ demux 循环非正常结束写日志 "splitter: demux loop ended at byte ... (hr, read)"。

### P3-2 第七轮（2026-11-28 00:51 编译，待测）
用户确认（00:43–00:46 日志）：奥德赛、倩女幽魂（跳转不再暂停）、可怜的东西（菜单背景声音、正片、换音轨）都正常。
剩余：可怜的东西 searchlight→语言选择"闪一下"（原因未定）、主菜单背景出来后按钮晚 2 秒；倩女幽魂片头→主菜单仍略卡（无音轨→有音轨，仍重建图）。
- 按钮晚 2 秒：BD-J 菜单闸门把"按键后 1.5 s 以上才画出的菜单"当作光盘自己跳的、等视频播到读取位置（领先约 2 s）。
  可怜的东西 Xlet 在 ENTER 后约 2 s 才画主菜单 → 被拦。改为 5 s（BDNavigator::OnNotify 闸门条件）。
- 下一步候选：无音轨片段 → 有音轨片段不重建（需要图里预留音频链路），H264↔HEVC 仍重建。


## 2026-11-28 01:00 状态 / 待办 / AVS 调研
- 用户确认：可怜的东西完全正常流畅；倩女幽魂正常（片头英文→主菜单略卡 = 无音轨→有音轨重建图）；奥德赛、KARA 正常。
- P3 代码（遥控器面板、运行中切换、时间段时间戳等）尚未 push 到 GitHub（上次 push = b69bc93）。
- 待办：① 无音轨片段→有音轨不重建（预留音频链路 + 静音包）② H264↔HEVC 不重建（视频解码器带内换格式 + 渲染器重连 1080p8bit→2160p10bit）
  ③ BD-J 启动加速 ④ P3 打包（绿色版→确认→安装版）⑤ 长期：Java 21、代理 release 状态检查。
- AVS 调研（现有代码）：AVS3 视频已支持 —— uavs3d 1.2.81（ExtLib\uavs3d，FFmpeg CONFIG_LIBUAVS3D_DECODER=1、AVS3_PARSER=1，8/10bit），
  MPC Video Decoder CODEC_AVS3，TS 流类型 0xD4、MKV V_AVS3；不支持：MP4 里的 AVS3（MP4Splitter 无 avs3）、AVS2（CONFIG_LIBDAVS2_DECODER=0）、
  AVS+/CAVS（CONFIG_CAVS_DECODER=0）、AVS3 音频 Audio Vivid/AV3A、AVS3 高档次（uavs3d 只支持基准档）。
  参考：gitee zhengtianbo/FFmpeg-avs2-avs3（FFmpeg5 + davs2-10bit + uavs3d/uavs3e，TS/MKV）、其 mpc-hc 版（加了 CAVS/AVS2/AVS3）。


## 2026-11-28 AVS3 素材实测（E:\AI\MPC-BE-BDMenu，仅分析 TS）
- 《2022.CCTV.北京冬季奥运会开幕式8K.ts》167.8GB：PMT 节目1，视频 PID 256 stream_type 0xD4(AVS3)，音频 PID 257 stream_type 0x03(MPEG1 Layer2)。
- 《2026.CCTV.春节联欢晚会8K.ts》249.5GB：视频 PID 256 stream_type 0xD4 + registration descriptor "AVSV"，音频 PID 257 0x03(MPEG1 Layer2) + 语言描述符 chi。
- 两者视频序列头一致：profile 0x22（Baseline Main10，MPC/uavs3d 已识别的档次，不是"高档次"问题）、7680×4320（真 8K）、10bit、4:2:0、level_id 102、帧率 50fps。
- 用 PCR 测首 60MB 复用码率：约 114–116 Mbps（音频 MPEG1 L2 码率很低，基本等于视频码率）。
- 结论：这两个文件用的格式播放器已经全部支持（AVS3 Baseline Main10 视频 + MPEG1 Layer2 音频），不需要开发 AVS2/AVS+/AV3A/MP4封装 任何一项；
  用户反馈新版 MPC 已经有画面声音、只是卡顿，和分析结果一致（纯 CPU 软解 8K 10bit 50fps/115Mbps 对 6 核 12 线程笔记本/台式机 CPU 压力极大）。
- MPC 源码里 AVS3 的硬件解码表项是 HWCodec_None（MPCVideoDec.cpp 第553行），即代码本身就没有给 AVS3 留硬解路径 —— 市面上消费级显卡（N/A/Intel）均无 AVS3 硬解单元，
  中国广电芯片（海思/瑞芯微等机顶盒 SoC）才有，PC 用不上。
- 线程数：CMPCVideoDecFilter::SetThreadCount 默认用 CPUInfo::GetProcessorNumber()（逻辑核数，上限32），uavs3d 收到 thread_count=0 时也默认 av_cpu_count()，
  即已经在用满全部逻辑核心，没有"调大线程数"的优化空间。
- 对比用户提到的 9700X 50%占用的说法：未找到该具体测试来源；检索到的学术数据（PKU/JDL，i7-8700K 6c12t + RTX2080Ti 自研GPU解码器，8K intra 55fps/随机访问74fps）
  不是 uavs3d/FFmpeg 的纯 CPU 路径，不能直接套用。9700X（Zen5 8c16t 高频）与 9750H/10400（Coffee Lake 6c12t，笔记本还有散热墙）单核性能差距大概率超过2倍，
  加上核心数和持续频率差距，总算力差距可能到 4-6 倍，推断 9750H/10400 软解这两个文件很难做到完全流畅；AI 侧无法启动进程实测，建议用户自测时开任务管理器看 CPU/逐核占用率确认。


### 日志加强（2026-11-28 21:31 编译，随 BD-J 加载动画一起测）
- 光盘随机读延迟诊断：CBDNavigator::ReadTS 记录两次读取之间的墙钟间隔、单次 bdnav_read_ex() 耗时，超过 150ms 写日志
  "disc I/O: ... ms (possible seek stall)"（每次导航会话 200 条额度，图重建后补到 60）。
- 菜单出现判断过程：每次菜单从无到有都写一行 "menu plane: appears, 立即显示/等画面播到 (距上次输入 x ms, 待重建 0/1, 流时间 y s)"，
  方便定位倩女幽魂机械硬盘复测时"按键后几秒才画出菜单"被误判为"光盘自己跳的"的情况。
- 用户已复制一份倩女幽魂到机械硬盘准备多测；本轮机械盘测试日志（01:07/18:27）与固态硬盘那次字节位置完全一致，没捉到异常，等下次复现再看新日志。

## P4 BD-J 加载遮罩动画（2026-11-28 21:46 编译，待测）
方案 A（转盘图标）：CMainFrame::StartBDJLoadingAnim/StopBDJLoadingAnim + CChildView::DrawBDJLoading。
- 触发：OpenBDNav() 里 nav.Open() 成功且 nav.IsBDJDisc() 为真时启动（这一步在 UI 线程上，发生在耗时的 5–25 秒等待之前；
  该等待本身在 CGraphThread 工作线程里跑，UI 线程不卡，可以正常刷新动画）。
- 停止：OnFilePostOpenMedia()（MLS_LOADED 前一刻）和 CloseMedia() 顶部都会调用 StopBDJLoadingAnim()（幂等），覆盖成功/失败/用户中途关闭三种退出路径。
  衔接点刻意选在原来"隐藏 logo 背景"判断同一时刻（m_eMediaLoadState != MLS_LOADED 这个条件），遮罩消失和正常的 logo/黑场→视频切换走的是同一刀，不另外叠加过渡。
- 性能：每 90ms（约 11fps）只 InvalidateRect 一个约 360×230 的小矩形（不是整窗口）；背景改纯色填充（CChildView::OnEraseBkgnd 新增分支，跳过原来的 logo 位图绘制路径，比正常 loading 背景还便宜）；
  动画本体只有 2 个 Ellipse + 2 个 CDC::Arc + 2 行文字，一帧远低于 1ms。开始/结束各一次全窗口刷新（仅一次性，不进入循环）。
- 已知限制：仅在"打开时用工作线程"设置（默认开）生效时才能两头不误——如果用户关掉这个设置，等待会卡在 UI 线程，和现在的行为一样卡死，这个开关不是本次改的。
- 待确认：实际观感、文字位置、转速是否合适，等用户用奥德赛测过再定。


## P4 加载动画第二轮：修复居中和锯齿（2026-11-29 00:37 编译，待测）
- 居中 bug 根因：GetBDJLoadingRect 里手动加了 "-15" 的垂直偏移常量，且 DrawBDJLoading 的圆心位置用的是这个偏移后的框，没有按"圆
  + 两行文字"整体内容的实际高度来居中，偏移量是写死的，跟内容大小、窗口大小都没关系，必然偏上。
  改法：整体改用测量得到的文字高度（GetTextExtent）计算"圆+间距+标题行+间距+副标题行"的总高度，整体居中在客户区正中，不再有
  任何手写偏移常量；小窗口/大窗口/全屏用同一套计算，不会再跑偏。
- 马赛克感根因：原来直接用 GDI 的 Ellipse/Arc 画圆环和弧线，GDI 这两个函数不做抗锯齿，5px 粗的弧线转动起来边缘锯齿感明显。
  改法：换成现有的 SVG 矢量渲染（CSvgImage/nanosvg，播放器工具栏图标用的同一套），按 10 度一帧生成转盘（圆环+两段圆弧），背景色直接
  烘到 SVG 里输出不透明位图（不用考虑透明混合），缓存 36 帧，画的时候就是一次 BitBlt，比原来手动画线更便宜。在沙盒里用 resvg 预览确认
  转动方向、圆弧粗细、圆角端点都正常后再搬进 C++（BuildBDJSpinnerFrame，PlayerChildView.cpp）。
- 已核实："打开时用独立线程"设置默认开启，动画所在的等待发生在该线程里，UI 线程画动画不受影响；若用户关闭该设置，等待会卡在 UI 线程，
  这不是本次改动引入的限制。

## 调查：奥德赛主菜单按钮提前出现 / 倩女幽魂字拉长复现到固态盘
用户反馈：①奥德赛环球片头没播完主菜单按钮就出现，点 Play 后走 FBI+紫色 MPA 页才到正片；重试一次正常直接进正片；第三次片头播完却没出现按钮，不是必现。
②倩女幽魂英文淡出时拉长的问题，这次在固态硬盘上也出现了（之前只在机械硬盘上见过）。
- 查了当天 6 次奥德赛会话的完整日志（新加的 "menu plane: appears" 诊断）：**几乎每次**打开光盘后，TITLE 6（主菜单）一出现，日志都立刻记一条
  "shown immediately"、流时间 0.000s —— 也就是说"按钮在片头真正播放出来之前就被判定为可以立即显示"这件事，在几乎所有会话里都发生，
  不只是用户反馈出问题的那一次。无法从现有日志区分"这次显示没问题"和"这次显示提前了"的差别——两者记录的日志是一样的。
  推断：这是光盘自己的 Java 程序按自己的时钟在很早的时候就把按钮画好了（可能是在设计上允许的，预取/预渲染），而我们的画面因为缓冲/解码
  还没跟上，谁先谁后取决于当时系统的调度、磁盘缓存状态等，本质是播放器的解码进度和光盘自己时钟之间的竞争，不是一处可以直接改的逻辑错误。
  这次没有盲目去改"等待阈值"之类的参数，因为上几轮的经验是：改一个阈值很可能只是把问题挪到另一种时序上，不能确认是真的修复。
- 倩女幽魂固态盘复现：这推翻了"机械硬盘随机读延迟导致"的推测（上一轮的假设）。现有的 "disc I/O" 诊断只记录了 bdnav_read_ex() 的单次耗时，
  没有记录"画面实际显示的是哪个时间戳"和"菜单合成发生时的时间戳"两者的对应关系，不足以定位这个问题，需要专门加这部分对照日志，
  下一轮针对性采集。
- 下一步：由于这两个问题都是概率性、现有日志还不足以定位，建议：a) 保持现在这版日志级别，用户正常使用，下次复现时第一时间发日志（不需要
  专门机械盘复测）；b) 如果用户希望，可以先加"画面呈现时间 vs 菜单合成时间"的对照诊断，下一轮直接带着这份诊断去复现。


## 对照诊断加好（2026-11-29 00:56 编译，待用户测）
- CMainFrame::StartBDJLoadingAnim / StopBDJLoadingAnim 各加一行日志（"loading cover shown/hidden"），
  OnFilePostOpenMedia 的 MLS_LOADED 那一刻加一行（"MLS_LOADED (graph built...)"），
  CChildView::OnPaint 里加一次性标记（cover 隐藏后第一次真正走到正常画面绘制路径时记一行 "first real-video paint"）。
  这四行和原有的 "menu plane: appears"（CBDNavigator::OnNotify）写进同一个 bdnav.log，同一把锁、顺序写入 ->
  不需要精确时间戳，日志里几行的先后顺序本身就是事件发生的先后顺序，可以直接看"菜单合成"相对"加载遮罩消失/真实画面开始绘制"是先是后。

## 奥德赛日志复核结论（供下次回复用户参考）
翻了用户当天 6 次会话的完整原始日志（新增 "menu plane: appears" 字段），确认：
- 每一次会话，MENU 1 / TITLE 6（主菜单）事件触发时，日志都是 "shown immediately ... stream time 0.000 s"，无一例外。
  即"按钮在播放时间 0 秒时就被判定可以立即显示"这件事每次都发生，不是本次改动引入、也不是用户反馈那次才出现的异常。
- 代码里能免于"按住不发"（held-back）的条件是 GetStreamTime() > 0；但光盘刚开始播放的瞬间，流时间本来就还是 0（不是因为不需要按住，
  是因为还没真正开始播放）。所以"按钮要不要等画面先播到"这条判断，恰好在最需要它的开场时刻失效，每次都放行。
- 用户看到的"有时环球没播完按钮就出现、有时播完才出现"的差异，大概率不是光盘行为变了，而是："按钮早就被合成好了"这件事始终发生在后台，
  用户能不能在视觉上"看到"它抢先出现，取决于当时加载遮罩消失、真实画面开始绘制的那个时间点离播放时间 0 秒有多近——这段时间越短，
  用户越容易看到按钮叠在还没播完的片头上；这段时间长，用户看到的就是先有片头、后有按钮，像是"正常"的。这是读代码得到的推断，不是日志直接证明的事实，
  按用户要求的测试会用新加的 4 行日志进一步验证。
- 结论：和"编译后算重置了"没有关系，大概率是一直存在的代码问题（held-back 条件对"片头刚开始播放"这个时刻不生效），不是这几轮改动引入的新 bug。
  下一步看用户用新诊断复测后的日志，再决定要不要修这个判断条件。


## 修复：奥德赛主菜单按钮提前出现（2026-12-01 编译，待用户测）
根因确认（上一轮已有实锤，本轮修复）：`CBDNavigator::OnNotify` 里判断"菜单是否要按住不放，等画面先播到位置"用的条件是
`GetStreamTime() > 0`——这个值是 DirectShow 的播放时钟（从 Run() 起经过的时间），光盘刚开始播放环球/FBI 片头的
那一刻，流时间本来就还是 0，导致这条保护规则恰好在最需要它的开场时刻失效，每次都会按"立即显示"处理。

修复方案：不再用流时间是否 > 0 做判断,改用"这个 BD-J 加载周期是否已经真正画过一次非封面画面"这个更准确的信号。
- `BDNavigator.h`/`.cpp`：新增 `std::atomic<bool> m_bRealPaintSeen` 和 `SetRealPaintSeen(bool)`，`Open()` 里随其
  他状态一起重置为 false；`OnNotify()` 的 held-back 判断条件由 `GetStreamTime() > 0` 改为 `m_bRealPaintSeen.load()`，
  诊断日志同步加上这个新字段的值方便核对。
- `PlayerChildView.cpp`（`CChildView::OnPaint`）：封面显示分支（`m_bBDJLoadingShow` 为真）里调用
  `CBDNavigator::Get().SetRealPaintSeen(false)`；封面消失后走正常绘制路径、触发"first real-video paint"诊断的
  那一刻，紧跟着调用 `SetRealPaintSeen(true)`。新增 `#include "BDNav/BDNavigator.h"`。

适用范围：这条 held-back 逻辑只在 `p.argb_source` 为真时触发（即 BD-J 光盘的 ARGB 菜单覆盖层机制），纯 HDMV 光盘
没有这条路径,本来就不受影响,也不需要类似改动。倩女幽魂 1987/1990（纯 HDMV,bdj_detected=0）不适用此修复。

2026-12-01 已提交 full 编译,待用户用奥德赛复测确认片头期间按钮不再提前出现,同时继续观察常规场景（弹出菜单/正片内
按钮出现时机）是否因为这个条件改动引入新的回归（改动范围很小,只影响"流时间=0 且无用户输入"这一种组合,风险可控）。


## 本轮四项排查（2026-12-01 19:33 编译之后的实测日志复核）

### 1. 倩女幽魂2诊断——确认已覆盖，无需加代码
用户原意是"给倩女幽魂2也加上诊断方便定位"（不是把奥德赛的bug修复代码搬过去——那条修复只对BD-J生效，倩女幽魂
系列全部是纯HDMV，bdj_detected=0，不会走到那段代码）。核查结论：字幕拉长相关的诊断（轨道时间戳跳变检测、磁盘
延迟日志）都加在 BaseSplitter/BDNavigator 层，不区分具体是哪张盘，倩女幽魂1987/1990/3 三张盘已经自动全部覆盖，
不需要专门为倩女幽魂2改代码，直接测就能触发诊断。

### 2. 遥控器悬浮条在播放器不在前台时消失——确认是既有设计，非本轮引入的bug
`CMainFrame::BDRemoteUpdate()`（MainFrm.cpp）里：
```
const bool bForeground = (::GetForegroundWindow() == m_hWnd) || bOver || bDragging;
bShow = bForeground && (bOver || bDragging || bRecent);
```
播放器窗口不是前台窗口时直接强制隐藏悬浮条（避免悬浮条飘在其他应用窗口上方），切回播放器后 bForeground 立即变
true，悬浮条立即重新出现。日志实锤（多次会话都有）："remote panel hidden: player not in front"。这是一直存在
的设计意图，不是本轮代码改动引入的回归。是否要改（比如不在前台时也继续显示、或者加一个宽容延迟）待用户决定，
目前未改代码。

### 3. 巴黎最后的探戈——"the view"英文画面菜单提前出现，确认是HDMV完全没有"按住不放"机制，不是新bug
日志实锤（19:50:34 会话）：disc是纯HDMV（`titles=2 HDMV=2 BD-J=0`）。19:51:00 主放映playlist（00004.mpls，
3871.4s）刚加载，菜单就"shown immediately"出现（`menu plane: appears` 的 held-back 判断条件 `p.argb_source`
只对BD-J（ARGB覆盖层）为真，HDMV（调色板叠加）永远是 false，整条"按住不放"逻辑对HDMV从来不生效）。这和之前
为修KARA菜单延迟问题特意去掉HDMV等待机制是同一个设计决定，不是本轮改动引入的新问题，也不是"判断条件失效"
（和奥德赛的bug机制不同——奥德赛那条判断本来是要生效但条件写错了，这里是压根没有这条判断）。
如果要让HDMV也有一个"等到对应画面"的保护，需要新设计一套机制（目前没有），且有导致KARA类菜单延迟问题重新出现
的回归风险，工作量和风险都需要用户确认是否要做。

### 4. 夜班经理子菜单点击无响应——新增更深诊断（post-click事件窗口），现有日志已显示关键异常现象
19:58:47 会话完整复测："进入EPISODES子菜单"那一次点击（237,841）select=1 activate=1，紧跟一次全屏菜单平面更新
（确认成功进入子菜单）。但之后连续12次点击不同位置（249,892)(215,899)(887,939)(945,941)(746,931)(748,876)
(860,876)(1101,918)(831,930)(624,971) 等——**全部 select=1 activate=1（命中测试成功、激活请求都被接受）**，
但**没有任何一次触发菜单平面更新、也没有任何播放列表/标题切换事件**——即libbluray接受了这些点击并执行了"激活"，
但看不出任何内部反应。
已加诊断：`BDNavigator.h` 新增 `m_nPostClickEventBudget`，`Mouse()` 里点击触发 activate 成功后武装20个事件
的预算；`HandleEvent()` 里这个预算没耗尽时，哪怕是平时被过滤掉的高频事件（`UO_MASK_CHANGED`/`IDLE`，正常每秒
产生很多条、一向静默不记录）也会打一行 `"post-click: event ..."`，用来验证点击后disc内部到底有没有发生任何
反应（哪怕只是焦点切换没有画面变化）。下次复测子菜单点击无响应时，这些 post-click 事件行能告诉我们是"点击被
完全忽略"还是"点击确实触发了内部状态变化但没有对应的画面更新"（两者指向完全不同的根因和修复方向）。

2026-12-01 19:xx 已提交 full 编译，待复测。


## 本轮诊断补强（2026-12-01 20:3x 编译）—— 悬浮条保持现状，夜班经理+倩女幽魂字拉长诊断加强

### 用户决定：悬浮条切后台消失——保持现状，不改代码
已确认，不再处理这一项。

### 夜班经理——重要时序问题：上次复测实际还没用上post-click诊断
核查日志发现：用户19:57-19:59这次复测，实际运行的是19:33编译出的版本（只含奥德赛修复），而加了
post-click事件诊断的编译是20:08-20:10才完成的——也就是说这次复测的现象和结论都成立（点击子菜单
select=1/activate=1但没有任何画面反应，这个问题本身是真实、必现的），但上次新加的"点击后打开20个
事件的诊断窗口"根本没有被这次测试触发过（日志里搜不到任何"post-click:"字样）。这不是用户的问题，
是我这边编译/测试时序没对上，需要明确告知用户、避免误以为诊断已经验证过。

鉴于现象必现、用户不想反复测试，这次没有等用户用已编译好的post-click诊断再测一次，而是直接从现有
日志反推出一个更有针对性的根因假说，直接加对应诊断：
- libbluray的`bd_mouse_select()`返回值只是"点没点中某个按钮"的布尔值（0/1），**不是按钮编号**——
  我们现有日志的"select=1"每次都可能是命中了完全不同的按钮，也可能一直是同一个按钮，日志本身区分
  不出来。
- 但libbluray另外有一套"UO mask"（User Operation Mask）机制：光盘可以随时告诉播放器"现在禁止选择
  按钮/禁止激活按钮/禁止选择并激活"（对应位 0x10000/0x20000/0x40000）。这正好能解释"点击被接受
  （select=1 activate=1）但完全没有反应"——如果光盘在进入子菜单后的某个时间点把这个mask位设上了，
  即使我们的代码照常发送选择和激活指令，光盘自己的播放引擎也会按规则忽略。
- 现有代码里`BDNAV_EV_UO_MASK_CHANGED`事件被无条件当噪音过滤，从不记录（每秒触发很多次，之前认为
  没有价值）。这次改为参照`KEY_INTEREST_TABLE`的写法：只在这个mask值**真正变化**时记一行日志，并
  解码出"select被屏蔽/activate被屏蔽/select+activate被屏蔽"三个关键位（明确标注"点击可能被静默拒绝"）。
  `BDNavigator.h`新增`m_uoMask`成员（Open()时重置为-1）。
- 上一轮加的post-click短窗口诊断（点击后临时放开被过滤的高频事件）仍然保留，这次新增的UO mask
  变化日志**不受那个窗口限制**，任何时候mask变化都会记录，覆盖面更广。

下次复测只要走一遍"进EPISODES子菜单→反复点击"流程，新日志就能直接告诉我们：点击后mask有没有发生
变化（如果变了，且解码出select/activate被屏蔽，根因基本锁定；如果mask没变化，说明是另一个原因，
需要继续查，比如select()到的是否真的是不同按钮）。

### 倩女幽魂1 字拉长——现有数据复核+新增两项针对性诊断
查了最近三次（今天20:16-20:19）倩女幽魂1987测试日志：三次会话都很短（播放了37-90秒），而且全程
**字幕是关闭的**（disc pg off），根本没有走到会触发PG字幕轨道的代码路径，所以这三次测试里没有任何
拉长相关的新日志，不是诊断没生效，是这几次测试还没放到字幕启用、也没播到容易出问题的片段。

但11月30日21:35那次（字幕是开启状态的）那次测试已经留有大量数据：短短约5分钟内，字幕轨道（track
4768）在clip 11和clip 15里连续发生了**13次**时间戳跳变，跨度从4.1秒到16.6秒不等，而且密集出现在
clip 15（111秒到263秒这段原始片内时间里）。重新核对这些跳变和磁盘慢读取（disc I/O stall）日志的
对应关系：只有大约一半的跳变发生前后几秒内能看到明确的磁盘延迟尖峰，另一半跳变附近没有对应的磁盘
延迟记录——这和之前"倩女幽魂3两次拉长都伴随磁盘延迟"的结论不完全一致，说明磁盘延迟可能只是诱因之一，
不是唯一根因，或者现有的磁盘延迟诊断本身有盲区没抓全。

针对这个新认识，加了两项更有针对性的诊断（而不是泛泛"再测一次看看"）：
1. **跳变日志加上读取字节量**：`BaseSplitter.h`新增虚函数`OnBDNavAvailableBytes()`（默认返回-1），
   `MpegSplitter.h`里重写成转发到`IBDNavSource::GetAvailableBytes()`。跳变日志现在会带上"读取了
   多少MB"这个和disc I/O日志完全同口径的数字，以后核对磁盘延迟和跳变是否同时发生，不用再靠时间戳
   估算，直接比较这个数字就行，精度更高。
2. **新增周期性字幕滞后采样（不是等跳变超过阈值才记）**：`BaseSplitter.h`新增`m_dwBDNavLagLogTick`/
   `m_nBDNavLagTraceBudget`，`BaseSplitter.cpp`的`BDNavTimePacket`里，只要当前是字幕轨道的包、且
   已知音视频最新时间，每隔2秒就记一行"字幕轨道现在落后音视频多少秒"，不管有没有触发跳变阈值。这样
   下次字幕拉长复现时，日志里能看到**跳变发生之前**滞后量是怎么变化的——是慢慢攒起来的（说明demux
   速度本身跟不上，和瞬时磁盘延迟没直接关系），还是本来很小突然跳变（支持磁盘延迟瞬间冲击的假设）。
   这两种情况的真实根因和修法完全不同，光靠"跳变时读了多少MB"这一个数字区分不出来，必须要有变化过程。

2026-12-01 20:3x 已提交 full 编译。下次复测：夜班经理走一遍子菜单点击流程；倩女幽魂1（或1987/1990/3
任一部）记得**打开字幕**再播，尽量放到2分钟以上（覆盖clip 11/15附近），这样才能让新加的两项诊断真正
发挥作用。


## 编译失败排查（2026-12-01 20:30 那次 build_failed，与本轮诊断改动无关，是更早的潜伏缺陷）
错误：`BDNavigator.cpp(633,40)` `error C2065: "m_bJumpEventPending": 未声明的标识符`（共4处：633/634/637/829行）。

根因排查：这个变量从11-26（P2阶段早期开发）起就在 `BDNavigator.cpp` 里使用（"有跳转事件时不再为'无事件
跳变'另加标记"），但头文件 `BDNavigator.h` 里从来没有正式声明它——是个已经存在很久的潜伏缺陷，不是本轮
诊断改动引入的新问题。推测一直没暴露是因为这些轮次的编译基本都是增量编译，`BDNavigator.cpp` 没有被改动
就不会重新编译；这次因为给 `BDNavigator.h` 加了 `m_uoMask`（第2项诊断），头文件变化强制了这个翻译单元
完整重新编译，才第一次把这个缺陷照出来。

修复：在 `BDNavigator.h` 里补上声明 `bool m_bJumpEventPending = false;`（紧跟在用法、含义相近的
`m_bUserJumpPending` 旁边），并在 `Open()` 的状态重置块里加上跨会话清零（和 `m_bUserJumpPending` 同一
处理），避免旧会话的脏值带进新打开的光盘。

2026-12-01 20:3x 已重新提交 full 编译。


## 本轮：倩女幽魂2字拉长数据分析 + 夜班经理暂停/播放双击效果排查（2026-12-01 21:4x 编译）

### 一、倩女幽魂2字拉长——现有诊断已捕捉到有效数据，分析结论推翻了"磁盘延迟直接导致跳变"的简单假设
这次倩女幽魂2测试（字幕开启、播了几分钟）产生了本阶段最完整的一组数据：两次跳变（24.031→28.096秒，
28.096→39.608秒，delta分别4.065秒和4.315秒），前后都有"字幕滞后量"的周期采样（每2秒一次）。核对下来：

- **跳变前**：lag（字幕落后音视频的量）一直在 0.000~-0.083秒 之间，几乎为零，没有任何"逐渐攒起来的滞后"
  迹象。
- **跳变后**：lag 同样迅速回到接近零（-0.042秒），不是"滞后很大、慢慢追回来"的曲线。
- 跳变前后最近的磁盘慢读取记录（disc I/O stall）在时间上并不紧邻（有几秒到十几秒的间隔），不是"跳变那一
  刻刚好撞上一次读取卡顿"。

**这推翻了"磁盘读取延迟让字幕轨道落后、追上数据时产生大跳变"这个假设**——如果真是demux被磁盘拖慢，应该能
看到lag在跳变前有一段爬升的过程，但数据显示lag始终很小，跳变是"瞬间"发生的，不是"累积"出来的。

**新假说**（本轮提出，需要代码进一步验证，尚未改动任何行为）：PG字幕流在源盘制作上本身就是"稀疏"的——
一条字幕显示几秒后，下一条字幕的PTS自然会比上一条晚上数秒（这期间画面本该没有字幕），这是完全正常的编码
特性，不是异常。现有的"跳变"日志记录的其实就是这类正常的空档，delta的数值（4秒多）很可能和用户视觉上
"字幕拉长了多长时间"直接对应——如果播放器的字幕渲染逻辑是"收到新的PG包才刷新画面"而不是"每条字幕自己的
duration到期后主动清除"，当demux因为任何原因（不一定是磁盘延迟，也可能是读取节奏/clip切换）把下一个PG包
（或显式的清除指令）送迟了，上一条字幕就会一直挂在画面上，直到新包真正到达——这正是"拉长"的直观表现。
如果这个假说成立，根因就不是"时间戳算错"，而是播放器字幕渲染缺少自己的到期清除机制，完全依赖下一包驱动。

这个假说比之前"纯粹磁盘延迟"的假设更精确，但还需要去看字幕渲染管线代码（RenderedHdmvSubtitle等）确认现状
后才能决定是否要改。本轮没有动这部分代码逻辑，只是基于已有诊断数据做的分析，供下一步参考。已有的"MB读取量
对照"和"周期性滞后采样"诊断已经证明有效（这次数据就是靠它们得出上述结论的），继续沿用即可，暂不需要再加
新的跟踪字段。

### 二、夜班经理"菜单界面暂停时点击菜单区域出现暂停-播放-暂停"——找到关键日志证据，加了状态变化诊断
核查最新会话日志（21:33-21:36），确认现象的日志签名：21:34:58这一秒内连续两次点击（(367,1040)和
(533,1017)，都是select=1 activate=1），**第一次点击没有触发"disc command while paused -> play"，第二次
点击触发了**。这说明：在这两次点击之间，播放器的状态从"非暂停"自己变成了"暂停"——不是点击本身的直接后果
（点击只会在"确实处于暂停"时才调用恢复播放），而是中间发生了某个会自动把图设成暂停的动作。

排查了所有会调用真正暂停(`CMainFrame::Pause()`→`m_pMC->Pause()`)的代码路径，找到一个结构上最可疑的候选：
`OnFilePostOpenMedia()`（每次图构建完成后都会调用）里有一段根据`s.nLoops`和`s.nCLSwitches & CLSW_OPEN`
两个条件决定"新图构建好之后自动播放还是自动暂停"的逻辑——如果条件判断落在"自动暂停"分支，相当于图刚重建
好就被自动设成了暂停状态。但现有日志里这次切换（clip 9 continuation）没有看到"rebuild graph"这类真正重建
图的迹象，所以这条路径是否真的被触发，光凭现有日志还看不出来，只是结构上一个合理的怀疑对象，**没有足够
证据直接改代码**。

**已加的诊断**（覆盖"任何路径"而不是只赌一个猜测）：
- `CMainFrame::Run()`和`CMainFrame::Pause()`（这是整个播放器里唯一真正调用`m_pMC->Run()`/`m_pMC->Pause()`
  的两个函数，所有其它调用点，包括`OnPlayPlay`/`OnPlayPause`/`OnFilePostOpenMedia`等，最终都会走到这里）
  里，当BD导航活跃时各加一行日志，记录"play state -> running/paused"以及切换前的状态值。这样无论是哪条
  代码路径触发了状态切换,都会被一行日志捕捉到,不需要猜中具体是哪一行代码。
- `OnFilePostOpenMedia()`里原来那段"自动播放 vs 自动暂停"的分支各加一行日志，明确标注新图构建完成后实际
  走的是哪一条（以及走"自动暂停"分支的原因：CLSW_OPEN 或 nLoops<=0）。

下次复测只要重复"暂停时点菜单区域"这个操作，新日志会把完整链条摆出来：点击→（如果命中）resume→（如果
发生图重建）new graph ready → auto-play/auto-pause → Run()/Pause() 的真实调用时刻和前后状态。不需要用户
刻意配合，日志自然会把因果链条记录下来。

2026-12-01 21:4x 已提交 full 编译。


## 纠正：倩女幽魂2的问题不是字幕，是片头警告画面本身（2026-12-01 22:xx）
用户纠正：之前几轮我一直在查字幕轨道（track 4768）的诊断，方向完全错了——用户反馈的"拉长"是片头一大段
警告英文字（烧录在画面里的文字，不是外挂PG字幕），具体是"第三部分"的英文字，和字幕系统毫无关系。

### 重新定位后的发现（有力证据，但尚未100%证实是"视觉上会冻结"）
翻查了倩女幽魂全系列（1987/1990/1991）几十次会话的完整日志：**几乎每一次打开任意一部倩女幽魂，片头刚建好
图之后，都会在"磁盘读取位置13.5秒、已读6.0MB"这个完全相同的点卡住9.6~10.1秒**，之后还跟着一串0.3~1.8秒的
小卡顿，一直持续到这段片头接近结束（约28秒处）——这个模式精度高到不可能是随机的磁盘寻道延迟，30多条记录
几乎像是同一个模板。

查了这段"卡顿"对应的clip：是一个**纯视频、完全没有音轨**的H.264片段（图里连音频渲染器都没有），这正好是用户
说的"警告文字画面"。现有的"disc I/O: possible seek stall"诊断测的是"两次读取调用之间隔了多久"，但这个指标
**分不清两种完全不同的情况**：①磁盘真的卡住在干等；②分离器自己的"读取不超前播放2.5秒"限流机制（代码里
`BDNAV_MAXAHEAD`）正常生效、只是暂停读取而已——如果是②，画面应该不受影响（渲染器缓冲区里还有存货），
用户根本不会看到任何异常；只有真的发生①、或者缓冲区在限流期间被耗尽，画面才会卡住/定格，才会被用户看到
"文字拉长"。现有日志没法区分这两种情况。

**已加的诊断**（纯日志，不改行为）：给这两条"disc I/O"日志都加上了"video delivered to %.1f s"字段——
这是分离器已经送到视频输出管脚的最新时间点，和限流机制比较的是同一个值。`BDNavReader.h`新增
`GetDeliveredVideoNow()`，`BDNavigator.h`/`.cpp`新增`GetDeliveredVideoTime()`转发。下次这段警告画面再卡顿
时，新日志能直接告诉我们：如果这个值在卡顿期间还在正常往前走，说明只是内部限流、画面没冻结（和用户反馈矛盾，
需要再排查别的方向）；如果这个值也跟着卡住不动，就实锤了"分离器限流导致渲染器真的断供、画面冻结"。

2026-12-01 22:xx 已提交 full 编译。下次复测倩女幽魂任意一部（1987/1990/1991 皆可，现象不区分哪一部）走到
片头第三段警告文字附近，新日志会给出决定性数据。

## 夜班经理暂停-播放-暂停"双击效果"——根因已定位并修复（2026-12-01 22:xx）
用户反馈：菜单界面暂停时点击菜单区域会出现暂停→播放→暂停的双击效果，其余区域不会。

### 根因（有确凿日志实锤，已修复）
上一轮加的`Run()`/`Pause()`状态变化诊断精准捕捉到了现象：同一次点击，日志先记一行
"player: play state -> running (was 1)"（我们自己的恢复播放逻辑正确执行），**几乎同一时刻紧跟着一行
"player: play state -> paused (was 2)"**（state=2即刚才明明是running，却又被重新暂停）——说明不是点击
本身的直接后果，是点击处理完之后，几乎立刻有另一条代码路径把图重新设成了暂停。

追查`CMainFrame::OnLButtonDown`/`OnLButtonUp`发现了架构性漏洞：
- `OnLButtonDown`里，点击命中BD-J/HDMV菜单按钮时直接`return`（恢复播放后返回），**从不设置`m_bLeftMouseDown`
  这个全局标志为TRUE**。
- `OnLButtonUp`里，`if (!m_bLeftMouseDown) { return; }`这一行本应保护"按下时已经被菜单处理掉的点击，抬起
  时不要再额外处理一次"——**但这个判断只有在`m_bLeftMouseDown`确实是FALSE时才生效**。
- 而`m_bLeftMouseDown`是**全局共享的单一标志**：如果在这次菜单点击之前，用户点过画面上任何一个**普通
  区域**（非菜单按钮）的左键，那次普通点击在`OnLButtonUp`里走的是`AssignedMouseToCmd(MOUSE_CLICK_LEFT, 0)`
  分支——**这个分支触发命令后直接`return`，从未把`m_bLeftMouseDown`清回FALSE**（MPC-BE基础代码里本来就有
  的疏漏，不是本项目改动引入的，只是被BDMenu这条新增的"菜单点击提前return"路径放大暴露了出来）。
- 默认按键绑定（`AppSettings.cpp`）里，左键单击（`wmcmd::LDOWN`）默认就绑定到`ID_PLAY_PLAYPAUSE`（播放/
  暂停切换）。
- 结果：只要`m_bLeftMouseDown`曾经被普通点击弄成"卡死在TRUE"，之后**每一次**点菜单按钮，按下时被菜单正确
  处理（可能顺带恢复播放），**抬起时`if (!m_bLeftMouseDown) return;`这道保护形同虚设**（因为标志是脏的
  TRUE），代码继续往下走到`AssignedMouseToCmd`分支，又额外触发了一次默认的"播放/暂停切换"命令——把刚刚
  恢复好的播放，立刻又给切回暂停。这完全符合用户描述的"暂停-播放-暂停、像双击"的直观感受（本质是一次点击
  被处理了两遍：按下当菜单点击处理一次，抬起又被当成普通播放器左键处理一次）。

### 修复
`CMainFrame::OnLButtonDown`里，BD-J/HDMV菜单成功处理点击的分支，`return`之前显式把`m_bLeftMouseDown`清为
`FALSE`，确保这次点击的`Up`事件能正确命中"该点击已被完全处理"的保护，不会再落到默认左键命令分支。改动范围
很小，只影响"点击被BD导航菜单处理"这一条路径，不触碰MPC-BE原有的普通左键点击逻辑。

2026-12-01 22:xx 已提交 full 编译，待用户复测确认这个双击效果消失、同时常规播放场景（非菜单区域的普通
左键点击/双击全屏等）不受影响。


## 本轮三项核对（2026-12-01 22:4x）

### 一、巴黎探戈——用户决定不处理，维持现状
已确认，这一项到此结束，不再排查。

### 二、倩女幽魂"文字拉长"——用户纠正定位后，找到了确凿实锤证据，根因已100%查明
用户纠正：这不是字幕问题，三段片头分别是①warning警告文字 ②Arrow Video片头 ③"the view..."，**拉长发生在
第三段切换到动态主菜单的那个瞬间**，是视频画面本身烧录的英文字（第三段结尾的文字）被拖长，和外挂字幕完全
无关（之前几轮我一直在查字幕轨道诊断方向错了）。

重新定位后翻查日志，找到了精确、可重复的实锤：这个"切到动态菜单"的瞬间，正是之前文档里记录过的
**"H.264↔HEVC 切换仍重建"**那个已知问题——"the view..."等三段片头都是 H.264 编码、无IG交互层，紧接着的
动态主菜单（`00001.mpls`，6168.2秒，HEVC编码、IG:1）编码格式不同，必须完整重建播放图（不能像之前做的"片段
内换音轨"那样带内平滑切换）。

**关键更新**：之前（上一轮摘要）评估这个重建"耗时仅约1秒、无明显卡顿感知"、因此判断"投入产出偏低，暂不
单独立项"。**这个判断是错的**——本轮用两份独立日志核对（11-30 22:59:06→22:59:10，以及12-01 21:32:58→
21:33:02），`stream: end of graph segment`到`player: MLS_LOADED`（新图建好）之间，**两次测量结果一致：
都是整整4秒**，不是1秒。这4秒期间，视频渲染器上一直冻结着旧图最后一帧画面——也就是第三段片头结尾那一刻
的画面，刚好就是用户说的"英文字"——冻结4秒，视觉上就是这段文字比正常显示时长多停留了4秒，正是"拉长"的
直观感受。这是迄今对这个bug最清晰、最直接的因果解释，不再是推测。

**决策点（需要用户选择）**：鉴于实测结果（4秒明显可感知的冻结，不是原来以为的1秒内难以察觉），这个优先级
评估基础已经变了，建议重新考虑是否要开发"H.264/HEVC切换不重建"（工作量预估是"无声片段预留音频通道"那个
已完成项目的约2倍，涉及视频输出管脚重新连接分辨率/色深变化，风险更高）。已在对话中征求用户意见，等待回复。

本轮未改任何代码（纯粹是重新分析已有日志得出的结论，不需要新诊断验证）。

### 三、夜班经理 EPISODES 子菜单点击无响应/无法回退——进一步诊断（代码已加，待复测）
核实复测日志（22:33:05会话，已经用上`m_bLeftMouseDown`修复版本）：进入EPISODES子菜单后，连续7次点击不同
坐标，**全部 select=1 activate=1**（命中测试成功、激活请求都被接受），但**没有任何一次后续出现"menu plane:
update"日志**——不仅是用户点击的那个按钮没反应，整个菜单动态层（包括之前一直在刷新的鼠标悬停高光/缩略图
动画）从进入子菜单那一刻起就完全停止刷新了。而且这期间 UO_MASK 从未发生变化（已排除"光盘用操作屏蔽阻止点击"
这个假设——之前怀疑的方向被这次数据否定了）。

鉴于命中测试（select=1）和激活请求都"成功"却没有任何画面或内部事件反应，新怀疑方向是：**我们用来把屏幕坐标
换算成光盘菜单坐标的缓存几何信息可能是陈旧的**——即进入子菜单后，如果光盘端的IG（交互图层）停止发送更新通知，
我们缓存的"菜单平面尺寸/可见性/边界框"就会停在切换子菜单之前的状态，而光盘内部真实的按钮布局可能已经变了，
造成点击换算出的坐标送给libbluray后"命中"的是陈旧布局里凑巧还成立的某个点，但这个点对新布局已经没有实际
意义（所以activate"成功"但什么都不触发）。

**已加的诊断**：`CBDNavigator::Mouse()`里，每次点击的日志行除了原有的 select/activate 外，新增当时我们
缓存的菜单平面尺寸、可见性标记、边界框四个数值，可以直接看出点击那一刻我们用的几何信息是不是停留在旧值。
下次复测只要再走一遍"进EPISODES子菜单→点击某一集/回退"，新日志能直接告诉我们这个猜测对不对（如果平面可见性/
边界框确实在进入子菜单后再也没变化过，就实锤了这个方向；如果有变化但还是点不动，需要继续往别处查）。

2026-12-01 22:4x 已提交 full 编译。


## 纠正：倩女幽魂字拉长的归因错误（2026-12-01 23:xx）
用户纠正：倩女幽魂有两处"不重建"缺口，是两件不同的事——①片头→菜单 ②菜单→正片。H.264↔HEVC指的是②
（用户反馈几乎无感知），真正造成"文字拉长"的卡顿是①（片头→菜单），上一轮我把H.264/HEVC（实测4秒）的
结论错误地套用到了①上面，这是我的理解错误，已更正。

### 重新核对两处转场，用日志实锤区分清楚
- **转场②（菜单→正片，H.264↔HEVC，用户反馈无感）**：日志实锤（12-01 21:32:58会话）：点击菜单后先出现
  `TITLE 1 (HDMV)`（不是菜单的TITLE 0，是新的正片标题），紧接着`PLAYLIST 1 00001.mpls (6168.2 s, 13
  chapters) [format change -> rebuild graph: other video codec]`——13章节、6168秒（约1小时43分）的播放
  列表，是正片本身。重建耗时确认约4秒（`stream: end of graph segment`到`player: MLS_LOADED`）。用户反馈
  无感，推测是因为这个转场发生在"点击Play确认进入正片"这个操作之后，用户本来就有加载心理预期，4秒冻结
  不会被当作异常。

- **转场①（片头→菜单，真正造成拉长的那个）**：日志实锤（12-01 22:35:06会话）：片头（H.264、无音轨）
  结束，`event TITLE 0 (HDMV, interactive)`（菜单标题）和`menu plane: appears`（菜单按钮IG层已经出现、
  可点击）都先发生，但紧接着的`event PLAYLIST 1 00001.mpls (35383.7 s, 1 chapters) [format change ->
  rebuild graph: the graph has no audio]`触发了一次完整的图重建——**菜单需要音轨而片头没有音轨**，格式
  不兼容，必须重建。从"end of graph segment"到"player: MLS_LOADED"（新图建好、真正的菜单背景视频+音轨
  开始播放）实测**4-5秒**（三组独立日志交叉验证一致，不是旧文档估计的约1秒）。

  **关键发现**：菜单的IG交互按钮层（`menu plane: appears`）比视频画面提前4-5秒就先显示出来了，而这4-5秒
  期间视频画面依然冻结在片头最后一帧（也就是用户说的第三段"the view..."结尾的英文字画面）上，直到新图
  （含音轨）建好才真正切换到动态菜单背景视频。**这正是"文字被拉长"的直接成因**：按钮已经能点了，但背景
  画面却定格在原地4-5秒才消失，给人"这段文字显示时间变长了"的直观感受。

这是对转场①现象最精确的因果解释，不再是推测。本轮未改任何代码逻辑（上一轮已加的"video delivered to
X s"诊断字段已经足够支撑这个结论，重新读取现有日志得出，不需要新增诊断）。

### 待决策（沿用上一轮但归因已纠正）
之前因归因错误而提出的"是否要开发H.264/HEVC不重建方案"这个决策问题，**对象应该改为"片头(无声)→菜单(有声)
不重建"这一项**（即更早文档里已经记录过的"倩女幽魂片头无声→主菜单有声 不重建（约2天工时）"），不是
H.264/HEVC切换那一项（用户确认无感知，不需要投入）。这个决策仍待用户表态：现在已知实际冻结是4-5秒（比
旧估计的1秒严重低估），是否要投入约2天工时去做"无声片段预留音频通道、到有声片段再带内切换"的方案（有
音画同步/HDMI音频直通切换杂音/音轨列表假"静音"轨道需隐藏的已知风险）。

## 夜班经理 EPISODES 子菜单彻底排查（2026-12-01 23:xx 编译，待复测）
用户纠正：没有"回退按钮"这回事——真实现象是进main菜单→点EPISODES子菜单，显示4/5/6可选（高亮/可点），
但**此后所有点击（不限于回退，所有操作）彻底没有任何反应**。此前几轮诊断方向不对，需要先搞清楚这张盘
真实的菜单结构，再针对性补充诊断。

### 重新核对日志，搞清楚真实结构
翻查完整会话（22:33:05）的TITLE/PLAYLIST/MENU事件：**整个会话只有一个交互标题`TITLE 0 (HDMV,
interactive)`，背后只有一个巨大的播放列表`PLAYLIST 6 00006.mpls`（25070秒、501章节）**——这501个章节
大概就是对应全剧每一集/每个入口点的跳转位置，EPISODES子菜单的"4/5/6"应该是靠章节跳转（chapter seek）
实现，不是切换到别的TITLE或PLAYLIST。

点击序列复核（点进EPISODES子菜单那一次点击，6054行）：这次点击之后**确实触发了一次`menu plane:
update`**（box从主菜单变成`(0,688)-(1289,1080)`——明显是切换到了子菜单页面），证明"进入子菜单"这一步
本身是成功的，画面也确实换了。但**从这之后，连续7次点击（命中测试select=1、激活请求activate=1全部
"成功"）——没有再出现一次`menu plane: update`，也没有任何TITLE/PLAYLIST/SEEK/CHAPTER事件**。换句话说：
从libbluray上报的信息来看，这7次点击的"activate"都没有产生任何可观察的内部效果——既没有画面变化，也
没有发出任何我们会记录的事件。

**已排除**：UO操作掩码（UO_MASK_CHANGED）从会话开始到结束只出现了一次（会话最开始的初始值），之后再未
变化过，可以排除"光盘用UO掩码阻止了这些点击"这个假设。
**本轮排除的上一个假设**：几何坐标缓存漂移（上一轮怀疑点击映射用的缓存几何信息是陈旧的）——HDMV的IG
交互层尺寸固定为整个视频帧分辨率（1920x1080），不会随子菜单切换而改变大小，所以"几何尺寸漂移"这个机制
在HDMV上不成立，这个方向基本排除。

### 新的核心问题与诊断
现在唯一能确认的是：activate调用本身返回"成功"（r2=1），但看不出libbluray内部到底有没有真正执行了什么。
这可能是：①disc的按钮命令对象（Button Command Object）执行时的某个前置条件判断失败、静默不生效（可能
跟GPR寄存器状态、分级权限PSR等有关，这类问题超出播放器层能直接干预的范围）；②或者libbluray内部确实
发生了状态变化（比如片内跳转），但我们的事件循环没有覆盖到对应的事件类型，没被记录下来。这两种可能性
指向完全不同的方向，需要用新数据区分。

**已加诊断**：`CBDNavigator::Mouse()`里，每次点击的日志行新增"激活前后的片内播放位置（title position,
90kHz换算成秒）"和"章节号"对比（`bdnav_tell_time`/`bdnav_get_current_chapter`，在调用激活指令前后各采样
一次）。这个诊断直接回答："点击激活后，光盘内部的播放位置/章节到底有没有发生哪怕一点变化"——
- 如果位置和章节在activate前后完全没变化：实锤"这个按钮的激活命令在disc内部什么都没做"，根因在光盘自身
  的按钮逻辑或者前置条件，需要进一步用bdnavtest工具单独复现、细看。
- 如果位置或章节悄悄变了但我们完全没捕捉到对应事件：说明是我们的事件监听有遗漏，需要去查是不是有未处理
  的事件类型，或者需要主动轮询而不是只等事件推送。

2026-12-01 23:xx 已提交 full 编译。下次复测走一遍"主菜单→进EPISODES子菜单→点击4/5/6任意一个→点击任何
其他区域"，新日志的"title pos / chapter"对比数据能直接告诉我们该往哪个方向继续查。


## 本轮结论：两项关键验证结果（2026-12-01 23:5x，纯分析，未改代码）

### 一、夜班经理 EPISODES 5/6 点不动——用户用键盘复测后，证据已经指向光盘本身的授权缺陷
用户关键复测：**用键盘方向键导航，字幕(subtitle)那一项可以正常选中并激活；但导航到剧集4/5/6，键盘同样
无法激活5/6；鼠标直接点默认选中的4有效**。

这个结果让排查方向发生了质的变化：键盘按键完全不经过"屏幕坐标→光盘平面坐标"的换算（之前几轮怀疑的
几何缓存漂移、UO掩码屏蔽、点击坐标映射错误等所有"播放器侧"假设，全部是针对鼠标点击这条路径的），而
**键盘路径和鼠标路径在"剧集5/6失效"这件事上表现完全一致**——两条完全独立、互不relate的代码通道，
对同样几个按钮得到同样的失效结果，这基本排除了"是我们播放器代码某处出错"的可能性。唯一合理的解释是：
**这张碟（文件名本身标注"DIY双语字幕"，是爱好者自制/二次压制的碟）在剧集5/6这两个按钮的授权（按钮命令
对象）上本身存在缺陷**——常见的DIY重新压制流程里，菜单模板是通用的，但每一集的具体跳转目标（章节号/
播放列表号）需要按集定制，容易在小部分集数上出错或遗漏，而默认选中的按钮（4）和字幕选择按钮因为是模板
自带、测试过的部分，能正常工作。

这个结论没有办法在播放器代码层面"修复"——我们没有能力修改光盘自带的按钮命令逻辑，这是编码问题而不是
播放bug。建议到此为止，不再投入更多诊断或开发时间在这个方向上，除非用户希望进一步通过比对同系列其他
碟片/或用其他播放器交叉验证来彻底确认（但现有证据已经相当充分）。

字幕按钮"鼠标扫过无光"这个次要现象（用户之前反馈）：既然键盘能正常选中并激活，说明这个按钮本身功能
正常，只是鼠标悬停的命中测试在这个特定按钮位置可能没有对上（可能是按钮区域偏移、或者该按钮没有启用
鼠标悬停高光这个光盘设计选项）。这是纯视觉层面的小瑕疵，优先级低，暂不单独处理。

### 二、倩女幽魂"文字拉长"——第3次独立复现，数据链条进一步完善，并带出一个新的、更深层的关联猜想
用户纠正后的精确描述：第三段片头（"the view..."）**下半部分的英文字本身发生上下拉伸拖影**，然后画面
卡顿1-2秒，才进入带视频动态背景+音乐的完整主菜单。

本轮第三次独立会话复测（23:51:31这次）的数据和之前两次完全一致：
- `end of graph segment`(23:51:56) 到 `player: MLS_LOADED`(23:52:00) 之间，**仍然精确是4秒**（第三次
  独立测量，三次结果高度一致：4秒是这个重建步骤的稳定耗时，不是偏差）。
- 新加的"video delivered to X s"字段证实：前面那一大段"磁盘慢读取"(13.5秒→28.1秒这段)期间，送到画面
  的视频时间始终紧跟着播放进度（从未出现明显落后），说明**那段磁盘读取慢不会造成可见卡顿**——之前怀疑
  的"磁盘延迟直接拖慢画面"这个机制在这里被进一步证伪，真正100%造成冻结的只是后面紧跟着的4秒完整重建
  （`stream format changed -> rebuilding the playback graph`）。

**新猜想（尚未验证，解释了"文字拉长"和"4秒冻结"为何总是一起出现）**：用户描述的现象是"文字先被拉伸
拖影，然后才卡顿"——这个顺序提示，拖影可能不是独立的问题，而是**解码器在片头视频片段被强制截断末尾
（为了触发图重建）时，最后几帧因为视频数据不完整（拿到了不完整的GOP/参考帧）而产生的解码级花屏/拖影
伪影**，紧接着才是整个图被拆除重建的4秒黑屏/冻结。换句话说，"文字拉长"和"4秒冻结"可能是同一个根因
（"片头无声→菜单需要音轨，格式不兼容必须截断重建"）在时间上连续出现的两个视觉表现，不是两个独立问题。

这个猜想目前没有办法通过现有的播放器层日志进一步验证——它涉及视频解码器内部（LAV/MPC Video Decoder）
处理不完整末尾GOP时的具体行为，我们的诊断目前只到分离器(splitter)和图管理层面，够不到解码器内部。
继续加日志验证这个猜想，需要更重的工具（比如用bdnavtest的dump功能单独导出这段片头视频的原始TS数据，
再用外部工具分析比特流本身是否在截断点确实缺了数据），工作量和现有"纯日志"诊断不是一个量级。

**对之前决策问题的更新**：如果"文字拉长"真的是"片头无声→菜单"重建问题的一个视觉副作用（而不是独立
问题），那么开发"无声片段预留音频通道、带内平滑切换"这个方案（之前评估约2天工时），**一次性同时解决
两个现象**（4秒冻结 + 文字拉伸拖影），不是只修一个问题——这让这项投入的性价比比之前评估时更高一些。
仍然是用户决策，是否现在就立项开发。

本轮未新增/修改任何代码（结论来自对已有三组独立日志数据的交叉分析，现有诊断字段已经足够支撑上述结论，
没有引入新的、未经验证的猜测性代码改动）。


## 【重要】P3 版本发布与回退基准点（2026-12-02 00:05）
应用户要求：在开始"片头到菜单不重建"这项高风险开发之前，先把当前所有已验证稳定的成果打包发布、推送
GitHub，作为明确的回退基准点——如果接下来"不重建"方案开发中引发大量新问题、决定放弃，可以随时从这个
版本继续优化，不会丢失已完成的工作。

- **版本号：P3**（上一个发布版本是P2，11-26推送b69bc93）。
- **绿色版**：`release\MPC-BE.1.9.3-BDMenu-P3.x64-portable.zip`
- **安装版**：`release\MPC-BE.1.9.3-BDMenu-P3.x64-setup.exe`
- **GitHub commit：1145173**（`b69bc93..1145173`，分支`bdmenu-qw`，34个文件改动，+27907/-24486行）。
  **这就是回退基准点**——如果"片头到菜单不重建"开发出问题要放弃，`git reset`/`git checkout 1145173`
  或者直接用这个commit对应的代码状态继续其他方向的优化。

本次P3发布包含内容（相对P2，即本摘要#1~#2~#3三轮摘要记录的全部工作）：
- 屏幕遥控器悬浮面板（方向键/确定/弹出菜单/主菜单/四色键/复位/关闭，SVG矢量图标，拖动记忆位置，
  根据鼠标活动和前台状态自动显示/隐藏）
- 运行中（不重建图）切换：导航显式报告片段边界，分离器按epoch重新计时；音频/字幕流在PID+编码类型
  允许时带内切换，不重建图；卡顿看门狗在切换后播放明显停滞时自动触发重建
- BD-J加载动画（转盘图标，SVG渲染，居中，抗锯齿），JVM启动期间显示
- bd_close()超时保护：关闭BD-J光盘会话不再无限期挂起整个播放器；下次打开前等待挂起的关闭
- 修复了"菜单按钮在片头刚播放、流时间还是0时被误判为可以立即显示"的结构性判断漏洞
- 修复了点击BD-J/HDMV菜单按钮时，这次点击又被当作一次额外的"普通左键播放/暂停切换"而误触发
  （m_bLeftMouseDown在菜单点击路径上没有清零）
- 新增大量纯日志诊断（字幕轨道跳变/滞后、磁盘读取卡顿+视频送达时间对照、鼠标点击几何/位置/章节、
  UO掩码变化等），用于后续继续排查仍未解决的问题
- 修复了一处潜伏很久的缺失声明（m_bJumpEventPending），只在头文件变化强制完整重编译时才暴露

已知仍未解决的问题（详见本文件正文及下方待办清单）：倩女幽魂系列"片头(无声)→菜单(有声)"格式切换
导致约4-5秒可见冻结+可能伴随的文字拉伸拖影；夜班经理（DIY重压碟）EPISODES子菜单部分集数（5/6）
键盘和鼠标均无法激活，判断是光盘自身授权缺陷不是播放器bug；巴黎探戈HDMV开场菜单提前出现（用户已
决定不处理）。

## 用户新测试计划（2026-12-02）
用户决定放弃继续纠结夜班经理（已判断是光盘本身缺陷），后续会找其他电视剧碟片来测试——此前所有测试
素材都是电影，电视剧在章节结构、多集菜单导航、字幕切换频率等方面可能和电影有不同的使用模式，之前的
测试覆盖面可能有遗漏。后续测试素材到位后需要重新走一遍核心功能验证（菜单导航、运行中切换、遥控器
面板）。


## 【重要纠正】"片头→菜单4-5秒冻结"的说法是我读日志读错了，重新定位后范围和风险都变小了（2026-12-02 00:2x）
开始评估"片头到菜单不重建"方案前，重新仔细核对了`TIMER_BDNAV_PLAYOUT`的代码逻辑和对应日志，发现之前
几轮反复说的"4-5秒冻结"是**错误的**，需要纠正：

### 之前的误判
之前把`stream: end of graph segment`到`player: MLS_LOADED`之间的时间差（三次测量都约4秒）当成"画面
冻结的时长"。这是错的。

### 实际情况（已读代码确认，`MainFrm.cpp` `TIMER_BDNAV_PLAYOUT`定时器逻辑）
`end of graph segment`只是分离器停止读取新数据；此时旧的视频画面**仍在正常播放**，直到把之前已经读取
提前缓冲好的那部分画面播完为止（代码注释原文："rebuild as soon as the old graph has shown its last
frame"，每40ms轮询一次`IsSegmentPlayedOut()`）。日志里的`stream: played out (stream X s, last sample
Y s)`这一行就是"缓冲播完"的确认点——这之前的几秒钟画面是正常播放的，不是冻结。真正的图销毁重建
（`CloseMedia(TRUE)` + `OpenFile(...)`，完整销毁再重新创建解码器/渲染器/所有DirectShow连接）只发生在
"played out"确认**之后**，日志里这一步几乎是同一秒内完成（`stream format changed -> rebuilding the
playback graph`紧跟着`graph built`/`MLS_LOADED`），但同一秒不代表0耗时——`CloseMedia`+`OpenFile`这个
完整重建操作本身必然有真实的、日志时间戳颗粒度（精确到秒）看不出来的毫秒级到1-2秒级耗时（新建解码器
实例、可能的渲染器表面重新分配等）。

### 修正后的结论
- **真正可感知的"卡顿"，是这次`CloseMedia`+`OpenFile`完整重建本身的耗时（量级是1-2秒，不是4-5秒）**，
  和用户原话"卡1-2秒进入完整的主菜单"完全吻合——之前我把"旧画面播完缓冲"的4秒也算进了"冻结"时长，
  这个算法是错的，这里公开纠正。
- **用户描述的"第三段片头视频下半部分文字上下拉伸拖影"**，发生在这4秒**仍在正常播放**的窗口的**末尾**，
  更可能是另一个独立成因：`splitter: demux loop ended at byte X (hr 0x80004005, read 0x80004005)`——
  这个`hr`是一个表示"读取被中止"的错误码，不是正常的"读到文件末尾"（EOF）信号，说明分离器在格式切换
  事件触发的那一刻**是被硬性打断的，不是读到一个干净的边界**。如果这个硬性打断点恰好落在一个画面组
  （GOP）内部、切断了视频比特流的完整性，解码器拿到不完整的最后几帧数据，就可能产生类似"拉伸/拖影"
  的解码级画面异常——这是一个**和"要不要重建图"完全独立的问题**，理论上可以单独修（让分离器在格式
  切换前，先把这一段的编码数据干净地读到一个安全的边界再停止，或者给解码器一个明确的"这段数据结束了"
  标志而不是硬性截断），风险和工作量都比"避免整个图重建"低得多。

### 对下一步计划的影响
把这两件事拆开看，之前"约2天工时、音画同步/HDMI音频直通杂音等高风险"的评估，针对的是**彻底避免这次
图重建**（给无声片头的图提前建好一个音频占位管脚，这样菜单有声时直接带内切换，不用整图重建）——这个
方案本身没有变，仍然值得做（能把1-2秒的重建耗时完全消除），但优先级判断的基础数字变了（1-2秒 不是
4-5秒），用户需要重新权衡这个投入产出比。

同时，"文字拉伸拖影"这个现象很可能**不需要**做"避免重建"这个大改动就能单独解决——只要让分离器在格式
切换前把这段数据读到一个干净边界再停，风险和工作量都小得多，值得作为独立的、更优先的小修复先尝试。

本轮未改动任何代码（纯重新读代码+重新核对日志得出的修正结论），等待用户确认接下来先做哪一项。


## 拖影问题：读代码定位到一个结构性假说，先加诊断验证（不是盲改），2026-12-02 01:2x 编译

用户决定先修"文字拉伸拖影"。读了 `CMpegSplitterFilter::DemuxLoop()`/`HandleMPEGPacket()` 的实现，
找到一个具体、有代码依据的假说（不是猜测）：

### 代码层面的结构性问题
对BD的TS流（usePTS=TRUE路径），`HandleMPEGPacket()`把属于同一帧（同一个PES包）的字节，跨多次TS包
读取累积到`pPackets[TrackNumber]`里；**只有当下一帧的PES包头（带新PTS）出现时，上一帧才被认定"已完整"
并真正送给解码器**——这是因为BD视频流的PES包长度字段通常是0（"不限长"），分离器唯一能判断"上一帧结束了"
的办法就是"看到下一帧开始了"。

**这意味着：片段切换前的最后一帧，天生没有"下一帧"来确认它是否完整**。`DemuxLoop()`末尾有一段强制
flush逻辑（把`pPackets`里还没送出的包，只要`bSyncPoint`为真就送给解码器），但`bSyncPoint`是在这一帧
刚开始累积时就设成true的（来自它自己的PES包头），**并不代表这一帧的数据已经收全**。如果libbluray报告
片段边界的时刻，恰好比这一帧实际读完所需的TS包数量提前了几个包，那这最后一帧送给解码器的就是一个不完整
的H.264/HEVC访问单元——这正是用户描述的"文字上下拉伸拖影"这类解码级异常的典型诱因（不完整的切片数据）。

### 为什么这次只加诊断，不直接改行为
我没有办法实际看到解码出来的画面，无法用眼睛确认这个假说对不对；而且"完整性"本身很难在不解析H.264/HEVC
码流内部结构的情况下可靠判断（没有简单的"这帧够不够长"规则——不同画面内容的帧大小天然浮动很大）。贸然
改成"遇到这种情况就怎么处理"风险很高，而且改错了方向本身不会报错、只会让问题偷偷换个样子，这是本阶段
反复踩过的坑，不能再犯。

### 已加的诊断（纯日志，`MpegSplitter.cpp` `DemuxLoop()`）
在原有"demux loop ended"日志后面，新增：遍历这一刻`pPackets`里所有还没送出的待定包，逐条记录"哪条轨道
（标注是否为视频轨）、累积了多少字节、`bSyncPoint`是否为真、最终是被flush送出还是被丢弃"。下次倩女幽魂
复现拖影时，这几行日志能和同一片段里正常帧的字节数做对比——如果这最后一帧明显比正常帧小得多，就是实锤；
如果大小正常，说明这个假说不对，需要往别处找原因（比如真的是光盘编码本身的瑕疵，或者是视频渲染器在
重建前的某个环节处理不当）。

2026-12-02 01:2x 已提交 full 编译。下次复测倩女幽魂任意一部，走到第三段片头结尾出现拉伸的那次，日志会
给出关键数据。


## 拖影诊断结果：假说未被证实，反而被证据削弱（2026-12-02 17:2x）

用户复测倩女幽魂2复现了问题，诊断已生效。核查结果：

### 核心发现：这一帧的边界是完全确定性的，不是偶然截断
把这次新加的"片段结束时待定帧"诊断和"demux loop ended at byte X"这行（本来就有，一直记录）放在一起核对，
结果非常意外：**从11月30日到12月2日，跨越近30次独立测试会话，覆盖倩女幽魂1987/1990/1991三部碟片，这个
片段边界的字节位置永远是同一个数字：9175300**；而这次新增的待定帧大小诊断，4次全部命中，大小也永远是同
一个数字：**99341字节**，一字不差。

这个结果**削弱而不是证实了上一轮的假说**。假说的核心逻辑是"光盘报告边界的时刻可能比这一帧真正读完提前
了几个数据包，导致送给解码器的是不完整数据"——如果真是这种运行时的时序竞争（受磁盘读取速度、系统当时
负载等因素影响），不同次测试之间应该会有字节数上的微小差异。但事实是**跨平台、跨碟片、跨越三天测试，
结果分毫不差**，这只能说明：这个边界是光盘制作（authoring）阶段写死在碟片结构里的固定位置，不受运行时
任何因素影响，这一帧每次都是以完全相同的方式被确定性地读到。这进一步说明倩女幽魂三部碟是同一个发行商/
制作模板的套装碟，共享同一段片头素材（边界字节位置都一样，大概率是同一份"Arrow Video"片头/警告片段，
被三张碟重复使用）。

**诚实的结论**：现有诊断数据不支持"这一帧被意外截断"这个方向。我没有继续往这个方向走（比如去猜"反正
不确定就加个保护性代码"），因为这正是之前反复强调过的教训——没有证据支撑时不能动行为逻辑，这次照做了：
假说没被证实就不去"修"它，诚实地把这个否定结果报告出来，而不是硬凑一个"看起来合理"的改动。

### 下一步方向（需要用户确认或进一步观察）
拖影的真正成因看起来不在"分离器读到的数据是否完整"这一层，更可能在更下游：视频解码器收到"这段数据到
此为止"的信号后的收尾处理方式，或者视频渲染器/去隔行滤镜在图即将被拆除那一刻的某种瞬态行为（用户描述
"下半部分文字拉伸"这个症状，在图像处理领域经常和隔行扫描/场序错乱类问题的视觉特征吻合）。这一层已经超出
分离器层诊断能覆盖的范围，需要决定是否值得继续投入（下一步大概要去看解码器/渲染器相关代码，工作量会
明显增加，且不确定收益）。

本轮未改动任何代码逻辑（分析现有诊断数据后得出的诚实结论），等待用户决定是否继续深挖这个方向。


## BD-J 加载动画二次设计（2026-12-02 17:3x，设计方案阶段，尚未写入代码）
用户看了现有的"空心圆环转盘"动画后，希望重新设计——给了5张参考图（蓝光logo圆盘、糖果色圆盘、蓝光机+彩色
圆盘俯视、蓝光机+白色圆盘悬浮、蓝光机托盘弹出等轴视图），提出三个方向：①实心圆盘+简单光效 ②底下一个
蓝光机、上面光盘转 ③碟片收缩进光驱托盘。同时要求：性能开销要和现在的水平相当；动画下方文字从"正在加载
光盘菜单…"改成"蓝光光盘加载中"。

### 已出的四个方案（设计阶段，图见 `docs/BDJ_loading_options_v2.png`）
用现有同一套技术路线（SVG矢量定义，用resvg离线预渲染出对比图——实际代码里是nanosvg光栅化，效果一致）
画了四个方案，每个展示3帧表现动态：
- **方案A**：实心圆盘（径向渐变模拟玻璃光泽）+ 一道旋转的高光扫光，贴着用户"实心的加上简单光效"的原话，
  是对现有方案改动最小的一版。
- **方案A2**：实心圆盘改成四色扇形镭射彩虹效果（像一张真实烧录过的光盘背面反光），同样带旋转高光。
  是A的一个变体，备选。
- **方案B**：底部一个扁平风格的蓝光机机身（含指示灯、插槽细节），光盘悬浮在机身上方旋转，对应用户给的
  参考图3/4风格。
- **方案C**：光盘从上方缓慢收缩、位移进入机身的插槽缝（模拟被"吞入"的动作），到达缝口后消失、动画循环
  重新开始（相当于反复"插入→退出"的循环动作），对应参考图5（光驱托盘）的概念，但简化成正面2D视角而非
  等轴视图，避免和现有扁平图标风格不协调、也避免3D透视带来的额外实现复杂度。

### 性能开销评估（已核实，四个方案均可做到和现有版本同一档次）
现有实现的开销基线：36帧缓存位图（每10度一帧，100×100像素），每90ms定时器切一帧（约11fps），每帧只是
一次BitBlt，首次用到某一帧时才用nanosvg光栅化一次、此后一直复用缓存，不会重复做矢量渲染。

- 方案A/A2：改动只是换一套SVG图形定义（实心渐变/彩色扇形代替空心圆环），其余架构（36帧缓存、BitBlt、
  定时器间隔）完全不变，运行时开销和现在一模一样，只是首次建缓存那一刻稍微重一点点（渐变计算比纯色描边
  复杂一些），但这个代价只发生一次、不在每帧的路径上。
- 方案B：把"机身背景+旋转光盘"合并烘焙进同样的36张缓存帧里（和现有代码把"面板背景色烘进SVG输出"是同一
  手法），运行时同样只是BitBlt一张位图，帧数、尺寸、定时器都不变，开销打平。
- 方案C：不是单纯转圈，是位移+缩放的一轮"插入-退出"循环，需要换一套帧序列（计划同样控制在36帧以内，
  覆盖一轮完整的收缩/弹出过程，和现有"转一圈=36帧"的预算对齐），同样是缓存位图、BitBlt两步走，运行时
  开销不会比现在更高。

### 文字改动（与选哪个动画方案无关，独立确认）
标题文字由"正在加载光盘菜单…"改为用户给的"蓝光光盘加载中"（按用户原话，不含省略号），下方展示光盘文件名
的副标题行不受影响。

**当前对话里已经给用户看过这张方案对比图，等用户选定后再实际改代码**（遵循本项目一直以来的流程：设计
方案先出图给用户选，不能先写代码后让用户发现不是他想要的样子）。


## 用户选定方案B（蓝光机+悬浮光盘），配色镭射效果再出几版（2026-12-02 18:0x，仍在设计阶段）
用户确认选方案B（蓝光机底座+光盘悬浮旋转），但要求：①盘面配色要改 ②加上镭射效果。出了四版配色给用户看
（图：`docs/BDJ_loading_b_laser_options_v2.png`），每版3帧展示旋转动态：
- B1 银白镭射盘面（接近真实CD/BD反光色，中性灰白底 + 五色彩虹细条）
- B2 深蓝曜金盘面（冷蓝渐变底 + 暖金/粉/青彩虹细条，对比柔和）
- B3 紫粉镭射盘面（紫色渐变底 + 高对比彩虹细条，科技感最强）
- B4 石墨黑盘面（深灰黑底 + 细彩虹反光条，低调不抢眼）

第一版镭射效果因为用了`mix-blend-mode:screen`在resvg渲染器里不生效，彩虹条糊成了灰白雾状，已发现并
重新做成"真实色彩的薄扇形彩虹条带+裁剪到圆盘范围"的画法，第二版效果清晰可见，已给用户展示。

实现上沿用方案B评估过的做法：机身+旋转光盘整体烘焙进36张缓存帧（和现有代码"面板背景色烘进SVG输出"同一
手法），运行时只是BitBlt一张位图，帧数、尺寸、定时器间隔都不变，开销和现在打平，这一点不随选哪个配色
而改变。

等用户选定具体配色版本后再写入实际代码（`BuildBDJSpinnerFrame`函数，`PlayerChildView.cpp`）。

## 待办新增：倩女幽魂拖影问题（用户明确要求加入待办，不要求现在决策）
用户看到"拖影诊断结果：假说未被证实"的报告后，没有当场选择下一步方向（继续查解码器/渲染器 vs 暂停 vs
改做"不重建"大方案），而是要求先把这一项计入待办清单，不着急现在做决定。

**【待办】倩女幽魂系列"第三段片头→动态主菜单"切换时下半部分文字拉伸拖影**：
- 已确认不是字幕问题（纯视频画面本身的拖影）。
- 已确认不是"分离器把最后一帧截断不完整"导致（这次诊断：跨近30次测试，截断点字节位置和被截断帧大小
  永远完全一致，是光盘制作阶段写死的固定值，不是运行时的时序竞争，假说已被数据削弱）。
- 真正成因大概率在分离器诊断覆盖不到的下游：解码器收尾处理 / 视频渲染器或去隔行滤镜在图即将拆除那一刻
  的瞬态行为。继续排查需要去看解码器/渲染器相关代码，工作量会明显增加。
- 替代方案：直接做"片头(无声)→菜单(有声)不重建"大改动（之前评估约2天工时，涉及视频输出重新连接、
  有音画同步/HDMI音频直通杂音等风险），能同时解决这个拖影和1-2秒重建卡顿，但投入和风险都更大。
- **当前状态：仅记录在待办，用户尚未选择下一步方向，不是本轮要处理的任务。**


## BD-J 加载动画二次设计——用户选定D4并落地实现（2026-12-02 19:0x 编译）
用户最终选定方案D4（银灰扁平盘体 + 双道细镭射光束 + 蓝光机底座），并提出一个细化要求："动画下面播放器
上的蓝色条要和右边2个按钮对齐"，要求按这个方案一比一开发（不再是设计稿阶段，直接写入代码）。

### 实现（`PlayerChildView.cpp`，完整重写 `BuildBDJSpinnerFrame`）
- **光盘三层结构**（从里到外，按用户要求的"真实光盘"逻辑）：①最中心真正镂空的主轴孔（直接露出背景色）
  ②一圈半透明"透明环"塑料圈（用白色低透明度径向渐变+白色半透明描边模拟，比盘体颜色更淡更亮）③最外层
  才是有颜色的盘体数据区（银灰径向渐变）。绘制顺序：先画完整盘体+镭射光束，再用背景色整个"冲掉"中心
  区域（半径=透明环外边界），再在上面叠透明环，最后叠真正的空心孔——这样确保三层视觉区分明确，不会被
  镭射光束颜色污染到孔洞区域。
- **双道镭射光束**（D4特征）：两条相隔180度、宽度仅14度的窄扇形光束（线性渐变四色：粉→黄→青→蓝），
  不是铺满整盘的彩虹风车——这是用户多轮反馈"颜色太花、太像风车"之后收敛到的最终效果。
- **蓝光机底座**：机身矩形+蓝色状态条+两个圆形指示灯（红、黄）。**蓝色状态条的垂直中心线现在严格等于
  两个指示灯的垂直中心线**（`barY = lightCy - barH/2`，用代码验证过和`lightCy`完全相等，不是近似对齐），
  这是本轮用户新提的细化要求，之前几版设计稿里蓝条和指示灯没有对齐、用户看出来了。
- **几何比例严格复刻已确认的设计稿**：所有尺寸都是`size`（即`kDiskSize`）的固定比例系数，和此前Python
  设计稿预览图用的参数（SIZE=220参考画布下的各比例）完全一致，1:1不是近似还原。
- **文字**：标题从"正在加载光盘菜单…"改为用户要求的"蓝光光盘加载中"（无省略号）。
- **位图尺寸**：从原来的100px调整到132px——因为新设计比旧的"空心圆环"多了机身细节，在原尺寸下这些细节
  会显得过于拥挤看不清，适当放大。`GetBDJLoadingRect()`的脏矩形预留空间（420×240）本来就比这个尺寸宽松
  很多，不需要跟着改。

### 架构和性能开销：和之前评估的一致，未发生变化
仍然是36帧缓存位图方案（每10度一帧，首次用到才用SVG矢量渲染器画一次，此后一直复用缓存），每帧绘制
只是一次BitBlt，定时器间隔不变（90ms，约11fps）。本轮改动只是换了一套更复杂的SVG图形定义（多层圆形+
渐变+两个镭射楔形，而不是两段圆弧），这部分开销只发生在36次缓存构建的那个时刻（一次性，不在每帧路径
上），运行时开销和之前方案在同一个数量级。

2026-12-02 19:0x 已提交 full 编译，待用户实测确认视觉效果和此前确认的设计稿（GIF预览）一致、蓝条对齐
效果正确、且性能确实和之前版本相当。

## 设计沟通过程记录（供参考，不是待办）
整个加载动画重新设计过程里，用户给了真实CD反光参考图后，经过"风车状全盘彩虹→弧形贴边光带→放射状全盘
彩虹→单/双道窄镭射光束"多轮迭代才收敛到最终版本；中心孔洞也经过"不明显的小孔→单层放大孔→三层真实
结构（空洞/透明环/盘体）"的迭代。中途还踩过一次resvg渲染器不支持`mix-blend-mode`CSS属性导致镭射效果
糊成灰雾的坑（已发现并改用裁剪+扇形图形的画法绕开）。这个过程本身不需要记录到待办里，只是留痕说明
最终方案D4是经过充分用户确认后的结果，不是单轮猜测。


## 加载动画细节微调：文字加省略号 + 动画与文字间距收紧（2026-12-02 19:2x 编译）
用户用上一版编译实测后提出两项微调：①"蓝光光盘加载中"后面加三个点 ②新转光盘动画和下面"加载中"文字
离得太开，要稍微紧密些，动画+加载字+光盘信息三者作为一个整体居中。

### 根因排查（间距问题）
查代码发现：旧的100px"空心圆环"设计下，整张方形位图几乎全被圆环占满，`kDiskSize`（图的像素尺寸）基本
等于"看起来是动画"的那部分，所以直接拿`kDiskSize`接`kGapAboveText`算文字起始位置没有问题。但本轮D4新
设计把图改成"上半部分光盘+下半部分机身"的构图（机身只到`bodyY+bodyH`，约占方形位图高度的86%），**位图
下方还留了约14%（132px时约18px）的纯背景色空白**（留出来是给光盘摆动预留余量，不是bug，是故意的），
之前的布局代码却仍然拿整张`kDiskSize`当"动画高度"去接`kGapAboveText`（16px）算文字位置——这18px的空白
被不知不觉叠加进了间距里，实际视觉间距变成约34px，比旧设计大了一倍多，这正是用户看到"离得太开"的根因。

### 修复
- 新增`kBodyBottomRatio`常量（0.86，必须和`BuildBDJSpinnerFrame`里`bodyY+bodyH`相对`size`的比例手动保持
  一致，写了注释说明两处不会自动同步，以后改设计记得同时改两处）。
- 用`visibleDiskH = kDiskSize * kBodyBottomRatio`（而不是`kDiskSize`本身）作为布局计算里"动画的高度"，
  消除了位图内多余留白被计入间距的问题。
- 顺带把`kGapAboveText`从16进一步降到10，响应用户"稍微紧密些"的要求（不是单靠消除留白就够，额外再收紧
  一点）。
- 整体居中逻辑本身没有问题（`totalH`包含动画高度+间隔+标题+间隔+光盘信息，`top = center.y - totalH/2`），
  本轮只是把`totalH`计算里的"动画高度"项从错误的`kDiskSize`改成正确的`visibleDiskH`，三者仍然作为一个
  整体居中，不是额外新增的逻辑。
- 标题文字从"蓝光光盘加载中"改为"蓝光光盘加载中..."（三个英文句点，不是单字符省略号"…"，按用户原话
  "三个点"理解为三个独立的`.`字符）。

效果：机身可见底部到标题文字的间距从约34px收紧到10px，三个部分仍然整体居中、不会偏移。

2026-12-02 19:2x 已提交 full 编译，待用户复测确认间距、省略号显示正常。


## 加载动画间距再调：两处间距统一用同一常量（2026-12-02 19:4x 编译）
用户反馈："动画和加载中"的间隙，和"加载中与光盘名"的间隙相比感觉要小一些，要求尽量让两处间隙相等。

### 说明（数值 vs 视觉感知的差异）
上一轮刚把这两处间距分别设成10px（动画→标题）和6px（标题→光盘名），数值上动画→标题这段反而更大，但
用户视觉感知却是这段更小——这是因为两行文字用的字体大小不同（标题13pt、光盘名10pt），`DrawTextW`按
字体行高（`szTitle.cy`/`szDisc.cy`）布局时，每种字体自带的内部行间留白（ascent以上的空隙）不一样，
大字体那一行上方视觉留白天然更多，这部分"隐藏的额外空白"没有被两个独立常量感知到，导致数值接近但视觉
不等。

### 修复
把`kGapAboveText`和`kGapBetweenLines`两个独立常量合并成一个共用常量`kTextGap`（取值8px，两处间距都用
它），不再尝试去精确测量和扣除每种字体各自的内部行间留白差异——这是用户要求"尽量让两者相等"最直接、
不过度复杂化的做法。两处用的都是同一个数字，不会再出现"数值接近但视觉不等"的歧义。

2026-12-02 19:4x 已提交 full 编译，待用户复测确认这次两段间距视觉上基本一致。如果字体内部留白差异
导致复测后仍有轻微不对称，下一步才需要考虑按字体精确测量行间留白再分别补偿，而不是现在就做这么精细
的调整。


## 加载动画文字层级调整：光盘名放大变亮、"加载中"文字缩小变淡（2026-12-02 20:0x 编译）
用户要求先用奥德赛（The Odyssey）渲染一张效果图看看，再决定怎么调——先用Python按现有代码的字体大小/
颜色/间距逻辑复刻了一版效果图（`docs/BDJ_loading_text_compare.png`左半边），给用户看清楚现状：标题
"蓝光光盘加载中..."字大(13pt)、颜色亮(225,228,236)，光盘文件名字小(10pt)、颜色暗(130,136,150)——和
用户想要的方向正好相反。

按用户要求调整后（图右半边）：标题字缩小到10pt、颜色变暗到(150,155,168)；光盘文件名放大到13pt、颜色
提亮到(230,233,240)。两边对比图直观展示了调整前后的差异，用户确认方向后直接落到代码（`PlayerChildView.cpp`
`DrawBDJLoading`）：
- `fontTitle.CreatePointFont(130,...)` → `100`（原13pt→10pt）
- `fontSub.CreatePointFont(100,...)` → `130`（原10pt→13pt）
- 标题颜色 `RGB(225,228,236)` → `RGB(150,155,168)`（变暗）
- 光盘名颜色 `RGB(130,136,150)` → `RGB(230,233,240)`（变亮）

注意：代码里`fontTitle`/`strTitle`变量名对应的仍然是"蓝光光盘加载中..."这句文案，`fontSub`/`strDisc`
对应的仍然是光盘文件名——这次只是交换了传给`CreatePointFont`的磅值和`SetTextColor`的颜色值，不是把
变量名也对调（避免产生"为什么fontTitle现在比fontSub小"这类误读，代码里加了注释说明）。

布局间距逻辑（上一轮刚统一成`kTextGap`共用间距）不受这次字体大小变化影响，`totalH`仍然用
`szTitle.cy`/`szDisc.cy`动态取字体行高，字体换了大小后这两个值自动跟着变，整体居中计算不需要改。

2026-12-02 20:0x 已提交 full 编译，待用户实测确认文字层级效果和预览图一致。


## P4 版本发布（2026-12-02 20:4x）
用户确认本轮BD-J加载动画重新设计的最终效果（方案D4，经过多轮迭代：配色/镭射效果/孔洞结构/机身对齐/
间距/文字层级共六轮调整），要求打包推送一个新版本，同时宣布下一阶段计划："后面准备继续片头和菜单不
重建"——即正式启动本摘要之前多次提到、此前因为拖影诊断方向不明朗而被搁置待办的"片头(无声)→菜单(有声)
不重建"大改动。

- **版本号：P4**（上一个发布版本是P3，commit 1145173）。
- 已提交 `release` 命令打包绿色版+安装版，commit说明已写好（概述本轮BD-J加载动画重新设计的全部内容：
  三层孔洞结构、双镭射光束、机身蓝条对齐、文字加省略号、间距统一、文字层级对调），正在构建中。

## 下一阶段任务预告："片头→菜单不重建"（用户已确认要继续，具体开工时间待定）
用户明确表示P4发布完之后，下一步要继续推进"片头到菜单不重建"这个方案。回顾本摘要前段已经记录过的背景，
供下一轮直接承接：

- **问题现象**：倩女幽魂系列碟片，片头（无声，H.264）切到动态主菜单（有声，需要音频）时，因为音频
  格式不兼容（图里没有音频 vs 图里需要音频），必须完整销毁重建一次播放图，造成约1-2秒的可感知卡顿
  （上一轮已纠正："4-5秒"是误判，真正的卡顿只是图重建本身的耗时，不是"旧画面继续播放"那几秒）。用户
  描述的"第三段片头结尾文字上下拉伸拖影"现象很可能和这同一次重建相关，但分离器层面的"数据截断"假说
  已被数据否定（跨30次测试字节位置、帧大小完全一致，是光盘制作阶段写死的固定值，不是运行时竞争），
  真正成因可能在分离器診断覆盖不到的解码器/渲染器下游，这部分尚未深入排查。
- **方案方向**（之前评估过，约2天工时）：参考已经做成的"片段内换音轨不重建"机制（`BDNavClipChange`/
  `CheckFormatChange`），给无声片头的图提前建一个音频占位管脚/静音通道，这样切到有声菜单时可以走"带内
  切换"而不是整图重建——和现有运行时切换的技术路线是同一套思路的延伸。
- **已知风险**（需要在开工前和用户再确认一次，见本摘要靠前部分"已消除的问题"章节之前的待办列表）：
  音画同步、HDMI音频直通切换时的瞬间杂音、音轨列表里需要隐藏"假静音轨道"不让用户手动选中它。
- **当前状态**：这是用户明确认领的下一个任务，但本轮对话还没有开始具体设计或写代码，下一轮对话开始时
  应该从"重新确认需求细节、过一遍已知风险、决定具体实现方式"开始，不要跳过这一步直接写代码。


## P4 发布完成（2026-12-02 20:42）
- **绿色版**：`release\MPC-BE.1.9.3-BDMenu-P4.x64-portable.zip`
- **安装版**：`release\MPC-BE.1.9.3-BDMenu-P4.x64-setup.exe`
- **GitHub commit：c9c7fc5**（`1145173..c9c7fc5`，分支`bdmenu-qw`，3个文件改动：`BDMENU_HANDOVER.md`、
  `PlayerChildView.cpp`、`MpegSplitter.cpp`）。这是当前最新的回退基准点——如果下一步"片头到菜单不重建"
  开发中出问题要放弃，退回这个commit即可，P4包含的BD-J加载动画重新设计是完整可用的稳定状态。

下一轮对话从"片头到菜单不重建"开工准备开始（见上方"下一阶段任务预告"章节），先重新确认需求细节和
已知风险，再决定具体实现方式，不直接写代码。

## "片头到菜单不重建"实现第一步：静音占位音轨 + 按方向放行软切换（2026-12-03 20:xx 编译）

### 开工前的重新设计（比之前评估更简单、风险更低）
正式写代码前先翻左代码找到两个关键事实，改变了实现路径：
1. **字幕边已经有现成样板**：`CMpegSplitterFile::Init()`里对没有字幕的视频轨会插入一个
   "无字幕"假轨（`NO_SUBTITLE_PID`），让图一开始就有字幕管脚，以后切到有字幕的片段时走现成的
   带内切换。音频因该主题做同样的处理，不需要重新发明机制。
2. **占位音轨不需要真正生成音数据**：查MPC-BE时钟同步逻辑（`MainFrm.cpp`里SetSyncSource接
   `m_pRefClock`）发现播放器自己接管播放时钟，不依赖音频渲染器来定节拍，考证上倩女幽魂片头
   28秒完全无音频在播、画面没问题，证实音频管脚只要"存在、能连接"就行，不需要持续
   生成/喂静音PCM数据。这比最初评估的"要喂数据所以可能HDMI有杂音"风险更小——因为占位
   轨从头到尾都不输出任何真实音频数据，这个风险不成立了，从待办里去掉。

### 最终代码改动（三处联动，无一处遗漏）

**1. `MpegSplitterFile.h`**
- 新增 `NO_AUDIO_PID`（= `WORD_MAX`，和`NO_SUBTITLE_PID`同值但分属不同列表，不会冲突）。
- `stream`结构体新增`bool bPlaceholder = false;`标记位。
- 新增方法声明 `void AddPlaceholderAudioStream();`。

**2. `MpegSplitterFile.cpp`**
- 实现 `AddPlaceholderAudioStream()`：构造一个`pid=NO_AUDIO_PID`、`MEDIASUBTYPE_PCM`/
  `FORMAT_WaveFormatEx`的最简单音频格式（2声道48kHz/16bit，所有音频渲染器都能直接识别，
  不需要额外解码器参与建图构建，降低图构建失败风险），加到`m_streams[audio]`里；调用前先
  `Find(NO_AUDIO_PID)`查重，避免重复插入。
- 在`Init()`原有的`if (m_SubEmptyPin) { ... }`字幕占位逻辑块末尾加一段：`if (m_bIsBD &&
  m_streams[audio].empty() && !m_streams[video].empty()) AddPlaceholderAudioStream();`。**特意加上`m_bIsBD`
  限定，让这个新机制只影响蓝光内容，不会波及DVD/普通TS文件播放**（这两种场景共享同一个全局
  设置位`m_SubEmptyPin`，单靠它区分不开，必须额外加判断）。

**3. `MpegSplitter.cpp`**
- `BDNavClipChange()`里`audio = newAudio;`之后加一段：如果新片段仍然没有真实音频，重新插回
  占位轨（同一个PID）——这个补丁处理的是"连续出现几段无声片段"的边角场景（比如多段无音频
  的logo/bump片连续播放），没有这个补丁的话占位轨会被清空、导致下文找不到音频流返回`E_FAIL`
  触发降级重建。正常的"无音→有音"那一步其实什么都不需要改——现有的`RenameOutputPin`逻辑已经
  正好能处理"旧PID在新片段里找不到，回退用新片段第一轨"这个已有分支（因为输出Pin映射表
  `m_pPinMap`是独立于`m_streams`列表的，切换时找得到旧管脚）。
- 新增两个静态辅助函数`VisibleStreamCount()`/`NthVisibleStream()`，跳过`bPlaceholder`条目；
  `Count()`/`Info()`/`Enable()`三个`IAMStreamSelect`实现里把原来的`streams.size()`/`std::next(...)`改成
  这两个辅助函数——这是单一收口，邀点音轨菜单/上下一轨切换/诊断日志导出都穿过`m_pSwitcherFilter`
  或`m_pMainSourceFilter`调这三个函数（已全量排查`MainFrm.cpp`中所有`pSS->Count/Info/Enable`调用点确认），
  改这三处就能让占位轨对所有用户可见入口统一隐藏，不用在`MainFrm.cpp`里到处特殊处理。`Enable()`里
  找"当前正在播的`from`轨"那个循环故意没改（仍遍历所有轨，包含占位轨），因为那里找的是"当前
  实际连接的是哪个"，和"用户菜单能选哪些"是两个不同问题。

**4. `BDNavigator.cpp`**
- `CheckFormatChange()`里原来的一行`else if (m_graphSigA.IsEmpty() != a.IsEmpty())`拆成两个方向：
  - 有声→无声：仍然设`why`触发重建（**这个方向未改，按用户要求这次不处理反向，放在待办**）。
  - 无声→有声：不设`why`，走现有的软切换路径（`BDNavClipChange`）——因为分离器现在永远会给没
    音频的片段准备好占位轨，图里已经有音频管脚可以切，没有必要再重建。

### 风险评估结论
- HDMI音频直通杂音风险——因为占位轨从不输出真实音频数据，这个风险已不成立，**从待办里删掉**。
- 反向场景（有声→无声）仍然按用户要求保持重建，未动，继续放待办。
- 音轨菜单隐藏：已通过`Count/Info/Enable`单一收口实现，已完成。

### 编译结果
2026-12-03 20:17:54 开始的 full 编译于 20:20:19 成功（`build_ok`，约2分钟并未发现编译问题）。
尚未提交push/release，尚未做实际排盘复测。

### 回归测试范围（待办，下一步）
按用户之前确认过的"做通用机制"决定，这是一个会波及所有BD导航播放路径的改动，需要重新跑一遍
所有已验证过的测试盘（奥德赛、KARA、可怜的东西、信条、夹布帮最后的探戈、夜班经理），重点确认：
1. 倩女幽魂三部：片头→菜单是否真正消除了可见卡顿/闪一下；菜单里音轨列表里是否完全看不到占位轨；
   菜单是否正常有声；之前的"文字拉伸拖影"是否跟着一并消失（未验证的推理，这次是验证机会）。
2. 其他所有测试盘：确认正常音轨切换、菜单进出、运行时切换机制没有被这次改动波及回归。
3. 如有多段连续无音频片段的光盘（未触发过的场景），重点观察是否也能正常软切换不重建。

若实测发现问题（包括图构建失败/音频没有正常切换/任何异常），`CBDNavigator::OnClipChangeDone`已有
现成降级安全网：`BDNavClipChange`返回失败会自动`RequestRebuild`，不会卡死或异常。


## 实测发现回归：片头被跳过，根因定位并修复（2026-12-03 21:39-21:40 编译）

### 用户实测结果
奥德赛、信条、KARA 正常。倩女幽魂：**片头没有了，直接闪一下进菜单**——这不是预期的"消除卡顿"，
而是"片头整段被跳过"，明显是回归。可怜的东西、巴黎探戈、夜班经理三张盘的测试结果仍待补测（放入
待办）。

### 查日志定位根因
在`bdnav.log`里搜到这次测试对应的时间点（21:16:51）：
```
event PLAYLIST 1 00001.mpls [format change -> switched in the running graph]
splitter: clip change: the audio decoder does not accept Audio - 48.0 kHz, 2.0 chn, 16 bit, 1536 kbit/s (ffff)
stream: end of graph segment (format change)
stream format changed -> rebuilding the playback graph
```
关键证据：日志里"(ffff)"（即占位静音轨自己的PID `NO_AUDIO_PID`）后面跟的格式参数（48kHz/2声道/
16bit/1536kbit/s）和占位轨自己的格式参数完全吻合——说明代码在尝试切换时，把"要切的目标"错当成了
占位轨自己，而不是真正检测出来的菜单音频流。

### 根因：自己加的"边角场景补丁"把主线场景搞坏了
`BDNavClipChange()`里，`audio = newAudio;`清空音频列表后，我之前加了一段"如果列表空了就立刻重新
插入占位轨"的补丁（当时是为了保护"连续多段无声片段"这个从未测试过的边角场景）。问题是：
1. 这个重新插入发生在**真正的新音频流检测扫描完成之前**
2. 之后代码按旧PID（`0xFFFF`，占位轨自己的PID）去查"当前要切到哪个流"，因为补丁刚把同PID的新占位
   轨插回列表，查到的是这个新占位轨，不是扫描检测出来的真实菜单音频流
3. 代码拿占位轨的格式去问解码器，解码器当然拒绝（格式名字都对得上"(ffff)"）
4. 切换失败触发降级重建——但这时候软切换路径下读取循环一直没停，已经往前读了一段，重建发生的
   位置已经晚于片头/菜单边界，所以表现成"片头被跳过，直接闪进菜单"

### 修复
直接移除这段补丁代码（`MpegSplitter.cpp`，`BDNavClipChange()`里`audio = newAudio;`之后那几行）。
去掉后，主线场景（片头无声→菜单有声）会正常走：检测扫描完成→真实流入列表→按PID查不到旧占位轨→
回退到`audio.front()`（也就是刚检测出来的真实流）→正常`RenameOutputPin`带内切换，复用现有已验证
过的"运行中切换音频解码器"机制（其他测试盘AC3↔DTS-HD MA切换多次验证过的同一条路径）。

被这个补丁保护的边角场景（连续多段无声片段，从未在任何测试盘上出现过）：去掉补丁后，这种场景会
自然走到`if (!to || !pPin) { ...; return E_FAIL; }`分支安全降级为重建——不是bug，只是退化成老的
重建行为，`OnClipChangeDone`的失败处理（`RequestRebuild`）会接住，不会卡死或异常。这个场景继续
放入待办，不在这次主动测试。

### 编译结果
2026-12-03 21:39:22 开始的 full 编译于 21:40:56 成功（`build_ok`，约1分半，无编译问题）。

### 待办更新
- 倩女幽魂需要重新复测（修复后）：确认片头正常播放完整、片头→菜单切换是否真的不卡顿、音轨菜单里
  占位轨是否仍然完全隐藏、"文字拉伸拖影"现象是否有变化。
- 可怜的东西、巴黎探戈、夜班经理三张盘的常规回归测试结果仍未收到，补测后再评估是否可以发版。


## 巴黎探戈/可怜的东西反馈处理 + 倩女幽魂深挖出架构性盲区，加诊断待复测（2026-12-03 22:3x~22:4x）

### 用户三项反馈逐一处理
1. **巴黎探戈**（the views/第三段片头提前出现菜单按钮）——按用户要求加入待办。查日志确认`real paint seen 1`（
   画面保护本身生效），和这次占位轨改动无关，是老问题复现：`CBDNavigator::OnNotify`里的"等真实画面先出现"
   保护逻辑写死只对BD-J路径生效（`p.argb_source &&`判断），纯HDMV光盘（巴黎探戈titles=2 HDMV=2 BD-J=0）
   从来没有这层保护。这不是光盘授权缺陷，是播放器这边保护机制的覆盖范围空白（修BD-J时没同步覆盖HDMV）。
2. **可怜的东西闪一下巴黎菜单按钮**——按用户要求降低优先级，只出现一次，不深究，复现再排查。查日志确认
   这次残留发生在完整的"Navigation closed → 全新启动"流程之间，不是同碟内软切换路径，和本次改动无关。
3. **夜班经理**——用户已删除测试文件，从待办移除。

### 倩女幽魂复测仍然失败——但失败点变了，说明上一步修复有部分生效
用户上次反馈"现象依旧"，重新查日志（22:38:24会话，确认是用占位轨格式改HDMV LPCM之后的新编译）发现：
```
graph: MPC Audio Decoder   ← 这次解码器已经正确进入了图（上一步修复生效的证据）
...
splitter: clip change: the audio decoder does not accept Audio - English, HDMV LPCM, 48.0 kHz, 2.0 chn, 24 bit, 2304 kbit/s (1100)
stream: the running graph cannot switch to the new clip -> new playback graph now
```
把占位轨从标准PCM换成HDMV LPCM之后，图构建阶段确实正确地把`MPC Audio Decoder`接进了图——这部分修复是
对的。但真正切换时仍然在"解码器不接受新格式"这一步失败，触发降级重建——不是上次的bug复发，是同一机制下
的下一层问题。

### 深挖架构后发现：这是一条全新代码路径，此前从未在生产环境被真正执行过
对着`MpaDecFilter.cpp`里`CheckInputType`/`CheckTransform`逐行推演，理论上HDMV LPCM（不论16bit还是24bit）
都应该被接受——没找到会导致拒绝的具体判断分支。但日志明确显示被拒绝。关键认识：

**"占位轨→第一个真实音频流"这个切换方向，在这次改动落地之前，从来没有被执行过一次**。过去没有占位轨，
"无声→有声"这一步永远触发`CheckFormatChange`里的完整重建分支，`BDNavClipChange()`里这条"切换到新PID音频
流"的代码分支从未被这个方向触发过——现有的29次验证记录全部是"同PID内换音频编码类型"（比如AC3↔DTS-HD MA），
和"换到一个全新PID的流"是两条不同的分支路径。换言之，这条路径本身是否完整正确，此前完全没有被检验过。

靠读代码推演已经推不出确切原因（理论分析说"应该没问题"，但实测明确失败），继续猜测性改代码违反项目一贯
的"先要证据再动手"原则。

### 已做的事：加诊断日志，不直接改逻辑
在`BDNavClipChange()`里`QueryAccept`失败的分支，新增详细诊断：
- 对`to->mts`里每一个候选媒体类型，记录它的`subtype`/`formattype`/`cbFormat`（字节数），以及`QueryAccept`
  返回的具体错误码（而不是只知道"失败了"）。
- 同时记录"当前连接的类型"（即占位轨自己协商好的格式）的同样三项信息，方便对比。
- 还顺手记录了被拒绝连接的下游滤镜叫什么名字（预期应该是"MPC Audio Decoder"，如果日志显示的是别的滤镜
  名字，说明架构假设本身就错了，也是重要信息）。

### 编译结果
2026-12-03 22:47:42 开始的 full 编译于 22:49:12 成功（`build_ok`，无编译问题）。

### 待办更新
- 倩女幽魂：需要用户用这次新编译再测一次，拿到诊断日志的具体内容后才能确定真正根因（是媒体类型结构本身
  有问题，还是QueryAccept链路上有别的机制在起作用）。
- 巴黎探戈HDMV开场菜单提前出现：确认是架构性空白（BD-J路径有画面保护，HDMV路径没有），不是这次改动引入，
  按用户要求加入待办，暂不处理。
- 可怜的东西闪一下巴黎菜单残留：只出现一次，和这次改动无关（发生在完整重启流程），复现再排查。
- 夜班经理：已删除，移除此待办项。


## 倩女幽魂诊断成功：真正根因找到——占位音频PID和占位字幕PID共用同一个值，全局管脚映射表键冲突（2026-12-03 23:1x）

### 诊断日志拿到了确凿证据
用户用带诊断信息的编译复测，日志里的关键行：
```
splitter: clip change: the audio decoder does not accept Audio - English, HDMV LPCM, 48.0 kHz, 2.0 chn, 24 bit, 2304 kbit/s;
current pin type: subtype={04EBA53E-...} formattype={0F6417D6-...} cbFormat=520
[mts[0]: ... -> TextPassThru00000205D12E17A8 rejected hr=0x00000001]
```
**被拒绝连接的下游滤镜名字是"TextPassThru"**——这完全出乎意料，这是专门给字幕流用的文本直通滤镜（只在
"连接到空字幕渲染器 CNullTextRenderer"的流上才会插入，见`CMainFrame::AddTextPassThruFilter()`里
`mt.ValidateSubtitle()`判断），根本不应该出现在音频路径上。这条诊断信息直接把排查方向从"媒体格式结构
本身有问题"扭转到"代码查到的压根不是音频管脚"。

### 真正根因：一个基础疏忽——两个不同用途的"假PID"设成了同一个值
```c
#define NO_SUBTITLE_PID  WORD_MAX   // 字幕占位流用的假PID（原有代码）
#define NO_AUDIO_PID     WORD_MAX   // 我新加的音频占位流假PID —— 和上面完全一样！
```
`CBaseSplitterFilter`里管理所有输出管脚连接状态的`m_pPinMap`，是**音频/字幕/视频所有流类型共用同一张
映射表**，按这个"假PID"的DWORD值当键（通过`stream::operator DWORD()`转换）。占位音频流和占位"无字幕"
流的假PID数值完全相同，在这张共享映射表里产生键冲突——`GetOutputPin(activeAudio)`在`activeAudio`等于
这个假PID时，实际查到的是字幕占位流对应的输出管脚（这个管脚连到`NullTextRenderer`→`TextPassThru`那条
字幕处理路径）。代码误以为这是音频管脚，拿音频格式（HDMV LPCM）去问这条实际上是字幕通路的连接，这条
连接当然不接受音频格式，`QueryAccept`失败，触发降级重建。

这个bug和上两次（补丁插入时序错误、媒体子类型选错）完全不是同一类问题——是设计占位机制最初那一步就埋下
的疏忽：完全没想到两个不同用途的"假PID"要分配不同的值，因为它们共享同一张全局查找表。

### 修复
```c
#define NO_AUDIO_PID     (WORD_MAX - 1)   // 0xFFFE，和NO_SUBTITLE_PID(0xFFFF)区分开，且不在真实PID范围内
```
`ISVALIDPID(pid)`的判断范围是`0x1`到`0x1ffe`，`0xFFFE`不会和任何真实PID冲突，也不会和`NO_SUBTITLE_PID`
（`0xFFFF`）冲突，两条占位流在共享映射表里各自有独立的键。

### 编译结果
2026-12-03 23:10:49 开始的 full 编译于 23:12:37 成功（`build_ok`，无编译问题）。

### 待办更新
- 倩女幽魂：需要用户用这次新编译复测，验证片头是否正常播放完整、片头→菜单是否真的不卡顿、音轨菜单里
  占位轨是否完全隐藏。这次有理由认为问题已经彻底解决（根因定位到具体的键冲突机制，不是猜测性修复），
  但仍需要实测验证。
- 之前加的诊断日志（候选格式细节、拒绝错误码、下游滤镜名字）暂时保留在代码里，不影响正常运行，等这次
  复测确认问题解决后再考虑是否清理。


## 用户纠正卡顿位置后，查到真正具体的原因：我们自己的代码在热循环里制造了一场日志风暴（2026-12-05 00:4x 编译，待复测）

用户纠正：倩女幽魂的卡顿不是"菜单出现后20-30秒"，而是"菜单一出现、背景刚开始带声音播放，立刻卡一下"。
按这个精确时间点重新查日志，找到了一个具体、可验证的实现问题（不是关于 pts 的又一次猜测）。

### 发现
倩女幽魂这次测试里，从菜单出现、切到带声音内容的那一刻起，往后一段日志里 **80%（586/733行）** 都是
光盘库内部在重复打印"这次更新时间失败"（就是之前查到的那个 PSR8 寄存器问题）。两件事叠在一起造成了
这场风暴：
1. 上一轮为了试"读精确时间戳"方案，在 `ReadTS()`（每次读一小块数据都会跑一遍的热循环）里加了一行
   `bdnav_set_scr()` 调用。这个调用已确认必定失败（libbluray 内部限制），而且是在热循环里——播放时
   每秒钟会跑很多次，每次失败都会让光盘库写一条内部调试记录。
2. 更关键的是，光盘库自己的"详细调试日志"开关是**进程级别、只在第一次用到时读一次**的——11-29 到现在
   这个播放器窗口如果一直没有完全关闭重开过，即使后来已经删除了 `bdnav_debug.txt` 这个开关文件，窗口
   内部仍然认为"开关是开的"，继续用最详细的级别打印日志。

两者叠加：原本偶尔才会失败一次的调用，变成了热循环里持续不断的失败+日志风暴，而且这个开关一旦卡在
"开"的状态，日志量会被放大好几个量级。这刚好会在"菜单出现、格式切换到带声音内容"这个本来调用就比较
密集的瞬间，额外叠上一层同步锁开销，和用户描述的"菜单一出现立刻卡一下"完全对得上。

### 修复
把 `ReadTS()` 热循环里那行 `bdnav_set_scr()` 调用删除了（已确认这个调用必定失败、本身没用，现在还
确认了会在高频场景下制造额外开销）。10 处触发菜单的调用点（鼠标/按键/菜单呼出）保留 `NowPts()`，
因为它们触发频率很低（用户操作才会触发一次），即使传过去的时间依然会被拒绝，开销也可以忽略。

**请用户关闭播放器窗口、完整重新打开**，这样才能清除那个卡在"开"状态的详细日志开关，否则即使这次代码
改了，日志量仍然会很大（虽然不会再是热循环触发的那部分）。

### 编译结果
2026-12-05 00:48:04 开始的 main 编译于 00:49:28 成功（`build_ok`，约1分25秒，无编译问题）。

### 待复测
重新打开播放器后，专测倩女幽魂：菜单出现、背景切到带声音内容的那一瞬间，是否还会立刻卡一下。如果这次
不卡了，说明这就是真正的根因（是我们自己这几轮尝试引入的，不是本来就有的老冻结问题）；如果还卡，说明
还有别的因素，需要继续查，但至少这个明确的隐患已经排除。

## 按新发现落地：把触发菜单的调用全部换成光盘自己的当前时间，不再传"不知道"（2026-12-05 00:2x 编译，待复测）

用户决定趁着刚找到线索再试一步。已实现、已本机编译，还没测。

### 改动：10 处调用，全部换掉
`BDNavigator.h` 新增 `NowPts()`：直接读光盘库自己报告的"现在播到哪了"（`bdnav_tell_time()`，和进度条
一直在用的是同一个读取函数，拿到的值对库自己来说必然有效，不会像 `bd_set_scr` 那样因为坐标系不对被拒）。

`BDNavigator.cpp` 里所有会触发/操作菜单的调用——自动弹菜单、鼠标悬停、鼠标点击、键盘按键、主菜单、
弹出菜单，一共 10 处——把原来写死传入的 `-1`（"不知道现在几点"）全部换成 `NowPts()`。这是上一轮日志
分析直接指向的具体位置，不是另一次新的猜测。

### 编译结果
2026-12-05 00:23:23 开始的 main 编译于 00:24:53 成功（`build_ok`，约1分30秒，无编译问题）。dll 本轮未改，
不需要重新编译。

### 待复测
KARA 优先测（这是诊断链条最初发现问题的那张盘）：
1. 弹出菜单延迟是否消失或明显缩短。
2. 日志里 "disc pts" 字段是否终于不再是 -1（应该是一个具体数字，和 `bdnav_tell_time()` 返回的当前
   标题时间一致），"target" 字段是否也跟着变成合理的秒数。
如果 KARA 有改善，再顺手回归倩女幽魂、巴黎探戈，确认它们保持"等片头放完才出现"的效果没有被这次改动
带偏。

## 详细日志揪出了真正原因：不是光盘没有时间戳机制，是我们自己到处传了"不知道"（2026-12-05 00:1x，分析完成，等用户决定是否继续）

用户用开了详细日志的版本复测了 KARA，日志里这次有决定性证据，而且牵出了一个比预想更大的发现。

### 关键证据链
1. 我们每次把播放进度告诉光盘库（`bdnav_set_scr`）时，底层库日志里都记录了一行"时间戳在片段起点
   之前"，**整次会话2474次调用，一次没成功过**——说明我们喂的那个数值，和光盘库内部认的时间坐标，
   根本不是同一个基准，一直被当成无效值拒收。
2. 但同一份日志也显示，光盘库内部的播放时钟（PSR8）其实**自己在正常走**，从一个值跳到另一个值，
   跟我们那些被拒收的调用完全没关系——它是跟着实际读到的数据自己更新的，根本不需要我们手动喂。
3. 真正的大发现：翻了我们自己调用光盘库的全部代码，**凡是"用户操作/自动触发菜单"这一类函数（鼠标点击、
   按键、自动弹菜单），我们传给光盘库的"现在几点"这个参数，写的全部是字面意义上的 -1（"不知道"）**——
   包括这次 KARA 自动弹出菜单那一行代码本身。库文档里 -1 的含义就是"不告诉你现在几点"。我们一直在
   主动告诉光盘库"不知道现在几点"，它当然没法在返回的菜单画面里标注一个准确的时间点——这不是光盘库的
   限制，是我们自己每次都没把已经算出来的时间告诉它。

换句话说：光盘自己内部有时钟、也在正常走，只是我们调用触发菜单的那些函数时，一直没把"现在几点"这个
已经有的数据传进去，等于每次都主动把这条信息抹掉了。

### 为什么现在还不建议直接动手改
这个发现指向一个具体、有依据的下一步（把这些调用里的 -1 换成我们已经在用的"当前标题时间"），但：
- 库里另有一组函数（`bdnav_tell_time`/`bdnav_seek_time`，进度条和跳转一直在用）用的是"标题时间"这个
  坐标系；而被拒收的 `bdnav_set_scr` 更可能要的是另一种"原始片段时间"坐标系——这两套坐标系在同一份
  文档里写得含糊，只能通过改一处测一处来验证，不能一次性确定。
- 今晚已经为这件事做了很多轮尝试，有效的改动（去掉猜测判断、改用标记位置）已经稳定在"倩女幽魂/巴黎
  探戈正确，KARA 差 1-2 秒"这个状态，这是目前为止最好、也最稳的结果。

### 现状
当前运行的版本 = 22:43-22:44 那版的效果（没有变差）。这次的发现本身很有价值，已经写进移交文档，下次
接手可以直接从"把触发菜单的调用里的 -1 换成当前标题时间"这一步继续试，而不用从头再找线索。

## 诚实复核：喂 SCR 这个修复没有任何效果，pts 依然恒为 -1——开详细日志找真正答案，暂不再盲猜（2026-12-04 23:5x）

用户复测反馈"效果还是和上轮一样"，并追问是没生效还是生效了也没用。查证：

### 确认已生效，但毫无效果——日志实锤
- 这版 exe 编译时间（23:37）确实晚于用户复测时间，改动确实被执行了。
- 但新一轮日志里，**所有三张盘、每一次"menu plane: appears"，"disc pts" 字段依然全部是 -1**，和上一轮
  一字不差。也就是说"每次读取都把播放进度喂给光盘库"这个动作完全没有让光盘库开始给出真实时间戳。
- 进一步想明白了为什么"效果和上轮一样"不是错觉、是必然：既然 `pts90k` 一直是 -1，代码里"有没有拿到
  目标时间"这个标记就一直是"没拿到"，于是全程都在走那条"退回旧办法"的保底分支——这条保底分支，就是
  上上轮（22:43-22:44）验证过的那套"无条件按住、等标记位置被播放到"的逻辑，和本轮毫无差别是必然结果，
  不是巧合，也不是没生效，是生效了但一直在吃保底分支。

### 诚实的新判断：喂 SCR 这步可能本身就不是缺失的那一环
按官方头文件注释，`bd_set_scr` 的字面说明是"更新当前 pts"，但喂了之后 pts 依然恒为 -1，说明这个
字段unknown的真正原因，大概率不是"缺一步没告诉它当前播放位置"，而是：**大多数普通菜单（没有动画翻页
效果的静态按钮菜单）本身就不带这个精确调度时间**——这个字段在蓝光规格里更可能只服务于少数"带动画过渡
效果"的菜单，普通菜单天生就没有这个值可用，不是我们代码缺了什么。这是基于观察到的行为（喂了依然没用）
做出的新判断，还不是最终定论。

### 没有继续盲猜，而是开了详细日志，等一次有真凭实据的复测
继续靠猜"是不是还差一步"已经不是办法。已经打开了光盘导航库自带的详细调试日志开关（`builds\local\
bdnav_debug.txt` 已创建），下次复测（哪怕只测 KARA 一张盘）时，日志会包含光盘库内部关于图形控制器、
时钟、覆盖层刷新的详细记录——这能直接告诉我们这个 pts 字段在库内部到底是怎么产生的，而不是我们在外面
拍脑袋猜。

### 现状诚实总结
- 当前运行的实际效果 = 22:43-22:44 那版（倩女幽魂/巴黎探戈已经基本正确，KARA 约1-2秒延迟），这是目前
  达到过的最好状态，没有因为这几轮的尝试变差。
- "读取光盘精确时间戳"这条路目前被现实数据证明走不通（至少对这几张测试盘的普通菜单不适用），不再投入
  更多精力在"猜测还差哪一步"上，转为用详细日志拿真实证据。
- 本轮没有新的代码改动（只打开了一个已存在的日志开关），不需要重新编译。

### 待复测
用 KARA 跑一次到弹菜单那一步即可（不需要测全部四张盘），日志会自动带上库内部的详细记录，发回来后我来看
真正的内部机制是什么。复测完成后记得删除 `bdnav_debug.txt`，恢复安静日志（文件里也写了这句提示）。

## 菜单按钮真根因找到：pts90k 管线本身是对的，但光盘拿到的时间戳一直是"不知道"（2026-12-04 23:3x 编译，待复测）

用户复测后反馈：结果和改动前一模一样（倩女幽魂正确、巴黎探戈接近正常、KARA 仍延迟约2秒），追问"确认修改
了吗"——先确认：改动确实部署了（exe/dll 时间戳都晚于复测时间，不是没生效）；但查日志发现新加的诊断字段
一直显示 **"disc pts -1"**——也就是说光盘每次都明确告诉我们"这块内容该在什么时候出现"这件事上，答案是
"不知道"，不是给了一个具体时间点。管线本身没有错（字段确实从 dll 传到了主程序、换算逻辑也确实被执行
了），但源头上一直拿不到有效数据，所以表现跟改之前一样。

### 真根因：libbluray 的"系统时钟参考"从来没人喂给它，它没法给内容打时间戳
蓝光标准里有个叫 SCR（系统时钟参考）的东西——光盘导航库（libbluray）需要应用程序（也就是播放器）
告诉它"现在实际播放到哪了"，它才能准确回答"这个画面该在什么时刻出现"。bdnav.dll 这个底层组件其实早就
对外提供了设置这个时钟的接口（`bdnav_set_scr`），但**翻遍整个播放器代码，这个接口从头到尾没有被调用
过一次**——相当于一直没人告诉光盘库"现在播到哪了"，它自然没法在通知里给出准确时间戳，只能老实说"不
知道"（pts = -1）。这不是上一轮那套换算逻辑的问题，是更底层缺了一步，上一轮的改动虽然方向完全正确，
但没有这一步就等于空中楼阁。

### 修复：把播放器自己的实时播放进度，持续告诉光盘库
在读取数据的循环里（`CBDNavigator::ReadTS`，每次读取都会执行，本来就在跟光盘库打交道），加了一行：
每次读取前，把当前播放时钟（`GetStreamTime()`）换算成光盘库用的计时单位，调用 `bdnav_set_scr` 告诉它。
这样光盘库就能一直知道播放器现在实际播到哪了，后续它在"这块内容该显示了"的通知里给出的时间戳，才会是
真实有效的值，而不是"不知道"。

这一行之外没有改动任何上一轮的换算逻辑（已经是对的，只是一直没有数据可用）。

### 编译结果
2026-12-04 23:36:09 开始的 main 编译于 23:37:30 成功（`build_ok`，约1分20秒，无编译问题）。dll 本轮未改，
不需要重新编译（上一轮的 API v8 结构体和字段都还在，这次只是让这个字段终于能拿到真实数据）。

### 待复测
倩女幽魂两部、巴黎探戈、KARA 全部回归：
1. **KARA 是关键验证点**：这次应该真正感觉不到明显延迟了。
2. 顺手看日志里 "disc pts" 这个字段，确认不再是 -1，而是一个具体数字（比如几千到几万不等，取决于播到
   哪了）；"target" 字段也应该不再是 -1.000，而是一个合理的秒数。
3. 倩女幽魂、巴黎探戈应该维持"等片头放完才出现"的效果。

## 菜单按钮彻底方案落地：读取光盘自带的精确显示时间戳（bdnav.dll API v8，dll+exe 已配套重编）（2026-12-04 23:2x）

用户确认要现在做这个彻底方案。已完成，dll 和主程序都已重新编译并部署，还没有实测。

### 实现：libbluray 本来就会把"这块内容该在光盘自己时间轴哪一刻出现"告诉我们，之前完全没有接住
查了光盘导航库的覆盖层回调接口：无论是 HDMV（调色板叠加）还是 BD-J（ARGB 叠加），每次"这批内容画完，
可以显示了"的通知（FLUSH 事件）都带着一个 `pts`字段——官方文档写的是"on video grid"，实际和
`bdnav_tell_time()`/`bdnav_seek_time()` 用的是同一个计时基准（90kHz，光盘自己的标题时间轴）。这是光盘
制作时写好的，不是任何形式的估算。

- **`bdmenu/bdnav/bdnav.c`**：给内部的 `PLANE` 结构体加一个 `pts` 字段，在 HDMV 和 BD-J 两条 FLUSH 处理
  路径里都把这次 `ov->pts` 存下来；`bdnav_lock_plane()` 对外暴露为新字段 `pts90k`。
- **`bdnav_api.h`**：`BDNAV_PLANE` 结构体加 `int64_t pts90k`；API 版本号 7→8（dll 和主程序的版本校验
  会在加载时自动核对，不匹配直接报错回退，不会悄悄用错版本）。

### 用法：把这个时间戳接入已有的、一直很准的"位置换算"机制，不是另起一套
项目里早就有一套"标题时间 ↔ 播放时钟"的双向换算（`m_anchors`，`AddAnchor()`/`GetTitlePos()` 一直在用，
进度条显示的时间就是靠它）。新代码只是多做一步：拿到光盘给的目标时间点后，查一下当前时间点对应的锚点，
用这个锚点的"（标题时间，播放时钟）"对子，把目标时间点换算成"对应的播放时钟应该是多少"——如果换算出来
的目标时间已经过去了（≤现在），说明该显示了，不用等；如果还在未来，就等到播放时钟真的走到那一刻。

这完全取代了之前几轮一直在用、一直出错的"猜"（比较段编号、估超前秒数）：
- KARA 自己弹菜单：光盘给的时间点基本就是"现在"，换算结果立刻通过，不再有任何人为等待。
- 倩女幽魂、巴黎探戈：光盘给的时间点是片头放完之后，换算结果在未来，会一直等到播放真的到那里。

原来"等太久就放弃、强行显示"的保险（固定45秒）还保留，但现在只在"光盘没给出合理时间戳、或者当前完全
没有任何锚点可用"这种异常情况下才会退回旧的位置标记方式，正常情况下不会碰到这条保险。

日志里"menu plane: appears"这一行现在会带上光盘给的原始时间戳和换算出的目标时间，方便直接核对换算
结果对不对。

### 编译结果
- `dll` 命令：23:24:48 完成，`dll_ok`（只有和本次改动无关的既有警告，没有错误）。
- `main` 命令：23:24:59 开始，23:26:28 完成，`build_ok`，无编译问题。
- exe（23:26:25）比 dll（23:24:48）更晚部署，两者是配套的新版本，不会出现版本不匹配。

### 待复测
倩女幽魂两部、巴黎探戈、KARA 全部回归一遍：
1. 倩女幽魂、巴黎探戈：菜单按钮应该维持"等片头放完、画面切到菜单才出现"的正确效果。
2. **KARA 是本轮的关键验证点**：弹出菜单这次应该基本感觉不到延迟（不再是"约1秒"或"接近2秒"，而是
   跟着正片几乎同时出现）。
3. 顺手看一眼日志里新加的 "disc pts ... -> target ..." 字段，确认换算结果合理（倩女幽魂/巴黎探戈的
   target 应该明显大于"现在"，KARA 的 target 应该约等于或小于"现在"）。

冻结问题本轮未处理（上一轮已确认需要新的渲染/音频侧诊断，放下一轮）。

## 诚实纠正：低缓冲兜底假设被新数据推翻，已撤回；找到菜单时机的真正解法但需要用户确认再动（2026-12-04 23:0x 编译，待用户测）

用户反馈：KARA 延迟变得更明显（约2秒，比上一轮更差）；巴黎探戈已经接近正常（提前半秒出现）；倩女幽魂
时机正确；冻结依旧。深入核查新日志后，有两个重要发现，诚实记录如下。

### 一、冻结：上一轮的"低缓冲兜底"假设被这次新数据直接推翻
核对本轮倩女幽魂复现冻结的那一刻：画面真正停住（渲染帧数计数器和播放时钟双双约1秒不动，两个独立信号
互相印证，是真冻结不是误报）的那个精确瞬间，缓冲区里其实还有 **0.4~0.55 MB** 数据——远高于上一轮设的
"低于512KB才兜底"这条线，这条新规则根本没有被触发。说明"存货见底"这个假设是错的，冻结的真正原因不在
"有没有存货"这一层。

更麻烦的是，上一轮加的这条规则本身还带来了一个新副作用：日志显示，在正常播放、完全没有冻结的时候，
缓冲区天然就会在 0~0.5MB 之间来回摆动（这是分离器消耗速度和我们按小块读取的节奏共同决定的正常现象），
而"低于512KB"这条线恰好总是能命中这个正常摆动范围——结果变成了这条"兜底"几乎一直在触发，把原本设计
好的"别读得比播放快太多"节流机制基本废掉了（日志里能看到以每秒十次左右的频率不停"启动→立刻被兜底打断
→再启动"，正常运行时就在空转）。这个改动不仅没解决冻结，反而制造了新的噪音，很可能是这次 KARA 延迟
变得更明显的一部分原因。**已经撤回**（`BDNavReader.cpp`，去掉低缓冲判断分支，恢复成只看"超前多少"）。

真正的线索指向别处：冻结那一刻，数据读取本身一直很正常（没有变慢的迹象），但播放时钟和渲染器实际画出的
帧数——这是两个完全独立的信号来源——同时在约1秒内完全不动。这说明问题不在"读得够不够快/够不够多"，
是播放链路更下游的某个环节（大概率是音频渲染/时钟这一侧，因为它通常主导整体播放节奏）本身卡顿了一下，
已经超出读取/分离器这一层代码能管的范围。这部分需要专门针对渲染和音频链路设计新的诊断工具，这次没有
现成手段看到那一层，放到下一轮。

### 二、菜单按钮：找到了真正符合用户思路的答案——光盘本身就带着精确时间点，我们一直没去用
用户这轮的反馈直接点出了问题：KARA 变慢证明"只看是否用户刚触发"这个判断太粗——它没法区分"马上要换新
内容、真该等"和"内容根本没变、不该等"这两种情况，而这两种情况在"读取超前多少"这个指标上长得一样
（都是约3~4秒的正常缓冲超前量）。

查了光盘库的底层接口后发现：**光盘自己在"这块菜单图案准备好了，可以显示"的通知里，其实带着一个精确的
时间戳**——明确告诉我们"这块内容应该在光盘自己时间轴的哪一刻呈现"，这是从光盘内部的菜单编排数据里来
的，不是估出来的。但我们现在完全没有读取、使用这个时间戳，而是用"当时我们刚好读到哪个字节位置"去替代
它——这正是不准的根源。这正好吻合用户说的"光盘结构是确定的，不应该靠猜"：光盘已经把精确答案给我们了，
我们一直没去接。

用上这个真实时间戳后，不再需要任何"是否同一段""超前多少秒"之类的判断：直接比较"现在播放到光盘时间轴
的哪一刻"和"光盘说的这块内容该在哪一刻出现"，哪个数字大就知道该不该等、还要等多久——不会再有倩女幽魂
那次的竞态问题（两个记录不同步导致判断用了旧值），也不会再有巴黎探戈那次因为估算超时不准而提前放出的
问题，更不会有 KARA 被错误地按"读取超前量"卡住等待的问题（KARA 自己弹菜单时，光盘给的时间戳本来就约等
于"现在"，不会有不必要的等待）。

**这个修复涉及的改动范围**：精确时间戳在蓝光解析这个独立底层组件（`bdnav.dll`）内部产生，需要改它的
对外接口才能把这个值传给主程序——这类接口改动历史上每次都需要同时重新编译 dll 和主程序（两者有版本号
匹配校验），风险和改动面都比这几轮纯主程序内部的调整大一些。已经和用户说明情况，等用户确认是否现在
就做这个更彻底的修复，还是先维持现状观察几天。

### 本轮已落地的改动（低风险，已编译）
只有"撤回低缓冲兜底、恢复原来的超前量节流判断"这一项。菜单按钮的判断逻辑本身（倩女幽魂、巴黎探戈已经
正确的那部分）本轮未动。

### 编译结果
2026-12-04 23:00:55 开始的 main 编译于 23:02:05 成功（`build_ok`，约1分10秒，无编译问题）。

### 待复测 / 待决策
1. KARA 的延迟这次应该会回落到之前"约1秒"的水平（去掉了会相互干扰的兜底噪音），但不会完全消失——要
   彻底解决需要上面那个"读取光盘真实时间戳"的大改动，等用户决定。
2. 冻结：本轮未改，不需要复测，等下一轮有新的渲染/音频侧诊断再排查。
3. **待用户决策**：是否现在就做"读取光盘真实菜单时间戳"这个改动（涉及 bdnav.dll 接口版本升级，dll+exe
   需要一起重编译）。

## 根本性简化：去掉所有"要不要等"的猜测判断，直接信任已有的精确位置机制；冻结加低缓冲兜底（2026-12-04 22:4x 编译，待用户测）

用户这轮指出了问题的本质：光盘结构是确定的（片头多长、菜单在哪都是写死的数据），不应该靠猜测（无论是猜
秒数还是猜段编号）去判断"要不要等"，应该直接利用已经精确知道的位置信息去调度。这个思路是对的，而且代码
里本来就有这样一套精确机制，只是之前一直没有完全信任它、在它前面多加了一层会出错的猜测判断。

### 发现：精确的"等到真正播到那里"机制一直都在，问题只在"要不要启用它"这一步
`QueueMarker(kMarkMenuShow)` 会在菜单图层刚出现的那一刻，给当时光盘正在读取的那个精确数据位置打一个标记；
分离器真正demux到这个位置、把对应的数据包送下去之后，会记录下这个位置对应的**真实播放时钟**；
`ShowGateOpen()` 就是在等播放时钟真正追到这个值才放行。这整套机制完全基于光盘自己的数据结构（字节位置→
真实时间戳），不是任何形式的估算。

问题只出在"要不要启用这套机制"这一步：之前几轮一直想在菜单刚出现的瞬间，用某种猜测（超前几秒、是不是
同一段编号）去预判"这次要不要等"——而这步预判本身就不可靠（倩女幽魂那次的根因正是"光盘通知菜单出现"和
"我们自己更新当前段编号"这两件事不同步，预判用到了更新前的旧值）。

### 修复：不再预判，只看"是不是用户自己刚触发的"，其余一律交给精确机制决定
新逻辑：只要这次菜单不是由用户最近的操作触发的，就无条件启用上面那套精确机制，由它自己决定具体什么时候
放出来——不再需要猜测任何秒数或比较任何段编号：
- KARA 自己弹的菜单：标记的位置几乎立刻就会被播放到（无缝衔接），精确机制几乎瞬间放行，效果上就是
  "立刻出现"。
- 倩女幽魂、巴黎探戈：标记的位置在片头尾部，播放时钟要放完片头才能追到，精确机制会一直等到那时候，
  效果上就是"等到菜单时和菜单同时出现"。
这完全不针对任何盘的名字或类型，也不需要调任何数字——由光盘自己的结构（通过这个标记）决定等多久。

### 顺带修正：保底超时不再靠猜，改成纯粹的兜底
精确机制本身理论上可能因为某种边界情况（数据被截断、标记没能转换成真实时间戳等）失效，所以保留了一个
"最多等多久就放弃、强行显示"的保险。之前这个保险的时长是按"超前多少秒"估算出来的——这正是巴黎探戈那次
出问题的原因：估算值（约7秒）比那次实际需要的时间短，保险提前触发，把菜单在不该出现的时候放了出来。
现在改成一个固定的、很宽松的值（45秒），不再去估算——正常情况下精确机制会在远早于45秒之前就自己放行，
这个保底只在光盘真的出了异常时才会被触发到。

### 冻结：加了一条"存货快耗尽时不管超前多少都先读一点"的规则
上一轮已经确认：冻结发生在"数据超前播放的时间"仍然很大、但我们自己缓冲区里的存货已经薄到只有十几到
一百多KB的那个精确窗口——现有的"别读太快"限流只看"超前多少"，完全不管"手里还剩多少"，所以存货见底时
它还在按兵不动，稍微赶上一次读盘的小延迟，存货就被播放耗尽，画面真的卡一下。

修复：限流条件里新增一条旁路——只要当前缓冲区里的数据量低于一个安全线（512KB，比日志里见过的最低点
留了足够余量），就不管超前多少，先读一点垫上，不让存货彻底见底。这不会打乱"别读太快"原来的整体节奏
（正常情况下根本不会触发这条旁路），只是在存货快耗尽的那个精确瞬间给了一个兜底机会。日志里"限流解除"
那一行现在会标注这次解除是不是靠这条旁路触发的，方便下次复现时直接确认。

### 编译结果
2026-12-04 22:43:24 开始的 main 编译于 22:44:48 成功（`build_ok`，约1分25秒，无编译问题）。

### 待复测
1. 倩女幽魂两部、巴黎探戈、KARA 全部回归：菜单按钮这次应该是——倩女幽魂、巴黎探戈都等到片头真正放完、
   画面切到菜单画面才出现按钮；KARA 应该感觉不到明显等待（之前"晚1秒"的代价这次应该基本消失，因为不再
   靠估算的秒数去卡它，而是直接看它自己的标记位置多快被播放到）。
2. 倩女幽魂复现冻结那个精确位置：如果还卡，看日志里这次"限流解除"那一行的"low-buffer override"是不是
   变成了1（说明这条新规则生效了，但可能还需要再调安全线的大小）；如果完全不卡了，说明这条旁路规则解决
   了问题。

## HDMV 菜单按钮：改用"是不是同一段内容"代替"超前几秒"，不再按盘调数字；冻结：加两处更精确的诊断（2026-12-04 22:0x 编译，待用户测）

用户这轮的反馈很关键：之前反复调"超前多少秒"这个数字——1.5秒、8秒——每次都是顾此失彼（某张盘好了，另一张
又错），根本原因是"超前几秒"这个指标从一开始就不是正确的判断依据：同样是"超前3~4秒"，在KARA自己弹菜单
那种无缝衔接的场景里是正常现象（不该等），在巴黎探戈片头换段的场景里却是"真的提前了"（该等）——秒数完全
分不出这两种情况的区别，这也是为什么调阈值这条路走了四五轮还在原地打转。

### 新方案：不再猜秒数，直接比较"菜单数据属于哪一段"和"屏幕上正在放哪一段"
已有一套"时间锚点"机制（`m_anchors`），记录了每个播放位置对应哪一个播放列表（也就是"段"）——这套机制
本来就一直在用，没有任何可靠性问题。现在改成：菜单图层刚出现的那一刻，直接查一下"当前播放时钟对应的锚点，
它的播放列表编号是多少"，和"菜单数据本身所属的播放列表编号"（`m_playlist`，这是读取进度，总是比画面
播放进度超前）做比较——
- **编号不一样**：说明菜单属于下一段，但屏幕上还在放上一段的内容，这是真的"提前"了，要等。
- **编号一样**：说明菜单和屏幕上正在放的其实是同一段内容（只是读取天然会跑得比播放快一点），不需要等。

这条判断完全不依赖任何写死的秒数，三张测试盘用同一套逻辑能正确区分：
- 倩女幽魂：菜单出现那一刻，屏幕还在放片头（第0段），菜单数据已经是第1段——不同段，correctly 要等。
- 巴黎探戈第三段：菜单出现那一刻，屏幕还在放上一段片头，菜单数据是新换的段——不同段，correctly 要等
  （这是之前"按秒数判断"门槛每次都漏判的那张盘，这次用新逻辑能接住）。
- KARA自己弹的菜单：虽然技术上也换了一次"段"，但这次切换是无缝衔接（画面本身没有跳动），菜单出现时
  屏幕实际上已经进入新段只差很短的时间，两边编号this刻大概率一致——correctly 不用等。

真正放出来的时机（追踪菜单数据所在位置、等画面真正播到那里）这部分代码本来就很精确，完全没动，只是换了
"要不要开始等"这一步的判断方式。改动不针对任何盘的名字或类型写特殊分支。

### 冻结：加了两处更精确的诊断
用新加的"实际画了多少帧"诊断确认了：卡顿只发生在切到菜单内容之后约1秒的一个精确窗口内（不是之前以为的
"读太快"那25秒），同一时刻有一次"两次读取之间隔了1078毫秒"的记录，而且这段时间我们自己缓冲区里的数据量
一直很薄（只有0.1MB）。这指向一个具体猜测：**不是磁盘真的变慢了，是我们自己"别读太快"的限流机制在控制
读取节奏，缓冲区薄到只要有一点点额外延迟就会让画面真的跟不上**——但现有日志还不能实锤，因为"两次读取
之间隔了多久"这个指标，混杂了"真的在等磁盘"和"我们自己故意按住不读"两种情况，分不清。

已加两处新诊断（都是纯日志，没有改变任何实际行为）：
1. **把限流的每一次"按住又放开"都单独记一行**：之前的代码只记录限流"刚开始按住"的那一刻，一次限流
   如果很快（一两秒内）就解除了，中间发生了什么完全没有记录——这正好是这次冻结（约1秒）的量级，现有
   日志天生看不到。现在限流解除的那一刻，无论持续了多久，都会记一行："这次按住实际持续了多少毫秒，
   解除时画面播到哪、视频数据送到哪、缓冲区还剩多少"。
2. **画面没在涨的那个瞬间，也记一下缓冲区还剩多少**：和"实际画了多少帧"的诊断合在一起看，直接确认那
   一刻是不是刚好缓冲区被耗尽。

下次复现冻结时，把这两类新日志拼起来看：如果"限流按住"记录显示那次持续了大约1秒、解除时缓冲区几乎是空的，
就实锤是我们自己的限流机制在这个精确窗口里缓冲区薄到扛不住一点点延迟；如果限流记录和冻结时间点对不上，
说明问题在别的地方，需要继续往下查。

### 编译结果
2026-12-04 22:08:24 开始的 main 编译于 22:09:57 成功（`build_ok`，约1分35秒；中途一次因为 GetUnreadSize()
是私有成员访问不到，加了一个公开的转发方法后重新编译通过）。

### 待复测
1. 倩女幽魂两部、巴黎探戈、KARA 全部回归一遍：菜单按钮应该维持上一轮"倩女幽魂正确"的效果，同时巴黎
   探戈这次应该也变成要等画面追上去才出现；KARA 的弹出菜单正常情况下不受影响（如果因为两边"段编号"
   碰巧在某个瞬间不一致，可能会比现在晚大约1秒左右出现——这1秒恰好是它真正进入新段的时间点，不是出了
   问题）。
2. 倩女幽魂复现冻结那个精确位置：日志里找"read-ahead throttle released after ... ms"这一行，和
   "stall check"里新加的"unread ... MB"字段对照着看。

## 菜单按钮：巴黎探戈维持待办不处理；冻结问题加了独立于我们自己计算逻辑的新诊断（2026-12-04 21:2x 编译，待用户测）

用户这轮确认：倩女幽魂两部的菜单按钮位置已经对了（等菜单真正出现才显示），这项**完成**。巴黎探戈第三段
片头仍然提前出现——这个不是这轮要修的范围：它的"数据超前画面"量只有约4.2秒，本来就低于判断"异常"的门槛
（8秒），所以一直被正确判定为"不需要按住"。这是之前就记录过的独立架构性待办（HDMV盘缺一层通用的"等真实
画面"保护），继续放在待办里，不在这次改动范围内处理。

### 冻结问题：加了一道独立、更直接的证据来源
用户要求"如果日志诊断不够就加"，而且强调冻结是"百分百同一位置必现"——这是个好消息，说明不是偶发竞态，
是一个可以稳定复现、值得花诊断力气去彻底查清楚的问题。

现有诊断（"数据已送出时间"和"播放时钟"的差值）有一个结构性的局限：这两个数字都是**我们自己**在分离器/
读取线程里算出来的，如果这套计算本身有什么没想到的边界情况，算出来的"冻结"就可能只是我们自己记错了账，
不代表画面真的卡住了——反过来，也可能确实卡住了，但我们目前的诊断只能告诉我们"我们认为卡住了"，不能
直接证明"屏幕上真的没有新画面"。这两种可能从现有日志上看起来一模一样，无法区分，而这正是继续往下查之前
必须先搞清楚的第一个问题。

**新加的诊断**（独立信号源，不依赖我们自己的任何计算）：播放器里一直有一个标准的质量监控接口
（`IQualProp`），可以直接问正在跑的渲染器"到现在为止一共画了多少帧"——这个数字完全来自渲染器自己的计数，
跟我们自己算的时间戳、节流阀之类的逻辑毫无关系。新加的代码：只要数据超前画面超过1秒（和现有节流阀触发
的条件是同一类情况），每隔半秒就去问一次这个帧数，和上一次比对——帧数还在涨，说明画面确实在正常播放，
只是我们自己的记账比较保守；帧数完全不涨，才是实锤画面真的卡死了。

这样下次复现时，新日志能直接把"到底是哪一种"钉死，不再是推测：
- 如果帧数一直在涨：说明用户看到的"画面冻结"实际发生在别的地方（比如渲染器收到画面但没有送上屏幕），
  现有的分离器/读取线程诊断完全查错了方向，需要往渲染器那一层继续查；
- 如果帧数真的不涨：实锤播放确实被卡住了，而且是在我们自己已经怀疑的"数据超前、读取节流阀生效"这个
  范围内卡住的，下一步就有明确方向去看节流阀和软切换具体在哪个环节互相绊住了。

（过程记录：本轮编译中途用户电脑短暂离线，诊断代码的字符串拼接出现过一次因为 `CString::Format()` 返回
void、不能像 `CString` 对象那样链式调用 `.GetString()` 的编译错误，已改成先把结果存进一个局部变量再用，
重新编译通过，和诊断逻辑本身无关，是单纯的语法问题。）

### 编译结果
2026-12-04 21:26:57 开始的 main 编译于 21:28:37 成功（`build_ok`，约1分40秒，无编译问题）。

### 待复测
倩女幽魂复现冻结那个固定位置，日志里找 "stall check: ahead ... frames drawn ..." 这几行，看帧数是不是
在涨。

## 菜单按钮：第四个、真正最后的根因——"等画面追上"机制本身设计正确，但有个固定4秒的应急超时在抢跑（2026-12-04 20:4x 编译，待复测）

用户这轮反馈很关键：不接受"针对某张盘调阈值"的修法，明确要求通用、符合逻辑的行为——电影类的盘（巴黎探戈、
倩女幽魂）菜单按钮应该跟着真正的菜单画面一起出现，不应该单独先出现在片头上；KARA 这种没有按钮图案、单纯
弹出菜单的盘，应该在它自己的触发时机（主标题开始播放）就出现。这个要求本身是对的，而且上一轮的"8秒阈值"
修法已经让**判断本身**变对了——日志证实：倩女幽魂这次确实被正确判定为"held back for its data to play"
（超前 27.861 秒，远超 8 秒阈值，应该按住）；巴黎探戈第三段的超前量只有 4.222 秒，低于阈值，"shown
immediately" 也完全正确（这张盘本身超前量不够大，提前出现是之前就留着没处理的独立架构性待办项，不是这轮
引入的回归，上一轮分析已经说明过）。问题不在"要不要按住"这个判断本身，而在按住之后"什么时候真正放出来"
这一步。

### 真正根因：按住之后，依赖的是"画面播放时钟追上数据位置"，但有一个硬编码4秒的应急出口会提前打断这个等待
"按住"生效后，正确的释放条件应该是：等播放时钟（`GetStreamTime()`，代表画面实际播到哪了）追上菜单数据
真正所在的位置（`m_rtShowAt`，这是通过给对应字节位置的数据打时间戳标记、等它被实际播放时記录下来的，这
套机制本身设计是对的、通用的，不针对任何单张盘）。但同时代码里还留了一条"应急出口"：如果等了固定4秒还没
追上，不管有没有追上，直接强行放出来——这是几轮以前专门给 BD-J 菜单设计的保险丝（当时假设的场景是"等
一两秒的小差距，万一哪里卡住了，别让菜单永远卡住不出来"）。

倩女幽魂这次的超前量是 27.861 秒，而画面是按真实播放速度（1倍速）往前走的——这意味着要让画面真的追上
这批数据，需要实打实等 27 秒左右的真实播放时间，根本不是几秒钟的事。但那个应急出口在固定的第4秒就强行
打断了等待，这时候画面还停留在片头开头没多久的位置，远没有真正播到菜单那一段——所以用户看到的是"按钮在
第一段片头就出现"：不是没有按住，是正确地按住了，但保险丝在真正该放的时间点之前，提前把它掐断了。

### 修复：应急出口的等待时长，按住的时候留下的"超前多少"顺手算出来，不再是写死的4秒
用之前已经算好的"数据超前画面多久"这个数值，在决定要按住的同一刻，顺手算出这次应该给多久的应急等待时间
（超前量 + 3秒余量，下限保留原来的4秒——给只差一点点的场景用，上限封顶60秒——避免真的遇到画面播放时钟
彻底卡死不动的极端情况时菜单永远卡住）。这样：
- 倩女幽魂（超前27.861秒）：应急时长变成约31秒，画面会在这期间按真实速度追完整段片头，到真正切到菜单
  画面那一刻，`GetStreamTime()`自然追上`m_rtShowAt`，正常释放（不需要等到31秒的应急时长，大概率提前
  通过"追上"这条路释放）。
- KARA（超前通常在3~4秒左右）、巴黎探戈（4.222秒）：这两种场景原本就在旧的4秒应急时长内很快能追上，
  这次改动对它们没有任何影响，行为保持不变。
这是一套完全通用的机制，没有为任何一张盘的名字或类型写特殊分支——"按多久"直接由"超前多少"这同一个已经
在算的数字决定，电影类长片头、工具类短片头都适用同一条公式。

### 编译结果
2026-12-04 20:42:58 开始的 main 编译于 20:44:33 成功（`build_ok`，约1分35秒，无编译问题）。

### 待复测
倩女幽魂两部：菜单按钮这次应该要等片头真正播完、画面切到菜单那一刻才出现，而不是开场没多久就能点；KARA
和巴黎探戈应该和上一轮一样、没有变化。日志里新增的 "timeout budget was ... ms" 字段可以核对这次给的
应急时长是不是跟着超前量变了。

## 菜单按钮问题：真正根因找到——不是阈值问题，是另一条代码路径完全绕过了我们的保护（2026-12-04 20:2x 编译，待复测）

用户用上一轮的诊断版复测，带回四组数据，结果和预期不符：倩女幽魂1延迟了约1秒但位置仍不对；倩女幽魂2完全没
变化（还是一上来就出现）；**KARA 的弹出菜单这次反而多了1秒延迟（以前没有）**；巴黎探戈第三段里出现得比
之前还晚一点。这组结果说明上一轮的改动方向没抓到真正的根因，仔细查了代码，找到了三个独立问题叠在一起：

### 根因1（最关键）：我们的"按住不放"保护从一开始就被另一条代码路径绕开了
`CBDNavigator::OnNotify` 里设置的 `m_bShowGate` 标志，设计上要靠主窗口每 40 毫秒轮询一次
`PollShowGate()` 来判断"画面追上了没有，可以放出来了没有"。但同时，MainFrm 里处理"有新菜单内容"这类
普通通知消息的那一段代码（`nav.NotifyHandled()` 之后那一块），**完全不看这个标志，直接无条件调用
`BDNavUpdateMenu(false)` 把菜单显示出来**——这是不同的两处代码在各自做各自的事，彼此没有协调。

这完全解释了观察到的现象：
- 导航线程这边先调用 `OnNotify` 把事件记下日志、决定"要按住"，然后把这个通知**投递（PostMessage）**
  给主窗口的消息队列；
- 主窗口要等自己忙完手头的事、轮到处理这条消息时，才会真正执行那段"无条件显示菜单"的代码——这中间的
  延迟取决于主窗口当时在忙什么，是一个**不受我们控制、每次都不一样的随机延迟**，不是我们"按住"逻辑算出
  来的；
- 倩女幽魂1这次恰好等了约1秒（消息排了一会儿才被处理），但无论等多久，一旦这条消息被处理，菜单立刻无
  条件显示，和我们在 `OnNotify` 里设的"按住"标志完全没有关系——所以位置依旧不对（在片头，不是在真正的
  菜单画面上）。

**修复**：给 `CBDNavigator` 加一个只读查询 `IsMenuHoldPending()`（不加锁改任何状态，只是看一眼当前
`m_bShowGate` 是不是开着），在 MainFrm 那段"无条件显示"的代码前加一道判断：**只要还在按住阶段，这次
普通通知就跳过显示菜单这一步**（音轨同步、字幕同步、章节更新这些其它该做的事照常做，不受影响）——真正
放出来的时机，还是交给已有的 40 毫秒轮询 `PollShowGate()` 来决定，两条路径不再互相抢跑。

### 根因2：切换到新光盘时，"最近有没有用户操作"这个判断用的是上一张盘留下的脏数据
倩女幽魂2的日志显示"距上次输入 2468 毫秒"——但这张盘刚打开才一秒多，哪来的"2468毫秒前的输入"？查代码
发现：`Open()` 里把"上次用户动作"清零了，但管"上次任意输入（包括鼠标移动）"的另一个计时变量**没有跟着
清零**——倩女幽魂1那次测试结束、鼠标停留的最后位置和时间，被当成了"刚刚发生的输入"带进了倩女幽魂2这个
全新打开的会话里，让代码误以为"这是用户刚操作引起的菜单，不用按住"。
**修复**：`Open()` 里把这个计时变量也一起清零。倩女幽魂1和2本应该表现一致（都是全新打开、无任何输入），
这个漏洞是只有倩女幽魂2"恰好检测到"的偶然性。

### 根因3：判断"数据比画面超前多少才算异常"的阈值定得太敏感，连累了本来正常的场景
上一轮用 1.5 秒作为"超前阈值"，但实测数据显示：KARA 自动弹出菜单（我们自己触发的 `bd_menu_call`）、
巴黎探戈第三段片头——这些场景下读取本来就会正常超前播放大约 3.3~4.2 秒，这是读取限速阀（上限约2.5秒）
加一点缓冲余量后的**正常稳态**，不是问题。1.5秒的阈值把这些正常场景也错当成了"异常超前"去按住，这正是
KARA 这次反而多了1秒延迟、巴黎探戈反而更晚出现的原因——不是没有按住，是按住了本不该按住的场景。
真正的异常case（倩女幽魂刚打开那一刻）超前量是约 **27.8 秒**，和正常的 3~4 秒差了接近一个数量级。
**修复**：阈值从 1.5 秒改为 8 秒——清楚地留在"正常 4 秒多"和"异常 28 秒"中间，不会再错判正常场景。

### 编译结果
2026-12-04 20:25:12 开始的 main 编译于 20:26:37 成功（`build_ok`，约1分25秒，无编译问题）。

### 待复测
1. 倩女幽魂1/2：这次应该表现一致——菜单按钮都要等画面真正追上菜单画面才出现，不再是在片头画面上就能点，
   也不再有"倩女幽魂2完全不按住"的差异。
2. KARA：弹出菜单应该恢复到以前"不多等"的样子（因为它的超前量只有3.3秒，低于新阈值，不会被按住）。
3. 巴黎探戈：第三段片头的按钮出现时机应该回到这轮改动之前的样子（因为它的超前量约4.2秒，同样低于新阈值）
   ——这张盘本身"按钮提前出现"是已知的、暂不处理的架构性待办项，这次只是确认没有被这轮改动意外搞得更晚。

## 根因定位：菜单按钮提前出现（已修复）+ 画面冻结（已加关键诊断）（2026-12-04 20:0x 编译，待复测）

用户本轮用新诊断复测，带回两组关键数据，分别定位了上一轮留下的两个问题。

### 一、菜单按钮提前出现——根因是具体的代码逻辑依赖关系（已修复，不是靠猜）
读 `CBDNavigator::OnNotify` 原有的"要不要按住菜单不放"判断：
```
bHold = (p.argb_source && ... && m_bRealPaintSeen) || m_bRebuildPending
```
`p.argb_source` 只在 BD-J 光盘上为真（HDMV 从来是 false）——这条判断本身只保护 BD-J。但在这次"片头→菜单
不重建"改动之前，HDMV 盘遇到这个转场（无声片头→有声菜单）**必定**走 `m_bRebuildPending=true` 那条分支，
这行代码碰巧替 HDMV 兜了底，只是没人意识到。这次改成软切换后 `m_bRebuildPending` 不再变 true，HDMV 就
彻底失去了保护，按钮只要 IG 图层画出来就立刻显示——这正好解释了用户看到的三张盘表现不一致：
- **KARA 正常**：它的片头本身带音轨（`clip 00000: ... A: 1100=LPCM`），读取线程早早就有真实播放时钟可用，
  读取节流阀（2.5秒）从一开始就正常工作，读取进度一路贴着实际播放进度走，菜单事件触发时屏幕画面已经基本
  追上了，所以"立刻显示"看起来就是对的。
- **倩女幽魂一开始就出现**：片头完全无音轨，日志实锤 "stream time 0.000 s" 和真实播放时钟直到很久之后
  才开始走——这段时间里读取线程没有一个能用来判断"读超前了多少"的参照，第一次读就把 6-7MB（相当于十几秒
  画面）一口气读完、送下去，节流阀等到这一大口已经吞下去了才反应过来。菜单事件这时候一发生，就是在"数据
  早就准备好，画面还没播到"的情况下被立刻放出来。
- **巴黎探戈第三段才出现**：同一个"没有保护"的空白，只是这张盘前两段的读取节奏偶然没有像倩女幽魂这样
  猛冲，到第三段才积累出明显的超前量，视觉上就是"晚一点才暴露"。三张盘表现不同，不是三个不同的 bug，
  是同一处空白在不同的读取节奏下露出来的程度不同。

**修复**（`BDNavigator.cpp` `OnNotify`）：把"按住不放"的判断从只认 BD-J 的 `argb_source` 扩展成所有盘通用
的"数据比画面超前了多久"（`GetDeliveredVideoTime() - GetStreamTime()`，和读取节流阀用的是同一个量）：
超过 1.5 秒就按住，直到画面追上来或等满 4 秒上限才放出来（这个"追上/超时"的调度逻辑本来就是通用的，不用
改）。BD-J 这条分支完全没动，只是 HDMV 这条分支从"无条件立刻显示"换成了和 BD-J 同类型的"按超前量判断"。
日志行新增 `ahead %.3f s` 字段方便核对。

### 二、画面冻结——加了一个直接指向"卡在哪一步"的诊断（尚未改行为）
核对日志发现冻结期间的关键矛盾：`video delivered`（分离器已经把数据送出去的时间点）死死卡在 29.655s 不动，
而 `stream`（实际播放时钟）却在正常往前走（从 5.984s 一路走到 25.979s，这 20 秒里是真的在放，不是单纯的
误报）。翻排水管道代码（`BaseSplitterOutputPin::DeliverPacket`）发现一个关键的时间顺序问题：我们统计
"已送出时间"的那一行代码，**在真正把这个样本交给下游解码器之前就先更新了**，后面才去调用
`GetDeliveryBuffer()` 找一个空闲的样本缓冲区——如果下游（解码器/渲染器）缓冲区已经满了（还没来得及消化
之前这一大口数据），`GetDeliveryBuffer()`会卡住等。意味着"已送出时间"这个数字记的其实是"开始要送这个样本
的那一刻"，不是"真正被下游收下的那一刻"，而卡住的位置恰好会停在——最后一个成功开始送、但还没送完就被下游
缓冲区卡住的样本——这和日志里"卡死不动的 29.655s"完全吻合。

这个解释目前只是"读代码推出来的、和现有数字吻合的假说"，还没有直接证据。按项目一贯做法（没有证据不动
已经验证稳定的路径），本轮只加了一处纯日志诊断：在 `GetDeliveryBuffer()` 调用前后计时，只要卡住超过
150毫秒，就记一行"哪条轨道、卡了多少毫秒、这条轨道已经送到第几秒"（`BaseSplitterOutputPin.cpp`
`DeliverPacket()`）。下次冻结复现时，这几行日志能直接证实或推翻"卡在下游缓冲区已满"这个假说——如果日志
里确实冒出"视频轨卡了 20000 多毫秒"，说明假说成立，根因就落在"片头→菜单切换时读太快、一次性塞了太多数据
进管道"，下一步该往"限制这次切换读多少/送多少"这个方向修；如果没有这类日志，说明卡点在别的地方，需要
重新找。

### 编译结果
2026-12-04 19:58:49 开始的 main 编译于 20:00:09 成功（`build_ok`，约1分20秒，无编译问题）。

### 待复测
用户下次测试倩女幽魂/巴黎探戈/KARA：
1. 菜单按钮提前出现的问题是否消失（倩女幽魂、巴黎探戈的菜单按钮是否变成等画面追上来再出现，不再是一进
   菜单就能点）；KARA 是否仍然和以前一样正常（这次改动按设计不应该影响它，因为它本来就 ahead 很小）。
2. 冻结现象复现时，把新日志发回来看 "GetDeliveryBuffer() ... blocked for ... ms" 这几行是否出现、卡了
   多少毫秒、卡在哪条轨道。

## 倩女幽魂复测结果：核心目标达成，但暴露两个新表现——菜单按钮提前出现（架构性空白）+ 画面冻结（待诊断）（2026-12-04 00:4x~18:2x）

### 复测结果：PID冲突修复生效，核心目标达成
用户反馈"片头回来了"、"不重建比以前好，不会有明显的片头到菜单的转换"——确认`NO_AUDIO_PID`改成
`WORD_MAX - 1`解决了前几轮的根因问题，片头→菜单这一步真正走通了"软切换"（日志确认
`clip change applied in the running graph`，没有再触发`rebuilding the playback graph`）。

### 新表现1：菜单按钮从头开始一直出现——确认是架构性空白，和巴黎探戈同一个坑
日志显示`real paint seen 0`——"等真实画面先出现才显示菜单按钮"这层保护没有生效。查代码确认这层保护的
判断条件里有`p.argb_source &&`，只对BD-J光盘成立；倩女幽魂是纯HDMV光盘（titles=13 HDMV=13 BD-J=0），
和巴黎探戈（titles=2 HDMV=2 BD-J=0）情况完全一样，从一开始就没有这层保护覆盖。

**关键认识**：以前这个转场必定触发整图重建，重建本身耗时1-2秒，这个耗时意外充当了"保护伞"——用户感知
不到菜单按钮提前出现，因为画面本身都还没准备好。现在不重建了，这个天然掩护消失，这个本来就存在的架构
空白直接暴露出来。不是新引入的bug，是巴黎探戈那个待办项背后同一个问题，这次在倩女幽魂身上因为"不重建"
生效而被看见。按用户要求，和巴黎探戈一起归入待办（HDMV路径的"等真实画面"保护覆盖范围空白，需要补齐）。

### 新表现2：刚出菜单那一下画面冻住——"先出画面再卡"，和之前"切换时卡一下"的表现不同
日志里发现一处异常：`disc I/O: 24093 ms since the previous read`——这段等待期间，`video`（分离器已经
送出的数据时间戳）停在29.655~29.696s几乎不动，而`stream`（实际播放时钟）也停在5.969~6.1s附近几乎不动，
24秒的真实挂钟时间里几乎没有进展。这是真冻结，不是数据提前缓冲的误报——代码里`GetDeliveredVideo()`和
`GetStreamTimeNow()`的对比正是为区分这两种情况设计的。

**已确认的现有机制**：`BDNavReader.cpp`里有一个"最多只能超前播放进度2.5秒"的节流阀（`BDNAV_MAXAHEAD`），
专门防止"接受一分钟数据导致每次菜单操作延迟那么久"。超前超过2.5秒时，读取线程会暂停追加新数据，等
`GetStreamTimeNow()`追上来。推测：以前重建路径会在片段边界处把分离器读取循环直接截停，不会往前多跑；
现在不重建，读取循环在片头→菜单这个边界处一路跑过去，比以前多攒了20多秒的"超前"缓冲，之后被这道节流阀
截住，等画面真实播放进度追上来才能继续——这段等待就是用户看到的那次冻结。

**意外发现——现有代码里还有一个从未触发过的"播放失速自动纠正"机制**：`CBDNavStream::ThreadProc()`里有
一段诊断逻辑，专门检测"4秒窗口内实际播放进度小于70%的挂钟时间"，触发时记录`playback: only ... played`
日志；更严重时（<40%）还会自动调用`nav.RequestRebuild(...)`纠正。**全局搜索这个日志字符串在整个
bdnav.log历史里零命中**——这个机制从设计出来至今从未真正触发过一次，包括这次24秒冻结期间也没有触发。
原因尚未确认，可能是`IsRunningNow()`在冻结期间返回了非预期值，或者`GetStreamTimeNow()`的某个边界条件
导致检测窗口一直被重置，没有确切证据前不贸然改这段已有逻辑。

### 本次只做诊断，未改任何判断逻辑
在`BDNavReader.cpp`的读取节流等待循环里新增两处纯日志（不改变任何行为）：
1. 节流刚触发那一刻立即记录一行（之前只有等满6秒才记一次），内容包括：超前量、video时间、stream时间、
   `IsRunningNow()`状态、未读数据量。
2. 超过6秒后，每隔约1秒再记一行同样内容的"心跳"日志（上限40条，约40秒封顶，不会无限刷屏）。

这样下次复测时，能直接看到整个冻结过程中`stream`（实际播放时钟）是否真的完全不动，以及
`IsRunningNow()`在冻结期间是否出现过非Running的状态——不需要再靠理论推演，有了这些数据再决定具体修复
方式，不盲目改时序代码。

### 编译结果
2026-12-04 18:25:47 开始的 full 编译于 18:27:44 成功（`build_ok`，无编译问题）。

### 待办更新
- 菜单按钮提前出现（HDMV路径画面保护空白）：和巴黎探戈归为同一项待办，不在本轮处理。
- 画面冻结：已加诊断日志，等待用户下次复测后根据新日志确定具体修复方式（可能是调整
  `BDNAV_MAXAHEAD`节流阀和软切换路径的交互方式，也可能是现有失速自动纠正机制本身有缺陷未生效，
  需要实际日志数据决定）。
- 可怜的东西/夜班经理/巴黎探戈其余事项：维持此前待办状态，未变。


## 新盘结构分析 + 菜单进度条全局修复 + 老问题复盘（2026-12-05 18:2x~18:4x）

### 1. KARA 延迟问题：自"不重建"功能以来是否有过零延迟的版本？—— 没有，这是架构性权衡，不是退步
翻查本文件全部历史记录：KARA 自己弹出的内嵌菜单（纯 HDMV，无 BD-J）在"片头→菜单不重建"功能开发期间，
**从未真正做到过零延迟**。最好的一次实测结果是"22:43-22:44 那版"，约 1-2 秒延迟（当时被记录为"目前达到过
的最好状态"）；之后多轮尝试"读取光盘精确 pts 时间戳"均告失败（libbluray 库内部限制，详见本文件更早章节），
期间 KARA 延迟一度变差到约 2 秒。
真正"零延迟"只出现在**更早、这个功能刚起步时**的一个中间状态：当时为了专门修 KARA 延迟问题，直接把
"等真实画面先出现才显示菜单"这层保护**整体排除在 HDMV 路径之外**（判断条件写成只对 BD-J 生效，HDMV 永远
跳过等待）。那个状态下 KARA 确实没有延迟——但代价是这层保护对所有纯 HDMV 光盘（倩女幽魂、巴黎最后的探戈）
都完全失效，于是出现"菜单按钮提前出现"的问题。也就是说目前的矛盾本质是同一套机制的两面：
- 对 HDMV 完全不设等待 → KARA 零延迟，但倩女幽魂/巴黎探戈的菜单按钮提前出现；
- 对 HDMV 设等待（无论是哪种判断方式）→ 倩女幽魂/巴黎探戈变好，但 KARA 必然出现等待（1-2秒起）。
这不是哪一轮改动引入的回归，是当前"用等待时间猜画面是否追上"这个方案本身的天花板。真正的解法需要一个
**不依赖等待、能精确知道画面何时追上**的机制（例如本文件记录的"读光盘 pts"方向），但那条路已经被证明在
这几张测试盘的普通菜单上不可行（库内部限制）。短期内只能在"KARA 延迟"和"倩女幽魂/巴黎探戈提前出现"之间
二选一或折中，没有能同时满足两者的免费方案。

### 2. 巴黎最后的探戈：确认从未修好过，和这次改动无关
核对历史记录：巴黎探戈的"提前出现"问题从第 1 次发现到现在的每一轮尝试均未解决，根因一直是"HDMV 路径完全
没有等待机制"（不是判断条件失效，是压根没有这条判断）。本轮没有新增任何改动尝试去修它——见上条，在修复
倩女幽魂同类问题和不伤 KARA 之间还没找到两全方案，巴黎探戈的提前量"变化"只是上述权衡的副作用，不代表
朝着"修好"或"变坏"的方向发展，本质是同一个未解决的架构空白。

### 3. 倩女幽魂"进菜单直接卡"：SSD 复测结果推翻了"机械盘/存储位置偶发慢读"的猜测
用户反馈：把测试文件换到固态硬盘后，仍在同一位置卡住。这排除了上一轮会话结尾"怀疑是 ISO 文件在某个字节
位置的机械盘/文件系统缓存边界读取较慢"的猜测——同一逻辑位置在完全不同的存储介质上依然必现，说明卡点
是**代码/数据结构层面**的，和存储介质无关。这意味着上一轮"没有新的代码侧修法方向，建议只做存储验证"的
结论被推翻，需要重新从代码层面排查（候选方向：节流阀 `BDNAV_MAXAHEAD` 与软切换路径的交互、`splitter`
在片头→菜单边界处的读取行为）。本轮因时间和优先级原因，集中处理了下面的新盘问题，这一项的代码排查
留作下一轮的首要待办，上一轮加的诊断日志（`disc I/O` 卡顿时长、`stream`/`video` 对比）仍然有效，下次
复现时直接看那几行即可定位，不需要再加新日志。

### 4. 新测试盘结构分析（用户新增于 `D:\TestVid` 和 `E:\AI\MPC-BE-BDMenu`）
用离线 UDF/BDMV 解析脚本直接读取了可及的三张新盘的目录结构（`洛丽塔`、`十二怒汉` 在 `D:\TestVid`，当前
会话环境暂不可达，只能通过 `bdnav.log` 里已有的实测记录分析；`英雄本色`、`龙虎风云`、`纵横四海` 在
`E:\AI\MPC-BE-BDMenu` 可直接解析 ISO）：

| 光盘 | titles | HDMV/BD-J | 主标题时长 | 视频流 | 关键结构 |
|---|---|---|---|---|---|
| 洛丽塔 Lolita | 2 | HDMV=1 BD-J=1 | 主放映 00002.mpls，**菜单背景播放列表 3480.5s（58分钟）** | - | BD-J 菜单，背景是一个很长的循环视频 |
| 十二怒汉 12 Angry Men | 2 | HDMV=1 BD-J=1 | （同为 BD-J 菜单结构） | - | 同上结构（bdnav.log 实测确认） |
| 英雄本色 A Better Tomorrow | 2 | HDMV=1 BD-J=1 | 主放映 00005 clip，5726.8s（95分钟） | 0x1011+0x1015 双层 HEVC(DV)，3音轨，7字幕 | BD-J 菜单 |
| 龙虎风云 City on Fire | 14 | HDMV=14 BD-J=0 | 主放映 00000 clip，6311.9s（105分钟） | 0x1011+0x1015 双层 HEVC(DV)，4音轨，5字幕 | 纯 HDMV，菜单背景 00012 clip 循环 100 次（playlist 00011） |
| 纵横四海 Once a Thief | 6 | HDMV=6 BD-J=0 | 主放映 00003 clip，6511.3s（108分钟） | 0x1011+0x1015 双层 HEVC(DV)，4音轨，7字幕 | 纯 HDMV，有"特别收录"二级菜单 |

#### 4a. 洛丽塔/十二怒汉/英雄本色"菜单显示超长进度条"——根因找到并修复（全局性，已编译部署）
三张盘的共同特征：BD-J 菜单的背景不是静态图片，而是一个**几十分钟量级的循环播放视频**（洛丽塔确认
3480.5秒=58分钟）。`CBDNavigator::GetTitlePos()` 里判断"是否该隐藏进度条、当作菜单而非正片"的逻辑原本
分两段："BD-J 且片段时长 < 10 分钟"（给语言选择等短菜单用）和"BD-J 且片段时长 > 4 小时"（专门给《可怜的
东西》这种 5 小时背景循环的菜单用），**中间 10 分钟~4 小时这一段完全没有覆盖**——这三张新盘的菜单背景
刚好全部落在这个空档里，于是被当成了一部真正的 95~108 分钟正片，显示出一条实际是在倒计时整部背景循环的
超长进度条。
这个判断本来就不需要按时长分两段：只要同时满足"这是 BD-J 标题"和"我们自己的菜单覆盖层当前确实可见"，
就足以说明这是一个菜单画面，不需要再去猜背景片段具体有多长。已将两段判断合并为一条通用规则（不再区分
时长），改动在 `BDNavigator.cpp::GetTitlePos()`，已编译、已部署到 `builds\local`（未推送）。这个修复是
纯粹的"该不该显示进度条"逻辑，不涉及画面保护/等待机制，和前面几条 KARA/巴黎探戈的权衡无关，不会有副作用，
请复测确认洛丽塔/十二怒汉/英雄本色三张盘的进度条都已消失。

#### 4b. 龙虎风云"直接闪退无法播放"——已排除导航层，缩小到播放器完整管线层
结构分析没发现这张盘有任何异常（14个标题全HDMV，主标题结构和纵横四海几乎一样，双层HEVC+DV在三张新盘里
都有，不是这张盘独有）。用项目自带的纯 libbluray 探测工具（`bdnavtest.exe`，不经过 MPC-BE 的分离器/渲染
管线，只测光盘导航库本身）完整跑了这张盘 120 秒，**结果 `RESULT: OK`，全程无崩溃**，还成功识别到了菜单
的 3 个按钮（PLAY / SCENES / SET UP 一类）。这说明光盘本身的目录结构和 libbluray 库的解析/导航是正常的，
"闪退"必然发生在更上层——MPC-BE 自己的分离器/解码器/渲染图构建这一段，而不是光盘导航那一段。
由于这一步需要实际启动完整播放器 GUI 才能复现并抓到崩溃信息（Windows 崩溃对话框/事件日志），本次环境里
我拿不到 GUI 操作和系统事件日志，没法继续往下定位。下次用户测试这张盘时，麻烦确认几点，能大幅缩小范围：
1. 是双击打开瞬间就闪退（看不到任何画面/窗口），还是先看到了播放器窗口甚至片头画面才崩溃？
2. 有没有弹出 Windows 的"xxx 已停止工作"对话框？如果有，点"查看详细信息"里一般会有崩溃模块名（比如
   是 `mpc-be64.exe` 本身、还是某个解码器 `.dll`），把那个模块名发给我就能直接定位。

#### 4c. 纵横四海"进二级菜单后一级选项仍高亮但点不动"——结构上和夜班经理同一类问题，非我们代码的锅
用今晚的实测日志复核：用户点击"特别收录"进入二级菜单那一刻，菜单覆盖层的有效区域从一个小方框扩大到了
覆盖左右两栏的大方框（左栏二级条目 + 右栏一级选项"播放/字幕"等）；之后的鼠标悬停测试显示，右栏一级选项
悬停仍然返回"命中"（高亮生效），但当晚的操作全部发生在左栏（二级条目），没有实际点击右栏按钮的记录，所以
日志本身还不能 100% 实锤"点右栏没反应"，但从代码角度可以确认一点：我们的鼠标悬停/点击代码**每次都是
实时向 libbluray 库发起新的查询**（没有在我们自己这边缓存按钮位置或命中结果），所以如果右栏按钮确实
"悬停高亮但点击无效"，这个状态是光盘库自己当前内部记录的"按钮页面"状态决定的，不是我们这边缓存了旧数据
导致的。这和之前"夜班经理 EPISODES 子菜单"诊断出的情况是同一类——光盘用 HDMV 的"按钮页面/按钮组"机制
把二级菜单做成了单独一页，部分播放器/机器在这种"旧按钮还画在屏幕上，但已经不属于当前有效页面"的作者编码
方式上都有类似表现，根因在光盘制作（BOG/按钮页面定义），不是我们 bdnav 封装层的问题。如果用户想继续深挖
确认，下次复测时麻烦专门点一下一级选项区域（不只是悬停），把那次点击日志单独发一下，可以验证得更确切，
但目前证据指向的方向和夜班经理一致，不建议再投入大量精力在这个方向上。

### 本轮编译结果
2026-12-05 18:40:43 开始的 main 编译于 18:42:33 成功（`build_ok`，已部署 `builds\local`，未推送）。
只改了 `BDNavigator.cpp::GetTitlePos()` 一处（进度条判断合并），dll 未改、API 版本未变，不需要重编 dll。

### 待办更新
- 倩女幽魂冻结：SSD 测试推翻"存储介质慢读"猜测，改回代码层面排查，列为下一轮首要待办（诊断日志已就位，
  不需要再加新日志，直接看现有 `disc I/O`/`stream`/`video` 对比行）。
- KARA 延迟 / 巴黎探戈提前出现：确认是同一机制的两面权衡，没有免费修法，需要用户决定方向（接受当前折中，
  还是投入设计一套新的"精确知道画面进度"机制，或者先手动切换使用一版"HDMV 完全不等待"的旧逻辑应对 KARA
  场景、牺牲倩女幽魂/巴黎探戈）。
- 龙虎风云闪退：已排除导航层，需要用户下次测试时提供"崩溃时机"和"崩溃对话框模块名"两条信息才能继续定位。
- 纵横四海二级菜单：结构性诊断指向光盘制作限制（同夜班经理），非紧急，如需验证需要一次专门点击一级选项
  的复测日志。
- 洛丽塔/十二怒汉/英雄本色进度条：已修复待复测确认。


## 用户追问三点：精确机制含义 / 龙虎风云闪退复盘 / 龙虎风云冻结新证据（2026-12-05 19:0x）

### 1. "设计一套不靠猜的精确机制"具体指什么
目前所有已验证过的方案本质都是"猜"：猜一个超前秒数门槛（1.5s→8s→动态）、猜"是否同一播放列表段"、猜光盘会
给出 BD_OVERLAY.pts（结果证明普通菜单压根不提供这个字段，这条路已证明走不通）。这些方法共同的问题是：
它们都是从"已经送进管道多少数据"这个间接信号去反推"画面现在显示到哪了"，而不是直接问"画面现在显示的是
什么"。
真正不靠猜的信号应该是：**视频渲染器当前这一帧实际呈现的时间戳，是否已经达到了新片段（菜单）的起始时间**。
这和现有诊断用的"已画帧数"（`IQualProp::get_FramesDrawn()`，只是个计数器）不同——需要再往下挖一层，拿到
渲染器"最后呈现帧的媒体时间戳"本身（目前的 Enhanced Video Renderer 自定义 presenter 内部必然已经算出了
这个值，用来驱动画面同步，只是现在没有对外暴露）。
如果加上这一层，判断逻辑就能变成："菜单覆盖层已经画好 + 渲染器呈现的最新一帧时间戳 ≥ 菜单片段起始时间"
→ 立即放行，不等、不猜。这样无论光盘是不是 BD-J、是否提供 overlay pts、超前多少秒，都用同一套逻辑覆盖，
理论上能同时解决 KARA 零延迟和倩女幽魂/巴黎探戈时机正确这两个目标，不用再二选一。
代价：需要给 EVR 自定义 presenter 新增一个对外接口（暴露"最近一次呈现帧的媒体时间戳"），工作量比之前任何
一次"改判断条件/改阈值"都大，属于新设计而不是调参，而且要重新验证不会引入新的渲染层竞态问题。这是目前
唯一还没试过、原理上站得住脚（不依赖光盘愿不愿意给数据、不依赖猜测阈值）的方向，但需要你决定是否现在投入
做这个，还是维持当前的权衡现状。

### 2. 龙虎风云现在能正常进菜单——我改了什么？
**没有改任何和这张盘直接相关的东西**。本轮唯一的代码改动（`GetTitlePos()` 进度条判断合并）只对
`cur->flags & kMarkBDJ` 为真的标题生效，龙虎风云是纯 HDMV（BD-J=0），这次改动完全没碰到它的判断路径。
之前那次闪退是用户自己发现的真实原因——**在已经播放其他光盘时把龙虎风云拖入**触发的，不是常规的"双击打开"
路径，属于一个未覆盖的边界场景（切换光盘时的资源释放/重新初始化顺序），不是本轮或之前哪次代码改动引入或
修复的。按正常方式（先退出当前播放再打开，或者直接双击打开）这张盘本身没有问题，这点在之前的
`bdnavtest.exe` 纯导航层探测（`RESULT: OK`）里也已经间接证实过——光盘结构本身一直是好的。
如果你们后续还会用"播放中途拖入新盘"这种方式切换，这个崩溃场景仍然存在、没有被这轮改动修复，值得单独
列一条待办，需要的话我可以专门去查这条路径。

### 3. 龙虎风云"进菜单立马卡一下"——新证据：和倩女幽魂冻结是同一个机制，且首次定位到真实触发条件
今晚的复测日志里两张盘（龙虎风云本轮 + 倩女幽魂上轮）的"卡一下"诊断（`stall check ... NOT ADVANCING`）
都精确命中同一个触发条件：
- 卡住那一刻，`unread`（分离器自己缓冲区里还没被读取的数据量）都在 20~120 KB，是正常播放时几百KB~1MB
  缓冲垫的零头；
- 卡住紧邻的前一次磁盘读取耗时都明显变长（龙虎风云本轮 954ms，倩女幽魂上轮 1187ms，平时稳定在
  150~300ms）；
- 两次都发生在"超前量"（`ahead`）从片头→菜单切换瞬间的 27~29 秒，被节流阀持续按住 24~30 秒、缓慢降到
  3.0~3.5 秒门槛附近的那一刻——也就是节流阀刚结束长时间"按住不读"、读取线程刚恢复主动读盘的瞬间；
- 两次卡住都只持续一次检测周期（约0.3~1秒），下一次检测就恢复正常推进（帧数直接跳涨12~15帧追回来），
  和用户描述的"卡一下"（短促、不是长时间冻结）完全吻合，这也解释了为什么是"卡一下"而不是真正的长时间
  冻结——长达24~30秒的那段完全无感，因为那段时间画面在正常播放已缓冲好的内容，用户感知到的只是读取线程
  "醒来"那一瞬间的短暂失速。

**新认识（推翻了上一轮"可能是磁盘/文件系统边界慢读"的猜测，也不需要"固定字节位置"这个解释）**：之前记录里
"两次都卡在完全相同的帧数709"这个现象，不是因为某个特定的磁盘字节位置或者软件里的固定常数，而是因为
两张盘在片头→菜单切换瞬间积累的"超前量"数值相近（都在27~29秒附近），在相同的节流逻辑和相近的帧率
（~24fps）下，自然会在差不多相同的时长、相近的帧数附近把超前量耗尽——这是巧合但可以解释的巧合，不是
需要靠换硬盘验证的存储层面问题（换SSD后依然卡在同一位置，也完全符合这个新解释：和硬盘无关，是节流阀
"长时间按住不读之后、第一次恢复读盘"这个动作本身造成的）。

**候选修复方向（本轮未改代码，待你决定是否尝试）**：现有代码里实际留了一个被撤回的设计思路的痕迹——
`BDNAV_LOWBUFFER`（512KB）这个宏还定义在 `BDNavReader.cpp` 里，但撤回时只删掉了用到它的判断逻辑，宏本身
和注释留了下来（注释原文准确描述了今晚这次复现的机制：缓冲区在切换后变薄、节流阀刚好在这段把读取线程
按住、一次稍慢的磁盘读就能把本就薄的缓冲区读空，造成真实可见的卡顿）。上次撤回的原因是"缓冲区在正常播放
时本身就经常在0~0.5MB之间摆动，512KB这个门槛太粗，会频繁触发、几乎废掉节流阀本身"（KARA延迟变差疑似
部分由此而来）。今晚的新数据显示：真正卡住的那一刻缓冲区在 20~120KB，比 512KB 门槛低得多，说明问题不是
"门槛选错了方向"，而是"门槛定得太高、太容易被正常波动触发"——换成一个更贴近真实见底风险的更小门槛
（比如 64~128KB），理论上能只在真正快要读空时才介入，不会像上次那样几乎一直触发。这个方向目前只是基于
今晚新证据的推论，还没有写代码验证，如果你想尝试，下一轮可以先按这个更小的门槛重新实现并测试，重点看是
否能消除这个"卡一下"而不引入 KARA 那样的副作用。


## 回答工作量问题 + 低缓冲区门槛重试方案落地（2026-12-05 19:1x，main 已编译部署）

### 1. "精确渲染器时间戳机制"工作量与风险评估
**工作量估计：乐观 2 天，保守 4 天**（按本项目目前"改一处、编译部署、等复测反馈"的节奏，不是连续专注开发
的工时）。拆解：
- 找到并修改自定义 EVR presenter，让它对外暴露"最近一次实际呈现帧的媒体时间戳"——这一步工作量取决于
  presenter 内部现有代码的组织方式，乐观情况下只是加一个线程安全的成员变量+getter；如果呈现逻辑分散在
  多处（双缓冲/多帧预取等），可能要多花时间才能确认"该读哪一个值才是真的当前画面"。
  这一步风险最高，没实际看代码之前无法给更准的估计。
- 把这个新信号接到 BDNavigator 的放行判断（取代现有的"猜测超前秒数"逻辑）——这部分改动量不大，类似这次
  改进度条判断的规模。
- 全部测试盘复测确认无回归——这是最花时间的部分，因为这个判断是所有光盘共用的核心放行逻辑，不是只给
  问题盘加的特判，必须完整过一遍倩女幽魂/巴黎探戈/KARA/龙虎风云/纵横四海/英雄本色/洛丽塔/十二怒汉/
  可怜的东西/夜班经理/奥德赛，确认谁都没有变差。

**主要风险**：
1. **切换瞬间恰好是这个新信号最不可靠的时候**——旧帧刚消失、新帧还没真正呈现，渲染器此刻汇报的"最近
   呈现时间戳"本身可能短暂处于一个模糊状态（到底是旧片段最后一帧还是新片段第一帧，取决于呈现管线内部
   时序）。这正是现在出问题的同一个时间窗口，不能保证新机制在这个窗口里天然精确，需要专门设计并验证。
2. **线程安全/性能**：presenter 跑在渲染线程，判断逻辑跑在读取/主线程，新增跨线程读取必须加锁或用原子
   操作，分寸不对可能引入新的轻微卡顿（和这次"读取节流"问题类似的新坑，只是换了个位置）。
3. **现有特判可能要重新梳理**：《可怜的东西》5小时背景循环、这次刚修的"BD-J菜单背景几十分钟量级"等特判
   逻辑都是基于现有机制设计的，换成新信号后要确认这些特判是否还需要、要不要跟着改。
4. **回归面广**：这个判断是所有光盘共用的，改不好有可能让现在已经正常的盘（倩女幽魂、奥德赛、可怜的
   东西等）出新问题，不像给单张问题盘加特判那样风险可控。

综合看，这是目前唯一有希望同时解决 KARA 延迟和倩女幽魂/巴黎探戈时机问题的方向，但属于"新设计"而不是
"调参"，工作量和风险都明显高于以往任何一次改动，需要你权衡是否现在投入，还是先维持当前折中状态。

### 2. 低缓冲区门槛重试方案——已实现并编译部署（main，dll/API未变）
按上一条新证据（真实卡住时 unread 仅 20~120KB，远低于之前撤回的 512KB 门槛），在 `BDNavReader.cpp` 里
重新加回"缓冲区过薄时无视超前量继续读"的旁路逻辑，但把门槛从 512KB 降到 **96KB**（刚好卡在实测卡顿区间
的上沿），并加了一条限流诊断日志（`stream: low-buffer bypass ...`，预算200条），专门记录这条旁路实际
触发的频率——这样下次复测能直接确认它是不是像上次512KB那样几乎一直触发（如果触发，日志会刷很多行；
如果只在真正薄的时候才触发，应该偶尔出现几行），不需要靠猜。
改动范围很小，只加了一个旁路分支和一行日志，没有改动现有节流逻辑的其余部分，和 KARA/巴黎探戈那组权衡
完全独立，不涉及"等待菜单覆盖层/画面"这层逻辑，理论上不会影响按钮出现时机，只影响"卡一下"这个现象。
main 编译部署成功（19:13:48-19:15:05），dll 未改、API 版本未变，不需要重编 dll。

### 待复测
用户下次测试倩女幽魂/龙虎风云（两张已确认必现卡顿的盘）：
1. 进菜单后那次短促的"卡一下"是否消失或明显减轻。
2. 把 `stream: low-buffer bypass` 这行日志的出现次数发回来看看——理想情况应该是只出现个位数到十几次
   （只在真正薄的时候触发），如果出现几十次以上说明96KB门槛可能还是偏高，需要进一步调小。
3. 确认 KARA 延迟没有因为这个改动变得更差（理论上不应该，这条旁路只在缓冲区薄时生效，和 KARA 原本就
   "超前量很小、从不触发节流"的场景不冲突，但仍建议实际测一下排除意外）。


## 回答三个问题：龙虎风云日志复核（96KB方案未修好，找到真正瓶颈）/ stage_portable确认 / KARA窗口不自适应（2026-12-05 19:2x，未改代码，待用户决定下一步）

### 1. 龙虎风云还在卡——复核新日志，96KB方案没有修好，但带出了关键新证据
新日志显示：这次卡住（frames drawn 仍停在709不动）的瞬间，`video`（已送达数据的时间戳）一直在正常往前走
（32.741→32.908→32.824→32.866→33.033秒），读取线程也在正常工作（低缓冲旁路确实在频繁触发，`unread`
缓冲区在16~96KB间正常波动，没有耗尽），但`stream`（真实播放时钟）却整整卡在29.502秒不动了约1秒钟
（横跨至少15条连续日志行）。
**这证明读取/缓冲层本身完全没有问题——数据一直在正常送达，瓶颈根本不在这一层**，之前"缓冲区变薄导致
读不过来"的假设被这份更细的证据推翻了。无论用512KB还是96KB门槛都不可能修好这个问题，因为门槛改的是
"要不要多读"，而真正卡住的是下游的播放时钟/渲染器本身没有推进，和读了多少数据无关。这和你之前提到的
"精确渲染器时间戳机制"构想（问题2）指向的是同一层——播放时钟/渲染器这一层目前完全是黑箱，只能等它自己
恢复，这次的证据进一步坐实了那个方向判断是对的。
**本轮未回退96KB改动**（它本身无害，旁路触发不会导致任何副作用，只是没有解决这次的卡顿，附带确认了
KARA 没有因此变差），但也不再是优先修复方向——下一步如果要修这个"卡一下"，需要往渲染器/播放时钟层面
排查，不是读取节流层面。

### 2. `builds\stage_portable\MPC-BE.1.9.3-BDMenu-P4.x64` ——确认就是 P4
文件夹名、内部 `mpc-be64.ini`、`bdnav.log`、`BDMenu-README.txt` 等都是打包 P4 发布版 zip 用的暂存目录，
内容和已发布的 P4 一致，不含今晚任何改动（今晚的改动都在 `builds\local`）。这是打包流程的中间产物，
不是当前最新状态，放心确认。

### 3. KARA 播放时窗口不自动放大到对应分辨率——查到代码层面原因，和 BD 菜单功能无关
查了窗口自适应的全部代码路径（`EC_VIDEO_SIZE_CHANGED` 事件处理、`ZoomVideoWindow()`），确认这个行为由
播放器设置项 `nPlaybackWindowMode` 控制，**默认值是 `PLAYBACKWND_NONE`（0，"不自动调整窗口大小"）**——
这是原版 MPC-BE 的默认设置，项目里"BDMenuDefaults"那次迁移只改了信息栏和章节标记两项，完全没有碰过这个
设置项，BD 导航相关代码也没有对这条路径加过任何特判。换句话说，**这不是 BD 菜单功能引入的新行为，是原版
播放器一直以来的默认行为**：窗口大小默认跟着你上次关闭时的大小走，不会根据视频原始分辨率自动放大/缩小，
除非你在 选项→播放器→输出 里手动开启"适应屏幕"一类的窗口模式。
但我没法在这个环境里实际启动播放器 GUI 去验证"是不是所有视频文件都这样、只有KARA特殊"，所以不能
100%排除是别的因素。麻烦确认一下：播放普通视频文件（不是蓝光光盘）时，窗口是否会自动放大到匹配分辨率？
如果普通文件也不会自动放大，那就是这个设置项本身没开，和 KARA/BD 完全无关，去 选项→播放器→输出 把
"窗口大小"模式改成"适应屏幕"即可；如果普通文件会但 KARA 不会，那说明还有别的东西我没查到，需要再深挖。

### 用户提议的 mpv 对比测试
用户计划把 mpv v0.42.0 改造成"默认直接进菜单"（而不是像 mpv 现在那样需要手动调用）用于对比测试倩女幽魂
是否也卡、巴黎探戈是否也有延迟——这是一个很好的独立验证思路（用另一套基于同一 libbluray 的播放器核对，
如果 mpv 改造后在同样的盘上也出现相同的卡顿/延迟现象，能直接证明问题出在 libbluray 库本身或者两边共有的
某种播放时钟同步机制，而不是本项目这边的分离器/渲染代码；如果 mpv 不卡，则能进一步排除"libbluray 库内部
限制"这个可能，把范围彻底收窄到 MPC-BE 这边的代码）。这部分改造和测试在用户自己的环境里进行，本项目这边
暂无需要配合的改动，等用户测试结果出来后看怎么解读。


## KARA 窗口不自动放大——真正根因找到并修复（打包设置会被改的问题）（2026-12-05 20:1x，main 已编译部署）

### 根因：builds\local 没有自己的 ini，一直在借用开发机已有的注册表设置，不是 BDMenuDefaults 迁移改的
用户指出关键事实：测试用的 builds\local 版本这个选项一直是开着的，现在的版本也是开着的，但发布包
（release 目录下打出来的 portable zip / 安装版）里这个选项却是关的——查到真正原因：
`builds\local\mpc-be64.ini` **这个文件从一开始就不存在**（本机编译部署流程只会更新 exe/dll，不会生成
ini），而 MPC-BE 在没有 ini 文件时会退回到读写 Windows 注册表 `HKCU\Software\MPC-BE`。这个注册表项是
开发机上**原装 MPC-BE 装过的时候就留下的**（或者是某次手动在设置里勾选过），"BDMenuDefaults"那次设置
迁移代码只在全新/首次见到的设置存储上生效一次，由于这台机器的注册表存储**从来不是全新的**，这个窗口自动
缩放选项从未被这次迁移的代码碰过、也从未被打开过——开发机上一直是"开"的状态，完全是历史遗留，和这次的任何
迁移代码都没有关系。
而真正打出来的发布包（无论是绿色版 zip 还是安装版）用的都是**全新写入的最小 ini**（`make_release.cmd`
里 `robocopy ... /XF ... mpc-be64.ini` 排除旧文件 + 新建一个只有 `[Settings]` 一行的空 ini），这个全新
存储第一次启动时走的是 MPC-BE 引擎本身的出厂默认值——**`PLAYBACKWND_NONE`（不自动缩放窗口）**——和开发机
注册表毫无关系，所以每次打包出来的发布版这个选项"看起来被改了"，其实是因为它**从来没被真正设置过**，
一直停留在引擎原始默认值上，开发机上测试时看到的"开着"只是一个和发布流程完全脱节的假象。

### 修复：把这条也纳入 BDMenuDefaults 迁移（升级到 v2），确保以后每次发版都默认打开
把迁移机制从"只做一次"改成"按版本号补做"：原来的 v1（信息栏关、章节标记开）保持不变，新增 v2，专门把
窗口自动缩放设为"按视频原始分辨率缩放（100%）"。这样以后不管是全新的发布包存储，还是任何已经迁移过 v1
的旧设置存储（包括这台开发机当前的注册表，虽然它碰巧已经是"开"的状态，这次迁移也会显式把它写成这个值，
不再依赖"碰巧留下的历史状态"），都会在下一次启动时自动补上这一条，不需要用户手动去设置里勾选，以后每次
发版都会是这个状态，不会再出现"测试时是开的、打包后变关"的不一致。
已在 `AppSettings.cpp` 里实现并验证（main 编译部署成功，20:11:28-20:13:05）。dll 未改，不需要重编。

### 待复测
用户下次测试 KARA（或任意蓝光光盘）：确认播放窗口现在会自动按视频原始分辨率缩放。如果用的是已经跑过旧版本
的 builds\local（已经迁移过 v1），这次升级到 v2 的迁移逻辑会在下次启动时自动补上，不需要手动删注册表/ini。

### 关于"以前默认关闭的进度条片段锚点，某轮要求改成默认打开"——确认该设置一直在 v1 里，没有被这次改动动过
复查代码确认：章节标记（`fChapterMarker = true`）从项目一开始加入 BDMenuDefaults 迁移起就在 v1 分支里，
这次新增的 v2 分支完全独立、不涉及它，所以这条设置的"以后发版都默认打开"的要求继续有效，不受本次改动影响。

### mpv 对比测试环境搭建——这次卡在文件传输环节，暂停处理
按用户要求把 mpv v0.42.0 改造成"默认直接进光盘菜单"用于对比测试的准备工作中，往开发机传输 mpv 官方发布包
这一步反复出现网络/传输超时失败（尝试了完整版 full zip 和较小的 msvc 版 zip，也尝试了在开发机本地直接从
GitHub 下载，均未成功），这是本次环境到这台设备之间的文件传输通道的问题，和 mpv 本身或者这个项目的代码
都无关。按用户要求，这部分本轮先搁置，不继续重试传输，等后续环境恢复正常或用户手动下载后再继续这项改造。


## 对比分析：用户提供的 mpv v0.42.0 改造版（E:\AI\2026-12-05-20-08-07）读盘架构 vs 本项目——卡顿根因的新交叉证据（2026-12-05 21:3x，仅代码分析，未改本项目代码）

### 背景
用户用另一个 agent 把 mpv v0.42.0 改造成"默认直接进光盘导航"（patch 文件
`0001-bluray-default-disc-navigation.patch`，把 `--disc-menu` 从 bool 改成 `auto/yes/no` 三态、
默认 `auto`——Blu-ray 走 First Play→disc 自身菜单，和硬件播放器一致），用来做对比测试。用户实测反馈：
**龙虎风云、倩女幽魂在"第三段片头"（也就是本项目版本里文字被拉长的那个位置）会卡一下，但进入菜单之后不再
卡顿**。这正是本项目这两张盘复测时"进菜单那一下卡顿"的同一个光盘结构位置（HDMV多段片头→主菜单循环片段
的切换点），只是两边的感知描述方式不同（本项目这边是"菜单一出现就卡"，mpv那边是"片头最后一段卡，进菜单
后不卡"——本质是同一个剪辑边界，mpv的菜单覆盖层出现时机和本项目不同，导致感知上"卡"和"进菜单"谁先谁后
顺序不同，但都是同一次光盘段切换触发的）。

### 本项目没有运行 mpv 做实测——这是纯代码阅读对比，不是复现实验
本轮没有实际启动这个 mpv 改造版做复测（环境里的代码执行工具不能启动外部进程/GUI程序），全部结论来自读
mpv 源码（`stream/stream_bluray.c`、`demux/demux_disc.c`、`demux/demux.c`）并对照本项目
`BDNavReader.cpp` 的实现，加上用户自己做的实测观察。这不是独立实验验证，是源码架构层面的交叉比对。

### 关键发现：mpv 完全没有任何"超前播放时钟就暂停读盘"的专门节流机制
查了 mpv 读蓝光的完整路径：
- `stream_bluray.c::bluray_stream_fill_buffer()`——这是 mpv 读盘的最底层函数，逐字节调用
  `bd_read_ext()`，**没有任何比较"已读多少"和"播放到哪"的逻辑**，纯粹是能读就读、读不到就按事件类型
  短暂 `mp_cancel_wait(10ms)` 等一下再读，和"播放时钟超前多少秒"完全无关。
- `demux_disc.c::d_read_packet()`——disc 的通用解复用封装层，只处理段切换（discontinuity/EOF/jump
  resync）、BD-J idle 等事件，**同样没有任何"超前量"判断**。
- `demux.c`（mpv 所有格式共用的通用缓存层）——限流方式是**连续的字节数+时长双重上限**
  （`demuxer-max-bytes` 默认 **150MB**，`demuxer-readahead-secs` 默认 **1.0秒**），不是针对光盘单独
  设计的"离散开关式"节流，而是任何文件格式都一样的通用缓存背压，且目标读取量常年维持在约1秒这个很浅
  的水位，从不会像本项目这样攒到20~30秒再去硬刹车。
相比之下，本项目 `BDNavReader.cpp` 里的 `BDNAV_MAXAHEAD`（2.5秒阈值，超过就整体暂停读取线程）是专门
为蓝光菜单场景手写的、**离散开关式**的节流器——这是本项目和 mpv 在读盘策略上的根本性架构差异。

### 这个差异对卡顿根因判断的意义：进一步排除"是我们节流阀的问题"
mpv 完全没有任何类似 `BDNAV_MAXAHEAD`/这次试的 `BDNAV_LOWBUFFER` 的机制，是纯粹"能读就读、读多少归
通用缓存背压管"的架构，**但用户实测它在同一个光盘结构位置依然会卡一下**。这是本轮调查里第一次获得的
**独立于本项目代码的交叉证据**：两套完全不同的读盘/缓冲架构，在同一张盘的同一个结构性切换点，都出现了
短暂卡顿。这件事本身就是很强的信号——
- 进一步坐实了 2026-12-05 19:2x 那次日志分析的结论（播放时钟/渲染器层面才是真正瓶颈，不是读取节流层）：
  如果卡顿的真正原因是本项目 `BDNAV_MAXAHEAD` 节流阀的某种设计缺陷，一个完全没有这种节流阀的播放器
  不应该在同一个位置也卡——但它确实卡了，说明这次的卡顿更可能来自**光盘本身在这个切换点的实际读取/
  解码成本**（比如这个字节位置的真实读取延迟、或者 libbluray 在这类段切换时某种双方都要走的内部开销、
  或者切换点本身的编码格式变化带来的解码器/渲染器重新初始化成本），而不是哪一边播放器自己的缓冲策略
  设计问题。
- 换句话说：这次卡顿很可能是"光盘结构+libbluray共同行为"层面的事，不是"本项目代码缺陷"，继续在
  `BDNAV_LOWBUFFER` 门槛数值上调整（无论是512KB还是96KB）都不太可能根除它——这和19:2x那次日志证据
  的结论一致、现在多了一个独立来源的印证。

### mpv 的"从不攒超前量"策略本身是否值得借鉴——一个新的、更小的候选方向（尚未实现，仅记录思路）
除了上面的根因排除，mpv 的架构还带出一个新的思路：它的做法是**从一开始就不让缓冲区有机会攒出大的
"超前量"**（readahead 目标常年维持在约1秒），所以它不需要本项目这种"攒到20~30秒后再一次性大幅节流、
节流结束瞬间缓冲区正好很薄"的模式——这种"攒了很多再猛地放开"的节流模式本身，可能才是本项目这边偶尔会
撞上"节流刚解除、缓冲区刚好很薄、磁盘恰好这次读得慢"三重叠加的原因（即使这次新证据显示真正的卡顿瞬间
看起来是播放时钟层面而非数据量层面，两者可能是同一事件的不同症状）。
如果以后想继续在"读取/缓冲"这条线上找解法（而不是本轮19:2x结论指向的"播放时钟/渲染器"那条线），一个
比"渲染器精确时间戳"方案小得多的候选方向是：参考 mpv 的策略，把本项目节流器从"离散开关、允许攒大量
超前"的模式，改造成"持续保持较浅的超前量、不让它有机会攒大"的模式——这样即使磁盘这次读得慢，也不会因为
"之前攒了几十秒数据、现在突然要一次性消化"而暴露出问题。但这仍然只是一个思路，没有具体设计和代码，
工作量和影响面需要专门评估（至少要重新梳理 `BDNavReader.cpp` 的整个读取循环逐步小改小调，而不是像
之前几次一样只改一个数值常量）。

### 待办更新
- 本项目的卡顿根因方向维持19:2x的结论（播放时钟/渲染器层面），这次 mpv 对比提供了独立交叉证据支持该
  结论，进一步降低了"继续调 BDNAV_LOWBUFFER 门槛数值"这条路的优先级。
- 新增一个待评估方向：参考 mpv"持续浅层超前、不离散攒放"的节流策略，重新设计本项目的读取节流模式（
  工作量和具体设计尚未评估，仅记录思路）。
- mpv 改造版/对比测试环境搭建（传输 mpv 官方发行包到本机那部分）：用户已自行用其他 agent 完成了编译和
  打包（`E:\AI\2026-12-05-20-08-07\dist\mpv-0.42.0-bdmenu`、`mpv-0.42.0-bdmenu-portable.rar`），
  本项目这边原计划的"改造mpv默认进菜单"工作不再需要重复进行，上一轮搁置的文件传输任务可以视为不再需要
  （用户已经有了自己编译的版本）。


## 回答用户四点追问：KARA修复范围 / 字拉长能否不做不重建也修 / 巴黎探戈跨播放器印证 / 纵横四海缺片头新根因（2026-12-05 22:0x，仅纵横四海一项有代码层面新发现，均未改代码）

### 1. KARA窗口自动放大——用户测试"P4"仍需手动调，这是预期的，不是修复没生效
修复的是**代码里的迁移逻辑**（AppSettings.cpp 的 BDMenuDefaults 升级到 v2），这段新代码是今晚（12-05）
才写的。**P4 是 12-02 发布的旧版本**，它的 exe 里根本不包含这段新代码——不管现在测试用的是哪个"P4"
（release 目录下的发布包，还是已安装的 P4），那个 exe 文件本身就是旧的，自然不会有这个效果，这不是
"只修复了以后打包的情况"，而是"旧的 exe 文件里压根没有这段代码"，两者是不同的事。
这段修复已经编译进今晚 `builds\local` 的新 main.exe（20:11:28-20:13:05 那次构建），**需要用这个新编译
的版本去测试才能看到效果**，不是去测 P4。另外提醒一点：迁移逻辑是"检测当前设置存储的版本号，不够新就
补齐"，不需要删注册表/ini 重来——用新 exe 正常启动一次就会自动补上。

### 2. 倩女幽魂字拉长——有无不做"不重建"也能修的方案？诚实回答：目前没有已验证的方案
翻查本文件历史记录，这条问题的调查路径是：
- 第一轮假说（分离器把切换点最后一帧截断，送给解码器不完整数据）——**已被证据推翻**：跨30次独立测试、
  覆盖倩女幽魂1987/1990/1991三部碟片，切换点的字节位置（9175300）和待定帧大小（99341字节）每次都
  分毫不差，这说明边界是光盘制作阶段写死的固定位置，不是运行时时序竞争导致的随机截断，不支持"偶然
  截断"这个方向。
- 真正怀疑的方向转到了**更下游**：视频解码器收到"这段数据到此为止"信号后的收尾处理方式，或者渲染器/
  去隔行滤镜在图即将被拆除那一刻的某种瞬态行为（用户描述的"下半部分文字拉伸"在图像处理里常和隔行扫描/
  场序错乱类问题的视觉特征吻合）。这一层已经超出分离器层诊断能覆盖的范围，需要去看解码器/渲染器相关
  代码，工作量明显增加且不确定收益，当时用户选择先计入待办、不继续深挖，转而投入"不重建"大方案。
**结论**：目前没有一个独立于"不重建"的、已验证有效的小修复——真正定位到"下游解码器/渲染器具体做了
什么导致拉伸"这一步工作从未真正完成过，所以"不做不重建、单独修拉长"目前没有现成方案，如果想要，需要
重新拾起这条中断的调查（深入解码器/渲染器代码），工作量和成功率都是未知数。当前"不重建"方案已经验证
能**消除**这个问题（对它覆盖的场景，比如片头→菜单这一步），这是目前唯一确认有效的解法。

### 3. 巴黎探戈——本机编译的mpv复现同样的提前出现现象，印证"是盘本身的问题"这个结论
这和之前的判断方向一致，是很好的交叉印证：之前的结论是"HDMV完全没有等待画面的机制，这是通用行为不是
我们代码的bug"，现在用一个完全独立的播放器（mpv）在同一张盘上得到同样的表现（第三段片头依然提前出现
按钮），进一步坐实了这不是本项目代码特有的问题，是光盘结构+HDMV播放方式的普遍局限。这条不需要新增
动作，维持现有待办状态（已知限制，非紧急）。

### 4. 纵横四海"没有片头直接出菜单"——新根因找到：是我们播放器初次打开盘时的架构性问题，不是光盘问题
这个和巴黎探戈那条**不是同一类**——重新查了今晚（18:57:29会话）的完整日志，发现关键证据：

disc 结构上，First Play 确实会依次经过 TITLE 5(00005.mpls,1.0s,有音轨) → TITLE 4(00004.mpls,**15.6秒，
声明无音轨**) → TITLE 5(00005.mpls,1.0s,有音轨，软切换) → TITLE 0(00000.mpls,403.2s,菜单，软切换)——
这中间的 TITLE 4 是一个 15.6 秒、文件只有 1.5MB 的极简内容片段（很可能就是 mpv 显示出来的那个"片头"）。
但日志显示：从"开始读 TITLE 4"到"END_OF_TITLE 离开 TITLE 4"再到"落到 TITLE 0 菜单"，**全部发生在同一
个日志秒内（18:57:29）**，而真正的 DirectShow 播放图（"demux loop starts"/"player: play state ->
running"）要到**下一秒（18:57:30）之后、已经落在 TITLE 0 身上时才真正建好开始播放**。

**关键点**：日志里"graph built for clip X"这行，查代码确认只是"把这个片段的 clip info 写到临时文件、
为即将异步进行的真正图构建做准备"，**不是图已经建好能播放了**。真正的 DirectShow 图构建/filter 实例化
（我们之前多次测过耗时4-5秒）是异步发生的，和导航/读盘线程是分开的两条线。而导航线程本身在**第一次
打开光盘**这个时间点上，没有任何已有的播放时钟可以用来节流"读多快"（`BDNAV_MAXAHEAD`超前量节流阀要
对比"已送达数据"和"当前播放时钟"，但这时播放时钟还不存在，图都没建好），于是它几乎不受限制地一路读穿
了 TITLE 5→4→5，落到 TITLE 0 才停——这个过程比真正的图构建快得多，等图终于建好、真正开始显示画面时，
导航状态已经"提前"落在了菜单，TITLE 4 那段 15.6 秒的"片头"内容从未被真正显示过一帧，就被跳过了。

mpv 之所以能看到这段片头，大概率是因为它的打开路径本身就是"读到数据就至少过一遍解复用/呈现管线"（不是
一条完全独立、无节制的导航预读线程甩在后面），所以哪怕TITLE4只存在了很短时间，mpv也会老老实实把它当作
一段内容过一遍。这是**我们player自己打开光盘流程里的架构性问题**（初次打开时导航线程跑得比图构建快
太多），不是光盘的问题——和巴黎探戈那条"HDMV没有等待机制"是完全不同的两件事，不应该归为同一类。

**这只是基于日志时间戳和代码阅读得出的强证据支撑的推断，还不是插了诊断日志直接实锤的结论**（比如还没
直接证实"图构建开始"和"图构建完成"之间的精确耗时、也没有专门验证这个"导航领先图构建"的间隙到底有多大）。
如果要继续深挖或修复，下一步需要加诊断（比如记录"真正图构建开始"的时间点、以及图构建完成瞬间导航已经
前进到了哪个标题），confirm这个机制后再考虑要不要在"图还没建好之前，节流导航线程不要读太快/跳太快"这个
方向上动代码——这类改动涉及到打开流程的核心时序，需要谨慎设计和验证，不是小修改。

### 关于纵横四海二级菜单点击无反应——维持之前"同夜班经理"的判断，用户自己也认同
这条和上面"缺片头"不是同一个问题，维持之前的结论：HDMV用"按钮页面"机制把二级菜单做成单独一页时，
我们的点击代码每次都是实时查询光盘库当前状态（没有在自己这边缓存），如果真的出现"命中测试成功但激活
无效"，这是光盘自己记录的内部状态决定的，和夜班经理的EPISODES子菜单是同一类光盘制作限制，不建议再投入
更多时间排查，除非用户要专门做一次针对性复测坐实证据。

### 待办更新
- 纵横四海"缺片头"：新增为独立待办（架构性问题，和巴黎探戈的"HDMV无等待机制"不是同一类），如果要继续
  查/修，下一步需要加"真正图构建开始/完成时间点"的诊断日志，不是现在就动代码。
- 倩女幽魂字拉长：维持待办，目前没有独立于"不重建"的已验证小修复，"不重建"仍是唯一已确认有效的解法。
- 巴黎探戈提前出现按钮：维持"已知限制、非紧急"的待办状态，本轮mpv交叉测试进一步印证该结论。
- 纵横四海二级菜单点击无反应：维持"同夜班经理"的判断，非紧急。


## 回答三项请求：P4文件夹同步（含技术限制说明）/ 纵横四海缺片头诊断已加并编译部署 / 倩女幽魂更下游排查详细说明（2026-12-05 22:1x~22:3x）

### 1. 进度条修复同步到P4文件夹——已完成，但有一点技术限制需要说明在先
你说的"现在那个文件夹"我理解是 `builds\stage_portable\MPC-BE.1.9.3-BDMenu-P4.x64`——查了这个文件夹
今晚21:43还有新的bdnav.log/mpc-be64.ini写入，确认就是你今晚一直在用来测试"P4"的那个实际文件夹（不是
每次release都会被清空重建的临时暂存目录，因为今晚没跑过release命令，所以它一直保留着P4发布时
（12-02 20:11）的exe原样，可以稳定复测）。

**技术限制，需要你知道**：蓝光导航用的 `bdnav.dll` 和 `mpc-be64.exe` 之间有API版本号互相校验（这是
项目一直以来的硬性规则），版本不匹配时程序会拒绝正常工作。P4当时的dll是11-28编译的旧API版本，而今晚
的dll（包含低缓冲区旁路等改动）是新的API版本——这意味着**没办法只换exe、保留P4原来的dll**来做到"纯
P4加这一个修复"：要么整套exe+dll都用P4原版（没有进度条修复），要么整套都换成今晚这套（有进度条修复，
但也**附带**了今晚其他几项改动——96KB低缓冲区旁路、KARA窗口默认缩放v2迁移）。
真正做到"纯P4源码+只加这一个修复、不含其他任何改动"需要先回到P4对应的那次git提交单独建一套隔离的
编译环境，这超出了现在这套编译流程（代理只认一套工作目录、没有git检出到独立目录的能力）能做到的范围，
如果你需要这种严格隔离的版本，需要额外投入搭建流程。

**已执行的操作**：把今晚编译好的新 `mpc-be64.exe`、配套的 `bdnav.dll`、`mpciconlib.dll`（三者必须
配套，API才能对上）复制覆盖进了这个P4文件夹，`Lang`等其他文件内容没变不需要动。**现在这个文件夹里是
今晚的完整当前版本（含进度条修复 + 96KB低缓冲区旁路 + KARA窗口默认v2迁移），不是纯P4**。如果你介意
后两项改动混进来干扰测试，提前说一声，我可以评估要不要搭一套隔离编译；如果只是想要一个"能用、修好了
进度条问题"的可用文件夹，现在这个就是。

### 2. 纵横四海缺片头——诊断已加，main已编译部署（22:15:41-22:17:31），dll未改
加了两处改动，都是纯日志，不改变任何行为：
1. **全局升级日志时间戳精度**（`BDNavLib.cpp`）：原来只精确到秒，这次加上毫秒。这是通用性改进，
   不只对这次诊断有用——之前多次"事情全部挤在同一秒内看不清先后顺序"的情况（比如这次纵横四海的
   TITLE5→4→5→0），以后都能看清楚精确发生顺序了。
2. **新增一对"导航位置快照"日志**（`BDNavigator.cpp`新增`DescribeNavPosition()`方法 + `MainFrm.cpp`
   两处调用点）：
   - 在"请求打开播放图"（`SetLoadState(MLS_LOADING)`）那一刻，记一行"player: graph open requested,
     nav now at title=X playlist=Y playitem=Z pos=N秒"——这一刻导航线程正处在哪个标题/播放列表/第几秒。
   - 在"播放图真正建好"（`MLS_LOADED`）那一刻，也记一行同样格式的导航位置快照。
   这一对日志覆盖**首次打开光盘**和**之后任何"格式不兼容需要重建"**的场景（两者都走同一处代码路径），
   不是只为纵横四海这一张盘加的特判。下次复测纵横四海（或任何其他盘）时，直接对比这两行："graph open
   requested"那一刻导航在哪、"MLS_LOADED"那一刻导航又到了哪——如果中间导航已经跳过了好几个标题（比如
   这次怀疑的TITLE4那段15.6秒片头），这两行会直接摆出来，不需要再靠猜或者凭感觉去读旧日志里混在同一秒
   的一堆事件。

### 3. 倩女幽魂字拉长——更下游排查的详细说明
你要的是"仔细说明"，以下是完整技术脉络：

#### 现在已知的（有数据支撑）
- 拉伸发生在片头→菜单切换的最后一帧，这一帧在分离器（splitter）层面读到的字节数**每次完全一致**
  （99341字节，跨30次测试、3部碟片不差一个字节）。这说明分离器没有"偶然读少了"，这帧数据本身就是
  这个固定大小，不是运行时竞态导致的截断。
- 这帧数据之后，播放图被整体拆除重建，重建耗时稳定在4-5秒。
- 用户观察到的现象顺序是：文字先拉伸拖影，然后画面冻结（4-5秒），再进入菜单。

#### 为什么分离器层面已经排除，要往"更下游"看
分离器只负责"把这段数据原样交给解码器"，它既没有改动这帧的像素内容，也没有理由在每次测试里都读到
**同样大小**的数据却产生不同的视觉效果。如果是分离器层面的问题（比如真的漏了几个字节），数据大小应该
会随机波动——但没有，所以问题更可能出在分离器**交出数据之后**的环节：

1. **视频解码器（LAV Video Decoder 或 MPC Video Decoder，取决于用户的解码器设置）**：
   收到"这是这个图里的最后一批数据，马上要关闭"信号后的收尾处理方式。具体可能的机制：
   - H.264/HEVC 解码器内部通常有若干帧的"参考帧队列"（为了B帧/场序重排），正常情况下靠"后续帧陆续
     进来、触发按正确顺序吐出已解码帧"运作。如果图在某一帧还没真正被完整吐出显示之前就被要求关闭，
     解码器可能会在收尾时把队列里残留、还没完全处理完的帧强行吐出——如果这里有"场序"（field order，
     隔行扫描专用概念，但即使是逐行扫描视频在某些解码器实现里的"去隔行滤镜"路径也可能被误触发）处理
     不完整，视觉上就会表现为"画面局部拉伸、错位"（俗称"梳状纹"或"拖影"，用户描述的"上下拉伸"和这类
     现象的描述高度吻合）。
   - 不同解码器（LAV用FFmpeg内核 vs MPC自带解码器）在这种"图即将关闭"场景下的收尾代码路径完全不同，
     需要先确认用户实际用的是哪一个解码器，才能知道该去看哪份源码。

2. **视频渲染器（Enhanced Video Renderer 自定义presenter，这是本项目用的渲染器）**：
   即使解码器吐出的帧本身是完整、正常的，渲染器在显示这一帧之后、图即将被拆除之前的这段窗口期，也可能
   有自己的处理环节（比如去隔行、帧率转换、色彩转换管线）在这个时间点上处于某种"半截"状态被打断。

#### 要验证到底是哪一层、具体是什么机制，需要做什么
这一步**没有办法只靠看日志**解决，因为现有的播放器层日志（分离器、导航线程）已经证明问题不在它们管辖
范围内。往下需要的是：
1. **先确认用户实际启用的视频解码器**（LAV还是MPC自带），这决定了该去看哪一份源码。
2. **拿到这一帧真实的原始比特流数据**本身，用专门的H.264/HEVC比特流分析工具（不是播放器自己的日志）
   去看这一帧的编码结构是否完整（比如是否缺NAL单元、参考帧索引是否指向了一个已经不存在的帧）——项目里
   `bdnavtest.c`有个`BDNAVTEST_DUMP`环境变量可以把原始TS流导出成文件，这是现有工具已经具备的能力，
   不需要新开发，只是之前没为这个目的用过。
3. **如果比特流本身没问题**，就要进一步在解码器/渲染器代码里插桩（加临时调试输出，这类改动结束后要
   清理掉，不像项目里现有的永久保留诊断日志那样），逐帧打印解码器内部状态，在复现那一刻抓现场。这一步
   工作量明显比之前任何一次"加一行日志"重，而且MPC自带解码器/LAV解码器都是相对庞大的第三方代码，不是
   项目自己写的部分，插桩和理解成本都更高。
4. 即使找到了具体机制，修复方式也可能超出播放器这一层能控制的范围（比如如果根因真的是"图在解码器收尾
   完成前就被拆除"，修法就会落回"不要在这个时间点拆图"——这其实就是"片头→菜单不重建"方案已经做的事，
   这也是为什么之前的结论里提到"拖影很可能和4秒冻结是同一个根因的两种视觉表现"：现在"不重建"已经把这个
   场景覆盖掉了，拉伸拖影确实随之消失，这从侧面支持了"根因在重建本身"这个判断，而不是分离器或者更下游
   独立的bug）。

**诚实的结论**：这条路线技术上是可行的，但工作量和不确定性都明显高于目前为止做过的任何一次诊断（涉及
第三方解码器代码、需要专门的比特流分析工具、可能要插桩临时调试代码），而且**现有证据已经间接支持"是
重建本身导致的"这个解释**（不重建后拉伸确实消失了）。如果你想百分百坐实具体机制，这条路可以走，但目前
"不重建"已经是实际有效的解法，继续深挖的边际收益需要你权衡是否值得投入。


## 纠正：P4 文件夹已还原为纯净独立版本，以后不再直接往 P4 上混改动（2026-12-05 22:3x）

### 用户纠正：P4 应保持独立，不要混入未成熟的改动
用户指出：P4 是一个独立的、已发布的版本，不应该被后续实验性改动污染；以后如果有"成熟"的修复要加上去，
应该是有意识的决定，不能像上一轮那样把今晚的完整当前状态（含还在验证阶段的96KB低缓冲区旁路、KARA窗口
v2迁移等）直接覆盖进P4文件夹——那样等于把P4变成了"今晚最新state的马甲"，失去了它作为"已发布、可随时
回退复测的稳定基线"的意义。

### 已执行：还原P4文件夹为发布时的原始状态
用 `release\MPC-BE.1.9.3-BDMenu-P4.x64-portable.zip`（P4发布时打的绿色版压缩包，内容保证和12-02发布
时一致）里的原始 `mpc-be64.exe`/`bdnav.dll`/`mpciconlib.dll` 三个文件，覆盖回了
`builds\stage_portable\MPC-BE.1.9.3-BDMenu-P4.x64` 这个文件夹，替换掉了上一轮错误覆盖进去的今晚新版本。
三个文件大小核对后和P4发布时完全一致（34813952 / 3014144 / 5991424 字节），**现在这个文件夹又是纯净
的P4原版，不含今晚任何实验性改动（包括今晚验证过有效的进度条修复也不在里面了）**。

### 以后的正确流程（本轮起生效，供下次接手参考）
- `builds\local` 继续作为"当前正在开发/实验中的最新状态"使用，所有新改动（无论是否成熟）都先在这里
  编译测试，这个目录本来就该是易变的。
- `builds\stage_portable\MPC-BE.1.9.3-BDMenu-P4.x64`（以及将来任何 `-P数字` 命名的文件夹）代表**已
  发布的稳定版本**，不应该被手工覆盖文件进去做"测试用混合版"——如果需要测试"P4+某个新修复"这种中间
  状态，应该用不同的文件夹名（比如 `builds\stage_portable\P4+progressbar_test` 之类）另外存放，不要
  动 P4 原文件夹本身。
- 如果以后真的要把某个改动"合并进"下一个正式发布版本，走的是正常发布流程（`release`命令会基于当时的
  `builds\local`重新打出一个新版本号的包，比如P5），不是去改历史发布版本的文件夹。

### 关于 KARA 窗口自动缩放——用户已手动在设置里改过，之前的"P4测试没生效"不构成反例
用户说明：测试P4时窗口没有自动缩放，是因为**用户自己已经在播放器设置里手动勾选过**这个选项（和那次
测试用的是哪个版本无关）——这也解释了为什么P4"手动改了"之后窗口缩放能生效：是用户手动设置生效了，
不是P4版本本身带了这个默认值。之前的回答（"P4是旧版本不含新迁移代码"）仍然是真实原因，只是额外确认
一下：即使用的是旧版本，只要用户自己手动勾选过这个设置，窗口也会按手动设置的值走，这和迁移代码是否
生效是两件独立的事，两者结论并不矛盾。

### 纵横四海复测结果：片头"一闪而过"——印证了之前的架构性诊断
用户复测反馈：纵横四海的片头确实会显示，但**非常快速地一闪而过**。这和之前基于日志时间戳的推断完全
吻合——之前的分析是"导航线程在图真正建好之前就已经读穿了TITLE4那段15.6秒片头，直接落到了菜单"，如果
这个推断成立，用户应该看到的效果正是"片头一闪而过"（不是完全看不到，而是因为图构建有一定耗时，这段
耗时内导航已经把片头内容整体"吃"掉了，图建好开始真正显示画面时，这段内容已经被跳过了大半甚至几乎全部，
只剩极短的尾部还能被看见一两帧）。这个复测结果是对"架构性问题"判断的一次有力佐证，不是反例。
今晚已经加好的"导航位置快照"诊断（`DescribeNavPosition()`）还没有专门针对这个现象复测过——下次测试
纵横四海时，新日志里"graph open requested"和"MLS_LOADED"这两行快照的内容（title/playlist/pos）就能
直接量化"一闪而过"具体丢失了多少内容，把现在的定性观察变成精确数字。


## 深入回答：mpv有没有"重建"概念 / 倩女幽魂卡顿位置为何不同 / 纵横四海mpv下片头为何正常 / 节流机制存在的意义到底是什么（2026-12-05 22:5x，架构分析+一项设计原则确认，未改代码）

### 1. mpv有没有类似"重建播放图"的过程？—— 没有，这是两边架构的根本差异，不是程度差异
查了 mpv 解码器重新初始化的代码（`video/decode/vd_lavc.c::reinit()`）：它做的事情只是**关闭再重新打开
一个解码器的内部上下文**（`uninit_avctx` + `init_avctx`，本质是调用 FFmpeg 库的 close/open），这是
mpv 自己内部的一个轻量对象，不涉及操作系统级别的组件协商。而且这个函数在整个代码库里**只有一处会被
主动调用**（用户手动切换硬件解码开关的命令路径），不是"编码格式变了就触发"——H.264/HEVC 这类格式本身
支持码流中途改变参数（分辨率、编码细节等通过 SPS 更新），FFmpeg 的解码器很多时候能在不重开的情况下
自己处理这种中途变化，根本不需要宿主程序插手。

这和本项目用的 DirectShow 架构完全不是一个量级的事：DirectShow 的"播放图"是由多个独立的 COM 组件
（分离器、解码器、渲染器）互相协商连接类型、媒体格式、缓冲区分配方式组成的，一旦某个环节的格式发生
渲染器/解码器无法在原连接上兼容的变化（比如这次"无声→有声"需要新增音频连接），**必须**把这些组件
全部断开、部分重新实例化、重新走一遍格式协商流程——这正是本项目"重建"耗时4-5秒的来源。
mpv 完全没有这一层"操作系统级组件协商"的架构，它的解码/渲染是 mpv 自己内部的一条自建管线（不依赖
DirectShow/COM），格式变化时最多是"换一下内部解码器的参数"，不需要跨组件重新协商——**这不是mpv把
"重建"做得更快，是mpv的架构里压根不存在这个概念**，两边不是同一件事的两种实现，是两种不同的架构。

### 2. 倩女幽魂卡顿位置不同——用这个架构差异可以解释，但这只是推理不是实锤
你的观察："mpv是片头卡，类似p4重建的效果；我们mpc现在是不重建后菜单背景视频卡"。这和上面的架构差异
对得上，但我需要说清楚这只是**基于架构原理的推理**，不是我拿到了mpv的实际日志做的实锤分析（环境里
没有运行mpv的能力，所有mpv相关结论都来自读它的源码）：

mpv的管线是"**边读边解边播**"——从打开光盘的第一个字节开始，它就已经在持续解码、显示画面了（它的
通用缓存层目标只保持约1秒的浅层超前，不存在"先攒一大段数据，等播放图建好才开始显示"这种阶段）。这
意味着片头内容（TITLE 4那15.6秒）对mpv来说，是实实在在被解码器拿到、交给渲染器显示过的内容，不会被
跳过（这也呼应第3点）。
如果片头内容本身存在某种解码上的小瑕疵或者轻微的格式切换成本（比如片头前后的clip切换也涉及codec
参数变化，需要mpv的解码器做一次轻量reinit），这个成本会直接体现为**播放片头内容期间**的一次小卡顿——
因为mpv是老老实实在播放这段内容。
而本项目"不重建"方案做的事情是**完全跳过**片头→菜单这一步原本会触发的图重建（用静音占位音轨让格式
看起来没变化，不需要重新协商），所以本项目这边不会在"片头→菜单"这个点卡顿——但真正的卡顿被移到了
再往后一点，"已经进了菜单、读取节流阀刚释放的那一瞬间"（这正是11-24小时前反复诊断的"NOT ADVANCING"
卡顿点）。
**这其实是在支持一个推论**：两边卡在不同位置，可能不是因为这是两个独立的bug，而是因为**两边用完全
不同的方式处理了同一个"片头→菜单"结构性转换点**，mpv选的是"老实播放、可能在播放过程中有一点小卡顿"，
本项目选的是"跳过重建、但跳过之后的某个环节有后遗症"。这是推理，没有实锤——要坐实需要mpv那边的实际
日志（比如它的verbose输出，看看片头卡顿那一刻具体在等什么），这需要你在你那边实际跑一下mpv并开启
详细日志才能拿到，我这边读源码到此为止了。

### 3. 纵横四海为什么mpv下片头正常出现？—— 和第1点的架构差异是同一个原因
这个问题的答案其实和第1、2点连在一起：mpv从第一个字节开始就在"边读边解边播"，不存在一个"先攒数据、
等图建好才显示"的阶段，所以它的解复用器**必然**会把TITLE 4那15.6秒的片头内容当作一段真实存在的内容
交给解码器显示——它没有"图还没建好、所以可以不计后果地往前多读"这个概念，因为它压根没有"图建好之前
的真空期"这个阶段，从第一刻起就在正常播放节奏下工作。
而本项目的架构是"先有一个独立的导航/读取线程不受限地往前跑，等真正的DirectShow图在另一条异步路径上
建好了，才开始真正显示画面"——这个架构性的时间差，才是导航线程能够在图建好之前就把片头"吃掉"的根本
原因。这不是针对纵横四海的特殊行为，是**所有光盘首次打开**（以及任何触发重建）时都存在的通用机制，
纵横四海只是因为它的片头足够短（15.6秒）、恰好完全落在这个"图构建异步耗时"的窗口内，才让这个问题变得
肉眼可见——如果某张盘的片头有1分钟，大概率不会被整个跳过（可能只是丢掉开头几秒），只是看起来不明显。

### 4. 关于你问的"纵横四海测了，这个修复也应该是通用的不是特调"——确认：诊断和未来的修复方向都是通用的，不针对单一盘
这点可以明确答复：这次加的"导航位置快照"诊断（`DescribeNavPosition()`）和背后的根因判断，都是挂在
"打开播放图"和"图建好"这两个**所有光盘共用**的代码路径上，不是只对纵横四海生效的特判。如果以后真的要
在这个方向上修代码（比如让导航线程在图真正建好之前，也受到某种"别跑太远"的约束），这个修复天然就是
通用的——它解决的是"图构建异步耗时期间导航不受控"这个架构层面的空当，不是"纵横四海这张盘有什么特殊
之处"。这和巴黎探戈那种"光盘结构本身的限制、没法在代码层面统一解决"的情况不是一回事。

### 5. 核心问题：节流机制存在的意义到底是什么？如果反而制造问题，是不是负资产？
这是一个很好、很关键的设计层面问题，值得认真拆开说：

**节流阀（`BDNAV_MAXAHEAD`）当初要解决的真实问题，写在代码注释里**：如果读取线程完全不受限制地往前
跑，遇到低码率的菜单片段时，分离器可能会一次性"吃下"一整分钟的数据——这时候用户点一下菜单按钮（比如
切换到另一个子菜单），这个点击背后对应的"跳转"操作需要把已经缓冲的这一分钟数据作废、重新定位——**每一次
菜单操作都会因此延迟掉这一分钟**，这是这个节流阀被加入之前，真实发生过的、已确认的bug。换句话说，
**节流阀真正的意义只有一个：限制"已读但还没播放"的数据量，保证用户点击菜单按钮时，响应是跟手的、不会
因为缓冲区里堆积了太多暂时用不上的数据而被迫延迟**。它从来不是为了"让画面更流畅"或者别的什么目的
存在的，是专门为"菜单交互延迟"这一个具体问题而生的。

**现在的情况是**：
- 这次调查反复撞上的"卡一下"（NOT ADVANCING）和"纵横四海缺片头"，都不是这个节流阀的核心意义（菜单
  交互延迟）本身出了问题——没有证据显示现在存在"点菜单延迟一分钟"这类问题，节流阀在它该管的事情上
  仍然有效。
- 但节流阀的**具体实现方式**（"离散开关"：攒到2.5秒上限就整体暂停读取线程，攒够了再一次性放开）确实
  是"卡一下"问题的一个促成因素（节流刚放开、缓冲区最薄的那个瞬间撞上一次稍慢的磁盘读取）；而"缺片头"
  问题则是因为**节流阀在图构建完成之前根本没有东西可以比较（没有播放时钟），所以完全不工作**——这不是
  节流阀"做错了什么"，是它在那个阶段"完全没有参与"，真空期本身才是问题所在。

**所以回答你的问题**：节流机制本身（"别让缓冲数据堆太多，保证交互跟手"这个目标）不是负资产，它解决的
问题是真实存在过的、已确认的bug，如果现在把它整个去掉，大概率会让那个旧bug（菜单操作延迟）重新出现。
**但它现在这个具体的实现方式（离散开关、允许攒很多再一次性释放、在没有播放时钟的阶段完全失效）确实
已经被证明是有副作用的，在"手段"这个层面，是可以改进甚至说是有欠账的**。

**这正好引出一个更好的答案，呼应你说的"要的是最终呈现效果"**：之前（12-05晚）分析mpv架构时已经提出
过一个方向——mpv从来不用"离散开关、允许攒大量超前"的方式，它是"持续保持一个很浅的超前量"（约1秒），
从第一个字节开始就是这样，不区分"有没有播放时钟"这个阶段。这个模式如果移植过来，**同时覆盖了节流阀
原本要解决的问题、现在暴露出的副作用问题、以及纵横四海缺片头的架构问题**——因为"持续保持浅层超前"
天然意味着：①不会攒出一分钟数据，菜单交互依然跟手（保留节流阀的核心价值）；②不会出现"攒到好几十秒
再突然放开、放开瞬间缓冲区被打空"的尖峰，因为从来没攒过那么多（消除"卡一下"的触发条件）；③因为这个
"浅层超前"的约束是从第一个字节就生效的、不依赖"有没有播放时钟"，所以图还没建好的阶段也天然受到同样的
约束，不会无限制地往前跑过片头（解决缺片头问题）。

**所以"节流机制的最大意义"这个问题，更准确的答案是**：节流本身的**目标**（保证交互延迟可控）一直是
有价值、该保留的；但现在这套**具体机制**（基于"和已有播放时钟比较"、"离散开关"两个设计选择）已经被
这几次调查证明是有代价的，更好的实现方式（持续浅层约束，不依赖播放时钟是否存在）原则上可以在不丢失
原有价值的前提下，同时消除掉这次牵连出的两个副作用问题。这不是"要不要节流"的选择题，是"换一种实现
节流目标的方式"——这个方向在上一轮已经作为候选方案记录过（不靠猜的精确机制之外的、更小的候选方向），
现在看来它的价值因为这次把三个问题串起来而变得更明确了，值不值得现在投入实现，仍然需要你决定（这仍然
是一次架构级改动，需要重新设计整个`BDNavReader.cpp`的读取循环，不是改一个数值常量那么简单）。


## mpv式"持续浅层超前"方案详细设计 + 工作量估算 + 负面因素（2026-12-05 23:0x，纯设计分析，未写代码）

### 先把现有节流机制的真实结构说清楚（比上一轮说的更精确，这次确认了关键细节）
重新读了 `BDNavReader.cpp` 的完整读取循环，现有机制其实是**两层独立的闸门**，不是一层：

- **第一层（字节数闸门，`BDNAV_MAXSTORESIZE`=1MB / 用户刚跳转时放宽到`BDNAV_WAKESTORESIZE`=64MB）**：
  纯粹数"还没被分离器读取的字节数"，**从读取线程一启动就生效，不依赖任何播放时钟**。
- **第二层（时间闸门，`BDNAV_MAXAHEAD`=2.5秒 + 本轮加的`BDNAV_LOWBUFFER`=96KB旁路）**：
  比较"已送达数据的时间点"和"当前播放时钟"，但这个"已送达数据的时间点"（`m_rtDelivered`）**只有
  分离器真正开始解复用、主动调用`SetDeliveredTime()`上报进度之后才有值**，在这之前这个值一直是
  初始值-1，闸门里"`delivered >= 0`"这个条件一直是假，**整个时间闸门在图真正建好、分离器开始工作
  之前完全不生效**。

这解决了之前"纵横四海缺片头"推理里的一个空白点：不是"没有播放时钟所以节流阀不工作"这么笼统，精确来说
是**图构建/preroll阶段只有第一层字节闸门在管，没有任何基于"播放了多少时间"的约束**——TITLE 4那段
15.6秒的片头，只要它的原始数据量没有超过1MB（上一轮探测过它对应的clip文件只有1.5MB，很可能在读完
大半甚至全部之前就已经被1MB这个字节上限按住过几次、但每次按住后很快又因为分离器还没开始消耗数据而很快
又被放开——导航线程事实上是可以在短短的墙钟时间内把这1.5MB甚至更多内容读穿的），这解释了"一闪而过"
而不是"完全消失"：大概率不是100%跳过，是绝大部分被跳过，只剩读取节奏卡在1MB上限反复小幅放开的那零星
瞬间对应的内容真正被显示出来过。

### mpv式方案具体要改什么——不是抄一个数字，是补齐一个原理性空白
mpv的`demuxer-readahead-secs`（约1秒）之所以能从第一个字节就生效，是因为mpv自己没有"图构建期"这个
阶段——它从打开文件的瞬间就在"边读边解边播"，根本不存在"有没有播放时钟"这个区分。本项目做不到完全
消除图构建耗时（DirectShow多组件协商的代价是真实存在的，这是上一轮已经分析过的架构差异，没法绕开），
但可以借用同一个**原理**：**让约束从读取线程一开始运行就持续生效，不要有一段"只看字节数、完全不管
播放时间"的空窗期**。具体设计：

1. **引入一个"墙钟替代时钟"**：在真正的播放时钟可用之前（`GetStreamTimeNow()`返回的值在Pause/preroll
   阶段一直停在初始值，这个在上一轮确认过），用"这个播放段开始读取以来经过的墙钟时间"作为"现在播放到
   哪了"的替代估计值。这不是凭空发明：假设磁盘读取速度远快于真实播放速度（通常都是这样，除非磁盘本身
   很慢），"过去了多少墙钟时间"本身就是"正常情况下应该播放到哪"的一个合理代理值——如果不这样做，预读
   量就没有任何上限依据，正是现在这个空当的问题所在。
2. **把时间闸门的生效条件从"delivered>=0"放宽为"读取线程已经启动"**：用上面的替代时钟在图构建阶段
   也持续计算"超前量"，哪怕这时候"已送达数据的时间点"字段还没真正被分离器填上，也可以用"已经读了多少
   墙钟时间对应的数据"这个思路算出一个近似超前量，拿去跟一个**比现在2.5秒小得多**的目标值比较（对标
   mpv约1秒的量级，但具体数值需要在这个项目自己的测试盘上重新调，不能直接照抄mpv给普通文件用的默认值，
   原因见下面风险部分）。
3. **去掉"离散开关"的硬闸门语义，换成每次读取循环都重新算一次"还能读多少"**：现有代码的结构本来就是
   "每轮循环检查一次条件，不满足就`continue`"，并不是完全做不到连续化，但现有阈值本身（2.5秒才开始管、
   管住后可能一次性攒了几十秒）造成了明显的"攒很多、放很猛"的波动特征。改成**更小的目标值 + 更紧凑的
   检查频率**（本来就是循环检查，不需要新的触发机制，只是把目标值调小、去掉"一停就是几十秒"的可能性），
   自然就不会再出现"节流刚解除、缓冲区刚好是全场最薄的那一下"这种尖峰现象。
4. **保留用户跳转时的突发放宽**（`IsSeekWake()`/`BDNAV_WAKESTORESIZE`）：mpv自己做seek时也会有类似的
   "临时放宽预读、让画面尽快追上目标位置"的逻辑，这条不是这次要改的对象，继续保留。
5. **`BDNAV_LOWBUFFER`旁路大概率可以整体去掉**：如果超前量本身从一开始就被压得很小、不再攒出"几十秒
   超前、放开时缓冲区刚好极薄"这种情形，这个旁路存在的理由（防止真正见底）大概率不再需要专门处理——
   但这是"大概率"，不是确定，需要靠实测验证，不能靠理论直接拍板去掉它。

### 工作量估算：乐观3天，保守5天（比上一轮的"渲染器精确时间戳"方案略小，但仍是架构级改动，不是调参）
拆解：
- **设计+实现**（1天）：新增"墙钟替代时钟"状态、把现有三处离散检查（字节闸门/时间闸门/低缓冲旁路）
  整合成一套连续计算逻辑，这是新写一段状态管理代码，不是改一个数值常量。
- **诊断验证**（0.5天）：加日志确认新逻辑确实表现为"持续贴着小目标值走"，没有再出现大幅波动——这一步
  不能省，因为"看起来应该稳"和"实测真的稳"之间在这个项目里已经反复出现过偏差（比如512KB门槛当时的
  理论依据也很合理，实测却几乎一直触发）。
- **全测试盘复测**（1.5~3.5天，含多轮调整）：这个读取循环是所有光盘共用的核心路径，不是只给纵横四海
  加特判，必须完整过一遍已测的全部盘（倩女幽魂系列/巴黎探戈/KARA/龙虎风云/纵横四海/英雄本色/洛丽塔/
  十二怒汉/可怜的东西/夜班经理/奥德赛），而且按本项目的历史规律，这类读取节流相关的改动几乎每次都需要
  2-3轮"改了→复测→发现新的边界情况→再调"才能收敛，不是一次编译复测就能定论。

和上一轮"渲染器精确时间戳"方案（估计2-4天）比：这次方案不需要新增跨线程/跨组件接口（不用动EVR
presenter），实现复杂度更低；但两者都要完整过一遍全部测试盘，回归测试的工作量级别相近，所以总估算
反而和那个方案比较接近，不是明显更小。

### 可能的负面因素（这是你问题里特别要求的部分，逐条说清楚）
1. **"墙钟替代时钟"在BD-J启动期间可能帮倒忙**：现有代码里已经有一段专门为BD-J准备的逻辑（`Start()`
   函数，等Java虚拟机和Xlet启动最多25秒），这段时间本来就"该慢"（JVM真的需要这么久），如果新的墙钟
   替代时钟不区分这个阶段、强行按"正常播放速度"去限制读取，可能会在BD-J启动阶段制造新的、之前不存在
   的等待/卡顿。设计时必须显式跳过/豁免这段既有的启动等待窗口，这是一个容易漏掉的边界情况。
2. **目标值怎么调，没有现成答案，mpv的数字不能直接抄**：mpv的约1秒目标是给**任意普通文件**用的通用
   默认值，这个项目的场景里有菜单循环片段这种"故意设计成极低码率、无限循环播放"的特殊内容，以及BD-J
   JVM启动这种特殊阶段——直接照搬mpv的数字，无法保证在这些特殊场景下不出新问题（比如目标值定太小，
   遇到磁盘一次稍慢的读取就可能比现在更容易触发"没读够、画面追上了预读"这种新的卡顿，等于从"节流太猛"
   换成"节流太紧"的另一种卡顿）。需要在这个项目自己的测试盘矩阵上专门调，没有可以直接套用的标准答案。
3. **这是所有光盘共用的核心路径，回归面和之前任何一次"调一个常量"的改动都不是一个量级**：历史上这个
   读取循环已经被改过好几轮（低缓冲旁路的512KB→撤回→96KB这条线就是例子），每次看起来合理的调整都在
   复测里发现过没预料到的副作用（比如512KB门槛几乎一直触发、KARA延迟因此变差）。这次是比调一个数值
   更大的改动（整合三处判断逻辑），踩到类似意外的概率不会比之前小，需要做好"可能需要再撤回/再调"的
   心理预期，不是一次成型。
4. **不保证能解决所有"卡一下"现象**：上一轮已经确认，至少有一部分"NOT ADVANCING"卡顿的真正瓶颈是在
   播放时钟/渲染器层面（和mpv交叉测试互相印证的那个结论），不是读取节流层能管的范围。这次改动即使完全
   达到设计目标，顶多解决"节流阀刚放开、缓冲区刚好极薄"这一类触发条件，如果还有另一类独立于读取节流的
   卡顿根源，复测时需要仔细分辨"这次改动有没有生效"和"是不是还有别的问题没解决"，不能看到"还在卡"就
   认为这次改动失败了——这也是为什么本轮估算要留足"多轮调整"的时间，分辨这两件事本身需要额外的日志
   比对工作。
5. **这次方案全部是基于读mpv源码+读本项目现有代码推出的设计，还没有写代码验证**：和"墙钟替代真实播放
   进度"这个核心假设本身也值得注意——它假设"磁盘读取速度总是快于播放速度"，这在正常机械盘/SSD上基本
   成立，但如果某张盘恰好在某个位置磁盘读取慢于播放速度（这正是本项目之前怀疑过又被推翻的"存储介质慢
   读"方向），这套新机制在那种极端情况下的行为需要重新想清楚（大概率是"墙钟时间照常流逝但读取跟不上"，
   届时这个假设本身的前提被打破，设计需要有一个"真实数据跟不上墙钟预期时怎么办"的兜底，不能假设这种
   情况不存在）。

**总结**：这个方向原则上站得住脚、工作量比"渲染器精确时间戳"方案略低一点，但不是一次小改动，有几个
具体的、已经预见到的坑（BD-J启动期豁免、目标值重新调、兜底假设打破时的行为），需要你决定是否现在投入，
还是先维持现状等后续有更明确的优先级再启动。


## 纵横四海缺片头——诊断已精确量化，但还没有明确的修复方案（2026-12-05 23:3x，三次复测数据分析，未写修复代码）

### 回答："有明确修复方案了吗"——还没有，但诊断已经从推测变成了精确数字
用户今晚三次独立复测（22:36、22:53、23:33三个会话）都用上了新加的"导航位置快照"+毫秒级时间戳诊断，
三次结果高度一致，把上一轮"基于日志时间戳推断"的架构性假说变成了确凿的量化证据：

| 会话 | 请求打开图 | 导航进入TITLE4(片头,15.6s) | 导航已到TITLE0(菜单) | 图真正建好(MLS_LOADED) | 此刻导航位置 |
|---|---|---|---|---|---|
| 22:36 | .557 | .661（+104ms） | .731（+174ms，即进片头后仅70ms就离开） | .587（+1030ms） | title=0 playlist=0 pos=0.000s |
| 22:53 | .822 | .928（+106ms） | .996（+174ms，仅68ms后离开） | .645（+823ms） | title=0 playlist=0 pos=0.000s |
| 23:33 | .763 | .885（+122ms） | .961（+198ms） | .674（+911ms） | title=0 playlist=0 pos=0.000s |

三次复测高度一致地证明：
1. **导航线程只用了约70~100毫秒的真实挂钟时间，就把这段15.6秒的片头内容整体读穿并离开了**——不是
   慢慢读、读到一部分就被节流按住，是几乎瞬间冲过去的，和之前"字节闸门1MB、这个clip只有1.5MB左右"
   的推算吻合。
2. **图真正建好（能开始显示第一帧）要等到请求打开图之后823~1030毫秒**，比导航冲过片头的时间晚了
   足足700毫秒以上。
3. **图建好那一刻，导航已经稳稳停在菜单的最开头（`pos=0.000s`）**——不是停在片头中段，是已经完整
   走完片头、落到菜单片段的第0秒。这意味着这15.6秒的片头内容**理论上应该是100%被跳过、一帧都不会
   显示**（和用户之前复测反馈的"一闪而过"略有出入——"一闪而过"暗示看到了一点点，精确数据显示导航
   在图建好时已经完全离开了片头，这个"一点点"更可能是分离器自己缓冲的那1.6~1.8MB数据里残留的、
   和片头有关的极少数帧，被渲染器在画面真正追上导航位置之前短暂带出来过，不是导航"手下留情"多给了
   片头一点时间）。

### 这不是一个独立的、针对纵横四海的小修复，是和"卡一下"同一个架构缺口的另一种表现
之前的分析已经指出：现有节流机制在"图还没真正建好、分离器还没开始上报播放进度"这段时间里，**完全没有
基于时间的约束**，只有一个很宽松的字节数闸门（1MB）管着。这次量化证据进一步证实了这个判断——不是
"节流阀对纵横四海这张盘失效了"，是节流阀在**所有光盘的这个阶段**都不存在时间维度的约束，纵横四海只是
恰好有一个足够短（15.6秒）、恰好能被这个空档完全吞掉的片头，才让问题变得肉眼可见。

这意味着：**没有一个只针对纵横四海的"小修复"**——除非专门给这张盘的这个片头加特判（比如"TITLE 4
这个标题不许被跳过"），但这种一盘一特判的做法明确违背了项目一贯的设计原则（通用修复，不按盘调参），
而且不能解决真正的架构缺口（下一张更短的片头还是会被吞掉）。

### 目前已知的、唯一能从根上解决这个问题的方向，还是上一轮讨论的架构级改动，没有新选项
上一轮已经详细讨论过的"mpv式持续浅层超前"方案（给节流机制补上"图构建期也有时间维度约束"这一环）
正是能解决这个缺口的方向——如果约束从读取线程一启动就持续生效、不依赖"是否已有播放时钟"，纵横四海
这种短片头自然不会被整体吞掉。但这仍然是一次架构级改动（估计3-5天工作量，上一轮已经详细列过风险），
不是今晚能顺手写的小补丁，需要你决定是否现在投入，还是先把这个发现记录在案、等后续排期。

### 本轮未写任何修复代码，只是用已有诊断做了数据验证


## 版本定为 P5：已打包、已记录已知问题、专用归档文件夹（过程中发现并修正一个重要风险）（2026-12-05 23:5x）

### 已完成
1. **已知问题写入注释和移交文档**：
   - `BDNavReader.cpp`（读取节流逻辑所在文件）文件头新增一段注释，列出P5快照的三个已知问题（KARA延迟、
     纵横四海片头一闪而过、倩女幽魂/龙虎风云菜单卡一下），并说明三者是同一套"离散开关式节流"设计的不同
     表现，候选修法是架构级改动不是小补丁。
   - `BDMenu-README.txt`（随每个发布包一起分发的说明文件）新增"P3-P5"汇总小节，把这三项已知问题写成
     用户可读的说明，随 P5 安装版/绿色版一起分发。
2. **`agent\release_ver.txt` 改为 P5**，重新编译 main（23:51:20-23:52:40，`build_ok`），确保打包内容
   和刚加的注释/说明文字一致。
3. **执行了 `release` 命令，成功产出 P5 的绿色版 zip 和安装版 exe**（`agent\release.log` 末尾确认
   `RELEASE_OK`，不只看 status.txt——这个文件历史上已知不可靠）：
   - `release\MPC-BE.1.9.3-BDMenu-P5.x64-portable.zip`（70494592 字节）
   - `release\MPC-BE.1.9.3-BDMenu-P5.x64-setup.exe`（46292219 字节）

### 过程中发现一个重要风险，已经造成一次事故并当场修正：`make_release.cmd` 会清空整个 `builds\stage_portable`，不是只清本版本的子文件夹
执行 release 命令时，脚本里这一行：
```
set "PS=%ROOT%\builds\stage_portable"
if exist "%PS%" rd /s /q "%PS%"
mkdir "%PS%\%NAME%"
```
**删的是整个 `stage_portable` 目录**，不是只删 `%NAME%`（比如`MPC-BE.1.9.3-BDMenu-P5.x64`）这一个子
文件夹。结果是：我在这之前费心还原到纯净状态的
`builds\stage_portable\MPC-BE.1.9.3-BDMenu-P4.x64` 文件夹，**被这次打包P5的过程连带删除了**——完全
违背了用户"不影响P4"的要求，是我这边的操作疏漏（应该在执行release前重新核对这个脚本的行为，而不是凭
记忆假设它只动自己的子文件夹）。

**已经修正**：好在 P4 的绿色版 zip（`release\MPC-BE.1.9.3-BDMenu-P4.x64-portable.zip`，P4当时发布时
打的包，不在 `stage_portable` 目录下，这次没受影响）还在，从这个 zip 重新解压，这次解压到一个
**发布/打包脚本完全不会碰的新目录** `builds\archive\`，P4 和 P5 都各自放了一份：
- `builds\archive\MPC-BE.1.9.3-BDMenu-P4.x64\`（已核对exe/dll字节数与原始发布包一致：34813952 /
  3014144）
- `builds\archive\MPC-BE.1.9.3-BDMenu-P5.x64\`（这次新打包的P5，字节数：34823168 / 3014144，比P4的
  exe大一些，是今晚全部改动累积的结果）

**以后的正确认知（写在这里，供下次接手和下次发版本时参考，避免重复踩坑）**：
- `builds\stage_portable\<版本名>` 这个目录**只是打包过程中的临时中转站**，每次跑 release 命令都会
  把它整个清空重建，**不能当作长期保留某个版本的地方**，哪怕文件夹名字带着版本号也不行。
- 真正要长期留存、可以随时"单拿出来"测试或继续开发的版本快照，应该放在 `builds\archive\<版本名>\`
  （本轮新建的惯例），这个目录不在任何现有构建/打包脚本的清理范围内。
- `release\<版本名>-portable.zip` / `-setup.exe` 本身也是安全的长期存档（它们不会被覆盖，除非再打
  一次同名版本），`builds\archive`里的内容本质上就是这些zip解压出来的，两者可以互相验证。

### 现在的状态
- `builds\archive\MPC-BE.1.9.3-BDMenu-P4.x64\`：纯净P4，和之前确认过的发布时原始状态一致。
- `builds\archive\MPC-BE.1.9.3-BDMenu-P5.x64\`：P5快照，含"片头→菜单不重建"、菜单进度条通用修复、
  毫秒级日志时间戳+导航位置快照诊断、96KB低缓冲区旁路（未被证明有效但也无害保留）、KARA窗口默认缩放
  v2迁移。已知问题（KARA延迟、纵横四海片头一闪而过、倩女幽魂/龙虎风云菜单卡一下）已写入注释和说明文件。
- `builds\local\`：和P5内容一致（因为P5就是从这里打包的），继续作为下一步开发的起点。
- `builds\stage_portable\`：现在只剩P5（打包过程的中转产物，内容和archive里的P5一样），**以后任何
  时候都不要依赖这个目录保留历史版本**，原因见上。
- 未推送GitHub（如果用户需要把P5作为正式发布版本公开，需要另外明确决定是否推送）。


## mpv式持续浅层超前——第一刀已实现并编译部署（范围：只补"图构建期无时间约束"这个缺口，未动KARA延迟/卡一下部分）（2026-12-06 00:0x）

### 这次改了什么、为什么选这一刀先做
上一轮设计里提到的完整方案有三块：①图构建期补上时间维度约束（直接对应纵横四海缺片头）②把现有
`BDNAV_MAXAHEAD`节流阀的目标值调小、去掉"离散攒放"的尖峰特征（对应KARA延迟和卡一下两个问题）③评估
是否能去掉`BDNAV_LOWBUFFER`旁路。这三块里，**①风险最低、最独立、最好验证**——它只在`delivered < 0`
（分离器还没开始上报播放进度）这个现有代码本来就没有任何时间维度约束的窗口里生效，和②③要调整的既有
`BDNAV_MAXAHEAD`/`BDNAV_LOWBUFFER`逻辑完全不重叠（互斥的if分支，一个生效时另一个必然不生效），不会
改变图建好之后的任何现有行为，所以今晚先把这一刀做完、可以独立验证，②③（需要反复调参、风险更高）
留给下一轮专门处理。

### 实现方式：用光盘自己的"现在几点"替代缺失的播放时钟
关键洞察：`CBDNavigator::NowPts()`（底层是`bdnav_tell_time()`）——也就是今晚"导航位置快照"诊断一直在
用的那个值——**从光盘打开的那一刻就可用，完全不需要播放图存在**，不像`delivered`（分离器解复用进度）
必须等图建好才有值。一张光盘正常播放时，它自己时间轴上走过的时间应该和真实挂钟时间大致同步（1倍速），
如果两者差距很大，说明导航跑得比正常播放快太多了——这和`BDNAV_MAXAHEAD`比较"已送达数据时间"和"播放
时钟"是同一个原理，只是换了一对"在图建好之前就能用"的时钟。

具体改动（`BDNavReader.h`/`BDNavReader.cpp`）：
1. `CBDNavStream`新增`m_dwSegmentStartTick`成员，在`Start()`里记下这个读取段开始的挂钟时刻。
2. 新增`BDNAV_PREGRAPH_MAXAHEAD_MS`（1.5秒）——故意比`BDNAV_MAXAHEAD`（2.5秒）小一些，参考mpv默认
   预读目标的量级：这个阶段还没有任何菜单/BD-J交互在发生，不需要像`BDNAV_MAXAHEAD`那样为"保证点击
   跟手"特意留一个更大的缓冲垫。
3. 在读取循环里，`delivered < 0`（没有播放时钟）且不是用户跳转触发的场景下，改为比较"光盘自己时间轴
   走到哪了"（`NowPts()`）和"这个读取段经过了多少挂钟时间"，超过1.5秒就暂停读取线程，直到两者差距
   缩小——不再是"只看读了多少字节"这一种粗糙的约束。
4. 加了限流诊断日志（`stream: pre-graph throttle ...`，预算200条），记录每次这个新节流实际生效的
   瞬间（光盘位置、挂钟时间、超前量），方便下次复测核对它是否真的在该管的时候管住了。

main已编译部署成功（0:01:02-0:02:30），dll未改、API版本未变，不需要重编dll。

### 为什么判断这一刀对BD-J启动阶段是安全的（推理，待验证）
BD-J盘启动时JVM/Xlet初始化要花数秒到25秒，这段时间`Start()`本身有专门的等待逻辑（`GetStartWaitMs()`）。
在这期间，如果光盘还没真正开始播放任何播放列表，`NowPts()`读到的值应该基本停留在0附近，而挂钟时间在
持续增长——按这次的公式（光盘位置减挂钟时间），这种情况下"超前量"会是负数或很小，新节流条件
（超前量>1.5秒）不会触发，等于这段时间里新逻辑完全不介入，不会额外拖慢BD-J启动。这是基于读代码推出
的预期行为，不是已经拿BD-J盘实测验证过——下次复测请把奥德赛或可怜的东西这类BD-J盘也测一下，确认BD-J
启动没有被这次改动拖慢。

### 待复测（这是一个独立可验证的改动，和之前任何一次读取节流调整不冲突）
1. **纵横四海**（本次改动的直接目标）：片头这次应该不再"一闪而过"，至少能完整看到开头约1.5秒的内容，
   如果光盘设计是读完片头正常进入菜单，理论上应该能看到更多甚至完整片头（取决于图构建这次具体耗时
   多少、以及节流放开后恢复读取的节奏）。
2. **其余所有盘回归**（倩女幽魂两部、巴黎探戈、KARA、龙虎风云、英雄本色、洛丽塔、十二怒汉、可怜的
   东西、夜班经理、奥德赛）：确认首次打开光盘的体验没有变差（比如片头/警告片段是否还能正常播完，BD-J
   盘启动是否还是原来的等待时长）。
3. 看日志里新增的`stream: pre-graph throttle`这行出现的次数和内容，确认它只在短片头类的盘上才会
   触发、长片头或正常片头的盘不会被误伤。

### 本轮未动的部分（下一轮继续，不是遗漏）
- `BDNAV_MAXAHEAD`目标值调小、去掉离散攒放特征（对应KARA延迟、倩女幽魂/龙虎风云菜单卡一下）：这部分
  需要反复调参+多轮全盘复测，风险和工作量都明显更高，刻意留到下一轮单独处理，不和今晚这个独立改动
  混在一起，方便出问题时能准确分辨是哪一刀的影响。
- `BDNAV_LOWBUFFER`旁路要不要去掉：同样留到下一轮，和上面这项一起评估。


## P5全盘回归结果 + 重要新发现：pre-graph节流为什么对纵横四海完全没生效 + 内部版本号为什么一直没变（2026-12-06 00:1x）

### 全盘回归结果汇总（用户今晚复测10张盘）
| 盘 | 结果 | 和预期是否一致 |
|---|---|---|
| 英雄本色 | 正常 | ✓ 一致（本轮未涉及） |
| 龙虎风云 | 刚进菜单卡一下 | ✓ 一致（这部分留到下一轮，预期不变） |
| 纵横四海 | 片头仍一闪而过 | ✗ **这次改动的目标没达到，已查到原因，见下** |
| 巴黎最后的探戈 | 第三段片头仍提前出现按钮 | ✓ 一致（HDMV无等待机制，已知限制，本轮未涉及） |
| KARA | 仍延迟 | ✓ 一致（MAXAHEAD调参留到下一轮，本轮未涉及） |
| 奥德赛 | 正常 | ✓ 一致（BD-J盘，确认本轮改动没有拖慢BD-J启动） |
| 可怜的东西 | 正常 | ✓ 一致（BD-J盘，同上） |
| 洛丽塔 | 正常 | ✓ 一致 |
| 十二怒汉 | 正常 | ✓ 一致 |
| 倩女幽魂 | 刚进菜单卡一下 | ✓ 一致（这部分留到下一轮，预期不变） |

**好消息**：本轮改动没有引入任何新的回归——所有"预期不变"的项目确实都没变化，两张BD-J盘（奥德赛、可怜
的东西）确认没有被新加的节流逻辑拖慢启动。**坏消息**：纵横四海这个本轮改动唯一的目标没有达到。

### 查日志确认：新加的"图构建期节流"这次一次都没有触发过，不是调小了阈值仍不够，是压根没生效
查了今晚全部9个会话的日志，新加的诊断行`stream: pre-graph throttle ...`**出现次数是0**——不是倩女幽魂/
龙虎风云/纵横四海各触发了几次但不够狠，是在任何一张盘的任何一次测试里都一次没触发过。继续深挖代码，
找到了真正原因：

**`MpegSplitter.cpp`里有一段专门的"格式探测扫描"逻辑**：播放器刚打开一个文件时，分离器需要往前扫描
最多6MB的数据来判断这是什么格式、有哪些音视频流（这是正常、必要的识别步骤，不是bug）。扫描期间，分离器
会调用`SetDetecting(TRUE)`，这个调用会把`CBDNavStream::m_bDetecting`设成true——而这个标志位正是今晚
新加的节流判断里`bWake`的一部分（`bWake = nav.IsSeekWake() || m_bDetecting`），判断条件写的是
`if (delivered < 0 && !bWake)`，**在检测扫描进行期间`bWake`恒为true，新节流代码的`if`分支压根不会
被进入**。

这个"检测时不设防"的设计本身是**既有的、合理的**——一直存在（代码注释写的是"splitter scans for
streams: no read-ahead limits"），之前管的是`BDNAV_MAXAHEAD`这个老节流阀，我这次新加的节流逻辑延用
了同一个`bWake`标志作为豁免条件，没有意识到纵横四海这个具体场景恰好完全发生在这段"检测扫描"的窗口
之内——而这段扫描本身允许一次性往前读最多6MB，远超这张盘片头clip的实际大小（约1.5MB），所以不管我把
`BDNAV_PREGRAPH_MAXAHEAD_MS`这个阈值调多小都没用，因为判断代码在这个场景下根本不会执行到。

### 为什么这次没当场改掉重试——这是一个需要更谨慎设计的新发现，不是简单调整
"检测扫描时不设防"这个设计是故意的：分离器在判断"这是什么格式、有几条音视频流"之前，确实需要能自由
读取一段数据，不能被节流卡住导致探测不出结果或探测出错误结果。如果简单粗暴地让新节流在检测期间也生效，
有两种可能的后果都需要谨慎评估：
- 如果探测所需的数据量恰好大于新节流允许的量，会导致分离器拿不到足够数据完成探测，可能引发"格式识别
  失败"或者"识别出错误的流"这类更严重的新问题（比"片头一闪而过"更糟）。
- 如果要把"检测扫描"和"正常读取"分开处理（检测期间豁免新节流、豁免老节流不变，但检测完成后立刻真正
  约束导航位置，而不是现在这种"检测时读多少就是多少，检测完也追不回来了"的情况），需要更细致地设计
  "检测扫描本身应该在技术上可以在哪个数据范围内完成"，不是今晚能草率决定的。

这是本轮排查里一个**新的、比之前认识更深一层的发现**：真正的空当不是"没有时间约束"这么简单，是"格式
检测扫描"这个本来就有自己独立豁免逻辑的既有机制，恰好覆盖了纵横四海这个场景的全部窗口。下一轮如果要
继续推进这个方向，需要先搞清楚这次"检测扫描"实际用掉了多少字节/多长时间（加诊断，不是猜），再决定要不要
、以及怎么安全地给这段"检测扫描"本身也加一层更智能的上限。

### 内部版本号为什么很久没变——找到机制性原因，不是哪里卡住了
查了版本号的生成逻辑：第四段数字（比如"1.9.3.45"里的45）来自`update_revision.cmd`脚本执行
`git describe --long`，本质是"**从上一个版本标签到当前git提交，一共有多少次提交**"，每次编译都会
重新跑这个脚本、重新问一次git，但**只有真的发生新的git提交，这个数字才会变**。

查了当前仓库状态（`revision.h`里记录的是上次计算结果）：`REV_NUM 45`对应的提交是`c9c7fc5`——这正是
**P4发布那次推送的提交**（12-02）。也就是说，从P4发布到现在（P5期间全部的改动：遥控器面板外观、
片头→菜单不重建、进度条通用修复、低缓冲区旁路、KARA窗口迁移、毫秒级日志诊断、导航位置快照、这次的
图构建期节流……），**没有任何一次被真正提交（commit）到本地git仓库**，全部改动只是写入了文件、编译
部署到`builds\local`，git层面仓库历史从12-02之后再没有新的提交产生。编译脚本每次重新问git要版本号，
git照实回答"还是45，自从c9c7fc5以来没有新提交"，这不是哪里卡住了或者脚本出bug，是**没有提交动作，
数字就不会动**，一直如实反映仓库当前的真实状态。

**以后怎么解决**：项目里现成的`push`代理命令（白名单里的那个）做的事情是"提交 + 推送到GitHub"一步
完成（`git_push.cmd`：对齐远程最新状态、把本地所有改动打成一个新提交、推送），**只要真正运行过一次
这个命令，这次提交就会立即计入git历史，下次编译时`git describe`数出来的数字就会变**（这一步是本地
的，不需要等推送成功——提交先于推送发生，哪怕推送因为网络问题失败，本地这次提交依旧存在、版本号依旧
会增加）。
今晚因为涉及大量来回调整、实验性改动（比如512KB门槛试了又撤回），一直没有执行过`push`命令，这是
为什么版本号一直停在45没变的直接原因——不是流程有问题，是这个节点一直没按下去。

如果你希望以后版本号能持续递增，需要的是"定期让这个`push`命令真正跑一次"（可以是每次测试阶段性成果
确认后、也可以是每次正式发布版本时），不需要额外改任何代码或脚本，机制已经是现成的，只是需要被触发。
今晚是否要现在补一次`push`把P5这一整段工作正式计入git历史（版本号会变成46，同时这次提交也会被推送
到GitHub），还是先维持现状、下次有明确阶段性成果时再一起提交，请你决定。


## 1）P5暂不推送，维持现状 2）纵横四海新增"检测扫描"耗用量诊断（已编译部署） 3）回答PotPlayer架构问题（2026-12-06 00:3x）

### 1. P5不推送——维持原样，未执行任何git操作
用户确认"问题多先不推了"。本轮没有执行`push`命令，git仓库状态维持不变（仍停在`c9c7fc5`/REV_NUM 45，
版本号不会变）。所有P5的改动仍然只存在于`builds\local`的编译产物和`builds\archive\MPC-BE.1.9.3-
BDMenu-P5.x64`的归档快照里，没有计入git历史，也没有推送到GitHub。

### 2. 纵横四海新增诊断：量化"格式检测扫描"这个之前没测过的黑箱环节
上一轮定位到：新加的"图构建期节流"完全没生效，是因为纵横四海这个场景恰好整体发生在`MpegSplitter.cpp`
里"格式检测扫描"这段**本来就刻意不设防**的窗口内（分离器需要自由读取数据才能判断流格式，设计本身没错，
但代码注释写的上限是"最多1秒或6MB"，没人实际测过纵横四海这个场景具体用了多少）。
本轮在这段扫描结束的地方加了一行纯日志（`MpegSplitter.cpp`，`m_pBDNavSource->SetDetecting(FALSE)`
之后）：记录这次扫描实际花了多少毫秒、扫了多少KB、是否成功识别（`found=1/0`）。这是回答"下一步到底
要不要管、怎么管"之前必须先有的真实数字——如果纵横四海这次扫描早早就识别成功、远没有用到1秒/6MB的
上限，说明"扫描本身"不是主要耗用窗口，问题出在扫描完成之后到图真正建好之间的某处；如果扫描确实用了
接近上限的时长/字节数，才说明需要专门针对"扫描阶段本身"设计节流。main已编译部署成功（0:27:59-0:29:28），
dll未改。

### 待复测
下次测纵横四海时，日志里会多一行`splitter: detect scan used ... ms, ... KB (found=...)`，把这个
数字和之前"graph open requested"/"MLS_LOADED"两条快照放在一起看，就能精确定位这15.6秒片头的"消失"
具体发生在哪个阶段（扫描中，还是扫描后到图建好之间）。

### 3. 回答：PotPlayer是不是第三套、能回避这些问题的架构？——查证后结论是：不能，PotPlayer和本项目是同一套架构
查了PotPlayer的技术背景（多个独立资料源互相印证）：
- **PotPlayer本身就是DirectShow播放器**——和MPC-BE、原始的KMPlayer一样，走的是Windows DirectShow
  这套"播放图"架构（分离器/解码器/渲染器都是可替换的DirectShow组件，互相协商连接）。它自带一套叫
  "PotPlayer Codec"的内置解码器（用FFmpeg内核），但这只是换了"图里装的是哪个解码器组件"，**没有换
  掉DirectShow这套图本身**。这意味着本项目这次反复诊断出的核心问题——"格式/音轨配置变化时，DirectShow
  要求整条图断开重新协商，这个过程本身就要耗时"——对PotPlayer来说是**同样存在**的架构级限制，不是
  MPC-BE独有的坑。
- **更关键的是：PotPlayer原生并不支持蓝光菜单导航**（这点有多个独立来源确认，包括用户社区的提问
  "PotPlayer怎么放蓝光菜单"得到的回答是"没听说PotPlayer支持蓝光菜单"）。换句话说，如果当初真的选择
  先改造PotPlayer，等于要在一个**同样是DirectShow架构、但连基础菜单支持都要从零做**的播放器上重新
  走一遍这个项目至今做过的全部工作（接入libbluray、实现HDMV/BD-J导航、处理图重建问题……），而且最终
  依然会撞上同一个DirectShow架构的天花板——这不是"选错了起点"，选MPC-BE（开源、已有现成编译工具链、
  同样是DirectShow但至少不用从零造轮子）在当时是合理的选择，PotPlayer不会是一条能绕开现在这些问题的
  捷径。
- 唯一真正**不是**DirectShow架构的是mpv（它自己的播放管线，不借助Windows的DirectShow），这也是为什么
  上一轮反复拿mpv做对比、而不是选第三方播放器里随便一个——mpv是目前已知的、唯一在架构层面摆脱了本项目
  这个核心限制的参照对象，继续沿着"参考mpv的读取节流策略"这条线走，仍然是当前已知最有希望的方向，
  PotPlayer不提供新的选项。


## 看了新日志：上一轮"格式检测扫描"假说被证据推翻，找到新的、证据更直接的候选原因，已加诊断（2026-12-06 00:3x~00:4x）

### 查日志发现：上一轮的解释是错的——"检测扫描"根本没有在片头消失的那个窗口里发生过
用户复测纵横四海后，查了新加的`splitter: detect scan ...`日志，结果和预期完全不同：**这次扫描是在
`MLS_LOADED`（图真正建好）之后约1.1秒才发生的**（00:32:57.549，而`MLS_LOADED`是00:32:56.456），
远远晚于片头真正消失的那个窗口（00:32:55.628"请求打开图" → 00:32:55.801导航已到菜单TITLE 0，中间
只有173毫秒）。上一轮认为的"格式检测扫描覆盖了片头消失窗口"这个判断，**被这次更细的时间线数据直接
推翻**——那次扫描扫的其实是菜单内容本身（4328KB，对应菜单的视频/音频格式识别），和片头消失完全无关。
这是诚实的更正：上一轮的结论错了，不是检测扫描的问题。

### 深挖代码找到一个证据更直接的候选原因：`m_SizeComplete`这个闸门之外的"总开关"
重新读`BDNavReader.cpp`的读取循环，发现一个之前没注意到的结构：**不管是老的字节闸门、老的时间闸门，
还是这次新加的"图构建期"时间闸门，全部三个都套在同一个外层条件`if (!m_SizeComplete ...)`里面**——
只要`m_SizeComplete`这个值不是0，这一整段（所有节流逻辑）**整体被跳过**，不只是某一个判断分支，是
从字节闸门开始全部不执行。
`m_SizeComplete`的含义是"有人在`Read()`里卡住，正在等缓冲区攒够一个特定大小的数据"——这通常发生在
图构建/格式探测早期，某个环节试图读一段数据做判断，但当时缓冲区还没攒够，于是设置这个值、让调用方
原地等待。如果在片头消失的这173毫秒窗口里，正好有这样一次`Read()`调用卡在等待状态，那么这段时间里
**所有节流（包括这次新加的）都会被整体绕开**，不是"条件判断错了"，是"根本没执行到"。

这能更好地解释观测到的现象：读到1.8MB都没有被任何闸门拦下来（字节闸门的上限是1MB，理应在读到1MB左右
就被拦住，但实际读穿了1.8MB才停）——如果是`m_SizeComplete`在作怪，这个"超限"就完全说得通：不是闸门
失效，是闸门整体没被执行。

### 已加诊断（纯日志，不改变任何行为），main已编译部署
在两个闸门检查之前，新增一行限流日志：只要检测到`m_SizeComplete`非零（有人在等数据），就记一行当前
的`m_SizeComplete`值和未读数据量（`stream: m_SizeComplete=... active ... all read-ahead throttles
skipped this iteration`）。main已编译部署成功（0:39:07-0:40:25），dll未改。

### 待复测
下次测纵横四海，如果这行新日志**确实出现在片头消失的那173毫秒窗口里**，就能直接坐实"是`m_SizeComplete`
这个总开关把所有节流都绕开了"这个新候选原因，下一步该往"为什么/是谁在这个时间点调用了会设置
`m_SizeComplete`的`Read()`"这个方向继续查（候选：图构建早期的媒体类型探测/pin连接协商阶段，在
真正的`MpegSplitter`格式检测扫描函数运行之前，可能还有另一层更早的探测）。如果这行日志**没有**出现在
那173毫秒窗口里，说明这个新假说也不对，需要再往别处找——不管哪种结果，这次都是用证据说话，不是继续猜。

### 诚实总结这几轮的排查节奏（给下次接手的提醒）
这是本项目这类"读取时序"问题第二次出现"理论上说得通、但证据一核对就被推翻"的情况（上一次是
`BDNAV_LOWBUFFER`512KB门槛，这次是"检测扫描"假说）。这类问题的时序环节多、互相嵌套，仅凭读代码推理
出的因果链，在没有逐条时间戳核对之前，可靠性不如看起来那么高——这次能较快纠正，是因为上一轮已经先
加好了毫秒级时间戳和导航位置快照这两个基础设施，这次新增的`m_SizeComplete`诊断也是同样思路（先让
下一次复测自己把证据摆出来，再决定下一步），不是本轮才开始这么做，是继续沿用这个已经被验证管用的
排查节奏。


## 看了新日志：`m_SizeComplete`假说被证实，而且找到了更深一层的真实机制（2026-12-06 00:4x）

### 证据：这次新日志确实摆满了片头消失的整个窗口，假说成立
新日志`stream: m_SizeComplete=... active ... all read-ahead throttles skipped this iteration`
从导航进入TITLE4（00:43:50.887）开始就持续出现，一路穿过TITLE5、TITLE0（菜单）、`menu plane: appears`
（00:43:51.027）、`event MENU 1`，一直到限流预算（200条）在00:43:55.884耗尽都还在继续出现——也就是说
**在片头消失的整个窗口里，`m_SizeComplete`这个总开关确实一直是"开"的，所有节流（老的、新的）整段
被跳过**，上一轮的新假说被证实。

### 但更深一层看，这揭示的不是"哪里漏了一个判断"，而是一个全新的、更根本的机制
`m_SizeComplete`不是导航线程自己设的，是**消费端**（DirectShow图里实际在拉数据的那个环节——分离器
的同步读取调用`Read()`）设的：每次有人调用`Read()`要一块现在还没攒够的数据，就把`m_SizeComplete`设成
"这次要凑够的目标位置"，一直等到读取线程把数据喂够才清零。这个设计本身是合理的：**如果消费端正卡着等
数据才能继续，这时候用节流去故意拖慢读取线程，只会让消费端等更久，没有任何好处**——节流阀原本设计的
使用场景是"消费端暂时不需要更多数据、读取线程自己在悠闲地往前攒"，不是这种场景。

**真正的问题是**：新日志显示的`m_SizeComplete`数值在这个窗口里**连续、密集地增长**（从约111万字节
一路涨到226万+字节，几乎每一条日志之间都在跳），说明图构建/预读阶段，消费端在**连续不断地发起一连串
大块阻塞式`Read()`调用**，一个接一个，中间完全没有"消费端暂时不需要数据"的间隙——这才是真正穿过整个
片头的推手，不是导航线程自己在瞎跑，是**消费端自己在用阻塞式读取把这段内容"拉"着冲过去的**，而且这个
拉取过程全程合法地绕开了所有节流（因为节流本来就不该在消费端卡着等数据时生效）。

### 这意味着什么：之前两轮的方向都没错，但都还没挖到最深的那一层
- 第一轮猜"检测扫描"——方向错了（已证伪，扫描发生在别的时间点）。
- 这一轮猜"m_SizeComplete把节流绕开了"——**方向对了，证据也坐实了**，但这还只是"为什么节流没生效"
  这一层的答案，还没回答"消费端为什么要在这个窗口里连续发起这么多块阻塞式读取"这个更根本的问题。
  答案大概率和之前"导航领先图构建"的架构性判断是一致的——DirectShow的图构建/preroll阶段本身需要
  预先填充一定的缓冲区才能开始播放，这个填充过程由消费端主动、密集地拉数据，不是被动等导航喂，这个
  拉取动作的"量"和"节奏"目前完全不受本项目任何代码控制，是DirectShow框架自己的preroll机制在驱动。

### 今晚先到这里，不继续动代码——这一步需要更谨慎的设计
现在已经精确定位到"是消费端的preroll阶段连续阻塞式读取导致节流被合法绕开"，但**怎么在不破坏preroll
本身（不能让消费端真的拿不到数据、不能引入死锁）的前提下，给这个过程也加上某种节奏控制**，是一个比
之前几次"加一行日志/调一个判断条件"都更深的架构问题，涉及`Read()`内部的阻塞等待循环本身，牵一发而动
全身，不是今晚（已经很晚）适合草率决定怎么改的事。建议先把这个新发现记录下来，下一轮专门评估设计方案
后再动手。

### 本轮未改任何代码，只是读日志、读代码确认了这个更深的机制


## 查手动解压的纯净P4真实测试日志：找到纵横四海崩溃的确切根因（不是拖入导致，是本盘自己的重建触发崩溃）+ 英雄本色"二次转盘动画"未能在日志里找到实锤（2026-12-06 01:2x）

### 背景：用户手动解压了一份真正纯净的P4到新路径，这份日志是关键证据
用户在`E:\AI\MPC-BE.1.9.3-BDMenu-P4.x64`（不是之前的`builds\archive`）手动解压了一份P4绿色版，解决了
之前"file not found"的问题（这份能正常用，之前archive文件夹的异常原因未查明，但既然有了一份能用的，
不再深究，不影响后续结论）。这份文件夹里的`bdnav.log`开头确认版本号是**1.9.3.44**（P4真实版本，不是
P5的.45），是这次排查最可靠的证据来源。

### 问题③（纵横四海闪退）—— 真相：不是"拖入导致"，是本盘自己的"片头→菜单"重建在P4里直接崩了播放器
查日志发现关键时间线：
- `01:14:46` 打开龙虎风云，正常使用菜单（鼠标悬停、点击都有记录）。
- `01:15:27` **"Navigation closed"**——龙虎风云的会话**正常、干净地关闭**了（不是崩溃关闭），紧接着
  程序重新打印版本横幅，说明这是一次**正常的"关闭再打开"**，不是"播放中直接拖入新盘"那种真的会跳过
  关闭步骤的操作。
- 同一秒`01:15:27`，纵横四海打开，走片头（TITLE4，15.6秒），日志记录到
  `event PLAYLIST 5 ... [format change -> rebuild graph: the graph has no audio]`——**这正是本项目
  反复诊断过的"片头(无声)→菜单(有声)需要重建"这个经典触发点**，紧接着`stream: end of graph segment`、
  `stream format changed -> rebuilding the playback graph`——**日志到这一行就彻底断了，没有任何后续**。
- 下一条记录是**3分钟后**（`01:18:11`），是程序重新启动时的崩溃锁检测：`previous session did not
  end normally -> menus disabled for: ...纵横四海...`，紧接着`navigation not used (disabled for
  this disc after a crash (delete bdnav_blocklist.txt to retry))`。

**结论**：纵横四海这次闪退，和"拖入播放"这个操作本身无关（上一个盘龙虎风云是正常关闭的，不是被强行
切换掉的）。真正的崩溃点精确命中了**这张盘自己的片头→菜单重建**——这正是P5"不重建"功能专门要解决的
那个场景，只是在这张盘上，P4原有的处理方式不是"卡顿4-5秒"，而是**直接把播放器崩掉**。这是一个有价值
的新证据：**同一个"重建"触发点，在不同盘上的严重程度不一样**——倩女幽魂/巴黎探戈/英雄本色这几张盘上
表现为"卡顿几秒"，纵横四海这张盘上表现为"直接崩溃"。这也从另一个角度印证了P5"不重建"方案的价值：对
纵横四海这张盘，不只是消除了卡顿，是**消除了一次确定性崩溃**。

用户猜测的"类似可怜的东西以前那次黑名单"机制完全正确：崩溃后`bdnav_blocklist.txt`确实被自动写入了
这张盘的路径，这是设计好的保护机制（上次没正常关闭，下次自动不走菜单、直接当普通视频播放，避免卡死
循环崩溃）。如果想让这张盘恢复走菜单，删除这个文件夹里的`bdnav_blocklist.txt`即可（这正是程序界面
里提示文字写的那句话）。

### 问题②（英雄本色"片头放完后二次转盘动画一闪而过"）—— 查了日志，没能找到这个现象的直接证据，怀疑是光盘自己菜单内容的效果
查了这次测试里英雄本色的两个完整会话（`01:13:16`、`01:14:02`），**我们自己写的那个"转光盘"加载动画**
（`player: loading cover shown (BD-J boot)` / `player: loading cover hidden (graph ready to
present)`）在两个会话里都只出现了一次"显示"和一次"隐藏"，中间**没有第二次"显示"**——这和代码逐行核对
的结果一致：这个动画的触发点只有一处（`CMainFrame::OpenBDNav`首次打开光盘那一刻），播放图重建
（`BDNavRebuild`）那条路径压根不会再碰到它，这段代码在P4和现在的P5/开发中代码里结构相同，不是P4特有
的旧bug被P5意外带没了。
而且英雄本色这张盘的"片头→主菜单"这一步，日志显示`menu plane: appears, shown immediately (...
rebuild pending 0 ...)`——**这一步本身在P4里就没有触发重建**（和纵横四海不同，这张盘的片头→菜单
路径本来就是直接进入，不需要重建；唯一的重建发生在后面"菜单→正片"这一步，这个之前已经确认过"用户
反馈无感"）。
**诚实的结论**：按这次实际日志看，用户描述的"二次转盘动画"现象，没能在我们自己代码的日志痕迹里找到
对应证据。较可能的解释是：**这是光盘自己的BD-J菜单内容自带的转场/加载动画**（不少BD-J菜单的片头→
主菜单之间会自己安排一段短暂的过渡动画，这是光盘制作方自己做的内容，不是播放器的行为），和P5有没有
"不重建"功能无关——P5里"看不到"可能只是因为这次复测没有刚好留意到，也可能是因为不重建后时序变了、
这段光盘自带动画被跳过或者衔接更紧凑看不出来。这不是能从代码角度坐实或排除的问题，如果用户想继续深挖，
需要下次复测时留意这个动画具体在什么事件前后出现（比如是不是卡在固定的某个时间点），现有日志帮不上
更多忙了。

### 本轮未改任何代码，纯粹读取已有日志得出结论


## 读取并独立核验其他agent的v3报告：确认P-2不可用，P-1是唯一方向；对P-1做工作量/风险评估（2026-12-06 18:1x，纯分析，未写代码）

### 先说清楚我做了什么——不是直接采信报告结论，是逐条拿原始数据重新核对了一遍
用户让我参考`E:\AI\2026-12-06-16-53-46\纵横四海片头快进_验证报告.md`（这是另一个agent接手同一个问题后
写的只读分析报告，v3版，18:0x更新）。我没有直接采信，而是对报告里每一条关键证据都重新查了一遍原始
`bdnav.log`和项目源码，独立验证：

1. **"片头帧被加速播放、不是被跳过"**——查`stall check`那几行原始日志：53.202s时`frames drawn`是13，
   55.784s涨到427，2.582秒内涨了414帧，和片头15.6秒@24fps（374帧）+后续1秒片段（24帧）≈398帧基本吻合，
   414帧/2.582秒≈160fps≈6.7倍速。**核实无误**。
2. **"播放时钟84毫秒内从1.367秒跳到17.053秒"**——查`read-ahead throttle engaged/released`那两行原始
   日志，`video`（已送达数据时间）在跳变前后都是19.042秒、完全不变；`stream`（播放时钟）从1.367秒跳到
   17.053秒。**核实无误**，这确实是playback clock前跳，不是delivered回退。
3. **"纵横四海这张盘在这次会话里没有占位音频pin（NO_AUDIO_PID/fffe），激活的是真实音频pin 0x1100
   （=4352十进制）"**——我查了00:43会话的音频枚举日志，只有两条`Audio - Dolby Digital ... (1100)`，
   没有`(fffe)`；进一步在全部`bdnav.log`历史里搜索`(fffe)`，一共7次命中，**全部**属于倩女幽魂/龙虎
   风云的会话，纵横四海这次会话**一次都没有**。**核实无误**。
4. **"`AddPlaceholderAudioStream()`的创建条件`m_streams[audio].empty()`对这张盘从未成立"**——查日志
   确认该会话最开始（还没进片头）的`event PLAYITEM 0 clip 00007`就已经带着真实AC3（`1100=AC3`），说明
   这张盘的音频流列表从一开始就不是空的，创建占位pin的条件从未触发。**核实无误**。
5. **`BDNavClipChange()`源码里有一段注释，记录了"曾经尝试在片头重新挂占位pin，在倩女幽魂上试过并导致
   失败"**——我直接读了这段源码，注释原文确认了这一点（"a re-added placeholder keeps the same PID as
   the real new audio PID detection ... the switch attempt fails ... confirmed in bdnav.log on 倩女
   幽魂"）。**核实无误**。
6. **"音频轨道4352在片头窗口里的完整时间线只有3条记录：clip 2→0.000s，clip 7→16.625s（跳变点），
   clip 10→17.667s，中间15.633秒完全没有这条轨道的任何数据包"**——我直接查了原始日志里全部
   `track 4352`的记录，确认正是这3条，中间确实是空的。**核实无误**。

**结论：这份报告的全部关键证据链经得起独立核验，P-2（启用现有占位pin机制）对纵横四海这张盘确实不适用
——根本原因是这张盘压根没有走占位pin那条路径，它从头到尾用的都是真实的音频pin，问题是这个真实pin在
片头窗口里"断供"了15.633秒。P-1（往真实音频轨道4352的时间线里，在这15.633秒的空窗期内插入静音采样）
是唯一剩下的候选方向。**

### 对P-1做工作量和风险评估（这是本轮新增的，报告本身明确说"不在本轮只读分析范围内"）
读了`BaseSplitter.cpp`里统一处理所有pin（音频/视频/字幕）时间戳的核心函数
`CBaseSplitterFilter::BDNavTimePacket()`（这是整个"按clip边界续接时间轴"机制的唯一入口，所有轨道
共用同一套"epoch offset"逻辑），以及`AddPlaceholderAudioStream()`的完整注释——这段注释原话写着
"占位pin从来没有被真正喂过数据"（"The pin is never fed any data"）。**这意味着项目里从来没有实现过
"生成一段真实的静音音频数据并喂给已连接的解码器/渲染器"这件事，P-1不是复用现成机制、调一个参数，是要
从零建一块新能力**。具体要做的事：

1. **生成格式完全匹配的静音AC3压缩帧**：这张盘的真实音频是Dolby Digital 5.1、48kHz、640kbit/s，静音
   填充帧必须是这个精确格式的合法AC3比特流（不能是随意字节，解码器会校验帧头），每帧对应1536个采样点
   （48kHz下约32毫秒）。可以离线用ffmpeg生成一帧静音AC3、把字节数组内嵌进代码里反复使用，这部分不难，
   但之前项目里从未做过类似的事，是新工作量。
2. **在分离器的解复用循环里识别这个场景**：探测到"当前clip的clip info本身声明没有音频流，但有一个
   真实（非占位）音频pin已经连接在图上"这个组合条件时，不是等真实数据，而是主动合成一串静音AC3帧，
   时间戳从片头clip开始（1.042秒）连续推进到片头结束（16.625秒），喂给这个已连接的真实音频pin。
3. **这些合成帧必须走和真实数据完全一样的`BDNavTimePacket()`时间戳续接路径**，否则会和视频轨道的
   epoch offset不同步，引入新的音画不同步问题。
4. **末尾对齐问题**：片头实际时长未必是AC3帧长度（32毫秒）的整数倍，需要决定最后一帧怎么收尾（截断/
   补齐），这个细节如果处理不好，可能在片头结束、真实音频数据开始的那一刻产生一次可闻的咔哒声或短暂
   静音/重叠。

**风险**：
- 这是所有光盘共用的核心时间戳续接路径（`BDNavTimePacket`），改动面和之前任何一次"调一个节流常量"不是
  一个量级，必须完整回归全部测试盘（倩女幽魂两部/巴黎探戈/KARA/龙虎风云/英雄本色/洛丽塔/十二怒汉/
  可怜的东西/夜班经理/奥德赛/纵横四海），不能只测纵横四海。
- 合成帧格式必须和解码器/渲染器当前运行的真实格式精确匹配，这正是之前"占位pin"方案在倩女幽魂上失败
  的同一类坑（格式不匹配→解码器拒绝→回退整图重建）——这次格式理论上是已知的（因为片头前后用的是
  同一个真实pin，没有格式切换），风险比占位pin那次低，但"理论上应该没问题"在这个项目历史上已经出过
  至少两次偏差（512KB门槛、检测扫描假说），不能免检。
- 触发条件的精确范围定义很关键：必须只在"clip info声明无音频 + 已有同类型真实音频pin连接"这个精确
  组合下生效，不能误伤倩女幽魂/龙虎风云那种走占位pin路径的场景，也不能误伤正常的音频格式切换场景。

**工作量估计：乐观2天，保守4天**——比上一轮"mpv式持续浅层超前"方案（3-5天）略小，因为这次改动范围
更聚焦（只动时间戳续接和解复用循环这一段，不用重新设计整个读取节流体系），但仍然不是一次性的小补丁，
需要新写一块从未存在过的"合成静音压缩帧"能力，且要走一遍完整回归测试。

### 本轮未写任何代码，仅做独立核验+新方案的工作量/风险评估


---

## 2026-12-08 21:35 评估隔离分支 D-10 修复 + 实施 D-9 / D-11（隔离工作区 E:\AI\2026-12-06-16-53-46\work）

- **D-10（seek 冻结/音画不同步/切轨后冻结）**：另一 agent 20:15 版本按"NewSegment 清零 → OffsetAudioClock(+T) → 时钟 2T → 单调钳制冻结"机制修复（`MpcAudioRenderer::NewSegment()` 在 IsSlave() 时以当前时钟重基准 + 首包采纳锚点）。核对源码与 20:04 会话日志：11 次锚点缺口全 +0.000 s，Slave offset_before 全 0，用户实测通过。评估：修复正确、范围最小；残留 1.2 s 视频 pin 阻塞（state 2）为既有现象。
- **D-9（可怜 searchlight 末尾顿音）**：根因是 MPC Audio Renderer 在输入格式 DTS-HDMA 5.1 → LPCM 2.0 时重建 WASAPI 音频客户端（日志 UnSlave→Slave 260 ms，正好在 26.228 s 边界）。共享模式输出=设备混音格式，不变则无需重建。修复：`CheckAudioClient()` 输出不变时保留客户端，只换混音器输入。这样默认 MPC Audio Renderer 下 D-3（倩女/龙虎）与 D-9 都不再需要靠切换渲染器二选一。
- **D-11（可怜进度条/章节标记点击后消失数秒）**：P5（12-05）合并 GetTitlePos BD-J 规则引入的回归——正片 00800 是 BD-J 标题，盘在每次跳转后画约 5 s 自带时间轴 OSD，被当成菜单。修复：本 playlist 进度条已确立（连续显示 30 s 或用户用进度条跳转过）时，OSD 不再隐藏进度条。
- 编译 21:33:41，MD5 e8ab0472…，未推送，主项目 builds\local 未改动。


---

## [外部 agent 记录] 2026-12-09 20:45 D-12 手动切音轨 320 ms 空洞修复（主会话 agent 改动本工作区）

**根因**：蓝光两条音轨的复用超前量不同。日志统计 seek 后同一字节位置的"首个视频 PTS − 首个音频 PTS"：0x1100 中位 0.80 s（68 次），0x1101 中位 0.53 s（7 次）→ 同一位置 0x1101 的 PTS 比 0x1100 超前约 0.27 s。旧实现在 `Enable()` 里按**字节位置**立刻 `RenameOutputPin`，旧轨止于 P、新轨从 P+0.27 s 起，再加首帧对齐约 32 ms → 渲染器 `format gap +320 ms` 补静音。反方向切换（新轨滞后）会变成重叠 → 时钟回拨 → 画面短停。
**修复**（`MpegSplitter.h/.cpp`，备份 `work\backup_20261209_D12_audioswitch\`）：音频实时切换改为**按时间戳延迟执行**。`Enable()` 只调用 `BDNavRequestAudioSwitch()` 记录请求；解复用线程在 `DeliverPacket()` 入口经 `BDNavAudioSwitchPacket()`：提前解析并缓存新轨；新轨超前 → 旧轨继续送到新轨首包时间再切；新轨滞后 → 旧轨停、新轨丢到旧轨末包之后再切。保护：跨片段、3 s 超时、队列 512 上限、seek/盘内跳转/片段切换前强制执行；`Info()` 在待切期间报告目标轨已选中（防播放器与光盘来回同步）；切换时清掉旧轨残留半包。
**编译**：20:45:02 build_ok deployed=verified，MD5 `0515c112d46fbaf30ad7b250de9d698f`，0 error。
**验证日志**：`splitter: audio switch XXXX -> YYYY requested` / `... applied (原因) ...(new +N ms after old)`；渲染器 `format gap at kept change` 应从 +320 ms 降到几十 ms 以内。
