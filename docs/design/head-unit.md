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
| Bavarian 오류 11001 | 노트북에 인터넷이 없어 서버 주소를 찾지 못함 | 휴대폰 테더링 |

"권한 문제"로 보였던 것은 권한이 아니라 읽기 전용 디스크였다.
