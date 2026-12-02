#include "SLBItemChart.h"

#include "Components/Widget.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "LBChartPath.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace LBCharts
{
namespace
{
FSlateRect PlotBounds(FVector2D Size, double LegendHeight)
{
	return FSlateRect(12.0f, LegendHeight + 12.0, Size.X - 12.0, Size.Y - 12.0);
}

int32 HitShape(const FItemChartLayout& Layout, FVector2f Pointer)
{
	int32 OutlineHit = INDEX_NONE;
	int32 InteriorHit = INDEX_NONE;
	float Nearest = 5.0f * 5.0f;
	for (const FItemChartShape& Shape : Layout.Shapes)
	{
		bool bInside = false;
		for (int32 Index = 0; Index < Shape.Points.Num(); ++Index)
		{
			const FVector2f A = Shape.Points[Index];
			const FVector2f B = Shape.Points[(Index + 1) % Shape.Points.Num()];
			if ((A.Y > Pointer.Y) != (B.Y > Pointer.Y) &&
				Pointer.X < A.X + (Pointer.Y - A.Y) * (B.X - A.X) / (B.Y - A.Y))
			{
				bInside = !bInside;
			}
			if (Layout.RadarCenter)
			{
				const FVector2f Edge = B - A;
				const float T = FMath::Clamp(FVector2f::DotProduct(Pointer - A, Edge) / FMath::Max(Edge.SizeSquared(), UE_SMALL_NUMBER), 0.0f, 1.0f);
				const float Distance = (Pointer - (A + T * Edge)).SizeSquared();
				if (Distance <= Nearest)
				{
					Nearest = Distance;
					OutlineHit = Shape.Index;
				}
			}
		}
		if (bInside)
		{
			InteriorHit = Shape.Index;
		}
	}
	return OutlineHit != INDEX_NONE ? OutlineHit : InteriorHit;
}
}

void SLBItemChart::Initialize(const UWidget* InOwner)
{
	Owner = InOwner;
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SLBItemChart::RefreshChart(bool bResetVisibility)
{
	if (bResetVisibility)
	{
		Hidden.Reset();
	}
	if (Pointer && FSlateApplication::IsInitialized())
	{
		UpdateHover(GetTickSpaceGeometry(), *Pointer, true);
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLBItemChart::SetHover(int32 Index)
{
	if (Index != Hovered)
	{
		Hovered = Index;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	if (Index == INDEX_NONE)
	{
		Tooltip.Clear();
	}
}

void SLBItemChart::ClearHover()
{
	Pointer.Reset();
	SetHover(INDEX_NONE);
}

FLegendLayout SLBItemChart::MakeLegend(FVector2D Size, const FSlateFontInfo& Font, const FSlateFontMeasure& Measure) const
{
	return MakeChartLegend(Size, GetChartStyle().bShowLegend ? GetItemCount() : 0, Measure, Font,
		[this](int32 Index) -> const FText& { return GetItemName(Index); },
		[this](int32 Index) { return GetItemColor(Index); });
}

void SLBItemChart::UpdateHover(const FGeometry& Geometry, FVector2D Position, bool bRefresh)
{
	Pointer = Position;
	const FLBItemChartStyle& Style = GetChartStyle();
	if (!Style.bEnableHover || !IsEnabled())
	{
		SetHover(INDEX_NONE);
		return;
	}
	const auto Font = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Clamp(Style.LabelFontSize, 8, 32));
	const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FVector2D Size = Geometry.GetLocalSize();
	const FSlateRect Bounds = PlotBounds(Size, MakeLegend(Size, Font, *Measure).Height);
	const FVector2f Local(Geometry.AbsoluteToLocal(Position));
	const int32 Index = Bounds.ContainsPoint(Local) ? HitShape(MakeLayout(Bounds, Font, *Measure), Local) : INDEX_NONE;
	const bool bChanged = Index != Hovered;
	SetHover(Index);
	if (Index != INDEX_NONE)
	{
		bool bCreated = false;
		if (const auto Host = Tooltip.Show(Owner.Get(), nullptr, nullptr, Position, bCreated))
		{
			if (bCreated || bChanged || bRefresh)
			{
				TArray<FTooltipRow> Rows;
				GetTooltipRows(Index, Rows);
				Host->SetContent(GetItemName(Index), Rows, Font.Size);
			}
		}
	}
}

void SLBItemChart::OnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
	SLeafWidget::OnMouseEnter(Geometry, Event);
	if (!Event.IsTouchEvent())
	{
		UpdateHover(Geometry, Event.GetScreenSpacePosition());
	}
}

FReply SLBItemChart::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!Event.IsTouchEvent())
	{
		UpdateHover(Geometry, Event.GetScreenSpacePosition());
	}
	return FReply::Unhandled();
}

void SLBItemChart::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	ClearHover();
}

