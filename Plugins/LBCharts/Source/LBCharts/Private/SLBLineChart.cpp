#include "SLBLineChart.h"

#include "Blueprint/UserWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "LBChartAxis.h"
#include "LBChartTooltip.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateResourceHandle.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Types/PaintArgs.h"
#include "Widgets/SCompoundWidget.h"

#include <charconv>

namespace
{
double SmoothTangent(double PreviousDelta, double NextDelta)
{
	if (PreviousDelta * NextDelta <= 0.0)
	{
		return 0.0;
	}
	return 2.0 * PreviousDelta * NextDelta / (PreviousDelta + NextDelta);
}

void MakeSmoothPath(const TArray<FVector2f>& Points, TArray<FVector2f>& OutPath)
{
	OutPath.Add(Points[0]);
	for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
	{
		const FVector2f Start = Points[Index];
		const FVector2f End = Points[Index + 1];
		const double Delta = End.Y - Start.Y;
		// Categories have equal X spacing, so the Y deltas are the slopes in segment coordinates.
		const double StartTangent = Index == 0 ? Delta : SmoothTangent(Start.Y - Points[Index - 1].Y, Delta);
		const double EndTangent = Index + 2 == Points.Num() ? Delta : SmoothTangent(Delta, Points[Index + 2].Y - End.Y);
		const int32 Steps = FMath::Clamp(FMath::CeilToInt32((End - Start).Size() / 6.0f), 4, 32);

		for (int32 Sample = 1; Sample < Steps; ++Sample)
		{
			const double T = static_cast<double>(Sample) / Steps;
			OutPath.Emplace(
				FMath::Lerp(Start.X, End.X, static_cast<float>(T)),
				FMath::CubicInterp<double>(Start.Y, StartTangent, End.Y, EndTangent, T));
		}
		OutPath.Add(End);
	}
}

void DrawAreaFill(FSlateWindowElementList& Elements, int32 Layer, const FSlateRenderTransform& Transform,
	const TArray<FVector2f>& Path, float BaselineY, FColor Color, ESlateDrawEffect DrawEffects)
{
	// A segment can add four vertices when it crosses the baseline. Keep each batch within 16-bit indices.
	constexpr int32 SegmentsPerBatch = 16000;
	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	const auto AddColumn = [&](FVector2f Point)
	{
		Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
			Transform, Point, FVector4f(0, 0, 1, 1), FVector2f::ZeroVector, Color));
		Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
			Transform, FVector2f(Point.X, BaselineY), FVector4f(0, 0, 1, 1), FVector2f::ZeroVector, Color));
	};
	const auto ExtendStrip = [&](FVector2f Point)
	{
		const SlateIndex Base = static_cast<SlateIndex>(Vertices.Num() - 2);
		AddColumn(Point);
		Indices.Add(Base);
		Indices.Add(Base + 1);
		Indices.Add(Base + 2);
		Indices.Add(Base + 2);
		Indices.Add(Base + 1);
		Indices.Add(Base + 3);
	};
	for (int32 Start = 0; Start < Path.Num() - 1;)
	{
		const int32 Count = FMath::Min(SegmentsPerBatch, Path.Num() - 1 - Start);
		Vertices.Reset((Count + 1) * 2);
		Indices.Reset(Count * 6);
		AddColumn(Path[Start]);
		for (int32 Index = Start; Index < Start + Count; ++Index)
		{
			const FVector2f A = Path[Index];
			const FVector2f B = Path[Index + 1];
			if ((A.Y < BaselineY && B.Y > BaselineY) || (A.Y > BaselineY && B.Y < BaselineY))
			{
				// Insert the intersection so adjoining triangles meet at zero without overlapping.
				const float Alpha = (BaselineY - A.Y) / (B.Y - A.Y);
				ExtendStrip(FVector2f(FMath::Lerp(A.X, B.X, Alpha), BaselineY));
			}
			ExtendStrip(B);
		}
		FSlateDrawElement::MakeCustomVerts(Elements, Layer, FSlateResourceHandle(), Vertices, Indices,
			nullptr, 0, 0, DrawEffects);
		Start += Count;
	}
}

struct FTickLabel
{
	FString Text;
	FVector2D Size;
};

