# LB Charts 技术说明

LB Charts 是面向 Unreal Engine 5.4 的运行时插件。**LB Line Chart** 提供普通折线、平滑折线和面积图。**LB Multi-Series Line Chart** 提供使用共享横轴的多系列图，可配置堆叠折线、堆叠面积和渐变堆叠面积。两者共用坐标轴、绘图区、路径采样、面积网格和 Tooltip 浮层。提示可以使用插件内置的 Slate 样式，也可以由单独的 Widget Blueprint 绘制。

## 模块与绘制流程

| 模块或类型 | 职责 |
| --- | --- |
| [`ULBLineChart`](Source/LBCharts/Public/LBLineChart.h) | 向 Designer 和蓝图公开数据、插值方式、样式和提示类。通过 `RebuildWidget` 创建 Slate 控件，并通过 `SynchronizeProperties` 和 Blueprint setter 同步配置 |
| [`FCategoryAxis` 和 `FValueAxis`](Source/LBCharts/Public/LBChartAxis.h) | 计算分类位置、最近类目、数值刻度和屏幕映射，供绘制和交互复用 |
| [`SLBLineChart`](Source/LBCharts/Private/LineChart/SLBLineChart.cpp) | 计算绘图区，绘制图形与高亮，处理鼠标命中并管理提示浮层 |
| [`ILBChartTooltip` 和 `FLBChartHoverData`](Source/LBCharts/Public/LBChartTooltip.h) | 定义可由蓝图实现的提示接口，以及选中数据点的索引、标签和原始数值 |
| [`ULBMultiSeriesLineChart`](Source/LBCharts/Public/LineChart/LBMultiSeriesLineChart.h) | 提供共享类目、系列样式、堆叠开关和基础图例 |
| [`FStackedLineData`](Source/LBCharts/Private/LineChart/LBStackedLineData.cpp) | 将系列原始值转换为共用样本上的上下边界，保留有效类目区间和累计量程 |
| [`ILBMultiSeriesLineTooltip`](Source/LBCharts/Public/LineChart/LBMultiSeriesLineTooltip.h) | 向多系列提示蓝图传递一个类目下的有效系列及原始数值 |

折线类实现放在 `Private/LineChart`，新折线组件的公开接口放在 `Public/LineChart`。`Private/Common` 放两种图表共同使用的轴、布局、路径和浮层。已有公开头文件保留原入口，避免调整项目已有的 C++ include 路径。

每个数据点由 `FText Label` 和 `float Value` 组成。X 轴按数组顺序等距排布，单点居中。Y 轴把所有有限值和零纳入范围，再生成等距刻度。非有限值保留类目位置，并将连续的绘制路径断开。

普通折线直接连接同一段内的有效点。平滑折线使用分段 Hermite 插值，曲线经过原始数据点，并限制在该段两端的数值范围内。面积模式复用折线路径或插值路径，把相邻采样点与零基线之间的区域拆成三角形；跨越零基线时在交点分段。

## 多系列堆叠

堆叠按系列数组顺序，在每个采样位置把当前系列原始贡献累加到下层累计值上。下层累计值是该层填充的下边界，叠加后是线条和填充的上边界。Y 轴以累计样本的最大值计算，Tooltip 仍读取原始值。平滑模式使用相同的 X 采样位置先独立插值各系列的贡献，再逐层累加，使下层上边界与相邻上层的下边界使用同一数值。关闭堆叠时各系列以零为基线。

首版支持非负值。显式缺失、短数组中未提供的项、非有限值和负值视为缺失，零仍是有效数据。缺失处该系列的线和面积断开，其余系列继续绘制。平滑模式下，缺失段的累计贡献在有效端点与零之间过渡，让更高的有效系列连续。上下渐变按各系列可绘制填充的整体高度取色，并通过顶点颜色插值。

多系列提示继续复用同一个视口浮层，数据接口返回类目与有值的系列列表。单系列的 `UpdateChartTooltip` 和多系列的 `UpdateMultiSeriesLineTooltip` 各自接收对应的数据结构。

所有系列共用 `ChartStyle` 的描边开关、线宽、数据标记开关和填充方式。系列只设置名称、数值和颜色。图例的绘制和鼠标命中共用同一套布局。点击图例后，图表保留原始系列索引，并从派生边界、Y 轴量程和悬停数据中移除隐藏系列。即使全部隐藏，图例仍保留，可以重新打开任意系列。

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

## 柱状图与折柱混合

[LBBarData.cpp](Source/LBCharts/Private/BarChart/LBBarData.cpp) 按数值轴及组名分配柱槽，在每个类目为每槽维护正负累计边界。空值和零值不会生成矩形，零值保留在 Tooltip 数据中。每个方向最后一个有面积的段标为外端，点击图例后重新生成槽、外端和量程。半圆外端使用柱宽的一半作为半径，短段沿柱长缩放，裁切边与堆叠接缝对齐。

