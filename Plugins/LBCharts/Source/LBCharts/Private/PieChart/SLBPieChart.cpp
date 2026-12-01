#include "SLBPieChart.h"

#include "../Common/LBChartLegend.h"
#include "../Common/LBChartPath.h"
#include "../Common/LBChartPlot.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "PieChart/LBPieTooltip.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

using namespace LBCharts;

namespace
{
struct FPiePlot
{
	FVector2D Center;
	double InnerRadius;
	double OuterRadius;
	double Top;
	double Bottom;
};

FLegendLayout LayoutLegend(FVector2D Size, TArrayView<const FLBPieItem> Items,
	const FLBPieChartStyle& Style, const FSlateFontInfo& Font, const FSlateFontMeasure& Measure)
{
	FLegendLayout Legend = MakeChartLegend(Size, Style.LegendPosition != ELBPieLegendPosition::Hidden ? Items.Num() : 0,
		Measure, Font, [&](int32 Index) -> const FText& { return Items[Index].Name; },
		[&](int32 Index) { return Items[Index].Color; });
	if (Style.LegendPosition == ELBPieLegendPosition::Bottom && Legend.Height > 0.0)
	{
		const float Offset = Size.Y - Legend.Height;
		for (FLegendItem& Item : Legend.Items)
		{
			Item.Position.Y += Offset;
			Item.HitRect.Top += Offset;
			Item.HitRect.Bottom += Offset;
		}
	}
	return Legend;
}

TOptional<FPiePlot> LayoutPie(FVector2D Size, const FLBPieChartStyle& Style, double LegendHeight)
{
	const bool bOutside = Style.LabelPosition == ELBPieLabelPosition::Outside;
	const double Margin = bOutside ? FMath::Min(Size.X * 0.27, 140.0) : 12.0;
	const double Top = 12.0 + (Style.LegendPosition == ELBPieLegendPosition::Top ? LegendHeight : 0.0);
	const double Bottom = Size.Y - 12.0 - (Style.LegendPosition == ELBPieLegendPosition::Bottom ? LegendHeight : 0.0);
	const FVector2D Space(Size.X - Margin * 2.0, Bottom - Top);
	if (Space.X < 16.0 || Space.Y < 16.0)
	{
		return {};
	}

	FVector2D UnitMin = FVector2D::ZeroVector;
	FVector2D UnitMax = FVector2D::ZeroVector;
	const auto IncludeAngle = [&](double Angle)
	{
		const FVector2D Point = PieDirection(Angle);
		UnitMin.X = FMath::Min(UnitMin.X, Point.X);
		UnitMin.Y = FMath::Min(UnitMin.Y, Point.Y);
		UnitMax.X = FMath::Max(UnitMax.X, Point.X);
		UnitMax.Y = FMath::Max(UnitMax.Y, Point.Y);
	};
	IncludeAngle(Style.StartAngle);
	IncludeAngle(Style.StartAngle + Style.SweepAngle);
	for (const double Angle : {0.0, 90.0, 180.0, 270.0})
	{
		if (WrapPieAngle(Angle - Style.StartAngle) <= Style.SweepAngle)
		{
			IncludeAngle(Angle);
		}
	}
	const FVector2D Extent = UnitMax - UnitMin;
	const double Radius = FMath::Min3(Space.X / FMath::Max(Extent.X, 0.001), Space.Y / FMath::Max(Extent.Y, 0.001),
		Size.X * 0.5) * Style.OuterRadiusRatio;
	const FVector2D Center = FVector2D(Size.X * 0.5, (Top + Bottom) * 0.5) - (UnitMin + UnitMax) * (Radius * 0.5);
	return FPiePlot{Center, Radius * Style.InnerRadiusRatio, Radius, Top, Bottom};
}

double SliceRadius(const FPiePlot& Plot, const FPieSlice& Slice)
{
	return FMath::Lerp(Plot.InnerRadius, Plot.OuterRadius, Slice.RadiusRatio);
}

FAreaStripEnd SliceEdge(const FPieSlice& Slice, const FPieSliceShape& Shape, bool bStart, const FPieSlice& Neighbor,
	const FPieSliceShape& NeighborShape, FLinearColor NeighborColor)
{
	const double Angle = bStart ? Slice.Start : Slice.End;
	const double AcrossAngle = bStart ? Neighbor.End : Neighbor.Start;
	const double Difference = FMath::Abs(Angle - AcrossAngle);
	if (!FMath::IsNearlyZero(Difference, UE_DOUBLE_KINDA_SMALL_NUMBER) &&
		!FMath::IsNearlyEqual(Difference, 360.0, UE_DOUBLE_KINDA_SMALL_NUMBER))
	{
		return {true};
	}
	if (Slice.Index == Neighbor.Index)
	{
		return {};
	}
	const FVector2D Radii = Shape.GetRadii(Angle);
	const FVector2D NeighborRadii = NeighborShape.GetRadii(AcrossAngle);
	const double Length = Radii.Y - Radii.X;
	if (Length <= UE_DOUBLE_SMALL_NUMBER || Radii.Y <= NeighborRadii.X || NeighborRadii.Y <= Radii.X)
	{
		return {true};
	}
	if (Radii.Equals(NeighborRadii, UE_DOUBLE_KINDA_SMALL_NUMBER) ||
		(NeighborRadii.Y >= Radii.Y && NeighborRadii.X <= Radii.X))
	{
		return {true, NeighborColor};
	}
	return {true, NeighborColor, FVector2f((Radii.Y - NeighborRadii.Y) / Length, (Radii.Y - NeighborRadii.X) / Length)};
}

void DrawSlice(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	const FPiePlot& Plot, const FPieSlice& Slice, const FPieSliceShape& Shape, const FLBPieChartStyle& Style,
	ESlateDrawEffect Effects, FLinearColor Color, FLinearColor BorderColor, const FAreaStripEnd& Start, const FAreaStripEnd& End)
{
	const double Outer = SliceRadius(Plot, Slice);
	const double Span = Slice.End - Slice.Start;
	if (Span <= 0.0 || Outer <= Plot.InnerRadius)
	{
		return;
	}
	const FSlateRenderTransform& Transform = Geometry.GetAccumulatedRenderTransform();
	const double PixelsPerUnit = FMath::Max(TransformVector(Transform, FVector2f(1, 0)).Size(),
		TransformVector(Transform, FVector2f(0, 1)).Size());
	TArray<double> Angles;
	Shape.SampleAngles(PixelsPerUnit, Angles);
	TArray<FAreaColumn> Columns;
	Columns.Reserve(Angles.Num());
	for (const double Angle : Angles)
	{
		const FVector2D Direction = PieDirection(Angle);
		const FVector2D Radii = Shape.GetRadii(Angle);
		Columns.Add({FVector2f(Plot.Center + Direction * Radii.Y), FVector2f(Plot.Center + Direction * Radii.X)});
	}
	DrawAreaStrip(Elements, Layer, Transform, Columns, {Color, Color}, Effects, Start, End);
	if (Style.BorderWidth > 0.0f && BorderColor.A > 0.0f)
	{
		TArray<FVector2f> Outline;
		for (const FAreaColumn& Column : Columns)
		{
			Outline.Add(Column.Upper);
		}
		const bool bFullCircle = Span >= 359.999;
		if (bFullCircle)
		{
			FSlateDrawElement::MakeLines(Elements, Layer + 1, Geometry.ToPaintGeometry(), Outline, Effects, BorderColor,
				true, Style.BorderWidth);
			Outline.Reset();
		}
		if (Plot.InnerRadius > 0.0)
		{
			for (int32 Point = Columns.Num() - 1; Point >= 0; --Point)
			{
				Outline.Add(Columns[Point].Lower);
			}
		}
		else if (!bFullCircle)
		{
			Outline.Add(FVector2f(Plot.Center));
		}
		if (!bFullCircle)
		{
			Outline.Add(Columns[0].Upper);
		}
		if (Outline.Num() >= 2)
		{
			FSlateDrawElement::MakeLines(Elements, Layer + 1, Geometry.ToPaintGeometry(), Outline, Effects, BorderColor,
				true, Style.BorderWidth);
		}
	}
}

struct FOutsideLabel
{
	FTickLabel Label;
	FVector2D Anchor;
	double ElbowX;
	FLinearColor Color;
	double Y;
};

void DrawOutsideLabels(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	const FPiePlot& Plot, TArray<FOutsideLabel>& Labels, bool bRight, double RowHeight, const FSlateFontInfo& Font,
	bool bShowLines, ESlateDrawEffect Effects, FLinearColor LabelColor)
{
	if (Labels.IsEmpty())
	{
		return;
	}
	Labels.Sort([](const FOutsideLabel& A, const FOutsideLabel& B) { return A.Y < B.Y; });
	double NextY = Plot.Top + RowHeight * 0.5;
	for (FOutsideLabel& Label : Labels)
	{
		Label.Y = FMath::Max(Label.Y, NextY);
		NextY = Label.Y + RowHeight;
	}
	NextY = Plot.Bottom - RowHeight * 0.5;
	for (int32 Index = Labels.Num() - 1; Index >= 0; --Index)
	{
		Labels[Index].Y = FMath::Min(Labels[Index].Y, NextY);
		NextY = Labels[Index].Y - RowHeight;
	}

	const double Sign = bRight ? 1.0 : -1.0;
	for (const FOutsideLabel& Item : Labels)
	{
		const double TipX = Plot.Center.X + Sign * (Plot.OuterRadius + 18.0);
		const double TextLeft = bRight ? TipX + 4.0 : TipX - 4.0 - Item.Label.Size.X;
		if (TextLeft < 2.0 || TextLeft + Item.Label.Size.X > Geometry.GetLocalSize().X - 2.0)
		{
			continue;
		}
		if (bShowLines)
		{
			const FVector2f Elbow(bRight ? FMath::Min(Item.ElbowX, TipX - 8.0)
				: FMath::Max(Item.ElbowX, TipX + 8.0), Item.Y);
			FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(),
				TArray<FVector2f>{FVector2f(Item.Anchor), Elbow, FVector2f(TipX, Item.Y)}, Effects, Item.Color, true, 1.0f);
		}
		DrawPlotLabel(Elements, Layer + 1, Geometry, Item.Label, FVector2D(TextLeft, Item.Y - Item.Label.Size.Y * 0.5),
			Font, Effects, LabelColor);
	}
}
}

