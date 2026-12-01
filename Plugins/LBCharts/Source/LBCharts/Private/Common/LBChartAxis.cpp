#include "LBChartAxis.h"

namespace LBCharts
{
FValueAxis::FValueAxis(double InStep, int64 InFirstTick, int64 InLastTick)
	: Step(InStep), FirstTick(InFirstTick), LastTick(InLastTick)
{
}

FValueAxis FValueAxis::Build(float DataMin, float DataMax, int32 DesiredIntervals)
{
	return BuildForRange(DataMin, DataMax, DesiredIntervals);
}

FValueAxis FValueAxis::BuildForRange(double DataMin, double DataMax, int32 DesiredIntervals)
{
	if (!FMath::IsFinite(DataMin) || !FMath::IsFinite(DataMax) || (DataMin == 0.0f && DataMax == 0.0f))
	{
		return FValueAxis(0.2, 0, 5);
	}

	double Min = FMath::Min(DataMin, DataMax);
	double Max = FMath::Max(DataMin, DataMax);
	if (Min == Max)
	{
		const double Padding = FMath::Abs(Min) * 0.1;
		Min -= Padding;
		Max += Padding;
	}

	const double RawStep = (Max - Min) / FMath::Clamp(DesiredIntervals, 1, 100);
	const double Magnitude = FMath::Pow(10.0, FMath::FloorToDouble(FMath::LogX(10.0, RawStep)));
	const double Normalized = RawStep / Magnitude;
	double Step = 10.0 * Magnitude;
	for (const double Factor : {1.0, 2.0, 2.5, 5.0})
	{
		if (Normalized <= Factor)
		{
			Step = Factor * Magnitude;
			break;
		}
	}
	return FValueAxis(Step, FMath::FloorToInt64(Min / Step), FMath::CeilToInt64(Max / Step));
}

int32 FValueAxis::GetTickCount() const
{
	return static_cast<int32>(LastTick - FirstTick + 1);
}

double FValueAxis::GetTickValue(int32 Index) const
{
	return (FirstTick + Index) * Step;
}

FString FValueAxis::FormatTick(int32 Index) const
{
	const double Value = GetTickValue(Index);
	if (Value != 0.0 && (Step < 0.0001 || FMath::Abs(Value) >= 10000000.0))
	{
		const int32 Precision = FMath::Clamp(FMath::CeilToInt32(FMath::LogX(10.0, FMath::Abs(Value) / Step)) + 2, 3, 12);
		return FString::Printf(TEXT("%.*g"), Precision, Value);
	}

	FNumberFormattingOptions Options;
	Options.SetUseGrouping(false).SetMaximumFractionalDigits(6);
	return FText::AsNumber(Value, &Options).ToString();
}

double FValueAxis::Map(double Value, double OutputMin, double OutputMax) const
{
	const double Alpha = (Value / Step - FirstTick) / (LastTick - FirstTick);
	return FMath::Lerp(OutputMin, OutputMax, Alpha);
}

FCategoryAxis::FCategoryAxis(int32 InCount, double InStart, double InEnd, bool bInUseBandCenters)
	: Count(InCount), Start(InStart), End(InEnd), bUseBandCenters(bInUseBandCenters)
{
}

double FCategoryAxis::GetPosition(int32 Index) const
{
	if (Count <= 1)
	{
		return (Start + End) * 0.5;
	}
	return Start + GetSpacing() * (Index + (bUseBandCenters ? 0.5 : 0.0));
}

double FCategoryAxis::GetSpacing() const
{
	const int32 Segments = bUseBandCenters ? Count : Count - 1;
	return (End - Start) / FMath::Max(1, Segments);
}

int32 FCategoryAxis::FindNearestIndex(double Position) const
{
	if (Count <= 0 || Start == End)
	{
		return INDEX_NONE;
	}
	const double Alpha = (Position - Start) / (End - Start);
	if (!(Alpha >= 0.0 && Alpha <= 1.0))
	{
		return INDEX_NONE;
	}
	const double Index = bUseBandCenters ? Alpha * Count - 0.5 : Alpha * (Count - 1);
	return FMath::Clamp(FMath::RoundToInt32(Index), 0, Count - 1);
}
}
