#pragma once

#include "CoreMinimal.h"
#include "Layout/SlateRect.h"
#include "Rendering/DrawElements.h"

class FSlateFontMeasure;

namespace LBCharts
{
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

	int32 Hit(FVector2D Pointer) const;
};

FLegendLayout MakeChartLegend(FVector2D Size, int32 Count, const FSlateFontMeasure& Measure,
	const FSlateFontInfo& Font, TFunctionRef<const FText&(int32)> GetName, TFunctionRef<FLinearColor(int32)> GetColor);
void DrawLegend(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry, const FLegendLayout& Legend,
	const TSet<int32>& HiddenSeries, const FSlateFontInfo& Font, ESlateDrawEffect Effects, FLinearColor Tint, FLinearColor Label);
}
