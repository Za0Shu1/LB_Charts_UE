#include "LBChartPlot.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Layout/Geometry.h"

namespace LBCharts
{
namespace
{
void DrawPlotLabel(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	const FTickLabel& Label, FVector2D Position, const FSlateFontInfo& Font, ESlateDrawEffect Effects, FLinearColor Color)
{
	FSlateDrawElement::MakeText(Elements, Layer,
		Geometry.ToPaintGeometry(FVector2f(Label.Size), FSlateLayoutTransform(FVector2f(Position))),
		Label.Text, Font, Effects, Color);
}
}

TOptional<FChartPlot> MakeChartPlot(FVector2D Size, double MinValue, double MaxValue,
	const FSlateFontInfo& Font, const FSlateFontMeasure& FontMeasure, double TopInset)
{
	if (Size.X < 64.0 || Size.Y < 64.0)
	{
		return {};
	}

	const double TextHeight = FontMeasure.GetMaxCharacterHeight(Font);
	const double Top = TopInset + FMath::Max(14.0, TextHeight * 0.5 + 4.0);
	const double Bottom = Size.Y - TextHeight - 15.0;
	const double Height = Bottom - Top;
	if (Height <= 0.0)
	{
		return {};
	}

	const int32 DesiredIntervals = FMath::Clamp(FMath::FloorToInt32(Height / (TextHeight + 12.0)), 2, 6);
	FChartPlot Plot{FValueAxis::BuildForRange(MinValue, MaxValue, DesiredIntervals), {},
		40.0, Top, Size.X - 18.0, Bottom, TextHeight};
	for (int32 Tick = 0; Tick < Plot.YAxis.GetTickCount(); ++Tick)
	{
		FTickLabel& Label = Plot.YLabels.AddDefaulted_GetRef();
		Label.Text = Plot.YAxis.FormatTick(Tick);
		Label.Size = FontMeasure.Measure(FStringView(Label.Text), Font);
		Plot.Left = FMath::Max(Plot.Left, Label.Size.X + 16.0);
	}
	if (Plot.Right - Plot.Left < 16.0)
	{
		return {};
	}
	return Plot;
}

int32 FChartPlot::HitCategory(FVector2D Pointer, int32 Count) const
{
	constexpr double AxisHitSlop = 12.0;
	if (Pointer.Y < Top || Pointer.Y > Bottom || Pointer.X < Left - AxisHitSlop || Pointer.X > Right + AxisHitSlop)
	{
		return INDEX_NONE;
	}
	return MakeCategoryAxis(Count).FindNearestIndex(FMath::Clamp(Pointer.X, Left, Right));
}

void DrawPlotLine(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	FVector2f A, FVector2f B, ESlateDrawEffect Effects, FLinearColor Color)
{
	FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), TArray<FVector2f>{A, B},
		Effects, Color, true, 1.0f);
}

void DrawPlotAxes(FSlateWindowElementList& Elements, int32 GridLayer, int32 AxisLayer, int32 LabelLayer,
	const FGeometry& Geometry, const FChartPlot& Plot, const FSlateFontInfo& Font, ESlateDrawEffect Effects,
	bool bShowGrid, FLinearColor Grid, FLinearColor Axis, FLinearColor LabelColor)
{
	const int32 TickCount = Plot.YAxis.GetTickCount();
	const int32 LabelStride = FMath::Max(1, FMath::CeilToInt32((Plot.TextHeight + 3.0) * (TickCount - 1) /
		(Plot.Bottom - Plot.Top)));
	for (int32 Tick = 0; Tick < TickCount; ++Tick)
	{
		const double Value = Plot.YAxis.GetTickValue(Tick);
		const double Y = Plot.MapY(Value);
		if (bShowGrid && Value != 0.0)
		{
			DrawPlotLine(Elements, GridLayer, Geometry, FVector2f(Plot.Left, Y), FVector2f(Plot.Right, Y), Effects, Grid);
		}
		if (Tick % LabelStride == 0)
		{
			const FTickLabel& Label = Plot.YLabels[Tick];
			DrawPlotLabel(Elements, LabelLayer, Geometry, Label,
				FVector2D(Plot.Left - Label.Size.X - 8.0, Y - Label.Size.Y * 0.5), Font, Effects, LabelColor);
		}
	}
	const double ZeroY = Plot.MapY(0.0);
	DrawPlotLine(Elements, AxisLayer, Geometry, FVector2f(Plot.Left, ZeroY), FVector2f(Plot.Right, ZeroY), Effects, Axis);
	DrawPlotLine(Elements, AxisLayer, Geometry, FVector2f(Plot.Left, Plot.Top), FVector2f(Plot.Left, Plot.Bottom), Effects, Axis);
}

void DrawCategoryLabels(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	const FChartPlot& Plot, int32 Count, TFunctionRef<const FText&(int32)> GetLabel,
	const FSlateFontInfo& Font, const FSlateFontMeasure& Measure, ESlateDrawEffect Effects, FLinearColor Color)
{
	const double Width = Geometry.GetLocalSize().X;
	const FCategoryAxis XAxis = Plot.MakeCategoryAxis(Count);
	double LastLabelRight = -8.0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const double X = XAxis.GetPosition(Index);
		const FString& Text = GetLabel(Index).ToString();
		if (Text.IsEmpty() || X < LastLabelRight)
		{
			continue;
		}
		const FTickLabel Label{Text, Measure.Measure(FStringView(Text), Font)};
		const double LabelLeft = FMath::Max(2.0, FMath::Min(X - Label.Size.X * 0.5, Width - Label.Size.X - 2.0));
		if (LabelLeft >= LastLabelRight && Label.Size.X <= Width - 4.0)
		{
			DrawPlotLabel(Elements, Layer, Geometry, Label, FVector2D(LabelLeft, Plot.Bottom + 8.0), Font, Effects, Color);
			LastLabelRight = LabelLeft + Label.Size.X + 8.0;
		}
	}
}

void DrawMarker(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	FVector2f Point, float Diameter, ESlateDrawEffect Effects, FLinearColor Color)
{
	static const FSlateRoundedBoxBrush MarkerBrush(FLinearColor::White);
	const FVector2f MarkerSize(Diameter, Diameter);
	FSlateDrawElement::MakeBox(Elements, Layer,
		Geometry.ToPaintGeometry(MarkerSize, FSlateLayoutTransform(Point - MarkerSize * 0.5f)),
		&MarkerBrush, Effects, Color);
}
}
