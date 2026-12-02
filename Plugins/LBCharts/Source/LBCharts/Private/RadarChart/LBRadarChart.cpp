#include "RadarChart/LBRadarChart.h"

#include "../Common/SLBItemChart.h"
#include "Fonts/FontMeasure.h"

#define LOCTEXT_NAMESPACE "LBRadarChart"

using namespace LBCharts;

class SLBRadarChart : public SLBItemChart
{
public:
	SLATE_BEGIN_ARGS(SLBRadarChart) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ULBRadarChart>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args) { Initialize(Args._Owner.Get()); }

	void SetData(const TArray<FLBRadarIndicator>& InIndicators, const TArray<FLBRadarSeries>& InSeries)
	{
		bool bNewSeries = Series.Num() != InSeries.Num();
		for (int32 Index = 0; !bNewSeries && Index < Series.Num(); ++Index)
		{
			bNewSeries = !Series[Index].Name.EqualTo(InSeries[Index].Name);
		}
		Indicators = InIndicators;
		Series = InSeries;
		RefreshChart(bNewSeries);
	}

	void SetStyle(const FLBRadarChartStyle& InStyle)
	{
		Style = InStyle;
		RefreshChart(false);
	}

private:
	virtual const FLBItemChartStyle& GetChartStyle() const override { return Style; }
	virtual int32 GetItemCount() const override { return Series.Num(); }
	virtual const FText& GetItemName(int32 Index) const override { return Series[Index].Name; }
	virtual FLinearColor GetItemColor(int32 Index) const override { return Series[Index].Color; }

	virtual FItemChartLayout MakeLayout(const FSlateRect& Bounds, const FSlateFontInfo& Font,
		const FSlateFontMeasure& Measure) const override
	{
		FItemChartLayout Layout;
		const FVector2f Half = Bounds.GetSize() * 0.5f;
		if (Indicators.Num() < 3 || Half.X <= 0.0f || Half.Y <= 0.0f)
		{
			return Layout;
		}

		const FVector2f Center = FVector2f(Bounds.Left, Bounds.Top) + Half;
		TArray<FVector2f> Directions;
		TArray<FVector2f> LabelOffsets;
		constexpr float LabelGap = 7.0f;
		float Radius = FMath::Min(Half.X, Half.Y) - 3.0f;
		for (int32 Index = 0; Index < Indicators.Num(); ++Index)
		{
			const double Angle = Index * (2.0 * UE_DOUBLE_PI / Indicators.Num());
			const FVector2f Direction(-FMath::Sin(Angle), -FMath::Cos(Angle));
			Directions.Add(Direction);
			const FText& Name = Indicators[Index].Name;
			const FVector2f Size = Name.IsEmpty() ? FVector2f::ZeroVector : FVector2f(Measure.Measure(Name, Font));
			const float X = Direction.X < -0.1f ? -Size.X : (Direction.X > 0.1f ? 0.0f : -Size.X * 0.5f);
			const float Y = Direction.Y < -0.6f ? -Size.Y : (Direction.Y > 0.6f ? 0.0f : -Size.Y * 0.5f);
			LabelOffsets.Add(FVector2f(X, Y) + Direction * LabelGap);
			if (FMath::Abs(Direction.X) > 0.01f)
			{
				const float Occupied = Direction.X > 0 ? X + Size.X : -X;
				Radius = FMath::Min(Radius, (Half.X - Occupied) / FMath::Abs(Direction.X) - LabelGap);
			}
			if (FMath::Abs(Direction.Y) > 0.01f)
			{
				const float Occupied = Direction.Y > 0 ? Y + Size.Y : -Y;
				Radius = FMath::Min(Radius, (Half.Y - Occupied) / FMath::Abs(Direction.Y) - LabelGap);
			}
			Layout.Labels.Add({{Name.ToString(), FVector2D(Size)}, FVector2D::ZeroVector, Style.LabelColor});
		}
		if (Radius < 8.0f)
		{
			return {};
		}
		Layout.RadarCenter = Center;
		Layout.GridColor = Style.GridColor;
		Layout.LineWidth = FMath::Clamp(Style.LineWidth, 1.0f, 8.0f);
		Layout.MarkerSize = FMath::Clamp(Style.MarkerSize, 0.0f, 14.0f);
		for (int32 Index = 0; Index < Directions.Num(); ++Index)
		{
			const FVector2f End = Center + Directions[Index] * Radius;
			Layout.GridLines.Add({Center, End});
			Layout.Labels[Index].Position = FVector2D(End + LabelOffsets[Index]);
		}
		const int32 SplitCount = FMath::Clamp(Style.SplitCount, 1, 12);
		for (int32 Split = 1; Split <= SplitCount; ++Split)
		{
			auto& Ring = Layout.GridLines.AddDefaulted_GetRef();
			const float Level = Radius * Split / SplitCount;
			for (const FVector2f& Direction : Directions)
			{
				Ring.Add(Center + Direction * Level);
			}
			const FVector2f First = Ring[0];
			Ring.Add(First);
		}
		if (Indicators.ContainsByPredicate([](const FLBRadarIndicator& Axis)
		{
			return !FMath::IsFinite(Axis.Min) || !FMath::IsFinite(Axis.Max) || Axis.Max <= Axis.Min;
		}))
		{
			return Layout;
		}
		for (int32 Index = 0; Index < Series.Num(); ++Index)
		{
			const FLBRadarSeries& Item = Series[Index];
			if (Hidden.Contains(Index) || Item.Values.Num() != Indicators.Num() ||
				Item.Values.ContainsByPredicate([](float Value) { return !FMath::IsFinite(Value); }))
			{
				continue;
			}
			auto& Shape = Layout.Shapes.Add_GetRef({Index, {}, Item.FillOpacity});
			Shape.Points.Reserve(Indicators.Num());
			for (int32 Axis = 0; Axis < Indicators.Num(); ++Axis)
			{
				const FLBRadarIndicator& Indicator = Indicators[Axis];
				const double Scale = (static_cast<double>(Item.Values[Axis]) - Indicator.Min) /
					(static_cast<double>(Indicator.Max) - Indicator.Min);
				Shape.Points.Add(Center + Directions[Axis] * (Radius * FMath::Clamp(Scale, 0.0, 1.0)));
			}
		}
		return Layout;
	}

	virtual void GetTooltipRows(int32 Index, TArray<FTooltipRow>& Rows) const override
	{
		for (int32 Axis = 0; Axis < Indicators.Num(); ++Axis)
		{
			Rows.Add({Indicators[Axis].Name, Series[Index].Values[Axis], {}});
		}
	}

	TArray<FLBRadarIndicator> Indicators;
	TArray<FLBRadarSeries> Series;
	FLBRadarChartStyle Style;
};

