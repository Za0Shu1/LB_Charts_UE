#include "LineChart/LBMultiSeriesLineChart.h"

#include "Blueprint/UserWidget.h"
#include "SLBMultiSeriesLineChart.h"

#include <initializer_list>

#define LOCTEXT_NAMESPACE "LBMultiSeriesLineChart"

ULBMultiSeriesLineChart::ULBMultiSeriesLineChart(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Categories = {
		LOCTEXT("Monday", "Mon"), LOCTEXT("Tuesday", "Tue"), LOCTEXT("Wednesday", "Wed"),
		LOCTEXT("Thursday", "Thu"), LOCTEXT("Friday", "Fri"), LOCTEXT("Saturday", "Sat"), LOCTEXT("Sunday", "Sun")
	};

	const auto AddSeries = [this](FText Name, FColor Color, std::initializer_list<float> Values)
	{
		FLBLineChartSeries& Item = Series.AddDefaulted_GetRef();
		Item.Name = MoveTemp(Name);
		Item.LineColor = FLinearColor(Color);
		Item.FillColor = Item.LineColor.CopyWithNewOpacity(0.6f);
		Item.GradientBottomColor = Item.LineColor.CopyWithNewOpacity(0.2f);
		for (float Value : Values)
		{
			Item.Values.Add({true, Value});
		}
	};
	AddSeries(LOCTEXT("Direct", "Direct"), FColor(36, 153, 130), {120, 180, 160, 240, 210, 290, 250});
	AddSeries(LOCTEXT("Search", "Search"), FColor(50, 110, 255), {220, 170, 200, 250, 290, 340, 310});
	AddSeries(LOCTEXT("Referral", "Referral"), FColor(127, 83, 217), {75, 145, 170, 130, 180, 170, 140});
}

void ULBMultiSeriesLineChart::SetChartData(const TArray<FText>& InCategories, const TArray<FLBLineChartSeries>& InSeries)
{
	Categories = InCategories;
	Series = InSeries;
	if (SlateChart)
	{
		SlateChart->SetData(Categories, Series);
	}
}

void ULBMultiSeriesLineChart::SetInterpolation(ELBLineInterpolation InInterpolation)
{
	Interpolation = InInterpolation;
	if (SlateChart)
	{
		SlateChart->SetInterpolation(Interpolation);
	}
}

void ULBMultiSeriesLineChart::SetChartStyle(const FLBMultiSeriesLineChartStyle& InStyle)
{
	ChartStyle = InStyle;
	if (SlateChart)
	{
		SlateChart->SetChartStyle(ChartStyle);
	}
}

void ULBMultiSeriesLineChart::SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass)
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

TSharedRef<SWidget> ULBMultiSeriesLineChart::RebuildWidget()
{
	SlateChart = SNew(SLBMultiSeriesLineChart).Owner(TWeakObjectPtr<ULBMultiSeriesLineChart>(this));
	return SlateChart.ToSharedRef();
}

void ULBMultiSeriesLineChart::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (SlateChart)
	{
		SlateChart->SetChartStyle(ChartStyle);
		SlateChart->SetInterpolation(Interpolation);
		SlateChart->SetData(Categories, Series);
	}
}

void ULBMultiSeriesLineChart::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (const TSharedPtr<SLBMultiSeriesLineChart> ReleasingChart = MoveTemp(SlateChart))
	{
		ReleasingChart->ClearHover();
	}
}

#if WITH_EDITOR
const FText ULBMultiSeriesLineChart::GetPaletteCategory()
{
	return NSLOCTEXT("LBLineChart", "PaletteCategory", "LB Charts - Line Charts");
}
#endif

#undef LOCTEXT_NAMESPACE
