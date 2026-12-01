#pragma once

#include "CoreMinimal.h"

namespace LBCharts
{
/** A linear scale with evenly spaced, rounded ticks. */
class LBCHARTS_API FValueAxis
{
public:
	/** Include zero in the input range when the chart needs a zero baseline. */
	static FValueAxis Build(float DataMin, float DataMax, int32 DesiredIntervals);
	static FValueAxis BuildForRange(double DataMin, double DataMax, int32 DesiredIntervals);

	int32 GetTickCount() const;
	double GetTickValue(int32 Index) const;
	FString FormatTick(int32 Index) const;

	/** Map a value into the supplied output range, which may be reversed for a screen Y axis. */
	double Map(double Value, double OutputMin, double OutputMax) const;

private:
	FValueAxis(double InStep, int64 InFirstTick, int64 InLastTick);

	double Step;
	int64 FirstTick;
	int64 LastTick;
};

/** An equally spaced category scale. Band centers leave room for the first and last bars. */
class LBCHARTS_API FCategoryAxis
{
public:
	FCategoryAxis(int32 InCount, double InStart, double InEnd, bool bInUseBandCenters = false);

	double GetPosition(int32 Index) const;
	double GetSpacing() const;
	int32 FindNearestIndex(double Position) const;

private:
	int32 Count;
	double Start;
	double End;
	bool bUseBandCenters;
};
}
