# LB Charts 图表实现与使用

LB Charts 是 UE 5.4 的 Runtime 插件。UMG 负责编辑、布局和蓝图调用，图表内容由 Slate 绘制。折线类组件位于 UMG Palette 的 **LB Charts - Line Charts**，支持单系列折线和面积图，以及多系列堆叠折线、堆叠面积和渐变堆叠面积图。

## Preview 总览

在内容浏览器开启 **Show Plugin Content**，打开 `/LBCharts/WBP_Preview`。运行 `/Game/NewMap` 后，预览自动显示在视口中，可用鼠标滚轮对照 21 种配置并测试提示。普通折线卡片使用默认原生控件，其余卡片引用对应的 Widget Blueprint，可在各预设的 Designer 修改配置。

| UMG Palette 原生组件 | 配置出的预设 |
| --- | --- |
| **LB Line Chart** | 普通折线、平滑折线、单系列面积 |
| **LB Multi-Series Line Chart** | 堆叠折线、堆叠面积、渐变堆叠面积 |
| **LB Bar Chart** | 基础竖柱、刻度对齐、背景轨道、堆叠柱、圆角堆叠柱、横向分组条形 |
| **LB Line & Bar Chart** | 独立双轴折柱混合组件，系列可配置绘制类型和绑定轴 |
| **LB Pie Chart** | 实心饼、圆角环形、环形、半环、带间隙的环形、玫瑰图 |
| **LB Radar Chart** | 多系列多边形雷达图 |
| **LB Funnel Chart** | 垂直居中漏斗图 |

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

## 在 UMG 里配置柱状图和折柱混合

在 **Palette → LB Charts - Bar Charts** 选择 **LB Bar Chart** 或 **LB Line & Bar Chart**。两者都自带默认数据。开启 **Show Plugin Content** 后，可在 `/LBCharts/BarChart` 双击下列预设，在 Designer 选中根组件 `Chart` 修改 Details。把预设加入 UMG 或用 **Create Widget → Add to Viewport** 后，可在 PIE 或独立游戏窗口交互。

| 子目录 | Widget Blueprint | 配置 |
| --- | --- | --- |
| `Basic` | `WBP_LBBarChart` | 单系列竖柱 |
| `Basic` | `WBP_LBBarChartTickAlign` | 开启类目刻度，刻度、标签和柱中心对齐 |
| `Basic` | `WBP_LBBarChartBackground` | 开启背景轨道 |
| `Stacked` | `WBP_LBStackedBarChart` | 同组堆叠，不同组及独立系列并排 |
| `Stacked` | `WBP_LBRoundedStackedBarChart` | 正负栈的可见外端采用半圆封顶，示例包含零值和缺失项 |
| `Horizontal` | `WBP_LBHorizontalBarChart` | 两组横向条形，首个类目位于底部 |
| `Combo` | `WBP_LBLineBarChart` | 两组左轴柱与一条右轴折线 |

