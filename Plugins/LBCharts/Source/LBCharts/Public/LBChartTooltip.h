#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LBChartTooltip.generated.h"

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBChartHoverData
{
	GENERATED_BODY()

	/** 数据点在图表 Data 数组中的索引，从 0 开始。 */
	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	int32 Index = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	FText Label;

	/** 数据点的原始数值，由提示组件决定如何格式化。 */
	UPROPERTY(BlueprintReadOnly, Category = "LB Charts")
	float Value = 0.0f;
};

UINTERFACE(BlueprintType, Blueprintable)
class LBCHARTS_API ULBChartTooltip : public UInterface
{
	GENERATED_BODY()
};

class LBCHARTS_API ILBChartTooltip
{
	GENERATED_BODY()

public:
	/** 提示首次显示或命中的数据变化时调用。 */
	UFUNCTION(BlueprintNativeEvent, Category = "LB Charts")
	void UpdateChartTooltip(const FLBChartHoverData& HoverData);
};
