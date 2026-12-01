#include "LBLineChart.h"

#include "Blueprint/UserWidget.h"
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

void ULBLineChart::SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass)
{
	if (TooltipWidgetClass != InClass)
	{
		TooltipWidgetClass = InClass;
		if (SlateChart)
		{
			SlateChart->RefreshHover();
		}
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
	if (const TSharedPtr<SLBLineChart> ReleasingChart = MoveTemp(SlateChart))
	{
		ReleasingChart->ClearHover();
	}
}

TSharedRef<SWidget> ULBLineChart::RebuildWidget()
{
	SlateChart = SNew(SLBLineChart).Owner(TWeakObjectPtr<ULBLineChart>(this));
	return SlateChart.ToSharedRef();
}

#if WITH_EDITOR
const FText ULBLineChart::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "LB Charts - Line Charts");
}
#endif

#undef LOCTEXT_NAMESPACE
