#!/usr/bin/env python3
"""Extract the 263-byte FNX XOR key from your own legitimate copy of the game binary."""
import sys
from pathlib import Path

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 tools/extract_fnx_key.py <path-to-libcocos2dcpp.so> [output-fnx.key]")
        sys.exit(1)
    src = Path(sys.argv[1])
    dst = Path(sys.argv[2]) if len(sys.argv) >= 3 else Path("assets/fnx.key")
    data = src.read_bytes()
    # Locate the 263-byte key table by its known 8-byte header signature
    sig = bytes([0x5B, 0x42, 0x9D, 0xB1, 0xB4, 0x40, 0xDB, 0x83])
    pos = data.find(sig)
    if pos < 0 or pos + 263 > len(data):
        print("Error: key signature not found in", src)
        sys.exit(1)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(data[pos:pos + 263])
    print(f"Wrote 263-byte key to {dst}")

if __name__ == "__main__":
    main()
