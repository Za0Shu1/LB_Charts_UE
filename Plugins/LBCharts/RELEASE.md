# LBCharts 1.1.0

适用于 Unreal Engine 5.4。启用 **LBCharts** 插件后，可从 UMG Palette 添加原生图表控件。示例工程运行 `/Game/NewMap` 后会加载 `/LBCharts/WBP_Preview`，滚动到底部可查看新增的雷达图和漏斗图。

Win64 插件包解压到目标工程的 `Plugins/LBCharts`。打开工程后启用插件，并在内容浏览器开启 **Show Plugin Content** 查找示例蓝图。

| 本版内容 | 入口 |
| --- | --- |
| 21 种预览配置 | `/LBCharts/WBP_Preview` |
| 多系列雷达图 | `/LBCharts/RadarChart/WBP_LBRadarChart` |
| 垂直漏斗图 | `/LBCharts/FunnelChart/WBP_LBFunnelChart` |
| 组件配置、蓝图更新和示例列表 | [使用说明](README.md) |
| 坐标映射、绘制和浮层实现 | [技术说明](TECHNICAL.md) |

## 验收

UE 5.4 编辑器构建和蓝图编译通过。示例工程在 PIE 和独立窗口中各通过六项检查，包含两个新图表的交互和数据更新。

- 在 UMG Designer 中打开新预设，确认多轴网格、对比系列、漏斗梯形和阶段标签。
- 在 PIE 和独立游戏中运行示例关卡，悬停图形检查视口提示，点击图例检查隐藏和恢复。
- 用 AQI 等不同单位的数据替换雷达预设的维度和系列，检查量程映射。用升序、零间隔配置检查漏斗图。
- 可用 `Automation RunTests LBCharts` 运行项目随附的数值回归。示例蓝图可通过 UE 的 `CompileAllBlueprints` 命令检查。

散点图与多系列面积图的负值分栈保留在后续范围。 [待办事项](../../TODO.md)
