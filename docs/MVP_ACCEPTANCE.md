# MVP Acceptance — Criteria and Test Plan

Status: Draft  
Last updated: 2026-01-27

This document defines how we will decide that the MVP is truly “done.”

For MVP scope, see `docs/MVP_SPEC.md`. For architecture rules, see
`docs/ARCHITECTURE.md` and `docs/PROJECT_REPORT.md`.
For evidence capture, see `docs/MVP_EVIDENCE.md`.

## 1. Acceptance Criteria (All Must Pass)

### 1.1 Functional acceptance

1. Two devices exchange at least one valid framed packet.
1. The receiver parses the frame and logs its fields.
1. Radio configuration is logged at boot (or during startup).
1. Evidence logs are captured in `docs/MVP_EVIDENCE.md`.

### 1.2 Architectural acceptance

1. Core framing logic is free of ESP-IDF includes.
1. Driver code depends on core interfaces, not the reverse.
1. `app_main` is used only as a composition root and orchestrator.

### 1.3 Quality acceptance

1. CI builds the firmware successfully.
1. At least one host-side test validates frame encode/decode behavior.

## 2. MVP Test Plan (Pragmatic)

The tests below are ordered from fastest to most realistic.

### 2.1 Host-side tests (required)

Goal: validate frame behavior without hardware.

Minimum required test:

1. Encode a frame with known fields.
1. Decode it.
1. Assert all fields match (and integrity check behavior is correct).

### 2.2 On-target smoke test (required)

Goal: prove wiring and runtime behavior on ESP32-S3.

Minimum required proof:

1. Firmware boots.
1. Startup logs show configuration and demo mode intent.

### 2.3 Two-device radio test (required for MVP claim)

Goal: prove the radio link in the real world.

Suggested procedure:

1. Configure both devices with identical radio parameters.
1. Put device A in periodic transmit mode.
1. Put device B in continuous receive mode.
1. Capture logs from both devices.
1. Verify at least one transmitted frame is parsed on device B.

## 3. MVP Evidence Checklist

To claim the MVP is done, capture the following evidence:

1. CI build proof (green build).
1. Host-side test output or a short summary of assertions.
1. A short log excerpt showing a valid receive and parse on device B.
