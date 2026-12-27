# MPC-BE BDMenu

**Blu-ray Disc menu edition of MPC-BE 1.9.3**

![License](https://img.shields.io/badge/license-GPL--3.0-blue)
![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011%20x64-lightgrey)
![Version](https://img.shields.io/badge/version-v1.0.0-green)

[中文](README.md) | **English**

> For playback of discs and images you legally own. This project ships no disc content, keys, or decryption components.

---

## 1. Overview

A fork of [MPC-BE](https://github.com/Aleksoid1978/MPC-BE) 1.9.3 adding full Blu-ray Disc navigation for ISO images, BDMV folders and `index.bdmv`: a disc plays the way it was authored — intro, warnings, menus, feature — with the disc's own menus composited over the video, operable by mouse and keyboard. Both HDMV and BD-J (Java) menus are supported; DVD menus keep MPC-BE's native navigation. All other formats (MKV, MP4, …) behave exactly as upstream MPC-BE.

---

## 2. Features

**Blu-ray menus**
- HDMV: libbluray-driven navigation, menu graphics composited over the picture; mouse hover/click or arrow keys + Enter.
- BD-J: bundled Java 17 runtime (`bdj\`), no system Java install or system changes needed; ARGB overlay, still-frame repaint, BD-J mouse and pop-up menus, number keys and red/green/yellow/blue colour keys.
- The disc's own resume bookmarks work; bookmarks and BD-J settings are stored in `bdj_storage` under the data directory.
- Menus, intros and features keep their own playlists and chapter structure; chapter marks are shown on the seek bar.

**Remote panel and loading animation**
- Optional floating remote panel for BD-J discs (round button in the status bar): arrows, Enter, pop-up/top menu, colour keys; appears on mouse movement, auto-hides after 3 s of inactivity; draggable, resettable, closable.
- A loading animation (spinning disc, chassis, disc title) is shown when a BD-J disc is opened, until the disc's Java application finishes initialising.
- Pressing a disc key (Enter, pop-up menu, top menu, …) while paused resumes playback automatically, as on a hardware player.

**Playback experience**
- **No graph rebuild** for the silent-intro → menu transition and for live audio/subtitle switching; the DirectShow graph is rebuilt only on a genuine codec incompatibility (e.g. H.264 menu ↔ HEVC feature).
- **Timestamp-based track switching**: a live track switch is deferred to a safe point and applied at a timestamp — no switching gap, no crash, no long silence from a seek right after a switch.
- **Read-ahead throttle**: the reader stays only about 2.5 s ahead of playback, so menus react promptly and warnings/intros play in full.
- **Two-way audio/subtitle sync** between the disc menu and the player.
- **Chapters**: during Blu-ray feature playback (menu not shown, keys not captured by the disc), ←/→ go to the previous/next chapter, falling back to 5-second seek when the title has no chapters; PgUp/PgDn always go to the previous/next chapter; regular files (MKV/MP4, …) keep ←/→ as 5-second seek.
- **Seek bar and chapter marks**: shows the duration and position of the current playlist, clickable and draggable; the disc's own transient timeline overlay no longer hides it; hidden while a menu is on screen.
- **Window transition**: the window is pre-sized to 16:9 when a disc opens, so a format-triggered rebuild no longer flashes a shrunken window or a leftover cover.
- **HDR**: the portable build bundles MPC Video Renderer (`Filters\MpcVideoRenderer64.ax`) and loads it even when unregistered, so a fresh install outputs HDR by default.

**Fallback and reliability**
- Falls back to plain MPC-BE feature playback (no menus) when: the disc is encrypted, has no menu, libbluray cannot open it, a BD-J disc lacks the `bdj` folder or Java fails to start, the navigation graph fails to build, or reading fails within 20 s of playback start.
- Crash protection: a disc that previously made the player exit abnormally plays the plain way afterwards; delete `bdnav_blocklist.txt` in the data directory to re-enable its menus.
- Logging: `bdnav.log` is always on, rotates at 5 MB and keeps up to 3 generations; create an empty `bdnav_debug.txt` in the data directory to enable verbose debug logging.

**Portable and installer**
- Portable (`*-portable.zip`): unzip and run; settings go to `mpc-be64.ini` next to the executable, the registry is not touched; ships `bdj\` (Java 17 + libbluray jars) and `Filters\MpcVideoRenderer64.ax`.
- Installer (`*-setup.exe`): an Inno Setup package sharing the same AppId and install directory as upstream MPC-BE x64, can upgrade it in place; installs `bdnav.dll`, `bdj\`, `BDMenu-README.txt`.
- Asset naming: `MPC-BE-BDMenu-v<version>-windows-x64-portable.zip` and `...-setup.exe`; versioning starts at `v1.0.0`.

---

## 3. Screenshots

| Screenshot | Caption |
|---|---|
| ![HDMV menu](docs/images/hdmv-menu-last-tango.png) | HDMV menu (*Last Tango in Paris*): disc-drawn video background and buttons; mouse hover or arrow keys to select. |
| ![BD-J loading](docs/images/bdj-loading-poor-things.png) | BD-J loading animation (*Poor Things*): shown while the disc's Java application initialises, then hands over to the disc's own screen automatically. |
| ![BD-J menu + remote](docs/images/bdj-menu-remote-poor-things.png) | BD-J main menu + remote panel (*Poor Things*): the disc's own resume-bookmark dialog in the centre, the player's remote panel at the top. |
| ![BD-J menu + remote](docs/images/bdj-menu-remote-odyssey.png) | BD-J main menu (*The Odyssey*): disc buttons over a moving background, remote panel at the top; BD-J menus are usually remote-only and do not support mouse hover. |
| ![BD-J chapters](docs/images/bdj-chapters-odyssey.png) | BD-J chapters page (*The Odyssey*): thumbnails grouped by range; navigate with arrow keys and confirm with Enter. |
| ![BD-J audio setup](docs/images/bdj-setup-audio-odyssey.png) | BD-J setup → audio page (*The Odyssey*): track selection syncs both ways between the disc menu and the player. |
| ![BD-J pop-up menu](docs/images/bdj-popup-menu-odyssey.png) | Pop-up menu (*The Odyssey*, Ctrl+M): the video shrinks to the upper-left corner while the disc's pop-up graphics are shown over it. |

---

## 4. Download and Installation

Download the latest release from the [Releases](https://github.com/yoonelAI/MPC-BE/releases) page.

| Asset | Description |
|---|---|
| `MPC-BE-BDMenu-v1.0.0-windows-x64-portable.zip` | Portable — unzip anywhere and run `mpc-be64.exe`. |
| `MPC-BE-BDMenu-v1.0.0-windows-x64-setup.exe` | Installer — shares the AppId of upstream MPC-BE x64; installs over or upgrades it. |

**System requirements**: Windows 10 or 11, 64-bit (x64); an SSE2-capable CPU; a GPU supporting DirectX 9.0c (PS 3.0). BD-J discs need the bundled `bdj\` folder (included in both packages).

---

## 5. Quick Start

| Action | Input | Notes |
|---|---|---|
| Move selection | Arrow keys, mouse hover | HDMV menus highlight on hover |
| Confirm | Enter, left click | BD-J menus usually need arrows + Enter |
| Number keys | 0–9 | Passed to the disc |
| Colour keys | F1–F4 | Red/green/yellow/blue, same as a remote |
| Pop-up menu | Ctrl+M | Falls back to the top menu if the disc has none |
| Top menu | Home | Also via right-click → Navigation → Title/Root menu |
| Prev/next chapter | PgUp/PgDn; ←/→ during a Blu-ray feature | ←/→ stays 5-second seek in regular files |
| Remote panel | Round button in the status bar | BD-J discs only |
| Disc key while paused | Enter, Ctrl+M, Home | Resumes playback automatically |

Right-click → Navigation → Chapters jumps directly to a chapter; the seek bar is clickable and draggable; the `AUD`/`SUB` buttons switch audio/subtitles in sync with the disc.

---

## 6. Default Setting Changes

This fork changes only the defaults below, applied once through the `BDMenuDefaults` migration; later manual changes by the user are never overwritten.

| Item | Default | Reason |
|---|---|---|
| View → Info bar | Off | Keeps the picture clean |
| Options → Player → Interface → Show chapter marks | On | Chapter marks on the seek bar |
| Play → Audio renderer | MPC Audio Renderer | Switching back to DirectSound reintroduces menu stutter |
| Left/right arrows (Blu-ray feature only) | Prev/next chapter | Active during navigation playback only; no global key rebinding |
| Video renderer (portable) | MPC Video Renderer (bundled) | Loaded even when unregistered, keeping HDR |
| Settings storage (portable) | `mpc-be64.ini` beside the executable | No registry writes |

---

## 7. Technical Design

This section is a summary only; full design notes, measurements and defect records are in [`docs/BDMENU_HANDOVER.md`](docs/BDMENU_HANDOVER.md) and [`docs/P1阶段总结与遗留问题分析.md`](docs/P1阶段总结与遗留问题分析.md).

**Architecture**: `CBDNavigator` owns the libbluray session, which survives playback-graph rebuilds; `BDNavReader` is a virtual BD-TS source filter feeding `MpegSplitter` together with clip information; `BDMenuSubPic` composites HDMV/BD-J graphics; `FGManager` and `MainFrm` handle graph construction, fallback and input routing in navigation mode; `bdnav.dll` wraps libbluray and the BD-J runtime (bundled Temurin 17 + libbluray j2se/awt jars).

**Keeping the graph alive**:
- Silent fill: when an intro has no audio track but the menu does, silent packets in the real audio format bridge the gap, avoiding a rebuild just to add an audio connection; the real audio type is restored on seek/disc jump.
- Soft switching: when a clip or track change can use the existing pins, the graph is left alone and only the stream/decoder input is switched; clip boundaries use `max(video end, audio end)`, and the switcher skips flushing when the input is unchanged.
- Media type surviving a flush: a format change travels with a packet; if that packet is discarded by a flush, the change is re-armed on the next packet so the decoder never decodes new data with the old format.
- Timestamp-based switching: a live track-switch request is applied later in the demux loop — if the new track leads, the old track keeps playing until the new track's first packet time; if it lags, the old track stops and the new track is dropped until it catches up. No gap, no overlap, no use-after-free.
- Read-ahead throttle: read-ahead is bounded to about 2.5 s of media time, so navigation never runs far enough ahead to skip an intro or reveal menu buttons early.

**Clock, timestamps and window**:
- `MpcAudioRenderer::NewSegment()` re-bases on the running clock in slave mode and lets the first packet adopt its own timestamp, fixing the post-seek freeze caused by a polluted audio clock; a clock watchdog covers a clock that fails to advance after a seek. Both are enabled only in navigation mode.
- The silent-fill state is reset on the `BDNavResync()` path; BD-J still-menu reads can be aborted from outside (`AbortRead`), so closing the player no longer hangs.
- The window is pre-sized to 16:9 when a disc opens; the view is painted black and the loading logo suppressed before a rebuild, so no shrunken window or leftover cover flashes.
- Diagnostics: `bdnav.log` rotates at 5 MB with 3 generations; key events (format changes, underruns, queue depth, switches, window events, …) use stable fields for troubleshooting.

---

## 8. Compatibility and Known Issues

- Tested on a range of HDMV, BD-J and UHD discs, covering intro→menu format changes, multi-part silent intros, long looping menu backgrounds, BD-J resume bookmarks, and chapter/setup pages.
- When the menu, intro and feature use different codecs (e.g. an H.264 menu with a 4K HEVC feature), the switch still holds the last frame for about 1–2 s. A full fix needs a no-rebuild H.264↔HEVC path, which is planned — see `docs/P7_VIDEO_INBAND_SWITCH_PLAN.md`.
- The BD-J pop-up's "shrink video window" effect is not supported; the video stays full-screen beneath the menu graphics.
- In the portable build, MPC Video Renderer's own property page may not open while it is unregistered; playback and HDR are unaffected.
- Testing covers a limited set of discs; unusual discs or menu scripts may still misbehave — please report issues with `bdnav.log` attached.
- This project only handles navigation and playback integration and includes no decryption components; encrypted discs must be decrypted or mounted by the system or third-party tools first.

---

## 9. Fallback, Data and Logs

- Data directory: the player's own folder for the portable build; `%LOCALAPPDATA%\MPC-BE-BDMenu` for the installer build.
- Contains `bdnav.log` / `bdnav.old.log` (logs), `bdj_storage\` (BD-J bookmarks and settings), and `bdnav_blocklist.txt` (crash-protection list).
- Full rollback: delete or rename `bdnav.dll` and the player behaves exactly like upstream MPC-BE.

---

## 10. Building and Documentation

- Source branch: `bdmenu-qw` (this branch), based on upstream MPC-BE 1.9.3.
- Build: `repo\build.bat` (MSVC 2022); `bdnav.dll` via `tools\build_bdnav.cmd`; release packaging via `tools\make_release.cmd` (Inno Setup 6).
- Documentation: `docs\BDMENU_HANDOVER.md` (full development record), `docs\P1阶段总结与遗留问题分析.md` (defect records and measurements), `docs\worklog\` (work logs), `docs\RELEASE_NOTES_v1.0.0.md` (release notes).

---

## 11. Third-party Components and Licenses

This project is released under the **GNU GPL v3** (see `LICENSE.txt`). Open-source components used in the packages or source tree keep their upstream licenses:

| Component | Purpose | License | Upstream |
|---|---|---|---|
| MPC-BE 1.9.3 | Player base | GPL-3.0 | https://github.com/Aleksoid1978/MPC-BE |
| libbluray 1.5.1 | Blu-ray navigation & BD-J bridge | LGPL-2.1-or-later | https://code.videolan.org/videolan/libbluray |
| libudfread | UDF image reading | LGPL-2.1-or-later | https://code.videolan.org/videolan/libudfread |
| Eclipse Temurin 17 (OpenJDK) | BD-J runtime | GPL-2.0 with Classpath Exception | https://adoptium.net |
| FFmpeg | Decoding | GPL, as configured upstream | https://ffmpeg.org |
| MPC Video Renderer | Video rendering (bundled in portable) | GPL-3.0 | https://github.com/Aleksoid1978/VideoRenderer |
| Inno Setup 6 | Installer builder (build-time only) | Inno Setup License | https://jrsoftware.org/isinfo.php |

Remaining third-party code and translations shipped with upstream MPC-BE are listed in `docs\README.md` and `Authors.txt`. The Blu-ray navigation design was informed by mpv (https://github.com/mpv-player/mpv, GPL-2.0-or-later / LGPL-2.1-or-later); no mpv code was copied.

---

## 12. Credits and Links

- Thanks to [MPC-BE](https://github.com/Aleksoid1978/MPC-BE) (Aleksoid1978 and contributors) for the player base, to [libbluray](https://code.videolan.org/videolan/libbluray) (VideoLAN) for the Blu-ray navigation library, and to the [mpv](https://github.com/mpv-player/mpv) community for its public Blu-ray navigation practice.
- Project home: https://github.com/yoonelAI/MPC-BE (branch `bdmenu-qw`)
- Issue reports: please attach `bdnav.log` (and `bdnav.old.log`) with the disc title and a description of the problem.
