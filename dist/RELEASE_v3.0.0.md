《忍者龙剑传 黑之章》（含飓风版中文汉化 vb-zh-x2.1）与《忍者龙剑传》（2004）的非官方 Windows 原生移植。**3.0.0**。

## 3.0.0：全部地区零售版、欧版联网更新、日版店头体验版、第二版飓风包安装包

从 2.3.1.2 到 3.0.0 的正式版（替代测试版 3.0.0t，它的内容也在里面）。画面、帧节拍、声音和存档的做法都没有改。

### 先看这里：这次更新对你有什么影响

| 你的情况 | 更新后 |
|---|---|
| 已经在玩美版 / 飓风版 / 基本版 / 2004 美版 | 玩法、画面、存档都不变，直接覆盖更新即可 |
| 手上是黑之章日韩版或欧版原版 | 现在能装能玩；欧版主菜单最后一行是 EXIT GAME |
| 手上是 2004 欧版光盘 | 能装能玩；联网开始游戏时会自己更新到 1.14.05（和原机一样） |
| 手上是 2004 日版店头体验版 | 能装能玩（一关；没有联网、存档） |
| 用第二版飓风包安装包「Ninja Gaiden DLC」或镜像「Ninja Gaiden UPD&DLC」 | 启动器直接认，镜像不用解压；美版装 1.06、欧版装 1.14 |

### 新支持的版本

加载器按 `default.xbe` 的 SHA-256 识别版本，以下都是新加的：

| 游戏 | 版本 | 说明 |
|---|---|---|
| 黑之章 | 日韩版原版（Redump「Ninja Gaiden Black (Japan, Korea) (En,Ja)」） | 美版代码重新签名，美版的全部修复都有 |
| 黑之章 | 欧版原版（Redump「Ninja Gaiden Black (Europe) (En,Fr,De,Es,It)」） | 五种语言重新编译、地址全部移动；函数表和地址由工具按代码匹配推出并逐项核对。主菜单最后一行 EXIT GAME（五种语言），Xbox Live 对话框 Ⓐ 取消 |
| 2004 | 欧版光盘 1.10.05（Redump「Ninja Gaiden (Europe, Australia) (En,Ja,Fr,De,Es,It)」） | 主程序与 SFC 三部曲两个程序都是它自己的编译；EXIT GAME、Live 对话框 |
| 2004 | 欧版更新 1.14.05 | 欧版联网开始游戏时自己从 Insignia 下载安装，之后自动运行 |
| 2004 | 日版店头体验版（Redump「Ninja Gaiden (Japan) (Demo)」，2004-01-21 编译） | 开场、创世书、瀑布那一关、暂停菜单都能玩；体验版的菜单与光盘版不同，没有 EXIT GAME 行（关窗口或 Alt+F4 退出） |

### 联网与更新

- **更新版怎么选，和原机一样**：硬盘上 `TDATA\<标题>\$u` 里的更新，只有是已知的更新版、同一游戏同一程序、地区相同、版本更新时才代替光盘程序运行。
  美版光盘只会换成 1.06.04，欧版只会换成 1.14.05，互不顶替。
- **不会再无限重启**：游戏要求运行一个移植版不运行的更新时（不认识、地区不对、不是更新的），弹出中英文说明后退出：哪个文件、为什么、
  删掉 `$u` 后重新联网更新即可。
- **欧版联网更新能完整做完**：欧版镜像的两个程序和美版一样被改过 1 个启动检查字节，更新补丁对不上，以前只做出一半、每次开机都要再更新。
  现在先还原成签名时的原样再交给更新程序。

### 飓风包

- **支持第二版安装包**「Ninja Gaiden DLC」（Downloadable Content Installer v2；做成镜像的「Ninja Gaiden UPD&DLC NTSC&PAL」也一样）：
  带美版 1.06、欧版 1.14 两个更新，飓风包 1、2，以及三条锦标赛通知。选解压出来的文件夹，或者用新按钮「选择镜像…」直接选 `.iso`，不用解压。
  第一版「Ninja Gaiden DLC Installer」照旧可用。
- **两个镜像版本都能用**：「Ninja Gaiden UPD&DLC NTSC&PAL 欧版&美亚」和它的「繁中乱码修复」版只差安装器自带的字体，更新与飓风包内容逐字节相同，
  装出来的文件一样。
