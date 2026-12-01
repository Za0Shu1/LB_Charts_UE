#include "LBChartPath.h"

#include "Rendering/SlateResourceHandle.h"

namespace LBCharts
{
namespace
{
double SmoothTangent(double A, double B)
{
	return A * B <= 0.0 ? 0.0 : 2.0 * A * B / (A + B);
}

// Leave each strip inside its own bounds, including at translucent shared edges.
constexpr float EdgePixels = 0.9f;

FLinearColor EdgeColor(FLinearColor Inside, const TOptional<FLinearColor>& Outside)
{
	if (!Outside)
	{
		return Inside.CopyWithNewOpacity(0.0f);
	}
	const float AlphaSum = Inside.A + Outside->A;
	const float Blend = AlphaSum > 0.0f ? Outside->A / AlphaSum : 0.5f;
	return FMath::Lerp(Inside, *Outside, Blend).CopyWithNewOpacity(AlphaSum * 0.5f);
}

struct FEndRamp
{
	FVector2f Origin;
	FVector2f Side;
	float Width;
	float HalfFade;
	int32 Columns;

	float Distance(const FVector2f& Point, const FSlateRenderTransform& Transform) const
	{
		return FMath::Abs(FVector2f::CrossProduct(Side, FVector2f(TransformVector(Transform, Point - Origin))));
	}
};

FVector2f Midpoint(const FAreaColumn& Column)
{
	return (Column.Upper + Column.Lower) * 0.5f;
}

FEndRamp MakeEndRamp(TArray<FAreaColumn>& Columns, int32 Direction, const FSlateRenderTransform& Transform)
{
	const int32 Start = Direction > 0 ? 0 : Columns.Num() - 1;
	const FAreaColumn& Edge = Columns[Start];
	const FVector2f Across = FVector2f(TransformVector(Transform, Edge.Lower - Edge.Upper));
	const FAreaColumn& Next = Columns[Start + Direction];
	// Fully rounded caps can end in a point. Use the next radial column to find the side.
	const FVector2f Side = Across.IsNearlyZero() ? FVector2f(TransformVector(Transform, Next.Lower - Next.Upper)) : Across;
	FEndRamp Ramp{Midpoint(Edge), Side.GetSafeNormal(), EdgePixels,
		EdgePixels * 0.5f / FMath::Max(Across.Size(), EdgePixels), 0};
	float PreviousDistance = 0.0f;
	// Corner sampling may place several columns within one pixel. Keep them and add a
	// fully covered column at the end of the transition, without replacing the curve.
	for (int32 Step = 1; Step <= (Columns.Num() - 1) / 2; ++Step)
	{
		const int32 Index = Start + Step * Direction;
		const FAreaColumn& Sample = Columns[Index];
		const float Distance = Ramp.Distance(Midpoint(Sample), Transform);
		Ramp.Columns = Step;
		if (Distance >= EdgePixels)
		{
			const float T = (EdgePixels - PreviousDistance) / (Distance - PreviousDistance);
			const FAreaColumn& Previous = Columns[Index - Direction];
			Columns.Insert(FAreaColumn{FMath::Lerp(Previous.Upper, Sample.Upper, T),
				FMath::Lerp(Previous.Lower, Sample.Lower, T)}, Direction > 0 ? Index : Index + 1);
			return Ramp;
		}
		PreviousDistance = Distance;
	}
	Ramp.Width = FMath::Max(PreviousDistance, UE_KINDA_SMALL_NUMBER);
	Ramp.Columns = FMath::Max(1, Ramp.Columns);
	return Ramp;
}
}

double SampleSmoothSegment(TOptional<double> Previous, double Start, double End, TOptional<double> Next, double T)
{
	const double Delta = End - Start;
	const double StartTangent = Previous ? SmoothTangent(Start - *Previous, Delta) : Delta;
	const double EndTangent = Next ? SmoothTangent(Delta, *Next - End) : Delta;
	return FMath::Clamp(FMath::CubicInterp(Start, StartTangent, End, EndTangent, T),
		FMath::Min(Start, End), FMath::Max(Start, End));
}

void MakeSmoothPath(TArrayView<const FVector2f> Points, TArray<FVector2f>& OutPath)
{
	OutPath.Reset();
	OutPath.Add(Points[0]);
	for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
	{
		const FVector2f Start = Points[Index];
		const FVector2f End = Points[Index + 1];
		const TOptional<double> Previous = Index == 0 ? TOptional<double>() : TOptional<double>(Points[Index - 1].Y);
		const TOptional<double> Next = Index + 2 == Points.Num() ? TOptional<double>() : TOptional<double>(Points[Index + 2].Y);
		const int32 Steps = FMath::Clamp(FMath::CeilToInt32((End - Start).Size() / 6.0f), 4, 32);
		for (int32 Sample = 1; Sample < Steps; ++Sample)
		{
			const double T = static_cast<double>(Sample) / Steps;
			OutPath.Emplace(FMath::Lerp(Start.X, End.X, static_cast<float>(T)),
				SampleSmoothSegment(Previous, Start.Y, End.Y, Next, T));
		}
		OutPath.Add(End);
	}
}

FLinearColor FAreaGradient::Sample(float Y) const
{
	if (TopY < BottomY && TopColor != BottomColor)
	{
		return FMath::Lerp(TopColor, BottomColor, FMath::Clamp((Y - TopY) / (BottomY - TopY), 0.0f, 1.0f));
	}
	return TopColor;
}

void DrawAreaStrip(FSlateWindowElementList& Elements, int32 Layer, const FSlateRenderTransform& Transform,
	TArrayView<const FAreaColumn> Columns, const FAreaGradient& Fill, ESlateDrawEffect Effects,
	const FAreaStripEnd& StartEdge, const FAreaStripEnd& EndEdge)
{
	if (Columns.Num() < 2)
	{
		return;
	}
	TArray<FAreaColumn> Softened;
	FEndRamp StartRamp{};
	FEndRamp EndRamp{};
	if (StartEdge.bSoften || EndEdge.bSoften)
	{
		Softened.Reserve(Columns.Num() + 2);
		Softened.Append(Columns.GetData(), Columns.Num());
		if (StartEdge.bSoften)
		{
			StartRamp = MakeEndRamp(Softened, 1, Transform);
		}
		if (EndEdge.bSoften)
		{
			EndRamp = MakeEndRamp(Softened, -1, Transform);
		}
		Columns = Softened;
	}

	TArray<float, TInlineAllocator<8>> ExtraRows;
	const auto AddSharedRows = [&](const FAreaStripEnd& Edge, const FEndRamp& Ramp)
	{
		if (Edge.SharedRange)
		{
			for (float Limit : {Edge.SharedRange->X, Edge.SharedRange->Y})
			{
				// Resolve the small transition at a T junction between different rose radii.
				for (float Row : {Limit - Ramp.HalfFade, Limit + Ramp.HalfFade})
				{
					if (Row > 0.0f && Row < 1.0f)
					{
						ExtraRows.Add(Row);
					}
				}
			}
		}
	};
	AddSharedRows(StartEdge, StartRamp);
	AddSharedRows(EndEdge, EndRamp);

	// An edge and an inset vertex on each side, batched below the 16-bit index limit.
	const int32 RowCount = 4 + ExtraRows.Num();
	const int32 SegmentsPerBatch = 65536 / RowCount - 1;
	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	for (int32 Start = 0; Start < Columns.Num() - 1;)
	{
		const int32 Count = FMath::Min(SegmentsPerBatch, Columns.Num() - 1 - Start);
		Vertices.Reset((Count + 1) * RowCount);
		Indices.Reset(Count * (RowCount - 1) * 6);
		for (int32 Index = Start; Index <= Start + Count; ++Index)
		{
			const FAreaColumn& Column = Columns[Index];
			const FAreaColumn& Previous = Columns[FMath::Max(0, Index - 1)];
			const FAreaColumn& Next = Columns[FMath::Min(Columns.Num() - 1, Index + 1)];
			const bool bStartRamp = Index < StartRamp.Columns;
			const bool bEndRamp = Columns.Num() - Index - 1 < EndRamp.Columns;
			const FEndRamp& Ramp = bStartRamp ? StartRamp : EndRamp;
			const FAreaStripEnd& End = bStartRamp ? StartEdge : EndEdge;
			const float EndInfluence = (bStartRamp || bEndRamp)
				? 1.0f - FMath::Clamp(Ramp.Distance(Midpoint(Column), Transform) / Ramp.Width, 0.0f, 1.0f) : 0.0f;
			const FVector2f Across = FVector2f(TransformVector(Transform, Column.Lower - Column.Upper));
			const auto InsetRatio = [&](FVector2f Direction)
			{
				const FVector2f Tangent = FVector2f(TransformVector(Transform, Direction)).GetSafeNormal();
				// A solid pie collapses its inside edge to one point, which needs full coverage.
				if (Tangent.IsNearlyZero())
				{
					return 0.0f;
				}
				const float Width = FMath::Abs(FVector2f::CrossProduct(Tangent, Across));
				return FMath::Min(0.5f, EdgePixels / FMath::Max(Width, UE_KINDA_SMALL_NUMBER));
			};
			const float UpperRatio = InsetRatio(Next.Upper - Previous.Upper);
			const float LowerRatio = InsetRatio(Next.Lower - Previous.Lower);
			TArray<float, TInlineAllocator<12>> Rows{0.0f, UpperRatio, 1.0f - LowerRatio, 1.0f};
			if (!ExtraRows.IsEmpty())
			{
				Rows.Append(ExtraRows);
				Rows.Sort();
			}
			for (float Row : Rows)
			{
				const FVector2f Point = FMath::Lerp(Column.Upper, Column.Lower, Row);
				FLinearColor Color = Fill.Sample(Point.Y);
				if (EndInfluence > 0.0f)
				{
					const FLinearColor Mixed = EdgeColor(Color, End.Adjacent);
					float Shared = 1.0f;
					if (End.SharedRange)
					{
						const float Distance = FMath::Min(Row - End.SharedRange->X, End.SharedRange->Y - Row);
						Shared = FMath::Clamp(0.5f + Distance / (2.0f * Ramp.HalfFade), 0.0f, 1.0f);
					}
					Color = FMath::Lerp(Color, Mixed.CopyWithNewOpacity(Mixed.A * Shared), EndInfluence);
				}
				if (Row < UpperRatio)
				{
					Color = FMath::Lerp(EdgeColor(Color, Column.Above), Color, Row / UpperRatio);
				}
				else if (Row > 1.0f - LowerRatio)
				{
					Color = FMath::Lerp(EdgeColor(Color, Column.Below), Color, (1.0f - Row) / LowerRatio);
				}
				Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
					Transform, Point, FVector4f(0, 0, 1, 1), FVector2f::ZeroVector,
					Color.ToFColor(true)));
			}
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			for (int32 Band = 0; Band < RowCount - 1; ++Band)
			{
				const SlateIndex Base = static_cast<SlateIndex>(Index * RowCount + Band);
				const SlateIndex Next = static_cast<SlateIndex>(Base + RowCount);
				Indices.Append({Base, SlateIndex(Base + 1), Next, Next, SlateIndex(Base + 1), SlateIndex(Next + 1)});
			}
		}
		FSlateDrawElement::MakeCustomVerts(Elements, Layer, FSlateResourceHandle(), Vertices, Indices,
			nullptr, 0, 0, Effects);
		Start += Count;
	}
}
}
