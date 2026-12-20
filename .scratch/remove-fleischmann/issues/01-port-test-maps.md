# 01: Port the test GameMaps to the exact system

**Status:** ready-for-agent

**What to build:** every test GameMap that still tests something runs on the exact catalog, and the Fleischmann-only ones are gone. See [the spec](../spec.md), decision 6. The loader still defaults to Fleischmann until ticket 02, so the ported maps carry `"trackSystem": "exact"` for now.

- [ ] Ported, keeping the feature, not the shape: `broken-json`, `broken-piece-type`, `broken-joint-twice`, `r1-oval`, `buffer-stop`, `curved-switches`, `standard-switches`, `three-way-switch`, `double-slip`, `double-slip-diagonal`
- [ ] Each broken map still fails with the error it exists for (`broken-json`: invalid JSON; `broken-piece-type`: unknown piece type; `broken-joint-twice`: a joint connected twice)
- [ ] Deleted: `outer-loop.json`, `wide-oval.json`
- [ ] Manual check per `docs/agents/manual-testing.md` for each ported map, recorded in `testing-log/`: loading maps show the train running through the feature; broken maps show the expected popup/error
