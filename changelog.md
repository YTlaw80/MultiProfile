# v1.0.4

- Fixed a version check that sent players back to Main on Geode 6.2.1 even when another profile was selected.
- The selected slot takes effect on restart. Multi Profile verifies the loader version and save paths before switching. This build targets Geode 6.2.1 specifically.

- Geode 6.2.1에서 다른 프로필을 선택해도 Main으로 돌아가던 버전 검사 오류를 수정했습니다.
- 선택한 프로필은 재시작 후 적용됩니다. 전환 전에 로더 버전과 저장 경로를 확인하며, 이번 빌드는 Geode 6.2.1 전용입니다.

# v1.0.3

- Profile lists open faster, especially when you have many named profiles.
- Reordering now reuses the saved order immediately, avoiding a second scan of all profile folders.
- Reduced repeated reads of previews and the next profile. Restart and delete actions still check the selection before proceeding.

- 이름을 지정한 프로필이 많을 때 목록을 더 빠르게 불러옵니다.
- 순서를 바꾸면 저장한 목록을 바로 사용해 전체 프로필 폴더를 다시 읽는 작업을 줄였습니다.
- 미리보기와 다음 실행 프로필을 반복해서 읽는 작업을 줄였습니다. 재시작과 삭제 직전에는 선택 상태를 다시 확인합니다.

# v1.0.2

- New profiles no longer inherit Main's VERSUS sign-in, titles, cosmetics or account caches. HUD layout, volume and low detail settings are retained.
- Existing profiles are left untouched. This update does not reset online records.

- 새 프로필에 Main의 VERSUS 로그인 정보, 칭호, 꾸미기 기록과 계정별 캐시가 복사되던 문제를 수정했습니다. HUD 배치, 음량, 저사양 설정은 유지됩니다.
- 이미 사용하던 프로필은 변경하지 않습니다. 서버에 저장된 전적도 그대로 유지됩니다.

# v1.0.1

- Added the mod icon, GitHub source link, and Utility and Offline tags.
- Added a Korean description and aligned the package version with the GitHub release title.

- 모드 아이콘, GitHub 소스 링크와 Utility, Offline 태그를 추가했습니다.
- 한국어 설명을 추가하고 패키지 버전을 GitHub 릴리스 제목과 맞췄습니다.

# v1.0.0

First public release of Multi Profile.

- Create, rename and reorder profiles in **Settings > Account > More > Multi Profiles**.
- Keep local account data, progress and created levels separate. Each new profile copies Main's Geode settings and user resources once.
- Preview account names, icons, stars and moons before switching. Select a profile and press **Restart** to activate it.
- Move profiles to Trash, restore them or confirm permanent deletion.
- Enable **Korean Text API** for Korean profile names and custom fonts.
