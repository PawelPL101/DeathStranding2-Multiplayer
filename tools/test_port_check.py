import os, shutil, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import port_check as p

bad = 0


def check(ok, what):
    global bad
    print('%s  %s' % ('ok  ' if ok else 'FAIL', what))
    bad += not ok


def program(code, data, stamp=0x6A3DAE46):
    head = bytearray(0x400)
    head[:2] = b'MZ'
    struct.pack_into('<I', head, 0x3C, 0x80)
    head[0x80:0x84] = b'PE\0\0'
    struct.pack_into('<HHIIIHH', head, 0x84, 0x8664, 2, stamp, 0, 0, 0xF0, 0x22)
    opt = 0x98
    struct.pack_into('<H', head, opt, 0x20B)
    struct.pack_into('<I', head, opt + 16, 0x1000)
    struct.pack_into('<Q', head, opt + 24, 0x140000000)
    struct.pack_into('<I', head, opt + 56, 0x20000)
    code, data = code.ljust(0xF000, b'\xCC'), data.ljust(0x2000, b'\0')
    struct.pack_into('<8sIIIIIIHHI', head, opt + 0xF0, b'.text', len(code), 0x1000, len(code), 0x400, 0, 0, 0, 0, 0x60000020)
    struct.pack_into('<8sIIIIIIHHI', head, opt + 0x118, b'.rdata', len(data), 0x10000, len(data), 0x400 + len(code), 0, 0, 0, 0, 0x40000040)
    return bytes(head) + code + data


SOURCE = r"""
constexpr uint32_t kOne = 0x1100, kTwo = 0x1200, kThree = 0x1300, kSlotTable = 0x10100, kGlobal = 0x10800;  // 0x99999: only words
constexpr uint32_t kBack[] = {0x1185, 0x1285}, kNobody = 0x10900, kFour = 0x1400, kNever = 0x10A00;
const char* const words = "memcmp(b + 0x77777, no, 4) // {0x88888, 2, {0x01, 0x02}}";
inline bool Look() {
    const BYTE one[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x11, 0x12}, two[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83};
    const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kThree + 2, 6, {0x31, 0x32, 0x33, 0x34, 0x35, 0x36}},  // a comment with, commas {and brackets}
        {kFour, 8, {0xC3, 0x90, 0xC3, 0x91, 0xC3, 0x92, 0xC3, 0x93}},
        // {0x1500, 4, {0x01, 0x02, 0x03, 0x04}},  a check that was taken out
    };
    if (memcmp(b + kOne, one, sizeof(one)) || memcmp(b + kTwo, two, 8)) return false;
    for (const auto& k : known) if (memcmp(b + k.at, k.bytes, k.n)) return false;
    auto starts = [&](uint32_t back, uint32_t what) { return b[back - 5] == 0xE8 && static_cast<uint32_t>(back + Rd<int32_t>(b, back - 4)) == what; };
    for (uint32_t back : kBack)
        if (!starts(back, kOne)) return false;
    auto to = [&](uint32_t at, uint32_t target) { return at + 7 + Rd<int32_t>(b, at + 3) == target; };
    if (!to(0x1210, kGlobal)) return false;
    Call<void>(kNobody, Global(kGlobal));
    return Rd<const BYTE*>(b, kSlotTable + 0x10) == b + kOne;
}
"""
KNOWN = 'constexpr KnownBuild kRealBuilds[] = {\n    {0x6A3DAE46, 0x00020000, 0x00001000, "1"},\n};\n'
ONE, TWO = bytes.fromhex('48895C2408571112'), bytes.fromhex('48895C2408574883')


def made_up(one=0x1100, two=0x1200, three=0x1302, four=b'\xC3\x90\xC3\x91\xC3\x92\xC3\x93', backs=(0x1185, 0x1285), loads=0x1210, glob=0x10800, slot=0x10110, twos=(0x3000, 0x3100), stamp=0x6A3DAE46):
    code, data = bytearray(b'\xCC' * 0xF000), bytearray(0x2000)

    def put(rva, what):
        code[rva - 0x1000:rva - 0x1000 + len(what)] = what
    for rva, what in ((one, ONE), (two, TWO), (three, b'123456'), (0x1400, four)) + tuple((t, TWO) for t in twos):
        if rva:
            put(rva, what)
    for back in backs:
        put(back - 5, b'\xE8' + struct.pack('<i', one - back))
    put(loads, b'\x48\x8B\x0D' + struct.pack('<i', glob - loads - 7))
    struct.pack_into('<Q', data, slot - 0x10000, 0x140000000 + one)
    return program(bytes(code), bytes(data), stamp)


