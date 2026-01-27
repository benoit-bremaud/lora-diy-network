# Architecture Guide — Clean Architecture + SOLID (MVP)

Status: Draft  
Last updated: 2026-01-27

This guide turns the architecture rules into practical guardrails for day-to-day
development. It is MVP-focused and intentionally conservative.

For scope and acceptance criteria, see `docs/PROJECT_REPORT.md` and
`docs/MVP_SPEC.md`.

## 1. Architectural Rule of the Project

Core/business logic must not depend on ESP-IDF, FreeRTOS, or hardware APIs.

This is enforced through:

1. Strict dependency direction (inward only).
1. Dependency inversion (core defines interfaces).
1. Clear composition root boundaries.

## 2. Layer Responsibilities

### 2.1 Domain (inner-most)

Contains:

1. Entities and value objects.
1. Pure rules and invariants.

Must not contain:

1. ESP-IDF includes.
1. Hardware assumptions.
1. IO concerns.

### 2.2 Application (use cases + ports)

Contains:

1. Use cases and orchestration.
1. Ports/interfaces required by use cases (e.g., `IRadio`, `ILogger`).

Must not contain:

1. ESP-IDF includes.
1. Concrete driver types.

### 2.3 Infrastructure (adapters + drivers)

Contains:

1. ESP-IDF adapters (SPI, GPIO, timers, logging).
1. Concrete radio drivers (e.g., SX1276).
1. Translators between ports and hardware APIs.

May contain:

1. ESP-IDF includes.
1. Hardware-specific constants and register interactions.

### 2.4 Entrypoints (composition root)

Contains:

1. `app_main`.
1. Wiring and dependency injection.
1. Startup configuration selection.

Must not contain:

1. Business rules.
1. Packet framing logic.

## 3. Dependency Direction (Must Be Inward)

The allowed dependency flow is:

1. Domain depends on nothing.
1. Application depends on Domain only.
1. Infrastructure depends on Application + Domain.
1. Entrypoints depend on all layers but only for wiring.

If in doubt, move code inward and keep adapters thin.

## 4. Ports and Adapters (DIP in Practice)

The core defines the minimum ports it needs. Adapters implement those ports.
Start small and only introduce a port when a use case or a test forces it.

Candidate MVP ports (to be introduced incrementally):

1. `IRadio`:
   configure, send, receive, and expose minimal radio events/metrics.
1. `ILogger`:
   logging abstraction to keep core pure.
1. `IClock` or `ITimer`:
   time abstraction for retries, timeouts, or periodic tasks.

## 5. Design Patterns Policy (Use Only When Justified)

Design patterns are welcome only when they protect boundaries or reduce
complexity. Patterns must be introduced to solve a concrete need (a use case, a
testability constraint, or a boundary problem), not preemptively.

MVP-friendly pattern guidance:

1. Dependency Injection:
   default choice for wiring; keep it in the composition root.
1. Strategy:
   acceptable when selecting between radio behaviors or drivers behind a port.
1. Adapter:
   the standard way to bridge ports to ESP-IDF or hardware APIs.
1. Factory:
   acceptable in the composition root when configuration-driven wiring is needed.
1. State:
   acceptable if the radio lifecycle becomes hard to manage procedurally.

Pattern guardrails:

1. Never introduce a pattern that forces core logic to depend on infrastructure.
1. Prefer plain functions and small types until a pattern is clearly justified.
1. Document the reason for any new pattern in the relevant doc or PR summary.

## 6. Practical Guardrails (Checklist)

Use this quick checklist before merging:

1. Does any core header include ESP-IDF headers? If yes, stop and refactor.
1. Are hardware decisions isolated to adapters/drivers? If not, push them out.
1. Is the wiring centralized in `firmware/main`? If not, move it there.
1. Can framing/protocol logic be tested on host? If not, split it further.

## 7. Suggested Component Boundaries (MVP-Friendly)

The target shape is:

```text
firmware/components/
  core/     # Pure C++ domain + application logic
  hal/      # ESP-IDF adapters (SPI/GPIO/timers/logging)
  radio/    # Concrete radio driver(s)
  lora/     # LoRa orchestration for the MVP
firmware/main/  # Composition root
```

This is a direction, not a mandate to create everything at once.
