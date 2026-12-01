#include "LBChartLegend.h"

#include "Fonts/FontMeasure.h"
#include "LBChartPlot.h"

namespace LBCharts
{
int32 FLegendLayout::Hit(FVector2D Pointer) const
{
	for (const FLegendItem& Item : Items)
	{
		if (Item.HitRect.ContainsPoint(FVector2f(Pointer)))
		{
			return Item.SeriesIndex;
		}
	}
	return INDEX_NONE;
}

FLegendLayout MakeChartLegend(FVector2D Size, int32 Count, const FSlateFontMeasure& Measure,
	const FSlateFontInfo& Font, TFunctionRef<const FText&(int32)> GetName, TFunctionRef<FLinearColor(int32)> GetColor)
{
	FLegendLayout Result;
	constexpr double Padding = 12.0;
	constexpr double SwatchSpace = 15.0;
	const double RowHeight = Measure.GetMaxCharacterHeight(Font) + 6.0;
	const double Right = Size.X - Padding;
	double X = Padding;
	double Y = 6.0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FString Text = GetName(Index).ToString().Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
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
		Result.Items.Add({Index, Text, FVector2D(X, Y), TextSize, GetColor(Index), HitRect});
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
		DrawPlotLabel(Elements, Layer, Geometry, {Item.Text, Item.Size}, Item.Position + FVector2D(15.0, 0.0),
			Font, Effects, Label * ItemTint);
	}
}
}
