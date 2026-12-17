#include "Histogram.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <vector>

double HistogramBin::frequencyDensity() const noexcept {
    const double classWidth = width();
    return classWidth > 0.0 ? static_cast<double>(count_) / classWidth : 0.0;
}

double HistogramBin::relativeFrequency() const noexcept {
    return sampleSize_ > 0
        ? static_cast<double>(count_) / static_cast<double>(sampleSize_)
        : 0.0;
}

double HistogramBin::relativeFrequencyDensity() const noexcept {
    const double classWidth = width();
    return classWidth > 0.0 ? relativeFrequency() / classWidth : 0.0;
}

double HistogramBin::height(HistogramMode mode) const noexcept {
    switch (mode) {
        case HistogramMode::Frequency:
            return static_cast<double>(count_);
        case HistogramMode::FrequencyDensity:
            return frequencyDensity();
        case HistogramMode::RelativeFrequency:
            return relativeFrequencyDensity();
    }
    return static_cast<double>(count_);
}

std::vector<HistogramBin> Histogram::build(
    const std::vector<double>& data,
    std::size_t binCount
) {
    if (data.empty()) {
        throw std::invalid_argument("Histogram requires at least one data value.");
    }
    if (binCount == 0) {
        throw std::invalid_argument("Histogram bin count must be greater than zero.");
    }
    for (double value : data) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("Histogram values must be finite.");
        }
    }

    const auto bounds = std::minmax_element(data.begin(), data.end());
    const double minValue = *bounds.first;
    const double maxValue = *bounds.second;

    // Constant samples still need a finite, nonzero width for density modes.
    if (minValue == maxValue) {
        double lower = minValue - 0.5;
        double upper = maxValue + 0.5;
        if (!std::isfinite(lower)) lower = minValue;
        if (!std::isfinite(upper)) upper = maxValue;
        if (!(upper > lower)) {
            lower = std::nextafter(minValue, -std::numeric_limits<double>::infinity());
            upper = std::nextafter(maxValue, std::numeric_limits<double>::infinity());
        }
        if (!(upper > lower) || !std::isfinite(upper - lower)) {
            throw std::invalid_argument("Cannot create a finite-width class for this constant value.");
        }
        return {HistogramBin(lower, upper, data.size(), data.size())};
    }

    const double range = maxValue - minValue;
    if (!std::isfinite(range)) {
        throw std::invalid_argument("Histogram data range is too large to calculate safely.");
    }
    const double classWidth = range / static_cast<double>(binCount);
    if (!(classWidth > 0.0) || !std::isfinite(classWidth)) {
        throw std::invalid_argument("Automatic histogram class width is not representable.");
    }

    // Interior boundaries are generated once to keep adjacent classes exact.
    // Classes are [lower, upper), except the final class, which includes max.
    std::vector<double> edges(binCount + 1);
    edges.front() = minValue;
    edges.back() = maxValue;
    for (std::size_t i = 1; i < binCount; ++i) {
        edges[i] = minValue + static_cast<double>(i) * classWidth;
        if (!(edges[i] > edges[i - 1]) || !(edges[i] < maxValue)) {
            throw std::invalid_argument("Requested bin count is too large for the data precision.");
        }
    }

    std::vector<HistogramBin> bins;
    bins.reserve(binCount);
    for (std::size_t i = 0; i < binCount; ++i) {
        bins.push_back(HistogramBin(edges[i], edges[i + 1], 0, data.size()));
    }

    for (double value : data) {
        std::size_t index = binCount - 1;
        if (value < maxValue) {
            const auto edge = std::upper_bound(edges.begin() + 1, edges.end() - 1, value);
            index = static_cast<std::size_t>(std::distance(edges.begin() + 1, edge));
            if (index >= binCount) index = binCount - 1;
        }
        ++bins[index].count_;
    }

    return bins;
}
