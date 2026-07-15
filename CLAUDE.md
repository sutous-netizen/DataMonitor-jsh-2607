# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 프로젝트 개요

DataMonitor는 "반도체 시료 생산주문관리 시스템(S-Semi)" 과제의 PoC 5종 중 **데이터 모니터링 Tool**에
해당하는 독립 저장소다. 현재 저장된 시료 재고와 주문 상태를 콘솔에서 실시간으로 조회하는 읽기 전용
관리자 도구이며, C++20 / Win32 콘솔 애플리케이션(VC++ 프로젝트)으로 작성되었다.

이 저장소는 데이터를 소유하지 않는다. `data/samples.json`, `data/orders.json`을 폴링하여 화면에
표시만 하며, 실제 주문/생산 처리 로직은 별도 저장소(ConsolMVC, SampleOrderSystem 등)에 있다.

설계 배경과 데이터 계약, 재고 상태 산정 로직 등 상세 설계 내용은 `docs/DataMonitor.md`를 참고할 것.
새로운 판단이 필요한 설계 변경(데이터 계약 변경, 상태 분류 기준 변경 등)이 있으면 이 문서도 함께 갱신한다.

## 빌드 및 실행

Visual Studio 2022(또는 MSBuild CLI)로 빌드한다. 솔루션은 `DataMonitor.slnx`, 프로젝트는
`DataMonitor.vcxproj` (Win32/x64, Debug/Release 4개 구성).

```
# MSBuild CLI로 빌드 (x64 Debug)
MSBuild DataMonitor.vcxproj -p:Configuration=Debug -p:Platform=x64

# 릴리즈 빌드
MSBuild DataMonitor.vcxproj -p:Configuration=Release -p:Platform=x64
```

실행 파일은 `x64\Debug\DataMonitor.exe` (또는 `x64\Release\...`)에 생성된다. 기본적으로 실행 파일
기준 상대 경로 `data/`를 바라보며, Visual Studio에서 F5로 실행할 경우 작업 디렉터리는 프로젝트 루트다.

```
DataMonitor.exe --data ".\data" --interval 1000
```

- `--data <path>` : samples.json/orders.json이 있는 디렉터리 (기본값 `data`)
- `--interval <ms>` : 폴링 주기 (기본값 1000ms)
- 실행 중 `R` = 즉시 새로고침, `Q` = 종료

이 프로젝트에는 자동화된 테스트 스위트가 없다. 동작 확인은 `data/samples.json` 또는
`data/orders.json`을 실행 중에 직접 수정해 화면이 자동으로 갱신되는지 눈으로 확인하는 방식으로 한다.

## 아키텍처

단방향 파이프라인이며, 계층마다 책임이 분리되어 있다.

```
data/*.json  →  Data(JsonDataSource)  →  Controller(MonitoringController)  →  View(ConsoleDashboardView)
```

- `src/Json/JsonValue` — 외부 의존성 없는 최소 JSON 파서(object/array/string/number/bool/null).
  이 프로젝트의 스키마만 지원하며 `\uXXXX` 유니코드 이스케이프 등 JSON 풀 스펙은 다루지 않는다.
- `src/Model/` — `Sample`, `Order`, `OrderStatus`. 값을 담는 스냅샷 구조체일 뿐이며 로직을 갖지 않는다.
- `src/Data/JsonDataSource` — JSON 파일을 읽어 `Sample`/`Order` 벡터로 변환하고, 파일의 마지막 수정
  시각(mtime)을 기억해 변경 여부(`HasChanged`)를 판단한다. 파싱 실패 시 예외를 잡아 직전에 읽었던
  데이터를 그대로 유지하고 오류만 기록한다(쓰기 경합 중 읽었을 때 화면이 비거나 죽지 않도록).
- `src/Controller/MonitoringController` — 원시 스냅샷을 대시보드용 집계로 변환한다. 상태별 주문 건수
  집계, 시료별 재고 상태(여유/부족/고갈) 및 잔여율 계산이 여기 있다. `REJECTED` 상태 주문은 모든
  집계에서 제외한다(명세상 정상 흐름 외 상태).
