#ifndef HISTOGRAM_HPP
#define HISTOGRAM_HPP

#include <cstddef>
#include <vector>

enum class HistogramMode {
    Frequency,
    FrequencyDensity,
    RelativeFrequency
};

class HistogramBin {
public:
    HistogramBin(const HistogramBin&) = default;
    HistogramBin(HistogramBin&&) noexcept = default;
    HistogramBin& operator=(const HistogramBin&) = delete;
    HistogramBin& operator=(HistogramBin&&) = delete;

    double lower() const noexcept { return lower_; }
    double upper() const noexcept { return upper_; }
    double width() const noexcept { return upper_ - lower_; }
    std::size_t count() const noexcept { return count_; }
    std::size_t sampleSize() const noexcept { return sampleSize_; }

    double frequencyDensity() const noexcept;
    double relativeFrequency() const noexcept;
    double relativeFrequencyDensity() const noexcept;
    double height(HistogramMode mode) const noexcept;

private:
    friend class Histogram;
    HistogramBin(double lower, double upper, std::size_t count, std::size_t sampleSize)
        : lower_(lower), upper_(upper), count_(count), sampleSize_(sampleSize) {}

    double lower_;
    double upper_;
    std::size_t count_;
    std::size_t sampleSize_;
};

class Histogram {
public:
    // Class width is calculated automatically from (maximum - minimum) / binCount.
    static std::vector<HistogramBin> build(
        const std::vector<double>& data,
        std::size_t binCount = 10
    );
};

#endif
