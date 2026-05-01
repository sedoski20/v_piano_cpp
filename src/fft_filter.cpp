#include "fft_filter.h"

#include <cmath>
#include <algorithm>

FFTWHighPassFilter::FFTWHighPassFilter(std::size_t size, unsigned sample_rate, double cutoff_hz)
    : size_(size), sample_rate_(sample_rate), cutoff_hz_(cutoff_hz), in_(nullptr), out_(nullptr),
      forward_plan_(nullptr), inverse_plan_(nullptr)
{
    in_ = fftw_alloc_real(size_);
    out_ = fftw_alloc_complex(size_ / 2 + 1);
    if (in_ && out_) {
        forward_plan_ = fftw_plan_dft_r2c_1d(static_cast<int>(size_), in_, out_, FFTW_MEASURE);
        inverse_plan_ = fftw_plan_dft_c2r_1d(static_cast<int>(size_), out_, in_, FFTW_MEASURE);
    }
}

FFTWHighPassFilter::~FFTWHighPassFilter()
{
    if (forward_plan_) {
        fftw_destroy_plan(forward_plan_);
    }
    if (inverse_plan_) {
        fftw_destroy_plan(inverse_plan_);
    }
    if (in_) {
        fftw_free(in_);
    }
    if (out_) {
        fftw_free(out_);
    }
}

bool FFTWHighPassFilter::valid() const
{
    return in_ && out_ && forward_plan_ && inverse_plan_;
}

void FFTWHighPassFilter::apply(std::vector<int16_t>& samples)
{
    if (!valid() || samples.size() != size_) {
        return;
    }

    for (std::size_t i = 0; i < size_; ++i) {
        double window = 0.5 * (1.0 - std::cos(2.0 * M_PI * i / (size_ - 1)));
        in_[i] = static_cast<double>(samples[i]) * window / 32768.0;
    }

    fftw_execute(forward_plan_);

    double freq_resolution = static_cast<double>(sample_rate_) / size_;
    std::size_t half = size_ / 2 + 1;
    for (std::size_t bin = 0; bin < half; ++bin) {
        double freq = bin * freq_resolution;
        double gain = 1.0;
        if (freq < cutoff_hz_) {
            double x = freq / cutoff_hz_;
            gain = 0.5 * (1.0 - std::cos(M_PI * x));
        }
        out_[bin][0] *= gain;
        out_[bin][1] *= gain;
    }

    fftw_execute(inverse_plan_);

    for (std::size_t i = 0; i < size_; ++i) {
        double sample = in_[i] / static_cast<double>(size_) * 32768.0;
        if (std::abs(sample) < 20.0) {
            samples[i] = 0;
        } else {
            samples[i] = static_cast<int16_t>(std::clamp(sample, -32768.0, 32767.0));
        }
    }
}
