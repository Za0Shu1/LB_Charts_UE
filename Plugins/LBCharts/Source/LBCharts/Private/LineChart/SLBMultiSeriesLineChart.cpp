#include "SLBMultiSeriesLineChart.h"

#include "../Common/LBChartPath.h"
#include "../Common/LBChartPlot.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

using namespace LBCharts;

namespace
{
FLinearColor GetSeriesColor(const FLBLineChartSeries& Series, const FLBMultiSeriesLineChartStyle& Style)
{
	const bool bUseFillColor = !Style.bShowLine && Style.Fill != ELBLineSeriesFill::None;
	const FLinearColor Color = bUseFillColor ? Series.FillColor : Series.LineColor;
	return Color.CopyWithNewOpacity(1.0f);
}

struct FLegendItem
{
	int32 SeriesIndex;
	FString Text;
	FVector2D Position;
	FVector2D Size;
	FLinearColor Color;
	FSlateRect HitRect;
};

struct FLegendLayout
{
	TArray<FLegendItem> Items;
	double Height = 0.0;
};

FLegendLayout MakeLegend(FVector2D Size, TArrayView<const FLBLineChartSeries> Series, const FLBMultiSeriesLineChartStyle& Style,
	const FSlateFontMeasure& Measure, const FSlateFontInfo& Font)
{
	FLegendLayout Result;
	if (!Style.bShowLegend)
	{
		return Result;
	}
	constexpr double Padding = 12.0;
	constexpr double SwatchSpace = 15.0;
	const double RowHeight = Measure.GetMaxCharacterHeight(Font) + 6.0;
	const double Right = Size.X - Padding;
	double X = Padding;
	double Y = 6.0;
	for (int32 Index = 0; Index < Series.Num(); ++Index)
	{
		const FLBLineChartSeries& Item = Series[Index];
		const FString Text = Item.Name.ToString().Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
		const FVector2D TextSize = Measure.Measure(FStringView(Text), Font);
		const double ItemWidth = TextSize.X + SwatchSpace;
		if (ItemWidth > Right - Padding)
		{
			continue;
		}
		if (X + ItemWidth > Right)
		{
			X = Padding;
			Y += RowHeight;
		}
		if (Y + RowHeight > Size.Y / 3.0)
		{
			break;
		}
		const FSlateRect HitRect(X - 3.0, Y - 2.0, X + ItemWidth + 3.0, Y + RowHeight - 2.0);
		Result.Items.Add({Index, Text, FVector2D(X, Y), TextSize, GetSeriesColor(Item, Style), HitRect});
		X += ItemWidth + Padding;
		Result.Height = Y + RowHeight;
	}
	return Result;
}

void DrawLegend(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry, const FLegendLayout& Legend,
	const TSet<int32>& HiddenSeries, const FSlateFontInfo& Font, ESlateDrawEffect Effects, FLinearColor Tint, FLinearColor Label)
{
	for (const FLegendItem& Item : Legend.Items)
	{
		const FLinearColor ItemTint = HiddenSeries.Contains(Item.SeriesIndex) ? Tint.CopyWithNewOpacity(Tint.A * 0.38f) : Tint;
		DrawMarker(Elements, Layer, Geometry, FVector2f(Item.Position.X + 5.0, Item.Position.Y + Item.Size.Y * 0.5),
			9.0f, Effects, Item.Color * ItemTint);
		FSlateDrawElement::MakeText(Elements, Layer,
			Geometry.ToPaintGeometry(FVector2f(Item.Size), FSlateLayoutTransform(FVector2f(Item.Position.X + 15.0, Item.Position.Y))),
			Item.Text, Font, Effects, Label * ItemTint);
	}
}

bool HasSameHoverData(const FLBMultiSeriesLineHoverData& A, const FLBMultiSeriesLineHoverData& B)
{
	if (A.CategoryIndex != B.CategoryIndex || A.SeriesValues.Num() != B.SeriesValues.Num() || !A.Label.EqualTo(B.Label))
	{
		return false;
	}
	for (int32 Index = 0; Index < A.SeriesValues.Num(); ++Index)
	{
		const FLBLineSeriesHoverValue& Left = A.SeriesValues[Index];
		const FLBLineSeriesHoverValue& Right = B.SeriesValues[Index];
		if (Left.SeriesIndex != Right.SeriesIndex || Left.Value != Right.Value || Left.Color != Right.Color ||
			!Left.Name.EqualTo(Right.Name))
		{
			return false;
		}
	}
	return true;
}
}

