#include "fft_processor.h"

#include <fftw3.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>

FFTW3Processor::FFTW3Processor()
    : size_(0), plan_(nullptr), in_(nullptr), out_(nullptr), last_processing_time_us_(0) {}

FFTW3Processor::~FFTW3Processor() {
    if (plan_) {
        fftw_destroy_plan(static_cast<fftw_plan>(plan_));
    }
    if (in_) {
        fftw_free(in_);
    }
    if (out_) {
        fftw_free(out_);
    }
}

bool FFTW3Processor::initialize(std::size_t size) {
    if (plan_) {
        fftw_destroy_plan(static_cast<fftw_plan>(plan_));
        fftw_free(in_);
        fftw_free(out_);
    }

    size_ = size;
    in_ = fftw_alloc_real(size);
    out_ = fftw_alloc_complex(size / 2 + 1);

    if (!in_ || !out_) {
        std::cerr << "Failed to allocate FFTW buffers" << std::endl;
        return false;
    }

    plan_ = fftw_plan_dft_r2c_1d(size, in_, static_cast<fftw_complex*>(out_), FFTW_MEASURE);
    if (!plan_) {
        std::cerr << "Failed to create FFTW plan" << std::endl;
        return false;
    }

    return true;
}

std::vector<double> FFTW3Processor::process(const std::vector<int16_t>& samples) {
    if (!plan_ || samples.size() != size_) {
        return {};
    }

    auto start = std::chrono::high_resolution_clock::now();

    // Convert int16_t to double and apply window (Hann window for simplicity)
    for (std::size_t i = 0; i < size_; ++i) {
        double window = 0.5 * (1 - std::cos(2 * M_PI * i / (size_ - 1)));
        in_[i] = samples[i] * window / 32768.0;
    }

    fftw_execute(static_cast<fftw_plan>(plan_));

    // Compute magnitude
    std::vector<double> magnitudes(size_ / 2 + 1);
    fftw_complex* out_complex = static_cast<fftw_complex*>(out_);
    for (std::size_t i = 0; i < magnitudes.size(); ++i) {
        magnitudes[i] = std::sqrt(out_complex[i][0] * out_complex[i][0] + out_complex[i][1] * out_complex[i][1]);
    }

    auto end = std::chrono::high_resolution_clock::now();
    last_processing_time_us_ = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    return magnitudes;
}

long FFTW3Processor::get_processing_time_us() const {
    return last_processing_time_us_;
}