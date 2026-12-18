# 01: ADR for the exact track system

**What to build:** a new ADR, `docs/adr/0003-...`, recording the exact track system. In maps of that system, joints are placed by attaching from one anchor piece, and every connection is checked by exact equality, with a mismatch as a load error. That supersedes [ADR-0002](../../../docs/adr/0002-layout-stores-poses-and-connections.md)'s "no gap checks" for those maps only. Fleischmann maps keep ADR-0002's behaviour. See [the spec](../spec.md#decisions), decisions 1, 2, 5, 6 and 10.

**Blocked by:** none

**Status:** ready-for-agent

- [ ] The ADR states the decision, the reason (the outer-loop research: Fleischmann's geometry can't close exactly) and the consequences: two track systems side by side; exact numbers in ℚ(√2, √3) stored as four integers over one denominator; 15° headings; joints exact, paths fitted in floating point; one anchor per layout
- [ ] ADR-0002 gets a short note that it holds for Fleischmann maps and is superseded for exact-system maps, with a link to the new ADR
- [ ] Follows `docs/agents/domain.md` and the existing ADRs' format
