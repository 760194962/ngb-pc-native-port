《忍者龙剑传 黑之章》（含飓风版中文汉化 vb-zh-x2.1）与《忍者龙剑传》（2004）的非官方 Windows 原生移植。**2.3.1.2**。

## 2.3.1.2：「固定游戏时钟」开关回到启动器，几处稳妥性修正

### 先看这里：这次更新对你有什么影响

| 你的情况 | 更新后 |
|---|---|
| 想要以前的「固定游戏时钟」开关 | 回到「开始游戏」页了，可以直接开关 |
| 以前在 `black.ini` 里手动设了 `timer_vblank` | 保持你的设置，启动器不会再改它 |
| 其他玩家 | 画面、速度、声音和存档都不变 |

### 12 月 7 日重新打包

发布当天换过一次包（版本号仍是 2.3.1.2，以 SHA-256 区分；早先下载的包可以照常用，不必换）。新包多了两处，玩法和画面不变：

- 联网登录被 Insignia 拒绝时，日志 `black.log` 记下错误码（只有数字和名称，不记账号）。例如 `Kerberos error 12` 反复出现、
  游戏说无法连接：这个 Xbox Live 账号多半已在别的主机上恢复过，这台电脑上的那份不再被接受。
- 游戏启动硬盘上标题更新里的程序时，按光盘上的同名程序处理，不再退回仪表盘（忍龙里会不会走到没查）。
- 测试：排行榜登录 Insignia 正常；性能（集显 Iris Xe，前后两个包交替各 2 次）黑之章开场演示游戏速度 93.50% 对 93.45%，平均帧时间 4.43 对 4.47 ms；2004 开场 99.85% 对 99.95%，2.29 对 2.33 ms。

### 改了什么

1. **「固定游戏时钟」开关加回来了**（玩家要求）：在「开始游戏」页，开始按钮下方。游戏时钟固定为主机的 59.94 Hz，不对准屏幕刷新。
   - **建议关**：2.3 起游戏时钟从不等待屏幕，60 / 120 / 240 Hz 屏对准刷新时画面最匀；对不准的情况（G-SYNC / FreeSync、读不到刷新时间、
     75 Hz 这类刷新率）会自动改用固定 59.94 Hz。
   - **开着**：60 Hz 屏约每 17 秒多显示一帧。画面或速度不对劲时可以打开来排查，也可以按自己的喜好一直开着。两种设置下游戏速度都是主机的速度。
   - 2.3.1 升级时那次“自动改回关闭”不再做。
2. **几处稳妥性修正**：来自同一套加载器上做《生死格斗》时发现的问题。忍龙的测试里都没有遇到，属于预防：
   - 顶点程序配固定管线像素时，贴图坐标按硬件的做法除以 w。只影响 w 可能不是 1 的输出，其他画法的着色器一字不变，不需要重新编译。
   - 光盘文件总是以共享方式打开：杀毒软件等程序正在读游戏文件时也能打开。
   - 一个程序启动另一个程序（附带的小游戏、仪表盘）时，如果日志文件夹写不进，改用系统的临时文件夹。
   - 主机时区改为电脑当前的时区（以前一直是 UTC）。游戏如果显示日期时间，会按你的时区；忍龙里哪些画面会显示时间没有逐一查。
   - 三维贴图可以上传和采样（以前绑定了也读不到）。
   - 暂停另一个线程时，如果它正停在 Windows 的锁里，就放开重试，避免卡死。忍龙只让线程暂停自己，所以行为不变。
   - 对 64 MB 连续内存的可读检查不再每次询问 Windows。

### 测试

- 性能（集显 Iris Xe，空缓存，2.3.1.1 和 2.3.1.2 交替各 2 次）：黑之章开场演示 160 秒，游戏速度 93.70% 对 93.70%，平均帧时间 4.33 对 4.31 ms；
  2004 开场约 34 秒，游戏速度 100% 对 100%，平均帧时间 2.30 对 2.24 ms。
- 完整记录内核调用各跑 50 秒：黑之章和 2004 的线程暂停（各约 2300 次）全部是线程暂停自己，新的检查不会介入。
- 启动器：「开始游戏」页的开关卡片中文、英文都放得下（截图检查）。
- 冒烟测试（发布包本身，集显）：黑之章、2004 更新版、2004 光盘版各跑 40 秒，无错误。
- 发布包：Windows Defender 扫描四个程序，无威胁；文件列表和 2.3.1.1 相同。
- **没测**：进关卡后的实际游玩；忍龙里会不会走到“除以 w”和三维贴图的画法（开场和一个任务里没有走到）；AMD 显卡；Steam Deck。

## 发布包

