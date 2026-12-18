# 03: Exact numbers and exact joint poses in core

**What to build:** an exact number type for ℚ(√2, √3), a + b√2 + c√3 + d√6, and an exact joint pose (a position in that type plus a heading index from 0 to 23, in 15° steps), in the core library. Build it test-first with the `tdd` skill, per `docs/agents/unit-testing.md`. See [the spec](../spec.md#the-number-system). `.scratch/exact-track-system/geometry.py` (classes `Q`, `inv`, `rot`) is the reference prototype.

**Blocked by:** none

**Status:** resolved

- [x] A number is four integer coefficients over one fixed global denominator, 8: coefficients are in eighths of a millimetre. Addition, subtraction and multiplication are exact. Overflow is detected and reported, never wrapped
- [x] Exact division: multiply by the three conjugates (flip √2, √3, both) so the denominator becomes rational. A quotient that doesn't land on the 1/8 grid is an error, and so is division by zero
- [x] Equality compares coefficients, which is exact because 1, √2, √3, √6 are linearly independent over ℚ
- [x] Conversion to `double` for drawing and movement
- [x] cos and sin of every multiple of 15° as exact constants, checked against each other (cos² + sin² = 1, cos 90° = 0, cos 60° = 1/2)
- [x] Exact rotation of a vector by k·15°, and an exact joint pose type: position plus heading index, with "attach joint j of a piece to a placed joint" producing the piece's exact rotation and position, as `Layout.attach` does in the prototype
- [x] A test that every catalogue joint (from 04, or the spec's table until then), turned to each of the 24 headings, stays on the 1/8 grid, like `catalog_denominator()` in the prototype
- [x] Tests cover the prototype's known values: D = 500 − 250√3, R2 = 1713/2 − 250√3, and the R1-30 joint (713/4, 713/2 − (713/4)√3)

## Answer

`core/include/train/exact_number.hpp` and `core/src/exact_number.cpp` hold `ExactNumber`, four int64 coefficients in eighths of a mm. Overflow, off-grid quotients and division by zero throw `ExactError`. Conjugate division, exact `exactCos`/`exactSin` for any multiple of 15°, and `rotatedComponent` (grid check applied to the whole rotation sum, not each term) live there too. `exact_pose.hpp/.cpp` hold `ExactVec`, `rotate`, `ExactPose` (heading wrapped to 0..23), `attachJoint`, `placedJoint` and `connectsExactly`. Nothing shared (`Vec2`, `PieceType`) was changed; the only link is `ExactVec::toVec2()`. Tests are in `core/tests/exact_number_tests.cpp` and `exact_pose_tests.cpp`, including the prototype's known values and the spec-table joints at all 24 headings.
