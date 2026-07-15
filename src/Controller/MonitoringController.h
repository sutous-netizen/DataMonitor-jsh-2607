#pragma once
#include <string>
#include <vector>
#include "../Data/JsonDataSource.h"

// 시료 재고 상태 분류
enum class StockLevel
{
    Sufficient, // 여유 : 미출고 주문 대비 재고 충분
    Low,        // 부족 : 미출고 주문 대비 재고 부족
    Depleted    // 고갈 : 재고 0
};

struct SampleStockView
{
    std::string sampleId;
    std::string sampleName;
    int stock = 0;
    int pendingDemand = 0; // 미출고(RESERVED/PRODUCING/CONFIRMED) 주문 수량 합계
    StockLevel level = StockLevel::Sufficient;
    int remainingRatioPercent = 100; // 재고 / 미출고 주문 비율 (최대 100%)
};

struct OrderStatusCount
{
    int reserved = 0;
    int confirmed = 0;
    int producing = 0;
    int released = 0;
    // REJECTED는 정상 흐름 외 상태이므로 집계에서 제외
};

// 한 시점의 대시보드 표시용 계산 결과
struct MonitoringSnapshot
{
    OrderStatusCount statusCounts;
    std::vector<SampleStockView> stocks;
    int totalSampleCount = 0;
    int totalStockQuantity = 0;
    int totalOrderCount = 0; // REJECTED 제외한 유효 주문 수
};

// JsonDataSource의 원시 스냅샷을 모니터링 대시보드에 필요한 집계 정보로 변환
class MonitoringController
{
public:
    explicit MonitoringController(const JsonDataSource& dataSource);

    MonitoringSnapshot BuildSnapshot() const;

private:
    const JsonDataSource& dataSource_;
};
