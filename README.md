# Dataviz — Statistical Visualization Studio

C++17 desktop statistics workbench based on the [Group 4 Data Visualization Library](https://github.com/Ahumuza-Blessing/DATA_VISUALISATION_LIBRARY). Original MIT license and attribution are preserved in LICENSE and docs/UPSTREAM_README.md.

## First desktop implementation
Qt 6 Widgets, editable CSV table, X/Y selectors, sample data, plot title, pan/zoom, theme toggle, PNG/PDF export. SVG export for the original three plots. Thirteen plot modes: Histogram, Count, KDE, Line, Scatter, Bar, Pie, Donut, Box, ECDF, Area, Step, Regression. The original three use the upstream SVG renderer; color/grid settings currently apply to custom-rendered plots only. Statistical core adds interpolated quantiles, Tukey box summaries, Pearson correlation, OLS and Spearman ranks.

## Build
Core only: cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
Desktop (Qt 6 Widgets and Svg installed): cmake -S . -B build -DDATAVIZ_STUDIO=ON
Then cmake --build build --config Release and ctest --test-dir build -C Release --output-on-failure.
Windows CI uploads a deployable folder as Dataviz-Windows when successful.

## Remaining
Verify CI and manual desktop operation; improve graph controls and export consistency; implement violin, swarm, grouped/stacked bars, heatmaps, pair/joint plots, hexbin, contours, 3D, treemap, inferential statistics, project saving, Excel/JSON import, installer. Engineering-specific plots are out of scope.
