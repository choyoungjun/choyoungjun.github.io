# SKOTOS Red Dot · Unreal Engine 5.7

Gameplay Tag를 키로 사용하는 로컬 알림 시스템입니다. UMG 팔레트의 **SKOTOS → Red Dot**은 UWidget 기반 컴포넌트입니다. Tick과 별도 액터가 필요 없습니다.

## 설치와 예제

1. ZIP을 풀고 프로젝트의 Plugins/SkotosRedDot/SkotosRedDot.uplugin 위치를 확인합니다. 에디터를 종료한 뒤 Development Editor를 빌드하고 플러그인을 활성화합니다.
2. Project Settings → Gameplay Tags에 RedDot.Mail.Gift와 RedDot.Mail.System을 추가합니다. 부모 RedDot.Mail과 RedDot은 자동으로 구성됩니다.
3. Widget Blueprint의 Overlay 첫 자식으로 Button을, 마지막 자식으로 Red Dot을 배치합니다. 가로 오른쪽, 세로 위쪽으로 정렬합니다. Canvas에서는 Auto Size를 권장합니다. 부모가 Clip to Bounds이면 바깥쪽 배지가 잘릴 수 있습니다.
4. Watched Tag = RedDot.Mail, Include Children = true, Show Number = true, Max Number = 99로 설정합니다. Preview Count는 디자이너에서만 사용합니다. 점만 표시하려면 Show Number를 끄고 Diameter를 10으로 맞춥니다.
5. Create Widget에 Owning Player를 지정합니다. 해당 로컬 플레이어의 Get Red Dot Subsystem 노드에서 아래 순서로 호출합니다.

| Blueprint | Mail 배지 |
| --- | --- |
| Set Red Dot Count (RedDot.Mail.Gift, 3) | 3 |
| Set Red Dot Count (RedDot.Mail.System, 2) | 5 |
| Clear Red Dot (RedDot.Mail.Gift, false) | 2 |
| Clear Red Dot (RedDot.Mail, true) | 숨김 |

목록 항목을 재사용할 때 Watch Red Dot으로 태그와 자식 포함 여부를 바꿀 수 있습니다. 최초 생성 시 현재 값을 읽고 이후 On Red Dot Changed 이벤트에 반응합니다. 커스텀 위젯은 이 이벤트에서 Tag를 비교하고 Total을 사용하세요. 같은 값을 다시 쓰면 이벤트가 발생하지 않습니다. 이벤트 안에서 같은 값을 반복 증감시키지 마세요.

## 데이터 규칙

- Set은 해당 태그의 직접 수량을 교체합니다. Add는 증감량을 더합니다. 음수 결과는 0, 최대값은 INT32_MAX입니다. 유효하지 않은 태그는 무시합니다.
- 부모 합계는 직접 수량과 모든 자손 수량의 합입니다. 서버에서 받은 합계를 자식 수량과 함께 부모에 기록하면 중복됩니다. 직접 수량만 조회하려면 Get Red Dot Count의 Include Children을 끕니다.
- Clear의 Include Children 기본값은 false입니다. 로그아웃과 계정 변경 시 Reset Red Dots를 호출합니다. 상태는 LocalPlayer 수명 동안 유지하며 저장, 서버 복제, 읽음 판정은 게임에서 담당합니다. 게임 스레드에서 사용하세요.
- 화면 예제 [SKOTOS Lab](https://choyoungjun.github.io/skotos-lab/#red-dot)

## C++

게임 모듈 Build.cs 의존성에 SkotosRedDot, GameplayTags를 추가합니다.

```cpp
#include "Engine/LocalPlayer.h"
#include "RedDotSubsystem.h"

void UpdateGiftBadge(ULocalPlayer* Player, int32 Unread)
{
    if (auto* Dots = ULocalPlayer::GetSubsystem<URedDotSubsystem>(Player))
    {
        const auto Gift = FGameplayTag::RequestGameplayTag(TEXT("RedDot.Mail.Gift"));
        Dots->SetRedDotCount(Gift, Unread);
    }
}
```
