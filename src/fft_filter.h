#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <fftw3.h>

class FFTWHighPassFilter {
public:
    FFTWHighPassFilter(std::size_t size, unsigned sample_rate, double cutoff_hz);
    ~FFTWHighPassFilter();

    bool valid() const;
    void apply(std::vector<int16_t>& samples);

private:
    std::size_t size_;
    unsigned sample_rate_;
    double cutoff_hz_;
    double* in_;
    fftw_complex* out_;
    fftw_plan forward_plan_;
    fftw_plan inverse_plan_;
};
