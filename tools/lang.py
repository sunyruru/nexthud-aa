#!/usr/bin/env python3
"""The language packs (lang/<language>/; lang/README.md). Korean is the default: the Korean install files are never touched.
  lang.py keys                      the Korean pieces of the Windows installer, one "Korean = " a line (a new language starts here)
  lang.py installer <lang> <zip>    <zip> (tools/bundle.sh) again in that language -> <zip without .zip>-<lang>.zip
  lang.py menu-base <CarPlayMenu.xml> <Texts.zip>   the menu's texts as they are now, Korean and English: lang/menu-base.txt
  lang.py menu <Texts.zip> [out]    lang/*/menu.txt ("number=text") laid over the menu's texts
  lang.py check                     every pack: nothing missing, nothing that could change what the program does
Prints what is wrong and ends with 1."""
import os, re, sys, zipfile
ROOT = os.environ.get('NHA_ROOT_DIR') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LANG = os.environ.get('NHA_LANG_DIR') or os.path.join(ROOT, 'lang')
PS = ['tools/install.ps1', 'tools/prepare.ps1', 'tools/nbt.ps1', 'tools/ui.ps1']
KO = re.compile('[\u1100-\u11ff\u3130-\u318f\uac00-\ud7a3]')
QUOTE = re.compile('([\'"])')
KEEP = '^(Username|'  # install.ps1 Diag: what a Korean Windows writes at the top of a transcript, looked for, never shown
USB, HELP = 'USB에 복사', '문제가 생기면.txt'  # the zip's names in Korean (tools/bundle.sh); the pack has its own help sheet and guide (files/)
MENU_OWN = (96, *range(241, 251))  # the version, and who made what: not for translating (tools/package.sh writes them)


def pieces(text):
    """(line number, the line cut at its quotes) for each line with Korean to translate: a piece never has a quote in it, so what
    stands between the quotes can be changed without the program around it changing."""
    for n, line in enumerate(text.split('\n')):
        if KO.search(line) and not line.lstrip('\ufeff ').startswith('#'):
            yield n, QUOTE.split(line)


def korean(p):
    return KO.search(p) and not p.startswith(KEEP)


def keys(read):
    seen = {USB: 'tools/bundle.sh', HELP: 'tools/bundle.sh'}
    for f in PS:
        for _, cut in pieces(read(f)):
            for p in cut:
                if korean(p):
                    seen.setdefault(p.strip(), f)
    return seen


def code(s):
    """what of a piece is program, not words: its $names, {0}s and `n in any order, and as they are, in their place, the end of a
    $( opened in the piece before it and the start of one that goes on in the next"""
    head = tail = ''
    depth, start, whole = 0, 0, []
    for i, c in enumerate(s):
        if c == '(' and (depth or s[i - 1:i] == '$'):
            if not depth:
                start = i - 1
            depth += 1
        elif c == ')' and depth:
            depth -= 1
            if not depth:
                whole.append(s[start:i + 1])
    if depth:
        s, tail = s[:start], s[start:]
    m = re.match(r'\.[\w.()]*\)', s)
    if m:
        head = m[0]
    for w in whole:
        s = s.replace(w, ' ', 1)
    return head, sorted(whole + re.findall(r'\$(?:script:)?[A-Za-z_]+(?:_(?![a-z]))?|\$\d|\{\d[^}]*\}|`\w?|[${}]', s)), tail


def table(lang, bad):
    path, t = os.path.join(LANG, lang, 'install.txt'), {}
    for n, l in enumerate(open(path, encoding='utf-8-sig').read().splitlines(), 1):
        if not l.strip() or l.startswith('#'):
            continue
        k, eq, v = l.partition(' = ')
        k, v, at = k.strip(), v.strip(), f'{lang}/install.txt:{n}'
        if not eq:
            bad.append(f'{at}: not "Korean = translation"')
        elif k in t:
            bad.append(f'{at}: twice: {k}')
        elif re.search('[\'"\u2018-\u201f]', v):  # PowerShell ends a string at the curly ones too
            bad.append(f'{at}: no quotes in a translation (they would end the text in the program): {v}')
        elif code(k) != code(v):
            bad.append(f'{at}: the parts starting with $ or in braces must be the same: {code(k)} / {code(v)}')
        else:
            t[k] = v
    return t


def translate(text, t):
    lines = text.split('\n')
    for n, cut in pieces(text):
        for i, p in enumerate(cut):
            if korean(p):
                k = p.strip()
                a = p.index(k)
                cut[i] = p[:a] + re.sub('^~', ' ', t.get(k, k)) + p[a + len(k):]
        lines[n] = ''.join(cut)
    return '\n'.join(lines)


def installer_table(lang, read, bad):
    t, want = table(lang, bad), keys(read)
    bad += [f'{lang}/install.txt: missing ({want[k]}): {k}' for k in want if k not in t]
    bad += [f'{lang}/install.txt: not in the installer any more: {k}' for k in t if k not in want]
    return t


def installer(lang, src):
    bad, out = [], src[:-4] + f'-{lang}.zip'
    with zipfile.ZipFile(src) as a:
        top = a.namelist()[0].split('/')[0]
        read = lambda f: a.read(f'{top}/{f}').decode('utf-8').replace('\r\n', '\n')
        t = installer_table(lang, read, bad)
        if bad:
            return bad
        new = {}
        for i in a.infolist():
            f = i.filename[len(top) + 1:]
            if f.startswith('docs/') or f == HELP:
                continue  # Korean: the pack's own instead
            b = a.read(i)
            if f in PS:
                b = translate(b.decode('utf-8').replace('\r\n', '\n'), t).replace('\n', '\r\n').encode('utf-8')
            new[f.replace(USB, t[USB])] = b
        for root, _, fs in os.walk(os.path.join(LANG, lang, 'files')):  # whole files: the help sheet, the guide
            for f in fs:
                p = os.path.join(root, f)
                b = open(p, 'rb').read()
                if f.endswith('.txt'):  # for Windows' Notepad
                    b = b.decode('utf-8-sig').replace('\r\n', '\n').replace('\n', '\r\n').encode('utf-8-sig')
                new[os.path.relpath(p, os.path.join(LANG, lang, 'files')).replace(os.sep, '/')] = b
    left = [f for f in new if KO.search(f)]
    if left or t[HELP] not in new:
        return [f'{lang}/files: no {t[HELP]}, or Korean names left: {left}']
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        for f, b in new.items():
            z.writestr(f'{top}-{lang}/{f}', b)
    print(out)
    return []