def small(folder):
    src = os.path.join(folder, 'src')
    os.makedirs(src)
    open(os.path.join(src, 'a.h'), 'w').write(SOURCE)
    open(os.path.join(src, 'known_game.h'), 'w').write(KNOWN)
    exe = os.path.join(folder, 'made-up.exe')

    def look(**how):
        open(exe, 'wb').write(made_up(**how))
        said, port = [], p.Port(p.Source(src), p.Exe(exe))
        code = p.report(port, src, False, said.append)
        return port, said, code

    def state(port, at, kind='bytes'):
        return next(((c['state'], c['now']) for c in port.s.checks if c['at'] == at and c['kind'] == kind), None)
    port, said, code = look()
    check(sorted((c['kind'], c['at']) for c in port.s.checks) == [('bytes', 0x1100), ('bytes', 0x1200), ('bytes', 0x1302), ('bytes', 0x1400), ('leads', 0x1181), ('leads', 0x1213), ('leads', 0x1281), ('pointer', 0x10110)],
          'source: every kind of check is read with its place, also in a loop; nothing out of comments and texts')
    check(code == 0 and all(c['state'] == p.FITS for c in port.s.checks) and 'the version the mod knows' in said[0], 'the known version: everything fits')
    check(port.unchecked() == [0x10900] and (0x10A00, 'kNever') in port.unseen(), 'an address that is used and that no check holds is named; so is one whose use is not seen')
    port, said, code = look(stamp=0x6A3DAE47)
    check(code == 0 and 'ANOTHER VERSION' in said[0], 'another stamp: said in the first line, also when every check fits')
    port, said, code = look(one=0x1140, two=0x1240, three=0x1342, backs=(0x11C5, 0x12C5), loads=0x1250, glob=0x10880, slot=0x10130)
    check(code == 1 and state(port, 0x1100) == (p.MOVED, 0x1140) and state(port, 0x1302) == (p.MOVED, 0x1342), 'moved: the same bytes in one other place')
    check(state(port, 0x1200) == (p.PROBABLY, 0x1240), 'the same bytes in three places: the one that moved as far as its neighbours, and only "probably"')
    check(state(port, 0x1181, 'leads') == (p.MOVED, 0x11C1) and state(port, 0x10110, 'pointer') == (p.MOVED, 0x10130), 'a call that moved with its function, and the slot that holds the function')
    lead = next(c for c in port.s.checks if c['at'] == 0x1213)
    check(lead['state'] == p.PROBABLY and lead['to'] == 0x10880, "the game's data: the code that loads an address says where it went")
    check(state(port, 0x1400) == (p.FITS, 0x1400), 'what did not move still fits')
    port, said, code = look(two=0, three=0x1302, four=b'\xC3\x90\xC3\x91\xC3\x92\x05\x06')
    check(state(port, 0x1200)[0] == p.MANY and state(port, 0x1400) == (p.GONE, 0x1400), 'in two other places and no neighbour that says which: many. A changed function: gone, with what is still the same')
    check(any('6 of 8 bytes are the same' in x for x in said), '... and how much of it is still the same')
    port, said, code = look(two=0, three=0, twos=())
    check(state(port, 0x1200) == (p.GONE, None) and state(port, 0x1302) == (p.GONE, None), 'nowhere: gone, and no place is made up')
    open(os.path.join(src, 'a.h'), 'a').write('inline bool More() { return !memcmp(b + kUnknown, odd, sizeof(odd)); }\n')
    port, said, code = look()
    check(len(port.s.unread) == 1 and any('unread' in x and 'kUnknown' in x for x in said), 'a check that cannot be read is named, not left out')


