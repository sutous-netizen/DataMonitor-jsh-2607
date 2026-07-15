#include <windows.h>
#include <conio.h>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include "Controller/MonitoringController.h"
#include "Data/JsonDataSource.h"
#include "View/ConsoleDashboardView.h"

#ifdef _DEBUG
#include <gmock/gmock.h>
#endif

namespace
{
    // 콘솔에서 한글(UTF-8)을 정상적으로 출력하고 ANSI 색상 코드를 사용할 수 있도록 설정
    void EnableAnsiAndUtf8()
    {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);

        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &mode))
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }

    struct CliOptions
    {
        std::filesystem::path dataDir = "data";
        int pollIntervalMs = 1000;
    };

    CliOptions ParseArgs(int argc, char* argv[])
    {
        CliOptions options;
        for (int i = 1; i < argc; ++i)
        {
            std::string arg = argv[i];
            if (arg == "--data" && i + 1 < argc)
                options.dataDir = argv[++i];
            else if (arg == "--interval" && i + 1 < argc)
                options.pollIntervalMs = std::stoi(argv[++i]);
        }
        return options;
    }
}

int main(int argc, char* argv[])
{
#ifdef _DEBUG
    // Debug 빌드에서만 활성화되는 gmock/gtest 실행 경로. Release 빌드에는 테스트 코드/게임목 라이브러리가
    // 아예 컴파일되지 않으므로 이 진입점 자체가 존재하지 않는다 (DataMonitor.vcxproj 참고).
    if (argc > 1 && std::string(argv[1]) == "--test")
    {
        ::testing::InitGoogleMock(&argc, argv);
        return RUN_ALL_TESTS();
    }
#endif

    EnableAnsiAndUtf8();

    CliOptions options = ParseArgs(argc, argv);

    JsonDataSource dataSource(options.dataDir);
    MonitoringController controller(dataSource);
    ConsoleDashboardView view;

    std::string dataDirDisplay = std::filesystem::absolute(options.dataDir).string();

    bool running = true;
    while (running)
    {
        if (_kbhit())
        {
            int ch = _getch();
            if (ch == 'q' || ch == 'Q')
            {
                running = false;
                continue;
            }
            if (ch == 'r' || ch == 'R')
                dataSource.Reload();
        }
        else if (dataSource.HasChanged())
        {
            dataSource.Reload();
        }

        MonitoringSnapshot snapshot = controller.BuildSnapshot();
        view.Render(snapshot, dataDirDisplay, dataSource.LastLoadFailed(), dataSource.LastError());

        std::this_thread::sleep_for(std::chrono::milliseconds(options.pollIntervalMs));
    }

    std::cout << "\n모니터링 도구를 종료합니다.\n";
    return 0;
}
