# World Direction Decal — UE5.7 C++ Plugin

캐릭터 발밑에서 월드 좌표 또는 액터를 향하는 **Deferred Decal 기반 방향 인디케이터**입니다.
얇은 링과 방향 강조 호(arc), 끝부분의 작은 화살표를 텍스처 없이 프로시저럴 머티리얼로 표시합니다.
이동 및 공격 판정과 독립적이며 타깃을 바꾸거나 상황에 맞춰 색상을 즉시 변경할 수 있습니다.

> UE 5.7 C++ 소스 플러그인입니다. 이 패키지에는 엔진으로 컴파일된 바이너리나
> .uasset이 없습니다. 아래 에디터 명령으로 머티리얼을 한번 생성한 뒤 사용합니다.
> 작성 환경에 Unreal Engine이 없으므로 UBT/UHT, 셰이더 컴파일 및 실제 렌더링 검증은 미실시 상태입니다.

## 1. 설치 및 최초 설정

1. 압축을 풀어 프로젝트의 `Plugins/WorldDirectionDecal/`에 배치합니다.
   해당 폴더 바로 아래에 `WorldDirectionDecal.uplugin`이 위치해야 합니다.
2. 에디터를 닫고 프로젝트 파일을 생성/갱신한 뒤 Development Editor 타깃을 빌드합니다.
   순수 Blueprint 프로젝트라면 먼저 C++ 클래스를 하나 추가하여 빌드 환경을 구성합니다.
3. 프로젝트를 열고 Plugins에서 **World Direction Decal** 활성화를 확인합니다.
4. 에디터의 Output Log 명령 입력란 또는 콘솔에 다음 명령을 실행합니다.

   ```
   WorldDirectionDecal.CreateMaterial
   ```

   플러그인의 `Content/Materials/M_WorldDirectionDecal.uasset`을 생성하고 저장합니다.
   이미 저장된 에셋은 덮어쓰지 않습니다. 생성된 에셋을 버전 관리에 추가하세요.
5. Content Browser의 Settings → Show Plugin Content를 켜고
   World Direction Decal Content → Materials에서 머티리얼을 찾습니다.
6. 캐릭터 BP의 Add Component에서 **World Direction Decal**을 추가합니다.
7. 컴포넌트의 **Indicator Material**에 생성된 `M_WorldDirectionDecal`을 할당하고 BP를 저장합니다.
   이 하드 레퍼런스는 패키징 시 머티리얼이 Cook되도록 하기 위해 중요합니다.
   미할당 시 런타임은 기본 경로 로드를 시도하지만 Cook을 보장하지 않습니다.
8. 바닥의 Collision이 Visibility 채널을 Block 하는지, 바닥 메시가 Receives Decals인지 확인합니다.
   캐릭터나 장비 메시에도 데칼이 보인다면 해당 메시의 Receives Decals를 꺼주세요.
   (이 옵션은 다른 데칼 수신에도 영향을 주므로 프로젝트에서 정책을 정할 것.)

## 2. Blueprint 사용법

### 고정 월드 목적지

```
Event BeginPlay
   → Get World Direction Decal (Component Reference)
   → Set Target Location (World Location = 목적지 FVector)
   → Set Indicator Color (Linear Color)
   → Show Indicator
```

타깃 위치는 월드 좌표(cm)입니다. 매 프레임 캐릭터가 움직여도 자동 계산하므로
Blueprint에서 Tick으로 Set Target Location을 호출할 필요가 없습니다.
목적지가 변경될 때에만 다시 호출하세요.

### 이동하는 적 / NPC

```
Lock On Target
   → Set Target Actor (Target Monster)
   → Set Indicator Color (Red)
   → Show Indicator

Unlock On
   → Clear Target
```

Actor 모드는 Tick마다 해당 Actor 위치를 읽습니다. Target 파괴 시 자동 제거(숨김 및 Tick 중단)됩니다.
Hide Indicator는 타깃을 유지하며 일시 중지하고 Show Indicator로 다시 표시합니다.
Clear Target은 타깃 자체를 제거합니다. Show Indicator만으로는 타깃이 생성되지 않습니다.
기본 Start Visible=true라서 처음 타깃 설정 시 자동 표시됩니다.

### 상황에 따른 색상 예시 (Linear Color RGBA)

| 상태 | R | G | B | A |
|---|---:|---:|---:|---:|
| 이동 목적지 | 0.05 | 0.85 | 1 | 1 |
| 퀘스트 | 1 | 0.75 | 0.08 | 1 |
| 몬스터 | 1 | 0.06 | 0.04 | 1 |
| 아군 | 0.08 | 1 | 0.3 | 1 |

