# Project Instructions (Codex)

## Project goal (source of truth: docs/PROJECT_REPORT.md)
Build a **DIY LoRa → LoRaWAN network at home** using **ESP32-S3 + ESP-IDF (C++17)**.
We work **step-by-step (baby steps)**: deliver an **MVP first**, then improve through **successive iterations**.
Roadmap:

- **Phase 1 (MVP): LoRa point-to-point** with SX1276 to validate radio link, packet framing, and architecture.
- **Phase 2: LoRaWAN infrastructure** with a gateway + ChirpStack and scalable architecture.
Non-negotiable requirements: **Clean Architecture**, **SOLID**, and **justified design patterns**.

## Language rules

- Conversations can be in French.
- ALL deliverables must be written in English:
  - code, comments, docs, diagrams, commit messages, PR descriptions.

## Architecture (non-negotiable)

- Enforce **Clean Architecture** + **SOLID** everywhere.
- Business logic MUST NOT depend on ESP-IDF headers, FreeRTOS, or hardware APIs.
- Hardware details belong **only** in **HAL / drivers** (outer layer).
- Use **Dependency Inversion (DIP)**: core defines interfaces, infrastructure implements them.
- Keep dependencies **acyclic** and oriented **inward** (domain → application → infra).
- Use design patterns only when justified (e.g., Strategy, State, Factory, Adapter), and explain why.

## Development workflow (baby steps)

- Work in small incremental steps: **each step must compile**.
- Prefer minimal diffs and frequent builds.
- One branch per feature (example prefixes):
  - `feat/`, `fix/`, `refactor/`, `chore/`, `docs/`, `test/`
- Each PR must contain:
  - a short summary, a clear goal, and a test/build proof.

## Coding and quality rules

- Prefer simple solutions first, then refactor safely.
- Keep modules cohesive and interfaces minimal.
- Avoid premature abstractions; introduce them when tests or hardware decoupling requires it.
- Any refactor must include trade-offs and risks.

## Build commands (ESP-IDF)

- Build firmware: `cd firmware && idf.py set-target esp32s3 && idf.py build`

## Repo constraints

- Do not edit files outside the repository workspace.
- Prefer deterministic scripts and reproducible commands.
- Do not introduce external dependencies without justification.

## Quality gates

- Keep the project building (locally and on CI).
- Add unit tests for core logic when possible (host-side tests preferred).
- Never merge code that breaks Clean Architecture boundaries.
