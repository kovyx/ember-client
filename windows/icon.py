"""Writes the Ember mark as a Windows icon.   icon.py <output.ico>"""
import struct, sys, zlib
def png(n):                                              # smooth edges by 4x4 samples
    rows = b''
    for y in range(n):
        r = b'\0'
        for x in range(n):
            a = [0, 0, 0, 0]
            for s in range(16):
                px, py = (x + (s % 4 + .5) / 4) / n - .5, (y + (s // 4 + .5) / 4) / n - .5
                d, d2 = (px * px + py * py) ** .5, (px * px + (py - .06) ** 2) ** .5
                c = (255, 232, 222) if d2 < .17 else (255, 179, 71) if d < .29 else (255, 106, 43) if d < .47 else None
                if c: a = [a[0] + c[0], a[1] + c[1], a[2] + c[2], a[3] + 1]
            k = max(a[3], 1); r += bytes((a[0] // k, a[1] // k, a[2] // k, a[3] * 255 // 16))
        rows += r
    ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    return b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', n, n, 8, 6, 0, 0, 0)) + ch(b'IDAT', zlib.compress(rows, 9)) + ch(b'IEND', b'')
im = [(n, png(n)) for n in (16, 24, 32, 48, 64, 256)]
off, out = 6 + 16 * len(im), struct.pack('<HHH', 0, 1, len(im))
for n, d in im:
    out += struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 32, len(d), off); off += len(d)
open(sys.argv[1], 'wb').write(out + b''.join(d for _, d in im))
