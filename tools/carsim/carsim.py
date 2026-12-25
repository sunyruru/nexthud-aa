# carsim: 차에 가까운 통합 시뮬레이션의 실행기 (WSL, root). run.sh 가 부른다.
#   carsim.py [-v v0.3.0] [-j 6] [이름 ...]    scenarios.py 의 시나리오를 따로따로 동시에 돌린다 (이름이 없으면 모두)
# 시나리오 하나 = 차 한 대: 자기만의 /dev, /var/opt, 네트워크를 가진 방(unshare)에서 실제 프로그램 네 개를 차와 같은 경로와 포트로 돌린다.
#   폰 신호 -> phone(nbt-aad) -> 127.0.0.1:30602 adapter -> /dev/shmem/nexthud.state -> hud(NEXTHUD) -> 그림
#   메뉴 -> menu(CarPlayMenu) -> /var/opt/hmi/data/rw/carplaymenu/nexthud_*, /dev/shmem/nexthud_cfg_now, 차 값 -> /dev/shmem/nexthud.car
import argparse, json, os, random, signal, subprocess, sys, threading, time, traceback
BASE = '/tmp/qa.carsim'
HERE = os.path.dirname(os.path.abspath(__file__))
CFG = '/var/opt/hmi/data/rw/carplaymenu/'
SHM = '/dev/shmem/'


class Fail(Exception):
    pass


class Car:
    def __init__(self, ver, speed=5.0, up=100.0, torn=0, frame=65, dump=0, sett=None, flags=('kombi-nav',), env=None):
        self.ver, self.speed, self.up = ver, speed, up
        self.t0 = time.clock_gettime(time.CLOCK_MONOTONIC)
        self.p, self.marks = {}, []
        self.env = dict(PATH=BASE + '/shim:/usr/bin:/bin', CARSIM_T0=repr(self.t0), CARSIM_SPEED=str(speed), CARSIM_UP=str(up),
                        CARSIM_FRAME_MS=str(frame), CARSIM_DUMP_MS=str(dump), NBT_KOMBI_NAV_HOST='127.0.0.1', NBT_KOMBI_NAV_PORT='30602', TZ='UTC')
        self.torn = torn
        self.env.update(env or {})
        os.makedirs(CFG, exist_ok=True), os.makedirs('/var/opt/aa', exist_ok=True)
        for f in flags:
            open('/var/opt/aa/' + f, 'w').close()
        for k, v in (sett or {}).items():
            open(CFG + k, 'w').write(str(v))
        open(SHM + 'sim.slog', 'w').close()
        self.cdsv = {}

    def now(self):
        return self.up + (time.clock_gettime(time.CLOCK_MONOTONIC) - self.t0) * self.speed

    def sleep(self, s):
        time.sleep(s / self.speed)

    def start(self, *names):
        for n in names or ('kombi', 'adapter', 'phone', 'menu', 'hud'):
            e = dict(self.env)
            if n in ('hud', 'menu'):
                e['CARSIM_QNX'] = '1'
            if self.torn and n in ('adapter',):
                e['CARSIM_TORN_MS'] = str(self.torn)
            exe = [BASE + '/%s/bin/%s' % (self.ver, 'adapter' if n == 'kombi' else n)] + (['kombi'] if n == 'kombi' else [])
            log = open(SHM + ('nbt-aad.log' if n == 'phone' else 'out.%s' % n), 'ab')
            self.p[n] = subprocess.Popen(exe, stdin=subprocess.PIPE if n in ('phone', 'menu') else subprocess.DEVNULL, stdout=log, stderr=log, env=e, cwd='/')
            if n == 'kombi':
                time.sleep(0.05)
        if not names:
            self.sleep(0.5)

    def stop(self, n, sig=signal.SIGKILL):
        self.p[n].send_signal(sig)
        self.p[n].wait()

    def pause(self, n, s):  # 머리 장치가 바빠서 그 프로그램이 멈춘 것처럼
        self.p[n].send_signal(signal.SIGSTOP)
        self.sleep(s)
        self.p[n].send_signal(signal.SIGCONT)

    def say(self, n, line):
        try:
            self.p[n].stdin.write((line + '\n').encode()), self.p[n].stdin.flush()
        except BrokenPipeError:
            raise Fail('%s 프로그램이 죽었다' % n)

    def phone(self, line):
        self.say('phone', line)

    def menu(self, line, mark=True):
        if mark:
            self.mark('메뉴 ' + line)
        self.say('menu', line)

    def mark(self, s):
        self.marks.append((self.now(), s))

    def cds(self, name, **kv):
        v = json.dumps(kv, separators=(',', ':'))
        self.cdsv[name] = kv
        self.say('menu', 'cds %s %s' % (name, v))

    def slog(self, line):
        self.mark('시스템 로그 ' + line)
        open(SHM + 'sim.slog', 'a').write('Jan 01 00:00:00    5    10     0  ' + line + '\n')

    # ---- 결과 보기
    def trace(self):
        out = []
        for l in open(SHM + 'hud.trace', errors='replace'):
            w = l.split()
            if len(w) > 2 and w[1] == 'pic':
                d = dict(x.split('=', 1) for x in w[2:] if '=' in x)
                out.append((float(w[0]), {k: (int(v) if v.lstrip('-').isdigit() else v) for k, v in d.items()}))
        return out

    def state(self):
        try:
            return dict(l.split('=', 1) for l in open(SHM + 'nexthud.state').read().splitlines() if '=' in l)
        except OSError:
            return {}

    def alive(self):
        return [n for n, p in self.p.items() if p.poll() not in (None,)]

    def spans(self, since=0, key=lambda d: d['have'] and d['known']):
        """안내가 화면에 나온(또는 key 가 참인) 구간들 [(시작, 끝, 참거짓)]"""
        r, last = [], None  # NEXTHUD 는 적어도 5초에 한 장을 올린다: 7초 넘게 없으면 닫힌 것이라 거짓으로 센다

        def add(a, b, v):
            if r and r[-1][2] == v:
                r[-1][1] = b
            elif b > a or not r:
                r.append([r[-1][1] if r else a, b, v])
        for t, d in self.trace():
            if t >= since:
                p = since if last is None else last
                if t - p > 7:
                    add(p, t, False)
                add(p if t - p <= 7 else t, t, bool(key(d)))
                last = t
        end = self.now()
        p = since if last is None else last
        add(p, end, False if end - p > 7 else r[-1][2] if r else False)
        return r

    def log(self, name):
        try:
            return open(SHM + name, errors='replace').read()
        except OSError:
            return ''


