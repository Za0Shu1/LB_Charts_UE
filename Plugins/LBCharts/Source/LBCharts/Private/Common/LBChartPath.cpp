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

void DrawAreaStrip(FSlateWindowElementList& Elements, int32 Layer, const FSlateRenderTransform& Transform,
	TArrayView<const FAreaColumn> Columns, const FAreaGradient& Fill, ESlateDrawEffect Effects)
{
	// 每列两个顶点，分批绘制并保留相邻批次的共边。
	constexpr int32 SegmentsPerBatch = 16000;
	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	const FColor SolidColor = Fill.TopColor.ToFColor(true);
	const bool bGradient = Fill.TopY < Fill.BottomY && Fill.TopColor != Fill.BottomColor;
	for (int32 Start = 0; Start < Columns.Num() - 1;)
	{
		const int32 Count = FMath::Min(SegmentsPerBatch, Columns.Num() - 1 - Start);
		Vertices.Reset((Count + 1) * 2);
		Indices.Reset(Count * 6);
		for (const FAreaColumn& Column : Columns.Slice(Start, Count + 1))
		{
			for (FVector2f Point : {Column.Upper, Column.Lower})
			{
				const FColor Color = bGradient
					? FMath::Lerp(Fill.TopColor, Fill.BottomColor,
						FMath::Clamp((Point.Y - Fill.TopY) / (Fill.BottomY - Fill.TopY), 0.0f, 1.0f)).ToFColor(true)
					: SolidColor;
				Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
					Transform, Point, FVector4f(0, 0, 1, 1), FVector2f::ZeroVector, Color));
			}
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const SlateIndex Base = static_cast<SlateIndex>(Index * 2);
			Indices.Append({Base, SlateIndex(Base + 1), SlateIndex(Base + 2),
				SlateIndex(Base + 2), SlateIndex(Base + 1), SlateIndex(Base + 3)});
		}
		FSlateDrawElement::MakeCustomVerts(Elements, Layer, FSlateResourceHandle(), Vertices, Indices,
			nullptr, 0, 0, Effects);
		Start += Count;
	}
}
}