struct FChartPlot
{
	LBCharts::FValueAxis YAxis;
	TArray<FTickLabel, TInlineAllocator<12>> YLabels;
	double Left = 40.0;
	double Top;
	double Right;
	double Bottom;
	double TextHeight;
};

TOptional<FChartPlot> MakeChartPlot(FVector2D Size, float MinValue, float MaxValue,
	const FSlateFontInfo& Font, const FSlateFontMeasure& FontMeasure)
{
	if (Size.X < 64.0 || Size.Y < 64.0)
	{
		return {};
	}

	const double TextHeight = FontMeasure.GetMaxCharacterHeight(Font);
	const double Top = FMath::Max(14.0, TextHeight * 0.5 + 4.0);
	const double Bottom = Size.Y - TextHeight - 15.0;
	const double Height = Bottom - Top;
	if (Height <= 0.0)
	{
		return {};
	}

	const int32 DesiredIntervals = FMath::Clamp(FMath::FloorToInt32(Height / (TextHeight + 12.0)), 2, 6);
	FChartPlot Plot{LBCharts::FValueAxis::Build(MinValue, MaxValue, DesiredIntervals), {},
		40.0, Top, Size.X - 18.0, Bottom, TextHeight};
	for (int32 Tick = 0; Tick < Plot.YAxis.GetTickCount(); ++Tick)
	{
		FTickLabel& Label = Plot.YLabels.AddDefaulted_GetRef();
		Label.Text = Plot.YAxis.FormatTick(Tick);
		Label.Size = FontMeasure.Measure(FStringView(Label.Text), Font);
		Plot.Left = FMath::Max(Plot.Left, Label.Size.X + 16.0);
	}

	if (Plot.Right - Plot.Left < 16.0)
	{
		return {};
	}
	return Plot;
}
}

