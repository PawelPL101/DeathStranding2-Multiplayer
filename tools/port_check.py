import bisect, glob, os, re, struct, sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OTHER_FILE = ('echo_guitar.h',)
NO_ADDRESSES = ('echo_guitar.h', 'echo_figures.h', 'intro_draw.h')


class Exe:
    def __init__(self, path):
        self.b = b = open(path, 'rb').read()
        pe = struct.unpack_from('<I', b, 0x3C)[0] if b[:2] == b'MZ' and len(b) > 0x40 else 0
        if not pe or b[pe:pe + 4] != b'PE\0\0':
            sys.exit('This is not a Windows program: ' + path)
        opt, osz = pe + 24, struct.unpack_from('<H', b, pe + 20)[0]
        self.stamp, self.entry = struct.unpack_from('<I', b, pe + 8)[0], struct.unpack_from('<I', b, opt + 16)[0]
        self.base, self.size = struct.unpack_from('<Q', b, opt + 24)[0], struct.unpack_from('<I', b, opt + 56)[0]
        self.secs = []
        for i in range(struct.unpack_from('<H', b, pe + 6)[0]):
            vs, va, rs, ra = struct.unpack_from('<IIII', b, opt + osz + i * 40 + 8)
            self.secs.append((va, min(vs, rs) if vs else rs, ra, bool(struct.unpack_from('<I', b, opt + osz + i * 40 + 36)[0] & 0x20000000)))

    def at(self, rva, n):
        for va, size, ra, _ in self.secs:
            if va <= rva and rva + n <= va + size:
                return self.b[ra + rva - va:ra + rva - va + n]
        return b''

    def find(self, what, most=200):
        for code in (True, False):
            found = []
            for va, size, ra, is_code in self.secs:
                p = self.b.find(what, ra, ra + size) if is_code == code else -1
                while p >= 0 and len(found) < most:
                    found.append(va + p - ra)
                    p = self.b.find(what, p + 1, ra + size)
            if found:
                return found
        return []

    def rel(self, at):
        four = self.at(at, 4)
        return at + 4 + struct.unpack('<i', four)[0] if four else None

    def pointer(self, at):
        eight = self.at(at, 8)
        return struct.unpack('<Q', eight)[0] - self.base if eight else None


def plain(text):
    def cut(m):
        s = m.group()
        return s if s[0] == "'" else '""' if s[0] == '"' else re.sub(r'[^\n]', ' ', s)
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', cut, text, flags=re.S)


def split(text):
    parts, deep, start = [], 0, 0
    for i, c in enumerate(text):
        deep += (c in '([{') - (c in ')]}')
        if c == ',' and not deep:
            parts.append(text[start:i].strip())
            start = i + 1
    return parts + [text[start:].strip()] if text[start:].strip() else parts


def inside(text, at):
    deep = 0
    for i in range(at, len(text)):
        deep += (text[i] in '([{') - (text[i] in ')]}')
        if not deep:
            return text[at + 1:i]
    return ''


