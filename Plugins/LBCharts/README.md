# LB Charts 图表实现与使用

LB Charts 是 UE 5.4 的 Runtime 插件。UMG 负责编辑、布局和蓝图调用，图表内容由 Slate 绘制。折线类组件位于 UMG Palette 的 **LB Charts - Line Charts**，支持单系列折线和面积图，以及多系列堆叠折线、堆叠面积和渐变堆叠面积图。

## 在 UMG 里查看折线图

在内容浏览器开启 **Show Plugin Content** 后打开插件的 `/LBCharts/LineChart` 目录，双击示例资产，在 **Designer** 的 **Hierarchy** 里选中根组件 `LineChart`。在 **Details → Chart** 修改 **Interpolation**，可在 **Linear** 和 **Smooth** 之间切换，同一组数据会按选定模式重绘。

| Widget Blueprint | 默认模式 | 周一至周日的数据 |
| --- | --- | --- |
| `WBP_LBLineChart` | `Linear`，开启数据点 | 150、230、224、218、135、147、260 |
| `WBP_LBLineChartSmooth` | `Smooth`，关闭数据点 | 820、932、901、934、1290、1330、1320 |
| `WBP_LBAreaChart` | `Linear`，开启面积填充 | 820、932、901、934、1290、1330、1320 |

