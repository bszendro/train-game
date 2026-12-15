## Agent skills

### Issue tracker

Specs and tickets are local markdown files under `.scratch/<feature>/`; git is local only, with no remote. See `docs/agents/issue-tracker.md`.

### Triage labels

The five default labels (`needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix`). See `docs/agents/triage-labels.md`.

### Domain docs

Single-context: `GLOSSARY.md` and `docs/adr/` at the repo root. See `docs/agents/domain.md`.

### Manual testing

Before calling a feature done, run the app headless and check it (scripted runs, `dump`, screenshots, recording results in `testing-log/`): see `docs/agents/manual-testing.md`.

### Unit testing

Writing or changing core library code: work test-first with the `tdd` skill, using the test catalog and tolerance helpers: see `docs/agents/unit-testing.md`.
