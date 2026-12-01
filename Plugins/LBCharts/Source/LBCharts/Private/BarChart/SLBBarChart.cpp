#include "SLBBarChart.h"

#include "../Common/LBChartLegend.h"
#include "LBBarPlot.h"
#include "Blueprint/UserWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "LineChart/LBMultiSeriesLineTooltip.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

using namespace LBCharts;

namespace
{
void DrawSemicircularBar(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	const FSlateRect& Bar, bool bHorizontal, bool bPositive, ESlateDrawEffect Effects, FLinearColor Color)
{
	const FVector2f Size = Bar.GetSize();
	const float Radius = (bHorizontal ? Size.Y : Size.X) * 0.5f;
	const float Length = bHorizontal ? Size.X : Size.Y;
	if (Radius <= 0.0f || Length <= 0.0f || Color.A <= 0.0f)
	{
		return;
	}

	const bool bEndAtMin = bHorizontal != bPositive;
	const float VirtualLength = FMath::Max(Length, Radius * 2.0f);
	const float Scale = FMath::Min(1.0f, Length / Radius);
	const float Extension = VirtualLength * Scale - Length;
	const FVector2f Origin(Bar.Left, Bar.Top);
	const FVector2f Axis = bHorizontal ? FVector2f(1.0f, 0.0f) : FVector2f(0.0f, 1.0f);
	const FVector2f BrushOrigin = bEndAtMin ? Origin : Origin - Axis * Extension;
	const FVector2f BrushSize = bHorizontal ? FVector2f(VirtualLength, Size.Y) : FVector2f(Size.X, VirtualLength);
	const FScale2D BrushScale(bHorizontal ? FVector2f(Scale, 1.0f) : FVector2f(1.0f, Scale));
	const FVector4 Corners = bHorizontal
		? (bEndAtMin ? FVector4(Radius, 0, 0, Radius) : FVector4(0, Radius, Radius, 0))
		: (bEndAtMin ? FVector4(Radius, Radius, 0, 0) : FVector4(0, 0, Radius, Radius));
	const FSlateRoundedBoxBrush Brush(FLinearColor::White, Corners);

	// Slate's rounded box needs two radii of depth. Trim its straight end at the stack seam.
	const bool bClip = Extension > UE_KINDA_SMALL_NUMBER;
	if (bClip)
	{
		Elements.PushClip(FSlateClippingZone(Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Origin))));
	}
	FSlateDrawElement::MakeBox(Elements, Layer,
		Geometry.ToPaintGeometry(BrushSize, FSlateLayoutTransform(BrushOrigin), FSlateRenderTransform(BrushScale), FVector2f::ZeroVector),
		&Brush, Effects, Color);
	if (bClip)
	{
		Elements.PopClip();
	}
}

void DrawBox(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry, const FSlateRect& Rect,
	ESlateDrawEffect Effects, FLinearColor Color, FVector4 Radii = FVector4(0.0))
{
	const FVector2f Size = Rect.GetSize();
	if (Size.X <= 0.0f || Size.Y <= 0.0f || Color.A <= 0.0f)
	{
		return;
	}
	const FPaintGeometry PaintGeometry = Geometry.ToPaintGeometry(Size,
		FSlateLayoutTransform(FVector2f(Rect.Left, Rect.Top)));
	if (Radii == FVector4(0.0))
	{
		FSlateDrawElement::MakeBox(Elements, Layer, PaintGeometry, FCoreStyle::Get().GetBrush("WhiteBrush"), Effects, Color);
	}
	else
	{
		const FSlateRoundedBoxBrush Brush(FLinearColor::White, Radii);
		FSlateDrawElement::MakeBox(Elements, Layer, PaintGeometry, &Brush, Effects, Color);
	}
}
}

