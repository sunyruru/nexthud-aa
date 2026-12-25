# Language packs / 언어팩

**English.** Korean is the default and lives in the program. A translation is only files in this folder: nothing else has to be touched.

| File | What it translates |
|---|---|
| `<language>/menu.txt` | the iDrive menu: `number=text`. The present texts, Korean and English: `menu-base.txt`. Rows you leave out stay English. About 34 letters fit in a row |
| `<language>/install.txt` | the Windows installer: `Korean = translation`, every line needed. Start from `python3 tools/lang.py keys` |
| `<language>/files/` | whole files for the install zip: `Troubleshooting.txt`, `docs/install-<language>.md` |

Folder names are the language codes of the head unit: `de`, `en`, `es`, `fr`, `it`, `nl`, `pt`, `ru`, `zh-CN`, `zh-TW`.

Before a pull request: `python3 tools/lang.py check`. It refuses quotes and changed `$names` in a translation, because these could change what the installer does. The texts drawn on the HUD itself cannot be translated yet (its font has Latin letters without accents, and Korean).

Please keep to the licence (PolyForm Noncommercial 1.0.0) and put no BMW files, passwords, VINs or positions into a pull request.

**한국어.** 한국어가 기본이고 프로그램 안에 있습니다. 번역은 이 폴더의 파일만 고치면 됩니다. 보내기 전에 `python3 tools/lang.py check`를 돌리세요. 한국어 설치 글을 고쳤으면 `en/install.txt`의 같은 줄도 고쳐야 합니다(안 고치면 검사가 빠진 글을 알려 주고 멈춥니다). `menu-base.txt`는 보기만 하는 목록이라 고쳐도 차에 반영되지 않습니다.
