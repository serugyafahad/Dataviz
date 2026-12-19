# Contributing to Dataviz Studio

Dataviz is a C++17/Qt 6 statistical visualization workbench. Contributions should preserve the reusable core library and the desktop Studio application as distinct concerns.

## Build and test
Core build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

For the Qt desktop application, install Qt 6 Widgets and Svg, then configure with `-DDATAVIZ_STUDIO=ON`. Follow the Windows workflow in `.github/workflows/build.yml` for the deployment build.

## Contribution expectations
- Include a minimal reproducible dataset and expected result for plot/statistics defects.
- Add regression tests for data processing, statistics, axis behavior, rendering and exports where relevant.
- State assumptions for class boundaries, binning, missing values, sample/population estimators and uncertainty calculations.
- Do not present approximate or fixed-projection renderers as statistically or geometrically exact.
- Keep UI changes accessible and test empty, constant, negative, large and non-ASCII datasets.
- Update README and changelog entries for user-visible changes.

## Pull requests
Explain the problem, approach, compatibility impact and tests run. Include screenshots only when they add value, and remove private or sensitive dataset information.

By contributing, you agree that your contribution is offered under the repository's MIT licence, subject to the upstream attribution and notice requirements retained in this project.