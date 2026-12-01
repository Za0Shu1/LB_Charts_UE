#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameViewportClient;
class UUserWidget;
class UWidget;

namespace LBCharts
{
struct FTooltipRow
{
	FText Name;
	float Value;
	TOptional<FLinearColor> Color;
};

class STooltipHost : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STooltipHost) : _WidgetClass(nullptr) {}
		SLATE_ARGUMENT(UClass*, WidgetClass)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	UClass* GetRequestedClass() const { return RequestedClass.Get(); }
	UUserWidget* GetCustomWidget() const;
	void SetCustomWidget(UUserWidget* Widget);
	void SetContent(const FText& Title, TArrayView<const FTooltipRow> Rows, int32 FontSize);
	void SetScreenPosition(FVector2D Position);

private:
	struct FLine
	{
		FString Name;
		FString Value;
		TOptional<FLinearColor> Color;
	};

	FGeometry Place(const FPaintArgs& Args, const FGeometry& Viewport, FVector2D TooltipSize) const;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

	TWeakObjectPtr<UClass> RequestedClass;
	TWeakObjectPtr<UUserWidget> CustomWidget;
	FString TitleText;
	TArray<FLine> Lines;
	FSlateFontInfo Font;
	FVector2D ScreenPosition = FVector2D::ZeroVector;
};

class FTooltipOverlay
{
public:
	~FTooltipOverlay();
	TSharedPtr<STooltipHost> Show(const UWidget* Owner, UClass* WidgetClass, const UClass* Interface,
		FVector2D ScreenPosition, bool& bCreated);
	void Clear();

private:
	TSharedPtr<STooltipHost> Host;
	TWeakObjectPtr<UGameViewportClient> Viewport;
};
}
