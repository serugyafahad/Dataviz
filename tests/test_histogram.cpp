#include "Histogram.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <type_traits>

int main() {
    static_assert(!std::is_copy_assignable_v<HistogramBin>);
    static_assert(!std::is_move_assignable_v<HistogramBin>);

    auto bins = Histogram::build({1, 2, 3, 4}, 2);
    assert(bins.size() == 2);
    assert(bins[0].count() == 2 && bins[1].count() == 2);
    assert(bins[0].lower() == 1 && bins[0].upper() == 2.5);
    assert(bins[1].lower() == 2.5 && bins[1].upper() == 4);
    assert(std::abs(bins[0].width() - 1.5) < 1e-12);
    assert(bins[0].sampleSize() == 4);

    // Validate all supported histogram calculations.
    assert(bins[0].height(HistogramMode::Frequency) == 2.0);
    assert(std::abs(bins[0].frequencyDensity() - (2.0 / 1.5)) < 1e-12);
    assert(std::abs(bins[0].relativeFrequency() - 0.5) < 1e-12);
    assert(std::abs(bins[0].relativeFrequencyDensity() - (0.5 / 1.5)) < 1e-12);
    assert(std::abs(bins[0].height(HistogramMode::FrequencyDensity) - bins[0].frequencyDensity()) < 1e-12);
    assert(std::abs(bins[0].height(HistogramMode::RelativeFrequency) - bins[0].relativeFrequencyDensity()) < 1e-12);

    // Automatic class width, empty bins and final upper-boundary inclusion.
    auto sparse = Histogram::build({1, 2, 3, 4, 5, 6}, 10);
    assert(sparse.size() == 10);
    assert(sparse.front().lower() == 1 && sparse.back().upper() == 6);
    assert(sparse.front().count() == 1 && sparse.back().count() == 1);
    bool hasEmptyClass = false;
    std::size_t total = 0;
    double relativeTotal = 0.0;
    for (const auto& bin : sparse) {
        hasEmptyClass = hasEmptyClass || bin.count() == 0;
        total += bin.count();
        relativeTotal += bin.relativeFrequency();
        assert(std::abs(bin.width() - 0.5) < 1e-12);
        assert(std::abs(bin.width() * bin.frequencyDensity() - double(bin.count())) < 1e-12);
        assert(std::abs(bin.width() * bin.relativeFrequencyDensity() - bin.relativeFrequency()) < 1e-12);
    }
    assert(hasEmptyClass && total == 6);
    assert(std::abs(relativeTotal - 1.0) < 1e-12);

    // Constant observations get a nonzero class width so density is defined.
    auto same = Histogram::build({5, 5, 5}, 4);
    assert(same.size() == 1 && same[0].count() == 3);
    assert(same[0].lower() < 5 && same[0].upper() > 5);
    assert(std::abs(same[0].width() - 1.0) < 1e-12);
    assert(std::abs(same[0].frequencyDensity() - 3.0) < 1e-12);
    assert(std::abs(same[0].relativeFrequencyDensity() - 1.0) < 1e-12);

    bool threw = false;
    try { Histogram::build({}, 2); }
    catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
    threw = false;
    try { Histogram::build({1, 2}, 0); }
    catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
    threw = false;
    try { Histogram::build({1, std::numeric_limits<double>::quiet_NaN()}, 2); }
    catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
    threw = false;
    try { Histogram::build({1, std::numeric_limits<double>::infinity()}, 2); }
    catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
    threw = false;
    try { Histogram::build({1, -std::numeric_limits<double>::infinity()}, 2); }
    catch (const std::invalid_argument&) { threw = true; }
    assert(threw);

    std::cout << "Histogram tests passed.\n";
    return 0;
}
