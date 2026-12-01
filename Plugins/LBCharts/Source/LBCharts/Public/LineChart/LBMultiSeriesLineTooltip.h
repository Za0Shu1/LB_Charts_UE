#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LBMultiSeriesLineTooltip.generated.h"

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBLineSeriesHoverValue
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	int32 SeriesIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	FLinearColor Color = FLinearColor::White;

	/** 数据源中的原始值。 */
	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	float Value = 0.0f;
};

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBMultiSeriesLineHoverData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	int32 CategoryIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	FText Label;

	/** 按系列数组顺序返回，只包含该类目中有有效值的系列。 */
	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	TArray<FLBLineSeriesHoverValue> SeriesValues;
};

UINTERFACE(BlueprintType, Blueprintable)
class LBCHARTS_API ULBMultiSeriesLineTooltip : public UInterface
{
	GENERATED_BODY()
};

class LBCHARTS_API ILBMultiSeriesLineTooltip
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "LB Charts")
	void UpdateMultiSeriesLineTooltip(const FLBMultiSeriesLineHoverData& HoverData);
};
