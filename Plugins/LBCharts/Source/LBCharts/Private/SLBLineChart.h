#pragma once

#include "LBLineChart.h"
#include "Widgets/SLeafWidget.h"

class SLBLineChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLBLineChart) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetData(const TArray<FLBLineChartPoint>& InData);
	void SetInterpolation(ELBLineInterpolation InInterpolation);
	void SetChartStyle(const FLBLineChartStyle& InStyle);

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	TArray<FLBLineChartPoint> Data;
	ELBLineInterpolation Interpolation = ELBLineInterpolation::Linear;
	FLBLineChartStyle ChartStyle;
	float MinValue = 0.0f;
	float MaxValue = 0.0f;
	TOptional<FVector2D> HoverScreenPosition;
};
