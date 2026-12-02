#include "FunnelChart/LBFunnelChart.h"

#include "../Common/SLBItemChart.h"
#include "Fonts/FontMeasure.h"

#define LOCTEXT_NAMESPACE "LBFunnelChart"

using namespace LBCharts;

class SLBFunnelChart : public SLBItemChart
{
public:
	SLATE_BEGIN_ARGS(SLBFunnelChart) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ULBFunnelChart>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args) { Initialize(Args._Owner.Get()); }

	void SetData(const TArray<FLBFunnelStage>& InStages)
	{
		bool bNewStages = Stages.Num() != InStages.Num();
		for (int32 Index = 0; !bNewStages && Index < Stages.Num(); ++Index)
		{
			bNewStages = !Stages[Index].Name.EqualTo(InStages[Index].Name);
		}
		Stages = InStages;
		RefreshChart(bNewStages);
	}

	void SetStyle(const FLBFunnelChartStyle& InStyle)
	{
		Style = InStyle;
		RefreshChart(false);
	}

private:
	virtual const FLBItemChartStyle& GetChartStyle() const override { return Style; }
	virtual int32 GetItemCount() const override { return Stages.Num(); }
	virtual const FText& GetItemName(int32 Index) const override { return Stages[Index].Name; }
	virtual FLinearColor GetItemColor(int32 Index) const override { return Stages[Index].Color; }

	virtual FItemChartLayout MakeLayout(const FSlateRect& Bounds, const FSlateFontInfo& Font,
		const FSlateFontMeasure& Measure) const override
	{
		FItemChartLayout Layout;
		const FVector2f Size = Bounds.GetSize();
		if (Size.X <= 0.0f || Size.Y <= 0.0f)
		{
			return Layout;
		}
		TArray<int32> Visible;
		float Largest = 0.0f;
		for (int32 Index = 0; Index < Stages.Num(); ++Index)
		{
			const float Value = Stages[Index].Value;
			if (!Hidden.Contains(Index) && Value >= 0.0f && FMath::IsFinite(Value))
			{
				Visible.Add(Index);
				Largest = FMath::Max(Largest, Value);
			}
		}
		if (Visible.IsEmpty())
		{
			return Layout;
		}

		const bool bAscending = Style.Sort == ELBFunnelSort::Ascending;
		if (Style.Sort != ELBFunnelSort::InputOrder)
		{
			Visible.StableSort([&](int32 A, int32 B) {
				return bAscending ? Stages[A].Value < Stages[B].Value : Stages[A].Value > Stages[B].Value;
			});
		}
		const float MaxValue = Style.MaxValue > 0.0f && FMath::IsFinite(Style.MaxValue) ? Style.MaxValue : Largest;
		const float MaxRatio = FMath::Clamp(Style.MaxWidthRatio, 0.1f, 1.0f);
		const float MinRatio = FMath::Clamp(Style.MinWidthRatio, 0.0f, MaxRatio);
		const auto HalfWidth = [&](int32 Position)
		{
			const float Value = Visible.IsValidIndex(Position) ? Stages[Visible[Position]].Value : 0.0f;
			const double Fraction = MaxValue > 0.0f ? static_cast<double>(Value) / MaxValue : 0.0;
			return FMath::Lerp(MinRatio, MaxRatio, static_cast<float>(FMath::Clamp(Fraction, 0.0, 1.0))) * Size.X * 0.5f;
		};
		const float Gap = Visible.Num() > 1 ? FMath::Clamp(Style.Gap, 0.0f, Size.Y / (Visible.Num() * 2.0f)) : 0.0f;
		const float Step = (Size.Y + Gap) / Visible.Num();
		const float Height = Step - Gap;
		const float Center = Bounds.Left + Size.X * 0.5f;
		Layout.bJoinStages = Gap == 0.0f;
		for (int32 Position = 0; Position < Visible.Num(); ++Position)
		{
			const int32 Index = Visible[Position];
			const float Top = Bounds.Top + Position * Step;
			const float Bottom = Bounds.Top + (Position + 1) * Step - Gap;
			const float A = HalfWidth(bAscending ? Position - 1 : Position);
			const float B = HalfWidth(bAscending ? Position : Position + 1);
			if (A <= 0.0f && B <= 0.0f)
			{
				continue;
			}
			Layout.Shapes.Add({Index, {{Center - A, Top}, {Center + A, Top}, {Center + B, Bottom}, {Center - B, Bottom}}});
			const FText& Name = Stages[Index].Name;
			if (Style.bShowStageLabels && !Name.IsEmpty())
			{
				const FVector2D LabelSize = Measure.Measure(Name, Font);
				const float LabelWidth = A + B - FMath::Abs(A - B) * LabelSize.Y / Height;
				if (LabelSize.X + 4.0 <= LabelWidth && LabelSize.Y + 2.0 <= Height)
				{
					Layout.Labels.Add({{Name.ToString(), LabelSize},
						FVector2D(Center, (Top + Bottom) * 0.5f) - LabelSize * 0.5, Style.StageLabelColor});
				}
			}
		}
		return Layout;
	}

	virtual void GetTooltipRows(int32 Index, TArray<FTooltipRow>& Rows) const override
	{
		Rows.Add({LOCTEXT("Value", "Value"), Stages[Index].Value, Stages[Index].Color});
	}

	TArray<FLBFunnelStage> Stages;
	FLBFunnelChartStyle Style;
};

ULBFunnelChart::ULBFunnelChart(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Stages = {
		{LOCTEXT("Show", "Show"), 100, FLinearColor(FColor(84, 112, 198))},
		{LOCTEXT("Click", "Click"), 80, FLinearColor(FColor(65, 142, 118))},
		{LOCTEXT("Visit", "Visit"), 60, FLinearColor(FColor(179, 110, 27))},
		{LOCTEXT("Inquiry", "Inquiry"), 40, FLinearColor(FColor(192, 82, 95))},
		{LOCTEXT("Order", "Order"), 20, FLinearColor(FColor(117, 100, 171))}
	};
}

void ULBFunnelChart::SetChartData(const TArray<FLBFunnelStage>& InStages)
{
	Stages = InStages;
	if (Chart)
	{
		Chart->SetData(Stages);
	}
}

void ULBFunnelChart::SetChartStyle(const FLBFunnelChartStyle& InStyle)
{
	ChartStyle = InStyle;
	if (Chart)
	{
		Chart->SetStyle(ChartStyle);
	}
}

void ULBFunnelChart::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	SetChartStyle(ChartStyle);
	SetChartData(Stages);
}

void ULBFunnelChart::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (const auto Releasing = MoveTemp(Chart))
	{
		Releasing->ClearHover();
	}
}

TSharedRef<SWidget> ULBFunnelChart::RebuildWidget()
{
	Chart = SNew(SLBFunnelChart).Owner(TWeakObjectPtr<ULBFunnelChart>(this));
	return Chart.ToSharedRef();
}

#if WITH_EDITOR
const FText ULBFunnelChart::GetPaletteCategory()
{
	return LOCTEXT("Palette", "LB Charts - Funnel Charts");
}
#endif

#undef LOCTEXT_NAMESPACE