ULBRadarChart::ULBRadarChart(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Indicators = {
		{LOCTEXT("Sales", "Sales"), 0, 6500},
		{LOCTEXT("Admin", "Admin"), 0, 16000},
		{LOCTEXT("IT", "IT"), 0, 30000},
		{LOCTEXT("Support", "Support"), 0, 38000},
		{LOCTEXT("Development", "Development"), 0, 52000},
		{LOCTEXT("Marketing", "Marketing"), 0, 25000}
	};
	Series = {
		{LOCTEXT("Budget", "Budget"), {4400, 6200, 21800, 34500, 48200, 17200}, FLinearColor(FColor(84, 112, 198))},
		{LOCTEXT("Spending", "Spending"), {5100, 13200, 27200, 25100, 39500, 21100}, FLinearColor(FColor(66, 147, 122))}
	};
}

void ULBRadarChart::SetChartData(const TArray<FLBRadarIndicator>& InIndicators, const TArray<FLBRadarSeries>& InSeries)
{
	Indicators = InIndicators;
	Series = InSeries;
	if (Chart)
	{
		Chart->SetData(Indicators, Series);
	}
}

void ULBRadarChart::SetChartStyle(const FLBRadarChartStyle& InStyle)
{
	ChartStyle = InStyle;
	if (Chart)
	{
		Chart->SetStyle(ChartStyle);
	}
}

void ULBRadarChart::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	SetChartStyle(ChartStyle);
	SetChartData(Indicators, Series);
}

void ULBRadarChart::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (const auto Releasing = MoveTemp(Chart))
	{
		Releasing->ClearHover();
	}
}

TSharedRef<SWidget> ULBRadarChart::RebuildWidget()
{
	Chart = SNew(SLBRadarChart).Owner(TWeakObjectPtr<ULBRadarChart>(this));
	return Chart.ToSharedRef();
}

#if WITH_EDITOR
const FText ULBRadarChart::GetPaletteCategory()
{
	return LOCTEXT("Palette", "LB Charts - Radar Charts");
}
#endif

#undef LOCTEXT_NAMESPACE
