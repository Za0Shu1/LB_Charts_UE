#include "BarChart/LBBarChart.h"

#include "Blueprint/UserWidget.h"
#include "SLBBarChart.h"

#define LOCTEXT_NAMESPACE "LBBarChart"

void ULBBarChartBase::SetChartStyle(const FLBBarChartStyle& InStyle)
{
	ChartStyle = InStyle;
	if (SlateChart)
	{
		SlateChart->SetStyle(ChartStyle);
	}
}

void ULBBarChartBase::SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass)
{
	TooltipWidgetClass = InClass;
	if (SlateChart)
	{
		SlateChart->RefreshHover();
	}
}

TSharedRef<SWidget> ULBBarChartBase::RebuildWidget()
{
	SlateChart = SNew(SLBBarChart).Owner(TWeakObjectPtr<ULBBarChartBase>(this));
	return SlateChart.ToSharedRef();
}

void ULBBarChartBase::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (SlateChart)
	{
		SlateChart->SetStyle(ChartStyle);
		ApplyChartData();
	}
}

void ULBBarChartBase::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (const TSharedPtr<SLBBarChart> ReleasingChart = MoveTemp(SlateChart))
	{
		ReleasingChart->ClearHover();
	}
}

#if WITH_EDITOR
const FText ULBBarChartBase::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "LB Charts - Bar Charts");
}
#endif

ULBBarChart::ULBBarChart(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Categories = {
		LOCTEXT("Monday", "Mon"), LOCTEXT("Tuesday", "Tue"), LOCTEXT("Wednesday", "Wed"), LOCTEXT("Thursday", "Thu"),
		LOCTEXT("Friday", "Fri"), LOCTEXT("Saturday", "Sat"), LOCTEXT("Sunday", "Sun")
	};
	FLBBarSeries& DefaultSeries = Series.AddDefaulted_GetRef();
	DefaultSeries.Name = LOCTEXT("Direct", "Direct");
	DefaultSeries.Values = {{true, 120}, {true, 200}, {true, 150}, {true, 80}, {true, 70}, {true, 110}, {true, 130}};
}

void ULBBarChart::SetChartData(const TArray<FText>& InCategories, const TArray<FLBBarSeries>& InSeries)
{
	Categories = InCategories;
	Series = InSeries;
	ApplyChartData();
}

void ULBBarChart::SetOrientation(ELBBarOrientation InOrientation)
{
	Orientation = InOrientation;
	ApplyChartData();
}

void ULBBarChart::ApplyChartData()
{
	if (SlateChart)
	{
		TArray<LBCharts::FBarPlotSeries> PlotSeries;
		PlotSeries.Reserve(Series.Num());
		for (const FLBBarSeries& Item : Series)
		{
			PlotSeries.Add({Item});
		}
		SlateChart->SetData(Categories, MoveTemp(PlotSeries), Orientation);
	}
}

#undef LOCTEXT_NAMESPACE
