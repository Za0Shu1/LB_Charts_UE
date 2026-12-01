# LB Charts 图表实现与使用

LB Charts 是 UE 5.4 的 Runtime 插件。UMG 负责编辑、布局和蓝图调用，图表内容由 Slate 绘制。当前组件支持分类 X 轴、数值 Y 轴的单系列折线及面积图。

## 在 UMG 里查看折线图

在内容浏览器打开 `Content/Charts`，双击预览资产，在 **Designer** 的 **Hierarchy** 里选中根组件 `LineChart`。在 **Details → Chart** 修改 **Interpolation**，可在 **Linear** 和 **Smooth** 之间切换，同一组数据会按选定模式重绘。

| Widget Blueprint | 默认模式 | 周一至周日的数据 |
| --- | --- | --- |
| `WBP_LBLineChart` | `Linear`，开启数据点 | 150、230、224、218、135、147、260 |
| `WBP_LBLineChartSmooth` | `Smooth`，关闭数据点 | 820、932、901、934、1290、1330、1320 |
| `WBP_LBAreaChart` | `Linear`，开启面积填充 | 820、932、901、934、1290、1330、1320 |

示例数据来自 Apache ECharts。[基础折线图](https://echarts.apache.org/examples/zh/editor.html?c=line-simple) · [基础平滑折线图](https://echarts.apache.org/examples/zh/editor.html?c=line-smooth) · [基础面积图](https://echarts.apache.org/examples/zh/editor.html?c=area-basic)

在自己的 Widget Blueprint 中，从 **Palette → LB Charts** 拖入 **LB Line Chart**，按需要设置父容器的布局。组件的期望尺寸为 640 × 360 Slate 单位，实际绘制区域随父容器分配的尺寸调整。

| Details 属性 | 用途 |
| --- | --- |
| **Data** | 每项包含 `Label` 和 `Value`，按数组顺序排列到 X 轴 |
| **Interpolation** | 选择普通折线 `Linear` 或平滑折线 `Smooth` |
| **Chart Style** | 设置背景、线色、线宽、数据点开关及大小、坐标轴和标签颜色、字号、网格开关及颜色。背景 Alpha 设为 0 可透出父级背景 |
| **Chart Style → Show Area Fill** | 勾选后填充线条和零值基线之间的区域，可与两种插值方式搭配。默认关闭 |
| **Chart Style → Area Fill Color** | 设置填充颜色，Alpha 控制透明度 |
| **Chart Style → Enable Hover** | 鼠标在绘图区内时显示最近类目的参考线、高亮点、标签和数值。默认开启 |

运行时，在 Graph 中用 `LineChart` 的组件引用调用 `Set Chart Data`、`Set Interpolation` 或 `Set Chart Style`。切换面积填充时，可用 `Set Members in LB Line Chart Style` 更新现有样式里的 `Show Area Fill` 和 `Area Fill Color`，再传给 `Set Chart Style`。`Set Chart Data` 接收 `LB Line Chart Point` 数组，可以用 `Make LB Line Chart Point` 组装每个点。

在 PIE 或游戏里预览悬停时，确保图表的 **Visibility** 为 **Visible**，鼠标可与 UMG 交互。悬停按 X 轴选取最近类目，遇到缺失值、移出绘图区或离开控件时隐藏提示。即使普通数据点已关闭，悬停的数据点也会高亮。

## 公共坐标轴

[LBChartAxis.h](Source/LBCharts/Public/LBChartAxis.h) 提供 `LBCharts` 模块的公共 C++ API。轴计算与 Slate 绘制分开，其他图表通过同一接口计算刻度、位置和鼠标命中。

| 类型 | 用途 |
| --- | --- |
| `LBCharts::FValueAxis` | `Build` 根据数据范围和期望刻度数生成等距刻度。`Map` 把数据值映射到输出坐标，屏幕 Y 轴可传入从底到顶的范围。需要零基线时，将零纳入传入的数据范围 |
| `LBCharts::FCategoryAxis` | `GetPosition`、`GetSpacing` 提供类目位置和间距，`FindNearestIndex` 将光标坐标转成类目索引。折线使用两端对齐，柱状图可开启区间居中并用间距确定柱宽 |

## 折线图的实现

- [ULBLineChart](Source/LBCharts/Public/LBLineChart.h) 是放在 UMG Palette 里的原生 `UWidget`。它在 `RebuildWidget` 中创建 Slate 控件，在 `SynchronizeProperties` 中同步 Designer 配置。蓝图 setter 会更新 Slate 并触发重绘。
- [SLBLineChart](Source/LBCharts/Private/SLBLineChart.cpp) 在 `OnPaint` 中用 `MakeBox` 绘制背景和圆形数据点，用 `MakeText` 绘制刻度标签。它将零和所有有限数值纳入 Y 轴范围，根据绘图区高度给公共数值轴传入期望刻度数。X 轴按类别等距排布，空间不足时跳过会重叠的标签。
- `Linear` 模式把数据映射为 Slate 局部坐标后，通过抗锯齿的 `MakeLines` 逐点连接。
- `Smooth` 模式对连续数据做分段三次 Hermite 插值。相邻斜率同号时用调和平均值作为切线，斜率变号或相邻点等高时将切线设为零，使曲线经过原始点并保持在该段两端的数值范围内。对曲线分段采样后仍用 `MakeLines` 提交。仅有两个连续有效点时画直线。
- 面积填充复用线条的绘制路径，将每个采样点投影到零值基线，再用 `MakeCustomVerts` 把相邻点和投影之间的区域画成三角网格。路径穿过零值时在交点拆分网格，正值填在基线上方，负值填在下方。缺失数据处留空，网格线和折线绘制在填充之上。
- 悬停通过 Slate 的 `OnMouseMove` 和 `OnMouseLeave` 更新指针位置。绘制时以控件几何把屏幕坐标转为局部坐标，用公共分类轴查找最近的类目。提示框靠近指针，接近控件边缘时翻转并限制在控件内。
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
