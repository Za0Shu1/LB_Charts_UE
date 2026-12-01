#pragma once

#include "BarChart/LBBarChart.h"

namespace LBCharts
{
struct FBarPlotSeries
{
	FLBBarSeries Data;
	bool bLine = false;
	bool bRightAxis = false;
};

struct FBarSegment
{
	double Start;
	double End;
	int32 SeriesIndex;
	int32 Slot;
	bool bOuterEnd = false;
};

const FLBBarValue* FindBarValue(const FBarPlotSeries& Series, int32 Category);

struct FBarData
{
	TArray<TArray<FBarSegment>> Categories;
	FVector2D Ranges[2] = {FVector2D::ZeroVector, FVector2D::ZeroVector};
	int32 SlotCount = 0;
	bool bHasRightAxis = false;

	void Build(int32 Count, TArrayView<const FBarPlotSeries> Series, const TSet<int32>& Hidden);
};
}
