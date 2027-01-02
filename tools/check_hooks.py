import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ds2static import DEFAULT_EXE, Image

SRC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'mod', 'src')


def split(text):
    out, depth, one = [], 0, ''
    for c in text:
        depth += (c in '([{') - (c in ')]}')
        if c == ',' and not depth:
            out.append(one.strip())
            one = ''
        else:
            one += c
    return out + [one.strip()]


def inside(text, at):
    depth = 0
    for i in range(at, len(text)):
        depth += (text[i] in '([{') - (text[i] in ')]}')
        if not depth:
            return text[at + 1:i]
    return None


def plain(text):
    return re.sub(r'/\*.*?\*/', '', re.sub(r'//[^\n]*', '', text), flags=re.S)


def number(word):
    return int(word, 0) if re.fullmatch(r'0x[0-9A-Fa-f]+|\d+', word) else None


class Source:
    def __init__(self, folder):
        self.files = {n: plain(open(os.path.join(folder, n), encoding='utf-8').read()) for n in sorted(os.listdir(folder)) if n.endswith(('.h', '.cpp'))}
        self.names, self.lists = {}, {}
        for text in self.files.values():
            for m in re.finditer(r'constexpr\s+(?:uint32_t|uint64_t|int|size_t)\s+([^;]+);', text):
                for part in split(m.group(1)):
                    name, _, value = (x.strip() for x in part.partition('='))
                    many = re.fullmatch(r'(\w+)\s*\[\w*\]', name)
                    if many and value.startswith('{'):
                        self.lists[many.group(1)] = [number(x) for x in split(value[1:-1])]
                    elif number(value) is not None:
                        self.names[name] = number(value)

    def value(self, word):
        word = word.strip()
        if number(word) is not None:
            return number(word)
        m = re.fullmatch(r'(\w+)\[(\d+)\]', word)
        if m and m.group(1) in self.lists and int(m.group(2)) < len(self.lists[m.group(1)]):
            return self.lists[m.group(1)][int(m.group(2))]
        return self.names.get(word)

    def size(self, text, before, word):
        if number(word) is not None:
            return number(word)
        m = re.fullmatch(r'sizeof\((\w+)\)', word)
        found = [f for f in re.finditer(r'\b%s\[\]\s*=\s*\{' % m.group(1), text) if f.start() < before] if m else []
        return len(split(inside(text, found[-1].end() - 1).rstrip(', \n'))) if found else None

    def hooks(self):
        for name, text in self.files.items():
            for m in re.finditer(r'\.Prepare\(', text):
                args = split(inside(text, m.end() - 1))
                if len(args) != 4:
                    continue
                line = text.count('\n', 0, m.start()) + 1
                at = re.fullmatch(r'(?:g_echo\.base|e\.base|base|b)\s*\+\s*(.+)', args[1])
                where = at.group(1) if at else args[1]
                maker = re.findall(r'const auto (\w+) = \[&\]\(Detour& \w+, uint32_t %s, const void\* \w+, size_t %s\)' % (where, args[3]), text[:m.start()]) if where.isidentifier() else []
                if maker:
                    for c in re.finditer(r'\b%s\(' % maker[-1], text[m.end():]):
                        one = split(inside(text, m.end() + c.end() - 1))
                        if len(one) == 4:
                            yield name, text.count('\n', 0, m.end() + c.start()) + 1, one[1], self.value(one[1]), self.size(text, m.end() + c.start(), one[3])
                    continue
                table = re.fullmatch(r'(\w+)\[(\w+)\]\.(\w+)', where)
                if table:
                    yield from ((name, line, what, o, n) for what, o, n in self.table(text, m.start(), table.group(1), table.group(3), args[3]))
                else:
                    yield name, line, where, self.value(where), self.size(text, m.start(), args[3])

    def table(self, text, before, name, field, stolen):
        found = [f for f in re.finditer(r'\b%s\[\w*\]\s*=\s*\{' % name, text) if f.start() < before]
        rows = split(inside(text, found[-1].end() - 1)) if found else []
        if not rows:
            yield name, None, None
        for row in filter(None, rows):
            cells = split(row.strip()[1:-1])
            fixed = number(stolen)
            count = fixed if fixed is not None else next((number(c) for c in reversed(cells) if number(c) is not None and 5 <= number(c) <= 16), None)
            yield cells[0], next((v for v in map(self.value, cells) if v and v > 0x1000), None), count


ANSWERED = {('story_steps.h', 'kStepSwitch'): 'if (!step) return nullptr;'}


def faults(img, at, stolen):
    if at % 8:
        yield 'does not begin at a multiple of 8'
    if not 5 <= stolen <= 16:
        yield f'{stolen} bytes: 5 to 16 can be moved'
    o, used = img.off(at), 0
    if o is None or img.section(at) is None:
        yield 'is not in the game'
        return
    for ins in img.md.disasm(img.b[o:o + 40], at):
        if used >= stolen:
            break
        used += ins.size
        if 'rip' in ins.op_str:
            yield f'moves "{ins.mnemonic} {ins.op_str}", which counts from where it stands'
        if (ins.mnemonic[0] == 'j' or ins.mnemonic.startswith(('call', 'loop', 'xbegin'))) and number(ins.op_str) is not None:
            yield f'moves "{ins.mnemonic} {ins.op_str}", which jumps by how far it is'
        if ins.mnemonic.startswith(('ret', 'int3')):
            yield 'the function ends inside the moved bytes'
    if used != stolen:
        yield f'cuts an instruction in two ({used} bytes are whole, {stolen} are moved)'
    f = img.func_at(at)
    if f and f[0] <= at < f[1]:
        first = img.off(f[0])
        for ins in img.md.disasm(img.b[first:first + f[1] - f[0]], f[0]):
            if ins.mnemonic[0] == 'j' and number(ins.op_str) is not None and at < number(ins.op_str) < at + stolen:
                yield f'the game jumps into the moved bytes from {ins.address:X}'


def check(exe=DEFAULT_EXE, folder=SRC, say=print):
    img, bad, seen = Image(exe), 0, 0
    source = Source(folder)
    for name, line, what, at, stolen in source.hooks():
        seen += 1
        wrong = ['this tool cannot read it'] if at is None or stolen is None else list(faults(img, at, stolen))
        if ANSWERED.get((name, what), '\0') in source.files[name]:
            wrong = [w for w in wrong if 'moves "j' not in w or 'moves "jmp' in w]
        for w in wrong:
            bad += 1
            say(f'FAIL  hook {name}:{line} {what}{"" if at is None else f" ({at:X}, {stolen} bytes)"}: {w}')
    say(f'hooks: {seen} looked at, {bad} faults')
    return bad == 0 and seen > 0


def finds_bad(exe=DEFAULT_EXE):
    img, want = Image(exe), {'counts from where it stands': 0, 'jumps by how far it is': 0, 'cuts an instruction in two': 0, 'jumps into the moved bytes': 0, 'multiple of 8': 0}
    for at in img.fbeg[:60000]:
        for w in faults(img, at, 5):
            for k in want:
                want[k] += k in w
        if all(want.values()):
            return True
    return False


if __name__ == '__main__':
    sys.exit(0 if check(*sys.argv[1:2]) else 1)
