# MVP Runbook — Build, Wire, and Demo

Status: Draft  
Last updated: 2026-01-27

This runbook describes how to build and run the MVP demo in a reproducible way.
It is intentionally minimal and will evolve alongside the code.

## 1. Prerequisites

You need:

1. ESP-IDF installed and exported in your shell.
1. An ESP32-S3 board.
1. An SX1276-class LoRa module wired over SPI.
1. A second identical setup for the radio exchange demo.

## 2. Canonical Build (ESP-IDF)

From the repository root:

```bash
cd firmware
idf.py set-target esp32s3
idf.py build
```

If `idf.py` is not found, your ESP-IDF environment is not exported in the
current shell session.

## 2.1 Optional Configuration (menuconfig)

Radio parameters for the MVP are configurable via ESP-IDF config:

```bash
cd firmware
idf.py menuconfig
```

Then go to:

1. `LoRa MVP Configuration (Composition Root)`
1. `LoRa profile`:
Choose `SX1276 default wiring (EU868)` for a safe baseline.
Choose `LoRaWAN (EU868) baseline` for LoRaWAN-friendly defaults (still P2P; no LoRaWAN stack yet).
Choose `Custom` to reveal the settings below.
1. `LoRa Logging` (enable radio trace logs, RX metrics, and tune payload preview length)
1. `LoRa Wiring (Pins)` (for MOSI/MISO/SCLK/CS/RESET/DIO0 + optional DIO1/DIO2 + DIO0 IRQ edge)
1. `LoRa SPI Bus` (for clock/mode/DMA/transfer size)
1. `Custom profile parameters` (bandwidth + coding rate use fixed SX1276-supported choices)

This configuration is defined in `firmware/main/Kconfig.projbuild` and applied
in `firmware/main/radio_config.cpp` and `firmware/main/platform_config.cpp`.

If you pull new config options and see missing `CONFIG_LORA_*` symbols during
build, run:

```bash
idf.py reconfigure
```

## 3. Host-Side Tests (Core Logic)

From the repository root:

```bash
./tools/run-host-tests.sh
```

This validates MVP core framing and radio-parameter formatting without requiring
hardware.

## 4. Flash and Monitor (Typical ESP-IDF Flow)

Once the build works locally, the typical flow is:

```bash
cd firmware
idf.py -p <PORT> flash monitor
```

Replace `<PORT>` with the serial port of your board.

## 5. MVP Demo Intent (Two-Device Radio Check)

The MVP demo is considered successful when:

1. Device A transmits a framed payload.
1. Device B receives and parses the frame.
1. Logs provide enough information to confirm the exchange.

## 6. MVP Evidence Capture (Required)

Use `docs/MVP_EVIDENCE.md` to capture the two-device RF proof:

1. Fill the hardware inventory.
1. Record the exact firmware configuration.
1. Paste short log excerpts showing TX and RX.
1. Check the evidence checklist.

## 7. Wiring Notes (To Be Made Explicit in Code + Docs)

Pin mappings and board-specific wiring must be:

1. Documented in a single place.
1. Kept out of core logic.
1. Used by the composition root and adapters only.

Until the driver is introduced, treat wiring as a documented assumption rather
than an implicit rule.

The current MVP reference mapping is centralized in `firmware/main/platform_config.cpp`
and uses:

1. SPI host: SPI2
1. MOSI: GPIO 11
1. SCLK: GPIO 12
1. MISO: GPIO 13
1. CS/NSS: GPIO 10
1. RESET: GPIO 33
1. DIO0: GPIO 14
