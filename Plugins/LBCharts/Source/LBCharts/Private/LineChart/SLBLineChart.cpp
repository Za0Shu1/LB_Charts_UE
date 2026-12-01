#include "SLBLineChart.h"

#include "../Common/LBChartPath.h"
#include "../Common/LBChartPlot.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

using namespace LBCharts;

namespace
{
void DrawAreaToBaseline(FSlateWindowElementList& Elements, int32 Layer, const FSlateRenderTransform& Transform,
	TArrayView<const FVector2f> Path, float Baseline, FLinearColor Color, ESlateDrawEffect Effects)
{
	TArray<FAreaColumn> Columns;
	Columns.Reserve(Path.Num());
	const auto Add = [&](FVector2f Point)
	{
		Columns.Add({Point, FVector2f(Point.X, Baseline)});
	};
	Add(Path[0]);
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		const FVector2f A = Path[Index - 1];
		const FVector2f B = Path[Index];
		if ((A.Y < Baseline && B.Y > Baseline) || (A.Y > Baseline && B.Y < Baseline))
		{
			const float Alpha = (Baseline - A.Y) / (B.Y - A.Y);
			Add(FVector2f(FMath::Lerp(A.X, B.X, Alpha), Baseline));
		}
		Add(B);
	}
	DrawAreaStrip(Elements, Layer, Transform, Columns, {Color, Color}, Effects);
}
}

void SLBLineChart::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SLBLineChart::SetData(const TArray<FLBLineChartPoint>& InData)
{
	Data = InData;
	MinValue = 0.0f;
	MaxValue = 0.0f;
	for (const FLBLineChartPoint& Point : Data)
	{
		if (FMath::IsFinite(Point.Value))
		{
			MinValue = FMath::Min(MinValue, Point.Value);
			MaxValue = FMath::Max(MaxValue, Point.Value);
		}
	}
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLBLineChart::SetInterpolation(ELBLineInterpolation InInterpolation)
{
	Interpolation = InInterpolation;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLBLineChart::SetChartStyle(const FLBLineChartStyle& InStyle)
{
	ChartStyle = InStyle;
	ChartStyle.LabelFontSize = FMath::Clamp(ChartStyle.LabelFontSize, 8, 32);
	ChartStyle.LineThickness = FMath::Clamp(ChartStyle.LineThickness, 0.5f, 12.0f);
	ChartStyle.MarkerSize = FMath::Clamp(ChartStyle.MarkerSize, 1.0f, 20.0f);
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SLBLineChart::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(640.0, 360.0);
}

void SLBLineChart::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseEnter(MyGeometry, MouseEvent);
	if (!MouseEvent.IsTouchEvent())
	{
		UpdateHover(MyGeometry, MouseEvent.GetScreenSpacePosition());
	}
}

FReply SLBLineChart::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!MouseEvent.IsTouchEvent())
	{
		UpdateHover(MyGeometry, MouseEvent.GetScreenSpacePosition());
	}
	return FReply::Unhandled();
}

void SLBLineChart::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseLeave(MouseEvent);
	ClearHover();
}

void SLBLineChart::ClearHover()
{
	HoverScreenPosition.Reset();
	SetHoveredIndex(INDEX_NONE);
}

void SLBLineChart::RefreshHover()
{
	if (HoverScreenPosition.IsSet())
	{
		UpdateHover(GetTickSpaceGeometry(), HoverScreenPosition.GetValue(), true);
	}
}

void SLBLineChart::SetHoveredIndex(int32 Index)
{
	if (HoveredIndex != Index)
	{
		HoveredIndex = Index;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	if (Index == INDEX_NONE)
	{
		LastHoverData.Reset();
		Tooltip.Clear();
	}
}

void SLBLineChart::UpdateHover(const FGeometry& DesktopGeometry, FVector2D ScreenPosition, bool bRefreshContent)
{
	HoverScreenPosition = ScreenPosition;
	if (!ChartStyle.bEnableHover || !IsEnabled() || Data.IsEmpty())
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}

	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const TOptional<FChartPlot> Plot = MakeChartPlot(DesktopGeometry.GetLocalSize(), MinValue, MaxValue, Font, *Measure);
	const int32 Index = Plot ? Plot->HitCategory(DesktopGeometry.AbsoluteToLocal(ScreenPosition), Data.Num()) : INDEX_NONE;
	if (Index == INDEX_NONE || !FMath::IsFinite(Data[Index].Value))
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}

	const bool bChanged = HoveredIndex != Index;
	SetHoveredIndex(Index);
	const ULBLineChart* Chart = Owner.Get();
	bool bCreated = false;
	const TSharedPtr<STooltipHost> Host = Tooltip.Show(Chart, Chart ? Chart->TooltipWidgetClass.Get() : nullptr,
		ULBChartTooltip::StaticClass(), ScreenPosition, bCreated);
	if (!Host || HoveredIndex != Index || !(bChanged || bCreated || bRefreshContent))
	{
		return;
	}

	const FLBChartHoverData HoverData{Index, Data[Index].Label, Data[Index].Value};
	if (UUserWidget* Widget = Host->GetCustomWidget())
	{
		if (bCreated || !LastHoverData || LastHoverData->Index != Index || LastHoverData->Value != HoverData.Value ||
			!LastHoverData->Label.EqualTo(HoverData.Label))
		{
			LastHoverData = HoverData;
			ILBChartTooltip::Execute_UpdateChartTooltip(Widget, HoverData);
		}
	}
	else
	{
		const FTooltipRow Row{FText::GetEmpty(), HoverData.Value, {}};
		Host->SetContent(HoverData.Label, MakeArrayView(&Row, 1), ChartStyle.LabelFontSize);
	}
}

