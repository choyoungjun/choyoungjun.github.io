# SKOTOS Combat UI 1.0 · Unreal Engine 5.7

화면에 필요한 위젯만 골라 쓰는 UMG 플러그인입니다. 런타임 모듈 12개가 SCUICore만 공유합니다. 각 위젯은 로컬 플레이어별 표시 데이터만 관리합니다. GAS, CommonUI, 별도 이미지 에셋은 필수가 아닙니다.

## 설치와 첫 번째 숫자

1. C++ 프로젝트의 Plugins/SkotosCombatUI/SkotosCombatUI.uplugin 위치로 복사합니다. 에디터를 닫고 Development Editor 타깃을 빌드한 뒤 플러그인을 활성화하세요. 이 ZIP은 소스 배포본입니다.
2. 로컬 PlayerController의 BeginPlay에서 Is Local Controller 분기를 통과한 뒤 Create Widget의 Class에 SCUI Damage Number, Owning Player에 Self를 지정합니다. 반환값을 DamageLayer 변수에 보관하고 Add to Player Screen을 한 번 호출합니다.
3. 공격 적중 이벤트에서 DamageLayer → Show Damage를 호출합니다. World Point에 Hit Result의 Impact Point, Value에 To Text로 변환한 실제 피해량, Critical에 치명타 여부를 연결합니다. 숫자마다 위젯을 만들지 마세요.
4. 화면 전체를 기준으로 좌표를 계산하므로 전체 화면 레이어로 배치합니다. 기본값은 Hit Test Invisible입니다. 포인터와 게임 입력은 기존 HUD에서 처리합니다.

## Data Asset 두 가지 사용법

- 개별 설정은 콘텐츠 브라우저의 기타 → Data Asset에서 SCUIDamageNumberTheme 등 아래 기능별 클래스 이름에 Theme을 붙인 클래스를 선택합니다. 예를 들어 DA_Damage_Crit을 생성하고 Primary, Accent, Font Size, Duration, Rise, Max Items를 편집합니다. Create Widget의 Theme 핀에 연결합니다. 지정하지 않으면 해당 클래스의 Fallback으로 동작합니다.
- HUD 전체 구성은 SCUIPreset Data Asset의 Slots 맵에 Name 키, Widget Class, Theme, Z Order, Enabled를 지정합니다. 플레이어마다 Create Combat Layers를 한 번 호출한 뒤 반환 맵을 저장하세요. Find로 키를 찾아 해당 클래스로 Cast하고 아래 함수를 호출합니다. 교체 시 Remove Combat Layers에 기존 맵을 전달하고 참조를 지웁니다. 같은 키를 두 번 생성하는 중복 호출은 피하세요.
- 예시 슬롯은 Damage → SCUIDamageNumber (Z 40), Boss → SCUIBossEncounter (Z 10), Break → SCUIBreakGauge (Z 11), Warning → SCUILowHealth (Z 1)입니다. 같은 클래스를 서로 다른 키로 추가해 적·아군용 표시를 분리할 수 있습니다.
- Data Asset은 여러 인스턴스가 공유합니다. 플레이어별 변경은 다른 Theme으로 교체하거나 Theme을 비우고 Fallback을 수정합니다. Theme의 모든 필드가 모든 기능에 쓰이지는 않습니다.

## 12개 모듈과 호출 예시

### 1. Damage Number

모듈 및 위젯은 SCUIDamageNumber, 설정은 SCUIDamageNumberTheme입니다.

`ShowDamage(FVector WorldPoint, FText Value, bool bCritical)`

월드 좌표와 표시할 FText를 전달합니다. 회복·Miss는 별도 Theme 인스턴스로 분리할 수 있습니다.

### 2. Damage Direction Indicator

모듈 및 위젯은 SCUIDamageDirection, 설정은 SCUIDamageDirectionTheme입니다.

`ShowIncomingHit(FVector AttackerLocation)`