void SLBPieChart::Construct(const FArguments& Args)
{
	Owner = Args._Owner;
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SLBPieChart::SetData(const TArray<FLBPieItem>& InItems)
{
	for (auto It = Hidden.CreateIterator(); It; ++It)
	{
		const int32 Index = *It;
		if (!InItems.IsValidIndex(Index) || !Items[Index].Name.EqualTo(InItems[Index].Name))
		{
			It.RemoveCurrent();
		}
	}
	Items = InItems;
	RebuildSlices();
}

void SLBPieChart::SetStyle(const FLBPieChartStyle& InStyle)
{
	ChartStyle = InStyle;
	ChartStyle.StartAngle = FMath::IsFinite(ChartStyle.StartAngle) ? WrapPieAngle(ChartStyle.StartAngle) : 0.0;
	ChartStyle.SweepAngle = FMath::Clamp(ChartStyle.SweepAngle, 1.0f, 360.0f);
	ChartStyle.OuterRadiusRatio = FMath::Clamp(ChartStyle.OuterRadiusRatio, 0.05f, 1.0f);
	ChartStyle.InnerRadiusRatio = FMath::Clamp(ChartStyle.InnerRadiusRatio, 0.0f, 0.95f);
	ChartStyle.GapAngle = FMath::Clamp(ChartStyle.GapAngle, 0.0f, 45.0f);
	ChartStyle.CornerRadius = FMath::Clamp(ChartStyle.CornerRadius, 0.0f, 40.0f);
	ChartStyle.BorderWidth = FMath::Clamp(ChartStyle.BorderWidth, 0.0f, 8.0f);
	ChartStyle.HoverHighlightStrength = FMath::Clamp(ChartStyle.HoverHighlightStrength, 0.0f, 1.0f);
	ChartStyle.LabelFontSize = FMath::Clamp(ChartStyle.LabelFontSize, 8, 32);
	RebuildSlices();
}

void SLBPieChart::RebuildSlices()
{
	Slices = BuildPieSlices(Items, ChartStyle, Hidden);
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 SLBPieChart::HitLegend(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	if (!ChartStyle.bEnableLegendToggle || ChartStyle.LegendPosition == ELBPieLegendPosition::Hidden || !IsEnabled())
	{
		return INDEX_NONE;
	}
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	return LayoutLegend(Geometry.GetLocalSize(), Items, ChartStyle, Font, *Measure)
		.Hit(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
}

FReply SLBPieChart::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.IsTouchEvent() || Event.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	const int32 Index = HitLegend(Geometry, Event);
	if (Index == INDEX_NONE)
	{
		return FReply::Unhandled();
	}
	if (Hidden.Remove(Index) == 0)
	{
		Hidden.Add(Index);
	}
	ClearHover();
	RebuildSlices();
	return FReply::Handled();
}

FCursorReply SLBPieChart::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return HitLegend(Geometry, Event) == INDEX_NONE ? SLeafWidget::OnCursorQuery(Geometry, Event)
		: FCursorReply::Cursor(EMouseCursor::Hand);
}

void SLBPieChart::OnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
	SLeafWidget::OnMouseEnter(Geometry, Event);
	if (!Event.IsTouchEvent())
	{
		UpdateHover(Geometry, Event.GetScreenSpacePosition(), false);
	}
}

