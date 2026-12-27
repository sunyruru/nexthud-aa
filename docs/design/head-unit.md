# 헤드유닛 (NBT EVO)

## 연결

| 항목 | 값 |
|---|---|
| 주소 | `169.254.199.99`(hu-jacinto) 또는 `169.254.199.119`(hu-omap). 가끔 다른 `169.254.x.x` |
| 우리가 쓰는 쪽 | hu-omap. jacinto로 들어가면 `on -f hu-omap …`으로 넘어감 |
| SSH | 순정은 닫혀 있다. Bavarian 프로그램으로 열며, 그때 인터넷이 필요하다. **재시작하면 다시 닫힌다** |
| SSH 서버 | OpenSSH 5.2. 새 Windows의 ssh로는 `HostKeyAlgorithms=+ssh-rsa`, `MACs=+hmac-sha1`이 필요 |

다른 주소 찾기: `169.254.255.255`로 ping을 보낸 뒤 Windows의 이웃 목록에서 22번이 열린 곳을 찾는다(`install.ps1`의 `Connect`). 실제 케이블에서는 확인하지 않았다.

## 디스크

| 경로 | 성질 |
|---|---|
| `/bin`, `/opt` | `/fs/sda0`에 있고 **읽기 전용**. `mount -uw /fs/sda0`로 풀고 `mount -ur /fs/sda0`로 되돌림 |
| `/var/opt` | `/fs/sda1/opt`, 쓰기 가능. 시동 초기에는 `/var` 링크가 아직 없다 |
| `/dev/shmem` | 메모리. 재시작하면 지워짐. `rename()`이 안 되므로 덮어써야 함 |

- `touch`, `sync`, `awk`, `sed`, `head`, `tail`이 있다고 볼 수 없다. `unit.sh`의 설치는 쓰지 않는다.
- 셸은 ksh다. PC에서는 mksh와 ksh93으로 시험한다.

## 시동

`/bin/start_screen.sh`의 둘째 줄에서 플러그인의 `boot.sh`를 부른다. 플러그인 폴더가 없어도 시동은 그대로 이어진다.

## 차에서 겪은 문제

| 증상 | 원인 | 해결 |
|---|---|---|
| 연결 이유 없이 실패 | 새 Windows ssh가 `hmac-sha1`을 뺐고, `LogLevel=ERROR`가 이유를 가림 | MAC 추가, 이유 표시 (`1187a56`) |
| 보낸 `unit.sh`가 원본과 다름 | `chcp 65001` 뒤 .NET이 앞에 BOM 3바이트를 붙임 | BOM 없이 보냄 (`a41e66d`) |
| `Cannot write /bin/start_screen.sh…` | `: > 파일`이 읽기 전용을 알아채지 못해 쓰기 가능으로 바꾸지 않음 | `cp`로 시험하고 바꿈 (`a41e66d`) |
| 화면이 멈춤 | 끊긴 연결을 끝없이 기다림 | 시간제한과 재시도 (`a41e66d`, `5b1f302`) |
| SSH는 켜졌는데 "헤드유닛에 연결되지 않습니다" (2026-12-26 신고 1건) | **아직 확정하지 못했다.** 가장 그럴듯한 것: 노트북에 `169.254` 네트워크가 여럿이면(Wi-Fi, 블루투스, VPN, 가상 랜) 윈도우는 그중 우선순위가 높은 하나로만 보내서 케이블 쪽 차에 닿지 않는다. Bavarian SSH Client도 0.2.0에서 "네트워크가 여럿인 PC에서 하나씩 따로 찾도록" 고쳤다(그 페이지의 바뀐 기록). 그래서 SSH 켜기는 되고 우리 것만 안 될 수 있다 | 0.7.1: 전처럼 찾으면서 노트북의 `169.254` 주소마다 따로도 찾는다(`install.ps1`의 `Cables`, `Reach`). 닿은 곳이 있으면 우리가 연결하고 ssh는 그 연결을 거친다(`RemoteOnce`). **윈도우의 `ssh.exe`는 `-b`(나가는 주소)가 고장 나 있어**(8.1p1, 어떤 주소든 `Invalid argument`) 쓸 수 없다. 시험: `tests/test_reach_win.ps1`(이 PC의 127.0.0.x를 네트워크로 삼음). 랜이 둘인 노트북과 실제 차로는 해 보지 않았다. 옛 버전: SSH를 켠 뒤 Wi-Fi, 블루투스, 테더링, VPN을 끄고 다시 |
| Bavarian 오류 11001 | 노트북에 인터넷이 없어 서버 주소를 찾지 못함 | 휴대폰 테더링 |
| "기본 비밀번호로 로그인되지 않습니다" (2026-12-26 신고 2건) | **윈도우 사용자 이름이 한글이면 0.6.3까지 항상 난다(재현함).** 비밀번호를 넣어 주는 임시 파일이 `%TEMP%`(`C:\Users\한글이름\…`)에 있는데, Windows의 `ssh.exe`가 `SSH_ASKPASS`의 한글 경로를 읽지 못해 빈 비밀번호가 간다(`CreateProcessW failed error:2`). 맞는 비밀번호를 직접 입력해도 같은 길로 가므로 거절된다. 시험은 8.1p1로 했고 9.5와 10.4의 소스도 같은 `getenv`를 쓴다. Git의 `ssh.exe`는 한글 경로를 읽으므로 시험할 때 `System32\OpenSSH\ssh.exe`를 정확히 지정할 것. 드문 다른 원인: 그 차의 root 비밀번호가 정말 다름, 비밀번호 파일(`out/package/hu.dat`, 0.6.3까지 `ssh-login.txt`)이 없음, EntryNav2([비밀번호가 다른 기기](https://github.com/HCXI2000/en2-ssh-research), 지원 안 함) | 0.6.4: exe를 만들지 않고 zip에 든 `tools/askpass.cmd`를 쓴다. 쓰기 전에 한 번 실행해 보고, 경로에 한글·띄어쓰기·괄호가 있거나 막혀 있으면 `%TEMP%`, `C:\Users\Public`, `C:\ProgramData` 차례로 복사해 쓴다. 모두 안 되면 비밀번호를 묻지 않고 파일이 막혔다고 알린다. 시험: `tests/test_login_win.ps1`(윈도우의 `ssh-keygen.exe`로 비밀번호가 도착하는지 봄). 0.6.3까지는 `TEMP`를 `C:\Users\Public`으로 바꾼 창에서 `02_Install.cmd`를 실행 |

"권한 문제"로 보였던 것은 권한이 아니라 읽기 전용 디스크였다.
