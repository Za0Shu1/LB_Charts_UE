#include "../../PieChart/LBPieData.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLBPieSlicesTest, "LBCharts.PieChart.Slices",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLBPieSlicesTest::RunTest(const FString&)
{
	using namespace LBCharts;
	TArray<FLBPieItem> Items;
	for (const float Value : {3.0f, 1.0f, 0.0f, -2.0f})
	{
		Items.AddDefaulted_GetRef().Value = Value;
	}
	FLBPieChartStyle Style;
	Style.StartAngle = 270.0f;
	Style.SweepAngle = 180.0f;
	Style.GapAngle = 10.0f;
	TArray<FPieSlice> Slices = BuildPieSlices(Items, Style, {});
	if (!TestEqual(TEXT("Only positive values produce geometry"), Slices.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("Padding insets the start of the sweep"), Slices[0].Start, 275.0);
	TestEqual(TEXT("Proportional first slice occupies 75 percent"), Slices[0].Share, 0.75);
	TestEqual(TEXT("Gap separates adjacent angular bounds"), Slices[1].Start - Slices[0].End, 10.0);
	TestEqual(TEXT("Sweep crosses the wrap point"), Slices[1].End, 445.0);
	TestTrue(TEXT("Start at the left on a clockwise half donut"), PieDirection(270).Equals(FVector2D(-1, 0), 1.e-6));

	Style.Layout = ELBPieLayout::RoseArea;
	Slices = BuildPieSlices(Items, Style, {});
	TestEqual(TEXT("Rose angles are equal"), Slices[0].End - Slices[0].Start, Slices[1].End - Slices[1].Start);
	TestTrue(TEXT("Rose radius represents the relative value"), FMath::IsNearlyEqual(Slices[1].RadiusRatio, 1.0 / 3.0));
	Slices = BuildPieSlices(Items, Style, TSet<int32>{0});
	TestEqual(TEXT("Visible share renormalizes after a legend toggle"), Slices[0].Share, 1.0);
	Style.SweepAngle = 360.0f;
	Slices = BuildPieSlices(Items, Style, TSet<int32>{0});
	TestEqual(TEXT("A single full-circle slice has no seam gap"), Slices[0].End - Slices[0].Start, 360.0);
	TestTrue(TEXT("Hiding all positive slices leaves no geometry"), BuildPieSlices(Items, Style, TSet<int32>{0, 1}).IsEmpty());

	const FPieSlice Quarter{0, 30.0, 120.0, 1.0, 1.0};
	const FPieSliceShape Rounded(Quarter, 50.0, 100.0, 10.0);
	const FVector2D SideRadii = Rounded.GetRadii(Quarter.Start);
	TestTrue(TEXT("Tangent points on the radial side match the two fillet circles"),
		SideRadii.Equals(FVector2D(FMath::Sqrt(3500.0), FMath::Sqrt(8000.0)), 1.e-5));
	TestTrue(TEXT("Start and end have matching round corners"), SideRadii.Equals(Rounded.GetRadii(Quarter.End), 1.e-5));
	TestTrue(TEXT("The body reaches both concentric arcs"), Rounded.GetRadii(Quarter.MidAngle()).Equals(FVector2D(50.0, 100.0)));
	TArray<double> Angles;
	Rounded.SampleAngles(2.0, Angles);
	TestEqual(TEXT("Arc sampling starts at the first radial side"), Angles[0], Quarter.Start);
	TestEqual(TEXT("Arc sampling ends at the last radial side"), Angles.Last(), Quarter.End);
	TestTrue(TEXT("Fillet samples include the outer arc tangent"), Angles.ContainsByPredicate([&](double Angle)
	{
		return FMath::IsNearlyEqual(Angle, Quarter.Start + FMath::RadiansToDegrees(FMath::Asin(10.0 / 90.0)), 1.e-8);
	}));

	const FPieSlice NarrowSlice{0, 176.0, 178.0, 1.0, 1.0};
	const FPieSliceShape Narrow(NarrowSlice, 50.0, 100.0, 40.0);
	Narrow.SampleAngles(0.5, Angles);
	TestTrue(TEXT("Fillets stay within narrow slices without crossing each other"), !Angles.ContainsByPredicate([&](double Angle)
	{
		const FVector2D Radii = Narrow.GetRadii(Angle);
		return Angle < NarrowSlice.Start - 1.e-8 || Angle > NarrowSlice.End + 1.e-8
			|| !FMath::IsFinite(Radii.X) || !FMath::IsFinite(Radii.Y) || Radii.X > Radii.Y;
	}));
	return true;
}
#endif
