# SKOTOS AutoQA v1.0 · Unreal Engine 5.7 / Win64

Unreal 런타임 플러그인과 별도 Windows 감시 프로세스입니다. 설치 전에 SampleReport/index.html을 브라우저로 열면 모의 오류 6건이 2개 그룹으로 정리된 예제를 볼 수 있습니다.

## 1. 준비

- Windows x64, .NET 10 Runtime x64, UE 5.7 C++ 빌드 환경이 필요합니다. 감시 프로그램은 Runner/AutoQA.exe로 제공됩니다. 소스를 다시 빌드하려면 .NET 10 SDK로 패키지 루트에서 `dotnet publish Tools/AutoQA.csproj -c Release -o Runner --self-contained false`를 실행합니다.
- 플러그인 폴더 **Plugins/SkotosAutoQA**만 프로젝트의 Plugins에 복사합니다. 에디터를 종료하고 프로젝트 Development Editor를 빌드합니다. Plugins 창에서 SKOTOS AutoQA를 활성화합니다. 배포형 테스트는 Development Game을 다시 패키징해야 합니다. 기존 설치 게임 EXE에 ZIP만 풀어서는 실행되지 않습니다.
- 자동 실행 조건은 비 Shipping, 비 Dedicated Server, 에디터 내부 PIE가 아닌 게임 모드, -SkotosQA 및 -QAOut 인자입니다. 운영 빌드에서는 플러그인을 제외하세요. 로컬 첫 번째 플레이어를 대상으로 합니다.
- 자동 조작이 가능한 전용 테스트 계정과 테스트 서버에서만 사용하세요. 결제나 실사용 계정은 연결하지 마세요. 명령행과 로그에 비밀 값을 넣지 마세요.
- 먼저 PowerShell에서 `.\SelfTest.ps1`을 실행하면 게임 없이 정상·로그 오류·비정상 종료·정지 프로세스를 각 2회 검증합니다. 결과는 SelfTest 아래에 저장됩니다.

## 2. 첫 실행

아래 예시는 ZIP을 풀어 놓은 폴더에서 실행합니다. 게임의 실제 경로로 바꾸세요. 실행 파일은 런처 대신 Binaries/Win64의 실제 Development 바이너리를 권장합니다. 시작 후 별도 프로세스로 교체되는 런처는 조기 종료로 인식할 수 있습니다.

~~~powershell
.\QuickStart.ps1 -Game 'D:\QA\MyGame\Binaries\Win64\MyGame.exe' -Mode Smoke
.\QuickStart.ps1 -Game 'D:\Dev\MyGame\MyGame.uproject' -Mode Play -Map '/Game/Maps/QATest'
.\QuickStart.ps1 -Game 'D:\QA\MyGame\Binaries\Win64\MyGame.exe' -Mode Soak -Plan '/Game/QA/DA_Battle.DA_Battle'
~~~

- Smoke는 연결 검사용 2초 대기 1회입니다. Play는 3회, Soak은 settings.json의 Cycles만큼 진행 후 다시 게임을 실행합니다. Soak은 Ctrl+C 또는 연속 실패 제한까지 반복합니다. 프로젝트 경로로 실행할 때 엔진 위치가 다르면 -Editor 인자에 UnrealEditor-Cmd.exe 절대 경로를 지정합니다.
- Plan을 생략한 Play / Soak은 Pawn 준비 → 임의 방향 이동 5초 → ACharacter 점프 → 대기 1초를 반복합니다. 바로 플레이 가능한 테스트 맵에서 시작하세요. 벽, 컷신, 입력 제한도 멈춤으로 감지할 수 있습니다. 로그인 화면은 별도 시나리오가 필요합니다.
- 일반 실행은 settings.json의 Game, Args, Plan을 수정하고 Run.cmd를 실행합니다. 별도 설정은 `Run.cmd night.json`으로 지정합니다. 경로는 JSON 파일 기준입니다. 동일한 설정은 같은 이동 난수 시드를 사용합니다. 네트워크나 물리 결과의 재현을 보장하지 않습니다.

