# Skills — hard-won knowledge

A notebook of practical knowledge accumulated while working on the project: how things are
actually done here — patterns, gotchas, checklists. Not to be confused with:

- `Docs/rfc/` — design proposals;
- `Docs/adr/` — architectural decisions;
- `Docs/rnd/` — research notes.

This is the "how to do it by hand" layer: a distillate of real work, not architecture reference.

## Format

One file — one skill/topic. Structure:

1. **Purpose** — when the skill is needed.
2. **Minimum** — the smallest working example/pattern (code: identifiers and comments in English).
3. **Gotchas** — numbered list of pitfalls: what breaks, why, how to avoid.
4. **Links** — code, docs, tests.

## Rules

- Write a skill when you hit a pitfall or finish a non-trivial operation — not "just in case".
- Keep it minimal: checklist and example, no theory retelling.
- Don't duplicate RFCs and ADRs: this is the practical layer, those are reference.
- Update the skill when new pitfalls appear (mark the date added).
- File names — kebab-case lowercase.

## Index

- [ecs-systems.md](ecs-systems.md) — how to write a system in `se::ecs` (2026-12-22).
- [git-sha256-github.md](git-sha256-github.md) — SHA-256 vs SHA-1 when pushing to GitHub; git stderr in PowerShell (2026-12-30).
- [ue-plugin-gotchas.md](ue-plugin-gotchas.md) — plugin discovery via junction, console variable API, developer settings mirroring (2026-12-30).
- [powershell-scripting-gotchas.md](powershell-scripting-gotchas.md) — exit-in-try, EAP vs native stderr, git patch generation, CRLF (2026-12-30).
- [engine-patch-workflow-gotchas.md](engine-patch-workflow-gotchas.md) — read-only C++ sources, byte-preserving edits, View UB macro generation, rebuild (2026-12-30).