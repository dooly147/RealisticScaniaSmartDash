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
