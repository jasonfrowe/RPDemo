#!/usr/bin/env python3
"""Pack WAV files for src/samples.c. The build runs this.

They must be 22050 Hz, mono, 16-bit. The output has the length of each in
bytes (16 bits, low byte first), and then their samples, 8-bit and unsigned as
the PCM device takes them.

Usage: pack_samples.py out.bin a.wav b.wav ...
"""

import struct
import sys
import wave

RATE = 22050


def samples(path):
    with wave.open(path, "rb") as w:
        if (w.getframerate(), w.getnchannels(), w.getsampwidth()) != (RATE, 1, 2):
            sys.exit(f"{path}: must be {RATE} Hz, mono, 16-bit")
        data = w.readframes(w.getnframes())
    if len(data) // 2 > 0xFFFF:
        sys.exit(f"{path}: longer than {0xFFFF / RATE:.1f} seconds")
    return bytes(min(255, (v + 32768 + 128) >> 8) for (v,) in struct.iter_unpack("<h", data))


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    packed = [samples(path) for path in sys.argv[2:]]
    with open(sys.argv[1], "wb") as f:
        for p in packed:
            f.write(struct.pack("<H", len(p)))
        for p in packed:
            f.write(p)


if __name__ == "__main__":
    main()