class SLBChartTooltip : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLBChartTooltip) {}
		SLATE_ARGUMENT(UClass*, WidgetClass)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		RequestedWidgetClass = InArgs._WidgetClass;
		SetVisibility(EVisibility::HitTestInvisible);
		SetClipping(EWidgetClipping::ClipToBounds);
	}

	UClass* GetRequestedWidgetClass() const
	{
		return RequestedWidgetClass.Get();
	}

	void SetCustomWidget(UUserWidget* Widget)
	{
		ChildSlot.AttachWidget(Widget->TakeWidget());
		CustomWidget = Widget;
	}

	void SetHoverData(const FLBChartHoverData& HoverData, int32 FontSize)
	{
		if (UUserWidget* Widget = CustomWidget.Get())
		{
			if (!LastHoverData || LastHoverData->Index != HoverData.Index || LastHoverData->Value != HoverData.Value ||
				!LastHoverData->Label.EqualTo(HoverData.Label))
			{
				LastHoverData = HoverData;
				ILBChartTooltip::Execute_UpdateChartTooltip(Widget, HoverData);
			}
			return;
		}

		Label = HoverData.Label.ToString().Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
		// 使用能往返转换为原 float 的最短表示，避免丢失精度或给常见小数附加尾数。
		char Buffer[32];
		const auto Result = std::to_chars(Buffer, Buffer + sizeof(Buffer) - 1, HoverData.Value, std::chars_format::general);
		*Result.ptr = '\0';
		Value = ANSI_TO_TCHAR(Buffer);
		Font = FCoreStyle::GetDefaultFontStyle("Regular", FontSize);
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	void SetScreenPosition(FVector2D InScreenPosition)
	{
		if (ScreenPosition != InScreenPosition)
		{
			ScreenPosition = InScreenPosition;
			Invalidate(EInvalidateWidgetReason::Paint);
		}
	}

private:
	FGeometry PlaceTooltip(const FPaintArgs& Args, const FGeometry& Geometry, FVector2D TooltipSize) const
	{
		const FVector2D Size = Geometry.GetLocalSize();
		const FVector2D WindowOffset = Args.GetWindowToDesktopTransform();
		const FVector2D LocalPointer = Geometry.AbsoluteToLocal(ScreenPosition - WindowOffset);
		const double Scale = FMath::Min3(1.0, Size.X / TooltipSize.X, Size.Y / TooltipSize.Y);
		const auto Place = [Scale](double Pointer, double Extent, double Available)
		{
			constexpr double Offset = 14.0;
			const double Room = FMath::Max(0.0, Available - Extent * Scale);
			const double After = Pointer + Offset;
			return FMath::Clamp(After <= Room ? After : Pointer - Offset - Extent * Scale, 0.0, Room);
		};
		const FVector2D Position(Place(LocalPointer.X, TooltipSize.X, Size.X), Place(LocalPointer.Y, TooltipSize.Y, Size.Y));
		return Geometry.MakeChild(FVector2f(TooltipSize), FSlateLayoutTransform(Scale, FVector2f(Position)));
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D::ZeroVector;
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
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

			return Content->Paint(Args.WithNewParent(this), PlaceTooltip(Args, Geometry, ContentSize), CullingRect,
				Elements, Layer + 1, WidgetStyle, ShouldBeEnabled(bParentEnabled));
		}

		const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const double TextHeight = FontMeasure->GetMaxCharacterHeight(Font);
		const double LabelWidth = Label.IsEmpty() ? 0.0 : FontMeasure->Measure(FStringView(Label), Font).X;
		const double ValueWidth = FontMeasure->Measure(FStringView(Value), Font).X;
		constexpr double Padding = 8.0;
		constexpr double GlyphSlack = 2.0;
		const double ValueY = Label.IsEmpty() ? 0.0 : TextHeight + 3.0;
		const double HorizontalInset = Padding * 2.0 + GlyphSlack;
		const FVector2D BoxSize(
			FMath::Max(ValueWidth + HorizontalInset, FMath::Min(Size.X, LabelWidth + HorizontalInset)),
			ValueY + TextHeight + Padding * 2.0 + GlyphSlack);
		const FGeometry Box = PlaceTooltip(Args, Geometry, BoxSize);
		static const FSlateRoundedBoxBrush TooltipBrush(FLinearColor::White, 5.0f);
		FSlateDrawElement::MakeBox(Elements, Layer, Box.ToPaintGeometry(), &TooltipBrush, ESlateDrawEffect::None,
			FLinearColor(FColor(28, 38, 55, 245)));

		const auto DrawText = [&](const FString& Text, double Y)
		{
			const FPaintGeometry Line = Box.ToPaintGeometry(FVector2f(BoxSize.X - Padding * 2.0, TextHeight + GlyphSlack),
				FSlateLayoutTransform(FVector2f(Padding, Padding + Y)));
			FSlateDrawElement::MakeText(Elements, Layer + 1, Line, Text, Font, ESlateDrawEffect::None, FLinearColor::White);
		};
		if (LabelWidth + HorizontalInset > BoxSize.X)
		{
			// 只有超长标签需要裁切，避免行级裁切在 DPI 缩放时截掉正常字形的边缘。
			const FPaintGeometry LabelClip = Box.ToPaintGeometry(FVector2f(BoxSize.X - Padding, BoxSize.Y),
				FSlateLayoutTransform(FVector2f(Padding * 0.5, 0.0)));
			Elements.PushClip(FSlateClippingZone(LabelClip));
			DrawText(Label, 0.0);
			Elements.PopClip();
		}
		else if (!Label.IsEmpty())
		{
			DrawText(Label, 0.0);
		}
		DrawText(Value, ValueY);
		return Layer + 1;
	}

	TWeakObjectPtr<UClass> RequestedWidgetClass;
	TWeakObjectPtr<UUserWidget> CustomWidget;
	TOptional<FLBChartHoverData> LastHoverData;
	FString Label;
	FString Value;
	FSlateFontInfo Font;
	FVector2D ScreenPosition = FVector2D::ZeroVector;
};

SLBLineChart::~SLBLineChart()
{
	RemoveTooltip();
}

