#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <thread>
#include <chrono>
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

// 임시 디렉터리에 samples.json/orders.json을 만들어 JsonDataSource의 읽기/변경감지/오류복원 동작을 검증한다.
class JsonDataSourceTest : public ::testing::Test
{
protected:
    fs::path dir_;

    void SetUp() override
    {
        dir_ = fs::temp_directory_path() / fs::path(
            "DataMonitorTests_" + std::to_string(std::hash<std::thread::id>{}(std::this_thread::get_id())));
        fs::create_directories(dir_);
    }

    void TearDown() override
    {
        std::error_code ec;
        fs::remove_all(dir_, ec);
    }

    void WriteValidData()
    {
        WriteFile(dir_ / "samples.json",
            R"([{"id":"S-001","name":"Sample A","avgProductionTimeMin":0.5,"yieldRate":0.9,"stock":100}])");
        WriteFile(dir_ / "orders.json",
            R"([{"orderId":"O-1","sampleId":"S-001","customerName":"Cust","quantity":10,"status":"RESERVED"}])");
    }
};

TEST_F(JsonDataSourceTest, LoadsSamplesAndOrdersOnConstruction)
{
    WriteValidData();
    JsonDataSource source(dir_);

    ASSERT_EQ(source.GetSamples().size(), 1u);
    EXPECT_EQ(source.GetSamples()[0].id, "S-001");
    EXPECT_EQ(source.GetSamples()[0].stock, 100);

    ASSERT_EQ(source.GetOrders().size(), 1u);
    EXPECT_EQ(source.GetOrders()[0].status, OrderStatus::RESERVED);
    EXPECT_FALSE(source.LastLoadFailed());
}

TEST_F(JsonDataSourceTest, MalformedJsonKeepsPreviousDataAndSetsError)
{
    WriteValidData();
    JsonDataSource source(dir_);
    ASSERT_FALSE(source.LastLoadFailed());

    WriteFile(dir_ / "samples.json", "{ this is not valid json");
    source.Reload();

    EXPECT_TRUE(source.LastLoadFailed());
    EXPECT_FALSE(source.LastError().empty());
    // 쓰기 경합 중 읽었을 때 직전에 성공적으로 읽은 데이터는 그대로 유지되어야 한다.
    ASSERT_EQ(source.GetSamples().size(), 1u);
    EXPECT_EQ(source.GetSamples()[0].id, "S-001");
}

TEST_F(JsonDataSourceTest, MissingFileMarksLoadFailed)
{
    // orders.json을 만들지 않은 채로 생성하면 로드 실패로 처리되어야 한다.
    WriteFile(dir_ / "samples.json", R"([{"id":"S-001","name":"A","stock":1}])");

    JsonDataSource source(dir_);
    EXPECT_TRUE(source.LastLoadFailed());
    EXPECT_TRUE(source.GetSamples().empty());
}

TEST_F(JsonDataSourceTest, HasChangedReflectsFileModificationTime)
{
    WriteValidData();
    JsonDataSource source(dir_);
    EXPECT_FALSE(source.HasChanged());

    // 파일의 mtime을 명시적으로 미래로 이동시켜 변경 감지를 확실하게 유도한다.
    auto future = fs::last_write_time(dir_ / "samples.json") + std::chrono::seconds(5);
    fs::last_write_time(dir_ / "samples.json", future);

    EXPECT_TRUE(source.HasChanged());

    source.Reload();
    EXPECT_FALSE(source.HasChanged());
}
