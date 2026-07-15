#pragma once
#include <string>

// 시료(Sample) 스냅샷. DataMonitor는 저장소를 소유하지 않고 읽기 전용으로만 표시한다.
struct Sample
{
    std::string id;
    std::string name;
    double avgProductionTimeMin = 0.0;
    double yieldRate = 0.0;
    int stock = 0;
};
