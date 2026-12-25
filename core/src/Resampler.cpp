#include "crkwshout/Resampler.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>

namespace crkwshout {
namespace {

constexpr double baseHalfWidth = 32.0;
constexpr double passband = 0.94;

double sinc(double x)
{
    if (std::abs(x) < 1e-9) return 1.0;
    return std::sin(std::numbers::pi * x) / (std::numbers::pi * x);
}

// Blackman-Harris window for x between -1 and 1.
double window(double x)
{
    if (std::abs(x) >= 1.0) return 0.0;
    const double angle = std::numbers::pi * x;
    return 0.35875 + 0.48829 * std::cos(angle) + 0.14128 * std::cos(2 * angle) + 0.01168 * std::cos(3 * angle);
}

} // namespace

Resampler::Resampler(int inputRate, int outputRate)
{
    const int divisor = std::gcd(inputRate, outputRate);
    step_ = inputRate / divisor;
    phases_ = outputRate / divisor;

    const double scale = std::min(1.0, static_cast<double>(outputRate) / inputRate);
    half_ = static_cast<std::size_t>(std::ceil(baseHalfWidth / scale));
    prepareFilter(scale * passband);
    waiting_.assign((half_ - 1) * 2, 0.0F);
}

void Resampler::prepareFilter(double cutoff)
{
    const std::size_t taps = half_ * 2;
    filter_.resize(static_cast<std::size_t>(phases_) * taps);
    std::vector<double> row(taps);
    for (std::int64_t phase = 0; phase < phases_; ++phase) {
        const double offset = static_cast<double>(phase) / static_cast<double>(phases_);
        for (std::size_t tap = 0; tap < taps; ++tap) {
            const double distance = static_cast<double>(tap) - static_cast<double>(half_ - 1) - offset;
            row[tap] = sinc(distance * cutoff) * window(distance / static_cast<double>(half_));
        }
        const double total = std::accumulate(row.begin(), row.end(), 0.0);
        const auto place = filter_.begin() + static_cast<std::ptrdiff_t>(static_cast<std::size_t>(phase) * taps);
        std::ranges::transform(row, place, [total](double value) { return static_cast<float>(value / total); });
    }
}

void Resampler::process(std::span<const float> interleaved, std::vector<float>& output)
{
    waiting_.insert(waiting_.end(), interleaved.begin(), interleaved.end());
    produce(output);
}

void Resampler::finish(std::vector<float>& output)
{
    waiting_.insert(waiting_.end(), half_ * 2, 0.0F);
    produce(output);
}

void Resampler::produce(std::vector<float>& output)
{
    const std::size_t taps = half_ * 2;
    const std::size_t frames = waiting_.size() / 2;
    std::size_t first = 0;
    while (first + taps <= frames) {
        const float* filter = filter_.data() + static_cast<std::size_t>(phase_) * taps;
        const float* input = waiting_.data() + first * 2;
        float left = 0.0F;
        float right = 0.0F;
        for (std::size_t tap = 0; tap < taps; ++tap) {
            left += filter[tap] * input[tap * 2];
            right += filter[tap] * input[tap * 2 + 1];
        }
        output.push_back(left);
        output.push_back(right);

        phase_ += step_;
        first += static_cast<std::size_t>(phase_ / phases_);
        phase_ %= phases_;
    }
    // The filter is always longer than one step, so "first" never passes the end.
    waiting_.erase(waiting_.begin(), waiting_.begin() + static_cast<std::ptrdiff_t>(first * 2));
}

} // namespace crkwshout
