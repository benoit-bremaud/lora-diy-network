# DIY LoRa → LoRaWAN Home Network — Project Report (Source of Truth)

Status: Draft  
Last updated: 2026-01-27  
Repository: `lora-diy-network`

## 1. Purpose

This document is the source of truth for the project scope, constraints, and
acceptance criteria. It defines what “done” means for the MVP and enforces Clean
Architecture and SOLID boundaries from day one.

The project goal is to build a **DIY LoRa → LoRaWAN network at home** using:

- Target MCU: **ESP32-S3**
- Framework: **ESP-IDF**
- Language: **C++17**
- Architectural constraints: **Clean Architecture + SOLID + DIP**
- Delivery approach: **baby steps** (each step must compile)

## 2. Scope (MVP-First)

The primary goal is a functional and credible MVP: a point-to-point LoRa proof
of concept that is architecturally clean and ready to evolve.

MVP objective: validate the radio link, packet framing, and architecture
boundaries using SX1276-class radios.

Future evolution (out of MVP scope): LoRaWAN infrastructure with a custom
gateway and an open-source network server stack (e.g., ChirpStack). This future
direction must not distort MVP decisions.

## 3. Regulatory Default (MVP Decision)

The MVP default regulatory region and band plan is:

1. Region: EU868.
1. Band plan: EU863-870 ISM band, using a single default channel for the MVP.

This is a default for development and demos. It must remain configurable and
must not leak into core logic as hard-coded assumptions.

## 4. Non-Negotiable Architectural Constraints

These rules are mandatory and are treated as quality gates.

1. Core/business logic must not depend on ESP-IDF, FreeRTOS, or hardware APIs.
1. Hardware and framework details must live in outer layers only (HAL/drivers).
1. The dependency direction must always point inward.
1. Dependencies must remain acyclic.
1. Apply DIP: core defines interfaces; infrastructure implements them.

## 5. System Context (High-Level, MVP)

At a high level, the system has three execution contexts:

1. Node firmware (ESP32-S3 + SX1276-class radio).
1. A second node for radio validation (symmetrical firmware is acceptable).
1. A future gateway + network server stack (explicitly out of MVP scope).

This repository focuses primarily on firmware architecture and reproducible
builds/tests that protect the core from hardware coupling.

## 6. Target Architecture (Clean Architecture Mapping)

The intended layering is:

- Domain (entities, value objects, pure rules).
- Application (use cases, orchestration, ports/interfaces).
- Infrastructure (drivers, adapters, ESP-IDF bindings).
- Entrypoints (ESP-IDF `app_main`, tasks, wiring/DI composition root).

### Dependency rule

- Domain depends on nothing.
- Application depends only on Domain.
- Infrastructure depends on Application + Domain.
- Entrypoints depend on everything but contain no business rules.

## 7. Proposed Repository Shape (Target, Incremental)

The current repository is a skeleton. The target structure below will be
introduced in baby steps, ensuring every step compiles.

```text
firmware/
  components/
    core/                 # Domain + application (pure C++)
      include/
      src/
      tests/              # Host-side tests (preferred for core)
    platform/             # ESP-IDF adapters (SPI, GPIO, timers, logging)
      include/
      src/
    radio/                # Concrete radio drivers (e.g., SX1276)
      include/
      src/
    lora/                 # LoRa protocol orchestration (MVP)
      include/
      src/
    lorawan/              # LoRaWAN orchestration (future evolution)
      include/
      src/
  main/                   # Composition root / wiring
```

Notes:
- `core/` is the most protected layer. No ESP-IDF headers are allowed there.
- `platform/` and `radio/` are infrastructure details and may include ESP-IDF.

## 8. MVP Requirements and Acceptance Criteria

### 7.1 Functional requirements (MVP)

1. The firmware boots and logs a clear startup banner.
1. A minimal point-to-point LoRa packet can be transmitted and received.
1. Packet framing is explicit and testable (e.g., version, type, length, CRC).
1. Radio parameters are configurable in a single place:
   frequency, spreading factor, bandwidth, coding rate, TX power, sync word.