- **装在哪里**：和原机一样装进存档所在的 Xbox 硬盘 `TDATA\54430003`：`$u` 放一份更新（美版光盘 1.06.04、欧版 1.14.05；真机也只有一份，
  安装时先删旧的），`$c` 放飓风包 1、2 和三条通知（两个地区通用）。换成另一地区的光盘后旧的更新不运行，用同一个安装包再装一次即可。
- **只装当前光盘自己的更新**：美版装 1.06，欧版装 1.14，另一个版本的不装；飓风包内容两个版本通用。第一版安装包给欧版安装时只装飓风包。
- **卡片按硬盘上实际装的内容显示**：「美版更新 1.06 / 欧版更新 1.14 / 更新（不认识的版本）」，不是当前光盘的会注明「非当前光盘的，不运行」；
  卸载列表用同样的名字。
- 装的是日版体验版时卡片不可用，并说明体验版没有联网与追加内容。

### 启动器

- 识别上面全部版本，「已核对」写出是哪个版本；「关于」、安装镜像与飓风包的帮助、卸载确认都按新内容改写。
- **安装前先核对镜像**：选好镜像后先在镜像里核对 default.xbe 与附带程序的 SHA-256，认出是哪个游戏、哪个版本（显示在「开始安装」旁边），
  这时还不写任何文件。选错了不能安装，并说明原因：黑之章和 2004 选反了、选的是飓风包安装镜像（提示到下方「飓风包」卡片里选）、
  不是支持的版本、镜像不完整、不是 Xbox 镜像。以前是先把整个镜像写进安装路径、写完才核对，选错镜像会把已经装好的游戏覆盖坏。
  飓风包卡片的「选择镜像…」同样会拦下游戏镜像。
- **没装 2004 游戏时不能装飓风包**：安装包里的更新要按光盘地区选（美版 1.06.04、欧版 1.14.05），没有游戏就不知道装哪个。
  以前会只装上飓风包和通知、不装更新，提示还写着「安装包里没有当前光盘的更新」，装好游戏后一直运行光盘原版。现在「安装飓风包」是灰的，
  并提示先在上方安装游戏；已装的内容照样可以导出、卸载。飓风包卡片的「未安装」也按光盘写出原版的版本（美版 1.02、欧版 1.10）。
- 安装失败、核对未通过的说明改成中英文正式文字（以前会出现英文的「installed, but …」，「不是支持的版本：」后面是空的）；
  安装完成的提示不再写死「4 个附带程序」。

### 内部整理（玩家看不到）

- 架构清理：共用代码里不再有游戏地址；每个游戏的代码放在自己的目录；`black.ini` 设置与命令行设置是一张表；启动器文字是一张表，
  每个按钮注册自己的点击动作；加载器和启动器共用一张已知版本表。
- 按地址的补丁每个代码版本一份地址集，改代码统一核对原指令，对不上就不装。
- 发布前的检查放进仓库（每个已装版本跑一遍并对比启动设置、启动器截图与点击、版本识别、各版本 EXIT GAME）。

### 测试

- **每个版本开机**：黑之章美版、零售美版、飓风 va-zh-x2 / vb-zh-x2.1 / 日文 x2.1、日韩版、欧版，2004 美版、欧版、日版体验版，
  以及美版 + 1.06.04、欧版 + 1.14.05 两个更新，各从空硬盘开机 40 秒（附带的小游戏各 20 秒），没有异常；
  启动设置与上一版逐行相同（体验版是新的基线）。发布包打包时用包里的文件又跑了一遍，结果相同。
- **EXIT GAME**：12 个运行都像玩家一样操作到主菜单最后一行：开框、Ⓑ 关闭、再开、Ⓐ 退出，程序正常结束（退出码 0）；体验版没有这一行。
- **启动器**：400 张截图（两个游戏 × 中英文 × 各页、面板、确认框、列表）与上一版逐张对比，只有改过的地方不同
  （2004 安装页的飓风包卡片、飓风包与镜像的帮助、关于、卸载确认的说明）；每个点击区域都有动作；
  77 个版本识别用例只多了体验版一行。
- **飓风包安装**：第一版文件夹、第二版文件夹、第二版镜像，分别对美版、欧版、未装三种情况，共 9 种组合，装上的东西都对；
  从镜像装和从文件夹装得到的文件逐字节相同。装好后美版光盘开机运行 1.06.04、欧版运行 1.14.05，5 项追加内容签名都通过。
