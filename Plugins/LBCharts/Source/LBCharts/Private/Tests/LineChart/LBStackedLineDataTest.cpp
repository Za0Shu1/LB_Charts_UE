#include "../../LineChart/LBStackedLineData.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLBStackedLineDataTest, "LBCharts.LineChart.StackedData",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLBStackedLineDataTest::RunTest(const FString&)
{
	TArray<FLBLineChartSeries> Inputs;
	Inputs.SetNum(3);
	Inputs[0].Values = {{true, 10.0f}, {true, 0.0f}, {true, 5.0f}, {false, 1000.0f}, {true, 6.0f}};
	Inputs[1].Values = {{true, 4.0f}, {true, 11.0f}, {true, 2.0f}, {true, 8.0f}, {true, 3.0f}};
	Inputs[2].Values = {{true, -1.0f}, {true, std::numeric_limits<float>::infinity()}};

	LBCharts::FStackedLineData Data;
	Data.Build(5, Inputs, true, false);
	TestEqual(TEXT("首点累计高度"), Data.Series[1].Columns[0].Upper, 14.0);
	TestEqual(TEXT("堆叠量程使用累计值"), Data.Max, 14.0);
	TestTrue(TEXT("真实零值参与提示"), Data.Series[0].Values[1].IsSet() && *Data.Series[0].Values[1] == 0.0f);
	TestFalse(TEXT("显式缺失点无值"), Data.Series[0].Values[3].IsSet());
	TestTrue(TEXT("缺失点断开该系列的路径"),
		Data.Series[0].Runs == TArray<FIntPoint>{FIntPoint(0, 2), FIntPoint(4, 4)});
	TestEqual(TEXT("其余系列在缺失类目仍可显示"), Data.Series[1].Columns[3].Upper, 8.0);
	TestTrue(TEXT("负值、非有限值和未提供的项视为缺失"), Data.Series[2].Runs.IsEmpty());

	Data.Build(5, Inputs, true, true);
	TestTrue(TEXT("平滑采样包含额外位置"), Data.Steps > 1);
	bool bAllBoundariesMeet = true;
	for (int32 Index = 0; Index < Data.Series[0].Columns.Num(); ++Index)
	{
		const LBCharts::FStackedColumn& Lower = Data.Series[0].Columns[Index];
		const LBCharts::FStackedColumn& Upper = Data.Series[1].Columns[Index];
		bAllBoundariesMeet &= Lower.Upper == Upper.Lower && Lower.Lower <= Lower.Upper &&
			Upper.Lower <= Upper.Upper && Upper.Upper <= Data.Max;
	}
	TestTrue(TEXT("平滑面积共享每个采样边界，且各层均无反转"), bAllBoundariesMeet);
	TestEqual(TEXT("平滑曲线经过真实端点"), Data.Series[1].Columns[4 * Data.Steps].Upper, 9.0);

	Data.Build(5, Inputs, true, true, {0});
	TestTrue(TEXT("隐藏系列保留索引，但不提供提示值或绘制区间"),
		Data.Series.Num() == 3 && Data.Series[0].Values.IsEmpty() && Data.Series[0].Runs.IsEmpty());
	TestEqual(TEXT("隐藏底层后，其余系列从零基线重新堆叠"), Data.Series[1].Columns[0].Lower, 0.0);
	TestEqual(TEXT("隐藏底层后，从累计量程移除其贡献"), Data.Max, 11.0);
	Data.Build(5, Inputs, true, true, {0, 1, 2});
	TestTrue(TEXT("隐藏全部系列仍保留图例索引"), Data.Series.Num() == 3 && Data.Max == 0.0);
	Data.Build(5, Inputs, true, true);
	TestEqual(TEXT("恢复系列后重新计入累计边界"), Data.Series[1].Columns[0].Upper, 14.0);

	Data.Build(5, Inputs, false, true);
	TestEqual(TEXT("关闭堆叠时系列以零为基线"), Data.Series[1].Columns[0].Lower, 0.0);
	TestEqual(TEXT("关闭堆叠时首点绘制原始值"), Data.Series[1].Columns[0].Upper, 4.0);
	Data.Build(0, Inputs, true, true);
	TestTrue(TEXT("清空类目同步清空派生数据"), Data.Series.IsEmpty() && Data.Max == 0.0);
	return true;
}
#endif
