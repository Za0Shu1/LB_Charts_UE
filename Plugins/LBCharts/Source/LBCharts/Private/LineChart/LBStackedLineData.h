#pragma once

#include "LineChart/LBMultiSeriesLineChart.h"

namespace LBCharts
{
struct FStackedColumn
{
	double Lower;
	double Upper;
};

struct FStackedSeries
{
	TArray<TOptional<float>> Values;
	TArray<FStackedColumn> Columns;

	// 类目下标范围，包含两个端点。孤立有效点也保留。
	TArray<FIntPoint> Runs;
	double FillMin = 0.0;
	double FillMax = 0.0;
};

struct FStackedLineData
{
	void Build(int32 CategoryCount, TArrayView<const FLBLineChartSeries> Series, bool bStack, bool bSmooth,
		const TSet<int32>& HiddenSeries = {});

	int32 Steps = 1;
	double Max = 0.0;
	TArray<FStackedSeries> Series;
};
}