void SLBBarChart::Construct(const FArguments& Args)
{
	Owner = Args._Owner;
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SLBBarChart::SetData(const TArray<FText>& InCategories, TArray<FBarPlotSeries> InSeries,
	ELBBarOrientation InOrientation, FText InLeftUnit, FText InRightUnit)
{
	for (auto It = Hidden.CreateIterator(); It; ++It)
	{
		const int32 Index = *It;
		if (!InSeries.IsValidIndex(Index) || !Series[Index].Data.Name.EqualTo(InSeries[Index].Data.Name))
		{
			It.RemoveCurrent();
		}
	}
	Categories = InCategories;
	Series = MoveTemp(InSeries);
	Orientation = InOrientation;
	LeftUnit = MoveTemp(InLeftUnit);
	RightUnit = MoveTemp(InRightUnit);
	RebuildData();
}

void SLBBarChart::SetStyle(const FLBBarChartStyle& InStyle)
{
	ChartStyle = InStyle;
	ChartStyle.BarWidthRatio = FMath::Clamp(ChartStyle.BarWidthRatio, 0.05f, 1.0f);
	ChartStyle.BarGapRatio = FMath::Clamp(ChartStyle.BarGapRatio, 0.0f, 2.0f);
	ChartStyle.CornerRadius = FMath::Max(0.0f, ChartStyle.CornerRadius);
	ChartStyle.LabelFontSize = FMath::Clamp(ChartStyle.LabelFontSize, 8, 32);
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLBBarChart::RebuildData()
{
	Data.Build(Categories.Num(), Series, Hidden);
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

FLegendLayout SLBBarChart::LayoutLegend(FVector2D Size, const FSlateFontMeasure& Measure, const FSlateFontInfo& Font) const
{
	return MakeChartLegend(Size, ChartStyle.bShowLegend ? Series.Num() : 0, Measure, Font,
		[this](int32 Index) -> const FText& { return Series[Index].Data.Name; },
		[this](int32 Index) { return Series[Index].Data.Color; });
}

int32 SLBBarChart::HitLegend(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	if (!ChartStyle.bShowLegend || !ChartStyle.bEnableLegendToggle || !IsEnabled())
	{
		return INDEX_NONE;
	}
	const FVector2D Position = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
	const FVector2D Size = Geometry.GetLocalSize();
	if (Position.Y < 0.0 || Position.Y > Size.Y / 3.0)
	{
		return INDEX_NONE;
	}
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	return LayoutLegend(Size, *Measure, Font).Hit(Position);
}

FReply SLBBarChart::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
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
	RebuildData();
	return FReply::Handled();
}

FCursorReply SLBBarChart::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return HitLegend(Geometry, Event) != INDEX_NONE ? FCursorReply::Cursor(EMouseCursor::Hand)
		: SLeafWidget::OnCursorQuery(Geometry, Event);
}

void SLBBarChart::OnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
	SLeafWidget::OnMouseEnter(Geometry, Event);
	if (!Event.IsTouchEvent())
	{
		UpdateHover(Geometry, Event.GetScreenSpacePosition(), false);
	}
}

FReply SLBBarChart::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!Event.IsTouchEvent())
	{
		UpdateHover(Geometry, Event.GetScreenSpacePosition(), false);
	}
	return FReply::Unhandled();
}

void SLBBarChart::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	ClearHover();
}

void SLBBarChart::ClearHover()
{
	PointerPosition.Reset();
	SetHoveredIndex(INDEX_NONE);
}

void SLBBarChart::RefreshHover()
{
	if (PointerPosition)
	{
		UpdateHover(GetTickSpaceGeometry(), *PointerPosition, true);
	}
}

