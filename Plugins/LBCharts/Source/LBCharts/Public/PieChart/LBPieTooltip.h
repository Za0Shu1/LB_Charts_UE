#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LBPieTooltip.generated.h"

USTRUCT(BlueprintType)
struct LBCHARTS_API FLBPieHoverData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Pie Chart")
	int32 Index = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Pie Chart")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Pie Chart")
	float Value = 0;

	/** Share of the currently shown total, on a scale from 0 to 100. */
	UPROPERTY(BlueprintReadOnly, Category = "Pie Chart")
	float Percentage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pie Chart")
	FLinearColor Color = FLinearColor::White;
};

UINTERFACE(BlueprintType, Blueprintable)
class LBCHARTS_API ULBPieTooltip : public UInterface
{
	GENERATED_BODY()
};

class LBCHARTS_API ILBPieTooltip
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent, Category = "LB Charts")
	void UpdatePieTooltip(const FLBPieHoverData& HoverData);
};
