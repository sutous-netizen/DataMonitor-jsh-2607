#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <thread>
#include "../src/Controller/MonitoringController.h"
#include "../src/Data/JsonDataSource.h"

namespace fs = std::filesystem;

namespace
{
    void WriteFile(const fs::path& path, const std::string& content)
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << content;
    }
}

// MonitoringController::BuildSnapshot()의 상태별 집계 및 재고 상태(여유/부족/고갈) 판정 로직을 검증한다.
class MonitoringControllerTest : public ::testing::Test
{
protected:
    fs::path dir_;

    void SetUp() override
    {
        dir_ = fs::temp_directory_path() / fs::path(
            "DataMonitorCtrlTests_" + std::to_string(std::hash<std::thread::id>{}(std::this_thread::get_id())));
        fs::create_directories(dir_);
    }

    void TearDown() override
    {
        std::error_code ec;
        fs::remove_all(dir_, ec);
    }

    JsonDataSource MakeSource(const std::string& samplesJson, const std::string& ordersJson)
    {
        WriteFile(dir_ / "samples.json", samplesJson);
        WriteFile(dir_ / "orders.json", ordersJson);
        return JsonDataSource(dir_);
    }
};

TEST_F(MonitoringControllerTest, CountsOrdersByStatusAndExcludesRejectedAndUnknown)
{
    auto source = MakeSource(
        R"([{"id":"S-001","name":"A","stock":100}])",
        R"([
            {"orderId":"O1","sampleId":"S-001","customerName":"C","quantity":1,"status":"RESERVED"},
            {"orderId":"O2","sampleId":"S-001","customerName":"C","quantity":1,"status":"CONFIRMED"},
            {"orderId":"O3","sampleId":"S-001","customerName":"C","quantity":1,"status":"PRODUCING"},
            {"orderId":"O4","sampleId":"S-001","customerName":"C","quantity":1,"status":"RELEASE"},
            {"orderId":"O5","sampleId":"S-001","customerName":"C","quantity":1,"status":"REJECTED"},
            {"orderId":"O6","sampleId":"S-001","customerName":"C","quantity":1,"status":"GARBAGE"}
        ])");

    MonitoringController controller(source);
    MonitoringSnapshot snapshot = controller.BuildSnapshot();

    EXPECT_EQ(snapshot.statusCounts.reserved, 1);
    EXPECT_EQ(snapshot.statusCounts.confirmed, 1);
    EXPECT_EQ(snapshot.statusCounts.producing, 1);
    EXPECT_EQ(snapshot.statusCounts.released, 1);
    EXPECT_EQ(snapshot.totalOrderCount, 4); // REJECTED, GARBAGE(=UNKNOWN) 제외
}

TEST_F(MonitoringControllerTest, StockLevelDepletedWhenStockIsZero)
{
    auto source = MakeSource(
        R"([{"id":"S-001","name":"A","stock":0}])",
        R"([])");

    MonitoringController controller(source);
    auto snapshot = controller.BuildSnapshot();

    ASSERT_EQ(snapshot.stocks.size(), 1u);
    EXPECT_EQ(snapshot.stocks[0].level, StockLevel::Depleted);
    EXPECT_EQ(snapshot.stocks[0].remainingRatioPercent, 0);
}

TEST_F(MonitoringControllerTest, StockLevelSufficientWhenNoPendingDemand)
{
    auto source = MakeSource(
        R"([{"id":"S-001","name":"A","stock":50}])",
        R"([])");

    MonitoringController controller(source);
    auto snapshot = controller.BuildSnapshot();

    ASSERT_EQ(snapshot.stocks.size(), 1u);
    EXPECT_EQ(snapshot.stocks[0].level, StockLevel::Sufficient);
    EXPECT_EQ(snapshot.stocks[0].remainingRatioPercent, 100);
    EXPECT_EQ(snapshot.stocks[0].pendingDemand, 0);
}

TEST_F(MonitoringControllerTest, StockLevelLowWhenDemandExceedsStock)
{
    auto source = MakeSource(
        R"([{"id":"S-001","name":"A","stock":10}])",
        R"([{"orderId":"O1","sampleId":"S-001","customerName":"C","quantity":30,"status":"RESERVED"}])");

    MonitoringController controller(source);
    auto snapshot = controller.BuildSnapshot();

    ASSERT_EQ(snapshot.stocks.size(), 1u);
    EXPECT_EQ(snapshot.stocks[0].pendingDemand, 30);
    EXPECT_EQ(snapshot.stocks[0].level, StockLevel::Low);
    EXPECT_EQ(snapshot.stocks[0].remainingRatioPercent, 33); // 10/30*100 -> 정수 절삭
}

TEST_F(MonitoringControllerTest, RemainingRatioClampedAt100WhenStockExceedsDemand)
{
    auto source = MakeSource(
        R"([{"id":"S-001","name":"A","stock":100}])",
        R"([{"orderId":"O1","sampleId":"S-001","customerName":"C","quantity":10,"status":"CONFIRMED"}])");

    MonitoringController controller(source);
    auto snapshot = controller.BuildSnapshot();

    ASSERT_EQ(snapshot.stocks.size(), 1u);
    EXPECT_EQ(snapshot.stocks[0].level, StockLevel::Sufficient);
    EXPECT_EQ(snapshot.stocks[0].remainingRatioPercent, 100); // 100/10*100=1000% -> 100으로 clamp
}

TEST_F(MonitoringControllerTest, PendingDemandOnlyAggregatesReservedConfirmedProducing)
{
    auto source = MakeSource(
        R"([{"id":"S-001","name":"A","stock":100}])",
        R"([
            {"orderId":"O1","sampleId":"S-001","customerName":"C","quantity":5,"status":"RESERVED"},
            {"orderId":"O2","sampleId":"S-001","customerName":"C","quantity":5,"status":"CONFIRMED"},
            {"orderId":"O3","sampleId":"S-001","customerName":"C","quantity":5,"status":"PRODUCING"},
            {"orderId":"O4","sampleId":"S-001","customerName":"C","quantity":100,"status":"RELEASE"}
        ])");

    MonitoringController controller(source);
    auto snapshot = controller.BuildSnapshot();

    ASSERT_EQ(snapshot.stocks.size(), 1u);
    EXPECT_EQ(snapshot.stocks[0].pendingDemand, 15); // RELEASE 수량은 미출고 수요에 포함되지 않음
}

TEST_F(MonitoringControllerTest, TotalsAggregateAcrossMultipleSamples)
{
    auto source = MakeSource(
        R"([
            {"id":"S-001","name":"A","stock":10},
            {"id":"S-002","name":"B","stock":20}
        ])",
        R"([])");

    MonitoringController controller(source);
    auto snapshot = controller.BuildSnapshot();

    EXPECT_EQ(snapshot.totalSampleCount, 2);
    EXPECT_EQ(snapshot.totalStockQuantity, 30);
}