class Source:
    def __init__(self, folder):
        self.files = {os.path.basename(p): plain(open(p, encoding='utf-8', errors='replace').read()) for p in sorted(glob.glob(os.path.join(folder, '*.h')))}
        self.names, self.bytes, self.lists = {}, {}, {}
        self.checks, self.unread, self.elsewhere = [], [], 0
        self.used = {}
        self.values()
        for f, t in self.files.items():
            if f not in OTHER_FILE:
                self.read_checks(f, t)
        for f, t in self.files.items():
            if f not in OTHER_FILE:
                self.read_uses(f, t)

    def value(self, text, more=None):
        text = re.sub(r'\b(0x[0-9A-Fa-f]+|\d+)[uUlL]+\b', r'\1', text.strip())
        if not re.fullmatch(r'[\w\s+\-*()\[\]<|]+', text) or not text:
            return None
        try:
            v = eval(text, {'__builtins__': {}}, dict(self.names, **(more or {})))
        except Exception:
            return None
        return v if isinstance(v, int) else None

    def values(self):
        waiting = []
        for f, t in self.files.items():
            for m in re.finditer(r'\bconstexpr\s+(?:uint32_t|uint64_t|int|size_t|LONG|DWORD)\s+([^;]+);', t):
                for part in split(m.group(1)):
                    if d := re.match(r'(\w+)\s*(\[[^\]]*\])?\s*=\s*(.+)$', part, re.S):
                        waiting.append(d.groups())
            self.bytes[f] = [(m.start(), m.group(1), bytes(int(x, 0) for x in split(m.group(2)))) for m in
                             re.finditer(r'\b(\w+)\s*\[\w*\]\s*=\s*\{((?:\s*(?:0x[0-9A-Fa-f]{1,2}|\d{1,3})\s*,?)+)\}', t) if all(int(x, 0) < 256 for x in split(m.group(2)))]
        for t in self.files.values():
            for m in re.finditer(r'\b(\w+)\s*\[\d*\]\s*=\s*\{', t):
                self.lists.setdefault(m.group(1), '{' + inside(t, m.end() - 1) + '}')
        for _ in range(4):
            for name, many, text in waiting:
                if many:
                    v = [self.value(x) for x in split(text.strip()[1:-1])]
                    if v and None not in v:
                        self.names[name] = v
                elif (v := self.value(text)) is not None:
                    self.names[name] = v

    def line(self, t, at):
        return t.count('\n', 0, at) + 1

    def bytes_named(self, f, name, at):
        near = [b for p, n, b in self.bytes[f] if n == name and p < at]
        return near[-1] if near else next((b for g in self.bytes.values() for _, n, b in g if n == name), None)

    def add(self, f, t, at, kind, rva, what, extra=0):
        self.checks.append({'kind': kind, 'at': rva, 'what': what, 'extra': extra, 'where': '%s:%d' % (f, self.line(t, at))})

    def read_checks(self, f, t):
        for m in re.finditer(r'\{\s*(?:""\s*,\s*)?([\w\s+\-\[\]]+?)\s*,\s*(?:(\d+)\s*,\s*)?\{((?:\s*(?:0x[0-9A-Fa-f]{1,2}|0)\s*,?)+)\}', t):
            if (w := re.search(r'memcmp\((\w+(?:\.\w+)?) \+ \w+\.at', t[m.end():])) and w.group(1) == 'd':
                self.elsewhere += 1
                continue
            rva, b = self.value(m.group(1)), bytes(int(x, 0) for x in split(m.group(3)))
            n = int(m.group(2) or len(b))
            if rva is None or rva < 0x1000 or n > len(b):
                self.no(f, t, m.start(), 'a row: ' + m.group(1))
            else:
                self.add(f, t, m.start(), 'bytes', rva, b[:n])
        for m in re.finditer(r'\{\s*([\w\s+\-\[\]]+?)\s*,\s*(\w+)\s*,\s*sizeof\((\w+)\)\s*\}', t):
            rva, b = self.value(m.group(1)), self.bytes_named(f, m.group(2), m.start())
            if rva and b and m.group(2) == m.group(3):
                self.add(f, t, m.start(), 'bytes', rva, b)
            else:
                self.no(f, t, m.start(), 'a row: ' + m.group(0))
        for m in re.finditer(r'\b(memcmp|SameBytes|Around)\(', t):
            a = split(inside(t, m.end() - 1))
            if len(a) < 2 or 'uint32_t' in a[0]:
                continue
            place = a[0]
            if m.group(1) == 'memcmp':
                if not (p := re.match(r'(?:g_echo\.base|base|b)\s*\+\s*(.+)$', place, re.S)):
                    continue
                place = p.group(1)
            if re.search(r'\w\.\w', place) or place == 'rva':
                continue
            rva = self.value(place)
            b = bytes(int(x, 0) for x in split(a[1][1:-1])) if a[1].startswith('{') else self.bytes_named(f, a[1], m.start())
            n = len(b) if b and (len(a) < 3 or a[2].startswith('sizeof')) else self.value(a[2]) if len(a) > 2 else None
            if rva and b and n and n <= len(b):
                self.add(f, t, m.start(), 'bytes', rva, b[:n])
            else:
                self.no(f, t, m.start(), m.group(1) + ' at ' + place)
        shapes = {'CallGoesTo': ('leads', 1), 'TableIsOf': ('table', 0)}
        for m in re.finditer(r'auto (\w+) = \[&?\]\((?:uint32_t|int) (\w+)(?:, (?:int|uint32_t) (\w+))?(?:, uint32_t (\w+))?\) \{ return ([^;]+);', t):
            name, one, two, three, body = m.groups()
            if three and 'Rd<const BYTE*>' in body:
                shapes[name] = ('slot', 0)
            elif two and (d := re.search(r'Rd<int32_t>\(b, ' + one + r'( [+-] \d)?\)', body)):
                shapes[name] = ('leads', int((d.group(1) or '0').replace(' ', '')))
            elif not two and 'Rd<int32_t>' in body:
                shapes[name] = ('named', 0)
        for name, (kind, extra) in shapes.items():
            for m in re.finditer(r'(?<![\w.>])' + name + r'\(', t):
                said = inside(t, m.end() - 1)
                a = split(said)
                if any('uint32_t' in x for x in a):
                    continue
                if kind == 'named' and (w := re.match(r'\)\s*==\s*(\w+)', t[m.end() + len(said):])):
                    a.append(w.group(1))
                for v in self.each(t, m.start(), a):
                    if None in v or len(v) != (3 if kind == 'slot' else 2):
                        self.no(f, t, m.start(), '%s(%s)' % (name, said))
                    elif kind == 'slot':
                        self.add(f, t, m.start(), 'pointer', v[0] + v[1], v[2])
                    elif kind == 'table':
                        self.add(f, t, m.start(), 'table', v[0], v[1])
                    else:
                        self.add(f, t, m.start(), 'leads', v[0] + extra, v[1])
        for m in re.finditer(r'Rd<(?:const )?(?:BYTE|void)\*>\((g_echo\.base|base|b|slot|pause), ([^()]+)\) [!=]= (?:g_echo\.base|base|b) \+ (\w+)', t):
            place = m.group(2)
            if m.group(1) in ('slot', 'pause'):
                made = re.findall(r'\b' + m.group(1) + r' = (?:g_echo\.base|base|b) \+ ([^;]+);', t[:m.start()])
                place = made[-1] + ' + ' + place if made else place
            elif re.fullmatch(r'0|vtable \+ at', place):
                continue
            slot, to = self.value(place), self.value(m.group(3))
            self.add(f, t, m.start(), 'pointer', slot, to) if slot and to else self.no(f, t, m.start(), m.group(0))
        for m in re.finditer(r'[\w.]+ \+ (?:static_cast<uint32_t>\()?Rd<int32_t>\((?:g_echo\.base|base|b), ([\w. +\-]+)\)\)? [!=]= ([\w.]+)', t):
            if re.match(r'(at|back)\b', m.group(1)):
                continue
            for v in self.each(t, m.start(), [m.group(1), m.group(2)]):
                self.add(f, t, m.start(), 'leads', *v) if None not in v else self.no(f, t, m.start(), m.group(0))

    def no(self, f, t, at, what):
        self.unread.append(('%s:%d' % (f, self.line(t, at)), ' '.join(what.split())))

    def each(self, t, at, texts):
        for m in reversed(list(re.finditer(r'for \((?:const )?\w+&? (\w+) : (\w+|\{[^}]*\})\)', t[max(0, at - 700):at]))):
            if any(re.search(r'\b%s\b' % m.group(1), x) for x in texts):
                rows = m.group(2) if m.group(2)[0] == '{' else self.lists.get(m.group(2), '{}')
                for row in split(rows[1:-1]):
                    n = split(row[1:-1]) if row[0] == '{' else [row]
                    yield [self.value(re.sub(r'\b%s(\.\w+)?\b' % m.group(1), lambda w: n[1] if w.group(1) == '.to' and len(n) > 1 else n[0], x)) for x in texts]
                return
        yield [self.value(x) for x in texts]

    def read_uses(self, f, t):
        for m in re.finditer(r'(?:\b(?:g_echo\.base|base|b)\s*\+\s*|\b(?:Global|SameBytes|TableIsOf|CallGoesTo|SetGlobal|slot|to|calls|loads|points_to|starts)\(\s*|\bCall<[^;(]*?>\(\s*|\bFindComponent\([^,;]+,\s*|'
                             r'\bRd<[^>]+>\((?:g_echo\.base|base|b),\s*|[!=]=\s*(?:g_echo\.base|base|b)\s*\+\s*)((?:k[A-Z]\w*(?:\[\w+\])?|0x[0-9A-Fa-f]{5,8})u?)', t):
            name = m.group(1)
            v = self.value(name)
            many = self.names.get(re.sub(r'\[.*', '', name)) if v is None else None
            for x in many if isinstance(many, list) else [v]:
                if x is not None and x >= 0x1000:
                    self.used.setdefault(x, (re.sub(r'\[.*', '', name), '%s:%d' % (f, self.line(t, m.start()))))
        for c in self.checks:
            if c['kind'] != 'bytes' and c['what'] >= 0x1000:
                self.used.setdefault(c['what'], ('%X' % c['what'], c['where']))