int32 SLBLineChart::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FPaintGeometry PaintGeometry = Geometry.ToPaintGeometry();
	const ESlateDrawEffect Effects = ShouldBeEnabled(bParentEnabled) ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Tint = Style.GetColorAndOpacityTint();
	FSlateDrawElement::MakeBox(Elements, Layer, PaintGeometry, FCoreStyle::Get().GetBrush("WhiteBrush"),
		Effects, ChartStyle.BackgroundColor * Tint);
	if (Data.IsEmpty())
	{
		return Layer;
	}

	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const TOptional<FChartPlot> Plot = MakeChartPlot(Geometry.GetLocalSize(), MinValue, MaxValue, Font, *Measure);
	if (!Plot)
	{
		return Layer;
	}
	DrawPlotAxes(Elements, Layer + 2, Layer + 3, Layer + 5, Geometry, *Plot, Font, Effects, ChartStyle.bShowGrid,
		ChartStyle.GridColor * Tint, ChartStyle.AxisColor * Tint, ChartStyle.LabelColor * Tint);
	DrawCategoryLabels(Elements, Layer + 5, Geometry, *Plot, Data.Num(),
		[this](int32 Index) -> const FText& { return Data[Index].Label; },
		Font, *Measure, Effects, ChartStyle.LabelColor * Tint);
	const FCategoryAxis XAxis = Plot->MakeCategoryAxis(Data.Num());
	const FLinearColor FillColor = ChartStyle.AreaFillColor * Tint;
	const FLinearColor LineColor = ChartStyle.LineColor * Tint;
	TArray<FVector2f> Run;
	TArray<FVector2f> SmoothPath;
	const auto DrawRun = [&]()
	{
		if (Run.Num() >= 2)
		{
			const bool bSmooth = Interpolation == ELBLineInterpolation::Smooth && Run.Num() >= 3;
			if (bSmooth)
			{
				MakeSmoothPath(Run, SmoothPath);
			}
			const TArray<FVector2f>& Path = bSmooth ? SmoothPath : Run;
			if (ChartStyle.bShowAreaFill && FillColor.ToFColor(true).A > 0)
			{
				DrawAreaToBaseline(Elements, Layer + 1, Geometry.GetAccumulatedRenderTransform(), Path,
					Plot->MapY(0.0), FillColor, Effects);
			}
			FSlateDrawElement::MakeLines(Elements, Layer + 4, PaintGeometry, Path, Effects, LineColor, true, ChartStyle.LineThickness);
		}
		Run.Reset();
	};

	for (int32 Index = 0; Index < Data.Num(); ++Index)
	{
		const float Value = Data[Index].Value;
		if (!FMath::IsFinite(Value))
		{
			DrawRun();
			continue;
		}
		const FVector2f Point(XAxis.GetPosition(Index), Plot->MapY(Value));
		Run.Add(Point);
		if (ChartStyle.bShowMarkers)
		{
			DrawMarker(Elements, Layer + 5, Geometry, Point, ChartStyle.MarkerSize, Effects, LineColor);
		}
	}
	DrawRun();
	if (HoveredIndex == INDEX_NONE || Effects == ESlateDrawEffect::DisabledEffect)
	{
		return Layer + 5;
	}

	const FVector2f Point(XAxis.GetPosition(HoveredIndex), Plot->MapY(Data[HoveredIndex].Value));
	DrawPlotLine(Elements, Layer + 3, Geometry, FVector2f(Point.X, Plot->Top), FVector2f(Point.X, Plot->Bottom),
		Effects, ChartStyle.AxisColor * Tint);
	const float Diameter = FMath::Max(9.0f, ChartStyle.MarkerSize + 3.0f);
	DrawMarker(Elements, Layer + 6, Geometry, Point, Diameter + 4.0f, Effects, FLinearColor::White * Tint);
	DrawMarker(Elements, Layer + 7, Geometry, Point, Diameter, Effects, LineColor);
	return Layer + 7;
}
