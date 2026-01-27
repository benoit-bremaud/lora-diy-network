# MVP Specification — LoRa Point-to-Point (Functional POC)

Status: Draft  
Last updated: 2026-01-27

## 1. MVP Goal

Deliver a functional, credible, and testable LoRa point-to-point proof of
concept on ESP32-S3 with SX1276-class radios, while strictly enforcing Clean
Architecture and SOLID boundaries.

“Functional” means two real devices can exchange framed packets with explicit
configuration and observable telemetry (logs and radio metrics where available).

## 1.1 Regulatory default (MVP decision)

The MVP default region is EU868. This default must remain configurable and must
not be hard-coded into core logic.

## 2. MVP Must-Have Requirements

### 2.1 Functional must-haves

1. Boot and observability:
   the firmware must boot and log a clear startup banner and configuration.
1. Point-to-point radio exchange:
   at least one framed payload must be transmitted and received.
1. Explicit packet framing:
   the payload must use a documented frame format with version, type, length,
   and integrity check (e.g., CRC).
1. Centralized radio configuration:
   frequency, spreading factor, bandwidth, coding rate, TX power, and sync word
   must be configured in one place.
1. EU868 default configuration:
   the default parameters must target EU868 and must be logged at startup.
1. MVP demo loop:
   a repeatable demo mode must exist (e.g., periodic transmit on node A and
   continuous receive on node B).

### 2.2 Architectural must-haves

1. Core purity:
   packet framing and protocol decisions must compile without ESP-IDF headers.
1. DIP enforcement:
   the core defines the interfaces; drivers and adapters implement them.
1. Composition root discipline:
   hardware wiring and dependency assembly must live in `firmware/main`.

### 2.3 Testing must-haves

1. Host-side tests:
   at least one host-side unit test must validate frame encode/decode behavior.
1. On-target smoke check:
   the firmware must build in CI and provide a minimal on-device log proof.

## 3. MVP Non-Goals (Out of Scope)

These are explicitly out of scope for the MVP:

1. LoRaWAN join, MAC, or encryption flows.
1. Multi-channel gateway behavior.
1. Production-grade reliability features (ADR, duty-cycle enforcement, etc.).
1. Complex application payloads beyond framing validation needs.

## 4. MVP Success Criteria

The MVP is successful when all items below are true:

1. Two devices exchange at least one valid frame with matching parameters.
1. The receiver can parse and log the frame fields.
1. A host-side test covers the frame format.
1. The dependency rule is preserved (no ESP-IDF includes in core logic).

## 5. MVP Deliverables

The MVP deliverables are:

1. A documented frame format.
1. A minimal protocol implementation that uses that format.
1. A clean port/interface that represents the radio from the core’s perspective.
1. A skeletal driver integration that can be wired without leaking hardware
   details into the core.
1. A single, explicit default EU868 configuration profile.

For the canonical architecture and constraints, see `docs/PROJECT_REPORT.md`.