FReply SLBPieChart::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!Event.IsTouchEvent())
	{
		UpdateHover(Geometry, Event.GetScreenSpacePosition(), false);
	}
	return FReply::Unhandled();
}

void SLBPieChart::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	ClearHover();
}

void SLBPieChart::ClearHover()
{
	PointerPosition.Reset();
	SetHoveredIndex(INDEX_NONE);
}

void SLBPieChart::RefreshHover()
{
	if (PointerPosition)
	{
		UpdateHover(GetTickSpaceGeometry(), *PointerPosition, true);
	}
}

void SLBPieChart::SetHoveredIndex(int32 Index)
{
	if (Index != HoveredIndex)
	{
		HoveredIndex = Index;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	if (Index == INDEX_NONE)
	{
		Tooltip.Clear();
	}
}

void SLBPieChart::UpdateHover(const FGeometry& Geometry, FVector2D ScreenPosition, bool bRefreshContent)
{
	PointerPosition = ScreenPosition;
	if (!ChartStyle.bEnableHover || !IsEnabled() || Slices.IsEmpty())
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FVector2D Size = Geometry.GetLocalSize();
	const TOptional<FPiePlot> Plot = LayoutPie(Size, ChartStyle, LayoutLegend(Size, Items, ChartStyle, Font, *Measure).Height);
	if (!Plot)
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}
	const FVector2D Offset = Geometry.AbsoluteToLocal(ScreenPosition) - Plot->Center;
	const double Radius = Offset.Size();
	const double Angle = FMath::RadiansToDegrees(FMath::Atan2(Offset.X, -Offset.Y));
	const FPieSlice* Hit = Slices.FindByPredicate([&](const FPieSlice& Slice)
	{
		const double SliceAngle = Slice.Start + WrapPieAngle(Angle - Slice.Start);
		if (SliceAngle > Slice.End)
		{
			return false;
		}
		const FVector2D Radii = FPieSliceShape(Slice, Plot->InnerRadius, SliceRadius(*Plot, Slice),
			ChartStyle.CornerRadius).GetRadii(SliceAngle);
		return Radius >= Radii.X && Radius <= Radii.Y;
	});
	if (!Hit)
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}
	const int32 Index = Hit->Index;
	const bool bChanged = HoveredIndex != Index;
	SetHoveredIndex(Index);
	const ULBPieChart* Chart = Owner.Get();
	bool bCreated = false;
	const TSharedPtr<STooltipHost> Host = Tooltip.Show(Chart, Chart ? Chart->TooltipWidgetClass.Get() : nullptr,
		ULBPieTooltip::StaticClass(), ScreenPosition, bCreated);
	if (!Host || HoveredIndex != Index || !(bChanged || bCreated || bRefreshContent))
	{
		return;
	}
	const FLBPieItem& Item = Items[Index];
	const float Percentage = Hit->Share * 100.0;
	if (UUserWidget* Widget = Host->GetCustomWidget())
	{
		ILBPieTooltip::Execute_UpdatePieTooltip(Widget, {Index, Item.Name, Item.Value, Percentage, Item.Color});
		return;
	}
	const FTooltipRow Rows[] = {
		{NSLOCTEXT("LBPieChart", "Value", "Value"), Item.Value, Item.Color},
		{NSLOCTEXT("LBPieChart", "Share", "Share (%)"), FMath::RoundToInt(Percentage * 10.0f) / 10.0f, {}}
	};
	Host->SetContent(Item.Name, Rows, ChartStyle.LabelFontSize);
}

