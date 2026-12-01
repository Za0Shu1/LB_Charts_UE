#pragma once

#include "BarChart/LBBarChart.h"
#include "LBLineBarChart.generated.h"

UENUM(BlueprintType)
enum class ELBComboSeriesKind : uint8
{
	Bar,
	Line
};

UENUM(BlueprintType)
enum class ELBComboValueAxis : uint8
{
	Left,
	Right
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBComboSeries
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	FLBBarSeries Data;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	ELBComboSeriesKind Kind = ELBComboSeriesKind::Bar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Series")
	ELBComboValueAxis Axis = ELBComboValueAxis::Left;
};

UCLASS(meta = (DisplayName = "LB Line & Bar Chart"))
class LBCHARTS_API ULBLineBarChart : public ULBBarChartBase
{
	GENERATED_BODY()

public:
	ULBLineBarChart(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	TArray<FLBComboSeries> Series;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FText LeftAxisUnit;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chart")
	FText RightAxisUnit;

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Bar Charts")
	void SetChartData(const TArray<FText>& InCategories, const TArray<FLBComboSeries>& InSeries);

	UFUNCTION(BlueprintCallable, Category = "LB Charts|Bar Charts")
	void SetAxisUnits(FText InLeftUnit, FText InRightUnit);

protected:
	virtual void ApplyChartData() override;
};
