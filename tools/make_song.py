import os, struct, subprocess, sys

FROM, LONG, ID = 132.0, 13.4, 7001
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'mod', 'src', 'evenfall.res')


def entry(kind, name, data):
    head = struct.pack('<HHHHIHHII', 0xFFFF, kind, 0xFFFF, name, 0, 0x30 if data else 0, 0, 0, 0)
    return struct.pack('<II', len(data), 8 + len(head)) + head + data + b'\0' * (-len(data) % 4)


if __name__ == '__main__':
    pcm = subprocess.check_output(['ffmpeg', '-v', 'error', '-ss', str(FROM), '-t', str(LONG), '-i', sys.argv[1], '-af',
                                   'afade=t=in:st=0:d=1.2:curve=qsin,afade=t=out:st=9.6:d=3.8:curve=qsin', '-ar', '44100', '-ac', '2', '-f', 's16le', '-'])
    assert len(pcm) == round(LONG * 44100) * 4, len(pcm)
    with open(OUT, 'wb') as f:
        f.write(entry(0, 0, b'') + entry(10, ID, pcm))
    print('%s: %d bytes of sound' % (OUT, len(pcm)))
