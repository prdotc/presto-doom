"""Convert a user-supplied FON2 menu font into packed coverage and shade data."""
from bisect import bisect_right
import struct
import sys
from pathlib import Path


def extract(wad):
    magic, count, directory = struct.unpack_from("<4sII", wad)
    if magic not in (b"PWAD", b"IWAD") or directory + 16 * count > len(wad):
        raise ValueError("Invalid WAD directory")
    for start, size, name in struct.iter_unpack("<II8s", wad[directory:directory + 16 * count]):
        if name.rstrip(b"\0") == b"DBIGFONT" and start + size <= len(wad):
            return wad[start:start + size]
    raise ValueError("DBIGFONT missing")


# Midpoint-quantile fit: compare the supplied DBIGFONT "Sound Volume" at
# 168 x 15 against the pinned M_SVOL patch, excluding transparent pixels.
# Dark bevels occupy about 39% of the reference lettering.
LUMA_CUTS = (84, 88, 96, 164, 180, 196, 208, 220, 236, 252)
SHADE_CODES = (1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13)


def convert(data):
    sig, height, first, last, mono, _, colors, flags = struct.unpack_from("<4sH6B", data)
    if sig != b"FON2" or not 1 <= height <= 64 or first > 32 or last < 122 or flags:
        raise ValueError("Unsupported DBIGFONT metrics")
    count = last - first + 1
    widths = struct.unpack_from("<" + "H" * (1 if mono else count), data, 12)
    pos = 12 + 2 * len(widths)
    if mono:
        widths *= count
    palette = list(struct.iter_unpack("BBB", data[pos:pos + 3 * (colors + 1)]))
    pos += 3 * (colors + 1)
    shade_for_index = [0] + [
        SHADE_CODES[bisect_right(LUMA_CUTS, round(sum(rgb) / 3))]
        for rgb in palette[1:]
    ]
    offsets, packed = [], bytearray()
    for width in widths:
        if width > 64:
            raise ValueError("Invalid glyph width")
        offsets.append(len(packed))
        pixels = bytearray()
        while len(pixels) < width * height:
            op = data[pos]
            pos += 1
            if op < 128:
                pixels.extend(data[pos:pos + op + 1])
                pos += op + 1
            elif op > 128:
                pixels.extend([data[pos]] * (257 - op))
                pos += 1
        if len(pixels) != width * height:
            raise ValueError("Invalid glyph run")
        # Zero is transparent. The other nibble values retain the font's relief.
        shades = [shade_for_index[i] for i in pixels]
        shades.append(0)
        packed.extend((shades[i] << 4) | shades[i + 1] for i in range(0, len(pixels), 2))
    return first, height, widths, offsets, packed


def write_header(source, target):
    first, height, widths, offsets, packed = convert(extract(source.read_bytes()))
    with target.open("w") as out:
        print(f"constexpr unsigned first_char = {first}, glyph_height = {height};", file=out)
        advance = sum(widths[ord(c) - first] for c in "Sound Volume")
        if advance == 0:
            raise ValueError("Empty Sound Volume lettering")
        print(f"constexpr unsigned reference_advance = {advance};", file=out)
        for kind, name, values in (("uint8_t", "widths", widths), ("uint32_t", "offsets", offsets),
                                   ("uint8_t", "pixels", packed)):
            print(f"constexpr {kind} {name}[] = {{", file=out)
            for i in range(0, len(values), 24):
                print(", ".join(map(str, values[i:i + 24])) + ",", file=out)
            print("};", file=out)


if __name__ == "__main__":
    write_header(*(Path(arg) for arg in sys.argv[1:]))