## 3. 시나리오와 프로젝트 연결

콘텐츠 브라우저에서 Miscellaneous → Data Asset → AutoQAScenario를 선택합니다. Steps 배열에 아래 태그를 지정합니다. 런타임 문자열 경로로만 참조하는 에셋은 패키징의 Additional Asset Directories to Cook에 /Game/QA 등을 포함하세요. Plan은 클래스명이나 따옴표가 없는 오브젝트 경로입니다.

| Action | 설정 / 판정 |
| --- | --- |
| QA.Action.WaitPawn | 첫 PlayerController에 Pawn이 생길 때까지 대기 |
| QA.Action.WaitMap | Argument에 맵 짧은 이름 예시 Dungeon01. BeginPlay와 맵 이름을 확인, UI 로딩 완료 여부는 별도 판정 |
| QA.Action.Move | Duration 동안 Pawn.AddMovementInput 사용. XY 이동량으로 정지 감지 |
| QA.Action.Jump | ACharacter Jump 및 StopJumping 호출, 착지 확인은 별도 판정 |
| QA.Action.Key | Key를 지정해 PlayerController에 누름과 뗌 전달. Slate 클릭이나 실제 스킬 성공을 보장하지 않음 |
| QA.Action.Wait | Duration만큼 대기 |
| 사용자 정의 태그 | On Action으로 전달. Complete Action이 도착해야 진행 |

단계별 Timeout은 Duration보다 길게 설정하세요. 커스텀 태그는 프로젝트 Gameplay Tags에 등록합니다. 단계 실패 시 해당 세션을 종료하고 외부 러너가 다음 세션을 실행합니다. 하나의 시나리오를 반복할 때 마지막 단계는 다음 회차 시작이 가능한 상태로 복귀시켜야 합니다.

### Blueprint 연결 예시

1. GameInstance의 Event Init에서 Get Game Instance Subsystem으로 SkotosAutoQASubsystem을 가져와 On Action에 한 번 바인딩합니다. 또는 플레이어 BeginPlay에서 바인딩하되 중복 바인딩을 피합니다.
2. 이벤트의 Request Id와 Step을 받습니다. Break Auto QA Step → Action을 프로젝트의 Gameplay Tag와 비교합니다. 요청 ID는 비동기 작업별로 보관합니다.
3. QA.Action.Login이면 테스트 로그인 요청을 보내고 서버 로그인 성공 신호에서 Complete Action(RequestId, true, "Login OK")을 호출합니다. 실패 시 false와 오류 코드를 전달합니다.
4. QA.Action.Fight이면 기존 전투 Bot을 시작하고 보스 처치 이벤트에서 종료합니다. QA.Action.Reward에서는 수령 전후 인벤토리 수량이나 서버 응답을 비교합니다. 같은 요청의 지연 응답은 다음 단계에 적용되지 않습니다.
5. 비치명적 이상을 계속 기록하려면 Report Issue에 QA.Error.InvalidReward 같은 태그와 진단 정보를 전달합니다. 바인딩이 없거나 완료 콜백이 오지 않으면 StepTimeout입니다. 읽음, 전투, 퀘스트, 로그인 API는 게임마다 연결해야 합니다.

예시 순서: QA.Action.Login → QA.Action.EnterDungeon → QA.Action.WaitMap(Dungeon01) → QA.Action.WaitPawn → QA.Action.Fight → QA.Action.Reward → QA.Action.ReturnLobby. 이미 로그인 상태라면 Login을 즉시 성공 처리합니다.

## 4. 감시와 리포트

