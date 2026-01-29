# MVP Evidence — Two-Device RF Exchange

Status: Draft  
Last updated: 2026-01-29

This document captures the evidence required to claim the MVP is complete.
Keep it short and factual. Update it after running the real two-device RF test.

## 1. Hardware Inventory

- Board A: (model + USB serial ID)
- Board B: (model + USB serial ID)
- Radio modules: SX1276-class (frequency band, antenna type)
- Wiring confirmation: matches the `LoRa Wiring (Pins)` menuconfig values
- Power: USB / external supply (include voltage/current if external)

## 2. Firmware Configuration

Provide the exact configuration used on both devices:

- Profile: `SX1276 default wiring (EU868)` or `LoRaWAN (EU868) baseline` or `Custom`
- Frequency / BW / SF / CR / TX power / Sync word
- SPI host and pins
- DIO0 IRQ edge and pull

Optional: paste the `SUMMARY=` log line from boot.

## 3. Flash Commands

Board A:

```bash
cd firmware
idf.py -p <PORT_A> flash monitor
```

Board B:

```bash
cd firmware
idf.py -p <PORT_B> flash monitor
```

## 4. Log Evidence

Paste a short log excerpt that proves:

1. Both boards booted and logged configuration.
1. Board A transmitted at least one frame.
1. Board B received and decoded at least one frame.
1. RX metrics (RSSI/SNR) are present when enabled.

Example (trimmed to essentials):

```
[CFG] SUMMARY=BUILD=... | profile=... | trace=... | rx_metrics=on | stats=... | region=EU868 ...
[MAIN] Sending MVP ping via SX1276 shell
[TX] Periodic ping sent
[RX] Frame decoded successfully
[RX] Ping
[RX] 4D 56 50 01
[RX] metrics rssi=-77dBm snr=-1.00dB raw_rssi=0x50 raw_snr=0xFC
```

## 5. Result

- [ ] Two-device RF exchange confirmed
- [ ] Logs captured and stored
- [ ] MVP evidence complete