class Phone(threading.Thread):
    """TMAP 흉내: 1초마다 위치를 보낸다. 값은 언제든 바꾼다. roads: 같은 안내인데 돌려 가며 나오는 길 이름(nbt-aad 이슈 129)."""

    def __init__(self, car, typ=8, m=300, s=30, roads=('Road_A',), rotate=4.0, nxt=(7, 'Road_N'), dest=5000, mps=0.0, period=1.0):
        threading.Thread.__init__(self, daemon=True)
        self.car, self.typ, self.m, self.s, self.roads, self.rotate, self.nxt, self.dest, self.mps, self.period = car, typ, float(m), s, roads, rotate, nxt, dest, mps, period
        self.run_, self.quiet, self.status, self.turned = True, False, 1, None

    def road(self):
        return self.roads[int(self.car.now() / self.rotate) % len(self.roads)]

    def run(self):
        c, lastst, laststep = self.car, None, None
        try:
            while self.run_:
                if not self.quiet:
                    if self.status != lastst:
                        c.phone('status %d' % self.status)
                        lastst = self.status
                    st = 'step %d %s %d %s' % (self.typ, self.road(), self.nxt[0], self.nxt[1])
                    if self.status == 1:
                        if st != laststep:
                            c.phone(st)
                            laststep = st
                        c.phone('pos %d %d %d' % (self.m, self.s() if callable(self.s) else self.s, self.dest))
                c.sleep(self.period)
                self.m = max(0.0, self.m - self.mps * self.period)
                if self.m <= 0 and self.mps > 0 and self.turned:
                    self.turned(self)
        except Fail:
            pass

    def end(self):
        self.run_ = False
        self.join()


def cars_basic(c, gear=5, kmh=0, rpm=750, mode=1):
    c.cds('driving.gear', gear=gear), c.cds('driving.speedActual', speedActual=kmh), c.cds('engine.RPMSpeed', RPMSpeed=rpm)
    c.cds('driving.mode', mode=mode), c.cds('controls.turnSignal', turnSignal=0), c.cds('controls.headlights', headlights=1)
    c.cds('driving.brakeContact', brakeContact=1)


def room():  # 이 프로세스만의 /dev, /var/opt, 네트워크
    def sh(s):
        subprocess.check_call(s, shell=True)
    sh('mount --make-rprivate / && mount -t tmpfs none /var/opt && mkdir -p %s/dev.$$ && mount -t tmpfs none %s/dev.$$ && cd %s/dev.$$ && '
       'mknod -m 666 null c 1 3 && mknod -m 666 zero c 1 5 && mknod -m 666 urandom c 1 9 && mkdir shm shmem && mount --move . /dev && '
       'ip link set lo up' % (BASE, BASE, BASE))


