Type: grilling
Status: open
Label: wayfinder:grilling

# Core library unit tests

## Question

Which test framework does the core library use (e.g. Catch2, doctest, GoogleTest, fetched via FetchContent), how are tests run (`ctest` through the CMake presets), and which behaviours are covered by unit tests rather than checks in the running app: piece geometry and joint chaining from `attach`, the layout file loader and its errors, closure of the R1 oval and the Gleisplan outer loop, the signed walk across pieces, off-track detection, and arc-length positioning? What numeric tolerance do the tests use?

Checks in the running app are already settled in [Agent verification environment](07-agent-verification-environment.md).
