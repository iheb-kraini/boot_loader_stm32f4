# STM32F4 Secure XMODEM Bootloader

A small bootloader for the STM32F4 (VGT6) that receives firmware over UART using XMODEM and only boots applications signed with an Ed25519 key. Developed and tested in Renode, with Tera Term as the XMODEM sender.

## Repository layout

| Path | What it is |
|---|---|
| `boot_loader_stm32f4vgt6/` | The bootloader (STM32CubeIDE project) |
| `hello_world/` | Test application, linked to run from `0x08008000` |
| `main.py` | Generates the Ed25519 key pair |
| `sign.py` | Pads the app, signs it, and builds the final image |
| `private.key` | Signing key. **Never commit it** (it is in `.gitignore`) |
| `out.bin` | Example output of `sign.py`, ready to send |

## Flash memory map

| Range | Size | Content |
|---|---|---|
| `0x08000000` - `0x08007FFF` | 32 KB | Bootloader (sectors 0-1) |
| `0x08008000` - `0x0801FF7F` | 0x17F80 | Application, padded with `0xFF` (the signed range) |
| `0x0801FF80` - `0x0801FFFF` | 128 B | Header |

Header layout (little-endian):

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | Magic number |
| 4 | 64 | Ed25519 signature over the application range |
| 68 | 60 | Padding (`0xFF`) |

The full image is exactly `0x18000` bytes (96 KB). The header is the last 128 bytes, so it arrives last during the transfer: an interrupted transfer leaves it erased and the app is refused.

These constants live in `constant.h` (bootloader) and at the top of `sign.py`. **They must match.** If the bootloader rejects a good image, check them first.

## Boot flow

1. Check whether flash mode was requested (button/pin).
2. Check the header magic.
3. Verify the signature over `APP_START` to `HEADER_START` with the public key built into the bootloader.
4. Check the app's initial stack pointer and reset handler.
5. Tear down peripherals, set `VTOR`, and jump.

If any step fails, the bootloader stays in flash mode and waits for an XMODEM transfer.

## Signing

The scheme uses Ed25519 (standard, SHA-512 based) with [Monocypher](https://monocypher.org/) on the bootloader side. Copy `monocypher.c/.h` and `monocypher-ed25519.c/.h` into the bootloader and only use the `crypto_ed25519_*` functions.

- The **private key** stays on the PC and signs images.
- The **public key** is a constant array (`PUBLIC_KEY`) in the bootloader.
- A CRC only catches line noise; the signature is what proves the image came from the key owner.

## Usage

### 1. Generate keys (once)

```
python main.py
```

Paste the printed bytes into the `PUBLIC_KEY[32]` array in the bootloader's `constant.h`. Keep `private.key` out of git.

### 2. Build the application

- Linker script: `FLASH` origin `0x08008000`, length `0x17F80`.
- `system_stm32f4xx.c`: `VECT_TAB_OFFSET` = `0x8000`.
- Post-build step to produce the `.bin`:

```
arm-none-eabi-objcopy -O binary --gap-fill 0xFF ${ProjName}.elf ${ProjName}.bin
```

### 3. Sign

```
python sign.py app.bin private.key out.bin
```

Requires `pip install cryptography`.

### 4. Flash

With the bootloader in flash mode, in Tera Term: **File > Transfer > XMODEM > Send**, choose `out.bin`, and select **XMODEM (CRC)** or **XMODEM (1K)**, not the checksum mode.

### 5. Boot

Reset the board. The bootloader verifies the signature and jumps to the app.

## Renode notes

- `machine Reset` starts the CPU at address `0x0`, where nothing is mapped. Add a `reset` macro to the `.resc` that runs `sysbus LoadELF` for the bootloader (this leaves the app region untouched), or set the CPU's vector table offset to `0x08000000`.
- The warning about `FLASH_CR` `PSIZE` is harmless: the Renode flash model doesn't implement that field.
- Renode does not simulate write/read protection, so re-test on real hardware.

## Security notes

- Never commit `private.key`. If it ever leaks, generate a new pair and update `PUBLIC_KEY`.
- The signature is verified at every boot, not only after a transfer.
- The public key is only trustworthy if the bootloader can't be overwritten. On real hardware, enable write protection (WRP) on sectors 0 and 1.

## Requirements

- STM32CubeIDE
- Renode
- Tera Term
- Python 3 with `cryptography`
- Monocypher (BSD-2-Clause or CC0)