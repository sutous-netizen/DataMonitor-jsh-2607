#include "ConsoleDashboardView.h"
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
    constexpr const char* kReset = "\x1b[0m";
    constexpr const char* kYellow = "\x1b[33m";
    constexpr const char* kGreen = "\x1b[32m";
    constexpr const char* kCyan = "\x1b[36m";
    constexpr const char* kMagenta = "\x1b[35m";
    constexpr const char* kRed = "\x1b[31m";

    // UTF-8 한 문자를 이루는 바이트 수와, 그 문자가 콘솔에서 차지하는 표시 폭을 함께 반환
    void NextUtf8CharWidth(const std::string& text, size_t index, size_t& byteLength, size_t& displayWidth)
    {
        unsigned char c = static_cast<unsigned char>(text[index]);
        if ((c & 0x80) == 0) { byteLength = 1; displayWidth = 1; }        // ASCII
        else if ((c & 0xE0) == 0xC0) { byteLength = 2; displayWidth = 1; } // 2바이트 (라틴 확장 등)
        else if ((c & 0xF0) == 0xE0) { byteLength = 3; displayWidth = 2; } // 3바이트 (한글 음절 등)
        else { byteLength = 4; displayWidth = 2; }                        // 4바이트

        if (index + byteLength > text.size())
        {
            byteLength = 1;
            displayWidth = 1;
        }
    }
}

std::string ConsoleDashboardView::CurrentTimestamp()
{
    std::time_t t = std::time(nullptr);
    std::tm tmBuf{};
    localtime_s(&tmBuf, &t);
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string ConsoleDashboardView::PadDisplay(const std::string& text, size_t width)
{
    size_t displayWidth = 0;
    for (size_t i = 0; i < text.size(); )
    {
        size_t byteLength = 0;
        size_t charWidth = 0;
        NextUtf8CharWidth(text, i, byteLength, charWidth);
        displayWidth += charWidth;
        i += byteLength;
    }

    std::string result = text;
    if (displayWidth < width)
        result.append(width - displayWidth, ' ');
    return result;
}

std::string ConsoleDashboardView::LevelLabel(StockLevel level)
{
    switch (level)
    {
    case StockLevel::Sufficient: return "여유";
    case StockLevel::Low: return "부족";
    case StockLevel::Depleted: return "고갈";
    }
    return "?";
}

std::string ConsoleDashboardView::StatusColored(const std::string& label, const std::string& colorCode)
{
    return colorCode + label + kReset;
}

std::string ConsoleDashboardView::LevelColored(StockLevel level)
{
    switch (level)
    {
    case StockLevel::Sufficient: return StatusColored(LevelLabel(level), kGreen);
    case StockLevel::Low: return StatusColored(LevelLabel(level), kYellow);
    case StockLevel::Depleted: return StatusColored(LevelLabel(level), kRed);
    }
    return LevelLabel(level);
}

std::string ConsoleDashboardView::RenderBar(int percent, int width)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    int filled = percent * width / 100;
    std::string bar(filled, '#');
    bar.append(width - filled, '-');
    return bar;
}

void ConsoleDashboardView::Render(const MonitoringSnapshot& snapshot, const std::string& dataDirDisplay,
    bool lastLoadFailed, const std::string& lastError) const
{
    // ANSI 이스케이프로 화면을 지우고 커서를 좌상단으로 이동 (실시간 갱신 효과)
    std::cout << "\x1b[2J\x1b[H";

    std::cout << "============================================================\n";
    std::cout << " 반도체 시료 생산주문관리 - 데이터 모니터링 Tool\n";
    std::cout << "============================================================\n";
    std::cout << " 조회 시각   : " << CurrentTimestamp() << "\n";
    std::cout << " 데이터 경로 : " << dataDirDisplay << "\n";

    if (lastLoadFailed)
    {
        std::cout << "\n " << StatusColored("[!] 데이터 로드 실패", kRed) << " : " << lastError << "\n";
        std::cout << "     이전에 정상적으로 로드된 데이터를 계속 표시합니다.\n";
    }

    std::cout << "------------------------------------------------------------\n";
    std::cout << " 등록 시료 " << snapshot.totalSampleCount << "종"
        << "   총 재고 " << snapshot.totalStockQuantity << "ea"
        << "   유효 주문 " << snapshot.totalOrderCount << "건\n";

    std::cout << "------------------------------------------------------------\n";
    std::cout << " [상태별 주문 현황]  (REJECTED는 모니터링 제외)\n";
    std::cout << "   " << PadDisplay(StatusColored("RESERVED", kYellow), 9 + 9) << ": " << snapshot.statusCounts.reserved << "건\n";
    std::cout << "   " << PadDisplay(StatusColored("CONFIRMED", kGreen), 9 + 9) << ": " << snapshot.statusCounts.confirmed << "건\n";
    std::cout << "   " << PadDisplay(StatusColored("PRODUCING", kCyan), 9 + 9) << ": " << snapshot.statusCounts.producing << "건  (생산라인 대기/진행)\n";
    std::cout << "   " << PadDisplay(StatusColored("RELEASE", kMagenta), 9 + 9) << ": " << snapshot.statusCounts.released << "건\n";

    std::cout << "------------------------------------------------------------\n";
    std::cout << " [시료별 재고 현황]\n";
    std::cout << " " << PadDisplay("ID", 10) << PadDisplay("시료명", 24) << PadDisplay("재고", 10)
        << PadDisplay("상태", 8) << "잔여율\n";

    for (const auto& s : snapshot.stocks)
    {
        std::cout << " " << PadDisplay(s.sampleId, 10)
            << PadDisplay(s.sampleName, 24)
            << PadDisplay(std::to_string(s.stock) + "ea", 10)
            << PadDisplay(LevelColored(s.level), 8 + 9) // ANSI 코드 길이만큼 여유를 둔 폭
            << "[" << RenderBar(s.remainingRatioPercent) << "] " << s.remainingRatioPercent << "%\n";
    }

    std::cout << "------------------------------------------------------------\n";
    std::cout << " [R] 즉시 새로고침   [Q] 종료   (파일 변경 감지 시 자동 갱신)\n";
    std::cout.flush();
}
