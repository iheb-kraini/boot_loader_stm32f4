#!/usr/bin/env python3
"""usage: python sign.py app.bin private.key out.bin"""
import struct, sys
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

# --- must match constant.h ---
APP_START    = 0x08008000
APP_END      = 0x08020000
HEADER_SIZE  = 128
HEADER_START = APP_END - HEADER_SIZE
APP_AREA     = HEADER_START - APP_START      # 0x17F80 bytes, the signed range
MAGIC        = 0xA5C3F00D                    # same value as HEADER_MAGIC
PAD          = 0xFF
RAM_START, RAM_END = 0x20000000, 0x20020000


def main(bin_path, key_path, out_path):
    app = open(bin_path, "rb").read()

    if len(app) > APP_AREA:
        sys.exit(f"app is {len(app)} bytes, max is {APP_AREA}")

    sp = struct.unpack("<I", app[:4])[0]
    if not RAM_START <= sp <= RAM_END:
        sys.exit(f"first word {sp:#x} is not a RAM address: is the app linked at {APP_START:#x}?")

    app += bytes([PAD]) * (APP_AREA - len(app))

    key = Ed25519PrivateKey.from_private_bytes(open(key_path, "rb").read())
    sig = key.sign(app)
    key.public_key().verify(sig, app)        # raises if something is wrong

    header = struct.pack("<I", MAGIC) + sig
    header += bytes([PAD]) * (HEADER_SIZE - len(header))

    image = app + header
    assert len(image) == APP_END - APP_START
    open(out_path, "wb").write(image)
    print(f"wrote {out_path}: {len(image):#x} bytes, signed {len(app):#x} bytes")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])