void SLBBarChart::SetHoveredIndex(int32 Index)
{
	if (HoveredIndex != Index)
	{
		HoveredIndex = Index;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	if (Index == INDEX_NONE)
	{
		Tooltip.Clear();
	}
}

void SLBBarChart::UpdateHover(const FGeometry& Geometry, FVector2D ScreenPosition, bool bRefreshContent)
{
	PointerPosition = ScreenPosition;
	if (!ChartStyle.bEnableHover || !IsEnabled() || Categories.IsEmpty())
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}
	const FVector2D Size = Geometry.GetLocalSize();
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const TOptional<FBarPlot> Plot = MakeBarPlot(Size, Categories, Data, Orientation == ELBBarOrientation::Horizontal,
		LeftUnit, RightUnit, LayoutLegend(Size, *Measure, Font).Height, Font, *Measure);
	const int32 Index = Plot ? Plot->HitCategory(Geometry.AbsoluteToLocal(ScreenPosition), Categories.Num()) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}
	const bool bChanged = HoveredIndex != Index;
	if (bChanged || bRefreshContent)
	{
		bool bHasValue = false;
		for (int32 SeriesIndex = 0; SeriesIndex < Series.Num(); ++SeriesIndex)
		{
			bHasValue |= !Hidden.Contains(SeriesIndex) && FindBarValue(Series[SeriesIndex], Index) != nullptr;
		}
		if (!bHasValue)
		{
			SetHoveredIndex(INDEX_NONE);
			return;
		}
	}
	SetHoveredIndex(Index);
	const ULBBarChartBase* Chart = Owner.Get();
	bool bCreated = false;
	const TSharedPtr<STooltipHost> Host = Tooltip.Show(Chart, Chart ? Chart->TooltipWidgetClass.Get() : nullptr,
		ULBMultiSeriesLineTooltip::StaticClass(), ScreenPosition, bCreated);
	if (!Host || HoveredIndex != Index || !(bCreated || bChanged || bRefreshContent))
	{
		return;
	}
	FLBMultiSeriesLineHoverData HoverData;
	HoverData.CategoryIndex = Index;
	HoverData.Label = Categories[Index];
	for (int32 SeriesIndex = 0; SeriesIndex < Series.Num(); ++SeriesIndex)
	{
		const FBarPlotSeries& Item = Series[SeriesIndex];
		const FLBBarValue* Value = Hidden.Contains(SeriesIndex) ? nullptr : FindBarValue(Item, Index);
		if (Value)
		{
			HoverData.SeriesValues.Add({SeriesIndex, Item.Data.Name, Item.Data.Color, Value->Value});
		}
	}
	if (UUserWidget* Widget = Host->GetCustomWidget())
	{
		ILBMultiSeriesLineTooltip::Execute_UpdateMultiSeriesLineTooltip(Widget, HoverData);
		return;
	}
	TArray<FTooltipRow> Rows;
	for (const FLBLineSeriesHoverValue& Value : HoverData.SeriesValues)
	{
		Rows.Add({Value.Name, Value.Value, Value.Color});
	}
	Host->SetContent(HoverData.Label, Rows, ChartStyle.LabelFontSize);
}

