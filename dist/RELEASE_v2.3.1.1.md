《忍者龙剑传 黑之章》（含飓风版中文汉化 vb-zh-x2.1）与《忍者龙剑传》（2004）的非官方 Windows 原生移植。**2.3.1.1**。

## 2.3.1.1：《忍者龙剑传》（2004）的负载表修正

### 先看这里：这次更新对你有什么影响

| 你的情况 | 更新后 |
|---|---|
| 玩《忍者龙剑传》（2004），电脑较弱 | 引擎不再把移植版画图的时间算成自己的负载，不容易因为误以为太慢而省掉画面细节 |
| 玩《忍者龙剑传》（2004），电脑够快 | 多半看不出区别 |
| 只玩《黑之章》 | 没有变化，可以不更新 |
| 存档、设置 | 不受影响 |

### 改了什么

1. **2004 的 Direct3D 时间现在真的扣掉了**：引擎会量自己每帧用了多少时间，觉得太慢就省掉一些画面细节。原机上 Direct3D 调用几乎不花时间，
   移植版里要花，所以应该扣掉。但计时的地址范围写死成了黑之章的，2004（光盘版和更新版）从 2.0.0 起一个函数都没计到，日志却写着已扣除。
   现在范围取自正在运行的游戏自己，2004 两个版本各计时 16 个函数。
2. **为什么以前多半没事**：引擎的负载数字还有一道「最高按 80% 算」的限制，而已查到的画面细节固定门槛都在 80 以上。
   个别特效的门槛写在特效自己的数据里，可能低于 80，没有逐个查。
3. **日志**写明实际计时了几个函数，一个都没有时给出警告。

感谢指出这个问题的开发者。

### 测试

- 模拟弱电脑（临时让每次绘制多花 30 微秒，测试代码不在发布包里；2004 开场 1800 帧，集显 Iris Xe）：

| | 负载平均（修正前 → 后） | 超过 94 的帧（修正前 → 后） |
|---|---|---|
| 2004 更新版 1.06 | 90.9 → 2.5 | 974 → 0 |
| 2004 光盘版 1.02 | 89.9 → 2.3 | 951 → 0 |

- 性能（集显 Iris Xe，空缓存，2.3.1 和 2.3.1.1 交替各 2 次）：黑之章开场演示 160 秒，游戏速度 93.70% 对 93.70%，平均帧时间 4.39 对 4.42 ms；
  2004 开场约 34 秒，游戏速度 100% 对 100%，平均帧时间 2.22 对 2.31 ms（每帧预算 16.68 ms）。
- 冒烟测试（发布包本身，集显）：黑之章、2004 更新版、2004 光盘版各跑 40 秒，无错误。
- 发布包：Windows Defender 扫描四个程序，无威胁；文件列表和 2.3.1 相同。
- **没测**：真正的弱电脑；2004 进关卡后的实际游玩（测的是开场）；AMD 显卡；Steam Deck。

## 发布包

- `ngb-hurricane-pc-2.3.1.1-win32.zip`
- 大小：3,545,471 字节
- SHA-256：`f75942597c6eb8bf35d445ba31cab32220a6202d9f00ba7feae14eda69bcd1a1`
- 符号包 `ngb-hurricane-pc-2.3.1.1-win32-symbols.zip`：20,093,962 字节
- SHA-256：`5fe6064135c0544c804ea1b6401eb90d4e577ef7281b2764967b08ec7fc2fdb2`

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of Ninja Gaiden Black (including the Hurricane Chinese translation vb-zh-x2.1) and Ninja Gaiden (2004). **2.3.1.1**.

## 2.3.1.1: Ninja Gaiden (2004)'s load meter

### Start here: what this update means for you

| Your setup | After the update |
|---|---|
| Ninja Gaiden (2004) on a weaker PC | The engine no longer counts the port's drawing time as its own load, so it is less likely to drop detail believing it is too slow |
| Ninja Gaiden (2004) on a fast enough PC | Most likely no visible difference |
| Only Ninja Gaiden Black | No change; no need to update |
| Saves, settings | Not affected |

### What changed

1. **2004's Direct3D time is now really left out**: the engine times its own frames and drops some detail when it finds itself too slow. On the
   console Direct3D calls cost next to nothing, in the port they do not, so their time should be taken out. The address range to time was
   Ninja Gaiden Black's, so in 2004 (disc and title update) no function had been timed since 2.0.0, while the log said it was done. The range now
   comes from the running game itself: 16 functions in either 2004 version.
2. **Why it mostly did not show**: the load is also capped at 80%, and the engine's fixed limits for detail found so far are above that.
   Some effects carry a limit in their own data, which may be below 80; these were not checked one by one.
3. **The log** says how many functions are timed, with a warning when there are none.

Thanks to the developer who pointed this out.

### Tests

- A weak PC simulated (30 microseconds more per draw, in a test build only; 2004's opening, 1800 frames, Iris Xe):

| | Average load (before -> after) | Frames over 94 (before -> after) |
|---|---|---|
| 2004 title update 1.06 | 90.9 -> 2.5 | 974 -> 0 |
| 2004 disc 1.02 | 89.9 -> 2.3 | 951 -> 0 |

- Performance (Iris Xe, empty cache, 2.3.1 and 2.3.1.1 alternated, 2 runs each): Black's attract demo, 160 s, game speed 93.70% vs 93.70%,
  average frame 4.39 vs 4.42 ms; 2004's opening, about 34 s, game speed 100% vs 100%, average frame 2.22 vs 2.31 ms (of 16.68 ms a frame).
- Smoke test (the package itself, Iris Xe): Black, 2004 title update and 2004 disc, 40 s each, no errors.
- The package: Windows Defender scan of the four programs, no threats; the same files as 2.3.1.
- **Not tested**: a real weak PC; 2004 in the levels (the opening was measured); AMD graphics; Steam Deck.

## Package

- `ngb-hurricane-pc-2.3.1.1-win32.zip`
- Size: 3,545,471 bytes
- SHA-256: `f75942597c6eb8bf35d445ba31cab32220a6202d9f00ba7feae14eda69bcd1a1`
- Symbols `ngb-hurricane-pc-2.3.1.1-win32-symbols.zip`: 20,093,962 bytes
- SHA-256: `5fe6064135c0544c804ea1b6401eb90d4e577ef7281b2764967b08ec7fc2fdb2`

Author: 哈雅布撒 on Bilibili (QQ: 2682557218)
