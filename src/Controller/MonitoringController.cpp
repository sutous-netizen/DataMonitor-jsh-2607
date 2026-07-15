#include "MonitoringController.h"
#include <map>

MonitoringController::MonitoringController(const JsonDataSource& dataSource)
    : dataSource_(dataSource)
{
}

MonitoringSnapshot MonitoringController::BuildSnapshot() const
{
    MonitoringSnapshot snapshot;

    const auto& orders = dataSource_.GetOrders();
    const auto& samples = dataSource_.GetSamples();

    std::map<std::string, int> pendingDemandBySample;

    for (const auto& order : orders)
    {
        switch (order.status)
        {
        case OrderStatus::RESERVED:
            ++snapshot.statusCounts.reserved;
            pendingDemandBySample[order.sampleId] += order.quantity;
            break;
        case OrderStatus::CONFIRMED:
            ++snapshot.statusCounts.confirmed;
            pendingDemandBySample[order.sampleId] += order.quantity;
            break;
        case OrderStatus::PRODUCING:
            ++snapshot.statusCounts.producing;
            pendingDemandBySample[order.sampleId] += order.quantity;
            break;
        case OrderStatus::RELEASE:
            ++snapshot.statusCounts.released;
            break;
        case OrderStatus::REJECTED:
        case OrderStatus::UNKNOWN:
        default:
            break; // 모니터링 제외
        }
    }

    snapshot.totalOrderCount = snapshot.statusCounts.reserved + snapshot.statusCounts.confirmed
        + snapshot.statusCounts.producing + snapshot.statusCounts.released;
    snapshot.totalSampleCount = static_cast<int>(samples.size());

    for (const auto& sample : samples)
    {
        SampleStockView view;
        view.sampleId = sample.id;
        view.sampleName = sample.name;
        view.stock = sample.stock;

        auto it = pendingDemandBySample.find(sample.id);
        view.pendingDemand = (it != pendingDemandBySample.end()) ? it->second : 0;

        if (view.stock <= 0)
        {
            view.level = StockLevel::Depleted;
            view.remainingRatioPercent = 0;
        }
        else if (view.pendingDemand > 0)
        {
            double ratio = static_cast<double>(view.stock) / view.pendingDemand * 100.0;
            view.remainingRatioPercent = static_cast<int>(ratio > 100.0 ? 100.0 : ratio);
            view.level = (view.stock < view.pendingDemand) ? StockLevel::Low : StockLevel::Sufficient;
        }
        else
        {
            view.level = StockLevel::Sufficient;
            view.remainingRatioPercent = 100;
        }

        snapshot.totalStockQuantity += view.stock;
        snapshot.stocks.push_back(std::move(view));
    }

    return snapshot;
}