void SLBMultiSeriesLineChart::Construct(const FArguments& Args)
{
	Owner = Args._Owner;
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SLBMultiSeriesLineChart::SetData(const TArray<FText>& InCategories, const TArray<FLBLineChartSeries>& InSeries)
{
	for (auto It = HiddenSeries.CreateIterator(); It; ++It)
	{
		const int32 Index = *It;
		if (!InSeries.IsValidIndex(Index) || !Series[Index].Name.EqualTo(InSeries[Index].Name))
		{
			It.RemoveCurrent();
		}
	}
	Categories = InCategories;
	Series = InSeries;
	RebuildStack();
}

void SLBMultiSeriesLineChart::SetChartStyle(const FLBMultiSeriesLineChartStyle& InStyle)
{
	const bool bStackChanged = ChartStyle.bStackSeries != InStyle.bStackSeries;
	ChartStyle = InStyle;
	ChartStyle.LabelFontSize = FMath::Clamp(ChartStyle.LabelFontSize, 8, 32);
	ChartStyle.LineThickness = FMath::Clamp(ChartStyle.LineThickness, 0.5f, 12.0f);
	if (bStackChanged)
	{
		RebuildStack();
	}
	else
	{
		RefreshHover();
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SLBMultiSeriesLineChart::SetInterpolation(ELBLineInterpolation InInterpolation)
{
	if (Interpolation != InInterpolation)
	{
		Interpolation = InInterpolation;
		RebuildStack();
	}
}

void SLBMultiSeriesLineChart::RebuildStack()
{
	Stack.Build(Categories.Num(), Series, ChartStyle.bStackSeries, Interpolation == ELBLineInterpolation::Smooth, HiddenSeries);
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLBMultiSeriesLineChart::OnMouseEnter(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseEnter(Geometry, MouseEvent);
	if (!MouseEvent.IsTouchEvent())
	{
		UpdateHover(Geometry, MouseEvent.GetScreenSpacePosition(), false);
	}
}

FReply SLBMultiSeriesLineChart::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	if (!MouseEvent.IsTouchEvent())
	{
		UpdateHover(Geometry, MouseEvent.GetScreenSpacePosition(), false);
	}
	return FReply::Unhandled();
}

void SLBMultiSeriesLineChart::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseLeave(MouseEvent);
	ClearHover();
}

int32 SLBMultiSeriesLineChart::HitLegend(const FGeometry& Geometry, const FPointerEvent& MouseEvent) const
{
	if (!ChartStyle.bShowLegend || !ChartStyle.bEnableLegendToggle || !IsEnabled() || Stack.Series.IsEmpty())
	{
		return INDEX_NONE;
	}
	const FVector2D Pointer = Geometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	const FVector2D Size = Geometry.GetLocalSize();
	if (Pointer.Y < 0.0 || Pointer.Y > Size.Y / 3.0 || Size.X < 64.0 || Size.Y < 64.0)
	{
		return INDEX_NONE;
	}
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FLegendLayout Legend = MakeLegend(Size, Series, ChartStyle, *Measure, Font);
	if (!MakeChartPlot(Size, 0.0, Stack.Max, Font, *Measure, Legend.Height))
	{
		return INDEX_NONE;
	}
	for (const FLegendItem& Item : Legend.Items)
	{
		if (Item.HitRect.ContainsPoint(FVector2f(Pointer)))
		{
			return Item.SeriesIndex;
		}
	}
	return INDEX_NONE;
}

FReply SLBMultiSeriesLineChart::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.IsTouchEvent() || MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	const int32 Index = HitLegend(Geometry, MouseEvent);
	if (Index == INDEX_NONE)
	{
		return FReply::Unhandled();
	}
	if (HiddenSeries.Remove(Index) == 0)
	{
		HiddenSeries.Add(Index);
	}
	// 图例点击所在的位置不参与绘图区悬停。
	ClearHover();
	RebuildStack();
	return FReply::Handled();
}

FCursorReply SLBMultiSeriesLineChart::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& CursorEvent) const
{
	if (HitLegend(Geometry, CursorEvent) != INDEX_NONE)
	{
		return FCursorReply::Cursor(EMouseCursor::Hand);
	}
	return SLeafWidget::OnCursorQuery(Geometry, CursorEvent);
}

