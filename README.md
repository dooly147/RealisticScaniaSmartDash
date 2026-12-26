# Realistic Scania Smart Dash (plugin)

[한국어](#한국어)

The plugin for the Euro Truck Simulator 2 mod **Realistic Scania Smart Dash**. It gives the dashboard what the game does not show by itself: the adaptive cruise distance, the vehicle ahead, lane keeping, axle weights and the windows on both sides.

You need both: the mod from the Steam Workshop and this plugin.

## Install

1. Close the game.
2. Download `RealisticScaniaSmartDash.dll` from **Releases**.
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

## Good to know

- It may not work with other Scania mods or dashboard mods. Just try it.
- Single player only.
- It works in the memory of the running game and changes no game files. After a game update some parts may stop until the plugin is updated.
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

# 한국어

유로 트럭 시뮬레이터 2 모드 **Realistic Scania Smart Dash**의 플러그인입니다. 게임이 원래 보여 주지 않는 것을 계기판에 보여 줍니다: 어댑티브 크루즈의 차간 거리, 앞차, 차선 유지, 축별 무게, 양쪽 창.

스팀 창작마당의 모드와 이 플러그인이 둘 다 필요합니다.

## 설치

1. 게임을 끕니다.
2. **Releases**에서 `RealisticScaniaSmartDash.dll`을 받습니다.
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

## 알아 두세요

- 다른 스카니아 모드나 계기판 모드와 함께 쓰면 안 될 수 있습니다. 직접 시험해 보세요.
- 싱글플레이 전용입니다.
- 실행 중인 게임의 메모리에서 작동하며 게임 파일은 바꾸지 않습니다. 게임이 업데이트되면 플러그인을 새로 낼 때까지 일부 기능이 멈출 수 있습니다.
- 게임이 앞에 있는 동안 자기 키를 기다립니다. 설정창이 열려 있는 동안에는 마우스와 키보드 입력이 게임으로 가지 않습니다.
- 게임을 켤 때 GitHub에서 최신 버전 번호를 한 번 확인합니다. 새 버전이 있으면 첫 화면에 작은 알림이 뜨고, 게임을 불러오면 사라집니다. 파일을 자동으로 받지는 않습니다. 설정창의 **Tell me about new versions**를 Off로 바꾸면 인터넷에 접속하지 않습니다.
- 설정은 `%LOCALAPPDATA%\LaneAssist_panels.txt`에 저장됩니다.
- 문제가 있으면 `Documents\Euro Truck Simulator 2\game.log.txt`에서 `[LaneAssist]`가 들어간 줄을 확인하세요.
