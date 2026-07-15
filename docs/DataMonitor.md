# DataMonitor — 데이터 모니터링 Tool

> 반도체 시료 생산주문관리 시스템(S-Semi) PoC 과제 중 **"데이터 모니터링 Tool"** 항목의 구현.
> 참고 자료: `[CRA_AI] Day3_개인과제_반도체시료관리.pdf`

## 1. 이 프로젝트가 하는 일

현재 저장된 데이터(시료 재고, 주문 상태)를 **콘솔에서 실시간으로 조회**할 수 있는 읽기 전용 관리자 도구다.

과제 명세상 PoC 5종(ConsoleMVC / DataPersistence / **DataMonitor** / DummyDataGenerator / SampleOrderSystem)은
각각 독립된 Repository로 제출한다. DataMonitor는 그중 SampleOrderSystem이 기록하는 데이터를
**소유하지 않고 바라보기만** 하는 별도 프로세스로 동작한다.

- 실제 주문/생산 처리 로직은 SampleOrderSystem(및 그 기반이 되는 ConsoleMVC 스켈레톤)에 있다.
- DataMonitor는 그 시스템이 DataPersistence 계층을 통해 기록해 둔 데이터를 **폴링하여 화면에 표시**만 한다.
- 두 프로세스는 파일(현재는 JSON)을 매개로 완전히 분리되어 있어, 모니터링 도구가 죽거나 느려져도
  운영 프로세스에는 영향을 주지 않는다.

## 2. 데이터 소스와 이 PoC의 스코프

`DataPersistence` PoC(파일/JSON/DB 중 팀별 선택)가 아직 별도로 존재하지 않는 시점이므로,
DataMonitor는 스스로 **JSON 파일 기반의 최소 데이터 계약**을 정의하고 이를 읽는 방식으로 구현했다.

```
data/
  samples.json   # 등록된 시료와 현재 재고
  orders.json    # 주문 목록과 상태
```

실제 SampleOrderSystem + DataPersistence가 완성되면, `JsonDataSource`가 바라보는 경로를
그 시스템이 기록하는 실제 파일 경로로 바꿔주기만 하면 된다(포맷이 JSON을 벗어나면
`JsonDataSource`만 교체 대상이며 Controller/View는 영향받지 않는다).

### samples.json 스키마

| 필드 | 타입 | 의미 |
|---|---|---|
| `id` | string | 시료 ID (예: `S-001`) |
| `name` | string | 시료명 |
| `avgProductionTimeMin` | number | 평균 생산시간(분) |
| `yieldRate` | number | 수율 (0~1) |
| `stock` | number | 현재 재고 수량 |

### orders.json 스키마

| 필드 | 타입 | 의미 |
|---|---|---|
| `orderId` | string | 주문 번호 |
| `sampleId` | string | 대상 시료 ID |
| `customerName` | string | 고객명 |
| `quantity` | number | 주문 수량 |
| `status` | string | `RESERVED` / `REJECTED` / `PRODUCING` / `CONFIRMED` / `RELEASE` |

`data/` 아래 두 파일은 데모 실행을 위한 샘플 데이터이며, PPT 예시 화면(시료 5종, 다양한 상태의 주문)을
그대로 반영했다.

## 3. 아키텍처

MVC 스켈레톤(ConsoleMVC)과 결을 맞추되, DataMonitor는 쓰기 경로가 없는 단방향 파이프라인이라
계층을 더 단순하게 유지했다.

```
src/
  Json/        JsonValue          — 의존성 없는 최소 JSON 파서 (object/array/string/number/bool/null)
  Model/       Sample, Order,     — 데이터 스냅샷 구조체 (SampleOrderSystem의 Model과 동일한 개념 공유)
               OrderStatus
  Data/        JsonDataSource     — samples.json/orders.json을 읽고, mtime으로 변경 감지 (Repository 대응)
  Controller/  MonitoringController — 스냅샷을 대시보드용 집계(상태별 건수, 재고 상태)로 변환
  View/        ConsoleDashboardView — 집계 결과를 콘솔에 렌더링 (색상/막대그래프 포함)
  main.cpp     — 폴링 루프, 키 입력 처리, 옵션 파싱
```

데이터 흐름은 한 방향이다.

```
samples.json / orders.json
        │  (파일 변경 시각 비교 후 재로딩)
        ▼
   JsonDataSource  (원시 스냅샷: Sample[], Order[])
        │
        ▼
MonitoringController  (집계: 상태별 주문 건수 / 시료별 재고 상태)
        │
        ▼
ConsoleDashboardView  (콘솔 출력)
```

## 4. 실시간 조회 방식

