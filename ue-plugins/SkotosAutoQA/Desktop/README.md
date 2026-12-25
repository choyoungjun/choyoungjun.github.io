# SKOTOS AutoQA Desktop · Win64

Unreal Engine 5.7용 자동 테스트 도구입니다. .NET 10 Desktop Runtime x64가 필요합니다. 압축을 풀고 SkotosAutoQA.exe를 실행하세요. PowerShell 명령이나 별도 게임 패키징이 필요하지 않습니다.

1. 모의 테스트를 선택하면 게임이 없어도 오류 3건을 생성하고 리포트를 확인할 수 있습니다.
2. C++ 프로젝트의 .uproject를 선택합니다. 설치된 UE와 C++ 빌드 도구, Source의 Editor.Target.cs 및 사본을 만들 여유 공간이 필요합니다. 엔진을 찾지 못하면 Engine 폴더를 직접 선택하세요.
3. 테스트 시작을 누르면 원본을 보존한 채 사본에 플러그인을 설치하고 Development Editor를 빌드합니다. 다음 실행은 사본을 재사용합니다. 소스를 수정한 뒤에는 사본 생성 및 빌드를 누르세요.
4. 연결 검사를 거쳐 지정 횟수 또는 장시간 반복 모드를 사용합니다. 장시간 반복은 중지하거나 연속 3세션이 실패할 때까지 실행됩니다. 중지는 앱에서 시작한 프로세스 트리를 종료합니다.
5. 결과 폴더와 리포트 열기에서 세부 기록을 확인합니다. %LOCALAPPDATA%\SkotosAutoQADesktop 아래에 Projects, Reports 및 preferences.json이 생성됩니다. 로그와 덤프는 외부에 전송하지 않습니다. 사본과 결과는 직접 보관 기간을 관리하세요.

기본 시나리오는 Pawn 준비, 이동, ACharacter 점프, 대기를 반복합니다. AutoQAScenario 데이터 에셋의 오브젝트 경로를 시나리오 입력란에 지정하면 Gameplay Tag로 단계를 구성할 수 있습니다. 예시 경로는 /Game/QA/DA_Battle.DA_Battle 입니다. 게임별 로그인, 전투 및 보상 검증은 On Action과 Complete Action으로 구현해야 합니다. 게임별 전용 코드는 제공하지 않습니다.

기존 실행 파일은 플러그인이 포함된 Development 빌드만 지원합니다. 런처 대신 Binaries/Win64 아래 실제 게임 실행 파일을 선택하세요. 외부 경로 의존성이 있는 프로젝트와 링크 폴더는 별도 조정이 필요할 수 있습니다. 신뢰하는 프로젝트와 테스트용 계정만 사용하세요.

Source에서 .NET 10 SDK로 dotnet publish -c Release -o dist 를 실행하면 다시 빌드할 수 있습니다. 플러그인 변경 시 Assets의 Standard 폴더를 Payload.zip 안에 같은 구조로 다시 압축하세요. CLI와 Jenkins 예제는 상위 폴더의 SkotosAutoQA_UE5.7.zip에 있습니다.