- **日版体验版**：实际玩到瀑布那一关，200 秒没有异常；启动器从 7.8 GB 的镜像装出 37 个文件、约 0.9 GB。
- **选择镜像时的核对**：手头 12 个镜像和文件（黑之章美版、飓风版 x2.1、日韩版、欧版，2004 欧版、日版体验版，两个飓风包镜像，Insignia 安装盘、
  黑之章媒体试玩版、DOA2U、一个 zip）都认对，什么都没写；中英文界面截图逐张看过。两个飓风包镜像给美版、欧版装出的文件逐字节相同
  （美版 1.06.04 + 5 项，欧版 1.14.05 + 5 项）；把游戏镜像当飓风包安装会被拦下。
- **性能**（集显 Iris Xe，空缓存，2.3.1.2 与 3.0.0 交替，两轮共各 4 次）：黑之章开场演示 160 秒，游戏速度 93.30% 对 93.28%，
  平均帧时间 4.46 对 4.46 ms；2004 开场 44 秒，游戏速度 100% 对 100%，平均帧时间 2.31 对 2.27 ms。没有变慢。
- **没测到的**（需要联网或手上没有）：
  - 飓风包 2 和三条锦标赛通知在游戏菜单里是否出现：要联网进忍者大师锦标赛，没有测；只确认了它们装上且签名通过。
  - 黑之章欧版、2004 欧版的 Xbox Live 对话框按 Ⓐ 取消：只在代码上核对过，没有联网实测。
  - 第一版安装包原件是固实 RAR，测试机上解不开；用同样的目录结构测试。
  遇到问题请带上 `logs` 文件夹反馈。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `ngb-hurricane-pc-3.0.0-win32.zip` | 3,649,654 字节 | `d291f513f0b08cba0d756917df0a7254ce9e04b03b4a6cf37ab2853bac6c108b` |