FITS, MOVED, PROBABLY, MANY, GONE = 'fits', 'moved', 'probably', 'many', 'gone'


class Port:
    def __init__(self, source, exe):
        self.s, self.e, self.moves = source, exe, []
        for c in source.checks:
            c['state'], c['now'], c['note'] = None, c['at'], ''
        rows = [c for c in source.checks if c['kind'] == 'bytes']
        for c in rows:
            if exe.at(c['at'], len(c['what'])) == c['what']:
                c['state'], c['found'] = FITS, []
            else:
                c['found'] = exe.find(c['what'])
                if len(c['found']) == 1 and len(c['what']) >= 5:
                    c['state'], c['now'] = MOVED, c['found'][0]
        self.sure(rows)
        for c in rows:
            self.settle(c)
        self.sure(rows)
        for c in source.checks:
            if c['kind'] == 'leads':
                self.leads(c)
        self.sure(source.checks)
        for c in source.checks:
            if c['kind'] in ('pointer', 'table'):
                self.pointer(c)
        self.sure(source.checks)

    def sure(self, checks):
        moved = {}
        for c in checks:
            if c['kind'] == 'bytes' and (c['state'] == MOVED or c['state'] == FITS and len(c['what']) >= 8):
                moved[c['at']] = c['now'] - c['at']
            elif c['kind'] != 'bytes' and c['state'] in (FITS, MOVED):
                moved.setdefault(c['what'], c['to'] - c['what'])
        self.moves = sorted(moved.items())

    def around(self, at):
        i = bisect.bisect_left(self.moves, (at, -1 << 60))
        near = [m for m in (self.moves[i - 1] if i else None, self.moves[i] if i < len(self.moves) else None) if m]
        return list(dict.fromkeys(d for _, d in near))

    def settle(self, c):
        by = self.around(c['at'])
        if c['state'] == FITS:
            if len(c['what']) < 8 and by and 0 not in by:
                c['state'], c['note'] = PROBABLY, 'it fits where it was, but its neighbours moved'
                if (there := [c['at'] + d for d in by if self.e.at(c['at'] + d, len(c['what'])) == c['what']]):
                    c['now'] = there[0]
            return
        if c['state'] == MOVED:
            return
        there = [c['at'] + d for d in by if c['at'] + d in c['found'] or self.e.at(c['at'] + d, len(c['what'])) == c['what']]
        if len(there) == 1:
            c['state'], c['now'], c['note'] = PROBABLY, there[0], 'as far as its neighbours; these bytes stand in %s places' % (len(c['found']) if len(c['found']) < 200 else '200 or more')
        elif c['found']:
            c['state'], c['now'], c['note'] = MANY, None, 'in %s places' % (len(c['found']) if len(c['found']) < 200 else '200 or more')
        else:
            c['state'], c['now'] = GONE, None
            for d in by:
                now = self.e.at(c['at'] + d, len(c['what']))
                same = sum(x == y for x, y in zip(now, c['what']))
                if same * 2 > len(c['what']):
                    c['now'], c['note'] = c['at'] + d, '%d of %d bytes are the same at %X, where its neighbours went (an address inside it changed?)' % (same, len(c['what']), c['at'] + d)

    def leads(self, c):
        c['to'] = self.e.rel(c['at'])
        if c['to'] == c['what']:
            c['state'] = FITS
            return
        known = {x['now'] for x in self.s.checks if x['kind'] == 'bytes' and x['at'] == c['what'] and x['state'] in (MOVED, FITS, PROBABLY)}
        for d in dict.fromkeys(self.around(c['at']) + [0]):
            to = self.e.rel(c['at'] + d)
            if to is not None and 0x1000 <= to < self.e.size and (to in known or (not known and d in self.around(c['at']))):
                c['now'], c['to'] = c['at'] + d, to
                c['state'] = MOVED if to in known else PROBABLY
                c['note'] = 'leads to %X, was %X' % (to, c['what'])
                return
        c['state'], c['now'], c['to'] = GONE, None, None

    def pointer(self, c):
        first = self.e.pointer(c['at'])
        if c['kind'] == 'table':
            head = self.e.at(first, 8) if first is not None and 0x1000 <= first < self.e.size else b''
            c['to'] = self.e.rel(first + 3) if head[:3] == b'\x48\x8D\x05' and head[7:] == b'\xC3' else None
        else:
            c['to'] = first
        if c['to'] == c['what']:
            c['state'] = FITS
            return
        c['state'], c['now'], c['to'] = GONE, None, None
        if c['kind'] == 'table':
            return
        for x in self.s.checks:
            if x['kind'] == 'bytes' and x['at'] == c['what'] and x['state'] in (FITS, MOVED, PROBABLY):
                found = [f for f in self.e.find(struct.pack('<Q', self.e.base + x['now'])) if f % 8 == 0]
                near = [f for f in found if f - c['at'] in self.around(c['at'])]
                if len(found) == 1 or len(near) == 1:
                    c['now'], c['to'] = (near or found)[0], x['now']
                    c['state'], c['note'] = MOVED if len(found) == 1 and x['state'] != PROBABLY else PROBABLY, 'holds %X' % x['now']
                elif found:
                    c['state'], c['note'] = MANY, '%d places hold %X' % (len(found), x['now'])
                return

    def of(self, address):
        for c in self.s.checks:
            if c['kind'] == 'bytes' and c['at'] <= address < c['at'] + len(c['what']) or c['kind'] == 'leads' and c['at'] - 3 <= address <= c['at'] + 4 or \
                    c['kind'] in ('pointer', 'table') and 0 <= c['at'] - address < 0x400 or c['kind'] != 'bytes' and c['what'] == address:
                yield c

    def unchecked(self):
        return sorted(a for a in self.s.used if a < self.e.size and not any(self.of(a)))

    def unseen(self):
        new = lambda v: 0x10000 <= v < self.e.size and v not in self.s.used and not any(self.of(v))
        found = {v: n for n, v in self.s.names.items() if isinstance(v, int) and new(v)}
        for f, t in self.s.files.items():
            for m in re.finditer(r'\b0x[0-9A-F]{5,8}(?=u?\b)', t) if f not in NO_ADDRESSES else ():
                if new(v := int(m.group(), 16)):
                    found.setdefault(v, 'written out in %s:%d' % (f, self.s.line(t, m.start())))
        return sorted(found.items())