예시 색상은 권장값일 뿐, 컴포넌트에 상태 판정 로직은 포함하지 않았습니다.
Set Indicator Color는 컴포넌트마다 별도로 생성된 MID를 갱신합니다. 다른 액터의 색상에는 영향을 주지 않습니다.

## 3. C++ 예시

게임 모듈의 Build.cs에 의존성을 추가:

```csharp
PrivateDependencyModuleNames.Add("WorldDirectionDecal");
```

캐릭터 헤더에서 컴포넌트를 전방 선언하고 UPROPERTY로 보관:

```cpp
class UWorldDirectionDecalComponent;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Navigation")
TObjectPtr<UWorldDirectionDecalComponent> DirectionDecal;
```

캐릭터 cpp 파일에 헤더를 포함하고 생성자에서:

```cpp
#include "WorldDirectionDecalComponent.h"
// 아래 두 줄은 캐릭터 생성자 내부에서 실행:
DirectionDecal = CreateDefaultSubobject<UWorldDirectionDecalComponent>(TEXT("DirectionDecal"));
// Character Blueprint의 Indicator Material 속성에서 머티리얼을 할당.
```

게임 로직에서:

```cpp
// 월드 위치
DirectionDecal->SetTargetLocation(FVector(1500.0, 700.0, 0.0));
DirectionDecal->SetIndicatorColor(FLinearColor(0.05f, 0.85f, 1.0f));
DirectionDecal->SetIndicatorRadius(110.0f);
DirectionDecal->ShowIndicator();

// 이동하는 공격 타깃
DirectionDecal->SetTargetActor(TargetMonster);
DirectionDecal->SetIndicatorColor(FLinearColor::Red);
DirectionDecal->SetIndicatorArcAngle(50.0f);

// 잠시 숨김 / 복구
DirectionDecal->HideIndicator();
DirectionDecal->ShowIndicator();

// 사용 종료
DirectionDecal->ClearTarget();
```

## 4. 컴포넌트 설정

| 속성 | 기본값 | 설명 |
|---|---:|---|
| Indicator Material | 미할당 | 기본 에셋 생성 후 할당 |
| Indicator Color | Cyan | Linear RGB/A, 각 컴포넌트별 독립 |
| Indicator Opacity | 1.0 | 전체 투명도 × 색상의 Alpha |
| Radius | 100 cm | 데칼 투영 반폭; 실제 링 중심 반경은 약 0.72× |
| Ring Opacity | 0.22 | 강조되지 않은 링의 투명도 |
| Ring Width | 0.065 | 반폭 기준 링 두께 비율 |
| Arc Angle Degrees | 70° | 강조되는 방향 호의 전체 각도 |
| Emissive Strength | 0.6 | 밝기 보조 |
| Rotation Offset Degrees | 0° | 사용자 지정 머티리얼 방향 보정 |
| Sort Order | 10 | 겹치는 데칼 그리기 순서 |
| Fade Screen Size | 0.01 | 화면에서 작아질 때 페이드 |
| Projection Half Depth | 25 cm | 지면 투영 깊이 반범위 |
| Use Character Feet | true | 캡슐 바닥 기준 위치 계산 |
| Foot Offset Z | 0 cm | 일반 Actor 또는 피벗 보정 |
| Ground Trace Channel | Visibility | 바닥 검색 채널 |
| Trace Up / Down | 35 / 140 cm | 발 기준 트레이스 거리 |
| Max Ground Slope Degrees | 60° | 허용 지면 경사 |
| Align To Ground | true | 경사면에 정렬 |
| Require Ground Hit | true | 지면 미검출 시 숨김 |
| Ground Offset | 2 cm | 바닥에서 약간 띄움 |
| Arrival Tolerance | 20 cm | XY 도착 거리 이내 숨김 |
| Update Interval | 0 s | 기본 매 프레임; 0.033 = 약 30Hz |
| Only Locally Controlled | false | true이면 로컬 제어 Pawn에서만 표시 |
| Start Visible | true | 타깃 설정 후 자동 표시 |

## 5. 동작 원리 및 확장

```
World Target / Moving Actor
        ↓
WorldDirectionDecalComponent
        ├─ Capsule bottom / Actor origin
        ├─ Ground line trace (ignore owner)
        ├─ XY direction → ground tangent / decal rotation
        └─ Dynamic Material Instance (color, opacity, arc)
                         ↓
                    DecalComponent
```

