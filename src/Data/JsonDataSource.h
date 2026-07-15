#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include "../Model/Order.h"
#include "../Model/Sample.h"

// data 디렉터리의 samples.json / orders.json 을 읽어 스냅샷을 제공하는 읽기 전용 데이터 소스.
// 실제 운영 시스템(SampleOrderSystem)이 DataPersistence 계층을 통해 기록하는 파일을
// 그대로 바라보는 것을 전제로 한다.
class JsonDataSource
{
public:
    explicit JsonDataSource(std::filesystem::path dataDir);

    // samples.json / orders.json 의 마지막 수정 시각이 바뀌었는지 확인
    bool HasChanged() const;

    // 파일을 다시 읽어 최신 스냅샷으로 갱신
    void Reload();

    const std::vector<Sample>& GetSamples() const { return samples_; }
    const std::vector<Order>& GetOrders() const { return orders_; }

    bool LastLoadFailed() const { return lastLoadFailed_; }
    const std::string& LastError() const { return lastError_; }

private:
    std::filesystem::path dataDir_;
    std::filesystem::path samplesPath_;
    std::filesystem::path ordersPath_;

    std::filesystem::file_time_type samplesMTime_{};
    std::filesystem::file_time_type ordersMTime_{};

    std::vector<Sample> samples_;
    std::vector<Order> orders_;

    bool lastLoadFailed_ = false;
    std::string lastError_;

    static std::string ReadFile(const std::filesystem::path& path);
};
