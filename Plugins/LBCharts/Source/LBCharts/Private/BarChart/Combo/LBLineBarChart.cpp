#include "BarChart/Combo/LBLineBarChart.h"

#include "../SLBBarChart.h"

#define LOCTEXT_NAMESPACE "LBLineBarChart"

ULBLineBarChart::ULBLineBarChart(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ChartStyle.bShowLegend = true;
	LeftAxisUnit = LOCTEXT("VolumeUnit", "ml");
	RightAxisUnit = LOCTEXT("TemperatureUnit", "°C");
	for (int32 Month = 1; Month <= 12; ++Month)
	{
		Categories.Add(FText::AsNumber(Month));
	}
	const auto AddSeries = [this](FText Name, FColor Color, TArrayView<const float> Values, ELBComboSeriesKind Kind,
		ELBComboValueAxis Axis)
	{
		FLBComboSeries& Item = Series.AddDefaulted_GetRef();
		Item.Data.Name = MoveTemp(Name);
		Item.Data.Color = FLinearColor(Color);
		Item.Kind = Kind;
		Item.Axis = Axis;
		for (const float Value : Values)
		{
			Item.Data.Values.Add({true, Value});
		}
	};
	const float Evaporation[] = {2, 4.9f, 7, 23.2f, 25.6f, 76.7f, 135.6f, 162.2f, 32.6f, 20, 6.4f, 3.3f};
	const float Precipitation[] = {2.6f, 5.9f, 9, 26.4f, 28.7f, 70.7f, 175.6f, 182.2f, 48.7f, 18.8f, 6, 2.3f};
	const float Temperature[] = {2, 2.2f, 3.3f, 4.5f, 6.3f, 10.2f, 20.3f, 23.4f, 23, 16.5f, 12, 6.2f};
	AddSeries(LOCTEXT("Evaporation", "Evaporation"), FColor(84, 112, 198), Evaporation, ELBComboSeriesKind::Bar, ELBComboValueAxis::Left);
	AddSeries(LOCTEXT("Precipitation", "Precipitation"), FColor(65, 165, 134), Precipitation, ELBComboSeriesKind::Bar, ELBComboValueAxis::Left);
	AddSeries(LOCTEXT("Temperature", "Temperature"), FColor(224, 112, 81), Temperature, ELBComboSeriesKind::Line, ELBComboValueAxis::Right);
}

void ULBLineBarChart::SetChartData(const TArray<FText>& InCategories, const TArray<FLBComboSeries>& InSeries)
{
	Categories = InCategories;
	Series = InSeries;
	ApplyChartData();
}

void ULBLineBarChart::SetAxisUnits(FText InLeftUnit, FText InRightUnit)
{
	LeftAxisUnit = MoveTemp(InLeftUnit);
	RightAxisUnit = MoveTemp(InRightUnit);
	ApplyChartData();
}

void ULBLineBarChart::ApplyChartData()
{
	if (SlateChart)
	{
		TArray<LBCharts::FBarPlotSeries> PlotSeries;
		PlotSeries.Reserve(Series.Num());
		for (const FLBComboSeries& Item : Series)
		{
			PlotSeries.Add({Item.Data, Item.Kind == ELBComboSeriesKind::Line, Item.Axis == ELBComboValueAxis::Right});
		}
		SlateChart->SetData(Categories, MoveTemp(PlotSeries), ELBBarOrientation::Vertical, LeftAxisUnit, RightAxisUnit);
	}
}

#undef LOCTEXT_NAMESPACE
