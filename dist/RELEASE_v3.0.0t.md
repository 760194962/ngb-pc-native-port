# 《忍者龙剑传 黑之章》PC 原生移植 **3.0.0t**

**测试版：欧版主菜单的 EXIT GAME。**

## 这个版本是什么

```text
基线：2.3.1.2
新增：黑之章欧版主菜单第九行 EXIT GAME
新增：欧版五种语言的第九行精灵贴图替换
新增：共用 xtex / frame_end 工具
性质：测试版（t），不是稳定版
```

## 欧版 EXIT GAME

欧版为五种语言重写了主菜单绘制，每一行是文字精灵，不是字体。第九个精灵原本取到隐藏难度名 NINJA DOG。

现在：

- 按语言找到第九行的精灵；
- 用菜单自己的 E、G、A、M、E、I、T、X 拼成 EXIT GAME；
- 换到目标贴图自己的调色板；
- 主菜单这一帧显示 EXIT GAME，Swap 时还原；
- 开框、Ⓑ 关闭、Ⓐ 退出都正常；
- 上下移动和隐藏行跳过与美版相同。

源贴图先核对哈希；版本不对就只显示原来的八行。

## 五种语言

```text
英语 / 德语 / 法语 / 西班牙语 / 意大利语
```

第九行都显示 EXIT GAME；高亮条补上第九个宽度，不再越界读到下一种语言。

## 共用代码

- `games/ninja_gaiden/xtex.*`：精灵、贴图结构、swizzle、哈希、就近配色；
- `frame_end.*`：帧末回调，Swap 前还原贴图；
- 2004 的对应代码改用同一套。

## 验证

```text
建置：通过
5 种语言主菜单：第9行 EXIT GAME、高亮条正常
开框 / Ⓑ / Ⓐ 退出：正常
上下移动：与美版相同（跳过隐藏行）
```

这是测试版；五种语言的完整流程仍建议实机再走一遍。

## 风险

- 测试版，不是稳定版；
- 只改了欧版主菜单第九行，其他画面不动；
- 源贴图哈希不匹配时不替换，避免贴错；
- 没有改游戏速度、呈现时钟或低延迟。

## 发布包

- `ngb-hurricane-pc-3.0.0t-win32.zip`
  - 3,607,501 字节
  - SHA-256：`ad8ec7b2f0d360aa5933acdf99759c3142a038ae34ee6ce5970124b786472719`
- `ngb-hurricane-pc-3.0.0t-win32-symbols.zip`
  - 29,636,188 字节
  - SHA-256：`df02fadc568042ed6f052d9760a89ddb56db0a319268139f3018b42fd3d1b40a`

作者：b站 哈雅布撒（QQ：2682557218）

---

# Ninja Gaiden Black PC native port **3.0.0t**

**Test build: EXIT GAME on the European main menu.**

## What this build is

```text
base: 2.3.1.2
new: European main menu's ninth row EXIT GAME
new: sprite texture replacement in the five European languages
new: shared xtex / frame_end helpers
kind: test build (t), not a stable release
```

## European EXIT GAME

The European builds draw each main-menu row as a word sprite. The ninth sprite used to take the hidden difficulty name NINJA DOG.

Now:

- the ninth row's sprite is found per language;
- EXIT GAME is built from the menu's own E, G, A, M, E, I, T, X;
- it is mapped into the target texture's palette;
- it is shown only while the main menu is up and restored at Swap;
- the box, Ⓑ close and Ⓐ exit work;
- moving up/down and skipping hidden rows match the US build.

The source pictures are hash-checked; a different build keeps the original eight rows.

## Five languages

```text
English / German / French / Spanish / Italian
```

The ninth row shows EXIT GAME in all five; the selected-row glow gets a ninth width instead of reading into the next language.

## Shared code

- `games/ninja_gaiden/xtex.*`: sprites, texture structure, swizzle, hashes, nearest palette;
- `frame_end.*`: frame-end callback that restores the texture before Swap;
- the 2004 code now uses the same helpers.

## Verification

```text
build: pass
five main menus: ninth row EXIT GAME, glow normal
box / Ⓑ / Ⓐ exit: normal
up/down: same as the US build (hidden rows skipped)
```

Test build; a full play-through in all five languages is still recommended.

## Risk

- test build, not stable;
- only the European ninth row changes; other screens are untouched;
- a source-picture hash mismatch leaves the original eight rows;
- no game-speed, clock or low-latency change.

## Packages

- `ngb-hurricane-pc-3.0.0t-win32.zip`
  - 3,607,501 bytes
  - SHA-256: `ad8ec7b2f0d360aa5933acdf99759c3142a038ae34ee6ce5970124b786472719`
- `ngb-hurricane-pc-3.0.0t-win32-symbols.zip`
  - 29,636,188 bytes
  - SHA-256: `df02fadc568042ed6f052d9760a89ddb56db0a319268139f3018b42fd3d1b40a`

Author: bilibili 哈雅布撒 (QQ: 2682557218)
