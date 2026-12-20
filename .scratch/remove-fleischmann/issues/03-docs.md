# 03: Docs for the retirement

**Status:** ready-for-agent

**Blocked by:** 02

**What to build:** the docs describe one track system. See [the spec](../spec.md), decision 8.

- [ ] `docs/adr/0004-fleischmann-retired.md`: the Fleischmann system is retired; the exact system is the only one; catalog and placer deleted, track-system abstraction collapsed, `"trackSystem"` and `"at"` dropped
- [ ] Status line on ADR-0002 ("Superseded by ADR-0003 and ADR-0004") and ADR-0003 (its Fleischmann half superseded by ADR-0004)
- [ ] `GLOSSARY.md`: **Track system** deleted; **Piece type** without Fleischmann numbers; no other Fleischmann mentions left
- [ ] `docs/agents/unit-testing.md`: no Fleischmann catalog exception, no track-system test; `docs/agents/manual-testing.md` and `docs/host-build.md` still name maps that exist
- [ ] `gamemaps/default.json` comment no longer points at `fleischmann-default.json`
- [ ] `grep -ri fleischmann` outside `.scratch/`, `testing-log/` and git-ignored files finds only ADR-0002/0003/0004 history
