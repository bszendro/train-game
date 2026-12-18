# 01: ADR for the exact track system

**What to build:** a new ADR, `docs/adr/0003-...`, recording the exact track system. In maps of that system, joints are placed by attaching from one anchor piece, and every connection is checked by exact equality, with a mismatch as a load error. That supersedes [ADR-0002](../../../docs/adr/0002-layout-stores-poses-and-connections.md)'s "no gap checks" for those maps only. Fleischmann maps keep ADR-0002's behaviour. See [the spec](../spec.md#decisions), decisions 1, 2, 5, 6 and 10.

**Blocked by:** none

**Status:** resolved

- [x] The ADR states the decision, the reason (the outer-loop research: Fleischmann's geometry can't close exactly) and the consequences: two track systems side by side; exact numbers in ℚ(√2, √3) stored as four integers over one denominator; 15° headings; joints exact, paths fitted in floating point; one anchor per layout
- [x] ADR-0002 gets a short note that it holds for Fleischmann maps and is superseded for exact-system maps, with a link to the new ADR
- [x] Follows `docs/agents/domain.md` and the existing ADRs' format

## Answer

Added [ADR-0003](../../../docs/adr/0003-exact-track-system.md): exact-system maps place joints by attachment from one anchor and check every connection by exact equality (load error on mismatch), because Fleischmann's geometry can't close exactly. It lists the consequences: two systems side by side, ℚ(√2, √3) numbers as four integers over denominator 8, 15° headings, joints exact and paths fitted in floating point, one anchor per layout. ADR-0002 now carries a note that it holds for Fleischmann maps only.
