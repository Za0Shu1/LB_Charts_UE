#pragma once

#include "LBChartLegend.h"
#include "LBChartPlot.h"
#include "LBItemChartStyle.h"
#include "LBTooltipOverlay.h"
#include "Widgets/SLeafWidget.h"

class UWidget;

namespace LBCharts
{
struct FItemChartShape
{
	int32 Index;
	TArray<FVector2f> Points;
	float FillOpacity = 1.0f;
};

struct FItemChartLabel
{
	FTickLabel Text;
	FVector2D Position;
	FLinearColor Color;
};

struct FItemChartLayout
{
	TArray<FItemChartShape> Shapes;
	TArray<FItemChartLabel> Labels;
	TArray<TArray<FVector2f>> GridLines;
	TOptional<FVector2f> RadarCenter;
	FLinearColor GridColor;
	float LineWidth = 1.0f;
	float MarkerSize = 0.0f;
	bool bJoinStages = false;
};

class SLBItemChart : public SLeafWidget
{
public:
	void ClearHover();

protected:
	void Initialize(const UWidget* InOwner);
	void RefreshChart(bool bResetVisibility);

	virtual const FLBItemChartStyle& GetChartStyle() const = 0;
	virtual int32 GetItemCount() const = 0;
	virtual const FText& GetItemName(int32 Index) const = 0;
	virtual FLinearColor GetItemColor(int32 Index) const = 0;
	virtual FItemChartLayout MakeLayout(const FSlateRect& Bounds, const FSlateFontInfo& Font,
		const FSlateFontMeasure& Measure) const = 0;
	virtual void GetTooltipRows(int32 Index, TArray<FTooltipRow>& Rows) const = 0;

	TSet<int32> Hidden;

private:
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(420, 280); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual void OnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseLeave(const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

	FLegendLayout MakeLegend(FVector2D Size, const FSlateFontInfo& Font, const FSlateFontMeasure& Measure) const;
	void UpdateHover(const FGeometry& Geometry, FVector2D Position, bool bRefresh = false);
	void SetHover(int32 Index);

	TWeakObjectPtr<const UWidget> Owner;
	TOptional<FVector2D> Pointer;
	int32 Hovered = INDEX_NONE;
	FTooltipOverlay Tooltip;
};
}
