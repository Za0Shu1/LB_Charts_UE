#include "LBBarPlot.h"

#include "Fonts/FontMeasure.h"
#include "Layout/Geometry.h"

namespace LBCharts
{
namespace
{
FBarValueScale MakeValueScale(FVector2D Range, int32 DesiredIntervals, const FText& Unit,
	const FSlateFontInfo& Font, const FSlateFontMeasure& Measure)
{
	FBarValueScale Scale{FValueAxis::BuildForRange(Range.X, Range.Y, DesiredIntervals), {}, 0.0};
	const FString Suffix = Unit.IsEmpty() ? FString() : TEXT(" ") + Unit.ToString();
	for (int32 Tick = 0; Tick < Scale.Axis.GetTickCount(); ++Tick)
	{
		FTickLabel& Label = Scale.Labels.AddDefaulted_GetRef();
		Label.Text = Scale.Axis.FormatTick(Tick) + Suffix;
		Label.Size = Measure.Measure(FStringView(Label.Text), Font);
		Scale.LabelWidth = FMath::Max(Scale.LabelWidth, Label.Size.X);
	}
	return Scale;
}
}

FCategoryAxis FBarPlot::MakeCategoryAxis(int32 Count) const
{
	return bHorizontal ? FCategoryAxis(Count, Bounds.Bottom, Bounds.Top, true)
		: FCategoryAxis(Count, Bounds.Left, Bounds.Right, true);
}

int32 FBarPlot::HitCategory(FVector2D Pointer, int32 Count) const
{
	return Bounds.ContainsPoint(FVector2f(Pointer))
		? MakeCategoryAxis(Count).FindNearestIndex(bHorizontal ? Pointer.Y : Pointer.X)
		: INDEX_NONE;
}

double FBarPlot::MapValue(double Value, bool bRightAxis) const
{
	const FValueAxis& Axis = bRightAxis && Secondary ? Secondary->Axis : Primary.Axis;
	return bHorizontal ? Axis.Map(Value, Bounds.Left, Bounds.Right) : Axis.Map(Value, Bounds.Bottom, Bounds.Top);
}

FVector2f FBarPlot::Position(double Category, double ValuePosition) const
{
	return bHorizontal ? FVector2f(ValuePosition, Category) : FVector2f(Category, ValuePosition);
}

FSlateRect FBarPlot::Rectangle(double CategoryMin, double CategoryMax, double ValueA, double ValueB) const
{
	const FVector2f Min = Position(CategoryMin, FMath::Min(ValueA, ValueB));
	const FVector2f Max = Position(CategoryMax, FMath::Max(ValueA, ValueB));
	return FSlateRect(Min.X, Min.Y, Max.X, Max.Y);
}

TOptional<FBarPlot> MakeBarPlot(FVector2D Size, TArrayView<const FText> Categories, const FBarData& Data,
	bool bHorizontal, const FText& LeftUnit, const FText& RightUnit, double TopInset,
	const FSlateFontInfo& Font, const FSlateFontMeasure& Measure)
{
	if (Size.X < 64.0 || Size.Y < 64.0 || Categories.IsEmpty())
	{
		return {};
	}

	const double TextHeight = Measure.GetMaxCharacterHeight(Font);
	const double Top = TopInset + FMath::Max(14.0, TextHeight * 0.5 + 4.0);
	const double Bottom = Size.Y - TextHeight - 15.0;
	const double Length = bHorizontal ? Size.X : Bottom - Top;
	const double TickSpace = bHorizontal ? 68.0 : TextHeight + 12.0;
	const int32 Intervals = FMath::Clamp(FMath::FloorToInt32(Length / TickSpace), 2, 6);
	FBarPlot Plot{MakeValueScale(Data.Ranges[0], Intervals, LeftUnit, Font, Measure), {},
		FSlateRect(40.0, Top, Size.X - 18.0, Bottom), bHorizontal, TextHeight};

	if (bHorizontal)
	{
		double Width = 0.0;
		for (const FText& Text : Categories)
		{
			Width = FMath::Max(Width, static_cast<double>(Measure.Measure(Text, Font).X));
		}
		Plot.Bounds.Left = FMath::Max(40.0, FMath::Min(Width, Size.X / 3.0) + 16.0);
		Plot.Bounds.Right = Size.X - FMath::Max(18.0, Plot.Primary.LabelWidth * 0.5 + 3.0);
	}
	else
	{
		Plot.Bounds.Left = FMath::Max(40.0, Plot.Primary.LabelWidth + 16.0);
		if (Data.bHasRightAxis)
		{
			Plot.Secondary = MakeValueScale(Data.Ranges[1], Intervals, RightUnit, Font, Measure);
			Plot.Bounds.Right = Size.X - FMath::Max(18.0, Plot.Secondary->LabelWidth + 16.0);
		}
	}
	if (Plot.Bounds.GetSize().X < 16.0 || Plot.Bounds.GetSize().Y < 16.0)
	{
		return {};
	}
	return Plot;
}

void DrawBarAxes(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry, const FBarPlot& Plot,
	TArrayView<const FText> Categories, const FSlateFontInfo& Font, const FSlateFontMeasure& Measure,
	const FLBBarChartStyle& ChartStyle, ESlateDrawEffect Effects, FLinearColor Tint)
{
	const FSlateRect Bounds = Plot.Bounds;
	const FLinearColor Axis = ChartStyle.AxisColor * Tint;
	const FLinearColor Grid = ChartStyle.GridColor * Tint;
	const FLinearColor LabelColor = ChartStyle.LabelColor * Tint;
	const auto DrawAxis = [&](FVector2f Start, FVector2f End)
	{
		DrawPlotLine(Elements, Layer + 3, Geometry, Start, End, Effects, Axis);
	};
	const auto DrawLabel = [&](const FTickLabel& Label, FVector2D Position)
	{
		DrawPlotLabel(Elements, Layer + 5, Geometry, Label, Position, Font, Effects, LabelColor);
	};
	const auto DrawScale = [&](const FBarValueScale& Scale, bool bRight)
	{
		const int32 TickCount = Scale.Axis.GetTickCount();
		const double Step = Plot.bHorizontal ? Bounds.GetSize().X / (TickCount - 1) : Bounds.GetSize().Y / (TickCount - 1);
		const double LabelExtent = Plot.bHorizontal ? Scale.LabelWidth : Plot.TextHeight;
		const int32 Stride = FMath::Max(1, FMath::CeilToInt32((LabelExtent + 4.0) / Step));
		for (int32 Tick = 0; Tick < TickCount; ++Tick)
		{
			const double Value = Scale.Axis.GetTickValue(Tick);
			const double Position = Plot.MapValue(Value, bRight);
			if (!bRight && ChartStyle.bShowGrid && Value != 0.0)
			{
				const double Start = Plot.bHorizontal ? Bounds.Top : Bounds.Left;
				const double End = Plot.bHorizontal ? Bounds.Bottom : Bounds.Right;
				DrawPlotLine(Elements, Layer + 2, Geometry, Plot.Position(Start, Position),
					Plot.Position(End, Position), Effects, Grid);
			}
			if (Tick % Stride == 0)
			{
				const FTickLabel& Label = Scale.Labels[Tick];
				const double LabelX = bRight ? Bounds.Right + 8.0 : Bounds.Left - Label.Size.X - 8.0;
				DrawLabel(Label, Plot.bHorizontal ? FVector2D(Position - Label.Size.X * 0.5, Bounds.Bottom + 8.0)
					: FVector2D(LabelX, Position - Label.Size.Y * 0.5));
			}
		}
	};
	DrawScale(Plot.Primary, false);
	DrawAxis(FVector2f(Bounds.Left, Bounds.Top), FVector2f(Bounds.Left, Bounds.Bottom));
	if (Plot.Secondary)
	{
		DrawScale(*Plot.Secondary, true);
		DrawAxis(FVector2f(Bounds.Right, Bounds.Top), FVector2f(Bounds.Right, Bounds.Bottom));
	}

	const double Zero = Plot.MapValue(0.0);
	DrawAxis(FVector2f(Bounds.Left, Bounds.Bottom), FVector2f(Bounds.Right, Bounds.Bottom));
	if (Plot.bHorizontal && !FMath::IsNearlyEqual(Zero, static_cast<double>(Bounds.Left)))
	{
		DrawAxis(FVector2f(Zero, Bounds.Top), FVector2f(Zero, Bounds.Bottom));
	}
	if (!Plot.bHorizontal && !FMath::IsNearlyEqual(Zero, static_cast<double>(Bounds.Bottom)))
	{
		DrawAxis(FVector2f(Bounds.Left, Zero), FVector2f(Bounds.Right, Zero));
	}

	const FCategoryAxis CategoriesAxis = Plot.MakeCategoryAxis(Categories.Num());
	const double Band = CategoriesAxis.GetSpacing();
	if (ChartStyle.bShowCategoryTicks)
	{
		const bool bCentered = ChartStyle.bAlignTicksWithLabels;
		for (int32 Tick = 0; Tick < Categories.Num() + (bCentered ? 0 : 1); ++Tick)
		{
			const double Start = Plot.bHorizontal ? Bounds.Bottom : Bounds.Left;
			const double Position = bCentered ? CategoriesAxis.GetPosition(Tick) : Start + Band * Tick;
			const double Edge = Plot.bHorizontal ? Bounds.Left : Bounds.Bottom;
			DrawAxis(Plot.Position(Position, Edge), Plot.Position(Position, Edge + (Plot.bHorizontal ? -4.0 : 4.0)));
		}
	}

	double LastEnd = 0.0;
	const double WidgetWidth = Geometry.GetLocalSize().X;
	for (int32 Order = 0; Order < Categories.Num(); ++Order)
	{
		const int32 Index = Plot.bHorizontal ? Categories.Num() - Order - 1 : Order;
		const FString& Text = Categories[Index].ToString();
		if (Text.IsEmpty())
		{
			continue;
		}
		const FTickLabel Label{Text, Measure.Measure(FStringView(Text), Font)};
		const double Center = CategoriesAxis.GetPosition(Index);
		if (Plot.bHorizontal)
		{
			const double Y = Center - Label.Size.Y * 0.5;
			if (Y >= LastEnd)
			{
				const double X = FMath::Max(2.0, Bounds.Left - Label.Size.X - 8.0);
				const FPaintGeometry LabelClip = Geometry.ToPaintGeometry(FVector2f(Bounds.Left - X - 8.0, Label.Size.Y + 2.0),
					FSlateLayoutTransform(FVector2f(X, Y)));
				Elements.PushClip(FSlateClippingZone(LabelClip));
				DrawLabel(Label, FVector2D(X, Y));
				Elements.PopClip();
				LastEnd = Y + Label.Size.Y + 3.0;
			}
		}
		else
		{
			const double X = FMath::Clamp(Center - Label.Size.X * 0.5, 2.0, FMath::Max(2.0, WidgetWidth - Label.Size.X - 2.0));
			if (X >= LastEnd && Label.Size.X <= WidgetWidth - 4.0)
			{
				DrawLabel(Label, FVector2D(X, Bounds.Bottom + 8.0));
				LastEnd = X + Label.Size.X + 8.0;
			}
		}
	}
}
}
