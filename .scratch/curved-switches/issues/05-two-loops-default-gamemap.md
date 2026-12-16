# 05: Two loops with crossovers as the default GameMap

**What to build:** `gamemaps/default.json` becomes the two loops of `Gleisplan.jpg`, joined at each end by a 6174/6175 crossover. The locomotive runs clockwise on the outer loop, throws the left outer switch on its first lap, and can be sent onto the inner loop by clicking drive boxes. Then the effort is checked end to end, headless and on macOS. See [the spec](../spec.md#default-gamemap).

**Blocked by:** 03 (Trailing entry throws the switch), 04 (Drive box: drawn and clicked)

**Status:** resolved

- [x] Outer loop as in the plan (each end 6125, 6125, 6127, 6122, switch on its C branch, 6125; rows 10 × 6101), inner loop (each end 6120, 6120, 6122, 6122, 6120, switch on its B branch; rows 10 × 6101), right end outer 6175 / inner 6174, left end outer 6174 / inner 6175, crossover connections outer switch B ↔ inner switch C
- [x] Switch ids `sw-right-outer`, `sw-right-inner`, `sw-left-outer`, `sw-left-inner`; initial states: right outer C, left outer **B**, both inner B
- [x] Check (dump or a small script) that the crossover joints and the inner loop's closing joints coincide within 0.01 mm; the outer loop's ~13.1 mm gap is left as **one** jump at its closing connection, and its size is recorded in the testing log
- [x] Locomotive on the outer loop at 300 mm/s, running clockwise on screen (right along the top row, down the right end)
- [x] `size` recomputed: equal green margin on all sides, drive boxes and ballast clear of the edge
- [x] `testing-log/` records for a full headless pass: the locomotive laps the outer loop; the first pass through the left end flips `switch_sw-left-outer` from B to C; clicking the right outer box (at B) sends it over the crossover onto the inner loop; clicking the left inner and left outer boxes brings it back; screenshots of both crossovers opened and checked, including the outer loop's gap
- [x] `docs/host-build.md` smoke checklist gains: click a drive box, see the knob move and the train change loops; a click while the train is on the switch does nothing
- [x] The user is asked to run the smoke checklist on macOS; any warning or failure gets its own follow-up ticket

## Comments

Built in 9ef127f and 91300ea; checks in `testing-log/070`, `071`. Outer-loop gap: 13.106 mm. macOS smoke check (`docs/host-build.md`), run by the user: no issues found.

## Answer

Resolved. `gamemaps/default.json` holds the two loops with crossovers.
