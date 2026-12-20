# Multi Profile

[English](#english) · [한국어](#한국어)

## English

> **Korean names** · Enable Korean Text API for Korean profile names. Open **Geode → Korean Text API → Settings → Korean Font**, choose a font, and press **Apply**. Reopen Multi Profiles to see it. Select **Preview Fonts** to compare samples.

> **Using a development build with the old ID?** Close the game and move `local.multi_profile.geode` out of the mods folder before installing `ytlaw80.multi_profile.geode`. Keep only one copy enabled. Your profiles stay in the same `MultiProfile` folder.

**Manage separate Geometry Dash accounts, progress, and created levels on one device.** Keep your existing save in **Main** and use a different account and mod settings in a practice profile.

`v1.0.2` · `ytlaw80.multi_profile` · Geometry Dash 2.2091 · Geode 6.1.0

> **Profiles switch when the game restarts.** Pressing `Select` schedules the switch. After restarting, check that `Playing` appears on the profile you chose.

### Installation

Close the game completely and back up the **entire save folder** listed below to a separate location. If you already use the mod, include the `MultiProfile` folder so you can recover additional profiles and items in Trash. Keep the backup private because it may contain login information.

| Platform | Save folder to back up | Where to install the mod |
| --- | --- | --- |
| Windows x64 | `%LOCALAPPDATA%\GeometryDash` | `geode\mods` inside the Geometry Dash installation folder in Steam |
| Apple Silicon Mac | `~/Library/Application Support/GeometryDash/` | `Geometry Dash.app/Contents/geode/mods/` |
| iOS arm64 · Android ARM 32-bit or 64-bit | `save/` in the active launcher's data folder | `game/geode/mods/` in the same data folder |

1. If you downloaded a ZIP bundle, extract it once to get `ytlaw80.multi_profile.geode`. **Leave the .geode file intact.** Install either the mobile package or the universal package.
2. For Korean profile names, put `ytlaw80.korean_text.geode` in the same folder and enable both mods. Multi Profile alone is enough for English names.
3. Open **Settings → Account → More → Multi Profiles**. You can also open this menu as a guest.

### Create your first profile

Use a practice profile to check that your saves stay separate from Main.

1. Press **Add Profile**, enter `Practice` or `연습용`, and press **Create**. Your current profile stays active.
2. Press **Select** on the new row. Look for **Next launch** and the **Restart** button at the bottom center of the window.
3. Finish playing or editing, return to the main menu, and press **Restart**. The game restarts without another prompt. If your launcher does not reopen it, close the game completely and start it yourself.
4. Check that the new profile says **Playing**. Before signing in or syncing with the cloud, create and save a test level.
5. Restart once to check that the level is still there. Then choose **Main → Select → Restart** and check that the test level is absent from Main.

**To cancel a switch**, press **Select** on the `Playing` row before restarting. Closing the list preserves the selection. The blue **i** in the upper-right corner opens tips for the current screen.

### What changes between profiles?

| Data | How a new profile handles it |
| --- | --- |
| Game account, progress, and created levels | Starts with a fresh local save. |
| Mod settings, saved values, and user resources in standard Geode folders | Copies Main's data once, **the first time you launch the profile**. Each profile saves later changes independently. |
| VERSUS | Keeps preferences such as HUD layout, music volume and low detail mode. New profiles start without Main's VERSUS sign-in, titles, cosmetics or account caches. Previously initialized profiles are unchanged. |
| Installed mods, which mods are enabled, and Geode loader settings | Shared across all profiles. |
| Online accounts and cloud saves | Signing in to the same account gives both profiles access to the same server data. Check the account and profile before using cloud Save or Load. |

The first copy can take time and disk space if you have many resources. Let it finish before closing the game. Device-wide settings and files that mods store outside standard folders may remain shared. Geode may reinstall bundled resources when a mod updates.

**On mobile**, iOS and Android profiles share the temporary platformer record in `CCPlatformerSave.dat`. Save and exit any active platformer session before switching.

### Read the list and rename profiles

Each row shows a display name, permanent profile ID, account name, and cube icon. The counters show **stars, moons, diamonds, and demons beaten**, from left to right. Inactive profiles show their last recorded preview.

| Label | Meaning |
| --- | --- |
| **Playing** | The active profile. |
| **Next launch** | The profile selected for the next game launch. |
| **Guest** / **Signed in** | Guest means you are signed out. Signed in means your account name is unavailable. |
| **No preview yet** | This profile has no saved preview. Launch it and reach the main menu to refresh the preview. |
| **Check!** | The mod could not verify the mobile save paths. Follow the troubleshooting steps below. |

Use **Rename → Save** to change a display name immediately, including Main's. The account name, profile ID, and save folder stay the same.

- Names can contain **1–20 characters** after trimming leading and trailing spaces. Use English letters, digits, spaces, `-`, `_`, and `.`. Names that differ only in letter case count as duplicates. `Main` is reserved for the original profile.
- Enable **Korean Text API v1.0.0** to use Hangul, kana, and supported Han characters. Each Hangul syllable counts as one character. Emoji are unsupported.
- If the API is off or its fonts cannot load, names that need those fonts appear as `Main` or a slot label such as `Slot 1`. Editing those names is temporarily disabled. **Your saved names stay intact.** Enable the API and restart to see them again.

| Platform | How to enter a Korean name |
| --- | --- |
| Mac | Press **IME** in **Add Profile** or **Rename**. Enter the name in the system editor, press **OK**, then press **Create** or **Save**. |
| Windows | Also enable [IME Input](https://github.com/altalk23/IMEInput) (`alk.ime-input` v1.0.5). If a character is still being composed, press Enter to commit it before saving. |
| iOS · Android | Confirm the text with the device keyboard before saving. Composition behavior varies by keyboard and launcher. |

### Reorder, delete, and restore profiles

Press **Manage Profiles** and use the arrows on the left to move profiles. The order saves immediately. Profile IDs and the next launch selection stay the same. Press **Done** to return to the regular list.

| Action | Steps | Result |
| --- | --- | --- |
| Move to Trash | **Delete → Check the name and ID → Delete** | Moves the save and mod data together. The files still occupy disk space. |
| Restore | **Trash icon at the bottom left → Restore** | Restores the original ID. If the name is taken, the mod adds a suffix such as `-2`. Restoration stops if a folder already uses that ID. |
| Delete permanently | **Trash → Erase → Check the name and ID → Erase** | Permanently removes the profile's local saves, created levels, and mod data. **You cannot undo this action.** |

**Locked** protects Main, the active profile, and the profile selected for the next launch. Main cannot be deleted. To delete another active profile, switch away from it first. To delete a profile scheduled for the next launch, cancel the switch first.

Erasing a profile leaves your server account and cloud data intact. Keep the game open until deletion finishes.

### Troubleshooting

| Symptom | What to do |
| --- | --- |
| **Restart** is missing | Leave Trash and press **Select** on a different profile. |
| **Check!** appears on mobile | Pause sign-in, level editing, and cloud sync. Select Main and restart. If the warning persists, disable the mod and check your backup. |
| **Could not load the mod profile** | Main is active again. Check free disk space, folder permissions, and the Geode logs. |
| **Not all mod settings loaded** | Some settings failed to load. Check the Geode logs and restart the game. |
| The game will not open, so you cannot select Main | Close the game and back up your saves. Move only `MultiProfile/next` out of the folder, then relaunch. Leave the slot folders in place. |

#### Find the files to back up

Paths below are relative to the save folder. `N` is the permanent ID shown in the profile list.

| Path | Contents |
| --- | --- |
| `CCGameManager.dat`, `CCLocalLevels.dat`, and `CCPlatformerSave.dat` if present | Main's progress, created levels, and platformer record |
| `MultiProfile/slot-N/` | Additional profile's save, display name, and preview |
| `MultiProfile/slot-N/geode/` | Mod saves in `mods`, settings in `config`, persistent data in `persistent`, and resources in `resources` |
| `MultiProfile/Trash/slot-N/` | Entire profile held in Trash |
| `MultiProfile/next`, `MultiProfile/order.txt` | Next launch selection and display order |
| `MultiProfile/main-name.txt`, `MultiProfile/main-preview-v1.txt` | Main's display name and preview |

On Windows, the game writes to the selected profile's folder, so downloaded music may also be stored separately. On Mac, the mod separates the two primary save files and the platformer save path. Profiles do not sync automatically between devices.

### Build from source

Korean Text API is **optional at runtime**. **At compile time**, Multi Profile needs both `Text.hpp` to process saved names and `API.hpp` to look up the API at runtime. Place the two projects in the same parent directory or use the API package's `include` folder. For a custom path, set the CMake cache variable `KOREAN_TEXT_INCLUDE` and, when cross-compiling for Windows, the environment variable of the same name.

```sh
cd ~/Source/MultiProfile
./build.sh all
```

- On a configured Mac, `all` produces `build/ytlaw80.multi_profile.geode` and `mobile` produces `build/mobile/ytlaw80.multi_profile.geode`. Other targets are `mac`, `windows`, `ios`, `android`, `android32`, and `android64`. Install the package and launch the game separately.
- Prepare `.deps` with Geode SDK 6.1.0, bindings at `c6ebc0888048bebfb55dabb91b9676604317208e`, Codegen, the CPM cache, and platform tools. The source ZIP excludes the cache. Mac and iOS builds use Xcode. Android uses NDK r29. Windows cross-compilation uses Python 3, Clang, Rust's lld-link, and Windows headers and libraries.
- On a Windows PC, install the Visual Studio x64 C++ tools, Git, and CMake, and make sure the SDK includes `Geode.lib`. Set `GEODE_SDK` and `GEODE_BINDINGS_REPO_PATH`, then run `.\build-windows.ps1` in PowerShell.

#### Test coverage

Native Mac tests and Windows x64 tests under Wine covered creating 16 profiles, name validation, ordering, scheduling switches, path separation, initial copying and retries, previews, deletion, and restoration. Mobile path tests used temporary data. On-device switching, actual game saves, in-game Korean input, cloud sync, compatibility with other mods, and native Windows builds still need verification.

---

### License

Copyright © 2026 ytlaw80. [Read the custom license](LICENSE.txt). Keep the original credit and license when redistributing. Commercial use of unmodified releases is allowed. Modified versions are for noncommercial use unless the author gives separate written permission. Independent programs may use the unchanged API commercially.

## 한국어

> **한글 이름** · 한글 프로필 이름을 쓰려면 Korean Text API를 켜세요. **Geode → Korean Text API → 설정 → Korean Font**에서 글꼴을 고르고 **Apply**를 누른 뒤 Multi Profiles 창을 다시 여세요. **Preview Fonts**로 글꼴별 한글 예시를 비교할 수 있습니다.

> **이전 ID의 개발용 빌드를 사용한 경우** 게임을 종료하고 `local.multi_profile.geode`를 mods 폴더 밖으로 옮긴 뒤 `ytlaw80.multi_profile.geode`를 설치하세요. 두 버전을 동시에 활성화하지 마세요. 기존 프로필은 같은 `MultiProfile` 폴더를 사용합니다.

**Geometry Dash의 계정과 진행도, 제작 레벨을 한 기기에서 프로필별로 관리하세요.** 평소 쓰던 세이브는 **Main**에 두고, 연습용 프로필에서는 다른 계정과 모드 설정을 사용할 수 있습니다.

`v1.0.2` · `ytlaw80.multi_profile` · Geometry Dash 2.2091 · Geode 6.1.0

> **프로필은 게임을 다시 시작할 때 바뀝니다.** `Select`를 누른 뒤에도 지금 플레이 중인 프로필은 그대로입니다. 재실행 후 `Playing`이 원하는 프로필에 표시되는지 확인하세요.

### 설치하기

게임을 완전히 종료하고 아래 표의 **세이브 폴더 전체**를 별도 위치에 백업하세요. 기존 사용자라면 `MultiProfile` 폴더까지 포함해야 휴지통과 추가 프로필도 복구할 수 있습니다. 백업에 로그인 정보가 들어 있을 수 있으니 다른 사람에게 보내지 마세요.

| 환경 | 백업할 세이브 폴더 | 모드 설치 위치 |
| --- | --- | --- |
| Windows x64 | `%LOCALAPPDATA%\GeometryDash` | Steam의 Geometry Dash 설치 폴더 아래 `geode\mods` |
| Apple Silicon Mac | `~/Library/Application Support/GeometryDash/` | `Geometry Dash.app/Contents/geode/mods/` |
| iOS arm64 · Android ARM 32/64비트 | 현재 런처 데이터 폴더의 `save/` | 같은 데이터 폴더의 `game/geode/mods/` |

1. 배포용 ZIP을 받았다면 한 번 풀어 `ytlaw80.multi_profile.geode`를 꺼냅니다. **.geode 파일 자체는 풀지 마세요.** 모바일용과 통합본 중 하나만 설치합니다.
2. 한글 이름을 쓰려면 `ytlaw80.korean_text.geode`도 같은 폴더에 넣고 두 모드를 활성화하세요. 영문 이름만 쓰면 Multi Profile 하나로 충분합니다.
3. 게임을 열고 **설정 → Account → More → Multi Profiles**로 이동하세요. 게스트 상태에서도 열 수 있습니다.

### 첫 프로필 만들기

연습용 프로필을 만든 뒤 Main과 세이브가 분리되는지 확인하는 순서입니다.

1. **Add Profile**을 누르고 `Practice` 또는 `연습용`을 입력한 뒤 **Create**를 누르세요. 생성만으로 전환되지는 않습니다.
2. 새 행에서 **Select**를 누르세요. **Next launch** 표시와 창 아래 중앙의 **Restart** 버튼이 나타납니다.
3. 진행 중인 플레이와 편집을 마치고 메인 메뉴에서 **Restart**를 누르세요. 추가 확인 없이 재시작합니다. 런처가 게임을 다시 열지 않으면 완전히 종료하고 직접 실행하세요.
4. **Playing**이 새 프로필에 있는지 확인하세요. 처음에는 로그인과 클라우드 동기화를 미루고 테스트 레벨을 하나 만들어 저장해 보세요.
5. 다시 시작해 레벨이 남아 있는지 확인하고, **Main → Select → Restart**로 돌아가 같은 레벨이 보이지 않는지 확인하세요.

**전환을 취소하려면** 재시작 전에 `Playing` 행의 **Select**를 누르세요. 목록만 닫으면 예약이 유지됩니다. 오른쪽 위 파란색 **i**를 누르면 현재 화면에서 사용할 수 있는 기능을 볼 수 있습니다.

### 프로필마다 무엇이 달라지나요?

| 데이터 | 새 프로필에서의 동작 |
| --- | --- |
| 게임 계정, 진행도, 제작 레벨 | 별도 로컬 세이브에서 처음부터 시작합니다. |
| Geode 표준 경로의 모드 설정, 저장값, 사용자 리소스 | **처음 실행하는 시점**의 Main 데이터를 한 번 복사합니다. 그 뒤 각 프로필에서 따로 저장합니다. |
| VERSUS | HUD 배치, 음악 볼륨, 저사양 모드 등의 설정은 유지합니다. 새 프로필에는 Main의 VERSUS 로그인 정보, 칭호, 꾸미기 기록과 계정별 캐시를 복사하지 않습니다. 이미 사용 중인 프로필은 그대로 유지됩니다. |
| 설치한 모드, 모드 활성화 여부, Geode 로더 설정 | 모든 프로필에서 공유합니다. |
| 온라인 계정과 클라우드 | 같은 계정에 로그인하면 서버 데이터도 공유합니다. 클라우드 Save 또는 Load 전에 계정과 프로필을 모두 확인하세요. |

처음 실행할 때 리소스가 많으면 복사에 시간과 여유 공간이 필요합니다. 완료 전에 게임을 강제로 종료하지 마세요. 모드가 표준 경로 밖에 저장한 파일이나 기기 전체 설정은 분리되지 않을 수 있습니다. 모드를 업데이트하면 Geode가 패키지 리소스를 다시 설치할 수 있습니다.

**모바일 주의 사항** · iOS와 Android에서는 `CCPlatformerSave.dat` 임시 기록을 프로필별로 분리하지 않습니다. 진행 중인 플랫포머 세션은 저장하고 종료한 뒤 전환하세요.

### 목록 읽기와 이름 변경

프로필마다 표시 이름과 고정 번호, 계정명, 큐브 아이콘이 보입니다. 아래 숫자는 왼쪽부터 **별 · 달 · 다이아몬드 · 클리어한 데몬 수**입니다. 다른 프로필은 마지막으로 기록한 미리보기를 사용합니다.

| 표시 | 의미 |
| --- | --- |
| **Playing** | 지금 사용 중인 프로필 |
| **Next launch** | 다음 실행에 적용할 프로필 |
| **Guest** / **Signed in** | 로그아웃 상태 / 로그인했지만 계정명을 표시할 수 없는 상태 |
| **No preview yet** | 저장된 미리보기가 없는 상태. 해당 프로필로 메인 메뉴에 진입하면 갱신됩니다. |
| **Check!** | 모바일에서 세이브 경로를 확인하지 못한 상태. 아래 복구 안내를 따르세요. |

**Rename → Save**로 Main을 포함한 표시 이름을 즉시 바꿀 수 있습니다. 계정명, 프로필 번호, 세이브 폴더는 그대로 유지됩니다.

- 앞뒤 공백을 제외하고 **1~20자**까지 허용합니다. 영문, 숫자, 공백, `-`, `_`, `.`을 쓸 수 있습니다. 영문 대소문자만 다른 이름은 중복으로 처리하며 `Main`은 기본 프로필 전용입니다.
- **Korean Text API v1.0.0**을 켜면 한글, 가나와 지원되는 한자도 쓸 수 있습니다. 한글 한 음절은 한 글자로 셉니다. 이모지는 지원하지 않습니다.
- API를 끄거나 글꼴을 불러오지 못하면 기존 한글 이름 대신 `Main` 또는 `Slot 1` 같은 기본 표시가 보이고 해당 이름의 편집이 잠깁니다. **저장된 이름은 유지됩니다.** API를 다시 켜고 재실행하면 원래 이름을 확인할 수 있습니다.

| 환경 | 한글 이름 입력 방법 |
| --- | --- |
| Mac | **Add Profile** 또는 **Rename**에서 **IME**를 누릅니다. 시스템 입력창에서 한글을 입력하고 **OK**로 돌아와 **Create** 또는 **Save**를 누릅니다. |
| Windows | [IME Input](https://github.com/altalk23/IMEInput) (`alk.ime-input` v1.0.5)을 함께 켭니다. 조합 중인 글자가 보이면 Enter로 확정한 뒤 저장합니다. |
| iOS · Android | 기기 키보드에서 입력을 확정한 뒤 저장합니다. 조합 동작은 키보드와 런처에 따라 달라질 수 있습니다. |

### 정렬, 삭제와 복구

**Manage Profiles**를 눌러 관리 모드로 들어가세요. 왼쪽 화살표로 순서를 바꿀 수 있습니다. 순서는 바로 저장되며 번호와 전환 예약은 유지됩니다. **Done**을 누르면 일반 목록으로 돌아갑니다.

| 하려는 작업 | 누르는 순서 | 결과 |
| --- | --- | --- |
| 휴지통으로 이동 | **Delete → 이름과 번호 확인 → Delete** | 세이브와 모드 데이터 폴더를 함께 이동합니다. 저장 공간은 그대로 사용합니다. |
| 복구 | **왼쪽 아래 휴지통 → Restore** | 원래 번호로 복구합니다. 이름이 겹치면 `-2` 같은 접미사를 붙입니다. 같은 번호의 폴더가 있으면 덮어쓰지 않습니다. |
| 영구 삭제 | **휴지통 → Erase → 이름과 번호 확인 → Erase** | 해당 프로필의 로컬 세이브, 제작 레벨, 모드 데이터가 영구 삭제됩니다. **되돌릴 수 없습니다.** |

**Locked**는 Main, 현재 사용 중인 프로필, 다음 실행에 예약한 프로필에 표시됩니다. Main은 삭제할 수 없습니다. 사용 중인 추가 프로필은 다른 프로필로 전환한 뒤 삭제하세요. 예약된 프로필은 예약을 먼저 취소하세요.

휴지통에서 영구 삭제해도 서버 계정과 클라우드 데이터는 유지됩니다. 삭제가 끝날 때까지 게임을 열어 두세요.

### 문제가 생겼을 때

| 증상 | 확인할 사항 |
| --- | --- |
| **Restart**가 보이지 않음 | 현재 프로필과 다른 행에서 **Select**를 누르고 휴지통 화면을 닫으세요. |
| 모바일에서 **Check!**가 표시됨 | 로그인, 레벨 편집과 클라우드 동기화를 중단하세요. Main을 선택해 재실행하고 문제가 계속되면 모드를 끈 뒤 백업을 확인하세요. |
| **Could not load the mod profile** | Main으로 돌아간 상태입니다. 여유 공간과 폴더 권한, Geode 로그를 확인하세요. |
| **Not all mod settings loaded** | 일부 설정을 불러오지 못했습니다. Geode 로그를 확인하고 게임을 다시 시작하세요. |
| 게임이 열리지 않아 Main을 선택할 수 없음 | 게임을 종료하고 세이브를 백업한 다음 `MultiProfile/next` 파일만 폴더 밖으로 옮겨 재실행하세요. 슬롯 폴더는 보존하세요. |

#### 백업할 파일 찾기

아래 경로는 세이브 폴더 기준입니다. `N`은 목록에 표시되는 고정 번호입니다.

| 경로 | 내용 |
| --- | --- |
| `CCGameManager.dat`, `CCLocalLevels.dat`, `CCPlatformerSave.dat`(있는 경우) | Main의 진행도, 제작 레벨과 플랫포머 기록 |
| `MultiProfile/slot-N/` | 추가 프로필의 세이브, 표시 이름과 미리보기 |
| `MultiProfile/slot-N/geode/` | 모드 저장값 `mods`, 설정 `config`, 영구 데이터 `persistent`, 리소스 `resources` |
| `MultiProfile/Trash/slot-N/` | 휴지통에 보관 중인 프로필 전체 |
| `MultiProfile/next`, `MultiProfile/order.txt` | 다음 실행 프로필과 표시 순서 |
| `MultiProfile/main-name.txt`, `MultiProfile/main-preview-v1.txt` | Main의 표시 이름과 미리보기 |

Windows에서는 선택한 프로필에 따라 게임의 쓰기 경로가 바뀌어 다운로드한 음악도 따로 저장될 수 있습니다. Mac은 주요 세이브 두 파일과 플랫포머 저장 경로를 분리합니다. 다른 기기로 프로필을 자동 전송하는 기능은 없습니다.

### 소스에서 빌드하기

**실행할 때** Korean Text API는 선택 사항입니다. **컴파일할 때**는 저장된 이름을 처리하는 `Text.hpp`와 실행 중 API를 조회하는 `API.hpp`가 모두 필요합니다. 두 프로젝트를 같은 상위 폴더에 두거나 API 패키지의 `include` 폴더를 준비하세요. 다른 위치를 쓰려면 CMake 캐시 변수와 Windows 교차 빌드 환경 변수 `KOREAN_TEXT_INCLUDE`를 해당 폴더로 지정합니다.

```sh
cd ~/Source/MultiProfile
./build.sh all
```

- 준비된 Mac에서 `all`은 `build/ytlaw80.multi_profile.geode`를, `mobile`은 `build/mobile/ytlaw80.multi_profile.geode`를 만듭니다. `mac`, `windows`, `ios`, `android`, `android32`, `android64`도 선택할 수 있습니다. 설치와 게임 실행은 별도입니다.
- 로컬 `.deps`에는 Geode SDK 6.1.0, 바인딩 `c6ebc0888048bebfb55dabb91b9676604317208e`, Codegen, CPM 캐시와 플랫폼별 도구가 필요합니다. 이 캐시는 소스 ZIP에 포함되지 않습니다. Mac과 iOS는 Xcode, Android는 NDK r29, Windows 교차 빌드는 Python 3과 Clang, Rust의 lld-link 및 Windows 헤더와 라이브러리를 사용합니다.
- Windows PC에서는 Visual Studio x64 C++ 도구, Git, CMake와 SDK의 `Geode.lib`를 준비하세요. `GEODE_SDK`와 `GEODE_BINDINGS_REPO_PATH`를 지정하고 PowerShell에서 `.\build-windows.ps1`을 실행합니다.

#### 확인 범위

Mac 네이티브와 Wine의 Windows x64 테스트에서 프로필 16개 생성, 이름 검사, 순서와 전환 예약, 경로 분리, 최초 복사와 재시도, 미리보기, 삭제·복구를 확인했습니다. 모바일 경로 검사는 임시 데이터로 진행했습니다. 실제 기기에서의 전환, 세이브 쓰기, 게임 내 한글 조합, 클라우드 동기화, 타 모드와의 호환성 및 Windows PC 직접 빌드는 검증 전입니다.

### 라이선스

Copyright © 2026 ytlaw80. [라이선스 전문](LICENSE.txt)을 확인하세요. 재배포할 때 원저작자 표시와 라이선스를 유지하세요. 원본의 상업적 이용은 허용합니다. 수정본은 원저작자의 별도 서면 허가가 있어야 상업적으로 이용할 수 있습니다. 별도로 개발한 프로그램에서 변경하지 않은 API를 상업적으로 사용하는 것도 허용합니다.
