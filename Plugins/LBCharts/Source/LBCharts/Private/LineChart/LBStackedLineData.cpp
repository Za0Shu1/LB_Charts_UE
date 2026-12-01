#include "LBStackedLineData.h"

#include "../Common/LBChartPath.h"

namespace LBCharts
{
namespace
{
TOptional<float> ReadValue(TArrayView<const FLBLineSeriesValue> Values, int32 Index)
{
	if (Values.IsValidIndex(Index) && Values[Index].bHasValue &&
		FMath::IsFinite(Values[Index].Value) && Values[Index].Value >= 0.0f)
	{
		return Values[Index].Value;
	}
	return {};
}

TOptional<double> ReadNeighbor(TArrayView<const TOptional<float>> Values, int32 Index)
{
	return Values.IsValidIndex(Index) && Values[Index] ? TOptional<double>(*Values[Index]) : TOptional<double>();
}

double SampleContribution(TArrayView<const TOptional<float>> Values, int32 Sample, int32 Steps)
{
	const int32 Index = Sample / Steps;
	const int32 Substep = Sample % Steps;
	const TOptional<float>& A = Values[Index];
	if (Substep == 0)
	{
		return A.Get(0.0f);
	}
	const TOptional<float>& B = Values[Index + 1];
	const double T = static_cast<double>(Substep) / Steps;
	if (A && B)
	{
		return SampleSmoothSegment(ReadNeighbor(Values, Index - 1), *A, *B, ReadNeighbor(Values, Index + 2), T);
	}
	// 缺失段不画该系列。累计贡献在缺口边界过渡到零，让以上各层连续到达自己的有效端点。
	return FMath::Lerp(static_cast<double>(A.Get(0.0f)), static_cast<double>(B.Get(0.0f)), T);
}
}

void FStackedLineData::Build(int32 CategoryCount, TArrayView<const FLBLineChartSeries> InSeries, bool bStack, bool bSmooth,
	const TSet<int32>& HiddenSeries)
{
	Max = 0.0;
	Series.Reset(InSeries.Num());
	Steps = bSmooth ? 12 : 1;
	if (CategoryCount == 0 || InSeries.IsEmpty())
	{
		return;
	}
	const int32 SampleCount = (CategoryCount - 1) * Steps + 1;
	TArray<double> Totals;
	Totals.SetNumZeroed(SampleCount);

	for (int32 SeriesIndex = 0; SeriesIndex < InSeries.Num(); ++SeriesIndex)
	{
		FStackedSeries& Band = Series.AddDefaulted_GetRef();
		if (HiddenSeries.Contains(SeriesIndex))
		{
			continue;
		}
		const FLBLineChartSeries& Input = InSeries[SeriesIndex];
		Band.Values.Reserve(CategoryCount);
		int32 RunStart = INDEX_NONE;
		for (int32 Index = 0; Index < CategoryCount; ++Index)
		{
			const TOptional<float> Value = ReadValue(Input.Values, Index);
			Band.Values.Add(Value);
			if (Value && RunStart == INDEX_NONE)
			{
				RunStart = Index;
			}
			else if (!Value && RunStart != INDEX_NONE)
			{
				Band.Runs.Emplace(RunStart, Index - 1);
				RunStart = INDEX_NONE;
			}
		}
		if (RunStart != INDEX_NONE)
		{
			Band.Runs.Emplace(RunStart, CategoryCount - 1);
		}

		Band.Columns.Reserve(SampleCount);
		for (int32 Sample = 0; Sample < SampleCount; ++Sample)
		{
			const double Lower = bStack ? Totals[Sample] : 0.0;
			const double Upper = Lower + SampleContribution(Band.Values, Sample, Steps);
			Band.Columns.Add({Lower, Upper});
			Totals[Sample] = Upper;
			Max = FMath::Max(Max, Upper);
		}

		double FillMin = TNumericLimits<double>::Max();
		double FillMax = 0.0;
		for (const FIntPoint& Run : Band.Runs)
		{
			if (Run.X == Run.Y)
			{
				continue;
			}
			for (int32 Sample = Run.X * Steps; Sample <= Run.Y * Steps; ++Sample)
			{
				FillMin = FMath::Min(FillMin, Band.Columns[Sample].Lower);
				FillMax = FMath::Max(FillMax, Band.Columns[Sample].Upper);
			}
		}
		if (FillMin <= FillMax)
		{
			Band.FillMin = FillMin;
			Band.FillMax = FillMax;
		}
	}
}
}
