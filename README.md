# Dataviz Studio — Statistical Visualization
C++17 / Qt 6 desktop workbench based on the [Group 4 Data Visualization Library](https://github.com/Ahumuza-Blessing/DATA_VISUALISATION_LIBRARY). Original MIT license and attribution retained in LICENSE and docs/UPSTREAM_README.md.

## Plot gallery (39 modes)
Distribution: Histogram, KDE, Box, Violin, ECDF, Rug, Strip, Swarm.
Categorical: Count, Bar, Grouped bar, Stacked bar, Pie, Donut, Point.
Relationships: Scatter, Bubble, Regression, Hexbin, Joint, Pair.
Trends: Line, Area, Stacked area, Step, Time series.
Multivariate: Heatmap, Correlation matrix, Radar, Parallel coordinates.
Advanced: Density contour, 3D scatter, 3D surface, Treemap, Sunburst.
Diagnostics: Q-Q, Residual, Error bar, Confidence interval.


## Download for Windows

Download the latest published [Dataviz Windows package](https://github.com/serugyafahad/Dataviz/releases/latest/download/Dataviz-Windows.zip) or browse [all releases](https://github.com/serugyafahad/Dataviz/releases). Extract the complete ZIP into a writable folder and launch `Dataviz.exe`. Keep the manifest, payload files and supporting folders from the release together; do not copy the EXE out by itself. Verify the published SHA-256 file before running the package.

## Build
Core: cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
Desktop: install Qt 6 Widgets and Svg, then cmake -S . -B build -DDATAVIZ_STUDIO=ON
Build: cmake --build build --config Release
Tests: ctest --test-dir build -C Release --output-on-failure
GitHub Actions provides a Windows deployment folder artifact when all build steps pass.

## Physical tests
- Launch Dataviz.exe from the extracted artifact folder.
- Load sample CSV, select numeric and categorical columns, change plot and third variable.
- Edit/add/delete rows; save CSV and reload.
- Change titles/colors, zoom/pan/reset, toggle theme.
- Export PNG/PDF/SVG and inspect files.
- Save a .dviz project and reopen it.
- Test empty/missing/constant columns, negative values, large datasets and non-ASCII paths.

## Known limitations
First-pass advanced renderers require numerical and visual validation. Hexbin uses rectangular bin assignment with hexagonal markers; density contour uses discretized density boundaries; 3D is fixed projection, not rotatable. Confidence intervals use a normal approximation; error bars show standard error. Time series uses observation order. Original SVG plots do not yet honor all styling controls. Full inferential testing, Excel import, report generation and interactive 3D remain pending. The offscreen smoke test is a crash check, not a statistical correctness proof. Engineering plots remain out of scope.


## Maintainer documentation

- [Contributing](CONTRIBUTING.md)
- [Security policy](SECURITY.md)
- [Licensing status and third-party notices](LICENSING-STATUS.md)
