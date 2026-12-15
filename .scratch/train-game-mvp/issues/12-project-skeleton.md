Type: grilling
Status: open
Label: wayfinder:grilling

# Project skeleton

## Question

What does the repository look like when building starts? Settle: the directory layout (core library, game executable, `core_tests`, `gamemaps/`, third-party fetches), target and executable names, the default window size (the window title is "Model Train", from [Screen flow](11-screen-flow.md)), how `gamemaps/default.json` gets next to the executable (copy step; macOS `.app` bundle with `Contents/Resources` or a plain executable for the MVP), the `default` preset on macOS and Windows (generator, compiler), and how the user checks host builds by hand since the agent can only run the `headless` build. Versions, presets, flags and the test setup are settled in [Agent verification environment](07-agent-verification-environment.md) and [Core library unit tests](10-core-unit-tests.md).
