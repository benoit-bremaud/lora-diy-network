# Project Instructions (Codex)

## Language rules
- Conversations can be in French.
- ALL deliverables must be written in English:
  - code, comments, docs, diagrams, commit messages, PR descriptions.

## Architecture
- Enforce Clean Architecture + SOLID.
- Business logic MUST NOT depend on ESP-IDF or hardware APIs.
- Hardware details belong in HAL adapters only.

## Working agreement
- Work in small incremental steps.
- Prefer minimal diffs and compile often.
- Explain trade-offs and risks when refactoring.

## Repo constraints
- Do not edit files outside the repository workspace.
- Prefer deterministic scripts and reproducible commands.

## Quality gates
- Keep the project building.
- Add unit tests for core logic when possible (host-side tests preferred).
