# Contributing to Dataviz Studio

Dataviz Studio is a C++17 / Qt 6 statistical visualization workbench. Contributions should prioritize statistical correctness, clear communication and reproducible builds.

## Development setup

Install a C++17 compiler and CMake. The desktop application additionally requires Qt 6 Widgets and Svg.

Build and run the core test suite:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Build the Qt desktop application:

```bash
cmake -S . -B build -DDATAVIZ_STUDIO=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

On Windows, the GitHub Actions workflow also runs an offscreen application smoke test and prepares a deployment artifact. Review the current workflow result rather than assuming a local build is equivalent to the packaged application.

## Statistical and visualization requirements

- State the statistical definition used by each plot and estimator.
- Add deterministic tests for calculations, binning, summaries and edge cases.
- Cover empty, missing, constant, negative and non-finite data where applicable.
- Keep axis labels, units, class boundaries and frequency/density semantics explicit.
- Do not present a smoke test as proof of statistical correctness.
- If a renderer is approximate or uses a simplified projection, document that limitation in the README or relevant documentation.
- Preserve upstream attribution and license notices when modifying inherited code.

## Pull request checklist

- [ ] Core tests pass.
- [ ] New statistical behavior has known-answer tests.
- [ ] UI changes are checked at common window sizes and with empty/large datasets.
- [ ] Exported SVG/PNG/PDF output is inspected where relevant.
- [ ] Known limitations and approximation choices are documented.
- [ ] No generated build artifacts or unrelated files are committed.

Keep pull requests focused. Correctness and transparent limitations matter more than the number of plot modes.
