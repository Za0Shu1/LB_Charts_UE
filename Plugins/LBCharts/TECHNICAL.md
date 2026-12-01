# LB Charts 技术说明

LB Charts 是面向 Unreal Engine 5.4 的运行时插件。当前提供一个原生 UMG 组件 **LB Line Chart**，通过插值方式和面积填充选项实现普通折线、平滑折线和面积图。它使用同一套坐标轴、鼠标命中和提示逻辑。提示可以使用插件内置的 Slate 样式，也可以由单独的 Widget Blueprint 绘制。

## 模块与绘制流程

| 模块或类型 | 职责 |
| --- | --- |
| [`ULBLineChart`](Source/LBCharts/Public/LBLineChart.h) | 向 Designer 和蓝图公开数据、插值方式、样式和提示类。通过 `RebuildWidget` 创建 Slate 控件，并通过 `SynchronizeProperties` 和 Blueprint setter 同步配置 |
| [`FCategoryAxis` 和 `FValueAxis`](Source/LBCharts/Public/LBChartAxis.h) | 计算分类位置、最近类目、数值刻度和屏幕映射，供绘制和交互复用 |
| [`SLBLineChart`](Source/LBCharts/Private/SLBLineChart.cpp) | 计算绘图区，绘制图形与高亮，处理鼠标命中并管理提示浮层 |
| [`ILBChartTooltip` 和 `FLBChartHoverData`](Source/LBCharts/Public/LBChartTooltip.h) | 定义可由蓝图实现的提示接口，以及选中数据点的索引、标签和原始数值 |

每个数据点由 `FText Label` 和 `float Value` 组成。X 轴按数组顺序等距排布，单点居中。Y 轴把所有有限值和零纳入范围，再生成等距刻度。非有限值保留类目位置，并将连续的绘制路径断开。

普通折线直接连接同一段内的有效点。平滑折线使用分段 Hermite 插值，曲线经过原始数据点，并限制在该段两端的数值范围内。面积模式复用折线路径或插值路径，把相邻采样点与零基线之间的区域拆成三角形；跨越零基线时在交点分段。

## 鼠标命中与提示生命周期

Slate 的鼠标进入、移动和离开事件驱动悬停。命中时用事件几何把桌面指针坐标转换为图表局部坐标，与绘制使用同一套绘图区布局。指针必须落在绘图区的上下边界之间，左右各额外开放 12 个 Slate 单位。横向按最近类目选点，落在额外范围内时取对应端点。命中缺失值、离开命中区域、关闭悬停或释放图表时，提示会被移除。

图表在命中类目处绘制垂直参考线，并在该类目的原始数据值位置绘制高亮点。提示组件通过 `UGameViewportClient::AddViewportWidgetContent` 挂到游戏视口，因而可以跨出图表及其父容器的裁切范围。视口浮层不会参与鼠标命中。两种提示共用位置计算，优先放在指针右下方，空间不足时换侧并限制在视口内，内容大于可用空间时缩小。

内置提示使用 Slate 绘制圆角背景、标签和数值。数值使用足以还原原始 `float` 的最短表示。普通标签和数值保留字形余量，只有超长标签才会执行文字裁切。

## 自定义 UMG 提示

在提示用的 Widget Blueprint 中，通过 **Class Settings → Implemented Interfaces** 添加 **LB Chart Tooltip**。在 Graph 实现 **Event Update Chart Tooltip**，拆分 **LB Chart Hover Data** 并更新自己的组件。

| 字段 | 含义 |
| --- | --- |
| `Index` | 数据点在图表 `Data` 数组中的索引，从 0 开始 |
| `Label` | 原始类目标签，类型为 `FText` |
| `Value` | 原始数值，类型为 `float`，由提示蓝图决定显示精度、格式和单位 |

在图表的 **Details → Chart → Tooltip Widget Class** 选择该蓝图，并开启 **Chart Style → Enable Hover**。推荐让提示的根组件能从内容或显式尺寸计算期望大小，例如使用 Border 或 Size Box。运行时可以调用 **Set Tooltip Widget Class** 更换提示，传空恢复内置样式。

自定义组件在首次命中时创建，同一连续悬停期间会复用。命中的数据点、标签或数值变化时，接口会收到新数据；指针在同一类目内移动时只更新浮层位置。留空、类未实现接口或无法创建时使用内置提示。

## 示例工程与回归验证

- 插件内容目录 `/LBCharts/LineChart` 包含普通折线、平滑折线和面积图的三个 Widget Blueprint。在内容浏览器开启 **Show Plugin Content** 即可找到。
- `/LBCharts/ToolTip/WBP_ChartTooltip` 是自定义提示的蓝图示例。`/LBCharts/WBP_Preview` 引用了它，示例工程的 `/Game/NewMap` 在运行时把预览挂到视口。
- 示例工程不默认捕获或锁定鼠标。接入其他项目时，确认图表的 Visibility 为 **Visible**，并保证当前输入模式能将鼠标事件交给 UMG。

检查提示时，可以先运行 `NewMap` 查看自定义提示，再将 **Tooltip Widget Class** 清空，对照内置提示。依次移动到纵轴附近、首尾点和绘图区外；用缺失值、视口边缘和开启裁切的父容器覆盖额外场景。移动和切换样式时检查标签与数值是否匹配，提示是否能收起，位置是否仍在视口内。

本版通过 UE 5.4.4 的编辑器目标构建和 `CompileAllBlueprints` 检查。独立游戏的自动验证覆盖了首尾数据回调、同类目内移动、悬停时更新数据、运行时切换提示类和视口边缘定位。三种图表的完整 PIE 交互回归见[待办事项](../../TODO.md)。