void SLBLineChart::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SLBLineChart::SetData(const TArray<FLBLineChartPoint>& InData)
{
	Data = InData;
	MinValue = 0.0f;
	MaxValue = 0.0f;
	for (const FLBLineChartPoint& Point : Data)
	{
		if (FMath::IsFinite(Point.Value))
		{
			MinValue = FMath::Min(MinValue, Point.Value);
			MaxValue = FMath::Max(MaxValue, Point.Value);
		}
	}
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLBLineChart::SetInterpolation(ELBLineInterpolation InInterpolation)
{
	Interpolation = InInterpolation;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLBLineChart::SetChartStyle(const FLBLineChartStyle& InStyle)
{
	ChartStyle = InStyle;
	ChartStyle.LabelFontSize = FMath::Clamp(ChartStyle.LabelFontSize, 8, 32);
	ChartStyle.LineThickness = FMath::Clamp(ChartStyle.LineThickness, 0.5f, 12.0f);
	ChartStyle.MarkerSize = FMath::Clamp(ChartStyle.MarkerSize, 1.0f, 20.0f);
	RefreshHover();
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SLBLineChart::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(640.0, 360.0);
}

void SLBLineChart::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseEnter(MyGeometry, MouseEvent);
	if (!MouseEvent.IsTouchEvent())
	{
		UpdateHover(MyGeometry, MouseEvent.GetScreenSpacePosition());
	}
}

FReply SLBLineChart::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!MouseEvent.IsTouchEvent())
	{
		UpdateHover(MyGeometry, MouseEvent.GetScreenSpacePosition());
	}
	return FReply::Unhandled();
}

void SLBLineChart::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseLeave(MouseEvent);
	ClearHover();
}

void SLBLineChart::ClearHover()
{
	HoverScreenPosition.Reset();
	SetHoveredIndex(INDEX_NONE);
}

void SLBLineChart::RefreshHover()
{
	if (HoverScreenPosition.IsSet())
	{
		UpdateHover(GetTickSpaceGeometry(), HoverScreenPosition.GetValue(), true);
	}
}

void SLBLineChart::SetHoveredIndex(int32 Index)
{
	if (HoveredIndex != Index)
	{
		HoveredIndex = Index;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	if (Index == INDEX_NONE)
	{
		RemoveTooltip();
	}
}

void SLBLineChart::RemoveTooltip()
{
	const TSharedPtr<SLBChartTooltip> OldTooltip = MoveTemp(Tooltip);
	UGameViewportClient* Viewport = TooltipViewport.Get();
	TooltipViewport.Reset();
	if (OldTooltip && Viewport)
	{
		Viewport->RemoveViewportWidgetContent(OldTooltip.ToSharedRef());
	}
}

void SLBLineChart::UpdateHover(const FGeometry& DesktopGeometry, FVector2D ScreenPosition, bool bRefreshContent)
{
	HoverScreenPosition = ScreenPosition;
	if (!ChartStyle.bEnableHover || !IsEnabled() || Data.IsEmpty())
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}

	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const TOptional<FChartPlot> Plot = MakeChartPlot(DesktopGeometry.GetLocalSize(), MinValue, MaxValue, Font, *FontMeasure);
	if (!Plot)
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}

	// 鼠标事件的几何与指针都使用桌面坐标。绘制几何则以 Slate 窗口为原点。
	const FVector2D Pointer = DesktopGeometry.AbsoluteToLocal(ScreenPosition);
	constexpr double AxisHitSlop = 12.0;
	const LBCharts::FCategoryAxis XAxis(Data.Num(), Plot->Left, Plot->Right);
	int32 Index = INDEX_NONE;
	if (Pointer.Y >= Plot->Top && Pointer.Y <= Plot->Bottom &&
		Pointer.X >= Plot->Left - AxisHitSlop && Pointer.X <= Plot->Right + AxisHitSlop)
	{
		Index = XAxis.FindNearestIndex(FMath::Clamp(Pointer.X, Plot->Left, Plot->Right));
	}
	if (Index == INDEX_NONE || !FMath::IsFinite(Data[Index].Value))
	{
		SetHoveredIndex(INDEX_NONE);
		return;
	}

	const bool bIndexChanged = HoveredIndex != Index;
	SetHoveredIndex(Index);
	const ULBLineChart* Chart = Owner.Get();
	UClass* WidgetClass = Chart ? Chart->TooltipWidgetClass.Get() : nullptr;
	if (Tooltip && Tooltip->GetRequestedWidgetClass() != WidgetClass)
	{
		RemoveTooltip();
	}
	if (!Tooltip)
	{
		UWorld* World = Chart ? Chart->GetWorld() : nullptr;
		UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
		if (!Viewport || !Viewport->GetGameViewportWidget())
		{
			return;
		}

		// 将提示挂到游戏视口，脱离图表及其 UMG 父容器的裁切范围。
		const TSharedRef<SLBChartTooltip> NewTooltip = SNew(SLBChartTooltip).WidgetClass(WidgetClass);
		Tooltip = NewTooltip;
		TooltipViewport = Viewport;
		Viewport->AddViewportWidgetContent(NewTooltip, MAX_int32);
		if (WidgetClass && !WidgetClass->HasAnyClassFlags(CLASS_Abstract) &&
			WidgetClass->ImplementsInterface(ULBChartTooltip::StaticClass()))
		{
			APlayerController* Player = Chart->GetOwningPlayer();
			UUserWidget* Widget = Player
				? CreateWidget<UUserWidget>(Player, WidgetClass)
				: CreateWidget<UUserWidget>(World, WidgetClass);
			if (Widget)
			{
				NewTooltip->SetCustomWidget(Widget);
			}
		}
		// 自定义 Widget 的构造事件可能改变图表配置或关闭提示。
		if (Tooltip != NewTooltip || HoveredIndex != Index)
		{
			return;
		}
		bRefreshContent = true;
	}

	const TSharedPtr<SLBChartTooltip> ActiveTooltip = Tooltip;
	ActiveTooltip->SetScreenPosition(ScreenPosition);
	if (bIndexChanged || bRefreshContent)
	{
		const FLBLineChartPoint& Point = Data[Index];
		ActiveTooltip->SetHoverData({Index, Point.Label, Point.Value}, ChartStyle.LabelFontSize);
	}
}