[LBBarPlot.cpp](Source/LBCharts/Private/BarChart/LBBarPlot.cpp) 使用公共数值轴和居中分类轴计算布局。竖柱用 X 类目、横柱用 Y 类目。折柱混合使用同一组类目带和绘图区，左右轴分别构建，折线按系列绑定轴映射，缺失处断线。普通柱、横柱与混合图共享绘制、图例和提示生命周期。

## 饼图

[LBPieData.cpp](Source/LBCharts/Private/PieChart/LBPieData.cpp) 根据可见正数权重构建扇区。普通模式按权重分配角度，玫瑰模式等角度分配并按权重调整外径。圆角使用同时与径向边和内外圆弧相切的圆弧，并按屏幕尺寸在圆角处分配采样点。Slate 将射线与轮廓交点组成三角带，鼠标命中使用相同的轮廓。外部标签按左右分列、按纵向排布，折线引导独立于图例和标签显示。

启用 **Show Center Label on Hover** 后，环心显示命中扇区的完整名称。布局使用字体测量结果和环洞直径计算缩放，文本居中放置。

## 填充边缘抗锯齿

[LBChartPath.cpp](Source/LBCharts/Private/Common/LBChartPath.cpp) 在面积和扇区的三角网格内侧生成约一个屏幕像素宽的过渡带。网格外轮廓渐变至透明，堆叠面积和相邻扇区的共用边界在两侧过渡到相同的混合色和不透明度。半径不同的相邻扇区按接触区间混色，露出的部分过渡到透明。像素宽度按 Slate 绘制变换计算，组件缩放后仍可保留过渡。

## 雷达图与漏斗图

[LBRadarChart.cpp](Source/LBCharts/Private/RadarChart/LBRadarChart.cpp) 从 12 点方向逆时针等角布轴。每轴将数值按自己的最小值和最大值归一化为半径比例。用抗锯齿线段绘制辐射轴和多边形网格，再用公共填充网格绘制各系列的半透明多边形。悬停优先命中最近的轮廓，重叠区域取绘制顺序最靠上的系列。

[LBFunnelChart.cpp](Source/LBCharts/Private/FunnelChart/LBFunnelChart.cpp) 根据可见阶段计算排序和等高布局。相邻阶段的宽度决定梯形两端，末端使用最小宽度。绘制几何也用于命中判断，梯形之外及阶段间隙不触发目标。排序保留同值阶段的输入顺序。

两者复用 [SLBItemChart.cpp](Source/LBCharts/Private/Common/SLBItemChart.cpp) 组织图例、标签和视口提示。该控件用实际尺寸计算绘制和命中区域，并把几何交给公共填充网格。

## 示例工程与回归验证

- 插件内容目录 `/LBCharts/LineChart` 包含普通折线、平滑折线和面积图的三个 Widget Blueprint。在内容浏览器开启 **Show Plugin Content** 即可找到。
- `/LBCharts/LineChart/WBP_ChartTooltip` 是单系列提示的蓝图示例。`/LBCharts/WBP_Preview` 引用了它，示例工程的 `/Game/NewMap` 在运行时把预览挂到视口。
- `/LBCharts/LineChart/Stacked/WBP_StackedChartTooltip` 是多系列提示的蓝图示例，可为堆叠图设置为 **Tooltip Widget Class**。
- 示例工程不默认捕获或锁定鼠标。接入其他项目时，确认图表的 Visibility 为 **Visible**，并保证当前输入模式能将鼠标事件交给 UMG。

检查提示时，可以先运行 `NewMap` 查看自定义提示，再将 **Tooltip Widget Class** 清空，对照内置提示。依次移动到纵轴附近、首尾点和绘图区外；用缺失值、视口边缘和开启裁切的父容器覆盖额外场景。移动和切换样式时检查标签与数值是否匹配，提示是否能收起，位置是否仍在视口内。

本版通过 UE 5.4.4 的编辑器目标构建和 `CompileAllBlueprints` 检查。独立游戏的自动验证覆盖了首尾数据回调、同类目内移动、悬停时更新数据、运行时切换提示类和视口边缘定位。三种图表的完整 PIE 交互回归见[待办事项](../../TODO.md)。

多系列的 `LBCharts.LineChart.StackedData` 自动化测试覆盖边界共用、缺失段、零值和取消堆叠。三个新预设和三个单系列示例在 PIE 与独立游戏中验证了首尾类目和自定义提示，独立游戏截图同时检查了面积接缝、渐变和默认提示换侧。

`LBCharts.BarChart.SignedStacks` 覆盖正负栈、独立槽、隐藏后的外端和双轴范围。`LBCharts.PieChart.Slices` 覆盖比例、间隙、半环、玫瑰半径和图例过滤。七个柱状图与六个饼图预设在 PIE 和独立游戏窗口中走过真实 Slate 命中路径，验证内置浮层、自定义提示数据和图例切换，并检查了运行时截图。
