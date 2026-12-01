#pragma once

#include "LBBarData.h"
#include "../Common/LBTooltipOverlay.h"
#include "Widgets/SLeafWidget.h"

class FSlateFontMeasure;

namespace LBCharts
{
struct FLegendLayout;
}

class SLBBarChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLBBarChart) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ULBBarChartBase>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	void SetData(const TArray<FText>& InCategories, TArray<LBCharts::FBarPlotSeries> InSeries,
		ELBBarOrientation InOrientation, FText InLeftUnit = {}, FText InRightUnit = {});
	void SetStyle(const FLBBarChartStyle& InStyle);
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

	LBCharts::FLegendLayout LayoutLegend(FVector2D Size, const FSlateFontMeasure& Measure, const FSlateFontInfo& Font) const;
	int32 HitLegend(const FGeometry& Geometry, const FPointerEvent& Event) const;
	void RebuildData();
	void SetHoveredIndex(int32 Index);
	void UpdateHover(const FGeometry& Geometry, FVector2D ScreenPosition, bool bRefreshContent);

	TWeakObjectPtr<ULBBarChartBase> Owner;
	TArray<FText> Categories;
	TArray<LBCharts::FBarPlotSeries> Series;
	ELBBarOrientation Orientation = ELBBarOrientation::Vertical;
	FText LeftUnit;
	FText RightUnit;
	FLBBarChartStyle ChartStyle;
	LBCharts::FBarData Data;
	TSet<int32> Hidden;
	LBCharts::FTooltipOverlay Tooltip;
	TOptional<FVector2D> PointerPosition;
	int32 HoveredIndex = INDEX_NONE;
};
