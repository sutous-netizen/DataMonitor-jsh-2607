#pragma once
#include <string>

// 주문 상태 (SampleOrderSystem 과 동일한 상태 정의를 공유)
enum class OrderStatus
{
    RESERVED,   // 주문 접수
    REJECTED,   // 주문 거절 (모니터링 제외)
    PRODUCING,  // 승인 완료, 재고 부족으로 생산 중
    CONFIRMED,  // 승인 완료, 출고 대기 중
    RELEASE,    // 출고 완료
    UNKNOWN     // 알 수 없는 값 (데이터 오류 방어용)
};

OrderStatus ParseOrderStatus(const std::string& text);
std::string ToString(OrderStatus status);
