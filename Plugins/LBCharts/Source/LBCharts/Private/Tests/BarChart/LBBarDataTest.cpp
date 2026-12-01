#include "../../BarChart/LBBarData.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLBBarDataTest, "LBCharts.BarChart.SignedStacks",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLBBarDataTest::RunTest(const FString&)
{
	using namespace LBCharts;
	const FName Group(TEXT("Stack"));
	TArray<FBarPlotSeries> Series;
	const auto Add = [&Series](FName Stack, TArray<FLBBarValue> Values, bool bLine = false, bool bRight = false)
	{
		FBarPlotSeries& Item = Series.AddDefaulted_GetRef();
		Item.Data.StackGroup = Stack;
		Item.Data.Values = MoveTemp(Values);
		Item.bLine = bLine;
		Item.bRightAxis = bRight;
	};
	Add(Group, {{true, 4}, {true, -3}});
	Add(Group, {{true, -2}, {true, -5}});
	Add(Group, {{true, 6}, {false, 500}});
	Add(Group, {{true, 0}, {true, 1}});
	Add(NAME_None, {{true, 3}});
	Add(Group, {{true, 300}}, true, true);
	Add(Group, {{true, 40}}, false, true);

	FBarData Data;
	Data.Build(2, Series, {});
	if (!TestEqual(TEXT("Stack, independent bar and right-axis bar each occupy one slot"), Data.SlotCount, 3)
		|| !TestEqual(TEXT("Zero and line do not create bar segments"), Data.Categories[0].Num(), 5)
		|| !TestEqual(TEXT("Missing value and short series leave empty slots"), Data.Categories[1].Num(), 3))
	{
		return false;
	}
	const auto& First = Data.Categories[0];
	const auto& Second = Data.Categories[1];
	TestEqual(TEXT("Positive and negative stacks independently start at zero"), First[1].Start, 0.0);
	TestEqual(TEXT("Positive stack continues from previous positive contribution"), First[2].Start, 4.0);
	TestEqual(TEXT("Positive total covers the stack"), Data.Ranges[0].Y, 10.0);
	TestEqual(TEXT("Negative total covers the stack"), Data.Ranges[0].X, -8.0);
	TestFalse(TEXT("Internal positive segment has a flat edge"), First[0].bOuterEnd);
	TestTrue(TEXT("Negative outside segment remains rounded"), First[1].bOuterEnd);
	TestTrue(TEXT("A zero value leaves the previous positive end visible"), First[2].bOuterEnd);
	TestTrue(TEXT("The last valid negative segment is at the outer end"), Second[1].bOuterEnd);
	TestEqual(TEXT("An unrelated positive contribution starts separately"), Second[2].Start, 0.0);
	TestTrue(TEXT("Zero is returned as a valid original value"), FindBarValue(Series[3], 0) != nullptr);
	TestTrue(TEXT("A flagged value is absent"), FindBarValue(Series[2], 1) == nullptr);
	TestTrue(TEXT("A short series is absent at later categories"), FindBarValue(Series[4], 1) == nullptr);
	TestEqual(TEXT("Line affects its own axis range without using a slot"), Data.Ranges[1].Y, 300.0);

	const TSet<int32> Hidden{2, 5, 6};
	Data.Build(2, Series, Hidden);
	TestEqual(TEXT("Removing outer segment recomputes the left maximum"), Data.Ranges[0].Y, 4.0);
	TestTrue(TEXT("Previous visible segment becomes the outer end"), Data.Categories[0][0].bOuterEnd);
	TestFalse(TEXT("Secondary axis is removed when all of its series are hidden"), Data.bHasRightAxis);
	return true;
}

#endif
