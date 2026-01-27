# Repository Audit Report — LoRa DIY Network

Status: Draft  
Last updated: 2026-01-27  
Scope: Full repository review (docs, architecture, build, tests, MVP readiness)

## 1. Executive Summary

The repository is in good shape for an MVP-focused LoRa P2P effort and already
respects Clean Architecture boundaries. The core is ESP-IDF-free, ports are
defined in the core, and adapters live in the outer layers. Observability is
strong for the MVP (boot logs, config summary, trace logs, stats, and basic
radio diagnostics).

Main gaps are functional, not architectural:

- The SX1276 driver currently ignores configured bandwidth and coding rate,
  which can cause runtime behavior to diverge from logged parameters.
- CI does not run host-side tests yet (only firmware build).
- Some documentation still mentions “Phase 1/Phase 2”, which conflicts with
  the MVP-only positioning.

## 2. Repository Overview

Key top-level folders:

- `docs/` Project goals, architecture rules, MVP spec, runbook.
- `firmware/` ESP-IDF project with Clean Architecture components.
- `tests/` Host-side unit tests.
- `tools/` Helper scripts (host tests).

## 3. Architecture & Dependency Boundaries

Findings:

- **Core purity is respected.** No ESP-IDF headers in `firmware/components/core`.
- **DIP is enforced.** Core defines `IRadio` and `ILogger`. Drivers implement them.
- **Composition root is centralized** in `firmware/main` and performs wiring.
- **Infrastructure is isolated** in `platform/` (ESP-IDF adapters) and `radio/`.

Notable patterns:

- Adapter pattern for ESP-IDF bindings (platform layer).
- Decorator pattern for radio trace logging (`TracingRadio`).
- Dependency Injection is used in `main.cpp` (composition root).

Potential improvement:

- `radio/` depends on `platform/` for `hal` interfaces. This is acceptable for
  MVP, but consider extracting `hal` interfaces into a small standalone
  component to reduce cross-infrastructure coupling later.

## 4. MVP Functionality vs Requirements

Met:

- Boot and configuration logs.
- Framed payloads with version/type/length/CRC.
- Host-side tests for framing and SX1276 driver logic.
- Configurable radio parameters via `menuconfig`.
- EU868 default profile and LoRaWAN-style baseline profile (still P2P).

Gaps:

- **Bandwidth and coding rate are not applied in hardware.**
  `Sx1276Radio::configure_modem()` currently hard-codes 125 kHz and 4/5
  regardless of configuration. Logs can become misleading if parameters are
  changed via `menuconfig`.
- **Frame-level RX metadata** (RSSI/SNR) is not logged yet.
- **Region is fixed** to EU868 in `radio_config.cpp` (not selectable).

## 5. Observability

Strengths:

- Stable boot summary line (BUILD, profile, trace, stats, params, SPI, GPIO).
- Radio trace logs on configure/tx/rx with optional hex preview.
- P2P stats counters (tx_ok/tx_fail/rx_ok/rx_fail).
- SX1276 diagnostics snapshot (version/op_mode/irq) at boot.

Recommended additions:

- RSSI/SNR logs for received frames (SX1276 registers).
- Optional log of hardware-applied modem settings (BW/CR/SF) once mapped.

## 6. Testing & CI

Current state:

- Host tests exist and are meaningful.
- CI builds firmware in ESP-IDF container.
- CI does not run host-side tests.

Recommendations:

- Add a CI step to run `./tools/run-host-tests.sh`.
- Consider a minimal on-target smoke test script for future automation.

## 7. Documentation Quality

Strengths:

- Clear MVP spec and acceptance criteria.
- Architecture guide aligns with Clean Architecture rules.
- Runbook is practical and aligned with current tooling.

Gaps / inconsistencies:

- `README.md` still mentions “Phase 1/Phase 2”, which conflicts with
  the MVP-only positioning requested for documentation.

## 8. Risks and Impact

High impact:

- Configuration mismatch: Changing BW/CR via `menuconfig` does not affect
  the radio hardware today, risking confusion during RF tests.

Medium impact:

- Lack of automated host tests in CI reduces early detection of regressions.

Low impact:

- Documentation inconsistency (phase wording) may confuse scope.

## 9. Priority Actions (Suggested)

P0 (Fix now):

- Implement BW/CR mapping in `Sx1276Radio::configure_modem()` or explicitly
  reject unsupported values with a clear log/return value.

P1 (Next):

- Add CI step to run host tests (`./tools/run-host-tests.sh`).
- Add region selection or a clear “EU868 fixed” constraint in config/logs.

P2 (Later):

- Add RSSI/SNR extraction and logging.
- Consider splitting `hal` interfaces into a small shared component.

## 10. Final Assessment

The repo is well-structured for an MVP and already meets most Clean Architecture
rules. The main engineering risk is functional correctness of modem settings.
Addressing BW/CR mapping and adding CI host tests will make the MVP more robust
and reduce integration surprises when hardware is introduced.