1. The default configuration targets EU868 and is clearly identified in logs.
1. The core protocol logic is unit-testable on host without ESP-IDF.

### 7.2 Architectural acceptance criteria (MVP)

1. Core protocol code compiles without ESP-IDF in the include graph.
1. Radio drivers implement interfaces defined by the core/application layer.
1. The composition root (wiring) is contained in `firmware/main`.

### 7.3 MVP demo definition

The MVP demo is considered successful when:

1. Two nodes exchange frames with matching radio parameters.
1. The receiver logs decoded frame metadata (type, length, RSSI/SNR if present).
1. At least one host-side test validates packet framing and parsing.

## 9. Future Evolution (Explicitly Out of MVP Scope)

The intended future direction is LoRaWAN infrastructure and gateway logic. It is
documented here only to protect the architecture, not to expand the MVP scope.

Future direction goals (non-binding for the MVP):

1. A gateway path exists to forward LoRa frames to a network server.
1. OTAA join is demonstrated for at least one end device.
1. Uplink and downlink flows are verified end-to-end.

Architecture guardrails for future evolution:

1. LoRaWAN-specific logic must remain outside ESP-IDF details.
1. Gateway hardware details must remain isolated behind ports/adapters.

## 10. Interface-First Design (DIP at the Core)

The core defines the minimal ports it needs. Concrete drivers implement them.
These are examples of likely interfaces (names may evolve in baby steps):

- `IRadio` — set parameters, send, receive, register callbacks.
- `ISpiBus` — SPI transactions abstracted from ESP-IDF specifics.
- `IGpioPin` — configure/read/write/interrupt registration.
- `IClock` / `ITimer` — time and scheduling abstractions.
- `ILogger` — logging abstraction to keep core pure.

Design rule: add interfaces only when they are required by a use case or a test.

## 11. Build, CI, and Reproducibility

### 10.1 Canonical build command (ESP-IDF)

```bash
cd firmware
idf.py set-target esp32s3
idf.py build
```

### 10.2 CI expectation

The CI must, at minimum, build the firmware using an ESP-IDF container. Any new
step must keep CI green.

## 12. Testing Strategy (Pragmatic and Incremental)

Preferred order:

1. Host-side unit tests for pure core logic (fast, deterministic).
1. Thin integration tests on target for wiring and drivers.
1. Manual radio tests with two boards for RF validation.

Testing priorities for the MVP:

1. Packet framing encode/decode (host-side).
1. Parameter validation and defaults (host-side).
1. Driver wiring smoke test on target (integration/manual).

## 13. Baby-Step Execution Plan (Engineering Roadmap)

The plan below is intentionally granular. Each step should compile.

1. Documentation baseline:
   make this file accurate, explicit, and aligned with the repo rules.
1. Core scaffolding:
   introduce a minimal `core` component with one pure framing module.
1. Ports and adapters:
   define a tiny `IRadio` port in core, implement a stub/mock in tests.
1. Radio driver shell:
   add a skeletal SX1276 driver component without business logic leakage.
1. Wiring:
   assemble the pieces in `main` while keeping logic outside entrypoints.
1. RF demo:
   transmit and receive one framed payload with clear logs.

## 14. Open Decisions and Assumptions

These decisions are expected to be resolved explicitly as the project advances:

1. Exact SX1276 module variant and pin mapping per board.
1. The host-side test harness approach for core C++ (kept dependency-light).

## 15. Definition of Done (Cross-Cutting)

A change is considered “done” when:

1. The firmware builds locally (when ESP-IDF is available) and in CI.
1. The dependency rule is preserved (no ESP-IDF in core).
1. The change is documented here if it affects scope or acceptance criteria.
1. Tests are added for new core logic where feasible.

---

If this document conflicts with other docs, update this one first and then align
the others.