def known_versions(folder):
    t = plain(open(os.path.join(folder, 'known_game.h'), encoding='utf-8').read())
    return [tuple(int(x, 16) for x in m.groups()) for m in re.finditer(r'\{\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),', t)]


def report(port, folder, every=False, out=print):
    s, e = port.s, port.e
    same = (e.stamp, e.size, e.entry) in known_versions(folder)
    out('This DS2.exe: stamp %08X, size %X, entry %X: %s' % (e.stamp, e.size, e.entry, 'the version the mod knows' if same else 'ANOTHER VERSION than the mod knows'))
    count = {k: sum(c['state'] == k for c in s.checks) for k in (FITS, MOVED, PROBABLY, MANY, GONE)}
    out('Checks: %d | ' % len(s.checks) + ', '.join('%s %d' % x for x in count.items()))
    for c in sorted(s.checks, key=lambda c: (c['where'].split(':')[0], c['at'])):
        if c['state'] != FITS or every:
            went = '' if c['state'] == FITS else ' to %X (%+X)' % (c['now'], c['now'] - c['at']) if c['state'] in (MOVED, PROBABLY) else ''
            out('  %-9s %s %X%s  %s%s' % (c['state'], c['kind'], c['at'], went, c['where'], ': ' + c['note'] if c['note'] else ''))
    no = port.unchecked()
    out('Fixed addresses used: %d. Held by no check: %d. Each of these needs a look before the new version is let in:' % (len(s.used), len(no)))
    for a in no:
        by = port.around(a)
        out('  no check  %X  %s, %s%s' % (a, *s.used[a], '' if by == [0] or not by else ': its neighbours moved by ' + ' or '.join('%+X' % d for d in by)))
    unseen = port.unseen()
    out('Numbers that could be addresses, with no use this tool can read: %d' % len(unseen))
    for v, n in unseen:
        out('  not sure  %X  %s' % (v, n))
    out('Checks this tool cannot read: %d. In fullgame.dll, which is not looked at here: %d' % (len(s.unread), s.elsewhere))
    for where, what in s.unread:
        out('  unread    %s  %s' % (where, what[:120]))
    return 0 if count[FITS] == len(s.checks) else 1


def main():
    args = [a for a in sys.argv[1:] if a != '--all']
    if args:
        path = args[0]
    else:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import mod_install
        path = os.path.join(mod_install.steam_game_dir(), 'DS2.exe')
    if not os.path.isfile(path):
        sys.exit('No such file: ' + path)
    folder = os.path.join(ROOT, 'mod', 'src')
    sys.exit(report(Port(Source(folder), Exe(path)), folder, '--all' in sys.argv))


if __name__ == '__main__':
    main()
