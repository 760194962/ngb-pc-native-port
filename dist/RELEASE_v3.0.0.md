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
- **只装当前光盘自己的更新**：美版装 1.06，欧版装 1.14，另一个版本的不装；飓风包内容两个版本通用。第一版安装包给欧版安装时只装飓风包。
- **卡片按硬盘上实际装的内容显示**：「美版更新 1.06 / 欧版更新 1.14 / 更新（不认识的版本）」，不是当前光盘的会注明「非当前光盘的，不运行」；
  卸载列表用同样的名字。
- 装的是日版体验版时卡片不可用，并说明体验版没有联网与追加内容。

### 启动器

- 识别上面全部版本，「已核对」写出是哪个版本；「关于」、安装镜像与飓风包的帮助、卸载确认都按新内容改写。

### 内部整理（玩家看不到）

- 架构清理：共用代码里不再有游戏地址；每个游戏的代码放在自己的目录；`black.ini` 设置与命令行设置是一张表；启动器文字是一张表，
  每个按钮注册自己的点击动作；加载器和启动器共用一张已知版本表。
- 按地址的补丁每个代码版本一份地址集，改代码统一核对原指令，对不上就不装。
- 发布前的检查放进仓库（每个已装版本跑一遍并对比启动设置、启动器截图与点击、版本识别、各版本 EXIT GAME）。

### 测试

@@TESTS_ZH@@

## 发布包

@@PACKAGE_ZH@@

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
- **Only the installed disc's own update goes on**: the US disc gets 1.06, the European 1.14, never the other; the packs serve both. With
  the first installer the European disc gets the packs only.
- **The card shows what is really on the hard disk**: "US update 1.06 / EU update 1.14 / an update (a build the port does not know)", marked
  "not this disc's" when it is not the installed disc's; the Uninstall list uses the same names.
- With the Japanese demo installed the card is off and says the demo has no online play or extra content.

### Launcher

- Recognises every build above and names the one found under "Checked"; About, the image and Hurricane Packs help and the uninstall
  question rewritten for them.

### Inside (nothing a player sees)

- Architecture cleanup: no game address left in shared code; each game's code in a folder of its own; the `black.ini` and command-line
  settings in one table; the launcher's texts in one list, each control registering its own click; one list of known builds for the
  loader and the launcher.
- Patches at addresses come as one set per code build; every code change checks the original instructions first and leaves a patch out
  when they differ.
- The release checks are in the repository (every installed build runs and its start-up setup is compared; launcher pictures and clicks;
  build recognition; EXIT GAME on every build).

### Tests

@@TESTS_EN@@

## Package

@@PACKAGE_EN@@

Author: Bilibili 哈雅布撒 (QQ: 2682557218)
