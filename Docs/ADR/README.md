# ADR (Architecture Decision Records)

Recorded architectural decisions for the project live here.

## Process

1. A decision is recorded in a file `NNNN-name.md` (next free number).
2. An accepted ADR is not modified — if a decision changes, create a new ADR and
   mark the old one as `Superseded by ADR NNNN`.
3. Statuses: `Proposed` | `Accepted` | `Deprecated` | `Superseded`.

## ADR template

```markdown
# ADR NNNN: <short title of the decision>

- Status: Proposed | Accepted | ...
- Date: YYYY-MM-DD

## Context (the problem / constraints)

## Decision (what was decided)

## Consequences (pros, cons, risks)
```