def menus(texts, bad):
    """{language: {number: text}} of lang/*/menu.txt"""
    out = {}
    for lang in sorted(os.listdir(LANG)):
        path = os.path.join(LANG, lang, 'menu.txt')
        if not os.path.exists(path):
            continue
        if lang == 'ko':
            bad.append('ko/menu.txt: the Korean menu is in patches/ (src/texts.py), not here')
        out[lang] = {}
        for n, l in enumerate(open(path, encoding='utf-8-sig').read().splitlines(), 1):
            if not l.strip() or l.startswith('#'):
                continue
            m = re.match(r'(\d+)=(.+)$', l)
            at = f'{lang}/menu.txt:{n}'
            if not m or not m[2].strip():
                bad.append(f'{at}: not "number=text"')
            elif int(m[1]) in out[lang]:
                bad.append(f'{at}: {m[1]} twice')
            elif int(m[1]) in MENU_OWN or int(m[1]) not in texts:
                bad.append(f'{at}: {m[1]} is not a text to translate')
            else:
                out[lang][int(m[1])] = m[2]
    return out


def of(body):
    return {int(k): v for k, v in re.findall(r'(?m)^(\d+)=(.*)$', body)}


def menu(src, dst):
    bad = []
    with zipfile.ZipFile(src) as a:
        files = [(i, a.read(i).decode('utf-8')) for i in a.infolist()]
    packs = menus(of(dict((i.filename, b) for i, b in files)['ko.txt']), bad)
    if bad or not packs:  # no pack: the file stays as it is
        return bad
    known = {i.filename[:-4] for i, _ in files}
    bad = [f'{l}: the head unit has no such language: {sorted(known)}' for l in packs if l not in known and not any(k.startswith(l + '-') for k in known)]
    if bad:
        return bad
    with zipfile.ZipFile(dst + '.new', 'w', zipfile.ZIP_DEFLATED) as z:
        for i, body in files:
            name = i.filename[:-4]
            pack = packs.get(name) or packs.get(name.split('-')[0]) or {}
            n = 0
            for k, v in pack.items():
                new = re.sub(rf'(?m)^{k}=.*$', lambda m: f'{k}={v}', body)
                n += new != body
                body = new
            if n:
                print(f'menu {name}: {n} texts from lang/')
            z.writestr(i, body.encode('utf-8'), zipfile.ZIP_DEFLATED)
    os.replace(dst + '.new', dst)
    return []


def reached(xml):
    """the texts of the pages one can get to from the menu's first page (20)"""
    import xml.etree.ElementTree as ET
    x = open(xml, encoding='utf-8').read()
    r = ET.fromstring(x[x.index('<pluginApps'):])
    text = {e.get('id'): int(e.get('textId')) for e in r.iter('textIdModel')}
    target = {e.get('id'): e.get('target') for e in r.iter('hmiAction')}
    page = {e.get('id'): e for e in r.iter('hmiState')}
    seen, todo, out = set(), ['20'], set()
    while todo:
        p = todo.pop()
        if p in seen or p not in page:
            continue
        seen.add(p)
        for e in page[p].iter():
            out |= {text[e.get(a)] for a in ('model', 'textModel') if e.get(a) in text}
            todo.append(target.get(e.get('action')))
    return sorted(out - set(MENU_OWN))


def check():
    bad = []
    read = lambda f: open(os.path.join(ROOT, f), encoding='utf-8', newline='').read().replace('\r\n', '\n')
    for lang in sorted(os.listdir(LANG)):
        if os.path.exists(os.path.join(LANG, lang, 'install.txt')):
            t = installer_table(lang, read, bad)
            if not bad:
                for f in PS:
                    bad += [f'{f}:{n + 1}: Korean left in {lang}: {p}' for n, cut in pieces(translate(read(f), t)) for p in cut if korean(p)]
    return bad


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    a = sys.argv[1:]
    if a[:1] == ['keys']:
        for k in keys(lambda f: open(os.path.join(ROOT, f), encoding='utf-8').read()):
            print(k + ' = ')
        sys.exit()
    if len(a) == 3 and a[0] == 'menu-base':
        z = zipfile.ZipFile(a[2])
        ko, en = (of(z.read(f + '.txt').decode('utf-8')) for f in ('ko', 'en-US'))
        print("# The iDrive menu's texts: number=Korean | English. Made by tools/lang.py menu-base: only to look at (lang/README.md).")
        print('\n'.join(f'{n}={ko[n]} | {en[n]}' for n in reached(a[1])))
        sys.exit()
    if len(a) == 3 and a[0] == 'installer':
        bad = installer(a[1], a[2])
    elif len(a) in (2, 3) and a[0] == 'menu':
        bad = menu(a[1], a[-1])
    elif a == ['check']:
        bad = check()
    else:
        sys.exit(__doc__)
    for b in bad:
        print('lang: ' + b)
    print('lang: OK' if not bad else f'lang: {len(bad)} to put right')
    sys.exit(1 if bad else 0)
