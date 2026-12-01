#include "LBLineChart.h"

#include "SLBLineChart.h"

#define LOCTEXT_NAMESPACE "LBLineChart"

ULBLineChart::ULBLineChart(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Data = {
		{LOCTEXT("Monday", "Mon"), 150.0f},
		{LOCTEXT("Tuesday", "Tue"), 230.0f},
		{LOCTEXT("Wednesday", "Wed"), 224.0f},
		{LOCTEXT("Thursday", "Thu"), 218.0f},
		{LOCTEXT("Friday", "Fri"), 135.0f},
		{LOCTEXT("Saturday", "Sat"), 147.0f},
		{LOCTEXT("Sunday", "Sun"), 260.0f}
	};
}

void ULBLineChart::SetChartData(const TArray<FLBLineChartPoint>& InData)
{
	Data = InData;
	if (SlateChart)
	{
		SlateChart->SetData(Data);
	}
}

void ULBLineChart::SetInterpolation(ELBLineInterpolation InInterpolation)
{
	Interpolation = InInterpolation;
	if (SlateChart)
	{
		SlateChart->SetInterpolation(Interpolation);
	}
}

void ULBLineChart::SetChartStyle(const FLBLineChartStyle& InStyle)
{
	ChartStyle = InStyle;
	if (SlateChart)
	{
		SlateChart->SetChartStyle(ChartStyle);
	}
}

void ULBLineChart::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (SlateChart)
	{
		SlateChart->SetData(Data);
		SlateChart->SetInterpolation(Interpolation);
		SlateChart->SetChartStyle(ChartStyle);
	}
}

void ULBLineChart::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	SlateChart.Reset();
}

TSharedRef<SWidget> ULBLineChart::RebuildWidget()
{
	SlateChart = SNew(SLBLineChart);
	return SlateChart.ToSharedRef();
}

#if WITH_EDITOR
const FText ULBLineChart::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "LB Charts");
}
#endif

#undef LOCTEXT_NAMESPACE