- 타깃의 높이는 방향 및 도착 판단에서 무시합니다(XY 기준).
- `DecalSize.X`: 투영 깊이, Y/Z: 평면 반크기. 로컬 +X를 지면 법선의 반대 방향으로,
  로컬 +Y를 타깃 지면 접선으로 정렬합니다.
- 기본 머티리얼은 UV +V를 방향으로 사용합니다. 엔진/커스텀 머티리얼의 UV 방향 차이가 있으면
  Rotation Offset Degrees를 90/-90/180 등으로 보정하세요.
- 방향이 없거나, 도착 거리 이내이거나, 바닥 검출에 실패하면 표시하지 않습니다.
  움직이는 타깃이 다시 멀어지면 자동으로 표시를 재개합니다.
- Tick은 표시 요청 및 유효 타깃이 있을 때만 활성화됩니다. 도착/지면 미검출 중에도 재표시를 위해 추적합니다.
- 데칼은 필요할 때 생성하고 Hide/Show 시 재사용합니다. 머티리얼 교체 시 재생성, EndPlay/Destroy 시 제거합니다.
- Dedicated Server: 데칼/MID를 생성하지 않고 Tick도 활성화하지 않습니다.
- 네트워크: 시각 효과 전용, 타깃/색상은 자동 복제되지 않습니다. 공격 예고 등의 정보는 서버에서
  Gameplay Event 또는 RepNotify로 전달한 뒤 각 클라이언트가 SetTarget/SetColor를 호출하도록 연동하세요.
  로컬 퀘스트 내비게이션은 로컬 Pawn에만 생성 또는 Only Locally Controlled=true로 사용합니다.
- Navigation Path 자체를 계산하지 않습니다. 경로 가이드가 필요한 경우 NavPath 다음 코너 좌표를
  SetTargetLocation에 전달하는 방식으로 기존 Navigation 시스템과 연결합니다.
- 렌더러 및 지형에 따라 투영이 벽/캐릭터에 걸리거나 계단에서 끊길 수 있습니다.
  전용 GroundTrace 채널, 짧은 Projection Half Depth, Receives Decals 설정을 권장합니다.
- 다수 몬스터에 동시 적용 시 Ground Trace와 데칼 오버드로우 비용을 프로파일링하세요.
  모바일/Forward/VR 등은 프로젝트의 Decal 지원 및 머티리얼 컴파일 여부를 별도 검증해야 합니다.

## 6. 머티리얼 커스터마이징

Material Domain=Deferred Decal, Blend Mode=Translucent.
다음 파라미터 이름을 유지하면 교체한 머티리얼에도 컴포넌트의 런타임 설정이 적용됩니다.

| 이름 | 종류 | 역할 |
|---|---|---|
| IndicatorColor | Vector | 표시 색상 |
| IndicatorOpacity | Scalar | 전체 투명도 |
| RingOpacity | Scalar | 기본 링 투명도 |
| RingWidth | Scalar | 기본 링 두께 |
| ArcAngleDegrees | Scalar | 강조부 각도 |
| EmissiveStrength | Scalar | 색상에 곱하는 발광 강도 |

기본 머티리얼 그래프는 Custom HLSL 마스크를 Opacity에 연결하고 색상은 BaseColor,
색상×발광강도는 Emissive Color에 연결합니다. 머티리얼 에디터에서 자유롭게 수정 가능.
생성 명령은 기존 파일을 덮어쓰지 않으므로 테스트 전에 에셋을 복제해 두는 것을 권장합니다.

## 7. 검증 절차

1. Windows UE5.7 프로젝트에서 Development Editor 빌드(UHT/UBT).
2. 에디터 명령으로 머티리얼 생성, 셰이더 오류 없이 저장되는지 확인.
3. PIE에서 +X/+Y/-X/-Y 각각 500cm 떨어진 타깃 지정: 강조부 방향 확인.
   회전이 일정하게 어긋난 경우 Rotation Offset Degrees로 보정.
4. 캐릭터 이동/회전, 타깃 이동, 타깃 삭제, 바닥 미검출, 계단/경사, 도착 및 재표시 테스트.
5. 동시에 두 캐릭터에 적용해 하나만 색을 바꾸고 다른 캐릭터가 그대로인지 확인.
6. Session Frontend → Automation 또는 콘솔 `Automation RunTests WorldDirectionDecal.Math`
   로 동봉된 방향 계산 테스트 실행.
7. Dedicated Server/Listen Server/Remote Client에서 서버에 렌더러 미생성, 클라이언트 시각적 설정 확인.
8. Shipping 빌드 Cook: 머티리얼이 포함되는지 확인.

실제 UE 컴파일/PIE 결과는 이 소스 패키지에서는 확인하지 못했습니다.