| 설정 | 의미 |
| --- | --- |
| Sessions / Cycles | 실행할 프로세스 수 / 프로세스당 시나리오 반복 수. Sessions 0은 연속 모드. Cycles는 1 이상 |
| StartupSeconds | 첫 이벤트가 없는 경우 시작 실패로 판단하는 시간 |
| SilenceSeconds | 마지막 이벤트 이후 응답 정지 기준. 동기 로딩 최장 시간보다 크게 지정 |
| SessionSeconds | 시작과 로딩을 포함한 세션 전체 상한 |
| FailureLimit / PauseSeconds | 연속 실패 중단 횟수 / 프로세스 재시작 간격 |
| IsolateUserDir | true면 세션별 -UserDir을 지정하고 그 안의 CrashContext를 수집. 로그인 캐시나 저장 파일도 분리될 수 있음 |
| Output | 결과 루트. 장시간 실행 전에 남은 디스크와 보관 정책 확인 |

- Reports/날짜-시각-PID/index.html 및 summary.json은 실행 중 약 30초마다, 세션 종료 시 갱신됩니다. 브라우저에서 새로고침하세요. run-0001 등에는 events.jsonl, game.log와 수집 가능한 CrashContext.runtime-xml, UEMinidump.dmp가 남습니다. UE가 다른 디렉터리에 기록하거나 자체 크래시 처리기를 사용하면 덤프가 누락될 수 있습니다. 빌드별 PDB는 별도 보관하세요.
- 플러그인은 약 1초마다 게임 스레드 틱 빈도와 프로세스 물리 메모리를 기록합니다. GPU FPS 측정은 아닙니다. 데이터 에셋에서 MinFPS, LowFPSSeconds, GrowthMB, StuckSeconds, MinMoveCm을 조절하세요. 메모리 증가는 누수 조사 후보입니다.
- heartbeat 정지는 게임 스레드가 멈춘 경우이고, LoadingTimeout은 게임 스레드가 살아 있지만 WaitMap이 끝나지 않은 경우입니다. 상태 이상 시 러너가 자신이 실행한 프로세스 트리를 종료합니다. 세션 종료 후 로그에서 Error, Fatal error, Ensure, Blueprint 오류를 검색합니다. 그룹 키는 분류·마지막 행동·맵·숫자를 정규화한 상세 내용입니다. 로그와 이벤트 건수가 실제 고유 버그 수와 다를 수 있습니다.
- 종료 코드 0 정상, 1 실패 또는 성능 경고 포함 이슈, 2 설정/러너 오류, 130 사용자 중지. 종료 코드가 0인 게임도 정상 완료 이벤트 없이 사라지면 실패로 기록됩니다.

## 5. Jenkins

Windows QA 노드에서 이 폴더를 워크스페이스 루트로 사용합니다. Jenkinsfile 예제는 한국 시간 매일 22시대에 기존 Development 빌드를 실행합니다. windows-qa 라벨, GAME_EXE, QA_PLAN, 횟수와 제한 시간을 환경에 맞게 설정합니다. 렌더링 테스트는 그래픽 세션이 있는 에이전트가 필요합니다.

REPORT_TO가 비어 있으면 발송하지 않습니다. 이메일을 사용하려면 Jenkins Email Extension 플러그인과 사내 SMTP를 설정하고 내부 수신자를 지정하세요. HTML 첨부와 Jenkins 아티팩트 링크를 발송합니다. 첨부만으로 상대 경로 로그를 열 수 없으므로 아티팩트도 확인하세요. 원본 덤프와 User 폴더, 크래시 XML은 기본 아카이브에서 제외합니다. 리포트와 로그에 계정 정보가 포함될 수 있으므로 접근 권한을 제한하세요.

## 6. 검증 범위

UE 5.7.4 Win64 Development Editor 및 Development Game 컴파일·링크 성공. 모의 자식 프로세스 8회 감시 및 집계 검증 완료. 별도 테스트 게임이 엔진 초기화 도중 종료된 경우 실제 CrashContext와 미니덤프 수집도 확인했습니다. 이 환경에서 정상 게임 진입과 플레이, 프로젝트 전용 액션, Jenkins 이메일 전송은 검증하지 못했습니다. 영상 녹화, 시각적 AI 판정, 중앙 서버는 이 버전에 포함되지 않습니다.
