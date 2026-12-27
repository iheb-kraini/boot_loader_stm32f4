#!/usr/bin/env python3
"""usage: python sign.py app.bin private.key out.bin version"""
import struct, sys
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

# --- must match constant.h ---
APP_START_A = 0x08020000
APP_START_B = 0x08080000
SLOT_SIZE   = APP_START_B - APP_START_A
HEADER_SIZE = 0x200                          # app is linked at slot + 0x200
MAX_APP     = SLOT_SIZE - HEADER_SIZE
MAGIC       = 0xA5C3F00D                     # HEADER_MAGIC_START
PAD         = 0xFF
RAM_START, RAM_END = 0x20000000, 0x20020000


def main(bin_path, key_path, out_path, version):
    app = open(bin_path, "rb").read()

    if not 8 <= len(app) <= MAX_APP:
        sys.exit(f"app is {len(app)} bytes, must be 8..{MAX_APP}")

    sp, reset = struct.unpack_from("<II", app)
    if not RAM_START <= sp <= RAM_END:
        sys.exit(f"first word {sp:#x} is not a RAM address")

    for name, start in (("A", APP_START_A), ("B", APP_START_B)):
        if start + HEADER_SIZE <= reset < start + HEADER_SIZE + len(app):
            break
    else:
        sys.exit(f"reset vector {reset:#x} is not in slot A or B, check ORIGIN")

    key = Ed25519PrivateKey.from_private_bytes(open(key_path, "rb").read())
    sig = key.sign(app)

    # magic, size, version, signature (same offsets as app_header_t)
    header = struct.pack("<IIB64s", MAGIC, len(app), int(version), sig)
    header += bytes([PAD]) * (HEADER_SIZE - len(header))

    open(out_path, "wb").write(header + app)
    print(f"wrote {out_path}: slot {name}, app {len(app):#x} bytes")


if __name__ == "__main__":
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    main(*sys.argv[1:])