void SLBMultiSeriesLineChart::ClearHover()
{
	HoverScreenPosition.Reset();
	SetHoveredIndex(INDEX_NONE);
}

void SLBMultiSeriesLineChart::RefreshHover()
{
	if (HoverScreenPosition)
	{
		UpdateHover(GetTickSpaceGeometry(), *HoverScreenPosition, true);
	}
}

void SLBMultiSeriesLineChart::SetHoveredIndex(int32 Index)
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

void SLBMultiSeriesLineChart::UpdateHover(const FGeometry& Geometry, FVector2D ScreenPosition, bool bRefreshContent)
{
	HoverScreenPosition = ScreenPosition;
	if (!ChartStyle.bEnableHover || !IsEnabled() || Stack.Series.IsEmpty())
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}
	const FVector2D Size = Geometry.GetLocalSize();
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FLegendLayout Legend = MakeLegend(Size, Series, ChartStyle, *Measure, Font);
	const TOptional<FChartPlot> Plot = MakeChartPlot(Size, 0.0, Stack.Max, Font, *Measure, Legend.Height);
	const int32 Index = Plot ? Plot->HitCategory(Geometry.AbsoluteToLocal(ScreenPosition), Categories.Num()) : INDEX_NONE;
	if (Index == INDEX_NONE || !Stack.Series.ContainsByPredicate([Index](const FStackedSeries& Band)
		{ return Band.Values.IsValidIndex(Index) && Band.Values[Index].IsSet(); }))
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}

	const bool bChanged = HoveredIndex != Index;
	SetHoveredIndex(Index);
	const ULBMultiSeriesLineChart* Chart = Owner.Get();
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
		const TArray<TOptional<float>>& Values = Stack.Series[SeriesIndex].Values;
		if (Values.IsValidIndex(Index) && Values[Index])
		{
			const FLBLineChartSeries& Item = Series[SeriesIndex];
			HoverData.SeriesValues.Add({SeriesIndex, Item.Name, GetSeriesColor(Item, ChartStyle), *Values[Index]});
		}
	}
	if (UUserWidget* Widget = Host->GetCustomWidget())
	{
		if (bCreated || !LastHoverData || !HasSameHoverData(*LastHoverData, HoverData))
		{
			LastHoverData = HoverData;
			ILBMultiSeriesLineTooltip::Execute_UpdateMultiSeriesLineTooltip(Widget, HoverData);
		}
		return;
	}
	TArray<FTooltipRow> Rows;
	for (const FLBLineSeriesHoverValue& Value : HoverData.SeriesValues)
	{
		Rows.Add({Value.Name, Value.Value, Value.Color});
	}
	Host->SetContent(HoverData.Label, Rows, ChartStyle.LabelFontSize);
}

