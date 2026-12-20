# 03: Docs for the retirement

**Status:** resolved

**Blocked by:** 02

**What to build:** the docs describe one track system. See [the spec](../spec.md), decision 8.

- [x] `docs/adr/0004-fleischmann-retired.md`: the Fleischmann system is retired; the exact system is the only one; catalog and placer deleted, track-system abstraction collapsed, `"trackSystem"` and `"at"` dropped
- [x] Status line on ADR-0002 ("Superseded by ADR-0003 and ADR-0004") and ADR-0003 (its Fleischmann half superseded by ADR-0004)
- [x] `GLOSSARY.md`: **Track system** deleted; **Piece type** without Fleischmann numbers; no other Fleischmann mentions left
- [x] `docs/agents/unit-testing.md`: no Fleischmann catalog exception, no track-system test; `docs/agents/manual-testing.md` and `docs/host-build.md` still name maps that exist
- [x] `gamemaps/default.json` comment no longer points at `fleischmann-default.json`
- [x] `grep -ri fleischmann` outside `.scratch/`, `testing-log/` and git-ignored files finds only ADR-0002/0003/0004 history

## Answer

`docs/adr/0004-fleischmann-retired.md` records the retirement: catalog and placer deleted with no deprecation, the track-system abstraction collapsed (the loader calls the exact placement directly), `"trackSystem"` and `"at"` no longer read with no special error for a leftover map, `exact_` names kept. ADR-0002 is marked superseded by ADR-0003 and ADR-0004; ADR-0003 says its Fleischmann half is superseded by ADR-0004. Their bodies are left as history.

`GLOSSARY.md` loses **Track system**; **Piece type** names only descriptive IDs; **Anchor piece** and **Body** no longer mention the exact system or "both track systems". `docs/agents/unit-testing.md` §3 has one exception (`exact_catalog_tests.cpp`), says `testExactCatalog()`/`testExactJoints()` hold the test catalog's pieces and the `X` pieces, and names the built-in-catalog test in `exact_loader_tests.cpp` as the one other test with real piece types. `docs/agents/manual-testing.md` and `docs/host-build.md` name `default.json`, `r1-oval.json` and `broken-json.json`, which exist; unchanged. `gamemaps/default.json`'s comment no longer points at `fleischmann-default.json`. Two code comments are reworded: the drive-box comment in `core/src/exact_catalog.cpp`, and the test name "the built-in catalog is the exact one: a former piece type like 6101 is unknown" in `core/tests/exact_loader_tests.cpp`.

`git grep -i fleischmann` outside `.scratch/` and `testing-log/` finds only ADR-0002, ADR-0003 and ADR-0004. Build and all 182 tests green; the default map still loads headless.
