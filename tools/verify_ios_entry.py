#!/usr/bin/env python3
"""Verify the ARM64 Mach-O LC_MAIN points at the native LC entry shim."""
import pathlib
import re
import struct
import sys

CPU_ARM64 = 0x0100000C
LC_MAIN = 0x80000028
LC_SEGMENT_64 = 0x19


def entry_address(blob):
    # Gogio's lipo produces a FAT container even for a single slice.
    if blob[:4] == b"\xca\xfe\xba\xbe":
        count = struct.unpack_from(">I", blob, 4)[0]
        for i in range(count):
            cpu, _, offset, size, _ = struct.unpack_from(">5I", blob, 8 + 20 * i)
            if cpu == CPU_ARM64:
                blob = blob[offset:offset + size]
                break
        else:
            raise ValueError("No ARM64 slice")
    magic, cpu, _, filetype, count, _, _, _ = struct.unpack_from("<8I", blob)
    if magic != 0xFEEDFACF or cpu != CPU_ARM64 or filetype != 2:
        raise ValueError("Expected an ARM64 executable Mach-O")
    p, text, entry = 32, None, None
    for _ in range(count):
        cmd, size = struct.unpack_from("<II", blob, p)
        if size < 8 or p + size > len(blob):
            raise ValueError("Invalid load command")
        if cmd == LC_MAIN:
            entry = struct.unpack_from("<Q", blob, p + 8)[0]
        elif cmd == LC_SEGMENT_64 and blob[p + 8:p + 24].split(b"\0")[0] == b"__TEXT":
            text, _, fileoff, _ = struct.unpack_from("<4Q", blob, p + 24)
            if fileoff != 0:
                raise ValueError("Unexpected __TEXT file offset")
        p += size
    if text is None or entry is None:
        raise ValueError("Missing __TEXT or LC_MAIN")
    return text + entry


def main(executable, link_map):
    address = entry_address(pathlib.Path(executable).read_bytes())
    pattern = r"^\s*(0x[0-9A-Fa-f]+)\s+0x[0-9A-Fa-f]+\s+\[\s*\d+\]\s+_MusicDLEntry\s*$"
    symbols = re.findall(pattern, pathlib.Path(link_map).read_text(), flags=re.MULTILINE)
    if not symbols or address != int(symbols[0], 16):
        raise SystemExit(f"LC_MAIN entry 0x{address:x} does not point at _MusicDLEntry: {symbols}")
    print(f"Verified LC native entry at 0x{address:x}")


if __name__ == "__main__":
    main(*sys.argv[1:])
