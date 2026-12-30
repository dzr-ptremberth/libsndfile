"""Writes test FLAC files into the directory given as argument, using the flac tool."""
import math
import random
import struct
import subprocess
import sys

RATE = 44100


def pcm(bits, channels, frames, noise):
    rng = random.Random(bits * 100 + channels)
    top = (1 << (bits - 1)) - 1
    out = bytearray()
    for i in range(frames):
        for c in range(channels):
            x = 0.6 * math.sin(i * 0.01 * (c + 1)) + noise * rng.uniform(-1, 1)
            v = max(-top - 1, min(top, int(x * top)))
            out += struct.pack("<i", v)[: bits // 8]
    return bytes(out)


def encode(path, bits, channels, frames, noise):
    cmd = ["flac", "--silent", "--force", "--force-raw-format", "--endian=little",
           "--sign=signed", f"--bps={bits}", f"--channels={channels}",
           f"--sample-rate={RATE}", "-o", path, "-"]
    return subprocess.run(cmd, input=pcm(bits, channels, frames, noise)).returncode == 0


out = sys.argv[1]
for bits in (8, 16, 24, 32):
    for channels in range(1, 9):
        # Loud noise, so that all the bits are exercised.
        if not encode(f"{out}/check_{bits}bit_{channels}ch.flac", bits, channels, 20000, 0.39):
            if bits != 32:  # flac before 1.4 cannot encode 32 bits
                sys.exit(f"cannot encode {bits} bit, {channels} channels")
for name, bits, channels in (("16bit_mono", 16, 1), ("16bit_stereo", 16, 2), ("24bit_stereo", 24, 2)):
    if not encode(f"{out}/bench_{name}.flac", bits, channels, 120 * RATE, 0.01):
        sys.exit(f"cannot encode {name}")