示例数据来自 Apache ECharts。[基础折线图](https://echarts.apache.org/examples/zh/editor.html?c=line-simple) · [基础平滑折线图](https://echarts.apache.org/examples/zh/editor.html?c=line-smooth) · [基础面积图](https://echarts.apache.org/examples/zh/editor.html?c=area-basic)

在自己的 Widget Blueprint 中，从 **Palette → LB Charts - Line Charts** 拖入 **LB Line Chart**，按需要设置父容器的布局。组件的期望尺寸为 640 × 360 Slate 单位，实际绘制区域随父容器分配的尺寸调整。

| Details 属性 | 用途 |
| --- | --- |
| **Data** | 每项包含 `Label` 和 `Value`，按数组顺序排列到 X 轴 |
| **Interpolation** | 选择普通折线 `Linear` 或平滑折线 `Smooth` |
| **Chart Style** | 设置背景、线色、线宽、数据点开关及大小、坐标轴和标签颜色、字号、网格开关及颜色。背景 Alpha 设为 0 可透出父级背景 |
| **Chart Style → Show Area Fill** | 勾选后填充线条和零值基线之间的区域，可与两种插值方式搭配。默认关闭 |
| **Chart Style → Area Fill Color** | 设置填充颜色，Alpha 控制透明度 |
| **Chart Style → Enable Hover** | 鼠标在绘图区内或靠近左右边缘时，显示最近类目的参考线、高亮点、标签和实际数值。默认开启 |
| **Tooltip Widget Class** | 可选，使用实现 `LB Chart Tooltip` 接口的 Widget Blueprint。留空时使用内置提示 |

运行时，在 Graph 中用 `LineChart` 的组件引用调用 `Set Chart Data`、`Set Interpolation` 或 `Set Chart Style`。切换面积填充时，可用 `Set Members in LB Line Chart Style` 更新现有样式里的 `Show Area Fill` 和 `Area Fill Color`，再传给 `Set Chart Style`。`Set Chart Data` 接收 `LB Line Chart Point` 数组，可以用 `Make LB Line Chart Point` 组装每个点。

在 PIE 或游戏里预览悬停时，图表的 **Visibility** 应为 **Visible**，鼠标需能与 UMG 交互。示例工程默认不捕获鼠标。在会捕获鼠标的游戏中，需要在进入图表界面时切换到合适的 UI 输入模式。

悬停按 X 轴选取最近类目。绘图区左右各延伸 12 个 Slate 单位的命中范围，因此指针略偏出纵轴时仍可选中首点。纵向移出绘图区、遇到缺失值或离开控件时，提示会隐藏。即使普通数据点已关闭，悬停的数据点也会高亮。

## 自定义悬停提示

1. 创建一个 Widget Blueprint，如 `WBP_ChartTooltip`。用 Border、Size Box 或其他能计算期望尺寸的根组件布局提示内容。
2. 在 **Class Settings → Implemented Interfaces** 添加 **LB Chart Tooltip**。在 Graph 中添加 **Event Update Chart Tooltip**，用 **Break LB Chart Hover Data** 读取 **Index**（从 0 开始）、**Label** 和 **Value**（原始浮点数），再更新自己的 Text Block。
3. 回到图表的 Widget Blueprint，在 Designer 选中 **LB Line Chart**，将 **Details → Chart → Tooltip Widget Class** 设为 `WBP_ChartTooltip`。保持 **Enable Hover** 开启，在 PIE 中移动鼠标查看效果。运行时也可以通过 **Set Tooltip Widget Class** 更换样式，传空会切回内置提示。

提示初次显示、切换数据点，或该点的数据发生变化时，图表会调用接口。鼠标在同一类目内移动时，图表只移动提示。自定义组件由图表挂到视口，沿用内置提示的边缘避让和隐藏逻辑，且不会拦截鼠标事件。

插件内可参考 `/LBCharts/LineChart/WBP_ChartTooltip`。打开示例工程的 `/Game/NewMap` 运行，即可查看 `/LBCharts/WBP_Preview` 使用该提示的效果。绘制、命中与提示生命周期见[图表技术说明](TECHNICAL.md)。

## 在 UMG 里配置多系列堆叠图

在 **Palette → LB Charts - Line Charts** 拖入 **LB Multi-Series Line Chart**，即可看到周一至周日的三组默认数据。可在 **Categories** 和 **Series** 替换共享类目、系列名称、色彩和按类目下标对齐的 **Values**。运行时可调用 **Set Chart Data** 一次更新类目和系列。系列数组决定堆叠与图例的顺序。每个值的 **Has Value** 可单独关闭，数值为零且开启该选项时仍然是有效值。

| Chart Style 属性 | 用途 |
| --- | --- |
| **Stack Series** | 开启后按系列顺序逐层累计。例如同一类目的 A 为 120、B 为 220，B 的线画在 340，B 的面积填在 120 到 340。关闭后各条线按原始值绘制，面积从零填起。Tooltip 始终显示原始值 |
| **Show Line / Line Thickness** | 同时控制所有系列的描边和线宽 |
| **Show Markers** | 同时显示或隐藏各系列的普通数据标记。悬停高亮点独立显示 |
| **Fill** | 在整张图上启用 **Solid** 纯色或 **Vertical Gradient** 上下渐变。默认 **None**。每层颜色取自该系列的 **Fill Color**，渐变底色取自 **Gradient Bottom Color** |
| **Show Legend** | 显示或隐藏整组图例 |
| **Enable Legend Toggle** | 控制图例能否点击，默认开启。在 PIE 或游戏中点击图例可隐藏或恢复对应系列。隐藏项变淡，图表按可见系列重新计算堆叠和量程 |

在内容浏览器中开启 **Show Plugin Content**，到 `/LBCharts/LineChart/Stacked` 打开以下预设。三个资产的根组件均为 **LB Multi-Series Line Chart**，可以查看或直接复用其 Details 配置。需要运行时查看时，将相应 Widget Blueprint 加入自己的 UMG，或在关卡蓝图中用 **Create Widget → Add to Viewport** 显示它。

| 预设 | 配置 |
| --- | --- |
| `WBP_LBStackedLineChart` | 开启堆叠和描边，`Fill = None` |
| `WBP_LBStackedAreaChart` | 开启堆叠和描边，`Fill = Solid` |
| `WBP_LBGradientStackedAreaChart` | 开启堆叠与平滑插值，`Fill = Vertical Gradient`，各系列设置 `Fill Color` 和 `Gradient Bottom Color`，关闭描边和普通标记 |

多系列图默认按最近类目显示各系列的名称、色块和原始值。要换成自己的提示，给 Widget Blueprint 添加 **LB Multi Series Line Tooltip** 接口，实现 **Update Multi Series Line Tooltip**，再将它选入图表的 **Tooltip Widget Class**。接口返回类目和 `Series Values`，每项有系列索引、名称、颜色和原始值。可参考 `/LBCharts/LineChart/Stacked/WBP_StackedChartTooltip`。设为空会恢复内置提示。

## 公共坐标轴

[LBChartAxis.h](Source/LBCharts/Public/LBChartAxis.h) 提供 `LBCharts` 模块的公共 C++ API。轴计算与 Slate 绘制分开，其他图表通过同一接口计算刻度、位置和鼠标命中。

| 类型 | 用途 |
| --- | --- |
| `LBCharts::FValueAxis` | `Build` 根据数据范围和期望刻度数生成等距刻度。`Map` 把数据值映射到输出坐标，屏幕 Y 轴可传入从底到顶的范围。需要零基线时，将零纳入传入的数据范围 |
| `LBCharts::FCategoryAxis` | `GetPosition`、`GetSpacing` 提供类目位置和间距，`FindNearestIndex` 将光标坐标转成类目索引。折线使用两端对齐，柱状图可开启区间居中并用间距确定柱宽 |

## 折线图的实现

- [ULBLineChart](Source/LBCharts/Public/LBLineChart.h) 是放在 UMG Palette 里的原生 `UWidget`。它在 `RebuildWidget` 中创建 Slate 控件，在 `SynchronizeProperties` 中同步 Designer 配置。蓝图 setter 会更新 Slate 并触发重绘。
- [SLBLineChart](Source/LBCharts/Private/LineChart/SLBLineChart.cpp) 在 `OnPaint` 中用 `MakeBox` 绘制背景和圆形数据点，用 `MakeText` 绘制刻度标签。它将零和所有有限数值纳入 Y 轴范围，根据绘图区高度给公共数值轴传入期望刻度数。X 轴按类别等距排布，空间不足时跳过会重叠的标签。
- `Linear` 模式把数据映射为 Slate 局部坐标后，通过抗锯齿的 `MakeLines` 逐点连接。
- `Smooth` 模式对连续数据做分段三次 Hermite 插值。相邻斜率同号时用调和平均值作为切线，斜率变号或相邻点等高时将切线设为零，使曲线经过原始点并保持在该段两端的数值范围内。对曲线分段采样后仍用 `MakeLines` 提交。仅有两个连续有效点时画直线。
- 面积填充复用线条的绘制路径，将每个采样点投影到零值基线，再用 `MakeCustomVerts` 把相邻点和投影之间的区域画成三角网格。路径穿过零值时在交点拆分网格，正值填在基线上方，负值填在下方。缺失数据处留空，网格线和折线绘制在填充之上。
- 悬停在 Slate 鼠标事件中用桌面坐标下的控件几何进行命中，并与绘制共用绘图区布局。参考线和数据点由图表绘制，提示框挂到游戏视口浮层，可超出图表和父容器的裁切范围。靠近视口边缘时，提示框会换侧并限制在视口内。
- 空数据仅绘制背景。单点居中放在 X 轴，开启数据点时可见。非有限数值保留类别位置并断开曲线。样式、数据和插值方式的更新均通过 Slate 的 Paint 失效机制重绘。

## 其他图表的实现设计

这里将原需求中的“三点图”按散点图理解。后续每种图表对应一个原生 UMG 组件和一个可在 Designer 打开的 Widget Blueprint 示例，沿用数据和样式分开配置的方式。

| 图表 | 数据和样式 | Slate 绘制方式 |
| --- | --- | --- |
| 折线及面积图（已实现） | 分类标签、数值、插值方式、线宽、点、网格及面积填充 | 分类和数值映射到局部坐标，绘制线段或 Hermite 曲线采样，按需填充至零值基线 |
| 柱状图 | 分类、一个或多个系列的数值、柱宽、间距、分组或堆叠规则 | 复用直角坐标轴逻辑。计算每根柱在所属类别中的 X 区间，用 `MakeBox` 从零基线画到数值高度。堆叠时分别累加正值和负值 |
| 饼图 | 名称、非负权重、颜色、起始角和内半径 | 按权重占比分配圆心角，离散圆弧后用 `MakeCustomVerts` 提交扇形三角网格。内半径大于零时用内外两圈顶点绘制环形 |
| 散点图 | 数值 X 和 Y、点大小、颜色或系列 | 分别计算 X 和 Y 量程并映射到绘图区。少量点可用圆形画刷，大量点可合批为 Slate 顶点网格 |
| 雷达图 | 维度名称及各自量程、各系列数值、描边和填充 | 以中心向外等角布轴，将数值按各维度量程归一化后映射到半径。用 `MakeLines` 绘制网格和闭合轮廓，用 `MakeCustomVerts` 绘制填充 |
