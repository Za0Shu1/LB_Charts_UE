#include "LBTooltipOverlay.h"

#include "Blueprint/UserWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Types/PaintArgs.h"

#include <charconv>

namespace LBCharts
{
namespace
{
FString OneLine(const FText& Text)
{
	return Text.ToString().Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
}

FString FormatValue(float Value)
{
	// 保留能还原原始 float 的最短表示。
	char Buffer[32];
	const auto Result = std::to_chars(Buffer, Buffer + sizeof(Buffer) - 1, Value, std::chars_format::general);
	*Result.ptr = '\0';
	return ANSI_TO_TCHAR(Buffer);
}
}

void STooltipHost::Construct(const FArguments& Args)
{
	RequestedClass = Args._WidgetClass;
	SetVisibility(EVisibility::HitTestInvisible);
	SetClipping(EWidgetClipping::ClipToBounds);
}

UUserWidget* STooltipHost::GetCustomWidget() const
{
	return CustomWidget.Get();
}

void STooltipHost::SetCustomWidget(UUserWidget* Widget)
{
	ChildSlot.AttachWidget(Widget->TakeWidget());
	CustomWidget = Widget;
}

void STooltipHost::SetContent(const FText& Title, TArrayView<const FTooltipRow> Rows, int32 FontSize)
{
	TitleText = OneLine(Title);
	Lines.Reset(Rows.Num());
	for (const FTooltipRow& Row : Rows)
	{
		Lines.Add({OneLine(Row.Name), FormatValue(Row.Value), Row.Color});
	}
	Font = FCoreStyle::GetDefaultFontStyle("Regular", FontSize);
	Invalidate(EInvalidateWidgetReason::Paint);
}

void STooltipHost::SetScreenPosition(FVector2D Position)
{
	if (ScreenPosition != Position)
	{
		ScreenPosition = Position;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

FGeometry STooltipHost::Place(const FPaintArgs& Args, const FGeometry& Geometry, FVector2D TooltipSize) const
{
	const FVector2D Size = Geometry.GetLocalSize();
	const FVector2D WindowOffset = Args.GetWindowToDesktopTransform();
	const FVector2D Pointer = Geometry.AbsoluteToLocal(ScreenPosition - WindowOffset);
	const double Scale = FMath::Min3(1.0, Size.X / TooltipSize.X, Size.Y / TooltipSize.Y);
	const auto PositionAxis = [Scale](double CursorAxis, double Extent, double Available)
	{
		constexpr double Offset = 14.0;
		const double Room = FMath::Max(0.0, Available - Extent * Scale);
		const double After = CursorAxis + Offset;
		return FMath::Clamp(After <= Room ? After : CursorAxis - Offset - Extent * Scale, 0.0, Room);
	};
	const FVector2D Position(PositionAxis(Pointer.X, TooltipSize.X, Size.X), PositionAxis(Pointer.Y, TooltipSize.Y, Size.Y));
	return Geometry.MakeChild(FVector2f(TooltipSize), FSlateLayoutTransform(Scale, FVector2f(Position)));
}

int32 STooltipHost::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2D Size = Geometry.GetLocalSize();
	if (Size.X <= 0.0 || Size.Y <= 0.0)
	{
		return Layer;
	}
	if (CustomWidget.IsValid())
	{
		const TSharedRef<SWidget>& Content = ChildSlot.GetWidget();
		const FVector2D ContentSize = Content->GetDesiredSize();
		if (!Content->GetVisibility().IsVisible() || ContentSize.X <= 0.0 || ContentSize.Y <= 0.0)
		{
			return Layer;
		}
		return Content->Paint(Args.WithNewParent(this), Place(Args, Geometry, ContentSize), CullingRect,
			Elements, Layer + 1, Style, ShouldBeEnabled(bParentEnabled));
	}
	if (Lines.IsEmpty())
	{
		return Layer;
	}

	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const double TextHeight = Measure->GetMaxCharacterHeight(Font);
	const auto TextWidth = [&](const FString& Text) { return static_cast<double>(Measure->Measure(FStringView(Text), Font).X); };
	constexpr double Padding = 8.0;
	constexpr double GlyphSlack = 2.0;
	constexpr double Swatch = 8.0;
	constexpr double SwatchSpace = Swatch + 6.0;
	constexpr double ColumnGap = 12.0;
	const double RowHeight = TextHeight + 3.0;
	double MinContentWidth = 0.0;
	double NaturalWidth = TextWidth(TitleText);
	for (const FLine& Line : Lines)
	{
		const double Prefix = Line.Color ? SwatchSpace : 0.0;
		const double ValueWidth = TextWidth(Line.Value);
		MinContentWidth = FMath::Max(MinContentWidth, Prefix + ValueWidth);
		NaturalWidth = FMath::Max(NaturalWidth, Prefix + ValueWidth + (Line.Name.IsEmpty() ? 0.0 : TextWidth(Line.Name) + ColumnGap));
	}
	const double Inset = 2.0 * Padding + GlyphSlack;
	const bool bHasTitle = !TitleText.IsEmpty();
	const double RowsHeight = RowHeight * (Lines.Num() + (bHasTitle ? 1 : 0)) - 3.0;
	const FVector2D BoxSize(FMath::Max(MinContentWidth + Inset, FMath::Min(Size.X, NaturalWidth + Inset)),
		RowsHeight + Inset);
	const FGeometry Box = Place(Args, Geometry, BoxSize);
	static const FSlateRoundedBoxBrush Background(FLinearColor::White, 5.0f);
	FSlateDrawElement::MakeBox(Elements, Layer, Box.ToPaintGeometry(), &Background, ESlateDrawEffect::None,
		FLinearColor(FColor(28, 38, 55, 245)));

	const auto DrawText = [&](const FString& Text, double X, double Y, double Space, bool bClip)
	{
		if (Text.IsEmpty() || Space <= 0.0)
		{
			return;
		}
		if (bClip && TextWidth(Text) > Space)
		{
			Elements.PushClip(FSlateClippingZone(Box.ToPaintGeometry(FVector2f(Space, BoxSize.Y),
				FSlateLayoutTransform(FVector2f(X, 0.0)))));
		}
		const FPaintGeometry LineGeometry = Box.ToPaintGeometry(FVector2f(Space + GlyphSlack, TextHeight + GlyphSlack),
			FSlateLayoutTransform(FVector2f(X, Y)));
		FSlateDrawElement::MakeText(Elements, Layer + 1, LineGeometry, Text, Font, ESlateDrawEffect::None, FLinearColor::White);
		if (bClip && TextWidth(Text) > Space)
		{
			Elements.PopClip();
		}
	};
	double Y = Padding;
	if (bHasTitle)
	{
		DrawText(TitleText, Padding, Y, BoxSize.X - 2.0 * Padding, true);
		Y += RowHeight;
	}
	for (const FLine& Line : Lines)
	{
		const double NameX = Padding + (Line.Color ? SwatchSpace : 0.0);
		if (Line.Color)
		{
			FSlateDrawElement::MakeBox(Elements, Layer + 1, Box.ToPaintGeometry(FVector2f(Swatch, Swatch),
				FSlateLayoutTransform(FVector2f(Padding, Y + (TextHeight - Swatch) * 0.5))), &Background,
				ESlateDrawEffect::None, *Line.Color);
		}
		const double ValueWidth = TextWidth(Line.Value);
		const double ValueX = Line.Color ? BoxSize.X - Padding - GlyphSlack - ValueWidth : NameX;
		DrawText(Line.Name, NameX, Y, ValueX - NameX - ColumnGap, true);
		DrawText(Line.Value, ValueX, Y, ValueWidth, false);
		Y += RowHeight;
	}
	return Layer + 1;
}

FTooltipOverlay::~FTooltipOverlay()
{
	Clear();
}

void FTooltipOverlay::Clear()
{
	const TSharedPtr<STooltipHost> OldHost = MoveTemp(Host);
	UGameViewportClient* OldViewport = Viewport.Get();
	Viewport.Reset();
	if (OldHost && OldViewport)
	{
		OldViewport->RemoveViewportWidgetContent(OldHost.ToSharedRef());
	}
}

TSharedPtr<STooltipHost> FTooltipOverlay::Show(const UWidget* Owner, UClass* WidgetClass, const UClass* Interface,
	FVector2D Position, bool& bCreated)
{
	bCreated = false;
	if (Host && Host->GetRequestedClass() != WidgetClass)
	{
		Clear();
	}
	if (Host)
	{
		Host->SetScreenPosition(Position);
		return Host;
	}

	UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	UGameViewportClient* GameViewport = World ? World->GetGameViewport() : nullptr;
	if (!GameViewport || !GameViewport->GetGameViewportWidget())
	{
		return nullptr;
	}
	const TSharedRef<STooltipHost> NewHost = SNew(STooltipHost).WidgetClass(WidgetClass);
	NewHost->SetScreenPosition(Position);
	Host = NewHost;
	Viewport = GameViewport;
	GameViewport->AddViewportWidgetContent(NewHost, MAX_int32);
	if (WidgetClass && !WidgetClass->HasAnyClassFlags(CLASS_Abstract) && WidgetClass->ImplementsInterface(Interface))
	{
		APlayerController* Player = Owner->GetOwningPlayer();
		UUserWidget* Widget = Player ? CreateWidget<UUserWidget>(Player, WidgetClass) : CreateWidget<UUserWidget>(World, WidgetClass);
		if (Widget)
		{
			NewHost->SetCustomWidget(Widget);
		}
	}
	// Widget 构造可能触发蓝图，导致图表关闭或更换提示。
	bCreated = Host == NewHost;
	return bCreated ? Host : nullptr;
}
}
