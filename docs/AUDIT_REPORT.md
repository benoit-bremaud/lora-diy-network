# Repository Audit Report — LoRa DIY Network

Status: Draft  
Last updated: 2026-01-29  
Scope: Full repository review (docs, architecture, build, tests, MVP readiness)

## 1. Executive Summary

The repository is in good shape for an MVP-focused LoRa P2P effort and already
respects Clean Architecture boundaries. The core is ESP-IDF-free, ports are
defined in the core, and adapters live in the outer layers. Observability is
strong for the MVP (boot logs, config summary, trace logs, stats, and basic
radio diagnostics).

Main gaps are functional, not architectural:

- Region remains fixed to EU868 in the composition root; it is not selectable.
- README still mentions “Phase 1/Phase 2”, which conflicts with the MVP-only
  positioning.
- No captured evidence of a two-device RF exchange exists yet.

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
- Configurable radio parameters via `menuconfig` with validated BW/CR choices.
- EU868 default profile and LoRaWAN-style baseline profile (still P2P).
- Bandwidth and coding rate are now applied in the SX1276 modem config.
- RX metrics (RSSI/SNR) are captured and logged.

Gaps:

- **Region is fixed** to EU868 in `radio_config.cpp` (not selectable).
- **RF evidence is missing**: no captured two-device logs yet.

## 5. Observability

Strengths:

- Stable boot summary line (BUILD, profile, trace, stats, params, SPI, GPIO).
- Radio trace logs on configure/tx/rx with optional hex preview.
- P2P stats counters (tx_ok/tx_fail/rx_ok/rx_fail).
- SX1276 diagnostics snapshot (version/op_mode/irq) at boot.
- RX metrics logging (RSSI/SNR) with a menuconfig toggle.

Recommended additions:

- Log a short RF test result summary once a two-device exchange is performed.
- Optional log of hardware-applied modem settings (BW/CR/SF) per boot.

## 6. Testing & CI

Current state:

- Host tests exist and are meaningful.
- CI builds firmware in ESP-IDF container.
- CI runs host-side tests before the firmware build.

Recommendations:

- Keep CI host tests mandatory.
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

- Missing real RF evidence can block MVP acceptance.

Medium impact:

- Region fixed to EU868 may block non-EU test setups.

Low impact:

- Documentation inconsistency (phase wording) may confuse scope.

## 9. Priority Actions (Suggested)

P0 (Fix now):

- Execute the two-device RF exchange and capture logs as MVP evidence.

P1 (Next):

- Add region selection (or explicitly document EU868 as fixed for MVP).
- Remove Phase wording from `README.md` to align with MVP-only docs.

P2 (Later):

- Add optional log of hardware-applied modem config values (BW/CR/SF).
- Consider splitting `hal` interfaces into a small shared component.

## 10. Final Assessment

The repo is well-structured for an MVP and already meets most Clean Architecture
rules. The main engineering risk is functional correctness of modem settings.
Addressing BW/CR mapping and adding CI host tests will make the MVP more robust
and reduce integration surprises when hardware is introduced.