- `ngb-hurricane-pc-2.3.1.2-win32.zip`
- 大小：3,556,625 字节
- SHA-256：`1b318a966e37140982975ee45e749765cabc14b24bbbaad715cd898b2b1a4620`
- 符号包 `ngb-hurricane-pc-2.3.1.2-win32-symbols.zip`：21,100,025 字节
- SHA-256：`387085c454f4ae13c95652e487f5ea8413c55532486bd6bb77e05ea3dd0b6b93`

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of Ninja Gaiden Black (including the Hurricane Chinese translation vb-zh-x2.1) and Ninja Gaiden (2004). **2.3.1.2**.

## 2.3.1.2: the Fixed game clock switch back on the launcher; a few safety fixes

### Start here: what this update means for you

| Your setup | After the update |
|---|---|
| You want the old Fixed game clock switch | It is back on the Play page |
| You set `timer_vblank` in `black.ini` by hand | Kept; the launcher no longer changes it |
| Everyone else | Picture, speed, sound and saves unchanged |

### Repacked on 7 December

The package was replaced on the day it came out (still 2.3.1.2; tell them apart by SHA-256; the earlier one is fine to
keep). Two additions, nothing in play or picture:

- A sign-in Insignia refuses logs its error code in `black.log` (a number and its name, no account). `Kerberos error 12`
  again and again with the game saying it cannot connect: that Xbox Live account was most likely recovered on another
  console, and the copy on this PC is no longer taken.
- A launch into a title update on the hard disk goes by the disc's program of that name instead of the dashboard (whether
  Ninja Gaiden ever does it was not checked).
- Tests: the leaderboards sign in to Insignia; performance (Iris Xe, the two packages alternated, 2 runs each): Black's
  attract demo 93.50% against 93.45% game speed, 4.43 against 4.47 ms average frame; 2004's opening 99.85% against 99.95%, 2.29 against 2.33 ms.

### What changed

1. **The Fixed game clock switch is back** (players asked), on the Play page under the Play button: the console's fixed 59.94 Hz clock,
   never lined up with the screen.
   - **Best off**: since 2.3 the clock never waits on the screen; 60 / 120 / 240 Hz screens are lined up and frames are even, and where it
     cannot line up (G-SYNC / FreeSync, no readable refresh times, a 75 Hz-class rate) it falls back to a fixed 59.94 Hz by itself.
   - **On**: a 60 Hz screen repeats a frame about every 17 s. Switch it on to rule the lining-up out when something looks wrong, or keep it
     on if you prefer. The game runs at the console's speed either way.
   - The one-time reset to off of 2.3.1 is gone.
2. **A few safety fixes**, from problems found while bringing Dead or Alive up on the same loader. None was met in Ninja Gaiden's tests;
   they are precautions:
   - With a vertex program and fixed-function pixels, texture coordinates are divided by their w as the hardware does. Only outputs
     whose w can be other than 1; every other draw keeps its shader text, so nothing is compiled again.
   - The disc's files are always opened shared: they open while a virus scanner or another program reads them.
   - When a program starts another (the bundled games, the dashboard) and the log's folder cannot be written to, the PC's temporary folder
     is used.
   - The console's time zone is the PC's (it was always UTC). Any date and time a game shows is in yours; which screens of Ninja Gaiden show
     one was not checked.
   - Volume textures are uploaded and sampled (bound, they used to read as nothing).
   - Suspending another thread that is inside a lock of Windows' lets it go and tries again, so nothing hangs. Ninja Gaiden only suspends
     a thread from itself, so nothing changes for it.
   - Reads in the 64 MB contiguous memory are no longer checked with Windows each time.

### Tests

- Performance (Iris Xe, empty cache, 2.3.1.1 and 2.3.1.2 alternated, 2 runs each): Black's attract demo, 160 s, game speed 93.70% vs 93.70%,
  average frame 4.33 vs 4.31 ms; 2004's opening, about 34 s, game speed 100% vs 100%, average frame 2.30 vs 2.24 ms.
- Every kernel call logged for 50 s each: all of Black's and 2004's thread suspensions (about 2300 each) are a thread suspending itself, which
  the new check leaves alone.
- Launcher: the switch's card fits in Chinese and English (screenshots).
- Smoke test (the package itself, Iris Xe): Black, 2004 title update and 2004 disc, 40 s each, no errors.
- The package: Windows Defender scan of the four programs, no threats; the same files as 2.3.1.1.
- **Not tested**: playing in the levels; whether Ninja Gaiden ever reaches the divide-by-w or volume texture draws (not in the openings or
  one mission); AMD graphics; Steam Deck.

## Package

- `ngb-hurricane-pc-2.3.1.2-win32.zip`
- Size: 3,556,625 bytes
- SHA-256: `1b318a966e37140982975ee45e749765cabc14b24bbbaad715cd898b2b1a4620`
- Symbols `ngb-hurricane-pc-2.3.1.2-win32-symbols.zip`: 21,100,025 bytes
- SHA-256: `387085c454f4ae13c95652e487f5ea8413c55532486bd6bb77e05ea3dd0b6b93`

Author: 哈雅布撒 on Bilibili (QQ: 2682557218)
