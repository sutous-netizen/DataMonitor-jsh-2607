#pragma once
#include <string>
#include "../Controller/MonitoringController.h"

// 콘솔에 모니터링 대시보드를 그리는 View. 값 계산은 하지 않고 표현만 담당한다.
class ConsoleDashboardView
{
public:
    void Render(const MonitoringSnapshot& snapshot, const std::string& dataDirDisplay,
        bool lastLoadFailed, const std::string& lastError) const;

private:
    static std::string LevelLabel(StockLevel level);
    static std::string LevelColored(StockLevel level);
    static std::string StatusColored(const std::string& label, const std::string& colorCode);
    static std::string RenderBar(int percent, int width = 20);
    static std::string CurrentTimestamp();

    // UTF-8 문자열을 터미널 표시 폭(한글=2, ASCII=1) 기준으로 오른쪽 공백 패딩
    static std::string PadDisplay(const std::string& text, size_t width);
};
