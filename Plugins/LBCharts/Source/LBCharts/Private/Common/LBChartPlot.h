#pragma once

#include "CoreMinimal.h"
#include "LBChartAxis.h"
#include "Rendering/DrawElements.h"

struct FGeometry;
class FSlateFontMeasure;

namespace LBCharts
{
struct FTickLabel
{
	FString Text;
	FVector2D Size;
};

void DrawPlotLabel(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	const FTickLabel& Label, FVector2D Position, const FSlateFontInfo& Font, ESlateDrawEffect Effects, FLinearColor Color);

struct FChartPlot
{
	FValueAxis YAxis;
	TArray<FTickLabel, TInlineAllocator<12>> YLabels;
	double Left;
	double Top;
	double Right;
	double Bottom;
	double TextHeight;

	FCategoryAxis MakeCategoryAxis(int32 Count) const { return FCategoryAxis(Count, Left, Right); }
	double MapY(double Value) const { return YAxis.Map(Value, Bottom, Top); }
	int32 HitCategory(FVector2D Pointer, int32 Count) const;
};

TOptional<FChartPlot> MakeChartPlot(FVector2D Size, double MinValue, double MaxValue,
	const FSlateFontInfo& Font, const FSlateFontMeasure& FontMeasure, double TopInset = 0.0);

void DrawPlotAxes(FSlateWindowElementList& Elements, int32 GridLayer, int32 AxisLayer, int32 LabelLayer,
	const FGeometry& Geometry, const FChartPlot& Plot, const FSlateFontInfo& Font, ESlateDrawEffect Effects,
	bool bShowGrid, FLinearColor Grid, FLinearColor Axis, FLinearColor Label);

void DrawCategoryLabels(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	const FChartPlot& Plot, int32 Count, TFunctionRef<const FText&(int32)> GetLabel,
	const FSlateFontInfo& Font, const FSlateFontMeasure& Measure, ESlateDrawEffect Effects, FLinearColor Color);

void DrawPlotLine(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	FVector2f A, FVector2f B, ESlateDrawEffect Effects, FLinearColor Color);

void DrawMarker(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	FVector2f Point, float Diameter, ESlateDrawEffect Effects, FLinearColor Color);
}
