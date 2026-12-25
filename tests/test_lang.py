"""tests/test_lang.py: tools/lang.py: what a pack may not do, and that the menu changes only where a pack says so"""
import os, re, shutil, subprocess, sys, tempfile, zipfile
HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.environ.get('NHA_LANG_TOOL') or os.path.join(HERE, '..', 'tools', 'lang.py')
SRC = os.environ.get('NHA_LANG_DIR') or os.path.join(HERE, '..', 'lang')
TEXTS = sys.argv[1]  # CarPlayMenu_ALL_Texts.zip
T = tempfile.mkdtemp()
fails = 0


def run(lang, *a):
    p = subprocess.run([sys.executable, TOOL, *a], capture_output=True, text=True, encoding='utf-8', env={**os.environ, 'NHA_LANG_DIR': lang, 'PYTHONUTF8': '1'})
    return p.returncode, p.stdout + p.stderr


def check(what, ok, out=''):
    global fails
    print(('  ok: ' if ok else '  FAILED: ') + what)
    if not ok:
        fails += 1
        print(out)


def glued(d):  # "$f가": PowerShell takes the Korean letter into the name and shows nothing (issue 6); right is "$($f)가"
    return [f'{n}: {m}' for n in sorted(os.listdir(d)) if n.endswith('.ps1')
            for m in re.findall(r'\$(?:\w+:)?\w*[가-힣]\w*', open(os.path.join(d, n), encoding='utf-8-sig').read())]


bad = glued(os.path.join(os.environ.get('NHA_ROOT_DIR') or os.path.join(HERE, '..'), 'tools'))
check('no Korean letter right after a $name', not bad, bad)


def pack(change=None, files=None):
    d = tempfile.mkdtemp(dir=T)
    shutil.copytree(SRC, d + '/l')
    p = d + '/l/en/install.txt'
    s = open(p, encoding='utf-8').read()
    if change:
        assert change[0] in s, change
        open(p, 'w', encoding='utf-8').write(s.replace(change[0], change[1], 1))
    for f, b in (files or {}).items():
        os.makedirs(os.path.dirname(f'{d}/l/{f}'), exist_ok=True)
        open(f'{d}/l/{f}', 'w', encoding='utf-8').write(b)
    return d + '/l'


def body(z, n):
    return zipfile.ZipFile(z).read(n + '.txt').decode('utf-8')


r, o = run(SRC, 'check')
check('the packs of the repository are right', r == 0, o)
for what, a, b in (
        ('a missing text', '요약 = Summary\n', ''),
        ('an old text left over', '요약 = Summary\n', '요약 = Summary\n없는 글 = Nothing\n'),
        ('a quote', '= Summary', "= Driver's summary"),
        ('a curly quote', '= Summary', '= Driver\u2019s summary'),
        ('a command put in', '= Summary', '= Summary $(Remove-Item x)'),
        ('a name left out', '= The package has no $($f).', '= The package has no file.'),
        ('another name', '= The package has no $($f).', '= The package has no $env.'),
        ('the open end changed', '= Connected to $node ($script:Host_)', '= Connected to $node ($script:Host_) $(calc'),
        ('a condition changed', '= $($s.ver) installed, HUD $(if ($s.off) {', '= $($s.ver) installed, HUD $(if ($s.on) {')):
    r, o = run(pack((a, b)), 'check')
    check('refused: ' + what, r == 1, o)

z = T + '/t.zip'
shutil.copy(TEXTS, z)
was = open(z, 'rb').read()
r, o = run(pack(), 'menu', z)
check('no menu pack: the menu file is byte for byte the same', r == 0 and open(z, 'rb').read() == was, o)
r, o = run(pack(files={'de/menu.txt': '# x\n129=Bildschirm\n'}), 'menu', z)
names = zipfile.ZipFile(TEXTS).namelist()
other = [n for n in names if n != 'de.txt' and zipfile.ZipFile(z).read(n) != zipfile.ZipFile(TEXTS).read(n)]
diff = [(a, b) for a, b in zip(body(TEXTS, 'de').split('\n'), body(z, 'de').split('\n')) if a != b]
check('a German pack: one row of German changes, no other language', r == 0 and not other and [b for _, b in diff] == ['129=Bildschirm'], o + str(diff))
for what, f, t in (('Korean over the source', 'ko/menu.txt', '129=x\n'), ('who made it', 'de/menu.txt', '242=me\n'), ('an unknown number', 'de/menu.txt', '9999=x\n'),
                   ('a number twice', 'de/menu.txt', '129=x\n129=y\n'), ('a language the car has not', 'xx/menu.txt', '129=x\n')):
    shutil.copy(TEXTS, z)
    r, o = run(pack(files={f: t}), 'menu', z)
    check('menu refused: ' + what, r == 1 and open(z, 'rb').read() == was, o)
shutil.rmtree(T)
print('test_lang: ' + (f'{fails} failed' if fails else 'OK'))
sys.exit(1 if fails else 0)
