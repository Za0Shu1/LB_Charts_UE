#pragma once

#include "Components/Widget.h"
#include "LBLineChart.generated.h"

class SLBLineChart;
class UUserWidget;

UENUM(BlueprintType)
enum class ELBLineInterpolation : uint8
{
	Linear,
	Smooth
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBLineChartPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	float Value = 0.0f;
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBLineChartStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FLinearColor BackgroundColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FLinearColor LineColor = FLinearColor(FColor(84, 112, 198));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart",
		meta = (ClampMin = "0.5", ClampMax = "12"))
	float LineThickness = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	bool bShowMarkers = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart",
		meta = (EditCondition = "bShowMarkers", ClampMin = "1", ClampMax = "20"))
	float MarkerSize = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Area")
	bool bShowAreaFill = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Area", meta = (EditCondition = "bShowAreaFill"))
	FLinearColor AreaFillColor = FLinearColor(FColor(84, 112, 198, 102));

	/** Highlight the nearest category and show its value when the pointer is over the plot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bEnableHover = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor AxisColor = FLinearColor(FColor(156, 165, 182));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor LabelColor = FLinearColor(FColor(70, 81, 105));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes",
		meta = (ClampMin = "8", ClampMax = "32"))
	int32 LabelFontSize = 11;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	bool bShowGrid = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes", meta = (EditCondition = "bShowGrid"))
	FLinearColor GridColor = FLinearColor(FColor(224, 230, 241));
};

/** A single-series chart with a category X axis and a numeric Y axis. */
UCLASS(meta = (DisplayName = "LB Line Chart"))
class LBCHARTS_API ULBLineChart : public UWidget
{
	GENERATED_BODY()

public:
	ULBLineChart(const FObjectInitializer& ObjectInitializer);

	/** Points are drawn in array order. A non-finite value leaves a gap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (TitleProperty = "Label"))
	TArray<FLBLineChartPoint> Data;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	ELBLineInterpolation Interpolation = ELBLineInterpolation::Linear;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FLBLineChartStyle ChartStyle;

	/** 使用实现 LB Chart Tooltip 接口的 Widget Blueprint。留空时使用内置提示。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart",
		meta = (MustImplement = "/Script/LBCharts.LBChartTooltip"))
	TSubclassOf<UUserWidget> TooltipWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "LB Charts")
	void SetChartData(const TArray<FLBLineChartPoint>& InData);

	UFUNCTION(BlueprintCallable, Category = "LB Charts")
	void SetInterpolation(ELBLineInterpolation InInterpolation);

	UFUNCTION(BlueprintCallable, Category = "LB Charts")
	void SetChartStyle(const FLBLineChartStyle& InStyle);

	UFUNCTION(BlueprintCallable, Category = "LB Charts")
	void SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SLBLineChart> SlateChart;
};
