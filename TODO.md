# TODO

1.1.0 封版范围和验收入口见[版本说明](Plugins/LBCharts/RELEASE.md)。未勾选项保留为后续事项。

## 折线图和面积图的悬停提示

- [x] 修复悬停命中的坐标换算，并让示例工程默认不捕获鼠标。
- [x] 增加纵轴附近的命中范围，显示该类目的实际数值，移出命中区域或遇到缺失值时隐藏提示。
- [x] 使用独立的视口浮层显示提示，避开图表父级裁切，并在视口边缘调整位置。
- [ ] 在 PIE 和独立游戏窗口中，验证普通折线、平滑折线和面积图的悬停，覆盖首尾数据点、缺失值、视口边缘以及有裁切的 UMG 容器。

## 多系列堆叠折线和面积图

- [x] 新增一个多系列折线组件，通过配置提供[堆叠折线](https://echarts.apache.org/examples/zh/editor.html?c=line-stack)、[堆叠面积](https://echarts.apache.org/examples/zh/editor.html?c=area-stack)和[渐变堆叠面积](https://echarts.apache.org/examples/zh/editor.html?c=area-stack-gradient)三个示例。保留现有 `LB Line Chart` 及其蓝图接口。
- [x] 用共享 X 轴类目和系列数组配置数据，支持图例、线条、标记、纯色和上下渐变。首版处理非负数、真实零值和缺失值。缺失系列在对应位置留空，其余系列继续累计与显示。
- [x] 用累计范围计算 Y 轴，线条画在上边界，面积填在上下边界之间。平滑模式在相同的 X 位置插值原始贡献，再逐层累计，使相邻面积共用边界。
- [x] 按最近 X 类目展示各有效系列的名称、颜色和原始值，提供内置提示和独立的多系列 UMG 提示接口。
- [x] 折线组件和示例归入 `LineChart`，将共用的轴、绘图区、命中、路径采样、网格绘制和 Tooltip 浮层放到 `Private/Common`。已回归现有单系列示例和自定义 Tooltip 接口。
- [x] 在 PIE 和独立游戏中自动验证三个预设及首尾类目、零值、缺失值、提示原始值和视口边缘定位。通过数值测试验证累计边界和缺失段，通过独立游戏截图检查线位、面积接缝与渐变。
- [x] 统一在 Chart Style 配置描边、线宽、普通数据标记和填充方式。各系列仅维护名称、数据和颜色。
- [x] 支持点击图例隐藏和恢复系列，重新计算堆叠和 Y 轴量程。图例显示和点击交互可分别关闭。
- [ ] 后续按需支持负值分栈。

## 柱状图

按使用场景分为基础竖柱、分组与堆叠、横向条形、折柱混合。前三类由一个 `LB Bar Chart` 通过配置提供，折柱混合由独立的 `LB Line & Bar Chart` 负责。两种组件在 UMG Palette 归入 **LB Charts - Bar Charts**。代码按 `BarChart` 和 `BarChart/Combo` 归类，蓝图示例在 `/LBCharts/BarChart` 下按 `Basic`、`Stacked`、`Horizontal`、`Combo` 分目录。

### 基础竖柱

- [x] 提供[基础柱状图](https://echarts.apache.org/examples/zh/editor.html?c=bar-simple)、[刻度与标签对齐](https://echarts.apache.org/examples/zh/editor.html?c=bar-tick-align)和[带背景色的柱状图](https://echarts.apache.org/examples/zh/editor.html?c=bar-background)三个预设。X 轴为类目，Y 轴为数值，柱位于类目区间内。支持刻度对齐类目中心、配置柱宽比例和间距，以及为柱绘制可选的背景轨道。
- [x] 新拖入组件时提供可直接预览的默认数据。柱宽、间距、圆角和背景轨道放在整图样式中；系列配置维护名称、数值、颜色及堆叠分组等数据关系。

### 分组与堆叠

- [x] 提供[堆叠柱状图](https://echarts.apache.org/examples/zh/editor.html?c=bar-stack)和[圆角堆叠柱状图](https://echarts.apache.org/examples/zh/editor.html?c=bar-stack-borderRadius)预设。同一堆叠组逐层累计，不同堆叠组和未堆叠系列在同一类目内并排。正负值分别从零基线累计，数值轴覆盖两侧的实际范围。
- [x] 圆角仅绘制在每个类目中实际可见的堆叠外端，层间接缝保持平直。覆盖零值、缺失值和通过图例隐藏外层后的圆角重算。Tooltip 显示各系列原始值。

### 横向条形

- [x] 通过 `Orientation` 配置提供[横向分组条形图](https://echarts.apache.org/examples/zh/editor.html?c=bar-y-category)预设。Y 轴为类目，X 轴为数值。复用柱状图的分组、堆叠和样式配置，按 Y 类目处理标签、悬停高亮和 Tooltip。

### 折柱混合

- [x] 提供[折柱混合](https://echarts.apache.org/examples/zh/editor.html?c=mix-line-bar)预设。折线与柱共用一个类目 X 轴和同一绘图区，支持绑定左、右数值轴，以分别显示不同单位和量程。首版示例使用两组并排柱和一条折线，图例与 Tooltip 统一展示。

### 共用实现与验证

- [x] 复用现有分类轴、数值轴和 Tooltip 浮层。按实际需求提取轴布局、类目命中、图例和绘制方法，让竖柱、横柱和折柱混合共用需要的实现。柱状分组、累计和矩形计算留在柱状图模块，原有折线蓝图接口保持兼容。
- [x] 在 PIE 和独立游戏中验证七个预设。覆盖首尾类目、零值和缺失值、正负柱、同类目内并排与堆叠、圆角外端、横向命中、双轴映射、图例开关及默认和自定义 UMG Tooltip。

## 饼图

- [x] 一个组件提供实心饼、圆角环形、环形、半环、带间隙的环形和玫瑰图六个 UMG 预设。
- [x] 分别配置标签位置、外部标签折线引导和可交互图例。支持扇区悬停及视口浮层提示。
- [x] 在 PIE 和独立游戏中验证六个预设，覆盖环洞和扇区间隙命中、图例开关、默认提示和自定义提示数据。

## 曲线与填充边缘抗锯齿

- [x] 修复渐变堆叠面积图（`WBP_LBGradientStackedAreaChart`）的曲线边缘锯齿。检查外轮廓和各层共用的曲线边界，保持渐变与层间接缝连续。
- [x] 修复实心饼、环形、半环、带间隙的环形和玫瑰图的边缘锯齿。覆盖外圆弧、环洞内缘及扇区间隙，并以圆角环形作为视觉对照。
- [x] 在 `WBP_Preview` 的 PIE 和独立游戏中检查渲染，对比 1280×780 和 960×600 的独立窗口，检查相邻填充之间的白缝和重叠暗边。

## 雷达图与漏斗图

- [x] 基础雷达和 AQI 使用同一个多系列多边形雷达组件，维度各自设置量程。
- [x] 提供垂直居中漏斗图，支持阶段排序、宽度比例、间隔和内部标签。
- [x] 每种图提供一个 UMG 预设，收录到 `WBP_Preview`。