| `ngb-hurricane-pc-3.0.0-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 21,112,712 字节 | `b6e0c54093e5087ce9c764e3423b1bda0ada11e9551f2ed5b52fe5ba0f8c32fe` |

解压后运行 `NGB-Hurricane\Ninja Gaiden Black&2004 PC Launcher.exe`，从自己的游戏镜像安装。从旧版更新：把新包的文件覆盖到原来的
`NGB-Hurricane` 文件夹，`game\`、存档与设置都保留。发布包经 Windows Defender 扫描，没有威胁。

2026-12-11 当天替换过一次发布包：只换了启动器（安装前先核对镜像、没装 2004 游戏时不能装飓风包，见上文「启动器」）和两份 README；游戏程序、blackrt.dll 与数据文件和第一次的包逐字节相同。下载过第一次包的玩家只需覆盖启动器。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of Ninja Gaiden Black (including the Hurricane Chinese translation vb-zh-x2.1) and Ninja Gaiden (2004). **3.0.0**.

## 3.0.0: every retail region, the European online update, the Japanese shop demo, the second Hurricane Packs installer

The release from 2.3.1.2 to 3.0.0 (it replaces the 3.0.0t test build, whose changes are in it). Picture, frame pacing, sound and saves work as before.

### Start here: what this update means for you

| Your setup | After the update |
|---|---|
| You play the US / Hurricane / basic edition or the 2004 US disc | Play, picture and saves unchanged; just update |
| You have Black's Japan / Korea or European release | It installs and plays now; the European main menu ends with EXIT GAME |
| You have the 2004 European disc | It installs and plays; it updates itself to 1.14.05 when it starts online (as on the console) |
| You have the 2004 Japanese shop demo | It installs and plays (one stage; no online play or saves) |
| You use the second Hurricane Packs installer "Ninja Gaiden DLC" or the image "Ninja Gaiden UPD&DLC" | The launcher takes it, the image without extracting; the US disc gets 1.06, the European 1.14 |

### Newly supported builds

Told by the SHA-256 of `default.xbe`; all of these are new:

| Game | Build | Notes |
|---|---|---|
| Black | the Japan / Korea release (Redump "Ninja Gaiden Black (Japan, Korea) (En,Ja)") | the US code signed again; every US fix applies |
| Black | the European release (Redump "Ninja Gaiden Black (Europe) (En,Fr,De,Es,It)") | compiled again for five languages, every address moved; its tables and addresses carried over by code matching and checked one by one. EXIT GAME as the main menu's last row (five languages), Ⓐ cancels the Xbox Live boxes |
| 2004 | the European disc 1.10.05 (Redump "Ninja Gaiden (Europe, Australia) (En,Ja,Fr,De,Es,It)") | its main program and both SNES trilogy programs are builds of its own; EXIT GAME, Live boxes |
| 2004 | the European update 1.14.05 | the European disc downloads and installs it from Insignia when it starts online and runs it from then on |
| 2004 | the Japanese shop demo (Redump "Ninja Gaiden (Japan) (Demo)", built 2004-01-21) | the opening, the Book of Genesis, the waterfall stage and the pause menus play; its menus are not the disc's: no EXIT GAME row (close the window or press Alt+F4) |

### Online and updates

- **The update is chosen as the console chooses it**: the update in `TDATA\<title>\$u` on the hard disk runs instead of the disc's program
  only when it is a known update of the same game and program, for the same region, and newer. The US disc only ever takes 1.06.04,
  the European disc only 1.14.05.
- **No endless restarting**: when the game asks for an update the port does not run (unknown, another region, not newer), a message in
  Chinese and English says which file and why, and that deleting `$u` and updating online again fixes it; then the program ends.
- **The European online update finishes**: like the US disc's, the European image's two programs have one start-up check byte changed,
  so the update's patches did not fit: only half of it was made and the game asked to update at every start. The programs are now put
  back as signed before the updater reads them.

### Hurricane Packs

- **The second installer works**: "Ninja Gaiden DLC" (Downloadable Content Installer v2; also as the image "Ninja Gaiden UPD&DLC NTSC&PAL"),
  with the US update 1.06, the European update 1.14, Hurricane Packs 1 and 2 and three tournament notices. Pick the extracted folder, or
  pick the `.iso` itself with the new "Choose image" button, no extracting. The first installer, "Ninja Gaiden DLC Installer", works as before.
- **Both images work**: "Ninja Gaiden UPD&DLC NTSC&PAL" and its "繁中乱码修复" (Traditional Chinese text fix) edition differ only in the
  installer's own font; the updates and packs are byte-identical and install the same files.
- **Where they go**: as on the console, onto the Xbox hard disk with the saves, `TDATA\54430003`: `$u` holds one update (the US disc's
  1.06.04 or the European 1.14.05; the console keeps one too, the old one is removed first), `$c` holds Hurricane Packs 1 and 2 and the
  three notices (for both regions). After changing to the other region's disc its old update is not run; install again from the same
  installer.
- **Only the installed disc's own update goes on**: the US disc gets 1.06, the European 1.14, never the other; the packs serve both. With
  the first installer the European disc gets the packs only.
- **The card shows what is really on the hard disk**: "US update 1.06 / EU update 1.14 / an update (a build the port does not know)", marked
  "not this disc's" when it is not the installed disc's; the Uninstall list uses the same names.
- With the Japanese demo installed the card is off and says the demo has no online play or extra content.

### Launcher

- Recognises every build above and names the one found under "Checked"; About, the image and Hurricane Packs help and the uninstall
  question rewritten for them.
- **The image is checked before installing**: once an image is chosen, the SHA-256 of default.xbe and the bundled programs is checked
  inside it and the game and build found are shown beside Install; nothing is written yet. A wrong image cannot be installed and the
  reason is given: Black and 2004 mixed up, the Hurricane Packs installer (pick it in the card below), an unsupported build, an
  incomplete image, no Xbox image. Before, the whole image was written into the game folder and only then checked, so a wrong image could
  spoil a game already installed there. The packs card's "Choose image" turns a game image away the same way.
- **No packs without the 2004 game**: the installer's update is chosen by the disc's region (US 1.06.04, European 1.14.05), so
  without the game there is no telling which. Before, only the packs and notices went on, no update, with "no update for this disc in
  it", and the game then kept running the disc's own version. Now Install is off and says to install the game above first; what is
  installed can still be exported and uninstalled. The card's "Not installed" names the disc's own version (US 1.02, European 1.10).
- The install failure and check texts are proper Chinese / English now (an English "installed, but ..." could show, and "Not the
  supported build:" with nothing after it); the install-done line no longer always says "4 bundled programs".

### Inside (nothing a player sees)

- Architecture cleanup: no game address left in shared code; each game's code in a folder of its own; the `black.ini` and command-line
  settings in one table; the launcher's texts in one list, each control registering its own click; one list of known builds for the
  loader and the launcher.
- Patches at addresses come as one set per code build; every code change checks the original instructions first and leaves a patch out
  when they differ.
- The release checks are in the repository (every installed build runs and its start-up setup is compared; launcher pictures and clicks;
  build recognition; EXIT GAME on every build).

### Tests

- **Every build starts**: Black's US, US retail, Hurricane va-zh-x2 / vb-zh-x2.1 / Japanese x2.1, Japan / Korea and European builds;
  2004's US disc, European disc and Japanese demo; and the US disc with 1.06.04 and the European with 1.14.05: each from an empty hard
  disk for 40 s (the bundled programs 20 s each), no faults, start-up setup line for line as before (the demo's is a new baseline).
  Run again on the package's own files when it was packed, same result.
- **EXIT GAME**: all 12 runs driven like a player to the main menu's last row: open, Ⓑ closes, open again, Ⓐ leaves, the program ends
  with code 0; the demo has no such row.
- **Launcher**: 400 pictures (both games x Chinese / English x pages, panels, confirmations, lists) compared one by one with the last
  release; only what was changed differs (2004's Hurricane Packs card on the Install page, the packs and image help, About, the
  uninstall question). Every click area has an action; of the 77 recognition cases only the demo's line is new.
- **Hurricane Packs install**: first installer folder, second installer folder, second installer image, each with the US disc, the
  European disc and nothing installed: all 9 put the right files on; installing from the image gives byte-identical files to the
  folder. Afterwards the US disc starts 1.06.04 and the European 1.14.05; all 5 contents pass their signature check.
- **Japanese demo**: played to the waterfall stage, 200 s without faults; the launcher installs 37 files, about 0.9 GB, from the 7.8 GB image.
- **The image check**: 12 images and files at hand (Black's US, Hurricane x2.1, Japan / Korea and European releases; 2004's European disc
  and Japanese demo; both packs images; the Insignia setup disc, a Black press prototype, DOA2U, a zip) all told right, nothing written;
  the pictures looked at in Chinese and English. Both packs images install byte-identical files for the US and the European disc
  (1.06.04 + 5 contents, 1.14.05 + 5 contents); a game image given as the packs installer is turned away.
- **Performance** (Iris Xe iGPU, empty caches, 2.3.1.2 and 3.0.0 alternated, two rounds, 4 runs each): Black's attract demo, 160 s,
  game speed 93.30% vs 93.28%, average frame 4.46 vs 4.46 ms; 2004's opening, 44 s, 100% vs 100%, 2.31 vs 2.27 ms. Nothing slower.
- **Not tested** (needs online play, or not at hand):
  - whether Hurricane Pack 2 and the three tournament notices show in the game's menus: that needs the Master Ninja Tournament
    online; only checked that they are installed and pass their signature check.
  - Ⓐ cancelling the Xbox Live boxes of Black's European and 2004's European builds: checked in the code only, not online.
  - the first installer's own archive is a solid RAR the test machine cannot open; tested with the same folder layout.
  If something goes wrong, please send the `logs` folder.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `ngb-hurricane-pc-3.0.0-win32.zip` | 3,649,654 bytes | `d291f513f0b08cba0d756917df0a7254ce9e04b03b4a6cf37ab2853bac6c108b` |
| `ngb-hurricane-pc-3.0.0-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 21,112,712 bytes | `b6e0c54093e5087ce9c764e3423b1bda0ada11e9551f2ed5b52fe5ba0f8c32fe` |

Unzip and run `NGB-Hurricane\Ninja Gaiden Black&2004 PC Launcher.exe`, then install from your own game image. Updating: copy the new
files over the old `NGB-Hurricane` folder; `game\`, saves and settings stay. Scanned with Windows Defender, no threats.

The package was replaced once on 2026-12-11: only the launcher (an image checked before installing; no Hurricane Packs without the 2004 game; see "Launcher" above) and the two READMEs changed; the game programs, blackrt.dll and the data files are byte-identical to the first package. If you downloaded the first one, replacing the launcher is enough. No game data inside.

Author: Bilibili 哈雅布撒 (QQ: 2682557218)
