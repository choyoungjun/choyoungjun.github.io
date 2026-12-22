# UI Tutorial • Unreal Engine 5.7

일반적인 화면 공간 UMG에서 버튼 하나를 강조하고 주변을 어둡게 막는 런타임 플러그인입니다. 별도 머티리얼이나 위젯 에셋이 필요 없습니다.

## 설치

1. 압축을 풀어 프로젝트의 Plugins/UITutorial/UITutorial.uplugin 경로에 배치합니다.
2. UE 5.7 C++ 프로젝트의 Development Editor 타깃을 빌드하고 플러그인 목록에서 UI Tutorial을 활성화합니다. 블루프린트 전용 프로젝트는 C++ 클래스 추가 및 컴파일 환경이 필요합니다.
3. 안내할 위젯을 화면에 먼저 추가합니다. 대상 버튼에서 Is Variable을 켜세요. 마우스를 쓰는 화면은 Show Mouse Cursor와 Set Input Mode UI Only 또는 Game and UI를 프로젝트에서 설정합니다.

## 한 번 클릭하도록 안내하기

WBP_HUD의 Event Construct 이후, 버튼이 보일 때 아래 노드를 호출합니다.

1. Get Game Instance Subsystem에서 UI Tutorial Subsystem 선택 (메뉴에서 Get UI Tutorial Subsystem 검색).
2. 반환값에서 Show Tutorial 호출.
3. Target에 실제 Btn_Inventory 참조를 연결하고 Hint에 “가방을 눌러 장비를 확인하세요” 입력. Advance On Click은 true.
4. 기존 Btn_Inventory의 OnClicked에는 평소처럼 인벤토리 여는 로직을 둡니다. 실제 클릭 이벤트 이후 다음 코어 틱에 마스크가 사라집니다. 자동 진행 중에는 직접 Advance Tutorial을 중복 호출하지 마세요.

## 여러 단계

Start Tutorial의 Steps에 Make Array를 연결하고 각 원소를 Make UI Tutorial Step으로 만듭니다. 모든 참조는 시작 시 존재해야 합니다.

| 단계 | Target | Hint | Advance On Click |
|---|---|---|---|
| 0 | Btn_Inventory | 가방을 열어 주세요 | true |
| 1 | Btn_Weapon | 무기를 선택하세요 | true |
| 2 | Btn_Equip | 장착을 눌러 완료하세요 | true |

앞 단계에서 다음 위젯을 새로 생성한다면 배열 대신 새 화면이 열린 시점에 Show Tutorial을 다시 호출합니다. 진행 중 새 호출은 이전 안내를 취소합니다. 이전 안내의 종료 콜백에서 교체 요청을 재귀적으로 호출하지 마세요.

- UButton은 OnClicked로 자동 진행합니다. CommonButtonBase, 커스텀 슬롯 등은 Advance On Click을 끄고 실제 성공 이벤트에서 Advance Tutorial을 호출합니다.
- On Step Started는 0부터 시작하는 인덱스를, On Tutorial Ended는 완료 여부를 전달합니다. 완료일 때만 프로젝트의 SaveGame 등에 기록하세요.
- Stop Tutorial은 즉시 취소합니다. Get Tutorial Index가 -1이면 비활성 상태입니다.
- Mask Color, Focus Color, ZOrder는 시작 전에 설정하세요. 기본 가림막 불투명도는 76%, ZOrder는 10000입니다.
- 화면 이동, 해상도 및 DPI 변경에 맞춰 캐시된 Slate 좌표를 다시 계산합니다. 대상이 숨겨지거나 비활성화되거나 화면 밖에 있으면 전체 입력을 가린 뒤 약 3초 후 취소합니다. 안내 문구를 넣을 공간이 부족하면 테두리와 화살표만 표시합니다.

## 적용 범위 및 확인

단일 게임 뷰포트에 하나의 마스크를 사용합니다. 대상은 화면에 완전히 노출된 회전 없는 직사각형 위젯으로 지정하세요. ScrollBox는 미리 대상까지 스크롤합니다. 둥근 버튼의 투명 모서리, 다른 팝업이 덮은 영역, 클리핑 영역까지 픽셀 단위로 검사하지 않습니다. 빠른 이동 중에는 캐시된 레이아웃이 한 프레임 늦을 수 있습니다.

마스크는 외부 포인터 입력을 막습니다. 게임패드, 키보드 단축키, Enhanced Input과 기존 드래그 캡처, 상위 팝업은 별도 제어하세요. 키보드나 게임패드로 버튼이 활성화되어 OnClicked가 발생해도 자동 진행합니다. 전용 서버에서는 시작되지 않습니다.

PIE 확인 순서

1. 버튼 두 개를 나란히 배치하고 각각 클릭 카운터를 표시합니다.
2. 첫 버튼만 강조한 뒤 두 번째 버튼 및 어두운 배경을 클릭합니다. 카운터가 변하지 않아야 합니다.
3. 첫 버튼을 클릭합니다. 기존 이벤트가 한 번 실행되고 다음 단계로 이동해야 합니다.
4. 해상도와 DPI를 변경하고 대상 위젯을 숨겨 자동 취소 및 일반 UI 복구를 확인합니다.
5. 모바일은 실기기에서 터치와 스크롤 차단을 별도 확인합니다.

Tests/Layout.cpp는 마스크 사각형 분할을 검사하는 독립 C++17 테스트입니다. 소스 배포본에는 컴파일 산출물이 없습니다.
