#pragma once

#include "Components/Widget.h"
#include "LBItemChartStyle.h"
#include "LBFunnelChart.generated.h"

class SLBFunnelChart;

UENUM(BlueprintType)
enum class ELBFunnelSort : uint8
{
	Descending,
	Ascending,
	InputOrder
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBFunnelStage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel")
	float Value = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel")
	FLinearColor Color = FLinearColor(FColor(84, 112, 198));
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBFunnelChartStyle : public FLBItemChartStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel")
	ELBFunnelSort Sort = ELBFunnelSort::Descending;

	/** Upper value used for the width scale. Zero picks the largest visible stage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel", meta = (ClampMin = "0"))
	float MaxValue = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel", meta = (ClampMin = "0", ClampMax = "1"))
	float MinWidthRatio = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel", meta = (ClampMin = "0.1", ClampMax = "1"))
	float MaxWidthRatio = 0.84f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel", meta = (ClampMin = "0"))
	float Gap = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel")
	bool bShowStageLabels = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Funnel")
	FLinearColor StageLabelColor = FLinearColor::White;
};

UCLASS(meta = (DisplayName = "LB Funnel Chart"))
class LBCHARTS_API ULBFunnelChart : public UWidget
{
	GENERATED_BODY()

public:
	ULBFunnelChart(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart", meta = (TitleProperty = "Name"))
	TArray<FLBFunnelStage> Stages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FLBFunnelChartStyle ChartStyle;

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Funnel")
	void SetChartData(const TArray<FLBFunnelStage>& InStages);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Funnel")
	void SetChartStyle(const FLBFunnelChartStyle& InStyle);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SLBFunnelChart> Chart;
};