示例参考 Apache ECharts。[基础柱状图](https://echarts.apache.org/examples/zh/editor.html?c=bar-simple) · [刻度对齐](https://echarts.apache.org/examples/zh/editor.html?c=bar-tick-align) · [背景轨道](https://echarts.apache.org/examples/zh/editor.html?c=bar-background) · [堆叠柱](https://echarts.apache.org/examples/zh/editor.html?c=bar-stack) · [圆角堆叠柱](https://echarts.apache.org/examples/zh/editor.html?c=bar-stack-borderRadius) · [横向条形图](https://echarts.apache.org/examples/zh/editor.html?c=bar-y-category) · [折柱混合](https://echarts.apache.org/examples/zh/editor.html?c=mix-line-bar)

- **Categories / Series** 共享类目按数组下标对齐。系列设置名称、颜色、数值和可选的 `Stack Group`。同组的正负贡献从零分别累加。关闭 **Has Value** 或不填写该项可留空，填零时 Tooltip 仍显示 0。
- **Orientation / Chart Style** 柱状图可切换竖向或横向。图表样式配置柱群宽度、柱间距、圆角、轨道、类目刻度、图例和悬停。开启 **Semicircular Ends** 后，柱宽决定可见外端的半圆半径。外层数据段太短时，圆弧沿柱长压缩，以准确保留数值长度。
- **Kind / Axis** 折柱混合的各系列可独立选 `Bar` 或 `Line`，绑定 `Left` 或 `Right` 数值轴。两轴分别生成量程和刻度，可配置不同单位。
- **Tooltip Widget Class** 留空使用内置浮层。自定义提示沿用 **LB Multi Series Line Tooltip** 接口，可直接复用 `WBP_StackedChartTooltip`。悬停按类目返回所有可见系列的原始值。

运行时可用 **Set Chart Data**、**Set Chart Style** 和 **Set Tooltip Widget Class** 更新图表，普通柱图另外提供 **Set Orientation**，折柱混合提供 **Set Axis Units**。

## 在 UMG 里配置饼图

在 **Palette → LB Charts - Pie Charts** 拖入 **LB Pie Chart**。数据项分别设置名称、正数权重和颜色。运行时可调用 **Set Chart Data**、**Set Chart Style** 和 **Set Tooltip Widget Class**。预设位于 `/LBCharts/PieChart`。

| Widget Blueprint | 配置 |
| --- | --- |
| `WBP_LBPieChart` | 实心饼图，外部标签和折线引导 |
| `WBP_LBRoundedDoughnutChart` | 带圆角和边线的环形，悬停在环中心显示名称 |
| `WBP_LBDoughnutChart` | 环形，悬停在环中心显示名称 |
| `WBP_LBHalfDoughnutChart` | 180° 半环，外部标签和折线引导 |
| `WBP_LBGapDoughnutChart` | 5° 扇区间隙和圆角 |
| `WBP_LBRoseChart` | 等角扇区按权重改变半径，图例位于底部 |

示例参考 Apache ECharts。[基础饼图](https://echarts.apache.org/examples/zh/editor.html?c=pie-simple) · [圆角环形](https://echarts.apache.org/examples/zh/editor.html?c=pie-borderRadius) · [环形图](https://echarts.apache.org/examples/zh/editor.html?c=pie-doughnut) · [半环形](https://echarts.apache.org/examples/zh/editor.html?c=pie-half-donut) · [扇区间隙](https://echarts.apache.org/examples/zh/editor.html?c=pie-padAngle) · [玫瑰图](https://echarts.apache.org/examples/zh/editor.html?c=pie-roseType-simple)

| Chart Style 属性 | 用途 |
| --- | --- |
| **Layout / Start Angle / Sweep Angle** | 按权重分配角度或使用等角度玫瑰布局。起始角从 12 点方向顺时针计算，扫角 180° 可生成半环 |
| **Inner Radius Ratio / Outer Radius Ratio** | 内径比为 0 时画实心饼，外径比控制图形占用的可用半径 |
| **Gap Angle / Corner Radius / Border Width / Border Color** | 独立设置扇区间隔、圆角和描边 |
| **Label Position** | 为 `Hidden`、`Inside` 或 `Outside`。空间紧张时跳过放不下的标签 |
| **Show Label Lines** | 控制外部标签的折线引导，关闭后仍可显示外部标签 |
| **Legend Position / Enable Legend Toggle** | 顶部、底部或隐藏图例。可单独控制点击切换，隐藏扇区后重新计算剩余比例 |
| **Enable Hover / Show Center Label on Hover** | 控制浮层和悬停时的环心标签。长名称按环洞大小缩放显示 |
| **Hover Highlight Strength** | 设置悬停扇区的颜色变化和其余扇区向背景色淡出的强度。设为 0 时仍可显示提示和环心标签 |

自定义饼图提示可在 Widget Blueprint 实现 **LB Pie Tooltip → Update Pie Tooltip**。回调提供名称、原始数值、颜色、索引和可见数据中的占比（0–100）。内置提示走同一视口浮层，鼠标进入环洞、间隙或离开扇区时收起提示。

## 雷达图

打开 `/LBCharts/RadarChart/WBP_LBRadarChart`，或从 UMG Palette 拖入 **LB Radar Chart**。在 **Indicators** 填写各维度的名称和量程，在 **Series** 配置系列名称、数据、颜色和填充透明度。每条系列的 **Values** 按维度数组的顺序填写，数值个数应等于维度数。至少需要三个维度。数值超出量程时，顶点限制在该轴的端点，悬停提示仍显示原始值。

默认预设展示预算对比。AQI 使用同一组件，在 **Indicators** 配置 AQI、PM2.5、PM10、CO 等指标的各自量程，在 **Series** 填写城市或日期的数据。**Chart Style** 可配置网格层数、颜色、线宽和标记尺寸。蓝图可调用 **Set Chart Data** 和 **Set Chart Style**。参考 [基础雷达图](https://echarts.apache.org/examples/zh/editor.html?c=radar) 和 [AQI 雷达图](https://echarts.apache.org/examples/zh/editor.html?c=radar-aqi)。

## 漏斗图

打开 `/LBCharts/FunnelChart/WBP_LBFunnelChart`，或从 UMG Palette 拖入 **LB Funnel Chart**。在 **Stages** 配置阶段名称、数值和颜色。默认从大到小排列，可在 **Sort** 切换升序或输入顺序。**Max Value** 默认 100，设置为 0 时取当前可见最大值。**Min Width Ratio**、**Max Width Ratio** 和 **Gap** 控制梯形宽度和间隔，**Show Stage Labels** 控制内部标签。阶段数值按原始单位显示在提示中，空间足够时显示阶段名称。蓝图可调用 **Set Chart Data** 和 **Set Chart Style**。参考 [基础漏斗图](https://echarts.apache.org/examples/zh/editor.html?c=funnel)。

雷达图和漏斗图均可点击图例隐藏或恢复系列。鼠标悬停显示原始数值，提示挂在游戏视口浮层。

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
| 柱状图（已实现） | 类目、系列、柱宽、间距和堆叠组 | 用分类轴安排柱群，按各数值轴映射正负栈的矩形，用 `MakeBox` 绘制 |
| 饼图（已实现） | 名称、权重、颜色、角度、内外径和标签位置 | 离散扇区内外圆弧，用 `MakeCustomVerts` 提交三角网格 |
| 散点图 | 数值 X 和 Y、点大小、颜色或系列 | 分别计算 X 和 Y 量程并映射到绘图区。少量点可用圆形画刷，大量点可合批为 Slate 顶点网格 |