int32 SLBLineChart::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const FPaintGeometry PaintGeometry = AllottedGeometry.ToPaintGeometry();
	const ESlateDrawEffect DrawEffects = ShouldBeEnabled(bParentEnabled)
		? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();

	FSlateDrawElement::MakeBox(OutDrawElements, LayerId, PaintGeometry,
		FCoreStyle::Get().GetBrush("WhiteBrush"), DrawEffects, ChartStyle.BackgroundColor * Tint);

	if (Data.IsEmpty())
	{
		return LayerId;
	}

	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const TOptional<FChartPlot> Plot = MakeChartPlot(Size, MinValue, MaxValue, Font, *FontMeasure);
	if (!Plot)
	{
		return LayerId;
	}
	const double Left = Plot->Left;
	const double Top = Plot->Top;
	const double Right = Plot->Right;
	const double Bottom = Plot->Bottom;
	const double Height = Bottom - Top;
	const LBCharts::FValueAxis& YAxis = Plot->YAxis;
	const int32 TickCount = YAxis.GetTickCount();

	const auto DrawSegment = [&](int32 Layer, FVector2f Start, FVector2f End, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeLines(OutDrawElements, Layer, PaintGeometry, TArray<FVector2f>{Start, End},
			DrawEffects, Color * Tint, true, 1.0f);
	};
	const auto DrawLabel = [&](const FString& Text, FVector2D Position, FVector2D LabelSize)
	{
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 5,
			AllottedGeometry.ToPaintGeometry(FVector2f(LabelSize), FSlateLayoutTransform(FVector2f(Position))),
			Text, Font, DrawEffects, ChartStyle.LabelColor * Tint);
	};
	const LBCharts::FCategoryAxis XAxis(Data.Num(), Left, Right);
	const auto GetY = [&](double Value)
	{
		return YAxis.Map(Value, Bottom, Top);
	};

	const double ZeroY = GetY(0.0);
	const int32 YLabelStride = FMath::Max(1, FMath::CeilToInt32((Plot->TextHeight + 3.0) *
		(TickCount - 1) / Height));
	for (int32 Tick = 0; Tick < TickCount; ++Tick)
	{
		const double Value = YAxis.GetTickValue(Tick);
		const double Y = GetY(Value);
		if (ChartStyle.bShowGrid && Value != 0.0)
		{
			DrawSegment(LayerId + 2, FVector2f(Left, Y), FVector2f(Right, Y), ChartStyle.GridColor);
		}
		if (Tick % YLabelStride == 0)
		{
			const FTickLabel& Label = Plot->YLabels[Tick];
			DrawLabel(Label.Text, FVector2D(Left - Label.Size.X - 8.0, Y - Label.Size.Y * 0.5), Label.Size);
		}
	}
	DrawSegment(LayerId + 3, FVector2f(Left, ZeroY), FVector2f(Right, ZeroY), ChartStyle.AxisColor);
	DrawSegment(LayerId + 3, FVector2f(Left, Top), FVector2f(Left, Bottom), ChartStyle.AxisColor);

	TArray<FVector2f> Run;
	TArray<FVector2f> SmoothPath;
	const FColor FillColor = (ChartStyle.AreaFillColor * Tint).ToFColor(true);
	const auto DrawRun = [&]()
	{
		if (Run.Num() >= 2)
		{
			const bool bSmooth = Interpolation == ELBLineInterpolation::Smooth && Run.Num() >= 3;
			if (bSmooth)
			{
				SmoothPath.Reset();
				MakeSmoothPath(Run, SmoothPath);
			}
			const TArray<FVector2f>& Path = bSmooth ? SmoothPath : Run;
			if (ChartStyle.bShowAreaFill && FillColor.A > 0)
			{
				DrawAreaFill(OutDrawElements, LayerId + 1, AllottedGeometry.GetAccumulatedRenderTransform(),
					Path, ZeroY, FillColor, DrawEffects);
			}
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 4, PaintGeometry, Path,
				DrawEffects, ChartStyle.LineColor * Tint, true, ChartStyle.LineThickness);
		}
		Run.Reset();
	};

	static const FSlateRoundedBoxBrush MarkerBrush(FLinearColor::White);
	const auto DrawMarker = [&](int32 Layer, FVector2f Point, float Diameter, const FLinearColor& Color)
	{
		const FVector2f MarkerSize(Diameter, Diameter);
		FSlateDrawElement::MakeBox(OutDrawElements, Layer,
			AllottedGeometry.ToPaintGeometry(MarkerSize, FSlateLayoutTransform(Point - MarkerSize * 0.5f)),
			&MarkerBrush, DrawEffects, Color * Tint);
	};
	double LastLabelRight = -8.0;
	for (int32 Index = 0; Index < Data.Num(); ++Index)
	{
		const double X = XAxis.GetPosition(Index);
		const FString Label = Data[Index].Label.ToString();
		if (!Label.IsEmpty() && X >= LastLabelRight)
		{
			const FVector2D LabelSize = FontMeasure->Measure(FStringView(Label), Font);
			const double LabelLeft = FMath::Max(2.0, FMath::Min(X - LabelSize.X * 0.5, Size.X - LabelSize.X - 2.0));
			if (LabelLeft >= LastLabelRight && LabelSize.X <= Size.X - 4.0)
			{
				DrawLabel(Label, FVector2D(LabelLeft, Bottom + 8.0), LabelSize);
				LastLabelRight = LabelLeft + LabelSize.X + 8.0;
			}
		}

		const float Value = Data[Index].Value;
		if (!FMath::IsFinite(Value))
		{
			DrawRun();
			continue;
		}

		const FVector2f Point(X, GetY(Value));
		Run.Add(Point);
		if (ChartStyle.bShowMarkers)
		{
			DrawMarker(LayerId + 5, Point, ChartStyle.MarkerSize, ChartStyle.LineColor);
		}
	}
	DrawRun();
	if (HoveredIndex == INDEX_NONE || DrawEffects == ESlateDrawEffect::DisabledEffect)
	{
		return LayerId + 5;
	}

	const FVector2f Point(XAxis.GetPosition(HoveredIndex), GetY(Data[HoveredIndex].Value));
	DrawSegment(LayerId + 3, FVector2f(Point.X, Top), FVector2f(Point.X, Bottom), ChartStyle.AxisColor);
	const float Diameter = FMath::Max(9.0f, ChartStyle.MarkerSize + 3.0f);
	DrawMarker(LayerId + 6, Point, Diameter + 4.0f, FLinearColor::White);
	DrawMarker(LayerId + 7, Point, Diameter, ChartStyle.LineColor);
	return LayerId + 7;
}