별도의 파일시스템 워처 API 없이, **폴링 + mtime 비교**로 "실시간"을 구현했다.

1. 메인 루프는 기본 1초(`--interval`로 조정 가능) 주기로 반복된다.
2. 매 주기마다 `samples.json` / `orders.json`의 마지막 수정 시각을 확인하고,
   이전에 읽었던 시각과 다르면 즉시 다시 읽어 온다.
3. 변경 여부와 무관하게 매 주기 화면을 다시 그려 "조회 시각"이 계속 갱신되는 살아있는 화면을 유지한다.
4. 키보드 입력을 논블로킹으로 확인한다(`_kbhit`/`_getch`).
   - `R` : 폴링 주기를 기다리지 않고 즉시 강제 재조회
   - `Q` : 종료
5. 파일을 읽는 도중 다른 프로세스가 쓰고 있어 파싱에 실패하면(`JsonDataSource::Reload`가 예외를 잡음),
   **직전에 정상적으로 읽은 데이터를 계속 표시**하고 화면 상단에 오류 배너만 띄운다.
   모니터링 도구가 일시적인 쓰기 경합 때문에 죽거나 화면이 비어버리는 일이 없도록 하기 위함이다.

## 5. 대시보드 구성

PPT의 "모니터링" 화면 명세를 따르되, 화면 구성은 자유 결정 사항이라 아래와 같이 구성했다.

### 상태별 주문 현황

- `RESERVED` / `CONFIRMED` / `PRODUCING` / `RELEASE` 건수를 집계.
- `REJECTED`는 명세대로 **정상 흐름 외 상태로 간주하여 모든 집계에서 제외**한다.

### 시료별 재고 현황

시료마다 재고 상태를 3단계로 분류한다. 미출고 주문(= `RESERVED` + `PRODUCING` + `CONFIRMED`,
아직 출고되지 않아 재고를 필요로 하는 주문)의 수량 합을 "수요"로 보고 재고와 비교한다.

| 상태 | 조건 | 잔여율 |
|---|---|---|
| 고갈 | 재고 == 0 | 0% |
| 부족 | 0 < 재고 < 수요 | 재고 / 수요 × 100% |
| 여유 | 재고 >= 수요 (수요가 0이면 항상 여유) | min(100, 재고/수요 × 100)%, 수요 0이면 100% |

이 분류·비율은 화면 표시를 위한 자체 정의이며(명세에 정확한 계산식이 주어지지 않음),
"주문 대비 재고가 부족한지"를 담당자가 한눈에 파악하도록 하는 데 목적을 둔다.

## 6. 빌드 및 실행

Visual Studio(C++20, x64)로 빌드하거나 MSBuild CLI로 빌드한다.

```
MSBuild DataMonitor.vcxproj -p:Configuration=Debug -p:Platform=x64
```

실행 파일은 기본적으로 실행 파일 기준 상대 경로 `data/`를 바라본다. 옵션으로 경로와 주기를 바꿀 수 있다.

```
DataMonitor.exe --data ".\data" --interval 1000
```

콘솔은 한글 출력을 위해 시작 시 자동으로 UTF-8 코드페이지와 ANSI 색상 처리를 활성화한다
(`SetConsoleOutputCP(CP_UTF8)` + `ENABLE_VIRTUAL_TERMINAL_PROCESSING`).
문자열 리터럴이 실행 파일 안에서 시스템 코드페이지로 잘못 변환되는 것을 막기 위해
컴파일 옵션에 `/utf-8`을 명시적으로 지정했다(소스 인코딩과 실행 문자집합을 모두 UTF-8로 고정).

## 7. 알려진 제약 (PoC 범위)

- `JsonValue`는 이 프로젝트의 스키마만 다루는 최소 파서로, 유니코드 이스케이프(`\uXXXX`) 등 JSON
  전체 스펙을 지원하지 않는다.
- 콘솔 표 정렬은 UTF-8 바이트 시퀀스 기반의 대략적인 표시 폭 계산(한글 2칸/ASCII 1칸)을 사용한다.
  완벽한 폭 계산기가 아니라 콘솔 폰트에 따라 1~2칸 오차가 있을 수 있다.
- 파일 워처(예: `ReadDirectoryChangesW`) 대신 폴링 방식을 사용한다. 폴링 주기(기본 1초) 이내의
  변경은 다음 주기에 반영된다.
- DataPersistence PoC가 완성되어 데이터 포맷이 달라지면 `JsonDataSource`만 교체하면 되도록
  Model(Sample/Order/OrderStatus)과 Controller/View는 포맷에 의존하지 않게 분리했다.
