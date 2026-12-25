#!/usr/bin/env python3
"""Talks to firmware built with CONFIG_BFOX_DEBUG_CONSOLE=y.

  python tools/debug_console.py PORT COMMANDS [--out DIR]

COMMANDS is sent one character at a time:
  a: yellow button (C2)   p: next page   d: simulated beacons on/off
  i: next setting item    v: next setting value
  s: screenshot (saved as PNG)   1-9: just print the log for N seconds
Requires pyserial, which is part of the ESP-IDF Python environment."""
import argparse
import pathlib
import struct
import sys
import time
import zlib

import serial


def write_png(path, width, height, data):
    rows = bytearray()
    for y in range(height):
        rows.append(0)
        for x in range(width):
            v = struct.unpack_from(">H", data, (y * width + x) * 2)[0]
            rows += bytes(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31))

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    path.write_bytes(b"\x89PNG\r\n\x1a\n"
                     + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(bytes(rows))) + chunk(b"IEND", b""))


def log(port, seconds):
    end = time.time() + seconds
    while time.time() < end:
        line = port.readline()
        if line:
            print(line.decode(errors="replace").rstrip(), flush=True)


def screenshot(port, path):
    port.write(b"s")
    end = time.time() + 5
    while time.time() < end:
        line = port.readline()
        if line.startswith(b"SCREENSHOT "):
            width, height, size = map(int, line.split()[1:])
            data = b""
            while len(data) < size:
                part = port.read(size - len(data))
                if not part:
                    sys.exit(f"screenshot is incomplete ({len(data)}/{size})")
                data += part
            write_png(path, width, height, data)
            print(f"saved {path}")
            return
        if line:
            print(line.decode(errors="replace").rstrip())
    sys.exit("no response to the screenshot command")


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("port")
    parser.add_argument("commands")
    parser.add_argument("--out", type=pathlib.Path, default=pathlib.Path("."))
    args = parser.parse_args()

    args.out.mkdir(parents=True, exist_ok=True)
    count = 0
    with serial.Serial(args.port, 115200, timeout=1) as port:
        for command in args.commands:
            if command.isdigit():
                log(port, int(command))
            elif command == "s":
                screenshot(port, args.out / f"screenshot{count:02d}.png")
                count += 1
            else:
                port.write(command.encode())
                time.sleep(0.3)


if __name__ == "__main__":
    main()
