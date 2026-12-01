#pragma once

#include "LBStackedLineData.h"
#include "LineChart/LBMultiSeriesLineTooltip.h"
#include "../Common/LBTooltipOverlay.h"
#include "Widgets/SLeafWidget.h"

class SLBMultiSeriesLineChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLBMultiSeriesLineChart) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ULBMultiSeriesLineChart>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	void SetData(const TArray<FText>& InCategories, const TArray<FLBLineChartSeries>& InSeries);
	void SetChartStyle(const FLBMultiSeriesLineChartStyle& InStyle);
	void SetInterpolation(ELBLineInterpolation InInterpolation);
	void RefreshHover();
	void ClearHover();

private:
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640.0, 360.0); }
	virtual void OnMouseEnter(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& CursorEvent) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

	void RebuildStack();
	void UpdateHover(const FGeometry& Geometry, FVector2D ScreenPosition, bool bRefreshContent);
	void SetHoveredIndex(int32 Index);
	int32 HitLegend(const FGeometry& Geometry, const FPointerEvent& MouseEvent) const;

	TArray<FText> Categories;
	TArray<FLBLineChartSeries> Series;
	TSet<int32> HiddenSeries;
	LBCharts::FStackedLineData Stack;
	ELBLineInterpolation Interpolation = ELBLineInterpolation::Linear;
	FLBMultiSeriesLineChartStyle ChartStyle;
	TOptional<FVector2D> HoverScreenPosition;
	TOptional<FLBMultiSeriesLineHoverData> LastHoverData;
	int32 HoveredIndex = INDEX_NONE;
	TWeakObjectPtr<ULBMultiSeriesLineChart> Owner;
	LBCharts::FTooltipOverlay Tooltip;
};
