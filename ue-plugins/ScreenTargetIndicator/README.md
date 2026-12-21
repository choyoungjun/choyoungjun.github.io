# Screen Target Indicator · UE 5.7 소스 베타

플레이어 화면에 월드 지점 또는 액터의 방향과 거리를 그리는 독립 Runtime 플러그인입니다.
Slate로 그리므로 별도의 UMG 위젯, 텍스처, 머티리얼, HUD 클래스나 WorldDirectionDecal이 필요 없습니다.

## 바로 확인하기

1. 에디터를 닫고 프로젝트의 Plugins 아래에 ScreenTargetIndicator 폴더를 복사합니다.
2. C++ 프로젝트 파일을 갱신하고 프로젝트의 Editor 타깃 / Win64 / Development Editor로 빌드합니다.
   에디터에서 플러그인 활성화를 확인합니다. Blueprint 전용 프로젝트라면 C++ 빌드 환경이 필요합니다.
3. 실제 로컬 플레이어가 조종하는 캐릭터 BP 또는 PlayerController BP 중 한 곳에
   **Screen Target Indicator** 컴포넌트를 추가합니다. 추적할 몬스터에 붙이지 마세요.
4. Details의 Test On Start를 켜고 컴파일한 뒤 PIE 실행합니다. 처음 로컬 제어권을 얻었을 때
   Pawn 전방 3,460cm의 고정 지점을 만듭니다. 카메라를 돌리면 마커가 가장자리로 옮겨갑니다.
   이 옵션은 Shipping에서는 작동하지 않고 이미 타깃 설정이나 Clear Target을 호출했다면 무시됩니다.
5. 테스트가 끝나면 Test On Start를 끄고 아래 방식으로 타깃을 지정합니다.

## Blueprint 연결

컴포넌트 참조에서 호출합니다. 기본 Show Marker는 켜져 있습니다.

- 퀘스트 수락 → Set Target Location(목적지 월드 좌표) → Set Indicator Color(원하는 RGBA) → Show Indicator
- 락온 → Set Target Actor(몬스터) → World Offset 값 (0,0,100)으로 머리 위 높이 조절
- 숨김 → Hide Indicator, 복원 → Show Indicator, 해제 → Clear Target
- 이동 액터는 자동 추적하며 제거되면 마커가 사라집니다. Blueprint Tick에서 반복 호출할 필요가 없습니다.
- Set Indicator Color는 아이콘, 글자와 화살표를 함께 변경합니다. 화살표만 다르게 하려면 그 뒤 Arrow Color를 지정합니다.

## C++ 연결

게임 모듈 Build.cs에서 PrivateDependencyModuleNames.Add("ScreenTargetIndicator"); 를 추가합니다.
공개 헤더에서 플러그인 헤더를 직접 노출하면 PublicDependencyModuleNames에 추가합니다.
아래는 BP에 컴포넌트를 추가한 캐릭터의 cpp 예시입니다.

```cpp
#include "ScreenTargetIndicatorComponent.h"

// 캐릭터의 BeginPlay 또는 퀘스트 이벤트 내부
if (auto* Marker = FindComponentByClass<UScreenTargetIndicatorComponent>())
{
    Marker->SetTargetLocation(GetActorLocation() + FVector(3460, 0, 0));
    Marker->SetIndicatorColor(FLinearColor::White);
    Marker->ShowIndicator();
}
```

## 표시 기준

- 화면 안에서는 이중 마름모와 미터 단위 거리(소수점 한 자리)를 표시합니다.
- 아이콘과 글자가 잘리기 전에 화면 가장자리에 고정합니다. 방향은 화면 중심에서 타깃으로 향합니다.
  뒤쪽 좌우가 뒤집히지 않도록 투영 좌표를 나누기 전에 방향을 계산합니다. 정확히 정후방이면 아래를 가리킵니다.
- 아래쪽 화살표와 글자가 겹칠 수 있을 때 거리 표시는 위로 옮깁니다.
- 거리는 Pawn 위치와 실제 타깃 사이의 3D 직선거리입니다. Pawn이 없으면 카메라를 사용합니다.
  World Offset은 표시 위치에만 적용됩니다. 100 Unreal Units = 1m 기준입니다.
- Edge Padding은 기본 여백 외에 추가할 Slate 단위입니다. Marker Scale은 0.4~3입니다.
  Show Offscreen, Show Distance, Show Marker는 런타임 변경이 가능합니다. Z Order는 레이어 생성 시 적용됩니다.
- 타깃 1개당 컴포넌트 1개입니다. 여러 개 추가할 수 있으나 마커 간 겹침 방지는 없습니다.
- 벽 뒤의 목표도 표시합니다. 시야 차폐 검사와 경로 탐색은 수행하지 않습니다.
- 로컬 플레이어 화면 전용입니다. 서버에서 정한 목표는 소유 클라이언트에서 RepNotify 또는 Client RPC로 연결하세요.
  Dedicated Server에서는 화면 레이어를 만들지 않습니다. 일반적인 단일 플레이어 전체 화면 기준입니다.

## 확인 사항

화면에 보이지 않으면 PIE에서 실제 제어 Pawn 또는 PlayerController인지, 컴포넌트 Tick이 활성화됐는지,
Show Marker와 Show Offscreen이 켜져 있는지, 색상 Alpha가 0인지, 다른 UI가 가리는지 확인하세요.
PIE 중 Pawn을 교체한다면 컴포넌트를 PlayerController에 두면 타깃이 유지됩니다.

Tests/Placement.cpp는 엔진 없이 실제 배치 헤더를 테스트합니다.
g++ -std=c++17 Tests/Placement.cpp -o placement && ./placement
5가지 화면 비율에서 10만 개의 투영 좌표와 고정 경계 사례를 검사합니다.
UE 5.7 UHT/UBT, PIE, DPI별 렌더링, 레터박스, 분할 화면, 모바일과 VR 검증은 수행하지 않았습니다.
