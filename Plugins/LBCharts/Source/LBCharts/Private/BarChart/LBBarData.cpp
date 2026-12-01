#include "LBBarData.h"

namespace LBCharts
{
const FLBBarValue* FindBarValue(const FBarPlotSeries& Series, int32 Category)
{
	const TArray<FLBBarValue>& Values = Series.Data.Values;
	if (!Values.IsValidIndex(Category))
	{
		return nullptr;
	}
	const FLBBarValue& Value = Values[Category];
	return Value.bHasValue && FMath::IsFinite(Value.Value) ? &Value : nullptr;
}

void FBarData::Build(int32 Count, TArrayView<const FBarPlotSeries> Series, const TSet<int32>& Hidden)
{
	struct FStack
	{
		double End[2] = {};
		int32 OuterIndex[2] = {INDEX_NONE, INDEX_NONE};
	};

	SlotCount = 0;
	bHasRightAxis = false;
	Ranges[0] = Ranges[1] = FVector2D::ZeroVector;
	Categories.Reset();
	Categories.SetNum(Count);
	TArray<int32> Slots;
	Slots.Init(INDEX_NONE, Series.Num());
	TMap<FName, int32> Groups[2];
	for (int32 Index = 0; Index < Series.Num(); ++Index)
	{
		const FBarPlotSeries& Item = Series[Index];
		if (Hidden.Contains(Index))
		{
			continue;
		}
		bHasRightAxis |= Item.bRightAxis;
		if (Item.bLine)
		{
			continue;
		}
		if (Item.Data.StackGroup.IsNone())
		{
			Slots[Index] = SlotCount++;
		}
		else
		{
			int32& Slot = Groups[Item.bRightAxis].FindOrAdd(Item.Data.StackGroup, INDEX_NONE);
			if (Slot == INDEX_NONE)
			{
				Slot = SlotCount++;
			}
			Slots[Index] = Slot;
		}
	}

	TArray<FStack> Stacks;
	for (int32 Category = 0; Category < Count; ++Category)
	{
		TArray<FBarSegment>& Segments = Categories[Category];
		Stacks.Init(FStack{}, SlotCount);
		for (int32 Index = 0; Index < Series.Num(); ++Index)
		{
			const FBarPlotSeries& Item = Series[Index];
			const FLBBarValue* Value = Hidden.Contains(Index) ? nullptr : FindBarValue(Item, Category);
			if (!Value)
			{
				continue;
			}
			FVector2D& Range = Ranges[Item.bRightAxis];
			double End = Value->Value;
			if (!Item.bLine && End != 0.0)
			{
				const int32 Slot = Slots[Index];
				FStack& Stack = Stacks[Slot];
				const int32 Sign = End < 0.0 ? 0 : 1;
				const double Start = Stack.End[Sign];
				End += Start;
				if (Segments.IsValidIndex(Stack.OuterIndex[Sign]))
				{
					Segments[Stack.OuterIndex[Sign]].bOuterEnd = false;
				}
				Stack.OuterIndex[Sign] = Segments.Add({Start, End, Index, Slot, true});
				Stack.End[Sign] = End;
			}
			Range.X = FMath::Min(Range.X, End);
			Range.Y = FMath::Max(Range.Y, End);
		}
	}
}
}