def update(b, exe, checks, stretches):
    here = lambda rva: next(ra + rva - va for va, size, ra, _ in exe.secs if va <= rva < va + size)
    new = lambda rva: rva + next((far for first, last, far in stretches if first <= rva < last - far), 0)
    for first, last, far in stretches:
        b[here(first):here(last)] = b'\xCC' * far + b[here(first):here(last - far)]
    for c in checks:
        if c['kind'] == 'leads':
            struct.pack_into('<i', b, here(new(c['at'])), new(c['what']) - new(c['at']) - 4)
        elif c['kind'] == 'pointer':
            struct.pack_into('<Q', b, here(c['at']), exe.base + new(c['what']))
    return here, new


def real(folder):
    sys.path.insert(0, HERE)
    import mod_install
    game = os.path.join(mod_install.steam_game_dir(), 'DS2.exe')
    src = os.path.join(p.ROOT, 'mod', 'src')
    exe = p.Exe(game)
    port = p.Port(p.Source(src), exe)
    said = []
    code = p.report(port, src, False, said.append)
    print('      ' + said[1])
    check(code == 0 and len(port.s.checks) >= 900 and 'the version the mod knows' in said[0], "the real DS2.exe: every check of the mod's source fits (%d), so the source is read right" % len(port.s.checks))
    check(not port.s.unread, 'and there is no check it cannot read')
    copy = os.path.join(folder, 'DS2-changed.exe')
    shutil.copyfile(game, copy)
    b = bytearray(open(copy, 'rb').read())
    checks = port.s.checks
    here, new = update(b, exe, checks, ((0x1F90000, 0x2040000, 0x40), (0x100000, 0x260000, 0x230)))
    rewritten = next(c for c in checks if c['kind'] == 'bytes' and c['at'] == 0x27D670)
    b[here(0x27D670):here(0x27D670) + 16] = bytes(x ^ 0x5A for x in rewritten['what'][:16])
    struct.pack_into('<i', b, here(0x4F9590) + 3, 0x5D44A89)
    struct.pack_into('<I', b, struct.unpack_from('<I', b, 0x3C)[0] + 8, 0x6A3DAE47)
    open(copy, 'wb').write(b)
    was = open(copy, 'rb').read()
    r = subprocess.run([sys.executable, os.path.join(HERE, 'port_check.py'), copy], capture_output=True, text=True, errors='replace')
    check(r.returncode == 1 and 'ANOTHER VERSION' in r.stdout and not r.stderr and open(copy, 'rb').read() == was, 'the changed copy, as a command: it says so, ends with 1, and has not touched the file')
    changed = p.Port(p.Source(src), p.Exe(copy))
    count, wrong, all_moved = {}, [], 0
    for c in changed.s.checks:
        want = new(c['at'])
        all_moved += want != c['at']
        count[c['state']] = count.get(c['state'], 0) + 1
        if c['state'] in (p.FITS, p.MOVED, p.PROBABLY) and c['now'] != want:
            wrong.append((c['state'], '%X' % c['at'], '%X' % c['now'], c['where']))
    print('      %d checks stand elsewhere now; %s' % (all_moved, ', '.join('%s %d' % x for x in sorted(count.items()))))
    for w in wrong[:10]:
        print('      wrong: %s %s -> %s  %s' % w)
    check(all_moved > 100 and not wrong, 'every place it names is the right one')
    lost = [c for c in changed.s.checks if c['state'] in (p.MANY, p.GONE)]
    for c in lost[:10]:
        print('      lost: %s %s %X %s %s' % (c['state'], c['kind'], c['at'], c['where'], c['note']))
    check({0x27D670} <= {c['at'] for c in lost} and len(lost) <= all_moved // 20, 'the rewritten function is gone, and at most one in twenty of the moved ones is left for a person to find')
    load = next(c for c in changed.s.checks if c['at'] == 0x4F9590)
    check(load['state'] == p.GONE and 'bytes are the same at 4F9590' in load['note'], 'a check with an address inside it: gone, but it says that the rest is still there')


def main():
    folder = tempfile.mkdtemp(prefix='ds2coop-port-')
    try:
        small(folder)
        if '--small' not in sys.argv:
            real(folder)
    finally:
        shutil.rmtree(folder)
    check(not os.path.exists(folder), 'the copy is deleted')
    print('ALL OK' if not bad else '%d FAILED' % bad)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
