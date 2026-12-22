# Head Look At · UE 5.7

캐릭터의 전방(+X)을 기준으로 상대의 머리를 추적합니다. 회전 제한을 넘거나 대상이 없어지면 정면 방향으로 복귀합니다. 액터나 카메라의 회전은 변경하지 않습니다.

## 설치와 연결

1. HeadLookAt 폴더를 프로젝트의 Plugins 아래에 복사하고 UE 5.7 Development Editor로 빌드합니다.
2. 캐릭터에 Head Look At 컴포넌트를 추가하고 Set Look At Target에 상대 액터를 연결합니다.
3. AnimBP의 Event Blueprint Update Animation에서 Update Head Look At에 Mesh와 Delta Time X를 전달합니다. 반환한 Look At Location과 Alpha를 변수에 저장하세요.
4. AnimGraph의 Look At 노드에서 Bone to Modify를 head로 지정하고 두 변수를 연결합니다. Look At Target은 비우고 Look At Axis는 머리 본의 로컬 전방 축으로 설정합니다.

- AnimBP 초기화 시 Try Get Pawn Owner → Get Component by Class(HeadLookAtComponent)로 참조를 캐싱합니다. 유효하지 않으면 Alpha를 0으로 두고 다시 찾으세요.
- 게임 스레드의 Event Blueprint Update Animation에서 한 프레임에 한 번만 호출합니다. 워커 스레드의 Thread Safe Update에서 호출하지 마세요.
- AnimGraph 순서 — 최종 로컬 포즈 → Local To Component → Look At → Component To Local → Output Pose.
- Look At Location은 월드 좌표입니다. Look At Target의 본/소켓을 비워야 합니다. Look At Clamp와 Interpolation Time은 0, Alpha 입력은 Float로 설정합니다. head 본을 회전하면 자식 본도 따라갑니다.
- 정면이 틀어지면 스켈레톤 에디터에서 head의 로컬 전방 축과 부호를 확인하세요. 컴포넌트의 Head Bone도 동일하게 지정합니다. 캐릭터의 시각적 정면과 액터 +X가 일치하는 구성을 전제로 합니다.
- 상대가 Character면 Target Socket(기본 head), 없으면 Pawn View Location을 사용합니다. 그 외 액터는 피벗을 사용합니다. Target Offset은 월드 기준 cm입니다.
- Set Look At Target(None)은 정면 복귀입니다. 유효한 메시에서는 복귀 후에도 Alpha 1로 정면을 유지합니다. 원래 애니메이션에 제어를 돌려주려면 AnimGraph에서 별도 가중치를 곱해 0으로 블렌딩하세요. Tracking은 복귀가 시작될 때 바로 false이므로 Alpha로 직접 사용하지 마세요.
- 멀티플레이에서는 각 클라이언트에 대상 정보를 전달하고 로컬에서 설정합니다. 컴포넌트는 대상을 자체 복제하지 않습니다.

## 동작 확인

기본 범위는 좌우 70°, 위 35°, 아래 25°입니다. 범위를 벗어난 뒤 5° 안쪽으로 돌아오면 추적을 재개합니다. Track Speed와 Return Speed로 추적과 복귀 속도를 각각 조절하세요. 기본 속도는 각각 초당 240°와 160°입니다. 가동 범위는 액터 기준 목표 방향이며 개별 본의 해부학적 한계와 다를 수 있습니다.

상대를 같은 높이에서 오른쪽 60° → 75° → 68° → 65°로 이동하면 추적 → 정면 복귀 → 정면 유지 → 재추적 순으로 동작합니다. 뒤쪽으로 이동하거나 상대를 제거해도 정면으로 복귀합니다. Tests/Boundary.cpp는 C++17 이상으로 단독 컴파일할 수 있습니다.