int32 SLBMultiSeriesLineChart::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FPaintGeometry PaintGeometry = Geometry.ToPaintGeometry();
	const ESlateDrawEffect Effects = ShouldBeEnabled(bParentEnabled) ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Tint = Style.GetColorAndOpacityTint();
	FSlateDrawElement::MakeBox(Elements, Layer, PaintGeometry, FCoreStyle::Get().GetBrush("WhiteBrush"),
		Effects, ChartStyle.BackgroundColor * Tint);
	if (Stack.Series.IsEmpty())
	{
		return Layer;
	}

	const FVector2D Size = Geometry.GetLocalSize();
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FLegendLayout Legend = MakeLegend(Size, Series, ChartStyle, *Measure, Font);
	const TOptional<FChartPlot> Plot = MakeChartPlot(Size, 0.0, Stack.Max, Font, *Measure, Legend.Height);
	if (!Plot)
	{
		return Layer;
	}
	DrawPlotAxes(Elements, Layer + 2, Layer + 3, Layer + 5, Geometry, *Plot, Font, Effects, ChartStyle.bShowGrid,
		ChartStyle.GridColor * Tint, ChartStyle.AxisColor * Tint, ChartStyle.LabelColor * Tint);
	DrawCategoryLabels(Elements, Layer + 5, Geometry, *Plot, Categories.Num(),
		[this](int32 Index) -> const FText& { return Categories[Index]; }, Font, *Measure, Effects, ChartStyle.LabelColor * Tint);
	DrawLegend(Elements, Layer + 5, Geometry, Legend, HiddenSeries, Font, Effects, Tint, ChartStyle.LabelColor);

	const FCategoryAxis XAxis = Plot->MakeCategoryAxis(Categories.Num());
	const double Substep = XAxis.GetSpacing() / Stack.Steps;
	const auto CategoryPoint = [&](int32 Index, const FStackedSeries& Band)
	{
		return FVector2f(XAxis.GetPosition(Index), Plot->MapY(Band.Columns[Index * Stack.Steps].Upper));
	};
	const bool bHover = HoveredIndex != INDEX_NONE && Effects != ESlateDrawEffect::DisabledEffect;
	if (bHover)
	{
		const double X = XAxis.GetPosition(HoveredIndex);
		DrawPlotLine(Elements, Layer + 3, Geometry, FVector2f(X, Plot->Top), FVector2f(X, Plot->Bottom),
			Effects, ChartStyle.AxisColor * Tint);
	}

	TArray<FAreaColumn> FillPath;
	TArray<FVector2f> LinePath;
	for (int32 SeriesIndex = 0; SeriesIndex < Series.Num(); ++SeriesIndex)
	{
		if (HiddenSeries.Contains(SeriesIndex))
		{
			continue;
		}
		const FLBLineChartSeries& Item = Series[SeriesIndex];
		const FStackedSeries& Band = Stack.Series[SeriesIndex];
		const FLinearColor LineColor = Item.LineColor * Tint;
		const FLinearColor FillColor = Item.FillColor * Tint;
		const ELBLineSeriesFill FillMode = ChartStyle.Fill;
		const FLinearColor BottomColor = FillMode == ELBLineSeriesFill::VerticalGradient ? Item.GradientBottomColor * Tint : FillColor;
		const FAreaGradient Fill{FillColor, BottomColor, static_cast<float>(Plot->MapY(Band.FillMax)),
			static_cast<float>(Plot->MapY(Band.FillMin))};
		const bool bFill = FillMode != ELBLineSeriesFill::None && (FillColor.A > 0.0f || BottomColor.A > 0.0f);
		for (const FIntPoint& Run : Band.Runs)
		{
			if (Run.X < Run.Y && (bFill || ChartStyle.bShowLine))
			{
				FillPath.Reset();
				LinePath.Reset();
				for (int32 Sample = Run.X * Stack.Steps; Sample <= Run.Y * Stack.Steps; ++Sample)
				{
					// 类目端点复用 XAxis 的精确位置，使线、面积和标记对齐。
					const double X = XAxis.GetPosition(Sample / Stack.Steps) + (Sample % Stack.Steps) * Substep;
					const FStackedColumn& Column = Band.Columns[Sample];
					const FVector2f Upper(X, Plot->MapY(Column.Upper));
					if (bFill)
					{
						FillPath.Add({Upper, FVector2f(X, Plot->MapY(Column.Lower))});
					}
					if (ChartStyle.bShowLine)
					{
						LinePath.Add(Upper);
					}
				}
				if (bFill)
				{
					DrawAreaStrip(Elements, Layer + 1, Geometry.GetAccumulatedRenderTransform(), FillPath, Fill, Effects);
				}
				if (ChartStyle.bShowLine)
				{
					FSlateDrawElement::MakeLines(Elements, Layer + 4, PaintGeometry, LinePath, Effects, LineColor, true,
						ChartStyle.LineThickness);
				}
			}
			if (ChartStyle.bShowMarkers)
			{
				for (int32 Index = Run.X; Index <= Run.Y; ++Index)
				{
					DrawMarker(Elements, Layer + 5, Geometry, CategoryPoint(Index, Band), 6.0f, Effects, LineColor);
				}
			}
		}
		if (bHover && Band.Values[HoveredIndex])
		{
			const FVector2f Point = CategoryPoint(HoveredIndex, Band);
			DrawMarker(Elements, Layer + 6, Geometry, Point, 12.0f, Effects, FLinearColor::White * Tint);
			DrawMarker(Elements, Layer + 7, Geometry, Point, 8.0f, Effects, GetSeriesColor(Item, ChartStyle) * Tint);
		}
	}
	return Layer + 7;
}
