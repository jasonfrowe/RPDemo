#!/usr/bin/env python3
"""Pack a VGM file of OPL2 music for src/music.c. The build runs this.

A VGM file has its waits in samples, 44100 to a second, and commands for many
other chips. All of that is sorted out here, on a fast computer, so that the
6502 only has to copy bytes. The format is described in src/music.c.

Usage: pack_opl.py in.vgm out.opl
"""

import struct
import sys

SAMPLES_PER_FRAME = 44100 // 60


def frames_of(vgm):
    """The register writes of each frame, and the frame that the song loops to."""
    def u32(at):
        return struct.unpack_from("<I", vgm, at)[0]

    if vgm[:4] != b"Vgm ":
        sys.exit("not a VGM file: is it a .vgz? Unzip it first")
    at = 0x34 + u32(0x34) if u32(0x34) else 0x40
    loop_at = 0x1C + u32(0x1C) if u32(0x1C) else None
    frames, samples, loop = [[]], 0, 0
    while True:
        if at == loop_at:
            # The loop starts with a frame of its own.
            if frames[-1]:
                frames.append([])
                samples = 0
            loop = len(frames) - 1
        command = vgm[at]
        if command == 0x5A:  # an OPL2 register
            frames[-1].append((vgm[at + 1], vgm[at + 2]))
            at += 3
            continue
        if command == 0x66:  # the end
            return frames, loop
        if command == 0x61:
            samples += vgm[at + 1] | vgm[at + 2] << 8
            at += 3
        elif command == 0x62:
            samples += 735
            at += 1
        elif command == 0x63:
            samples += 882
            at += 1
        elif 0x70 <= command <= 0x7F:
            samples += command - 0x6F
            at += 1
        else:
            sys.exit(f"VGM command 0x{command:02X}: only the OPL2 (YM3812) is supported")
        while samples >= SAMPLES_PER_FRAME:
            samples -= SAMPLES_PER_FRAME
            frames.append([])


def pack(frames, loop):
    out, wait, loop_offset = bytearray(4), 0, 4

    def flush():
        nonlocal wait
        while wait:
            out.append(128 + min(wait, 127))
            wait -= min(wait, 127)

    # The last frame only has what's left of the final wait.
    for i, writes in enumerate(frames[:-1] or frames):
        if i == loop:
            flush()
            loop_offset = len(out)
        if writes:
            flush()
        for first in range(0, len(writes), 127):
            some = writes[first:first + 127]
            out.append(len(some))
            for pair in some:
                out.extend(pair)
        wait += 1
    flush()
    out.append(0)
    struct.pack_into("<I", out, 0, loop_offset)
    return out


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[1], "rb") as f:
        packed = pack(*frames_of(f.read()))
    with open(sys.argv[2], "wb") as f:
        f.write(packed)


if __name__ == "__main__":
    main()
