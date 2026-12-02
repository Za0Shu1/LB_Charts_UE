#pragma once

#include "Components/Widget.h"
#include "LBItemChartStyle.h"
#include "LBRadarChart.generated.h"

class SLBRadarChart;

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBRadarIndicator
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
	float Min = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
	float Max = 100.0f;
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBRadarSeries
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
	FText Name;

	/** Values in the same order as Indicators. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
	TArray<float> Values;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
	FLinearColor Color = FLinearColor(FColor(84, 112, 198));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0", ClampMax = "1"))
	float FillOpacity = 0.17f;
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBRadarChartStyle : public FLBItemChartStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "1", ClampMax = "12"))
	int32 SplitCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
	FLinearColor GridColor = FLinearColor(FColor(175, 187, 207));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "1", ClampMax = "8"))
	float LineWidth = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0", ClampMax = "14"))
	float MarkerSize = 5.0f;
};

UCLASS(meta = (DisplayName = "LB Radar Chart"))
class LBCHARTS_API ULBRadarChart : public UWidget
{
	GENERATED_BODY()

public:
	ULBRadarChart(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (TitleProperty = "Name"))
	TArray<FLBRadarIndicator> Indicators;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (TitleProperty = "Name"))
	TArray<FLBRadarSeries> Series;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FLBRadarChartStyle ChartStyle;

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Radar")
	void SetChartData(const TArray<FLBRadarIndicator>& InIndicators, const TArray<FLBRadarSeries>& InSeries);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Radar")
	void SetChartStyle(const FLBRadarChartStyle& InStyle);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SLBRadarChart> Chart;
};
