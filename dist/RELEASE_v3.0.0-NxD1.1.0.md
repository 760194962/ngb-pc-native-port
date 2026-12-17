基于上游独立忍龙启动器最终版 `v3.0.0`，并回移了上游合集版 [XBOX OG NINJA x DOA PC Launcher `1.1.0`](https://github.com/akirahayabusa/xbox-og-ninja-x-doa-pc-native-port/releases/tag/ninja-x-doa-v1.1.0) 中影响忍者龙剑传的两项底层修复（版本号 `3.0.0-NxD1.1.0` 中的 `NxD1.1.0` 表示来源为 NINJA×DOA 1.1.0）：

### 本版新增回移修复（来自 NINJA×DOA 1.1.0）
- **忍龙黑、忍龙 2004 贴图泄漏修复**（上游 `060c968`、`d0e0711`）：修正设备贴图槽偏移（`+0xF98` → `+0xF88`），并按 Xbox D3D8 规则统计设备槽位持有计数，解决游戏内联 `SetPalette(0, NULL)` 破坏 0 号贴图计数导致贴图永不释放的问题。如需对比旧行为可加命令行参数 `--no-device-hold`。
- **NVIDIA 显卡 `Alt+Enter` 切换窗口 / 无边框 / 全屏驱动崩溃修复**（上游 `10c803c`）：将宿主纹理之间的缩放复制改由着色器绘制完成（`copy_texture`），避免缩放 `StretchRect` 后触发 `ResetEx` 导致 NVIDIA 驱动崩溃。
