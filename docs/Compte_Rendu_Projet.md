# Project Report — MVP LoRa Point-to-Point on ESP32-S3

Status: Draft  
Last updated: 2026-01-27  
Scope: MVP only (functional proof of concept, architecturally clean)

This document is intentionally MVP-first. It defines the must-haves for a
working LoRa point-to-point proof of concept while enforcing Clean Architecture
and SOLID constraints.

For the formal source of truth, see `docs/PROJECT_REPORT.md`.

## 1. MVP Vision

Build a credible and testable LoRa point-to-point network on ESP32-S3 using an
SX1276-class radio module. The result must be a functional POC that is ready to
evolve without breaking architectural boundaries.

Key principles:

1. MVP over breadth: deliver the smallest thing that works end-to-end.
1. Clean Architecture always: core logic must not depend on ESP-IDF.
1. Design patterns only when justified by a real need.

## 2. MVP Must-Haves (Definition of Scope)

### 2.1 Functional must-haves

1. Boot and observability:
   clear startup logs and configuration visibility.
1. Radio exchange:
   two boards can exchange at least one framed packet.
1. Explicit framing:
   a documented frame structure with version, type, length, and integrity check.
1. Central configuration:
   radio parameters live in one place and are easy to inspect.

### 2.2 Architectural must-haves

1. Core purity:
   no ESP-IDF headers in core logic.
1. DIP enforcement:
   the core defines ports; infrastructure implements adapters.
1. Composition root discipline:
   wiring and dependency assembly live in `firmware/main`.

### 2.3 Testing must-haves

1. Host-side validation:
   at least one host-side unit test for frame encode/decode.
1. CI build proof:
   CI builds firmware successfully.

## 3. Regulatory Default (MVP Decision)

The default regulatory region for the MVP is EU868.

Guardrails:

1. EU868 is the default, not a hard-coded assumption in the core.
1. Region-specific details must be configuration, not business logic.

## 4. Hardware Bill of Materials (MVP)

The MVP targets two symmetrical LoRa nodes.

| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32-S3 development board | 2 | One transmitter, one receiver |
| SX1276-class 868 MHz module | 2 | SPI interface |
| 868 MHz antennas | 2 | Mandatory for meaningful RF tests |
| Breadboards and jumper wires | 1 set | For wiring and iteration |
| Power decoupling capacitors | As needed | Improve radio stability |

## 5. Reference Wiring (ESP32-S3 ↔ SX1276)

This is a reference mapping for early MVP experiments. It must remain isolated
from core logic and treated as infrastructure configuration.

```text
ESP32-S3 SPI2 (reference mapping):
  GPIO 11  -> MOSI
  GPIO 12  -> SCLK
  GPIO 13  -> MISO
  GPIO 10  -> NSS / CS
  GPIO 33  -> RESET
  GPIO 14  -> DIO0 (IRQ)
  GPIO 26  -> DIO1 (optional)
  3V3      -> VCC
  GND      -> GND
```

## 6. MVP Radio Defaults (EU868 Profile)

The MVP should define a single default radio profile that is easy to see and
override. Suggested defaults:

1. Region: EU868
1. Frequency: 868.1 MHz (single-channel MVP default)
1. Bandwidth: 125 kHz
1. Spreading factor: SF7
1. Coding rate: 4/5
1. TX power: 14 dBm (subject to hardware limits)
1. Sync word: 0x34 (private network default)

These values are a starting point and must remain configurable.

## 7. Architecture Guardrails (Non-Negotiable)

The MVP is considered invalid if these rules are broken:

1. Core logic depends on ESP-IDF or hardware headers.
1. Infrastructure dictates core types instead of implementing core ports.
1. Business rules live in `app_main` or other entrypoints.

See `docs/ARCHITECTURE.md` for the working rules and pattern policy.

## 8. MVP Acceptance Criteria (What “Done” Means)

All items below must be true:

1. Two devices exchange at least one valid framed packet.
1. The receiver parses and logs the frame fields.
1. A host-side test validates frame encode/decode behavior.
1. CI builds successfully.
1. Core logic remains free of ESP-IDF includes.

## 9. MVP Execution Order (Strict Priority)

This order is deliberate and protects architecture:

1. Document the MVP and must-haves.
1. Implement core framing logic in pure C++.
1. Add host-side tests for framing and defaults.
1. Define minimal ports (e.g., `IRadio`, `ILogger`) in the core.
1. Implement thin adapters and skeletal drivers.
1. Wire everything in the composition root (`firmware/main`).
1. Perform the two-device RF demo and capture evidence.

## 10. Future Evolution (Explicitly Out of Scope)

LoRaWAN, gateways, and network servers are expected next steps, but they are
intentionally out of MVP scope. The correct MVP strategy is to finish a clean,
functional LoRa POC first.

