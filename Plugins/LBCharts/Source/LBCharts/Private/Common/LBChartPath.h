#pragma once

#include "CoreMinimal.h"
#include "Rendering/DrawElements.h"

namespace LBCharts
{
// 等间距类目的分段 Hermite 插值。缺少段外邻点时使用本段斜率。
double SampleSmoothSegment(TOptional<double> Previous, double Start, double End, TOptional<double> Next, double T);
void MakeSmoothPath(TArrayView<const FVector2f> Points, TArray<FVector2f>& OutPath);

struct FAreaColumn
{
	FVector2f Upper;
	FVector2f Lower;
	TOptional<FLinearColor> Above;
	TOptional<FLinearColor> Below;
};

struct FAreaGradient
{
	FLinearColor TopColor;
	FLinearColor BottomColor;
	float TopY = 0.0f;
	float BottomY = 0.0f;

	FLinearColor Sample(float Y) const;
};

struct FAreaStripEnd
{
	bool bSoften = false;
	TOptional<FLinearColor> Adjacent;
	// The part of this end that touches its neighbor, measured from Upper to Lower.
	TOptional<FVector2f> SharedRange;
};

void DrawAreaStrip(FSlateWindowElementList& Elements, int32 Layer, const FSlateRenderTransform& Transform,
	TArrayView<const FAreaColumn> Columns, const FAreaGradient& Fill, ESlateDrawEffect Effects,
	const FAreaStripEnd& StartEdge = {}, const FAreaStripEnd& EndEdge = {});
}
