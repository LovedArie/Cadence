# ADR-001: Record architecture decisions as ADRs

- **Status:** Accepted
- **Date:** 2026-12-03 *(made for the project template; every project
  made from it inherits it)*
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** —

## Context

Diagrams show the result of design, not the reasons. Four weeks later the
reasons are gone — even for the person who decided (Larman Ch. 33 §33.7,
footnote 3). Earlier projects kept reasons in one long design-notes file
(EyesOff, IronLog v0.1). It grew hard to read, and its history mixed every
decision together.

IronLog switched to arc42 + one file per decision on 2026-11-23. By
2026-12-02 it held 32 ADRs, and reviewing six proposed ones one at a time
worked well.

## Decision

Record each architecture decision in its own file in `docs/adr/`, using
[template.md](template.md). arc42 §9 is the index only.

## Consequences

- Each decision has its own history (`git log` on one file).
- "Why is it like this?" has one place to look.
- Proposed ADRs make open questions visible, with the evidence that would
  close them.
- Costs ~10 minutes per decision. Small ones go in arc42 §9 "Small
  decisions" instead.

## Alternatives considered

| Option | Why not |
|---|---|
| One design-notes document | Hard to read past ~20 decisions; history mixes them |
| Only code comments | Explain *how* one piece works, not why the system is shaped this way |
| Nothing | You will forget why (SAiP Ch. 22 §22.7) |

## Assumptions and evidence

- **Assumes:** decisions are recorded in the same commit as the change.
- **Revisit if:** ADRs stop being written, or nobody reads them.

## Sources

- Michael Nygard, "Documenting Architecture Decisions" (2011):
  <https://cognitect.com/blog/2011/11/15/documenting-architecture-decisions>
- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 33 §33.7.
- Bass, Clements, Kazman, *Software Architecture in Practice* (4th ed.),
  Ch. 22 §22.7.
- Your IronLog repo: `docs/adr/` (ADR-001…032).