int32 SLBBarChart::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2D Size = Geometry.GetLocalSize();
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect Effects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Tint = Style.GetColorAndOpacityTint();
	DrawBox(Elements, Layer, Geometry, FSlateRect(0, 0, Size.X, Size.Y), Effects, ChartStyle.BackgroundColor * Tint);

	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FLegendLayout Legend = LayoutLegend(Size, *Measure, Font);
	DrawLegend(Elements, Layer + 5, Geometry, Legend, Hidden, Font, Effects, Tint, ChartStyle.LabelColor);
	const TOptional<FBarPlot> Plot = MakeBarPlot(Size, Categories, Data, Orientation == ELBBarOrientation::Horizontal,
		LeftUnit, RightUnit, Legend.Height, Font, *Measure);
	if (!Plot)
	{
		return Layer + 5;
	}

	DrawBarAxes(Elements, Layer, Geometry, *Plot, Categories, Font, *Measure, ChartStyle, Effects, Tint);
	const FCategoryAxis CategoryAxis = Plot->MakeCategoryAxis(Categories.Num());
	const double Band = FMath::Abs(CategoryAxis.GetSpacing());
	const double ValueMin = Plot->bHorizontal ? Plot->Bounds.Left : Plot->Bounds.Top;
	const double ValueMax = Plot->bHorizontal ? Plot->Bounds.Right : Plot->Bounds.Bottom;
	if (bEnabled && Categories.IsValidIndex(HoveredIndex))
	{
		const double Center = CategoryAxis.GetPosition(HoveredIndex);
		DrawBox(Elements, Layer + 1, Geometry, Plot->Rectangle(Center - Band * 0.5, Center + Band * 0.5, ValueMin, ValueMax),
			Effects, ChartStyle.HoverBandColor * Tint);
	}

	const double GroupWidth = Band * ChartStyle.BarWidthRatio;
	const double BarWidth = GroupWidth / FMath::Max(1.0, Data.SlotCount + (Data.SlotCount - 1) * ChartStyle.BarGapRatio);
	for (int32 Category = 0; Category < Categories.Num(); ++Category)
	{
		const double Start = CategoryAxis.GetPosition(Category) - GroupWidth * 0.5;
		const auto SlotStart = [&](int32 Slot) { return Start + Slot * BarWidth * (1.0 + ChartStyle.BarGapRatio); };
		if (ChartStyle.bShowBarBackground)
		{
			for (int32 Slot = 0; Slot < Data.SlotCount; ++Slot)
			{
				const double Edge = SlotStart(Slot);
				DrawBox(Elements, Layer + 1, Geometry, Plot->Rectangle(Edge, Edge + BarWidth, ValueMin, ValueMax),
					Effects, ChartStyle.BarBackgroundColor * Tint);
			}
		}
		for (const FBarSegment& Segment : Data.Categories[Category])
		{
			const FBarPlotSeries& Item = Series[Segment.SeriesIndex];
			const double Edge = SlotStart(Segment.Slot);
			const double Base = Plot->MapValue(Segment.Start, Item.bRightAxis);
			const double End = Plot->MapValue(Segment.End, Item.bRightAxis);
			const FSlateRect Bar = Plot->Rectangle(Edge, Edge + BarWidth, Base, End);
			const bool bPositive = Segment.End > Segment.Start;
			const FLinearColor Color = Item.Data.Color * Tint;
			if (Segment.bOuterEnd && ChartStyle.bSemicircularEnds)
			{
				DrawSemicircularBar(Elements, Layer + 4, Geometry, Bar, Plot->bHorizontal, bPositive, Effects, Color);
				continue;
			}
			FVector4 Radii(0.0);
			if (Segment.bOuterEnd)
			{
				const double Radius = FMath::Min3(static_cast<double>(ChartStyle.CornerRadius), BarWidth * 0.5, FMath::Abs(End - Base));
				Radii = Plot->bHorizontal
					? (bPositive ? FVector4(0, Radius, Radius, 0) : FVector4(Radius, 0, 0, Radius))
					: (bPositive ? FVector4(Radius, Radius, 0, 0) : FVector4(0, 0, Radius, Radius));
			}
			DrawBox(Elements, Layer + 4, Geometry, Bar, Effects, Color, Radii);
		}
	}

	TArray<FVector2f> Line;
	for (int32 Index = 0; Index < Series.Num(); ++Index)
	{
		const FBarPlotSeries& Item = Series[Index];
		if (!Item.bLine || Hidden.Contains(Index))
		{
			continue;
		}
		const FLinearColor Color = Item.Data.Color * Tint;
		const auto DrawRun = [&]()
		{
			if (Line.Num() >= 2)
			{
				FSlateDrawElement::MakeLines(Elements, Layer + 6, Geometry.ToPaintGeometry(), Line, Effects, Color, true, 2.5f);
			}
			Line.Reset();
		};
		for (int32 Category = 0; Category < Categories.Num(); ++Category)
		{
			if (const FLBBarValue* Value = FindBarValue(Item, Category))
			{
				const FVector2f Point = Plot->Position(CategoryAxis.GetPosition(Category), Plot->MapValue(Value->Value, Item.bRightAxis));
				Line.Add(Point);
				DrawMarker(Elements, Layer + 7, Geometry, Point, Category == HoveredIndex ? 9.0f : 5.0f, Effects, Color);
			}
			else
			{
				DrawRun();
			}
		}
		DrawRun();
	}
	return Layer + 7;
}
