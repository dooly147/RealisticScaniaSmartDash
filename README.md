# Realistic Scania Smart Dash (plugin) &emsp; [DOWNLOAD ➜](https://github.com/dooly147/RealisticScaniaSmartDash/releases/latest/download/RealisticScaniaSmartDash.dll)




[한국어 설명](#한국어)

The plugin for the Euro Truck Simulator 2 mod **Realistic Scania Smart Dash**. It gives the dashboard what the game does not show by itself: the adaptive cruise distance, the vehicle ahead, lane keeping, axle weights, the height of the suspension, a driving score, damage and wear, and the windows on both sides.

You need both: the mod from the Steam Workshop and this plugin.

## Install

1. Close the game.
2. Download [`RealisticScaniaSmartDash.dll`](https://github.com/dooly147/RealisticScaniaSmartDash/releases/latest/download/RealisticScaniaSmartDash.dll).
3. Put it in `Steam\steamapps\common\Euro Truck Simulator 2\bin\win_x64\plugins`. If there is no `plugins` folder, make one.
4. Turn on the mod in the Mod Manager.
5. Start the game and press **OK** when it asks about SDK features.

To remove it, close the game and delete the file.

## Keys

| Key | What it does |
| --- | --- |
| `Shift + F10` | Open and close the settings |
| `[` | Next window on the left |
| `]` | Next window on the right |

All keys can be changed in the settings window.

## Driving score

Choose **Driving score** for the left or right window. Each time you get up to five stars; the per cent are the average of the last 20 and stay when you quit the game.

| Sign | What gives a high score |
| --- | --- |
| Hill driving | The foot is off the accelerator on a downhill, and the truck rolls |
| Brake use | Braking gently; slowing down with the retarder first gives a little extra |
| Anticipation | Rolling for a while before the foot brake is used |

When the green light blinks, lift off the accelerator. While it stays on, you are being scored. It comes on shortly before a downhill starts, on the roads of the base game and its map DLCs. On roads of map mods it comes on when the downhill begins.

Downhills on cruise control and emergency braking are not rated.

### Scoring guide

Each time you get 1 to 5 stars, in half steps. 5 stars are 100 %, 1 star is 20 %.

#### Brake use

Only the hardest moment counts each time you brake.

| Speed lost in one second | Stars |
| --- | --- |
| up to 7 km/h | 5 |
| 10 km/h | 4 |
| 12 to 13 km/h | 3 |
| 15 km/h | 2 |
| 18 km/h or more | 1 |

It is a little more forgiving below 30 km/h and a little stricter above 60 km/h. Loaded or empty, press the pedal gently.

**Bonus** (never more than 5 stars in total)

| What you do | Stars |
| --- | --- |
| Slow down enough with the retarder or engine brake first, then use the pedal | +1 |
| The same, but only half as much | +0.5 |
| The automatic retarder or engine brake is on (only from 3 stars) | +0.5 |
| Slow down only with the retarder or engine brake, no pedal | 5 stars for brake use and anticipation |

The automatic systems give +0.5 at most. For the full star you have to use the retarder or engine brake yourself.

**Speed to lose with the retarder**

It does not matter how fast you were. It depends on the total weight (truck + trailer + cargo). The engine brake counts in the same way.

**1. Retarder first, then the foot brake:** the bonus is added to your foot brake score.

| Total weight | +1 | +0.5 |
| --- | --- | --- |
| 15 t or less (empty) | 16 km/h | 8 km/h |
| 20 t | 12 km/h | 6 km/h |
| 30 t | 8 km/h | 4 km/h |
| 40 t | 6 km/h | 3 km/h |

Example: total weight 15 t, 80 km/h. Slow down to 64 km/h with the retarder, then use the foot brake: +1.

This +1 is added to the stars from the first table, "Speed lost in one second". For example, if you slow down by 16 km/h with the retarder and then lose 10 km/h in one second with the foot brake, you get 4 + 1 = 5 stars.

**2. No foot brake at all:** slow down by this much and you get 5 stars.

| Total weight | 5 stars |
| --- | --- |
| 15 t or less (empty) | about 10 km/h |
| 20 t | about 8 km/h |
| 30 t or more | about 5 km/h |

Example: total weight 15 t, 80 km/h. Slow down to 70 km/h with the retarder, then accelerate again without using the foot brake: 5 stars.

**When is it rated?** You have to slow down by at least this much. Hard braking (about 11 km/h or more in one second) always counts.

| Speed before braking | Slow down by at least |
| --- | --- |
| up to 25 km/h | 5 km/h |
| up to 40 km/h | 6 km/h |
| up to 60 km/h | 7 km/h |
| up to 80 km/h | 8 km/h |
| above 80 km/h | 10 km/h |

- Below 15 km/h, for example at the cargo base, gentle stops are not rated, but a hard stop is.
- In a traffic jam, gentle braking is rated only once. It is rated again after you have driven faster than 40 km/h.
- Letting go of the pedal and pressing it again within 2.5 seconds counts as braking once.

#### Anticipation

How long the truck rolls before you use the foot brake. The faster you are and the harder you brake, the earlier you have to lift off. For 5 stars, roll for this long:

| How hard you brake | 30 km/h | 50 km/h | 80 km/h |
| --- | --- | --- | --- |
| 7 km/h in one second | 2 s | 2.5 s | 3 s |
| 10 km/h in one second | 3 s | 3.5 s | 4.5 s |
| 15 km/h in one second | 4 s | 5 s | 5 s |

- Half of that time gives 3 stars. Going straight from the accelerator to the brake gives 1 star.
- You never need more than 5 seconds.
- Long and very gentle braking gives at least 3 stars.
- With cruise control, the time starts when it is turned off.
- If you use the retarder or engine brake before the pedal, less than half of that time counts here.
- It is not rated when a vehicle has just cut in front of you.

#### Hill driving

Rated from 40 km/h. When the green light blinks, lift off the accelerator within 3 seconds and let the truck roll.

| On the way down | Stars |
| --- | --- |
| Rolling at least 90 % of the time | 5 |
| Rolling about half of the time | 3 |
| Lifting off too late, or accelerating again for 3 seconds | 3 at most |
| Never lifting off | 1 |

- If you are well below the speed limit you may accelerate. That time does not count.
- With cruise control on, the light blinks too. Turn it off and let the truck roll to get stars. If you leave it on, you lose nothing.
- Very short downhills, sharp bends and exits can only give you a good score, never a bad one.

#### Tips

- **Keyboard:** a key is either fully pressed or not, so gentle braking is hard. Slowing down only with the retarder or engine brake is the best way.
- **Automatic retarder:** it makes the brakes stronger, so press the pedal even more gently.

#### How it was made

The driving score is based on Scania's public patents and information. I fitted a realistic scoring system to the speeds and road lengths in the game. It also adjusts automatically to the weight of your truck, trailer and cargo.

## Damage and wear

Choose **Damage and wear** for the left or right window. The rows are the truck, the trailer and the cargo.

| Sign | Meaning |
| --- | --- |
| Wrench | Damage; a repair takes it away |
| Arrow | Permanent wear; only new parts help |
| Wheel | Tyre wear |

Yellow is damage from 1 % and wear from 10 % (tyres 20 %). Red is damage above 15 % (cargo 10 %) and wear from 30 %. All numbers come from the game and show the worst part, as in the workshop. The Route Advisor adds damage and wear together and leaves out the tyres, so its number is different.

## Settings window

`Shift + F10` opens it. There you can:

- choose what the left and right windows show;
- choose the text size and the size of the minimal page (Normal, Medium or Large);
- choose the lowest speed for cruise control (30, 25, 20 or 15 km/h) and what happens if you set it lower: it turns off or stays there;
- choose the lowest speed for lane keeping (55, 50, 40 or 30 km/h);
- change the keys;
- click **Driving score** to read what each sign means and to reset the score (only from the driver's seat);
- turn the note about new versions on or off.

It uses the display language of your Windows (16 languages).

The plugin only lowers the speed from which cruise control and lane keeping can be used. Everything else works as in the original game. If your speed drops below the lowest speed with cruise control on, please brake yourself: the game may switch it off and release the brakes.

## Good to know

- It may not work with other Scania mods or dashboard mods. Just try it.
- Made for single player. It can also be used in Convoy if the host turns on optional mods, but I only tested that alone. Feedback is welcome.
- It works in the memory of the running game and changes no game files. After a game update some parts may stop working.
- While the game is in front it listens for its own keys, and while the settings window is open it keeps the mouse and keyboard from the game.
- When the game starts it asks GitHub once for the number of the newest version. If there is a newer one, a small note stays on the first screen until you start to load your game. Nothing is downloaded by itself. You can turn this off in the settings (**Tell me about new versions**), and then it does not go online at all.
- Your choices are saved in `%LOCALAPPDATA%\LaneAssist_panels.txt`.
- If something does not work, look for lines with `[LaneAssist]` in `Documents\Euro Truck Simulator 2\game.log.txt`.

## Build

You need Zig (or another C++17 compiler for Windows) and the headers of the SCS Telemetry SDK.

```
zig c++ -target x86_64-windows-gnu -std=c++17 -I<scs-sdk>/include -O2 -shared -s -o RealisticScaniaSmartDash.dll source/LaneAssist.cpp -lgdiplus -lgdi32 -luser32 -lwinhttp -lshell32 -lole32
```

---

## Donate

[![Donate](https://img.shields.io/badge/Donate-PayPal-0070BA?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/ncp/payment/5RLNZRNZ3BE3W)

The mod and plugin are free. Donations are optional.

# 한국어

유로 트럭 시뮬레이터 2 모드 **Realistic Scania Smart Dash**의 플러그인입니다. 게임이 원래 보여 주지 않는 것을 계기판에 보여 줍니다: 어댑티브 크루즈의 차간 거리, 앞차, 차선 유지, 축별 무게, 서스펜션 높이, 주행 점수, 손상과 마모, 양쪽 창.

스팀 창작마당의 모드와 이 플러그인이 둘 다 필요합니다.

## 설치

1. 게임을 끕니다.
2. [`RealisticScaniaSmartDash.dll`](https://github.com/dooly147/RealisticScaniaSmartDash/releases/latest/download/RealisticScaniaSmartDash.dll)을 받습니다.
3. `Steam\steamapps\common\Euro Truck Simulator 2\bin\win_x64\plugins`에 넣습니다. `plugins` 폴더가 없으면 새로 만드세요.
4. 모드 관리자에서 모드를 켭니다.
5. 게임을 켜고, SDK 기능을 쓰겠냐고 물으면 **확인**을 누릅니다.

지우려면 게임을 끄고 파일을 삭제하면 됩니다.

## 키

| 키 | 기능 |
| --- | --- |
| `Shift + F10` | 설정창 열기, 닫기 |
| `[` | 왼쪽 창 바꾸기 |
| `]` | 오른쪽 창 바꾸기 |

모든 키는 설정창에서 바꿀 수 있습니다.

## 주행 점수

왼쪽이나 오른쪽 창에서 **주행 점수**를 고르면 나옵니다. 그때그때 별을 다섯 개까지 받습니다. %는 최근 20번의 평균이고, 게임을 꺼도 남습니다.

| 그림 | 점수가 높은 경우 |
| --- | --- |
| 언덕 운전 | 내리막에서 액셀을 떼고 굴러 내려갈 때 |
| 브레이크 사용 | 부드럽게 밟을 때. 리타더로 먼저 속도를 줄이면 조금 더 받습니다 |
| 예측 운전 | 풋브레이크를 밟기 전에 액셀을 떼고 오래 굴러갈 때 |

초록불이 깜빡이면 액셀을 놓으세요. 계속 켜져 있으면 채점 중입니다. 게임 기본 지도와 지도 DLC의 도로에서는 내리막이 시작되기 조금 전에 켜집니다. 지도 모드의 도로에서는 내리막이 시작될 때 켜집니다.

크루즈로 내려가는 언덕과 긴급 제동은 채점하지 않습니다.

### 채점 기준표

별은 1개부터 5개까지 반 개 단위로 매깁니다. 5개면 100 %, 1개면 20 %입니다.

#### 브레이크 사용

브레이크를 밟는 동안 속도가 가장 급하게 떨어진 순간으로 점수를 매깁니다.

| 1초 동안 줄어든 속도 | 별 |
| --- | --- |
| 7km/h 이하 | 5개 |
| 10km/h | 4개 |
| 12~13km/h | 3개 |
| 15km/h | 2개 |
| 18km/h 이상 | 1개 |

30km/h 이하 저속에서는 조금 후하게, 60km/h가 넘으면 조금 깐깐하게 봅니다. 짐이 있든 공차든 부드럽게 밟는 게 핵심입니다.

**보너스** (보너스를 받아도 최대 5개)

| 조건 | 별 |
| --- | --- |
| 리타더나 엔진 브레이크로 충분히 감속한 뒤 페달을 밟음 | +1개 |
| 위 기준의 절반만 감속한 뒤 페달을 밟음 | +0.5개 |
| 자동 리타더나 자동 엔진 브레이크가 켜져 있음 (별 3개 이상일 때) | +0.5개 |
| 풋브레이크를 안 밟고 리타더나 엔진 브레이크로만 감속 | 브레이크 사용, 예측 운전 모두 5개 |

자동으로는 최대 +0.5개까지만 받습니다. +1개를 받으려면 직접 조작해야 합니다.

**리타더로 줄여야 하는 속도**

달리던 속도와는 상관없고, 총중량(트럭 + 트레일러 + 짐)에 따라 달라집니다. 엔진 브레이크도 똑같이 인정됩니다.

**1. 리타더로 줄인 다음 풋브레이크도 밟을 때:** 풋브레이크 점수에 보너스가 더해집니다.

| 총중량 | +1개 | +0.5개 |
| --- | --- | --- |
| 15t 이하 (공차) | 16km/h | 8km/h |
| 20t | 12km/h | 6km/h |
| 30t | 8km/h | 4km/h |
| 40t | 6km/h | 3km/h |

예: 총중량 15t으로 80km/h로 달리다가 리타더로 64km/h까지 줄인 뒤 풋브레이크를 밟으면 +1개입니다.

이 +1개는 맨 위 "1초 동안 줄어든 속도" 표에서 받은 별에 추가되는 점수입니다. 예를 들어 리타더로 16km/h를 줄인 후 풋브레이크로 1초에 10km/h를 줄였다면 4개 + 1개 = 5개입니다.

**2. 풋브레이크를 끝까지 안 밟을 때:** 아래만큼만 줄이면 바로 별 5개입니다.

| 총중량 | 별 5개 |
| --- | --- |
| 15t 이하 (공차) | 약 10km/h |
| 20t | 약 8km/h |
| 30t 이상 | 약 5km/h |

예: 총중량 15t으로 80km/h로 달리다가 리타더로 70km/h까지 줄이고, 풋브레이크 없이 다시 액셀을 밟으면 별 5개입니다.

**채점되는 최소 감속량**

살짝 줄인 정도로는 채점하지 않습니다. 단, 급브레이크(1초에 약 11km/h 이상)는 무조건 채점합니다.

| 감속 전 속도 | 최소 감속량 |
| --- | --- |
| 25km/h 이하 | 5km/h |
| 40km/h 이하 | 6km/h |
| 60km/h 이하 | 7km/h |
| 80km/h 이하 | 8km/h |
| 80km/h 초과 | 10km/h |

- 상하차지처럼 15km/h도 안 되는 저속에서는 부드럽게 서면 채점하지 않고, 급하게 서면 채점합니다.
- 정체 구간에서는 부드러운 제동을 한 번만 채점합니다. 40km/h를 넘겨 달리고 나면 다시 채점합니다.
- 페달에서 발을 뗐다가 2.5초 안에 다시 밟으면 한 번의 제동으로 칩니다.

#### 예측 운전

브레이크를 밟기 전에 액셀을 떼고 얼마나 굴러갔는지를 봅니다. 속도가 빠를수록, 브레이크를 세게 밟을수록 더 일찍 발을 떼야 합니다. 별 5개를 받으려면 아래 시간만큼 굴러가면 됩니다.

| 브레이크 세기 | 30km/h | 50km/h | 80km/h |
| --- | --- | --- | --- |
| 1초에 7km/h 감속 | 2초 | 2.5초 | 3초 |
| 1초에 10km/h 감속 | 3초 | 3.5초 | 4.5초 |
| 1초에 15km/h 감속 | 4초 | 5초 | 5초 |

- 절반만 채우면 3개, 액셀을 밟다가 바로 브레이크를 밟으면 1개입니다.
- 아무리 길어도 5초면 충분합니다.
- 아주 살살, 길게 밟으면 최소 3개는 나옵니다.
- 크루즈로 달리고 있었다면 크루즈가 꺼진 순간부터 시간을 잽니다.
- 굴러가는 동안 리타더나 엔진 브레이크를 쓴 시간은 절반도 인정되지 않습니다.
- 앞에 갑자기 차가 끼어든 경우는 채점하지 않습니다.

#### 언덕 운전

40km/h 이상으로 달릴 때 채점합니다. 초록불이 깜빡이면 3초 안에 액셀에서 발을 떼고 굴러 내려가세요.

| 내리막에서 | 별 |
| --- | --- |
| 90 % 이상 굴러감 | 5개 |
| 절반쯤 굴러감 | 3개 |
| 발을 늦게 뗐거나, 중간에 3초 이상 액셀을 밟음 | 최대 3개 |
| 끝까지 액셀을 밟음 | 1개 |

- 제한속도보다 한참 느릴 때는 액셀을 밟아도 감점되지 않습니다.
- 크루즈 중에도 초록불이 깜빡입니다. 크루즈를 끄고 굴러가면 별을 받고, 그냥 둬도 감점은 없습니다.
- 아주 짧은 내리막이나 급커브, 나들목에서는 점수가 잘 나왔을 때만 반영합니다.

#### 팁

- **키보드:** 키보드는 살살 밟는 게 안 돼서 브레이크 점수가 잘 안 나옵니다. 페달 대신 리타더나 엔진 브레이크로만 감속하는 게 가장 좋습니다.
- **자동 리타더:** 켜 두면 브레이크가 훨씬 잘 듣기 때문에 페달을 더 섬세하게 밟아야 합니다.

#### 제작 배경

점수 평가표는 공개된 스카니아 특허와 정보를 토대로 만들었습니다. 현실적인 평가 방식을 게임 속 속도와 도로 길이에 맞게 재구성했고, 트럭과 트레일러, 짐의 하중에 따라 기준이 자동으로 계산됩니다.

## 손상과 마모

왼쪽이나 오른쪽 창에서 **손상과 마모**를 고르면 나옵니다. 트럭, 트레일러, 짐 세 줄입니다.

| 그림 | 뜻 |
| --- | --- |
| 렌치 | 대미지. 수리하면 없어집니다 |
| 화살표 | 영구 마모. 부품을 교체해야 없어집니다 |
| 바퀴 | 타이어 마모 |

노랑은 대미지 1 %, 마모 10 %(타이어 20 %)부터이고, 빨강은 대미지 15 %(짐 10 %) 초과, 마모 30 %부터입니다. 숫자는 모두 게임 값이고, 정비소에 나오는 부품 중 제일 나쁜 것을 보여 줍니다. 어드바이저는 대미지와 마모를 더하고 타이어는 빼기 때문에 숫자가 다릅니다.

## 설정창

`Shift + F10`으로 엽니다. 설정창에서는 다음을 할 수 있습니다.

- 왼쪽 창과 오른쪽 창에 띄울 내용 고르기
- 글씨 크기와 미니멀 화면 크기 고르기 (기본, 중간, 크게)
- 크루즈 최저 속도 고르기 (30, 25, 20, 15km/h), 더 내리면 꺼질지 유지할지 고르기
- 차선 유지 최저 속도 고르기 (55, 50, 40, 30km/h)
- 키 바꾸기
- **주행 점수**를 눌러 그림마다 무슨 뜻인지 보고, 점수 초기화하기 (초기화는 운전석에서만)
- 새 버전 알림 켜기와 끄기

윈도우 표시 언어에 맞춰 나옵니다. (16개 언어)

플러그인은 크루즈와 차선 유지를 쓸 수 있는 최저 속도만 낮춥니다. 나머지는 모두 게임 순정 그대로입니다. 크루즈를 켠 채 최저 속도 아래로 떨어지면 직접 브레이크를 밟아 주세요. 게임이 크루즈를 끄면서 브레이크도 놓을 수 있습니다.

## 알아 두세요

- 다른 스카니아 모드나 계기판 모드와 함께 쓰면 안 될 수 있습니다. 직접 시험해 보세요.
- 싱글플레이용입니다. 방장이 "선택형 MOD 사용"을 켜면 콘보이에서도 쓸 수 있지만, 혼자서만 시험해 봐서 피드백이 필요합니다.
- 실행 중인 게임의 메모리에서 작동하며 게임 파일은 바꾸지 않습니다. 게임이 업데이트되면 일부 기능이 멈출 수 있습니다.
- 게임이 앞에 있는 동안 자기 키를 기다립니다. 설정창이 열려 있는 동안에는 마우스와 키보드 입력이 게임으로 가지 않습니다.
- 게임을 켤 때 GitHub에서 최신 버전 번호를 한 번 확인합니다. 새 버전이 있으면 첫 화면에 작은 알림이 뜨고, 게임을 불러오면 사라집니다. 파일을 자동으로 받지는 않습니다. 설정창에서 새 버전 알림을 끄면 인터넷에 접속하지 않습니다.
- 설정은 `%LOCALAPPDATA%\LaneAssist_panels.txt`에 저장됩니다.
- 문제가 있으면 `Documents\Euro Truck Simulator 2\game.log.txt`에서 `[LaneAssist]`가 들어간 줄을 확인하세요.

## 후원

[♥ 든든한 밥한끼 ♥](https://www.paypal.com/ncp/payment/5RLNZRNZ3BE3W)

모드와 플러그인은 무료이고, 후원은 선택입니다.
