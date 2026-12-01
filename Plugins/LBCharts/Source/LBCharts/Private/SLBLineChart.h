#pragma once

#include "LBLineChart.h"
#include "Widgets/SLeafWidget.h"

class SLBChartTooltip;
class UGameViewportClient;

class SLBLineChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLBLineChart) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ULBLineChart>, Owner)
	SLATE_END_ARGS()

	virtual ~SLBLineChart() override;
	void Construct(const FArguments& InArgs);
	void SetData(const TArray<FLBLineChartPoint>& InData);
	void SetInterpolation(ELBLineInterpolation InInterpolation);
	void SetChartStyle(const FLBLineChartStyle& InStyle);
	void RefreshHover();
	void ClearHover();

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void UpdateHover(const FGeometry& DesktopGeometry, FVector2D ScreenPosition, bool bRefreshContent = false);
	void SetHoveredIndex(int32 Index);
	void RemoveTooltip();

	TArray<FLBLineChartPoint> Data;
	ELBLineInterpolation Interpolation = ELBLineInterpolation::Linear;
	FLBLineChartStyle ChartStyle;
	float MinValue = 0.0f;
	float MaxValue = 0.0f;
	TOptional<FVector2D> HoverScreenPosition;
	int32 HoveredIndex = INDEX_NONE;
	TWeakObjectPtr<ULBLineChart> Owner;
	TWeakObjectPtr<UGameViewportClient> TooltipViewport;
	TSharedPtr<SLBChartTooltip> Tooltip;
};
