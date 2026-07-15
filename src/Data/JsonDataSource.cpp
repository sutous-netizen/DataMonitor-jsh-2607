#include "JsonDataSource.h"
#include "../Json/JsonValue.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

JsonDataSource::JsonDataSource(std::filesystem::path dataDir)
    : dataDir_(std::move(dataDir))
    , samplesPath_(dataDir_ / "samples.json")
    , ordersPath_(dataDir_ / "orders.json")
{
    Reload();
}

std::string JsonDataSource::ReadFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("파일을 열 수 없습니다: " + path.string());

    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

bool JsonDataSource::HasChanged() const
{
    std::error_code ec;

    auto samplesTime = std::filesystem::last_write_time(samplesPath_, ec);
    if (!ec && samplesTime != samplesMTime_)
        return true;

    auto ordersTime = std::filesystem::last_write_time(ordersPath_, ec);
    if (!ec && ordersTime != ordersMTime_)
        return true;

    return false;
}

void JsonDataSource::Reload()
{
    try
    {
        std::vector<Sample> samples;
        JsonValue samplesJson = JsonValue::Parse(ReadFile(samplesPath_));
        for (const auto& item : samplesJson.AsArray())
        {
            Sample sample;
            sample.id = item.Get("id").AsString();
            sample.name = item.Get("name").AsString();
            sample.avgProductionTimeMin = item.Get("avgProductionTimeMin").AsNumber();
            sample.yieldRate = item.Get("yieldRate").AsNumber();
            sample.stock = item.Get("stock").AsInt();
            samples.push_back(std::move(sample));
        }

        std::vector<Order> orders;
        JsonValue ordersJson = JsonValue::Parse(ReadFile(ordersPath_));
        for (const auto& item : ordersJson.AsArray())
        {
            Order order;
            order.orderId = item.Get("orderId").AsString();
            order.sampleId = item.Get("sampleId").AsString();
            order.customerName = item.Get("customerName").AsString();
            order.quantity = item.Get("quantity").AsInt();
            order.status = ParseOrderStatus(item.Get("status").AsString());
            orders.push_back(std::move(order));
        }

        samples_ = std::move(samples);
        orders_ = std::move(orders);

        std::error_code ec;
        samplesMTime_ = std::filesystem::last_write_time(samplesPath_, ec);
        ordersMTime_ = std::filesystem::last_write_time(ordersPath_, ec);

        lastLoadFailed_ = false;
        lastError_.clear();
    }
    catch (const std::exception& e)
    {
        // 이전에 성공적으로 읽은 데이터(samples_/orders_)는 그대로 유지하고,
        // 오류 상태만 기록한다. 파일이 쓰이는 도중 읽히는 경우를 대비.
        lastLoadFailed_ = true;
        lastError_ = e.what();
    }
}
