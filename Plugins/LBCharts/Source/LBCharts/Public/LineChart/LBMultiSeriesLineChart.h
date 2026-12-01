#pragma once

#include "LBLineChart.h"
#include "LBMultiSeriesLineChart.generated.h"

class SLBMultiSeriesLineChart;

UENUM(BlueprintType)
enum class ELBLineSeriesFill : uint8
{
	None,
	Solid,
	VerticalGradient
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBLineSeriesValue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	bool bHasValue = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series", meta = (EditCondition = "bHasValue", ClampMin = "0.0"))
	float Value = 0.0f;
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBLineChartSeries
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FText Name;

	/** 与共享类目按下标对齐。未提供、非有限或负值的数据点视为缺失。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	TArray<FLBLineSeriesValue> Values;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FLinearColor LineColor = FLinearColor(FColor(84, 112, 198));

	/** 纯色填充的颜色，或渐变填充的顶部颜色。Alpha 决定透明度。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FLinearColor FillColor = FLinearColor(FColor(84, 112, 198, 128));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FLinearColor GradientBottomColor = FLinearColor(FColor(84, 112, 198, 32));
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBMultiSeriesLineChartStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	bool bStackSeries = true;

	/** 所有系列共用线条、标记和填充设置。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	bool bShowLine = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart", meta = (EditCondition = "bShowLine", ClampMin = "0.5", ClampMax = "12"))
	float LineThickness = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	bool bShowMarkers = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	ELBLineSeriesFill Fill = ELBLineSeriesFill::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	bool bShowLegend = true;

	/** 点击图例时隐藏或恢复对应系列，并重新计算堆叠。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart", meta = (EditCondition = "bShowLegend"))
	bool bEnableLegendToggle = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bEnableHover = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FLinearColor BackgroundColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor AxisColor = FLinearColor(FColor(156, 165, 182));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor LabelColor = FLinearColor(FColor(70, 81, 105));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes", meta = (ClampMin = "8", ClampMax = "32"))
	int32 LabelFontSize = 11;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	bool bShowGrid = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor GridColor = FLinearColor(FColor(224, 230, 241));
};

UCLASS(meta = (DisplayName = "LB Multi-Series Line Chart"))
class LBCHARTS_API ULBMultiSeriesLineChart : public UWidget
{
	GENERATED_BODY()

public:
	ULBMultiSeriesLineChart(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	TArray<FText> Categories;

	/** 数组顺序决定堆叠顺序、图例顺序及提示顺序。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (TitleProperty = "Name"))
	TArray<FLBLineChartSeries> Series;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	ELBLineInterpolation Interpolation = ELBLineInterpolation::Linear;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FLBMultiSeriesLineChartStyle ChartStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart",
		meta = (MustImplement = "/Script/LBCharts.LBMultiSeriesLineTooltip"))
	TSubclassOf<UUserWidget> TooltipWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Line Charts")
	void SetChartData(const TArray<FText>& InCategories, const TArray<FLBLineChartSeries>& InSeries);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Line Charts")
	void SetInterpolation(ELBLineInterpolation InInterpolation);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Line Charts")
	void SetChartStyle(const FLBMultiSeriesLineChartStyle& InStyle);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Line Charts")
	void SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SLBMultiSeriesLineChart> SlateChart;
};
