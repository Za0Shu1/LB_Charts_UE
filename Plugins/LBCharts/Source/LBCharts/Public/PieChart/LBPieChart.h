#pragma once

#include "Components/Widget.h"
#include "LBPieChart.generated.h"

class SLBPieChart;
class UUserWidget;

UENUM(BlueprintType)
enum class ELBPieLayout : uint8
{
	Proportional,
	RoseArea
};

UENUM(BlueprintType)
enum class ELBPieLabelPosition : uint8
{
	Hidden,
	Inside,
	Outside
};

UENUM(BlueprintType)
enum class ELBPieLegendPosition : uint8
{
	Hidden,
	Top,
	Bottom
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBPieItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart", meta = (ClampMin = "0"))
	float Value = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FLinearColor Color = FLinearColor(FColor(84, 112, 198));
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBPieChartStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	ELBPieLayout Layout = ELBPieLayout::Proportional;

	/** Clockwise from twelve o'clock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	float StartAngle = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "1", ClampMax = "360"))
	float SweepAngle = 360;

	/** Fraction of the fitted radius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float OuterRadiusRatio = 0.90f;

	/** Fraction of the outer radius. Zero creates a solid pie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0", ClampMax = "0.95"))
	float InnerRadiusRatio = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0", ClampMax = "45"))
	float GapAngle = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0", ClampMax = "40"))
	float CornerRadius = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0", ClampMax = "8"))
	float BorderWidth = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FLinearColor BorderColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels")
	ELBPieLabelPosition LabelPosition = ELBPieLabelPosition::Outside;

	/** Draw an elbow from the slice to its outside label. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels",
		meta = (EditCondition = "LabelPosition == ELBPieLabelPosition::Outside"))
	bool bShowLabelLines = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels")
	FLinearColor LabelColor = FLinearColor(FColor(70, 81, 105));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels")
	FLinearColor InsideLabelColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels", meta = (ClampMin = "8", ClampMax = "32"))
	int32 LabelFontSize = 11;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Legend")
	ELBPieLegendPosition LegendPosition = ELBPieLegendPosition::Top;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Legend")
	bool bEnableLegendToggle = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bEnableHover = true;

	/** Color contrast between the hovered slice and the other slices. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction",
		meta = (ClampMin = "0", ClampMax = "1", EditCondition = "bEnableHover"))
	float HoverHighlightStrength = 0.40f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bShowCenterLabelOnHover = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chart")
	FLinearColor BackgroundColor = FLinearColor::White;
};

UCLASS(meta = (DisplayName = "LB Pie Chart"))
class LBCHARTS_API ULBPieChart : public UWidget
{
	GENERATED_BODY()

public:
	ULBPieChart(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (TitleProperty = "Name"))
	TArray<FLBPieItem> Data;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FLBPieChartStyle ChartStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (MustImplement = "/Script/LBCharts.LBPieTooltip"))
	TSubclassOf<UUserWidget> TooltipWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Pie Charts")
	void SetChartData(const TArray<FLBPieItem>& InData);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Pie Charts")
	void SetChartStyle(const FLBPieChartStyle& InStyle);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Pie Charts")
	void SetTooltipWidgetClass(TSubclassOf<UUserWidget> InClass);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SLBPieChart> SlateChart;
};