def inner(a):
    import scenarios
    room()
    res, note, t = 'ok', '', time.time()
    car = [None]

    def make(**kw):
        kw.setdefault('dump', a.dump)
        car[0] = Car(a.v, **kw)
        return car[0]
    make.seed = int(a.seed or 0)
    try:
        note = getattr(scenarios, 'sc_' + a.name[0])(make, random.Random(a.seed)) or ''
        if isinstance(note, tuple):
            res, note = note
        dead = [n for n in car[0].alive()]
        if dead:
            res, note = 'BUG', '%s 프로그램이 죽었다; %s' % (', '.join(dead), note)
    except Fail as e:
        res, note = 'FAIL', str(e)
    except Exception:
        res, note = 'ERROR', traceback.format_exc()
    c = car[0]
    if c:
        for p in c.p.values():
            if p.poll() is None:
                p.kill()
        o = '%s/out/%s/%s%s' % (BASE, a.v, a.name[0], '' if a.seed is None else '.%s' % a.seed)
        subprocess.call('rm -rf %s; mkdir -p %s; cp %s* %s/ 2>/dev/null; mkdir %s/set; cp %snexthud_* %s/set/ 2>/dev/null' % (o, o, SHM, o, o, CFG, o), shell=True)
        with open(o + '/marks', 'w') as f:
            f.writelines('%.2f %s\n' % m for m in c.marks)
    print(json.dumps(dict(name=a.name[0], seed=a.seed, res=res, note=note, sec=round(time.time() - t, 1)), ensure_ascii=False))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-v', default='v0.3.0'), ap.add_argument('-j', type=int, default=24), ap.add_argument('--inner', action='store_true')
    ap.add_argument('--seed'), ap.add_argument('--seeds'), ap.add_argument('--dump', type=int, default=0), ap.add_argument('name', nargs='*')
    a = ap.parse_args()
    if a.inner:
        return inner(a)
    sys.path.insert(0, HERE)
    import scenarios
    os.makedirs(BASE + '/shim', exist_ok=True)
    with open(BASE + '/shim/sloginfo', 'w') as f:
        f.write('#!/bin/sh\nexec tail -n +1 -f /dev/shmem/sim.slog\n')
    os.chmod(BASE + '/shim/sloginfo', 0o755)
    names = a.name or [n[3:] for n in dir(scenarios) if n.startswith('sc_') and not n.startswith('sc_fuzz')]
    seeds = range(*map(int, a.seeds.split(':'))) if a.seeds else [a.seed]
    todo, run, bad, known = [(n, s) for n in names for s in seeds], [], 0, 0
    if not a.name:  # 이름을 안 주면 흔드는 시험도 16번
        todo = [('fuzz_all', s) for s in range(16)] + todo
    total = len(todo)
    KNOWN = dict(scenarios.KNOWN, **(scenarios.OLD if a.v.startswith('v') else {}))
    subprocess.call(['find', BASE, '-maxdepth', '1', '-name', 'dev.*', '-empty', '-mmin', '+10', '-delete'])
    while todo or run:
        while todo and len(run) < a.j:
            n, s = todo.pop(0)
            run.append(subprocess.Popen(['unshare', '-m', '-n', '--', sys.executable, os.path.abspath(__file__), '--inner', '-v', a.v, '--dump', str(a.dump)] +
                                        (['--seed', str(s)] if s is not None else []) + [n], stdout=subprocess.PIPE, text=True))
        for p in run[:]:
            if p.poll() is not None:
                run.remove(p)
                for l in p.stdout.read().splitlines():
                    try:
                        r = json.loads(l)
                        if r['res'] == 'BUG' and r['name'] in KNOWN:
                            r['res'], r['note'] = '알려짐', KNOWN[r['name']] + ' | ' + r['note']
                            known += 1
                        bad += r['res'] not in ('ok', '알려짐')
                        print('%-5s %-26s %s (%.0f초) %s' % (r['res'], r['name'], '' if r['seed'] is None else 'seed %s' % r['seed'], r['sec'], r['note']), flush=True)
                    except ValueError:
                        print(l, flush=True)
        time.sleep(0.05)
    print('%s: %d개 중 새로 어긋난 것 %d개, 이미 아는 것 %d개' % (a.v, total, bad, known))
    sys.exit(bad > 0)


if __name__ == '__main__':
    import carsim  # scenarios.py 와 같은 모듈로
    carsim.main()