FReply SLBItemChart::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FLBItemChartStyle& Style = GetChartStyle();
	if (!Style.bEnableLegendToggle || !Style.bShowLegend || !IsEnabled() || Event.IsTouchEvent() ||
		Event.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	const auto Font = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Clamp(Style.LabelFontSize, 8, 32));
	const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const int32 Index = MakeLegend(Geometry.GetLocalSize(), Font, *Measure).Hit(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	if (Index == INDEX_NONE)
	{
		return FReply::Unhandled();
	}
	if (Hidden.Remove(Index) == 0)
	{
		Hidden.Add(Index);
	}
	ClearHover();
	RefreshChart(false);
	return FReply::Handled();
}

int32 SLBItemChart::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const auto Effects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Tint = Style.GetColorAndOpacityTint();
	const FLBItemChartStyle& ChartStyle = GetChartStyle();
	const auto Font = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Clamp(ChartStyle.LabelFontSize, 8, 32));
	const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FVector2D Size = Geometry.GetLocalSize();
	const FLegendLayout Legend = MakeLegend(Size, Font, *Measure);
	const FItemChartLayout Layout = MakeLayout(PlotBounds(Size, Legend.Height), Font, *Measure);
	const auto PaintGeometry = Geometry.ToPaintGeometry();
	FSlateDrawElement::MakeBox(Elements, Layer, PaintGeometry, FCoreStyle::Get().GetBrush("WhiteBrush"),
		Effects, ChartStyle.BackgroundColor * Tint);
	for (const auto& Line : Layout.GridLines)
	{
		FSlateDrawElement::MakeLines(Elements, Layer + 1, PaintGeometry, Line, Effects, Layout.GridColor * Tint, true);
	}
	DrawLegend(Elements, Layer + 5, Geometry, Legend, Hidden, Font, Effects, Tint, ChartStyle.LabelColor);
	for (int32 ShapeIndex = 0; ShapeIndex < Layout.Shapes.Num(); ++ShapeIndex)
	{
		const FItemChartShape& Shape = Layout.Shapes[ShapeIndex];
		FLinearColor Color = GetItemColor(Shape.Index);
		const bool bHover = bEnabled && Shape.Index == Hovered;
		if (bHover && !Layout.RadarCenter)
		{
			const FLinearColor Target = Color.GetLuminance() < 0.18f ? FLinearColor::White : FLinearColor::Black;
			Color = FMath::Lerp(Color, Target.CopyWithNewOpacity(Color.A), 0.3f);
		}
		Color *= Tint;
		const float Opacity = FMath::Clamp(Shape.FillOpacity, 0.0f, 1.0f);
		const FLinearColor Fill = Color.CopyWithNewOpacity(Color.A * (bHover && Layout.RadarCenter ? FMath::Max(Opacity, 0.25f) : Opacity));
		if (Layout.RadarCenter)
		{
			TArray<FAreaColumn> Columns;
			TArray<FVector2f> Outline = Shape.Points;
			const FVector2f First = Outline[0];
			Outline.Add(First);
			if (Fill.A > 0.0f)
			{
				Columns.Reserve(Outline.Num());
				for (const FVector2f& Point : Outline)
				{
					Columns.Add({Point, *Layout.RadarCenter});
				}
				DrawAreaStrip(Elements, Layer + 2, Geometry.GetAccumulatedRenderTransform(), Columns, {Fill, Fill}, Effects);
			}
			FSlateDrawElement::MakeLines(Elements, Layer + (bHover ? 4 : 3), PaintGeometry, Outline,
				Effects, Color, true, Layout.LineWidth + (bHover ? 1.0f : 0.0f));
			if (Layout.MarkerSize > 0.0f)
			{
				for (const FVector2f& Point : Shape.Points)
				{
					DrawMarker(Elements, Layer + (bHover ? 4 : 3), Geometry, Point,
						Layout.MarkerSize + (bHover ? 2.0f : 0.0f), Effects, Color);
				}
			}
		}
		else
		{
			const FAreaColumn Columns[] = {
				{Shape.Points[0], Shape.Points[1]},
				{(Shape.Points[0] + Shape.Points[3]) * 0.5f, (Shape.Points[1] + Shape.Points[2]) * 0.5f},
				{Shape.Points[3], Shape.Points[2]}
			};
			DrawAreaStrip(Elements, Layer + 2, Geometry.GetAccumulatedRenderTransform(), Columns, {Fill, Fill},
				Effects, {!Layout.bJoinStages || ShapeIndex == 0},
				{!Layout.bJoinStages || ShapeIndex == Layout.Shapes.Num() - 1});
		}
	}
	for (const FItemChartLabel& Label : Layout.Labels)
	{
		DrawPlotLabel(Elements, Layer + 5, Geometry, Label.Text, Label.Position, Font, Effects, Label.Color * Tint);
	}
	return Layer + 5;
}
}
