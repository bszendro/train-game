# The Fleischmann track system is retired; the exact system is the only one

The exact track system ([ADR-0003](0003-exact-track-system.md)) became the default GameMap's system, and Fleischmann was kept beside it only so it could be retired by deletion. It is now deleted outright, with no deprecation period: the Fleischmann catalog and its check-free placer are gone (git history keeps the old geometry), and every map is placed from one anchor with every connection checked by exact equality. This fully supersedes [ADR-0002](0002-layout-stores-poses-and-connections.md)'s "no gap checks". See [the spec](../../.scratch/remove-fleischmann/spec.md).

## Consequences

- The track-system abstraction is collapsed: no `TrackSystem` registry, no `Placer` interface, no per-system overrides. The loader checks a piece type against the catalog and calls the exact placement directly; tests pass a catalog and an exact joint table as plain overrides.
- `"trackSystem"` and a piece's `"at"` pose are no longer read. `"format"` stays 1. A leftover Fleischmann map gets no special error: it fails on its first piece, as an unknown piece type or a first piece without an anchor.
- Code names keep their `exact_` prefix (`ExactNumber`, `exactCatalog()` and the rest); renaming was not worth the churn.
