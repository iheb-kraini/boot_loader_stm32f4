# STM32F4 Secure A/B Bootloader

A bootloader for the STM32F4 (VGT6) that updates firmware over UART, runs only signed applications, and keeps the running image untouched while a new one is installed. Developed and tested in Renode, with Tera Term as the XMODEM sender.

## Highlights

- **Signed firmware:** every image is verified with Ed25519 before it boots, on each reset.
- **Two application slots (A/B):** an update is always written to the inactive slot.
- **Commit after verify:** the new slot becomes active only once its signature checks out.
- **Versioning:** an update must declare a higher version than the installed one.
- **Defensive jump:** the stack pointer and reset handler are checked before control is handed over.

## Why two slots?

With a single slot, the old firmware is erased before the new one has arrived. A dropped cable or a bad file leaves the device with nothing to run.

Here the new image goes into the other slot. If the transfer or the signature check fails, no new record is written, so the previous slot is still the active one.

## Flash memory map

| Sector | Address | Size | Content |
|---|---|---|---|
| 0-1 | `0x08000000` | 32 KB | Bootloader |
| 2 | `0x08008000` | 16 KB | Slot records, area 1 |
| 3 | `0x0800C000` | 16 KB | Slot records, area 2 |
| 4 | `0x08010000` | 64 KB | Unused |
| 5-7 | `0x08020000` | 384 KB | Slot A |
| 8-10 | `0x08080000` | 384 KB | Slot B |
| 11 | `0x080E0000` | 128 KB | Unused |

Each slot holds a header at offset `0x000` and the application at offset `0x200`.

### Image header

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | Magic number (`0xA5C3F00D`) |
| 4 | 4 | Application size |
| 8 | 1 | Version |
| 9 | 64 | Ed25519 signature of the application |

### Slot records

The bootloader needs to remember which slot is active. Flash can't be rewritten in place without erasing a whole sector, so each update appends a 12-byte record:

| Field | Meaning |
|---|---|
| `seq` | Increases with every update; the highest one wins |
| `slot` | 0 = A, 1 = B |
| `commit` | Magic value, written last |

A record cut short by a reset has no commit value and is ignored.

## Boot and update flow

```mermaid
flowchart TD
    R[Reset] --> F{Slot record found?}
    F -- no --> U[Wait for XMODEM]
    F -- yes --> P{PA2 high?}
    P -- yes --> U
    P -- no --> V{Header and signature valid?}
    V -- yes --> J[Jump to application]
    V -- no --> U
    U --> W[Check version, write inactive slot]
    W --> S{Signature valid?}
    S -- no --> U
    S -- yes --> C[Append slot record]
    C --> J
```

## Repository layout

| Path | What it is |
|---|---|
| `boot_loader_stm32f4vgt6/` | The bootloader (STM32CubeIDE project) |
| `hello_world/` | Test application |
| `main.py` | Generates the Ed25519 key pair |
| `sign.py` | Signs an application and builds the image to send |

## Usage

### 1. Generate keys (once)

```
python main.py
```

Paste the public key bytes into `PUBLIC_KEY[32]` in `appHeader.h`. The private key stays on the PC and is never committed.

### 2. Build the application for the target slot

The application is linked to a fixed address, so it must be built for the slot it will be written to: the one that is **not** active.

| Target | `FLASH ORIGIN` | `LENGTH` |
|---|---|---|
| Slot A | `0x08020200` | `0x5FE00` |
| Slot B | `0x08080200` | `0x5FE00` |

If `USER_VECT_TAB_ADDRESS` is enabled in the application, its vector table offset must match too. Then create the binary:

```
arm-none-eabi-objcopy -O binary app.elf app.bin
```

### 3. Sign

```
pip install cryptography
python sign.py app.bin private.key out.bin 1
```

The last argument is the version. Start at 1 and increase it with each update (maximum 255).

### 4. Flash

With the bootloader waiting, in Tera Term: **File > Transfer > XMODEM > Send**, choose `out.bin` and select **XMODEM (CRC)**.

### 5. Trying it in Renode

```
sysbus.gpioPortA OnGPIO 2 true    # request flash mode
machine Reset                     # reboot, flash contents are kept
sysbus ReadBytes 0x08008000 24    # inspect the first two slot records
```

`machine Reset` clears the pin, so set it after the reset or inside the `reset` macro.

## Known limitations and next steps

- The signature covers the application only, not the header. The version field could be edited without breaking the signature, so rollback protection is not yet secure.
- There is no automatic fallback to the other slot if the active image fails verification.
- Rollover between the two record areas still needs testing.
- On real hardware, sectors 0 and 1 should be write-protected so the public key can't be replaced.
- Planned: the bootloader reports the active slot and version, and a PC script builds, signs and sends the matching image.

## Built with

STM32CubeIDE, Renode, Tera Term, Python (`cryptography`) and [Monocypher](https://monocypher.org/).
