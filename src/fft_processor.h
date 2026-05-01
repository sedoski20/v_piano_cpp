#pragma once

#include <cstdint>
#include <vector>
#include <complex>

class IFFTProcessor {
public:
    virtual ~IFFTProcessor() = default;

    virtual bool initialize(std::size_t size) = 0;
    virtual std::vector<double> process(const std::vector<int16_t>& samples) = 0;
    virtual long get_processing_time_us() const = 0;
};

class FFTW3Processor : public IFFTProcessor {
public:
    FFTW3Processor();
    ~FFTW3Processor() override;

    bool initialize(std::size_t size) override;
    std::vector<double> process(const std::vector<int16_t>& samples) override;
    long get_processing_time_us() const override;

private:
    std::size_t size_;
    void* plan_;
    double* in_;
    void* out_;
    long last_processing_time_us_;
};