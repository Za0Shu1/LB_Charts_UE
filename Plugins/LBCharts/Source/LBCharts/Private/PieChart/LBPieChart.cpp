#include "PieChart/LBPieChart.h"

#include "Blueprint/UserWidget.h"
#include "SLBPieChart.h"

#define LOCTEXT_NAMESPACE "LBPieChart"

ULBPieChart::ULBPieChart(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Data = {
		{LOCTEXT("SearchEngine", "Search Engine"), 1048, FLinearColor(FColor(84, 112, 198))},
		{LOCTEXT("Direct", "Direct"), 735, FLinearColor(FColor(77, 167, 138))},
		{LOCTEXT("Email", "Email"), 580, FLinearColor(FColor(238, 170, 79))},
		{LOCTEXT("UnionAds", "Union Ads"), 484, FLinearColor(FColor(224, 110, 116))},
		{LOCTEXT("VideoAds", "Video Ads"), 300, FLinearColor(FColor(128, 160, 219))}
	};
}

void ULBPieChart::SetChartData(const TArray<FLBPieItem>& InData)
{
	Data = InData;
	if (SlateChart)
	{
		SlateChart->SetData(Data);
	}
}

void ULBPieChart::SetChartStyle(const FLBPieChartStyle& InStyle)
{
	ChartStyle = InStyle;
	if (SlateChart)
	{
		SlateChart->SetStyle(ChartStyle);
	}
}

void ULBPieChart::SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass)
{
	TooltipWidgetClass = InClass;
	if (SlateChart)
	{
		SlateChart->RefreshHover();
	}
}

void ULBPieChart::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (SlateChart)
	{
		SlateChart->SetStyle(ChartStyle);
		SlateChart->SetData(Data);
	}
}

void ULBPieChart::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (const TSharedPtr<SLBPieChart> ReleasingChart = MoveTemp(SlateChart))
	{
		ReleasingChart->ClearHover();
	}
}

TSharedRef<SWidget> ULBPieChart::RebuildWidget()
{
	SlateChart = SNew(SLBPieChart).Owner(TWeakObjectPtr<ULBPieChart>(this));
	return SlateChart.ToSharedRef();
}

#if WITH_EDITOR
const FText ULBPieChart::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "LB Charts - Pie Charts");
}
#endif

#undef LOCTEXT_NAMESPACE