공격자 위치를 전달하면 카메라 Yaw 기준의 방향을 다시 계산합니다. Size.X는 표시 반경, Y는 화살표 크기입니다.

### 3. Enemy Health Bar

모듈 및 위젯은 SCUIEnemyHealth, 설정은 SCUIEnemyHealthTheme입니다.

`SetEnemyHealth(AActor* Enemy, float HealthRatio, FText Name, FVector WorldOffset)`

월드 오프셋은 cm 단위입니다. 머리 위에는 (0,0,120)부터 테스트하세요. 체력 0 또는 액터 소멸 시 제거합니다.

### 4. Boss Encounter

모듈 및 위젯은 SCUIBossEncounter, 설정은 SCUIBossEncounterTheme입니다.

`SetBossHealth(AActor* Boss, float HealthRatio, FText BossName)`

전투 시작 시 한 번 호출합니다. 이후 UpdateActiveBoss(Boss,Ratio)만 호출하면 이탈 후 재표시되지 않습니다.

### 5. Skill Cooldown

모듈 및 위젯은 SCUISkillCooldown, 설정은 SCUISkillCooldownTheme입니다.

`SetSkill(FName SkillId, float TotalSeconds, float RemainingSeconds, int32 Charges, UTexture2D* Icon)`

동일 SkillId 갱신. 즉시 사용 가능하면 RemainingSeconds=0, 충전 수를 숨기려면 Charges=-1입니다.

### 6. Buff & Debuff UI

모듈 및 위젯은 SCUIBuffDebuff, 설정은 SCUIBuffDebuffTheme입니다.

`SetStatus(FName StatusId, FText Name, UTexture2D* Icon, int32 Stacks, float Seconds, bool bDebuff)`

StatusId로 갱신·해제합니다. Seconds=0은 무기한입니다. 아이콘이 없으면 짧은 이름을 표시합니다.

### 7. Combo Counter

모듈 및 위젯은 SCUIComboCounter, 설정은 SCUIComboCounterTheme입니다.

`AddCombo(int32 Hits, FText Rank)`

적중할 때 Hits=1로 호출합니다. 등급은 게임에서 전달하며 마지막 입력 후 Duration이 지나면 초기화됩니다.

### 8. Low Health Warning

모듈 및 위젯은 SCUILowHealth, 설정은 SCUILowHealthTheme입니다.

`UpdateHealth(float HealthRatio)`

0보다 크고 Threshold 이하일 때 테두리가 깜박입니다. 0은 사망으로 보고 숨깁니다.

### 9. Break Gauge

모듈 및 위젯은 SCUIBreakGauge, 설정은 SCUIBreakGaugeTheme입니다.

`SetBreakGauge(float Ratio, bool bBroken, FText Caption)`

Ratio는 현재 채움 비율입니다. bBroken은 강조색 전환, Caption은 상태 문구입니다.

### 10. Skill Casting Bar

모듈 및 위젯은 SCUICastingBar, 설정은 SCUICastingBarTheme입니다.

`StartCast(FName CastId, FText SkillName, float TotalSeconds, float RemainingSeconds)`

남은 시간과 전체 시간을 초 단위로 넘깁니다. 중단 시 RemoveItem(CastId)을 호출합니다.

### 11. Combat Notification

모듈 및 위젯은 SCUICombatNotice, 설정은 SCUICombatNoticeTheme입니다.

`NotifyCombat(FText Message, bool bEmphasize)`

Perfect Dodge, Counter 등 텍스트를 전달합니다. 강조 여부로 색상과 글자 크기를 바꿉니다.

### 12. Interaction Prompt

모듈 및 위젯은 SCUIInteractionPrompt, 설정은 SCUIInteractionPromptTheme입니다.

`ShowPrompt(FText Action, FText KeyName, float HoldRatio, UTexture2D* Icon)`

대상 진입 시 키와 문구, 누름 진행률을 전달합니다. 이탈 시 ClearItems로 숨깁니다.

## 보스 카메라 연결