- `src/View/ConsoleDashboardView` — 계산된 결과를 콘솔에 그리기만 한다. 값 계산 로직은 두지 않는다.
- `src/main.cpp` — 폴링 루프(기본 1초), 논블로킹 키 입력(`_kbhit`/`_getch`), 커맨드라인 옵션 파싱.

새 기능을 추가할 때도 이 경계를 유지한다: 계산/판단 로직은 Controller에, 표시 방식은 View에,
데이터 스키마 관련 변경은 Data(및 Model)에 국한한다.

## 데이터 소스가 향후 DataPersistence PoC로 교체될 가능성

지금은 `DataPersistence` PoC가 별도로 존재하지 않아, DataMonitor 스스로 JSON 파일 계약을 정의해
읽고 있다. 실제 SampleOrderSystem + DataPersistence가 완성되면 데이터 포맷이 달라질 수 있는데,
그 경우 `JsonDataSource`만 교체 대상이 되도록 설계되어 있다(Controller/View는 `Sample`/`Order`
구조체에만 의존하므로 포맷 변경의 영향을 받지 않는다).

## 인코딩 관련 주의사항 (재발 방지)

이 프로젝트에서 겪었던 문제이므로 새 소스 파일을 추가할 때 반드시 지킬 것:

1. 한글 주석/문자열 리터럴이 있는 `.cpp`/`.h` 파일은 **UTF-8 BOM**으로 저장해야 한다. BOM이 없으면
   MSVC가 소스를 시스템 코드페이지(CP949)로 오인식해 파싱 오류가 난다.
2. `DataMonitor.vcxproj`의 모든 `ClCompile` 설정에 `/utf-8` (`AdditionalOptions`)이 지정되어 있다.
   이 옵션이 없으면 BOM이 있어도 컴파일러가 실행 문자집합(execution charset)을 시스템 코드페이지로
   잡아, 문자열 리터럴이 실행 파일 안에서 CP949 바이트로 저장되어 런타임에 깨져 보인다(반대로
   JSON 파일에서 읽은 문자열은 원본 UTF-8 그대로라 영향 없음). 이 옵션은 프로젝트 파일 수정 시
   실수로 지우지 않도록 주의한다.
3. 런타임에는 `main.cpp`에서 `SetConsoleOutputCP(CP_UTF8)` + `ENABLE_VIRTUAL_TERMINAL_PROCESSING`을
   설정해 한글 출력과 ANSI 색상을 모두 활성화하고 있다.
4. `data/*.json` 파일은 BOM 없는 UTF-8로 유지한다. `JsonValue` 파서는 BOM을 건너뛰지 않으므로,
   BOM이 붙으면 첫 문자가 `[`가 아니어서 파싱이 실패한다.

## 콘솔 표 정렬

`ConsoleDashboardView::PadDisplay`는 UTF-8 바이트 시퀀스를 보고 표시 폭을 추정한다(한글 등 3바이트
문자는 폭 2, ASCII는 폭 1). 완벽한 계산기가 아니므로 새 컬럼을 추가할 때 정렬이 1~2칸 어긋날 수
있음을 감안한다. ANSI 색상 코드가 포함된 문자열을 이 함수에 넘기면 이스케이프 시퀀스 바이트 수만큼
폭이 과대 계산되므로, 호출부에서 여유 폭을 더해 보정하고 있다(`View/ConsoleDashboardView.cpp` 참고).



## commit 정책
제목 해더에 아래 키워드로 시작한다.
[test] : 테스트 코드 반영
[fix] : bug 수정
[feat] : 기능 구현
[refac] : 코드 리팩토링
[xxx] : 기타 정보 표시

commit message 는 아래 내용으로 한다.
- 요약 정보
- 빌드결과
- 테스트 결과 표시