int32 SLBPieChart::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const auto Effects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Tint = Style.GetColorAndOpacityTint();
	FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), FCoreStyle::Get().GetBrush("WhiteBrush"),
		Effects, ChartStyle.BackgroundColor * Tint);
	const FVector2D Size = Geometry.GetLocalSize();
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FLegendLayout Legend = LayoutLegend(Size, Items, ChartStyle, Font, *Measure);
	DrawLegend(Elements, Layer + 4, Geometry, Legend, Hidden, Font, Effects, Tint, ChartStyle.LabelColor);
	const TOptional<FPiePlot> Plot = LayoutPie(Size, ChartStyle, Legend.Height);
	if (!Plot || Slices.IsEmpty())
	{
		return Layer + 4;
	}

	const double RowHeight = Measure->GetMaxCharacterHeight(Font) + 5.0;
	const int32 MaxOutside = FMath::FloorToInt32((Plot->Bottom - Plot->Top) / RowHeight);
	const float Highlight = bEnabled && HoveredIndex != INDEX_NONE ? ChartStyle.HoverHighlightStrength : 0.0f;
	TArray<FPieSliceShape> Shapes;
	TArray<FLinearColor> Colors;
	Shapes.Reserve(Slices.Num());
	Colors.Reserve(Slices.Num());
	for (const FPieSlice& Slice : Slices)
	{
		Shapes.Emplace(Slice, Plot->InnerRadius, SliceRadius(*Plot, Slice), ChartStyle.CornerRadius);
		const FLinearColor Base = Items[Slice.Index].Color;
		const bool bHovered = Slice.Index == HoveredIndex;
		const FLinearColor Target = bHovered ? (Base.GetLuminance() < 0.18f ? FLinearColor::White : FLinearColor::Black)
			: ChartStyle.BackgroundColor;
		Colors.Add(FMath::Lerp(Base, Target.CopyWithNewOpacity(Base.A), Highlight) * Tint);
	}

	TArray<FOutsideLabel> Labels[2];
	for (int32 Index = 0; Index < Slices.Num(); ++Index)
	{
		const FPieSlice& Slice = Slices[Index];
		const FPieSliceShape& Shape = Shapes[Index];
		const FLBPieItem& Item = Items[Slice.Index];
		const int32 Previous = Index > 0 ? Index - 1 : Slices.Num() - 1;
		const int32 Next = Index + 1 < Slices.Num() ? Index + 1 : 0;
		const FAreaStripEnd Start = SliceEdge(Slice, Shape, true, Slices[Previous], Shapes[Previous], Colors[Previous]);
		const FAreaStripEnd End = SliceEdge(Slice, Shape, false, Slices[Next], Shapes[Next], Colors[Next]);
		DrawSlice(Elements, Layer + 1, Geometry, *Plot, Slice, Shape, ChartStyle, Effects, Colors[Index],
			ChartStyle.BorderColor * Tint, Start, End);
		if (ChartStyle.LabelPosition == ELBPieLabelPosition::Hidden || Item.Name.IsEmpty())
		{
			continue;
		}
		const FVector2D Direction = PieDirection(Slice.MidAngle());
		const double Outer = SliceRadius(*Plot, Slice);
		const FTickLabel Label{Item.Name.ToString(), Measure->Measure(Item.Name, Font)};
		if (ChartStyle.LabelPosition == ELBPieLabelPosition::Inside)
		{
			const double Middle = (Outer + Plot->InnerRadius) * 0.5;
			const double Chord = 2.0 * Middle * FMath::Sin(FMath::DegreesToRadians(FMath::Min((Slice.End - Slice.Start) * 0.5, 90.0)));
			if (Label.Size.X + 4.0 <= Chord && Label.Size.Y + 4.0 <= Outer - Plot->InnerRadius)
			{
				DrawPlotLabel(Elements, Layer + 3, Geometry, Label, Plot->Center + Direction * Middle - Label.Size * 0.5,
					Font, Effects, ChartStyle.InsideLabelColor * Tint);
			}
		}
		else
		{
			TArray<FOutsideLabel>& Side = Labels[Direction.X >= 0.0];
			if (Side.Num() < MaxOutside)
			{
				const FVector2D Anchor = Plot->Center + Direction * Outer;
				const FVector2D Elbow = Anchor + Direction * 11.0;
				Side.Add({Label, Anchor, Elbow.X, Item.Color * Tint, Elbow.Y});
			}
		}
	}
	DrawOutsideLabels(Elements, Layer + 3, Geometry, *Plot, Labels[0], false, RowHeight, Font, ChartStyle.bShowLabelLines,
		Effects, ChartStyle.LabelColor * Tint);
	DrawOutsideLabels(Elements, Layer + 3, Geometry, *Plot, Labels[1], true, RowHeight, Font, ChartStyle.bShowLabelLines,
		Effects, ChartStyle.LabelColor * Tint);

	if (bEnabled && ChartStyle.bShowCenterLabelOnHover && Items.IsValidIndex(HoveredIndex) && Plot->InnerRadius > 0.0)
	{
		const FText& Name = Items[HoveredIndex].Name;
		const FTickLabel Label{Name.ToString(), Measure->Measure(Name, Font)};
		if (!Label.Text.IsEmpty())
		{
			const float Scale = FMath::Min(1.0, Plot->InnerRadius * 1.8 / FMath::Max(Label.Size.Size(), 1.0));
			const FVector2f Origin(Plot->Center - Label.Size * Scale * 0.5);
			const FGeometry LabelGeometry = Geometry.MakeChild(FVector2f(Label.Size), FSlateLayoutTransform(Scale, Origin));
			DrawPlotLabel(Elements, Layer + 4, LabelGeometry, Label, FVector2D::ZeroVector, Font, Effects, ChartStyle.LabelColor * Tint);
		}
	}
	return Layer + 4;
}
