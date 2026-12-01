#pragma once

#include "LBPieData.h"
#include "../Common/LBTooltipOverlay.h"
#include "Widgets/SLeafWidget.h"

class SLBPieChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLBPieChart) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ULBPieChart>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	void SetData(const TArray<FLBPieItem>& InItems);
	void SetStyle(const FLBPieChartStyle& InStyle);
	void RefreshHover();
	void ClearHover();

private:
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640, 360); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&,
		int32, const FWidgetStyle&, bool) const override;
	virtual void OnMouseEnter(const FGeometry&, const FPointerEvent&) override;
	virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent&) override;
	virtual void OnMouseLeave(const FPointerEvent&) override;
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
	virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override;

	void RebuildSlices();
	void SetHoveredIndex(int32 Index);
	void UpdateHover(const FGeometry& Geometry, FVector2D ScreenPosition, bool bRefreshContent);
	int32 HitLegend(const FGeometry& Geometry, const FPointerEvent& Event) const;

	TWeakObjectPtr<ULBPieChart> Owner;
	TArray<FLBPieItem> Items;
	FLBPieChartStyle ChartStyle;
	TArray<LBCharts::FPieSlice> Slices;
	TSet<int32> Hidden;
	LBCharts::FTooltipOverlay Tooltip;
	TOptional<FVector2D> PointerPosition;
	int32 HoveredIndex = INDEX_NONE;
};
