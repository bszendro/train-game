# 01: Port the test GameMaps to the exact system

**Status:** resolved

**What to build:** every test GameMap that still tests something runs on the exact catalog, and the Fleischmann-only ones are gone. See [the spec](../spec.md), decision 6. The loader still defaults to Fleischmann until ticket 02, so the ported maps carry `"trackSystem": "exact"` for now.

- [x] Ported, keeping the feature, not the shape: `broken-json`, `broken-piece-type`, `broken-joint-twice`, `r1-oval`, `buffer-stop`, `curved-switches`, `standard-switches`, `three-way-switch`, `double-slip`, `double-slip-diagonal`
- [x] Each broken map still fails with the error it exists for (`broken-json`: invalid JSON; `broken-piece-type`: unknown piece type; `broken-joint-twice`: a joint connected twice)
- [x] Deleted: `outer-loop.json`, `wide-oval.json`
- [x] Manual check per `docs/agents/manual-testing.md` for each ported map, recorded in `testing-log/`: loading maps show the train running through the feature; broken maps show the expected popup/error

## Answer

The ten maps in `gamemaps/test/` are rewritten on the exact catalog with `"trackSystem": "exact"`, one anchor and the attach shorthand; `outer-loop.json` and `wide-oval.json` are deleted. Same features, new shapes: `r1-oval` is 2 G250 per side and 6 R1-30 per end; `buffer-stop` ends in a P; `curved-switches` puts the BW30L first on the east curve (facing counter-clockwise) and the BW30R last on the west curve, attached by B with its A on the bottom straight (facing clockwise), so both C branches lead away from the oval; `standard-switches` is a W15L (drive box flipped) with a W15R on its branch and an R1-15 attached by its B; `three-way-switch` is a DW15, `double-slip` and `double-slip-diagonal` a DKW15. The broken maps keep their errors: invalid JSON, `unknown piece type '9999'`, and `target piece 'a' (G250) joint B is already connected` (the second connection to a joint is now an explicit `to`). No core code changed.

Manual checks: `/workspace/testing-log/159-exact-broken-json.md` to `168-exact-double-slip-diagonal.md`, one per map; switch maps are checked on every route with state/entry variants saved beside the records.
