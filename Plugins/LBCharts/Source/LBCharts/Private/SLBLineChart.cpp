#include "SLBLineChart.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "LBChartAxis.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateResourceHandle.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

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

void DrawHoverTooltip(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
	FVector2D Cursor, const FLBLineChartPoint& Point, const FSlateFontInfo& Font,
	const FSlateFontMeasure& FontMeasure, double TextHeight, const FLinearColor& Tint)
{
	const FString Label = Point.Label.ToString().Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
	const FString Value = FString::Printf(TEXT("%.7g"), static_cast<double>(Point.Value));
	const double LabelWidth = Label.IsEmpty() ? 0.0 : FontMeasure.Measure(FStringView(Label), Font).X;
	const double ValueWidth = FontMeasure.Measure(FStringView(Value), Font).X;
	const FVector2D Size = Geometry.GetLocalSize();
	constexpr double Padding = 8.0;
	constexpr double Offset = 14.0;
	const double LineGap = Label.IsEmpty() ? 0.0 : TextHeight + 3.0;
	const FVector2D BoxSize(FMath::Min(Size.X, FMath::Max(LabelWidth, ValueWidth) + Padding * 2.0),
		LineGap + TextHeight + Padding * 2.0);
	if (BoxSize.Y > Size.Y)
	{
		return;
	}

	const auto Place = [&](double Pointer, double Extent, double Available)
	{
		const double After = Pointer + Offset;
		return FMath::Clamp(After + Extent <= Available ? After : Pointer - Offset - Extent, 0.0, Available - Extent);
	};
	const FVector2D BoxPosition(Place(Cursor.X, BoxSize.X, Size.X), Place(Cursor.Y, BoxSize.Y, Size.Y));
	const FPaintGeometry BoxGeometry = Geometry.ToPaintGeometry(FVector2f(BoxSize),
		FSlateLayoutTransform(FVector2f(BoxPosition)));
	static const FSlateRoundedBoxBrush TooltipBrush(FLinearColor::White, 5.0f);
	FSlateDrawElement::MakeBox(Elements, Layer, BoxGeometry, &TooltipBrush, ESlateDrawEffect::None,
		FLinearColor(FColor(28, 38, 55, 245)) * Tint);

	const auto DrawText = [&](const FString& Text, double Y)
	{
		const FVector2f LineSize(BoxSize.X - Padding * 2.0, TextHeight);
		const FVector2f LinePosition(BoxPosition + FVector2D(Padding, Padding + Y));
		const FPaintGeometry TextGeometry = Geometry.ToPaintGeometry(LineSize, FSlateLayoutTransform(LinePosition));
		Elements.PushClip(FSlateClippingZone(TextGeometry));
		FSlateDrawElement::MakeText(Elements, Layer + 1, TextGeometry, Text, Font, ESlateDrawEffect::None, Tint);
		Elements.PopClip();
	};
	if (!Label.IsEmpty())
	{
		DrawText(Label, 0.0);
	}
	DrawText(Value, LineGap);
}
}

void SLBLineChart::Construct(const FArguments& InArgs)
{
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
	if (!ChartStyle.bEnableHover)
	{
		HoverScreenPosition.Reset();
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SLBLineChart::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(640.0, 360.0);
}

FReply SLBLineChart::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (ChartStyle.bEnableHover && !MouseEvent.IsTouchEvent())
	{
		const FVector2D Position = MouseEvent.GetScreenSpacePosition();
		if (!HoverScreenPosition.IsSet() || HoverScreenPosition.GetValue() != Position)
		{
			HoverScreenPosition = Position;
			Invalidate(EInvalidateWidgetReason::Paint);
		}
	}
	return FReply::Unhandled();
}

void SLBLineChart::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseLeave(MouseEvent);
	if (HoverScreenPosition.IsSet())
	{
		HoverScreenPosition.Reset();
		Invalidate(EInvalidateWidgetReason::Paint);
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

	if (Size.X < 64.0 || Size.Y < 64.0 || Data.IsEmpty())
	{
		return LayerId;
	}

	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", ChartStyle.LabelFontSize);
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const double TextHeight = FontMeasure->GetMaxCharacterHeight(Font);
	const double Top = FMath::Max(14.0, TextHeight * 0.5 + 4.0);
	const double Bottom = Size.Y - TextHeight - 15.0;
	const double Right = Size.X - 18.0;
	const double Height = Bottom - Top;
	if (Height <= 0.0)
	{
		return LayerId;
	}

	const int32 DesiredIntervals = FMath::Clamp(FMath::FloorToInt32(Height / (TextHeight + 12.0)), 2, 6);
	const LBCharts::FValueAxis YAxis = LBCharts::FValueAxis::Build(MinValue, MaxValue, DesiredIntervals);
	const int32 TickCount = YAxis.GetTickCount();
	struct FTickLabel
	{
		FString Text;
		FVector2D Size;
	};
	TArray<FTickLabel, TInlineAllocator<12>> YLabels;
	double Left = 40.0;
	for (int32 Tick = 0; Tick < TickCount; ++Tick)
	{
		FTickLabel& Label = YLabels.AddDefaulted_GetRef();
		Label.Text = YAxis.FormatTick(Tick);
		Label.Size = FontMeasure->Measure(FStringView(Label.Text), Font);
		Left = FMath::Max(Left, Label.Size.X + 16.0);
	}

	const double Width = Right - Left;
	if (Width < 16.0)
	{
		return LayerId;
	}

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
	const int32 YLabelStride = FMath::Max(1, FMath::CeilToInt32((TextHeight + 3.0) *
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
			const FTickLabel& Label = YLabels[Tick];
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
	if (!HoverScreenPosition.IsSet() || DrawEffects == ESlateDrawEffect::DisabledEffect)
	{
		return LayerId + 5;
	}

	const FVector2D LocalPointer = AllottedGeometry.AbsoluteToLocal(HoverScreenPosition.GetValue());
	const int32 HoverIndex = XAxis.FindNearestIndex(LocalPointer.X);
	if (LocalPointer.Y < Top || LocalPointer.Y > Bottom || HoverIndex == INDEX_NONE || !FMath::IsFinite(Data[HoverIndex].Value))
	{
		return LayerId + 5;
	}

	const FLBLineChartPoint& HoverPoint = Data[HoverIndex];
	const FVector2f Point(XAxis.GetPosition(HoverIndex), GetY(HoverPoint.Value));
	DrawSegment(LayerId + 3, FVector2f(Point.X, Top), FVector2f(Point.X, Bottom), ChartStyle.AxisColor);
	const float Diameter = FMath::Max(9.0f, ChartStyle.MarkerSize + 3.0f);
	DrawMarker(LayerId + 6, Point, Diameter + 4.0f, FLinearColor::White);
	DrawMarker(LayerId + 7, Point, Diameter, ChartStyle.LineColor);
	DrawHoverTooltip(OutDrawElements, LayerId + 8, AllottedGeometry, LocalPointer, HoverPoint, Font,
		*FontMeasure, TextHeight, Tint);
	return LayerId + 9;
}