OnBossStarted에 카메라 전환을, OnItemRemoved에서 Id가 Boss일 때 기본 구도 복귀를 연결하세요. 교전 시작 시 SetBossHealth를 호출하고 사망 시 UpdateActiveBoss에 0을 전달합니다. 거리 검사는 표시 중 약 0.2초 간격으로 수행합니다. 기본값은 MaxDistance 3000cm, ExitDelay 2초입니다. MaxDistance 0은 거리 검사를 끕니다. 전투 강제 종료와 플레이어 사망 시 ClearItems를 호출합니다. 카메라 구도 변경과 재교전 판정은 게임에서 관리합니다.

## 공통 규칙

- 비율은 0~1입니다. 바의 가로·세로와 Offset은 UMG 로컬 단위, Anchor는 화면 좌상단 (0,0)부터 우하단 (1,1)까지입니다. 월드 투영을 쓰는 데미지 숫자와 적 HP는 Anchor 대신 투영 위치를 사용합니다. UI 크기와 행 위치는 대상 해상도에 맞춰 설정하세요.
- RemoveItem(Id)와 ClearItems로 취소합니다. Id가 없는 일회성 메시지는 같은 종류를 함께 지우려면 ClearItems를 사용합니다. 최대 항목 수가 넘으면 가장 오래된 항목부터 밀어내며 이 경우 제거 이벤트를 보내지 않습니다. 지속시간이 끝나거나 직접 지운 경우 OnItemRemoved를 보냅니다.
- 기존 디자인을 사용하려면 해당 위젯 클래스를 상속한 Widget Blueprint에서 Draw Default를 끄고 Items의 Label, Ratio, Icon, Lifetime, Age 등을 읽어 구성합니다. 자신의 로직으로 쿨타임을 보정할 때는 SetSkill을 다시 호출합니다. UI 시간은 위젯 Tick 기준이며 서버의 시전 시간과 자동으로 동기화하지 않습니다.
- GAS는 Attribute 변경이나 Gameplay Cue 등 프로젝트의 로컬 이벤트에서 호출하세요. 전용 서버에 UI를 생성하지 않습니다. 적 피아 구분, 시야 판정, 대상 탐색, 공격 판정, 스킬 실행, 상호작용 키 처리는 포함하지 않습니다.

## 선택 모듈만 빌드

Windows PowerShell에서 압축을 푼 플러그인 폴더에서 실행합니다.

```powershell
.\ExportModules.ps1 -Modules SCUIDamageNumber,SCUIBossEncounter -Destination C:\Temp\CombatSubset
```

출력된 SkotosCombatUI 폴더만 프로젝트 Plugins에 설치합니다. SCUICore는 자동 포함됩니다. 원본과 추출본을 동시에 설치하지 마세요. 선택하지 않은 클래스를 참조하는 프로젝트 에셋이 있으면 먼저 참조를 정리하세요. 기존 대상 폴더에는 덮어쓰지 않습니다.

C++에서 직접 사용할 경우 프로젝트 Build.cs에서 사용하는 모듈과 SCUICore, UMG를 의존성에 추가하세요.

```cpp
#include "SCUIDamageNumber.h"
// 로컬 PlayerController에서 한 번 생성하고 UPROPERTY로 참조를 보관합니다.
auto* Layer = CreateWidget<USCUIDamageNumber>(this, USCUIDamageNumber::StaticClass());
if (Layer && Layer->AddToPlayerScreen(40))
{
    Layer->ShowDamage(Hit.ImpactPoint, FText::AsNumber(2480), true);
}
```

## 프로젝트 적용 확인

PIE에서 두 로컬 화면의 좌표와 DPI, 보스 전투 이탈 후 HP 갱신, 연속 피격 시 MaxItems, 시전 취소 시 RemoveItem, 프리셋 교체 후 중복 표시 여부를 검사하세요. 모바일에서는 아이콘 크기와 줄 간격, 고정 슬롯 수를 실제 해상도에서 조절하세요.
