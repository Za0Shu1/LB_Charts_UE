#pragma once

#include "Components/Widget.h"
#include "LBBarChart.generated.h"

class SLBBarChart;
class UUserWidget;

UENUM(BlueprintType)
enum class ELBBarOrientation : uint8
{
	Vertical,
	Horizontal
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBBarValue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	bool bHasValue = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series", meta = (EditCondition = "bHasValue"))
	float Value = 0.0f;
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBBarSeries
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FText Name;

	/** Values are aligned to Categories by index. An omitted item, unset flag or non-finite value is missing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	TArray<FLBBarValue> Values;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FLinearColor Color = FLinearColor(FColor(84, 112, 198));

	/** Bars with the same non-empty group and axis stack together. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FName StackGroup;
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBBarChartStyle
{
	GENERATED_BODY()

	/** Fraction of each category band available to bars and their internal gaps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bars", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float BarWidthRatio = 0.65f;

	/** Gap between neighboring bars, as a fraction of one bar's width. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bars", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BarGapRatio = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bars", meta = (ClampMin = "0.0"))
	float CornerRadius = 0.0f;

	/** Use a full-width rounded cap on the visible end of each bar or stack. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bars")
	bool bSemicircularEnds = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bars")
	bool bShowBarBackground = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bars", meta = (EditCondition = "bShowBarBackground"))
	FLinearColor BarBackgroundColor = FLinearColor(FColor(180, 180, 180, 51));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	bool bShowCategoryTicks = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes", meta = (EditCondition = "bShowCategoryTicks"))
	bool bAlignTicksWithLabels = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	bool bShowGrid = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor GridColor = FLinearColor(FColor(224, 230, 241));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor AxisColor = FLinearColor(FColor(156, 165, 182));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes")
	FLinearColor LabelColor = FLinearColor(FColor(70, 81, 105));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Axes", meta = (ClampMin = "8", ClampMax = "32"))
	int32 LabelFontSize = 11;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FLinearColor BackgroundColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bShowLegend = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (EditCondition = "bShowLegend"))
	bool bEnableLegendToggle = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bEnableHover = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FLinearColor HoverBandColor = FLinearColor(FColor(156, 165, 182, 42));
};

UCLASS(Abstract)
class LBCHARTS_API ULBBarChartBase : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	TArray<FText> Categories;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FLBBarChartStyle ChartStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart",
		meta = (MustImplement = "/Script/LBCharts.LBMultiSeriesLineTooltip"))
	TSubclassOf<UUserWidget> TooltipWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Bar Charts")
	void SetChartStyle(const FLBBarChartStyle& InStyle);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Bar Charts")
	void SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ApplyChartData() {}
	TSharedPtr<SLBBarChart> SlateChart;
};

UCLASS(meta = (DisplayName = "LB Bar Chart"))
class LBCHARTS_API ULBBarChart : public ULBBarChartBase
{
	GENERATED_BODY()

public:
	ULBBarChart(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	ELBBarOrientation Orientation = ELBBarOrientation::Vertical;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (TitleProperty = "Name"))
	TArray<FLBBarSeries> Series;

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Bar Charts")
	void SetChartData(const TArray<FText>& InCategories, const TArray<FLBBarSeries>& InSeries);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Bar Charts")
	void SetOrientation(ELBBarOrientation InOrientation);

protected:
	virtual void ApplyChartData() override;
};
